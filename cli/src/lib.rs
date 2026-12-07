//! Convenient, script-friendly CLI for Latch.
//!
//! Automatically resolves the vault path from `--vault`, `$LATCH_VAULT`, or
//! the most recently opened vault in `~/.config/latch/settings.json`.
//! Prompts securely for the master password with terminal echo disabled (or
//! reads `$LATCH_PASSWORD` / `--keyfile` / `$LATCH_KEYFILE` for automation).

use anyhow::{anyhow, bail, Context, Result};
use latch_core::cloud_sync;
use latch_core::config::AppSettings;
use latch_core::generator::{self, PassphraseOptions, PasswordOptions};
use latch_core::vault::{EntryDto, EntryInput, Vault};
use std::io::{self, IsTerminal, Write};
use std::path::PathBuf;

use zeroize::Zeroizing;

pub const COMMANDS: &[&str] = &[
    "ls",
    "list",
    "find",
    "search",
    "show",
    "get",
    "copy",
    "cp",
    "totp",
    "otp",
    "code",
    "add",
    "rm",
    "delete",
    "gen",
    "generate",
    "history",
    "sync",
    "init",
    "remotes",
    "browser-install",
    "autotype",
    "lock",
    "help",
];

pub const CLI_USAGE: &str = "\
Latch — KeePass-compatible password manager with native cloud sync

GUI Usage:
  latch [OPTIONS] [VAULT.kdbx]
    --background          Start hidden in the system tray
    --autotype [QUERY]    Open the Quick Auto-Type picker
    --type login|user|pass
                          Open the Quick Auto-Type picker to type username Tab
                          password Enter, username Enter, or password Enter
    --lock                Lock the open vault immediately
    --restart             Restart the running Latch as this binary (an update),
                          keeping the vault unlocked if it is
    --sample              Open with built-in sample vault
    --screenshot FILE     Render window off-screen and save PNG

CLI Commands:
  latch init <VAULT.kdbx> [--name NAME] [--keyfile FILE]
                        Create a new KDBX 4 (Argon2id + ChaCha20) vault
  latch ls [--group NAME] [--dates] [--json]
                        List entries in your vault
  latch find <QUERY> [--json]
                        Search entries by title, username, URL, or tag
  latch show <QUERY> [--reveal] [--json]
                        Show entry details (and live 2FA code if present)
  latch get <QUERY> [--field password|username|url|totp|notes|<Custom>]
                        Print a single field (defaults to password; pipe-friendly)
  latch copy <QUERY> [--field password|username|totp]
                        Copy a secret to the clipboard safely
  latch totp <QUERY>    Print live 2FA TOTP code & seconds remaining
  latch code [SITE] [MINUTES]
                        Print the newest sign-in code a site emailed (Almanac)
                        or texted (BlueBubbles) in the last MINUTES (default 10)
  latch add <TITLE> [--user U] [--url URL] [--notes N] [--totp URI]
                    [--group G] [--tags a,b] [--generate] [--password P] [--auto-submit]
                        Add a new entry (prompts securely if password omitted)
  latch rm <QUERY> [--permanent]
                        Move an entry to Recycle Bin (or delete permanently)
  latch gen [--style random|passphrase|pronounceable|pin|hex|pattern]
            [--length 24] [--no-symbols] [--no-lookalikes]
            [--custom-symbols '!@#$'] [--exclude '\"\\']
            [--words 6] [--sep -] [--pattern 'W-W-dddd-s']
                        Generate a custom password in any style
  latch history <QUERY> [--reveal] [--json]
                        Show saved old version history of an entry
  latch sync            Sync linked vault with Hearth Hub / rclone cloud
  latch remotes         List configured Hearth Hub / rclone cloud drives
  latch autotype [Q]    Trigger Quick Auto-Type picker in running Latch
  latch browser-install [brave|chrome|firefox|…]
                        Install Latch and KeePassXC-Browser desktop connections
  latch lock            Lock running Latch GUI vault

