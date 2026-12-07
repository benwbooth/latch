// Latch Browser — Content Script
// Smart form & Shadow DOM login detector, inline Latch icons, isolated Shadow DOM
// credential dropdown, inline password generator, interactive custom field picker,
// multi-step login support, split-box TOTP fill, and Save/Update banner.

(() => {
  if (window.__latchContentLoaded) return;
  window.__latchContentLoaded = true;

  const isTopFrame = window === window.top;
  const HOST_NAME = location.hostname.toLowerCase();

  let pageCtx = {
    host: HOST_NAME,
    settings: {
      autoFillSingle: false,
      autoSubmit: false,
      showFieldIcons: true,
      showTotpIcon: true,
      showGeneratorIcon: true,
      offerSaveCredentials: true,
    },
    sitePref: {},
    customMapping: null,
    ignored: false,
    connected: false,
    locked: false,
    entries: [],
    pendingSave: null,
  };

  let detected = { user: null, password: null, confirmPassword: null, totp: null, otpGroup: [] };
  let autoFilledOnce = false;
  let autoFilledStage = '';
  let lastTypedUsername = '';

  // Remember username across multi-step logins (e.g. Google/Microsoft/Okta step 1 -> step 2).
  try {
    const remembered = sessionStorage.getItem('__latch_last_user');
    if (remembered) lastTypedUsername = remembered;
  } catch {}

  function sendBg(msg) {
    return new Promise((resolve) => {
      try {
        chrome.runtime.sendMessage(msg, (resp) => {
          if (chrome.runtime.lastError) resolve({ ok: false, error: chrome.runtime.lastError.message });
          else resolve(resp || { ok: false });
        });
      } catch (e) {
        resolve({ ok: false, error: e.message });
      }
    });
  }

  // ---- React / Vue / Angular safe native value setter ----

  function setNativeValue(el, value) {
    if (!el) return;
    el.focus();
    const proto = Object.getPrototypeOf(el);
    const desc = Object.getOwnPropertyDescriptor(proto, 'value');
    if (desc && desc.set) {
      desc.set.call(el, value);
    } else {
      el.value = value;
    }
    el.dispatchEvent(new Event('input', { bubbles: true, composed: true }));
    el.dispatchEvent(new Event('change', { bubbles: true, composed: true }));
    el.dispatchEvent(new KeyboardEvent('keyup', { bubbles: true, composed: true, key: 'a' }));
  }

  // ---- Deep DOM & Open Shadow DOM input discovery ----

  function collectInputs(root = document, out = []) {
    const list = root.querySelectorAll('input');
    for (const el of list) out.push(el);
    const all = root.querySelectorAll('*');
    for (const node of all) {
      if (node.shadowRoot) collectInputs(node.shadowRoot, out);
    }
    return out;
  }

  function isVisibleInput(el) {
    if (!el || el.disabled || el.readOnly) return false;
    const type = (el.type || 'text').toLowerCase();
    if (['hidden', 'submit', 'button', 'checkbox', 'radio', 'file', 'image', 'reset', 'range', 'color', 'date'].includes(type)) {
      return false;
    }
    const style = getComputedStyle(el);
    if (style.display === 'none' || style.visibility === 'hidden' || parseFloat(style.opacity) === 0) {
      return false;
    }
    const r = el.getBoundingClientRect();
    return r.width >= 20 && r.height >= 14;
  }

  function fieldHints(el) {
    return [
      el.autocomplete || '',
      el.name || '',
      el.id || '',
      el.placeholder || '',
      el.getAttribute('aria-label') || '',
      el.getAttribute('inputmode') || '',
    ]
      .join(' ')
      .toLowerCase();
  }

  function isTotpCandidate(el) {
    const type = (el.type || 'text').toLowerCase();
    if (!['text', 'tel', 'number', 'password'].includes(type)) return false;
    const ac = (el.autocomplete || '').toLowerCase();
    if (ac === 'one-time-code') return true;
    const h = fieldHints(el);
    return /\b(totp|otp|2fa|mfa|two.?factor|auth.?code|verification.?code|security.?code|passcode|token)\b/.test(h);
  }

  function isUsernameCandidate(el) {
    const type = (el.type || 'text').toLowerCase();
    if (!['email', 'text', 'tel', ''].includes(type)) return false;
    if (isTotpCandidate(el)) return false;
    const h = fieldHints(el);
    if (/\b(search|query|filter|coupon|promo|zip|postal|city|country|address|card|cc-|cvv|cvc)\b/.test(h)) {
      return false;
    }
    if (type === 'email') return true;
    return /\b(user|username|login|email|e-mail|account|identifier|handle|member|signin|sign-in|userid|uid)\b/.test(h);
  }

  function isNewPasswordField(el) {
    if (!el) return false;
    const ac = (el.autocomplete || '').toLowerCase();
    if (ac === 'new-password') return true;
    const h = fieldHints(el);
    return /\b(new.?pass|confirm|repeat|retype|re-enter|signup|sign.?up|register|create.?pass)\b/.test(h);
  }

  function detectSplitOtpGroup(inputs) {
    const singles = inputs.filter((el) => {
      const ml = el.maxLength;
      return (ml === 1) && ['text', 'tel', 'number', 'password'].includes((el.type || 'text').toLowerCase());
    });
    if (singles.length >= 6 && singles.length <= 8) {
      // Check they share a close parent container
      const firstParent = singles[0].parentElement?.parentElement || singles[0].parentElement;
      const group = singles.filter((el) => firstParent && firstParent.contains(el));
      if (group.length >= 6) return group;
    }
    return [];
  }

  function queryCustom(selector) {
    if (!selector) return null;
    try {
      const el = document.querySelector(selector);
      return el && isVisibleInput(el) ? el : null;
    } catch {
      return null;
    }
  }

  // Whether a lone email/username field is the first step of a sign-in, not
  // a newsletter, search, order-tracking or sign-up box on some home page.
  const LOGIN_CONTEXT = /\b(sign\s*in|log\s*in|login|log\s*on|sign\s*on|password|continue with|forgot|keep me signed|remember me|authenticat)/i;
  const NOT_LOGIN_CONTEXT = /\b(newsletter|subscribe|sign up for|join our|mailing list|latest (news|deals|offers)|exclusive (deals|offers)|promo|coupon|track (your )?order|gift card|search)\b/i;
  function looksLikeLoginStep(el) {
    if ((el.autocomplete || '').toLowerCase() === 'username') return true;
    let scope = el.closest('form, [role="dialog"], dialog');
    if (!scope) {
      scope = el.parentElement;
      for (let i = 0; i < 4 && scope?.parentElement && (scope.innerText || '').length < 400; i++) scope = scope.parentElement;
    }
    const text = ((scope?.innerText || '') + ' ' + fieldHints(el)).slice(0, 3000);
    const where = (location.pathname + ' ' + document.title).toLowerCase();
    const loginish = LOGIN_CONTEXT.test(text) || /log.?in|sign.?in|auth|sso|account/.test(where);
    return loginish && !(NOT_LOGIN_CONTEXT.test(text) && !/password/i.test(text));
  }

  function detectFields() {
    const inputs = collectInputs().filter(isVisibleInput);
    const custom = pageCtx.customMapping || {};

    let user = queryCustom(custom.user);
    let password = queryCustom(custom.password);
    let totp = queryCustom(custom.totp);
    let confirmPassword = null;

    const pwInputs = inputs.filter((el) => (el.type || '').toLowerCase() === 'password');
    if (!password && pwInputs.length) {
      password = pwInputs[0];
      if (pwInputs.length >= 2) {
        const sameForm = pwInputs.filter((p) => p.form === password.form);
        if (sameForm.length >= 2) {
          // If 3 password fields (current, new, confirm), prefer new + confirm for generator
          if (sameForm.length >= 3) {
            password = sameForm[1];
            confirmPassword = sameForm[2];
          } else {
            confirmPassword = sameForm[1];
          }
        }
      }
    }

    if (!user) {
      const scope = password?.closest('form') || document;
      const scopedInputs = inputs.filter((el) => scope.contains(el) && el !== password && el !== confirmPassword);
      const userMatches = scopedInputs.filter(isUsernameCandidate);
      if (password) {
        // Pick the last username-like input appearing before the password field
        for (const c of userMatches) {
          if (c.compareDocumentPosition(password) & Node.DOCUMENT_POSITION_FOLLOWING) user = c;
        }
        if (!user) {
          const generic = scopedInputs.filter(
            (el) => ['text', 'email', 'tel'].includes((el.type || 'text').toLowerCase()) && !isTotpCandidate(el)
          );
          for (const c of generic) {
            if (c.compareDocumentPosition(password) & Node.DOCUMENT_POSITION_FOLLOWING) user = c;
          }
        }
      } else if (userMatches.length) {
        // Multi-step login (step 1: username/email only, no password field yet),
        // never a newsletter, search or sign-up box.
        user = userMatches.find(looksLikeLoginStep) || null;
      }
    }

    const otpGroup = detectSplitOtpGroup(inputs);
    if (!totp) {
      totp = inputs.find((el) => el !== user && el !== password && isTotpCandidate(el)) || otpGroup[0] || null;
    }

    detected = { user, password, confirmPassword, totp, otpGroup };
    return detected;
  }

  function makeSelector(el) {
    if (!el) return '';
    if (el.id) return `#${CSS.escape(el.id)}`;
    if (el.name) return `${el.tagName.toLowerCase()}[name="${CSS.escape(el.name)}"]`;
    const parts = [];
    let cur = el;
    while (cur && cur.nodeType === 1 && parts.length < 4) {
      let seg = cur.tagName.toLowerCase();
      const parent = cur.parentElement;
      if (parent) {
        const siblings = Array.from(parent.children).filter((c) => c.tagName === cur.tagName);
        if (siblings.length > 1) {
          seg += `:nth-of-type(${siblings.indexOf(cur) + 1})`;
        }
      }
      parts.unshift(seg);
      cur = parent;
    }
    return parts.join(' > ');
  }

  // ---- Isolated Closed Shadow DOM Overlay ----

  let hostEl = null;
  let shadow = null;
  let iconsLayer = null;
  let popupLayer = null;
  let bannerLayer = null;
  let toastLayer = null;
  let pickerLayer = null;

  const OVERLAY_CSS = `
    :host { all: initial; }
    * { box-sizing: border-box; font-family: -apple-system, BlinkMacSystemFont, "SF Pro Text", "Inter", system-ui, sans-serif; }
    .icon-btn {
      position: fixed;
      z-index: 2147483640;
      width: 22px;
      height: 22px;
      border-radius: 6px;
      border: 1px solid rgba(10, 132, 255, 0.35);
      background: rgba(28, 28, 32, 0.88);
      backdrop-filter: blur(10px);
      display: flex;
      align-items: center;
      justify-content: center;
      cursor: pointer;
      padding: 0;
      box-shadow: 0 2px 6px rgba(0,0,0,0.28);
      transition: transform 0.1s ease, background 0.12s ease;
    }
    .icon-btn:hover { transform: scale(1.08); background: #0a84ff; border-color: #0a84ff; }
    .icon-btn svg { width: 13px; height: 13px; fill: #f5f5f7; pointer-events: none; }
    .icon-btn.gen { border-color: rgba(48, 209, 88, 0.45); }
    .icon-btn.gen:hover { background: #30d158; border-color: #30d158; }
    .icon-btn.totp { border-color: rgba(255, 159, 10, 0.45); }
    .icon-btn.totp:hover { background: #ff9f0a; border-color: #ff9f0a; }
    .glass {
      background: rgba(28, 28, 32, 0.94);
      backdrop-filter: blur(20px) saturate(180%);
      border: 1px solid rgba(255, 255, 255, 0.14);
      border-radius: 12px;
      color: #f5f5f7;
      box-shadow: 0 12px 32px rgba(0, 0, 0, 0.48);
      font-size: 13px;
      line-height: 1.35;
    }
    @media (prefers-color-scheme: light) {
      .glass {
        background: rgba(250, 250, 252, 0.96);
        border-color: rgba(0, 0, 0, 0.12);
        color: #1d1d1f;
        box-shadow: 0 10px 28px rgba(0, 0, 0, 0.18);
      }
      .muted { color: rgba(0, 0, 0, 0.55) !important; }
      .item:hover, .item.active { background: rgba(0, 122, 255, 0.14) !important; }
      .sep { background: rgba(0, 0, 0, 0.09) !important; }
      .btn-sec { background: rgba(0, 0, 0, 0.06) !important; color: #1d1d1f !important; }
      .select { background: rgba(0, 0, 0, 0.05) !important; color: #1d1d1f !important; border-color: rgba(0,0,0,0.14) !important; }
      .input { background: rgba(0, 0, 0, 0.05) !important; border-color: rgba(0,0,0,0.14) !important; }
      .select { color-scheme: light !important; }
      .select option { background: #ffffff !important; color: #1d1d1f !important; }
      .mono-box { background: rgba(0, 0, 0, 0.05) !important; }
    }
    .dropdown {
      position: fixed;
      z-index: 2147483645;
      min-width: 260px;
      max-width: 340px;
      padding: 6px;
    }
    .dd-hdr {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 4px 8px 6px;
      font-size: 11px;
      font-weight: 600;
      letter-spacing: 0.03em;
      text-transform: uppercase;
      color: rgba(255, 255, 255, 0.55);
    }
    .item {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 8px;
      padding: 7px 9px;
      border-radius: 8px;
      cursor: pointer;
    }
    .item:hover, .item.active { background: rgba(10, 132, 255, 0.28); }
    .item-meta { min-width: 0; flex: 1; }
    .item-title { font-weight: 600; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
    .item-sub { font-size: 11.5px; color: rgba(255, 255, 255, 0.6); white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
    .badge {
      font-size: 10px;
      font-weight: 700;
      padding: 2px 6px;
      border-radius: 999px;
      background: rgba(10, 132, 255, 0.22);
      color: #64d2ff;
      flex-shrink: 0;
    }
    .sep { height: 1px; background: rgba(255, 255, 255, 0.1); margin: 5px 4px; }
    .muted { color: rgba(255, 255, 255, 0.6); font-size: 12px; }
    .row { display: flex; align-items: center; gap: 6px; }
    .btn {
      border: 0;
      border-radius: 8px;
      padding: 6px 11px;
      font-size: 12px;
      font-weight: 600;
      cursor: pointer;
    }
    .btn-pri { background: #0a84ff; color: #fff; }
    .btn-pri:hover { background: #2693ff; }
    .btn-sec { background: rgba(255, 255, 255, 0.1); color: #f5f5f7; }
    .btn-sec:hover { background: rgba(255, 255, 255, 0.18); }
    .mono-box {
      font-family: "SF Mono", "JetBrains Mono", ui-monospace, monospace;
      font-size: 12.5px;
      padding: 8px 10px;
      border-radius: 8px;
      background: rgba(255, 255, 255, 0.08);
      word-break: break-all;
      margin: 6px 0 8px;
      user-select: all;
    }
    .banner {
      position: fixed;
      top: 16px;
      right: 16px;
      z-index: 2147483647;
      width: 340px;
      padding: 14px;
    }
    .banner-title { font-weight: 700; font-size: 13.5px; margin-bottom: 4px; display: flex; align-items: center; justify-content: space-between; }
    .select {
      width: 100%;
      margin: 8px 0;
      padding: 6px 8px;
      border-radius: 8px;
      border: 1px solid rgba(255, 255, 255, 0.16);
      background: rgba(255, 255, 255, 0.08);
      color: #f5f5f7;
      font-size: 12px;
    }
    .lbl { display: block; font-size: 11px; font-weight: 600; margin: 8px 0 3px; opacity: 0.7; }
    .input {
      box-sizing: border-box;
      width: 100%;
      padding: 6px 8px;
      border-radius: 8px;
      border: 1px solid rgba(255, 255, 255, 0.16);
      background: rgba(255, 255, 255, 0.08);
      color: inherit;
      font: inherit;
      font-size: 12.5px;
      outline: none;
    }
    .input:focus { border-color: #0a84ff; }
    .input.mono { font-family: "SF Mono", "JetBrains Mono", ui-monospace, monospace; }
    .banner .select { margin: 0; }
    /* The open list is drawn by the browser: give options solid colors that
       match the theme, or they get light text on a white popup. */
    .select { color-scheme: dark; }
    .select option { background: #2c2c2e; color: #f5f5f7; }
    .btn:disabled { opacity: 0.5; cursor: default; }
    .toast {
      position: fixed;
      bottom: 20px;
      right: 20px;
      z-index: 2147483647;
      padding: 9px 14px;
      font-size: 12.5px;
      font-weight: 500;
    }
    .picker-hud {
      position: fixed;
      top: 16px;
      left: 50%;
      transform: translateX(-50%);
      z-index: 2147483647;
      padding: 10px 16px;
      display: flex;
      align-items: center;
      gap: 10px;
    }
    .picker-box {
      position: fixed;
      z-index: 2147483644;
      pointer-events: none;
      border: 2px solid #0a84ff;
      background: rgba(10, 132, 255, 0.14);
      border-radius: 6px;
    }
  `;

  function ensureOverlay() {
    if (shadow) return;
    hostEl = document.createElement('div');
    hostEl.setAttribute('data-latch-ui', '1');
    hostEl.style.cssText = 'position:fixed;inset:0;pointer-events:none;z-index:2147483640;';
    shadow = hostEl.attachShadow({ mode: 'closed' });
    const style = document.createElement('style');
    style.textContent = OVERLAY_CSS;
    shadow.appendChild(style);
    iconsLayer = document.createElement('div');
    popupLayer = document.createElement('div');
    bannerLayer = document.createElement('div');
    toastLayer = document.createElement('div');
    pickerLayer = document.createElement('div');
    for (const l of [iconsLayer, popupLayer, bannerLayer, toastLayer, pickerLayer]) {
      l.style.pointerEvents = 'auto';
      shadow.appendChild(l);
    }
    (document.body || document.documentElement).appendChild(hostEl);
  }

  let toastTimer = null;
  function showToast(message) {
    if (!isTopFrame) return;
    ensureOverlay();
    toastLayer.innerHTML = '';
    const el = document.createElement('div');
    el.className = 'glass toast';
    el.textContent = message;
    toastLayer.appendChild(el);
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => {
      toastLayer.innerHTML = '';
    }, 2800);
  }

  function closePopups() {
    if (popupLayer) popupLayer.innerHTML = '';
  }

  // ---- Inline Latch Field Icons ----

  const SVG_LOCK = '<svg viewBox="0 0 24 24"><path d="M12 2a5 5 0 0 0-5 5v3H6a2 2 0 0 0-2 2v8a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-8a2 2 0 0 0-2-2h-1V7a5 5 0 0 0-5-5zm-3 5a3 3 0 1 1 6 0v3H9V7zm3 6.5a1.5 1.5 0 0 1 .75 2.8V18h-1.5v-1.7A1.5 1.5 0 0 1 12 13.5z"/></svg>';
  const SVG_KEY = '<svg viewBox="0 0 24 24"><path d="M7 14a5 5 0 1 1 4.58-7H22v4h-2v3h-3v-3h-5.42A5 5 0 0 1 7 14zm0-7a2 2 0 1 0 0 4 2 2 0 0 0 0-4z"/></svg>';
  const SVG_CLOCK = '<svg viewBox="0 0 24 24"><path d="M12 2a10 10 0 1 0 10 10A10 10 0 0 0 12 2zm1 10.4 3.3 1.9-.8 1.4L11 13V7h2z"/></svg>';

  const attachedIcons = [];
  let iconsSignature = null;

  function renderFieldIcons() {
    if (!pageCtx.settings.showFieldIcons || pageCtx.ignored) {
      if (iconsLayer) iconsLayer.innerHTML = '';
      attachedIcons.length = 0;
      iconsSignature = null;
      return;
    }
    ensureOverlay();

    const specs = [];
    if (detected.user) specs.push({ el: detected.user, kind: 'login', title: 'Latch: Fill login', svg: SVG_LOCK });
    if (detected.password) {
      if (isNewPasswordField(detected.password) && pageCtx.settings.showGeneratorIcon) {
        specs.push({ el: detected.password, kind: 'gen', title: 'Latch: Generate strong password', svg: SVG_KEY });
      } else {
        specs.push({ el: detected.password, kind: 'login', title: 'Latch: Fill login', svg: SVG_LOCK });
      }
    }
    if (detected.totp && pageCtx.settings.showTotpIcon) {
      specs.push({ el: detected.totp, kind: 'totp', title: 'Latch: Fill 2FA code', svg: SVG_CLOCK });
    }

    // Skip the rebuild if the same fields already have the same icons; otherwise
    // background polls and SPA mutations make the icons blink.
    const same =
      iconsSignature &&
      iconsSignature.length === specs.length &&
      specs.every((sp, i) => iconsSignature[i].el === sp.el && iconsSignature[i].kind === sp.kind);
    if (same) {
      positionIcons();
      return;
    }
    iconsSignature = specs.map((sp) => ({ el: sp.el, kind: sp.kind }));
    iconsLayer.innerHTML = '';
    attachedIcons.length = 0;

    for (const sp of specs) {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'icon-btn' + (sp.kind === 'gen' ? ' gen' : sp.kind === 'totp' ? ' totp' : '');
      btn.title = sp.title;
      btn.innerHTML = sp.svg;
      btn.addEventListener('mousedown', (ev) => ev.preventDefault());
      btn.addEventListener('click', (ev) => {
        ev.preventDefault();
        ev.stopPropagation();
        if (sp.kind === 'gen') {
          openGeneratorPopover(sp.el);
        } else {
          openCredentialDropdown(sp.el, sp.kind);
        }
      });
      iconsLayer.appendChild(btn);
      attachedIcons.push({ el: sp.el, btn });
    }
    positionIcons();
  }

  function positionIcons() {
    for (const item of attachedIcons) {
      if (!document.contains(item.el) || !isVisibleInput(item.el)) {
        item.btn.style.display = 'none';
        continue;
      }
      const r = item.el.getBoundingClientRect();
      if (r.bottom < 0 || r.top > window.innerHeight || r.right < 0 || r.left > window.innerWidth) {
        item.btn.style.display = 'none';
        continue;
      }
      item.btn.style.display = 'flex';
      item.btn.style.left = `${Math.round(r.right - 28)}px`;
      item.btn.style.top = `${Math.round(r.top + (r.height - 22) / 2)}px`;
    }
  }

  // ---- Inline Credential Dropdown ----

  let unlockInFlight = false;

  async function fillSingleEntry(entry, kind, anchorEl) {
    if (kind === 'totp') {
      let code = entry.totp;
      if (!code && entry.uuid) {
        const t = await sendBg({ type: 'get-totp', uuid: entry.uuid });
        if (t?.ok && t.data?.totp) code = t.data.totp;
      }
      if (code) {
        fillTotp(code, anchorEl);
        showToast('Filled 2FA code.');
      } else {
        showToast('No 2FA code for this entry.');
      }
    } else {
      fillCredentials(entry.login, entry.password, 'both', wantsSubmit(entry));
      showToast(`Filled ${entry.name || entry.login || 'login'}.`);
    }
  }

  async function surfaceLatchAndAutofill(anchorEl, kind) {
    closePopups();
    unlockInFlight = true;
    showToast('Unlock Latch to autofill…');
    try {
      const resp = await sendBg({ type: 'unlock-and-get-logins', url: location.href });
      if (!resp?.ok || !resp.data?.unlocked) return;
      pageCtx.locked = false;
      pageCtx.connected = true;
      pageCtx.entries = resp.data.entries || [];
      detectFields();
      renderFieldIcons();
      if (pageCtx.entries.length === 1) {
        autoFilledOnce = true;
        await fillSingleEntry(pageCtx.entries[0], kind, anchorEl);
      } else if (pageCtx.entries.length > 1) {
        await openCredentialDropdown(anchorEl, kind, true);
      } else {
        showToast(`Unlocked — no saved logins for ${HOST_NAME}.`);
      }
    } finally {
      unlockInFlight = false;
    }
  }

  async function openCredentialDropdown(anchorEl, kind, skipRefresh = false) {
    ensureOverlay();
    closePopups();
    // Refresh fresh logins before showing
    if (!skipRefresh) {
      const ctxResp = await sendBg({ type: 'get-page-context', url: location.href });
      if (ctxResp?.ok && ctxResp.data) pageCtx = { ...pageCtx, ...ctxResp.data };
    }

    if (pageCtx.locked) {
      await surfaceLatchAndAutofill(anchorEl, kind);
      return;
    }

    const r = anchorEl.getBoundingClientRect();
    const box = document.createElement('div');
    box.className = 'glass dropdown';
    box.style.left = `${Math.max(8, Math.min(window.innerWidth - 310, Math.round(r.left)))}px`;
    box.style.top = `${Math.min(window.innerHeight - 160, Math.round(r.bottom + 6))}px`;

    const hdr = document.createElement('div');
    hdr.className = 'dd-hdr';
    hdr.innerHTML = `<span>Latch · ${kind === 'totp' ? '2FA Codes' : 'Logins'}</span>`;
    box.appendChild(hdr);

    if (!pageCtx.connected && !pageCtx.locked) {
      const m = document.createElement('div');
      m.className = 'muted';
      m.style.padding = '6px 8px';
      m.textContent = 'Latch is not connected. Open Latch desktop app and pair this browser.';
      box.appendChild(m);
    } else if (!pageCtx.entries.length) {
      const m = document.createElement('div');
      m.className = 'muted';
      m.style.padding = '6px 8px';
      m.textContent = `No saved logins for ${HOST_NAME}.`;
      box.appendChild(m);
    } else {
      let activeIdx = 0;
      const rows = [];
      const selectEntry = async (entry) => {
        closePopups();
        if (kind === 'totp') {
          let code = entry.totp;
          if (!code && entry.uuid) {
            const t = await sendBg({ type: 'get-totp', uuid: entry.uuid });
            if (t?.ok && t.data?.totp) code = t.data.totp;
          }
          if (code) fillTotp(code, anchorEl);
          else showToast('No 2FA code for this entry.');
        } else {
          fillCredentials(entry.login, entry.password, 'both', wantsSubmit(entry));
        }
      };

      pageCtx.entries.forEach((entry, idx) => {
        const item = document.createElement('div');
        item.className = 'item' + (idx === 0 ? ' active' : '');
        const meta = document.createElement('div');
        meta.className = 'item-meta';
        const t = document.createElement('div');
        t.className = 'item-title';
        t.textContent = entry.name || 'Untitled';
        const u = document.createElement('div');
        u.className = 'item-sub';
        u.textContent = entry.login || entry.uuid || '';
        meta.appendChild(t);
        meta.appendChild(u);
        item.appendChild(meta);
        if (entry.totp) {
          const b = document.createElement('span');
          b.className = 'badge';
          b.textContent = kind === 'totp' ? entry.totp : '2FA';
          item.appendChild(b);
        }
        item.addEventListener('mouseenter', () => {
          rows.forEach((x) => x.classList.remove('active'));
          item.classList.add('active');
          activeIdx = idx;
        });
        item.addEventListener('mousedown', (ev) => ev.preventDefault());
        item.addEventListener('click', () => selectEntry(entry));
        box.appendChild(item);
        rows.push(item);
      });

      const onKey = (ev) => {
        if (!popupLayer.contains(box)) {
          window.removeEventListener('keydown', onKey, true);
          return;
        }
        if (ev.key === 'Escape') {
          closePopups();
          window.removeEventListener('keydown', onKey, true);
          ev.preventDefault();
        } else if (ev.key === 'ArrowDown') {
          activeIdx = (activeIdx + 1) % rows.length;
          rows.forEach((x, i) => x.classList.toggle('active', i === activeIdx));
          ev.preventDefault();
        } else if (ev.key === 'ArrowUp') {
          activeIdx = (activeIdx - 1 + rows.length) % rows.length;
          rows.forEach((x, i) => x.classList.toggle('active', i === activeIdx));
          ev.preventDefault();
        } else if (ev.key === 'Enter') {
          selectEntry(pageCtx.entries[activeIdx]);
          window.removeEventListener('keydown', onKey, true);
          ev.preventDefault();
        }
      };
      window.addEventListener('keydown', onKey, true);
    }

    const sep = document.createElement('div');
    sep.className = 'sep';
    box.appendChild(sep);

    const footer = document.createElement('div');
    footer.className = 'row';
    footer.style.justifyContent = 'space-between';
    footer.style.padding = '2px 4px';
    const genBtn = document.createElement('button');
    genBtn.className = 'btn btn-sec';
    genBtn.textContent = 'Generate Password';
    genBtn.addEventListener('click', () => openGeneratorPopover(detected.password || anchorEl));
    const closeBtn = document.createElement('button');
    closeBtn.className = 'btn btn-sec';
    closeBtn.textContent = 'Close';
    closeBtn.addEventListener('click', closePopups);
    footer.appendChild(genBtn);
    footer.appendChild(closeBtn);
    box.appendChild(footer);

    popupLayer.appendChild(box);
  }

  // ---- Inline Password Generator Popover ----

  async function openGeneratorPopover(anchorEl) {
    ensureOverlay();
    closePopups();
    const target = anchorEl || detected.password || document.activeElement;
    const r = target?.getBoundingClientRect?.() || { left: window.innerWidth - 340, bottom: 80 };

    const box = document.createElement('div');
    box.className = 'glass dropdown';
    box.style.width = '310px';
    box.style.left = `${Math.max(8, Math.min(window.innerWidth - 324, Math.round(r.left)))}px`;
    box.style.top = `${Math.min(window.innerHeight - 170, Math.round(r.bottom + 6))}px`;
    box.style.padding = '12px';

    box.innerHTML = `
      <div class="dd-hdr" style="padding:0 0 4px;"><span>Latch Password Generator</span></div>
      <div class="mono-box" id="pw">Generating…</div>
      <div class="row" style="justify-content:flex-end;">
        <button class="btn btn-sec" id="regen">Regenerate</button>
        <button class="btn btn-sec" id="copy">Copy</button>
        <button class="btn btn-pri" id="fill">Fill</button>
      </div>
    `;

    const pwEl = box.querySelector('#pw');
    let currentPw = '';

    const loadPw = async () => {
      pwEl.textContent = 'Generating…';
      const resp = await sendBg({ type: 'generate-password' });
      if (resp?.ok && resp.data?.password) {
        currentPw = resp.data.password;
        pwEl.textContent = currentPw;
      } else {
        pwEl.textContent = resp?.error || 'Could not reach Latch.';
      }
    };

    box.querySelector('#regen').addEventListener('click', loadPw);
    box.querySelector('#copy').addEventListener('click', async () => {
      if (!currentPw) return;
      await navigator.clipboard.writeText(currentPw).catch(() => {});
      showToast('Generated password copied.');
    });
    box.querySelector('#fill').addEventListener('click', () => {
      if (!currentPw) return;
      // The field the generator was opened on wins: a page can hold several
      // password forms (change password, add user, ...).
      const isPw = (el) => el?.tagName === 'INPUT' && (el.type || '').toLowerCase() === 'password';
      const pwTarget = isPw(target) ? target : detected.password || (target?.tagName === 'INPUT' ? target : null);
      if (pwTarget) setNativeValue(pwTarget, currentPw);
      const confirm = detected.confirmPassword && detected.confirmPassword.form === pwTarget?.form
        ? detected.confirmPassword
        : pwTarget?.form
          ? Array.from(pwTarget.form.querySelectorAll('input[type="password"]')).find((el) => el !== pwTarget && isNewPasswordField(el))
          : null;
      if (confirm) setNativeValue(confirm, currentPw);
      closePopups();
      lastGenerated = { el: pwTarget, password: currentPw };
      offerSaveGenerated(pwTarget, currentPw);
    });

    popupLayer.appendChild(box);
    await loadPw();
  }

  // ---- Interactive "Choose Custom Login Fields" Picker ----

  let pickerActive = false;
  function startFieldPicker() {
    if (pickerActive) return;
    pickerActive = true;
    ensureOverlay();
    closePopups();

    const steps = [
      { key: 'user', label: 'Click the Username / Email field' },
      { key: 'password', label: 'Click the Password field' },
      { key: 'totp', label: 'Click the 2FA / TOTP field (optional)' },
    ];
    let stepIdx = 0;
    const chosen = {};

    const hud = document.createElement('div');
    hud.className = 'glass picker-hud';
    const labelEl = document.createElement('span');
    const skipBtn = document.createElement('button');
    skipBtn.className = 'btn btn-sec';
    skipBtn.textContent = 'Skip';
    const cancelBtn = document.createElement('button');
    cancelBtn.className = 'btn btn-sec';
    cancelBtn.textContent = 'Cancel';
    hud.appendChild(labelEl);
    hud.appendChild(skipBtn);
    hud.appendChild(cancelBtn);

    const hl = document.createElement('div');
    hl.className = 'picker-box';
    hl.style.display = 'none';

    pickerLayer.innerHTML = '';
    pickerLayer.appendChild(hl);
    pickerLayer.appendChild(hud);

    const updateHud = () => {
      labelEl.textContent = `Latch Field Picker (${stepIdx + 1}/${steps.length}): ${steps[stepIdx].label}`;
    };
    updateHud();

    const cleanup = () => {
      pickerActive = false;
      pickerLayer.innerHTML = '';
      window.removeEventListener('mousemove', onMove, true);
      window.removeEventListener('click', onClick, true);
      window.removeEventListener('keydown', onKey, true);
    };

    const finish = async () => {
      cleanup();
      await sendBg({ type: 'set-custom-fields', host: HOST_NAME, mapping: chosen });
      pageCtx.customMapping = chosen;
      detectFields();
      renderFieldIcons();
      showToast(`Saved custom login fields for ${HOST_NAME}.`);
    };

    const advance = () => {
      stepIdx++;
      if (stepIdx >= steps.length) finish();
      else updateHud();
    };

    skipBtn.addEventListener('click', (ev) => {
      ev.stopPropagation();
      advance();
    });
    cancelBtn.addEventListener('click', (ev) => {
      ev.stopPropagation();
      cleanup();
    });

    const onMove = (ev) => {
      const el = ev.composedPath?.()[0] || ev.target;
      if (el && el.tagName === 'INPUT') {
        const r = el.getBoundingClientRect();
        hl.style.display = 'block';
        hl.style.left = `${r.left - 2}px`;
        hl.style.top = `${r.top - 2}px`;
        hl.style.width = `${r.width + 4}px`;
        hl.style.height = `${r.height + 4}px`;
      } else {
        hl.style.display = 'none';
      }
    };

    const onClick = (ev) => {
      if (hostEl && ev.composedPath?.().includes(hostEl)) return;
      const el = ev.composedPath?.()[0] || ev.target;
      if (!el || el.tagName !== 'INPUT') return;
      ev.preventDefault();
      ev.stopPropagation();
      chosen[steps[stepIdx].key] = makeSelector(el);
      advance();
    };

    const onKey = (ev) => {
      if (ev.key === 'Escape') {
        ev.preventDefault();
        cleanup();
      }
    };

    window.addEventListener('mousemove', onMove, true);
    window.addEventListener('click', onClick, true);
    window.addEventListener('keydown', onKey, true);
  }

  // ---- Save / Update Credentials Banner ----

  let lastGenerated = null; // { el, password } — the last password the generator filled

  const GENERIC_HOST_LABELS = new Set([
    'www', 'web', 'login', 'signin', 'auth', 'account', 'accounts', 'app', 'apps', 'my', 'secure', 'id', 'sso', 'portal', 'm',
  ]);

  // A name for the new entry: the site's own name if it declares one, else the
  // first meaningful host label ("avistream.example.org" → "Avistream").
  function guessTitle() {
    const meta = document.querySelector('meta[property="og:site_name"], meta[name="application-name"], meta[name="apple-mobile-web-app-title"]');
    const declared = meta?.content?.trim();
    if (declared && declared.length <= 40) return declared;
    const labels = HOST_NAME.split('.').filter(Boolean);
    if (/^[\d.]+$/.test(HOST_NAME) || labels.length < 2) return HOST_NAME;
    const pick = labels.slice(0, -1).find((l) => !GENERIC_HOST_LABELS.has(l)) || labels[0];
    return pick.charAt(0).toUpperCase() + pick.slice(1);
  }

  // The URL to store: the site root, or the app's folder when it lives under a
  // path on a shared host (host/matinee/login → host/matinee/).
  function guessSaveUrl() {
    const segs = location.pathname.split('/').filter(Boolean);
    const generic = /^(login|signin|sign-in|signup|sign-up|register|account|accounts|settings|user|users|auth|profile|password|reset|index\.\w+)$/i;
    if (segs.length >= 2 && !generic.test(segs[0])) return `${location.origin}/${segs[0]}/`;
    return `${location.origin}/`;
  }

  // Usernames the page shows: a filled username field anywhere (hidden ones too,
  // which password managers rely on), the last one typed, and "Signed in as X".
  function pageLoginCandidates() {
    const out = [];
    const add = (v) => {
      v = (v || '').trim();
      if (v && v.length <= 120 && !out.includes(v)) out.push(v);
    };
    add(detected.user?.value);
    for (const el of document.querySelectorAll('input[autocomplete~="username"], input[autocomplete~="email"]')) add(el.value);
    add(lastTypedUsername);
    const text = (document.body?.innerText || '').slice(0, 20000);
    const m = text.match(/\b(?:signed|logged)\s+in\s+as[:\s]+([^\s,·|()]+)/i);
    if (m) add(m[1]);
    return out;
  }

  // A password field whose form has no other text input is a change-password form.
  function isChangePasswordForm(el) {
    const scope = el?.form || el?.closest?.('form');
    if (!scope) return false;
    return !Array.from(scope.querySelectorAll('input')).some((i) => {
      const t = (i.type || 'text').toLowerCase();
      return ['text', 'email', 'tel'].includes(t) && isVisibleInput(i) && !isTotpCandidate(i);
    });
  }

  async function offerSaveGenerated(field, password) {
    const resp = await sendBg({
      type: 'record-generated-login',
      url: location.href,
      login: (field?.form ? detectedUserIn(field.form) : '') || '',
      password,
      title: guessTitle(),
      saveUrl: guessSaveUrl(),
      loginCandidates: pageLoginCandidates(),
      changePassword: isChangePasswordForm(field),
    });
    if (!resp?.ok) showToast('Filled generated password — copy it somewhere, Latch couldn’t offer to save it.');
    else if (resp.data?.payload) showSaveBanner(resp.data.payload);
  }

  function detectedUserIn(form) {
    const u = detected.user;
    if (u && form.contains(u) && u.value.trim()) return u.value.trim();
    const c = Array.from(form.querySelectorAll('input')).find(
      (i) => isVisibleInput(i) && isUsernameCandidate(i) && i.value.trim()
    );
    return c ? c.value.trim() : '';
  }

  function flattenGroups(groups, prefix = '', out = []) {
    for (const g of groups || []) {
      const label = prefix ? `${prefix} / ${g.name}` : g.name;
      out.push({ uuid: g.uuid, label });
      if (g.children?.length) flattenGroups(g.children, label, out);
    }
    return out;
  }

  let bannerKey = '';

  // One form for every save: a login just submitted, or a password the generator
  // filled. Title, username and URL come pre-guessed and stay editable; when the
  // site already has entries, "Save as" picks a new entry or which one to update.
  function showSaveBanner(payload) {
    if (!isTopFrame || !payload) return;
    const key = `${payload.host}\n${payload.password}`;
    if (bannerKey === key && bannerLayer?.firstChild) return; // already up; keep what's typed
    ensureOverlay();
    bannerLayer.innerHTML = '';
    bannerKey = key;

    const esc = (v) => String(v ?? '').replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]);
    const existing = payload.existing || (payload.existingUuid ? [{ uuid: payload.existingUuid, name: payload.existingTitle, login: payload.login }] : []);
    const flat = flattenGroups(payload.groups || []);
    const candidates = payload.loginCandidates || [];

    const card = document.createElement('div');
    card.className = 'glass banner';
    card.innerHTML = `
      <div class="banner-title">
        <span id="heading"></span>
        <button class="btn btn-sec" id="close" style="padding:2px 7px;" title="Not now">✕</button>
      </div>
      <div class="muted" id="sub"></div>
      ${existing.length ? `
        <label class="lbl">Save as</label>
        <select class="select" id="target">
          <option value="">New entry</option>
          ${existing.map((e) => `<option value="${esc(e.uuid)}">Update “${esc(e.name || payload.host)}”${e.login ? ` (${esc(e.login)})` : ''}</option>`).join('')}
        </select>` : ''}
      <label class="lbl">Title</label>
      <input class="input" id="title" spellcheck="false">
      <label class="lbl">Username</label>
      <input class="input" id="login" spellcheck="false" autocomplete="off" list="latch-logins" placeholder="(none)">
      <datalist id="latch-logins">${candidates.map((c) => `<option value="${esc(c)}"></option>`).join('')}</datalist>
      <label class="lbl">Password</label>
      <div class="row">
        <input class="input mono" id="pw" type="password" readonly style="flex:1;">
        <button class="btn btn-sec" id="reveal" title="Show password">Show</button>
      </div>
      <label class="lbl">Website</label>
      <input class="input" id="url" spellcheck="false">
      ${flat.length ? `<div id="grp-wrap"><label class="lbl">Group</label>
        <select class="select" id="grp">${flat.map((g) => `<option value="${esc(g.uuid)}">${esc(g.label)}</option>`).join('')}</select></div>` : ''}
      <div class="row" style="margin-top:10px;justify-content:flex-end;">
        ${payload.generated ? '' : '<button class="btn btn-sec" id="never" title="Never offer to save logins on this site">Never</button>'}
        <button class="btn btn-sec" id="later">Not now</button>
        <button class="btn btn-pri" id="save">Save</button>
      </div>
    `;

    const $ = (sel) => card.querySelector(sel);
    const titleEl = $('#title');
    const loginEl = $('#login');
    const urlEl = $('#url');
    const targetEl = $('#target');
    const grpWrap = $('#grp-wrap');
    $('#pw').value = payload.password;
    $('#sub').textContent = payload.generated
      ? 'Latch made this password and filled it in. Save it now so it isn’t lost.'
      : payload.host;

    const newTitle = payload.title || payload.host;
    const newLogin = payload.login || candidates[0] || '';
    const newUrl = payload.saveUrl || payload.url;
    let edited = {};
    for (const [el, k] of [[titleEl, 'title'], [loginEl, 'login'], [urlEl, 'url']]) {
      el.addEventListener('input', () => { edited[k] = true; });
    }

    // Switching between "new" and an existing entry swaps in that entry's details,
    // except fields the user already changed.
    const applyTarget = () => {
      const uuid = targetEl?.value || '';
      const e = existing.find((x) => x.uuid === uuid);
      $('#heading').textContent = e
        ? 'Update password in Latch?'
        : payload.generated ? 'Save generated password to Latch?' : 'Save login to Latch?';
      $('#save').textContent = e ? 'Update' : 'Save';
      if (!edited.title) titleEl.value = e ? e.name || newTitle : newTitle;
      if (!edited.login) loginEl.value = e ? e.login || newLogin : newLogin;
      if (!edited.url) urlEl.value = e ? '' : newUrl;
      urlEl.placeholder = e ? 'Keep the saved website' : '';
      if (grpWrap) grpWrap.style.display = e ? 'none' : '';
    };
    if (targetEl) {
      targetEl.value = payload.existingUuid || '';
      targetEl.addEventListener('change', applyTarget);
    }
    applyTarget();

    $('#reveal').addEventListener('click', () => {
      const pw = $('#pw');
      const show = pw.type === 'password';
      pw.type = show ? 'text' : 'password';
      $('#reveal').textContent = show ? 'Hide' : 'Show';
    });

    const close = () => {
      bannerLayer.innerHTML = '';
      bannerKey = '';
    };
    const dismiss = async () => {
      close();
      await sendBg({ type: 'dismiss-pending-save' });
    };

    $('#close').addEventListener('click', dismiss);
    $('#later').addEventListener('click', dismiss);
    $('#never')?.addEventListener('click', async () => {
      await sendBg({ type: 'set-site-pref', host: payload.host, patch: { neverSave: true } });
      await dismiss();
      showToast(`Latch won’t offer to save logins on ${payload.host}.`);
    });

    const doSave = async () => {
      const uuid = targetEl?.value || '';
      const saveBtn = $('#save');
      saveBtn.disabled = true;
      const res = await sendBg({
        type: 'set-login',
        url: urlEl.value.trim(),
        login: loginEl.value.trim(),
        password: payload.password,
        title: titleEl.value.trim(),
        uuid,
        groupUuid: !uuid ? $('#grp')?.value || '' : '',
      });
      if (res?.ok && !res.data?.error) {
        close();
        if (lastGenerated?.password === payload.password) lastGenerated = null;
        showToast(uuid ? 'Updated password in Latch.' : `Saved “${titleEl.value.trim() || payload.host}” to Latch.`);
      } else {
        saveBtn.disabled = false;
        showToast(res?.error || res?.data?.error || 'Could not save login — is Latch unlocked?');
      }
    };

    $('#save').addEventListener('click', doSave);
    card.addEventListener('keydown', (ev) => {
      if (ev.key === 'Enter' && ev.target?.tagName === 'INPUT') {
        ev.preventDefault();
        doSave();
      } else if (ev.key === 'Escape') {
        dismiss();
      }
      ev.stopPropagation(); // keep page shortcuts from eating keys typed here
    });

    bannerLayer.appendChild(card);
    if (payload.generated) titleEl.focus();
  }

  async function captureCredentials(forceShow = false) {
    detectFields();
    const userVal = detected.user?.value?.trim() || lastTypedUsername;
    let pwVal = detected.password?.value || '';
    if (!pwVal && lastGenerated?.el?.value) pwVal = lastGenerated.el.value;
    if (userVal) {
      lastTypedUsername = userVal;
      try {
        sessionStorage.setItem('__latch_last_user', userVal);
      } catch {}
    }
    if (!pwVal) {
      if (forceShow) showToast('No filled password field found on this page.');
      return;
    }
    const resp = await sendBg({
      type: 'record-submitted-login',
      url: location.href,
      login: userVal,
      password: pwVal,
      title: guessTitle(),
      saveUrl: guessSaveUrl(),
      loginCandidates: pageLoginCandidates(),
    });
    if (resp?.ok && resp.data?.prompt && resp.data.payload) {
      showSaveBanner(resp.data.payload);
    } else if (forceShow) {
      showToast('This login is already saved in Latch.');
    }
  }

  // ---- Fill Actions ----

  function fillCredentials(login, password, mode = 'both', submit = false) {
    detectFields();
    const active = document.activeElement;
    let filled = false;
    if (mode === 'user' || mode === 'both') {
      const targetUser = detected.user || (mode === 'user' && active?.tagName === 'INPUT' ? active : null);
      if (targetUser && login) {
        setNativeValue(targetUser, login);
        filled = true;
      }
    }
    if (mode === 'pass' || mode === 'both') {
      const targetPw = detected.password || (mode === 'pass' && active?.tagName === 'INPUT' ? active : null);
      if (targetPw && password) {
        setNativeValue(targetPw, password);
        filled = true;
      }
    }
    if (filled && submit && mode === 'both') {
      submitLogin(detected.password || detected.user);
    }
    return filled;
  }

  // ---- Submitting (auto-login) ----

  const SUBMIT_WORDS = /^\s*(sign\s*in|log\s*in|login|log\s*on|sign\s*on|continue|next|submit|go|enter|verify|verify\s+code|confirm|done|ok|proceed|authenticate|unlock|anmelden|connexion|iniciar sesi[oó]n|entrar)\s*(→|›|>)?\s*$/i;

  function isVisibleEl(el) {
    if (!el) return false;
    const st = getComputedStyle(el);
    if (st.display === 'none' || st.visibility === 'hidden' || parseFloat(st.opacity) === 0) return false;
    const r = el.getBoundingClientRect();
    return r.width > 4 && r.height > 4;
  }

  function buttonText(el) {
    return (el.innerText || el.value || el.getAttribute('aria-label') || el.title || '').trim();
  }

  // The button that sends the login: the form's submit button, else a nearby
  // button labelled Sign in / Log in / Next / Continue (sites without forms).
  function findSubmitButton(anchor) {
    const form = anchor?.closest('form');
    if (form) {
      const typed = [...form.querySelectorAll('button[type="submit"], input[type="submit"]')].filter(isVisibleEl);
      if (typed.length) return typed[0];
    }
    const scope = form || document;
    const all = [...scope.querySelectorAll('button, input[type="button"], [role="button"], a[href="#"], a:not([href])')]
      .filter(isVisibleEl)
      .filter((b) => SUBMIT_WORDS.test(buttonText(b)));
    if (all.length) {
      // The first one after the field, else the closest before it.
      const after = anchor ? all.find((b) => anchor.compareDocumentPosition(b) & Node.DOCUMENT_POSITION_FOLLOWING) : null;
      return after || all[all.length - 1];
    }
    if (form) {
      const plain = [...form.querySelectorAll('button:not([type])')].filter(isVisibleEl);
      if (plain.length) return plain[0];
    }
    return null;
  }

  function submitLogin(anchor) {
    noteLoginStarted();
    rescanAfterSubmit();
    const btn = findSubmitButton(anchor);
    if (btn) {
      btn.click();
      return true;
    }
    const form = anchor?.closest('form');
    if (form?.requestSubmit) {
      form.requestSubmit();
      return true;
    }
    if (anchor) {
      for (const type of ['keydown', 'keypress', 'keyup']) {
        anchor.dispatchEvent(new KeyboardEvent(type, { key: 'Enter', code: 'Enter', keyCode: 13, which: 13, bubbles: true }));
      }
      return true;
    }
    return false;
  }

  function wantsSubmit(entry) {
    return Boolean(pageCtx.settings.autoSubmit || entry?.autoSubmit === 'true' || entry?.autoSubmit === true);
  }

  // Never a sign-in loop: after the password was submitted, this site isn't
  // submitted again for a minute (a rejected login comes back to the form).
  // A username-only step may be followed by its password step.
  const AUTO_SUBMIT_KEY = '__latch_autosubmit';
  function autoSubmitAllowed(stage) {
    try {
      const last = JSON.parse(sessionStorage.getItem(AUTO_SUBMIT_KEY) || 'null');
      if (last && last.host === HOST_NAME && Date.now() - last.t < 60_000) {
        if (last.stage === 'pass') return false;
        if (stage === 'user') return false;
      }
    } catch {}
    return true;
  }
  function noteAutoSubmit(stage) {
    try {
      sessionStorage.setItem(AUTO_SUBMIT_KEY, JSON.stringify({ t: Date.now(), stage, host: HOST_NAME }));
    } catch {}
  }

  // The entry to sign in with on page load: the one entry marked auto-submit,
  // else the only entry when "fill a single match" is on.
  function autoLoginEntry(wasLocked) {
    const entries = pageCtx.entries || [];
    const marked = entries.filter((e) => e.autoSubmit === 'true' || e.autoSubmit === true);
    if (marked.length === 1) return marked[0];
    if (entries.length === 1 && (pageCtx.settings.autoFillSingle || (wasLocked && !pageCtx.locked))) return entries[0];
    return null;
  }

  // ---- Sign-in codes a site sends (Latch finds emailed ones through
  // Almanac and texted ones through BlueBubbles) ----

  const CODE = '(code|pin|passcode)';
  const TEXT_CODE_WORDS = new RegExp(
    `(\\b(text(ed)?|text message|sms|phone|mobile)\\b.{0,80}\\b${CODE}\\b|\\b${CODE}\\b.{0,80}\\b(texted|by text|via text|by sms|via sms|text message|phone|mobile|sms|to your (number|device)|number ending)|\\(?[*•x]{3}\\)?[ -]?[*•x]{3}[ -]?[*•x\\d]{4}\\b|\\+?\\d{0,2} ?[*•x]{4,}[ -]?\\d{2,4}\\b)`,
    'i'
  );
  const EMAIL_CODE_WORDS = new RegExp(
    `(\\b(emailed|e-mailed|mailed)\\b.{0,80}\\b${CODE}\\b|\\b${CODE}\\b.{0,80}\\b(emailed|to your e-?mail|in your inbox|e-?mail address)|\\be-?mail\\b.{0,80}\\b${CODE}\\b|check your (e-?mail|inbox)|[a-z0-9][*•]{2,}[^\\s]*@)`,
    'i'
  );
  const SENT_CODE_WORDS = new RegExp(`\\bsent\\b.{0,80}\\b${CODE}\\b|\\b${CODE}\\b.{0,80}\\bsent\\b`, 'i');
  const LOGIN_STARTED_KEY = '__latch_login_started';
  let emailCodeTried = false;

  function noteLoginStarted() {
    try {
      sessionStorage.setItem(LOGIN_STARTED_KEY, String(Date.now()));
    } catch {}
  }
  function loginStartedAt() {
    try {
      const t = Number(sessionStorage.getItem(LOGIN_STARTED_KEY) || 0);
      if (t && Date.now() - t < 30 * 60_000) return t;
    } catch {}
    return Date.now() - 10 * 60_000;
  }

  // How the page says it sent a code: 'text', 'email', 'any' (it only says
  // it sent one), or '' when it doesn't say so.
  function sentCodeVia() {
    const text = (document.body?.innerText || '').slice(0, 6000);
    const byText = TEXT_CODE_WORDS.test(text);
    const byEmail = EMAIL_CODE_WORDS.test(text);
    if (byText && !byEmail) return 'text';
    if (byEmail && !byText) return 'email';
    return byText || byEmail || SENT_CODE_WORDS.test(text) ? 'any' : '';
  }

  // The field a site wants a code it sent in, when the page says it sent one.
  function emailCodeField() {
    detectFields();
    const field = detected.totp || (detected.otpGroup || [])[0] || null;
    if (!field || !isVisibleEl(field)) return null;
    return sentCodeVia() ? field : null;
  }

  const CODE_PLACE = { text: 'your messages', email: 'your email', any: 'your email or messages' };

  // Asks Latch (which asks Almanac and BlueBubbles) for the code, waiting
  // for it to arrive.
  async function fillEmailCode(submit) {
    const field = emailCodeField();
    if (!field) return { filled: false, reason: 'no code field' };
    const via = sentCodeVia() || 'any';
    showToast(`Waiting for the code in ${CODE_PLACE[via]}…`);
    const r = await sendBg({ type: 'get-email-code', host: HOST_NAME, since: loginStartedAt() - 60_000, via });
    const data = r?.ok ? r.data : null;
    if (!data?.code) {
      showToast(data?.error || `No code arrived in ${CODE_PLACE[via]}.`);
      return { filled: false, reason: data?.error || 'no code' };
    }
    fillTotp(data.code, field);
    showToast('Filled the code from ' + (data.from || CODE_PLACE[via]) + '.');
    if (submit) setTimeout(() => submitLogin(field), 300);
    return { filled: true };
  }

  // Signing in by hand: offer to fetch the code instead of switching to mail.
  let emailOfferShown = false;
  function offerEmailCode() {
    if (emailOfferShown || !isTopFrame) return;
    emailOfferShown = true;
    ensureOverlay();
    const el = document.createElement('div');
    el.className = 'glass toast';
    el.style.display = 'flex';
    el.style.gap = '10px';
    el.style.alignItems = 'center';
    const label = document.createElement('span');
    const via = sentCodeVia() || 'any';
    label.textContent = { text: 'Latch: this site texted you a code.', email: 'Latch: this site emailed you a code.', any: 'Latch: this site sent you a code.' }[via];
    const fill = document.createElement('button');
    fill.className = 'btn';
    fill.textContent = { text: 'Fill Code from Messages', email: 'Fill Code from Email', any: 'Fill the Code' }[via];
    fill.title = {
      text: 'Finds the code in your new text messages (BlueBubbles) and fills it in',
      email: 'Finds the code in your new mail (Almanac) and fills it in',
      any: 'Finds the code in your new mail (Almanac) or text messages (BlueBubbles) and fills it in',
    }[via];
    const close = document.createElement('button');
    close.className = 'btn btn-sec';
    close.textContent = '×';
    close.title = 'Dismiss';
    el.append(label, fill, close);
    toastLayer.innerHTML = '';
    toastLayer.appendChild(el);
    fill.addEventListener('click', () => {
      toastLayer.innerHTML = '';
      fillEmailCode(true);
    });
    close.addEventListener('click', () => {
      toastLayer.innerHTML = '';
    });
  }

  // On each scan: right after Latch signed in for you, fill the sent code
  // by itself; otherwise offer it.
  function handleEmailCodePage() {
    if (pageCtx.checkMode || pageCtx.ignored || emailCodeTried || !emailCodeField()) return;
    let autoSignedIn = false;
    try {
      const last = JSON.parse(sessionStorage.getItem(AUTO_SUBMIT_KEY) || 'null');
      autoSignedIn = Boolean(last && Date.now() - last.t < 5 * 60_000);
    } catch {}
    if (autoSignedIn) {
      emailCodeTried = true;
      fillEmailCode(true);
    } else {
      offerEmailCode();
    }
  }

  // ---- Check Logins (run by the background from Latch) ----

  const ERROR_WORDS = /(incorrect|invalid|wrong|doesn.?t match|did not match|not recognized|couldn.?t find|could not find|no account|isn.?t right|try again|unable to (sign|log)|failed to (sign|log)|locked|too many|suspended|disabled)/i;
  const OTP_WORDS = /(verification code|two.?factor|2.?step|two.?step|authenticator|security code|one.?time (code|password)|enter the code|we sent (a|you a) code|confirm it.?s you|verify (it.?s|your identity))/i;

  function visibleErrorText() {
    const nodes = document.querySelectorAll('[role="alert"], [aria-live="assertive"], [aria-live="polite"], [class*="error" i], [class*="alert" i], [class*="invalid" i], [id*="error" i]');
    for (const n of nodes) {
      if (!isVisibleEl(n)) continue;
      const t = (n.innerText || '').trim();
      if (t && t.length < 400 && ERROR_WORDS.test(t)) return t.replace(/\s+/g, ' ').slice(0, 200);
    }
    return '';
  }

  function checkEvaluate() {
    detectFields();
    const body = (document.body?.innerText || '').slice(0, 30000);
    const captcha = Boolean(
      document.querySelector('iframe[src*="recaptcha"], iframe[src*="hcaptcha"], iframe[src*="challenges.cloudflare.com"], iframe[src*="arkoselabs"], iframe[src*="funcaptcha"], .g-recaptcha, .h-captcha, .cf-turnstile, #px-captcha, [data-sitekey]')
    ) || /verify (that )?you are (a )?human|i.?m not a robot|security check/i.test(body.slice(0, 3000));
    const pw = detected.password;
    return {
      url: location.href,
      title: document.title,
      hasPassword: Boolean(pw && isVisibleEl(pw)),
      hasUser: Boolean(detected.user && isVisibleEl(detected.user)),
      otp: Boolean(detected.totp || (detected.otpGroup || []).length) || OTP_WORDS.test(body.slice(0, 5000)),
      captcha,
      error: visibleErrorText() || (pw && isVisibleEl(pw) ? newErrorText() : ''),
      emailCode: Boolean(emailCodeField()),
      codeVia: sentCodeVia(),
      signedIn: signedInHere(),
    };
  }

  // One step of a check: fill what the page asks for and submit it.
  let userStepAt = 0;
  const PRE_SUBMIT_KEY = '__latch_presubmit_text';
  function pageLines() {
    return (document.body?.innerText || '').split('\n').map((l) => l.trim()).filter((l) => l.length > 2 && l.length < 300);
  }
  function rememberPageText() {
    try {
      sessionStorage.setItem(PRE_SUBMIT_KEY, JSON.stringify(pageLines().slice(0, 400)));
    } catch {}
  }
  // An error the page shows since the login was sent: any new line of text
  // that reads like one (sites mark them up every which way).
  function newErrorText() {
    let before = [];
    try {
      before = JSON.parse(sessionStorage.getItem(PRE_SUBMIT_KEY) || '[]');
    } catch {}
    const seen = new Set(before);
    for (const l of pageLines()) {
      if (!seen.has(l) && ERROR_WORDS.test(l) && !/forgot|reset your|remember me/i.test(l)) return l.slice(0, 200);
    }
    return '';
  }

  function checkStep(login, password) {
    detectFields();
    if (detected.password) {
      if (detected.user && login && detected.user.value !== login) setNativeValue(detected.user, login);
      setNativeValue(detected.password, password);
      rememberPageText();
      submitLogin(detected.password);
      return { step: 'pass' };
    }
    if (detected.user && login) {
      // Sent already and still waiting for the password step: don't send it again.
      if (detected.user.value === login && Date.now() - userStepAt < 20_000) return { step: 'waiting' };
      setNativeValue(detected.user, login);
      rememberPageText();
      userStepAt = Date.now();
      submitLogin(detected.user);
      return { step: 'user' };
    }
    return { step: 'none', evaluation: checkEvaluate() };
  }

  // Signed in already: a visible Sign out / Log out.
  function signedInHere() {
    const els = document.querySelectorAll('a, button, [role="button"], [role="menuitem"]');
    for (const el of els) {
      const t = buttonText(el);
      const href = (el.getAttribute('href') || '').toLowerCase();
      if ((/^(sign|log)\s*out$|^logout$/i.test(t) || /logout|log_out|signout|sign_out|sign-out|log-out/.test(href)) && (isVisibleEl(el) || href)) return true;
    }
    return false;
  }

  // The link or button that leads to the login form (from a home page).
  const LOGIN_LINK = /^\s*(sign\s*in|log\s*in|login|log\s*on|sign\s*on|my account|account|member login|customer login|(sign|log)\s*in\s*(\/|or|&)\s*(register|join|sign\s*up|create (an )?account)|(register|sign\s*up)\s*(\/|or|&)\s*(sign|log)\s*in)\s*$/i;
  function findLoginLink() {
    const els = [...document.querySelectorAll('a, button, [role="button"]')].filter(isVisibleEl);
    const score = (el) => {
      const t = buttonText(el);
      const href = (el.getAttribute('href') || '').toLowerCase();
      let s = 0;
      if (LOGIN_LINK.test(t)) s += 3;
      if (/(^|\/)(login|signin|sign-in|sign_in|log-in|account\/login|users\/sign_in|auth\/login|session\/new)([/?#]|$)/.test(href)) s += 2;
      if (/sign\s*up|register|join/i.test(t) && !/sign\s*in|log\s*in/i.test(t)) s -= 5;
      return s;
    };
    let best = null;
    let bestScore = 0;
    for (const el of els) {
      const sc = score(el);
      if (sc > bestScore) {
        best = el;
        bestScore = sc;
      }
    }
    if (!best) return { found: false };
    const href = best.tagName === 'A' ? best.href : '';
    if (href && /^https?:/.test(href) && !href.includes('#')) return { found: true, href };
    best.click();
    return { found: true, clicked: true };
  }

  function fillTotp(code, preferredEl = null) {
    detectFields();
    const clean = String(code || '').replace(/\s+/g, '');
    if (!clean) return false;
    // Handle split 6-box OTP inputs
    if (detected.otpGroup.length >= clean.length) {
      for (let i = 0; i < clean.length; i++) {
        setNativeValue(detected.otpGroup[i], clean[i]);
      }
      return true;
    }
    const target =
      preferredEl ||
      (document.activeElement?.tagName === 'INPUT' ? document.activeElement : null) ||
      detected.totp;
    if (target) {
      setNativeValue(target, clean);
      return true;
    }
    return false;
  }

  // ---- Form submit & multi-step listeners ----

  document.addEventListener(
    'submit',
    () => {
      captureCredentials(false);
      rescanAfterSubmit();
    },
    true
  );

  // Many logins show their next step (a code field) by un-hiding it, which
  // the page-change watcher (added or removed elements) doesn't see: look
  // again a few times after a sign-in is sent.
  document.addEventListener(
    'click',
    (e) => {
      const b = e.target?.closest?.('button, [role="button"], input[type="submit"], input[type="button"]');
      if (b && SUBMIT_WORDS.test(buttonText(b))) rescanAfterSubmit();
    },
    true
  );
  let rescanTimers = [];
  function rescanAfterSubmit() {
    for (const t of rescanTimers) clearTimeout(t);
    rescanTimers = [1000, 2500, 5000, 9000].map((ms) => setTimeout(() => scanPage(false), ms));
  }

  document.addEventListener(
    'keydown',
    (ev) => {
      if (ev.key === 'Enter' && ev.target?.tagName === 'INPUT') {
        const type = (ev.target.type || '').toLowerCase();
        if (type === 'password') {
          captureCredentials(false);
        } else if (ev.target === detected.user && ev.target.value.trim()) {
          lastTypedUsername = ev.target.value.trim();
          try {
            sessionStorage.setItem('__latch_last_user', lastTypedUsername);
          } catch {}
        }
      }
    },
    true
  );

  document.addEventListener(
    'click',
    (ev) => {
      if (hostEl && ev.composedPath?.().includes(hostEl)) return;
      closePopups();
      const btn = ev.target?.closest?.('button, input[type="submit"]');
      if (btn && detected.password?.value) {
        captureCredentials(false);
      }
    },
    true
  );

  window.addEventListener('scroll', positionIcons, true);
  window.addEventListener('resize', positionIcons, true);

  // ---- Init & MutationObserver for SPAs ----

  let scanTimer = null;
  let passiveUnlockTimer = null;

  // Keep asking while Latch is locked or unreachable, so the page notices
  // when it unlocks or comes back (a restarted Latch) without a reload.
  const needsRecheck = () => pageCtx.locked || (!pageCtx.connected && !pageCtx.ignored);

  function schedulePassiveUnlockPoll() {
    clearTimeout(passiveUnlockTimer);
    if (!needsRecheck() || document.hidden || unlockInFlight) return;
    passiveUnlockTimer = setTimeout(async () => {
      if (!needsRecheck() || document.hidden || unlockInFlight) return;
      await scanPage(true);
    }, pageCtx.locked ? 1500 : 5000);
  }

  async function scanPage(refreshCtx = false) {
    const wasLocked = pageCtx.locked;
    if (refreshCtx) {
      const resp = await sendBg({ type: 'get-page-context', url: location.href });
      if (resp?.ok && resp.data) pageCtx = { ...pageCtx, ...resp.data };
    }
    detectFields();
    renderFieldIcons();
    if (pageCtx.pendingSave && isTopFrame) {
      showSaveBanner(pageCtx.pendingSave);
    }
    const autoEntry = pageCtx.checkMode || pageCtx.ignored ? null : autoLoginEntry(wasLocked);
    // A multi-step login on one page: after the username step, its password
    // field shows up later in the same document.
    const passwordStepNow = autoFilledStage === 'user' && detected.password && !detected.password.value;
    if (autoEntry && (detected.password || detected.user) && (!autoFilledOnce || passwordStepNow)) {
      autoFilledOnce = true;
      const stage = detected.password ? 'pass' : 'user';
      autoFilledStage = stage;
      const submit = wantsSubmit(autoEntry) && autoSubmitAllowed(stage);
      if (submit) noteAutoSubmit(stage);
      fillCredentials(autoEntry.login, autoEntry.password, 'both', submit);
    }
    handleEmailCodePage();
    schedulePassiveUnlockPoll();
  }

  window.addEventListener('focus', () => {
    if (needsRecheck() && !unlockInFlight) scanPage(true);
  });
  document.addEventListener('visibilitychange', () => {
    if (!document.hidden && needsRecheck() && !unlockInFlight) scanPage(true);
    else if (document.hidden) clearTimeout(passiveUnlockTimer);
  });

  const mo = new MutationObserver(() => {
    clearTimeout(scanTimer);
    scanTimer = setTimeout(() => scanPage(false), 350);
  });
  mo.observe(document.documentElement, { childList: true, subtree: true });

  scanPage(true);

  // ---- Runtime messages from Popup / Background ----

  chrome.runtime.onMessage.addListener((msg, _sender, sendResponse) => {
    switch (msg.type) {
      case 'fill': {
        const ok = fillCredentials(msg.login, msg.password, msg.mode || 'both', false);
        sendResponse({ ok });
        break;
      }
      case 'fill-totp': {
        const ok = fillTotp(msg.totp);
        sendResponse({ ok });
        break;
      }
      case 'fill-custom-field': {
        const active = document.activeElement;
        if (active && (active.tagName === 'INPUT' || active.tagName === 'TEXTAREA')) {
          setNativeValue(active, msg.value);
          sendResponse({ ok: true });
        } else {
          sendResponse({ ok: false });
        }
        break;
      }
      case 'show-generator':
        openGeneratorPopover(detected.password || document.activeElement);
        sendResponse({ ok: true });
        break;
      case 'start-field-picker':
        startFieldPicker();
        sendResponse({ ok: true });
        break;
      case 'capture-and-prompt-save':
        captureCredentials(true);
        sendResponse({ ok: true });
        break;
      case 'show-save-banner':
        showSaveBanner(msg.payload);
        sendResponse({ ok: true });
        break;
      case 'redetect':
        autoFilledOnce = false;
        scanPage(true);
        sendResponse({ ok: true });
        break;
      case 'toast':
        showToast(msg.message);
        sendResponse({ ok: true });
        break;
      case 'latch-check-step': {
        // Sent to every frame: one with the login form (often an iframe from
        // the sign-in provider) answers at once; the page itself answers
        // "none" only after a moment, so a frame's form wins.
        detectFields();
        if (detected.password || detected.user) {
          sendResponse({ ok: true, frame: isTopFrame ? 'top' : 'sub', ...checkStep(msg.login || '', msg.password || '') });
          return false;
        }
        if (!isTopFrame) return false;
        setTimeout(() => sendResponse({ ok: true, ...checkStep(msg.login || '', msg.password || '') }), 600);
        return true;
      }
      case 'latch-check-find-login':
        if (!isTopFrame) return false;
        sendResponse({ ok: true, ...findLoginLink() });
        break;
      case 'latch-check-fill-code': {
        if (!isTopFrame) return false;
        const field = emailCodeField();
        if (field && msg.code) {
          fillTotp(msg.code, field);
          setTimeout(() => submitLogin(field), 300);
          sendResponse({ ok: true, filled: true });
        } else {
          sendResponse({ ok: true, filled: false });
        }
        break;
      }
      case 'latch-check-evaluate':
        if (!isTopFrame) return false;
        sendResponse({ ok: true, evaluation: checkEvaluate() });
        break;
      default:
        sendResponse({ ok: false });
    }
    return false;
  });
})();
