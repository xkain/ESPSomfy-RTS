#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS

import os
import re
import sys

SIZE_CODES = {0: "1MB", 1: "2MB", 2: "4MB", 3: "8MB", 4: "16MB", 5: "32MB"}
CODE_BY_NAME = {v: k for k, v in SIZE_CODES.items()}
# Highest flash size an environment may declare. The default applies to all; only environments
# listed here may declare more, and only the listed value. A board JSON can silently declare more
# than the real flash (esp32-s3-devkitc-1 says 8 MB), which bootloops 4 MB boards.
POLICY_DEFAULT_MAX = "4MB"
POLICY_MAX_BY_ENV = {}

IMAGE_MAGIC = 0xE9


def fail(msg):
    print("\n" + "=" * 78)
    print("[image] BUILD STOPPED")
    print(msg.rstrip())
    print("=" * 78 + "\n")
    sys.exit(1)


def read_size_code(path):
    with open(path, "rb") as f:
        head = f.read(4)
    if len(head) < 4 or head[0] != IMAGE_MAGIC:
        return None
    return (head[3] >> 4) & 0x0F


def check_file(path, declared_code, label):
    code = read_size_code(path)
    if code is None:
        fail("  %s is not a valid ESP image (0xE9 magic missing):\n"
             "      %s" % (label, path))

    if code != declared_code:
        fail("  The header of %s does not match the declared flash size.\n\n"
             "      file                : %s\n"
             "      declared (.ini)     : %s\n"
             "      written in image    : %s\n\n"
             "  The platform did not pick up board_upload.flash_size. Check that the setting\n"
             "  is board_upload.flash_size (NOT board_build.flash_size, which the espressif32\n"
             "  builder ignores: it only reads board.get(\"upload.flash_size\"))."
             % (label, path, SIZE_CODES.get(declared_code, declared_code),
                SIZE_CODES.get(code, code)))


def image_marker(project_dir):
    try:
        text = open(os.path.join(project_dir, "src", "ConfigSettings.h"), encoding="utf-8").read()
    except OSError:
        return None
    m = re.search(r"#define\s+FW_PARTITION_LAYOUT\s+(\d+)", text)
    return "ESPSomfyRTS-PART/%s/" % m.group(1) if m else None


def check(env):
    declared = env.BoardConfig().get("upload.flash_size", POLICY_DEFAULT_MAX)
    declared_code = CODE_BY_NAME.get(declared)
    policy_max = POLICY_MAX_BY_ENV.get(env.subst("$PIOENV"), POLICY_DEFAULT_MAX)
    policy_code = CODE_BY_NAME[policy_max]

    if declared_code is None:
        fail("  board_upload.flash_size is \"%s\", an unknown value.\n"
             "  Accepted values: %s" % (declared, ", ".join(sorted(CODE_BY_NAME))))

    if declared_code > policy_code:
        fail("  board_upload.flash_size is %s for environment \"%s\",\n"
             "  whose allowed maximum is %s.\n\n"
             "  An image that declares MORE than the flash actually present does not boot:\n"
             "  the ROM bootloader stops on\n"
             "      \"Detected size(4096k) smaller than the size in the binary image\n"
             "       header(8192k). Probe failed.\"\n"
             "  then loops forever. The reverse is safe: a 4 MB image boots on 4, 8, 16 and\n"
             "  32 MB, the extra flash simply stays unused.\n\n"
             "  The project publishes ONE binary per chip family. Each family's maximum is\n"
             "  declared in POLICY_MAX_BY_ENV (top of this file); an environment missing from\n"
             "  that table is capped at %s.\n\n"
             "  If the value comes from a PlatformIO board rather than the .ini, override it:\n"
             "  esp32-s3-devkitc-1 declares 8 MB by default.\n\n"
             "  Raising this maximum is NOT a formality: every board of the family with less\n"
             "  flash could no longer boot the published image."
             % (declared, env.subst("$PIOENV"), policy_max, POLICY_DEFAULT_MAX))

    build_dir = env.subst("$BUILD_DIR")
    targets = [
        (os.path.join(build_dir, "%s.bin" % env.subst("$PROGNAME")), "l'application"),
        (os.path.join(build_dir, "bootloader.bin"), "le bootloader"),
    ]

    checked = 0
    for path, label in targets:
        if not os.path.isfile(path):
            continue
        check_file(path, declared_code, label)
        checked += 1

    if checked == 0:
        fail("  No image found in %s." % build_dir)

    marker = image_marker(env.subst("$PROJECT_DIR"))
    app = targets[0][0]
    if marker and os.path.isfile(app) and marker.encode() not in open(app, "rb").read():
        fail("  Marker %s is missing from the application.\n"
             "  The rescue firmware would refuse this image: no update would go through.\n"
             "  /loginContext (WebAuth.cpp) must keep serving FW_IMAGE_MARKER." % marker)

    print("[image] header OK: %s declared, %d image(s) checked"
          % (declared, checked))


try:
    from SCons.Script import Import  # noqa: F401

    Import("env")

    def _post_action(source, target, env):  # noqa: F811
        check(env)

    env.AddPostAction(  # noqa: F821
        "$BUILD_DIR/${PROGNAME}.bin", _post_action  # noqa: F821
    )
except ImportError:
    pass
