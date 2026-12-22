#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
# Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
"""Draw the ESP32 <-> CC1101 wiring diagrams of hardware/components.md.

One SVG per board, plus one for the E07-M1101D, written to
docs/content/hardware/img/cablage-<board>.svg. The GPIO of each signal are read
from the radio presets (radioBoardTypes in data-dev/js/70-somfy.js), so a
preset change shows up in the drawing at the next run. Only the physical
position of the pins on each board is described here.

The SVGs are theme-neutral (one file for both light and dark): rts_images pairs
only -clair/-sombre .webp files.

    python3 docs/tools/cablage_cc1101.py          write the SVGs
    python3 docs/tools/cablage_cc1101.py --check  fail if one is out of date
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PRESETS_JS = ROOT / "data-dev/js/70-somfy.js"
OUT_DIR = ROOT / "docs/content/hardware/img"

# Signal -> (fill, text, CC1101 pin, label)
SIG = {
    "GND": ("#1d1d1f", "#fff", 1, "GND"),
    "VCC": ("#d92d2d", "#fff", 2, "VCC 3V3"),
    "GDO0": ("#3fa34d", "#fff", 3, "GDO0 · TX"),
    "CSN": ("#2f6fd6", "#fff", 4, "CSN"),
    "SCK": ("#ef7d1a", "#fff", 5, "SCK"),
    "MOSI": ("#a54fd0", "#fff", 6, "MOSI"),
    "MISO": ("#ececef", "#1d1d1f", 7, "MISO"),
    "GDO2": ("#f3c614", "#1d1d1f", 8, "GDO2 · RX"),
}
BYNUM = {v[2]: k for k, v in SIG.items()}
# Readable on both the light and the dark page background.
MUTED = "#8a94a6"
PRESET_KEYS = {"TXPin": "GDO0", "RXPin": "GDO2", "CSNPin": "CSN", "SCKPin": "SCK", "MOSIPin": "MOSI", "MISOPin": "MISO"}


def line_col(k: str) -> str:
    return {"MISO": "#9aa0a6", "GND": "#555b66"}.get(k, SIG[k][0])


# ---------- primitives ----------
def pcb(x, y, w, h, f="#202329", r=10):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{f}" stroke="#0006"/>'


def shield(x, y, w, h, t1="", t2=""):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="4" fill="#c7cbd2" stroke="#8d939c"/>'
            f'<rect x="{x+4}" y="{y+4}" width="{w-8}" height="{h-8}" rx="3" fill="none" stroke="#ffffff80"/>'
            f'<text x="{x+w/2}" y="{y+h/2-4}" text-anchor="middle" font-size="12" font-weight="700" fill="#4a4f57">{t1}</text>'
            f'<text x="{x+w/2}" y="{y+h/2+12}" text-anchor="middle" font-size="9" fill="#5d636c">{t2}</text>')


def antenna(x, y, w, h):
    s = (w - 16) / 6
    d = f"M{x+8},{y+h-8}" + "".join(f" v{-(h-20)} h{s/2:g} v{h-20} h{s/2:g}" for _ in range(6))
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="#2a2e36"/><path d="{d}" fill="none" stroke="#c9a34a" stroke-width="3"/>'


def usb(x, y, w, h):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="4" fill="#b9bec6" stroke="#7e848d"/>'
            f'<rect x="{x+5}" y="{y+h/2-3}" width="{w-10}" height="6" rx="3" fill="#6f747c"/>')


def rj45(x, y, w, h):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="3" fill="#b4b9c1" stroke="#7a8089"/>'
            f'<rect x="{x+w*.22:g}" y="{y+h*.25:g}" width="{w*.56:g}" height="{h*.55:g}" fill="#2a2d33"/>'
            f'<rect x="{x+w*.38:g}" y="{y+h*.72:g}" width="{w*.24:g}" height="{h*.12:g}" fill="#2a2d33"/>'
            f'<text x="{x+w/2:g}" y="{y+14}" text-anchor="middle" font-size="9" fill="#4a4f57">RJ45</text>')


def btn(x, y, t, c="#e8e8e8"):
    return (f'<rect x="{x-9}" y="{y-9}" width="18" height="18" rx="3" fill="#cfd3d9"/><circle cx="{x}" cy="{y}" r="5" fill="#33363c"/>'
            f'<text x="{x}" y="{y+20}" text-anchor="middle" font-size="8" fill="{c}">{t}</text>')


def smd(x, y):
    return f'<rect x="{x}" y="{y}" width="10" height="5" fill="#8a6b4a"/>'


def chip(x, y, s, t=""):
    return (f'<rect x="{x}" y="{y}" width="{s}" height="{s}" rx="3" fill="#26282d" stroke="#555"/>'
            f'<text x="{x+s/2:g}" y="{y+s/2+3:g}" text-anchor="middle" font-size="7" fill="#999">{t}</text>')


def pad(x, y):
    return (f'<rect x="{x-6.5}" y="{y-6.5}" width="13" height="13" rx="2.5" fill="#d8b34e" stroke="#9c7b25"/>'
            f'<circle cx="{x}" cy="{y}" r="3.2" fill="#3a3a3a"/>')


def hole(x, y, r=11):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="#eee" stroke="#555" stroke-width="3"/>'


# ---------- boards ----------
def column(names, x, y0, pitch, side, silk_x, idp):
    """'D23:23' = silkscreen:gpio ; no ':' = power or a pin without GPIO."""
    pins = []
    for i, s in enumerate(names):
        silk, _, g = s.partition(":")
        pins.append({"silk": silk, "gpio": int(g) if g else None, "x": x, "y": y0 + i * pitch,
                     "side": side, "silk_x": silk_x, "id": f"{idp}{i}"})
    return pins


def xiao(chip_name, left, right):
    def body(b):
        return (pcb(0, 0, b["W"], b["H"], "#1f2228", 18) + usb(58, -16, 54, 30) + shield(36, 38, 98, 132, "XIAO", chip_name)
                + f'<circle cx="22" cy="20" r="3" fill="#e44"/><text x="{b["W"]/2:g}" y="{b["H"]-12}" text-anchor="middle" font-size="9" fill="#bbb">Seeed Studio</text>')
    return {"W": 170, "H": 210, "use": {"GND": "R1", "VCC": "R2"},
            "pins": column(left, 0, 48, 24, "L", 16, "L") + column(right, 170, 48, 24, "R", 154, "R"), "body": body}


def olimex_body(b):
    pads = "".join(f'<circle cx="{66+i*17}" cy="173" r="2.5" fill="#d8b34e"/><circle cx="{66+i*17}" cy="191" r="2.5" fill="#d8b34e"/>' for i in range(5))
    return (pcb(0, 0, b["W"], b["H"], "#b3262b", 6) + antenna(50, -26, 100, 36) + shield(50, 10, 100, 130, "ESP32", "WROOM-32")
            + btn(24, 60, "RST", "#fff") + btn(176, 60, "BUT1", "#fff")
            + '<rect x="52" y="158" width="96" height="48" rx="3" fill="#15171b" stroke="#000"/>' + pads
            + '<text x="100" y="220" text-anchor="middle" font-size="9" fill="#fff" font-weight="700">UEXT</text>'
            + '<circle cx="95" cy="300" r="20" fill="#2c6b3a"/>' + chip(110, 330, 30) + usb(-8, 452, 24, 32) + rj45(48, 452, 104, 96))


def lilygo_body(b):
    W, H = b["W"], b["H"]
    return (pcb(0, 0, W, H, "#141518", 14) + "".join(hole(x, y) for x, y in ((18, 18), (18, H - 18), (W - 18, 18), (W - 18, H - 18)))
            + rj45(-18, 50, 120, 108) + "".join(f'<circle cx="{120+i*17}" cy="22" r="4.5" fill="#eee"/>' for i in range(6))
            + '<text x="114" y="12" font-size="8" fill="#ccc">P1</text>'
            + antenna(214, -40, 94, 42) + shield(214, 2, 94, 120, "ESP32", "WROOM-32") + chip(150, 70, 34)
            + btn(232, 170, "BOT") + btn(280, 170, "RST")
            + '<rect x="226" y="208" width="74" height="92" rx="3" fill="#b4b9c1" stroke="#7a8089"/><text x="263" y="258" text-anchor="middle" font-size="9" fill="#4a4f57">microSD</text>'
            + '<rect x="128" y="200" width="72" height="80" rx="3" fill="#2a2b2f"/><text x="164" y="244" text-anchor="middle" font-size="8" fill="#999">PoE</text>'
            + usb(318, 282, 40, 26))


def wesp_body(b):
    W, H = b["W"], b["H"]
    return (pcb(0, 0, W, H, "#17181a", 8)
            + "".join(f'<circle cx="22" cy="{y}" r="13" fill="#c9a24a"/><circle cx="22" cy="{y}" r="6" fill="#eee"/>' for y in (20, H - 22))
            + rj45(-16, 40, 112, 104)
            + '<text x="160" y="18" text-anchor="middle" font-size="10" fill="#e8c840" font-family="monospace">Wired ESP32 with PoE</text>'
            + '<rect x="118" y="150" width="76" height="76" rx="3" fill="#2a2b2f"/><circle cx="110" cy="105" r="16" fill="#aab0b8"/>'
            + "".join(f'<circle cx="204" cy="{92+i*20}" r="5" fill="#d8b34e"/>' for i in range(6))
            + '<text x="204" y="226" text-anchor="middle" font-size="8" fill="#e8c840">J2</text>'
            + shield(220, 60, 90, 132, "ESP32", "WROOM-32") + antenna(220, 192, 90, 48)
            + '<rect x="322" y="10" width="46" height="228" rx="3" fill="none" stroke="#c9a400" stroke-width="1.5"/>'
            + f'<text x="372" y="{24+9*22+4}" font-size="9" font-weight="700" fill="#fff">1</text>'
            + '<text x="322" y="27" font-size="9" font-weight="700" fill="#e04040" text-anchor="end">V+</text>')


def uext_body(b):
    W, H = b["W"], b["H"]
    return (f'<rect x="0" y="0" width="{W}" height="{H}" rx="5" fill="#2a2c31" stroke="#000"/>'
            f'<rect x="10" y="8" width="{W-20}" height="{H-16}" rx="3" fill="#16181c"/>'
            f'<rect x="{W-4}" y="50" width="8" height="30" fill="#2a2c31" stroke="#000"/>'
            '<text x="16" y="17" font-size="8" fill="#fff" font-weight="700">1</text>')


# preset: label in radioBoardTypes, or a dict for the firmware default (no preset).
BOARDS = {
    "devkit": dict(
        # DEFAULT radio pins of a plain ESP32 (SomfyRadioDriver.cpp): there is no preset to read.
        preset={"GDO0": 13, "GDO2": 12, "CSN": 5, "SCK": 18, "MOSI": 23, "MISO": 19},
        W=210, H=470, use={"GND": "R13", "VCC": "R14"},
        pins=column(["EN", "VP:36", "VN:39", "D34:34", "D35:35", "D32:32", "D33:33", "D25:25", "D26:26", "D27:27", "D14:14", "D12:12", "D13:13", "GND", "VIN"], 16, 120, 22, "L", 30, "L")
        + column(["D23:23", "D22:22", "TX0:1", "RX0:3", "D21:21", "D19:19", "D18:18", "D5:5", "TX2:17", "RX2:16", "D4:4", "D2:2", "D15:15", "GND", "3V3"], 194, 120, 22, "R", 180, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"]) + antenna(48, 6, 114, 50) + shield(52, 58, 106, 118, "ESP32", "WROOM-32") + usb(83, 452, 44, 26)
        + btn(52, 440, "EN") + btn(158, 440, "BOOT") + smd(70, 200) + smd(130, 215) + '<rect x="80" y="320" width="50" height="34" rx="3" fill="#33363d"/>'),
    "d1mini": dict(
        preset="ESP32-D1 mini", W=230, H=350, use={"VCC": "a7", "GND": "c6"},
        pins=column(["GND", "NC", "SVN:39", "IO35:35", "IO33:33", "IO34:34", "TMS:14", "NC", "SD2:9", "CMD:11"], 14, 124, 22, "L", None, "o")
        + column(["RST", "SVP:36", "IO26:26", "IO18:18", "IO19:19", "IO23:23", "IO5:5", "3V3", "TCK:13", "SD3:10"], 36, 124, 22, "L", 48, "a")
        + column(["TXD:1", "RXD:3", "IO22:22", "IO21:21", "IO17:17", "IO16:16", "GND", "VCC", "TD0:15", "SD0:7"], 194, 124, 22, "R", 182, "c")
        + column(["GND", "IO27:27", "IO25:25", "IO32:32", "TDI:12", "IO4:4", "IO0:0", "IO2:2", "SD1:8", "CLK:6"], 216, 124, 22, "R", None, "e"),
        body=lambda b: pcb(0, 0, b["W"], b["H"], "#2a6fb5", 8) + antenna(60, -24, 110, 40) + shield(60, 16, 110, 92, "ESP32", "WROOM-32")
        + chip(95, 300, 24) + usb(93, 336, 44, 26) + btn(28, 342, "RST", "#fff")),
    "wt32-eth01": dict(
        preset="WT32-ETH01", W=210, H=400, use={"GND": "R12", "VCC": "L9"},
        pins=column(["EN", "GND", "3V3", "EN", "IO32:32", "IO33:33", "IO5:5", "IO17:17", "GND", "3V3", "GND", "5V", "LINK"], 16, 60, 22, "L", 30, "L")
        + column(["IO1:1", "IO3:3", "IO0:0", "GND", "IO39:39", "IO36:36", "IO15:15", "IO14:14", "IO12:12", "IO35:35", "IO4:4", "IO2:2", "GND"], 194, 60, 22, "R", 180, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"], "#1b1d21", 6) + '<rect x="66" y="4" width="78" height="40" fill="#2a2e36"/>' + shield(66, 44, 78, 128, "WT32-S1", "ESP32")
        + smd(70, 195) + smd(70, 215) + chip(92, 200, 30) + chip(130, 250, 28) + rj45(55, 318, 100, 120)),
    "olimex-esp32-poe": dict(
        preset="Olimex ESP32-PoE/EVB", W=200, H=500, use={"VCC": "L1", "GND": "L2"},
        pins=column(["+5V", "+3.3V", "GND", "EN", "GPIO0:0", "GPIO1:1", "GPIO2:2", "GPIO3:3", "GPIO4:4", "GPIO5:5"], 14, 232, 22, "L", 28, "L")
        + column(["GPI39:39", "GPI36:36", "GPI35:35", "GPI34:34", "GPIO33:33", "GPIO32:32", "GPIO16:16", "GPIO15:15", "GPIO14:14", "GPIO13:13"], 186, 232, 22, "R", 172, "R"),
        body=olimex_body),
    "olimex-uext": dict(
        preset="Olimex ESP32-PoE/EVB", W=84, H=130, use={"VCC": "O0", "GND": "E0"},
        pins=column(["3.3V", "GPIO4:4", "GPIO16:16", "GPIO15:15", "GPIO14:14"], 28, 22, 22, "L", None, "O")
        + column(["GND", "GPIO36:36", "GPIO13:13", "GPIO2:2", "GPIO5:5"], 56, 22, 22, "R", None, "E"),
        body=uext_body),
    "lilygo-t-internet-poe": dict(
        preset="LilyGO T-Internet POE", W=360, H=300, use={"GND": "b6", "VCC": "a6"},
        pins=column(["IO36:36", "IO34:34", "IO16:16", "IO33:33", "IO04:4", "IO02:2", "3V3", "3V3"], 318, 96, 22, "L", None, "a")
        + column(["IO39:39", "IO35:35", "IO32:32", "IO12:12", "IO15:15", "IO14:14", "GND", "GND"], 340, 96, 22, "R", None, "b"),
        body=lilygo_body),
    "wesp32": dict(
        preset="wESP POE", W=380, H=244, use={"VCC": "a9", "GND": "b9"},
        pins=column(["V+", "IO2:2", "IO12:12", "IO14:14", "IO5:5", "IO33:33", "IO35:35", "IO34:34", "IO36:36", "3.3V"], 334, 24, 22, "L", None, "a")
        + column(["GND", "IO15:15", "IO4:4", "IO13:13", "IO18:18", "GND", "IO32:32", "IO39:39", "IO23:23", "GND"], 356, 24, 22, "R", None, "b"),
        body=wesp_body),
    "est-poe-32": dict(
        preset="ESP-PoE-32", W=220, H=420, use={"GND": "L0", "VCC": "L1"},
        pins=column(["GND", "3V3", "EN", "36:36", "39:39", "34:34", "35:35", "32:32", "33:33", "14:14", "13:13", "5V"], 16, 30, 22, "L", 30, "L")
        + column(["GND", "3V3", "1:1", "3:3", "5:5", "16:16", "4:4", "0:0", "2:2", "15:15", "5V"], 204, 30, 22, "R", 190, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"]) + antenna(56, 4, 108, 36) + shield(56, 40, 108, 120, "ESP32", "EST-PoE-32")
        + rj45(62, 312, 104, 120) + usb(-10, 360, 30, 40) + '<rect x="176" y="380" width="40" height="30" fill="#2e9b47"/>'),
    "xiao-esp32s3": dict(preset="ESP32-S3 Mini", **xiao("ESP32S3", ["D0:1", "D1:2", "D2:3", "D3:4", "D4:5", "D5:6", "D6:43"], ["5V", "GND", "3V3", "D10:9", "D9:8", "D8:7", "D7:44"])),
    "xiao-esp32c3": dict(preset="XIAO-ESP32-C3", **xiao("ESP32C3", ["D0:2", "D1:3", "D2:4", "D3:5", "D4:6", "D5:7", "D6:21"], ["5V", "GND", "3V3", "D10:10", "D9:9", "D8:8", "D7:20"])),
    "esp32-c3-supermini": dict(
        preset="ESP32-C3 SuperMini", W=150, H=204, use={"VCC": "R2", "GND": "R1"},
        pins=column(["GP5:5", "GP6:6", "GP7:7", "GP8:8", "GP9:9", "GP10:10", "GP20:20", "GP21:21"], 0, 28, 22, "L", 14, "L")
        + column(["5V", "GND", "3V3", "GP4:4", "GP3:3", "GP2:2", "GP1:1", "GP0:0"], 150, 28, 22, "R", 136, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"]) + usb(48, -16, 54, 32) + btn(58, 88, "BOOT") + btn(92, 88, "RST")
        + chip(52, 112, 46, "ESP32-C3")),
    "xiao-esp32c6": dict(preset="XIAO-ESP32-C6", **xiao("ESP32C6", ["D0:0", "D1:1", "D2:2", "D3:21", "D4:22", "D5:23", "D6:16"], ["5V", "GND", "3V3", "D10:18", "D9:20", "D8:19", "D7:17"])),
    "esp32-c6-zero": dict(
        preset="ESP32-C6-Zero", W=150, H=214, use={"GND": "L1", "VCC": "L2"},
        pins=column(["5V", "GND", "3V3", "GP0:0", "GP1:1", "GP2:2", "GP3:3", "GP4:4", "GP5:5"], 0, 28, 22, "L", 14, "L")
        + column(["TX:16", "RX:17", "GP14:14", "GP15:15", "GP18:18", "GP19:19", "GP20:20", "GP21:21", "GP22:22"], 150, 28, 22, "R", 136, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"], "#2b63c4", 14) + usb(48, -16, 54, 32) + btn(56, 44, "RST", "#fff") + btn(94, 44, "BOOT", "#fff")
        + chip(52, 92, 46, "ESP32-C6") + '<rect x="69" y="174" width="12" height="12" rx="2" fill="#fff"/><text x="75" y="200" text-anchor="middle" font-size="7" fill="#fff">RGB</text>'),
    "esp32-s3-zero": dict(
        preset="ESP32-S3 Zero", W=150, H=214, use={"GND": "L1", "VCC": "L2"},
        pins=column(["5V", "GND", "3V3", "GP1:1", "GP2:2", "GP3:3", "GP4:4", "GP5:5", "GP6:6"], 0, 28, 22, "L", 14, "L")
        + column(["TX:43", "RX:44", "GP13:13", "GP12:12", "GP11:11", "GP10:10", "GP9:9", "GP8:8", "GP7:7"], 150, 28, 22, "R", 136, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"], "#2b63c4", 14) + usb(48, -16, 54, 32) + btn(56, 44, "BOOT", "#fff") + btn(94, 44, "RST", "#fff")
        + chip(52, 92, 46, "ESP32-S3") + '<rect x="69" y="174" width="12" height="12" rx="2" fill="#fff"/><text x="75" y="200" text-anchor="middle" font-size="7" fill="#fff">RGB</text>'),
    "esp32-c5-devkitc-1": dict(
        # DEFAULT radio pins of the ESP32-C5 (SomfyRadioDriver.cpp): there is no preset to read.
        preset={"GDO0": 4, "GDO2": 5, "CSN": 6, "SCK": 10, "MOSI": 8, "MISO": 9},
        W=210, H=488, use={"VCC": "L0", "GND": "R0"},
        pins=column(["3V3", "RST", "2:2", "3:3", "4:4", "5:5", "0:0", "1:1", "27:27", "6:6", "7:7", "26:26", "25:25", "5V", "G", "NC"], 16, 70, 22, "L", 30, "L")
        + column(["G", "TX:11", "RX:12", "24:24", "23:23", "N/15:15", "10:10", "9:9", "8:8", "NC", "28:28", "G", "14:14", "13:13", "G", "NC"], 194, 70, 22, "R", 180, "R"),
        body=lambda b: pcb(0, 0, b["W"], b["H"]) + antenna(60, -30, 90, 44) + shield(58, 14, 94, 170, "ESP32-C5", "WROOM-1")
        + '<rect x="58" y="300" width="22" height="22" rx="3" fill="#f4f5f7" stroke="#999"/><circle cx="69" cy="311" r="6" fill="#e9d9a8"/>'
        + '<text x="69" y="336" text-anchor="middle" font-size="8" fill="#e8e8e8">RGB</text>' + chip(116, 292, 34)
        + btn(72, 404, "RESET") + btn(138, 404, "BOOT")
        + usb(48, 474, 44, 26) + usb(118, 474, 44, 26)
        + '<text x="70" y="466" text-anchor="middle" font-size="8" fill="#e8e8e8">UART</text>'
        + '<text x="140" y="466" text-anchor="middle" font-size="8" fill="#e8e8e8">USB</text>'),
}


TITLES = {"devkit": "ESP32 DevKit", "d1mini": "ESP32 D1 mini", "wt32-eth01": "WT32-ETH01",
          "olimex-esp32-poe": "Olimex ESP32-PoE", "olimex-uext": "le connecteur UEXT Olimex",
          "lilygo-t-internet-poe": "LilyGO T-Internet-POE", "wesp32": "wESP32", "est-poe-32": "EST-PoE-32",
          "xiao-esp32s3": "XIAO ESP32-S3", "xiao-esp32c3": "XIAO ESP32-C3", "esp32-c3-supermini": "ESP32-C3 SuperMini", "xiao-esp32c6": "XIAO ESP32-C6",
          "esp32-c6-zero": "ESP32-C6-Zero", "esp32-s3-zero": "ESP32-S3-Zero", "esp32-c5-devkitc-1": "ESP32-C5-DevKitC-1"}


def read_presets() -> dict[str, dict[str, int]]:
    src = PRESETS_JS.read_text(encoding="utf-8")
    block = src[src.index("radioBoardTypes = ["):]
    block = block[:block.index("];")]
    out = {}
    for label, pins in re.findall(r"label: '([^']+)'[^\n]*?pins: \{([^}]*)\}", block):
        out[label] = {PRESET_KEYS[k]: int(v) for k, v in re.findall(r"(\w+): (\d+)", pins)}
    return out


def assign(b: dict, presets: dict) -> None:
    preset = b["preset"] if isinstance(b["preset"], dict) else presets[b["preset"]]
    by_gpio = {g: k for k, g in preset.items()}
    for p in b["pins"]:
        p["sig"] = by_gpio.get(p["gpio"]) if p["gpio"] is not None else None
        for k, pid in b["use"].items():
            if p["id"] == pid:
                p["sig"] = k
    found = {p["sig"] for p in b["pins"] if p["sig"]}
    if found != set(SIG):
        raise SystemExit(f"{b['name']}: signal(s) not on the drawn pins: {sorted(set(SIG) - found)}")


# ---------- rendering ----------
PW, PH, GAP = 104, 22, 78


def pill(x, y, k, anchor_right):
    c, t, n, label = SIG[k]
    x0 = x - PW if anchor_right else x
    nx = x0 + 13 if anchor_right else x0 + PW - 13
    tx = x0 + PW / 2 + 9 if anchor_right else x0 + PW / 2 - 9
    stroke = {"MISO": "#9aa0a6", "GND": "#6b7280"}.get(k, "#0003")
    return (f'<rect x="{x0}" y="{y-PH/2:g}" width="{PW}" height="{PH}" rx="6" fill="{c}" stroke="{stroke}"/>'
            f'<text x="{tx:g}" y="{y+4}" text-anchor="middle" font-size="11.5" font-weight="700" fill="{t}">{label}</text>'
            f'<circle cx="{nx}" cy="{y}" r="8" fill="{t}"/>'
            f'<text x="{nx}" y="{y+3.8:g}" text-anchor="middle" font-size="10" font-weight="800" fill="{c}">{n}</text>')


def svg(x, y, w, h, inner, title):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{x:g} {y:g} {w:g} {h:g}" width="{w:g}" height="{h:g}" '
            f'font-family="system-ui,-apple-system,Segoe UI,sans-serif" role="img"><title>{title}</title>'
            f'<!-- Generated by docs/tools/cablage_cc1101.py: do not edit. -->{inner}</svg>\n')


def render_board(b):
    out = []
    for p in (p for p in b["pins"] if p["sig"]):
        left = p["side"] == "L"
        lx = -GAP if left else b["W"] + GAP
        out.append(f'<line x1="{p["x"]}" y1="{p["y"]}" x2="{lx}" y2="{p["y"]}" stroke="{line_col(p["sig"])}" stroke-width="2"/>')
        out.append(pill(lx, p["y"], p["sig"], left))
        if p["gpio"] is not None:
            out.append(f'<text x="{lx+6 if left else lx-6}" y="{p["y"]-5}" font-size="10" font-weight="600" fill="{MUTED}" '
                       f'text-anchor="{"start" if left else "end"}">GPIO {p["gpio"]}</text>')
    silks = "".join(
        f'<text x="{p["silk_x"]}" y="{p["y"]+3.5}" font-size="9" fill="#e9e9e9" text-anchor="{"start" if p["side"] == "L" else "end"}" font-family="monospace">{p["silk"]}</text>'
        for p in b["pins"] if p["silk_x"] is not None)
    ys = [p["y"] for p in b["pins"]]
    top = min(-40, *(y - 20 for y in ys))
    bot = max(b["H"] + 60, *(y + 20 for y in ys))
    inner = b["body"](b) + "".join(pad(p["x"], p["y"]) for p in b["pins"]) + silks + "".join(out)
    return svg(-GAP - PW - 6, top, b["W"] + 2 * (GAP + PW + 6), bot - top, inner, b["title"])


def render_cc1101():
    """E07-M1101D seen from the top, as on its datasheet: header on the left, pin 1 top left."""
    X0, Y0, PI, W, H = 30, 30, 26, 300, 150
    pins = {}
    for r in range(4):
        pins[2 * r + 1] = (X0, Y0 + r * PI)
        pins[2 * r + 2] = (X0 + PI, Y0 + r * PI)

    def comp(x, y):
        return f'<rect x="{x}" y="{y}" width="9" height="5" fill="#e8e8e8" stroke="#999" stroke-width=".5"/>'

    def mhole(x, y):
        return f'<circle cx="{x}" cy="{y}" r="17" fill="#f1e6c8"/><circle cx="{x}" cy="{y}" r="12" fill="#f4f5f7"/>'

    s = (f'<rect x="0" y="0" width="{W}" height="{H}" rx="4" fill="#1d4fc4" stroke="#0d3a8a"/>'
         '<rect x="12" y="20" width="62" height="112" rx="2" fill="none" stroke="#fff" stroke-width="1.6"/>'
         + "".join(f'<text x="{x}" y="{y}" text-anchor="middle" font-size="11" fill="#fff">{t}</text>'
                   for x, y, t in ((X0, 14, 1), (X0 + PI, 14, 2), (X0, H - 4, 7), (X0 + PI, H - 4, 8)))
         + '<rect x="98" y="46" width="40" height="40" rx="3" fill="#1b1b1d"/><rect x="103" y="51" width="30" height="30" fill="#2a2a2e"/>'
         '<rect x="104" y="100" width="30" height="24" rx="3" fill="#d9dbde" stroke="#888"/>'
         '<text x="119" y="115" text-anchor="middle" font-size="6" fill="#666">26 MHz</text>'
         + "".join(comp(x, y) for x, y in ((100, 22), (126, 22), (150, 50), (150, 64), (164, 74), (178, 62), (150, 92), (168, 104), (186, 88)))
         + '<path d="M138,66 H230" stroke="#3d6fe0" stroke-width="3"/>' + mhole(212, 32) + mhole(212, 118)
         + '<text x="256" y="28" text-anchor="middle" font-size="10" fill="#fff">433M</text>'
         '<text x="258" y="134" text-anchor="middle" font-size="9" fill="#fff">V2.0</text>'
         + "".join(f'<rect x="240" y="{y-3.5}" width="46" height="7" rx="3.5" fill="#e0be5c" stroke="#9c7b25"/>'
                   f'<ellipse cx="248" cy="{y}" rx="8" ry="6" fill="#9aa0aa"/>' for y in (52, 75, 98))
         + '<rect x="284" y="38" width="16" height="74" rx="1.5" fill="#d8b34e" stroke="#9c7b25"/>'
         '<rect x="300" y="50" width="52" height="50" rx="2" fill="#e0be5c" stroke="#9c7b25"/>'
         + "".join(f'<line x1="{305+i*7}" y1="50" x2="{305+i*7}" y2="100" stroke="#a88a30"/>' for i in range(7))
         + '<rect x="352" y="58" width="10" height="34" rx="2" fill="#d8b34e" stroke="#9c7b25"/>'
         + "".join(pad(x, y) for x, y in pins.values()))
    PX = -60
    # Odd pins go straight left; even pins pass between the two columns, over (2, 4) or under (6, 8).
    x2 = pins[2][0]
    route = {1: [(PX, pins[1][1])], 3: [(PX, pins[3][1])], 5: [(PX, pins[5][1])], 7: [(PX, pins[7][1])],
             2: [(x2 - 13, pins[2][1]), (x2 - 13, -14), (PX, -14)],
             4: [(x2 + 14, pins[4][1]), (x2 + 14, -42), (PX, -42)],
             6: [(x2 + 14, pins[6][1]), (x2 + 14, H + 42), (PX, H + 42)],
             8: [(x2 - 13, pins[8][1]), (x2 - 13, H + 14), (PX, H + 14)]}
    out = []
    for n, pts in route.items():
        k = BYNUM[n]
        pts = [pins[n], *pts]
        out.append(f'<polyline points="{" ".join(f"{x},{y}" for x, y in pts)}" fill="none" stroke="{line_col(k)}" stroke-width="2"/>')
        out.append(pill(PX, pts[-1][1], k, True))
    return svg(PX - PW - 10, -60, W + PW + 146, H + 120, s + "".join(out), "Brochage du module CC1101 E07-M1101D")


def build() -> dict[str, str]:
    presets = read_presets()
    files = {"cablage-cc1101.svg": render_cc1101()}
    for key, b in BOARDS.items():
        b["name"] = key
        b["title"] = f"Câblage du CC1101 sur {TITLES[key]}"
        assign(b, presets)
        files[f"cablage-{key}.svg"] = render_board(b)
    return files


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--check", action="store_true", help="fail if a committed SVG differs from the generated one")
    ap.add_argument("--out", type=Path, default=OUT_DIR, help="output folder (default: docs/content/hardware/img)")
    args = ap.parse_args()
    stale = []
    for name, content in build().items():
        path = args.out / name
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != content:
                stale.append(name)
        else:
            path.write_text(content, encoding="utf-8")
    if stale:
        print("Out of date, run docs/tools/cablage_cc1101.py:", *stale, sep="\n  ")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
