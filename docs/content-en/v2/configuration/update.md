---
fr_source: 225e03857685
---

# Updating

This page details the **three update windows** of the **Firmware** sub-tab, and the files they
use. For the tour of the tab itself — status readout, status banner, backup and restore — see
[Firmware](firmware.md).

---

## 1. Two halves, three windows { #two-halves }

The controller is made of two pieces, in two separate partitions:

* the **firmware**, the core of the system: the radio, the network, MQTT, the web server;
* **LittleFS**, the file partition: the web interface in front of you, and the language files.

The three windows differ by the halves they write.

| Window | Writes | Source of the file |
| --- | --- | --- |
| `GitHub Update` | **both** | downloaded by the controller from GitHub |
| `Firmware Update` | the firmware alone | a `.bin` from your computer |
| `LittleFS Update` | LittleFS alone | a `.bin` from your computer |

!!! tip "Tip"

    In the vast majority of cases, `GitHub Update` is the right answer: it is the only one that
    keeps both halves in step. The other two are for repairing a damaged half, installing a version
    you compiled yourself, or trying a fix before it is published.

## 2. The files of a release { #release-files }

A *release* publishes **thirteen files**, in three families. The sizes below are those of v2.6.0,
as an order of magnitude.

### The firmware, one variant per ESP32 model { #firmware-variants }

| File | For |
| --- | --- |
| `SomfyController.ino.esp32.bin` | Classic ESP32, without PSRAM |
| `SomfyController.ino.esp32wrover.bin` | ESP32 with PSRAM (WROVER) |
| `SomfyController.ino.esp32s2.bin` | ESP32-S2 |
| `SomfyController.ino.esp32s3_4mb.bin` | ESP32-S3, 4 MB flash |
| `SomfyController.ino.esp32s3_8mb.bin` | ESP32-S3, 8 MB flash |
| `SomfyController.ino.esp32c3.bin` | ESP32-C3 |

About 1.1 to 1.3 MB each. **This is the file the Firmware Update window asks for.**

### The interface, a single file for all ESP32s { #interface-file }

| File | For |
| --- | --- |
| `SomfyController.littlefs.bin` | all ESP32s, without distinction |

About 1.4 MB. It carries **no** model name, and this is not an oversight: this partition only holds
files — pages, scripts, images, languages — and no code compiled for a given processor. That is
also why the LittleFS window does not ask you which model you have. **This is the file the LittleFS
Update window asks for.**

### The full image, for an installation over USB { #full-image }

| File | For |
| --- | --- |
| `SomfyController.onboard.<model>.bin.zip` | one variant per model, the same six as above |

About 0.9 MB compressed. This image holds **everything**: the bootloader, the **partition table**,
the firmware and LittleFS. It is the only one that replaces the partition table, and therefore the
only way for a first installation or for crossing between v2.x.x and v3 (see below).

!!! note "Note"

    The controller ignores these archives completely: no remote update uses them. They are only
    for flashing over USB from a computer.

## 3. GitHub Update { #github-update }

<img class="on-glb" width="500" alt="GitHub update window" src="../img/mettre-a-jour-1-clair.webp#only-light" /><img class="on-glb" width="500" alt="GitHub update window" src="../img/mettre-a-jour-1-sombre.webp#only-dark" />

The window shows the installed version, the list of available versions, and the release notes of
the one you select. A **Read the announcement on GitHub** link leads to the *release* page. Get
into the habit of reading them before starting anything: that is where changes that call for action
on your part are flagged.


### The controller picks its file itself { #picks-file }

You do not point to a file: the controller reads its ESP32's model and works out the name from it.

| ESP32 detected | Criterion | File used |
| --- | --- | --- |
| ESP32-S3 | flash ≥ 8 MB | `esp32s3_8mb` |
| ESP32-S3 | otherwise | `esp32s3_4mb` |
| ESP32-S2 | — | `esp32s2` |
| ESP32-C3 | — | `esp32c3` |
| ESP32 | PSRAM present | `esp32wrover` |
| ESP32 | no PSRAM | `esp32` |

