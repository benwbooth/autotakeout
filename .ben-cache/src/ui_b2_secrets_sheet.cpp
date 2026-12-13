#include "ben_common.hpp"

ben::String ui_b2_secrets_sheet___mask(const ben::String& s) {
  BEN_TRACE_FN("ui_b2_secrets_sheet___mask", "src/ui_b2_secrets_sheet.ben", 6);
  BEN_TRACE_LINE(7);
  auto out = ben::String("");
  BEN_TRACE_LINE(8);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(9);
  while ((i < __ben_field_or_len(s))) {
    out += ben::String("•");
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(12);
  return out;
}

El ui_b2_secrets_sheet__qml_b2_secrets_sheet(const AutotakeoutController& ctl, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_b2_secrets_sheet__qml_b2_secrets_sheet", "src/ui_b2_secrets_sheet.ben", 14);
  BEN_TRACE_LINE(15);
  auto b1 = th.card_border;
  BEN_TRACE_LINE(16);
  if ((ctl.focused_field == ben::String("b2_key_id"))) {
    b1 = th.accent;
  }
  BEN_TRACE_LINE(18);
  auto b2 = th.card_border;
  BEN_TRACE_LINE(19);
  if ((ctl.focused_field == ben::String("b2_key"))) {
    b2 = th.accent;
  }
  BEN_TRACE_LINE(22);
  auto can_save = ((!ctl.b2_key_id.trim().empty()) && (!ctl.b2_key.trim().empty()));
  BEN_TRACE_LINE(24);
  ben::Array<El> btn_row;
  BEN_TRACE_LINE(25);
  if (ctl.cfg.latch_ready) {
    btn_row.push_back(ui__Button(ben::String("Open Latch"), static_cast<int64_t>(102LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:open_latch")));
  }
  BEN_TRACE_LINE(27);
  btn_row.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(28);
  btn_row.push_back(ui__Button(ben::String("Cancel"), static_cast<int64_t>(82LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:close")));
  BEN_TRACE_LINE(29);
  btn_row.push_back(ui__Button(ben::String("Save Keys"), static_cast<int64_t>(102LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, can_save, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("b2:save")));
  BEN_TRACE_LINE(31);
  return ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(10LL), static_cast<int64_t>(460LL), static_cast<int64_t>(270LL), static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), th.glass_bg, th.glass_border, ben::String(""), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Backblaze B2 Credentials"), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Icon(ben::String("window-close-symbolic|window-close"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), th.fg_muted, ben::String("sheet:close")))), ui__WrapLabel(ben::String("Stored with 0600 permissions in ~/.local/state/autotakeout/secrets.json for unattended restic backups."), static_cast<int64_t>(12LL), false, th.fg_muted), ui__Label(ben::String("Application Key ID"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ctl.b2_key_id, ben::String("005..."), (ctl.focused_field == ben::String("b2_key_id")), static_cast<int64_t>(416LL), ben::String("focus:b2_key_id"), ben::String(""), static_cast<int64_t>(0LL)), ui__Label(ben::String("Application Key"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")), ui__TextField(ui_b2_secrets_sheet___mask(ctl.b2_key), ben::String("K005..."), (ctl.focused_field == ben::String("b2_key")), static_cast<int64_t>(416LL), ben::String("focus:b2_key"), ben::String(""), static_cast<int64_t>(0LL)), ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), btn_row)));
}

