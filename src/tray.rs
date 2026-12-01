//! System tray icon (StatusNotifierItem via `ksni` on Linux — matches Hearth's
//! top menu bar cleanly, so Autotakeout can wait in the tray for Google's
//! Takeout email and alert you when it arrives or needs attention).

use std::sync::Arc;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum TrayStatusKind {
    #[default]
    Idle,
    WaitingEmail,
    Active,
    Attention,
    ReminderDue,
    Error,
}

#[derive(Debug, Clone, Default)]
pub struct TrayState {
    pub kind: TrayStatusKind,
    pub status_line: String,
    pub tooltip: String,
    pub running: bool,
    pub resumable: bool,
    pub waiting_email: bool,
    pub reminder_due: bool,
    pub reminder_summary: String,
    pub window_visible: bool,
}

pub trait TrayCallbacks: Send + Sync + 'static {
    fn state(&self) -> TrayState;
    fn toggle_window(&self);
    fn show_window(&self);
    fn start_takeout(&self);
    fn stop_run(&self);
    fn check_gmail_now(&self);
    fn verify_backup(&self);
    fn snooze_reminder(&self, days: i64);
    fn quit(&self);
}

pub struct TrayHandle {
    #[cfg(target_os = "linux")]
    refresh: Option<Box<dyn Fn() + Send + Sync>>,
}

impl TrayHandle {
    pub fn update(&self) {
        #[cfg(target_os = "linux")]
        if let Some(f) = &self.refresh {
            f();
        }
    }
}

#[cfg(target_os = "linux")]
mod linux_tray {
    use super::*;
    use ksni::blocking::TrayMethods;
    use ksni::menu::{MenuItem, StandardItem};

    struct AutotakeoutTray {
        cb: Arc<dyn TrayCallbacks>,
    }

    fn dark_bar() -> bool {
        let p = crate::config::hearth_settings_file();
        let Ok(t) = std::fs::read_to_string(p) else {
            return true;
        };
        let v: serde_json::Value = serde_json::from_str(&t).unwrap_or_default();
        match v
            .pointer("/appearance/mode")
            .and_then(|x| x.as_str())
            .unwrap_or("dark")
        {
            "light" => false,
            "auto" => {
                let h: u32 = chrono::Local::now()
                    .format("%H")
                    .to_string()
                    .parse()
                    .unwrap_or(12);
                !(7..19).contains(&h)
            }
            _ => true,
        }
    }

    /// Procedurally rasterize a crisp, anti-aliased archive-download tray glyph
    /// (ARBG32 big-endian, as required by StatusNotifierItem `icon_pixmap`) at
    /// both 24x24 and 48x48, with an optional bottom-right status badge dot.
    pub(super) fn render_pixmaps(kind: TrayStatusKind, dark: bool) -> Vec<ksni::Icon> {
        let fg: [u8; 3] = if dark { [242, 244, 248] } else { [28, 30, 34] };
        let badge: Option<[u8; 3]> = match kind {
            TrayStatusKind::Idle => None,
            TrayStatusKind::WaitingEmail => Some([10, 132, 255]), // Hearth accent blue
            TrayStatusKind::Active => Some([48, 209, 88]),        // Hearth green
            TrayStatusKind::Attention => Some([255, 159, 10]),    // Hearth amber
            TrayStatusKind::ReminderDue => Some([255, 159, 10]),  // Hearth amber
            TrayStatusKind::Error => Some([255, 69, 58]),         // Hearth red
        };
        [24i32, 48i32]
            .into_iter()
            .map(|size| render_icon_size(size, fg, badge))
            .collect()
    }

    fn sd_segment(px: f32, py: f32, ax: f32, ay: f32, bx: f32, by: f32) -> f32 {
        let pax = px - ax;
        let pay = py - ay;
        let bax = bx - ax;
        let bay = by - ay;
        let denom = (bax * bax + bay * bay).max(1e-6);
        let h = ((pax * bax + pay * bay) / denom).clamp(0.0, 1.0);
        let dx = pax - bax * h;
        let dy = pay - bay * h;
        (dx * dx + dy * dy).sqrt()
    }

    fn sd_rounded_box(px: f32, py: f32, cx: f32, cy: f32, hx: f32, hy: f32, r: f32) -> f32 {
        let qx = (px - cx).abs() - (hx - r);
        let qy = (py - cy).abs() - (hy - r);
        let out = (qx.max(0.0).powi(2) + qy.max(0.0).powi(2)).sqrt();
        let inside = qx.max(qy).min(0.0);
        out + inside - r
    }

