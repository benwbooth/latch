#include "ben_common.hpp"

AppSettings core_config__settings_default() {
  BEN_TRACE_FN("core_config__settings_default", "src/core_config.ben", 53);
  BEN_TRACE_LINE(54);
  return AppSettings{false, false, ben::String("auto"), static_cast<int64_t>(600LL), true, true, static_cast<int64_t>(20LL), true, true, true, false, true, true, true, ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}"), ben::String("Super+P"), ben::String("Super+K"), {}, {}};
}

AppSettings core_config__settings_load() {
  BEN_TRACE_FN("core_config__settings_load", "src/core_config.ben", 76);
  BEN_TRACE_LINE(77);
  auto st = core_config__settings_default();
  BEN_TRACE_LINE(78);
  auto p = core_paths__settings_path();
  BEN_TRACE_LINE(79);
  if ((!fs__path_exists(p))) {
    return st;
  }
  BEN_TRACE_LINE(81);
  auto raw = ben::or_else(fs__read_text(p), ben::String(""));
  BEN_TRACE_LINE(82);
  if (raw.trim().empty()) {
    return st;
  }
  BEN_TRACE_LINE(84);
  auto jv = core_json__parse_json(raw);
  BEN_TRACE_LINE(85);
  if ((core_json__j_kind(jv) != ben::String("obj"))) {
    return st;
  }
  BEN_TRACE_LINE(88);
  st.quick_unlock = core_json__j_bool_or(core_json__j_get(jv, ben::String("quick_unlock")), false);
  BEN_TRACE_LINE(89);
  st.save_password_in_keyring = core_json__j_bool_or(core_json__j_get(jv, ben::String("save_password_in_keyring")), false);
  BEN_TRACE_LINE(90);
  st.appearance = core_json__j_str_or(core_json__j_get(jv, ben::String("appearance")), ben::String("auto"));
  BEN_TRACE_LINE(91);
  st.auto_lock_secs = core_json__j_int_or(core_json__j_get(jv, ben::String("auto_lock_secs")), static_cast<int64_t>(600LL));
  BEN_TRACE_LINE(92);
  st.lock_on_screen_lock = core_json__j_bool_or(core_json__j_get(jv, ben::String("lock_on_screen_lock")), true);
  BEN_TRACE_LINE(93);
  st.lock_on_sleep = core_json__j_bool_or(core_json__j_get(jv, ben::String("lock_on_sleep")), true);
  BEN_TRACE_LINE(94);
  st.clipboard_clear_secs = core_json__j_int_or(core_json__j_get(jv, ben::String("clipboard_clear_secs")), static_cast<int64_t>(20LL));
  BEN_TRACE_LINE(95);
  st.close_to_tray = core_json__j_bool_or(core_json__j_get(jv, ben::String("close_to_tray")), true);
  BEN_TRACE_LINE(96);
  st.lock_on_close = core_json__j_bool_or(core_json__j_get(jv, ben::String("lock_on_close")), true);
  BEN_TRACE_LINE(97);
  st.minimize_to_tray = core_json__j_bool_or(core_json__j_get(jv, ben::String("minimize_to_tray")), true);
  BEN_TRACE_LINE(98);
  st.start_minimized = core_json__j_bool_or(core_json__j_get(jv, ben::String("start_minimized")), false);
  BEN_TRACE_LINE(99);
  st.browser_integration = core_json__j_bool_or(core_json__j_get(jv, ben::String("browser_integration")), true);
  BEN_TRACE_LINE(100);
  st.keepassxc_compat_socket = core_json__j_bool_or(core_json__j_get(jv, ben::String("keepassxc_compat_socket")), true);
  BEN_TRACE_LINE(101);
  st.browser_confirm_access = core_json__j_bool_or(core_json__j_get(jv, ben::String("browser_confirm_access")), true);
  BEN_TRACE_LINE(102);
  st.default_autotype_sequence = core_json__j_str_or(core_json__j_get(jv, ben::String("default_autotype_sequence")), ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}"));
  BEN_TRACE_LINE(103);
  st.global_autotype_hotkey = core_json__j_str_or(core_json__j_get(jv, ben::String("global_autotype_hotkey")), ben::String("Super+P"));
  BEN_TRACE_LINE(104);
  st.global_lock_hotkey = core_json__j_str_or(core_json__j_get(jv, ben::String("global_lock_hotkey")), ben::String("Super+K"));
  BEN_TRACE_LINE(106);
  auto rv_arr = core_json__j_get(jv, ben::String("recent_vaults"));
  BEN_TRACE_LINE(107);
  if ((core_json__j_kind(rv_arr) == ben::String("arr"))) {
    { auto __ben_iter = core_json__j_items(rv_arr);
    for (const auto& item : __ben_iter) {
      auto vp = core_json__j_str_or(core_json__j_get(item, ben::String("path")), ben::String(""));
      if ((!vp.empty())) {
        auto kf = core_json__j_str_or(core_json__j_get(item, ben::String("keyfile")), ben::String(""));
        auto nm = core_json__j_str_or(core_json__j_get(item, ben::String("name")), ben::String(""));
        auto lo = core_json__j_str_or(core_json__j_get(item, ben::String("last_opened")), ben::String(""));
        st.recent_vaults.push_back(RecentVault{vp, kf, nm, lo});
      }
    } }
  }
  BEN_TRACE_LINE(116);
  auto cl_obj = core_json__j_get(jv, ben::String("cloud_links"));
  BEN_TRACE_LINE(117);
  if ((core_json__j_kind(cl_obj) == ben::String("obj"))) {
    { auto __ben_iter = core_json__j_keys(cl_obj);
    for (const auto& ck : __ben_iter) {
      auto v = core_json__j_get(cl_obj, ck);
      auto rem = core_json__j_str_or(core_json__j_get(v, ben::String("remote")), ben::String(""));
      auto rp = core_json__j_str_or(core_json__j_get(v, ben::String("remote_path")), ben::String(""));
      if ((!rem.empty())) {
        st.cloud_links.push_back(CloudSyncLink{ck, rem, core_json__j_str_or(core_json__j_get(v, ben::String("display_name")), rem), rp, core_json__j_int_or(core_json__j_get(v, ben::String("interval_secs")), static_cast<int64_t>(300LL)), core_json__j_bool_or(core_json__j_get(v, ben::String("sync_on_save")), true), core_json__j_str_or(core_json__j_get(v, ben::String("last_synced")), ben::String("")), core_json__j_str_or(core_json__j_get(v, ben::String("last_remote_hash")), ben::String(""))});
      }
    } }
  }
  BEN_TRACE_LINE(133);
  return st;
}

