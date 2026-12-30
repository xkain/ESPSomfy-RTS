---
fr_source: f3f646766633
---

# Published topics and commands

ESPSomfy-RTS keeps publishing the state of your devices, groups, rooms and schedules to your MQTT
broker, and subscribes to dedicated topics to be driven in return — enough to integrate it with
any home automation platform that speaks MQTT, not only Home Assistant. With Home Assistant, the
[dedicated integration](../index.md#home-assistant) remains preferable: it does not go through
MQTT but talks to the controller directly.

## Turning the connection on { #enable-connection }

The connection is set in **Home automation › MQTT**, see [MQTT](index.md). This page describes
what happens once connected: what the controller publishes, and how to drive it in return.

!!! danger "Warning"

    **The connection is never encrypted.** ESPSomfy-RTS only speaks MQTT in clear text: TLS
    encryption would need more memory than the controller can keep permanently. Use a broker on
    your local network, never exposed to the Internet.

### The root topic { #root-topic }

Everything the controller publishes or listens to lives under a single prefix — the **root
topic** — which isolates its namespace from that of other controllers on the same broker:
`[root]/shades/1/position`, `[root]/groups/2/direction/set`, etc. It can **never be empty**: an
empty root topic would publish and subscribe directly at the broker's root, where any other
client could drive your devices. If it is not filled in, the controller fills the field
automatically with `espsomfy-<server identifier>` (the same 6-character identifier as in the
[backup file](../../controller/system/backup-anatomy.md#header-record)). Wildcards
(`+`, `#`), a leading `/` or `$`, and control characters are refused when typed.

!!! tip "Tip"

    To explore what is really published without guessing, a tool such as
    **[MQTT Explorer](http://mqtt-explorer.com/)** shows your broker's full tree live, topic by
    topic — far more telling than this page to get a concrete idea before writing a single line
    of integration.

### A concrete example { #example }

With the root topic `espsomfy-CF8CF4` and device no. 1, *Bay window*, here are a few topics as an
MQTT explorer shows them:

```
espsomfy-CF8CF4/status                       online
espsomfy-CF8CF4/shades                       [1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18]
espsomfy-CF8CF4/shades/1/name                Bay window
espsomfy-CF8CF4/shades/1/shadeType           4
espsomfy-CF8CF4/shades/1/position            100
espsomfy-CF8CF4/shades/1/target              100
espsomfy-CF8CF4/shades/1/direction           0
espsomfy-CF8CF4/groups/1/name                Ground floor
espsomfy-CF8CF4/groups/1/direction           0
```

`position` at `100` and `direction` at `0`: the Bay window is **closed and stopped** (`0` = open,
`100` = closed, unless the device has its "Reversed position" setting on, see
[Devices](../../home/devices/index.md)).

## Published topics (read only) { #published }

All the values below are **retained** by the broker: a client that connects afterwards reads the
last state right away, without waiting for the next change.

### System information { #system }

| Topic | Content |
|---|---|
| `[root]/status` | the client's **Last Will (LWT)** — `online` while connected, `offline` as soon as it drops (cleanly or not) |
| `[root]/ipAddress` | Current IP address |
| `[root]/host` | Configured host name |
| `[root]/firmware` | Firmware version |
| `[root]/serverId` | The controller's unique identifier |
| `[root]/mac` | MAC address |
| `[root]/uptime` | Running time in seconds, published again every 60 s |
| `[root]/shades`, `/groups`, `/rooms`, `/schedules` | A JSON array of the identifiers currently configured for each family — e.g. `[1,2,4]` — published again at each (re)connection, handy to build a dashboard that finds out by itself what exists |

### Devices (`[root]/shades/[shadeId]/…`) { #published-shades }

| Topic | Content |
|---|---|
| `shadeId`, `name`, `remoteAddress`, `shadeType`, `tiltType` | Identity — see the [value tables](../../controller/system/backup-anatomy.md#device-types) for `shadeType`/`tiltType` |
| `flipCommands`, `flipPosition` | The device's reverse settings |
| `position`, `target` | Current and target lift position (0-100) |
| `tiltPosition`, `tiltTarget`, `tiltDirection` | The same for tilt — **absent** if the device has no tilt |
| `direction` | `-1` up, `0` stopped, `1` down |
| `slots` | `1` if the slots are open, `0` otherwise. During a movement, it already shows the target position |
| `closure` | `open`, `slots` (slots open) or `closed`. Only updated once stopped |
| `mypos`, `myTiltPos` | Favorite position ("My"), `-1` if not set |
| `lastRollingCode` | Last rolling code used |
| `flags` | Raw mask of the sensor flags (see [Backup file anatomy](../../controller/system/backup-anatomy.md#device-record)) |
| `sunFlag`, `sunny` | Only present if the device has a sun sensor paired |
| `windy` | Always published, whether a wind sensor exists or not |
| `remotes/[1-15]/address`, `remotes/[1-15]/rssi` | Address and last radio signal of each linked remote: occupied slots only |

!!! note "Slots"

    `slots` and `closure` only exist for a shutter whose
    [slat packing](../../home/devices/calibration.md#slat-packing) is measured both up and down.
    The shutter resting with its slots open is at position `99`; at `100`, the slats are packed.
    These two topics keep the same values when "Reversed position" is on, whereas `position`
    gives `1` and `0`.

!!! note "Note"

    During a movement, `position`/`target`/`tiltPosition`/`tiltTarget` are published again at
    most once per second (so as not to flood the broker with each 20 %-per-second step of the
    position tracking) — except the final position at the stop, always published without delay.
    `direction`, `tiltDirection` and the sensor flags, on the other hand, are **never** delayed:
    they only change at transitions, not as a continuous stream.

### Groups (`[root]/groups/[groupId]/…`) { #published-groups }

| Topic | Content |
|---|---|
| `groupId`, `name`, `remoteAddress`, `groupType` | Identity; `groupType` is `0` for a paired group, `1` for a free group |
| `flipCommands` | Reverse setting |
| `direction` | `-1`/`0`/`1`: the direction shared by the moving members; `0` if nothing moves or if their directions differ |
| `lastRollingCode` | The group's last rolling code |
| `flags`, `sunSensor`, `sunFlag`, `sunny`, `windy` | Same sensors as a device, aggregated over the group |

!!! note "Note"

    A group publishes neither `position` nor `target`: it does not store a position of its own,
    it only sends a command that all its members receive, see
    [Groups](../../home/groups/index.md).

### Rooms (`[root]/rooms/[roomId]/…`) { #published-rooms }

| Topic | Content |
|---|---|
| `roomId`, `name`, `sortOrder` | Identity and display order |

### Schedules (`[root]/schedules/[scheduleId]/…`) { #published-schedules }

| Topic | Content |
|---|---|
| `scheduleId`, `name`, `enabled` | Identity and enabled state |
| `targetType` | `shade`, `group` or `scene` |
| `targetId`, `targetPos`, `targetTilt` | Target and target position |
| `dayMask` | Day mask (see [Backup file anatomy](../../controller/system/backup-anatomy.md#schedules-block)) |
| `timeRef` | `clock`, `sunrise` or `sunset` |
| `hour`, `minute`, `sunOffset` | Fixed time, or offset in minutes for sunrise/sunset |
| `positionMode` | `position`, `my` or `tiltonly` |
| `retries` | Configured resend attempts |
| `nextTime` | Actual time of the next firing (`HH:MM`) — absent if it cannot be calculated (e.g. sunrise/sunset without a [geographic position](../../controller/preferences/index.md#position) configured) |
| `lastRun` | ISO 8601 timestamp of the last actual firing |

### Scenes (`[root]/scenes/[sceneId]/…`) { #scenes }

| Topic | Content |
|---|---|
| `[root]/scenes` | The list of existing scene numbers, for example `[1,2]` |
| `sceneId`, `name` | Identity |
| `roomId` | Room it is sorted into, `0` for **Whole house** |
| `steps` | Number of devices in the scene |

These topics are published with the "retain" flag and removed when the scene is deleted. The
targets of each device are not published.

### Listened remotes (`[root]/listeners/[address]/event`) { #published-listeners }

Each press on a [listened remote](../triggers.md) publishes a JSON message, for example
`{"event_type":"up","rssi":-62}`. It is **not** retained: a client that connects later does not
see past presses.

## Subscription topics (control) { #commands }

The controller subscribes to these topics to receive commands. The **payload must be an
integer** — anything that is not one (text, empty, decimal) is silently ignored rather than
misread.

!!! danger "Warning"

    **Never publish these topics with the "retain" flag, and avoid any QoS above 0.** A retained
    message on a command topic is sent again by the broker at each reconnection of ESPSomfy-RTS —
    the controller would then replay the same command endlessly at each restart or network
    outage. These topics are meant to be published once, at the moment of the command, never
    kept.

### Devices (`[root]/shades/[shadeId]/…/set`) { #set-shades }

| Topic | Value | Effect |
|---|---|---|
| `direction/set` | `-1`, `0`, `1` | Up / My: stops a moving device, sends it to its My position if it is stopped / Down |
| `target/set` | `0`-`100` | Moves to X % |
| `slots/set` | `0`, `1` | `1` opens the slots. `0` closes fully, but only if the slots are open: an open shutter does not go down |
| `tiltTarget/set` | `0`-`100` | Tilts to X % |
| `mypos/set`, `myTiltPos/set` | `-1`-`100` | Sets the favorite position (`-1` clears it) |
| `position/set`, `tiltPosition/set` | `0`-`100` | **Resynchronizes** the stored position without moving the motor (useful with an external sensor) |
| `sunFlag/set` | `0`, `1` | Turns sun sensor tracking on or off |
| `sunny/set`, `windy/set` | `0`, `1` | Simulates the state of a sun or wind sensor — see [Devices](../../home/devices/index.md) |

**Clearing the favorite position**: `-1` on either of the two topics clears both the height and the
tilt. **The device first goes to its favorite position**, because the motor only forgets it once
there. A simulated favorite position is cleared without any movement. `-1` is ignored if the device
is moving or has no favorite position.

### Groups (`[root]/groups/[groupId]/…/set`) { #set-groups }

| Topic | Value | Effect |
|---|---|---|
| `direction/set` | `-1`, `0`, `1` | Up / My / Down, for all the members. On a [free group](../../home/groups/index.md#free), `0` only stops: at rest, nothing moves |
| `target/set` | `0`-`100` | Moves all the members to X % |
| `sunFlag/set`, `sunny/set`, `windy/set` | `0`/`1` | Same effects as a device, applied to the whole group |

### Schedules (`[root]/schedules/[scheduleId]/enabled/set`) { #set-schedules }

| Topic | Value | Effect |
|---|---|---|
| `enabled/set` | `0`, `1` | Disables/enables the schedule remotely, without going through the interface |

### Scenes (`[root]/scenes/[sceneId]/apply/set`) { #set-scenes }

| Topic | Value | Effect |
|---|---|---|
| `apply/set` | `1` | Starts the scene, like its `Apply` button (see [Scenes](../../home/scenes/index.md#principle)). `0` and scenes that do not exist are ignored |

### House and rooms (`[root]/home/[roomId]/direction/set`) { #set-home }

| Topic | Value | Effect |
|---|---|---|
| `home/0/direction/set` | `-1`, `0`, `1` | Opens, stops or closes the whole house |
| `home/[roomId]/direction/set` | `-1`, `0`, `1` | The same for a single room |

Open and close only target shutters, roller shades, blinds and curtains: never a garage door, a
gate, an awning or a dry contact. `0` stops all the devices targeted.

## Command examples { #examples }

Taking the example above (root topic `espsomfy-CF8CF4`, device no. 1 *Bay window*, group no. 1
*Ground floor*), here is what it looks like with `mosquitto_pub` (adapt `-h` to your broker's
address):

```bash
# Open the Bay window fully
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/target/set' -m '0'

# Close it fully
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/target/set' -m '100'

# Stop it mid-movement (or send it to its My position if it is stopped)
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/direction/set' -m '0'

# Set it to 30 % closed
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/target/set' -m '30'

# Open its slots
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/slots/set' -m '1'

# Close all the devices of the "Ground floor" group
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/groups/1/target/set' -m '100'

# Disable schedule no. 2 without touching the interface
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/schedules/2/enabled/set' -m '0'

# Start scene no. 1
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/scenes/1/apply/set' -m '1'

# Report wind to the Bay window
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/shades/1/windy/set' -m '1'

# Close the whole house
mosquitto_pub -h 192.168.1.24 -t 'espsomfy-CF8CF4/home/0/direction/set' -m '1'
```

And to follow live everything the controller publishes (the command-line equivalent of MQTT
Explorer):

```bash
mosquitto_sub -h 192.168.1.24 -t 'espsomfy-CF8CF4/#' -v
```

## MQTT auto-discovery { #auto-discovery }

If **Publish discovery** is on, the controller automatically publishes configuration records
recognized by compatible home automation platforms (Home Assistant among them, under the topic
chosen as **Discovery topic**): each device appears as a cover (`cover`) or a switch (`switch`)
depending on its type, each linked remote as a sensor, each schedule as an enable switch with two
sensors (next firing, last firing), and each scene as a scene (`scene`) to start, under
`[discovery topic]/scene/[serverId]/scene[sceneId]/config`. Added to these are a `cover` entity
for the whole house, named after the house, and an event (`event`) per listened remote.

A shutter that handles slots gets two more entities:

* a **slots** switch: turning it on opens the slots, turning it off closes the shutter fully, but
  only if its slots are open;
* a **closure** sensor: *Open*, *Slots open* or *Closed*.

Their texts are in French if the controller is in French, in English for any other language.

!!! tip "Tip"

    If Home Assistant is your target, prefer the dedicated
    [ESPSomfy-RTS Enhanced](../index.md#home-assistant) integration to this auto-discovery: it
    adds editable schedules, backups, updates and a settings panel.
