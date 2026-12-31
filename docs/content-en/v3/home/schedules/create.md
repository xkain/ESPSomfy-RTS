---
fr_source: f0d722e3e63c
---

# Creating a schedule

A schedule is created in a window, from the `Add a schedule` tile of the
[schedule list](index.md#list) or of a page's **Schedules** tab (see
[Elsewhere in the interface](index.md#elsewhere)). Each trigger is set in a second window, on top
of the first.

## Step by step { #step-by-step }

The example below opens the living room at 7:30 and closes it a quarter of an hour before sunset,
every day.

1. **Open the window.** Click `Add a schedule`, at the top of the list. The **Create a schedule**
    window opens with no trigger and no day ticked.

    ![Step 1: the Create a schedule window, empty](v3/img/plannings-etape-1){ .on-glb }

2. **Choose the target, the name and the days.** Here, the **Living room** group, the name
    *Living room* and `Every day`. The side of the window shows the chosen target.

    ![Step 2: target, name and days filled in](v3/img/plannings-etape-2){ .on-glb }

3. **Add the triggers.** `Add a trigger` opens the **New trigger** window. For the evening:
    **Reference time** `At sunset`, **Offset** at `Yes` and `-15` minutes (the sentence below
    gives the resulting time today), position `Close`, then `Confirm`. Do it again for the
    morning: `Fixed time` at 07:30 and `Open`.

    ![Step 3: a trigger at sunset, 15 minutes before](v3/img/plannings-etape-3){ .on-glb }

4. **Create.** The two triggers appear in the order of the day, and the window's footer shows the
    triggers that will remain available. `Create` sends the schedule to the controller: nothing
    goes out before this click.

    ![Step 4: two triggers, ready to be created](v3/img/plannings-etape-4){ .on-glb }

The new schedule appears in the list right away. The detail of each field follows; the same
window is used to [edit a schedule](edit.md).

## The schedule window { #schedule-window }

Title **Create a schedule** (*Set up one or more time-based triggers for a device or a group.*)
or **Edit schedule** (*Adjust the settings for this schedule.*). The side of the window shows
the **Target**, updated when it changes, and carries a **Disabled** badge when no trigger is
active.

| Field | Content |
|---|---|
| **Target** | drop-down list in sections, **Devices**, **Groups** and, if there are any, **Scenes**. A new schedule offers the first device first. Opened from a page or a control window, the target is shown without being changeable |
| **Name** | optional, 20 characters at most (*Enter a schedule name*). Without a name, the tile takes the time of the first trigger |
| **Repeat on** | seven buttons, one per day, from Monday to Sunday, and the `Every day` link, which ticks all seven, or unticks them if they all were |
| **Triggers** | the list of triggers, with on the right of the title a `Yes` / `No` switch that turns all the triggers on or off at once (grayed out as long as there is none); then the `Add a trigger` button |

A new schedule starts **with no trigger** and **no day** ticked.

Each trigger in the list, in the order of the day, shows its time, an action icon, the action in
words (with **Disabled** if it is off) and a sentence: *Will open at 08:00*, *Will close at
21:15*, *Will open the slots at 22:30*, *Will move to 40 % at 12:00*, *Will move to My position at 07:00*, *Will tilt slats to
30 % at 13:30*, *Will apply the scene at 07:30*; for a sun trigger, followed by *· Sunrise* or
*· Sunset* and the offset.

| Gesture | Effect |
|---|---|
| Click on a trigger | opens the [trigger window](#trigger) |
| A trigger's bin | removes it from the list, without confirmation |
| `Add a trigger` | opens the trigger window, blank |
| `Close` or the cross | closes the window; if there are changes, **Unsaved changes** offers `Leave without saving` or `Stay on page` |
| `Create` / `Save` | sends the schedule to the controller |

The window's footer shows the number of triggers still available on the controller (*18
trigger(s) remaining*) once the schedule is saved; it follows the triggers added or removed.

!!! note "Nothing goes out before saving"

    Adding, setting or removing a trigger only changes the window. The controller is only touched
    on the `Create` or `Save` click; only the changed triggers are then rewritten.

### Saving { #save }

Saving is refused, with a message, in these cases:

| Message | Cause |
|---|---|
| *Add at least one trigger to this schedule.* | the trigger list is empty |
| *Select at least one day of the week.* | no day ticked |
| *Select a valid device or group.* | no target chosen |
| *Two triggers are set to the same moment (08:00). Change one of them before saving.* | two triggers have the same fixed time, or the same sun reference with the same offset |
| *Maximum number of triggers reached. Delete one before adding a new one.* | saving would bring the total over 30 triggers |

If the chosen target and days already belong to another schedule, the interface asks **Merge both
schedules?** — *Living room already has a schedule on these days. Both will become a single one,
with 2 triggers.* — with the `Merge` button. Cancelling leaves the window open, nothing is sent.

After a successful save, the window closes on *Added successfully* or *Saved successfully*. If
the controller refuses a step along the way, some triggers may already be saved: the list is
reloaded to show the real state before the error is shown.

## The trigger window { #trigger }

It opens on top of the schedule window: **New trigger** or **Edit trigger**, with the schedule's
name as subtitle. A new trigger is preset to **09:00**, fixed time, `Open`, no repeat, active.

### Trigger time { #trigger-time }

| Setting | Content |
|---|---|
| **Reference time** | `Fixed time`, `At sunrise` or `At sunset`. Without a geographic position, the last two carry the mention *(not configured)* |
| **Fixed time** | the time, for the **Fixed time** reference only |
| **Offset** | for sunrise or sunset: `Yes` / `No`. On `Yes`, a slider and a field in minutes, from −720 to +720 (twelve hours before or after) |

For a sun reference, the window shows today's time (*Today's sunrise: 07:42*) then, under the
offset, the resulting sentence, updated live:

| Offset | Sentence |
|---|---|
| zero | *Will trigger exactly at sunset, at 18:05.* |
| positive | *Will trigger 20 minute(s) after sunset, at 18:25.* |
| negative | *Will trigger 20 minute(s) before sunset, at 17:45.* |

Without a geographic position, these lines are replaced by the warning *Geographic position not
configured. Set it in Preferences › Language & region to use sunrise/sunset.* The trigger can still be
saved, but it will not fire (see [On the controller](index.md#controller)). At latitudes where
the sun does not rise or set that day, the window says so: *The sun does not rise or set today at
this latitude (polar day/night).*

### Position { #position }

Six choices at most, only one active at a time:

| Choice | Action sent | Offered |
|---|---|---|
| `Open` | position 0 % | except cases below |
| `Close` | position 100 % | except cases below |
| `Slots` | position 99 %: the bottom has landed, the small holes between the slats stay open | if the target handles [slots](../devices/calibration.md#slots); for a group, as soon as one member handles them |
| `Custom` | the **Target position**, from 0 to 100 % with the slider | except cases below |
| `Tilt only` | the **Target tilt position** only, height unchanged | if the target handles tilt |
| `My position` | the **My** command: the motor goes to its favorite position, as stored at the moment of the trigger. A single device already moving is brought to the favorite position the controller knows; if it knows none, it stops | if the target's type has a favorite position |

![Trigger window, Slots choice](v3/img/plannings-horaire-ajours){ .on-glb }

On a slatted target, the **Target tilt position** slider is also added to `Open`, `Close` and
`Custom`: position and tilt are targeted together. It disappears with `My position`, which
handles its own tilt.

The choices adapt to the target:

| Target | Choices offered |
|---|---|
| Device without tilt | `Open`, `Close`, `Custom`, `My position` |
| Shutter whose slat packing is measured | the same, plus `Slots` |
| Slatted device | those of a device without tilt, plus `Tilt only` |
| Device whose tilt type is **Tilt only** | `Tilt only` and `My position` |
| **Garage (1-button)**, 1-button gate | `Open`, `Close`, `Custom` (no favorite position) |
| **Switch (1 button)** | a single choice, `Operate` |
| **Switch (2 buttons)** | `Off` and `On` |
| Group | `Open`, `Close`, `Custom`, `My position`; `Slots` if at least one member handles slots; `Tilt only` if at least one member handles tilt |

For a group, a warning can appear under the choices:

- with `Slots`, if a member does not handle them: *Devices in this group without slots will stop
  at 99 %, almost closed.*
- with `My position`, if a member has no favorite position: *Devices in this group that don't
  support the My position (e.g. garage doors) will ignore this command.*
- with `Tilt only`, if a member does not handle tilt: *Devices in this group that don't have tilt
  will ignore this command; their height stays unchanged.*

For a [paired group](../groups/index.md#principle), `Open`, `Close` and `My position` go out as a
single command, except for some devices; a `Custom` position is sent to each member, which reaches
the target on its own. For a [free group](../groups/index.md#free), each member always receives its
own command. With `My position`, those moving at that time finish their travel.

### A scene as target { #scene }

![Trigger window of a schedule that targets a scene](v3/img/plannings-horaire-scene){ .on-glb }

When the target is a scene, the **Position** section and **Repeat commands** disappear: *Each
device goes to the position set in the scene. Command repeats do not apply to a scene.* The
trigger therefore only has a moment, and the **Trigger** switch. The action shows as
**Apply scene**.

To change what the trigger does, edit the scene itself: the trigger always starts its version
saved at the moment it fires.

### Options { #options }

| Setting | Content |
|---|---|
| **Repeat commands** | `No repeat`, or from `1 time` to `10 times`: reliability resends after the trigger fires (see [On the controller](index.md#controller)). Absent for a **Switch (1 button)**: each resend would toggle it again |
| **Trigger** | `Yes` / `No` — *When off, the trigger stays in the schedule but never fires.* |

`Confirm` carries the trigger over to the schedule window (nothing is sent to the controller
yet); it is refused if another trigger of the schedule has the same moment (*Two triggers are set
to the same moment…*). `Cancel` closes without carrying anything over, after confirmation if
there were changes.

## Related pages { #related }

* [Schedules](index.md)
* [Editing a schedule](edit.md)
* [Scenes](../scenes/index.md)
* [Preferences › Geographic position](../../controller/preferences/index.md#position)
