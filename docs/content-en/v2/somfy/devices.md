---
fr_source: 46e9eebaab17
---

# Devices

A device is the "digital identity" of one of your motors: its radio address, its type, its travel
times. ESPSomfy-RTS needs it to talk to the motor **and** to stay in sync with your physical remotes,
because the RTS protocol never lets it query the motor.

---

<img class="on-glb" width="100%" src="../img/equipements-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/equipements-1-sombre.webp#only-dark" />

## 1. What to know before you start { #before-you-start }

| | |
| --- | --- |
| **Number of devices** | 30 at most |
| **Linked remotes** | 7 per device |
| **Radio address** | 24 bits, generated from the ESP32's MAC address |

!!! important "Important"

    **The motor never answers.** RTS only transmits one way: no motor confirms anything, and none
    says where it is. Everything the interface shows — position, percentage, movement in progress
    — is **computed** from the travel times you enter. Hence the importance of the next two
    chapters.

## 2. Creating the device { #create-device }

`ADD DEVICE` opens the sheet. Fill it in, then `CREATE`.

!!! note "Note"

    As long as you have not clicked `CREATE`, nothing is saved and the buttons of the preview area
    stay grayed out. The `PAIR`, `LINK REMOTE` and `SET ROLLING CODE` options only appear
    afterwards.

Once the device is created, `CREATE` becomes `SAVE` for your later changes.

### Identification and type { #identification }

* **Name** — up to 20 characters, any printable character.
* **Room** — puts the device in a room, **Home** by default. This is what feeds the
    [Dashboard](../dashboard.md) filter — see [Rooms](rooms.md).
* **Type** — sets the icon, the buttons available and the functions offered. Only blinds have a
    tilt, only garages have a light.

    | Icon | Name | Description | Functions |
    | :---: | :--- | :--- | :--- |
    | ![Roller Shade](hardware/img/type-roller) | **Roller shade** | Plain fabric that rises or lowers through a rotating top tube. | Up, Down, My |
    | ![Shutter](hardware/img/type-shutter) | **Shutter** | Curtain of articulated slats rolling up into a box. | Up, Down, My, Sun |
    | ![Blind](hardware/img/type-blind) | **Blind** | Slats linked by cords. Often includes a tilt mechanism. | Up, Down, My, Tilt, Sun |
    | ![Drapery Left](hardware/img/type-drapery-left) | **Drapery (left)** | Sliding rod that opens from right to left (fixed on the left). | Up, Down, My, Sun |
    | ![Drapery Right](hardware/img/type-drapery-right) | **Drapery (right)** | Sliding rod that opens from left to right (fixed on the right). | Up, Down, My, Sun |
    | ![Drapery Center](hardware/img/type-drapery-center) | **Drapery (center)** | Two-panel curtain opening from the center to the sides. | Up, Down, My, Sun |
    | ![Awning](hardware/img/type-awning){ width="60" } | **Awning** | Horizontal mechanism that unfolds to cover an area (terrace). | Up, Down, My, Sun |
    | ![Garage 1](hardware/img/type-garage1) | **Garage (1-button)** | Motor with a single cyclic function (Toggle). **Note:** prefer the 3-button version if possible. | Cycle, Light |
    | ![Garage 3](hardware/img/type-garage1) | **Garage (3-button)** | Garage door using separate commands: Open, Close and Stop. | Up, Down, My, Light |
    | ![Switch 1](v2/img/type-switch1) | **Dry contact** | RTS devices driving simple relays (alternating ON/OFF). | Cycle |
    | ![Switch 2](v2/img/type-switch1) | **Dry contact (2-button)** | Micro-receivers using one button to open and the other to close. | Up, Down |
    | ![Gate Left](hardware/img/type-gate-left) | **Gate (left)** | Controller where Up opens and Down closes. Leaf shown on the left. | Up, Down, My |
    | ![Gate Right](hardware/img/type-gate-right) | **Gate (right)** | Controller where Up opens and Down closes. Leaf shown on the right. | Up, Down, My |
    | ![Gate Center](hardware/img/type-gate-center) | **Gate (center)** | Two-leaf gate opening from the center to the sides. | Up, Down, My |

   > **Tip for garage doors:** even if your physical remote only has one button, try the
   > **Garage (3-button)** type. Most recent motors accept separate orders, which are far more
   > reliable for automation than a single toggle.

* **Protocol** — **RTS** (standard), **RTW** (ASA Motors in Europe), **RTV** (a variant tuned to
    433.92 MHz), or **IO-Relay** / **IO-Remote** for wired control, described in
    [Motor control with GPIO](../hardware/gpio-motor-control.md).
* **Bits** — **56-bit** or **80-bit**. Motors with a tilt wheel often use 80-bit.
* **Remote ID** — the 24-bit address of this device.

