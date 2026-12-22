---
title: Moving from v2 to v3
fr_source: cf67b597e132
---

# Moving from v2 to v3

You have a controller on **v2.x** and want to move to **v3.x**? The path takes three steps:
**back up, flash, restore**. Your setup, rolling codes included, comes back intact.

## Why migrate { #why }

v3 brings a redesigned, simpler interface with many more features. The firmware has also changed
a lot, bringing you a significant gain in performance. What it adds:

- **Schedules**: the controller moves its devices and groups on its own, with no home automation
  system, at a fixed time or at sunrise and sunset, with several times per schedule.
  → [Schedules](home/schedules/index.md)
- **Scenes**: several devices, each at its own position, in a single command.
  → [Scenes](home/scenes/index.md)
- **A redesigned interface**: a dashboard of cards, commands for the whole home or one room, a
  Home page that brings rooms, groups and devices together, and a virtual remote drawn like a
  real one.
  → [Dashboard](dashboard/index.md) · [Home](home/index.md) ·
  [Virtual remote](dashboard/virtual-remote.md)
- **Fourteen languages** instead of four.
  → [Manage languages](controller/preferences/languages.md)
- **A rescue firmware**: it installs updates and resets settings item by item, even when the main
  firmware no longer starts.
  → [Rescue firmware](controller/system/rescue-firmware.md)
- **Updates from the browser**, checked before they are written and confirmed after 60 seconds of
  normal operation. Every v3 release stays installable.
  → [Updates](controller/system/updates.md)
- **Dry contacts become switches**: On/Off instead of a percentage, and a pulse mode.
  → [Device types](home/devices/create.md#types)
- **Listened remotes**: presses on unpaired Somfy remotes are passed on to Home Assistant.
  → [Triggers](home-automation/triggers.md)
- **Troubleshooting in the interface**: the firmware's serial output, the last crash and a
  preventive restart.
  → [Troubleshooting](controller/system/index.md#troubleshoot)
- **The ESP32-C6** joins the supported boards.
  → [Components](../hardware/components.md)
- **Home Assistant**: the integration works with v2 and v3 alike; with v3 it adds scenes,
  schedules, the whole-home command and listened remotes.
  → [Firmware v2 or v3](../home-assistant/index.md#v2-or-v3)

## What to know first { #before }

!!! warning "This is not a one-click update"

    This major version change is **not** offered by the
    [Firmware updates](controller/system/updates.md) page: the partition layout changed
    between the two. The migration goes through a **full USB flash**, with the
    [Web installer](../tools/web-installer.md), which **erases the whole memory** of the
    controller. Hence the backup first.

You need:

- the controller **plugged in over USB** to a computer, with the driver for its USB-serial
  converter (CP2102 or CH340 depending on the board);
- a compatible browser, as for the Web installer.

## 1. Back up (first of all) { #backup }

In the v2 interface, [Firmware](../v2/configuration/firmware.md#backup-restore) page,
the `Back up` button produces a `.backup` file. Keep it safe: it holds your devices, groups,
rooms, repeaters and settings, **and the rolling codes**, without which your motors would stop
answering.

!!! tip "A v2 backup restores on v3"

    Your v2 backups are compatible with v3, including those from rstrouse's original firmware
    (from v2.4.6 on).

!!! danger "Write down what is never backed up"

    The **Wi-Fi name and password**, the **MQTT username and password**, and the interface's
    **PIN code or password** are **never included** in a backup. Write them down before
    flashing: you will have to type them in again.

## 2. Flash v3 { #flash }

Follow the [Web installer](../tools/web-installer.md) page: connecting the board, choosing the
version, writing. Keep in mind that the installation starts with a **full erase** of the memory.

If the installer does not work for you, the [fallback installer](../tools/esphome-installer.md)
writes the same image with a third-party tool.

At the end, the controller restarts. Having no Wi-Fi credentials any more, it opens its
**fallback access point**: connect to it to start the first-start wizard (see
[Connection wizard](controller/network/connection-wizard.md)).

## 3. Restore the backup { #restore }

The easiest way is to restore right from the first-start wizard: its `Restore a backup` link
opens the restore set to bring back everything except the network, which the wizard has just
set. Later, the same window opens from the **System** page, **Backup** tab, `Restore a backup`
button. The rows are detailed on the [Restoring the system](controller/system/restore.md) page.

- A v2 backup is marked `Old format`: the window does not show its content, the controller
  reads it.
- Set to `Yes` what you want back: devices, MQTT, radio…
- The controller **restarts** once the chosen parts are applied.
- **Then type in again** the MQTT username and password, and turn the interface's security back
  on if you used it. If your v2 PIN code contained letters, choose one made of digits: v3 only
  accepts digits.

!!! note "Backup older than v2.5.0"

    The radio pin settings of an older file are not restored correctly: check them in
    [Setting up the radio](controller/radio/index.md).

## After the migration { #after }

- **Check your devices** in the interface: positions, names, etc.
- If you use **Home Assistant**, see the page of the
  [dedicated integration](../home-assistant/index.md) and its
  [installation through the Marketplace (formerly HACS)](../home-assistant/installation.md#marketplace).
- If something goes wrong, [help](../help/index.md) gathers the diagnostic pages.

The [v2.x documentation](../v2/index.md) stays available as long as you have controllers on v2.
