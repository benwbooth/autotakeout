//! Configuration, state inspection, run history, and path helpers.
//!
//! 100% compatible with `autotakeout.py`'s `~/.config/autotakeout/config.json`
//! and `~/.local/state/autotakeout/` files without exposing stored secrets.

use anyhow::{Context, Result};
use chrono::Utc;
use serde::{Deserialize, Serialize};
use serde_json::{json, Map, Value};
use std::fs;
use std::path::{Path, PathBuf};
use std::time::UNIX_EPOCH;

#[cfg(unix)]
use std::os::unix::fs::PermissionsExt;

pub fn home_dir() -> PathBuf {
    std::env::var_os("HOME")
        .map(PathBuf::from)
        .unwrap_or_else(|| PathBuf::from("/tmp"))
}

pub fn config_dir() -> PathBuf {
    let base = std::env::var_os("XDG_CONFIG_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .unwrap_or_else(|| home_dir().join(".config"));
    base.join("autotakeout")
}

pub fn state_dir() -> PathBuf {
    let base = std::env::var_os("XDG_STATE_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .unwrap_or_else(|| home_dir().join(".local/state"));
    base.join("autotakeout")
}

pub fn config_file() -> PathBuf {
    config_dir().join("config.json")
}

pub fn gui_settings_file() -> PathBuf {
    config_dir().join("gui.json")
}

pub fn history_file() -> PathBuf {
    state_dir().join("gui-history.json")
}

pub fn secrets_file() -> PathBuf {
    state_dir().join("secrets.json")
}

pub fn pending_export_file() -> PathBuf {
    state_dir().join("pending-export.json")
}

pub fn links_file() -> PathBuf {
    state_dir().join("links.json")
}

pub fn default_token_file() -> PathBuf {
    state_dir().join("gmail-token.json")
}

pub fn default_profile_dir() -> PathBuf {
    state_dir().join("browser-profile")
}

pub fn default_restic_password_file() -> PathBuf {
    state_dir().join("restic-password")
}

pub fn hearth_settings_file() -> PathBuf {
    let base = std::env::var_os("XDG_CONFIG_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .unwrap_or_else(|| home_dir().join(".config"));
    base.join("hearth/settings.json")
}

pub fn systemd_user_dir() -> PathBuf {
    if let Some(d) = std::env::var_os("AUTOTAKEOUT_SYSTEMD_DIR") {
        if !d.is_empty() {
            return PathBuf::from(d);
        }
    }
    let base = std::env::var_os("XDG_CONFIG_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .unwrap_or_else(|| home_dir().join(".config"));
    base.join("systemd/user")
}

/// Locate the directory holding `autotakeout.py` and `pyproject.toml`.
pub fn find_script_dir() -> PathBuf {
    if let Ok(d) = std::env::var("AUTOTAKEOUT_SCRIPT_DIR") {
        let p = PathBuf::from(d);
        if p.join("autotakeout.py").exists() {
            return p;
        }
    }
    if let Ok(exe) = std::env::current_exe() {
        if let Some(bin_dir) = exe.parent() {
            for rel in [
                PathBuf::from("../share/autotakeout"),
                PathBuf::from("../.."),
                PathBuf::from("."),
            ] {
                let cand = bin_dir.join(rel);
                if cand.join("autotakeout.py").exists() {
                    return cand.canonicalize().unwrap_or(cand);
                }
            }
        }
    }
    if let Ok(cwd) = std::env::current_dir() {
        if cwd.join("autotakeout.py").exists() {
            return cwd;
        }
    }
    PathBuf::from(env!("CARGO_MANIFEST_DIR"))
}

pub fn expand_tilde(raw: &str) -> PathBuf {
    let s = raw.trim();
    if s == "~" {
        return home_dir();
    }
    if let Some(rest) = s.strip_prefix("~/") {
        return home_dir().join(rest);
    }
    PathBuf::from(s)
}

fn write_private_json(path: &Path, content: &str) -> Result<()> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)?;
    }
    fs::write(path, content)?;
    #[cfg(unix)]
    {
        let _ = fs::set_permissions(path, fs::Permissions::from_mode(0o600));
    }
    Ok(())
}

// ============================================================================
// Takeout config (`~/.config/autotakeout/config.json`)
// ============================================================================

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct TakeoutConfig {
    pub credentials: String,
    pub token: String,
    pub browser: String,
    pub profile: String,
    pub raw: String,
    pub merged: String,
    pub products: Vec<String>,
    pub restic_repo: String,
    pub restic_password_file: String,
    pub b2_bucket: String,
    pub b2_prefix: String,
}

impl Default for TakeoutConfig {
    fn default() -> Self {
        Self {
            credentials: String::new(),
            token: default_token_file().to_string_lossy().into_owned(),
            browser: String::new(),
            profile: default_profile_dir().to_string_lossy().into_owned(),
            raw: "data/raw".into(),
            merged: "data/merged".into(),
            products: vec![
                "Google Photos".into(),
                "Mail".into(),
                "Drive".into(),
            ],
            restic_repo: String::new(),
            restic_password_file: default_restic_password_file().to_string_lossy().into_owned(),
            b2_bucket: String::new(),
            b2_prefix: "autotakeout-restic".into(),
        }
    }
}

impl TakeoutConfig {
    pub fn load() -> Self {
        let mut cfg = Self::default();
        let Ok(raw) = fs::read_to_string(config_file()) else {
            return cfg;
        };
        let Ok(Value::Object(map)) = serde_json::from_str::<Value>(&raw) else {
            return cfg;
        };
        let get_str = |k: &str| {
            map.get(k)
                .and_then(|v| v.as_str())
                .map(str::to_string)
        };
        if let Some(v) = get_str("credentials") {
            cfg.credentials = v;
        }
        if let Some(v) = get_str("token") {
            cfg.token = v;
        }
        if let Some(v) = get_str("browser") {
            cfg.browser = v;
        }
        if let Some(v) = get_str("profile") {
            cfg.profile = v;
        }
        if let Some(v) = get_str("raw") {
            cfg.raw = v;
        }
        if let Some(v) = get_str("merged") {
            cfg.merged = v;
        }
        if let Some(arr) = map.get("products").and_then(|v| v.as_array()) {
            let items: Vec<String> = arr
                .iter()
                .filter_map(|x| x.as_str().map(str::to_string))
                .collect();
            if !items.is_empty() {
                cfg.products = items;
            }
        }
        if let Some(v) = get_str("restic_repo") {
            cfg.restic_repo = v;
        }
        if let Some(v) = get_str("restic_password_file") {
            cfg.restic_password_file = v;
        }
        if let Some(v) = get_str("b2_bucket") {
            cfg.b2_bucket = v;
        }
        if let Some(v) = get_str("b2_prefix") {
            cfg.b2_prefix = v;
        }
        cfg
    }

    pub fn save(&self) -> Result<()> {
        let mut map: Map<String, Value> = fs::read_to_string(config_file())
            .ok()
            .and_then(|t| serde_json::from_str::<Value>(&t).ok())
            .and_then(|v| v.as_object().cloned())
            .unwrap_or_default();

        let put_opt = |m: &mut Map<String, Value>, k: &str, v: &str| {
            let t = v.trim();
            if t.is_empty() {
                m.remove(k);
            } else {
                m.insert(k.into(), Value::String(t.into()));
            }
        };

        put_opt(&mut map, "credentials", &self.credentials);
        put_opt(&mut map, "token", &self.token);
        put_opt(&mut map, "browser", &self.browser);
        put_opt(&mut map, "profile", &self.profile);
        put_opt(&mut map, "raw", &self.raw);
        put_opt(&mut map, "merged", &self.merged);
        if !self.products.is_empty() {
            map.insert(
                "products".into(),
                Value::Array(self.products.iter().cloned().map(Value::String).collect()),
            );
            map.insert("products_version".into(), json!(2));
        }
        put_opt(&mut map, "restic_repo", &self.restic_repo);
        put_opt(&mut map, "restic_password_file", &self.restic_password_file);
        put_opt(&mut map, "b2_bucket", &self.b2_bucket);
        put_opt(
            &mut map,
            "b2_prefix",
            if self.b2_prefix.trim().is_empty() {
                "autotakeout-restic"
            } else {
                self.b2_prefix.trim()
            },
        );

        let text = serde_json::to_string_pretty(&Value::Object(map))? + "\n";
        write_private_json(&config_file(), &text)
            .with_context(|| format!("writing {}", config_file().display()))
    }

    pub fn resolved_raw_path(&self) -> PathBuf {
        let p = expand_tilde(&self.raw);
        if p.is_absolute() {
            p
        } else {
            find_script_dir().join(p)
        }
    }

    pub fn resolved_merged_path(&self) -> PathBuf {
        let p = expand_tilde(&self.merged);
        if p.is_absolute() {
            p
        } else {
            find_script_dir().join(p)
        }
    }
}

// ============================================================================
// GUI settings (`~/.config/autotakeout/gui.json`)
// ============================================================================

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(default)]
pub struct GuiSettings {
    pub appearance: String,
    pub close_to_tray: bool,
    pub minimize_to_tray: bool,
    pub notify_email_ready: bool,
    pub notify_attention: bool,
    pub notify_complete: bool,
    pub notify_error: bool,
    pub poll_seconds: u64,
    pub downloader: String,
    pub create_export: bool,
    pub restic_enabled: bool,
    pub verify_restic: bool,
    pub restic_check_subset: String,
    pub restic_full_check: bool,
    pub restic_sample_count: u32,
    pub reminder_enabled: bool,
    pub reminder_interval_days: u32,
    pub reminder_time: String,
    pub auto_sync_timer: bool,
    /// "auto" (use Cairn when a repo is linked), "cairn", or "direct" (autotakeout.py restic).
    pub backup_backend: String,
    /// Optional explicit Cairn repository id (auto-matched when blank).
    pub cairn_repo_id: String,
    /// Optional explicit Cairn backup plan id (auto-matched when blank).
    pub cairn_plan_id: String,
}

