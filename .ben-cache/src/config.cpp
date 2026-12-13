#include "ben_common.hpp"

ben::String config__home_dir() {
  BEN_TRACE_FN("config__home_dir", "src/config.ben", 80);
  BEN_TRACE_LINE(81);
  return env__get_env_or(ben::String("HOME"), ben::String("/tmp"));
}

ben::String config__xdg_config_home() {
  BEN_TRACE_FN("config__xdg_config_home", "src/config.ben", 83);
  BEN_TRACE_LINE(84);
  auto xdg = env__get_env_or(ben::String("XDG_CONFIG_HOME"), ben::String(""));
  BEN_TRACE_LINE(85);
  if ((!xdg.empty())) {
    return xdg;
  }
  BEN_TRACE_LINE(87);
  return (ben::to_str(config__home_dir()) + ben::String("/.config"));
}

ben::String config__xdg_state_home() {
  BEN_TRACE_FN("config__xdg_state_home", "src/config.ben", 89);
  BEN_TRACE_LINE(90);
  auto xdg = env__get_env_or(ben::String("XDG_STATE_HOME"), ben::String(""));
  BEN_TRACE_LINE(91);
  if ((!xdg.empty())) {
    return xdg;
  }
  BEN_TRACE_LINE(93);
  return (ben::to_str(config__home_dir()) + ben::String("/.local/state"));
}

ben::String config__config_dir() {
  BEN_TRACE_FN("config__config_dir", "src/config.ben", 95);
  BEN_TRACE_LINE(96);
  return (ben::to_str(config__xdg_config_home()) + ben::String("/autotakeout"));
}

ben::String config__state_dir() {
  BEN_TRACE_FN("config__state_dir", "src/config.ben", 98);
  BEN_TRACE_LINE(99);
  return (ben::to_str(config__xdg_state_home()) + ben::String("/autotakeout"));
}

ben::String config__config_file() {
  BEN_TRACE_FN("config__config_file", "src/config.ben", 101);
  BEN_TRACE_LINE(102);
  return (ben::to_str(config__config_dir()) + ben::String("/config.json"));
}

ben::String config__gui_settings_file() {
  BEN_TRACE_FN("config__gui_settings_file", "src/config.ben", 104);
  BEN_TRACE_LINE(105);
  return (ben::to_str(config__config_dir()) + ben::String("/gui.json"));
}

ben::String config__history_file() {
  BEN_TRACE_FN("config__history_file", "src/config.ben", 107);
  BEN_TRACE_LINE(108);
  return (ben::to_str(config__state_dir()) + ben::String("/gui-history.json"));
}

ben::String config__secrets_file() {
  BEN_TRACE_FN("config__secrets_file", "src/config.ben", 110);
  BEN_TRACE_LINE(111);
  return (ben::to_str(config__state_dir()) + ben::String("/secrets.json"));
}

ben::String config__links_file() {
  BEN_TRACE_FN("config__links_file", "src/config.ben", 113);
  BEN_TRACE_LINE(114);
  return (ben::to_str(config__state_dir()) + ben::String("/links.json"));
}

ben::String config__default_token_file() {
  BEN_TRACE_FN("config__default_token_file", "src/config.ben", 116);
  BEN_TRACE_LINE(117);
  return (ben::to_str(config__state_dir()) + ben::String("/gmail-token.json"));
}

ben::String config__default_profile_dir() {
  BEN_TRACE_FN("config__default_profile_dir", "src/config.ben", 119);
  BEN_TRACE_LINE(120);
  return (ben::to_str(config__state_dir()) + ben::String("/browser-profile"));
}

ben::String config__default_restic_password_file() {
  BEN_TRACE_FN("config__default_restic_password_file", "src/config.ben", 122);
  BEN_TRACE_LINE(123);
  return (ben::to_str(config__state_dir()) + ben::String("/restic-password"));
}

ben::String config__hearth_settings_file() {
  BEN_TRACE_FN("config__hearth_settings_file", "src/config.ben", 125);
  BEN_TRACE_LINE(126);
  return (ben::to_str(config__xdg_config_home()) + ben::String("/hearth/settings.json"));
}

ben::String config__systemd_user_dir() {
  BEN_TRACE_FN("config__systemd_user_dir", "src/config.ben", 128);
  BEN_TRACE_LINE(129);
  auto ov = env__get_env_or(ben::String("AUTOTAKEOUT_SYSTEMD_DIR"), ben::String(""));
  BEN_TRACE_LINE(130);
  if ((!ov.empty())) {
    return ov;
  }
  BEN_TRACE_LINE(132);
  return (ben::to_str(config__xdg_config_home()) + ben::String("/systemd/user"));
}

ben::String config__expand_tilde(const ben::String& raw) {
  BEN_TRACE_FN("config__expand_tilde", "src/config.ben", 134);
  BEN_TRACE_LINE(135);
  auto s = raw.trim();
  BEN_TRACE_LINE(136);
  if ((s == ben::String("~"))) {
    return config__home_dir();
  }
  BEN_TRACE_LINE(138);
  if (ben::str_starts_with(s, ben::String("~/"))) {
    return (ben::to_str(config__home_dir()) + ben::String("/") + ben::to_str(ben::ben_slice(s, static_cast<int64_t>(2LL), static_cast<int64_t>(s.size()))));
  }
  BEN_TRACE_LINE(140);
  return s;
}

ben::String config__find_script_dir() {
  BEN_TRACE_FN("config__find_script_dir", "src/config.ben", 142);
  BEN_TRACE_LINE(143);
  auto ov = env__get_env_or(ben::String("AUTOTAKEOUT_SCRIPT_DIR"), ben::String(""));
  BEN_TRACE_LINE(144);
  if (((!ov.empty()) && ben::fs_exists((ben::to_str(ov) + ben::String("/autotakeout.py"))))) {
    return ov;
  }
  BEN_TRACE_LINE(146);
  auto cwd = ben::or_else(env__current_dir(), ben::String(""));
  BEN_TRACE_LINE(147);
  if (((!cwd.empty()) && ben::fs_exists((ben::to_str(cwd) + ben::String("/autotakeout.py"))))) {
    return cwd;
  }
  BEN_TRACE_LINE(149);
  { auto __ben_iter = ben::make_arr_or_tup(ben::String("/home/ben/src/autotakeout-ben"), ben::String("/home/ben/src/autotakeout"));
  for (const auto& ref_dir : __ben_iter) {
    if (ben::fs_exists((ben::to_str(ref_dir) + ben::String("/autotakeout.py")))) {
      return ref_dir;
    }
  } }
  BEN_TRACE_LINE(152);
  return cwd;
}

ben::String config__resolve_path(const ben::String& base, const ben::String& raw) {
  BEN_TRACE_FN("config__resolve_path", "src/config.ben", 154);
  BEN_TRACE_LINE(155);
  auto p = config__expand_tilde(raw);
  BEN_TRACE_LINE(156);
  if (p.empty()) {
    return base;
  }
  BEN_TRACE_LINE(158);
  if (ben::str_starts_with(p, ben::String("/"))) {
    return p;
  }
  BEN_TRACE_LINE(160);
  return (ben::to_str(base) + ben::String("/") + ben::to_str(p));
}

