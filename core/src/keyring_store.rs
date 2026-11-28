//! Cross-platform OS Login Keychain integration for optional vault password
//! persistence:
//! - **Linux**: Freedesktop Secret Service (`oo7`, pure Rust — works with
//!   `oo7-daemon`, GNOME Keyring, and KWallet).
//! - **macOS**: Apple Keychain Services (`keyring` `apple-native`).
//! - **Windows**: Windows Credential Manager (`keyring` `windows-native`).
//!
//! Disabled when `LATCH_NO_KEYRING` is set (for isolated tests).

use anyhow::Result;
use std::path::Path;
use zeroize::Zeroizing;

#[allow(dead_code)]
const SERVICE: &str = "io.github.benwbooth.latch";

fn disabled() -> bool {
    std::env::var_os("LATCH_NO_KEYRING").is_some()
}

fn canonical_vault_key(path: &Path) -> String {
    std::fs::canonicalize(path)
        .unwrap_or_else(|_| path.to_path_buf())
        .to_string_lossy()
        .into_owned()
}

pub fn supported() -> bool {
    !disabled() && cfg!(any(target_os = "linux", target_os = "macos", target_os = "windows"))
}

pub fn store_password(vault_path: &Path, vault_name: &str, password: &str) -> Result<()> {
    if disabled() || password.is_empty() {
        return Ok(());
    }
    let key = canonical_vault_key(vault_path);
    platform::store(&key, vault_name, password)
}

pub fn load_password(vault_path: &Path) -> Result<Option<Zeroizing<String>>> {
    if disabled() {
        return Ok(None);
    }
    let key = canonical_vault_key(vault_path);
    platform::load(&key)
}

pub fn has_password(vault_path: &Path) -> bool {
    load_password(vault_path)
        .ok()
        .flatten()
        .is_some_and(|s| !s.is_empty())
}

pub fn delete_password(vault_path: &Path) -> Result<()> {
    if disabled() {
        return Ok(());
    }
    let key = canonical_vault_key(vault_path);
    platform::delete(&key)
}

pub fn delete_all_passwords(known_paths: &[String]) -> Result<()> {
    if disabled() {
        return Ok(());
    }
    platform::delete_all(known_paths)
}

#[cfg(target_os = "linux")]
mod platform {
    use super::SERVICE;
    use anyhow::{anyhow, Result};
    use std::collections::HashMap;
    use zeroize::Zeroizing;

    fn run_async<F: std::future::Future<Output = Result<T>>, T>(fut: F) -> Result<T> {
        futures_lite::future::block_on(fut)
    }

    fn attrs<'a>(vault_key: &'a str) -> HashMap<&'static str, &'a str> {
        HashMap::from([
            ("application", SERVICE),
            ("kind", "vault-password"),
            ("vault", vault_key),
        ])
    }

    async fn default_collection<'a>(
        service: &'a oo7::dbus::Service<'a>,
    ) -> Result<oo7::dbus::Collection<'a>> {
        let collection = service
            .default_collection()
            .await
            .map_err(|e| anyhow!("Secret Service default collection unavailable: {e}"))?;
        if collection.is_locked().await.unwrap_or(false) {
            collection
                .unlock(None)
                .await
                .map_err(|e| anyhow!("Could not unlock login keychain: {e}"))?;
        }
        Ok(collection)
    }

    pub fn store(vault_key: &str, vault_name: &str, password: &str) -> Result<()> {
        let label = if vault_name.trim().is_empty() {
            "Latch Vault".to_string()
        } else {
            format!("Latch Vault ({vault_name})")
        };
        let key = vault_key.to_string();
        let pw = password.to_string();
        run_async(async move {
            let service = oo7::dbus::Service::new().await?;
            let collection = default_collection(&service).await?;
            collection
                .create_item(&label, &attrs(&key), pw, true, None)
                .await?;
            Ok(())
        })
    }

    pub fn load(vault_key: &str) -> Result<Option<Zeroizing<String>>> {
        let key = vault_key.to_string();
        run_async(async move {
            let service = oo7::dbus::Service::new().await?;
            let collection = default_collection(&service).await?;
            let items = collection.search_items(&attrs(&key)).await?;
            let Some(item) = items.into_iter().next() else {
                return Ok(None);
            };
            if item.is_locked().await.unwrap_or(false) {
                item.unlock(None).await?;
            }
            let secret = item.secret().await?;
            let text = String::from_utf8(secret.as_bytes().to_vec())?;
            if text.is_empty() {
                Ok(None)
            } else {
                Ok(Some(Zeroizing::new(text)))
            }
        })
    }

    pub fn delete(vault_key: &str) -> Result<()> {
        let key = vault_key.to_string();
        run_async(async move {
            let service = oo7::dbus::Service::new().await?;
            let collection = default_collection(&service).await?;
            let items = collection.search_items(&attrs(&key)).await?;
            for item in items {
                let _ = item.delete(None).await;
            }
            Ok(())
        })
    }

    pub fn delete_all(_known_paths: &[String]) -> Result<()> {
        run_async(async move {
            let service = oo7::dbus::Service::new().await?;
            let collection = default_collection(&service).await?;
            let all = HashMap::from([("application", SERVICE), ("kind", "vault-password")]);
            let items = collection.search_items(&all).await?;
            for item in items {
                let _ = item.delete(None).await;
            }
            Ok(())
        })
    }
}

