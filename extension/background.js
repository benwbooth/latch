// Latch Browser — Background Service Worker
// Implements the KeePassXC-Browser NaCl (X25519 + XSalsa20-Poly1305) native
// messaging protocol, talking to `io.github.benwbooth.latch` (with fallback to
// `org.keepassxc.keepassxc_browser`). Handles context menus, keyboard commands,
// toolbar badges, HTTP Basic Auth, per-site preferences, and save/update state.

if (typeof importScripts === 'function') {
  try {
    importScripts('vendor/nacl.min.js');
  } catch (e) {
    // Firefox loads vendor/nacl.min.js via manifest scripts array.
  }
}

const HOST_PRIMARY = 'io.github.benwbooth.latch';
const HOST_COMPAT = 'org.keepassxc.keepassxc_browser';

const DEFAULT_SETTINGS = {
  autoFillSingle: false,
  autoSubmit: false,
  showFieldIcons: true,
  showTotpIcon: true,
  showGeneratorIcon: true,
  offerSaveCredentials: true,
  autoFillHttpAuth: true,
  autoReconnect: true,
  theme: 'auto', // auto | dark | light
};

let port = null;
let connectedHost = null;
let clientKeyPair = null;
let hostPublicKey = null;
let clientId = null;
let sessionPromise = null;
const pending = [];

// Per-tab cached logins & pending save prompts across login redirects.
const tabLogins = new Map();
const pendingSaves = new Map(); // tabId -> { url, host, login, password, existingUuid, existingTitle, expiresAt }
const authAttempts = new Map(); // requestId -> count

function toBase64(bytes) {
  let s = '';
  for (let i = 0; i < bytes.length; i++) s += String.fromCharCode(bytes[i]);
  return btoa(s);
}

function fromBase64(b64) {
  const s = atob(b64);
  const out = new Uint8Array(s.length);
  for (let i = 0; i < s.length; i++) out[i] = s.charCodeAt(i);
  return out;
}

function incrementNonce(nonce) {
  const out = new Uint8Array(nonce);
  let carry = 1;
  for (let i = 0; i < out.length; i++) {
    carry += out[i];
    out[i] = carry & 0xff;
    carry >>= 8;
    if (carry === 0) break;
  }
  return out;
}

// Username suggestions: what the page offered first, then logins already saved for the site.
function mergeLogins(fromPage, existing) {
  const out = [];
  for (const l of [...(fromPage || []), ...(existing || []).map((e) => e.login)]) {
    const v = (l || '').trim();
    if (v && !out.some((o) => o.toLowerCase() === v.toLowerCase())) out.push(v);
  }
  return out.slice(0, 8);
}

function hostFromUrl(url) {
  try {
    return new URL(url).hostname.toLowerCase();
  } catch {
    return '';
  }
}

async function getSettings() {
  const { latchSettings } = await chrome.storage.local.get(['latchSettings']);
  return { ...DEFAULT_SETTINGS, ...(latchSettings || {}) };
}

async function saveSettings(patch) {
  const next = { ...(await getSettings()), ...patch };
  await chrome.storage.local.set({ latchSettings: next });
  return next;
}

async function getSitePrefs() {
  const { latchSitePrefs } = await chrome.storage.local.get(['latchSitePrefs']);
  return latchSitePrefs || {};
}

async function setSitePref(host, patch) {
  if (!host) return {};
  const all = await getSitePrefs();
  if (patch === null) {
    delete all[host];
  } else {
    all[host] = { ...(all[host] || {}), ...patch };
  }
  await chrome.storage.local.set({ latchSitePrefs: all });
  return all;
}

async function getCustomFieldsMap() {
  const { latchCustomFields } = await chrome.storage.local.get(['latchCustomFields']);
  return latchCustomFields || {};
}

async function setCustomFields(host, mapping) {
  if (!host) return {};
  const all = await getCustomFieldsMap();
  if (mapping === null) {
    delete all[host];
  } else {
    all[host] = mapping;
  }
  await chrome.storage.local.set({ latchCustomFields: all });
  return all;
}

function resetConnection() {
  const old = port;
  port = null;
  if (old) {
    try {
      old.disconnect();
    } catch {}
  }
  // Requests sent on the old port will never be answered on a new one.
  const err = new Error('Reconnecting to Latch');
  while (pending.length) pending.shift().reject(err);
  armReplyTimer();
  connectedHost = null;
  hostPublicKey = null;
  clientKeyPair = null;
  clientId = null;
  sessionPromise = null;
}

function connectPort(hostName) {
  return new Promise((resolve, reject) => {
    try {
      if (port) {
        const old = port;
        port = null;
        try {
          old.disconnect();
        } catch {}
        while (pending.length) pending.shift().reject(new Error('Reconnecting to Latch'));
        armReplyTimer();
      }
      const p = chrome.runtime.connectNative(hostName);
      let settled = false;
      p.onDisconnect.addListener(() => {
        const err = chrome.runtime.lastError?.message || 'Disconnected from Latch';
        if (port !== p) return;
        port = null;
        hostPublicKey = null;
        while (pending.length) {
          pending.shift().reject(new Error(err));
        }
        armReplyTimer();
        if (!settled) {
          settled = true;
          reject(new Error(err));
        }
      });
      p.onMessage.addListener((msg) => {
        if (port !== p) return;
        const next = pending.shift();
        armReplyTimer();
        if (next) next.resolve(msg);
      });
      port = p;
      connectedHost = hostName;
      settled = true;
      resolve(p);
    } catch (e) {
      reject(e);
    }
  });
}

// Latch answers each request in order on one connection. If a reply never
// arrives (Latch restarted, a frame was lost), every later request would wait
// forever behind it, so give each one a deadline and reconnect when it passes.
// A request can't be answered before the ones queued ahead of it, so its
// deadline is never earlier than theirs (associate waits on the user).
const REPLY_TIMEOUT_MS = 15_000;
const ASSOCIATE_TIMEOUT_MS = 120_000;
let replyTimer = null;

