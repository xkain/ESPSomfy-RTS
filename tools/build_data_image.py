# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS

"""PlatformIO pre-script (see platformio.ini, `pre:`): builds the web UI served by the firmware
from data-dev/ (editable sources). data/ (LittleFS content) and .pio/webui/ are rebuilt from
scratch on every build:
  - bundling: base/main/overlays.css -> index.css, and the js/ chunks -> index.js, in the
    order given by JS_CHUNKS;
  - html/css/js/json/svg/xml minification, then gzip -9;
  - .webp files re-encoded through cwebp (plain copy if the tool is missing);
  - cache-busting: resolve_build_version() derives a ?v= from the git tag, the dirty state and
    a content fingerprint, substituted for {{VERSION}} in the HTML;
  - the C++ define BUILD_ASSET_CACHE_IMMUTABLE is added to the firmware compilation, so this
    script also affects native code, not only the assets;
  - the factory language is picked from the environment's build_flags (BOX -> fr, everything
    else -> en) in locales/ and compiled into the application with manifest.json (see
    _write_web_assets_header); the other languages stay downloadable.

PlatformIO (mklittlefs) then builds the LittleFS image from data/. It is normally empty and only
holds a language for the per-language images (ESPSOMFY_EXTRA_LANG, see build.yaml).
"""

import gzip
import hashlib
import os
import re
import shutil
import subprocess
import json
import sys
from SCons.Script import Import

Import("env")
sys.path.insert(0, os.path.join(env.subst("$PROJECT_DIR"), "tools"))
from repo_identity import detect_repo

# ──────────────────────────────────────────────
# Config
# ──────────────────────────────────────────────
SRC_DIR_NAME = "data-dev"
DST_DIR_NAME = "data"
# Single folder holding every language (en, fr, de, es, ... + manifest.json) at the repository
# root. Only one language is compiled into the application per build (see
# _write_web_assets_header); package_langs.py publishes all of them as separate files.
LOCALES_DIR_NAME = "locales"

# Extensions to minify and gzip
MINIFY_AND_GZIP = {".html", ".htm", ".css", ".js", ".json", ".svg", ".xml"}
WEBP_EXTENSIONS = {".webp"}

def _project_dir():
    return env.subst("$PROJECT_DIR")

def _src_dir():
    return os.path.join(_project_dir(), SRC_DIR_NAME)

def _dst_dir():
    return os.path.join(_project_dir(), DST_DIR_NAME)

def _locales_dir():
    return os.path.join(_project_dir(), LOCALES_DIR_NAME)

# ──────────────────────────────────────────────
# UI compiled into the firmware
#
# The UI is written to src/web/WebAssets.h and served from the application flash, not from
# LittleFS: an update only writes the inactive app slot, so UI and firmware cannot drift apart,
# and neither the filesystem nor the cfg partition is rewritten. The factory language and
# manifest.json are embedded for the same reason.
# ──────────────────────────────────────────────
UI_DIR_NAME = os.path.join(".pio", "webui")
ASSETS_HEADER = os.path.join("src", "web", "WebAssets.h")
# Files of data-dev/ that go into the firmware; the index.js and index.css bundles go there too.
EMBEDDED_FILES = {"index.html", "favicon.svg"}
# Nothing reads /appversion from the filesystem (see ConfigSettings::getAppVersion).
SKIP_FILES = {"appversion"}
# Produced file, served path, MIME type, and whether it is versioned by ?v= (long cache possible
# on a release, see Web.h).
EMBEDDED_ROUTES = (
    ("index.html.gz", "/index.html", "text/html", False),
    ("index.js.gz", "/index.js", "text/javascript", True),
    ("index.css.gz", "/index.css", "text/css", True),
    ("favicon.svg.gz", "/favicon.svg", "image/svg+xml", False),
)
# Zopfli iterations: 15 gives most of the gain; more only adds build time.
ZOPFLI_ITERATIONS = 15

def _ui_dir():
    return os.path.join(_project_dir(), UI_DIR_NAME)

