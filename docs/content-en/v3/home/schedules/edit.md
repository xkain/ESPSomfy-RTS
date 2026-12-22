---
fr_source: e686193a6030
---

# Editing a schedule

A click on a schedule's tile, in the [schedule list](index.md#list) or in a page's **Schedules**
tab (see [Elsewhere in the interface](index.md#elsewhere)), opens it in the same window as
creation: title **Edit schedule** (*Adjust the settings for this schedule.*), `Save` button
instead of `Create`.

![Edit schedule window](v3/img/plannings-modifier){ .on-glb }

## What can be changed { #fields }

Everything set at creation: target, name, days, and the list of triggers. Each field is described
in [The schedule window](create.md#schedule-window), each trigger in
[The trigger window](create.md#trigger).

| Gesture | Effect |
|---|---|
| Click on a trigger | opens **Edit trigger**, with the schedule's name as subtitle |
| A trigger's bin | removes it from the list, without confirmation; it is only deleted from the controller on save |
| `Add a trigger` | adds a trigger, preset to 09:00 |
| `Yes` / `No` switch of the **Triggers** | turns all the triggers on or off at once |

Opened from a page or a control window, the window shows the target without letting you change
it.

To pause or delete the whole schedule, without opening the window, its tile's ⋮ menu offers
`Pause`, `Resume` and `Delete` (see [A schedule's tile](index.md#tile)).

## Saving { #save }

`Save` applies the same checks as at creation (see [Saving](create.md#save)) and only sends the
controller what changed:

| Trigger | What goes out |
|---|---|
| removed from the list | a deletion |
| added | a creation |
| changed, or whose schedule changed name, target or days | a rewrite |
| unchanged | nothing |

If nothing changed, the window closes without sending anything. After a successful save, it
closes on *Saved successfully*.

The 30-trigger limit is counted without the schedule's current triggers: taking one from 2 to 3
triggers needs a single free slot.

### Changing the target or the days { #merge }

A schedule is the set of triggers that share a target and days. Giving a schedule the target and
days of another one merges them: the interface first asks **Merge both schedules?** — *Living
room already has a schedule on these days. Both will become a single one, with 4 triggers.* —
with the `Merge` button. Cancelling leaves the window open, nothing is sent.

## Closing without saving { #close }

`Close` or the cross close the window; if there are changes, **Unsaved changes** offers
`Leave without saving` or `Stay on page`. Nothing has then been sent to the controller.

## Related pages { #related }

* [Schedules](index.md)
* [Creating a schedule](create.md)
