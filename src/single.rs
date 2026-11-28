//! Single-instance coordination over Linux session D-Bus
//! (`io.github.benwbooth.Autotakeout`), so clicking the desktop launcher or a
//! monthly reminder notification immediately raises the existing tray window.

use crate::bridge::ffi;
use cxx_qt::CxxQtThread;

type Qt = CxxQtThread<ffi::Autotakeout>;

#[cfg(target_os = "linux")]
mod inner {
    use super::Qt;
    use std::sync::{Mutex, OnceLock};

    const NAME: &str = "io.github.benwbooth.Autotakeout";
    const PATH: &str = "/io/github/benwbooth/Autotakeout";

    struct State {
        qt: Option<Qt>,
        pending: Vec<String>,
    }
    static STATE: Mutex<State> = Mutex::new(State {
        qt: None,
        pending: Vec::new(),
    });
    static CONN: OnceLock<zbus::blocking::Connection> = OnceLock::new();

    struct Own;

    #[zbus::interface(name = "io.github.benwbooth.Autotakeout")]
    impl Own {
        fn activate(&self, request: &str) {
            deliver(request.to_string());
        }
    }

    fn deliver(req: String) {
        let mut st = STATE.lock().unwrap();
        match &st.qt {
            Some(qt) => {
                let _ = qt.queue(move |s| crate::controller::activate(s, req));
            }
            None => st.pending.push(req),
        }
    }

    pub fn attach(qt: Qt) {
        let mut st = STATE.lock().unwrap();
        for req in st.pending.drain(..) {
            let _ = qt.queue(move |s| crate::controller::activate(s, req));
        }
        st.qt = Some(qt);
    }

    pub fn claim_or_forward(request: &serde_json::Value) -> bool {
        let conn = zbus::blocking::connection::Builder::session()
            .and_then(|b| b.serve_at(PATH, Own))
            .and_then(|b| b.build());
        let Ok(c) = conn else { return true };
        use zbus::fdo::{RequestNameFlags, RequestNameReply};
        match c.request_name_with_flags(NAME, RequestNameFlags::DoNotQueue.into()) {
            Ok(RequestNameReply::PrimaryOwner) | Ok(RequestNameReply::AlreadyOwner) => {
                let _ = CONN.set(c);
                true
            }
            Ok(_) | Err(zbus::Error::NameTaken) => c
                .call_method(
                    Some(NAME),
                    PATH,
                    Some(NAME),
                    "Activate",
                    &(request.to_string(),),
                )
                .is_err(),
            Err(_) => true,
        }
    }
}

#[cfg(not(target_os = "linux"))]
mod inner {
    use super::Qt;
    pub fn attach(_qt: Qt) {}
    pub fn claim_or_forward(_request: &serde_json::Value) -> bool {
        true
    }
}

pub fn attach(qt: Qt) {
    inner::attach(qt);
}

pub fn claim_or_forward(request: &serde_json::Value) -> bool {
    inner::claim_or_forward(request)
}
