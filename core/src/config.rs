//! Persistent application settings (non-secret: recent vaults, cloud sync
//! mappings, security timeouts, browser integration, auto-type options).

use anyhow::Result;
use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::fs;
use std::path::PathBuf;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CloudSyncLink {
    /// Remote identifier: either an rclone remote name or `"hearth-google:<account_id>"`.
    pub remote: String,
    /// Human-readable label shown in the UI (e.g. "Google Drive (benwbooth@gmail.com)").
    #[serde(default)]
    pub display_name: String,
    /// Path inside the remote, e.g. "Vaults/Passwords.kdbx"
    pub remote_path: String,
    /// Automatic background sync interval in seconds (0 = manual/on-save only).
    #[serde(default = "default_sync_interval")]
    pub interval_secs: u64,
    /// Automatically sync right after every local save.
    #[serde(default = "default_true")]
    pub sync_on_save: bool,
    /// Last synced ISO-8601 timestamp.
    #[serde(default)]
    pub last_synced: Option<String>,
    /// Last known remote modification time or hash.
    #[serde(default)]
    pub last_remote_hash: Option<String>,
}

fn default_sync_interval() -> u64 {
    300
}
fn default_true() -> bool {
    true
}
fn default_auto_lock() -> u64 {
    600
}
fn default_clipboard_clear() -> u64 {
    20
}
fn default_appearance() -> String {
    "auto".into()
}
fn default_autotype_seq() -> String {
    "{USERNAME}{TAB}{PASSWORD}{ENTER}".into()
}
fn default_lock_hotkey() -> String { "Super+K".into() }
fn default_autotype_hotkey() -> String {
    "Super+P".into()
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RecentVault {
    pub path: String,
    #[serde(default)]
    pub keyfile: Option<String>,
    #[serde(default)]
    pub name: String,
    #[serde(default)]
    pub last_opened: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AppSettings {
    #[serde(default)]
    pub quick_unlock: bool,
    #[serde(default)]
    pub save_password_in_keyring: bool,
    #[serde(default = "default_appearance")]
    pub appearance: String, // "auto" | "dark" | "light"
    #[serde(default = "default_auto_lock")]
    pub auto_lock_secs: u64,
    #[serde(default = "default_true")]
    pub lock_on_screen_lock: bool,
    #[serde(default = "default_true")]
    pub lock_on_sleep: bool,
    #[serde(default = "default_clipboard_clear")]
    pub clipboard_clear_secs: u64,
    #[serde(default = "default_true")]
    pub close_to_tray: bool,
    /// Lock the vault when its window is closed to the tray.
    #[serde(default = "default_true")]
    pub lock_on_close: bool,
    #[serde(default = "default_true")]
    pub minimize_to_tray: bool,
    #[serde(default)]
    pub start_minimized: bool,
    #[serde(default = "default_true")]
    pub browser_integration: bool,
    #[serde(default = "default_true")]
    pub keepassxc_compat_socket: bool,
    #[serde(default = "default_true")]
    pub browser_confirm_access: bool,
    #[serde(default = "default_autotype_seq")]
    pub default_autotype_sequence: String,
    #[serde(default = "default_autotype_hotkey")]
    pub global_autotype_hotkey: String,
    #[serde(default = "default_lock_hotkey")]
    pub global_lock_hotkey: String,
    #[serde(default)]
    pub recent_vaults: Vec<RecentVault>,
    /// Keyed by canonical local vault path -> CloudSyncLink.
    #[serde(default)]
    pub cloud_links: HashMap<String, CloudSyncLink>,
    #[serde(default)]
    pub password_gen: crate::generator::PasswordOptions,
    #[serde(default)]
    pub passphrase_gen: crate::generator::PassphraseOptions,
}

impl Default for AppSettings {
    fn default() -> Self {
        Self {
            quick_unlock: false,
            save_password_in_keyring: false,
            appearance: default_appearance(),
            auto_lock_secs: default_auto_lock(),
            lock_on_screen_lock: true,
            lock_on_sleep: true,
            clipboard_clear_secs: default_clipboard_clear(),
            close_to_tray: true,
            lock_on_close: true,
            minimize_to_tray: true,
            start_minimized: false,
            browser_integration: true,
            keepassxc_compat_socket: true,
            browser_confirm_access: true,
            default_autotype_sequence: default_autotype_seq(),
            global_autotype_hotkey: default_autotype_hotkey(),
            global_lock_hotkey: default_lock_hotkey(),
            recent_vaults: Vec::new(),
            cloud_links: HashMap::new(),
            password_gen: Default::default(),
            passphrase_gen: Default::default(),
        }
    }
}

impl AppSettings {
    pub fn load() -> Self {
        let p = crate::paths::settings_path();
        fs::read_to_string(&p)
            .ok()
            .and_then(|s| serde_json::from_str(&s).ok())
            .unwrap_or_default()
    }

    pub fn save(&self) -> Result<()> {
        let p = crate::paths::settings_path();
        if let Some(parent) = p.parent() {
            crate::security::ensure_private_dir(parent)?;
        }
        let json = serde_json::to_string_pretty(self)?;
        crate::security::write_atomic_private(&p, json.as_bytes())
    }

    pub fn record_recent(&mut self, path: &PathBuf, keyfile: Option<&str>, name: &str) {
        let path_str = path.to_string_lossy().into_owned();
        self.recent_vaults.retain(|r| r.path != path_str);
        self.recent_vaults.insert(
            0,
            RecentVault {
                path: path_str,
                keyfile: keyfile.filter(|s| !s.is_empty()).map(str::to_owned),
                name: name.to_string(),
                last_opened: Some(chrono::Utc::now().to_rfc3339()),
            },
        );
        self.recent_vaults.truncate(12);
    }
}
