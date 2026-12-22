# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Markdown extension: image paths written from the root of content/.

    ![Dashboard](v3/img/tableau-de-bord){ width="500" }

A path starting with a folder of content/ (v2/, v3/, hardware/...) is resolved from the site
root, and its extension may be left out. When x-clair.webp and x-sombre.webp both exist, the
image is split into two, shown by the theme as #only-light and #only-dark, with the same
attributes. Other paths (./x, ../x, URLs) are left alone. A missing image is logged as
"image introuvable", which verifier.sh treats as an error.
"""

from __future__ import annotations

import copy
import logging
import posixpath
from pathlib import Path
from typing import TYPE_CHECKING, Any
from urllib.parse import urlparse

from markdown import Extension
from markdown.treeprocessors import Treeprocessor

if TYPE_CHECKING:
    from xml.etree.ElementTree import Element

    from markdown import Markdown

log = logging.getLogger("rts_images")

EXTENSIONS = (".webp", ".png", ".jpg", ".jpeg", ".gif", ".svg")
THEMES = (("clair", "only-light"), ("sombre", "only-dark"))


class RtsImagesTreeprocessor(Treeprocessor):
    """Resolves the image paths written from the root of content/."""

    def __init__(self, md: Markdown, docs_dir: Path) -> None:
        super().__init__(md)
        self.docs_dir = docs_dir

    def _page_path(self) -> str | None:
        from zensical.extensions.context import ContextPreprocessor  # noqa: PLC0415

        context = ContextPreprocessor.from_markdown(self.md)
        return context.page.path if context else None

    def _stem(self, ref: str) -> str:
        """The path without its image extension, if it has one."""
        base, dot, ext = ref.rpartition(".")
        return base if dot and f".{ext.lower()}" in EXTENSIONS else ref

    def _themed(self, ref: str) -> tuple[str, str] | None:
        stem = self._stem(ref)
        pair = tuple(f"{stem}-{theme}.webp" for theme, _ in THEMES)
        if all((self.docs_dir / p).is_file() for p in pair):
            return pair  # type: ignore[return-value]
        return None

    def _single(self, ref: str) -> str | None:
        """Path under content/ of the cited file, extension optional."""
        if (self.docs_dir / ref).is_file():
            return ref
        for ext in EXTENSIONS:
            if (self.docs_dir / (ref + ext)).is_file():
                return ref + ext
        return None

    def run(self, root: Element) -> None:
        page = self._page_path()
        if page is None:
            return
        here = posixpath.dirname(page) or "."

        def rel(target: str) -> str:
            return posixpath.relpath(target, here)

        parents = {child: parent for parent in root.iter() for child in parent}
        for img in list(root.iter("img")):
            src = img.get("src", "")
            if not src or urlparse(src).scheme or src.startswith((".", "/", "#")):
                continue
            ref = src.split("#", 1)[0]
            top = ref.split("/", 1)[0]
            if "/" not in ref or not (self.docs_dir / top).is_dir():
                continue

            pair = self._themed(ref)
            found = None if pair else self._single(ref)
            if pair is None and found is None:
                log.warning("image introuvable : %s (page %s)", src, page)
                continue

            parent = parents.get(img)
            if pair is None or parent is None:
                img.set("src", rel(found or pair[0]))  # type: ignore[index]
                continue
            light = img
            dark = copy.deepcopy(img)
            light.set("src", f"{rel(pair[0])}#{THEMES[0][1]}")
            dark.set("src", f"{rel(pair[1])}#{THEMES[1][1]}")
            parent.insert(list(parent).index(light) + 1, dark)


class RtsImagesExtension(Extension):
    def __init__(self, **kwargs: Any) -> None:
        super().__init__(**kwargs)

    def extendMarkdown(self, md: Markdown) -> None:
        from zensical.config import get_config  # noqa: PLC0415

        config = get_config()
        # Relative to the mkdocs.yml folder, not the working one: the preview server runs from
        # the repository root.
        docs_dir = (Path(config["root_dir"]) / config["docs_dir"]).resolve()
        # After attr_list (8), before glightbox (7), whose link copies the src, and before the
        # relative link rewrite (0).
        md.treeprocessors.register(
            RtsImagesTreeprocessor(md, docs_dir), "rts_images", 7.5
        )


def makeExtension(**kwargs: Any) -> RtsImagesExtension:
    return RtsImagesExtension(**kwargs)
