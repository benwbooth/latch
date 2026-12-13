#include "ben_common.hpp"

ben::String ui_app__build_global_menu_spec(const AppState& st) {
  BEN_TRACE_FN("ui_app__build_global_menu_spec", "src/ui_app.ben", 20);
  BEN_TRACE_LINE(21);
  auto en_un = ben::String("0");
  BEN_TRACE_LINE(22);
  if (st.unlocked) {
    en_un = ben::String("1");
  }
  BEN_TRACE_LINE(24);
  auto en_sel = ben::String("0");
  BEN_TRACE_LINE(25);
  if ((st.unlocked && ui_state__selected_entry(st).is_some())) {
    en_sel = ben::String("1");
  }
  BEN_TRACE_LINE(27);
  auto sb_chk = ben::String("0");
  BEN_TRACE_LINE(28);
  if (st.sidebar_shown) {
    sb_chk = ben::String("1");
  }
  BEN_TRACE_LINE(30);
  ben::Array<ben::String> lines = ben::make_arr_or_tup(ben::String("M\tLatch"), ben::String("I\tmenu:settings\tSettings…\t1\t0\t0\tpreferences-system"), ben::String("S"), (ben::String("I\tmenu:lock\tLock Vault\t") + ben::to_str(en_un) + ben::String("\t0\t0\tsystem-lock-screen")), ben::String("S"), ben::String("I\twindow:close\tQuit Latch\t1\t0\t0\tapplication-exit"), ben::String("M\tVault"), ben::String("I\tmenu:new_vault\tNew Vault…\t1\t0\t0\tdocument-new"), ben::String("I\tmenu:open_cloud\tOpen from Cloud…\t1\t0\t0\tfolder-cloud"), ben::String("S"), (ben::String("I\tmenu:cloud\tCloud Sync Settings…\t") + ben::to_str(en_un) + ben::String("\t0\t0\tfolder-cloud")), (ben::String("I\tmenu:new_group\tNew Group…\t") + ben::to_str(en_un) + ben::String("\t0\t0\tfolder-new")), (ben::String("I\tmenu:check_logins\tCheck Logins…\t") + ben::to_str(en_un) + ben::String("\t0\t0\tsecurity-medium")), ben::String("M\tEntry"), (ben::String("I\tmenu:new_entry\tNew Entry\t") + ben::to_str(en_un) + ben::String("\t0\t0\tlist-add")), (ben::String("I\tmenu:edit_entry\tEdit Entry\t") + ben::to_str(en_sel) + ben::String("\t0\t0\tdocument-edit")), (ben::String("I\tmenu:delete_entry\tDelete Entry\t") + ben::to_str(en_sel) + ben::String("\t0\t0\tuser-trash")), ben::String("S"), (ben::String("I\tmenu:copy_user\tCopy Username\t") + ben::to_str(en_sel) + ben::String("\t0\t0\tedit-copy")), (ben::String("I\tmenu:copy_pass\tCopy Password\t") + ben::to_str(en_sel) + ben::String("\t0\t0\tedit-copy")), (ben::String("I\tmenu:copy_totp\tCopy 2FA Code\t") + ben::to_str(en_sel) + ben::String("\t0\t0\tclock")), ben::String("M\tView"), (ben::String("I\tmenu:toggle_sidebar\tShow Sidebar\t") + ben::to_str(en_un) + ben::String("\t1\t") + ben::to_str(sb_chk) + ben::String("\tsidebar-show")), ben::String("M\tTools"), ben::String("I\tmenu:gen\tPassword Generator…\t1\t0\t0\tview-refresh"), ben::String("I\tmenu:browser\tBrowser Integration…\t1\t0\t0\tinternet-web-browser"), ben::String("I\tmenu:autotype_cfg\tGlobal Hotkeys & Auto-Type…\t1\t0\t0\tinput-keyboard"));
  BEN_TRACE_LINE(59);
  return ben::str_join(lines, ben::String("\n"));
}

El ui_app___toolbar_icon_btn(const ben::String& icon, const ben::String& tip_txt, const ben::String& action, const LatchTheme& th) {
  BEN_TRACE_FN("ui_app___toolbar_icon_btn", "src/ui_app.ben", 61);
  BEN_TRACE_LINE(62);
  return ui__Button((ben::String("@icon:") + ben::to_str(icon)), static_cast<int64_t>(30LL), static_cast<int64_t>(30LL), static_cast<int64_t>(6LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), true, th.fg, action);
}

UiTree ui_app__build_window_tree(const AppState& st, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_app__build_window_tree", "src/ui_app.ben", 64);
  BEN_TRACE_LINE(65);
  auto th = ui_theme__build_theme(st.settings);
  BEN_TRACE_LINE(68);
  auto title_txt = ben::String("Latch");
  BEN_TRACE_LINE(69);
  if (st.unlocked) {
    title_txt = st.vault.name;
  }
  BEN_TRACE_LINE(71);
  ben::Array<El> left_ch;
  BEN_TRACE_LINE(72);
  if (st.unlocked) {
    left_ch.push_back(ui_app___toolbar_icon_btn(ben::String("sidebar-show-symbolic|view-left-pane"), ben::String("Sidebar"), ben::String("sidebar:toggle"), th));
  }
  BEN_TRACE_LINE(74);
  left_ch.push_back(ui__Label(title_txt, static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")));
  BEN_TRACE_LINE(75);
  if ((st.unlocked && st.vault.sample_mode)) {
    left_ch.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(9LL), true, ui__rgba(th.accent.r, th.accent.g, th.accent.b, static_cast<int64_t>(48LL)), ben::String(""), [&]() { auto _v0 = ui__Label(ben::String("SAMPLE"), static_cast<int64_t>(9LL), true, false, static_cast<int64_t>(44LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.accent, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(79);
  left_ch.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(82);
  ben::Array<El> right_ch;
  BEN_TRACE_LINE(83);
  if (st.unlocked) {
    right_ch.push_back(ui_app___toolbar_icon_btn(ben::String("view-refresh-symbolic|view-refresh"), ben::String("Generator"), ben::String("sheet:generator"), th));
    right_ch.push_back(ui_app___toolbar_icon_btn(ben::String("cloud-download-symbolic|folder-cloud-symbolic|folder-sync-symbolic"), ben::String("Cloud Sync"), ben::String("sheet:cloud_sync"), th));
  }
  BEN_TRACE_LINE(86);
  right_ch.push_back(ui_app___toolbar_icon_btn(ben::String("globe-symbolic|globe"), ben::String("Browser"), ben::String("sheet:browser"), th));
  BEN_TRACE_LINE(87);
  right_ch.push_back(ui_app___toolbar_icon_btn(ben::String("input-keyboard-symbolic|input-keyboard"), ben::String("Auto-Type"), ben::String("sheet:autotype"), th));
  BEN_TRACE_LINE(88);
  if (st.unlocked) {
    right_ch.push_back(ui_app___toolbar_icon_btn(ben::String("system-lock-screen-symbolic|object-locked-symbolic"), ben::String("Lock"), ben::String("vault:lock"), th));
  }
  BEN_TRACE_LINE(90);
  right_ch.push_back(ui_app___toolbar_icon_btn(ben::String("application-menu-symbolic|open-menu-symbolic"), ben::String("Menu"), ben::String("menu:toggle"), th));
  BEN_TRACE_LINE(91);
  right_ch.push_back(ui__ChromeButtons());
  BEN_TRACE_LINE(93);
  ben::Array<El> tb_ch;
  BEN_TRACE_LINE(94);
  { auto __ben_iter = left_ch;
  for (const auto& lc : __ben_iter) {
    tb_ch.push_back(lc);
  } }
  BEN_TRACE_LINE(96);
  { auto __ben_iter = right_ch;
  for (const auto& rc : __ben_iter) {
    tb_ch.push_back(rc);
  } }
  BEN_TRACE_LINE(99);
  auto toolbar = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(10LL), static_cast<int64_t>(50LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.toolbar_bg, ben::String("window:drag"), tb_ch), ui__Divider()));
  BEN_TRACE_LINE(104);
  auto body = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), {});
  BEN_TRACE_LINE(105);
  if ((!st.unlocked)) {
    body = ui_unlock__build_unlock_view(st, th, win_w, (win_h - static_cast<int64_t>(51LL)));
  } else {
    ben::Array<El> panes;
    if (st.sidebar_shown) {
      panes.push_back(ui_workspace__build_sidebar(st, th));
      panes.push_back(ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.separator, {}));
    }
    panes.push_back(ui_workspace__build_entry_list(st, th));
    panes.push_back(ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.separator, {}));
    panes.push_back(ui_workspace__build_entry_detail(st, th));
    body = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), panes);
  }
  BEN_TRACE_LINE(117);
  ben::Array<El> root_ch = ben::make_arr_or_tup(ben::move(toolbar), ben::move(body));
  BEN_TRACE_LINE(118);
  if ((!st.active_sheet.empty())) {
    root_ch.push_back(ui__Popup(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), win_w, ben::String("sheet:close"), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), win_h, win_w, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(150LL)), ben::String("sheet:close"), {}); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
    root_ch.push_back(ui_sheets__build_active_sheet(st, th, win_w, win_h));
  }
  BEN_TRACE_LINE(123);
  if (st.menu_open) {
    root_ch.push_back(ui_sheets__build_app_menu(st, th, win_w));
  }
  BEN_TRACE_LINE(125);
  if (st.ctx_menu_open) {
    root_ch.push_back(ui_sheets__build_entry_context_menu(st, th));
  }
  BEN_TRACE_LINE(127);
  if ((!st.toast_msg.empty())) {
    root_ch.push_back(ui_sheets__build_toast(st, th, win_w, win_h));
  }
  BEN_TRACE_LINE(130);
  auto root = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.window_bg, root_ch);
  BEN_TRACE_LINE(131);
  return ui__build_themed(root, th.ui_theme, win_w, win_h);
}

