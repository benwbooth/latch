#include "ben_common.hpp"

ben::Array<AutoTypeStep> core_autotype__parse_sequence(const ben::String& seq, const Entry& e) {
  BEN_TRACE_FN("core_autotype__parse_sequence", "src/core_autotype.ben", 24);
  BEN_TRACE_LINE(25);
  ben::Array<AutoTypeStep> steps;
  BEN_TRACE_LINE(26);
  auto literal = ben::String("");
  BEN_TRACE_LINE(27);
  auto n = __ben_field_or_len(seq);
  BEN_TRACE_LINE(28);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(29);
  while ((i < n)) {
    auto c = ben::str_byte_at(seq, i);
    if ((c == static_cast<int64_t>(123LL))) {
      auto end_rel = string__index_of(ben::ben_slice(seq, (i + static_cast<int64_t>(1LL)), static_cast<int64_t>(seq.size())), ben::String("}"));
      if ((end_rel >= static_cast<int64_t>(0LL))) {
        auto tok = ben::ben_slice(seq, (i + static_cast<int64_t>(1LL)), ((i + static_cast<int64_t>(1LL)) + end_rel));
        auto up = tok.trim().to_upper();
        if ((!literal.empty())) {
          steps.push_back(AutoTypeStep{ben::String("text"), literal, static_cast<int64_t>(0LL)});
          literal = ben::String("");
        }
        if ((up == ben::String("USERNAME"))) {
          steps.push_back(AutoTypeStep{ben::String("text"), e.username, static_cast<int64_t>(0LL)});
        } else {
          if ((up == ben::String("PASSWORD"))) {
            steps.push_back(AutoTypeStep{ben::String("text"), e.password, static_cast<int64_t>(0LL)});
          } else {
            if ((up == ben::String("TITLE"))) {
              steps.push_back(AutoTypeStep{ben::String("text"), e.title, static_cast<int64_t>(0LL)});
            } else {
              if ((up == ben::String("URL"))) {
                steps.push_back(AutoTypeStep{ben::String("text"), e.url, static_cast<int64_t>(0LL)});
              } else {
                if ((up == ben::String("NOTES"))) {
                  steps.push_back(AutoTypeStep{ben::String("text"), e.notes, static_cast<int64_t>(0LL)});
                } else {
                  if ((up == ben::String("TOTP"))) {
                    auto tc = core_vault__vault_entry_totp(e);
                    if (tc.is_some()) {
                      steps.push_back(AutoTypeStep{ben::String("text"), tc.unwrap().code, static_cast<int64_t>(0LL)});
                    }
                  } else {
                    if ((up == ben::String("TAB"))) {
                      steps.push_back(AutoTypeStep{ben::String("key"), ben::String("Tab"), static_cast<int64_t>(0LL)});
                    } else {
                      if (((up == ben::String("ENTER")) || (up == ben::String("RETURN")))) {
                        steps.push_back(AutoTypeStep{ben::String("key"), ben::String("Return"), static_cast<int64_t>(0LL)});
                      } else {
                        if ((up == ben::String("SPACE"))) {
                          steps.push_back(AutoTypeStep{ben::String("key"), ben::String("space"), static_cast<int64_t>(0LL)});
                        } else {
                          if (((up == ben::String("BACKSPACE")) || (up == ben::String("BS")))) {
                            steps.push_back(AutoTypeStep{ben::String("key"), ben::String("BackSpace"), static_cast<int64_t>(0LL)});
                          } else {
                            if (((up == ben::String("DELETE")) || (up == ben::String("DEL")))) {
                              steps.push_back(AutoTypeStep{ben::String("key"), ben::String("Delete"), static_cast<int64_t>(0LL)});
                            } else {
                              if (((up == ben::String("ESC")) || (up == ben::String("ESCAPE")))) {
                                steps.push_back(AutoTypeStep{ben::String("key"), ben::String("Escape"), static_cast<int64_t>(0LL)});
                              } else {
                                if ((up == ben::String("CLEARFIELD"))) {
                                  steps.push_back(AutoTypeStep{ben::String("clear"), ben::String(""), static_cast<int64_t>(0LL)});
                                } else {
                                  if (ben::str_starts_with(up, ben::String("DELAY "))) {
                                    auto ms = string__parse_i64(ben::ben_slice(up, static_cast<int64_t>(6LL), static_cast<int64_t>(up.size())).trim(), static_cast<int64_t>(100LL));
                                    steps.push_back(AutoTypeStep{ben::String("delay"), ben::String(""), ms});
                                  } else {
                                    if (ben::str_starts_with(up, ben::String("S:"))) {
                                      auto fname = ben::ben_slice(tok, static_cast<int64_t>(2LL), static_cast<int64_t>(tok.size()));
                                      { auto __ben_iter = e.custom_fields;
                                      for (const auto& cf : __ben_iter) {
                                        if ((cf.key == fname)) {
                                          steps.push_back(AutoTypeStep{ben::String("text"), cf.value, static_cast<int64_t>(0LL)});
                                          break;
                                        }
                                      } }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
        i = ((i + end_rel) + static_cast<int64_t>(2LL));
        continue;
      }
    }
    literal += ben::str_from_byte(c);
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(80);
  if ((!literal.empty())) {
    steps.push_back(AutoTypeStep{ben::String("text"), ben::move(literal), static_cast<int64_t>(0LL)});
  }
  BEN_TRACE_LINE(82);
  return steps;
}

bool core_autotype__has_portal_restore_token() {
  BEN_TRACE_FN("core_autotype__has_portal_restore_token", "src/core_autotype.ben", 84);
  BEN_TRACE_LINE(85);
  auto p = core_paths__portal_restore_token_path();
  BEN_TRACE_LINE(86);
  if ((!fs__path_exists(p))) {
    return false;
  }
  BEN_TRACE_LINE(88);
  auto raw = ben::or_else(fs__read_text(p), ben::String(""));
  BEN_TRACE_LINE(89);
  return (!raw.trim().empty());
}

bool core_autotype__authorize_portal() {
  BEN_TRACE_FN("core_autotype__authorize_portal", "src/core_autotype.ben", 91);
  BEN_TRACE_LINE(93);
  if ((!process__which(ben::String("busctl")).empty())) {
    auto res = process__run_cmd(ben::String("busctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("introspect"), ben::String("org.freedesktop.portal.Desktop"), ben::String("/org/freedesktop/portal/desktop")));
    if (static_cast<bool>(res)) {
      auto p = core_paths__portal_restore_token_path();
      (void)(core_security__write_text_atomic_private(p, (ben::String("portal-authorized-") + ben::to_str(ben::time_unix_secs()))));
      return true;
    }
  }
  BEN_TRACE_LINE(99);
  return false;
}

void core_autotype__record_autotype_history(const ben::String& window_title, const ben::String& entry_uuid) {
  BEN_TRACE_FN("core_autotype__record_autotype_history", "src/core_autotype.ben", 101);
  BEN_TRACE_LINE(102);
  auto p = core_paths__autotype_history_path();
  BEN_TRACE_LINE(103);
  core_security__ensure_private_dir(fs__parent_dir(p));
  BEN_TRACE_LINE(104);
  ben::Array<ben::String> lines;
  BEN_TRACE_LINE(105);
  if (fs__path_exists(p)) {
    auto raw = ben::or_else(fs__read_text(p), ben::String(""));
    auto jv = core_json__parse_json(raw);
    if ((core_json__j_kind(jv) == ben::String("obj"))) {
      { auto __ben_iter = core_json__j_keys(jv);
      for (const auto& k : __ben_iter) {
        if ((k != window_title)) {
          auto val = core_json__j_str_or(core_json__j_get(jv, k), ben::String(""));
          if ((!val.empty())) {
            lines.push_back((ben::to_str(json__quote(k)) + ben::String(":") + ben::to_str(json__quote(val))));
          }
        }
      } }
    }
  }
  BEN_TRACE_LINE(114);
  lines.push_back((ben::to_str(json__quote(window_title)) + ben::String(":") + ben::to_str(json__quote(entry_uuid))));
  BEN_TRACE_LINE(115);
  (void)(core_security__write_text_atomic_private(p, (ben::String("{") + ben::to_str(ben::str_join(lines, ben::String(","))) + ben::String("}"))));
  BEN_TRACE_LINE(116);
  ben::Unit{};
}

void core_autotype___sleep_ms(int64_t ms) {
  BEN_TRACE_FN("core_autotype___sleep_ms", "src/core_autotype.ben", 118);
  BEN_TRACE_LINE(119);
  if ((ms <= static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(121);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_us = ben::ffi_dlsym(h, ben::String("usleep"));
    if ((fn_us != static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call1(fn_us, (ms * static_cast<int64_t>(1000LL))));
    }
  }
  BEN_TRACE_LINE(126);
  ben::Unit{};
}

ben::String core_autotype__perform_autotype(const Entry& e, const ben::String& mode, const ben::String& default_seq, int64_t delay_ms) {
  BEN_TRACE_FN("core_autotype__perform_autotype", "src/core_autotype.ben", 128);
  BEN_TRACE_LINE(129);
  auto seq = default_seq;
  BEN_TRACE_LINE(130);
  if ((!e.autotype_sequence.empty())) {
    seq = e.autotype_sequence;
  }
  BEN_TRACE_LINE(132);
  if ((mode == ben::String("pass"))) {
    seq = ben::String("{PASSWORD}");
  } else {
    if ((mode == ben::String("user"))) {
      seq = ben::String("{USERNAME}");
    } else {
      if ((mode == ben::String("totp"))) {
        seq = ben::String("{TOTP}");
      } else {
        if ((mode == ben::String("login"))) {
          seq = ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}");
        } else {
          if ((mode == ben::String("user_enter"))) {
            seq = ben::String("{USERNAME}{ENTER}");
          } else {
            if ((mode == ben::String("pass_enter"))) {
              seq = ben::String("{PASSWORD}{ENTER}");
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(145);
  if ((delay_ms > static_cast<int64_t>(0LL))) {
    core_autotype___sleep_ms(delay_ms);
  }
  BEN_TRACE_LINE(148);
  auto steps = core_autotype__parse_sequence(seq, e);
  BEN_TRACE_LINE(149);
  auto wtype_bin = process__which(ben::String("wtype"));
  BEN_TRACE_LINE(150);
  auto ydotool_bin = process__which(ben::String("ydotool"));
  BEN_TRACE_LINE(151);
  auto xdotool_bin = process__which(ben::String("xdotool"));
  BEN_TRACE_LINE(152);
  { auto __ben_iter = steps;
  for (const auto& st : __ben_iter) {
    if ((st.kind == ben::String("delay"))) {
      core_autotype___sleep_ms(st.delay_ms);
    } else {
      if (((st.kind == ben::String("text")) && (!st.val.empty()))) {
        if ((!wtype_bin.empty())) {
          (void)(process__run_cmd(wtype_bin, [&]() { auto _v0 = st.val; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
        } else {
          if ((!xdotool_bin.empty())) {
            (void)(process__run_cmd(xdotool_bin, ben::make_arr_or_tup(ben::String("type"), ben::String("--clearmodifiers"), ben::String("--"), st.val)));
          } else {
            if ((!ydotool_bin.empty())) {
              (void)(process__run_cmd(ydotool_bin, ben::make_arr_or_tup(ben::String("type"), ben::String("--"), st.val)));
            }
          }
        }
      } else {
        if ((st.kind == ben::String("key"))) {
          if ((!wtype_bin.empty())) {
            (void)(process__run_cmd(wtype_bin, ben::make_arr_or_tup(ben::String("-k"), st.val)));
          } else {
            if ((!xdotool_bin.empty())) {
              (void)(process__run_cmd(xdotool_bin, ben::make_arr_or_tup(ben::String("key"), st.val)));
            }
          }
        }
      }
    }
  } }
  BEN_TRACE_LINE(167);
  core_autotype__record_autotype_history(e.title, e.uuid);
  BEN_TRACE_LINE(168);
  return (ben::String("Typed ") + ben::to_str(__ben_field_or_len(steps)) + ben::String(" Auto-Type step(s) for ") + ben::to_str(e.title) + ben::String("."));
}

ben::Array<ShortcutInfo> core_autotype__list_global_shortcuts() {
  BEN_TRACE_FN("core_autotype__list_global_shortcuts", "src/core_autotype.ben", 170);
  BEN_TRACE_LINE(171);
  return ben::make_arr_or_tup(ShortcutInfo{ben::String("autotype"), ben::String("Quick Auto-Type Picker"), ben::String("Super+P")}, ShortcutInfo{ben::String("type-login"), ben::String("Auto-Type Username & Password"), ben::String("Not set")}, ShortcutInfo{ben::String("lock"), ben::String("Lock Latch Vault"), ben::String("Super+K")});
}

