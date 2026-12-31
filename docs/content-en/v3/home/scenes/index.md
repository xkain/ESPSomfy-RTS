---
fr_source: f34ee3ff3aab
---

# Scenes

A scene sets several devices **each to the position you want, with a single command**. For
example, a *Movie* scene closes the living room, lowers the bay window shade to 20 % and leaves
the kitchen half open. A *Heatwave* scene closes the south-facing windows and half-opens the
north-facing ones. Once the scene is set up, a single press is enough.

You can start it by hand, from the [dashboard](../../dashboard/index.md#scenes) or its page. It
can also start on its own, at a time or with the sun, through a [schedule](../schedules/index.md),
or from your home automation system.

A scene only controls the devices you put in it; the others do not move. This page describes
what a scene does and the list of scenes. Creating and editing each have their page:
[Creating a scene](create.md), [Editing a scene](edit.md).

## What a scene does { #principle }

A scene is a list of devices, each with its target. Starting it puts these commands in the
controller's transmit queue, **one after the other**, in the order of the list, with the **delay
between commands** set in [Radio](../../controller/radio/index.md). Devices missing from the list
do not move.

| Target | Command sent |
|---|---|
| **Position** | the device goes to the set percentage, and to the set tilt if it has slats |
| **Slots** | the device goes down, its bottom landed and the small holes between the slats open: for a shutter that handles [slots](../devices/calibration.md#slots) |
| **My** | the **My** command: the motor goes to the favorite position stored in the motor. If the device is already moving, the controller brings it to the favorite position it knows; if it knows none, the device stops |
| **Tilt** only | for a device whose tilt type is **Tilt only**: the slats go to the set tilt |

| Point | Behavior |
|---|---|
| **During the scene** | a stop sent to one of its devices stops it, and the scene sends it nothing more; the rest carries on for the others |
| **Device deleted** | it is removed from the scenes that held it; the scene stays |
| **Room deleted** | a scene sorted into that room moves to **Whole house** |
| **Motor feedback** | none: like any RTS command, the scene goes out without acknowledgment. The positions shown are those the controller calculates |

A scene only holds devices, not groups: for a group to be part of it, add its devices one by
one, each with its position.

With MQTT discovery on, each scene appears in Home Assistant as a scene, to start from a
dashboard or an automation: see [MQTT topics](../../home-automation/mqtt/topics.md#scenes).

**14 scenes** at most.

## The list { #list }

You reach the **Scenes** page through the **Scenes** entry of the sidebar, which shows their
number (*5 scene(s)*), or through the pencil of the **Scenes** tile in the dashboard's
[Create and manage](../../dashboard/index.md#create-manage) panel.

![Scenes page](v3/img/scenes-page){ .on-glb }

### The banner { #banner }

The banner is on the left on a computer, at the top of the page on a tablet and a phone (under
1000 px).

| Item | Content |
|---|---|
| **Icon** | the scenes icon |
| **Title** | **Scenes** |
| **Description** | *A scene sets several devices, each to its own position, with a single command.* |
| **Gauge** | the scenes created and the free slots, for example *5 of 14* and *9 slots left*, with a fill bar |

On a tablet, the description is hidden. On a phone (under 768 px), the gauge shrinks to
*5 of 14*, and the tools move behind the banner's ⋮ button (`Search and sort`).

### Search and sort { #tools }

| Tool | Effect |
|---|---|
| **Search** (*Search a scene, a device…*) | keeps the scenes whose name, room or device name contains the text typed |
| **Sort** `A → Z` | a single list, in alphabetical order |
| **Sort** `By room` | one subheading per room (icon, name, number of scenes), the rooms in alphabetical order, **Whole house** last |

### Empty list { #empty }

With no scene at all, the page shows **No scenes yet** — *Create “Morning”, “Movie” or “Night”:
every device in the scene goes to the position you give it, in one go.* — and the add tile alone.

### The tiles { #tiles }

At the top of the list, `New scene` (*Several devices, each at its own position*): see
[Adding a scene](#add).

One tile per scene:

| Area | Content |
|---|---|
| **Icon** and **⋮ menu** (**Options**) | the scenes icon; the menu offers `Duplicate` and `Delete` |
| **Name** | the scene's name, then its room (or **Whole house**) and *3 device(s)* |
| **Devices** | the first three, each with its type's icon, its name and its target (*Closed*, *40 %*, *Slots open*, *My*, or the tilt, *30 %* preceded by the slats icon); beyond that, *9 more* |
| `Apply` | starts the scene, without confirmation. Grayed out as long as the scene has no device |

A click elsewhere on the tile opens the [scene's page](edit.md).

`Duplicate` creates a copy, named after the original followed by *2* (*Nap 2*), with the same
devices and settings, and opens its page. It is refused when the 14 scenes exist: *Maximum number
of scenes reached. Delete one before creating a new one.*

### Starting a scene { #start }

While sending, the button that started the scene fills up as the commands go and shows
*Sending 2/3*, then *Sent* for a second and a half, before going back to its label. All the
buttons of this scene follow the progress, on this page, on its page and on the dashboard,
wherever it was started from, schedules and home automation included.

*Sent* means that all the commands have gone out, not that the devices have arrived.

## Adding a scene { #add }

The `New scene` tile, or the **Scenes** tile of the
[Create and manage](../../dashboard/index.md#create-manage) panel, opens the page of an empty
scene: see [Creating a scene](create.md). Once the 14 scenes exist, the tile is grayed out.

## Deleting a scene { #delete }

`Delete`, in a tile's ⋮ menu, asks **Delete "Nap"?** — *This cannot be undone.* —, adding
*1 schedule(s) targeting it will also be deleted.* if schedules start the scene. The `Delete`
button deletes the scene and those triggers; the devices are not touched.

## Related pages { #related }

* [Creating a scene](create.md)
* [Editing a scene](edit.md)
* [Dashboard](../../dashboard/index.md#scenes)
* [Schedules](../schedules/index.md)
* [Devices](../devices/index.md)
* [MQTT topics](../../home-automation/mqtt/topics.md#scenes)
