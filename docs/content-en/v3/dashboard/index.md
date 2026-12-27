---
fr_source: 018a74c8c168
---

# Dashboard

The **dashboard** is the main screen of the interface. It replaces the
[start page](../start-page.md) as soon as an item exists. It shows your groups and your devices as
**cards**: you control them in one move, and clicking a card opens its
[control window](control-window.md).

![Dashboard on a computer, with the rooms column](v3/img/tableau-de-bord-pc){ .on-glb }

## Depending on the screen { #screen }

The page rearranges itself to the width of the screen:

| Screen | Rooms and house | Groups and devices |
|---|---|---|
| **Computer** (over 1000 px) | a **column** on the left: the home's name and the **+** button, the summary, the whole-house keys, the [scenes](#scenes) if they are in the margin, the list of rooms, then `Customize` and `Help on this page` at the bottom | the **Groups**, **Devices** and **Scenes** blocks, one under the other or in columns |
| **Tablet** (768 to 1000 px) | at the top: the home's name, the summary, the **+** button, the pencil (**Customize**) and **?** (help) on one line, the `Open` / `Stop` / `Close` keys under them, then a row of room chips | one **tab** per block, with its number of cards; tapping a tab shows its block at once, you can also swipe from one to the other |
| **Phone** (under 768 px) | the whole-house keys and the summary move into the app's **header**; only the row of chips stays in the page | the same tabs; `Help on this page` at the bottom of the list |

![Dashboard on a tablet](v3/img/tableau-de-bord-tablette){ .on-glb }