    fn blend_over(dst: &mut [u8; 4], src_rgb: [u8; 3], src_a: f32) {
        let sa = src_a.clamp(0.0, 1.0);
        if sa <= 0.001 {
            return;
        }
        let da = (dst[0] as f32) / 255.0;
        let out_a = sa + da * (1.0 - sa);
        if out_a <= 0.001 {
            return;
        }
        for i in 0..3 {
            let sc = (src_rgb[i] as f32) / 255.0;
            let dc = (dst[i + 1] as f32) / 255.0;
            let oc = (sc * sa + dc * da * (1.0 - sa)) / out_a;
            dst[i + 1] = (oc * 255.0).round().clamp(0.0, 255.0) as u8;
        }
        dst[0] = (out_a * 255.0).round().clamp(0.0, 255.0) as u8;
    }

    fn render_icon_size(size: i32, fg: [u8; 3], badge: Option<[u8; 3]>) -> ksni::Icon {
        let mut data = vec![0u8; (size * size * 4) as usize];
        let s = size as f32;
        let aa = 1.15 / s; // ~1.15 px anti-aliasing band in normalized [0..1] space

        for y in 0..size {
            for x in 0..size {
                let u = (x as f32 + 0.5) / s;
                let v = (y as f32 + 0.5) / s;

                // Crisp Takeout tray + download arrow silhouette inside [0.14..0.86]
                // 1. Vertical arrow stem: (0.50, 0.19) -> (0.50, 0.57)
                let d_stem = sd_segment(u, v, 0.50, 0.19, 0.50, 0.56) - 0.048;
                // 2. Arrow chevron wings: (0.34, 0.43) -> (0.50, 0.58) -> (0.66, 0.43)
                let d_lwing = sd_segment(u, v, 0.34, 0.43, 0.50, 0.58) - 0.046;
                let d_rwing = sd_segment(u, v, 0.66, 0.43, 0.50, 0.58) - 0.046;
                // 3. Open archive tray U-cup at bottom:
                let d_tray_b = sd_segment(u, v, 0.24, 0.78, 0.76, 0.78) - 0.048;
                let d_tray_l = sd_segment(u, v, 0.22, 0.58, 0.22, 0.75) - 0.048;
                let d_tray_r = sd_segment(u, v, 0.78, 0.58, 0.78, 0.75) - 0.048;
                let d_tray_box = sd_rounded_box(u, v, 0.50, 0.72, 0.28, 0.075, 0.045);

                let d_glyph = d_stem
                    .min(d_lwing)
                    .min(d_rwing)
                    .min(d_tray_b)
                    .min(d_tray_l)
                    .min(d_tray_r)
                    .min(d_tray_box);

                let mut px = [0u8; 4]; // [A, R, G, B]
                let glyph_alpha = (0.5 - d_glyph / aa).clamp(0.0, 1.0);
                blend_over(&mut px, fg, glyph_alpha);

                if let Some(dot_rgb) = badge {
                    let dx = u - 0.78;
                    let dy = v - 0.24;
                    let dist = (dx * dx + dy * dy).sqrt();
                    // Subtle cutout halo around status dot so it reads cleanly on any bar
                    let halo_a = (0.5 - (dist - 0.175) / aa).clamp(0.0, 1.0);
                    if halo_a > 0.0 {
                        px[0] = ((px[0] as f32) * (1.0 - halo_a * 0.85)).round() as u8;
                    }
                    let dot_a = (0.5 - (dist - 0.13) / aa).clamp(0.0, 1.0);
                    blend_over(&mut px, dot_rgb, dot_a);
                }

                let idx = ((y * size + x) * 4) as usize;
                data[idx..idx + 4].copy_from_slice(&px);
            }
        }

        ksni::Icon {
            width: size,
            height: size,
            data,
        }
    }

