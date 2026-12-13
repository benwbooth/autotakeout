#include "ben_common.hpp"

PromptRequest runner__prompt_empty() {
  BEN_TRACE_FN("runner__prompt_empty", "src/runner.ben", 57);
  BEN_TRACE_LINE(58);
  return PromptRequest{false, ben::String(""), ben::String(""), ben::String(""), ben::String(""), false};
}

TakeoutRunOptions runner__default_run_options() {
  BEN_TRACE_FN("runner__default_run_options", "src/runner.ben", 67);
  BEN_TRACE_LINE(68);
  return TakeoutRunOptions{false, false, false, false, false};
}

RunnerState runner__runner_new() {
  BEN_TRACE_FN("runner__runner_new", "src/runner.ben", 76);
  BEN_TRACE_LINE(77);
  return RunnerState{false, ben::String(""), ben::String(""), ben::String(""), ben::String(""), static_cast<int64_t>(0LL), false, static_cast<int64_t>(0LL), ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), ben::String(""), ben::String(""), false, ben::String(""), static_cast<int64_t>(0LL), false, ben::String("Ready. Click \"Start Takeout Run\" to begin watching Gmail and downloading your Google Takeout archives."), {}, static_cast<int64_t>(0LL)};
}

void runner__append_log(RunnerState& r, const ben::String& line) {
  BEN_TRACE_FN("runner__append_log", "src/runner.ben", 108);
  BEN_TRACE_LINE(109);
  r.log_lines.push_back(line);
  BEN_TRACE_LINE(110);
  if ((__ben_field_or_len(r.log_lines) > static_cast<int64_t>(500LL))) {
    r.log_lines = ben::ben_slice(r.log_lines, (__ben_field_or_len(r.log_lines) - static_cast<int64_t>(500LL)), static_cast<int64_t>(r.log_lines.size()));
  }
  BEN_TRACE_LINE(112);
  r.last_log = ben::str_join(r.log_lines, ben::String("\n"));
}

void runner__clear_log(RunnerState& r) {
  BEN_TRACE_FN("runner__clear_log", "src/runner.ben", 114);
  BEN_TRACE_LINE(115);
  r.log_lines = {};
  BEN_TRACE_LINE(116);
  r.last_log = ben::String("");
}

ben::String runner___shell_quote(const ben::String& s) {
  BEN_TRACE_FN("runner___shell_quote", "src/runner.ben", 118);
  BEN_TRACE_LINE(119);
  auto escaped = string__replace(s, ben::make_arr_or_tup(ben::String("'"), ben::String("'\\''")));
  BEN_TRACE_LINE(120);
  return (ben::String("'") + ben::to_str(escaped) + ben::String("'"));
}

ben::String runner___build_python_cmd(const AutotakeoutConfig& cfg, const ben::Array<ben::String>& extra_args) {
  BEN_TRACE_FN("runner___build_python_cmd", "src/runner.ben", 122);
  BEN_TRACE_LINE(123);
  auto sdir = cfg.script_dir;
  BEN_TRACE_LINE(124);
  auto script = (ben::to_str(sdir) + ben::String("/autotakeout.py"));
  BEN_TRACE_LINE(125);
  auto py = env__get_env_or(ben::String("AUTOTAKEOUT_PYTHON"), ben::String(""));
  BEN_TRACE_LINE(126);
  ben::Array<ben::String> parts;
  BEN_TRACE_LINE(127);
  if ((!py.empty())) {
    parts.push_back(runner___shell_quote(py));
    parts.push_back(runner___shell_quote(script));
  } else {
    auto uv = process__which(ben::String("uv"));
    if ((!uv.empty())) {
      parts.push_back(runner___shell_quote(uv));
      parts.push_back(ben::String("run"));
      parts.push_back(ben::String("--project"));
      parts.push_back(runner___shell_quote(sdir));
      parts.push_back(runner___shell_quote(script));
    } else {
      parts.push_back(ben::String("python3"));
      parts.push_back(runner___shell_quote(script));
    }
  }
  BEN_TRACE_LINE(141);
  { auto __ben_iter = extra_args;
  for (const auto& a : __ben_iter) {
    parts.push_back(runner___shell_quote(a));
  } }
  BEN_TRACE_LINE(143);
  return (ben::String("cd ") + ben::to_str(runner___shell_quote(sdir)) + ben::String(" && AUTOTAKEOUT_GUI=1 PYTHONUNBUFFERED=1 ") + ben::to_str(ben::str_join(parts, ben::String(" "))));
}

