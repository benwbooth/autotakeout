#include "ben_common.hpp"

ben::String reminder___unit_base() {
  BEN_TRACE_FN("reminder___unit_base", "src/reminder.ben", 33);
  BEN_TRACE_LINE(34);
  return ben::String("autotakeout-reminder");
}

bool reminder___scheduler_disabled() {
  BEN_TRACE_FN("reminder___scheduler_disabled", "src/reminder.ben", 36);
  BEN_TRACE_LINE(37);
  if ((!env__get_env_or(ben::String("AUTOTAKEOUT_NO_SYSTEMCTL"), ben::String("")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(39);
  if ((!env__get_env_or(ben::String("AUTOTAKEOUT_SYSTEMD_DIR"), ben::String("")).empty())) {
    return true;
  }
  BEN_TRACE_LINE(41);
  auto dbus = env__get_env_or(ben::String("DBUS_SESSION_BUS_ADDRESS"), ben::String(""));
  BEN_TRACE_LINE(42);
  return (dbus == ben::String("disabled:"));
}

ben::String reminder__binary_path() {
  BEN_TRACE_FN("reminder__binary_path", "src/reminder.ben", 44);
  BEN_TRACE_LINE(45);
  auto ov = env__get_env_or(ben::String("AUTOTAKEOUT_BIN"), ben::String(""));
  BEN_TRACE_LINE(46);
  if ((!ov.trim().empty())) {
    return ov.trim();
  }
  BEN_TRACE_LINE(48);
  auto args = ben::cli_args();
  BEN_TRACE_LINE(49);
  if (((__ben_field_or_len(args) > static_cast<int64_t>(0LL)) && (!ben::get_idx<0>(args).empty()))) {
    return ben::get_idx<0>(args);
  }
  BEN_TRACE_LINE(51);
  return ben::String("autotakeout");
}

ben::String reminder__service_file_path() {
  BEN_TRACE_FN("reminder__service_file_path", "src/reminder.ben", 53);
  BEN_TRACE_LINE(54);
  return (ben::to_str(config__systemd_user_dir()) + ben::String("/") + ben::to_str(reminder___unit_base()) + ben::String(".service"));
}

ben::String reminder__timer_file_path() {
  BEN_TRACE_FN("reminder__timer_file_path", "src/reminder.ben", 56);
  BEN_TRACE_LINE(57);
  return (ben::to_str(config__systemd_user_dir()) + ben::String("/") + ben::to_str(reminder___unit_base()) + ben::String(".timer"));
}

ben::String reminder___pad2(int64_t n) {
  BEN_TRACE_FN("reminder___pad2", "src/reminder.ben", 59);
  BEN_TRACE_LINE(60);
  if ((n < static_cast<int64_t>(10LL))) {
    return (ben::String("0") + ben::to_str(n));
  }
  BEN_TRACE_LINE(62);
  return ben::to_str(n);
}

ben::String reminder__calendar_expr(const ben::String& reminder_time) {
  BEN_TRACE_FN("reminder__calendar_expr", "src/reminder.ben", 64);
  BEN_TRACE_LINE(65);
  auto parts = ben::str_split(reminder_time.trim(), ben::String(":"));
  BEN_TRACE_LINE(66);
  int64_t h = static_cast<int64_t>(10LL);
  BEN_TRACE_LINE(67);
  int64_t m = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(68);
  if ((__ben_field_or_len(parts) >= static_cast<int64_t>(1LL))) {
    h = string__parse_i64(ben::get_idx<0>(parts), static_cast<int64_t>(10LL));
  }
  BEN_TRACE_LINE(70);
  if ((__ben_field_or_len(parts) >= static_cast<int64_t>(2LL))) {
    m = string__parse_i64(ben::get_idx<1>(parts), static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(72);
  if (((h < static_cast<int64_t>(0LL)) || (h > static_cast<int64_t>(23LL)))) {
    h = static_cast<int64_t>(10LL);
  }
  BEN_TRACE_LINE(74);
  if (((m < static_cast<int64_t>(0LL)) || (m > static_cast<int64_t>(59LL)))) {
    m = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(76);
  return (ben::String("*-*-* ") + ben::to_str(reminder___pad2(h)) + ben::String(":") + ben::to_str(reminder___pad2(m)) + ben::String(":00"));
}

ben::String reminder___quote_exec(const ben::String& s) {
  BEN_TRACE_FN("reminder___quote_exec", "src/reminder.ben", 78);
  BEN_TRACE_LINE(79);
  if (ben::contains_any(s, ben::String(" "))) {
    auto escaped = string__replace(s, ben::make_arr_or_tup(ben::String("\""), ben::String("\\\"")));
    return (ben::String("\"") + ben::to_str(escaped) + ben::String("\""));
  }
  BEN_TRACE_LINE(82);
  return s;
}

ben::String reminder__render_service(const ben::String& bin) {
  BEN_TRACE_FN("reminder__render_service", "src/reminder.ben", 84);
  BEN_TRACE_LINE(85);
  auto path_env = env__get_env_or(ben::String("PATH"), ben::String("/run/current-system/sw/bin:/usr/local/bin:/usr/bin:/bin"));
  BEN_TRACE_LINE(86);
  return (ben::String("[Unit]\nDescription=Autotakeout monthly backup reminder check\n\n[Service]\nType=oneshot\nEnvironment=\"PATH=") + ben::to_str(path_env) + ben::String("\"\nExecStart=") + ben::to_str(reminder___quote_exec(bin)) + ben::String(" --remind-check\n"));
}

ben::String reminder__render_timer(const ben::String& reminder_time) {
  BEN_TRACE_FN("reminder__render_timer", "src/reminder.ben", 88);
  BEN_TRACE_LINE(89);
  auto cal = reminder__calendar_expr(reminder_time);
  BEN_TRACE_LINE(90);
  return (ben::String("[Unit]\nDescription=Daily check for Autotakeout monthly backup reminder\n\n[Timer]\nOnCalendar=") + ben::to_str(cal) + ben::String("\nPersistent=true\nRandomizedDelaySec=300\nUnit=") + ben::to_str(reminder___unit_base()) + ben::String(".service\n\n[Install]\nWantedBy=timers.target\n"));
}

ben::Result<ben::String, ben::String> reminder___systemctl_user(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("reminder___systemctl_user", "src/reminder.ben", 92);
  BEN_TRACE_LINE(93);
  if (reminder___scheduler_disabled()) {
    return ben::Err(ben::String("scheduler disabled"));
  }
  BEN_TRACE_LINE(95);
  ben::Array<ben::String> full = [&]() { auto _v0 = ben::String("--user"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(96);
  { auto __ben_iter = args;
  for (const auto& a : __ben_iter) {
    full.push_back(a);
  } }
  BEN_TRACE_LINE(98);
  auto r = process__run_cmd(ben::String("systemctl"), full);
  BEN_TRACE_LINE(99);
  if ((!static_cast<bool>(r))) {
    return ben::Err(ben::String("systemctl failed"));
  }
  BEN_TRACE_LINE(101);
  return r.unwrap_or(ben::String("")).trim();
}

ben::Result<bool, ben::String> reminder___write_if_changed(const ben::String& path, const ben::String& content) {
  BEN_TRACE_FN("reminder___write_if_changed", "src/reminder.ben", 103);
  BEN_TRACE_LINE(104);
  auto cur = ben::or_else(ben::fs_read(path), ben::String(""));
  BEN_TRACE_LINE(105);
  if ((cur == content)) {
    return false;
  }
  BEN_TRACE_LINE(107);
  auto pdir = fs__parent_dir(path);
  BEN_TRACE_LINE(108);
  if ((!pdir.empty())) {
    (void)(fs__mkdir_p(pdir));
  }
  BEN_TRACE_LINE(110);
  auto wr = fs__write_file(path, content, static_cast<int64_t>(420LL));
  BEN_TRACE_LINE(111);
  if ((!static_cast<bool>(wr))) {
    return ben::Err((ben::String("failed to write ") + ben::to_str(path)));
  }
  BEN_TRACE_LINE(113);
  return true;
}

ben::Result<ben::String, ben::String> reminder__sync_timer(const GuiSettings& settings) {
  BEN_TRACE_FN("reminder__sync_timer", "src/reminder.ben", 115);
  BEN_TRACE_LINE(116);
  auto svc_path = reminder__service_file_path();
  BEN_TRACE_LINE(117);
  auto tmr_path = reminder__timer_file_path();
  BEN_TRACE_LINE(118);
  auto unit = (ben::to_str(reminder___unit_base()) + ben::String(".timer"));
  BEN_TRACE_LINE(119);
  if (settings.reminder_enabled) {
    auto bin = reminder__binary_path();
    auto w1 = reminder___write_if_changed(svc_path, reminder__render_service(bin));
    if ((!static_cast<bool>(w1))) {
      return ben::Err(ben::String("Could not write service unit"));
    }
    auto w2 = reminder___write_if_changed(tmr_path, reminder__render_timer(settings.reminder_time));
    if ((!static_cast<bool>(w2))) {
      return ben::Err(ben::String("Could not write timer unit"));
    }
    if ((!reminder___scheduler_disabled())) {
      (void)(reminder___systemctl_user([&]() { auto _v0 = ben::String("daemon-reload"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
      (void)(reminder___systemctl_user(ben::make_arr_or_tup(ben::String("enable"), ben::String("--now"), unit)));
    }
    return (ben::String("Synced ") + ben::to_str(unit));
  }
  BEN_TRACE_LINE(131);
  if ((!reminder___scheduler_disabled())) {
    (void)(reminder___systemctl_user(ben::make_arr_or_tup(ben::String("disable"), ben::String("--now"), unit)));
  }
  BEN_TRACE_LINE(133);
  (void)(fs__remove_file(tmr_path));
  BEN_TRACE_LINE(134);
  (void)(fs__remove_file(svc_path));
  BEN_TRACE_LINE(135);
  if ((!reminder___scheduler_disabled())) {
    (void)(reminder___systemctl_user([&]() { auto _v0 = ben::String("daemon-reload"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
  BEN_TRACE_LINE(137);
  return (ben::String("Disabled ") + ben::to_str(unit));
}

ReminderState reminder__reminder_load_with(const AutotakeoutConfig& cfg, const GuiSettings& settings) {
  BEN_TRACE_FN("reminder__reminder_load_with", "src/reminder.ben", 139);
  BEN_TRACE_LINE(140);
  auto now_ts = ben::time_unix_secs();
  BEN_TRACE_LINE(141);
  auto iv = settings.reminder_interval_days;
  BEN_TRACE_LINE(142);
  if ((iv < static_cast<int64_t>(1LL))) {
    iv = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(144);
  auto last_comp = cfg.last_completed_at;
  BEN_TRACE_LINE(145);
  int64_t days_since = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(146);
  if ((last_comp > static_cast<int64_t>(0LL))) {
    auto d = ((now_ts - last_comp) / static_cast<int64_t>(86400LL));
    if ((d < static_cast<int64_t>(0LL))) {
      d = static_cast<int64_t>(0LL);
    }
    days_since = ben::move(d);
  }
  BEN_TRACE_LINE(152);
  auto snoozed_until = config__read_snoozed_until();
  BEN_TRACE_LINE(153);
  auto snoozed = (snoozed_until > now_ts);
  BEN_TRACE_LINE(155);
  int64_t days_until = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(156);
  if ((days_since >= static_cast<int64_t>(0LL))) {
    auto rem = (iv - days_since);
    if ((rem > static_cast<int64_t>(0LL))) {
      days_until = ben::move(rem);
    }
  }
  BEN_TRACE_LINE(161);
  auto due_by_age = true;
  BEN_TRACE_LINE(162);
  if ((days_since >= static_cast<int64_t>(0LL))) {
    due_by_age = (days_since >= iv);
  }
  BEN_TRACE_LINE(164);
  auto due = ((settings.reminder_enabled && due_by_age) && (!snoozed));
  BEN_TRACE_LINE(166);
  auto next_due = ben::String("Now");
  BEN_TRACE_LINE(167);
  if (snoozed) {
    next_due = config__fmt_date_month(snoozed_until);
  } else {
    if ((last_comp > static_cast<int64_t>(0LL))) {
      next_due = config__fmt_date_month((last_comp + (iv * static_cast<int64_t>(86400LL))));
    }
  }
  BEN_TRACE_LINE(172);
  auto svc_path = reminder__service_file_path();
  BEN_TRACE_LINE(173);
  auto tmr_path = reminder__timer_file_path();
  BEN_TRACE_LINE(174);
  auto installed = (ben::fs_exists(svc_path) && ben::fs_exists(tmr_path));
  BEN_TRACE_LINE(175);
  auto t_enabled = false;
  BEN_TRACE_LINE(176);
  auto t_active = false;
  BEN_TRACE_LINE(177);
  auto next_run = ben::String("");
  BEN_TRACE_LINE(178);
  auto last_run = ben::String("");
  BEN_TRACE_LINE(179);
  if ((installed && (!reminder___scheduler_disabled()))) {
    auto unit = (ben::to_str(reminder___unit_base()) + ben::String(".timer"));
    auto re = reminder___systemctl_user(ben::make_arr_or_tup(ben::String("is-enabled"), unit));
    if ((!(!static_cast<bool>(re)))) {
      t_enabled = (re.unwrap_or(ben::String("")) == ben::String("enabled"));
    }
    auto ra = reminder___systemctl_user(ben::make_arr_or_tup(ben::String("is-active"), unit));
    if ((!(!static_cast<bool>(ra)))) {
      t_active = (ra.unwrap_or(ben::String("")) == ben::String("active"));
    }
    auto rs = reminder___systemctl_user(ben::make_arr_or_tup(ben::String("show"), ben::move(unit), ben::String("-p"), ben::String("NextElapseUSecRealtime"), ben::String("-p"), ben::String("LastTriggerUSec")));
    if ((!(!static_cast<bool>(rs)))) {
      { auto __ben_iter = ben::str_split(rs.unwrap_or(ben::String("")), ben::String("\n"));
      for (const auto& line : __ben_iter) {
        if (ben::str_starts_with(line, ben::String("NextElapseUSecRealtime="))) {
          auto v = ben::ben_slice(line, static_cast<int64_t>(23LL), static_cast<int64_t>(line.size())).trim();
          if (((!v.empty()) && (v != ben::String("n/a")))) {
            next_run = v;
          }
        } else {
          if (ben::str_starts_with(line, ben::String("LastTriggerUSec="))) {
            auto v = ben::ben_slice(line, static_cast<int64_t>(16LL), static_cast<int64_t>(line.size())).trim();
            if (((!v.empty()) && (v != ben::String("n/a")))) {
              last_run = v;
            }
          }
        }
      } }
    }
  }
  BEN_TRACE_LINE(199);
  auto summary = ben::String("");
  BEN_TRACE_LINE(200);
  if ((!settings.reminder_enabled)) {
    summary = ben::String("Monthly reminders paused");
  } else {
    if (snoozed) {
      summary = (ben::String("Snoozed until ") + ben::to_str(next_due));
    } else {
      if (due) {
        if ((days_since >= static_cast<int64_t>(0LL))) {
          summary = (ben::String("Due now (") + ben::to_str(days_since) + ben::String(" days since last backup)"));
        } else {
          summary = ben::String("Due now (no completed backup yet)");
        }
      } else {
        if ((days_until == static_cast<int64_t>(1LL))) {
          summary = ben::String("Due tomorrow");
        } else {
          summary = (ben::String("In ") + ben::to_str(days_until) + ben::String(" days (") + ben::to_str(next_due) + ben::String(")"));
        }
      }
    }
  }
  BEN_TRACE_LINE(214);
  auto countdown = (ben::String("In ") + ben::to_str(days_until) + ben::String("d"));
  BEN_TRACE_LINE(215);
  if ((!settings.reminder_enabled)) {
    countdown = ben::String("Paused");
  } else {
    if (due) {
      countdown = ben::String("Due Now");
    } else {
      if (snoozed) {
        countdown = ben::String("Snoozed");
      }
    }
  }
  BEN_TRACE_LINE(222);
  auto next_date_lbl = ben::String("Click Reminder to sync timer");
  BEN_TRACE_LINE(223);
  if ((!settings.reminder_enabled)) {
    next_date_lbl = ben::String("Disabled");
  } else {
    if (t_active) {
      next_date_lbl = (ben::String("Timer active · ") + ben::to_str(next_due));
    } else {
      if (installed) {
        next_date_lbl = (ben::String("Timer installed · ") + ben::to_str(next_due));
      }
    }
  }
  BEN_TRACE_LINE(230);
  return ReminderState{settings.reminder_enabled, settings.reminder_enabled, ben::move(iv), settings.reminder_time, ben::move(last_comp), days_since, days_until, ben::move(due), ben::move(snoozed), ben::move(snoozed_until), ben::move(next_due), ben::move(installed), t_enabled, t_active, ben::move(next_run), ben::move(last_run), ben::move(tmr_path), ben::move(svc_path), ben::move(summary), ben::move(countdown), ben::move(next_date_lbl)};
}

ReminderState reminder__reminder_load() {
  BEN_TRACE_FN("reminder__reminder_load", "src/reminder.ben", 254);
  BEN_TRACE_LINE(255);
  auto cfg = config__autotakeout_load_config();
  BEN_TRACE_LINE(256);
  auto settings = config__load_gui_settings();
  BEN_TRACE_LINE(257);
  return reminder__reminder_load_with(cfg, settings);
}

ben::Result<ben::String, ben::String> reminder__snooze(int64_t days) {
  BEN_TRACE_FN("reminder__snooze", "src/reminder.ben", 259);
  BEN_TRACE_LINE(260);
  auto d = days;
  BEN_TRACE_LINE(261);
  if ((d < static_cast<int64_t>(1LL))) {
    d = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(263);
  auto target = (ben::time_unix_secs() + (d * static_cast<int64_t>(86400LL)));
  BEN_TRACE_LINE(264);
  return config__save_snooze_until(target);
}

ben::Result<ben::String, ben::String> reminder__clear_snooze() {
  BEN_TRACE_FN("reminder__clear_snooze", "src/reminder.ben", 266);
  BEN_TRACE_LINE(267);
  return config__save_snooze_until(static_cast<int64_t>(0LL));
}

ben::Result<ben::String, ben::String> reminder__run_remind_check(bool force) {
  BEN_TRACE_FN("reminder__run_remind_check", "src/reminder.ben", 269);
  BEN_TRACE_LINE(270);
  auto cfg = config__autotakeout_load_config();
  BEN_TRACE_LINE(271);
  auto settings = config__load_gui_settings();
  BEN_TRACE_LINE(272);
  auto st = reminder__reminder_load_with(cfg, settings);
  BEN_TRACE_LINE(273);
  auto now_ts = ben::time_unix_secs();
  BEN_TRACE_LINE(275);
  if ((!force)) {
    if ((!st.due)) {
      return ben::String("not due");
    }
    auto last_rem = config__read_last_reminded_at();
    if (((last_rem > static_cast<int64_t>(0LL)) && ((now_ts - last_rem) < (static_cast<int64_t>(20LL) * static_cast<int64_t>(3600LL))))) {
      return ben::String("recently reminded");
    }
  }
  BEN_TRACE_LINE(282);
  (void)(config__save_last_reminded_at(now_ts));
  BEN_TRACE_LINE(283);
  auto summary = ben::String("Time for your monthly Google Takeout");
  BEN_TRACE_LINE(284);
  auto body = ben::String("");
  BEN_TRACE_LINE(285);
  if ((st.days_since_last >= static_cast<int64_t>(0LL))) {
    auto unit_d = ben::String("days");
    if ((st.days_since_last == static_cast<int64_t>(1LL))) {
      unit_d = ben::String("day");
    }
    body = (ben::String("Your last Takeout backup was ") + ben::to_str(st.days_since_last) + ben::String(" ") + ben::to_str(unit_d) + ben::String(" ago (") + ben::to_str(cfg.products_summary) + ben::String("). Click to open Autotakeout and run a fresh export."));
  } else {
    body = (ben::String("No completed Takeout backup recorded yet (") + ben::to_str(cfg.products_summary) + ben::String("). Click to open Autotakeout and run your export."));
  }
  BEN_TRACE_LINE(293);
  desktop__send_reminder_notification(summary, body);
  BEN_TRACE_LINE(294);
  return ben::String("notified");
}

