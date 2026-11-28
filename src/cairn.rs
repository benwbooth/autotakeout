//! Deep integration with Cairn (`~/src/cairn`), Hearth's native Restic & rclone
//! backup manager:
//! - Auto-discovers Cairn repositories & backup plans from `~/.config/cairn/config.json`
//! - Auto-matches Autotakeout's Backblaze B2 bucket / restic repo & merged folder
//! - Creates/links a manual `"Google Takeout"` backup plan in Cairn so backups run
//!   through Cairn (appearing live in Cairn's Overview, Activity log, and Snapshot Browser)
//! - Lists snapshots, runs integrity checks & prunes through Cairn
//! - Deep-links directly into Cairn (`--repo <id>` / `--plan <id>` / D-Bus `Activate`)

use crate::config::{self, GuiSettings, TakeoutConfig};
use anyhow::{anyhow, bail, Result};
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::fs;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CairnRepoSummary {
    pub id: String,
    pub name: String,
    pub kind: String,
    pub uri: String,
    pub rclone_remote: String,
    pub rclone_path: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CairnPlanSummary {
    pub id: String,
    pub name: String,
    pub repo_id: String,
    pub paths: Vec<String>,
    pub tags: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct CairnInfo {
    pub available: bool,
    pub gui_available: bool,
    pub cli_path: String,
    pub repos: Vec<CairnRepoSummary>,
    pub plans: Vec<CairnPlanSummary>,
    pub matched_repo_id: String,
    pub matched_plan_id: String,
    pub effective_repo_id: String,
    pub effective_repo_name: String,
    pub effective_repo_uri: String,
    pub effective_plan_id: String,
    pub effective_plan_name: String,
    pub using_cairn: bool,
}

pub fn cairn_config_path() -> PathBuf {
    let base = std::env::var_os("XDG_CONFIG_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .unwrap_or_else(|| config::home_dir().join(".config"));
    base.join("cairn/config.json")
}

fn find_in_path(names: &[&str]) -> Option<PathBuf> {
    let path_var = std::env::var_os("PATH")?;
    for name in names {
        for dir in std::env::split_paths(&path_var) {
            let cand = dir.join(name);
            if cand.is_file() {
                return Some(cand);
            }
        }
    }
    None
}

pub fn find_cairn_gui() -> Option<PathBuf> {
    if let Ok(p) = std::env::var("AUTOTAKEOUT_CAIRN_BIN") {
        let pb = PathBuf::from(p.trim());
        if pb.is_file() {
            return Some(pb);
        }
    }
    let home = config::home_dir();
    let local = home.join(".local/bin/cairn");
    if local.is_file() {
        return Some(local);
    }
    find_in_path(&["cairn"])
}

/// Prefer the zero-Qt `cairn-cli` binary (or Cairn's built binary directly,
/// bypassing devloop's GUI launcher) for CLI subcommands (`run`, `snapshots`,
/// `check`, `prune`, `plan add`).
pub fn find_cairn_cli() -> Option<PathBuf> {
    if let Ok(p) = std::env::var("AUTOTAKEOUT_CAIRN_CLI") {
        let pb = PathBuf::from(p.trim());
        if pb.is_file() {
            return Some(pb);
        }
    }
    let home = config::home_dir();
    let state_base = std::env::var_os("XDG_STATE_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .unwrap_or_else(|| home.join(".local/state"));
    for cand in [
        state_base.join("devloop/cairn/bin/cairn-cli"),
        home.join("src/cairn/target/debug/cairn-cli"),
        home.join("src/cairn/target/release/cairn-cli"),
        state_base.join("devloop/cairn/bin/cairn"),
        home.join("src/cairn/target/debug/cairn"),
    ] {
        if cand.is_file() {
            return Some(cand);
        }
    }
    if let Some(p) = find_in_path(&["cairn-cli", "cairn"]) {
        return Some(p);
    }
    find_cairn_gui()
}

pub fn build_cli_command(args: &[String]) -> Result<Command> {
    let bin = find_cairn_cli()
        .ok_or_else(|| anyhow!("Cairn CLI was not found. Install or build ~/src/cairn first."))?;
    let mut cmd = Command::new(bin);
    cmd.args(args);
    Ok(cmd)
}

fn read_cairn_repos_and_plans() -> (Vec<CairnRepoSummary>, Vec<CairnPlanSummary>) {
    let Ok(raw) = fs::read_to_string(cairn_config_path()) else {
        return (Vec::new(), Vec::new());
    };
    let Ok(val) = serde_json::from_str::<Value>(&raw) else {
        return (Vec::new(), Vec::new());
    };
    let repos = val
        .get("repos")
        .and_then(|v| v.as_array())
        .map(|arr| {
            arr.iter()
                .filter_map(|r| {
                    let id = r.get("id")?.as_str()?.to_string();
                    if id.is_empty() {
                        return None;
                    }
                    Some(CairnRepoSummary {
                        id,
                        name: r
                            .get("name")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                        kind: r
                            .get("kind")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                        uri: r
                            .get("uri")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                        rclone_remote: r
                            .get("rclone_remote")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                        rclone_path: r
                            .get("rclone_path")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                    })
                })
                .collect()
        })
        .unwrap_or_default();

    let plans = val
        .get("plans")
        .and_then(|v| v.as_array())
        .map(|arr| {
            arr.iter()
                .filter_map(|p| {
                    let id = p.get("id")?.as_str()?.to_string();
                    if id.is_empty() {
                        return None;
                    }
                    Some(CairnPlanSummary {
                        id,
                        name: p
                            .get("name")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                        repo_id: p
                            .get("repo_id")
                            .and_then(|v| v.as_str())
                            .unwrap_or("")
                            .to_string(),
                        paths: p
                            .get("paths")
                            .and_then(|v| v.as_array())
                            .map(|a| {
                                a.iter()
                                    .filter_map(|x| x.as_str().map(str::to_string))
                                    .collect()
                            })
                            .unwrap_or_default(),
                        tags: p
                            .get("tags")
                            .and_then(|v| v.as_array())
                            .map(|a| {
                                a.iter()
                                    .filter_map(|x| x.as_str().map(str::to_string))
                                    .collect()
                            })
                            .unwrap_or_default(),
                    })
                })
                .collect()
        })
        .unwrap_or_default();

    (repos, plans)
}

fn norm_path(p: &str) -> String {
    let pb = config::expand_tilde(p);
    pb.canonicalize()
        .unwrap_or(pb)
        .to_string_lossy()
        .trim_end_matches('/')
        .to_string()
}

fn match_repo(cfg: &TakeoutConfig, repos: &[CairnRepoSummary]) -> Option<String> {
    let bucket = cfg.b2_bucket.trim();
    let repo_uri = cfg.restic_repo.trim();

    if !repo_uri.is_empty() {
        if let Some(r) = repos.iter().find(|r| r.uri == repo_uri) {
            return Some(r.id.clone());
        }
    }
    if !bucket.is_empty() {
        if let Some(r) = repos
            .iter()
            .find(|r| r.rclone_path.contains(bucket) || r.uri.contains(bucket))
        {
            return Some(r.id.clone());
        }
    }
    if let Some(r) = repos.iter().find(|r| {
        r.rclone_path.contains("autotakeout")
            || r.uri.contains("autotakeout")
            || r.name.to_ascii_lowercase().contains("takeout")
    }) {
        return Some(r.id.clone());
    }
    None
}

fn match_plan(
    cfg: &TakeoutConfig,
    repo_id: &str,
    plans: &[CairnPlanSummary],
) -> Option<String> {
    let merged_norm = norm_path(&cfg.resolved_merged_path().to_string_lossy());
    // 1. Exact repo + merged path match
    if let Some(p) = plans.iter().find(|p| {
        (repo_id.is_empty() || p.repo_id == repo_id)
            && p.paths.iter().any(|pp| norm_path(pp) == merged_norm)
    }) {
        return Some(p.id.clone());
    }
    // 2. Tagged "autotakeout" or named Google Takeout
    if let Some(p) = plans.iter().find(|p| {
        (repo_id.is_empty() || p.repo_id == repo_id)
            && (p.tags.iter().any(|t| t == "autotakeout")
                || p.id == "google-takeout"
                || p.id == "autotakeout"
                || p.name.to_ascii_lowercase().contains("takeout"))
    }) {
        return Some(p.id.clone());
    }
    None
}

pub fn inspect(cfg: &TakeoutConfig, settings: &GuiSettings) -> CairnInfo {
    let cli = find_cairn_cli();
    let gui = find_cairn_gui();
    let (repos, plans) = read_cairn_repos_and_plans();

    let matched_repo_id = match_repo(cfg, &repos).unwrap_or_default();
    let effective_repo_id = if !settings.cairn_repo_id.trim().is_empty()
        && repos.iter().any(|r| r.id == settings.cairn_repo_id.trim())
    {
        settings.cairn_repo_id.trim().to_string()
    } else if !matched_repo_id.is_empty() {
        matched_repo_id.clone()
    } else if repos.len() == 1 {
        repos[0].id.clone()
    } else {
        String::new()
    };

    let matched_plan_id = match_plan(cfg, &effective_repo_id, &plans).unwrap_or_default();
    let effective_plan_id = if !settings.cairn_plan_id.trim().is_empty()
        && plans.iter().any(|p| p.id == settings.cairn_plan_id.trim())
    {
        settings.cairn_plan_id.trim().to_string()
    } else {
        matched_plan_id.clone()
    };

    let effective_repo = repos.iter().find(|r| r.id == effective_repo_id);
    let effective_plan = plans.iter().find(|p| p.id == effective_plan_id);
    let available = cli.is_some() || gui.is_some();

    let using_cairn = match settings.backup_backend.as_str() {
        "direct" => false,
        "cairn" => available && !effective_repo_id.is_empty(),
        _ => available && !effective_repo_id.is_empty(), // "auto": use Cairn whenever a repo is linked!
    };

    CairnInfo {
        available,
        gui_available: gui.is_some(),
        cli_path: cli
            .as_ref()
            .map(|p| p.to_string_lossy().into_owned())
            .unwrap_or_default(),
        effective_repo_name: effective_repo.map(|r| r.name.clone()).unwrap_or_default(),
        effective_repo_uri: effective_repo.map(|r| r.uri.clone()).unwrap_or_default(),
        effective_plan_name: effective_plan.map(|p| p.name.clone()).unwrap_or_default(),
        repos,
        plans,
        matched_repo_id,
        matched_plan_id,
        effective_repo_id,
        effective_plan_id,
        using_cairn,
    }
}

/// Ensure a manual `"Google Takeout"` backup plan exists in Cairn for `repo_id`
/// and `merged_path`, returning its plan id.
pub fn ensure_takeout_plan(repo_id: &str, merged_path: &Path) -> Result<String> {
    if repo_id.trim().is_empty() {
        bail!("Select a Cairn repository first.");
    }
    let merged_str = merged_path.to_string_lossy().into_owned();
    let args = vec![
        "plan".into(),
        "add".into(),
        "--name".into(),
        "Google Takeout".into(),
        "--repo".into(),
        repo_id.trim().into(),
        "--path".into(),
        merged_str,
        "--schedule".into(),
        "manual".into(),
        "--tag".into(),
        "autotakeout".into(),
    ];
    let mut cmd = build_cli_command(&args)?;
    cmd.stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());
    let out = cmd.output()?;
    if !out.status.success() {
        let err = String::from_utf8_lossy(&out.stderr);
        bail!(
            "Failed to create Cairn backup plan: {}",
            if err.trim().is_empty() {
                String::from_utf8_lossy(&out.stdout).trim().to_string()
            } else {
                err.trim().to_string()
            }
        );
    }
    Ok("google-takeout".into())
}

/// Fetch restic snapshots through Cairn (uses Cairn's keyring & rclone remotes).
pub fn fetch_snapshots_json(repo_id: &str) -> Result<Value> {
    if repo_id.trim().is_empty() {
        bail!("No Cairn repository selected.");
    }
    let args = vec![
        "snapshots".into(),
        repo_id.trim().into(),
        "--json".into(),
    ];
    let mut cmd = build_cli_command(&args)?;
    cmd.stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());
    let out = cmd.output()?;
    if !out.status.success() {
        let err = String::from_utf8_lossy(&out.stderr);
        bail!(
            "{}",
            if err.trim().is_empty() {
                "Failed to list snapshots via Cairn."
            } else {
                err.trim()
            }
        );
    }
    let stdout = String::from_utf8_lossy(&out.stdout);
    let start = stdout
        .find('[')
        .ok_or_else(|| anyhow!("Unexpected Cairn snapshots JSON output"))?;
    let raw: Vec<Value> = serde_json::from_str(&stdout[start..])?;
    // Normalize into the same shape as `autotakeout.py snapshots --json`.
    let normalized: Vec<Value> = raw
        .into_iter()
        .map(|s| {
            let id = s["id"].as_str().unwrap_or("").to_string();
            let short_id = s["short_id"]
                .as_str()
                .filter(|x| !x.is_empty())
                .map(str::to_string)
                .unwrap_or_else(|| id.chars().take(8).collect());
            json!({
                "id": id,
                "short_id": short_id,
                "time": s["time"].as_str().unwrap_or(""),
                "hostname": s["hostname"].as_str().unwrap_or(""),
                "paths": s["paths"].clone(),
                "tags": s["tags"].clone(),
                "plan_id": s["plan_id"].clone(),
            })
        })
        .collect();
    Ok(Value::Array(normalized))
}

/// Open/raise the Cairn GUI, optionally deep-linking directly to a repo or plan.
pub fn open_cairn(page: Option<&str>, id: Option<&str>) -> Result<()> {
    let page_s = page.unwrap_or("");
    let id_s = id.unwrap_or("");

    #[cfg(target_os = "linux")]
    {
        let token = std::env::var("XDG_ACTIVATION_TOKEN").unwrap_or_default();
        let req = json!({
            "token": token,
            "page": page_s,
            "id": id_s,
        });
        if let Ok(c) = zbus::blocking::Connection::session() {
            if c.call_method(
                Some("io.github.benwbooth.Cairn"),
                "/io/github/benwbooth/Cairn",
                Some("io.github.benwbooth.Cairn"),
                "Activate",
                &(req.to_string(),),
            )
            .is_ok()
            {
                return Ok(());
            }
        }
    }

    let bin = find_cairn_gui()
        .ok_or_else(|| anyhow!("Cairn was not found on PATH (~/.local/bin/cairn)."))?;
    let mut cmd = Command::new(bin);
    match (page_s, id_s) {
        ("repo", id) if !id.is_empty() => {
            cmd.args(["--repo", id]);
        }
        ("plan", id) if !id.is_empty() => {
            cmd.args(["--plan", id]);
        }
        (p, _) if !p.is_empty() => {
            cmd.args(["--page", p]);
        }
        _ => {}
    }
    cmd.stdin(Stdio::null())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .spawn()?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn matches_cairn_rclone_repo_by_b2_bucket() {
        let cfg = TakeoutConfig {
            b2_bucket: "benwbooth-autotakeout-restic".into(),
            b2_prefix: "autotakeout-restic".into(),
            ..Default::default()
        };
        let repos = vec![CairnRepoSummary {
            id: "backblaze-b2".into(),
            name: "Backblaze B2".into(),
            kind: "rclone".into(),
            uri: "rclone:Backblaze B2:benwbooth-autotakeout-restic/autotakeout-restic".into(),
            rclone_remote: "Backblaze B2".into(),
            rclone_path: "benwbooth-autotakeout-restic/autotakeout-restic".into(),
        }];
        assert_eq!(match_repo(&cfg, &repos).as_deref(), Some("backblaze-b2"));
    }
}
