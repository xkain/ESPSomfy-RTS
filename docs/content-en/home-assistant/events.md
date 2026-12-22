---
fr_source: 35a93fe3ca72
---

# Events

ESPSomfy-RTS Enhanced publishes an event on the Home Assistant bus at **each command received by a
device**, including those sent by a physical remote, by the ESPSomfy-RTS web interface or by a
schedule of the controller.

This is the way to react to what happens **outside** Home Assistant: someone presses the lounge
remote, and an automation moves on to something else.

Event type: **`espsomfy-rts_event`**

!!! warning "This name is fixed"

    It contains neither the controller's name nor the integration's domain: whatever the
    hardware, the type to listen to is literally `espsomfy-rts_event`, with a hyphen between
    `espsomfy` and `rts`, and an underscore before `event`.

!!! note "Listened remotes"

    The remotes listened to by the controller have their own `event` entities, separate from
    this bus event. See [Listened remotes](listened-remotes.md).

## Who publishes the event { #who-publishes }

| Situation | Event published |
|---|---|
| command received by a device | yes, once per command |
| command sent to a group | yes, **once per member**, in the name of the member device; never in the group's name |
| device's `cover` entity disabled in Home Assistant | no |
| dry contact | no (it is not a `cover` entity) |

## Payload { #payload }

| Field | Content |
|---|---|
| `entity_id` | the device's `cover` entity, for example `cover.lounge` |
| `event_key` | always `shadeCommand` |
| `name` | name of the device **as configured in ESPSomfy-RTS**, for example `Lounge`; this is not the `entity_id` |
| `command` | the command, in the firmware's spelling (see below) |
| `source` | origin of the command (see below) |
| `remote_address` | address of the device's **virtual** remote, the one ESPSomfy-RTS uses to transmit; constant for a given device |
| `source_address` | address of the **real** transmitter of the frame |
| `timestamp` | time of reception by Home Assistant, in Unix seconds (decimal number) |

### Values of `source` { #source-values }

| Value | Meaning | `source_address` contains |
|---|---|---|
| `internal` | command sent by the controller itself: Home Assistant, web interface, MQTT, schedule | the device's address |
| `remote` | frame picked up by radio, sent by a physical remote | the remote's address |
| `group` | command received on behalf of a group the device belongs to | the group's address |

This field tells "I closed the device from Home Assistant" apart from "someone closed it from the
remote". Filtering on `source: remote` also keeps an automation from firing again on its own
orders.

### Spelling of `command` { #command-spelling }

