#include "ben_common.hpp"

ben::String desktop__autotakeout_app_title() {
  BEN_TRACE_FN("desktop__autotakeout_app_title", "src/desktop.ben", 12);
  BEN_TRACE_LINE(13);
  return ben::String("Autotakeout");
}

bool desktop___notifications_disabled() {
  BEN_TRACE_FN("desktop___notifications_disabled", "src/desktop.ben", 15);
  BEN_TRACE_LINE(16);
  auto no_n = env__get_env_or(ben::String("AUTOTAKEOUT_NO_NOTIFY"), ben::String(""));
  BEN_TRACE_LINE(17);
  if ((!no_n.empty())) {
    return true;
  }
  BEN_TRACE_LINE(19);
  auto dbus = env__get_env_or(ben::String("DBUS_SESSION_BUS_ADDRESS"), ben::String(""));
  BEN_TRACE_LINE(20);
  return (dbus == ben::String("disabled:"));
}

void desktop__notify(const ben::String& summary, const ben::String& body, bool urgent) {
  BEN_TRACE_FN("desktop__notify", "src/desktop.ben", 22);
  BEN_TRACE_LINE(23);
  if (desktop___notifications_disabled()) {
    return;
  }
  BEN_TRACE_LINE(25);
  auto urg_byte = ben::String("byte 1");
  BEN_TRACE_LINE(26);
  auto timeout = ben::String("int32 8000");
  BEN_TRACE_LINE(27);
  if (urgent) {
    urg_byte = ben::String("byte 2");
    timeout = ben::String("int32 0");
  }
  BEN_TRACE_LINE(30);
  (void)(ben::spawn_task([=]() mutable { auto r = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("org.freedesktop.Notifications"), ben::String("--object-path"), ben::String("/org/freedesktop/Notifications"), ben::String("--method"), ben::String("org.freedesktop.Notifications.Notify"), ben::String("Autotakeout"), ben::String("0"), ben::String("autotakeout"), summary, body, ben::String("['default', 'Open Autotakeout', 'open', 'Open Autotakeout']"), (ben::String("{'urgency': <") + ben::to_str(urg_byte) + ben::String(">, 'desktop-entry': <'autotakeout'>}")), timeout));
if ((!static_cast<bool>(r))) {
  auto ns = process__which(ben::String("notify-send"));
  if ((!ns.empty())) {
    auto u = ben::String("normal");
    if (urgent) {
      u = ben::String("critical");
    }
    (void)(process__run_cmd(ns, ben::make_arr_or_tup(ben::String("-a"), ben::String("Autotakeout"), ben::String("-u"), u, summary, body)));
  }
}
return static_cast<int64_t>(0LL);
}));
}

void desktop__send_reminder_notification(const ben::String& summary, const ben::String& body) {
  BEN_TRACE_FN("desktop__send_reminder_notification", "src/desktop.ben", 49);
  BEN_TRACE_LINE(50);
  if (desktop___notifications_disabled()) {
    return;
  }
  BEN_TRACE_LINE(52);
  auto r = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("org.freedesktop.Notifications"), ben::String("--object-path"), ben::String("/org/freedesktop/Notifications"), ben::String("--method"), ben::String("org.freedesktop.Notifications.Notify"), ben::String("Autotakeout"), ben::String("0"), ben::String("autotakeout"), summary, body, ben::String("['default', 'Open Autotakeout', 'open', 'Open Autotakeout']"), ben::String("{'urgency': <byte 1>, 'desktop-entry': <'autotakeout'>}"), ben::String("0")));
  BEN_TRACE_LINE(62);
  if ((!static_cast<bool>(r))) {
    auto ns = process__which(ben::String("notify-send"));
    if ((!ns.empty())) {
      (void)(process__run_cmd(ns, ben::make_arr_or_tup(ben::String("-a"), ben::String("Autotakeout"), summary, body)));
    }
  }
}

