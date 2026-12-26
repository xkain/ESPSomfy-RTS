---
fr_source: ead6bb55503b
---

# Editing a scene

A click on a scene, in the [scene list](index.md#tiles), opens its page. There you start the
scene, set its devices and their positions, its name and its behavior, and manage its schedules.
It reads as a banner and three tabs: **Devices**, **General** and **Schedules**.

![Scene page, Devices tab](v3/img/scenes-fiche){ .on-glb }

## The banner { #banner }

| Item | Content |
|---|---|
| **Icon** | the scenes icon |
| **Title** | the scene's name |
| **Subtitle** | the room and the number of devices: *Whole house · 4 device(s)* |
| `Apply scene` | starts the scene as it is **saved** on the controller (see [Starting a scene](index.md#start)). Grayed out as long as the list is empty |
| **Chip** | the room, or **Whole house**. Hidden on a tablet and a phone |

The subtitle and the chip follow what you type, even before saving.

## Saving { #save }

Nothing applies right away, not even the devices: as soon as a setting changes, a save bar
appears, with the list of changes (*Name: Morning → Wake-up*,
*Devices: 3 device(s) → 4 device(s)*, or *Devices: 3 device(s) → positions changed* when only the
targets changed), `Cancel`, which puts back the saved scene, and `Save`.

The name must have 1 to 20 characters, otherwise: *You must provide a device name between 1 and
20 characters.* A successful save shows *Saved successfully*. Leaving the page with pending
changes asks for confirmation.

## Devices { #devices }

The **What the scene does** tile: *Only the devices in the list move, one after the other. The
others stay where they are.* Empty list: *No devices yet.*

Each line shows the icon of the device's type, its name, its room and its target. A click on the
line expands it:

| Setting | Present | Effect |
|---|---|---|
| `Position` / `My` | if the device's type has a favorite position, and it is not in **Tilt only** | picks the target. With `My`: *The device goes to the My position stored in its motor.* |
| `Slots` | between `Position` and `My`, for a shutter that handles [slots](../devices/calibration.md#slots) | the device goes down and leaves its slots open, with nothing else to set. The target reads *Slots open*, or shows only the slots icon on a phone |
| **Position** | with `Position` | a slider from 0 to 100 %, whose value and ends read in the device's own words (*Open*, *Closed*, a percentage) |
| **Tilt** | if the device has slats, except with `My` | a slider from 0 to 100 %. It is the only setting of a device in **Tilt only** |
| `Remove from scene` | always | removes the line |

![Scene whose first device opens its slots](v3/img/scenes-fiche-ajours){ .on-glb }

Under the list:

| Button | Effect |
|---|---|
| `Add devices` | opens the panel of the same name: see [Adding devices](create.md#add) |
| `Take their current positions` | copies into each line the device's current position and tilt; a `My` target goes back to a position. Grayed out as long as the list is empty |

The lines are sent in the order of the list. To change that order, remove a line then add the
device again: it comes back last.

The **Good to know** tile recalls two limits:

* *“Take their current positions” copies the positions the controller has calculated. RTS radio
  sends nothing back: if a device was moved by a remote the controller does not listen to, its
  position may be wrong.*
* *Commands are sent one after the other, with the delay between commands set in Radio. A stop
  sent during the scene halts the targeted device; the rest carries on.*

## General { #general }

![Scene page, General tab](v3/img/scenes-fiche-general){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Name and room** | **Name** (20 characters at most) and **Room**, or **No room**. The room sorts the scene in the list and on the dashboard; it does not limit the scene's devices, which can come from the whole house |
| **Behavior** | **Show on the dashboard** (*A button to run the scene from the dashboard.*) and **Ask for confirmation** (*Before running the scene from the dashboard.*), each `Yes` / `No` |

**Ask for confirmation** only applies to the dashboard: the scene's page, the list tile,
schedules and home automation start the scene without asking.

## Schedules { #schedules }

![Scene page, Schedules tab](v3/img/scenes-fiche-schedules){ .on-glb }

The schedules that start this scene, preceded by the `Add a schedule` tile, which shows the
number of triggers still available on the controller (*18 trigger(s) remaining*); it is grayed
out when none is left. The [schedule window](../schedules/create.md#schedule-window) opens there
with the scene as its target, which cannot be changed. See
[A scene as target](../schedules/create.md#scene).

## Related pages { #related }

* [Scenes](index.md)
* [Creating a scene](create.md)
* [Schedules](../schedules/index.md)
* [Dashboard](../../dashboard/index.md#scenes)
