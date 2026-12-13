#include "ben_common.hpp"

bool core_cloud_sync__rclone_available() {
  BEN_TRACE_FN("core_cloud_sync__rclone_available", "src/core_cloud_sync.ben", 35);
  BEN_TRACE_LINE(36);
  return (!process__which(ben::String("rclone")).empty());
}

ben::Array<RcloneRemote> core_cloud_sync__list_remotes() {
  BEN_TRACE_FN("core_cloud_sync__list_remotes", "src/core_cloud_sync.ben", 38);
  BEN_TRACE_LINE(39);
  ben::Array<RcloneRemote> out;
  BEN_TRACE_LINE(41);
  auto hp = core_paths__hearth_settings_path();
  BEN_TRACE_LINE(42);
  if (fs__path_exists(hp)) {
    auto raw = ben::or_else(fs__read_text(hp), ben::String(""));
    if ((!raw.empty())) {
      auto jv = core_json__parse_json(raw);
      auto accs = core_json__j_get(jv, ben::String("cloudAccounts"));
      if ((core_json__j_kind(accs) == ben::String("arr"))) {
        { auto __ben_iter = core_json__j_items(accs);
        for (const auto& a : __ben_iter) {
          auto aid = core_json__j_str_or(core_json__j_get(a, ben::String("id")), ben::String(""));
          auto email = core_json__j_str_or(core_json__j_get(a, ben::String("email")), ben::String(""));
          auto prov = core_json__j_str_or(core_json__j_get(a, ben::String("provider")), ben::String("google"));
          if ((!aid.empty())) {
            auto label = (ben::String("Hearth Drive (") + ben::to_str(aid) + ben::String(")"));
            if ((!email.empty())) {
              label = (ben::String("Google Drive (") + ben::to_str(email) + ben::String(")"));
            }
            out.push_back(RcloneRemote{(ben::String("hearth-google:") + ben::to_str(aid)), label, ben::String("hearth-google"), prov, ben::String("Hearth Cloud Drive")});
          }
        } }
      }
    }
  }
  BEN_TRACE_LINE(64);
  if (core_cloud_sync__rclone_available()) {
    auto res = process__run_cmd(ben::String("rclone"), ben::make_arr_or_tup(ben::String("listremotes"), ben::String("--long")));
    if (static_cast<bool>(res)) {
      { auto __ben_iter = ben::RsValue::field_or_lines(res.unwrap());
      for (const auto& ln : __ben_iter) {
        auto t = ln.trim();
        if (t.empty()) {
          continue;
        }
        auto colon = string__index_of(t, ben::String(":"));
        if ((colon > static_cast<int64_t>(0LL))) {
          auto rname = ben::ben_slice(t, static_cast<int64_t>(0LL), colon).trim();
          auto rtype = ben::ben_slice(t, (colon + static_cast<int64_t>(1LL)), static_cast<int64_t>(t.size())).trim();
          out.push_back(RcloneRemote{rname, rname, rtype, rtype, (ben::String("rclone · ") + ben::to_str(rtype))});
        }
      } }
    }
  }
  BEN_TRACE_LINE(82);
  return out;
}

ben::Array<RemoteItem> core_cloud_sync__list_remote_items(const ben::String& remote, const ben::String& subpath) {
  BEN_TRACE_FN("core_cloud_sync__list_remote_items", "src/core_cloud_sync.ben", 84);
  BEN_TRACE_LINE(85);
  ben::Array<RemoteItem> out;
  BEN_TRACE_LINE(86);
  if ((remote.empty() || (!core_cloud_sync__rclone_available()))) {
    return out;
  }
  BEN_TRACE_LINE(88);
  auto target = (ben::to_str(remote) + ben::String(":"));
  BEN_TRACE_LINE(89);
  if ((!subpath.trim().empty())) {
    target = (ben::to_str(remote) + ben::String(":") + ben::to_str(subpath.trim()));
  }
  BEN_TRACE_LINE(91);
  auto res = process__run_cmd(ben::String("rclone"), ben::make_arr_or_tup(ben::String("lsjson"), ben::move(target)));
  BEN_TRACE_LINE(92);
  if ((!static_cast<bool>(res))) {
    return out;
  }
  BEN_TRACE_LINE(94);
  auto jv = core_json__parse_json(res.unwrap());
  BEN_TRACE_LINE(95);
  if ((core_json__j_kind(jv) != ben::String("arr"))) {
    return out;
  }
  BEN_TRACE_LINE(97);
  { auto __ben_iter = core_json__j_items(jv);
  for (const auto& it : __ben_iter) {
    auto nm = core_json__j_str_or(core_json__j_get(it, ben::String("Name")), ben::String(""));
    auto pt = core_json__j_str_or(core_json__j_get(it, ben::String("Path")), nm);
    auto isdir = core_json__j_bool_or(core_json__j_get(it, ben::String("IsDir")), false);
    auto sz = core_json__j_int_or(core_json__j_get(it, ben::String("Size")), static_cast<int64_t>(0LL));
    auto mt = core_json__j_str_or(core_json__j_get(it, ben::String("ModTime")), ben::String(""));
    auto full_p = pt;
    if (((!subpath.trim().empty()) && (!ben::str_starts_with(pt, subpath.trim())))) {
      full_p = (ben::to_str(subpath.trim()) + ben::String("/") + ben::to_str(pt));
    }
    if ((isdir || ben::str_ends_with(nm.to_lower(), ben::String(".kdbx")))) {
      out.push_back(RemoteItem{nm, full_p, isdir, sz, mt});
    }
  } }
  BEN_TRACE_LINE(108);
  return out;
}

