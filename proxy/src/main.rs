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
fn run() -> Result<()> {
    use std::os::unix::net::UnixStream;

    let mut stream = None;
    for path in socket_candidates() {
        if let Ok(s) = UnixStream::connect(&path) {
            stream = Some(s);
            break;
        }
    }
    let Some(mut sock_write) = stream else {
        // Tell browser cleanly that Latch is not running (KeePassXC errorCode 5).
        let mut stdin = io::stdin().lock();
        let mut stdout = io::stdout().lock();
        while let Ok(Some(msg)) = read_native_message(&mut stdin) {
            let action = serde_json::from_slice::<serde_json::Value>(&msg)
                .ok()
                .and_then(|v| v["action"].as_str().map(str::to_string))
                .unwrap_or_default();
            let err = serde_json::json!({
                "action": action,
                "errorCode": "5",
                "error": "Latch is not running or browser integration is disabled."
            });
            let _ = write_native_message(&mut stdout, err.to_string().as_bytes());
        }
        return Ok(());
    };

    let mut sock_read = sock_write.try_clone()?;

    // Reader thread: socket -> stdout (length-prefixed JSON).
    let reader = std::thread::spawn(move || {
        let mut stdout = io::stdout().lock();
        let mut buf = vec![0u8; MAX_MSG_LEN];
        loop {
            let n = match sock_read.read(&mut buf) {
                Ok(0) | Err(_) => break,
                Ok(n) => n,
            };
            let des = serde_json::Deserializer::from_slice(&buf[..n])
                .into_iter::<serde_json::Value>();
            for item in des {
                let Ok(val) = item else { break };
                if let Ok(bytes) = serde_json::to_vec(&val) {
                    if write_native_message(&mut stdout, &bytes).is_err() {
                        return;
                    }
                }
            }
        }
    });

    // Main thread: stdin -> socket.
    let mut stdin = io::stdin().lock();
    while let Some(payload) = read_native_message(&mut stdin)? {
        if sock_write.write_all(&payload).is_err() || sock_write.flush().is_err() {
            break;
        }
    }
    let _ = sock_write.shutdown(std::net::Shutdown::Write);
    let _ = reader.join();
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
