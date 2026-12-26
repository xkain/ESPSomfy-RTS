---
fr_source: f74d7972b901
---

# Devices

A device is what the controller drives: a shade, a curtain, a garage door, a gate, a switch. Each
one has **its own radio address**, which its motor must learn: that is
[pairing](pairing.md). **30 devices** at most.

## The list { #list }

![Device list](v3/img/equipements-liste){ .on-glb }

The **Devices** entry of the sidebar opens the [Home](../index.md) page filtered on devices: a
flat list, from A to Z. Each line shows the type's icon, the name and the room, or
*Not sorted yet*. A device whose setup is not finished carries *Setup to finish* and an orange
dot.

The search and the filters of the Home page stay available: `Setup to finish` keeps only the
devices to finish, `All` goes back to the tree by room. See [The filters](../index.md#filters).

A click on a line opens the device's page: see [Editing a device](edit.md).

## Adding a device { #add }

The `Add device` block, at the top of the list, opens the creation wizard. It also opens from a
room's `Add here` line, which picks that room in advance, and from the dashboard or the start
page. See [Creating a device](create.md).

## Deleting a device { #delete }

With `Delete the device…`, in the [Settings](edit.md#sensitive-area) tab of its page. To delete
several at once, the list's `Delete` block: see [Deleting several items](../index.md#delete).

| Case | What happens |
|---|---|
| The device is paired with a group | refused: *Cannot delete this device because it belongs to a group.* First remove it from the [group](../groups/edit.md#remove) |
| Otherwise | **Delete "Roller shade"?** — *This cannot be undone.* —, with *2 schedule(s) targeting it will also be deleted.* if it is the target of schedules, *It will be removed from 1 scene(s).* if it belongs to [scenes](../scenes/index.md), *It will be removed from 2 free group(s).* if it is in [free groups](../groups/index.md#free), and the reminder *If it is paired with a motor, unpair it first: otherwise its address stays in the motor's memory.* `Delete device` deletes it |

!!! tip "Unpair before deleting"

    Deleting the device does not erase ESPSomfy-RTS's address from the motor's memory. To free
    that slot, unpair it first: see [Unpairing](pairing.md#unpair).

## Related pages { #related }

* [Home](../index.md)
* [Creating a device](create.md)
* [Editing a device](edit.md)
* [Pairing and direction](pairing.md)
* [Travel time and slats](calibration.md)
* [Options and favorite position](options.md)
* [Virtual remote](../../dashboard/virtual-remote.md)
* [Groups](../groups/index.md)
* [Rooms](../rooms.md)
* [Schedules](../schedules/index.md)
