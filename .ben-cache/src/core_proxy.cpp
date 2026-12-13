#include "ben_common.hpp"

int64_t core_proxy___read_exact(int64_t fn_read, int64_t fd, int64_t buf, int64_t want) {
  BEN_TRACE_FN("core_proxy___read_exact", "src/core_proxy.ben", 13);
  BEN_TRACE_LINE(14);
  int64_t got = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(15);
  while ((got < want)) {
    auto n = [&]() { return ben::ffi_call3(fn_read, fd, (buf + got), (want - got));
}();
    if ((n <= static_cast<int64_t>(0LL))) {
      return got;
    }
    got += n;
  }
  BEN_TRACE_LINE(21);
  return got;
}

bool core_proxy___write_all(int64_t fn_write, int64_t fd, int64_t buf, int64_t len) {
  BEN_TRACE_FN("core_proxy___write_all", "src/core_proxy.ben", 23);
  BEN_TRACE_LINE(24);
  int64_t sent = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(25);
  while ((sent < len)) {
    auto n = [&]() { return ben::ffi_call3(fn_write, fd, (buf + sent), (len - sent));
}();
    if ((n <= static_cast<int64_t>(0LL))) {
      return false;
    }
    sent += n;
  }
  BEN_TRACE_LINE(31);
  return true;
}

