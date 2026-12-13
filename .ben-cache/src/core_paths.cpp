#include "ben_common.hpp"

ben::String core_paths__config_dir() {
  BEN_TRACE_FN("core_paths__config_dir", "src/core_paths.ben", 5);
  BEN_TRACE_LINE(6);
  auto d = env__get_env_or(ben::String("LATCH_CONFIG_DIR"), ben::String(""));
  BEN_TRACE_LINE(7);
  if ((!d.empty())) {
    return d;
  }
  BEN_TRACE_LINE(9);
  auto base = ben::or_else(dirs__config_dir(), ben::String("."));
  BEN_TRACE_LINE(10);
  return (ben::to_str(base) + ben::String("/latch"));
}

ben::String core_paths__data_dir() {
  BEN_TRACE_FN("core_paths__data_dir", "src/core_paths.ben", 12);
  BEN_TRACE_LINE(13);
  auto d = env__get_env_or(ben::String("LATCH_DATA_DIR"), ben::String(""));
  BEN_TRACE_LINE(14);
  if ((!d.empty())) {
    return d;
  }
  BEN_TRACE_LINE(16);
  auto base = ben::or_else(dirs__data_local_dir(), ben::String("."));
  BEN_TRACE_LINE(17);
  return (ben::to_str(base) + ben::String("/latch"));
}

ben::String core_paths__cache_dir() {
  BEN_TRACE_FN("core_paths__cache_dir", "src/core_paths.ben", 19);
  BEN_TRACE_LINE(20);
  auto d = env__get_env_or(ben::String("LATCH_CACHE_DIR"), ben::String(""));
  BEN_TRACE_LINE(21);
  if ((!d.empty())) {
    return d;
  }
  BEN_TRACE_LINE(23);
  auto base = ben::or_else(dirs__cache_dir(), ben::String("."));
  BEN_TRACE_LINE(24);
  return (ben::to_str(base) + ben::String("/latch"));
}

ben::String core_paths__runtime_dir() {
  BEN_TRACE_FN("core_paths__runtime_dir", "src/core_paths.ben", 26);
  BEN_TRACE_LINE(27);
  auto d = env__get_env_or(ben::String("LATCH_RUNTIME_DIR"), ben::String(""));
  BEN_TRACE_LINE(28);
  if ((!d.empty())) {
    return d;
  }
  BEN_TRACE_LINE(30);
  auto xdg = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String(""));
  BEN_TRACE_LINE(31);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/latch"));
  }
  BEN_TRACE_LINE(33);
  return ben::String("/tmp/latch");
}

ben::String core_paths__backups_dir() {
  BEN_TRACE_FN("core_paths__backups_dir", "src/core_paths.ben", 35);
  BEN_TRACE_LINE(36);
  return (ben::to_str(core_paths__data_dir()) + ben::String("/backups"));
}

ben::String core_paths__settings_path() {
  BEN_TRACE_FN("core_paths__settings_path", "src/core_paths.ben", 38);
  BEN_TRACE_LINE(39);
  return (ben::to_str(core_paths__config_dir()) + ben::String("/settings.json"));
}

ben::String core_paths__hearth_settings_path() {
  BEN_TRACE_FN("core_paths__hearth_settings_path", "src/core_paths.ben", 41);
  BEN_TRACE_LINE(42);
  auto base = ben::or_else(dirs__config_dir(), ben::String("."));
  BEN_TRACE_LINE(43);
  return (ben::to_str(base) + ben::String("/hearth/settings.json"));
}

ben::String core_paths__portal_restore_token_path() {
  BEN_TRACE_FN("core_paths__portal_restore_token_path", "src/core_paths.ben", 45);
  BEN_TRACE_LINE(46);
  return (ben::to_str(core_paths__cache_dir()) + ben::String("/portal_restore_token"));
}

ben::String core_paths__autotype_history_path() {
  BEN_TRACE_FN("core_paths__autotype_history_path", "src/core_paths.ben", 48);
  BEN_TRACE_LINE(49);
  return (ben::to_str(core_paths__data_dir()) + ben::String("/autotype-history.json"));
}

ben::String core_paths__login_check_path() {
  BEN_TRACE_FN("core_paths__login_check_path", "src/core_paths.ben", 51);
  BEN_TRACE_LINE(52);
  return (ben::to_str(core_paths__data_dir()) + ben::String("/login-check.json"));
}

ben::String core_paths__browser_socket_path() {
  BEN_TRACE_FN("core_paths__browser_socket_path", "src/core_paths.ben", 54);
  BEN_TRACE_LINE(55);
  auto xdg = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String(""));
  BEN_TRACE_LINE(56);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/io.github.benwbooth.Latch.BrowserServer"));
  }
  BEN_TRACE_LINE(58);
  return (ben::to_str(core_paths__runtime_dir()) + ben::String("/browser.sock"));
}

ben::String core_paths__keepassxc_compat_socket_path() {
  BEN_TRACE_FN("core_paths__keepassxc_compat_socket_path", "src/core_paths.ben", 60);
  BEN_TRACE_LINE(61);
  auto xdg = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String(""));
  BEN_TRACE_LINE(62);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/app/org.keepassxc.KeePassXC/org.keepassxc.KeePassXC.BrowserServer"));
  }
  BEN_TRACE_LINE(64);
  return ben::String("/tmp/org.keepassxc.KeePassXC.BrowserServer");
}

ben::String core_paths__keepassxc_legacy_compat_socket_path() {
  BEN_TRACE_FN("core_paths__keepassxc_legacy_compat_socket_path", "src/core_paths.ben", 66);
  BEN_TRACE_LINE(67);
  auto xdg = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String(""));
  BEN_TRACE_LINE(68);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/org.keepassxc.KeePassXC.BrowserServer"));
  }
  BEN_TRACE_LINE(70);
  return ben::String("/tmp/org.keepassxc.KeePassXC.BrowserServer");
}

