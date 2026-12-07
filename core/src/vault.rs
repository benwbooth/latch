//! KeePass KDBX 3.1 & 4.x vault engine.
//!
//! Wraps `keepass::Database` with:
//! - Zeroized in-memory master credentials (wiped immediately on `lock()`)
//! - Atomic 0600 KDBX4 saves with automatic pre-merge backups
//! - Entry history preservation on edits
//! - Recycle Bin support
//! - KeePassXC-compatible database hash & browser association storage
//! - Smart URL matching for browser autofill & Auto-Type window matching
//! - Entry-level UUID + LastModificationTime merge for conflict-free cloud sync

use anyhow::{anyhow, bail, Context, Result};
use chrono::NaiveDateTime;
use keepass::config::{CompressionConfig, DatabaseConfig, InnerCipherConfig, KdfConfig, OuterCipherConfig};
use keepass::db::{AutoType, AutoTypeAssociation, CustomDataItem, Entry, Group, History, Value};
use keepass::{Database, DatabaseKey};
use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::collections::{HashMap, HashSet};
use std::fs;
use std::io::Cursor;
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicU64, Ordering};
use url::Url;
use uuid::Uuid;
use zeroize::Zeroizing;

use crate::totp::{TotpCode, TotpConfig};

/// Standard KeePassXC-Browser association stored inside the vault.
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq)]
pub struct BrowserAssociation {
    pub id: String,
    /// Base64-encoded 32-byte X25519 identification public key from the browser.
    pub key: String,
    #[serde(default)]
    pub created_at: String,
}

/// Summary DTO for UI group tree.
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct GroupDto {
    pub uuid: String,
    pub name: String,
    pub icon_id: usize,
    pub is_recycle_bin: bool,
    pub entry_count: usize,
    pub children: Vec<GroupDto>,
}

/// Custom field DTO for UI.
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CustomFieldDto {
    pub key: String,
    pub value: String,
    pub protected: bool,
}

/// History snapshot summary DTO (includes previous password & URL for easy
/// inspection, copying, or one-click restore).
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct HistoryItemDto {
    pub index: usize,
    pub modified: String,
    pub title: String,
    pub username: String,
    pub password: String,
    pub url: String,
    pub fields: Vec<CustomFieldDto>,
    pub metadata: Vec<CustomFieldDto>,
}

/// Entry DTO for UI list and detail views.
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EntryDto {
    pub uuid: String,
    pub group_uuid: String,
    pub group_name: String,
    pub title: String,
    pub username: String,
    pub password: String,
    pub url: String,
    pub notes: String,
    pub tags: Vec<String>,
    pub icon_id: usize,
    pub favorite: bool,
    pub has_totp: bool,
    pub totp_uri: String,
    pub totp: Option<TotpCode>,
    pub autotype_enabled: bool,
    pub autotype_sequence: String,
    /// The browser extension signs in right after filling this login.
    pub auto_submit: bool,
    pub custom_fields: Vec<CustomFieldDto>,
    pub created: String,
    pub modified: String,
    pub expires: bool,
    pub expiry: String,
    pub expired: bool,
    pub in_recycle_bin: bool,
    pub password_strength: crate::generator::StrengthInfo,
    pub history: Vec<HistoryItemDto>,
}

/// Input payload when creating or updating an entry from UI or browser.
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct EntryInput {
    pub uuid: Option<String>,
    pub group_uuid: Option<String>,
    pub title: String,
    pub username: String,
    pub password: String,
    pub url: String,
    pub notes: String,
    #[serde(default)]
    pub tags: Vec<String>,
    #[serde(default)]
    pub icon_id: Option<usize>,
    #[serde(default)]
    pub favorite: bool,
    #[serde(default)]
    pub totp_uri: String,
    #[serde(default = "default_true")]
    pub autotype_enabled: bool,
    #[serde(default)]
    pub autotype_sequence: String,
    #[serde(default)]
    pub custom_fields: Vec<CustomFieldDto>,
    /// None leaves the entry's setting as it is (browser saves, sync).
    #[serde(default)]
    pub auto_submit: Option<bool>,
}

/// Auto-Type on by default, as in KeePass: KeePassium's iOS AutoFill hides
/// entries with it off, so browser-saved logins (built from this default)
/// never showed up there.
impl Default for EntryInput {
    fn default() -> Self {
        EntryInput {
            auto_submit: None,
            uuid: None,
            group_uuid: None,
            title: String::new(),
            username: String::new(),
            password: String::new(),
            url: String::new(),
            notes: String::new(),
            tags: Vec::new(),
            icon_id: None,
            favorite: false,
            totp_uri: String::new(),
            autotype_enabled: true,
            autotype_sequence: String::new(),
            custom_fields: Vec::new(),
        }
    }
}

fn default_true() -> bool {
    true
}

/// Result summary of merging two KeePass databases during cloud sync.
#[derive(Debug, Clone, Default, Serialize, Deserialize)]
pub struct MergeSummary {
    pub added_entries: usize,
    pub updated_entries: usize,
    pub deleted_entries: usize,
    pub added_groups: usize,
    pub changed: bool,
}

/// Zeroizing master credentials. Optional session quick unlock retains a copy.
#[derive(Clone)]
pub struct VaultCredentials {
    password: Option<Zeroizing<String>>,
    keyfile_bytes: Option<Zeroizing<Vec<u8>>>,
    keyfile_path: Option<PathBuf>,
}

impl VaultCredentials {
    pub fn new(password: Option<String>, keyfile_path: Option<PathBuf>) -> Result<Self> {
        let password = password.filter(|s| !s.is_empty()).map(Zeroizing::new);
        let keyfile_bytes = match &keyfile_path {
            Some(p) if !p.as_os_str().is_empty() => Some(crate::security::read_secret_file(p)?),
            _ => None,
        };
        if password.is_none() && keyfile_bytes.is_none() {
            bail!("Provide a master password, a key file, or both.");
        }
        Ok(Self {
            password,
            keyfile_bytes,
            keyfile_path: keyfile_path.filter(|p| !p.as_os_str().is_empty()),
        })
    }

    pub fn build_database_key(&self) -> Result<DatabaseKey> {
        let mut key = DatabaseKey::new();
        if let Some(pw) = &self.password {
            key = key.with_password(pw.as_str());
        }
        if let Some(kf) = &self.keyfile_bytes {
            let mut cursor = Cursor::new(kf.as_slice());
            key = key
                .with_keyfile(&mut cursor)
                .map_err(|e| anyhow!("invalid keyfile: {e}"))?;
        }
        Ok(key)
    }

    pub fn keyfile_path(&self) -> Option<&Path> {
        self.keyfile_path.as_deref()
    }

    pub fn password_str(&self) -> Option<&str> {
        self.password.as_deref().map(String::as_str)
    }

    /// The raw secrets, for handing the unlocked vault to a restarted Latch
    /// (see `handoff`).
    pub fn keyfile_bytes(&self) -> Option<&[u8]> {
        self.keyfile_bytes.as_deref().map(Vec::as_slice)
    }

    pub fn from_parts(
        password: Option<Zeroizing<String>>,
        keyfile_bytes: Option<Zeroizing<Vec<u8>>>,
        keyfile_path: Option<PathBuf>,
    ) -> Result<Self> {
        if password.is_none() && keyfile_bytes.is_none() {
            bail!("Provide a master password, a key file, or both.");
        }
        Ok(Self { password, keyfile_bytes, keyfile_path })
    }
}

/// OWASP/KeePassXC-strength Argon2id (64 MiB, 3 passes, 2 lanes).
fn strong_kdf() -> KdfConfig {
    match DatabaseConfig::default().kdf_config {
        KdfConfig::Argon2 { version, .. } | KdfConfig::Argon2id { version, .. } => KdfConfig::Argon2id {
            iterations: 3,
            memory: 64 * 1024 * 1024,
            parallelism: 2,
            version,
        },
        other => other,
    }
}

/// An unlocked KeePass vault in memory.
pub struct Vault {
    pub path: Option<PathBuf>,
    pub db: Database,
    pub creds: Option<VaultCredentials>,
    pub dirty: bool,
    pub sample_mode: bool,
}

const STANDARD_FIELDS: &[&str] = &[
    "Title",
    "UserName",
    "Password",
    "URL",
    "Notes",
    "otp",
    "TOTP Seed",
    "TOTP Settings",
];

const BROWSER_ASSOC_DATA_KEY: &str = "Latch-Browser-Associations";
/// Entry custom data: the group an entry was in before it went to the Recycle
/// Bin, so restoring puts it back there (the keepass crate drops KDBX 4.1's
/// PreviousParentGroup).
/// Entry custom data "true": the browser extension submits the login form
/// after filling it (auto-login).
pub const AUTO_SUBMIT_DATA_KEY: &str = "Latch-Auto-Submit";
const PREVIOUS_PARENT_DATA_KEY: &str = "Latch-Previous-Parent-Group";
const KEEPASSXC_SETTINGS_GROUP: &str = "KeePassXC-Browser Settings";

impl Vault {
    /// Create a new KDBX 4.x vault encrypted with Argon2id (64 MiB) + ChaCha20.
    pub fn create(
        path: PathBuf,
        name: &str,
        password: Option<String>,
        keyfile: Option<PathBuf>,
    ) -> Result<Self> {
        let creds = VaultCredentials::new(password, keyfile)?;
        let mut config = DatabaseConfig::default();
        config.outer_cipher_config = OuterCipherConfig::ChaCha20;
        config.compression_config = CompressionConfig::GZip;
        config.inner_cipher_config = InnerCipherConfig::ChaCha20;
        config.kdf_config = strong_kdf();

        let mut db = Database::new(config);
        db.root.name = if name.trim().is_empty() {
            "Root".into()
        } else {
            name.trim().to_string()
        };
        db.meta.database_name = Some(db.root.name.clone());
        db.meta.database_description = Some("Created by Latch".into());
        db.meta.recyclebin_enabled = Some(true);

        for (gname, icon) in [
            ("General", 48usize),
            ("Internet", 1),
            ("Email", 19),
            ("Banking", 37),
            ("Work", 43),
        ] {
            let mut g = Group::new(gname);
            g.icon_id = Some(icon);
            db.root.groups.push(g);
        }

        let mut rb = Group::new("Recycle Bin");
        rb.icon_id = Some(43);
        let rb_uuid = rb.uuid;
        db.root.groups.push(rb);
        db.meta.recyclebin_uuid = Some(rb_uuid);

        let mut vault = Self {
            path: Some(path),
            db,
            creds: Some(creds),
            dirty: true,
            sample_mode: false,
        };
        vault.save()?;
        Ok(vault)
    }

