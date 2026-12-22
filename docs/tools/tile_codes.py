# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Write the tile code tables of v3/search.md, French and English, from the firmware UI.

The tables sit between two markers of each page and are never edited by hand: codes and titles
come from data-dev/index.html (data-ref, data-ref-page, tr key of the title), labels from
locales/fr.json and locales/en.json, retired and moved codes from 81-tile-refs.js.

    python3 tools/tile_codes.py           rewrite the tables
    python3 tools/tile_codes.py --check   fail when a table is out of date
"""

from __future__ import annotations

import json
import re
import sys
from html.parser import HTMLParser
from pathlib import Path

DOCS = Path(__file__).resolve().parent.parent
ROOT = DOCS.parent
PAGE = "v3/search.md"
START, END = "<!-- tile-codes:start -->", "<!-- tile-codes:end -->"
VOID = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"}

# Pages without an entry of their own in the sidebar: the search names them by these keys.
OBJ_LABELS = {"divSomfyMotors": "SUBTAB_DEVICES", "divSomfyGroups": "SUBTAB_GROUPS", "divSomfyScenes": "SUBTAB_SCENES"}

TXT = {
    "fr": {
        "head": "| Code | Tuile | Onglet |",
        "none": "Pas de tuile numérotée sur cette page.",
        "see": "Voir la page [{label}]({doc}).",
        "obj": "Ces tuiles appartiennent à un élément précis : après le code, la recherche demande lequel.",
        "retired": "Codes retirés", "retired_t": "Ces codes ne désignent plus rien ; la recherche le signale.",
        "moved": "Codes déplacés", "moved_t": "Ces tuiles ont changé de page ; l'ancien code mène toujours à la nouvelle.",
        "moved_head": "| Ancien code | Nouveau code |",
    },
    "en": {
        "head": "| Code | Tile | Tab |",
        "none": "No numbered tile on this page.",
        "see": "See the [{label}]({doc}) page.",
        "obj": "These tiles belong to a given item: after the code, the search asks which one.",
        "retired": "Retired codes", "retired_t": "These codes no longer point anywhere; the search says so.",
        "moved": "Moved codes", "moved_t": "These tiles moved to another page; the old code still leads to the new one.",
        "moved_head": "| Old code | New code |",
    },
}


class _Ui(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.stack = []  # (tag, page id, panel data-tab)
        self.pages, self.tiles, self.tabs, self.nav = {}, [], {}, {}
        self.open = None
        self.nav_open = None

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        cls = (a.get("class") or "").split()
        page = a.get("id") if a.get("data-ref-page") else None
        if page:
            self.pages[page] = a["data-ref-page"]
        cur_page = page or next((p for _, p, _ in reversed(self.stack) if p), None)
        panel = None if "gen-tab" in cls else a.get("data-tab")
        cur_panel = panel if panel is not None else next((t for _, _, t in reversed(self.stack) if t is not None), None)

        if "gen-tab" in cls and cur_page:
            self.tabs.setdefault(cur_page, []).append((a["data-tab"], a.get("data-slug"), a.get("tr")))
        if tag == "a" and a.get("data-grpid") and any(c in cls for c in ("nav-dash", "sub-nav-item")):
            self.nav_open = a["data-grpid"]
        elif self.nav_open and a.get("tr") and tag in ("b", "span"):
            self.nav.setdefault(self.nav_open, a["tr"])
            self.nav_open = None
        if self.open is not None and self.open["key"] is None:
            self.open["key"] = a.get("tr") or ("#" + a["id"] if a.get("id") else None)
        if a.get("data-ref"):
            self.open = {"code": a["data-ref"], "page": cur_page, "panel": cur_panel, "key": None}
            self.tiles.append(self.open)
        if tag not in VOID:
            self.stack.append((tag, page, panel))

    def handle_endtag(self, tag):
        if tag == "a":
            self.nav_open = None
        for i in range(len(self.stack) - 1, -1, -1):
            if self.stack[i][0] == tag:
                del self.stack[i:]
                break


def _num(code: str) -> tuple[int, ...]:
    return tuple(int(x) for x in code.split("."))


def _anchors(md: Path) -> set[str]:
    return set(re.findall(r"\{\s*#([\w-]+)", md.read_text(encoding="utf-8"))) if md.exists() else set()


def _doc_page(target: str) -> str | None:
    """DOC_PAGES target ('home/devices/edit/') → path under v3/, if the French page exists."""
    t = target.rstrip("/")
    for rel in (f"{t}/index.md", f"{t}.md") if t else ("index.md",):
        if (DOCS / "content" / "v3" / rel).exists():
            return rel
    return None


def tables(lang: str) -> str:
    ui = _Ui()
    ui.feed((ROOT / "data-dev" / "index.html").read_text(encoding="utf-8"))
    ref = json.loads((ROOT / "tools" / "tile_refs.json").read_text(encoding="utf-8"))
    loc = json.loads((ROOT / "locales" / f"{lang}.json").read_text(encoding="utf-8"))
    js = (ROOT / "data-dev" / "js" / "81-tile-refs.js").read_text(encoding="utf-8")
    retired = re.findall(r"'([\d.]+)'", re.search(r"RETIRED:\s*\[([^\]]*)\]", js).group(1))
    moved = re.findall(r"'([\d.]+)'\s*:\s*'([\d.]+)'", re.search(r"MOVED:\s*\{([^}]*)\}", js).group(1))
    shell = (ROOT / "data-dev" / "js" / "20-shell.js").read_text(encoding="utf-8")
    doc_pages = dict(re.findall(r"(div\w+):\s*'([^']*)'", re.search(r"DOC_PAGES = \{(.*?)\};", shell, re.S).group(1)))
    content = DOCS / ("content" if lang == "fr" else "content-en")
    T = TXT[lang]

    def tr(key: str) -> str:
        if key.startswith("#"):  # the setup title is filled at run time; the search shows this one
            key = "SETUP_RESUME_TITLE"
        if key not in loc:
            sys.exit(f"[tile-codes] {lang}.json has no key {key}")
        return re.sub(r"<[^>]+>", "", loc[key]).replace("|", "\\|")

    out = []
    for pid, n in sorted(ui.pages.items(), key=lambda p: int(p[1])):
        if ref["pages"].get(n) != pid:
            sys.exit(f"[tile-codes] page {n} is {pid} in index.html, {ref['pages'].get(n)} in tile_refs.json:"
                     " run tools/check_tile_refs.py")
        label = tr(ui.nav.get(pid) or OBJ_LABELS[pid])
        doc = _doc_page(doc_pages.get(pid, ""))
        out.append(f"### {n} · {label} {{ #page-{n} }}\n")
        if doc:
            out.append(T["see"].format(label=label, doc=doc) + "\n")
        tiles = sorted((t for t in ui.tiles if t["page"] == pid), key=lambda t: _num(t["code"]))
        if not tiles:
            out.append(T["none"] + "\n")
            continue
        if pid in OBJ_LABELS:
            out.append(T["obj"] + "\n")
        tabs = ui.tabs.get(pid, [])
        # An English page not yet written is served in French, anchors included.
        anchors = _anchors(next((p for p in (content / "v3" / doc, DOCS / "content" / "v3" / doc) if p.exists()))) if doc else set()
        out.append(T["head"] + "\n|---|---|---|")
        for t in tiles:
            if ref["tiles"].get(t["code"]) != t["key"]:
                sys.exit(f"[tile-codes] code {t['code']} differs from tile_refs.json: run tools/check_tile_refs.py")
            tab = next((x for x in tabs if x[0] == t["panel"]), None) if len(tabs) > 1 else None
            if tab is None:
                cell = "—"
            elif tab[1] in anchors:
                cell = f"[{tr(tab[2])}]({doc}#{tab[1]})"
            else:
                cell = tr(tab[2])
            out.append(f"| `{t['code']}` | {tr(t['key'])} | {cell} |")
        out.append("")
    if moved:
        out.append(f"### {T['moved']} {{ #moved }}\n\n{T['moved_t']}\n\n{T['moved_head']}\n|---|---|")
        out += [f"| `{a}` | [`{b}`](#page-{b.split('.')[0]}) |" for a, b in sorted(moved, key=lambda m: _num(m[0]))]
        out.append("")
    if retired:
        out.append(f"### {T['retired']} {{ #retired }}\n\n{T['retired_t']}\n")
        out.append(", ".join(f"`{c}`" for c in sorted(retired, key=_num)) + "\n")
    return "\n".join(out).rstrip() + "\n"


def main() -> int:
    check = "--check" in sys.argv
    stale = []
    for lang in ("fr", "en"):
        md = DOCS / ("content" if lang == "fr" else "content-en") / PAGE
        text = md.read_text(encoding="utf-8")
        m = re.search(re.escape(START) + r"\n.*?" + re.escape(END), text, re.S)
        if not m:
            sys.exit(f"[tile-codes] {md.relative_to(DOCS)}: markers {START} / {END} missing")
        new = text[: m.start()] + f"{START}\n\n{tables(lang)}\n{END}" + text[m.end():]
        if new != text:
            stale.append(str(md.relative_to(DOCS)))
            if not check:
                md.write_text(new, encoding="utf-8")
    if check and stale:
        print(f"[tile-codes] out of date: {', '.join(stale)} -- run python3 tools/tile_codes.py")
        return 1
    print(f"[tile-codes] {'rewritten: ' + ', '.join(stale) if stale and not check else 'OK'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
