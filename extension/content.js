// Latch Browser — Content Script
// Detects login forms, injects a subtle Latch autofill badge on password/user
// inputs, fills credentials on command, and offers to save submitted logins.

(() => {
  function setNativeValue(el, value) {
    const proto = Object.getPrototypeOf(el);
    const desc = Object.getOwnPropertyDescriptor(proto, 'value');
    if (desc && desc.set) {
      desc.set.call(el, value);
    } else {
      el.value = value;
    }
    el.dispatchEvent(new Event('input', { bubbles: true }));
    el.dispatchEvent(new Event('change', { bubbles: true }));
  }

  function findLoginFields() {
    const pwInputs = Array.from(document.querySelectorAll('input[type="password"]')).filter(
      (el) => el.offsetParent !== null
    );
    if (!pwInputs.length) return { user: null, password: null };
    const password = pwInputs[0];
    const form = password.closest('form') || document;
    const candidates = Array.from(
      form.querySelectorAll('input[type="email"], input[type="text"], input[autocomplete="username"], input:not([type])')
    ).filter((el) => el.offsetParent !== null && !el.disabled && !el.readOnly);
    let user = null;
    for (const c of candidates) {
      if (c.compareDocumentPosition(password) & Node.DOCUMENT_POSITION_FOLLOWING) {
        user = c;
      }
    }
    return { user: user || candidates[0] || null, password };
  }

  function fillCredentials(login, password) {
    const { user, password: pw } = findLoginFields();
    if (user && login) setNativeValue(user, login);
    if (pw && password) setNativeValue(pw, password);
    return Boolean(user || pw);
  }

  chrome.runtime.onMessage.addListener((msg, _sender, sendResponse) => {
    if (msg.type === 'fill') {
      const ok = fillCredentials(msg.login, msg.password);
      sendResponse({ ok });
    } else if (msg.type === 'fill-totp') {
      const active = document.activeElement;
      if (active && (active.tagName === 'INPUT' || active.tagName === 'TEXTAREA')) {
        setNativeValue(active, msg.totp);
        sendResponse({ ok: true });
      } else {
        const otp = document.querySelector('input[autocomplete="one-time-code"], input[name*="otp" i], input[name*="totp" i], input[name*="code" i]');
        if (otp) {
          setNativeValue(otp, msg.totp);
          sendResponse({ ok: true });
        } else {
          sendResponse({ ok: false });
        }
      }
    }
  });
})();
