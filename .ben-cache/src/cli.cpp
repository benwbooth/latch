#include "ben_common.hpp"

ben::String cli__cli_usage() {
  BEN_TRACE_FN("cli__cli_usage", "src/cli.ben", 18);
  BEN_TRACE_LINE(19);
  return ben::String("Latch — KeePass-compatible password manager with native cloud sync\n\nGUI Usage:\n  latch [OPTIONS] [VAULT.kdbx]\n    --background          Start hidden in the system tray\n    --autotype [QUERY]    Open the Quick Auto-Type picker\n    --type login|user|pass\n                          Open Quick Auto-Type picker in a preset typing mode\n    --lock                Lock the open vault immediately\n    --restart             Restart the running Latch as this binary\n    --sample              Open with built-in sample vault\n    --screenshot FILE     Render window off-screen and save PNG/PPM\n\nCLI Commands:\n  latch init <VAULT.kdbx> [--name NAME] [--keyfile FILE]\n                        Create a new KDBX 4 (Argon2id + ChaCha20) vault\n  latch ls [--group NAME] [--dates] [--json]\n                        List entries in your vault\n  latch find <QUERY> [--json]\n                        Search entries by title, username, URL, or tag\n  latch show <QUERY> [--reveal] [--json]\n                        Show entry details (and live 2FA code if present)\n  latch get <QUERY> [--field password|username|url|totp|notes]\n                        Print a single field (defaults to password)\n  latch copy <QUERY> [--field password|username|totp]\n                        Copy a secret to the clipboard safely\n  latch totp <QUERY>    Print live 2FA TOTP code & seconds remaining\n  latch code [SITE] [MINUTES]\n                        Print the newest sign-in code emailed or texted\n  latch add <TITLE> [--user U] [--url URL] [--notes N] [--totp URI]\n                    [--group G] [--tags a,b] [--generate] [--password P]\n                        Add a new entry\n  latch rm <QUERY> [--permanent]\n                        Move an entry to Recycle Bin (or delete permanently)\n  latch gen [--style random|passphrase|pronounceable|pin|hex|pattern]\n            [--length 24] [--no-symbols] [--no-lookalikes]\n            [--words 6] [--sep -] [--pattern 'W-W-dddd-s'] [--json]\n                        Generate a custom password in any style\n  latch history <QUERY> [--reveal] [--json]\n                        Show saved old version history of an entry\n  latch sync            Sync linked vault with Hearth Hub / rclone cloud\n  latch remotes         List configured Hearth Hub / rclone cloud drives\n  latch autotype [Q]    Trigger Quick Auto-Type picker\n  latch browser-install [brave|chrome|firefox|…]\n                        Install Latch and KeePassXC-Browser desktop connections\n  latch lock            Lock running Latch GUI vault\n\nGlobal CLI Flags:\n  -v, --vault PATH      Vault .kdbx path (default: $LATCH_VAULT or last opened)\n  -k, --keyfile PATH    Keyfile path (default: $LATCH_KEYFILE or saved recent)\n  --json                Machine-readable JSON output\n");
}

bool cli__is_cli_subcommand(const ben::String& cmd) {
  BEN_TRACE_FN("cli__is_cli_subcommand", "src/cli.ben", 21);
  BEN_TRACE_LINE(22);
  auto cmds = ben::make_arr_or_tup(ben::String("ls"), ben::String("list"), ben::String("find"), ben::String("search"), ben::String("show"), ben::String("get"), ben::String("copy"), ben::String("cp"), ben::String("totp"), ben::String("otp"), ben::String("code"), ben::String("add"), ben::String("rm"), ben::String("delete"), ben::String("gen"), ben::String("generate"), ben::String("history"), ben::String("sync"), ben::String("init"), ben::String("remotes"), ben::String("browser-install"), ben::String("autotype"), ben::String("lock"), ben::String("help"));
  BEN_TRACE_LINE(28);
  { auto __ben_iter = cmds;
  for (const auto& c : __ben_iter) {
    if ((c == cmd)) {
      return true;
    }
  } }
  BEN_TRACE_LINE(31);
  return false;
}

