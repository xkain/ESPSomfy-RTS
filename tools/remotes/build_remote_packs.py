# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Build the remotes published in the catalogue (remotes contract v1).

Source: remotes/src/<id>/remote.json (metadata, keys) + remote.svg (drawing).
Output: remotes/<id>.json, the file the UI downloads, and remotes/manifest.json.

The whitelists copy RC_TAGS / RC_ATTRS from data-dev/js/76-remotes.js: a pack the browser would
reject must not be published. The two remotes built into 76-remotes.js are compared with their
source so they do not drift.

Usage: python3 tools/remotes/build_remote_packs.py
"""
import gzip
import json
import os
import re
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "remotes", "src")
OUT = os.path.join(ROOT, "remotes")
ENGINE = os.path.join(ROOT, "data-dev", "js", "76-remotes.js")
MAX_GZ = 16 * 1024
CONTRACT = 1

TAGS = {"svg", "defs", "g", "path", "rect", "circle", "ellipse", "line", "polyline", "polygon",
        "linearGradient", "radialGradient", "stop", "pattern", "clipPath", "mask", "use"}
ATTRS = {"id", "href", "viewBox", "preserveAspectRatio", "transform", "d",
         "x", "y", "x1", "y1", "x2", "y2", "cx", "cy", "r", "rx", "ry", "fx", "fy", "width", "height", "points",
         "fill", "fill-opacity", "fill-rule", "stroke", "stroke-width", "stroke-opacity", "stroke-linecap",
         "stroke-linejoin", "stroke-dasharray", "stroke-dashoffset", "stroke-miterlimit", "opacity", "clip-path",
         "clip-rule", "mask", "offset", "stop-color", "stop-opacity", "gradientUnits", "gradientTransform",
         "spreadMethod", "patternUnits", "patternContentUnits", "patternTransform", "clipPathUnits", "maskUnits",
         "maskContentUnits", "color", "data-key", "data-press", "data-led", "data-knob", "data-travel", "data-ribs"}
PRESS_CMDS = {"up", "down", "my", "toggle", "stop", "favorite", "Prog"}
WHEEL_CMDS = {"StepUp", "StepDown"}
SWITCH_CMDS = {"SunFlag", "Flag"}
SWITCH_STATES = {"sunFlag"}
WHEN = {"sunSensor", "tiltMy", "bits80"}
NS = "{http://www.w3.org/2000/svg}"


def check_svg(svg):
    try:
        root = ET.fromstring(svg)
    except ET.ParseError as e:
        return [f"unreadable SVG ({e})"], set()
    errs, keys = [], set()
    if root.tag != NS + "svg" or "viewBox" not in root.attrib:
        errs.append("expected an <svg> root with a viewBox")
    for el in root.iter():
        tag = el.tag.replace(NS, "")
        if tag not in TAGS:
            errs.append(f"element <{tag}>")
        for name, val in el.attrib.items():
            name = name.replace("{http://www.w3.org/1999/xlink}", "xlink:")
            if name not in ATTRS:
                errs.append(f"attribute {name} on <{tag}>")
            if name == "href" and not re.fullmatch(r"#[\w-]+", val):
                errs.append(f"external href {val}")
            if re.search(r"url\(", re.sub(r"url\(#[\w-]+\)", "", val), re.I):
                errs.append(f"external url() in {name}")
        if "data-key" in el.attrib:
            keys.add(el.attrib["data-key"])
    return errs, keys


def check_keys(meta, drawn):
    errs, declared = [], set()
    for k in meta.get("keys", []):
        key, does = k.get("key"), k.get("does")
        declared.add(key)
        if does == "press":
            ok = k.get("cmd") in PRESS_CMDS
        elif does == "wheel":
            ok = k.get("up", "StepUp") in WHEEL_CMDS and k.get("down", "StepDown") in WHEEL_CMDS
        elif does == "switch":
            ok = k.get("on") in SWITCH_CMDS and k.get("off") in SWITCH_CMDS and k.get("state") in SWITCH_STATES
        else:
            ok = False
        if not ok:
            errs.append(f"key {key}: behaviour or command outside the contract")
        if "when" in k and k["when"] not in WHEN:
            errs.append(f"key {key}: unknown condition {k['when']}")
    errs += [f"data-key={k} has no entry in keys" for k in sorted(drawn - declared)]
    errs += [f"key {k} missing from the drawing" for k in sorted(declared - drawn)]
    return errs


def check_builtins(packs):
    src = open(ENGINE, encoding="utf-8").read()
    errs = []
    for m in re.finditer(r'^remotePacks\.builtin\["([\w-]+)"\] = (.*);$', src, re.M):
        pid, inline = m.group(1), json.loads(m.group(2))
        if pid not in packs:
            errs.append(f"{pid} built into 76-remotes.js but missing or rejected in remotes/src")
            continue
        drift = [k for k in ("svg", "keys", "fits", "height", "shadow") if inline.get(k) != packs[pid].get(k)]
        if drift:
            errs.append(f"{pid}: 76-remotes.js differs from the source ({', '.join(drift)})")
    return errs


def main():
    manifest = {"contract": CONTRACT, "remotes": {}}
    packs, failed = {}, False
    for pid in sorted(os.listdir(SRC)):
        d = os.path.join(SRC, pid)
        if not os.path.isdir(d):
            continue
        with open(os.path.join(d, "remote.json"), encoding="utf-8") as f:
            meta = json.load(f)
        with open(os.path.join(d, "remote.svg"), encoding="utf-8") as f:
            svg = re.sub(r">\s+<", "><", f.read().strip())
        errs = []
        if meta.get("id") != pid or meta.get("contract") != CONTRACT or not re.fullmatch(r"[a-z0-9-]{1,32}", pid):
            errs.append("id or contract inconsistent with the folder")
        svg_errs, drawn = check_svg(svg)
        errs += svg_errs + check_keys(meta, drawn)
        pack = dict(meta, svg=svg)
        body = json.dumps(pack, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        gz = len(gzip.compress(body, 9))
        if gz > MAX_GZ:
            errs.append(f"{gz} gzipped bytes, above the {MAX_GZ} limit")
        if errs:
            failed = True
            for e in errs:
                print(f"[remotes] {pid}: {e}")
            continue
        packs[pid] = pack
        with open(os.path.join(OUT, pid + ".json"), "wb") as f:
            f.write(body)
        manifest["remotes"][pid] = {k: meta[k] for k in ("name", "author", "version", "fits") if k in meta}
        manifest["remotes"][pid]["size"] = gz
        print(f"[remotes] {pid:<18} {len(body):>6} -> {gz:>5} gzipped bytes")
    for e in check_builtins(packs):
        print(f"[remotes] {e}")
        failed = True
    with open(os.path.join(OUT, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2)
        f.write("\n")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
