#include "ben_common.hpp"

ben::String cairn__cairn_config_path() {
  BEN_TRACE_FN("cairn__cairn_config_path", "src/cairn.ben", 51);
  BEN_TRACE_LINE(52);
  return (ben::to_str(config__xdg_config_home()) + ben::String("/cairn/config.json"));
}

ben::String cairn__find_cairn_gui() {
  BEN_TRACE_FN("cairn__find_cairn_gui", "src/cairn.ben", 54);
  BEN_TRACE_LINE(55);
  auto ov = env__get_env_or(ben::String("AUTOTAKEOUT_CAIRN_BIN"), ben::String(""));
  BEN_TRACE_LINE(56);
  if (((!ov.trim().empty()) && ben::fs_exists(ov.trim()))) {
    return ov.trim();
  }
  BEN_TRACE_LINE(58);
  auto local = (ben::to_str(config__home_dir()) + ben::String("/.local/bin/cairn"));
  BEN_TRACE_LINE(59);
  if (ben::fs_exists(local)) {
    return local;
  }
  BEN_TRACE_LINE(61);
  return process__which(ben::String("cairn"));
}

ben::String cairn__find_cairn_cli() {
  BEN_TRACE_FN("cairn__find_cairn_cli", "src/cairn.ben", 63);
  BEN_TRACE_LINE(64);
  auto ov = env__get_env_or(ben::String("AUTOTAKEOUT_CAIRN_CLI"), ben::String(""));
  BEN_TRACE_LINE(65);
  if (((!ov.trim().empty()) && ben::fs_exists(ov.trim()))) {
    return ov.trim();
  }
  BEN_TRACE_LINE(67);
  auto home = config__home_dir();
  BEN_TRACE_LINE(68);
  auto st = config__xdg_state_home();
  BEN_TRACE_LINE(69);
  auto cands = ben::make_arr_or_tup((ben::to_str(st) + ben::String("/devloop/cairn/bin/cairn-cli")), (ben::to_str(home) + ben::String("/src/cairn/target/debug/cairn-cli")), (ben::to_str(home) + ben::String("/src/cairn/target/release/cairn-cli")), (ben::to_str(st) + ben::String("/devloop/cairn/bin/cairn")), (ben::to_str(home) + ben::String("/src/cairn/target/debug/cairn")));
  BEN_TRACE_LINE(76);
  { auto __ben_iter = cands;
  for (const auto& c : __ben_iter) {
    if (ben::fs_exists(c)) {
      return c;
    }
  } }
  BEN_TRACE_LINE(79);
  auto p1 = process__which(ben::String("cairn-cli"));
  BEN_TRACE_LINE(80);
  if ((!p1.empty())) {
    return p1;
  }
  BEN_TRACE_LINE(82);
  auto p2 = process__which(ben::String("cairn"));
  BEN_TRACE_LINE(83);
  if ((!p2.empty())) {
    return p2;
  }
  BEN_TRACE_LINE(85);
  return cairn__find_cairn_gui();
}

ben::String cairn___norm_path(const ben::String& p) {
  BEN_TRACE_FN("cairn___norm_path", "src/cairn.ben", 87);
  BEN_TRACE_LINE(88);
  auto s = config__expand_tilde(p);
  BEN_TRACE_LINE(89);
  while (((__ben_field_or_len(s) > static_cast<int64_t>(1LL)) && ben::str_ends_with(s, ben::String("/")))) {
    s = ben::ben_slice(s, static_cast<int64_t>(0LL), (__ben_field_or_len(s) - static_cast<int64_t>(1LL)));
  }
  BEN_TRACE_LINE(91);
  return s;
}