!!! note "Note"

    **Protocol** and **Bits** take by default what you set in
    [Configuring the radio](../radio/configure.md).

!!! warning "Warning"

    **Two absolute rules about the address.**

    It must be **unique** — among your devices, your groups, and the physical remotes in range. Two
    devices that share it respond to the same orders, and their rolling codes get mixed up.

    And it must **never change after pairing**: it is the one the motor has remembered. Changing it
    amounts to losing the link, which will have to be made again.

    *Since v2.6.1, the controller refuses an address already taken by another device or by a group.
    It does not know your physical remotes: for them, it is up to you to see to it.*

### The preview area { #preview-area }

<img class="on-glb" height="101" src="../img/equipements-2-clair.webp#only-light" /><img class="on-glb" height="101" src="../img/equipements-2-sombre.webp#only-dark" />

It lets you try your settings without leaving the sheet. The buttons are **grayed out** as long as
the device has not been created, and they only obey the **saved** values: after a change, click
`SAVE` before trying.

## 3. Travel times { #travel-times }

Everything is expressed in **milliseconds** — 1 s = 1000 ms. The default value is 10,000, that is
ten seconds.

* **Up Time / Down Time** — the length of a full travel, in each direction.
* **Tilt Type** — only appears for a **blind**:

| Type | What it is |
| --- | --- |
| **None** | No tilt mechanism. |
| **Tilt Motor** | A separate motor, driven by long presses. |
| **Integrated** | A single motor for tilt and lift: it tilts fully before lifting. |
| **Tilt Only** | Only the tilt can be driven. |
| **Euro Tilt** | Motors handling short and long presses. |

* **Step (80-bit only)** — the step of the tilt wheel, from 1 to 1000. It takes a few tries to
    find the ratio between lift and tilt.

<p align="center">
  <img class="on-glb" alt="Step Size setting" src="../img/equipements-3-clair.webp#only-light" /><img class="on-glb" alt="Step Size setting" src="../img/equipements-3-sombre.webp#only-dark" />
</p>

!!! important "Important"

    **Really time it, both directions separately.** The weight of the curtain makes going up slower
    than going down. Since the position shown is entirely computed from these two numbers, a rough
    value turns into a percentage that drifts with each movement.

## 4. The options { #options }

### Sensors { #sensors }

* **Sun Sensor** — shows a sun icon on the dashboard, to turn the motor's handling of the sun on or
    off.

      <img class="on-glb" width="471" src="../img/equipements-4-clair.webp#only-light" /><img class="on-glb" width="471" src="../img/equipements-4-sombre.webp#only-dark" />

* **Light Sensor** — for **Garage** types only, shows a bulb icon.

     <img class="on-glb" width="463" src="../img/equipements-5-clair.webp#only-light" /><img class="on-glb" width="463" src="../img/equipements-5-sombre.webp#only-dark" />

!!! note "Note"

    These two options invent nothing: they assume a physical sensor really is linked to the motor.
    And the sensor must also be linked to ESPSomfy-RTS for the interface to know what it triggered
    — see chapter 7.

### Direction and display { #direction-display }

* **Command** (reverse) — if the device goes down when you ask it to go up.
* **Position** (invert %) — by default **100 % = closed**, the Somfy convention. Tick it if you
    prefer the opposite.

!!! tip "Tip"

    Reversing the commands is a sticking plaster: if the motor goes down when told to go up, it is
    its own direction that should be corrected, on the motor. The box is there for the cases where
    that is not possible.

### Reliability { #reliability }

* **Frame repeats** — from **No Repeat** to **20 times**, one repeat by default.
* **Favorite** (simulate) — if the motor cannot store a My position, the controller simulates the
    stop by computing the travel time. This relies entirely on your travel times.

!!! important "Important"

    Only raise the repeats for a motor that misses orders — typically a battery motor, slow to wake
    up. **While it transmits, the controller does not listen**: each useless repeat is listening
    time lost, and your physical remotes go through this listening.

    A repeat extends the same frame, like a button held down: on a blind or external venetian
    blind, more than one repeat can turn the travel into a small slat-tilting step.

## 5. Pairing the motor { #pair-motor }

Pairing writes the ESPSomfy-RTS address into the motor's memory. It is exactly what you would do to
add a physical remote.

!!! important "Important"

    **The jog is your only indicator.** The motor sends back no confirmation: the only proof that a
    step succeeded is the brief back-and-forth movement, the "jog".

### The step-by-step procedure { #pairing-procedure }

1. **Start the wizard** with `PAIR`, under the device's preview area.

