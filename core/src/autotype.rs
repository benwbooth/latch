//! Cross-platform Auto-Type engine.
//!
//! - **Linux**: Uses `xdg-desktop-portal`'s `RemoteDesktop` API (`ashpd`),
//!   persisting the restore token in `~/.cache/latch/portal_restore_token`
//!   (mode 0600) so the user approves keyboard injection only once. Works
//!   natively on Wayland (arbor, Hyprland, GNOME, KDE Plasma) without root or
//!   uinput.
//! - **macOS & Windows**: Uses native OS input injection (`enigo` ->
//!   `CGEventPost` / `SendInput`).
//!
//! Supports KeePassXC Auto-Type sequences:
//! `{USERNAME}`, `{PASSWORD}`, `{TOTP}`, `{TITLE}`, `{URL}`, `{NOTES}`,
//! `{S:<CustomField>}`, `{TAB}`, `{ENTER}`, `{SPACE}`, `{BACKSPACE}`,
//! `{DELETE}`, `{ESC}`, `{CLEARFIELD}`, `{DELAY <ms>}`.

use anyhow::Result;
use std::collections::HashMap;
use std::time::Duration;
use zeroize::Zeroizing;

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum AutoTypeStep {
    Text(String),
    Key(SpecialKey),
    ClearField,
    DelayMs(u64),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SpecialKey {
    Tab,
    Enter,
    Space,
    Backspace,
    Delete,
    Escape,
    Up,
    Down,
    Left,
    Right,
    Home,
    End,
}

#[derive(Debug, Clone, Default)]
pub struct AutoTypeContext {
    pub title: String,
    pub username: String,
    pub password: Zeroizing<String>,
    pub url: String,
    pub notes: String,
    pub totp: Option<String>,
    pub custom_fields: HashMap<String, String>,
}

/// Expand a KeePassXC Auto-Type sequence string into concrete steps.
pub fn parse_sequence(seq: &str, ctx: &AutoTypeContext) -> Vec<AutoTypeStep> {
    let mut steps = Vec::new();
    let mut literal = String::new();
    let chars: Vec<char> = seq.chars().collect();
    let mut i = 0;

    let flush = |lit: &mut String, out: &mut Vec<AutoTypeStep>| {
        if !lit.is_empty() {
            out.push(AutoTypeStep::Text(std::mem::take(lit)));
        }
    };

    while i < chars.len() {
        if chars[i] == '{' {
            if let Some(rel_end) = chars[i + 1..].iter().position(|&c| c == '}') {
                let token: String = chars[i + 1..i + 1 + rel_end].iter().collect();
                let upper = token.to_ascii_uppercase();
                let handled = match upper.as_str() {
                    "USERNAME" | "USER" => {
                        flush(&mut literal, &mut steps);
                        if !ctx.username.is_empty() {
                            steps.push(AutoTypeStep::Text(ctx.username.clone()));
                        }
                        true
                    }
                    "PASSWORD" | "PASS" => {
                        flush(&mut literal, &mut steps);
                        if !ctx.password.is_empty() {
                            steps.push(AutoTypeStep::Text(ctx.password.as_str().to_string()));
                        }
                        true
                    }
                    "TOTP" => {
                        flush(&mut literal, &mut steps);
                        if let Some(t) = &ctx.totp {
                            steps.push(AutoTypeStep::Text(t.clone()));
                        }
                        true
                    }
                    "TITLE" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Text(ctx.title.clone()));
                        true
                    }
                    "URL" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Text(ctx.url.clone()));
                        true
                    }
                    "NOTES" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Text(ctx.notes.clone()));
                        true
                    }
                    "TAB" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Tab));
                        true
                    }
                    "ENTER" | "RETURN" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Enter));
                        true
                    }
                    "SPACE" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Space));
                        true
                    }
                    "BACKSPACE" | "BS" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Backspace));
                        true
                    }
                    "DELETE" | "DEL" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Delete));
                        true
                    }
                    "ESC" | "ESCAPE" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Escape));
                        true
                    }
                    "UP" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Up));
                        true
                    }
                    "DOWN" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Down));
                        true
                    }
                    "LEFT" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Left));
                        true
                    }
                    "RIGHT" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Right));
                        true
                    }
                    "HOME" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::Home));
                        true
                    }
                    "END" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::Key(SpecialKey::End));
                        true
                    }
                    "CLEARFIELD" => {
                        flush(&mut literal, &mut steps);
                        steps.push(AutoTypeStep::ClearField);
                        true
                    }
                    _ if upper.starts_with("DELAY ") => {
                        if let Ok(ms) = upper[6..].trim().parse::<u64>() {
                            flush(&mut literal, &mut steps);
                            steps.push(AutoTypeStep::DelayMs(ms.min(10_000)));
                            true
                        } else {
                            false
                        }
                    }
                    _ if token.starts_with("S:") || token.starts_with("s:") => {
                        let key = &token[2..];
                        flush(&mut literal, &mut steps);
                        if let Some(val) = ctx.custom_fields.get(key) {
                            steps.push(AutoTypeStep::Text(val.clone()));
                        }
                        true
                    }
                    _ => false,
                };
                if handled {
                    i += rel_end + 2;
                    continue;
                }
            }
        }
        literal.push(chars[i]);
        i += 1;
    }
    flush(&mut literal, &mut steps);
    steps
}

