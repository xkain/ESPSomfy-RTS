# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Assemble the English site's sources in .content-en/: content-en/ laid over content/.

    python3 tools/assemble_en.py [--check]    --check: the two navs must list the same pages
"""

from __future__ import annotations

import re
import shutil
import sys
from pathlib import Path

DOCS = Path(__file__).resolve().parent.parent
FR, EN, OUT = DOCS / "content", DOCS / "content-en", DOCS / ".content-en"

NOTE = (
    '!!! info "Not translated yet"\n\n'
    "    This page is shown in French until its English version is written.\n"
)
# Pages for buyers of the official boxes, sold in France: never translated, out of the English
# nav, still built so that the language switcher never lands on a missing page.
FR_ONLY = ("boitiers/",)
FR_ONLY_NOTE = (
    '!!! info "French only"\n\n'
    "    This page is for buyers of the official boxes, sold in France. It is available in French\n"
    "    only.\n"
)
STALE_NOTE = (
    '!!! warning "Translation may be out of date"\n\n'
    "    The French version of this page has changed since this translation. The language selector\n"
    "    at the top of the page opens it.\n"
)


def with_note(text: str, note: str = NOTE) -> str:
    lines = text.splitlines(keepends=True)
    i, fence = 0, False
    if lines and lines[0].strip() == "---":
        i = next((j + 1 for j in range(1, len(lines)) if lines[j].strip() == "---"), 0)
    start = i
    for j in range(i, len(lines)):
        if lines[j].lstrip().startswith(("```", "~~~")):
            fence = not fence
        elif not fence and lines[j].startswith("# "):
            return "".join(lines[: j + 1]) + "\n" + note + "".join(lines[j + 1 :])
    return "".join(lines[:start]) + "\n" + note + "\n" + "".join(lines[start:])


def nav_pages(config: Path) -> list[str]:
    nav = config.read_text(encoding="utf-8").split("\nnav:\n", 1)[1]
    return re.findall(r"([\w./-]+\.md)\s*$", nav, flags=re.M)


def main() -> int:
    from check_doc_sync import blob_of, source_of  # check_doc_sync imports this module

    if OUT.exists():
        shutil.rmtree(OUT)
    translated = untranslated = 0
    for src in sorted(FR.rglob("*")):
        rel = src.relative_to(FR)
        dst, en = OUT / rel, EN / rel
        if src.is_dir():
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        if en.is_file() and src.suffix == ".md":
            text = en.read_text(encoding="utf-8")
            stale = source_of(text) not in (None, blob_of(src))
            dst.write_text(with_note(text, STALE_NOTE) if stale else text, encoding="utf-8")
            translated += 1
        elif en.is_file():
            shutil.copy2(en, dst)
        elif src.suffix == ".md" and str(rel).startswith(FR_ONLY):
            dst.write_text(with_note(src.read_text(encoding="utf-8"), FR_ONLY_NOTE), encoding="utf-8")
        elif src.suffix == ".md":
            dst.write_text(with_note(src.read_text(encoding="utf-8")), encoding="utf-8")
            untranslated += 1
        else:
            shutil.copy2(src, dst)
    orphans = [p.relative_to(EN) for p in EN.rglob("*") if p.is_file() and not (FR / p.relative_to(EN)).exists()]
    for p in orphans:
        print(f"content-en/{p} : aucun fichier français de ce nom", file=sys.stderr)
    print(f"{translated} page(s) traduite(s), {untranslated} en français")

    if "--check" in sys.argv:
        fr = [p for p in nav_pages(DOCS / "mkdocs.yml") if not p.startswith(FR_ONLY)]
        en = nav_pages(DOCS / "mkdocs.en.yml")
        if fr != en:
            for a, b in zip(fr + [""] * len(en), en + [""] * len(fr)):
                if a != b:
                    print(f"nav : {a or '(rien)'} ≠ {b or '(rien)'}", file=sys.stderr)
                    break
            return 1
    return 1 if orphans else 0


if __name__ == "__main__":
    sys.exit(main())
