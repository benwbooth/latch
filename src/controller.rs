//! Main Rust controller backing the `Latch` QML object.
//!
//! Coordinates the unlocked KDBX vault, Hearth/rclone cloud sync, KeePassXC-
//! compatible NaCl browser server, RemoteDesktop Auto-Type, GlobalShortcuts,
//! system tray icon, auto-lock timers, and secure clipboard auto-clear.

use crate::bridge::ffi;
use crate::desktop;
use anyhow::{anyhow, bail, Result};
use cxx_qt::{CxxQtThread, CxxQtType, Threading};
use cxx_qt_lib::QString;
use latch_core::autotype::{self, AutoTypeContext};
use latch_core::browser::{self, BrowserHost, BrowserProtocol};
use latch_core::cloud_sync;
use latch_core::config::{AppSettings, CloudSyncLink};
use latch_core::generator::{PassphraseOptions, PasswordOptions};
use latch_core::hearth;
use latch_core::login_check;
use latch_core::hotkeys::{self, HotkeyAction};
use latch_core::tray::{self, TrayCallbacks, TrayFavorite, TrayHandle, TrayState};
use latch_core::vault::{EntryInput, Vault, VaultCredentials};
use parking_lot::{Condvar, Mutex};
use serde_json::{json, Value};
use std::collections::HashMap;
use std::path::PathBuf;
use std::pin::Pin;
use std::sync::atomic::{AtomicBool, AtomicU64, Ordering};
use std::sync::{mpsc, Arc};
use std::time::{Duration, Instant};
use zeroize::Zeroizing;

fn qs(s: &str) -> QString {
    QString::from(s)
}

type Qt = CxxQtThread<ffi::Latch>;

#[derive(Default)]
struct QuickUnlock {
    generation: u64,
    credentials: Option<(PathBuf, VaultCredentials)>,
}

pub struct SharedCore {
    quick_unlock: Mutex<QuickUnlock>,
    autotype_target: Mutex<Option<u64>>,
    /// The captured destination's title and app id, for matching entries.
    autotype_target_window: Mutex<Option<(String, String)>>,
    browser_unlock_target: Mutex<Option<(u64, Instant)>>,
    pub vault: Mutex<Option<Vault>>,
    pub settings: Mutex<AppSettings>,
    pub sync_status: Mutex<String>,
    pub sync_message: Mutex<String>,
    pub syncing: AtomicBool,
    pub last_activity: Mutex<Instant>,
    pub clipboard_gen: AtomicU64,
    pub tray: Mutex<Option<TrayHandle>>,
    tray_state: Mutex<TrayState>,
    pub qt: Mutex<Option<Qt>>,
    /// Pending browser association confirmation channels keyed by token.
    pub pending_assocs: Mutex<HashMap<String, mpsc::Sender<Option<String>>>>,
    /// Background saving (see `save_in_background`): whether the saver thread
    /// runs, whether another save was asked for meanwhile, and a wake-up for
    /// `flush_saves`.
    saver_running: Mutex<bool>,
    save_requested: AtomicBool,
    saver_idle: Condvar,
    /// Check Logins: the run in progress and the newest result per entry.
    login_check: Mutex<login_check::LoginCheckRun>,
    login_results: Mutex<Option<HashMap<String, login_check::CheckResult>>>,
}

/// The one core, for flushing unsaved changes when the app exits.
static CORE: std::sync::OnceLock<std::sync::Weak<SharedCore>> = std::sync::OnceLock::new();

/// SIGTERM (devloop restarts, logout), SIGINT and SIGHUP end the Qt event
/// loop like Quit does, so main still flushes unsaved changes. The handler
/// only writes a byte to a pipe; a thread turns that into a quit.
#[cfg(target_os = "linux")]
static QUIT_PIPE_WRITE: std::sync::atomic::AtomicI32 = std::sync::atomic::AtomicI32::new(-1);

#[cfg(target_os = "linux")]
extern "C" fn on_quit_signal(_sig: libc::c_int) {
    let fd = QUIT_PIPE_WRITE.load(Ordering::Relaxed);
    if fd >= 0 {
        let b = 1u8;
        unsafe { libc::write(fd, (&b as *const u8).cast(), 1) };
    }
}

#[cfg(not(target_os = "linux"))]
pub fn quit_on_signals() {}

#[cfg(target_os = "linux")]
pub fn quit_on_signals() {
    let mut fds = [0 as libc::c_int; 2];
    if unsafe { libc::pipe2(fds.as_mut_ptr(), libc::O_CLOEXEC) } != 0 {
        return;
    }
    QUIT_PIPE_WRITE.store(fds[1], Ordering::Relaxed);
    let read_fd = fds[0];
    std::thread::spawn(move || {
        let mut b = 0u8;
        loop {
            let n = unsafe { libc::read(read_fd, (&mut b as *mut u8).cast(), 1) };
            if n == 1 {
                break;
            }
            if n < 0 && std::io::Error::last_os_error().kind() == std::io::ErrorKind::Interrupted {
                continue;
            }
            return;
        }
        let qt = CORE.get().and_then(|w| w.upgrade()).and_then(|c| c.qt.lock().clone());
        match qt {
            Some(qt) => {
                let _ = qt.queue(|_| ffi::latch_quit());
            }
            None => {
                flush_before_exit();
                std::process::exit(0);
            }
        }
    });
    for sig in [libc::SIGTERM, libc::SIGINT, libc::SIGHUP] {
        unsafe { libc::signal(sig, on_quit_signal as libc::sighandler_t) };
    }
}

/// The unlocked vault a restarted Latch was handed (see latch_core::handoff),
/// opened once the controller exists.
#[cfg(target_os = "linux")]
static STARTUP_HANDOFF: Mutex<Option<latch_core::handoff::Handoff>> = parking_lot::const_mutex(None);

#[cfg(target_os = "linux")]
pub fn set_startup_handoff(h: Option<latch_core::handoff::Handoff>) {
    *STARTUP_HANDOFF.lock() = h;
}

/// Writes any changes still waiting to be saved. Called by main when the Qt
/// event loop ends, before the process exits.
pub fn flush_before_exit() {
    if let Some(core) = CORE.get().and_then(|w| w.upgrade()) {
        core.flush_saves();
    }
}

impl SharedCore {
    fn new() -> Arc<Self> {
        Arc::new(Self {
            quick_unlock: Mutex::new(QuickUnlock::default()),
            autotype_target: Mutex::new(None),
            autotype_target_window: Mutex::new(None),
            browser_unlock_target: Mutex::new(None),
            vault: Mutex::new(None),
            settings: Mutex::new(AppSettings::load()),
            sync_status: Mutex::new("idle".into()),
            sync_message: Mutex::new(String::new()),
            syncing: AtomicBool::new(false),
            last_activity: Mutex::new(Instant::now()),
            clipboard_gen: AtomicU64::new(0),
            tray: Mutex::new(None),
            tray_state: Mutex::new(TrayState::default()),
            qt: Mutex::new(None),
            pending_assocs: Mutex::new(HashMap::new()),
            saver_running: Mutex::new(false),
            save_requested: AtomicBool::new(false),
            saver_idle: Condvar::new(),
            login_check: Mutex::new(login_check::LoginCheckRun::default()),
            login_results: Mutex::new(None),
        })
    }

    /// Check Logins progress and results, for the UI (no secrets).
    fn login_check_state(&self) -> Value {
        let run = self.login_check.lock();
        let mut results = self.login_results.lock();
        let results = results.get_or_insert_with(login_check::load_results);
        let mut list: Vec<&login_check::CheckResult> = results.values().collect();
        list.sort_by(|a, b| a.title.to_lowercase().cmp(&b.title.to_lowercase()));
        json!({
            "running": run.running,
            "total": run.total,
            "done": run.done,
            "current": run.current.as_ref().map(|(_, _, t)| t.clone()),
            "error": run.error.clone(),
            "waitingSecs": run.started.map(|t| t.elapsed().as_secs()).unwrap_or(0),
            "results": list,
        })
    }

    fn push_login_check(self: &Arc<Self>) {
        let state = self.login_check_state();
        self.emit_event(json!({ "type": "login_check", "state": state }));
    }

    fn record_login_result(&self, result: login_check::CheckResult) {
        let mut results = self.login_results.lock();
        let results = results.get_or_insert_with(login_check::load_results);
        results.insert(result.uuid.clone(), result);
        login_check::save_results(results);
    }

    /// Saves the vault on a background thread: the change is already in
    /// memory and on screen, and the save (a second of key derivation) doesn't
    /// hold the vault. Saves asked for while one runs fold into one more.
    fn save_in_background(self: &Arc<Self>) {
        self.save_requested.store(true, Ordering::SeqCst);
        let mut running = self.saver_running.lock();
        if *running {
            return;
        }
        *running = true;
        drop(running);
        let core = self.clone();
        std::thread::spawn(move || loop {
            core.save_requested.store(false, Ordering::SeqCst);
            let (pending, sync) = {
                let mut vg = core.vault.lock();
                match vg.as_mut() {
                    Some(v) => {
                        let path = v.path.as_ref().map(|p| p.to_string_lossy().into_owned()).unwrap_or_default();
                        let sync = core.settings.lock().cloud_links.get(&path).is_some_and(|l| l.sync_on_save);
                        (v.take_pending_save(), sync)
                    }
                    None => (None, false),
                }
            };
            if let Some(pending) = pending {
                match pending.write() {
                    Ok(()) if sync => core.trigger_cloud_sync_bg(),
                    Ok(()) => {}
                    Err(e) => {
                        if let Some(v) = core.vault.lock().as_mut() {
                            v.dirty = true;
                        }
                        core.emit_event(json!({ "type": "toast", "message": format!("Couldn't save the vault: {e:#}") }));
                    }
                }
            }
            let mut running = core.saver_running.lock();
            if !core.save_requested.load(Ordering::SeqCst) {
                *running = false;
                core.saver_idle.notify_all();
                return;
            }
        });
    }

