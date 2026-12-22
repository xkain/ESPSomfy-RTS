---
fr_source: 9369f6e74394
---

# Listened remotes

A **listened** remote is linked to no device: the controller picks up its presses and passes them
on. In Home Assistant, each press becomes an event that can start an automation, turn on a light or
activate a scene.

A remote is captured in the controller's interface, on the **Triggers** page: see
[Triggers](../v3/home-automation/triggers.md). This feature needs a v3 firmware.

## What the integration creates { #entities }

| Item | Detail |
| :--- | :--- |
| **Device** | one Home Assistant device per remote, of model **ESPSomfy-RTS Listened Remote**, attached to the ESPSomfy-RTS controller and named as in the interface (or by its address otherwise) |
| **Entity** | an `event` entity of class *button*, which carries the name of this device |
| **Attributes** | `event_type` (the button), `rssi` (strength of the signal received, in dBm) and `address` (radio address of the remote) |
| **Availability** | the entity is unavailable when the connection with the controller is cut |

### When the entity appears { #creation }

The entity is born at the **first press** received from the remote, through the controller's
WebSocket connection, and not when it is captured: after adding a remote, press a button once. This
first press is not lost: it is replayed as soon as the entity exists.

Afterwards, the entity is recreated at each Home Assistant startup from its registry, without
waiting for a new press.

## The press types { #types }

| `event_type` | Shown in Home Assistant |
| :--- | :--- |
| `up` | Up |
| `down` | Down |
| `my` | My |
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
| `stop` | Stop |

In an automation, always use the value from the `event_type` column, not its translation.

## Example automation { #example }

Turn the office lamp on with **Up** and off with **Down**, with the listened remote
`event.office`:

```yaml
alias: Office remote
triggers:
  - trigger: state
    entity_id: event.office
    not_from:
      - unavailable
      - unknown
    not_to:
      - unavailable
      - unknown
actions:
  - choose:
      - conditions:
          - condition: template
            value_template: "{{ trigger.to_state.attributes.event_type == 'up' }}"
        sequence:
          - action: light.turn_on
            target:
              entity_id: light.office
      - conditions:
          - condition: template
            value_template: "{{ trigger.to_state.attributes.event_type == 'down' }}"
        sequence:
          - action: light.turn_off
            target:
              entity_id: light.office
mode: queued
```

The state of an `event` entity is the timestamp of the last press: it changes at each press, even
repeated on the same button. `not_from` and `not_to` avoid reacting when the connection drops or
comes back: the entity then goes through **Unavailable** without any button being pressed.

## Good to know { #good-to-know }

!!! warning "Devices never removed automatically"

    Removing a remote from listening on the controller does not remove its device from Home
    Assistant. Delete it yourself from its page in **Settings** › **Devices & services**.

!!! note "Renaming"

    Renaming the remote in the controller's interface does not rename its device in Home
    Assistant. Rename it in Home Assistant too if needed.

!!! warning "One path at a time"

    If the controller's MQTT discovery is also turned on, the same remote appears twice in Home
    Assistant: one entity through the integration, one through MQTT. Choose one or the other, see
    [Triggers](../v3/home-automation/triggers.md#with-mqtt-discovery).
