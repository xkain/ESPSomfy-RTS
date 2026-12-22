---
fr_source: b90b05452be9
---

# Automation recipes

_Examples to adapt to your entities' identifiers. Positions follow the Home Assistant convention:
0 = closed, 100 = open._

!!! tip "A fixed time? Think of the controller's schedule"

    To open or close at a fixed time, at sunrise or sunset, a [schedule](schedules.md) runs on
    the controller itself and keeps working when Home Assistant is stopped. The automations below
    are for what a schedule cannot do: react to a sensor, a remote, a condition.

---

## Going to the favorite position at a fixed time { #favorite-at-time }

`My` stops a moving device instead of sending it to its favorite position: the condition rules
this case out.

```yaml
alias: Lounge favorite position in the morning
triggers:
  - trigger: time
    at: "08:30:00"
conditions:
  - condition: template
    value_template: "{{ states('cover.lounge') not in ['opening', 'closing'] }}"
actions:
  - action: espsomfy_rts_enhanced.send_command
    target:
      entity_id: cover.lounge
    data:
      command: My
```

---

## Going to the favorite position, only if needed { #favorite-if-needed }

`my_pos` and `current_position` use the same convention: compare them directly. `my_pos` is `None`
when no favorite position is saved.

```yaml
alias: Lounge favorite position if needed
triggers:
  - trigger: time
    at: "08:30:00"
conditions:
  - condition: template
    value_template: "{{ states('cover.lounge') not in ['opening', 'closing'] }}"
  - condition: template
    value_template: >
      {% set my = state_attr('cover.lounge', 'my_pos') %}
      {% set pos = state_attr('cover.lounge', 'current_position') %}
      {{ my is not none and pos is not none and my | int != pos | int }}
actions:
  - action: espsomfy_rts_enhanced.send_command
    target:
      entity_id: cover.lounge
    data:
      command: My
```

---

## Alerting when no favorite position is saved { #favorite-missing }

```yaml
alias: Lounge favorite position check
triggers:
  - trigger: time
    at: "12:00:00"
conditions:
  - condition: template
    value_template: "{{ state_attr('cover.lounge', 'my_pos') is none }}"
actions:
  - action: persistent_notification.create
    data:
      title: Favorite position missing
      message: The lounge device has no favorite position saved.
```

The attribute is also `None` in the seconds following a Home Assistant startup, before the first
news from the controller: avoid running this check at startup.

---

## Setting the favorite position from Home Assistant { #set-favorite }

`set_my_position` brings the device to the position then stores it, like a long press on My. Here,
a helper button sets the favorite position to the device's current position: already there, it
does not move and the controller only sends the long press.

If the motor already knows this position and the device is there, add `learn: true`: the
controller records it without transmitting anything.

```yaml
alias: Store the lounge's current position as favorite
triggers:
  - trigger: state
    entity_id: input_button.store_lounge_favorite
conditions:
  - condition: template
    value_template: >
      {{ states('cover.lounge') not in ['opening', 'closing']
         and state_attr('cover.lounge', 'current_position') is not none
         and state_attr('cover.lounge', 'my_pos') != state_attr('cover.lounge', 'current_position') }}
actions:
  - action: espsomfy_rts_enhanced.set_my_position
    target:
      entity_id: cover.lounge
    data:
      position: "{{ state_attr('cover.lounge', 'current_position') | int }}"
```

!!! warning "Same value = cleared"

    Sending `set_my_position` the favorite position already saved **clears** it. The last part of
    the condition rules this case out. `set_my_position` is refused on a group.

---

## Wind protection from a weather station { #wind-protection }

```yaml
alias: Retract the awning in strong wind
triggers:
  - trigger: numeric_state
    entity_id: sensor.wind_speed
    above: 35
actions:
  - action: espsomfy_rts_enhanced.set_windy
    target:
      entity_id: cover.terrace_awning
    data:
      windy: true
mode: single
```

And the return to calm, delayed so as not to react to a single gust:

```yaml
alias: Wind alert over
triggers:
  - trigger: numeric_state
    entity_id: sensor.wind_speed
    below: 20
    for: "00:20:00"
actions:
  - action: espsomfy_rts_enhanced.set_windy
    target:
      entity_id: cover.terrace_awning
    data:
      windy: false
```

