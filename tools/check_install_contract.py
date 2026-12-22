# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""
Build guard: the rescue firmware (install/) reads back from NVS what the main firmware (src/) wrote
there, and rebuilds the same access token. Nothing links the two programs at compile time: a key
renamed, a type changed or an enum shifted on one side only would give a rescue firmware that no
longer joins the network or refuses the right PIN.

Checks, by reading the sources:
  1. every NVS key read by install/ is written by src/, with a compatible type;
  2. connection type and security type values are the same on both sides;
  3. the token formats (PIN:IP, user:password:IP) are identical;
  4. namespaces and keys erased by install/ exist in src/;
  5. the status LED pin and polarity of the boxes match src/Recovery.h.
The partition table and image marker are not checked here: install/ reads
../partitions_common_4mb.csv and src/ConfigSettings.h directly (see install/main_contract.py).
"""
import glob
import os
import re
import sys

# Read by install/ but no longer written by src/: each entry says why it is still valid.
READ_ONLY_LEGACY = {
    ("CFG", "language"): "old language index, still read by src/ to migrate to langCode",
}
# Written to CFG by src/ but left alone by the System settings checkbox of install/.
CFG_KEPT = {
    "connType": "erased by the Network checkbox",
    "enableDebugLogs": "a troubleshooting switch, not a preference",
}
# Erased by install/ but no longer opened by src/: each entry says why it is still erased.
ERASE_ONLY_LEGACY = {
    "Shades": "device storage of firmware before 1.4, may still sit in NVS; src/Recovery.cpp erases it too",
}
PUT_FOR = {"getString": "putString", "getChar": "putChar", "getUChar": "putUChar",
           "getBool": "putBool", "getInt": "putInt", "readIp": "putString"}


def repo_root(project_dir):
    for d in (project_dir, os.path.dirname(project_dir)):
        if os.path.isfile(os.path.join(d, "src", "ConfigSettings.h")):
            return d
    return None


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def install_reads(text):
    """(namespace, key, getter) in source order: each p.begin("X") opens a namespace."""
    out, ns = [], None
    for m in re.finditer(r'p\.begin\("([A-Za-z_]+)"|p\.(get[A-Za-z]+)\("([A-Za-z0-9_]+)"|readIp\(p, "([A-Za-z0-9_]+)"', text):
        if m.group(1):
            ns = m.group(1)
        elif m.group(2):
            out.append((ns, m.group(3), m.group(2)))
        else:
            out.append((ns, m.group(4), "readIp"))
    return out


def enum_values(text, pattern):
    m = re.search(pattern, text, re.S)
    return [int(v, 0) for v in re.findall(r"=\s*(0x[0-9A-Fa-f]+|\d+)", m.group(1))] if m else None


def token_formats(text):
    return set(re.findall(r'"((?:%s:)*%u\.%u\.%u\.%u)"', text))


def check(root):
    errors = []
    inst = read(os.path.join(root, "install", "src", "main.cpp"))
    main = "\n".join(read(p) for p in glob.glob(os.path.join(root, "src", "**", "*.*"), recursive=True)
                     if p.endswith((".cpp", ".h")))

    for ns, key, getter in install_reads(inst):
        if (ns, key) in READ_ONLY_LEGACY:
            continue
        if not re.search(r'begin\("%s"' % re.escape(ns), main):
            errors.append('NVS namespace "%s" read by install/ but never opened by src/' % ns)
            continue
        put = PUT_FOR.get(getter)
        if put is None:
            errors.append('getter %s("%s") unknown to this guard: add it to PUT_FOR' % (getter, key))
        elif not re.search(r'%s\("%s"' % (put, re.escape(key)), main):
            errors.append('%s/%s: install/ reads it with %s, src/ never writes it with %s' % (ns, key, getter, put))

    # /reset erases by name: a namespace or key renamed in src/ would leave its checkbox without effect.
    for ns in re.findall(r'clearNs\("([A-Za-z0-9_]+)"\)', inst):
        if ns not in ERASE_ONLY_LEGACY and not re.search(r'begin\("%s"' % re.escape(ns), main):
            errors.append('NVS namespace "%s" erased by install/ but never opened by src/' % ns)
    legacy = {k for (_, k) in READ_ONLY_LEGACY}
    for keys, ns in re.findall(r'static const char \*k\[\] = \{(.*?)\};\s*removeKeys\("([A-Za-z0-9_]+)"', inst, re.S):
        for key in re.findall(r'"([A-Za-z0-9_]+)"', keys):
            if key not in legacy and not re.search(r'put[A-Za-z]*\("%s"' % re.escape(key), main):
                errors.append('%s/%s: erased by install/, never written by src/' % (ns, key))

    # The other way round: a general setting added to src/ must be erased by System settings or kept
    # on purpose, otherwise that checkbox silently leaves it behind.
    cfg_src = read(os.path.join(root, "src", "ConfigSettings.cpp"))
    written = set()
    for block in re.findall(r'pref\.begin\("CFG"\);(.*?)pref\.end\(\);', cfg_src, re.S):
        written |= set(re.findall(r'pref\.put[A-Za-z]*\("([A-Za-z0-9_]+)"', block))
    erased = set()
    for keys in re.findall(r'static const char \*k\[\] = \{(.*?)\};\s*removeKeys\("CFG"', inst, re.S):
        erased |= set(re.findall(r'"([A-Za-z0-9_]+)"', keys))
    for key in sorted(written - erased - set(CFG_KEPT)):
        errors.append('CFG/%s: written by src/, neither erased by install/ System settings nor in CFG_KEPT' % key)

    # Box status LED: same pin and polarity as the main firmware.
    rec = read(os.path.join(root, "src", "Recovery.h"))
    for macro, suffix in (("HARDWARE_BOX_ETH", "_BOX_eth"), ("HARDWARE_BOX_WIFI", "_BOX_wifi")):
        m = re.search(r"defined\(%s\)\s*\n(?:\s*//.*\n)*\s*#define LED_PROFILE_PIN\s+(-?\d+)\s*\n"
                      r"\s*#define LED_PROFILE_ACTIVE_LOW\s+(true|false)" % macro, rec)
        n = re.search(r'\{"%s", (-?\d+), (true|false)\}' % suffix, inst)
        if not m or not n:
            errors.append("status LED %s: not found in src/Recovery.h or install/" % suffix)
        elif m.groups() != n.groups():
            errors.append("status LED %s: src/ has %s, install/ has %s" % (suffix, m.groups(), n.groups()))

    header = read(os.path.join(root, "src", "ConfigSettings.h"))
    pairs = [
        ("connection type", r"enum class conn_types_t[^{]*\{(.*?)\}", r"enum : uint8_t \{ (CONN_UNSET.*?)\}"),
        ("security type", r"enum class security_types[^{]*\{(.*?)\}", r"enum : uint8_t \{ (SEC_NONE.*?)\}"),
    ]
    for label, main_pat, inst_pat in pairs:
        a, b = enum_values(header, main_pat), enum_values(inst, inst_pat)
        if a is None or b is None:
            errors.append("%s: enum not found (src/ConfigSettings.h or install/)" % label)
        elif a != b:
            errors.append("%s: src/ has %s, install/ has %s" % (label, a, b))

    web = read(os.path.join(root, "src", "web", "Web.cpp"))
    for fmt in ("%s:%u.%u.%u.%u", "%s:%s:%u.%u.%u.%u"):
        if fmt in token_formats(web) and fmt not in token_formats(inst):
            errors.append('token: format "%s" from Web.cpp is missing in install/' % fmt)
        if fmt not in token_formats(web):
            errors.append('token: format "%s" is no longer in Web.cpp, review install/ tokenFor()' % fmt)
    return errors


def report(errors):
    if not errors:
        print("[install] contract with the main firmware OK")
        return
    print("\n" + "=" * 78)
    print("[install] BUILD STOPPED -- %d mismatch(es) with the rescue firmware" % len(errors))
    for e in errors:
        print("  - " + e)
    print("The rescue firmware (install/src/main.cpp) must follow: it would no longer join the network,\n"
          "would refuse valid access or would not erase what its page announces.")
    print("=" * 78 + "\n")
    sys.exit(1)


try:
    from SCons.Script import Import  # noqa: F401
    Import("env")
    report(check(repo_root(env.subst("$PROJECT_DIR"))))  # noqa: F821
except ImportError:
    if __name__ == "__main__":
        report(check(repo_root(os.getcwd()) or os.getcwd()))
