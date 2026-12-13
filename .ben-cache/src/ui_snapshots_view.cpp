#include "ben_common.hpp"

El ui_snapshots_view__qml_snapshots_view(const AutotakeoutController& ctl, int64_t scroll_y, const AutotakeoutTheme& th) {
  BEN_TRACE_FN("ui_snapshots_view__qml_snapshots_view", "src/ui_snapshots_view.ben", 6);
  BEN_TRACE_LINE(7);
  auto repo_sub = ctl.cfg.restic_repo;
  BEN_TRACE_LINE(8);
  if (ctl.cairn.using_cairn) {
    repo_sub = (ben::String("Cairn · ") + ben::to_str(ctl.cairn.repo_name) + ben::String(" (") + ben::to_str(ctl.cairn.effective_repo_uri) + ben::String(")"));
  } else {
    if (repo_sub.empty()) {
      repo_sub = ben::String("Link a Cairn repository or restic repo in Configuration");
    }
  }
  BEN_TRACE_LINE(13);
  auto refresh_lbl = ben::String("Refresh");
  BEN_TRACE_LINE(14);
  if (ctl.snapshots_loading) {
    refresh_lbl = ben::String("Loading…");
  }
  BEN_TRACE_LINE(17);
  auto hdr = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Restic Snapshots"), static_cast<int64_t>(22LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(repo_sub, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Checkbox(ben::String("All tags"), ctl.show_all_tags, static_cast<int64_t>(0LL), ben::String("snap:toggle_all")), ui__Button(refresh_lbl, static_cast<int64_t>(82LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, (!ctl.snapshots_loading), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("snap:refresh")), ui__Button(ben::String("Prune Old…"), static_cast<int64_t>(112LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, (!ctl.runner.running), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sheet:open:prune")), ui__Button(ben::String("Verify Backup"), static_cast<int64_t>(116LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, (!ctl.runner.running), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:verify"))));
  BEN_TRACE_LINE(28);
  auto mount_dot = ui__rgb(static_cast<int64_t>(130LL), static_cast<int64_t>(132LL), static_cast<int64_t>(138LL));
  BEN_TRACE_LINE(29);
  auto mount_sub = ben::String("Mount snapshot in Files");
  BEN_TRACE_LINE(30);
  auto mount_btn_lbl = ben::String("Mount");
  BEN_TRACE_LINE(31);
  auto mount_btn_bg = ui__rgb(static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(62LL));
  BEN_TRACE_LINE(32);
  if (ctl.runner.mount_active) {
    mount_dot = th.green;
    mount_sub = (ben::String("Mounted: ") + ben::to_str(ctl.runner.mount_snap_id));
    mount_btn_lbl = ben::String("Unmount");
    mount_btn_bg = ui__rgba(static_cast<int64_t>(255LL), static_cast<int64_t>(69LL), static_cast<int64_t>(58LL), static_cast<int64_t>(220LL));
  }
  BEN_TRACE_LINE(38);
  auto mount_card = ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(74LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(9LL), static_cast<int64_t>(9LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), true, false, true, true, mount_dot, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("FUSE Snapshot Mount"), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(mount_sub, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(mount_btn_lbl, static_cast<int64_t>(84LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, true, mount_btn_bg, true, th.fg, ben::String("action:mount")))); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(49);
  auto cairn_dot = ui__rgb(static_cast<int64_t>(130LL), static_cast<int64_t>(132LL), static_cast<int64_t>(138LL));
  BEN_TRACE_LINE(50);
  auto cairn_sub = ben::String("Browse snapshots & restore");
  BEN_TRACE_LINE(51);
  if (ctl.cairn.using_cairn) {
    cairn_dot = th.green;
    cairn_sub = (ben::to_str(ctl.cairn.repo_name) + ben::String(" · ") + ben::to_str(ctl.cairn.plan_name));
  }
  BEN_TRACE_LINE(55);
  ben::Array<El> cairn_row_kids = ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(9LL), static_cast<int64_t>(9LL), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), true, false, true, true, cairn_dot, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("")), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Cairn Backup Manager"), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label(cairn_sub, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))));
  BEN_TRACE_LINE(62);
  if ((ctl.cairn.using_cairn && ctl.cairn.effective_plan_id.empty())) {
    cairn_row_kids.push_back(ui__Button(ben::String("Link Plan"), static_cast<int64_t>(88LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:link_plan")));
  }
  BEN_TRACE_LINE(64);
  cairn_row_kids.push_back(ui__Button(ben::String("Open Cairn"), static_cast<int64_t>(102LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, true, ctl.cairn.available, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("action:open_cairn")));
  BEN_TRACE_LINE(66);
  auto cairn_card = ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(74LL), static_cast<int64_t>(1LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), [&]() { auto _v0 = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(44LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), cairn_row_kids); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(70);
  auto services_row = ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(74LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ben::move(mount_card), ben::move(cairn_card)));
  BEN_TRACE_LINE(72);
  ben::Array<El> list_kids;
  BEN_TRACE_LINE(73);
  if (ctl.snapshots.empty()) {
    list_kids.push_back(ui__Label(ben::String("No snapshots loaded yet."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), th.fg_muted, ben::String("")));
    list_kids.push_back(ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Load Snapshots"), static_cast<int64_t>(136LL), static_cast<int64_t>(28LL), static_cast<int64_t>(12LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("snap:refresh")), ui__Spacer(static_cast<int64_t>(1LL)))));
  } else {
    int64_t si = static_cast<int64_t>(0LL);
    { auto __ben_iter = ctl.snapshots;
    for (const auto& snap : __ben_iter) {
      if ((si > static_cast<int64_t>(0LL))) {
        list_kids.push_back(ui__Divider());
      }
      auto selected = (ctl.selected_snap_id == snap.short_id);
      auto row_bg = ui__rgba(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
      auto has_rbg = false;
      if (selected) {
        row_bg = ui__rgba(static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(40LL));
        has_rbg = true;
      }
      list_kids.push_back(ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(46LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), has_rbg, row_bg, (ben::String("snap:select:") + ben::to_str(snap.short_id)), ben::make_arr_or_tup(ui__Label(snap.short_id, static_cast<int64_t>(13LL), true, true, static_cast<int64_t>(76LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.accent, ben::String("")), ui__Column(static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label((ben::to_str(snap.time) + ben::String(" · ") + ben::to_str(snap.hostname)), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg, ben::String("")), ui__Label((ben::to_str(snap.paths_str) + ben::String(" [") + ben::to_str(snap.tags_str) + ben::String("]")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), th.fg_muted, ben::String("")))), ui__Button(ben::String("Mount"), static_cast<int64_t>(76LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), true, false, (!ctl.runner.mount_active), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("snap:mount:") + ben::to_str(snap.short_id))))));
      si += static_cast<int64_t>(1LL);
    } }
  }
  BEN_TRACE_LINE(101);
  auto snap_card = ui__Card(static_cast<int64_t>(14LL), static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), th.card_bg, th.card_border, ben::String(""), list_kids);
  BEN_TRACE_LINE(103);
  return ui__Scroll(scroll_y, static_cast<int64_t>(22LL), static_cast<int64_t>(14LL), static_cast<int64_t>(1LL), ben::make_arr_or_tup(ben::move(hdr), ben::move(services_row), ben::move(snap_card)));
}