impl Default for GuiSettings {
    fn default() -> Self {
        Self {
            appearance: "auto".into(),
            close_to_tray: true,
            minimize_to_tray: false,
            notify_email_ready: true,
            notify_attention: true,
            notify_complete: true,
            notify_error: true,
            poll_seconds: 300,
            downloader: "auto".into(),
            create_export: true,
            restic_enabled: true,
            verify_restic: true,
            restic_check_subset: "1%".into(),
            restic_full_check: false,
            restic_sample_count: 5,
            reminder_enabled: true,
            reminder_interval_days: 30,
            reminder_time: "10:00".into(),
            auto_sync_timer: true,
            backup_backend: "auto".into(),
            cairn_repo_id: String::new(),
            cairn_plan_id: String::new(),
        }
    }
}

impl GuiSettings {
    pub fn load() -> Self {
        fs::read_to_string(gui_settings_file())
            .ok()
            .and_then(|t| serde_json::from_str(&t).ok())
            .unwrap_or_default()
    }

    pub fn save(&self) -> Result<()> {
        let mut s = self.clone();
        s.poll_seconds = s.poll_seconds.clamp(30, 3600);
        s.reminder_interval_days = s.reminder_interval_days.clamp(1, 365);
        s.restic_sample_count = s.restic_sample_count.min(100);
        if !matches!(s.appearance.as_str(), "auto" | "dark" | "light") {
            s.appearance = "auto".into();
        }
        if !matches!(s.downloader.as_str(), "auto" | "browser" | "aria2c" | "curl") {
            s.downloader = "auto".into();
        }
        if !matches!(s.backup_backend.as_str(), "auto" | "cairn" | "direct") {
            s.backup_backend = "auto".into();
        }
        let text = serde_json::to_string_pretty(&s)? + "\n";
        write_private_json(&gui_settings_file(), &text)
            .with_context(|| format!("writing {}", gui_settings_file().display()))
    }
}