#[cfg(any(target_os = "macos", target_os = "windows"))]
mod platform {
    use super::SERVICE;
    use anyhow::Result;
    use zeroize::Zeroizing;

    pub fn store(vault_key: &str, _vault_name: &str, password: &str) -> Result<()> {
        let entry = keyring::Entry::new(SERVICE, vault_key)?;
        entry.set_password(password)?;
        Ok(())
    }

    pub fn load(vault_key: &str) -> Result<Option<Zeroizing<String>>> {
        let entry = keyring::Entry::new(SERVICE, vault_key)?;
        match entry.get_password() {
            Ok(pw) if !pw.is_empty() => Ok(Some(Zeroizing::new(pw))),
            Ok(_) | Err(keyring::Error::NoEntry) => Ok(None),
            Err(e) => Err(e.into()),
        }
    }

    pub fn delete(vault_key: &str) -> Result<()> {
        let entry = keyring::Entry::new(SERVICE, vault_key)?;
        match entry.delete_credential() {
            Ok(()) | Err(keyring::Error::NoEntry) => Ok(()),
            Err(e) => Err(e.into()),
        }
    }

    pub fn delete_all(known_paths: &[String]) -> Result<()> {
        for p in known_paths {
            let _ = delete(p);
        }
        Ok(())
    }
}

#[cfg(not(any(target_os = "linux", target_os = "macos", target_os = "windows")))]
mod platform {
    use anyhow::Result;
    use zeroize::Zeroizing;
    pub fn store(_vault_key: &str, _vault_name: &str, _password: &str) -> Result<()> {
        Ok(())
    }
    pub fn load(_vault_key: &str) -> Result<Option<Zeroizing<String>>> {
        Ok(None)
    }
    pub fn delete(_vault_key: &str) -> Result<()> {
        Ok(())
    }
    pub fn delete_all(_known_paths: &[String]) -> Result<()> {
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "probes live OS keyring round-trip"]
    fn live_keyring_roundtrip() {
        let p = std::path::Path::new("/tmp/latch-keyring-probe-test.kdbx");
        eprintln!("step 1: load before store");
        let before = load_password(p).expect("load before");
        eprintln!("before: {:?}", before.as_deref());
        eprintln!("step 2: store");
        store_password(p, "Latch Probe", "probe-secret-123").expect("store");
        eprintln!("step 3: load after store");
        let after = load_password(p).expect("load after");
        assert_eq!(after.as_deref().map(String::as_str), Some("probe-secret-123"));
        eprintln!("step 4: delete");
        delete_password(p).expect("delete");
        eprintln!("step 5: load after delete");
        let gone = load_password(p).expect("load after delete");
        assert!(gone.is_none());
        eprintln!("ALL OK");
    }
}
