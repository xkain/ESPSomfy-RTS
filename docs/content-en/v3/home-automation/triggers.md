---
fr_source: dad54f7c5254
---

# Triggers

Do you have an RTS remote that no longer has a use in your home? It can now serve as a
**trigger**: start an automation, turn on a light, activate a scene…

The **Triggers** page lists the **listened remotes**. A listened remote is linked to **no
device** of the controller: ESPSomfy-RTS just picks up its presses, shows them in the interface
and passes them on to your home automation system.

!!! quote "Where the idea comes from"

    This feature was born from a suggestion by
    [Timothee-Lhuillier](https://github.com/Timothee-Lhuillier), on 29 October 2026, in the
    [Independant remote listener](https://github.com/xkain/ESPSomfy-RTS/issues/75) issue of the
    ESPSomfy-RTS repository. Thank you for this idea.

Presses arrive through two paths, your choice: the
[Home Assistant integration](#with-home-assistant), which receives them directly from the
controller, or [MQTT](#over-mqtt), which any home automation system can read (Home Assistant,
Jeedom, Node-RED…).

## Technical characteristics { #characteristics }

* **Capacity**: up to **14 listened remotes** per controller.
* **One press = one event**: a remote repeats the same frame as long as the button is held. The
    controller only keeps the first one, relying on the rolling code, and not on the time
    elapsed.
* **Sensors excluded**: frames from sun/wind sensors are not passed on.
* **Storage**: only the address and the name are saved. They are part of the
    [backup](../controller/system/backup-anatomy.md) and are restored with the
    **Listened remotes** option.

!!! info "To act on a press"

    On its own, the interface shows the presses but triggers nothing. You need the
    **ESPSomfy-RTS Enhanced** Home Assistant integration, or an MQTT client turned on and
    connected (see [MQTT](mqtt/index.md)).

!!! warning "Warning"

    **Listening does not block the frame.** If the remote also controls a motor, because it is
    paired with it, or a device of the controller, because it is linked to it, a press will move
    it as before. ESPSomfy-RTS points out this second case at capture and on the remote's tile:
    *“This remote also controls “…”: a press will move it.”*

## The page { #page }

![Triggers page](v3/img/declencheurs-page){ .on-glb }

The banner, on the left on a computer and at the top of the page on a tablet and a phone, counts
the listened remotes out of 14 and the free slots, and reminds you that *listening does not block
the frame*.

The list starts with the **Capture a remote** tile, grayed out when the 14 slots are taken. One
tile per listened remote follows:

| Item | What it shows or allows |
|---|---|
| **Name** | the name under which the remote appears in your home automation system. It is edited directly in the tile, 20 characters at most; empty, the address serves as the name. A new name is published again right away |
| **Last press** | the button pressed, under its radio name (`Up`, `Down`, `My`, `Prog`…), and the time of the press; *No press since startup* otherwise |
| **Signal** | the strength of the last signal received, in dBm: the closer the number is to zero, the better the reception. The bars are green above −70 dBm, orange down to −85, red below: at that level, a press may not be heard. A dash means no signal has been received yet |
| **Address** | the identity number the remote sends in each of its signals, which sets it apart from all the others. Each channel of a multi-zone remote has its own. It is also the one in the MQTT topic of its presses, `<root>/listeners/<address>/event` |
| `Stop listening` | removes the remote after confirmation; its MQTT discovery record is erased, but the device created by the Home Assistant integration has to be deleted by hand |

The tile of the last remote pressed is outlined in the accent color. When the remote also
controls a device of the controller, the tile says so in orange: *This remote also controls “…”:
a press will move it.* Everything applies right away, without saving.

!!! note "Note"

    The last press and the signal are held in the controller's RAM: they show as soon as the page
    opens, but start again from zero at each restart.

With no listened remote, the page shows *No remote is being listened to* and the
**Capture a remote** tile alone.

## Adding a remote { #add }

**Capture a remote** opens a **30-second** listening window: *Press a button on the remote*. Take
the remote, or select the zone you want on a multi-zone remote, and press any button. `Close`
stops listening.

![Capture a remote window, listening](v3/img/declencheurs-capture){ .on-glb }

| Result | What the window shows | What to do |
|---|---|---|
| *Remote recognized* | the protocol, the number of bits, the address and the signal, then a **Name** field: *This name will identify the remote in your home automation system.* | `Save`, or `Cancel` |
| *This remote is already listened to as “…”.* | the same information | `Listen to another` starts listening again |
| *No remote heard* | *Check its battery or move closer to the controller, then try again.* | `Retry` |

If the remote also controls a device of the controller, the window warns about it at capture.

Saving is refused, with an error message, when:

| Refusal | Reason |
|---|---|
| the list is **full** | the 14 slots are taken |
| the remote is **repeated** | the same remote cannot be both repeated and listened to (see [Repeater](../controller/radio/index.md#repeater)) |
| the address is that of a **device or group** of the controller | it is an address the controller transmits itself, not a physical remote |

## Using the presses { #use }

### With the Home Assistant integration { #with-home-assistant }

The **ESPSomfy-RTS Enhanced** integration receives the presses directly from the controller,
through the same connection as the device states: MQTT is not needed. Each listened remote
becomes a device there, attached to ESPSomfy-RTS and named as in the interface, with an
**`event`** entity (*button* class).

* The entity is born at the remote's **first press**, not at its capture: press a button once
    after adding it. It is then kept from one restart to the next.
* Each press brings it an event whose `event_type` is the one in the [table
    below](#over-mqtt), translated in Home Assistant, with the `rssi` and `address` attributes.
* `Stop listening` does not remove this device from Home Assistant: delete it yourself.

The Home Assistant side is detailed in [Listened remotes](../../home-assistant/listened-remotes.md).

The automation example of [MQTT discovery](#with-mqtt-discovery) also applies to this entity:
just replace `entity_id` with its own.

!!! warning "One path at a time"

    With the integration **and** MQTT discovery both on, the same remote appears twice in Home
    Assistant. Choose one or the other.

### Over MQTT { #over-mqtt }

At each recognized press, and as long as the MQTT client is connected, the controller publishes a
message on the topic:

```text
<root topic>/listeners/<address>/event
```

Its content is a small JSON, for example `{"event_type":"up","rssi":-62}`. It is **not retained**
by the broker: it is an event, not a state, and a subscriber that arrives afterwards must not
believe in a press. `rssi` is the strength of the signal received, in dBm. `event_type` says
which button was pressed:

| `event_type` | Button |
|---|---|
| `up`, `down`, `my` | Up, Down, My |
| `my_up`, `my_down`, `up_down`, `my_up_down` | simultaneous presses on two or three buttons |
| `prog` | PROG |
| `step_up`, `step_down` | step by step (tilting slats) |
| `sun_flag`, `flag` | sun mode on / off |
| `toggle` | toggle command |
| `favorite`, `stop` | Favorite and Stop of 80-bit remotes |

With a platform other than Home Assistant, just subscribe to this topic and filter on
`event_type`. The root topic is the one set on the [MQTT](mqtt/index.md#topics) page, and the
address is the one shown on the remote's tile. For the detail of what the controller publishes
otherwise, see [MQTT](mqtt/topics.md).

### With Home Assistant's MQTT discovery { #with-mqtt-discovery }

When **Publish discovery** is set to `Yes`, each listened remote also becomes an **`event`**
entity (*button* class), created by MQTT auto-discovery (see
[MQTT auto-discovery](mqtt/topics.md#auto-discovery)). It is attached to the ESPSomfy-RTS device
and carries the name given in the interface, or *"Telecommande &lt;address&gt;"* failing that.
Each press brings it an event with the same `event_type` and `rssi` as above.

To trigger an automation on a specific button, react to the entity's state change and filter on
`event_type`:

```yaml
triggers:
  - trigger: state
    entity_id: event.office
    not_to: unavailable
conditions:
  - condition: template
    value_template: "{{ trigger.to_state.attributes.event_type == 'up' }}"
actions:
  - action: scene.turn_on
    target:
      entity_id: scene.office_work
```

!!! tip "Tip"

    Filtering on `event_type` rather than a `to: up` trigger on the attribute is deliberate: two
    successive presses on the same button leave the attribute unchanged, while the entity's
    state changes at each event.

The discovery record is published under
`<discovery>/event/<controller identifier>_l<address>/config`. The controller's identifier is
part of this topic: if two controllers hear the same remote, each publishes its own entity
without overwriting the other's. A remote removed while MQTT was disconnected has its entity
erased at the next connection.
