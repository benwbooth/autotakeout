//! Subprocess orchestration for `autotakeout.py` and Cairn (`cairn-cli`):
//! - Streams live stdout/stderr into a ring log buffer
//! - Parses `@@AUTOTAKEOUT_EVENT` JSON lines for phases, Gmail countdowns,
//!   smooth download progress, and interactive prompt requests
//! - Chains Takeout downloads/extraction seamlessly into Cairn backup & check
//! - Sends `SIGUSR1` for instant "Check Gmail Now" wake-ups while polling
//! - Sends `SIGINT` for graceful stop/cleanup
//! - Independently manages FUSE snapshot mount

use crate::cairn::{self, CairnInfo};
use crate::config::{self, GuiSettings, TakeoutConfig};
use anyhow::{anyhow, bail, Result};
use chrono::Utc;
use parking_lot::Mutex;
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::io::{BufRead, BufReader, Write};
use std::process::{Child, ChildStdin, Command, Stdio};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;
use std::time::Duration;

const MAX_LOG_LINES: usize = 2000;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PromptRequest {
    pub id: u64,
    pub kind: String, // "password" | "enter" | "yes_no" | "text"
    pub title: String,
    pub message: String,
    pub secret: bool,
    pub default: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct RunState {
    pub active: bool,
    pub kind: String, // "takeout" | "backup" | "verify" | "login" | "prune" | "extract"
    pub label: String,
    pub phase: String, // "starting" | "b2" | "gmail" | "browser" | "checking_email" | "waiting_email" | "resolving" | "downloading" | "extracting" | "backup" | "verifying" | "complete" | "error" | "stopped"
    pub phase_detail: String,
    pub started_at: i64,
    pub ended_at: i64,
    pub waiting_email: bool,
    pub poll_seconds: u64,
    pub next_check_unix: i64,
    pub email_subject: String,
    pub link_count: usize,
    pub download_filename: String,
    pub download_index: usize,
    pub download_total: usize,
    pub download_received: u64,
    pub download_total_bytes: u64,
    /// Archive being extracted, its number (1-based) of `extract_total`,
    /// how many are finished, and that archive's percentage.
    pub extract_filename: String,
    pub extract_index: usize,
    pub extract_done: usize,
    pub extract_total: usize,
    pub extract_percent: f64,
    pub attention_message: String,
    pub exit_status: String, // "" | "success" | "error" | "stopped"
    pub error_message: String,
    pub mount_active: bool,
    pub mount_snapshot: String,
    /// A Takeout run was stopped (or failed) before it finished: Start picks
    /// it up where it left off, so the UI says "Resume Takeout Run".
    pub resumable: bool,
}

#[derive(Debug, Clone, Default, Serialize, Deserialize)]
pub struct TakeoutRunOptions {
    pub new_export: bool,
    pub force_login: bool,
    pub force_clean_raw: bool,
    pub skip_extract: bool,
    pub skip_restic: bool,
}

pub trait RunnerObserver: Send + Sync + 'static {
    fn on_run_changed(&self, state: &RunState);
    fn on_log_changed(&self, log: &str);
    fn on_prompt_changed(&self, prompt: Option<&PromptRequest>);
    fn on_email_ready(&self, subject: &str, link_count: usize);
    fn on_attention(&self, title: &str, message: &str);
    fn on_run_finished(
        &self,
        kind: &str,
        started_at: i64,
        status: &str,
        summary: &str,
        counts_as_backup: bool,
    );
}

struct ActiveProc {
    pid: u32,
    stdin: Option<ChildStdin>,
    cancel_requested: bool,
}

struct ServiceProc {
    pid: u32,
    child: Child,
}

#[derive(Clone)]
struct CairnFollowup {
    repo_id: String,
    plan_id: String,
    merged_path: std::path::PathBuf,
    verify: bool,
    check_subset: String,
    full_check: bool,
}

pub struct Runner {
    state: Mutex<RunState>,
    log_lines: Mutex<Vec<String>>,
    prompt: Mutex<Option<PromptRequest>>,
    prompt_seq: Mutex<u64>,
    /// The app is quitting: runs end, but a Takeout run is resumed at the next start.
    shutting_down: AtomicBool,
    /// The run's process was killed by a signal nobody here sent (logout,
    /// reboot, OOM): the run is resumed at the next start, like quitting.
    interrupted: AtomicBool,
    active_proc: Mutex<Option<ActiveProc>>,
    mount_proc: Mutex<Option<ServiceProc>>,
    observer: Arc<dyn RunnerObserver>,
}

impl Runner {
    pub fn new(observer: Arc<dyn RunnerObserver>) -> Arc<Self> {
        Arc::new(Self {
            state: Mutex::new(RunState { resumable: paused_run_path().is_file(), ..RunState::default() }),
            log_lines: Mutex::new(Vec::new()),
            prompt: Mutex::new(None),
            prompt_seq: Mutex::new(0),
            shutting_down: AtomicBool::new(false),
            interrupted: AtomicBool::new(false),
            active_proc: Mutex::new(None),
            mount_proc: Mutex::new(None),
            observer,
        })
    }

    pub fn snapshot_state(&self) -> RunState {
        self.state.lock().clone()
    }

    pub fn snapshot_prompt(&self) -> Option<PromptRequest> {
        self.prompt.lock().clone()
    }

