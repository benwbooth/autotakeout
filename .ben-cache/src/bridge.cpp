#include "ben_common.hpp"

void bridge___load_snapshots(AutotakeoutController& ctl) {
  BEN_TRACE_FN("bridge___load_snapshots", "src/bridge.ben", 13);
  BEN_TRACE_LINE(14);
  if (ctl.cairn.effective_repo_id.empty()) {
    controller__set_toast(ctl, ben::String("No Cairn repository linked yet"), true);
    return;
  }
  BEN_TRACE_LINE(17);
  auto res = cairn__fetch_snapshots(ctl.cairn.effective_repo_id, ctl.show_all_tags);
  BEN_TRACE_LINE(18);
  if ((!static_cast<bool>(res))) {
    controller__set_toast(ctl, ben::String("Failed to load snapshots from Cairn"), true);
    return;
  }
  BEN_TRACE_LINE(21);
  ctl.snapshots = res.unwrap_or({});
  BEN_TRACE_LINE(22);
  controller__set_toast(ctl, (ben::String("Loaded ") + ben::to_str(__ben_field_or_len(ctl.snapshots)) + ben::String(" snapshot(s)")), false);
}

void bridge___save_config_and_settings(AutotakeoutController& ctl) {
  BEN_TRACE_FN("bridge___save_config_and_settings", "src/bridge.ben", 24);
  BEN_TRACE_LINE(25);
  ben::Array<ben::String> prods;
  BEN_TRACE_LINE(26);
  if (ctl.prod_photos) {
    prods.push_back(ben::String("Google Photos"));
  }
  BEN_TRACE_LINE(28);
  if (ctl.prod_mail) {
    prods.push_back(ben::String("Mail"));
  }
  BEN_TRACE_LINE(30);
  if (ctl.prod_drive) {
    prods.push_back(ben::String("Drive"));
  }
  BEN_TRACE_LINE(32);
  if (prods.empty()) {
    controller__set_toast(ctl, ben::String("Select at least one Google Takeout product"), true);
    return;
  }
  BEN_TRACE_LINE(36);
  ctl.cfg.products = ben::move(prods);
  BEN_TRACE_LINE(37);
  ctl.cfg.credentials = ctl.cfg_credentials.trim();
  BEN_TRACE_LINE(38);
  ctl.cfg.browser = ctl.cfg_browser.trim();
  BEN_TRACE_LINE(39);
  ctl.cfg.profile = ctl.cfg_profile.trim();
  BEN_TRACE_LINE(40);
  if ((!ctl.cfg_raw.trim().empty())) {
    ctl.cfg.raw_dir = ctl.cfg_raw.trim();
  } else {
    ctl.cfg.raw_dir = ben::String("data/raw");
  }
  BEN_TRACE_LINE(44);
  if ((!ctl.cfg_merged.trim().empty())) {
    ctl.cfg.merged_dir = ctl.cfg_merged.trim();
  } else {
    ctl.cfg.merged_dir = ben::String("data/merged");
  }
  BEN_TRACE_LINE(48);
  ctl.cfg.b2_bucket = ctl.cfg_b2_bucket.trim();
  BEN_TRACE_LINE(49);
  if ((!ctl.cfg_b2_prefix.trim().empty())) {
    ctl.cfg.b2_prefix = ctl.cfg_b2_prefix.trim();
  } else {
    ctl.cfg.b2_prefix = ben::String("autotakeout-restic");
  }
  BEN_TRACE_LINE(53);
  ctl.cfg.restic_repo = ctl.cfg_restic_repo.trim();
  BEN_TRACE_LINE(54);
  ctl.cfg.restic_password_file = ctl.cfg_restic_pw.trim();
  BEN_TRACE_LINE(56);
  auto r1 = config__save_takeout_config(ctl.cfg);
  BEN_TRACE_LINE(57);
  if ((!static_cast<bool>(r1))) {
    controller__set_toast(ctl, ben::String("Failed to save config.json"), true);
    return;
  }
  BEN_TRACE_LINE(61);
  ctl.settings.create_export = ctl.cfg_create_export;
  BEN_TRACE_LINE(62);
  ctl.settings.poll_seconds = string__parse_i64(ctl.cfg_poll, static_cast<int64_t>(300LL));
  BEN_TRACE_LINE(63);
  ctl.settings.downloader = ctl.cfg_downloader;
  BEN_TRACE_LINE(64);
  ctl.settings.restic_enabled = ctl.cfg_restic_enabled;
  BEN_TRACE_LINE(65);
  if (ctl.cfg_backend_cairn) {
    ctl.settings.backup_backend = ben::String("cairn");
  } else {
    ctl.settings.backup_backend = ben::String("direct");
  }
  BEN_TRACE_LINE(69);
  ctl.settings.cairn_repo_id = ctl.cfg_cairn_repo_id;
  BEN_TRACE_LINE(70);
  ctl.settings.verify_restic = ctl.cfg_verify_restic;
  BEN_TRACE_LINE(71);
  ctl.settings.restic_full_check = ctl.cfg_full_check;
  BEN_TRACE_LINE(72);
  if ((!ctl.cfg_subset.trim().empty())) {
    ctl.settings.restic_check_subset = ctl.cfg_subset.trim();
  } else {
    ctl.settings.restic_check_subset = ben::String("1%");
  }
  BEN_TRACE_LINE(76);
  ctl.settings.restic_sample_count = string__parse_i64(ctl.cfg_samples, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(78);
  auto r2 = config__save_gui_settings(ctl.settings);
  BEN_TRACE_LINE(79);
  if ((!static_cast<bool>(r2))) {
    controller__set_toast(ctl, ben::String("Failed to save gui.json"), true);
    return;
  }
  BEN_TRACE_LINE(82);
  controller__refresh_state(ctl);
  BEN_TRACE_LINE(83);
  controller__set_toast(ctl, ben::String("Configuration saved"), false);
}

void bridge___save_reminder_settings(AutotakeoutController& ctl) {
  BEN_TRACE_FN("bridge___save_reminder_settings", "src/bridge.ben", 85);
  BEN_TRACE_LINE(86);
  ctl.settings.reminder_enabled = ctl.rem_enabled;
  BEN_TRACE_LINE(87);
  ctl.settings.reminder_interval_days = string__parse_i64(ctl.rem_interval, static_cast<int64_t>(30LL));
  BEN_TRACE_LINE(88);
  if ((!ctl.rem_time.trim().empty())) {
    ctl.settings.reminder_time = ctl.rem_time.trim();
  } else {
    ctl.settings.reminder_time = ben::String("10:00");
  }
  BEN_TRACE_LINE(92);
  ctl.settings.auto_sync_timer = ctl.rem_auto_sync;
  BEN_TRACE_LINE(93);
  auto r = config__save_gui_settings(ctl.settings);
  BEN_TRACE_LINE(94);
  if ((!static_cast<bool>(r))) {
    controller__set_toast(ctl, ben::String("Failed to save reminder settings"), true);
    return;
  }
  BEN_TRACE_LINE(97);
  if (ctl.settings.auto_sync_timer) {
    (void)(reminder__sync_timer(ctl.settings));
  }
  BEN_TRACE_LINE(99);
  controller__refresh_state(ctl);
  BEN_TRACE_LINE(100);
  if (ctl.settings.reminder_enabled) {
    controller__set_toast(ctl, ben::String("Monthly reminder saved & timer synced"), false);
  } else {
    controller__set_toast(ctl, ben::String("Monthly reminder paused"), false);
  }
}

void bridge___cycle_downloader(AutotakeoutController& ctl) {
  BEN_TRACE_FN("bridge___cycle_downloader", "src/bridge.ben", 105);
  BEN_TRACE_LINE(106);
  if ((ctl.cfg_downloader == ben::String("auto"))) {
    ctl.cfg_downloader = ben::String("browser");
  } else {
    if ((ctl.cfg_downloader == ben::String("browser"))) {
      ctl.cfg_downloader = ben::String("aria2c");
    } else {
      if ((ctl.cfg_downloader == ben::String("aria2c"))) {
        ctl.cfg_downloader = ben::String("curl");
      } else {
        ctl.cfg_downloader = ben::String("auto");
      }
    }
  }
}

void bridge___cycle_cairn_repo(AutotakeoutController& ctl) {
  BEN_TRACE_FN("bridge___cycle_cairn_repo", "src/bridge.ben", 115);
  BEN_TRACE_LINE(116);
  auto repos = ctl.cairn.repos;
  BEN_TRACE_LINE(117);
  if (repos.empty()) {
    return;
  }
  BEN_TRACE_LINE(119);
  int64_t cur_idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(120);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(121);
  while ((i < __ben_field_or_len(repos))) {
    if ((repos[i].id == ctl.cfg_cairn_repo_id)) {
      cur_idx = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(126);
  auto next_idx = ((cur_idx + static_cast<int64_t>(1LL)) % __ben_field_or_len(repos));
  BEN_TRACE_LINE(127);
  ctl.cfg_cairn_repo_id = repos[next_idx].id;
}

void bridge__autotakeout_bridge_dispatch(AutotakeoutController& ctl, const ben::String& act) {
  BEN_TRACE_FN("bridge__autotakeout_bridge_dispatch", "src/bridge.ben", 129);
  BEN_TRACE_LINE(130);
  if (act.empty()) {
    return;
  }
  BEN_TRACE_LINE(134);
  if ((act == ben::String("window:close"))) {
    ctl.should_quit = true;
    return;
  }
  BEN_TRACE_LINE(137);
  if ((act == ben::String("window:minimize"))) {
    ui__window_minimize();
    return;
  }
  BEN_TRACE_LINE(140);
  if ((act == ben::String("window:maximize"))) {
    ui__window_toggle_maximize();
    return;
  }
  BEN_TRACE_LINE(143);
  if ((act == ben::String("window:drag"))) {
    ui__window_start_move();
    return;
  }
  BEN_TRACE_LINE(148);
  if ((act == ben::String("menu:toggle_app"))) {
    if ((ctl.open_menu == ben::String("app"))) {
      ctl.open_menu = ben::String("");
    } else {
      ctl.open_menu = ben::String("app");
    }
    return;
  }
  BEN_TRACE_LINE(154);
  if ((act == ben::String("menu:close"))) {
    ctl.open_menu = ben::String("");
    return;
  }
  BEN_TRACE_LINE(157);
  if ((act == ben::String("toast:dismiss"))) {
    ctl.toast_msg = ben::String("");
    return;
  }
  BEN_TRACE_LINE(160);
  if ((act == ben::String("sheet:close"))) {
    ctl.active_sheet = ben::String("");
    ctl.focused_field = ben::String("");
    return;
  }
  BEN_TRACE_LINE(164);
  if ((act == ben::String("sheet:open:run_options"))) {
    ctl.open_menu = ben::String("");
    ctl.run_opts = runner__default_run_options();
    ctl.active_sheet = ben::String("run_options");
    return;
  }
  BEN_TRACE_LINE(169);
  if ((act == ben::String("sheet:open:settings"))) {
    ctl.open_menu = ben::String("");
    controller__sync_forms_from_state(ctl);
    ctl.active_sheet = ben::String("settings");
    return;
  }
  BEN_TRACE_LINE(174);
  if ((act == ben::String("sheet:open:b2_secrets"))) {
    ctl.open_menu = ben::String("");
    ctl.b2_key_id = ben::String("");
    ctl.b2_key = ben::String("");
    ctl.active_sheet = ben::String("b2_secrets");
    ctl.focused_field = ben::String("b2_key_id");
    return;
  }
  BEN_TRACE_LINE(181);
  if ((act == ben::String("sheet:open:prune"))) {
    ctl.open_menu = ben::String("");
    ctl.prune_keep = ben::String("1");
    ctl.active_sheet = ben::String("prune");
    ctl.focused_field = ben::String("prune_keep");
    return;
  }
  BEN_TRACE_LINE(189);
  if ((act == ben::String("sidebar:toggle"))) {
    ctl.open_menu = ben::String("");
    ctl.sidebar_open = (!ctl.sidebar_open);
    return;
  }
  BEN_TRACE_LINE(193);
  if (ben::str_starts_with(act, ben::String("nav:"))) {
    ctl.open_menu = ben::String("");
    ctl.active_page = ben::ben_slice(act, static_cast<int64_t>(4LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(199);
  if (ben::str_starts_with(act, ben::String("focus:"))) {
    ctl.focused_field = ben::ben_slice(act, static_cast<int64_t>(6LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(204);
  if ((act == ben::String("action:refresh"))) {
    ctl.open_menu = ben::String("");
    controller__refresh_state(ctl);
    controller__set_toast(ctl, ben::String("Status refreshed"), false);
    return;
  }
  BEN_TRACE_LINE(209);
  if ((act == ben::String("action:about"))) {
    ctl.open_menu = ben::String("");
    controller__set_toast(ctl, ben::String("Autotakeout — Google Takeout & restic backup GUI for Hearth"), false);
    return;
  }
  BEN_TRACE_LINE(213);
  if ((act == ben::String("action:custom_run"))) {
    ctl.open_menu = ben::String("");
    ctl.run_opts = runner__default_run_options();
    ctl.active_sheet = ben::String("run_options");
    return;
  }
  BEN_TRACE_LINE(218);
  if ((act == ben::String("action:start_run"))) {
    ctl.open_menu = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_takeout(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg, ctl.settings, ctl.cairn, runner__default_run_options());
    controller__set_toast(ctl, ben::String("Started Google Takeout run"), false);
    return;
  }
  BEN_TRACE_LINE(224);
  if ((act == ben::String("action:stop_run"))) {
    ctl.open_menu = ben::String("");
    ctl.confirm_title = (ben::String("Stop ") + ben::to_str(ctl.runner.label) + ben::String("?"));
    ctl.confirm_msg = ben::String("Autotakeout stops now and won't continue by itself. Archives already downloaded are kept.");
    ctl.confirm_ok_label = ben::String("Stop Run");
    ctl.confirm_action = ben::String("confirm:stop_run");
    ctl.active_sheet = ben::String("confirm");
    return;
  }
  BEN_TRACE_LINE(232);
  if ((act == ben::String("confirm:stop_run"))) {
    ctl.active_sheet = ben::String("");
    runner__stop_run(ctl.runner);
    controller__set_toast(ctl, ben::String("Stopped current run"), false);
    return;
  }
  BEN_TRACE_LINE(237);
  if ((act == ben::String("action:check_gmail"))) {
    ctl.open_menu = ben::String("");
    runner__check_gmail_now(ctl.runner);
    controller__set_toast(ctl, ben::String("Checking Gmail now…"), false);
    return;
  }
  BEN_TRACE_LINE(242);
  if ((act == ben::String("action:backup"))) {
    ctl.open_menu = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_backup(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg, ctl.settings, ctl.cairn);
    controller__set_toast(ctl, ben::String("Started backup"), false);
    return;
  }
  BEN_TRACE_LINE(248);
  if ((act == ben::String("action:verify"))) {
    ctl.open_menu = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_verify(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg, ctl.settings, ctl.cairn, false);
    controller__set_toast(ctl, ben::String("Verifying restic backup…"), false);
    return;
  }
  BEN_TRACE_LINE(254);
  if ((act == ben::String("action:extract"))) {
    ctl.open_menu = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_extract(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg);
    controller__set_toast(ctl, ben::String("Extracting raw Takeout archives…"), false);
    return;
  }
  BEN_TRACE_LINE(260);
  if ((act == ben::String("action:login"))) {
    ctl.open_menu = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_login(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg);
    controller__set_toast(ctl, ben::String("Opening Google login…"), false);
    return;
  }
  BEN_TRACE_LINE(266);
  if ((act == ben::String("action:open_cairn"))) {
    ctl.open_menu = ben::String("");
    auto page = ben::String("");
    auto tid = ben::String("");
    if ((!ctl.cairn.effective_plan_id.empty())) {
      page = ben::String("plan");
      tid = ctl.cairn.effective_plan_id;
    } else {
      if ((!ctl.cairn.effective_repo_id.empty())) {
        page = ben::String("repo");
        tid = ctl.cairn.effective_repo_id;
      }
    }
    auto r = cairn__open_cairn(page, tid);
    if ((!static_cast<bool>(r))) {
      controller__set_toast(ctl, ben::String("Cairn was not found on PATH (~/.local/bin/cairn)"), true);
    }
    return;
  }
  BEN_TRACE_LINE(280);
  if ((act == ben::String("action:link_plan"))) {
    auto merged_p = config__resolve_path(ctl.cfg.script_dir, ctl.cfg.merged_dir);
    auto rid = ctl.cfg_cairn_repo_id;
    if (rid.empty()) {
      rid = ctl.cairn.effective_repo_id;
    }
    auto r = cairn__ensure_takeout_plan(rid, merged_p);
    if ((!static_cast<bool>(r))) {
      controller__set_toast(ctl, ben::String("Failed to create Google Takeout plan in Cairn"), true);
    } else {
      controller__refresh_state(ctl);
      controller__set_toast(ctl, ben::String("Linked Google Takeout plan in Cairn"), false);
    }
    return;
  }
  BEN_TRACE_LINE(292);
  if ((act == ben::String("action:mount"))) {
    ctl.open_menu = ben::String("");
    if (ctl.runner.mount_active) {
      runner__unmount_snapshot(ctl.runner);
      controller__set_toast(ctl, ben::String("Unmounted snapshot"), false);
    } else {
      runner__mount_snapshot(ctl.runner, ctl.selected_snap_id);
      controller__set_toast(ctl, ben::String("Mounted snapshot"), false);
    }
    return;
  }
  BEN_TRACE_LINE(301);
  if ((act == ben::String("action:unmount"))) {
    runner__unmount_snapshot(ctl.runner);
    controller__set_toast(ctl, ben::String("Unmounted snapshot"), false);
    return;
  }
  BEN_TRACE_LINE(305);
  if ((act == ben::String("action:open_latch"))) {
    ctl.open_menu = ben::String("");
    auto r = desktop__open_latch(ben::String(""), false);
    if ((!static_cast<bool>(r))) {
      controller__set_toast(ctl, ben::String("Latch was not found on PATH (~/.local/bin/latch)"), true);
    }
    return;
  }
  BEN_TRACE_LINE(311);
  if ((act == ben::String("action:open_merged"))) {
    desktop__open_path(config__resolve_path(ctl.cfg.script_dir, ctl.cfg.merged_dir));
    return;
  }
  BEN_TRACE_LINE(314);
  if ((act == ben::String("action:open_raw"))) {
    desktop__open_path(config__resolve_path(ctl.cfg.script_dir, ctl.cfg.raw_dir));
    return;
  }
  BEN_TRACE_LINE(319);
  if ((act == ben::String("log:toggle_autoscroll"))) {
    ctl.auto_scroll = (!ctl.auto_scroll);
    return;
  }
  BEN_TRACE_LINE(322);
  if ((act == ben::String("log:copy"))) {
    desktop__copy_text(ctl.runner.last_log);
    controller__set_toast(ctl, ben::String("Copied log to clipboard"), false);
    return;
  }
  BEN_TRACE_LINE(326);
  if ((act == ben::String("log:clear"))) {
    runner__clear_log(ctl.runner);
    return;
  }
  BEN_TRACE_LINE(331);
  if ((act == ben::String("snap:toggle_all"))) {
    ctl.show_all_tags = (!ctl.show_all_tags);
    bridge___load_snapshots(ctl);
    return;
  }
  BEN_TRACE_LINE(335);
  if ((act == ben::String("snap:refresh"))) {
    bridge___load_snapshots(ctl);
    return;
  }
  BEN_TRACE_LINE(338);
  if (ben::str_starts_with(act, ben::String("snap:select:"))) {
    ctl.selected_snap_id = ben::ben_slice(act, static_cast<int64_t>(12LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(341);
  if (ben::str_starts_with(act, ben::String("snap:mount:"))) {
    auto sid = ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size()));
    runner__mount_snapshot(ctl.runner, sid);
    controller__set_toast(ctl, (ben::String("Mounted snapshot ") + ben::to_str(sid)), false);
    return;
  }
  BEN_TRACE_LINE(346);
  if ((act == ben::String("snap:prune_dry"))) {
    auto k = string__parse_i64(ctl.prune_keep, static_cast<int64_t>(1LL));
    ctl.active_sheet = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_prune(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg, ctl.cairn, k, true);
    controller__set_toast(ctl, ben::String("Running prune dry-run preview…"), false);
    return;
  }
  BEN_TRACE_LINE(353);
  if ((act == ben::String("snap:prune_now"))) {
    auto k = string__parse_i64(ctl.prune_keep, static_cast<int64_t>(1LL));
    ctl.confirm_title = ben::String("Permanently Prune Old Snapshots?");
    ctl.confirm_msg = (ben::String("Keeps the latest ") + ben::to_str(k) + ben::String(" snapshot(s) and permanently deletes older snapshots from the repository."));
    ctl.confirm_ok_label = ben::String("Prune Permanently");
    ctl.confirm_action = ben::String("snap:prune_confirm");
    ctl.active_sheet = ben::String("confirm");
    return;
  }
  BEN_TRACE_LINE(361);
  if ((act == ben::String("snap:prune_confirm"))) {
    auto k = string__parse_i64(ctl.prune_keep, static_cast<int64_t>(1LL));
    ctl.active_sheet = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_prune(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg, ctl.cairn, k, false);
    controller__set_toast(ctl, ben::String("Pruning older restic snapshots…"), false);
    return;
  }
  BEN_TRACE_LINE(370);
  if ((act == ben::String("rem:test_notif"))) {
    (void)(reminder__run_remind_check(true));
    controller__set_toast(ctl, ben::String("Sent test reminder notification"), false);
    return;
  }
  BEN_TRACE_LINE(374);
  if ((act == ben::String("rem:sync_timer"))) {
    auto r = reminder__sync_timer(ctl.settings);
    controller__refresh_state(ctl);
    if ((!static_cast<bool>(r))) {
      controller__set_toast(ctl, ben::String("Failed to sync systemd reminder timer"), true);
    } else {
      controller__set_toast(ctl, ben::String("Synced monthly reminder timer"), false);
    }
    return;
  }
  BEN_TRACE_LINE(382);
  if ((act == ben::String("rem:snooze:3"))) {
    (void)(reminder__snooze(static_cast<int64_t>(3LL)));
    controller__refresh_state(ctl);
    controller__set_toast(ctl, ben::String("Snoozed reminder for 3 days"), false);
    return;
  }
  BEN_TRACE_LINE(387);
  if ((act == ben::String("rem:snooze:7"))) {
    (void)(reminder__snooze(static_cast<int64_t>(7LL)));
    controller__refresh_state(ctl);
    controller__set_toast(ctl, ben::String("Snoozed reminder for 7 days"), false);
    return;
  }
  BEN_TRACE_LINE(392);
  if ((act == ben::String("rem:clear_snooze"))) {
    (void)(reminder__clear_snooze());
    controller__refresh_state(ctl);
    controller__set_toast(ctl, ben::String("Snooze cleared"), false);
    return;
  }
  BEN_TRACE_LINE(397);
  if ((act == ben::String("rem:toggle_enabled"))) {
    ctl.rem_enabled = (!ctl.rem_enabled);
    return;
  }
  BEN_TRACE_LINE(400);
  if ((act == ben::String("rem:toggle_autosync"))) {
    ctl.rem_auto_sync = (!ctl.rem_auto_sync);
    return;
  }
  BEN_TRACE_LINE(403);
  if (ben::str_starts_with(act, ben::String("rem:interval:"))) {
    ctl.rem_interval = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(406);
  if ((act == ben::String("rem:save"))) {
    bridge___save_reminder_settings(ctl);
    return;
  }
  BEN_TRACE_LINE(409);
  if ((act == ben::String("rem:inspect_timer"))) {
    ctl.unit_preview_title = (ben::String("autotakeout-reminder.timer (") + ben::to_str(ctl.reminder.timer_file) + ben::String(")"));
    auto txt = ben::or_else(ben::fs_read(ctl.reminder.timer_file), ben::String(""));
    if (txt.empty()) {
      txt = reminder__render_timer(ctl.rem_time);
    }
    ctl.unit_preview = ben::move(txt);
    return;
  }
  BEN_TRACE_LINE(416);
  if ((act == ben::String("rem:inspect_service"))) {
    ctl.unit_preview_title = (ben::String("autotakeout-reminder.service (") + ben::to_str(ctl.reminder.service_file) + ben::String(")"));
    auto txt = ben::or_else(ben::fs_read(ctl.reminder.service_file), ben::String(""));
    if (txt.empty()) {
      txt = reminder__render_service(reminder__binary_path());
    }
    ctl.unit_preview = ben::move(txt);
    return;
  }
  BEN_TRACE_LINE(425);
  if ((act == ben::String("cfg:toggle_photos"))) {
    ctl.prod_photos = (!ctl.prod_photos);
    return;
  }
  BEN_TRACE_LINE(428);
  if ((act == ben::String("cfg:toggle_mail"))) {
    ctl.prod_mail = (!ctl.prod_mail);
    return;
  }
  BEN_TRACE_LINE(431);
  if ((act == ben::String("cfg:toggle_drive"))) {
    ctl.prod_drive = (!ctl.prod_drive);
    return;
  }
  BEN_TRACE_LINE(434);
  if ((act == ben::String("cfg:toggle_create_export"))) {
    ctl.cfg_create_export = (!ctl.cfg_create_export);
    return;
  }
  BEN_TRACE_LINE(437);
  if ((act == ben::String("cfg:toggle_restic"))) {
    ctl.cfg_restic_enabled = (!ctl.cfg_restic_enabled);
    return;
  }
  BEN_TRACE_LINE(440);
  if ((act == ben::String("cfg:toggle_verify"))) {
    ctl.cfg_verify_restic = (!ctl.cfg_verify_restic);
    return;
  }
  BEN_TRACE_LINE(443);
  if ((act == ben::String("cfg:toggle_full_check"))) {
    ctl.cfg_full_check = (!ctl.cfg_full_check);
    return;
  }
  BEN_TRACE_LINE(446);
  if ((act == ben::String("cfg:backend:cairn"))) {
    ctl.cfg_backend_cairn = true;
    return;
  }
  BEN_TRACE_LINE(449);
  if ((act == ben::String("cfg:backend:direct"))) {
    ctl.cfg_backend_cairn = false;
    return;
  }
  BEN_TRACE_LINE(452);
  if ((act == ben::String("cfg:dl_cycle"))) {
    bridge___cycle_downloader(ctl);
    return;
  }
  BEN_TRACE_LINE(455);
  if ((act == ben::String("cfg:cairn_repo_cycle"))) {
    bridge___cycle_cairn_repo(ctl);
    return;
  }
  BEN_TRACE_LINE(458);
  if (ben::str_starts_with(act, ben::String("cfg:pick_cred:"))) {
    ctl.cfg_credentials = ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(461);
  if ((act == ben::String("cfg:browse:credentials"))) {
    auto p = desktop__choose_path(ctl.cfg_credentials, false, ben::String("Choose Gmail OAuth Client Secret JSON"));
    if ((!p.empty())) {
      ctl.cfg_credentials = ben::move(p);
    }
    return;
  }
  BEN_TRACE_LINE(466);
  if ((act == ben::String("cfg:browse:browser"))) {
    auto p = desktop__choose_path(ctl.cfg_browser, false, ben::String("Choose Browser Executable"));
    if ((!p.empty())) {
      ctl.cfg_browser = ben::move(p);
    }
    return;
  }
  BEN_TRACE_LINE(471);
  if ((act == ben::String("cfg:browse:profile"))) {
    auto p = desktop__choose_path(ctl.cfg_profile, true, ben::String("Choose Browser Profile Directory"));
    if ((!p.empty())) {
      ctl.cfg_profile = ben::move(p);
    }
    return;
  }
  BEN_TRACE_LINE(476);
  if ((act == ben::String("cfg:browse:raw"))) {
    auto p = desktop__choose_path(ctl.cfg_raw, true, ben::String("Choose Raw Archives Directory"));
    if ((!p.empty())) {
      ctl.cfg_raw = ben::move(p);
    }
    return;
  }
  BEN_TRACE_LINE(481);
  if ((act == ben::String("cfg:browse:merged"))) {
    auto p = desktop__choose_path(ctl.cfg_merged, true, ben::String("Choose Merged Output Directory"));
    if ((!p.empty())) {
      ctl.cfg_merged = ben::move(p);
    }
    return;
  }
  BEN_TRACE_LINE(486);
  if ((act == ben::String("cfg:browse:restic_pw"))) {
    auto p = desktop__choose_path(ctl.cfg_restic_pw, false, ben::String("Choose Restic Password File"));
    if ((!p.empty())) {
      ctl.cfg_restic_pw = ben::move(p);
    }
    return;
  }
  BEN_TRACE_LINE(491);
  if ((act == ben::String("cfg:save"))) {
    bridge___save_config_and_settings(ctl);
    return;
  }
  BEN_TRACE_LINE(494);
  if ((act == ben::String("cfg:reload"))) {
    controller__refresh_state(ctl);
    controller__set_toast(ctl, ben::String("Configuration reloaded"), false);
    return;
  }
  BEN_TRACE_LINE(500);
  if ((act == ben::String("runopt:new_export"))) {
    ctl.run_opts.new_export = (!ctl.run_opts.new_export);
    return;
  }
  BEN_TRACE_LINE(503);
  if ((act == ben::String("runopt:force_login"))) {
    ctl.run_opts.force_login = (!ctl.run_opts.force_login);
    return;
  }
  BEN_TRACE_LINE(506);
  if ((act == ben::String("runopt:force_clean_raw"))) {
    ctl.run_opts.force_clean_raw = (!ctl.run_opts.force_clean_raw);
    return;
  }
  BEN_TRACE_LINE(509);
  if ((act == ben::String("runopt:skip_extract"))) {
    ctl.run_opts.skip_extract = (!ctl.run_opts.skip_extract);
    return;
  }
  BEN_TRACE_LINE(512);
  if ((act == ben::String("runopt:skip_restic"))) {
    ctl.run_opts.skip_restic = (!ctl.run_opts.skip_restic);
    return;
  }
  BEN_TRACE_LINE(515);
  if ((act == ben::String("runopt:start"))) {
    ctl.active_sheet = ben::String("");
    ctl.active_page = ben::String("log");
    runner__start_takeout(ctl.runner, ctl.runner_ch, ctl.runner_pending, ctl.cfg, ctl.settings, ctl.cairn, ctl.run_opts);
    controller__set_toast(ctl, ben::String("Started custom Google Takeout run"), false);
    return;
  }
  BEN_TRACE_LINE(523);
  if ((act == ben::String("b2:save"))) {
    auto r = config__save_b2_credentials(ctl.b2_key_id, ctl.b2_key);
    if ((!static_cast<bool>(r))) {
      controller__set_toast(ctl, ben::String("Both B2 Key ID and Application Key are required"), true);
    } else {
      ctl.b2_key_id = ben::String("");
      ctl.b2_key = ben::String("");
      ctl.active_sheet = ben::String("");
      controller__refresh_state(ctl);
      controller__set_toast(ctl, ben::String("Saved Backblaze B2 credentials"), false);
    }
    return;
  }
  BEN_TRACE_LINE(536);
  if ((act == ben::String("prompt:reveal"))) {
    ctl.prompt.reveal_secret = (!ctl.prompt.reveal_secret);
    return;
  }
  BEN_TRACE_LINE(539);
  if ((act == ben::String("prompt:paste"))) {
    auto clip = desktop__clipboard_text();
    if (clip.empty()) {
      controller__set_toast(ctl, ben::String("Clipboard is empty"), true);
    } else {
      ctl.prompt_input = ben::move(clip);
    }
    return;
  }
  BEN_TRACE_LINE(546);
  if ((act == ben::String("prompt:autotype"))) {
    ctl.focused_field = ben::String("prompt_input");
    (void)(desktop__open_latch(ben::String("google"), true));
    return;
  }
  BEN_TRACE_LINE(550);
  if ((act == ben::String("prompt:submit"))) {
    ctl.prompt.active = false;
    ctl.active_sheet = ben::String("");
    ctl.prompt_input = ben::String("");
    return;
  }
  BEN_TRACE_LINE(555);
  if ((((act == ben::String("prompt:yes")) || (act == ben::String("prompt:no"))) || (act == ben::String("prompt:continue")))) {
    ctl.prompt.active = false;
    ctl.active_sheet = ben::String("");
    return;
  }
  BEN_TRACE_LINE(561);
  if (ben::str_starts_with(act, ben::String("settings:appearance:"))) {
    ctl.set_appearance = ben::ben_slice(act, static_cast<int64_t>(20LL), static_cast<int64_t>(act.size()));
    return;
  }
  BEN_TRACE_LINE(564);
  if ((act == ben::String("settings:close_tray"))) {
    ctl.set_close_tray = (!ctl.set_close_tray);
    return;
  }
  BEN_TRACE_LINE(567);
  if ((act == ben::String("settings:min_tray"))) {
    ctl.set_min_tray = (!ctl.set_min_tray);
    return;
  }
  BEN_TRACE_LINE(570);
  if ((act == ben::String("settings:notif_email"))) {
    ctl.set_notif_email = (!ctl.set_notif_email);
    return;
  }
  BEN_TRACE_LINE(573);
  if ((act == ben::String("settings:notif_attn"))) {
    ctl.set_notif_attn = (!ctl.set_notif_attn);
    return;
  }
  BEN_TRACE_LINE(576);
  if ((act == ben::String("settings:notif_done"))) {
    ctl.set_notif_done = (!ctl.set_notif_done);
    return;
  }
  BEN_TRACE_LINE(579);
  if ((act == ben::String("settings:notif_err"))) {
    ctl.set_notif_err = (!ctl.set_notif_err);
    return;
  }
  BEN_TRACE_LINE(582);
  if ((act == ben::String("settings:save"))) {
    ctl.settings.appearance = ctl.set_appearance;
    ctl.settings.close_to_tray = ctl.set_close_tray;
    ctl.settings.minimize_to_tray = ctl.set_min_tray;
    ctl.settings.notify_email_ready = ctl.set_notif_email;
    ctl.settings.notify_attention = ctl.set_notif_attn;
    ctl.settings.notify_complete = ctl.set_notif_done;
    ctl.settings.notify_error = ctl.set_notif_err;
    (void)(config__save_gui_settings(ctl.settings));
    ctl.active_sheet = ben::String("");
    controller__refresh_state(ctl);
    controller__set_toast(ctl, ben::String("Settings saved"), false);
    return;
  }
}

bool bridge__handle_text_key(AutotakeoutController& ctl, int64_t kc, const ben::String& ch) {
  BEN_TRACE_FN("bridge__handle_text_key", "src/bridge.ben", 596);
  BEN_TRACE_LINE(597);
  auto f = ctl.focused_field;
  BEN_TRACE_LINE(598);
  if (f.empty()) {
    return false;
  }
  BEN_TRACE_LINE(600);
  if ((f == ben::String("rem_interval"))) {
    ctl.rem_interval = ui__key_edit(ctl.rem_interval, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(603);
  if ((f == ben::String("rem_time"))) {
    ctl.rem_time = ui__key_edit(ctl.rem_time, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(606);
  if ((f == ben::String("cfg_poll"))) {
    ctl.cfg_poll = ui__key_edit(ctl.cfg_poll, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(609);
  if ((f == ben::String("cfg_credentials"))) {
    ctl.cfg_credentials = ui__key_edit(ctl.cfg_credentials, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(612);
  if ((f == ben::String("cfg_browser"))) {
    ctl.cfg_browser = ui__key_edit(ctl.cfg_browser, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(615);
  if ((f == ben::String("cfg_profile"))) {
    ctl.cfg_profile = ui__key_edit(ctl.cfg_profile, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(618);
  if ((f == ben::String("cfg_raw"))) {
    ctl.cfg_raw = ui__key_edit(ctl.cfg_raw, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(621);
  if ((f == ben::String("cfg_merged"))) {
    ctl.cfg_merged = ui__key_edit(ctl.cfg_merged, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(624);
  if ((f == ben::String("cfg_b2_bucket"))) {
    ctl.cfg_b2_bucket = ui__key_edit(ctl.cfg_b2_bucket, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(627);
  if ((f == ben::String("cfg_b2_prefix"))) {
    ctl.cfg_b2_prefix = ui__key_edit(ctl.cfg_b2_prefix, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(630);
  if ((f == ben::String("cfg_restic_repo"))) {
    ctl.cfg_restic_repo = ui__key_edit(ctl.cfg_restic_repo, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(633);
  if ((f == ben::String("cfg_restic_pw"))) {
    ctl.cfg_restic_pw = ui__key_edit(ctl.cfg_restic_pw, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(636);
  if ((f == ben::String("cfg_subset"))) {
    ctl.cfg_subset = ui__key_edit(ctl.cfg_subset, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(639);
  if ((f == ben::String("cfg_samples"))) {
    ctl.cfg_samples = ui__key_edit(ctl.cfg_samples, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(642);
  if ((f == ben::String("b2_key_id"))) {
    ctl.b2_key_id = ui__key_edit(ctl.b2_key_id, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(645);
  if ((f == ben::String("b2_key"))) {
    ctl.b2_key = ui__key_edit(ctl.b2_key, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(648);
  if ((f == ben::String("prune_keep"))) {
    ctl.prune_keep = ui__key_edit(ctl.prune_keep, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(651);
  if ((f == ben::String("prompt_input"))) {
    ctl.prompt_input = ui__key_edit(ctl.prompt_input, kc, ch);
    return true;
  }
  BEN_TRACE_LINE(654);
  return false;
}

