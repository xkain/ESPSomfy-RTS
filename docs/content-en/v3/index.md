---
title: v3.x documentation
hide:
  - toc
fr_source: 60a5a20075ca
---

# v3.x documentation

This section covers the **v3.x and later** firmware line. For a device still on v2.x, see the
[v2.x documentation](../v2/index.md).

!!! tip "Start here"

    **[Getting started](getting-started.md)**: from the first power-up to the first device that
    obeys, in about twenty minutes, up to the dashboard. Each step links to its detailed page.

## 1. Installation { #installation }

The hardware, then the firmware.

<div class="grid cards" markdown>

-   :material-chip:{ .lg .middle } **[Components](../hardware/components.md)**

    ---

    The hardware needed to build a device yourself, board by board.

-   :material-toggle-switch-outline:{ .lg .middle } **[Motor control with GPIO](hardware/gpio-motor-control.md)**

    ---

    Drive a wired motor through relays, or a remote whose buttons are wired, from the board's
    pins.

-   :material-usb-flash-drive:{ .lg .middle } **[Web installer](../tools/web-installer.md)**

    ---

    **The recommended way**: writes the firmware to the ESP32 over the USB cable, from the
    browser.

-   :material-lifebuoy:{ .lg .middle } **[Fallback installer](../tools/esphome-installer.md)**

    ---

    If the first one does not work for you: web.esphome.io, step by step.

-   :material-swap-horizontal:{ .lg .middle } **[Moving from v2 to v3](migration.md)**

    ---

    Back up, flash, restore: migrating a device running v2.x.

</div>

## 2. Dashboard { #tableau-de-bord }

The main screen: the getting-started path while the interface is empty, then your groups and
devices as cards.

<div class="grid cards" markdown>

-   :material-home-outline:{ .lg .middle } **[Start page](start-page.md)**

    ---

    The top bar, the menu, and the path the interface shows while it is empty.

-   :material-view-dashboard-outline:{ .lg .middle } **[Dashboard](dashboard/index.md)**

    ---

    The group and device cards, the rooms column and the whole-house commands.

-   :material-gesture-tap:{ .lg .middle .rts-cat-equipement } **[The control window](dashboard/control-window.md)**

    ---

    What a card opens: the large drawing, the keys, the favorite positions.

-   :material-pencil-outline:{ .lg .middle } **[Customizing the dashboard](dashboard/customize.md)**

    ---

    The order of the cards and what they show.

-   :material-remote:{ .lg .middle .rts-cat-equipement } **[Virtual remote](dashboard/virtual-remote.md)**

    ---

    Control a device as with its real remote: long presses, **Prog**, simultaneous presses.

</div>

## 3. Home { #habitation }

What the device controls, sorted by room, and what it does on its own.

<div class="grid cards" markdown>

-   :material-home-city-outline:{ .lg .middle .rts-cat-systeme } **[Home](home/index.md)**

    ---

    Rooms, groups and devices on a single page.

-   :material-door-open:{ .lg .middle .rts-cat-piece } **[Rooms](home/rooms.md)**

    ---

    Organize the house by area.

-   :material-window-shutter:{ .lg .middle .rts-cat-equipement } **[Devices](home/devices/index.md)**

    ---

    Shades, curtains, garage doors, gates: guided
    [setup](home/devices/create.md), pairing, travel times, linked remotes.

-   :material-group:{ .lg .middle .rts-cat-groupe } **[Groups](home/groups/index.md)**

    ---

    Several devices under a single command.

-   :material-movie-open-outline:{ .lg .middle .rts-cat-scene } **[Scenes](home/scenes/index.md)**

    ---

    Several devices, each at its own position, in a single command.

-   :material-calendar-clock:{ .lg .middle .rts-cat-planning } **[Schedules](home/schedules/index.md)**

    ---

    The commands and scenes the device starts on its own, at a set time or at sunrise and
    sunset.

</div>

## 4. Home automation { #domotique }

<div class="grid cards" markdown>