    /// Open an existing `.kdbx` vault (KDBX 3.1 or KDBX 4.x).
    pub fn open(path: PathBuf, password: Option<String>, keyfile: Option<PathBuf>) -> Result<Self> {
        Self::open_with_credentials(path, VaultCredentials::new(password, keyfile)?)
    }

    /// Reopen using credentials retained for an explicitly enabled quick-unlock session.
    pub fn open_with_credentials(path: PathBuf, creds: VaultCredentials) -> Result<Self> {
        let data = fs::read(&path).with_context(|| format!("read vault {}", path.display()))?;
        let key = creds.build_database_key()?;
        let db = Database::parse(&data, key).map_err(|e| {
            let msg = e.to_string();
            if msg.to_lowercase().contains("hmac")
                || msg.to_lowercase().contains("invalid")
                || msg.to_lowercase().contains("key")
                || msg.to_lowercase().contains("decrypt")
            {
                anyhow!("Incorrect master password or key file.")
            } else {
                anyhow!("Couldn't open vault: {msg}")
            }
        })?;
        let mut vault = Self {
            path: Some(path),
            db,
            creds: Some(creds),
            dirty: false,
            sample_mode: false,
        };
        // AES-KDF is cheap to brute-force on GPUs; re-key such vaults with Argon2id as
        // soon as they are unlocked. A failed save leaves the file as it was.
        if matches!(vault.db.config.kdf_config, KdfConfig::Aes { .. }) {
            let previous = std::mem::replace(&mut vault.db.config.kdf_config, strong_kdf());
            if let Err(e) = vault.save() {
                eprintln!("latch: couldn't upgrade vault KDF to Argon2id: {e:#}");
                vault.db.config.kdf_config = previous;
            }
        }
        Ok(vault)
    }

    /// Save the vault atomically to disk with 0600 permissions.
    pub fn save(&mut self) -> Result<()> {
        if self.sample_mode {
            self.dirty = false;
            return Ok(());
        }
        let path = self
            .path
            .as_ref()
            .ok_or_else(|| anyhow!("vault has no file path"))?;
        let creds = self
            .creds
            .as_ref()
            .ok_or_else(|| anyhow!("vault has no master credentials"))?;
        let seq = SAVE_SEQ.fetch_add(1, Ordering::SeqCst) + 1;
        let key = creds.build_database_key()?;
        let mut buf = Vec::new();
        self.db
            .save(&mut buf, key)
            .map_err(|e| anyhow!("encrypt vault: {e}"))?;
        write_in_order(path, seq, &buf)?;
        self.dirty = false;
        Ok(())
    }

    /// A copy of the vault to encrypt and write on another thread, so the
    /// caller doesn't hold the vault for the key derivation (about a second).
    /// None when there's nothing to write. Clears `dirty`; the caller sets it
    /// again if the write fails.
    pub fn take_pending_save(&mut self) -> Option<PendingSave> {
        if self.sample_mode {
            self.dirty = false;
            return None;
        }
        if !self.dirty {
            return None;
        }
        let (Some(path), Some(creds)) = (self.path.clone(), self.creds.clone()) else {
            return None;
        };
        self.dirty = false;
        Some(PendingSave {
            path,
            db: self.db.clone(),
            creds,
            seq: SAVE_SEQ.fetch_add(1, Ordering::SeqCst) + 1,
        })
    }

    /// Vault display name.
    pub fn name(&self) -> String {
        if let Some(n) = self.db.meta.database_name.as_deref().filter(|s| !s.is_empty()) {
            return n.to_string();
        }
        if !self.db.root.name.is_empty() && self.db.root.name != "Root" {
            return self.db.root.name.clone();
        }
        self.path
            .as_ref()
            .and_then(|p| p.file_stem())
            .map(|s| s.to_string_lossy().into_owned())
            .unwrap_or_else(|| "Vault".into())
    }

    /// KeePassXC-Browser compatible database hash: lowercase hex SHA-256 of the
    /// root group's 16-byte UUID.
    pub fn database_hash(&self) -> String {
        let mut hasher = Sha256::new();
        hasher.update(self.db.root.uuid.as_bytes());
        let digest = hasher.finalize();
        digest.iter().map(|b| format!("{b:02x}")).collect()
    }

    pub fn recycle_bin_uuid(&self) -> Option<Uuid> {
        if self.db.meta.recyclebin_enabled == Some(false) {
            return None;
        }
        self.db
            .meta
            .recyclebin_uuid
            .filter(|u| !u.is_nil())
            .or_else(|| find_group_by_name(&self.db.root, "Recycle Bin").map(|g| g.uuid))
    }

    fn ensure_recycle_bin(&mut self) -> Uuid {
        if let Some(u) = self.recycle_bin_uuid() {
            if find_group_mut(&mut self.db.root, u).is_some() {
                return u;
            }
        }
        let mut rb = Group::new("Recycle Bin");
        rb.icon_id = Some(43);
        let u = rb.uuid;
        self.db.root.groups.push(rb);
        self.db.meta.recyclebin_enabled = Some(true);
        self.db.meta.recyclebin_uuid = Some(u);
        u
    }

    // --------------------------------------------------------- group queries

    pub fn groups_tree(&self) -> GroupDto {
        let rb = self.recycle_bin_uuid();
        build_group_dto(&self.db.root, rb)
    }

    pub fn create_group(&mut self, parent_uuid: Option<&str>, name: &str) -> Result<GroupDto> {
        let trimmed = name.trim();
        if trimmed.is_empty() {
            bail!("Group name cannot be empty.");
        }
        let mut g = Group::new(trimmed);
        g.icon_id = Some(48);
        let new_uuid = g.uuid;
        if let Some(parent) = parent_uuid
            .and_then(|s| Uuid::parse_str(s).ok())
            .and_then(|u| find_group_mut(&mut self.db.root, u))
        {
            parent.groups.push(g);
        } else {
            self.db.root.groups.push(g);
        }
        self.dirty = true;
        let rb = self.recycle_bin_uuid();
        find_group(&self.db.root, new_uuid)
            .map(|grp| build_group_dto(grp, rb))
            .ok_or_else(|| anyhow!("failed to locate newly created group"))
    }

    pub fn rename_group(&mut self, uuid_str: &str, new_name: &str) -> Result<()> {
        let u = Uuid::parse_str(uuid_str).context("invalid group UUID")?;
        let trimmed = new_name.trim();
        if trimmed.is_empty() {
            bail!("Group name cannot be empty.");
        }
        let g = find_group_mut(&mut self.db.root, u).ok_or_else(|| anyhow!("group not found"))?;
        g.name = trimmed.to_string();
        g.times.set_last_modification(now_naive());
        self.dirty = true;
        Ok(())
    }

    pub fn delete_group(&mut self, uuid_str: &str) -> Result<()> {
        let u = Uuid::parse_str(uuid_str).context("invalid group UUID")?;
        if u == self.db.root.uuid {
            bail!("Cannot delete the root group.");
        }
        if Some(u) == self.recycle_bin_uuid() {
            let mut deleted_uuids = Vec::new();
            if let Some(rb) = find_group_mut(&mut self.db.root, u) {
                for e in rb.entries.drain(..) {
                    deleted_uuids.push(e.uuid);
                }
                for sub in rb.groups.drain(..) {
                    collect_all_uuids(&sub, &mut deleted_uuids);
                }
            }
            for du in deleted_uuids {
                record_deleted_uuid(&mut self.db, du);
            }
            self.dirty = true;
            return Ok(());
        }
        if let Some(removed) = remove_group_recursive(&mut self.db.root, u) {
            let mut deleted_uuids = Vec::new();
            collect_all_uuids(&removed, &mut deleted_uuids);
            for du in deleted_uuids {
                record_deleted_uuid(&mut self.db, du);
            }
            self.dirty = true;
            Ok(())
        } else {
            bail!("Group not found.")
        }
    }

    // --------------------------------------------------------- entry queries

    pub fn list_entries(&self) -> Vec<EntryDto> {
        let rb = self.recycle_bin_uuid();
        let mut out = Vec::new();
        collect_entries(&self.db.root, rb, false, &mut out);
        out
    }

    /// Turns Auto-Type on for every entry and group that has it off (not in
    /// the Recycle Bin). KeePassium's iOS AutoFill hides entries with it off,
    /// and browser-saved logins used to get it off. Changed entries and groups get a new
    /// modification time, or a sync merge with an older copy where it was off
    /// (KeePassium's on the phone) could keep that one. Returns how many changed.
    pub fn enable_autotype_everywhere(&mut self) -> usize {
        fn walk(g: &mut Group, rb: Option<Uuid>) -> usize {
            if Some(g.uuid) == rb {
                return 0;
            }
            let mut n = 0;
            if g.enable_autotype.as_deref().is_some_and(|v| v.eq_ignore_ascii_case("false")) {
                g.enable_autotype = None;
                g.times.set_last_modification(now_naive());
                n += 1;
            }
            for e in &mut g.entries {
                if let Some(a) = e.autotype.as_mut() {
                    if !a.enabled {
                        a.enabled = true;
                        e.times.set_last_modification(now_naive());
                        n += 1;
                    }
                }
            }
            for sub in &mut g.groups {
                n += walk(sub, rb);
            }
            n
        }
        let rb = self.recycle_bin_uuid();
        let n = walk(&mut self.db.root, rb);
        if n > 0 {
            self.dirty = true;
        }
        n
    }

