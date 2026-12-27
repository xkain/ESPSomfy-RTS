---
fr_source: 15f73b63864e
---

# Virtual remote

The **virtual remote** controls a device or a group like a real Somfy remote: held presses, the
**Prog** key, the simultaneous presses of the motor manuals, simulating a sensor. It is useful when
no remote is at hand: pairing a new motor, setting its end limits, adding a remote to it. It takes
on the look of the remote of your choice.

It opens with `Remote` in the window of a [dashboard](index.md) card, or with the **Remote**
button (the remote icon) in the banner of a [device's page](../home/devices/edit.md) or a
[group's](../home/groups/edit.md).

![Virtual remote of a blind: Situo 1 Variation RTS and the Tilt row](v3/img/telecommande-virtuelle-panneau){ .on-glb }

## The panel { #panel }

The panel opens on the side. Its header carries the target's name and, below it, *Virtual remote
· POS: 62%* (with the tilt for a blind with slats, the state for a switch). If the controller's
radio is disabled, the header icon and the remote's light turn red.

Under the header, two tabs: **Remote** and **Advanced**; on a phone (under 768 px), they move to
the bottom of the screen. For a one-key type (garage, gate, 1-button switch) and for a switch,
there is only the remote.

## Remote { #remote }

A drawn remote, whose keys send the real frames. *Holding a key repeats the frame, as on the
real remote. Prog only sends after being held for one second.* With the keyboard, a key sends a
single frame. The light comes on at each transmission.

Depending on the model, the remote also carries:

| Item | Effect |
|---|---|
| **Sun switch** | turns the sun flag on or off, and shows its real state. Only present if the device has a **Sun sensor** ([Settings](../home/devices/edit.md#behavior) tab of its page) |
| **Wheel** | each notch sends a step movement, of the **Number of steps** set in the [Advanced](#advanced) tab. It turns with the mouse wheel, by dragging it, by tapping its upper or lower half, or with the keyboard arrows. 80-bit only |

As long as no model is chosen, the target gets a default remote:

| Target | Default remote |
|---|---|
| device or group with separate commands | **Situo 1 RTS**: Up, **My**, Down and **Prog** |
| one-key type (garage, gate, 1-button switch), or a group whose members all are | **Keygo RTS**: an **Operate** key and **Prog** |

For a blind with a tilt motor, a single motor or in Euro mode, a **Tilt** row is added next to
the remote: Up, **My** and Down for the slats. Each press sends a single command, without repeat.
Its **My** brings the slats to their favorite tilt; it only shows once that tilt is saved. A
tilt-only blind does not need it: the remote's keys already turn the slats.

## Choosing the remote { #choose }

Each device and each group can take on the look of its real remote. The choice is made:

| Where | How |
|---|---|
| [Creating a device](../home/devices/create.md) | once its remote is recognized: *What does it look like?* offers three models, then `Other models` |
| [Creating a group](../home/groups/create.md) | **Virtual remote of the group** tile, at the last step |
| [A device's page](../home/devices/edit.md) | **Settings** tab, **Virtual remote** tile, `Change` |
| [A group's page](../home/groups/edit.md#general) | **General** tab, **Virtual remote** line, under the room |
| Virtual remote | **Advanced** tab, **Remote model** section, `Change remote` |

The choice is optional, and it only changes the drawing: the frames sent stay the device's.

### The Choose a remote window { #window }

![Choose a remote window](v3/img/telecommande-virtuelle-choisir){ .on-glb }

*Only remotes whose every key makes sense for Bay window are offered*, Bay window being the
target's name here. A remote with an **Operate** key only goes to one-key types, a remote with a
wheel only to 80-bit targets. Those that do not fit are listed at the bottom: *Not suitable: …*

| Section | Content |
|---|---|
| **On the controller** | the models already available: *Built in* (Situo 1 RTS, Keygo RTS) or *Installed* |
| **Online catalog** | the models published by the project, with their size: *≈ 2.6 KB to install*. The browser needs Internet access; otherwise: *Catalog offline.* |
| **From a file** | a remote you have drawn: see [Drawing a virtual remote](../contribute/draw-a-virtual-remote.md#try) |

The selected model shows large on the left: *Preview: try the keys of the large remote, nothing
is sent until you choose.* The bottom line says what will happen: *Bay window will use Telis 1
RTS.*, or *Telis 1 RTS will be installed on the controller (≈ 2.9 KB) and assigned to Bay
window.*

For a device, outside the wizard, **Also for the other devices of the same type** applies the
same choice to every device of the same type and the same frame length.

`Choose`, or `Install and choose` for a catalog model, saves the choice.

The controller only keeps the models in use: a model nothing uses any more is removed at the next
choice. Their space is limited; if it runs out: *No room left for another remote: choose one
already on the controller.*

### The catalog { #catalog }

| Model | Keys | For |
|---|---|---|
| **Situo 1 RTS** | Up, My, Down, Prog | all devices and groups with separate commands |
| **Telis 1 RTS** | the same, and the sun switch | same |
| **Smoove Origin RTS** | Up, My, Down, Prog; wall-mounted | same |
| **Centralis Uno RTS** | the same, and the sun switch; wall-mounted | same |
| **Situo 1 Variation RTS** | Up, My, Down, Prog and a ring wheel | 80-bit targets |
| **Telis 4 Modulis** | Up, My, Down, Prog and a wheel | 80-bit targets |
| **Keygo RTS** | Operate, Prog | one-key types (garage, gate, 1-button switch) |

The drawings are inspired by remotes on the market; the brands mentioned belong to their owners.
The catalog grows without a firmware update; to offer yours, see
[Drawing a virtual remote](../contribute/draw-a-virtual-remote.md).

## Advanced { #advanced }

On a screen at least 1,000 px wide, the **Advanced** tab opens a wider window: the remote stays on
the left, the functions show on the right. Below that, a centered window shows only the
functions, without the remote.

![Advanced tab of the virtual remote](v3/img/telecommande-virtuelle-avance){ .on-glb }

| Section | Content |
|---|---|
| **Remote model** | the model in use, and `Change remote`, which opens the [choice window](#window) |
| **Simultaneous presses** | *Follow the motor’s instructions.* `Up and my`, `Down and my`, `Up and down`, `All three keys`. *These combinations are used by setup procedures (direction of rotation, end limits, reset): one press too many can upset the motor’s settings.* |
| **Sensor** | *Simulates a frame from the sun and wind sensor.* The `Sun` and `Wind` boxes, then `Send`. Further down, **Sun flag**: `Enable sun flag` or `Disable sun flag` |
| **Step by step** | *80-bit frames. One press = the chosen number of steps.* `Step up`, `Step down`, the **Number of steps** from 1 to 127, and `Favorite` |

Each combination is a separate button: it sends in one frame the code of the simultaneous press,
as the remote would. They are absent for a switch, as is the sensor.

A [free group](../home/groups/index.md#free) sends nothing in its own name: its remote has no
**Prog**, no simultaneous presses and no `Favorite`. To pair it, see
[Pair a free group](../home/groups/edit.md#pair-free).

`Sun` and the sun flag only show if the device has a **Sun sensor**. The boxes take the device's
real state at each opening; for a group, they start unticked.

**Step by step** only shows for an 80-bit target. The number of steps goes back to 1 at each
opening, and also applies to the remote's wheel. It has nothing to do with the device page's
**Step size**, which is used to track the position.

## Example: a motor without a remote { #example }

1. Reset the motor, following the manufacturer's manual.
2. Create the device with the [wizard](../home/devices/create.md), answering
   `No, I don’t have one` to the remote question, then `Finish later`.
3. Open its page, then `Remote`.
4. Follow the motor's manual with the remote and the simultaneous presses of the **Advanced**
   tab: pairing, direction, end limits, as with a Telis or a Situo.
5. Go back to the [setup](../home/devices/create.md#resume) for the travel times and the
   options.

## Related pages { #related }

* [Dashboard](index.md)
* [Editing a device](../home/devices/edit.md)
* [Pairing and direction](../home/devices/pairing.md)
* [A group's page](../home/groups/edit.md)
* [Drawing a virtual remote](../contribute/draw-a-virtual-remote.md)
