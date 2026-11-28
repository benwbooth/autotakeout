//! Monthly Takeout reminder engine + `systemd --user` timer management.
//!
//! Installs `~/.config/systemd/user/autotakeout-reminder.{service,timer}`
//! running `autotakeout --remind-check` once a day (`Persistent=true`) so
//! even if your machine was asleep on the due date, you get a Hearth desktop
//! notification as soon as `reminder_interval_days` (default 30) have passed
//! since your last completed Takeout backup.

use crate::config::{self, GuiSettings, RunHistory, TakeoutConfig};
use crate::notify;
use anyhow::Result;
use chrono::{Duration, Local, TimeZone, Utc};
use serde::{Deserialize, Serialize};
use std::fs;
use std::path::PathBuf;
use std::process::{Command, Stdio};

pub const UNIT_BASE: &str = "autotakeout-reminder";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReminderStatus {
    pub enabled: bool,
    pub interval_days: u32,
    pub reminder_time: String,
    pub last_completed_at: Option<i64>,
    pub days_since_last: Option<i64>,
    pub days_until_due: i64,
    pub due: bool,
    pub snoozed: bool,
    pub snoozed_until: Option<i64>,
    pub next_due_date: String,
    pub timer_installed: bool,
    pub timer_enabled: bool,
    pub timer_active: bool,
    pub next_timer_run: String,
    pub last_timer_run: String,
    pub timer_file: String,
    pub service_file: String,
    pub summary_text: String,
}

fn scheduler_disabled() -> bool {
    std::env::var_os("AUTOTAKEOUT_NO_SYSTEMCTL").is_some()
        || std::env::var_os("AUTOTAKEOUT_SYSTEMD_DIR").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
}

pub fn binary_path() -> String {
    if let Ok(p) = std::env::var("AUTOTAKEOUT_BIN") {
        if !p.trim().is_empty() {
            return p;
        }
    }
    if let Ok(exe) = std::env::current_exe() {
        return exe.to_string_lossy().into_owned();
    }
    "autotakeout".into()
}

/// Prefer the `~/.local/bin/autotakeout` devloop launcher when opening the GUI
/// from a reminder notification so Qt/Nix environment variables are active.
pub fn gui_launch_path() -> String {
    let devloop_bin = config::home_dir().join(".local/bin/autotakeout");
    if devloop_bin.is_file() {
        return devloop_bin.to_string_lossy().into_owned();
    }
    binary_path()
}

pub fn service_file_path() -> PathBuf {
    config::systemd_user_dir().join(format!("{UNIT_BASE}.service"))
}

pub fn timer_file_path() -> PathBuf {
    config::systemd_user_dir().join(format!("{UNIT_BASE}.timer"))
}

fn parse_hhmm(raw: &str) -> (u32, u32) {
    let mut parts = raw.trim().split(':');
    let h = parts
        .next()
        .and_then(|s| s.parse::<u32>().ok())
        .unwrap_or(10)
        .min(23);
    let m = parts
        .next()
        .and_then(|s| s.parse::<u32>().ok())
        .unwrap_or(0)
        .min(59);
    (h, m)
}

pub fn calendar_expr(settings: &GuiSettings) -> String {
    let (h, m) = parse_hhmm(&settings.reminder_time);
    format!("*-*-* {h:02}:{m:02}:00")
}

fn quote_exec(s: &str) -> String {
    if s.contains(' ') {
        format!("\"{}\"", s.replace('"', "\\\""))
    } else {
        s.to_string()
    }
}

pub fn render_service(bin: &str) -> String {
    let path_env = std::env::var("PATH")
        .unwrap_or_else(|_| "/run/current-system/sw/bin:/usr/local/bin:/usr/bin:/bin".into());
    format!(
        "[Unit]\n\
         Description=Autotakeout monthly backup reminder check\n\
         \n\
         [Service]\n\
         Type=oneshot\n\
         Environment=\"PATH={path_env}\"\n\
         ExecStart={bin} --remind-check\n",
        bin = quote_exec(bin),
        path_env = path_env,
    )
}

pub fn render_timer(settings: &GuiSettings) -> String {
    let cal = calendar_expr(settings);
    format!(
        "[Unit]\n\
         Description=Daily check for Autotakeout monthly backup reminder\n\
         \n\
         [Timer]\n\
         OnCalendar={cal}\n\
         Persistent=true\n\
         RandomizedDelaySec=300\n\
         Unit={UNIT_BASE}.service\n\
         \n\
         [Install]\n\
         WantedBy=timers.target\n"
    )
}

