# Latch

**A fast, cross-platform, KeePass-compatible (`.kdbx`) password manager built in Rust and Qt Quick.**

Safe two-way cloud sync, a full-featured MIT browser extension, Wayland Auto-Type, Polkit/fingerprint Quick Unlock, custom password styles, full entry version history, and a scriptable CLI—wrapped in a clean macOS 26 / Grove-inspired native UI.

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
- **Quick Unlock (Linux Polkit & `fprintd`)** — Unlock a locked session with your fingerprint reader (`net.reactivated.Fprint`) or system authentication (`org.freedesktop.PolicyKit1`) while keeping master credentials zeroized on lock/exit.
- **Custom Password Styles & Live 2FA** — Random (with custom symbols & exclusions), Diceware Passphrases, Apple-style Pronounceable, PIN, Hex, and Custom Pattern templates, plus RFC 6238 TOTP codes with countdown bars.
- **Version History & Audit Safety** — Inspect every historical field and restore any prior version in one click, hardened process memory (`PR_SET_DUMPABLE=0`, `RLIMIT_CORE=0`), `0600` vault/backup permissions, and secret clipboard exclusion (`x-kde-passwordManagerHint`) with auto-clear.
- **Native Desktop Polish** — System tray icon (minimize & close to tray), Global Menu Bar (`com.canonical.AppMenu.Registrar`), native context menus everywhere, and live dark/light/accent theme sync.
- **Convenient CLI** — Scriptable `latch` commands (`ls`, `find`, `show`, `get`, `copy`, `totp`, `add`, `rm`, `history`, `gen`, `sync`, `init`, `remotes`, `autotype`, `lock`).

---

## Installation

Grab the latest installers and packages from **[GitHub Releases](https://github.com/benwbooth/latch/releases/latest)**:

### Windows (x64)
- **Installer:** Download and run `Latch-<version>-windows-x64-setup.exe` (per-user by default, includes optional `.kdbx` file association).
- **Portable:** Download and extract `Latch-<version>-windows-x64-portable.zip`, then run `latch.exe`.

### macOS (Apple Silicon & Intel)
- **Homebrew Cask:**
  ```bash
  brew tap benwbooth/latch https://github.com/benwbooth/latch
  brew install --cask latch
  ```
- **Disk Image:** Download `Latch-<version>-macos-arm64.dmg` (Apple Silicon) or `Latch-<version>-macos-x86_64.dmg` (Intel) and drag **Latch.app** to `/Applications`.

### Linux
- **Nix Flake:**
  ```bash
  # Run directly
  nix run github:benwbooth/latch

  # Or install into your profile
  nix profile install github:benwbooth/latch
  ```
  Or add `latch.url = "github:benwbooth/latch";` to your NixOS / Home Manager flake inputs (`inputs.latch.packages.${system}.default`).
- **Flatpak:**
  ```bash
  flatpak install --user Latch-<version>-x86_64.flatpak
  flatpak run io.github.benwbooth.Latch
  ```
- **AppImage:**
  ```bash
  chmod +x Latch-<version>-x86_64.AppImage
  ./Latch-<version>-x86_64.AppImage
  ```

### Standalone Static CLI (`latch-cli` — zero Qt / zero runtime dependencies)
Perfect for headless Linux servers, containers, SSH boxes, or scripts:
- **Linux x86_64 / ARM64 (100% static musl):** Download `latch-cli-<version>-linux-x86_64-static.tar.gz` or `latch-cli-<version>-linux-aarch64-static.tar.gz` from [Releases](https://github.com/benwbooth/latch/releases/latest) and extract `latch-cli` anywhere on your `PATH`.
- **macOS / Windows:** Download `latch-cli-<version>-macos-{arm64,x86_64}.tar.gz` or `latch-cli-<version>-windows-x64-static.zip`.
- **Nix Flake (no Qt):**
  ```bash
  nix run github:benwbooth/latch#latch-cli -- gen --style passphrase
  ```

---

## Browser Extension Setup

Latch ships its own MIT-licensed **Latch Browser** extension (`extension/`) and also speaks the KeePassXC-Browser NaCl protocol natively.

1. Open **Tools → Browser Integration…** (or click the globe icon in Latch's toolbar).
2. Click **Install** next to your browser (Brave, Chrome, Chromium, Vivaldi, Edge, Firefox, or LibreWolf).
   - Latch installs the native messaging host manifest (`io.github.benwbooth.latch.json`), copies the extension path to your clipboard, and opens a local setup guide tab in your browser.
3. Load the extension (or extract `Latch-Browser-<version>-chromium.zip` / `firefox.zip` from Releases):
   - **Brave / Chrome / Chromium / Vivaldi / Edge:** Open `brave://extensions` (or `chrome://extensions`), toggle **Developer mode**, click **Load unpacked**, and paste the copied folder path.
   - **Firefox / LibreWolf:** Open `about:debugging#/runtime/this-firefox`, click **Load Temporary Add-on…**, and select `manifest.json`.
4. Click the **Latch** icon in your browser toolbar → **Pair with Latch** → approve the request in Latch.

> **Using KeePassXC-Browser instead?** Toggle **KPXC** on for your browser (and keep **KeePassXC Compat Socket** enabled in Settings); Latch exposes the KeePassXC 2.7.2+/2.8 socket at `$XDG_RUNTIME_DIR/app/org.keepassxc.KeePassXC/org.keepassxc.KeePassXC.BrowserServer` automatically when KeePassXC isn't running.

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

```bash
latch init ~/Passwords.kdbx               # Create a new encrypted KDBX 4 vault
latch ls                                  # List entries in the vault
latch find github                         # Search entries
latch show "GitHub"                       # Display entry metadata & notes
latch get "GitHub" --field password       # Print password (scriptable)
latch copy "GitHub"                       # Copy password with auto-clear
latch totp "GitHub"                       # Print live 2FA code + remaining seconds
latch gen --style passphrase --words 6    # Generate custom passwords/passphrases
latch history "GitHub"                    # Inspect saved version history
latch remotes                             # List detected Hearth / rclone remotes
latch sync                                # Safe two-way cloud sync
latch --autotype                          # Open Spotlight Quick Auto-Type picker
latch --lock                              # Immediately lock the running vault
```

---

## Building from Source

```bash
# With Nix (recommended — pulls exact Qt 6 + Rust toolchain)
nix develop -c cargo test --workspace
nix develop -c cargo build --release -p latch -p latch-proxy
python3 extension/build.py

# Or with system Qt 6 (set QMAKE if not qmake6 on PATH)
QMAKE=/path/to/qmake6 cargo build --release -p latch -p latch-proxy
```

## License

[MIT](LICENSE)