ben::Result<ben::String, ben::String> config__write_private_file(const ben::String& path, const ben::String& content) {
  BEN_TRACE_FN("config__write_private_file", "src/config.ben", 162);
  BEN_TRACE_LINE(163);
  auto pdir = fs__parent_dir(path);
  BEN_TRACE_LINE(164);
  if ((!pdir.empty())) {
    (void)(fs__mkdir_p(pdir));
  }
  BEN_TRACE_LINE(166);
  auto wr = fs__write_file(path, content, static_cast<int64_t>(384LL));
  BEN_TRACE_LINE(167);
  if ((!static_cast<bool>(wr))) {
    return ben::Err((ben::String("failed to write ") + ben::to_str(path)));
  }
  BEN_TRACE_LINE(169);
  (void)(fs__chmod(path, static_cast<int64_t>(384LL)));
  BEN_TRACE_LINE(170);
  return path;
}

int64_t config___find_json_value_start(const ben::String& raw, const ben::String& key) {
  BEN_TRACE_FN("config___find_json_value_start", "src/config.ben", 172);
  BEN_TRACE_LINE(173);
  auto needle = (ben::String("\"") + ben::to_str(key) + ben::String("\""));
  BEN_TRACE_LINE(174);
  auto n = __ben_field_or_len(raw);
  BEN_TRACE_LINE(175);
  auto nl = __ben_field_or_len(needle);
  BEN_TRACE_LINE(176);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(177);
  auto in_str = false;
  BEN_TRACE_LINE(178);
  auto esc = false;
  BEN_TRACE_LINE(179);
  while (((i + nl) <= n)) {
    auto b = ben::str_byte_at(raw, i);
    if (esc) {
      esc = false;
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if (in_str) {
      if ((b == static_cast<int64_t>(92LL))) {
        esc = true;
        i += static_cast<int64_t>(1LL);
        continue;
      }
      if ((b == static_cast<int64_t>(34LL))) {
        in_str = false;
      }
    } else {
      if ((b == static_cast<int64_t>(34LL))) {
        auto matched = true;
        int64_t k = static_cast<int64_t>(0LL);
        while ((k < nl)) {
          if ((ben::str_byte_at(raw, (i + k)) != ben::str_byte_at(needle, k))) {
            matched = false;
            break;
          }
          k += static_cast<int64_t>(1LL);
        }
        if (matched) {
          auto j = (i + nl);
          while ((j < n)) {
            auto wb = ben::str_byte_at(raw, j);
            if (((((wb == static_cast<int64_t>(32LL)) || (wb == static_cast<int64_t>(9LL))) || (wb == static_cast<int64_t>(10LL))) || (wb == static_cast<int64_t>(13LL)))) {
              j += static_cast<int64_t>(1LL);
            } else {
              break;
            }
          }
          if (((j < n) && (ben::str_byte_at(raw, j) == static_cast<int64_t>(58LL)))) {
            j += static_cast<int64_t>(1LL);
            while ((j < n)) {
              auto wb = ben::str_byte_at(raw, j);
              if (((((wb == static_cast<int64_t>(32LL)) || (wb == static_cast<int64_t>(9LL))) || (wb == static_cast<int64_t>(10LL))) || (wb == static_cast<int64_t>(13LL)))) {
                j += static_cast<int64_t>(1LL);
              } else {
                break;
              }
            }
            return j;
          }
        }
        in_str = true;
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(220);
  return (-static_cast<int64_t>(1LL));
}

ben::String config__json_balanced_at(const ben::String& raw, int64_t start) {
  BEN_TRACE_FN("config__json_balanced_at", "src/config.ben", 223);
  BEN_TRACE_LINE(224);
  auto n = __ben_field_or_len(raw);
  BEN_TRACE_LINE(225);
  if (((start < static_cast<int64_t>(0LL)) || (start >= n))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(227);
  auto open_b = ben::str_byte_at(raw, start);
  BEN_TRACE_LINE(228);
  int64_t close_b = static_cast<int64_t>(125LL);
  BEN_TRACE_LINE(229);
  if ((open_b == static_cast<int64_t>(91LL))) {
    close_b = static_cast<int64_t>(93LL);
  } else {
    if ((open_b != static_cast<int64_t>(123LL))) {
      return ben::String("");
    }
  }
  BEN_TRACE_LINE(233);
  int64_t depth = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(234);
  auto in_str = false;
  BEN_TRACE_LINE(235);
  auto esc = false;
  BEN_TRACE_LINE(236);
  auto i = start;
  BEN_TRACE_LINE(237);
  while ((i < n)) {
    auto b = ben::str_byte_at(raw, i);
    if (esc) {
      esc = false;
    } else {
      if (in_str) {
        if ((b == static_cast<int64_t>(92LL))) {
          esc = true;
        } else {
          if ((b == static_cast<int64_t>(34LL))) {
            in_str = false;
          }
        }
      } else {
        if ((b == static_cast<int64_t>(34LL))) {
          in_str = true;
        } else {
          if ((b == open_b)) {
            depth += static_cast<int64_t>(1LL);
          } else {
            if ((b == close_b)) {
              depth -= static_cast<int64_t>(1LL);
              if ((depth == static_cast<int64_t>(0LL))) {
                return ben::ben_slice(raw, start, (i + static_cast<int64_t>(1LL)));
              }
            }
          }
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(256);
  return ben::String("");
}

ben::String config__json_extract_object(const ben::String& raw, const ben::String& key) {
  BEN_TRACE_FN("config__json_extract_object", "src/config.ben", 258);
  BEN_TRACE_LINE(259);
  auto pos = config___find_json_value_start(raw, key);
  BEN_TRACE_LINE(260);
  if ((pos < static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(262);
  if ((ben::str_byte_at(raw, pos) != static_cast<int64_t>(123LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(264);
  return config__json_balanced_at(raw, pos);
}

ben::Array<ben::String> config__json_extract_array(const ben::String& raw, const ben::String& key) {
  BEN_TRACE_FN("config__json_extract_array", "src/config.ben", 267);
  BEN_TRACE_LINE(268);
  ben::Array<ben::String> out;
  BEN_TRACE_LINE(269);
  auto pos = config___find_json_value_start(raw, key);
  BEN_TRACE_LINE(270);
  if (((pos < static_cast<int64_t>(0LL)) || (pos >= __ben_field_or_len(raw)))) {
    return out;
  }
  BEN_TRACE_LINE(272);
  if ((ben::str_byte_at(raw, pos) != static_cast<int64_t>(91LL))) {
    return out;
  }
  BEN_TRACE_LINE(274);
  auto arr_raw = config__json_balanced_at(raw, pos);
  BEN_TRACE_LINE(275);
  if (arr_raw.empty()) {
    return out;
  }
  BEN_TRACE_LINE(277);
  auto n = __ben_field_or_len(arr_raw);
  BEN_TRACE_LINE(278);
  int64_t i = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(279);
  while ((i < (n - static_cast<int64_t>(1LL)))) {
    auto b = ben::str_byte_at(arr_raw, i);
    if ((((((b == static_cast<int64_t>(32LL)) || (b == static_cast<int64_t>(9LL))) || (b == static_cast<int64_t>(10LL))) || (b == static_cast<int64_t>(13LL))) || (b == static_cast<int64_t>(44LL)))) {
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if (((b == static_cast<int64_t>(123LL)) || (b == static_cast<int64_t>(91LL)))) {
      auto sub = config__json_balanced_at(arr_raw, i);
      if (sub.empty()) {
        break;
      }
      out.push_back(sub);
      i += __ben_field_or_len(sub);
    } else {
      if ((b == static_cast<int64_t>(34LL))) {
        i += static_cast<int64_t>(1LL);
        auto s = ben::String("");
        auto esc = false;
        while ((i < (n - static_cast<int64_t>(1LL)))) {
          auto cb = ben::str_byte_at(arr_raw, i);
          if (esc) {
            esc = false;
            if ((cb == static_cast<int64_t>(110LL))) {
              s += ben::String("\n");
            } else {
              if ((cb == static_cast<int64_t>(114LL))) {
                s += ben::String("\r");
              } else {
                if ((cb == static_cast<int64_t>(116LL))) {
                  s += ben::String("\t");
                } else {
                  s += ben::str_from_byte(cb);
                }
              }
            }
          } else {
            if ((cb == static_cast<int64_t>(92LL))) {
              esc = true;
            } else {
              if ((cb == static_cast<int64_t>(34LL))) {
                i += static_cast<int64_t>(1LL);
                break;
              } else {
                s += ben::str_from_byte(cb);
              }
            }
          }
          i += static_cast<int64_t>(1LL);
        }
        out.push_back(s);
      } else {
        auto j = i;
        while ((j < (n - static_cast<int64_t>(1LL)))) {
          auto cb = ben::str_byte_at(arr_raw, j);
          if ((((((cb == static_cast<int64_t>(44LL)) || (cb == static_cast<int64_t>(93LL))) || (cb == static_cast<int64_t>(32LL))) || (cb == static_cast<int64_t>(10LL))) || (cb == static_cast<int64_t>(13LL)))) {
            break;
          }
          j += static_cast<int64_t>(1LL);
        }
        auto tok = ben::ben_slice(arr_raw, i, j);
        if ((!tok.empty())) {
          out.push_back(tok);
        }
        i = j;
      }
    }
  }
  BEN_TRACE_LINE(326);
  return out;
}

ben::String config__json_str(const ben::String& raw, const ben::String& key, const ben::String& fallback) {
  BEN_TRACE_FN("config__json_str", "src/config.ben", 328);
  BEN_TRACE_LINE(329);
  auto v = ben::or_else(json__get(raw, key), ben::String("__MISSING__"));
  BEN_TRACE_LINE(330);
  if ((v == ben::String("__MISSING__"))) {
    return fallback;
  }
  BEN_TRACE_LINE(332);
  return v;
}

bool config__json_bool(const ben::String& raw, const ben::String& key, bool fallback) {
  BEN_TRACE_FN("config__json_bool", "src/config.ben", 334);
  BEN_TRACE_LINE(335);
  auto v = ben::or_else(json__get(raw, key), ben::String(""));
  BEN_TRACE_LINE(336);
  auto t = v.trim();
  BEN_TRACE_LINE(337);
  if ((t == ben::String("true"))) {
    return true;
  }
  BEN_TRACE_LINE(339);
  if ((t == ben::String("false"))) {
    return false;
  }
  BEN_TRACE_LINE(341);
  return fallback;
}

int64_t config__json_i64(const ben::String& raw, const ben::String& key, int64_t fallback) {
  BEN_TRACE_FN("config__json_i64", "src/config.ben", 343);
  BEN_TRACE_LINE(344);
  auto v = ben::or_else(json__get(raw, key), ben::String(""));
  BEN_TRACE_LINE(345);
  auto t = v.trim();
  BEN_TRACE_LINE(346);
  if ((t.empty() || (t == ben::String("null")))) {
    return fallback;
  }
  BEN_TRACE_LINE(348);
  return string__parse_i64(t, fallback);
}

int64_t config__file_size_bytes(const ben::String& path) {
  BEN_TRACE_FN("config__file_size_bytes", "src/config.ben", 350);
  BEN_TRACE_LINE(351);
  if ((!ben::fs_exists(path))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(353);
  int64_t sz = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(354);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_lseek = ben::ffi_dlsym(h, ben::String("lseek"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    if ((((fn_open != static_cast<int64_t>(0LL)) && (fn_lseek != static_cast<int64_t>(0LL))) && (fn_close != static_cast<int64_t>(0LL)))) {
      auto fd_raw = ben::ffi_call3(fn_open, ben::ffi_cstr(path), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
      auto fd_u = (fd_raw & static_cast<int64_t>(4294967295LL));
      auto fd = fd_u;
      if ((fd_u >= static_cast<int64_t>(2147483648LL))) {
        fd = (fd_u - static_cast<int64_t>(4294967296LL));
      }
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto s = ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(2LL));
        if ((s > static_cast<int64_t>(0LL))) {
          sz = s;
        }
        (void)(ben::ffi_call1(fn_close, fd));
      }
    }
  }
  BEN_TRACE_LINE(370);
  return sz;
}

int64_t config__file_mtime_unix(const ben::String& path) {
  BEN_TRACE_FN("config__file_mtime_unix", "src/config.ben", 372);
  BEN_TRACE_LINE(373);
  if ((!ben::fs_exists(path))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(375);
  auto raw = ben::or_else(ben::proc_exec(ben::String("stat"), ben::make_arr_or_tup(ben::String("-c"), ben::String("%Y"), path)), ben::String(""));
  BEN_TRACE_LINE(376);
  return string__parse_i64(raw.trim(), static_cast<int64_t>(0LL));
}

ben::String config__fmt_bytes(int64_t b) {
  BEN_TRACE_FN("config__fmt_bytes", "src/config.ben", 378);
  BEN_TRACE_LINE(379);
  if ((b <= static_cast<int64_t>(0LL))) {
    return ben::String("0 B");
  }
  BEN_TRACE_LINE(381);
  if ((b < static_cast<int64_t>(1024LL))) {
    return (ben::to_str(b) + ben::String(" B"));
  }
  BEN_TRACE_LINE(383);
  auto num = b;
  BEN_TRACE_LINE(384);
  auto unit = ben::String("KiB");
  BEN_TRACE_LINE(385);
  int64_t div = static_cast<int64_t>(1024LL);
  BEN_TRACE_LINE(386);
  if ((b >= static_cast<int64_t>(1099511627776LL))) {
    div = static_cast<int64_t>(1099511627776LL);
    unit = ben::String("TiB");
  } else {
    if ((b >= static_cast<int64_t>(1073741824LL))) {
      div = static_cast<int64_t>(1073741824LL);
      unit = ben::String("GiB");
    } else {
      if ((b >= static_cast<int64_t>(1048576LL))) {
        div = static_cast<int64_t>(1048576LL);
        unit = ben::String("MiB");
      }
    }
  }
  BEN_TRACE_LINE(395);
  auto tenths = (((num * static_cast<int64_t>(10LL)) + (div / static_cast<int64_t>(2LL))) / div);
  BEN_TRACE_LINE(396);
  auto whole = (tenths / static_cast<int64_t>(10LL));
  BEN_TRACE_LINE(397);
  auto frac = (tenths % static_cast<int64_t>(10LL));
  BEN_TRACE_LINE(398);
  return (ben::to_str(whole) + ben::String(".") + ben::to_str(frac) + ben::String(" ") + ben::to_str(unit));
}

ben::String config__fmt_int_commas(int64_t n) {
  BEN_TRACE_FN("config__fmt_int_commas", "src/config.ben", 400);
  BEN_TRACE_LINE(401);
  auto s = ben::to_str(n);
  BEN_TRACE_LINE(402);
  auto len = __ben_field_or_len(s);
  BEN_TRACE_LINE(403);
  if ((len <= static_cast<int64_t>(3LL))) {
    return s;
  }
  BEN_TRACE_LINE(405);
  auto out = ben::String("");
  BEN_TRACE_LINE(406);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(407);
  while ((i < len)) {
    auto rem = (len - i);
    if (((i > static_cast<int64_t>(0LL)) && ((rem % static_cast<int64_t>(3LL)) == static_cast<int64_t>(0LL)))) {
      out += ben::String(",");
    }
    out += ben::ben_slice(s, i, (i + static_cast<int64_t>(1LL)));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(413);
  return out;
}

ben::String config__fmt_date_short(int64_t ts) {
  BEN_TRACE_FN("config__fmt_date_short", "src/config.ben", 415);
  BEN_TRACE_LINE(416);
  if ((ts <= static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(418);
  auto raw = ben::or_else(ben::proc_exec(ben::String("date"), ben::make_arr_or_tup(ben::String("-d"), (ben::String("@") + ben::to_str(ts)), ben::String("+%-m/%-d/%y %-I:%M %p"))), ben::String(""));
  BEN_TRACE_LINE(419);
  return raw.trim();
}

ben::String config__fmt_date_month(int64_t ts) {
  BEN_TRACE_FN("config__fmt_date_month", "src/config.ben", 421);
  BEN_TRACE_LINE(422);
  if ((ts <= static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(424);
  auto raw = ben::or_else(ben::proc_exec(ben::String("date"), ben::make_arr_or_tup(ben::String("-d"), (ben::String("@") + ben::to_str(ts)), ben::String("+%b %d, %Y"))), ben::String(""));
  BEN_TRACE_LINE(425);
  return raw.trim();
}

ben::String config__fmt_rel_time(int64_t ts, int64_t now_ts) {
  BEN_TRACE_FN("config__fmt_rel_time", "src/config.ben", 427);
  BEN_TRACE_LINE(428);
  if ((ts <= static_cast<int64_t>(0LL))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(430);
  auto diff = (now_ts - ts);
  BEN_TRACE_LINE(431);
  if ((diff < static_cast<int64_t>(0LL))) {
    diff = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(433);
  if ((diff < static_cast<int64_t>(60LL))) {
    return ben::String("just now");
  }
  BEN_TRACE_LINE(435);
  if ((diff < static_cast<int64_t>(3600LL))) {
    return (ben::to_str((diff / static_cast<int64_t>(60LL))) + ben::String("m ago"));
  }
  BEN_TRACE_LINE(437);
  if ((diff < static_cast<int64_t>(86400LL))) {
    return (ben::to_str((diff / static_cast<int64_t>(3600LL))) + ben::String("h ago"));
  }
  BEN_TRACE_LINE(439);
  return (ben::to_str((diff / static_cast<int64_t>(86400LL))) + ben::String("d ago"));
}

GuiSettings config__default_gui_settings() {
  BEN_TRACE_FN("config__default_gui_settings", "src/config.ben", 441);
  BEN_TRACE_LINE(442);
  return GuiSettings{ben::String("auto"), true, false, true, true, true, true, static_cast<int64_t>(300LL), ben::String("auto"), true, true, true, ben::String("1%"), false, static_cast<int64_t>(5LL), true, static_cast<int64_t>(30LL), ben::String("10:00"), true, ben::String("auto"), ben::String(""), ben::String("")};
}

GuiSettings config__load_gui_settings() {
  BEN_TRACE_FN("config__load_gui_settings", "src/config.ben", 467);
  BEN_TRACE_LINE(468);
  auto s = config__default_gui_settings();
  BEN_TRACE_LINE(469);
  auto raw = ben::or_else(ben::fs_read(config__gui_settings_file()), ben::String(""));
  BEN_TRACE_LINE(470);
  if (raw.trim().empty()) {
    return s;
  }
  BEN_TRACE_LINE(472);
  s.appearance = config__json_str(raw, ben::String("appearance"), s.appearance);
  BEN_TRACE_LINE(473);
  s.close_to_tray = config__json_bool(raw, ben::String("close_to_tray"), s.close_to_tray);
  BEN_TRACE_LINE(474);
  s.minimize_to_tray = config__json_bool(raw, ben::String("minimize_to_tray"), s.minimize_to_tray);
  BEN_TRACE_LINE(475);
  s.notify_email_ready = config__json_bool(raw, ben::String("notify_email_ready"), s.notify_email_ready);
  BEN_TRACE_LINE(476);
  s.notify_attention = config__json_bool(raw, ben::String("notify_attention"), s.notify_attention);
  BEN_TRACE_LINE(477);
  s.notify_complete = config__json_bool(raw, ben::String("notify_complete"), s.notify_complete);
  BEN_TRACE_LINE(478);
  s.notify_error = config__json_bool(raw, ben::String("notify_error"), s.notify_error);
  BEN_TRACE_LINE(479);
  s.poll_seconds = config__json_i64(raw, ben::String("poll_seconds"), s.poll_seconds);
  BEN_TRACE_LINE(480);
  s.downloader = config__json_str(raw, ben::String("downloader"), s.downloader);
  BEN_TRACE_LINE(481);
  s.create_export = config__json_bool(raw, ben::String("create_export"), s.create_export);
  BEN_TRACE_LINE(482);
  s.restic_enabled = config__json_bool(raw, ben::String("restic_enabled"), s.restic_enabled);
  BEN_TRACE_LINE(483);
  s.verify_restic = config__json_bool(raw, ben::String("verify_restic"), s.verify_restic);
  BEN_TRACE_LINE(484);
  s.restic_check_subset = config__json_str(raw, ben::String("restic_check_subset"), s.restic_check_subset);
  BEN_TRACE_LINE(485);
  s.restic_full_check = config__json_bool(raw, ben::String("restic_full_check"), s.restic_full_check);
  BEN_TRACE_LINE(486);
  s.restic_sample_count = config__json_i64(raw, ben::String("restic_sample_count"), s.restic_sample_count);
  BEN_TRACE_LINE(487);
  s.reminder_enabled = config__json_bool(raw, ben::String("reminder_enabled"), s.reminder_enabled);
  BEN_TRACE_LINE(488);
  s.reminder_interval_days = config__json_i64(raw, ben::String("reminder_interval_days"), s.reminder_interval_days);
  BEN_TRACE_LINE(489);
  s.reminder_time = config__json_str(raw, ben::String("reminder_time"), s.reminder_time);
  BEN_TRACE_LINE(490);
  s.auto_sync_timer = config__json_bool(raw, ben::String("auto_sync_timer"), s.auto_sync_timer);
  BEN_TRACE_LINE(491);
  s.backup_backend = config__json_str(raw, ben::String("backup_backend"), s.backup_backend);
  BEN_TRACE_LINE(492);
  s.cairn_repo_id = config__json_str(raw, ben::String("cairn_repo_id"), s.cairn_repo_id);
  BEN_TRACE_LINE(493);
  s.cairn_plan_id = config__json_str(raw, ben::String("cairn_plan_id"), s.cairn_plan_id);
  BEN_TRACE_LINE(494);
  return s;
}

ben::Result<ben::String, ben::String> config__save_gui_settings(const GuiSettings& s) {
  BEN_TRACE_FN("config__save_gui_settings", "src/config.ben", 496);
  BEN_TRACE_LINE(497);
  auto poll = s.poll_seconds;
  BEN_TRACE_LINE(498);
  if ((poll < static_cast<int64_t>(30LL))) {
    poll = static_cast<int64_t>(30LL);
  } else {
    if ((poll > static_cast<int64_t>(3600LL))) {
      poll = static_cast<int64_t>(3600LL);
    }
  }
  BEN_TRACE_LINE(502);
  auto iv = s.reminder_interval_days;
  BEN_TRACE_LINE(503);
  if ((iv < static_cast<int64_t>(1LL))) {
    iv = static_cast<int64_t>(1LL);
  } else {
    if ((iv > static_cast<int64_t>(365LL))) {
      iv = static_cast<int64_t>(365LL);
    }
  }
  BEN_TRACE_LINE(507);
  auto samp = s.restic_sample_count;
  BEN_TRACE_LINE(508);
  if ((samp < static_cast<int64_t>(0LL))) {
    samp = static_cast<int64_t>(0LL);
  } else {
    if ((samp > static_cast<int64_t>(100LL))) {
      samp = static_cast<int64_t>(100LL);
    }
  }
  BEN_TRACE_LINE(512);
  auto app = s.appearance;
  BEN_TRACE_LINE(513);
  if ((((app != ben::String("auto")) && (app != ben::String("dark"))) && (app != ben::String("light")))) {
    app = ben::String("auto");
  }
  BEN_TRACE_LINE(515);
  auto dl = s.downloader;
  BEN_TRACE_LINE(516);
  if (((((dl != ben::String("auto")) && (dl != ben::String("browser"))) && (dl != ben::String("aria2c"))) && (dl != ben::String("curl")))) {
    dl = ben::String("auto");
  }
  BEN_TRACE_LINE(518);
  auto bk = s.backup_backend;
  BEN_TRACE_LINE(519);
  if ((((bk != ben::String("auto")) && (bk != ben::String("cairn"))) && (bk != ben::String("direct")))) {
    bk = ben::String("auto");
  }
  BEN_TRACE_LINE(521);
  auto fields = ben::make_arr_or_tup((ben::String("  ") + ben::to_str(json__kv(ben::String("appearance"), app))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("close_to_tray"), s.close_to_tray))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("minimize_to_tray"), s.minimize_to_tray))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("notify_email_ready"), s.notify_email_ready))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("notify_attention"), s.notify_attention))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("notify_complete"), s.notify_complete))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("notify_error"), s.notify_error))), (ben::String("  ") + ben::to_str(json__kv_int(ben::String("poll_seconds"), poll))), (ben::String("  ") + ben::to_str(json__kv(ben::String("downloader"), dl))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("create_export"), s.create_export))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("restic_enabled"), s.restic_enabled))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("verify_restic"), s.verify_restic))), (ben::String("  ") + ben::to_str(json__kv(ben::String("restic_check_subset"), s.restic_check_subset))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("restic_full_check"), s.restic_full_check))), (ben::String("  ") + ben::to_str(json__kv_int(ben::String("restic_sample_count"), samp))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("reminder_enabled"), s.reminder_enabled))), (ben::String("  ") + ben::to_str(json__kv_int(ben::String("reminder_interval_days"), iv))), (ben::String("  ") + ben::to_str(json__kv(ben::String("reminder_time"), s.reminder_time))), (ben::String("  ") + ben::to_str(json__kv_bool(ben::String("auto_sync_timer"), s.auto_sync_timer))), (ben::String("  ") + ben::to_str(json__kv(ben::String("backup_backend"), bk))), (ben::String("  ") + ben::to_str(json__kv(ben::String("cairn_repo_id"), s.cairn_repo_id))), (ben::String("  ") + ben::to_str(json__kv(ben::String("cairn_plan_id"), s.cairn_plan_id))));
  BEN_TRACE_LINE(545);
  auto body = (ben::String("{\n") + ben::to_str(ben::str_join(fields, ben::String(",\n"))) + ben::String("\n}\n"));
  BEN_TRACE_LINE(546);
  return config__write_private_file(config__gui_settings_file(), body);
}

ben::Result<ben::String, ben::String> config__save_takeout_config(const AutotakeoutConfig& cfg) {
  BEN_TRACE_FN("config__save_takeout_config", "src/config.ben", 548);
  BEN_TRACE_LINE(549);
  ben::Array<ben::String> fields;
  BEN_TRACE_LINE(550);
  if ((!cfg.b2_bucket.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("b2_bucket"), cfg.b2_bucket.trim()))));
  }
  BEN_TRACE_LINE(552);
  auto b2p = cfg.b2_prefix.trim();
  BEN_TRACE_LINE(553);
  if (b2p.empty()) {
    b2p = ben::String("autotakeout-restic");
  }
  BEN_TRACE_LINE(555);
  fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("b2_prefix"), b2p))));
  BEN_TRACE_LINE(556);
  if ((!cfg.browser.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("browser"), cfg.browser.trim()))));
  }
  BEN_TRACE_LINE(558);
  if ((!cfg.credentials.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("credentials"), cfg.credentials.trim()))));
  }
  BEN_TRACE_LINE(560);
  if ((!cfg.merged_dir.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("merged"), cfg.merged_dir.trim()))));
  }
  BEN_TRACE_LINE(562);
  if ((!cfg.products.empty())) {
    ben::Array<ben::String> p_quoted;
    { auto __ben_iter = cfg.products;
    for (const auto& p : __ben_iter) {
      p_quoted.push_back(json__quote(p));
    } }
    fields.push_back((ben::String("  \"products\": [\n    ") + ben::to_str(ben::str_join(p_quoted, ben::String(",\n    "))) + ben::String("\n  ]")));
    fields.push_back((ben::String("  ") + ben::to_str(json__kv_int(ben::String("products_version"), static_cast<int64_t>(2LL)))));
  }
  BEN_TRACE_LINE(568);
  if ((!cfg.profile.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("profile"), cfg.profile.trim()))));
  }
  BEN_TRACE_LINE(570);
  if ((!cfg.raw_dir.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("raw"), cfg.raw_dir.trim()))));
  }
  BEN_TRACE_LINE(572);
  if ((!cfg.restic_password_file.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("restic_password_file"), cfg.restic_password_file.trim()))));
  }
  BEN_TRACE_LINE(574);
  if ((!cfg.restic_repo.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("restic_repo"), cfg.restic_repo.trim()))));
  }
  BEN_TRACE_LINE(576);
  if ((!cfg.token.trim().empty())) {
    fields.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("token"), cfg.token.trim()))));
  }
  BEN_TRACE_LINE(578);
  auto body = (ben::String("{\n") + ben::to_str(ben::str_join(fields, ben::String(",\n"))) + ben::String("\n}\n"));
  BEN_TRACE_LINE(579);
  return config__write_private_file(config__config_file(), body);
}

