// Latch Browser — Popup Controller

const statusEl = document.getElementById('status-bar');
const reconnectBox = document.getElementById('reconnect-box');
const reconnectMsg = document.getElementById('reconnect-msg');
const unlockBox = document.getElementById('unlock-box');
const pairBox = document.getElementById('pair-box');
const ignoredBox = document.getElementById('ignored-box');
const ignoredMsg = document.getElementById('ignored-msg');
const filterInput = document.getElementById('filter-input');
const entriesEl = document.getElementById('entries');
const genBox = document.getElementById('gen-box');
const genOutput = document.getElementById('gen-output');
const ignoreBtn = document.getElementById('btn-ignore');

let activeTab = null;
let activeHost = '';
let allEntries = [];
let siteIgnored = false;

function sendBg(msg) {
  return new Promise((resolve) => chrome.runtime.sendMessage(msg, resolve));
}

function setStatus(text, kind = '') {
  statusEl.textContent = text;
  statusEl.className = 'status-bar' + (kind ? ' ' + kind : '');
}

async function currentTab() {
  const tabs = await chrome.tabs.query({ active: true, currentWindow: true });
  return tabs[0];
}

function hostOf(url) {
  try {
    return new URL(url).hostname.toLowerCase();
  } catch {
    return '';
  }
}

function renderEntries() {
  entriesEl.innerHTML = '';
  const q = filterInput.value.trim().toLowerCase();
  const list = q
    ? allEntries.filter((e) =>
        `${e.name || ''} ${e.login || ''} ${e.group || ''}`.toLowerCase().includes(q)
      )
    : allEntries;

  if (!list.length) {
    entriesEl.innerHTML = `<div class="muted">${q ? 'No matching logins.' : 'No saved logins for this site.'}</div>`;
    return;
  }

  for (const e of list) {
    const row = document.createElement('div');
    row.className = 'entry';
    row.innerHTML = `
      <div class="entry-top">
        <div class="entry-meta">
          <div class="entry-title"></div>
          <div class="entry-user"></div>
        </div>
        <div class="entry-actions">
          ${e.totp ? '<button class="pill-btn btn-totp" title="Copy & fill 2FA code">2FA</button>' : ''}
          <button class="pill-btn btn-copy-user" title="Copy username">User</button>
          <button class="pill-btn btn-copy-pass" title="Copy password">Pass</button>
          <button class="pill-btn accent btn-fill" title="Fill username & password">Fill</button>
        </div>
      </div>
    `;
    row.querySelector('.entry-title').textContent = e.name || 'Untitled';
    row.querySelector('.entry-user').textContent = e.login || '(no username)';

    const doFill = async () => {
      await chrome.tabs.sendMessage(activeTab.id, {
        type: 'fill',
        mode: 'both',
        login: e.login,
        password: e.password,
      }).catch(() => {});
      window.close();
    };

    row.addEventListener('click', doFill);
    row.querySelector('.btn-fill').addEventListener('click', (ev) => {
      ev.stopPropagation();
      doFill();
    });
    row.querySelector('.btn-copy-user').addEventListener('click', async (ev) => {
      ev.stopPropagation();
      await navigator.clipboard.writeText(e.login || '');
      setStatus('Username copied.', 'ok');
    });
    row.querySelector('.btn-copy-pass').addEventListener('click', async (ev) => {
      ev.stopPropagation();
      await navigator.clipboard.writeText(e.password || '');
      setStatus('Password copied.', 'ok');
    });
    const totpBtn = row.querySelector('.btn-totp');
    if (totpBtn) {
      totpBtn.addEventListener('click', async (ev) => {
        ev.stopPropagation();
        let code = e.totp;
        if (e.uuid) {
          const fresh = await sendBg({ type: 'get-totp', uuid: e.uuid });
          if (fresh?.ok && fresh.data?.totp) code = fresh.data.totp;
        }
        if (code) {
          await navigator.clipboard.writeText(code);
          await chrome.tabs.sendMessage(activeTab.id, { type: 'fill-totp', totp: code }).catch(() => {});
          setStatus(`Copied & filled 2FA (${code}).`, 'ok');
        }
      });
    }

    // Custom string fields (click to copy & fill into focused input)
    if (Array.isArray(e.stringFields) && e.stringFields.length) {
      const cfWrap = document.createElement('div');
      cfWrap.className = 'custom-fields';
      for (const obj of e.stringFields) {
        const [k, v] = Object.entries(obj)[0] || [];
        if (!k) continue;
        const b = document.createElement('button');
        b.className = 'pill-btn';
        b.textContent = k;
        b.title = `Copy & fill custom field "${k}"`;
        b.addEventListener('click', async (ev) => {
          ev.stopPropagation();
          await navigator.clipboard.writeText(String(v || ''));
          await chrome.tabs.sendMessage(activeTab.id, { type: 'fill-custom-field', value: String(v || '') }).catch(() => {});
          setStatus(`Copied custom field "${k}".`, 'ok');
        });
        cfWrap.appendChild(b);
      }
      row.appendChild(cfWrap);
    }

    entriesEl.appendChild(row);
  }
}

