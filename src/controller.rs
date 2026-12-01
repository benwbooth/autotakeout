//! `Autotakeout` QObject controller: off-thread RPC dispatch, live process
//! runner + tray icon synchronization, desktop notifications, and monthly
//! reminder timer integration.

use crate::bridge::ffi;
use crate::cairn;
use crate::config::{self, GuiSettings, RunHistory, TakeoutConfig};
use crate::desktop;
use crate::notify;
use crate::reminder;
use crate::runner::{self, PromptRequest, RunState, Runner, RunnerObserver, TakeoutRunOptions};
use crate::tray::{self, TrayCallbacks, TrayHandle, TrayState, TrayStatusKind};
use anyhow::{anyhow, bail, Result};
use chrono::Utc;
use cxx_qt::{CxxQtType, Threading};
use cxx_qt_lib::QString;
use parking_lot::Mutex;
use serde_json::{json, Value};
use std::pin::Pin;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;
use std::time::{Duration, SystemTime};

fn qs(s: &str) -> QString {
    QString::from(s)
}

type Qt = cxx_qt::CxxQtThread<ffi::Autotakeout>;

struct Core {
    qt: Mutex<Option<Qt>>,
    pending_refresh: Arc<AtomicBool>,
    pending_tray: AtomicBool,
    tray: Mutex<Option<TrayHandle>>,
    tray_state: Mutex<TrayState>,
    window_visible: AtomicBool,
    runner: Mutex<Option<Arc<Runner>>>,
}

impl Core {
    fn new() -> Arc<Self> {
        let core = Arc::new(Self {
            qt: Mutex::new(None),
            pending_refresh: Arc::new(AtomicBool::new(false)),
            pending_tray: AtomicBool::new(false),
            tray: Mutex::new(None),
            tray_state: Mutex::new(TrayState {
                kind: TrayStatusKind::Idle,
                status_line: "Autotakeout · Idle".into(),
                tooltip: "Autotakeout".into(),
                window_visible: true,
                ..Default::default()
            }),
            window_visible: AtomicBool::new(std::env::var_os("AUTOTAKEOUT_BACKGROUND").is_none()),
            runner: Mutex::new(None),
        });
        let observer: Arc<dyn RunnerObserver> = Arc::new(CoreObserver {
            core: Arc::clone(&core),
        });
        *core.runner.lock() = Some(Runner::new(observer));
        core
    }

    fn runner(&self) -> Arc<Runner> {
        self.runner.lock().clone().expect("runner initialized")
    }

    fn queue_toast(&self, msg: &str, is_error: bool) {
        if let Some(qt) = self.qt.lock().clone() {
            let m = msg.to_string();
            let _ = qt.queue(move |s| s.toast_event(qs(&m), is_error));
        }
    }

    fn request_activate(&self, payload: Value) {
        if let Some(qt) = self.qt.lock().clone() {
            let s = payload.to_string();
            let _ = qt.queue(move |obj| obj.activate_requested(qs(&s)));
        }
    }

    fn request_quit(&self) {
        self.runner().shutdown_all();
        if let Some(qt) = self.qt.lock().clone() {
            let _ = qt.queue(|obj| obj.quit_requested());
        } else {
            ffi::autotakeout_quit();
        }
    }