/// Whether the RemoteDesktop portal has a saved restore token already.
pub fn has_portal_restore_token() -> bool {
    let p = crate::paths::portal_restore_token_path();
    std::fs::read_to_string(p)
        .map(|s| !s.trim().is_empty())
        .unwrap_or(false)
}

/// Clear any saved RemoteDesktop portal restore token.
pub fn clear_portal_restore_token() {
    let _ = std::fs::remove_file(crate::paths::portal_restore_token_path());
}

/// Pre-authorize (or verify) the Linux RemoteDesktop portal session so the
/// permission prompt happens immediately when requested in Settings.
pub fn authorize_portal() -> Result<()> {
    #[cfg(target_os = "linux")]
    {
        linux_portal::ensure_connected()
    }
    #[cfg(not(target_os = "linux"))]
    {
        Ok(())
    }
}

/// Execute an Auto-Type sequence into the currently focused window.
/// Waits `initial_delay_ms` first so Latch's picker/window can yield focus cleanly.
pub fn perform_autotype(
    sequence: &str,
    ctx: &AutoTypeContext,
    initial_delay_ms: u64,
) -> Result<()> {
    let steps = parse_sequence(sequence, ctx);
    if steps.is_empty() {
        return Ok(());
    }
    if initial_delay_ms > 0 {
        std::thread::sleep(Duration::from_millis(initial_delay_ms));
    }

    #[cfg(target_os = "linux")]
    {
        linux_portal::execute_steps(&steps)
    }

    #[cfg(any(target_os = "macos", target_os = "windows"))]
    {
        cross_platform::execute_steps(&steps)
    }

    #[cfg(not(any(target_os = "linux", target_os = "macos", target_os = "windows")))]
    {
        let _ = steps;
        Err(anyhow!("Auto-Type is not supported on this platform."))
    }
}

// --------------------------------------------------- Linux RemoteDesktop portal

#[cfg(target_os = "linux")]
mod linux_portal {
    use super::{AutoTypeStep, SpecialKey};
    use anyhow::{anyhow, Context, Result};
    use ashpd::desktop::remote_desktop::{
        DeviceType, KeyState, RemoteDesktop, SelectDevicesOptions,
    };
    use ashpd::desktop::PersistMode;
    use parking_lot::Mutex;
    use std::sync::{mpsc as std_mpsc, OnceLock};
    use std::time::Duration;
    use tokio::sync::mpsc;

    const KEY_LEFTCTRL: i32 = 29;
    const KEY_A: i32 = 30;
    const KEY_BACKSPACE: i32 = 14;