function armReplyTimer() {
  if (replyTimer) clearTimeout(replyTimer);
  replyTimer = null;
  if (!pending.length) return;
  const wait = Math.max(0, pending[0].deadline - Date.now());
  replyTimer = setTimeout(() => {
    replyTimer = null;
    if (!pending.length || pending[0].deadline > Date.now()) return armReplyTimer();
    const err = new Error('Latch did not answer; reconnecting');
    while (pending.length) pending.shift().reject(err);
    resetConnection();
  }, wait);
}

function sendRaw(msg) {
  return new Promise((resolve, reject) => {
    if (!port) return reject(new Error('Not connected to Latch'));
    const own = Date.now() + (msg.action === 'associate' ? ASSOCIATE_TIMEOUT_MS : REPLY_TIMEOUT_MS);
    const last = pending.length ? pending[pending.length - 1].deadline : 0;
    pending.push({ resolve, reject, deadline: Math.max(own, last) });
    armReplyTimer();
    try {
      port.postMessage(msg);
    } catch (e) {
      pending.pop();
      armReplyTimer();
      reject(e);
    }
  });
}

async function performHandshake(hostName) {
  await connectPort(hostName);
  clientKeyPair = nacl.box.keyPair();
  clientId = toBase64(nacl.randomBytes(24));
  const nonce = nacl.randomBytes(24);
  const resp = await sendRaw({
    action: 'change-public-keys',
    publicKey: toBase64(clientKeyPair.publicKey),
    nonce: toBase64(nonce),
    clientID: clientId,
  });
  if (resp.success !== 'true' || !resp.publicKey) {
    resetConnection();
    throw new Error(resp.error || 'Key exchange with Latch failed');
  }
  hostPublicKey = fromBase64(resp.publicKey);
}

async function ensureSession() {
  if (port && hostPublicKey && clientKeyPair && clientId) return;
  if (sessionPromise) return sessionPromise;
  sessionPromise = (async () => {
    try {
      await performHandshake(HOST_PRIMARY);
    } catch {
      resetConnection();
      await performHandshake(HOST_COMPAT);
    }
  })().finally(() => {
    sessionPromise = null;
  });
  return sessionPromise;
}

// Errors that mean the connection or session is stale (Latch restarted, its
// helper exited, the session keys are gone), not an answer from the vault.
const STALE_SESSION_CODES = new Set([3, 4, 5, 10]);

async function sendEncrypted(action, payloadObj) {
  try {
    return await sendEncryptedOnce(action, payloadObj);
  } catch (e) {
    // Never retry associate: it waits on the user and a retry would ask twice.
    if (action === 'associate' || (e.errorCode && !STALE_SESSION_CODES.has(e.errorCode))) throw e;
    resetConnection();
    return await sendEncryptedOnce(action, payloadObj);
  }
}

async function sendEncryptedOnce(action, payloadObj) {
  await ensureSession();
  const nonce = nacl.randomBytes(24);
  const msgBytes = new TextEncoder().encode(JSON.stringify({ action, ...payloadObj }));
  const box = nacl.box(msgBytes, nonce, hostPublicKey, clientKeyPair.secretKey);
  const resp = await sendRaw({
    action,
    message: toBase64(box),
    nonce: toBase64(nonce),
    clientID: clientId,
  });
  if (resp.errorCode) {
    const err = new Error(resp.error || `Latch error ${resp.errorCode}`);
    err.errorCode = Number(resp.errorCode);
    throw err;
  }
  if (!resp.message || !resp.nonce) {
    return resp;
  }
  const respNonce = fromBase64(resp.nonce);
  const expected = incrementNonce(nonce);
  for (let i = 0; i < 24; i++) {
    if (respNonce[i] !== expected[i]) {
      throw new Error('Nonce mismatch in response from Latch');
    }
  }
  const opened = nacl.box.open(
    fromBase64(resp.message),
    respNonce,
    hostPublicKey,
    clientKeyPair.secretKey
  );
  if (!opened) throw new Error('Failed to decrypt response from Latch');
  return JSON.parse(new TextDecoder().decode(opened));
}

async function getStoredKeys() {
  const data = await chrome.storage.local.get(['latchKeys']);
  return data.latchKeys || [];
}

async function saveStoredKey(entry) {
  const keys = await getStoredKeys();
  const filtered = keys.filter((k) => k.id !== entry.id && k.hash !== entry.hash);
  filtered.push(entry);
  await chrome.storage.local.set({ latchKeys: filtered });
  return filtered;
}

async function removeStoredKey(id) {
  const keys = await getStoredKeys();
  const next = keys.filter((k) => k.id !== id);
  await chrome.storage.local.set({ latchKeys: next });
  return next;
}

async function associate() {
  await ensureSession();
  const idKp = nacl.box.keyPair();
  const idKey = toBase64(idKp.publicKey);
  const resp = await sendEncrypted('associate', {
    key: toBase64(clientKeyPair.publicKey),
    idKey,
  });
  await saveStoredKey({ id: resp.id, key: idKey, hash: resp.hash });
  return resp;
}

async function getStatus() {
  try {
    await ensureSession();
    const keys = await getStoredKeys();
    for (const k of keys) {
      try {
        const res = await sendEncrypted('test-associate', { id: k.id, key: k.key });
        if (res.success === 'true') {
          return { connected: true, associated: true, locked: false, id: k.id, host: connectedHost };
        }
      } catch (e) {
        if (e.errorCode === 1) {
          return { connected: true, associated: true, locked: true, id: k.id, host: connectedHost };
        }
      }
    }
    try {
      await sendEncrypted('get-databasehash', {});
      return { connected: true, associated: false, locked: false, host: connectedHost };
    } catch (e) {
      return {
        connected: true,
        associated: false,
        locked: e.errorCode === 1,
        error: e.message,
        host: connectedHost,
      };
    }
  } catch (e) {
    return { connected: false, associated: false, locked: false, error: e.message };
  }
}

