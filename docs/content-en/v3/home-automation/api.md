---
fr_source: d6777cf2052e
---

# REST API

The REST API drives the controller through plain HTTP requests: open a device, start a scene,
read the positions. It is what a home automation system uses when it goes neither through
[MQTT](mqtt/index.md) nor through the [Home Assistant integration](index.md#home-assistant). This
page describes the routes of **port 8081**, meant for that use.

The examples target a controller at the address `192.168.1.42`. Replace it with yours.

## The ports { #ports }

| Port | Role |
|---|---|
| **80** | the web interface and all the API it uses, configuration included. These routes are not documented here and can change from one version to the next |
| **8081** | the subset described on this page, meant for a home automation system. The routes on this page also exist on port 80, except `/discovery`, specific to 8081 |
| **8080** | the WebSocket channel: the controller announces each movement there in real time, without waiting to be asked |

## Security { #security }

Without security, the routes answer any device on the local network. When
[security](../controller/security.md) is on, each protected request carries an `apikey` header,
obtained through [`/login`](#login).

| Point | Behavior |
|---|---|
| **Two levels** | commands and reads are at the **use** level; `/saveSchedule`, `/backup` and `/reboot` require the **configuration** level |
| **Configuration only** scope | with this scope, the use level requires no key: only configuration stays protected |
| **The key depends on the IP address** | it is calculated from your credentials and the IP address that requested it. If that address changes (DHCP, VPN, proxy), a new one must be requested |
| **Radio addresses hidden** | without the configuration level, `remoteAddress` and `lastRollingCode` are `0` and `linkedRemotes` is empty. On `/discovery`, this is always the case |
| **Another site** | a request sent by a web page from another site is refused (`403`), even without security |

## Trying from the browser { #try }

Without security, a command can be tested by typing the address in the browser:

| Action | Address |
|---|---|
| Open device 1 | `http://192.168.1.42:8081/shadeCommand?shadeId=1&command=up` |
| Close it | `http://192.168.1.42:8081/shadeCommand?shadeId=1&command=down` |
| Stop it | `http://192.168.1.42:8081/shadeCommand?shadeId=1&command=stop` |
| Set it to 50 % | `http://192.168.1.42:8081/shadeCommand?shadeId=1&target=50` |
| Start scene 1 | `http://192.168.1.42:8081/applyScene?sceneId=1` |

The identifier of a device, a group or a scene is read in `/shades`, `/groups` or `/scenes`.
With security on, you need a tool that sends the `apikey` header, such as `curl` or Postman.

## Reading the state { #read }

### GET /discovery { #discovery }

Introduces the controller to a home automation system: identity, authentication type, rooms,
devices and groups. Port **8081** only.

| Field | Content |
|---|---|
| `serverId` | the controller's identifier, taken from its MAC address |
| `authType` | `0` no security, `1` PIN code, `2` username and password |
| `permissions` | `1` if the **Configuration only** scope is on, otherwise `0` |
| `groupTarget`, `homeCommand` | `true`: `/groupCommand` accepts `target`, and `/homeCommand` exists. A client checks these fields before using them |
| `homeName` | the house's name |
| `connType` | the **active** connection: `Wifi`, `Ethernet` or `Unknown`. A controller set to Ethernet but fallen back to Wi-Fi returns `Wifi` |
| `memory` | internal memory in bytes: `free` free, `max` largest contiguous block, `min` lowest level reached, `total` |

<details markdown="1">
<summary>Example response (arrays shortened)</summary>

```json
{
  "serverId": "CF8CF4",
  "version": "v3.0.0",
  "model": "ESPSomfyRTS",
  "hostname": "ESPSomfyRTS",
  "authType": 0,
  "permissions": 0,
  "groupTarget": true,
  "homeCommand": true,
  "homeName": "My home",
  "chipModel": "",
  "connType": "Wifi",
  "checkForUpdate": true,
  "memory": { "max": 61428, "free": 111324, "min": 63900, "total": 252476 },
  "rooms": [ { "roomId": 1, "name": "Living room", "sortOrder": 3 } ],
  "shades": [ … ],
  "groups": [ … ]
}
```
</details>

### GET /controller { #controller }

The whole configuration in one response: limits, radio, version, and the lists of rooms,
devices, groups, schedules, scenes, repeaters and listened remotes.

The limits (`maxShades`, `maxGroups`, `maxSchedules`, `maxScenes`…) are the sizes of the internal
tables. The controller keeps two in reserve: 32 gives **30** usable devices, 16 gives **14**
groups or scenes.

<details markdown="1">
<summary>Example response (arrays shortened)</summary>

```json
{
  "maxRooms": 32,
  "maxShades": 32,
  "maxGroups": 16,
  "maxGroupedShades": 32,
  "maxLinkedRemotes": 15,
  "maxListeners": 14,
  "maxRepeaters": 7,
  "maxSchedules": 32,
  "maxScenes": 16,
  "startingAddress": 298191,
  "transceiver": {
    "config": {
      "type": 56, "TXPin": 21, "RXPin": 22, "SCKPin": 18, "MOSIPin": 23, "MISOPin": 19, "CSNPin": 5,
      "rxBandwidth": 99.97, "frequency": 433.42, "rxFrequency": 433.42,
      "txPower": 10, "txGap": 100, "proto": 0,
      "enabled": true, "radioInit": true, "radioBoardType": 1
    },
    "txDropped": 0
  },
  "version": {
    "board": "esp32",
    "layout": 6,
    "checkForUpdate": true,
    "fwVersion": { "name": "v3.0.0", "major": 3, "minor": 0, "build": 0, "suffix": "" },
    "appVersion": { "name": "3.0.0", "major": 3, "minor": 0, "build": 0, "suffix": "" },
    "install": { … }
  },
  "rooms": [ … ],
  "shades": [ … ],
  "groups": [ … ],
  "repeaters": [],
  "schedules": [ … ],
  "scenes": [ … ],
  "listeners": [],
  "repeaterNames": []
}
```
</details>

`frequency` is the transmit frequency, `rxFrequency` the receive one, and `txGap` the delay
between two commands, in milliseconds. See [Radio](../controller/radio/index.md).

### GET /shades and GET /shade { #shades }

`/shades` returns all the devices; `/shade?shadeId=1` a single one.

| Field | Values |
|---|---|
| `position`, `target` | current position and target position, from `0` (open) to `100` (closed) |
| `direction` | `-1` going up, `0` stopped, `1` going down |
| `tiltPosition`, `tiltTarget`, `tiltDirection` | the same for the slat tilt |
| `shadeType` | `0` roller shade, `1` blind, `2` left curtain, `3` awning, `4` shutter, `5` 1-button garage door, `6` 3-button garage door, `7` right curtain, `8` center curtain, `9` and `10` dry contact, `11` to `13` gate left, center, right, `14` to `16` 1-button gate left, center, right |
| `tiltType` | `0` none, `1` separate tilt motor, `2` integrated mechanism, `3` tilt only, `4` Euro mode |
| `flags` | sum of bits: `1` Sun Flag on, `2` sun sensor present, `4` demo mode, `16` it is windy, `32` it is sunny, `128` simulated My position |
| `upTime`, `downTime` | travel times in milliseconds; `tiltTimeUp`, `tiltTimeDown` for the slats |
| `tiltDeadTime` | [delay before tilting](../home/devices/calibration.md#tilt-delay) in milliseconds, from `0` to `5000`, included in `tiltTimeUp` and `tiltTimeDown`; a larger value is brought back to `5000`. Only used for the integrated mechanism (`tiltType` `2`) |
| `tiltSteps`, `tiltExtraSteps` | tilt by motor steps: steps from open to closed slats (`0` = off, tilt by time) and the steps up after a lift move down that don't turn the slats yet; `0` to `127` together. Only used on an 80-bit RTS device with the integrated mechanism (`tiltType` `2`) |
| `myPos`, `myTiltPos` | My position, `-1` if none |
| `linkedRemotes` | the linked remotes: address, name, last signal received (`lastRssi`, `lastRxAgo`) |

<details markdown="1">
<summary>Example response: a blind</summary>

```json
{
  "shadeId": 11,
  "roomId": 6,
  "name": "Blind",
  "remoteAddress": 656307,
  "upTime": 45000,
  "downTime": 44000,
  "paired": true,
  "lastRollingCode": 186,
  "position": 80,
  "target": 80,
  "direction": 0,
  "tiltType": 1,
  "tiltPosition": 30,
  "tiltTarget": 30,
  "tiltDirection": 0,
  "tiltTimeUp": 7000,
  "tiltTimeDown": 7000,
  "tiltDeadTime": 0,
  "tiltSteps": 0,
  "tiltExtraSteps": 0,
  "myPos": -1,
  "myTiltPos": -1,
  "shadeType": 1,
  "bitLength": 56,
  "proto": 0,
  "flags": 0,
  "inGroup": true,
  "repeats": 1,
  "linkedRemotes": [
    { "remoteAddress": 7995403, "lastRollingCode": 0, "lastRssi": -128, "lastRxAgo": -1, "name": "Telis Tilt Office" }
  ]
}
```

The full object carries other setting fields (halfway times, dry contact, favorite
positions…): they are those of the device's page.
</details>

### GET /groups and GET /group { #groups }

`/groups` returns all the groups; `/group?groupId=1` a single one. `linkedShades` lists the
group's devices, in a short form: identifier, room, name, type. `groupType` is `0` for a
[paired group](../home/groups/index.md#types), `1` for a free group. `pairedShades` is only present
while a free group is being paired: it is a bit mask, where bit `shadeId - 1` stands for a device
already paired.

<details markdown="1">
<summary>Example response (list shortened)</summary>

```json
{
  "groupId": 1,
  "groupType": 0,
  "roomId": 0,
  "name": "Ground floor",
  "remoteAddress": 656313,
  "lastRollingCode": 2,
  "bitLength": 56,
  "proto": 0,
  "flags": 0,
  "repeats": 1,
  "sortOrder": 1,
  "linkedShades": [
    { "shadeId": 1, "roomId": 1, "name": "Bay window", "remoteAddress": 656297, "paired": true, "shadeType": 4, "bitLength": 56, "proto": 0, "flags": 0, "repeats": 1 }
  ]
}
```
</details>

### GET /scenes and GET /scene { #scenes }

`/scenes` returns all the scenes; `/scene?sceneId=1` a single one (`404` if it does not exist).
Each step gives the device and its target: `mode` is `position`, `my` or `tiltonly`; `tilt` is
`-1` when the scene does not touch the slats.

<details markdown="1">
<summary>Example response</summary>

```json
{
  "id": 1,
  "name": "Movie",
  "roomId": 0,
  "dash": true,
  "confirm": false,
  "sortOrder": 0,
  "steps": [
    { "shadeId": 1, "mode": "position", "pos": 100, "tilt": -1 },
    { "shadeId": 11, "mode": "position", "pos": 80, "tilt": 30 },
    { "shadeId": 4, "mode": "my", "pos": 0, "tilt": -1 },
    { "shadeId": 12, "mode": "position", "pos": 50, "tilt": -1 }
  ]
}
```
</details>

### Other reads { #other-reads }

| Route | Content |
|---|---|
| `GET /rooms`, `GET /room?roomId=1` | the rooms, or one room |
| `GET /schedules`, `GET /schedule?scheduleId=1` | the schedule triggers, or one trigger |

## Commands { #commands }

Radio commands go through the controller's **transmit queue**, which sends them one after the
other with the delay set in [Radio](../controller/radio/index.md). If the queue is full, the
response is `503` with the message *Radio queue full.*: send the command again a little later.

### /shadeCommand { #shadecommand }

A command to a device. `GET`, `PUT` or `POST`.

| Parameter | Values |
|---|---|
| `shadeId` | from `1` to `30` |
| `command` | `Up`, `Down`, `My`, `Stop`, `StepUp`, `StepDown`, `Toggle`, `Favorite`, `Prog`, `SunFlag`, `Flag`, `Sensor`, `MyUp`, `MyDown`, `UpDown`, `MyUpDown`. Case does not matter |
| `target` | position from `0` to `100`, instead of `command` |
| `repeat` | number of frame repeats. Absent or `0`: the one set on the device |
| `stepSize` | from `1` to `127`, for `StepUp` and `StepDown` on an 80-bit device |

The response is the device's short form, as in `linkedShades`.

!!! warning "A misspelled command still goes out"

    The controller also recognizes the start of a word (`u` for Up, `d` for Down, `m` for My…),
    and turns into **My** any word it does not recognize, without error. `st` gives SunFlag, not
    Stop: write `Stop` in full.

### /tiltCommand { #tiltcommand }

Tilts the slats of a device that has them. `GET`, `PUT` or `POST`, with `shadeId` and `command`
(`Up`, `Down`, `My`, `StepUp`, `StepDown`) or `target` from `0` to `100`. `repeat` and `stepSize`
are ignored.

### /groupCommand { #groupcommand }

A command to a group: a single frame, received by all its motors, for a paired group; one per device
for a free group. `GET`, `PUT` or `POST`.

| Parameter | Values |
|---|---|
| `groupId` | from `1` to `14` |
| `command` | as for `/shadeCommand` |
| `target` | position from `0` to `100` |
| `repeat` | absent: the one set on the group; `0` gives a single repeat |
| `stepSize` | as for `/shadeCommand` |

On a free group, `my` stops the moving devices or, if nothing moves, sends each one to its My
position; it is ignored for 2 seconds after a stop. `Toggle` only acts on one-key devices. `Stop`,
`Favorite` and the simultaneous presses (`MyUp`, `MyDown`, `UpDown`, `MyUpDown`) are ignored.

### /applyScene { #applyscene }

Starts a scene. `GET`, `PUT` or `POST`, with `sceneId=1` in the address or `{"id": 1}` in the
body. Response `{"status":"SUCCESS"}`, `404` if the scene does not exist.

### /homeCommand { #homecommand }

Opens, closes or stops the whole house, or a room. `PUT` or `POST` only, with a JSON body:

```json
{ "command": "down", "roomId": 1 }
```

`command` is `up`, `down` or `stop`; without `roomId`, the command applies to the whole house.
`up` and `down` only target shutters, roller shades, blinds and curtains: never a garage door,
a gate, an awning or a dry contact. `stop` stops all the devices targeted.

### /repeatCommand { #repeatcommand }

Like `/shadeCommand` or `/groupCommand` (with `shadeId` or `groupId`), for a held command: if it
is the same as the previous one, the controller sends the previous frame again instead of
building a new one. It goes out right away, without going through the transmit queue. A free group
ignores it.

### /setPositions { #setpositions }

Corrects a device's **stored** position, without transmitting anything: for example when a sensor
says where it really is. `GET`, `PUT` or `POST`, with `shadeId`, `position` and, for a slatted
device, `tiltPosition`, from `0` to `100`.

### /setSensor { #setsensor }

Passes on a sun or wind state, like a Sunis or Eolis sensor. `GET`, `PUT` or `POST`, with
`shadeId` or `groupId`, `sunny` (`0` or `1`), `windy` (`0` or `1`) and, optionally, `repeat`.
The controller transmits a sensor frame, then reacts after these delays:

| Condition | Delay | Reaction |
|---|---|---|
| Wind | **2 seconds** | the device retracts, whether the Sun Flag is on or not |
| End of wind | **12 minutes** of calm | it can extend again |
| Sun, no wind | **2 minutes** | it extends, if the Sun Flag is on |
| End of sun | **20 minutes** | it retracts, if the Sun Flag is on |

## Logging in: /login { #login }

Exchanges your credentials for the `apikey` key. `POST` or `PUT` only: a `GET` is refused
(`405`).

| Parameter | When |
|---|---|
| `pin` | PIN code security |
| `username`, `password` | username and password security |

```bash
curl -X POST "http://192.168.1.42:8081/login" -H "Content-Type: application/json" -d '{"pin":"1234"}'
```

The response carries `success` and, on success, `apiKey`: 64 hexadecimal characters, to send back
as they are in the `apikey` header.

```bash
curl -H "apikey: <the key received>" "http://192.168.1.42:8081/shadeCommand?shadeId=1&command=up"
```

!!! warning "Too many failures block the IP address"

    The first three failures answer normally, with the number of attempts left (`attempt`,
    `maxAttempts`). From the fourth, the response is `429` with a waiting delay (`retryAfter`):
    15 seconds, doubled at each failure, up to 15 minutes. The counter starts again from zero
    after 15 minutes without an attempt. A `503` response means the controller is short of
    memory to calculate the key: try again.

## Other port 8081 routes { #other-routes }

They require the **configuration** level.

| Route | Role |
|---|---|
| `POST /saveSchedule` | creates or edits a schedule trigger |
| `GET /backup` | returns a backup of the configuration, in the same format as the `Back up` button |
| `POST /reboot` | restarts the controller |

## Related pages { #related }

* [Home automation](index.md)
* [MQTT](mqtt/index.md) and [Published topics and commands](mqtt/topics.md)
* [Security](../controller/security.md)
* [Radio](../controller/radio/index.md)
