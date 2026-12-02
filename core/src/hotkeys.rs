//! Global hotkeys registration (Wayland `xdg-desktop-portal` `GlobalShortcuts`
//! on Linux, plus compositor CLI triggers `latch --autotype` / `latch --lock`).

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HotkeyAction {
    QuickAutoType,
    LockVault,
    /// Type username, Tab, password, Enter into the focused window's entry.
    TypeLogin,
    /// Type username, Enter.
    TypeUser,
    /// Type password, Enter.
    TypePass,
}

impl HotkeyAction {
    /// The `autotype_entry` mode a typing shortcut uses (`None`: not a typing shortcut).
    pub fn autotype_mode(self) -> Option<&'static str> {
        match self {
            HotkeyAction::TypeLogin => Some("login"),
            HotkeyAction::TypeUser => Some("user_enter"),
            HotkeyAction::TypePass => Some("pass_enter"),
            HotkeyAction::QuickAutoType | HotkeyAction::LockVault => None,
        }
    }
}

/// The typing shortcuts' suggested keys. The desktop only uses a suggestion
/// while the shortcut has no key and nothing else has that key; users change
/// them in the desktop's settings (Hearth: Settings > Keyboard Shortcuts >
/// App shortcuts).
#[cfg(target_os = "linux")]
const LOGIN_KEY: &str = "Super+Shift+L";
#[cfg(target_os = "linux")]
const USER_KEY: &str = "Super+Shift+U";
#[cfg(target_os = "linux")]
const PASS_KEY: &str = "Super+Shift+P";

/// Every shortcut Latch registers: portal id, description (what the desktop's
/// shortcut settings show), action.
pub const SHORTCUTS: [(&str, &str, HotkeyAction); 5] = [
    ("latch-autotype", "Latch Quick Auto-Type", HotkeyAction::QuickAutoType),
    ("latch-lock", "Lock Latch Vault", HotkeyAction::LockVault),
    ("latch-type-login", "Latch: type username, Tab, password, Enter", HotkeyAction::TypeLogin),
    ("latch-type-user", "Latch: type username, Enter", HotkeyAction::TypeUser),
    ("latch-type-pass", "Latch: type password, Enter", HotkeyAction::TypePass),
];

/// A registered shortcut and the key the desktop assigned it (empty: none).
#[derive(Debug, Clone, serde::Serialize)]
pub struct BoundShortcut {
    pub id: String,
    pub description: String,
    pub trigger: String,
}

static BOUND: std::sync::Mutex<Vec<BoundShortcut>> = std::sync::Mutex::new(Vec::new());

/// The shortcuts as the desktop last reported them (empty when the portal is unavailable).
pub fn bound_shortcuts() -> Vec<BoundShortcut> {
    BOUND.lock().map(|b| b.clone()).unwrap_or_default()
}

#[cfg(target_os = "linux")]
fn remember(shortcuts: &[ashpd::desktop::global_shortcuts::Shortcut]) {
    let bound = SHORTCUTS
        .iter()
        .map(|(id, description, _)| BoundShortcut {
            id: (*id).to_string(),
            description: (*description).to_string(),
            trigger: shortcuts
                .iter()
                .find(|s| s.id() == *id)
                .map(|s| s.trigger_description().to_string())
                .unwrap_or_default(),
        })
        .collect();
    if let Ok(mut b) = BOUND.lock() {
        *b = bound;
    }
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
    let login_trigger = to_xdg_trigger(LOGIN_KEY);
    let user_trigger = to_xdg_trigger(USER_KEY);
    let pass_trigger = to_xdg_trigger(PASS_KEY);
    let shortcuts: Vec<NewShortcut> = SHORTCUTS
        .iter()
        .map(|(id, description, action)| {
            let preferred = match action {
                HotkeyAction::QuickAutoType => Some(trigger.as_str()),
                HotkeyAction::LockVault => Some(lock_trigger.as_str()),
                HotkeyAction::TypeLogin => Some(login_trigger.as_str()),
                HotkeyAction::TypeUser => Some(user_trigger.as_str()),
                HotkeyAction::TypePass => Some(pass_trigger.as_str()),
            };
            NewShortcut::new(*id, *description).preferred_trigger(preferred)
        })
        .collect();

    let bound = portal
        .bind_shortcuts(&session, &shortcuts, None, Default::default())
        .await?
        .response()?;
    remember(bound.shortcuts());

    let mut activated = portal.receive_activated().await?;
    let mut changed = portal.receive_shortcuts_changed().await?;
    loop {
        tokio::select! {
            ev = activated.next() => {
                let Some(ev) = ev else { break };
                if let Some((_, _, action)) = SHORTCUTS.iter().find(|(id, _, _)| *id == ev.shortcut_id()) {
                    on_action(*action);
                }
            }
            ev = changed.next() => {
                let Some(ev) = ev else { break };
                remember(ev.shortcuts());
            }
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
        assert_eq!(super::to_xdg_trigger(super::LOGIN_KEY), "LOGO+SHIFT+l");
    }
}
