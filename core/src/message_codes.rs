//! Sign-in codes that sites text: BlueBubbles (iMessage/SMS from the Mac)
//! keeps its server address and key in the app's settings file, so Latch
//! asks that server for the newest messages and picks the code out. Nothing
//! to set up: if BlueBubbles is signed in on this computer, this works.
//!
//! Only messages that arrived after the sign-in started are looked at, and
//! only a code next to words like "code", "verification" or "sign in" counts.

use serde_json::{json, Value};
use std::path::PathBuf;
use std::time::Duration;

/// Where BlueBubbles keeps its settings: the Flatpak, then a plain install.
/// `LATCH_BLUEBUBBLES_PREFS` names another file (tests).
fn prefs_paths() -> Vec<PathBuf> {
    if let Some(p) = std::env::var_os("LATCH_BLUEBUBBLES_PREFS").filter(|p| !p.is_empty()) {
        return vec![PathBuf::from(p)];
    }
    let mut out = Vec::new();
    if let Some(home) = dirs::home_dir() {
        out.push(home.join(".var/app/app.bluebubbles.BlueBubbles/data/bluebubbles/shared_preferences.json"));
    }
    if let Some(data) = dirs::data_dir() {
        out.push(data.join("bluebubbles/shared_preferences.json"));
        out.push(data.join("app.bluebubbles.BlueBubbles/bluebubbles/shared_preferences.json"));
    }
    out
}

struct Server {
    address: String,
    key: String,
    headers: Vec<(String, String)>,
}

fn server() -> Option<Server> {
    for path in prefs_paths() {
        let Ok(raw) = std::fs::read_to_string(&path) else { continue };
        let Ok(v) = serde_json::from_str::<Value>(&raw) else { continue };
        // Flutter's own store prefixes keys with "flutter."; BlueBubbles' doesn't.
        let get = |k: &str| v[k].as_str().or_else(|| v[format!("flutter.{k}")].as_str()).unwrap_or("").trim().to_string();
        let address = get("serverAddress").trim_end_matches('/').to_string();
        let key = get("guidAuthKey");
        if !(address.starts_with("http://") || address.starts_with("https://")) || key.is_empty() {
            continue;
        }
        // Extra headers some tunnels need, saved as a JSON object in a string.
        let headers = serde_json::from_str::<Value>(&get("customHeaders"))
            .ok()
            .and_then(|h| h.as_object().cloned())
            .map(|h| h.into_iter().filter_map(|(k, v)| Some((k, v.as_str()?.to_string()))).collect())
            .unwrap_or_default();
        return Some(Server { address, key, headers });
    }
    None
}

/// Whether BlueBubbles is signed in on this computer (for the extension to say so).
pub fn available() -> bool {
    server().is_some()
}

/// The newest code in a message that arrived at or after `since` (unix
/// seconds), preferring one that names `host`'s site: {code, from, date}.
/// None when BlueBubbles isn't set up, its server can't be reached, or no
/// code has arrived yet.
pub fn recent_code(host: &str, since: i64) -> Option<Value> {
    let s = server()?;
    let agent = ureq::AgentBuilder::new().timeout(Duration::from_secs(8)).build();
    let mut req = agent.post(&format!("{}/api/v1/message/query", s.address)).query("password", &s.key);
    for (k, v) in &s.headers {
        req = req.set(k, v);
    }
    let reply: Value = req
        .send_json(json!({
            "limit": 40,
            "offset": 0,
            "after": since.saturating_mul(1000),
            "sort": "DESC",
            "with": ["handle"],
        }))
        .ok()?
        .into_json()
        .ok()?;
    pick(reply["data"].as_array()?, host, since)
}

