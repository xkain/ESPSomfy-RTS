---
fr_source: 8f608d3b5734
---

# Creating a scene

The `New scene` tile, at the top of the [scene list](index.md#tiles), or the **Scenes** tile of
the dashboard's [Create and manage](../../dashboard/index.md#create-manage) panel, opens the page
of an empty scene. There is no wizard: you pick a name, add the devices, set the position of
each one, then save.

![Creating a scene](v3/img/scenes-creer){ .on-glb }

## A single page { #page }

On creation, the page has no tabs: everything fits on one page, from top to bottom **Name and
room**, **Behavior**, **What the scene does** and **Good to know**. The **Schedules** tab only
exists once the scene is saved.

| Banner item | Content |
|---|---|
| **Icon** | the scenes icon |
| **Title** | **New scene** |
| **Subtitle** | *Pick the devices, then the position of each one.* |
| `Apply scene` | grayed out: the scene is not saved yet |
| **Chip** | the chosen room, or **Whole house**. Hidden on a tablet and a phone |

The **Name and room** and **Behavior** tiles are those of a saved scene's
[General](edit.md#general) tab; **What the scene does** and **Good to know**, those of its
[Devices](edit.md#devices) tab. A new scene is shown on the dashboard, without confirmation.

## Adding devices { #add }

![Add devices panel](v3/img/scenes-ajouter){ .on-glb }

`Add devices`, under the list, opens the panel of the same name: *They join the scene at their
current position, to adjust afterwards.*

It lists all the devices, sorted by room, **No room** last; a room with no device does not
appear. Each device shows its icon, its name and its current state (*Open*, *Closed*, *40 %*).
Those already in the scene are ticked and grayed out, marked *Already in the scene*.

| Button | Effect |
|---|---|
| `Add` | grayed out as long as nothing is ticked; becomes `Add (2)` with two devices ticked, and puts them at the end of the list, each at its current position |
| `Cancel` or the cross | closes without adding anything |

Each line of the list is then set: see [The device list](edit.md#devices). The lines are sent in
the order of the list.

## Saving { #save }

As soon as a setting changes, the save bar appears, with `Cancel` and `Save`. The name must have
1 to 20 characters, otherwise: *You must provide a device name between 1 and 20 characters.*

`Save` creates the scene (*Added successfully*) and reopens its page, this time with its three
tabs: see [Editing a scene](edit.md). Leaving the page with pending changes asks for
confirmation; nothing is created then.

## Related pages { #related }

* [Scenes](index.md)
* [Editing a scene](edit.md)
* [Dashboard](../../dashboard/index.md#scenes)