ben::Result<ben::String, ben::String> config__save_b2_credentials(const ben::String& key_id, const ben::String& key) {
  BEN_TRACE_FN("config__save_b2_credentials", "src/config.ben", 581);
  BEN_TRACE_LINE(582);
  auto kid = key_id.trim();
  BEN_TRACE_LINE(583);
  auto k = key.trim();
  BEN_TRACE_LINE(584);
  if ((kid.empty() || k.empty())) {
    return ben::Err(ben::String("Both Backblaze B2 Key ID and Application Key are required."));
  }
  BEN_TRACE_LINE(586);
  auto inner = json__obj(ben::make_arr_or_tup(json__kv(ben::String("key_id"), kid), json__kv(ben::String("key"), k)));
  BEN_TRACE_LINE(587);
  auto body = (ben::String("{\n  \"backblaze_b2\": ") + ben::to_str(inner) + ben::String("\n}\n"));
  BEN_TRACE_LINE(588);
  return config__write_private_file(config__secrets_file(), body);
}

bool config__has_b2_secrets() {
  BEN_TRACE_FN("config__has_b2_secrets", "src/config.ben", 590);
  BEN_TRACE_LINE(591);
  auto id1 = env__get_env_or(ben::String("B2_ACCOUNT_ID"), ben::String(""));
  BEN_TRACE_LINE(592);
  auto k1 = env__get_env_or(ben::String("B2_ACCOUNT_KEY"), ben::String(""));
  BEN_TRACE_LINE(593);
  if (((!id1.empty()) && (!k1.empty()))) {
    return true;
  }
  BEN_TRACE_LINE(595);
  auto id2 = env__get_env_or(ben::String("B2_APPLICATION_KEY_ID"), ben::String(""));
  BEN_TRACE_LINE(596);
  auto k2 = env__get_env_or(ben::String("B2_APPLICATION_KEY"), ben::String(""));
  BEN_TRACE_LINE(597);
  if (((!id2.empty()) && (!k2.empty()))) {
    return true;
  }
  BEN_TRACE_LINE(599);
  auto raw = ben::or_else(ben::fs_read(config__secrets_file()), ben::String(""));
  BEN_TRACE_LINE(600);
  if (raw.empty()) {
    return false;
  }
  BEN_TRACE_LINE(602);
  auto b2_obj = config__json_extract_object(raw, ben::String("backblaze_b2"));
  BEN_TRACE_LINE(603);
  if (b2_obj.empty()) {
    return false;
  }
  BEN_TRACE_LINE(605);
  auto kid = config__json_str(b2_obj, ben::String("key_id"), ben::String(""));
  BEN_TRACE_LINE(606);
  auto kv = config__json_str(b2_obj, ben::String("key"), ben::String(""));
  BEN_TRACE_LINE(607);
  return ((!kid.empty()) && (!kv.empty()));
}