fn systemctl_user(args: &[&str]) -> Option<String> {
    if scheduler_disabled() {
        return None;
    }
    let out = Command::new("systemctl")
        .arg("--user")
        .args(args)
        .stdin(Stdio::null())
        .output()
        .ok()?;
    if out.status.success() {
        Some(String::from_utf8_lossy(&out.stdout).trim().to_string())
    } else {
        None
    }
}

fn write_if_changed(path: &PathBuf, content: &str) -> Result<bool> {
    if fs::read_to_string(path).ok().as_deref() == Some(content) {
        return Ok(false);
    }
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)?;
    }
    fs::write(path, content)?;
    Ok(true)
}

/// Sync the systemd --user reminder timer with `GuiSettings`.
pub fn sync_timer(settings: &GuiSettings) -> Result<serde_json::Value> {
    let svc_path = service_file_path();
    let tmr_path = timer_file_path();
    let unit = format!("{UNIT_BASE}.timer");
    let mut warnings: Vec<String> = Vec::new();

    if settings.reminder_enabled {
        let bin = binary_path();
        write_if_changed(&svc_path, &render_service(&bin))?;
        write_if_changed(&tmr_path, &render_timer(settings))?;
        if !scheduler_disabled() {
            if systemctl_user(&["daemon-reload"]).is_none() {
                warnings.push("systemctl --user daemon-reload failed".into());
            }
            if systemctl_user(&["enable", "--now", &unit]).is_none() {
                warnings.push(format!("Could not enable {unit}"));
            }
        }
    } else {
        if !scheduler_disabled() {
            let _ = systemctl_user(&["disable", "--now", &unit]);
        }
        let _ = fs::remove_file(&tmr_path);
        let _ = fs::remove_file(&svc_path);
        if !scheduler_disabled() {
            let _ = systemctl_user(&["daemon-reload"]);
        }
    }

    Ok(serde_json::json!({
        "enabled": settings.reminder_enabled,
        "unit": unit,
        "timer_file": tmr_path.to_string_lossy(),
        "service_file": svc_path.to_string_lossy(),
        "warnings": warnings,
    }))
}

fn query_systemd_timer() -> (bool, bool, String, String) {
    let unit = format!("{UNIT_BASE}.timer");
    let enabled = systemctl_user(&["is-enabled", &unit])
        .map(|s| s == "enabled")
        .unwrap_or(false);
    let active = systemctl_user(&["is-active", &unit])
        .map(|s| s == "active")
        .unwrap_or(false);
    let mut next_run = String::new();
    let mut last_run = String::new();
    if let Some(out) = systemctl_user(&[
        "show",
        &unit,
        "-p",
        "NextElapseUSecRealtime",
        "-p",
        "LastTriggerUSec",
    ]) {
        for line in out.lines() {
            if let Some(v) = line.strip_prefix("NextElapseUSecRealtime=") {
                if !v.is_empty() && v != "n/a" {
                    next_run = v.trim().to_string();
                }
            } else if let Some(v) = line.strip_prefix("LastTriggerUSec=") {
                if !v.is_empty() && v != "n/a" {
                    last_run = v.trim().to_string();
                }
            }
        }
    }
    (enabled, active, next_run, last_run)
}

pub fn compute_status(
    cfg: &TakeoutConfig,
    settings: &GuiSettings,
    hist: &RunHistory,
) -> ReminderStatus {
    let now = Utc::now().timestamp();
    let interval = settings.reminder_interval_days.max(1) as i64;
    let last_completed = config::effective_last_completed_at(cfg, hist);
    let days_since = last_completed.map(|ts| ((now - ts).max(0)) / 86_400);

    let snoozed = hist.snoozed_until.map(|u| u > now).unwrap_or(false);
    let days_until_due = match days_since {
        Some(d) => (interval - d).max(0),
        None => 0,
    };

    let due_by_age = match days_since {
        Some(d) => d >= interval,
        None => true,
    };
    let due = settings.reminder_enabled && due_by_age && !snoozed;

    let next_due_date = if let Some(until) = hist.snoozed_until.filter(|u| *u > now) {
        Local
            .timestamp_opt(until, 0)
            .single()
            .map(|dt| dt.format("%b %d, %Y").to_string())
            .unwrap_or_default()
    } else if let Some(ts) = last_completed {
        let target = ts + interval * 86_400;
        Local
            .timestamp_opt(target, 0)
            .single()
            .map(|dt| dt.format("%b %d, %Y").to_string())
            .unwrap_or_default()
    } else {
        "Now".into()
    };

    let tmr_path = timer_file_path();
    let svc_path = service_file_path();
    let timer_installed = tmr_path.is_file() && svc_path.is_file();
    let (timer_enabled, timer_active, next_timer_run, last_timer_run) = if timer_installed {
        query_systemd_timer()
    } else {
        (false, false, String::new(), String::new())
    };

    let summary_text = if !settings.reminder_enabled {
        "Monthly reminders paused".into()
    } else if snoozed {
        format!("Snoozed until {next_due_date}")
    } else if due {
        match days_since {
            Some(d) => format!("Due now ({d} days since last backup)"),
            None => "Due now (no completed backup yet)".into(),
        }
    } else if days_until_due == 1 {
        "Due tomorrow".into()
    } else {
        format!("In {days_until_due} days ({next_due_date})")
    };

    ReminderStatus {
        enabled: settings.reminder_enabled,
        interval_days: settings.reminder_interval_days,
        reminder_time: settings.reminder_time.clone(),
        last_completed_at: last_completed,
        days_since_last: days_since,
        days_until_due,
        due,
        snoozed,
        snoozed_until: hist.snoozed_until,
        next_due_date,
        timer_installed,
        timer_enabled,
        timer_active,
        next_timer_run,
        last_timer_run,
        timer_file: tmr_path.to_string_lossy().into_owned(),
        service_file: svc_path.to_string_lossy().into_owned(),
        summary_text,
    }
}