void runner___spawn_logged_cmd(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const ben::String& kind, const ben::String& label, const ben::String& phase, const ben::String& cmd_str) {
  BEN_TRACE_FN("runner___spawn_logged_cmd", "src/runner.ben", 145);
  BEN_TRACE_LINE(146);
  r.running = true;
  BEN_TRACE_LINE(147);
  r.kind = kind;
  BEN_TRACE_LINE(148);
  r.label = label;
  BEN_TRACE_LINE(149);
  r.phase = phase;
  BEN_TRACE_LINE(150);
  r.phase_detail = label;
  BEN_TRACE_LINE(151);
  r.started_at = ben::time_unix_secs();
  BEN_TRACE_LINE(152);
  r.waiting_email = false;
  BEN_TRACE_LINE(153);
  r.exit_status = ben::String("");
  BEN_TRACE_LINE(154);
  r.error_message = ben::String("");
  BEN_TRACE_LINE(155);
  r.attention_message = ben::String("");
  BEN_TRACE_LINE(156);
  runner__append_log(r, (ben::String("▶ ") + ben::to_str(label)));
  BEN_TRACE_LINE(158);
  (void)(ben::spawn_task([=]() mutable { auto out = ben::or_else(ben::proc_exec(ben::String("/bin/sh"), ben::make_arr_or_tup(ben::String("-c"), (ben::String("{ ") + ben::to_str(cmd_str) + ben::String(" ; } 2>&1; echo __BEN_RC__:$?")))), ben::String("__BEN_RC__:1"));
{ auto __ben_iter = ben::str_split(out, ben::String("\n"));
for (const auto& ln : __ben_iter) {
  if (ben::str_starts_with(ln, ben::String("__BEN_RC__:"))) {
    auto rc_s = ben::ben_slice(ln, static_cast<int64_t>(11LL), static_cast<int64_t>(ln.size())).trim();
    ch.send((ben::String("DONE:") + ben::to_str(kind) + ben::String(":") + ben::to_str(rc_s)));
    (void)(pending.fetch_add(static_cast<int64_t>(1LL)));
  } else {
    if ((!ln.trim().empty())) {
      ch.send((ben::String("LOG:") + ben::to_str(ln)));
      (void)(pending.fetch_add(static_cast<int64_t>(1LL)));
    }
  }
} }
}));
}

bool runner__handle_runner_msg(RunnerState& r, PromptRequest& p, const ben::String& msg) {
  BEN_TRACE_FN("runner__handle_runner_msg", "src/runner.ben", 169);
  BEN_TRACE_LINE(170);
  if (ben::str_starts_with(msg, ben::String("LOG:"))) {
    auto line = ben::ben_slice(msg, static_cast<int64_t>(4LL), static_cast<int64_t>(msg.size()));
    if (ben::str_starts_with(line, ben::String("@@AUTOTAKEOUT_EVENT "))) {
      auto payload = ben::ben_slice(line, static_cast<int64_t>(20LL), static_cast<int64_t>(line.size())).trim();
      auto ev = config__json_str(payload, ben::String("event"), ben::String(""));
      if ((ev == ben::String("phase"))) {
        r.phase = config__json_str(payload, ben::String("phase"), r.phase);
        r.phase_detail = config__json_str(payload, ben::String("detail"), r.phase_detail);
        r.waiting_email = (r.phase == ben::String("waiting_email"));
        r.next_check_unix = config__json_i64(payload, ben::String("next_check_unix"), static_cast<int64_t>(0LL));
      } else {
        if ((ev == ben::String("attention"))) {
          r.attention_message = config__json_str(payload, ben::String("message"), ben::String(""));
        } else {
          if ((ev == ben::String("prompt"))) {
            p.active = true;
            p.kind = config__json_str(payload, ben::String("kind"), ben::String("enter"));
            p.title = config__json_str(payload, ben::String("title"), ben::String("Input Required"));
            p.message = config__json_str(payload, ben::String("message"), ben::String(""));
            p.default_val = config__json_str(payload, ben::String("default"), ben::String(""));
          } else {
            if ((ev == ben::String("download"))) {
              r.phase = ben::String("downloading");
              r.download_filename = config__json_str(payload, ben::String("filename"), r.download_filename);
              r.download_index = config__json_i64(payload, ben::String("index"), r.download_index);
              r.download_total = config__json_i64(payload, ben::String("total"), r.download_total);
              r.download_received = config__json_i64(payload, ben::String("received"), r.download_received);
              r.download_total_bytes = config__json_i64(payload, ben::String("total_bytes"), r.download_total_bytes);
            } else {
              if ((ev == ben::String("extract"))) {
                r.phase = ben::String("extracting");
                r.extract_filename = config__json_str(payload, ben::String("filename"), r.extract_filename);
                r.extract_index = config__json_i64(payload, ben::String("index"), r.extract_index);
                r.extract_done = config__json_i64(payload, ben::String("done"), r.extract_done);
                r.extract_total = config__json_i64(payload, ben::String("total"), r.extract_total);
                r.extract_percent = config__json_i64(payload, ben::String("percent"), r.extract_percent);
              }
            }
          }
        }
      }
    } else {
      runner__append_log(r, line);
    }
    return true;
  }
  BEN_TRACE_LINE(206);
  if (ben::str_starts_with(msg, ben::String("DONE:"))) {
    auto rest = ben::ben_slice(msg, static_cast<int64_t>(5LL), static_cast<int64_t>(msg.size()));
    auto colon = ben::str_index_of(rest, ben::String(":"));
    auto kind = rest;
    int64_t rc = static_cast<int64_t>(0LL);
    if ((colon >= static_cast<int64_t>(0LL))) {
      kind = ben::ben_slice(rest, static_cast<int64_t>(0LL), colon);
      rc = string__parse_i64(ben::ben_slice(rest, (colon + static_cast<int64_t>(1LL)), static_cast<int64_t>(rest.size())), static_cast<int64_t>(1LL));
    }
    r.running = false;
    r.waiting_email = false;
    r.pid = static_cast<int64_t>(0LL);
    p.active = false;
    auto status = ben::String("success");
    auto summary = (ben::to_str(r.label) + ben::String(" completed successfully"));
    if ((rc != static_cast<int64_t>(0LL))) {
      status = ben::String("error");
      r.exit_status = ben::String("error");
      r.error_message = (ben::String("Exited with code ") + ben::to_str(rc));
      summary = (ben::to_str(r.label) + ben::String(" failed (exit ") + ben::to_str(rc) + ben::String(")"));
      if ((kind == ben::String("takeout"))) {
        r.resumable = true;
      }
    } else {
      r.exit_status = ben::String("success");
      r.resumable = false;
    }
    runner__append_log(r, (ben::String("■ ") + ben::to_str(summary)));
    auto counts = ((kind == ben::String("takeout")) || (kind == ben::String("backup")));
    (void)(config__record_run_history(kind, r.started_at, status, summary, counts));
    return true;
  }
  BEN_TRACE_LINE(234);
  return false;
}