    pub fn get_entry(&self, uuid_str: &str) -> Option<EntryDto> {
        let target = Uuid::parse_str(uuid_str).ok()?;
        let rb = self.recycle_bin_uuid();
        find_entry_with_group(&self.db.root, target, rb, false)
            .map(|(entry, group, in_rb)| build_entry_dto(entry, group, in_rb))
    }

    pub fn create_entry(&mut self, input: EntryInput) -> Result<EntryDto> {
        let mut entry = Entry::new();
        apply_entry_input(&mut entry, &input, false);
        let new_uuid = entry.uuid;
        if let Some(target_group) = input
            .group_uuid
            .as_deref()
            .and_then(|s| Uuid::parse_str(s).ok())
            .and_then(|u| find_group_mut(&mut self.db.root, u))
        {
            target_group.entries.push(entry);
        } else {
            self.db.root.entries.push(entry);
        }
        self.dirty = true;
        self.get_entry(&new_uuid.to_string())
            .ok_or_else(|| anyhow!("failed to read created entry"))
    }

    pub fn update_entry(&mut self, input: EntryInput) -> Result<EntryDto> {
        let uuid_str = input
            .uuid
            .as_deref()
            .ok_or_else(|| anyhow!("entry uuid is required"))?;
        let target_uuid = Uuid::parse_str(uuid_str).context("invalid entry uuid")?;

        if let Some(dest_group_str) = input.group_uuid.as_deref().filter(|s| !s.is_empty()) {
            if let Ok(dest_group_uuid) = Uuid::parse_str(dest_group_str) {
                let current_group = find_entry_parent_uuid(&self.db.root, target_uuid);
                if current_group != Some(dest_group_uuid)
                    && find_group(&self.db.root, dest_group_uuid).is_some()
                {
                    if let Some(mut moved) = remove_entry_recursive(&mut self.db.root, target_uuid) {
                        moved.times.set_location_changed(now_naive());
                        if let Some(g) = find_group_mut(&mut self.db.root, dest_group_uuid) {
                            g.entries.push(moved);
                        }
                    }
                }
            }
        }

        let entry = find_entry_mut(&mut self.db.root, target_uuid)
            .ok_or_else(|| anyhow!("entry not found"))?;
        apply_entry_input(entry, &input, true);
        self.dirty = true;
        self.get_entry(uuid_str)
            .ok_or_else(|| anyhow!("failed to read updated entry"))
    }

    pub fn delete_entry(&mut self, uuid_str: &str, permanent: bool) -> Result<()> {
        let target = Uuid::parse_str(uuid_str).context("invalid entry uuid")?;
        let rb = self.recycle_bin_uuid();
        let already_in_rb = rb
            .and_then(|r| find_group(&self.db.root, r))
            .is_some_and(|g| find_entry(g, target).is_some());

        let parent = find_entry_parent(&self.db.root, target);
        let Some(mut removed) = remove_entry_recursive(&mut self.db.root, target) else {
            bail!("Entry not found.");
        };

        if permanent || already_in_rb || self.db.meta.recyclebin_enabled == Some(false) {
            record_deleted_uuid(&mut self.db, removed.uuid);
        } else {
            let rb_uuid = self.ensure_recycle_bin();
            removed.times.set_location_changed(now_naive());
            if let Some(parent) = parent {
                removed.custom_data.items.insert(
                    PREVIOUS_PARENT_DATA_KEY.into(),
                    CustomDataItem {
                        value: Some(Value::Unprotected(parent.to_string())),
                        last_modification_time: Some(now_naive()),
                    },
                );
            }
            if let Some(rb_group) = find_group_mut(&mut self.db.root, rb_uuid) {
                rb_group.entries.push(removed);
            }
        }
        self.dirty = true;
        Ok(())
    }

    pub fn restore_entry(&mut self, uuid_str: &str) -> Result<()> {
        let target = Uuid::parse_str(uuid_str).context("invalid entry uuid")?;
        let Some(mut removed) = remove_entry_recursive(&mut self.db.root, target) else {
            bail!("Entry not found.");
        };
        removed.times.set_location_changed(now_naive());
        // Back to the group it came from, if that group still exists outside
        // the Recycle Bin; otherwise the top level.
        let rb = self.recycle_bin_uuid();
        let previous = removed
            .custom_data
            .items
            .remove(PREVIOUS_PARENT_DATA_KEY)
            .and_then(|item| item.value)
            .and_then(|v| Uuid::parse_str(&value_to_string(&v)).ok())
            .filter(|g| Some(*g) != rb)
            .filter(|g| !rb.and_then(|r| find_group(&self.db.root, r)).is_some_and(|bin| find_group(bin, *g).is_some()));
        match previous.and_then(|g| find_group_mut(&mut self.db.root, g)) {
            Some(group) => group.entries.push(removed),
            None => self.db.root.entries.push(removed),
        }
        self.dirty = true;
        Ok(())
    }

    pub fn restore_history(&mut self, uuid_str: &str, history_index: usize) -> Result<EntryDto> {
        let target = Uuid::parse_str(uuid_str).context("invalid entry uuid")?;
        let entry =
            find_entry_mut(&mut self.db.root, target).ok_or_else(|| anyhow!("entry not found"))?;
        let old: Entry = entry
            .history
            .as_ref()
            .and_then(|h| h.get_entries().get(history_index))
            .cloned()
            .ok_or_else(|| anyhow!("history snapshot not found"))?;
        entry.update_history();
        entry.fields = old.fields;
        entry.tags = old.tags;
        entry.autotype = old.autotype;
        entry.times.set_last_modification(now_naive());
        self.dirty = true;
        self.get_entry(uuid_str)
            .ok_or_else(|| anyhow!("failed to read restored entry"))
    }

    pub fn get_totp_for_entry(&self, uuid_str: &str) -> Option<TotpCode> {
        let target = Uuid::parse_str(uuid_str).ok()?;
        let entry = find_entry(&self.db.root, target)?;
        extract_totp_config(entry).map(|c| c.generate_now())
    }

    // --------------------------------------------------- browser matching

    pub fn find_by_url(&self, raw_url: &str) -> Vec<EntryDto> {
        let Ok(parsed) = Url::parse(raw_url) else {
            return Vec::new();
        };
        let Some(target_host) = parsed.host_str().map(|h| h.to_ascii_lowercase()) else {
            return Vec::new();
        };
        let target_base = base_domain(&target_host);

        let mut scored: Vec<(i32, EntryDto)> = Vec::new();
        for dto in self.list_entries() {
            if dto.in_recycle_bin || dto.expired {
                continue;
            }
            let mut candidate_urls = Vec::new();
            if !dto.url.trim().is_empty() {
                candidate_urls.push(dto.url.clone());
            }
            for cf in &dto.custom_fields {
                if cf.key.starts_with("KP2A_URL") || cf.key.eq_ignore_ascii_case("Additional URL") {
                    candidate_urls.push(cf.value.clone());
                }
            }
            let mut best = 0i32;
            for u in &candidate_urls {
                let score = url_match_score(&target_host, &target_base, parsed.path(), u);
                if score > best {
                    best = score;
                }
            }
            if best > 0 {
                scored.push((best, dto));
            }
        }
        scored.sort_by(|a, b| b.0.cmp(&a.0).then_with(|| a.1.title.cmp(&b.1.title)));
        scored.into_iter().map(|(_, e)| e).collect()
    }

    /// Entries that belong to the focused window, best first, each with its score.
    ///
    /// KeePass-style: an entry's Auto-Type window associations (`*` wildcards) are
    /// the strongest match; then the entry's website host, its title, or its
    /// site's name appearing as words in the window title. The app's own name at
    /// the end of the title ("… — Brave") is ignored, so an entry for the browser
    /// itself doesn't match every page.
    pub fn find_by_window(&self, window_title: &str, app_id: &str) -> Vec<(i32, EntryDto)> {
        let title = strip_app_suffix(window_title, app_id).to_lowercase();
        if title.trim().is_empty() {
            return Vec::new();
        }
        let mut associations = std::collections::HashMap::new();
        collect_window_associations(&self.db.root, self.recycle_bin_uuid(), &mut associations);

        let mut scored: Vec<(i32, EntryDto)> = Vec::new();
        for dto in self.list_entries() {
            if dto.in_recycle_bin || dto.expired || !dto.autotype_enabled {
                continue;
            }
            let mut best = 0;
            if associations.get(&dto.uuid).is_some_and(|patterns: &Vec<String>| {
                patterns.iter().any(|p| wildcard_match(&p.to_lowercase(), &window_title.to_lowercase()))
            }) {
                best = 100;
            }
            if best == 0 {
                if let Some(host) = entry_host(&dto.url) {
                    if contains_words(&title, &host) {
                        best = 80;
                    }
                }
            }
            if best == 0 {
                let entry_title = dto.title.trim().to_lowercase();
                if entry_title.chars().count() >= 3 && contains_words(&title, &entry_title) {
                    best = 60;
                }
            }
            if best == 0 {
                if let Some(host) = entry_host(&dto.url) {
                    let name = base_domain(&host).split('.').next().unwrap_or_default().to_string();
                    if name.chars().count() >= 3 && contains_words(&title, &name) {
                        best = 40;
                    }
                }
            }
            if best > 0 {
                scored.push((best, dto));
            }
        }
        scored.sort_by(|a, b| b.0.cmp(&a.0).then_with(|| a.1.title.cmp(&b.1.title)));
        scored
    }

