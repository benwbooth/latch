#include "ben_common.hpp"

AppState ui_state__app_state_new(bool sample_mode, const ben::String& open_vault_path) {
  BEN_TRACE_FN("ui_state__app_state_new", "src/ui_state.ben", 146);
  BEN_TRACE_LINE(147);
  auto settings = core_config__settings_load();
  BEN_TRACE_LINE(148);
  auto uv_path = open_vault_path.trim();
  BEN_TRACE_LINE(149);
  auto uv_kf = ben::String("");
  BEN_TRACE_LINE(150);
  if ((uv_path.empty() && (!settings.recent_vaults.empty()))) {
    uv_path = ben::get_idx<0>(settings.recent_vaults).path;
    uv_kf = ben::get_idx<0>(settings.recent_vaults).keyfile;
  }
  BEN_TRACE_LINE(154);
  auto v = core_vault__vault_sample();
  BEN_TRACE_LINE(155);
  auto unlocked = false;
  BEN_TRACE_LINE(156);
  auto sel_uuid = ben::String("");
  BEN_TRACE_LINE(157);
  if (sample_mode) {
    unlocked = true;
    if ((!v.entries.empty())) {
      sel_uuid = ben::get_idx<0>(v.entries).uuid;
    }
  }
  BEN_TRACE_LINE(162);
  auto st = AppState{false, unlocked, ben::move(v), settings, true, ben::String("all"), ben::String(""), ben::String(""), ben::move(sel_uuid), false, false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), ben::String("uv_pw"), ben::String(""), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), ben::String(""), ben::move(uv_path), ben::String(""), ben::move(uv_kf), false, settings.save_password_in_keyring, ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), false, true, ben::String(""), false, ben::String("Personal Vault"), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), ben::String(""), static_cast<int64_t>(0LL), false, ben::String(""), static_cast<int64_t>(20LL), true, true, true, true, false, ben::String(""), ben::String(""), static_cast<int64_t>(6LL), ben::String("-"), ben::String("title"), true, false, static_cast<int64_t>(3LL), static_cast<int64_t>(6LL), true, true, false, static_cast<int64_t>(6LL), ben::String("W-W-dddd-s"), false, {}, ben::String(""), ben::String(""), ben::String(""), ben::String("Vaults/Passwords.kdbx"), {}, true, ben::String(""), {}, ben::String(""), settings.default_autotype_sequence, core_autotype__has_portal_restore_token(), ben::String(""), ben::String(""), static_cast<int64_t>(0LL), ben::String("default"), settings.appearance, (settings.auto_lock_secs / static_cast<int64_t>(60LL)), settings.clipboard_clear_secs, settings.quick_unlock, settings.save_password_in_keyring, settings.lock_on_screen_lock, settings.lock_on_sleep, settings.lock_on_close, settings.close_to_tray, settings.minimize_to_tray, {}, ben::String(""), ben::String(""), ben::String("Confirm"), ben::String(""), ben::String(""), ben::String(""), env__get_env_or(ben::String("HOME"), ben::String("/home/ben")), {}, ben::String("")};
  BEN_TRACE_LINE(274);
  if (unlocked) {
    st.focused_field = ben::String("search");
  }
  BEN_TRACE_LINE(276);
  auto open_sh = env__get_env_or(ben::String("LATCH_OPEN_SHEET"), ben::String(""));
  BEN_TRACE_LINE(277);
  if ((!open_sh.empty())) {
    if ((open_sh == ben::String("menu"))) {
      st.menu_open = true;
    } else {
      st.active_sheet = open_sh;
      if ((open_sh == ben::String("generator"))) {
        ui_state__gen_regenerate(st);
      } else {
        if ((open_sh == ben::String("browser"))) {
          st.bs_browsers = core_browser__detect_browsers();
        } else {
          if ((open_sh == ben::String("cloud_sync"))) {
            st.cs_remotes = core_cloud_sync__list_remotes();
          } else {
            if ((open_sh == ben::String("login_check"))) {
              st.lc_items = core_services__audit_vault_logins(st.vault);
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(290);
  return st;
}

void ui_state__gen_regenerate(AppState& st) {
  BEN_TRACE_FN("ui_state__gen_regenerate", "src/ui_state.ben", 292);
  BEN_TRACE_LINE(293);
  if ((st.gen_mode == static_cast<int64_t>(0LL))) {
    st.gen_output = core_generator__generate_password(PasswordOptions{st.gen_len, st.gen_lower, st.gen_upper, st.gen_digits, st.gen_symbols, st.gen_no_lookalikes, true, st.gen_custom_sym, st.gen_excl_chars});
  } else {
    if ((st.gen_mode == static_cast<int64_t>(1LL))) {
      st.gen_output = core_generator__generate_passphrase(PassphraseOptions{st.gen_pp_words, st.gen_pp_sep, (st.gen_pp_case == ben::String("title")), st.gen_pp_case, st.gen_pp_num, st.gen_pp_sym});
    } else {
      if ((st.gen_mode == static_cast<int64_t>(2LL))) {
        st.gen_output = core_generator__generate_pronounceable(PronounceableOptions{st.gen_pr_groups, st.gen_pr_glen, ben::String("-"), st.gen_pr_cap, st.gen_pr_digit});
      } else {
        if ((st.gen_mode == static_cast<int64_t>(3LL))) {
          if (st.gen_pin_hex_is_hex) {
            st.gen_output = core_generator__generate_hex(st.gen_pin_hex_len, false);
          } else {
            st.gen_output = core_generator__generate_pin(st.gen_pin_hex_len);
          }
        } else {
          auto pat = st.gen_pattern.trim();
          if (pat.empty()) {
            pat = ben::String("W-W-dddd-s");
          }
          st.gen_output = core_generator__generate_pattern(pat);
        }
      }
    }
  }
  BEN_TRACE_LINE(332);
  ben::Unit{};
}

ben::Array<Entry> ui_state__filtered_entries(const AppState& st) {
  BEN_TRACE_FN("ui_state__filtered_entries", "src/ui_state.ben", 334);
  BEN_TRACE_LINE(335);
  auto q = st.search_query.trim().to_lower();
  BEN_TRACE_LINE(336);
  auto toks = ben::str_split(q, ben::String(" "));
  BEN_TRACE_LINE(337);
  ben::Array<Entry> out;
  BEN_TRACE_LINE(338);
  { auto __ben_iter = st.vault.entries;
  for (const auto& e : __ben_iter) {
    if ((st.filter_kind == ben::String("group"))) {
      if ((e.group_uuid != st.filter_group_uuid)) {
        continue;
      }
    } else {
      if (e.in_recycle_bin) {
        continue;
      }
      if (((st.filter_kind == ben::String("favorites")) && (!e.favorite))) {
        continue;
      }
      if (((st.filter_kind == ben::String("totp")) && e.totp_uri.trim().empty())) {
        continue;
      }
      if ((st.filter_kind == ben::String("weak"))) {
        auto info = core_generator__evaluate_strength(e.password);
        if ((info.score > static_cast<int64_t>(1LL))) {
          continue;
        }
      }
    }
    if ((!q.empty())) {
      auto hay = (ben::to_str(e.title) + ben::String(" ") + ben::to_str(e.username) + ben::String(" ") + ben::to_str(e.url) + ben::String(" ") + ben::to_str(e.notes) + ben::String(" ") + ben::to_str(ben::str_join(e.tags, ben::String(" ")))).to_lower();
      auto ok = true;
      { auto __ben_iter = toks;
      for (const auto& tk : __ben_iter) {
        auto t = tk.trim();
        if (((!t.empty()) && (!ben::contains_any(hay, t)))) {
          ok = false;
          break;
        }
      } }
      if ((!ok)) {
        continue;
      }
    }
    out.push_back(e);
  } }
  BEN_TRACE_LINE(364);
  return out;
}

ben::Option<Entry> ui_state__selected_entry(const AppState& st) {
  BEN_TRACE_FN("ui_state__selected_entry", "src/ui_state.ben", 366);
  BEN_TRACE_LINE(367);
  { auto __ben_iter = st.vault.entries;
  for (const auto& e : __ben_iter) {
    if ((e.uuid == st.selected_uuid)) {
      return ben::some(e);
    }
  } }
  BEN_TRACE_LINE(370);
  return ben::None;
}

void ui_state__begin_edit_entry(AppState& st, const ben::Option<Entry>& entry_opt) {
  BEN_TRACE_FN("ui_state__begin_edit_entry", "src/ui_state.ben", 372);
  BEN_TRACE_LINE(373);
  st.show_draft_password = false;
  BEN_TRACE_LINE(374);
  if (entry_opt.is_some()) {
    auto e = entry_opt.unwrap();
    st.draft_uuid = e.uuid;
    st.draft_group_uuid = e.group_uuid;
    st.draft_title = e.title;
    st.draft_username = e.username;
    st.draft_password = e.password;
    st.draft_url = e.url;
    st.draft_notes = e.notes;
    st.draft_totp_uri = e.totp_uri;
    ben::Array<ben::String> clean_tags;
    { auto __ben_iter = e.tags;
    for (const auto& t : __ben_iter) {
      if ((t.to_lower() != ben::String("favorite"))) {
        clean_tags.push_back(t);
      }
    } }
    st.draft_tags = ben::str_join(clean_tags, ben::String(", "));
    st.draft_favorite = e.favorite;
    st.draft_at_enabled = e.autotype_enabled;
    st.draft_at_seq = e.autotype_sequence;
    st.draft_auto_submit = e.auto_submit;
  } else {
    st.draft_uuid = ben::String("");
    if (((st.filter_kind == ben::String("group")) && (!st.filter_group_uuid.empty()))) {
      st.draft_group_uuid = st.filter_group_uuid;
    } else {
      st.draft_group_uuid = st.vault.root_uuid;
    }
    st.draft_title = ben::String("");
    st.draft_username = ben::String("");
    st.draft_password = ben::String("");
    st.draft_url = ben::String("");
    st.draft_notes = ben::String("");
    st.draft_totp_uri = ben::String("");
    st.draft_tags = ben::String("");
    st.draft_favorite = false;
    st.draft_at_enabled = true;
    st.draft_at_seq = ben::String("");
    st.draft_auto_submit = false;
  }
  BEN_TRACE_LINE(410);
  st.editing_entry = true;
  BEN_TRACE_LINE(411);
  st.focused_field = ben::String("draft_title");
  BEN_TRACE_LINE(412);
  ben::Unit{};
}

