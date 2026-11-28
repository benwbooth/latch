//! Integration with Hearth's desktop hub:
//! - Settings › Accounts › Cloud Drives (`io.github.benwbooth.Accounts` D-Bus),
//!   so users add/manage their rclone cloud drives in one place across Hearth,
//!   Grove, Canopy, Almanac, and Latch.
//! - Live appearance sync from `~/.config/hearth/settings.json` (light/dark,
//!   accent colour, reduce motion).
//! - Session lock / sleep monitoring (`org.freedesktop.login1` + Hearth lock
//!   file) for automatic vault locking.
//!
//! On macOS, Windows, or Linux desktops without Hearth, every function degrades
//! gracefully to standalone cross-platform mode.

#[cfg(target_os = "linux")]
use zbus::blocking::Connection;

pub const ACCOUNTS_BUS: &str = "io.github.benwbooth.Accounts";
pub const ACCOUNTS_PATH: &str = "/io/github/benwbooth/Accounts";
pub const ACCOUNTS_IFACE: &str = "io.github.benwbooth.Accounts1";

/// Read Hearth's `appearance` JSON block (`mode`, `accent`, `reduceMotion`) if present.
pub fn appearance_json() -> String {
    let p = crate::paths::hearth_settings_path();
    let Ok(text) = std::fs::read_to_string(p) else {
        return "{}".into();
    };
    let Ok(val) = serde_json::from_str::<serde_json::Value>(&text) else {
        return "{}".into();
    };
    if val["appearance"].is_object() {
        val["appearance"].to_string()
    } else {
        "{}".into()
    }
}

/// Whether Hearth's Accounts / Cloud Drives hub D-Bus service is available.
pub fn available() -> bool {
    #[cfg(target_os = "linux")]
    {
        if std::env::var_os("LATCH_NO_HEARTH").is_some() {
            return false;
        }
        let Ok(c) = Connection::session() else {
            return false;
        };
        if c.call_method(
            Some("org.freedesktop.DBus"),
            "/org/freedesktop/DBus",
            Some("org.freedesktop.DBus"),
            "NameHasOwner",
            &(ACCOUNTS_BUS,),
        )
        .ok()
        .and_then(|r| r.body().deserialize::<bool>().ok())
            == Some(true)
        {
            return true;
        }
        c.call_method(
            Some("org.freedesktop.DBus"),
            "/org/freedesktop/DBus",
            Some("org.freedesktop.DBus"),
            "ListActivatableNames",
            &(),
        )
        .ok()
        .and_then(|r| r.body().deserialize::<Vec<String>>().ok())
        .is_some_and(|v| v.iter().any(|n| n == ACCOUNTS_BUS))
    }
    #[cfg(not(target_os = "linux"))]
    {
        false
    }
}

/// Open Hearth Settings › Accounts › Cloud Drives (`arg`: `"clouddrives"`,
/// `"clouddrives:add"`, `"clouddrives:edit:<name>"`). Returns `true` if Hearth
/// handled the request.
pub fn open_settings(arg: &str) -> bool {
    #[cfg(target_os = "linux")]
    {
        let Ok(c) = Connection::session() else {
            return false;
        };
        c.call_method(
            Some(ACCOUNTS_BUS),
            ACCOUNTS_PATH,
            Some(ACCOUNTS_IFACE),
            "OpenSettings",
            &(arg,),
        )
        .ok()
        .and_then(|m| m.body().deserialize::<bool>().ok())
        .unwrap_or(false)
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = arg;
        false
    }
}

pub fn open_cloud_drives() -> bool {
    open_settings("clouddrives")
}

pub fn open_add_cloud_drive() -> bool {
    open_settings("clouddrives:add")
}

/// Watch systemd-logind `PrepareForSleep` and `Lock` / `SessionLocked` signals
/// on Linux to automatically lock open vaults when the laptop sleeps or the
/// screen locks.
pub fn watch_system_lock(on_lock: impl Fn(&'static str) + Send + Sync + 'static) {
    #[cfg(target_os = "linux")]
    {
        use std::sync::Arc;
        let cb = Arc::new(on_lock);

        // 1. System bus: org.freedesktop.login1.Manager PrepareForSleep
        let cb_sleep = cb.clone();
        std::thread::Builder::new()
            .name("latch-sleep-watch".into())
            .spawn(move || {
                let Ok(sys) = Connection::system() else {
                    return;
                };
                let Ok(proxy) = zbus::blocking::Proxy::new(
                    &sys,
                    "org.freedesktop.login1",
                    "/org/freedesktop/login1",
                    "org.freedesktop.login1.Manager",
                ) else {
                    return;
                };
                if let Ok(sigs) = proxy.receive_signal("PrepareForSleep") {
                    for sig in sigs {
                        if let Ok(going_to_sleep) = sig.body().deserialize::<bool>() {
                            if going_to_sleep {
                                cb_sleep("sleep");
                            }
                        }
                    }
                }
            })
            .ok();

        // 2. Session bus: org.freedesktop.ScreenSaver ActiveChanged + Hearth lock file
        let cb_screen = cb;
        std::thread::Builder::new()
            .name("latch-screenlock-watch".into())
            .spawn(move || {
                let Ok(sess) = Connection::session() else {
                    return;
                };
                let Ok(proxy) = zbus::blocking::Proxy::new(
                    &sess,
                    "org.freedesktop.ScreenSaver",
                    "/org/freedesktop/ScreenSaver",
                    "org.freedesktop.ScreenSaver",
                ) else {
                    return;
                };
                if let Ok(sigs) = proxy.receive_signal("ActiveChanged") {
                    for sig in sigs {
                        if let Ok(active) = sig.body().deserialize::<bool>() {
                            if active {
                                cb_screen("screen_lock");
                            }
                        }
                    }
                }
            })
            .ok();
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = on_lock;
    }
}
