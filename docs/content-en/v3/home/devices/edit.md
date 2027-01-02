---
fr_source: 287fda4b12cc
---

# Editing a device

A click on a device, in the [device list](index.md#list) or on the [Home](../index.md) page, opens
its page. There you control the device, change its settings, manage its remotes and its
schedules, and redo a step of its setup. It reads as a banner and four tabs: **General**,
**Linked remotes**, **Settings** and **Schedules**.

![Device page, General tab](v3/img/equipements-fiche){ .on-glb }

## The banner { #banner }

The banner is on the left on a computer, at the top of the page on a tablet and a phone (under
1000 px).

| Item | Content |
|---|---|
| **Drawing** | the device, drawn as on the dashboard, at its current position |
| **Title** | the device's type: *Roller shade*, *Shutter*… |
| **Subtitle** | the state: *Open*, *Closed*, *Slots open*, *62 %*…; for a slatted blind, the tilt follows (*40 % · 30 %*) |
| **Description** | the room |
| **Commands** | **Open**, **My** and **Close**, or **Operate** alone for a one-button type; **Slat tilt** for a slatted blind; **Slots** for a shutter that handles them; then **Remote** |
| **Chips** | the room, then the protocol, the frame length and the ID: *RTS · 56 bits · ID 123456*; for a relay, the protocol only |
| **Help** | on a phone (under 768 px), the **?** button (*Help on this page*) at the top right opens this documentation page |

The commands are icon buttons; their name shows on hover. **My** does not appear for types with
no favorite position: one-button garage and gate, switches.

**Slat tilt** only exists for a blind with a tilt motor, a single motor or in Euro mode. Pressed,
it turns **Open** and **Close** into slat commands: they tilt the slats without moving the
device. **My** stays an ordinary **My** command. Pressing it again gives travel back to the two
buttons.

**Slots** only exists for a shutter whose slat packing is measured both ways (see
[The slots](calibration.md#slots)). It opens the small holes between the slats and stays lit as
long as they are open; pressing it again closes fully.

![Banner of a shutter, slots open](v3/img/equipements-fiche-ajours){ .on-glb width="320" }

**Remote** opens the device's [virtual remote](../../dashboard/virtual-remote.md).

The title and the chips follow the fields of the **General** tab while typing, even before
saving. On a tablet and a phone, the description and the chips are hidden.

## Saving { #save }

The fields of the **General** and **Settings** tabs do not apply right away. As soon as a field
changes, it is marked and a save bar appears: *2 unsaved changes*, the list of changes
(*Name: Lounge → Living room*), `Cancel`, which puts back the saved values, and `Save`.

Before saving, the interface checks:

| Check | Message |
|---|---|
| **Name** from 1 to 20 characters | *You must provide a device name between 1 and 20 characters.* |
| **Device ID** between 1 and 16777215 | *The remote address must be a number between 1 and 16,777,215. This number must be unique for all devices.* |
| **Device ID** free | *The ID already belongs to the device "Street window".* or *… to the group "Living room".*, followed by *Each device and group must have its own ID, otherwise both will respond to the same command.* |
| **Travel time** and **slat** times between 0.5 and 180 s | *Travel times must be between 0.5 and 180 seconds.* (or *Slat times…*) |
| **Slat packing** between 0 and 180 s, and shorter than the travel | *Slat packing must be between 0 and 180 seconds.*; *Slat packing must be shorter than the travel time: at least half a second of movement must remain.* |
| **Halfway point** during the movement | *The halfway point must fall during the movement: after the slats have spread apart and before reaching the end stop.* |
| **Delay before tilting** between 0 and 5 s, and shorter than the slat times | *The delay before tilting must be between 0 and 5 seconds.*; *The delay before tilting must be shorter than the slat times: at least half a second of tilting must remain.* |
| Distinct **GPIO** pins for a relay | *For GPIO controlled motors the up and down GPIO selections must be unique.* (and the variant with **My** for IO_Remote) |

A successful save shows *Saved successfully*. Leaving the page with pending changes asks for
confirmation: **Unsaved changes**, with `Leave without saving` and `Stay on page`.

The **Linked remotes** and **Schedules** tabs, like the setup steps, do not go through this bar:
each action there is saved when it is confirmed.

## General { #general }

| Tile | What it shows or allows |
|---|---|
| **Identity** | **Name** (20 characters at most), **Type**, **Tilt type** (blind only) and **Room**. `Add room` creates a room without leaving the page and picks it (see [Rooms](../rooms.md#from-a-page)). **Show on the dashboard**: `Yes` / `No` |
| **Summary** | the essentials, read only: type, room, protocol and frame length (*RTS · 56 bits*), **Device ID** on its own line (not for a relay), direction, travel time, slat times, **My** position, contact behavior, reversed position, sun sensor, repeats, LED feedback, number of linked remotes (*n/15*) and of schedules. Only the lines that matter for the type are shown |
| **Activity** | **Last command sent** and **Remote heard** (*12 s ago · Up*, *just now · -63 dBm*, or *none since startup*), **Pairing** (*Paired* or *Not paired*) and the device's **Internal number** |

The **Tilt type** offers `None`, `Tilt motor`, `Integrated`, `Tilt only` and `Euro tilt`: see
[Setup](create.md#type) for what each one means.

**Show on the dashboard** set to `No` removes the device's card from the
[dashboard](../../dashboard/index.md): *the card no longer appears on the dashboard, but
schedules and connected home automation systems can still control it.* The choice applies to
every browser.

Changing the type or the tilt type updates on the spot, without saving, the settings offered and
the setup list: a blind switched to `Integrated` shows the slat steps right away.

The activity is held in the controller's RAM: it covers commands from the interface, schedules,
MQTT, groups and repeats, and starts again from zero at each restart. **Remote heard** only
appears if the device has linked remotes.

## Linked remotes { #remotes }

![Device page, Linked remotes tab](v3/img/equipements-fiche-remotes){ .on-glb }

An RTS motor never says where it is. When you use its original remote, ESPSomfy-RTS only knows
it if it **listens** to that remote: otherwise, the displayed position goes wrong at the first
press. Linking a remote to a device means asking it to follow its presses.

The tab reminds you at the top: *A linked remote keeps controlling the device; ESPSomfy-RTS
listens to it to keep the displayed state up to date.* Then come the number of slots taken
(*n/15*), then, as soon as a remote is linked, the reminder about the
[repeater](../../controller/radio/index.md#repeater): *Motor hears a remote poorly? ESPSomfy-RTS
can repeat it. n/7 slots used.* and `See all repeaters`.

The list starts with the `Link remote` tile (*Then press one of its buttons*), grayed out when
the 15 slots are taken. One tile per remote follows. A remote can also be linked from creation,
when the wizard heard it: see [Creating a device](create.md#remote).

### Linking a remote { #link }

![Link remote window](v3/img/equipements-tache-lier){ .on-glb }

1. Click the `Link remote` tile. The window opens already **listening**: *Searching… Press any
   button on the remote to link it.* If the device already has linked remotes, `Cancel` stops
   listening and shows their list.
2. Press a button on the remote, close to the controller (**Up** is the simplest).
3. As soon as the signal is heard, the remote is linked and listening stops: *Remote linked
   successfully (signal: -63 dBm)*, with its protocol, its frame length, its address and its
   signal.

| Result | Message |
|---|---|
| Nothing heard in 30 seconds | **No remote heard** — *Check its battery or move closer to the controller, then try again.* `Retry` |
| Already linked to this device | *This remote is already linked to this device.* |
| Also linked to another device | *It also controls “Street window”: a remote can control several devices.* The link is made anyway |
| 15 slots taken | *All remote slots of this device are in use. Unlink one to add another.* |

Under the result, the window lists the remotes already linked (*Linked remotes · n/15*), with
their name and their signal. `Link another remote` starts listening again; `Close` goes back to
the page.

!!! important "A remote that controls several devices"

    A multi-channel remote, or a channel that controls several devices at once, must be linked
    to **each** of these devices in the interface. Otherwise, only the ones that listen to it
    follow its presses.

### A remote's tile { #tile }

![Tile of a linked remote](v3/img/equipements-tuile-telecommande){ .on-glb width="260" }

| Area | Content |
|---|---|
| **⋮ menu** | `Unlink from the device` |
| **Name** | a free field of 20 characters, *Transmitter 1* by default; it saves on its own when leaving the field. A remote linked to several devices has the same name everywhere. The controller keeps **64 names** at most, all devices combined: a remote linked to several devices counts once, but each channel of a multi-channel remote counts as one |
| **ADDR** | its radio address |
| **Repeat** | `Yes` / `No`: *Relayed by the controller*, or *If the motor hears it poorly*. Applied right away; grayed out when the repeater's 7 slots are taken |
| **Footer** | **Signal**, the level of the last press heard in dBm, and **CODE**, its last rolling code received |

* **Repeat** asks the controller to relay this remote, for a motor that hears it poorly. The
  repeater's slots (7) are shared by the whole controller: see
  [Repeater](../../controller/radio/index.md#repeater).
* The **signal** is the one of the last press heard. The controller does not keep it after a
  restart: the browser then shows the last value it saw.
* The **Remote heard** line of the [General](#general) tab says when a linked remote was last
  heard.

### Unlinking a remote { #unlink }

`Unlink from the device`, in a tile's ⋮ menu, asks **Unlink this remote?** — *"Blind" will no
longer follow its presses. The motor itself still obeys it.*

### Sun and wind sensors { #sensors }

A Somfy sensor (sun, wind) controls the motor by radio, like a remote. For the displayed position
to follow what it makes the device do (the wind blows too hard, the awning retracts), link it the
same way: it only has to transmit while listening.

* Spin the anemometer quickly (a hair dryer does the job).
* Cover then uncover the sun sensor.
* Briefly press the sensor's **Prog** button, if it has one.

## Settings { #settings }

![Device page, Settings tab](v3/img/equipements-fiche-settings){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Setup** | the type's steps and their state, *n/m* done |
| **Travel time** | the times for each direction, slat packing, variable speed, and the slat times |
| **Contact** | a switch's behavior |
| **Behavior** | command direction, position direction, sun sensor, repeats, LED feedback, step size |
| **"My" position** | the favorite position |
| **Communication** | protocol, frame length, ID, a relay's pins |
| **Virtual remote** | the look of the device's virtual remote |
| **Sensitive area** | the rolling code and deletion |

### Setup { #setup }

The tile is titled **Setup · n/m**, with a progress bar. Each line is a step of the
[setup](create.md#setup): its number, or a check mark once done, its title and what it set
(*Normal direction*, *14.2 s / 13.1 s*, *My at 62 %*), or *to do*.

A click on a line opens that step alone in its window, without going through the whole wizard
again. A step already done first shows what it set, with a way to redo it; **Travel time** opens
its [window with tabs](calibration.md#window). If the page has
pending changes, they are saved before the step starts: the step thus starts from the right
type, and a later save of the page does not overwrite what it measured.

Under the list, a button restarts the wizard: `Start the wizard` if no step is done,
`Resume with the wizard` if some remain, `Run the wizard again` when everything is done. The
wizard starts from the first step to do, then goes through all the following ones, done ones
included, opened on their current setting. The page reloads when it closes.

Below, a tip, depending on the state:

| State | Tip |
|---|---|
| Steps remain to be done | *The button resumes with the wizard where you left off; to redo a single step, click its row.* |
| Everything is done | *If the device moves the wrong way, no need to pair it again: the “Direction” row reverses it at any time.* |
| Everything is done, one-button type | *If this device does not always respond, raise its repeat count in the Settings tab of its page.* |

A device created before the setup steps existed, and already paired, shows no state for the
other lines: nothing says what was done.

### Travel time { #travel-time }

A table: one row per setting, one column per direction (**Rise** and **Descent**, **Opening** and
**Closing**, or **Retraction** and **Extension** depending on the type). The fields are edited directly,
in seconds.

| Row | For which types | Values |
|---|---|---|
| **Travel** | all those that travel | from 0.5 to 180 s |
| **Packing** | Shutter | [slat packing](calibration.md#slat-packing). Empty, it has no effect; filled in for both directions, it also gives the [Slots](calibration.md#slots) button |
| **Variable speed** | Shutter, Roller shade, Awning, Blind | the [halfway point](calibration.md#variable-speed). Empty, the speed is assumed constant |

Emptying the **Packing** or **Variable speed** fields and saving removes the setting. A device never
measured has empty fields.

Changing the type keeps the travel times, except from or to a switch. Slat packing is kept only
for a **Shutter**, the halfway point only for the types that offer variable speed. The
[slat tilt](#slat-tilt) goes back to `By time`, at 7 s: set it again.

`Measure again`, or `Measure the travel times` as long as no time is set, opens the
[Travel time window](calibration.md#window), with one tab per setting.

Changing a time by hand counts as the step being done: its line gets checked right away.

### Slat tilt { #slat-tilt }

For a blind that tilts its slats. **Slat tilting** sets the method, `By time` or `By steps`. This
choice only shows for an 80-bit device, `RTS` protocol, with a single (integrated) motor; the others
always work by time.

| Setting | Method | Values |
|---|---|---|
| **Slats opening**, **Slats closing** | `By time` | from 0.5 to 180 s |
| **Delay before tilting** | `By time`, single (integrated) motor | from 0 to 5 s, 0 by default: see [Delay before tilting](calibration.md#tilt-delay) |
| **To close the slats** | `By steps` | the number of steps from flat slats to closed slats |
| **To reopen them** | `By steps` | the number of steps the other way, with one decimal if needed: see [Refine the ratio](calibration.md#tilt-steps-ratio) |
| **No effect after lowering** | `By steps` | the first steps up that do not turn the slats yet, 0 if there are none |
| **Duration of a step** | `By steps` | from 0.01 to 1 s, 0.1 by default. ESPSomfy-RTS uses it to know when the motor has finished. If a tilt requested right after another one interrupts it, raise this value |

Including the steps with no effect, one direction cannot exceed 127 steps.

`Measure again`, or `Count again` by steps, opens the [Slat tilt](calibration.md#slat-tilt) step. If
you switch to `By steps` without having the numbers, leave the fields empty and use this button: it
starts the trial, then the count.

### Contact { #contact }

For a switch only:

| Setting | Effect |
|---|---|
| **Contact behavior after triggering** | `Latching`: the contact stays in its state; `Pulse`: it closes briefly then opens again |
| **Contact closure duration, in milliseconds** | in pulse mode only, from 50 to 10,000 ms |
| **Terms used to report the status** | `On`, `Open` or `Active`, with their opposite (the French interface offers two different words for *On*, which English does not distinguish) |

### Behavior { #behavior }

| Setting | Effect |
|---|---|
| **Reversed commands** | `Yes` / `No`: *Reverses the direction of the commands*. The **Direction** line of the setup sets the same thing |
| **Reversed position** | `Yes` / `No`: *Invert the position (% open)*. By default, 100 % means closed. For a switch: **Reversed state** |
| **Sun sensor** | `Yes` / `No`: *Activates the motor's sun sensor*. Not for garage doors, gates and switches |
| **Frame repeats** | from *1 time* to *20 times*: how many times the frame of each command is sent again in a row, like a button held longer. Raise it if the device, far away or slow to react, does not always respond; leave it at *1 time* on a blind (see below) |
| **LED feedback** | `Yes` / `No`: *Flashes the status LED every time a command is sent to this device.* Only present if a status LED is configured on the controller |
| **Step size** | from 1 to 1,000 (100 by default): the share of travel ESPSomfy-RTS counts for one step, when the device receives a step command. 80-bit devices only, except garage, one-button gate and relay. Not shown when the slats tilt [by steps](#slat-tilt), where **Duration of a step** replaces it |

!!! warning "Repeats and tilting slats"

    A repeat does not send a second command: it extends the same one, and the motor hears it as
    a button held down. On a motor that tilts the slats on a long press, the device then only
    moves a few centimeters, while the displayed position shows a full travel. Keep *1 time*.

    Each repeat also delays the next command by as much: the controller does not listen while
    it transmits.

### "My" position { #my }

For the types that have a favorite position. The tile shows the saved **Position** and, for a
slatted blind, the **Tilt**, or *Not set*.

| Item | Effect |
|---|---|
| **Simulated favorite position** | `Yes` / `No`: *Simulate favorite position*. ESPSomfy-RTS brings the device to the position itself when **My** is asked, for a motor that has none |
| `Set the favorite position` | opens the setup's **My** question, alone: see [The favorite position](options.md#favorite-position) |

### Communication { #communication }

| Setting | Content |
|---|---|
| **Protocol** | `RTS`, `RTW`, `RTV`, `IO-Relay` or `IO_Remote` |
| **Bit** | `56-BIT` or `80-BIT`; absent for a relay |
| **Device ID** | the device's radio address, from 1 to 16777215, unique among devices and groups |
| **Up**, **My**, **Down** | for a relay (`IO-Relay` or `IO_Remote`): the controller's pins that drive it. **My** for `IO_Remote` only, except one-button types. A relay has no radio: its setup has no **Pairing** step |
| **Low-level trigger** | `Yes` / `No`, for a relay: the pin is active when low |

`IO-Relay` and `IO_Remote` have nothing to do with the Somfy io-homecontrol protocol: they are
two ways of driving a motor through relays wired to the controller. See
[Motor control with GPIO](../../hardware/gpio-motor-control.md).

!!! warning "Do not change the ID of a paired device"

    The motor only knows the old address: it will ignore the device until a new
    [pairing](pairing.md).

### Virtual remote { #virtual-remote }

The tile shows the chosen remote, as a thumbnail with its name: *Its look and keys in the
virtual remote.* `Change` opens the **Choose the remote** window: see
[Choosing the remote](../../dashboard/virtual-remote.md#choose). The choice only changes the
drawing, not the frames sent.

### Sensitive area { #sensitive-area }

| Item | Effect |
|---|---|
| **Rolling code** | *Last code sent: n.* *Each command increases it; motors ignore a code older than the last one received. Only use this to take over another controller's code.* Typing a value from 0 to 65535 enables `Set…` |
| `Set…` | asks **Set the device's rolling code?** — *The code will go from old to new. If it is lower than the one the motor knows, it will ignore the device until the counter passes it or until a new pairing.* —, then applies it with `Apply`, outside the save bar |
| `Delete the device…` | *A device that belongs to a group must be removed from it first. Its schedules are deleted with it.* See [Deleting a device](index.md#delete) |

## Schedules { #schedules }

![Device page, Schedules tab](v3/img/equipements-fiche-schedules){ .on-glb }

The tab shows the tiles of the [Schedules](../schedules/index.md) page, limited to the schedules
that target this device. The `Add a schedule` tile comes first, with the number of triggers still
available on the controller (*18 trigger(s) remaining*); it is grayed out when none is left.

A click opens the schedule window, with this device as a fixed target. The page stays open
behind, with its pending changes (see [Schedules](../schedules/index.md#elsewhere)).

!!! note "A blank page"

    The address of a new device's page stays reachable directly: the page then opens under the
    title **Create a device** (*Save basic parameters to create your device*), on a single page:
    **Identity** and **Communication**, with no commands or tabs. The normal path remains the
    [wizard](create.md).

## Related pages { #related }

* [Devices](index.md)
* [Creating a device](create.md)
* [Pairing and direction](pairing.md)
* [Travel time and slats](calibration.md)
* [Options and favorite position](options.md)
* [Virtual remote](../../dashboard/virtual-remote.md)
* [Rooms](../rooms.md)
* [Schedules](../schedules/index.md)
