---
fr_source: bd746da9602d
---

# Dashboard

This page covers the **Dashboard** screen, the one shown when the interface opens: the frame
around it, the room filter, and the cards that drive your groups and devices. The settings have
their own pages — see [Options](configuration/options.md), [Security](configuration/security.md) and
[Firmware](configuration/firmware.md).

---

<img class="on-glb" width="100%" src="img/tableau-de-bord-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="img/tableau-de-bord-1-sombre.webp#only-dark" />


## 1. Two layouts, depending on the screen width { #layouts }

The interface switches at **780 pixels** wide. This is not a setting: the window width decides,
and simply resizing it is enough to go from one layout to the other.

| | Wide screen | Narrow screen |
| --- | --- | --- |
| Top bar | visible | **hidden** |
| Sidebar | visible | **hidden** |
| Header in the page | hidden | **visible**, with the gear |
| Navigation | the sidebar | the gear |

!!! note "Note"

    On a narrow screen, the *Uptime* readout disappears with the top bar. This is why the
    [Firmware](configuration/firmware.md) tab shows it again at that width, and only at that one.

## 2. The top bar { #top-bar }

Three things, to the right of the logo.

* **Connection** — three badges, `WIFI`, `LAN` and `POE`. The one matching the mode really in use
    is highlighted; see [Connection](configuration/connection.md).
* **Uptime — Device** — how long the controller has gone without restarting.
* **Uptime — Network** — how long its connection has held. The two values differ as soon as the
    network has dropped then come back without the controller restarting: a gap between the two is
    therefore a hint of an unstable link.

## 3. The sidebar { #sidebar }

**Dashboard** at the top, then four folding groups — **System**, **Network**, **Somfy** and
**Radio** — which lead to the configuration pages.

At the bottom, two buttons:

* an **update** button, which only appears when a more recent version has been found; it opens
    the GitHub update window directly — see [Updating](configuration/update.md);
* `REBOOT`, which restarts the controller.

!!! note "Note"

    If the radio is turned off, the word **disabled** shows next to the **Radio** group. No
    command will go out as long as it stays so.

## 4. On a narrow screen { #narrow-screen }

The top bar and the sidebar disappear; a header takes their place in the page, with a **gear**
button on the right. It opens the **System › Options** page: a row of four icons — System,
Network, Somfy, Radio — then a second row for the sub-tab. The gear then turns into a **house**,
which takes you back to the dashboard.

<img class="on-glb" width="20%" src="img/tableau-de-bord-2-clair.webp#only-light" /><img class="on-glb" width="20%" src="img/tableau-de-bord-2-sombre.webp#only-dark" />
<img class="on-glb" width="20%" src="img/tableau-de-bord-3-clair.webp#only-light" /><img class="on-glb" width="20%" src="img/tableau-de-bord-3-sombre.webp#only-dark" />



The update warning, for its part, shows as a banner above the header, where the wide screen puts
it in the sidebar.

## 5. The early welcome page { #welcome-page }

As long as no room, no device and no group exists, the dashboard gives way to a welcome page: a
word of welcome, then four cards that each lead to the matching step — **Network**, **Radio**,
**System** and **Add a device**.

<img class="on-glb" width="100%" src="img/tableau-de-bord-4-clair.webp#only-light" /><img class="on-glb" width="100%" src="img/tableau-de-bord-4-sombre.webp#only-dark" />

!!! note "Note"

    This page **disappears for good** as soon as a room, a device or a group is created. It is not
    a tab: you cannot come back to it, and that is intended.

## 6. The room filter { #room-filter }

A strip of badges at the top of the dashboard, the first one called **Home**.

* **Home** shows everything.
* Another badge keeps only the devices **and groups** attached to that room.
* The two arrows on either side scroll the strip when it is wider than the screen.

If the chosen room holds no device, the dashboard shows *No devices are currently assigned to this
room*. A device is assigned to a room in [Devices](somfy/devices.md), and the rooms themselves in
[Rooms](somfy/rooms.md).

## 7. Group cards { #group-cards }

They are placed above the device cards.

| Item | What it shows |
| --- | --- |
| Room and name | the group's room, then its name |
| **Members** | the number of devices attached to the group |
| Buttons | **Up**, **My**, **Down** — sent to the whole group in a single frame |
| Sun | present only if the group is declared with a sun sensor |

A group card has no wind indicator, no position and no positioning window: a group addresses
several motors at once and sends back no state of its own. See [Groups](somfy/groups.md).

## 8. Device cards { #device-cards }

This is the central element of the screen. From top to bottom:

* the **handle**, on the left edge, with an arrow — it opens the positioning window
    ([The target position](#target-position)). The arrow turns over when the window is open;
* the device's **name**;
* the **icon**, which depends on the type and **fills up to the height of the current position**:
    it is the most immediate indicator on the screen;
* the **room**, then `Pos: 42%` and, if the device tilts, `Tilt: 39%`. These two values are not
    shown for 1-button gates or for dry contacts.

<img class="on-glb" width="500" height="186" src="img/tableau-de-bord-5-clair.webp#only-light" /><img class="on-glb" width="500" height="186" src="img/tableau-de-bord-5-sombre.webp#only-dark" />

### The command buttons { #command-buttons }

They are not the same depending on the device type.

| Type | Buttons shown |
| --- | --- |
| Most types | **Up**, **My**, **Down** |
| *Garage (1-button)*, *Gate (1-button …)*, *Dry Contact (1-button)* | a single wide **toggle** button |
| *Dry Contact (2-button)* | **Up** and **Down**, without **My** |

!!! tip "Tip"

    **The two-second long press has its own function.** On **Up** or **Down**, and only if the
    device tilts, it sends the **tilt** command instead of the movement. On **My**, it opens the
    window for setting [The My position](#my-position) — provided the device is stopped.

### The status bar, at the bottom of the card { #status-bar }

On the left, the indicators and the markers:

| Item | When it appears |
| --- | --- |
| **Wind** | only when the controller has received a wind alert. It **blinks** as long as it lasts. |
| **Sun** | only when the controller is in a sunny condition. |
| **My** | always: the stored position, or `---` if none is. |
| **My Tilt** | if the device tilts. |

On the right, the buttons:

| Button | Role |
| --- | --- |
| **Bulb** | present if the device controls a light; toggles its state. |
| **Sun** | present if the device has a sun sensor; turns its handling by the motor on or off. |
| Favorite icon | opens the window for setting [The My position](#my-position). |

!!! note "Note"

    The **Wind** and **Sun** indicators on the left are *received states*: they cannot be clicked.
    The **Sun** button on the right is a *command*. Two suns, two roles.

!!! tip "Tip"

    **These indicators light up although your device has no sensor?** They almost always come from
    the virtual remote. Its two boxes **Sun** and **Wind**, confirmed with the **Send** button, set
    these states on the selected device — whether it has a sensor or not, since simulating what a
    sensor would send is precisely what this page is for. To turn them off: go back to
    [Virtual remote](somfy/virtual-remote.md), untick both boxes and send again.

## 9. The two sliding windows { #sliding-windows }

Both come out of the card's edge and close at the next click elsewhere in the page.

### The target position { #target-position }

<img class="on-glb" width="500" src="img/tableau-de-bord-6-clair.webp#only-light" /><img class="on-glb" width="500" src="img/tableau-de-bord-6-sombre.webp#only-dark" />

Opened by the **handle** on the left edge. One or two sliders depending on the device: *Target
position*, and *Target tilt position* if it tilts. The command goes out **when the slider is
released**, not while it is being moved.

The percentage is followed by *Close* or *Open* depending on the direction declared for the
device: an awning is open when it is unrolled, so its display is reversed compared with a shutter.

!!! note "Note"

    This window **does not open** for single-button types or for dry contacts. These devices have
    no intermediate position: there would be nothing to set.

### The My position { #my-position }

<img class="on-glb" width="500" src="img/tableau-de-bord-7-clair.webp#only-light" /><img class="on-glb" width="500" src="img/tableau-de-bord-7-sombre.webp#only-dark" />

Opened by the favorite icon, or by a long press on **My**. The same sliders, but they command
nothing: they **save** the position the motor will then go to on a short press on **My**.

The confirm button changes depending on what you set: **Set "My" Position** as a rule, and
**Clear "My" Position**, in orange, as soon as the sliders are back on the value already stored.
The same button is therefore used to set and to remove.

!!! tip "Tip"

    **Your device already has a My position, which works from your physical remote, but the
    interface's My button does nothing?** That is normal. This position is stored **in the motor**,
    and the RTS protocol only transmits one way: nothing lets ESPSomfy-RTS read it. If you do not
    tell it that your My is at 45 %, it cannot guess — and as long as no value is saved, it
    **sends no frame**: the button has no effect, the motor does not move.

    Save it once here, with the sliders, and the interface's **My** button will behave like the
    one on your remote.

---

## Next step { #next-step }

* [Devices](somfy/devices.md) — creating a device, pairing it and attaching it to a room.
* [Groups](somfy/groups.md) — bringing several devices together under a single command.
* [Rooms](somfy/rooms.md) — organizing the dashboard.
* [Virtual remote](somfy/virtual-remote.md) — simulating a remote, and the two boxes that light
    the sun and wind indicators.