async function getLogins(url, tabId) {
  const host = hostFromUrl(url);
  const prefs = await getSitePrefs();
  if (host && prefs[host]?.ignore) {
    if (tabId != null) {
      tabLogins.set(tabId, []);
      updateBadge(tabId, '', '#636366');
    }
    return { entries: [], ignored: true };
  }
  const keys = await getStoredKeys();
  if (!keys.length) return { entries: [], needAssociate: true };
  try {
    const resp = await sendEncrypted('get-logins', {
      url,
      keys: keys.map((k) => ({ id: k.id, key: k.key })),
    });
    const entries = resp.entries || [];
    if (tabId != null) {
      tabLogins.set(tabId, entries);
      updateBadge(tabId, entries.length ? String(entries.length) : '', '#0a84ff');
    }
    return { entries };
  } catch (e) {
    if (e.errorCode === 15) {
      if (tabId != null) {
        tabLogins.set(tabId, []);
        updateBadge(tabId, '', '#0a84ff');
      }
      return { entries: [] };
    }
    if (e.errorCode === 1 && tabId != null) {
      updateBadge(tabId, '🔒', '#ff9f0a');
    }
    throw e;
  }
}

async function generatePassword() {
  await ensureSession();
  const nonce = nacl.randomBytes(24);
  const resp = await sendRaw({
    action: 'generate-password',
    nonce: toBase64(nonce),
    clientID: clientId,
    requestID: Math.random().toString(36).slice(2, 10),
  });
  if (resp.errorCode) throw new Error(resp.error || 'Could not generate password');
  const respNonce = fromBase64(resp.nonce);
  const opened = nacl.box.open(
    fromBase64(resp.message),
    respNonce,
    hostPublicKey,
    clientKeyPair.secretKey
  );
  if (!opened) throw new Error('Failed to decrypt generated password');
  return JSON.parse(new TextDecoder().decode(opened)).password;
}

async function requestAutotype(search) {
  await ensureSession();
  const nonce = nacl.randomBytes(24);
  const resp = await sendRaw({
    action: 'request-autotype',
    search: search || '',
    nonce: toBase64(nonce),
    clientID: clientId,
  });
  if (resp.errorCode) throw new Error(resp.error || 'Auto-Type request failed');
  return { ok: true };
}

async function requestUnlock() {
  await ensureSession();
  const nonce = nacl.randomBytes(24);
  const resp = await sendRaw({
    action: 'request-unlock',
    nonce: toBase64(nonce),
    clientID: clientId,
  });
  if (resp.errorCode) throw new Error(resp.error || 'Could not surface Latch');
  if (!resp.message || !resp.nonce) return { unlocked: Boolean(resp.unlocked) };
  const respNonce = fromBase64(resp.nonce);
  const opened = nacl.box.open(
    fromBase64(resp.message),
    respNonce,
    hostPublicKey,
    clientKeyPair.secretKey
  );
  if (!opened) return { unlocked: false };
  return JSON.parse(new TextDecoder().decode(opened));
}

let unlockWaitGen = 0;

async function waitForUnlock(timeoutMs = 120_000) {
  const gen = ++unlockWaitGen;
  const deadline = Date.now() + timeoutMs;
  while (Date.now() < deadline) {
    if (gen !== unlockWaitGen) return { unlocked: false, cancelled: true };
    try {
      await sendEncrypted('get-databasehash', {});
      return { unlocked: true };
    } catch (e) {
      if (e.errorCode !== 1) {
        resetConnection();
      }
    }
    await new Promise((r) => setTimeout(r, 350));
  }
  return { unlocked: false, timedOut: true };
}

async function getGroups() {
  try {
    const resp = await sendEncrypted('get-database-groups', {});
    return resp.groups || [];
  } catch {
    return [];
  }
}

const ICON_PATHS = { 48: 'icons/latch-48.png', 128: 'icons/latch-128.png' };
let dimmedIconPromise = null;

// Faded, desaturated copy of the toolbar icon, used while the vault is locked.
function dimmedIcon() {
  if (!dimmedIconPromise) {
    dimmedIconPromise = (async () => {
      if (typeof OffscreenCanvas === 'undefined') return null;
      const out = {};
      for (const [size, path] of Object.entries(ICON_PATHS)) {
        const blob = await (await fetch(chrome.runtime.getURL(path))).blob();
        const bmp = await createImageBitmap(blob);
        const s = Number(size);
        const canvas = new OffscreenCanvas(s, s);
        const ctx = canvas.getContext('2d');
        ctx.filter = 'grayscale(1)';
        ctx.globalAlpha = 0.45;
        ctx.drawImage(bmp, 0, 0, s, s);
        out[size] = ctx.getImageData(0, 0, s, s);
      }
      return out;
    })().catch(() => null);
  }
  return dimmedIconPromise;
}

// Toolbar button state:
//   locked  -> faded grey icon, no badge, tooltip says to click to unlock
//   N logins -> normal icon with a blue count badge
//   none    -> normal icon, no badge
async function updateBadge(tabId, text, color) {
  if (!chrome.action || tabId == null) return;
  const locked = text === '🔒';
  try {
    chrome.action.setBadgeText({ tabId, text: locked ? '' : text });
    if (color && !locked) chrome.action.setBadgeBackgroundColor({ tabId, color });
    const n = Number(text);
    chrome.action.setTitle({
      tabId,
      title: locked
        ? 'Latch — vault locked. Click to unlock.'
        : n > 0
          ? `Latch — ${n} saved login${n === 1 ? '' : 's'} for this site`
          : 'Latch',
    });
    if (locked) {
      const img = await dimmedIcon();
      if (img) chrome.action.setIcon({ tabId, imageData: img });
    } else {
      chrome.action.setIcon({ tabId, path: ICON_PATHS });
    }
  } catch {}
}

