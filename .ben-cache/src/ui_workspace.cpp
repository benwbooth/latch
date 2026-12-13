#include "ben_common.hpp"

El ui_workspace___nav_row(const ben::String& icon, const ben::String& label, int64_t count, bool active, const ben::String& action, const LatchTheme& th) {
  BEN_TRACE_FN("ui_workspace___nav_row", "src/ui_workspace.ben", 9);
  BEN_TRACE_LINE(10);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(11);
  auto has_bg = false;
  BEN_TRACE_LINE(12);
  auto fg = th.fg;
  BEN_TRACE_LINE(13);
  auto ico_fg = th.fg_sec;
  BEN_TRACE_LINE(14);
  auto cnt_fg = th.fg_tert;
  BEN_TRACE_LINE(15);
  if (active) {
    bg = th.accent;
    has_bg = true;
    fg = th.accent_text;
    ico_fg = th.accent_text;
    cnt_fg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(205LL));
  }
  BEN_TRACE_LINE(21);
  ben::Array<El> row_ch = ben::make_arr_or_tup(ui__Icon(icon, static_cast<int64_t>(16LL), static_cast<int64_t>(16LL), ico_fg, ben::String("")), ui__Label(label, static_cast<int64_t>(13LL), active, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")));
  BEN_TRACE_LINE(25);
  if ((count > static_cast<int64_t>(0LL))) {
    row_ch.push_back(ui__Label(ben::to_str(count), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), cnt_fg, ben::String("")));
  }
  BEN_TRACE_LINE(27);
  return ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), has_bg, bg, action, row_ch);
}

El ui_workspace__build_sidebar(const AppState& st, const LatchTheme& th) {
  BEN_TRACE_FN("ui_workspace__build_sidebar", "src/ui_workspace.ben", 29);
  BEN_TRACE_LINE(30);
  int64_t all_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(31);
  int64_t fav_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(32);
  int64_t totp_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(33);
  int64_t weak_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(34);
  { auto __ben_iter = st.vault.entries;
  for (const auto& e : __ben_iter) {
    if (e.in_recycle_bin) {
      continue;
    }
    all_cnt += static_cast<int64_t>(1LL);
    if (e.favorite) {
      fav_cnt += static_cast<int64_t>(1LL);
    }
    if ((!e.totp_uri.trim().empty())) {
      totp_cnt += static_cast<int64_t>(1LL);
    }
    auto info = core_generator__evaluate_strength(e.password);
    if ((info.score <= static_cast<int64_t>(1LL))) {
      weak_cnt += static_cast<int64_t>(1LL);
    }
  } }
  BEN_TRACE_LINE(46);
  ben::Array<El> grp_rows;
  BEN_TRACE_LINE(47);
  { auto __ben_iter = st.vault.groups;
  for (const auto& g : __ben_iter) {
    auto cnt = core_vault__vault_group_entry_count(st.vault, g.uuid);
    auto ico = ben::String("document-open-folder-symbolic|folder-symbolic");
    if (g.is_recycle_bin) {
      ico = ben::String("edit-delete-symbolic|albumfolder-user-trash-symbolic");
    }
    auto is_act = ((st.filter_kind == ben::String("group")) && (st.filter_group_uuid == g.uuid));
    grp_rows.push_back(ui_workspace___nav_row(ico, g.name, cnt, is_act, (ben::String("filter:group:") + ben::to_str(g.uuid)), th));
  } }
  BEN_TRACE_LINE(56);
  auto link_opt = core_config__settings_get_cloud_link(st.settings, st.vault.path);
  BEN_TRACE_LINE(57);
  auto dot_col = th.fg_tert;
  BEN_TRACE_LINE(58);
  auto cs_title = ben::String("Cloud Sync Off");
  BEN_TRACE_LINE(59);
  auto cs_sub = ben::String("Connect a Hearth / rclone drive");
  BEN_TRACE_LINE(60);
  auto cs_btn = ben::String("Set Up Cloud Sync…");
  BEN_TRACE_LINE(61);
  if (link_opt.is_some()) {
    auto lk = link_opt.unwrap();
    dot_col = th.good;
    cs_title = (ben::to_str(lk.display_name) + ben::String(" Sync"));
    cs_sub = lk.remote_path;
    cs_btn = ben::String("Cloud Settings…");
  }
  BEN_TRACE_LINE(68);
  auto sync_card = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), true, dot_col, ben::String(""), {}), ui__Label(cs_title, static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))), ui__Label(cs_sub, static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Button(cs_btn, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.separator, true, th.fg, ben::String("sheet:cloud_sync"))));
  BEN_TRACE_LINE(77);
  return ui__Column(static_cast<int64_t>(8LL), static_cast<int64_t>(10LL), static_cast<int64_t>(220LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.sidebar_bg, ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("VAULT"), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_tert, ben::String("")), ui_workspace___nav_row(ben::String("view-list-icons-symbolic|view-list-icons"), ben::String("All Items"), all_cnt, (st.filter_kind == ben::String("all")), ben::String("filter:all"), th), ui_workspace___nav_row(ben::String("favorite-symbolic|draw-star-symbolic"), ben::String("Favorites"), fav_cnt, (st.filter_kind == ben::String("favorites")), ben::String("filter:favorites"), th), ui_workspace___nav_row(ben::String("clock-symbolic|clock"), ben::String("2FA Codes"), totp_cnt, (st.filter_kind == ben::String("totp")), ben::String("filter:totp"), th), ui_workspace___nav_row(ben::String("messagebox_warning-symbolic|error-symbolic"), ben::String("Weak Passwords"), weak_cnt, (st.filter_kind == ben::String("weak")), ben::String("filter:weak"), th))), ui__Row(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("GROUPS"), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_tert, ben::String("")), ui__Button(ben::String("+"), static_cast<int64_t>(24LL), static_cast<int64_t>(22LL), static_cast<int64_t>(4LL), static_cast<int64_t>(11LL), static_cast<int64_t>(13LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("sheet:new_group")))), ui__Scroll(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), static_cast<int64_t>(1LL), grp_rows), ben::move(sync_card)));
}

