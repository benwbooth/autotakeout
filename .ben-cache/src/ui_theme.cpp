#include "ben_common.hpp"

AutotakeoutTheme ui_theme__autotakeout_theme_dark() {
  BEN_TRACE_FN("ui_theme__autotakeout_theme_dark", "src/ui_theme.ben", 24);
  BEN_TRACE_LINE(25);
  return AutotakeoutTheme{true, ui__rgb(static_cast<int64_t>(28LL), static_cast<int64_t>(29LL), static_cast<int64_t>(31LL)), ui__rgb(static_cast<int64_t>(39LL), static_cast<int64_t>(41LL), static_cast<int64_t>(44LL)), ui__rgb(static_cast<int64_t>(28LL), static_cast<int64_t>(29LL), static_cast<int64_t>(31LL)), ui__rgb(static_cast<int64_t>(39LL), static_cast<int64_t>(40LL), static_cast<int64_t>(43LL)), ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), ui__rgb(static_cast<int64_t>(52LL), static_cast<int64_t>(54LL), static_cast<int64_t>(58LL)), ui__rgb(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL)), ui__rgb(static_cast<int64_t>(242LL), static_cast<int64_t>(242LL), static_cast<int64_t>(246LL)), ui__rgb(static_cast<int64_t>(152LL), static_cast<int64_t>(156LL), static_cast<int64_t>(164LL)), ui__rgb(static_cast<int64_t>(115LL), static_cast<int64_t>(118LL), static_cast<int64_t>(126LL)), ui__rgba(static_cast<int64_t>(34LL), static_cast<int64_t>(36LL), static_cast<int64_t>(42LL), static_cast<int64_t>(246LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(44LL)), ui__rgb(static_cast<int64_t>(21LL), static_cast<int64_t>(21LL), static_cast<int64_t>(23LL)), ui__rgb(static_cast<int64_t>(30LL), static_cast<int64_t>(31LL), static_cast<int64_t>(34LL))};
}

AutotakeoutTheme ui_theme__autotakeout_theme_light() {
  BEN_TRACE_FN("ui_theme__autotakeout_theme_light", "src/ui_theme.ben", 46);
  BEN_TRACE_LINE(47);
  return AutotakeoutTheme{false, ui__rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(247LL)), ui__rgb(static_cast<int64_t>(235LL), static_cast<int64_t>(236LL), static_cast<int64_t>(240LL)), ui__rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(247LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(216LL), static_cast<int64_t>(218LL), static_cast<int64_t>(224LL)), ui__rgb(static_cast<int64_t>(222LL), static_cast<int64_t>(224LL), static_cast<int64_t>(229LL)), ui__rgb(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL)), ui__rgb(static_cast<int64_t>(40LL), static_cast<int64_t>(180LL), static_cast<int64_t>(78LL)), ui__rgb(static_cast<int64_t>(218LL), static_cast<int64_t>(130LL), static_cast<int64_t>(0LL)), ui__rgb(static_cast<int64_t>(224LL), static_cast<int64_t>(52LL), static_cast<int64_t>(44LL)), ui__rgb(static_cast<int64_t>(24LL), static_cast<int64_t>(25LL), static_cast<int64_t>(28LL)), ui__rgb(static_cast<int64_t>(98LL), static_cast<int64_t>(102LL), static_cast<int64_t>(110LL)), ui__rgb(static_cast<int64_t>(136LL), static_cast<int64_t>(140LL), static_cast<int64_t>(148LL)), ui__rgba(static_cast<int64_t>(248LL), static_cast<int64_t>(249LL), static_cast<int64_t>(252LL), static_cast<int64_t>(246LL)), ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL)), ui__rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(247LL)), ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL))};
}

AutotakeoutTheme ui_theme__theme_for_appearance(const ben::String& app) {
  BEN_TRACE_FN("ui_theme__theme_for_appearance", "src/ui_theme.ben", 68);
  BEN_TRACE_LINE(69);
  if ((app == ben::String("light"))) {
    return ui_theme__autotakeout_theme_light();
  }
  BEN_TRACE_LINE(71);
  return ui_theme__autotakeout_theme_dark();
}

Theme ui_theme__to_ui_theme(const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_theme__to_ui_theme", "src/ui_theme.ben", 73);
  BEN_TRACE_LINE(74);
  auto base = ui__hearth_dark();
  BEN_TRACE_LINE(75);
  if ((!th.dark)) {
    base = ui__hearth_light();
  }
  BEN_TRACE_LINE(77);
  base.bg = th.bg;
  BEN_TRACE_LINE(78);
  base.panel = th.sidebar_bg;
  BEN_TRACE_LINE(79);
  base.surface = th.card_bg;
  BEN_TRACE_LINE(80);
  base.border = th.card_border;
  BEN_TRACE_LINE(81);
  base.text = th.fg;
  BEN_TRACE_LINE(82);
  base.muted = th.fg_muted;
  BEN_TRACE_LINE(83);
  base.accent = th.accent;
  BEN_TRACE_LINE(84);
  return base;
}