void runner__start_takeout(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const AutotakeoutConfig& cfg, const GuiSettings& settings, const CairnStatus& cairn_st, const TakeoutRunOptions& opts) {
  BEN_TRACE_FN("runner__start_takeout", "src/runner.ben", 236);
  BEN_TRACE_LINE(237);
  if (r.running) {
    return;
  }
  BEN_TRACE_LINE(239);
  ben::Array<ben::String> args = ben::make_arr_or_tup(ben::String("--poll"), ben::to_str(settings.poll_seconds), ben::String("--timeout"), ben::String("0"), ben::String("--downloader"), settings.downloader);
  BEN_TRACE_LINE(244);
  if ((!cfg.products.empty())) {
    args.push_back(ben::String("--products"));
    args.push_back(ben::str_join(cfg.products, ben::String(",")));
  }
  BEN_TRACE_LINE(247);
  if (settings.create_export) {
    args.push_back(ben::String("--create-export"));
  } else {
    args.push_back(ben::String("--no-create-export"));
  }
  BEN_TRACE_LINE(251);
  if (opts.new_export) {
    args.push_back(ben::String("--new-export"));
  }
  BEN_TRACE_LINE(253);
  if (opts.force_login) {
    args.push_back(ben::String("--force-login"));
  }
  BEN_TRACE_LINE(255);
  if (opts.force_clean_raw) {
    args.push_back(ben::String("--force"));
  }
  BEN_TRACE_LINE(257);
  if (opts.skip_extract) {
    args.push_back(ben::String("--skip-extract"));
  }
  BEN_TRACE_LINE(259);
  args.push_back(ben::String("--no-restic"));
  BEN_TRACE_LINE(260);
  auto cmd = runner___build_python_cmd(cfg, args);
  BEN_TRACE_LINE(261);
  auto lbl = ben::String("Google Takeout Run");
  BEN_TRACE_LINE(262);
  if (((cairn_st.using_cairn && (!opts.skip_restic)) && settings.restic_enabled)) {
    lbl = ben::String("Google Takeout + Cairn Backup");
  }
  BEN_TRACE_LINE(264);
  runner___spawn_logged_cmd(r, ch, pending, ben::String("takeout"), lbl, ben::String("starting"), cmd);
}

