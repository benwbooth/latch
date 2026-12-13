#include "ben_common.hpp"

int64_t core_totp___b32_val(int64_t c) {
  BEN_TRACE_FN("core_totp___b32_val", "src/core_totp.ben", 19);
  BEN_TRACE_LINE(20);
  if (((c >= static_cast<int64_t>(65LL)) && (c <= static_cast<int64_t>(90LL)))) {
    return (c - static_cast<int64_t>(65LL));
  }
  BEN_TRACE_LINE(22);
  if (((c >= static_cast<int64_t>(97LL)) && (c <= static_cast<int64_t>(122LL)))) {
    return (c - static_cast<int64_t>(97LL));
  }
  BEN_TRACE_LINE(24);
  if (((c >= static_cast<int64_t>(50LL)) && (c <= static_cast<int64_t>(55LL)))) {
    return ((c - static_cast<int64_t>(50LL)) + static_cast<int64_t>(26LL));
  }
  BEN_TRACE_LINE(26);
  BEN_TRACE_LINE(26);
  return (-static_cast<int64_t>(1LL));
}

ben::Result<ben::Array<int64_t>, ParseError> core_totp__decode_base32_secret(const ben::String& raw) {
  BEN_TRACE_FN("core_totp__decode_base32_secret", "src/core_totp.ben", 28);
  BEN_TRACE_LINE(29);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(30);
  int64_t acc = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(31);
  int64_t bits = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(32);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(33);
  auto n = __ben_field_or_len(raw);
  BEN_TRACE_LINE(34);
  while ((i < n)) {
    auto c = ben::str_byte_at(raw, i);
    if (((((((c == static_cast<int64_t>(32LL)) || (c == static_cast<int64_t>(9LL))) || (c == static_cast<int64_t>(10LL))) || (c == static_cast<int64_t>(13LL))) || (c == static_cast<int64_t>(45LL))) || (c == static_cast<int64_t>(61LL)))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    auto v = core_totp___b32_val(c);
    if ((v < static_cast<int64_t>(0LL))) {
      return __ben_try_err(ben::String("invalid Base32 TOTP secret"));
    }
    acc = ((acc << static_cast<int64_t>(5LL)) | v);
    bits += static_cast<int64_t>(5LL);
    if ((bits >= static_cast<int64_t>(8LL))) {
      bits -= static_cast<int64_t>(8LL);
      out.push_back(((acc >> bits) & static_cast<int64_t>(255LL)));
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(48);
  if (out.empty()) {
    return __ben_try_err(ben::String("empty TOTP secret"));
  }
  BEN_TRACE_LINE(50);
  return out;
}

ben::String core_totp___url_decode(const ben::String& s) {
  BEN_TRACE_FN("core_totp___url_decode", "src/core_totp.ben", 52);
  BEN_TRACE_LINE(53);
  auto out = ben::String("");
  BEN_TRACE_LINE(54);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(55);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(56);
  while ((i < n)) {
    auto c = ben::str_byte_at(s, i);
    if ((c == static_cast<int64_t>(43LL))) {
      out += ben::String(" ");
      i += static_cast<int64_t>(1LL);
    } else {
      if (((c == static_cast<int64_t>(37LL)) && ((i + static_cast<int64_t>(2LL)) < n))) {
        auto b = core_crypto__bytes_from_hex(ben::ben_slice(s, (i + static_cast<int64_t>(1LL)), (i + static_cast<int64_t>(3LL))));
        if ((__ben_field_or_len(b) == static_cast<int64_t>(1LL))) {
          out += ben::str_from_byte(ben::get_idx<0>(b));
          i += static_cast<int64_t>(3LL);
        } else {
          out += ben::String("%");
          i += static_cast<int64_t>(1LL);
        }
      } else {
        out += ben::str_from_byte(c);
        i += static_cast<int64_t>(1LL);
      }
    }
  }
  BEN_TRACE_LINE(72);
  return out;
}

ben::Result<TotpConfig, ParseError> core_totp__parse_totp_uri(const ben::String& raw_in) {
  BEN_TRACE_FN("core_totp__parse_totp_uri", "src/core_totp.ben", 74);
  BEN_TRACE_LINE(75);
  auto trimmed = raw_in.trim();
  BEN_TRACE_LINE(76);
  auto low = trimmed.to_lower();
  BEN_TRACE_LINE(77);
  if ((!ben::str_starts_with(low, ben::String("otpauth://")))) {
    auto __try_sec = core_totp__decode_base32_secret(trimmed);
    if (!__try_sec) return __ben_try_err(__try_sec.error());
    auto sec = ben::move(*__try_sec);
    return TotpConfig{ben::move(sec), static_cast<int64_t>(6LL), static_cast<int64_t>(30LL), ben::String("SHA1"), false};
  }
  BEN_TRACE_LINE(81);
  auto qidx = string__index_of(trimmed, ben::String("?"));
  BEN_TRACE_LINE(82);
  if ((qidx < static_cast<int64_t>(0LL))) {
    return __ben_try_err(ben::String("otpauth URI missing query parameters"));
  }
  BEN_TRACE_LINE(84);
  auto query = ben::ben_slice(trimmed, (qidx + static_cast<int64_t>(1LL)), static_cast<int64_t>(trimmed.size()));
  BEN_TRACE_LINE(85);
  auto sec_str = ben::String("");
  BEN_TRACE_LINE(86);
  int64_t digits = static_cast<int64_t>(6LL);
  BEN_TRACE_LINE(87);
  int64_t period = static_cast<int64_t>(30LL);
  BEN_TRACE_LINE(88);
  auto algo = ben::String("SHA1");
  BEN_TRACE_LINE(89);
  auto steam = false;
  BEN_TRACE_LINE(91);
  { auto __ben_iter = ben::str_split(query, ben::String("&"));
  for (const auto& pair : __ben_iter) {
    auto eq = string__index_of(pair, ben::String("="));
    if ((eq <= static_cast<int64_t>(0LL))) {
      continue;
    }
    auto k = core_totp___url_decode(ben::ben_slice(pair, static_cast<int64_t>(0LL), eq)).to_lower();
    auto v = core_totp___url_decode(ben::ben_slice(pair, (eq + static_cast<int64_t>(1LL)), static_cast<int64_t>(pair.size())));
    if ((k == ben::String("secret"))) {
      sec_str = v;
    } else {
      if ((k == ben::String("digits"))) {
        auto d = string__parse_i64(v, static_cast<int64_t>(6LL));
        if (((d >= static_cast<int64_t>(4LL)) && (d <= static_cast<int64_t>(10LL)))) {
          digits = d;
        }
      } else {
        if ((k == ben::String("period"))) {
          auto p = string__parse_i64(v, static_cast<int64_t>(30LL));
          if ((p > static_cast<int64_t>(0LL))) {
            period = p;
          }
        } else {
          if ((k == ben::String("algorithm"))) {
            auto u = v.to_upper();
            if (((u == ben::String("SHA256")) || (u == ben::String("SHA512")))) {
              algo = u;
            } else {
              algo = ben::String("SHA1");
            }
          } else {
            if (((k == ben::String("encoder")) && (v.to_lower() == ben::String("steam")))) {
              steam = true;
              digits = static_cast<int64_t>(5LL);
            }
          }
        }
      }
    }
  } }
  BEN_TRACE_LINE(117);
  if (sec_str.empty()) {
    return __ben_try_err(ben::String("otpauth URI missing secret"));
  }
  BEN_TRACE_LINE(119);
  auto __try_sec = core_totp__decode_base32_secret(sec_str);
  if (!__try_sec) return __ben_try_err(__try_sec.error());
  auto sec = ben::move(*__try_sec);
  BEN_TRACE_LINE(120);
  return TotpConfig{ben::move(sec), digits, period, ben::move(algo), steam};
}

ben::Result<TotpConfig, ParseError> core_totp__parse_keepassxc_legacy(const ben::String& seed, const ben::String& settings) {
  BEN_TRACE_FN("core_totp__parse_keepassxc_legacy", "src/core_totp.ben", 122);
  BEN_TRACE_LINE(123);
  auto __try_sec = core_totp__decode_base32_secret(seed);
  if (!__try_sec) return __ben_try_err(__try_sec.error());
  auto sec = ben::move(*__try_sec);
  BEN_TRACE_LINE(124);
  int64_t period = static_cast<int64_t>(30LL);
  BEN_TRACE_LINE(125);
  int64_t digits = static_cast<int64_t>(6LL);
  BEN_TRACE_LINE(126);
  auto steam = false;
  BEN_TRACE_LINE(127);
  if ((!settings.empty())) {
    auto parts = ben::str_split(settings, ben::String(";"));
    if ((__ben_field_or_len(parts) >= static_cast<int64_t>(1LL))) {
      auto p = string__parse_i64(ben::get_idx<0>(parts), static_cast<int64_t>(30LL));
      if ((p > static_cast<int64_t>(0LL))) {
        period = ben::move(p);
      }
    }
    if ((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL))) {
      auto dstr = ben::get_idx<1>(parts).trim().to_upper();
      if ((dstr == ben::String("S"))) {
        steam = true;
        digits = static_cast<int64_t>(5LL);
      } else {
        auto d = string__parse_i64(dstr, static_cast<int64_t>(6LL));
        if (((d >= static_cast<int64_t>(4LL)) && (d <= static_cast<int64_t>(10LL)))) {
          digits = ben::move(d);
        }
      }
    }
  }
  BEN_TRACE_LINE(142);
  return TotpConfig{ben::move(sec), digits, period, ben::String("SHA1"), steam};
}

TotpCode core_totp__generate_at(const TotpConfig& cfg, int64_t unix_secs) {
  BEN_TRACE_FN("core_totp__generate_at", "src/core_totp.ben", 144);
  BEN_TRACE_LINE(145);
  auto period = cfg.period;
  BEN_TRACE_LINE(146);
  if ((period <= static_cast<int64_t>(0LL))) {
    period = static_cast<int64_t>(30LL);
  }
  BEN_TRACE_LINE(148);
  auto counter = (unix_secs / period);
  BEN_TRACE_LINE(149);
  auto remaining = (period - (unix_secs % period));
  BEN_TRACE_LINE(151);
  ben::Array<int64_t> msg;
  BEN_TRACE_LINE(152);
  int64_t bi = static_cast<int64_t>(7LL);
  BEN_TRACE_LINE(153);
  while ((bi >= static_cast<int64_t>(0LL))) {
    msg.push_back(((counter >> (bi * static_cast<int64_t>(8LL))) & static_cast<int64_t>(255LL)));
    bi -= static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(157);
  ben::Array<int64_t> digest;
  BEN_TRACE_LINE(158);
  if ((cfg.algorithm == ben::String("SHA256"))) {
    digest = core_crypto__hmac_sha256_bytes(cfg.secret, msg);
  } else {
    if ((cfg.algorithm == ben::String("SHA512"))) {
      digest = core_crypto__hmac_sha512_bytes(cfg.secret, msg);
    } else {
      digest = core_crypto__hmac_sha1_bytes(cfg.secret, msg);
    }
  }
  BEN_TRACE_LINE(165);
  if ((__ben_field_or_len(digest) < static_cast<int64_t>(20LL))) {
    return TotpCode{ben::String("000000"), remaining, period};
  }
  BEN_TRACE_LINE(168);
  auto off = (digest[(__ben_field_or_len(digest) - static_cast<int64_t>(1LL))] & static_cast<int64_t>(15LL));
  BEN_TRACE_LINE(169);
  auto bin = (((((digest[off] & static_cast<int64_t>(127LL)) << static_cast<int64_t>(24LL)) | ((digest[(off + static_cast<int64_t>(1LL))] & static_cast<int64_t>(255LL)) << static_cast<int64_t>(16LL))) | ((digest[(off + static_cast<int64_t>(2LL))] & static_cast<int64_t>(255LL)) << static_cast<int64_t>(8LL))) | (digest[(off + static_cast<int64_t>(3LL))] & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(171);
  if (cfg.steam) {
    auto alpha = ben::String("23456789BCDFGHJKMNPQRTVWXY");
    auto v = ben::move(bin);
    auto code = ben::String("");
    int64_t k = static_cast<int64_t>(0LL);
    while ((k < static_cast<int64_t>(5LL))) {
      auto idx = (v % static_cast<int64_t>(26LL));
      code += ben::str_from_byte(ben::str_byte_at(alpha, idx));
      v = (v / static_cast<int64_t>(26LL));
      k += static_cast<int64_t>(1LL);
    }
    return TotpCode{ben::move(code), remaining, period};
  }
  BEN_TRACE_LINE(183);
  int64_t mod_v = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(184);
  int64_t di = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(185);
  while ((di < cfg.digits)) {
    mod_v = (mod_v * static_cast<int64_t>(10LL));
    di += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(188);
  auto num = (bin % mod_v);
  BEN_TRACE_LINE(189);
  auto s = ben::to_str(num);
  BEN_TRACE_LINE(190);
  while ((__ben_field_or_len(s) < cfg.digits)) {
    s = (ben::String("0") + ben::to_str(s));
  }
  BEN_TRACE_LINE(192);
  return TotpCode{ben::move(s), ben::move(remaining), ben::move(period)};
}

TotpCode core_totp__generate_now(const TotpConfig& cfg) {
  BEN_TRACE_FN("core_totp__generate_now", "src/core_totp.ben", 194);
  BEN_TRACE_LINE(195);
  return core_totp__generate_at(cfg, ben::time_unix_secs());
}