2. **Open the motor's memory**: on your original remote, hold the `PROG` button on the back until
    the jog, then `NEXT`. The motor stays in programming mode for about two minutes: you have time
    to carry on.

    <img class="on-glb" width="729" src="../img/equipements-6-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/equipements-6-sombre.webp#only-dark" />

3. **Send the pairing signal**: click `PROG` in the wizard. The motor makes a second jog: it has
    just saved the address. On some models, the button must be held down. **If it does not move,
    go no further**: go back to step 2. Otherwise, `NEXT`.

    <img class="on-glb" width="729" src="../img/equipements-7-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/equipements-7-sombre.webp#only-dark" />

4. **Confirm** with `PAIRING SUCCESSFUL`: the wizard closes and the `PAIR` button becomes `UNPAIR`.

    <img class="on-glb" width="729" src="../img/equipements-8-clair.webp#only-light" /><img class="on-glb" width="729" src="../img/equipements-8-sombre.webp#only-dark" />

!!! warning "Warning"

    **Do not confirm a movement that did not happen.** Pairing and unpairing are the **same
    command**: the motor switches from one state to the other. If you confirm wrongly, you no
    longer know which state it is in, and an unpairing will be needed to start over cleanly. A
    device that makes more than one jog has probably just been detached.

!!! note "Note"

    **Unpair** follows exactly the same procedure.

    **Range is almost never the problem**: when transmitting, the controller reaches much further
    than a Somfy remote. A pairing that
    fails most often comes from the motor's programming mode, closed too quickly.

### Expert mode { #expert-mode }

An **Expert Mode** switch at the top of the wizard removes the intermediate steps and gathers
everything on a single page: only `PROG`, `PAIRING SUCCESSFUL` and `CANCEL` remain. Useful when you
go through many devices in a row and already know how the jog works.

It is the same setting as in a group's pairing wizard — see [Groups](groups.md) — and it goes back
to guided mode when the page is reloaded.

<img class="on-glb" width="400" src="../img/equipements-9-clair.webp#only-light" /><img class="on-glb" width="400" src="../img/equipements-9-sombre.webp#only-dark" />

## 6. Linking your physical remotes { #link-remotes }

Without this, **the position shown becomes wrong as soon as someone touches a real remote**: the
controller has no way of knowing the motor has moved. Linking a remote means asking it to listen to
that address and update its calculation.

1. `LINK REMOTE` puts the interface into listening mode.
2. Press a button on the real remote — `UP` is the simplest.
3. The address is captured and the wizard closes by itself.

<img class="on-glb" width="828" alt="Screenshot_20260520_113543" src="../img/equipements-10-clair.webp#only-light" /><img class="on-glb" width="828" alt="Screenshot_20260520_113543" src="../img/equipements-10-sombre.webp#only-dark" />

A block then appears with the remote's address and rolling code.

!!! important "Important"

    **A group remote must be linked to each device it controls.** A Telis channel that drives four
    devices is linked four times, once per device — otherwise only the ones you linked will follow
    the display.

!!! note "Note"

    **7 remotes at most per device**, sensors included. To remove one, the red cross in the list of
    linked remotes.

<img class="on-glb" width="877" alt="Screenshot_20260520_113114" src="../img/equipements-11-clair.webp#only-light" /><img class="on-glb" width="877" alt="Screenshot_20260520_113114" src="../img/equipements-11-sombre.webp#only-dark" />

## 7. Linking a sensor { #link-sensor }

A sun or wind sensor — **Soliris**, **Eolis** — is linked like a remote, with the same
`LINK REMOTE`. It does not send button orders, but ESPSomfy-RTS intercepts its frames and deduces
the action from them: without the link, your interface will not know the awning has retracted for
safety.

The difficulty is getting it to transmit during the listening:

* spin the anemometer fast — a hair dryer or a leaf blower is enough;
* cover the sun sensor to simulate a change in brightness;
* briefly press its `PROG` button, if it has one.

## 8. Setting the rolling code { #rolling-code }

<img class="on-glb" width="800" src="../img/equipements-12-clair.webp#only-light" /><img class="on-glb" width="800" src="../img/equipements-12-sombre.webp#only-dark" />

Each command sent increments a counter by 1, on the controller side **and** on the motor side. This
is what prevents a recorded frame from being replayed.

!!! danger "Caution"

    **Only change this value if you know why.** If the code sent falls outside the small tolerance
    window the motor accepts, the motor ignores the command — and catching up often goes through a
    full reset of its memory.

    `SET ROLLING CODE` is mostly for **reading** the value, or restoring it after restoring a
    configuration on another module.

---

## Next step { #next-step }

* [Groups](groups.md) — controlling several devices with a single frame.
* [Dashboard](../dashboard.md) — the cards, the buttons and the positioning windows.
* [Virtual remote](virtual-remote.md) — transmitting without a physical remote.