    struct PortalJob {
        steps: Vec<AutoTypeStep>,
        done: std_mpsc::SyncSender<Result<()>>,
    }

    struct PortalClient {
        tx: mpsc::UnboundedSender<PortalJob>,
    }

    static CLIENT: OnceLock<Mutex<Option<PortalClient>>> = OnceLock::new();

    fn keysym_for_char(c: char) -> i32 {
        match c {
            '\n' | '\r' => 0xff0d,
            '\t' => 0xff09,
            c if (0x20..=0x7e).contains(&(c as u32)) || (0xa0..=0xff).contains(&(c as u32)) => {
                c as i32
            }
            c => (0x0100_0000 | c as u32) as i32,
        }
    }

    fn keysym_for_special(k: SpecialKey) -> i32 {
        match k {
            SpecialKey::Tab => 0xff09,
            SpecialKey::Enter => 0xff0d,
            SpecialKey::Space => 0x0020,
            SpecialKey::Backspace => 0xff08,
            SpecialKey::Delete => 0xffff,
            SpecialKey::Escape => 0xff1b,
            SpecialKey::Up => 0xff52,
            SpecialKey::Down => 0xff54,
            SpecialKey::Left => 0xff51,
            SpecialKey::Right => 0xff53,
            SpecialKey::Home => 0xff50,
            SpecialKey::End => 0xff57,
        }
    }

    fn connect_new() -> Result<PortalClient> {
        let (tx, rx) = mpsc::unbounded_channel::<PortalJob>();
        let (ready_tx, ready_rx) = std_mpsc::sync_channel::<Result<()>>(1);

        std::thread::Builder::new()
            .name("latch-portal-rd".into())
            .spawn(move || {
                let rt = match tokio::runtime::Builder::new_current_thread()
                    .enable_all()
                    .build()
                {
                    Ok(r) => r,
                    Err(e) => {
                        let _ = ready_tx.send(Err(e.into()));
                        return;
                    }
                };
                rt.block_on(run_portal_loop(rx, ready_tx));
            })
            .context("spawn RemoteDesktop portal thread")?;

        match ready_rx.recv_timeout(Duration::from_secs(65)) {
            Ok(Ok(())) => Ok(PortalClient { tx }),
            Ok(Err(e)) => Err(e),
            Err(_) => Err(anyhow!("Timed out waiting for RemoteDesktop portal permission.")),
        }
    }

