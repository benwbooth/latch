//! Cross-platform XDG / OS standard paths for Latch.

use std::path::PathBuf;

pub fn config_dir() -> PathBuf {
    if let Ok(d) = std::env::var("LATCH_CONFIG_DIR") {
        if !d.is_empty() {
            return PathBuf::from(d);
        }
    }
    dirs::config_dir()
        .unwrap_or_else(|| PathBuf::from("."))
        .join("latch")
}

pub fn data_dir() -> PathBuf {
    if let Ok(d) = std::env::var("LATCH_DATA_DIR") {
        if !d.is_empty() {
            return PathBuf::from(d);
        }
    }
    dirs::data_local_dir()
        .unwrap_or_else(|| PathBuf::from("."))
        .join("latch")
}

pub fn cache_dir() -> PathBuf {
    if let Ok(d) = std::env::var("LATCH_CACHE_DIR") {
        if !d.is_empty() {
            return PathBuf::from(d);
        }
    }
    dirs::cache_dir()
        .unwrap_or_else(|| PathBuf::from("."))
        .join("latch")
}

pub fn runtime_dir() -> PathBuf {
    if let Ok(d) = std::env::var("LATCH_RUNTIME_DIR") {
        if !d.is_empty() {
            return PathBuf::from(d);
        }
    }
    #[cfg(unix)]
    {
        if let Ok(d) = std::env::var("XDG_RUNTIME_DIR") {
            if !d.is_empty() {
                return PathBuf::from(d).join("latch");
            }
        }
        let uid = unsafe { libc::getuid() };
        std::env::temp_dir().join(format!("latch-{uid}"))
    }
    #[cfg(not(unix))]
    {
        std::env::temp_dir().join("latch")
    }
}

pub fn backups_dir() -> PathBuf {
    data_dir().join("backups")
}

pub fn settings_path() -> PathBuf {
    config_dir().join("settings.json")
}

pub fn hearth_settings_path() -> PathBuf {
    dirs::config_dir()
        .unwrap_or_else(|| PathBuf::from("."))
        .join("hearth")
        .join("settings.json")
}

pub fn portal_restore_token_path() -> PathBuf {
    cache_dir().join("portal_restore_token")
}

/// Primary Latch browser IPC socket path.
pub fn browser_socket_path() -> PathBuf {
    #[cfg(unix)]
    {
        if let Ok(d) = std::env::var("XDG_RUNTIME_DIR") {
            if !d.is_empty() {
                return PathBuf::from(d).join("io.github.benwbooth.Latch.BrowserServer");
            }
        }
        runtime_dir().join("browser.sock")
    }
    #[cfg(windows)]
    {
        PathBuf::from(r"\\.\pipe\io.github.benwbooth.Latch.BrowserServer")
    }
}

/// Optional drop-in KeePassXC-Browser compatible socket path (KeePassXC 2.7.2+
/// / 2.8.x Flatpak-compatible layout) so the upstream KeePassXC-Browser
/// extension and `keepassxc-proxy` can connect directly when enabled.
pub fn keepassxc_compat_socket_path() -> PathBuf {
    #[cfg(unix)]
    {
        if let Ok(d) = std::env::var("XDG_RUNTIME_DIR") {
            if !d.is_empty() {
                return PathBuf::from(d)
                    .join("app")
                    .join("org.keepassxc.KeePassXC")
                    .join("org.keepassxc.KeePassXC.BrowserServer");
            }
        }
        std::env::temp_dir().join("org.keepassxc.KeePassXC.BrowserServer")
    }
    #[cfg(windows)]
    {
        let user = std::env::var("USERNAME").unwrap_or_else(|_| "user".into());
        PathBuf::from(format!(r"\\.\pipe\org.keepassxc.KeePassXC.BrowserServer_{user}"))
    }
}

/// Legacy KeePassXC socket path (`$XDG_RUNTIME_DIR/org.keepassxc.KeePassXC.BrowserServer`),
/// symlinked to `keepassxc_compat_socket_path()` just like upstream KeePassXC 2.7.2+.
#[cfg(unix)]
pub fn keepassxc_legacy_compat_socket_path() -> PathBuf {
    if let Ok(d) = std::env::var("XDG_RUNTIME_DIR") {
        if !d.is_empty() {
            return PathBuf::from(d).join("org.keepassxc.KeePassXC.BrowserServer");
        }
    }
    std::env::temp_dir().join("org.keepassxc.KeePassXC.BrowserServer")
}
