// Latch Browser — BenLang WebAssembly Bridge
// Loads `core.wasm` (compiled from `extension/src/ext_core.ben` via BenLang -> LLVM 21 -> wasm32)
// and exposes `LatchWasm` + drop-in `nacl` (X25519 + HSalsa20 + XSalsa20-Poly1305) backed 100% by BenLang.

(function (root) {
  let wasmExports = null;
  let wasmMemory = null;
  let cachedBuf = null;
  let cachedU8 = null;
  let cachedDV = null;
  let heapBase = 65536;
  let heapPtr = 65536;
  const sharedKeyCache = new Map();

  function refreshViews() {
    if (cachedBuf !== wasmMemory.buffer) {
      cachedBuf = wasmMemory.buffer;
      cachedU8 = new Uint8Array(cachedBuf);
      cachedDV = new DataView(cachedBuf);
    }
  }

  function ensureCap(neededEnd) {
    const curBytes = wasmMemory.buffer.byteLength;
    if (neededEnd > curBytes) {
      const addPages = Math.ceil((neededEnd - curBytes) / 65536) + 2;
      wasmMemory.grow(addPages);
      refreshViews();
    }
  }

  function bumpAlloc(bytes) {
    const n = Math.max(8, Number(bytes));
    const aligned = (heapPtr + 7) & ~7;
    const end = aligned + n;
    ensureCap(end);
    heapPtr = end;
    return aligned;
  }

  // Minimal BenLang runtime imports for wasm32 linear memory (Array[i64] + FFI byte I/O).
  // Array header layout in linear memory (16 bytes):
  //   offset 0: i32 data_ptr
  //   offset 4: i32 len
  //   offset 8: i32 cap
  //   offset 12: i32 elem_size
  function makeEnvImports() {
    const noop = () => 0n;
    return {
      env: {
        ben_rt_cli_args_store: () => {},
        ben_rt_alloc: (sz) => bumpAlloc(Number(sz)),
        ben_rt_ffi_alloc: (sz) => BigInt(bumpAlloc(Number(sz))),
        ben_rt_ffi_free: () => {},
        ben_rt_ffi_read_u8: (base, off) => {
          return BigInt(cachedU8[Number(base) + Number(off)] || 0);
        },
        ben_rt_ffi_write_u8: (base, off, val) => {
          const idx = Number(base) + Number(off);
          ensureCap(idx + 1);
          cachedU8[idx] = Number(val) & 0xff;
        },
        ben_rt_arr_new: (elemSize) => {
          const es = Math.max(1, Number(elemSize));
          const cap = 16;
          const hdr = bumpAlloc(16);
          const data = bumpAlloc(cap * es);
          cachedDV.setInt32(hdr, data, true);
          cachedDV.setInt32(hdr + 4, 0, true);
          cachedDV.setInt32(hdr + 8, cap, true);
          cachedDV.setInt32(hdr + 12, es, true);
          return hdr;
        },
        ben_rt_arr_push_slot: (hdr) => {
          let data = cachedDV.getInt32(hdr, true);
          const len = cachedDV.getInt32(hdr + 4, true);
          let cap = cachedDV.getInt32(hdr + 8, true);
          const es = cachedDV.getInt32(hdr + 12, true);
          if (len >= cap) {
            const newCap = Math.max(16, cap * 2);
            const newData = bumpAlloc(newCap * es);
            cachedU8.copyWithin(newData, data, data + len * es);
            cachedDV.setInt32(hdr, newData, true);
            cachedDV.setInt32(hdr + 8, newCap, true);
            data = newData;
            cap = newCap;
          }
          cachedDV.setInt32(hdr + 4, len + 1, true);
          return data + len * es;
        },
        ben_rt_arr_at: (hdr, idx) => {
          const data = cachedDV.getInt32(hdr, true);
          const es = cachedDV.getInt32(hdr + 12, true);
          return data + Number(idx) * es;
        },
        ben_rt_arr_len: (hdr) => {
          return BigInt(cachedDV.getInt32(hdr + 4, true));
        },
        ben_rt_arr_data: (hdr) => {
          return cachedDV.getInt32(hdr, true);
        },
        ben_rt_arr_pop: (hdr) => {
          const len = cachedDV.getInt32(hdr + 4, true);
          if (len > 0) cachedDV.setInt32(hdr + 4, len - 1, true);
        },
        ben_rt_arr_truncate: (hdr, newLen) => {
          const len = cachedDV.getInt32(hdr + 4, true);
          const nl = Math.max(0, Math.min(len, Number(newLen)));
          cachedDV.setInt32(hdr + 4, nl, true);
        },
        ben_rt_arr_clone: (hdr) => {
          const data = cachedDV.getInt32(hdr, true);
          const len = cachedDV.getInt32(hdr + 4, true);
          const es = cachedDV.getInt32(hdr + 12, true);
          const cap = Math.max(16, len);
          const nhdr = bumpAlloc(16);
          const ndata = bumpAlloc(cap * es);
          if (len > 0) {
            cachedU8.copyWithin(ndata, data, data + len * es);
          }
          cachedDV.setInt32(nhdr, ndata, true);
          cachedDV.setInt32(nhdr + 4, len, true);
          cachedDV.setInt32(nhdr + 8, cap, true);
          cachedDV.setInt32(nhdr + 12, es, true);
          return nhdr;
        },
        ben_rt_ffi_dlopen: noop,
        ben_rt_ffi_dlsym: noop,
        ben_rt_ffi_dlclose: () => {},
        ben_rt_ffi_cstr: noop,
        ben_rt_ffi_call1: noop,
        ben_rt_ffi_call3: noop,
        ben_rt_str_from_i64: noop,
        ben_rt_str_concat: noop,
      },
    };
  }

  async function initWasm() {
    const imports = makeEnvImports();
    let instantiated;
    if (root.__LATCH_WASM_BYTES__) {
      instantiated = await WebAssembly.instantiate(root.__LATCH_WASM_BYTES__, imports);
    } else {
      const url = typeof chrome !== 'undefined' && chrome.runtime && chrome.runtime.getURL
        ? chrome.runtime.getURL('core.wasm')
        : 'core.wasm';
      const resp = await fetch(url);
      const bytes = await resp.arrayBuffer();
      instantiated = await WebAssembly.instantiate(bytes, imports);
    }
    const inst = instantiated.instance || instantiated;
    wasmExports = inst.exports;
    wasmMemory = wasmExports.memory;
    refreshViews();
    const hb = wasmExports.__heap_base ? Number(wasmExports.__heap_base.value) : 65536;
    heapBase = Math.max(65536, (hb + 15) & ~15);
    heapPtr = heapBase;
    return true;
  }

  const ready = initWasm();
  const enc = new TextEncoder();
  const dec = new TextDecoder();

  function withScratch(fn) {
    if (!wasmExports) throw new Error('LatchWasm not initialized yet');
    const saved = heapPtr;
    try {
      return fn();
    } finally {
      heapPtr = saved;
    }
  }

  function writeBytes(u8arr) {
    const ptr = bumpAlloc(Math.max(1, u8arr.length));
    new Uint8Array(wasmMemory.buffer, ptr, u8arr.length).set(u8arr);
    return ptr;
  }

  function readBytes(ptr, len) {
    return new Uint8Array(wasmMemory.buffer.slice(ptr, ptr + len));
  }

  function randomBytes(n) {
    const out = new Uint8Array(n);
    crypto.getRandomValues(out);
    return out;
  }

  function boxKeyPair() {
    return withScratch(() => {
      const secretKey = randomBytes(32);
      const skPtr = writeBytes(secretKey);
      const pkPtr = bumpAlloc(32);
      wasmExports.ext_x25519_pubkey(BigInt(skPtr), BigInt(pkPtr));
      return { publicKey: readBytes(pkPtr, 32), secretKey };
    });
  }

  function boxBefore(publicKey, secretKey) {
    return withScratch(() => {
      const pkPtr = writeBytes(publicKey);
      const skPtr = writeBytes(secretKey);
      const outPtr = bumpAlloc(32);
      wasmExports.ext_box_beforenm(BigInt(pkPtr), BigInt(skPtr), BigInt(outPtr));
      return readBytes(outPtr, 32);
    });
  }

  function getSharedKey(theirPublicKey, mySecretKey) {
    let k = '';
    for (let i = 0; i < 32; i++) k += theirPublicKey[i].toString(16).padStart(2, '0');
    k += ':';
    for (let i = 0; i < 32; i++) k += mySecretKey[i].toString(16).padStart(2, '0');
    let shared = sharedKeyCache.get(k);
    if (!shared) {
      shared = boxBefore(theirPublicKey, mySecretKey);
      if (sharedKeyCache.size > 16) sharedKeyCache.clear();
      sharedKeyCache.set(k, shared);
    }
    return shared;
  }

  function boxSeal(msg, nonce, theirPublicKey, mySecretKey) {
    const shared = getSharedKey(theirPublicKey, mySecretKey);
    return withScratch(() => {
      const ptPtr = writeBytes(msg);
      const nPtr = writeBytes(nonce);
      const shPtr = writeBytes(shared);
      const outPtr = bumpAlloc(msg.length + 16);
      const outLen = Number(wasmExports.ext_box_seal_afternm(
        BigInt(ptPtr), BigInt(msg.length), BigInt(nPtr), BigInt(shPtr), BigInt(outPtr)
      ));
      return readBytes(outPtr, outLen);
    });
  }

  function boxOpen(boxed, nonce, theirPublicKey, mySecretKey) {
    if (!boxed || boxed.length < 16) return null;
    const shared = getSharedKey(theirPublicKey, mySecretKey);
    return withScratch(() => {
      const ctPtr = writeBytes(boxed);
      const nPtr = writeBytes(nonce);
      const shPtr = writeBytes(shared);
      const outPtr = bumpAlloc(Math.max(1, boxed.length - 16));
      const outLen = Number(wasmExports.ext_box_open_afternm(
        BigInt(ctPtr), BigInt(boxed.length), BigInt(nPtr), BigInt(shPtr), BigInt(outPtr)
      ));
      if (outLen < 0) return null;
      return readBytes(outPtr, outLen);
    });
  }

  function incrementNonce(nonce) {
    return withScratch(() => {
      const nPtr = writeBytes(nonce);
      const outPtr = bumpAlloc(24);
      wasmExports.ext_increment_nonce(BigInt(nPtr), BigInt(outPtr));
      return readBytes(outPtr, 24);
    });
  }

  function toBase64(bytes) {
    if (!wasmExports) {
      let s = '';
      for (let i = 0; i < bytes.length; i++) s += String.fromCharCode(bytes[i]);
      return btoa(s);
    }
    return withScratch(() => {
      const inPtr = writeBytes(bytes);
      const cap = Math.ceil(bytes.length / 3) * 4 + 4;
      const outPtr = bumpAlloc(cap);
      const outLen = Number(wasmExports.ext_base64_encode(BigInt(inPtr), BigInt(bytes.length), BigInt(outPtr)));
      return dec.decode(readBytes(outPtr, outLen));
    });
  }

  function fromBase64(b64) {
    if (!wasmExports) {
      const s = atob(b64);
      const out = new Uint8Array(s.length);
      for (let i = 0; i < s.length; i++) out[i] = s.charCodeAt(i);
      return out;
    }
    return withScratch(() => {
      const raw = enc.encode(b64);
      const inPtr = writeBytes(raw);
      const outPtr = bumpAlloc(Math.max(1, raw.length));
      const outLen = Number(wasmExports.ext_base64_decode(BigInt(inPtr), BigInt(raw.length), BigInt(outPtr)));
      return readBytes(outPtr, outLen);
    });
  }

  function hostFromUrl(url) {
    if (!url) return '';
    if (!wasmExports) {
      try { return new URL(url).hostname.toLowerCase(); } catch { return ''; }
    }
    return withScratch(() => {
      const raw = enc.encode(url);
      const inPtr = writeBytes(raw);
      const outPtr = bumpAlloc(Math.max(1, raw.length));
      const outLen = Number(wasmExports.ext_host_from_url(BigInt(inPtr), BigInt(raw.length), BigInt(outPtr)));
      if (outLen <= 0) return '';
      return dec.decode(readBytes(outPtr, outLen));
    });
  }

  function isCheckTrigger(url) {
    if (!url) return false;
    if (!wasmExports) {
      try { return new URL(url).hostname === 'latch-login-check.invalid'; } catch { return false; }
    }
    return hostFromUrl(url) === 'latch-login-check.invalid';
  }

  function passwordStrength(pw) {
    if (!pw || !wasmExports) return 0;
    return withScratch(() => {
      const raw = enc.encode(pw);
      const inPtr = writeBytes(raw);
      return Number(wasmExports.ext_password_strength(BigInt(inPtr), BigInt(raw.length)));
    });
  }

  const naclBox = boxSeal;
  naclBox.open = boxOpen;
  naclBox.keyPair = boxKeyPair;
  naclBox.before = boxBefore;
  naclBox.nonceLength = 24;
  naclBox.publicKeyLength = 32;
  naclBox.secretKeyLength = 32;

  root.nacl = {
    randomBytes,
    box: naclBox,
  };

  root.LatchWasm = {
    ready,
    toBase64,
    fromBase64,
    incrementNonce,
    hostFromUrl,
    isCheckTrigger,
    passwordStrength,
  };
})(typeof self !== 'undefined' ? self : globalThis);
