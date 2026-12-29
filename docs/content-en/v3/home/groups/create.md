---
fr_source: 1534f07b7d6e
---

# Creating a group

On the [Home](../index.md) page, the `Add group` block at the top of the list, or a room's
`Add here` line, opens the **Create a group** wizard, already set to that room in the second case.
The **Groups** tile of the dashboard's
[Create and manage](../../dashboard/index.md#create-manage) panel opens it too. It goes from the
group's name to the choice of its devices, then to its [type](index.md#types).

| Type chosen | Steps |
|---|---|
| **Free group** | three: the name, the devices, the type. `Create` finishes |
| **Paired group** | five: the pairing of each device and the options are added. The group is **created when leaving the type step**: pairing needs its address |
| **Same as the remote…** | four: nothing to pair. A fifth asks for a press on the remote if the controller has not heard it since it started. Offered if a remote already controls all the ticked devices: see [Using an existing remote](#existing-remote) |
| All the ticked devices are wired | four: the type is not asked, there is nothing to pair |

If the 14 groups already exist, the wizard does not open: *Maximum group limit reached. Please
delete one before creating a new one.*

## The window { #window }

| Area | Content |
|---|---|
| **Identity column** | the **Create a group** title, the name typed (*New group* while it is empty) and *2 device(s)* |
| **Steps** | **Name and room**, **Devices**, **Type**, **Pairing** (or **Remote**), **Options**, each with its summary: the name (or *To choose*), *2 chosen*, *Paired group*, *1 of 2* paired, *Direction and range* |
| **Footer** | the hint about what is missing to continue, then the step's buttons |

The layout depends on the screen: on a computer, the steps are listed in the left column; on a
tablet, they move into a banner above the content, reduced to their name; on a phone, the window
takes the whole screen and the banner keeps only the current step, for example *Step 4 of 5 ·
Pairing*, and a progress bar.

As long as the group is not created, `Cancel` (or the cross) closes the wizard without creating
anything. Once it is created, this button becomes `Finish later`: the group stays, with the
devices already paired.

## Step 1: name and room { #name }

![Step 1: name and room](v3/img/groupes-etape-1){ .on-glb }

**The group’s name**

| Field | Content |
|---|---|
| **Name** | from 1 to 20 characters (*Enter a name*) |
| **Room** | *No room* by default. `Add room` creates a room without leaving the wizard and picks it (see [Rooms](../rooms.md#from-a-page)). Below: *The group has its own radio address, separate from each device's.* |
| **Advanced options** | collapsed; their title sums up the protocol, frame length and ID offered (*RTS · 56 bits · ID 123456*). Expanded: **Bit** (56 or 80) and **Group ID** |

The protocol and frame length offered are those of the controller's radio; the ID is the first
free one. There is usually nothing to change here.

`Continue` stays grayed out as long as the name is empty (*Give it a name*).

## Step 2: the devices { #devices }

![Step 2: the devices to bring together](v3/img/groupes-etape-2){ .on-glb }

**Which devices should this group control?** — *Tick the devices to control together. You
can add more later.*

Each device is shown with its icon, its name, its type and its room. A click ticks or unticks it.

| Case | What happens |
|---|---|
| A radio device is not paired | it is grayed out, marked *not paired*: it cannot join a group as long as its motor does not know it |
| A wired device (`IO-Relay`, `IO_Remote`) | offered like the others: it has no pairing, and joins the group without a Prog step |
| No device exists | *No device to add: create a device first.*: the wizard cannot go further |
| A garage door or a gate is ticked | its line says so: *This device will open and close with the group* |
| An awning is ticked along with other types | a note under the list: *Close will also extend the awning.* |
| The first device ticked | the group's frame length takes its own (56 or 80 bits) |

`Continue` stays grayed out as long as no device is ticked (*Choose at least one device*).
`Go back` returns to the name.

## Step 3: the type { #type }

![Step 3: the type of group](v3/img/groupes-etape-3){ .on-glb }

**Which type of group?** The step is missing if all the ticked devices are wired.

| Choice | What the card says |
|---|---|
| **Same as the remote “Global”**, one card per suitable remote | *Nothing to pair: the motors already obey this remote. Its 15 devices join the group and start at the same time. Only if you hardly use the remote anymore: each command from the group makes it miss about one press.* See [Using an existing remote](#existing-remote) |
| **Paired group** *(recommended)*, chosen in advance | *More efficient: a single radio command, all start at the same time. Each device has to be paired once.* |
| **Free group** | *More flexible: no pairing, devices can be changed at any time. They start one after the other (about 1 s in all).* This time, from the first start to the last, is worked out from the number of radio devices ticked and the radio setting |

The step's button **creates the group**: `Create` for a free group, which is ready at once and
closes the wizard (*Added successfully*); `Continue` for a paired group, which moves on to pairing.
Before that, the interface checks the ID: an ID outside 1 to 16777215, or already held by a device
or another group, is refused with a message naming its owner. Once the group is created, the
previous steps can no longer be reached.

## Step 4: pairing { #pairing }

![Step 4: pairing, one device after another](v3/img/groupes-etape-4){ .on-glb }

The wired devices ticked are part of the group as soon as it is created: they appear at the top
of the progress, already marked *paired*. The ticked radio devices are then paired **one by
one**. For each, the title is **Pair French window**, topped by *device 2 of 2*, and two tiles
follow each other. A **Progress** tile lists all the devices with their state: *paired*,
*skipped*, *in progress* or *to do*.

Keep the device in sight: the motor's only feedback is a **short back-and-forth**.

### 1. Open the device's memory { #open-memory }

*ESPSomfy-RTS sends a long Prog press with this device's address. Its motor should make a short
back-and-forth: it is then ready to learn the group address.*

| Moment | What is shown |
|---|---|
| Before sending | the `Open the memory` button |
| While sending (a few seconds) | *Opening the memory…* |
| After sending | **Did “French window” make a back-and-forth?** `No` / `Yes` |
| On `No` | *The motor did not receive the press. Check that “French window” is paired and in range, then try again.* `Retry` sends the press again; `I opened the memory another way` moves on, if you opened the memory with the original remote (long press on Prog) |
| On `Yes` | *Memory open* |

### 2. Pair the group { #pair-group }

*Hold the button: the group sends Prog with its own address until the motor makes another
back-and-forth. Release as soon as it moves.*

The `Hold to pair` button stays grayed out as long as the memory is not open. While it is held
(mouse or finger), the group repeats Prog. On release:

**Did “French window” make another back-and-forth?**

| Answer | Effect |
|---|---|
| `Yes, it is paired` | the device is **saved as a member** of the group, right away; the wizard moves to the next one |
| `No, try again` | the `Hold to pair` button comes back |

### Skipping a device { #skip }

`Skip this step` (in the footer on a computer, under the content on a tablet and a phone) sets
the device aside, marked *skipped*: it is not part of the group.

`Continue` stays grayed out as long as each device has not been paired or skipped (*Pair each
device, one by one*).

### Expert mode { #expert-mode }

During pairing, a ⋮ menu in the corner of the column offers **Guided mode** (*Step by step*) or
**Expert mode** (*Just the commands, no steps*). The choice is remembered by the browser; an
**Expert mode** badge reminds you of it.

In expert mode, the current device only has three buttons, with no question:

| Button | Effect |
|---|---|
| `Open the memory` | sends the long Prog press with the device's address (*Prog sent to “French window”*) |
| `Group PROG` | to hold: the group repeats Prog with its own address (*Group PROG sent*) |
| `It made another back-and-forth` | saves the device as a member and moves to the next one |

*The second back-and-forth is the motor’s only feedback: this button adds it to the group.*

!!! note "This is not a device's pairing"

    The back-and-forths look like those of a [device](../devices/index.md)'s pairing, but here
    it is the **group** that sends Prog, with its own address. The motor keeps its individual
    address and its remotes.

## Using an existing remote { #existing-remote }

Did you already have a remote that controls several shutters at once? Their motors know its
address: a group that uses **that same address** controls them all, in a single frame, without any
pairing.

The **Same as the remote…** card appears at the type step when:

* the remote is [linked](../devices/index.md) in ESPSomfy-RTS to **each** ticked radio device, and
  to at least two;
* none of its devices is wired or not paired;
* no other group already uses its address.

**All** the devices linked to the remote join the group, even those you had not ticked: their
motors will respond to its address anyway.

!!! warning "Link the remote to every device it controls"

    ESPSomfy-RTS cannot know what the motors have in memory. A shutter that obeys the remote
    without being linked to it here will move with the group, but its displayed position will not
    follow.

### The press on the remote { #remote-press }

The group has to know the remote's [code](#rolling-code). If the controller has heard the remote since
it started, it already knows it and the wizard goes straight to the options.

Otherwise, it asks for a press: **Press a button on “Global”**. Hold a button
for about one second, near the controller. The devices move, the wizard shows *Rolling code
received: the group can control its devices.*, and `Continue` leads to the options.

`Skip this step` creates the group all the same. The motors may then ignore it until the first
press on the remote heard by the controller, at any time.

### The rolling code { #rolling-code }

Each Somfy RTS frame carries a **rolling code**, a counter that increases with each command. For
each address, the motor remembers the last code received and ignores a frame whose code is not
newer. That is why the group has to start from the remote's counter.

Here, the remote and the group have the same address: to the motors, they are **a single
transmitter**, with a single counter. But each keeps its own on its side.

| What you do | Effect |
|---|---|
| A press on the remote, heard by the controller | the group takes its code if it is newer: it keeps working, with nothing to do |
| A press on the remote, **out of range** of the controller | the group falls behind: its commands may be ignored, until its counter passes the remote's or the controller hears another press |
| A command from the group | the remote falls behind: it does not listen, and cannot catch up with the group. After 10 commands from the group, about its next 10 presses have no effect, and the displayed position does not move either |

A remote that is “behind” is neither damaged nor unpaired: a few more presses and it works again.
The shutters' other remotes, and their individual commands in ESPSomfy-RTS, have their own address
and are not affected.

!!! tip "Still using the remote every day?"

    Choose a **paired group** instead, which has its own address and its own counter, or a **free
    group**, with no pairing. The remote and the group then never get in each other's way.

The group's code is shown in the [Sensitive area](edit.md#sensitive-area) tile of its page, and the
remote's in the **Code** column of the [radio log](../../controller/radio/index.md).

## Step 5: the options { #options }

![Step 5: the group's options](v3/img/groupes-etape-5){ .on-glb }

The title states the result: **“Kitchen” is ready** — *All devices respond to the group.* —, or
**“Kitchen” has been created** if devices were skipped: *Devices not paired with the group are
not part of it: pair them later with “Link a Device” on the group's form.*

| Tile | Choice |
|---|---|
| **Command direction** | `Normal` or `Reversed`. *Only reverse it if every device in the group goes the wrong way when the group goes up.* |
| **Radio range** | `Normal` (*1 time*) or `Boosted`: *“Boosted” stretches each transmission (3 repeats), for a group with a distant device. Avoid it if the group contains a device with tilting slats.* **Choose the number of repeats** (collapsed) offers 1 to 7 times. *If unsure, leave it on “Normal”: you can raise it later from its form if a device does not always respond.* |
| **LED feedback** | `Yes` / `No`: blink the controller's LED on each group command. Only present if a status LED is configured |
| **Virtual remote of the group** | *Optional. Only remotes that suit every device of the group are offered.* Three models, then `Other models` (see [Choosing the remote](../../dashboard/virtual-remote.md#choose)). The choice only changes the drawing, not the frames sent |

`Finish` saves these options (*Added successfully*) and closes the wizard. The new group appears
in the list.

Closing the wizard at this step, with `Finish later` or the cross, keeps the group and its
members but **does not save** the options chosen: the group keeps its original settings, which
can be changed on its [page](edit.md#general).

## After creation { #after }

* Adding a device that was forgotten or skipped: `Link a device`, in the
  [Devices](edit.md#devices) tab of the group's page.
* Controlling the group: its page, or the group's card on the
  [dashboard](../../dashboard/index.md).
* Scheduling the group: [Schedules](../schedules/index.md).

## Related pages { #related }

* [Groups](index.md)
* [Editing a group](edit.md)
* [Devices](../devices/index.md)
* [Rooms](../rooms.md)