    fn recompute_tray(&self) {
        let run = self.runner().snapshot_state();
        let prompt = self.runner().snapshot_prompt();
        let cfg = TakeoutConfig::load();
        let settings = GuiSettings::load();
        let hist = RunHistory::load();
        let rem = reminder::compute_status(&cfg, &settings, &hist);
        let win_vis = self.window_visible.load(Ordering::Relaxed);

        let (kind, status_line, tooltip) = if prompt.is_some() || !run.attention_message.is_empty() {
            let msg = prompt
                .as_ref()
                .map(|p| p.title.clone())
                .unwrap_or_else(|| "Action Needed".into());
            (
                TrayStatusKind::Attention,
                {
                    // Titles from the script already say "Action needed: ..."
                    let what = msg.strip_prefix("Action needed:").map(str::trim).unwrap_or(&msg);
                    format!("Action needed · {what}")
                },
                {
                    let what = msg.strip_prefix("Action needed:").map(str::trim).unwrap_or(&msg);
                    format!("Action needed: {what}")
                },
            )
        } else if run.active && run.waiting_email {
            let rem_secs = (run.next_check_unix - Utc::now().timestamp()).max(0);
            let wait_txt = if run.next_check_unix > 0 {
                format!("Waiting for Takeout email (next check in {}m {:02}s)", rem_secs / 60, rem_secs % 60)
            } else {
                "Waiting for Takeout email from Google…".into()
            };
            (TrayStatusKind::WaitingEmail, wait_txt.clone(), wait_txt)
        } else if run.active {
            let detail = if run.phase_detail.is_empty() {
                run.label.clone()
            } else {
                run.phase_detail.clone()
            };
            (TrayStatusKind::Active, detail.clone(), detail)
        } else if run.resumable {
            let why = if run.exit_status == "error" { "stopped by an error" } else { "stopped" };
            (
                TrayStatusKind::Error,
                format!("Takeout run {why} · Resume to continue"),
                format!("Your Takeout run was {why} before it finished. Resume Takeout Run continues where it left off."),
            )
        } else if run.exit_status == "error" {
            (
                TrayStatusKind::Error,
                "Last run failed".into(),
                format!("Last run failed: {}", run.error_message),
            )
        } else if rem.due {
            (
                TrayStatusKind::ReminderDue,
                format!("Monthly Takeout due · {}", rem.summary_text),
                format!("Monthly Takeout due ({})", rem.summary_text),
            )
        } else {
            let sub = match rem.days_since_last {
                Some(0) => "Up to date · Backed up today".into(),
                Some(1) => "Up to date · Last backup 1 day ago".into(),
                Some(d) => format!("Up to date · Last backup {d} days ago"),
                None => "Ready · No backup recorded yet".into(),
            };
            (TrayStatusKind::Idle, sub.clone(), sub)
        };

        *self.tray_state.lock() = TrayState {
            kind,
            status_line,
            tooltip,
            running: run.active,
            resumable: run.resumable,
            waiting_email: run.active && run.waiting_email,
            reminder_due: rem.due,
            reminder_summary: rem.summary_text,
            window_visible: win_vis,
        };
        if let Some(t) = self.tray.lock().as_ref() {
            t.update();
        }
    }

    /// Recompute the tray on a background thread, coalescing bursts. Runner
    /// callbacks fire while the runner holds its state lock, and
    /// recompute_tray takes that lock (and reads config files), so it must
    /// never run inline there or on the UI thread.
    fn schedule_tray(self: &Arc<Self>) {
        if self.pending_tray.swap(true, Ordering::SeqCst) {
            return;
        }
        let core = Arc::clone(self);
        std::thread::spawn(move || {
            core.pending_tray.store(false, Ordering::SeqCst);
            core.recompute_tray();
        });
    }

    fn refresh_state(self: &Arc<Self>, delay_ms: u64) {
        if self.pending_refresh.swap(true, Ordering::SeqCst) {
            return;
        }
        let core = Arc::clone(self);
        std::thread::spawn(move || {
            if delay_ms > 0 {
                std::thread::sleep(Duration::from_millis(delay_ms));
            }
            core.pending_refresh.store(false, Ordering::SeqCst);
            let payload = build_status_json();
            let text = payload.to_string();
            if let Some(qt) = core.qt.lock().clone() {
                let _ = qt.queue(move |mut s| {
                    if s.status_json().to_string() != text {
                        s.as_mut().set_status_json(qs(&text));
                    }
                });
            }
            core.recompute_tray();
        });
    }
}

struct CoreObserver {
    core: Arc<Core>,
}

