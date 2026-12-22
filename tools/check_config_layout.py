#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Build guard: checks that every shades.cfg and schedules.cfg record is READ exactly as it is WRITTEN, and that its
declared size matches what the code actually writes.

ConfigFile records are FIXED-WIDTH fields separated by a delimiter. The write side, the read side
and the *_REC_SIZE macro are three hand-maintained halves of one contract. A field added on one
side only shifts everything after it, and the device restarts on an unreadable configuration.

What is checked, for each record
--------------------------------
1. The SEQUENCE of written fields matches the sequence of read fields, type by type and size by
   size, for a file written at the current firmware version.
2. The sum of those fields equals the matching *_REC_SIZE macro.

Check 1 matters most. A wrong macro is caught at run time by the drain to CFG_REC_END at the end
of readXxxRecord; a shifted sequence never is.

Each primitive's width comes from ConfigFile.cpp: writeString(val, len) writes len-1 padded
characters then a separator, i.e. len bytes. Integers go through a fixed-width buffer
(writeUInt8 -> 4, writeUInt16 -> 6, writeUInt32 -> 11, writeBool -> 6...), floats take
8 + precision.

When it fails
-------------
- sequences differ -> a field was added, removed or moved on one side only. Bring both functions
  back in step, in the SAME order.
- size differs -> copy the computed value printed by the script into the macro.

NOT checked: that read fields land in the right members. Two consecutive uint8_t swapped pass this
test and are still a regression; only reloading a real configuration after a restart shows it.
"""

import os
import re
import sys

SOURCE = os.path.join("src", "ConfigFile.cpp")
HEADERS = [os.path.join("src", "somfy", "Somfy.h"), os.path.join("src", "Schedule.h"), os.path.join("src", "Scene.h")]

# Width written by each primitive, separator included (see ConfigFile::writeXxx).
FIXED = {"UInt8": 4, "Int8": 5, "Int16": 7, "UInt16": 6, "UInt32": 11, "Bool": 6}

# Checked records: size macro, the two functions that must stay in step, and the macro holding
# the file version the read side is evaluated at.
# `for` loops are unrolled; their bound is resolved from the headers' #defines.
RECORDS = [
    ("SHADE_REC_SIZE", "writeShadeRecord", "readShadeRecord", "SHADE_HDR_VER"),
    ("ROOM_REC_SIZE", "writeRoomRecord", "readRoomRecord", "SHADE_HDR_VER"),
    ("GROUP_REC_SIZE", "writeGroupRecord", "readGroupRecord", "SHADE_HDR_VER"),
    ("SCHEDULE_REC_SIZE", "writeScheduleRecord", "readScheduleRecord", "SCHEDULE_HDR_VER"),
    ("SCENE_REC_SIZE", "writeSceneRecord", "readSceneRecord", "SCENE_HDR_VER"),
]


def _constants(project_dir):
    """Integer #define values from the headers, used to resolve loop bounds."""
    out = {}
    for rel in HEADERS:
        path = os.path.join(project_dir, rel)
        if not os.path.exists(path):
            continue
        with open(path, encoding="utf-8") as fh:
            for name, val in re.findall(r"#define\s+(\w+)\s+(\d+)\b", fh.read()):
                out.setdefault(name, int(val))
    return out


def _string_widths(project_dir):
    """Width of char arrays, used to resolve sizeof(x->name)."""
    widths = {}
    for rel in HEADERS:
        path = os.path.join(project_dir, rel)
        if not os.path.exists(path):
            continue
        with open(path, encoding="utf-8") as fh:
            for name, size in re.findall(r"char\s+(\w+)\s*\[\s*(\d+)\s*\]", fh.read()):
                widths.setdefault(name, int(size))
    return widths


def _cost(kind, line, widths):
    if kind == "String":
        m = re.search(r"sizeof\(\s*\w+->(\w+)\s*\)", line)
        if m and m.group(1) in widths:
            return widths[m.group(1)]
        m = re.search(r",\s*(\d+)\s*[,)]", line)
        if m:
            return int(m.group(1))
        raise ValueError("unresolved string width: %s" % line.strip())
    if kind == "Float":
        m = re.search(r",\s*(\d+)\s*[,)]", line)
        return 8 + (int(m.group(1)) if m else 5)
    if kind not in FIXED:
        raise ValueError("unknown primitive: %s" % kind)
    return FIXED[kind]


def _body(source, fn):
    m = re.search(r"bool (?:Shade)?ConfigFile::%s\([^)]*\) \{(.*?)\n\}" % fn, source, re.S)
    if not m:
        raise ValueError("function not found: %s" % fn)
    return m.group(1)