void ui_app___select_first_filtered(AppState& st) {
  BEN_TRACE_FN("ui_app___select_first_filtered", "src/ui_app.ben", 133);
  BEN_TRACE_LINE(134);
  auto shown = ui_state__filtered_entries(st);
  BEN_TRACE_LINE(135);
  if (shown.empty()) {
    st.selected_uuid = ben::String("");
  } else {
    auto found = false;
    { auto __ben_iter = shown;
    for (const auto& e : __ben_iter) {
      if ((e.uuid == st.selected_uuid)) {
        found = true;
        break;
      }
    } }
    if ((!found)) {
      st.selected_uuid = ben::get_idx<0>(shown).uuid;
    }
  }
  BEN_TRACE_LINE(145);
  ben::Unit{};
}

void ui_app___open_cloud_sheet(AppState& st, bool pull) {
  BEN_TRACE_FN("ui_app___open_cloud_sheet", "src/ui_app.ben", 147);
  BEN_TRACE_LINE(148);
  st.cs_pull_mode = pull;
  BEN_TRACE_LINE(149);
  st.cs_error = ben::String("");
  BEN_TRACE_LINE(150);
  st.cs_remotes = core_cloud_sync__list_remotes();
  BEN_TRACE_LINE(151);
  if ((!st.cs_remotes.empty())) {
    st.cs_sel_remote = ben::get_idx<0>(st.cs_remotes).name;
    st.cs_sel_display = ben::get_idx<0>(st.cs_remotes).display_name;
    st.cs_subpath = ben::String("");
    st.cs_items = core_cloud_sync__list_remote_items(st.cs_sel_remote, ben::String(""));
  } else {
    st.cs_sel_remote = ben::String("");
    st.cs_sel_display = ben::String("");
    st.cs_items = {};
  }
  BEN_TRACE_LINE(160);
  if ((!pull)) {
    auto lk = core_config__settings_get_cloud_link(st.settings, st.vault.path);
    if (lk.is_some()) {
      auto l = lk.unwrap();
      st.cs_sel_remote = l.remote;
      st.cs_sel_display = l.display_name;
      st.cs_remote_path = l.remote_path;
      st.cs_sync_on_save = l.sync_on_save;
    }
  }
  BEN_TRACE_LINE(168);
  st.active_sheet = ben::String("cloud_sync");
  BEN_TRACE_LINE(169);
  ben::Unit{};
}

void ui_app___save_vault_and_toast(AppState& st, const ben::String& ok_msg) {
  BEN_TRACE_FN("ui_app___save_vault_and_toast", "src/ui_app.ben", 171);
  BEN_TRACE_LINE(172);
  if ((!st.vault.sample_mode)) {
    auto sv = core_vault__vault_save(st.vault);
    if ((!static_cast<bool>(sv))) {
      st.toast_msg = (ben::String("Save failed: ") + ben::to_str(ben::RsValue::field_or_error(sv).msg));
      return;
    }
  }
  BEN_TRACE_LINE(177);
  st.toast_msg = ok_msg;
  BEN_TRACE_LINE(178);
  st.toast_undo_uuid = ben::String("");
  BEN_TRACE_LINE(179);
  ben::Unit{};
}

void ui_app___copy_entry_field(AppState& st, const ben::String& uuid, const ben::String& kind) {
  BEN_TRACE_FN("ui_app___copy_entry_field", "src/ui_app.ben", 181);
  BEN_TRACE_LINE(182);
  { auto __ben_iter = st.vault.entries;
  for (const auto& e : __ben_iter) {
    if ((e.uuid == uuid)) {
      if ((kind == ben::String("user"))) {
        (void)(core_services__copy_to_clipboard(e.username, false, static_cast<int64_t>(0LL)));
        st.toast_msg = (ben::String("Copied username for ") + ben::to_str(e.title) + ben::String("."));
      } else {
        if ((kind == ben::String("pass"))) {
          (void)(core_services__copy_to_clipboard(e.password, true, st.settings.clipboard_clear_secs));
          st.toast_msg = (ben::String("Copied password (clears in ") + ben::to_str(st.settings.clipboard_clear_secs) + ben::String("s)."));
        } else {
          if ((kind == ben::String("url"))) {
            (void)(core_services__copy_to_clipboard(e.url, false, static_cast<int64_t>(0LL)));
            st.toast_msg = ben::String("Copied website URL.");
          } else {
            if ((kind == ben::String("notes"))) {
              (void)(core_services__copy_to_clipboard(e.notes, true, st.settings.clipboard_clear_secs));
              st.toast_msg = ben::String("Copied notes.");
            } else {
              if ((kind == ben::String("totp"))) {
                auto tc = core_vault__vault_entry_totp(e);
                if (tc.is_some()) {
                  (void)(core_services__copy_to_clipboard(tc.unwrap().code, true, st.settings.clipboard_clear_secs));
                  st.toast_msg = (ben::String("Copied 2FA code for ") + ben::to_str(e.title) + ben::String("."));
                }
              }
            }
          }
        }
      }
      return;
    }
  } }
  BEN_TRACE_LINE(202);
  ben::Unit{};
}

void ui_app___do_unlock(AppState& st) {
  BEN_TRACE_FN("ui_app___do_unlock", "src/ui_app.ben", 204);
  BEN_TRACE_LINE(205);
  auto vp = st.uv_vault_path.trim();
  BEN_TRACE_LINE(206);
  if (vp.empty()) {
    st.uv_error = ben::String("Choose a .kdbx vault file first.");
    return;
  }
  BEN_TRACE_LINE(209);
  if ((st.uv_password.empty() && st.uv_keyfile_path.trim().empty())) {
    st.uv_error = ben::String("Enter your master password or pick a keyfile.");
    return;
  }
  BEN_TRACE_LINE(212);
  auto res = core_vault__vault_open(vp, st.uv_password, st.uv_keyfile_path.trim());
  BEN_TRACE_LINE(213);
  if ((!static_cast<bool>(res))) {
    auto em = ben::RsValue::field_or_error(res).msg;
    if (em.empty()) {
      em = ben::String("Incorrect master password or key file.");
    }
    st.uv_error = ben::move(em);
    return;
  }
  BEN_TRACE_LINE(219);
  st.vault = res.unwrap();
  BEN_TRACE_LINE(220);
  st.unlocked = true;
  BEN_TRACE_LINE(221);
  st.uv_error = ben::String("");
  BEN_TRACE_LINE(222);
  if ((st.uv_remember_keyring && (!st.uv_password.empty()))) {
    (void)(core_services__keyring_store_password(vp, st.uv_password));
  }
  BEN_TRACE_LINE(224);
  st.uv_password = ben::String("");
  BEN_TRACE_LINE(225);
  core_config__settings_record_recent(st.settings, vp, st.uv_keyfile_path.trim(), st.vault.name);
  BEN_TRACE_LINE(226);
  core_config__settings_save(st.settings);
  BEN_TRACE_LINE(227);
  st.filter_kind = ben::String("all");
  BEN_TRACE_LINE(228);
  st.filter_group_uuid = ben::String("");
  BEN_TRACE_LINE(229);
  st.search_query = ben::String("");
  BEN_TRACE_LINE(230);
  ui_app___select_first_filtered(st);
  BEN_TRACE_LINE(231);
  st.focused_field = ben::String("search");
  BEN_TRACE_LINE(232);
  ben::Unit{};
}

