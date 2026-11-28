<p align="center">
  <img src="icons/latch.svg" width="88" alt="Latch">
</p>

<h1 align="center">Latch</h1>

<p align="center">
  <b>A cross-platform KeePass-compatible password manager with native two-way cloud sync.</b><br>
  Built with Rust + Qt 6 Quick (<code>cxx-qt</code>), matched to the Grove / Hearth macOS 26 liquid-glass theme.
</p>

![Latch vault workspace in dark mode](docs/screenshots/vault-dark.png)

## Highlights

- **100% KeePass Compatible (`.kdbx` 3.1 & 4.x)** — Creates Argon2id (64 MiB) + ChaCha20 KDBX 4 vaults, reads/writes standard KeePass & KeePassXC databases, master password + keyfile support, Recycle Bin, custom fields, tags, and RFC 6238 / Steam Guard TOTP (`otpauth://` & legacy `TOTP Seed`).
- **Safe Two-Way Cloud Sync via Hearth Hub & `rclone`** — Integrates directly with Hearth's **Settings › Accounts › Cloud Drives** (`io.github.benwbooth.Accounts` + `rclone.conf`) on Linux and any `rclone` remote cross-platform (Google Drive, OneDrive, Dropbox, iCloud, Proton Drive, S3/R2/B2, SFTP, WebDAV, Nextcloud…).
  - Entry-level UUID + `LastModificationTime` + `LocationChanged` + `DeletedObjects` KDBX merging — never blindly overwrites.
  - Compare-and-Swap (CAS) concurrency check with automatic re-merge retry if another device pushes mid-sync.
  - Staged atomic remote uploads (temp sibling + `rclone moveto`) so interrupted transfers never corrupt your cloud `.kdbx`.
  - Automatic rotating `0600` pre-merge local & remote backups in `~/.local/share/latch/backups/`.
- **Old Version History** — Every entry edit and cloud sync merge automatically snapshots previous versions into KDBX `<History>`, with inline reveal, copy old password, and one-click restore in both the GUI and CLI (`latch history`).
- **Multi-Style Custom Password Generator** — OS CSPRNG generator with quick presets and 5 styles: Random Characters (with custom symbols & exclude-character lists), Diceware Passphrases (custom separator, casing, numbers/symbols), Readable Apple-style Pronounceable groups, PIN / 256-bit Hex keys, and KeePass-style Custom Pattern templates (`W-W-dddd-s`).
- **Browser Extension & KeePassXC-Browser Protocol** — Implements the full NaCl (`X25519 + XSalsa20-Poly1305`) encrypted native messaging protocol (`latch-proxy` + per-user `0600` IPC socket with `SO_PEERCRED` UID verification). Includes our forked & branded **Latch Browser** extension (`extension/`) plus optional drop-in compatibility with **KeePassXC-Browser**.
- **Global Hotkeys & Auto-Type Anywhere** — Spotlight-style Quick Auto-Type picker that types `{USERNAME}{TAB}{PASSWORD}{ENTER}` (plus `{TOTP}`, `{CLEARFIELD}`, `{DELAY}`, `{S:Field}`) into any app via **`xdg-desktop-portal` `RemoteDesktop`** (with saved restore token) and **`GlobalShortcuts`** on Linux Wayland, and native OS input APIs on macOS and Windows.
- **Global Menu Bar & Minimize/Close to Tray** — Exports macOS-style menus (`Latch`, `Vault`, `Entry`, `View`, `Tools`) through `GlobalMenuBar` for Hearth's top menu bar, plus a native StatusNotifierItem tray icon (`ksni`) with independent close-to-tray and minimize-to-tray behavior.
- **Security Hardened** — Process dump/ptrace protection (`PR_SET_DUMPABLE=0`, `RLIMIT_CORE=0`), `zeroize` / `SecStr` memory wiping on lock (except explicitly retained quick-unlock session credentials), atomic `0600` file writes, auto-lock on inactivity / sleep / screen lock, clipboard auto-clear, and clipboard history exclusion (`x-kde-passwordManagerHint=secret` so `hearth-clipboard` / `cliphist` / Klipper never store passwords).
- **Convenient CLI** — Script-friendly terminal workflow (`ls`, `find`, `show`, `get`, `copy`, `totp`, `add`, `rm`, `history`, `gen`, `sync`, `init`, `remotes`, `autotype`, `lock`).

## CLI Quick Reference