Commands **received** in the event are not always written like those **sent** to
[`send_command`](services.md#send_command): compound commands carry a separator.

| Sent to `send_command` | Received in `command` |
|---|---|
| `Up` | `Up` |
| `Down` | `Down` |
| `My` | `My` |
| `Stop` | `Stop` |
| `Prog` | `Prog` |
| `Toggle` | `Toggle` |
| `Flag` | `Flag` |
| `Favorite` | `Favorite` |
| `MyUp` | `My+Up` |
| `MyDown` | `My+Down` |
| `MyUpDown` | `My+Up+Down` |
| `UpDown` | `Up+Down` |
| `SunFlag` | `Sun Flag` |
| `StepUp` | `Step Up` |
| `StepDown` | `Step Down` |

When in doubt, watch the bus rather than guess, see [Watching the bus](#watch-bus).

---

## Trigger { #trigger }

```yaml
triggers:
  - trigger: event
    event_type: espsomfy-rts_event
    event_data:
      source: remote
      command: My
```

Filtering with `event_data` compares exact values. To target a device, add a condition on
`entity_id`: it stays true if the device is renamed in ESPSomfy-RTS.

```yaml
conditions:
  - condition: template
    value_template: "{{ trigger.event.data.entity_id == 'cover.lounge' }}"
```

### Two classic mistakes { #classic-mistakes }

**Writing your controller's name in `event_type`.** The type never varies. An automation that
listens to `my_controller_event` never fires, without the slightest error message.

**Mixing up `name` and `entity_id`.** `name` is the name configured in ESPSomfy-RTS,
`Laurent Bedroom`, while `entity_id` is `cover.laurent_bedroom`. Comparing `name` with an
`entity_id` gives a condition that is always false: the automation fires but does nothing, and
nothing reports it.

---

## Identifying the physical remote { #identify-remote }

When `source` is `remote`, **`source_address` contains the address of the remote that sent the
frame**. This is what tells apart two remotes acting on the same device.

| Field | What it identifies |
|---|---|
| `remote_address` | the device's **virtual** remote; says nothing about the origin of the command |
| `source_address` | **the real transmitter**; this is what identifies the remote |

### Reading a remote's address { #read-address }

In **Developer tools → Events**, listen to `espsomfy-rts_event` and operate the remote to identify:
note the value of `source_address`. The addresses of the remotes linked to a device are also
listed in the ESPSomfy-RTS web interface, in the device's sheet.

!!! note "Multichannel remotes"

    In RTS, each **channel** of a multichannel remote carries its own address. A five-channel
    remote therefore shows up as five separate addresses: note them channel by channel.

### Reacting to a specific remote { #specific-remote }

```yaml
alias: The hallway remote turns off the office lamp
triggers:
  - trigger: event
    event_type: espsomfy-rts_event
    event_data:
      source: remote
      command: My
      source_address: 12345678
actions:
  - action: light.turn_off
    target:
      entity_id: light.office
```

`source_address` is an integer: write it without quotes.

### Branching by remote { #branch-by-remote }

```yaml
alias: The two lounge remotes do different things
triggers:
  - trigger: event
    event_type: espsomfy-rts_event
    event_data:
      source: remote
      command: My
conditions:
  - condition: template
    value_template: "{{ trigger.event.data.entity_id == 'cover.lounge' }}"
actions:
  - choose:
      - conditions:
          - condition: template
            value_template: "{{ trigger.event.data.source_address == 12345678 }}"
        sequence:
          - action: light.turn_off
            target:
              entity_id: light.office
      - conditions:
          - condition: template
            value_template: "{{ trigger.event.data.source_address == 87654321 }}"
        sequence:
          - action: scene.turn_on
            target:
              entity_id: scene.evening
```

---

## Several ESPSomfy-RTS controllers { #several-controllers }

All controllers publish on the **same** event type, and the payload contains **no field
identifying the controller**: neither its name nor its identifier.

| Field | With several controllers |
|---|---|
| `entity_id` | **reliable**: Home Assistant guarantees it is unique across the whole instance |
| `name` | **not reliable**: two devices can have the same name on two controllers |
| `remote_address` | distinct in practice, but opaque to read |

So always filter on `entity_id`. For several devices at once:

```yaml
conditions:
  - condition: template
    value_template: >
      {{ trigger.event.data.entity_id in
         ['cover.lounge', 'cover.kitchen', 'cover.laurent_bedroom'] }}
```

!!! tip "Give your controllers distinct names"

    If two controllers have the same name, Home Assistant adds the `_2` suffix to the second
    one's entities, and which one gets the suffix depends on the order of discovery. Distinct
    names avoid this trap from the start.

---

## Reading the event's values { #event-values }

In the actions of an automation triggered by this event, all fields are available under
`trigger.event.data`:

```jinja
{{ trigger.event.data.command }}
{{ trigger.event.data.name }}
{{ trigger.event.data.source }}
{{ trigger.event.data.entity_id }}
{{ trigger.event.data.source_address }}
{{ trigger.event.data.timestamp | timestamp_custom('%H:%M:%S') }}
```

A complete notification, for example:

```yaml
actions:
  - action: persistent_notification.create
    data:
      message: >
        {{ trigger.event.data.name }} received the command
        {{ trigger.event.data.command }}
        ({{ 'remote' if trigger.event.data.source == 'remote' else 'controller' }})
        at {{ trigger.event.data.timestamp | timestamp_custom('%H:%M:%S') }}
```

## Watching the bus { #watch-bus }

To discover the events actually sent by your installation: **Developer tools → Events**, listen
to the `espsomfy-rts_event` type and operate a remote. This is the quickest way to note your
remotes' addresses and the exact spelling of the commands.
