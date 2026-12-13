#include "ben_common.hpp"

BrowserServer core_browser__browser_server_new() {
  BEN_TRACE_FN("core_browser__browser_server_new", "src/core_browser.ben", 23);
  BEN_TRACE_LINE(24);
  return BrowserServer{core_paths__browser_socket_path(), core_paths__keepassxc_compat_socket_path(), false};
}

ben::String core_browser___native_messaging_dirs(const ben::String& browser_id) {
  BEN_TRACE_FN("core_browser___native_messaging_dirs", "src/core_browser.ben", 30);
  BEN_TRACE_LINE(31);
  auto home = env__get_env_or(ben::String("HOME"), ben::String("/home/ben"));
  BEN_TRACE_LINE(32);
  if ((browser_id == ben::String("brave"))) {
    return (ben::to_str(home) + ben::String("/.config/BraveSoftware/Brave-Browser/NativeMessagingHosts"));
  }
  BEN_TRACE_LINE(34);
  if ((browser_id == ben::String("chrome"))) {
    return (ben::to_str(home) + ben::String("/.config/google-chrome/NativeMessagingHosts"));
  }
  BEN_TRACE_LINE(36);
  if ((browser_id == ben::String("chromium"))) {
    return (ben::to_str(home) + ben::String("/.config/chromium/NativeMessagingHosts"));
  }
  BEN_TRACE_LINE(38);
  if ((browser_id == ben::String("vivaldi"))) {
    return (ben::to_str(home) + ben::String("/.config/vivaldi/NativeMessagingHosts"));
  }
  BEN_TRACE_LINE(40);
  if ((browser_id == ben::String("edge"))) {
    return (ben::to_str(home) + ben::String("/.config/microsoft-edge/NativeMessagingHosts"));
  }
  BEN_TRACE_LINE(42);
  if ((browser_id == ben::String("firefox"))) {
    return (ben::to_str(home) + ben::String("/.mozilla/native-messaging-hosts"));
  }
  BEN_TRACE_LINE(44);
  if ((browser_id == ben::String("librewolf"))) {
    return (ben::to_str(home) + ben::String("/.librewolf/native-messaging-hosts"));
  }
  BEN_TRACE_LINE(46);
  return (ben::to_str(home) + ben::String("/.config/google-chrome/NativeMessagingHosts"));
}

bool core_browser___browser_binary_exists(const ben::String& browser_id) {
  BEN_TRACE_FN("core_browser___browser_binary_exists", "src/core_browser.ben", 48);
  BEN_TRACE_LINE(49);
  if ((browser_id == ben::String("brave"))) {
    return (((!process__which(ben::String("brave")).empty()) || (!process__which(ben::String("brave-browser")).empty())) || fs__path_exists(ben::String("/home/ben/.config/BraveSoftware")));
  }
  BEN_TRACE_LINE(51);
  if ((browser_id == ben::String("chrome"))) {
    return ((!process__which(ben::String("google-chrome")).empty()) || (!process__which(ben::String("google-chrome-stable")).empty()));
  }
  BEN_TRACE_LINE(53);
  if ((browser_id == ben::String("chromium"))) {
    return (!process__which(ben::String("chromium")).empty());
  }
  BEN_TRACE_LINE(55);
  if ((browser_id == ben::String("firefox"))) {
    return ((!process__which(ben::String("firefox")).empty()) || fs__path_exists(ben::String("/home/ben/.mozilla")));
  }
  BEN_TRACE_LINE(57);
  if ((browser_id == ben::String("librewolf"))) {
    return (!process__which(ben::String("librewolf")).empty());
  }
  BEN_TRACE_LINE(59);
  if ((browser_id == ben::String("vivaldi"))) {
    return (!process__which(ben::String("vivaldi")).empty());
  }
  BEN_TRACE_LINE(61);
  if ((browser_id == ben::String("edge"))) {
    return (!process__which(ben::String("microsoft-edge")).empty());
  }
  BEN_TRACE_LINE(63);
  return false;
}