    /// Restarts Latch in place as `exe` (a newer build): saves, then replaces
    /// this process, handing the new image the vault if it's unlocked. A
    /// locked vault stays locked.
    #[cfg(target_os = "linux")]
    fn restart_in_place(self: &Arc<Self>, exe: PathBuf) {
        let core = self.clone();
        std::thread::spawn(move || {
            core.flush_saves();
            let handoff = core.vault.lock().as_ref().and_then(|v| {
                if v.sample_mode {
                    return None;
                }
                Some(latch_core::handoff::Handoff { vault_path: v.path.clone()?, creds: v.creds.clone()? })
            });
            let args: Vec<String> = std::env::args().skip(1).collect();
            let err = latch_core::handoff::exec_restart(&exe, &args, handoff.as_ref());
            drop(handoff);
            eprintln!("latch: restart failed: {err:#}");
            core.emit_event(json!({ "type": "toast", "message": format!("Couldn't restart Latch: {err:#}") }));
        });
    }

    /// Waits for a background save to finish, then writes anything still
    /// unsaved. Before the vault is locked, replaced, or the app exits.
    fn flush_saves(&self) {
        {
            let mut running = self.saver_running.lock();
            while *running {
                self.saver_idle.wait(&mut running);
            }
        }
        if let Some(v) = self.vault.lock().as_mut() {
            if v.dirty {
                if let Err(e) = v.save() {
                    eprintln!("latch: failed to save the vault: {e:#}");
                }
            }
        }
    }

    fn should_cache_quick_unlock(st: &AppSettings) -> bool {
        (st.quick_unlock && latch_core::auth::supported())
            || (st.save_password_in_keyring && latch_core::keyring_store::supported())
    }

    fn install_vault(&self, vault: Vault) {
        self.flush_saves();
        let mut current = self.vault.lock();
        let mut quick = self.quick_unlock.lock();
        quick.generation = quick.generation.wrapping_add(1);
        quick.credentials = if Self::should_cache_quick_unlock(&self.settings.lock()) {
            vault.path.clone().zip(vault.creds.clone())
        } else {
            None
        };
        *current = Some(vault);
    }

    fn configure_quick_unlock(&self) {
        let vault = self.vault.lock();
        let mut quick = self.quick_unlock.lock();
        quick.generation = quick.generation.wrapping_add(1);
        if !Self::should_cache_quick_unlock(&self.settings.lock()) {
            quick.credentials = None;
        } else if let Some(vault) = vault.as_ref() {
            quick.credentials = vault.path.clone().zip(vault.creds.clone());
        }
    }

    fn finish_quick_unlock(&self, generation: u64) -> Result<()> {
        let mut vault = self.vault.lock();
        let mut quick = self.quick_unlock.lock();
        if vault.is_some() || quick.generation != generation {
            bail!("Vault state changed during authentication. Please try again.");
        }
        let (path, creds) = quick
            .credentials
            .take()
            .ok_or_else(|| anyhow!("Quick unlock expired."))?;
        quick.generation = quick.generation.wrapping_add(1);
        let reopened = Vault::open_with_credentials(path.clone(), creds)?;
        quick.credentials = reopened.creds.clone().map(|c| (path, c));
        *vault = Some(reopened);
        Ok(())
    }

    fn touch(&self) {
        *self.last_activity.lock() = Instant::now();
    }

    fn snapshot(&self) -> (bool, String, String, Value) {
        // Desktop service probes may use the same D-Bus executor as the tray.
        // Never hold vault/session locks while waiting for those services.
        let hearth_available = hearth::available();
        let rclone_available = cloud_sync::rclone_available();
        let portal_authorized = autotype::has_portal_restore_token();
        let settings = self.settings.lock().clone();
        let sync_status = self.sync_status.lock().clone();
        let sync_message = self.sync_message.lock().clone();
        let v_guard = self.vault.lock();
        let quick = self.quick_unlock.lock();
        let quick_path = quick
            .credentials
            .as_ref()
            .map(|(p, _)| p.to_string_lossy().into_owned());

        if let Some(v) = v_guard.as_ref() {
            let vname = v.name();
            let vpath = v
                .path
                .as_ref()
                .map(|p| p.to_string_lossy().into_owned())
                .unwrap_or_default();
            let cloud_link = settings.cloud_links.get(&vpath).cloned();
            let groups = v.groups_tree();
            let entries = v.list_entries();
            let associations = v.list_browser_associations();
            let state = json!({
                "systemAuthSupported": latch_core::auth::supported(),
                "keyringSupported": latch_core::keyring_store::supported(),
                "unlocked": true,
                "sampleMode": v.sample_mode,
                "vaultName": vname,
                "vaultPath": vpath,
                "databaseHash": v.database_hash(),
                "dirty": v.dirty,
                "groups": groups,
                "entries": entries,
                "associations": associations,
                "cloudLink": cloud_link,
                "syncStatus": sync_status,
                "syncMessage": sync_message,
                "hearthAvailable": hearth_available,
                "rcloneAvailable": rclone_available,
                "portalAuthorized": portal_authorized,
                "settings": settings,
            });
            (true, vname, sync_status, state)
        } else {
            let state = json!({
                "systemAuthSupported": latch_core::auth::supported(),
                "keyringSupported": latch_core::keyring_store::supported(),
                "quickUnlockPath": quick_path,
                "unlocked": false,
                "sampleMode": false,
                "vaultName": "",
                "vaultPath": "",
                "groups": Value::Null,
                "entries": [],
                "associations": [],
                "cloudLink": Value::Null,
                "syncStatus": "locked",
                "syncMessage": sync_message,
                "hearthAvailable": hearth_available,
                "rcloneAvailable": rclone_available,
                "portalAuthorized": portal_authorized,
                "settings": settings,
            });
            (false, String::new(), "locked".into(), state)
        }
    }

    fn push_state(self: &Arc<Self>) {
        let (unlocked, vname, sync_st, state) = self.snapshot();
        // SNI callbacks run on a D-Bus executor. Give them a cached snapshot so
        // they never wait for a vault operation that itself needs D-Bus.
        *self.tray_state.lock() = TrayState {
            unlocked,
            vault_name: vname.clone(),
            syncing: self.syncing.load(Ordering::SeqCst),
            cloud_connected: unlocked && !state["cloudLink"].is_null(),
            favorites: state["entries"].as_array().into_iter().flatten()
                .filter(|e| e["favorite"] == true && e["in_recycle_bin"] != true)
                .take(10)
                .map(|e| TrayFavorite {
                    uuid: e["uuid"].as_str().unwrap_or_default().to_owned(),
                    title: e["title"].as_str().unwrap_or_default().to_owned(),
                    username: e["username"].as_str().unwrap_or_default().to_owned(),
                }).collect(),
        };
        let json_str = state.to_string();
        if let Some(qt) = self.qt.lock().clone() {
            let _ = qt.queue(move |mut s| {
                s.as_mut().set_unlocked(unlocked);
                s.as_mut().set_vault_name(qs(&vname));
                s.as_mut().set_sync_status(qs(&sync_st));
                s.as_mut().set_state_json(qs(&json_str));
            });
        }
        if let Some(t) = self.tray.lock().as_ref() {
            t.update();
        }
    }

    fn emit_event(self: &Arc<Self>, payload: Value) {
        let s = payload.to_string();
        if let Some(qt) = self.qt.lock().clone() {
            let _ = qt.queue(move |l| l.event(qs(&s)));
        }
    }

    fn surface_window(&self) {
        self.surface_window_with("{}");
    }

    fn surface_window_with(&self, req: &'static str) {
        if let Some(qt) = self.qt.lock().clone() {
            let _ = qt.queue(move |l| l.activate_requested(qs(req)));
        }
        std::thread::spawn(|| {
            let _ = crate::window_focus::focus_main_window();
        });
    }