El ui_workspace__build_entry_list(const AppState& st, const LatchTheme& th) {
  BEN_TRACE_FN("ui_workspace__build_entry_list", "src/ui_workspace.ben", 93);
  BEN_TRACE_LINE(94);
  auto shown = ui_state__filtered_entries(st);
  BEN_TRACE_LINE(96);
  int64_t search_w = static_cast<int64_t>(224LL);
  BEN_TRACE_LINE(97);
  if ((!st.search_query.empty())) {
    search_w = static_cast<int64_t>(194LL);
  }
  BEN_TRACE_LINE(99);
  ben::Array<El> top_bar_ch = [&]() { auto _v0 = ui__TextField(st.search_query, ben::String("Search vault… (Ctrl+F)"), (st.focused_field == ben::String("search")), search_w, ben::String("focus:search"), ben::String(""), static_cast<int64_t>(0LL)); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(102);
  if ((!st.search_query.empty())) {
    top_bar_ch.push_back(ui__Button(ben::String("×"), static_cast<int64_t>(24LL), static_cast<int64_t>(28LL), static_cast<int64_t>(4LL), static_cast<int64_t>(14LL), static_cast<int64_t>(13LL), true, false, true, true, th.field_bg, true, th.fg_sec, ben::String("search:clear")));
  }
  BEN_TRACE_LINE(104);
  top_bar_ch.push_back(ui__Button(ben::String("+"), static_cast<int64_t>(32LL), static_cast<int64_t>(32LL), static_cast<int64_t>(6LL), static_cast<int64_t>(16LL), static_cast<int64_t>(16LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("entry:new")));
  BEN_TRACE_LINE(106);
  auto list_hdr = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(8LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), top_bar_ch), ui__Divider()));
  BEN_TRACE_LINE(111);
  ben::Array<El> list_children;
  BEN_TRACE_LINE(112);
  if (shown.empty()) {
    auto empty_title = ben::String("No items here");
    auto empty_det = ben::String("Click + to add a login, password, or 2FA secret.");
    if ((!st.search_query.trim().empty())) {
      empty_title = ben::String("No matching items");
      empty_det = ben::String("Try a different search term.");
    }
    list_children.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
    list_children.push_back(ui__Column(static_cast<int64_t>(6LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(empty_title, static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_sec, ben::String("")), ui__WrapLabel(empty_det, static_cast<int64_t>(12LL), false, th.fg_tert))));
    list_children.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  } else {
    { auto __ben_iter = shown;
    for (const auto& e : __ben_iter) {
      auto is_sel = (st.selected_uuid == e.uuid);
      auto row_bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
      auto has_bg = false;
      auto title_fg = th.fg;
      auto sub_fg = th.fg_sec;
      auto av_bg = ui_theme__avatar_color(e.title);
      if (is_sel) {
        row_bg = th.accent;
        has_bg = true;
        title_fg = th.accent_text;
        sub_fg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(200LL));
        av_bg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(58LL));
      }
      auto init_ch = ben::String("?");
      if ((!e.title.trim().empty())) {
        init_ch = ben::str_from_byte(ben::str_byte_at(e.title.trim(), static_cast<int64_t>(0LL))).to_upper();
      }
      auto avatar = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(9LL), true, av_bg, ben::String(""), [&]() { auto _v0 = ui__Label(init_ch, static_cast<int64_t>(14LL), true, false, static_cast<int64_t>(32LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
      ben::Array<El> title_row_ch = [&]() { auto _v0 = ui__Label(e.title, static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), title_fg, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
      if (e.favorite) {
        auto star_fg = ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL));
        if (is_sel) {
          star_fg = ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(214LL), static_cast<int64_t>(10LL));
        }
        title_row_ch.push_back(ui__Label(ben::String("★"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(14LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), star_fg, ben::String("")));
      }
      if ((!e.totp_uri.trim().empty())) {
        auto badge_bg = ui__rgba(th.accent.r, th.accent.g, th.accent.b, static_cast<int64_t>(42LL));
        auto badge_fg = th.accent;
        if (is_sel) {
          badge_bg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(58LL));
          badge_fg = ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
        }
        title_row_ch.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), true, badge_bg, ben::String(""), [&]() { auto _v0 = ui__Label(ben::String("2FA"), static_cast<int64_t>(9LL), true, false, static_cast<int64_t>(22LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), badge_fg, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
      }
      auto sub_txt = e.username;
      if (sub_txt.empty()) {
        sub_txt = e.url;
      }
      if (sub_txt.empty()) {
        sub_txt = e.group_name;
      }
      auto info_col = ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), title_row_ch), ui__Label(sub_txt, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), sub_fg, ben::String(""))));
      ben::Array<El> row_ch = ben::make_arr_or_tup(avatar, info_col);
      if (is_sel) {
        row_ch.push_back(ui__Button(ben::String("Copy"), static_cast<int64_t>(46LL), static_cast<int64_t>(24LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), static_cast<int64_t>(10LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(50LL)), true, ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), (ben::String("copy:pass:") + ben::to_str(e.uuid))));
      }
      list_children.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(8LL), static_cast<int64_t>(54LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(9LL), has_bg, row_bg, (ben::String("sel:") + ben::to_str(e.uuid)), row_ch));
    } }
  }
  BEN_TRACE_LINE(181);
  return ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(278LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.content_bg, ben::make_arr_or_tup(ben::move(list_hdr), ui__Scroll(st.scroll_list_y, static_cast<int64_t>(6LL), static_cast<int64_t>(3LL), static_cast<int64_t>(1LL), list_children)));
}

