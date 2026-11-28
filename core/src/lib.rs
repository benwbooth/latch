//! `latch-core`: Cross-platform KeePass KDBX 3.1/4.x engine, Hearth/rclone
//! native cloud sync, KeePassXC-Browser NaCl protocol, RemoteDesktop Auto-Type,
//! global hotkeys, and system tray (zero Qt dependency).

pub mod auth;
pub mod autotype;
pub mod browser;
pub mod cloud_sync;
pub mod config;
pub mod gdrive;
pub mod generator;
pub mod hearth;
pub mod hotkeys;
pub mod paths;
pub mod portal;
pub mod security;
pub mod totp;
pub mod tray;
pub mod vault;
