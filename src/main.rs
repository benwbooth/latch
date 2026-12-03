//! Latch: cross-platform KeePass-compatible password manager with native cloud
//! sync, Hearth Hub rclone integration, KeePassXC-Browser NaCl protocol, and
//! RemoteDesktop Auto-Type.
//!
//!   latch                       open the window
//!   latch <vault.kdbx>          open a specific vault file
//!   latch --background          start hidden in the system tray
//!   latch --autotype [QUERY]    open the Spotlight-style Quick Auto-Type picker
//!   latch --type login|user|pass  Quick Auto-Type picker that types user Tab pass Enter, user Enter or pass Enter
//!   latch --lock                immediately lock the open vault
//!   latch --sample              launch with realistic sample data
//!   latch --screenshot FILE     grab the window off-screen and quit

mod bridge;
mod cli;
mod controller;
mod desktop;
mod single;
mod window_focus;

use bridge::ffi;
use cxx_qt_lib::QString;

fn main() {
    // Register the non-secret desktop identity while /proc is still readable.
    latch_core::portal::initialize();
    // Harden before opening any vault or reading credentials.
    latch_core::security::harden_process();
    // A Latch that restarted itself in place (`latch --restart`) may have
    // handed this image its unlocked vault: take it before anything else.
    #[cfg(target_os = "linux")]
    {
        controller::set_startup_handoff(latch_core::handoff::take());
        std::env::remove_var(latch_core::handoff::ENV_FD);
    }

    let args: Vec<String> = std::env::args().skip(1).collect();

    // Subcommand CLI (`latch ls`, `latch get`, `latch totp`, `latch gen`, `latch sync`, …)
    if let Some(cmd) = args.first() {
        if cli::COMMANDS.contains(&cmd.as_str()) {
            if let Err(e) = cli::run(cmd, args[1..].to_vec()) {
                eprintln!("latch: {e:#}");
                std::process::exit(1);
            }
            return;
        }
    }

    let mut autotype = false;
    let mut autotype_query = String::new();
    // `--type login|user|pass`: a typing shortcut's mode for the picker.
    let mut autotype_mode: Option<&'static str> = None;
    let mut lock = false;
    let mut restart = false;
    let mut background = false;
    let mut open_path = String::new();

    let mut i = 0;
    while i < args.len() {
        match args[i].as_str() {
            "--help" | "-h" => {
                print!("{}", cli::CLI_USAGE);
                return;
            }
            "--version" | "-V" => {
                println!("latch {}", env!("CARGO_PKG_VERSION"));
                return;
            }
            "--background" => {
                background = true;
                std::env::set_var("LATCH_BACKGROUND", "1");
            }
            "--autotype" => {
                autotype = true;
                if let Some(next) = args.get(i + 1).filter(|s| !s.starts_with('-')) {
                    autotype_query = next.clone();
                    i += 1;
                }
            }
            "--type" => {
                autotype_mode = match args.get(i + 1).map(String::as_str) {
                    Some("login") => Some("login"),
                    Some("user") => Some("user_enter"),
                    Some("pass") => Some("pass_enter"),
                    _ => {
                        eprintln!("latch: --type takes login, user or pass\n\n{}", cli::CLI_USAGE);
                        std::process::exit(2);
                    }
                };
                autotype = true;
                i += 1;
            }
            "--lock" => {
                lock = true;
            }
            "--restart" => {
                restart = true;
            }
            "--sample" => {
                std::env::set_var("LATCH_SAMPLE", "1");
            }
            "--screenshot" => {
                if let Some(next) = args.get(i + 1) {
                    let abs = std::env::current_dir()
                        .unwrap_or_default()
                        .join(next)
                        .to_string_lossy()
                        .into_owned();
                    std::env::set_var("LATCH_SCREENSHOT", abs);
                    i += 1;
                }
            }
            arg if !arg.starts_with('-') => {
                open_path = std::env::current_dir()
                    .unwrap_or_default()
                    .join(arg)
                    .to_string_lossy()
                    .into_owned();
                std::env::set_var("LATCH_OPEN_VAULT", &open_path);
            }
            other => {
                eprintln!("latch: unknown option {other}\n\n{}", cli::CLI_USAGE);
                std::process::exit(2);
            }
        }
        i += 1;
    }

    // One Latch per screen: a second launch raises the running one and exits (sample and
    // screenshot copies too, unless they run on another display such as a headless test
    // session; see single.rs).
    {
        let mut req = serde_json::json!({
            "autotype": autotype,
            "search": autotype_query,
            "lock": lock,
            "open": open_path,
            "background": background,
        });
        if restart {
            // The running Latch restarts as this binary (the update that asked).
            req = serde_json::json!({
                "restart": true,
                // How this binary was started (Nix's wrapper passes its own path
                // as argv[0]), so the restart runs the wrapper with its Qt
                // environment rather than the bare executable.
                "exe": restart_exe(),
            });
        }
        if let Some(mode) = autotype_mode {
            req["mode"] = mode.into();
        }
        if !single::claim_or_forward(&req) {
            return;
        }
        if restart {
            eprintln!("latch: no running Latch to restart");
            std::process::exit(1);
        }
        std::env::remove_var("LATCH_RESTARTED");
        if lock {
            // No running Latch instance to lock.
            return;
        }
    }

    // Match Hearth's light/dark mode and accent color live.
    let appearance = latch_core::hearth::appearance_json();
    std::env::set_var("LATCH_HEARTH", appearance);

    set_qt_env("QT_QUICK_CONTROLS_STYLE", "Basic");
    // The build machine's Qt paths (baked in by build.rs) are for running from
    // the source tree. A deployed bundle carries its own Qt: also loading the
    // build machine's plugins and QML pulls in a second Qt (Homebrew's on a
    // Mac) and the app aborts at start.
    let deployed = deployed_bundle();
    if let Some(p) = option_env!("LATCH_QT_PLUGINS")
        .filter(|_| !deployed)
        .filter(|p| std::path::Path::new(p).is_dir())
    {
        let old = std::env::var("QT_PLUGIN_PATH").unwrap_or_default();
        set_qt_env(
            "QT_PLUGIN_PATH",
            if old.is_empty() {
                p.to_string()
            } else {
                format!("{p}:{old}")
            },
        );
    }

    ffi::latch_create_app();
    let import = option_env!("LATCH_QT_QML")
        .filter(|_| !deployed)
        .filter(|p| std::path::Path::new(p).exists())
        .unwrap_or("");
    controller::quit_on_signals();
    let code = ffi::latch_run(
        &QString::from("qrc:/qt/qml/Latch/qml/Main.qml"),
        &QString::from(import),
    );
    // Background saves (deleting entries) must reach the disk before exit.
    controller::flush_before_exit();
    std::process::exit(code);
}

