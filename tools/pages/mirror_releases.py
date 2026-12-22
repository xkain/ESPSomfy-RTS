#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Copy the "factory" images of several releases onto the Pages site.

GitHub Releases assets cannot be fetched by the browser: their final URL
(release-assets.githubusercontent.com) sends no Access-Control-Allow-Origin, whatever URL form is
used -- the API one included, whose redirect carries CORS but not its target. The web installer can
only read files served from ITS OWN origin, hence this server-side copy.

The .zip ARCHIVES are copied, not the extracted images: the browser unpacks them itself (see
lireArchive() in online/js/installer.js). That is a quarter of the bytes on the site for the same
transfer, since the Pages CDN gzips .bin files anyway.

Nothing here depends on build artifacts, which expire after 90 days. Images are recognised by their
NAME, following the published conventions, and the write offset is 0 for all of them (merged
image, with its own bootloader and partition table).

The window is simply the last N published releases, all lines together, not a quota per
generation. Image recognition does depend on the line: 2.x and 3.x name their assets differently.
Releases outside the window can still be installed by manual upload, and the selector says so.

Usage:
    mirror_releases.py --repo <owner/name> --site <dir> [--cache <dir>] [--count 5]
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from datetime import datetime, timezone

# Chip families as ESP Web Tools expects them, per site board id. These ids are those of HARDWARE
# in online/js/installer.js AND of matrix.env in build.yaml: all three must stay aligned.
CHIPS = {
    "esp32": "ESP32",
    "esp32psram": "ESP32",
    "esp32c3": "ESP32-C3",
    "esp32s3": "ESP32-S3",
    "esp32c6": "ESP32-C6",
    "esp32c5": "ESP32-C5",
    "box_wifi": "ESP32",
    "box_eth": "ESP32",
}

# Board renamed after publication: v2 and v3 assets up to beta.3 carry the old token.
RENAMED = {"esp32wrover": "esp32psram"}

# v3: ESPSomfyRTS_<tag>_factory_<board>.zip. The BOX marker may come before or after the board
# name: both forms exist in published releases.
RE_V3 = re.compile(r"^ESPSomfyRTS_.+_factory_(.+)\.zip$")

# v2: SomfyController.onboard.<carte>.bin.zip
RE_V2 = re.compile(r"^SomfyController\.onboard\.(.+)\.bin\.zip$")

RE_FS_LANGS = re.compile(r"^installer_.+_fs_langs\.json$")


def board_v3(name):
    m = RE_V3.match(name)
    if not m:
        return None
    rest = m.group(1)
    if "BOX_wifi" in rest:
        return "box_wifi"
    if "BOX_eth" in rest:
        return "box_eth"
    rest = RENAMED.get(rest, rest)
    return rest if rest in CHIPS else None


def board_v2(name):
    m = RE_V2.match(name)
    if not m:
        return None
    board = m.group(1)
    # esp32s3_4mb and esp32s3_8mb target the same site board with two flash sizes, and nothing
    # tells which one is connected: the 2.x ESP32-S3 stays on manual upload.
    board = RENAMED.get(board, board)
    return board if board in CHIPS else None


def major(tag):
    m = re.match(r"^v?(\d+)\.", tag)
    return int(m.group(1)) if m else 0


def version_key(tag):
    """Tag -> comparable tuple, to order the selector by version rather than by date.

    The most RECENT releases are kept, but listed from the HIGHEST version to the lowest.
    """
    m = re.match(r"v?(\d+)\.(\d+)\.(\d+)(?:-(alpha|beta|rc)\.?(\d*))?", tag)
    if not m:
        return (0,)
    rank = ("alpha", "beta", "rc").index(m[4]) + 1 if m[4] else 4
    return (int(m[1]), int(m[2]), int(m[3]), rank, int(m[5] or 0))


def list_releases(repo):
    """All published releases, most recent first."""
    out = subprocess.run(
        ["gh", "api", "--paginate", f"repos/{repo}/releases", "--jq",
         ".[] | {tag: .tag_name, nom: .name, draft: .draft, pre: .prerelease, "
         "date: .published_at, assets: [.assets[].name]}"],
        check=True, capture_output=True, text=True,
    ).stdout
    releases = [json.loads(l) for l in out.splitlines() if l.strip()]
    releases = [r for r in releases if not r["draft"] and r.get("date")]
    releases.sort(key=lambda r: r["date"], reverse=True)
    return releases


def download(repo, tag, asset, destination):
    subprocess.run(
        ["gh", "release", "download", tag, "--repo", repo, "--pattern", asset,
         "--dir", os.path.dirname(destination), "--clobber"],
        check=True, capture_output=True, text=True,
    )
    received = os.path.join(os.path.dirname(destination), asset)
    os.replace(received, destination)