    pub fn search(&self, query: &str) -> Vec<EntryDto> {
        let q = query.trim().to_ascii_lowercase();
        let mut all: Vec<EntryDto> = self
            .list_entries()
            .into_iter()
            .filter(|e| !e.in_recycle_bin)
            .collect();
        if q.is_empty() {
            all.sort_by(|a, b| b.favorite.cmp(&a.favorite).then_with(|| a.title.cmp(&b.title)));
            return all;
        }
        let tokens: Vec<&str> = q.split_whitespace().collect();
        all.retain(|e| {
            let hay = format!(
                "{} {} {} {} {}",
                e.title,
                e.username,
                e.url,
                e.notes,
                e.tags.join(" ")
            )
            .to_ascii_lowercase();
            tokens.iter().all(|t| hay.contains(t))
        });
        all.sort_by(|a, b| {
            let a_exact = a.title.to_ascii_lowercase().starts_with(&q);
            let b_exact = b.title.to_ascii_lowercase().starts_with(&q);
            b_exact
                .cmp(&a_exact)
                .then_with(|| b.favorite.cmp(&a.favorite))
                .then_with(|| a.title.cmp(&b.title))
        });
        all
    }

    // --------------------------------------------------- browser associations

    pub fn list_browser_associations(&self) -> Vec<BrowserAssociation> {
        let mut assocs = Vec::new();
        if let Some(item) = self.db.root.custom_data.items.get(BROWSER_ASSOC_DATA_KEY) {
            if let Some(val) = item.value.as_ref() {
                let raw = value_to_string(val);
                if let Ok(v) = serde_json::from_str::<Vec<BrowserAssociation>>(&raw) {
                    assocs.extend(v);
                }
            }
        }
        if let Some(grp) = find_group_by_name(&self.db.root, KEEPASSXC_SETTINGS_GROUP) {
            for e in &grp.entries {
                for (k, v) in &e.fields {
                    if let Some(id) = k.strip_prefix("KPH: ") {
                        let key = value_to_string(v);
                        if !assocs.iter().any(|a| a.id == id && a.key == key) {
                            assocs.push(BrowserAssociation {
                                id: id.to_string(),
                                key,
                                created_at: String::new(),
                            });
                        }
                    }
                }
            }
        }
        assocs
    }

    pub fn verify_browser_association(&self, id: &str, key: &str) -> bool {
        self.list_browser_associations()
            .iter()
            .any(|a| a.id == id && a.key == key)
    }

    pub fn add_browser_association(&mut self, id: &str, key: &str) -> Result<BrowserAssociation> {
        let mut assocs = self.list_browser_associations();
        assocs.retain(|a| a.id != id);
        let assoc = BrowserAssociation {
            id: id.to_string(),
            key: key.to_string(),
            created_at: chrono::Utc::now().to_rfc3339(),
        };
        assocs.push(assoc.clone());
        let json = serde_json::to_string(&assocs)?;
        self.db.root.custom_data.items.insert(
            BROWSER_ASSOC_DATA_KEY.into(),
            CustomDataItem {
                value: Some(Value::Unprotected(json)),
                last_modification_time: Some(now_naive()),
            },
        );
        self.dirty = true;
        Ok(assoc)
    }

    pub fn remove_browser_association(&mut self, id: &str) -> Result<()> {
        let mut assocs = self.list_browser_associations();
        assocs.retain(|a| a.id != id);
        let json = serde_json::to_string(&assocs)?;
        self.db.root.custom_data.items.insert(
            BROWSER_ASSOC_DATA_KEY.into(),
            CustomDataItem {
                value: Some(Value::Unprotected(json)),
                last_modification_time: Some(now_naive()),
            },
        );
        self.dirty = true;
        Ok(())
    }

    // --------------------------------------------------- KDBX entry-level merge

    /// Merge another decrypted `Database` (e.g., downloaded from cloud sync) into
    /// this vault by UUID + `LastModificationTime`, respecting deleted-object
    /// tombstones and preserving superseded entry versions in History.
    pub fn merge_from(&mut self, remote: &Database) -> MergeSummary {
        let mut summary = MergeSummary::default();

        // 1. Collect deleted object timestamps from both databases.
        let mut deleted_map: HashMap<Uuid, NaiveDateTime> = HashMap::new();
        for d in &self.db.deleted_objects.objects {
            deleted_map.insert(d.uuid, d.deletion_time);
        }
        for d in &remote.deleted_objects.objects {
            deleted_map
                .entry(d.uuid)
                .and_modify(|existing| {
                    if d.deletion_time > *existing {
                        *existing = d.deletion_time;
                    }
                })
                .or_insert(d.deletion_time);
        }

        let local_deleted_set: HashSet<Uuid> =
            self.db.deleted_objects.objects.iter().map(|d| d.uuid).collect();
        for d in &remote.deleted_objects.objects {
            if !local_deleted_set.contains(&d.uuid) {
                self.db.deleted_objects.objects.push(d.clone());
                summary.changed = true;
            }
        }

        // 2. Ensure remote groups exist locally (by UUID) unless deleted more recently.
        let mut remote_groups: Vec<(Option<Uuid>, Group)> = Vec::new();
        collect_remote_groups(&remote.root, None, &mut remote_groups);
        for (parent_uuid, rg) in remote_groups {
            if rg.uuid == remote.root.uuid {
                continue;
            }
            if is_deleted_after(&deleted_map, rg.uuid, rg.times.get_last_modification().copied()) {
                continue;
            }
            if let Some(lg) = find_group_mut(&mut self.db.root, rg.uuid) {
                if rg.times.get_last_modification() > lg.times.get_last_modification() {
                    lg.name = rg.name.clone();
                    lg.notes = rg.notes.clone();
                    lg.icon_id = rg.icon_id;
                    if let Some(t) = rg.times.get_last_modification() {
                        lg.times.set_last_modification(*t);
                    }
                    summary.changed = true;
                }
            } else {
                let mut shallow = rg.clone();
                shallow.groups.clear();
                shallow.entries.clear();
                if let Some(target_parent) = parent_uuid
                    .and_then(|pu| find_group_mut(&mut self.db.root, pu))
                {
                    target_parent.groups.push(shallow);
                } else {
                    self.db.root.groups.push(shallow);
                }
                summary.added_groups += 1;
                summary.changed = true;
            }
        }

        // 3. Merge entries by UUID + LastModificationTime.
        let mut remote_entries: Vec<(Uuid, Entry)> = Vec::new();
        collect_remote_entries(&remote.root, &mut remote_entries);
        for (remote_group_uuid, re) in remote_entries {
            if is_deleted_after(&deleted_map, re.uuid, re.times.get_last_modification().copied()) {
                continue;
            }
            if let Some(le) = find_entry_mut(&mut self.db.root, re.uuid) {
                let l_mod = le.times.get_last_modification().copied();
                let r_mod = re.times.get_last_modification().copied();
                let l_loc = le.times.get_location_changed().copied();
                let r_loc = re.times.get_location_changed().copied();
                if r_mod > l_mod {
                    le.update_history();
                    let mut merged_history = le.history.clone().unwrap_or_default();
                    if let Some(rh) = &re.history {
                        merge_histories(&mut merged_history, rh);
                    }
                    *le = re.clone();
                    le.history = Some(merged_history);
                    summary.updated_entries += 1;
                    summary.changed = true;
                } else if l_mod > r_mod {
                    let mut merged_history = le.history.clone().unwrap_or_default();
                    if !history_contains_mod(&merged_history, r_mod) {
                        merged_history.add_entry(re.clone());
                    }
                    if let Some(rh) = &re.history {
                        merge_histories(&mut merged_history, rh);
                    }
                    le.history = Some(merged_history);
                }
                // Propagate newer group moves across devices.
                if r_loc > l_loc {
                    let cur_parent = find_entry_parent_uuid(&self.db.root, re.uuid);
                    let target_parent = if remote_group_uuid == remote.root.uuid {
                        self.db.root.uuid
                    } else {
                        remote_group_uuid
                    };
                    if cur_parent != Some(target_parent)
                        && (target_parent == self.db.root.uuid
                            || find_group(&self.db.root, target_parent).is_some())
                    {
                        if let Some(mut moved) = remove_entry_recursive(&mut self.db.root, re.uuid) {
                            if let Some(t) = r_loc {
                                moved.times.set_location_changed(t);
                            }
                            if target_parent == self.db.root.uuid {
                                self.db.root.entries.push(moved);
                            } else if let Some(g) = find_group_mut(&mut self.db.root, target_parent)
                            {
                                g.entries.push(moved);
                            }
                            summary.changed = true;
                        }
                    }
                }
            } else {
                if remote_group_uuid != remote.root.uuid {
                    if let Some(g) = find_group_mut(&mut self.db.root, remote_group_uuid) {
                        g.entries.push(re);
                    } else {
                        self.db.root.entries.push(re);
                    }
                } else {
                    self.db.root.entries.push(re);
                }
                summary.added_entries += 1;
                summary.changed = true;
            }
        }

        // 4. Apply remote deletions to local entries not modified after deletion.
        let mut to_remove = Vec::new();
        collect_local_deleted_uuids(&self.db.root, &deleted_map, &mut to_remove);
        for u in to_remove {
            if remove_entry_recursive(&mut self.db.root, u).is_some() {
                summary.deleted_entries += 1;
                summary.changed = true;
            }
        }

        // 5. Merge browser associations from root custom_data.
        if let Some(remote_item) = remote.root.custom_data.items.get(BROWSER_ASSOC_DATA_KEY) {
            if let Some(val) = remote_item.value.as_ref() {
                let raw = value_to_string(val);
                if let Ok(remote_assocs) = serde_json::from_str::<Vec<BrowserAssociation>>(&raw) {
                    let mut local_assocs = self.list_browser_associations();
                    let mut added = false;
                    for ra in remote_assocs {
                        if !local_assocs.iter().any(|a| a.id == ra.id && a.key == ra.key) {
                            local_assocs.push(ra);
                            added = true;
                        }
                    }
                    if added {
                        if let Ok(json) = serde_json::to_string(&local_assocs) {
                            self.db.root.custom_data.items.insert(
                                BROWSER_ASSOC_DATA_KEY.into(),
                                CustomDataItem {
                                    value: Some(Value::Unprotected(json)),
                                    last_modification_time: Some(now_naive()),
                                },
                            );
                            summary.changed = true;
                        }
                    }
                }
            }
        }

        if summary.changed {
            self.dirty = true;
        }
        summary
    }

