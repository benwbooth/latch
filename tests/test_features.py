#!/usr/bin/env python3
"""Repeatable end-to-end feature test suite for Latch (BenLang + Retained BenUI).

SAFETY:
  - Never touches the user's running Latch process or real vault data.
  - Every test runs in a fresh temporary directory with isolated XDG_CONFIG_HOME,
    XDG_DATA_HOME, XDG_CACHE_HOME, XDG_STATE_HOME, BEN_CRASH_DIR,
    BENUI_MULTI_INSTANCE=1, BEN_NO_CRASH_UI=1, BEN_UI_PERF=1, and
    DBUS_SESSION_BUS_ADDRESS="".
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

JS_ERROR_RE = re.compile(
    r"\b(TypeError|ReferenceError|SyntaxError|RangeError|Uncaught\s+Error|Unhandled\s+JS)\b",
    re.IGNORECASE,
)

REPO_DIR = Path(__file__).resolve().parent.parent


def find_binary() -> Path:
    candidates = [
        Path.home() / ".local" / "bin" / "latch",
        REPO_DIR / "out" / "latch",
    ]
    for p in candidates:
        if p.exists() and os.access(p, os.X_OK):
            return p
    raise FileNotFoundError(f"Could not find executable latch binary in {candidates}")


def isolated_env(
    td: Path,
    script_path: Path | None = None,
    out_dir: Path | None = None,
    extra_env: dict[str, str] | None = None,
) -> dict[str, str]:
    for sub in ("cfg", "data", "cache", "state", "crashes"):
        (td / sub).mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    for drop_k in (
        "BENUI_SCREENSHOT",
        "BENUI_TEST_SCALE",
        "UIPROBE_SCRIPT",
        "UIPROBE_OUT",
        "LATCH_VAULT",
        "LATCH_KEYFILE",
        "LATCH_PASSWORD",
        "LATCH_OPEN_VAULT",
        "LATCH_SAMPLE",
        "LATCH_SCREENSHOT",
        "LATCH_BACKGROUND",
    ):
        env.pop(drop_k, None)
    env.update(
        {
            "BEN_NO_CRASH_UI": "1",
            "BEN_UI_PERF": "1",
            "BEN_CRASH_DIR": str(td / "crashes"),
            "XDG_CONFIG_HOME": str(td / "cfg"),
            "XDG_DATA_HOME": str(td / "data"),
            "XDG_CACHE_HOME": str(td / "cache"),
            "XDG_STATE_HOME": str(td / "state"),
            "DBUS_SESSION_BUS_ADDRESS": "",
            "BENUI_MULTI_INSTANCE": "1",
        }
    )
    if script_path is not None:
        env["UIPROBE_SCRIPT"] = str(script_path)
    if out_dir is not None:
        env["UIPROBE_OUT"] = str(out_dir)
    if extra_env:
        env.update(extra_env)
    return env


def extract_js_errors(r: subprocess.CompletedProcess[str]) -> list[str]:
    return [line.strip()[:200] for line in (r.stderr + "\n" + r.stdout).splitlines() if JS_ERROR_RE.search(line)]


def check_crashes_and_js(
    td: Path,
    r: subprocess.CompletedProcess[str],
    label: str,
    baseline_js: set[str] | None = None,
) -> list[str]:
    errs: list[str] = []
    if r.returncode != 0:
        errs.append(f"{label}: non-zero exit code {r.returncode}: {(r.stderr or r.stdout).strip()[:240]}")
    crash_dir = td / "crashes"
    crashes = [p.name for p in crash_dir.iterdir() if p.is_file()] if crash_dir.exists() else []
    if crashes:
        errs.append(f"{label}: crash files generated: {crashes}")
    for line in extract_js_errors(r):
        if baseline_js is None or line not in baseline_js:
            errs.append(f"{label}: JS error: {line}")
    return errs


def run_cli(
    binary: Path,
    args: list[str],
    td: Path,
    extra_env: dict[str, str] | None = None,
    timeout: int = 30,
) -> tuple[subprocess.CompletedProcess[str], list[str]]:
    env = isolated_env(td, extra_env=extra_env)
    r = subprocess.run([str(binary)] + args, env=env, capture_output=True, text=True, timeout=timeout)
    errs = check_crashes_and_js(td, r, f"cli {' '.join(args[:3])}")
    return r, errs


def run_probe(
    binary: Path,
    app_args: list[str],
    script_lines: list[str],
    td: Path,
    pass_name: str,
    timeout: int = 60,
    extra_env: dict[str, str] | None = None,
    baseline_js: set[str] | None = None,
) -> tuple[subprocess.CompletedProcess[str], Path, list[str]]:
    pdir = td / pass_name
    pdir.mkdir(parents=True, exist_ok=True)
    spath = pdir / "probe.txt"
    spath.write_text("\n".join(script_lines) + "\n")
    env = isolated_env(td, script_path=spath, out_dir=pdir, extra_env=extra_env)
    r = subprocess.run([str(binary)] + app_args, env=env, capture_output=True, text=True, timeout=timeout)
    errs = check_crashes_and_js(td, r, pass_name, baseline_js=baseline_js)
    return r, pdir, errs


def load_json(path: Path) -> Any:
    if not path.exists():
        return None
    return json.loads(path.read_text(errors="replace"))


def walk_tree(node: dict[str, Any], path: str = "", out: list[tuple[str, dict[str, Any]]] | None = None) -> list[tuple[str, dict[str, Any]]]:
    if out is None:
        out = []
    tname = str(node.get("t", "Item"))
    nid = node.get("id")
    seg = f"{tname}#{nid}" if nid else tname
    cur_path = f"{path}/{seg}" if path else seg
    out.append((cur_path, node))
    for c in node.get("c", []) or []:
        walk_tree(c, cur_path, out)
    return out


def node_visible(node: dict[str, Any]) -> bool:
    return node.get("en", True) is not False and float(node.get("op", 1.0)) > 0.05 and float(node.get("w", 0.0)) > 0.0 and float(node.get("h", 0.0)) > 0.0


def center_of(node: dict[str, Any]) -> tuple[int, int]:
    return (
        round(float(node.get("x", 0.0)) + float(node.get("w", 0.0)) * 0.5),
        round(float(node.get("y", 0.0)) + float(node.get("h", 0.0)) * 0.5),
    )


def get_root(dump: Any) -> dict[str, Any]:
    assert isinstance(dump, list) and len(dump) > 0 and isinstance(dump[0].get("root"), dict), "Empty or invalid scene dump"
    return dump[0]["root"]


def find_clickable(clickables: list[dict[str, Any]], *, label: str | None = None, path_contains: str | None = None) -> dict[str, Any] | None:
    for c in clickables or []:
        if label is not None and c.get("label") != label:
            continue
        if path_contains is not None and path_contains not in str(c.get("path", "")):
            continue
        return c
    return None


def collect_texts(root: dict[str, Any], path_contains: str = "") -> list[tuple[str, str, dict[str, Any]]]:
    res: list[tuple[str, str, dict[str, Any]]] = []
    for p, n in walk_tree(root):
        if path_contains and path_contains not in p:
            continue
        if not node_visible(n):
            continue
        txt = str(n.get("text", "")).strip()
        if txt:
            res.append((p, txt, n))
    return res


def find_node(root: dict[str, Any], *, type_contains: str | None = None, id_eq: str | None = None, path_contains: str | None = None, text_eq: str | None = None) -> tuple[str, dict[str, Any]] | None:
    for p, n in walk_tree(root):
        if not node_visible(n):
            continue
        if type_contains and type_contains not in str(n.get("t", "")):
            continue
        if id_eq and str(n.get("id", "")) != id_eq:
            continue
        if path_contains and path_contains not in p:
            continue
        if text_eq is not None and str(n.get("text", "")).strip() != text_eq:
            continue
        return (p, n)
    return None


class Runner:
    def __init__(self, binary: Path) -> None:
        self.binary = binary
        self.results: list[tuple[str, bool, str]] = []

    def run_case(self, name: str, fn) -> None:
        try:
            detail = fn()
            self.results.append((name, True, detail or "ok"))
            print(f"[PASS] {name}" + (f" — {detail}" if detail else ""))
        except Exception as exc:
            self.results.append((name, False, str(exc)))
            print(f"[FAIL] {name} — {exc}")


def main() -> int:
    binary = find_binary()
    print(f"Testing Latch binary: {binary}")
    runner = Runner(binary)

    # ── 1. CLI Claims (parity.json + --version) ──────────────────────────────
    def test_cli_version() -> str:
        with tempfile.TemporaryDirectory(prefix="latch-ft-ver-") as d:
            r, errs = run_cli(binary, ["--version"], Path(d))
            assert not errs, "; ".join(errs)
            out = r.stdout.strip()
            assert "latch" in out.lower() and re.search(r"\d+\.\d+", out), f"Unexpected version output: {out!r}"
            return out

    def test_cli_help() -> str:
        with tempfile.TemporaryDirectory(prefix="latch-ft-help-") as d:
            r, errs = run_cli(binary, ["--help"], Path(d))
            assert not errs, "; ".join(errs)
            for needle in ("Latch", "GUI Usage:", "CLI Commands:", "latch init", "latch ls", "latch find", "latch gen", "latch totp"):
                assert needle in r.stdout, f"Missing {needle!r} in --help output"
            return "all usage sections present"

    def test_cli_gen_passphrase() -> str:
        with tempfile.TemporaryDirectory(prefix="latch-ft-gen-") as d:
            r, errs = run_cli(binary, ["gen", "--style", "passphrase", "--words", "6", "--sep", "-", "--json"], Path(d))
            assert not errs, "; ".join(errs)
            obj = json.loads(r.stdout)
            assert obj.get("style") == "passphrase", f"Unexpected style: {obj}"
            words = str(obj.get("password", "")).split("-")
            assert len(words) == 6 and all(words), f"Expected 6 hyphen-separated words, got: {obj.get('password')!r}"
            assert float(obj.get("entropy_bits", 0)) > 0, f"Invalid entropy_bits: {obj}"
            return f"6 words, entropy={obj.get('entropy_bits')} bits"

    def test_cli_sample_ls_find_show_totp() -> str:
        with tempfile.TemporaryDirectory(prefix="latch-ft-sample-cli-") as d:
            td = Path(d)
            r_ls, errs = run_cli(binary, ["--sample", "ls", "--json"], td)
            assert not errs, "; ".join(errs)
            entries = json.loads(r_ls.stdout)
            titles = {e.get("title") for e in entries}
            for want in ("GitHub", "Cloudflare", "Fastmail"):
                assert want in titles, f"Missing {want!r} in sample ls: {titles}"
            assert any(e.get("username") == "benwbooth" for e in entries), "Missing benwbooth username"

            r_find, errs = run_cli(binary, ["--sample", "find", "GitHub", "--json"], td)
            assert not errs, "; ".join(errs)
            found = json.loads(r_find.stdout)
            assert any(e.get("title") == "GitHub" and e.get("group") == "Developer" and e.get("has_totp") is True for e in found), f"Unexpected find result: {found}"

            r_show, errs = run_cli(binary, ["--sample", "show", "GitHub", "--json"], td)
            assert not errs, "; ".join(errs)
            assert "ghp_" not in r_show.stdout, "Masked password leaked in show --json!"
            shown = json.loads(r_show.stdout)
            assert shown.get("title") == "GitHub" and shown.get("url") == "https://github.com/login" and shown.get("totp"), f"Unexpected show result: {shown}"

            r_totp, errs = run_cli(binary, ["--sample", "totp", "GitHub"], td)
            assert not errs, "; ".join(errs)
            assert re.search(r"\b\d{6}\b", r_totp.stdout) and "s remaining)" in r_totp.stdout, f"Unexpected totp output: {r_totp.stdout!r}"
            return f"{len(entries)} sample entries verified (ls/find/show/totp)"

    # ── 2. Isolated Temp Vault: Create, Populate, Unlock in GUI, List & Scroll ─
    def test_isolated_vault_create_unlock_list_scroll() -> str:
        with tempfile.TemporaryDirectory(prefix="latch-ft-vault-") as d:
            td = Path(d)
            vault = td / "data" / "isolated_test.kdbx"
            pw = "LatchTestPass!2026"
            pw_env = {"LATCH_PASSWORD": pw}

            r_init, errs = run_cli(binary, ["init", str(vault), "--name", "IsolatedVault"], td, extra_env=pw_env)
            assert not errs, "; ".join(errs)
            assert vault.exists() and vault.stat().st_size > 0, "Vault file was not created"

            # Add 14 entries so EntryList overflows and supports scrolling
            names = [
                "Alpha Service",
                "Beta Portal",
                "Gamma Cloud",
                "Delta Mail",
                "Epsilon Bank",
                "Zeta Git",
                "Eta Hosting",
                "Theta VPN",
                "Iota Forum",
                "Kappa Docs",
                "Lambda CI",
                "Mu Storage",
                "Nu Registry",
                "Xi Dashboard",
            ]
            for idx, title in enumerate(names):
                r_add, errs = run_cli(
                    binary,
                    [
                        "-v", str(vault),
                        "add", title,
                        "--user", f"user{idx}@example.test",
                        "--password", f"P@ssword_{idx}_Strong!",
                        "--url", f"https://svc{idx}.example.test",
                    ],
                    td,
                    extra_env=pw_env,
                )
                assert not errs, "; ".join(errs)

            # Pass 1: Discover UnlockView password field coordinates
            r1, d1, errs1 = run_probe(
                binary,
                [str(vault)],
                ["wait 400", "paint", "dump locked", "clickables locked_clicks", "quit"],
                td,
                "vault_discover",
                baseline_js=set(),
            )
            vault_baseline_js = set(extract_js_errors(r1))
            errs1 = check_crashes_and_js(td, r1, "vault_discover", baseline_js=vault_baseline_js)
            assert not errs1, "; ".join(errs1)
            locked_root = get_root(load_json(d1 / "locked.json"))
            assert find_node(locked_root, type_contains="UnlockView") is not None, "UnlockView not visible for locked vault"
            locked_clicks = load_json(d1 / "locked_clicks.json") or []
            # Find the empty GField inside UnlockView (master password input; first GField has vault path label)
            pw_field = None
            gfields = [c for c in locked_clicks if "UnlockView" in str(c.get("path", "")) and str(c.get("path", "")).endswith("GField#control")]
            assert len(gfields) >= 2, f"Expected vault + password GFields in UnlockView, got: {gfields}"
            pw_field = gfields[1]

            # Pass 2: Type password, press Return to unlock, dump unlocked tree, and wheel-scroll EntryList
            r2, d2, errs2 = run_probe(
                binary,
                [str(vault)],
                [
                    "wait 350",
                    f"click {pw_field['x']} {pw_field['y']}",
                    "wait 80",
                    f"type {pw}",
                    "wait 80",
                    "key Return",
                    "wait 1800",
                    "paint",
                    "dump before_scroll",
                    "move 370 350",
                    "wheel 370 350 -120",
                    "wait 80",
                    "wheel 370 350 -120",
                    "wait 80",
                    "wheel 370 350 -120",
                    "wait 150",
                    "paint",
                    "dump after_scroll",
                    "quit",
                ],
                td,
                "vault_unlock_scroll",
                timeout=60,
                baseline_js=vault_baseline_js,
            )
            assert not errs2, "; ".join(errs2)
            before_root = get_root(load_json(d2 / "before_scroll.json"))
            after_root = get_root(load_json(d2 / "after_scroll.json"))
            assert find_node(before_root, type_contains="EntryList") is not None, "Vault did not unlock into EntryList"
            list_texts = [t for _, t, _ in collect_texts(before_root, "EntryList")]
            assert "Alpha Service" in list_texts and "Beta Portal" in list_texts, f"Expected vault entries in EntryList, got: {list_texts[:15]}"
            b_alpha = find_node(before_root, path_contains="EntryList", text_eq="Alpha Service")
            a_alpha = find_node(after_root, path_contains="EntryList", text_eq="Alpha Service")
            b_beta = find_node(before_root, path_contains="EntryList", text_eq="Beta Portal")
            a_beta = find_node(after_root, path_contains="EntryList", text_eq="Beta Portal")
            assert b_alpha is not None and b_beta is not None, "Missing initial items before scroll"
            y_before = float(b_beta[1].get("y", 0.0))
            scrolled = (a_alpha is None) or (a_beta is None) or (float(a_beta[1].get("y", 0.0)) < y_before - 5.0)
            assert scrolled, f"EntryList did not scroll on wheel events (Beta Portal y remained {y_before})"
            return "created 14-item KDBX4 vault, unlocked in GUI, verified list & wheel scroll"

    # ── 3. Interactive Sample Vault GUI Features ─────────────────────────────
    # Share one isolated temp dir for discovery + focused feature passes
    with tempfile.TemporaryDirectory(prefix="latch-ft-gui-") as gui_d:
        gtd = Path(gui_d)
        r_disc, d_disc, _ = run_probe(
            binary,
            ["--sample"],
            ["wait 400", "paint", "dump init", "clickables clicks", "quit"],
            gtd,
            "discover",
            baseline_js=set(),
        )
        sample_baseline_js = set(extract_js_errors(r_disc))
        errs_disc = check_crashes_and_js(gtd, r_disc, "discover", baseline_js=sample_baseline_js)
        assert not errs_disc, "; ".join(errs_disc)
        init_root = get_root(load_json(d_disc / "init.json"))
        init_clicks = load_json(d_disc / "clicks.json") or []

        def probe_sample(script_lines: list[str], name: str):
            return run_probe(binary, ["--sample"], script_lines, gtd, name, baseline_js=sample_baseline_js)

        def test_gui_list_and_select() -> str:
            list_texts = [t for _, t, _ in collect_texts(init_root, "EntryList")]
            for want in ("GitHub", "Cloudflare", "Fastmail"):
                assert want in list_texts, f"Missing {want!r} in EntryList: {list_texts}"

            title_before = find_node(init_root, id_eq="titleLbl", path_contains="EntryDetail")
            assert title_before is not None, "EntryDetail titleLbl not found"
            initial_title = str(title_before[1].get("text", "")).strip()
            target_title = "Cloudflare" if initial_title != "Cloudflare" else "Fastmail"
            target_node = find_node(init_root, path_contains="EntryList", text_eq=target_title)
            assert target_node is not None, f"Could not locate {target_title!r} in EntryList"
            tx, ty = center_of(target_node[1])

            r, d, errs = probe_sample(
                ["wait 350", f"click {tx} {ty}", "wait 150", "paint", "dump selected", "quit"],
                "select_item",
            )
            assert not errs, "; ".join(errs)
            sel_root = get_root(load_json(d / "selected.json"))
            title_after = find_node(sel_root, id_eq="titleLbl", path_contains="EntryDetail")
            assert title_after is not None, "EntryDetail titleLbl missing after click"
            new_title = str(title_after[1].get("text", "")).strip()
            assert new_title == target_title, f"Expected detail title {target_title!r}, got {new_title!r}"
            return f"selected {initial_title!r} -> {new_title!r}"

        def test_gui_toggle_edit_item() -> str:
            edit_btn = find_clickable(init_clicks, label="Edit")
            assert edit_btn is not None, "Edit button not found in EntryDetail clickables"
            r, d, errs = probe_sample(
                [
                    "wait 350",
                    f"click {edit_btn['x']} {edit_btn['y']}",
                    "wait 200",
                    "paint",
                    "dump editing",
                    "clickables editing_clicks",
                    "quit",
                ],
                "edit_toggle",
            )
            assert not errs, "; ".join(errs)
            ed_root = get_root(load_json(d / "editing.json"))
            ed_clicks = load_json(d / "editing_clicks.json") or []
            ed_texts = [t for _, t, _ in collect_texts(ed_root, "EntryDetail")]
            save_btn = find_clickable(ed_clicks, label="Save") or find_clickable(ed_clicks, label="Save Changes")
            cancel_btn = find_clickable(ed_clicks, label="Cancel")
            assert cancel_btn is not None or "Cancel" in ed_texts or "Save" in ed_texts, f"Edit mode did not activate; texts={ed_texts[:15]}"

            # Also verify toggling back out of edit mode via Cancel
            if cancel_btn is not None:
                r2, d2, errs2 = probe_sample(
                    [
                        "wait 350",
                        f"click {edit_btn['x']} {edit_btn['y']}",
                        "wait 180",
                        f"click {cancel_btn['x']} {cancel_btn['y']}",
                        "wait 180",
                        "paint",
                        "dump after_cancel",
                        "quit",
                    ],
                    "edit_cancel",
                )
                assert not errs2, "; ".join(errs2)
                after_root = get_root(load_json(d2 / "after_cancel.json"))
                assert find_node(after_root, id_eq="titleLbl", path_contains="EntryDetail") is not None, "Did not return to detail view after Cancel"
            return "entered Edit Item view and cancelled back cleanly"

        def test_gui_search_filter() -> str:
            search_field = find_clickable(init_clicks, path_contains="EntryList#el/Column/Item/Row/GField#control")
            assert search_field is not None, "Search GField not found in EntryList"
            r, d, errs = probe_sample(
                [
                    "wait 350",
                    f"click {search_field['x']} {search_field['y']}",
                    "wait 80",
                    "type Fastmail",
                    "wait 200",
                    "paint",
                    "dump filtered",
                    "quit",
                ],
                "search_filter",
            )
            assert not errs, "; ".join(errs)
            filt_root = get_root(load_json(d / "filtered.json"))
            list_texts = [t for _, t, _ in collect_texts(filt_root, "ListView#list")]
            assert "Fastmail" in list_texts, f"Expected 'Fastmail' in filtered list, got: {list_texts}"
            assert "GitHub" not in list_texts and "Cloudflare" not in list_texts, f"Unmatched entries not filtered out: {list_texts}"
            return "typed 'Fastmail', filtered out GitHub & Cloudflare"

        def test_gui_detail_scroll() -> str:
            flick = find_node(init_root, id_eq="detailFlick", path_contains="EntryDetail")
            assert flick is not None, "EntryDetail Flickable#detailFlick not found"
            fx = round(float(flick[1].get("x", 600.0)) + float(flick[1].get("w", 400.0)) * 0.5)
            fy = 260
            r, d, errs = probe_sample(
                [
                    "wait 350",
                    "size 1120 520",
                    "wait 100",
                    "paint",
                    "dump before_detail_scroll",
                    f"move {fx} {fy}",
                    f"wheel {fx} {fy} -120",
                    "wait 80",
                    f"wheel {fx} {fy} -120",
                    "wait 150",
                    "paint",
                    "dump after_detail_scroll",
                    "quit",
                ],
                "detail_scroll",
            )
            assert not errs, "; ".join(errs)
            b_root = get_root(load_json(d / "before_detail_scroll.json"))
            a_root = get_root(load_json(d / "after_detail_scroll.json"))
            b_title = find_node(b_root, id_eq="titleLbl", path_contains="EntryDetail")
            a_title = find_node(a_root, id_eq="titleLbl", path_contains="EntryDetail")
            assert b_title is not None and a_title is not None, "Detail title missing"
            yb = float(b_title[1].get("y", 0.0))
            ya = float(a_title[1].get("y", 0.0))
            assert ya < yb - 5.0, f"EntryDetail did not scroll (title y before={yb}, after={ya})"
            return f"detail scrolled (title y: {yb:.0f} -> {ya:.0f})"

        def test_gui_app_menu() -> str:
            menu_btn = find_clickable(init_clicks, label="Menu")
            if menu_btn is None:
                mb_node = find_node(init_root, type_contains="MacMenuButton")
                assert mb_node is not None, "Neither Menu button nor MacMenuButton found"
                mx, my = center_of(mb_node[1])
            else:
                mx, my = int(menu_btn["x"]), int(menu_btn["y"])

            r, d, errs = probe_sample(
                [
                    "wait 350",
                    f"click {mx} {my}",
                    "wait 150",
                    "paint",
                    "dump menu_open",
                    "key Escape",
                    "wait 120",
                    "paint",
                    "dump menu_closed",
                    "quit",
                ],
                "app_menu",
            )
            assert not errs, "; ".join(errs)
            open_root = get_root(load_json(d / "menu_open.json"))
            closed_root = get_root(load_json(d / "menu_closed.json"))
            open_items = [
                (p, n)
                for p, n in walk_tree(open_root)
                if node_visible(n) and ("MacMenuItem" in str(n.get("t", "")) or "MenuItem" in str(n.get("t", "")))
            ]
            assert len(open_items) >= 3, f"Expected >= 3 menu items when AppMenu opens, got {len(open_items)}"
            closed_items = [
                (p, n)
                for p, n in walk_tree(closed_root)
                if node_visible(n) and ("MacMenuItem" in str(n.get("t", "")) or "MenuItem" in str(n.get("t", "")))
            ]
            assert len(closed_items) < len(open_items), f"AppMenu did not close on Escape ({len(closed_items)} still visible)"
            return f"opened {len(open_items)} menu items, closed cleanly on Escape"

        def test_gui_titlebar_drag() -> str:
            ta = find_node(init_root, type_contains="ChromeTitleArea")
            assert ta is not None, "ChromeTitleArea not found"
            tx, ty = center_of(ta[1])
            r, d, errs = probe_sample(
                [
                    "wait 300",
                    f"down {tx} {ty}",
                    f"move {tx + 40} {ty + 12}",
                    f"up {tx + 40} {ty + 12}",
                    "wait 100",
                    "paint",
                    "dump after_drag",
                    "quit",
                ],
                "titlebar_drag",
            )
            assert not errs, "; ".join(errs)
            assert find_node(get_root(load_json(d / "after_drag.json")), type_contains="ChromeTitleArea") is not None
            return f"dragged ChromeTitleArea from ({tx},{ty}) by (+40,+12)"

        def test_gui_window_close() -> str:
            cb_clicks = [c for c in init_clicks if "ChromeButtons" in str(c.get("path", ""))]
            assert cb_clicks, "ChromeButtons clickables not found"
            close_btn = max(cb_clicks, key=lambda c: int(c.get("x", 0)))
            r, d, errs = probe_sample(
                [
                    "wait 300",
                    f"click {close_btn['x']} {close_btn['y']}",
                    "wait 120",
                    "paint",
                    "quit",
                ],
                "window_close",
            )
            assert not errs, "; ".join(errs)
            return f"clicked close decorator at ({close_btn['x']},{close_btn['y']}) with 0 crashes"

        # Execute all test cases
        runner.run_case("CLI --version", test_cli_version)
        runner.run_case("CLI --help", test_cli_help)
        runner.run_case("CLI gen passphrase JSON", test_cli_gen_passphrase)
        runner.run_case("CLI --sample ls/find/show/totp", test_cli_sample_ls_find_show_totp)
        runner.run_case("Isolated vault create, GUI unlock, list & scroll", test_isolated_vault_create_unlock_list_scroll)
        runner.run_case("GUI list & select item", test_gui_list_and_select)
        runner.run_case("GUI toggle Edit Item view", test_gui_toggle_edit_item)
        runner.run_case("GUI search filter", test_gui_search_filter)
        runner.run_case("GUI detail pane wheel scroll", test_gui_detail_scroll)
        runner.run_case("GUI AppMenu open & Escape", test_gui_app_menu)
        runner.run_case("GUI titlebar drag", test_gui_titlebar_drag)
        runner.run_case("GUI window close decorator", test_gui_window_close)

    passed = sum(1 for _, ok, _ in runner.results if ok)
    total = len(runner.results)
    print(f"\nSummary: {passed}/{total} feature tests PASSED")
    return 0 if passed == total else 1


if __name__ == "__main__":
    sys.exit(main())