void ui_app___fp_refresh(AppState& st) {
  BEN_TRACE_FN("ui_app___fp_refresh", "src/ui_app.ben", 234);
  BEN_TRACE_LINE(235);
  st.fp_error = ben::String("");
  BEN_TRACE_LINE(236);
  ben::Array<ben::String> dirs;
  BEN_TRACE_LINE(237);
  ben::Array<ben::String> files;
  BEN_TRACE_LINE(238);
  auto items = fs__list_dir(st.fp_dir);
  BEN_TRACE_LINE(239);
  { auto __ben_iter = items;
  for (const auto& nm : __ben_iter) {
    if (ben::str_starts_with(nm, ben::String("."))) {
      continue;
    }
    auto full = (ben::to_str(st.fp_dir) + ben::String("/") + ben::to_str(nm));
    if ((st.fp_dir == ben::String("/"))) {
      full = (ben::String("/") + ben::to_str(nm));
    }
    if (fs_is_dir(full)) {
      dirs.push_back((ben::String("D:") + ben::to_str(nm)));
    } else {
      auto low = nm.to_lower();
      if ((st.fp_target == ben::String("uv_vault"))) {
        if (ben::str_ends_with(low, ben::String(".kdbx"))) {
          files.push_back((ben::String("F:") + ben::to_str(nm)));
        }
      } else {
        files.push_back((ben::String("F:") + ben::to_str(nm)));
      }
    }
  } }
  BEN_TRACE_LINE(254);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(255);
  { auto __ben_iter = dirs;
  for (const auto& d : __ben_iter) {
    out.push_back(d);
  } }
  BEN_TRACE_LINE(257);
  { auto __ben_iter = files;
  for (const auto& f : __ben_iter) {
    out.push_back(f);
  } }
  BEN_TRACE_LINE(259);
  st.fp_entries = ben::move(out);
  BEN_TRACE_LINE(260);
  ben::Unit{};
}

void ui_app___lock_vault(AppState& st) {
  BEN_TRACE_FN("ui_app___lock_vault", "src/ui_app.ben", 262);
  BEN_TRACE_LINE(263);
  st.unlocked = false;
  BEN_TRACE_LINE(264);
  st.editing_entry = false;
  BEN_TRACE_LINE(265);
  st.selected_uuid = ben::String("");
  BEN_TRACE_LINE(266);
  st.show_password = false;
  BEN_TRACE_LINE(267);
  st.active_sheet = ben::String("");
  BEN_TRACE_LINE(268);
  st.menu_open = false;
  BEN_TRACE_LINE(269);
  st.ctx_menu_open = false;
  BEN_TRACE_LINE(270);
  st.vault = core_vault__vault_sample();
  BEN_TRACE_LINE(271);
  st.uv_password = ben::String("");
  BEN_TRACE_LINE(272);
  st.focused_field = ben::String("uv_pw");
  BEN_TRACE_LINE(273);
  st.toast_msg = ben::String("Vault locked.");
  BEN_TRACE_LINE(274);
  ben::Unit{};
}