ben::String desktop__find_latch_binary() {
  BEN_TRACE_FN("desktop__find_latch_binary", "src/desktop.ben", 67);
  BEN_TRACE_LINE(68);
  auto ov = env__get_env_or(ben::String("AUTOTAKEOUT_LATCH_BIN"), ben::String(""));
  BEN_TRACE_LINE(69);
  if (((!ov.trim().empty()) && ben::fs_exists(ov.trim()))) {
    return ov.trim();
  }
  BEN_TRACE_LINE(71);
  auto home = config__home_dir();
  BEN_TRACE_LINE(72);
  auto cands = ben::make_arr_or_tup((ben::to_str(home) + ben::String("/.local/bin/latch")), (ben::to_str(home) + ben::String("/.local/state/devloop/latch/bin/latch")));
  BEN_TRACE_LINE(76);
  { auto __ben_iter = cands;
  for (const auto& c : __ben_iter) {
    if (ben::fs_exists(c)) {
      return c;
    }
  } }
  BEN_TRACE_LINE(79);
  return process__which(ben::String("latch"));
}

bool desktop__latch_available() {
  BEN_TRACE_FN("desktop__latch_available", "src/desktop.ben", 81);
  BEN_TRACE_LINE(82);
  if ((!desktop__find_latch_binary().empty())) {
    return true;
  }
  BEN_TRACE_LINE(84);
  auto r = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("org.freedesktop.DBus"), ben::String("--object-path"), ben::String("/org/freedesktop/DBus"), ben::String("--method"), ben::String("org.freedesktop.DBus.NameHasOwner"), ben::String("io.github.benwbooth.Latch")));
  BEN_TRACE_LINE(91);
  if ((!(!static_cast<bool>(r)))) {
    auto out = r.unwrap_or(ben::String(""));
    if (ben::contains_any(out, ben::String("true"))) {
      return true;
    }
  }
  BEN_TRACE_LINE(95);
  return false;
}

ben::Result<ben::String, ben::String> desktop__open_latch(const ben::String& autotype_query, bool password_only) {
  BEN_TRACE_FN("desktop__open_latch", "src/desktop.ben", 97);
  BEN_TRACE_LINE(98);
  auto payload = ben::String("");
  BEN_TRACE_LINE(99);
  if ((!autotype_query.empty())) {
    if (password_only) {
      payload = json__obj(ben::make_arr_or_tup(json__kv_bool(ben::String("autotype"), true), json__kv(ben::String("search"), autotype_query), json__kv(ben::String("mode"), ben::String("pass"))));
    } else {
      payload = json__obj(ben::make_arr_or_tup(json__kv_bool(ben::String("autotype"), true), json__kv(ben::String("search"), autotype_query)));
    }
  } else {
    payload = json__obj([&]() { auto _v0 = json__kv_bool(ben::String("quickUnlock"), true); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
  }
  BEN_TRACE_LINE(107);
  auto db = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("io.github.benwbooth.Latch"), ben::String("--object-path"), ben::String("/io/github/benwbooth/Latch"), ben::String("--method"), ben::String("io.github.benwbooth.Latch.Activate"), ben::move(payload)));
  BEN_TRACE_LINE(114);
  if ((!(!static_cast<bool>(db)))) {
    return ben::String("activated");
  }
  BEN_TRACE_LINE(117);
  auto bin = desktop__find_latch_binary();
  BEN_TRACE_LINE(118);
  if (bin.empty()) {
    return ben::Err(ben::String("Latch was not found on PATH (~/.local/bin/latch)."));
  }
  BEN_TRACE_LINE(120);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(121);
  if ((!autotype_query.empty())) {
    args = ben::make_arr_or_tup(ben::String("--autotype"), autotype_query);
  }
  BEN_TRACE_LINE(123);
  (void)(ben::spawn_task([=]() mutable { (void)(process__run_cmd(bin, args));
}));
  BEN_TRACE_LINE(125);
  return ben::String("launched");
}