ben::String cairn___match_repo(const AutotakeoutConfig& cfg, const ben::Array<CairnRepoSummary>& repos) {
  BEN_TRACE_FN("cairn___match_repo", "src/cairn.ben", 93);
  BEN_TRACE_LINE(94);
  auto uri = cfg.restic_repo.trim();
  BEN_TRACE_LINE(95);
  auto bucket = cfg.b2_bucket.trim();
  BEN_TRACE_LINE(96);
  if ((!uri.empty())) {
    { auto __ben_iter = repos;
    for (const auto& r : __ben_iter) {
      if ((r.uri == uri)) {
        return r.id;
      }
    } }
  }
  BEN_TRACE_LINE(100);
  if ((!bucket.empty())) {
    { auto __ben_iter = repos;
    for (const auto& r : __ben_iter) {
      if ((ben::contains_any(r.rclone_path, bucket) || ben::contains_any(r.uri, bucket))) {
        return r.id;
      }
    } }
  }
  BEN_TRACE_LINE(104);
  { auto __ben_iter = repos;
  for (const auto& r : __ben_iter) {
    auto nl = r.name.to_lower();
    if (((ben::contains_any(r.rclone_path, ben::String("autotakeout")) || ben::contains_any(r.uri, ben::String("autotakeout"))) || ben::contains_any(nl, ben::String("takeout")))) {
      return r.id;
    }
  } }
  BEN_TRACE_LINE(108);
  return ben::String("");
}

ben::String cairn___match_plan(const AutotakeoutConfig& cfg, const ben::String& repo_id, const ben::Array<CairnPlanSummary>& plans) {
  BEN_TRACE_FN("cairn___match_plan", "src/cairn.ben", 110);
  BEN_TRACE_LINE(111);
  auto merged_norm = cairn___norm_path(config__resolve_path(cfg.script_dir, cfg.merged_dir));
  BEN_TRACE_LINE(112);
  { auto __ben_iter = plans;
  for (const auto& p : __ben_iter) {
    if ((repo_id.empty() || (p.repo_id == repo_id))) {
      { auto __ben_iter = p.paths;
      for (const auto& pp : __ben_iter) {
        if ((cairn___norm_path(pp) == merged_norm)) {
          return p.id;
        }
      } }
    }
  } }
  BEN_TRACE_LINE(117);
  { auto __ben_iter = plans;
  for (const auto& p : __ben_iter) {
    if ((repo_id.empty() || (p.repo_id == repo_id))) {
      auto has_tag = false;
      { auto __ben_iter = p.tags;
      for (const auto& tg : __ben_iter) {
        if ((tg == ben::String("autotakeout"))) {
          has_tag = true;
        }
      } }
      auto nl = p.name.to_lower();
      if ((((has_tag || (p.id == ben::String("google-takeout"))) || (p.id == ben::String("autotakeout"))) || ben::contains_any(nl, ben::String("takeout")))) {
        return p.id;
      }
    }
  } }
  BEN_TRACE_LINE(126);
  return ben::String("");
}

