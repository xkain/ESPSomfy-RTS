---
fr_source: d2a8426443af
---

# Anatomy of the backup file

!!! note "Note"

    This page documents the `.backup` file produced by the `Back up` button of the **Backup** tab
    of the **Controller › System** page (see [System](index.md#backup)). It is meant for anyone
    who wants to inspect, edit by hand or script a backup file — it is not a prerequisite for
    using [Restore the system](restore.md) day to day.

Since v3.0.0, the backup is written in **NDJSON** format: one line per item (a device, a group, a
schedule…), each line being a small, complete JSON object. The file can be read and edited with
any text editor, and a damaged line does not prevent reading the others.

The old positional format is no longer written, but it is **still read**: a backup made on a
v2.x.x restores as is. Its description is kept further down, in
[Old positional format](#positional-format).

!!! warning "A file never to publish"

    The file contains **no password**, but it does contain, in clear text, the **radio address**
    and the **rolling code** of each device and each group. These two values are enough to build
    valid radio commands in place of the controller, **without going through its PIN code**.
    Never paste a backup as is into a forum or a help request.

## The NDJSON format { #ndjson-format }

### Principle { #principle }

* **One line = one JSON object**, ended by a line break.
* The **`rec`** key says what the line describes: `meta`, `settings`, `shade`…
* The other keys carry **the same names as the controller's HTTP API** (`upTime`,
  `remoteAddress`…). Their order in the line does not matter.
* Numbers are numbers, texts are strings in quotes, lists (linked remotes, members of a group)
  are arrays of the length needed.

!!! note "Note"

    All the values below are **fictitious**. A real file can be recognized by its first line,
    which always starts with `{"rec":"meta"`.

```json
{"rec":"meta","fmt":1,"fw":"v3.0.0","serverId":"A1B2C3","chip":"ESP32-D0WD-V3","profile":"GENERIC","created":"2026-11-17T21:14:45.492+0000"}
{"rec":"settings","hostname":"ESPSomfyRTS","ntpServer":"pool.ntp.org","posixZone":"CET-1CEST,M3.5.0,M10.5.0/3","accentColor":"#2563eb","catColors":"","ssdpBroadcast":true,"checkForUpdate":true,"language":"en","headerMobileDisplay":0,"showRadioActivity":false,"themeMode":0,"showMovementIndicator":true,"ledPin":2,"ledActiveLow":false,"ledAddressable":false,"ledColorOrder":0,"ledColorActivity":"#ffffff","ledRfBlink":true,"dashCompact":0,"dashOrder":0,"sidebarMode":0,"dashLayout":4,"dashHideS":0,"dashHideG":0,"homeName":"My home","geoLat":48.85,"geoLon":2.35,"arMode":0,"arHour":3,"arMinute":30,"arDays":7,"arHeapKb":20}
{"rec":"room","roomId":1,"name":"Lounge","sortOrder":0}
{"rec":"shade","shadeId":1,"paired":true,"shadeType":4,"remoteAddress":100101,"name":"Lounge bay window","tiltType":0,"proto":0,"bitLength":56,"upTime":30000,"downTime":26300,"tiltTimeUp":7000,"tiltTimeDown":7000,"tiltDeadTime":0,"tiltSteps":0,"tiltExtraSteps":0,"stepSize":100,"flags":0,"myPos":-1,"myTiltPos":-1,"currentPos":0,"currentTiltPos":0,"flipCommands":false,"flipPosition":false,"repeats":1,"sortOrder":0,"gpioUp":0,"gpioDown":0,"gpioMy":0,"gpioFlags":0,"roomId":1,"ledFeedback":true,"tiltFirstOnOpen":true,"tiltFirstOnClose":true,"slackUp":400,"slackDown":250,"upMidTime":17200,"downMidTime":11000,"outputMode":0,"pulseTime":200,"stateVocab":0,"setupSteps":7,"lastRollingCode":247,"linkedRemotes":[200301],"favPos":[25,50,75],"favTilt":[]}
{"rec":"group","groupId":1,"groupType":0,"remoteAddress":100201,"name":"Ground floor","proto":0,"bitLength":56,"repeats":1,"sortOrder":0,"flipCommands":false,"roomId":0,"ledFeedback":false,"lastRollingCode":18,"linkedShades":[1]}
{"rec":"remoteName","address":200301,"name":"Lounge remote"}
{"rec":"schedule","scheduleId":1,"name":"Evening closing","dayMask":127,"hour":21,"minute":30,"targetType":0,"targetId":1,"targetPos":100,"targetTilt":-1,"enabled":true,"retries":1,"positionMode":0,"timeRef":0,"sunOffset":0}
```

In this example, device 1 is a shutter with [slat packing](../../home/devices/calibration.md#slat-packing)
of 0.4 s going up and 0.25 s going down, and a [variable speed](../../home/devices/calibration.md#variable-speed)
set (`upMidTime`, `downMidTime`). It is linked to a remote, named “Lounge remote”, and is a member
of group 1, which schedule 1 closes every evening at 9:30 pm.

### Line order { #line-order }

The controller writes the lines in this order, from top to bottom:

| `rec` | Count | Content | [Restore](restore.md) row |
| --- | --- | --- | --- |
| `meta` | 1, always the first line | Identity of the file | — |
| `settings` | 1 | System settings: hostname, NTP, display, status LED, geographic position | System settings |
| `net` | 1 | Wi-Fi/Ethernet, IP addressing | Network settings |
| `mqtt` | 1 | Connection to the broker | MQTT settings |
| `radio` | 1 | Radio module: pins, frequencies, power | Radio settings |
| `room` | 0 to 30 | Rooms | Devices, groups and rooms |
| `shade` | 0 to 30 | Devices | Devices, groups and rooms |
| `group` | 0 to 14 | Groups | Devices, groups and rooms |
| `remoteName` | 0 to 32 | Names given to linked remotes | Devices, groups and rooms |
| `repeater` | 0 to 7 | Repeaters | Repeaters |
| `listener` | 0 to 14 | Listened remotes | Listened remotes |
| `schedule` | 0 to 30 | Schedules | Schedules, which follow the devices |
| `scene` | 0 to 14 | Scenes | Scenes, which follow the devices |

### The `meta` line { #meta-line }

| Key | Content |
| --- | --- |
| `fmt` | Version of the **file format**, `1` today. It only changes on a breaking change: adding or removing a field is not one (see the rules below) |
| `fw` | Version of the firmware that wrote the file |
| `serverId` | Identifier of the original controller. Used to decide whether the Ethernet configuration can be restored |
| `chip`, `profile` | Chip model and hardware profile, for diagnosis |
| `created` | Date and time of the backup |

`fw`, `chip`, `profile` and `created` are never restored: they answer "where does this file come
from?".

### The other lines { #other-lines }

| `rec` | Keys |
| --- | --- |
| `settings` | `hostname`, `ntpServer`, `posixZone`, `accentColor`, `catColors` (category colors), `ssdpBroadcast`, `checkForUpdate`, `language`, `headerMobileDisplay`, `showRadioActivity`, `themeMode`, `showMovementIndicator`, `ledPin`, `ledActiveLow`, `ledAddressable`, `ledColorOrder`, `ledColorActivity`, `ledRfBlink`, `dashCompact`, `dashOrder` (bit 0 = alphabetical order, bit 1 = devices in a row, without a room title), `sidebarMode`, `dashLayout`, `dashHideS`, `dashHideG` (scenes and groups hidden from the dashboard), `homeName`, `geoLat`, `geoLon`, `arMode`, `arHour`, `arMinute`, `arDays`, `arHeapKb` ([preventive restart](index.md#preventive-restart)) |
| `net` | `connType`, `dhcp`, `ip`, `gateway`, `subnet`, `dns1`, `dns2`, `ethBoardType`, `ethPhyType`, `ethCLKMode`, `ethPhyAddress`, `ethPWRPin`, `ethMDCPin`, `ethMDIOPin` |
| `mqtt` | `enabled`, `hostname`, `port`, `pubDisco`, `rootTopic`, `discoTopic`, `clientId` |
| `radio` | `enabled`, `proto`, `type`, `radioBoardType`, `SCKPin`, `CSNPin`, `MOSIPin`, `MISOPin`, `TXPin`, `RXPin`, `frequency`, `rxFrequency`, `rxBandwidth`, `txPower`, `txGap` (delay between two devices, in ms) |
| `room` | `roomId`, `name`, `sortOrder` |
| `shade` | `shadeId`, `paired`, `shadeType`, `remoteAddress`, `name`, `tiltType`, `proto`, `bitLength`, `upTime`, `downTime`, `tiltTimeUp`, `tiltTimeDown`, `tiltDeadTime`, `tiltSteps`, `tiltExtraSteps`, `stepSize`, `flags`, `myPos`, `myTiltPos`, `currentPos`, `currentTiltPos`, `flipCommands`, `flipPosition`, `repeats`, `sortOrder`, `gpioUp`, `gpioDown`, `gpioMy`, `gpioFlags`, `roomId`, `ledFeedback`, `tiltFirstOnOpen`, `tiltFirstOnClose`, `slackUp`, `slackDown`, `upMidTime`, `downMidTime`, `outputMode`, `pulseTime`, `stateVocab`, `setupSteps`, `lastRollingCode`, `remoteModel` (only if a virtual remote is chosen), `linkedRemotes` (array of addresses, 15 at most), `favPos` and `favTilt` (favorite positions and tilts, 6 at most) |
| `group` | `groupId`, `groupType`, `remoteAddress`, `name`, `proto`, `bitLength`, `repeats`, `sortOrder`, `flipCommands`, `roomId`, `ledFeedback`, `lastRollingCode`, `remoteModel` (same rule), `linkedShades` (array of device identifiers), `pairedShades` (only for a free group being paired). `groupType`: `0` paired, `1` free |
| `remoteName` | `address`, `name`: one line per linked remote that has a name |
| `repeater` | `address`, `name` (only if the repeater is named) |
| `listener` | `address`, `name` |
| `schedule` | `scheduleId`, `name`, `dayMask`, `hour`, `minute`, `targetType` (0 = device, 1 = group, 2 = scene), `targetId`, `targetPos`, `targetTilt` (-1 = none), `enabled`, `retries`, `positionMode` (0 = position, 1 = My, 2 = tilt only), `timeRef` (0 = fixed time, 1 = sunrise, 2 = sunset), `sunOffset` (minutes) |
| `scene` | `id`, `name`, `roomId` (0 = Whole house), `dash` (button on the dashboard), `confirm` (confirmation on the dashboard), `sortOrder`, `steps`: array of `shadeId`, `mode` (`position`, `my` or `tiltonly`), `pos` (0 to 100), `tilt` (-1 = none, otherwise 0 to 100) objects |

The meaning of each value of a device or a group (types, protocols, bit masks) is the same as in
the old format: see [Device record](#device-record) and [Group record](#group-record). Times are
in milliseconds; `upMidTime` and `downMidTime` are the moment the halfway point is passed,
counted from the motor's start at its end stop, `0` meaning "constant speed".

### Reading rules { #reading-rules }

On restore, the controller applies these rules:

* **The first line must be a readable `meta` line.** Otherwise the whole file is refused: it is
  the only blocking check.
* **An unreadable line is skipped**, and reading continues with the next one: invalid JSON, or a
  line longer than 2,048 characters.
* **An unknown `rec` is skipped.** A backup made by a more recent version is therefore read back
  without error.
* **A missing key does not have the same effect everywhere.** In `settings`, `net`, `mqtt` and
  `radio`, it leaves the controller's current value. Rooms, devices, groups, schedules and
  scenes, on the other hand, are erased before being read back: a missing key takes its default
  value there.
* **The file is authoritative for lists.** If the matching row is ticked, the controller's
  repeaters, listened remotes, remote names, schedules and scenes are first emptied, then filled
  with the file's lines: no `schedule` line means "no schedule", no `scene` line "no scene".
* **The Ethernet configuration** (`eth…`) is only restored if `serverId` is the controller's own:
  pins specific to another board would make the network silent.
* **From another chip**, according to `chip` in `meta`, the radio pins and the radio board model
  are not taken over: only the frequencies, the power and the other radio settings are.
* **A rolling code never goes backwards.** The controller keeps the larger of the two: the file's
  or the one in its memory. Restoring an old backup therefore does not desynchronize the motors.
* **A scene that does not hold together is set aside**: unknown room, unknown device or one
  present twice, target out of bounds. The other scenes are read.
* `repeats` is brought up to at least 1.

### What is not in the file { #not-in-file }

* The **Wi-Fi** network's name and key;
* the **MQTT broker** username and password;
* the interface's **PIN code** or password;
* the downloaded **language packs**;
* transient operating settings (debug logs, state of the first startup wizard…).

After a restore on a new controller, you therefore have to go back through its
[access point](../../../help/access-point.md) for the Wi-Fi, then type the passwords again.

## Old positional format { #positional-format }

The v2.x.x versions, and the v3 development builds until the switch to NDJSON, wrote a
positional file: one record per line, fixed-width fields separated by commas. The controller
recognizes it by its first character (a digit instead of `{`) and still reads it. This format is
described below, a revised and updated version of the
[Backup File Anatomy](https://github.com/rstrouse/ESPSomfy-RTS/wiki/Backup-File-Anatomy) page of
the original project (rstrouse).

### Versioning { #versioning }

Each file carries a header version number. The firmware uses it to keep reading older backups
correctly as new fields are added — a field that appeared later is simply missing from an old
file, and the reader leaves it at its default value rather than shifting everything else. Each
field documented below carries the header version from which it is present.

**v3 files carry header version 27.** The v2.x.x versions write 25, and v2.6.2 writes 26, which
only adds the *Accent color* to 25 — see [the anatomy of the v2 format](../../../v2/maintenance/backup-anatomy.md).
Everything v3 adds is grouped in this block 27, summed up in
[What changes from the v2 format](#changes-from-v2).

!!! note "Note"

    This format is still that of the internal `/shades.cfg` file the controller keeps in normal
    operation, in a reduced form: it only contains the Room, Device, Group and Repeaters records,
    followed by the Listened remotes, Repeater names and Remote names blocks, without the
    Settings, Network and Radio blocks or the Schedules block. It is the complete version, that
    of the old `.backup` files, that is documented here.

### General principle { #general-principle }

As in the original format, the file is entirely readable text: a header on the first line, then
one record per line. Each piece of data is separated by a comma, numbers are right-aligned and
padded with spaces, fixed-width text is left-aligned and padded with spaces, and variable-length
text is surrounded by quotes (which lets it contain a comma itself without ambiguity).

!!! note "Note"

    All the values in the file below are **fictitious** — radio addresses, rolling codes,
    network and server identifier were invented for the example, a real file is never shared as
    is (this information makes it possible, among other things, to transmit radio commands in
    place of the original controller). The structure is that of the last positional backups
    written in version 27, just before the switch to NDJSON.

```
 27, 76,   29,  3,  477, 10,  239,  3,   77,  1,  195,  182,   79,A1B2C3   
  1,Lounge              ,  0
  2,Kitchen             ,  1
  3,Bedroom             ,  2
  1,true ,  4,    100101,Bedroom shutter 1   ,  0,  0, 56,     17500,     17000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   42,  1,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  3,  0,  0,  0,  0,  0,  3,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  7,         0,         0,         0,         0,         0,         0,         0,         0,                                
  2,true ,  4,    100102,Bedroom shutter 2   ,  0,  0, 56,     17000,     16400,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   18,  1,    -1.00000,    -1.00000,    45.00000,     0.00000,false,false,  3,  1,  0,  0,  0,  0,  3,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  7,         0,         0,         0,         0,         0,         0,         0,         0,                                
  3,true ,  4,    100103,Workshop shutter    ,  0,  0, 56,     17000,     16500,      7000,  100,         0,         0,         0,         0,         0,         0,         0,    7,  0,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  1,  2,  0,  0,  0,  0,  0,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  3,         0,         0,         0,         0,         0,         0,         0,         0,                                
  4,true ,  4,    100104,Lounge shutter      ,  0,  0, 56,     30000,     26300,      7000,  100,         0,         0,         0,         0,         0,         0,         0,  247, 20,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  1,  3,  0,  0,  0,  0,  1,true ,      7000,      7000,true ,true ,       400,       250,  0,  200,  0,  7,         0,         0,         0,         0,         0,         0,         0,         0,                                
  5,true ,  1,    100105,Café blind         ,  2,  0, 56,     10000,     10000,      1500,  100,         0,         0,         0,         0,         0,         0,         0,   20,131,    71.00000,     0.00000,    71.00000,    31.00000,false,false,  1,  4,  0,  0,  0,  0,  1,false,      1800,      1500,true ,true ,         0,         0,  0,  200,  0, 31,         0,         0,         0,         0,         0,         0,         0,         0,                                
  6,true , 13,    100106,Gate                ,  0,  0, 80,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   22,  0,    -1.00000,    -1.00000,     0.00000,     0.00000,false,true ,  1,  5,  0,  0,  0,  0,  0,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  1,         0,         0,         0,         0,         0,         0,         0,         0,                                
  7,true ,  4,    100107,Lounge shutter R    ,  0,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   14,128,    26.00000,    -1.00000,    26.00000,     0.00000,false,false,  1,  6,  0,  0,  0,  0,  1,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  7,         0,         0,         0,         0,         0,         0,         0,         0,                                
  8,true ,  4,    100108,Kitchen shutter R   ,  0,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   11,128,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  1,  7,  0,  0,  0,  0,  2,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  7,         0,         0,         0,         0,         0,         0,         0,         0,                                
  9,true ,  4,    100109,Kitchen shutter L   ,  0,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   16,128,    -1.00000,    -1.00000,    19.00000,     0.00000,false,false,  1,  8,  0,  0,  0,  0,  2,false,      7000,      7000,true ,true ,         0,         0,  0,  200,  0,  7,         0,         0,         0,         0,         0,         0,         0,         0,                                
 10,true ,  9,         0,Terrace lamp        ,  0,  8, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,    0,  0,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  1,  9, 32, 33,  0,  1,  0,false,      7000,      7000,true ,true ,         0,         0,  1,  500,  1,  1,         0,         0,         0,         0,         0,         0,         0,         0,                                
  1,  0,    200101,Ground floor        ,  0, 56,  4,  7,  8,  9,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  0,false,  0,   12,true ,                                
  2,  0,    200102,Bedrooms            ,  0, 56,  1,  2,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,false,  3,    5,false,                                
  3,  0,    200103,Openings            ,  0, 56,  6, 10,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  2,false,  0,    0,false,                                
    100199,         0,         0,         0,         0,         0,         0
"v3.0.0","ESPSomfyRTS-Demo","pool.ntp.org","CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00","#1a5fb4",true ,true ,  1,  0,false,"groups",true ,  0,true ,   2,false,false,  0,"#ffffff",true ,"",  0
  1,true ,"192.168.1.50","192.168.1.1","255.255.255.0","192.168.1.1","0.0.0.0","mqtt://","192.168.1.10", 1883,true ,"espsomfy-a1b2c3","homeassistant",  0,  0,  0,   0,  -1,  23,  18
true ,  0, 56,  1, 18,  5, 23, 19, 21, 22,   433.420,    97.96,  10,   433.420
  1,   79,  4
  1,Shutters up         ,127,  7, 30,  0,  4,100,  -1,true ,  0,  0,  0,     0
  2,Night closing       ,127, 22,  0,  1,  1,  0,  -1,true ,  0,  0,  0,     0
  3,Daybreak            , 62,  0,  0,  0,  1,100,  -1,true ,  1,  0,  1,   -15
  4,Sunset              ,127,  0,  0,  1,  2,  0,  -1,true ,  0,  1,  2,   -20
  1,   32,  1
    300101,Wind sensor         
  1,   32,  1
    100199,Garage repeater     
```

This file contains 3 rooms, 10 devices all **paired**, 3 groups with devices actually linked and
1 repeaters record (7 addresses), followed by the settings (195 bytes), network (182 bytes) and
radio (79 bytes) blocks, then the schedules (4 schedules), listened remotes (1) and repeater names
(1) blocks. It is the first line, the header, that announces all this, except for the last three
blocks, which each carry their own header — each record is detailed in the rest of the page.

!!! important "Important"

    **The padding is not a cosmetic detail: it is what keeps the file aligned.** A fixed-width
    text field (a device name, for example) is always padded up to exactly its declared width
    minus one character, then followed by the separator. A single misaligned field shifts all the
    following ones: the record no longer ends at the announced length, the whole file is rejected
    and the [serial monitor](../../../tools/serial-logs.md) shows `Shade restore file invalid!`.

    Watch out for accents in particular: the padding counts **bytes**, not characters. A name
    containing an `é` will therefore take one column less on screen than the others — this is
    normal, and intended.

When reading a restore file, the firmware checks that the header is consistent (version ≥ 1,
plausible Device and Group record sizes, number of records within the controller's capacity)
then, for each Room, Device and Group record, that the end of the line falls **exactly** at the
length announced in the header. If not, the restore is refused. The trailing blocks — Settings,
Network, Radio — are not checked this way: the reader realigns on the end-of-line character if
it did not land right. Only the realignment of a skipped block (unticked row) is reported in the
serial monitor: `[CFG] record … bytes declared, … actually read -- resynced`.

A few pointers to find your way around it — each of the fields mentioned is described, section by
section, in the rest of the page:

* **Device 5** (“Café blind”) is the only one with a tilt (tilt type `2`, integrated) — its
    current and tilt positions (`71.00000`/`31.00000`) show it halfway, and its tilt times are
    calibrated separately (`1800` going up, `1500` going down). Its name contains an accent: its
    column therefore takes one character less than the others, for the same number of bytes.
* **Device 4** (“Lounge shutter”) is the only one with **LED feedback** on (the `true` that
    follows its Room Id) and the only one with dead zones (`400` ms going up, `250` ms going
    down).
* **Device 6** (“Gate”) is the only one with an **80-bit** frame, and the only one with
    *Invert position* set to `true`.
* **Device 10** (“Terrace lamp”) is a **switch** (type `9`) driven not by radio but by the ESP32's
    pins: its protocol is `8` (GP_Relay), its *GPIO Up* and *GPIO Down* fields are `32` and `33`,
    and *GPIO flags* is `1` — triggered on low. The three fields before its setup steps show it in
    **Pulse** mode (`1`) of `500` ms, with vocabulary `1` (On/Off). See
    [Motor control with GPIO](../../hardware/gpio-motor-control.md).
* The *Setup steps* field, just before the eight linked remotes 8 to 15 and the virtual remote
    model (empty here), is `7` for a fully set up shutter (pairing, direction, travel time) and
    `31` for the blind, which adds the slats and their order.
* **Group 1** (“Ground floor”) links 4 devices (4, 7, 8, 9) — their identifiers appear at the
    start of the long series of zeros representing the 32 member slots. It is also the only group
    with **LED feedback** (`true` at the end of the line).
* **Group 2** (“Bedrooms”) has its **Room Id** at `3` (Bedroom): unlike devices, a group can be
    attached to a room even if each of its members is not individually.
* The **repeater** (line before the settings) carries only one address out of the 7 possible —
    the six other slots at `0` are simply unused.
* The **last two block lines** add a listened remote (“Wind sensor”) and a name for repeater
    `100199` (“Garage repeater”).
* The **time zone** in the Settings record itself contains commas
    (`M3.5.0/02:00:00,M10.5.0/03:00:00`): this is exactly the case that the quotes of a
    variable-length field are meant to protect.
* The **last six fields** of the Settings record describe the [status LED](status-led.md): a
    plain LED on GPIO2, active high, with the radio activity indicator on.
* The **4 schedules** each show a different case: fixed time on a device, fixed time on a group,
    sunrise 15 min early from Monday to Friday (mask `62`), and sunset in My mode 20 min late.

### What changes from the v2 format { #changes-from-v2 }

For those who already know the [v2 format](../../../v2/maintenance/backup-anatomy.md), here are
all the differences, each detailed in the following sections:

| Record | Change |
| --- | --- |
| Device | 20 fields added at the end of the line: LED feedback, separate tilt times, tilt first on opening and on closing, dead zones, output mode, pulse length, state vocabulary, setup steps, linked remotes 8 to 15, virtual remote model. Length: 276 → **477 bytes** |
| Group | LED feedback and virtual remote model added at the end of the line. Length: 200 → **239 bytes** |
| Settings | Accent color now counted, and 14 fields added: mobile header display, two fields read then ignored, radio activity in the header, display mode, movement indicator, the six status LED settings, an unused slot and the compact dashboard |
| Network | Unchanged. The MQTT protocol is still written, but no longer read |
| Radio | Frequency deviation removed, receive frequency added. Length: 78 → **79 bytes** |
| Schedules | Entirely new block, written after the Radio record |
| Listened remotes, Repeater names | Two new blocks, written after the schedules |

!!! note "Note"

    **The announced length of the Settings record is now exact.** In version 25, it was 14 bytes
    shorter than the real length — see
    [the anatomy of the v2 format](../../../v2/maintenance/backup-anatomy.md#settings-record).
    v3.0.0 counts all the fields it writes: the sum of the header's lengths therefore comes out
    right.

### Header record { #header-record }

A single record, always on the first line of the file, entirely fixed-width. Total length:
**76 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Version | 3 | The version of this backup file, 27 in v3.0.0 | 1+ |
| Header length | 3 | The total length of the header, in bytes (76) | 1+ |
| Room record length | 5 | 29 | 19+ |
| Number of Room records | 3 | | 19+ |
| Device record length | 5 | 477 in the last version 27 backups, 352 to 444 in the older ones, 538 in `/shades.cfg`. Coded on 3 characters before version 13 | 1+ |
| Number of Device records | 3 | | 1+ |
| Group record length | 5 | 239 in the last version 27 backups, 206 in the older ones. Coded on 3 characters before version 13 | 11+ |
| Number of Group records | 3 | | 11+ |
| Repeaters record length | 5 | 77 | 21+ |
| Number of Repeaters records | 3 | Always 1 | 21+ |
| Settings record length | 5 | 0 if missing | 14+ |
| Network record length | 5 | 0 if missing | 14+ |
| Radio record length | 5 | 0 if missing — 79 in the last version 27 backups, 68 in the older ones | 14+ |
| Server identifier | 9 | 6 hexadecimal characters derived from the chip's MAC address, padded with spaces. Also used as the default MQTT topic root (`espsomfy-<id>`) and as the device identifier in Home Assistant discovery — see [MQTT](../../home-automation/mqtt/topics.md#auto-discovery) | 14+ |

!!! note "Note"

    This last field is called **Chip Id** in the original format. It is the one that decides
    what happens to the Ethernet settings on restore: if the file's identifier does not match
    that of the controller being restored, the EMAC wiring block (board type, PHY, clock, pins)
    is deliberately ignored, since it describes a board that is not the one in front of you.
    All the rest of the Network block is restored normally — see [Restore the system](restore.md).

!!! note "Note"

    **Why 30 rooms and not 32, 30 devices and not 32, 14 groups and not 16?** The file format
    does reserve 16 slots for groups, and 32 for rooms, devices and schedules — these are the
    *raw* capacities carried by the header fields and the identifiers below. But the algorithm
    that assigns a new identifier on the firmware side (`getNextRoomId()` / `getNextShadeId()` /
    `getNextGroupId()`, and likewise `getNextScheduleId()` for schedules) never hands out either
    identifier **0** (reserved as a sentinel value — for a room, it is precisely the absence of a
    room, shown as *No room*) or the **very last** identifier of the range. Two slots out of 16
    (or 32) therefore always stay out of reach from the interface, whatever number is declared in
    the file. Rather than let the user hit this low-level failure without explanation, the
    interface itself sets this reduced ceiling upstream, so it can show a clear message saying
    the limit is reached. It is this reduced number — **14, 30, 14**, and **30** for schedules —
    that appears everywhere else in this documentation.

### Room record { #room-record }

One record per declared room (up to 32, of which 30 are actually reachable from the interface —
see the note above). Entirely fixed-width, unchanged since the original format. Total length:
**29 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Room Id | 3 | 1 to 32, but only 1 to 30 are assigned automatically by the interface | 19+ |
| Name | 20 | | 19+ |
| Display order | 3 | | 19+ |

See [Rooms](../../home/rooms.md).

### Device record { #device-record }

One record per configured device (up to 32, of which 30 are actually reachable from the
interface — see the note above). Total length: **477 bytes** in the last backups; `/shades.cfg`
is at **538**, with the variable speed (499), the favorites (524), the delay before tilting (530)
then the tilt steps.
Fields added later are only read
if the announced length includes them, see the note further down.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Device Id | 3 | 1 to 32, but only 1 to 30 are assigned automatically by the interface | 1+ |
| Paired | 5 | `true`/`false` | 1+ |
| Device type | 3 | See the type table below | 1+ |
| Address | 10 | The Somfy address (24 bits) assigned to the device | 1+ |
| Name | 20 | | 1+ |
| Tilt type | 3 | 0=None, 1=Tilt motor, 2=Integrated, 3=Tilt only, 4=Euro tilt. Reset to 0 for any type other than Blind | 1+ |
| Protocol | 3 | 0=RTS, 1=RTW, 2=RTV, 8=GP_Relay, 9=GP_Remote | 7+ |
| Frame length | 3 | 56 or 80 bits | 2+ |
| Up time | 10 | In ms | 1+ |
| Down time | 10 | In ms | 1+ |
| Tilt time (old field) | 10 | In ms. Single field of earlier versions: v3.0.0 writes the down tilt time there, and only reads it for a file older than version 27 | 1+ |
| Step size | 5 | 1 to 1000 | 6+ |
| Linked remote 1 to 5 | 10 each | Address of the remote | 1+ |
| Linked remote 6 and 7 | 10 each | | 5+ |
| Last rolling code | 5 | | 1+ |
| Sensor flags | 3 | Bit mask, see the table below | 8+ |
| My position | 12 | 5 decimals, -1 = not set | 1+ |
| My tilt position | 12 | 5 decimals, -1 = not set | 4+ |
| Current position | 12 | 5 decimals, 0-100 | 1+ |
| Current tilt position | 12 | 5 decimals, 0-100 | 1+ |
| Invert commands | 5 | Up becomes Down and vice versa | 9+ |
| Invert position | 5 | 0% becomes closed or open | 10+ |
| Repeats | 3 | Frame repeats of each command (long press) | 12+ |
| Display order | 3 | | 13+ |
| GPIO Up | 3 | If GP_* protocol — see [Motor control with GPIO](../../hardware/gpio-motor-control.md) | 15+ |
| GPIO Down | 3 | If GP_* protocol | 15+ |
| GPIO My | 3 | If GP_Remote protocol | 16+ |
| GPIO flags | 3 | Bit 1 (`0x01`) = triggered on low | 17+ |
| Room Id | 3 | | 19+ |
| LED feedback | 5 | `true`/`false` — a flash of the [status LED](status-led.md) at each command | 27+ |
| Up tilt time | 10 | In ms — replaces the old single field, calibrated separately in each direction. See [Travel time and slats](../../home/devices/calibration.md) | 27+ |
| Down tilt time | 10 | In ms | 27+ |
| Tilt first on opening | 5 | `true`/`false`, `true` by default | 27+ |
| Tilt first on closing | 5 | `true`/`false`, `true` by default | 27+ |
| Slat packing (up) | 10 | In ms, 0 by default — start of the climb, slats unpacking: the position stays at 100 % | 27+ |
| Slat packing (down) | 10 | In ms, 0 by default — end of the descent, slats packing: position already at 100 % while the motor finishes | 27+ |
| Output mode | 3 | 0=Hold, 1=Pulse — switches only (types 9 and 10), ignored elsewhere | 27+ |
| Pulse length | 5 | In ms, 50 to 10,000, 200 by default — Pulse mode only | 27+ |
| State vocabulary | 3 | 0=On/Off, 1=On/Off (the French interface has two words for On and Off), 2=Open/Closed, 3=Active/Inactive — display only | 27+ |
| Setup steps | 3 | Bit mask, see the table below. Missing from a 352-byte record | 27+ |
| Linked remote 8 to 15 | 10 each | Address of the remote. Missing from a 352- or 356-byte record | 27+ |
| Virtual remote model | 33 | Text, empty if no model is chosen. Missing from a record shorter than 477 bytes | 27+ |
| Halfway (up) | 10 | In ms from the motor's start at the bottom end stop, 0 = constant speed — see [variable speed](../../home/devices/calibration.md#variable-speed). Only in `/shades.cfg` (499 bytes) | 27+ |
| Halfway (down) | 10 | In ms from the motor's start at the top end stop, 0 = constant speed | 27+ |
| Favorites | 24 | 12 two-digit hexadecimal values: 6 favorite positions then 6 favorite tilts, `FF` = empty slot. Only in `/shades.cfg` (524 bytes) | 27+ |
| Delay before tilting | 5 | In ms, 0 to 5,000, 0 by default — see [the delay before tilting](../../home/devices/calibration.md#tilt-delay). Only in `/shades.cfg` (530 bytes) | 27+ |
| Tilt steps | 3 | Steps from open to closed slats, 0 to 127, 0 by default = tilt by time. Only used on an 80-bit RTS device with integrated tilt (`tiltType` `2`). Only in `/shades.cfg` (538 bytes) | 27+ |
| Extra tilt steps | 3 | Steps up after a lift move down that don't turn the slats yet, 0 by default; tilt steps plus extra steps 127 at most | 27+ |

#### Sensor flags { #sensor-flags }

The *Sensor flags* field is a bit mask, written in decimal. The values seen in a file are
therefore sums: `131` = `0x80 | 0x02 | 0x01`.

| Bit | Name | Meaning |
| --- | --- | --- |
| `0x01` | SunFlag | The sun sensor is on for this device |
| `0x02` | SunSensor | The device has a sun sensor |
| `0x04` | DemoMode | Demo mode |
| `0x10` | Windy | Last wind state received |
| `0x20` | Sunny | Last sun state received |
| `0x80` | SimMy | The My position is simulated by the firmware |

Bits `0x08` and `0x40`, documented in v2 for the light output of the Garage types, are no longer
used by v3.0.0. See [Link a sensor](../../home/devices/edit.md#remotes).

#### Setup steps { #setup-steps }

The *Setup steps* field records, one bit per step, what the
[setup wizard](../../home/devices/create.md) has already completed. It is the gap between this
mask and the steps the device type requires that brings up the "to finish" badge on its card.

| Bit | Step |
| --- | --- |
| `1` | Pairing |
| `2` | Direction of rotation |
| `4` | Travel time |
| `8` | Slats (tilt) |
| `16` | Slats / travel order |
| `32` | Options |

A paired device whose field is `0` is a device from before the wizard: nothing says what was
done, and the interface then shows no state.

!!! note "Note"

    In block 27, the fields that follow the state vocabulary are guarded by the record's **size**
    rather than by the version: they appeared after the others without a new version number. The
    reader only reads the setup steps from 356 bytes, remotes 8 to 15 from 444, the remote model
    from 477, the halfway point from 499, the favorites from 524, the delay before tilting
    from 530 and the tilt steps from 538. A 352-byte record, produced
    by an earlier development build, thus stops at the state vocabulary without the reader
    biting into the next record.

#### Device types { #device-types }

A total of 17 device types:

| Code | Type |
| --- | --- |
| 0 | Roller shade |
| 1 | Blind |
| 2 | Curtain (left) |
| 3 | Awning |
| 4 | Shutter |
| 5 | Garage (1 button) |
| 6 | Garage (3 buttons) |
| 7 | Curtain (right) |
| 8 | Curtain (center) |
| 9 | Switch (1 button) |
| 10 | Switch (2 buttons) |
| 11 | Gate (left) |
| 12 | Gate (center) |
| 13 | Gate (right) |
| 14 | 1-button gate (left) |
| 15 | 1-button gate (center) |
| 16 | 1-button gate (right) |

These 17 codes, and their numeric values, are those of the original format: only the labels shown
by the interface have changed. Codes 9 and 10 were called **Dry Contact** in the original format
and **Contact sec** in the French v2 — see [Available device types](../../home/devices/create.md#types).

### Group record { #group-record }

One record per group (up to 16, of which 14 are actually reachable from the interface — see the
note above), missing from files older than version 11. Total length: **239 bytes** in the last
backups, 206 in the older ones.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Group Id | 3 | 0 to 16, but only 1 to 14 are assigned automatically by the interface (0 is, as for rooms, never handed out) | 11+ |
| Group type | 3 | Always 0 at present | 11+ |
| Address | 10 | The Somfy address assigned to the group | 11+ |
| Name | 20 | | 11+ |
| Protocol | 3 | 0=RTS, 1=RTW, 2=RTV, 8=GP_Relay, 9=GP_Remote | 11+ |
| Frame length | 3 | 56 or 80 bits | 11+ |
| Member Id 1 to 32 | 3 each | Id of the member device, 0 = empty slot | 11+ |
| Repeats | 3 | | 12+ |
| Display order | 3 | | 13+ |
| Invert commands | 5 | | 18+ |
| Room Id | 3 | | 19+ |
| Last rolling code | 5 | In version 23 only, this field sits just after the frame length | 24+ |
| LED feedback | 5 | `true`/`false`, a single flash of the [status LED](status-led.md) per group command | 27+ |
| Virtual remote model | 33 | Text, empty if no model is chosen. Missing from a record shorter than 239 bytes | 27+ |

!!! note "Note"

    Real capacity: since the maximum number of devices on the controller (30, see the note above)
    is lower than the format's number of member slots (32), at least two of these 32 slots are
    always empty — see [Groups](../../home/groups/index.md#principle) for the effective limit.

    On reading, empty slots are compacted: if a group's members are scattered across the list,
    they end up grouped at the start. The order of the identifiers in the file therefore does not
    matter.

### Repeaters record { #repeaters-record }

A single record, 7 addresses in a row — missing from files older than version 21. Total length:
**77 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Repeater address 1 to 7 | 10 each | 0 = unused slot. See [Repeaters](../radio/index.md#repeater) | 21+ |

### Settings record { #settings-record }

A single record, of **variable** length (it depends on the real length of the texts it
contains). Missing from files older than version 14. It is only restored if the **Settings** row
is ticked — see [Restore the system](restore.md).

| Name | Type | Comment | Since version |
| --- | --- | --- | --- |
| Firmware | Variable text | Firmware version at the time of the backup, never read back | 14+ |
| Hostname | Variable text | | 14+ |
| NTP server | Variable text | | 14+ |
| Time zone | Variable text | In POSIX format | 14+ |
| Accent color | Variable text | Hexadecimal color code, `#1a5fb4` by default — see [Appearance](../preferences/index.md#appearance) | 26+, and 25 coming from firmware v2.5.1+ |
| UPnP broadcast (SSDP) | 5 | `true`/`false` | 14+ |
| Update check | 5 | `true`/`false` | 20+ |
| Language | 3 | 0=English, 1=French, 2=German, 3=Spanish — see the note below | 25+ |
| Mobile header display | 3 | 0=All, 1=Network only, 2=Uptime only, 3=None — no longer adjustable from the interface | 27+ |
| Swap columns (desktop) | 5 | `true`/`false`, read then ignored: setting removed | 27+ |
| Default tab (mobile) | Variable text | `groups` or `devices`, read then ignored: setting removed | 27+ |
| Radio activity in the header | 5 | `true`/`false` | 27+ |
| Display mode | 3 | 0=System, 1=Dark, 2=Light | 27+ |
| Movement indicator on cards | 5 | `true`/`false`, `true` by default | 27+ |
| Status LED pin | 4 | -1 = no LED, which also disables the indicator — see [Status LED](status-led.md) | 27+ |
| Active-low LED | 5 | `true`/`false` — plain LED only | 27+ |
| Addressable RGB LED | 5 | `true`/`false` — `false` for a plain LED | 27+ |
| Color order | 3 | 0=GRB (standard), 1=RGB — RGB LED only | 27+ |
| Activity color | Variable text | In `#rrggbb` format, `#ffffff` by default — RGB LED only | 27+ |
| Radio activity indicator | 5 | `true`/`false` — the LED blinks at each radio frame | 27+ |
| Unused slot | Variable text | Former icon pack identifier, written empty and never read back | 27+ |
| Compact dashboard | 3 | Bit mask: `1` = compact groups, `2` = compact devices | 27+ |

!!! note "Note"

    **From the display mode on, the fields added in version 27 are read defensively**: each one
    is only read if data remains before the end of the record. This block received several
    successive additions without the version number moving each time; a backup that stops before
    one of them simply leaves the value in place on the controller. A backup older than the six
    status LED fields thus keeps the LED as it is configured, instead of turning it off.

!!! note "Note"

    **The status LED settings are checked on reading**, with the same bounds as when saving from
    the interface: a pin outside -1 to 48 becomes "no LED", an unknown color order goes back to
    GRB, and a malformed color is ignored. A pin already taken by the radio or by a relay is
    detected at the restart that follows the restore: the LED is then disabled, with a message in
    the [serial monitor](../../../tools/serial-logs.md).

!!! note "Note"

    **The Language field only knows the four built-in languages.** A language installed
    separately (see [Manage languages](../preferences/languages.md)) is saved as `0`, and the
    restore therefore switches the interface back to English.

!!! note "Note"

    **A v2.5.1 to v2.6.1 backup carries the accent color while announcing version 25.** The
    reader recognizes it by its quote: at this place, the *UPnP broadcast* field that otherwise
    follows never has one. These files therefore restore correctly, color included, like those
    of v2.6.2 that announce version 26.

### Network record { #network-record }

A single record, of variable length — missing from files older than version 14. As in the
original format, **no password** (Wi-Fi, MQTT) appears in it. The first half is only restored
with the **Network** row, the MQTT part only with the **MQTT** row.

| Name | Type | Comment | Since version |
| --- | --- | --- | --- |
| Connection type | 3 | 0=Not set, 1=Wi-Fi, 2=Ethernet, 3=Ethernet preferred, 4=Access point — see [Network](../network/index.md) | 14+ |
| DHCP | 5 | `true`/`false` | 14+ |
| IP address | Variable text | | 14+ |
| Gateway | Variable text | | 14+ |
| Subnet mask | Variable text | | 14+ |
| DNS 1 | Variable text | | 14+ |
| DNS 2 | Variable text | | 14+ |
| MQTT protocol | Variable text | Always `mqtt://`, written but **never read back** — see the note below | 22+ |
| MQTT host | Variable text | | 22+ |
| MQTT port | 5 | | 22+ |
| Publish MQTT discovery | 5 | `true`/`false` | 22+ |
| MQTT topic root | Variable text | | 22+ |
| MQTT discovery topic | Variable text | | 22+ |
| Ethernet board type | 3 | 0=Manual, 1=WT32-ETH01, 2=ESP32-POE (Olimex), 3=ESP32-EVB (Olimex), 4=T-Internet POE (LilyGO), 5=wESP32 v7+, 6=wESP32 <v7, 7=EST-PoE-32 | 14+ |
| PHY type | 3 | 0=LAN8720, 1=TLK110, 2=RTL8201, 3=DP83848, 4=DM9051, 5=KZ8081 | 14+ |
| Clock mode | 3 | 0=GPIO0 In, 1=GPIO0 Out, 2=GPIO16 Out, 3=GPIO17 Out | 14+ |
| PHY address | 4 | | 14+ |
| PWR pin | 4 | -1 = none | 14+ |
| MDC pin | 4 | | 14+ |
| MDIO pin | 4 | | 14+ |

!!! note "Note"

    **MQTTS (MQTT encrypted over TLS) was evaluated then abandoned for v3.0.0**: its memory
    footprint did not fit alongside the rest, and made OTA updates impossible. The MQTT
    connection is therefore always in clear text on the local network, and the protocol has
    become a constant. The field is still written so as not to shift reading: an older backup
    can carry `mqtts://` there, which is read then ignored.

!!! note "Note"

    The last seven fields (Ethernet wiring) are only restored if the file's server identifier is
    the controller's own — see the note of the header record.

### Radio record (Transceiver) { #radio-record }

A single record, entirely fixed-width — missing from files older than version 14. Total length:
**79 bytes** in the last backups, 68 in the older ones, which do not have the receive frequency.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Enabled | 5 | `true`/`false` | 14+ |
| Protocol | 3 | 0=RTS, 1=RTW, 2=RTV | 14+ |
| Frame length | 3 | 56 or 80 bits | 14+ |
| Board preset | 3 | Number of the chosen board model — see [GPIO assignment](../radio/index.md#hardware). Is 0 when reading a file older than version 25 | 25+ |
| SCK pin | 3 | | 14+ |
| CSN pin | 3 | | 14+ |
| MOSI pin | 3 | | 14+ |
| MISO pin | 3 | | 14+ |
| TX pin | 3 | | 14+ |
| RX pin | 3 | | 14+ |
| Frequency | 10 | In MHz, 3 decimals | 14+ |
| RX bandwidth | 9 | In kHz, 2 decimals | 14+ |
| Transmit power | 4 | In dBm | 14+ |
| Receive frequency | 10 | In MHz, 3 decimals. Missing from a 68-byte record: it then takes the transmit frequency | 27+ |

!!! important "Important"

    **Frequency deviation is gone** from this record in v3.0.0: the previous formats placed it
    between the RX bandwidth and the transmit power. It is no longer written, and is only read
    then immediately discarded in an old file that still carries it, recognized by the announced
    size of its Radio record (74 to 78 bytes). RTS modulation is OOK, not FSK: deviation plays no
    part in reception, so it never had any real effect — see [Set up the radio](../radio/index.md).

### Schedules block { #schedules-block }

**Missing from the original format and from the v2 format.** The schedules (see
[Scheduling](../../home/schedules/index.md)) are written after the Radio record, without
appearing in the main header's counters. The block carries its own header, on one line:

| Name | Length | Comment |
| --- | --- | --- |
| Block version | 3 | Currently 1 |
| Record length | 5 | Currently 79 |
| Number of records | 3 | Up to 32, of which 30 are actually reachable from the interface — same mechanism as rooms/devices/groups, see the note above |

Followed by one record per schedule. Total length: **79 bytes**.

| Name | Length | Comment |
| --- | --- | --- |
| Schedule Id | 3 | |
| Name | 20 | |
| Day mask | 3 | One bit per day, bit 0 = Sunday, bit 6 = Saturday: `127` = every day, `62` = Monday to Friday |
| Hour | 3 | 0-23, ignored if the reference is sunrise or sunset |
| Minute | 3 | 0-59, same |
| Target type | 3 | 0=Device, 1=Group, 2=Scene (`/schedules.cfg` only, never in a positional `.backup`) |
| Target Id | 3 | |
| Target position | 3 | 0-100 %, only used in Position mode |
| Target tilt | 4 | -1 = not applicable |
| Enabled | 5 | `true`/`false` |
| Retries | 3 | Number of retries on failure |
| Position mode | 3 | 0=Position, 1=My, 2=Tilt only |
| Time reference | 3 | 0=Fixed time, 1=Sunrise, 2=Sunset — see [Geographic position](../preferences/index.md#position) |
| Sun offset | 6 | In minutes, signed — used if the reference is sunrise or sunset |

!!! note "Note"

    This same block exists in two forms in the firmware: built into the `.backup` file
    (documented here), and as the standalone `/schedules.cfg` file used in normal operation. Both
    share exactly the same format.

### Listened remotes and Repeater names blocks { #listeners-block }

Two blocks written after the schedules, missing from files older than version 27. Each has the
same shape as a Schedules block: a header (version `1`, length `32`, number of records), then a
**32-byte** record per item.

| Name | Length | Comment |
| --- | --- | --- |
| Address | 10 | Radio address of the listened remote, or of the repeater |
| Name | 20 | |

The Listened remotes block (14 at most) is only read back with the **Listened remotes** row; if
it is missing from the file, the controller's list is kept. The Repeater names block only carries
the named repeaters and is only read back with the **Repeaters** row.

!!! warning "Warning"

    Restoring the **Devices, groups and rooms** row always first erases all the schedules **and
    all the scenes** currently on the controller, then only reloads the schedules if this block
    is present and readable in the file: the positional format does not know about scenes.
    Restoring a **v2** (or truncated) backup through this row therefore deletes your current
    schedules, even if you only wanted to get your devices back — see
    [Restore the system](restore.md).
