---
fr_source: 0b6e1a6869da
---

# The control window

Tapping a card on the [dashboard](index.md) opens its **control window**: a large drawing to
handle, the keys, the favorite positions, and quick access to the settings of the device, the
group or the [scene](#scene). On a computer and a tablet, it opens on the right side, tabs under
the title; on a phone, it slides up from the bottom of the screen, tabs at the bottom.

![Control window of a blind, Command tab](v3/img/fiche-commande-commandes){ .on-glb }

The header gives the **name** and the **room**. The window closes with the × button, the Esc key
or a click beside it. It has three tabs for a device: **Command**, **my** and **Options**.
Devices with no favorite position (one-button garage door and gate, switches) have no **my** tab.

## Command { #controls }

| Item | What it shows or does |
|---|---|
| **Drawing** | the device at its position, with its status chip. Dragging or tapping the drawing sends it to that position; during the movement, a marker shows the target. With the keyboard: arrows, Shift + arrow (steps of 10), Home and End. |
| **Rail** | the position in figures, on the side (below for a gate or a curtain); for a blind with slats, a second gauge gives the tilt |
| **Keys** | `Open`, **my** and `Close`. During a movement, **my** becomes `Stop`. A sun button is added if the device has a sensor. |
| **Slots** | round button at the top right of the drawing, for a shutter whose [slat packing](../home/devices/calibration.md#slots) is measured. It opens the small holes between the slats; pressing it again closes fully. |
| **Favorites** | positions in one move: *25 %*, *50 %*, *75 %* to begin with, and the **my** position first (★) when it is set. A blind with slats has two rows, **Position** and **Tilt**. |

For a **one-button device**, a single key toggles, and you can also drag the drawing past the
middle to open or close.

![Control window of a shutter, slots open](v3/img/fiche-commande-ajours){ .on-glb }

![Control window on a phone](v3/img/fiche-commande-telephone){ .on-glb }

### Editing the favorites { #favorites }

The pencil at the end of a row switches the favorites to editing: **+** adds one (six at most),
**×** removes one, `Done` leaves editing. A long press on a favorite also switches the row to
editing. While editing, *Tap a favorite to change its value, drag it to move it.* A long press
on the ★ chip opens the **my** tab. A value outside 0 to 100, already there or equal to the
**my** position is refused. Favorites are saved **on the controller**: every browser sees them.

## my { #my }

![Control window, my tab](v3/img/fiche-commande-my){ .on-glb }

This tab sets the **favorite position** (**my**) that the motor keeps in memory. Dragging or
tapping the drawing places the *my* marker; for a blind with slats, the gauge on the right sets
the tilt.

The **Being set** block shows the chosen value, with the saved value under it (*Saved: …* or
*Not set*).

| Button | Effect |
|---|---|
| `Cancel` | goes back to the Command tab without changing anything |
| `Save` | the device goes to this position, then the motor stores it. If a position is already saved, inactive as long as the value has not changed. |
| `Clear "My" position` | removes the favorite position (shown only if it exists) |

If the **my** position is simulated by the controller (**Simulated favorite position** option on
the [device's page](../home/devices/edit.md#my)), the tab says so.

## Options { #options }

![Control window, Options tab](v3/img/fiche-commande-options){ .on-glb }

Two buttons at the top: `Remote` opens the [virtual remote](virtual-remote.md), `Radio log` opens
the [radio log](../controller/radio/index.md#log) filtered on the device.

The **Information** block:

| Line | Content |
|---|---|
| **Name and room** | the room; the line opens the [General](../home/devices/edit.md#general) tab of the device's page |
| **Last command sent** | the command and how long ago, or *none since startup* |
| **"My" position** | the saved value or *Not set*; the line opens the [my](#my) tab |
| **Linked remotes** | one chip per remote, colored by the strength of its signal, or *No remotes linked*; the line opens the [Linked remotes](../home/devices/edit.md#remotes) tab of the page |
| **Sensors** | if the device has a sensor: *Sun*, *Wind* or *Calm* |
| **Settings** | opens the [Settings](../home/devices/edit.md#settings) tab of the page. If [setup](../home/devices/create.md) steps remain, the line says so (*2 steps left*) and resumes the wizard instead. |
| **Confirm before sending** | `Yes`: each key of the card and the window asks for confirmation. This choice is kept **in this browser** only. |

The **Schedules** block lists the device's schedules (or *No schedule yet*); `+ Add` creates
one: see [Schedules](../home/schedules/index.md).

## A group { #group }

![Control window of a group](v3/img/fiche-commande-groupe){ .on-glb }

A group's window has only two tabs:

* **Command**: `Open`, **my** and `Close` (and the sun button if a sensor is present), then the
    **list of members** with the summary (*5/5 open*, *5 device(s)*). Each member shows its
    drawing, its state, its room and a position bar; tapping it opens its own control window;
* **Options**: `Remote`, then **Name and room**, the number of **Devices**, the **Protocol**,
    **Confirm before sending** and the group's **Schedules**.

## A scene { #scene }

![Control window of a scene](v3/img/fiche-commande-scene){ .on-glb }

The window of a [scene](../home/scenes/index.md) opens by tapping its card on the dashboard, or
with a long press on its chip. It has two tabs:

* **Scene**: `Apply scene`, then the list of its devices (*3 device(s)*, *Scene position, and
    now*). Each one is drawn at the position the scene will give it, with its current state
    (*Now: …*) or *Already in this position*;
* **Options**: the **Information** block (**Name and room**, the number of **Devices**,
    **Ask for confirmation**, **Show on the dashboard**), each line of which opens the scene
    editor, then the **Schedules** that run it.

## Related pages { #related }

* [Dashboard](index.md)
* [Virtual remote](virtual-remote.md)
* [Editing a device](../home/devices/edit.md)
* [Editing a group](../home/groups/edit.md)
* [Scenes](../home/scenes/index.md)
