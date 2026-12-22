---
fr_source: c7b66410d4e2
---

# Groups

A group controls several devices **in a single radio transmission**, on an address of its own. It
is not a loop that sends the order to each one in turn: the motors receive the same frame at the
same moment and start together.

---

<img class="on-glb" width="100%" src="../img/groupes-groups-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/groupes-groups-1-sombre.webp#only-dark" />

## 1. What a group does, and what it does not { #what-a-group-does }

A group has its own **remote address**, exactly like a physical remote. Each member motor stores
this address in its memory; afterwards, a single frame reaches them all.

| | |
| --- | --- |
| **Number of groups** | 14 at most |
| **Devices per group** | 30, that is all your devices |
| **Commands available** | **Up**, **My**, **Down** |
| **Position as a percentage** | no |

!!! note "Note"

    **Why no percentage?** Reaching an intermediate position means timing the motor's travel, then
    stopping it. The motors of a group have neither the same travel nor the same speed: a common
    stop would leave them at different heights. The group therefore sticks to the three orders that
    depend on no timing.

After the transmission, the controller updates the position of **each member** in its internal
tracking, without transmitting anything more. This is what makes the cards of the devices
concerned move on the [Dashboard](../dashboard.md) although a single frame went out.

!!! tip "Tip"

    The radio saving is no detail. Ten devices commanded one by one means ten frames and their
    repeats on the same frequency, with the risk that some collide. A group means one frame.

## 2. Creating a group { #create-group }

1. **Access**: `Somfy` > `Groups`.
2. **Adding**: `ADD GROUP` opens a blank panel. Give the group a name, then `CREATE`.

Once the group is created, `CREATE` becomes `SAVE` for your later changes. The `CLOSE` button,
next to it, goes back to the list **without saving anything**.

### What only appears after creation { #after-creation }

!!! important "Important"

    **As long as the group is not created, two things do not show at all** — neither grayed out nor
    inactive: **missing from the page**.

    * the preview area and its three buttons **Up**, **My** and **Down**;
    * the `LINK A DEVICE` button.
    <img class="on-glb" width="880" src="../img/groupes-groups-2-clair.webp#only-light" /><img class="on-glb" width="880" src="../img/groupes-groups-2-sombre.webp#only-dark" />

    They appear at the first save. Before it, the group has neither address nor member: there is
    nothing to command and nothing to link to.

Since a group without members is of no use, `LINK A DEVICE` starts **pulsing** gently as soon as
it appears: the interface is pointing you to the only step left. The glow goes out at the first
device linked.

## 3. The settings { #settings }

### Identification { #identification }

* **Name** — up to 20 characters, any printable character.
* **Room** — puts the group in a room, **Home** by default. This is what feeds the
    [Dashboard](../dashboard.md) filter — see [Rooms](rooms.md).

### Radio { #radio }

* **Protocol** — **RTS** (standard), **RTW** (ASA Motors brand in Europe) or **RTV** (a variant
    tuned to 433.92 MHz).
* **Bits** — **56-bit** or **80-bit**. Motors with a tilt wheel often use 80-bit.
* **Remote ID** — the group's own 24-bit address, the one the motors will remember.

!!! note "Note"

    **Protocol** and **Bits** take by default what you chose in
    [Configuring the radio](../radio/configure.md). If you set RTW and 80-bit there, a new group
    arrives as RTW 80-bit.

!!! warning "Warning"

    **The group's address must never change after the first link.** It is the one each motor's
    memory has kept: changing it amounts to losing the link with all members at once. It must also
    be **unique** — among your groups, your devices and the physical remotes in range.

### Behavior { #behavior }

* **Command** (reverse) — if the group goes down when you ask it to go up.
* **Frame repeats** — from **No Repeat** to **7 times**, one repeat by default.

!!! tip "Tip"

    **Reversing the commands is a sticking plaster.** If a motor goes down when told to go up, it is
    its own direction that needs correcting, on the motor. The box exists for the cases where that
    is not possible.

!!! important "Important"

    **Only raise the repeats if you need to** — typically a battery motor, slow to wake up. While it
    transmits, the controller does not listen: each useless repeat is listening time lost.

    A repeat extends the same frame, like a button held down: on a blind or external venetian
    blind, more than one repeat can turn the travel into a small slat-tilting step.

### The preview area { #preview-area }

