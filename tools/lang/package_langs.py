#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Packages EVERY language file of locales/ as its own .json.gz, ready to be attached as a GitHub
release asset (see .github/workflows/build.yaml, job `littlefs`). Separate from
build_data_image.py, which only handles the build environment's factory language (compiled
into the application); this script handles ALL languages of the project, embedded or not.

Usage: python package_langs.py [output_dir]  (default: dist_langs/)
"""

import gzip
import json
import os
import sys

SRC_DIRS = ["locales"]
DEFAULT_OUT_DIR = "dist_langs"


def minify_json(text):
    data = json.loads(text)
    return json.dumps(data, separators=(",", ":"), ensure_ascii=False)


def package_all(out_dir):
    if os.path.exists(out_dir):
        for fname in os.listdir(out_dir):
            os.remove(os.path.join(out_dir, fname))
    os.makedirs(out_dir, exist_ok=True)

    seen = {}
    for src_dir in SRC_DIRS:
        if not os.path.isdir(src_dir):
            continue
        for fname in sorted(os.listdir(src_dir)):
            if not fname.endswith(".json"):
                continue
            # manifest.json is the language catalog, not a language file: it is used as plain
            # JSON and never packaged here.
            if fname == "manifest.json":
                continue
            code = fname[: -len(".json")]
            if code in seen:
                print(f"[package_langs] WARNING: code '{code}' found in both "
                      f"{seen[code]} and {src_dir}, the latter is ignored.")
                continue
            seen[code] = src_dir

            src_path = os.path.join(src_dir, fname)
            with open(src_path, "r", encoding="utf-8") as f:
                content = minify_json(f.read())

            gz_path = os.path.join(out_dir, f"{code}.json.gz")
            with gzip.open(gz_path, "wb", compresslevel=9) as gz:
                gz.write(content.encode("utf-8"))

            old_sz = os.path.getsize(src_path)
            new_sz = os.path.getsize(gz_path)
            pct = (old_sz - new_sz) / old_sz * 100 if old_sz > 0 else 0
            print(f"  {code:<6} ({src_dir}) {old_sz:>7} -> {new_sz:>7} B ({pct:>3.0f}%)")

    return sorted(seen.keys())


if __name__ == "__main__":
    out_dir = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_OUT_DIR
    print(f"[package_langs] Packaging languages -> {out_dir}/")
    codes = package_all(out_dir)
    print(f"[package_langs] {len(codes)} language(s) processed: {', '.join(codes)}")