void runner__start_backup(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const AutotakeoutConfig& cfg, const GuiSettings& settings, const CairnStatus& cairn_st) {
  BEN_TRACE_FN("runner__start_backup", "src/runner.ben", 266);
  BEN_TRACE_LINE(267);
  if (r.running) {
    return;
  }
  BEN_TRACE_LINE(269);
  if ((cairn_st.using_cairn && (!cairn_st.cli_path.empty()))) {
    auto plan = cairn_st.effective_plan_id;
    if (plan.empty()) {
      auto merged_p = config__resolve_path(cfg.script_dir, cfg.merged_dir);
      auto pr = cairn__ensure_takeout_plan(cairn_st.effective_repo_id, merged_p);
      if ((!(!static_cast<bool>(pr)))) {
        plan = pr.unwrap_or(ben::String("google-takeout"));
      }
    }
    auto args = ben::make_arr_or_tup(cairn_st.cli_path, ben::String("run"));
    if ((!plan.empty())) {
      args.push_back(ben::move(plan));
    }
    auto cmd = ben::str_join(args, ben::String(" "));
    runner___spawn_logged_cmd(r, ch, pending, ben::String("backup"), ben::String("Backup via Cairn"), ben::String("backup"), cmd);
  } else {
    auto cmd = runner___build_python_cmd(cfg, [&]() { auto _v0 = ben::String("backup"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
    runner___spawn_logged_cmd(r, ch, pending, ben::String("backup"), ben::String("Restic Backup"), ben::String("backup"), cmd);
  }
}

void runner__start_verify(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const AutotakeoutConfig& cfg, const GuiSettings& settings, const CairnStatus& cairn_st, bool full) {
  BEN_TRACE_FN("runner__start_verify", "src/runner.ben", 285);
  BEN_TRACE_LINE(286);
  if (r.running) {
    return;
  }
  BEN_TRACE_LINE(288);
  if ((cairn_st.using_cairn && (!cairn_st.cli_path.empty()))) {
    auto subset = settings.restic_check_subset.trim();
    if ((full || settings.restic_full_check)) {
      subset = ben::String("100%");
    }
    auto cmd = (ben::to_str(runner___shell_quote(cairn_st.cli_path)) + ben::String(" check ") + ben::to_str(runner___shell_quote(cairn_st.effective_repo_id)));
    if ((!subset.empty())) {
      cmd += (ben::String(" --read-data-subset ") + ben::to_str(runner___shell_quote(subset)));
    }
    runner___spawn_logged_cmd(r, ch, pending, ben::String("verify"), ben::String("Verify Backup via Cairn"), ben::String("verifying"), cmd);
  } else {
    auto args = [&]() { auto _v0 = ben::String("verify"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
    if ((full || settings.restic_full_check)) {
      args.push_back(ben::String("--restic-full-check"));
    } else {
      if ((!settings.restic_check_subset.trim().empty())) {
        args.push_back(ben::String("--restic-check-subset"));
        args.push_back(settings.restic_check_subset.trim());
      }
    }
    auto cmd = runner___build_python_cmd(cfg, args);
    runner___spawn_logged_cmd(r, ch, pending, ben::String("verify"), ben::String("Verify Restic Backup"), ben::String("verifying"), cmd);
  }
}

void runner__start_extract(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const AutotakeoutConfig& cfg) {
  BEN_TRACE_FN("runner__start_extract", "src/runner.ben", 306);
  BEN_TRACE_LINE(307);
  if (r.running) {
    return;
  }
  BEN_TRACE_LINE(309);
  auto cmd = runner___build_python_cmd(cfg, [&]() { auto _v0 = ben::String("extract"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  BEN_TRACE_LINE(310);
  runner___spawn_logged_cmd(r, ch, pending, ben::String("extract"), ben::String("Extract Archives"), ben::String("extracting"), cmd);
}

void runner__start_login(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const AutotakeoutConfig& cfg) {
  BEN_TRACE_FN("runner__start_login", "src/runner.ben", 312);
  BEN_TRACE_LINE(313);
  if (r.running) {
    return;
  }
  BEN_TRACE_LINE(315);
  auto args = [&]() { auto _v0 = ben::String("login"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(316);
  if ((!cfg.credentials.trim().empty())) {
    args.push_back(ben::String("--credentials"));
    args.push_back(cfg.credentials.trim());
  }
  BEN_TRACE_LINE(319);
  auto cmd = runner___build_python_cmd(cfg, args);
  BEN_TRACE_LINE(320);
  runner___spawn_logged_cmd(r, ch, pending, ben::String("login"), ben::String("Google & Gmail Login"), ben::String("browser"), cmd);
}

void runner__start_prune(RunnerState& r, const ben::Channel<ben::String>& ch, const ben::AtomicI64& pending, const AutotakeoutConfig& cfg, const CairnStatus& cairn_st, int64_t keep_last, bool dry_run) {
  BEN_TRACE_FN("runner__start_prune", "src/runner.ben", 322);
  BEN_TRACE_LINE(323);
  if (r.running) {
    return;
  }
  BEN_TRACE_LINE(325);
  if ((cairn_st.using_cairn && (!cairn_st.cli_path.empty()))) {
    auto cmd = (ben::to_str(runner___shell_quote(cairn_st.cli_path)) + ben::String(" prune ") + ben::to_str(runner___shell_quote(cairn_st.effective_repo_id)) + ben::String(" --keep-last ") + ben::to_str(keep_last));
    if (dry_run) {
      cmd += ben::String(" --dry-run");
    }
    auto lbl = ben::String("Prune Older Snapshots");
    if (dry_run) {
      lbl = ben::String("Prune Dry-Run Preview");
    }
    runner___spawn_logged_cmd(r, ch, pending, ben::String("prune"), lbl, ben::String("verifying"), cmd);
  } else {
    auto args = ben::make_arr_or_tup(ben::String("prune"), ben::String("--keep-last"), ben::to_str(keep_last));
    if (dry_run) {
      args.push_back(ben::String("--dry-run"));
    }
    auto cmd = runner___build_python_cmd(cfg, args);
    runner___spawn_logged_cmd(r, ch, pending, ben::String("prune"), ben::String("Prune Older Snapshots"), ben::String("verifying"), cmd);
  }
}

void runner__check_gmail_now(RunnerState& r) {
  BEN_TRACE_FN("runner__check_gmail_now", "src/runner.ben", 340);
  BEN_TRACE_LINE(341);
  if ((r.pid > static_cast<int64_t>(0LL))) {
    (void)(process__run_cmd(ben::String("kill"), ben::make_arr_or_tup(ben::String("-USR1"), ben::to_str(r.pid))));
  }
  BEN_TRACE_LINE(343);
  runner__append_log(r, ben::String("↻ Requested immediate Gmail check (SIGUSR1)"));
}

void runner__stop_run(RunnerState& r) {
  BEN_TRACE_FN("runner__stop_run", "src/runner.ben", 345);
  BEN_TRACE_LINE(346);
  if ((r.pid > static_cast<int64_t>(0LL))) {
    (void)(process__run_cmd(ben::String("kill"), ben::make_arr_or_tup(ben::String("-INT"), ben::to_str(r.pid))));
  }
  BEN_TRACE_LINE(348);
  r.running = false;
  BEN_TRACE_LINE(349);
  r.waiting_email = false;
  BEN_TRACE_LINE(350);
  r.exit_status = ben::String("stopped");
  BEN_TRACE_LINE(351);
  if ((r.kind == ben::String("takeout"))) {
    r.resumable = true;
  }
  BEN_TRACE_LINE(353);
  runner__append_log(r, ben::String("■ Stopped by user"));
  BEN_TRACE_LINE(354);
  (void)(config__record_run_history(r.kind, r.started_at, ben::String("stopped"), (ben::to_str(r.label) + ben::String(" stopped")), false));
}

void runner__mount_snapshot(RunnerState& r, const ben::String& snap_id) {
  BEN_TRACE_FN("runner__mount_snapshot", "src/runner.ben", 356);
  BEN_TRACE_LINE(357);
  auto target = snap_id.trim();
  BEN_TRACE_LINE(358);
  if (target.empty()) {
    target = ben::String("latest");
  }
  BEN_TRACE_LINE(360);
  r.mount_active = true;
  BEN_TRACE_LINE(361);
  r.mount_snap_id = target;
  BEN_TRACE_LINE(362);
  runner__append_log(r, (ben::String("Mounted snapshot ") + ben::to_str(target)));
}

void runner__unmount_snapshot(RunnerState& r) {
  BEN_TRACE_FN("runner__unmount_snapshot", "src/runner.ben", 364);
  BEN_TRACE_LINE(365);
  if ((r.mount_pid > static_cast<int64_t>(0LL))) {
    (void)(process__run_cmd(ben::String("kill"), ben::make_arr_or_tup(ben::String("-INT"), ben::to_str(r.mount_pid))));
  }
  BEN_TRACE_LINE(367);
  r.mount_active = false;
  BEN_TRACE_LINE(368);
  r.mount_snap_id = ben::String("");
  BEN_TRACE_LINE(369);
  r.mount_pid = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(370);
  runner__append_log(r, ben::String("Unmounted restic snapshot"));
}

