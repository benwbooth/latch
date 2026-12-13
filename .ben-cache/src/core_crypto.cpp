#include "ben_common.hpp"

int64_t core_crypto___open_crypto() {
  BEN_TRACE_FN("core_crypto___open_crypto", "src/core_crypto.ben", 6);
  BEN_TRACE_LINE(7);
  return ben::ffi_dlopen(ben::String("libcrypto.so.3"));
}

int64_t core_crypto___open_zlib() {
  BEN_TRACE_FN("core_crypto___open_zlib", "src/core_crypto.ben", 10);
  BEN_TRACE_LINE(11);
  return ben::ffi_dlopen(ben::String("libz.so.1"));
}

ben::Array<int64_t> core_crypto__bytes_from_str(const ben::String& s) {
  BEN_TRACE_FN("core_crypto__bytes_from_str", "src/core_crypto.ben", 14);
  BEN_TRACE_LINE(15);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(16);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(17);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(18);
  while ((i < n)) {
    out.push_back(ben::str_byte_at(s, i));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(21);
  return out;
}

ben::String core_crypto__str_from_bytes(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__str_from_bytes", "src/core_crypto.ben", 23);
  BEN_TRACE_LINE(24);
  auto out = ben::String("");
  BEN_TRACE_LINE(25);
  { auto __ben_iter = data;
  for (const auto& b : __ben_iter) {
    out += ben::str_from_byte((b & static_cast<int64_t>(255LL)));
  } }
  BEN_TRACE_LINE(27);
  return out;
}

ben::String core_crypto__bytes_to_hex(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__bytes_to_hex", "src/core_crypto.ben", 29);
  BEN_TRACE_LINE(30);
  auto digits = ben::String("0123456789abcdef");
  BEN_TRACE_LINE(31);
  auto out = ben::String("");
  BEN_TRACE_LINE(32);
  { auto __ben_iter = data;
  for (const auto& b : __ben_iter) {
    auto v = (b & static_cast<int64_t>(255LL));
    out += ben::str_from_byte(ben::str_byte_at(digits, ((v >> static_cast<int64_t>(4LL)) & static_cast<int64_t>(15LL))));
    out += ben::str_from_byte(ben::str_byte_at(digits, (v & static_cast<int64_t>(15LL))));
  } }
  BEN_TRACE_LINE(36);
  return out;
}

int64_t core_crypto___hex_nibble(int64_t c) {
  BEN_TRACE_FN("core_crypto___hex_nibble", "src/core_crypto.ben", 38);
  BEN_TRACE_LINE(39);
  if (((c >= static_cast<int64_t>(48LL)) && (c <= static_cast<int64_t>(57LL)))) {
    return (c - static_cast<int64_t>(48LL));
  }
  BEN_TRACE_LINE(41);
  if (((c >= static_cast<int64_t>(97LL)) && (c <= static_cast<int64_t>(102LL)))) {
    return (c - static_cast<int64_t>(87LL));
  }
  BEN_TRACE_LINE(43);
  if (((c >= static_cast<int64_t>(65LL)) && (c <= static_cast<int64_t>(70LL)))) {
    return (c - static_cast<int64_t>(55LL));
  }
  BEN_TRACE_LINE(45);
  BEN_TRACE_LINE(45);
  return (-static_cast<int64_t>(1LL));
}

ben::Array<int64_t> core_crypto__bytes_from_hex(const ben::String& h) {
  BEN_TRACE_FN("core_crypto__bytes_from_hex", "src/core_crypto.ben", 47);
  BEN_TRACE_LINE(48);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(49);
  auto n = __ben_field_or_len(h);
  BEN_TRACE_LINE(50);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(51);
  while (((i + static_cast<int64_t>(1LL)) < n)) {
    auto hi = core_crypto___hex_nibble(ben::str_byte_at(h, i));
    auto lo = core_crypto___hex_nibble(ben::str_byte_at(h, (i + static_cast<int64_t>(1LL))));
    if (((hi >= static_cast<int64_t>(0LL)) && (lo >= static_cast<int64_t>(0LL)))) {
      out.push_back(((hi << static_cast<int64_t>(4LL)) | lo));
    }
    i += static_cast<int64_t>(2LL);
  }
  BEN_TRACE_LINE(57);
  return out;
}

int64_t core_crypto__read_u16_le(const ben::Array<int64_t>& data, int64_t off) {
  BEN_TRACE_FN("core_crypto__read_u16_le", "src/core_crypto.ben", 59);
  BEN_TRACE_LINE(60);
  return ((data[off] & static_cast<int64_t>(255LL)) | ((data[(off + static_cast<int64_t>(1LL))] & static_cast<int64_t>(255LL)) << static_cast<int64_t>(8LL)));
}

int64_t core_crypto__read_u32_le(const ben::Array<int64_t>& data, int64_t off) {
  BEN_TRACE_FN("core_crypto__read_u32_le", "src/core_crypto.ben", 62);
  BEN_TRACE_LINE(63);
  return ((((data[off] & static_cast<int64_t>(255LL)) | ((data[(off + static_cast<int64_t>(1LL))] & static_cast<int64_t>(255LL)) << static_cast<int64_t>(8LL))) | ((data[(off + static_cast<int64_t>(2LL))] & static_cast<int64_t>(255LL)) << static_cast<int64_t>(16LL))) | ((data[(off + static_cast<int64_t>(3LL))] & static_cast<int64_t>(255LL)) << static_cast<int64_t>(24LL)));
}

int64_t core_crypto__read_u64_le(const ben::Array<int64_t>& data, int64_t off) {
  BEN_TRACE_FN("core_crypto__read_u64_le", "src/core_crypto.ben", 65);
  BEN_TRACE_LINE(66);
  int64_t v = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(67);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(68);
  while ((i < static_cast<int64_t>(8LL))) {
    v = (v | ((data[(off + i)] & static_cast<int64_t>(255LL)) << (i * static_cast<int64_t>(8LL))));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(71);
  return v;
}

void core_crypto__push_u16_le(ben::Array<int64_t>& out, int64_t v) {
  BEN_TRACE_FN("core_crypto__push_u16_le", "src/core_crypto.ben", 73);
  BEN_TRACE_LINE(74);
  out.push_back((v & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(75);
  out.push_back(((v >> static_cast<int64_t>(8LL)) & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(76);
  ben::Unit{};
}

void core_crypto__push_u32_le(ben::Array<int64_t>& out, int64_t v) {
  BEN_TRACE_FN("core_crypto__push_u32_le", "src/core_crypto.ben", 78);
  BEN_TRACE_LINE(79);
  out.push_back((v & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(80);
  out.push_back(((v >> static_cast<int64_t>(8LL)) & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(81);
  out.push_back(((v >> static_cast<int64_t>(16LL)) & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(82);
  out.push_back(((v >> static_cast<int64_t>(24LL)) & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(83);
  ben::Unit{};
}

void core_crypto__push_u64_le(ben::Array<int64_t>& out, int64_t v) {
  BEN_TRACE_FN("core_crypto__push_u64_le", "src/core_crypto.ben", 85);
  BEN_TRACE_LINE(86);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(87);
  while ((i < static_cast<int64_t>(8LL))) {
    out.push_back(((v >> (i * static_cast<int64_t>(8LL))) & static_cast<int64_t>(255LL)));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(90);
  ben::Unit{};
}

void core_crypto__append_bytes(ben::Array<int64_t>& dst, const ben::Array<int64_t>& src) {
  BEN_TRACE_FN("core_crypto__append_bytes", "src/core_crypto.ben", 92);
  BEN_TRACE_LINE(93);
  { auto __ben_iter = src;
  for (const auto& b : __ben_iter) {
    dst.push_back((b & static_cast<int64_t>(255LL)));
  } }
  BEN_TRACE_LINE(95);
  ben::Unit{};
}

ben::Array<int64_t> core_crypto__slice_bytes(const ben::Array<int64_t>& data, int64_t start, int64_t end_idx) {
  BEN_TRACE_FN("core_crypto__slice_bytes", "src/core_crypto.ben", 97);
  BEN_TRACE_LINE(98);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(99);
  auto i = start;
  BEN_TRACE_LINE(100);
  auto lim = end_idx;
  BEN_TRACE_LINE(101);
  if ((lim > __ben_field_or_len(data))) {
    lim = __ben_field_or_len(data);
  }
  BEN_TRACE_LINE(103);
  while ((i < lim)) {
    out.push_back((data[i] & static_cast<int64_t>(255LL)));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(106);
  return out;
}

int64_t core_crypto___alloc_from_bytes(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto___alloc_from_bytes", "src/core_crypto.ben", 108);
  BEN_TRACE_LINE(109);
  auto n = __ben_field_or_len(data);
  auto sz = n;
  if ((sz <= static_cast<int64_t>(0LL))) {
    sz = static_cast<int64_t>(1LL);
  }
  auto p = ben::ffi_alloc(sz);
  if ((p != static_cast<int64_t>(0LL))) {
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      ben::ffi_write_u8(p, i, (data[i] & static_cast<int64_t>(255LL)));
      i += static_cast<int64_t>(1LL);
    }
  }
  return p;
}

ben::Array<int64_t> core_crypto___read_to_bytes(int64_t ptr, int64_t n) {
  BEN_TRACE_FN("core_crypto___read_to_bytes", "src/core_crypto.ben", 122);
  BEN_TRACE_LINE(123);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(124);
  if (((ptr == static_cast<int64_t>(0LL)) || (n <= static_cast<int64_t>(0LL)))) {
    return out;
  }
  BEN_TRACE_LINE(126);
  {
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      out.push_back(ben::ffi_read_u8(ptr, i));
      i += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(131);
  return out;
}

int64_t core_crypto___alloc_cstr(const ben::String& s) {
  BEN_TRACE_FN("core_crypto___alloc_cstr", "src/core_crypto.ben", 133);
  BEN_TRACE_LINE(134);
  auto n = __ben_field_or_len(s);
  auto p = ben::ffi_alloc((n + static_cast<int64_t>(1LL)));
  if ((p != static_cast<int64_t>(0LL))) {
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      ben::ffi_write_u8(p, i, ben::str_byte_at(s, i));
      i += static_cast<int64_t>(1LL);
    }
    ben::ffi_write_u8(p, n, static_cast<int64_t>(0LL));
  }
  return p;
}

ben::String core_crypto___b64_tbl_char(int64_t idx) {
  BEN_TRACE_FN("core_crypto___b64_tbl_char", "src/core_crypto.ben", 146);
  BEN_TRACE_LINE(147);
  auto tbl = ben::String("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/");
  BEN_TRACE_LINE(148);
  return ben::str_from_byte(ben::str_byte_at(tbl, (idx & static_cast<int64_t>(63LL))));
}

ben::String core_crypto__base64_encode_bytes(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__base64_encode_bytes", "src/core_crypto.ben", 150);
  BEN_TRACE_LINE(151);
  auto n = __ben_field_or_len(data);
  BEN_TRACE_LINE(152);
  auto out = ben::String("");
  BEN_TRACE_LINE(153);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(154);
  while ((i < n)) {
    auto a = (data[i] & static_cast<int64_t>(255LL));
    int64_t b = static_cast<int64_t>(0LL);
    if (((i + static_cast<int64_t>(1LL)) < n)) {
      b = (data[(i + static_cast<int64_t>(1LL))] & static_cast<int64_t>(255LL));
    }
    int64_t c = static_cast<int64_t>(0LL);
    if (((i + static_cast<int64_t>(2LL)) < n)) {
      c = (data[(i + static_cast<int64_t>(2LL))] & static_cast<int64_t>(255LL));
    }
    auto triple = (((a << static_cast<int64_t>(16LL)) | (b << static_cast<int64_t>(8LL))) | c);
    out += core_crypto___b64_tbl_char(((triple >> static_cast<int64_t>(18LL)) & static_cast<int64_t>(63LL)));
    out += core_crypto___b64_tbl_char(((triple >> static_cast<int64_t>(12LL)) & static_cast<int64_t>(63LL)));
    if (((i + static_cast<int64_t>(1LL)) < n)) {
      out += core_crypto___b64_tbl_char(((triple >> static_cast<int64_t>(6LL)) & static_cast<int64_t>(63LL)));
    } else {
      out += ben::String("=");
    }
    if (((i + static_cast<int64_t>(2LL)) < n)) {
      out += core_crypto___b64_tbl_char((triple & static_cast<int64_t>(63LL)));
    } else {
      out += ben::String("=");
    }
    i += static_cast<int64_t>(3LL);
  }
  BEN_TRACE_LINE(174);
  return out;
}

int64_t core_crypto___b64_val(int64_t c) {
  BEN_TRACE_FN("core_crypto___b64_val", "src/core_crypto.ben", 176);
  BEN_TRACE_LINE(177);
  if (((c >= static_cast<int64_t>(65LL)) && (c <= static_cast<int64_t>(90LL)))) {
    return (c - static_cast<int64_t>(65LL));
  }
  BEN_TRACE_LINE(179);
  if (((c >= static_cast<int64_t>(97LL)) && (c <= static_cast<int64_t>(122LL)))) {
    return ((c - static_cast<int64_t>(97LL)) + static_cast<int64_t>(26LL));
  }
  BEN_TRACE_LINE(181);
  if (((c >= static_cast<int64_t>(48LL)) && (c <= static_cast<int64_t>(57LL)))) {
    return ((c - static_cast<int64_t>(48LL)) + static_cast<int64_t>(52LL));
  }
  BEN_TRACE_LINE(183);
  if (((c == static_cast<int64_t>(43LL)) || (c == static_cast<int64_t>(45LL)))) {
    return static_cast<int64_t>(62LL);
  }
  BEN_TRACE_LINE(185);
  if (((c == static_cast<int64_t>(47LL)) || (c == static_cast<int64_t>(95LL)))) {
    return static_cast<int64_t>(63LL);
  }
  BEN_TRACE_LINE(187);
  BEN_TRACE_LINE(187);
  return (-static_cast<int64_t>(1LL));
}

ben::Array<int64_t> core_crypto__base64_decode_bytes(const ben::String& s) {
  BEN_TRACE_FN("core_crypto__base64_decode_bytes", "src/core_crypto.ben", 189);
  BEN_TRACE_LINE(190);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(191);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(192);
  int64_t acc = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(193);
  int64_t bits = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(194);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(195);
  while ((i < n)) {
    auto c = ben::str_byte_at(s, i);
    if (((((c == static_cast<int64_t>(61LL)) || (c == static_cast<int64_t>(10LL))) || (c == static_cast<int64_t>(13LL))) || (c == static_cast<int64_t>(32LL)))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    auto v = core_crypto___b64_val(c);
    if ((v < static_cast<int64_t>(0LL))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    acc = ((acc << static_cast<int64_t>(6LL)) | v);
    bits += static_cast<int64_t>(6LL);
    if ((bits >= static_cast<int64_t>(8LL))) {
      bits -= static_cast<int64_t>(8LL);
      out.push_back(((acc >> bits) & static_cast<int64_t>(255LL)));
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(210);
  return out;
}

ben::Array<int64_t> core_crypto__random_bytes(int64_t n) {
  BEN_TRACE_FN("core_crypto__random_bytes", "src/core_crypto.ben", 213);
  BEN_TRACE_LINE(214);
  if ((n <= static_cast<int64_t>(0LL))) {
    return {};
  }
  BEN_TRACE_LINE(216);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(217);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(218);
  if ((hc != static_cast<int64_t>(0LL))) {
    {
      auto fn_rb = ben::ffi_dlsym(hc, ben::String("RAND_bytes"));
      if ((fn_rb != static_cast<int64_t>(0LL))) {
        auto buf = ben::ffi_alloc(n);
        if ((buf != static_cast<int64_t>(0LL))) {
          auto rc = ben::ffi_call2(fn_rb, buf, n);
          if ((rc == static_cast<int64_t>(1LL))) {
            out = core_crypto___read_to_bytes(buf, n);
          }
          ben::ffi_memset(buf, static_cast<int64_t>(0LL), n);
          ben::ffi_free(buf);
        }
      }
    }
  }
  BEN_TRACE_LINE(229);
  if ((__ben_field_or_len(out) == n)) {
    return out;
  }
  BEN_TRACE_LINE(232);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_read = ben::ffi_dlsym(h, ben::String("read"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    if ((((fn_open != static_cast<int64_t>(0LL)) && (fn_read != static_cast<int64_t>(0LL))) && (fn_close != static_cast<int64_t>(0LL)))) {
      auto fd_raw = ben::ffi_call2(fn_open, ben::ffi_cstr(ben::String("/dev/urandom")), static_cast<int64_t>(0LL));
      auto fd_u = (fd_raw & static_cast<int64_t>(4294967295LL));
      auto fd = fd_u;
      if ((fd_u >= static_cast<int64_t>(2147483648LL))) {
        fd = (fd_u - static_cast<int64_t>(4294967296LL));
      }
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto buf = ben::ffi_alloc(n);
        if ((buf != static_cast<int64_t>(0LL))) {
          int64_t off = static_cast<int64_t>(0LL);
          while ((off < n)) {
            auto r = ben::ffi_call3(fn_read, fd, (buf + off), (n - off));
            if ((r <= static_cast<int64_t>(0LL))) {
              break;
            }
            off += r;
          }
          out = core_crypto___read_to_bytes(buf, off);
          ben::ffi_memset(buf, static_cast<int64_t>(0LL), n);
          ben::ffi_free(buf);
        }
        (void)(ben::ffi_call1(fn_close, fd));
      }
    }
  }
  BEN_TRACE_LINE(256);
  while ((__ben_field_or_len(out) < n)) {
    out.push_back(((ben::time_unix_millis() + (__ben_field_or_len(out) * static_cast<int64_t>(73LL))) & static_cast<int64_t>(255LL)));
  }
  BEN_TRACE_LINE(258);
  return out;
}

int64_t core_crypto__random_u64() {
  BEN_TRACE_FN("core_crypto__random_u64", "src/core_crypto.ben", 260);
  BEN_TRACE_LINE(261);
  auto b = core_crypto__random_bytes(static_cast<int64_t>(8LL));
  BEN_TRACE_LINE(262);
  int64_t v = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(263);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(264);
  while (((i < static_cast<int64_t>(8LL)) && (i < __ben_field_or_len(b)))) {
    v = (v | ((b[i] & static_cast<int64_t>(255LL)) << (i * static_cast<int64_t>(8LL))));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(267);
  if ((v < static_cast<int64_t>(0LL))) {
    v = (static_cast<int64_t>(0LL) - v);
  }
  BEN_TRACE_LINE(269);
  return v;
}

ben::Array<int64_t> core_crypto__new_uuid_bytes() {
  BEN_TRACE_FN("core_crypto__new_uuid_bytes", "src/core_crypto.ben", 271);
  BEN_TRACE_LINE(272);
  auto b = core_crypto__random_bytes(static_cast<int64_t>(16LL));
  BEN_TRACE_LINE(273);
  if ((__ben_field_or_len(b) == static_cast<int64_t>(16LL))) {
    b.set(static_cast<int64_t>(6LL), ((b[static_cast<int64_t>(6LL)] & static_cast<int64_t>(15LL)) | static_cast<int64_t>(64LL)));
    b.set(static_cast<int64_t>(8LL), ((b[static_cast<int64_t>(8LL)] & static_cast<int64_t>(63LL)) | static_cast<int64_t>(128LL)));
  }
  BEN_TRACE_LINE(276);
  return b;
}

ben::String core_crypto__uuid_bytes_to_str(const ben::Array<int64_t>& b) {
  BEN_TRACE_FN("core_crypto__uuid_bytes_to_str", "src/core_crypto.ben", 278);
  BEN_TRACE_LINE(279);
  if ((__ben_field_or_len(b) < static_cast<int64_t>(16LL))) {
    return ben::String("00000000-0000-0000-0000-000000000000");
  }
  BEN_TRACE_LINE(281);
  auto h = core_crypto__bytes_to_hex(core_crypto__slice_bytes(b, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL)));
  BEN_TRACE_LINE(282);
  return (ben::to_str(ben::ben_slice(h, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL))) + ben::String("-") + ben::to_str(ben::ben_slice(h, static_cast<int64_t>(8LL), static_cast<int64_t>(12LL))) + ben::String("-") + ben::to_str(ben::ben_slice(h, static_cast<int64_t>(12LL), static_cast<int64_t>(16LL))) + ben::String("-") + ben::to_str(ben::ben_slice(h, static_cast<int64_t>(16LL), static_cast<int64_t>(20LL))) + ben::String("-") + ben::to_str(ben::ben_slice(h, static_cast<int64_t>(20LL), static_cast<int64_t>(32LL))));
}

ben::Array<int64_t> core_crypto__str_to_uuid_bytes(const ben::String& s) {
  BEN_TRACE_FN("core_crypto__str_to_uuid_bytes", "src/core_crypto.ben", 284);
  BEN_TRACE_LINE(285);
  auto clean = string__replace(string__replace(string__replace(s, ben::make_arr_or_tup(ben::String("-"), ben::String(""))), ben::make_arr_or_tup(ben::String("{"), ben::String(""))), ben::make_arr_or_tup(ben::String("}"), ben::String("")));
  BEN_TRACE_LINE(286);
  auto b = core_crypto__bytes_from_hex(clean);
  BEN_TRACE_LINE(287);
  while ((__ben_field_or_len(b) < static_cast<int64_t>(16LL))) {
    b.push_back(static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(289);
  return core_crypto__slice_bytes(b, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL));
}

ben::String core_crypto__new_uuid() {
  BEN_TRACE_FN("core_crypto__new_uuid", "src/core_crypto.ben", 291);
  BEN_TRACE_LINE(292);
  return core_crypto__uuid_bytes_to_str(core_crypto__new_uuid_bytes());
}

ben::Array<int64_t> core_crypto__sha256_bytes(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__sha256_bytes", "src/core_crypto.ben", 294);
  BEN_TRACE_LINE(295);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(296);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(297);
  if ((hc != static_cast<int64_t>(0LL))) {
    {
      auto fn_sha = ben::ffi_dlsym(hc, ben::String("SHA256"));
      if ((fn_sha != static_cast<int64_t>(0LL))) {
        auto in_p = core_crypto___alloc_from_bytes(data);
        auto md_p = ben::ffi_alloc(static_cast<int64_t>(32LL));
        if (((in_p != static_cast<int64_t>(0LL)) && (md_p != static_cast<int64_t>(0LL)))) {
          (void)(ben::ffi_call3(fn_sha, in_p, __ben_field_or_len(data), md_p));
          out = core_crypto___read_to_bytes(md_p, static_cast<int64_t>(32LL));
        }
        if ((in_p != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(in_p, static_cast<int64_t>(0LL), __ben_field_or_len(data));
          ben::ffi_free(in_p);
        }
        if ((md_p != static_cast<int64_t>(0LL))) {
          ben::ffi_free(md_p);
        }
      }
    }
  }
  BEN_TRACE_LINE(311);
  return out;
}

ben::Array<int64_t> core_crypto__sha512_bytes(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__sha512_bytes", "src/core_crypto.ben", 313);
  BEN_TRACE_LINE(314);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(315);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(316);
  if ((hc != static_cast<int64_t>(0LL))) {
    {
      auto fn_sha = ben::ffi_dlsym(hc, ben::String("SHA512"));
      if ((fn_sha != static_cast<int64_t>(0LL))) {
        auto in_p = core_crypto___alloc_from_bytes(data);
        auto md_p = ben::ffi_alloc(static_cast<int64_t>(64LL));
        if (((in_p != static_cast<int64_t>(0LL)) && (md_p != static_cast<int64_t>(0LL)))) {
          (void)(ben::ffi_call3(fn_sha, in_p, __ben_field_or_len(data), md_p));
          out = core_crypto___read_to_bytes(md_p, static_cast<int64_t>(64LL));
        }
        if ((in_p != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(in_p, static_cast<int64_t>(0LL), __ben_field_or_len(data));
          ben::ffi_free(in_p);
        }
        if ((md_p != static_cast<int64_t>(0LL))) {
          ben::ffi_free(md_p);
        }
      }
    }
  }
  BEN_TRACE_LINE(330);
  return out;
}

ben::Array<int64_t> core_crypto___hmac_algo(const ben::String& algo, const ben::Array<int64_t>& key, const ben::Array<int64_t>& data, int64_t out_len) {
  BEN_TRACE_FN("core_crypto___hmac_algo", "src/core_crypto.ben", 332);
  BEN_TRACE_LINE(333);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(334);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(335);
  if ((hc != static_cast<int64_t>(0LL))) {
    {
      auto fn_evp = ben::ffi_dlsym(hc, algo);
      auto fn_hmac = ben::ffi_dlsym(hc, ben::String("HMAC"));
      if (((fn_evp != static_cast<int64_t>(0LL)) && (fn_hmac != static_cast<int64_t>(0LL)))) {
        auto evp = ben::ffi_call0(fn_evp);
        auto kp = core_crypto___alloc_from_bytes(key);
        auto dp = core_crypto___alloc_from_bytes(data);
        auto md_p = ben::ffi_alloc(static_cast<int64_t>(64LL));
        auto len_p = ben::ffi_alloc(static_cast<int64_t>(8LL));
        if ((((((evp != static_cast<int64_t>(0LL)) && (kp != static_cast<int64_t>(0LL))) && (dp != static_cast<int64_t>(0LL))) && (md_p != static_cast<int64_t>(0LL))) && (len_p != static_cast<int64_t>(0LL)))) {
          ben::ffi_write_i32(len_p, static_cast<int64_t>(0LL), out_len);
          (void)(ben::ffi_call7(fn_hmac, evp, kp, __ben_field_or_len(key), dp, __ben_field_or_len(data), md_p, len_p));
          out = core_crypto___read_to_bytes(md_p, out_len);
        }
        if ((kp != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(kp, static_cast<int64_t>(0LL), __ben_field_or_len(key));
          ben::ffi_free(kp);
        }
        if ((dp != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(dp, static_cast<int64_t>(0LL), __ben_field_or_len(data));
          ben::ffi_free(dp);
        }
        if ((md_p != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(md_p, static_cast<int64_t>(0LL), static_cast<int64_t>(64LL));
          ben::ffi_free(md_p);
        }
        if ((len_p != static_cast<int64_t>(0LL))) {
          ben::ffi_free(len_p);
        }
      }
    }
  }
  BEN_TRACE_LINE(360);
  return out;
}

ben::Array<int64_t> core_crypto__hmac_sha1_bytes(const ben::Array<int64_t>& key, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__hmac_sha1_bytes", "src/core_crypto.ben", 362);
  BEN_TRACE_LINE(363);
  return core_crypto___hmac_algo(ben::String("EVP_sha1"), key, data, static_cast<int64_t>(20LL));
}

ben::Array<int64_t> core_crypto__hmac_sha256_bytes(const ben::Array<int64_t>& key, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__hmac_sha256_bytes", "src/core_crypto.ben", 365);
  BEN_TRACE_LINE(366);
  return core_crypto___hmac_algo(ben::String("EVP_sha256"), key, data, static_cast<int64_t>(32LL));
}

ben::Array<int64_t> core_crypto__hmac_sha512_bytes(const ben::Array<int64_t>& key, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__hmac_sha512_bytes", "src/core_crypto.ben", 368);
  BEN_TRACE_LINE(369);
  return core_crypto___hmac_algo(ben::String("EVP_sha512"), key, data, static_cast<int64_t>(64LL));
}

ben::Array<int64_t> core_crypto__argon2_derive(const ben::String& variant, const ben::Array<int64_t>& pass, const ben::Array<int64_t>& salt, int64_t iterations, int64_t mem_kib, int64_t lanes, int64_t out_len) {
  BEN_TRACE_FN("core_crypto__argon2_derive", "src/core_crypto.ben", 372);
  BEN_TRACE_LINE(373);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(374);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(375);
  if ((hc == static_cast<int64_t>(0LL))) {
    return out;
  }
  BEN_TRACE_LINE(377);
  {
    auto fn_fetch = ben::ffi_dlsym(hc, ben::String("EVP_KDF_fetch"));
    auto fn_new = ben::ffi_dlsym(hc, ben::String("EVP_KDF_CTX_new"));
    auto fn_free = ben::ffi_dlsym(hc, ben::String("EVP_KDF_CTX_free"));
    auto fn_kfree = ben::ffi_dlsym(hc, ben::String("EVP_KDF_free"));
    auto fn_derive = ben::ffi_dlsym(hc, ben::String("EVP_KDF_derive"));
    if ((((fn_fetch != static_cast<int64_t>(0LL)) && (fn_new != static_cast<int64_t>(0LL))) && (fn_derive != static_cast<int64_t>(0LL)))) {
      auto vbuf = core_crypto___alloc_cstr(variant);
      auto kdf = ben::ffi_call3(fn_fetch, static_cast<int64_t>(0LL), vbuf, static_cast<int64_t>(0LL));
      ben::ffi_free(vbuf);
      if ((kdf != static_cast<int64_t>(0LL))) {
        auto kctx = ben::ffi_call1(fn_new, kdf);
        if ((kctx != static_cast<int64_t>(0LL))) {
          auto params = ben::ffi_alloc((static_cast<int64_t>(40LL) * static_cast<int64_t>(7LL)));
          ben::ffi_memset(params, static_cast<int64_t>(0LL), (static_cast<int64_t>(40LL) * static_cast<int64_t>(7LL)));
          auto k_pass = core_crypto___alloc_cstr(ben::String("pass"));
          auto k_salt = core_crypto___alloc_cstr(ben::String("salt"));
          auto k_iter = core_crypto___alloc_cstr(ben::String("iter"));
          auto k_mem = core_crypto___alloc_cstr(ben::String("memcost"));
          auto k_lanes = core_crypto___alloc_cstr(ben::String("lanes"));
          auto k_threads = core_crypto___alloc_cstr(ben::String("threads"));
          auto v_pass = core_crypto___alloc_from_bytes(pass);
          auto v_salt = core_crypto___alloc_from_bytes(salt);
          auto b_iter = ben::ffi_alloc(static_cast<int64_t>(8LL));
          auto b_mem = ben::ffi_alloc(static_cast<int64_t>(8LL));
          auto b_lanes = ben::ffi_alloc(static_cast<int64_t>(8LL));
          auto b_threads = ben::ffi_alloc(static_cast<int64_t>(8LL));
          ben::ffi_write_i32(b_iter, static_cast<int64_t>(0LL), iterations);
          ben::ffi_write_i32(b_mem, static_cast<int64_t>(0LL), mem_kib);
          ben::ffi_write_i32(b_lanes, static_cast<int64_t>(0LL), lanes);
          ben::ffi_write_i32(b_threads, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(0LL), k_pass);
          ben::ffi_write_i32(params, static_cast<int64_t>(8LL), static_cast<int64_t>(5LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(16LL), v_pass);
          ben::ffi_write_i64(params, static_cast<int64_t>(24LL), __ben_field_or_len(pass));
          ben::ffi_write_i64(params, static_cast<int64_t>(40LL), k_salt);
          ben::ffi_write_i32(params, static_cast<int64_t>(48LL), static_cast<int64_t>(5LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(56LL), v_salt);
          ben::ffi_write_i64(params, static_cast<int64_t>(64LL), __ben_field_or_len(salt));
          ben::ffi_write_i64(params, static_cast<int64_t>(80LL), k_iter);
          ben::ffi_write_i32(params, static_cast<int64_t>(88LL), static_cast<int64_t>(2LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(96LL), b_iter);
          ben::ffi_write_i64(params, static_cast<int64_t>(104LL), static_cast<int64_t>(4LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(120LL), k_mem);
          ben::ffi_write_i32(params, static_cast<int64_t>(128LL), static_cast<int64_t>(2LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(136LL), b_mem);
          ben::ffi_write_i64(params, static_cast<int64_t>(144LL), static_cast<int64_t>(4LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(160LL), k_lanes);
          ben::ffi_write_i32(params, static_cast<int64_t>(168LL), static_cast<int64_t>(2LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(176LL), b_lanes);
          ben::ffi_write_i64(params, static_cast<int64_t>(184LL), static_cast<int64_t>(4LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(200LL), k_threads);
          ben::ffi_write_i32(params, static_cast<int64_t>(208LL), static_cast<int64_t>(2LL));
          ben::ffi_write_i64(params, static_cast<int64_t>(216LL), b_threads);
          ben::ffi_write_i64(params, static_cast<int64_t>(224LL), static_cast<int64_t>(4LL));
          auto out_p = ben::ffi_alloc(out_len);
          if ((out_p != static_cast<int64_t>(0LL))) {
            auto rc = ben::ffi_call4(fn_derive, kctx, out_p, out_len, params);
            if ((rc == static_cast<int64_t>(1LL))) {
              out = core_crypto___read_to_bytes(out_p, out_len);
            }
            ben::ffi_memset(out_p, static_cast<int64_t>(0LL), out_len);
            ben::ffi_free(out_p);
          }
          ben::ffi_memset(v_pass, static_cast<int64_t>(0LL), __ben_field_or_len(pass));
          ben::ffi_free(v_pass);
          ben::ffi_free(v_salt);
          ben::ffi_free(b_iter);
          ben::ffi_free(b_mem);
          ben::ffi_free(b_lanes);
          ben::ffi_free(b_threads);
          ben::ffi_free(k_pass);
          ben::ffi_free(k_salt);
          ben::ffi_free(k_iter);
          ben::ffi_free(k_mem);
          ben::ffi_free(k_lanes);
          ben::ffi_free(k_threads);
          ben::ffi_free(params);
          if ((fn_free != static_cast<int64_t>(0LL))) {
            (void)(ben::ffi_call1(fn_free, kctx));
          }
        }
        if ((fn_kfree != static_cast<int64_t>(0LL))) {
          (void)(ben::ffi_call1(fn_kfree, kdf));
        }
      }
    }
  }
  BEN_TRACE_LINE(465);
  return out;
}

int64_t core_crypto___rotl32(int64_t v, int64_t n) {
  BEN_TRACE_FN("core_crypto___rotl32", "src/core_crypto.ben", 468);
  BEN_TRACE_LINE(469);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(470);
  return (((u << n) | (u >> (static_cast<int64_t>(32LL) - n))) & static_cast<int64_t>(4294967295LL));
}

void core_crypto___qr(ben::Array<int64_t>& s, int64_t a, int64_t b, int64_t c, int64_t d) {
  BEN_TRACE_FN("core_crypto___qr", "src/core_crypto.ben", 472);
  BEN_TRACE_LINE(473);
  int64_t m32 = static_cast<int64_t>(4294967295LL);
  BEN_TRACE_LINE(474);
  s.set(a, ((s[a] + s[b]) & m32));
  BEN_TRACE_LINE(475);
  s.set(d, core_crypto___rotl32((s[d] ^ s[a]), static_cast<int64_t>(16LL)));
  BEN_TRACE_LINE(476);
  s.set(c, ((s[c] + s[d]) & m32));
  BEN_TRACE_LINE(477);
  s.set(b, core_crypto___rotl32((s[b] ^ s[c]), static_cast<int64_t>(12LL)));
  BEN_TRACE_LINE(478);
  s.set(a, ((s[a] + s[b]) & m32));
  BEN_TRACE_LINE(479);
  s.set(d, core_crypto___rotl32((s[d] ^ s[a]), static_cast<int64_t>(8LL)));
  BEN_TRACE_LINE(480);
  s.set(c, ((s[c] + s[d]) & m32));
  BEN_TRACE_LINE(481);
  s.set(b, core_crypto___rotl32((s[b] ^ s[c]), static_cast<int64_t>(7LL)));
  BEN_TRACE_LINE(482);
  ben::Unit{};
}

ben::Array<int64_t> core_crypto___chacha20_block(const ben::Array<int64_t>& key, const ben::Array<int64_t>& nonce, int64_t counter) {
  BEN_TRACE_FN("core_crypto___chacha20_block", "src/core_crypto.ben", 484);
  BEN_TRACE_LINE(485);
  int64_t m32 = static_cast<int64_t>(4294967295LL);
  BEN_TRACE_LINE(486);
  ben::Array<int64_t> init = ben::make_arr_or_tup(static_cast<int64_t>(0x61707865LL), static_cast<int64_t>(0x3320646eLL), static_cast<int64_t>(0x79622d32LL), static_cast<int64_t>(0x6b206574LL), core_crypto__read_u32_le(key, static_cast<int64_t>(0LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(4LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(8LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(12LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(16LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(20LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(24LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(28LL)), (counter & m32), core_crypto__read_u32_le(nonce, static_cast<int64_t>(0LL)), core_crypto__read_u32_le(nonce, static_cast<int64_t>(4LL)), core_crypto__read_u32_le(nonce, static_cast<int64_t>(8LL)));
  BEN_TRACE_LINE(493);
  ben::Array<int64_t> x;
  BEN_TRACE_LINE(494);
  { auto __ben_iter = init;
  for (const auto& v : __ben_iter) {
    x.push_back(v);
  } }
  BEN_TRACE_LINE(496);
  int64_t r = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(497);
  while ((r < static_cast<int64_t>(10LL))) {
    core_crypto___qr(x, static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(8LL), static_cast<int64_t>(12LL));
    core_crypto___qr(x, static_cast<int64_t>(1LL), static_cast<int64_t>(5LL), static_cast<int64_t>(9LL), static_cast<int64_t>(13LL));
    core_crypto___qr(x, static_cast<int64_t>(2LL), static_cast<int64_t>(6LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL));
    core_crypto___qr(x, static_cast<int64_t>(3LL), static_cast<int64_t>(7LL), static_cast<int64_t>(11LL), static_cast<int64_t>(15LL));
    core_crypto___qr(x, static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL));
    core_crypto___qr(x, static_cast<int64_t>(1LL), static_cast<int64_t>(6LL), static_cast<int64_t>(11LL), static_cast<int64_t>(12LL));
    core_crypto___qr(x, static_cast<int64_t>(2LL), static_cast<int64_t>(7LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL));
    core_crypto___qr(x, static_cast<int64_t>(3LL), static_cast<int64_t>(4LL), static_cast<int64_t>(9LL), static_cast<int64_t>(14LL));
    r += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(507);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(508);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(509);
  while ((i < static_cast<int64_t>(16LL))) {
    auto w = ((x[i] + init[i]) & m32);
    core_crypto__push_u32_le(out, w);
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(513);
  return out;
}

ben::Array<int64_t> core_crypto__chacha20_xor(const ben::Array<int64_t>& key, const ben::Array<int64_t>& nonce12, int64_t init_counter, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__chacha20_xor", "src/core_crypto.ben", 515);
  BEN_TRACE_LINE(516);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(517);
  auto ctr = init_counter;
  BEN_TRACE_LINE(518);
  int64_t off = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(519);
  auto n = __ben_field_or_len(data);
  BEN_TRACE_LINE(520);
  while ((off < n)) {
    auto blk = core_crypto___chacha20_block(key, nonce12, ctr);
    int64_t k = static_cast<int64_t>(0LL);
    while (((k < static_cast<int64_t>(64LL)) && ((off + k) < n))) {
      out.push_back(((data[(off + k)] ^ blk[k]) & static_cast<int64_t>(255LL)));
      k += static_cast<int64_t>(1LL);
    }
    off += static_cast<int64_t>(64LL);
    ctr += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(528);
  return out;
}

void core_crypto___salsa_qr(ben::Array<int64_t>& x, int64_t a, int64_t b, int64_t c, int64_t d) {
  BEN_TRACE_FN("core_crypto___salsa_qr", "src/core_crypto.ben", 531);
  BEN_TRACE_LINE(532);
  int64_t m32 = static_cast<int64_t>(4294967295LL);
  BEN_TRACE_LINE(533);
  x.set(b, (x[b] ^ core_crypto___rotl32(((x[a] + x[d]) & m32), static_cast<int64_t>(7LL))));
  BEN_TRACE_LINE(534);
  x.set(c, (x[c] ^ core_crypto___rotl32(((x[b] + x[a]) & m32), static_cast<int64_t>(9LL))));
  BEN_TRACE_LINE(535);
  x.set(d, (x[d] ^ core_crypto___rotl32(((x[c] + x[b]) & m32), static_cast<int64_t>(13LL))));
  BEN_TRACE_LINE(536);
  x.set(a, (x[a] ^ core_crypto___rotl32(((x[d] + x[c]) & m32), static_cast<int64_t>(18LL))));
  BEN_TRACE_LINE(537);
  ben::Unit{};
}

ben::Array<int64_t> core_crypto___salsa20_block(const ben::Array<int64_t>& key, const ben::Array<int64_t>& iv8, int64_t ctr_lo, int64_t ctr_hi) {
  BEN_TRACE_FN("core_crypto___salsa20_block", "src/core_crypto.ben", 539);
  BEN_TRACE_LINE(540);
  int64_t m32 = static_cast<int64_t>(4294967295LL);
  BEN_TRACE_LINE(541);
  ben::Array<int64_t> init = ben::make_arr_or_tup(static_cast<int64_t>(0x61707865LL), core_crypto__read_u32_le(key, static_cast<int64_t>(0LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(4LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(8LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(12LL)), static_cast<int64_t>(0x3320646eLL), core_crypto__read_u32_le(iv8, static_cast<int64_t>(0LL)), core_crypto__read_u32_le(iv8, static_cast<int64_t>(4LL)), (ctr_lo & m32), (ctr_hi & m32), static_cast<int64_t>(0x79622d32LL), core_crypto__read_u32_le(key, static_cast<int64_t>(16LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(20LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(24LL)), core_crypto__read_u32_le(key, static_cast<int64_t>(28LL)), static_cast<int64_t>(0x6b206574LL));
  BEN_TRACE_LINE(551);
  ben::Array<int64_t> x;
  BEN_TRACE_LINE(552);
  { auto __ben_iter = init;
  for (const auto& v : __ben_iter) {
    x.push_back(v);
  } }
  BEN_TRACE_LINE(554);
  int64_t r = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(555);
  while ((r < static_cast<int64_t>(10LL))) {
    core_crypto___salsa_qr(x, static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(8LL), static_cast<int64_t>(12LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(5LL), static_cast<int64_t>(9LL), static_cast<int64_t>(13LL), static_cast<int64_t>(1LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(2LL), static_cast<int64_t>(6LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(15LL), static_cast<int64_t>(3LL), static_cast<int64_t>(7LL), static_cast<int64_t>(11LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(2LL), static_cast<int64_t>(3LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(5LL), static_cast<int64_t>(6LL), static_cast<int64_t>(7LL), static_cast<int64_t>(4LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(10LL), static_cast<int64_t>(11LL), static_cast<int64_t>(8LL), static_cast<int64_t>(9LL));
    core_crypto___salsa_qr(x, static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), static_cast<int64_t>(14LL));
    r += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(565);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(566);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(567);
  while ((i < static_cast<int64_t>(16LL))) {
    auto w = ((x[i] + init[i]) & m32);
    core_crypto__push_u32_le(out, w);
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(571);
  return out;
}

StreamCipher core_crypto__stream_cipher_new(bool is_chacha, const ben::Array<int64_t>& raw_key32) {
  BEN_TRACE_FN("core_crypto__stream_cipher_new", "src/core_crypto.ben", 582);
  BEN_TRACE_LINE(583);
  auto key = raw_key32;
  BEN_TRACE_LINE(584);
  ben::Array<int64_t> nonce12;
  BEN_TRACE_LINE(585);
  ben::Array<int64_t> iv8 = ben::make_arr_or_tup(static_cast<int64_t>(0xe8LL), static_cast<int64_t>(0x30LL), static_cast<int64_t>(0x09LL), static_cast<int64_t>(0x4bLL), static_cast<int64_t>(0x97LL), static_cast<int64_t>(0x20LL), static_cast<int64_t>(0x5dLL), static_cast<int64_t>(0x2aLL));
  BEN_TRACE_LINE(586);
  if (is_chacha) {
    auto h = core_crypto__sha512_bytes(raw_key32);
    key = core_crypto__slice_bytes(h, static_cast<int64_t>(0LL), static_cast<int64_t>(32LL));
    nonce12 = core_crypto__slice_bytes(h, static_cast<int64_t>(32LL), static_cast<int64_t>(44LL));
  } else {
    key = core_crypto__sha256_bytes(raw_key32);
  }
  BEN_TRACE_LINE(592);
  return StreamCipher{is_chacha, ben::move(key), ben::move(nonce12), ben::move(iv8), static_cast<int64_t>(64LL), static_cast<int64_t>(0LL), {}};
}

ben::Array<int64_t> core_crypto__stream_cipher_xor(StreamCipher& sc, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__stream_cipher_xor", "src/core_crypto.ben", 594);
  BEN_TRACE_LINE(595);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(596);
  { auto __ben_iter = data;
  for (const auto& b : __ben_iter) {
    if ((sc.pos >= static_cast<int64_t>(64LL))) {
      if (sc.is_chacha) {
        sc.cur_block = core_crypto___chacha20_block(sc.key, sc.nonce12, sc.block_idx);
      } else {
        sc.cur_block = core_crypto___salsa20_block(sc.key, sc.iv8, sc.block_idx, static_cast<int64_t>(0LL));
      }
      sc.block_idx += static_cast<int64_t>(1LL);
      sc.pos = static_cast<int64_t>(0LL);
    }
    out.push_back(((b ^ sc.cur_block[sc.pos]) & static_cast<int64_t>(255LL)));
    sc.pos += static_cast<int64_t>(1LL);
  } }
  BEN_TRACE_LINE(606);
  return out;
}

ben::Array<int64_t> core_crypto__aes256_cbc_crypt(bool encrypt, const ben::Array<int64_t>& key, const ben::Array<int64_t>& iv16, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__aes256_cbc_crypt", "src/core_crypto.ben", 609);
  BEN_TRACE_LINE(610);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(611);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(612);
  if ((hc == static_cast<int64_t>(0LL))) {
    return out;
  }
  BEN_TRACE_LINE(614);
  {
    auto fn_new = ben::ffi_dlsym(hc, ben::String("EVP_CIPHER_CTX_new"));
    auto fn_free = ben::ffi_dlsym(hc, ben::String("EVP_CIPHER_CTX_free"));
    auto fn_aes = ben::ffi_dlsym(hc, ben::String("EVP_aes_256_cbc"));
    auto fn_init = ben::ffi_dlsym(hc, ben::String("EVP_CipherInit_ex"));
    auto fn_upd = ben::ffi_dlsym(hc, ben::String("EVP_CipherUpdate"));
    auto fn_fin = ben::ffi_dlsym(hc, ben::String("EVP_CipherFinal_ex"));
    if ((((((fn_new != static_cast<int64_t>(0LL)) && (fn_aes != static_cast<int64_t>(0LL))) && (fn_init != static_cast<int64_t>(0LL))) && (fn_upd != static_cast<int64_t>(0LL))) && (fn_fin != static_cast<int64_t>(0LL)))) {
      auto ctx = ben::ffi_call0(fn_new);
      auto cipher = ben::ffi_call0(fn_aes);
      auto kp = core_crypto___alloc_from_bytes(key);
      auto ivp = core_crypto___alloc_from_bytes(iv16);
      auto inp = core_crypto___alloc_from_bytes(data);
      auto cap = (__ben_field_or_len(data) + static_cast<int64_t>(32LL));
      auto outp = ben::ffi_alloc(cap);
      auto len1_p = ben::ffi_alloc(static_cast<int64_t>(8LL));
      auto len2_p = ben::ffi_alloc(static_cast<int64_t>(8LL));
      int64_t enc_flag = static_cast<int64_t>(0LL);
      if (encrypt) {
        enc_flag = static_cast<int64_t>(1LL);
      }
      if ((((ctx != static_cast<int64_t>(0LL)) && (cipher != static_cast<int64_t>(0LL))) && (outp != static_cast<int64_t>(0LL)))) {
        auto rc1 = ben::ffi_call6(fn_init, ctx, cipher, static_cast<int64_t>(0LL), kp, ivp, enc_flag);
        if ((rc1 == static_cast<int64_t>(1LL))) {
          ben::ffi_write_i32(len1_p, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
          auto rc2 = ben::ffi_call5(fn_upd, ctx, outp, len1_p, inp, __ben_field_or_len(data));
          auto l1 = ben::ffi_read_i32(len1_p, static_cast<int64_t>(0LL));
          ben::ffi_write_i32(len2_p, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
          auto rc3 = ben::ffi_call3(fn_fin, ctx, (outp + l1), len2_p);
          auto l2 = ben::ffi_read_i32(len2_p, static_cast<int64_t>(0LL));
          if (((rc2 == static_cast<int64_t>(1LL)) && (rc3 == static_cast<int64_t>(1LL)))) {
            out = core_crypto___read_to_bytes(outp, (l1 + l2));
          }
        }
      }
      if ((kp != static_cast<int64_t>(0LL))) {
        ben::ffi_memset(kp, static_cast<int64_t>(0LL), __ben_field_or_len(key));
        ben::ffi_free(kp);
      }
      if ((ivp != static_cast<int64_t>(0LL))) {
        ben::ffi_free(ivp);
      }
      if ((inp != static_cast<int64_t>(0LL))) {
        ben::ffi_memset(inp, static_cast<int64_t>(0LL), __ben_field_or_len(data));
        ben::ffi_free(inp);
      }
      if ((outp != static_cast<int64_t>(0LL))) {
        ben::ffi_memset(outp, static_cast<int64_t>(0LL), cap);
        ben::ffi_free(outp);
      }
      if ((len1_p != static_cast<int64_t>(0LL))) {
        ben::ffi_free(len1_p);
      }
      if ((len2_p != static_cast<int64_t>(0LL))) {
        ben::ffi_free(len2_p);
      }
      if (((ctx != static_cast<int64_t>(0LL)) && (fn_free != static_cast<int64_t>(0LL)))) {
        (void)(ben::ffi_call1(fn_free, ctx));
      }
    }
  }
  BEN_TRACE_LINE(662);
  return out;
}

ben::Array<int64_t> core_crypto__aes_kdf_rounds(const ben::Array<int64_t>& key32, const ben::Array<int64_t>& seed32, int64_t rounds) {
  BEN_TRACE_FN("core_crypto__aes_kdf_rounds", "src/core_crypto.ben", 664);
  BEN_TRACE_LINE(665);
  auto hc = core_crypto___open_crypto();
  BEN_TRACE_LINE(666);
  if ((hc == static_cast<int64_t>(0LL))) {
    return core_crypto__sha256_bytes(seed32);
  }
  BEN_TRACE_LINE(668);
  auto state = core_crypto__slice_bytes(seed32, static_cast<int64_t>(0LL), static_cast<int64_t>(32LL));
  BEN_TRACE_LINE(669);
  {
    auto fn_new = ben::ffi_dlsym(hc, ben::String("EVP_CIPHER_CTX_new"));
    auto fn_free = ben::ffi_dlsym(hc, ben::String("EVP_CIPHER_CTX_free"));
    auto fn_ecb = ben::ffi_dlsym(hc, ben::String("EVP_aes_256_ecb"));
    auto fn_init = ben::ffi_dlsym(hc, ben::String("EVP_EncryptInit_ex"));
    auto fn_pad = ben::ffi_dlsym(hc, ben::String("EVP_CIPHER_CTX_set_padding"));
    auto fn_upd = ben::ffi_dlsym(hc, ben::String("EVP_EncryptUpdate"));
    if (((((fn_new != static_cast<int64_t>(0LL)) && (fn_ecb != static_cast<int64_t>(0LL))) && (fn_init != static_cast<int64_t>(0LL))) && (fn_upd != static_cast<int64_t>(0LL)))) {
      auto ctx = ben::ffi_call0(fn_new);
      auto cipher = ben::ffi_call0(fn_ecb);
      auto kp = core_crypto___alloc_from_bytes(key32);
      auto buf = core_crypto___alloc_from_bytes(state);
      auto out_buf = ben::ffi_alloc(static_cast<int64_t>(64LL));
      auto len_p = ben::ffi_alloc(static_cast<int64_t>(8LL));
      if (((ctx != static_cast<int64_t>(0LL)) && (cipher != static_cast<int64_t>(0LL)))) {
        (void)(ben::ffi_call5(fn_init, ctx, cipher, static_cast<int64_t>(0LL), kp, static_cast<int64_t>(0LL)));
        if ((fn_pad != static_cast<int64_t>(0LL))) {
          (void)(ben::ffi_call2(fn_pad, ctx, static_cast<int64_t>(0LL)));
        }
        int64_t r = static_cast<int64_t>(0LL);
        while ((r < rounds)) {
          (void)(ben::ffi_call5(fn_upd, ctx, out_buf, len_p, buf, static_cast<int64_t>(32LL)));
          ben::ffi_memcpy(buf, out_buf, static_cast<int64_t>(32LL));
          r += static_cast<int64_t>(1LL);
        }
        state = core_crypto___read_to_bytes(buf, static_cast<int64_t>(32LL));
      }
      if ((kp != static_cast<int64_t>(0LL))) {
        ben::ffi_memset(kp, static_cast<int64_t>(0LL), static_cast<int64_t>(32LL));
        ben::ffi_free(kp);
      }
      if ((buf != static_cast<int64_t>(0LL))) {
        ben::ffi_free(buf);
      }
      if ((out_buf != static_cast<int64_t>(0LL))) {
        ben::ffi_free(out_buf);
      }
      if ((len_p != static_cast<int64_t>(0LL))) {
        ben::ffi_free(len_p);
      }
      if (((ctx != static_cast<int64_t>(0LL)) && (fn_free != static_cast<int64_t>(0LL)))) {
        (void)(ben::ffi_call1(fn_free, ctx));
      }
    }
  }
  BEN_TRACE_LINE(704);
  return core_crypto__sha256_bytes(state);
}

ben::Array<int64_t> core_crypto__gzip_compress(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__gzip_compress", "src/core_crypto.ben", 707);
  BEN_TRACE_LINE(708);
  auto hz = core_crypto___open_zlib();
  BEN_TRACE_LINE(709);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(710);
  if ((hz == static_cast<int64_t>(0LL))) {
    return out;
  }
  BEN_TRACE_LINE(712);
  {
    auto fn_ver = ben::ffi_dlsym(hz, ben::String("zlibVersion"));
    auto fn_init2 = ben::ffi_dlsym(hz, ben::String("deflateInit2_"));
    auto fn_def = ben::ffi_dlsym(hz, ben::String("deflate"));
    auto fn_end = ben::ffi_dlsym(hz, ben::String("deflateEnd"));
    if (((((fn_ver != static_cast<int64_t>(0LL)) && (fn_init2 != static_cast<int64_t>(0LL))) && (fn_def != static_cast<int64_t>(0LL))) && (fn_end != static_cast<int64_t>(0LL)))) {
      auto ver = ben::ffi_call0(fn_ver);
      auto strm = ben::ffi_alloc(static_cast<int64_t>(128LL));
      ben::ffi_memset(strm, static_cast<int64_t>(0LL), static_cast<int64_t>(128LL));
      auto rc = (ben::ffi_call8(fn_init2, strm, static_cast<int64_t>(6LL), static_cast<int64_t>(8LL), static_cast<int64_t>(31LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), ver, static_cast<int64_t>(112LL)) & static_cast<int64_t>(4294967295LL));
      if ((rc == static_cast<int64_t>(0LL))) {
        auto cap = (__ben_field_or_len(data) + static_cast<int64_t>(256LL));
        auto in_p = core_crypto___alloc_from_bytes(data);
        auto out_p = ben::ffi_alloc(cap);
        ben::ffi_write_i64(strm, static_cast<int64_t>(0LL), in_p);
        ben::ffi_write_i32(strm, static_cast<int64_t>(8LL), __ben_field_or_len(data));
        ben::ffi_write_i64(strm, static_cast<int64_t>(24LL), out_p);
        ben::ffi_write_i32(strm, static_cast<int64_t>(32LL), cap);
        auto drc = (ben::ffi_call2(fn_def, strm, static_cast<int64_t>(4LL)) & static_cast<int64_t>(4294967295LL));
        if ((drc == static_cast<int64_t>(1LL))) {
          auto total = ben::ffi_read_i64(strm, static_cast<int64_t>(40LL));
          out = core_crypto___read_to_bytes(out_p, total);
        }
        (void)(ben::ffi_call1(fn_end, strm));
        if ((in_p != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(in_p, static_cast<int64_t>(0LL), __ben_field_or_len(data));
          ben::ffi_free(in_p);
        }
        if ((out_p != static_cast<int64_t>(0LL))) {
          ben::ffi_free(out_p);
        }
      }
      ben::ffi_free(strm);
    }
  }
  BEN_TRACE_LINE(743);
  return out;
}

ben::Array<int64_t> core_crypto__gzip_decompress(const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_crypto__gzip_decompress", "src/core_crypto.ben", 745);
  BEN_TRACE_LINE(746);
  auto hz = core_crypto___open_zlib();
  BEN_TRACE_LINE(747);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(748);
  if (((hz == static_cast<int64_t>(0LL)) || data.empty())) {
    return out;
  }
  BEN_TRACE_LINE(750);
  {
    auto fn_ver = ben::ffi_dlsym(hz, ben::String("zlibVersion"));
    auto fn_init2 = ben::ffi_dlsym(hz, ben::String("inflateInit2_"));
    auto fn_inf = ben::ffi_dlsym(hz, ben::String("inflate"));
    auto fn_end = ben::ffi_dlsym(hz, ben::String("inflateEnd"));
    if (((((fn_ver != static_cast<int64_t>(0LL)) && (fn_init2 != static_cast<int64_t>(0LL))) && (fn_inf != static_cast<int64_t>(0LL))) && (fn_end != static_cast<int64_t>(0LL)))) {
      auto ver = ben::ffi_call0(fn_ver);
      auto strm = ben::ffi_alloc(static_cast<int64_t>(128LL));
      ben::ffi_memset(strm, static_cast<int64_t>(0LL), static_cast<int64_t>(128LL));
      auto rc = (ben::ffi_call4(fn_init2, strm, static_cast<int64_t>(31LL), ver, static_cast<int64_t>(112LL)) & static_cast<int64_t>(4294967295LL));
      if ((rc == static_cast<int64_t>(0LL))) {
        auto in_p = core_crypto___alloc_from_bytes(data);
        int64_t chunk_sz = static_cast<int64_t>(65536LL);
        auto out_p = ben::ffi_alloc(chunk_sz);
        ben::ffi_write_i64(strm, static_cast<int64_t>(0LL), in_p);
        ben::ffi_write_i32(strm, static_cast<int64_t>(8LL), __ben_field_or_len(data));
        auto done = false;
        while ((!done)) {
          ben::ffi_write_i64(strm, static_cast<int64_t>(24LL), out_p);
          ben::ffi_write_i32(strm, static_cast<int64_t>(32LL), chunk_sz);
          auto irc = (ben::ffi_call2(fn_inf, strm, static_cast<int64_t>(0LL)) & static_cast<int64_t>(4294967295LL));
          auto avail_out = ben::ffi_read_i32(strm, static_cast<int64_t>(32LL));
          auto have = (chunk_sz - avail_out);
          int64_t i = static_cast<int64_t>(0LL);
          while ((i < have)) {
            out.push_back(ben::ffi_read_u8(out_p, i));
            i += static_cast<int64_t>(1LL);
          }
          if ((irc == static_cast<int64_t>(1LL))) {
            done = true;
          } else {
            if (((irc != static_cast<int64_t>(0LL)) && (irc != static_cast<int64_t>(4294967291LL)))) {
              out = {};
              done = true;
            } else {
              if ((have == static_cast<int64_t>(0LL))) {
                done = true;
              }
            }
          }
        }
        (void)(ben::ffi_call1(fn_end, strm));
        if ((in_p != static_cast<int64_t>(0LL))) {
          ben::ffi_free(in_p);
        }
        if ((out_p != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(out_p, static_cast<int64_t>(0LL), chunk_sz);
          ben::ffi_free(out_p);
        }
      }
      ben::ffi_free(strm);
    }
  }
  BEN_TRACE_LINE(792);
  return out;
}