void core_config__settings_save(const AppSettings& st) {
  BEN_TRACE_FN("core_config__settings_save", "src/core_config.ben", 135);
  BEN_TRACE_LINE(136);
  auto p = core_paths__settings_path();
  BEN_TRACE_LINE(137);
  core_security__ensure_private_dir(fs__parent_dir(p));
  BEN_TRACE_LINE(139);
  ben::Array<ben::String> rv_items;
  BEN_TRACE_LINE(140);
  { auto __ben_iter = st.recent_vaults;
  for (const auto& r : __ben_iter) {
    ben::Array<ben::String> fs_arr = ben::make_arr_or_tup(json__kv(ben::String("path"), r.path), json__kv(ben::String("name"), r.name));
    if ((!r.keyfile.empty())) {
      fs_arr.push_back(json__kv(ben::String("keyfile"), r.keyfile));
    }
    if ((!r.last_opened.empty())) {
      fs_arr.push_back(json__kv(ben::String("last_opened"), r.last_opened));
    }
    rv_items.push_back(json__obj(fs_arr));
  } }
  BEN_TRACE_LINE(151);
  ben::Array<ben::String> cl_fields;
  BEN_TRACE_LINE(152);
  { auto __ben_iter = st.cloud_links;
  for (const auto& c : __ben_iter) {
    ben::Array<ben::String> cf = ben::make_arr_or_tup(json__kv(ben::String("remote"), c.remote), json__kv(ben::String("display_name"), c.display_name), json__kv(ben::String("remote_path"), c.remote_path), json__kv_int(ben::String("interval_secs"), c.interval_secs), json__kv_bool(ben::String("sync_on_save"), c.sync_on_save));
    if ((!c.last_synced.empty())) {
      cf.push_back(json__kv(ben::String("last_synced"), c.last_synced));
    }
    if ((!c.last_remote_hash.empty())) {
      cf.push_back(json__kv(ben::String("last_remote_hash"), c.last_remote_hash));
    }
    cl_fields.push_back((ben::to_str(json__quote(c.vault_path)) + ben::String(":") + ben::to_str(json__obj(cf))));
  } }
  BEN_TRACE_LINE(166);
  auto out_json = json__obj(ben::make_arr_or_tup(json__kv_bool(ben::String("quick_unlock"), st.quick_unlock), json__kv_bool(ben::String("save_password_in_keyring"), st.save_password_in_keyring), json__kv(ben::String("appearance"), st.appearance), json__kv_int(ben::String("auto_lock_secs"), st.auto_lock_secs), json__kv_bool(ben::String("lock_on_screen_lock"), st.lock_on_screen_lock), json__kv_bool(ben::String("lock_on_sleep"), st.lock_on_sleep), json__kv_int(ben::String("clipboard_clear_secs"), st.clipboard_clear_secs), json__kv_bool(ben::String("close_to_tray"), st.close_to_tray), json__kv_bool(ben::String("lock_on_close"), st.lock_on_close), json__kv_bool(ben::String("minimize_to_tray"), st.minimize_to_tray), json__kv_bool(ben::String("start_minimized"), st.start_minimized), json__kv_bool(ben::String("browser_integration"), st.browser_integration), json__kv_bool(ben::String("keepassxc_compat_socket"), st.keepassxc_compat_socket), json__kv_bool(ben::String("browser_confirm_access"), st.browser_confirm_access), json__kv(ben::String("default_autotype_sequence"), st.default_autotype_sequence), json__kv(ben::String("global_autotype_hotkey"), st.global_autotype_hotkey), json__kv(ben::String("global_lock_hotkey"), st.global_lock_hotkey), (ben::String("\"recent_vaults\":") + ben::to_str(json__arr(rv_items))), (ben::String("\"cloud_links\":") + ben::to_str(json__obj(cl_fields)))));
  BEN_TRACE_LINE(187);
  (void)(core_security__write_text_atomic_private(p, out_json));
  BEN_TRACE_LINE(188);
  ben::Unit{};
}

