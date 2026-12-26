#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Publish the update catalogue on the Pages site: ota/index.json, the application images and
the release notes.

The device downloads nothing itself (no TLS client): the browser (Firmware page) or Home Assistant
reads this catalogue, fetches the board's image and posts it to /updateFirmware with its hash.
GitHub Releases assets cannot be read by a browser (no Access-Control-Allow-Origin, see
mirror_releases.py), so the images are copied here, where Pages serves "*".

Only the APPLICATION image is copied (ESPSomfyRTS_<tag>_ota_<board>.bin): the UI is compiled into
it, and an update only writes the inactive app slot.

For each image: size, SHA-256 (checked by the device before making it bootable) and partition
table generation, read from the marker every firmware carries (ESPSomfyRTS-PART/<n>/, see
FW_IMAGE_MARKER). An image without the marker cannot be installed through /updateFirmware: it is
not published.

ota/index.json format (paths relative to this file):
    {"genere": "...", "versions": [
        {"tag": "v3.0.1", "name": "...", "prerelease": false, "dev": false, "date": "...",
         "layout": 5, "notes": "notes/v3.0.1.md",
         "boards": {"esp32": {"path": "v3.0.1/esp32.bin", "size": 1440425, "sha256": "..."}}}]}

Usage:
    mirror_ota.py --repo <owner/name> --site <dir> [--cache <dir>] [--count 5]
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from datetime import datetime, timezone

DEV_TAG = "dev"
# _firmware_ = naming used by the first v3 releases; without it those tags would silently drop
# out of the catalogue.
RE_FIRMWARE = re.compile(r"^ESPSomfyRTS_.+_(?:ota|firmware)_(.+)\.bin$")
RE_MARKER = re.compile(rb"ESPSomfyRTS-PART/(\d+)/")
# Rescue firmware of each board: published next to the ota image, listed in boards[c]["install"]
# with the id embedded in the image (hash of its sources, see install/main_contract.py).
RE_INSTALL = re.compile(r"^ESPSomfyRTS_.+_rescue_(.+)\.bin$")
RE_INSTALL_ID = re.compile(rb"ESPSomfyRTS-INSTALL/([0-9a-f]{12})(?:/([0-9.]+\+?))?")
BOARDS = {"esp32", "esp32psram", "esp32c3", "esp32s3", "esp32c6", "esp32c5"}
# Board renamed after publication: assets up to v3.0.0-beta.3 carry the old token.
RENAMED = {"esp32wrover": "esp32psram"}


def board(name, pattern=RE_FIRMWARE):
    """Catalogue board key, the same as the web installer's (box_eth, box_wifi)."""
    m = pattern.match(name)
    if not m:
        return None
    rest = m.group(1)
    if "BOX_wifi" in rest:
        return "box_wifi"
    if "BOX_eth" in rest:
        return "box_eth"
    rest = RENAMED.get(rest, rest)
    return rest if rest in BOARDS else None


def version_key(tag):
    m = re.match(r"v?(\d+)\.(\d+)\.(\d+)(?:-(alpha|beta|rc)\.?(\d*))?", tag)
    if not m:
        return (0,)
    rank = ("alpha", "beta", "rc").index(m[4]) + 1 if m[4] else 4
    return (int(m[1]), int(m[2]), int(m[3]), rank, int(m[5] or 0))


def prune(directory, base, keep):
    """Remove the cached copies of `base` other than `garde` (older dates of the same asset)."""
    for name in os.listdir(directory):
        if name != keep and re.fullmatch(re.escape(base) + r"-\d*\.bin", name):
            os.remove(os.path.join(directory, name))


def list_releases(repo):
    out = subprocess.run(
        ["gh", "api", "--paginate", f"repos/{repo}/releases", "--jq",
         ".[] | {tag: .tag_name, nom: .name, draft: .draft, pre: .prerelease, "
         "date: .published_at, notes: .body, assets: [.assets[] | {name, updated_at}]}"],
        check=True, capture_output=True, text=True,
    ).stdout
    releases = [json.loads(l) for l in out.splitlines() if l.strip()]
    # Kept although drafts: the dev build, and a pre-release older than a published v3 (withdrawn to
    # leave v2.6.x devices their stable release in view). A newer draft is one being prepared.
    newest = max((version_key(r["tag"]) for r in releases if not r["draft"]), default=(0,))
    releases = [r for r in releases if r["tag"] == DEV_TAG or (not r["draft"] and r.get("date"))
                or (r["draft"] and r["pre"] and (3,) <= version_key(r["tag"]) < newest)]
    for r in releases:
        r["date"] = r.get("date") or max([a.get("updated_at") or "" for a in r["assets"]], default="")
    releases.sort(key=lambda r: r.get("date") or "", reverse=True)
    return releases