    /// Build a rich realistic sample vault for `--sample` / `--screenshot` preview.
    pub fn sample() -> Self {
        let mut db = Database::new(DatabaseConfig::default());
        db.root.name = "Personal Vault".into();
        db.meta.database_name = Some("Personal Vault".into());
        db.meta.recyclebin_enabled = Some(true);

        let mut g_net = Group::new("Internet");
        g_net.icon_id = Some(1);
        let mut g_dev = Group::new("Developer");
        g_dev.icon_id = Some(30);
        let mut g_mail = Group::new("Email");
        g_mail.icon_id = Some(19);
        let mut g_bank = Group::new("Finance");
        g_bank.icon_id = Some(37);
        let mut g_rb = Group::new("Recycle Bin");
        g_rb.icon_id = Some(43);
        let rb_uuid = g_rb.uuid;
        db.meta.recyclebin_uuid = Some(rb_uuid);

        let make = |title: &str,
                    user: &str,
                    pw: &str,
                    url: &str,
                    notes: &str,
                    otp: Option<&str>,
                    tags: &[&str],
                    icon: usize| {
            let mut e = Entry::new();
            e.icon_id = Some(icon);
            e.fields.insert("Title".into(), Value::Unprotected(title.into()));
            e.fields.insert("UserName".into(), Value::Unprotected(user.into()));
            e.fields.insert("Password".into(), Value::Protected(pw.as_bytes().into()));
            e.fields.insert("URL".into(), Value::Unprotected(url.into()));
            e.fields.insert("Notes".into(), Value::Unprotected(notes.into()));
            if let Some(o) = otp {
                e.fields.insert("otp".into(), Value::Protected(o.as_bytes().into()));
            }
            e.tags = tags.iter().map(|s| (*s).to_string()).collect();
            e.autotype = Some(AutoType {
                enabled: true,
                sequence: Some("{USERNAME}{TAB}{PASSWORD}{ENTER}".into()),
                associations: vec![AutoTypeAssociation {
                    window: Some(format!("*{title}*")),
                    sequence: None,
                }],
            });
            e
        };

        let mut gh = make(
            "GitHub",
            "benwbooth",
            "OldPass#2025!x9Q2",
            "https://github.com/login",
            "Primary developer account. Hardware security keys registered as backup.",
            Some("otpauth://totp/GitHub:benwbooth?secret=JBSWY3DPEHPK3PXP&issuer=GitHub"),
            &["favorite", "dev", "2fa"],
            30,
        );
        gh.update_history();
        gh.fields.insert(
            "Password".into(),
            Value::Protected("K9#mP2vX!qL8nR4$tW7z".as_bytes().into()),
        );
        gh.times.set_last_modification(now_naive());
        g_dev.entries.push(gh);
        g_dev.entries.push(make(
            "Cloudflare",
            "ben@booth.dev",
            "V4@rT8kN!wY2bM6#cJ9p",
            "https://dash.cloudflare.com",
            "DNS & R2 bucket management for personal projects.",
            Some("otpauth://totp/Cloudflare:ben@booth.dev?secret=GEZDGNBVGY3TQOJQ&issuer=Cloudflare"),
            &["dev", "cloud", "2fa"],
            1,
        ));
        g_dev.entries.push(make(
            "Tailscale",
            "ben@booth.dev",
            "Acorn-Cedar-Harbor742-Lantern-Moss-Quartz",
            "https://login.tailscale.com",
            "Mesh VPN tailnet admin console.",
            None,
            &["dev", "infra"],
            3,
        ));
        g_mail.entries.push(make(
            "Fastmail",
            "ben@fastmail.com",
            "Z7!pQ3xF#nL9mD2@kV5w",
            "https://app.fastmail.com",
            "Main personal email + CalDAV/CardDAV app password for Almanac.",
            Some("otpauth://totp/Fastmail:ben@fastmail.com?secret=MFRGGZDFMZTWQ2LK&issuer=Fastmail"),
            &["favorite", "email", "2fa"],
            19,
        ));
        g_bank.entries.push(make(
            "Vanguard",
            "ben_invest",
            "H6$jK9mN2#pR5vT8!wX3",
            "https://investor.vanguard.com",
            "Retirement & brokerage accounts.",
            None,
            &["favorite", "finance"],
            37,
        ));
        g_net.entries.push(make(
            "NixOS Discourse",
            "benwbooth",
            "R2#tY5uI8!oP3aS6$dF9",
            "https://discourse.nixos.org",
            "Community forum login.",
            None,
            &["linux"],
            1,
        ));
        g_net.entries.push(make(
            "Home Router (OPNsense)",
            "root",
            "B8@nM4qW!eR7tY2#uI5o",
            "https://192.168.1.1",
            "Primary gateway & WireGuard endpoint.",
            None,
            &["home", "network"],
            3,
        ));

        db.root.groups.push(g_dev);
        db.root.groups.push(g_mail);
        db.root.groups.push(g_bank);
        db.root.groups.push(g_net);
        db.root.groups.push(g_rb);

        Self {
            path: None,
            db,
            creds: None,
            dirty: false,
            sample_mode: true,
        }
    }
}

// ------------------------------------------------------------------ helpers

fn now_naive() -> NaiveDateTime {
    use chrono::Timelike;
    // KDBX stores timestamps at 1-second resolution; truncate nanoseconds so
    // in-memory timestamps always compare identically after save/reload.
    let dt = chrono::Utc::now().naive_utc();
    dt.with_nanosecond(0).unwrap_or(dt)
}

fn value_to_string(v: &Value) -> String {
    match v {
        Value::Unprotected(s) => s.clone(),
        Value::Protected(sec) => String::from_utf8_lossy(sec.unsecure()).into_owned(),
        Value::Bytes(b) => base64::Engine::encode(&base64::engine::general_purpose::STANDARD, b),
    }
}

fn entry_field(e: &Entry, key: &str) -> String {
    e.fields.get(key).map(value_to_string).unwrap_or_default()
}

fn extract_totp_config(e: &Entry) -> Option<TotpConfig> {
    if let Some(otp) = e.fields.get("otp").map(value_to_string) {
        if !otp.trim().is_empty() {
            if let Ok(cfg) = TotpConfig::parse_uri(&otp) {
                return Some(cfg);
            }
        }
    }
    if let Some(seed) = e.fields.get("TOTP Seed").map(value_to_string) {
        if !seed.trim().is_empty() {
            let settings = e.fields.get("TOTP Settings").map(value_to_string);
            if let Ok(cfg) = TotpConfig::parse_keepassxc_legacy(&seed, settings.as_deref()) {
                return Some(cfg);
            }
        }
    }
    None
}

fn format_naive(dt: Option<&NaiveDateTime>) -> String {
    dt.map(|t| t.format("%Y-%m-%d %H:%M UTC").to_string())
        .unwrap_or_default()
}

fn build_group_dto(g: &Group, rb: Option<Uuid>) -> GroupDto {
    let children: Vec<GroupDto> = g.groups.iter().map(|sub| build_group_dto(sub, rb)).collect();
    GroupDto {
        uuid: g.uuid.to_string(),
        name: g.name.clone(),
        icon_id: g.icon_id.unwrap_or(48),
        is_recycle_bin: Some(g.uuid) == rb,
        entry_count: g.entries.len(),
        children,
    }
}

fn history_fields(entry: &Entry) -> Vec<CustomFieldDto> {
    let mut fields: Vec<_> = entry.fields.iter().map(|(key, value)| CustomFieldDto {
        key: key.clone(), value: value_to_string(value),
        protected: matches!(value, Value::Protected(_) | Value::Bytes(_))
            || matches!(key.as_str(), "Password" | "otp" | "TOTP Seed"),
    }).collect();
    fields.sort_by_key(|field| {
        let rank = ["Title", "UserName", "Password", "URL", "Notes"].iter()
            .position(|key| *key == field.key).unwrap_or(5);
        (rank, field.key.clone())
    });
    fields
}

fn history_metadata(entry: &Entry) -> Vec<CustomFieldDto> {
    let mut fields = Vec::new();
    let mut add = |key: String, value: String, protected: bool| {
        fields.push(CustomFieldDto { key, value, protected });
    };
    add("UUID".into(), entry.uuid.to_string(), false);
    add("Tags".into(), entry.tags.join(", "), false);
    add("Expires".into(), entry.times.expires.to_string(), false);
    add("Usage count".into(), entry.times.usage_count.to_string(), false);
    let mut times: Vec<_> = entry.times.times.iter().collect();
    times.sort_by_key(|(key, _)| *key);
    for (key, time) in times { add(key.clone(), format_naive(Some(time)), false); }
    if let Some(auto) = &entry.autotype {
        add("Auto-Type enabled".into(), auto.enabled.to_string(), false);
        add("Auto-Type sequence".into(), auto.sequence.clone().unwrap_or_default(), false);
        for (index, assoc) in auto.associations.iter().enumerate() {
            add(format!("Auto-Type window {}", index + 1), assoc.window.clone().unwrap_or_default(), false);
            add(format!("Auto-Type window {} sequence", index + 1), assoc.sequence.clone().unwrap_or_default(), false);
        }
    }
    if let Some(icon) = entry.icon_id { add("Icon".into(), icon.to_string(), false); }
    if let Some(icon) = entry.custom_icon_uuid { add("Custom icon UUID".into(), icon.to_string(), false); }
    if let Some(url) = &entry.override_url { add("Override URL".into(), url.clone(), false); }
    if let Some(color) = &entry.foreground_color { add("Foreground color".into(), color.to_string(), false); }
    if let Some(color) = &entry.background_color { add("Background color".into(), color.to_string(), false); }
    if let Some(check) = entry.quality_check { add("Quality check".into(), check.to_string(), false); }
    let mut custom: Vec<_> = entry.custom_data.items.iter().collect();
    custom.sort_by_key(|(key, _)| *key);
    for (key, item) in custom {
        if let Some(value) = &item.value { add(format!("Plugin data: {key}"), value_to_string(value), true); }
        if let Some(time) = item.last_modification_time { add(format!("Plugin data modified: {key}"), format_naive(Some(&time)), false); }
    }
    fields
}

