---
fr_source: d786620cf41f
---

# Creating a device

The **Add a device** wizard creates the device, then sets it up: pairing, direction, travel time,
favorite position. It asks simple questions, one step at a time, and **saves each step as soon as
it is done**: leaving halfway loses nothing.

On the [Home](../index.md) page, it opens with the `Add device` block at the top of the list or
with a room's `Add here` line, which it then picks in advance. It also opens with the **Devices**
tile of the dashboard's [Create and manage](../../dashboard/index.md#create-manage) panel, or from
the [start page](../../start-page.md).

![Add a device wizard, creation page](v3/img/equipements-assistant-creer){ .on-glb }

## The window { #window }

| Area | Content |
|---|---|
| **Column** | on the left on a computer, as a banner on a tablet and a phone: the **Add a device** title, the device's name and type, then the steps: **Create the device**, and under **Commission**, the ones its type needs |
| The column's **⋮ menu** | `Guided mode` (*Step by step*) or `Expert mode` (*Just the commands, no steps*), on creation and pairing. See [Expert mode](#expert-mode) |
| **Footer** | `Go back`, a hint about what is missing, `Skip this step`, `Cancel` (then `Finish later` once the device is created) and the main button |

The list of steps follows the type as soon as it is chosen: a blind with a single motor shows the
slat steps even before creation. A step that is done or skipped reopens with a click in the
column. On a phone, the column only shows the previous step, the current one and the next one,
with a bar for the whole and *Step 2 of 6 · Pairing*.

## Describing the device { #describe }

The first page, **Describe the device**, has three sections. The last two stay grayed out as long
as the type is not complete: the suggested name and what follows depend on it.

### 1. What kind of device? { #type }

A grid of families, each drawn as on the dashboard, then, for some, one or more questions:

| Family | What the wizard asks |
|---|---|
| **Shutter**, **Roller shade**, **Awning** | nothing more |
| **Blind** | **How do its slats tilt?** See below |
| **Curtain** | **Which way does it open?** `To the left`, `From the center`, `To the right` |
| **Garage door** | **How many buttons on its remote?** `3 buttons (up, stop, down)` or `A single button` |
| **Gate** | **How does it open?** `One leaf, on the left`, `Two leaves`, `One leaf, on the right`, then the number of buttons |
| **Switch** | **How many buttons?** `2 buttons (on / off)` or `1 button (toggle)`; **What does it control?** `A light`, `An appliance`, `An opening`, `Something else`, which picks the state words (*Its state will show as “On” or “Off”.*); **How does the contact behave?** |

**For a blind**, there is no default answer: a wrong tilt type would spoil the whole
measurement.

| Answer | Meaning |
|---|---|
| `Single (integrated) motor` | the same motor tilts the slats then moves the device, or the other way round; the wizard will ask in which order |
| `Separate tilt motor` | a second motor tilts the slats; travel and tilt are measured separately |
| `Euro mode` | travel and tilt handled together by the same motor, with no order to detect |
| `Tilt only` | no travel: only the slat tilt is measured |
| `Travel only` | the device does not tilt its slats |

**For a switch**, the contact can stay in its state (`It stays in its state`: *The contact stays
closed until the next command (latching).*) or give a pulse (`It gives a pulse`: *The contact
closes briefly then opens again, like a push button.*), with a **Pulse duration (ms)**, 200 by
default. See [Motor control with GPIO](../../hardware/gpio-motor-control.md) for the wiring.

#### Device types { #types }