impl RunnerObserver for CoreObserver {
    fn on_run_changed(&self, state: &RunState) {
        let text = runner::run_state_json(state);
        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(move |mut s| {
                s.as_mut().set_run_json(qs(&text));
            });
        }
        self.core.schedule_tray();
    }

    fn on_log_changed(&self, log: &str) {
        let text = log.to_string();
        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(move |mut s| {
                s.as_mut().set_log_text(qs(&text));
            });
        }
    }

    fn on_prompt_changed(&self, prompt: Option<&PromptRequest>) {
        let text = runner::prompt_json(prompt);
        let has_prompt = prompt.is_some();
        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(move |mut s| {
                s.as_mut().set_prompt_json(qs(&text));
            });
        }
        if has_prompt {
            // Raise the window automatically so the user sees the Latch/password prompt!
            self.core.request_activate(json!({ "show": true }));
        }
        self.core.schedule_tray();
    }

    fn on_email_ready(&self, subject: &str, link_count: usize) {
        let settings = GuiSettings::load();
        if settings.notify_email_ready {
            let body = if subject.is_empty() {
                format!("Found {link_count} Takeout download link(s). Downloading and extracting now.")
            } else {
                format!("{subject} ({link_count} link{}). Downloading now.", if link_count == 1 { "" } else { "s" })
            };
            notify::send("Google Takeout Email Arrived", &body, false);
        }
        self.core.queue_toast("Takeout email arrived — starting download", false);
    }

    fn on_attention(&self, title: &str, message: &str) {
        let settings = GuiSettings::load();
        if settings.notify_attention {
            notify::send(title, message, true);
        }
    }

    fn on_run_finished(
        &self,
        kind: &str,
        started_at: i64,
        status: &str,
        summary: &str,
        counts_as_backup: bool,
    ) {
        let mut hist = RunHistory::load();
        hist.record_run(kind, started_at, status, summary, counts_as_backup);
        let _ = hist.save();

        let settings = GuiSettings::load();
        match status {
            "success" => {
                if settings.notify_complete {
                    notify::send("Autotakeout Complete", summary, false);
                }
                self.core.queue_toast(summary, false);
            }
            "error" => {
                if settings.notify_error {
                    notify::send("Autotakeout Failed", summary, true);
                }
                self.core.queue_toast(summary, true);
            }
            "stopped" => {
                self.core.queue_toast(summary, false);
            }
            _ => {}
        }

        self.core.refresh_state(100);
    }
}

struct AppTrayCallbacks {
    core: Arc<Core>,
}

impl TrayCallbacks for AppTrayCallbacks {
    fn state(&self) -> TrayState {
        self.core.tray_state.lock().clone()
    }
    fn toggle_window(&self) {
        self.core.request_activate(json!({ "toggle": true }));
    }
    fn show_window(&self) {
        self.core.request_activate(json!({ "show": true }));
    }
    fn start_takeout(&self) {
        let core = Arc::clone(&self.core);
        std::thread::spawn(move || {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            if let Err(e) = core.runner().start_takeout(&cfg, &settings, TakeoutRunOptions::default()) {
                core.queue_toast(&format!("{e:#}"), true);
            }
        });
    }
    fn stop_run(&self) {
        // From the tray: bring the window up and ask there first.
        self.core.request_activate(json!({ "show": true, "confirm_stop": true }));
    }
    fn check_gmail_now(&self) {
        match self.core.runner().check_gmail_now() {
            Ok(()) => self.core.queue_toast("Checking Gmail for Takeout email now…", false),
            Err(e) => self.core.queue_toast(&format!("{e:#}"), true),
        }
    }
    fn verify_backup(&self) {
        let core = Arc::clone(&self.core);
        std::thread::spawn(move || {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            if let Err(e) = core.runner().start_verify(&cfg, &settings, false) {
                core.queue_toast(&format!("{e:#}"), true);
            }
        });
    }
    fn snooze_reminder(&self, days: i64) {
        let core = Arc::clone(&self.core);
        std::thread::spawn(move || {
            if let Ok(_) = reminder::snooze(days) {
                core.queue_toast(&format!("Snoozed monthly reminder for {days} days"), false);
                core.refresh_state(0);
            }
        });
    }
    fn quit(&self) {
        self.core.request_quit();
    }
}

pub struct AutotakeoutRust {
    pub(crate) status_json: QString,
    pub(crate) run_json: QString,
    pub(crate) log_text: QString,
    pub(crate) prompt_json: QString,
    pub(crate) snapshots_json: QString,
    started: bool,
    core: Arc<Core>,
}