# ──────────────────────────────────────────────
# Embedded language for the build environment: fr for BOX units (French-speaking market), en
# for everything else. env.GetProjectOption("build_flags") holds the flags resolved for the
# current environment; env["CPPDEFINES"] is not populated yet at pre-script time.
def _get_build_flags():
    try:
        return env.GetProjectOption("build_flags")
    except Exception:
        return []

def _embedded_lang_for_env():
    flags = " ".join(_get_build_flags())
    if "HARDWARE_BOX_WIFI" in flags or "HARDWARE_BOX_ETH" in flags:
        return "fr"
    return "en"

# ──────────────────────────────────────────────
# Cache-busting: version used for ?v=
#
# - Clean release (HEAD on a git tag, unmodified tree): the tag as is (v3.0.1 -> "3.0.1").
# - Otherwise: the base number (`appversion` file) plus a suffix that changes with every edit:
#     - clean git tree: short commit hash (3.0.0-dev-a1b2c3d)
#     - modified tree (or no git): fingerprint of the data-dev/ content, since the commit hash
#       does not change until local edits are committed (3.0.0-dev-9f3c1a2)
# ──────────────────────────────────────────────

def _run_git(args):
    try:
        result = subprocess.run(
            ["git"] + args,
            cwd=_project_dir(),
            check=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
            text=True,
        )
        return result.stdout.strip()
    except Exception:
        return None

def _git_exact_tag():
    # Release tags only: the moving `dev` tag must not count as a release.
    return _run_git(["describe", "--tags", "--exact-match", "--match", "v[0-9]*", "HEAD"])

def _git_is_dirty():
    status = _run_git(["status", "--porcelain"])
    return status is None or len(status) > 0

def _git_short_hash():
    return _run_git(["rev-parse", "--short=7", "HEAD"])

def _base_version():
    appversion_file = os.path.join(_src_dir(), "appversion")
    if os.path.exists(appversion_file):
        try:
            with open(appversion_file, "r", encoding="utf-8") as vf:
                v = vf.read().strip()
                if v:
                    return v
        except Exception:
            pass
    return "0.0.0"

def _content_fingerprint():
    h = hashlib.sha1()
    src_dir = _src_dir()
    for root, dirs, files in os.walk(src_dir):
        for fname in sorted(files):
            if fname.startswith(".") or fname.endswith("~"):
                continue
            try:
                with open(os.path.join(root, fname), "rb") as f:
                    h.update(f.read())
            except Exception:
                pass
    return h.hexdigest()[:7]

def resolve_build_version():
    tag = _git_exact_tag()
    dirty = _git_is_dirty()
    if tag and not dirty:
        return tag.lstrip("vV")
    base = _base_version()
    if dirty:
        suffix = _content_fingerprint()
    else:
        suffix = _git_short_hash() or _content_fingerprint()
    return f"{base}-dev-{suffix}"

# Firmware version of a local build: "v3.0.0-a1b2c3d", plus "-dirty" with uncommitted changes, so
# that it does not pass for a release. Release and dev builds get theirs from build.yaml, which
# rewrites FW_VERSION: nothing to do on GitHub Actions, nor when FW_VERSION has a suffix.
FW_BUILD_HEADER = os.path.join("src", "FwBuild.h")

def resolve_firmware_version():
    with open(os.path.join(_project_dir(), "src", "ConfigSettings.h"), "r", encoding="utf-8") as f:
        m = re.search(r'^#define FW_VERSION "([^"]+)"', f.read(), re.MULTILINE)
    if not m:
        raise RuntimeError("FW_VERSION not found in src/ConfigSettings.h")
    base = m.group(1)
    if os.environ.get("GITHUB_ACTIONS") == "true" or not re.fullmatch(r"v\d+\.\d+\.\d+", base):
        return base
    dirty = _git_is_dirty()
    tag = _git_exact_tag()
    if tag and not dirty:
        return tag
    sha = _git_short_hash()
    if not sha:
        return f"{base}-local"
    return f"{base}-{sha[:7]}{'-dirty' if dirty else ''}"

