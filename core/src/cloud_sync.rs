//! Safe two-way Native Cloud Sync powered by rclone & Hearth Hub's Cloud Drives.
//!
//! Works with all 70+ rclone storage backends (Google Drive, OneDrive, Dropbox,
//! iCloud, Proton Drive, S3/R2/B2, WebDAV, SFTP, Nextcloud…) configured in
//! Hearth Settings › Accounts › Cloud Drives (`rclone.conf`) on Linux, or
//! standard `rclone.conf` on macOS and Windows.
//!
//! Two-way safety guarantees:
//! 1. **Never blindly overwrites**: downloads the remote `.kdbx` to a private
//!    `0600` temp file, decrypts it with the active vault's master key, and
//!    performs a UUID + `LastModificationTime` + `LocationChanged` +
//!    `DeletedObjects` entry-level KDBX merge (preserving superseded edits in
//!    Entry History so zero data is ever lost).
//! 2. **Compare-and-Swap (CAS) concurrency guard**: re-checks the remote hash
//!    immediately before pushing; if another device modified the remote while
//!    we were merging, Latch loops back, re-downloads, re-merges, and retries
//!    (up to 3 rounds) instead of clobbering the other device's edit.
//! 3. **Staged atomic remote upload**: uploads to a temporary sibling path
//!    first and atomically `rclone moveto`s into place (falling back cleanly to
//!    `copyto` on backends without server-side move), so an interrupted
//!    transfer never leaves a half-written `.kdbx` in the cloud.
//! 4. **Rotating pre-sync local & remote backups**: every merge keeps a private
//!    `0600` backup snapshot in `~/.local/share/latch/backups/`.
//! 5. **Key-mismatch protection**: if the remote vault can't be decrypted with
//!    the current master key, Latch saves a local conflict copy for manual
//!    inspection and refuses to overwrite the remote.

use anyhow::{anyhow, bail, Context, Result};
use keepass::{config::KdfConfig, Database};
use serde::{Deserialize, Serialize};
use serde_json::Value;
use std::collections::HashMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::time::Duration;

use crate::config::CloudSyncLink;
use crate::vault::{MergeSummary, Vault};

pub const HEARTH_GOOGLE_PREFIX: &str = "hearth-google:";

