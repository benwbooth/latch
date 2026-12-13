#include "ben_common.hpp"

int64_t run_latch() {
  BEN_TRACE_FN("run_latch", "src/main.ben", 27);
  BEN_TRACE_LINE(28);
  auto raw_args = ben::cli_args();
  BEN_TRACE_LINE(29);
  if ((__ben_field_or_len(raw_args) > static_cast<int64_t>(0LL))) {
    auto argv0 = ben::get_idx<0>(raw_args);
    if (ben::str_ends_with(argv0, ben::String("latch-proxy"))) {
      return core_proxy__run_proxy();
    }
  }
  BEN_TRACE_LINE(33);
  int64_t ai_check = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(34);
  while ((ai_check < __ben_field_or_len(raw_args))) {
    auto ac = raw_args[ai_check];
    if ((((ac == ben::String("--proxy")) || ben::str_starts_with(ac, ben::String("chrome-extension://"))) || ben::str_starts_with(ac, ben::String("moz-extension://")))) {
      return core_proxy__run_proxy();
    }
    ai_check += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(39);
  core_security__harden_process();
  BEN_TRACE_LINE(40);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(41);
  int64_t ai = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(42);
  while ((ai < __ben_field_or_len(raw_args))) {
    args.push_back(raw_args[ai]);
    ai += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(46);
  ben::Array<ben::String> pre_flags;
  BEN_TRACE_LINE(47);
  int64_t pi = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(48);
  while ((pi < __ben_field_or_len(args))) {
    auto pa = args[pi];
    if ((pa == ben::String("--sample"))) {
      env__set_env(ben::String("LATCH_SAMPLE"), ben::String("1"));
    } else {
      if ((((((pa == ben::String("-v")) || (pa == ben::String("--vault"))) || (pa == ben::String("-k"))) || (pa == ben::String("--keyfile"))) && ((pi + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
        pre_flags.push_back(pa);
        pi += static_cast<int64_t>(1LL);
        pre_flags.push_back(args[pi]);
      } else {
        if ((((((pa == ben::String("--type")) || (pa == ben::String("--screenshot"))) || (pa == ben::String("--autotype"))) && ((pi + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) && (!ben::str_starts_with(args[(pi + static_cast<int64_t>(1LL))], ben::String("-"))))) {
          pi += static_cast<int64_t>(1LL);
        } else {
          if ((!ben::str_starts_with(pa, ben::String("-")))) {
            if (cli__is_cli_subcommand(pa)) {
              ben::Array<ben::String> sub_args;
              { auto __ben_iter = pre_flags;
              for (const auto& pf : __ben_iter) {
                sub_args.push_back(pf);
              } }
              int64_t si = (pi + static_cast<int64_t>(1LL));
              while ((si < __ben_field_or_len(args))) {
                sub_args.push_back(args[si]);
                si += static_cast<int64_t>(1LL);
              }
              return cli__run_cli(pa, sub_args);
            }
            break;
          }
        }
      }
    }
    pi += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(71);
  auto sample_mode = (env__get_env_or(ben::String("LATCH_SAMPLE"), ben::String("")) == ben::String("1"));
  BEN_TRACE_LINE(72);
  auto autotype_mode = ben::String("");
  BEN_TRACE_LINE(73);
  auto autotype_query = ben::String("");
  BEN_TRACE_LINE(74);
  auto open_autotype = false;
  BEN_TRACE_LINE(75);
  auto open_vault = env__get_env_or(ben::String("LATCH_OPEN_VAULT"), ben::String(""));
  BEN_TRACE_LINE(76);
  auto shot_file = ben::String("");
  BEN_TRACE_LINE(77);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(78);
  while ((i < __ben_field_or_len(args))) {
    auto a = args[i];
    if (((a == ben::String("--help")) || (a == ben::String("-h")))) {
      ben::print(cli__cli_usage());
      return static_cast<int64_t>(0LL);
    } else {
      if (((a == ben::String("--version")) || (a == ben::String("-V")))) {
        ben::print(ben::String("latch 0.1.0"));
        return static_cast<int64_t>(0LL);
      } else {
        if ((a == ben::String("--background"))) {
          env__set_env(ben::String("LATCH_BACKGROUND"), ben::String("1"));
        } else {
          if ((a == ben::String("--lock"))) {
            (void)(cli__run_cli(ben::String("lock"), {}));
            return static_cast<int64_t>(0LL);
          } else {
            if ((a == ben::String("--restart"))) {
              ben::print(ben::String("latch: no running Latch to restart"));
              return static_cast<int64_t>(1LL);
            } else {
              if ((a == ben::String("--sample"))) {
                sample_mode = true;
              } else {
                if ((a == ben::String("--autotype"))) {
                  open_autotype = true;
                  if ((((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)) && (!ben::str_starts_with(args[(i + static_cast<int64_t>(1LL))], ben::String("-"))))) {
                    i += static_cast<int64_t>(1LL);
                    autotype_query = args[i];
                  }
                } else {
                  if (((a == ben::String("--type")) && ((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
                    i += static_cast<int64_t>(1LL);
                    autotype_mode = args[i];
                    open_autotype = true;
                  } else {
                    if (((a == ben::String("--screenshot")) && ((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
                      i += static_cast<int64_t>(1LL);
                      shot_file = args[i];
                      env__set_env(ben::String("BENUI_SCREENSHOT"), shot_file);
                    } else {
                      if ((!ben::str_starts_with(a, ben::String("-")))) {
                        open_vault = a;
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
  BEN_TRACE_LINE(113);
  auto st = ui_state__app_state_new(sample_mode, open_vault);
  BEN_TRACE_LINE(114);
  if (open_autotype) {
    st.qat_query = ben::move(autotype_query);
    if ((!autotype_mode.empty())) {
      st.qat_mode = ben::move(autotype_mode);
    }
    if (st.unlocked) {
      st.active_sheet = ben::String("quick_autotype");
      st.focused_field = ben::String("qat_query");
    }
  }
  BEN_TRACE_LINE(122);
  int64_t win_w = static_cast<int64_t>(980LL);
  BEN_TRACE_LINE(123);
  int64_t win_h = static_cast<int64_t>(660LL);
  BEN_TRACE_LINE(125);
  if (ui__window_open_app(ben::String("Latch"), ben::String("io.github.benwbooth.Latch"), true)) {
    auto init_w = ui__window_width();
    auto init_h = ui__window_height();
    if (((init_w >= static_cast<int64_t>(640LL)) && (init_h >= static_cast<int64_t>(440LL)))) {
      win_w = ben::move(init_w);
      win_h = ben::move(init_h);
    }
    auto canvas = ui__canvas_new(win_w, win_h);
    while ((!st.should_quit)) {
      auto tree = ui_app__build_window_tree(st, win_w, win_h);
      ui__render_tree_hovered(canvas, tree, st.hovered_action);
      (void)(ui__window_present(canvas));
      auto ev = ui__window_wait_event_timeout(static_cast<int64_t>(1000LL));
      if ((ev == (-static_cast<int64_t>(1LL)))) {
        st.should_quit = true;
      } else {
        if ((ev == static_cast<int64_t>(1LL))) {
          auto mx = ui__mouse_x();
          auto my = ui__mouse_y();
          auto act = ui__hit_test(tree, mx, my);
          if (act.empty()) {
            st.menu_open = false;
            st.ctx_menu_open = false;
          } else {
            ui_app__dispatch_action(st, act);
          }
        } else {
          if ((ev == static_cast<int64_t>(6LL))) {
            auto mx = ui__mouse_x();
            auto my = ui__mouse_y();
            auto act = ui__hit_test(tree, mx, my);
            if (ben::str_starts_with(act, ben::String("sel:"))) {
              st.selected_uuid = ben::ben_slice(act, static_cast<int64_t>(4LL), static_cast<int64_t>(act.size()));
              st.ctx_x = mx;
              st.ctx_y = my;
              st.ctx_menu_open = true;
              st.menu_open = false;
            }
          } else {
            if ((ev == static_cast<int64_t>(5LL))) {
              st.hovered_action = ui__hit_test(tree, ui__mouse_x(), ui__mouse_y());
            } else {
              if ((ev == static_cast<int64_t>(2LL))) {
                auto nw = ui__window_width();
                auto nh = ui__window_height();
                if (((nw >= static_cast<int64_t>(640LL)) && (nh >= static_cast<int64_t>(440LL)))) {
                  win_w = nw;
                  win_h = nh;
                  ui__canvas_resize(canvas, win_w, win_h);
                }
              } else {
                if ((ev == static_cast<int64_t>(3LL))) {
                  auto dy = ui__ui_scroll_dy();
                  auto mx = ui__mouse_x();
                  if (((st.unlocked && (mx >= static_cast<int64_t>(220LL))) && (mx <= static_cast<int64_t>(500LL)))) {
                    st.scroll_list_y += dy;
                    if ((st.scroll_list_y < static_cast<int64_t>(0LL))) {
                      st.scroll_list_y = static_cast<int64_t>(0LL);
                    }
                  } else {
                    st.scroll_detail_y += dy;
                    if ((st.scroll_detail_y < static_cast<int64_t>(0LL))) {
                      st.scroll_detail_y = static_cast<int64_t>(0LL);
                    }
                  }
                } else {
                  if ((ev == static_cast<int64_t>(4LL))) {
                    ui_app__handle_key_event(st, ui__key_code(), ui__key_char());
                  }
                }
              }
            }
          }
        }
      }
    }
  } else {
    ben::print((ben::String("latch-ben: ") + ben::to_str(__ben_field_or_len(st.vault.entries)) + ben::String(" vault entries ready")));
  }
  BEN_TRACE_LINE(185);
  return static_cast<int64_t>(0LL);
}