let unlockPollTimer = null;
let surfacedOnce = false;

function stopUnlockPoll() {
  if (unlockPollTimer) {
    clearTimeout(unlockPollTimer);
    unlockPollTimer = null;
  }
}

// While locked, poll status quietly and only re-render once the state changes,
// so the unlock card doesn't blink on every poll.
function scheduleUnlockPoll() {
  stopUnlockPoll();
  unlockPollTimer = setTimeout(async () => {
    unlockPollTimer = null;
    const st = await sendBg({ type: 'status' });
    if (st?.ok && st.data.connected && st.data.locked) {
      scheduleUnlockPoll();
    } else {
      refresh();
    }
  }, 500);
}

async function refresh() {
  stopUnlockPoll();
  entriesEl.innerHTML = '';
  reconnectBox.classList.add('hidden');
  unlockBox.classList.add('hidden');
  pairBox.classList.add('hidden');
  ignoredBox.classList.add('hidden');
  filterInput.classList.add('hidden');
  allEntries = [];

  activeTab = await currentTab();
  activeHost = hostOf(activeTab?.url || '');

  const st = await sendBg({ type: 'status' });
  if (!st || !st.ok || !st.data.connected) {
    const err = st?.data?.error || 'Latch desktop app is not running.';
    setStatus(err, 'err');
    reconnectMsg.textContent = err;
    reconnectBox.classList.remove('hidden');
    return;
  }
  if (st.data.locked) {
    setStatus('Waiting for Latch to unlock…', 'warn');
    unlockBox.classList.remove('hidden');
    if (!surfacedOnce) {
      surfacedOnce = true;
      sendBg({ type: 'request-unlock' });
    }
    scheduleUnlockPoll();
    return;
  }
  surfacedOnce = false;
  if (!st.data.associated) {
    setStatus('Connected to Latch (not paired yet).');
    pairBox.classList.remove('hidden');
    return;
  }

  setStatus(`Connected · ${st.data.id}`, 'ok');
  if (!activeTab?.url || !activeTab.url.startsWith('http')) {
    entriesEl.innerHTML = '<div class="muted">Open a web page to match logins.</div>';
    return;
  }

  const res = await sendBg({ type: 'get-logins', url: activeTab.url, tabId: activeTab.id });
  if (!res?.ok) {
    setStatus(res?.error || 'Failed to query logins.', 'err');
    return;
  }
  siteIgnored = Boolean(res.data.ignored);
  ignoreBtn.textContent = siteIgnored ? 'Unignore' : 'Ignore Site';
  if (siteIgnored) {
    ignoredMsg.textContent = `Autofill is paused for ${activeHost}.`;
    ignoredBox.classList.remove('hidden');
    return;
  }

  allEntries = res.data.entries || [];
  if (allEntries.length > 3) {
    filterInput.classList.remove('hidden');
    filterInput.focus();
  }
  renderEntries();
}

