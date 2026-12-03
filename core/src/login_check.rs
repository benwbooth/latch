//! "Check Logins": the browser extension signs in to each chosen entry's site
//! in a window of its own and reports what happened, so stale accounts and
//! wrong passwords show up in one list.
//!
//! Latch only hands out jobs and keeps the results. The extension drives the
//! browser: Latch starts a run by opening `TRIGGER_URL` (a `.invalid` host
//! that never resolves), which the extension notices and then asks for jobs
//! over its encrypted connection (`latch-login-check-next`), reporting each
//! result back (`latch-login-check-result`). Results hold no secrets and are
//! kept across runs in `login-check.json`, newest per entry.

use serde::{Deserialize, Serialize};
use std::collections::{HashMap, VecDeque};
use std::path::PathBuf;

/// Opening this in the browser starts a run in the Latch extension.
pub const TRIGGER_URL: &str = "http://latch-login-check.invalid/start";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CheckResult {
    pub uuid: String,
    pub title: String,
    pub url: String,
    /// ok | needs-2fa | rejected | captcha | no-form | unclear | unreachable | skipped
    pub status: String,
    pub detail: String,
    #[serde(default)]
    pub final_url: String,
    /// RFC 3339.
    pub checked_at: String,
}

#[derive(Debug, Default)]
pub struct LoginCheckRun {
    queue: VecDeque<String>,
    pub total: usize,
    pub done: usize,
    /// The entry the extension is checking now: (job id, uuid, title).
    pub current: Option<(u64, String, String)>,
    next_id: u64,
    pub running: bool,
    /// Why the extension couldn't run it, when it said so.
    pub error: Option<String>,
    /// When the run started, to tell a run nobody picked up.
    pub started: Option<std::time::Instant>,
}

impl LoginCheckRun {
    pub fn start(&mut self, uuids: Vec<String>) {
        self.total = uuids.len();
        self.queue = uuids.into();
        self.done = 0;
        self.current = None;
        self.running = self.total > 0;
        self.error = None;
        self.started = Some(std::time::Instant::now());
    }

    pub fn stop(&mut self) {
        self.queue.clear();
        self.current = None;
        self.running = false;
    }

    /// The next entry to check, with a job id the result must carry.
    pub fn next(&mut self) -> Option<(u64, String)> {
        if !self.running {
            return None;
        }
        self.error = None;
        // A job handed out but never answered (the tab crashed, the browser
        // restarted) counts as done; the run moves on.
        if self.current.take().is_some() {
            self.done += 1;
        }
        match self.queue.pop_front() {
            Some(uuid) => {
                self.next_id += 1;
                Some((self.next_id, uuid))
            }
            None => {
                self.running = false;
                None
            }
        }
    }

    pub fn set_current(&mut self, id: u64, uuid: String, title: String) {
        self.current = Some((id, uuid, title));
    }

    /// True when the result answers the job in progress.
    pub fn finish(&mut self, id: u64) -> bool {
        match &self.current {
            Some((cur, _, _)) if *cur == id => {
                self.current = None;
                self.done += 1;
                true
            }
            _ => false,
        }
    }
}

fn results_path() -> PathBuf {
    crate::paths::data_dir().join("login-check.json")
}

/// The newest result per entry, by uuid.
pub fn load_results() -> HashMap<String, CheckResult> {
    std::fs::read(results_path())
        .ok()
        .and_then(|b| serde_json::from_slice::<Vec<CheckResult>>(&b).ok())
        .map(|v| v.into_iter().map(|r| (r.uuid.clone(), r)).collect())
        .unwrap_or_default()
}

pub fn save_results(results: &HashMap<String, CheckResult>) {
    let mut v: Vec<&CheckResult> = results.values().collect();
    v.sort_by(|a, b| a.title.to_lowercase().cmp(&b.title.to_lowercase()));
    if let Ok(json) = serde_json::to_vec_pretty(&v) {
        let _ = crate::security::ensure_private_dir(&crate::paths::data_dir());
        let _ = crate::security::write_atomic_private(&results_path(), &json);
    }
}

/// Banking, payments, investments, crypto, taxes and government: left out of
/// runs unless asked for, since a burst of automated sign-ins there can lock
/// the account or set off fraud checks.
pub fn is_sensitive(title: &str, url: &str, group: &str) -> bool {
    const WORDS: &[&str] = &[
        "bank", "credit union", "creditunion", "credit card", "chase", "wellsfargo", "wells fargo",
        "citi", "capitalone", "capital one", "amex", "americanexpress", "american express",
        "discover.com", "paypal", "venmo", "zelle", "schwab", "fidelity", "vanguard", "etrade",
        "e*trade", "robinhood", "principal", "401k", "403b", "ira", "brokerage", "invest",
        "coinbase", "kraken", "binance", "gemini.com", "crypto", "bitcoin", "wallet", "mortgage",
        "loan", "irs", "tax", "turbotax", "h&r block", "ssa", "social security", "medicare",
        "treasury", "dmv", "edd", "unemployment", "payroll", "adp", "paychex", "insurance",
    ];
    let host = url
        .split("://")
        .nth(1)
        .unwrap_or(url)
        .split(['/', ':', '?', '#'])
        .next()
        .unwrap_or("")
        .to_lowercase();
    if host.ends_with(".gov") || host.ends_with(".mil") || host.contains(".gov.") {
        return true;
    }
    let hay = format!("{} {} {}", title, host, group).to_lowercase();
    WORDS.iter().any(|w| {
        // Short words only as whole words ("ira" not in "spiral").
        if w.len() <= 3 {
            hay.split(|c: char| !c.is_alphanumeric()).any(|t| t == *w)
        } else {
            hay.contains(w)
        }
    })
}

/// The entry's URL as something a browser can open.
pub fn openable_url(url: &str) -> Option<String> {
    let u = url.trim();
    if u.is_empty() {
        return None;
    }
    if u.starts_with("http://") || u.starts_with("https://") {
        return Some(u.to_string());
    }
    if u.contains("://") {
        return None; // ssh://, ftp://, …
    }
    let host = u.split('/').next().unwrap_or("");
    if !host.contains('.') && host != "localhost" {
        return None;
    }
    Some(format!("https://{u}"))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sensitive_sites_are_recognized() {
        assert!(is_sensitive("Chase", "https://chase.com", ""));
        assert!(is_sensitive("x", "https://www.irs.gov/login", ""));
        assert!(is_sensitive("principal genedx retirement plan", "principal.com", ""));
        assert!(!is_sensitive("GitHub", "https://github.com", ""));
        assert!(!is_sensitive("spiral notes", "spiral.app", ""));
    }

    #[test]
    fn urls_are_made_openable() {
        assert_eq!(openable_url("github.com").as_deref(), Some("https://github.com"));
        assert_eq!(openable_url("https://a.b/c").as_deref(), Some("https://a.b/c"));
        assert_eq!(openable_url("ssh://host"), None);
        assert_eq!(openable_url("sms for ichat"), None);
    }

    #[test]
    fn runs_hand_out_jobs_and_count_results() {
        let mut run = LoginCheckRun::default();
        run.start(vec!["a".into(), "b".into()]);
        let (id, uuid) = run.next().unwrap();
        assert_eq!(uuid, "a");
        run.set_current(id, uuid, "A".into());
        assert!(run.finish(id));
        assert!(!run.finish(id));
        let (id2, _) = run.next().unwrap();
        run.set_current(id2, "b".into(), "B".into());
        assert!(run.next().is_none()); // unanswered job counts as done
        assert_eq!(run.done, 2);
        assert!(!run.running);
    }
}