    fn request_browser_unlock(&self) {
        if let Ok(Some(target)) = crate::window_focus::capture_target() {
            *self.browser_unlock_target.lock() = Some((target.id, Instant::now()));
        }
        // The browser asked for the vault: start quick unlock right away so
        // the user only has to touch the fingerprint reader.
        self.surface_window_with(r#"{"quickUnlock":true}"#);
    }

    fn maybe_return_to_browser(&self) {
        let target = self
            .browser_unlock_target
            .lock()
            .take()
            .filter(|(_, at)| at.elapsed() < Duration::from_secs(120))
            .map(|(id, _)| id);
        if let Some(id) = target {
            std::thread::spawn(move || {
                std::thread::sleep(Duration::from_millis(80));
                let _ = crate::window_focus::restore_target(Some(id));
            });
        }
    }

    fn lock_now(self: &Arc<Self>, reason: &str) {
        self.flush_saves();
        let was_open = {
            let mut vault = self.vault.lock();
            let mut quick = self.quick_unlock.lock();
            quick.generation = quick.generation.wrapping_add(1);
            vault.take().is_some()
        };
        if was_open {
            *self.sync_status.lock() = "locked".into();
            self.push_state();
            self.emit_event(json!({ "type": "locked", "reason": reason }));
        }
    }

    fn copy_with_autoclear(self: &Arc<Self>, text: String, is_secret: bool) {
        let clear_secs = self.settings.lock().clipboard_clear_secs;
        let gen = self.clipboard_gen.fetch_add(1, Ordering::SeqCst) + 1;
        let expected = Zeroizing::new(text.clone());

        if let Some(qt) = self.qt.lock().clone() {
            let t_copy = text;
            let _ = qt.queue(move |_| {
                ffi::latch_copy_text(&qs(&t_copy), is_secret);
            });
        }

        if is_secret && clear_secs > 0 {
            let core = self.clone();
            std::thread::spawn(move || {
                std::thread::sleep(Duration::from_secs(clear_secs));
                if core.clipboard_gen.load(Ordering::SeqCst) == gen {
                    if let Some(qt) = core.qt.lock().clone() {
                        let exp = expected.as_str().to_string();
                        let _ = qt.queue(move |_| {
                            ffi::latch_clear_clipboard_if_matches(&qs(&exp));
                        });
                    }
                    core.emit_event(json!({ "type": "clipboard_cleared" }));
                }
            });
        }
    }

    fn trigger_cloud_sync_bg(self: &Arc<Self>) {
        let core = self.clone();
        std::thread::spawn(move || {
            let _ = core.run_cloud_sync();
        });
    }

    fn run_cloud_sync(self: &Arc<Self>) -> Result<Value> {
        if self.syncing.swap(true, Ordering::SeqCst) {
            return Ok(json!({ "status": "syncing", "message": "Sync already in progress." }));
        }
        let guard_reset = scopeguard_reset(&self.syncing);
        *self.sync_status.lock() = "syncing".into();
        self.push_state();

        let (vpath, link) = {
            let vg = self.vault.lock();
            let Some(v) = vg.as_ref() else {
                drop(guard_reset);
                bail!("Vault is locked.");
            };
            let p = v
                .path
                .as_ref()
                .map(|p| p.to_string_lossy().into_owned())
                .unwrap_or_default();
            let l = self.settings.lock().cloud_links.get(&p).cloned();
            (p, l)
        };

        let Some(mut link) = link else {
            *self.sync_status.lock() = "idle".into();
            drop(guard_reset);
            self.push_state();
            bail!("No cloud drive is linked to this vault.");
        };

        let res = {
            let mut vg = self.vault.lock();
            let Some(v) = vg.as_mut() else {
                drop(guard_reset);
                bail!("Vault is locked.");
            };
            cloud_sync::sync_vault(v, &link)
        };

        drop(guard_reset);

        match res {
            Ok(sr) => {
                link.last_synced = Some(sr.synced_at.clone());
                link.last_remote_hash = sr.remote_hash.clone();
                {
                    let mut st = self.settings.lock();
                    st.cloud_links.insert(vpath, link);
                    let _ = st.save();
                }
                *self.sync_status.lock() = sr.status.clone();
                *self.sync_message.lock() = sr.message.clone();
                self.push_state();
                self.emit_event(json!({ "type": "toast", "message": sr.message }));
                Ok(serde_json::to_value(sr)?)
            }
            Err(e) => {
                let msg = format!("{e:#}");
                *self.sync_status.lock() = "error".into();
                *self.sync_message.lock() = msg.clone();
                self.push_state();
                Err(anyhow!(msg))
            }
        }
    }
}

struct AtomicReset<'a>(&'a AtomicBool);
impl Drop for AtomicReset<'_> {
    fn drop(&mut self) {
        self.0.store(false, Ordering::SeqCst);
    }
}
fn scopeguard_reset(flag: &AtomicBool) -> AtomicReset<'_> {
    AtomicReset(flag)
}

// --------------------------------------------------- BrowserHost implementation

struct AppBrowserHost {
    core: Arc<SharedCore>,
}

fn now_rfc3339() -> String {
    chrono::Utc::now().to_rfc3339()
}

impl BrowserHost for AppBrowserHost {
    fn with_vault<R>(&self, f: impl FnOnce(&mut Vault) -> R) -> Option<R> {
        let mut guard = self.core.vault.lock();
        guard.as_mut().map(f)
    }

    fn login_check_next(&self) -> Option<Value> {
        // A run in progress counts as use: auto-lock would cut a long run off.
        self.core.touch();
        loop {
            let next = self.core.login_check.lock().next();
            let Some((id, uuid)) = next else {
                self.core.push_login_check();
                return None;
            };
            let entry = self.core.vault.lock().as_ref().and_then(|v| v.get_entry(&uuid));
            let Some(e) = entry else {
                self.core.login_check.lock().set_current(id, uuid, String::new());
                self.core.login_check.lock().finish(id);
                continue;
            };
            let url = login_check::openable_url(&e.url);
            let skip = match &url {
                None => Some("No website address to sign in at"),
                Some(_) if e.password.is_empty() => Some("No password saved"),
                Some(_) => None,
            };
            self.core.login_check.lock().set_current(id, uuid.clone(), e.title.clone());
            if let Some(why) = skip {
                self.core.login_check.lock().finish(id);
                self.core.record_login_result(login_check::CheckResult {
                    uuid,
                    title: e.title,
                    url: e.url,
                    status: "skipped".into(),
                    detail: why.into(),
                    final_url: String::new(),
                    checked_at: now_rfc3339(),
                });
                continue;
            }
            self.core.push_login_check();
            return Some(json!({
                "id": id,
                "uuid": uuid,
                "title": e.title,
                "url": url,
                "login": e.username,
                "password": e.password,
            }));
        }
    }

    fn login_check_error(&self, detail: &str) {
        self.core.login_check.lock().error = Some(detail.chars().take(300).collect());
        self.core.push_login_check();
    }

    fn login_check_report(&self, result: &Value) {
        let id = result["id"].as_u64().unwrap_or(0);
        let uuid = result["uuid"].as_str().unwrap_or("").to_string();
        if !self.core.login_check.lock().finish(id) {
            return;
        }
        let (title, url) = self
            .core
            .vault
            .lock()
            .as_ref()
            .and_then(|v| v.get_entry(&uuid))
            .map(|e| (e.title, e.url))
            .unwrap_or_default();
        let s = |k: &str, max: usize| result[k].as_str().unwrap_or("").chars().take(max).collect::<String>();
        self.core.record_login_result(login_check::CheckResult {
            uuid,
            title,
            url,
            status: s("status", 32),
            detail: s("detail", 300),
            final_url: s("finalUrl", 500),
            checked_at: now_rfc3339(),
        });
        self.core.push_login_check();
    }

    fn save_vault(&self) -> Result<()> {
        let should_sync = {
            let mut guard = self.core.vault.lock();
            let Some(v) = guard.as_mut() else {
                bail!("Vault is locked");
            };
            v.save()?;
            let vpath = v
                .path
                .as_ref()
                .map(|p| p.to_string_lossy().into_owned())
                .unwrap_or_default();
            self.core
                .settings
                .lock()
                .cloud_links
                .get(&vpath)
                .is_some_and(|l| l.sync_on_save)
        };
        self.core.push_state();
        if should_sync {
            self.core.trigger_cloud_sync_bg();
        }
        Ok(())
    }

    fn lock_vault(&self) {
        self.core.lock_now("browser");
    }

    fn password_options(&self) -> PasswordOptions {
        self.core.settings.lock().password_gen.clone()
    }

    fn confirm_association(&self, id_key: &str) -> Option<String> {
        let mut b = [0u8; 8];
        let _ = getrandom::getrandom(&mut b);
        let token: String = b.iter().map(|x| format!("{x:02x}")).collect();
        let fingerprint: String = id_key.chars().take(16).collect();
        let (tx, rx) = mpsc::channel();
        self.core.pending_assocs.lock().insert(token.clone(), tx);

        let payload = json!({
            "token": token,
            "fingerprint": fingerprint,
            "idKey": id_key,
        })
        .to_string();

        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(move |l| l.association_requested(qs(&payload)));
            std::thread::spawn(|| {
                let _ = crate::window_focus::focus_main_window();
            });
        } else {
            self.core.pending_assocs.lock().remove(&token);
            return None;
        }

        let res = rx.recv_timeout(Duration::from_secs(90)).ok().flatten();
        self.core.pending_assocs.lock().remove(&token);
        res
    }

    fn request_autotype(&self, search: &str) {
        let s = search.to_string();
        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(move |l| l.quick_autotype_requested(qs(&s)));
        }
    }

    fn request_unlock(&self) {
        self.core.request_browser_unlock();
    }
}

// --------------------------------------------------- TrayCallbacks implementation

struct AppTrayCallbacks {
    core: Arc<SharedCore>,
}

impl TrayCallbacks for AppTrayCallbacks {
    fn state(&self) -> TrayState {
        self.core.tray_state.lock().clone()
    }

    fn show_window(&self) {
        *self.core.browser_unlock_target.lock() = None;
        self.core.surface_window();
    }

    fn open_quick_autotype(&self) {
        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(|l| l.quick_autotype_requested(qs("")));
        }
    }

    fn lock_vault(&self) {
        let core = self.core.clone();
        std::thread::spawn(move || core.lock_now("tray"));
    }

    fn sync_now(&self) {
        self.core.trigger_cloud_sync_bg();
    }

    fn copy_favorite_password(&self, uuid: &str) {
        let core = self.core.clone();
        let uuid = uuid.to_owned();
        std::thread::spawn(move || {
            let pw = core.vault.lock().as_ref()
                .and_then(|v| v.get_entry(&uuid))
                .map(|e| (e.title, e.password));
            if let Some((title, pw)) = pw {
                core.copy_with_autoclear(pw, true);
                tray::notify("Latch", &format!("Copied password for {title}"));
            }
        });
    }

    fn quit(&self) {
        if let Some(qt) = self.core.qt.lock().clone() {
            let _ = qt.queue(|_| ffi::latch_quit());
        } else {
            std::process::exit(0);
        }
    }
}

// --------------------------------------------------- LatchRust QObject

pub struct LatchRust {
    pub(crate) state_json: QString,
    pub(crate) unlocked: bool,
    pub(crate) vault_name: QString,
    pub(crate) sync_status: QString,
    core: Arc<SharedCore>,
    started: bool,
}