async function generateAndShow() {
  const res = await sendBg({ type: 'generate-password' });
  if (!res?.ok) {
    setStatus(res?.error || 'Could not generate password.', 'err');
    return;
  }
  genOutput.textContent = res.data.password;
  genBox.classList.remove('hidden');
}

filterInput.addEventListener('input', renderEntries);

document.getElementById('btn-reconnect').addEventListener('click', async () => {
  setStatus('Reconnecting to Latch…');
  await sendBg({ type: 'reconnect' });
  refresh();
});

document.getElementById('btn-unlock').addEventListener('click', async () => {
  setStatus('Surfacing Latch…', 'warn');
  await sendBg({ type: 'request-unlock' });
});

window.addEventListener('unload', stopUnlockPoll);

document.getElementById('btn-pair').addEventListener('click', async () => {
  setStatus('Approve pairing in the Latch window…');
  const res = await sendBg({ type: 'associate' });
  if (!res?.ok) {
    setStatus(res?.error || 'Pairing declined.', 'err');
    return;
  }
  refresh();
});

document.getElementById('btn-unignore').addEventListener('click', async () => {
  if (!activeHost) return;
  await sendBg({ type: 'set-site-pref', host: activeHost, patch: { ignore: false } });
  if (activeTab?.id) chrome.tabs.sendMessage(activeTab.id, { type: 'redetect' }).catch(() => {});
  refresh();
});

document.getElementById('btn-reload').addEventListener('click', async () => {
  if (activeTab?.id) chrome.tabs.sendMessage(activeTab.id, { type: 'redetect' }).catch(() => {});
  await sendBg({ type: 'reconnect' });
  refresh();
});

document.getElementById('btn-gen').addEventListener('click', generateAndShow);
document.getElementById('btn-regen').addEventListener('click', generateAndShow);

document.getElementById('btn-copy-gen').addEventListener('click', async () => {
  if (genOutput.textContent) {
    await navigator.clipboard.writeText(genOutput.textContent);
    setStatus('Generated password copied.', 'ok');
  }
});

document.getElementById('btn-fill-gen').addEventListener('click', async () => {
  if (genOutput.textContent && activeTab?.id) {
    await chrome.tabs.sendMessage(activeTab.id, {
      type: 'fill',
      mode: 'pass',
      password: genOutput.textContent,
    }).catch(() => {});
    window.close();
  }
});

document.getElementById('btn-lock').addEventListener('click', async () => {
  await sendBg({ type: 'lock-database' });
  refresh();
});

document.getElementById('btn-options').addEventListener('click', () => {
  chrome.runtime.openOptionsPage();
});

document.getElementById('btn-pick').addEventListener('click', async () => {
  if (activeTab?.id) {
    await chrome.tabs.sendMessage(activeTab.id, { type: 'start-field-picker' }).catch(() => {});
    window.close();
  }
});

document.getElementById('btn-save').addEventListener('click', async () => {
  if (activeTab?.id) {
    await chrome.tabs.sendMessage(activeTab.id, { type: 'capture-and-prompt-save' }).catch(() => {});
    window.close();
  }
});

document.getElementById('btn-autotype').addEventListener('click', async () => {
  await sendBg({ type: 'request-autotype', search: activeHost });
  window.close();
});

ignoreBtn.addEventListener('click', async () => {
  if (!activeHost) return;
  await sendBg({ type: 'set-site-pref', host: activeHost, patch: { ignore: !siteIgnored } });
  if (activeTab?.id) chrome.tabs.sendMessage(activeTab.id, { type: 'redetect' }).catch(() => {});
  refresh();
});

refresh();