Global CLI Flags (any vault command):
  -v, --vault PATH      Vault .kdbx path (default: $LATCH_VAULT or last opened)
  -k, --keyfile PATH    Keyfile path (default: $LATCH_KEYFILE or saved recent)
  --json                Machine-readable JSON output
";

#[derive(Default)]
struct CliFlags {
    vault: Option<String>,
    keyfile: Option<String>,
    group: Option<String>,
    field: Option<String>,
    user: Option<String>,
    url: Option<String>,
    notes: Option<String>,
    totp: Option<String>,
    tags: Option<String>,
    name: Option<String>,
    password: Option<String>,
    sep: Option<String>,
    style: Option<String>,
    custom_symbols: Option<String>,
    exclude: Option<String>,
    pattern: Option<String>,
    length: Option<usize>,
    words: Option<usize>,
    json: bool,
    dates: bool,
    reveal: bool,
    permanent: bool,
    generate: bool,
    auto_submit: bool,
    passphrase: bool,
    no_symbols: bool,
    no_lookalikes: bool,
    positional: Vec<String>,
}

fn parse_flags(args: &[String]) -> Result<CliFlags> {
    let mut f = CliFlags::default();
    let mut i = 0;
    while i < args.len() {
        let a = args[i].as_str();
        let next = |i: &mut usize, name: &str| -> Result<String> {
            *i += 1;
            args.get(*i)
                .cloned()
                .ok_or_else(|| anyhow!("missing value for {name}"))
        };
        match a {
            "-v" | "--vault" => f.vault = Some(next(&mut i, a)?),
            "-k" | "--keyfile" => f.keyfile = Some(next(&mut i, a)?),
            "-g" | "--group" => f.group = Some(next(&mut i, a)?),
            "-f" | "--field" => f.field = Some(next(&mut i, a)?),
            "-u" | "--user" | "--username" => f.user = Some(next(&mut i, a)?),
            "--url" => f.url = Some(next(&mut i, a)?),
            "--notes" => f.notes = Some(next(&mut i, a)?),
            "--totp" | "--otp" => f.totp = Some(next(&mut i, a)?),
            "--tags" => f.tags = Some(next(&mut i, a)?),
            "--name" => f.name = Some(next(&mut i, a)?),
            "-p" | "--password" => f.password = Some(next(&mut i, a)?),
            "--sep" | "--separator" => f.sep = Some(next(&mut i, a)?),
            "--style" => f.style = Some(next(&mut i, a)?),
            "--custom-symbols" => f.custom_symbols = Some(next(&mut i, a)?),
            "--exclude" => f.exclude = Some(next(&mut i, a)?),
            "--pattern" => f.pattern = Some(next(&mut i, a)?),
            "-l" | "--length" => {
                f.length = Some(next(&mut i, a)?.parse().context("invalid --length")?)
            }
            "-w" | "--words" => {
                f.words = Some(next(&mut i, a)?.parse().context("invalid --words")?)
            }
            "--json" => f.json = true,
            "--dates" => f.dates = true,
            "--reveal" => f.reveal = true,
            "--permanent" => f.permanent = true,
            "--generate" => f.generate = true,
            "--auto-submit" => f.auto_submit = true,
            "--passphrase" | "-P" => f.passphrase = true,
            "--no-symbols" => f.no_symbols = true,
            "--no-lookalikes" => f.no_lookalikes = true,
            "-h" | "--help" => {
                print!("{CLI_USAGE}");
                std::process::exit(0);
            }
            other if other.starts_with('-') => bail!("unknown flag: {other}"),
            other => f.positional.push(other.to_string()),
        }
        i += 1;
    }
    Ok(f)
}

