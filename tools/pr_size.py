#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Flash and RAM of each board in a pull request, against its target branch.

    pr_size.py measure BOARD PR_LOG BASE_LOG > size.json    from the output of two `pio run`
    pr_size.py report DIR TARGET BASE_SHA PR_SHA > report.md

`measure` runs in each board job of build.yaml; BASE_LOG may be missing or hold a failed build.
`report` reads every size.json under DIR. It also runs with a write token in pr-size-comment.yaml,
on files a pull request produced: only known boards and plain integers are kept.

The first line of the report is a hidden marker: the comment that holds it is updated instead of
adding one at each push.
"""
import json
import re
import sys
from pathlib import Path

MARKER = "<!-- espsomfy-size-report -->"
THRESHOLD = 1.0  # %: about 16 KB of flash
BOARDS = ["ESP32", "ESP32 + PSRAM", "ESP32C3", "ESP32S3", "ESP32C6", "ESP32C5", "BOX-Wifi", "BOX-Ethernet"]
LINE = re.compile(r"^(RAM|Flash):.*\(used (\d+) bytes from (\d+) bytes\)", re.M)


def read_log(path):
    try:
        text = Path(path).read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    found = {k.lower(): [int(used), int(total)] for k, used, total in LINE.findall(text)}
    return found if len(found) == 2 else None


def measure(board, pr_log, base_log):
    pr = read_log(pr_log)
    if pr is None:
        sys.exit(f"[size] no RAM/Flash lines in {pr_log}")
    print(json.dumps({"board": board, "pr": pr, "base": read_log(base_log)}))


def clean(side):
    """{'ram': (used, total), 'flash': (used, total)}, or None if anything else was given."""
    try:
        out = {k: (side[k][0], side[k][1]) for k in ("ram", "flash")}
    except (TypeError, KeyError, IndexError):
        return None
    ok = all(type(n) is int and 0 < n < 1 << 32 for pair in out.values() for n in pair)
    return out if ok else None


def load(directory):
    sizes = {}
    for path in Path(directory).rglob("size.json"):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if not isinstance(data, dict) or data.get("board") not in BOARDS:
            continue
        pr = clean(data.get("pr"))
        if pr:
            sizes[data["board"]] = (pr, clean(data.get("base")))
    return sizes


def change(base, pr):
    if base is None:
        return "not measured"
    delta = pr - base
    if delta == 0:
        return "➡️ no change"
    pct = delta / base * 100
    if delta > 0:
        icon = "📈 🚨" if pct > THRESHOLD else "📈 🔸"
    else:
        icon = "📉 🎉" if -pct > THRESHOLD else "📉 ✅"
    return f"{icon} {delta:+,} ({pct:+.2f}%)"


def table(sizes, kind, target):
    out = [f"| | `{target}` | This PR | Change | Used |", "|---|---:|---:|---:|---:|"]
    for board in BOARDS:
        if board not in sizes:
            continue
        pr, base = sizes[board]
        used, total = pr[kind]
        old = base[kind][0] if base else None
        out.append(f"| {board} | {'—' if old is None else f'{old:,}'} | {used:,} | {change(old, used)} | {used / total:.1%} |")
    return out


def verdict(sizes, target):
    deltas = [(pr[k][0] - base[k][0], base[k][0]) for pr, base in sizes.values() if base for k in ("flash", "ram")]
    if not deltas:
        return f"ℹ️ `{target}` could not be measured: the sizes of this PR are shown alone."
    if any(d / b * 100 > THRESHOLD for d, b in deltas):
        return f"🚨 **More than {THRESHOLD:g}% larger** than `{target}` on at least one board."
    if any(d > 0 for d, _ in deltas):
        return f"🔸 Slightly larger than `{target}` (less than {THRESHOLD:g}%)."
    if any(d < 0 for d, _ in deltas):
        return f"✅ Smaller than `{target}`."
    return f"➡️ Same size as `{target}`."


def report(directory, target, base_sha, pr_sha):
    sizes = load(directory)
    if not sizes:
        sys.exit(f"[size] no usable size.json under {directory}")
    out = [MARKER, "## 📊 Firmware size", "", verdict(sizes, target), ""]
    missing = [b for b in BOARDS if b not in sizes]
    if missing:
        out += ["⚠️ No figures for: " + ", ".join(missing) + ".", ""]
    out += ["### Flash", "", *table(sizes, "flash", target), "", "### RAM", "", *table(sizes, "ram", target), ""]
    out.append(f"<sub>In bytes. `{target}` at {base_sha[:8]} against this PR merged into it ({pr_sha[:8]}). "
               "Flash: share of the application partition. RAM: static only, what is allocated at run time "
               "is not counted.</sub>")
    print("\n".join(out))


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    args = sys.argv[1:]
    if len(args) == 4 and args[0] == "measure":
        measure(*args[1:])
    elif len(args) == 5 and args[0] == "report":
        report(*args[1:])
    else:
        sys.exit(__doc__)
