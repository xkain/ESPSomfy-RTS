---
fr_source: 7b624b287dd5
---

# Firmware

This page covers the **Firmware** sub-tab of the **System** tab: the ESP32's health, updates,
backup and restore, and the project's credits. The settings are described in the order in which
they appear on screen.

---

<img class="on-glb" width="100%" src="../img/firmware-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/firmware-1-sombre.webp#only-dark" />

## 1. The controller's status { #status }

The first block cannot be set: it is a readout.

| Line | What it shows |
| --- | --- |
| **Chip** | The ESP32 model detected (`ESP32`, `ESP32-S2`, `ESP32-S3`, `ESP32-C3`…). |
| **Processor** | The number of cores and the processor frequency, for example `Dual-Core @ 240 MHz`. |
| **System Memory (RAM)** | The bytes currently free, then two markers: **Min Level**, the lowest ever reached since startup, and **Max Block**, the largest contiguous block still allocatable. |
| **Flash Memory** | The total flash size in MB and **its** bus speed in MHz, then the file system's free space out of its total, in KB, and the percentage used. |
| **Uptime** | How long the controller has been running, and how long its network connection has held. |

!!! note "Note"

    The MHz of the **Flash Memory** line are those of the flash bus, not those of the processor —
    that one is on the **Processor** line just above. It is normal to see two different
    frequencies.

!!! note "Note"

    The **Uptime** line only appears in this tab on narrow screens. On a wide screen, the
    information is already shown permanently in the top bar, so it is not repeated here.

The two RAM markers are for diagnosis. The **Max Block** often matters more than the total free: an
encrypted connection needs a block in a single piece, and can fail while memory seemingly remains
— simply scattered. A **Max Block** that collapses over the hours is the sign to watch.

## 2. The status banner { #status-banner }

Just below, a banner sums up the situation.

| Color | Message | Meaning |
| --- | --- | --- |
| Green | *Your system is up to date* — *No action is required* | The installed version is the latest published. |
| Red | *Update available* — *Version X is ready to be installed* | A more recent version exists. |
| Red | *Manual action required* — *Version X requires a mandatory USB flash.* | The jump asked for cannot be done remotely — see [Updating](update.md). |

<img class="on-glb" width="850" alt="Update available banner" src="../img/firmware-2-clair.webp#only-light" /><img class="on-glb" width="850" alt="Update available banner" src="../img/firmware-2-sombre.webp#only-dark" />

!!! tip "Tip"

    The red banner is **clickable**: it opens the GitHub update window directly. The same warning
    also appears at the top of the interface's other pages, clickable as well.

If you turned off **Updates** in [Options](options.md), this banner stays green whatever happens:
without a check, the controller cannot know that a version exists.

## 3. Updates { #updates }

Three buttons, which each open a window.

| Button | What it says |
| --- | --- |
| `GitHub Update` | *Recommended update (Firmware + LittleFS)* — the controller downloads both halves from GitHub and picks the files for your chip itself. |
| `Firmware Update` | *Local update of the system core (.bin)* — a file from your computer, the web interface is not touched. |
| `LittleFS Update` | *Local update of the web interface only (.bin)* — the opposite: the interface and the languages, without touching the firmware. |

!!! tip "Tip"

    `GitHub Update` is the right answer in the vast majority of cases: it is the only one that
    keeps both halves in step.

The details of each window, the files published by a *release* and choosing the one that matches
your chip, the reasons why a version may not appear in the list, and moving between v2 and v3: see
**[Updating](update.md)**.

## 4. Clearing the cache { #clear-cache }

Forces the browser to reload the interface. Do it every time **after** an update: without it, the
browser may keep showing the old interface, with oddities on screen. If it persists, clear the
cache from your browser itself.

## 5. Documentation and reporting { #docs-reporting }

* `Documentation` — opens this configuration guide.
* `Report an issue` — opens a pre-filled bug report form on GitHub.

!!! important "Important"

    This form is for **firmware bugs** only. For a configuration question or an installation to
    fine-tune, turn instead to this documentation, to
    [the Discussions space](https://github.com/xkain/ESPSomfy-RTS/discussions) or to the
    [HACF forum](https://forum.hacf.fr/t/espsomfy-rts-pour-la-gestion-de-vos-volets-rts-nouvelle-version/77935):
    you will get an answer faster there.

## Backup and restore { #backup-restore }

<img class="on-glb"  height="720" alt="Restore window" src="../img/firmware-3-clair.webp#only-light" /><img class="on-glb"  height="720" alt="Restore window" src="../img/firmware-3-sombre.webp#only-dark" />

* **Backup** — downloads a `.backup` file holding your whole configuration. Keep it somewhere other
    than on the controller. Its format is documented on the
    [Backup file anatomy](../maintenance/backup-anatomy.md) page.
* **Restore System** — opens the window above: you first choose **what** you want to restore, then
    the file, then you upload.

### The six restore boxes { #restore-boxes }

| Box | What it brings back | Ticked by default |
| --- | --- | --- |
| **Restore devices and groups** | Rooms, devices and groups, with their radio addresses and rolling codes | Yes |
| **Restore repeaters** | The repeater addresses | No |
| **Restore system settings** | Hostname, time zone, NTP server, language, color, uPnP, update check | No |
| **Restore network settings** | Connection type, DHCP or fixed IP, and the Ethernet wiring | No |
| **Restore MQTT settings** | Host, port, topics and discovery | No |
| **Restore radio settings** | Frequency, bandwidth, power, pins and board preset | No |

!!! warning "Warning"

    **Tick "Restore system settings" as soon as you tick network, MQTT or radio.**

    The announced length of the system settings block is shorter than the real block. When this box
    is unticked, the controller skips this block according to the announced length and starts
    reading the next ones fourteen bytes too early: the network or radio settings are then rebuilt
    from shifted data, then saved as they are. In one measured case, the connection type came back
    as "undefined" and the IP address as `1`.

    Ticking "Restore system settings" puts the reading back on track and has no drawback. See
    [Backup file anatomy](../maintenance/backup-anatomy.md) for the details of the format.

!!! note "Note"

    Two things never come back from a backup:

    * **The passwords** for Wi-Fi and MQTT, which are not written into it. They have to be entered
        again.
    * **The Ethernet wiring**, if you restore onto a controller other than the one that produced the
        file. This is intended: that wiring describes the original board, not yours.

## Credits { #credits }

* **Project Author** — **xkain**, development of this interface and of this version.
* **Historical Author** — **rstrouse**, author of the original ESPSomfy-RTS project.
* **Project Contributors** — **y-streibel-uiris**, **glich34**, **dirstel**, **Peethiplatsch**, **jcrespoc** and **olliemaller**

---

## Next step { #next-step }

* [Updating](update.md) — the three windows in detail, and the files of a *release*.
* [Backup file anatomy](../maintenance/backup-anatomy.md) — the format of the `.backup` file, record by record.
* [Factory Reset](../maintenance/factory-reset.md) — going back to the factory state, in two levels.
* [Serial port logs](../../tools/serial-logs.md) — reading the controller's messages when the interface is no longer enough.
