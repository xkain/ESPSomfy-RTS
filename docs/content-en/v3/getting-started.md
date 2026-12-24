---
fr_source: f74ffe05499e
---

# Getting started

From the first power-up to the first device that obeys, in about twenty minutes, up to the
dashboard.
This page sticks to the essentials; each step links to its detailed page.

<figure style="width:100%;">
  <iframe src="https://www.youtube-nocookie.com/embed/uEuXM2tpoa4?hl=en&amp;cc_load_policy=1&amp;cc_lang_pref=en" title="Video: getting started with ESPSomfy-RTS v3" loading="lazy"
    referrerpolicy="strict-origin-when-cross-origin" allow="encrypted-media; fullscreen; picture-in-picture" allowfullscreen
    style="display:block; width:100%; aspect-ratio:16/9; border:0; border-radius:.4rem;"></iframe>
  <figcaption>The same steps on video, from the access point to the first shutter (9 minutes, in French with
  English subtitles).</figcaption>
</figure>

**Before you start**, you need:

* the controller, with the firmware installed (see the [web installer](../tools/web-installer.md));
* a phone or a computer with Wi-Fi;
* the name and password of your Wi-Fi network, or an Ethernet cable plugged into your router;
* a Somfy RTS remote that already controls the device to add.

## 1. Connect to the controller { #connect }

On its very first start, the controller is on no network: it opens **its own Wi-Fi network**,
the [access point](../help/access-point.md).

1. On your phone or computer, join the **ESPSomfyRTS** Wi-Fi network. It is open, with no
   password.
2. Open **`http://192.168.4.1`** in a browser.

The **connection wizard** shows up on its own: *Welcome!* The left column reminds you that you are
connected directly to the controller.

![Connection wizard, open on the access point](v3/img/premiers-pas-assistant){ .on-glb }

## 2. Join it to your network { #network }

The wizard has three steps.

1. **Connection**: choose `Wi-Fi` (*Most common*); if the controller is wired, `Ethernet` or
   `Ethernet + fallback Wi-Fi` (*Cable first, Wi-Fi if the cable stops responding.*).
2. **Network**: tap your network in the list, type its password (*Your router’s, often printed
   underneath it.*), and give the controller a name if you like. Then `Save and connect`.

    ![Connection wizard, Wi-Fi settings](v3/img/assistant-connexion-wifi){ .on-glb }

3. **Done**: the controller joins your network and its own Wi-Fi disappears, which is normal.
   Note the address shown, `http://<name>.local`.

    ![Connection wizard, Done step](v3/img/assistant-connexion-done){ .on-glb }

Reconnect your phone or computer to your usual network, then open that address. If it does not
answer, look for the controller in your router's list of connected devices and open the IP
address the router gave it.

To go further: [Connection wizard](controller/network/connection-wizard.md).

## 3. The start page { #start-page }

On your network, the interface opens on the **start page**: *Ready to start? Follow the guide.* Its
four cards are the setup steps; the first one, **Connect**, is already **Done**. The big button
always leads to the next step.

![Start page, network done](v3/img/premiers-pas-accueil-1){ .on-glb }

To go further: [Start page](start-page.md).

### Set your preferences { #preferences }

`Set your preferences` opens **Preferences**, **Language & region** tab. Two settings are enough
to start:

* **Time zone**: your region's, which sets the time of schedules;
* **Geographic position**: latitude and longitude of your home, for schedules at sunrise or
  sunset. The easiest way: `Location via GitHub assistant`, then your town.

Then `Save`. The language is set here too; the theme and color, in the **Appearance** tab,
whenever you like.

![Preferences, Language & region tab](v3/img/preferences-region){ .on-glb }

