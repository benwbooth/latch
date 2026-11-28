//! RFC 6238 / RFC 4226 TOTP generator compatible with:
//! - Standard `otpauth://totp/...` URIs (KeePassXC `otp` attribute)
//! - KeePassXC legacy `TOTP Seed` + `TOTP Settings` attributes
//! - Steam Guard 5-character TOTP codes (`encoder=steam`)

use anyhow::{anyhow, bail, Result};
use data_encoding::BASE32_NOPAD;
use hmac::{Hmac, Mac};
use serde::{Deserialize, Serialize};
use sha1::Sha1;
use sha2::{Sha256, Sha512};
use std::time::{SystemTime, UNIX_EPOCH};
use url::Url;
use zeroize::Zeroizing;

const STEAM_ALPHABET: &[u8] = b"23456789BCDFGHJKMNPQRTVWXY";

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
pub enum TotpAlgorithm {
    Sha1,
    Sha256,
    Sha512,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TotpConfig {
    pub secret: Zeroizing<Vec<u8>>,
    pub digits: u32,
    pub period: u64,
    pub algorithm: TotpAlgorithm,
    pub steam: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TotpCode {
    pub code: String,
    pub remaining: u64,
    pub period: u64,
}

fn decode_base32_secret(raw: &str) -> Result<Zeroizing<Vec<u8>>> {
    let cleaned: String = raw
        .chars()
        .filter(|c| !c.is_whitespace() && *c != '-' && *c != '=')
        .map(|c| c.to_ascii_uppercase())
        .collect();
    if cleaned.is_empty() {
        bail!("empty TOTP secret");
    }
    let bytes = BASE32_NOPAD
        .decode(cleaned.as_bytes())
        .map_err(|e| anyhow!("invalid Base32 TOTP secret: {e}"))?;
    Ok(Zeroizing::new(bytes))
}

impl TotpConfig {
    /// Parse an `otpauth://totp/...` URI or raw Base32 secret.
    pub fn parse_uri(input: &str) -> Result<Self> {
        let trimmed = input.trim();
        if !trimmed.to_ascii_lowercase().starts_with("otpauth://") {
            let secret = decode_base32_secret(trimmed)?;
            return Ok(Self {
                secret,
                digits: 6,
                period: 30,
                algorithm: TotpAlgorithm::Sha1,
                steam: false,
            });
        }

        let url = Url::parse(trimmed).map_err(|e| anyhow!("invalid otpauth URI: {e}"))?;
        let mut secret_str = None;
        let mut digits = 6u32;
        let mut period = 30u64;
        let mut algorithm = TotpAlgorithm::Sha1;
        let mut steam = false;

        for (k, v) in url.query_pairs() {
            match k.to_ascii_lowercase().as_str() {
                "secret" => secret_str = Some(v.into_owned()),
                "digits" => {
                    if let Ok(d) = v.parse::<u32>() {
                        if (4..=10).contains(&d) {
                            digits = d;
                        }
                    }
                }
                "period" => {
                    if let Ok(p) = v.parse::<u64>() {
                        if p > 0 {
                            period = p;
                        }
                    }
                }
                "algorithm" => {
                    algorithm = match v.to_ascii_uppercase().as_str() {
                        "SHA256" => TotpAlgorithm::Sha256,
                        "SHA512" => TotpAlgorithm::Sha512,
                        _ => TotpAlgorithm::Sha1,
                    };
                }
                "encoder" if v.eq_ignore_ascii_case("steam") => {
                    steam = true;
                    digits = 5;
                }
                _ => {}
            }
        }

        let secret = decode_base32_secret(
            secret_str
                .as_deref()
                .ok_or_else(|| anyhow!("otpauth URI missing secret"))?,
        )?;
        Ok(Self {
            secret,
            digits,
            period,
            algorithm,
            steam,
        })
    }

    /// Parse KeePassXC's legacy `TOTP Seed` + `TOTP Settings` ("30;6" or "30;S").
    pub fn parse_keepassxc_legacy(seed: &str, settings: Option<&str>) -> Result<Self> {
        let secret = decode_base32_secret(seed)?;
        let mut period = 30u64;
        let mut digits = 6u32;
        let mut steam = false;
        if let Some(s) = settings {
            let parts: Vec<&str> = s.split(';').collect();
            if let Some(p) = parts.first().and_then(|x| x.parse::<u64>().ok()) {
                if p > 0 {
                    period = p;
                }
            }
            if let Some(d) = parts.get(1) {
                if d.eq_ignore_ascii_case("S") {
                    steam = true;
                    digits = 5;
                } else if let Ok(n) = d.parse::<u32>() {
                    if (4..=10).contains(&n) {
                        digits = n;
                    }
                }
            }
        }
        Ok(Self {
            secret,
            digits,
            period,
            algorithm: TotpAlgorithm::Sha1,
            steam,
        })
    }

    /// Compute TOTP at a specific Unix timestamp (seconds).
    pub fn generate_at(&self, unix_secs: u64) -> TotpCode {
        let counter = unix_secs / self.period;
        let remaining = self.period - (unix_secs % self.period);
        let msg = counter.to_be_bytes();

        let digest: Vec<u8> = match self.algorithm {
            TotpAlgorithm::Sha1 => {
                let mut mac = <Hmac<Sha1>>::new_from_slice(&self.secret).expect("hmac key");
                mac.update(&msg);
                mac.finalize().into_bytes().to_vec()
            }
            TotpAlgorithm::Sha256 => {
                let mut mac = <Hmac<Sha256>>::new_from_slice(&self.secret).expect("hmac key");
                mac.update(&msg);
                mac.finalize().into_bytes().to_vec()
            }
            TotpAlgorithm::Sha512 => {
                let mut mac = <Hmac<Sha512>>::new_from_slice(&self.secret).expect("hmac key");
                mac.update(&msg);
                mac.finalize().into_bytes().to_vec()
            }
        };

        let offset = (digest[digest.len() - 1] & 0x0f) as usize;
        let bin_code = ((digest[offset] as u32 & 0x7f) << 24)
            | ((digest[offset + 1] as u32) << 16)
            | ((digest[offset + 2] as u32) << 8)
            | (digest[offset + 3] as u32);

        let code = if self.steam {
            let mut n = bin_code;
            let mut out = String::with_capacity(5);
            for _ in 0..5 {
                let idx = (n as usize) % STEAM_ALPHABET.len();
                out.push(STEAM_ALPHABET[idx] as char);
                n /= STEAM_ALPHABET.len() as u32;
            }
            out
        } else {
            let modulo = 10u64.pow(self.digits);
            let val = (bin_code as u64) % modulo;
            format!("{:0width$}", val, width = self.digits as usize)
        };

        TotpCode {
            code,
            remaining,
            period: self.period,
        }
    }

    pub fn generate_now(&self) -> TotpCode {
        let now = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map(|d| d.as_secs())
            .unwrap_or(0);
        self.generate_at(now)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn rfc6238_sha1_vector() {
        // RFC 6238 test secret "12345678901234567890" -> Base32 GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ
        let cfg = TotpConfig::parse_uri(
            "otpauth://totp/Test:alice@example.com?secret=GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ&digits=8&period=30",
        )
        .unwrap();
        assert_eq!(cfg.generate_at(59).code, "94287082");
        assert_eq!(cfg.generate_at(1111111109).code, "07081804");
        assert_eq!(cfg.generate_at(1234567890).code, "89005924");
    }

    #[test]
    fn keepassxc_legacy_totp() {
        let cfg = TotpConfig::parse_keepassxc_legacy("JBSWY3DPEHPK3PXP", Some("30;6")).unwrap();
        let res = cfg.generate_at(0);
        assert_eq!(res.code.len(), 6);
        assert_eq!(res.period, 30);
        assert_eq!(res.remaining, 30);
    }
}