    pub fn clear_log(&self) {
        self.log_lines.lock().clear();
        self.observer.on_log_changed("");
    }

    fn append_log(&self, line: &str) {
        let mut lines = self.log_lines.lock();
        lines.push(line.to_string());
        if lines.len() > MAX_LOG_LINES {
            let excess = lines.len() - MAX_LOG_LINES;
            lines.drain(0..excess);
        }
        let joined = lines.join("\n");
        drop(lines);
        self.observer.on_log_changed(&joined);
    }

    fn build_uv_command(extra_args: &[String]) -> Command {
        let script_dir = config::find_script_dir();
        let script = script_dir.join("autotakeout.py");
        // The packaged app ships a Python with the script's libraries
        // (AUTOTAKEOUT_PYTHON); a checkout runs it through uv instead.
        let mut cmd = match std::env::var_os("AUTOTAKEOUT_PYTHON").filter(|p| !p.is_empty()) {
            Some(python) => {
                let mut c = Command::new(python);
                c.arg(&script);
                c
            }
            None => {
                let mut c = Command::new("uv");
                c.arg("run").arg("--project").arg(&script_dir).arg(&script);
                c
            }
        };
        cmd.args(extra_args)
            .current_dir(&script_dir)
            .env("AUTOTAKEOUT_GUI", "1")
            .env("PYTHONUNBUFFERED", "1");
        cmd
    }

    pub fn start_takeout(
        self: &Arc<Self>,
        cfg: &TakeoutConfig,
        settings: &GuiSettings,
        mut opts: TakeoutRunOptions,
    ) -> Result<()> {
        // Resuming a stopped run keeps the choices it was started with.
        if !opts.new_export {
            if let Some(p) = Self::paused_takeout() {
                opts.force_clean_raw |= p.force_clean_raw;
                opts.skip_extract |= p.skip_extract;
                opts.skip_restic |= p.skip_restic;
            }
        }
        let cairn_info = cairn::inspect(cfg, settings);
        let run_backup = !opts.skip_restic && settings.restic_enabled;
        let use_cairn_backup = run_backup && cairn_info.using_cairn;

        let mut args: Vec<String> = Vec::new();
        args.push("--poll".into());
        args.push(settings.poll_seconds.to_string());
        args.push("--timeout".into());
        args.push("0".into());
        args.push("--downloader".into());
        args.push(settings.downloader.clone());

        if !cfg.products.is_empty() {
            args.push("--products".into());
            args.push(cfg.products.join(","));
        }
        if settings.create_export {
            args.push("--create-export".into());
        } else {
            args.push("--no-create-export".into());
        }
        if opts.new_export {
            args.push("--new-export".into());
        }
        if opts.force_login {
            args.push("--force-login".into());
        }
        if opts.force_clean_raw {
            args.push("--force".into());
        }
        if opts.skip_extract {
            args.push("--skip-extract".into());
        }

        // When Cairn handles the backup, pass --no-restic to autotakeout.py and
        // chain directly into `cairn run` + `cairn check` after extraction!
        let cairn_followup = if use_cairn_backup {
            args.push("--no-restic".into());
            Some(CairnFollowup {
                repo_id: cairn_info.effective_repo_id,
                plan_id: cairn_info.effective_plan_id,
                merged_path: cfg.resolved_merged_path(),
                verify: settings.verify_restic,
                check_subset: settings.restic_check_subset.clone(),
                full_check: settings.restic_full_check,
            })
        } else if !run_backup {
            args.push("--no-restic".into());
            None
        } else {
            args.push("--restic".into());
            if settings.verify_restic {
                args.push("--verify-restic".into());
                if settings.restic_full_check {
                    args.push("--restic-full-check".into());
                } else if !settings.restic_check_subset.trim().is_empty() {
                    args.push("--restic-check-subset".into());
                    args.push(settings.restic_check_subset.trim().to_string());
                }
                args.push("--restic-sample-count".into());
                args.push(settings.restic_sample_count.to_string());
            } else {
                args.push("--no-verify-restic".into());
            }
            None
        };

        let label = if use_cairn_backup {
            "Google Takeout + Cairn Backup"
        } else {
            "Google Takeout Run"
        };
        self.spawn_uv_main("takeout", label, args, true, cairn_followup)?;
        // Remembered until the run ends, so a restart (crash, logout, update)
        // picks the run up again instead of silently forgetting it.
        let resume = TakeoutRunOptions { new_export: false, force_login: false, ..opts };
        let _ = std::fs::create_dir_all(config::state_dir());
        let _ = std::fs::write(
            active_run_path(),
            json!({ "kind": "takeout", "started_at": Utc::now().timestamp(), "options": resume }).to_string(),
        );
        let _ = std::fs::remove_file(paused_run_path());
        {
            let mut st = self.state.lock();
            st.resumable = false;
            self.observer.on_run_changed(&st);
        }
        Ok(())
    }

