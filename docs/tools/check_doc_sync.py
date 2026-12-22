# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Keep the English documentation in step with the French one.

Each page of content-en/ names, in its front matter, the French text it translates:
    fr_source: 1a2b3c4d5e6f      (git blob of content/<same path>, 12 characters)

    python3 tools/check_doc_sync.py              report; fails on a broken structure only
    python3 tools/check_doc_sync.py --strict     also fails when a translation is out of date
    python3 tools/check_doc_sync.py --diff PAGE  what changed in French since PAGE was translated
    python3 tools/check_doc_sync.py --mark PAGE  record the current French text as translated

PAGE is a path under content/, such as v3/home/scenes/index.md.

Also checked: every DOC_PAGES target of the firmware help button exists.
"""

from __future__ import annotations

import difflib
import re
import subprocess
import sys
from pathlib import Path

from assemble_en import FR_ONLY

DOCS = Path(__file__).resolve().parent.parent
FR, EN = DOCS / "content", DOCS / "content-en"
SHELL = DOCS.parent / "data-dev" / "js" / "20-shell.js"
KEY = "fr_source"


def git(*args: str, data: bytes | None = None) -> bytes:
    return subprocess.run(["git", "-C", str(DOCS), *args], input=data, capture_output=True,
                          check=True).stdout


def blob_of(path: Path, write: bool = False) -> str:
    return git("hash-object", *(["-w"] if write else []), str(path)).decode().strip()[:12]


def blob_text(blob: str) -> str | None:
    try:
        return git("cat-file", "blob", blob).decode("utf-8")
    except subprocess.CalledProcessError:
        return None


def front_matter(text: str) -> tuple[list[str], int] | None:
    """Lines of the front matter, and the index of the line after its closing '---'."""
    lines = text.splitlines(keepends=True)
    if not lines or lines[0].strip() != "---":
        return None
    for j in range(1, len(lines)):
        if lines[j].strip() == "---":
            return lines[1:j], j + 1
    return None


def source_of(text: str) -> str | None:
    fm = front_matter(text)
    for line in fm[0] if fm else []:
        m = re.match(rf"{KEY}:\s*([0-9a-f]+)\s*$", line)
        if m:
            return m.group(1)
    return None


def with_source(text: str, blob: str) -> str:
    fm = front_matter(text)
    if fm is None:
        return f"---\n{KEY}: {blob}\n---\n\n" + text
    lines, end = fm
    kept = [l for l in lines if not l.startswith(f"{KEY}:")]
    rest = text.splitlines(keepends=True)[end:]
    return "".join(["---\n", *kept, f"{KEY}: {blob}\n", "---\n", *rest])


def help_targets() -> list[str]:
    block = SHELL.read_text(encoding="utf-8").split("const DOC_PAGES = {", 1)[1].split("};", 1)[0]
    return re.findall(r"\w+:\s*'([^']*)'", block)


def page_exists(url: str) -> Path | None:
    stem = url.rstrip("/")
    for p in (FR / f"{stem}.md", FR / stem / "index.md"):
        if p.is_file():
            return p
    return None


def main() -> int:
    args = sys.argv[1:]
    if args[:1] in (["--diff"], ["--mark"]) and len(args) == 2:
        page = args[1]
        fr, en = FR / page, EN / page
        if not fr.is_file():
            print(f"content/{page} : page introuvable", file=sys.stderr)
            return 1
        if args[0] == "--mark":
            if not en.is_file():
                print(f"content-en/{page} : pas encore de traduction", file=sys.stderr)
                return 1
            # -w: the blob must stay readable for --diff even if this exact text is never committed.
            en.write_text(with_source(en.read_text(encoding="utf-8"), blob_of(fr, write=True)), encoding="utf-8")
            print(f"content-en/{page} : {KEY} = {blob_of(fr)}")
            return 0
        src = source_of(en.read_text(encoding="utf-8")) if en.is_file() else None
        old = blob_text(src) if src else None
        if old is None:
            print(f"content-en/{page} : aucune source lisible", file=sys.stderr)
            return 1
        sys.stdout.writelines(difflib.unified_diff(
            old.splitlines(keepends=True), fr.read_text(encoding="utf-8").splitlines(keepends=True),
            f"traduit ({src})", f"content/{page} (actuel)"))
        return 0

    errors: list[str] = []
    stale: list[tuple[str, int]] = []
    translated = 0
    for en in sorted(EN.rglob("*.md")):
        page = str(en.relative_to(EN))
        fr = FR / page
        if page.startswith(FR_ONLY):
            errors.append(f"content-en/{page} : page réservée au français, ne pas la traduire")
            continue
        if not fr.is_file():
            errors.append(f"content-en/{page} : aucune page française de ce nom")
            continue
        translated += 1
        src = source_of(en.read_text(encoding="utf-8"))
        if src is None:
            errors.append(f"content-en/{page} : pas de « {KEY}: » dans l'en-tête (--mark {page})")
        elif blob_text(src) is None:
            errors.append(f"content-en/{page} : {KEY} {src} introuvable dans git")
        elif src != blob_of(fr):
            old = blob_text(src).splitlines()
            new = fr.read_text(encoding="utf-8").splitlines()
            changed = sum(1 for l in difflib.ndiff(old, new) if l[:1] in "+-")
            stale.append((page, changed))

    for url in help_targets():
        p = page_exists("v3/" + url)
        if p is None:
            errors.append(f"bouton d'aide : v3/{url} n'existe pas (DOC_PAGES, 20-shell.js)")
        elif str(p.relative_to(FR)).startswith(FR_ONLY):
            errors.append(f"bouton d'aide : v3/{url} est réservée au français")

    pages = [p for p in FR.rglob("*.md")]
    fr_only = sum(1 for p in pages if str(p.relative_to(FR)).startswith(FR_ONLY))
    print(f"{translated} page(s) traduite(s) dont {len(stale)} en retard, "
          f"{len(pages) - fr_only - translated} à traduire, {fr_only} réservée(s) au français")
    for page, n in stale:
        print(f"  en retard : {page} ({n} ligne(s) changée(s) en français) → --diff {page}")
    for e in errors:
        print(e, file=sys.stderr)
    return 1 if errors or ("--strict" in args and stale) else 0


if __name__ == "__main__":
    sys.exit(main())