El ui_workspace___field_card(const ben::String& title, const LatchTheme& th, const ben::Array<El>& children) {
  BEN_TRACE_FN("ui_workspace___field_card", "src/ui_workspace.ben", 186);
  BEN_TRACE_LINE(187);
  ben::Array<El> ch = [&]() { auto _v0 = ui__Label(title, static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(190);
  { auto __ben_iter = children;
  for (const auto& c : __ben_iter) {
    ch.push_back(c);
  } }
  BEN_TRACE_LINE(192);
  return ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), th.field_bg, th.separator, ben::String(""), ch);
}

Color ui_workspace___strength_color(int64_t score, const LatchTheme& th) {
  BEN_TRACE_FN("ui_workspace___strength_color", "src/ui_workspace.ben", 194);
  BEN_TRACE_LINE(195);
  if ((score >= static_cast<int64_t>(3LL))) {
    return th.good;
  }
  BEN_TRACE_LINE(197);
  if ((score == static_cast<int64_t>(2LL))) {
    return ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(214LL), static_cast<int64_t>(10LL));
  }
  BEN_TRACE_LINE(199);
  if ((score == static_cast<int64_t>(1LL))) {
    return th.warn;
  }
  BEN_TRACE_LINE(201);
  return th.danger;
}

ben::String ui_workspace___format_totp(const ben::String& code) {
  BEN_TRACE_FN("ui_workspace___format_totp", "src/ui_workspace.ben", 203);
  BEN_TRACE_LINE(204);
  if ((__ben_field_or_len(code) == static_cast<int64_t>(6LL))) {
    return (ben::to_str(ben::ben_slice(code, static_cast<int64_t>(0LL), static_cast<int64_t>(3LL))) + ben::String(" ") + ben::to_str(ben::ben_slice(code, static_cast<int64_t>(3LL), static_cast<int64_t>(6LL))));
  }
  BEN_TRACE_LINE(206);
  return code;
}

