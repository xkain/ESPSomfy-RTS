---
fr_source: 5b2a50f2b865
---

# Rooms

Rooms sort your devices and your groups, on the [Home](index.md) page as on the
[dashboard](../dashboard/index.md). A room only has a name: what it holds is the room chosen on
each device and each group. An item is in only one room at a time.

Sorting by room also allows short names: in the **Kitchen** room, a device can simply be called
*Sink*, names being limited to 20 characters. Rooms are optional.

**30 rooms** at most. At the limit, the `Add room` block is grayed out and the Home page banner
shows *Rooms · full*.

## Without a room { #no-room }

What is sorted into no room still has its place:

| Item | Where it appears on the Home page |
|---|---|
| A group with no room | **Whole house**, at the top: often a whole-house command |
| A device with no room | **Not sorted yet**, at the end |

On the item pages, in a room's window and in the delete confirmation, this absence of a room is
called **No room**.

## A room's window { #window }

![Add a room window, two items ticked](v3/img/pieces-fen-ajouter){ .on-glb }

The same window is used to create and to edit: **Add a room** (*A name is enough. You can put
devices and groups in it right away.*) or **Edit room**. On the Home page, it opens with:

* the `Add room` block, at the top of the list, or the `or create your rooms first` link while
  the page is still empty;
* a room's pencil, `Move items here` in its ⋮ menu, `Move existing items here` in its `Add here`
  line, or a click on the room in the list filtered on rooms (**Rooms** filter, or the **Rooms**
  entry of the sidebar).

On the [dashboard](../dashboard/index.md#create-manage), the **Rooms** tile of the
**Create and manage** panel opens it too.

| Item | Content |
|---|---|
| **Name** | from 1 to 20 characters (*Enter a room name*). On creation, eight suggestions fill it in with one click: Living room, Kitchen, Bedroom, Office, Terrace, Garage, Outdoor, Garden |
| **In this room** | all your devices and groups, to tick: *Tick to put it here. An item is in one room at a time.* Under each name, its type and what will happen: *Here*, *Will come here*, *Will leave Lounge*, *In Kitchen*, *Will leave the room* |
| **Side of the window** | on creation, the number of rooms out of 30; when editing, the content (*4 device(s) · 1 group(s)*), which follows the ticked boxes |

The window's footer sums up the effect before saving: *Give it a name to continue.*,
*2 item(s) will be put here*, *You can put devices here later.*, *1 change(s) to save* or
*No changes*. The main button stays grayed out as long as there is no name, or nothing to save.

| Button | Effect |
|---|---|
| `Create` | creates the room, then puts the ticked items in it |
| `Save` | saves the name and the moved items; an unticked item leaves the room |
| `Delete` | when editing: deletes the room, after confirmation |
| `Cancel` (on creation) or the cross | closes; if there are changes, the interface asks for confirmation |

The order of the rooms, and moving an item from one room to another by drag and drop, are set in
the [Reorder](index.md#reorder) window.

### Creating a room from an item's page { #from-a-page }

The `Add room` button, under the room choice on the page of a [device](devices/edit.md) or a
[group](groups/edit.md), and in the wizards, opens the same window, reduced to the name:
*“…” will join this room as soon as it is created. Its form stays open behind, with its pending
changes.* `Create and choose` creates the room and selects it.

## Deleting a room { #delete }

With `Delete room`, in the room's ⋮ menu on the Home page, or with the `Delete` button of its
window. The confirmation reminds you: *The devices and groups it contains are left without a
room.* Nothing else is deleted. A [scene](scenes/index.md) sorted into this room moves to
**Whole house**.

To delete several rooms at once, the `Delete` block of the room list: see
[Deleting several items](index.md#delete).

## Related pages { #related }

* [Home](index.md)
* [Dashboard](../dashboard/index.md)
* [Home Assistant entities](../../home-assistant/entities.md): the room becomes the area offered
  in Home Assistant
