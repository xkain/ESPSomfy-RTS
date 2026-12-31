---
fr_source: 4ca5aa2a4055
---

# Build the firmware

The [web installer](../../tools/web-installer.md) writes an already compiled firmware: that is the
normal path. This page is for those who want to build it themselves, to try a change, follow the
`main` branch or prepare a *pull request*.

## What you need { #requirements }

| Tool | Role |
|---|---|
| **Git** | get the repository |
| **Python 3** | PlatformIO and the build scripts |
| **PlatformIO** | compile: on the command line (`pip install platformio`) or the VS Code extension |
| **esptool** | assemble and write the image (`pip install esptool`) |
| A **USB data cable** and the board's driver | see [What you need](../../tools/serial-logs.md#requirements) |

Three tools are optional: `zopfli` (`pip install zopfli`), `esbuild` and `cwebp`. They shrink the
interface built into the firmware and check its CSS. Without them, the build goes through with a
warning.

```bash
git clone https://github.com/xkain/ESPSomfy-RTS.git
cd ESPSomfy-RTS
pip install platformio esptool zopfli
```

## Choosing the environment { #environments }

A PlatformIO environment matches a board. The rescue firmware, for its part, is built per chip
family: that is the **Rescue** column.

| Board | Firmware | Rescue | Bootloader |
|---|---|---|---|
| Generic ESP32 | `esp32` | `esp32` | `0x1000` |
| ESP32 with PSRAM (WROVER) | `esp32psram` | `esp32` | `0x1000` |
| ESP32-C3 | `esp32c3` | `esp32c3` | `0x0` |
| ESP32-S3 | `esp32s3` | `esp32s3` | `0x0` |
| ESP32-C6 | `esp32c6` | `esp32c6` | `0x0` |
| ESP32-C5 | `esp32c5` | `esp32c5` | `0x2000` |

All boards have the same 4 MB partition table, whatever the real size of their flash memory. The
factory language is English; the others are downloaded from the interface.

!!! warning "The `esp32_dev` environment"

    It is used to run the interface from another computer during development, and adds traces.
    Never distribute a firmware built with it.

## Compiling { #compile }

Two programs, with the board's environment (here a generic ESP32):

```bash
pio run -e esp32
pio run -d install -e esp32
```

The first command builds the firmware: `.pio/build/esp32/firmware.bin`. The second builds the
[rescue firmware](../controller/system/rescue-firmware.md): `install/.pio/build/esp32/firmware.bin`.
The web interface is built along the way from `data-dev/` and built into the firmware: there is
no file system image to write.

A firmware you build yourself has the commit in its version, for example `v3.0.0-a1b2c3d`, followed by
`-dirty` if some changes were not committed to git. The interface shows it as a **development**
version.

!!! tip "ESP32-C6 and ESP32-C5"

    The C6 and the C5 use a different PlatformIO platform from the other chips. After a build for
    another chip, `pio run -e esp32c6` (or `esp32c5`) fails within a few seconds (`TypeError`):
    run `pio pkg install -e esp32c6` (or `esp32c5`), then build again.

Before compiling, scripts check the language files, the partition table and the configuration
format. When one of them stops the build, its message and what to do are in
[tools/README.md](https://github.com/xkain/ESPSomfy-RTS/blob/main/tools/README.md#when-the-build-stops).

## First installation { #first-install }

A new board, or one that carried another firmware, receives a **complete image**: bootloader,
partition table, rescue firmware and firmware, gathered in a single file. This is what the web
installer does.

!!! danger "Everything is erased"

    As with the web installer, the board's memory is entirely erased: settings, devices and
    pairings included. On a controller already in service, [back up](../controller/system/index.md)
    first, or go through the [update](#update).

**1. Prepare the boot selection.** The script writes `otadata.bin` and shows the three addresses
the next steps need:

```bash
python3 tools/factory_layout.py partitions_common_4mb.csv otadata.bin
```

It shows `0xe000 0x10000 0x140000`: boot selection, rescue firmware, firmware.

**2. Assemble the image.** The first number is the bootloader address, taken from the
**Bootloader** column of the table (`0x1000` for an ESP32, `0x2000` for an ESP32-C5, `0x0` for the others):

```bash
esptool --chip esp32 merge-bin -o factory.bin \
  0x1000 .pio/build/esp32/bootloader.bin \
  0x8000 .pio/build/esp32/partitions.bin \
  0xe000 otadata.bin \
  0x10000 install/.pio/build/esp32/firmware.bin \
  0x140000 .pio/build/esp32/firmware.bin
```

**3. Erase the board and write the image**, always at address `0x0`, whatever the chip:

```bash
esptool --chip esp32 erase-flash
esptool --chip esp32 write-flash 0x0 factory.bin
```

For the other chips, replace `esp32` with `esp32c3`, `esp32s3` or `esp32c6` in `--chip` and in
the paths. The board then restarts as after the web installer: on its
[access point](../../help/access-point.md).

!!! note "esptool 4"

    The commands above follow esptool 5. With version 4, write `merge_bin`, `erase_flash` and
    `write_flash`.

!!! tip "No port, or “port busy”?"

    The causes are the same as for reading the serial port: a cable that only charges, missing
    driver, permissions on Linux, a console left open. See
    [Serial port logs](../../tools/serial-logs.md#nothing-shows). If the board does not
    go into write mode, hold its **BOOT** button down at the start of writing.

## Updating a board already installed { #update }

On a controller already running v3, only the firmware changes: no cable and no erasing. In
**System**, **Manual installation** tile, **Install from a file**, then drop
`.pio/build/<environment>/firmware.bin`. Settings are kept. The details are in
[Manual update](../controller/system/updates.md#manual).

Over the cable, PlatformIO's **Upload** button (or `pio run -e esp32 -t upload`) writes the
firmware in its place, without touching the rescue firmware. It is therefore only suitable for a
board that has already received a complete first installation.

## Related pages { #related }

* [Web installer](../../tools/web-installer.md)
* [Rescue firmware](../controller/system/rescue-firmware.md)
* [Serial port logs](../../tools/serial-logs.md)
* [Propose your work](index.md#propose)
