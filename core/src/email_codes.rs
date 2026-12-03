//! Sign-in codes that sites email: Almanac (Ben's mail app) finds them in
//! new mail and answers over D-Bus (`org.craft.Almanac.Codes`). The browser
//! extension asks through Latch (`latch-email-code`) after a site says it
//! sent a code, polling until the mail arrives.

use serde_json::Value;

/// The newest code in mail that arrived at or after `since` (unix seconds),
/// preferring mail from `host`'s site: {code, from, subject, date}. None when
/// Almanac isn't running or no code has arrived yet.
#[cfg(target_os = "linux")]
pub fn recent_code(host: &str, since: i64) -> Option<Value> {
    let conn = zbus::blocking::Connection::session().ok()?;
    let reply = conn
        .call_method(
            Some("org.craft.Almanac.Codes"),
            "/Codes",
            Some("org.craft.Almanac.Codes"),
            "RecentCode",
            &(host, since),
        )
        .ok()?;
    let json: String = reply.body().deserialize().ok()?;
    let v: Value = serde_json::from_str(&json).ok()?;
    v["code"].as_str().filter(|c| !c.is_empty())?;
    Some(v)
}

#[cfg(not(target_os = "linux"))]
pub fn recent_code(_host: &str, _since: i64) -> Option<Value> {
    None
}

/// Whether Almanac offers codes at all (for the extension to say so).
#[cfg(target_os = "linux")]
pub fn available() -> bool {
    let Ok(conn) = zbus::blocking::Connection::session() else { return false };
    let Ok(dbus) = zbus::blocking::fdo::DBusProxy::new(&conn) else { return false };
    zbus::names::BusName::try_from("org.craft.Almanac.Codes")
        .ok()
        .and_then(|n| dbus.name_has_owner(n).ok())
        .unwrap_or(false)
}

#[cfg(not(target_os = "linux"))]
pub fn available() -> bool {
    false
}