ben::Result<SyncResult, AppError> core_cloud_sync__sync_vault(Vault& v, const CloudSyncLink& link) {
  BEN_TRACE_FN("core_cloud_sync__sync_vault", "src/core_cloud_sync.ben", 110);
  BEN_TRACE_LINE(111);
  if (v.sample_mode) {
    return __ben_try_err(ben::String("Cannot sync the built-in sample vault."));
  }
  BEN_TRACE_LINE(113);
  if (v.path.empty()) {
    return __ben_try_err(ben::String("Vault has no local path."));
  }
  BEN_TRACE_LINE(115);
  if ((!core_cloud_sync__rclone_available())) {
    return __ben_try_err(ben::String("rclone is not installed on PATH."));
  }
  BEN_TRACE_LINE(118);
  core_security__backup_vault_file(v.path, ben::String("presync"), static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(119);
  auto tmp_remote = (ben::String("/tmp/latch_sync_") + ben::to_str(ben::time_unix_secs()) + ben::String(".kdbx"));
  BEN_TRACE_LINE(120);
  auto spec = (ben::to_str(link.remote) + ben::String(":") + ben::to_str(link.remote_path));
  BEN_TRACE_LINE(121);
  auto dl = process__run_cmd(ben::String("rclone"), ben::make_arr_or_tup(ben::String("copyto"), spec, tmp_remote));
  BEN_TRACE_LINE(122);
  auto msg = (ben::String("Uploaded vault to ") + ben::to_str(link.remote_path) + ben::String("."));
  BEN_TRACE_LINE(123);
  if ((static_cast<bool>(dl) && fs__path_exists(tmp_remote))) {
    auto ro = core_vault__vault_open(tmp_remote, v.password, v.keyfile_path);
    (void)(fs__remove_file(tmp_remote));
    if (static_cast<bool>(ro)) {
      auto rv = ro.unwrap();
      auto ms = core_vault__vault_merge(v, rv);
      if (ms.changed) {
        msg = (ben::String("Merged (+") + ben::to_str(ms.added_entries) + ben::String(" added, ") + ben::to_str(ms.updated_entries) + ben::String(" updated, ") + ben::to_str(ms.deleted_entries) + ben::String(" deleted)."));
      } else {
        msg = (ben::String("Synced with ") + ben::to_str(link.display_name) + ben::String(" (up to date)."));
      }
    } else {
      msg = ben::String("Remote vault key mismatch; kept local vault.");
    }
  }
  BEN_TRACE_LINE(136);
  auto sv = core_vault__vault_save(v);
  BEN_TRACE_LINE(137);
  if ((!static_cast<bool>(sv))) {
    return __ben_try_err(ben::String("Failed to save local vault before upload."));
  }
  BEN_TRACE_LINE(139);
  auto ul = process__run_cmd(ben::String("rclone"), ben::make_arr_or_tup(ben::String("copyto"), v.path, spec));
  BEN_TRACE_LINE(140);
  if ((!static_cast<bool>(ul))) {
    return __ben_try_err((ben::String("Upload to ") + ben::to_str(spec) + ben::String(" failed.")));
  }
  BEN_TRACE_LINE(142);
  return SyncResult{ben::String("ok"), link.remote, link.remote_path, ben::to_str(ben::time_unix_secs()), ben::move(msg)};
}

ben::Result<ben::String, AppError> core_cloud_sync__pull_vault(const ben::String& remote, const ben::String& remote_path, const ben::String& local_dest) {
  BEN_TRACE_FN("core_cloud_sync__pull_vault", "src/core_cloud_sync.ben", 150);
  BEN_TRACE_LINE(151);
  if ((!core_cloud_sync__rclone_available())) {
    return __ben_try_err(ben::String("rclone is not installed on PATH."));
  }
  BEN_TRACE_LINE(153);
  auto spec = (ben::to_str(remote) + ben::String(":") + ben::to_str(remote_path));
  BEN_TRACE_LINE(154);
  (void)(fs__mkdir_p(fs__parent_dir(local_dest)));
  BEN_TRACE_LINE(155);
  auto dl = process__run_cmd(ben::String("rclone"), ben::make_arr_or_tup(ben::String("copyto"), spec, local_dest));
  BEN_TRACE_LINE(156);
  if (((!static_cast<bool>(dl)) || (!fs__path_exists(local_dest)))) {
    return __ben_try_err((ben::String("Download failed from ") + ben::to_str(spec)));
  }
  BEN_TRACE_LINE(158);
  return local_dest;
}

