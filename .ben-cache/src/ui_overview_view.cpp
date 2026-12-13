#include "ben_common.hpp"

El ui_overview_view___kpi_card(const ben::String& title, const ben::String& value, const ben::String& sub, const ben::String& tone, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_overview_view___kpi_card", "src/ui_overview_view.ben", 6);
  BEN_TRACE_LINE(7);
  auto v_fg = th.fg;
  BEN_TRACE_LINE(8);
  if ((tone == ben::String("good"))) {
    v_fg = th.green;
  } else {
    if ((tone == ben::String("warn"))) {
      v_fg = th.warn;
    }
  }
  BEN_TRACE_LINE(12);
  return ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(84LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui__Label(title, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__Label(value, static_cast<int64_t>(20LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(25LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), v_fg, ben::String("")), ui__Label(sub, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_dim, ben::String(""))));
}

El ui_overview_view___readiness_row(bool ok, bool warn, const ben::String& name, const ben::String& detail, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_overview_view___readiness_row", "src/ui_overview_view.ben", 18);
  BEN_TRACE_LINE(19);
  auto dot_c = ui__rgb(static_cast<int64_t>(130LL), static_cast<int64_t>(132LL), static_cast<int64_t>(138LL));
  BEN_TRACE_LINE(20);
  if (ok) {
    dot_c = th.green;
  } else {
    if (warn) {
      dot_c = th.warn;
    }
  }
  BEN_TRACE_LINE(24);
  return ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String("nav:config"), ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), true, false, true, true, dot_c, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui__Label(name, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(165LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(detail, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String(""))));
}