def _write_fw_build_header():
    version = resolve_firmware_version()
    content = ("// GENERATED FILE by tools/build_data_image.py -- do not edit, do not commit.\n"
               "#pragma once\n"
               f'#define FW_BUILD_VERSION "{version}"\n')
    header = os.path.join(_project_dir(), FW_BUILD_HEADER)
    # Rewritten only when it changes, and included by ConfigSettings.cpp alone: a new commit
    # recompiles one file, where a build flag would recompile everything.
    old = None
    if os.path.isfile(header):
        with open(header, "r", encoding="utf-8") as f:
            old = f.read()
    if old != content:
        with open(header, "w", encoding="utf-8") as f:
            f.write(content)
    print(f"[data-image] Firmware version: {version}")

# ──────────────────────────────────────────────
# Minifiers
# ──────────────────────────────────────────────

def minify_html(text: str) -> str:
    # <script>/<style>/<pre>/<textarea> blocks are set aside first: their whitespace is
    # significant (multi-line JS template, string with 2+ spaces...) and the \s{2,} -> " " pass
    # would alter it.
    protected = []
    def _stash(m):
        protected.append(m.group(0))
        return f"\x00{len(protected) - 1}\x00"
    text = re.sub(r"<(script|style|pre|textarea)\b[^>]*>.*?</\1>", _stash, text,
                  flags=re.DOTALL | re.IGNORECASE)

    text = re.sub(r"<!--.*?-->", "", text, flags=re.DOTALL)
    text = re.sub(r">\s+<", "> <", text)
    text = re.sub(r"\s{2,}", " ", text)
    text = text.strip()

    for i, block in enumerate(protected):
        text = text.replace(f"\x00{i}\x00", block, 1)
    return text

# One scanner for the three CSS constructs whose content is literal data: comments, quoted
# strings and url(...). Order matters: a comment is matched before a string (a quote inside a
# comment must not open a string), and url() last, since a quoted url() is already covered.
_CSS_LITERALS = re.compile(
    r"""
      /\*.*?\*/                                    # comment
    | "(?:\\.|[^"\\\n])*"                          # double-quoted string
    | '(?:\\.|[^'\\\n])*'                          # single-quoted string
    | url\(\s*(?:"(?:\\.|[^"\\\n])*"
              |'(?:\\.|[^'\\\n])*'
              |[^)"'\n]*)\s*\)                     # url(), quoted or not
    """,
    re.DOTALL | re.VERBOSE | re.IGNORECASE,
)

def minify_css(text: str) -> str:
    # 1. Set aside comments, strings and url(): the passes below must never run inside a
    # literal value (`content: "a, b"`, or a ':' / ';' inside an SVG data URI).
    literals = []
    def _stash(m):
        token = m.group(0)
        if token.startswith("/*"):  # comment: dropped, not kept
            return " "
        literals.append(token)
        return f"\x00{len(literals) - 1}\x00"
    text = _CSS_LITERALS.sub(_stash, text)

    # 2. Collapse whitespace
    text = re.sub(r"\s+", " ", text)

    # 3. Remove spaces around CSS structural characters.
    # Never the space BEFORE ':': in a selector it is a descendant combinator, and
    # ".a :is(.b)" glued into ".a:is(.b)" targets different elements.
    text = re.sub(r"\s*([{};,])\s*", r"\1", text)
    text = re.sub(r":\s+", ":", text)

    # 4. Firefox workaround: put a line break after each block holding a -webkit- rule.
    text = re.sub(r"([^{]*?-webkit-[^}]+})", r"\1\n", text)

    text = text.strip()

    # 5. Put back the literals set aside in step 1, untouched.
    for i, token in enumerate(literals):
        text = text.replace(f"\x00{i}\x00", token, 1)
    return text

_JS_BACKSLASH = "\\"