-   :material-connection:{ .lg .middle .rts-cat-integ } **[Integration options](home-automation/index.md)**

    ---

    REST API, MQTT and Home Assistant: an overview.

-   :material-home-assistant:{ .lg .middle .rts-cat-integ } **[Home Assistant](home-automation/home-assistant/index.md)**

    ---

    The interface page that presents the integration and explains how to install it.

-   :material-server-network:{ .lg .middle .rts-cat-integ } **[MQTT](home-automation/mqtt/index.md)**

    ---

    Connecting the device to an MQTT broker, and the published topics.

-   :material-remote-tv:{ .lg .middle .rts-cat-integ } **[Triggers](home-automation/triggers.md)**

    ---

    A physical remote turned into an automation button, through Home Assistant or MQTT.

-   :material-api:{ .lg .middle .rts-cat-integ } **[REST API](home-automation/api.md)**

    ---

    Control the device with plain HTTP requests, from any home automation system.

-   :material-book-open-variant:{ .lg .middle .rts-cat-integ } **[Home Assistant integration](../home-assistant/index.md)**

    ---

    The services, entities, attributes and events exposed by the `espsomfy_rts_enhanced`
    integration, from discovery to known pitfalls.

</div>

## 5. Controller { #appareil }

<div class="grid cards" markdown>

-   :material-lan-connect:{ .lg .middle .rts-cat-systeme } **[Network](controller/network/index.md)**

    ---

    Wi-Fi or Ethernet, IP address, fallback network, and the
    [connection wizard](controller/network/connection-wizard.md).

-   :material-radio-tower:{ .lg .middle .rts-cat-systeme } **[Radio](controller/radio/index.md)**

    ---

    Reception, transmission, frame log and repeater; the
    [remote test](controller/radio/remote-test.md) and the
    [frequency scan](controller/radio/frequency-scan.md).

-   :material-shield-lock-outline:{ .lg .middle .rts-cat-systeme } **[Security](controller/security.md)**

    ---

    Protect access with a PIN code or a password.

-   :material-cog-outline:{ .lg .middle .rts-cat-systeme } **[Preferences](controller/preferences/index.md)**

    ---

    Language, time zone, location and appearance of the interface.

-   :material-memory:{ .lg .middle .rts-cat-systeme } **[System](controller/system/index.md)**

    ---

    Updates, backup, hardware and memory status, status LED, troubleshooting.

</div>

## 6. Maintenance { #maintenance }

<div class="grid cards" markdown>

-   :material-lifebuoy:{ .lg .middle } **[Rescue firmware](controller/system/rescue-firmware.md)**

    ---

    Regain control of a device whose interface no longer responds.

-   :material-console-line:{ .lg .middle } **[Web installer logs](../tools/web-installer.md#logs)**

    ---

    **First thing to try** when nothing answers over the network any more: everything the
    board writes on its serial port, timestamped.

-   :material-console:{ .lg .middle } **[Serial port logs](../tools/serial-logs.md)**

    ---

    **As a second resort**, with a classic serial monitor.

-   :material-backup-restore:{ .lg .middle } **[Restoring the system](controller/system/restore.md)**

    ---

    Bring back a configuration from a backup file.

-   :material-radio-off:{ .lg .middle .rts-cat-systeme } **[Radio troubleshooting](controller/radio/troubleshooting.md)**

    ---

    When devices do not obey, or obey badly.

</div>

## 7. Contributing { #contribuer }

Two contributions that do not require building the firmware, and building it for those who want
to: [Contributing](contribute/index.md).

<div class="grid cards" markdown>

-   :material-translate:{ .lg .middle } **[Creating a language pack](contribute/language-pack.md)**

    ---

    Translate the interface into a new language.

-   :material-draw:{ .lg .middle } **[Drawing a virtual remote](contribute/draw-a-virtual-remote.md)**

    ---

    Add a picture of your remote to the catalog.

-   :material-hammer-wrench:{ .lg .middle } **[Building the firmware](contribute/build.md)**

    ---

    Build the firmware yourself, to try a change or follow the `main` branch.

</div>

The [online tools](../tools/index.md) work with both lines.