impl Default for AutotakeoutRust {
    fn default() -> Self {
        Self {
            status_json: qs("{}"),
            run_json: qs("{}"),
            log_text: qs(""),
            prompt_json: qs("{}"),
            snapshots_json: qs("[]"),
            started: false,
            core: Core::new(),
        }
    }
}

fn file_mtime(p: &std::path::Path) -> Option<SystemTime> {
    std::fs::metadata(p).ok().and_then(|m| m.modified().ok())
}

pub fn build_status_json() -> Value {
    let cfg = TakeoutConfig::load();
    let settings = GuiSettings::load();
    let hist = RunHistory::load();
    let env = config::inspect_environment(&cfg, &hist);
    let rem = reminder::compute_status(&cfg, &settings, &hist);
    let cairn_info = cairn::inspect(&cfg, &settings);
    json!({
        "config": cfg,
        "settings": settings,
        "env": env,
        "history": hist,
        "reminder": rem,
        "cairn": cairn_info,
        "latch_available": desktop::latch_available(),
    })
}

impl ffi::Autotakeout {
    fn answer(&self, key: &QString, f: impl FnOnce() -> Value + Send + 'static) {
        let key = key.to_string();
        let qt = self.qt_thread();
        std::thread::spawn(move || {
            let v = f().to_string();
            let _ = qt.queue(move |s| s.async_reply(qs(&key), qs(&v)));
        });
    }

    pub fn start(mut self: Pin<&mut Self>) {
        if self.rust().started {
            return;
        }
        self.as_mut().rust_mut().started = true;
        let qt = self.qt_thread();
        let core = Arc::clone(&self.rust().core);
        *core.qt.lock() = Some(qt.clone());
        crate::single::attach(qt.clone());
        // The window only hears about run changes, so give it the state the
        // runner starts with (e.g. a paused run: "Resume Takeout Run").
        let initial = runner::run_state_json(&core.runner().snapshot_state());
        self.as_mut().set_run_json(qs(&initial));

        // Start system tray icon (StatusNotifierItem) so the app can wait for email in the tray.
        let tray_cb = Arc::new(AppTrayCallbacks {
            core: Arc::clone(&core),
        });
        *core.tray.lock() = Some(tray::start(tray_cb));

        // Listen for desktop notification click actions ("Open Autotakeout").
        let open_core = Arc::clone(&core);
        notify::start_action_listener(move || {
            open_core.request_activate(json!({ "show": true }));
        });

        // Auto-install the monthly reminder systemd timer on first launch if enabled and missing.
        let init_core = Arc::clone(&core);
        std::thread::spawn(move || {
            let settings = GuiSettings::load();
            if settings.reminder_enabled
                && settings.auto_sync_timer
                && !reminder::timer_file_path().is_file()
            {
                let _ = reminder::sync_timer(&settings);
            }
            init_core.refresh_state(0);

            // A Takeout run was still going when Autotakeout last closed:
            // pick it up again and say so (it re-checks Gmail first, so an
            // export already requested is waited on, not created twice).
            if let Some(opts) = Runner::interrupted_takeout() {
                let runner = init_core.runner();
                if !runner.snapshot_state().active {
                    let cfg = TakeoutConfig::load();
                    let settings = GuiSettings::load();
                    match runner.start_takeout(&cfg, &settings, opts) {
                        Ok(()) => init_core.queue_toast(
                            "Resumed your Takeout run where it left off",
                            false,
                        ),
                        Err(e) => init_core.queue_toast(
                            &format!("Couldn't resume the interrupted Takeout run: {e:#}"),
                            true,
                        ),
                    }
                }
            }
        });

        // Background watcher: keeps tray countdown fresh while waiting for email
        // and picks up external CLI edits to config/pending-export.
        let watch_core = Arc::clone(&core);
        std::thread::Builder::new()
            .name("autotakeout-watch".into())
            .spawn(move || {
                let mut last_cfg = file_mtime(&config::config_file());
                let mut last_gui = file_mtime(&config::gui_settings_file());
                let mut last_pend = file_mtime(&config::pending_export_file());
                let mut last_cairn = file_mtime(&cairn::cairn_config_path());
                let mut tick = 0u64;
                loop {
                    std::thread::sleep(Duration::from_secs(2));
                    tick += 1;
                    let cfg_m = file_mtime(&config::config_file());
                    let gui_m = file_mtime(&config::gui_settings_file());
                    let pend_m = file_mtime(&config::pending_export_file());
                    let cairn_m = file_mtime(&cairn::cairn_config_path());
                    if cfg_m != last_cfg
                        || gui_m != last_gui
                        || pend_m != last_pend
                        || cairn_m != last_cairn
                    {
                        last_cfg = cfg_m;
                        last_gui = gui_m;
                        last_pend = pend_m;
                        last_cairn = cairn_m;
                        watch_core.refresh_state(100);
                    } else if watch_core.runner().snapshot_state().waiting_email && tick % 5 == 0 {
                        // Refresh tray countdown every 10 seconds while waiting for Gmail.
                        watch_core.recompute_tray();
                    }
                }
            })
            .ok();
    }

