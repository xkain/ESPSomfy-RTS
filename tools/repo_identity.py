# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""GitHub repository an image is built for, and its Pages site.

The interface and the rescue firmware fetch their catalogues (updates, languages, remotes) and
link their documentation there, so a build must name the repository that publishes it. In order:
ESPSOMFY_REPO, GITHUB_REPOSITORY (set by GitHub Actions), the `origin` remote of the clone, then
the official repository.
"""
import os
import re
import subprocess

DEFAULT_REPO = "xkain/ESPSomfy-RTS"
_REPO = re.compile(r"[A-Za-z0-9-]+/[A-Za-z0-9._-]+")
# The remote URL may carry a token (https://user:token@github.com/...): only the path is kept, and
# the URL is never printed.
_REMOTE = re.compile(r"github\.com[:/]([A-Za-z0-9-]+/[A-Za-z0-9._-]+?)(?:\.git)?/?$")


def _origin_repo(project_dir):
    try:
        url = subprocess.run(["git", "-C", project_dir, "remote", "get-url", "origin"],
                             capture_output=True, text=True, timeout=5).stdout.strip()
    except Exception:
        return None
    m = _REMOTE.search(url)
    return m.group(1) if m else None


def detect_repo(project_dir):
    repo = (os.environ.get("ESPSOMFY_REPO") or os.environ.get("GITHUB_REPOSITORY")
            or _origin_repo(project_dir) or DEFAULT_REPO)
    return repo if _REPO.fullmatch(repo) else DEFAULT_REPO


def pages_root(repo):
    owner, name = repo.split("/")
    return f"https://{owner.lower()}.github.io/{name}/"