def copy_languages(repo, release, cache_dir, site_dir):
    tag = release["tag"]
    desc_asset = next((a for a in release["assets"] if RE_FS_LANGS.match(a)), None)
    if not desc_asset:
        return None
    desc_file = os.path.join(cache_dir, "fs_langs.json")
    if not (os.path.exists(desc_file) and os.path.getsize(desc_file) > 0):
        download(repo, tag, desc_asset, desc_file)
    try:
        with open(desc_file, encoding="utf-8") as f:
            desc = json.load(f)
    except ValueError:
        print(f"::warning::{tag}: unreadable language descriptor, languages skipped.")
        return None
    assets = set(release["assets"])
    packs = {}
    for code, archives in sorted(desc.get("langs", {}).items()):
        if not archives or not all(a in assets for a in archives.values()):
            print(f"::warning::{tag}: incomplete language archives for '{code}', language skipped.")
            continue
        paths = {}
        for variant, asset in sorted(archives.items()):
            fname = os.path.join(cache_dir, f"fs_{code}_{variant}.zip")
            if os.path.exists(fname) and os.path.getsize(fname) > 0:
                state = "cache"
            else:
                download(repo, tag, asset, fname)
                state = f"{os.path.getsize(fname)} B"
            os.makedirs(os.path.join(site_dir, "fs"), exist_ok=True)
            shutil.copyfile(fname, os.path.join(site_dir, "fs", f"{code}_{variant}.zip"))
            paths[variant] = f"firmware/{tag}/fs/{code}_{variant}.zip"
            print(f"  {tag}/fs/{code}_{variant:4} <- {asset}  ({state})")
        packs[code] = paths
    if not packs:
        return None
    return {"offsets": desc.get("offsets", {}), "natives": desc.get("natives", {}), "packs": packs}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True)
    ap.add_argument("--site", required=True)
    ap.add_argument("--cache", default="")
    ap.add_argument("--count", type=int, default=5,
                    help="number of releases copied, from the most recent to the oldest")
    args = ap.parse_args()

    releases = list_releases(args.repo)
    if not releases:
        print("No published release: site published without images.")
        return 0

    # Most recent by publication DATE, whatever the line.
    kept = [r for r in releases if major(r["tag"]) >= 2][:args.count]
    kept_tags = {r["tag"] for r in kept}
    # Cache folder per tag AND publication date: otherwise a release deleted and republished under
    # the same tag would silently serve its old archives.
    def cache_dir_of(r):
        return r["tag"] + "@" + re.sub(r"[^0-9]", "", r["date"])
    kept_dirs = {cache_dir_of(r) for r in kept}

    cache = args.cache or tempfile.mkdtemp(prefix="mirror_releases-")
    os.makedirs(cache, exist_ok=True)

    # The cache is restored from one deployment to the next: without pruning it would keep the
    # versions that left the window forever.
    for old in os.listdir(cache):
        if old not in kept_dirs and os.path.isdir(os.path.join(cache, old)):
            shutil.rmtree(os.path.join(cache, old))
            print(f"cache: {old} pruned")

    versions = []
    for r in kept:
        tag = r["tag"]
        recognize = board_v3 if major(tag) >= 3 else board_v2
        found = {}
        for asset in r["assets"]:
            board = recognize(asset)
            if board and board not in found:
                found[board] = asset
        if not found:
            print(f"::warning::{tag}: no recognised image, version skipped.")
            continue

        cache_dir = os.path.join(cache, cache_dir_of(r))
        site_dir = os.path.join(args.site, "firmware", tag)
        os.makedirs(cache_dir, exist_ok=True)
        os.makedirs(site_dir, exist_ok=True)

        boards = {}
        for board, asset in sorted(found.items()):
            fname = os.path.join(cache_dir, f"{board}.zip")
            if os.path.exists(fname) and os.path.getsize(fname) > 0:
                state = "cache"
            else:
                download(args.repo, tag, asset, fname)
                state = f"{os.path.getsize(fname)} B"
            shutil.copyfile(fname, os.path.join(site_dir, f"{board}.zip"))
            # Path relative to the site ROOT, not to the index file: installer.js resolves it
            # against the root. A "../" here would leave the site's sub-path on github.io.
            boards[board] = f"firmware/{tag}/{board}.zip"
            print(f"  {tag}/{board:12s} <- {asset}  ({state})")

        # The TAG, not the release name: the name is free text and may differ from the version
        # it stands for. The tag is what the device compares with its own version.
        version = {
            "tag": tag,
            "majeur": major(tag),
            "prerelease": bool(r["pre"]),
            "cartes": boards,
        }
        languages = copy_languages(args.repo, r, cache_dir, site_dir)
        if languages:
            version["langues"] = languages
        versions.append(version)

    # The other releases still exist on GitHub: the selector greys them out, installable through
    # the upload button.
    versions.sort(key=lambda v: version_key(v["tag"]), reverse=True)

    manual = [
        {"tag": r["tag"], "majeur": major(r["tag"])}
        for r in releases if r["tag"] not in kept_tags and major(r["tag"]) >= 2
    ][:25]
    manual.sort(key=lambda v: version_key(v["tag"]), reverse=True)

    index = {
        "genere": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
        "puces": CHIPS,
        "versions": versions,
        "manuelles": manual,
    }
    os.makedirs(os.path.join(args.site, "manifests"), exist_ok=True)
    index_path = os.path.join(args.site, "manifests", "index.json")
    with open(index_path, "w", encoding="utf-8") as f:
        json.dump(index, f, indent=2, ensure_ascii=False)
    print(f"\n{len(versions)} version(s) copied, {len(manual)} for manual upload "
          f"-> {index_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