    impl ksni::Tray for AutotakeoutTray {
        fn id(&self) -> String {
            "autotakeout".into()
        }
        fn title(&self) -> String {
            "Autotakeout".into()
        }
        fn icon_pixmap(&self) -> Vec<ksni::Icon> {
            let st = self.cb.state();
            render_pixmaps(st.kind, dark_bar())
        }
        fn tool_tip(&self) -> ksni::ToolTip {
            let st = self.cb.state();
            ksni::ToolTip {
                title: "Autotakeout".into(),
                description: st.tooltip,
                ..Default::default()
            }
        }
        fn activate(&mut self, _x: i32, _y: i32) {
            self.cb.toggle_window();
        }
        fn menu(&self) -> Vec<MenuItem<Self>> {
            let st = self.cb.state();
            let mut m: Vec<MenuItem<Self>> = vec![
                StandardItem {
                    label: st.status_line,
                    enabled: false,
                    ..Default::default()
                }
                .into(),
                MenuItem::Separator,
            ];

            let cb = self.cb.clone();
            m.push(
                StandardItem {
                    label: if st.window_visible {
                        "Hide Autotakeout".into()
                    } else {
                        "Open Autotakeout".into()
                    },
                    icon_name: "window-restore".into(),
                    activate: Box::new(move |_| cb.toggle_window()),
                    ..Default::default()
                }
                .into(),
            );

            m.push(MenuItem::Separator);

            if st.running {
                if st.waiting_email {
                    let cb = self.cb.clone();
                    m.push(
                        StandardItem {
                            label: "Check Gmail Now".into(),
                            icon_name: "view-refresh".into(),
                            activate: Box::new(move |_| cb.check_gmail_now()),
                            ..Default::default()
                        }
                        .into(),
                    );
                }
                let cb = self.cb.clone();
                m.push(
                    StandardItem {
                        label: "Stop Current Run".into(),
                        icon_name: "media-playback-stop".into(),
                        activate: Box::new(move |_| cb.stop_run()),
                        ..Default::default()
                    }
                    .into(),
                );
            } else {
                let cb = self.cb.clone();
                m.push(
                    StandardItem {
                        label: if st.resumable { "Resume Takeout Run" } else { "Start Takeout Run" }.into(),
                        icon_name: "media-playback-start".into(),
                        activate: Box::new(move |_| {
                            cb.show_window();
                            cb.start_takeout();
                        }),
                        ..Default::default()
                    }
                    .into(),
                );
                let cb = self.cb.clone();
                m.push(
                    StandardItem {
                        label: "Verify Restic Backup".into(),
                        icon_name: "security-high".into(),
                        activate: Box::new(move |_| {
                            cb.show_window();
                            cb.verify_backup();
                        }),
                        ..Default::default()
                    }
                    .into(),
                );
            }

            if !st.reminder_summary.is_empty() {
                m.push(MenuItem::Separator);
                m.push(
                    StandardItem {
                        label: format!("Reminder: {}", st.reminder_summary),
                        enabled: false,
                        ..Default::default()
                    }
                    .into(),
                );
                if st.reminder_due {
                    let cb = self.cb.clone();
                    m.push(
                        StandardItem {
                            label: "Snooze Reminder (3 days)".into(),
                            icon_name: "appointment-soon".into(),
                            activate: Box::new(move |_| cb.snooze_reminder(3)),
                            ..Default::default()
                        }
                        .into(),
                    );
                }
            }

            m.push(MenuItem::Separator);
            let cb = self.cb.clone();
            m.push(
                StandardItem {
                    label: "Quit Autotakeout".into(),
                    icon_name: "application-exit".into(),
                    activate: Box::new(move |_| cb.quit()),
                    ..Default::default()
                }
                .into(),
            );
            m
        }
    }

    pub fn spawn(cb: Arc<dyn TrayCallbacks>) -> TrayHandle {
        if std::env::var_os("DBUS_SESSION_BUS_ADDRESS").is_none()
            || std::env::var_os("AUTOTAKEOUT_NO_TRAY").is_some()
            || std::env::var_os("AUTOTAKEOUT_SCREENSHOT").is_some()
        {
            return TrayHandle { refresh: None };
        }
        let tray = AutotakeoutTray { cb };
        match tray.assume_sni_available(true).spawn() {
            Ok(h) => {
                let (tx, rx) = std::sync::mpsc::sync_channel(1);
                std::thread::Builder::new()
                    .name("autotakeout-tray-refresh".into())
                    .spawn(move || {
                        while rx.recv().is_ok() {
                            if h.update(|_| {}).is_none() {
                                break;
                            }
                        }
                    })
                    .expect("spawn tray refresh worker");
                TrayHandle {
                    refresh: Some(Box::new(move || {
                        let _ = tx.try_send(());
                    })),
                }
            }
            Err(e) => {
                eprintln!("autotakeout: tray icon unavailable ({e})");
                TrayHandle { refresh: None }
            }
        }
    }

    #[cfg(test)]
    mod tests {
        use super::*;

        #[test]
        fn tray_icons_have_transparent_corners_and_visible_glyph() {
            for kind in [
                TrayStatusKind::Idle,
                TrayStatusKind::WaitingEmail,
                TrayStatusKind::Active,
                TrayStatusKind::Attention,
                TrayStatusKind::ReminderDue,
                TrayStatusKind::Error,
            ] {
                for dark in [true, false] {
                    let icons = render_pixmaps(kind, dark);
                    assert_eq!(icons.len(), 2);
                    for icon in icons {
                        assert_eq!(icon.data.len(), (icon.width * icon.height * 4) as usize);
                        assert_eq!(icon.data[0], 0, "top-left corner must be transparent");
                        assert!(
                            icon.data.chunks_exact(4).any(|p| p[0] > 180),
                            "icon must have opaque artwork"
                        );
                    }
                }
            }
        }
    }
}

pub fn start(cb: Arc<dyn TrayCallbacks>) -> TrayHandle {
    #[cfg(target_os = "linux")]
    {
        linux_tray::spawn(cb)
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = cb;
        TrayHandle {}
    }
}