CairnStatus cairn__cairn_detect_with(const AutotakeoutConfig& cfg, const GuiSettings& settings) {
  BEN_TRACE_FN("cairn__cairn_detect_with", "src/cairn.ben", 128);
  BEN_TRACE_LINE(129);
  auto cli = cairn__find_cairn_cli();
  BEN_TRACE_LINE(130);
  auto gui = cairn__find_cairn_gui();
  BEN_TRACE_LINE(131);
  auto raw = ben::or_else(ben::fs_read(cairn__cairn_config_path()), ben::String(""));
  BEN_TRACE_LINE(133);
  ben::Array<CairnRepoSummary> repos;
  BEN_TRACE_LINE(134);
  ben::Array<CairnPlanSummary> plans;
  BEN_TRACE_LINE(135);
  if ((!raw.empty())) {
    { auto __ben_iter = config__json_extract_array(raw, ben::String("repos"));
    for (const auto& robj : __ben_iter) {
      auto rid = config__json_str(robj, ben::String("id"), ben::String(""));
      if ((!rid.empty())) {
        repos.push_back(CairnRepoSummary{rid, config__json_str(robj, ben::String("name"), ben::String("")), config__json_str(robj, ben::String("kind"), ben::String("")), config__json_str(robj, ben::String("uri"), ben::String("")), config__json_str(robj, ben::String("rclone_remote"), ben::String("")), config__json_str(robj, ben::String("rclone_path"), ben::String(""))});
      }
    } }
    { auto __ben_iter = config__json_extract_array(raw, ben::String("plans"));
    for (const auto& pobj : __ben_iter) {
      auto pid = config__json_str(pobj, ben::String("id"), ben::String(""));
      if ((!pid.empty())) {
        plans.push_back(CairnPlanSummary{pid, config__json_str(pobj, ben::String("name"), ben::String("")), config__json_str(pobj, ben::String("repo_id"), ben::String("")), config__json_extract_array(pobj, ben::String("paths")), config__json_extract_array(pobj, ben::String("tags"))});
      }
    } }
  }
  BEN_TRACE_LINE(158);
  auto matched_repo = cairn___match_repo(cfg, repos);
  BEN_TRACE_LINE(159);
  auto eff_repo_id = ben::String("");
  BEN_TRACE_LINE(160);
  auto want_repo = settings.cairn_repo_id.trim();
  BEN_TRACE_LINE(161);
  if ((!want_repo.empty())) {
    { auto __ben_iter = repos;
    for (const auto& r : __ben_iter) {
      if ((r.id == want_repo)) {
        eff_repo_id = want_repo;
      }
    } }
  }
  BEN_TRACE_LINE(165);
  if (eff_repo_id.empty()) {
    if ((!matched_repo.empty())) {
      eff_repo_id = matched_repo;
    } else {
      if ((__ben_field_or_len(repos) == static_cast<int64_t>(1LL))) {
        eff_repo_id = ben::get_idx<0>(repos).id;
      }
    }
  }
  BEN_TRACE_LINE(171);
  auto matched_plan = cairn___match_plan(cfg, eff_repo_id, plans);
  BEN_TRACE_LINE(172);
  auto eff_plan_id = ben::String("");
  BEN_TRACE_LINE(173);
  auto want_plan = settings.cairn_plan_id.trim();
  BEN_TRACE_LINE(174);
  if ((!want_plan.empty())) {
    { auto __ben_iter = plans;
    for (const auto& p : __ben_iter) {
      if ((p.id == want_plan)) {
        eff_plan_id = want_plan;
      }
    } }
  }
  BEN_TRACE_LINE(178);
  if (eff_plan_id.empty()) {
    eff_plan_id = matched_plan;
  }
  BEN_TRACE_LINE(181);
  auto eff_repo_name = ben::String("");
  BEN_TRACE_LINE(182);
  auto eff_repo_uri = ben::String("");
  BEN_TRACE_LINE(183);
  { auto __ben_iter = repos;
  for (const auto& r : __ben_iter) {
    if ((r.id == eff_repo_id)) {
      eff_repo_name = r.name;
      eff_repo_uri = r.uri;
    }
  } }
  BEN_TRACE_LINE(188);
  auto eff_plan_name = ben::String("");
  BEN_TRACE_LINE(189);
  { auto __ben_iter = plans;
  for (const auto& p : __ben_iter) {
    if ((p.id == eff_plan_id)) {
      eff_plan_name = p.name;
    }
  } }
  BEN_TRACE_LINE(193);
  auto avail = ((!cli.empty()) || (!gui.empty()));
  BEN_TRACE_LINE(194);
  auto using_c = false;
  BEN_TRACE_LINE(195);
  if ((settings.backup_backend != ben::String("direct"))) {
    using_c = (avail && (!eff_repo_id.empty()));
  }
  BEN_TRACE_LINE(198);
  auto disp_repo = eff_repo_name;
  BEN_TRACE_LINE(199);
  if (disp_repo.empty()) {
    disp_repo = eff_repo_id;
  }
  BEN_TRACE_LINE(201);
  if (disp_repo.empty()) {
    disp_repo = ben::String("Unconfigured");
  }
  BEN_TRACE_LINE(203);
  auto disp_plan = eff_plan_name;
  BEN_TRACE_LINE(204);
  if (disp_plan.empty()) {
    disp_plan = ben::String("Auto on first backup");
  }
  BEN_TRACE_LINE(207);
  return CairnStatus{ben::move(avail), (!gui.empty()), ben::move(cli), ben::move(repos), ben::move(plans), ben::move(matched_repo), ben::move(matched_plan), ben::move(eff_repo_id), ben::move(eff_repo_name), ben::move(eff_repo_uri), ben::move(eff_plan_id), ben::move(eff_plan_name), using_c, ben::move(disp_repo), ben::move(disp_plan)};
}