    pub fn refresh(&self) {
        self.rust().core.refresh_state(0);
    }

    pub fn respond_prompt(&self, answer: &QString) {
        let ans = answer.to_string();
        let core = Arc::clone(&self.rust().core);
        std::thread::spawn(move || {
            if let Err(e) = core.runner().respond_prompt(&ans) {
                core.queue_toast(&format!("{e:#}"), true);
            }
        });
    }

    pub fn set_window_visible(&self, visible: bool) {
        self.rust().core.window_visible.store(visible, Ordering::Relaxed);
        self.rust().core.schedule_tray();
    }

    pub fn call(&self, key: &QString, cmd: &QString, args_json: &QString) {
        let cmd = cmd.to_string();
        let args: Value = serde_json::from_str(&args_json.to_string()).unwrap_or(json!({}));
        let core = Arc::clone(&self.rust().core);
        self.answer(key, move || match dispatch(&cmd, args, &core) {
            Ok(v) => json!({ "ok": true, "result": v }),
            Err(e) => json!({ "ok": false, "error": format!("{e:#}") }),
        });
    }

    pub fn choose_folder(&self, key: &QString, current: &QString) {
        let cur = current.to_string();
        self.answer(key, move || match desktop::choose_path(&cur, true, "Choose a Folder") {
            Ok(Some(f)) => json!({ "path": f }),
            Ok(None) => json!({ "cancelled": true }),
            Err(e) => json!({ "error": e.to_string() }),
        });
    }

    pub fn choose_file(&self, key: &QString, current: &QString, title: &QString) {
        let cur = current.to_string();
        let ttl = title.to_string();
        let ttl = if ttl.trim().is_empty() {
            "Choose a File".into()
        } else {
            ttl
        };
        self.answer(key, move || match desktop::choose_path(&cur, false, &ttl) {
            Ok(Some(f)) => json!({ "path": f }),
            Ok(None) => json!({ "cancelled": true }),
            Err(e) => json!({ "error": e.to_string() }),
        });
    }

    pub fn open_path(&self, path: &QString) {
        let p = path.to_string();
        std::thread::spawn(move || desktop::open_file(&p));
    }

    pub fn show_in_files(&self, path: &QString) {
        let p = path.to_string();
        std::thread::spawn(move || desktop::show_in_file_manager(&p));
    }

    pub fn open_url(&self, url: &QString) {
        let u = url.to_string();
        std::thread::spawn(move || desktop::open_file(&u));
    }

    pub fn open_latch(&self, autotype_query: &QString, password_only: bool) {
        let q = autotype_query.to_string();
        let core = Arc::clone(&self.rust().core);
        std::thread::spawn(move || {
            let opt = if q.trim().is_empty() { None } else { Some(q.as_str()) };
            if let Err(e) = desktop::open_latch(opt, password_only) {
                core.queue_toast(&format!("{e:#}"), true);
            }
        });
    }

