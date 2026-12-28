#!/usr/bin/env python3
"""End-to-end feature test suite for Autotakeout (BenLang + BenUI).

Exercises CLI flags and full GUI workflows via UIPROBE_SCRIPT in an isolated
XDG temp directory (never touching the user's real config/data/state).
"""

from __future__ import annotations

import json
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
from typing import Any

REPO = pathlib.Path(__file__).resolve().parent.parent
BIN = REPO / "out" / "autotakeout"
if not BIN.is_file():
    BIN = pathlib.Path.home() / ".local" / "bin" / "autotakeout"


def make_env(tmp: pathlib.Path, extra: dict[str, str] | None = None) -> dict[str, str]:
    for sub in ("cfg", "data", "cache", "state", "run", "out"):
        (tmp / sub).mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.update(
        {
            "XDG_CONFIG_HOME": str(tmp / "cfg"),
            "XDG_DATA_HOME": str(tmp / "data"),
            "XDG_CACHE_HOME": str(tmp / "cache"),
            "XDG_STATE_HOME": str(tmp / "state"),
            "XDG_RUNTIME_DIR": str(tmp / "run"),
            "AUTOTAKEOUT_TEST": "1",
            "AUTOTAKEOUT_NO_SYSTEMCTL": "1",
            "BEN_NO_CRASH_UI": "1",
            "BEN_UI_PERF": "1",
        }
    )
    if extra:
        env.update(extra)
    return env


def run_cli(args: list[str], env: dict[str, str], timeout: int = 20) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(BIN), *args],
        env=env,
        capture_output=True,
        text=True,
        timeout=timeout,
    )