    /// The Takeout run to pick up at start: the one still going when
    /// Autotakeout last closed, or else one whose export Google is still
    /// preparing (pending-export.json, written when the export is requested
    /// and removed when its email arrives), so the app goes back to waiting
    /// for that email instead of showing idle.
    pub fn interrupted_takeout() -> Option<TakeoutRunOptions> {
        if let Some(opts) = std::fs::read_to_string(active_run_path())
            .ok()
            .and_then(|raw| serde_json::from_str::<Value>(&raw).ok())
            .filter(|v| v["kind"].as_str() == Some("takeout"))
            .and_then(|v| serde_json::from_value(v["options"].clone()).ok())
        {
            return Some(opts);
        }
        let raw = std::fs::read_to_string(config::state_dir().join("pending-export.json")).ok()?;
        let v: Value = serde_json::from_str(&raw).ok()?;
        let requested = v["requested_at_unix"].as_f64()? as i64;
        let age = Utc::now().timestamp() - requested;
        (0..7 * 24 * 3600).contains(&age).then(TakeoutRunOptions::default)
    }

    /// The Takeout run the user stopped (or that failed) before finishing.
    /// Not resumed by itself; Start continues it.
    pub fn paused_takeout() -> Option<TakeoutRunOptions> {
        std::fs::read_to_string(paused_run_path())
            .ok()
            .and_then(|raw| serde_json::from_str::<Value>(&raw).ok())
            .and_then(|v| serde_json::from_value(v["options"].clone()).ok())
    }

    pub fn start_backup(
        self: &Arc<Self>,
        cfg: &TakeoutConfig,
        settings: &GuiSettings,
    ) -> Result<()> {
        let cairn_info = cairn::inspect(cfg, settings);
        if cairn_info.using_cairn {
            return self.spawn_cairn_backup(cfg, settings, cairn_info);
        }
        let mut args = vec!["backup".to_string()];
        if settings.verify_restic {
            args.push("--verify-restic".into());
            if settings.restic_full_check {
                args.push("--restic-full-check".into());
            } else if !settings.restic_check_subset.trim().is_empty() {
                args.push("--restic-check-subset".into());
                args.push(settings.restic_check_subset.trim().to_string());
            }
            args.push("--restic-sample-count".into());
            args.push(settings.restic_sample_count.to_string());
        } else {
            args.push("--no-verify-restic".into());
        }
        self.spawn_uv_main("backup", "Restic Backup", args, true, None)
    }

    pub fn start_verify(
        self: &Arc<Self>,
        cfg: &TakeoutConfig,
        settings: &GuiSettings,
        full: bool,
    ) -> Result<()> {
        let cairn_info = cairn::inspect(cfg, settings);
        if cairn_info.using_cairn {
            let mut args = vec!["check".to_string(), cairn_info.effective_repo_id];
            if full || settings.restic_full_check {
                args.push("--read-data-subset".into());
                args.push("100%".into());
            } else if !settings.restic_check_subset.trim().is_empty() {
                args.push("--read-data-subset".into());
                args.push(settings.restic_check_subset.trim().to_string());
            }
            return self.spawn_cairn_command(
                "verify",
                "Verify Backup via Cairn",
                "verifying",
                args,
                false,
            );
        }
        let mut args = vec!["verify".to_string()];
        if full || settings.restic_full_check {
            args.push("--restic-full-check".into());
        } else if !settings.restic_check_subset.trim().is_empty() {
            args.push("--restic-check-subset".into());
            args.push(settings.restic_check_subset.trim().to_string());
        }
        self.spawn_uv_main("verify", "Verify Restic Backup", args, false, None)
    }

    pub fn start_login(self: &Arc<Self>, cfg: &TakeoutConfig) -> Result<()> {
        let mut args = vec!["login".to_string()];
        if !cfg.credentials.trim().is_empty() {
            args.push("--credentials".into());
            args.push(cfg.credentials.trim().to_string());
        }
        self.spawn_uv_main("login", "Google & Gmail Login", args, false, None)
    }

    pub fn start_extract(self: &Arc<Self>) -> Result<()> {
        self.spawn_uv_main("extract", "Extract Archives", vec!["extract".into()], false, None)
    }

    pub fn start_prune(
        self: &Arc<Self>,
        cfg: &TakeoutConfig,
        settings: &GuiSettings,
        keep_last: u32,
        dry_run: bool,
    ) -> Result<()> {
        let cairn_info = cairn::inspect(cfg, settings);
        if cairn_info.using_cairn && !dry_run {
            let args = vec!["prune".to_string(), cairn_info.effective_repo_id];
            return self.spawn_cairn_command(
                "prune",
                "Prune Repository via Cairn",
                "backup",
                args,
                false,
            );
        }
        let mut args = vec![
            "prune".to_string(),
            "--keep-last".into(),
            keep_last.max(1).to_string(),
        ];
        if dry_run {
            args.push("--dry-run".into());
        } else {
            args.push("--yes".into());
        }
        let label = if dry_run {
            "Prune Preview (Dry Run)"
        } else {
            "Prune Old Snapshots"
        };
        self.spawn_uv_main("prune", label, args, false, None)
    }