// ============================================================================
// Run history (`~/.local/state/autotakeout/gui-history.json`)
// ============================================================================

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RunRecord {
    pub kind: String,
    pub started_at: i64,
    pub ended_at: i64,
    pub status: String,
    pub summary: String,
}

#[derive(Debug, Clone, Default, Serialize, Deserialize)]
#[serde(default)]
pub struct RunHistory {
    pub last_completed_at: Option<i64>,
    pub last_run_at: Option<i64>,
    pub last_run_status: String,
    pub last_run_summary: String,
    pub last_reminded_at: Option<i64>,
    pub snoozed_until: Option<i64>,
    pub entries: Vec<RunRecord>,
}

impl RunHistory {
    pub fn load() -> Self {
        fs::read_to_string(history_file())
            .ok()
            .and_then(|t| serde_json::from_str(&t).ok())
            .unwrap_or_default()
    }

    pub fn save(&self) -> Result<()> {
        let text = serde_json::to_string_pretty(self)? + "\n";
        write_private_json(&history_file(), &text)
            .with_context(|| format!("writing {}", history_file().display()))
    }

    pub fn record_run(
        &mut self,
        kind: &str,
        started_at: i64,
        status: &str,
        summary: &str,
        counts_as_backup: bool,
    ) {
        let now = Utc::now().timestamp();
        self.last_run_at = Some(now);
        self.last_run_status = status.into();
        self.last_run_summary = summary.into();
        if status == "success" && counts_as_backup {
            self.last_completed_at = Some(now);
            self.snoozed_until = None;
        }
        self.entries.insert(
            0,
            RunRecord {
                kind: kind.into(),
                started_at,
                ended_at: now,
                status: status.into(),
                summary: summary.into(),
            },
        );
        if self.entries.len() > 50 {
            self.entries.truncate(50);
        }
    }
}

