# Latch

**A fast, cross-platform, KeePass-compatible (`.kdbx`) password manager built in Rust and Qt Quick.**

Safe two-way cloud sync, a full-featured MIT browser extension, Wayland Auto-Type, Polkit/fingerprint Quick Unlock, custom password styles, full entry version history, and a zero-dependency static CLI—wrapped in a clean macOS 26 / Grove-inspired native UI.

<p align="center">
  <img src="docs/screenshots/vault-dark.png" alt="Latch Vault" width="88%">
</p>

<details>
<summary>Unlock screen screenshot</summary>
<p align="center">
  <img src="docs/screenshots/unlock-dark.png" alt="Latch Unlock" width="76%">
</p>
</details>

---

## Features

- **100% KeePass `.kdbx` Compatible** — Reads and writes KDBX 3.1 / 4.x vaults with Argon2id (64 MiB) + ChaCha20, optional key files, Recycle Bin, custom fields, tags, and full `<History>` snapshots.
- **Safe Two-Way Cloud Sync** — Entry-level UUID + timestamp + deletion-tombstone merge (no clobbered edits across devices), CAS version checks, staged atomic uploads, and automatic pre-sync local backups. Works natively with **Google Drive** (via Hearth Internet Accounts) and any **`rclone`** remote (OneDrive, Dropbox, S3, WebDAV, Nextcloud, Google Drive, etc.).
- **Latch Browser Extension (MIT)** — Bundled Chromium & Firefox extension with NaCl (`X25519 + XSalsa20-Poly1305`) native messaging, inline autofill icons, Shadow DOM / iframe / multi-step login detection, split-box 2FA/TOTP fill, inline password generator, interactive custom field picker, Save/Update prompts across redirects, HTTP Basic Auth, context menus, and keyboard shortcuts. Also drop-in compatible with upstream **KeePassXC-Browser**.
- **Global Hotkeys & Auto-Type** — Spotlight-style Quick Auto-Type picker (`Super+P` / `latch --autotype`) using Linux `xdg-desktop-portal` `RemoteDesktop` + `GlobalShortcuts` on Wayland (zero root/uinput) and native input injection on macOS & Windows. Supports KeePassXC sequences (`{USERNAME}`, `{PASSWORD}`, `{TOTP}`, `{S:<Field>}`, `{TAB}`, `{ENTER}`, `{DELAY <ms>}`, `{CLEARFIELD}`).
- **Quick Unlock & Login Keychain** — Unlock a locked session with your fingerprint reader (`net.reactivated.Fprint`) or system authentication (`org.freedesktop.PolicyKit1`), and optionally save your vault password in your OS login keychain (Linux Secret Service / `oo7`, macOS Keychain, Windows Credential Manager) to unlock automatically on startup.
- **Custom Password Styles & Live 2FA** — Random (with custom symbols & exclusions), Diceware Passphrases, Apple-style Pronounceable, PIN, Hex, and Custom Pattern templates, plus RFC 6238 TOTP codes with countdown bars.
- **Version History & Audit Safety** — Inspect every historical field and restore any prior version in one click, hardened process memory (`PR_SET_DUMPABLE=0`, `RLIMIT_CORE=0`), `0600` vault/backup permissions, and secret clipboard exclusion (`x-kde-passwordManagerHint`) with auto-clear.
- **Native Desktop Polish** — System tray icon (minimize & close to tray), Global Menu Bar (`com.canonical.AppMenu.Registrar`), native right-click context menus everywhere, and live dark/light/accent theme sync.
- **Zero-Dependency Static CLI (`latch-cli`)** — Standalone static binaries (Linux musl `x86_64` / `aarch64`, macOS, Windows) with zero Qt or runtime library dependencies—plus every CLI command is built into the desktop `latch` binary too.

---

## Installation

