// Latch Browser — Background Service Worker
// Implements the KeePassXC-Browser NaCl (X25519 + XSalsa20-Poly1305) native
// messaging protocol, talking to `io.github.benwbooth.latch` (with fallback
// to `org.keepassxc.keepassxc_browser`).

if (typeof importScripts === 'function') {
  try {
    importScripts('vendor/nacl.min.js');
  } catch (e) {
    // Firefox loads vendor/nacl.min.js via manifest scripts array.
  }
}

const HOST_PRIMARY = 'io.github.benwbooth.latch';
const HOST_COMPAT = 'org.keepassxc.keepassxc_browser';

let port = null;
let connectedHost = null;
let clientKeyPair = null;
let hostPublicKey = null;
let clientId = null;
const pending = [];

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

function connectPort(hostName) {
  return new Promise((resolve, reject) => {
    try {
      const p = chrome.runtime.connectNative(hostName);
      let settled = false;
      p.onDisconnect.addListener(() => {
        const err = chrome.runtime.lastError?.message || 'Disconnected from Latch';
        if (port === p) {
          port = null;
          hostPublicKey = null;
        }
        while (pending.length) {
          pending.shift().reject(new Error(err));
        }
        if (!settled) {
          settled = true;
          reject(new Error(err));
        }
      });
      p.onMessage.addListener((msg) => {
        const next = pending.shift();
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

function sendRaw(msg) {
  return new Promise((resolve, reject) => {
    if (!port) return reject(new Error('Not connected to Latch'));
    pending.push({ resolve, reject });
    try {
      port.postMessage(msg);
    } catch (e) {
      pending.pop();
      reject(e);
    }
  });
}

async function ensureSession() {
  if (port && hostPublicKey && clientKeyPair && clientId) return;
  if (!port) {
    try {
      await connectPort(HOST_PRIMARY);
    } catch {
      await connectPort(HOST_COMPAT);
    }
  }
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
    throw new Error(resp.error || 'Key exchange with Latch failed');
  }
  hostPublicKey = fromBase64(resp.publicKey);
}

async function sendEncrypted(action, payloadObj) {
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
  const opened = nacl.box.open(fromBase64(resp.message), respNonce, hostPublicKey, clientKeyPair.secretKey);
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

async function getLogins(url) {
  const keys = await getStoredKeys();
  if (!keys.length) return { entries: [], needAssociate: true };
  try {
    const resp = await sendEncrypted('get-logins', {
      url,
      keys: keys.map((k) => ({ id: k.id, key: k.key })),
    });
    return { entries: resp.entries || [] };
  } catch (e) {
    if (e.errorCode === 15) return { entries: [] };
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
  const opened = nacl.box.open(fromBase64(resp.message), respNonce, hostPublicKey, clientKeyPair.secretKey);
  if (!opened) throw new Error('Failed to decrypt generated password');
  return JSON.parse(new TextDecoder().decode(opened)).password;
}

chrome.runtime.onMessage.addListener((msg, sender, sendResponse) => {
  (async () => {
    switch (msg.type) {
      case 'status':
        return await getStatus();
      case 'associate':
        return await associate();
      case 'get-logins':
        return await getLogins(msg.url);
      case 'get-totp':
        return await sendEncrypted('get-totp', { uuid: msg.uuid });
      case 'generate-password':
        return { password: await generatePassword() };
      case 'set-login':
        return await sendEncrypted('set-login', {
          url: msg.url,
          login: msg.login,
          password: msg.password,
          uuid: msg.uuid || '',
        });
      case 'lock-database':
        try {
          await sendEncrypted('lock-database', {});
        } catch {
          // lock-database always responds with errorCode 1 per spec.
        }
        return { ok: true };
      default:
        return { error: 'Unknown message' };
    }
  })()
    .then((res) => sendResponse({ ok: true, data: res }))
    .catch((err) => sendResponse({ ok: false, error: err.message, errorCode: err.errorCode }));
  return true;
});
