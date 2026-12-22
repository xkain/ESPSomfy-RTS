---
fr_source: cf3dd7b9f2e3
---

# Anatomy of the backup file

!!! note "Note"

    This page documents the binary format of the `.backup` file produced by **Backup** (see
    [Backup and restore](../configuration/firmware.md#backup-restore)) — taken from and updating
    the [Backup File Anatomy](https://github.com/rstrouse/ESPSomfy-RTS/wiki/Backup-File-Anatomy)
    page of the original project (rstrouse). It is for anyone who wants to inspect, hand-edit or
    script a backup file — it is not a prerequisite for backing up and restoring day to day.

## Versioning { #versioning }

Each file carries a header version number. The firmware uses it to keep reading older backups
correctly as new fields are added — a field that appeared later is simply absent from an old
file, and the reader leaves it at its default value rather than shifting everything else. Each
field documented below carries the header version from which it is present.

**v2.x.x versions write header version 25 up to v2.6.1, and 26 from v2.6.2 onwards.** Version 26
adds nothing to the layout: it finally declares the *Accent color*, which the firmware has been
writing since v2.5.1 under version 25 — see [the Settings record](#settings-record).

!!! note "Note"

    This format is also used, in a reduced form, for the internal `/shades.cfg` file the
    controller keeps in normal operation: it only holds the Room, Device, Group and Repeaters
    records, without the Settings, Network and Radio blocks, which only exist in a `.backup`
    produced by **Backup**. It is the latter, the most complete, that is documented here.

## General principle { #general-principle }

As in the original format, the file is entirely readable text: a header on the first line, then
one record per line. Each piece of data is separated by a comma, numbers are right-aligned and
padded with spaces, fixed-width text is left-aligned and padded with spaces, and variable-length
text is wrapped in quotes (which lets it contain a comma itself without ambiguity).

!!! note "Note"

    All the values in the file below are **made up** — radio addresses, rolling codes, network
    and server identifier were invented for the example; a real file is never shared as it is
    (this information makes it possible, among other things, to send radio commands in place of
    the original controller). The structure, on the other hand, strictly follows the version 25
    format described on this page.

```
 25, 76,   29,  3,  276, 10,  200,  3,   77,  1,  102,  182,   78,A1B2C3   
  1,Lounge              ,  0
  2,Kitchen             ,  1
  3,Bedroom             ,  2
  1,true ,  4,    100101,Bedroom shutter 1   ,  0,  0, 56,     17500,     17000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   42,  1,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  3,  0,  0,  0,  0,  0,  3
  2,true ,  4,    100102,Bedroom shutter 2   ,  0,  0, 56,     17000,     16400,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   18,  1,    -1.00000,    -1.00000,    45.00000,     0.00000,false,false,  3,  1,  0,  0,  0,  0,  3
  3,true ,  4,    100103,Workshop shutter    ,  0,  0, 56,     17000,     16500,      7000,  100,         0,         0,         0,         0,         0,         0,         0,    7,  0,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  0,  2,  0,  0,  0,  0,  0
  4,true ,  4,    100104,Lounge shutter      ,  0,  0, 56,     30000,     26300,      7000,  100,         0,         0,         0,         0,         0,         0,         0,  247, 20,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  2,  3,  0,  0,  0,  0,  1
  5,true ,  1,    100105,Café blind         ,  2,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   20,131,    71.00000,     0.00000,    71.00000,    31.00000,false,false,  0,  4,  0,  0,  0,  0,  1
  6,true , 13,    100106,Gate                ,  0,  0, 80,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   22,  0,    -1.00000,    -1.00000,     0.00000,     0.00000,false,true ,  0,  5,  0,  0,  0,  0,  0
  7,true ,  4,    100107,Lounge shutter R    ,  0,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   14,128,    26.00000,    -1.00000,    26.00000,     0.00000,false,false,  0,  6,  0,  0,  0,  0,  1
  8,true ,  4,    100108,Kitchen shutter R   ,  0,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   11,128,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  0,  7,  0,  0,  0,  0,  2
  9,true ,  4,    100109,Kitchen shutter L   ,  0,  0, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,   16,128,    -1.00000,    -1.00000,    19.00000,     0.00000,false,false,  0,  8,  0,  0,  0,  0,  2
 10,true ,  9,    100110,Terrace lamp        ,  0,  8, 56,     10000,     10000,      7000,  100,         0,         0,         0,         0,         0,         0,         0,    0,  0,    -1.00000,    -1.00000,     0.00000,     0.00000,false,false,  0,  9, 32, 33,  0,  1,  1
  1,  0,    200101,Ground floor        ,  0, 56,  4,  7,  8,  9,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  2,  0,false,  0,    0
  2,  0,    200102,Bedrooms            ,  0, 56,  1,  2,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,false,  3,    0
  3,  0,    200103,Openings            ,  0, 56,  6, 10,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  3,  2,false,  0,    0
    100199,         0,         0,         0,         0,         0,         0
"v2.6.0","ESPSomfyRTS-Demo","pool.ntp.org","CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00","#1a5fb4",true ,true ,  1
  1,true ,"192.168.1.50","192.168.1.1","255.255.255.0","192.168.1.1","0.0.0.0","mqtt://","192.168.1.10", 1883,true ,"espsomfy-a1b2c3","homeassistant",  0,  0,  0,   0,  -1,  23,  18
true ,  0, 56,  1, 18,  5, 23, 19, 21, 22,   433.420,    99.97,    47.60,  10
```

This file holds 3 rooms, 10 devices all **paired**, 3 groups with devices actually linked and 1
repeaters record (7 addresses), followed by the settings (102 bytes), network (182 bytes) and
radio (78 bytes) blocks. It is the first line, the header, that announces all this — each record
is detailed in the rest of the page.

!!! important "Important"

    **The padding is not a cosmetic detail: it is what keeps the file aligned.** A fixed-width
    text field (a device name, for example) is always padded to exactly its declared width minus
    one character, then followed by the separator. A single misaligned field shifts all the
    following ones: the record no longer ends at the announced length, the file is rejected as a
    whole and the [serial monitor](../../tools/serial-logs.md) shows
    `Shade record length is … and should be …`.

    Watch out for accents in particular: the padding counts **bytes**, not characters. A name
    containing an `é` will therefore take up one column less on screen than the others — this is
    normal, and intended.

When reading a restore file, the firmware checks that the header is consistent (version ≥ 1,
plausible Device and Group record sizes), then, for each Room, Device and Group record, that the
end of line falls **exactly** at the length announced in the header. If not, the restore is
refused. The three closing blocks — Settings, Network, Radio — are not checked this way: the
reader realigns on the end-of-line character if it did not land exactly.

A few pointers to find your way in it — each field mentioned is described, section by section,
in the rest of the page:

* **Device 5** ("Café blind") is the only one with a tilt (tilt type `2`, integrated) — its
    current and tilt positions (`71.00000`/`31.00000`) show it halfway. Its name contains an
    accent: its column is therefore one character shorter than the others, for the same number of
    bytes.
* **Device 6** ("Gate") is the only one with an **80-bit** frame, and the only one with *Flip
    position* set to `true`.
* **Device 10** ("Terrace lamp") is a **dry contact** (type `9`) driven not by radio but by the
    ESP32's pins: its protocol is `8` (GP_Relay), its *GPIO Up* and *GPIO Down* fields are `32`
    and `33`, and its second-to-last field, *GPIO flags*, is `1` — triggering on the low state.
    See [GPIO motor control](../hardware/gpio-motor-control.md).
* **Group 1** ("Ground floor") links 4 devices (4, 7, 8, 9) — their identifiers appear at the
    head of the long series of zeros representing the 32 member slots.
* **Group 2** ("Bedrooms") has its **Room Id** at `3` (Bedroom): unlike devices, a group can be
    attached to a room even without each of its members being attached individually.
* The **repeater** (line before the settings) carries only one address out of the 7 possible —
    the six other slots at `0` are simply unused.
* The **time zone** in the Settings record itself contains commas
    (`M3.5.0/02:00:00,M10.5.0/03:00:00`): this is exactly the case the quotes of a variable-length
    field are meant to protect.
* The length of the Settings record announced in the header is `102`, while the line is actually
    **116**: this is the 14-byte gap detailed in [the Settings record](#settings-record).

## Header record { #header-record }

A single record, always on the first line of the file, entirely fixed-width.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Version | 3 | The version of this backup file | 1+ |
| Header length | 3 | The total length of the header, in bytes (76 in version 25) | 1+ |
| Room record length | 5 | 29 in version 25 | 19+ |
| Number of Room records | 3 | | 19+ |
| Device record length | 5 | 276 in version 25. Coded on 3 characters before version 13 | 1+ |
| Number of Device records | 3 | | 1+ |
| Group record length | 5 | 200 in version 25. Coded on 3 characters before version 13 | 11+ |
| Number of Group records | 3 | | 11+ |
| Repeaters record length | 5 | 77 in version 25 | 21+ |
| Number of Repeaters records | 3 | Always 1 | 21+ |
| Settings record length | 5 | 0 if absent | 14+ |
| Network record length | 5 | 0 if absent | 14+ |
| Radio record length | 5 | 0 if absent — 78 in version 25 | 14+ |
| Server identifier | 9 | 6 hexadecimal characters derived from the chip's MAC address, padded with spaces. Also used for the Home Assistant MQTT discovery topic (`espsomfy-<id>`) — see [MQTT](../integrations/mqtt.md#auto-discovery) | 14+ |

!!! note "Note"

    This last field is called **Chip Id** in the original format. It decides the fate of the
    Ethernet settings on restore: if the file's identifier does not match that of the controller
    being restored, the EMAC wiring block (board type, PHY, clock, pins) is deliberately ignored,
    since it describes a board that is not the one in front of you. All the rest of the Network
    block is restored normally.

!!! note "Note"

    **Why 14 rooms and not 16, 30 devices and not 32, 14 groups and not 16?** The file format
    does reserve 16 slots for rooms and groups, and 32 for devices — these are the *raw*
    capacities carried by the header fields and the identifiers below. But the algorithm that
    assigns a new identifier on the firmware side (`getNextRoomId()` / `getNextShadeId()` /
    `getNextGroupId()`) never hands out either identifier **0** (reserved as a sentinel value —
    for a room, it is precisely **Home**, the default room that is always present) or the **very
    last** identifier of the range. Two slots out of 16 (or 32) therefore always stay out of reach
    from the interface, whatever number is declared in the file. Rather than let the user run into
    this low-level failure without explanation, the interface sets this reduced ceiling itself
    upstream, so it can show a clear message saying the limit is reached. It is this reduced
    number — **14, 30, 14** — that appears everywhere else in this documentation.

## Room record { #room-record }

One record per declared room (up to 16, of which 14 can actually be reached from the interface
— see the note above). Entirely fixed-width, unchanged since the original format. Total length:
**29 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Room Id | 3 | 1 to 16, but only 1 to 14 are assigned automatically by the interface | 19+ |
| Name | 20 | | 19+ |
| Display order | 3 | | 19+ |

See [Rooms](../somfy/rooms.md).

## Device record { #device-record }

One record per configured device (up to 32, of which 30 can actually be reached from the
interface — see the note above). Total length: **276 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Device Id | 3 | 1 to 32, but only 1 to 30 are assigned automatically by the interface | 1+ |
| Paired | 5 | `true`/`false` | 1+ |
| Device type | 3 | See the table of types below | 1+ |
| Address | 10 | The Somfy address (24 bits) assigned to the device | 1+ |
| Name | 20 | | 1+ |
| Tilt type | 3 | 0=None, 1=Tilt motor, 2=Integrated, 3=Tilt only, 4=Euro tilt | 1+ |
| Protocol | 3 | 0=RTS, 1=RTW, 2=RTV, 8=GP_Relay, 9=GP_Remote | 7+ |
| Frame length | 3 | 56 or 80 bits | 2+ |
| Up time | 10 | In ms | 1+ |
| Down time | 10 | In ms | 1+ |
| Tilt time | 10 | In ms — see [Travel times](../somfy/devices.md#travel-times) | 1+ |
| Step size | 5 | 1 to 1000 | 6+ |
| Linked remote 1 to 5 | 10 each | The remote's address | 1+ |
| Linked remote 6 and 7 | 10 each | | 5+ |
| Last rolling code | 5 | | 1+ |
| Sensor flags | 3 | Bitmask, see the table below | 8+ |
| My position | 12 | 5 decimals, -1 = not set | 1+ |
| My tilt position | 12 | 5 decimals, -1 = not set | 4+ |
| Current position | 12 | 5 decimals, 0-100 | 1+ |
| Current tilt position | 12 | 5 decimals, 0-100 | 1+ |
| Flip commands | 5 | Up becomes Down and the other way round | 9+ |
| Flip position | 5 | 0% becomes closed or open | 10+ |
| Repeats | 3 | Number of repeats per command sent | 12+ |
| Display order | 3 | | 13+ |
| GPIO Up | 3 | If protocol GP_* — see [GPIO motor control](../hardware/gpio-motor-control.md) | 15+ |
| GPIO Down | 3 | If protocol GP_* | 15+ |
| GPIO My | 3 | If protocol GP_Remote | 16+ |
| GPIO flags | 3 | Bit 1 (`0x01`) = triggering on the low state | 17+ |
| Room Id | 3 | | 19+ |

### Sensor flags { #sensor-flags }

The *Sensor flags* field is a bitmask, written in decimal. The values seen in a file are
therefore sums: `131` = `0x80 | 0x02 | 0x01`.

| Bit | Name | Meaning |
| --- | --- | --- |
| `0x01` | SunFlag | The sun sensor is on for this device |
| `0x02` | SunSensor | The device has a sun sensor |
| `0x04` | DemoMode | Demo mode |
| `0x08` | Light | The device exposes a light output (Garage types) |
| `0x10` | Windy | Last wind state received |
| `0x20` | Sunny | Last sun state received |
| `0x40` | Lighted | Last state of the light output |
| `0x80` | SimMy | The My position is simulated by the firmware |

See [Linking a sensor](../somfy/devices.md#link-sensor).

### Device types { #device-types }

A total of 17 device types:

| Code | Type |
| --- | --- |
| 0 | Roller shade |
| 1 | Blind |
| 2 | Drapery (left) |
| 3 | Awning |
| 4 | Shutter |
| 5 | Garage (1-button) |
| 6 | Garage (3-button) |
| 7 | Drapery (right) |
| 8 | Drapery (center) |
| 9 | Dry contact (1-button) |
| 10 | Dry contact (2-button) |
| 11 | Gate (left) |
| 12 | Gate (center) |
| 13 | Gate (right) |
| 14 | Gate (1-button left) |
| 15 | Gate (1-button center) |
| 16 | Gate (1-button right) |

These 17 codes, and their numeric values, are those of the original format: only the labels
shown by the interface have changed. See [Identification and type](../somfy/devices.md#identification)
for the description of each.

## Group record { #group-record }

One record per group (up to 16, of which 14 can actually be reached from the interface — see the
note above), absent from files older than version 11. Total length: **200 bytes**.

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
| Flip commands | 5 | | 18+ |
| Room Id | 3 | | 19+ |
| Last rolling code | 5 | | 24+ |

!!! note "Note"

    Real capacity: since the maximum number of devices on the controller (30, see the note above)
    is lower than the number of member slots in the format (32), at least two of these 32 slots
    are always empty — see [Groups](../somfy/groups.md) for the effective limit.

    On reading, the empty slots are compacted: if a group's members are scattered in the list,
    they end up gathered at the head. The order of the identifiers in the file therefore does not
    matter.

## Repeaters record { #repeaters-record }

A single record, 7 addresses in a row — absent from files older than version 21. Total length:
**77 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Repeater address 1 to 7 | 10 each | 0 = unused slot. See [Repeaters](../somfy/repeaters.md) | 21+ |

## Settings record { #settings-record }

A single record, of **variable** length (it depends on the real length of the texts it holds).
Absent from files older than version 14. The fields described here are presented in the order in
which the interface shows them — see [Options](../configuration/options.md).

| Name | Type | Comment | Since version |
| --- | --- | --- | --- |
| Firmware | Variable text | Firmware version at the time of the backup | 14+ |
| Hostname | Variable text | | 14+ |
| NTP server | Variable text | | 14+ |
| Time zone | Variable text | In POSIX format | 14+ |
| Accent color | Variable text | Hexadecimal color code, `#1a5fb4` by default — see the note below | 26+, and 25 coming from firmware v2.5.1 to v2.6.1 |
| uPnP broadcast (SSDP) | 5 | `true`/`false` | 14+ |
| Update check | 5 | `true`/`false` | 20+ |
| Language | 3 | Index of the active language: 0=English, 1=French, 2=German, 3=Spanish | 25+ |

!!! warning "Warning"

    **From v2.5.1 to v2.6.1, the announced length of this record is lower than its real
    length.** The *Accent color* appeared with firmware v2.5.1 without the header version going
    from 25 to 26, and the size calculation that feeds the header did not follow: it leaves out
    this field, as well as the *Language*. The gap is **14 bytes**.

    The consequence for anyone analyzing a file by hand: the sum
    `header + rooms + devices + groups + repeaters + settings + network + radio`
    falls 14 bytes short of the file's real size, and the Settings record is the only one whose
    announced length must not be used to move along. Rely on the end of line. It is also the
    reason for the `File size is not correct` message in the
    [serial monitor](../../tools/serial-logs.md) on every restore.

    Restored by those same versions, such a file misreads *uPnP broadcast*, *Update check* and
    *Language*, and loses the color. With the **Settings** box unticked, it is the **Network**
    block that is read with an offset.

    **v2.6.2 fixes both sides**: it writes version 26 with an exact length, and reads old files
    correctly by recognizing the color by its quote and skipping the blocks up to the end of line.

## Network record { #network-record }

A single record, of variable length — absent from files older than version 14. As in the
original format, **no password** (Wi-Fi, MQTT) appears in it.

| Name | Type | Comment | Since version |
| --- | --- | --- | --- |
| Connection type | 3 | 0=Undefined, 1=Wi-Fi, 2=Ethernet, 3=Ethernet preferred, 4=Access point — see [Connection](../configuration/connection.md) | 14+ |
| DHCP | 5 | `true`/`false` — see [DHCP and static IP](../configuration/dhcp-static-ip.md) | 14+ |
| IP address | Variable text | | 14+ |
| Gateway | Variable text | | 14+ |
| Subnet mask | Variable text | | 14+ |
| DNS 1 | Variable text | | 14+ |
| DNS 2 | Variable text | | 14+ |
| MQTT protocol | Variable text | `mqtt://` | 22+ |
| MQTT host | Variable text | | 22+ |
| MQTT port | 5 | | 22+ |
| Publish MQTT discovery | 5 | `true`/`false` | 22+ |
| MQTT root topic | Variable text | | 22+ |
| MQTT discovery topic | Variable text | | 22+ |
| Ethernet board type | 3 | 0=Manual, 1=WT32-ETH01, 2=ESP32-POE (Olimex), 3=ESP32-EVB (Olimex), 4=T-Internet POE (LilyGO), 5=wESP32 v7+, 6=wESP32 <v7, 7=EST-PoE-32 | 14+ |
| PHY type | 3 | 0=LAN8720, 1=TLK110, 2=RTL8201, 3=DP83848, 4=DM9051, 5=KZ8081 | 14+ |
| Clock mode | 3 | 0=GPIO0 In, 1=GPIO0 Out, 2=GPIO16 Out, 3=GPIO17 Out | 14+ |
| PHY address | 4 | | 14+ |
| PWR pin | 4 | -1 = none | 14+ |
| MDC pin | 4 | | 14+ |
| MDIO pin | 4 | | 14+ |

!!! note "Note"

    Ethernet board type 7 (**EST-PoE-32**) is new compared with the original format; the seven
    previous values are unchanged. The board type, the PHY type, the clock mode and the last
    four fields are only restored if the file's server identifier is that of the controller — see the
    note on the header record.

## Radio record (Transceiver) { #radio-record }

A single record, entirely fixed-width — absent from files older than version 14. Total length:
**78 bytes**.

| Name | Length | Comment | Since version |
| --- | --- | --- | --- |
| Enabled | 5 | `true`/`false` | 14+ |
| Protocol | 3 | 0=RTS, 1=RTW, 2=RTV | 14+ |
| Frame length | 3 | 56 or 80 bits | 14+ |
| Board preset | 3 | See [Components](../../hardware/components.md) | 25+ |
| SCK pin | 3 | | 14+ |
| CSN pin | 3 | | 14+ |
| MOSI pin | 3 | | 14+ |
| MISO pin | 3 | | 14+ |
| TX pin | 3 | | 14+ |
| RX pin | 3 | | 14+ |
| Frequency | 10 | In MHz, 3 decimals | 14+ |
| RX bandwidth | 9 | In kHz, 2 decimals | 14+ |
| Frequency deviation | 9 | In kHz, 2 decimals — plays no part in reception, see [Tuning the radio](../radio/configure.md#tuning) | 14+ |
| Transmit power | 4 | In dBm | 14+ |

!!! note "Note"

    The *Board preset* field did not exist before version 25. As its addition did not get a new
    version number, the reader detects it another way: a Radio record shorter than 78 bytes is a
    file from before, and the preset is then taken as 0 (auto-detection).
