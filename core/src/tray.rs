//! System tray icon (StatusNotifierItem via `ksni` on Linux — matches Hearth's
//! top menu bar cleanly) and desktop notifications.

use std::sync::Arc;

#[derive(Debug, Clone)]
pub struct TrayFavorite {
    pub uuid: String,
    pub title: String,
    pub username: String,
}

#[derive(Debug, Clone)]
pub struct TrayState {
    pub unlocked: bool,
    pub vault_name: String,
    pub syncing: bool,
    pub cloud_connected: bool,
    pub favorites: Vec<TrayFavorite>,
}

pub trait TrayCallbacks: Send + Sync + 'static {
    fn state(&self) -> TrayState;
    fn show_window(&self);
    fn open_quick_autotype(&self);
    fn lock_vault(&self);
    fn sync_now(&self);
    fn copy_favorite_password(&self, uuid: &str);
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
    use ksni::menu::{MenuItem, StandardItem, SubMenu};

    struct LatchTray {
        cb: Arc<dyn TrayCallbacks>,
    }

    fn icon_dir() -> String {
        if let Ok(d) = std::env::var("LATCH_ICON_DIR") {
            return d;
        }
        std::env::current_exe()
            .ok()
            .and_then(|e| e.parent().and_then(|b| b.parent()).map(|p| p.join("share/icons")))
            .filter(|p| p.is_dir())
            .map(|p| p.to_string_lossy().into_owned())
            .unwrap_or_default()
    }

    fn dark_bar() -> bool {
        let p = crate::paths::hearth_settings_path();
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

    impl ksni::Tray for LatchTray {
        fn id(&self) -> String {
            "latch".into()
        }
        fn title(&self) -> String {
            "Latch".into()
        }
        fn icon_theme_path(&self) -> String {
            icon_dir()
        }
        fn icon_name(&self) -> String {
            let st = self.cb.state();
            let variant = if st.syncing {
                "syncing"
            } else if st.unlocked {
                "unlocked"
            } else {
                "locked"
            };
            format!("latch-tray-{variant}-{}", if dark_bar() { "dark" } else { "light" })
        }
        fn tool_tip(&self) -> ksni::ToolTip {
            let st = self.cb.state();
            let desc = if st.syncing {
                format!("Syncing {}…", st.vault_name)
            } else if st.unlocked {
                format!("Unlocked: {}", st.vault_name)
            } else {
                "Locked".into()
            };
            ksni::ToolTip {
                title: "Latch".into(),
                description: desc,
                ..Default::default()
            }
        }
        fn activate(&mut self, _x: i32, _y: i32) {
            self.cb.show_window();
        }
        fn menu(&self) -> Vec<MenuItem<Self>> {
            let st = self.cb.state();
            let status_label = if st.syncing {
                format!("Syncing {}…", st.vault_name)
            } else if st.unlocked {
                format!("Unlocked · {}", st.vault_name)
            } else {
                "Vault Locked".into()
            };

            let mut m: Vec<MenuItem<Self>> = vec![
                StandardItem {
                    label: status_label,
                    enabled: false,
                    ..Default::default()
                }
                .into(),
                MenuItem::Separator,
            ];

            let cb = self.cb.clone();
            m.push(
                StandardItem {
                    label: "Open Latch".into(),
                    icon_name: "dialog-password".into(),
                    activate: Box::new(move |_| cb.show_window()),
                    ..Default::default()
                }
                .into(),
            );

            let cb = self.cb.clone();
            m.push(
                StandardItem {
                    label: "Quick Auto-Type…".into(),
                    icon_name: "input-keyboard".into(),
                    enabled: st.unlocked,
                    activate: Box::new(move |_| cb.open_quick_autotype()),
                    ..Default::default()
                }
                .into(),
            );

            if st.unlocked && !st.favorites.is_empty() {
                let items: Vec<MenuItem<Self>> = st
                    .favorites
                    .iter()
                    .take(10)
                    .map(|fav| {
                        let cb = self.cb.clone();
                        let id = fav.uuid.clone();
                        let lbl = if fav.username.is_empty() {
                            fav.title.clone()
                        } else {
                            format!("{} ({})", fav.title, fav.username)
                        };
                        StandardItem {
                            label: lbl,
                            icon_name: "edit-copy".into(),
                            activate: Box::new(move |_| cb.copy_favorite_password(&id)),
                            ..Default::default()
                        }
                        .into()
                    })
                    .collect();
                m.push(
                    SubMenu {
                        label: "Copy Favorite Password".into(),
                        submenu: items,
                        ..Default::default()
                    }
                    .into(),
                );
            }

            m.push(MenuItem::Separator);

            if st.unlocked && st.cloud_connected {
                let cb = self.cb.clone();
                m.push(
                    StandardItem {
                        label: "Sync Cloud Now".into(),
                        icon_name: "view-refresh".into(),
                        activate: Box::new(move |_| cb.sync_now()),
                        ..Default::default()
                    }
                    .into(),
                );
            }

            if st.unlocked {
                let cb = self.cb.clone();
                m.push(
                    StandardItem {
                        label: "Lock Vault".into(),
                        icon_name: "system-lock-screen".into(),
                        activate: Box::new(move |_| cb.lock_vault()),
                        ..Default::default()
                    }
                    .into(),
                );
            }

            m.push(MenuItem::Separator);
            let cb = self.cb.clone();
            m.push(
                StandardItem {
                    label: "Quit Latch".into(),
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
            || std::env::var_os("LATCH_NO_TRAY").is_some()
        {
            return TrayHandle { refresh: None };
        }
        let tray = LatchTray { cb };
        match tray.assume_sni_available(true).spawn() {
            Ok(h) => TrayHandle {
                refresh: Some(Box::new(move || {
                    h.update(|_| {});
                })),
            },
            Err(e) => {
                eprintln!("latch: tray icon unavailable ({e})");
                TrayHandle { refresh: None }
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

/// Send a desktop notification (non-fatal if no notification daemon is present).
pub fn notify(summary: &str, body: &str) {
    #[cfg(target_os = "linux")]
    {
        let summary = summary.to_string();
        let body = body.to_string();
        std::thread::spawn(move || {
            let Ok(c) = zbus::blocking::Connection::session() else {
                return;
            };
            let hints: std::collections::HashMap<&str, zbus::zvariant::Value> =
                std::collections::HashMap::from([(
                    "desktop-entry",
                    zbus::zvariant::Value::from("latch"),
                )]);
            let _ = c.call_method(
                Some("org.freedesktop.Notifications"),
                "/org/freedesktop/Notifications",
                Some("org.freedesktop.Notifications"),
                "Notify",
                &(
                    "Latch",
                    0u32,
                    "latch",
                    summary.as_str(),
                    body.as_str(),
                    Vec::<&str>::new(),
                    hints,
                    5000i32,
                ),
            );
        });
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (summary, body);
    }
}
