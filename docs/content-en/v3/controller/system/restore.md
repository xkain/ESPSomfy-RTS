---
fr_source: 4a9c0a986efb
---

# Restore the system

Reinstalls all or part of a `.backup` file: this controller's own, or that of an old controller
this one replaces. The window opens from the **Backup** tab of the [System](index.md#backup) page,
`Restore a backup` button, or from the `Restore a backup` link of the first setup wizard.

![Restore window](v3/img/systeme-fen-restauration){ .on-glb }

!!! note "Note"

    If it is the **web interface itself** that is damaged (not just the configuration), this
    window cannot help you: it is part of that same interface. The interface is part of the
    firmware: reinstall it from the [rescue firmware](rescue-firmware.md#install).

## The file is read before sending { #read-first }

Choosing a file sends nothing: your browser reads it first, and the window shows what it
contains. For a v3 backup, a card sums up the file (name, size, date) with three chips:

| Chip | What it says |
|---|---|
| `This controller` or `Another controller` | whether the backup was made on this controller or on another one |
| version | the version of the firmware that made it, for example `v3.0.0` |
| chip · board | the original chip and board model; in orange if they differ from this controller |

A backup in the **old format** (v2) is not read by the browser: the `Old format` chip flags it,
and the rows show neither counts nor summary. It is the controller that reads it when it is sent.

## What to restore { #what-to-restore }

One `Yes` / `No` row per part of the file. The counter at the top right (`1 of 7`) and the
`Restore (1)` button say how many parts will be reinstalled.

| Row | What it restores | What the row shows |
|---|---|---|
| **Devices, groups and rooms** | your devices, their groups and their rooms | the counts in the file and those on the controller |
| **Schedules** | your timed schedules | follows the row above |
| **Scenes** | your [scenes](../../home/scenes/index.md) | follows the row above |
| **Repeaters** | the list of radio repeaters | the counts in the file and on the controller |
| **Listened remotes** | the listened remotes and sensors, with their name | same |
| **System settings** | hostname, NTP, appearance, dashboard, status LED, geographic position, preventive restart | the file's hostname |
| **Network settings** | Wi-Fi or Ethernet, DHCP or fixed address | the connection type and the address |
| **MQTT settings** | the broker's address and the topics | the broker, or `Disabled` |
| **Radio settings** | the radio module: pins, frequencies, power | the frequency |

By default, only the first row is on `Yes`. From the setup wizard, all of them are except
**Network settings**: the wizard sets the network right after.

!!! warning "Schedules and scenes follow the devices"

    A schedule or a scene targets its devices by number: they cannot be restored without them,
    nor outlive them. Their switch is grayed out and follows that of **Devices, groups and
    rooms**. Restoring the devices therefore also replaces **all** the controller's schedules and
    scenes with those of the file, even if you only wanted to get your devices back. The window
    names the schedules that will disappear (*Missing from the file, so deleted: Weekday
    wake-up*), and a v2 backup, which never has scenes, flags it: *Old format, without scenes:
    Yes deletes the current scenes (3).*

A row in orange flags what will be lost or needs checking:

- **Missing from the file: Yes empties the current list (n).**: the file has no repeater, no
  listened remote or no scene, while the controller has some. A file with no device, group or
  room at all also sets the first row to `No` by itself.
- **Same ID**: two devices or remotes would carry the same radio address after the restore. A
  duplicate device gets a new ID and will need pairing again; a duplicate remote is skipped.
- **Backup from another board** or **from another chip** (radio row): with another board, check
  the pins in [Radio](../radio/index.md) afterwards; with another chip, this controller's radio
  wiring is kept, only the settings (frequencies, power…) are taken over.
- **File older than v2.5.0**: the radio pins will not be restored correctly.

!!! note "Rolling codes never go backwards"

    For a radio address the controller already knows, it keeps the higher of the two rolling
    codes: an old backup does not send a device backwards, which would keep it from obeying. See
    the file's [reading rules](backup-anatomy.md#reading-rules).

!!! warning "Never in a backup"

    The Wi-Fi name and password, the MQTT username and password, the interface's PIN code or
    password, and the language packs are never backed up: this controller's own always stay. The
    Ethernet wiring of another board is ignored too: it only applies to that board.

## Accepted file { #accepted-file }

A `.backup` file of 64 KB at most: beyond that, it is refused as implausible for a backup. v3
backups (NDJSON) and older v2 backups, from v2.4.6 on, are accepted. See
[Anatomy of the backup file](backup-anatomy.md).

## How it goes { #steps }

`Restore` asks for confirmation, then sends the file. Once started, the restore can no longer be
interrupted: the window no longer closes, keep the controller powered. The controller applies the
chosen parts, then **restarts**, whichever rows are on `Yes`. The interface reconnects on its own
when it comes back.
