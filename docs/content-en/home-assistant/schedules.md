---
fr_source: eed9d778480b
---

# Schedules

The schedules are the controller's: it is **the controller** that runs them, at the set time or at
sunrise and sunset, even if Home Assistant is stopped. The integration shows them, lets you enable
or disable them, and create, edit or delete them.

!!! note "v3 firmware only"

    Schedules come with the v3 firmware. On a v2 firmware, the integration creates no schedule
    entity and the panel's **Schedules** tab shows *"This device has no schedules: they come with
    firmware v3."*

## A schedule's entities { #entities }

Each schedule gives up to three entities, attached to the **Home Assistant device of its target**
(the device or group it drives). A schedule that runs a scene is the exception: its entities are on
the ESPSomfy-RTS controller.

| Entity | Name | Category | Content |
| :--- | :--- | :--- | :--- |
| `switch` | **{name} ({time})** | configuration | on when the schedule is active; turning it off disables it on the controller |
| `sensor` | **{name} ({time}) next run** | diagnostic | date and time of the next run; **Unknown** for a disabled schedule |
| `sensor` | **{name} ({time}) last run** | diagnostic | date and time of the last run |

**{name}** is the schedule's name (its number if it has none), **{time}** its fixed time, or
**Sunrise** / **Sunset**. Two schedules with the same name on the same target are thus told apart
by their time.

![A schedule's entities on the device's page](home-assistant/img/ha-equipement-plannings){ .on-glb }

!!! warning "What the sensors do not know"

    * **Last run** is kept by the controller: it is lost when the controller restarts.
    * **Next run** of a sunrise or sunset schedule can stay unknown as long as the controller has
        not sent the day's solar time for this schedule.

## Create or edit a schedule { #create }

The simplest way is the [panel](panel.md#schedules)'s **Schedules** tab: `Add` for a new schedule,
a card's pencil to edit or delete it.

It can also be done through an action, in an automation or a script:

| Action | Target | Effect |
| :--- | :--- | :--- |
| `espsomfy_rts_enhanced.create_schedule` (**Create a schedule**) | the `cover` entity of a device or a group | creates the schedule on the controller and returns its identifier, `schedule_id` |
| `espsomfy_rts_enhanced.create_scene_schedule` (**Create a scene schedule**) | the `scene` entity of a scene of the controller | creates a schedule that runs the scene; same fields as `create_schedule`, without `action` or `position`. Returns `schedule_id` |
| `espsomfy_rts_enhanced.delete_schedule` (**Delete schedule**) | the schedule's switch | deletes the schedule from the controller |

Their fields are described in [Services](services.md). Example: close the lounge to 50 % at sunset,
a quarter of an hour early, on weekdays.

```yaml
action: espsomfy_rts_enhanced.create_schedule
target:
  entity_id: cover.lounge
data:
  days: [mon, tue, wed, thu, fri]
  time_ref: sunset
  offset: -15
  action: position
  position: 50
response_variable: created
```

`created.schedule_id` then holds the identifier of the schedule created.

## Changes made on the controller { #resync }

A schedule created, edited (name or fixed time) or deleted from the controller's interface is taken
up by Home Assistant: the integration reloads by itself **5 seconds** after the change, and the
entities follow. Enabling or disabling a schedule, on the other hand, shows at once without a
reload.

## Groups whose members turn opposite ways { #mixed-groups }

A schedule sends the same value to all the members of a group. If the group mixes devices whose
position is reversed and normal devices, this value would not mean the same for all of them: the
integration then refuses the schedule, with the message *"This group mixes inverted and regular
members: the device would send them the same value. Create one schedule per equipment."* In the
panel, this group is grayed out in the list of targets.

## Error messages { #errors }

| Message | Cause |
| :--- | :--- |
| *A fixed-time schedule needs a time.* | **Fixed time** chosen without a time |
| *Going to a position needs a position.* | **Go to a position** action without a position |
| *Tilt only needs a tilt.* | **Tilt only** action without a tilt |
| *This firmware cannot manage schedules from Home Assistant.* | v2 firmware |
| *The device keeps 20 characters at most; an accented letter counts as two.* | name too long |
| *&lt;entity&gt; is not a schedule.* | `delete_schedule` targeting a switch that is not a schedule's |
| *Choose an equipment or a group.* | schedule without a target |
| *Choose at least one day.* | schedule without a day |