fn build_entry_dto(e: &Entry, g: &Group, in_rb: bool) -> EntryDto {
    let title = entry_field(e, "Title");
    let username = entry_field(e, "UserName");
    let password = entry_field(e, "Password");
    let url = entry_field(e, "URL");
    let notes = entry_field(e, "Notes");
    let totp_uri = e
        .fields
        .get("otp")
        .map(value_to_string)
        .or_else(|| e.fields.get("TOTP Seed").map(value_to_string))
        .unwrap_or_default();
    let totp_cfg = extract_totp_config(e);
    let totp = totp_cfg.as_ref().map(|c| c.generate_now());
    let has_totp = totp_cfg.is_some();

    let mut custom_fields: Vec<CustomFieldDto> = e
        .fields
        .iter()
        .filter(|(k, _)| !STANDARD_FIELDS.contains(&k.as_str()))
        .map(|(k, v)| CustomFieldDto {
            key: k.clone(),
            value: value_to_string(v),
            protected: matches!(v, Value::Protected(_)),
        })
        .collect();
    custom_fields.sort_by(|a, b| a.key.cmp(&b.key));

    let favorite = e.tags.iter().any(|t| t.eq_ignore_ascii_case("favorite"));
    let autotype_enabled = e.autotype.as_ref().map(|a| a.enabled).unwrap_or(true);
    let autotype_sequence = e
        .autotype
        .as_ref()
        .and_then(|a| a.sequence.clone())
        .unwrap_or_default();

    let expires = e.times.expires;
    let expiry_dt = e.times.get_expiry().copied();
    let expired = expires && expiry_dt.is_some_and(|t| t < now_naive());

    let history = e
        .history
        .as_ref()
        .map(|h| {
            h.get_entries()
                .iter()
                .enumerate()
                .map(|(i, he)| HistoryItemDto {
                    index: i,
                    modified: format_naive(he.times.get_last_modification()),
                    title: entry_field(he, "Title"),
                    username: entry_field(he, "UserName"),
                    password: entry_field(he, "Password"),
                    url: entry_field(he, "URL"),
                    fields: history_fields(he),
                    metadata: history_metadata(he),
                })
                .collect()
        })
        .unwrap_or_default();

    let password_strength = crate::generator::evaluate_strength(&password);

    EntryDto {
        uuid: e.uuid.to_string(),
        group_uuid: g.uuid.to_string(),
        group_name: g.name.clone(),
        title,
        username,
        password,
        url,
        notes,
        tags: e.tags.clone(),
        icon_id: e.icon_id.unwrap_or(0),
        favorite,
        has_totp,
        totp_uri,
        totp,
        autotype_enabled,
        autotype_sequence,
        auto_submit: e
            .custom_data
            .items
            .get(AUTO_SUBMIT_DATA_KEY)
            .and_then(|i| i.value.as_ref())
            .is_some_and(|v| value_to_string(v) == "true"),
        custom_fields,
        created: format_naive(e.times.get_creation()),
        modified: format_naive(e.times.get_last_modification()),
        expires,
        expiry: format_naive(expiry_dt.as_ref()),
        expired,
        in_recycle_bin: in_rb,
        password_strength,
        history,
    }
}

fn apply_entry_input(entry: &mut Entry, input: &EntryInput, record_history: bool) {
    if record_history {
        entry.update_history();
    }
    entry
        .fields
        .insert("Title".into(), Value::Unprotected(input.title.clone()));
    entry
        .fields
        .insert("UserName".into(), Value::Unprotected(input.username.clone()));
    entry.fields.insert(
        "Password".into(),
        Value::Protected(input.password.as_bytes().into()),
    );
    entry
        .fields
        .insert("URL".into(), Value::Unprotected(input.url.clone()));
    entry
        .fields
        .insert("Notes".into(), Value::Unprotected(input.notes.clone()));

    if input.totp_uri.trim().is_empty() {
        entry.fields.remove("otp");
    } else {
        entry.fields.insert(
            "otp".into(),
            Value::Protected(input.totp_uri.trim().as_bytes().into()),
        );
    }

    entry
        .fields
        .retain(|k, _| STANDARD_FIELDS.contains(&k.as_str()));
    for cf in &input.custom_fields {
        let k = cf.key.trim();
        if k.is_empty() || STANDARD_FIELDS.contains(&k) {
            continue;
        }
        let val = if cf.protected {
            Value::Protected(cf.value.as_bytes().into())
        } else {
            Value::Unprotected(cf.value.clone())
        };
        entry.fields.insert(k.to_string(), val);
    }

    let mut tags: Vec<String> = input
        .tags
        .iter()
        .map(|t| t.trim().to_string())
        .filter(|t| !t.is_empty())
        .collect();
    let has_fav = tags.iter().any(|t| t.eq_ignore_ascii_case("favorite"));
    if input.favorite && !has_fav {
        tags.push("favorite".into());
    } else if !input.favorite && has_fav {
        tags.retain(|t| !t.eq_ignore_ascii_case("favorite"));
    }
    entry.tags = tags;

    if let Some(icon) = input.icon_id {
        entry.icon_id = Some(icon);
    }

    let seq = input.autotype_sequence.trim();
    let existing_assocs = entry
        .autotype
        .as_ref()
        .map(|a| a.associations.clone())
        .unwrap_or_default();
    entry.autotype = Some(AutoType {
        enabled: input.autotype_enabled,
        sequence: if seq.is_empty() {
            None
        } else {
            Some(seq.to_string())
        },
        associations: existing_assocs,
    });

    match input.auto_submit {
        Some(true) => {
            entry.custom_data.items.insert(
                AUTO_SUBMIT_DATA_KEY.into(),
                CustomDataItem {
                    value: Some(Value::Unprotected("true".into())),
                    last_modification_time: Some(now_naive()),
                },
            );
        }
        Some(false) => {
            entry.custom_data.items.remove(AUTO_SUBMIT_DATA_KEY);
        }
        None => {}
    }

    entry.times.set_last_modification(now_naive());
    entry.times.set_last_access(now_naive());
}

fn collect_entries(g: &Group, rb: Option<Uuid>, in_rb: bool, out: &mut Vec<EntryDto>) {
    let here_rb = in_rb || Some(g.uuid) == rb;
    for e in &g.entries {
        out.push(build_entry_dto(e, g, here_rb));
    }
    for sub in &g.groups {
        collect_entries(sub, rb, here_rb, out);
    }
}

fn find_group(g: &Group, uuid: Uuid) -> Option<&Group> {
    if g.uuid == uuid {
        return Some(g);
    }
    for sub in &g.groups {
        if let Some(found) = find_group(sub, uuid) {
            return Some(found);
        }
    }
    None
}

fn find_group_mut(g: &mut Group, uuid: Uuid) -> Option<&mut Group> {
    if g.uuid == uuid {
        return Some(g);
    }
    for sub in &mut g.groups {
        if let Some(found) = find_group_mut(sub, uuid) {
            return Some(found);
        }
    }
    None
}

fn find_group_by_name<'a>(g: &'a Group, name: &str) -> Option<&'a Group> {
    if g.name == name {
        return Some(g);
    }
    for sub in &g.groups {
        if let Some(found) = find_group_by_name(sub, name) {
            return Some(found);
        }
    }
    None
}

fn find_entry(g: &Group, uuid: Uuid) -> Option<&Entry> {
    if let Some(e) = g.entries.iter().find(|e| e.uuid == uuid) {
        return Some(e);
    }
    for sub in &g.groups {
        if let Some(found) = find_entry(sub, uuid) {
            return Some(found);
        }
    }
    None
}

fn find_entry_mut(g: &mut Group, uuid: Uuid) -> Option<&mut Entry> {
    if let Some(e) = g.entries.iter_mut().find(|e| e.uuid == uuid) {
        return Some(e);
    }
    for sub in &mut g.groups {
        if let Some(found) = find_entry_mut(sub, uuid) {
            return Some(found);
        }
    }
    None
}

fn find_entry_with_group<'a>(
    g: &'a Group,
    uuid: Uuid,
    rb: Option<Uuid>,
    in_rb: bool,
) -> Option<(&'a Entry, &'a Group, bool)> {
    let here_rb = in_rb || Some(g.uuid) == rb;
    if let Some(e) = g.entries.iter().find(|e| e.uuid == uuid) {
        return Some((e, g, here_rb));
    }
    for sub in &g.groups {
        if let Some(found) = find_entry_with_group(sub, uuid, rb, here_rb) {
            return Some(found);
        }
    }
    None
}

fn find_entry_parent_uuid(g: &Group, uuid: Uuid) -> Option<Uuid> {
    if g.entries.iter().any(|e| e.uuid == uuid) {
        return Some(g.uuid);
    }
    for sub in &g.groups {
        if let Some(p) = find_entry_parent_uuid(sub, uuid) {
            return Some(p);
        }
    }
    None
}

/// Numbers every save in the order its contents were taken (always while the
/// vault is held), so a slow background write never lands over a newer one.
static SAVE_SEQ: AtomicU64 = AtomicU64::new(0);
static WRITTEN: std::sync::Mutex<Vec<(PathBuf, u64)>> = std::sync::Mutex::new(Vec::new());