async function refreshTabBadge(tabId, url) {
  if (!url || !url.startsWith('http')) {
    updateBadge(tabId, '', '#636366');
    return;
  }
  try {
    await getLogins(url, tabId);
  } catch (e) {
    if (e.errorCode === 1) {
      updateBadge(tabId, '🔒', '#ff9f0a');
    } else {
      updateBadge(tabId, '', '#636366');
    }
  }
}

// ---- Context Menus ----

function setupContextMenus() {
  if (!chrome.contextMenus) return;
  chrome.contextMenus.removeAll(() => {
    const parent = chrome.contextMenus.create({
      id: 'latch-root',
      title: 'Latch',
      contexts: ['editable', 'page', 'frame'],
    });
    const items = [
      ['fill_username_password', 'Fill Username & Password', ['editable', 'page', 'frame']],
      ['fill_username', 'Fill Username Only', ['editable']],
      ['fill_password', 'Fill Password Only', ['editable']],
      ['fill_totp', 'Fill 2FA / TOTP Code', ['editable']],
      ['sep1', null, ['editable', 'page', 'frame']],
      ['show_password_generator', 'Show Password Generator', ['editable', 'page', 'frame']],
      ['save_credentials', 'Save Credentials to Latch', ['editable', 'page', 'frame']],
      ['choose_credential_fields', 'Choose Custom Login Fields', ['editable', 'page', 'frame']],
      ['redetect_fields', 'Redetect Login Fields', ['editable', 'page', 'frame']],
      ['sep2', null, ['editable', 'page', 'frame']],
      ['request_autotype', 'Request Global Auto-Type', ['editable', 'page', 'frame']],
      ['lock_database', 'Lock Latch Vault', ['editable', 'page', 'frame']],
    ];
    for (const [id, title, contexts] of items) {
      if (!title) {
        chrome.contextMenus.create({ id, parentId: parent, type: 'separator', contexts });
      } else {
        chrome.contextMenus.create({ id, parentId: parent, title, contexts });
      }
    }
  });
}

chrome.runtime.onInstalled.addListener(setupContextMenus);
chrome.runtime.onStartup.addListener(setupContextMenus);
setupContextMenus();

async function runTabCommand(command, tab, frameId) {
  if (!tab?.id) return;
  const sendOpts = frameId != null ? { frameId } : undefined;
  const send = (payload) =>
    chrome.tabs.sendMessage(tab.id, payload, sendOpts).catch(() => {});

  switch (command) {
    case 'fill_username_password':
    case 'fill_username':
    case 'fill_password':
    case 'fill_totp': {
      try {
        let res;
        try {
          res = await getLogins(tab.url, tab.id);
        } catch (e) {
          if (e.errorCode !== 1) throw e;
          await requestUnlock();
          const waited = await waitForUnlock(120_000);
          if (!waited.unlocked) return;
          res = await getLogins(tab.url, tab.id);
        }
        const entries = res.entries || [];
        if (!entries.length) {
          await send({ type: 'toast', message: 'No matching Latch logins for this site.' });
          return;
        }
        const first = entries[0];
        if (command === 'fill_totp') {
          let code = first.totp;
          if (!code && first.uuid) {
            try {
              const t = await sendEncrypted('get-totp', { uuid: first.uuid });
              code = t.totp;
            } catch {}
          }
          if (code) {
            await send({ type: 'fill-totp', totp: code });
          } else {
            await send({ type: 'toast', message: 'No 2FA code found for this login.' });
          }
        } else {
          const mode =
            command === 'fill_username'
              ? 'user'
              : command === 'fill_password'
                ? 'pass'
                : 'both';
          await send({
            type: 'fill',
            mode,
            login: first.login,
            password: first.password,
            entries,
          });
        }
      } catch (e) {
        await send({ type: 'toast', message: e.message || 'Latch is locked or disconnected.' });
      }
      break;
    }
    case 'show_password_generator':
      await send({ type: 'show-generator' });
      break;
    case 'choose_credential_fields':
      await send({ type: 'start-field-picker' });
      break;
    case 'save_credentials':
      await send({ type: 'capture-and-prompt-save' });
      break;
    case 'redetect_fields':
      await send({ type: 'redetect' });
      await refreshTabBadge(tab.id, tab.url);
      break;
    case 'request_autotype': {
      const host = hostFromUrl(tab.url);
      await requestAutotype(host).catch(() => {});
      break;
    }
    case 'lock_database':
      try {
        await sendEncrypted('lock-database', {});
      } catch {}
      updateBadge(tab.id, '🔒', '#ff9f0a');
      await send({ type: 'toast', message: 'Latch vault locked.' });
      break;
  }
}

if (chrome.contextMenus) {
  chrome.contextMenus.onClicked.addListener((info, tab) => {
    runTabCommand(info.menuItemId, tab, info.frameId);
  });
}

if (chrome.commands) {
  chrome.commands.onCommand.addListener(async (command) => {
    const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
    if (tab) await runTabCommand(command, tab);
  });
}

// ---- HTTP Basic Auth autofill ----

if (chrome.webRequest?.onAuthRequired) {
  try {
    chrome.webRequest.onAuthRequired.addListener(
      (details, callback) => {
        const tries = (authAttempts.get(details.requestId) || 0) + 1;
        authAttempts.set(details.requestId, tries);
        if (tries > 1) {
          authAttempts.delete(details.requestId);
          callback({});
          return;
        }
        (async () => {
          try {
            const settings = await getSettings();
            if (!settings.autoFillHttpAuth) {
              callback({});
              return;
            }
            const res = await getLogins(details.url);
            const first = (res.entries || [])[0];
            if (first && first.login && first.password) {
              callback({ authCredentials: { username: first.login, password: first.password } });
            } else {
              callback({});
            }
          } catch {
            callback({});
          }
        })();
      },
      { urls: ['http://*/*', 'https://*/*'] },
      ['asyncBlocking']
    );
  } catch {
    // Some browsers disallow asyncBlocking without extra flags; ignore gracefully.
  }
}

