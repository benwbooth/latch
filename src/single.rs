//! Single-instance D-Bus coordination on Linux (`io.github.benwbooth.Latch`).
//! Launching `latch`, `latch --autotype`, `latch --lock`, or `latch path/to/vault.kdbx`
//! while Latch runs forwards to the running window (raising it) and exits: there is never a
//! second Latch on the same screen. Sample and screenshot copies (`--sample`,
//! `LATCH_SCREENSHOT`) never own the name; they run only where no Latch is on their display
//! (a headless test session), else they raise that Latch and exit too.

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

    /// The Wayland display a process draws on (`wayland-0` when unset, like libwayland).
    fn display_of(environ: &[u8]) -> String {
        environ
            .split(|b| *b == 0)
            .find_map(|kv| kv.strip_prefix(b"WAYLAND_DISPLAY="))
            .map(|v| String::from_utf8_lossy(v).into_owned())
            .unwrap_or_else(|| "wayland-0".to_owned())
    }

    fn own_display() -> String {
        std::env::var("WAYLAND_DISPLAY").unwrap_or_else(|_| "wayland-0".to_owned())
    }

    /// Whether the Latch that owns the name draws on another display than this process (a
    /// headless test session's, say). Unknown counts as the same display.
    fn owner_elsewhere(c: &zbus::blocking::Connection) -> bool {
        let Ok(dbus) = zbus::blocking::fdo::DBusProxy::new(c) else {
            return false;
        };
        let Ok(name) = zbus::names::BusName::try_from(NAME) else {
            return false;
        };
        let Ok(pid) = dbus.get_connection_unix_process_id(name) else {
            return false;
        };
        match std::fs::read(format!("/proc/{pid}/environ")) {
            Ok(env) => display_of(&env) != own_display(),
            Err(_) => false,
        }
    }

    /// Asks the running Latch to show itself (and do `request`). It may be busy for a moment
    /// (starting up, unlocking), so keep asking for a few seconds; either way this process
    /// doesn't start a second Latch.
    fn forward(c: &zbus::blocking::Connection, request: &serde_json::Value) {
        let body = request.to_string();
        for _ in 0..15 {
            if c.call_method(Some(NAME), PATH, Some(NAME), "Activate", &(body.as_str(),))
                .is_ok()
            {
                return;
            }
            std::thread::sleep(std::time::Duration::from_millis(200));
        }
        eprintln!("latch: Latch is already running but didn't answer; not starting a second one");
    }

    pub fn claim_or_forward(request: &serde_json::Value) -> bool {
        let sample = std::env::var_os("LATCH_SAMPLE").is_some()
            || std::env::var_os("LATCH_SCREENSHOT").is_some();
        let conn = zbus::blocking::connection::Builder::session()
            .and_then(|b| b.serve_at(PATH, Own))
            .and_then(|b| b.build());
        // No session bus: nothing to coordinate with.
        let Ok(c) = conn else { return true };
        use zbus::fdo::{RequestNameFlags, RequestNameReply};
        if sample {
            // Sample/screenshot copies never take the name (the real Latch must get it).
            let running = zbus::blocking::fdo::DBusProxy::new(&c)
                .ok()
                .and_then(|d| {
                    zbus::names::BusName::try_from(NAME)
                        .ok()
                        .and_then(|n| d.name_has_owner(n).ok())
                })
                .unwrap_or(false);
            if running && !owner_elsewhere(&c) {
                forward(&c, &serde_json::json!({}));
                return false;
            }
            return true;
        }
        match c.request_name_with_flags(NAME, RequestNameFlags::DoNotQueue.into()) {
            Ok(RequestNameReply::PrimaryOwner) | Ok(RequestNameReply::AlreadyOwner) => {
                let _ = CONN.set(c);
                true
            }
            Ok(_) | Err(zbus::Error::NameTaken) => {
                if owner_elsewhere(&c) {
                    // The Latch that has the name is on another display (a test session):
                    // run here without the name.
                    return true;
                }
                forward(&c, request);
                false
            }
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
