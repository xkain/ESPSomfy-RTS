#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Compares the other locales/*.json with locales/fr.json, the reference, and rewrites them to match.
Any key creation, rename or removal follows the i18n-locales skill; the other languages are only
resynced on explicit request, never in the background.

fr.json is split into logical blocks, each opened by an "INDEX_..." separator key (a page, then
its modals/overlays); inside a block, keys follow their order in the UI. apply MUST keep that
order exactly. It uses a raw-text parser (parse_locale_file) because only that keeps the order and
blank lines, and it stays correct if an INDEX_ key is duplicated, where json.load() would silently
drop the first one. status and renames use json.load(): they only compare SETS of keys.

Commands:
  status                Compares the CURRENT fr.json with every other language: missing keys
                         (to translate, shown with their French text) and orphan keys (absent
                         from fr.json, to remove or check).
  renames [--since REF]  Diffs fr.json between REF (default: HEAD, i.e. UNCOMMITTED changes) and
                         the current file to spot likely renames: a removed key and an added key
                         with EXACTLY the same French value are most likely a rename, whose
                         existing translation should be kept under the new name. Also lists keys
                         really added/removed (unpaired) and keys whose French text changed
                         without a rename. Run it BEFORE apply when fr.json was reorganized:
                         otherwise a renamed key shows up as "new" (translation lost) plus
                         "orphan" (old translation moved to the end of the file).
  apply [--write] [--langs en de ...]
                         Rewrites the other locales to follow exactly the key order and the number of
                         blank lines of fr.json (one key per line; "INDEX_..." separators not
                         indented, block keys indented by 4 spaces, as in fr.json). For each key
                         of fr.json: reuses the target's existing translation wherever it sits in
                         the file, otherwise inserts the French text as a placeholder (never an
                         invented translation). Target keys absent from fr.json (orphans) are
                         kept, never silently deleted, and moved to an "INDEX_UNSORTED" block at
                         the end of the file, to sort by hand. WITHOUT --write: preview only, no
                         file changed (the default).

Examples:
  python locale_sync.py status
  python locale_sync.py renames
  python locale_sync.py renames --since HEAD~3
  python locale_sync.py apply                    # preview, touches nothing
  python locale_sync.py apply --write             # actually rewrites the other locales
  python locale_sync.py apply --write --langs de  # one language at a time