/// The code to use out of the server's messages (newest first).
fn pick(messages: &[Value], host: &str, since: i64) -> Option<Value> {
    let word = site_word(host);
    let mut fallback: Option<Value> = None;
    for m in messages {
        let date = m["dateCreated"].as_i64().unwrap_or(0) / 1000;
        if date < since || m["isFromMe"].as_bool().unwrap_or(false) {
            continue;
        }
        let text = m["text"].as_str().unwrap_or("");
        let Some(code) = extract(text) else { continue };
        let sender = m["handle"]["address"].as_str().unwrap_or("");
        let found = json!({
            "code": code,
            "from": if sender.is_empty() { "a text message".to_string() } else { format!("a text message ({sender})") },
            "date": date,
        });
        if word.len() >= 3 && format!("{text} {sender}").to_lowercase().contains(&word) {
            return Some(found);
        }
        if fallback.is_none() {
            fallback = Some(found);
        }
    }
    fallback
}

/// The registrable part of a host ("accounts.example.co.uk" → "example").
fn site_word(host: &str) -> String {
    let parts: Vec<&str> = host.trim().trim_end_matches('.').split('.').filter(|p| !p.is_empty()).collect();
    let n = parts.len();
    let word = if n >= 3 && parts[n - 2].len() <= 3 && parts[n - 1].len() == 2 {
        parts[n - 3]
    } else if n >= 2 {
        parts[n - 2]
    } else {
        parts.first().copied().unwrap_or("")
    };
    word.to_lowercase()
}

/// A run of letters and digits in the text, with where it sits.
struct Token<'a> {
    text: &'a str,
    start: usize,
    end: usize,
}

fn tokens(text: &str) -> Vec<Token<'_>> {
    let mut out = Vec::new();
    let mut start = None;
    for (i, c) in text.char_indices() {
        if c.is_alphanumeric() {
            start.get_or_insert(i);
        } else if let Some(s) = start.take() {
            out.push(Token { text: &text[s..i], start: s, end: i });
        }
    }
    if let Some(s) = start {
        out.push(Token { text: &text[s..], start: s, end: text.len() });
    }
    out
}

fn is_digits(s: &str) -> bool {
    !s.is_empty() && s.bytes().all(|b| b.is_ascii_digit())
}

/// Whether token `i` is a word that says a code is near.
fn is_keyword(toks: &[Token], i: usize) -> bool {
    let w = toks[i].text.to_lowercase();
    let prev = if i > 0 { toks[i - 1].text.to_lowercase() } else { String::new() };
    matches!(
        w.as_str(),
        "code" | "codes" | "passcode" | "pin" | "otp" | "verification" | "verify" | "security" | "login" | "signin" | "2fa" | "password"
    ) || w.starts_with("confirm")
        || w.starts_with("authenticat")
        || (w == "time" && prev == "one")
        || (w == "in" && (prev == "sign" || prev == "log"))
        || (w == "factor" && prev == "two")
}