/// Read a password from stderr prompt without echoing characters to the terminal.
fn prompt_secret(prompt: &str) -> Result<Zeroizing<String>> {
    if let Ok(env_pw) = std::env::var("LATCH_PASSWORD") {
        if !env_pw.is_empty() {
            return Ok(Zeroizing::new(env_pw));
        }
    }
    let stdin = io::stdin();
    let mut stderr = io::stderr();
    write!(stderr, "{prompt}")?;
    stderr.flush()?;

    #[cfg(unix)]
    let saved_termios = if stdin.is_terminal() {
        use std::os::unix::io::AsRawFd;
        let fd = stdin.as_raw_fd();
        let mut orig = unsafe { std::mem::zeroed::<libc::termios>() };
        if unsafe { libc::tcgetattr(fd, &mut orig) } == 0 {
            let mut no_echo = orig;
            no_echo.c_lflag &= !libc::ECHO;
            unsafe { libc::tcsetattr(fd, libc::TCSANOW, &no_echo) };
            Some((fd, orig))
        } else {
            None
        }
    } else {
        None
    };

    let mut line = String::new();
    let res = stdin.read_line(&mut line);

    #[cfg(unix)]
    if let Some((fd, orig)) = saved_termios {
        unsafe { libc::tcsetattr(fd, libc::TCSANOW, &orig) };
        let _ = writeln!(stderr);
    }

    res?;
    while line.ends_with('\n') || line.ends_with('\r') {
        line.pop();
    }
    Ok(Zeroizing::new(line))
}

fn resolve_vault_and_keyfile(f: &CliFlags) -> Result<(PathBuf, Option<PathBuf>)> {
    let settings = AppSettings::load();
    let path_str = f
        .vault
        .clone()
        .or_else(|| std::env::var("LATCH_VAULT").ok().filter(|s| !s.is_empty()))
        .or_else(|| settings.recent_vaults.first().map(|r| r.path.clone()))
        .ok_or_else(|| {
            anyhow!("No vault specified. Pass --vault <file.kdbx>, set $LATCH_VAULT, or open a vault in Latch first.")
        })?;
    let path = PathBuf::from(&path_str);
    let keyfile = f
        .keyfile
        .clone()
        .or_else(|| std::env::var("LATCH_KEYFILE").ok().filter(|s| !s.is_empty()))
        .or_else(|| {
            settings
                .recent_vaults
                .iter()
                .find(|r| r.path == path_str)
                .and_then(|r| r.keyfile.clone())
        })
        .filter(|s| !s.is_empty())
        .map(PathBuf::from);
    Ok((path, keyfile))
}

fn open_cli_vault(f: &CliFlags) -> Result<Vault> {
    let (path, keyfile) = resolve_vault_and_keyfile(f)?;
    let pw = prompt_secret(&format!(
        "Master password for {}: ",
        path.file_name()
            .map(|s| s.to_string_lossy().into_owned())
            .unwrap_or_else(|| path.display().to_string())
    ))?;
    Vault::open(path, Some(pw.to_string()), keyfile)
}

fn pick_entry(vault: &Vault, query: &str) -> Result<EntryDto> {
    // Allow exact UUID lookup first.
    if let Some(exact) = vault.get_entry(query) {
        return Ok(exact);
    }
    let matches = vault.search(query);
    if matches.is_empty() {
        bail!("No entry matching \"{query}\".");
    }
    if matches.len() == 1 {
        return Ok(matches.into_iter().next().unwrap());
    }
    // Prefer exact case-insensitive title match.
    let q = query.trim().to_ascii_lowercase();
    if let Some(exact) = matches.iter().find(|e| e.title.to_ascii_lowercase() == q) {
        return Ok(exact.clone());
    }
    let list: Vec<String> = matches
        .iter()
        .take(8)
        .map(|e| format!("  - {} ({}) [{}]", e.title, e.username, &e.uuid[..8]))
        .collect();
    bail!(
        "Multiple entries match \"{query}\":\n{}\nRefine your query or pass the entry UUID.",
        list.join("\n")
    );
}

