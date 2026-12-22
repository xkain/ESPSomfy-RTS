---
fr_source: 1cab95d4f157
---

# Exposed entities

The **ESPSomfy-RTS Enhanced** integration creates in Home Assistant one device for the
ESPSomfy-RTS controller itself, then one device per device and per group. Each carries its
entities: commands, sensors, configuration switches.

All entities are enabled as soon as they are created: none is disabled by default.

![Devices created by the integration](home-assistant/img/ha-integration){ .on-glb }

## The devices created { #devices-created }

| Home Assistant device | Model shown | What it carries |
| :--- | :--- | :--- |
| **The ESPSomfy-RTS controller** | the model announced by the controller | **Whole home**, the scenes and their schedules, buttons, firmware update, diagnostic sensors, last backup |
| **A device** | `ESPSomfy-RTS Device` | its `cover` entity (or its dry contact switch), its sun and wind sensors, the signal sensors of its linked remotes, its schedules |
| **A group** | `ESPSomfy-RTS Group` | its `cover` entity, its sun and wind sensors, its schedules |
| **A listened remote** | `ESPSomfy-RTS Listened Remote` | its `event` entity, see [Listened remotes](listened-remotes.md) |

Devices, groups and listened remotes are attached to the ESPSomfy-RTS controller: their card says
"via" this controller.

The ESPSomfy-RTS controller's card also shows:

* its **serial number**, which is the controller's server identifier;
* its **hardware version**, which is its hardware profile (`GENERIC` on a generic board), on a v3
    firmware;
* its **MAC address**, on a v3 firmware: Home Assistant matches it with the card your router
    already has for the board;
* a link to the controller's web interface.

