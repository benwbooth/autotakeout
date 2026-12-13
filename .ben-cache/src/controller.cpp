#include "ben_common.hpp"

void controller__sync_forms_from_state(AutotakeoutController& ctl) {
  BEN_TRACE_FN("controller__sync_forms_from_state", "src/controller.ben", 82);
  BEN_TRACE_LINE(83);
  ctl.rem_enabled = ctl.settings.reminder_enabled;
  BEN_TRACE_LINE(84);
  ctl.rem_interval = ben::to_str(ctl.settings.reminder_interval_days);
  BEN_TRACE_LINE(85);
  ctl.rem_time = ctl.settings.reminder_time;
  BEN_TRACE_LINE(86);
  ctl.rem_auto_sync = ctl.settings.auto_sync_timer;
  BEN_TRACE_LINE(88);
  auto has_p = false;
  BEN_TRACE_LINE(89);
  auto has_m = false;
  BEN_TRACE_LINE(90);
  auto has_d = false;
  BEN_TRACE_LINE(91);
  { auto __ben_iter = ctl.cfg.products;
  for (const auto& p : __ben_iter) {
    if ((p == ben::String("Google Photos"))) {
      has_p = true;
    } else {
      if ((p == ben::String("Mail"))) {
        has_m = true;
      } else {
        if ((p == ben::String("Drive"))) {
          has_d = true;
        }
      }
    }
  } }
  BEN_TRACE_LINE(98);
  ctl.prod_photos = has_p;
  BEN_TRACE_LINE(99);
  ctl.prod_mail = has_m;
  BEN_TRACE_LINE(100);
  ctl.prod_drive = has_d;
  BEN_TRACE_LINE(102);
  ctl.cfg_create_export = ctl.settings.create_export;
  BEN_TRACE_LINE(103);
  ctl.cfg_poll = ben::to_str(ctl.settings.poll_seconds);
  BEN_TRACE_LINE(104);
  ctl.cfg_downloader = ctl.settings.downloader;
  BEN_TRACE_LINE(105);
  ctl.cfg_credentials = ctl.cfg.credentials;
  BEN_TRACE_LINE(106);
  ctl.cfg_browser = ctl.cfg.browser;
  BEN_TRACE_LINE(107);
  ctl.cfg_profile = ctl.cfg.profile;
  BEN_TRACE_LINE(108);
  ctl.cfg_raw = ctl.cfg.raw_dir;
  BEN_TRACE_LINE(109);
  ctl.cfg_merged = ctl.cfg.merged_dir;
  BEN_TRACE_LINE(110);
  ctl.cfg_restic_enabled = ctl.settings.restic_enabled;
  BEN_TRACE_LINE(111);
  ctl.cfg_backend_cairn = (ctl.settings.backup_backend != ben::String("direct"));
  BEN_TRACE_LINE(112);
  auto rid = ctl.settings.cairn_repo_id;
  BEN_TRACE_LINE(113);
  if (rid.empty()) {
    rid = ctl.cairn.effective_repo_id;
  }
  BEN_TRACE_LINE(115);
  ctl.cfg_cairn_repo_id = ben::move(rid);
  BEN_TRACE_LINE(116);
  ctl.cfg_b2_bucket = ctl.cfg.b2_bucket;
  BEN_TRACE_LINE(117);
  ctl.cfg_b2_prefix = ctl.cfg.b2_prefix;
  BEN_TRACE_LINE(118);
  ctl.cfg_restic_repo = ctl.cfg.restic_repo;
  BEN_TRACE_LINE(119);
  ctl.cfg_restic_pw = ctl.cfg.restic_password_file;
  BEN_TRACE_LINE(120);
  ctl.cfg_verify_restic = ctl.settings.verify_restic;
  BEN_TRACE_LINE(121);
  ctl.cfg_full_check = ctl.settings.restic_full_check;
  BEN_TRACE_LINE(122);
  ctl.cfg_subset = ctl.settings.restic_check_subset;
  BEN_TRACE_LINE(123);
  ctl.cfg_samples = ben::to_str(ctl.settings.restic_sample_count);
  BEN_TRACE_LINE(125);
  ctl.set_appearance = ctl.settings.appearance;
  BEN_TRACE_LINE(126);
  ctl.set_close_tray = ctl.settings.close_to_tray;
  BEN_TRACE_LINE(127);
  ctl.set_min_tray = ctl.settings.minimize_to_tray;
  BEN_TRACE_LINE(128);
  ctl.set_notif_email = ctl.settings.notify_email_ready;
  BEN_TRACE_LINE(129);
  ctl.set_notif_attn = ctl.settings.notify_attention;
  BEN_TRACE_LINE(130);
  ctl.set_notif_done = ctl.settings.notify_complete;
  BEN_TRACE_LINE(131);
  ctl.set_notif_err = ctl.settings.notify_error;
}

