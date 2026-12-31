---
fr_source: e249f872e4a1
---

# Groups

A group controls several devices in a single gesture. It is either **paired**, and all its devices
start at the same time, or **free**, with no pairing, and they start one after the other.
**14 groups** at most; a group can bring all your devices together.

## Paired group or free group { #types }

| | Paired group | Free group |
|---|---|---|
| **Setup** | each radio device has to be paired once with the group, unless the group [uses an existing remote](create.md#existing-remote) | none: ticking the devices is enough |
| **Start** | all together, on a single radio command | one after the other, about half a second apart per radio device |
| **Changing the members** | one Prog procedure per radio device | a checklist, at any time |
| **Devices accepted** | any paired or wired device | the same |
| **On-screen mark** | a chain link | a broken link; no mark on the dashboard |

A free group suits gatherings that change often, or motors that are hard to reach. A paired group
remains the better choice for devices installed side by side, where the delay shows. A free group
can become a paired group: see [Pairing a free group](edit.md#pair-free). The reverse does not
exist.

## The paired group { #principle }

A paired group has **its own radio address**, like one more remote. Each motor of the group learns this
address **on top of** its own and those of its remotes: that is pairing with the group, done
device by device with the Prog button (see [Creating a group](create.md)).

If a remote already controls all these devices, the group can also use **its address**, which the
motors know: there is nothing to pair, but the two share one rolling code. See
[Using an existing remote](create.md#existing-remote).

A group command then goes out as **a single frame**, with the group's address, and every motor
that knows it receives it at the same time.

| Command | What the controller sends |
|---|---|
| `Open`, **My**, `Close` (group page, dashboard, virtual remote) | a single frame, with the group's address; the controller then updates the state of each member |
| **My** when only some of the members are moving | one stop **per moving member**: the group frame would send the others to their My position. A second press within 2 seconds is ignored |
| Opening or closing everything with a position, 0 or 100 % (schedule, MQTT, Home Assistant) | a single frame too, if it has the same effect on all the members; otherwise one command per member |
| Any other position as a percentage | one command **per member**, each with its own address: each device starts from its position and reaches the target on its own |

At 0 or 100 %, the controller goes back to one command per member if the group contains a device
with tilting slats, a wired device, a switch, a one-button garage door or gate, devices with different protocols or
whose **Reversed commands** differs from the group's, or if a wind alert is less than 30 seconds
old.

A device wired to the controller (`IO-Relay`, `IO_Remote`) does not hear the group's frame and
learns no address: it joins the group without pairing. At each group command, the controller
drives it directly: it switches its relays, or presses the keys of the wired remote.

The group's **Reversed commands** setting applies to **the whole group**: it swaps Up and Down in
the group's frame. There is no per-member reverse setting, except for a wired remote
(`IO_Remote`): the controller presses its keys according to its own **Reversed commands**
setting.

The same device can belong to several groups, paired or free. A device paired with a group cannot
be deleted: first remove it from the group.

## The free group { #free }

No motor knows a free group. The controller sends each member **its own command**, with that
device's address and settings (repeats, direction). Nothing has to be redone on the motors when the
list changes.

| Command | Effect |
|---|---|
| `Open`, `Close` | the members start one after the other |
| `Open` then `Close` before the end | the last command wins: the remaining starts of the first one are cancelled |
| **My** while devices are moving or waiting to start | stop: the remaining starts are cancelled, then each moving device is stopped, one after the other |
| **My** when nothing moves | each member goes to its My position; those without one do not move |
| **My** less than 2 seconds after a stop | ignored, so that a double press does not send everything to the My position |

!!! warning "A stop is not instant"

    The devices of a free group stop one after the other, just as they started. To stop a single
    device in an emergency, use its own command or its remote.

Two kinds of devices behave differently:

* a switch (**dry contact**): `Open` turns it on, `Close` turns it off, **My** and the stop do
  nothing to it;
* a **one-button** garage door or gate: the command is only sent if its known state differs from
  the one requested. The controller works this state out from its own commands: a movement
  controlled some other way can make it wrong.

!!! note "Addresses always unique"

    Each device and each group must have its own ID: otherwise both respond to the same command.
    The interface refuses an ID already in use, naming the device or group that holds it. Only
    exception: a group can [use the address of a physical remote](create.md#existing-remote), whose
    devices become its members.

## The list { #list }

![Group list](v3/img/groupes-liste){ .on-glb }

The **Groups** entry of the sidebar opens the [Home](../index.md) page filtered on groups.
They are gathered under two headings, **Paired groups** then **Free groups**, with their count, and
sorted from A to Z; a heading without any group is not shown. Each line shows the group's name, its
room (or **Whole house** if it has none), then *Controls:* and its members as chips, six at most,
followed by *+n* if it has more.

| Click on | Effect |
|---|---|
| the line, or *+n* | opens the group's page: see [Editing a group](edit.md) |
| a member's chip | goes back to the tree by room, expands that device's room and shows it |
| `Choose devices`, on a group that *Controls nothing yet* | opens the group's page on the [Devices](edit.md#devices) tab |

The search and the filters of the Home page stay available; `All` goes back to the tree by room,
where each group sits in its room. See [The filters](../index.md#filters).

## Adding a group { #add }

The `Add group` block, at the top of the list, opens the creation wizard. It also opens from a
room's `Add here` line, which picks that room in advance, and from the dashboard. See
[Creating a group](create.md).

## Deleting a group { #delete }

With `Delete the group…`, in the **Sensitive area** tile of its page. To delete several at once,
the `Delete` block of the group list: see [Deleting several items](../index.md#delete).

| Case | What happens |
|---|---|
| A paired group still has members | refused: *You cannot delete this group until all devices have been removed from it.* |
| The group is free, empty, or uses an existing remote | confirmation **Delete "Kitchen"?** — *This cannot be undone.* —, with in addition *2 schedule(s) targeting it will also be deleted.* if it is the target of schedules; the `Delete group` button deletes it and goes back to the list |

Removing the members of a paired group goes through a real radio command to each motor, so that it
forgets the group's address (see [Removing a device](edit.md#remove)). A group that uses a remote
is deleted directly: the motors keep obeying that remote, which may need a few presses before it
[works again](create.md#rolling-code). Deleting the group does not delete
its devices.

## Related pages { #related }

* [Home](../index.md)
* [Creating a group](create.md)
* [Editing a group](edit.md)
* [Devices](../devices/index.md)
* [Rooms](../rooms.md)
* [Schedules](../schedules/index.md)
* [Dashboard](../../dashboard/index.md): the **Groups** column and each group's card
* [Home Assistant entities](../../../home-assistant/entities.md): a group becomes a device there,
  with its `cover` entity
