#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Build guard: blocking internationalization checks.

  - key called but missing from the locales
  - literal passed to tr() that is not a key       -> tr("Ouvrir") instead of a key
  - visible text hard-coded in a template
  - out-of-sync locales                            -> key present in fr only
  - diverging substitution tokens                  -> {LANG}, {MAX}, %1 missing from a translation
  - dead fallback after tr()                       -> tr(x) || x, unreachable
  - malformed key                                  -> spaces instead of _
  - firmware error code without an ERR_ key        -> the English description would be shown

Two modes
---------
  (build)                        blocking checks only, one line when everything passes
  python3 check_i18n.py --full   adds the audit of keys never used

The dead-key audit is NOT blocking and does not run during a build: it has to model keys built
at runtime (BOARD_DEFAULT_${cm}, pairing and radio wizards), an approximate model that
yields false positives. A legitimate build must not fail on a heuristic.
"""

import glob
import json
import os
import re
import sys
from collections import Counter

LANGS = ("fr", "en", "de", "es", "it", "nl", "pl", "pt", "cs", "da", "hu", "sv", "tr", "uk")
REF = "fr"

# Visible strings that legitimately stay untranslated: proper names, brands, units. Only add
# real proper names here. Write entries in their real case; they are lowercased here because
# hardcoded_text() compares lowercased text.
ALLOWED_LITERALS = {s.lower() for s in {
    "HACS", "Home Assistant", "Open in Marketplace on", "GitHub", "ESPSomfyRTS_", ".bin",
    "WT32-ETH01", "ESP32-D1 mini", "XIAO ESP32-S3", "ESPSomfy RTS", "ESPSomfy-RTS", "Somfy",
    "MY", "unknown", "RSSI", "MQTT", "Wi-Fi", "Ethernet", "PoE", "GPIO",
}}

# Prefixes of keys built at runtime. Used ONLY by the --full audit, never by the build.
DYNAMIC_PREFIXES = (
    "BOARD_DEFAULT_", "CAL_BLIND_OPT_", "ROOM_PRESET_", "GENERAL_OPT_", "FW_RESET_",
    "GIT_RELEASE_TITLE_STEP", "PAIR_", "UNPAIR_",
    "DEVICE_TILT_FIRST_ON_", "PROMPT_FACTORY_CONS_", "RADIO_WIZ_INTRO_", "SETUP_SW_OK_",
)

JS_GLOB = os.path.join("data-dev", "js", "*.js")
HTML = os.path.join("data-dev", "index.html")
LOCALE = os.path.join("locales", "%s.json")

TOKEN = re.compile(r"\{[A-Za-z_]+\}|%[0-9]|%[a-z]+%")
# Web::sendError(request, code, desc, "CODE"): the client shows tr('ERR_' + CODE) and falls back to
# the English `desc` only when the key is missing. Codes deliberately silent on the client are listed apart.
SEND_ERROR_CODE = re.compile(r'sendError\([^;]*?,\s*"([A-Z0-9_]+)"\s*\)')
SILENT_ERR_CODES = ("LED_TEST_BUSY",)   # 40-general.js: a busy LED test shows nothing
# tr('KEY') / trOr('KEY', ...): the literal must stand ALONE; the trailing [,)] leaves out
# concatenations (tr('PREFIX_' + x)). Spaces and accents are allowed on purpose, to catch
# French sentences passed as keys, such as tr("Fermer").
TR_LITERAL = re.compile(r"""\b(?:tr|trOr)\s*\(\s*(['"])([^'"\n]+)\1\s*[,)]""")
TR_ATTR = re.compile(r"""(?<![-\w])tr="([^"]+)\"""")
# tr(...) followed by ||: unreachable, tr() never returns a falsy value.
DEAD_FALLBACK = re.compile(r"\b(?:tr)\s*\([^()]*\)\s*\|\|")
NOISE = re.compile(r"[=<>&|\\/\n]|\breturn\b|indexOf|\.length\b|Etc/GMT|\|")


def read_locales(root):
    out, errs = {}, []
    for lg in LANGS:
        path = os.path.join(root, LOCALE % lg)
        try:
            with open(path, "r", encoding="utf-8") as f:
                raw = f.read()
            out[lg] = (json.loads(raw), raw)
        except (OSError, json.JSONDecodeError) as e:
            errs.append("locales/%s.json unreadable or invalid: %s" % (lg, e))
    return out, errs


def keys_in_order(raw):
    return [m.group(1) for m in re.finditer(r'^\s*"((?:[^"\\]|\\.)*)"\s*:', raw, re.M)]


def source_files(root):
    return sorted(glob.glob(os.path.join(root, JS_GLOB))) + [os.path.join(root, HTML)]


def rel(root, path):
    return os.path.relpath(path, root)


def line_of(src, pos):
    return src.count("\n", 0, pos) + 1


def in_comment(src, pos):
    start = src.rfind("\n", 0, pos) + 1
    return src[start:pos].lstrip().startswith("//")


def check(root, full=False):
    errors, warnings = [], []
    loc, errs = read_locales(root)
    errors += errs
    if errs:
        return errors, warnings

    ref_keys = set(loc[REF][0])
    ref_order = keys_in_order(loc[REF][1])

    # --- 1. integrity of every locale file ------------------------------------------------------
    for lg in LANGS:
        data, raw = loc[lg]
        order = keys_in_order(raw)
        dups = [k for k, c in Counter(order).items() if c > 1]
        if dups:
            errors.append("locales/%s.json: duplicate key(s) -> %s" % (lg, ", ".join(sorted(dups))))
        empties = [k for k, v in data.items() if not v.strip()]
        if empties:
            errors.append("locales/%s.json: empty value(s) -> %s" % (lg, ", ".join(sorted(empties))))
        bad = [k for k in order if " " in k]
        if bad:
            errors.append("locales/%s.json: malformed key(s) (space) -> %s"
                          % (lg, ", ".join(sorted(bad))))
        if lg == REF:
            continue
        missing = sorted(ref_keys - set(data))
        extra = sorted(set(data) - ref_keys)
        if missing or extra:
            errors.append(
                "locales/%s.json out of sync with %s.json:\n"
                "      %d missing: %s\n"
                "      %d extra  : %s\n"
                "      -> python3 tools/lang/locale_sync.py status, then apply --write"
                % (lg, REF, len(missing), ", ".join(missing[:6]) or "-",
                   len(extra), ", ".join(extra[:6]) or "-"))
        elif order != ref_order:
            first = next((a for a, b in zip(ref_order, order) if a != b), "?")
            errors.append("locales/%s.json: key order differs from %s.json (first difference: %s)\n"
                          "      -> python3 tools/lang/locale_sync.py apply --write" % (lg, REF, first))

    # --- 2. substitution tokens ----------------------------------------------------------------
    for k, v in loc[REF][0].items():
        want = sorted(TOKEN.findall(v))
        for lg in LANGS[1:]:
            got = sorted(TOKEN.findall(loc[lg][0].get(k, "")))
            if got != want:
                errors.append("%s: tokens differ between %s %s and %s %s"
                              % (k, REF, want or "[]", lg, got or "[]"))

    # --- 3. code: missing keys, untranslated literals, dead fallbacks --------------------------
    for path in source_files(root):
        try:
            with open(path, "r", encoding="utf-8") as f:
                src = f.read()
        except OSError:
            continue
        name = rel(root, path)
        for rx in (TR_LITERAL, TR_ATTR):
            for m in rx.finditer(src):
                key = m.group(2) if rx is TR_LITERAL else m.group(1)
                if in_comment(src, m.start()):
                    continue
                if key in ref_keys:
                    continue
                errors.append("%s:%d: tr(%r) -- this key does not exist in %s.json"
                              % (name, line_of(src, m.start()), key, REF))
        for m in DEAD_FALLBACK.finditer(src):
            if in_comment(src, m.start()):
                continue
            errors.append("%s:%d: dead fallback after tr() -- tr() never returns a falsy value,\n"
                          "      the right side of || is never evaluated. Use trOr() if a\n"
                          "      fallback is really needed." % (name, line_of(src, m.start())))
        if path.endswith(".js"):
            errors += hardcoded_text(name, src, loc[REF][0])

    # --- 3b. error codes sent by the firmware -------------------------------------------------
    for path in glob.glob(os.path.join(root, "src", "**", "*.cpp"), recursive=True):
        try:
            with open(path, "r", encoding="utf-8") as f:
                src = f.read()
        except OSError:
            continue
        for m in SEND_ERROR_CODE.finditer(src):
            code = m.group(1)
            if code in SILENT_ERR_CODES or ("ERR_" + code) in ref_keys:
                continue
            errors.append("%s:%d: sendError(..., %r) -- no ERR_%s key in %s.json, the client would show the English desc"
                          % (rel(root, path), line_of(src, m.start()), code, code, REF))

    # --- 4. non-blocking audit ----------------------------------------------------------------
    if full:
        warnings += dead_keys(root, loc[REF][0])
    return errors, warnings


def hardcoded_text(name, src, ref):
    """Visible text hard-coded in a JS template, never passed to tr()."""
    by_value = {}
    for k, v in ref.items():
        if not k.startswith("INDEX_"):
            by_value.setdefault(v.strip().lower(), k)
    out = []
    seen = set()

    def flag(pos, text, what):
        t = text.strip()
        low = t.lower()
        if not t or low in ALLOWED_LITERALS or NOISE.search(t):
            return
        if not re.search(r"[A-Za-zÀ-ÿ]{3}", t) or re.fullmatch(r"[\d.\s%:+-]*", t):
            return
        ln = line_of(src, pos)
        if (ln, low) in seen:
            return
        seen.add((ln, low))
        hint = by_value.get(low)
        out.append("%s:%d: hard-coded %s %r%s" % (name, ln, what, t,
                   ("  -- key %s already holds this text" % hint) if hint else ""))

    for m in re.finditer(r"<(\w+)([^<>]*)>([^<>{}`$]{3,70})</\1>", src):
        if re.search(r"(?<![-\w])tr=", m.group(2)):
            continue
        flag(m.start(), m.group(3), "text")
    for m in re.finditer(r'<(\w+)([^<>]*\btitle="([^"${]{3,70})"[^<>]*)>', src):
        if re.search(r"(?<![-\w])tr=", m.group(2)):
            continue
        flag(m.start(), m.group(3), "title attribute")
    for m in re.finditer(r"</svg>\s*([A-Za-zÀ-ÿ][^<>{}`$\n]{2,60}?)\s*(?=</|\n)", src):
        flag(m.start(), m.group(1), "label")
    return out


def dead_keys(root, ref):
    """Keys declared but never referenced. Indicative only: see the file header."""
    corpus = ""
    for pat in ("data-dev/**/*", "src/**/*", "install/**/*", "*.py"):
        for f in glob.glob(os.path.join(root, pat), recursive=True):
            if os.path.isfile(f) and os.path.splitext(f)[1] in (".js", ".html", ".css", ".cpp", ".h", ".ino", ".py"):
                try:
                    with open(f, "r", encoding="utf-8", errors="ignore") as fh:
                        corpus += fh.read()
                except OSError:
                    pass
    dead = [k for k in ref
            if not k.startswith("INDEX_")
            and k not in corpus
            and not k.startswith(DYNAMIC_PREFIXES)
            # ERR_<CODE> is built from the code the firmware or the client sends.
            and not (k.startswith("ERR_") and re.search(r"[\"']%s[\"']" % k[4:], corpus))]
    if not dead:
        return []
    return ["%d key(s) never referenced -- confirm them one by one, some families are\n"
            "    built at runtime:\n    %s" % (len(dead), ", ".join(sorted(dead)))]


def report(errors, warnings):
    for w in warnings:
        print("[i18n] WARNING: %s" % w)
    if not errors:
        if not warnings:
            print("[i18n] locales and code OK")
        return 0
    print("\n" + "=" * 78)
    print("[i18n] BUILD STOPPED -- %d problem(s)" % len(errors))
    print("")
    for e in errors:
        print("  - %s" % e)
    print("")
    print("  These checks cover defects that actually showed up on screen.")
    print("  Details of each check: header of check_i18n.py.")
    print("=" * 78 + "\n")
    return 1


# --- PlatformIO entry point (pre:) ------------------------------------------------------------
try:
    from SCons.Script import Import  # noqa: F401

    Import("env")
    _root = env.subst("$PROJECT_DIR")  # noqa: F821
    _errors, _warnings = check(_root)
    if report(_errors, _warnings):
        sys.exit(1)
except ImportError:
    if __name__ == "__main__":
        root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        errs, warns = check(root, full="--full" in sys.argv)
        sys.exit(report(errs, warns))
