#include "ben_common.hpp"

ben::String _usage() {
  BEN_TRACE_FN("_usage", "src/main.ben", 15);
  BEN_TRACE_LINE(16);
  return ben::String("Autotakeout — Google Takeout & restic backup GUI (BenLang + BenUI)\n\nUsage:\n  autotakeout [OPTIONS]\n    --background          Start minimized to the system tray\n    --remind-check        Check if monthly Takeout backup is due and notify (used by systemd timer)\n    --remind-now          Force-send the monthly reminder notification right now\n    --sync-timer          Install/update the monthly reminder systemd --user timer\n    --screenshot FILE     Render window off-screen and save PPM\n    --help, -h            Show this help\n    --version, -V         Show version");
}

int64_t _run_cli() {
  BEN_TRACE_FN("_run_cli", "src/main.ben", 18);
  BEN_TRACE_LINE(19);
  auto args = ben::cli_args();
  BEN_TRACE_LINE(20);
  auto background = false;
  BEN_TRACE_LINE(21);
  auto screenshot_file = ben::String("");
  BEN_TRACE_LINE(22);
  int64_t i = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(23);
  while ((i < __ben_field_or_len(args))) {
    auto a = args[i];
    if ((((a == ben::String("--help")) || (a == ben::String("-h"))) || (a == ben::String("help")))) {
      ben::print(_usage());
      return static_cast<int64_t>(0LL);
    } else {
      if ((((a == ben::String("--version")) || (a == ben::String("-V"))) || (a == ben::String("version")))) {
        ben::print(ben::String("autotakeout 0.1.0"));
        return static_cast<int64_t>(0LL);
      } else {
        if ((a == ben::String("--remind-check"))) {
          auto r = reminder__run_remind_check(false);
          if ((!static_cast<bool>(r))) {
            ben::print(ben::String("autotakeout: remind-check failed"));
            return static_cast<int64_t>(1LL);
          }
          return static_cast<int64_t>(0LL);
        } else {
          if ((a == ben::String("--remind-now"))) {
            auto r = reminder__run_remind_check(true);
            if ((!static_cast<bool>(r))) {
              ben::print(ben::String("autotakeout: remind-now failed"));
              return static_cast<int64_t>(1LL);
            }
            return static_cast<int64_t>(0LL);
          } else {
            if ((a == ben::String("--sync-timer"))) {
              auto s = config__load_gui_settings();
              auto r = reminder__sync_timer(s);
              if ((!static_cast<bool>(r))) {
                ben::print(ben::String("autotakeout: sync-timer failed"));
                return static_cast<int64_t>(1LL);
              }
              ben::print(ben::String("Synced autotakeout-reminder.timer"));
              return static_cast<int64_t>(0LL);
            } else {
              if ((a == ben::String("--background"))) {
                background = true;
                env__set_env(ben::String("AUTOTAKEOUT_BACKGROUND"), ben::String("1"));
              } else {
                if ((a == ben::String("--screenshot"))) {
                  if (((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args))) {
                    screenshot_file = args[(i + static_cast<int64_t>(1LL))];
                    env__set_env(ben::String("AUTOTAKEOUT_SCREENSHOT"), screenshot_file);
                    i += static_cast<int64_t>(1LL);
                  } else {
                    ben::print(ben::String("autotakeout: --screenshot requires FILE"));
                    return static_cast<int64_t>(2LL);
                  }
                } else {
                  ben::print((ben::String("autotakeout: unknown option ") + ben::to_str(a) + ben::String("\n\n") + ben::to_str(_usage())));
                  return static_cast<int64_t>(2LL);
                }
              }
            }
          }
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(67);
  auto ctl = controller__autotakeout_controller_new();
  BEN_TRACE_LINE(68);
  int64_t win_w = static_cast<int64_t>(1120LL);
  BEN_TRACE_LINE(69);
  int64_t win_h = static_cast<int64_t>(740LL);
  BEN_TRACE_LINE(70);
  int64_t scroll_y = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(env__get_env_or(ben::String("BENUI_SCROLL_Y"), ben::String("0")))), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(71);
  auto dbg_page = env__get_env_or(ben::String("BENUI_PAGE"), ben::String(""));
  BEN_TRACE_LINE(72);
  if ((!dbg_page.empty())) {
    ctl.active_page = ben::move(dbg_page);
  }
  BEN_TRACE_LINE(74);
  auto dbg_menu = env__get_env_or(ben::String("BENUI_MENU"), ben::String(""));
  BEN_TRACE_LINE(75);
  if ((!dbg_menu.empty())) {
    ctl.open_menu = ben::move(dbg_menu);
  }
  BEN_TRACE_LINE(77);
  auto dbg_sheet = env__get_env_or(ben::String("BENUI_SHEET"), ben::String(""));
  BEN_TRACE_LINE(78);
  if ((!dbg_sheet.empty())) {
    ctl.active_sheet = ben::move(dbg_sheet);
  }
  BEN_TRACE_LINE(81);
  if ((!screenshot_file.empty())) {
    auto c = ui__canvas_new(win_w, win_h);
    auto tree = ui_main_window__qml_autotakeout_window(ctl, win_w, win_h, scroll_y);
    ui__render_tree_hovered(c, tree, ben::String(""));
    (void)(ui__save_ppm(c, screenshot_file));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(88);
  if ((!desktop__single_claim_or_forward(background))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(91);
  if (background) {
    if (desktop__tray_watcher_available()) {
      while ((!ctl.should_quit)) {
        auto ev_t = ui__window_wait_event_timeout(static_cast<int64_t>(500LL));
        if ((ev_t == (-static_cast<int64_t>(1LL)))) {
          break;
        }
      }
      return static_cast<int64_t>(0LL);
    }
    ben::print((ben::String("autotakeout-background: tray watcher not available (") + ben::to_str(ctl.cfg.products_summary) + ben::String(")")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(101);
  auto is_shot = (!env__get_env_or(ben::String("BENUI_SCREENSHOT"), ben::String("")).empty());
  BEN_TRACE_LINE(103);
  if (ui__window_open(ben::String("Autotakeout"))) {
    auto init_w = ui__window_width();
    auto init_h = ui__window_height();
    if (((init_w >= static_cast<int64_t>(640LL)) && (init_h >= static_cast<int64_t>(480LL)))) {
      win_w = ben::move(init_w);
      win_h = ben::move(init_h);
    }
    auto canvas = ui__canvas_new(win_w, win_h);
    auto dirty = true;
    auto hovered = ben::String("");
    auto tree = ui_main_window__qml_autotakeout_window(ctl, win_w, win_h, scroll_y);
    while ((!ctl.should_quit)) {
      auto runner_dirty = false;
      while ((ctl.runner_pending.load() > static_cast<int64_t>(0LL))) {
        (void)(ctl.runner_pending.fetch_add((-static_cast<int64_t>(1LL))));
        auto msg = ben::or_else(ctl.runner_ch.recv(), ben::String(""));
        if ((!msg.empty())) {
          if (runner__handle_runner_msg(ctl.runner, ctl.prompt, msg)) {
            if ((ctl.prompt.active && ctl.active_sheet.empty())) {
              ctl.active_sheet = ben::String("prompt");
            }
            runner_dirty = true;
            if (ben::str_starts_with(msg, ben::String("DONE:"))) {
              controller__refresh_state(ctl);
            }
          }
        }
      }
      if (runner_dirty) {
        dirty = true;
      }
      if (dirty) {
        tree = ui_main_window__qml_autotakeout_window(ctl, win_w, win_h, scroll_y);
        if (ctl.active_sheet.empty()) {
          scroll_y = ui__ui_scroll_value(tree);
        }
        ui__render_tree_hovered(canvas, tree, hovered);
        (void)(ui__window_present(canvas));
        dirty = false;
      }
      int64_t ev = (-static_cast<int64_t>(1LL));
      if (is_shot) {
        ev = ui__window_wait_event();
      } else {
        ev = ui__window_wait_event_timeout(static_cast<int64_t>(120LL));
      }
      if ((ev == (-static_cast<int64_t>(1LL)))) {
        ctl.should_quit = true;
      } else {
        if ((ev == static_cast<int64_t>(1LL))) {
          auto act = ui__hit_test(tree, ui__mouse_x(), ui__mouse_y());
          if ((!act.empty())) {
            bridge__autotakeout_bridge_dispatch(ctl, act);
            dirty = true;
          } else {
            if ((!ctl.open_menu.empty())) {
              ctl.open_menu = ben::String("");
              dirty = true;
            }
          }
        } else {
          if ((ev == static_cast<int64_t>(2LL))) {
            auto nw = ui__window_width();
            auto nh = ui__window_height();
            if (((nw >= static_cast<int64_t>(640LL)) && (nh >= static_cast<int64_t>(480LL)))) {
              win_w = nw;
              win_h = nh;
              ui__canvas_resize(canvas, win_w, win_h);
              dirty = true;
            }
          } else {
            if ((ev == static_cast<int64_t>(3LL))) {
              scroll_y += ui__ui_scroll_dy();
              if ((scroll_y < static_cast<int64_t>(0LL))) {
                scroll_y = static_cast<int64_t>(0LL);
              }
              dirty = true;
            } else {
              if ((ev == static_cast<int64_t>(4LL))) {
                auto kc = ui__key_code();
                if ((kc == static_cast<int64_t>(1LL))) {
                  ctl.open_menu = ben::String("");
                  ctl.active_sheet = ben::String("");
                  ctl.focused_field = ben::String("");
                  dirty = true;
                } else {
                  if (bridge__handle_text_key(ctl, kc, ui__key_char())) {
                    dirty = true;
                  }
                }
              } else {
                if ((ev == static_cast<int64_t>(5LL))) {
                  auto nhov = ui__hit_test(tree, ui__mouse_x(), ui__mouse_y());
                  if ((nhov != hovered)) {
                    hovered = nhov;
                    dirty = true;
                  }
                }
              }
            }
          }
        }
      }
    }
  } else {
    ben::print((ben::String("autotakeout-ben: ") + ben::to_str(ctl.cfg.products_summary) + ben::String(" · ") + ben::to_str(ctl.cfg.restic_repo)));
  }
  BEN_TRACE_LINE(183);
  return static_cast<int64_t>(0LL);
}