All release binaries, installers, and `SHA256SUMS.txt` are published on **[GitHub Releases](https://github.com/benwbooth/latch/releases/latest)**.

### Windows (x64)

- **Installer (`.exe` — Recommended):**
  Download and run `Latch-<version>-windows-x64-setup.exe` from [Releases](https://github.com/benwbooth/latch/releases/latest).
  Installs per-user by default (no admin prompt), bundles `latch.exe`, `latch-cli.exe`, `latch-proxy.exe`, and the Latch Browser extension, and optionally associates `.kdbx` files.
- **Portable (`.zip`):**
  Download and extract `Latch-<version>-windows-x64-portable.zip`, then run `Latch\latch.exe`.

### macOS (Apple Silicon & Intel, macOS 13 Ventura+)

- **Homebrew Cask (Recommended):**
  ```bash
  brew tap benwbooth/latch https://github.com/benwbooth/latch
  brew install --cask latch
  ```
  Installs `Latch.app` into `/Applications`, clears Gatekeeper quarantine automatically, and links `latch`, `latch-cli`, and `latch-proxy` onto your `PATH`.
  Upgrade anytime with:
  ```bash
  brew upgrade --cask latch
  ```
- **Disk Image (`.dmg`):**
  Download `Latch-<version>-macos-arm64.dmg` (Apple Silicon) or `Latch-<version>-macos-x86_64.dmg` (Intel) from [Releases](https://github.com/benwbooth/latch/releases/latest) and drag **Latch.app** to `/Applications`.
  Because releases are ad-hoc signed (not Apple-notarized), clear the quarantine attribute before first launch:
  ```bash
  xattr -dr com.apple.quarantine /Applications/Latch.app
  ```

### Linux

#### Flatpak (Live Auto-Updating Repo)
Install directly from Latch's GitHub Pages Flatpak repository so `flatpak update` keeps Latch current automatically:
```bash
flatpak install --user https://benwbooth.github.io/latch/flatpak/latch.flatpakref
flatpak run io.github.benwbooth.Latch
```
Or add the remote explicitly:
```bash
flatpak remote-add --user --if-not-exists latch https://benwbooth.github.io/latch/flatpak/latch.flatpakrepo
flatpak install --user latch io.github.benwbooth.Latch
```
*Offline bundle:* Download `Latch-<version>-x86_64.flatpak` from [Releases](https://github.com/benwbooth/latch/releases/latest) and run `flatpak install --user Latch-<version>-x86_64.flatpak`.

#### AppImage (x86_64)
Download `Latch-<version>-x86_64.AppImage` from [Releases](https://github.com/benwbooth/latch/releases/latest):
```bash
chmod +x Latch-<version>-x86_64.AppImage
./Latch-<version>-x86_64.AppImage
```

#### Nix Flake (x86_64 & aarch64)
Run or install directly with Nix:
```bash
# Run desktop app directly
nix run github:benwbooth/latch

# Run zero-Qt CLI directly
nix run github:benwbooth/latch#latch-cli -- gen --style passphrase

# Install into your profile
nix profile install github:benwbooth/latch
```
Or add Latch to your NixOS / Home Manager `flake.nix`:
```nix
{
  inputs.latch.url = "github:benwbooth/latch";
  # Then add `inputs.latch.packages.${pkgs.system}.default` (full app + CLI + proxy)
  # or `inputs.latch.packages.${pkgs.system}.latch-cli` (CLI only, no Qt)
  # to `environment.systemPackages` / `home.packages`.
}
```
> **NixOS Polkit Quick Unlock:** The Nix package installs `share/polkit-1/actions/io.github.benwbooth.latch.policy` automatically when included in `environment.systemPackages`.

### Standalone Static CLI (`latch-cli` — Zero Dependencies)

Fully static binaries with **no Qt, no OpenSSL, and no dynamic runtime dependencies**—ideal for headless servers, containers, SSH sessions, and scripts:

- **Linux x86_64 (100% static musl):**
  ```bash
  curl -fsSL https://github.com/benwbooth/latch/releases/latest/download/latch-cli-<version>-linux-x86_64-static.tar.gz \
    | tar -xz -C ~/.local/bin
  ```
- **Linux ARM64 / aarch64 (100% static musl):**
  ```bash
  curl -fsSL https://github.com/benwbooth/latch/releases/latest/download/latch-cli-<version>-linux-aarch64-static.tar.gz \
    | tar -xz -C ~/.local/bin
  ```
- **macOS (`arm64` / `x86_64`):** Download `latch-cli-<version>-macos-arm64.tar.gz` or `latch-cli-<version>-macos-x86_64.tar.gz` from [Releases](https://github.com/benwbooth/latch/releases/latest).
- **Windows (`x64` static CRT):** Download `latch-cli-<version>-windows-x64-static.zip` from [Releases](https://github.com/benwbooth/latch/releases/latest) and extract `latch-cli.exe`.
- **Verify downloads:** Check any release asset against `SHA256SUMS.txt` (`sha256sum -c SHA256SUMS.txt --ignore-missing`).

---

## Browser Extension Setup

Latch ships its own MIT-licensed **Latch Browser** extension ([extension/](extension/)) and also speaks the KeePassXC-Browser NaCl protocol natively.

1. Open **Tools → Browser Integration…** (or click the globe icon in Latch's toolbar).
2. Click **Install** next to your browser (Brave, Chrome, Chromium, Vivaldi, Edge, Firefox, or LibreWolf).
   - Latch installs the native messaging host manifest (`io.github.benwbooth.latch.json`), copies the extension path to your clipboard, and opens a setup guide tab in your browser.
3. Load the extension (or extract `Latch-Browser-<version>-chromium.zip` / `Latch-Browser-<version>-firefox.zip` from [Releases](https://github.com/benwbooth/latch/releases/latest)):
   - **Brave / Chrome / Chromium / Vivaldi / Edge:** Open `brave://extensions` (or `chrome://extensions`), toggle **Developer mode**, click **Load unpacked**, and paste the copied folder path.
   - **Firefox / LibreWolf:** Open `about:debugging#/runtime/this-firefox`, click **Load Temporary Add-on…**, and select `manifest.json`.
4. Click the **Latch** icon in your browser toolbar → **Pair with Latch** → approve the request in Latch.

> **Using KeePassXC-Browser instead?** Toggle **KPXC** on for your browser in **Browser Integration** (and keep **KeePassXC Compat Socket** enabled in Settings). Latch automatically serves the KeePassXC 2.7.2+/2.8 socket at `$XDG_RUNTIME_DIR/app/org.keepassxc.KeePassXC/org.keepassxc.KeePassXC.BrowserServer` whenever KeePassXC isn't running.

---

## Auto-Type & Global Hotkeys

1. On Linux/Wayland, open **Tools → Global Hotkeys & Auto-Type…** and click **Authorize…** once to grant `xdg-desktop-portal` `RemoteDesktop` keyboard permission (saved in `~/.cache/latch/portal_restore_token`).
2. Focus any login field and press your global hotkey (default **`Super+P`** for Quick Auto-Type, **`Super+K`** to lock) — or bind any compositor shortcut to `latch --autotype`.
3. Type to filter your vault and press:
   - **`Enter`** — Type `{USERNAME}{TAB}{PASSWORD}{ENTER}`
   - **`Ctrl+U`** — Username only
   - **`Ctrl+P`** — Password only
   - **`Ctrl+T`** — 2FA / TOTP code
   - **`Esc`** — Cancel and restore focus

---

## CLI Usage

Every subcommand works identically with either `latch` (desktop binary) or `latch-cli` (zero-dep static binary):

```bash
latch-cli init ~/Passwords.kdbx               # Create a new encrypted KDBX 4 vault
latch-cli ls                                  # List entries in the vault
latch-cli find github                         # Search entries
latch-cli show "GitHub"                       # Display entry metadata & notes
latch-cli get "GitHub" --field password       # Print password (pipe-friendly)
latch-cli copy "GitHub"                       # Copy password safely
latch-cli totp "GitHub"                       # Print live 2FA code + remaining seconds
latch-cli gen --style passphrase --words 6    # Generate custom passwords/passphrases
latch-cli history "GitHub"                    # Inspect saved version history
latch-cli remotes                             # List detected Hearth / rclone remotes
latch-cli sync                                # Safe two-way cloud sync
latch --autotype                              # Open Spotlight Quick Auto-Type picker (desktop)
latch --lock                                  # Immediately lock the running vault (desktop)
```

---

## Building from Source

```bash
# With Nix (recommended — pulls exact Qt 6 + Rust toolchain)
nix develop -c cargo test --workspace
nix develop -c cargo build --release -p latch -p latch-proxy -p latch-cli
python3 extension/build.py

# Zero-dependency static CLI only (Linux musl, requires musl-tools)
rustup target add x86_64-unknown-linux-musl
CC=musl-gcc CARGO_TARGET_X86_64_UNKNOWN_LINUX_MUSL_LINKER=musl-gcc \
  cargo build --release --locked -p latch-cli --target x86_64-unknown-linux-musl

# Or with system Qt 6 (set QMAKE if not qmake6 on PATH)
QMAKE=/path/to/qmake6 cargo build --release -p latch -p latch-proxy -p latch-cli
```

## License

[MIT](LICENSE)