void ui_app__dispatch_action(AppState& st, const ben::String& act) {
  BEN_TRACE_FN("ui_app__dispatch_action", "src/ui_app.ben", 276);
  BEN_TRACE_LINE(277);
  if (act.empty()) {
    return;
  }
  BEN_TRACE_LINE(279);
  if ((act == ben::String("window:close"))) {
    st.should_quit = true;
    return;
  }
  BEN_TRACE_LINE(282);
  if ((act == ben::String("window:minimize"))) {
    ui__window_minimize();
    return;
  }
  BEN_TRACE_LINE(285);
  if ((act == ben::String("window:maximize"))) {
    ui__window_toggle_maximize();
    return;
  }
  BEN_TRACE_LINE(288);
  if ((act == ben::String("window:drag"))) {
    ui__window_start_move();
    return;
  }
  BEN_TRACE_LINE(292);
  if ((((act == ben::String("sheet:noop")) || (act == ben::String("menu:noop"))) || (act == ben::String("ctx:noop")))) {
    return;
  }
  BEN_TRACE_LINE(294);
  if ((act == ben::String("menu:toggle"))) {
    st.menu_open = (!st.menu_open);
    st.ctx_menu_open = false;
    return;
  }
  BEN_TRACE_LINE(298);
  if ((act == ben::String("menu:close"))) {
    st.menu_open = false;
    return;
  }
  BEN_TRACE_LINE(301);
  if ((act == ben::String("ctx:close"))) {
    st.ctx_menu_open = false;
    return;
  }
  BEN_TRACE_LINE(304);
  if (((act == ben::String("sheet:close")) || (act == ben::String("popup:close")))) {
    st.active_sheet = ben::String("");
    return;
  }
  BEN_TRACE_LINE(307);
  if ((act == ben::String("toast:dismiss"))) {
    st.toast_msg = ben::String("");
    st.toast_undo_uuid = ben::String("");
    return;
  }
  BEN_TRACE_LINE(311);
  if (ben::str_starts_with(act, ben::String("toast:undo:"))) {
    auto u = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    (void)(core_vault__vault_restore_entry(st.vault, u));
    st.selected_uuid = ben::move(u);
    ui_app___save_vault_and_toast(st, ben::String("Entry restored from Recycle Bin."));
    return;
  }
  BEN_TRACE_LINE(318);
  if (ben::str_starts_with(act, ben::String("focus:"))) {
    st.focused_field = ben::ben_slice(act, static_cast<int64_t>(6LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(322);
  if (((act == ben::String("sidebar:toggle")) || (act == ben::String("menu:toggle_sidebar")))) {
    st.menu_open = false;
    st.sidebar_shown = (!st.sidebar_shown);
    return;
  }
  BEN_TRACE_LINE(328);
  if (ben::str_starts_with(act, ben::String("menu:"))) {
    st.menu_open = false;
    if ((act == ben::String("menu:settings"))) {
      st.ss_appearance = st.settings.appearance;
      st.ss_auto_lock_mins = (st.settings.auto_lock_secs / static_cast<int64_t>(60LL));
      st.ss_clip_clear_secs = st.settings.clipboard_clear_secs;
      st.ss_quick_unlock = st.settings.quick_unlock;
      st.ss_save_keyring = st.settings.save_password_in_keyring;
      st.ss_lock_screen = st.settings.lock_on_screen_lock;
      st.ss_lock_sleep = st.settings.lock_on_sleep;
      st.ss_lock_close = st.settings.lock_on_close;
      st.ss_close_tray = st.settings.close_to_tray;
      st.ss_min_tray = st.settings.minimize_to_tray;
      st.active_sheet = ben::String("settings");
    } else {
      if ((act == ben::String("menu:lock"))) {
        ui_app___lock_vault(st);
      } else {
        if ((act == ben::String("menu:new_vault"))) {
          st.cv_error = ben::String("");
          st.active_sheet = ben::String("create_vault");
          st.focused_field = ben::String("cv_name");
        } else {
          if ((act == ben::String("menu:open_cloud"))) {
            ui_app___open_cloud_sheet(st, true);
          } else {
            if ((act == ben::String("menu:cloud"))) {
              ui_app___open_cloud_sheet(st, false);
            } else {
              if ((act == ben::String("menu:new_group"))) {
                st.ng_name = ben::String("");
                st.ng_error = ben::String("");
                st.active_sheet = ben::String("new_group");
                st.focused_field = ben::String("ng_name");
              } else {
                if ((act == ben::String("menu:new_entry"))) {
                  ui_state__begin_edit_entry(st, ben::None);
                } else {
                  if ((act == ben::String("menu:edit_entry"))) {
                    auto sel = ui_state__selected_entry(st);
                    if (sel.is_some()) {
                      ui_state__begin_edit_entry(st, sel);
                    }
                  } else {
                    if ((act == ben::String("menu:delete_entry"))) {
                      if ((!st.selected_uuid.empty())) {
                        ui_app__dispatch_action(st, (ben::String("entry:delete:") + ben::to_str(st.selected_uuid)));
                      }
                    } else {
                      if ((act == ben::String("menu:copy_user"))) {
                        ui_app___copy_entry_field(st, st.selected_uuid, ben::String("user"));
                      } else {
                        if ((act == ben::String("menu:copy_pass"))) {
                          ui_app___copy_entry_field(st, st.selected_uuid, ben::String("pass"));
                        } else {
                          if ((act == ben::String("menu:copy_totp"))) {
                            ui_app___copy_entry_field(st, st.selected_uuid, ben::String("totp"));
                          } else {
                            if ((act == ben::String("menu:gen"))) {
                              st.gen_apply_to_draft = false;
                              ui_state__gen_regenerate(st);
                              st.active_sheet = ben::String("generator");
                            } else {
                              if ((act == ben::String("menu:browser"))) {
                                st.bs_browsers = core_browser__detect_browsers();
                                st.bs_hint = ben::String("");
                                st.active_sheet = ben::String("browser");
                              } else {
                                if ((act == ben::String("menu:autotype_cfg"))) {
                                  st.at_seq_draft = st.settings.default_autotype_sequence;
                                  st.at_portal_ok = core_autotype__has_portal_restore_token();
                                  st.at_error = ben::String("");
                                  st.active_sheet = ben::String("autotype");
                                } else {
                                  if ((act == ben::String("menu:quick_at"))) {
                                    st.qat_query = ben::String("");
                                    st.qat_sel_idx = static_cast<int64_t>(0LL);
                                    st.active_sheet = ben::String("quick_autotype");
                                    st.focused_field = ben::String("qat_query");
                                  } else {
                                    if ((act == ben::String("menu:check_logins"))) {
                                      st.lc_items = core_services__audit_vault_logins(st.vault);
                                      st.active_sheet = ben::String("login_check");
                                    } else {
                                      if ((act == ben::String("menu:autotype_all"))) {
                                        auto n = core_vault__vault_enable_autotype_everywhere(st.vault);
                                        ui_app___save_vault_and_toast(st, (ben::String("Enabled Auto-Type on ") + ben::to_str(n) + ben::String(" entry(s).")));
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(399);
  if ((act == ben::String("unlock:sample"))) {
    st.vault = core_vault__vault_sample();
    st.unlocked = true;
    st.uv_error = ben::String("");
    st.filter_kind = ben::String("all");
    st.filter_group_uuid = ben::String("");
    ui_app___select_first_filtered(st);
    st.focused_field = ben::String("search");
    return;
  }
  BEN_TRACE_LINE(408);
  if ((act == ben::String("unlock:toggle_show"))) {
    st.uv_show_pass = (!st.uv_show_pass);
    return;
  }
  BEN_TRACE_LINE(411);
  if ((act == ben::String("unlock:toggle_keyring"))) {
    st.uv_remember_keyring = (!st.uv_remember_keyring);
    return;
  }
  BEN_TRACE_LINE(414);
  if ((act == ben::String("unlock:submit"))) {
    ui_app___do_unlock(st);
    return;
  }
  BEN_TRACE_LINE(417);
  if (ben::str_starts_with(act, ben::String("unlock:recent:"))) {
    auto p = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    st.uv_vault_path = p;
    { auto __ben_iter = st.settings.recent_vaults;
    for (const auto& r : __ben_iter) {
      if ((r.path == p)) {
        st.uv_keyfile_path = r.keyfile;
        break;
      }
    } }
    st.focused_field = ben::String("uv_pw");
    return;
  }
  BEN_TRACE_LINE(426);
  if ((act == ben::String("unlock:browse_vault"))) {
    st.fp_target = ben::String("uv_vault");
    if ((!st.uv_vault_path.trim().empty())) {
      auto pd = fs__parent_dir(st.uv_vault_path.trim());
      if (fs_is_dir(pd)) {
        st.fp_dir = ben::move(pd);
      }
    }
    ui_app___fp_refresh(st);
    st.active_sheet = ben::String("file_picker");
    return;
  }
  BEN_TRACE_LINE(435);
  if ((act == ben::String("unlock:browse_keyfile"))) {
    st.fp_target = ben::String("uv_kf");
    if ((!st.uv_keyfile_path.trim().empty())) {
      auto pd = fs__parent_dir(st.uv_keyfile_path.trim());
      if (fs_is_dir(pd)) {
        st.fp_dir = ben::move(pd);
      }
    }
    ui_app___fp_refresh(st);
    st.active_sheet = ben::String("file_picker");
    return;
  }
  BEN_TRACE_LINE(444);
  if ((act == ben::String("fp:up"))) {
    auto pd = fs__parent_dir(st.fp_dir);
    if ((pd == ben::String("."))) {
      st.fp_dir = ben::String("/");
    } else {
      st.fp_dir = ben::move(pd);
    }
    ui_app___fp_refresh(st);
    return;
  }
  BEN_TRACE_LINE(452);
  if (ben::str_starts_with(act, ben::String("fp:cd:"))) {
    auto nm = ben::ben_slice(act, static_cast<int64_t>(6LL), static_cast<int64_t>(act.size()));
    auto next_d = (ben::to_str(st.fp_dir) + ben::String("/") + ben::to_str(nm));
    if ((st.fp_dir == ben::String("/"))) {
      next_d = (ben::String("/") + ben::to_str(nm));
    }
    if (fs_is_dir(next_d)) {
      st.fp_dir = ben::move(next_d);
      ui_app___fp_refresh(st);
    }
    return;
  }
  BEN_TRACE_LINE(461);
  if (ben::str_starts_with(act, ben::String("fp:pick:"))) {
    auto nm = ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size()));
    auto full = (ben::to_str(st.fp_dir) + ben::String("/") + ben::to_str(nm));
    if ((st.fp_dir == ben::String("/"))) {
      full = (ben::String("/") + ben::to_str(nm));
    }
    if ((st.fp_target == ben::String("uv_vault"))) {
      st.uv_vault_path = ben::move(full);
      st.focused_field = ben::String("uv_pw");
    } else {
      if ((st.fp_target == ben::String("uv_kf"))) {
        st.uv_keyfile_path = ben::move(full);
      }
    }
    st.active_sheet = ben::String("");
    return;
  }
  BEN_TRACE_LINE(475);
  if ((act == ben::String("sheet:create_vault"))) {
    st.cv_error = ben::String("");
    st.active_sheet = ben::String("create_vault");
    st.focused_field = ben::String("cv_name");
    return;
  }
  BEN_TRACE_LINE(480);
  if ((act == ben::String("sheet:open_cloud"))) {
    ui_app___open_cloud_sheet(st, true);
    return;
  }
  BEN_TRACE_LINE(483);
  if ((act == ben::String("sheet:cloud_sync"))) {
    ui_app___open_cloud_sheet(st, false);
    return;
  }
  BEN_TRACE_LINE(486);
  if ((act == ben::String("sheet:generator"))) {
    st.gen_apply_to_draft = false;
    ui_state__gen_regenerate(st);
    st.active_sheet = ben::String("generator");
    return;
  }
  BEN_TRACE_LINE(491);
  if ((act == ben::String("sheet:gen_apply"))) {
    st.gen_apply_to_draft = true;
    ui_state__gen_regenerate(st);
    st.active_sheet = ben::String("generator");
    return;
  }
  BEN_TRACE_LINE(496);
  if ((act == ben::String("sheet:browser"))) {
    st.bs_browsers = core_browser__detect_browsers();
    st.bs_hint = ben::String("");
    st.active_sheet = ben::String("browser");
    return;
  }
  BEN_TRACE_LINE(501);
  if ((act == ben::String("sheet:autotype"))) {
    st.at_seq_draft = st.settings.default_autotype_sequence;
    st.at_portal_ok = core_autotype__has_portal_restore_token();
    st.at_error = ben::String("");
    st.active_sheet = ben::String("autotype");
    return;
  }
  BEN_TRACE_LINE(507);
  if ((act == ben::String("sheet:new_group"))) {
    st.ng_name = ben::String("");
    st.ng_error = ben::String("");
    st.active_sheet = ben::String("new_group");
    st.focused_field = ben::String("ng_name");
    return;
  }
  BEN_TRACE_LINE(513);
  if ((act == ben::String("sheet:history"))) {
    st.active_sheet = ben::String("history");
    return;
  }
  BEN_TRACE_LINE(517);
  if ((act == ben::String("vault:lock"))) {
    ui_app___lock_vault(st);
    return;
  }
  BEN_TRACE_LINE(522);
  if ((act == ben::String("filter:all"))) {
    st.filter_kind = ben::String("all");
    st.filter_group_uuid = ben::String("");
    st.editing_entry = false;
    ui_app___select_first_filtered(st);
    return;
  }
  BEN_TRACE_LINE(528);
  if ((act == ben::String("filter:favorites"))) {
    st.filter_kind = ben::String("favorites");
    st.filter_group_uuid = ben::String("");
    st.editing_entry = false;
    ui_app___select_first_filtered(st);
    return;
  }
  BEN_TRACE_LINE(534);
  if ((act == ben::String("filter:totp"))) {
    st.filter_kind = ben::String("totp");
    st.filter_group_uuid = ben::String("");
    st.editing_entry = false;
    ui_app___select_first_filtered(st);
    return;
  }
  BEN_TRACE_LINE(540);
  if ((act == ben::String("filter:weak"))) {
    st.filter_kind = ben::String("weak");
    st.filter_group_uuid = ben::String("");
    st.editing_entry = false;
    ui_app___select_first_filtered(st);
    return;
  }
  BEN_TRACE_LINE(546);
  if (ben::str_starts_with(act, ben::String("filter:group:"))) {
    st.filter_kind = ben::String("group");
    st.filter_group_uuid = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    st.editing_entry = false;
    ui_app___select_first_filtered(st);
    return;
  }
  BEN_TRACE_LINE(552);
  if ((act == ben::String("search:clear"))) {
    st.search_query = ben::String("");
    ui_app___select_first_filtered(st);
    return;
  }
  BEN_TRACE_LINE(558);
  if (ben::str_starts_with(act, ben::String("sel:"))) {
    st.selected_uuid = ben::ben_slice(act, static_cast<int64_t>(4LL), static_cast<int64_t>(act.size()));
    st.editing_entry = false;
    st.show_password = false;
    return;
  }
  BEN_TRACE_LINE(563);
  if ((act == ben::String("entry:new"))) {
    ui_state__begin_edit_entry(st, ben::None);
    return;
  }
  BEN_TRACE_LINE(566);
  if ((act == ben::String("entry:toggle_pw"))) {
    st.show_password = (!st.show_password);
    return;
  }
  BEN_TRACE_LINE(569);
  if ((ben::str_starts_with(act, ben::String("entry:edit:")) || ben::str_starts_with(act, ben::String("ctx:edit:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:edit:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size()));
    }
    st.selected_uuid = ben::move(u);
    ui_state__begin_edit_entry(st, ui_state__selected_entry(st));
    return;
  }
  BEN_TRACE_LINE(577);
  if ((ben::str_starts_with(act, ben::String("entry:open_url:")) || ben::str_starts_with(act, ben::String("ctx:open_url:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(15LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:open_url:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    }
    { auto __ben_iter = st.vault.entries;
    for (const auto& e : __ben_iter) {
      if ((e.uuid == u)) {
        core_services__open_external_url(e.url);
        break;
      }
    } }
    return;
  }
  BEN_TRACE_LINE(587);
  if ((ben::str_starts_with(act, ben::String("entry:autotype:")) || ben::str_starts_with(act, ben::String("ctx:autotype:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(15LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:autotype:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    }
    { auto __ben_iter = st.vault.entries;
    for (const auto& e : __ben_iter) {
      if ((e.uuid == u)) {
        st.toast_msg = core_autotype__perform_autotype(e, ben::String("default"), st.settings.default_autotype_sequence, static_cast<int64_t>(150LL));
        break;
      }
    } }
    return;
  }
  BEN_TRACE_LINE(597);
  if ((ben::str_starts_with(act, ben::String("entry:restore:")) || ben::str_starts_with(act, ben::String("ctx:restore:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:restore:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    }
    (void)(core_vault__vault_restore_entry(st.vault, u));
    st.selected_uuid = ben::move(u);
    ui_app___save_vault_and_toast(st, ben::String("Entry restored."));
    return;
  }
  BEN_TRACE_LINE(606);
  if ((ben::str_starts_with(act, ben::String("entry:delete:")) || ben::str_starts_with(act, ben::String("ctx:delete:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:delete:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    }
    auto is_perm = false;
    auto etitle = ben::String("");
    { auto __ben_iter = st.vault.entries;
    for (const auto& e : __ben_iter) {
      if ((e.uuid == u)) {
        is_perm = e.in_recycle_bin;
        etitle = e.title;
        break;
      }
    } }
    if (is_perm) {
      st.confirm_title = (ben::String("Delete \"") + ben::to_str(etitle) + ben::String("\" permanently?"));
      st.confirm_msg = ben::String("It will be erased from the vault and can't be restored.");
      st.confirm_ok_label = ben::String("Delete Forever");
      st.confirm_action_id = ben::String("delete_perm");
      st.confirm_target_uuid = ben::move(u);
      st.active_sheet = ben::String("confirm");
    } else {
      (void)(core_vault__vault_delete_entry(st.vault, u, false));
      ui_app___select_first_filtered(st);
      ui_app___save_vault_and_toast(st, (ben::String("Moved \"") + ben::to_str(etitle) + ben::String("\" to Recycle Bin.")));
      st.toast_undo_uuid = ben::move(u);
    }
    return;
  }
  BEN_TRACE_LINE(632);
  if ((act == ben::String("confirm:ok"))) {
    if ((st.confirm_action_id == ben::String("delete_perm"))) {
      (void)(core_vault__vault_delete_entry(st.vault, st.confirm_target_uuid, true));
      st.active_sheet = ben::String("");
      ui_app___select_first_filtered(st);
      ui_app___save_vault_and_toast(st, ben::String("Deleted entry permanently."));
    }
    return;
  }
  BEN_TRACE_LINE(641);
  if ((ben::str_starts_with(act, ben::String("copy:user:")) || ben::str_starts_with(act, ben::String("ctx:copy_user:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:copy_user:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    }
    ui_app___copy_entry_field(st, u, ben::String("user"));
    return;
  }
  BEN_TRACE_LINE(648);
  if ((ben::str_starts_with(act, ben::String("copy:pass:")) || ben::str_starts_with(act, ben::String("ctx:copy_pass:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:copy_pass:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    }
    ui_app___copy_entry_field(st, u, ben::String("pass"));
    return;
  }
  BEN_TRACE_LINE(655);
  if ((ben::str_starts_with(act, ben::String("copy:totp:")) || ben::str_starts_with(act, ben::String("ctx:copy_totp:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:copy_totp:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size()));
    }
    ui_app___copy_entry_field(st, u, ben::String("totp"));
    return;
  }
  BEN_TRACE_LINE(662);
  if ((ben::str_starts_with(act, ben::String("copy:url:")) || ben::str_starts_with(act, ben::String("ctx:copy_url:")))) {
    st.ctx_menu_open = false;
    auto u = ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size()));
    if (ben::str_starts_with(act, ben::String("ctx:copy_url:"))) {
      u = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    }
    ui_app___copy_entry_field(st, u, ben::String("url"));
    return;
  }
  BEN_TRACE_LINE(669);
  if (ben::str_starts_with(act, ben::String("copy:notes:"))) {
    ui_app___copy_entry_field(st, ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size())), ben::String("notes"));
    return;
  }
  BEN_TRACE_LINE(674);
  if ((act == ben::String("draft:cancel"))) {
    st.editing_entry = false;
    return;
  }
  BEN_TRACE_LINE(677);
  if ((act == ben::String("draft:toggle_pw"))) {
    st.show_draft_password = (!st.show_draft_password);
    return;
  }
  BEN_TRACE_LINE(680);
  if ((act == ben::String("draft:toggle_fav"))) {
    st.draft_favorite = (!st.draft_favorite);
    return;
  }
  BEN_TRACE_LINE(683);
  if ((act == ben::String("draft:toggle_at"))) {
    st.draft_at_enabled = (!st.draft_at_enabled);
    return;
  }
  BEN_TRACE_LINE(686);
  if ((act == ben::String("draft:toggle_submit"))) {
    st.draft_auto_submit = (!st.draft_auto_submit);
    return;
  }
  BEN_TRACE_LINE(689);
  if (ben::str_starts_with(act, ben::String("draft:group:"))) {
    st.draft_group_uuid = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(692);
  if ((act == ben::String("draft:save"))) {
    if (st.draft_title.trim().empty()) {
      st.toast_msg = ben::String("Give this item a title first.");
      return;
    }
    ben::Array<ben::String> tags;
    { auto __ben_iter = ben::str_split(st.draft_tags, ben::String(","));
    for (const auto& raw_t : __ben_iter) {
      auto tt = raw_t.trim();
      if ((!tt.empty())) {
        tags.push_back(tt);
      }
    } }
    ben::Array<CustomField> empty_cf;
    ben::Array<HistoryItem> empty_h;
    auto e = Entry{st.draft_uuid, st.draft_group_uuid, core_vault__vault_group_name(st.vault, st.draft_group_uuid), st.draft_title.trim(), st.draft_username, st.draft_password, st.draft_url.trim(), st.draft_notes, ben::move(tags), static_cast<int64_t>(0LL), st.draft_favorite, st.draft_totp_uri.trim(), st.draft_at_enabled, st.draft_at_seq.trim(), (ben::String("*") + ben::to_str(st.draft_title.trim()) + ben::String("*")), st.draft_auto_submit, ben::move(empty_cf), ben::time_unix_secs(), ben::time_unix_secs(), ben::time_unix_secs(), false, static_cast<int64_t>(0LL), false, ben::String(""), ben::move(empty_h)};
    if (st.draft_uuid.empty()) {
      auto created = core_vault__vault_add_entry(st.vault, e);
      st.selected_uuid = created.uuid;
      st.editing_entry = false;
      ui_app___save_vault_and_toast(st, (ben::String("Created entry \"") + ben::to_str(created.title) + ben::String("\".")));
    } else {
      auto res = core_vault__vault_update_entry(st.vault, e);
      if (static_cast<bool>(res)) {
        st.selected_uuid = res.unwrap().uuid;
      }
      st.editing_entry = false;
      ui_app___save_vault_and_toast(st, ben::String("Saved changes."));
    }
    return;
  }
  BEN_TRACE_LINE(744);
  if ((act == ben::String("gen:regen"))) {
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(747);
  if (ben::str_starts_with(act, ben::String("gen:mode:"))) {
    st.gen_mode = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size())), static_cast<int64_t>(0LL));
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(751);
  if (ben::str_starts_with(act, ben::String("gen:preset:"))) {
    auto p = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    if ((p == ben::String("strong"))) {
      st.gen_mode = static_cast<int64_t>(0LL);
      st.gen_len = static_cast<int64_t>(24LL);
      st.gen_lower = true;
      st.gen_upper = true;
      st.gen_digits = true;
      st.gen_symbols = true;
      st.gen_no_lookalikes = false;
    } else {
      if ((p == ben::String("legacy"))) {
        st.gen_mode = static_cast<int64_t>(0LL);
        st.gen_len = static_cast<int64_t>(16LL);
        st.gen_no_lookalikes = true;
        st.gen_custom_sym = ben::String("!@#$%");
      } else {
        if ((p == ben::String("phrase"))) {
          st.gen_mode = static_cast<int64_t>(1LL);
          st.gen_pp_words = static_cast<int64_t>(5LL);
          st.gen_pp_case = ben::String("title");
          st.gen_pp_num = true;
        } else {
          if ((p == ben::String("apple"))) {
            st.gen_mode = static_cast<int64_t>(2LL);
            st.gen_pr_groups = static_cast<int64_t>(3LL);
            st.gen_pr_glen = static_cast<int64_t>(6LL);
          } else {
            if ((p == ben::String("pin"))) {
              st.gen_mode = static_cast<int64_t>(3LL);
              st.gen_pin_hex_is_hex = false;
              st.gen_pin_hex_len = static_cast<int64_t>(6LL);
            } else {
              if ((p == ben::String("hex256"))) {
                st.gen_mode = static_cast<int64_t>(3LL);
                st.gen_pin_hex_is_hex = true;
                st.gen_pin_hex_len = static_cast<int64_t>(64LL);
              }
            }
          }
        }
      }
    }
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(785);
  if ((act == ben::String("gen:len_inc"))) {
    if ((st.gen_len < static_cast<int64_t>(128LL))) {
      st.gen_len += static_cast<int64_t>(2LL);
    }
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(790);
  if ((act == ben::String("gen:len_dec"))) {
    if ((st.gen_len > static_cast<int64_t>(6LL))) {
      st.gen_len -= static_cast<int64_t>(2LL);
    }
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(795);
  if ((act == ben::String("gen:tog_lower"))) {
    st.gen_lower = (!st.gen_lower);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(799);
  if ((act == ben::String("gen:tog_upper"))) {
    st.gen_upper = (!st.gen_upper);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(803);
  if ((act == ben::String("gen:tog_digits"))) {
    st.gen_digits = (!st.gen_digits);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(807);
  if ((act == ben::String("gen:tog_symbols"))) {
    st.gen_symbols = (!st.gen_symbols);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(811);
  if ((act == ben::String("gen:tog_lookalikes"))) {
    st.gen_no_lookalikes = (!st.gen_no_lookalikes);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(815);
  if ((act == ben::String("gen:pp_inc"))) {
    if ((st.gen_pp_words < static_cast<int64_t>(14LL))) {
      st.gen_pp_words += static_cast<int64_t>(1LL);
    }
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(820);
  if ((act == ben::String("gen:pp_dec"))) {
    if ((st.gen_pp_words > static_cast<int64_t>(3LL))) {
      st.gen_pp_words -= static_cast<int64_t>(1LL);
    }
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(825);
  if (ben::str_starts_with(act, ben::String("gen:pp_case:"))) {
    st.gen_pp_case = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(829);
  if ((act == ben::String("gen:tog_pp_num"))) {
    st.gen_pp_num = (!st.gen_pp_num);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(833);
  if ((act == ben::String("gen:tog_pp_sym"))) {
    st.gen_pp_sym = (!st.gen_pp_sym);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(837);
  if ((act == ben::String("gen:tog_pr_cap"))) {
    st.gen_pr_cap = (!st.gen_pr_cap);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(841);
  if ((act == ben::String("gen:tog_pr_digit"))) {
    st.gen_pr_digit = (!st.gen_pr_digit);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(845);
  if ((act == ben::String("gen:pin_mode"))) {
    st.gen_pin_hex_is_hex = false;
    st.gen_pin_hex_len = static_cast<int64_t>(6LL);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(850);
  if ((act == ben::String("gen:hex_mode"))) {
    st.gen_pin_hex_is_hex = true;
    st.gen_pin_hex_len = static_cast<int64_t>(64LL);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(855);
  if ((act == ben::String("gen:ph_inc"))) {
    st.gen_pin_hex_len += static_cast<int64_t>(2LL);
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(859);
  if ((act == ben::String("gen:ph_dec"))) {
    if ((st.gen_pin_hex_len > static_cast<int64_t>(4LL))) {
      st.gen_pin_hex_len -= static_cast<int64_t>(2LL);
    }
    ui_state__gen_regenerate(st);
    return;
  }
  BEN_TRACE_LINE(864);
  if ((act == ben::String("gen:copy"))) {
    (void)(core_services__copy_to_clipboard(st.gen_output, true, st.settings.clipboard_clear_secs));
    st.toast_msg = ben::String("Generated password copied.");
    st.active_sheet = ben::String("");
    return;
  }
  BEN_TRACE_LINE(869);
  if ((act == ben::String("gen:apply"))) {
    st.draft_password = st.gen_output;
    st.active_sheet = ben::String("");
    return;
  }
  BEN_TRACE_LINE(875);
  if ((act == ben::String("cv:create"))) {
    if (st.cv_path.trim().empty()) {
      st.cv_error = ben::String("Choose where to save the .kdbx file.");
      return;
    }
    if (st.cv_pw1.empty()) {
      st.cv_error = ben::String("Enter a master password.");
      return;
    }
    if ((st.cv_pw1 != st.cv_pw2)) {
      st.cv_error = ben::String("Master passwords do not match.");
      return;
    }
    auto res = core_vault__vault_create(st.cv_path.trim(), st.cv_name.trim(), st.cv_pw1, st.cv_kf.trim());
    if ((!static_cast<bool>(res))) {
      st.cv_error = (ben::String("Could not create vault at ") + ben::to_str(st.cv_path) + ben::String("."));
      return;
    }
    st.vault = res.unwrap();
    st.unlocked = true;
    st.active_sheet = ben::String("");
    core_config__settings_record_recent(st.settings, st.cv_path.trim(), st.cv_kf.trim(), st.vault.name);
    core_config__settings_save(st.settings);
    st.cv_pw1 = ben::String("");
    st.cv_pw2 = ben::String("");
    st.toast_msg = (ben::String("Created KDBX 4 vault \"") + ben::to_str(st.vault.name) + ben::String("\"."));
    return;
  }
  BEN_TRACE_LINE(900);
  if ((act == ben::String("ng:create"))) {
    auto res = core_vault__vault_create_group(st.vault, st.ng_name, ben::String(""));
    if ((!static_cast<bool>(res))) {
      st.ng_error = ben::String("Group name cannot be empty.");
      return;
    }
    auto g = res.unwrap();
    st.active_sheet = ben::String("");
    st.filter_kind = ben::String("group");
    st.filter_group_uuid = g.uuid;
    ui_app___select_first_filtered(st);
    ui_app___save_vault_and_toast(st, (ben::String("Created group \"") + ben::to_str(g.name) + ben::String("\".")));
    return;
  }
  BEN_TRACE_LINE(914);
  if ((act == ben::String("cs:refresh"))) {
    ui_app___open_cloud_sheet(st, st.cs_pull_mode);
    return;
  }
  BEN_TRACE_LINE(917);
  if (ben::str_starts_with(act, ben::String("cs:pick_remote:"))) {
    st.cs_sel_remote = ben::ben_slice(act, static_cast<int64_t>(15LL), static_cast<int64_t>(act.size()));
    st.cs_subpath = ben::String("");
    st.cs_items = core_cloud_sync__list_remote_items(st.cs_sel_remote, ben::String(""));
    return;
  }
  BEN_TRACE_LINE(922);
  if (ben::str_starts_with(act, ben::String("cs:cd:"))) {
    st.cs_subpath = ben::ben_slice(act, static_cast<int64_t>(6LL), static_cast<int64_t>(act.size()));
    st.cs_items = core_cloud_sync__list_remote_items(st.cs_sel_remote, st.cs_subpath);
    return;
  }
  BEN_TRACE_LINE(926);
  if (ben::str_starts_with(act, ben::String("cs:pick_file:"))) {
    st.cs_remote_path = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(929);
  if ((act == ben::String("cs:tog_auto"))) {
    st.cs_sync_on_save = (!st.cs_sync_on_save);
    return;
  }
  BEN_TRACE_LINE(932);
  if ((act == ben::String("cs:link_sync"))) {
    auto lk = CloudSyncLink{st.vault.path, st.cs_sel_remote, st.cs_sel_display, st.cs_remote_path.trim(), static_cast<int64_t>(300LL), st.cs_sync_on_save, ben::String(""), ben::String("")};
    core_config__settings_set_cloud_link(st.settings, lk);
    core_config__settings_save(st.settings);
    auto sr = core_cloud_sync__sync_vault(st.vault, lk);
    if (static_cast<bool>(sr)) {
      st.active_sheet = ben::String("");
      st.toast_msg = __ben_field_or_msg(sr.unwrap());
    } else {
      st.cs_error = ben::String("Sync failed (check rclone remote).");
    }
    return;
  }
  BEN_TRACE_LINE(952);
  if ((act == ben::String("cs:pull"))) {
    auto rp = st.cs_remote_path.trim();
    if ((st.cs_sel_remote.empty() || rp.empty())) {
      st.cs_error = ben::String("Choose a remote drive and vault path.");
      return;
    }
    auto fname = fs__basename(rp);
    if (fname.empty()) {
      fname = ben::String("CloudVault.kdbx");
    }
    auto ddir = core_paths__data_dir();
    auto dest = (ben::to_str(ddir) + ben::String("/vaults/") + ben::to_str(fname));
    auto pr = core_cloud_sync__pull_vault(st.cs_sel_remote, rp, dest);
    if ((!static_cast<bool>(pr))) {
      st.cs_error = (ben::String("Download failed from ") + ben::to_str(st.cs_sel_remote) + ben::String(":") + ben::to_str(rp));
      return;
    }
    st.uv_vault_path = dest;
    auto lk = CloudSyncLink{ben::move(dest), st.cs_sel_remote, st.cs_sel_display, ben::move(rp), static_cast<int64_t>(300LL), true, ben::to_str(ben::time_unix_secs()), ben::String("")};
    core_config__settings_set_cloud_link(st.settings, lk);
    core_config__settings_save(st.settings);
    st.active_sheet = ben::String("");
    st.focused_field = ben::String("uv_pw");
    st.toast_msg = (ben::String("Downloaded ") + ben::to_str(fname) + ben::String(". Enter master password to unlock."));
    return;
  }
  BEN_TRACE_LINE(985);
  if (ben::str_starts_with(act, ben::String("bs:install:"))) {
    auto bid = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    (void)(core_browser__install_browser_manifest(bid, true, false));
    st.bs_browsers = core_browser__detect_browsers();
    st.bs_hint = (ben::String("Installed Latch native host manifest for ") + ben::to_str(bid) + ben::String("."));
    return;
  }
  BEN_TRACE_LINE(991);
  if (ben::str_starts_with(act, ben::String("bs:tog_latch:"))) {
    auto bid = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    { auto __ben_iter = st.bs_browsers;
    for (const auto& b : __ben_iter) {
      if ((b.id == bid)) {
        (void)(core_browser__install_browser_manifest(bid, (!b.installed), b.keepassxc_compat_installed));
        break;
      }
    } }
    st.bs_browsers = core_browser__detect_browsers();
    return;
  }
  BEN_TRACE_LINE(999);
  if (ben::str_starts_with(act, ben::String("bs:tog_kpxc:"))) {
    auto bid = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    { auto __ben_iter = st.bs_browsers;
    for (const auto& b : __ben_iter) {
      if ((b.id == bid)) {
        (void)(core_browser__install_browser_manifest(bid, b.installed, (!b.keepassxc_compat_installed)));
        break;
      }
    } }
    st.bs_browsers = core_browser__detect_browsers();
    return;
  }
  BEN_TRACE_LINE(1007);
  if (ben::str_starts_with(act, ben::String("bs:revoke:"))) {
    auto aid = ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size()));
    ben::Array<BrowserAssociation> kept;
    { auto __ben_iter = st.vault.associations;
    for (const auto& a : __ben_iter) {
      if ((a.id != aid)) {
        kept.push_back(a);
      }
    } }
    st.vault.associations = ben::move(kept);
    st.vault.dirty = true;
    ui_app___save_vault_and_toast(st, ben::String("Revoked paired browser."));
    return;
  }
  BEN_TRACE_LINE(1019);
  if ((act == ben::String("at:authorize"))) {
    auto ok = core_autotype__authorize_portal();
    st.at_portal_ok = ok;
    if (ok) {
      st.toast_msg = ben::String("RemoteDesktop portal authorized.");
    } else {
      st.at_error = ben::String("xdg-desktop-portal not reachable.");
    }
    return;
  }
  BEN_TRACE_LINE(1027);
  if ((act == ben::String("at:save"))) {
    st.settings.default_autotype_sequence = st.at_seq_draft.trim();
    core_config__settings_save(st.settings);
    st.active_sheet = ben::String("");
    st.toast_msg = ben::String("Auto-Type settings saved.");
    return;
  }
  BEN_TRACE_LINE(1033);
  if (ben::str_starts_with(act, ben::String("qat:type:"))) {
    auto u = ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size()));
    st.active_sheet = ben::String("");
    { auto __ben_iter = st.vault.entries;
    for (const auto& e : __ben_iter) {
      if ((e.uuid == u)) {
        st.toast_msg = core_autotype__perform_autotype(e, st.qat_mode, st.settings.default_autotype_sequence, static_cast<int64_t>(200LL));
        break;
      }
    } }
    return;
  }
  BEN_TRACE_LINE(1043);
  if (ben::str_starts_with(act, ben::String("ss:app:"))) {
    st.ss_appearance = ben::ben_slice(act, static_cast<int64_t>(7LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(1046);
  if ((act == ben::String("ss:al_inc"))) {
    st.ss_auto_lock_mins += static_cast<int64_t>(5LL);
    return;
  }
  BEN_TRACE_LINE(1049);
  if ((act == ben::String("ss:al_dec"))) {
    if ((st.ss_auto_lock_mins >= static_cast<int64_t>(5LL))) {
      st.ss_auto_lock_mins -= static_cast<int64_t>(5LL);
    } else {
      st.ss_auto_lock_mins = static_cast<int64_t>(0LL);
    }
    return;
  }
  BEN_TRACE_LINE(1055);
  if ((act == ben::String("ss:cl_inc"))) {
    st.ss_clip_clear_secs += static_cast<int64_t>(5LL);
    return;
  }
  BEN_TRACE_LINE(1058);
  if ((act == ben::String("ss:cl_dec"))) {
    if ((st.ss_clip_clear_secs >= static_cast<int64_t>(5LL))) {
      st.ss_clip_clear_secs -= static_cast<int64_t>(5LL);
    } else {
      st.ss_clip_clear_secs = static_cast<int64_t>(0LL);
    }
    return;
  }
  BEN_TRACE_LINE(1064);
  if ((act == ben::String("ss:tog_qu"))) {
    st.ss_quick_unlock = (!st.ss_quick_unlock);
    return;
  }
  BEN_TRACE_LINE(1067);
  if ((act == ben::String("ss:tog_kr"))) {
    st.ss_save_keyring = (!st.ss_save_keyring);
    return;
  }
  BEN_TRACE_LINE(1070);
  if ((act == ben::String("ss:tog_ls"))) {
    st.ss_lock_screen = (!st.ss_lock_screen);
    return;
  }
  BEN_TRACE_LINE(1073);
  if ((act == ben::String("ss:tog_sl"))) {
    st.ss_lock_sleep = (!st.ss_lock_sleep);
    return;
  }
  BEN_TRACE_LINE(1076);
  if ((act == ben::String("ss:tog_lc"))) {
    st.ss_lock_close = (!st.ss_lock_close);
    return;
  }
  BEN_TRACE_LINE(1079);
  if ((act == ben::String("ss:tog_ct"))) {
    st.ss_close_tray = (!st.ss_close_tray);
    return;
  }
  BEN_TRACE_LINE(1082);
  if ((act == ben::String("ss:save"))) {
    st.settings.appearance = st.ss_appearance;
    st.settings.auto_lock_secs = (st.ss_auto_lock_mins * static_cast<int64_t>(60LL));
    st.settings.clipboard_clear_secs = st.ss_clip_clear_secs;
    st.settings.quick_unlock = st.ss_quick_unlock;
    st.settings.save_password_in_keyring = st.ss_save_keyring;
    st.settings.lock_on_screen_lock = st.ss_lock_screen;
    st.settings.lock_on_sleep = st.ss_lock_sleep;
    st.settings.lock_on_close = st.ss_lock_close;
    st.settings.close_to_tray = st.ss_close_tray;
    core_config__settings_save(st.settings);
    st.active_sheet = ben::String("");
    st.toast_msg = ben::String("Settings saved.");
    return;
  }
  BEN_TRACE_LINE(1098);
  if (ben::str_starts_with(act, ben::String("hist:restore:"))) {
    auto idx = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size())), static_cast<int64_t>(0LL));
    (void)(core_vault__vault_restore_history(st.vault, st.selected_uuid, idx));
    st.active_sheet = ben::String("");
    ui_app___save_vault_and_toast(st, ben::String("Restored previous entry version."));
    return;
  }
  BEN_TRACE_LINE(1104);
  if (ben::str_starts_with(act, ben::String("lc:jump:"))) {
    st.selected_uuid = ben::ben_slice(act, static_cast<int64_t>(8LL), static_cast<int64_t>(act.size()));
    st.active_sheet = ben::String("");
    st.editing_entry = false;
    return;
  }
  BEN_TRACE_LINE(1109);
  ben::Unit{};
}

void ui_app__handle_key_event(AppState& st, int64_t kc, const ben::String& ch) {
  BEN_TRACE_FN("ui_app__handle_key_event", "src/ui_app.ben", 1111);
  BEN_TRACE_LINE(1112);
  if ((kc == static_cast<int64_t>(1LL))) {
    if (st.menu_open) {
      st.menu_open = false;
    } else {
      if (st.ctx_menu_open) {
        st.ctx_menu_open = false;
      } else {
        if ((!st.active_sheet.empty())) {
          st.active_sheet = ben::String("");
        } else {
          if (st.editing_entry) {
            st.editing_entry = false;
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(1123);
  if ((kc == static_cast<int64_t>(28LL))) {
    if ((st.active_sheet == ben::String("create_vault"))) {
      ui_app__dispatch_action(st, ben::String("cv:create"));
      return;
    }
    if ((st.active_sheet == ben::String("new_group"))) {
      ui_app__dispatch_action(st, ben::String("ng:create"));
      return;
    }
    if ((st.active_sheet == ben::String("quick_autotype"))) {
      auto q = st.qat_query.trim().to_lower();
      { auto __ben_iter = st.vault.entries;
      for (const auto& e : __ben_iter) {
        if (e.in_recycle_bin) {
          continue;
        }
        if ((q.empty() || ben::contains_any((ben::to_str(e.title) + ben::String(" ") + ben::to_str(e.username) + ben::String(" ") + ben::to_str(e.url)).to_lower(), q))) {
          ui_app__dispatch_action(st, (ben::String("qat:type:") + ben::to_str(e.uuid)));
          return;
        }
      } }
      return;
    }
    if (((!st.unlocked) && st.active_sheet.empty())) {
      ui_app___do_unlock(st);
      return;
    }
  }
  BEN_TRACE_LINE(1143);
  auto f = st.focused_field;
  BEN_TRACE_LINE(1144);
  if ((f == ben::String("uv_path"))) {
    st.uv_vault_path = ui__key_edit(st.uv_vault_path, kc, ch);
  } else {
    if ((f == ben::String("uv_pw"))) {
      st.uv_password = ui__key_edit(st.uv_password, kc, ch);
    } else {
      if ((f == ben::String("uv_kf"))) {
        st.uv_keyfile_path = ui__key_edit(st.uv_keyfile_path, kc, ch);
      } else {
        if ((f == ben::String("search"))) {
          st.search_query = ui__key_edit(st.search_query, kc, ch);
          ui_app___select_first_filtered(st);
        } else {
          if ((f == ben::String("draft_title"))) {
            st.draft_title = ui__key_edit(st.draft_title, kc, ch);
          } else {
            if ((f == ben::String("draft_user"))) {
              st.draft_username = ui__key_edit(st.draft_username, kc, ch);
            } else {
              if ((f == ben::String("draft_pw"))) {
                st.draft_password = ui__key_edit(st.draft_password, kc, ch);
              } else {
                if ((f == ben::String("draft_url"))) {
                  st.draft_url = ui__key_edit(st.draft_url, kc, ch);
                } else {
                  if ((f == ben::String("draft_totp"))) {
                    st.draft_totp_uri = ui__key_edit(st.draft_totp_uri, kc, ch);
                  } else {
                    if ((f == ben::String("draft_tags"))) {
                      st.draft_tags = ui__key_edit(st.draft_tags, kc, ch);
                    } else {
                      if ((f == ben::String("draft_notes"))) {
                        st.draft_notes = ui__key_edit(st.draft_notes, kc, ch);
                      } else {
                        if ((f == ben::String("draft_at_seq"))) {
                          st.draft_at_seq = ui__key_edit(st.draft_at_seq, kc, ch);
                        } else {
                          if ((f == ben::String("cv_name"))) {
                            st.cv_name = ui__key_edit(st.cv_name, kc, ch);
                          } else {
                            if ((f == ben::String("cv_path"))) {
                              st.cv_path = ui__key_edit(st.cv_path, kc, ch);
                            } else {
                              if ((f == ben::String("cv_pw1"))) {
                                st.cv_pw1 = ui__key_edit(st.cv_pw1, kc, ch);
                              } else {
                                if ((f == ben::String("cv_pw2"))) {
                                  st.cv_pw2 = ui__key_edit(st.cv_pw2, kc, ch);
                                } else {
                                  if ((f == ben::String("ng_name"))) {
                                    st.ng_name = ui__key_edit(st.ng_name, kc, ch);
                                  } else {
                                    if ((f == ben::String("gen_pattern"))) {
                                      st.gen_pattern = ui__key_edit(st.gen_pattern, kc, ch);
                                      ui_state__gen_regenerate(st);
                                    } else {
                                      if ((f == ben::String("cs_path"))) {
                                        st.cs_remote_path = ui__key_edit(st.cs_remote_path, kc, ch);
                                      } else {
                                        if ((f == ben::String("at_seq"))) {
                                          st.at_seq_draft = ui__key_edit(st.at_seq_draft, kc, ch);
                                        } else {
                                          if ((f == ben::String("qat_query"))) {
                                            st.qat_query = ui__key_edit(st.qat_query, kc, ch);
                                          }
                                        }
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(1188);
  ben::Unit{};
}