    async fn run_portal_loop(
        mut rx: mpsc::UnboundedReceiver<PortalJob>,
        ready_tx: std_mpsc::SyncSender<Result<()>>,
    ) {
        let setup = async {
            let proxy = RemoteDesktop::with_connection(crate::portal::connection()?).await?;
            let session = proxy.create_session(Default::default()).await?;
            let token_path = crate::paths::portal_restore_token_path();
            let saved = std::fs::read_to_string(&token_path).ok();
            let saved = saved.as_deref().map(str::trim).filter(|t| !t.is_empty());

            proxy
                .select_devices(
                    &session,
                    SelectDevicesOptions::default()
                        .set_devices(DeviceType::KEYBOARD)
                        .set_persist_mode(PersistMode::ExplicitlyRevoked)
                        .set_restore_token(saved),
                )
                .await?.response()?;

            let response = proxy
                .start(&session, None, Default::default())
                .await?
                .response()?;
            if !response.devices().contains(DeviceType::KEYBOARD) {
                return Err(anyhow!("RemoteDesktop keyboard access was denied."));
            }
            if let Some(token) = response.restore_token() {
                if let Some(parent) = token_path.parent() {
                    let _ = crate::security::ensure_private_dir(parent);
                }
                let _ = crate::security::write_atomic_private(&token_path, token.as_bytes());
            }
            Ok::<_, anyhow::Error>((proxy, session))
        };

        let setup = tokio::time::timeout(Duration::from_secs(60), setup).await
            .unwrap_or_else(|_| Err(anyhow!("RemoteDesktop permission request timed out. Try Authorize again.")));
        let (proxy, session) = match setup {
            Ok(pair) => {
                let _ = ready_tx.send(Ok(()));
                pair
            }
            Err(e) => {
                let _ = ready_tx.send(Err(e));
                return;
            }
        };

        let key_pause = Duration::from_millis(6);
        while let Some(job) = rx.recv().await {
            let res: Result<()> = async {
                for step in &job.steps {
                    match step {
                        AutoTypeStep::Text(text) => {
                            for c in text.chars() {
                                let sym = keysym_for_char(c);
                                proxy
                                    .notify_keyboard_keysym(
                                        &session,
                                        sym,
                                        KeyState::Pressed,
                                        Default::default(),
                                    )
                                    .await?;
                                proxy
                                    .notify_keyboard_keysym(
                                        &session,
                                        sym,
                                        KeyState::Released,
                                        Default::default(),
                                    )
                                    .await?;
                                tokio::time::sleep(key_pause).await;
                            }
                        }
                        AutoTypeStep::Key(k) => {
                            let sym = keysym_for_special(*k);
                            proxy
                                .notify_keyboard_keysym(
                                    &session,
                                    sym,
                                    KeyState::Pressed,
                                    Default::default(),
                                )
                                .await?;
                            proxy
                                .notify_keyboard_keysym(
                                    &session,
                                    sym,
                                    KeyState::Released,
                                    Default::default(),
                                )
                                .await?;
                            tokio::time::sleep(Duration::from_millis(25)).await;
                        }
                        AutoTypeStep::ClearField => {
                            proxy
                                .notify_keyboard_keycode(
                                    &session,
                                    KEY_LEFTCTRL,
                                    KeyState::Pressed,
                                    Default::default(),
                                )
                                .await?;
                            proxy
                                .notify_keyboard_keycode(
                                    &session,
                                    KEY_A,
                                    KeyState::Pressed,
                                    Default::default(),
                                )
                                .await?;
                            proxy
                                .notify_keyboard_keycode(
                                    &session,
                                    KEY_A,
                                    KeyState::Released,
                                    Default::default(),
                                )
                                .await?;
                            proxy
                                .notify_keyboard_keycode(
                                    &session,
                                    KEY_LEFTCTRL,
                                    KeyState::Released,
                                    Default::default(),
                                )
                                .await?;
                            tokio::time::sleep(Duration::from_millis(15)).await;
                            proxy
                                .notify_keyboard_keycode(
                                    &session,
                                    KEY_BACKSPACE,
                                    KeyState::Pressed,
                                    Default::default(),
                                )
                                .await?;
                            proxy
                                .notify_keyboard_keycode(
                                    &session,
                                    KEY_BACKSPACE,
                                    KeyState::Released,
                                    Default::default(),
                                )
                                .await?;
                        }
                        AutoTypeStep::DelayMs(ms) => {
                            tokio::time::sleep(Duration::from_millis(*ms)).await;
                        }
                    }
                }
                Ok(())
            }
            .await;
            let _ = job.done.send(res);
        }
    }

    pub fn ensure_connected() -> Result<()> {
        let cell = CLIENT.get_or_init(|| Mutex::new(None));
        let mut guard = cell.lock();
        if guard.is_none() {
            *guard = Some(connect_new()?);
        }
        Ok(())
    }

    pub fn execute_steps(steps: &[AutoTypeStep]) -> Result<()> {
        let cell = CLIENT.get_or_init(|| Mutex::new(None));
        let tx = {
            let mut guard = cell.lock();
            if guard.is_none() {
                *guard = Some(connect_new()?);
            }
            guard.as_ref().unwrap().tx.clone()
        };

        let (done_tx, done_rx) = std_mpsc::sync_channel(1);
        if tx
            .send(PortalJob {
                steps: steps.to_vec(),
                done: done_tx,
            })
            .is_err()
        {
            // Portal session expired — reconnect once and retry.
            let fresh = connect_new()?;
            let tx2 = fresh.tx.clone();
            *cell.lock() = Some(fresh);
            let (done_tx2, done_rx2) = std_mpsc::sync_channel(1);
            tx2.send(PortalJob {
                steps: steps.to_vec(),
                done: done_tx2,
            })
            .map_err(|_| anyhow!("RemoteDesktop portal session closed"))?;
            return done_rx2
                .recv_timeout(Duration::from_secs(30))
                .map_err(|_| anyhow!("Auto-Type timed out"))?;
        }
        done_rx
            .recv_timeout(Duration::from_secs(30))
            .map_err(|_| anyhow!("Auto-Type timed out"))?
    }
}