The type decides the drawing, the commands offered and the settings on the device's page. Each
type is drawn as on the dashboard, here at mid-travel. Above, it is chosen by family; it is
changed later in the [General](edit.md#general) tab of the page.

| Drawing | Type | What it represents | Banner commands |
| :---: | :--- | :--- | :--- |
| ![Shutter](v3/img/equipements-type-volet){ .on-glb width="120" } | **Shutter** | slatted apron that rolls up into a box | Open, My, Close |
| ![Roller shade](v3/img/equipements-type-store-enrouleur){ .on-glb width="120" } | **Roller shade** | fabric that rolls up on a tube | Open, My, Close |
| ![Blind](v3/img/equipements-type-store-venitien){ .on-glb width="120" } | **Blind** | tilting slats; the only type with tilt | Open, My, Close, and **Slat tilt** except in *Tilt only* |
| ![Awning](v3/img/equipements-type-store-banne){ .on-glb width="120" } | **Awning** | fabric that extends over a terrace | Open, My, Close |
| ![Curtain](v3/img/equipements-type-rideau){ .on-glb width="120" } | **Curtain (left)**, **(center)**, **(right)** | curtain on a rod, depending on the opening side | Open, My, Close |
| ![Garage](v3/img/equipements-type-garage){ .on-glb width="120" } | **Garage (3-button)** | door with separate commands; **My** stops it | Open, My, Close |
| ![Garage](v3/img/equipements-type-garage){ .on-glb width="120" } | **Garage (1-button)** | door with a single button, which chains the movements | Operate |
| ![Gate](v3/img/equipements-type-portail){ .on-glb width="120" } | **Sliding gate (left)**, **Swing gate**, **Sliding gate (right)** | gate with separate commands, depending on how it opens; **My** stops it | Open, My, Close |
| ![1-button gate](v3/img/equipements-type-portail){ .on-glb width="120" } | **Sliding gate (1-button left)**, **Swing gate (1-button)**, **Sliding gate (1-button right)** | gate with a single button | Operate |
| ![Switch (2 buttons)](v3/img/equipements-type-interrupteur-2){ .on-glb width="120" } | **Switch (2 buttons)** | dry contact: one command for on, one for off | Open, Close |
| ![Switch (1 button)](v3/img/equipements-type-interrupteur-1){ .on-glb width="120" } | **Switch (1 button)** | dry contact that toggles at each command | Operate |

A switch is either a radio receiver or a relay wired to the controller: see
[Motor control with GPIO](../../hardware/gpio-motor-control.md).

!!! tip "One-button garage door or gate"

    Even if your remote only has one button, try the 3-button type first: many recent motors
    understand it, and the displayed state is then far more reliable.

### Copying an existing device { #copy }

Under the grid, **Or copy an existing device**: *Type, protocol, direction, travel times and
options are copied; name, room, ID, remotes and My position are not.* Picking a device asks
**Create a copy of "Bay window"?**; `Create` creates the copy right away, under a name taken from
the type (*Shutter 3*), and opens its page. Pairing and the favorite position remain to be done.

### 2. Do you already have a remote for it? { #remote }

![Remote recognized, then the name and the room](v3/img/equipements-assistant-creer-2){ .on-glb }

*Press one of its buttons: the controller recognizes the protocol on its own, and the remote
keeps working.*

| Choice or result | What happens |
|---|---|
| `Yes, listen to my remote` | **Listening…** for 30 seconds: *Briefly press any button on this device’s remote, close to the controller.* |
| **Remote recognized** | *The protocol has been set from it.* The protocol, the frame length, the address and the signal are shown |
| **This remote already controls “Street window”** | *It can control several devices at once. The protocol has still been taken from it.* |
| **No remote heard** | *Check its battery or move closer to the controller, then try again.* `Retry`, or carry on without |
| `No, I don’t have one` | *Fine: the default settings suit most Somfy RTS motors. You will still need an already paired remote to open the motor’s memory when pairing.* |

Once the remote is heard, a box, ticked by default, offers to **link it to this device, so its
presses update the displayed position**: it will be linked from creation (see
[Linked remotes](edit.md#remotes)).

Below, **What does it look like?** — *Optional. The device’s virtual remote will take its look
and keys.* — offers three models that suit the type, then `Other models` (see
[Choosing the remote](../../dashboard/virtual-remote.md#choose)). `Listen for another remote`
starts listening again.

**Advanced options** (*— protocol RTS, 56 bits, ID 123456*): **Protocol** (`RTS`, `RTW`, `RTV`),
**Bit** and **Device ID**, marked *detected* when a remote provided them. *The default values suit
the vast majority of Somfy RTS motors. Only change the ID to reuse the one from a previous
controller.*

### 3. What is it called? { #name }

The **Name** (20 characters at most) is *Suggested from the type: change it freely. It is the
name shown on the dashboard and in Home Assistant.* The **Room** is picked from the list;
`Add room` creates one without leaving the wizard.

*“Create the device” saves it right away: it appears in the list and commissioning starts right
here. You can stop at any time.* `Create the device` stays grayed out as long as the type, an
answer or the name is missing, or while listening.

## Setup { #setup }

![Wizard, Pairing step](v3/img/equipements-assistant-appairage){ .on-glb }

The device is created (*“Shutter 12” has been created. Each next step is saved as you go.*). The
wizard goes through the steps its type needs:

| Step | When | Page |
|---|---|---|
| **Pairing** (of the motor, or of the **receiver** for a switch) | except for a relay (`IO-Relay`, `IO_Remote`), which has no radio | [Pairing](pairing.md) |
| **Direction** (**Slat direction** for a tilt-only blind, **Command test** for a one-button type or a switch) | always | [Direction](pairing.md#direction) |
| **Travel time** | a device that has travel | [Travel time](calibration.md) |
| **Slat tilt** | a blind that tilts its slats | [Slat tilt](calibration.md#slat-tilt) |
| **Slats / travel order** | a blind with a single motor | [Slats / travel order](calibration.md#slats-travel-order) |
| **Options** | always | [Options and favorite position](options.md) |

In the column, each step shows its description (*The motor learns the device*, *For an accurate
position*…), then what it set once done, or *skipped*. `Continue` moves to the next one once the
step is done; `Skip this step` sets it aside.

Each step has its page, which describes it as it shows here as well as when it is reopened on its
own from the [Setup](edit.md#setup) tile of the device's page.

### Resuming later { #resume }

`Finish later` closes the wizard: everything done is already saved. A device whose setup is not
finished can be spotted:

* on the [Home](../index.md) page, by *Setup to finish* and an orange dot on its line, *n to
  finish* on its room, and the `Setup to finish` filter;
* on the [dashboard](../../dashboard/index.md), in the
  [Options](../../dashboard/control-window.md#options) tab of its control window, on the
  **Settings** line (*n steps left*), which reopens the wizard (titled **Setup**) on the
  remaining steps;
* in the [Settings](edit.md#setup) tab of its page, where `Resume with the wizard`
  restarts the wizard and where each step can be redone on its own with a click.

## Expert mode { #expert-mode }

The column's ⋮ menu switches between `Guided mode` and `Expert mode`. The choice is remembered by
the browser and also applies to pairing from the device's page and to
[groups](../groups/create.md#expert-mode).

In expert mode, the creation page loses its help texts and opens the **Advanced options**.
`Create the device` opens the device's page directly, on the **Settings** tab, with the pairing
window on top: `Prog` and `It made another back-and-forth` (*The second back-and-forth is the motor’s
only feedback: this button records it.*). Direction and options are taken as done; the other steps are set from the
device's page.

## Related pages { #related }

* [Devices](index.md)
* [Editing a device](edit.md)
* [Pairing and direction](pairing.md)
* [Travel time and slats](calibration.md)
* [Options and favorite position](options.md)
* [Linked remotes](edit.md#remotes)
* [Rooms](../rooms.md)
