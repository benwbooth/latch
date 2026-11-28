//! Single-instance D-Bus coordination on Linux (`io.github.benwbooth.Latch`).
//! Launching `latch --autotype`, `latch --lock`, or `latch path/to/vault.kdbx`
//! forwards immediately to the running window and exits.

use crate::bridge::ffi;
use cxx_qt::CxxQtThread;
use std::sync::Mutex;

#[cfg(target_os = "linux")]
use std::sync::OnceLock;

type Qt = CxxQtThread<ffi::Latch>;

struct State {
    qt: Option<Qt>,
    pending: Vec<String>,
}

static STATE: Mutex<State> = Mutex::new(State {
    qt: None,
    pending: Vec::new(),
});

pub fn attach(qt: Qt) {
    let mut st = STATE.lock().unwrap();
    for req in st.pending.drain(..) {
        let _ = qt.queue(move |s| crate::controller::activate(s, req));
    }
    st.qt = Some(qt);
}

#[cfg(target_os = "linux")]
mod linux_single {
    use super::*;

    const NAME: &str = "io.github.benwbooth.Latch";
    const PATH: &str = "/io/github/benwbooth/Latch";
    static CONN: OnceLock<zbus::blocking::Connection> = OnceLock::new();

    struct Own;

    #[zbus::interface(name = "io.github.benwbooth.Latch")]
    impl Own {
        fn activate(&self, request: &str) {
            let req = request.to_string();
            let mut st = STATE.lock().unwrap();
            match &st.qt {
                Some(qt) => {
                    let _ = qt.queue(move |s| crate::controller::activate(s, req));
                }
                None => st.pending.push(req),
            }
        }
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
                .call_method(Some(NAME), PATH, Some(NAME), "Activate", &(request.to_string(),))
                .is_err(),
            Err(_) => true,
        }
    }
}

pub fn claim_or_forward(request: &serde_json::Value) -> bool {
    #[cfg(target_os = "linux")]
    {
        linux_single::claim_or_forward(request)
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = request;
        true
    }
}
