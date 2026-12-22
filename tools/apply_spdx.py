#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Add the SPDX header (license and copyright) to project files that lack one.

    python3 tools/apply_spdx.py            list the files without a header, write nothing
    python3 tools/apply_spdx.py --apply    write the headers

Run by hand after adding files: the build does not call it. Tracked and new (not ignored) files
are scanned; a file with SPDX-License-Identifier in its first 15 lines is left alone.

Copyright written:
  - src/: Robert Strouse + xkain, except the files of XKAIN_ONLY_IN_SRC: xkain only;
  - elsewhere: xkain only.

Files that cannot carry a comment (JSON, images, build output, templates) are covered by
REUSE.toml. Skipped files that REUSE.toml does not cover are reported.
"""
import fnmatch
import os
import subprocess
import sys
import tomllib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DRY = "--apply" not in sys.argv

LIC = "AGPL-3.0-or-later"
TERMS = "Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS"
RSTROUSE = "SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>"
XKAIN = "SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>"

XKAIN_ONLY_IN_SRC = {
    "DiagConn.cpp", "DiagConn.h", "idf_component.yml", "Recovery.cpp", "Recovery.h",
    "Schedule.cpp", "Schedule.h", "StatusLed.cpp", "StatusLed.h",
    "SunCalc.cpp", "SunCalc.h", "WebRemotes.cpp", "WebRemotes.h",
}

LINE = {".cpp": "//", ".h": "//", ".ino": "//", ".js": "//",
        ".py": "#", ".yaml": "#", ".yml": "#", ".csv": "#", ".ini": ";"}
BLOCK = {".css": ("/*", " *", " */"), ".html": ("<!--", "    ", "-->")}
HANDLED = LINE.keys() | BLOCK.keys()

# docs/overrides/: Jinja templates whose first line must stay {% extends %}.
SKIP_PREFIX = ("data/", ".vscode/", "locales/", "online/lang/", "docs/overrides/",
               "tools/esp-flash-bundle/", ".github/ISSUE_TEMPLATE/")


def tracked():
    out = subprocess.run(["git", "-C", ROOT, "ls-files", "--cached", "--others",
                          "--exclude-standard"], capture_output=True, text=True, check=True)
    return [p for p in out.stdout.splitlines() if p]


def reuse_patterns():
    with open(os.path.join(ROOT, "REUSE.toml"), "rb") as f:
        data = tomllib.load(f)
    pats = []
    for a in data.get("annotations", []):
        path = a.get("path", [])
        pats += [path] if isinstance(path, str) else path
    return pats


def lines_for(rel):
    body = [f"SPDX-License-Identifier: {LIC}"]
    if rel.startswith("src/") and os.path.basename(rel) not in XKAIN_ONLY_IN_SRC:
        body.append(RSTROUSE)
    body.append(XKAIN)
    body.append(TERMS)
    return body


def render(ext, body):
    if ext in LINE:
        prefix = LINE[ext]
        return "".join(f"{prefix} {b}\n" for b in body)
    open_, mid, close = BLOCK[ext]
    text = f"{open_} {body[0]}\n"
    for b in body[1:]:
        text += f"{mid} {b}\n"
    return text + f"{close}\n" if ext == ".css" else text.rstrip("\n") + f" {close}\n"


def insert_at(ext, text):
    """Insertion point: after the shebang, after <!DOCTYPE> (a comment before it switches some
    browsers to quirks mode) and after a BOM."""
    bom = 1 if text.startswith("\ufeff") else 0
    if ext == ".py" and text.startswith("#!"):
        return text.index("\n") + 1
    if ext == ".html":
        rest = text[bom:]
        pad = len(rest) - len(rest.lstrip())
        if rest.lower().lstrip().startswith("<!doctype"):
            return text.index("\n", bom + pad) + 1
    return bom


def main():
    done, untouched, uncovered = [], [], []
    reuse = reuse_patterns()
    for rel in tracked():
        ext = os.path.splitext(rel)[1].lower()
        if rel.startswith(SKIP_PREFIX):
            if ext in HANDLED and not any(fnmatch.fnmatchcase(rel, p) for p in reuse):
                uncovered.append(rel)
            continue
        if ext not in HANDLED:
            continue
        path = os.path.join(ROOT, rel)
        with open(path, "r", encoding="utf-8") as f:
            text = f.read()
        if "SPDX-License-Identifier" in "\n".join(text.splitlines()[:15]):
            untouched.append(rel)
            continue
        pos = insert_at(ext, text)
        if not DRY:
            with open(path, "w", encoding="utf-8") as f:
                f.write(text[:pos] + render(ext, lines_for(rel)) + text[pos:])
        done.append(rel)

    dual = [r for r in done if r.startswith("src/")
            and os.path.basename(r) not in XKAIN_ONLY_IN_SRC]
    verb = "to add" if DRY else "added"
    print("[spdx] %d header(s) %s (%d dual copyright, %d xkain only), %d already present"
          % (len(done), verb, len(dual), len(done) - len(dual), len(untouched)))
    for rel in sorted(done):
        print("  %s" % rel)
    for rel in sorted(uncovered):
        print("  skipped, not in REUSE.toml: %s" % rel)
    if done and DRY:
        print("[spdx] run again with --apply to write them")


if __name__ == "__main__":
    main()
