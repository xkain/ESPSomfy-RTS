#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Minify the assembled Pages site, on the deployment COPY -- never on online/.

Deliberately independent of build_data_image.py, which serves the firmware under its own
constraints (fit in LittleFS, be served by an ESP32 without a CDN). Coupling the two chains would
make each one break the other.

The CDN's gzip does not remove comments, and they are visible in the browser's inspector.

HTML is handled here; CSS and JS by esbuild when given (--esbuild): the workflow already installs
it to bundle flash.js, and it also renames local variables.

Usage:
    minify_site.py <dir> [--esbuild <path>]
"""

import argparse
import glob
import os
import re
import subprocess
import sys

# Content that must not be touched: whitespace is significant (<pre>, <textarea>) or the syntax is
# not HTML (<script>, <style>).
UNTOUCHABLE = re.compile(r"(?is)<(pre|textarea|script|style)\b.*?</\1\s*>")

# A tag, allowing for attribute values that contain a '>'.
TAG = re.compile(r"""<(?:"[^"]*"|'[^']*'|[^'">])*>""")

COMMENT = re.compile(r"<!--.*?-->", re.S)


def minify_html(text):
    """Strip comments and indentation without ever gluing two words together.

    Any whitespace run containing a newline becomes ONE space, not nothing: between two inline
    elements that newline IS a space for the browser. Only TEXT is touched: attributes inside
    tags, SVG paths included, stay intact.
    """
    vault = []

    def stash(m):
        vault.append(m.group(0))
        return "\x00%d\x00" % (len(vault) - 1)

    text = UNTOUCHABLE.sub(stash, text)
    text = COMMENT.sub("", text)

    parts = []
    position = 0
    for m in TAG.finditer(text):
        parts.append(re.sub(r"\s*\n\s*", " ", text[position:m.start()]))
        parts.append(m.group(0))
        position = m.end()
    parts.append(re.sub(r"\s*\n\s*", " ", text[position:]))
    text = "".join(parts)

    text = text.strip()
    return re.sub(r"\x00(\d+)\x00", lambda m: vault[int(m.group(1))], text)


def esbuild(exe, fname):
    """Minify a .css or .js file in place. Return True if esbuild succeeded."""
    args = [exe, fname, "--minify", "--outfile=" + fname, "--allow-overwrite"]
    if fname.endswith(".js"):
        # Modules keep their import/export: installer.js imports the flash.js bundle.
        args.append("--format=esm")
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode != 0:
        print("::warning::esbuild failed on %s: %s" % (fname, r.stderr.strip()[:200]))
        return False
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("directory")
    ap.add_argument("--esbuild", default="", help="path to the esbuild executable (css and js)")
    args = ap.parse_args()

    total_before = total_after = 0
    for fname in sorted(glob.glob(os.path.join(args.directory, "**", "*"), recursive=True)):
        ext = os.path.splitext(fname)[1].lower()
        if not os.path.isfile(fname) or ext not in (".html", ".css", ".js"):
            continue
        # The flash.js bundle is already minified by its own build.
        if os.path.basename(os.path.dirname(fname)) == "vendor":
            continue

        before = os.path.getsize(fname)
        if ext == ".html":
            with open(fname, encoding="utf-8") as f:
                text = f.read()
            with open(fname, "w", encoding="utf-8") as f:
                f.write(minify_html(text))
        elif args.esbuild:
            if not esbuild(args.esbuild, fname):
                continue
        else:
            continue
        after = os.path.getsize(fname)
        total_before += before
        total_after += after
        print("  %-34s %7d -> %7d B  (-%.0f%%)"
              % (os.path.relpath(fname, args.directory), before, after,
                 100 * (1 - after / before) if before else 0))

    if total_before:
        print("\n  total %d -> %d B  (-%.1f%%)"
              % (total_before, total_after, 100 * (1 - total_after / total_before)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
