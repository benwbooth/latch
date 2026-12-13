#include "ben_common.hpp"

El ui_sheets___sheet_wrap(const ben::String& title, int64_t width, int64_t pref_h, int64_t win_w, int64_t win_h, const LatchTheme& th, const ben::Array<El>& body, const ben::Array<El>& buttons) {
  BEN_TRACE_FN("ui_sheets___sheet_wrap", "src/ui_sheets.ben", 11);
  BEN_TRACE_LINE(12);
  auto cw = width;
  BEN_TRACE_LINE(13);
  if (((win_w - static_cast<int64_t>(32LL)) < cw)) {
    cw = (win_w - static_cast<int64_t>(32LL));
  }
  BEN_TRACE_LINE(15);
  if ((cw < static_cast<int64_t>(280LL))) {
    cw = static_cast<int64_t>(280LL);
  }
  BEN_TRACE_LINE(17);
  auto px = ((win_w - cw) / static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(18);
  if ((px < static_cast<int64_t>(16LL))) {
    px = static_cast<int64_t>(16LL);
  }
  BEN_TRACE_LINE(20);
  auto py = ((win_h - pref_h) / static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(21);
  if ((py < static_cast<int64_t>(58LL))) {
    py = static_cast<int64_t>(58LL);
  }
  BEN_TRACE_LINE(23);
  ben::Array<El> ch;
  BEN_TRACE_LINE(24);
  if ((!title.empty())) {
    ch.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(title, static_cast<int64_t>(16LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("×"), static_cast<int64_t>(26LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg_sec, ben::String("sheet:close")))));
  }
  BEN_TRACE_LINE(29);
  { auto __ben_iter = body;
  for (const auto& b : __ben_iter) {
    ch.push_back(b);
  } }
  BEN_TRACE_LINE(31);
  if ((!buttons.empty())) {
    ben::Array<El> btn_row = [&]() { auto _v0 = ui__Spacer(static_cast<int64_t>(1LL)); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
    { auto __ben_iter = buttons;
    for (const auto& bt : __ben_iter) {
      btn_row.push_back(bt);
    } }
    ch.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), btn_row));
  }
  BEN_TRACE_LINE(36);
  auto panel = ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(12LL), cw, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), th.glass_menu_bg, th.glass_rim, ben::String("sheet:noop"), ch);
  BEN_TRACE_LINE(37);
  return ui__Popup(px, py, cw, ben::String("sheet:close"), [&]() { auto _v0 = ben::move(panel); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets___menu_item(const ben::String& text, const ben::String& action, const LatchTheme& th) {
  BEN_TRACE_FN("ui_sheets___menu_item", "src/ui_sheets.ben", 39);
  BEN_TRACE_LINE(40);
  return ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), true, ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)), action, [&]() { auto _v0 = ui__Label(text, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets___menu_sep(const LatchTheme& th) {
  BEN_TRACE_FN("ui_sheets___menu_sep", "src/ui_sheets.ben", 44);
  BEN_TRACE_LINE(45);
  return ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.separator, ben::String(""), {});
}

El ui_sheets__build_app_menu(const AppState& st, const LatchTheme& th, int64_t win_w) {
  BEN_TRACE_FN("ui_sheets__build_app_menu", "src/ui_sheets.ben", 47);
  BEN_TRACE_LINE(48);
  auto menu_x = (win_w - static_cast<int64_t>(270LL));
  BEN_TRACE_LINE(49);
  if ((menu_x < static_cast<int64_t>(12LL))) {
    menu_x = static_cast<int64_t>(12LL);
  }
  BEN_TRACE_LINE(51);
  ben::Array<El> items = ben::make_arr_or_tup(ui_sheets___menu_item(ben::String("Settings…"), ben::String("menu:settings"), th), ui_sheets___menu_item(ben::String("Password Generator…"), ben::String("menu:gen"), th), ui_sheets___menu_item(ben::String("Browser Integration…"), ben::String("menu:browser"), th), ui_sheets___menu_item(ben::String("Global Hotkeys & Auto-Type…"), ben::String("menu:autotype_cfg"), th), ui_sheets___menu_sep(th), ui_sheets___menu_item(ben::String("New Vault…"), ben::String("menu:new_vault"), th), ui_sheets___menu_item(ben::String("Open from Cloud…"), ben::String("menu:open_cloud"), th));
  BEN_TRACE_LINE(60);
  if (st.unlocked) {
    items.push_back(ui_sheets___menu_sep(th));
    items.push_back(ui_sheets___menu_item(ben::String("New Entry (Ctrl+N)"), ben::String("menu:new_entry"), th));
    items.push_back(ui_sheets___menu_item(ben::String("New Group…"), ben::String("menu:new_group"), th));
    items.push_back(ui_sheets___menu_item(ben::String("Cloud Sync Settings…"), ben::String("menu:cloud"), th));
    items.push_back(ui_sheets___menu_item(ben::String("Quick Auto-Type Picker…"), ben::String("menu:quick_at"), th));
    items.push_back(ui_sheets___menu_item(ben::String("Check Logins…"), ben::String("menu:check_logins"), th));
    items.push_back(ui_sheets___menu_item(ben::String("Enable Auto-Type Everywhere…"), ben::String("menu:autotype_all"), th));
    items.push_back(ui_sheets___menu_sep(th));
    items.push_back(ui_sheets___menu_item(ben::String("Lock Vault (Ctrl+L)"), ben::String("menu:lock"), th));
  }
  BEN_TRACE_LINE(70);
  items.push_back(ui_sheets___menu_sep(th));
  BEN_TRACE_LINE(71);
  items.push_back(ui_sheets___menu_item(ben::String("Quit Latch (Ctrl+Q)"), ben::String("window:close"), th));
  BEN_TRACE_LINE(72);
  auto panel = ui__Card(static_cast<int64_t>(6LL), static_cast<int64_t>(2LL), static_cast<int64_t>(254LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.glass_menu_bg, th.glass_rim, ben::String("menu:noop"), items);
  BEN_TRACE_LINE(73);
  return ui__Popup(menu_x, static_cast<int64_t>(50LL), static_cast<int64_t>(254LL), ben::String("menu:close"), [&]() { auto _v0 = ben::move(panel); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets__build_entry_context_menu(const AppState& st, const LatchTheme& th) {
  BEN_TRACE_FN("ui_sheets__build_entry_context_menu", "src/ui_sheets.ben", 75);
  BEN_TRACE_LINE(76);
  auto sel_opt = ui_state__selected_entry(st);
  BEN_TRACE_LINE(77);
  if (sel_opt.is_none()) {
    return ui__Popup(st.ctx_x, st.ctx_y, static_cast<int64_t>(210LL), ben::String("ctx:close"), {});
  }
  BEN_TRACE_LINE(79);
  auto e = sel_opt.unwrap();
  BEN_TRACE_LINE(80);
  ben::Array<El> items = ben::make_arr_or_tup(ui_sheets___menu_item(ben::String("Copy Username"), (ben::String("ctx:copy_user:") + ben::to_str(e.uuid)), th), ui_sheets___menu_item(ben::String("Copy Password"), (ben::String("ctx:copy_pass:") + ben::to_str(e.uuid)), th));
  BEN_TRACE_LINE(84);
  if ((!e.totp_uri.trim().empty())) {
    items.push_back(ui_sheets___menu_item(ben::String("Copy 2FA Code"), (ben::String("ctx:copy_totp:") + ben::to_str(e.uuid)), th));
  }
  BEN_TRACE_LINE(86);
  if ((!e.url.trim().empty())) {
    items.push_back(ui_sheets___menu_item(ben::String("Copy Website URL"), (ben::String("ctx:copy_url:") + ben::to_str(e.uuid)), th));
    items.push_back(ui_sheets___menu_item(ben::String("Open Website"), (ben::String("ctx:open_url:") + ben::to_str(e.uuid)), th));
  }
  BEN_TRACE_LINE(89);
  items.push_back(ui_sheets___menu_sep(th));
  BEN_TRACE_LINE(90);
  items.push_back(ui_sheets___menu_item(ben::String("Auto-Type"), (ben::String("ctx:autotype:") + ben::to_str(e.uuid)), th));
  BEN_TRACE_LINE(91);
  items.push_back(ui_sheets___menu_item(ben::String("Edit Entry"), (ben::String("ctx:edit:") + ben::to_str(e.uuid)), th));
  BEN_TRACE_LINE(92);
  items.push_back(ui_sheets___menu_sep(th));
  BEN_TRACE_LINE(93);
  if (e.in_recycle_bin) {
    items.push_back(ui_sheets___menu_item(ben::String("Restore from Trash"), (ben::String("ctx:restore:") + ben::to_str(e.uuid)), th));
    items.push_back(ui_sheets___menu_item(ben::String("Delete Permanently…"), (ben::String("ctx:delete:") + ben::to_str(e.uuid)), th));
  } else {
    items.push_back(ui_sheets___menu_item(ben::String("Move to Recycle Bin"), (ben::String("ctx:delete:") + ben::to_str(e.uuid)), th));
  }
  BEN_TRACE_LINE(98);
  auto panel = ui__Card(static_cast<int64_t>(6LL), static_cast<int64_t>(2LL), static_cast<int64_t>(224LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.glass_menu_bg, th.glass_rim, ben::String("ctx:noop"), items);
  BEN_TRACE_LINE(99);
  return ui__Popup(st.ctx_x, st.ctx_y, static_cast<int64_t>(224LL), ben::String("ctx:close"), [&]() { auto _v0 = ben::move(panel); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets___tab_pill(const ben::String& label, bool active, const ben::String& action, const LatchTheme& th) {
  BEN_TRACE_FN("ui_sheets___tab_pill", "src/ui_sheets.ben", 101);
  BEN_TRACE_LINE(102);
  auto bg = th.field_bg;
  BEN_TRACE_LINE(103);
  auto fg = th.fg;
  BEN_TRACE_LINE(104);
  if (active) {
    bg = th.accent;
    fg = th.accent_text;
  }
  BEN_TRACE_LINE(107);
  return ui__Button(label, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, active, true, (!active), bg, true, fg, action);
}

El ui_sheets___build_generator_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_generator_sheet", "src/ui_sheets.ben", 109);
  BEN_TRACE_LINE(110);
  auto sinfo = core_generator__evaluate_strength(st.gen_output);
  BEN_TRACE_LINE(111);
  auto pct = (((sinfo.score + static_cast<int64_t>(1LL)) * static_cast<int64_t>(100LL)) / static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(112);
  auto scol = th.danger;
  BEN_TRACE_LINE(113);
  if ((sinfo.score >= static_cast<int64_t>(3LL))) {
    scol = th.good;
  } else {
    if ((sinfo.score == static_cast<int64_t>(2LL))) {
      scol = ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(214LL), static_cast<int64_t>(10LL));
    }
  }
  BEN_TRACE_LINE(118);
  auto presets = ui__Flow(static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), ben::make_arr_or_tup(ui__Label(ben::String("Presets:"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Button(ben::String("Strong 24"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(7LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:preset:strong")), ui__Button(ben::String("Safe Web"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(7LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:preset:legacy")), ui__Button(ben::String("Passphrase"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(7LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:preset:phrase")), ui__Button(ben::String("Readable"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(7LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:preset:apple")), ui__Button(ben::String("6-PIN"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(7LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:preset:pin")), ui__Button(ben::String("256 Hex"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(7LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:preset:hex256"))));
  BEN_TRACE_LINE(128);
  auto tabs = ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_sheets___tab_pill(ben::String("Random"), (st.gen_mode == static_cast<int64_t>(0LL)), ben::String("gen:mode:0"), th), ui_sheets___tab_pill(ben::String("Passphrase"), (st.gen_mode == static_cast<int64_t>(1LL)), ben::String("gen:mode:1"), th), ui_sheets___tab_pill(ben::String("Readable"), (st.gen_mode == static_cast<int64_t>(2LL)), ben::String("gen:mode:2"), th), ui_sheets___tab_pill(ben::String("PIN / Hex"), (st.gen_mode == static_cast<int64_t>(3LL)), ben::String("gen:mode:3"), th), ui_sheets___tab_pill(ben::String("Pattern"), (st.gen_mode == static_cast<int64_t>(4LL)), ben::String("gen:mode:4"), th)));
  BEN_TRACE_LINE(136);
  auto out_box = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(st.gen_output, static_cast<int64_t>(14LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("@icon:refresh"), static_cast<int64_t>(30LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.card_bg, true, th.fg, ben::String("gen:regen")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(143);
  auto meter = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(140LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, [&]() { auto _v0 = ui__Progress(pct, static_cast<int64_t>(6LL)); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Label((ben::to_str(sinfo.label) + ben::String(" · ") + ben::to_str(sinfo.entropy_bits) + ben::String(" bits of entropy")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), scol, ben::String(""))));
  BEN_TRACE_LINE(148);
  ben::Array<El> mode_body;
  BEN_TRACE_LINE(149);
  if ((st.gen_mode == static_cast<int64_t>(0LL))) {
    mode_body.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Length: ") + ben::to_str(st.gen_len)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(95LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("-"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:len_dec")), ui__Button(ben::String("+"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:len_inc")), ui__Spacer(static_cast<int64_t>(1LL)))));
    mode_body.push_back(ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Switch(ben::String("a–z Lower"), st.gen_lower, static_cast<int64_t>(130LL), ben::String("gen:tog_lower")), ui__Switch(ben::String("A–Z Upper"), st.gen_upper, static_cast<int64_t>(130LL), ben::String("gen:tog_upper")), ui__Switch(ben::String("0–9 Digits"), st.gen_digits, static_cast<int64_t>(130LL), ben::String("gen:tog_digits")))));
    mode_body.push_back(ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Switch(ben::String("!@# Symbols"), st.gen_symbols, static_cast<int64_t>(140LL), ben::String("gen:tog_symbols")), ui__Switch(ben::String("Avoid lookalikes (0O1lI)"), st.gen_no_lookalikes, static_cast<int64_t>(210LL), ben::String("gen:tog_lookalikes")))));
  } else {
    if ((st.gen_mode == static_cast<int64_t>(1LL))) {
      mode_body.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Words: ") + ben::to_str(st.gen_pp_words)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(95LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("-"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:pp_dec")), ui__Button(ben::String("+"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:pp_inc")), ui__Spacer(static_cast<int64_t>(1LL)), ui_sheets___tab_pill(ben::String("Title"), (st.gen_pp_case == ben::String("title")), ben::String("gen:pp_case:title"), th), ui_sheets___tab_pill(ben::String("lower"), (st.gen_pp_case == ben::String("lower")), ben::String("gen:pp_case:lower"), th), ui_sheets___tab_pill(ben::String("UPPER"), (st.gen_pp_case == ben::String("upper")), ben::String("gen:pp_case:upper"), th))));
      mode_body.push_back(ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Switch(ben::String("Include Number"), st.gen_pp_num, static_cast<int64_t>(160LL), ben::String("gen:tog_pp_num")), ui__Switch(ben::String("Include Symbol"), st.gen_pp_sym, static_cast<int64_t>(160LL), ben::String("gen:tog_pp_sym")))));
    } else {
      if ((st.gen_mode == static_cast<int64_t>(2LL))) {
        mode_body.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Groups: ") + ben::to_str(st.gen_pr_groups) + ben::String(" · Len: ") + ben::to_str(st.gen_pr_glen)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Switch(ben::String("Capitalize"), st.gen_pr_cap, static_cast<int64_t>(120LL), ben::String("gen:tog_pr_cap")), ui__Switch(ben::String("Embed Digit"), st.gen_pr_digit, static_cast<int64_t>(130LL), ben::String("gen:tog_pr_digit")))));
      } else {
        if ((st.gen_mode == static_cast<int64_t>(3LL))) {
          mode_body.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_sheets___tab_pill(ben::String("Numeric PIN"), (!st.gen_pin_hex_is_hex), ben::String("gen:pin_mode"), th), ui_sheets___tab_pill(ben::String("Hex Token"), st.gen_pin_hex_is_hex, ben::String("gen:hex_mode"), th), ui__Spacer(static_cast<int64_t>(1LL)), ui__Label((ben::String("Len: ") + ben::to_str(st.gen_pin_hex_len)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(68LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("-"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:ph_dec")), ui__Button(ben::String("+"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("gen:ph_inc")))));
        } else {
          mode_body.push_back(ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Pattern Template (a, A, l, d, s, S, h, H, c, v, w, W, *)"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.gen_pattern, ben::String("W-W-dddd-s"), (st.focused_field == ben::String("gen_pattern")), static_cast<int64_t>(460LL), ben::String("focus:gen_pattern"), ben::String(""), static_cast<int64_t>(0LL)))));
        }
      }
    }
  }
  BEN_TRACE_LINE(200);
  ben::Array<El> body = ben::make_arr_or_tup(ben::move(presets), ben::move(tabs), ben::move(out_box), ben::move(meter));
  BEN_TRACE_LINE(201);
  { auto __ben_iter = mode_body;
  for (const auto& mb : __ben_iter) {
    body.push_back(mb);
  } }
  BEN_TRACE_LINE(204);
  ben::Array<El> btns = ben::make_arr_or_tup(ui__Button(ben::String("Close"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Copy"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, (!st.gen_apply_to_draft), true, st.gen_apply_to_draft, th.field_bg, true, th.fg, ben::String("gen:copy")));
  BEN_TRACE_LINE(208);
  if (st.gen_apply_to_draft) {
    btns.push_back(ui__Button(ben::String("Use Password"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("gen:apply")));
  }
  BEN_TRACE_LINE(210);
  return ui_sheets___sheet_wrap(ben::String("Password Generator"), static_cast<int64_t>(540LL), static_cast<int64_t>(420LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_create_vault_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_create_vault_sheet", "src/ui_sheets.ben", 212);
  BEN_TRACE_LINE(213);
  ben::Array<El> body = ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Vault Name"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.cv_name, ben::String("Personal Vault"), (st.focused_field == ben::String("cv_name")), static_cast<int64_t>(420LL), ben::String("focus:cv_name"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Save Location (.kdbx)"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.cv_path, ben::String("/home/ben/Documents/Passwords.kdbx"), (st.focused_field == ben::String("cv_path")), static_cast<int64_t>(420LL), ben::String("focus:cv_path"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Master Password"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(ui_theme__mask_dots(st.cv_pw1), ben::String("Strong master password"), (st.focused_field == ben::String("cv_pw1")), static_cast<int64_t>(420LL), ben::String("focus:cv_pw1"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Confirm Master Password"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(ui_theme__mask_dots(st.cv_pw2), ben::String("Re-enter master password"), (st.focused_field == ben::String("cv_pw2")), static_cast<int64_t>(420LL), ben::String("focus:cv_pw2"), ben::String(""), static_cast<int64_t>(0LL)))));
  BEN_TRACE_LINE(231);
  if ((!st.cv_error.empty())) {
    body.push_back(ui__WrapLabel(st.cv_error, static_cast<int64_t>(12LL), false, th.danger));
  }
  BEN_TRACE_LINE(233);
  auto btns = ben::make_arr_or_tup(ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Create Vault"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cv:create")));
  BEN_TRACE_LINE(237);
  return ui_sheets___sheet_wrap(ben::String("Create New Vault (KDBX 4)"), static_cast<int64_t>(470LL), static_cast<int64_t>(400LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_new_group_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_new_group_sheet", "src/ui_sheets.ben", 239);
  BEN_TRACE_LINE(240);
  ben::Array<El> body = [&]() { auto _v0 = ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Group Name"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.ng_name, ben::String("e.g. Work, Finance, Servers"), (st.focused_field == ben::String("ng_name")), static_cast<int64_t>(360LL), ben::String("focus:ng_name"), ben::String(""), static_cast<int64_t>(0LL)))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(246);
  if ((!st.ng_error.empty())) {
    body.push_back(ui__WrapLabel(st.ng_error, static_cast<int64_t>(12LL), false, th.danger));
  }
  BEN_TRACE_LINE(248);
  auto btns = ben::make_arr_or_tup(ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Create Group"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("ng:create")));
  BEN_TRACE_LINE(252);
  return ui_sheets___sheet_wrap(ben::String("New Group"), static_cast<int64_t>(410LL), static_cast<int64_t>(210LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_cloud_sync_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_cloud_sync_sheet", "src/ui_sheets.ben", 254);
  BEN_TRACE_LINE(255);
  auto title = ben::String("Cloud Sync (Hearth Hub · rclone)");
  BEN_TRACE_LINE(256);
  if (st.cs_pull_mode) {
    title = ben::String("Open Vault from Cloud");
  }
  BEN_TRACE_LINE(259);
  ben::Array<El> rem_rows;
  BEN_TRACE_LINE(260);
  if (st.cs_remotes.empty()) {
    rem_rows.push_back(ui__Label(ben::String("No Hearth or rclone cloud drives configured yet."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")));
  } else {
    { auto __ben_iter = st.cs_remotes;
    for (const auto& r : __ben_iter) {
      auto sel = (st.cs_sel_remote == r.name);
      auto bg = th.field_bg;
      auto fg = th.fg;
      if (sel) {
        bg = th.accent;
        fg = th.accent_text;
      }
      rem_rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), true, bg, (ben::String("cs:pick_remote:") + ben::to_str(r.name)), ben::make_arr_or_tup(ui__Icon(ben::String("folder-sync-symbolic|cloud-download-symbolic"), static_cast<int64_t>(15LL), static_cast<int64_t>(15LL), fg, ben::String("")), ui__Label(r.display_name, static_cast<int64_t>(12LL), sel, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Label(r.summary, static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")))));
    } }
  }
  BEN_TRACE_LINE(276);
  ben::Array<El> item_rows;
  BEN_TRACE_LINE(277);
  if (st.cs_items.empty()) {
    item_rows.push_back(ui__Label(ben::String("Select a remote drive to browse .kdbx files."), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_tert, ben::String("")));
  } else {
    { auto __ben_iter = st.cs_items;
    for (const auto& it : __ben_iter) {
      auto sel = ((!it.is_dir) && (st.cs_remote_path == it.path));
      auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
      auto fg = th.fg;
      if (sel) {
        bg = th.accent;
        fg = th.accent_text;
      }
      auto act = (ben::String("cs:pick_file:") + ben::to_str(it.path));
      auto ico = ben::String("object-locked-symbolic|system-lock-screen-symbolic");
      if (it.is_dir) {
        act = (ben::String("cs:cd:") + ben::to_str(it.path));
        ico = ben::String("document-open-folder-symbolic|folder-symbolic");
      }
      item_rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(6LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), sel, bg, act, ben::make_arr_or_tup(ui__Icon(ico, static_cast<int64_t>(14LL), static_cast<int64_t>(14LL), fg, ben::String("")), ui__Label(it.name, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")))));
    } }
  }
  BEN_TRACE_LINE(297);
  ben::Array<El> body = ben::make_arr_or_tup(ui__WrapLabel(ben::String("Sync your encrypted .kdbx vault through Hearth Hub or rclone remotes with entry-level KDBX merging."), static_cast<int64_t>(12LL), false, th.fg_sec), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), [&]() { auto _v0 = ui__Button(ben::String("Refresh Remotes"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("cs:refresh")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Card(static_cast<int64_t>(8LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), rem_rows), ui__Card(static_cast<int64_t>(8LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(120LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), [&]() { auto _v0 = ui__Scroll(static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(2LL), static_cast<int64_t>(1LL), item_rows); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Remote Vault Path"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.cs_remote_path, ben::String("Vaults/Passwords.kdbx"), (st.focused_field == ben::String("cs_path")), static_cast<int64_t>(490LL), ben::String("focus:cs_path"), ben::String(""), static_cast<int64_t>(0LL)))));
  BEN_TRACE_LINE(311);
  if ((!st.cs_pull_mode)) {
    body.push_back(ui__Switch(ben::String("Automatically sync after every save"), st.cs_sync_on_save, static_cast<int64_t>(300LL), ben::String("cs:tog_auto")));
  }
  BEN_TRACE_LINE(313);
  if ((!st.cs_error.empty())) {
    body.push_back(ui__WrapLabel(st.cs_error, static_cast<int64_t>(12LL), false, th.danger));
  }
  BEN_TRACE_LINE(316);
  auto act_lbl = ben::String("Link & Sync Now");
  BEN_TRACE_LINE(317);
  auto act_cmd = ben::String("cs:link_sync");
  BEN_TRACE_LINE(318);
  if (st.cs_pull_mode) {
    act_lbl = ben::String("Download & Open");
    act_cmd = ben::String("cs:pull");
  }
  BEN_TRACE_LINE(321);
  auto btns = ben::make_arr_or_tup(ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(act_lbl, static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, (!st.cs_sel_remote.empty()), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, act_cmd));
  BEN_TRACE_LINE(325);
  return ui_sheets___sheet_wrap(title, static_cast<int64_t>(550LL), static_cast<int64_t>(470LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_browser_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_browser_sheet", "src/ui_sheets.ben", 327);
  BEN_TRACE_LINE(328);
  ben::Array<El> brows_rows;
  BEN_TRACE_LINE(329);
  { auto __ben_iter = st.bs_browsers;
  for (const auto& b : __ben_iter) {
    auto nm = b.name;
    auto fg = th.fg;
    if ((!b.detected)) {
      nm = (ben::to_str(b.name) + ben::String(" (not found)"));
      fg = th.fg_tert;
    }
    brows_rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), true, th.field_bg, ben::String(""), ben::make_arr_or_tup(ui__Label(nm, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Button(ben::String("Install"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("bs:install:") + ben::to_str(b.id))), ui__Switch(ben::String("Latch"), b.installed, static_cast<int64_t>(88LL), (ben::String("bs:tog_latch:") + ben::to_str(b.id))), ui__Switch(ben::String("KPXC"), b.keepassxc_compat_installed, static_cast<int64_t>(88LL), (ben::String("bs:tog_kpxc:") + ben::to_str(b.id))))));
  } }
  BEN_TRACE_LINE(342);
  ben::Array<El> body = ben::make_arr_or_tup(ui__WrapLabel(ben::String("Enable native messaging manifests for Latch Browser and KeePassXC-Browser compatibility."), static_cast<int64_t>(12LL), false, th.fg_sec), ui__Column(static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, brows_rows));
  BEN_TRACE_LINE(346);
  if (st.unlocked) {
    body.push_back(ui__Label((ben::String("Paired Browsers (") + ben::to_str(__ben_field_or_len(st.vault.associations)) + ben::String(")")), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")));
    if (st.vault.associations.empty()) {
      body.push_back(ui__Label(ben::String("No browsers paired with this vault yet."), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_tert, ben::String("")));
    } else {
      { auto __ben_iter = st.vault.associations;
      for (const auto& a : __ben_iter) {
        body.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), true, th.field_bg, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::to_str(a.id) + ben::String(" · ") + ben::to_str(a.key)), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("Revoke"), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(8LL), static_cast<int64_t>(11LL), static_cast<int64_t>(10LL), true, false, true, true, th.card_bg, true, th.danger, (ben::String("bs:revoke:") + ben::to_str(a.id))))));
      } }
    }
  }
  BEN_TRACE_LINE(356);
  if ((!st.bs_hint.empty())) {
    body.push_back(ui__WrapLabel(st.bs_hint, static_cast<int64_t>(11LL), false, th.accent));
  }
  BEN_TRACE_LINE(359);
  auto btns = [&]() { auto _v0 = ui__Button(ben::String("Done"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:close")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(362);
  return ui_sheets___sheet_wrap(ben::String("Browser Integration"), static_cast<int64_t>(560LL), static_cast<int64_t>(440LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_autotype_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_autotype_sheet", "src/ui_sheets.ben", 364);
  BEN_TRACE_LINE(365);
  auto p_dot = th.warn;
  BEN_TRACE_LINE(366);
  auto p_title = ben::String("RemoteDesktop Permission Needed");
  BEN_TRACE_LINE(367);
  auto p_sub = ben::String("Approve once to enable Wayland Auto-Type");
  BEN_TRACE_LINE(368);
  auto p_btn = ben::String("Authorize…");
  BEN_TRACE_LINE(369);
  if (st.at_portal_ok) {
    p_dot = th.good;
    p_title = ben::String("RemoteDesktop Portal Authorized");
    p_sub = ben::String("Restore token saved in ~/.cache/latch");
    p_btn = ben::String("Re-verify");
  }
  BEN_TRACE_LINE(375);
  auto portal_card = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), true, p_dot, ben::String(""), {}), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(p_title, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(p_sub, static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")))), ui__Button(p_btn, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, ben::String("at:authorize")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(386);
  ben::Array<El> sc_rows;
  BEN_TRACE_LINE(387);
  { auto __ben_iter = core_autotype__list_global_shortcuts();
  for (const auto& sc : __ben_iter) {
    sc_rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(4LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(sc.description, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(sc.trigger, static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_sec, ben::String("")))));
  } }
  BEN_TRACE_LINE(393);
  ben::Array<El> body = ben::make_arr_or_tup(ui__WrapLabel(ben::String("Trigger Quick Auto-Type from anywhere to pick an entry and type directly into the active window via xdg-desktop-portal."), static_cast<int64_t>(12LL), false, th.fg_sec), ben::move(portal_card), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Default Auto-Type Sequence"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.at_seq_draft, ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}"), (st.focused_field == ben::String("at_seq")), static_cast<int64_t>(460LL), ben::String("focus:at_seq"), ben::String(""), static_cast<int64_t>(0LL)), ui__Label(ben::String("Tokens: {USERNAME} {PASSWORD} {TOTP} {TAB} {ENTER} {CLEARFIELD} {DELAY 150}"), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_tert, ben::String("")))), ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, sc_rows));
  BEN_TRACE_LINE(403);
  if ((!st.at_error.empty())) {
    body.push_back(ui__WrapLabel(st.at_error, static_cast<int64_t>(12LL), false, th.danger));
  }
  BEN_TRACE_LINE(405);
  auto btns = ben::make_arr_or_tup(ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Save"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("at:save")));
  BEN_TRACE_LINE(409);
  return ui_sheets___sheet_wrap(ben::String("Global Hotkeys & Auto-Type"), static_cast<int64_t>(520LL), static_cast<int64_t>(450LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_quick_autotype(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_quick_autotype", "src/ui_sheets.ben", 411);
  BEN_TRACE_LINE(412);
  auto q = st.qat_query.trim().to_lower();
  BEN_TRACE_LINE(413);
  ben::Array<El> matches;
  BEN_TRACE_LINE(414);
  int64_t idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(415);
  { auto __ben_iter = st.vault.entries;
  for (const auto& e : __ben_iter) {
    if (e.in_recycle_bin) {
      continue;
    }
    if ((!q.empty())) {
      auto hay = (ben::to_str(e.title) + ben::String(" ") + ben::to_str(e.username) + ben::String(" ") + ben::to_str(e.url)).to_lower();
      if ((!ben::contains_any(hay, q))) {
        continue;
      }
    }
    if ((__ben_field_or_len(matches) >= static_cast<int64_t>(5LL))) {
      break;
    }
    auto sel = (idx == st.qat_sel_idx);
    auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
    auto fg = th.fg;
    auto sub_fg = th.fg_sec;
    if (sel) {
      bg = th.accent;
      fg = th.accent_text;
      sub_fg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(200LL));
    }
    matches.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), sel, bg, (ben::String("qat:type:") + ben::to_str(e.uuid)), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(e.title, static_cast<int64_t>(13LL), sel, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Label(e.username, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), sub_fg, ben::String("")))), ui__Label(ben::String("↵ Auto-Type"), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), sub_fg, ben::String("")))));
    idx += static_cast<int64_t>(1LL);
  } }
  BEN_TRACE_LINE(441);
  auto body = ben::make_arr_or_tup(ui__TextField(st.qat_query, ben::String("Type to pick an entry… (Enter: Auto-Type, Esc: Close)"), (st.focused_field == ben::String("qat_query")), static_cast<int64_t>(470LL), ben::String("focus:qat_query"), ben::String(""), static_cast<int64_t>(0LL)), ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, matches), ui__Label(ben::String("Click or press Enter to Auto-Type into focused window"), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_tert, ben::String("")));
  BEN_TRACE_LINE(446);
  return ui_sheets___sheet_wrap(ben::String("Quick Auto-Type"), static_cast<int64_t>(520LL), static_cast<int64_t>(430LL), win_w, win_h, th, body, [&]() { auto _v0 = ui__Button(ben::String("Close"), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(14LL), static_cast<int64_t>(14LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets___build_settings_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_settings_sheet", "src/ui_sheets.ben", 450);
  BEN_TRACE_LINE(451);
  auto al_lbl = ben::String("Never");
  BEN_TRACE_LINE(452);
  if ((st.ss_auto_lock_mins > static_cast<int64_t>(0LL))) {
    al_lbl = (ben::to_str(st.ss_auto_lock_mins) + ben::String(" min"));
  }
  BEN_TRACE_LINE(454);
  auto cl_lbl = ben::String("Never");
  BEN_TRACE_LINE(455);
  if ((st.ss_clip_clear_secs > static_cast<int64_t>(0LL))) {
    cl_lbl = (ben::to_str(st.ss_clip_clear_secs) + ben::String(" s"));
  }
  BEN_TRACE_LINE(458);
  auto body = ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Appearance"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_sheets___tab_pill(ben::String("Follow Hearth"), (st.ss_appearance == ben::String("auto")), ben::String("ss:app:auto"), th), ui_sheets___tab_pill(ben::String("Dark"), (st.ss_appearance == ben::String("dark")), ben::String("ss:app:dark"), th), ui_sheets___tab_pill(ben::String("Light"), (st.ss_appearance == ben::String("light")), ben::String("ss:app:light"), th))))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Auto-lock after inactivity: ") + ben::to_str(al_lbl)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("-"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("ss:al_dec")), ui__Button(ben::String("+"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("ss:al_inc")))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Clear secret clipboard after: ") + ben::to_str(cl_lbl)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("-"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("ss:cl_dec")), ui__Button(ben::String("+"), static_cast<int64_t>(28LL), static_cast<int64_t>(26LL), static_cast<int64_t>(4LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("ss:cl_inc")))), ui__Switch(ben::String("Enable quick unlock (Polkit / fingerprint)"), st.ss_quick_unlock, static_cast<int64_t>(360LL), ben::String("ss:tog_qu")), ui__Switch(ben::String("Save vault password in login keychain"), st.ss_save_keyring, static_cast<int64_t>(360LL), ben::String("ss:tog_kr")), ui__Switch(ben::String("Lock vault when screen locks"), st.ss_lock_screen, static_cast<int64_t>(360LL), ben::String("ss:tog_ls")), ui__Switch(ben::String("Lock vault when system suspends"), st.ss_lock_sleep, static_cast<int64_t>(360LL), ben::String("ss:tog_sl")), ui__Switch(ben::String("Lock vault when window closes"), st.ss_lock_close, static_cast<int64_t>(360LL), ben::String("ss:tog_lc")), ui__Switch(ben::String("Close window to system tray"), st.ss_close_tray, static_cast<int64_t>(360LL), ben::String("ss:tog_ct")), ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), th.field_bg, th.separator, ben::String(""), [&]() { auto _v0 = ui__WrapLabel(ben::String("Security: KDBX 4.x (Argon2id 64 MiB + ChaCha20), PR_SET_DUMPABLE=0, atomic 0600 saves."), static_cast<int64_t>(11LL), false, th.fg_sec); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  BEN_TRACE_LINE(487);
  auto btns = ben::make_arr_or_tup(ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(ben::String("Save"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("ss:save")));
  BEN_TRACE_LINE(491);
  return ui_sheets___sheet_wrap(ben::String("Latch Settings"), static_cast<int64_t>(470LL), static_cast<int64_t>(480LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_history_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_history_sheet", "src/ui_sheets.ben", 493);
  BEN_TRACE_LINE(494);
  auto sel_opt = ui_state__selected_entry(st);
  BEN_TRACE_LINE(495);
  ben::Array<El> rows;
  BEN_TRACE_LINE(496);
  if (sel_opt.is_some()) {
    auto e = sel_opt.unwrap();
    auto i = (__ben_field_or_len(e.history) - static_cast<int64_t>(1LL));
    while ((i >= static_cast<int64_t>(0LL))) {
      auto h = e.history[i];
      rows.push_back(ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(h.title, static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("Restore This Version"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("hist:restore:") + ben::to_str(i))))), ui__Label((ben::String("User: ") + ben::to_str(h.username) + ben::String("  ·  PW: ") + ben::to_str(ui_theme__mask_dots(h.password))), static_cast<int64_t>(11LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")))));
      i -= static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(509);
  if (rows.empty()) {
    rows.push_back(ui__Label(ben::String("No saved previous versions for this entry."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")));
  }
  BEN_TRACE_LINE(511);
  auto body = [&]() { auto _v0 = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(280LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), [&]() { auto _v0 = ui__Scroll(static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(6LL), static_cast<int64_t>(1LL), rows); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(516);
  return ui_sheets___sheet_wrap(ben::String("Version History"), static_cast<int64_t>(470LL), static_cast<int64_t>(400LL), win_w, win_h, th, body, [&]() { auto _v0 = ui__Button(ben::String("Close"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets___build_login_check_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_login_check_sheet", "src/ui_sheets.ben", 520);
  BEN_TRACE_LINE(521);
  ben::Array<El> rows;
  BEN_TRACE_LINE(522);
  { auto __ben_iter = st.lc_items;
  for (const auto& it : __ben_iter) {
    auto col = th.good;
    if ((((ben::RsValue::field_or_status(it) == ben::String("weak")) || (ben::RsValue::field_or_status(it) == ben::String("missing"))) || (ben::RsValue::field_or_status(it) == ben::String("reused")))) {
      col = th.danger;
    } else {
      if ((ben::RsValue::field_or_status(it) == ben::String("no-2fa"))) {
        col = th.warn;
      }
    }
    rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), true, th.field_bg, (ben::String("lc:jump:") + ben::to_str(it.uuid)), ben::make_arr_or_tup(ui__Label(it.title, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(140LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(ben::RsValue::field_or_status(it), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(64LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), col, ben::String("")), ui__Label(it.detail, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")))));
  } }
  BEN_TRACE_LINE(533);
  if (rows.empty()) {
    rows.push_back(ui__Label(ben::String("No entries to check."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")));
  }
  BEN_TRACE_LINE(535);
  auto body = ben::make_arr_or_tup(ui__WrapLabel(ben::String("Audit password strength, reuse, and 2FA coverage across your vault."), static_cast<int64_t>(12LL), false, th.fg_sec), ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(260LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), [&]() { auto _v0 = ui__Scroll(static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(4LL), static_cast<int64_t>(1LL), rows); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  BEN_TRACE_LINE(541);
  return ui_sheets___sheet_wrap(ben::String("Login Security Check"), static_cast<int64_t>(540LL), static_cast<int64_t>(410LL), win_w, win_h, th, body, [&]() { auto _v0 = ui__Button(ben::String("Done"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:close")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets___build_confirm_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_confirm_sheet", "src/ui_sheets.ben", 545);
  BEN_TRACE_LINE(546);
  auto body = [&]() { auto _v0 = ui__WrapLabel(st.confirm_msg, static_cast<int64_t>(13LL), false, th.fg_sec); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(549);
  auto btns = ben::make_arr_or_tup(ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")), ui__Button(st.confirm_ok_label, static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.danger, true, ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("confirm:ok")));
  BEN_TRACE_LINE(553);
  return ui_sheets___sheet_wrap(st.confirm_title, static_cast<int64_t>(420LL), static_cast<int64_t>(200LL), win_w, win_h, th, body, btns);
}

El ui_sheets___build_file_picker_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets___build_file_picker_sheet", "src/ui_sheets.ben", 555);
  BEN_TRACE_LINE(556);
  auto title = ben::String("Open KeePass Vault (.kdbx)");
  BEN_TRACE_LINE(557);
  if ((st.fp_target == ben::String("uv_kf"))) {
    title = ben::String("Select Key File");
  }
  BEN_TRACE_LINE(559);
  ben::Array<El> rows;
  BEN_TRACE_LINE(560);
  { auto __ben_iter = st.fp_entries;
  for (const auto& item : __ben_iter) {
    if (ben::str_starts_with(item, ben::String("D:"))) {
      auto nm = ben::ben_slice(item, static_cast<int64_t>(2LL), static_cast<int64_t>(item.size()));
      rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(6LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), true, th.field_bg, (ben::String("fp:cd:") + ben::to_str(nm)), ben::make_arr_or_tup(ui__Icon(ben::String("document-open-folder-symbolic|folder-symbolic"), static_cast<int64_t>(15LL), static_cast<int64_t>(15LL), th.accent, ben::String("")), ui__Label(nm, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))));
    } else {
      if (ben::str_starts_with(item, ben::String("F:"))) {
        auto nm = ben::ben_slice(item, static_cast<int64_t>(2LL), static_cast<int64_t>(item.size()));
        rows.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(6LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), true, th.field_bg, (ben::String("fp:pick:") + ben::to_str(nm)), ben::make_arr_or_tup(ui__Icon(ben::String("object-locked-symbolic|lock-symbolic"), static_cast<int64_t>(15LL), static_cast<int64_t>(15LL), th.fg_sec, ben::String("")), ui__Label(nm, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))));
      }
    }
  } }
  BEN_TRACE_LINE(573);
  if (rows.empty()) {
    rows.push_back(ui__Label(ben::String("No matching files or folders in this directory."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")));
  }
  BEN_TRACE_LINE(575);
  ben::Array<El> body = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Up"), static_cast<int64_t>(48LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("fp:up")), ui__Label(st.fp_dir, static_cast<int64_t>(11LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")))), ui__Card(static_cast<int64_t>(8LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), [&]() { auto _v0 = ui__Scroll(static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(3LL), static_cast<int64_t>(1LL), rows); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  BEN_TRACE_LINE(584);
  if ((!st.fp_error.empty())) {
    body.push_back(ui__WrapLabel(st.fp_error, static_cast<int64_t>(11LL), false, th.danger));
  }
  BEN_TRACE_LINE(586);
  return ui_sheets___sheet_wrap(title, static_cast<int64_t>(500LL), static_cast<int64_t>(390LL), win_w, win_h, th, body, [&]() { auto _v0 = ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:close")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_sheets__build_active_sheet(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets__build_active_sheet", "src/ui_sheets.ben", 590);
  BEN_TRACE_LINE(591);
  if ((st.active_sheet == ben::String("generator"))) {
    return ui_sheets___build_generator_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(593);
  if ((st.active_sheet == ben::String("create_vault"))) {
    return ui_sheets___build_create_vault_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(595);
  if ((st.active_sheet == ben::String("new_group"))) {
    return ui_sheets___build_new_group_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(597);
  if ((st.active_sheet == ben::String("cloud_sync"))) {
    return ui_sheets___build_cloud_sync_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(599);
  if ((st.active_sheet == ben::String("browser"))) {
    return ui_sheets___build_browser_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(601);
  if ((st.active_sheet == ben::String("autotype"))) {
    return ui_sheets___build_autotype_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(603);
  if ((st.active_sheet == ben::String("quick_autotype"))) {
    return ui_sheets___build_quick_autotype(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(605);
  if ((st.active_sheet == ben::String("settings"))) {
    return ui_sheets___build_settings_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(607);
  if ((st.active_sheet == ben::String("history"))) {
    return ui_sheets___build_history_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(609);
  if ((st.active_sheet == ben::String("login_check"))) {
    return ui_sheets___build_login_check_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(611);
  if ((st.active_sheet == ben::String("confirm"))) {
    return ui_sheets___build_confirm_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(613);
  if ((st.active_sheet == ben::String("file_picker"))) {
    return ui_sheets___build_file_picker_sheet(st, th, win_w, win_h);
  }
  BEN_TRACE_LINE(615);
  return ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), {});
}

El ui_sheets__build_toast(const AppState& st, const LatchTheme& th, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_sheets__build_toast", "src/ui_sheets.ben", 617);
  BEN_TRACE_LINE(618);
  ben::Array<El> ch = [&]() { auto _v0 = ui__Label(st.toast_msg, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(621);
  if ((!st.toast_undo_uuid.empty())) {
    ch.push_back(ui__Button(ben::String("Undo"), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("toast:undo:") + ben::to_str(st.toast_undo_uuid))));
  }
  BEN_TRACE_LINE(623);
  ch.push_back(ui__Button(ben::String("×"), static_cast<int64_t>(22LL), static_cast<int64_t>(22LL), static_cast<int64_t>(2LL), static_cast<int64_t>(11LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg_sec, ben::String("toast:dismiss")));
  BEN_TRACE_LINE(624);
  int64_t tw = static_cast<int64_t>(380LL);
  BEN_TRACE_LINE(625);
  if (((win_w - static_cast<int64_t>(40LL)) < tw)) {
    tw = (win_w - static_cast<int64_t>(40LL));
  }
  BEN_TRACE_LINE(627);
  auto px = ((win_w - tw) / static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(628);
  auto py = (win_h - static_cast<int64_t>(60LL));
  BEN_TRACE_LINE(629);
  return ui__Popup(px, py, tw, ben::String("toast:dismiss"), [&]() { auto _v0 = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(8LL), tw, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), th.glass_menu_bg, th.glass_rim, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ch); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