CairnStatus cairn__cairn_detect() {
  BEN_TRACE_FN("cairn__cairn_detect", "src/cairn.ben", 225);
  BEN_TRACE_LINE(226);
  auto cfg = config__autotakeout_load_config();
  BEN_TRACE_LINE(227);
  auto settings = config__load_gui_settings();
  BEN_TRACE_LINE(228);
  return cairn__cairn_detect_with(cfg, settings);
}

ben::Result<ben::String, ben::String> cairn__ensure_takeout_plan(const ben::String& repo_id, const ben::String& merged_path) {
  BEN_TRACE_FN("cairn__ensure_takeout_plan", "src/cairn.ben", 230);
  BEN_TRACE_LINE(231);
  auto rid = repo_id.trim();
  BEN_TRACE_LINE(232);
  if (rid.empty()) {
    return ben::Err(ben::String("Select a Cairn repository first."));
  }
  BEN_TRACE_LINE(234);
  auto cli = cairn__find_cairn_cli();
  BEN_TRACE_LINE(235);
  if (cli.empty()) {
    return ben::Err(ben::String("Cairn CLI was not found. Install or build ~/src/cairn first."));
  }
  BEN_TRACE_LINE(237);
  auto r = process__run_cmd(cli, ben::make_arr_or_tup(ben::String("plan"), ben::String("add"), ben::String("--name"), ben::String("Google Takeout"), ben::String("--repo"), ben::move(rid), ben::String("--path"), merged_path, ben::String("--schedule"), ben::String("manual"), ben::String("--tag"), ben::String("autotakeout")));
  BEN_TRACE_LINE(245);
  if ((!static_cast<bool>(r))) {
    return ben::Err(ben::String("Failed to create Cairn backup plan."));
  }
  BEN_TRACE_LINE(247);
  return ben::String("google-takeout");
}

