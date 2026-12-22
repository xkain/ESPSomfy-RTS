#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Cache-busting of the static pages in online/ (GitHub Pages site).

Rewrites the ?v=... of every css/js link in online/*.html and online/*/index.html with a hash of
the CONTENT of the target asset:
  - the version only changes when the file really changes (an unrelated commit does not break
    visitors' cache);
  - each asset has its own version, so editing the CSS does not invalidate the JS cache.

Unlike build_data_image.py there is no source/destination pair: online/ is itself the published
deliverable, so the hash is written in place. The script is idempotent.

Also checks that every dictionary in online/lang/ exposes exactly the same set of keys: a key
missing from one language shows up as a missing label in production, with no visible error.

Usage:
    python3 version_docs.py           # rewrite if needed
    python3 version_docs.py --check   # change nothing, exit with an error if out of sync

Run by .github/workflows/pages.yml before the site is assembled.
"""

import hashlib
import json
import os
import re
import sys

DOCS_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "online")
LANG_DIR = os.path.join(DOCS_DIR, "lang")
HASH_LEN = 8

# href="..." or src="..." pointing to a local .css/.js, with or without an existing ?v=.
# Absolute URLs (http://, //cdn...) are skipped: their content is not ours.
ASSET_RE = re.compile(
    r'(?P<attr>\b(?:href|src)=")(?P<path>(?!https?:)(?!//)[^"?#]+\.(?:css|js))(?:\?[^"#]*)?(?P<frag>#[^"]*)?"'
)


def short_hash(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()[:HASH_LEN]


def process_html(html_path, check_only=False):
    """Return (changed, [(asset, version), ...])."""
    with open(html_path, "r", encoding="utf-8") as f:
        original = f.read()

    seen = []

    def repl(m):
        rel = m.group("path")
        asset = os.path.normpath(os.path.join(os.path.dirname(html_path), rel))
        if not os.path.isfile(asset):
            # Broken link or asset generated elsewhere: leave it as is rather than invent a version.
            print(f"  [!] {os.path.basename(html_path)}: asset not found, skipped -> {rel}")
            return m.group(0)
        version = short_hash(asset)
        seen.append((rel, version))
        return f'{m.group("attr")}{rel}?v={version}{m.group("frag") or ""}"'

    updated = ASSET_RE.sub(repl, original)
    changed = updated != original
    if changed and not check_only:
        with open(html_path, "w", encoding="utf-8") as f:
            f.write(updated)
    return changed, seen


def check_lang_files():
    """All languages must expose the same set of keys. Return the list of problems."""
    if not os.path.isdir(LANG_DIR):
        return []
    files = sorted(f for f in os.listdir(LANG_DIR) if f.endswith(".json"))
    if not files:
        return []

    keysets, problems = {}, []
    for name in files:
        try:
            with open(os.path.join(LANG_DIR, name), "r", encoding="utf-8") as f:
                keysets[name] = set(json.load(f).keys())
        except (json.JSONDecodeError, OSError) as e:
            problems.append(f"{name}: unreadable ({e})")

    if len(keysets) > 1:
        # Reference = union of all keys: report what each file is missing.
        union = set().union(*keysets.values())
        for name, keys in sorted(keysets.items()):
            missing = union - keys
            if missing:
                problems.append(f"{name}: {len(missing)} missing key(s) -> "
                                + ", ".join(sorted(missing)[:5])
                                + (" ..." if len(missing) > 5 else ""))
    if keysets and not problems:
        print(f"  languages: {len(keysets)} file(s), "
              f"{len(next(iter(keysets.values())))} keys, identical everywhere")
    return problems


def main(argv):
    check_only = "--check" in argv

    if not os.path.isdir(DOCS_DIR):
        print("[online] no online/ folder, nothing to do")
        return 0

    print("[online] Cache-busting the static pages")
    pages = sorted(
        [f for f in os.listdir(DOCS_DIR) if f.endswith(".html")]
        + [os.path.join(d, "index.html") for d in os.listdir(DOCS_DIR)
           if os.path.isfile(os.path.join(DOCS_DIR, d, "index.html"))]
    )
    dirty = []
    for name in pages:
        path = os.path.join(DOCS_DIR, name)
        changed, assets = process_html(path, check_only)
        detail = ", ".join(f"{a}?v={v}" for a, v in assets) or "no local asset"
        print(f"  {name:<26} {'UPDATED' if changed else 'up to date':<11} {detail}")
        if changed:
            dirty.append(name)

    problems = check_lang_files()
    for p in problems:
        print(f"  [!] {p}")

    if problems:
        # Blocking: a missing key goes unnoticed in production (empty or English label).
        print("[online] FAILED: language dictionaries out of sync")
        return 1
    if check_only and dirty:
        print(f"[online] FAILED: {len(dirty)} page(s) to regenerate -> run `python3 version_docs.py`")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