// ---- Tab lifecycle: badges & cross-redirect save prompts ----

chrome.tabs.onUpdated.addListener((tabId, changeInfo, tab) => {
  if (changeInfo.status === 'complete' && tab.url) {
    refreshTabBadge(tabId, tab.url);
    const saved = pendingSaves.get(tabId);
    if (saved) {
      if (Date.now() > saved.expiresAt) {
        pendingSaves.delete(tabId);
      } else if (hostFromUrl(tab.url) === saved.host) {
        chrome.tabs.sendMessage(tabId, { type: 'show-save-banner', payload: saved }).catch(() => {});
      }
    }
  }
});

chrome.tabs.onActivated.addListener(async ({ tabId }) => {
  try {
    const tab = await chrome.tabs.get(tabId);
    if (tab?.url) await refreshTabBadge(tabId, tab.url);
  } catch {}
});

chrome.tabs.onRemoved.addListener((tabId) => {
  tabLogins.delete(tabId);
  pendingSaves.delete(tabId);
});

// ---- Message router (Popup, Content Script, Options) ----

chrome.runtime.onMessage.addListener((msg, sender, sendResponse) => {
  (async () => {
    const tabId = msg.tabId ?? sender.tab?.id;
    switch (msg.type) {
      case 'status':
        return await getStatus();
      case 'reconnect':
        resetConnection();
        return await getStatus();
      case 'associate':
        return await associate();
      case 'get-keys':
        return { keys: await getStoredKeys() };
      case 'remove-key':
        return { keys: await removeStoredKey(msg.id) };
      case 'get-settings':
        return {
          settings: await getSettings(),
          sitePrefs: await getSitePrefs(),
          customFields: await getCustomFieldsMap(),
        };
      case 'save-settings':
        return { settings: await saveSettings(msg.patch || {}) };
      case 'set-site-pref':
        return { sitePrefs: await setSitePref(msg.host, msg.patch) };
      case 'set-custom-fields':
        return { customFields: await setCustomFields(msg.host, msg.mapping) };
      case 'get-page-context': {
        // A login form in an iframe (a sign-in provider's) belongs to the
        // site in the address bar: look logins up by the tab's address.
        const url = (sender.frameId > 0 && sender.tab?.url) || msg.url || sender.tab?.url || '';
        const host = hostFromUrl(url);
        const settings = await getSettings();
        const sitePrefs = await getSitePrefs();
        const customFields = await getCustomFieldsMap();
        const ignored = Boolean(host && sitePrefs[host]?.ignore);
        let entries = [];
        let locked = false;
        let connected = true;
        if (!ignored && url.startsWith('http')) {
          try {
            const res = await getLogins(url, tabId);
            entries = res.entries || [];
          } catch (e) {
            if (e.errorCode === 1) locked = true;
            else connected = false;
          }
        }
        const pendingSave = tabId != null ? pendingSaves.get(tabId) || null : null;
        return {
          // A Check Logins tab: the run fills and submits, not the page's own auto-login.
          checkMode: Boolean(checkRun && tabId != null && checkRun.tabs.has(tabId)),
          host,
          settings,
          sitePref: sitePrefs[host] || {},
          customMapping: customFields[host] || null,
          ignored,
          connected,
          locked,
          entries,
          pendingSave:
            pendingSave && pendingSave.host === host && Date.now() <= pendingSave.expiresAt
              ? pendingSave
              : null,
        };
      }
      case 'get-logins':
        return await getLogins(msg.url || sender.tab?.url || '', tabId);
      case 'get-email-code':
        return await getEmailCode(msg.host || hostFromUrl(sender.tab?.url || ''), msg.since || Date.now() - 10 * 60_000, msg.via || 'any');
      case 'get-totp':
        return await sendEncrypted('get-totp', { uuid: msg.uuid });
      case 'get-groups':
        return { groups: await getGroups() };
      case 'generate-password':
        return { password: await generatePassword() };
      case 'request-autotype':
        return await requestAutotype(msg.search || hostFromUrl(sender.tab?.url || ''));
      case 'request-unlock':
        return await requestUnlock();
      case 'unlock-and-get-logins': {
        const url = msg.url || sender.tab?.url || '';
        const first = await requestUnlock();
        if (!first?.unlocked) {
          const waited = await waitForUnlock(120_000);
          if (!waited.unlocked) {
            return { unlocked: false, cancelled: Boolean(waited.cancelled), entries: [] };
          }
        }
        const res = await getLogins(url, tabId);
        return {
          unlocked: true,
          entries: res.entries || [],
          ignored: Boolean(res.ignored),
          needAssociate: Boolean(res.needAssociate),
        };
      }
      case 'set-login': {
        const res = await sendEncrypted('set-login', {
          url: msg.url,
          login: msg.login,
          password: msg.password,
          uuid: msg.uuid || '',
          groupUuid: msg.groupUuid || '',
          title: msg.title || '',
        });
        if (tabId != null) {
          pendingSaves.delete(tabId);
          await refreshTabBadge(tabId, msg.url);
        }
        return res;
      }
      case 'record-submitted-login': {
        // Check Logins submits saved logins: nothing new to offer saving.
        if (checkRun && tabId != null && checkRun.tabs.has(tabId)) return { prompt: false };
        const settings = await getSettings();
        if (!settings.offerSaveCredentials || !msg.password) return { prompt: false };
        const host = hostFromUrl(msg.url || sender.tab?.url || '');
        const prefs = await getSitePrefs();
        if (!host || prefs[host]?.ignore || prefs[host]?.neverSave) return { prompt: false };
        let existing = [];
        try {
          const r = await getLogins(msg.url || sender.tab?.url || '', tabId);
          existing = r.entries || [];
        } catch {
          return { prompt: false };
        }
        const exactMatch = existing.find(
          (e) => (e.login || '') === (msg.login || '') && e.password === msg.password
        );
        if (exactMatch) return { prompt: false };
        // Submitting a form Latch filled with a generated password: keep that offer
        // (its title and update choice) rather than starting a fresh one.
        const staged = tabId != null ? pendingSaves.get(tabId) : null;
        if (staged?.generated && staged.password === msg.password && Date.now() <= staged.expiresAt) {
          if (msg.login && !staged.login) staged.login = msg.login;
          return { prompt: true, payload: staged };
        }
        const sameUser = existing.find(
          (e) => (e.login || '').toLowerCase() === (msg.login || '').toLowerCase() && msg.login
        );
        const groups = await getGroups();
        const payload = {
          url: msg.url || sender.tab?.url || '',
          host,
          login: msg.login || '',
          password: msg.password,
          title: msg.title || '',
          saveUrl: msg.saveUrl || '',
          loginCandidates: mergeLogins(msg.loginCandidates, existing),
          existing: existing.map((e) => ({ uuid: e.uuid, name: e.name || '', login: e.login || '' })),
          existingUuid: sameUser?.uuid || '',
          existingTitle: sameUser?.name || '',
          groups,
          expiresAt: Date.now() + 90_000,
        };
        if (tabId != null) pendingSaves.set(tabId, payload);
        return { prompt: true, payload };
      }
      case 'record-generated-login': {
        // A password Latch just generated and filled. It exists nowhere else yet,
        // so offer to store it right away (even with "offer to save" off) and keep
        // the offer alive across page loads until it's saved or dismissed.
        if (!msg.password) return { prompt: false };
        const url = msg.url || sender.tab?.url || '';
        const host = hostFromUrl(url);
        let existing = [];
        try {
          existing = (await getLogins(url, tabId)).entries || [];
        } catch {}
        const groups = await getGroups().catch(() => []);
        const sameUser = msg.login
          ? existing.find((e) => (e.login || '').toLowerCase() === msg.login.toLowerCase())
          : null;
        // A change-password form (no username field next to it) updates the
        // site's entry; a sign-up / add-user form makes a new one.
        const updateTarget = sameUser || (msg.changePassword && existing.length === 1 ? existing[0] : null);
        const payload = {
          url,
          host,
          generated: true,
          login: msg.login || updateTarget?.login || '',
          password: msg.password,
          title: msg.title || '',
          saveUrl: msg.saveUrl || '',
          loginCandidates: mergeLogins(msg.loginCandidates, existing),
          existing: existing.map((e) => ({ uuid: e.uuid, name: e.name || '', login: e.login || '' })),
          existingUuid: updateTarget?.uuid || '',
          existingTitle: updateTarget?.name || '',
          groups,
          expiresAt: Date.now() + 15 * 60_000,
        };
        if (tabId != null) {
          pendingSaves.set(tabId, payload);
          chrome.tabs.sendMessage(tabId, { type: 'show-save-banner', payload }).catch(() => {});
        }
        return { prompt: true, payload };
      }
      case 'dismiss-pending-save':
        if (tabId != null) pendingSaves.delete(tabId);
        return { ok: true };
      case 'lock-database':
        try {
          await sendEncrypted('lock-database', {});
        } catch {
          // lock-database always responds with errorCode 1 per spec.
        }
        if (tabId != null) updateBadge(tabId, '🔒', '#ff9f0a');
        return { ok: true };
      default:
        return { error: 'Unknown message' };
    }
  })()
    .then((res) => sendResponse({ ok: true, data: res }))
    .catch((err) => sendResponse({ ok: false, error: err.message, errorCode: err.errorCode }));
  return true;
});