def minify_js(text: str) -> str:
    """Strips comments and formatting from JS source; every token is copied byte for byte.
    The data-dev/ sources keep their comments, only the embedded index.js.gz is reduced.

    The hard part is telling a '/' that opens a regex from a division, and tracking template
    literals (backticks) whose ${...} can hold any code, nested templates included. `stack` holds
    that state; anything inside a literal (string, regex, template) is copied as is, only
    whitespace and comments in code context are removed.
    """
    out = []
    i, n = 0, len(text)
    prev = ""     # last significant code character: regex vs division
    stack = []    # 'tpl' = inside a template literal, 'expr' = inside its ${...}
    pending = ""  # separator (" " or "\n") held until the next real token: a dropped comment
                  # can sit BETWEEN the space before it and the line break after it
                  # ("code; // note\ncode();"), and both must merge into one separator.

    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""

        if stack and stack[-1] == "tpl":
            if c == _JS_BACKSLASH:
                out.append(text[i:i + 2]); i += 2; continue
            if c == "`":
                if pending: out.append(pending); pending = ""
                out.append(c); i += 1; stack.pop(); prev = "`"; continue
            if c == "$" and nxt == "{":
                if pending: out.append(pending); pending = ""
                out.append("${"); i += 2; stack.append("expr"); prev = "{"; continue
            out.append(c); i += 1
            continue

        if c == "/" and nxt == "/":
            while i < n and text[i] not in "\r\n":
                i += 1
            continue
        if c == "/" and nxt == "*":
            i += 2
            while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == "/"):
                i += 1
            i += 2
            continue
        if c in ('"', "'"):
            if pending: out.append(pending); pending = ""
            quote = c
            out.append(c); i += 1
            while i < n:
                if text[i] == _JS_BACKSLASH:
                    out.append(text[i:i + 2]); i += 2; continue
                out.append(text[i])
                if text[i] == quote:
                    i += 1; break
                i += 1
            prev = quote
            continue
        if c == "`":
            if pending: out.append(pending); pending = ""
            out.append(c); i += 1; stack.append("tpl"); prev = "`"
            continue
        if c == "}" and stack and stack[-1] == "expr":
            if pending: out.append(pending); pending = ""
            out.append(c); i += 1; stack.pop(); prev = "}"
            continue
        if c == "/" and (prev == "" or prev in "(,=:[!&|?{};+-*%~^<>"):
            # A '/' opens a regex only after an operator or punctuator; after an identifier,
            # a number, ')' or ']' it is a division.
            if pending: out.append(pending); pending = ""
            out.append(c); i += 1
            in_class = False
            while i < n:
                if text[i] == _JS_BACKSLASH:
                    out.append(text[i:i + 2]); i += 2; continue
                ch = text[i]
                if ch in "\r\n":  # regex not closed before end of line: invalid source,
                    break         # stop rather than swallow the rest of the file.
                out.append(ch); i += 1
                if ch == "[":
                    in_class = True
                elif ch == "]":
                    in_class = False
                elif ch == "/" and not in_class:
                    break
            prev = "/"
            continue

        if c.isspace():
            j, newline = i, False
            while j < n and text[j].isspace():
                if text[j] in "\r\n":
                    newline = True
                j += 1
            # A line break must survive as such: automatic semicolon insertion (ASI) depends
            # on it. It is held in `pending` until the next real token (out may still be empty,
            # a dropped comment may follow); a line break always wins over a pending space.
            if out or pending:
                pending = "\n" if (newline or pending == "\n") else " "
            i = j
            continue

        if pending: out.append(pending); pending = ""
        out.append(c)
        prev = c
        i += 1

    return "".join(out)

def minify_json(text: str) -> str:
    # No fallback to the raw text: an invalid manifest.json would otherwise only fail on the
    # device, in ArduinoJson, with an empty language list and nothing reported at build time.
    try:
        data = json.loads(text)
    except json.JSONDecodeError as e:
        raise SystemExit(f"[data] Invalid JSON, build stopped: {e}")
    return json.dumps(data, separators=(",", ":"), ensure_ascii=False)

def minify_svg(text: str) -> str:
    text = re.sub(r"<!--.*?-->", "", text, flags=re.DOTALL)
    return re.sub(r">\s+<", "><", text).strip()

MINIFIERS = {
    ".html": minify_html,
    ".htm":  minify_html,
    ".css":  minify_css,
    ".js":   minify_js,
    ".json": minify_json,
    ".svg":  minify_svg,
    ".xml":  minify_svg,
}

# The 3 stylesheets stay separate in the sources (base -> main -> overlays cascade) and are
# concatenated into a single index.css.gz. data-dev/index.html references index.css only. These
# files are revalidated on every request (Cache-Control: no-cache, see Web.cpp), so one request
# instead of three is saved on every page load.
CSS_CHUNKS = ("base.css", "main.css", "overlays.css")