int64_t ui_overview_view___phase_idx(const ben::String& p) {
  BEN_TRACE_FN("ui_overview_view___phase_idx", "src/ui_overview_view.ben", 30);
  BEN_TRACE_LINE(31);
  if ((p == ben::String("b2"))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(33);
  if ((p == ben::String("gmail"))) {
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(35);
  if (((p == ben::String("browser")) || (p == ben::String("creating_export")))) {
    return static_cast<int64_t>(2LL);
  }
  BEN_TRACE_LINE(37);
  if ((((p == ben::String("checking_email")) || (p == ben::String("waiting_email"))) || (p == ben::String("resolving")))) {
    return static_cast<int64_t>(3LL);
  }
  BEN_TRACE_LINE(39);
  if ((p == ben::String("downloading"))) {
    return static_cast<int64_t>(4LL);
  }
  BEN_TRACE_LINE(41);
  if ((p == ben::String("extracting"))) {
    return static_cast<int64_t>(5LL);
  }
  BEN_TRACE_LINE(43);
  if ((((p == ben::String("backup")) || (p == ben::String("verifying"))) || (p == ben::String("complete")))) {
    return static_cast<int64_t>(6LL);
  }
  BEN_TRACE_LINE(45);
  return static_cast<int64_t>(0LL);
}

El ui_overview_view___stepper_card(const AutotakeoutController& ctl, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_overview_view___stepper_card", "src/ui_overview_view.ben", 47);
  BEN_TRACE_LINE(48);
  auto stages = ben::make_arr_or_tup(ben::String("B2 & Restic"), ben::String("Gmail"), ben::String("Browser"), ben::String("Wait Email"), ben::String("Download"), ben::String("Extract"), ben::String("Backup"));
  BEN_TRACE_LINE(49);
  auto cur = ui_overview_view___phase_idx(ctl.runner.phase);
  BEN_TRACE_LINE(50);
  ben::Array<El> pills;
  BEN_TRACE_LINE(51);
  int64_t idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(52);
  while ((idx < __ben_field_or_len(stages))) {
    auto st_name = stages[idx];
    auto bg = ui__rgb(static_cast<int64_t>(50LL), static_cast<int64_t>(52LL), static_cast<int64_t>(56LL));
    auto fg = th.fg_muted;
    auto bold = false;
    if ((idx == cur)) {
      bg = ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(60LL));
      fg = th.fg;
      bold = true;
    } else {
      if ((idx < cur)) {
        bg = ui__rgba(static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL), static_cast<int64_t>(40LL));
        fg = th.green;
      }
    }
    pills.push_back(ui__Button(st_name, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), bold, false, true, true, bg, true, fg, ben::String("")));
    idx += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(67);
  auto detail = ctl.runner.phase_detail;
  BEN_TRACE_LINE(68);
  if (detail.empty()) {
    detail = ben::String("Working…");
  }
  BEN_TRACE_LINE(70);
  if (ctl.runner.waiting_email) {
    detail = ben::String("Waiting for Takeout email from Google…");
  }
  BEN_TRACE_LINE(73);
  ben::Array<El> hdr_btns = [&]() { auto _v0 = ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ctl.runner.label, static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(detail, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(79);
  if (ctl.runner.waiting_email) {
    hdr_btns.push_back(ui__Button(ben::String("Check Gmail Now"), static_cast<int64_t>(134LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:check_gmail")));
  }
  BEN_TRACE_LINE(81);
  hdr_btns.push_back(ui__Button(ben::String("Live Log"), static_cast<int64_t>(82LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("nav:log")));
  BEN_TRACE_LINE(83);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(38LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), hdr_btns), ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), pills));
  BEN_TRACE_LINE(87);
  if (((ctl.runner.download_total > static_cast<int64_t>(0LL)) && (ctl.runner.phase == ben::String("downloading")))) {
    int64_t pct = static_cast<int64_t>(0LL);
    if ((ctl.runner.download_total_bytes > static_cast<int64_t>(0LL))) {
      pct = ((ctl.runner.download_received * static_cast<int64_t>(100LL)) / ctl.runner.download_total_bytes);
    }
    kids.push_back(ui__Label((ben::String("Downloading ") + ben::to_str(ctl.runner.download_filename) + ben::String(" (") + ben::to_str(ctl.runner.download_index) + ben::String("/") + ben::to_str(ctl.runner.download_total) + ben::String(")")), static_cast<int64_t>(11LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")));
    kids.push_back(ui__Progress(pct, static_cast<int64_t>(6LL)));
  }
  BEN_TRACE_LINE(93);
  return ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(128LL)), ben::String(""), kids);
}

El ui_overview_view__qml_overview_view(const AutotakeoutController& ctl, int64_t scroll_y, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_overview_view__qml_overview_view", "src/ui_overview_view.ben", 95);
  BEN_TRACE_LINE(96);
  auto target_lbl = ctl.cfg.restic_repo;
  BEN_TRACE_LINE(97);
  if (ctl.cairn.using_cairn) {
    target_lbl = (ben::String("Cairn · ") + ben::to_str(ctl.cairn.repo_name));
  } else {
    if (target_lbl.empty()) {
      target_lbl = ben::String("No restic repo configured");
    }
  }
  BEN_TRACE_LINE(101);
  auto hero_sub = (ben::to_str(ctl.cfg.products_summary) + ben::String("  ·  ") + ben::to_str(target_lbl));
  BEN_TRACE_LINE(103);
  auto start_lbl = ben::String("Start Takeout Run");
  BEN_TRACE_LINE(104);
  if (ctl.runner.resumable) {
    start_lbl = ben::String("Resume Takeout Run");
  }
  BEN_TRACE_LINE(107);
  ben::Array<El> hero_right;
  BEN_TRACE_LINE(108);
  if (ctl.runner.running) {
    hero_right.push_back(ui__Button(ben::String("Stop Run"), static_cast<int64_t>(98LL), static_cast<int64_t>(30LL), static_cast<int64_t>(12LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(220LL)), true, ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("action:stop_run")));
  } else {
    hero_right.push_back(ui__Button(ben::String("Custom Run…"), static_cast<int64_t>(116LL), static_cast<int64_t>(30LL), static_cast<int64_t>(12LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:custom_run")));
    hero_right.push_back(ui__Button(start_lbl, static_cast<int64_t>(148LL), static_cast<int64_t>(30LL), static_cast<int64_t>(14LL), static_cast<int64_t>(15LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:start_run")));
  }
  BEN_TRACE_LINE(114);
  ben::Array<El> hero_row_kids = [&]() { auto _v0 = ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Overview"), static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(hero_sub, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(120);
  { auto __ben_iter = hero_right;
  for (const auto& b : __ben_iter) {
    hero_row_kids.push_back(b);
  } }
  BEN_TRACE_LINE(122);
  auto hero = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), hero_row_kids);
  BEN_TRACE_LINE(124);
  ben::Array<El> items = [&]() { auto _v0 = ben::move(hero); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(126);
  if ((ctl.reminder.due && (!ctl.runner.running))) {
    auto rem_banner = ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL), static_cast<int64_t>(34LL)), ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL), static_cast<int64_t>(120LL)), ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(38LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Icon(ben::String("appointment-soon|clock"), static_cast<int64_t>(22LL), static_cast<int64_t>(22LL), th.warn, ben::String("")), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Monthly Google Takeout Reminder"), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(ctl.reminder.summary_text, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Snooze 3d"), static_cast<int64_t>(92LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("rem:snooze:3")), ui__Button(ben::String("Run Now"), static_cast<int64_t>(92LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:start_run")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
    items.push_back(ben::move(rem_banner));
  }
  BEN_TRACE_LINE(140);
  if (ctl.runner.running) {
    items.push_back(ui_overview_view___stepper_card(ctl, th));
  }
  BEN_TRACE_LINE(144);
  auto last_tone = ben::String("neutral");
  BEN_TRACE_LINE(145);
  if (ctl.reminder.due) {
    last_tone = ben::String("warn");
  } else {
    if ((ctl.cfg.last_completed_at > static_cast<int64_t>(0LL))) {
      last_tone = ben::String("good");
    }
  }
  BEN_TRACE_LINE(150);
  auto rem_tone = ben::String("neutral");
  BEN_TRACE_LINE(151);
  if (ctl.reminder.due) {
    rem_tone = ben::String("warn");
  } else {
    if (ctl.reminder.enabled) {
      rem_tone = ben::String("good");
    }
  }
  BEN_TRACE_LINE(156);
  auto kpi_row = ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(84LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui_overview_view___kpi_card(ben::String("Last Backup"), ctl.cfg.last_backup_ago, ctl.cfg.last_backup_date, last_tone, th), ui_overview_view___kpi_card(ben::String("Takeout Products"), ben::to_str(ctl.cfg.product_count), ctl.cfg.products_summary, ben::String("neutral"), th), ui_overview_view___kpi_card(ben::String("Merged Archive"), ctl.cfg.merged_size_label, ctl.cfg.merged_sub_label, ben::String("neutral"), th), ui_overview_view___kpi_card(ben::String("Monthly Reminder"), ctl.reminder.countdown, ctl.reminder.next_date, rem_tone, th)));
  BEN_TRACE_LINE(162);
  items.push_back(ben::move(kpi_row));
  BEN_TRACE_LINE(165);
  auto backup_lbl = ben::String("Backup Merged to Restic");
  BEN_TRACE_LINE(166);
  if (ctl.cairn.using_cairn) {
    backup_lbl = ben::String("Back Up via Cairn");
  }
  BEN_TRACE_LINE(168);
  auto mount_lbl = ben::String("Mount Latest Snapshot");
  BEN_TRACE_LINE(169);
  if (ctl.runner.mount_active) {
    mount_lbl = ben::String("Unmount Snapshot");
  }
  BEN_TRACE_LINE(172);
  auto qa_lbl = ui__Label(ben::String("Quick Actions"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String(""));
  BEN_TRACE_LINE(173);
  auto qa_card = ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(backup_lbl, static_cast<int64_t>(124LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, (!ctl.runner.running), true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:backup")), ui__Button(ben::String("Verify Backup"), static_cast<int64_t>(104LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, (!ctl.runner.running), true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:verify")), ui__Button(ben::String("Extract Raw Archives"), static_cast<int64_t>(144LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, (!ctl.runner.running), true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:extract")), ui__Button(ben::String("Log In to Google"), static_cast<int64_t>(118LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, (!ctl.runner.running), true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:login")), ui__Button(ben::String("Open in Cairn"), static_cast<int64_t>(102LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, ctl.cairn.available, true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:open_cairn")), ui__Button(mount_lbl, static_cast<int64_t>(162LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, true, ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL)), true, th.fg, ben::String("action:mount")), ui__Spacer(static_cast<int64_t>(1LL)))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(184);
  items.push_back(ben::move(qa_lbl));
  BEN_TRACE_LINE(185);
  items.push_back(ben::move(qa_card));
  BEN_TRACE_LINE(188);
  auto sr_hdr = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Setup Readiness"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(ben::String("Configure..."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(84LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg, ben::String("nav:config"))));
  BEN_TRACE_LINE(192);
  auto gmail_detail = ben::String("Missing client_secret_*.json — select in Configuration");
  BEN_TRACE_LINE(193);
  if (ctl.cfg.credentials_ok) {
    if (ctl.cfg.gmail_token_ok) {
      gmail_detail = ben::String("Credentials & Gmail token ready");
    } else {
      gmail_detail = ben::String("Client JSON found — OAuth sign-in will run on next start");
    }
  }
  BEN_TRACE_LINE(199);
  auto br_detail = ben::String("Configure Brave/Chrome/Chromium executable");
  BEN_TRACE_LINE(200);
  if (ctl.cfg.browser_ok) {
    if (ctl.cfg.browser_profile_ok) {
      br_detail = (ben::to_str(ctl.cfg.browser) + ben::String(" (logged in)"));
    } else {
      br_detail = (ben::to_str(ctl.cfg.browser) + ben::String(" (login required)"));
    }
  }
  BEN_TRACE_LINE(206);
  auto backup_title = ben::String("Backblaze B2 & Restic");
  BEN_TRACE_LINE(207);
  auto backup_ok = ((ctl.cfg.restic_configured && ctl.cfg.b2_secrets_ok) && ctl.cfg.restic_password_ok);
  BEN_TRACE_LINE(208);
  auto backup_warn = (ctl.cfg.restic_configured && (!backup_ok));
  BEN_TRACE_LINE(209);
  auto backup_detail = ben::String("Optional — link a Cairn repo or B2 bucket");
  BEN_TRACE_LINE(210);
  if (ctl.cairn.using_cairn) {
    backup_title = ben::String("Cairn Backup Manager");
    backup_ok = true;
    backup_warn = false;
    backup_detail = (ben::String("Repo: ") + ben::to_str(ctl.cairn.repo_name) + ben::String("  ·  Plan: ") + ben::to_str(ctl.cairn.plan_name));
  } else {
    if (ctl.cfg.restic_configured) {
      auto b2_note = ben::String(" · B2 keys needed");
      if (ctl.cfg.b2_secrets_ok) {
        b2_note = ben::String(" · B2 keys stored");
      }
      backup_detail = (ben::to_str(ctl.cfg.restic_repo) + ben::to_str(b2_note));
    }
  }
  BEN_TRACE_LINE(221);
  auto latch_detail = ben::String("Not detected on PATH (manual password entry available)");
  BEN_TRACE_LINE(222);
  if (ctl.cfg.latch_ready) {
    latch_detail = ben::String("Detected — Google re-auth prompt can open Latch directly");
  }
  BEN_TRACE_LINE(225);
  auto sr_card = ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), ben::make_arr_or_tup(ui_overview_view___readiness_row(ctl.cfg.gmail_ready, (ctl.cfg.credentials_ok && (!ctl.cfg.gmail_token_ok)), ben::String("Gmail API OAuth"), gmail_detail, th), ui__Divider(), ui_overview_view___readiness_row(ctl.cfg.browser_ready, (ctl.cfg.browser_ok && (!ctl.cfg.browser_profile_ok)), ben::String("Browser Profile"), br_detail, th), ui__Divider(), ui_overview_view___readiness_row(backup_ok, backup_warn, backup_title, backup_detail, th), ui__Divider(), ui_overview_view___readiness_row(ctl.cfg.latch_ready, false, ben::String("Latch Password Manager"), latch_detail, th)));
  BEN_TRACE_LINE(234);
  items.push_back(ben::move(sr_hdr));
  BEN_TRACE_LINE(235);
  items.push_back(ben::move(sr_card));
  BEN_TRACE_LINE(238);
  auto rr_hdr = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Recent Runs"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(ben::String("Live Output"), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(84LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg, ben::String("nav:log"))));
  BEN_TRACE_LINE(242);
  ben::Array<El> rr_kids;
  BEN_TRACE_LINE(243);
  if (ctl.cfg.runs.empty()) {
    rr_kids.push_back(ui__Label(ben::String("No GUI runs recorded yet."), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
  } else {
    int64_t ri = static_cast<int64_t>(0LL);
    { auto __ben_iter = ctl.cfg.runs;
    for (const auto& run : __ben_iter) {
      if ((ri > static_cast<int64_t>(0LL))) {
        rr_kids.push_back(ui__Divider());
      }
      auto dot_c = ui__rgb(static_cast<int64_t>(130LL), static_cast<int64_t>(132LL), static_cast<int64_t>(138LL));
      auto sum_c = ui__rgb(static_cast<int64_t>(220LL), static_cast<int64_t>(222LL), static_cast<int64_t>(228LL));
      if ((!th.dark)) {
        sum_c = th.fg;
      }
      if ((ben::RsValue::field_or_status(run) == ben::String("success"))) {
        dot_c = th.green;
      } else {
        if ((ben::RsValue::field_or_status(run) == ben::String("error"))) {
          dot_c = th.danger;
          sum_c = th.danger;
        }
      }
      rr_kids.push_back(ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), true, false, true, true, dot_c, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui__Label(run.kind, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(64LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(run.summary, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), sum_c, ben::String("")), ui__Label(run.ago, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(60LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(2LL), th.fg_muted, ben::String("")))));
      ri += static_cast<int64_t>(1LL);
    } }
  }
  BEN_TRACE_LINE(266);
  auto rr_card = ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), rr_kids);
  BEN_TRACE_LINE(267);
  items.push_back(ben::move(rr_hdr));
  BEN_TRACE_LINE(268);
  items.push_back(ben::move(rr_card));
  BEN_TRACE_LINE(270);
  return ui__Scroll(scroll_y, static_cast<int64_t>(22LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), items);
}