ben::Array<BrowserInfo> core_browser__detect_browsers() {
  BEN_TRACE_FN("core_browser__detect_browsers", "src/core_browser.ben", 65);
  BEN_TRACE_LINE(66);
  auto ids = ben::make_arr_or_tup(ben::String("brave"), ben::String("chrome"), ben::String("chromium"), ben::String("firefox"), ben::String("librewolf"), ben::String("vivaldi"), ben::String("edge"));
  BEN_TRACE_LINE(67);
  auto names = ben::make_arr_or_tup(ben::String("Brave"), ben::String("Google Chrome"), ben::String("Chromium"), ben::String("Firefox"), ben::String("LibreWolf"), ben::String("Vivaldi"), ben::String("Microsoft Edge"));
  BEN_TRACE_LINE(68);
  ben::Array<BrowserInfo> out;
  BEN_TRACE_LINE(69);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(70);
  while ((i < __ben_field_or_len(ids))) {
    auto bid = ids[i];
    auto nm = names[i];
    auto dir = core_browser___native_messaging_dirs(bid);
    auto inst = fs__path_exists((ben::to_str(dir) + ben::String("/io.github.benwbooth.latch.json")));
    auto kpxc = fs__path_exists((ben::to_str(dir) + ben::String("/org.keepassxc.keepassxc_browser.json")));
    out.push_back(BrowserInfo{bid, nm, core_browser___browser_binary_exists(bid), inst, kpxc});
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(84);
  return out;
}

ben::String core_browser__proxy_binary_path() {
  BEN_TRACE_FN("core_browser__proxy_binary_path", "src/core_browser.ben", 86);
  BEN_TRACE_LINE(87);
  auto p1 = process__which(ben::String("latch-proxy"));
  BEN_TRACE_LINE(88);
  if ((!p1.empty())) {
    return p1;
  }
  BEN_TRACE_LINE(90);
  return ben::String("/home/ben/src/latch-ben/out/latch_ben");
}

bool core_browser__install_browser_manifest(const ben::String& browser_id, bool enable_latch, bool enable_kpxc) {
  BEN_TRACE_FN("core_browser__install_browser_manifest", "src/core_browser.ben", 92);
  BEN_TRACE_LINE(93);
  auto dir = core_browser___native_messaging_dirs(browser_id);
  BEN_TRACE_LINE(94);
  (void)(fs__mkdir_p(dir));
  BEN_TRACE_LINE(95);
  auto px = core_browser__proxy_binary_path();
  BEN_TRACE_LINE(96);
  auto is_ff = ((browser_id == ben::String("firefox")) || (browser_id == ben::String("librewolf")));
  BEN_TRACE_LINE(98);
  auto latch_file = (ben::to_str(dir) + ben::String("/io.github.benwbooth.latch.json"));
  BEN_TRACE_LINE(99);
  if (enable_latch) {
    auto allowed = ben::String("\"allowed_origins\":[\"chrome-extension://oboonakemofpalcgghocfoadofidjkkk/\"]");
    if (is_ff) {
      allowed = ben::String("\"allowed_extensions\":[\"latch-browser@benwbooth.github.io\"]");
    }
    auto body = json__obj(ben::make_arr_or_tup(json__kv(ben::String("name"), ben::String("io.github.benwbooth.latch")), json__kv(ben::String("description"), ben::String("Latch native messaging bridge")), json__kv(ben::String("path"), px), json__kv(ben::String("type"), ben::String("stdio")), ben::move(allowed)));
    (void)(core_security__write_text_atomic_private(latch_file, body));
  } else {
    (void)(fs__remove_file(latch_file));
  }
  BEN_TRACE_LINE(114);
  auto kpxc_file = (ben::to_str(dir) + ben::String("/org.keepassxc.keepassxc_browser.json"));
  BEN_TRACE_LINE(115);
  if (enable_kpxc) {
    auto allowed = ben::String("\"allowed_origins\":[\"chrome-extension://oboonakemofpalcgghocfoadofidjkkk/\",\"chrome-extension://pdffhmdngciaglkoonimfcmckehcpafo/\"]");
    if (is_ff) {
      allowed = ben::String("\"allowed_extensions\":[\"keepassxc-browser@keepassxc.org\"]");
    }
    auto body = json__obj(ben::make_arr_or_tup(json__kv(ben::String("name"), ben::String("org.keepassxc.keepassxc_browser")), json__kv(ben::String("description"), ben::String("Latch KeePassXC-Browser native bridge")), json__kv(ben::String("path"), px), json__kv(ben::String("type"), ben::String("stdio")), ben::move(allowed)));
    (void)(core_security__write_text_atomic_private(kpxc_file, body));
  } else {
    (void)(fs__remove_file(kpxc_file));
  }
  BEN_TRACE_LINE(129);
  return true;
}

ben::Array<Entry> core_browser__find_entries_by_url(const Vault& v, const ben::String& raw_url) {
  BEN_TRACE_FN("core_browser__find_entries_by_url", "src/core_browser.ben", 131);
  BEN_TRACE_LINE(132);
  auto host = raw_url.trim().to_lower();
  BEN_TRACE_LINE(133);
  if (ben::str_starts_with(host, ben::String("https://"))) {
    host = ben::ben_slice(host, static_cast<int64_t>(8LL), static_cast<int64_t>(host.size()));
  } else {
    if (ben::str_starts_with(host, ben::String("http://"))) {
      host = ben::ben_slice(host, static_cast<int64_t>(7LL), static_cast<int64_t>(host.size()));
    }
  }
  BEN_TRACE_LINE(137);
  auto slash = string__index_of(host, ben::String("/"));
  BEN_TRACE_LINE(138);
  if ((slash >= static_cast<int64_t>(0LL))) {
    host = ben::ben_slice(host, static_cast<int64_t>(0LL), slash);
  }
  BEN_TRACE_LINE(140);
  auto colon = string__index_of(host, ben::String(":"));
  BEN_TRACE_LINE(141);
  if ((colon >= static_cast<int64_t>(0LL))) {
    host = ben::ben_slice(host, static_cast<int64_t>(0LL), colon);
  }
  BEN_TRACE_LINE(144);
  ben::Array<Entry> out;
  BEN_TRACE_LINE(145);
  if (host.empty()) {
    return out;
  }
  BEN_TRACE_LINE(147);
  { auto __ben_iter = v.entries;
  for (const auto& e : __ben_iter) {
    if (e.in_recycle_bin) {
      continue;
    }
    auto eu = e.url.trim().to_lower();
    if ((ben::contains_any(eu, host) || (ben::contains_any(host, eu) && (!eu.empty())))) {
      out.push_back(e);
    }
  } }
  BEN_TRACE_LINE(153);
  return out;
}

