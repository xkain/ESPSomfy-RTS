---
fr_source: 925fafc89373
---

# Groups

A group controls several devices in a single gesture. It has **its own radio address**, which
each of its motors learns on top of its own: that is pairing with the group. **14 groups** at
most; a group can bring all your devices together.

## What a group is { #principle }

A group has **its own radio address**, like one more remote. Each motor of the group learns this
address **on top of** its own and those of its remotes: that is pairing with the group, done
device by device with the Prog button (see [Creating a group](create.md)).

A group command then goes out as **a single frame**, with the group's address, and every motor
that knows it receives it at the same time.

| Command | What the controller sends |
|---|---|
| `Open`, **My**, `Close` (group page, dashboard, virtual remote) | a single frame, with the group's address; the controller then updates the state of each member |
| A position as a percentage (schedule, Home Assistant) | one command **per member**, each with its own address: each device starts from its position and reaches the target on its own |

A device wired to the controller (`IO-Relay`, `IO_Remote`) does not hear the group's frame and
learns no address: it joins the group without pairing. At each group command, the controller
drives it directly: it switches its relays, or presses the keys of the wired remote.

The group's **Reversed commands** setting applies to **the whole group**: it swaps Up and Down in
the group's frame. There is no per-member reverse setting, except for a wired remote
(`IO_Remote`): the controller presses its keys according to its own **Reversed commands**
setting.

The same device can belong to several groups. A device that belongs to a group cannot be
deleted: first remove it from the group.

!!! note "Addresses always unique"

    Each device and each group must have its own ID: otherwise both respond to the same command.
    The interface refuses an ID already in use, naming the device or group that holds it.

## The list { #list }

![Group list](v3/img/groupes-liste){ .on-glb }

The **Groups** entry of the sidebar opens the [Home](../index.md) page filtered on groups: a flat
list, from A to Z. Each line shows the group's name, its room (or **Whole house** if it has
none), then *Controls:* and its members as chips, six at most, followed by *+n* if it has more.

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
| The group still has members | refused: *You cannot delete this group until all devices have been removed from it.* |
| The group is empty | confirmation **Delete "Kitchen"?** — *This cannot be undone.* —, with in addition *2 schedule(s) targeting it will also be deleted.* if it is the target of schedules; the `Delete group` button deletes it and goes back to the list |

Removing the members goes through a real radio command to each motor, so that it forgets the
group's address (see [Removing a device](edit.md#remove)). Deleting the group does not delete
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