`set_windy` also accepts a group: a single action protects all the awnings of a facade.

---

## Sun tracking driven by a light sensor { #sun-tracking }

```yaml
alias: Terrace sun tracking
triggers:
  - trigger: numeric_state
    entity_id: sensor.terrace_illuminance
    above: 40000
    for: "00:05:00"
    id: sun
  - trigger: numeric_state
    entity_id: sensor.terrace_illuminance
    below: 20000
    for: "00:15:00"
    id: shade
actions:
  - action: espsomfy_rts_enhanced.set_sunny
    target:
      entity_id: cover.terrace_awning
    data:
      sunny: "{{ trigger.id == 'sun' }}"
```

The `for` delays are not decorative: without them, a passing cloud triggers a complete round trip
of the awning. The motor only reacts to the sun if the device's **Sun sensor** switch is on.

---

## Reacting to a physical remote { #physical-remote }

```yaml
alias: The lounge remote also turns off the lamp
triggers:
  - trigger: event
    event_type: espsomfy-rts_event
    event_data:
      source: remote
      command: Down
conditions:
  - condition: template
    value_template: "{{ trigger.event.data.entity_id == 'cover.lounge' }}"
actions:
  - action: light.turn_off
    target:
      entity_id: light.lounge_floor_lamp
```

The `source: remote` filter matters: without it, a down movement commanded by Home Assistant would
also trigger the automation. See [Events](events.md).

---

## Correcting the position after an operation that was not picked up { #correct-position }

After an operation on the wall switch or a power cut, the position computed by ESPSomfy-RTS may no
longer match reality. Once the device has been brought to its upper limit by hand, a helper button
brings the two back in line, without moving the motor.

```yaml
alias: Reset the lounge at its upper limit
triggers:
  - trigger: state
    entity_id: input_button.reset_lounge
actions:
  - action: espsomfy_rts_enhanced.set_current_position
    target:
      entity_id: cover.lounge
    data:
      position: 100
```

`set_current_position` is refused on a group: correct each device.

---

## Closing halfway, only if the device is more open { #half-close }

The current position is used as a condition: the action is only called if the movement makes
sense.

```yaml
alias: Lounge half-closed in hot weather
triggers:
  - trigger: numeric_state
    entity_id: sensor.lounge_temperature
    above: 27
conditions:
  - condition: numeric_state
    entity_id: cover.lounge
    attribute: current_position
    above: 50
actions:
  - action: espsomfy_rts_enhanced.set_shade_position
    target:
      entity_id: cover.lounge
    data:
      position: 50
```

---

## Fine adjustment by steps { #fine-steps }

```yaml
alias: Close the veranda slats a little more
triggers:
  - trigger: state
    entity_id: input_button.slats_more_closed
actions:
  - action: espsomfy_rts_enhanced.send_step_command
    target:
      entity_id: cover.veranda
    data:
      direction: Down
      step_size: 10
```

---

## Creating a schedule and notifying it { #create-schedule }

`create_schedule` returns the identifier of the schedule created, stored under the target entity.

```yaml
alias: Create the lounge closing schedule
triggers:
  - trigger: state
    entity_id: input_button.create_lounge_schedule
actions:
  - action: espsomfy_rts_enhanced.create_schedule
    target:
      entity_id: cover.lounge
    data:
      days: [mon, tue, wed, thu, fri, sat, sun]
      time_ref: sunset
      offset: 20
      action: position
      position: 0
      name: Lounge sunset
    response_variable: schedule
  - action: persistent_notification.create
    data:
      message: >
        Schedule {{ schedule['cover.lounge'].schedule_id }} created on the controller.
```

---

## Backing up the configuration { #backup }

No automation needed: **automatic backup** is set (days and time) in the **ESPSomfy RTS** panel of
the sidebar, and the 5 most recent backups are kept. See
[Backups and updates](backups-and-updates.md).

For a backup triggered by something other than a time, prefer the **Backup** device action
(automation editor, **Device**): it does not depend on the button's identifier, which follows
Home Assistant's language.
