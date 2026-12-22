#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Build guard: tile codes (data-ref="9.8" on a tile title, data-ref-page="9" on a page) keep
pointing at the same tile for a whole major version.

A user is told "type 9.8 in the search" in a forum post or a support answer, and the fleet runs
mixed versions: a code given to another tile would lead to the wrong setting without warning.

The rule
--------
  - a new tile takes the next free number of its page;
  - a tile moved within its page keeps its code;
  - a tile moved to another page gets a new code; its old code goes to MOVED in 81-tile-refs.js;
  - a removed tile's code goes to RETIRED in 81-tile-refs.js and is never given again;
  - only a new major version may renumber everything (--reset).

tools/tile_refs.json is the reference: every code ever given, with the translation key of its
title. What is checked, blocking:
  - a code or page number written twice in index.html;
  - a tile code whose page part is not the page it sits in;
  - a reference code gone from index.html without being in RETIRED or MOVED;
  - a RETIRED or MOVED code back in index.html, or a MOVED target that does not exist;
  - a code whose title key differs from the reference (the code was given to another tile);
  - a code missing from the reference.

    python3 tools/check_tile_refs.py           check
    python3 tools/check_tile_refs.py --add     check, then record new codes and renamed keys
    python3 tools/check_tile_refs.py --reset   rewrite the reference (new major version only)
"""

import json
import os
import re
import sys
from html.parser import HTMLParser

VOID = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"}


class _Refs(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.stack, self.pages, self.tiles, self.open = [], [], [], None

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if a.get("data-ref-page"):
            self.pages.append((a["data-ref-page"], a.get("id", "")))
        page = a.get("data-ref-page") or next((p for _, p in reversed(self.stack) if p), None)
        if self.open is not None and self.open["key"] is None:
            self.open["key"] = a.get("tr") or ("#" + a["id"] if a.get("id") else None)
        if a.get("data-ref"):
            self.open = {"code": a["data-ref"], "page": page, "key": None}
            self.tiles.append(self.open)
        if tag not in VOID:
            self.stack.append((tag, a.get("data-ref-page")))

    def handle_endtag(self, tag):
        for i in range(len(self.stack) - 1, -1, -1):
            if self.stack[i][0] == tag:
                del self.stack[i:]
                break


def _js_refs(root):
    src = open(os.path.join(root, "data-dev", "js", "81-tile-refs.js"), encoding="utf-8").read()
    retired = re.search(r"RETIRED:\s*\[([^\]]*)\]", src).group(1)
    moved = re.search(r"MOVED:\s*\{([^}]*)\}", src).group(1)
    return (set(re.findall(r"'([\d.]+)'", retired)),
            dict(re.findall(r"'([\d.]+)'\s*:\s*'([\d.]+)'", moved)))


def check(root, mode=None):
    p = _Refs()
    p.feed(open(os.path.join(root, "data-dev", "index.html"), encoding="utf-8").read())
    ref_path = os.path.join(root, "tools", "tile_refs.json")
    ref = json.load(open(ref_path, encoding="utf-8")) if os.path.exists(ref_path) else {"pages": {}, "tiles": {}}
    retired, moved = _js_refs(root)
    errors = []

    pages = {}
    for n, pid in p.pages:
        if n in pages:
            errors.append(f"page {n} written twice ({pages[n]}, {pid})")
        pages[n] = pid
    tiles = {}
    for t in p.tiles:
        c = t["code"]
        if c in tiles:
            errors.append(f"code {c} written twice")
        tiles[c] = t["key"]
        if not re.fullmatch(r"\d+\.\d+", c):
            errors.append(f"code {c}: expected <page>.<number>")
        elif c.split(".")[0] != t["page"]:
            errors.append(f"code {c} sits in page {t['page']}: a tile moved to another page takes a new code (old one in MOVED)")
        if not t["key"]:
            errors.append(f"code {c}: no tr key or id on the title's first element")

    if mode == "reset":
        json.dump({"pages": pages, "tiles": tiles}, open(ref_path, "w", encoding="utf-8"), indent=1, sort_keys=True)
        return errors, f"reference rewritten: {len(pages)} pages, {len(tiles)} tiles"

    for c in sorted(retired | set(moved)):
        if c in tiles:
            errors.append(f"code {c} is retired or moved: it can never be given again")
    for old, new in moved.items():
        if new not in tiles:
            errors.append(f"MOVED {old} -> {new}: code {new} does not exist")
    for c, key in ref["tiles"].items():
        if c not in tiles and c not in retired and c not in moved:
            errors.append(f"code {c} ({key}) disappeared: add it to RETIRED, or to MOVED with its new code")
    for n, pid in ref["pages"].items():
        if n not in pages:
            errors.append(f"page {n} ({pid}) disappeared")
        elif pages[n] != pid:
            errors.append(f"page {n} now marks {pages[n]}, the reference says {pid}")
    new = [c for c in tiles if c not in ref["tiles"]] + [n for n in pages if n not in ref["pages"]]
    changed = [c for c in tiles if c in ref["tiles"] and ref["tiles"][c] != tiles[c]]
    if mode == "add" and not errors:
        ref["tiles"].update({c: tiles[c] for c in tiles})
        ref["pages"].update(pages)
        json.dump(ref, open(ref_path, "w", encoding="utf-8"), indent=1, sort_keys=True)
        return errors, f"recorded: {', '.join(new + changed) or 'nothing new'}"
    for c in changed:
        errors.append(f"code {c}: title {tiles[c]}, reference {ref['tiles'][c]} -- a renamed key: --add; another tile: give it a new code")
    for c in new:
        errors.append(f"code {c} is new: record it with python3 tools/check_tile_refs.py --add")
    return errors, f"{len(tiles)} tile codes, {len(pages)} pages"


def report(errors, summary):
    if not errors:
        print(f"[tile-refs] OK -- {summary}")
        return 0
    print("\n" + "=" * 78)
    print("[tile-refs] BUILD STOPPED -- %d problem(s)" % len(errors))
    for e in errors:
        print("  - %s" % e)
    print("  The rule: header of tools/check_tile_refs.py.")
    print("=" * 78 + "\n")
    return 1


# --- PlatformIO entry point (pre:) ------------------------------------------------------------
try:
    from SCons.Script import Import  # noqa: F401

    Import("env")
    if report(*check(env.subst("$PROJECT_DIR"))):  # noqa: F821
        sys.exit(1)
except ImportError:
    if __name__ == "__main__":
        _mode = "add" if "--add" in sys.argv else "reset" if "--reset" in sys.argv else None
        sys.exit(report(*check(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), _mode)))
