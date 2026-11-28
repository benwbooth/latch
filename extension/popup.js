// Latch Browser — Popup Controller

const statusEl = document.getElementById('status-bar');
const pairBox = document.getElementById('pair-box');
const entriesEl = document.getElementById('entries');
const genBox = document.getElementById('gen-box');
const genOutput = document.getElementById('gen-output');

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

async function refresh() {
  entriesEl.innerHTML = '';
  pairBox.classList.add('hidden');
  const st = await sendBg({ type: 'status' });
  if (!st || !st.ok || !st.data.connected) {
    setStatus(st?.data?.error || 'Latch desktop app is not running.', 'err');
    return;
  }
  if (st.data.locked) {
    setStatus('Vault is locked — unlock Latch to autofill.', 'err');
    return;
  }
  if (!st.data.associated) {
    setStatus('Connected to Latch (not paired yet).');
    pairBox.classList.remove('hidden');
    return;
  }

  setStatus(`Connected to Latch (${st.data.id})`, 'ok');
  const tab = await currentTab();
  if (!tab?.url || !tab.url.startsWith('http')) {
    entriesEl.innerHTML = '<div class="muted">Open a web page to match logins.</div>';
    return;
  }
  const res = await sendBg({ type: 'get-logins', url: tab.url });
  if (!res?.ok) {
    setStatus(res?.error || 'Failed to query logins.', 'err');
    return;
  }
  const list = res.data.entries || [];
  if (!list.length) {
    entriesEl.innerHTML = '<div class="muted">No matching logins for this site.</div>';
    return;
  }
  for (const e of list) {
    const row = document.createElement('div');
    row.className = 'entry';
    row.innerHTML = `
      <div class="entry-meta">
        <div class="entry-title"></div>
        <div class="entry-user"></div>
      </div>
      <div class="entry-actions">
        ${e.totp ? '<button class="pill-btn btn-totp">2FA</button>' : ''}
        <button class="pill-btn btn-fill">Fill</button>
      </div>
    `;
    row.querySelector('.entry-title').textContent = e.name || 'Untitled';
    row.querySelector('.entry-user').textContent = e.login || '';
    const doFill = async () => {
      await chrome.tabs.sendMessage(tab.id, { type: 'fill', login: e.login, password: e.password });
      window.close();
    };
    row.addEventListener('click', doFill);
    row.querySelector('.btn-fill').addEventListener('click', (ev) => {
      ev.stopPropagation();
      doFill();
    });
    const totpBtn = row.querySelector('.btn-totp');
    if (totpBtn) {
      totpBtn.addEventListener('click', async (ev) => {
        ev.stopPropagation();
        await navigator.clipboard.writeText(e.totp);
        await chrome.tabs.sendMessage(tab.id, { type: 'fill-totp', totp: e.totp }).catch(() => {});
        setStatus('Copied & filled 2FA code.', 'ok');
      });
    }
    entriesEl.appendChild(row);
  }
}

document.getElementById('btn-pair').addEventListener('click', async () => {
  setStatus('Approve pairing in the Latch window…');
  const res = await sendBg({ type: 'associate' });
  if (!res?.ok) {
    setStatus(res?.error || 'Pairing declined.', 'err');
    return;
  }
  refresh();
});

document.getElementById('btn-gen').addEventListener('click', async () => {
  const res = await sendBg({ type: 'generate-password' });
  if (!res?.ok) {
    setStatus(res?.error || 'Could not generate password.', 'err');
    return;
  }
  genOutput.textContent = res.data.password;
  genBox.classList.remove('hidden');
});

document.getElementById('btn-copy-gen').addEventListener('click', async () => {
  if (genOutput.textContent) {
    await navigator.clipboard.writeText(genOutput.textContent);
    setStatus('Generated password copied.', 'ok');
  }
});

document.getElementById('btn-lock').addEventListener('click', async () => {
  await sendBg({ type: 'lock-database' });
  refresh();
});

refresh();