fn write_in_order(path: &Path, seq: u64, buf: &[u8]) -> Result<()> {
    let mut written = WRITTEN.lock().unwrap_or_else(|e| e.into_inner());
    let last = written.iter_mut().find(|(p, _)| p == path);
    if last.as_ref().is_some_and(|(_, s)| *s > seq) {
        return Ok(()); // a newer save of this vault is already on disk
    }
    crate::security::write_atomic_private(path, buf)?;
    match last {
        Some((_, s)) => *s = seq,
        None => written.push((path.to_path_buf(), seq)),
    }
    Ok(())
}

/// See [`Vault::take_pending_save`].
pub struct PendingSave {
    path: PathBuf,
    db: Database,
    creds: VaultCredentials,
    seq: u64,
}

impl PendingSave {
    pub fn write(self) -> Result<()> {
        let key = self.creds.build_database_key()?;
        let mut buf = Vec::new();
        self.db
            .save(&mut buf, key)
            .map_err(|e| anyhow!("encrypt vault: {e}"))?;
        write_in_order(&self.path, self.seq, &buf)
    }
}

fn find_entry_parent(g: &Group, uuid: Uuid) -> Option<Uuid> {
    if g.entries.iter().any(|e| e.uuid == uuid) {
        return Some(g.uuid);
    }
    g.groups.iter().find_map(|sub| find_entry_parent(sub, uuid))
}

fn remove_entry_recursive(g: &mut Group, uuid: Uuid) -> Option<Entry> {
    if let Some(idx) = g.entries.iter().position(|e| e.uuid == uuid) {
        return Some(g.entries.remove(idx));
    }
    for sub in &mut g.groups {
        if let Some(e) = remove_entry_recursive(sub, uuid) {
            return Some(e);
        }
    }
    None
}

fn remove_group_recursive(g: &mut Group, uuid: Uuid) -> Option<Group> {
    if let Some(idx) = g.groups.iter().position(|sub| sub.uuid == uuid) {
        return Some(g.groups.remove(idx));
    }
    for sub in &mut g.groups {
        if let Some(found) = remove_group_recursive(sub, uuid) {
            return Some(found);
        }
    }
    None
}

fn collect_all_uuids(g: &Group, out: &mut Vec<Uuid>) {
    out.push(g.uuid);
    for e in &g.entries {
        out.push(e.uuid);
    }
    for sub in &g.groups {
        collect_all_uuids(sub, out);
    }
}

fn record_deleted_uuid(db: &mut Database, uuid: Uuid) {
    db.deleted_objects.objects.push(keepass::db::DeletedObject {
        uuid,
        deletion_time: now_naive(),
    });
}

fn collect_remote_groups(g: &Group, parent: Option<Uuid>, out: &mut Vec<(Option<Uuid>, Group)>) {
    out.push((parent, g.clone()));
    for sub in &g.groups {
        collect_remote_groups(sub, Some(g.uuid), out);
    }
}

fn collect_remote_entries(g: &Group, out: &mut Vec<(Uuid, Entry)>) {
    for e in &g.entries {
        out.push((g.uuid, e.clone()));
    }
    for sub in &g.groups {
        collect_remote_entries(sub, out);
    }
}

fn is_deleted_after(
    deleted: &HashMap<Uuid, NaiveDateTime>,
    uuid: Uuid,
    modified: Option<NaiveDateTime>,
) -> bool {
    let Some(del_time) = deleted.get(&uuid) else {
        return false;
    };
    match modified {
        Some(m) => *del_time >= m,
        None => true,
    }
}

fn collect_local_deleted_uuids(
    g: &Group,
    deleted: &HashMap<Uuid, NaiveDateTime>,
    out: &mut Vec<Uuid>,
) {
    for e in &g.entries {
        if is_deleted_after(deleted, e.uuid, e.times.get_last_modification().copied()) {
            out.push(e.uuid);
        }
    }
    for sub in &g.groups {
        collect_local_deleted_uuids(sub, deleted, out);
    }
}

fn history_contains_mod(h: &History, ts: Option<NaiveDateTime>) -> bool {
    let Some(t) = ts else { return false };
    h.get_entries()
        .iter()
        .any(|e| e.times.get_last_modification().copied() == Some(t))
}

fn merge_histories(dst: &mut History, src: &History) {
    for e in src.get_entries() {
        let ts = e.times.get_last_modification().copied();
        if !history_contains_mod(dst, ts) {
            dst.add_entry(e.clone());
        }
    }
}

fn base_domain(host: &str) -> String {
    let parts: Vec<&str> = host.split('.').collect();
    if parts.len() >= 2 {
        format!("{}.{}", parts[parts.len() - 2], parts[parts.len() - 1])
    } else {
        host.to_string()
    }
}

/// Auto-Type window patterns per entry uuid (recycle bin left out).
fn collect_window_associations(
    g: &Group,
    rb: Option<Uuid>,
    out: &mut std::collections::HashMap<String, Vec<String>>,
) {
    if Some(g.uuid) == rb {
        return;
    }
    for e in &g.entries {
        let patterns: Vec<String> = e
            .autotype
            .iter()
            .flat_map(|a| a.associations.iter())
            .filter_map(|a| a.window.clone())
            .filter(|w| !w.trim().is_empty())
            .collect();
        if !patterns.is_empty() {
            out.insert(e.uuid.to_string(), patterns);
        }
    }
    for sub in &g.groups {
        collect_window_associations(sub, rb, out);
    }
}

/// KeePass window pattern: `*` matches anything, the rest literally (callers lowercase).
fn wildcard_match(pattern: &str, text: &str) -> bool {
    let parts: Vec<&str> = pattern.split('*').collect();
    if parts.len() == 1 {
        return pattern == text;
    }
    let mut rest = text;
    for (i, part) in parts.iter().enumerate() {
        if part.is_empty() {
            continue;
        }
        if i == 0 {
            match rest.strip_prefix(part) {
                Some(r) => rest = r,
                None => return false,
            }
        } else if i == parts.len() - 1 {
            return rest.ends_with(part);
        } else {
            match rest.find(part) {
                Some(at) => rest = &rest[at + part.len()..],
                None => return false,
            }
        }
    }
    true
}

/// `needle` appears in `hay` with no letter or digit right before or after it.
fn contains_words(hay: &str, needle: &str) -> bool {
    if needle.is_empty() {
        return false;
    }
    let mut start = 0;
    while let Some(at) = hay[start..].find(needle) {
        let begin = start + at;
        let end = begin + needle.len();
        let before = hay[..begin].chars().next_back();
        let after = hay[end..].chars().next();
        if !before.is_some_and(char::is_alphanumeric) && !after.is_some_and(char::is_alphanumeric) {
            return true;
        }
        start = begin + needle.chars().next().map_or(1, char::len_utf8);
    }
    false
}

/// The entry URL's host without `www.`, lowercase.
fn entry_host(url: &str) -> Option<String> {
    let trimmed = url.trim();
    if trimmed.is_empty() {
        return None;
    }
    let normalized = if trimmed.contains("://") { trimmed.to_string() } else { format!("https://{trimmed}") };
    let host = Url::parse(&normalized).ok()?.host_str()?.to_ascii_lowercase();
    Some(host.strip_prefix("www.").map(str::to_string).unwrap_or(host))
}

/// Drops a trailing " - App" / " — App" naming the window's own app.
pub fn strip_app_suffix<'a>(title: &'a str, app_id: &str) -> &'a str {
    let app = app_id.to_lowercase();
    if app.is_empty() {
        return title;
    }
    for sep in [" — ", " - ", " – "] {
        if let Some(at) = title.rfind(sep) {
            let tail = title[at + sep.len()..].trim().to_lowercase();
            let first = tail.split_whitespace().next().unwrap_or_default();
            if !first.is_empty() && app.contains(first) {
                return &title[..at];
            }
        }
    }
    title
}

