//! Desktop integration: Grove / FileManager1 / xdg-open + FileChooser portal.

use anyhow::Result;
use std::process::{Command, Stdio};

fn run_detached(cmd: &str, args: &[&str]) -> bool {
    match Command::new(cmd)
        .args(args)
        .stdin(Stdio::null())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .spawn()
    {
        Ok(mut c) => {
            let _ = c.wait();
            true
        }
        Err(_) => false,
    }
}

pub fn show_in_file_manager(path: &str) {
    #[cfg(target_os = "linux")]
    {
        if run_detached("grove", &["--select", path]) {
            return;
        }
        let uri = format!("file://{path}");
        let ok = zbus::blocking::Connection::session()
            .and_then(|c| {
                c.call_method(
                    Some("org.freedesktop.FileManager1"),
                    "/org/freedesktop/FileManager1",
                    Some("org.freedesktop.FileManager1"),
                    "ShowItems",
                    &(vec![uri.as_str()], ""),
                )
                .map(|_| ())
            })
            .is_ok();
        if !ok {
            let dir = std::path::Path::new(path)
                .parent()
                .map(|p| p.to_string_lossy().into_owned())
                .unwrap_or_else(|| path.to_string());
            run_detached("xdg-open", &[&dir]);
        }
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = path;
    }
}

pub fn open_file(path: &str) {
    #[cfg(target_os = "linux")]
    {
        run_detached("xdg-open", &[path]);
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = path;
    }
}

fn find_latch_binary() -> Option<String> {
    if let Ok(p) = std::env::var("AUTOTAKEOUT_LATCH_BIN") {
        if !p.trim().is_empty() && std::path::Path::new(p.trim()).is_file() {
            return Some(p.trim().to_string());
        }
    }
    let home = crate::config::home_dir();
    let mut candidates = vec![home.join(".local/bin/latch")];
    if let Some(path_var) = std::env::var_os("PATH") {
        for dir in std::env::split_paths(&path_var) {
            candidates.push(dir.join("latch"));
        }
    }
    for cand in candidates {
        if cand.is_file() {
            return Some(cand.to_string_lossy().into_owned());
        }
    }
    None
}

pub fn latch_available() -> bool {
    if find_latch_binary().is_some() {
        return true;
    }
    #[cfg(target_os = "linux")]
    {
        if let Ok(c) = zbus::blocking::Connection::session() {
            if let Ok(dbus) = zbus::blocking::fdo::DBusProxy::new(&c) {
                if let Ok(name) = zbus::names::BusName::try_from("io.github.benwbooth.Latch") {
                    if dbus.name_has_owner(name).unwrap_or(false) {
                        return true;
                    }
                }
            }
        }
    }
    false
}

/// Open/raise Latch, optionally opening its Quick Auto-Type picker pre-filtered
/// with `autotype_query` (e.g. `"google"`). `password_only` makes the
/// picker's Enter type just the password. A locked Latch starts quick unlock
/// (fingerprint) right away either way.
pub fn open_latch(autotype_query: Option<&str>, password_only: bool) -> Result<()> {
    #[cfg(target_os = "linux")]
    {
        let req = match autotype_query {
            Some(q) if password_only => {
                serde_json::json!({ "autotype": true, "search": q, "mode": "pass" })
            }
            Some(q) => serde_json::json!({ "autotype": true, "search": q }),
            None => serde_json::json!({ "quickUnlock": true }),
        };
        if let Ok(c) = zbus::blocking::Connection::session() {
            let called = c.call_method(
                Some("io.github.benwbooth.Latch"),
                "/io/github/benwbooth/Latch",
                Some("io.github.benwbooth.Latch"),
                "Activate",
                &(req.to_string(),),
            );
            if called.is_ok() {
                return Ok(());
            }
        }
    }

    let bin = find_latch_binary().ok_or_else(|| {
        anyhow::anyhow!("Latch was not found on PATH (~/.local/bin/latch).")
    })?;
    let mut cmd = Command::new(bin);
    if let Some(q) = autotype_query {
        cmd.arg("--autotype");
        if !q.is_empty() {
            cmd.arg(q);
        }
    }
    cmd.stdin(Stdio::null())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .spawn()?;
    Ok(())
}

pub fn choose_path(current: &str, directory: bool, title: &str) -> Result<Option<String>> {
    #[cfg(target_os = "linux")]
    {
        use anyhow::{anyhow, bail};
        use std::collections::HashMap;
        use zbus::zvariant::{OwnedValue, Value};
        let conn = zbus::blocking::Connection::session()?;
        let token = format!(
            "autotakeout{}_{}",
            std::process::id(),
            chrono::Utc::now().timestamp_millis()
        );
        let sender = conn
            .unique_name()
            .ok_or_else(|| anyhow!("no D-Bus name"))?
            .trim_start_matches(':')
            .replace('.', "_");
        let path = format!("/org/freedesktop/portal/desktop/request/{sender}/{token}");
        let request = zbus::blocking::Proxy::new(
            &conn,
            "org.freedesktop.portal.Desktop",
            path.as_str(),
            "org.freedesktop.portal.Request",
        )?;
        let mut responses = request.receive_signal("Response")?;
        let mut opts: HashMap<&str, Value> = HashMap::new();
        opts.insert("handle_token", Value::from(token.as_str()));
        opts.insert("directory", Value::from(directory));
        opts.insert("accept_label", Value::from("Choose"));
        if !current.is_empty() {
            let dir_str = if directory {
                current.to_string()
            } else {
                std::path::Path::new(current)
                    .parent()
                    .map(|p| p.to_string_lossy().into_owned())
                    .unwrap_or_default()
            };
            if !dir_str.is_empty() && std::path::Path::new(&dir_str).exists() {
                let mut cur = dir_str.as_bytes().to_vec();
                cur.push(0);
                opts.insert("current_folder", Value::from(cur));
            }
        }
        conn.call_method(
            Some("org.freedesktop.portal.Desktop"),
            "/org/freedesktop/portal/desktop",
            Some("org.freedesktop.portal.FileChooser"),
            "OpenFile",
            &("", title, opts),
        )
        .map_err(|e| anyhow!("The desktop's file chooser isn't available ({e})."))?;
        let Some(msg) = responses.next() else {
            bail!("The file chooser closed unexpectedly.")
        };
        let (code, results): (u32, HashMap<String, OwnedValue>) = msg.body().deserialize()?;
        if code != 0 {
            return Ok(None);
        }
        let uris: Vec<String> = results
            .get("uris")
            .and_then(|v| Vec::<String>::try_from(v.try_clone().ok()?).ok())
            .unwrap_or_default();
        let Some(uri) = uris.first() else {
            return Ok(None);
        };
        let p = uri.strip_prefix("file://").unwrap_or(uri);
        Ok(Some(percent_decode(p)))
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (current, directory, title);
        Ok(None)
    }
}

#[cfg(target_os = "linux")]
fn percent_decode(s: &str) -> String {
    let b = s.as_bytes();
    let mut out = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        if b[i] == b'%' && i + 2 < b.len() {
            if let Ok(v) = u8::from_str_radix(&s[i + 1..i + 3], 16) {
                out.push(v);
                i += 3;
                continue;
            }
        }
        out.push(b[i]);
        i += 1;
    }
    String::from_utf8_lossy(&out).into_owned()
}
