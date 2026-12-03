//! Restarting Latch in place without locking the vault.
//!
//! `exec_restart` replaces this process with a (newer) Latch binary: same
//! process, same window position in the dock, and when the vault is unlocked
//! its path and master credentials go along in a sealed memfd, an anonymous
//! in-memory file inherited across `execve` and nothing else. The secret is
//! never in a keyring, on disk or in the environment (only the descriptor's
//! number is). The new image reads it first thing (`take`), right after
//! making itself non-dumpable again, and closes it; nobody else can open it,
//! since /proc/<pid>/fd of a non-dumpable process is root's.
//!
//! A locked vault stays locked: nothing is handed over.

use crate::vault::VaultCredentials;
use std::path::{Path, PathBuf};
use zeroize::Zeroizing;

/// The descriptor number of the handoff memfd, in the new image's environment.
pub const ENV_FD: &str = "LATCH_HANDOFF_FD";
/// Set in the new image's environment: it replaces a running Latch, so it may
/// have to wait a moment for the old image's D-Bus name to be released.
pub const ENV_RESTARTED: &str = "LATCH_RESTARTED";

const MAGIC: &[u8] = b"LATCH-HANDOFF-1\n";
#[cfg(target_os = "linux")]
const MEMFD_NAME: &str = "latch-handoff";

pub struct Handoff {
    pub vault_path: PathBuf,
    pub creds: VaultCredentials,
}

fn put(buf: &mut Vec<u8>, bytes: &[u8]) {
    buf.extend_from_slice(&(bytes.len() as u32).to_le_bytes());
    buf.extend_from_slice(bytes);
}

fn get<'a>(b: &mut &'a [u8]) -> Option<&'a [u8]> {
    let len = u32::from_le_bytes(b.get(..4)?.try_into().ok()?) as usize;
    let rest = &b[4..];
    let (field, after) = (rest.get(..len)?, &rest[len..]);
    *b = after;
    Some(field)
}

fn encode(h: &Handoff) -> Zeroizing<Vec<u8>> {
    use std::os::unix::ffi::OsStrExt;
    let mut buf = Zeroizing::new(Vec::with_capacity(256));
    buf.extend_from_slice(MAGIC);
    put(&mut buf, h.vault_path.as_os_str().as_bytes());
    let pw = h.creds.password_str();
    put(&mut buf, &[pw.is_some() as u8]);
    put(&mut buf, pw.unwrap_or("").as_bytes());
    let kf = h.creds.keyfile_bytes();
    put(&mut buf, &[kf.is_some() as u8]);
    put(&mut buf, kf.unwrap_or(&[]));
    let kp = h.creds.keyfile_path().map(|p| p.as_os_str().as_bytes()).unwrap_or(&[]);
    put(&mut buf, kp);
    buf
}

fn decode(mut b: &[u8]) -> Option<Handoff> {
    use std::os::unix::ffi::OsStrExt;
    b = b.strip_prefix(MAGIC)?;
    let path = PathBuf::from(std::ffi::OsStr::from_bytes(get(&mut b)?));
    let has_pw = get(&mut b)? == [1];
    let pw = get(&mut b)?;
    let password = has_pw.then(|| Zeroizing::new(String::from_utf8_lossy(pw).into_owned()));
    let has_kf = get(&mut b)? == [1];
    let kf = get(&mut b)?;
    let keyfile = has_kf.then(|| Zeroizing::new(kf.to_vec()));
    let kp = get(&mut b)?;
    let keyfile_path = (!kp.is_empty()).then(|| PathBuf::from(std::ffi::OsStr::from_bytes(kp)));
    let creds = VaultCredentials::from_parts(password, keyfile, keyfile_path).ok()?;
    Some(Handoff { vault_path: path, creds })
}