// --------------------------------------------------- macOS / Windows via enigo

#[cfg(any(target_os = "macos", target_os = "windows"))]
mod cross_platform {
    use super::{AutoTypeStep, SpecialKey};
    use anyhow::{anyhow, Result};
    use enigo::{Direction, Enigo, Key, Keyboard, Settings};
    use std::time::Duration;

    pub fn execute_steps(steps: &[AutoTypeStep]) -> Result<()> {
        let mut enigo =
            Enigo::new(&Settings::default()).map_err(|e| anyhow!("input init failed: {e}"))?;
        for step in steps {
            match step {
                AutoTypeStep::Text(t) => {
                    enigo.text(t).map_err(|e| anyhow!("type text failed: {e}"))?;
                }
                AutoTypeStep::Key(k) => {
                    let ek = match k {
                        SpecialKey::Tab => Key::Tab,
                        SpecialKey::Enter => Key::Return,
                        SpecialKey::Space => Key::Space,
                        SpecialKey::Backspace => Key::Backspace,
                        SpecialKey::Delete => Key::Delete,
                        SpecialKey::Escape => Key::Escape,
                        SpecialKey::Up => Key::UpArrow,
                        SpecialKey::Down => Key::DownArrow,
                        SpecialKey::Left => Key::LeftArrow,
                        SpecialKey::Right => Key::RightArrow,
                        SpecialKey::Home => Key::Home,
                        SpecialKey::End => Key::End,
                    };
                    enigo
                        .key(ek, Direction::Click)
                        .map_err(|e| anyhow!("key click failed: {e}"))?;
                }
                AutoTypeStep::ClearField => {
                    #[cfg(target_os = "macos")]
                    let mod_key = Key::Meta;
                    #[cfg(target_os = "windows")]
                    let mod_key = Key::Control;
                    let _ = enigo.key(mod_key, Direction::Press);
                    let _ = enigo.key(Key::Unicode('a'), Direction::Click);
                    let _ = enigo.key(mod_key, Direction::Release);
                    let _ = enigo.key(Key::Backspace, Direction::Click);
                }
                AutoTypeStep::DelayMs(ms) => {
                    std::thread::sleep(Duration::from_millis(*ms));
                }
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_keepassxc_autotype_sequence() {
        let mut custom = HashMap::new();
        custom.insert("PIN".into(), "4242".into());
        let ctx = AutoTypeContext {
            title: "GitHub".into(),
            username: "ben".into(),
            password: Zeroizing::new("s3cr3t!".into()),
            url: "https://github.com".into(),
            notes: String::new(),
            totp: Some("123456".into()),
            custom_fields: custom,
        };
        let steps = parse_sequence(
            "{CLEARFIELD}{USERNAME}{TAB}{PASSWORD}{DELAY 150}{ENTER}{TOTP}{S:PIN}",
            &ctx,
        );
        assert_eq!(
            steps,
            vec![
                AutoTypeStep::ClearField,
                AutoTypeStep::Text("ben".into()),
                AutoTypeStep::Key(SpecialKey::Tab),
                AutoTypeStep::Text("s3cr3t!".into()),
                AutoTypeStep::DelayMs(150),
                AutoTypeStep::Key(SpecialKey::Enter),
                AutoTypeStep::Text("123456".into()),
                AutoTypeStep::Text("4242".into()),
            ]
        );
    }
}
