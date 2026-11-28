//! Global hotkeys registration (Wayland `xdg-desktop-portal` `GlobalShortcuts`
//! on Linux, plus compositor CLI triggers `latch --autotype` / `latch --lock`).

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HotkeyAction {
    QuickAutoType,
    LockVault,
}

/// Start listening for global hotkeys via `org.freedesktop.portal.GlobalShortcuts`
/// on Linux (Wayland). Silently degrades on desktops without the GlobalShortcuts
/// portal — users can always bind `latch --autotype` and `latch --lock` in their
/// compositor (arbor, Hyprland, KDE, GNOME).
#[cfg(target_os = "linux")]
static CONFIG: std::sync::OnceLock<tokio::sync::watch::Sender<(String, String)>> =
    std::sync::OnceLock::new();

pub fn update_shortcuts(autotype: String, lock: String) {
    #[cfg(target_os = "linux")]
    if let Some(sender) = CONFIG.get() {
        sender.send_replace((autotype, lock));
    }
    #[cfg(not(target_os = "linux"))]
    let _ = (autotype, lock);
}

pub fn start_global_shortcuts(
    preferred_autotype: String,
    preferred_lock: String,
    on_action: impl Fn(HotkeyAction) + Send + Sync + 'static,
) {
    #[cfg(target_os = "linux")]
    {
        if std::env::var_os("DBUS_SESSION_BUS_ADDRESS").is_none()
            || std::env::var_os("LATCH_NO_PORTAL").is_some()
        {
            return;
        }
        let (sender, mut changes) =
            tokio::sync::watch::channel((preferred_autotype, preferred_lock));
        if CONFIG.set(sender).is_err() {
            return;
        }
        std::thread::Builder::new()
            .name("latch-hotkeys".into())
            .spawn(move || {
                let Ok(rt) = tokio::runtime::Builder::new_current_thread()
                    .enable_all()
                    .build()
                else {
                    return;
                };
                rt.block_on(async move {
                    loop {
                        let (autotype, lock) = changes.borrow_and_update().clone();
                        tokio::select! {
                            result = run_portal_shortcuts(&autotype, &lock, &on_action) => {
                                if let Err(error) = result { eprintln!("latch: global shortcuts unavailable: {error:#}"); }
                                if changes.changed().await.is_err() { break; }
                            }
                            result = changes.changed() => { if result.is_err() { break; } }
                        }
                    }
                });
            })
            .ok();
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (preferred_autotype, preferred_lock, on_action);
    }
}

#[cfg(target_os = "linux")]
async fn run_portal_shortcuts(
    preferred_autotype: &str,
    preferred_lock: &str,
    on_action: &(impl Fn(HotkeyAction) + Send + Sync + 'static),
) -> anyhow::Result<()> {
    use ashpd::desktop::global_shortcuts::{GlobalShortcuts, NewShortcut};
    use futures_lite::StreamExt;

    let portal = GlobalShortcuts::with_connection(crate::portal::connection()?).await?;
    let session = portal.create_session(Default::default()).await?;

    let trigger = to_xdg_trigger(preferred_autotype);
    let lock_trigger = to_xdg_trigger(preferred_lock);
    let shortcuts = [
        NewShortcut::new("latch-autotype", "Latch Quick Auto-Type")
            .preferred_trigger(Some(trigger.as_str())),
        NewShortcut::new("latch-lock", "Lock Latch Vault")
            .preferred_trigger(Some(lock_trigger.as_str())),
    ];

    let _ = portal
        .bind_shortcuts(&session, &shortcuts, None, Default::default())
        .await?
        .response()?;

    let mut stream = portal.receive_activated().await?;
    while let Some(ev) = stream.next().await {
        match ev.shortcut_id() {
            "latch-autotype" => on_action(HotkeyAction::QuickAutoType),
            "latch-lock" => on_action(HotkeyAction::LockVault),
            _ => {}
        }
    }
    Ok(())
}

#[cfg(target_os = "linux")]
fn to_xdg_trigger(human: &str) -> String {
    human
        .split('+')
        .map(|part| match part.trim().to_ascii_lowercase().as_str() {
            "ctrl" | "control" => "CTRL".to_string(),
            "alt" => "ALT".to_string(),
            "shift" => "SHIFT".to_string(),
            "super" | "meta" | "logo" => "LOGO".to_string(),
            other => other.to_string(),
        })
        .collect::<Vec<_>>()
        .join("+")
}

#[cfg(all(test, target_os = "linux"))]
mod tests {
    #[test]
    fn two_handed_super_shortcuts_use_portal_logo_modifier() {
        assert_eq!(super::to_xdg_trigger("Super+P"), "LOGO+p");
        assert_eq!(super::to_xdg_trigger("Super+K"), "LOGO+k");
    }
}