fn copy_to_system_clipboard(text: &str, is_secret: bool) -> Result<()> {
    // In process through arboard (no wl-copy/xclip/pbcopy/clip).
    #[cfg(target_os = "linux")]
    {
        use arboard::SetExtLinux;
        // Like wl-copy: a detached child keeps offering the text until
        // something else is copied; secrets carry KDE's password-manager
        // hint, which clipboard histories (hearth-clipboard) skip.
        match unsafe { libc::fork() } {
            -1 => bail!("Could not copy to clipboard: {}", io::Error::last_os_error()),
            0 => {
                unsafe { libc::setsid(); }
                let ok = arboard::Clipboard::new().and_then(|mut c| {
                    let set = c.set();
                    let set = if is_secret { set.exclude_from_history() } else { set };
                    set.wait().text(text.to_owned())
                });
                std::process::exit(if ok.is_ok() { 0 } else { 1 });
            }
            _ => Ok(()),
        }
    }
    #[cfg(not(target_os = "linux"))]
    {
        let _ = is_secret;
        arboard::Clipboard::new()
            .and_then(|mut c| c.set_text(text.to_owned()))
            .map_err(|e| anyhow!("Could not copy to clipboard: {e}"))
    }
}

fn print_entries_table(entries: &[EntryDto]) {
    if entries.is_empty() {
        println!("(no entries)");
        return;
    }
    println!("{:<28} {:<24} {:<16} {:<6} {}", "TITLE", "USERNAME", "GROUP", "2FA", "URL");
    println!("{}", "-".repeat(92));
    for e in entries {
        let t = truncate(&e.title, 26);
        let u = truncate(&e.username, 22);
        let g = truncate(&e.group_name, 14);
        let otp = if e.has_totp { "yes" } else { "-" };
        println!("{t:<28} {u:<24} {g:<16} {otp:<6} {}", e.url);
    }
}

fn print_entries_dates_table(entries: &[EntryDto]) {
    if entries.is_empty() {
        println!("(no entries)");
        return;
    }
    println!("{:<28} {:<24} {:<10} {:<10} {:<12} {}", "TITLE", "USERNAME", "CREATED", "MODIFIED", "EXPIRES", "URL");
    println!("{}", "-".repeat(100));
    for e in entries {
        let t = truncate(&e.title, 26);
        let u = truncate(&e.username, 22);
        let day = |s: &str| s.get(..10).unwrap_or(s).to_string();
        let exp = if !e.expires {
            "-".to_string()
        } else if e.expired {
            format!("{} !", day(&e.expiry))
        } else {
            day(&e.expiry)
        };
        println!("{t:<28} {u:<24} {:<10} {:<10} {exp:<12} {}", day(&e.created), day(&e.modified), e.url);
    }
}

fn truncate(s: &str, max: usize) -> String {
    if s.chars().count() <= max {
        s.to_string()
    } else {
        let mut out: String = s.chars().take(max.saturating_sub(1)).collect();
        out.push('…');
        out
    }
}

pub fn run_standalone(cmd: &str, args: Vec<String>) -> Result<()> {
    run_with_forward(cmd, args, None)
}

