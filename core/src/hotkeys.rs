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
pub fn start_global_shortcuts(
    preferred_autotype: String,
    on_action: impl Fn(HotkeyAction) + Send + Sync + 'static,
) {
    #[cfg(target_os = "linux")]
    {
        if std::env::var_os("DBUS_SESSION_BUS_ADDRESS").is_none()
            || std::env::var_os("LATCH_NO_PORTAL").is_some()
        {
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
                    let _ = run_portal_shortcuts(&preferred_autotype, on_action).await;
                });
            })
            .ok();
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = (preferred_autotype, on_action);
    }
}

#[cfg(target_os = "linux")]
async fn run_portal_shortcuts(
    preferred_autotype: &str,
    on_action: impl Fn(HotkeyAction) + Send + Sync + 'static,
) -> anyhow::Result<()> {
    use ashpd::desktop::global_shortcuts::{GlobalShortcuts, NewShortcut};
    use futures_lite::StreamExt;

    let portal = GlobalShortcuts::new().await?;
    let session = portal.create_session(Default::default()).await?;

    let trigger = to_xdg_trigger(preferred_autotype);
    let shortcuts = [
        NewShortcut::new("latch-autotype", "Latch Quick Auto-Type")
            .preferred_trigger(Some(trigger.as_str())),
        NewShortcut::new("latch-lock", "Lock Latch Vault")
            .preferred_trigger(Some("CTRL+ALT+l")),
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