// ---- Check Logins ----
// Latch starts a run by opening CHECK_TRIGGER (a .invalid address that never
// loads). This worker then signs in to each entry's site in a window of its
// own: it asks Latch for the next job over the encrypted connection, opens the
// login page, fills and submits it through the content script, judges what
// came back, and reports it. Latch keeps the results.

const CHECK_TRIGGER = 'http://latch-login-check.invalid/';
let checkRun = null; // { windowId, tabs: Set<tabId>, httpStatus: Map<tabId, code>, loadError: Set<tabId> }

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// Any scheme: Brave upgrades http:// navigations to https:// before the
// request starts. Tabs opening it count too, should the request never start.
const CHECK_HOST = 'latch-login-check.invalid';
chrome.webRequest.onBeforeRequest.addListener(
  (d) => {
    if (d.type === 'main_frame') startLoginCheck(d.tabId);
  },
  { urls: ['*://' + CHECK_HOST + '/*'] }
);
function isCheckTrigger(url) {
  try {
    return new URL(url).hostname === CHECK_HOST;
  } catch {
    return false;
  }
}
chrome.tabs.onCreated.addListener((tab) => {
  if (isCheckTrigger(tab.pendingUrl || tab.url || '')) startLoginCheck(tab.id);
});
chrome.tabs.onUpdated.addListener((tabId, info, tab) => {
  if (info.url && isCheckTrigger(info.url)) startLoginCheck(tabId);
  else if (!info.url && tab && isCheckTrigger(tab.pendingUrl || '')) startLoginCheck(tabId);
});

chrome.webRequest.onCompleted.addListener(
  (d) => {
    if (checkRun && d.type === 'main_frame' && checkRun.tabs.has(d.tabId)) checkRun.httpStatus.set(d.tabId, d.statusCode);
  },
  { urls: ['http://*/*', 'https://*/*'] }
);
chrome.webRequest.onErrorOccurred.addListener(
  (d) => {
    if (checkRun && d.type === 'main_frame' && checkRun.tabs.has(d.tabId) && !/ERR_ABORTED|NS_BINDING_ABORTED/.test(d.error)) {
      checkRun.loadError.add(d.tabId);
      checkRun.lastError = d.error;
    }
  },
  { urls: ['http://*/*', 'https://*/*'] }
);