void controller__refresh_state(AutotakeoutController& ctl) {
  BEN_TRACE_FN("controller__refresh_state", "src/controller.ben", 133);
  BEN_TRACE_LINE(134);
  ctl.cfg = config__autotakeout_load_config();
  BEN_TRACE_LINE(135);
  ctl.settings = config__load_gui_settings();
  BEN_TRACE_LINE(136);
  ctl.cairn = cairn__cairn_detect_with(ctl.cfg, ctl.settings);
  BEN_TRACE_LINE(137);
  ctl.reminder = reminder__reminder_load_with(ctl.cfg, ctl.settings);
  BEN_TRACE_LINE(138);
  controller__sync_forms_from_state(ctl);
}

AutotakeoutController controller__autotakeout_controller_new() {
  BEN_TRACE_FN("controller__autotakeout_controller_new", "src/controller.ben", 140);
  BEN_TRACE_LINE(141);
  auto cfg = config__autotakeout_load_config();
  BEN_TRACE_LINE(142);
  auto settings = config__load_gui_settings();
  BEN_TRACE_LINE(143);
  auto cairn_st = cairn__cairn_detect_with(cfg, settings);
  BEN_TRACE_LINE(144);
  auto rem_st = reminder__reminder_load_with(cfg, settings);
  BEN_TRACE_LINE(145);
  ben::Channel<ben::String> ch;
  BEN_TRACE_LINE(146);
  auto pending = ben::AtomicI64(static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(147);
  auto ctl = AutotakeoutController{cfg, settings, cairn_st, ben::move(rem_st), runner__runner_new(), runner__prompt_empty(), runner__default_run_options(), ben::move(ch), ben::move(pending), {}, false, false, ben::String(""), ben::String("overview"), true, ben::String(""), ben::String(""), ben::String(""), false, true, ben::String(""), false, settings.reminder_enabled, ben::to_str(settings.reminder_interval_days), settings.reminder_time, settings.auto_sync_timer, ben::String(""), ben::String(""), true, true, true, settings.create_export, ben::to_str(settings.poll_seconds), settings.downloader, cfg.credentials, cfg.browser, cfg.profile, cfg.raw_dir, cfg.merged_dir, settings.restic_enabled, true, cairn_st.effective_repo_id, cfg.b2_bucket, cfg.b2_prefix, cfg.restic_repo, cfg.restic_password_file, settings.verify_restic, settings.restic_full_check, settings.restic_check_subset, ben::to_str(settings.restic_sample_count), ben::String(""), ben::String(""), ben::String(""), ben::String("1"), ben::String(""), ben::String(""), ben::String("Confirm"), ben::String(""), settings.appearance, settings.close_to_tray, settings.minimize_to_tray, settings.notify_email_ready, settings.notify_attention, settings.notify_complete, settings.notify_error};
  BEN_TRACE_LINE(214);
  controller__sync_forms_from_state(ctl);
  BEN_TRACE_LINE(215);
  return ctl;
}

void controller__set_toast(AutotakeoutController& ctl, const ben::String& msg, bool is_err) {
  BEN_TRACE_FN("controller__set_toast", "src/controller.ben", 217);
  BEN_TRACE_LINE(218);
  ctl.toast_msg = msg;
  BEN_TRACE_LINE(219);
  ctl.toast_error = is_err;
}

