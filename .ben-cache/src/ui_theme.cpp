#include "ben_common.hpp"

LatchTheme ui_theme__build_theme(const AppSettings& settings) {
  BEN_TRACE_FN("ui_theme__build_theme", "src/ui_theme.ben", 28);
  BEN_TRACE_LINE(29);
  auto ha = core_config__hearth_appearance();
  BEN_TRACE_LINE(30);
  auto is_dark = true;
  BEN_TRACE_LINE(31);
  if ((settings.appearance == ben::String("light"))) {
    is_dark = false;
  } else {
    if (((settings.appearance == ben::String("auto")) && ha.available)) {
      is_dark = (ha.mode != ben::String("light"));
    }
  }
  BEN_TRACE_LINE(36);
  auto base = ui__hearth_dark();
  BEN_TRACE_LINE(37);
  if ((!is_dark)) {
    base = ui__hearth_light();
  }
  BEN_TRACE_LINE(40);
  auto accent = ui__color_rgb(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL));
  BEN_TRACE_LINE(41);
  if ((!is_dark)) {
    accent = ui__color_rgb(static_cast<int64_t>(0LL), static_cast<int64_t>(122LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(43);
  if (ha.available) {
    accent = ui__color_rgb(ha.accent_r, ha.accent_g, ha.accent_b);
  }
  BEN_TRACE_LINE(45);
  base.accent = accent;
  BEN_TRACE_LINE(47);
  if (is_dark) {
    return LatchTheme{true, base, ui__color_rgb(static_cast<int64_t>(30LL), static_cast<int64_t>(30LL), static_cast<int64_t>(32LL)), ui__color_rgb(static_cast<int64_t>(30LL), static_cast<int64_t>(30LL), static_cast<int64_t>(32LL)), ui__rgba(static_cast<int64_t>(44LL), static_cast<int64_t>(45LL), static_cast<int64_t>(49LL), static_cast<int64_t>(248LL)), ui__color_rgb(static_cast<int64_t>(34LL), static_cast<int64_t>(34LL), static_cast<int64_t>(37LL)), ui__rgba(static_cast<int64_t>(46LL), static_cast<int64_t>(47LL), static_cast<int64_t>(52LL), static_cast<int64_t>(242LL)), ui__rgba(static_cast<int64_t>(30LL), static_cast<int64_t>(32LL), static_cast<int64_t>(38LL), static_cast<int64_t>(246LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(44LL)), ui__color_rgb(static_cast<int64_t>(42LL), static_cast<int64_t>(43LL), static_cast<int64_t>(47LL)), ui__color_rgb(static_cast<int64_t>(48LL), static_cast<int64_t>(50LL), static_cast<int64_t>(55LL)), ui__color_rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(247LL)), ui__color_rgb(static_cast<int64_t>(156LL), static_cast<int64_t>(160LL), static_cast<int64_t>(168LL)), ui__color_rgb(static_cast<int64_t>(106LL), static_cast<int64_t>(110LL), static_cast<int64_t>(118LL)), accent, ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__color_rgb(static_cast<int64_t>(58LL), static_cast<int64_t>(60LL), static_cast<int64_t>(65LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(18LL)), ui__color_rgb(static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL)), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL)), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL))};
  }
  BEN_TRACE_LINE(72);
  return LatchTheme{false, ben::move(base), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__rgba(static_cast<int64_t>(242LL), static_cast<int64_t>(243LL), static_cast<int64_t>(246LL), static_cast<int64_t>(250LL)), ui__color_rgb(static_cast<int64_t>(250LL), static_cast<int64_t>(250LL), static_cast<int64_t>(252LL)), ui__rgba(static_cast<int64_t>(250LL), static_cast<int64_t>(250LL), static_cast<int64_t>(253LL), static_cast<int64_t>(244LL)), ui__rgba(static_cast<int64_t>(246LL), static_cast<int64_t>(247LL), static_cast<int64_t>(250LL), static_cast<int64_t>(248LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(210LL)), ui__color_rgb(static_cast<int64_t>(246LL), static_cast<int64_t>(247LL), static_cast<int64_t>(249LL)), ui__color_rgb(static_cast<int64_t>(236LL), static_cast<int64_t>(238LL), static_cast<int64_t>(242LL)), ui__color_rgb(static_cast<int64_t>(29LL), static_cast<int64_t>(29LL), static_cast<int64_t>(31LL)), ui__color_rgb(static_cast<int64_t>(110LL), static_cast<int64_t>(114LL), static_cast<int64_t>(122LL)), ui__color_rgb(static_cast<int64_t>(152LL), static_cast<int64_t>(156LL), static_cast<int64_t>(164LL)), ben::move(accent), ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__color_rgb(static_cast<int64_t>(218LL), static_cast<int64_t>(221LL), static_cast<int64_t>(227LL)), ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL)), ui__color_rgb(static_cast<int64_t>(40LL), static_cast<int64_t>(190LL), static_cast<int64_t>(78LL)), ui__color_rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(140LL), static_cast<int64_t>(0LL)), ui__color_rgb(static_cast<int64_t>(235LL), static_cast<int64_t>(55LL), static_cast<int64_t>(48LL))};
}

ben::String ui_theme__mask_dots(const ben::String& s) {
  BEN_TRACE_FN("ui_theme__mask_dots", "src/ui_theme.ben", 96);
  BEN_TRACE_LINE(97);
  auto out = ben::String("");
  BEN_TRACE_LINE(98);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(99);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(100);
  if ((n > static_cast<int64_t>(24LL))) {
    return ben::String("••••••••••••••••••••••••");
  }
  BEN_TRACE_LINE(102);
  while ((i < n)) {
    out += ben::String("•");
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(105);
  return out;
}

Color ui_theme__avatar_color(const ben::String& title) {
  BEN_TRACE_FN("ui_theme__avatar_color", "src/ui_theme.ben", 107);
  BEN_TRACE_LINE(108);
  int64_t h = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(109);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(110);
  while ((i < __ben_field_or_len(title))) {
    h = (((h * static_cast<int64_t>(31LL)) + ben::str_byte_at(title, i)) & static_cast<int64_t>(2147483647LL));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(113);
  auto idx = (h % static_cast<int64_t>(8LL));
  BEN_TRACE_LINE(114);
  if ((idx == static_cast<int64_t>(0LL))) {
    return ui__color_rgb(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(116);
  if ((idx == static_cast<int64_t>(1LL))) {
    return ui__color_rgb(static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL));
  }
  BEN_TRACE_LINE(118);
  if ((idx == static_cast<int64_t>(2LL))) {
    return ui__color_rgb(static_cast<int64_t>(191LL), static_cast<int64_t>(90LL), static_cast<int64_t>(242LL));
  }
  BEN_TRACE_LINE(120);
  if ((idx == static_cast<int64_t>(3LL))) {
    return ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL));
  }
  BEN_TRACE_LINE(122);
  if ((idx == static_cast<int64_t>(4LL))) {
    return ui__color_rgb(static_cast<int64_t>(90LL), static_cast<int64_t>(200LL), static_cast<int64_t>(250LL));
  }
  BEN_TRACE_LINE(124);
  if ((idx == static_cast<int64_t>(5LL))) {
    return ui__color_rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(55LL), static_cast<int64_t>(95LL));
  }
  BEN_TRACE_LINE(126);
  if ((idx == static_cast<int64_t>(6LL))) {
    return ui__color_rgb(static_cast<int64_t>(100LL), static_cast<int64_t>(210LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(128);
  return ui__color_rgb(static_cast<int64_t>(50LL), static_cast<int64_t>(215LL), static_cast<int64_t>(75LL));
}