ben::String config__detect_browser() {
  BEN_TRACE_FN("config__detect_browser", "src/config.ben", 609);
  BEN_TRACE_LINE(610);
  auto names = ben::make_arr_or_tup(ben::String("brave"), ben::String("brave-browser"), ben::String("google-chrome"), ben::String("google-chrome-stable"), ben::String("chromium"), ben::String("chromium-browser"));
  BEN_TRACE_LINE(611);
  { auto __ben_iter = names;
  for (const auto& nm : __ben_iter) {
    auto p = process__which(nm);
    if ((!p.empty())) {
      return p;
    }
  } }
  BEN_TRACE_LINE(615);
  return ben::String("");
}

ben::Array<ben::String> config__discover_credentials() {
  BEN_TRACE_FN("config__discover_credentials", "src/config.ben", 617);
  BEN_TRACE_LINE(618);
  ben::Array<ben::String> found;
  BEN_TRACE_LINE(619);
  auto dirs = ben::make_arr_or_tup(config__config_dir(), (ben::to_str(config__home_dir()) + ben::String("/Downloads")));
  BEN_TRACE_LINE(620);
  { auto __ben_iter = dirs;
  for (const auto& d : __ben_iter) {
    if (ben::fs_exists(d)) {
      auto entries = fs__list_dir(d);
      { auto __ben_iter = entries;
      for (const auto& name : __ben_iter) {
        if ((ben::str_starts_with(name, ben::String("client_secret")) && ben::str_ends_with(name, ben::String(".json")))) {
          found.push_back((ben::to_str(d) + ben::String("/") + ben::to_str(name)));
        }
      } }
    }
  } }
  BEN_TRACE_LINE(626);
  return found;
}