    pub fn open_cairn(&self, page: &QString, id: &QString) {
        let p = page.to_string();
        let i = id.to_string();
        let core = Arc::clone(&self.rust().core);
        std::thread::spawn(move || {
            let page_opt = if p.trim().is_empty() { None } else { Some(p.as_str()) };
            let id_opt = if i.trim().is_empty() { None } else { Some(i.as_str()) };
            if let Err(e) = cairn::open_cairn(page_opt, id_opt) {
                core.queue_toast(&format!("{e:#}"), true);
            }
        });
    }

    pub fn copy_text(&self, text: &QString) {
        ffi::autotakeout_copy_text(text);
    }

    pub fn clipboard_text(&self) -> QString {
        ffi::autotakeout_clipboard_text()
    }

    pub fn env(&self, name: &QString) -> QString {
        qs(&std::env::var(name.to_string()).unwrap_or_default())
    }

    pub fn set_icon_theme(&self, dark: bool) {
        ffi::autotakeout_set_icon_theme(dark);
    }

    pub fn grab_windows(&self, path: &QString) {
        ffi::autotakeout_grab_windows(path);
    }

    pub fn quit_app(&self) {
        self.rust().core.runner().shutdown_all();
        ffi::autotakeout_quit();
    }
}

pub fn activate(s: Pin<&mut ffi::Autotakeout>, req: String) {
    if let Some(t) = serde_json::from_str::<Value>(&req)
        .ok()
        .and_then(|v| v["token"].as_str().map(str::to_string))
        .filter(|t| !t.is_empty())
    {
        #[allow(unused_unsafe)]
        unsafe {
            std::env::set_var("XDG_ACTIVATION_TOKEN", t);
        }
    }
    s.activate_requested(qs(&req));
}

