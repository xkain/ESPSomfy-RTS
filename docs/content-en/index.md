---
title: Home
template: home.html
hide:
  - toc
fr_source: 8886c7aaf068
---

## Which dashboard do you have? { #documentation }

Recognize yours to open the right documentation.

<div class="rts-lines">
  <a class="rts-line" href="v3/"><span class="rts-line__pic"><img src="assets/accueil/accueil-v3-clair.webp#only-light" alt=""><img src="assets/accueil/accueil-v3-sombre.webp#only-dark" alt=""></span><span class="rts-line__body"><span class="rts-line__eyebrow">Firmware 3.x</span><strong>v3 documentation</strong><span class="rts-line__desc">Firmware almost entirely rewritten, with a brand-new interface that goes much further than v2.</span><span class="rts-line__go">Open <svg viewBox="0 0 24 24"><path d="M5 12h14M13 6l6 6-6 6"/></svg></span></span></a>
  <a class="rts-line" href="v2/"><span class="rts-line__pic"><img src="assets/accueil/accueil-v2-clair.webp#only-light" alt=""><img src="assets/accueil/accueil-v2-sombre.webp#only-dark" alt=""></span><span class="rts-line__body"><span class="rts-line__eyebrow">Firmware 2.x</span><strong>v2 documentation</strong><span class="rts-line__desc">The legacy of rstrouse's firmware, with a slightly reworked interface.</span><span class="rts-line__go">Open <svg viewBox="0 0 24 24"><path d="M5 12h14M13 6l6 6-6 6"/></svg></span></span></a>
  <a class="rts-line" href="v3/migration/"><span class="rts-line__pic"><img src="assets/accueil/accueil-migration-clair.webp#only-light" alt=""><img src="assets/accueil/accueil-migration-sombre.webp#only-dark" alt=""></span><span class="rts-line__body"><span class="rts-line__eyebrow">From v2 to v3</span><strong>Move to v3</strong><span class="rts-line__desc">Schedules, scenes, rescue firmware… everything v3 adds, and your v2 backups remain compatible.</span><span class="rts-line__go">Open <svg viewBox="0 0 24 24"><path d="M5 12h14M13 6l6 6-6 6"/></svg></span></span></a>
</div>

## Get started in 4 steps { #get-started }

1. **[Gather the hardware](hardware/components.md)**: an ESP32, a CC1101 and 8 Dupont wires, no soldering.
2. **[Flash the firmware](tools/web-installer.md)**: from the browser, over the USB cable.
3. **[Connect to the network](v3/controller/network/connection-wizard.md)**: a wizard guides the Wi-Fi or Ethernet connection.
4. **[Add your devices](v3/home/devices/index.md)**: pairing, remotes, schedules.

<p class="rts-aside" markdown>
Prefer a controller that comes assembled and preconfigured? See the
[official enclosures](boitiers/index.md).
</p>

## Frequently asked questions { #faq }

??? question "Which firmware version do I have?"

    It is shown in the interface: under **Controller › System** on v3, under
    **System › Firmware** on v2. On 2.x.x,
    follow the [v2.x documentation](v2/index.md); on 3.x.x and later, the
    [v3.x documentation](v3/index.md).

??? question "Is my device compatible?"

    If it is **RTS** (and not io), yes. The models reported by users are
    listed on the [Compatible remotes](hardware/compatible-remotes.md) page
    ([details](faq/device-compatibility.md)).

??? question "Do my original remotes still work?"

    Yes: pairing amounts to adding one more remote. Link them so that the
    position shown stays right
    ([details](faq/remotes.md)).

??? question "A device does not respond"

    First check that the radio is running, then the pairing and the frequency
    ([what to do](faq/device-not-responding.md)).

??? question "An “ESPSomfyRTS” network appeared: what is the address 192.168.4.1?"

    It is your controller's **fallback access point**, which it opens when it cannot find
    your network. Connect to it, open `http://192.168.4.1`, and join your Wi-Fi
    ([details](faq/access-point.md)).

??? question "MQTT or Home Assistant integration?"

    With Home Assistant, the dedicated integration; with another system, MQTT
    ([comparison](faq/mqtt-or-home-assistant.md)).

[All the questions](faq/index.md) · [Get help](help/index.md)

## Home Assistant { #home-assistant }

A dedicated integration recognizes your devices as native Home Assistant covers.
[Install the integration](home-assistant/installation.md#marketplace) ·
[Integration documentation](home-assistant/index.md)

## Going further { #going-further }

<div class="grid cards" markdown>

-   :material-console-line:{ .lg .middle } **[Web installer logs](tools/web-installer.md#logs)**

    ---

    Read what the board says when nothing answers over the network any more.
    Failing that, the [serial port](tools/serial-logs.md) with a classic monitor.

-   :material-map-marker-outline:{ .lg .middle } **[Geolocation](tools/geolocation.md)**

    ---

    The GPS coordinates for schedules at sunrise and sunset.

</div>

## Report a mistake { #about }

A mistake, a dead link, a confusing explanation? Report it by opening an
[issue](https://github.com/xkain/ESPSomfy-RTS/issues): that is what moves this
documentation forward. To discover the project, see the [overview](../../).