El ui_workspace___build_edit_pane(const AppState& st, const LatchTheme& th) {
  BEN_TRACE_FN("ui_workspace___build_edit_pane", "src/ui_workspace.ben", 208);
  BEN_TRACE_LINE(209);
  auto hdr_title = ben::String("New Entry");
  BEN_TRACE_LINE(210);
  if ((!st.draft_uuid.empty())) {
    hdr_title = ben::String("Edit Entry");
  }
  BEN_TRACE_LINE(213);
  auto draft_pw_shown = ui_theme__mask_dots(st.draft_password);
  BEN_TRACE_LINE(214);
  if (st.show_draft_password) {
    draft_pw_shown = st.draft_password;
  }
  BEN_TRACE_LINE(216);
  auto eye_lbl = ben::String("Show");
  BEN_TRACE_LINE(217);
  if (st.show_draft_password) {
    eye_lbl = ben::String("Hide");
  }
  BEN_TRACE_LINE(220);
  ben::Array<El> grp_pills;
  BEN_TRACE_LINE(221);
  { auto __ben_iter = st.vault.groups;
  for (const auto& g : __ben_iter) {
    if (g.is_recycle_bin) {
      continue;
    }
    auto is_g = (st.draft_group_uuid == g.uuid);
    auto bg = th.field_bg;
    auto fg = th.fg;
    if (is_g) {
      bg = th.accent;
      fg = th.accent_text;
    }
    grp_pills.push_back(ui__Button(g.name, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, is_g, true, (!is_g), bg, true, fg, (ben::String("draft:group:") + ben::to_str(g.uuid))));
  } }
  BEN_TRACE_LINE(232);
  auto form = ui__Scroll(st.scroll_detail_y, static_cast<int64_t>(20LL), static_cast<int64_t>(12LL), static_cast<int64_t>(1LL), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(hdr_title, static_cast<int64_t>(19LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("Cancel"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("draft:cancel")), ui__Button(ben::String("Save"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(16LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("draft:save")))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Title"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_title, ben::String("e.g. GitHub"), (st.focused_field == ben::String("draft_title")), static_cast<int64_t>(420LL), ben::String("focus:draft_title"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Group"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Flow(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), grp_pills))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Username / Email"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_username, ben::String("you@example.com"), (st.focused_field == ben::String("draft_user")), static_cast<int64_t>(420LL), ben::String("focus:draft_user"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Password"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__TextField(draft_pw_shown, ben::String("Master or generated password"), (st.focused_field == ben::String("draft_pw")), static_cast<int64_t>(280LL), ben::String("focus:draft_pw"), ben::String(""), static_cast<int64_t>(0LL)), ui__Button(eye_lbl, static_cast<int64_t>(56LL), static_cast<int64_t>(34LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(10LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.fg, ben::String("draft:toggle_pw")), ui__Button(ben::String("Generate…"), static_cast<int64_t>(84LL), static_cast<int64_t>(34LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(10LL), static_cast<int64_t>(11LL), true, false, true, true, th.field_bg, true, th.accent, ben::String("sheet:gen_apply")))))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Website URL"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_url, ben::String("https://example.com"), (st.focused_field == ben::String("draft_url")), static_cast<int64_t>(420LL), ben::String("focus:draft_url"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("2FA / TOTP Secret or otpauth:// URI"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_totp_uri, ben::String("otpauth://totp/..."), (st.focused_field == ben::String("draft_totp")), static_cast<int64_t>(420LL), ben::String("focus:draft_totp"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Tags (comma-separated)"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_tags, ben::String("dev, work"), (st.focused_field == ben::String("draft_tags")), static_cast<int64_t>(420LL), ben::String("focus:draft_tags"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Notes"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_notes, ben::String("Recovery codes, notes..."), (st.focused_field == ben::String("draft_notes")), static_cast<int64_t>(420LL), ben::String("focus:draft_notes"), ben::String(""), static_cast<int64_t>(0LL)))), ui__Row(static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Switch(ben::String("Favorite"), st.draft_favorite, static_cast<int64_t>(120LL), ben::String("draft:toggle_fav")), ui__Switch(ben::String("Auto-Type enabled"), st.draft_at_enabled, static_cast<int64_t>(170LL), ben::String("draft:toggle_at")), ui__Switch(ben::String("Auto-submit"), st.draft_auto_submit, static_cast<int64_t>(140LL), ben::String("draft:toggle_submit")))), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Auto-Type Sequence (blank = default)"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__TextField(st.draft_at_seq, ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}"), (st.focused_field == ben::String("draft_at_seq")), static_cast<int64_t>(420LL), ben::String("focus:draft_at_seq"), ben::String(""), static_cast<int64_t>(0LL))))));
  BEN_TRACE_LINE(284);
  return ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.window_bg, [&]() { auto _v0 = ben::move(form); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_workspace__build_entry_detail(const AppState& st, const LatchTheme& th) {
  BEN_TRACE_FN("ui_workspace__build_entry_detail", "src/ui_workspace.ben", 286);
  BEN_TRACE_LINE(287);
  if (st.editing_entry) {
    return ui_workspace___build_edit_pane(st, th);
  }
  BEN_TRACE_LINE(290);
  auto sel_opt = ui_state__selected_entry(st);
  BEN_TRACE_LINE(291);
  if (sel_opt.is_none()) {
    return ui__Column(static_cast<int64_t>(8LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.window_bg, ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Label(ben::String("Select an Item"), static_cast<int64_t>(18LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_sec, ben::String("")), ui__Label(ben::String("Pick an entry from the list or press + to create a new login."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_tert, ben::String("")), ui__Spacer(static_cast<int64_t>(1LL))));
  }
  BEN_TRACE_LINE(299);
  auto e = sel_opt.unwrap();
  BEN_TRACE_LINE(300);
  ben::Array<El> cards;
  BEN_TRACE_LINE(303);
  ben::Array<El> title_ch = [&]() { auto _v0 = ui__Label(e.title, static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(306);
  if (e.favorite) {
    title_ch.push_back(ui__Label(ben::String("★"), static_cast<int64_t>(16LL), false, false, static_cast<int64_t>(22LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL)), ben::String("")));
  }
  BEN_TRACE_LINE(308);
  auto meta_txt = e.group_name;
  BEN_TRACE_LINE(309);
  auto mod_str = core_vault__format_utc_time(e.modified_secs);
  BEN_TRACE_LINE(310);
  if ((!mod_str.empty())) {
    meta_txt = (ben::to_str(meta_txt) + ben::String(" · Updated ") + ben::to_str(mod_str));
  } else {
    if ((!e.history.empty())) {
      meta_txt = (ben::to_str(meta_txt) + ben::String(" · ") + ben::to_str(__ben_field_or_len(e.history)) + ben::String(" saved version(s)"));
    }
  }
  BEN_TRACE_LINE(314);
  cards.push_back(ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), title_ch), ui__Label(meta_txt, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")))));
  BEN_TRACE_LINE(320);
  auto del_lbl = ben::String("Move to Trash");
  BEN_TRACE_LINE(321);
  if (e.in_recycle_bin) {
    del_lbl = ben::String("Delete Forever");
  }
  BEN_TRACE_LINE(323);
  ben::Array<El> act_btns = ben::make_arr_or_tup(ui__Button(ben::String("Auto-Type"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, (ben::String("entry:autotype:") + ben::to_str(e.uuid))), ui__Button(ben::String("Edit"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.fg, (ben::String("entry:edit:") + ben::to_str(e.uuid))));
  BEN_TRACE_LINE(327);
  if (e.in_recycle_bin) {
    act_btns.push_back(ui__Button(ben::String("Restore"), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.good, (ben::String("entry:restore:") + ben::to_str(e.uuid))));
  }
  BEN_TRACE_LINE(329);
  act_btns.push_back(ui__Button(del_lbl, static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, th.field_bg, true, th.danger, (ben::String("entry:delete:") + ben::to_str(e.uuid))));
  BEN_TRACE_LINE(330);
  cards.push_back(ui__Flow(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), act_btns));
  BEN_TRACE_LINE(333);
  if ((!e.username.empty())) {
    cards.push_back(ui_workspace___field_card(ben::String("USERNAME"), th, [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(e.username, static_cast<int64_t>(15LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(ben::String("Copy"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("copy:user:") + ben::to_str(e.uuid))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(342);
  auto pw_disp = ui_theme__mask_dots(e.password);
  BEN_TRACE_LINE(343);
  auto rev_lbl = ben::String("Reveal");
  BEN_TRACE_LINE(344);
  if (st.show_password) {
    pw_disp = e.password;
    rev_lbl = ben::String("Hide");
  }
  BEN_TRACE_LINE(347);
  auto sinfo = core_generator__evaluate_strength(e.password);
  BEN_TRACE_LINE(348);
  auto scol = ui_workspace___strength_color(sinfo.score, th);
  BEN_TRACE_LINE(349);
  auto pct = (((sinfo.score + static_cast<int64_t>(1LL)) * static_cast<int64_t>(100LL)) / static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(350);
  cards.push_back(ui_workspace___field_card(ben::String("PASSWORD"), th, ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(pw_disp, static_cast<int64_t>(15LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Button(rev_lbl, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, ben::String("entry:toggle_pw")), ui__Button(ben::String("Copy"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("copy:pass:") + ben::to_str(e.uuid))))), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(110LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, [&]() { auto _v0 = ui__Progress(pct, static_cast<int64_t>(6LL)); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Label((ben::to_str(sinfo.label) + ben::String(" · ") + ben::to_str(sinfo.entropy_bits) + ben::String(" bits")), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), scol, ben::String("")))))));
  BEN_TRACE_LINE(365);
  auto totp_opt = core_vault__vault_entry_totp(e);
  BEN_TRACE_LINE(366);
  if (totp_opt.is_some()) {
    auto tc = totp_opt.unwrap();
    auto totp_pct = ((tc.remaining * static_cast<int64_t>(100LL)) / tc.period);
    cards.push_back(ui_workspace___field_card(ben::String("ONE-TIME PASSWORD (2FA / TOTP)"), th, [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ui_workspace___format_totp(tc.code), static_cast<int64_t>(22LL), true, true, static_cast<int64_t>(118LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Column(static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label((ben::String("Refreshes in ") + ben::to_str(tc.remaining) + ben::String("s")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Progress(totp_pct, static_cast<int64_t>(4LL)))), ui__Button(ben::String("Copy"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("copy:totp:") + ben::to_str(e.uuid))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(381);
  if ((!e.url.empty())) {
    cards.push_back(ui_workspace___field_card(ben::String("WEBSITE"), th, [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(e.url, static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.accent, (ben::String("entry:open_url:") + ben::to_str(e.uuid))), ui__Button(ben::String("Open"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("entry:open_url:") + ben::to_str(e.uuid))), ui__Button(ben::String("Copy"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("copy:url:") + ben::to_str(e.uuid))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(391);
  if ((!e.notes.empty())) {
    cards.push_back(ui_workspace___field_card(ben::String("NOTES"), th, [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, [&]() { auto _v0 = ui__WrapLabel(e.notes, static_cast<int64_t>(13LL), false, th.fg); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()), ui__Button(ben::String("Copy"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, (ben::String("copy:notes:") + ben::to_str(e.uuid))))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(402);
  if ((!e.custom_fields.empty())) {
    ben::Array<El> cf_els;
    { auto __ben_iter = e.custom_fields;
    for (const auto& cf : __ben_iter) {
      auto val_s = cf.value;
      if (cf.is_protected) {
        val_s = ben::String("••••••••");
      }
      cf_els.push_back(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(cf.key, static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Label(val_s, static_cast<int64_t>(13LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))));
    } }
    cards.push_back(ui_workspace___field_card(ben::String("CUSTOM FIELDS"), th, cf_els));
  }
  BEN_TRACE_LINE(415);
  if ((!e.tags.empty())) {
    ben::Array<El> tag_pills;
    { auto __ben_iter = e.tags;
    for (const auto& tg : __ben_iter) {
      tag_pills.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(11LL), true, th.field_bg, ben::String(""), [&]() { auto _v0 = ui__Label((ben::String("#") + ben::to_str(tg)), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
    } }
    cards.push_back(ui__Flow(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), tag_pills));
  }
  BEN_TRACE_LINE(424);
  if ((!e.history.empty())) {
    cards.push_back(ui_workspace___field_card(ben::String("VERSION HISTORY"), th, [&]() { auto _v0 = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::to_str(__ben_field_or_len(e.history)) + ben::String(" saved version(s)")), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_sec, ben::String("")), ui__Button(ben::String("Browse All Versions…"), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, th.card_bg, true, th.fg, ben::String("sheet:history")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(432);
  return ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.window_bg, [&]() { auto _v0 = ui__Scroll(st.scroll_detail_y, static_cast<int64_t>(20LL), static_cast<int64_t>(12LL), static_cast<int64_t>(1LL), cards); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

