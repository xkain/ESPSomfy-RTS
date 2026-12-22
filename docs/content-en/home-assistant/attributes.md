---
fr_source: ed08283f9e21
---

# Attributes in templates

The entities of the **ESPSomfy-RTS Enhanced** integration carry attributes in addition to their
state. They are read in conditions, templates and dashboard cards, with
`state_attr('<entity>', '<attribute>')`.

![Attributes of a device's cover entity](home-assistant/img/ha-attributs){ .on-glb }

## A device's `cover` entity { #cover }

| Attribute | Content | Present |
| :--- | :--- | :--- |
| `current_position` | position, 0 = closed, 100 = open | always |
| `current_tilt_position` | slat tilt, 0 = closed, 100 = open | device with tilt |
| `target` | position aimed at by the current movement | from the first state received |
| `my_pos` | favorite position (My); `None` if none is saved | from the first state received |
| `tilt_target` | tilt aimed at | device with tilt |
| `my_tilt_pos` | favorite tilt; `None` if none | device with tilt |
| `remote_address` | the device's radio address on the controller | from the first state received |
| `last_cmd` | last RTS command seen for this device | from the first command |
| `cmd_source` | origin of this command, see [below](#commands) | from the first command |
| `cmd_address` | radio address of the transmitter of this command | from the first command |
| `cmd_fired` | moment Home Assistant received this command, as a Unix timestamp | from the first command |

!!! tip "A single position convention"

    `target`, `my_pos`, `tilt_target` and `my_tilt_pos` follow the same convention as
    `current_position`: **0 = closed, 100 = open**. This is also true for an awning and for a
    device with **Reversed position**: the integration does the conversion. You can therefore
    compare `my_pos` and `current_position` directly, without calculation.

### When the attributes appear { #when-present }

When the integration starts, an entity only has its standard attributes. The others arrive:

* `target`, `my_pos` and `remote_address` with the device's first state sent by the controller.
    It sends it as soon as the link is established: the wait is counted in seconds;
* `tilt_target` and `my_tilt_pos` likewise, but only on a device that can tilt its slats;
* `last_cmd`, `cmd_source`, `cmd_address` and `cmd_fired` at the **first command** seen for this
    device. They do not survive a restart of Home Assistant.

A template run before they arrive gets `None`: always plan for this case.

### The command attributes { #commands }

`last_cmd`, `cmd_source`, `cmd_address` and `cmd_fired` describe the **last RTS command** seen for
the device, whatever its origin.

| `cmd_source` | Origin of the command |
| :--- | :--- |
| `internal` | the controller itself: Home Assistant, its web interface, MQTT, a schedule… |
| `remote` | a physical remote, picked up by radio |
| `group` | a command addressed to a group the device belongs to |

`last_cmd` takes one of these values: `Up`, `Down`, `My`, `Stop`, `My+Up`, `My+Down`, `Up+Down`,
`My+Up+Down`, `Prog`, `Sun Flag`, `Flag`, `Step Up`, `Step Down`, `Toggle`, `Favorite`, `Sensor`.

!!! note "To react to a command"

    These attributes suit a state card. To **react** to a command, prefer the
    `espsomfy-rts_event` event: it fires at each command, including when two identical commands
    follow each other. See [Events](events.md).

## A group's `cover` entity { #group }

| Attribute | Content |
| :--- | :--- |
| `current_position` | average of its members' positions |
| `current_tilt_position` | average of its members' tilts |
| `entity_id` | list of its members' `cover` entities |

A group has neither `my_pos` nor command attributes. The [Whole home](entities.md#whole-home)
entity carries the same three attributes, for the controller's shutters, blinds and curtains.

## A listened remote's `event` entity { #event }

| Attribute | Content |
| :--- | :--- |
| `event_type` | button or combination pressed, see the table below |
| `rssi` | level of the signal received for this press, in dBm |
| `address` | radio address of the remote |

The entity's state is the time of the last press.

| `event_type` | Label shown |
| :--- | :--- |
| `up` | Up |
| `down` | Down |
| `my` | My |
| `stop` | Stop |
| `my_up` | My + Up |
| `my_down` | My + Down |
| `up_down` | Up + Down |
| `my_up_down` | My + Up + Down |
| `prog` | Prog |
| `sun_flag` | Sun on |
| `flag` | Sun off |
| `step_up` | Step up |
| `step_down` | Step down |
| `toggle` | Toggle |
| `favorite` | Favourite |

The use of these entities is described in [Listened remotes](listened-remotes.md).

```jinja
{{ state_attr('event.kitchen_telis', 'event_type') }}
{{ state_attr('event.kitchen_telis', 'rssi') }}
```

## Examples { #examples }

The state of a `cover` entity is read with `states()`. It is `open`, `closed`, `opening` or
`closing`:

```jinja
{{ states('cover.lounge') }}
{{ state_attr('cover.lounge', 'current_position') }}
{{ state_attr('cover.lounge', 'my_pos') }}
{{ state_attr('cover.lounge', 'last_cmd') }}
```

### Knowing whether a favorite position exists { #has-favorite }

```jinja
{{ state_attr('cover.lounge', 'my_pos') is not none }}
```

### Knowing whether the device is at its favorite position { #at-favorite }

```jinja
{% set my = state_attr('cover.lounge', 'my_pos') %}
{% set pos = state_attr('cover.lounge', 'current_position') %}
{{ my is not none and pos is not none and pos == my }}
```

### Knowing whether the device was commanded from the remote { #from-remote }

```jinja
{{ state_attr('cover.lounge', 'cmd_source') == 'remote' }}
```

### Date of the last command, readable { #last-command-date }

```jinja
{% set t = state_attr('cover.lounge', 'cmd_fired') %}
{{ t | timestamp_custom('%Y-%m-%d %H:%M:%S') if t else 'none since startup' }}
```

### Listing the devices without a favorite position { #without-favorite }

```jinja
{{ states.cover
   | selectattr('attributes.my_pos', 'defined')
   | selectattr('attributes.my_pos', 'none')
   | map(attribute='name') | list | join(', ') }}
```

The `defined` filter leaves out groups, **Whole home** and the `cover` entities of other
integrations, which have no `my_pos` attribute.

### Making it a sensor { #as-sensor }

To plot one of these values in a graph or the history, it must become an entity. In
`configuration.yaml`:

```yaml
template:
  - sensor:
      - name: "Lounge favorite position"
        unique_id: my_pos_lounge
        unit_of_measurement: "%"
        state: "{{ state_attr('cover.lounge', 'my_pos') }}"
        availability: "{{ state_attr('cover.lounge', 'my_pos') is not none }}"
```

The `availability` block makes the sensor unavailable rather than wrong when no favorite position
is saved, or before the first state is received.