void desktop__open_path(const ben::String& path) {
  BEN_TRACE_FN("desktop__open_path", "src/desktop.ben", 127);
  BEN_TRACE_LINE(128);
  if (path.trim().empty()) {
    return;
  }
  BEN_TRACE_LINE(130);
  (void)(ben::spawn_task([=]() mutable { auto gr = process__which(ben::String("grove"));
return [&]() { if ((!gr.empty())) { (void)(process__run_cmd(gr, [&]() { auto _v0 = path; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
} else { (void)(process__run_cmd(ben::String("xdg-open"), [&]() { auto _v0 = path; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
} }();
}));
}

void desktop__show_in_file_manager(const ben::String& path) {
  BEN_TRACE_FN("desktop__show_in_file_manager", "src/desktop.ben", 137);
  BEN_TRACE_LINE(138);
  if (path.trim().empty()) {
    return;
  }
  BEN_TRACE_LINE(140);
  (void)(ben::spawn_task([=]() mutable { auto gr = process__which(ben::String("grove"));
auto done = false;
if ((!gr.empty())) {
  auto r = process__run_cmd(gr, ben::make_arr_or_tup(ben::String("--select"), path));
  if ((!(!static_cast<bool>(r)))) {
    done = true;
  }
}
if ((!done)) {
  auto uri = (ben::String("file://") + ben::to_str(path));
  auto db = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("org.freedesktop.FileManager1"), ben::String("--object-path"), ben::String("/org/freedesktop/FileManager1"), ben::String("--method"), ben::String("org.freedesktop.FileManager1.ShowItems"), (ben::String("['") + ben::to_str(uri) + ben::String("']")), ben::String("")));
  if ((!static_cast<bool>(db))) {
    auto pdir = fs__parent_dir(path);
    auto target = pdir;
    if (target.empty()) {
      target = path;
    }
    (void)(process__run_cmd(ben::String("xdg-open"), [&]() { auto _v0 = target; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }()));
  }
}
return static_cast<int64_t>(0LL);
}));
}

ben::String desktop__choose_path(const ben::String& current, bool directory, const ben::String& title) {
  BEN_TRACE_FN("desktop__choose_path", "src/desktop.ben", 163);
  BEN_TRACE_LINE(164);
  auto start_dir = config__expand_tilde(current);
  BEN_TRACE_LINE(165);
  if (start_dir.empty()) {
    start_dir = config__home_dir();
  }
  BEN_TRACE_LINE(167);
  auto kd = process__which(ben::String("kdialog"));
  BEN_TRACE_LINE(168);
  if ((!kd.empty())) {
    ben::Array<ben::String> args;
    if (directory) {
      args = ben::make_arr_or_tup(ben::String("--title"), title, ben::String("--getexistingdirectory"), start_dir);
    } else {
      args = ben::make_arr_or_tup(ben::String("--title"), title, ben::String("--getopenfilename"), start_dir);
    }
    auto r = process__run_cmd(kd, args);
    if ((!(!static_cast<bool>(r)))) {
      auto p = r.unwrap_or(ben::String("")).trim();
      if ((!p.empty())) {
        return p;
      }
    }
  }
  BEN_TRACE_LINE(179);
  auto zn = process__which(ben::String("zenity"));
  BEN_TRACE_LINE(180);
  if ((!zn.empty())) {
    auto args = ben::make_arr_or_tup(ben::String("--file-selection"), (ben::String("--title=") + ben::to_str(title)), (ben::String("--filename=") + ben::to_str(start_dir) + ben::String("/")));
    if (directory) {
      args.push_back(ben::String("--directory"));
    }
    auto r = process__run_cmd(zn, args);
    if ((!(!static_cast<bool>(r)))) {
      auto p = r.unwrap_or(ben::String("")).trim();
      if ((!p.empty())) {
        return p;
      }
    }
  }
  BEN_TRACE_LINE(189);
  return ben::String("");
}

void desktop__copy_text(const ben::String& text) {
  BEN_TRACE_FN("desktop__copy_text", "src/desktop.ben", 191);
  BEN_TRACE_LINE(192);
  if (text.empty()) {
    return;
  }
  BEN_TRACE_LINE(194);
  auto wc = process__which(ben::String("wl-copy"));
  BEN_TRACE_LINE(195);
  if ((!wc.empty())) {
    (void)(process__run_sh((ben::String("printf '%s' ") + ben::to_str(json__quote(text)) + ben::String(" | '") + ben::to_str(wc) + ben::String("'"))));
    return;
  }
  BEN_TRACE_LINE(198);
  auto xc = process__which(ben::String("xclip"));
  BEN_TRACE_LINE(199);
  if ((!xc.empty())) {
    (void)(process__run_sh((ben::String("printf '%s' ") + ben::to_str(json__quote(text)) + ben::String(" | '") + ben::to_str(xc) + ben::String("' -selection clipboard"))));
  }
}

ben::String desktop__clipboard_text() {
  BEN_TRACE_FN("desktop__clipboard_text", "src/desktop.ben", 202);
  BEN_TRACE_LINE(203);
  auto wp = process__which(ben::String("wl-paste"));
  BEN_TRACE_LINE(204);
  if ((!wp.empty())) {
    auto r = process__run_cmd(wp, [&]() { auto _v0 = ben::String("--no-newline"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
    if ((!(!static_cast<bool>(r)))) {
      return r.unwrap_or(ben::String(""));
    }
  }
  BEN_TRACE_LINE(208);
  auto xc = process__which(ben::String("xclip"));
  BEN_TRACE_LINE(209);
  if ((!xc.empty())) {
    auto r = process__run_cmd(xc, ben::make_arr_or_tup(ben::String("-o"), ben::String("-selection"), ben::String("clipboard")));
    if ((!(!static_cast<bool>(r)))) {
      return r.unwrap_or(ben::String(""));
    }
  }
  BEN_TRACE_LINE(213);
  return ben::String("");
}

bool desktop__tray_watcher_available() {
  BEN_TRACE_FN("desktop__tray_watcher_available", "src/desktop.ben", 215);
  BEN_TRACE_LINE(216);
  auto r = process__run_cmd(ben::String("gdbus"), ben::make_arr_or_tup(ben::String("call"), ben::String("--session"), ben::String("--dest"), ben::String("org.kde.StatusNotifierWatcher"), ben::String("--object-path"), ben::String("/StatusNotifierWatcher"), ben::String("--method"), ben::String("org.freedesktop.DBus.Peer.Ping")));
  BEN_TRACE_LINE(222);
  return (!(!static_cast<bool>(r)));
}

ben::String desktop__tray_status_line(bool running, bool waiting_email, bool due, int64_t days_since) {
  BEN_TRACE_FN("desktop__tray_status_line", "src/desktop.ben", 224);
  BEN_TRACE_LINE(225);
  if (waiting_email) {
    return ben::String("Waiting for Takeout email from Google…");
  }
  BEN_TRACE_LINE(227);
  if (running) {
    return ben::String("Autotakeout · Running");
  }
  BEN_TRACE_LINE(229);
  if (due) {
    return ben::String("Monthly Takeout due");
  }
  BEN_TRACE_LINE(231);
  if ((days_since == static_cast<int64_t>(0LL))) {
    return ben::String("Up to date · Backed up today");
  }
  BEN_TRACE_LINE(233);
  if ((days_since > static_cast<int64_t>(0LL))) {
    return (ben::String("Up to date · Last backup ") + ben::to_str(days_since) + ben::String("d ago"));
  }
  BEN_TRACE_LINE(235);
  return ben::String("Autotakeout · Ready");
}

ben::String desktop___sock_path() {
  BEN_TRACE_FN("desktop___sock_path", "src/desktop.ben", 237);
  BEN_TRACE_LINE(238);
  auto rt = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String("/tmp"));
  BEN_TRACE_LINE(239);
  return (ben::to_str(rt) + ben::String("/autotakeout-ben.sock"));
}

bool desktop__single_claim_or_forward(bool background) {
  BEN_TRACE_FN("desktop__single_claim_or_forward", "src/desktop.ben", 241);
  BEN_TRACE_LINE(242);
  auto is_test = (!env__get_env_or(ben::String("AUTOTAKEOUT_TEST"), ben::String("")).empty());
  BEN_TRACE_LINE(243);
  auto is_shot = ((!env__get_env_or(ben::String("AUTOTAKEOUT_SCREENSHOT"), ben::String("")).empty()) || (!env__get_env_or(ben::String("BENUI_SCREENSHOT"), ben::String("")).empty()));
  BEN_TRACE_LINE(244);
  if ((is_test || is_shot)) {
    return true;
  }
  BEN_TRACE_LINE(246);
  auto sp = desktop___sock_path();
  BEN_TRACE_LINE(247);
  auto fd = net__unix_connect(sp, static_cast<int64_t>(250LL));
  BEN_TRACE_LINE(248);
  if ((fd >= static_cast<int64_t>(0LL))) {
    auto msg = ben::String("show\n");
    if (background) {
      msg = ben::String("ping\n");
    }
    (void)(net__unix_write(fd, msg));
    net__unix_close(fd);
    return false;
  }
  BEN_TRACE_LINE(255);
  return true;
}

