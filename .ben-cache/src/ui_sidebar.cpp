#include "ben_common.hpp"

El ui_sidebar___nav_item(const ben::String& label, const ben::String& icon_name, bool active, bool has_dot, const ben::String& badge, const ben::String& act, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_sidebar___nav_item", "src/ui_sidebar.ben", 6);
  BEN_TRACE_LINE(7);
  auto bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(8);
  auto has_bg = false;
  BEN_TRACE_LINE(9);
  auto fg = ui__rgb(static_cast<int64_t>(225LL), static_cast<int64_t>(226LL), static_cast<int64_t>(232LL));
  BEN_TRACE_LINE(10);
  auto ic_fg = ui__rgb(static_cast<int64_t>(176LL), static_cast<int64_t>(180LL), static_cast<int64_t>(190LL));
  BEN_TRACE_LINE(11);
  if ((!th.dark)) {
    fg = th.fg;
    ic_fg = th.fg_muted;
  }
  BEN_TRACE_LINE(14);
  if (active) {
    bg = th.accent;
    has_bg = true;
    fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
    ic_fg = ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL));
  }
  BEN_TRACE_LINE(20);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Icon(icon_name, static_cast<int64_t>(16LL), static_cast<int64_t>(16LL), ic_fg, ben::String("")), ui__Label(label, static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("")));
  BEN_TRACE_LINE(24);
  if (has_dot) {
    kids.push_back(ui__Button(ben::String(""), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), true, false, true, true, th.green, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")));
  }
  BEN_TRACE_LINE(26);
  if ((!badge.empty())) {
    kids.push_back(ui__Button(badge, static_cast<int64_t>(28LL), static_cast<int64_t>(18LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(9LL), static_cast<int64_t>(11LL), true, false, false, true, ui__rgb(static_cast<int64_t>(64LL), static_cast<int64_t>(66LL), static_cast<int64_t>(72LL)), true, ui__rgb(static_cast<int64_t>(206LL), static_cast<int64_t>(208LL), static_cast<int64_t>(216LL)), ben::String("")));
  }
  BEN_TRACE_LINE(28);
  return ui__Row(static_cast<int64_t>(9LL), static_cast<int64_t>(10LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), has_bg, bg, act, kids);
}

El ui_sidebar___section_label(const ben::String& txt, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_sidebar___section_label", "src/ui_sidebar.ben", 30);
  BEN_TRACE_LINE(31);
  return ui__Label(txt, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String(""));
}

El ui_sidebar__qml_autotakeout_sidebar(const AutotakeoutController& ctl, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_sidebar__qml_autotakeout_sidebar", "src/ui_sidebar.ben", 33);
  BEN_TRACE_LINE(34);
  auto app_icon = ui__Button(ben::String("↓"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), true, true, true, true, th.accent, true, ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String(""));
  BEN_TRACE_LINE(35);
  auto title_lbl = ui__Label(ben::String("Autotakeout"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String(""));
  BEN_TRACE_LINE(36);
  auto toggle_btn = ui__Icon(ben::String("sidebar"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), th.fg_muted, ben::String("sidebar:toggle"));
  BEN_TRACE_LINE(37);
  auto top_row = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(36LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ben::move(app_icon), ben::move(title_lbl), ben::move(toggle_btn)));
  BEN_TRACE_LINE(43);
  auto raw_badge = ben::String("");
  BEN_TRACE_LINE(44);
  if ((ctl.cfg.raw_count > static_cast<int64_t>(0LL))) {
    raw_badge = ben::to_str(ctl.cfg.raw_count);
  }
  BEN_TRACE_LINE(47);
  return ui__Column(static_cast<int64_t>(3LL), static_cast<int64_t>(12LL), static_cast<int64_t>(258LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.sidebar_bg, ben::make_arr_or_tup(ben::move(top_row), ui__Label(ben::String(""), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui_sidebar___section_label(ben::String("Autotakeout"), th), ui_sidebar___nav_item(ben::String("Overview"), ben::String("go-home-symbolic|go-home"), (ctl.active_page == ben::String("overview")), false, ben::String(""), ben::String("nav:overview"), th), ui_sidebar___nav_item(ben::String("Live Output"), ben::String("deep-history-symbolic|dialog-scripts-symbolic|clock-symbolic|clock"), (ctl.active_page == ben::String("log")), false, ben::String(""), ben::String("nav:log"), th), ui_sidebar___nav_item(ben::String("Snapshots"), ben::String("drive-harddisk-symbolic|drive-harddisk"), (ctl.active_page == ben::String("snapshots")), false, ben::String(""), ben::String("nav:snapshots"), th), ui_sidebar___nav_item(ben::String("Monthly Reminder"), ben::String("clock-symbolic|appointment-soon|clock"), (ctl.active_page == ben::String("reminder")), ctl.reminder.active, ben::String(""), ben::String("nav:reminder"), th), ui_sidebar___nav_item(ben::String("Configuration"), ben::String("configure-symbolic|configure|preferences-system"), (ctl.active_page == ben::String("config")), false, ben::String(""), ben::String("nav:config"), th), ui__Label(ben::String(""), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui_sidebar___section_label(ben::String("Services"), th), ui_sidebar___nav_item(ben::String("Open in Cairn"), ben::String("drive-harddisk-symbolic|folder-cloud"), false, ctl.cairn.available, ben::String(""), ben::String("action:open_cairn"), th), ui_sidebar___nav_item(ben::String("Mount Latest Snapshot"), ben::String("media-mount-symbolic|drive-harddisk"), false, ctl.runner.mount_active, ben::String(""), ben::String("action:mount"), th), ui_sidebar___nav_item(ben::String("Open Latch"), ben::String("dialog-password-symbolic|object-locked"), false, false, ben::String(""), ben::String("action:open_latch"), th), ui__Label(ben::String(""), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui_sidebar___section_label(ben::String("Folders"), th), ui_sidebar___nav_item(ben::String("Merged Output"), ben::String("folder-symbolic|folder"), false, false, ben::String(""), ben::String("action:open_merged"), th), ui_sidebar___nav_item(ben::String("Raw Archives"), ben::String("document-open-folder-symbolic|folder-symbolic|folder"), false, false, raw_badge, ben::String("action:open_raw"), th), ui__Spacer(static_cast<int64_t>(1LL))));
}

