//! Which entry was auto-typed into which window, so the Quick Auto-Type picker
//! can preselect it next time. Kept in `<data dir>/autotype-history.json`:
//! window key (title without the app's own name, lowercased, plus app id) →
//! entry uuid and when it was last used. Only the newest `LIMIT` are kept.

use std::collections::HashMap;
use std::path::{Path, PathBuf};

use serde::{Deserialize, Serialize};

const LIMIT: usize = 1000;

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
struct Pick {
    uuid: String,
    /// Unix seconds.
    used: i64,
}

#[derive(Debug, Default, Serialize, Deserialize)]
pub struct History {
    windows: HashMap<String, Pick>,
}

fn path() -> PathBuf {
    crate::paths::data_dir().join("autotype-history.json")
}

/// The history key for a window.
pub fn window_key(title: &str, app_id: &str) -> String {
    format!("{}\u{1}{}", crate::vault::strip_app_suffix(title, app_id).trim().to_lowercase(), app_id)
}

impl History {
    pub fn load() -> Self {
        Self::load_from(&path())
    }

    fn load_from(path: &Path) -> Self {
        std::fs::read_to_string(path)
            .ok()
            .and_then(|text| serde_json::from_str(&text).ok())
            .unwrap_or_default()
    }

    /// The entry last typed into this window.
    pub fn last_pick(&self, title: &str, app_id: &str) -> Option<&str> {
        self.windows.get(&window_key(title, app_id)).map(|p| p.uuid.as_str())
    }

    /// When each entry was last auto-typed anywhere (unix seconds).
    pub fn last_used(&self) -> HashMap<&str, i64> {
        let mut out: HashMap<&str, i64> = HashMap::new();
        for p in self.windows.values() {
            let t = out.entry(p.uuid.as_str()).or_default();
            *t = (*t).max(p.used);
        }
        out
    }

    pub fn record(&mut self, title: &str, app_id: &str, uuid: &str, now: i64) {
        if title.trim().is_empty() {
            return;
        }
        self.windows.insert(window_key(title, app_id), Pick { uuid: uuid.to_string(), used: now });
        if self.windows.len() > LIMIT {
            let mut by_age: Vec<(String, i64)> = self.windows.iter().map(|(k, p)| (k.clone(), p.used)).collect();
            by_age.sort_by_key(|(_, used)| std::cmp::Reverse(*used));
            for (key, _) in by_age.into_iter().skip(LIMIT) {
                self.windows.remove(&key);
            }
        }
    }

    pub fn save(&self) -> anyhow::Result<()> {
        self.save_to(&path())
    }

    fn save_to(&self, path: &Path) -> anyhow::Result<()> {
        if let Some(dir) = path.parent() {
            std::fs::create_dir_all(dir)?;
        }
        let tmp = path.with_extension("json.tmp");
        std::fs::write(&tmp, serde_json::to_string(self)?)?;
        std::fs::rename(&tmp, path)?;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn remembers_picks_per_window_and_keeps_the_newest() {
        let dir = tempfile::tempdir().unwrap();
        let file = dir.path().join("h.json");
        let mut h = History::default();
        h.record("Sign in — Brave", "brave-browser", "a", 10);
        h.record("Sign in", "brave-browser", "b", 20); // same window key: replaced
        h.record("Sign in", "firefox", "c", 30);
        h.save_to(&file).unwrap();
        let h = History::load_from(&file);
        assert_eq!(h.last_pick("Sign in - Brave", "brave-browser"), Some("b"));
        assert_eq!(h.last_pick("Sign in", "firefox"), Some("c"));
        assert_eq!(h.last_used().get("b"), Some(&20));

        let mut big = History::default();
        for i in 0..(LIMIT + 5) {
            big.record(&format!("w{i}"), "", &format!("u{i}"), i as i64);
        }
        assert_eq!(big.windows.len(), LIMIT);
        assert!(big.last_pick("w0", "").is_none());
        assert_eq!(big.last_pick(&format!("w{}", LIMIT + 4), ""), Some(format!("u{}", LIMIT + 4).as_str()));
    }
}