    /// Synchronous helper for listing restic snapshots JSON (prefers Cairn when linked).
    pub fn fetch_snapshots_json(
        &self,
        cfg: &TakeoutConfig,
        settings: &GuiSettings,
        show_all: bool,
    ) -> Result<Value> {
        let cairn_info = cairn::inspect(cfg, settings);
        if cairn_info.using_cairn {
            return cairn::fetch_snapshots_json(&cairn_info.effective_repo_id);
        }
        let mut args = vec!["snapshots".to_string(), "--json".into()];
        if show_all {
            args.push("--all".into());
        }
        let mut cmd = Self::build_uv_command(&args);
        cmd.stdin(Stdio::null())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped());
        let out = cmd.output()?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr);
            let msg = err.trim();
            bail!(
                "{}",
                if msg.is_empty() {
                    "Failed to list restic snapshots."
                } else {
                    msg
                }
            );
        }
        let stdout = String::from_utf8_lossy(&out.stdout);
        let start = stdout
            .find('[')
            .ok_or_else(|| anyhow!("Unexpected restic snapshots output"))?;
        let val: Value = serde_json::from_str(&stdout[start..])?;
        Ok(val)
    }

    fn spawn_cairn_backup(
        self: &Arc<Self>,
        cfg: &TakeoutConfig,
        settings: &GuiSettings,
        cairn_info: CairnInfo,
    ) -> Result<()> {
        if self.active_proc.lock().is_some() {
            bail!("Another Autotakeout operation is already running.");
        }
        let followup = CairnFollowup {
            repo_id: cairn_info.effective_repo_id,
            plan_id: cairn_info.effective_plan_id,
            merged_path: cfg.resolved_merged_path(),
            verify: settings.verify_restic,
            check_subset: settings.restic_check_subset.clone(),
            full_check: settings.restic_full_check,
        };
        let started_at = Utc::now().timestamp();
        {
            let mut st = self.state.lock();
            let mount_active = st.mount_active;
            let mount_snapshot = st.mount_snapshot.clone();
            *st = RunState {
                active: true,
                kind: "backup".into(),
                label: "Cairn Backup".into(),
                phase: "backup".into(),
                phase_detail: "Starting Cairn backup…".into(),
                started_at,
                mount_active,
                mount_snapshot,
                ..Default::default()
            };
            self.observer.on_run_changed(&st);
        }
        self.append_log("── Backing up merged Takeout via Cairn ──");

        let this = Arc::clone(self);
        std::thread::Builder::new()
            .name("autotakeout-cairn-backup".into())
            .spawn(move || {
                let res = this.run_cairn_followup(&followup);
                this.finish_run("backup", "Cairn Backup", started_at, true, res);
            })?;
        Ok(())
    }

    fn spawn_cairn_command(
        self: &Arc<Self>,
        kind: &str,
        label: &str,
        phase: &str,
        args: Vec<String>,
        counts_as_backup: bool,
    ) -> Result<()> {
        if self.active_proc.lock().is_some() {
            bail!("Another Autotakeout operation is already running.");
        }
        let started_at = Utc::now().timestamp();
        {
            let mut st = self.state.lock();
            let mount_active = st.mount_active;
            let mount_snapshot = st.mount_snapshot.clone();
            *st = RunState {
                active: true,
                kind: kind.into(),
                label: label.into(),
                phase: phase.into(),
                phase_detail: format!("Running {label}…"),
                started_at,
                mount_active,
                mount_snapshot,
                ..Default::default()
            };
            self.observer.on_run_changed(&st);
        }
        self.append_log(&format!("── {label} ──"));

        let this = Arc::clone(self);
        let kind_s = kind.to_string();
        let label_s = label.to_string();
        std::thread::Builder::new()
            .name("autotakeout-cairn-cmd".into())
            .spawn(move || {
                let res = this.run_cairn_step(&args);
                this.finish_run(&kind_s, &label_s, started_at, counts_as_backup, res);
            })?;
        Ok(())
    }

    fn run_cairn_followup(&self, f: &CairnFollowup) -> Result<bool> {
        let plan_id = if f.plan_id.trim().is_empty() {
            self.append_log(&format!(
                "Creating manual \"Google Takeout\" backup plan in Cairn (repo: {})…",
                f.repo_id
            ));
            cairn::ensure_takeout_plan(&f.repo_id, &f.merged_path)?
        } else {
            f.plan_id.clone()
        };

        {
            let mut st = self.state.lock();
            st.phase = "backup".into();
            st.phase_detail = format!("Backing up via Cairn plan '{plan_id}'…");
            self.observer.on_run_changed(&st);
        }
        self.append_log(&format!("── Running Cairn plan: {plan_id} ──"));
        let cancelled = self.run_cairn_step(&["run".into(), plan_id])?;
        if cancelled {
            return Ok(true);
        }

        if f.verify {
            {
                let mut st = self.state.lock();
                st.phase = "verifying".into();
                st.phase_detail = format!("Verifying Cairn repo '{}'…", f.repo_id);
                self.observer.on_run_changed(&st);
            }
            let subset = if f.full_check {
                "100%".to_string()
            } else if f.check_subset.trim().is_empty() {
                "1%".to_string()
            } else {
                f.check_subset.trim().to_string()
            };
            self.append_log(&format!(
                "── Verifying Cairn repo '{}' (subset {subset}) ──",
                f.repo_id
            ));
            let cancelled = self.run_cairn_step(&[
                "check".into(),
                f.repo_id.clone(),
                "--read-data-subset".into(),
                subset,
            ])?;
            if cancelled {
                return Ok(true);
            }
        }
        Ok(false)
    }

    /// Runs a single `cairn-cli` command, streaming output into `log_lines`.
    /// Returns `Ok(true)` if cancelled by user, `Ok(false)` on clean success.
    fn run_cairn_step(&self, args: &[String]) -> Result<bool> {
        let mut cmd = cairn::build_cli_command(args)?;
        cmd.stdin(Stdio::null())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped());
        let mut child = cmd.spawn()?;
        let pid = child.id();
        let stdout = child.stdout.take().ok_or_else(|| anyhow!("no stdout"))?;
        let stderr = child.stderr.take().ok_or_else(|| anyhow!("no stderr"))?;

        *self.active_proc.lock() = Some(ActiveProc {
            pid,
            stdin: None,
            cancel_requested: false,
        });

        let last_err = Arc::new(Mutex::new(String::new()));
        let last_err_t = Arc::clone(&last_err);
        let obs_lines: Arc<Mutex<Vec<String>>> = Arc::new(Mutex::new(Vec::new()));
        let obs_lines_t = Arc::clone(&obs_lines);
        let stderr_handle = std::thread::spawn(move || {
            let reader = BufReader::new(stderr);
            for line in reader.lines().flatten() {
                let clean = line.trim().to_string();
                if !clean.is_empty() {
                    *last_err_t.lock() = clean.clone();
                    obs_lines_t.lock().push(clean);
                }
            }
        });

        let mut last_out = String::new();
        for line in BufReader::new(stdout).lines().flatten() {
            if !line.trim().is_empty() {
                last_out = line.clone();
            }
            self.append_log(&line);
        }

        let exit = child.wait();
        let _ = stderr_handle.join();
        for err_line in obs_lines.lock().iter() {
            self.append_log(err_line);
        }

        let cancelled = {
            let mut ap = self.active_proc.lock();
            let c = ap.as_ref().map(|p| p.cancel_requested).unwrap_or(false);
            *ap = None;
            c
        };

        if cancelled {
            return Ok(true);
        }
        let ok = exit.as_ref().map(|s| s.success()).unwrap_or(false);
        if !ok && exit.as_ref().map(killed_by_signal).unwrap_or(false) {
            self.interrupted.store(true, Ordering::SeqCst);
        }
        if !ok {
            let err_str = last_err.lock().clone();
            let msg = if !err_str.is_empty() {
                err_str
            } else if !last_out.trim().is_empty() {
                last_out.trim().to_string()
            } else {
                format!(
                    "Cairn exited with code {}",
                    exit.ok().and_then(|s| s.code()).unwrap_or(-1)
                )
            };
            bail!("{msg}");
        }
        Ok(false)
    }

    fn finish_run(
        &self,
        kind: &str,
        label: &str,
        started_at: i64,
        counts_as_backup: bool,
        res: Result<bool>,
    ) {
        *self.active_proc.lock() = None;
        *self.prompt.lock() = None;
        self.observer.on_prompt_changed(None);
        // A finished run is forgotten; a stopped or failed one becomes the
        // paused run that Start resumes (not resumed by itself at launch).
        // Quitting keeps active-run.json so the next launch carries on.
        let mut resumable = None;
        let interrupted = self.interrupted.swap(false, Ordering::SeqCst);
        if kind == "takeout" && interrupted && !self.shutting_down.load(Ordering::SeqCst) {
            // Killed from outside (a reboot or logout usually takes the app
            // down next): keep active-run.json so the next start resumes it,
            // and offer Resume meanwhile in case the app itself lives on.
            if std::fs::copy(active_run_path(), paused_run_path()).is_ok() {
                resumable = Some(true);
            }
        } else if kind == "takeout" && !self.shutting_down.load(Ordering::SeqCst) {
            if matches!(res, Ok(false)) {
                let _ = std::fs::remove_file(active_run_path());
                let _ = std::fs::remove_file(paused_run_path());
                resumable = Some(false);
            } else if std::fs::rename(active_run_path(), paused_run_path()).is_ok() {
                resumable = Some(true);
            }
        }

        let (status, summary, phase, err_msg) = match res {
            Ok(true) => ("stopped", format!("{label} stopped"), "stopped", String::new()),
            Ok(false) => (
                "success",
                format!("{label} completed successfully"),
                "complete",
                String::new(),
            ),
            Err(e) => {
                let msg = format!("{e:#}");
                ("error", msg.clone(), "error", msg)
            }
        };

        {
            let mut st = self.state.lock();
            st.active = false;
            st.waiting_email = false;
            st.next_check_unix = 0;
            st.ended_at = Utc::now().timestamp();
            st.phase = phase.into();
            st.phase_detail = summary.clone();
            st.exit_status = status.into();
            st.error_message = err_msg;
            st.attention_message.clear();
            if let Some(r) = resumable {
                st.resumable = r;
            }
            self.observer.on_run_changed(&st);
        }

        self.observer
            .on_run_finished(kind, started_at, status, &summary, counts_as_backup);
    }

    fn spawn_uv_main(
        self: &Arc<Self>,
        kind: &str,
        label: &str,
        args: Vec<String>,
        counts_as_backup: bool,
        cairn_followup: Option<CairnFollowup>,
    ) -> Result<()> {
        {
            let guard = self.active_proc.lock();
            if guard.is_some() {
                bail!("Another Autotakeout operation is already running.");
            }
        }

        let mut cmd = Self::build_uv_command(&args);
        cmd.stdin(Stdio::piped())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped());

        let mut child = cmd.spawn().map_err(|e| {
            anyhow!("Failed to launch uv / autotakeout.py: {e}. Ensure `uv` is installed and on PATH.")
        })?;
        let pid = child.id();
        let stdin = child.stdin.take();
        let stdout = child.stdout.take().ok_or_else(|| anyhow!("no stdout"))?;
        let stderr = child.stderr.take().ok_or_else(|| anyhow!("no stderr"))?;

        let started_at = Utc::now().timestamp();
        {
            *self.active_proc.lock() = Some(ActiveProc {
                pid,
                stdin,
                cancel_requested: false,
            });
            *self.prompt.lock() = None;
            let mut st = self.state.lock();
            let mount_active = st.mount_active;
            let mount_snapshot = st.mount_snapshot.clone();
            *st = RunState {
                active: true,
                kind: kind.into(),
                label: label.into(),
                phase: "starting".into(),
                phase_detail: format!("Starting {label}…"),
                started_at,
                mount_active,
                mount_snapshot,
                ..Default::default()
            };
            self.observer.on_run_changed(&st);
        }
        self.observer.on_prompt_changed(None);
        self.append_log(&format!("── {label} ──"));

        let this_err = Arc::clone(self);
        let stderr_handle = std::thread::spawn(move || {
            let reader = BufReader::new(stderr);
            let mut last_err = String::new();
            for line in reader.lines().flatten() {
                if !line.trim().is_empty() {
                    last_err = line.clone();
                }
                this_err.append_log(&line);
            }
            last_err
        });

        let this = Arc::clone(self);
        let kind_owned = kind.to_string();
        let label_owned = label.to_string();
        std::thread::Builder::new()
            .name("autotakeout-runner".into())
            .spawn(move || {
                let reader = BufReader::new(stdout);
                let mut last_line = String::new();
                for line in reader.lines().flatten() {
                    if let Some(json_str) = line.strip_prefix("@@AUTOTAKEOUT_EVENT ") {
                        this.handle_gui_event(json_str);
                    } else {
                        if !line.trim().is_empty() {
                            last_line = line.clone();
                        }
                        this.parse_plain_line(&line);
                        this.append_log(&line);
                    }
                }

                let exit = child.wait();
                let last_stderr = stderr_handle.join().unwrap_or_default();

                let cancelled = {
                    let mut ap = this.active_proc.lock();
                    let c = ap.as_ref().map(|p| p.cancel_requested).unwrap_or(false);
                    *ap = None;
                    c
                };
                *this.prompt.lock() = None;
                this.observer.on_prompt_changed(None);

                let ok = exit.as_ref().map(|s| s.success()).unwrap_or(false);
                if cancelled {
                    this.finish_run(&kind_owned, &label_owned, started_at, counts_as_backup, Ok(true));
                    return;
                }
                if !ok && exit.as_ref().map(killed_by_signal).unwrap_or(false) {
                    this.interrupted.store(true, Ordering::SeqCst);
                }
                if !ok {
                    let detail = if !last_stderr.trim().is_empty() {
                        last_stderr.trim().to_string()
                    } else if !last_line.trim().is_empty() {
                        last_line.trim().to_string()
                    } else {
                        format!(
                            "Exited with code {}",
                            exit.ok().and_then(|s| s.code()).unwrap_or(-1)
                        )
                    };
                    this.finish_run(
                        &kind_owned,
                        &label_owned,
                        started_at,
                        counts_as_backup,
                        Err(anyhow!(detail)),
                    );
                    return;
                }

                // If Cairn handles the backup stage, run `cairn run` + `cairn check` now!
                if let Some(followup) = cairn_followup {
                    let res = this.run_cairn_followup(&followup);
                    this.finish_run(&kind_owned, &label_owned, started_at, counts_as_backup, res);
                } else {
                    this.finish_run(&kind_owned, &label_owned, started_at, counts_as_backup, Ok(false));
                }
            })?;

        Ok(())
    }

    fn handle_gui_event(&self, raw: &str) {
        let Ok(v) = serde_json::from_str::<Value>(raw) else {
            return;
        };
        let ev = v["event"].as_str().unwrap_or("");
        match ev {
            "phase" => {
                let phase = v["phase"].as_str().unwrap_or("");
                let detail = v["detail"].as_str().unwrap_or("");
                let mut st = self.state.lock();
                st.phase = phase.into();
                st.phase_detail = detail.into();
                st.waiting_email = phase == "waiting_email";
                if phase != "waiting_email" {
                    st.next_check_unix = 0;
                }
                if let Some(t) = v["total"].as_u64() {
                    st.download_total = t as usize;
                }
                self.observer.on_run_changed(&st);
            }
            "wait_poll" => {
                let secs = v["seconds"].as_u64().unwrap_or(300);
                let next = v["next_check_unix"].as_i64().unwrap_or(0);
                let mut st = self.state.lock();
                st.phase = "waiting_email".into();
                st.waiting_email = true;
                st.poll_seconds = secs;
                st.next_check_unix = next;
                st.phase_detail = "Waiting for Takeout email from Google…".into();
                self.observer.on_run_changed(&st);
            }
            "email_ready" => {
                let subject = v["subject"].as_str().unwrap_or("").to_string();
                let count = v["link_count"].as_u64().unwrap_or(0) as usize;
                {
                    let mut st = self.state.lock();
                    st.waiting_email = false;
                    st.next_check_unix = 0;
                    st.email_subject = subject.clone();
                    st.link_count = count;
                    self.observer.on_run_changed(&st);
                }
                // Every run (and every resume) finds the same email again;
                // only announce an email the first time it is seen.
                let message_id = v["message_id"].as_str().unwrap_or("");
                if first_sighting_of_email(message_id) {
                    self.observer.on_email_ready(&subject, count);
                }
            }
            "download_progress" => {
                let mut st = self.state.lock();
                st.phase = "downloading".into();
                st.download_filename = v["filename"].as_str().unwrap_or("").into();
                st.download_index = v["index"].as_u64().unwrap_or(0) as usize;
                st.download_total = v["total"].as_u64().unwrap_or(0) as usize;
                st.download_received = v["received"].as_u64().unwrap_or(0);
                st.download_total_bytes = v["total_bytes"].as_u64().unwrap_or(0);
                st.phase_detail = if st.download_total > 0 {
                    format!(
                        "Downloading {} ({}/{})",
                        st.download_filename, st.download_index, st.download_total
                    )
                } else {
                    format!("Downloading {}", st.download_filename)
                };
                self.observer.on_run_changed(&st);
            }
            "extract_progress" => {
                let mut st = self.state.lock();
                st.extract_filename = v["filename"].as_str().unwrap_or("").into();
                st.extract_index = v["index"].as_u64().unwrap_or(0) as usize;
                st.extract_done = v["done"].as_u64().unwrap_or(0) as usize;
                st.extract_total = v["total"].as_u64().unwrap_or(0) as usize;
                st.extract_percent = v["percent"].as_f64().unwrap_or(0.0);
                if st.phase == "extracting" {
                    st.phase_detail = if st.extract_done >= st.extract_total && st.extract_total > 0 {
                        format!("Extracted {} archive(s)", st.extract_total)
                    } else {
                        format!(
                            "Extracting {} ({}/{})",
                            st.extract_filename, st.extract_index, st.extract_total
                        )
                    };
                }
                self.observer.on_run_changed(&st);
            }
            "attention" => {
                let title = v["title"].as_str().unwrap_or("Action Needed");
                let msg = v["message"].as_str().unwrap_or("");
                {
                    let mut st = self.state.lock();
                    st.attention_message = msg.into();
                    self.observer.on_run_changed(&st);
                }
                self.observer.on_attention(title, msg);
            }
            "prompt" => {
                let id = {
                    let mut seq = self.prompt_seq.lock();
                    *seq += 1;
                    *seq
                };
                let req = PromptRequest {
                    id,
                    kind: v["kind"].as_str().unwrap_or("text").into(),
                    title: v["title"].as_str().unwrap_or("Input Required").into(),
                    message: v["message"].as_str().unwrap_or("").into(),
                    secret: v["secret"].as_bool().unwrap_or(false),
                    default: v["default"].as_str().unwrap_or("").into(),
                };
                *self.prompt.lock() = Some(req.clone());
                self.observer.on_prompt_changed(Some(&req));
                self.observer.on_attention(&req.title, &req.message);
            }
            "prompt_resolved" => {
                *self.prompt.lock() = None;
                {
                    let mut st = self.state.lock();
                    st.attention_message.clear();
                    self.observer.on_run_changed(&st);
                }
                self.observer.on_prompt_changed(None);
            }
            _ => {}
        }
    }

    fn parse_plain_line(&self, line: &str) {
        let trimmed = line.trim();
        let mut st = self.state.lock();
        let mut changed = false;
        if trimmed.starts_with("extracting ") || trimmed.starts_with("extracted ") {
            if st.phase == "downloading" || st.phase == "starting" {
                st.phase_detail = trimmed.to_string();
                changed = true;
            }
        } else if trimmed.starts_with("Verifying restic") || trimmed.starts_with("Running restic check") {
            st.phase = "verifying".into();
            st.phase_detail = trimmed.to_string();
            changed = true;
        }
        if changed {
            self.observer.on_run_changed(&st);
        }
    }

    pub fn respond_prompt(&self, answer: &str) -> Result<()> {
        let mut ap = self.active_proc.lock();
        let proc = ap
            .as_mut()
            .ok_or_else(|| anyhow!("No active operation waiting for input"))?;
        let stdin = proc
            .stdin
            .as_mut()
            .ok_or_else(|| anyhow!("Operation input stream closed"))?;
        let clean = answer.replace(['\r', '\n'], "");
        writeln!(stdin, "{clean}")?;
        stdin.flush()?;
        drop(ap);

        *self.prompt.lock() = None;
        self.observer.on_prompt_changed(None);
        Ok(())
    }

    pub fn check_gmail_now(&self) -> Result<()> {
        let pid = {
            let ap = self.active_proc.lock();
            ap.as_ref().map(|p| p.pid)
        };
        let Some(pid) = pid else {
            bail!("No Takeout run is currently waiting on Gmail.");
        };
        #[cfg(unix)]
        unsafe {
            libc::kill(pid as libc::pid_t, libc::SIGUSR1);
        }
        Ok(())
    }

    pub fn stop_main(&self) -> Result<()> {
        let pid = {
            let mut ap = self.active_proc.lock();
            if let Some(p) = ap.as_mut() {
                p.cancel_requested = true;
                Some(p.pid)
            } else {
                None
            }
        };
        let Some(pid) = pid else {
            return Ok(());
        };
        self.append_log("── Stopping operation… ──");
        send_sigint_then_sigterm(pid);
        Ok(())
    }

    // ========================================================================
    // Independent FUSE mount helper
    // ========================================================================

    pub fn start_mount(self: &Arc<Self>, snapshot_id: Option<&str>) -> Result<()> {
        if self.mount_proc.lock().is_some() {
            bail!("A restic snapshot is already mounted.");
        }
        let mut args = vec!["mount".to_string()];
        let snap_label = snapshot_id
            .map(str::trim)
            .filter(|s| !s.is_empty())
            .unwrap_or("latest")
            .to_string();
        if snap_label != "latest" {
            args.push(snap_label.clone());
        }
        let mut cmd = Self::build_uv_command(&args);
        cmd.stdin(Stdio::null())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped());
        let mut child = cmd.spawn()?;
        let pid = child.id();
        let stdout = child.stdout.take();
        let stderr = child.stderr.take();

        *self.mount_proc.lock() = Some(ServiceProc { pid, child });
        {
            let mut st = self.state.lock();
            st.mount_active = true;
            st.mount_snapshot = snap_label.clone();
            self.observer.on_run_changed(&st);
        }
        self.append_log(&format!("── Mounting snapshot {snap_label} ──"));

        let this = Arc::clone(self);
        std::thread::spawn(move || {
            if let Some(err) = stderr {
                let t2 = Arc::clone(&this);
                std::thread::spawn(move || {
                    for line in BufReader::new(err).lines().flatten() {
                        t2.append_log(&format!("[mount] {line}"));
                    }
                });
            }
            if let Some(out) = stdout {
                for line in BufReader::new(out).lines().flatten() {
                    this.append_log(&format!("[mount] {line}"));
                }
            }
            if let Some(mut sp) = this.mount_proc.lock().take() {
                let _ = sp.child.wait();
            }
            let mut st = this.state.lock();
            st.mount_active = false;
            st.mount_snapshot.clear();
            this.observer.on_run_changed(&st);
            this.append_log("── Snapshot unmounted ──");
        });
        Ok(())
    }

    pub fn stop_mount(&self) {
        let pid = self.mount_proc.lock().as_ref().map(|p| p.pid);
        if let Some(pid) = pid {
            send_sigint_then_sigterm(pid);
        }
    }

    /// Autotakeout is quitting: stop everything. Quitting pauses a Takeout
    /// run rather than cancelling it: it is resumed at the next start (only
    /// Stop Run cancels one).
    pub fn shutdown_all(&self) {
        self.shutting_down.store(true, Ordering::SeqCst);
        let _ = self.stop_main();
        self.stop_mount();
    }
}

