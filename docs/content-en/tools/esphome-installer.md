---
fr_source: f5cfc2b1af5a
---

# Fallback installer: web.esphome.io

This page describes a **second path** to write the firmware to your ESP32: the **ESPHome**
project's flashing tool, **web.esphome.io**. It is a **fallback** when the
[ESPSomfy-RTS web installer](web-installer.md) does not work for you: it does not detect your
board, it fails while writing, or you simply want a second opinion.

It applies to both lines, v2.x and v3.x: only the **file name** to give changes.

!!! note "A third-party tool"

    web.esphome.io is developed and maintained by the ESPHome project, not by ESPSomfy-RTS. Its
    screens, labels and the screenshots below may change without this page knowing.

## What this tool does { #what-it-does }

It does not install ESPHome: with the "choose a file" option, it writes the image you give it to
the ESP32, **as is, from the first byte**. It is the `esptool` utility ported to the browser,
talking to the ESP32's bootloader through Web Serial — exactly what a command line would do,
without a command line.

Two reasons to use it: **nothing to install** on your computer (no Python, no `esptool`, no
PlatformIO), and the same procedure on Windows, macOS and Linux. The ESPSomfy-RTS image is
published as **a single file**: the bootloader, the partition table, the rescue firmware (on v3),
the firmware and the interface are already merged at their respective addresses, so the tool
needs to know nothing about the project to install it correctly.

## What you need { #requirements }

The requirements are the same as those of the [web installer](web-installer.md#requirements): a
browser that supports Web Serial, a **USB data cable** and, depending on your board, the CP2102 or
CH340 driver.

You also need **the complete image**, **unzipped**:

| Line | The file to take from the release | Key term |
|---|---|---|
| v3.x | `ESPSomfyRTS_<version>_factory_<board>.zip` | the word **factory** |
| v2.x | `SomfyController.onboard.<board>.bin.zip` | the word **onboard** |

**Unzip the archive**: it is the `.bin` it contains that you give to the tool, not the `.zip`. The
details of a v3 file name are explained in
[Understanding a file name](web-installer.md#file-names); for v2, see the
[v2.x installation guide](../v2/installation/guide.md).

!!! warning "Back up first"

    Writing erases **the whole ESP32**, configuration included. If a controller is already in
    service, make a backup first: see
    [Before installing, back up](web-installer.md#back-up-first).

## Step by step { #step-by-step }

!!! note "Language"

    The site follows your browser's language. The labels and screenshots below are those of the
    English version.

1. **Plug the controller** into your computer with the USB cable.
2. Open [**https://web.esphome.io/**](https://web.esphome.io/) in a compatible browser.
3. Click `Connect`.

    ![web.esphome.io Connect button](tools/img/installateur-esphome-1){ .on-glb width="80%" }

4. A window lists the serial ports. Choose yours — often named `USB Single Serial`, `CP210x` or
    `CH340` — then `Connect`.

    * *If no port appears: change the cable, or install the CH340 / CP210x driver matching your
        board.*

        ![Choosing the serial port](tools/img/installateur-esphome-2){ .on-glb width="80%" }

5. Click `INSTALL`, to the right of the blue `Prepare for first use` button — the latter would
    install ESPHome, which is not what we want.

    ![Install button](tools/img/installateur-esphome-3){ .on-glb width="80%" }

6. Click the button to choose a file and select the `.bin` unzipped above.

    ![Choosing the binary file](tools/img/installateur-esphome-4){ .on-glb width="80%" }

7. With the file chosen, click `INSTALL` again to start writing.
8. **The installation goes in three stages**: connecting to the device, completely erasing the
    ESP32, then writing — only at that point does a progress bar appear. **Do not close the tab
    and do not unplug the cable.**

    ![Cleaning](tools/img/installateur-esphome-5){ .on-glb width="32%" }
    ![Erasing](tools/img/installateur-esphome-6){ .on-glb width="32%" }
    ![Writing](tools/img/installateur-esphome-7){ .on-glb width="32%" }

9. A message announces the end of the installation, and the controller restarts by itself.

    ![Success](tools/img/installateur-esphome-8){ .on-glb width="80%" }

!!! note "Some boards need a gesture"

    The D1 Mini flashes as is, just by plugging it in; the WT32-ETH01 needs to be put into flash
    mode. See [Boards that do not enter write mode on their own](web-installer.md#write-mode) and
    [Components](../hardware/components.md).

## After the installation { #after }

The controller comes out without a network: it opens **its own Wi-Fi access point**, to run the
first startup wizard. What follows is described in
[Installation complete](web-installer.md#done) of the web installer, then, depending on your
line, in the [v3.x](../v3/controller/network/connection-wizard.md) or
[v2.x](../v2/configuration/connection.md) documentation.