<img class="on-glb" width="445" src="../img/groupes-groups-3-clair.webp#only-light" /><img class="on-glb" width="445" src="../img/groupes-groups-3-sombre.webp#only-dark" />

Three buttons to try the group without leaving the configuration page, which saves going back and
forth with the dashboard.

They stay **grayed out** as long as no device is linked: without a member, the frame would move
nothing.

## 4. Linking a device { #link-device }

The group's address has to go into each motor's memory. It is a radio operation, to be done again
for each member.

!!! important "Important"

    **The jog is your only indicator.** The motor sends back no confirmation: the only proof that a
    step succeeded is the brief back-and-forth movement, the "jog".

### The procedure step by step { #procedure }

1. **Start the wizard** with `LINK A DEVICE`.

    <img class="on-glb" width="729" src="../img/groupes-groups-4-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/groupes-groups-4-sombre.webp#only-dark" />

2. **Choose the device**, then `NEXT`.

    <img class="on-glb" width="729" src="../img/groupes-groups-5-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/groupes-groups-5-sombre.webp#only-dark" />

3. **Open the motor's memory**: on this device's individual remote, hold the `PROG` button on the
    back until the motor jogs.

    <img class="on-glb" width="729" src="../img/groupes-groups-6-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/groupes-groups-6-sombre.webp#only-dark" />

4. **Confirm** that the movement really happened.

    <img class="on-glb" width="729" src="../img/groupes-groups-7-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/groupes-groups-7-sombre.webp#only-dark" />

5. **Confirm** with `PAIR TO GROUP`. The motor makes a second jog: it has just saved the address.

    <img class="on-glb" width="768" src="../img/groupes-groups-8-clair.webp#only-light" /><img class="on-glb" width="768" src="../img/groupes-groups-8-sombre.webp#only-dark" />

6. **Confirm** that it did make the second jog, and the wizard closes.

!!! note "Note"

    **If the motor does not move, do not confirm.** Answer `NO` to the confirmation request: the
    wizard stays where it is, and you can open the motor's memory again and retry. Its programming
    mode had simply closed too quickly. Range is almost never the cause: when transmitting, the
    controller reaches much further than a Somfy remote.


The device appears in the list of members, and the preview buttons become active.

<img class="on-glb" width="800" src="../img/groupes-groups-9-clair.webp#only-light" /><img class="on-glb" width="800" src="../img/groupes-groups-9-sombre.webp#only-dark" />

### Expert mode { #expert-mode }

An **Expert Mode** switch at the top of the wizard removes the intermediate steps and gathers
everything on a single page: the device selection list, `OPEN MEMORY`, `PAIR TO GROUP` and
`CANCEL`. The step titles, the explanation boxes and the `NEXT` and `GO BACK` buttons disappear.
Useful when you go through several members in a row and already know how the jog works.

The removal wizard has the same switch; it only leaves `OPEN MEMORY` and `UNPAIR FROM GROUP`.

<img class="on-glb" width="600" src="../img/groupes-groups-10-clair.webp#only-light" /><img class="on-glb" width="600" src="../img/groupes-groups-10-sombre.webp#only-dark" />

!!! note "Note"

    It is the **same setting** as in a device's pairing wizard: turning it on on one side turns it
    on on the other. It applies to the current browsing session, and the interface goes back to
    guided mode when the page is reloaded.

!!! danger "Caution"

    **Expert mode only shortens the explanations, not the procedure.** The order stays the same —
    open the motor's memory, wait for the jog, then pair — and nothing is automated. Without the
    steps to hold you back, it is easier to confirm a pairing that did not happen.

## 5. Removing a device { #remove-device }

The **red cross** next to a member, in the list of linked devices. The wizard goes through the same
radio procedure the other way, and is confirmed with `UNPAIR FROM GROUP`.

!!! important "Important"

    **This removal is not just a setting.** The group's address is written in the motor's memory,
    not in the controller: without this procedure, the motor would keep answering the group's
    commands even after disappearing from the list. So do not delete a group before removing its
    members — otherwise you will have to recreate a group with the same address to detach them.

---

## Next step { #next-step }

* [Devices](devices.md) — creating a device and pairing it to its motor.
* [Dashboard](../dashboard.md) — the group card, and the room filter.
* [Rooms](rooms.md) — sorting groups and devices.