/// The code in a message: the candidate nearest a code word (within ~100
/// characters). Candidates are 4–8 digits, "123 456" / "123-456", or 6–8
/// capitals and digits mixed; never a phone number, an amount, a year, or
/// the tail of a card number.
pub fn extract(text: &str) -> Option<String> {
    let text: String = text.chars().take(4000).collect();
    let toks = tokens(&text);
    let keywords: Vec<(usize, usize)> = (0..toks.len()).filter(|&i| is_keyword(&toks, i)).map(|i| (toks[i].start, toks[i].end)).collect();
    if keywords.is_empty() {
        return None;
    }
    // What joins two neighbouring tokens ("-", " ", ". " …).
    let gap = |a: usize, b: usize| &text[toks[a].end..toks[b].start];
    // Digits tied to their neighbour like the parts of a phone number or date.
    let chained = |a: usize, b: usize| is_digits(toks[a].text) && is_digits(toks[b].text) && matches!(gap(a, b), "-" | "." | "/" | ") " | ")");

    let mut best: Option<(usize, String)> = None;
    let mut i = 0;
    while i < toks.len() {
        let t = &toks[i];
        let before = text[..t.start].chars().next_back();
        let prev_word = if i > 0 { toks[i - 1].text.to_lowercase() } else { String::new() };
        let mut span = (t.start, t.end);
        let mut code: Option<String> = None;
        let mut used = 1;

        if is_digits(t.text) {
            let tied_before = i > 0 && chained(i - 1, i);
            let tied_after = i + 1 < toks.len() && chained(i, i + 1);
            let pair = i + 1 < toks.len()
                && t.text.len() == 3
                && toks[i + 1].text.len() == 3
                && is_digits(toks[i + 1].text)
                && matches!(gap(i, i + 1), " " | "-")
                && !(i + 2 < toks.len() && chained(i + 1, i + 2));
            if pair && !tied_before {
                code = Some(format!("{}{}", t.text, toks[i + 1].text));
                span = (t.start, toks[i + 1].end);
                used = 2;
            } else if !tied_before && !tied_after && (4..=8).contains(&t.text.len()) {
                let year = t.text.len() == 4 && (t.text.starts_with("19") || t.text.starts_with("20"));
                let money = matches!(before, Some('$' | '€' | '£' | '#' | '*' | '•' | '+'));
                let card_tail = matches!(prev_word.as_str(), "ending" | "ends") || (prev_word == "in" && i > 1 && toks[i - 2].text.eq_ignore_ascii_case("ending"));
                if !year && !money && !card_tail {
                    code = Some(t.text.to_string());
                }
            }
        } else if (6..=8).contains(&t.text.len()) && t.text.bytes().all(|b| b.is_ascii_uppercase() || b.is_ascii_digit()) {
            let digits = t.text.bytes().filter(|b| b.is_ascii_digit()).count();
            if digits >= 2 && digits < t.text.len() {
                code = Some(t.text.to_string());
            }
        }

        if let Some(code) = code {
            let distance = keywords
                .iter()
                .map(|&(s, e)| if span.0 >= e { span.0 - e } else if span.1 <= s { s - span.1 } else { 0 })
                .min()
                .unwrap_or(usize::MAX);
            if distance <= 100 && best.as_ref().map(|(d, _)| distance < *d).unwrap_or(true) {
                best = Some((distance, code));
            }
        }
        i += used;
    }
    best.map(|(_, c)| c)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn codes_are_found_next_to_their_words() {
        assert_eq!(extract("Your verification code is 482913"), Some("482913".into()));
        assert_eq!(extract("G-731204 is your Google verification code."), Some("731204".into()));
        assert_eq!(extract("Use 731 204 to sign in. It expires in 10 minutes."), Some("731204".into()));
        assert_eq!(extract("Your one-time passcode: K7P2QX"), Some("K7P2QX".into()));
        assert_eq!(extract("Example: 9921 is your security code. Don't share it."), Some("9921".into()));
    }

    #[test]
    fn other_numbers_are_not_codes() {
        assert_eq!(extract("Thanks for your order #55512 placed in 2024."), None);
        assert_eq!(extract("Your code: 9921. Questions? Call 555-123-4567."), Some("9921".into()));
        assert_eq!(extract("Call (555) 123-4567 to verify your account."), None);
        assert_eq!(extract("A charge of $1250 on card ending in 4417 needs you to confirm."), None);
        assert_eq!(extract("Your appointment is confirmed for 12/08/2026."), None);
        assert_eq!(extract("See you at 5"), None);
    }

    fn msg(text: &str, from: &str, date_s: i64, me: bool) -> Value {
        json!({"text": text, "dateCreated": date_s * 1000, "isFromMe": me, "handle": {"address": from}})
    }

    #[test]
    fn the_sites_own_new_message_wins() {
        let all = vec![
            msg("Your Other code is 111111", "22000", 1300, false),
            msg("482913 is your Example verification code", "12345", 1200, false),
            msg("my code is 999999", "+15550001111", 1250, true),
            msg("Your Example code is 000000", "12345", 900, false),
        ];
        assert_eq!(pick(&all, "login.example.com", 1000).unwrap()["code"], "482913");
        assert_eq!(pick(&all, "unknown.net", 1000).unwrap()["code"], "111111");
        assert_eq!(pick(&all, "example.com", 1400), None);
    }
}
