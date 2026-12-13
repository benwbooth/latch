#include "ben_common.hpp"

El ui_unlock__build_unlock_view(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_unlock__build_unlock_view", "src/ui_unlock.ben", 7);
  BEN_TRACE_LINE(8);
  int64_t card_w = static_cast<int64_t>(480LL);
  BEN_TRACE_LINE(9);
  if (((win_w - static_cast<int64_t>(48LL)) < card_w)) {
    card_w = (win_w - static_cast<int64_t>(48LL));
  }
  BEN_TRACE_LINE(11);
  if ((card_w < static_cast<int64_t>(300LL))) {
    card_w = static_cast<int64_t>(300LL);
  }
  BEN_TRACE_LINE(14);
  ben::Array<El> children;
  BEN_TRACE_LINE(17);
  auto badge = ui__Card(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(13LL), ui__color_rgb(static_cast<int64_t>(32LL), static_cast<int64_t>(104LL), static_cast<int64_t>(224LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(55LL)), ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Icon(ben::String("object-locked-symbolic|system-lock-screen-symbolic"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("")), ui__Spacer(static_cast<int64_t>(1LL)))), ui__Spacer(static_cast<int64_t>(1LL))));
  BEN_TRACE_LINE(26);
  auto hdr_text = ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Latch"), static_cast<int64_t>(21LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(ben::String("KeePass-compatible vault with native cloud sync"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String(""))));
  BEN_TRACE_LINE(30);
  children.push_back(ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(52LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ben::move(badge), ben::move(hdr_text))));
  BEN_TRACE_LINE(33);
  if ((!st.settings.recent_vaults.empty())) {
    ben::Array<El> rec_rows;
    int64_t count = static_cast<int64_t>(0LL);
    { auto __ben_iter = st.settings.recent_vaults;
    for (const auto& rv : __ben_iter) {
      if ((count >= static_cast<int64_t>(2LL))) {
        break;
      }
      auto is_active = (st.uv_vault_path == rv.path);
      auto bg = th.field_bg;
      auto bd = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
      auto ico_fg = th.fg_sec;
      auto title_fg = th.fg;
      if (is_active) {
        bg = ui__rgba(th.accent.r, th.accent.g, th.accent.b, static_cast<int64_t>(42LL));
        bd = th.accent;
        ico_fg = th.accent;
      }
      auto nm = rv.name;
      if (nm.empty()) {
        nm = ben::String("Vault");
      }
      auto row_card = ui__Card(static_cast<int64_t>(7LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(38LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), bg, bd, (ben::String("unlock:recent:") + ben::to_str(rv.path)), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Icon(ben::String("object-locked-symbolic|lock-symbolic"), static_cast<int64_t>(14LL), static_cast<int64_t>(14LL), ico_fg, ben::String("")), ui__Column(static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(nm, static_cast<int64_t>(12LL), is_active, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), title_fg, ben::String("")), ui__Label(rv.path, static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(11LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
      rec_rows.push_back(row_card);
      count += static_cast<int64_t>(1LL);
    } }
    children.push_back(ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Recent Vaults"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, rec_rows))));
  }
  BEN_TRACE_LINE(68);
  children.push_back(ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Vault File (.kdbx)"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__TextField(st.uv_vault_path, ben::String("/path/to/Passwords.kdbx"), (st.focused_field == ben::String("uv_path")), (card_w - static_cast<int64_t>(134LL)), ben::String("focus:uv_path"), ben::String(""), static_cast<int64_t>(0LL)), ui__Button(ben::String("Browse…"), static_cast<int64_t>(86LL), static_cast<int64_t>(34LL), static_cast<int64_t>(8LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("unlock:browse_vault")))))));
  BEN_TRACE_LINE(76);
  if ((core_services__keyring_supported() && (st.settings.save_password_in_keyring || st.settings.quick_unlock))) {
    auto hint_txt = ben::String("Unlock once with your master password or keyfile to enable quick unlock for this session.");
    if (st.settings.save_password_in_keyring) {
      hint_txt = ben::String("Unlock once with your master password to save it in your login keychain for quick unlock.");
    }
    children.push_back(ui__WrapLabel(hint_txt, static_cast<int64_t>(11LL), false, th.fg_sec));
  }
  BEN_TRACE_LINE(83);
  auto pw_shown = ui_theme__mask_dots(st.uv_password);
  BEN_TRACE_LINE(84);
  if (st.uv_show_pass) {
    pw_shown = st.uv_password;
  }
  BEN_TRACE_LINE(86);
  auto eye_lbl = ben::String("Show");
  BEN_TRACE_LINE(87);
  if (st.uv_show_pass) {
    eye_lbl = ben::String("Hide");
  }
  BEN_TRACE_LINE(89);
  children.push_back(ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Master Password"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__TextField(pw_shown, ben::String("Enter master password"), (st.focused_field == ben::String("uv_pw")), (card_w - static_cast<int64_t>(106LL)), ben::String("focus:uv_pw"), ben::String(""), static_cast<int64_t>(0LL)), ui__Button(eye_lbl, static_cast<int64_t>(58LL), static_cast<int64_t>(34LL), static_cast<int64_t>(8LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("unlock:toggle_show")))))));
  BEN_TRACE_LINE(98);
  children.push_back(ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Key File (optional)"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__TextField(st.uv_keyfile_path, ben::String("None (optional .keyx / keyfile)"), (st.focused_field == ben::String("uv_kf")), (card_w - static_cast<int64_t>(134LL)), ben::String("focus:uv_kf"), ben::String(""), static_cast<int64_t>(0LL)), ui__Button(ben::String("Pick…"), static_cast<int64_t>(86LL), static_cast<int64_t>(34LL), static_cast<int64_t>(8LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("unlock:browse_keyfile")))))));
  BEN_TRACE_LINE(107);
  if (core_services__keyring_supported()) {
    children.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), [&]() { auto _v0 = ui__Switch(ben::String("Save password in login keychain"), st.uv_remember_keyring, static_cast<int64_t>(260LL), ben::String("unlock:toggle_keyring")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(113);
  if ((!st.uv_error.empty())) {
    children.push_back(ui__WrapLabel(st.uv_error, static_cast<int64_t>(12LL), false, th.danger));
  }
  BEN_TRACE_LINE(117);
  auto can_unlock = ((!st.uv_vault_path.trim().empty()) && ((!st.uv_password.empty()) || (!st.uv_keyfile_path.trim().empty())));
  BEN_TRACE_LINE(118);
  if (can_unlock) {
    children.push_back(ui__Button(ben::String("Unlock"), (card_w - static_cast<int64_t>(40LL)), static_cast<int64_t>(36LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(18LL), static_cast<int64_t>(14LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("unlock:submit")));
  } else {
    children.push_back(ui__Button(ben::String("Unlock"), (card_w - static_cast<int64_t>(40LL)), static_cast<int64_t>(36LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(18LL), static_cast<int64_t>(14LL), true, true, false, true, ui__color_rgb(static_cast<int64_t>(22LL), static_cast<int64_t>(72LL), static_cast<int64_t>(128LL)), true, ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("unlock:submit")));
  }
  BEN_TRACE_LINE(123);
  children.push_back(ui__Divider());
  BEN_TRACE_LINE(126);
  children.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("New Vault…"), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:create_vault")), ui__Button(ben::String("Open from Cloud…"), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:open_cloud")), ui__Button(ben::String("Try Sample"), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, true, th.fg, ben::String("unlock:sample")), ui__Spacer(static_cast<int64_t>(1LL)))));
  BEN_TRACE_LINE(134);
  auto card = ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(9LL), card_w, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), th.glass_bg, th.glass_rim, ben::String(""), children);
  BEN_TRACE_LINE(136);
  return ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.window_bg, ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ben::move(card), ui__Spacer(static_cast<int64_t>(1LL)))), ui__Spacer(static_cast<int64_t>(1LL))));
}