"""
import argparse
import json
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LOCALES_DIR = ROOT / "locales"
SOURCE_LANG = "fr"
TARGET_LANGS = ["en", "de", "es", "it", "nl", "pl", "pt", "cs", "da", "hu", "sv", "tr", "uk"]

# "KEY": "value"[,] -- one entry per physical line. Key and value are captured RAW (JSON escapes
# unresolved) and decoded with json.loads below.
ENTRY_RE = re.compile(r'^\s*"((?:[^"\\]|\\.)+)"\s*:\s*"((?:[^"\\]|\\.)*)"\s*,?\s*$')


def parse_locale_file(path):
    """Sequential raw-text parse (NOT json.load, see the file header). Returns the ORDERED list of
    entries {key, value, blank_before}, blank_before being the number of blank lines right before
    the entry. Duplicates and the blank-line block layout are kept."""
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    entries = []
    blank_run = 0
    for i, line in enumerate(lines):
        stripped = line.strip()
        if stripped in ("{", "}", ""):
            if stripped == "":
                blank_run += 1
            continue
        m = ENTRY_RE.match(line)
        if not m:
            raise ValueError(f"{path.name}:{i + 1}: unexpected line format (not {{, }}, blank, "
                              f"or \"key\": \"value\"): {line!r}")
        key = json.loads('"' + m.group(1) + '"')
        value = json.loads('"' + m.group(2) + '"')
        entries.append({"key": key, "value": value, "blank_before": blank_run})
        blank_run = 0
    return entries


def write_locale_file(path, entries):
    """Rewrites a language file from a list of entries {key, value, blank_before}, in the style of
    fr.json: one entry per line, "INDEX_..." separators not indented, block keys indented by
    4 spaces, non-ASCII characters written as-is, a comma after every entry but the last, one
    final newline."""
    out = ["{"]
    n = len(entries)
    for idx, e in enumerate(entries):
        out.extend([""] * e["blank_before"])
        comma = "," if idx < n - 1 else ""
        key_json = json.dumps(e["key"], ensure_ascii=False)
        val_json = json.dumps(e["value"], ensure_ascii=False)
        indent = "" if e["key"].startswith("INDEX_") else "    "
        out.append(f'{indent}{key_json}: {val_json}{comma}')
    out.append("}")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")


def load_json_file(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)  # dicts keep insertion order, i.e. the file order


def load_json_at_ref(ref, relpath):
    """Reads a JSON file as it was at a given commit (git show), without touching the working
    tree or the git index."""
    out = subprocess.run(
        ["git", "show", f"{ref}:{relpath}"],
        cwd=ROOT, capture_output=True, text=True, check=True,
    )
    return json.loads(out.stdout)


def cmd_status(args):
    fr_path = LOCALES_DIR / f"{SOURCE_LANG}.json"
    fr = load_json_file(fr_path)
    fr_keys = list(fr.keys())
    fr_keys_set = set(fr_keys)

    any_issue = False
    for lang in TARGET_LANGS:
        path = LOCALES_DIR / f"{lang}.json"
        print(f"=== {lang}.json ===")
        if not path.exists():
            print("  FILE MISSING")
            any_issue = True
            print()
            continue
        target = load_json_file(path)
        target_keys_set = set(target.keys())

        missing = [k for k in fr_keys if k not in target_keys_set]
        orphans = [k for k in target.keys() if k not in fr_keys_set]

        if not missing and not orphans:
            print("  OK -- nothing to do.")
        if missing:
            any_issue = True
            print(f"  {len(missing)} missing key(s) (to translate from French):")
            for k in missing:
                print(f"    + {k} = {json.dumps(fr[k], ensure_ascii=False)}")
        if orphans:
            any_issue = True
            print(f"  {len(orphans)} orphan key(s) (absent from fr.json, to remove or check):")
            for k in orphans:
                print(f"    - {k} = {json.dumps(target[k], ensure_ascii=False)}")
        print()

    if not any_issue:
        print("Everything is in sync.")
    return 0


def cmd_renames(args):
    relpath = f"locales/{SOURCE_LANG}.json"
    fr_path = LOCALES_DIR / f"{SOURCE_LANG}.json"
    try:
        old_fr = load_json_at_ref(args.since, relpath)
    except subprocess.CalledProcessError:
        print(f"Cannot read {relpath} at ref '{args.since}' "
              f"(invalid ref, or file missing at that commit?).", file=sys.stderr)
        return 1
    new_fr = load_json_file(fr_path)

    old_keys = set(old_fr.keys())
    new_keys = set(new_fr.keys())

    added = new_keys - old_keys
    removed = old_keys - new_keys
    common = old_keys & new_keys
    modified = [k for k in common if old_fr[k] != new_fr[k]]

    # A (removed, added) pair with EXACTLY the same French value is taken as a rename. Values
    # shorter than 3 characters ("OK") are too generic, and only unambiguous pairs (one removed
    # key <-> one added key for that value) count; the rest stays plain additions/removals.
    removed_by_value = {}
    for k in removed:
        removed_by_value.setdefault(old_fr[k], []).append(k)

    renames = []
    remaining_added = set(added)
    remaining_removed = set(removed)
    for k in sorted(added):
        val = new_fr[k]
        if not isinstance(val, str) or len(val.strip()) < 3:
            continue
        candidates = [c for c in removed_by_value.get(val, []) if c in remaining_removed]
        if len(candidates) == 1:
            old_key = candidates[0]
            renames.append((old_key, k, val))
            remaining_added.discard(k)
            remaining_removed.discard(old_key)

    print(f"Comparing fr.json: {args.since} -> disk\n")

    if renames:
        print(f"{len(renames)} likely rename(s) (same French text, different key):")
        for old_key, new_key, val in renames:
            print(f"  {old_key}  ->  {new_key}   (= {json.dumps(val, ensure_ascii=False)})")
        print("  For each one: rename the key in the other locales and keep the existing translation.\n")
    else:
        print("No likely rename found.\n")

    genuinely_added = sorted(remaining_added)
    if genuinely_added:
        print(f"{len(genuinely_added)} really new key(s) (to translate):")
        for k in genuinely_added:
            print(f"  + {k} = {json.dumps(new_fr[k], ensure_ascii=False)}")
        print()

    genuinely_removed = sorted(remaining_removed)
    if genuinely_removed:
        print(f"{len(genuinely_removed)} really removed key(s) (to remove from the other locales):")
        for k in genuinely_removed:
            print(f"  - {k}")
        print()

    if modified:
        print(f"{len(modified)} key(s) whose French text changed (same key name -- existing "
              f"translation may be outdated, to review):")
        for k in sorted(modified):
            print(f"  ~ {k}")
            print(f"      before: {json.dumps(old_fr[k], ensure_ascii=False)}")
            print(f"      after : {json.dumps(new_fr[k], ensure_ascii=False)}")
        print()

    if not renames and not genuinely_added and not genuinely_removed and not modified:
        print("fr.json is identical to this ref -- nothing to do.")

    return 0


def cmd_apply(args):
    fr_path = LOCALES_DIR / f"{SOURCE_LANG}.json"
    fr_entries = parse_locale_file(fr_path)

    # A repeated "INDEX_..." separator is tolerated; any OTHER duplicate key in fr.json would break
    # the key -> translation mapping below, so stop rather than guess which occurrence is right.
    key_counts = Counter(e["key"] for e in fr_entries)
    bad_dups = {k: c for k, c in key_counts.items() if c > 1 and not k.startswith("INDEX_")}
    if bad_dups:
        print("ERROR: duplicate key(s) in fr.json outside the INDEX_ separators -- "
              "fix them before going on:", file=sys.stderr)
        for k, c in sorted(bad_dups.items()):
            print(f"  {k} ({c} occurrences)", file=sys.stderr)
        return 1

    targets = args.langs if args.langs else TARGET_LANGS
    any_written = False

    for lang in targets:
        path = LOCALES_DIR / f"{lang}.json"
        print(f"=== {lang}.json ===")
        if not path.exists():
            print("  FILE MISSING, skipped.\n")
            continue
        target_entries = parse_locale_file(path)

        # key -> value of the target, in its CURRENT order, which keeps the orphans' relative order.
        # INDEX_ separators are left out: their value is never translated and is always copied
        # from fr.json.
        target_map, target_order = {}, []
        for e in target_entries:
            if e["key"].startswith("INDEX_") or e["key"] in target_map:
                continue
            target_map[e["key"]] = e["value"]
            target_order.append(e["key"])

        used_keys, new_entries, untranslated = set(), [], []
        for e in fr_entries:
            key = e["key"]
            if key.startswith("INDEX_"):
                new_entries.append({"key": key, "value": e["value"], "blank_before": e["blank_before"]})
                continue
            if key in target_map:
                new_entries.append({"key": key, "value": target_map[key], "blank_before": e["blank_before"]})
                used_keys.add(key)
            else:
                # No translation yet: the French text is a placeholder, listed below for follow-up.
                new_entries.append({"key": key, "value": e["value"], "blank_before": e["blank_before"]})
                untranslated.append(key)

        orphans = [k for k in target_order if k not in used_keys]
        if orphans:
            new_entries.append({
                "key": "INDEX_UNSORTED",
                "value": "UNSORTED KEYS (missing from fr.json -- sort by hand)",
                "blank_before": 1,
            })
            for k in orphans:
                new_entries.append({"key": k, "value": target_map[k], "blank_before": 0})

        print(f"  {len(fr_entries)} entries aligned on the structure of fr.json.")
        if untranslated:
            print(f"  {len(untranslated)} key(s) without translation (French text inserted as placeholder):")
            for k in untranslated:
                print(f"    ? {k}")
        if orphans:
            print(f"  {len(orphans)} orphan key(s) moved to the INDEX_UNSORTED block at the end of the file:")
            for k in orphans:
                print(f"    ! {k}")
        if not untranslated and not orphans:
            print("  Nothing to report, structural realignment only.")

        if args.write:
            write_locale_file(path, new_entries)
            any_written = True
            print(f"  -> {path.name} rewritten.")
        else:
            print("  (preview only -- run again with --write to actually rewrite this file)")
        print()

    if not args.write and targets:
        print("No file changed (preview mode). Add --write to apply.")
    return 0


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    sub = parser.add_subparsers(dest="command", required=True)

    p_status = sub.add_parser("status", help="Compares the current fr.json with the other languages.")
    p_status.set_defaults(func=cmd_status)

    p_renames = sub.add_parser("renames", help="Finds likely renames since REF.")
    p_renames.add_argument("--since", default="HEAD",
                            help="Git ref to compare with (default: HEAD, i.e. uncommitted changes).")
    p_renames.set_defaults(func=cmd_renames)

    p_apply = sub.add_parser("apply", help="Realigns the other locales exactly on the order/structure of fr.json.")
    p_apply.add_argument("--write", action="store_true",
                          help="Actually rewrites the files (default: preview only, nothing changed).")
    p_apply.add_argument("--langs", nargs="+", choices=TARGET_LANGS, default=None,
                          help="Limits the operation to these languages (default: all of them).")
    p_apply.set_defaults(func=cmd_apply)

    args = parser.parse_args()
    sys.exit(args.func(args))


if __name__ == "__main__":
    main()
