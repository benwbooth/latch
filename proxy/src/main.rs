//! `latch-proxy`: Native Messaging host connecting browser extensions
//! (Latch Browser and KeePassXC-Browser) to the running Latch desktop app.
//!
//! Speaks Chrome/Firefox Native Messaging (4-byte native-endian length prefix +
//! UTF-8 JSON payload on stdin/stdout) and relays JSON frames over Latch's
//! per-user local socket (`$XDG_RUNTIME_DIR/io.github.benwbooth.Latch.BrowserServer`).

#[cfg(not(unix))]
use anyhow::bail;
use anyhow::Result;
use std::io::{self, Read, Write};
use std::path::PathBuf;

const MAX_MSG_LEN: usize = 1024 * 1024;

fn read_native_message(stdin: &mut impl Read) -> io::Result<Option<Vec<u8>>> {
    let mut len_buf = [0u8; 4];
    match stdin.read_exact(&mut len_buf) {
        Ok(()) => {}
        Err(e) if e.kind() == io::ErrorKind::UnexpectedEof => return Ok(None),
        Err(e) => return Err(e),
    }
    let len = u32::from_ne_bytes(len_buf) as usize;
    if len == 0 || len > MAX_MSG_LEN {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            format!("invalid native message length: {len}"),
        ));
    }
    let mut payload = vec![0u8; len];
    stdin.read_exact(&mut payload)?;
    Ok(Some(payload))
}

fn write_native_message(stdout: &mut impl Write, payload: &[u8]) -> io::Result<()> {
    let len = (payload.len() as u32).to_ne_bytes();
    stdout.write_all(&len)?;
    stdout.write_all(payload)?;
    stdout.flush()
}

#[cfg(unix)]
fn socket_candidates() -> Vec<PathBuf> {
    let mut out = Vec::new();
    if let Ok(d) = std::env::var("XDG_RUNTIME_DIR") {
        if !d.is_empty() {
            out.push(PathBuf::from(&d).join("io.github.benwbooth.Latch.BrowserServer"));
            out.push(
                PathBuf::from(&d)
                    .join("app")
                    .join("org.keepassxc.KeePassXC")
                    .join("org.keepassxc.KeePassXC.BrowserServer"),
            );
            out.push(PathBuf::from(&d).join("org.keepassxc.KeePassXC.BrowserServer"));
        }
    }
    out.push(std::env::temp_dir().join("io.github.benwbooth.Latch.BrowserServer"));
    out.push(std::env::temp_dir().join("org.keepassxc.KeePassXC.BrowserServer"));
    out
}

#[cfg(unix)]
fn connect_latch() -> Option<std::os::unix::net::UnixStream> {
    socket_candidates()
        .into_iter()
        .find_map(|path| std::os::unix::net::UnixStream::connect(path).ok())
}

/// Relay Latch's replies to the browser. Replies are raw JSON frames on the
/// socket, and one reply can arrive split over several reads, so partial
/// frames are kept until the rest arrives (dropping them lost the reply and
/// left every later request in the extension waiting forever).
#[cfg(unix)]
fn relay_replies(mut sock_read: std::os::unix::net::UnixStream) {
    let mut buf = vec![0u8; 64 * 1024];
    let mut pending: Vec<u8> = Vec::new();
    loop {
        let n = match sock_read.read(&mut buf) {
            Ok(0) | Err(_) => break,
            Ok(n) => n,
        };
        pending.extend_from_slice(&buf[..n]);
        let mut consumed = 0usize;
        {
            let mut des = serde_json::Deserializer::from_slice(&pending).into_iter::<serde_json::Value>();
            while let Some(item) = des.next() {
                match item {
                    Ok(val) => {
                        consumed = des.byte_offset();
                        let Ok(bytes) = serde_json::to_vec(&val) else { continue };
                        if write_native_message(&mut io::stdout().lock(), &bytes).is_err() {
                            std::process::exit(0);
                        }
                    }
                    Err(e) if e.is_eof() => break,
                    Err(_) => {
                        consumed = pending.len();
                        break;
                    }
                }
            }
        }
        pending.drain(..consumed);
        if pending.len() > 2 * MAX_MSG_LEN {
            break;
        }
    }
    // Latch quit or restarted: end the proxy so the browser sees the port
    // disconnect and reconnects to the new Latch on its next request.
    std::process::exit(0);
}

#[cfg(unix)]
fn run() -> Result<()> {
    use std::os::unix::net::UnixStream;

    let mut stdin = io::stdin().lock();
    let mut sock: Option<UnixStream> = None;
    while let Some(payload) = read_native_message(&mut stdin)? {
        // Latch may not be running when the browser starts us; try again on
        // every message instead of answering "not running" forever.
        if sock.is_none() {
            if let Some(s) = connect_latch() {
                let reader = s.try_clone()?;
                std::thread::spawn(move || relay_replies(reader));
                sock = Some(s);
            }
        }
        let Some(s) = sock.as_mut() else {
            // Tell browser cleanly that Latch is not running (KeePassXC errorCode 5).
            let action = serde_json::from_slice::<serde_json::Value>(&payload)
                .ok()
                .and_then(|v| v["action"].as_str().map(str::to_string))
                .unwrap_or_default();
            let err = serde_json::json!({
                "action": action,
                "errorCode": "5",
                "error": "Latch is not running or browser integration is disabled."
            });
            write_native_message(&mut io::stdout().lock(), err.to_string().as_bytes())?;
            continue;
        };
        if s.write_all(&payload).is_err() || s.flush().is_err() {
            break;
        }
    }
    if let Some(s) = sock {
        let _ = s.shutdown(std::net::Shutdown::Write);
    }
    Ok(())
}

#[cfg(not(unix))]
fn run() -> Result<()> {
    bail!("Windows named pipe proxy support is configured via Latch installer")
}

fn main() {
    if let Err(e) = run() {
        eprintln!("latch-proxy: {e:#}");
        std::process::exit(1);
    }
}
