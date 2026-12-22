# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Takes from ../src/ConfigSettings.h what the rescue firmware must share with the main firmware:
partition table generation (marker required on images), version, version prefix."""
import glob
import hashlib
import os
import re
import sys

Import("env")
sys.path.insert(0, os.path.join(env.subst("$PROJECT_DIR"), "..", "tools"))
from repo_identity import detect_repo, pages_root

HEADER = os.path.join(env.subst("$PROJECT_DIR"), "..", "src", "ConfigSettings.h")
WANTED = {
    "FW_PARTITION_LAYOUT": r"#define\s+FW_PARTITION_LAYOUT\s+(\d+)",
    "FW_VERSION": r'#define\s+FW_VERSION\s+"([^"]+)"',
    "FW_VERSION_PREFIX": r'#define\s+FW_VERSION_PREFIX\s+"([^"]+)"',
    "FW_INSTALL_TAG": r'#define\s+FW_INSTALL_TAG\s+"([^"]+)"',
}

text = open(HEADER, encoding="utf-8").read()
defines = []
for name, pattern in WANTED.items():
    m = re.search(pattern, text)
    if not m:
        print("[install] %s not found in %s" % (name, HEADER))
        env.Exit(1)
    value = m.group(1)
    defines.append((name, value if name == "FW_PARTITION_LAYOUT" else env.StringifyMacro(value)))
# Rescue firmware id: fingerprint of what makes it work, firmware version excluded. Two builds of
# the same code give the same id, and the device rewrites its install partition only when it
# changes (see /updateInstall).
project = env.subst("$PROJECT_DIR")
# Sources only: pioarduino (C6) drops an idf_component.yml into src/, which would change the
# fingerprint depending on build order.
sources = sorted(p for p in glob.glob(os.path.join(project, "src", "**", "*"), recursive=True)
                 if p.endswith((".c", ".cpp", ".h")))
sources += [os.path.join(project, "platformio.ini"), os.path.join(project, "main_contract.py"),
            os.path.join(project, "..", "partitions_common_4mb.csv")]
digest = hashlib.sha256()
for path in sources:
    if os.path.isfile(path):
        digest.update(os.path.relpath(path, project).encode())
        digest.update(open(path, "rb").read())
for name, pattern in WANTED.items():
    if name != "FW_VERSION":
        digest.update(re.search(pattern, text).group(1).encode())
digest_id = digest.hexdigest()[:12]
# Readable version kept by hand in install/VERSION ("1.0" then this code's fingerprint): a stale
# fingerprint fails the CI, so that no published image carries a version already used by other
# code. Local builds pass with the label "1.0+".
label, recorded = "0.0", ""
ver_path = os.path.join(project, "VERSION")
if os.path.isfile(ver_path):
    label, recorded = (open(ver_path, encoding="utf-8").read().split() + ["", ""])[:2]
if recorded != digest_id:
    msg = "[install] rescue firmware changed: set install/VERSION above %s with fingerprint %s" % (label, digest_id)
    if os.environ.get("GITHUB_ACTIONS") == "true":
        print(msg)
        env.Exit(1)
    print(msg + " (local build: %s+)" % label)
    label += "+"
# Outside the fingerprint: the same code built by a test repository or the official one is the same
# rescue firmware, only its help link differs.
repo = detect_repo(os.path.join(project, ".."))
defines.append(("INSTALL_DOC_URL", env.StringifyMacro(pages_root(repo) + "guide/v3/controller/system/rescue-firmware/")))
defines.append(("INSTALL_ID", env.StringifyMacro(digest_id)))
defines.append(("INSTALL_VER", env.StringifyMacro(label)))
env.Append(CPPDEFINES=defines)
