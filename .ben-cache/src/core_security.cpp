#include "ben_common.hpp"

void core_security__harden_process() {
  BEN_TRACE_FN("core_security__harden_process", "src/core_security.ben", 10);
  BEN_TRACE_LINE(11);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_prctl = ben::ffi_dlsym(h, ben::String("prctl"));
    if ((fn_prctl != static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call5(fn_prctl, static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
    }
    auto fn_setrlimit = ben::ffi_dlsym(h, ben::String("setrlimit"));
    if ((fn_setrlimit != static_cast<int64_t>(0LL))) {
      auto rl = ben::ffi_alloc(static_cast<int64_t>(16LL));
      if ((rl != static_cast<int64_t>(0LL))) {
        ben::ffi_memset(rl, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL));
        (void)(ben::ffi_call2(fn_setrlimit, static_cast<int64_t>(4LL), rl));
        ben::ffi_free(rl);
      }
    }
  }
  BEN_TRACE_LINE(25);
  ben::Unit{};
}

void core_security__ensure_private_dir(const ben::String& dir) {
  BEN_TRACE_FN("core_security__ensure_private_dir", "src/core_security.ben", 27);
  BEN_TRACE_LINE(28);
  (void)(fs__mkdir_p(dir));
  BEN_TRACE_LINE(29);
  (void)(fs__chmod(dir, static_cast<int64_t>(448LL)));
  BEN_TRACE_LINE(30);
  ben::Unit{};
}

ben::Result<ben::Array<int64_t>, IoError> core_security__read_file_bytes(const ben::String& path) {
  BEN_TRACE_FN("core_security__read_file_bytes", "src/core_security.ben", 32);
  BEN_TRACE_LINE(33);
  if ((!fs__path_exists(path))) {
    return __ben_try_err((ben::String("file not found: ") + ben::to_str(path)));
  }
  BEN_TRACE_LINE(35);
  ben::Array<int64_t> out;
  BEN_TRACE_LINE(36);
  auto ok = false;
  BEN_TRACE_LINE(37);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_lseek = ben::ffi_dlsym(h, ben::String("lseek"));
    auto fn_read = ben::ffi_dlsym(h, ben::String("read"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    if (((((fn_open != static_cast<int64_t>(0LL)) && (fn_lseek != static_cast<int64_t>(0LL))) && (fn_read != static_cast<int64_t>(0LL))) && (fn_close != static_cast<int64_t>(0LL)))) {
      auto fd_raw = ben::ffi_call2(fn_open, ben::ffi_cstr(path), static_cast<int64_t>(0LL));
      auto fd_u = (fd_raw & static_cast<int64_t>(4294967295LL));
      auto fd = fd_u;
      if ((fd_u >= static_cast<int64_t>(2147483648LL))) {
        fd = (fd_u - static_cast<int64_t>(4294967296LL));
      }
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto sz = ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(2LL));
        (void)(ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
        if ((sz >= static_cast<int64_t>(0LL))) {
          if ((sz == static_cast<int64_t>(0LL))) {
            ok = true;
          } else {
            auto buf = ben::ffi_alloc(sz);
            if ((buf != static_cast<int64_t>(0LL))) {
              int64_t off = static_cast<int64_t>(0LL);
              while ((off < sz)) {
                auto n = ben::ffi_call3(fn_read, fd, (buf + off), (sz - off));
                if ((n <= static_cast<int64_t>(0LL))) {
                  break;
                }
                off += n;
              }
              int64_t i = static_cast<int64_t>(0LL);
              while ((i < off)) {
                out.push_back(ben::ffi_read_u8(buf, i));
                i += static_cast<int64_t>(1LL);
              }
              ben::ffi_memset(buf, static_cast<int64_t>(0LL), sz);
              ben::ffi_free(buf);
              ok = true;
            }
          }
        }
        (void)(ben::ffi_call1(fn_close, fd));
      }
    }
  }
  BEN_TRACE_LINE(72);
  if ((!ok)) {
    return __ben_try_err((ben::String("read failed: ") + ben::to_str(path)));
  }
  BEN_TRACE_LINE(74);
  return out;
}

