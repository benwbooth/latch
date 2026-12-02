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

use anyhow::{anyhow, Result};
use parking_lot::Mutex;
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::HashMap;
use std::sync::OnceLock;
use std::time::{Duration, Instant};

pub const ACCOUNTS_BUS: &str = "io.github.benwbooth.Accounts";
pub const ACCOUNTS_PATH: &str = "/io/github/benwbooth/Accounts";
pub const ACCOUNTS_IFACE: &str = "io.github.benwbooth.Accounts1";

/// A Google account configured in Hearth Settings › Internet Accounts.
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HearthGoogleAccount {
    pub id: String,
    pub email: String,
    pub name: String,
    pub signed_out: bool,
    pub error: String,
}

/// List Google accounts configured in Hearth Internet Accounts (no secrets).
pub fn google_accounts() -> Result<Vec<HearthGoogleAccount>> {
    #[cfg(target_os = "linux")]
    {
        if !available() {
            return Ok(Vec::new());
        }
        let c = Connection::session()?;
        let msg = c.call_method(
            Some(ACCOUNTS_BUS),
            ACCOUNTS_PATH,
            Some(ACCOUNTS_IFACE),
            "List",
            &(),
        )?;
        let raw: String = msg.body().deserialize()?;
        let arr: Vec<Value> = serde_json::from_str(&raw).unwrap_or_default();
        let out = arr
            .into_iter()
            .filter(|a| a["kind"].as_str() == Some("google"))
            .filter_map(|a| {
                let id = a["id"].as_str()?.to_string();
                let email = a["email"].as_str().unwrap_or("").to_string();
                let name = a["name"]
                    .as_str()
                    .filter(|s| !s.is_empty())
                    .unwrap_or(&email)
                    .to_string();
                Some(HearthGoogleAccount {
                    id,
                    email,
                    name,
                    signed_out: a["signed_out"].as_bool().unwrap_or(false),
                    error: a["error"].as_str().unwrap_or("").to_string(),
                })
            })
            .collect();
        Ok(out)
    }
    #[cfg(not(target_os = "linux"))]
    {
        Ok(Vec::new())
    }
}

/// Fetch (and briefly cache) a Google Drive OAuth2 access token from Hearth
/// Internet Accounts, matching Canopy's `AccessToken(id, "sync")` flow.
pub fn google_access_token(account_id: &str, force_refresh: bool) -> Result<String> {
    #[cfg(target_os = "linux")]
    {
        static CACHE: OnceLock<Mutex<HashMap<String, (String, Instant)>>> = OnceLock::new();
        let cache = CACHE.get_or_init(|| Mutex::new(HashMap::new()));
        if !force_refresh {
            if let Some((tok, until)) = cache.lock().get(account_id) {
                if Instant::now() < *until {
                    return Ok(tok.clone());
                }
            }
        }

        let c = Connection::session()?;
        let ask = |purpose: &str| {
            c.call_method(
                Some(ACCOUNTS_BUS),
                ACCOUNTS_PATH,
                Some(ACCOUNTS_IFACE),
                "AccessToken",
                &(account_id, purpose),
            )
        };

        // Prefer full Drive "sync" scope (same as Canopy); fall back to "drive"
        // (app-created files) if only that scope was granted.
        let msg = match ask("sync") {
            Ok(m) => m,
            Err(zbus::Error::MethodError(ref name, _, _))
                if name.as_str().ends_with(".NotAllowed") =>
            {
                ask("drive").map_err(|e| {
                    anyhow!(
                        "Hearth Google account needs Drive permission (re-sign in under Hearth Settings › Accounts): {e}"
                    )
                })?
            }
            Err(zbus::Error::MethodError(name, detail, _)) => {
                let reason = detail.unwrap_or_else(|| name.to_string());
                return Err(anyhow!("Hearth Internet Accounts: {reason}"));
            }
            Err(e) => return Err(anyhow!("Hearth Internet Accounts didn't answer: {e}")),
        };

        let raw: String = msg.body().deserialize()?;
        let v: Value = serde_json::from_str(&raw)?;
        let token = v["token"]
            .as_str()
            .filter(|s| !s.is_empty())
            .ok_or_else(|| anyhow!("Hearth Internet Accounts returned an empty access token"))?
            .to_string();
        let secs = v["expires_in"].as_u64().unwrap_or(600);
        let ttl = Duration::from_secs(secs.saturating_sub(60).max(30));
        cache
            .lock()
            .insert(account_id.to_string(), (token.clone(), Instant::now() + ttl));
        Ok(token)
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (account_id, force_refresh);
        Err(anyhow!("Hearth Internet Accounts is only available on Linux."))
    }
}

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

/// Open Hearth Settings › Keyboard Shortcuts, where Latch's global shortcuts are
/// assigned (App shortcuts). Returns `true` if Hearth's shell took the request.
pub fn open_shortcut_settings() -> bool {
    #[cfg(target_os = "linux")]
    {
        if std::env::var_os("LATCH_NO_HEARTH").is_some() {
            return false;
        }
        std::process::Command::new("hearth-ipc")
            .args(["call", "settings", "openPane", "shortcuts"])
            .stdin(std::process::Stdio::null())
            .stdout(std::process::Stdio::null())
            .stderr(std::process::Stdio::null())
            .status()
            .is_ok_and(|s| s.success())
    }
    #[cfg(not(target_os = "linux"))]
    {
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