def _fields(body, verb, version, consts, widths):
    """(type, size) sequence of the fields, in the order they land in the file."""
    out = []
    skip_block = 0        # brace depth of a skipped version branch
    skip_next = False     # version guard without braces: the next line belongs to it
    dead_block = 0        # "cleared record" branch, write side
    loop = None           # (factor, opening depth) of the current loop
    depth = 0

    for line in body.split("\n"):
        st = line.strip()
        opens, closes = st.count("{"), st.count("}")

        # "Cleared record" branch: same fields, same sizes, do not count them twice.
        if verb == "write" and dead_block == 0 and st.startswith("else {"):
            dead_block = 1
            depth += opens - closes
            continue
        if dead_block:
            dead_block += opens - closes
            depth += opens - closes
            if dead_block <= 0:
                dead_block = 0
            continue

        if skip_block:
            skip_block += opens - closes
            depth += opens - closes
            if skip_block <= 0:
                skip_block = 0
            continue
        if skip_next:
            skip_next = False
            depth += opens - closes
            continue

        if verb == "read":
            m = re.search(r"this->header\.version\s*(<=|>=|==|!=|<|>)\s*(\d+)", st)
            if m and st.startswith("if("):
                op, ref = m.group(1), int(m.group(2))
                keep = {"<": version < ref, "<=": version <= ref,
                        ">=": version >= ref, ">": version > ref,
                        "==": version == ref, "!=": version != ref}[op]
                if not keep:
                    if st.endswith("{"):
                        skip_block = 1
                        depth += opens - closes
                    elif re.search(r"\)\s*\S", st):
                        pass          # statement on the same line: nothing more to skip
                    else:
                        skip_next = True
                    continue

        # Loop: everything inside it is written once per iteration.
        m = re.match(r"for\s*\([^;]*;[^<]*<\s*(\w+)\s*;", st)
        if m and loop is None:
            bound = m.group(1)
            if bound.isdigit():
                loop = (int(bound), depth)
            elif bound in consts:
                loop = (consts[bound], depth)
            else:
                raise ValueError("unresolved loop bound: %s" % bound)

        repeat = loop[0] if loop else 1
        for mm in re.finditer(r"this->%s(\w+)\(" % verb, st):
            kind = mm.group(1)
            if kind not in FIXED and kind not in ("Float", "String"):
                continue
            for _ in range(repeat):
                out.append((kind, _cost(kind, st, widths)))

        depth += opens - closes
        if loop and depth <= loop[1]:
            loop = None
    return out


def check(project_dir):
    path = os.path.join(project_dir, SOURCE)
    with open(path, encoding="utf-8") as fh:
        source = fh.read()

    widths = _string_widths(project_dir)
    consts = _constants(project_dir)
    errors, summary = [], []

    for macro, wfn, rfn, ver_macro in RECORDS:
        m = re.search(r"#define %s\s+(\d+)" % macro, source)
        v = re.search(r"#define %s\s+(\d+)" % ver_macro, source)
        if not m or not v:
            errors.append("%s: macro not found in %s" % (macro if not m else ver_macro, SOURCE))
            continue
        declared, version = int(m.group(1)), int(v.group(1))
        try:
            written = _fields(_body(source, wfn), "write", version, consts, widths)
            read = _fields(_body(source, rfn), "read", version, consts, widths)
        except ValueError as exc:
            errors.append("%s: %s" % (macro, exc))
            continue

        total = sum(n for _, n in written)
        if written != read:
            idx = next(i for i in range(max(len(written), len(read)))
                       if (written[i] if i < len(written) else None)
                       != (read[i] if i < len(read) else None))
            fmt = lambda seq, i: "%s(%d)" % seq[i] if i < len(seq) else "— missing —"
            errors.append(
                "%s: %s and %s diverge at field #%d\n"
                "      written: %s\n"
                "      read   : %s\n"
                "      (%d fields written, %d read)"
                % (macro, wfn, rfn, idx, fmt(written, idx), fmt(read, idx),
                   len(written), len(read)))
        elif total != declared:
            errors.append(
                "%s: the macro declares %d bytes, the code writes %d\n"
                "      -> set the macro to %d in %s"
                % (macro, declared, total, total, SOURCE))
        else:
            summary.append("%s=%d (%d fields, v%d)" % (macro, total, len(written), version))

    if errors:
        sys.stderr.write(
            "\n==============================================================================\n"
            "[config] BUILD STOPPED -- %d problem(s) in the configuration file layout\n\n"
            % len(errors))
        for err in errors:
            sys.stderr.write("  - %s\n" % err)
        sys.stderr.write(
            "\n  A field added on one side only shifts everything after it: the device\n"
            "  restarts on an unreadable configuration. Details at the top of\n"
            "  tools/check_config_layout.py.\n"
            "==============================================================================\n\n")
        sys.exit(1)

    print("[config] shades.cfg/schedules.cfg OK: %s" % ", ".join(summary))


# --- PlatformIO entry point (pre:) ------------------------------------------------------------
# Outside SCons, running the script by hand checks without a build.
try:
    from SCons.Script import Import  # noqa: F401

    Import("env")
    check(env.subst("$PROJECT_DIR"))  # noqa: F821
except ImportError:
    if __name__ == "__main__":
        check(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
