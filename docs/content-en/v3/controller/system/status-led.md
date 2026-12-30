---
fr_source: 9ec02a49996a
---

# Status LED

The status LED is an LED the controller lights up to show what it is doing, without opening the
interface: a short flash at each command sent or each radio frame, and the signal of the
[three power cuts](rescue-firmware.md#three-power-cuts) at startup.

It is set from the **System status** tab of the **Controller › System** page (see
[System](index.md#status)): the **Status LED** line, whose chip says whether it is active, opens
the settings window.

![Status LED window](v3/img/systeme-fen-led){ .on-glb }

## At the top of the window { #top }

The left column (the banner, on a phone) sums up the saved state and lets you try the LED:

| Item | What it shows or allows |
|---|---|
| **Preview** | a dot in the colors of the setting shown: green for a plain LED, the activity color for an RGB LED, off if the indicator is disabled |
| `Test the LED` | makes the LED blink with the settings shown, without saving them, see [Test the LED](#test-the-led) |
| **LED** | `Enabled` or `Disabled`, with the saved pin and LED type |

## Which LED? { #which-led }

The indicator can be:

- **the LED built into your ESP32 board**: many boards carry one, wired to a GPIO pin. The
  **Board model** presets cover several of them;
- **an LED you add yourself** on a free pin, with its resistor;
- **an addressable RGB LED** (WS2812 type), built into some boards or added by you: the color of
  its flashes is then set in the same window, see [Type and colors](#type-and-colors).

The power LED, the one that lights up as soon as the board is powered, is not wired to any pin:
the firmware cannot drive it. If your board only has that one, add an LED.

## Which settings apply? { #box-or-generic }

On a generic ESP32 board, you set the LED yourself: the [LED](#led), [LED pin](#led-pin) and
[Type and colors](#type-and-colors) sections describe how.

## LED { #led }

**Status LED**: `Yes` / `No` turns the indicator on or off completely. Switching to `Yes` without
having chosen a pin yet sets the **Board model** to "Choose a board or GPIO…", which **blocks
saving** until a choice has been made: the interface never assigns an arbitrary GPIO. Choosing
**None / disabled** in the list sets the switch back to `No`.

## LED pin { #led-pin }

The **Board model** list offers presets for common boards. It only shows those for your
controller's chip:

| Board | Chip | Pin | Type | Wiring |
|---|---|---|---|---|
| WT32-ETH01 | ESP32 | GPIO5 | plain LED | active low |
| ESP32-D1 mini | ESP32 | GPIO2 | plain LED | active high |
| XIAO ESP32-S3 | ESP32-S3 | GPIO21 | plain LED | active low |
| ESP32-S3 Zero | ESP32-S3 | GPIO21 | RGB LED | GRB or RGB order, depending on the board |
| ESP32-C6-Zero | ESP32-C6 | GPIO8 | RGB LED | RGB order |
| XIAO ESP32-C6 | ESP32-C6 | GPIO15 | plain LED | active low |

A preset sets the pin, the LED type and its wiring: you do not need to know them. Only the
**Color order** of an RGB LED stays visible, because it can vary between two units of the same
board: the ESP32-S3 Zero exists in both orders, and its preset offers `GRB`.

**Set manually (advanced user)** shows instead a **GPIO** field (with its `−` and `+` buttons), a
red warning and the **I have checked my wiring, pin by pin.** switch: as long as it is not on
`Yes`, a pin chosen by hand is neither tested nor saved.

!!! danger "A wrong pin can lock up or damage the board"

    A pin already wired to another component (flash, Ethernet, radio…) can keep the controller
    from starting, or be damaged if two components drive it at the same time. Compare each pin
    with the manufacturer's documentation.

A warning shows if the GPIO typed is **12** on an original ESP32: it is a *strapping* pin (see
[Components](../../../hardware/components.md)), which can prevent a restart. A pin already in use,
by the radio for example, is refused with a message that names its owner, presets included: the
WT32-ETH01 offers pin 5, which is also the radio's default CSN pin.

## Type and colors { #type-and-colors }

With a preset, the LED type follows from the board: this block only shows for an RGB LED, with the
**Activity color** and the **Color order**. The other settings require **Set manually**.

| | Plain LED | RGB LED |
|---|---|---|
| Component | ordinary LED, turned on or off by the GPIO level | addressable WS2812-type LED, driven by a digital frame |
| Wiring setting | **Active-low LED** | **Color order** |
| Color | the LED's own, not adjustable | **Activity color**, your choice |
| At rest | off | off |

### Plain LED { #plain-led }

A classic two-pin LED, of a single color, or the LED built into most ESP32 boards. The firmware
turns it on or off by changing the GPIO level, and sets nothing else.

![Type and colors, plain LED](v3/img/temoin-led-simple){ .on-glb }

**Active-low LED**: `Yes` if your LED lights up when the GPIO is low. This is the case of many
built-in LEDs, wired between the pin and the power supply. If the LED stays on all the time and
goes off during a flash, this is the setting to flip: `Test the LED` checks it right away.

### RGB LED { #rgb-led }

An addressable LED (WS2812, NeoPixel…), recognizable by its three or four legs and the tiny chip
visible inside. It receives a digital frame that gives it its exact color, which lets you choose
the color of the flashes. It is built into some recent boards, such as the ESP32-C6-Zero and the
ESP32-S3 Zero.

![Type and colors, RGB LED](v3/img/temoin-led-rgb){ .on-glb }

**Activity color**: the color of the flashes that signal a command or a radio frame. It is a
preference, not wiring: it stays adjustable with a preset. Brightness is deliberately limited so
as not to dazzle; at rest, the indicator stays off.

**Color order**: `GRB` or `RGB`. The protocol of these LEDs does not say in which order the
component expects its colors. The standard is `GRB`, but some boards are wired in `RGB`. To
check it, choose a pure red and click `Test the LED`: if it flashes green, change the order. White
and blue show nothing, they are the same in both orders.

!!! note "An RGB LED lights up blue at startup"

    During the [three power cuts](rescue-firmware.md#three-power-cuts) window, an RGB LED lights
    up **blue**, whatever activity color is chosen. This color is not adjustable: it is the only
    visual feedback available when nothing else responds, and it sets this phase apart from
    normal operation at a glance.

## Radio activity { #radio-activity }

**Radio activity indicator**: `Yes` / `No`. On `Yes`, the LED blinks briefly at each RTS frame
transmitted or received by the controller, including those of neighbors' remotes picked up within
range of the antenna. In a dense radio environment, the blinking can therefore be more frequent
than expected.

!!! note "Another setting lights this same indicator"

    Each device or group has its own **LED feedback** option (see
    [Devices](../../home/devices/index.md) and [Groups](../../home/groups/index.md)), which makes
    this LED blink at each command sent from the interface, independently of the radio activity
    indicator.

## Test the LED { #test-the-led }

`Test the LED` checks a setting **before saving it**: the LED blinks **three times** (about two
seconds), then returns to its normal state. The test uses **exactly what is shown**: the pin (or
the preset), the LED type, active low, the activity color and the color order. Nothing is saved:
adjust, test again, and only save once the LED is right.

It is the fastest way to know whether active low is right (the LED must blink, not stay on),
whether the color shows properly, and whether the color order is correct.

!!! tip "If the test does not start"

    The test refuses to start, with a message at the top of the window, when:

    - no board or GPIO has been chosen ("Pick a board model or set the GPIO manually before
      applying.");
    - the GPIO typed does not exist on this board;
    - with **Set manually**, **I have checked my wiring, pin by pin.** is not on `Yes`;
    - the GPIO is **already in use**: the message names its owner.

    The button then stays grayed out for about **2 seconds**, the length of the test. During the
    test, the indicator's usual flashes are suspended: they resume at the end.

## Saving { #save }

The window's footer reminds you that **nothing is saved before `Save`**. `Save` stays grayed out
as long as nothing has changed; `Cancel` closes the window without keeping anything. A saved pin
or wiring applies **immediately**, without a restart: the old pin is released cleanly.

As soon as a pin is configured here, the indicator also shows the signal of the power cuts that
lead to the rescue firmware: see [Three power cuts](rescue-firmware.md#three-power-cuts).