// ============================================================================
// B2 credentials helper (writes 0600, never returns secret value)
// ============================================================================

pub fn save_b2_credentials(key_id: &str, key: &str) -> Result<()> {
    let key_id = key_id.trim();
    let key = key.trim();
    if key_id.is_empty() || key.is_empty() {
        anyhow::bail!("Both Backblaze B2 Key ID and Application Key are required.");
    }
    let mut root: Map<String, Value> = fs::read_to_string(secrets_file())
        .ok()
        .and_then(|t| serde_json::from_str::<Value>(&t).ok())
        .and_then(|v| v.as_object().cloned())
        .unwrap_or_default();
    root.insert(
        "backblaze_b2".into(),
        json!({
            "key_id": key_id,
            "key": key,
        }),
    );
    let text = serde_json::to_string_pretty(&Value::Object(root))? + "\n";
    write_private_json(&secrets_file(), &text)
}

pub fn has_b2_secrets() -> bool {
    if std::env::var("B2_ACCOUNT_ID").ok().filter(|s| !s.is_empty()).is_some()
        && std::env::var("B2_ACCOUNT_KEY").ok().filter(|s| !s.is_empty()).is_some()
    {
        return true;
    }
    if std::env::var("B2_APPLICATION_KEY_ID").ok().filter(|s| !s.is_empty()).is_some()
        && std::env::var("B2_APPLICATION_KEY").ok().filter(|s| !s.is_empty()).is_some()
    {
        return true;
    }
    let Ok(raw) = fs::read_to_string(secrets_file()) else {
        return false;
    };
    let Ok(v) = serde_json::from_str::<Value>(&raw) else {
        return false;
    };
    let id = v.pointer("/backblaze_b2/key_id").and_then(|x| x.as_str()).unwrap_or("");
    let key = v.pointer("/backblaze_b2/key").and_then(|x| x.as_str()).unwrap_or("");
    !id.is_empty() && !key.is_empty()
}

