---
fr_source: ad8c4876b0fa
---

# Customizing the dashboard

The **Customize the dashboard** window sets *the order of the cards and what they show*. It opens
with `Customize`, at the bottom of the rooms column on a computer, with the pencil at the top of
the page on a tablet, or from the header's **⋯** menu on a phone. It has two tabs, **Order** and
**Display**.

These settings are saved **on the controller**: they apply to every browser that connects to it.

## The left panel { #left-panel }

On the left, a **Preview** sketches the dashboard's layout on a computer: the visible blocks,
their order, their arrangement and the scenes margin. It follows the [Layout](#layout) settings
live, even before saving.

At the bottom, `Cancel` closes without changing anything; `Save` becomes active as soon as a
setting has changed. Closing the window with unsaved changes asks for confirmation.

## Order { #order }

![Customize, Order tab](v3/img/tableau-de-bord-personnaliser-ordre){ .on-glb }

**Sort** picks the order of the cards:

| Choice | Effect |
|---|---|
| **My order** | the order you set here: *Press and hold a badge, then drag it.* |
| **A → Z** | alphabetical order. The badges are then locked; your order is kept for the day you go back to **My order**. |

Below, each item is a **badge**:

* the **Scenes** row sets the order of the scenes on the dashboard; a scene crossed out with an
    eye does not appear there (an option on its page);
* the **Rooms** row sets the order of the rooms in the rooms column (or row);
* then one block per room, with its **groups** and its **devices**. The first block,
    **Whole house**, gathers the groups with no room; the last one, **Not sorted yet**, the
    devices with no room.

*In each room, groups stay above devices.* Dragging a badge into another block **changes its
room** (dropping it into **Not sorted yet** takes it out of its room); a notification confirms it
(*“Street window” is now in “Kitchen”.*), and reminds you if the device is still controlled by a
group. Moving a group does not move the devices it controls.

Tapping a badge opens a small menu: **First**, **Last**, **Before**, **After** (another badge),
and **Move to** another room.

Cards **hidden** from the dashboard have a badge crossed out with an eye, and a note counts them
(*Hidden from the dashboard: 3 device(s) · 1 group(s).*): *To show them again, open their
settings* (the **Show on the dashboard** option on their page).

!!! note "From the Home page"

    The same window opens with `Reorder` on the [Home](../home/index.md#reorder) page, under
    the title `Reorder`: without the Display tab, the **Sort** choice, the **Scenes** row or the
    Preview. If the dashboard is sorted **A → Z**, the badges stay locked there and a note says
    so.

## Display { #display }

![Customize, Display tab](v3/img/tableau-de-bord-personnaliser-affichage){ .on-glb }

The tab has four parts.

### Home { #home }

| Setting | What it does |
|---|---|
| **Home name** | *Replaces “Home” on the dashboard: flat, cottage…* 20 characters at most; left empty, the original name comes back. |

### Cards { #cards }

| Setting | What it does |
|---|---|
| **Compact cards** | *Less detail, so more cards fit.* Three boxes, **Scenes**, **Groups** and **Devices**, to tick separately. A compact group card replaces its members' drawings with a bar with one segment per member; a compact scene becomes a chip. |
| **Movement indicator** | *Highlights the card that is moving.* `Yes` / `No` |
| **Day and night sky** | the sky drawn on the cards follows sunrise and sunset. It needs the geographic position, set in [Preferences › Language & region](../controller/preferences/index.md#region). `Yes` / `No` |

### Layout { #layout }

| Setting | What it does |
|---|---|
| **Blocks and their order** | the **Groups**, **Devices** and **Scenes** blocks, from first to last: *top or left on a computer, first tab on mobile*. You reorder them by dragging; the eye removes a block from the dashboard. |
| **Scenes in the margin** | `Yes`: on a computer, scenes become chips in the left column, above the rooms. `No`: a block like the others. See [The scenes](index.md#scenes) |
| **On a computer** | the layout of the blocks, as thumbnails: **Stacked** or **Side by side** with two blocks; with three, also **1 \| 2**, **2 \| 1** and **Three columns**. In columns, each one scrolls on its own. With a single block, it takes the full width. |
| **On mobile** | phone and tablet in portrait: **Tabs** (one tab per block, in order) or **Stacked** (one under the other) |
| **Devices grouped by room** | `Yes`: a heading per room, with the devices under it. `No`: all the devices one after the other. |

### Header { #header }

| Setting | What it does |
|---|---|
| **Radio activity** | *The Radio box lights up with every signal*; on a phone, it is the bottom of the header that comes alive. `Yes` / `No` |

## Related pages { #related }

* [Dashboard](index.md)
* [Home](../home/index.md)
* [Preferences](../controller/preferences/index.md)