pub fn snooze(days: i64) -> Result<RunHistory> {
    let mut hist = RunHistory::load();
    let target = (Utc::now() + Duration::days(days.max(1))).timestamp();
    hist.snoozed_until = Some(target);
    hist.save()?;
    Ok(hist)
}

pub fn clear_snooze() -> Result<RunHistory> {
    let mut hist = RunHistory::load();
    hist.snoozed_until = None;
    hist.save()?;
    Ok(hist)
}

/// Entrypoint for `autotakeout --remind-check` (called by the systemd timer)
/// and `autotakeout --remind-now` (manual test).
pub fn run_remind_check(force: bool) -> Result<()> {
    let cfg = TakeoutConfig::load();
    let settings = GuiSettings::load();
    let mut hist = RunHistory::load();
    let status = compute_status(&cfg, &settings, &hist);
    let now = Utc::now().timestamp();

    if !force {
        if !status.due {
            return Ok(());
        }
        // Avoid duplicate notifications within 20 hours.
        if let Some(last_rem) = hist.last_reminded_at {
            if now - last_rem < 20 * 3600 {
                return Ok(());
            }
        }
    }

    hist.last_reminded_at = Some(now);
    let _ = hist.save();

    let summary = "Time for your monthly Google Takeout";
    let body = match status.days_since_last {
        Some(d) => format!(
            "Your last Takeout backup was {d} day{} ago ({}). Click to open Autotakeout and run a fresh export.",
            if d == 1 { "" } else { "s" },
            cfg.products.join(", ")
        ),
        None => format!(
            "No completed Takeout backup recorded yet ({}). Click to open Autotakeout and run your export.",
            cfg.products.join(", ")
        ),
    };

    let bin = gui_launch_path();
    notify::send_reminder_and_handle_click(summary, &body, &bin);
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn monthly_due_calculation() {
        let cfg = TakeoutConfig::default();
        let settings = GuiSettings {
            reminder_enabled: true,
            reminder_interval_days: 30,
            ..Default::default()
        };
        let now = Utc::now().timestamp();

        let recent = RunHistory {
            last_completed_at: Some(now - 5 * 86_400),
            ..Default::default()
        };
        let st_recent = compute_status(&cfg, &settings, &recent);
        assert!(!st_recent.due);
        assert_eq!(st_recent.days_until_due, 25);

        let overdue = RunHistory {
            last_completed_at: Some(now - 35 * 86_400),
            ..Default::default()
        };
        let st_overdue = compute_status(&cfg, &settings, &overdue);
        assert!(st_overdue.due);
        assert_eq!(st_overdue.days_until_due, 0);

        let snoozed = RunHistory {
            last_completed_at: Some(now - 35 * 86_400),
            snoozed_until: Some(now + 3 * 86_400),
            ..Default::default()
        };
        let st_snoozed = compute_status(&cfg, &settings, &snoozed);
        assert!(!st_snoozed.due);
        assert!(st_snoozed.snoozed);
    }

    #[test]
    fn renders_valid_systemd_units() {
        let settings = GuiSettings {
            reminder_time: "09:30".into(),
            ..Default::default()
        };
        let timer = render_timer(&settings);
        assert!(timer.contains("OnCalendar=*-*-* 09:30:00"));
        assert!(timer.contains("Persistent=true"));
        let svc = render_service("/usr/bin/autotakeout");
        assert!(svc.contains("ExecStart=/usr/bin/autotakeout --remind-check"));
    }
}