/// Replaces this process with `exe` run with `args`, handing over `handoff`
/// (the unlocked vault) when given. Returns only if that failed.
#[cfg(target_os = "linux")]
pub fn exec_restart(exe: &Path, args: &[String], handoff: Option<&Handoff>) -> anyhow::Error {
    use std::ffi::CString;
    use std::os::unix::ffi::OsStrExt;

    let mut fd: libc::c_int = -1;
    if let Some(h) = handoff {
        let buf = encode(h);
        let name = CString::new(MEMFD_NAME).unwrap();
        // No MFD_CLOEXEC: this one descriptor is meant to survive the exec.
        fd = unsafe { libc::memfd_create(name.as_ptr(), libc::MFD_ALLOW_SEALING) };
        if fd < 0 {
            return anyhow::anyhow!("memfd_create: {}", std::io::Error::last_os_error());
        }
        let mut off = 0;
        while off < buf.len() {
            let n = unsafe { libc::write(fd, buf[off..].as_ptr().cast(), buf.len() - off) };
            if n <= 0 {
                let e = std::io::Error::last_os_error();
                unsafe { libc::close(fd) };
                return anyhow::anyhow!("write handoff: {e}");
            }
            off += n as usize;
        }
        unsafe {
            libc::lseek(fd, 0, libc::SEEK_SET);
            libc::fcntl(
                fd,
                libc::F_ADD_SEALS,
                libc::F_SEAL_SEAL | libc::F_SEAL_SHRINK | libc::F_SEAL_GROW | libc::F_SEAL_WRITE,
            );
        }
    }

    let cstr = |b: &[u8]| CString::new(b.to_vec()).ok();
    let Some(exe_c) = cstr(exe.as_os_str().as_bytes()) else {
        return anyhow::anyhow!("bad executable path");
    };
    let mut argv: Vec<CString> = vec![exe_c.clone()];
    argv.extend(args.iter().filter_map(|a| cstr(a.as_bytes())));
    let mut envp: Vec<CString> = std::env::vars_os()
        .filter(|(k, _)| k != ENV_FD && k != ENV_RESTARTED)
        .filter_map(|(k, v)| {
            let mut kv = k.as_bytes().to_vec();
            kv.push(b'=');
            kv.extend_from_slice(v.as_bytes());
            cstr(&kv)
        })
        .collect();
    envp.push(CString::new(format!("{ENV_RESTARTED}=1")).unwrap());
    if fd >= 0 {
        envp.push(CString::new(format!("{ENV_FD}={fd}")).unwrap());
    }
    let mut argv_p: Vec<*const libc::c_char> = argv.iter().map(|c| c.as_ptr()).collect();
    argv_p.push(std::ptr::null());
    let mut envp_p: Vec<*const libc::c_char> = envp.iter().map(|c| c.as_ptr()).collect();
    envp_p.push(std::ptr::null());

    unsafe { libc::execve(exe_c.as_ptr(), argv_p.as_ptr(), envp_p.as_ptr()) };
    let e = std::io::Error::last_os_error();
    if fd >= 0 {
        unsafe { libc::close(fd) };
    }
    anyhow::anyhow!("exec {}: {e}", exe.display())
}

#[cfg(not(target_os = "linux"))]
pub fn exec_restart(_exe: &Path, _args: &[String], _handoff: Option<&Handoff>) -> anyhow::Error {
    anyhow::anyhow!("restarting in place is only supported on Linux")
}

/// In a restarted image: reads and closes the handoff memfd, if there is one.
/// Call once, early, after `security::harden_process`.
#[cfg(target_os = "linux")]
pub fn take() -> Option<Handoff> {
    let fd: libc::c_int = std::env::var(ENV_FD).ok()?.parse().ok()?;
    // Only our own sealed memfd, never some other inherited descriptor.
    let target = std::fs::read_link(format!("/proc/self/fd/{fd}")).ok()?;
    if !target.to_string_lossy().starts_with(&format!("/memfd:{MEMFD_NAME}")) {
        return None;
    }
    let mut buf = Zeroizing::new(Vec::new());
    let mut chunk = [0u8; 4096];
    loop {
        let n = unsafe { libc::read(fd, chunk.as_mut_ptr().cast(), chunk.len()) };
        if n <= 0 {
            break;
        }
        buf.extend_from_slice(&chunk[..n as usize]);
    }
    chunk.fill(0);
    unsafe { libc::close(fd) };
    decode(&buf)
}

#[cfg(not(target_os = "linux"))]
pub fn take() -> Option<Handoff> {
    None
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn handoff_roundtrips_password_and_keyfile() {
        let creds = VaultCredentials::from_parts(
            Some(Zeroizing::new("correct horse".into())),
            Some(Zeroizing::new(vec![1, 2, 3])),
            Some(PathBuf::from("/k/key.keyx")),
        )
        .unwrap();
        let h = Handoff { vault_path: PathBuf::from("/v/ben.kdbx"), creds };
        let back = decode(&encode(&h)).unwrap();
        assert_eq!(back.vault_path, PathBuf::from("/v/ben.kdbx"));
        assert_eq!(back.creds.password_str(), Some("correct horse"));
        assert_eq!(back.creds.keyfile_bytes(), Some(&[1u8, 2, 3][..]));
        assert_eq!(back.creds.keyfile_path(), Some(Path::new("/k/key.keyx")));
        assert!(decode(b"garbage").is_none());
    }
}
