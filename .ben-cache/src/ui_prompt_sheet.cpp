#include "ben_common.hpp"

El ui_prompt_sheet__qml_prompt_sheet(const AutotakeoutController& ctl, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_prompt_sheet__qml_prompt_sheet", "src/ui_prompt_sheet.ben", 6);
  BEN_TRACE_LINE(7);
  auto title = ctl.prompt.title;
  BEN_TRACE_LINE(8);
  if (title.empty()) {
    title = ben::String("Input Required");
  }
  BEN_TRACE_LINE(10);
  auto msg = __ben_field_or_msg(ctl.prompt);
  BEN_TRACE_LINE(11);
  if (msg.empty()) {
    msg = ben::String("Enter your response to continue.");
  }
  BEN_TRACE_LINE(14);
  auto is_pwd = (ctl.prompt.kind == ben::String("password"));
  BEN_TRACE_LINE(15);
  auto is_txt = (ctl.prompt.kind == ben::String("text"));
  BEN_TRACE_LINE(16);
  auto is_google_pwd = (is_pwd && ben::contains_any(title.to_lower(), ben::String("google")));
  BEN_TRACE_LINE(18);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(title, static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Icon(ben::String("window-close-symbolic|window-close"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), th.fg_muted, ben::String("sheet:close")))), ui__WrapLabel(msg, static_cast<int64_t>(12LL), false, th.fg_muted));
  BEN_TRACE_LINE(26);
  if ((is_google_pwd && ctl.cfg.latch_ready)) {
    auto latch_card = ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(34LL)), ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(115LL)), ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Icon(ben::String("system-lock-screen|object-locked"), static_cast<int64_t>(18LL), static_cast<int64_t>(18LL), th.accent, ben::String("")), ui__Label(ben::String("Get Google Password from Latch"), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")))), ui__WrapLabel(ben::String("Auto-Type Password unlocks Latch and types your Google password here, or open Latch and copy it."), static_cast<int64_t>(12LL), false, th.fg_muted), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Open Latch"), static_cast<int64_t>(106LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:open_latch")), ui__Button(ben::String("Auto-Type Password"), static_cast<int64_t>(148LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:autotype"))))));
    kids.push_back(ben::move(latch_card));
  }
  BEN_TRACE_LINE(40);
  if ((is_pwd || is_txt)) {
    auto shown_val = ctl.prompt_input;
    if ((is_pwd && (!ctl.prompt.reveal_secret))) {
      auto masked = ben::String("");
      int64_t i = static_cast<int64_t>(0LL);
      while ((i < __ben_field_or_len(ctl.prompt_input))) {
        masked += ben::String("•");
        i += static_cast<int64_t>(1LL);
      }
      shown_val = ben::move(masked);
    }
    auto ph = ben::String("Enter value…");
    if (is_pwd) {
      ph = ben::String("Paste or enter password (never stored)");
    }
    auto rev_lbl = ben::String("Show");
    if (ctl.prompt.reveal_secret) {
      rev_lbl = ben::String("Hide");
    }
    ben::Array<El> row_inp = [&]() { auto _v0 = ui__TextField(shown_val, ph, (ctl.focused_field == ben::String("prompt_input")), static_cast<int64_t>(310LL), ben::String("focus:prompt_input"), ben::String(""), static_cast<int64_t>(0LL)); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
    if (is_pwd) {
      row_inp.push_back(ui__Button(rev_lbl, static_cast<int64_t>(62LL), static_cast<int64_t>(28LL), static_cast<int64_t>(8LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:reveal")));
      row_inp.push_back(ui__Button(ben::String("Paste"), static_cast<int64_t>(64LL), static_cast<int64_t>(28LL), static_cast<int64_t>(8LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:paste")));
    }
    kids.push_back(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), row_inp));
  }
  BEN_TRACE_LINE(63);
  ben::Array<El> act_row = ben::make_arr_or_tup(ui__Button(ben::String("Stop Run"), static_cast<int64_t>(94LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(220LL)), true, ui__rgb(static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)), ben::String("action:stop_run")), ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(67);
  if ((ctl.prompt.kind == ben::String("yes_no"))) {
    act_row.push_back(ui__Button(ben::String("No"), static_cast<int64_t>(68LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:no")));
    act_row.push_back(ui__Button(ben::String("Yes"), static_cast<int64_t>(68LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:yes")));
  } else {
    if ((ctl.prompt.kind == ben::String("enter"))) {
      act_row.push_back(ui__Button(ben::String("Continue"), static_cast<int64_t>(96LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:continue")));
    } else {
      act_row.push_back(ui__Button(ben::String("Submit"), static_cast<int64_t>(90LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, (!ctl.prompt_input.empty()), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("prompt:submit")));
    }
  }
  BEN_TRACE_LINE(75);
  kids.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(76);
  kids.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), act_row));
  BEN_TRACE_LINE(78);
  return ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(12LL), static_cast<int64_t>(500LL), static_cast<int64_t>(320LL), static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), th.glass_bg, th.glass_border, ben::String(""), kids);
}