impl Default for LatchRust {
    fn default() -> Self {
        let core = SharedCore::new();
        let _ = CORE.set(Arc::downgrade(&core));
        Self {
            state_json: qs("{}"),
            unlocked: false,
            vault_name: qs(""),
            sync_status: qs("locked"),
            core,
            started: false,
        }
    }
}

pub fn activate(latch: Pin<&mut ffi::Latch>, req: String) {
    if let Ok(v) = serde_json::from_str::<Value>(&req) {
        if v["lock"].as_bool() == Some(true) {
            latch.rust().core.lock_now("cli");
            return;
        }
        #[cfg(target_os = "linux")]
        if v["restart"].as_bool() == Some(true) {
            let exe = v["exe"]
                .as_str()
                .filter(|s| !s.is_empty())
                .map(PathBuf::from)
                .or_else(|| std::env::current_exe().ok());
            if let Some(exe) = exe {
                latch.rust().core.restart_in_place(exe);
            }
            return;
        }
        // With a "mode" (e.g. "pass" for password only) the QML handler
        // takes it, since the quick auto-type signal only carries a search.
        if v["autotype"].as_bool() == Some(true) && v.get("mode").is_none() {
            let search = v["search"].as_str().unwrap_or("");
            latch.quick_autotype_requested(qs(search));
            return;
        }
    }
    latch.activate_requested(qs(&req));
}

impl ffi::Latch {
    fn answer(&self, key: &QString, f: impl FnOnce() -> Result<Value> + Send + 'static) {
        let key = key.to_string();
        let qt = self.qt_thread();
        std::thread::spawn(move || {
            let resp = match f() {
                Ok(v) => json!({ "ok": true, "result": v }),
                Err(e) => json!({ "ok": false, "error": format!("{e:#}") }),
            };
            let s = resp.to_string();
            let _ = qt.queue(move |l| l.async_reply(qs(&key), qs(&s)));
        });
    }

    pub fn start(mut self: Pin<&mut Self>) {
        if self.rust().started {
            return;
        }
        self.as_mut().rust_mut().started = true;
        let qt = self.qt_thread();
        let core = self.rust().core.clone();
        *core.qt.lock() = Some(qt.clone());
        crate::single::attach(qt.clone());

        // Optional `--sample` mode (for screenshots & trying Latch without a vault).
        if std::env::var_os("LATCH_SAMPLE").is_some() {
            core.install_vault(Vault::sample());
        }

        // Start system tray icon.
        let tray_cb = Arc::new(AppTrayCallbacks { core: core.clone() });
        *core.tray.lock() = Some(tray::start(tray_cb));

        // Start KeePassXC-compatible browser IPC server.
        let (browser_enabled, kpxc_compat, hotkey_str, lock_hotkey_str) = {
            let st = core.settings.lock();
            (
                st.browser_integration,
                st.keepassxc_compat_socket,
                st.global_autotype_hotkey.clone(),
                st.global_lock_hotkey.clone(),
            )
        };
        if browser_enabled && std::env::var_os("LATCH_SCREENSHOT").is_none() {
            let host = Arc::new(AppBrowserHost { core: core.clone() });
            let proto = Arc::new(BrowserProtocol::new(host));
            browser::start_ipc_server(proto, kpxc_compat);
        }

        // Start Wayland GlobalShortcuts listener.
        if std::env::var_os("LATCH_SCREENSHOT").is_none() {
            let core_hk = core.clone();
            hotkeys::start_global_shortcuts(hotkey_str, lock_hotkey_str, move |action| match action {
                HotkeyAction::QuickAutoType => {
                    if let Some(qt) = core_hk.qt.lock().clone() {
                        let _ = qt.queue(|l| l.quick_autotype_requested(qs("")));
                    }
                }
                HotkeyAction::LockVault => {
                    core_hk.lock_now("hotkey");
                }
                typing => {
                    // The picker in that mode, with the best entry for the window preselected.
                    let req = json!({ "autotype": true, "mode": typing.autotype_mode() }).to_string();
                    if let Some(qt) = core_hk.qt.lock().clone() {
                        let _ = qt.queue(move |l| l.activate_requested(qs(&req)));
                    }
                }
            });
        }

        // Watch sleep / screen lock signals to auto-lock the vault.
        if std::env::var_os("LATCH_SCREENSHOT").is_none() {
            let core_lock = core.clone();
            hearth::watch_system_lock(move |reason| {
                let st = core_lock.settings.lock().clone();
                if (reason == "sleep" && st.lock_on_sleep)
                    || (reason == "screen_lock" && st.lock_on_screen_lock)
                {
                    core_lock.lock_now(reason);
                }
            });
        }

        // Background ticker: inactivity auto-lock + periodic cloud sync.
        let core_bg = core.clone();
        std::thread::Builder::new()
            .name("latch-bg".into())
            .spawn(move || {
                let mut last_sync_tick = Instant::now();
                loop {
                    std::thread::sleep(Duration::from_secs(5));
                    let (auto_lock, interval_secs) = {
                        let st = core_bg.settings.lock().clone();
                        let vg = core_bg.vault.lock();
                        let interval = vg
                            .as_ref()
                            .and_then(|v| v.path.as_ref())
                            .and_then(|p| st.cloud_links.get(&p.to_string_lossy().into_owned()))
                            .map(|l| l.interval_secs)
                            .unwrap_or(0);
                        (st.auto_lock_secs, interval)
                    };
                    if auto_lock > 0 && core_bg.vault.lock().is_some() {
                        if core_bg.last_activity.lock().elapsed() >= Duration::from_secs(auto_lock)
                        {
                            core_bg.lock_now("inactivity");
                        }
                    }
                    if interval_secs > 0
                        && core_bg.vault.lock().is_some()
                        && last_sync_tick.elapsed() >= Duration::from_secs(interval_secs)
                    {
                        last_sync_tick = Instant::now();
                        core_bg.trigger_cloud_sync_bg();
                    }
                }
            })
            .ok();

        core.push_state();

        // Optional startup auto-unlock from the OS Login Keychain (Secret Service /
        // macOS Keychain / Windows Credential Manager) when opted in.
        // A Latch restarted in place opens the vault it was handed instead.
        #[cfg(target_os = "linux")]
        let handed_off = STARTUP_HANDOFF.lock().take();
        #[cfg(not(target_os = "linux"))]
        let handed_off: Option<()> = None;
        #[cfg(target_os = "linux")]
        if let Some(h) = handed_off.as_ref().map(|h| (h.vault_path.clone(), h.creds.clone())) {
            let core_h = core.clone();
            std::thread::Builder::new()
                .name("latch-handoff-open".into())
                .spawn(move || {
                    let (path, creds) = h;
                    match Vault::open_with_credentials(path.clone(), creds) {
                        Ok(v) => {
                            core_h.install_vault(v);
                            *core_h.sync_status.lock() = "idle".into();
                            core_h.push_state();
                            let synced = core_h
                                .settings
                                .lock()
                                .cloud_links
                                .contains_key(&path.to_string_lossy().into_owned());
                            if synced {
                                core_h.trigger_cloud_sync_bg();
                            }
                        }
                        Err(e) => eprintln!("latch: couldn't reopen the vault after restarting: {e:#}"),
                    }
                })
                .ok();
        }
        if handed_off.is_none()
            && std::env::var_os("LATCH_SAMPLE").is_none()
            && std::env::var_os("LATCH_SCREENSHOT").is_none()
        {
            let auto_target = {
                let st = core.settings.lock();
                if st.save_password_in_keyring && latch_core::keyring_store::supported() {
                    let env_path = std::env::var("LATCH_OPEN_VAULT")
                        .ok()
                        .filter(|s| !s.trim().is_empty());
                    if let Some(p) = env_path {
                        let kf = st
                            .recent_vaults
                            .iter()
                            .find(|r| r.path == p)
                            .and_then(|r| r.keyfile.clone())
                            .filter(|s| !s.trim().is_empty())
                            .map(PathBuf::from);
                        Some((PathBuf::from(p), kf))
                    } else {
                        st.recent_vaults.first().map(|r| {
                            let kf = r
                                .keyfile
                                .as_deref()
                                .filter(|s| !s.trim().is_empty())
                                .map(PathBuf::from);
                            (PathBuf::from(&r.path), kf)
                        })
                    }
                } else {
                    None
                }
            };
            if let Some((path, keyfile)) = auto_target {
                let core_kr = core.clone();
                std::thread::Builder::new()
                    .name("latch-keyring-prime".into())
                    .spawn(move || {
                        if !path.is_file() {
                            return;
                        }
                        let pw = match latch_core::keyring_store::load_password(&path) {
                            Ok(Some(pw)) => pw,
                            Ok(None) => return,
                            Err(e) => {
                                eprintln!("latch: login keychain unavailable on startup: {e:#}");
                                return;
                            }
                        };
                        let Ok(creds) =
                            VaultCredentials::new(Some(pw.as_str().to_string()), keyfile)
                        else {
                            return;
                        };
                        {
                            let vault = core_kr.vault.lock();
                            if vault.is_some() {
                                return;
                            }
                            let mut quick = core_kr.quick_unlock.lock();
                            if quick.credentials.is_none() {
                                quick.generation = quick.generation.wrapping_add(1);
                                quick.credentials = Some((path, creds));
                            }
                        }
                        core_kr.push_state();
                    })
                    .ok();
            }
        }
    }

    pub fn call(&self, key: &QString, cmd: &QString, args_json: &QString) {
        let cmd = cmd.to_string();
        let args: Value = serde_json::from_str(&args_json.to_string()).unwrap_or(json!({}));
        let core = self.rust().core.clone();
        core.touch();

        self.answer(key, move || dispatch_command(&core, &cmd, &args))
    }

    pub fn copy_secret(&self, text: &QString, is_secret: bool) {
        self.rust().core.touch();
        self.rust()
            .core
            .copy_with_autoclear(text.to_string(), is_secret);
    }