To go further: [Preferences](controller/preferences/index.md#region).

### Set up the radio { #radio }

`Set up the radio` opens **Radio**.

On a home-made build, the radio is **disabled** on first start, until the wiring is checked.

1. **Hardware** tab: choose the **Board model**. A known board fills in the pins by itself.
2. **Check that these pins match your wiring** of the CC1101 module: SCK, CSN, MOSI, MISO, TX
   and RX. Each board's pinout is described in
   [Pin configuration](../hardware/components.md#pin-configuration). A wrong pin
   keeps the radio from starting.
3. In the banner, **Radio module**: `Yes`, then `Save`. The banner shows *Radio is enabled*. If
   it stays disabled, see [radio troubleshooting](controller/radio/troubleshooting.md).

![Radio, Hardware tab, radio still disabled](v3/img/premiers-pas-radio){ .on-glb }

To go further: [Radio](controller/radio/index.md#hardware).

### Are your remotes recognized? { #remote-test }

A remote may transmit slightly off the factory frequency. Before adjusting anything, check
whether the controller hears yours properly.

1. **Reception** tab, **Reception wizard** tile: `Test my physical remotes`.
2. Gather all your remotes, then `Start`.
3. For each one, a **short press** on any button, close to the controller. The wizard says
   whether it is recognized, with its ID and its signal, then asks if there is another one.

![Remote test: one remote recognized, another outside the listening window](v3/img/radio-fen-test-2){ .on-glb }

At the end, the tile sums up the result:

* *All your remotes are recognized* — *No adjustment needed.*: there is nothing to set on the
  frequency side, move on;
* *Some remotes need an adjustment*: the wizard measured their frequency and proposes a
  setting; `See the proposed settings`, then accept it;
* *A remote is not recognized*: see the [remote test](controller/radio/remote-test.md) and
  [radio troubleshooting](controller/radio/troubleshooting.md).

![Radio, Reception tab: all remotes are recognized](v3/img/premiers-pas-reception){ .on-glb }

To go further: [Remote test](controller/radio/remote-test.md).

## 4. Add your first device { #first-device }

Back on the start page, with the radio running, the big button becomes `Add my first device` and
opens the wizard. The preferences card can stay *Recommended*: it blocks nothing.

![Start page, ready for the first device](v3/img/premiers-pas-accueil-3){ .on-glb }

1. **Describe the device**: choose its type (roller shade, awning, garage door…), then
   `Yes, listen to my remote` and press a key on its remote: *Remote recognized*. Leave the box
   *Link it to this device, so its presses update the displayed position* checked: the remote is
   then **linked**. Give the device a name and, if you like, a room. `Create the device`.

    ![Wizard, creation page](v3/img/equipements-assistant-creer){ .on-glb }

    !!! tip "Why link the remote"

        An RTS motor never says where it is: ESPSomfy-RTS works out the device's position from
        the commands it sends itself. A press on an unlinked remote escapes it, and the
        displayed position becomes wrong: on the dashboard, in Home Assistant, and for a
        schedule that targets a percentage. Once linked, the remote is listened to: each press
        updates the position. It keeps controlling the device exactly as before.

2. **Pairing**: on the remote, hold the **Prog** key (often on the back) until the device makes
   a short back-and-forth movement, then `It moved back and forth`. Then hold the on-screen
   **Prog** button for about a second: the device moves back and forth again. It now recognizes
   ESPSomfy-RTS.

    ![Wizard, Pairing step](v3/img/equipements-assistant-appairage){ .on-glb }

3. **Direction**: `▲ Up` (`▲ Open` or `▲ Retract` depending on the type), then say what it did.
   `The opposite` fixes the direction. For a garage door or a one-button gate, the step becomes
   **Command test**, with `Operate`.

    ![Wizard, Direction step](v3/img/equipements-assistant-etape-sens){ .on-glb }

4. **Travel time**: with the device fully closed, `Start`, then click as soon as it reaches its
   end stop; same thing the other way. These times let the controller show its position.

    ![Wizard, Travel time step](v3/img/equipements-assistant-etape-course){ .on-glb }

5. **Options**: answer the last questions (favorite position, sun sensor…), then `Finish`.

Each step is saved as soon as it is done: `Finish later` loses nothing.

To go further: [Creating a device](home/devices/create.md),
[Pairing](home/devices/pairing.md),
[Travel time and slats](home/devices/calibration.md),
[Linked remotes](home/devices/edit.md#remotes).

## 5. Getting to know it { #first-steps }

### Test your device { #test }

Once the wizard is closed, the device exists. Open its page: **Home** page, expand *Not sorted
yet*, then click its name. The page's banner draws it at its current position and carries its
commands: **Open**, **My** and **Close** (or **Operate** for a garage door or a one-button gate).

Press **Open** or **Close** and watch the device: **if it moves, you are done.** The drawing
follows the movement.

![Device page, with its commands in the banner](v3/img/premiers-pas-fiche){ .on-glb }

If it does not move: redo the [pairing](home/devices/pairing.md) from the page's **Settings**
tab, **Pairing** row; if it goes the wrong way, the **Direction** row reverses it. See also
[radio troubleshooting](controller/radio/troubleshooting.md).

To go further: [Editing a device](home/devices/edit.md).

### The Home page { #home }

The **Home** page, in the menu, gathers everything the controller drives. Your first device
waits there under **Not sorted yet**.

![Home page, the first device not sorted yet](v3/img/premiers-pas-habitation){ .on-glb }

* At the top, the `Add device`, `Add group` and `Add room` blocks create another device, a group
  or a room.
* Creating your rooms is optional; the dashboard then groups your devices room by room.
* Clicking an item opens its page.

To go further: [Home](home/index.md).

### The dashboard { #dashboard }

As soon as the first device is created (or the first room, or the first group), the
**dashboard** replaces the start page. This is where you will control things day to day: each
device has its card, with its drawing, its state and its commands, and the header controls the
whole house in one move. Clicking the card opens its [control window](dashboard/control-window.md):
the large drawing, a slider to aim at a position, and favorites.

![Dashboard with the first device and its control window](v3/img/premiers-pas-tableau-de-bord){ .on-glb }

To go further: [Dashboard](dashboard/index.md).


## What next { #next }

Your setup is running. Depending on what you want:

| You want to | Where |
|---|---|
| Sort your devices by room, add more | [Home](home/index.md) |
| Control several devices in one move | [Groups](home/groups/index.md) |
| Open at sunrise, close in the evening | [Schedules](home/schedules/index.md) |
| Control from Home Assistant | [Home Assistant](home-automation/home-assistant/index.md) |