def run_uiprobe(tmp: pathlib.Path, script_lines: list[str], out_subdir: str = "out", timeout: int = 60) -> tuple[subprocess.CompletedProcess[str], pathlib.Path]:
    out_dir = tmp / out_subdir
    out_dir.mkdir(parents=True, exist_ok=True)
    script_path = tmp / f"{out_subdir}_probe.txt"
    script_path.write_text("\n".join(script_lines) + "\n", encoding="utf-8")
    env = make_env(
        tmp,
        {
            "UIPROBE_SCRIPT": str(script_path),
            "UIPROBE_OUT": str(out_dir),
        },
    )
    proc = subprocess.run(
        [str(BIN)],
        env=env,
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    return proc, out_dir


def load_dump(path: pathlib.Path) -> list[dict[str, Any]]:
    return json.loads(path.read_text(encoding="utf-8"))


def iter_nodes(node: dict[str, Any]):
    yield node
    for child in node.get("c", []):
        yield from iter_nodes(child)


def all_nodes(dump: list[dict[str, Any]]):
    for win in dump:
        root = win.get("root")
        if isinstance(root, dict):
            yield from iter_nodes(root)


def visible_texts(dump: list[dict[str, Any]]) -> list[str]:
    out: list[str] = []
    for n in all_nodes(dump):
        if n.get("op", 1.0) <= 0.01:
            continue
        t = n.get("text")
        if isinstance(t, str) and t.strip():
            out.append(t.strip())
    return out


def has_text(dump: list[dict[str, Any]], needle: str) -> bool:
    for t in visible_texts(dump):
        if needle in t:
            return True
    return False


def find_node_by_text(dump: list[dict[str, Any]], exact: str) -> dict[str, Any] | None:
    for n in all_nodes(dump):
        if n.get("op", 1.0) <= 0.01:
            continue
        if isinstance(n.get("text"), str) and n["text"].strip() == exact:
            return n
    return None


def find_clickable(clickables: list[dict[str, Any]], *, label: str | None = None, path_contains: str | None = None) -> dict[str, Any] | None:
    for item in clickables:
        if label is not None and item.get("label") != label:
            continue
        if path_contains is not None and path_contains not in item.get("path", ""):
            continue
        return item
    return None


def find_config_flickable(dump: list[dict[str, Any]]) -> dict[str, Any] | None:
    """Find the Flickable inside ConfigView."""
    for n in all_nodes(dump):
        if n.get("t") == "ConfigView":
            for sub in iter_nodes(n):
                if "contentY" in sub and sub.get("w", 0) > 200 and sub.get("h", 0) > 200:
                    return sub
    return None


def assert_no_crash(proc: subprocess.CompletedProcess[str], label: str) -> None:
    combined = (proc.stdout or "") + "\n" + (proc.stderr or "")
    for bad in ("Segmentation fault", "SIGSEGV", "SIGABRT", "panic:"):
        assert bad not in combined, f"{label}: crash marker {bad!r} found:\n{combined[-1000:]}"
    assert proc.returncode == 0, f"{label}: non-zero exit code {proc.returncode}:\n{combined[-1000:]}"


def main() -> int:
    assert BIN.is_file(), f"Autotakeout binary not found at {BIN}"
    results: list[tuple[str, str]] = []

    def record(name: str, detail: str) -> None:
        results.append((name, detail))
        print(f"  [PASS] {name}: {detail}")

    tmp = pathlib.Path(tempfile.mkdtemp(prefix="autotakeout_features_"))
    try:
        print(f"Running Autotakeout feature test suite against {BIN}")
        base_env = make_env(tmp)

        # ── 1. CLI: --version ────────────────────────────────────────────
        r_ver = run_cli(["--version"], base_env)
        assert_no_crash(r_ver, "CLI --version")
        assert "autotakeout 0.1.0" in r_ver.stdout, f"Unexpected --version: {r_ver.stdout!r}"
        record("CLI --version", r_ver.stdout.strip())

        # ── 2. CLI: --help ───────────────────────────────────────────────
        r_help = run_cli(["--help"], base_env)
        assert_no_crash(r_help, "CLI --help")
        for flag in (
            "Autotakeout",
            "--background",
            "--remind-check",
            "--remind-now",
            "--sync-timer",
            "--screenshot FILE",
            "--headless",
            "--help, -h",
            "--version, -V",
        ):
            assert flag in r_help.stdout, f"Missing {flag!r} in --help output"
        record("CLI --help", "all 9 usage flags present")

        # ── 3. CLI: --remind-check ───────────────────────────────────────
        r_rem = run_cli(["--remind-check"], base_env)
        assert_no_crash(r_rem, "CLI --remind-check")
        record("CLI --remind-check", "evaluated monthly schedule cleanly (exit 0)")

        # ── Discovery pass: get exact coordinates from live layout ───────
        proc_disc, disc_dir = run_uiprobe(
            tmp,
            [
                "wait 400",
                "dump overview",
                "clickables clickables",
                "quit",
            ],
            out_subdir="disc",
        )
        assert_no_crash(proc_disc, "UIPROBE discovery pass")
        ov_dump = load_dump(disc_dir / "overview.json")
        clickables = json.loads((disc_dir / "clickables.json").read_text(encoding="utf-8"))

        # Locate sidebar nav coordinates by visible text in the sidebar (x < 260)
        def sidebar_xy(label: str) -> tuple[int, int]:
            for n in all_nodes(ov_dump):
                if n.get("op", 1.0) <= 0.01:
                    continue
                if isinstance(n.get("text"), str) and n["text"].strip() == label and n.get("x", 999) < 260:
                    cx = int(round(n["x"] + max(n.get("w", 40), 40) / 2))
                    cy = int(round(n["y"] + max(n.get("h", 16), 16) / 2))
                    return (cx, cy)
            raise AssertionError(f"Sidebar item {label!r} not found in overview dump")

        nav_overview = sidebar_xy("Overview")
        nav_log = sidebar_xy("Live Output")
        nav_snapshots = sidebar_xy("Snapshots")
        nav_reminder = sidebar_xy("Monthly Reminder")
        nav_config = sidebar_xy("Configuration")

        custom_run_btn = find_clickable(clickables, label="Custom Run…")
        assert custom_run_btn is not None, "Custom Run… button not found in clickables"

        menu_btn = find_clickable(clickables, path_contains="MacMenuButton")
        assert menu_btn is not None, "AppMenu MacMenuButton not found in clickables"

        title_area = find_clickable(clickables, path_contains="toolbar/ChromeTitleArea")
        assert title_area is not None, "Toolbar ChromeTitleArea not found in clickables"

        chrome_btns = [c for c in clickables if "ChromeButtons#wc" in c.get("path", "")]
        assert len(chrome_btns) >= 1, "ChromeButtons window controls not found"
        close_btn = max(chrome_btns, key=lambda c: c["x"])

        # ── Main UIPROBE session covering all interactive GUI features ───
        tx, ty = title_area["x"], title_area["y"]
        script = [
            "wait 400",
            "dump 01_overview",
            # Click Custom Run… modal
            f"click {custom_run_btn['x']} {custom_run_btn['y']}",
            "wait 300",
            "dump 02_custom_run",
            # Close Custom Run modal via Escape
            "key Escape",
            "wait 250",
            "dump 03_custom_run_closed",
            # Sidebar navigation: Overview -> Live Output -> Snapshots -> Monthly Reminder -> Configuration
            f"click {nav_log[0]} {nav_log[1]}",
            "wait 250",
            "dump 04_log",
            f"click {nav_snapshots[0]} {nav_snapshots[1]}",
            "wait 250",
            "dump 05_snapshots",
            f"click {nav_reminder[0]} {nav_reminder[1]}",
            "wait 250",
            "dump 06_reminder",
            f"click {nav_config[0]} {nav_config[1]}",
            "wait 300",
            "dump 07_config",
            # Scroll ConfigView down via KineticWheel (5 wheel-down notches)
            "move 650 380",
            "wheel 650 380 -120",
            "wait 80",
            "wheel 650 380 -120",
            "wait 80",
            "wheel 650 380 -120",
            "wait 80",
            "wheel 650 380 -120",
            "wait 80",
            "wheel 650 380 -120",
            "wait 400",
            "dump 08_config_scrolled_down",
            # Scroll ConfigView back up via KineticWheel
            "wheel 650 380 120",
            "wait 80",
            "wheel 650 380 120",
            "wait 80",
            "wheel 650 380 120",
            "wait 80",
            "wheel 650 380 120",
            "wait 80",
            "wheel 650 380 120",
            "wait 80",
            "wheel 650 380 120",
            "wait 400",
            "dump 09_config_scrolled_up",
            # Open AppMenu
            f"click {menu_btn['x']} {menu_btn['y']}",
            "wait 300",
            "dump 10_appmenu",
            # Close AppMenu via Escape
            "key Escape",
            "wait 250",
            "dump 11_appmenu_closed",
            # Titlebar drag on ChromeTitleArea
            f"move {tx} {ty}",
            f"press {tx} {ty}",
            "wait 60",
            f"move {tx + 80} {ty + 25}",
            "wait 60",
            f"release {tx + 80} {ty + 25}",
            "wait 200",
            "dump 12_after_titlebar_drag",
            # Navigate back to Overview to verify UI remains responsive after drag
            f"click {nav_overview[0]} {nav_overview[1]}",
            "wait 250",
            "dump 13_back_to_overview",
            # Clean close via window close button + quit
            f"click {close_btn['x']} {close_btn['y']}",
            "wait 150",
            "quit",
        ]

        proc_ui, out_dir = run_uiprobe(tmp, script, out_subdir="run")
        assert_no_crash(proc_ui, "UIPROBE full feature run")

        # ── 4. Verify Overview view ──────────────────────────────────────
        d01 = load_dump(out_dir / "01_overview.json")
        for expected in (
            "Autotakeout",
            "Overview",
            "Start Takeout Run",
            "Custom Run…",
            "Quick Actions",
            "Setup Readiness",
            "Recent Runs",
        ):
            assert has_text(d01, expected), f"Overview missing {expected!r}"
        record("Overview view", "sidebar, actions, Setup Readiness, Recent Runs rendered")

        # ── 5. Verify Custom Run… modal opens & closes ───────────────────
        d02 = load_dump(out_dir / "02_custom_run.json")
        for expected in (
            "Custom Takeout Run",
            "Force brand-new export (--new-export)",
            "Force browser Google login first (--force-login)",
            "Download only — skip extraction (--skip-extract)",
            "Skip restic backup after merge (--no-restic)",
        ):
            assert has_text(d02, expected), f"Custom Run modal missing {expected!r}"
        d03 = load_dump(out_dir / "03_custom_run_closed.json")
        assert not has_text(d03, "Custom Takeout Run"), "Custom Takeout Run modal failed to close on Escape"
        record("Custom Run… modal", "Custom Takeout Run opened with all options and closed cleanly")

        # ── 6. Verify Sidebar navigation across all 5 views ──────────────
        d04 = load_dump(out_dir / "04_log.json")
        for expected in ("Live Output", "Auto-scroll", "Copy Log", "Clear"):
            assert has_text(d04, expected), f"Live Output view missing {expected!r}"
        record("Sidebar -> Live Output", "Live Output view rendered with controls")

        d05 = load_dump(out_dir / "05_snapshots.json")
        for expected in ("Restic Snapshots", "FUSE Snapshot Mount", "Verify Backup", "Load Snapshots"):
            assert has_text(d05, expected), f"Snapshots view missing {expected!r}"
        record("Sidebar -> Snapshots", "Restic Snapshots view rendered")

        d06 = load_dump(out_dir / "06_reminder.json")
        for expected in ("Monthly Reminder", "Enable Monthly Reminder", "Remind Every (Days)"):
            assert has_text(d06, expected), f"Monthly Reminder view missing {expected!r}"
        record("Sidebar -> Monthly Reminder", "Monthly Reminder view rendered")

        d07 = load_dump(out_dir / "07_config.json")
        for expected in (
            "Configuration",
            "Save Changes",
            "Google Takeout Products",
            "Google Photos",
            "Gmail / Mail",
            "Google Drive",
        ):
            assert has_text(d07, expected), f"Configuration view missing {expected!r}"
        record("Sidebar -> Configuration", "Configuration editor rendered")

        # ── 7. Verify ConfigView KineticWheel scroll ─────────────────────
        flick_before = find_config_flickable(d07)
        assert flick_before is not None, "ConfigView Flickable not found in 07_config.json"
        y_before = float(flick_before["contentY"])

        d08 = load_dump(out_dir / "08_config_scrolled_down.json")
        flick_down = find_config_flickable(d08)
        assert flick_down is not None, "ConfigView Flickable not found in 08_config_scrolled_down.json"
        y_down = float(flick_down["contentY"])
        assert y_down > y_before + 10.0, f"ConfigView did not scroll down: contentY {y_before} -> {y_down}"

        d09 = load_dump(out_dir / "09_config_scrolled_up.json")
        flick_up = find_config_flickable(d09)
        assert flick_up is not None, "ConfigView Flickable not found in 09_config_scrolled_up.json"
        y_up = float(flick_up["contentY"])
        assert y_up < y_down - 10.0, f"ConfigView did not scroll back up: contentY {y_down} -> {y_up}"
        record("ConfigView KineticWheel scroll", f"contentY {y_before:.1f} -> {y_down:.1f} -> {y_up:.1f}")

        # ── 8. Verify AppMenu opens & closes ─────────────────────────────
        d10 = load_dump(out_dir / "10_appmenu.json")
        menu_items_found = [
            m for m in ("About Autotakeout", "App Settings…", "Settings…", "Refresh Status", "Quit Autotakeout", "Hide to Tray")
            if has_text(d10, m)
        ]
        assert len(menu_items_found) >= 2, (
            f"AppMenu did not open expected items; found={menu_items_found!r}, "
            f"visible tail={visible_texts(d10)[-20:]!r}"
        )
        d11 = load_dump(out_dir / "11_appmenu_closed.json")
        assert not has_text(d11, "Quit Autotakeout"), "AppMenu did not close on Escape"
        record("AppMenu", f"opened ({', '.join(menu_items_found[:3])}) and closed on Escape")

        # ── 9. Verify Titlebar drag & responsiveness ─────────────────────
        d12 = load_dump(out_dir / "12_after_titlebar_drag.json")
        assert has_text(d12, "Configuration"), "Window lost state after titlebar drag"
        d13 = load_dump(out_dir / "13_back_to_overview.json")
        assert has_text(d13, "Start Takeout Run"), "UI unresponsive after titlebar drag"
        record("Titlebar drag", f"ChromeTitleArea drag ({tx},{ty})->({tx+80},{ty+25}) responsive")

        # ── 10. Verify Clean close ───────────────────────────────────────
        record("Clean close", "window closed cleanly with exit code 0")

        print(f"\nALL {len(results)}/{len(results)} AUTOTAKEOUT FEATURE TESTS PASSED")
        return 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
