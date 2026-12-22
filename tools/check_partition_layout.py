#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Build guard: a partition table cannot change without incrementing FW_PARTITION_LAYOUT
(src/ConfigSettings.h).

FW_PARTITION_LAYOUT is copied into FW_IMAGE_MARKER, the marker every firmware embeds and that
/updateFirmware looks for in received images (see WebSystem::fwScanChunk). It stops a manual
upload of a binary built for ANOTHER table, e.g. a renamed v2.x.x whose offsets differ and which
would leave the device unrecoverable without USB. The number and the .csv files are two halves of
one hand-maintained contract, so the build fails when they disagree.

Updating after a table change
-----------------------------
1. Edit the partitions_*.csv file(s).
2. Increment FW_PARTITION_LAYOUT in src/ConfigSettings.h.
3. Run a build (or this script by hand): it fails and prints the new fingerprint.
4. Add that fingerprint to KNOWN_LAYOUTS below, with a comment describing the table.

A table changed WITHOUT a new number fails too: two firmwares would carry the same marker while
expecting different offsets.
"""

import glob
import hashlib
import os
import re
import sys

# Fingerprint of ALL tables together, per generation. A binary does not know which table it will
# land on, so the marker must change as soon as any of them changes.
KNOWN_LAYOUTS = {
    # 1 = app0/app1 0x1B0000, spiffs 0x370000/0x80000 (v2.x.x: app0 0x180000, spiffs
    #     0x310000/0x0E0000), plus partitions_custom8mb.csv.
    1: "bdb0c709ec755889",
    # 2 = same offsets as 1, 4 MB table only (no 8 MB variant), ESP32-S3 included.
    2: "bb5980e9e5205c96",
    # 3 = common table as 2, plus partitions_custom_c6_4mb.csv for the ESP32-C6
    #     (app0/app1 0x1C0000, spiffs 384 KB).
    3: "080df05860b2b23c",
    # 4 = common table as 3; the C6 uses partitions_custom_c6_8mb.csv only (app0/app1 0x300000,
    #     spiffs 0x1E0000, total 0x800000).
    4: "ed79c44a46ef264f",
    # 5 = 4 MB: app0/app1 0x1C0000, cfg 128 KB (shades.cfg, schedules.cfg) then spiffs 256 KB.
    #     C6 8 MB: spiffs 0x1C0000, plus cfg.
    5: "921af3f42c39a125",
    # 6 = single table for all chips, C6 included: rescue firmware in factory (0x10000, size
    #     0x130000), one app slot app0 (0x140000, size 0x250000); cfg, spiffs, coredump as in 5.
    6: "077438c0524e2666",
}

CSV_GLOB = "partitions_*.csv"
HEADER = os.path.join("src", "ConfigSettings.h")


def normalized_digest(project_dir):
    """Fingerprint that ignores comments, spacing and the case of offsets.

    Only a real change of name, type, offset or size counts. The .csv file name is part of the
    fingerprint: renaming a file changes it.
    """
    parts = []
    for path in sorted(glob.glob(os.path.join(project_dir, CSV_GLOB))):
        rows = []
        with open(path, "r", encoding="utf-8") as f:
            for line in f:
                line = line.split("#", 1)[0].strip()
                if not line:
                    continue
                rows.append(",".join(c.strip().lower() for c in line.split(",")))
        parts.append(os.path.basename(path) + "\n" + "\n".join(rows))
    if not parts:
        return None
    blob = "\n--\n".join(parts).encode("utf-8")
    return hashlib.sha256(blob).hexdigest()[:16]


def declared_layout(project_dir):
    path = os.path.join(project_dir, HEADER)
    try:
        with open(path, "r", encoding="utf-8") as f:
            src = f.read()
    except OSError:
        return None
    m = re.search(r"^\s*#define\s+FW_PARTITION_LAYOUT\s+(\d+)", src, re.M)
    return int(m.group(1)) if m else None


def fail(msg):
    print("\n" + "=" * 78)
    print("[partitions] BUILD STOPPED")
    print(msg.rstrip())
    print("=" * 78 + "\n")
    sys.exit(1)


def check(project_dir):
    layout = declared_layout(project_dir)
    if layout is None:
        fail("  FW_PARTITION_LAYOUT not found in %s.\n"
             "  This number feeds FW_IMAGE_MARKER, which protects /updateFirmware against images\n"
             "  built for another partition table." % HEADER)

    digest = normalized_digest(project_dir)
    if digest is None:
        fail("  No %s file found at the project root." % CSV_GLOB)

    expected = KNOWN_LAYOUTS.get(layout)
    if expected is None:
        fail("  FW_PARTITION_LAYOUT is %d, but this generation is not registered.\n"
             "  Fingerprint of the current tables: %s\n\n"
             "  Add this line to KNOWN_LAYOUTS (check_partition_layout.py):\n"
             "      %d: \"%s\",\n" % (layout, digest, layout, digest))

    if digest != expected:
        fail("  The partition tables changed but FW_PARTITION_LAYOUT did not.\n\n"
             "      declared generation : %d\n"
             "      expected fingerprint: %s\n"
             "      current fingerprint : %s\n\n"
             "  Two firmwares would carry the same marker while expecting different offsets,\n"
             "  and /updateFirmware would accept an incompatible image.\n\n"
             "  If the change is INTENTIONAL and incompatible:\n"
             "    1. increment FW_PARTITION_LAYOUT in %s\n"
             "    2. run the build again, it will print the new fingerprint to register\n\n"
             "  If it is not, revert the .csv change."
             % (layout, expected, digest, HEADER))

    print("[partitions] generation %d, tables OK (%s)" % (layout, digest))


# --- PlatformIO entry point (pre:) ------------------------------------------------------------
# Outside SCons, running the script by hand checks without a build.
try:
    from SCons.Script import Import  # noqa: F401

    Import("env")
    check(env.subst("$PROJECT_DIR"))  # noqa: F821
except ImportError:
    if __name__ == "__main__":
        check(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