CliFlags cli__parse_cli_flags(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli__parse_cli_flags", "src/cli.ben", 64);
  BEN_TRACE_LINE(65);
  auto f = CliFlags{ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String("-"), ben::String(""), ben::String(""), ben::String(""), ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, false, false, false, false, false, false, false, false, false, {}};
  BEN_TRACE_LINE(96);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(97);
  auto n = __ben_field_or_len(args);
  BEN_TRACE_LINE(98);
  while ((i < n)) {
    auto a = args[i];
    if ((((a == ben::String("-v")) || (a == ben::String("--vault"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
      i += static_cast<int64_t>(1LL);
      f.vault_path = args[i];
    } else {
      if ((((a == ben::String("-k")) || (a == ben::String("--keyfile"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
        i += static_cast<int64_t>(1LL);
        f.keyfile = args[i];
      } else {
        if ((((a == ben::String("-g")) || (a == ben::String("--group"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
          i += static_cast<int64_t>(1LL);
          f.group = args[i];
        } else {
          if ((((a == ben::String("-f")) || (a == ben::String("--field"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
            i += static_cast<int64_t>(1LL);
            f.field = args[i];
          } else {
            if (((((a == ben::String("-u")) || (a == ben::String("--user"))) || (a == ben::String("--username"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
              i += static_cast<int64_t>(1LL);
              f.user = args[i];
            } else {
              if (((a == ben::String("--url")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                i += static_cast<int64_t>(1LL);
                f.url = args[i];
              } else {
                if (((a == ben::String("--notes")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                  i += static_cast<int64_t>(1LL);
                  f.notes = args[i];
                } else {
                  if ((((a == ben::String("--totp")) || (a == ben::String("--otp"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
                    i += static_cast<int64_t>(1LL);
                    f.totp = args[i];
                  } else {
                    if (((a == ben::String("--tags")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                      i += static_cast<int64_t>(1LL);
                      f.tags = args[i];
                    } else {
                      if (((a == ben::String("--name")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                        i += static_cast<int64_t>(1LL);
                        f.name = args[i];
                      } else {
                        if ((((a == ben::String("-p")) || (a == ben::String("--password"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
                          i += static_cast<int64_t>(1LL);
                          f.password = args[i];
                        } else {
                          if ((((a == ben::String("--sep")) || (a == ben::String("--separator"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
                            i += static_cast<int64_t>(1LL);
                            f.sep = args[i];
                          } else {
                            if (((a == ben::String("--style")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                              i += static_cast<int64_t>(1LL);
                              f.style = args[i];
                            } else {
                              if (((a == ben::String("--custom-symbols")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                                i += static_cast<int64_t>(1LL);
                                f.custom_symbols = args[i];
                              } else {
                                if (((a == ben::String("--exclude")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                                  i += static_cast<int64_t>(1LL);
                                  f.exclude = args[i];
                                } else {
                                  if (((a == ben::String("--pattern")) && ((i + static_cast<int64_t>(1LL)) < n))) {
                                    i += static_cast<int64_t>(1LL);
                                    f.pattern = args[i];
                                  } else {
                                    if ((((a == ben::String("-l")) || (a == ben::String("--length"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
                                      i += static_cast<int64_t>(1LL);
                                      f.opt_len = string__parse_i64(args[i], static_cast<int64_t>(0LL));
                                    } else {
                                      if ((((a == ben::String("-w")) || (a == ben::String("--words"))) && ((i + static_cast<int64_t>(1LL)) < n))) {
                                        i += static_cast<int64_t>(1LL);
                                        f.words = string__parse_i64(args[i], static_cast<int64_t>(0LL));
                                      } else {
                                        if ((a == ben::String("--json"))) {
                                          f.json_out = true;
                                        } else {
                                          if ((a == ben::String("--dates"))) {
                                            f.dates = true;
                                          } else {
                                            if ((a == ben::String("--reveal"))) {
                                              f.reveal = true;
                                            } else {
                                              if ((a == ben::String("--permanent"))) {
                                                f.permanent = true;
                                              } else {
                                                if ((a == ben::String("--generate"))) {
                                                  f.generate = true;
                                                } else {
                                                  if ((a == ben::String("--auto-submit"))) {
                                                    f.auto_submit = true;
                                                  } else {
                                                    if (((a == ben::String("--passphrase")) || (a == ben::String("-P")))) {
                                                      f.passphrase = true;
                                                    } else {
                                                      if ((a == ben::String("--no-symbols"))) {
                                                        f.no_symbols = true;
                                                      } else {
                                                        if ((a == ben::String("--no-lookalikes"))) {
                                                          f.no_lookalikes = true;
                                                        } else {
                                                          if (((a == ben::String("-h")) || (a == ben::String("--help")))) {
                                                            f.help_req = true;
                                                          } else {
                                                            if ((!ben::str_starts_with(a, ben::String("-")))) {
                                                              f.pos.push_back(a);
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
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(177);
  return f;
}

ben::String cli___read_secret_prompt(const ben::String& prompt) {
  BEN_TRACE_FN("cli___read_secret_prompt", "src/cli.ben", 179);
  BEN_TRACE_LINE(180);
  auto env_pw = env__get_env_or(ben::String("LATCH_PASSWORD"), ben::String(""));
  BEN_TRACE_LINE(181);
  if ((!env_pw.empty())) {
    return env_pw;
  }
  BEN_TRACE_LINE(184);
  auto line = ben::String("");
  BEN_TRACE_LINE(185);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_isatty = ben::ffi_dlsym(h, ben::String("isatty"));
    if (((fn_isatty != static_cast<int64_t>(0LL)) && (ben::ffi_call1(fn_isatty, static_cast<int64_t>(0LL)) != static_cast<int64_t>(0LL)))) {
      auto fn_write = ben::ffi_dlsym(h, ben::String("write"));
      if ((fn_write != static_cast<int64_t>(0LL))) {
        (void)(ben::ffi_call3(fn_write, static_cast<int64_t>(2LL), ben::ffi_cstr(prompt), __ben_field_or_len(prompt)));
      }
    }
    auto fn_read = ben::ffi_dlsym(h, ben::String("read"));
    if ((fn_read != static_cast<int64_t>(0LL))) {
      auto buf = ben::ffi_alloc(static_cast<int64_t>(512LL));
      if ((buf != static_cast<int64_t>(0LL))) {
        int64_t pos = static_cast<int64_t>(0LL);
        while ((pos < static_cast<int64_t>(511LL))) {
          auto n = ben::ffi_call3(fn_read, static_cast<int64_t>(0LL), (buf + pos), static_cast<int64_t>(1LL));
          if ((n <= static_cast<int64_t>(0LL))) {
            break;
          }
          auto b = ben::ffi_read_u8(buf, pos);
          if (((b == static_cast<int64_t>(10LL)) || (b == static_cast<int64_t>(13LL)))) {
            break;
          }
          pos += static_cast<int64_t>(1LL);
        }
        int64_t i = static_cast<int64_t>(0LL);
        while ((i < pos)) {
          line += ben::str_from_byte(ben::ffi_read_u8(buf, i));
          i += static_cast<int64_t>(1LL);
        }
        ben::ffi_memset(buf, static_cast<int64_t>(0LL), static_cast<int64_t>(512LL));
        ben::ffi_free(buf);
      }
    }
  }
  BEN_TRACE_LINE(211);
  return line;
}

Vault cli___open_or_sample_vault(const CliFlags& f) {
  BEN_TRACE_FN("cli___open_or_sample_vault", "src/cli.ben", 213);
  BEN_TRACE_LINE(214);
  if ((f.vault_path.empty() && (env__get_env_or(ben::String("LATCH_SAMPLE"), ben::String("")) == ben::String("1")))) {
    return core_vault__vault_sample();
  }
  BEN_TRACE_LINE(216);
  auto vp = f.vault_path;
  BEN_TRACE_LINE(217);
  if (vp.empty()) {
    vp = env__get_env_or(ben::String("LATCH_VAULT"), ben::String(""));
  }
  BEN_TRACE_LINE(219);
  auto st = core_config__settings_load();
  BEN_TRACE_LINE(220);
  if ((vp.empty() && (!st.recent_vaults.empty()))) {
    vp = ben::get_idx<0>(st.recent_vaults).path;
  }
  BEN_TRACE_LINE(222);
  auto kf = f.keyfile;
  BEN_TRACE_LINE(223);
  if (kf.empty()) {
    kf = env__get_env_or(ben::String("LATCH_KEYFILE"), ben::String(""));
  }
  BEN_TRACE_LINE(226);
  if (((!vp.empty()) && fs__path_exists(vp))) {
    auto pw = cli___read_secret_prompt((ben::String("Master password for ") + ben::to_str(fs__basename(vp)) + ben::String(": ")));
    if (((!pw.empty()) || (!kf.empty()))) {
      auto res = core_vault__vault_open(vp, pw, kf);
      if (static_cast<bool>(res)) {
        return res.unwrap();
      }
    }
  }
  BEN_TRACE_LINE(232);
  return core_vault__vault_sample();
}

ben::String cli___entry_to_json(const Entry& e, bool reveal) {
  BEN_TRACE_FN("cli___entry_to_json", "src/cli.ben", 234);
  BEN_TRACE_LINE(235);
  auto pw_s = ben::String("••••••••");
  BEN_TRACE_LINE(236);
  if (reveal) {
    pw_s = e.password;
  }
  BEN_TRACE_LINE(238);
  ben::Array<ben::String> fields = ben::make_arr_or_tup(json__kv(ben::String("uuid"), e.uuid), json__kv(ben::String("title"), e.title), json__kv(ben::String("username"), e.username), json__kv(ben::String("password"), pw_s), json__kv(ben::String("url"), e.url), json__kv(ben::String("group"), e.group_name), json__kv_bool(ben::String("favorite"), e.favorite), json__kv_bool(ben::String("has_totp"), (!e.totp_uri.trim().empty())));
  BEN_TRACE_LINE(248);
  return json__obj(fields);
}

int64_t cli___run_gen(const CliFlags& f) {
  BEN_TRACE_FN("cli___run_gen", "src/cli.ben", 250);
  BEN_TRACE_LINE(251);
  auto style = f.style.trim().to_lower();
  BEN_TRACE_LINE(252);
  if (style.empty()) {
    if (f.passphrase) {
      style = ben::String("passphrase");
    } else {
      if ((!f.pattern.empty())) {
        style = ben::String("pattern");
      } else {
        style = ben::String("random");
      }
    }
  }
  BEN_TRACE_LINE(260);
  auto pw = ben::String("");
  BEN_TRACE_LINE(261);
  if ((style == ben::String("passphrase"))) {
    auto w = f.words;
    if ((w <= static_cast<int64_t>(0LL))) {
      w = static_cast<int64_t>(6LL);
    }
    pw = core_generator__generate_passphrase(PassphraseOptions{ben::move(w), f.sep, true, ben::String("title"), true, false});
  } else {
    if ((style == ben::String("pronounceable"))) {
      pw = core_generator__generate_pronounceable(PronounceableOptions{static_cast<int64_t>(3LL), static_cast<int64_t>(6LL), f.sep, true, true});
    } else {
      if ((style == ben::String("pin"))) {
        auto l = f.opt_len;
        if ((l <= static_cast<int64_t>(0LL))) {
          l = static_cast<int64_t>(6LL);
        }
        pw = core_generator__generate_pin(l);
      } else {
        if ((style == ben::String("hex"))) {
          auto l = f.opt_len;
          if ((l <= static_cast<int64_t>(0LL))) {
            l = static_cast<int64_t>(64LL);
          }
          pw = core_generator__generate_hex(l, false);
        } else {
          if ((style == ben::String("pattern"))) {
            auto pat = f.pattern;
            if (pat.empty()) {
              pat = ben::String("W-W-dddd-s");
            }
            pw = core_generator__generate_pattern(pat);
          } else {
            auto l = f.opt_len;
            if ((l <= static_cast<int64_t>(0LL))) {
              l = static_cast<int64_t>(24LL);
            }
            pw = core_generator__generate_password(PasswordOptions{ben::move(l), true, true, true, (!f.no_symbols), f.no_lookalikes, true, f.custom_symbols, f.exclude});
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(312);
  if (f.json_out) {
    auto sinfo = core_generator__evaluate_strength(pw);
    ben::print(json__obj(ben::make_arr_or_tup(json__kv(ben::String("password"), pw), json__kv(ben::String("style"), style), json__kv_int(ben::String("entropy_bits"), sinfo.entropy_bits), json__kv_int(ben::String("score"), sinfo.score), json__kv(ben::String("label"), sinfo.label))));
  } else {
    ben::print(pw);
  }
  BEN_TRACE_LINE(323);
  return static_cast<int64_t>(0LL);
}

int64_t cli__run_cli(const ben::String& cmd, const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli__run_cli", "src/cli.ben", 325);
  BEN_TRACE_LINE(326);
  auto f = cli__parse_cli_flags(args);
  BEN_TRACE_LINE(327);
  if ((f.help_req || (cmd == ben::String("help")))) {
    ben::print(cli__cli_usage());
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(331);
  if (((cmd == ben::String("gen")) || (cmd == ben::String("generate")))) {
    return cli___run_gen(f);
  }
  BEN_TRACE_LINE(334);
  if ((cmd == ben::String("init"))) {
    if (f.pos.empty()) {
      ben::print(ben::String("latch: init requires a <VAULT.kdbx> path"));
      return static_cast<int64_t>(1LL);
    }
    auto vp = ben::get_idx<0>(f.pos);
    auto vname = f.name;
    if (vname.empty()) {
      vname = ben::String("Personal Vault");
    }
    auto pw = f.password;
    if (pw.empty()) {
      pw = cli___read_secret_prompt((ben::String("Master password for ") + ben::to_str(vp) + ben::String(": ")));
    }
    auto res = core_vault__vault_create(vp, vname, pw, f.keyfile);
    if ((!static_cast<bool>(res))) {
      ben::print((ben::String("latch: failed to create vault at ") + ben::to_str(vp)));
      return static_cast<int64_t>(1LL);
    }
    ben::print((ben::String("Created KDBX 4 vault \"") + ben::to_str(vname) + ben::String("\" at ") + ben::to_str(vp)));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(352);
  if ((cmd == ben::String("remotes"))) {
    auto rems = core_cloud_sync__list_remotes();
    if (f.json_out) {
      ben::Array<ben::String> items;
      { auto __ben_iter = rems;
      for (const auto& r : __ben_iter) {
        items.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("name"), r.name), json__kv(ben::String("display_name"), r.display_name), json__kv(ben::String("backend"), r.backend), json__kv(ben::String("summary"), r.summary))));
      } }
      ben::print(json__arr(items));
    } else {
      if (rems.empty()) {
        ben::print(ben::String("No Hearth Hub or rclone cloud remotes configured."));
      } else {
        { auto __ben_iter = rems;
        for (const auto& r : __ben_iter) {
          ben::print((ben::to_str(r.name) + ben::String("\t") + ben::to_str(r.display_name) + ben::String("\t") + ben::to_str(r.summary)));
        } }
      }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(372);
  if ((cmd == ben::String("code"))) {
    auto site = ben::String("");
    if ((__ben_field_or_len(f.pos) >= static_cast<int64_t>(1LL))) {
      site = ben::get_idx<0>(f.pos);
    }
    int64_t mins = static_cast<int64_t>(10LL);
    if ((__ben_field_or_len(f.pos) >= static_cast<int64_t>(2LL))) {
      mins = string__parse_i64(ben::get_idx<1>(f.pos), static_cast<int64_t>(10LL));
    }
    auto got = core_services__fetch_signin_code(site, mins);
    if (got.empty()) {
      ben::print(ben::String("No recent sign-in code found."));
      return static_cast<int64_t>(0LL);
    }
    ben::print(got);
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(386);
  if ((cmd == ben::String("browser-install"))) {
    auto bid = ben::String("brave");
    if ((!f.pos.empty())) {
      bid = ben::get_idx<0>(f.pos);
    }
    (void)(core_browser__install_browser_manifest(bid, true, true));
    ben::print((ben::String("Installed Latch & KeePassXC-Browser native messaging manifests for ") + ben::to_str(bid) + ben::String(".")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(394);
  if ((cmd == ben::String("lock"))) {
    (void)(process__run_cmd(ben::String("busctl"), ben::make_arr_or_tup(ben::String("--user"), ben::String("call"), ben::String("io.github.benwbooth.Latch"), ben::String("/io/github/benwbooth/Latch"), ben::String("io.github.benwbooth.Latch"), ben::String("Activate"), ben::String("s"), ben::String("{\"lock\":true}"))));
    ben::print(ben::String("Locked Latch vault."));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(399);
  if ((cmd == ben::String("autotype"))) {
    auto q = ben::String("");
    if ((!f.pos.empty())) {
      q = ben::get_idx<0>(f.pos);
    }
    auto v = cli___open_or_sample_vault(f);
    auto eo = core_vault__vault_find_entry(v, q);
    if (eo.is_some()) {
      auto msg = core_autotype__perform_autotype(eo.unwrap(), ben::String("default"), ben::String("{USERNAME}{TAB}{PASSWORD}{ENTER}"), static_cast<int64_t>(150LL));
      ben::print(msg);
    } else {
      ben::print(ben::String("Quick Auto-Type ready."));
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(412);
  auto v = cli___open_or_sample_vault(f);
  BEN_TRACE_LINE(414);
  if (((cmd == ben::String("ls")) || (cmd == ben::String("list")))) {
    ben::Array<Entry> shown;
    { auto __ben_iter = v.entries;
    for (const auto& e : __ben_iter) {
      if (e.in_recycle_bin) {
        continue;
      }
      if (((!f.group.empty()) && (e.group_name.to_lower() != f.group.to_lower()))) {
        continue;
      }
      shown.push_back(e);
    } }
    if (f.json_out) {
      ben::Array<ben::String> items;
      { auto __ben_iter = shown;
      for (const auto& e : __ben_iter) {
        items.push_back(cli___entry_to_json(e, false));
      } }
      ben::print(json__arr(items));
    } else {
      ben::print(ben::String("TITLE\tUSERNAME\tGROUP\tURL"));
      { auto __ben_iter = shown;
      for (const auto& e : __ben_iter) {
        ben::print((ben::to_str(e.title) + ben::String("\t") + ben::to_str(e.username) + ben::String("\t") + ben::to_str(e.group_name) + ben::String("\t") + ben::to_str(e.url)));
      } }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(433);
  if (((cmd == ben::String("find")) || (cmd == ben::String("search")))) {
    auto q = ben::String("");
    if ((!f.pos.empty())) {
      q = ben::get_idx<0>(f.pos);
    }
    auto hits = core_vault__vault_search(v, q);
    if (f.json_out) {
      ben::Array<ben::String> items;
      { auto __ben_iter = hits;
      for (const auto& e : __ben_iter) {
        items.push_back(cli___entry_to_json(e, false));
      } }
      ben::print(json__arr(items));
    } else {
      { auto __ben_iter = hits;
      for (const auto& e : __ben_iter) {
        ben::print((ben::to_str(e.title) + ben::String("\t") + ben::to_str(e.username) + ben::String("\t") + ben::to_str(e.url)));
      } }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(448);
  if ((cmd == ben::String("show"))) {
    if (f.pos.empty()) {
      ben::print(ben::String("latch: show requires a query"));
      return static_cast<int64_t>(1LL);
    }
    auto eo = core_vault__vault_find_entry(v, ben::get_idx<0>(f.pos));
    if (eo.is_none()) {
      ben::print((ben::String("No entry matching \"") + ben::to_str(ben::get_idx<0>(f.pos)) + ben::String("\".")));
      return static_cast<int64_t>(1LL);
    }
    auto e = eo.unwrap();
    if (f.json_out) {
      ben::print(cli___entry_to_json(e, f.reveal));
    } else {
      ben::print((ben::String("Title:    ") + ben::to_str(e.title)));
      ben::print((ben::String("Group:    ") + ben::to_str(e.group_name)));
      ben::print((ben::String("UUID:     ") + ben::to_str(e.uuid)));
      ben::print((ben::String("Username: ") + ben::to_str(e.username)));
      if (f.reveal) {
        ben::print((ben::String("Password: ") + ben::to_str(e.password)));
      } else {
        ben::print(ben::String("Password: ••••••••"));
      }
      ben::print((ben::String("URL:      ") + ben::to_str(e.url)));
      auto tc = core_vault__vault_entry_totp(e);
      if (tc.is_some()) {
        auto c = tc.unwrap();
        ben::print((ben::String("2FA Code: ") + ben::to_str(c.code) + ben::String(" (") + ben::to_str(c.remaining) + ben::String("s remaining)")));
      }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(475);
  if ((cmd == ben::String("get"))) {
    if (f.pos.empty()) {
      ben::print(ben::String("latch: get requires a query"));
      return static_cast<int64_t>(1LL);
    }
    auto eo = core_vault__vault_find_entry(v, ben::get_idx<0>(f.pos));
    if (eo.is_none()) {
      return static_cast<int64_t>(1LL);
    }
    auto e = eo.unwrap();
    auto fld = f.field.trim().to_lower();
    if (fld.empty()) {
      fld = ben::String("password");
    }
    if (((fld == ben::String("username")) || (fld == ben::String("user")))) {
      ben::print(e.username);
    } else {
      if ((fld == ben::String("url"))) {
        ben::print(e.url);
      } else {
        if ((fld == ben::String("notes"))) {
          ben::print(e.notes);
        } else {
          if (((fld == ben::String("totp")) || (fld == ben::String("otp")))) {
            auto tc = core_vault__vault_entry_totp(e);
            if (tc.is_some()) {
              ben::print(tc.unwrap().code);
            }
          } else {
            ben::print(e.password);
          }
        }
      }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(500);
  if (((cmd == ben::String("copy")) || (cmd == ben::String("cp")))) {
    if (f.pos.empty()) {
      ben::print(ben::String("latch: copy requires a query"));
      return static_cast<int64_t>(1LL);
    }
    auto eo = core_vault__vault_find_entry(v, ben::get_idx<0>(f.pos));
    if (eo.is_none()) {
      return static_cast<int64_t>(1LL);
    }
    auto e = eo.unwrap();
    auto fld = f.field.trim().to_lower();
    if (fld.empty()) {
      fld = ben::String("password");
    }
    if ((fld == ben::String("username"))) {
      (void)(core_services__copy_to_clipboard(e.username, false, static_cast<int64_t>(0LL)));
    } else {
      if ((fld == ben::String("totp"))) {
        auto tc = core_vault__vault_entry_totp(e);
        if (tc.is_some()) {
          (void)(core_services__copy_to_clipboard(tc.unwrap().code, true, static_cast<int64_t>(20LL)));
        }
      } else {
        (void)(core_services__copy_to_clipboard(e.password, true, static_cast<int64_t>(20LL)));
      }
    }
    ben::print((ben::String("Copied ") + ben::to_str(fld) + ben::String(" for ") + ben::to_str(e.title) + ben::String(".")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(522);
  if (((cmd == ben::String("totp")) || (cmd == ben::String("otp")))) {
    if (f.pos.empty()) {
      ben::print(ben::String("latch: totp requires a query"));
      return static_cast<int64_t>(1LL);
    }
    auto eo = core_vault__vault_find_entry(v, ben::get_idx<0>(f.pos));
    if (eo.is_none()) {
      ben::print((ben::String("No entry matching \"") + ben::to_str(ben::get_idx<0>(f.pos)) + ben::String("\".")));
      return static_cast<int64_t>(1LL);
    }
    auto tc = core_vault__vault_entry_totp(eo.unwrap());
    if (tc.is_none()) {
      ben::print(ben::String("Entry has no 2FA TOTP secret."));
      return static_cast<int64_t>(1LL);
    }
    auto c = tc.unwrap();
    ben::print((ben::to_str(c.code) + ben::String(" (") + ben::to_str(c.remaining) + ben::String("s remaining)")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(538);
  if ((cmd == ben::String("history"))) {
    if (f.pos.empty()) {
      return static_cast<int64_t>(1LL);
    }
    auto eo = core_vault__vault_find_entry(v, ben::get_idx<0>(f.pos));
    if (eo.is_none()) {
      return static_cast<int64_t>(1LL);
    }
    auto e = eo.unwrap();
    if (f.json_out) {
      ben::Array<ben::String> items;
      { auto __ben_iter = e.history;
      for (const auto& h : __ben_iter) {
        auto pw_s = ben::String("••••••••");
        if (f.reveal) {
          pw_s = h.password;
        }
        items.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("modified"), h.modified), json__kv(ben::String("title"), h.title), json__kv(ben::String("username"), h.username), json__kv(ben::String("password"), pw_s))));
      } }
      ben::print(json__arr(items));
    } else {
      { auto __ben_iter = e.history;
      for (const auto& h : __ben_iter) {
        ben::print((ben::to_str(h.modified) + ben::String("\t") + ben::to_str(h.title) + ben::String("\t") + ben::to_str(h.username)));
      } }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(558);
  if ((cmd == ben::String("add"))) {
    if (f.pos.empty()) {
      ben::print(ben::String("latch: add requires a <TITLE>"));
      return static_cast<int64_t>(1LL);
    }
    auto pw = f.password;
    if ((f.generate || pw.empty())) {
      pw = core_generator__generate_password(PasswordOptions{static_cast<int64_t>(24LL), true, true, true, true, false, true, ben::String(""), ben::String("")});
    }
    ben::Array<ben::String> tgs;
    if ((!f.tags.empty())) {
      { auto __ben_iter = ben::str_split(f.tags, ben::String(","));
      for (const auto& tk : __ben_iter) {
        auto tt = tk.trim();
        if ((!tt.empty())) {
          tgs.push_back(tt);
        }
      } }
    }
    ben::Array<CustomField> empty_cf;
    ben::Array<HistoryItem> empty_h;
    auto e = Entry{ben::String(""), v.root_uuid, v.name, ben::get_idx<0>(f.pos), f.user, ben::move(pw), f.url, f.notes, ben::move(tgs), static_cast<int64_t>(0LL), false, f.totp, true, ben::String(""), (ben::String("*") + ben::to_str(ben::get_idx<0>(f.pos)) + ben::String("*")), f.auto_submit, ben::move(empty_cf), ben::time_unix_secs(), ben::time_unix_secs(), ben::time_unix_secs(), false, static_cast<int64_t>(0LL), false, ben::String(""), ben::move(empty_h)};
    auto added = core_vault__vault_add_entry(v, e);
    if ((!v.sample_mode)) {
      (void)(core_vault__vault_save(v));
    }
    ben::print((ben::String("Added \"") + ben::to_str(added.title) + ben::String("\" (") + ben::to_str(added.uuid) + ben::String(")")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(606);
  if (((cmd == ben::String("rm")) || (cmd == ben::String("delete")))) {
    if (f.pos.empty()) {
      return static_cast<int64_t>(1LL);
    }
    auto eo = core_vault__vault_find_entry(v, ben::get_idx<0>(f.pos));
    if (eo.is_none()) {
      return static_cast<int64_t>(1LL);
    }
    (void)(core_vault__vault_delete_entry(v, eo.unwrap().uuid, f.permanent));
    if ((!v.sample_mode)) {
      (void)(core_vault__vault_save(v));
    }
    ben::print((ben::String("Removed \"") + ben::to_str(eo.unwrap().title) + ben::String("\".")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(618);
  if ((cmd == ben::String("sync"))) {
    auto st = core_config__settings_load();
    auto lk = core_config__settings_get_cloud_link(st, v.path);
    if (lk.is_none()) {
      ben::print(ben::String("No cloud sync link configured for this vault."));
      return static_cast<int64_t>(1LL);
    }
    auto sr = core_cloud_sync__sync_vault(v, lk.unwrap());
    if ((!static_cast<bool>(sr))) {
      ben::print(ben::String("Sync failed."));
      return static_cast<int64_t>(1LL);
    }
    ben::print(__ben_field_or_msg(sr.unwrap()));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(631);
  return static_cast<int64_t>(0LL);
}

