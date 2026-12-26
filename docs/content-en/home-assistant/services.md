---
fr_source: 0480b1bbdd59
---

# Services

ESPSomfy-RTS Enhanced adds 20 actions to the `espsomfy_rts_enhanced` domain. They appear in the
automation editor under their English name, and in YAML under their identifier.

| Family | Action (name shown) | Identifier | Target |
|---|---|---|---|
| [Movement](#movement) | `Open shade` | `open_shade` | device or group |
| | `Close shade` | `close_shade` | device or group |
| | `Stop shade` | `stop_shade` | device or group |
| | `Set position` | `set_shade_position` | device or group |
| [Tilt](#tilt) | `Open tilt` | `tilt_open` | device or group |
| | `Close tilt` | `tilt_close` | device or group |
| | `Set tilt position` | `set_tilt_position` | device or group |
| [Position correction](#position-correction) | `Force current position` | `set_current_position` | device only |
| | `Force current tilt position` | `set_current_tilt_position` | device only |
| [Favorite position](#favorite-position) | `Set My position` | `set_my_position` | device only |
| [Sun and wind](#sun-and-wind) | `Set sunlight status` | `set_sunny` | device or group |
| | `Set wind status` | `set_windy` | device or group |
| [Raw commands](#raw-commands) | `Send RTS command` | `send_command` | device or group |
| | `Send step command` | `send_step_command` | device or group |
| [Schedules](#schedules) | `Create a schedule` | `create_schedule` | device or group |
| | `Create a scene schedule` | `create_scene_schedule` | scene of the controller |
| | `Delete schedule` | `delete_schedule` | a schedule's switch |
| [Controller](#controller-services) | `Restart` | `reboot` | controller button |
| | `Backup` | `backup` | controller button |
| | `Delete backups` | `delete_backups` | controller button |

All positions and tilts are given in the Home Assistant convention: **0 = closed, 100 = open**. The
integration does the conversion to the controller, including for awnings and devices whose
position is reversed.

!!! warning "A refused action fails visibly"

    If the controller is unreachable or refuses the order, the action raises an error: the
    automation's trace stops on the faulty step with the reason. With security active on the
    controller, a refusal for the PIN or password invites you to enter the credentials again in
    the integration.

---

## Movement { #movement }

### `open_shade` / `close_shade` / `stop_shade` { #open-close-stop }

No parameter.

```yaml
action: espsomfy_rts_enhanced.open_shade
target:
  entity_id: cover.lounge
```

`stop_shade` sends the My button, like a Somfy remote: it stops a moving device and **sends a
stopped device to its favorite position**. On a group, each member reacts according to its own
state.

#### Single-command devices { #single-command }

Single-button (toggle) garage doors and gates have only one frame, `Toggle`: the motor chooses the
direction.

| Action | What goes out |
|---|---|
| `open_shade` | the toggle, only if the device is stopped or closing |
| `close_shade` | the toggle, always |
| `stop_shade` | the toggle if the device is moving, nothing when stopped |

### `set_shade_position` { #set_shade_position }

Sends the device to a precise position. ESPSomfy-RTS computes the travel duration and transmits
the frames needed.

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `position` | **Position** | integer | 0 to 100 | yes |

```yaml
action: espsomfy_rts_enhanced.set_shade_position
target:
  entity_id: cover.lounge
data:
  position: 40
```

Asking for the position the device is already at transmits no frame, without an error. See
[Pitfalls and limits](pitfalls-and-limits.md).

---

## Tilt { #tilt }

### `tilt_open` / `tilt_close` { #tilt-open-close }

No parameter.

```yaml
action: espsomfy_rts_enhanced.tilt_close
target:
  entity_id: cover.veranda
```

### `set_tilt_position` { #set_tilt_position }

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `tilt_position` | **Tilt position** | integer | 0 to 100 | yes |

```yaml
action: espsomfy_rts_enhanced.set_tilt_position
target:
  entity_id: cover.veranda
data:
  tilt_position: 75
```

The integration does not check that the target device has a tilt: keep these actions for devices
declared with tilting slats.

---

## Position correction { #position-correction }

These two actions **do not move the motor**. They correct the position ESPSomfy-RTS believes is the
current one, after an operation on the wall switch that was not picked up, a power cut or a drift
you have noticed. They are refused on a group.

### `set_current_position` { #set_current_position }

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `position` | **Position** | integer | 0 to 100 | yes |

```yaml
action: espsomfy_rts_enhanced.set_current_position
target:
  entity_id: cover.lounge
data:
  position: 100
```

### `set_current_tilt_position` { #set_current_tilt_position }

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `tilt_position` | **Tilt position** | integer | 0 to 100 | yes |

```yaml
action: espsomfy_rts_enhanced.set_current_tilt_position
target:
  entity_id: cover.veranda
data:
  tilt_position: 0
```

---

## Favorite position (My) { #favorite-position }

### `set_my_position` { #set_my_position }

Brings the device to the requested position then stores it as the favorite position, like a long
press on My.

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `position` | **Favourite position** | integer | 0 to 100 | yes |
| `tilt_position` | **Favourite tilt** | integer | 0 to 100 | no |
| `learn` | **Already learned by the motor** | boolean | — | no (`false`) |

```yaml
action: espsomfy_rts_enhanced.set_my_position
target:
  entity_id: cover.lounge
data:
  position: 30
```

| Situation | Effect |
|---|---|
| value different from the current favorite | the device goes there, then the value is stored |
| **same value as the current favorite** | the favorite position is **cleared** |
| `learn: true` | nothing is transmitted: the motor already knows this position and the device is there, the controller only records it |
| device moving | nothing is stored |
| device with a **simulated favorite position** | the value is stored at once, without the device moving |
| `learn: true` on a v2 firmware | refused: "This firmware moves the device to record its My position: run the action again without “Already learned by the motor”." |
| `learn: true` on a device that is moving, has a simulated favorite position or slats only | refused by the controller |
| one-button device (garage door, 1-button gate) | refused by the controller, which does not handle a favorite position there |
| group | refused |

`tilt_position` is only taken into account on a device that has a tilt. The favorite position is
read back in the `my_pos` attribute (and `my_tilt_pos`), see [Attributes](attributes.md).

---

## Sun and wind { #sun-and-wind }

These actions transmit the sensor frames of the RTS protocol: they **simulate a Somfy sun or wind
sensor** for the motor. Any Home Assistant source (weather station, light sensor, forecast) can
thus drive the motor's automatic logic. They apply to a device or a group.

### `set_sunny` { #set_sunny }

| Field | Name shown | Type | Required |
|---|---|---|---|
| `sunny` | **Sunny** | boolean | yes |

```yaml
action: espsomfy_rts_enhanced.set_sunny
target:
  entity_id: cover.terrace_awning
data:
  sunny: true
```

### `set_windy` { #set_windy }

| Field | Name shown | Type | Required |
|---|---|---|---|
| `windy` | **Windy** | boolean | yes |

```yaml
action: espsomfy_rts_enhanced.set_windy
target:
  entity_id: cover.terrace_awning
data:
  windy: true
```

### Priority and related entities { #priority }

The "wind" order takes priority over the "sun" order: as long as wind is reported, the sun logic is
neutralized and the device is brought back to its retracted position.

| Entity | Role |
|---|---|
| **Sun sensor** switch | arms or disarms the motor's sun tracking, the equivalent of a remote's sun flag |
| **Sunlight** binary sensor | the sun state ESPSomfy-RTS gives the device |
| **Wind** binary sensor | the wind state ESPSomfy-RTS gives the device |

The switch decides whether the motor is allowed to react to the sun, `set_sunny` tells it whether
there is sun. See [Entities](entities.md).

---

## Raw RTS commands { #raw-commands }

The way out when no dedicated action covers the need. On a group, the frame goes out under the
group's address.

### `send_command` { #send_command }

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `command` | **Command** | list | see below | yes |
| `repeat` | **Repeat** | integer | 0 to 50 | no |

```yaml
action: espsomfy_rts_enhanced.send_command
target:
  entity_id: cover.lounge
data:
  command: My
  repeat: 3
```

| Command | Effect |
|---|---|
| `Up` | up |
| `Down` | down |
| `My` | **when stopped**: goes to the favorite position. **When moving**: stops the device |
| `Stop` | stop |
| `Toggle` | toggle, for single-command devices |
| `UpDown` | simultaneous press up + down |
| `MyUp` | My + up |
| `MyDown` | My + down |
| `MyUpDown` | My + up + down |
| `Prog` | the motor's pairing mode |
| `StepUp` / `StepDown` | movement by steps (prefer `send_step_command`) |
| `Flag` | removes the motor's sun flag |
| `SunFlag` | sets the motor's sun flag |
| `Favorite` | goes to the favorite position, dedicated frame of 80-bit motors |

!!! warning "`Favorite` and `My`"

    `Favorite` is meant for motors using 80-bit frames. On a classic 56-bit RTS motor, use `My`.

!!! danger "`Prog`"

    `Prog` puts the motor into pairing mode. Never use it in a periodic automation: an
    unintended pairing is tedious to undo.

#### The special case of `My` { #my-special-case }

`My` does not mean "go to the favorite position" in all circumstances: when stopped, the device
goes there; when moving, it stops where it is. This is how a Somfy remote behaves. In an
automation, put a condition on the sending:

```yaml
conditions:
  - condition: template
    value_template: "{{ states('cover.lounge') not in ['opening', 'closing'] }}"
```

Nothing moves either if no favorite position is saved (`my_pos` is then `None`), or if the device
is already there.

### `send_step_command` { #send_step_command }

Movement by steps, for fine adjustment.

| Field | Name shown | Type | Range | Required |
|---|---|---|---|---|
| `direction` | **Direction** | `Up` or `Down` | — | yes |
| `step_size` | **Step size** | integer | 1 to 127 | yes |
| `repeat` | **Repeat** | integer | 0 to 50 | no |

```yaml
action: espsomfy_rts_enhanced.send_step_command
target:
  entity_id: cover.veranda
data:
  direction: Down
  step_size: 20
```

### The `repeat` parameter { #repeat }

Each repetition is one more frame on the air. Raising `repeat` helps a distant device, but takes
up the radio accordingly and delays the following commands. Without `repeat`, ESPSomfy-RTS applies
the number of repeats set on the device or group.

---

## Schedules { #schedules }

Schedules run **on the controller itself**, without Home Assistant being needed. Each schedule
appears in Home Assistant as a switch that enables or disables it. See [Schedules](schedules.md).

### `create_schedule` { #create_schedule }

| Field | Name shown | Values | Default | Required |
|---|---|---|---|---|
| `days` | **Days** | `mon`, `tue`, `wed`, `thu`, `fri`, `sat`, `sun` (one or more) | — | yes |
| `time_ref` | **Time reference** | `clock` (Fixed time), `sunrise` (Sunrise), `sunset` (Sunset) | `clock` | no |
| `time` | **Time** | time, for example `"07:30:00"` | — | yes with `clock` |
| `offset` | **Offset** | −720 to 720 minutes, before (negative) or after sunrise or sunset | `0` | no |
| `action` | **Action** | `position` (Go to a position), `my` (Go to the favourite position (My)), `tilt_only` (Tilt only) | `position` | no |
| `position` | **Position** | 0 to 100 | — | yes with `position` |
| `tilt_position` | **Tilt** | 0 to 100 | — | yes with `tilt_only` |
| `name` | **Name** | text | the device's name | no |
| `enabled` | **Enabled** | boolean | `true` | no |

```yaml
action: espsomfy_rts_enhanced.create_schedule
target:
  entity_id: cover.lounge
data:
  days: [mon, tue, wed, thu, fri]
  time_ref: sunrise
  offset: 15
  action: position
  position: 100
  name: Lounge sunrise
response_variable: schedule
```

The action returns the identifier of the schedule created, stored under the identifier of the
target entity:

```jinja
{{ schedule['cover.lounge'].schedule_id }}
```

| Refusal | Reason |
|---|---|
| fixed time without `time` | "A fixed-time schedule needs a time." |
| `position` without a value | "Going to a position needs a position." |
| `tilt_only` without `tilt_position` | "Tilt only needs a tilt." |
| name too long | the controller keeps 20 characters at most, an accented letter counts as two |
| group mixing reversed and normal members | the controller would send them the same value: create one schedule per device |
| firmware without schedule management | "This firmware cannot manage schedules from Home Assistant." |

### `create_scene_schedule` { #create_scene_schedule }

Creates on the controller a schedule that runs a scene. The target is the scene's `scene` entity.
Same fields as `create_schedule`, without `action`, `position` or `tilt_position`: `days`,
`time_ref`, `time`, `offset`, `name` (the scene's name by default) and `enabled`.

```yaml
action: espsomfy_rts_enhanced.create_scene_schedule
target:
  entity_id: scene.movie
data:
  days: [fri, sat]
  time_ref: sunset
  offset: 30
response_variable: schedule
```

It returns `schedule_id` the same way as `create_schedule`, and refuses the same missing times and
names that are too long.

### `delete_schedule` { #delete_schedule }

Deletes the schedule on the controller. No parameter: the target is **the schedule's switch**, not
the device. Its identifier takes the device's name, the schedule's and its time:

```yaml
action: espsomfy_rts_enhanced.delete_schedule
target:
  entity_id: switch.lounge_lounge_sunrise_sunrise
```

Targeting another switch of the integration (**Sun sensor**, **Dry contact**) is refused:
"… is not a schedule."

---

## Controller services { #controller-services }

These actions target the ESPSomfy-RTS controller's buttons ("Configuration" category), not the
devices.

| Button | Accepts |
|---|---|
| `Restart` | `reboot` |
| `Backup` | `backup`, `delete_backups` |
| `Download backup` | `backup`, `delete_backups`; a press also offers a download link |

!!! warning "Button identifiers follow the language"

    Home Assistant forms the entity identifier from the translated name: in English, you get for
    example `button.<controller>_restart`. Do not copy an identifier in another language found
    elsewhere: choose the button in the editor's selector, or use the
    [device actions](#device-actions).

### `reboot` { #reboot }

Restarts the controller. No parameter.

```yaml
action: espsomfy_rts_enhanced.reboot
target:
  entity_id: button.my_controller_restart
```

The restart cuts the link: the integration's entities become unavailable while the controller
starts again, then come back by themselves.

### `backup` { #backup }

Downloads the controller's configuration and saves it in Home Assistant. No parameter.

```yaml
action: espsomfy_rts_enhanced.backup
target:
  entity_id: button.my_controller_backup
```

The **5 most recent backups** are kept, older ones are deleted at each new backup. Automatic backup
on fixed days and time is set in the **ESPSomfy RTS** panel of the sidebar: see
[Backups and updates](backups-and-updates.md).

### `delete_backups` { #delete_backups }

Deletes the controller's backup files kept in Home Assistant. The controller itself is not
affected.

| Field | Name shown | Type | Default | Required |
|---|---|---|---|---|
| `keep` | **Keep** | integer, 0 to 100 | `0` | no |

`keep` is the number of most recent backups to keep; **0 deletes them all**.

```yaml
action: espsomfy_rts_enhanced.delete_backups
target:
  entity_id: button.my_controller_backup
data:
  keep: 2
```

### Device actions { #device-actions }

In the automation editor, **Add action → Device**, then the ESPSomfy-RTS controller, offers two
actions: **Reboot** and **Backup**. They target the right button whatever its identifier, which
makes them immune to language and renames. The integration provides no device trigger.

---

## Actions on a group { #group-actions }

| Action | On a group |
|---|---|
| `open_shade` / `close_shade` | a single frame for the group; reversed direction if **all** members are reversed; member by member if the group mixes reversed and normal members |
| `stop_shade` | a stop frame (My) |
| `set_shade_position` | a single request if the firmware can target a group position and no member is reversed; otherwise member by member |
| `tilt_open` / `tilt_close` / `set_tilt_position` | member by member |
| `set_sunny` / `set_windy` | sensor frame sent to the group |
| `send_command` / `send_step_command` | frame under the group's address |
| `create_schedule` | accepted, except for a group mixing reversed and normal members |
| `set_current_position` / `set_current_tilt_position` / `set_my_position` | **refused**: "This action does not apply to a group" |

A member is said to be reversed when it is an awning or when its position is reversed in its
settings.

In v3, a [free group](../v3/home/groups/index.md#free) responds to the same actions, but the
controller sends one command per member. `stop_shade` stops the moving devices; if none is moving,
each one goes to its My position.

!!! note "An awning among other devices"

    Home Assistant then controls each member in its own direction: `close_shade` closes the devices
    and **retracts** the awning. The controller's `Close` button, on the other hand, **extends** the
    awning. A switch in the group is not controlled in that case: it is not a `cover` entity.

The [Whole home](entities.md#whole-home) entity accepts `open_shade`, `close_shade` and
`stop_shade`, sent as one command to the controller; the other actions of this page do not apply to
it.