bool core_proxy___write_native_msg(int64_t fn_write, const ben::String& payload) {
  BEN_TRACE_FN("core_proxy___write_native_msg", "src/core_proxy.ben", 33);
  BEN_TRACE_LINE(34);
  auto plen = __ben_field_or_len(payload);
  BEN_TRACE_LINE(35);
  auto buf = [&]() { return ben::ffi_alloc((static_cast<int64_t>(4LL) + plen));
}();
  BEN_TRACE_LINE(37);
  if ((buf == static_cast<int64_t>(0LL))) {
    return false;
  }
  BEN_TRACE_LINE(39);
  {
    ben::ffi_write_u8(buf, static_cast<int64_t>(0LL), (plen & static_cast<int64_t>(255LL)));
    ben::ffi_write_u8(buf, static_cast<int64_t>(1LL), ((plen >> static_cast<int64_t>(8LL)) & static_cast<int64_t>(255LL)));
    ben::ffi_write_u8(buf, static_cast<int64_t>(2LL), ((plen >> static_cast<int64_t>(16LL)) & static_cast<int64_t>(255LL)));
    ben::ffi_write_u8(buf, static_cast<int64_t>(3LL), ((plen >> static_cast<int64_t>(24LL)) & static_cast<int64_t>(255LL)));
  }
  BEN_TRACE_LINE(44);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(45);
  while ((i < plen)) {
    auto b = ben::str_byte_at(payload, i);
    {
      ben::ffi_write_u8(buf, (static_cast<int64_t>(4LL) + i), b);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(50);
  auto ok = core_proxy___write_all(fn_write, static_cast<int64_t>(1LL), buf, (static_cast<int64_t>(4LL) + plen));
  BEN_TRACE_LINE(51);
  {
    ben::ffi_free(buf);
  }
  BEN_TRACE_LINE(53);
  return ok;
}

ben::String core_proxy___read_native_msg(int64_t fn_read) {
  BEN_TRACE_FN("core_proxy___read_native_msg", "src/core_proxy.ben", 55);
  BEN_TRACE_LINE(56);
  auto hdr = [&]() { return ben::ffi_alloc(static_cast<int64_t>(4LL));
}();
  BEN_TRACE_LINE(58);
  if ((hdr == static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(60);
  auto got = core_proxy___read_exact(fn_read, static_cast<int64_t>(0LL), hdr, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(61);
  if ((got < static_cast<int64_t>(4LL))) {
    {
      ben::ffi_free(hdr);
    }
    return ben::String("");
  }
  BEN_TRACE_LINE(65);
  auto b0 = [&]() { return ben::ffi_read_u8(hdr, static_cast<int64_t>(0LL));
}();
  BEN_TRACE_LINE(67);
  auto b1 = [&]() { return ben::ffi_read_u8(hdr, static_cast<int64_t>(1LL));
}();
  BEN_TRACE_LINE(69);
  auto b2 = [&]() { return ben::ffi_read_u8(hdr, static_cast<int64_t>(2LL));
}();
  BEN_TRACE_LINE(71);
  auto b3 = [&]() { return ben::ffi_read_u8(hdr, static_cast<int64_t>(3LL));
}();
  BEN_TRACE_LINE(73);
  {
    ben::ffi_free(hdr);
  }
  BEN_TRACE_LINE(75);
  auto plen = (((b0 + (b1 << static_cast<int64_t>(8LL))) + (b2 << static_cast<int64_t>(16LL))) + (b3 << static_cast<int64_t>(24LL)));
  BEN_TRACE_LINE(76);
  if (((plen <= static_cast<int64_t>(0LL)) || (plen > static_cast<int64_t>(1048576LL)))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(78);
  auto pbuf = [&]() { return ben::ffi_alloc((plen + static_cast<int64_t>(1LL)));
}();
  BEN_TRACE_LINE(80);
  if ((pbuf == static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(82);
  auto pgot = core_proxy___read_exact(fn_read, static_cast<int64_t>(0LL), pbuf, plen);
  BEN_TRACE_LINE(83);
  if ((pgot < plen)) {
    {
      ben::ffi_free(pbuf);
    }
    return ben::String("");
  }
  BEN_TRACE_LINE(87);
  auto out = [&]() { ben::ffi_write_u8(pbuf, plen, static_cast<int64_t>(0LL));
return ben::ffi_read_cstr(pbuf);
}();
  BEN_TRACE_LINE(90);
  {
    ben::ffi_free(pbuf);
  }
  BEN_TRACE_LINE(92);
  return out;
}

int64_t core_proxy___connect_latch() {
  BEN_TRACE_FN("core_proxy___connect_latch", "src/core_proxy.ben", 94);
  BEN_TRACE_LINE(95);
  ben::Array<ben::String> candidates;
  BEN_TRACE_LINE(96);
  auto xrd = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String(""));
  BEN_TRACE_LINE(97);
  if ((!xrd.empty())) {
    candidates.push_back((ben::to_str(xrd) + ben::String("/io.github.benwbooth.Latch.BrowserServer")));
    candidates.push_back((ben::to_str(xrd) + ben::String("/app/org.keepassxc.KeePassXC/org.keepassxc.KeePassXC.BrowserServer")));
    candidates.push_back((ben::to_str(xrd) + ben::String("/org.keepassxc.KeePassXC.BrowserServer")));
  }
  BEN_TRACE_LINE(101);
  candidates.push_back(ben::String("/tmp/io.github.benwbooth.Latch.BrowserServer"));
  BEN_TRACE_LINE(102);
  candidates.push_back(ben::String("/tmp/org.keepassxc.KeePassXC.BrowserServer"));
  BEN_TRACE_LINE(103);
  { auto __ben_iter = candidates;
  for (const auto& p : __ben_iter) {
    if (fs__path_exists(p)) {
      auto fd = net__unix_connect(p, static_cast<int64_t>(250LL));
      if ((fd >= static_cast<int64_t>(0LL))) {
        return fd;
      }
    }
  } }
  BEN_TRACE_LINE(108);
  return (-static_cast<int64_t>(1LL));
}

ben::String core_proxy___extract_action(const ben::String& payload) {
  BEN_TRACE_FN("core_proxy___extract_action", "src/core_proxy.ben", 110);
  BEN_TRACE_LINE(111);
  auto key = ben::String("\"action\"");
  BEN_TRACE_LINE(112);
  auto idx = string__index_of(payload, key);
  BEN_TRACE_LINE(113);
  if ((idx < static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(115);
  auto rest = ben::ben_slice(payload, (idx + __ben_field_or_len(key)), static_cast<int64_t>(payload.size()));
  BEN_TRACE_LINE(116);
  auto q1 = string__index_of(rest, ben::String("\""));
  BEN_TRACE_LINE(117);
  if ((q1 < static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(119);
  auto after_q1 = ben::ben_slice(rest, (q1 + static_cast<int64_t>(1LL)), static_cast<int64_t>(rest.size()));
  BEN_TRACE_LINE(120);
  auto q2 = string__index_of(after_q1, ben::String("\""));
  BEN_TRACE_LINE(121);
  if ((q2 < static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(123);
  return ben::ben_slice(after_q1, static_cast<int64_t>(0LL), q2);
}

int64_t core_proxy__run_proxy() {
  BEN_TRACE_FN("core_proxy__run_proxy", "src/core_proxy.ben", 125);
  BEN_TRACE_LINE(126);
  auto h = [&]() { return ben::ffi_dlopen(ben::String("libc.so.6"));
}();
  BEN_TRACE_LINE(128);
  if ((h == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(130);
  auto fn_read = [&]() { return ben::ffi_dlsym(h, ben::String("read"));
}();
  BEN_TRACE_LINE(132);
  auto fn_write = [&]() { return ben::ffi_dlsym(h, ben::String("write"));
}();
  BEN_TRACE_LINE(134);
  if (((fn_read == static_cast<int64_t>(0LL)) || (fn_write == static_cast<int64_t>(0LL)))) {
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(137);
  int64_t sock_fd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(138);
  while (true) {
    auto payload = core_proxy___read_native_msg(fn_read);
    if (payload.empty()) {
      break;
    }
    if ((sock_fd < static_cast<int64_t>(0LL))) {
      sock_fd = core_proxy___connect_latch();
    }
    if ((sock_fd < static_cast<int64_t>(0LL))) {
      auto act = core_proxy___extract_action(payload);
      auto err_json = json__obj(ben::make_arr_or_tup(json__kv(ben::String("action"), act), json__kv(ben::String("errorCode"), ben::String("5")), json__kv(ben::String("error"), ben::String("Latch is not running or browser integration is disabled."))));
      if ((!core_proxy___write_native_msg(fn_write, err_json))) {
        break;
      }
      continue;
    }
    auto w = net__unix_write(sock_fd, payload);
    if ((w <= static_cast<int64_t>(0LL))) {
      net__unix_close(sock_fd);
      sock_fd = (-static_cast<int64_t>(1LL));
      auto act = core_proxy___extract_action(payload);
      auto err_json = json__obj(ben::make_arr_or_tup(json__kv(ben::String("action"), act), json__kv(ben::String("errorCode"), ben::String("5")), json__kv(ben::String("error"), ben::String("Latch browser connection closed."))));
      if ((!core_proxy___write_native_msg(fn_write, err_json))) {
        break;
      }
      continue;
    }
    auto reply = net__net_read(sock_fd, static_cast<int64_t>(65536LL));
    if (reply.empty()) {
      net__unix_close(sock_fd);
      sock_fd = (-static_cast<int64_t>(1LL));
      break;
    }
    if ((!core_proxy___write_native_msg(fn_write, reply))) {
      break;
    }
  }
  BEN_TRACE_LINE(175);
  if ((sock_fd >= static_cast<int64_t>(0LL))) {
    net__unix_close(sock_fd);
  }
  BEN_TRACE_LINE(177);
  return static_cast<int64_t>(0LL);
}

