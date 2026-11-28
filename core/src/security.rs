//! Process hardening, secret zeroization, atomic 0600 file writes, and
//! rotating vault backups.

use anyhow::{Context, Result};
use std::fs;
use std::io::Write;
use std::path::{Path, PathBuf};
use zeroize::Zeroizing;

/// Harden the running process against memory inspection and core dumps.
/// Safe to call at startup on every platform.
pub fn harden_process() {
    #[cfg(target_os = "linux")]
    unsafe {
        // Prevent ptrace attachment by non-root processes and core dumps.
        libc::prctl(libc::PR_SET_DUMPABLE, 0, 0, 0, 0);
    }

    #[cfg(unix)]
    unsafe {
        let zero = libc::rlimit {
            rlim_cur: 0,
            rlim_max: 0,
        };
        libc::setrlimit(libc::RLIMIT_CORE, &zero);
    }
}

/// Restrict directory permissions to 0700 on Unix.
pub fn ensure_private_dir(path: &Path) -> Result<()> {
    fs::create_dir_all(path).with_context(|| format!("create dir {}", path.display()))?;
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let _ = fs::set_permissions(path, fs::Permissions::from_mode(0o700));
    }
    Ok(())
}

/// Atomically write bytes to `path` with mode 0600 on Unix, fsynced before rename.
pub fn write_atomic_private(path: &Path, bytes: &[u8]) -> Result<()> {
    let parent = path
        .parent()
        .ok_or_else(|| anyhow::anyhow!("path has no parent: {}", path.display()))?;
    fs::create_dir_all(parent)?;

    let mut rand_suffix = [0u8; 8];
    getrandom::getrandom(&mut rand_suffix).context("csprng")?;
    let hex: String = rand_suffix.iter().map(|b| format!("{b:02x}")).collect();
    let file_name = path
        .file_name()
        .map(|s| s.to_string_lossy().into_owned())
        .unwrap_or_else(|| "vault".into());
    let tmp = parent.join(format!(".{file_name}.latch-tmp-{hex}"));

    let write_res = (|| -> Result<()> {
        #[cfg(unix)]
        let mut f = {
            use std::os::unix::fs::OpenOptionsExt;
            fs::OpenOptions::new()
                .write(true)
                .create_new(true)
                .mode(0o600)
                .open(&tmp)?
        };
        #[cfg(not(unix))]
        let mut f = fs::OpenOptions::new()
            .write(true)
            .create_new(true)
            .open(&tmp)?;

        f.write_all(bytes)?;
        f.sync_all()?;
        drop(f);
        fs::rename(&tmp, path)?;
        Ok(())
    })();

    if write_res.is_err() {
        let _ = fs::remove_file(&tmp);
    }
    write_res
}

/// Save a timestamped backup copy of a vault file before destructive or merge
/// operations, keeping the newest `keep` backups per vault name.
pub fn backup_vault_file(vault_path: &Path, label: &str, keep: usize) -> Result<Option<PathBuf>> {
    if !vault_path.exists() {
        return Ok(None);
    }
    let dir = crate::paths::backups_dir();
    ensure_private_dir(&dir)?;
    let stem = vault_path
        .file_stem()
        .map(|s| s.to_string_lossy().into_owned())
        .unwrap_or_else(|| "vault".into());
    let ts = chrono::Utc::now().format("%Y%m%dT%H%M%SZ");
    let dest = dir.join(format!("{stem}-{ts}-{label}.kdbx"));
    let data = fs::read(vault_path)?;
    write_atomic_private(&dest, &data)?;

    // Prune older backups for this stem.
    let prefix = format!("{stem}-");
    let mut matching: Vec<PathBuf> = fs::read_dir(&dir)?
        .flatten()
        .map(|e| e.path())
        .filter(|p| {
            p.file_name()
                .and_then(|n| n.to_str())
                .is_some_and(|n| n.starts_with(&prefix) && n.ends_with(".kdbx"))
        })
        .collect();
    matching.sort();
    if matching.len() > keep {
        for old in &matching[..matching.len() - keep] {
            let _ = fs::remove_file(old);
        }
    }
    Ok(Some(dest))
}

/// Read a file into a zeroizing buffer (used for keyfiles).
pub fn read_secret_file(path: &Path) -> Result<Zeroizing<Vec<u8>>> {
    let bytes = fs::read(path).with_context(|| format!("read keyfile {}", path.display()))?;
    Ok(Zeroizing::new(bytes))
}