fn url_match_score(target_host: &str, target_base: &str, target_path: &str, entry_url: &str) -> i32 {
    let trimmed = entry_url.trim();
    if trimmed.is_empty() {
        return 0;
    }
    let normalized = if trimmed.contains("://") {
        trimmed.to_string()
    } else {
        format!("https://{trimmed}")
    };
    let Ok(parsed) = Url::parse(&normalized) else {
        return 0;
    };
    let Some(entry_host) = parsed.host_str().map(|h| h.to_ascii_lowercase()) else {
        return 0;
    };

    if entry_host == target_host {
        let ep = parsed.path().trim_end_matches('/');
        let tp = target_path.trim_end_matches('/');
        if !ep.is_empty() && tp.starts_with(ep) {
            100
        } else {
            80
        }
    } else if target_host.ends_with(&format!(".{entry_host}"))
        || entry_host.ends_with(&format!(".{target_host}"))
    {
        60
    } else if base_domain(&entry_host) == target_base && !target_base.is_empty() {
        40
    } else {
        0
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use tempfile::tempdir;

    fn window_titles(vault: &Vault, title: &str, app_id: &str) -> Vec<(i32, String)> {
        vault.find_by_window(title, app_id).into_iter().map(|(s, e)| (s, e.title)).collect()
    }

    #[test]
    fn focused_window_matches_entries() {
        let vault = Vault::sample();
        // Sample entries carry a `*Title*` window association.
        assert_eq!(window_titles(&vault, "Sign in to GitHub · GitHub — Brave", "brave-browser"), vec![(100, "GitHub".into())]);
        // Site name in the title only (no association): word match on the host's name.
        let mut plain = Vault::sample();
        let input = EntryInput {
            title: "Budget".into(), username: "me".into(), password: "pw".into(),
            url: "https://app.ynab.com".into(), autotype_enabled: true, ..EntryInput::default()
        };
        plain.create_entry(input).unwrap();
        // The site name is the domain's ("ynab" for app.ynab.com).
        assert_eq!(window_titles(&plain, "Accounts · YNAB - Brave", "brave-browser"), vec![(40, "Budget".into())]);
        assert!(window_titles(&plain, "YNABs", "").is_empty());
        // Nothing in the window: no matches.
        assert!(window_titles(&vault, "Terminal", "tessera").is_empty());
        assert!(window_titles(&vault, "", "").is_empty());
    }

    #[test]
    fn window_matching_helpers() {
        assert!(wildcard_match("*github*", "sign in to github - brave"));
        assert!(wildcard_match("login*", "login page"));
        assert!(!wildcard_match("login*", "the login page"));
        assert!(wildcard_match("*page", "the login page"));
        assert!(wildcard_match("a*b*c", "a--b--c"));
        assert!(!wildcard_match("a*b*c", "a--c--b"));
        assert!(contains_words("sign in to github", "github"));
        assert!(!contains_words("githubber", "github"));
        assert!(contains_words("dash.cloudflare.com - login", "dash.cloudflare.com"));
        assert_eq!(strip_app_suffix("Brave Sync — Brave", "brave-browser"), "Brave Sync");
        assert_eq!(strip_app_suffix("Mail - Outlook - Brave", "com.brave.Browser"), "Mail - Outlook");
        assert_eq!(strip_app_suffix("Mail - Outlook", "brave-browser"), "Mail - Outlook");
    }

    #[test]
    fn restore_returns_entry_to_its_previous_group() {
        let mut vault = Vault::sample();
        let e = vault.list_entries().into_iter().find(|e| !e.group_uuid.is_empty() && e.group_name != vault.name()).unwrap();
        vault.delete_entry(&e.uuid, false).unwrap();
        assert!(vault.get_entry(&e.uuid).unwrap().in_recycle_bin);
        vault.restore_entry(&e.uuid).unwrap();
        let back = vault.get_entry(&e.uuid).unwrap();
        assert!(!back.in_recycle_bin);
        assert_eq!(back.group_uuid, e.group_uuid);
    }

    #[test]
    fn auto_type_turned_on_everywhere() {
        let mut vault = Vault::sample();
        let off = vault
            .create_entry(EntryInput { title: "Saved from the browser".into(), autotype_enabled: false, ..EntryInput::default() })
            .unwrap();
        assert!(!vault.get_entry(&off.uuid).unwrap().autotype_enabled);
        assert!(vault.enable_autotype_everywhere() >= 1);
        assert!(vault.get_entry(&off.uuid).unwrap().autotype_enabled);
        assert_eq!(vault.enable_autotype_everywhere(), 0);
    }

    #[test]
    fn new_entries_have_auto_type_on() {
        // KeePassium's AutoFill hides entries with Auto-Type off; browser saves
        // build their input from the default.
        assert!(EntryInput::default().autotype_enabled);
        let parsed: EntryInput = serde_json::from_str(r#"{"title":"t","username":"","password":"","url":"","notes":""}"#).unwrap();
        assert!(parsed.autotype_enabled);
    }

    #[test]
    fn history_retains_every_field_and_metadata_for_inspection_and_restore() {
        let mut vault = Vault::sample();
        let created = vault.create_entry(EntryInput {
            title: "Old title".into(), username: "old-user".into(), password: "old-password".into(),
            notes: "Old multiline\nnotes".into(), url: "https://old.example.invalid".into(),
            tags: vec!["old-tag".into()], autotype_enabled: true,
            autotype_sequence: "{USERNAME}{TAB}{PASSWORD}".into(),
            totp_uri: "otpauth://totp/Test?secret=JBSWY3DPEHPK3PXP".into(),
            custom_fields: vec![CustomFieldDto { key: "Recovery key".into(), value: "old-recovery-secret".into(), protected: true }],
            ..EntryInput::default()
        }).unwrap();
        let updated = vault.update_entry(EntryInput { uuid: Some(created.uuid.clone()), title: "New title".into(), password: "new-password".into(), ..EntryInput::default() }).unwrap();
        let previous = updated.history.iter().find(|h| h.title == "Old title").unwrap();
        assert!(previous.fields.iter().any(|f| f.key == "Notes" && f.value == "Old multiline\nnotes"));
        assert!(previous.fields.iter().any(|f| f.key == "Recovery key" && f.protected && f.value == "old-recovery-secret"));
        assert!(previous.fields.iter().any(|f| f.key == "otp" && f.protected));
        assert!(previous.metadata.iter().any(|f| f.key == "Tags" && f.value == "old-tag"));
        assert!(previous.metadata.iter().any(|f| f.key == "Auto-Type sequence" && f.value == "{USERNAME}{TAB}{PASSWORD}"));
        let restored = vault.restore_history(&created.uuid, previous.index).unwrap();
        assert_eq!(restored.notes, "Old multiline\nnotes");
        assert!(restored.custom_fields.iter().any(|f| f.key == "Recovery key" && f.protected));
    }

    #[test]
    fn aes_kdf_vaults_save_with_the_standard_keepass_kdf_uuid() {
        // KeePass 2.x and KeePassium reject KeePassXC's AES-KDF alias 7c02bb82….
        let dir = tempdir().unwrap();
        let path = dir.path().join("aes.kdbx");
        let mut vault = Vault::create(path.clone(), "AES", Some("master".into()), None).unwrap();
        vault.db.config.kdf_config = KdfConfig::Aes { rounds: 1000 };
        vault.save().unwrap();
        let bytes = fs::read(&path).unwrap();
        let standard = [0xc9, 0xd9, 0xf3, 0x9a, 0x62, 0x8a, 0x44, 0x60, 0xbf, 0x74, 0x0d, 0x08, 0xc1, 0x8a, 0x4f, 0xea];
        let alias = [0x7c, 0x02, 0xbb, 0x82, 0x79, 0xa7, 0x4a, 0xc0, 0x92, 0x7d, 0x11, 0x4a, 0x00, 0x64, 0x82, 0x38];
        assert!(bytes.windows(16).any(|w| w == standard));
        assert!(!bytes[..512].windows(16).any(|w| w == alias));
        // Unlocking re-keys the AES-KDF vault with Argon2id on disk.
        let reopened = Vault::open(path.clone(), Some("master".into()), None).unwrap();
        assert_eq!(reopened.db.config.kdf_config, strong_kdf());
        let again = Vault::open(path, Some("master".into()), None).unwrap();
        assert_eq!(again.db.config.kdf_config, strong_kdf());
    }

    #[test]
    fn session_credentials_reopen_password_and_keyfile_vault() {
        let dir = tempdir().unwrap();
        let path = dir.path().join("session.kdbx");
        let keyfile = dir.path().join("session.key");
        fs::write(&keyfile, b"session test key material").unwrap();
        let vault = Vault::create(
            path.clone(),
            "Session",
            Some("master".into()),
            Some(keyfile.clone()),
        )
        .unwrap();
        let creds = vault.creds.clone().unwrap();
        drop(vault);
        // Session credentials include the keyfile bytes and need no disk secret cache.
        fs::remove_file(keyfile).unwrap();
        let reopened = Vault::open_with_credentials(path.clone(), creds).unwrap();
        assert_eq!(reopened.name(), "Session");
        assert!(Vault::open(path, Some("master".into()), None).is_err());
    }

    #[test]
    fn create_save_reopen_kdbx4_roundtrip() {
        let dir = tempdir().unwrap();
        let path = dir.path().join("test.kdbx");

        let mut v =
            Vault::create(path.clone(), "My Vault", Some("correct-horse-battery".into()), None)
                .unwrap();
        let created = v
            .create_entry(EntryInput {
                auto_submit: None,
                title: "GitHub".into(),
                username: "ben".into(),
                password: "super-secret-password".into(),
                url: "https://github.com/login".into(),
                notes: "Primary account".into(),
                tags: vec!["dev".into()],
                favorite: true,
                totp_uri: "otpauth://totp/GitHub:ben?secret=JBSWY3DPEHPK3PXP".into(),
                ..Default::default()
            })
            .unwrap();
        v.save().unwrap();

        // Wrong password must fail.
        assert!(Vault::open(path.clone(), Some("wrong".into()), None).is_err());

        // Correct password reopens with all data intact.
        let v2 = Vault::open(path, Some("correct-horse-battery".into()), None).unwrap();
        assert_eq!(v2.name(), "My Vault");
        let e = v2.get_entry(&created.uuid).unwrap();
        assert_eq!(e.title, "GitHub");
        assert_eq!(e.username, "ben");
        assert_eq!(e.password, "super-secret-password");
        assert!(e.favorite);
        assert!(e.has_totp);
        assert_eq!(v2.find_by_url("https://gist.github.com/new").len(), 1);
    }

    #[test]
    fn merge_combines_remote_additions_and_newer_edits() {
        let dir = tempdir().unwrap();
        let path = dir.path().join("merge.kdbx");

        let mut local = Vault::create(path.clone(), "Sync Vault", Some("pw".into()), None).unwrap();
        let e1 = local
            .create_entry(EntryInput {
                auto_submit: None,
                title: "Shared".into(),
                username: "old".into(),
                password: "p1".into(),
                url: "https://example.com".into(),
                ..Default::default()
            })
            .unwrap();
        local.save().unwrap();

        let mut remote = Vault::open(path.clone(), Some("pw".into()), None).unwrap();
        std::thread::sleep(std::time::Duration::from_millis(1100));
        remote
            .update_entry(EntryInput {
                auto_submit: None,
                uuid: Some(e1.uuid.clone()),
                title: "Shared".into(),
                username: "new_from_remote".into(),
                password: "p2".into(),
                url: "https://example.com".into(),
                ..Default::default()
            })
            .unwrap();
        let e2 = remote
            .create_entry(EntryInput {
                auto_submit: None,
                title: "Only Remote".into(),
                username: "rem".into(),
                password: "p3".into(),
                url: "https://remote.org".into(),
                ..Default::default()
            })
            .unwrap();

        let summary = local.merge_from(&remote.db);
        assert!(summary.changed);
        assert_eq!(summary.added_entries, 1);
        assert_eq!(summary.updated_entries, 1);
        assert_eq!(local.get_entry(&e1.uuid).unwrap().username, "new_from_remote");
        assert_eq!(local.get_entry(&e2.uuid).unwrap().title, "Only Remote");
    }
}
