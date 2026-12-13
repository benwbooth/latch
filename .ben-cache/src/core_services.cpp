#include "ben_common.hpp"

bool core_services__system_auth_supported() {
  BEN_TRACE_FN("core_services__system_auth_supported", "src/core_services.ben", 21);
  BEN_TRACE_LINE(22);
  return (((!process__which(ben::String("pkexec")).empty()) || (!process__which(ben::String("fprintd-verify")).empty())) || (!process__which(ben::String("busctl")).empty()));
}

bool core_services__keyring_supported() {
  BEN_TRACE_FN("core_services__keyring_supported", "src/core_services.ben", 24);
  BEN_TRACE_LINE(25);
  if ((!env__get_env_or(ben::String("LATCH_NO_KEYRING"), ben::String("")).empty())) {
    return false;
  }
  BEN_TRACE_LINE(27);
  if ((!process__which(ben::String("secret-tool")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(29);
  if ((!process__which(ben::String("busctl")).empty())) {
    auto r = process__run_cmd(ben::String("busctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("status"), ben::String("org.freedesktop.secrets")));
    return static_cast<bool>(r);
  }
  BEN_TRACE_LINE(32);
  return false;
}

bool core_services__keyring_store_password(const ben::String& vault_path, const ben::String& pw) {
  BEN_TRACE_FN("core_services__keyring_store_password", "src/core_services.ben", 34);
  BEN_TRACE_LINE(35);
  if (((!core_services__keyring_supported()) || pw.empty())) {
    return false;
  }
  BEN_TRACE_LINE(37);
  if (process__which(ben::String("secret-tool")).empty()) {
    return false;
  }
  BEN_TRACE_LINE(39);
  env__set_env(ben::String("LATCH_KR_PW"), pw);
  BEN_TRACE_LINE(40);
  auto res = process__run_sh((ben::String("printf '%s' \"$LATCH_KR_PW\" | secret-tool store --label=\"Latch: ") + ben::to_str(vault_path) + ben::String("\" application latch vault \"") + ben::to_str(vault_path) + ben::String("\"")));
  BEN_TRACE_LINE(41);
  env__set_env(ben::String("LATCH_KR_PW"), ben::String(""));
  BEN_TRACE_LINE(42);
  return static_cast<bool>(res);
}

void core_services__keyring_clear_passwords() {
  BEN_TRACE_FN("core_services__keyring_clear_passwords", "src/core_services.ben", 44);
  BEN_TRACE_LINE(45);
  if (core_services__keyring_supported()) {
    (void)(process__run_cmd(ben::String("secret-tool"), ben::make_arr_or_tup(ben::String("clear"), ben::String("application"), ben::String("latch"))));
  }
  BEN_TRACE_LINE(47);
  ben::Unit{};
}

bool core_services__quick_unlock_authenticate(const ben::String& method) {
  BEN_TRACE_FN("core_services__quick_unlock_authenticate", "src/core_services.ben", 49);
  BEN_TRACE_LINE(50);
  if ((method == ben::String("fingerprint"))) {
    if ((!process__which(ben::String("fprintd-verify")).empty())) {
      auto r = process__run_cmd(ben::String("fprintd-verify"), {});
      return static_cast<bool>(r);
    }
  }
  BEN_TRACE_LINE(54);
  if ((!process__which(ben::String("busctl")).empty())) {
    auto r = process__run_cmd(ben::String("busctl"), ben::make_arr_or_tup(ben::String("--system"), ben::String("status"), ben::String("org.freedesktop.PolicyKit1")));
    return static_cast<bool>(r);
  }
  BEN_TRACE_LINE(57);
  return false;
}

bool core_services__copy_to_clipboard(const ben::String& text, bool is_secret, int64_t clear_secs) {
  BEN_TRACE_FN("core_services__copy_to_clipboard", "src/core_services.ben", 59);
  BEN_TRACE_LINE(60);
  if (text.empty()) {
    return false;
  }
  BEN_TRACE_LINE(62);
  if ((!process__which(ben::String("wl-copy")).empty())) {
    auto escaped = string__replace_all(text, ben::make_arr_or_tup(ben::String("'"), ben::String("'\\''")));
    if (is_secret) {
      auto cmd = (ben::String("printf '%s' '") + ben::to_str(escaped) + ben::String("' | wl-copy --type text/plain"));
      if ((clear_secs > static_cast<int64_t>(0LL))) {
        cmd = (ben::String("printf '%s' '") + ben::to_str(escaped) + ben::String("' | wl-copy && (sleep ") + ben::to_str(clear_secs) + ben::String("; wl-copy --clear) >/dev/null 2>&1 &"));
      }
      (void)(process__run_sh(cmd));
    } else {
      (void)(process__run_sh((ben::String("printf '%s' '") + ben::to_str(escaped) + ben::String("' | wl-copy"))));
    }
    return true;
  }
  BEN_TRACE_LINE(72);
  if ((!process__which(ben::String("xclip")).empty())) {
    auto escaped = string__replace_all(text, ben::make_arr_or_tup(ben::String("'"), ben::String("'\\''")));
    (void)(process__run_sh((ben::String("printf '%s' '") + ben::to_str(escaped) + ben::String("' | xclip -selection clipboard"))));
    return true;
  }
  BEN_TRACE_LINE(76);
  return false;
}

void core_services__open_external_url(const ben::String& raw_url) {
  BEN_TRACE_FN("core_services__open_external_url", "src/core_services.ben", 78);
  BEN_TRACE_LINE(79);
  auto u = raw_url.trim();
  BEN_TRACE_LINE(80);
  if (u.empty()) {
    return;
  }
  BEN_TRACE_LINE(82);
  if ((!process__which(ben::String("xdg-open")).empty())) {
    (void)(process__run_sh((ben::String("xdg-open '") + ben::to_str(string__replace_all(u, ben::make_arr_or_tup(ben::String("'"), ben::String("'\\''")))) + ben::String("' >/dev/null 2>&1 &"))));
  }
  BEN_TRACE_LINE(84);
  ben::Unit{};
}

ben::String core_services__email_codes_recent(const ben::String& host, int64_t since_secs) {
  BEN_TRACE_FN("core_services__email_codes_recent", "src/core_services.ben", 86);
  BEN_TRACE_LINE(87);
  if (process__which(ben::String("busctl")).empty()) {
    return ben::String("");
  }
  BEN_TRACE_LINE(89);
  auto res = process__run_cmd(ben::String("busctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("call"), ben::String("org.craft.Almanac.Codes"), ben::String("/Codes"), ben::String("org.craft.Almanac.Codes"), ben::String("RecentCode"), ben::String("sx"), host, ben::to_str(since_secs)));
  BEN_TRACE_LINE(90);
  if ((!static_cast<bool>(res))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(92);
  auto out = res.unwrap().trim();
  BEN_TRACE_LINE(93);
  auto q1 = string__index_of(out, ben::String("\""));
  BEN_TRACE_LINE(94);
  if ((q1 >= static_cast<int64_t>(0LL))) {
    auto rest = ben::ben_slice(out, (q1 + static_cast<int64_t>(1LL)), static_cast<int64_t>(out.size()));
    if (ben::str_ends_with(rest, ben::String("\""))) {
      rest = ben::ben_slice(rest, static_cast<int64_t>(0LL), (__ben_field_or_len(rest) - static_cast<int64_t>(1LL)));
    }
    return string__replace(rest, ben::make_arr_or_tup(ben::String("\\\""), ben::String("\"")));
  }
  BEN_TRACE_LINE(99);
  return ben::String("");
}

ben::String core_services__fetch_signin_code(const ben::String& site, int64_t minutes) {
  BEN_TRACE_FN("core_services__fetch_signin_code", "src/core_services.ben", 101);
  BEN_TRACE_LINE(102);
  auto mins = minutes;
  BEN_TRACE_LINE(103);
  if ((mins <= static_cast<int64_t>(0LL))) {
    mins = static_cast<int64_t>(10LL);
  }
  BEN_TRACE_LINE(105);
  auto since = (ben::time_unix_secs() - (mins * static_cast<int64_t>(60LL)));
  BEN_TRACE_LINE(106);
  auto ec = core_services__email_codes_recent(site, since);
  BEN_TRACE_LINE(107);
  if ((!ec.empty())) {
    auto jv = core_json__parse_json(ec);
    auto c = core_json__j_str_or(core_json__j_get(jv, ben::String("code")), ben::String(""));
    if ((!c.empty())) {
      auto frm = core_json__j_str_or(core_json__j_get(jv, ben::String("from")), ben::String("email"));
      return (ben::to_str(c) + ben::String(" (from ") + ben::to_str(frm) + ben::String(")"));
    }
  }
  BEN_TRACE_LINE(113);
  return ben::String("");
}

ben::Array<LoginCheckItem> core_services__audit_vault_logins(const Vault& v) {
  BEN_TRACE_FN("core_services__audit_vault_logins", "src/core_services.ben", 115);
  BEN_TRACE_LINE(116);
  ben::Array<LoginCheckItem> out;
  BEN_TRACE_LINE(117);
  ben::Array<ben::String> pws;
  BEN_TRACE_LINE(118);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if ((!e.in_recycle_bin)) {
      pws.push_back(e.password);
    }
  } }
  BEN_TRACE_LINE(121);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if (e.in_recycle_bin) {
      continue;
    }
    int64_t dup_count = static_cast<int64_t>(0LL);
    { auto __ben_iter = pws;
    for (const auto& p : __ben_iter) {
      if (((!e.password.empty()) && (p == e.password))) {
        dup_count += static_cast<int64_t>(1LL);
      }
    } }
    auto st = core_generator__evaluate_strength(e.password);
    auto status = ben::String("ok");
    auto detail = (ben::String("Strong (") + ben::to_str(st.entropy_bits) + ben::String(" bits)"));
    if (e.password.empty()) {
      status = ben::String("missing");
      detail = ben::String("No password saved");
    } else {
      if ((dup_count > static_cast<int64_t>(1LL))) {
        status = ben::String("reused");
        detail = (ben::String("Password reused across ") + ben::to_str(dup_count) + ben::String(" entries"));
      } else {
        if ((st.score <= static_cast<int64_t>(1LL))) {
          status = ben::String("weak");
          detail = (ben::String("Weak password (") + ben::to_str(st.entropy_bits) + ben::String(" bits)"));
        } else {
          if ((e.totp_uri.empty() && (!e.url.empty()))) {
            status = ben::String("no-2fa");
            detail = ben::String("Strong password; no 2FA TOTP configured");
          }
        }
      }
    }
    out.push_back(LoginCheckItem{e.uuid, e.title, e.url, status, detail, ben::to_str(ben::time_unix_secs())});
  } }
  BEN_TRACE_LINE(151);
  return out;
}

bool core_services__tray_supported() {
  BEN_TRACE_FN("core_services__tray_supported", "src/core_services.ben", 153);
  BEN_TRACE_LINE(154);
  return (!process__which(ben::String("busctl")).empty());
}