ben::Result<ben::Unit, IoError> core_security__write_bytes_atomic_private(const ben::String& path, const ben::Array<int64_t>& data) {
  BEN_TRACE_FN("core_security__write_bytes_atomic_private", "src/core_security.ben", 76);
  BEN_TRACE_LINE(77);
  auto parent = fs__parent_dir(path);
  BEN_TRACE_LINE(78);
  if (((!parent.empty()) && (parent != ben::String(".")))) {
    (void)((fs__mkdir_p(parent)).unwrap());
  }
  BEN_TRACE_LINE(80);
  auto base = fs__basename(path);
  BEN_TRACE_LINE(81);
  auto r = core_crypto__random_u64();
  BEN_TRACE_LINE(82);
  auto tmp = (ben::to_str(parent) + ben::String("/.") + ben::to_str(base) + ben::String(".latch-tmp-") + ben::to_str(r));
  BEN_TRACE_LINE(83);
  auto ok = false;
  BEN_TRACE_LINE(84);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_write = ben::ffi_dlsym(h, ben::String("write"));
    auto fn_fsync = ben::ffi_dlsym(h, ben::String("fsync"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    auto fn_rename = ben::ffi_dlsym(h, ben::String("rename"));
    if (((((fn_open != static_cast<int64_t>(0LL)) && (fn_write != static_cast<int64_t>(0LL))) && (fn_close != static_cast<int64_t>(0LL))) && (fn_rename != static_cast<int64_t>(0LL)))) {
      auto fd_raw = ben::ffi_call3(fn_open, ben::ffi_cstr(tmp), static_cast<int64_t>(577LL), static_cast<int64_t>(384LL));
      auto fd_u = (fd_raw & static_cast<int64_t>(4294967295LL));
      auto fd = fd_u;
      if ((fd_u >= static_cast<int64_t>(2147483648LL))) {
        fd = (fd_u - static_cast<int64_t>(4294967296LL));
      }
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto n = __ben_field_or_len(data);
        auto written_ok = true;
        if ((n > static_cast<int64_t>(0LL))) {
          auto buf = ben::ffi_alloc(n);
          if ((buf != static_cast<int64_t>(0LL))) {
            int64_t i = static_cast<int64_t>(0LL);
            while ((i < n)) {
              ben::ffi_write_u8(buf, i, (data[i] & static_cast<int64_t>(255LL)));
              i += static_cast<int64_t>(1LL);
            }
            int64_t off = static_cast<int64_t>(0LL);
            while ((off < n)) {
              auto w = ben::ffi_call3(fn_write, fd, (buf + off), (n - off));
              if ((w <= static_cast<int64_t>(0LL))) {
                written_ok = false;
                break;
              }
              off += w;
            }
            ben::ffi_memset(buf, static_cast<int64_t>(0LL), n);
            ben::ffi_free(buf);
          } else {
            written_ok = false;
          }
        }
        if ((fn_fsync != static_cast<int64_t>(0LL))) {
          (void)(ben::ffi_call1(fn_fsync, fd));
        }
        (void)(ben::ffi_call1(fn_close, fd));
        if (written_ok) {
          auto rr = (ben::ffi_call2(fn_rename, ben::ffi_cstr(tmp), ben::ffi_cstr(path)) & static_cast<int64_t>(4294967295LL));
          if ((rr == static_cast<int64_t>(0LL))) {
            ok = true;
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(126);
  if ((!ok)) {
    (void)(fs__remove_file(tmp));
    return __ben_try_err((ben::String("atomic write failed: ") + ben::to_str(path)));
  }
  BEN_TRACE_LINE(129);
  return ben::Unit{};
}

ben::Result<ben::Unit, IoError> core_security__write_text_atomic_private(const ben::String& path, const ben::String& content) {
  BEN_TRACE_FN("core_security__write_text_atomic_private", "src/core_security.ben", 131);
  BEN_TRACE_LINE(132);
  ben::Array<int64_t> data;
  BEN_TRACE_LINE(133);
  auto n = __ben_field_or_len(content);
  BEN_TRACE_LINE(134);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(135);
  while ((i < n)) {
    data.push_back(ben::str_byte_at(content, i));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(138);
  return core_security__write_bytes_atomic_private(path, data);
}

void core_security__zeroize_bytes(ben::Array<int64_t>& b) {
  BEN_TRACE_FN("core_security__zeroize_bytes", "src/core_security.ben", 140);
  BEN_TRACE_LINE(141);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(142);
  while ((i < __ben_field_or_len(b))) {
    b.set(i, static_cast<int64_t>(0LL));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(145);
  ben::Unit{};
}

void core_security__backup_vault_file(const ben::String& vault_path, const ben::String& label, int64_t keep) {
  BEN_TRACE_FN("core_security__backup_vault_file", "src/core_security.ben", 147);
  BEN_TRACE_LINE(148);
  if ((!fs__path_exists(vault_path))) {
    return;
  }
  BEN_TRACE_LINE(150);
  auto dir = core_paths__backups_dir();
  BEN_TRACE_LINE(151);
  core_security__ensure_private_dir(dir);
  BEN_TRACE_LINE(152);
  auto base = fs__basename(vault_path);
  BEN_TRACE_LINE(153);
  auto stem = ben::move(base);
  BEN_TRACE_LINE(154);
  if (ben::str_ends_with(stem, ben::String(".kdbx"))) {
    stem = ben::ben_slice(stem, static_cast<int64_t>(0LL), (__ben_field_or_len(stem) - static_cast<int64_t>(5LL)));
  }
  BEN_TRACE_LINE(156);
  auto ts = ben::time_unix_secs();
  BEN_TRACE_LINE(157);
  auto dest = (ben::to_str(dir) + ben::String("/") + ben::to_str(stem) + ben::String("-") + ben::to_str(ts) + ben::String("-") + ben::to_str(label) + ben::String(".kdbx"));
  BEN_TRACE_LINE(158);
  ben::Array<int64_t> empty_b;
  BEN_TRACE_LINE(159);
  auto bytes = ben::or_else(core_security__read_file_bytes(vault_path), empty_b);
  BEN_TRACE_LINE(160);
  if ((!bytes.empty())) {
    (void)(core_security__write_bytes_atomic_private(dest, bytes));
  }
  BEN_TRACE_LINE(163);
  auto items = fs__list_dir(dir);
  BEN_TRACE_LINE(164);
  ben::Array<ben::String> matching;
  BEN_TRACE_LINE(165);
  auto pfx = (ben::to_str(stem) + ben::String("-"));
  BEN_TRACE_LINE(166);
  { auto __ben_iter = items;
  for (const auto& name : __ben_iter) {
    if ((ben::str_starts_with(name, pfx) && ben::str_ends_with(name, ben::String(".kdbx")))) {
      matching.push_back(name);
    }
  } }
  BEN_TRACE_LINE(169);
  if ((__ben_field_or_len(matching) > keep)) {
    auto drop_n = (__ben_field_or_len(matching) - keep);
    int64_t idx = static_cast<int64_t>(0LL);
    while ((idx < drop_n)) {
      (void)(fs__remove_file((ben::to_str(dir) + ben::String("/") + ben::to_str(matching[idx]))));
      idx += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(175);
  ben::Unit{};
}

