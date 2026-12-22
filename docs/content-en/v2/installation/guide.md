---
fr_source: d81c4dd5870f
---

# Installation guide

This page covers the **first installation** of ESPSomfy-RTS in v2.x: writing the whole ESP32 over
USB, from a browser, without installing anything on your computer — with the
[ESPSomfy-RTS web installer](../../tools/web-installer.md), or, as a fallback, with
[web.esphome.io](../../tools/esphome-installer.md). This is the way to go in two cases — an ESP32
that has never received this firmware, and a controller that runs today on **rstrouse**'s
original firmware.

Once the controller is in service, you never come back here: the following versions are installed
from the interface, in two clicks — see [Updating](../configuration/update.md).

---

## 1. Why over USB, and not from the interface { #why-usb }

The controller fits in two partitions, the firmware and the web interface, and a **partition
table** that says where each one starts. Updates through the interface rewrite the partitions,
never the table: they assume an ESP32 already divided to the right size.

The image called **onboard** is the only one that holds everything — bootloader, partition table,
firmware and interface. It overwrites the ESP32 from the first to the last byte, and that is
exactly what a first installation needs.

| Your situation | The way to go |
| --- | --- |
| New ESP32, or firmware from another project | **This page** — USB, `onboard` image |
| rstrouse's original firmware | **This page** — USB, `onboard` image |
| Already on this firmware | [Updating](../configuration/update.md), from the interface |

!!! warning "Warning"

    **Do not move from rstrouse's firmware to this one through its Firmware page.** This route is
    not supported: it only replaces one half of the system, and leaves an interface and a firmware
    that do not understand each other. The full installation over USB is the only way.

## 2. Requirements { #requirements }

A computer with a browser that supports Web Serial (Chrome, Edge, Brave, Opera, or Firefox 151 at
least), a **USB data cable** and the USB-serial driver of your board: everything is detailed in
[What you need](../../tools/web-installer.md#requirements), on the web installer page.

## 3. Downloading the right image { #download-image }

Open the page of the latest published version:
[**github.com/xkain/ESPSomfy-RTS/releases/latest**](https://github.com/xkain/ESPSomfy-RTS/releases/latest)
— the full list of versions is on
[the Releases page](https://github.com/xkain/ESPSomfy-RTS/releases).

Unfold its **Assets** section: it publishes thirteen files, and for an installation over USB
**only one concerns you**, the one whose name contains `onboard`.

<img class="on-glb" height="500" alt="Assets section of a release" src="../img/guide-d-installation-1-clair.webp#only-light" /><img class="on-glb" height="500" alt="Assets section of a release" src="../img/guide-d-installation-1-sombre.webp#only-dark" />

| Your ESP32 | The file to take |
| --- | --- |
| Classic ESP32, without PSRAM | `SomfyController.onboard.esp32.bin.zip` |
| ESP32 with PSRAM (WROVER) | `SomfyController.onboard.esp32wrover.bin.zip` |
| ESP32-S2 | `SomfyController.onboard.esp32s2.bin.zip` |
| ESP32-S3, 4 MB flash | `SomfyController.onboard.esp32s3_4mb.bin.zip` |
| ESP32-S3, 8 MB flash | `SomfyController.onboard.esp32s3_8mb.bin.zip` |
| ESP32-C3 | `SomfyController.onboard.esp32c3.bin.zip` |

With the **ESPSomfy-RTS web installer**, give the archive **as it is**: it reads the `.zip`
itself. With **web.esphome.io**, **unzip it** to get the `.bin` it contains: that is the file you
will give the tool.

!!! tip "Tip"

    The twelve other files are only used for updates of a controller already installed, and their
    role is detailed in
    [The files of a release](../configuration/update.md#release-files).

## 4. Before overwriting: the backup { #backup-first }

If a controller is already in service — on this firmware or on rstrouse's — **take a backup before
flashing**. The `onboard` image erases the whole ESP32, configuration included: devices, groups,
rooms, network, everything disappears.

From the current interface, `System` tab > `Firmware` sub-tab, the `Backup` button
downloads a `.backup` file in your browser. Put it aside: you will load it again after the
installation.

## 5. Flashing over USB { #flash-usb }

Two tools, which write the same image:

<div class="grid cards" markdown>

-   :material-usb-flash-drive:{ .lg .middle } **[ESPSomfy-RTS web installer](../../tools/web-installer.md)**

    ---

    **The recommended way.** Choose **Upload**, then the **v2.x images** tab and your `onboard`
    file. Serial logs are built in.

-   :material-lifebuoy:{ .lg .middle } **[Fallback installer: web.esphome.io](../../tools/esphome-installer.md)**

    ---

    If the first one does not work for you. A third-party tool, described step by step, with
    screenshots.

</div>

!!! note "Some boards need a gesture"

    The D1 Mini flashes as it is, just by plugging it in; the WT32-ETH01 needs to be put into
    flash mode. See [Components](../../hardware/components.md).

## 6. First startup { #first-startup }

The controller comes out of the factory without a network: it therefore opens its **own Wi-Fi
access point**.

1. From a phone or a computer, connect to the `ESPSomfyRTS` network, without a password.
2. Open `http://192.168.4.1`.
3. If the interface looks incomplete, force the browser to refresh: **Ctrl + F5** on Windows and
    Linux, **Cmd + Shift + R** on Mac.
4. **Choose the interface language.** Since v2.6.3, a window asks for it the first time the
    interface opens: English, Français, Deutsch or Español. Your browser's language is ticked in
    advance. `CONTINUE` applies the choice and reloads the page; the cross keeps the current
    language.

    <img class="on-glb" width="500" alt="Language choice" src="../img/guide-d-installation-langue-clair.webp#only-light" /><img class="on-glb" width="500" alt="Language choice" src="../img/guide-d-installation-langue-sombre.webp#only-dark" />

    Either way, the question does not come back: the language is then changed in
    [Options](../configuration/options.md). A controller that already had a saved language, or on
    which a backup was restored, does not ask it.

5. Enter your network — the full procedure, Wi-Fi as well as Ethernet, is in [Connection](../configuration/connection.md).

## 7. If you came from rstrouse's firmware { #from-rstrouse }

Load your `.backup` again from the `System` tab > `Firmware` sub-tab. Your **devices, groups and
remote addresses** are taken back: your motors do not need to be paired again.

* **A compatibility warning shows during the restore.** It is expected, and does not mean a
    failure.
* **The GPIO assignment is not restored.** The board selector introduced by this fork cannot guess
    it from an older file: it has to be done again by hand in the `Radio` tab — see
    [Configuring the radio](../radio/configure.md).

!!! important "Important"

    If your backup refuses to load, [open an
    issue](https://github.com/xkain/ESPSomfy-RTS/issues). The file can be analyzed and fixed by
    hand to become readable again.

---

## Next step { #next-step }

* [Connection](../configuration/connection.md) — joining your network, over Wi-Fi or Ethernet.
* [Dashboard](../dashboard.md) — the tour of the interface, screen by screen.
* [Updating](../configuration/update.md) — the following versions, from the interface.
