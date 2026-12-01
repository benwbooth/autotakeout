//! Rust <-> QML bridge (`Autotakeout` QObject).
//! All subprocess, Gmail/Takeout, restic, systemd, D-Bus, and tray work runs
//! off the Qt UI thread.

#[cxx_qt::bridge]
pub mod ffi {
    unsafe extern "C++" {
        include!("cxx-qt-lib/qstring.h");
        type QString = cxx_qt_lib::QString;
    }

    unsafe extern "C++" {
        include!("native_helpers.h");
        fn autotakeout_create_app();
        fn autotakeout_run(url: &QString, import_path: &QString) -> i32;
        fn autotakeout_set_icon_theme(dark: bool);
        fn autotakeout_grab_windows(path: &QString);
        fn autotakeout_copy_text(text: &QString);
        fn autotakeout_clipboard_text() -> QString;
        fn autotakeout_quit();
    }

    extern "RustQt" {
        #[qobject]
        #[qml_element]
        /// Full state snapshot JSON (config, settings, env, history, reminder).
        #[qproperty(QString, status_json, cxx_name = "statusJson")]
        /// Live run state JSON (active, phase, waiting_email, download progress, mount).
        #[qproperty(QString, run_json, cxx_name = "runJson")]
        /// Live stdout/stderr output from the current or most recent run.
        #[qproperty(QString, log_text, cxx_name = "logText")]
        /// Active interactive prompt JSON (password, enter, yes_no, text) or "{}".
        #[qproperty(QString, prompt_json, cxx_name = "promptJson")]
        /// Restic snapshots JSON array.
        #[qproperty(QString, snapshots_json, cxx_name = "snapshotsJson")]
        type Autotakeout = super::AutotakeoutRust;
    }

    impl cxx_qt::Threading for Autotakeout {}

    #[auto_cxx_name]
    extern "RustQt" {
        /// Async response to `call`, `choose_folder`, or `choose_file`.
        #[qsignal]
        fn async_reply(self: Pin<&mut Autotakeout>, key: QString, json: QString);
        /// Tray icon, D-Bus launcher, or notification requested showing/toggling the window.
        #[qsignal]
        fn activate_requested(self: Pin<&mut Autotakeout>, json: QString);
        /// Toast feedback from background runner / tray actions.
        #[qsignal]
        fn toast_event(self: Pin<&mut Autotakeout>, message: QString, is_error: bool);
        /// Clean quit requested from the tray menu.
        #[qsignal]
        fn quit_requested(self: Pin<&mut Autotakeout>);

        #[qinvokable]
        fn start(self: Pin<&mut Autotakeout>);
        #[qinvokable]
        fn call(self: &Autotakeout, key: &QString, cmd: &QString, args_json: &QString);
        #[qinvokable]
        fn refresh(self: &Autotakeout);
        #[qinvokable]
        fn respond_prompt(self: &Autotakeout, answer: &QString);
        #[qinvokable]
        fn set_window_visible(self: &Autotakeout, visible: bool);
        #[qinvokable]
        fn choose_folder(self: &Autotakeout, key: &QString, current: &QString);
        #[qinvokable]
        fn choose_file(self: &Autotakeout, key: &QString, current: &QString, title: &QString);
        #[qinvokable]
        fn open_path(self: &Autotakeout, path: &QString);
        #[qinvokable]
        fn show_in_files(self: &Autotakeout, path: &QString);
        #[qinvokable]
        fn open_url(self: &Autotakeout, url: &QString);
        #[qinvokable]
        fn open_latch(self: &Autotakeout, autotype_query: &QString, password_only: bool);
        #[qinvokable]
        fn open_cairn(self: &Autotakeout, page: &QString, id: &QString);
        #[qinvokable]
        fn copy_text(self: &Autotakeout, text: &QString);
        #[qinvokable]
        fn clipboard_text(self: &Autotakeout) -> QString;
        #[qinvokable]
        fn env(self: &Autotakeout, name: &QString) -> QString;
        #[qinvokable]
        fn set_icon_theme(self: &Autotakeout, dark: bool);
        #[qinvokable]
        fn grab_windows(self: &Autotakeout, path: &QString);
        #[qinvokable]
        fn quit_app(self: &Autotakeout);
    }
}

pub use crate::controller::AutotakeoutRust;