// A sign-in code a site sent: Latch asks Almanac (new mail) and BlueBubbles
// (new text messages). `via` is how the page said it sent it: 'email',
// 'text' or 'any'. Polls until the code arrives (most come within seconds).
async function getEmailCode(host, sinceMs, via = 'any', waitMs = 75_000) {
  const keys = await checkKeys();
  if (!keys.length) return { error: 'Not paired with Latch' };
  const where = { email: 'your email', text: 'your messages' }[via] || 'your email or messages';
  const end = Date.now() + waitMs;
  while (true) {
    const r = await sendEncrypted('latch-email-code', { keys, host, since: Math.floor(sinceMs / 1000), via });
    if (r.code) return { code: r.code, from: r.from || '', source: r.source || 'email' };
    // An older Latch doesn't say `bluebubbles`: it only reads email.
    const mail = r.almanac !== false;
    const texts = r.bluebubbles === true;
    if (!mail && !texts) {
      return {
        error:
          via === 'text'
            ? 'BlueBubbles is not signed in on this computer, so Latch cannot read the texted code.'
            : via === 'email'
              ? 'Almanac is not running, so Latch cannot read the emailed code.'
              : 'Almanac is not running and BlueBubbles is not signed in, so Latch cannot read the code.',
      };
    }
    if (Date.now() > end) return { error: `No code arrived in ${where} yet.` };
    await sleep(3000);
  }
}

async function checkKeys() {
  const keys = await getStoredKeys();
  return keys.map((k) => ({ id: k.id, key: k.key }));
}

// Resolves when the tab finishes loading (or after `ms`).
function waitTabLoaded(tabId, ms) {
  return new Promise((resolve) => {
    let done = false;
    const finish = () => {
      if (done) return;
      done = true;
      chrome.tabs.onUpdated.removeListener(listener);
      clearTimeout(timer);
      resolve();
    };
    const listener = (id, info) => {
      if (id === tabId && info.status === 'complete') finish();
    };
    const timer = setTimeout(finish, ms);
    chrome.tabs.onUpdated.addListener(listener);
    chrome.tabs.get(tabId).then((t) => { if (t.status === 'complete') finish(); }).catch(finish);
  });
}

// After a submit: wait for a navigation to start and finish, or for the
// page to settle when it signs in without navigating.
async function waitAfterSubmit(tabId) {
  const started = await new Promise((resolve) => {
    const listener = (id, info) => {
      if (id === tabId && info.status === 'loading') {
        chrome.tabs.onUpdated.removeListener(listener);
        clearTimeout(timer);
        resolve(true);
      }
    };
    const timer = setTimeout(() => {
      chrome.tabs.onUpdated.removeListener(listener);
      resolve(false);
    }, 5000);
    chrome.tabs.onUpdated.addListener(listener);
  });
  if (started) await waitTabLoaded(tabId, 20000);
  await sleep(2500);
}

async function tabMessage(tabId, msg, allFrames = false) {
  for (let i = 0; i < 6; i++) {
    try {
      const r = allFrames ? await chrome.tabs.sendMessage(tabId, msg) : await chrome.tabs.sendMessage(tabId, msg, { frameId: 0 });
      if (r) return r;
    } catch {}
    await sleep(700);
  }
  return null;
}

function judge(firstStep, steps, ev, httpStatus) {
  const where = ev?.url || '';
  if (!ev) return { status: 'unclear', detail: 'The page stopped answering.' };
  if (ev.captcha) return { status: 'captcha', detail: 'The site wants a CAPTCHA solved.' };
  if (firstStep === 'none') {
    if (ev.signedIn) return { status: 'ok', detail: 'Signed in already (the site shows Sign out).' };
    if (httpStatus === 403 || httpStatus === 429 || httpStatus === 503)
      return { status: 'captcha', detail: 'The site blocked automated access (HTTP ' + httpStatus + ').' };
    return { status: 'no-form', detail: 'No login form found, not even behind a Sign in link.' };
  }
  if (ev.error) return { status: 'rejected', detail: ev.error };
  if (ev.otp) return { status: 'needs-2fa', detail: 'Asked for a verification code: the password was accepted.' };
  if (ev.hasPassword) return { status: 'unclear', detail: 'The login form was still there afterwards.' };
  if (steps.at(-1) === 'user' || steps.at(-1) === 'waiting') return { status: 'unclear', detail: 'Took the username, but no password field came up.' };
  let path = where;
  try { const u = new URL(where); path = u.host + u.pathname; } catch {}
  return { status: 'ok', detail: 'Signed in: ' + path };
}

// Opens `url` in the run's tab and waits for it; the HTTP status it got.
async function loadInTab(tabId, url) {
  checkRun.httpStatus.delete(tabId);
  checkRun.loadError.delete(tabId);
  await chrome.tabs.update(tabId, { url });
  await new Promise((r) => setTimeout(r, 300));
  await waitTabLoaded(tabId, 30000);
  await sleep(1800);
  return checkRun.httpStatus.get(tabId) || 0;
}

// A login form on the page (any frame), waiting up to `ms` for one drawn
// late. Fills and submits it when there: the first step's answer.
async function findAndStep(tabId, job, ms) {
  const end = Date.now() + ms;
  let r = null;
  do {
    r = await tabMessage(tabId, { type: 'latch-check-step', login: job.login, password: job.password }, true);
    if (r && r.step !== 'none') return r;
    if (Date.now() >= end) break;
    await sleep(1200);
  } while (true);
  return r;
}

const COMMON_LOGIN_PATHS = ['/login', '/signin', '/account/login', '/users/sign_in', '/user/login'];

