#include "ben_common.hpp"

El ui_main_window___confirm_sheet(const AutotakeoutController& ctl, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_main_window___confirm_sheet", "src/ui_main_window.ben", 14);
  BEN_TRACE_LINE(15);
  return ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(12LL), static_cast<int64_t>(460LL), static_cast<int64_t>(185LL), static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), th.glass_bg, th.glass_border, ben::String(""), ben::make_arr_or_tup(ui__Label(ctl.confirm_title, static_cast<int64_t>(16LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__WrapLabel(ctl.confirm_msg, static_cast<int64_t>(12LL), false, th.fg_muted), ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(84LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:close")), ui__Button(ctl.confirm_ok_label, static_cast<int64_t>(132LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(220LL)), true, ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ctl.confirm_action)))));
}

ben::Array<int64_t> ui_main_window___sheet_dims(const ben::String& name) {
  BEN_TRACE_FN("ui_main_window___sheet_dims", "src/ui_main_window.ben", 26);
  BEN_TRACE_LINE(27);
  if ((name == ben::String("settings"))) {
    return ben::make_arr_or_tup(static_cast<int64_t>(520LL), static_cast<int64_t>(480LL));
  }
  BEN_TRACE_LINE(29);
  if ((name == ben::String("run_options"))) {
    return ben::make_arr_or_tup(static_cast<int64_t>(460LL), static_cast<int64_t>(320LL));
  }
  BEN_TRACE_LINE(31);
  if ((name == ben::String("prompt"))) {
    return ben::make_arr_or_tup(static_cast<int64_t>(500LL), static_cast<int64_t>(320LL));
  }
  BEN_TRACE_LINE(33);
  if ((name == ben::String("b2_secrets"))) {
    return ben::make_arr_or_tup(static_cast<int64_t>(460LL), static_cast<int64_t>(270LL));
  }
  BEN_TRACE_LINE(35);
  if ((name == ben::String("prune"))) {
    return ben::make_arr_or_tup(static_cast<int64_t>(460LL), static_cast<int64_t>(210LL));
  }
  BEN_TRACE_LINE(37);
  return ben::make_arr_or_tup(static_cast<int64_t>(460LL), static_cast<int64_t>(185LL));
}

El ui_main_window___active_sheet_el(const AutotakeoutController& ctl, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_main_window___active_sheet_el", "src/ui_main_window.ben", 38);
  BEN_TRACE_LINE(39);
  if ((ctl.active_sheet == ben::String("run_options"))) {
    return ui_run_options_sheet__qml_run_options_sheet(ctl, th);
  }
  BEN_TRACE_LINE(41);
  if ((ctl.active_sheet == ben::String("prompt"))) {
    return ui_prompt_sheet__qml_prompt_sheet(ctl, th);
  }
  BEN_TRACE_LINE(43);
  if ((ctl.active_sheet == ben::String("b2_secrets"))) {
    return ui_b2_secrets_sheet__qml_b2_secrets_sheet(ctl, th);
  }
  BEN_TRACE_LINE(45);
  if ((ctl.active_sheet == ben::String("prune"))) {
    return ui_prune_sheet__qml_prune_sheet(ctl, th);
  }
  BEN_TRACE_LINE(47);
  if ((ctl.active_sheet == ben::String("settings"))) {
    return ui_settings_sheet__qml_settings_sheet(ctl, th);
  }
  BEN_TRACE_LINE(49);
  return ui_main_window___confirm_sheet(ctl, th);
}

El ui_main_window___build_app_menu(const AutotakeoutController& ctl, int64_t win_w) {
  BEN_TRACE_FN("ui_main_window___build_app_menu", "src/ui_main_window.ben", 51);
  BEN_TRACE_LINE(52);
  auto sidebar_lbl = ben::String("Show Sidebar");
  BEN_TRACE_LINE(53);
  if (ctl.sidebar_open) {
    sidebar_lbl = ben::String("Hide Sidebar");
  }
  BEN_TRACE_LINE(55);
  auto start_lbl = ben::String("Start Takeout Run");
  BEN_TRACE_LINE(56);
  if (ctl.runner.resumable) {
    start_lbl = ben::String("Resume Takeout Run");
  }
  BEN_TRACE_LINE(58);
  return ui__Menu((win_w - static_cast<int64_t>(265LL)), static_cast<int64_t>(48LL), static_cast<int64_t>(240LL), ben::String("menu:close"), ben::make_arr_or_tup(ui__MenuItem(start_lbl, ben::String("action:start_run"), false), ui__MenuItem(ben::String("Custom Run…"), ben::String("action:custom_run"), false), ui__MenuItem(ben::String("Check Gmail Now"), ben::String("action:check_gmail"), false), ui__MenuItem(ben::String("Stop Current Run"), ben::String("action:stop_run"), false), ui__MenuSeparator(), ui__MenuItem(ben::String("Back Up via Cairn"), ben::String("action:backup"), false), ui__MenuItem(ben::String("Verify Backup"), ben::String("action:verify"), false), ui__MenuItem(ben::String("Open in Cairn"), ben::String("action:open_cairn"), false), ui__MenuItem(ben::String("Open Latch"), ben::String("action:open_latch"), false), ui__MenuSeparator(), ui__MenuItem(ben::String("Overview"), ben::String("nav:overview"), (ctl.active_page == ben::String("overview"))), ui__MenuItem(ben::String("Live Output"), ben::String("nav:log"), (ctl.active_page == ben::String("log"))), ui__MenuItem(ben::String("Snapshots"), ben::String("nav:snapshots"), (ctl.active_page == ben::String("snapshots"))), ui__MenuItem(ben::String("Monthly Reminder"), ben::String("nav:reminder"), (ctl.active_page == ben::String("reminder"))), ui__MenuItem(ben::String("Configuration"), ben::String("nav:config"), (ctl.active_page == ben::String("config"))), ui__MenuSeparator(), ui__MenuItem(sidebar_lbl, ben::String("sidebar:toggle"), ctl.sidebar_open), ui__MenuItem(ben::String("Refresh Status"), ben::String("action:refresh"), false), ui__MenuItem(ben::String("Settings…"), ben::String("sheet:open:settings"), false), ui__MenuItem(ben::String("Quit Autotakeout"), ben::String("window:close"), false)));
}

UiTree ui_main_window__qml_autotakeout_window(const AutotakeoutController& ctl, int64_t win_w, int64_t win_h, int64_t scroll_y) {
  BEN_TRACE_FN("ui_main_window__qml_autotakeout_window", "src/ui_main_window.ben", 81);
  BEN_TRACE_LINE(82);
  auto th = ui_theme__theme_for_appearance(ctl.settings.appearance);
  BEN_TRACE_LINE(84);
  auto page_title = ben::String("Overview");
  BEN_TRACE_LINE(85);
  if ((ctl.active_page == ben::String("log"))) {
    page_title = ben::String("Live Output");
  } else {
    if ((ctl.active_page == ben::String("snapshots"))) {
      page_title = ben::String("Snapshots");
    } else {
      if ((ctl.active_page == ben::String("reminder"))) {
        page_title = ben::String("Monthly Reminder");
      } else {
        if ((ctl.active_page == ben::String("config"))) {
          page_title = ben::String("Configuration");
        }
      }
    }
  }
  BEN_TRACE_LINE(94);
  ben::Array<El> hdr_kids;
  BEN_TRACE_LINE(95);
  if ((!ctl.sidebar_open)) {
    hdr_kids.push_back(ui__Icon(ben::String("sidebar"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), th.fg_muted, ben::String("sidebar:toggle")));
  }
  BEN_TRACE_LINE(97);
  hdr_kids.push_back(ui__Label(page_title, static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("window:drag")));
  BEN_TRACE_LINE(98);
  hdr_kids.push_back(ui__Icon(ben::String("refresh"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), th.fg_muted, ben::String("action:refresh")));
  BEN_TRACE_LINE(99);
  hdr_kids.push_back(ui__Icon(ben::String("configure-symbolic|configure"), static_cast<int64_t>(26LL), static_cast<int64_t>(26LL), th.fg_muted, ben::String("sheet:open:settings")));
  BEN_TRACE_LINE(100);
  hdr_kids.push_back(ui__Icon(ben::String("menu"), static_cast<int64_t>(28LL), static_cast<int64_t>(28LL), th.fg_muted, ben::String("menu:toggle_app")));
  BEN_TRACE_LINE(101);
  hdr_kids.push_back(ui__ChromeButtons());
  BEN_TRACE_LINE(103);
  auto hdr = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(10LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, th.header_bg, ben::String(""), hdr_kids);
  BEN_TRACE_LINE(105);
  auto body_el = ui__Spacer(static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(106);
  if ((ctl.active_page == ben::String("overview"))) {
    body_el = ui_overview_view__qml_overview_view(ctl, scroll_y, th);
  } else {
    body_el = ui_sub_views__qml_sub_view(ctl, scroll_y, th);
  }
  BEN_TRACE_LINE(111);
  auto main_col = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.bg, ben::make_arr_or_tup(ben::move(hdr), ui__Divider(), ben::move(body_el)));
  BEN_TRACE_LINE(117);
  ben::Array<El> row_kids;
  BEN_TRACE_LINE(118);
  if (ctl.sidebar_open) {
    row_kids.push_back(ui_sidebar__qml_autotakeout_sidebar(ctl, th));
    row_kids.push_back(ui__Divider());
  }
  BEN_TRACE_LINE(121);
  row_kids.push_back(ben::move(main_col));
  BEN_TRACE_LINE(123);
  auto base_row = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), true, th.bg, ben::String(""), row_kids);
  BEN_TRACE_LINE(124);
  ben::Array<El> root_col_kids = [&]() { auto _v0 = ben::move(base_row); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(126);
  if ((!ctl.active_sheet.empty())) {
    auto dims = ui_main_window___sheet_dims(ctl.active_sheet);
    auto sx = ((win_w - ben::get_idx<0>(dims)) / static_cast<int64_t>(2LL));
    auto sy = ((win_h - ben::get_idx<1>(dims)) / static_cast<int64_t>(2LL));
    root_col_kids.push_back(ui__Popup(sx, sy, ben::get_idx<0>(dims), ben::String("sheet:close"), [&]() { auto _v0 = ui_main_window___active_sheet_el(ctl, th); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  } else {
    if ((ctl.open_menu == ben::String("app"))) {
      root_col_kids.push_back(ui_main_window___build_app_menu(ctl, win_w));
    } else {
      if ((!ctl.toast_msg.empty())) {
        auto t_bg = ui__rgba(static_cast<int64_t>(46LL), static_cast<int64_t>(48LL), static_cast<int64_t>(54LL), static_cast<int64_t>(235LL));
        auto t_bdr = th.glass_border;
        if (ctl.toast_error) {
          t_bg = ui__rgba(static_cast<int64_t>(140LL), static_cast<int64_t>(36LL), static_cast<int64_t>(34LL), static_cast<int64_t>(240LL));
          t_bdr = th.danger;
        }
        auto toast_pop = ui__Popup(((win_w / static_cast<int64_t>(2LL)) - static_cast<int64_t>(190LL)), (win_h - static_cast<int64_t>(54LL)), static_cast<int64_t>(380LL), ben::String("toast:dismiss"), [&]() { auto _v0 = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(6LL), static_cast<int64_t>(380LL), static_cast<int64_t>(36LL), static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), t_bg, t_bdr, ben::String("toast:dismiss"), [&]() { auto _v0 = ui__Label(ctl.toast_msg, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), ui__rgb(static_cast<int64_t>(245LL), static_cast<int64_t>(245LL), static_cast<int64_t>(250LL)), ben::String("toast:dismiss")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
        root_col_kids.push_back(ben::move(toast_pop));
      }
    }
  }
  BEN_TRACE_LINE(146);
  auto root = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, th.bg, root_col_kids);
  BEN_TRACE_LINE(147);
  return ui__build_themed(root, ui_theme__to_ui_theme(th), win_w, win_h);
}