fn dispatch(cmd: &str, args: Value, core: &Arc<Core>) -> Result<Value> {
    match cmd {
        "save_config" => {
            let cfg: TakeoutConfig = serde_json::from_value(args["config"].clone())
                .map_err(|e| anyhow!("invalid config: {e}"))?;
            cfg.save()?;
            core.refresh_state(50);
            Ok(serde_json::to_value(cfg)?)
        }

        "save_settings" => {
            let settings: GuiSettings = serde_json::from_value(args["settings"].clone())
                .map_err(|e| anyhow!("invalid settings: {e}"))?;
            settings.save()?;
            let timer_sync = if settings.auto_sync_timer {
                reminder::sync_timer(&settings).ok()
            } else {
                None
            };
            core.refresh_state(50);
            Ok(json!({ "settings": settings, "timer": timer_sync }))
        }

        "save_b2_secrets" => {
            let key_id = args["key_id"].as_str().unwrap_or("");
            let key = args["key"].as_str().unwrap_or("");
            config::save_b2_credentials(key_id, key)?;
            core.refresh_state(50);
            Ok(json!({ "saved": true }))
        }

        "start_takeout" => {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            let opts = TakeoutRunOptions {
                new_export: args["new_export"].as_bool().unwrap_or(false),
                force_login: args["force_login"].as_bool().unwrap_or(false),
                force_clean_raw: args["force_clean_raw"].as_bool().unwrap_or(false),
                skip_extract: args["skip_extract"].as_bool().unwrap_or(false),
                skip_restic: args["skip_restic"].as_bool().unwrap_or(false),
            };
            core.runner().start_takeout(&cfg, &settings, opts)?;
            Ok(json!({ "started": true }))
        }

        "start_backup" => {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            core.runner().start_backup(&cfg, &settings)?;
            Ok(json!({ "started": true }))
        }

        "start_verify" => {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            let full = args["full"].as_bool().unwrap_or(false);
            core.runner().start_verify(&cfg, &settings, full)?;
            Ok(json!({ "started": true }))
        }

        "start_login" => {
            let cfg = TakeoutConfig::load();
            core.runner().start_login(&cfg)?;
            Ok(json!({ "started": true }))
        }

        "start_extract" => {
            core.runner().start_extract()?;
            Ok(json!({ "started": true }))
        }

        "start_prune" => {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            let keep_last = args["keep_last"].as_u64().unwrap_or(1) as u32;
            let dry_run = args["dry_run"].as_bool().unwrap_or(true);
            core.runner().start_prune(&cfg, &settings, keep_last, dry_run)?;
            Ok(json!({ "started": true }))
        }

        "stop_run" => {
            core.runner().stop_main()?;
            Ok(json!({ "stopped": true }))
        }

        "check_gmail_now" => {
            core.runner().check_gmail_now()?;
            Ok(json!({ "woke": true }))
        }

        "clear_log" => {
            core.runner().clear_log();
            Ok(json!({ "cleared": true }))
        }

        "list_snapshots" => {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            let show_all = args["all"].as_bool().unwrap_or(false);
            let snaps = core.runner().fetch_snapshots_json(&cfg, &settings, show_all)?;
            let text = snaps.to_string();
            if let Some(qt) = core.qt.lock().clone() {
                let _ = qt.queue(move |mut s| {
                    s.as_mut().set_snapshots_json(qs(&text));
                });
            }
            Ok(snaps)
        }

        "mount_snapshot" => {
            let snap = args["snapshot"].as_str();
            core.runner().start_mount(snap)?;
            Ok(json!({ "mounted": true }))
        }

        "unmount_snapshot" => {
            core.runner().stop_mount();
            Ok(json!({ "unmounting": true }))
        }

        "setup_cairn_plan" => {
            let cfg = TakeoutConfig::load();
            let mut settings = GuiSettings::load();
            let cairn_info = cairn::inspect(&cfg, &settings);
            let repo_id = args["repo_id"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .map(str::to_string)
                .unwrap_or(cairn_info.effective_repo_id);
            let plan_id = cairn::ensure_takeout_plan(&repo_id, &cfg.resolved_merged_path())?;
            settings.cairn_repo_id = repo_id.clone();
            settings.cairn_plan_id = plan_id.clone();
            settings.backup_backend = "cairn".into();
            settings.save()?;
            core.refresh_state(50);
            Ok(json!({ "repo_id": repo_id, "plan_id": plan_id }))
        }

        "open_cairn" => {
            let page = args["page"].as_str().filter(|s| !s.trim().is_empty());
            let id = args["id"].as_str().filter(|s| !s.trim().is_empty());
            cairn::open_cairn(page, id)?;
            Ok(json!({ "opened": true }))
        }

        "sync_reminder_timer" => {
            let settings = GuiSettings::load();
            let rep = reminder::sync_timer(&settings)?;
            core.refresh_state(50);
            Ok(rep)
        }

        "snooze_reminder" => {
            let days = args["days"].as_i64().unwrap_or(3);
            reminder::snooze(days)?;
            core.refresh_state(50);
            Ok(json!({ "snoozed_days": days }))
        }

        "clear_snooze" => {
            reminder::clear_snooze()?;
            core.refresh_state(50);
            Ok(json!({ "cleared": true }))
        }

        "test_reminder_notification" => {
            let cfg = TakeoutConfig::load();
            let settings = GuiSettings::load();
            let hist = RunHistory::load();
            let st = reminder::compute_status(&cfg, &settings, &hist);
            let body = match st.days_since_last {
                Some(d) => format!("Test reminder: last Takeout backup was {d} days ago ({}).", cfg.products.join(", ")),
                None => format!("Test reminder: time to run your Google Takeout backup ({}).", cfg.products.join(", ")),
            };
            notify::send("Time for your monthly Google Takeout", &body, false);
            Ok(json!({ "sent": true }))
        }

        "read_unit_file" => {
            let path = args["path"].as_str().unwrap_or("");
            let content = std::fs::read_to_string(path)
                .unwrap_or_else(|_| "(Unit file not generated yet — click Sync Timer)".into());
            Ok(json!({ "content": content }))
        }

        "open_latch" => {
            let query = args["autotype_query"].as_str().filter(|s| !s.trim().is_empty());
            desktop::open_latch(query, args["password_only"].as_bool() == Some(true))?;
            Ok(json!({ "opened": true }))
        }

        other => bail!("unknown command '{other}'"),
    }
}
