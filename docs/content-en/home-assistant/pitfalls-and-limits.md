---
fr_source: b0b51ed9dc2e
---

# Pitfalls and limits

## RTS is a one-way protocol { #one-way }

The motor never says where it is. All the positions shown are **computed** by ESPSomfy-RTS from
the configured travel times.

A position can therefore drift, especially after a power cut or an operation on the wall switch
that the radio did not pick up. [`set_current_position`](services.md#set_current_position) is
there for exactly this: bringing the computed position and the real position back in line,
without moving the motor.

## A target equal to the current position transmits nothing { #same-position }

Asking a device for the position ESPSomfy-RTS already gives it sends no frame, with no error or
message: the action succeeds, nothing moves. If the device is not really at this position, the
computed position has drifted: correct it first.

## `stop_shade` when stopped goes to the favorite position { #stop-when-stopped }

On a Somfy motor, stop and the favorite position share the My button: a stop order sent to a still
device sends it to its favorite position. The order always goes out, because the stopped state
shown is computed: the motor may still be running. In an automation that must not move anything,
first test that the device is moving. Stopping a group also sends the members that are already
still to their favorite position.

Two exceptions: a [single-command](services.md#single-command) device receives nothing when
stopped, and the whole-home entity only stops the devices that are moving.

## `My` does not mean "go to the favorite position" in all circumstances { #my-not-always-favorite }

When stopped, it does. When moving, the command stops the device where it is: this is how a Somfy
remote behaves. Test the state before sending the command in an automation, see
[the special case of `My`](services.md#my-special-case).

## The favorite position: same value = cleared { #favorite-cleared }

[`set_my_position`](services.md#set_my_position) stores a favorite position, like a long press on
My. As on the remote, asking again for the favorite position **already saved** clears it. Nothing
is stored either if the device is moving.

## What a group refuses { #group-refuses }

A group accepts movement, position, tilt, sun, wind, raw commands and schedules. It refuses what
only makes sense for a device:

| Action | On a group |
|---|---|
| `set_current_position` | refused |
| `set_current_tilt_position` | refused |
| `set_my_position` | refused |
| `create_schedule` | refused if the group mixes reversed and normal members |

The message is "This action does not apply to a group"; for the schedule, the controller would
send the same value to members that read it in opposite directions: create one schedule per
device. A member is reversed when it is an awning or when its position is reversed in its
settings.

## A mixed group loses its single frame { #mixed-group }

A group whose members all share the same convention receives a single frame (or a single position
request, if the firmware allows it): it is fast and all the members start together. A group that
mixes reversed and normal members is driven **member by member** for opening, closing and
position: one request and one frame per device, instead of a single one for the whole group. See
[Actions on a group](services.md#group-actions).

## Button identifiers follow the language { #button-ids }

Home Assistant forms the entity identifier of the controller's buttons from their translated name:
in English, `button.<controller>_restart`, `button.<controller>_backup`. An example found
elsewhere, written for an installation in another language, targets an entity that does not exist
on yours. Choose the button in the editor's selector, or use the **Reboot** and **Backup** device
actions, which do not depend on the identifier.

## Tilt actions do not check the device { #tilt-unchecked }

`tilt_open`, `tilt_close` and `set_tilt_position` are offered for all devices, whether they have a
tilt or not. Keep them for devices declared with tilting slats.

## Attributes: convention and missing value { #attributes-convention }

`target`, `my_pos`, `tilt_target` and `my_tilt_pos` follow the same convention as
`current_position` (100 = open): compare them directly, without conversion. They are `None` when
no favorite position is saved; test them with `is none` or `is not none`. See
[Attributes](attributes.md).

## Attributes arrive after the entity { #attributes-late }

In the seconds following a Home Assistant startup, or before the first news from the controller,
an attribute can be missing: `state_attr` then returns `None`. A template that expects a position
must plan for it.

## `repeat` has a cost { #repeat-cost }

Each repetition is one more frame on the air. Raising `repeat` helps a distant device, but takes up
the radio accordingly. Stay with low values unless you have a specific reason.

## Kept backups are limited to 5 { #backups-limited }

Each backup deletes the oldest ones beyond the 5 most recent: a backup to keep for good must be
downloaded or copied elsewhere. `delete_backups` deletes the files kept in Home Assistant, never
the controller's configuration. See [Backups and updates](backups-and-updates.md).

## `Prog` triggers pairing mode { #prog }

!!! danger "Keep it for pairing a remote"

    An unintended pairing is hard to undo, and a `Prog` sent in a loop by a badly written
    automation can disrupt several motors in range.