![The ESPSomfy-RTS controller's card in Home Assistant](home-assistant/img/ha-appareil-hub){ .on-glb }

### Room and area { #zones }

When it is created, the Home Assistant device of a device or a group receives as its **suggested
area** the name of its [room](../v3/home/rooms.md) on the controller.

If you then change the area in Home Assistant, the integration looks on the controller for a room
**with the same name** (ignoring case):

| Situation | What happens |
| :--- | :--- |
| A room has this name | the device or group is put there on the controller, then the integration reloads |
| No room has this name | nothing is sent: the area only exists in Home Assistant |
| You remove the area | nothing is sent |
| The controller is unreachable or refuses | a notification says the change only exists in Home Assistant |

!!! tip "Matching areas and rooms"

    Give your rooms on the controller the same names as your areas in Home Assistant: a change of
    area on one side then puts the device in the same place on the other.

### Names { #names }

A device's `cover` entity has no name of its own: it takes its Home Assistant device's name, so
the device's. The other entities add their label to this name, for example **Lounge Sun
sensor**.

A rename made on the controller is followed in Home Assistant. If you renamed the device in Home
Assistant, it is your name that stays shown.

### When the list changes { #resync }

The integration reloads by itself **5 seconds** after one of these changes made on the controller:

* a device, a group or a scene added or deleted;
* a scene renamed;
* a schedule added, deleted, renamed, or whose fixed time changed;
* a group whose members changed.

When the integration starts, the Home Assistant devices and entities of what no longer exists on
the controller are removed: deleted devices, groups and scenes, schedules that disappeared,
unlinked remotes. Listened remotes are the exception: their Home Assistant devices are never
removed, deleting them is up to you.

### Availability { #availability }

The entities follow the WebSocket link with the controller: they become **unavailable** when it
drops and come back on reconnection. The **Last backup** sensor and the scenes are the exception:
the first describes files kept in Home Assistant, and a scene stays shown even with the controller
disconnected.

## Inventory { #inventory }

### On a device { #on-device }

| Platform | Entity | Created when |
| :--- | :--- | :--- |
| `cover` | the device itself | for any device, except the **Switch** types |
| `switch` | **Dry contact** | for the **Switch (1 button)** and **Switch (2 buttons)** types, in place of the `cover` |
| `binary_sensor` | **Sunlight** | the device has the **Sun sensor** option, or it is an awning that does not have the option turned off |
| `binary_sensor` | **Wind** | the device has the **Sun sensor** option, or it is an awning |
| `switch` | **Sun sensor** | the device has the **Sun sensor** option, or it is an awning that does not have the option turned off; never for a switch |
| `sensor` | **Transmitter 1**, **Transmitter 2**… | one per remote linked to the device, v3 firmware |
| `switch` | **{name} ({time})** | one per schedule that targets the device |
| `sensor` | **{name} ({time}) next run** | one per schedule that targets the device |
| `sensor` | **{name} ({time}) last run** | one per schedule, if the firmware keeps this record |

!!! note "Awning and the Sun sensor option"

    An awning whose **Sun sensor** option is turned off on the controller only has the **Wind**
    sensor: neither **Sunlight**, nor a **Sun sensor** switch.

### On a group { #on-group }

| Platform | Entity | Created when |
| :--- | :--- | :--- |
| `cover` | the group itself | for each group |
| `binary_sensor` | **Sunlight** and **Wind** | the group has the **Sun sensor** option |
| `switch` | **Sun sensor** | the group has the **Sun sensor** option |
| `switch` and `sensor` | the entities of its schedules | one set per schedule that targets the group |

### On the ESPSomfy-RTS controller { #hub }

| Platform | Entity | Created when |
| :--- | :--- | :--- |
| `button` | **Restart** | firmware v2.3.0 or later |
| `button` | **Backup** | always |
| `button` | **Download backup** | always |
| `update` | **ESP32 Firmware** | always |
| `cover` | **Whole home**, or the home name set on the controller | v3 firmware, if the controller has at least one shutter, blind or curtain |
| `scene` | one per scene of the controller, under its name | v3 firmware |
| `switch` and `sensor` | the entities of the schedules that run a scene | one set per scene schedule |
| `sensor` | **Last backup** | always |
| `sensor` | diagnostic sensors | depending on what the controller announces, see [Diagnostics](diagnostics.md) |

## A device's `cover` entity { #cover }

### Device class { #classes }

The device class follows from the **Type** chosen on the device's page. It sets the icon and the
state labels Home Assistant shows.

| Type on the controller | Class in Home Assistant | Particularity |
| :--- | :--- | :--- |
| Shutter | `shutter` | |
| Roller shade | `shade` | |
| Blind | `blind` | |
| Curtain (left, center, right) | `curtain` | |
| Awning | `awning` | reversed opening direction, handled by the integration |
| Garage (1-button) | `garage` | single command, see below |
| Garage (3-button) | `garage` | |
| Gate (left, center, right) | `gate` | |
| 1-button gate (left, center, right) | `gate` | single command, see below |
| Switch (1 or 2 buttons) | none | no `cover`: a **Dry contact** switch |

### What the entity can do { #capabilities }

An ordinary device opens, closes, stops and is set to a position from 0 to 100 %, in the Home
Assistant convention: **0 = closed, 100 = open**. The integration does the conversion itself for
an awning or a device with **Reversed position**.

The **Tilt type** adds or removes capabilities:

| Tilt type | Effect |
| :--- | :--- |
| None | position only |
| Tilt motor, Integrated, Euro tilt | position and slat tilt |
| Tilt only | tilt only: no position, no opening or closing in height |

**Single-command** devices (Garage (1-button) and 1-button gates) have no settable position: a
single frame drives the motor, which decides the direction itself. Home Assistant only offers the
buttons that make sense in the current state. The details are in
[Services](services.md#single-command).

!!! note "Stopping a still device sends it to its favorite position"

    An RTS remote's Stop button is the My button: it stops a moving device and sends a stopped
    device to its favorite position. Stopping from Home Assistant does the same, except for a
    single-command device: when stopped, it receives nothing.

## A group's `cover` entity { #group-cover }

A group is a `cover` entity that gathers the entities of its members:

* its **position** and its **tilt** are the average of its members';
* its device class is always `shade`;
* its `entity_id` attribute lists its members' entities.

```jinja
{{ state_attr('cover.south_front', 'entity_id') }}
```

Opening or closing a group goes out as **a single command** to the controller. When its members do
not all go the same way (an awning with ordinary devices, for example), the integration commands
each member separately. The details are in [Services](services.md#group-actions).

## The Whole home `cover` entity { #whole-home }

**Whole home** commands the controller's shutters, blinds and curtains in one go, like the
**Open all**, **Stop all** and **Close all** buttons of the
[dashboard](../v3/dashboard/index.md#house): an awning, a gate, a garage door or a dry contact are
not part of it. It carries the home's name if one is set in **Customize the dashboard**,
otherwise **Whole home**.

* Open, close and stop go out as **a single command** to the controller, which sends them to each
    device through its radio queue; stop only acts on those that are moving.
* Its position is the average of its members', and its `entity_id` attribute lists them.
* It has no favorite position, and no sun or wind: the integration's own actions
    (`set_my_position`, `set_sunny`…) do not apply to it.

## Scenes { #scenes }

Each [scene](../v3/home/scenes/index.md) of the controller becomes a `scene` entity, on the
ESPSomfy-RTS controller, with a clapperboard icon. Activating it runs the scene on the controller,
which sends each step itself. Its state is the date of its last run, whether it came from Home
Assistant, from the controller's interface or from a schedule.

A scene is created and edited in the controller's interface; a schedule that runs it is created in
the [panel](panel.md#schedules) or through the
[`create_scene_schedule`](schedules.md#create) action.

## Dry contact switch { #dry-contact }

A device of the **Switch** type becomes a switch, on when the controller reports it active.

| Type | Turn on | Turn off |
| :--- | :--- | :--- |
| Switch (1 button) | toggles | toggles |
| Switch (2 buttons) | opens (closes if **Reversed commands**) | closes (opens if **Reversed commands**) |

Its icon follows the state vocabulary chosen on the device's page:

| Vocabulary | Icon on / off |
| :--- | :--- |
| On / Off | a switch's default icon |
| On / Off (lit) | light bulb on / off |
| Open / Closed | door open / closed |
| Active / Inactive | play / stop |

## Sun and wind { #sun-wind }

| Entity | What it shows | Category |
| :--- | :--- | :--- |
| **Sunlight** | the controller considers the device or group to be in the sun | none |
| **Wind** | the controller considers the device or group to be in the wind | none |
| **Sun sensor** | the motor's sun mode is on; turning it on sends the RTS Sun Flag command, turning it off the Flag command | Configuration |

To report sun or wind yourself, use the `set_sunny` and `set_windy` actions: see
[Services](services.md#sun-and-wind).

## Linked remotes: Transmitter 1, 2… { #transmitters }

On a v3 firmware, each remote linked to a device gives a **Transmitter N** sensor: the level of the
signal received from this remote, in dBm. It updates at each press on the remote.

* As long as no frame has been received from this remote since the controller started, the sensor
    is **Unknown**.
* The number is the remote's place in the list of
    [linked remotes](../v3/home/devices/edit.md#remotes), as in the controller's interface. It can
    change when a remote is unlinked.
* The sensors are created when the integration starts, from the list of linked remotes at that
    moment.

## Schedules { #schedules }

Each [schedule](../v3/home/schedules/index.md) gives three entities, placed on the Home Assistant
device of the device or group it targets; those of a scene schedule, on the ESPSomfy-RTS
controller. Their name takes the schedule's name and its time, or "Sunrise" / "Sunset": two
schedules with the same name thus stay distinct.

| Entity | Role | Category |
| :--- | :--- | :--- |
| **{name} ({time})** | enables or disables the schedule on the controller | Configuration |
| **{name} ({time}) next run** | date and time of the next run; **Unknown** if the schedule is disabled, and for a sunrise or sunset schedule as long as the controller has not given the day's time | Diagnostic |
| **{name} ({time}) last run** | date and time of the last run, as the controller keeps it; lost when it restarts | Diagnostic |

The details are on the [Schedules](schedules.md) page.

## Buttons, update and backup { #hub-entities }

| Entity | Role | Category |
| :--- | :--- | :--- |
| **Restart** | restarts the controller | Configuration |
| **Backup** | backs up the controller's configuration into Home Assistant | Configuration |
| **Download backup** | backs up, then shows a notification with a download link valid for 10 minutes | Configuration |
| **ESP32 Firmware** | updates the controller's firmware | Configuration |
| **Last backup** | date of the most recent backup kept in Home Assistant; its `count` attribute gives the number of files kept | Diagnostic |

The full operation is on the [Backups and updates](backups-and-updates.md) page.
