---
fr_source: 1fd7a24bb89a
---

# Editing a group

A click on a group, in the [group list](index.md#list) or on the [Home](../index.md) page, opens
its page. There you control the group, change its settings, add devices to it or remove them, and
manage its schedules. It reads as a banner and three tabs: **General**, **Devices** and
**Schedules**.

![Group page, General tab](v3/img/groupes-fiche){ .on-glb }

## The banner { #banner }

The banner is on the left on a computer, at the top of the page on a tablet and a phone (under
1000 px).

| Item | Content |
|---|---|
| **Icon** | the groups icon |
| **Title** | **Group** |
| **Subtitle** | the room and the number of members: *Lounge · 3 device(s)* |
| **Commands** | `Open`, **My**, `Close` and `Remote` |
| **Chips** | the room, the group's type with its link icon, then, for a paired group, the protocol, the frame length and the ID: *RTS · 56 bits · ID 123456* |
| **Help** | on a phone (under 768 px), the **?** button (*Help on this page*) at the top right opens this documentation page |

The commands of a paired group send a single frame; those of a free group, one per device (see
[Paired group or free group](index.md#types)). `Remote` opens the group's
[virtual remote](../../dashboard/virtual-remote.md). The four buttons are grayed out as long as
the group has no member.

The subtitle and the chips follow the fields of the **General** tab while typing, even before
saving. On a tablet and a phone, the chips are hidden.

## Saving { #save }

The fields of the **General** tab do not apply right away. As soon as a field changes, it is
marked and a save bar appears: *2 unsaved changes*, the list of changes
(*Name: Lounge → Living room*), `Cancel`, which puts back the saved values, and `Save`.

Before saving, the interface checks:

| Check | Message |
|---|---|
| **Name** from 1 to 20 characters | *You must provide a device name between 1 and 20 characters.* |
| **Group ID** between 1 and 16777215 | *The remote address must be a number between 1 and 16,777,215. This number must be unique for all devices.* |
| **Group ID** free | *The ID already belongs to the device "Bay window".* or *… to the group "Living room".*, followed by *Each device and group must have its own ID, otherwise both will respond to the same command.* |

A successful save shows *Saved successfully*.

Leaving the page with pending changes asks for confirmation: **Unsaved changes** — *If you leave
now, your changes will be lost.* —, with `Leave without saving` and `Stay on page`.

The **Devices** and **Schedules** tabs do not go through this bar: each pairing, removal or
schedule is saved on its own confirmation.

## General { #general }

| Tile | What it shows or allows |
|---|---|
| **Name and room** | **Name** (20 characters at most) and **Room**. `Add room` creates a room without leaving the page and picks it (see [Rooms](../rooms.md#from-a-page)). Then the **Virtual remote** and **Show on the dashboard** |
| **Behavior** | **Reversed commands**, **Frame repeats**, **LED feedback** |
| **Communication** | **Protocol**, **Bit**, **Group ID** |
| **Sensitive area** | **Rolling code** and deleting the group |

A free group transmits nothing in its own name: its page has no **Behavior**, no **Communication**
and no **Rolling code**. The direction, the repeats and the LED feedback are those of each device.

### Name and room { #name-room }

| Setting | Effect |
|---|---|
| **Virtual remote** | the line shows the chosen remote, as a thumbnail with its name, and opens the **Choose the remote** window: see [Choosing the remote](../../dashboard/virtual-remote.md#choose). Only those that suit every member are offered; the choice only changes the drawing, not the frames sent |
| **Show on the dashboard** | `Yes` / `No`: *No: the card no longer appears on the dashboard, but schedules and connected home automation systems can still control it.* |

### Behavior { #behavior }

| Setting | Effect |
|---|---|
| **Reversed commands** | `Yes` / `No`: *Reverses the direction of the commands*. Up and Down are swapped in the group's frame, for all its members at once |
| **Frame repeats** | from *1 time* to *7 times*: how many times the frame of each group command is sent again in a row, like a button held longer. Raise it if a distant member does not always respond; leave it at *1 time* if the group contains a blind, which would take the long press for a slat tilt |
| **LED feedback** | `Yes` / `No`: *Flash the status LED once per group command*, and not once per member. Only present if a status LED is configured on the controller |

### Communication { #communication }

| Setting | Content |
|---|---|
| **Protocol** | `RTS`, `RTW` or `RTV` |
| **Bit** | `56-BIT` or `80-BIT` |
| **Group ID** | the group's radio address, from 1 to 16777215 |

*The group has its own address: every paired device has learned it. Changing it means pairing
them again.*

### Sensitive area { #sensitive-area }

| Item | Effect |
|---|---|
| **Rolling code** | *Last code sent: n.* *Each command increases it; motors ignore a code older than the last one received. Only use this to take over another controller's code.* A group that [uses a remote](create.md#rolling-code) follows that remote's code on its own. Typing a value from 0 to 65535 enables `Set…` |
| `Set…` | asks **Set the group's rolling code?** — *The code will go from old to new. If it is lower than the one the motors know, they will ignore the group until the counter passes it or until a new pairing.* —, then applies it with `Apply`, outside the save bar |
| `Delete the group…` | *Deleting the group does not delete its devices: they stay controllable one by one. Remove them from the group first.* The last sentence only appears if motors learned the group's address by pairing. See [Deleting a group](index.md#delete) |

## Devices { #devices }

This part describes the tab of a **paired** group; for a free group, see
[The devices of a free group](#free-devices).

*Pairing a device with the group teaches it the group's address: it must be in range, and the
operation goes through its memory (Prog).*

![Group page, Devices tab](v3/img/groupes-fiche-devices){ .on-glb }

The list starts with the `Link a device` tile (*Choose, then pair step by step*). One tile per
member follows:

| Area | Content |
|---|---|
| **Icon** | that of its type |
| **⋮ menu** (**Options**) | `Remove from the group` |
| **Name** | the device's name and its type |
| **Footer** | *paired* and the device's ID |

A click on a member's tile opens that [device](../devices/edit.md)'s page.

The two procedures below open in the same window as the creation wizard, with its steps on the
left on a computer and as a banner on a tablet and a phone. The column's ⋮ menu also offers
**Expert mode** there (see [Creating a group](create.md#expert-mode)). If a member was added or
removed, the page reloads when the window closes.

### Linking a device { #link }

Only the devices not yet in **this** group are offered: a device can belong to several groups. A
radio device that is not paired is grayed out, marked *not paired*. If none is left to choose:
*No devices available to associate with this group.*

The **Link a device** window has three steps. The example adds *Left curtain* to the
*Living room* group.

1. **Device.** **Which device should be paired with this group?** — *Only devices not yet in
    “Living room” are listed.* A click picks the device, then `Continue`.

    ![Step 1: choosing the device to pair](v3/img/groupes-associer-1){ .on-glb }

2. **Memory.** **Open the memory of “Left curtain”**, **Long press on Prog** tile:
    `Open the memory`, then the back-and-forth question, as in the
    [wizard](create.md#pairing). `Continue` stays grayed out as long as the memory is not open
    (*Open the memory to continue*); `Go back` returns to the choice.

    ![Step 2: opening the device's memory](v3/img/groupes-associer-2){ .on-glb }

3. **Pairing.** **Pair “Left curtain” with the group**, **Long press on the group’s Prog** tile:
    hold `Hold to pair`, release at the back-and-forth, then `Yes, it is paired`. The message
    becomes *“Left curtain” responds to the group*.

    ![Step 3: pairing the device with the group](v3/img/groupes-associer-3){ .on-glb }

The device is saved as a member as soon as `Yes, it is paired` is pressed. `Finish` closes the
window (*“Left curtain” added to the group*).

A wired device (`IO-Relay`, `IO_Remote`) does not have these two steps: `Continue`, after picking
it, adds it to the group and closes the window. The same goes for a device that already obeys the
remote [used by the group](create.md#existing-remote): it is at the top of the list, marked *No
pairing needed*.

For such a group, a message warns before any other device is paired: the group uses the remote's
address, so the remote will control that device too. Then link the remote to the device, so that its
displayed position follows the presses.

### Removing a device { #remove }

`Remove from the group`, in a member's ⋮ menu, opens a window with two steps. Removing is not a
simple erasure: the motor must forget the group's address, otherwise it would keep responding to
it.

| Step | What you do there |
|---|---|
| **Memory** | *ESPSomfy-RTS sends a long Prog press with this device's address. Its motor should make a short back-and-forth: it is then ready to forget the group address.* Same buttons and same answers as for pairing |
| **Removal** | **Remove Left curtain from the group**, **Short press on the group’s Prog** tile: *The group sends a short Prog press with its own address: the motor forgets the group and makes another back-and-forth.* A click on `Remove from the group`, then **Did “Left curtain” make another back-and-forth?**: `Yes, it is removed` or `No, try again` |

The device leaves the list of members as soon as `Yes, it is removed` is pressed (*“Left curtain”
no longer responds to the group*). `Finish` closes the window (*“Left curtain” removed from the
group*).

For a wired device, there is no memory to clear: `Remove from the group` only asks
**Remove Terrace lighting from the group**, then removes it.

A member of a group that [uses a remote](create.md#existing-remote) cannot leave on its own: its motor
obeys the remote, and so the group. `Remove from the group` explains it and changes nothing. To take
it out, unpair its motor from the remote, then unlink the remote from the device: it then leaves the
group too. Linking the remote to the device again puts it back.

!!! tip "If the motor no longer responds"

    `I opened the memory another way` lets you open the memory with the device's original remote
    (long press on Prog), then carry on.

### The devices of a free group { #free-devices }

The `Choose devices` tile (*Add or remove, no pairing*) opens a single list, where the members are
already ticked. Tick, untick, then `Save`: no radio command is sent. `Remove from the group`, in a
member's ⋮ menu, removes it right away, without confirmation. A device deleted from the controller
leaves its free groups on its own.

### Pairing a free group { #pair-free }

The `Pair this group` tile (*A single radio command, all start at the same time*) turns a free group
into a paired group, without changing its name, its room or its schedules. It opens the wizard's
[Pairing](create.md#pairing) and [Options](create.md#options) steps.

* The group **stays free, and works, until the last device is paired**: it changes type at that
  moment.
* You can stop along the way. The tile then shows *2/5 paired* and picks up where you left off.
* A device already paired is marked *paired* in the list. Removing it goes through the
  [removal procedure](#remove), so that its motor forgets the group. As long as one remains, the
  group cannot be deleted either.

The tile is grayed out if the members cannot follow the same radio command: *Not possible with a dry
contact or a one-button device*, or *Not possible: different protocols or frame lengths*. A paired
group does not become free again: create a new group.

### Members of different types { #mixed-types }

The page does not warn about a group that mixes device types. The difference shows elsewhere:

* in the window of a [schedule](../schedules/index.md) targeting the group, a note warns that
  members without **My position** will ignore this action (*e.g. garage doors*), and that those
  without tilt will ignore a **Tilt only**;
* a position as a percentage, other than 0 and 100 %, is sent to each member separately, each
  according to its own travel (see [The paired group](index.md#principle)).

## Schedules { #schedules }

The tab shows the tiles of the [Schedules](../schedules/index.md) page, limited to the schedules
that target this group. The `Add a schedule` tile comes first, with the number of triggers still
available on the controller (*18 trigger(s) remaining*); it is grayed out when none is left.

![Group page, Schedules tab](v3/img/groupes-fiche-schedules){ .on-glb }

A click opens the schedule window, with this group as a fixed target. The page stays open behind,
with its pending changes (see [Schedules](../schedules/index.md#elsewhere)).

!!! note "A blank page"

    The address of a new group's page stays reachable directly: the page then opens under the
    title **Create a group** (*Save basic parameters to create your group*), with no commands,
    no tabs and no **Sensitive area**. The normal path remains the [wizard](create.md).

## Related pages { #related }

* [Groups](index.md)
* [Creating a group](create.md)
* [Devices](../devices/index.md)
* [Rooms](../rooms.md)
* [Schedules](../schedules/index.md)
* [Dashboard](../../dashboard/index.md)
* [Home Assistant entities](../../../home-assistant/entities.md)
