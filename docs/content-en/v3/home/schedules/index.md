---
fr_source: 47ddc143e8f5
---

# Schedules

A schedule moves your devices on their own, **on the days and at the time you choose**: open the
bedroom devices at 07:30 on weekdays, close the awning at 21:00 every evening. You have nothing to
do: the controller sends the command itself.

If you have set the controller's
[geographic position](../../controller/preferences/index.md#position), a schedule can also follow
**sunrise or sunset**: the time adjusts every day with the seasons, with an offset if you want one
(close 15 minutes after sunset, for example).

A schedule drives a device, a group or a [scene](../scenes/index.md). This page describes the
schedule list and what the controller does. Creating and editing each have their page:
[Creating a schedule](create.md), [Editing a schedule](edit.md).

![Schedules page](v3/img/plannings-page){ .on-glb }

## Schedule and trigger { #schedule-trigger }

Two words come back all over the page:

| Term | What it is |
|---|---|
| **Trigger** | one firing: a moment (fixed time, sunrise or sunset) and an action (position, tilt or My position). It is the unit the controller runs and counts |
| **Schedule** | all the triggers that target **the same target** on **the same days**. It has an optional name, a target and days; each of its triggers has its moment and its action |

The schedule only exists in the interface: the controller only knows triggers, and the interface
gathers in one tile those that share target and days. A schedule's name, target and days are
therefore copied onto each of its triggers when it is saved.

!!! note "Two schedules that merge"

    If you give a schedule the target and days of another one, the two become one: the interface
    says so before saving (see [Saving](create.md#save)).

**30 triggers** at most, all targets together.

## The banner { #banner }

The banner is on the left on a computer, at the top of the page on a tablet and a phone (under
1000 px).

| Item | Content |
|---|---|
| **Title** | **Schedules** |
| **Description** | *Commands this controller sends on its own, at a set time or at sunrise and sunset.* |
| **Gauge** | the triggers used, for example *12 of 30* and *18 slots left* (*1 slot left* in the singular), with a fill bar, orange when the 30 triggers are taken |
| **Position note** | *Sun-based schedules need a geographic position.*, with the `Geographic position` button |

The gauge counts **triggers**, not tiles: a schedule with three triggers takes three slots.

The position note only appears if today's sunrise and sunset times cannot be calculated, that is
as long as the controller's geographic position is not set. `Geographic position` opens the
**Preferences** page on its **Language & region** tab, where the
[Geographic position](../../controller/preferences/index.md#position) tile is (if a window has
unsaved changes, the interface first asks for confirmation).

As long as the list is empty, the note, the tools and the ⋮ menu are hidden.

What the banner shows depends on the screen:

| Screen | Banner | Tools (search, sort, filter) |
|---|---|---|
| **Computer** | title, description, full gauge, position note | bar above the list; the filter is behind a ⋮ button (`Filter`) at the end of the bar |
| **Tablet** (768 to 999 px) | on one line: icon, title and gauge; description hidden; the position note moves below, full width | as on a computer |
| **Phone** (under 768 px) | icon, gauge reduced to *12 of 30* (without the free slots) and a ⋮ button (`Search and sort`); the position note below | in the panel the banner's ⋮ opens: search, **Sort**, then the filters laid flat |

A dot on the ⋮ signals that a setting hides part of the list: on the banner's ⋮ (phone) when a
search or a filter is active, on the `Filter` ⋮ (computer, tablet) when a filter other than
**All** is chosen.

## Search, sort, filter { #tools }

| Tool | Effect |
|---|---|
| **Search** (*Search for a device, a time…*) | keeps the schedules whose target, name or trigger time contains the text typed |
| **Sort** `A → Z` | groups the tiles under one subheading per target (icon, target name, number of schedules), targets in alphabetical order; under each target, the schedules in the order of their first trigger |
| **Sort** `By time` | a single list, in the order of each schedule's first trigger, with no subheading; each tile shows its target under its title |
| **Filter** **Trigger** | `All`, `Fixed time`, `Sun`, each with its count |

The chosen sort is remembered by the browser. By default, it is `A → Z`.

The "by time" order follows **today's actual time**: a sun trigger sits at today's sunrise or
sunset time, offset included. A sun trigger whose time cannot be calculated (position not set)
goes to the end of the list and shows `--:--`.

The `Sun` filter keeps the schedules that have **at least one** trigger at sunrise or sunset,
`Fixed time` those that have at least one fixed-time trigger: a schedule that mixes both appears
under both filters. A second click on the active filter goes back to `All`.

If the search and the filter leave nothing, the list shows **No match** — *Clear the search or
choose another filter.* — and a `Show all` button that clears both.

## The list { #list }

### Empty list { #empty }

With no schedule at all, the page shows **No schedule yet** — *A schedule sends a command at a set
time or at sunrise and sunset, on the days you choose.* — and the add tile alone.

### The add tile { #add-tile }

Always at the top of the list: `Add a schedule`, with *A time or the sun, an action, days* (this
subtitle is hidden on a phone). It opens the [schedule window](create.md#schedule-window) with a
target to choose.

| Case | What happens |
|---|---|
| The 30 triggers are already used | the tile is grayed out |
| No device, group or scene exists | the window does not open: **No target available** — *A schedule must control a device or a group. Create one before setting up a schedule.* |

### A schedule's tile { #tile }

A click on the tile opens the schedule to [edit it](edit.md).

| Area | Content |
|---|---|
| **Icon** | that of the targeted device's type, the groups icon or the scenes icon |
| **⋮ menu** (**Options**) | `Pause` (or `Resume`) and `Delete` |
| **Title** | the schedule's name, or failing that the time of its first trigger; a **Disabled** badge if none of its triggers is active |
| **Triggers** | one line per trigger, in the order of the day. Beyond two triggers, only the first is shown, followed by *+2 more times* |
| **Days** | the seven initials, from Monday to Sunday; the active days are filled |

Each trigger line shows:

- an action icon (up arrow, down arrow, slots, target, **My**, slats, or the scenes icon);
- the time, today's actual time for a sun trigger;
- the action in words: `Open`, `Close`, `Slots`, a percentage, **My position**, **Tilt only** followed by
  the percentage, or **Apply scene**; completed with *· tilt 30 %* when a tilt is added to the
  position;
- below, the trigger: *Fixed time*, or the sun or moon icon followed by *Sunrise* or *Sunset* and
  the offset in brackets (*(+30m)*, *(-15m)*);
- a **Disabled** badge if this trigger alone is off in a schedule that is otherwise active.

A fully disabled schedule appears faded.

| Menu command | Effect |
|---|---|
| `Pause` | disables all the schedule's triggers, right away, without confirmation and without going through a save |
| `Resume` | enables all its triggers again, the same way |
| `Delete` | asks **Delete this schedule?** (*07:30 · 21:15 – Living room, with all its times.*), then deletes all the schedule's triggers with `Delete schedule`. Cannot be undone |

## Elsewhere in the interface { #elsewhere }

A target's schedules also show up in two other places, from which the same window opens. The
target is then **fixed**: the schedule window shows it without letting you change it.

| Place | What you find there |
|---|---|
| **Schedules** tab of a [device](../devices/index.md)'s, a [group](../groups/index.md)'s or a [scene](../scenes/edit.md#schedules)'s page | the tiles of that target's schedules, preceded by the `Add a schedule` tile with the number of triggers left. The page stays open behind the window, its pending changes are kept |
| **Options** tab of the dashboard's [control window](../../dashboard/control-window.md#options) | a read-only **Schedules** block (time, day initials, action, sun or moon icon; *No schedule yet* if there is none) and a `+ Add` link, which closes the control window and opens the schedule window |

Deleting a device, a group or a scene also deletes the triggers that target it.

## On the controller { #controller }

The controller runs the triggers: neither the browser nor a home automation system needs to be
open.

| Point | Behavior |
|---|---|
| **Check** | about every 30 seconds; a trigger fires once in its scheduled minute, on the ticked days |
| **Time** | the controller needs the exact time, received from the NTP server set in the [Preferences](../../controller/preferences/index.md). As long as it does not have it, no trigger fires |
| **Sunrise and sunset** | recalculated every day from the geographic position, and right away if the position or the time zone change |
| **Without a geographic position** | sun triggers are ignored, without error; likewise on a day of polar night or polar day |
| **Missed trigger** | a trigger whose minute passed while the controller was off or restarting is not caught up |
| **Restart** | the triggers are kept and resume as soon as the time is known |
| **Target deleted** | its triggers are deleted with it |
| **Scene** | the trigger starts the scene like its button, in the transmit queue (see [Scenes](../scenes/index.md#principle)); no resend follows |

**Repeat commands** makes the radio sending more reliable, since the RTS protocol has no feedback
from the motor: the resends are spread over the two minutes after the trigger fires. For a device
targeted by percentage or tilt, each resend only happens if the position **estimated** by the
controller does not match the target yet. For a group targeted the same way,
the resends go out unconditionally.

With `My position`, a resend would stop a motor that is still moving. Each one therefore waits for
the full travel of the device, or of the slowest member of the group, plus 5 seconds: the longer the
travel, the fewer the resends, and none if it is close to two minutes. The
[travel times](../devices/calibration.md) must therefore be right.

!!! note "What schedules do not do"

    No one-off trigger and no date range: a trigger repeats every week, on the ticked days. No
    condition (weather, sensor state, current position): a trigger targets a device, a group or a
    scene, and goes out at the set time whatever happens. To go further, a home automation
    system such as [Home Assistant](../../../home-assistant/index.md) does better.

Schedules are also published over MQTT, where each one can be turned on or off remotely (see
[MQTT topics](../../home-automation/mqtt/topics.md)), and the Home Assistant integration exposes
and manages them (see [Schedules in Home Assistant](../../../home-assistant/schedules.md)). Both
paths see **triggers**, each with its number, and not schedules.

## Related pages { #related }

* [Creating a schedule](create.md)
* [Editing a schedule](edit.md)
* [Dashboard](../../dashboard/index.md)
* [Devices](../devices/index.md)
* [Groups](../groups/index.md)
* [Scenes](../scenes/index.md)
* [Preferences › Geographic position](../../controller/preferences/index.md#position)
* [MQTT topics](../../home-automation/mqtt/topics.md)
* [Schedules in Home Assistant](../../../home-assistant/schedules.md)