ben::Result<ben::Array<SnapshotItem>, ben::String> cairn__fetch_snapshots(const ben::String& repo_id, bool all_tags) {
  BEN_TRACE_FN("cairn__fetch_snapshots", "src/cairn.ben", 249);
  BEN_TRACE_LINE(250);
  auto rid = repo_id.trim();
  BEN_TRACE_LINE(251);
  if (rid.empty()) {
    return ben::Err(ben::String("No Cairn repository selected."));
  }
  BEN_TRACE_LINE(253);
  auto cli = cairn__find_cairn_cli();
  BEN_TRACE_LINE(254);
  if (cli.empty()) {
    return ben::Err(ben::String("Cairn CLI was not found."));
  }
  BEN_TRACE_LINE(256);
  auto r = process__run_cmd(cli, ben::make_arr_or_tup(ben::String("snapshots"), ben::move(rid), ben::String("--json")));
  BEN_TRACE_LINE(257);
  if ((!static_cast<bool>(r))) {
    return ben::Err(ben::String("Failed to list snapshots via Cairn."));
  }
  BEN_TRACE_LINE(259);
  auto raw = r.unwrap_or(ben::String(""));
  BEN_TRACE_LINE(260);
  auto idx = ben::str_index_of(raw, ben::String("["));
  BEN_TRACE_LINE(261);
  if ((idx < static_cast<int64_t>(0LL))) {
    return ben::Err(ben::String("Unexpected Cairn snapshots JSON output"));
  }
  BEN_TRACE_LINE(263);
  auto arr_raw = config__json_balanced_at(raw, idx);
  BEN_TRACE_LINE(264);
  if (arr_raw.empty()) {
    ben::Array<SnapshotItem> empty_items;
    return empty_items;
  }
  BEN_TRACE_LINE(267);
  auto wrapped = (ben::String("{\"items\":") + ben::to_str(arr_raw) + ben::String("}"));
  BEN_TRACE_LINE(268);
  auto objs = config__json_extract_array(wrapped, ben::String("items"));
  BEN_TRACE_LINE(269);
  ben::Array<SnapshotItem> out;
  BEN_TRACE_LINE(270);
  { auto __ben_iter = objs;
  for (const auto& obj : __ben_iter) {
    auto id = config__json_str(obj, ben::String("id"), ben::String(""));
    auto sid = config__json_str(obj, ben::String("short_id"), ben::String(""));
    if ((sid.empty() && (__ben_field_or_len(id) >= static_cast<int64_t>(8LL)))) {
      sid = ben::ben_slice(id, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL));
    }
    auto tm = config__json_str(obj, ben::String("time"), ben::String(""));
    auto host = config__json_str(obj, ben::String("hostname"), ben::String(""));
    auto paths = config__json_extract_array(obj, ben::String("paths"));
    auto tags = config__json_extract_array(obj, ben::String("tags"));
    auto keep = all_tags;
    if ((!all_tags)) {
      { auto __ben_iter = tags;
      for (const auto& tg : __ben_iter) {
        if ((tg == ben::String("autotakeout"))) {
          keep = true;
        }
      } }
      if (tags.empty()) {
        keep = true;
      }
    }
    if (keep) {
      out.push_back(SnapshotItem{id, sid, tm, host, ben::str_join(paths, ben::String(", ")), ben::str_join(tags, ben::String(", "))});
    }
  } }
  BEN_TRACE_LINE(295);
  return out;
}

ben::Result<ben::String, ben::String> cairn__open_cairn(const ben::String& page, const ben::String& id) {
  BEN_TRACE_FN("cairn__open_cairn", "src/cairn.ben", 297);
  BEN_TRACE_LINE(298);
  auto tok = env__get_env_or(ben::String("XDG_ACTIVATION_TOKEN"), ben::String(""));
  BEN_TRACE_LINE(299);
  auto payload = json__obj(ben::make_arr_or_tup(json__kv(ben::String("token"), tok), json__kv(ben::String("page"), page), json__kv(ben::String("id"), id)));
  BEN_TRACE_LINE(304);
  auto db = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("io.github.benwbooth.Cairn"), ben::String("--object-path"), ben::String("/io/github/benwbooth/Cairn"), ben::String("--method"), ben::String("io.github.benwbooth.Cairn.Activate"), ben::move(payload)));
  BEN_TRACE_LINE(311);
  if ((!(!static_cast<bool>(db)))) {
    return ben::String("activated");
  }
  BEN_TRACE_LINE(313);
  auto gui = cairn__find_cairn_gui();
  BEN_TRACE_LINE(314);
  if (gui.empty()) {
    return ben::Err(ben::String("Cairn was not found on PATH (~/.local/bin/cairn)."));
  }
  BEN_TRACE_LINE(316);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(317);
  if (((page == ben::String("repo")) && (!id.empty()))) {
    args = ben::make_arr_or_tup(ben::String("--repo"), id);
  } else {
    if (((page == ben::String("plan")) && (!id.empty()))) {
      args = ben::make_arr_or_tup(ben::String("--plan"), id);
    } else {
      if ((!page.empty())) {
        args = ben::make_arr_or_tup(ben::String("--page"), page);
      }
    }
  }
  BEN_TRACE_LINE(323);
  (void)(ben::spawn_task([=]() mutable { (void)(process__run_cmd(gui, args));
}));
  BEN_TRACE_LINE(325);
  return ben::String("launched");
}