pub fn hearth_google_id(remote: &str) -> Option<&str> {
    remote.strip_prefix(HEARTH_GOOGLE_PREFIX)
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RcloneRemote {
    pub name: String,
    #[serde(default)]
    pub display_name: String,
    #[serde(default)]
    pub backend: String, // "hearth-google" | "rclone"
    pub r#type: String,
    pub summary: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RemoteItem {
    pub name: String,
    pub path: String,
    pub is_dir: bool,
    pub size: i64,
    pub mod_time: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct SyncResult {
    pub status: String, // "synced" | "uploaded" | "merged" | "pulled" | "offline"
    pub remote: String,
    pub remote_path: String,
    pub synced_at: String,
    pub remote_hash: Option<String>,
    pub merge: MergeSummary,
    pub message: String,
}

/// Path to the `rclone` binary (`LATCH_RCLONE` env override, else `rclone` on PATH).
pub fn rclone_bin() -> String {
    std::env::var("LATCH_RCLONE").unwrap_or_else(|_| "rclone".into())
}

pub fn rclone_available() -> bool {
    Command::new(rclone_bin())
        .arg("version")
        .stdin(Stdio::null())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .status()
        .map(|s| s.success())
        .unwrap_or(false)
}

fn run_rclone(args: &[&str]) -> Result<String> {
    let output = Command::new(rclone_bin())
        .args(args)
        .stdin(Stdio::null())
        .output()
        .with_context(|| format!("failed to execute `{}` (is rclone installed?)", rclone_bin()))?;
    if !output.status.success() {
        let stderr = String::from_utf8_lossy(&output.stderr);
        let msg = clean_rclone_error(&stderr);
        bail!("{msg}");
    }
    Ok(String::from_utf8_lossy(&output.stdout).into_owned())
}

fn clean_rclone_error(stderr: &str) -> String {
    let last = stderr
        .lines()
        .rev()
        .find(|l| !l.trim().is_empty() && !l.contains("NOTICE"))
        .unwrap_or("rclone failed")
        .trim();
    if let Some(idx) = last.find("ERROR : ") {
        last[idx + 8..].trim().to_string()
    } else if let Some(idx) = last.find("Failed to ") {
        last[idx..].trim().to_string()
    } else {
        last.to_string()
    }
}

pub fn is_offline_error(msg: &str) -> bool {
    let lower = msg.to_ascii_lowercase();
    [
        "dial tcp",
        "no such host",
        "connection refused",
        "i/o timeout",
        "network is unreachable",
        "tls handshake timeout",
        "connection reset",
        "temporary failure in name resolution",
    ]
    .iter()
    .any(|k| lower.contains(k))
}

/// List all available cloud drives:
/// 1. Native Google Drive accounts from Hearth Settings › Internet Accounts
///    (no rclone required, same OAuth2 flow as Canopy).
/// 2. All rclone remotes configured in Hearth Cloud Drives / `rclone.conf`.
/// Never returns secrets.
pub fn list_remotes() -> Result<Vec<RcloneRemote>> {
    let mut all = Vec::new();

    // 1. Hearth Internet Accounts — Google Drive (direct REST v3)
    if let Ok(google) = crate::hearth::google_accounts() {
        for acct in google {
            let label = if acct.email.is_empty() {
                "Google Drive".into()
            } else {
                format!("Google Drive ({})", acct.email)
            };
            let summary = if acct.signed_out {
                "Signed out — sign in again in Hearth Settings › Accounts".into()
            } else {
                "Hearth Internet Accounts · direct Drive API".into()
            };
            all.push(RcloneRemote {
                name: format!("{HEARTH_GOOGLE_PREFIX}{}", acct.id),
                display_name: label,
                backend: "hearth-google".into(),
                r#type: "google-drive".into(),
                summary,
            });
        }
    }

    if !rclone_available() {
        return Ok(all);
    }

    // 2. rclone remotes (prefer `hearth-rclone drives` for matching summaries)
    if let Ok(out) = Command::new("hearth-rclone")
        .arg("drives")
        .stdin(Stdio::null())
        .output()
    {
        if out.status.success() {
            if let Ok(v) = serde_json::from_slice::<Value>(&out.stdout) {
                if v["ok"].as_bool() == Some(true) {
                    if let Some(arr) = v["drives"].as_array() {
                        for d in arr {
                            let Some(name) = d["name"].as_str() else {
                                continue;
                            };
                            all.push(RcloneRemote {
                                name: name.to_string(),
                                display_name: name.to_string(),
                                backend: "rclone".into(),
                                r#type: d["type"].as_str().unwrap_or("").to_string(),
                                summary: d["summary"].as_str().unwrap_or("").to_string(),
                            });
                        }
                        return Ok(all);
                    }
                }
            }
        }
    }

    let raw = run_rclone(&["config", "dump"])?;
    let map: HashMap<String, Value> = serde_json::from_str(&raw).unwrap_or_default();
    let summary_keys = [
        "provider", "host", "user", "username", "url", "endpoint", "region", "email", "account",
    ];
    let mut rclone_remotes: Vec<RcloneRemote> = map
        .into_iter()
        .map(|(name, conf)| {
            let rtype = conf["type"].as_str().unwrap_or("").to_string();
            let bits: Vec<String> = summary_keys
                .iter()
                .filter_map(|k| conf.get(*k).and_then(|v| v.as_str()).map(str::to_string))
                .filter(|s| !s.is_empty())
                .take(3)
                .collect();
            RcloneRemote {
                display_name: name.clone(),
                name,
                backend: "rclone".into(),
                r#type: rtype,
                summary: bits.join(" · "),
            }
        })
        .collect();
    rclone_remotes.sort_by(|a, b| a.name.to_lowercase().cmp(&b.name.to_lowercase()));
    all.extend(rclone_remotes);
    Ok(all)
}

/// Browse directories and `.kdbx` files at `<remote>:<subpath>`.
pub fn list_remote_path(remote: &str, subpath: &str) -> Result<Vec<RemoteItem>> {
    if let Some(acct_id) = hearth_google_id(remote) {
        return crate::gdrive::list_path(acct_id, subpath);
    }
    let clean = subpath.trim_matches('/');
    let spec = if clean.is_empty() {
        format!("{remote}:")
    } else {
        format!("{remote}:{clean}")
    };
    let out = run_rclone(&["lsjson", &spec])?;
    let arr: Vec<Value> = serde_json::from_str(&out).unwrap_or_default();
    let mut items: Vec<RemoteItem> = arr
        .into_iter()
        .filter_map(|v| {
            let name = v["Name"].as_str()?.to_string();
            let is_dir = v["IsDir"].as_bool().unwrap_or(false);
            if !is_dir && !name.to_ascii_lowercase().ends_with(".kdbx") {
                return None;
            }
            let rel = if clean.is_empty() {
                name.clone()
            } else {
                format!("{clean}/{name}")
            };
            Some(RemoteItem {
                name,
                path: rel,
                is_dir,
                size: v["Size"].as_i64().unwrap_or(0),
                mod_time: v["ModTime"].as_str().unwrap_or("").to_string(),
            })
        })
        .collect();
    items.sort_by(|a, b| {
        b.is_dir
            .cmp(&a.is_dir)
            .then_with(|| a.name.to_lowercase().cmp(&b.name.to_lowercase()))
    });
    Ok(items)
}

/// Download a `.kdbx` file from a cloud remote to a local path.
pub fn download_remote_vault(remote: &str, remote_path: &str, local_dest: &Path) -> Result<()> {
    if let Some(parent) = local_dest.parent() {
        fs::create_dir_all(parent)?;
    }
    if let Some(acct_id) = hearth_google_id(remote) {
        let bytes = crate::gdrive::download_file(acct_id, remote_path)?;
        crate::security::write_atomic_private(local_dest, &bytes)?;
        return Ok(());
    }
    let spec = remote_spec(remote, remote_path);
    let tmp = temp_file_path("download");
    let res = run_rclone(&["copyto", &spec, &tmp.to_string_lossy()]);
    if let Err(e) = res {
        let _ = fs::remove_file(&tmp);
        return Err(e);
    }
    let bytes = fs::read(&tmp)?;
    let _ = fs::remove_file(&tmp);
    crate::security::write_atomic_private(local_dest, &bytes)?;
    Ok(())
}

/// Probe remote file identity (hash + size + modtime). Returns `None` if absent.
fn stat_remote_file(remote: &str, remote_path: &str) -> Result<Option<String>> {
    if let Some(acct_id) = hearth_google_id(remote) {
        return Ok(crate::gdrive::stat_file(acct_id, remote_path)?.map(|m| m.signature));
    }
    let spec = remote_spec(remote, remote_path);
    let output = Command::new(rclone_bin())
        .args(["lsjson", "--stat", "--hash", &spec])
        .stdin(Stdio::null())
        .output()
        .with_context(|| format!("failed to run {}", rclone_bin()))?;
    if !output.status.success() {
        let stderr = String::from_utf8_lossy(&output.stderr);
        let lower = stderr.to_ascii_lowercase();
        if lower.contains("object not found")
            || lower.contains("directory not found")
            || lower.contains("file not found")
            || lower.contains("doesn't exist")
            || lower.contains("not found")
        {
            return Ok(None);
        }
        bail!("{}", clean_rclone_error(&stderr));
    }
    let v: Value = serde_json::from_slice(&output.stdout).unwrap_or(Value::Null);
    let hash = v["Hashes"]
        .as_object()
        .and_then(|h| {
            h.get("sha256")
                .or_else(|| h.get("sha1"))
                .or_else(|| h.get("md5"))
                .or_else(|| h.values().next())
        })
        .and_then(|x| x.as_str())
        .map(str::to_string);
    let m = v["ModTime"].as_str().unwrap_or("");
    let s = v["Size"].as_i64().unwrap_or(0);
    let sig = match hash {
        Some(h) if !h.is_empty() => format!("{h}:{s}"),
        _ if !m.is_empty() => format!("{m}:{s}"),
        _ => format!("size:{s}"),
    };
    Ok(Some(sig))
}

fn download_remote_bytes(remote: &str, remote_path: &str) -> Result<Vec<u8>> {
    if let Some(acct_id) = hearth_google_id(remote) {
        return crate::gdrive::download_file(acct_id, remote_path);
    }
    let spec = remote_spec(remote, remote_path);
    let tmp = temp_file_path("sync");
    let dl_res = run_rclone(&["copyto", &spec, &tmp.to_string_lossy()]);
    if let Err(e) = dl_res {
        let _ = fs::remove_file(&tmp);
        return Err(e);
    }
    let bytes = fs::read(&tmp)?;
    let _ = fs::remove_file(&tmp);
    Ok(bytes)
}

/// Upload `local_path` safely:
/// - Hearth Google Drive: `PATCH uploadType=media` (atomic in-place revision update).
/// - rclone: staged sibling temp upload + atomic `rclone moveto`.
fn upload_atomic(local_path: &Path, remote: &str, remote_path: &str) -> Result<()> {
    if let Some(acct_id) = hearth_google_id(remote) {
        let bytes = fs::read(local_path)?;
        crate::gdrive::upload_file(acct_id, remote_path, &bytes)?;
        return Ok(());
    }
    let final_spec = remote_spec(remote, remote_path);
    let mut rand_b = [0u8; 6];
    let _ = getrandom::getrandom(&mut rand_b);
    let suffix: String = rand_b.iter().map(|b| format!("{b:02x}")).collect();

    let clean = remote_path.trim_start_matches('/');
    let staging_rel = match clean.rsplit_once('/') {
        Some((dir, file)) => format!("{dir}/.{file}.latch-tmp-{suffix}"),
        None => format!(".{clean}.latch-tmp-{suffix}"),
    };
    let staging_spec = remote_spec(remote, &staging_rel);

    if let Err(e) = run_rclone(&["copyto", &local_path.to_string_lossy(), &staging_spec]) {
        let _ = run_rclone(&["deletefile", &staging_spec]);
        std::thread::sleep(Duration::from_millis(500));
        run_rclone(&["copyto", &local_path.to_string_lossy(), &staging_spec]).map_err(|_| e)?;
    }

    if run_rclone(&["moveto", &staging_spec, &final_spec]).is_err() {
        let res = run_rclone(&["copyto", &local_path.to_string_lossy(), &final_spec]);
        let _ = run_rclone(&["deletefile", &staging_spec]);
        res?;
    }
    Ok(())
}

/// Safe two-way synchronization between the unlocked local vault and its
/// linked cloud remote (Hearth Google Drive or rclone).
pub fn sync_vault(vault: &mut Vault, link: &CloudSyncLink) -> Result<SyncResult> {
    if vault.sample_mode {
        bail!("Sample vault cannot be synced to the cloud.");
    }
    if hearth_google_id(&link.remote).is_none() && !rclone_available() {
        bail!("rclone is not installed. Install rclone (or enable Hearth Cloud Drives) to sync.");
    }
    let local_path = vault
        .path
        .clone()
        .ok_or_else(|| anyhow!("Vault must be saved locally before syncing."))?;
    if vault.creds.is_none() {
        bail!("Vault is locked.");
    }

    if vault.dirty {
        vault.save()?;
    }

    let label = if link.display_name.is_empty() {
        link.remote.as_str()
    } else {
        link.display_name.as_str()
    };
    let mut cumulative_merge = MergeSummary::default();

    for attempt in 0..3 {
        let remote_state = match stat_remote_file(&link.remote, &link.remote_path) {
            Ok(st) => st,
            Err(e) => {
                let msg = e.to_string();
                if is_offline_error(&msg) || msg.contains("Network Error") {
                    return Ok(SyncResult {
                        status: "offline".into(),
                        remote: link.remote.clone(),
                        remote_path: link.remote_path.clone(),
                        synced_at: chrono::Utc::now().to_rfc3339(),
                        remote_hash: link.last_remote_hash.clone(),
                        merge: cumulative_merge,
                        message: "Offline — will sync automatically when back online.".into(),
                    });
                }
                return Err(e);
            }
        };

        // Case 1: Remote file does not exist yet -> staged initial upload.
        let Some(remote_hash_before) = remote_state else {
            upload_atomic(&local_path, &link.remote, &link.remote_path)?;
            let hash_after = stat_remote_file(&link.remote, &link.remote_path)
                .ok()
                .flatten();
            return Ok(SyncResult {
                status: "uploaded".into(),
                remote: link.remote.clone(),
                remote_path: link.remote_path.clone(),
                synced_at: chrono::Utc::now().to_rfc3339(),
                remote_hash: hash_after,
                merge: cumulative_merge,
                message: format!("Uploaded vault to {label}: {}", link.remote_path),
            });
        };

        // Case 2: Remote exists -> download bytes.
        let remote_bytes = download_remote_bytes(&link.remote, &link.remote_path)?;

        let local_bytes = fs::read(&local_path)?;
        if remote_bytes == local_bytes {
            return Ok(SyncResult {
                status: "synced".into(),
                remote: link.remote.clone(),
                remote_path: link.remote_path.clone(),
                synced_at: chrono::Utc::now().to_rfc3339(),
                remote_hash: Some(remote_hash_before),
                merge: cumulative_merge,
                message: "Vault is up to date.".into(),
            });
        }

        // Decrypt remote copy with active composite key.
        let key = vault
            .creds
            .as_ref()
            .ok_or_else(|| anyhow!("Vault is locked."))?
            .build_database_key()?;
        let remote_db = match Database::parse(&remote_bytes, key) {
            Ok(db) => db,
            Err(e) => {
                let conflict_dir = crate::paths::backups_dir();
                let _ = crate::security::ensure_private_dir(&conflict_dir);
                let ts = chrono::Utc::now().format("%Y%m%dT%H%M%SZ");
                let saved_conflict = conflict_dir.join(format!("remote-conflict-{ts}.kdbx"));
                let _ = crate::security::write_atomic_private(&saved_conflict, &remote_bytes);
                bail!(
                    "Remote vault at {label}:{} could not be decrypted with the current master key ({e}). \
                     A backup of the remote file was saved to {}. Refusing to overwrite remote.",
                    link.remote_path,
                    saved_conflict.display()
                );
            }
        };

        // Backup BOTH local pre-merge and downloaded remote copies before merging.
        let _ = crate::security::backup_vault_file(&local_path, "pre-sync-local", 20);
        {
            let bdir = crate::paths::backups_dir();
            let _ = crate::security::ensure_private_dir(&bdir);
            let ts = chrono::Utc::now().format("%Y%m%dT%H%M%SZ");
            let _ = crate::security::write_atomic_private(
                &bdir.join(format!("remote-{ts}.kdbx")),
                &remote_bytes,
            );
        }

        let local_db_before = vault.db.clone();
        let merge = vault.merge_from(&remote_db);
        cumulative_merge.added_entries += merge.added_entries;
        cumulative_merge.updated_entries += merge.updated_entries;
        cumulative_merge.deleted_entries += merge.deleted_entries;
        cumulative_merge.added_groups += merge.added_groups;
        cumulative_merge.changed |= merge.changed;

        let mut remote_probe = Vault {
            path: None,
            db: remote_db,
            creds: None,
            dirty: false,
            sample_mode: true,
        };
        // Entries match but the remote still has the AES-KDF that unlocking replaced with
        // Argon2id: upload instead of overwriting the upgraded local file.
        let remote_needs_kdf_upgrade = matches!(remote_probe.db.config.kdf_config, KdfConfig::Aes { .. })
            && !matches!(local_db_before.config.kdf_config, KdfConfig::Aes { .. });
        let remote_needs_local =
            remote_probe.merge_from(&local_db_before).changed || remote_needs_kdf_upgrade;

        if !remote_needs_local {
            crate::security::write_atomic_private(&local_path, &remote_bytes)?;
            vault.dirty = false;
            return Ok(SyncResult {
                status: if cumulative_merge.changed { "pulled" } else { "synced" }.into(),
                remote: link.remote.clone(),
                remote_path: link.remote_path.clone(),
                synced_at: chrono::Utc::now().to_rfc3339(),
                remote_hash: Some(remote_hash_before),
                merge: cumulative_merge.clone(),
                message: if cumulative_merge.changed {
                    format!(
                        "Pulled cloud updates (+{} added, {} updated, {} deleted).",
                        cumulative_merge.added_entries,
                        cumulative_merge.updated_entries,
                        cumulative_merge.deleted_entries
                    )
                } else {
                    "Vault is up to date.".into()
                },
            });
        }

        vault.save()?;

        // CAS check: ensure remote didn't change while we were downloading & merging.
        let remote_hash_now = stat_remote_file(&link.remote, &link.remote_path)?;
        if remote_hash_now.as_deref() != Some(remote_hash_before.as_str()) {
            if attempt < 2 {
                continue;
            }
            bail!("Remote vault changed concurrently during sync. Retry Sync Now to merge the latest changes.");
        }

        upload_atomic(&local_path, &link.remote, &link.remote_path)?;
        let hash_after = stat_remote_file(&link.remote, &link.remote_path)
            .ok()
            .flatten()
            .or(Some(remote_hash_before));

        let msg = if cumulative_merge.changed {
            format!(
                "Two-way synced & merged (+{} added, {} updated, {} deleted).",
                cumulative_merge.added_entries,
                cumulative_merge.updated_entries,
                cumulative_merge.deleted_entries
            )
        } else {
            format!("Uploaded local changes to {label}: {}", link.remote_path)
        };

        return Ok(SyncResult {
            status: if cumulative_merge.changed { "merged" } else { "synced" }.into(),
            remote: link.remote.clone(),
            remote_path: link.remote_path.clone(),
            synced_at: chrono::Utc::now().to_rfc3339(),
            remote_hash: hash_after,
            merge: cumulative_merge,
            message: msg,
        });
    }

    bail!("Sync aborted after concurrent remote updates.")
}

fn remote_spec(remote: &str, remote_path: &str) -> String {
    let clean = remote_path.trim_start_matches('/');
    format!("{}:{clean}", remote.trim_end_matches(':'))
}

fn temp_file_path(tag: &str) -> PathBuf {
    let dir = crate::paths::runtime_dir();
    let _ = crate::security::ensure_private_dir(&dir);
    let mut b = [0u8; 8];
    let _ = getrandom::getrandom(&mut b);
    let hex: String = b.iter().map(|x| format!("{x:02x}")).collect();
    dir.join(format!("latch-{tag}-{hex}.kdbx"))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::vault::EntryInput;
    use tempfile::tempdir;

    /// Sync tests point the process-wide RCLONE_CONFIG at their own temp config.
    static RCLONE_TEST_LOCK: std::sync::Mutex<()> = std::sync::Mutex::new(());

    #[test]
    fn sync_uploads_kdf_upgrade_instead_of_restoring_remote_aes_copy() {
        if !rclone_available() {
            return;
        }
        let _rclone = RCLONE_TEST_LOCK.lock().unwrap_or_else(|e| e.into_inner());
        let dir = tempdir().unwrap();
        let cloud_dir = dir.path().join("cloud");
        fs::create_dir_all(&cloud_dir).unwrap();
        let rclone_conf = dir.path().join("rclone.conf");
        fs::write(&rclone_conf, "[testcloud]\ntype = local\n").unwrap();
        std::env::set_var("RCLONE_CONFIG", &rclone_conf);
        let remote_path = format!("{}/Passwords.kdbx", cloud_dir.display());
        let link = CloudSyncLink {
            remote: "testcloud".into(),
            display_name: "Test Cloud".into(),
            remote_path: remote_path.clone(),
            interval_secs: 0,
            sync_on_save: false,
            last_synced: None,
            last_remote_hash: None,
        };

        // An AES-KDF vault already in sync with the cloud.
        let path = dir.path().join("local.kdbx");
        let mut v = Vault::create(path.clone(), "AES", Some("master123".into()), None).unwrap();
        v.db.config.kdf_config = KdfConfig::Aes { rounds: 1000 };
        v.save().unwrap();
        upload_atomic(&path, &link.remote, &link.remote_path).unwrap();
        drop(v);

        // Unlocking upgrades the local file; sync must push it, not pull the AES copy back.
        let mut v = Vault::open(path.clone(), Some("master123".into()), None).unwrap();
        assert!(matches!(v.db.config.kdf_config, KdfConfig::Argon2id { .. }));
        sync_vault(&mut v, &link).unwrap();
        let remote_bytes = download_remote_bytes(&link.remote, &link.remote_path).unwrap();
        for (name, bytes) in [("local", fs::read(&path).unwrap()), ("remote", remote_bytes)] {
            let key = v.creds.as_ref().unwrap().build_database_key().unwrap();
            let db = Database::parse(&bytes, key).unwrap();
            assert!(matches!(db.config.kdf_config, KdfConfig::Argon2id { .. }), "{name}");
        }
    }

    #[test]
    fn two_way_sync_converges_concurrent_edits_across_two_devices() {
        if !rclone_available() {
            return;
        }
        let _rclone = RCLONE_TEST_LOCK.lock().unwrap_or_else(|e| e.into_inner());
        let dir = tempdir().unwrap();
        let cloud_dir = dir.path().join("cloud");
        fs::create_dir_all(&cloud_dir).unwrap();

        // Write a throwaway rclone.conf with a local backend named "testcloud".
        let rclone_conf = dir.path().join("rclone.conf");
        fs::write(&rclone_conf, "[testcloud]\ntype = local\n").unwrap();
        std::env::set_var("RCLONE_CONFIG", &rclone_conf);

        let remote_path = format!("{}/Passwords.kdbx", cloud_dir.display());
        let link = CloudSyncLink {
            remote: "testcloud".into(),
            display_name: "Test Cloud".into(),
            remote_path: remote_path.clone(),
            interval_secs: 0,
            sync_on_save: false,
            last_synced: None,
            last_remote_hash: None,
        };

        // Device A creates vault with Shared + ToDelete and pushes to cloud.
        let dev_a_path = dir.path().join("device_a.kdbx");
        let mut dev_a =
            Vault::create(dev_a_path.clone(), "Shared Vault", Some("master123".into()), None)
                .unwrap();
        let shared = dev_a
            .create_entry(EntryInput {
                auto_submit: None,
                title: "Shared".into(),
                username: "v1".into(),
                password: "pw1".into(),
                url: "https://shared.example".into(),
                ..Default::default()
            })
            .unwrap();
        let to_delete = dev_a
            .create_entry(EntryInput {
                auto_submit: None,
                title: "Obsolete".into(),
                username: "old".into(),
                password: "old".into(),
                ..Default::default()
            })
            .unwrap();
        dev_a.save().unwrap();

        let r1 = sync_vault(&mut dev_a, &link).unwrap();
        assert_eq!(r1.status, "uploaded");

        // Device B pulls vault from cloud.
        let dev_b_path = dir.path().join("device_b.kdbx");
        download_remote_vault("testcloud", &remote_path, &dev_b_path).unwrap();
        let mut dev_b = Vault::open(dev_b_path.clone(), Some("master123".into()), None).unwrap();

        // Concurrent offline edits on BOTH devices!
        std::thread::sleep(Duration::from_millis(1100));
        // Device A adds Entry A and deletes Obsolete permanently.
        dev_a
            .create_entry(EntryInput {
                auto_submit: None,
                title: "Added on A".into(),
                username: "alice".into(),
                password: "pwA".into(),
                ..Default::default()
            })
            .unwrap();
        dev_a.delete_entry(&to_delete.uuid, true).unwrap();
        dev_a.save().unwrap();

        // Device B updates Shared and adds Entry B.
        dev_b
            .update_entry(EntryInput {
                auto_submit: None,
                uuid: Some(shared.uuid.clone()),
                title: "Shared".into(),
                username: "v2_from_B".into(),
                password: "pw2".into(),
                url: "https://shared.example".into(),
                ..Default::default()
            })
            .unwrap();
        dev_b
            .create_entry(EntryInput {
                auto_submit: None,
                title: "Added on B".into(),
                username: "bob".into(),
                password: "pwB".into(),
                ..Default::default()
            })
            .unwrap();
        dev_b.save().unwrap();

        // Device A syncs first, then Device B syncs (two-way merge!), then Device A pulls.
        let _ = sync_vault(&mut dev_a, &link).unwrap();
        let rb = sync_vault(&mut dev_b, &link).unwrap();
        assert_eq!(rb.status, "merged");
        let ra = sync_vault(&mut dev_a, &link).unwrap();
        assert_eq!(ra.status, "pulled");

        // Both devices now have identical converged state: Shared=v2_from_B (with v1 in history),
        // Added on A, Added on B, and Obsolete deleted!
        for v in [&dev_a, &dev_b] {
            let s = v.get_entry(&shared.uuid).unwrap();
            assert_eq!(s.username, "v2_from_B");
            assert!(!s.history.is_empty(), "superseded version preserved in history");
            let titles: Vec<String> = v
                .list_entries()
                .into_iter()
                .filter(|e| !e.in_recycle_bin)
                .map(|e| e.title)
                .collect();
            assert!(titles.contains(&"Added on A".to_string()));
            assert!(titles.contains(&"Added on B".to_string()));
            assert_eq!(titles.len(), 3);
            assert!(v.get_entry(&to_delete.uuid).is_none());
        }
    }
}
