---
fr_source: a7ed9f8c39c6
---

# System

The **Controller › System** page says which firmware version runs on the controller and what
state it is in, and gathers everything used to maintain it: update, backup, troubleshooting. It
reads as five tabs.

## The banner { #banner }

The banner, on the left on a computer and at the top of the page on a tablet and a phone, stays
shown whatever the tab. Its title says where the update stands; the line below reminds you of the
installed version and the channel (for example *v3.0.0 · Stable*).

| Title | Means |
|---|---|
| **Up to date** | no more recent version is published |
| **Update available** | a more recent version is published: see the [Updates](#update) tab |
| **Check disabled** | automatic checking is off; the icon turns gray |
| **Unable to check** | the browser cannot reach the list of published versions; the icon turns orange |

The `Check now` button runs the search again. On a tablet and a phone, it is no longer in the
banner: the one in the **Installed version** tile does the same.

The details give the channel, the uptime, the reason for the last restart, the free memory and the
version of the [rescue firmware](rescue-firmware.md): shown directly on a computer, behind
**Details** on a tablet.

On a phone, the banner keeps only one summary line: its ⋮ menu offers **Details**, which opens
this information in a panel, and **Help on this page**.

## Updates { #update }

![System, Updates tab](v3/img/systeme-update){ .on-glb }

A **Good to know** box first reminds you to make a [backup](#backup) before any update or
restore.

| Tile | What it shows or allows |
|---|---|
| **Installed version** | The version number, the state (*Your system is up to date*, *Update available*…), the time of the last check and the version of the **rescue firmware**. When a version is available, the tile shows the version offered, a link to its **release notes** and a button to install it. The **Choose another version** line lets you reinstall, go back or switch to a development build. |
| **Automatic check** | **Notify me of updates**: `Yes` / `No`. The check happens each time the interface opens; nothing is installed without your consent. |
| **Channel** | **Stable release** (a published version) or **Development build** (built at each code change, without being proven). |
| **Manual installation** | Without going through the Internet, with a file downloaded beforehand. **Install from a file** sends a `.bin` image made for your board (its name is shown under the button). **Restart on the rescue firmware** asks for confirmation, then restarts the controller on this minimal firmware, used to install a file or reset settings. |

It is **your browser**, not the controller, that fetches the published versions: it is the one
that must have Internet access.

Each update, online or by file, goes through the [rescue firmware](rescue-firmware.md): the
controller restarts on it, receives the image, then comes back on the new firmware. Your
configuration is not touched.

To go further: [Firmware updates](updates.md) and [Rescue firmware](rescue-firmware.md).

## Backup { #backup }

![System, Backup tab](v3/img/systeme-backup){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Backup** | `Back up` downloads a `.backup` file with the controller's whole configuration. The tile lists what it contains (devices, groups and rooms, schedules, repeaters, listened remotes, system, network, MQTT and radio settings) and what it never contains. |
| **Restore** | `Restore a backup` reinstalls all or part of a `.backup` file, this controller's own or that of an old controller it replaces. Before sending, the window shows what the file contains and what it will replace. v3 backups and older v2 backups (v2.4.6 and later) are accepted. |
| **Reset** | `Reset` erases the configuration to start again like a new controller. The network connection and the radio can be kept. |

**Never** in a backup: the Wi-Fi name and password, the MQTT username and password, the
interface's PIN code or password, the language packs. They stay those of the controller you
restore onto.

!!! warning "Never publish a backup file"

    It contains no password, but it does contain the radio addresses and rolling codes of your
    devices. Do not attach it to a forum post or a help request.

The reset opens a window that lists what will be erased: the devices, groups, rooms, schedules
and linked remotes; the settings, security (PIN, password, API token) and MQTT; the downloaded
languages and remote models; the pairing with the motors, which will no longer respond until they
are paired again or a backup is restored. It offers a backup, then two buttons, active once the
confirmation box is ticked:

* `Keep network and radio`: the controller restarts and comes back on your network, under the
  same hostname;
* `Erase everything`: the controller restarts on its fallback access point.

![Reset the controller panel](v3/img/systeme-fen-remise-a-zero){ .on-glb }

!!! danger "This cannot be undone"

    Only a backup made beforehand lets you go back.

To go further: [Restore the system](restore.md) and
[Anatomy of the backup file](backup-anatomy.md).

## System status { #status }

![System, System status tab](v3/img/systeme-status){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Hardware** | The chip, the processor and the hardware profile (see below). The **Status LED** button sets the board's status light: see [Status LED](status-led.md). |
| **Operation** | How long the controller has been running, how long its network connection (Wi-Fi or Ethernet) has been up, and the reason for the last restart. The two durations can differ: a network reconnection does not restart the controller. |
| **System memory (RAM)** | The free memory, with the lowest seen since startup and the largest contiguous block. The latter matters more than the total for stability: fragmented memory can refuse a large request even with plenty free. |
| **Flash memory** | The used share of the file system (language packs, internal backup), then the size and speed of the flash chip. |
| **Firmware space** | The used share of the partition that receives the firmware, that is, the margin left for future versions. Below, the same measurement for the **rescue firmware**. If it is marked *Missing or invalid*, the `Reinstall` button puts it back from the published versions: without it, neither updates nor the three power cuts work. |
| **Preventive restart** | Restarts the controller on its own to give it back all its memory: **Trigger** `Never`, `At a set time` or `Low memory`. See [below](#preventive-restart). |

### Preventive restart { #preventive-restart }

A change brings up the save bar at the bottom of the screen: nothing goes to the controller
before `Save`, and `Cancel` puts its values back. The restart waits for a quiet moment: no device
moving, no radio command waiting, no file being written nor installation in progress.

| Trigger | What the screen does not say |
|---|---|
| `At a set time` | The **Time** is the controller's, in the time zone chosen in [Preferences](../preferences/index.md). Without a known time (time server unreachable), nothing triggers. The **Frequency** counts from the last startup, not by the calendar: with `Every 3 days` and 03:30, a controller restarted on a Monday evening will restart on Thursday at 03:30. If no quiet moment comes up within the following hour, that slot is skipped. |
| `Low memory` | The threshold goes from 12 to 40 KB (16 by default). After a preventive restart for low memory, the controller waits 6 hours before watching again: it does not restart in a loop if memory stays low. |

**Next** (set time only) is only a display, calculated by the browser in its own time zone: it
can be off by some hours if the browser is not in the same time zone as the controller. The
restart itself is decided by the controller, whether the interface is open or not. **Last
preventive** gives the date, the cause and, for low memory, the largest block at the time of the
restart; it is forgotten at the next power cut. A preventive restart also shows as the reason for
the last restart.

### Hardware profile { #hardware-profile }

On a generic ESP32 board, the profile reads **Generic**: radio, LED and outputs are configured by
hand (see [Radio](../radio/index.md)).

!!! note "Note"

    The profile is **not a setting**: it depends on the installed firmware.

### Reason for the last restart { #restart-reason }

| Reason shown | Means |
|---|---|
| Power loss | normal startup after power-on |
| Reset button | the board's RESET button was pressed |
| Restart requested (interface or update) | intentional restart |
| Preventive restart (set time) or (low memory) | the [preventive restart](#preventive-restart) triggered |
| Internal error | the firmware hit an exception and restarted to protect itself |
| Safety restart, alone or followed by *(interrupts)* or *(task stalled)* | the watchdog stepped in: part of the code stayed stuck for too long |
| Wake from sleep | waking after a deep sleep |
| Insufficient supply voltage | the power supply was too weak or unstable |
| Unknown cause | the chip recorded no reason |

The first four are normal. For the others, the [Troubleshooting](#troubleshoot) tab shows the
firmware log and, after an internal error, the trace of the last crash.

## Troubleshooting { #troubleshoot }

![System, Troubleshooting tab](v3/img/systeme-troubleshoot){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Firmware log** | The controller's latest messages, the same as on its serial port: enough to understand a failure without a USB cable. **Debug logs** (`Yes` / `No`) makes the log detailed (radio frames sent, network requests…), as well as the browser console; only turn it on for troubleshooting, as it slows the controller down slightly. `Pause` freezes scrolling, `Copy` and `Download` retrieve the log. |
| **Last crash** | *No crash recorded.*, or the trace left by the last crash: the task running, the address where the firmware stopped, and whether it was this version or another. The trace is kept until you clear it; `Copy`, `Download` and `Clear` are under the trace. |
| **Browser** | **Reload the interface** reloads the page in this browser, if a display fault persists after an update. The controller's settings do not change. |

The log only keeps the most recent messages: the oldest are erased, and everything starts from
zero at restart. With debug logs, they scroll much faster. A
*messages erased before they could be read* line marks a gap, a *the controller restarted* line a
restart during reading.

!!! tip "Reporting a crash"

    Attach the trace of the last crash (`Copy`) to your report on GitHub ([About](#about) tab): it
    says where the firmware stopped.

If the interface no longer responds at all, or if the firmware itself no longer starts, see the
[rescue firmware](rescue-firmware.md#three-power-cuts) (three power cuts).

## About { #about }

![System, About tab](v3/img/systeme-about){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Help** | **Documentation** opens the guide. **Report an issue** opens a pre-filled bug report on GitHub; the `?` tooltip reminds you that issues are reserved for real firmware bugs and suggests asking a question in GitHub Discussions instead (see also [Help](../../../help/index.md)). |
| **Project credits** | The authors, the copyright and the license. |
| **Project contributors** | Those who contributed code, translations, tests or reports. A click on a name opens their GitHub profile. |

The credits are shown **in this order**:

1. **rstrouse**, *Original project author*: Robert Strouse created ESPSomfy-RTS, its radio and its
    protocol. This version rests on his work: **many thanks to him**.
2. **xkain**, *Author of this version*: the interface and the rework of the firmware's core.

This version is provided **without any warranty** and may be redistributed and modified under the
terms of the AGPL-3.0.

!!! important "These two credits are untouchable"

    The names of **rstrouse** (first) and **xkain** (second) must **always** appear in the
    interface credits, **with the same titles, the same rank and in the same order**. It is a
    condition of the license (additional term under section 7(b) of the AGPL-3.0): whoever
    redistributes this project, or a work derived from it, may not remove them, rename them,
    change their order or demote them. They may, however, **add their own name**, for their own
    changes, in an additional entry.

## Related pages { #related }

* [Firmware updates](updates.md)
* [Rescue firmware](rescue-firmware.md)
* [Status LED](status-led.md)
* [Restore the system](restore.md)
* [Anatomy of the backup file](backup-anatomy.md)
