//! `latch-core`: Cross-platform KeePass KDBX 3.1/4.x engine, Hearth/rclone
//! native cloud sync, KeePassXC-Browser NaCl protocol, RemoteDesktop Auto-Type,
//! global hotkeys, and system tray (zero Qt dependency).

#[cfg(feature = "desktop")]
pub mod auth;
#[cfg(feature = "desktop")]
pub mod autotype;
pub mod autotype_history;
pub mod browser;
pub mod cloud_sync;
pub mod email_codes;
pub mod config;
pub mod gdrive;
#[cfg(unix)]
pub mod handoff;
pub mod generator;
pub mod hearth;
#[cfg(feature = "desktop")]
pub mod hotkeys;
#[cfg(feature = "desktop")]
pub mod keyring_store;
pub mod login_check;
pub mod message_codes;
pub mod paths;
#[cfg(feature = "desktop")]
pub mod portal;
pub mod security;
pub mod totp;
#[cfg(feature = "desktop")]
pub mod tray;
pub mod vault;