pub fn detect_browser() -> Option<String> {
    let names = [
        "brave",
        "brave-browser",
        "google-chrome",
        "google-chrome-stable",
        "chromium",
        "chromium-browser",
    ];
    if let Some(path_var) = std::env::var_os("PATH") {
        for name in names {
            for dir in std::env::split_paths(&path_var) {
                let cand = dir.join(name);
                if cand.is_file() {
                    return Some(cand.to_string_lossy().into_owned());
                }
            }
        }
    }
    None
}

pub fn discover_credentials() -> Vec<String> {
    let mut found = Vec::new();
    for dir in [config_dir(), home_dir().join("Downloads")] {
        let Ok(rd) = fs::read_dir(&dir) else {
            continue;
        };
        let mut entries: Vec<_> = rd.flatten().map(|e| e.path()).collect();
        entries.sort();
        for p in entries {
            let Some(name) = p.file_name().and_then(|n| n.to_str()) else {
                continue;
            };
            if name.starts_with("client_secret") && name.ends_with(".json") && p.is_file() {
                found.push(p.to_string_lossy().into_owned());
            }
        }
    }
    found
}

fn file_mtime_unix(path: &Path) -> Option<i64> {
    fs::metadata(path)
        .ok()
        .and_then(|m| m.modified().ok())
        .and_then(|t| t.duration_since(UNIX_EPOCH).ok())
        .map(|d| d.as_secs() as i64)
}

pub fn effective_last_completed_at(cfg: &TakeoutConfig, hist: &RunHistory) -> Option<i64> {
    let mut best = hist.last_completed_at;
    let merged = cfg.resolved_merged_path();
    for cand in [
        merged.join(".autotakeout-validation.json"),
        merged.join(".autotakeout-restore-marker.json"),
        merged.join(".autotakeout-extracted.json"),
        links_file(),
    ] {
        if let Some(ts) = file_mtime_unix(&cand) {
            best = Some(best.map_or(ts, |b| b.max(ts)));
        }
    }
    best
}

