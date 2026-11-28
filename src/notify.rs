//! Desktop notifications via `org.freedesktop.Notifications` (Hearth's
//! notification server), with clickable "Open Autotakeout" action support.

#[cfg(target_os = "linux")]
use std::collections::HashMap;
#[cfg(target_os = "linux")]
use zbus::zvariant::Value;

fn notifications_disabled() -> bool {
    std::env::var_os("AUTOTAKEOUT_NO_NOTIFY").is_some()
        || std::env::var("DBUS_SESSION_BUS_ADDRESS")
            .map(|v| v == "disabled:")
            .unwrap_or(false)
}

/// Fire-and-forget desktop notification (used by the running GUI).
pub fn send(summary: &str, body: &str, urgent: bool) {
    if notifications_disabled() {
        return;
    }
    #[cfg(target_os = "linux")]
    {
        let summary = summary.to_string();
        let body = body.to_string();
        std::thread::spawn(move || {
            let Ok(conn) = zbus::blocking::Connection::session() else {
                return;
            };
            let mut hints: HashMap<&str, Value> = HashMap::new();
            hints.insert("urgency", Value::U8(if urgent { 2 } else { 1 }));
            hints.insert("desktop-entry", Value::from("autotakeout"));
            let actions = vec!["default", "Open Autotakeout", "open", "Open Autotakeout"];
            let _ = conn.call_method(
                Some("org.freedesktop.Notifications"),
                "/org/freedesktop/Notifications",
                Some("org.freedesktop.Notifications"),
                "Notify",
                &(
                    "Autotakeout",
                    0u32,
                    "autotakeout",
                    summary.as_str(),
                    body.as_str(),
                    actions,
                    hints,
                    if urgent { 0i32 } else { 8000i32 },
                ),
            );
        });
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (summary, body, urgent);
    }
}

/// Send the monthly reminder notification and wait briefly for an action click
/// ("Open Autotakeout") so clicking the Hearth notification launches/raises the GUI.
pub fn send_reminder_and_handle_click(summary: &str, body: &str, bin_path: &str) {
    if notifications_disabled() {
        return;
    }
    #[cfg(target_os = "linux")]
    {
        let Ok(conn) = zbus::blocking::Connection::session() else {
            return;
        };
        let Ok(proxy) = zbus::blocking::Proxy::new(
            &conn,
            "org.freedesktop.Notifications",
            "/org/freedesktop/Notifications",
            "org.freedesktop.Notifications",
        ) else {
            return;
        };
        let mut action_sig = proxy.receive_signal("ActionInvoked").ok();
        let mut closed_sig = proxy.receive_signal("NotificationClosed").ok();

        let mut hints: HashMap<&str, Value> = HashMap::new();
        hints.insert("urgency", Value::U8(1));
        hints.insert("desktop-entry", Value::from("autotakeout"));
        let actions = vec!["default", "Open Autotakeout", "open", "Open Autotakeout"];

        let reply = conn.call_method(
            Some("org.freedesktop.Notifications"),
            "/org/freedesktop/Notifications",
            Some("org.freedesktop.Notifications"),
            "Notify",
            &(
                "Autotakeout",
                0u32,
                "autotakeout",
                summary,
                body,
                actions,
                hints,
                0i32, // stay visible until dismissed or clicked
            ),
        );
        let notif_id: u32 = match reply.ok().and_then(|r| r.body().deserialize::<u32>().ok()) {
            Some(id) if id > 0 => id,
            _ => return,
        };

        // Wait up to 3 minutes for the user to click the notification or dismiss it.
        // We listen on a worker thread so this oneshot service exits cleanly even if ignored.
        let bin = bin_path.to_string();
        let (done_tx, done_rx) = std::sync::mpsc::channel::<()>();

        if let Some(mut sig) = action_sig.take() {
            let tx = done_tx.clone();
            std::thread::spawn(move || {
                for msg in &mut sig {
                    if let Ok((id, action)) = msg.body().deserialize::<(u32, String)>() {
                        if id == notif_id && (action == "default" || action == "open") {
                            let _ = std::process::Command::new(&bin)
                                .stdin(std::process::Stdio::null())
                                .stdout(std::process::Stdio::null())
                                .stderr(std::process::Stdio::null())
                                .spawn();
                            let _ = tx.send(());
                            break;
                        }
                    }
                }
            });
        }
        if let Some(mut sig) = closed_sig.take() {
            let tx = done_tx.clone();
            std::thread::spawn(move || {
                for msg in &mut sig {
                    if let Ok((id, _reason)) = msg.body().deserialize::<(u32, u32)>() {
                        if id == notif_id {
                            let _ = tx.send(());
                            break;
                        }
                    }
                }
            });
        }
        let _ = done_rx.recv_timeout(std::time::Duration::from_secs(180));
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (summary, body, bin_path);
    }
}

/// Listen for notification action clicks while the GUI is running (raises the window!).
#[cfg(target_os = "linux")]
pub fn start_action_listener(on_open: impl Fn() + Send + Sync + 'static) {
    if notifications_disabled() {
        return;
    }
    std::thread::Builder::new()
        .name("autotakeout-notify-listen".into())
        .spawn(move || {
            let Ok(conn) = zbus::blocking::Connection::session() else {
                return;
            };
            let Ok(proxy) = zbus::blocking::Proxy::new(
                &conn,
                "org.freedesktop.Notifications",
                "/org/freedesktop/Notifications",
                "org.freedesktop.Notifications",
            ) else {
                return;
            };
            let Ok(mut sig) = proxy.receive_signal("ActionInvoked") else {
                return;
            };
            for msg in &mut sig {
                if let Ok((_id, action)) = msg.body().deserialize::<(u32, String)>() {
                    if action == "default" || action == "open" {
                        on_open();
                    }
                }
            }
        })
        .ok();
}

#[cfg(not(target_os = "linux"))]
pub fn start_action_listener(_on_open: impl Fn() + Send + Sync + 'static) {}
