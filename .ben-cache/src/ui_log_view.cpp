#include "ben_common.hpp"

El ui_log_view__qml_log_view(const AutotakeoutController& ctl, int64_t scroll_y, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_log_view__qml_log_view", "src/ui_log_view.ben", 6);
  BEN_TRACE_LINE(7);
  auto status_sub = ben::String("No active run");
  BEN_TRACE_LINE(8);
  if (ctl.runner.running) {
    status_sub = ctl.runner.phase_detail;
    if (status_sub.empty()) {
      status_sub = ctl.runner.label;
    }
  } else {
    if ((!ctl.runner.exit_status.empty())) {
      status_sub = (ben::String("Last status: ") + ben::to_str(ctl.runner.exit_status));
    }
  }
  BEN_TRACE_LINE(15);
  auto start_lbl = ben::String("Start Takeout Run");
  BEN_TRACE_LINE(16);
  if (ctl.runner.resumable) {
    start_lbl = ben::String("Resume Takeout Run");
  }
  BEN_TRACE_LINE(19);
  auto has_log = (!ctl.runner.last_log.empty());
  BEN_TRACE_LINE(20);
  ben::Array<El> hdr_kids = ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Live Output"), static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(status_sub, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Checkbox(ben::String("Auto-scroll"), ctl.auto_scroll, static_cast<int64_t>(0LL), ben::String("log:toggle_autoscroll")));
  BEN_TRACE_LINE(27);
  if (ctl.runner.waiting_email) {
    hdr_kids.push_back(ui__Button(ben::String("Check Gmail Now"), static_cast<int64_t>(132LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:check_gmail")));
  }
  BEN_TRACE_LINE(29);
  hdr_kids.push_back(ui__Button(ben::String("Copy Log"), static_cast<int64_t>(86LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, has_log, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("log:copy")));
  BEN_TRACE_LINE(30);
  hdr_kids.push_back(ui__Button(ben::String("Clear"), static_cast<int64_t>(66LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, has_log, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("log:clear")));
  BEN_TRACE_LINE(31);
  if (ctl.runner.running) {
    hdr_kids.push_back(ui__Button(ben::String("Stop"), static_cast<int64_t>(72LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(220LL)), true, ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("action:stop_run")));
  } else {
    hdr_kids.push_back(ui__Button(start_lbl, static_cast<int64_t>(142LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:start_run")));
  }
  BEN_TRACE_LINE(36);
  auto hdr = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), hdr_kids);
  BEN_TRACE_LINE(38);
  ben::Array<El> log_lines_ui;
  BEN_TRACE_LINE(39);
  if (ctl.runner.log_lines.empty()) {
    log_lines_ui.push_back(ui__WrapLabel(ctl.runner.last_log, static_cast<int64_t>(12LL), false, th.fg_muted));
  } else {
    { auto __ben_iter = ctl.runner.log_lines;
    for (const auto& ln : __ben_iter) {
      auto lc = th.fg;
      if (((ben::contains_any(ln, ben::String("ERROR")) || ben::contains_any(ln, ben::String("failed"))) || ben::contains_any(ln, ben::String("Traceback")))) {
        lc = th.danger;
      } else {
        if ((ben::contains_any(ln, ben::String("▶")) || ben::contains_any(ln, ben::String("■")))) {
          lc = th.accent;
        }
      }
      log_lines_ui.push_back(ui__Label(ln, static_cast<int64_t>(12LL), false, true, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), lc, ben::String("")));
    } }
  }
  BEN_TRACE_LINE(50);
  auto term_card = ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(3LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.term_bg, th.card_border, ben::String(""), log_lines_ui);
  BEN_TRACE_LINE(52);
  return ui__Scroll(scroll_y, static_cast<int64_t>(22LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), ben::make_arr_or_tup(ben::move(hdr), ben::move(term_card)));
}

