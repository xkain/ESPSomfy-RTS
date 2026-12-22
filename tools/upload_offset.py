# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
PlatformIO upload (VS Code button): writes the image to the partition named by
board_build.app_partition_name, at the address read from the partition table.

Neither platform does it alone: espressif32@6.8.1 always writes at 0x10000 (the rescue firmware),
and pioarduino (C6) always writes to ota_0 (the main firmware).
"""
import csv

Import("env")  # noqa: F821

name = env.BoardConfig().get("build.app_partition_name", "")  # noqa: F821
table = env.subst("$PARTITIONS_TABLE_CSV")  # noqa: F821
offset = None
with open(table, encoding="utf-8") as f:
    for row in csv.reader(f):
        if len(row) >= 5 and row[0].strip() == name:
            offset = row[3].strip()
if not offset:
    print("[upload] partition \"%s\" missing from %s" % (name, table))
    env.Exit(1)  # noqa: F821
env.Replace(UPLOADCMD=env.get("UPLOADCMD", "").replace("$ESP32_APP_OFFSET", offset))  # noqa: F821
