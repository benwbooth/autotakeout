//! Autotakeout: Hearth-styled Qt Quick GUI (Rust + cxx-qt) for Google Takeout
//! exports, archive merging, encrypted Backblaze B2 / restic backups, system
//! tray email polling, Latch password integration, and monthly reminder timers.

mod bridge;
mod cairn;
mod config;
mod controller;
mod desktop;
mod notify;
mod reminder;
mod runner;
mod single;
mod tray;

use bridge::ffi;
use cxx_qt_lib::QString;

const USAGE: &str = "\
Autotakeout — Google Takeout & restic backup GUI (Rust + cxx-qt)

Usage:
  autotakeout [OPTIONS]
    --background          Start minimized to the system tray
    --remind-check        Check if monthly Takeout backup is due and notify (used by systemd timer)
    --remind-now          Force-send the monthly reminder notification right now
    --sync-timer          Install/update the monthly reminder systemd --user timer
    --screenshot FILE     Render window off-screen and save PNG
    --help, -h            Show this help
    --version, -V         Show version
";

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let mut i = 0;
    while i < args.len() {
        match args[i].as_str() {
            "--help" | "-h" | "help" => {
                print!("{USAGE}");
                return;
            }
            "--version" | "-V" | "version" => {
                println!("autotakeout {}", env!("CARGO_PKG_VERSION"));
                return;
            }
            "--remind-check" => {
                if let Err(e) = reminder::run_remind_check(false) {
                    eprintln!("autotakeout: {e:#}");
                    std::process::exit(1);
                }
                return;
            }
            "--remind-now" => {
                if let Err(e) = reminder::run_remind_check(true) {
                    eprintln!("autotakeout: {e:#}");
                    std::process::exit(1);
                }
                return;
            }
            "--sync-timer" => {
                let settings = config::GuiSettings::load();
                if let Err(e) = reminder::sync_timer(&settings) {
                    eprintln!("autotakeout: {e:#}");
                    std::process::exit(1);
                }
                println!("Synced autotakeout-reminder.timer");
                return;
            }
            "--background" => {
                #[allow(unused_unsafe)]
                unsafe {
                    std::env::set_var("AUTOTAKEOUT_BACKGROUND", "1");
                }
            }
            "--screenshot" => {
                if let Some(next) = args.get(i + 1) {
                    let abs = std::env::current_dir()
                        .unwrap_or_default()
                        .join(next)
                        .to_string_lossy()
                        .into_owned();
                    #[allow(unused_unsafe)]
                    unsafe {
                        std::env::set_var("AUTOTAKEOUT_SCREENSHOT", abs);
                    }
                    i += 1;
                }
            }
            other => {
                eprintln!("autotakeout: unknown option {other}\n\n{USAGE}");
                std::process::exit(2);
            }
        }
        i += 1;
    }

    // Single GUI window at a time; tests & screenshots launch isolated.
    if std::env::var_os("AUTOTAKEOUT_SCREENSHOT").is_none()
        && std::env::var_os("AUTOTAKEOUT_TEST").is_none()
    {
        let token = std::env::var("XDG_ACTIVATION_TOKEN").unwrap_or_default();
        let background = std::env::var_os("AUTOTAKEOUT_BACKGROUND").is_some();
        let request = serde_json::json!({ "token": token, "background": background, "show": !background });
        if !single::claim_or_forward(&request) {
            return;
        }
    }

    // Match Hearth's appearance (light/dark/accent/reduceMotion) live.
    let hearth = config::hearth_settings_file();
    if let Ok(t) = std::fs::read_to_string(hearth) {
        if let Ok(v) = serde_json::from_str::<serde_json::Value>(&t) {
            #[allow(unused_unsafe)]
            unsafe {
                std::env::set_var("AUTOTAKEOUT_HEARTH", v["appearance"].to_string());
            }
        }
    }

    set_qt_env("QT_QUICK_CONTROLS_STYLE", "Basic");
    if let Some(p) =
        option_env!("AUTOTAKEOUT_QT_PLUGINS").filter(|p| std::path::Path::new(p).is_dir())
    {
        let old = std::env::var("QT_PLUGIN_PATH").unwrap_or_default();
        set_qt_env(
            "QT_PLUGIN_PATH",
            if old.is_empty() {
                p.to_string()
            } else {
                format!("{p}:{old}")
            },
        );
    }

    ffi::autotakeout_create_app();
    let import = option_env!("AUTOTAKEOUT_QT_QML")
        .filter(|p| std::path::Path::new(p).exists())
        .unwrap_or("");
    let code = ffi::autotakeout_run(
        &QString::from("qrc:/qt/qml/Autotakeout/qml/Main.qml"),
        &QString::from(import),
    );
    std::process::exit(code);
}

fn set_qt_env(name: &str, value: impl AsRef<std::ffi::OsStr>) {
    let note = format!("__APP_ORIG_{name}");
    if std::env::var_os(&note).is_none() {
        let was = std::env::var_os(name)
            .map(|v| {
                let mut s = std::ffi::OsString::from("=");
                s.push(v);
                s
            })
            .unwrap_or_default();
        #[allow(unused_unsafe)]
        unsafe {
            std::env::set_var(&note, was);
        }
    }
    #[allow(unused_unsafe)]
    unsafe {
        std::env::set_var(name, value);
    }
}
