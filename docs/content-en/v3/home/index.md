---
fr_source: 95ce63a1ac10
---

# Home

The **Home** page shows your devices and your groups in one place, sorted by room if you have
created any. You see what each room holds and what each group controls; you add a device, a group
or a room there; clicking an item opens its page.

![Home page](v3/img/habitation-page){ .on-glb }

## The banner { #banner }

The banner, on the left on a computer and at the top of the page on a tablet and a phone, carries
the **Home** title and the description *Your devices and groups, sorted by room if you created
any. Open an item to set it up.* When a limit is reached, it says so: *Devices · full*,
*Groups · full* or *Rooms · full*.

In the [sidebar](../start-page.md#menu), the **Home** entry carries its three lists,
**Devices**, **Groups** and **Rooms**, each with its count. When these lines are collapsed, the
three counts move under **Home**; hovering an icon names it.

| Limit | Value |
|---|---|
| **Devices** | 30 |
| **Groups** | 14 |
| **Rooms** | 30 |

These limits apply to the whole house, not per room.

## The tools { #tools }

| Tool | Effect |
|---|---|
| **Search** (*Search a room, a group, a device*) | keeps what has the typed text in its name: for a device, also its type, its ID or its room; for a group, also the name of a device it controls or its ID. A room's name keeps the whole room |
| `Reorder` | opens the [reorder](#reorder) window |

## The filters { #filters }

| Filter | Effect |
|---|---|
| `All` | the full tree, by room |
| **Devices**, **Groups**, **Rooms** | three icon buttons, each with its count: a single kind, as a flat list from A to Z. A second click goes back to `All` |
| `Setup to finish` | the devices with a [setup](devices/create.md) step still to do, with their count. Only present if there are any |
| `Empty` | the rooms that hold nothing, with their count. Only present if there are any, and with `All` |
| `Expand all` / `Collapse all` | opens or closes all the rooms of the tree |

In the flat lists, a device shows its room, or *Not sorted yet*; a group, its room or *Whole
house*; a room, what it holds (*4 device(s) · 1 group(s)*), and a click opens its
[window](rooms.md#window).

The kind filter is kept in the page address (`#home/rooms`, `#home/groups`, `#home/devices`, and
`#home` for `All`): a reload keeps it, and closing a page opened from a filtered list brings you
back to it. In the sidebar, the **Home** entry always opens the full view, and its **Devices**,
**Groups** and **Rooms** lines the filtered list. `Setup to finish` and `Empty` are not kept.

## Adding { #add }

At the top of the list, three colored blocks, each in its category's color: `Add device`,
`Add group` and `Add room`. A filtered list keeps only one, the one of its kind, followed by the
red `Delete` block (see [Deleting several items](#delete)). A block is grayed out when its limit
is reached. The blocks disappear during a search and with the `Setup to finish` and `Empty`
filters.

| Block | Opens |
|---|---|
| `Add device` | the [setup wizard](devices/create.md) |
| `Add group` | the [Create a group](groups/create.md) wizard |
| `Add room` | the [room window](rooms.md#window) |

To create straight into a room, see [Adding in the right place](#add-here).

## Deleting several items { #delete }

![Device list in delete mode, two ticked](v3/img/habitation-suppression){ .on-glb }

In a list filtered on **Devices**, **Groups** or **Rooms**, the red `Delete` block, to the right
of the add block, deletes several items at once. On a phone, it shrinks to a bin. It does not
show if the list is empty and, like the add blocks, disappears during a search and with the
`Setup to finish` and `Empty` filters.

A click on this block replaces the arrows of the lines with checkboxes. A click on a line ticks
or unticks it, instead of opening its page. A bar, stuck to the bottom of the list, counts the
ticked items (*n selected*):

| Bar item | Effect |
|---|---|
| `Select all` / `Deselect all` | ticks or unticks all the lines that can be deleted |
| `Cancel` | leaves delete mode; ++esc++, or another filter, leaves it too |
| `Delete (n)` | opens the confirmation; grayed out as long as nothing is ticked |

Some lines stay grayed out, with no usable box, along with their reason:

| List | Grayed-out line | Sentence under the list |
|---|---|---|
| **Devices** | a device paired with a group: *Paired with a group* | *A device paired with a group cannot be deleted. Unpair it from the group first.* |
| **Groups** | a group that has paired devices: *5 device(s) paired* | *A group with a paired device cannot be deleted. Unpair the group's devices first.* |
| **Rooms** | none: a room can always be deleted | — |

The sentence only shows if there are grayed-out lines. To free an item, see
[Removing a device](groups/edit.md#remove).

The confirmation, **Delete 2 device(s)?** (or *group(s)*, *room(s)*), names the first five ticked
items, then *and n more*, reminds you that *This cannot be undone.* and lists what will follow:

| List | Consequences announced, where relevant |
|---|---|
| **Devices** | *2 schedule(s) targeting them will also be deleted.*; *The devices will be removed from 1 scene(s).*; *The devices will be removed from 2 free group(s).*; *2 of 2 are paired with a motor: their address stays in the motor's memory. To free these slots, unpair them first, one by one.* |
| **Groups** | *3 schedule(s) targeting them will also be deleted.* |
| **Rooms** | *4 device(s) will move to “Not sorted yet”.*; *1 group(s) will move to “Whole house”.* |

`Delete` deletes the items one by one, in order. If the controller refuses one, the rest stops
and the error shows: those already deleted stay deleted. The list then updates and leaves delete
mode.

## The tree { #tree }

By default, the page is a tree: one card per room, collapsed.

| Card | Content |
|---|---|
| **Whole house** | at the top, the groups with no room: *3 group(s) · no room of their own*. Often whole-house commands |
| **One per room** | in the order of the dashboard's rooms. Its name, the `Edit room` pencil, and what it holds: *1 group(s) · 4 device(s)*, or *Empty*, and *1 to finish* if setups remain |
| **Not sorted yet** | at the end, the devices with no room: *2 device(s) · to put in a room* |

Collapsed, a card shows at most three overlapping chips, groups first, then *+n* for the rest;
they are hidden on a phone. A click on the header expands the card. A room's ⋮ menu offers
`Move items here`, which opens the [room window](rooms.md#window), and `Delete room`.

Expanded, a card lists its groups, then its devices, in their dashboard order:

| Line | Content |
|---|---|
| **Group** | its name, its [type](groups/index.md#types) in a pill (purple if paired, only outlined if free), then *Controls:* and one chip per controlled device (six at most, then *+n*). An empty group shows *Controls nothing yet:* and `Choose devices`, which opens the [Devices](groups/edit.md#devices) tab of its page |
| **Device** | its name, and *Setup to finish* with an orange dot if a step remains |

A click on a line opens the page of the [device](devices/edit.md) or the [group](groups/edit.md).
When the page is closed, the Home page comes back with the same filter.

A click on a group chip shows the device: its room expands, the page brings it on screen and makes
it blink. If the page had to scroll, a floating chip *Back to “Bay window”* brings you back to the
group for a few seconds.

### Adding in the right place { #add-here }

Each expanded card ends with an add line, which shows the remaining slots:

| Card | Add line |
|---|---|
| **A room** | `Add here`: `Add device` or `Add group`, the wizard opening with this room already chosen, or `Move existing items here` |
| **Whole house** | `Add group` |
| **Not sorted yet** | `Add device` |

The add lines of **Whole house** and **Not sorted yet**, like the choices of the `Add here` menu,
show the remaining slots (*n slot(s)*), or *No slot left*.

A search or a filter expands the matching cards and hides the add lines. If nothing matches:
**No match** — *Clear the search or choose another filter.*

### The empty house { #empty-home }

With no room, no group and no device, the page shows **No device yet** — *Add your first device:
the wizard pairs it, then you control it from the dashboard.* —, the `Add device` button and the
*or create your rooms first* link.

## Reorder { #reorder }

![Reorder window](v3/img/habitation-reorganiser){ .on-glb }

`Reorder` opens a window: *The order of your rooms, groups and devices, and the room of each. The
dashboard follows the same order.*

It is the [Customize the dashboard](../dashboard/customize.md#order) window, reduced to the order
and titled **Reorder**. It shows a row of chips for the **Rooms**, then one block per room with a
row of groups and a row of devices, **Whole house** first for the groups with no room, if there
are any, and **Not sorted yet** last for the devices with no room. *In each room, groups stay
above devices. Tap a pill, or drag it into another room to put it there.*

| Gesture | Effect |
|---|---|
| Dragging a chip within its row | changes its order |
| Dragging it into the row of the same kind of another room | moves it to that room: *“Skylight” is now in “Kitchen”.* An empty row says so: *No group*, *No device*; **Not sorted yet**: *Drop here to take a device out of its room* |
| Dragging it into a row of another kind | refused: *A group goes among the groups of a room.* (and likewise for a room or a device) |
| Tapping a chip | a menu: `First`, `Last`, `Before`, `After`, `Move to` |

*Moving a group does not move the devices it controls.* A device taken out of a room reminds you
if it is still controlled by a group: *It is still controlled by …*

A chip crossed out with an eye is hidden from the dashboard. If the dashboard sorts by name, the
window says so: the order set here will not show there. This choice is changed in
[Customize the dashboard](../dashboard/customize.md).

`Save` writes the room changes, then the three orders; `Cancel` closes without changing anything.

## Related pages { #related }

* [Rooms](rooms.md)
* [Devices](devices/index.md)
* [Groups](groups/index.md)
* [Virtual remote](../dashboard/virtual-remote.md)
* [Schedules](schedules/index.md)
* [Dashboard](../dashboard/index.md)
