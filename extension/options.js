// Latch Browser — Options Controller

const TOGGLE_IDS = [
  'showFieldIcons',
  'showTotpIcon',
  'showGeneratorIcon',
  'offerSaveCredentials',
  'autoFillSingle',
  'autoSubmit',
  'autoFillHttpAuth',
];

function sendBg(msg) {
  return new Promise((resolve) => chrome.runtime.sendMessage(msg, resolve));
}

async function load() {
  const [cfg, keysResp] = await Promise.all([
    sendBg({ type: 'get-settings' }),
    sendBg({ type: 'get-keys' }),
  ]);
  const settings = cfg?.data?.settings || {};
  for (const id of TOGGLE_IDS) {
    const el = document.getElementById(id);
    if (!el) continue;
    el.checked = Boolean(settings[id]);
    el.onchange = () => sendBg({ type: 'save-settings', patch: { [id]: el.checked } });
  }

  renderKeys(keysResp?.data?.keys || []);
  renderSites(cfg?.data?.sitePrefs || {});
  renderCustomFields(cfg?.data?.customFields || {});
}

function renderKeys(keys) {
  const el = document.getElementById('keys-list');
  el.innerHTML = '';
  if (!keys.length) {
    el.innerHTML = '<div class="muted">No vaults paired yet. Click the Latch toolbar icon to pair.</div>';
    return;
  }
  for (const k of keys) {
    const row = document.createElement('div');
    row.className = 'list-row';
    row.innerHTML = `<div><strong></strong><div class="mono"></div></div><button class="btn-del">Remove</button>`;
    row.querySelector('strong').textContent = k.id;
    row.querySelector('.mono').textContent = `${(k.key || '').slice(0, 22)}…`;
    row.querySelector('.btn-del').addEventListener('click', async () => {
      const r = await sendBg({ type: 'remove-key', id: k.id });
      renderKeys(r?.data?.keys || []);
    });
    el.appendChild(row);
  }
}

function renderSites(sitePrefs) {
  const el = document.getElementById('sites-list');
  el.innerHTML = '';
  const hosts = Object.keys(sitePrefs).sort();
  if (!hosts.length) {
    el.innerHTML = '<div class="muted">No per-site overrides saved.</div>';
    return;
  }
  for (const host of hosts) {
    const pref = sitePrefs[host];
    const flags = [];
    if (pref.ignore) flags.push('Ignored');
    if (pref.neverSave) flags.push('Never save');
    const row = document.createElement('div');
    row.className = 'list-row';
    row.innerHTML = `<div><strong></strong><div class="mono"></div></div><button class="btn-del">Reset</button>`;
    row.querySelector('strong').textContent = host;
    row.querySelector('.mono').textContent = flags.join(' · ') || 'Custom';
    row.querySelector('.btn-del').addEventListener('click', async () => {
      const r = await sendBg({ type: 'set-site-pref', host, patch: null });
      renderSites(r?.data?.sitePrefs || {});
    });
    el.appendChild(row);
  }
}

function renderCustomFields(map) {
  const el = document.getElementById('fields-list');
  el.innerHTML = '';
  const hosts = Object.keys(map).sort();
  if (!hosts.length) {
    el.innerHTML = '<div class="muted">No custom field mappings saved. Use “Pick Fields” from the popup on any site.</div>';
    return;
  }
  for (const host of hosts) {
    const m = map[host];
    const parts = Object.entries(m)
      .filter(([, v]) => v)
      .map(([k, v]) => `${k}: ${v}`);
    const row = document.createElement('div');
    row.className = 'list-row';
    row.innerHTML = `<div><strong></strong><div class="mono"></div></div><button class="btn-del">Remove</button>`;
    row.querySelector('strong').textContent = host;
    row.querySelector('.mono').textContent = parts.join(' · ');
    row.querySelector('.btn-del').addEventListener('click', async () => {
      const r = await sendBg({ type: 'set-custom-fields', host, mapping: null });
      renderCustomFields(r?.data?.customFields || {});
    });
    el.appendChild(row);
  }
}

load();