Then, once the firmware is installed, it goes on with `SomfyController.littlefs.bin`. **Your
configuration is written to the flash in between**, which explains why an update keeps it.

The progress bar therefore follows two downloads in a row. **Do not cut the power.** At the end,
the controller restarts.

### What the list holds { #list-content }

| Type | Label | What it is |
| --- | --- | --- |
| **Stable** | `vX.Y.Z` | Published version, tested, meant for daily use. It is the only type published today. |
| **Pre-release** | `vX.Y.Z` followed by `- Pre` | Version marked *pre-release* on GitHub. Selecting it shows a warning in red. |

### Why a version may be missing from the list { #missing-version }

The list is not GitHub's raw list of *releases*. For each version, the controller reads the **list
of file names** published and works out the models covered. Two filters then apply.

* **The firmware for your ESP32 must be published in that version.** If its name is not there, the
    version is not offered to you — and that is just as well.
* **Only the last five *releases* are looked at.** The controller asks GitHub for no more: a version
    older than those five will never appear, whatever your ESP32.

### Moving between v2.x.x and v3 { #v2-to-v3 }

If the selected version changes major number, the `Update` button is **disabled** and a red message
explains why:

> Upgrade to v3.0.0 is not possible due to a major partition table change. Manual USB flashing via
> the 'onboard' image is mandatory. Please refer to the documentation.

The block applies **both ways**: a v3.x.x, and all versions to come, will not be able to go back
down to v2.x.x through this window. The reason is in
[The files of a release](#release-files) — only the `onboard` image carries the
partition table, and it can only be installed over USB.

### Before starting { #before-starting }

!!! important "Important"

    The window offers a `Configuration backup` button, which downloads a `.backup` file in your
    browser. Take it. An update normally keeps the configuration, but this is the only precaution
    that costs nothing.

## 4. Firmware Update { #firmware-update }

<img class="on-glb" height="500" alt="Manual firmware update" src="../img/mettre-a-jour-2-clair.webp#only-light" /><img class="on-glb" height="500" alt="Manual firmware update" src="../img/mettre-a-jour-2-sombre.webp#only-dark" />

Installs a `SomfyController.ino.<model>.bin` you already have on your computer. **The system core
alone**: the web interface is not touched.

The window checks the file's **name** before sending it. A name that does not contain `.ino.` or
does not end in `.bin` is refused, with the message *This file is not a valid firmware binary
file.* So you cannot get the half wrong.

!!! warning "Warning"

    This check is on the name, **not on the model**. A binary meant for another ESP32 has a
    perfectly valid name and will be accepted: the controller then goes silent and has to be
    reflashed over USB. Check yourself that the end of the name matches the **Chip** line of the
    status readout.

## 5. LittleFS Update { #littlefs-update }

<img class="on-glb" height="500" alt="Manual interface update" src="../img/mettre-a-jour-3-clair.webp#only-light" /><img class="on-glb" height="500" alt="Manual interface update" src="../img/mettre-a-jour-3-sombre.webp#only-dark" />

Installs `SomfyController.littlefs.bin`. **The web interface alone**: useful for repairing a damaged
display without touching the firmware. The same name check, with the message *This file is not a
valid LittleFS binary file.*

!!! note "Note"

    This partition also carries the files of the four languages: replacing LittleFS, like a full
    flash over USB, reinstalls them all.

## 6. After an update { #after-update }

Clear the browser cache — the `Clear cache` button of the [Firmware](firmware.md) tab, or your
browser's own cache if the display stays odd. Without it, the browser may keep serving the old
interface on top of the new firmware.

---

## Next step { #next-step }

* [Firmware](firmware.md) — the full tab: the controller's status, backup and restore.
* [Backup file anatomy](../maintenance/backup-anatomy.md) — what a `.backup` holds, field by field.
* [Factory Reset](../maintenance/factory-reset.md) — starting from scratch when nothing answers any more.
