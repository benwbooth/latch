//! Cross-platform desktop helpers: open URLs and native file open/save pickers
//! (uses XDG Desktop Portal `FileChooser` on Linux so Grove's picker opens
//! natively on Arbor/Hearth).

use anyhow::{anyhow, bail, Result};
use std::process::{Command, Stdio};

pub fn open_url(url: &str) {
    let u = url.trim();
    if u.is_empty() {
        return;
    }
    let normalized = if u.contains("://") {
        u.to_string()
    } else {
        format!("https://{u}")
    };
    #[cfg(target_os = "linux")]
    let cmd = ("xdg-open", vec![normalized]);
    #[cfg(target_os = "macos")]
    let cmd = ("open", vec![normalized]);
    #[cfg(target_os = "windows")]
    let cmd = ("cmd", vec!["/C".into(), "start".into(), "".into(), normalized]);
    #[cfg(not(any(target_os = "linux", target_os = "macos", target_os = "windows")))]
    let cmd = ("xdg-open", vec![normalized]);

    if let Ok(mut c) = Command::new(cmd.0)
        .args(&cmd.1)
        .stdin(Stdio::null())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .spawn()
    {
        let _ = c.wait();
    }
}

#[cfg(target_os = "linux")]
pub fn choose_file(title: &str, save_mode: bool, _filter_kdbx: bool) -> Result<Option<String>> {
    use std::collections::HashMap;
    use zbus::zvariant::{OwnedValue, Value};

    let conn = zbus::blocking::Connection::session()?;
    let token = format!(
        "latch{}_{}",
        std::process::id(),
        std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.subsec_nanos())
            .unwrap_or(0)
    );
    let sender = conn
        .unique_name()
        .ok_or_else(|| anyhow!("no D-Bus name"))?
        .trim_start_matches(':')
        .replace('.', "_");
    let path = format!("/org/freedesktop/portal/desktop/request/{sender}/{token}");
    let request = zbus::blocking::Proxy::new(
        &conn,
        "org.freedesktop.portal.Desktop",
        path.as_str(),
        "org.freedesktop.portal.Request",
    )?;
    let mut responses = request.receive_signal("Response")?;

    let mut opts: HashMap<&str, Value> = HashMap::new();
    opts.insert("handle_token", Value::from(token.as_str()));
    opts.insert(
        "accept_label",
        Value::from(if save_mode { "Save" } else { "Open" }),
    );
    if save_mode {
        opts.insert("current_name", Value::from("Passwords.kdbx"));
    }

    let method = if save_mode { "SaveFile" } else { "OpenFile" };
    conn.call_method(
        Some("org.freedesktop.portal.Desktop"),
        "/org/freedesktop/portal/desktop",
        Some("org.freedesktop.portal.FileChooser"),
        method,
        &("", title, opts),
    )
    .map_err(|e| anyhow!("File chooser unavailable: {e}"))?;

    let Some(msg) = responses.next() else {
        bail!("File chooser closed unexpectedly.");
    };
    let (code, results): (u32, HashMap<String, OwnedValue>) = msg.body().deserialize()?;
    if code != 0 {
        return Ok(None);
    }
    let uris: Vec<String> = results
        .get("uris")
        .and_then(|v| Vec::<String>::try_from(v.try_clone().ok()?).ok())
        .unwrap_or_default();
    let Some(uri) = uris.first() else {
        return Ok(None);
    };
    let p = uri.strip_prefix("file://").unwrap_or(uri);
    Ok(Some(percent_decode(p)))
}

#[cfg(not(target_os = "linux"))]
pub fn choose_file(_title: &str, _save_mode: bool, _filter_kdbx: bool) -> Result<Option<String>> {
    Ok(None)
}

#[cfg(target_os = "linux")]
fn percent_decode(s: &str) -> String {
    let b = s.as_bytes();
    let mut out = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        if b[i] == b'%' && i + 2 < b.len() {
            if let Ok(v) = u8::from_str_radix(&s[i + 1..i + 3], 16) {
                out.push(v);
                i += 3;
                continue;
            }
        }
        out.push(b[i]);
        i += 1;
    }
    String::from_utf8_lossy(&out).into_owned()
}