void core_config__settings_record_recent(AppSettings& st, const ben::String& path, const ben::String& keyfile, const ben::String& name) {
  BEN_TRACE_FN("core_config__settings_record_recent", "src/core_config.ben", 190);
  BEN_TRACE_LINE(191);
  ben::Array<RecentVault> next = [&]() { auto _v0 = RecentVault{path, keyfile, name, ben::to_str(ben::time_unix_secs())}; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(194);
  { auto __ben_iter = st.recent_vaults;
  for (const auto& r : __ben_iter) {
    if (((r.path != path) && (__ben_field_or_len(next) < static_cast<int64_t>(12LL)))) {
      next.push_back(r);
    }
  } }
  BEN_TRACE_LINE(197);
  st.recent_vaults = ben::move(next);
  BEN_TRACE_LINE(198);
  ben::Unit{};
}

ben::Option<CloudSyncLink> core_config__settings_get_cloud_link(const AppSettings& st, const ben::String& vault_path) {
  BEN_TRACE_FN("core_config__settings_get_cloud_link", "src/core_config.ben", 200);
  BEN_TRACE_LINE(201);
  { auto __ben_iter = st.cloud_links;
  for (const auto& c : __ben_iter) {
    if ((c.vault_path == vault_path)) {
      return ben::some(c);
    }
  } }
  BEN_TRACE_LINE(204);
  return ben::None;
}

void core_config__settings_set_cloud_link(AppSettings& st, const CloudSyncLink& link) {
  BEN_TRACE_FN("core_config__settings_set_cloud_link", "src/core_config.ben", 206);
  BEN_TRACE_LINE(207);
  ben::Array<CloudSyncLink> next = [&]() { auto _v0 = link; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(208);
  { auto __ben_iter = st.cloud_links;
  for (const auto& c : __ben_iter) {
    if ((c.vault_path != link.vault_path)) {
      next.push_back(c);
    }
  } }
  BEN_TRACE_LINE(211);
  st.cloud_links = ben::move(next);
  BEN_TRACE_LINE(212);
  ben::Unit{};
}

void core_config__settings_remove_cloud_link(AppSettings& st, const ben::String& vault_path) {
  BEN_TRACE_FN("core_config__settings_remove_cloud_link", "src/core_config.ben", 214);
  BEN_TRACE_LINE(215);
  ben::Array<CloudSyncLink> next;
  BEN_TRACE_LINE(216);
  { auto __ben_iter = st.cloud_links;
  for (const auto& c : __ben_iter) {
    if ((c.vault_path != vault_path)) {
      next.push_back(c);
    }
  } }
  BEN_TRACE_LINE(219);
  st.cloud_links = ben::move(next);
  BEN_TRACE_LINE(220);
  ben::Unit{};
}

int64_t core_config___hex_byte_val(const ben::String& h) {
  BEN_TRACE_FN("core_config___hex_byte_val", "src/core_config.ben", 222);
  BEN_TRACE_LINE(223);
  if ((__ben_field_or_len(h) < static_cast<int64_t>(2LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(225);
  int64_t v = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(226);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(227);
  while ((i < static_cast<int64_t>(2LL))) {
    auto c = ben::str_byte_at(h, i);
    int64_t d = static_cast<int64_t>(0LL);
    if (((c >= static_cast<int64_t>(48LL)) && (c <= static_cast<int64_t>(57LL)))) {
      d = (c - static_cast<int64_t>(48LL));
    } else {
      if (((c >= static_cast<int64_t>(97LL)) && (c <= static_cast<int64_t>(102LL)))) {
        d = (c - static_cast<int64_t>(87LL));
      } else {
        if (((c >= static_cast<int64_t>(65LL)) && (c <= static_cast<int64_t>(70LL)))) {
          d = (c - static_cast<int64_t>(55LL));
        }
      }
    }
    v = ((v << static_cast<int64_t>(4LL)) | d);
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(238);
  return v;
}

HearthAppearance core_config__hearth_appearance() {
  BEN_TRACE_FN("core_config__hearth_appearance", "src/core_config.ben", 240);
  BEN_TRACE_LINE(241);
  auto mode = ben::String("dark");
  BEN_TRACE_LINE(242);
  int64_t ar = static_cast<int64_t>(10LL);
  BEN_TRACE_LINE(243);
  int64_t ag = static_cast<int64_t>(132LL);
  BEN_TRACE_LINE(244);
  int64_t ab = static_cast<int64_t>(255LL);
  BEN_TRACE_LINE(245);
  auto avail = false;
  BEN_TRACE_LINE(246);
  auto raw = env__get_env_or(ben::String("LATCH_HEARTH"), ben::String(""));
  BEN_TRACE_LINE(247);
  auto hp = core_paths__hearth_settings_path();
  BEN_TRACE_LINE(248);
  if ((raw.empty() && fs__path_exists(hp))) {
    raw = ben::or_else(fs__read_text(hp), ben::String(""));
    avail = (!raw.empty());
  } else {
    if ((!raw.empty())) {
      avail = true;
    }
  }
  BEN_TRACE_LINE(253);
  if ((!raw.empty())) {
    auto jv = core_json__parse_json(raw);
    auto m = core_json__j_str_or(core_json__j_get(jv, ben::String("mode")), ben::String(""));
    if ((!m.empty())) {
      mode = ben::move(m);
    }
    auto ac = core_json__j_str_or(core_json__j_get(jv, ben::String("accent")), ben::String(""));
    if ((ben::str_starts_with(ac, ben::String("#")) && (__ben_field_or_len(ac) == static_cast<int64_t>(7LL)))) {
      ar = core_config___hex_byte_val(ben::ben_slice(ac, static_cast<int64_t>(1LL), static_cast<int64_t>(3LL)));
      ag = core_config___hex_byte_val(ben::ben_slice(ac, static_cast<int64_t>(3LL), static_cast<int64_t>(5LL)));
      ab = core_config___hex_byte_val(ben::ben_slice(ac, static_cast<int64_t>(5LL), static_cast<int64_t>(7LL)));
    }
  }
  BEN_TRACE_LINE(263);
  return HearthAppearance{ben::move(mode), ar, ag, ab, avail};
}