    pub fn touch_activity(&self) {
        self.rust().core.touch();
    }

    pub fn open_url(&self, url: &QString) {
        let u = url.to_string();
        std::thread::spawn(move || desktop::open_url(&u));
    }

    pub fn choose_file(&self, key: &QString, title: &QString, save_mode: bool, filter_kdbx: bool) {
        let t = title.to_string();
        self.answer(key, move || match desktop::choose_file(&t, save_mode, filter_kdbx) {
            Ok(Some(path)) => Ok(json!({ "path": path })),
            Ok(None) => Ok(json!({ "cancelled": true })),
            Err(e) => Err(e),
        });
    }

    pub fn env(&self, name: &QString) -> QString {
        qs(&std::env::var(name.to_string()).unwrap_or_default())
    }

    pub fn set_icon_theme(&self, dark: bool) {
        ffi::latch_set_icon_theme(dark);
    }

    pub fn grab_windows(&self, path: &QString) {
        ffi::latch_grab_windows(path);
    }

    pub fn quit_app(&self) {
        ffi::latch_quit();
    }
}

// --------------------------------------------------- command dispatcher

fn dispatch_command(core: &Arc<SharedCore>, cmd: &str, args: &Value) -> Result<Value> {
    match cmd {
        "create_vault" => {
            let path = PathBuf::from(
                args["path"]
                    .as_str()
                    .filter(|s| !s.trim().is_empty())
                    .ok_or_else(|| anyhow!("Choose a file location for your new vault."))?,
            );
            let name = args["name"].as_str().unwrap_or("Personal Vault");
            let password = args["password"].as_str().map(str::to_string);
            let keyfile = args["keyfile"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .map(PathBuf::from);
            let v = Vault::create(path.clone(), name, password.clone(), keyfile.clone())?;
            let vname = v.name();
            let save_kr = {
                let mut st = core.settings.lock();
                if let Some(flag) = args["save_in_keyring"].as_bool() {
                    st.save_password_in_keyring = flag;
                }
                st.record_recent(
                    &path,
                    keyfile.as_deref().and_then(|p| p.to_str()),
                    &vname,
                );
                let _ = st.save();
                st.save_password_in_keyring
            };
            if save_kr {
                if let Some(pw) = password.as_deref().filter(|s| !s.is_empty()) {
                    if let Err(e) = latch_core::keyring_store::store_password(&path, &vname, pw) {
                        eprintln!("latch: failed to save vault password in login keychain: {e:#}");
                    }
                }
            }
            core.install_vault(v);
            core.push_state();
            Ok(json!({ "name": vname, "path": path.to_string_lossy() }))
        }

        "open_vault" => {
            let path = PathBuf::from(
                args["path"]
                    .as_str()
                    .filter(|s| !s.trim().is_empty())
                    .ok_or_else(|| anyhow!("Select a .kdbx vault file."))?,
            );
            let password = args["password"].as_str().map(str::to_string);
            let keyfile = args["keyfile"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .map(PathBuf::from);
            let v = Vault::open(path.clone(), password.clone(), keyfile.clone())?;
            let vname = v.name();
            let path_str = path.to_string_lossy().into_owned();
            let (has_cloud, save_kr) = {
                let mut st = core.settings.lock();
                if let Some(flag) = args["save_in_keyring"].as_bool() {
                    st.save_password_in_keyring = flag;
                }
                st.record_recent(
                    &path,
                    keyfile.as_deref().and_then(|p| p.to_str()),
                    &vname,
                );
                let _ = st.save();
                (
                    st.cloud_links.contains_key(&path_str),
                    st.save_password_in_keyring,
                )
            };
            if save_kr {
                if let Some(pw) = password.as_deref().filter(|s| !s.is_empty()) {
                    if let Err(e) = latch_core::keyring_store::store_password(&path, &vname, pw) {
                        eprintln!("latch: failed to save vault password in login keychain: {e:#}");
                    }
                }
            } else if args["save_in_keyring"].as_bool() == Some(false) {
                let _ = latch_core::keyring_store::delete_password(&path);
            }
            core.install_vault(v);
            *core.sync_status.lock() = "idle".into();
            core.push_state();
            core.maybe_return_to_browser();
            if has_cloud {
                core.trigger_cloud_sync_bg();
            }
            Ok(json!({ "name": vname }))
        }

        // Check Logins: start a run over the given entries (banking and
        // government left out unless include_sensitive), stop it, or read it.
        "login_check_start" => {
            let include_sensitive = args["include_sensitive"].as_bool() == Some(true);
            let wanted: Vec<String> = args["uuids"]
                .as_array()
                .into_iter()
                .flatten()
                .filter_map(|v| v.as_str().map(str::to_string))
                .collect();
            let uuids: Vec<String> = {
                let vg = core.vault.lock();
                let v = vg.as_ref().ok_or_else(|| anyhow!("Vault is locked."))?;
                wanted
                    .into_iter()
                    .filter(|u| {
                        v.get_entry(u).is_some_and(|e| {
                            !e.in_recycle_bin
                                && (include_sensitive
                                    || !login_check::is_sensitive(&e.title, &e.url, &e.group_name))
                        })
                    })
                    .collect()
            };
            let count = uuids.len();
            if count == 0 {
                bail!("No entries to check.");
            }
            core.login_check.lock().start(uuids);
            core.push_login_check();
            // The Latch extension notices this address and starts signing in.
            desktop::open_url(login_check::TRIGGER_URL);
            Ok(json!({ "count": count }))
        }

        "login_check_stop" => {
            core.login_check.lock().stop();
            core.push_login_check();
            Ok(json!({ "stopped": true }))
        }

        "login_check_state" => Ok(core.login_check_state()),

        // The extension didn't pick the run up (not reloaded, browser closed):
        // open the start address again.
        "login_check_retrigger" => {
            core.login_check.lock().error = None;
            core.push_login_check();
            desktop::open_url(login_check::TRIGGER_URL);
            Ok(json!({ "ok": true }))
        }

        "login_check_sensitive" => {
            let uuids: Vec<String> = {
                let vg = core.vault.lock();
                let v = vg.as_ref().ok_or_else(|| anyhow!("Vault is locked."))?;
                v.list_entries()
                    .into_iter()
                    .filter(|e| login_check::is_sensitive(&e.title, &e.url, &e.group_name))
                    .map(|e| e.uuid)
                    .collect()
            };
            Ok(json!({ "uuids": uuids }))
        }

        "forget_keyring_passwords" => {
            let known: Vec<String> = core
                .settings
                .lock()
                .recent_vaults
                .iter()
                .map(|r| r.path.clone())
                .collect();
            latch_core::keyring_store::delete_all_passwords(&known)?;
            core.configure_quick_unlock();
            core.push_state();
            Ok(json!({ "forgotten": true }))
        }

        "quick_unlock" => {
            let path = PathBuf::from(args["path"].as_str().unwrap_or(""));
            let (generation, require_system_auth) = {
                let st = core.settings.lock().clone();
                let require_auth = st.quick_unlock && latch_core::auth::supported();
                let vault = core.vault.lock();
                if vault.is_some() {
                    bail!("Vault is already unlocked.");
                }
                let quick = core.quick_unlock.lock();
                if quick.credentials.as_ref().is_some_and(|(p, _)| p == &path) {
                    (quick.generation, require_auth)
                } else if st.save_password_in_keyring && latch_core::keyring_store::supported() {
                    drop(quick);
                    drop(vault);
                    let keyfile = st
                        .recent_vaults
                        .iter()
                        .find(|r| r.path == path.to_string_lossy())
                        .and_then(|r| r.keyfile.as_deref())
                        .filter(|s| !s.trim().is_empty())
                        .map(PathBuf::from);
                    let Some(pw) = latch_core::keyring_store::load_password(&path)? else {
                        bail!("Enable quick unlock in Settings and unlock this vault with its master password first.");
                    };
                    let creds = VaultCredentials::new(Some(pw.as_str().to_string()), keyfile)?;
                    let vault = core.vault.lock();
                    if vault.is_some() {
                        bail!("Vault is already unlocked.");
                    }
                    let mut quick = core.quick_unlock.lock();
                    quick.generation = quick.generation.wrapping_add(1);
                    quick.credentials = Some((path.clone(), creds));
                    (quick.generation, require_auth)
                } else {
                    bail!("Enable quick unlock in Settings and unlock this vault with its master password first.");
                }
            };
            if require_system_auth {
                latch_core::auth::authenticate("polkit")?;
            }
            let result = core.finish_quick_unlock(generation);
            if result.is_err() {
                core.push_state();
                result?;
            }
            let has_cloud = {
                let path_str = path.to_string_lossy().into_owned();
                core.settings.lock().cloud_links.contains_key(&path_str)
            };
            core.touch();
            *core.sync_status.lock() = "idle".into();
            core.push_state();
            core.maybe_return_to_browser();
            if has_cloud {
                core.trigger_cloud_sync_bg();
            }

            Ok(json!({ "unlocked": true }))
        }

        "forget_quick_unlock" => {
            {
                let mut quick = core.quick_unlock.lock();
                quick.credentials = None;
                quick.generation = quick.generation.wrapping_add(1);
            }
            core.push_state();
            Ok(json!({ "forgotten": true }))
        }

        "open_sample" => {
            core.install_vault(Vault::sample());
            *core.sync_status.lock() = "idle".into();
            core.push_state();
            Ok(json!({ "sample": true }))
        }

        "lock_vault" => {
            core.lock_now("manual");
            Ok(json!({ "locked": true }))
        }

        "create_entry" => {
            let input: EntryInput = serde_json::from_value(args.clone())?;
            let (dto, should_sync) = {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                let dto = v.create_entry(input)?;
                v.save()?;
                let p = v
                    .path
                    .as_ref()
                    .map(|p| p.to_string_lossy().into_owned())
                    .unwrap_or_default();
                let sync = core
                    .settings
                    .lock()
                    .cloud_links
                    .get(&p)
                    .is_some_and(|l| l.sync_on_save);
                (dto, sync)
            };
            core.push_state();
            if should_sync {
                core.trigger_cloud_sync_bg();
            }
            Ok(serde_json::to_value(dto)?)
        }

        "enable_autotype_all" => {
            let (n, should_sync) = {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                let n = v.enable_autotype_everywhere();
                if n > 0 {
                    v.save()?;
                }
                let p = v.path.as_ref().map(|p| p.to_string_lossy().into_owned()).unwrap_or_default();
                let sync = n > 0 && core.settings.lock().cloud_links.get(&p).is_some_and(|l| l.sync_on_save);
                (n, sync)
            };
            core.push_state();
            if should_sync {
                core.trigger_cloud_sync_bg();
            }
            Ok(json!({ "changed": n }))
        }

        "update_entry" => {
            let input: EntryInput = serde_json::from_value(args.clone())?;
            let (dto, should_sync) = {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                let dto = v.update_entry(input)?;
                v.save()?;
                let p = v
                    .path
                    .as_ref()
                    .map(|p| p.to_string_lossy().into_owned())
                    .unwrap_or_default();
                let sync = core
                    .settings
                    .lock()
                    .cloud_links
                    .get(&p)
                    .is_some_and(|l| l.sync_on_save);
                (dto, sync)
            };
            core.push_state();
            if should_sync {
                core.trigger_cloud_sync_bg();
            }
            Ok(serde_json::to_value(dto)?)
        }

        "delete_entry" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            let permanent = args["permanent"].as_bool().unwrap_or(false);
            {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                v.delete_entry(uuid, permanent)?;
            }
            core.push_state();
            core.save_in_background();
            Ok(json!({ "deleted": true }))
        }

        // Several entries to the Recycle Bin at once (Check Logins' bulk
        // action), and back. One save for all of them.
        "delete_entries" | "restore_entries" => {
            let uuids: Vec<String> = args["uuids"]
                .as_array()
                .into_iter()
                .flatten()
                .filter_map(|v| v.as_str().map(str::to_string))
                .collect();
            let restore = cmd == "restore_entries";
            let mut moved = Vec::new();
            {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                for u in &uuids {
                    let Some(e) = v.get_entry(u) else { continue };
                    let ok = if restore {
                        e.in_recycle_bin && v.restore_entry(u).is_ok()
                    } else {
                        !e.in_recycle_bin && v.delete_entry(u, false).is_ok()
                    };
                    if ok {
                        moved.push(u.clone());
                    }
                }
            }
            core.push_state();
            core.save_in_background();
            Ok(json!({ "moved": moved }))
        }

        "restore_entry" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                v.restore_entry(uuid)?;
            }
            core.push_state();
            core.save_in_background();
            Ok(json!({ "restored": true }))
        }

        "restore_history" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            let index = args["index"].as_u64().unwrap_or(0) as usize;
            let dto = {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                let dto = v.restore_history(uuid, index)?;
                v.save()?;
                dto
            };
            core.push_state();
            Ok(serde_json::to_value(dto)?)
        }

        "create_group" => {
            let name = args["name"].as_str().unwrap_or("");
            let parent = args["parent_uuid"].as_str();
            let g = {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                let g = v.create_group(parent, name)?;
                v.save()?;
                g
            };
            core.push_state();
            Ok(serde_json::to_value(g)?)
        }

        "rename_group" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            let name = args["name"].as_str().unwrap_or("");
            {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                v.rename_group(uuid, name)?;
                v.save()?;
            }
            core.push_state();
            Ok(json!({ "renamed": true }))
        }

        "delete_group" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                v.delete_group(uuid)?;
                v.save()?;
            }
            core.push_state();
            Ok(json!({ "deleted": true }))
        }

        "get_totp" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            let vg = core.vault.lock();
            let v = vg.as_ref().ok_or_else(|| anyhow!("Vault is locked."))?;
            let code = v.get_totp_for_entry(uuid);
            Ok(serde_json::to_value(code)?)
        }

        "generate_password" => {
            let opts: PasswordOptions = serde_json::from_value(args.clone()).unwrap_or_default();
            let pw = latch_core::generator::generate_password(&opts);
            let strength = latch_core::generator::evaluate_strength(&pw);
            Ok(json!({ "password": pw.as_str(), "strength": strength }))
        }

        "generate_passphrase" => {
            let opts: PassphraseOptions = serde_json::from_value(args.clone()).unwrap_or_default();
            let pp = latch_core::generator::generate_passphrase(&opts);
            let strength = latch_core::generator::evaluate_strength(&pp);
            Ok(json!({ "password": pp.as_str(), "strength": strength }))
        }

        "generate_pronounceable" => {
            let opts: latch_core::generator::PronounceableOptions =
                serde_json::from_value(args.clone()).unwrap_or_default();
            let pw = latch_core::generator::generate_pronounceable(&opts);
            let strength = latch_core::generator::evaluate_strength(&pw);
            Ok(json!({ "password": pw.as_str(), "strength": strength }))
        }

        "generate_pin" => {
            let length = args["length"].as_u64().unwrap_or(6) as usize;
            let pw = latch_core::generator::generate_pin(length);
            let strength = latch_core::generator::evaluate_strength(&pw);
            Ok(json!({ "password": pw.as_str(), "strength": strength }))
        }

        "generate_hex" => {
            let length = args["length"].as_u64().unwrap_or(64) as usize;
            let uppercase = args["uppercase"].as_bool().unwrap_or(false);
            let pw = latch_core::generator::generate_hex(length, uppercase);
            let strength = latch_core::generator::evaluate_strength(&pw);
            Ok(json!({ "password": pw.as_str(), "strength": strength }))
        }

        "generate_pattern" => {
            let pattern = args["pattern"].as_str().unwrap_or("W-W-dddd-s");
            let pw = latch_core::generator::generate_pattern(pattern);
            let strength = latch_core::generator::evaluate_strength(&pw);
            Ok(json!({ "password": pw.as_str(), "strength": strength }))
        }

        // --------------------------------------------------- Hearth & rclone cloud sync

        "rclone_remotes" => {
            let remotes = cloud_sync::list_remotes()?;
            Ok(json!({
                "available": cloud_sync::rclone_available(),
                "hearthAvailable": hearth::available(),
                "remotes": remotes
            }))
        }

        "rclone_list" => {
            let remote = args["remote"].as_str().ok_or_else(|| anyhow!("missing remote"))?;
            let subpath = args["path"].as_str().unwrap_or("");
            let items = cloud_sync::list_remote_path(remote, subpath)?;
            Ok(json!({ "items": items }))
        }

        "hearth_open_cloud_drives" => {
            let add = args["add"].as_bool().unwrap_or(false);
            let ok = if add {
                hearth::open_add_cloud_drive()
            } else {
                hearth::open_cloud_drives()
            };
            Ok(json!({ "opened": ok }))
        }

        "cloud_link" => {
            let remote = args["remote"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .ok_or_else(|| anyhow!("Select a cloud drive."))?;
            let display_name = args["display_name"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .unwrap_or(remote)
                .to_string();
            let remote_path = args["remote_path"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .ok_or_else(|| anyhow!("Enter a remote file path (e.g. Vaults/Passwords.kdbx)."))?;
            let interval_secs = args["interval_secs"].as_u64().unwrap_or(300);
            let sync_on_save = args["sync_on_save"].as_bool().unwrap_or(true);

            let vpath = {
                let vg = core.vault.lock();
                let v = vg.as_ref().ok_or_else(|| anyhow!("Open a local vault first."))?;
                if v.sample_mode {
                    bail!("Cannot link the sample vault to cloud storage.");
                }
                v.path
                    .as_ref()
                    .ok_or_else(|| anyhow!("Vault has no local path."))?
                    .to_string_lossy()
                    .into_owned()
            };

            let link = CloudSyncLink {
                remote: remote.to_string(),
                display_name,
                remote_path: remote_path.trim_start_matches('/').to_string(),
                interval_secs,
                sync_on_save,
                last_synced: None,
                last_remote_hash: None,
            };
            {
                let mut st = core.settings.lock();
                st.cloud_links.insert(vpath, link);
                st.save()?;
            }
            core.push_state();
            core.run_cloud_sync()
        }

        "cloud_unlink" => {
            let vpath = {
                let vg = core.vault.lock();
                vg.as_ref()
                    .and_then(|v| v.path.as_ref())
                    .map(|p| p.to_string_lossy().into_owned())
                    .unwrap_or_default()
            };
            if !vpath.is_empty() {
                let mut st = core.settings.lock();
                st.cloud_links.remove(&vpath);
                st.save()?;
            }
            *core.sync_status.lock() = "idle".into();
            *core.sync_message.lock() = String::new();
            core.push_state();
            Ok(json!({ "unlinked": true }))
        }

        "cloud_sync_now" => core.run_cloud_sync(),

        "cloud_pull_vault" => {
            let remote = args["remote"].as_str().ok_or_else(|| anyhow!("missing remote"))?;
            let display_name = args["display_name"]
                .as_str()
                .filter(|s| !s.trim().is_empty())
                .unwrap_or(remote)
                .to_string();
            let remote_path = args["remote_path"]
                .as_str()
                .ok_or_else(|| anyhow!("missing remote_path"))?;
            let fname = PathBuf::from(remote_path)
                .file_name()
                .map(|s| s.to_string_lossy().into_owned())
                .unwrap_or_else(|| "CloudVault.kdbx".into());
            let local_dest = latch_core::paths::data_dir().join("vaults").join(&fname);
            cloud_sync::download_remote_vault(remote, remote_path, &local_dest)?;
            let local_str = local_dest.to_string_lossy().into_owned();
            {
                let mut st = core.settings.lock();
                st.cloud_links.insert(
                    local_str.clone(),
                    CloudSyncLink {
                        remote: remote.to_string(),
                        display_name,
                        remote_path: remote_path.trim_start_matches('/').to_string(),
                        interval_secs: 300,
                        sync_on_save: true,
                        last_synced: Some(chrono::Utc::now().to_rfc3339()),
                        last_remote_hash: None,
                    },
                );
                let _ = st.save();
            }
            core.push_state();
            Ok(json!({ "localPath": local_str }))
        }

        // --------------------------------------------------- Browser integration

        "browser_status" => {
            let browsers = browser::list_browser_status();
            Ok(json!({
                "proxyPath": browser::proxy_binary_path().to_string_lossy(),
                "extensionPath": browser::extension_directory().map(|p| p.to_string_lossy().into_owned()),
                "socketPath": latch_core::paths::browser_socket_path().to_string_lossy(),
                "browsers": browsers
            }))
        }

        "browser_install" => {
            let id = args["browser"].as_str().ok_or_else(|| anyhow!("missing browser"))?;
            let latch = args["latch"].as_bool().unwrap_or(true);
            let compat = args["keepassxc_compat"].as_bool().unwrap_or(false);
            browser::install_browser_manifest(id, latch, compat)?;
            Ok(json!({ "browsers": browser::list_browser_status() }))
        }

        "browser_install_extension" => {
            let id = args["browser"].as_str().ok_or_else(|| anyhow!("missing browser"))?;
            let kind = args["kind"].as_str().unwrap_or("latch");
            let res = browser::launch_extension_install(id, kind)?;
            Ok(serde_json::to_value(res)?)
        }

        "browser_revoke" => {
            let id = args["id"].as_str().ok_or_else(|| anyhow!("missing id"))?;
            {
                let mut vg = core.vault.lock();
                let v = vg.as_mut().ok_or_else(|| anyhow!("Vault is locked."))?;
                v.remove_browser_association(id)?;
                v.save()?;
            }
            core.push_state();
            Ok(json!({ "revoked": true }))
        }

        "browser_confirm_reply" => {
            let token = args["token"].as_str().unwrap_or("");
            let approved = args["approved"].as_bool().unwrap_or(false);
            let label = args["label"]
                .as_str()
                .map(str::trim)
                .filter(|s| !s.is_empty())
                .unwrap_or("Browser")
                .to_string();
            if let Some(tx) = core.pending_assocs.lock().remove(token) {
                let _ = tx.send(if approved { Some(label) } else { None });
            }
            Ok(json!({ "ok": true }))
        }

        // --------------------------------------------------- Auto-Type & RemoteDesktop

        "autotype_capture_target" => {
            let target = crate::window_focus::capture_target();
            *core.autotype_target.lock() = None;
            *core.autotype_target_window.lock() = None;
            let target = target?;
            *core.autotype_target.lock() = target.as_ref().map(|t| t.id);
            *core.autotype_target_window.lock() = target.map(|t| (t.title, t.app_id));
            Ok(json!({ "captured": true }))
        }
        "autotype_window_matches" => {
            // The picker's suggestions for the captured window, best first: the
            // entry last typed into this window, the entries matching it, then
            // the most recently auto-typed entries.
            let window = core.autotype_target_window.lock().clone();
            let history = latch_core::autotype_history::History::load();
            let vg = core.vault.lock();
            let v = vg.as_ref().ok_or_else(|| anyhow!("Vault is locked."))?;
            let mut uuids: Vec<String> = Vec::new();
            let mut push = |u: &str| {
                if !uuids.iter().any(|x| x == u) && v.get_entry(u).is_some_and(|e| !e.in_recycle_bin) {
                    uuids.push(u.to_string());
                }
            };
            if let Some((title, app_id)) = &window {
                if let Some(u) = history.last_pick(title, app_id) {
                    push(u);
                }
                for (_, e) in v.find_by_window(title, app_id) {
                    push(&e.uuid);
                }
            }
            let mut recent: Vec<(&str, i64)> = history.last_used().into_iter().collect();
            recent.sort_by_key(|(_, used)| std::cmp::Reverse(*used));
            for (u, _) in recent.into_iter().take(8) {
                push(u);
            }
            Ok(json!({ "uuids": uuids }))
        }
        "global_shortcuts" => {
            Ok(json!({ "shortcuts": hotkeys::bound_shortcuts(), "hearth": hearth::available() }))
        }
        "open_shortcut_settings" => {
            Ok(json!({ "opened": hearth::open_shortcut_settings() }))
        }
        "autotype_focus_picker" => {
            crate::window_focus::focus_picker()?;
            Ok(json!({ "focused": true }))
        }
        "autotype_restore_target" => {
            crate::window_focus::restore_target(*core.autotype_target.lock())?;
            Ok(json!({ "focused": true }))
        }
        "autotype_entry" => {
            let uuid = args["uuid"].as_str().ok_or_else(|| anyhow!("missing uuid"))?;
            let mode = args["mode"].as_str().unwrap_or("default"); // default | user | pass | totp | login | user_enter | pass_enter
            let delay_ms = args["delay_ms"].as_u64().unwrap_or(350);

            let (seq, ctx) = {
                let vg = core.vault.lock();
                let v = vg.as_ref().ok_or_else(|| anyhow!("Vault is locked."))?;
                let e = v
                    .get_entry(uuid)
                    .ok_or_else(|| anyhow!("Entry not found."))?;
                let default_seq = core.settings.lock().default_autotype_sequence.clone();
                let seq = match mode {
                    "user" => "{USERNAME}".to_string(),
                    "pass" => "{PASSWORD}".to_string(),
                    "login" => "{USERNAME}{TAB}{PASSWORD}{ENTER}".to_string(),
                    "user_enter" => "{USERNAME}{ENTER}".to_string(),
                    "pass_enter" => "{PASSWORD}{ENTER}".to_string(),
                    "totp" => "{TOTP}".to_string(),
                    _ => {
                        if !e.autotype_sequence.is_empty() {
                            e.autotype_sequence.clone()
                        } else {
                            default_seq
                        }
                    }
                };
                let custom = e
                    .custom_fields
                    .into_iter()
                    .map(|cf| (cf.key, cf.value))
                    .collect();
                let ctx = AutoTypeContext {
                    title: e.title,
                    username: e.username,
                    password: Zeroizing::new(e.password),
                    url: e.url,
                    notes: e.notes,
                    totp: e.totp.map(|t| t.code),
                    custom_fields: custom,
                };
                (seq, ctx)
            };

            // Any permission dialog must finish before restoring and verifying
            // the destination; permission prompts can otherwise steal focus.
            autotype::authorize_portal()?;
            if args["require_target"].as_bool().unwrap_or(false) {
                crate::window_focus::restore_target(*core.autotype_target.lock())?;
            }
            std::thread::sleep(Duration::from_millis(delay_ms));
            if args["require_target"].as_bool().unwrap_or(false) {
                crate::window_focus::verify_target(*core.autotype_target.lock())?;
            }
            autotype::perform_autotype(&seq, &ctx, 0)?;
            if args["require_target"].as_bool().unwrap_or(false) {
                // Remember the pick for this window (the picker preselects it next time).
                if let Some((title, app_id)) = core.autotype_target_window.lock().clone() {
                    let mut history = latch_core::autotype_history::History::load();
                    history.record(&title, &app_id, uuid, chrono::Utc::now().timestamp());
                    if let Err(e) = history.save() {
                        eprintln!("latch: auto-type history not saved: {e:#}");
                    }
                }
            }
            core.push_state();
            Ok(json!({ "typed": true }))
        }

        "autotype_authorize" => {
            autotype::authorize_portal()?;
            core.push_state();
            Ok(json!({ "authorized": true }))
        }

        "autotype_clear_token" => {
            autotype::clear_portal_restore_token();
            core.push_state();
            Ok(json!({ "cleared": true }))
        }

        // --------------------------------------------------- Settings

        "update_settings" => {
            let saved = {
                let mut st = core.settings.lock();
                if let Some(v) = args["appearance"].as_str() {
                    st.appearance = v.to_string();
                }
                if let Some(v) = args["auto_lock_secs"].as_u64() {
                    st.auto_lock_secs = v;
                }
                if let Some(v) = args["lock_on_screen_lock"].as_bool() {
                    st.lock_on_screen_lock = v;
                }
                if let Some(v) = args["lock_on_sleep"].as_bool() {
                    st.lock_on_sleep = v;
                }
                if let Some(v) = args["clipboard_clear_secs"].as_u64() {
                    st.clipboard_clear_secs = v;
                }
                if let Some(v) = args["close_to_tray"].as_bool() {
                    st.close_to_tray = v;
                }
                if let Some(v) = args["lock_on_close"].as_bool() {
                    st.lock_on_close = v;
                }
                if let Some(v) = args["minimize_to_tray"].as_bool() {
                    st.minimize_to_tray = v;
                }
                if let Some(v) = args["browser_integration"].as_bool() {
                    st.browser_integration = v;
                }
                if let Some(v) = args["keepassxc_compat_socket"].as_bool() {
                    st.keepassxc_compat_socket = v;
                }
                if let Some(v) = args["default_autotype_sequence"].as_str() {
                    st.default_autotype_sequence = v.to_string();
                }
                if let Some(v) = args["global_autotype_hotkey"].as_str() {
                    st.global_autotype_hotkey = v.to_string();
                }
                if let Some(v) = args["global_lock_hotkey"].as_str() {
                    st.global_lock_hotkey = v.to_string();
                }
                if let Some(enabled) = args["quick_unlock"].as_bool() {
                    st.quick_unlock = enabled;
                }
                if let Some(enabled) = args["save_password_in_keyring"].as_bool() {
                    st.save_password_in_keyring = enabled;
                }
                st.save()
            };
            if args["quick_unlock"].is_boolean() || args["save_password_in_keyring"].is_boolean() {
                core.configure_quick_unlock();
            }
            if let Some(enabled) = args["save_password_in_keyring"].as_bool() {
                if enabled {
                    let open_info = {
                        let vg = core.vault.lock();
                        vg.as_ref().and_then(|v| {
                            if v.sample_mode {
                                return None;
                            }
                            let path = v.path.clone()?;
                            let pw = v.creds.as_ref()?.password_str()?.to_string();
                            Some((path, v.name(), Zeroizing::new(pw)))
                        })
                    };
                    if let Some((path, name, pw)) = open_info {
                        latch_core::keyring_store::store_password(&path, &name, pw.as_str())?;
                    }
                } else {
                    let known: Vec<String> = core
                        .settings
                        .lock()
                        .recent_vaults
                        .iter()
                        .map(|r| r.path.clone())
                        .collect();
                    let _ = latch_core::keyring_store::delete_all_passwords(&known);
                }
            }
            saved?;
            if args["global_autotype_hotkey"].is_string() || args["global_lock_hotkey"].is_string() {
                let settings = core.settings.lock().clone();
                hotkeys::update_shortcuts(settings.global_autotype_hotkey, settings.global_lock_hotkey);
            }
            core.push_state();
            Ok(json!({ "saved": true }))
        }

        other => bail!("unknown command: {other}"),
    }
}

#[cfg(test)]
mod quick_unlock_tests {
    use super::*;

    fn seed_session(core: &SharedCore) -> u64 {
        let mut quick = core.quick_unlock.lock();
        quick.credentials = Some((
            PathBuf::from("/nonexistent/latch-test.kdbx"),
            VaultCredentials::new(Some("test".into()), None).unwrap(),
        ));
        quick.generation
    }

    #[test]
    fn tray_snapshot_does_not_wait_for_vault_operations() {
        let core = SharedCore::new();
        let vault = core.vault.lock();
        let (tx, rx) = mpsc::channel();
        let tray_core = core.clone();
        let reader = std::thread::spawn(move || {
            tx.send(AppTrayCallbacks { core: tray_core }.state()).unwrap();
        });
        let result = rx.recv_timeout(Duration::from_secs(1));
        drop(vault);
        reader.join().unwrap();
        assert!(!result.expect("Tray must not block on the vault mutex").unlocked);
    }

    #[cfg(target_os = "linux")]
    #[test]
    fn open_and_relock_with_real_dbus_tray_completes() {
        struct Watcher(Arc<Mutex<Option<String>>>);
        #[zbus::interface(name = "org.kde.StatusNotifierWatcher")]
        impl Watcher {
            fn register_status_notifier_item(&self, service: &str) {
                *self.0.lock() = Some(service.to_owned());
            }
            #[zbus(property)]
            fn is_status_notifier_host_registered(&self) -> bool { true }
            #[zbus(property)]
            fn registered_status_notifier_items(&self) -> Vec<String> {
                self.0.lock().iter().cloned().collect()
            }
        }

        // Run with dbus-run-session: use a private watcher, never the user's tray.
        let registered = Arc::new(Mutex::new(None));
        let _watcher = zbus::blocking::connection::Builder::session().unwrap()
            .name("org.kde.StatusNotifierWatcher").unwrap()
            .serve_at("/StatusNotifierWatcher", Watcher(registered.clone())).unwrap()
            .build().unwrap();
        let dir = tempfile::tempdir().unwrap();
        let path = dir.path().join("unlock-regression.kdbx");
        drop(Vault::create(path.clone(), "Regression", Some("test-only".into()), None).unwrap());
        let core = SharedCore::new();
        *core.settings.lock() = AppSettings { quick_unlock: true, ..AppSettings::default() };
        *core.tray.lock() = Some(tray::start(Arc::new(AppTrayCallbacks { core: core.clone() })));
        let service = registered.lock().clone().expect("Tray must register with private watcher");
        let conn = zbus::blocking::Connection::session().unwrap();
        let proxy = zbus::blocking::Proxy::new(&conn, service.clone(), "/StatusNotifierItem", "org.kde.StatusNotifierItem").unwrap();
        let (tx, rx) = mpsc::channel();
        let worker_core = core.clone();
        std::thread::spawn(move || {
            let vault = Vault::open(path, Some("test-only".into()), None).unwrap();
            worker_core.install_vault(vault);
            worker_core.push_state();
            assert!(AppTrayCallbacks { core: worker_core.clone() }.state().unlocked);
            // Exercise the real tray's Lock Vault callback as well. It must
            // not synchronously wait for a refresh of its own ksni service.
            let conn = zbus::blocking::connection::Builder::session().unwrap()
                .method_timeout(Duration::from_secs(3)).build().unwrap();
            let menu = zbus::blocking::Proxy::new(&conn, service, "/MenuBar", "com.canonical.dbusmenu").unwrap();
            type Layout = (i32, HashMap<String, zbus::zvariant::OwnedValue>, Vec<zbus::zvariant::OwnedValue>);
            let (_, layout): (u32, Layout) = menu.call("GetLayout", &(0i32, -1i32, Vec::<&str>::new())).unwrap();
            let lock_id = layout.2.into_iter().find_map(|child| {
                let (id, props, _): Layout = child.try_into().unwrap();
                let label = props.get("label").and_then(|v| <&str>::try_from(v).ok());
                (label == Some("Lock Vault")).then_some(id)
            }).expect("Unlocked tray must offer Lock Vault");
            menu.call::<_, _, ()>("Event", &(lock_id, "clicked", zbus::zvariant::Value::from(0i32), 0u32)).unwrap();
            let deadline = Instant::now() + Duration::from_secs(3);
            while (AppTrayCallbacks { core: worker_core.clone() }).state().unlocked {
                assert!(Instant::now() < deadline, "Tray lock must finish asynchronously");
                std::thread::sleep(Duration::from_millis(10));
            }
            let generation = worker_core.quick_unlock.lock().generation;
            worker_core.finish_quick_unlock(generation).unwrap();
            worker_core.push_state();
            tx.send(()).unwrap();
        });
        for _ in 0..10 {
            let _: Vec<(i32, i32, Vec<u8>)> = proxy.get_property("IconPixmap").unwrap();
        }
        rx.recv_timeout(Duration::from_secs(15)).expect("Unlock with an active tray must finish");
        assert!(core.vault.lock().is_some());
        assert!(AppTrayCallbacks { core: core.clone() }.state().unlocked);
    }

    #[cfg(target_os = "linux")]
    #[test]
    fn settings_enable_current_vault_and_disable_pending_unlock() {
        let core = SharedCore::new();
        {
            let mut st = core.settings.lock();
            st.quick_unlock = false;
            st.save_password_in_keyring = false;
        }
        let mut vault = Vault::sample();
        vault.path = Some(PathBuf::from("/nonexistent/latch-test.kdbx"));
        vault.creds = Some(VaultCredentials::new(Some("test".into()), None).unwrap());
        core.install_vault(vault);
        assert!(core.quick_unlock.lock().credentials.is_none());
        core.settings.lock().quick_unlock = true;
        core.configure_quick_unlock();
        assert!(core.quick_unlock.lock().credentials.is_some());
        core.lock_now("manual");
        core.configure_quick_unlock();
        assert!(core.quick_unlock.lock().credentials.is_some());
        let generation = core.quick_unlock.lock().generation;
        core.settings.lock().quick_unlock = false;
        core.configure_quick_unlock();
        assert!(core.quick_unlock.lock().credentials.is_none());
        assert!(core.finish_quick_unlock(generation).is_err());
    }

    #[test]
    fn keyring_setting_keeps_quick_unlock_primed() {
        let core = SharedCore::new();
        {
            let mut st = core.settings.lock();
            st.quick_unlock = false;
            st.save_password_in_keyring = true;
        }
        let mut vault = Vault::sample();
        vault.path = Some(PathBuf::from("/nonexistent/latch-keyring-test.kdbx"));
        vault.creds = Some(VaultCredentials::new(Some("test".into()), None).unwrap());
        core.install_vault(vault);
        if latch_core::keyring_store::supported() {
            assert!(core.quick_unlock.lock().credentials.is_some());
        }
        core.settings.lock().save_password_in_keyring = false;
        core.configure_quick_unlock();
        assert!(core.quick_unlock.lock().credentials.is_none());
    }

    #[test]
    fn lock_during_authentication_invalidates_result() {
        let core = SharedCore::new();
        let generation = seed_session(&core);
        core.lock_now("screen_lock");
        assert!(core
            .finish_quick_unlock(generation)
            .unwrap_err()
            .to_string()
            .contains("state changed"));
        assert!(core.vault.lock().is_none());
        assert!(core.quick_unlock.lock().credentials.is_some());
    }

    #[test]
    fn forget_and_vault_switch_invalidate_pending_authentication() {
        let core = SharedCore::new();
        let generation = seed_session(&core);
        dispatch_command(&core, "forget_quick_unlock", &json!({})).unwrap();
        assert!(core.finish_quick_unlock(generation).is_err());
        assert!(core.quick_unlock.lock().credentials.is_none());
        let generation = seed_session(&core);
        core.install_vault(Vault::sample());
        assert!(core.finish_quick_unlock(generation).is_err());
        assert!(core.quick_unlock.lock().credentials.is_none());
        assert!(core.vault.lock().as_ref().unwrap().sample_mode);
    }

    #[test]
    fn read_failure_drops_cached_credentials() {
        let core = SharedCore::new();
        let generation = seed_session(&core);
        assert!(core.finish_quick_unlock(generation).is_err());
        assert!(core.quick_unlock.lock().credentials.is_none());
        assert!(core.vault.lock().is_none());
    }
}