/// The executable `latch --restart` asks the running Latch to become.
fn restart_exe() -> String {
    let argv0 = std::env::args().next().unwrap_or_default();
    let found = if argv0.contains('/') {
        Some(std::path::PathBuf::from(&argv0))
    } else {
        std::env::var_os("PATH").and_then(|paths| {
            std::env::split_paths(&paths).map(|d| d.join(&argv0)).find(|p| p.is_file())
        })
    };
    found
        .or_else(|| std::env::current_exe().ok())
        .map(|p| std::path::absolute(&p).unwrap_or(p).to_string_lossy().into_owned())
        .unwrap_or_default()
}

/// True when running from a macdeployqt/windeployqt bundle (qt.conf beside
/// the binary, or in Contents/Resources on macOS).
fn deployed_bundle() -> bool {
    let Some(dir) = std::env::current_exe().ok().and_then(|e| e.parent().map(|d| d.to_path_buf())) else {
        return false;
    };
    dir.join("qt.conf").is_file() || dir.join("../Resources/qt.conf").is_file()
}

fn set_qt_env(name: &str, value: impl AsRef<std::ffi::OsStr>) {
    let note = format!("__APP_ORIG_{name}");
    if std::env::var_os(&note).is_none() {
        let was = std::env::var_os(name)
            .map(|v| {
                let mut s = std::ffi::OsString::from("=");
                s.push(v);
                s
            })
            .unwrap_or_default();
        #[allow(unused_unsafe)]
        unsafe {
            std::env::set_var(&note, was)
        };
    }
    #[allow(unused_unsafe)]
    unsafe {
        std::env::set_var(name, value)
    };
}