pub fn inspect_environment(cfg: &TakeoutConfig, hist: &RunHistory) -> Value {
    let cred_path = expand_tilde(&cfg.credentials);
    let credentials_ok = !cfg.credentials.trim().is_empty() && cred_path.is_file();

    let token_path = if cfg.token.trim().is_empty() {
        default_token_file()
    } else {
        expand_tilde(&cfg.token)
    };
    let gmail_token_ok = token_path.is_file();

    let browser_path = expand_tilde(&cfg.browser);
    let detected_browser = detect_browser();
    let effective_browser = if !cfg.browser.trim().is_empty() && browser_path.is_file() {
        cfg.browser.clone()
    } else {
        detected_browser.clone().unwrap_or_default()
    };
    let browser_ok = !effective_browser.is_empty();

    let profile_path = if cfg.profile.trim().is_empty() {
        default_profile_dir()
    } else {
        expand_tilde(&cfg.profile)
    };
    let browser_profile_ok = profile_path.join("Default/Cookies").is_file()
        || profile_path.join("Default/Network/Cookies").is_file()
        || profile_path.join("Cookies").is_file();

    let restic_pw_path = if cfg.restic_password_file.trim().is_empty() {
        default_restic_password_file()
    } else {
        expand_tilde(&cfg.restic_password_file)
    };
    let restic_password_ok = restic_pw_path.is_file();
    let b2_secrets_ok = has_b2_secrets();
    let restic_configured = !cfg.restic_repo.trim().is_empty() || !cfg.b2_bucket.trim().is_empty();

    let raw_dir = cfg.resolved_raw_path();
    let merged_dir = cfg.resolved_merged_path();

    let mut raw_archives = 0u64;
    let mut raw_bytes = 0u64;
    if let Ok(rd) = fs::read_dir(&raw_dir) {
        for e in rd.flatten() {
            let p = e.path();
            if let Some(name) = p.file_name().and_then(|n| n.to_str()) {
                if name.ends_with(".tgz") || name.ends_with(".tar.gz") {
                    raw_archives += 1;
                    raw_bytes += fs::metadata(&p).map(|m| m.len()).unwrap_or(0);
                }
            }
        }
    }

    let mut merged_files = 0u64;
    let mut merged_bytes = 0u64;
    let mut extracted_archives = 0u64;
    let mut last_validated_at: Option<i64> = None;

    let val_path = merged_dir.join(".autotakeout-validation.json");
    if let Ok(raw) = fs::read_to_string(&val_path) {
        if let Ok(v) = serde_json::from_str::<Value>(&raw) {
            if let Some(roots) = v.get("roots").and_then(|r| r.as_array()) {
                for root in roots {
                    merged_files += root.get("file_count").and_then(|x| x.as_u64()).unwrap_or(0);
                    merged_bytes += root.get("total_bytes").and_then(|x| x.as_u64()).unwrap_or(0);
                }
            }
            last_validated_at = file_mtime_unix(&val_path);
        }
    }

    let ext_path = merged_dir.join(".autotakeout-extracted.json");
    if let Ok(raw) = fs::read_to_string(&ext_path) {
        if let Ok(v) = serde_json::from_str::<Value>(&raw) {
            if let Some(obj) = v.get("archives").and_then(|a| a.as_object()) {
                extracted_archives = obj.len() as u64;
            }
        }
    }

    let pending_export: Value = fs::read_to_string(pending_export_file())
        .ok()
        .and_then(|t| serde_json::from_str::<Value>(&t).ok())
        .unwrap_or(Value::Null);

    let last_links: Value = fs::read_to_string(links_file())
        .ok()
        .and_then(|t| serde_json::from_str::<Value>(&t).ok())
        .map(|v| {
            json!({
                "subject": v.pointer("/headers/subject").and_then(|s| s.as_str()).unwrap_or(""),
                "date": v.pointer("/headers/date").and_then(|s| s.as_str()).unwrap_or(""),
                "count": v.get("links").and_then(|l| l.as_array()).map(|a| a.len()).unwrap_or(0),
                "mtime": file_mtime_unix(&links_file()),
            })
        })
        .unwrap_or(Value::Null);

    let script_dir = find_script_dir();
    let script_exists = script_dir.join("autotakeout.py").is_file();

    json!({
        "credentials_ok": credentials_ok,
        "discovered_credentials": discover_credentials(),
        "gmail_token_ok": gmail_token_ok,
        "browser_ok": browser_ok,
        "effective_browser": effective_browser,
        "detected_browser": detected_browser,
        "browser_profile_ok": browser_profile_ok,
        "restic_configured": restic_configured,
        "b2_secrets_ok": b2_secrets_ok,
        "restic_password_ok": restic_password_ok,
        "raw_dir": raw_dir.to_string_lossy(),
        "raw_exists": raw_dir.is_dir(),
        "raw_archives": raw_archives,
        "raw_bytes": raw_bytes,
        "merged_dir": merged_dir.to_string_lossy(),
        "merged_exists": merged_dir.is_dir(),
        "merged_files": merged_files,
        "merged_bytes": merged_bytes,
        "extracted_archives": extracted_archives,
        "last_validated_at": last_validated_at,
        "effective_last_completed_at": effective_last_completed_at(cfg, hist),
        "pending_export": pending_export,
        "last_links": last_links,
        "script_dir": script_dir.to_string_lossy(),
        "script_exists": script_exists,
        "state_dir": state_dir().to_string_lossy(),
        "config_file": config_file().to_string_lossy(),
    })
}