def download(repo, tag, asset, destination):
    subprocess.run(
        ["gh", "release", "download", tag, "--repo", repo, "--pattern", asset,
         "--dir", os.path.dirname(destination), "--clobber"],
        check=True, capture_output=True, text=True,
    )
    os.replace(os.path.join(os.path.dirname(destination), asset), destination)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True)
    ap.add_argument("--site", required=True)
    ap.add_argument("--cache", default="")
    ap.add_argument("--count", type=int, default=5)
    ap.add_argument("--pre", type=int, default=3)
    args = ap.parse_args()

    releases = list_releases(args.repo)
    # v3 and later only, BEFORE counting: v2 releases have no image here, and in the same repository
    # they would take the places of the v3 ones.
    non_dev = [r for r in releases if r["tag"] != DEV_TAG and version_key(r["tag"])[0] >= 3]
    stable = [r for r in non_dev if not r["pre"]][:args.count]
    pre = [r for r in non_dev if r["pre"]][:args.pre]
    dev = [r for r in releases if r["tag"] == DEV_TAG][:1]
    kept = stable + pre + dev

    root = os.path.join(args.site, "ota")
    os.makedirs(os.path.join(root, "notes"), exist_ok=True)
    cache = args.cache or tempfile.mkdtemp(prefix="mirror_ota-")
    os.makedirs(cache, exist_ok=True)
    for old in os.listdir(cache):
        if old not in {r["tag"] for r in kept} and os.path.isdir(os.path.join(cache, old)):
            shutil.rmtree(os.path.join(cache, old))

    versions = []
    for r in kept:
        tag = r["tag"]
        boards = {}
        layout = None
        for a in r["assets"]:
            c = board(a["name"])
            if not c or c in boards:
                continue
            # The dev pre-release is republished on every push under the same tag: the asset
            # date goes into the cache file name, otherwise the cached copy would never refresh.
            stamp = re.sub(r"[^0-9]", "", a.get("updated_at") or "")
            cache_file = os.path.join(cache, tag, f"{c}-{stamp}.bin")
            os.makedirs(os.path.dirname(cache_file), exist_ok=True)
            prune(os.path.dirname(cache_file), c, os.path.basename(cache_file))
            if not (os.path.exists(cache_file) and os.path.getsize(cache_file) > 0):
                download(args.repo, tag, a["name"], cache_file)
            with open(cache_file, "rb") as f:
                data = f.read()
            m = RE_MARKER.search(data)
            if not m:
                print(f"  {tag}/{c}: no partition table marker, image skipped")
                continue
            lay = int(m.group(1))
            if layout is not None and lay != layout:
                print(f"::warning::{tag}: partition table generation differs between boards ({layout}/{lay})")
            layout = lay if layout is None else layout
            directory = os.path.join(root, tag)
            os.makedirs(directory, exist_ok=True)
            with open(os.path.join(directory, f"{c}.bin"), "wb") as f:
                f.write(data)
            boards[c] = {
                "path": f"{tag}/{c}.bin",
                "size": len(data),
                "sha256": hashlib.sha256(data).hexdigest(),
                "layout": lay,
            }
            print(f"  {tag}/{c:12s} {len(data)} B, table {lay}")
        for a in r["assets"]:
            c = board(a["name"], RE_INSTALL)
            if not c or c not in boards or "install" in boards[c]:
                continue
            stamp = re.sub(r"[^0-9]", "", a.get("updated_at") or "")
            cache_file = os.path.join(cache, tag, f"{c}-install-{stamp}.bin")
            prune(os.path.dirname(cache_file), f"{c}-install", os.path.basename(cache_file))
            if not (os.path.exists(cache_file) and os.path.getsize(cache_file) > 0):
                download(args.repo, tag, a["name"], cache_file)
            with open(cache_file, "rb") as f:
                data = f.read()
            m = RE_INSTALL_ID.search(data)
            if not m:
                print(f"  {tag}/{c}: rescue firmware without id, skipped")
                continue
            with open(os.path.join(root, tag, f"{c}-install.bin"), "wb") as f:
                f.write(data)
            boards[c]["install"] = {
                "path": f"{tag}/{c}-install.bin",
                "size": len(data),
                "sha256": hashlib.sha256(data).hexdigest(),
                "id": m.group(1).decode(),
                "ver": (m.group(2) or b"").decode(),
            }
            print(f"  {tag}/{c:12s} rescue firmware {m.group(2).decode() if m.group(2) else '?'} {m.group(1).decode()}")
        if not boards:
            continue
        notes = f"notes/{tag}.md"
        with open(os.path.join(root, notes), "w", encoding="utf-8") as f:
            f.write(r.get("notes") or "")
        # The dev pre-release is edited in place and keeps its first publication date: use the
        # date of its assets, the only one that tells when the build was made.
        date = r["date"]
        if tag == DEV_TAG:
            date = max([a.get("updated_at") or "" for a in r["assets"]] + [date or ""])
        versions.append({
            "tag": tag,
            "name": r.get("nom") or tag,
            "prerelease": bool(r["pre"]),
            "dev": tag == DEV_TAG,
            "date": date,
            "layout": layout,
            "notes": notes,
            "boards": boards,
        })

    # Dev first, then from the highest version to the lowest.
    versions.sort(key=lambda v: (v["dev"], version_key(v["tag"])), reverse=True)
    index = {
        "genere": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
        "versions": versions,
    }
    with open(os.path.join(root, "index.json"), "w", encoding="utf-8") as f:
        json.dump(index, f, indent=2, ensure_ascii=False)
    print(f"\n{len(versions)} version(s) in the OTA catalogue -> {os.path.join(root, 'index.json')}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