async function runLoginCheckJob(job) {
  const startedAt = Date.now();
  const tab = await chrome.tabs.create({ windowId: checkRun.windowId, url: 'about:blank', active: true });
  checkRun.tabs.add(tab.id);
  try {
    let status = await loadInTab(tab.id, job.url);
    if (checkRun.loadError.has(tab.id)) {
      return { status: 'unreachable', detail: 'The page did not load: ' + (checkRun.lastError || 'network error') };
    }
    let origin = '';
    try { origin = new URL(job.url).origin; } catch {}
    // An old login address that's gone: start again from the site's front page.
    if ((status === 404 || status === 410) && origin && new URL(job.url).pathname !== '/') {
      status = await loadInTab(tab.id, origin + '/');
      if (checkRun.loadError.has(tab.id)) return { status: 'unreachable', detail: 'The page did not load: ' + (checkRun.lastError || 'network error') };
    }

    let r = await findAndStep(tab.id, job, 5000);
    if (!r) return { status: 'unreachable', detail: 'The page did not load (or the extension cannot run on it).' };

    // No form here: signed in already? Else follow a Sign in link (twice at
    // most), then try the usual login addresses.
    if (r.step === 'none' && !r.evaluation?.signedIn && !r.evaluation?.captcha) {
      for (let hop = 0; hop < 2 && r.step === 'none'; hop++) {
        const link = await tabMessage(tab.id, { type: 'latch-check-find-login' });
        if (!link?.found) break;
        if (link.href) status = await loadInTab(tab.id, link.href);
        else await waitAfterSubmit(tab.id);
        r = (await findAndStep(tab.id, job, 4000)) || r;
      }
      if (r.step === 'none' && origin && !r.evaluation?.signedIn) {
        for (const p of COMMON_LOGIN_PATHS) {
          const st = await loadInTab(tab.id, origin + p);
          if (checkRun.loadError.has(tab.id) || st >= 400) continue;
          const tried = await findAndStep(tab.id, job, 2500);
          if (tried && tried.step !== 'none') {
            r = tried;
            status = st;
            break;
          }
        }
      }
    }
    if (r.step === 'none') return judge('none', [], r.evaluation, status);

    // Signed in steps: after a username step, wait for its password step
    // (some draw it seconds later) instead of sending the username again.
    const steps = [r.step];
    await waitAfterSubmit(tab.id);
    for (let i = 0; i < 8 && steps.at(-1) !== 'pass'; i++) {
      const ev = (await tabMessage(tab.id, { type: 'latch-check-evaluate' }))?.evaluation;
      if (ev && (ev.error || ev.captcha || ev.otp || ev.emailCode)) break;
      const next = await tabMessage(tab.id, { type: 'latch-check-step', login: job.login, password: job.password }, true);
      if (!next || next.step === 'none') break;
      if (next.step === 'waiting') {
        await sleep(1500);
        continue;
      }
      steps.push(next.step);
      await waitAfterSubmit(tab.id);
    }

    let ev = (await tabMessage(tab.id, { type: 'latch-check-evaluate' }))?.evaluation;
    let viaEmail = '';
    if (ev && ev.emailCode && !ev.captcha && !ev.error) {
      const got = await getEmailCode(hostFromUrl(ev.url || job.url), startedAt - 60_000, ev.codeVia || 'any');
      if (got.code) {
        const fr = await tabMessage(tab.id, { type: 'latch-check-fill-code', code: got.code });
        if (fr?.filled) {
          viaEmail = got.source === 'text' ? 'a text message' : 'email';
          await waitAfterSubmit(tab.id);
          ev = (await tabMessage(tab.id, { type: 'latch-check-evaluate' }))?.evaluation;
        }
      } else if (got.error) {
        return { status: 'needs-2fa', detail: 'Sent a code: ' + got.error, finalUrl: ev.url || '' };
      }
    }
    const verdict = judge(steps[0], steps, ev, status);
    if (viaEmail && verdict.status === 'ok') verdict.detail = `Signed in with the code from ${viaEmail}: ` + verdict.detail.replace(/^Signed in: /, '');
    verdict.finalUrl = ev?.url || '';
    return verdict;
  } finally {
    checkRun.tabs.delete(tab.id);
    checkRun.httpStatus.delete(tab.id);
    checkRun.loadError.delete(tab.id);
    try { await chrome.tabs.remove(tab.id); } catch {}
  }
}

async function startLoginCheck(triggerTabId) {
  if (checkRun) return;
  checkRun = { windowId: null, tabs: new Set(), httpStatus: new Map(), loadError: new Set(), lastError: '' };
  try {
    if (triggerTabId >= 0) chrome.tabs.remove(triggerTabId).catch(() => {});
    const keys = await checkKeys();
    if (!keys.length) throw new Error('Not connected to Latch yet');
    const win = await chrome.windows.create({ url: 'about:blank', focused: false, width: 1100, height: 850 });
    checkRun.windowId = win.id;
    while (true) {
      const next = await sendEncrypted('latch-login-check-next', { keys });
      const job = next?.job;
      if (!job) break;
      let verdict;
      try {
        verdict = await Promise.race([
          runLoginCheckJob(job),
          sleep(150000).then(() => ({ status: 'unclear', detail: 'Gave up after 150 seconds.' })),
        ]);
      } catch (e) {
        verdict = { status: 'unclear', detail: 'Check failed: ' + (e.message || e) };
      }
      await sendEncrypted('latch-login-check-result', {
        keys,
        id: job.id,
        uuid: job.uuid,
        status: verdict.status,
        detail: verdict.detail,
        finalUrl: verdict.finalUrl || '',
      });
      await sleep(1500);
    }
  } catch (e) {
    console.error('Latch: Check Logins stopped:', e);
    // Tell Latch why, so its Check Logins sheet can say so.
    try {
      await sendEncrypted('latch-login-check-error', { keys: await checkKeys(), detail: String(e?.message || e) });
    } catch {}
  } finally {
    const windowId = checkRun?.windowId;
    checkRun = null;
    if (windowId != null) chrome.windows.remove(windowId).catch(() => {});
  }
}
