//! A portal connection registered before process hardening hides /proc metadata.
#[cfg(target_os = "linux")]
mod linux {
    use anyhow::{Context, Result};
    use ashpd::zbus::{self, wire::Variant};
    use std::{collections::HashMap, sync::OnceLock, time::Duration};

    pub const APP_ID: &str = "io.github.benwbooth.latch";
    static CONNECTION: OnceLock<Result<zbus::Connection, String>> = OnceLock::new();

    fn ensure_desktop_entry() -> Result<()> {
        let filename = format!("{APP_ID}.desktop");
        let home = dirs::data_dir().context("Find application data directory")?;
        let icon = home.join("icons/hicolor/scalable/apps/latch.svg");
        if !icon.is_file() {
            std::fs::create_dir_all(icon.parent().unwrap())?;
            std::fs::write(&icon, include_bytes!("../../icons/latch.svg"))?;
        }
        let mut roots = vec![home.clone()];
        roots.extend(std::env::split_paths(
            &std::env::var_os("XDG_DATA_DIRS")
                .unwrap_or_else(|| "/usr/local/share:/usr/share".into()),
        ));
        let target = home.join("applications").join(&filename);
        let generated = std::fs::read_to_string(&target).ok().is_some_and(|s| {
            s.contains("X-Latch-Portal-Identity=true")
                || (s.contains("NoDisplay=true") && s.contains("Exec=latch %f"))
        });
        if roots.iter().any(|p| {
            let path = p.join("applications").join(&filename);
            path.is_file() && !(path == target && generated)
        }) {
            return Ok(());
        }
        let executable = std::env::current_exe()?
            .to_string_lossy()
            .into_owned()
            .replace('\\', "\\\\")
            .replace('"', "\\\"")
            .replace('%', "%%");
        let desktop = include_str!("../../data/latch.desktop")
            .replace(
                "[Desktop Entry]",
                "[Desktop Entry]\nNoDisplay=true\nX-Latch-Portal-Identity=true",
            )
            .replace("Exec=latch", &format!("Exec=\"{executable}\""))
            .replace("Icon=latch", &format!("Icon={}", icon.display()));
        std::fs::create_dir_all(home.join("applications"))?;
        std::fs::write(target, desktop)?;
        Ok(())
    }

    /// Call before loading secrets and before PR_SET_DUMPABLE=0. This requests
    /// no keyboard permission; it only establishes the application's identity.
    pub fn initialize() {
        CONNECTION.get_or_init(|| {
            if let Err(e) = ensure_desktop_entry() {
                return Err(format!("Install portal desktop identity: {e:#}"));
            }
            let (tx, rx) = std::sync::mpsc::sync_channel(1);
            if let Err(e) = std::thread::Builder::new()
                .name("latch-portal-bus".into())
                .spawn(move || {
                    let rt = match tokio::runtime::Builder::new_current_thread()
                        .enable_all()
                        .build()
                    {
                        Ok(rt) => rt,
                        Err(e) => {
                            let _ = tx.send(Err(e.to_string()));
                            return;
                        }
                    };
                    rt.block_on(async {
                        let result = tokio::time::timeout(Duration::from_secs(5), async {
                            let conn = zbus::Connection::session().await?;
                            conn.call_method(
                                Some("org.freedesktop.portal.Desktop"),
                                "/org/freedesktop/portal/desktop",
                                Some("org.freedesktop.host.portal.Registry"),
                                "Register",
                                &(APP_ID, HashMap::<&str, Variant<'_>>::new()),
                            )
                            .await?;
                            Ok::<_, zbus::Error>(conn)
                        })
                        .await
                        .map_err(|_| "Portal registration timed out".to_owned())
                        .and_then(|r| r.map_err(|e| e.to_string()));
                        let keep_alive = result.is_ok();
                        let _ = tx.send(result);
                        if keep_alive {
                            std::future::pending::<()>().await;
                        }
                    });
                })
            {
                return Err(e.to_string());
            }
            rx.recv_timeout(Duration::from_secs(6))
                .unwrap_or_else(|_| Err("Portal registration timed out".into()))
        });
    }

    pub fn connection() -> Result<zbus::Connection> {
        match CONNECTION.get() {
            Some(Ok(conn)) => Ok(conn.clone()),
            Some(Err(error)) => anyhow::bail!("Desktop portal registration failed: {error}"),
            None => anyhow::bail!(
                "Desktop portal identity was not registered before process hardening."
            ),
        }
    }
}

#[cfg(target_os = "linux")]
pub use linux::{connection, initialize};
#[cfg(not(target_os = "linux"))]
pub fn initialize() {}

#[cfg(all(test, target_os = "linux"))]
mod tests {
    #[test]
    #[ignore = "opens the live RemoteDesktop permission dialog"]
    fn live_hardened_portal_authorization() {
        super::initialize();
        let _connection = super::connection().expect("Register portal identity");
        crate::security::harden_process();
        crate::autotype::authorize_portal().expect("Authorize keyboard while process is hardened");
        assert_eq!(unsafe { libc::prctl(libc::PR_GET_DUMPABLE) }, 0);
    }
}