On a phone, the header carries the three whole-house keys, the summary of open devices, a **⋯**
menu offering `Add` (the [Create and manage](#create-manage) window) and `Customize`, and the
**Menu** button, which opens the [sidebar](../start-page.md).

![Dashboard on a phone](v3/img/tableau-de-bord-telephone){ .on-glb }

The order of the blocks, which ones show, their layout on a computer (stacked, side by side, in
three columns…) and on mobile (tabs or stacked) are set in
[Customizing the dashboard](customize.md#layout).

## The house and the rooms { #rooms }

### The whole house { #house }

At the top of the column (or of the page on a tablet):

* the **home's name**, *Home* as long as no name is given (it is set in
    [Customize](customize.md#display));
* the **summary**, for example *9/13 open*. It only counts shutters, shades and curtains: a gate,
    a garage door, an awning or a switch are left out;
* the three keys **Open all**, **Stop all** and **Close all**, which control those same devices.
    **Stop all** takes on color during a movement.

The summary and these keys disappear when no device fits.

### The rooms { #room-list }

On a computer, the **Rooms** list (with their count) starts with **Show everything**, then one
line per room: its **name**, its **number of cards** (devices and groups sorted into the room) and
its **state** (*Open*, *Closed*, a percentage for a single device, otherwise *n/m open*). On a
tablet and a phone, rooms are **chips** on a scrolling row, without the state.

Tapping a room **filters** the dashboard: only its cards remain, groups included.
**Show everything** brings all the cards back.

On a computer, the chosen room shows its own keys (open, stop, close) when it holds at least two
shutters, shades or curtains.

On a tablet and a phone, the button at the end of the row (**All rooms**) opens a panel:
**Show everything**, then each room with its summary (*n/m open*, or *n moving*) and its keys, as
soon as it holds a single shutter, shade or curtain. Tapping a name picks the room and closes the
panel.

With no room at all, the column shrinks to the house and the devices follow one another. To
create rooms: [Rooms](../home/rooms.md).

## Create and manage { #create-manage }

The **+** button (on a phone: `Add` in the header's **⋯** menu) opens the **Create and manage**
panel: *Tap a tile to add one, the pencil to open the list.*

![Create and manage panel](v3/img/tableau-de-bord-creer-gerer){ .on-glb }

| Tile | Tapping the tile | The pencil opens |
|---|---|---|
| **Devices** | the [Add a device](../home/devices/create.md) wizard | the [Home](../home/index.md) page, filtered on devices |
| **Groups** | the [Create a group](../home/groups/create.md) wizard | the Home page, filtered on groups |
| **Rooms** | the [Add a room](../home/rooms.md#window) window | the Home page |
| **Scenes** | the page of a [new scene](../home/scenes/create.md) | the [Scenes](../home/scenes/index.md) page |
| **Schedules** | the [Create a schedule](../home/schedules/create.md#schedule-window) window | the [Schedules](../home/schedules/index.md) page |

Each tile shows how many items exist out of the maximum (*16 of 30*). A full tile shows
*No slot left* and no longer creates anything; its pencil still opens the list.

## The scenes { #scenes }

A [scene](../home/scenes/index.md) appears on the dashboard if it has at least one device and its
**Show on the dashboard** option is set to `Yes`. Scenes follow the order set in
[Customize](customize.md#order), or alphabetical order if sorting there is on **A → Z**.

They take two forms:

| Form | Where | Tapping | Running |
|---|---|---|---|
| ![Scene chip](v3/img/tableau-de-bord-scene-pastille){ .on-glb width="110" }<br>**Chip**: the name and a play button | in the left margin on a computer, above the rooms (**Scenes in the margin** setting); everywhere else if scenes are shown as **compact cards** | runs the scene; a **long press** opens its window | with one tap |
| ![Scene card](v3/img/tableau-de-bord-scene-carte){ .on-glb width="260" }<br>**Card**: the name, *3 device(s)* and a large play button | in the **Scenes** block or tab | opens the [scene window](control-window.md#scene) | with the play button only |

![Scenes tab of the dashboard on a phone](v3/img/tableau-de-bord-scenes-telephone){ .on-glb width="390" }

If the scene's **Ask for confirmation** option is set to `Yes`, running it first asks
**Apply “Nap”?**, with its room and its number of devices, and `Apply scene`. While sending,
the button fills up command by command, then ends on a check mark (see
[Running a scene](../home/scenes/index.md#start)).

## Device cards { #device-cards }

A card shows the device's **drawing** at its real position, a **status chip**, the **name**
(which scrolls if it is too long) and its **keys**. Tapping the card outside the keys opens its
[control window](control-window.md).

The chip shows *Open*, *Closed* or a percentage; for a switch, the words chosen on its page
(*On* / *Off*, for example). During a movement, it shows *Opening…* or *Closing…* with the
position. For a blind with slats, it gives the position then the tilt (*60 % | 40 %*). A dot is
added during a movement, and while a gate or a garage door stays open.

The keys depend on the device type:

| Card | Keys |
|---|---|
| ![Shutter card](v3/img/tableau-de-bord-carte-volet){ .on-glb width="200" } | **Shutter**: up, **my**, down. During a movement, **my** becomes a square that stops the device. |
| ![Shutter card, slots open](v3/img/tableau-de-bord-carte-ajours){ .on-glb width="200" } | **Shutter, slots open**: the chip and the drawing show the [slots](../home/devices/calibration.md#slots). To open or close them, tap the card: the button is in the [control window](control-window.md#controls). |
| ![Roller shade card](v3/img/tableau-de-bord-carte-enrouleur){ .on-glb width="200" } | **Roller shade**: the same keys. |
| ![Curtain card](v3/img/tableau-de-bord-carte-rideau){ .on-glb width="200" } | **Curtain** (left, center or right): the same keys. |
| ![Blind card](v3/img/tableau-de-bord-carte-venitien){ .on-glb width="200" } | **Blind**: the same, plus the **⇅** button on the drawing, which switches the card to tilt mode (the arrows then turn the slats). Without this mode, a two-second press on an arrow also turns the slats. |
| ![Awning card](v3/img/tableau-de-bord-carte-banne){ .on-glb width="200" } | **Awning**: retract, **my**, extend. |
| ![Gate card](v3/img/tableau-de-bord-carte-portail){ .on-glb width="200" } | **Gate** and **3-button garage door**: open, **my** (which stops it while moving), close. |
| ![One-button garage door card](v3/img/tableau-de-bord-carte-garage){ .on-glb width="200" } | **One-button device** (1-button garage door, 1-button gate): a single key, **Operate**, which chains the movements. |
| ![Switch card](v3/img/tableau-de-bord-carte-interrupteur){ .on-glb width="200" } | **1-button switch**: a single key, **Operate**. A **two-button switch** has two keys, **On** and **Off**. |

A **compact** card (**Compact cards** setting in [Customize](customize.md#display)) keeps the
keys, but shrinks the drawing to a thumbnail next to the name, the state and a position bar.

![Compact shutter card](v3/img/tableau-de-bord-carte-volet-compact){ .on-glb width="200" }

When the device has a **sun sensor**, a sun button is added on the drawing: it turns sun mode on
or off. A compact card keeps only an indicator, with no action. The sun and wind icons on the chip
show what the sensor detects.

!!! note "Confirm before sending"

    If the **Confirm before sending** option is turned on in the
    [control window](control-window.md#options), each key first asks
    *Send the command to …?*.

## Group cards { #group-cards }

![Group card](v3/img/tableau-de-bord-carte-groupe){ .on-glb width="380" }

A group card shows the **name**, the **summary** of its members (*5/5 open*), the drawings of its
first four members (then *+1*, *+8*… if there are more) and three keys: up, **my**, down. Tapping
the card opens the group's [control window](control-window.md#group), with the list of its
members. A group with a sun sensor has its sun button too. A chain link before
the summary marks a [paired group](../home/groups/index.md#types); a free group has no mark.

With **compact cards** (see [Customize](customize.md#display)), the card fits on one line: the
keys move next to the name, and the drawings are replaced by a bar with one segment per member.

![Compact group card](v3/img/tableau-de-bord-carte-groupe-compact){ .on-glb width="380" }

## Sorting { #sorting }

The **Groups** column carries its number of groups. In the **Devices** column, cards are sorted
**by room**: *No room* first for devices without one, then a heading per room, with its summary.
This sorting is turned off in [Customize](customize.md#display). Groups are never sorted by
room.

The order of the cards is set in [Customize](customize.md#order).

## When something moves { #movement }

* the moving card is underlined (the **movement indicator**, which is turned off in
    [Customize](customize.md#display));
* the header of the **Groups** column shows *n moving*, the number of groups that are moving
    (unless the indicator is off): a click scrolls to the card;
* a **notification** appears at the bottom: the name and the position if only one device moves,
    otherwise the list, and a `View` button that shows the card.

## Hidden cards { #hidden }

A card is removed from the dashboard through the **Show on the dashboard** option of the
[device's page](../home/devices/edit.md#general),
[the group's](../home/groups/edit.md#general) or
[the scene's](../home/scenes/edit.md). It can still be controlled by schedules and home
automation. The dashboard does not point out hidden cards: the [Order](customize.md#order) tab of
Customize marks them with a crossed-out eye.

If all the cards of a selection are hidden, the dashboard says so (*All cards are hidden from the
dashboard.*) and offers `Customize`.

## Related pages { #related }

* [The control window](control-window.md)
* [Customizing the dashboard](customize.md)
* [Virtual remote](virtual-remote.md)
* [Home](../home/index.md)
* [Schedules](../home/schedules/index.md)
* [Scenes](../home/scenes/index.md)
