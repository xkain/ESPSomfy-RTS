---
fr_source: d1c1c021db75
---

# Motor control with GPIO

A device can be driven by the controller's **pins** rather than by radio: relays wired to a wired
motor (`IO-Relay`), or the keys of an opened, wired remote (`IO_Remote`), for a motor whose radio
protocol is not supported. A device wired this way is controlled like the others: dashboard,
groups, scenes, schedules, linked remotes, MQTT and Home Assistant.

!!! important "Nothing to do with io-homecontrol"

    `IO-Relay` and `IO_Remote` are names internal to ESPSomfy-RTS. They have no link with the
    **Somfy io-homecontrol** radio protocol, which ESPSomfy-RTS does not drive: only RTS is
    supported.

## Choosing the protocol { #protocol }

The creation page only offers the radio protocols. Create the device normally, then, on its
page, **Settings** tab, [Communication](../home/devices/edit.md#communication) section, set
**Protocol** to `IO-Relay` or `IO_Remote`. The **Up**, **My** and **Down** pins show depending on
the protocol and the type, and the **Pairing** step disappears from the setup: there is no radio
to pair.

![Communication section of a device switched to IO-Relay](v3/img/gpio-io-relay){ .on-glb }

The [travel times](../home/devices/calibration.md) still need measuring: they tell the controller
when to release the pin, especially for a motor without end stops.

## IO-Relay: wired relays { #io-relay }

The controller holds a pin active for as long as the movement lasts, and releases it on arrival.

| Device type | Pins | What the controller does |
|---|---|---|
| Shade, shutter, curtain, gate… | **Up**, **Down** | **Up** active during a rise, **Down** during a descent, none when stopped. Never both at once |
| **Switch (2 buttons)** | **Up**, **Down** | **Up** active when the switch is on, **Down** when it is off: one of the two always is |
| **Switch (1 button)** | **Down** | active as long as the switch is on |

In **Pulse** mode (see [Contact](../home/devices/edit.md#contact)), a switch releases its pin by
itself after the set duration, from 50 to 10,000 ms.

An active pin is **high** (3.3 V). Many off-the-shelf relay modules switch on **low**: for them,
set **Low-level trigger** to `Yes`, otherwise the relay stays closed at rest and opens during the
command.

## IO_Remote: a wired remote { #io-remote }

The controller simulates a press on the wanted key: it activates the matching pin for a moment
(200 ms per repeat of the command), then releases it.

| Device type | Pins |
|---|---|
| Shade, shutter, curtain, gate… | **Up**, **My**, **Down** |
| **Switch (2 buttons)** | **Up**, **Down** |
| **1-button** garage door or gate, **Switch (1 button)** | **Down** only |

The remote can still be used by hand, but the controller knows nothing about it: a device
controlled that way from its remote no longer has a correct position in the interface. For a
reliable position, control it through ESPSomfy-RTS.

Many remotes run on power from the controller's 3.3 V pin. Each pin connects to one side of the
key it replaces; the exact wiring depends on the remote, look it up for your model before opening
yours.

## Refused pins { #pins }

Saving is refused if a pin:

* cannot be used as an output: on an ESP32, GPIO 6 to 11, tied to the flash memory, and GPIO 34
  to 39, input only; GPIO 16 and 17 on a board with PSRAM;
* is already taken by the radio, when it is enabled, or by the Ethernet board, in Ethernet mode;
* is already taken by another device;
* is used twice by the same device: **Up**, **Down** and **My** must be different.

## Related pages { #related }

* [Editing a device](../home/devices/edit.md#communication)
* [Creating a device](../home/devices/create.md)
* [Components](../../hardware/components.md)