```sh
latch init ~/Documents/Passwords.kdbx --name "Personal"
latch add GitHub --user benwbooth --url https://github.com --generate
latch ls
latch find github
latch show GitHub --reveal
latch get GitHub                           # pipe-friendly password output
latch get GitHub --field totp              # live 2FA code
latch copy GitHub                          # copies to clipboard
latch history GitHub                       # inspect old versions
latch sync                                 # two-way merge & sync with cloud
latch remotes                              # list Hearth Hub / rclone remotes

# Custom password generator styles (no vault needed)
latch gen --style random --length 24 --custom-symbols '!@#$' --no-lookalikes
latch gen --style passphrase --words 6 --sep -
latch gen --style pronounceable
latch gen --style pin --length 6
latch gen --style hex --length 64
latch gen --style pattern --pattern 'W-W-dddd-s'
```

## Build & Run

### With Nix (Linux)

```sh
nix develop -c cargo build --workspace     # dev build (target/debug/latch & latch-proxy)
nix develop -c cargo test --workspace
nix build                                  # release package in ./result/bin/
```

### Without Nix (Linux / macOS / Windows)

Install Rust, Qt 6 (`qtbase`, `qtdeclarative`, `qtsvg`, `qtimageformats`), and `rclone`:

```sh
QMAKE=/path/to/qt6/bin/qmake cargo build --release --workspace
```

### Preview with Sample Data

```sh
./target/debug/latch --sample
```

## Linux Quick Unlock (polkit / fprintd)

Enable **Quick unlock** in **Settings**. Once a vault has been unlocked with its
master password and optional keyfile, locking it shows a single **Unlock** button.
That button opens the desktop's system authentication dialog, including fingerprint
when configured for polkit. **Enter Password** is the smaller fallback button.
Disabling quick unlock in Settings immediately clears the cached credentials.
Enabling it while a vault is open makes quick unlock available on the next lock.

This is opt-in session convenience: zeroizing master credentials, including
keyfile bytes, remain in Latch's memory while locked. No credentials are written
to disk. After restarting Latch, the first unlock requires the vault password/keyfile.
Opening a different vault replaces the cached credentials. KDBX encryption is unchanged.

System authentication requires polkit, a session authentication agent, and the
supplied action policy. The Nix package includes it in `share/polkit-1/actions`.
For a source build, install it into the system action directory:

```sh
sudo install -Dm644 data/polkit/io.github.benwbooth.latch.policy /etc/polkit-1/actions/io.github.benwbooth.latch.policy
```

If the action directory was created while polkit was running, reload polkit
(`sudo systemctl reload polkit.service` on systemd) so it sees the new action.

On NixOS, register it declaratively in your system configuration (or install the
Latch package through `environment.systemPackages`):

```nix
environment.etc."polkit-1/actions/io.github.benwbooth.latch.policy".source =
  /home/ben/src/latch/data/polkit/io.github.benwbooth.latch.policy;
```

The action requires `auth_self` for the active user without retained authorization.
Fingerprint support is handled by the system's polkit PAM configuration and agent.
An “action is not registered” error means the policy has not been installed;
password unlock remains available.

## Browser Extension (`extension/`)

1. Open **Latch → Tools → Browser Integration…** and enable your browser(s) to install the Native Messaging manifest (`io.github.benwbooth.latch.json`, and optionally `org.keepassxc.keepassxc_browser.json`).
2. Load `extension/` as an unpacked extension in Chrome/Brave/Edge (`chrome://extensions` → Developer mode → Load unpacked) or Firefox (`about:debugging` → Load Temporary Add-on → `extension/manifest.json`).
3. Click the Latch toolbar icon → **Pair with Latch** and approve in the Latch window.

## Auto-Type Shortcuts

The default global shortcuts are **Super+P** for Quick Auto-Type and **Super+K**
for locking. Both can be changed in **Tools → Global Hotkeys & Auto-Type**;
saving rebinds them immediately. Inside the Latch window, **Ctrl+Shift+A** opens
the picker and **Ctrl+L** locks the vault.

For Wayland typing, click **Authorize…** in that sheet and approve keyboard
access. Latch registers its desktop identity before hardening its process,
then keeps using that registered portal connection. Permission requests time out
after one minute and can be retried.

## Compositor Keybinds (arbor / Hyprland)

In addition to `xdg-desktop-portal` `GlobalShortcuts`, you can bind keys directly to Latch's single-instance CLI triggers:

- Quick Auto-Type picker: `latch --autotype`
- Lock Vault immediately: `latch --lock`

## License

MIT — see [LICENSE](LICENSE).