pub fn run_with_forward(
    cmd: &str,
    args: Vec<String>,
    forward: Option<&dyn Fn(&serde_json::Value) -> bool>,
) -> Result<()> {
    let f = parse_flags(&args)?;
    match cmd {
        "browser-install" => {
            let browser = f.positional.first().map(String::as_str).unwrap_or("brave");
            latch_core::browser::install_browser_manifest(browser, true, true)?;
            println!("Installed Latch and KeePassXC-Browser connections for {browser}.");
            Ok(())
        }
        "help" => {
            print!("{CLI_USAGE}");
            Ok(())
        }

        "gen" | "generate" => {
            let style = f
                .style
                .as_deref()
                .map(str::to_ascii_lowercase)
                .unwrap_or_else(|| {
                    if f.pattern.is_some() {
                        "pattern".into()
                    } else if f.passphrase {
                        "passphrase".into()
                    } else {
                        "random".into()
                    }
                });
            let pw = match style.as_str() {
                "passphrase" | "phrase" => generator::generate_passphrase(&PassphraseOptions {
                    words: f.words.unwrap_or(6),
                    separator: f.sep.unwrap_or_else(|| "-".into()),
                    capitalize: true,
                    word_case: "title".into(),
                    include_number: true,
                    include_symbol: false,
                }),
                "pronounceable" | "readable" | "apple" => {
                    generator::generate_pronounceable(&generator::PronounceableOptions {
                        groups: f.words.unwrap_or(3),
                        group_length: 6,
                        separator: f.sep.unwrap_or_else(|| "-".into()),
                        capitalize: true,
                        include_digit: true,
                    })
                }
                "pin" => generator::generate_pin(f.length.unwrap_or(6)),
                "hex" | "token" => generator::generate_hex(f.length.unwrap_or(64), false),
                "pattern" => generator::generate_pattern(
                    f.pattern.as_deref().unwrap_or("W-W-dddd-s"),
                ),
                _ => generator::generate_password(&PasswordOptions {
                    length: f.length.unwrap_or(24),
                    lowercase: true,
                    uppercase: true,
                    digits: true,
                    symbols: !f.no_symbols,
                    exclude_lookalikes: f.no_lookalikes,
                    ensure_every_group: true,
                    custom_symbols: f.custom_symbols.unwrap_or_default(),
                    exclude_chars: f.exclude.unwrap_or_default(),
                }),
            };
            let st = generator::evaluate_strength(&pw);
            if f.json {
                println!(
                    "{}",
                    serde_json::json!({ "style": style, "password": pw.as_str(), "strength": st })
                );
            } else {
                println!("{}", pw.as_str());
            }
            Ok(())
        }

        "history" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch history <QUERY> [--reveal]");
            }
            let vault = open_cli_vault(&f)?;
            let e = pick_entry(&vault, &query)?;
            if f.json {
                let mut list = e.history.clone();
                if !f.reveal {
                    for h in &mut list {
                        h.password = "••••••••".into();
                        for field in h.fields.iter_mut().chain(h.metadata.iter_mut()) {
                            if field.protected { field.value = "••••••••".into(); }
                        }
                    }
                }
                println!("{}", serde_json::to_string_pretty(&list)?);
            } else if e.history.is_empty() {
                println!("No previous versions recorded for \"{}\".", e.title);
            } else {
                println!("Version history for \"{}\" ({} saved):", e.title, e.history.len());
                for h in &e.history {
                    println!(
                        "  [{}] {}  user={}  pass={}",
                        h.index,
                        h.modified,
                        h.username,
                        if f.reveal { &h.password } else { "••••••••" }
                    );
                }
            }
            Ok(())
        }

        "remotes" => {
            let remotes = cloud_sync::list_remotes()?;
            if f.json {
                println!("{}", serde_json::to_string_pretty(&remotes)?);
            } else if remotes.is_empty() {
                println!("No rclone remotes configured (add one in Hearth Settings › Accounts › Cloud Drives).");
            } else {
                println!("{:<34} {:<15} {}", "CLOUD DRIVE", "BACKEND", "SUMMARY");
                println!("{}", "-".repeat(78));
                for r in remotes {
                    let label = if r.display_name.is_empty() { &r.name } else { &r.display_name };
                    println!("{:<34} {:<15} {}", truncate(label, 32), r.r#type, r.summary);
                }
            }
            Ok(())
        }

        "init" => {
            let target = f
                .positional
                .first()
                .ok_or_else(|| anyhow!("Usage: latch init <VAULT.kdbx> [--name NAME]"))?;
            let path = PathBuf::from(target);
            if path.exists() {
                bail!("File already exists: {}", path.display());
            }
            let name = f.name.clone().unwrap_or_else(|| {
                path.file_stem()
                    .map(|s| s.to_string_lossy().into_owned())
                    .unwrap_or_else(|| "Personal Vault".into())
            });
            let pw = if let Some(p) = f.password {
                Zeroizing::new(p)
            } else {
                let p1 = prompt_secret("New master password: ")?;
                if std::env::var("LATCH_PASSWORD").is_err() {
                    let p2 = prompt_secret("Confirm master password: ")?;
                    if p1.as_str() != p2.as_str() {
                        bail!("Master passwords do not match.");
                    }
                }
                p1
            };
            let kf = f.keyfile.map(PathBuf::from);
            Vault::create(path.clone(), &name, Some(pw.to_string()), kf.clone())?;
            let mut st = AppSettings::load();
            st.record_recent(&path, kf.as_deref().and_then(|p| p.to_str()), &name);
            let _ = st.save();
            println!("Created KDBX 4 vault \"{name}\" at {}", path.display());
            Ok(())
        }

        "ls" | "list" => {
            let vault = open_cli_vault(&f)?;
            let mut entries: Vec<EntryDto> = vault
                .list_entries()
                .into_iter()
                .filter(|e| !e.in_recycle_bin)
                .collect();
            if let Some(grp) = &f.group {
                let gl = grp.to_ascii_lowercase();
                entries.retain(|e| e.group_name.to_ascii_lowercase() == gl);
            }
            if f.json {
                // Redact passwords in bulk list JSON for safety.
                let safe: Vec<serde_json::Value> = entries
                    .iter()
                    .map(|e| {
                        let mut v = serde_json::json!({
                            "uuid": e.uuid,
                            "title": e.title,
                            "username": e.username,
                            "url": e.url,
                            "group": e.group_name,
                            "tags": e.tags,
                            "favorite": e.favorite,
                            "has_totp": e.has_totp,
                        });
                        if f.dates {
                            v["created"] = e.created.clone().into();
                            v["modified"] = e.modified.clone().into();
                            v["expires"] = e.expires.into();
                            v["expiry"] = e.expiry.clone().into();
                            v["expired"] = e.expired.into();
                        }
                        v
                    })
                    .collect();
                println!("{}", serde_json::to_string_pretty(&safe)?);
            } else if f.dates {
                print_entries_dates_table(&entries);
            } else {
                print_entries_table(&entries);
            }
            Ok(())
        }

        "find" | "search" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch find <QUERY>");
            }
            let vault = open_cli_vault(&f)?;
            let matches = vault.search(&query);
            if f.json {
                let safe: Vec<serde_json::Value> = matches
                    .iter()
                    .map(|e| {
                        serde_json::json!({
                            "uuid": e.uuid,
                            "title": e.title,
                            "username": e.username,
                            "url": e.url,
                            "group": e.group_name,
                            "has_totp": e.has_totp,
                        })
                    })
                    .collect();
                println!("{}", serde_json::to_string_pretty(&safe)?);
            } else {
                print_entries_table(&matches);
            }
            Ok(())
        }

        "show" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch show <QUERY> [--reveal]");
            }
            let vault = open_cli_vault(&f)?;
            let e = pick_entry(&vault, &query)?;
            if f.json {
                let mut v = serde_json::to_value(&e)?;
                if !f.reveal {
                    v["password"] = serde_json::json!("••••••••");
                }
                println!("{}", serde_json::to_string_pretty(&v)?);
            } else {
                println!("Title:    {}", e.title);
                println!("Group:    {}", e.group_name);
                println!("UUID:     {}", e.uuid);
                println!("Username: {}", e.username);
                println!(
                    "Password: {}",
                    if f.reveal { &e.password } else { "•••••••• (pass --reveal to show)" }
                );
                if !e.url.is_empty() {
                    println!("URL:      {}", e.url);
                }
                if let Some(t) = &e.totp {
                    println!("2FA Code: {} ({}s remaining)", t.code, t.remaining);
                }
                if !e.tags.is_empty() {
                    println!("Tags:     {}", e.tags.join(", "));
                }
                if !e.notes.is_empty() {
                    println!("Notes:\n{}", e.notes);
                }
                for cf in &e.custom_fields {
                    println!(
                        "Field {}: {}",
                        cf.key,
                        if cf.protected && !f.reveal { "••••••••" } else { &cf.value }
                    );
                }
            }
            Ok(())
        }

        "get" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch get <QUERY> [--field password|username|url|totp|notes|<Custom>]");
            }
            let vault = open_cli_vault(&f)?;
            let e = pick_entry(&vault, &query)?;
            let field = f.field.as_deref().unwrap_or("password");
            let val = match field.to_ascii_lowercase().as_str() {
                "password" | "pass" => e.password,
                "username" | "user" => e.username,
                "url" => e.url,
                "notes" => e.notes,
                "title" => e.title,
                "totp" | "otp" => e
                    .totp
                    .map(|t| t.code)
                    .ok_or_else(|| anyhow!("Entry \"{}\" has no TOTP configured.", e.title))?,
                _ => e
                    .custom_fields
                    .iter()
                    .find(|cf| cf.key.eq_ignore_ascii_case(field))
                    .map(|cf| cf.value.clone())
                    .ok_or_else(|| anyhow!("Field \"{field}\" not found on \"{}\".", e.title))?,
            };
            println!("{val}");
            Ok(())
        }

        "copy" | "cp" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch copy <QUERY> [--field password|username|totp]");
            }
            let vault = open_cli_vault(&f)?;
            let e = pick_entry(&vault, &query)?;
            let field = f.field.as_deref().unwrap_or("password");
            let (val, secret) = match field.to_ascii_lowercase().as_str() {
                "username" | "user" => (e.username.clone(), false),
                "totp" | "otp" => (
                    e.totp
                        .map(|t| t.code)
                        .ok_or_else(|| anyhow!("Entry \"{}\" has no TOTP configured.", e.title))?,
                    true,
                ),
                _ => (e.password.clone(), true),
            };
            copy_to_system_clipboard(&val, secret)?;
            println!("Copied {field} for \"{}\".", e.title);
            Ok(())
        }

        "totp" | "otp" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch totp <QUERY>");
            }
            let vault = open_cli_vault(&f)?;
            let e = pick_entry(&vault, &query)?;
            let t = e
                .totp
                .ok_or_else(|| anyhow!("Entry \"{}\" has no TOTP secret.", e.title))?;
            if f.json {
                println!("{}", serde_json::to_string_pretty(&t)?);
            } else if io::stdout().is_terminal() {
                println!("{}  ({}s remaining)", t.code, t.remaining);
            } else {
                println!("{}", t.code);
            }
            Ok(())
        }

        // No vault needed: the code comes from mail or messages.
        "code" => {
            let host = f.positional.first().cloned().unwrap_or_default();
            let minutes: i64 = match f.positional.get(1) {
                Some(m) => m.parse().map_err(|_| anyhow!("Usage: latch code [SITE] [MINUTES]"))?,
                None => 10,
            };
            let since = chrono::Utc::now().timestamp() - minutes * 60;
            let email = latch_core::email_codes::recent_code(&host, since).map(|v| ("email", v));
            let text = latch_core::message_codes::recent_code(&host, since).map(|v| ("text", v));
            let date = |v: &(&str, serde_json::Value)| v.1["date"].as_i64().unwrap_or(0);
            let found = match (email, text) {
                (Some(a), Some(b)) => Some(if date(&b) > date(&a) { b } else { a }),
                (a, b) => a.or(b),
            };
            let Some((source, v)) = found else {
                let mut missing = Vec::new();
                if !latch_core::email_codes::available() {
                    missing.push("Almanac is not running");
                }
                if !latch_core::message_codes::available() {
                    missing.push("BlueBubbles is not signed in on this computer");
                }
                let note = if missing.is_empty() { String::new() } else { format!(" ({})", missing.join("; ")) };
                bail!("No sign-in code arrived in the last {minutes} minutes{note}.");
            };
            if f.json {
                println!("{}", serde_json::json!({ "code": v["code"], "from": v["from"], "date": v["date"], "source": source }));
            } else if io::stdout().is_terminal() {
                println!("{}  (from {})", v["code"].as_str().unwrap_or(""), v["from"].as_str().unwrap_or(source));
            } else {
                println!("{}", v["code"].as_str().unwrap_or(""));
            }
            Ok(())
        }

        "add" => {
            let title = f.positional.join(" ");
            if title.trim().is_empty() {
                bail!("Usage: latch add <TITLE> [--user U] [--url URL] [--generate]");
            }
            let mut vault = open_cli_vault(&f)?;
            let password = if f.generate {
                let pw = generator::generate_password(&PasswordOptions::default());
                eprintln!("Generated password (20 chars).");
                pw.to_string()
            } else if let Some(p) = f.password {
                p
            } else {
                prompt_secret("Entry password (leave blank to generate): ")?
                    .to_string()
                    .pipe_or_generate()
            };

            let group_uuid = f.group.as_deref().and_then(|gname| {
                let tree = vault.groups_tree();
                find_group_uuid_by_name(&tree, gname)
            });

            let tags: Vec<String> = f
                .tags
                .as_deref()
                .unwrap_or("")
                .split(',')
                .map(|s| s.trim().to_string())
                .filter(|s| !s.is_empty())
                .collect();

            let created = vault.create_entry(EntryInput {
                auto_submit: f.auto_submit.then_some(true),
                group_uuid,
                title: title.trim().to_string(),
                username: f.user.unwrap_or_default(),
                password,
                url: f.url.unwrap_or_default(),
                notes: f.notes.unwrap_or_default(),
                totp_uri: f.totp.unwrap_or_default(),
                tags,
                ..Default::default()
            })?;
            vault.save()?;
            println!("Added \"{}\" ({})", created.title, created.uuid);
            Ok(())
        }

        "rm" | "delete" => {
            let query = f.positional.join(" ");
            if query.trim().is_empty() {
                bail!("Usage: latch rm <QUERY> [--permanent]");
            }
            let mut vault = open_cli_vault(&f)?;
            let e = pick_entry(&vault, &query)?;
            vault.delete_entry(&e.uuid, f.permanent)?;
            vault.save()?;
            println!(
                "{} \"{}\".",
                if f.permanent {
                    "Permanently deleted"
                } else {
                    "Moved to Recycle Bin:"
                },
                e.title
            );
            Ok(())
        }

        "sync" => {
            let mut vault = open_cli_vault(&f)?;
            let vpath = vault
                .path
                .as_ref()
                .map(|p| p.to_string_lossy().into_owned())
                .unwrap_or_default();
            let mut st = AppSettings::load();
            let mut link = st
                .cloud_links
                .get(&vpath)
                .cloned()
                .ok_or_else(|| anyhow!("No cloud remote is linked to {vpath}. Link one in Latch › Cloud Sync first."))?;
            let res = cloud_sync::sync_vault(&mut vault, &link)?;
            link.last_synced = Some(res.synced_at.clone());
            link.last_remote_hash = res.remote_hash.clone();
            st.cloud_links.insert(vpath, link);
            let _ = st.save();
            if f.json {
                println!("{}", serde_json::to_string_pretty(&res)?);
            } else {
                println!("{}", res.message);
            }
            Ok(())
        }

        "autotype" => {
            let query = f.positional.join(" ");
            let req = serde_json::json!({ "autotype": true, "search": query });
            let Some(fwd) = forward else {
                bail!("`autotype` requires the Latch desktop app (`latch --autotype`).");
            };
            if fwd(&req) {
                bail!("Latch is not running. Launch `latch` first to use Quick Auto-Type.");
            }
            Ok(())
        }

        "lock" => {
            let req = serde_json::json!({ "lock": true });
            let Some(fwd) = forward else {
                bail!("`lock` requires the Latch desktop app (`latch --lock`).");
            };
            if fwd(&req) {
                println!("Latch is not running.");
            } else {
                println!("Locked Latch.");
            }
            Ok(())
        }

        other => bail!("unknown command: {other}"),
    }
}

trait EmptyOrGen {
    fn pipe_or_generate(self) -> String;
}
impl EmptyOrGen for String {
    fn pipe_or_generate(self) -> String {
        if self.is_empty() {
            generator::generate_password(&PasswordOptions::default()).to_string()
        } else {
            self
        }
    }
}

fn find_group_uuid_by_name(g: &latch_core::vault::GroupDto, name: &str) -> Option<String> {
    if g.name.eq_ignore_ascii_case(name) {
        return Some(g.uuid.clone());
    }
    for c in &g.children {
        if let Some(u) = find_group_uuid_by_name(c, name) {
            return Some(u);
        }
    }
    None
}
