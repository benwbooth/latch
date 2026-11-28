# Latch Browser

## Brave / Chrome / Chromium

1. Keep Latch running and unlock your vault.
2. Open `brave://extensions` (or `chrome://extensions`). Enable **Developer mode**.
3. Click **Load unpacked**, then select this `extension` directory.
4. In Latch, open **Tools → Browser Integration** and enable **Latch** for your browser.
5. Pin the extension, open its toolbar popup, and click **Pair with Latch**.
6. Approve the pairing in Latch. This pairing is saved in the vault.
7. Give each vault entry the website's URL. On the login page, open Latch's toolbar popup and click **Fill** beside a matching login.

**Fill** enters the username and password; you submit the login yourself.
**2FA** fills the focused code field (or a detected OTP field) and copies the code.
The popup also has a password generator and a Lock Vault button.

The desktop toggle installs the connection to Latch. It does not install the browser extension.
If the vault is locked, unlock it in Latch and reopen the popup. If no matches appear,
check the entry's URL. Reload already-open website tabs after installing the extension.

## Firefox

Run `python3 extension/build.py` from the repository root. Open `about:debugging`,
choose **This Firefox → Load Temporary Add-on**, and select
`extension/dist/firefox/manifest.json`. Enable Firefox's Latch connection and pair as above.
Temporary add-ons must be reloaded after restarting Firefox; this repository does not
contain a signed permanent Firefox add-on.

## KeePassXC-Browser compatibility

You can also use the official KeePassXC-Browser extension with Latch. Enable **KPXC**
for your browser in Latch, then connect and approve pairing from that extension.
Both native host names, Firefox IDs, Chromium IDs, and the compatibility socket remain
supported. Enabling KPXC routes that browser's KeePassXC native host to Latch.

The bundled Chromium extension has a stable public `key` in its manifest, so its ID
matches the native host allowlist even when loaded unpacked. Only the public key is
stored here; it is an extension identifier, not a vault credential.