def _check_css_syntax(css: str):
    """esbuild used as a plain parser. A stray comment tail or brace passes minify_css silently,
    and once line breaks are gone an apostrophe in it opens a string that swallows the rest of the
    bundle. Stops the build on the first syntax error; without esbuild, only warns."""
    exe = _find_esbuild()
    if not exe:
        print("[web-assets] esbuild not found: CSS syntax not checked")
        return
    r = subprocess.run([exe, "--loader=css", "--log-level=warning"], input=css.encode("utf-8"),
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    err = r.stderr.decode("utf-8", "replace")
    if r.returncode != 0 or "css-syntax-error" in err:
        raise RuntimeError("index.css: CSS syntax error reported by esbuild:\n" + err)

def concat_css_chunks(src_dir: str, dst_dir: str):
    parts = []
    total = 0
    for name in CSS_CHUNKS:
        path = os.path.join(src_dir, name)
        if not os.path.isfile(path):
            raise RuntimeError(f"concat_css_chunks: missing stylesheet: {name}")
        total += os.path.getsize(path)
        with open(path, "r", encoding="utf-8", errors="ignore") as f:
            parts.append(minify_css(f.read()))
    gz_path = os.path.join(dst_dir, "index.css.gz")
    # Joined with a line break: a file without a final newline must not glue its last rule to
    # the first rule of the next file.
    bundle = "\n".join(parts)
    _check_css_syntax(bundle)
    with gzip.open(gz_path, "wb", compresslevel=9) as gz:
        gz.write(bundle.encode("utf-8"))
    new_sz = os.path.getsize(gz_path)
    pct = ((total - new_sz) / total * 100) if total else 0
    print(f"  {'*.css -> index.css':<30} {total:>7} -> {new_sz:>7} B ({pct:>3.0f}%) [concat+minify+gzip]")

# Same idea for JS: data-dev/js/ keeps the code in named chunks, the firmware serves a single
# index.js.gz. Here the order matters: all chunks share the global scope and later ones use
# helpers and classes defined by earlier ones, hence an ordered tuple rather than a directory
# sort. The numeric prefixes leave gaps for new chunks. data-dev/index.html must stay in sync
# (window.__loadJsFallback, same order).
JS_CHUNKS_DIR = "js"
JS_CHUNKS = (
    "00-bootstrap.js",    # global constants, dev/geo config, get()
    "10-core-utils.js",   # i18n, sun/uptime calculations, HTTP helpers
    "20-shell.js",        # websocket, overlays, dirty tracking, navigation router, init()
    "30-ui-binder.js",    # class UIBinder (generic binding engine)
    "35-security.js",     # class Security
    "40-general.js",      # class General (general settings)
    "50-wifi.js",         # class Wifi
    "60-onboarding.js",   # class Onboarding
    "70-somfy.js",        # class Somfy (devices + rooms/devices/groups/repeaters)
    "71-schedule.js",     # schedule methods added to Somfy.prototype (see 70-somfy.js)
    "72-setup.js",        # class ShadeSetup (device creation and commissioning)
    "73-group-setup.js",  # class GroupSetup (group creation and linking)
    "74-dash-scene.js",   # dashScene (SVG scenes of the dashboard device cards)
    "75-cover-ctl.js",    # coverCtl (interactive drawing of the device sheet)
    "76-remotes.js",      # remotePacks (virtual remote shells)
    "77-habitation.js",   # habitation (rooms, groups and devices page)
    "78-scenes.js",       # scene methods added to Somfy.prototype (list page, record, launch)
    "80-sidebar.js",      # sidebar (rail, search, Habitation tree, mobile drawer)
    "81-tile-refs.js",    # tileRefs (tile codes: title badges, search by code, #ref/ links)
    "90-mqtt.js",         # class MQTT
    "95-firmware.js",     # class Firmware
)

REPO_LITERAL = re.compile(r"const GITHUB_REPO = '[^']*';")

def concat_js_chunks(src_dir: str, dst_dir: str):
    js_dir = os.path.join(src_dir, JS_CHUNKS_DIR)
    repo = detect_repo(_project_dir())
    print(f"[data-image] GitHub repository of this image: {repo}")
    parts = []
    total = 0
    for name in JS_CHUNKS:
        path = os.path.join(js_dir, name)
        if not os.path.isfile(path):
            raise RuntimeError(f"concat_js_chunks: missing chunk: {JS_CHUNKS_DIR}/{name}")
        total += os.path.getsize(path)
        with open(path, "r", encoding="utf-8", errors="ignore") as f:
            text = f.read()
        if name == "00-bootstrap.js":
            text, n = REPO_LITERAL.subn(f"const GITHUB_REPO = '{repo}';", text)
            if n != 1:
                raise RuntimeError("concat_js_chunks: GITHUB_REPO literal not found once in 00-bootstrap.js")
        parts.append(minify_js(text))
    gz_path = os.path.join(dst_dir, "index.js.gz")
    # Joined with a line break: ASI needs a real line break between the last statement of a
    # chunk and the first statement of the next one.
    with gzip.open(gz_path, "wb", compresslevel=9) as gz:
        gz.write("\n".join(parts).encode("utf-8"))
    new_sz = os.path.getsize(gz_path)
    pct = ((total - new_sz) / total * 100) if total else 0
    print(f"  {'js/*.js -> index.js':<30} {total:>7} -> {new_sz:>7} B ({pct:>3.0f}%) [concat+minify+gzip]")

# ──────────────────────────────────────────────
# HTTP cache of the versioned assets (index.js/index.css): immutable for one year ONLY on a clean
# release. In dev a forgotten hard refresh would otherwise keep a stale JS/CSS after a reflash.
# A C++ define rather than a LittleFS file: decided at compile time, nothing to read or store
# on the device.
# ──────────────────────────────────────────────

def _set_build_cache_flag(build_version: str):
    is_release = "-dev-" not in build_version
    env.Append(CPPDEFINES=[("BUILD_ASSET_CACHE_IMMUTABLE", "1" if is_release else "0")])

# ──────────────────────────────────────────────
# Processing
# ──────────────────────────────────────────────

def process_file(src_path: str, dst_path: str, build_version: str):
    ext = os.path.splitext(src_path)[1].lower()
    original_size = os.path.getsize(src_path)

    os.makedirs(os.path.dirname(dst_path), exist_ok=True)

    if ext in WEBP_EXTENSIONS:
        try:
            subprocess.run(
                ["cwebp", "-q", "75", src_path, "-o", dst_path],
                check=True,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL
            )
            final_size = os.path.getsize(dst_path)
            return "webp-compress", original_size, final_size
        except Exception:
            shutil.copy2(src_path, dst_path)
            return "copy (webp fail)", original_size, original_size

    if ext in MINIFY_AND_GZIP:
        with open(src_path, "r", encoding="utf-8", errors="ignore") as f:
            content = f.read()

        if ext in {".html", ".htm"}:
            content = content.replace("{{VERSION}}", build_version)

        minifier = MINIFIERS.get(ext)
        if minifier:
            content = minifier(content)
            action = "minify+gzip"
        else:
            action = "gzip"

        gz_path = dst_path + ".gz"
        with gzip.open(gz_path, "wb", compresslevel=9) as gz:
            gz.write(content.encode("utf-8"))

        final_size = os.path.getsize(gz_path)
        return action, original_size, final_size

    shutil.copy2(src_path, dst_path)
    return "copy", original_size, original_size

def _embed_language(dst_dir, build_version, lang, label):
    src_path = os.path.join(_locales_dir(), f"{lang}.json")
    if not os.path.isfile(src_path):
        print(f"[data-image] WARNING: language '{lang}' not found in {LOCALES_DIR_NAME}/ ({src_path})")
        return
    rel_path = os.path.join("locale", f"{lang}.json")
    dst_path = os.path.join(dst_dir, rel_path)
    action, old_sz, new_sz = process_file(src_path, dst_path, build_version)
    saved = old_sz - new_sz
    pct = (saved / old_sz * 100) if old_sz > 0 else 0
    print(f"  {rel_path:<30} {old_sz:>7} -> {new_sz:>7} B ({pct:>3.0f}%) [{action}] ({label})")

def _embed_extra_language(dst_dir, build_version):
    """ESPSOMFY_EXTRA_LANG=<code>: the only content of data/, for the per-language filesystem
    images written by the web installer (see build.yaml). When unset, data/ stays empty."""
    extra = os.environ.get("ESPSOMFY_EXTRA_LANG", "").strip().lower()
    if extra and extra != _embedded_lang_for_env():
        _embed_language(dst_dir, build_version, extra, "ESPSOMFY_EXTRA_LANG")

def _read_locale_json(name):
    path = os.path.join(_locales_dir(), name)
    if not os.path.isfile(path):
        raise RuntimeError(f"web-assets: {name} not found in {LOCALES_DIR_NAME}/")
    with open(path, "r", encoding="utf-8") as f:
        return minify_json(f.read()).encode("utf-8")

# ──────────────────────────────────────────────
# src/web/WebAssets.h generation
# ──────────────────────────────────────────────

def _find_esbuild():
    """esbuild (already a dependency of tools/esp-flash-bundle/): minification without renaming
    globals and without bundling, so the HTML inline handlers still find them. Without it the JS
    only gets the minification above (~17 KB more gzipped)."""
    cand = os.environ.get("ESBUILD") or shutil.which("esbuild")
    if cand:
        return cand
    import glob
    for path in glob.glob(os.path.join(_project_dir(), "tools", "esp-flash-bundle", "node_modules",
                                       "@esbuild", "*", "bin", "esbuild")):
        if os.access(path, os.X_OK):
            return path
        # npm sometimes leaves the native binary without the exec bit: executable copy in .pio/.
        local = os.path.join(_project_dir(), ".pio", "tools", "esbuild")
        os.makedirs(os.path.dirname(local), exist_ok=True)
        shutil.copy2(path, local)
        os.chmod(local, 0o755)
        return local
    return None

def _esbuild_minify_js(data: bytes) -> bytes:
    exe = _find_esbuild()
    if not exe:
        print("[web-assets] esbuild not found: no second JS minification")
        return data
    try:
        return subprocess.run([exe, "--minify", "--loader=js", "--legal-comments=none"], input=data,
                              check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout
    except Exception as e:
        print(f"[web-assets] esbuild failed ({e}): no second JS minification")
        return data

def _gzip_best(data: bytes) -> bytes:
    """zopfli when available (~5 % smaller than gzip -9), cached by content: 15 iterations on
    index.js take several seconds, not worth repeating on an unchanged build."""
    key = hashlib.sha256(data + str(ZOPFLI_ITERATIONS).encode()).hexdigest()
    cache = os.path.join(_project_dir(), ".pio", "webui-cache", key + ".gz")
    if os.path.isfile(cache):
        with open(cache, "rb") as f:
            return f.read()
    try:
        import zopfli.gzip as zg
        out = zg.compress(data, numiterations=ZOPFLI_ITERATIONS)
    except ImportError:
        print("[web-assets] zopfli not found (pip install zopfli): falling back to gzip -9")
        out = gzip.compress(data, compresslevel=9, mtime=0)
    os.makedirs(os.path.dirname(cache), exist_ok=True)
    with open(cache, "wb") as f:
        f.write(out)
    return out

def _write_web_assets_header(ui_dir, build_version):
    lines = [
        "// GENERATED FILE by tools/build_data_image.py -- do not edit, do not commit.",
        "#pragma once",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
        "struct WebAsset {",
        "  const char *path;",
        "  const char *contentType;",
        "  const uint8_t *data;",
        "  size_t len;",
        "  bool versioned;",
        "};",
        "",
        f'#define WEB_ASSETS_VERSION "{build_version}"',
        "",
    ]
    table = []
    total = 0
    for fname, route, mime, versioned in EMBEDDED_ROUTES:
        path = os.path.join(ui_dir, fname)
        if not os.path.isfile(path):
            raise RuntimeError(f"web-assets: {fname} missing in {UI_DIR_NAME}")
        with gzip.open(path, "rb") as f:
            raw = f.read()
        if route == "/index.js":
            raw = _esbuild_minify_js(raw)
        packed = _gzip_best(raw)
        total += len(packed)
        ident = "WA_" + re.sub(r"[^A-Za-z0-9]", "_", fname)
        body = ",".join(str(b) for b in packed)
        lines.append(f"static const uint8_t {ident}[{len(packed)}] = {{{body}}};")
        table.append(f'  {{"{route}", "{mime}", {ident}, sizeof({ident}), {"true" if versioned else "false"}}},')
        print(f"  {route:<30} {len(raw):>7} -> {len(packed):>7} B [embedded]")
    lines.append("")
    lines.append("static const WebAsset WEB_ASSETS[] = {")
    lines.extend(table)
    lines.append("};")
    lines.append("static const size_t WEB_ASSET_COUNT = sizeof(WEB_ASSETS) / sizeof(WEB_ASSETS[0]);")
    # Factory language gzipped like the UI; manifest kept plain, ArduinoJson reads it as is.
    lang = _embedded_lang_for_env()
    lang_gz = _gzip_best(_read_locale_json(f"{lang}.json"))
    manifest = _read_locale_json("manifest.json")
    total += len(lang_gz) + len(manifest)
    lines.append("")
    lines.append(f"static const uint8_t WEB_LANG_DEFAULT_GZ[{len(lang_gz)}] = {{{','.join(str(b) for b in lang_gz)}}};")
    lines.append(f"static const uint8_t WEB_LANG_MANIFEST[{len(manifest)}] = {{{','.join(str(b) for b in manifest)}}};")
    print(f"  {'locale ' + lang:<30} {'':>7} -> {len(lang_gz):>7} B [embedded]")
    print(f"  {'manifest.json':<30} {'':>7} -> {len(manifest):>7} B [embedded, plain]")
    content = "\n".join(lines) + "\n"
    header = os.path.join(_project_dir(), ASSETS_HEADER)
    # Rewritten only when the content changes, otherwise every build recompiles WebStatic.cpp.
    old = None
    if os.path.isfile(header):
        with open(header, "r", encoding="utf-8") as f:
            old = f.read()
    if old != content:
        with open(header, "w", encoding="utf-8") as f:
            f.write(content)
    print(f"[web-assets] embedded UI: {total} bytes ({ASSETS_HEADER})")

def build_data_image():
    src_dir = _src_dir()
    dst_dir = _dst_dir()
    ui_dir = _ui_dir()

    if not os.path.isdir(src_dir):
        return

    for d in (dst_dir, ui_dir):
        if os.path.exists(d):
            shutil.rmtree(d)
        os.makedirs(d, exist_ok=True)

    build_version = resolve_build_version()
    print(f"\n[data-image] Optimizing assets: {SRC_DIR_NAME} -> {DST_DIR_NAME}")
    print(f"[data-image] Cache-busting version (?v=): {build_version}")
    _set_build_cache_flag(build_version)
    _write_fw_build_header()

    concat_css_chunks(src_dir, ui_dir)
    concat_js_chunks(src_dir, ui_dir)

    js_dir = os.path.join(src_dir, JS_CHUNKS_DIR)
    for root, dirs, files in os.walk(src_dir):
        # data-dev/js/ and the 3 stylesheets are sources only, already bundled above.
        if root == js_dir:
            dirs[:] = []
            continue
        for fname in sorted(files):
            if fname.startswith(".") or fname.endswith("~"): continue
            if root == src_dir and fname in CSS_CHUNKS: continue
            if root == src_dir and fname in SKIP_FILES: continue

            src_path = os.path.join(root, fname)
            rel_path = os.path.relpath(src_path, src_dir)
            out_dir = ui_dir if (root == src_dir and fname in EMBEDDED_FILES) else dst_dir
            dst_path = os.path.join(out_dir, rel_path)

            action, old_sz, new_sz = process_file(src_path, dst_path, build_version)

            saved = old_sz - new_sz
            pct = (saved / old_sz * 100) if old_sz > 0 else 0
            print(f"  {rel_path:<30} {old_sz:>7} -> {new_sz:>7} B ({pct:>3.0f}%) [{action}]")

    print(f"[data-image] Factory language for this environment: {_embedded_lang_for_env()}")
    _embed_extra_language(dst_dir, build_version)
    _write_web_assets_header(ui_dir, build_version)

build_data_image()