/// A run that ended from a signal (or Python's exit code for one) that
/// Stop Run did not send: SIGTERM/SIGHUP at logout or shutdown, SIGKILL
/// from the OOM killer.
fn killed_by_signal(status: &std::process::ExitStatus) -> bool {
    #[cfg(unix)]
    {
        use std::os::unix::process::ExitStatusExt;
        if status.signal().is_some() {
            return true;
        }
    }
    matches!(status.code(), Some(129 | 130 | 137 | 143))
}

fn send_sigint_then_sigterm(pid: u32) {
    #[cfg(unix)]
    {
        unsafe {
            libc::kill(pid as libc::pid_t, libc::SIGINT);
        }
        std::thread::spawn(move || {
            std::thread::sleep(Duration::from_secs(4));
            unsafe {
                if libc::kill(pid as libc::pid_t, 0) == 0 {
                    libc::kill(pid as libc::pid_t, libc::SIGTERM);
                }
            }
        });
    }
    #[cfg(not(unix))]
    {
        let _ = pid;
    }
}

fn active_run_path() -> std::path::PathBuf {
    config::state_dir().join("active-run.json")
}

fn announced_email_path() -> std::path::PathBuf {
    config::state_dir().join("announced-email-id")
}

/// True the first time a Takeout email id is seen (and remembers it). An
/// empty id (older script) always counts as new.
fn first_sighting_of_email(message_id: &str) -> bool {
    if message_id.is_empty() {
        return true;
    }
    let path = announced_email_path();
    if std::fs::read_to_string(&path).map(|s| s.trim() == message_id).unwrap_or(false) {
        return false;
    }
    let _ = std::fs::create_dir_all(config::state_dir());
    let _ = std::fs::write(&path, message_id);
    true
}

fn paused_run_path() -> std::path::PathBuf {
    config::state_dir().join("paused-run.json")
}

pub fn run_state_json(st: &RunState) -> String {
    serde_json::to_string(st).unwrap_or_else(|_| "{}".into())
}

pub fn prompt_json(p: Option<&PromptRequest>) -> String {
    match p {
        Some(req) => serde_json::to_string(req).unwrap_or_else(|_| "{}".into()),
        None => json!({}).to_string(),
    }
}