int64_t config__read_snoozed_until() {
  BEN_TRACE_FN("config__read_snoozed_until", "src/config.ben", 628);
  BEN_TRACE_LINE(629);
  auto raw = ben::or_else(ben::fs_read(config__history_file()), ben::String(""));
  BEN_TRACE_LINE(630);
  if (raw.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(632);
  return config__json_i64(raw, ben::String("snoozed_until"), static_cast<int64_t>(0LL));
}

int64_t config__read_last_reminded_at() {
  BEN_TRACE_FN("config__read_last_reminded_at", "src/config.ben", 634);
  BEN_TRACE_LINE(635);
  auto raw = ben::or_else(ben::fs_read(config__history_file()), ben::String(""));
  BEN_TRACE_LINE(636);
  if (raw.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(638);
  return config__json_i64(raw, ben::String("last_reminded_at"), static_cast<int64_t>(0LL));
}

ben::Result<ben::String, ben::String> config___update_history_fields(const ben::String& kind, int64_t started_at, const ben::String& status, const ben::String& summary, bool counts_as_backup, bool set_snooze, int64_t new_snooze, bool set_reminded, int64_t new_reminded) {
  BEN_TRACE_FN("config___update_history_fields", "src/config.ben", 640);
  BEN_TRACE_LINE(641);
  auto now_ts = ben::time_unix_secs();
  BEN_TRACE_LINE(642);
  auto raw = ben::or_else(ben::fs_read(config__history_file()), ben::String(""));
  BEN_TRACE_LINE(643);
  auto last_comp = config__json_i64(raw, ben::String("last_completed_at"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(644);
  auto last_run = config__json_i64(raw, ben::String("last_run_at"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(645);
  auto last_stat = config__json_str(raw, ben::String("last_run_status"), ben::String(""));
  BEN_TRACE_LINE(646);
  auto last_sum = config__json_str(raw, ben::String("last_run_summary"), ben::String(""));
  BEN_TRACE_LINE(647);
  auto last_rem = config__json_i64(raw, ben::String("last_reminded_at"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(648);
  auto snoozed = config__json_i64(raw, ben::String("snoozed_until"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(649);
  auto raw_entries = config__json_extract_array(raw, ben::String("entries"));
  BEN_TRACE_LINE(651);
  if (set_snooze) {
    snoozed = new_snooze;
  }
  BEN_TRACE_LINE(653);
  if (set_reminded) {
    last_rem = new_reminded;
  }
  BEN_TRACE_LINE(656);
  ben::Array<ben::String> entry_objs;
  BEN_TRACE_LINE(657);
  if ((!kind.empty())) {
    last_run = now_ts;
    last_stat = status;
    last_sum = summary;
    if (((status == ben::String("success")) && counts_as_backup)) {
      last_comp = now_ts;
      snoozed = static_cast<int64_t>(0LL);
    }
    auto new_obj = json__obj(ben::make_arr_or_tup(json__kv(ben::String("kind"), kind), json__kv_int(ben::String("started_at"), started_at), json__kv_int(ben::String("ended_at"), now_ts), json__kv(ben::String("status"), status), json__kv(ben::String("summary"), summary)));
    entry_objs.push_back(ben::move(new_obj));
  }
  BEN_TRACE_LINE(672);
  { auto __ben_iter = raw_entries;
  for (const auto& e : __ben_iter) {
    if ((__ben_field_or_len(entry_objs) >= static_cast<int64_t>(50LL))) {
      break;
    }
    entry_objs.push_back(e);
  } }
  BEN_TRACE_LINE(677);
  ben::Array<ben::String> parts;
  BEN_TRACE_LINE(678);
  if ((last_comp > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::String("  ") + ben::to_str(json__kv_int(ben::String("last_completed_at"), last_comp))));
  } else {
    parts.push_back(ben::String("  \"last_completed_at\": null"));
  }
  BEN_TRACE_LINE(682);
  if ((last_run > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::String("  ") + ben::to_str(json__kv_int(ben::String("last_run_at"), last_run))));
  } else {
    parts.push_back(ben::String("  \"last_run_at\": null"));
  }
  BEN_TRACE_LINE(686);
  parts.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("last_run_status"), last_stat))));
  BEN_TRACE_LINE(687);
  parts.push_back((ben::String("  ") + ben::to_str(json__kv(ben::String("last_run_summary"), last_sum))));
  BEN_TRACE_LINE(688);
  if ((last_rem > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::String("  ") + ben::to_str(json__kv_int(ben::String("last_reminded_at"), last_rem))));
  } else {
    parts.push_back(ben::String("  \"last_reminded_at\": null"));
  }
  BEN_TRACE_LINE(692);
  if ((snoozed > static_cast<int64_t>(0LL))) {
    parts.push_back((ben::String("  ") + ben::to_str(json__kv_int(ben::String("snoozed_until"), snoozed))));
  } else {
    parts.push_back(ben::String("  \"snoozed_until\": null"));
  }
  BEN_TRACE_LINE(696);
  parts.push_back((ben::String("  \"entries\": [\n    ") + ben::to_str(ben::str_join(entry_objs, ben::String(",\n    "))) + ben::String("\n  ]")));
  BEN_TRACE_LINE(697);
  auto body = (ben::String("{\n") + ben::to_str(ben::str_join(parts, ben::String(",\n"))) + ben::String("\n}\n"));
  BEN_TRACE_LINE(698);
  return config__write_private_file(config__history_file(), body);
}

ben::Result<ben::String, ben::String> config__save_snooze_until(int64_t target_ts) {
  BEN_TRACE_FN("config__save_snooze_until", "src/config.ben", 700);
  BEN_TRACE_LINE(701);
  return config___update_history_fields(ben::String(""), static_cast<int64_t>(0LL), ben::String(""), ben::String(""), false, true, target_ts, false, static_cast<int64_t>(0LL));
}

ben::Result<ben::String, ben::String> config__save_last_reminded_at(int64_t ts) {
  BEN_TRACE_FN("config__save_last_reminded_at", "src/config.ben", 703);
  BEN_TRACE_LINE(704);
  return config___update_history_fields(ben::String(""), static_cast<int64_t>(0LL), ben::String(""), ben::String(""), false, false, static_cast<int64_t>(0LL), true, ts);
}

ben::Result<ben::String, ben::String> config__record_run_history(const ben::String& kind, int64_t started_at, const ben::String& status, const ben::String& summary, bool counts_as_backup) {
  BEN_TRACE_FN("config__record_run_history", "src/config.ben", 706);
  BEN_TRACE_LINE(707);
  return config___update_history_fields(kind, started_at, status, summary, counts_as_backup, false, static_cast<int64_t>(0LL), false, static_cast<int64_t>(0LL));
}

AutotakeoutConfig config__autotakeout_load_config() {
  BEN_TRACE_FN("config__autotakeout_load_config", "src/config.ben", 709);
  BEN_TRACE_LINE(710);
  auto sdir = config__find_script_dir();
  BEN_TRACE_LINE(711);
  auto cfile = config__config_file();
  BEN_TRACE_LINE(712);
  auto raw_cfg = ben::or_else(ben::fs_read(cfile), ben::String(""));
  BEN_TRACE_LINE(714);
  auto creds = config__json_str(raw_cfg, ben::String("credentials"), ben::String(""));
  BEN_TRACE_LINE(715);
  auto token = config__json_str(raw_cfg, ben::String("token"), ben::String(""));
  BEN_TRACE_LINE(716);
  if (token.empty()) {
    token = config__default_token_file();
  }
  BEN_TRACE_LINE(718);
  auto browser = config__json_str(raw_cfg, ben::String("browser"), ben::String(""));
  BEN_TRACE_LINE(719);
  auto profile = config__json_str(raw_cfg, ben::String("profile"), ben::String(""));
  BEN_TRACE_LINE(720);
  if (profile.empty()) {
    profile = config__default_profile_dir();
  }
  BEN_TRACE_LINE(722);
  auto raw_dir = config__json_str(raw_cfg, ben::String("raw"), ben::String("data/raw"));
  BEN_TRACE_LINE(723);
  auto merged_dir = config__json_str(raw_cfg, ben::String("merged"), ben::String("data/merged"));
  BEN_TRACE_LINE(724);
  auto restic_repo = config__json_str(raw_cfg, ben::String("restic_repo"), ben::String(""));
  BEN_TRACE_LINE(725);
  auto restic_pw = config__json_str(raw_cfg, ben::String("restic_password_file"), ben::String(""));
  BEN_TRACE_LINE(726);
  if (restic_pw.empty()) {
    restic_pw = config__default_restic_password_file();
  }
  BEN_TRACE_LINE(728);
  auto b2_bucket = config__json_str(raw_cfg, ben::String("b2_bucket"), ben::String(""));
  BEN_TRACE_LINE(729);
  auto b2_prefix = config__json_str(raw_cfg, ben::String("b2_prefix"), ben::String("autotakeout-restic"));
  BEN_TRACE_LINE(731);
  auto products = config__json_extract_array(raw_cfg, ben::String("products"));
  BEN_TRACE_LINE(732);
  if (products.empty()) {
    products = ben::make_arr_or_tup(ben::String("Google Photos"), ben::String("Mail"), ben::String("Drive"));
  }
  BEN_TRACE_LINE(734);
  auto prod_summary = ben::str_join(products, ben::String(", "));
  BEN_TRACE_LINE(736);
  auto cred_exp = config__expand_tilde(creds);
  BEN_TRACE_LINE(737);
  auto cred_ok = ((!creds.trim().empty()) && ben::fs_exists(cred_exp));
  BEN_TRACE_LINE(738);
  auto tok_ok = ben::fs_exists(config__expand_tilde(token));
  BEN_TRACE_LINE(739);
  auto gmail_ok = (cred_ok && tok_ok);
  BEN_TRACE_LINE(741);
  auto detected_br = config__detect_browser();
  BEN_TRACE_LINE(742);
  auto eff_browser = ben::String("");
  BEN_TRACE_LINE(743);
  if (((!browser.trim().empty()) && ben::fs_exists(config__expand_tilde(browser)))) {
    eff_browser = ben::move(browser);
  } else {
    eff_browser = ben::move(detected_br);
  }
  BEN_TRACE_LINE(747);
  auto br_ok = (!eff_browser.empty());
  BEN_TRACE_LINE(749);
  auto prof_exp = config__expand_tilde(profile);
  BEN_TRACE_LINE(750);
  auto prof_ok = ((ben::fs_exists((ben::to_str(prof_exp) + ben::String("/Default/Cookies"))) || ben::fs_exists((ben::to_str(prof_exp) + ben::String("/Default/Network/Cookies")))) || ben::fs_exists((ben::to_str(prof_exp) + ben::String("/Cookies"))));
  BEN_TRACE_LINE(751);
  auto br_ready = (br_ok && prof_ok);
  BEN_TRACE_LINE(753);
  auto latch_bin = process__which(ben::String("latch"));
  BEN_TRACE_LINE(754);
  auto latch_ok = (((!latch_bin.empty()) || ben::fs_exists((ben::to_str(config__home_dir()) + ben::String("/.local/bin/latch")))) || ben::fs_exists(ben::String("/home/ben/.local/state/devloop/latch/bin/latch")));
  BEN_TRACE_LINE(756);
  auto pw_ok = ben::fs_exists(config__expand_tilde(restic_pw));
  BEN_TRACE_LINE(757);
  auto b2_ok = config__has_b2_secrets();
  BEN_TRACE_LINE(758);
  auto restic_cfg = ((!restic_repo.trim().empty()) || (!b2_bucket.trim().empty()));
  BEN_TRACE_LINE(760);
  auto raw_res = config__resolve_path(sdir, raw_dir);
  BEN_TRACE_LINE(761);
  auto merged_res = config__resolve_path(sdir, merged_dir);
  BEN_TRACE_LINE(763);
  int64_t raw_cnt = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(764);
  int64_t raw_b = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(765);
  if (ben::fs_exists(raw_res)) {
    auto entries = fs__list_dir(raw_res);
    { auto __ben_iter = entries;
    for (const auto& nm : __ben_iter) {
      if ((ben::str_ends_with(nm, ben::String(".tgz")) || ben::str_ends_with(nm, ben::String(".tar.gz")))) {
        raw_cnt += static_cast<int64_t>(1LL);
        raw_b += config__file_size_bytes((ben::to_str(raw_res) + ben::String("/") + ben::to_str(nm)));
      }
    } }
  }
  BEN_TRACE_LINE(772);
  int64_t m_files = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(773);
  int64_t m_bytes = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(774);
  auto val_raw = ben::or_else(ben::fs_read((ben::to_str(merged_res) + ben::String("/.autotakeout-validation.json"))), ben::String(""));
  BEN_TRACE_LINE(775);
  if ((!val_raw.empty())) {
    auto roots = config__json_extract_array(val_raw, ben::String("roots"));
    { auto __ben_iter = roots;
    for (const auto& r : __ben_iter) {
      m_files += config__json_i64(r, ben::String("file_count"), static_cast<int64_t>(0LL));
      m_bytes += config__json_i64(r, ben::String("total_bytes"), static_cast<int64_t>(0LL));
    } }
  }
  BEN_TRACE_LINE(781);
  auto m_label = ben::String("—");
  BEN_TRACE_LINE(782);
  auto m_sub = ben::String("No manifest yet");
  BEN_TRACE_LINE(783);
  if ((m_bytes > static_cast<int64_t>(0LL))) {
    m_label = config__fmt_bytes(m_bytes);
    m_sub = (ben::to_str(config__fmt_int_commas(m_files)) + ben::String(" files verified"));
  } else {
    if ((raw_cnt > static_cast<int64_t>(0LL))) {
      m_label = config__fmt_bytes(raw_b);
      m_sub = (ben::to_str(raw_cnt) + ben::String(" raw archive(s)"));
    }
  }
  BEN_TRACE_LINE(790);
  auto now_ts = ben::time_unix_secs();
  BEN_TRACE_LINE(791);
  auto hist_raw = ben::or_else(ben::fs_read(config__history_file()), ben::String(""));
  BEN_TRACE_LINE(792);
  auto last_comp = config__json_i64(hist_raw, ben::String("last_completed_at"), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(793);
  auto cands = ben::make_arr_or_tup((ben::to_str(merged_res) + ben::String("/.autotakeout-validation.json")), (ben::to_str(merged_res) + ben::String("/.autotakeout-restore-marker.json")), (ben::to_str(merged_res) + ben::String("/.autotakeout-extracted.json")), config__links_file());
  BEN_TRACE_LINE(799);
  { auto __ben_iter = cands;
  for (const auto& cpath : __ben_iter) {
    auto mt = config__file_mtime_unix(cpath);
    if ((mt > last_comp)) {
      last_comp = mt;
    }
  } }
  BEN_TRACE_LINE(804);
  auto last_ago = ben::String("Never");
  BEN_TRACE_LINE(805);
  auto last_dt = ben::String("Run Takeout to begin");
  BEN_TRACE_LINE(806);
  if ((last_comp > static_cast<int64_t>(0LL))) {
    auto days = ((now_ts - last_comp) / static_cast<int64_t>(86400LL));
    if ((days <= static_cast<int64_t>(0LL))) {
      last_ago = ben::String("Today");
    } else {
      last_ago = (ben::to_str(days) + ben::String("d ago"));
    }
    last_dt = config__fmt_date_short(last_comp);
  }
  BEN_TRACE_LINE(814);
  ben::Array<RunEntry> runs;
  BEN_TRACE_LINE(815);
  auto raw_entries = config__json_extract_array(hist_raw, ben::String("entries"));
  BEN_TRACE_LINE(816);
  { auto __ben_iter = raw_entries;
  for (const auto& re : __ben_iter) {
    if ((__ben_field_or_len(runs) >= static_cast<int64_t>(6LL))) {
      break;
    }
    auto rk = config__json_str(re, ben::String("kind"), ben::String("run"));
    auto rs = config__json_str(re, ben::String("status"), ben::String("stopped"));
    auto rsum = config__json_str(re, ben::String("summary"), ben::String(""));
    auto rst = config__json_i64(re, ben::String("started_at"), static_cast<int64_t>(0LL));
    auto ren = config__json_i64(re, ben::String("ended_at"), rst);
    auto kind_cap = rk;
    if ((!rk.empty())) {
      auto first = ben::ben_slice(rk, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL)).to_upper();
      kind_cap = (ben::to_str(first) + ben::to_str(ben::ben_slice(rk, static_cast<int64_t>(1LL), static_cast<int64_t>(rk.size()))));
    }
    runs.push_back(RunEntry{kind_cap, rs, rsum, config__fmt_rel_time(ren, now_ts), rst, ren});
  } }
  BEN_TRACE_LINE(837);
  return AutotakeoutConfig{ben::move(creds), ben::move(token), ben::move(eff_browser), ben::move(profile), ben::move(raw_dir), ben::move(merged_dir), products, ben::move(prod_summary), __ben_field_or_len(products), ben::move(restic_repo), ben::move(restic_pw), ben::move(b2_bucket), ben::move(b2_prefix), ben::move(gmail_ok), ben::move(cred_ok), ben::move(tok_ok), ben::move(br_ready), ben::move(br_ok), ben::move(prof_ok), ben::move(latch_ok), ben::move(restic_cfg), ben::move(b2_ok), ben::move(pw_ok), raw_cnt, raw_b, m_files, m_bytes, ben::move(m_label), ben::move(m_sub), ben::move(last_comp), ben::move(last_ago), ben::move(last_dt), ben::move(runs), config__discover_credentials(), ben::move(cfile), ben::move(sdir)};
}

