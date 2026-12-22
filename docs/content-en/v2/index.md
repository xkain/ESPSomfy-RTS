---
title: v2.x documentation
hide:
  - toc
fr_source: 447685160351
---

# v2.x documentation

This section covers the **v2.x** line of the firmware, from version 2.5.x to 2.6.6 — the one that
runs on the controllers in service today.

!!! tip "In which order to read?"

    The sections below follow the order of a new installation: you prepare the hardware, connect
    the controller to the network and the radio, declare the devices, set up the system, then link
    everything to home automation.

## 1. Hardware { #hardware }

Build your own controller.

<div class="grid cards" markdown>

-   :material-chip:{ .lg .middle } **[Components](../hardware/components.md)**

    ---

    The hardware needed to build an ESPSomfy-RTS controller yourself, board by board.

-   :material-toggle-switch-outline:{ .lg .middle } **[Motor control with GPIO](hardware/gpio-motor-control.md)**

    ---

    Wiring buttons and physical controls to the board's pins.

</div>

## 2. Installation { #installation }

Writing the firmware to the board, and starting it for the first time.

<div class="grid cards" markdown>

-   :material-usb-port:{ .lg .middle } **[Installation guide](installation/guide.md)**

    ---

    [Choosing the right image](installation/guide.md#download-image),
    [flashing over USB](installation/guide.md#flash-usb) and
    [starting up](installation/guide.md#first-startup) — including
    [when coming from the rstrouse firmware](installation/guide.md#from-rstrouse).

</div>

## 3. Dashboard { #dashboard }

The interface's home screen, where you control your devices.

<div class="grid cards" markdown>

-   :material-view-dashboard-outline:{ .lg .middle } **[Dashboard](dashboard.md)**

    ---

    The interface's home screen:
    [the device cards](dashboard.md#device-cards) and
    [the two sliding windows](dashboard.md#sliding-windows).

</div>

## 4. Network { #network }

Connecting the controller to your network, over Wi-Fi or Ethernet.

<div class="grid cards" markdown>

-   :material-wifi:{ .lg .middle } **[Connection](configuration/connection.md)**

    ---

    *Network* tab — connecting over
    [Wi-Fi](configuration/connection.md#use-wifi) or
    [Ethernet](configuration/connection.md#use-ethernet),
    and [what to do if the connection
    fails](configuration/connection.md#wifi-not-joining).

-   :material-ip-network-outline:{ .lg .middle } **[DHCP and static IP](configuration/dhcp-static-ip.md)**

    ---

    Giving the controller an address that no longer changes, by
    [DHCP reservation](configuration/dhcp-static-ip.md#dhcp-reservation)
    or with a
    [static IP](configuration/dhcp-static-ip.md#static-ip).

</div>

## 5. Radio { #radio }

Tuning the radio, and reading what it receives.

<div class="grid cards" markdown>

-   :material-radio-tower:{ .lg .middle } **[Configuring the radio](radio/configure.md)**

    ---

    [GPIO assignment](radio/configure.md#gpio-assignment) and
    [frequency tuning](radio/configure.md#tuning), with a
    concrete case when
    [some devices do not respond](radio/configure.md#example-6-of-8).

-   :material-text-box-search-outline:{ .lg .middle } **[Radio logs](radio/logs.md)**

    ---

    Reading the frames received,
    [identifying the protocol](radio/logs.md#identify-protocol)
    of your motors and [troubleshooting the radio](radio/logs.md#troubleshooting).

-   :material-sine-wave:{ .lg .middle } **[Frequency scan](radio/frequency-scan.md)**

    ---

    Measuring the real frequency of a remote.

</div>

## 6. Somfy RTS management { #somfy }

Creating your installation, linking motors and remotes.

<div class="grid cards" markdown>

-   :material-floor-plan:{ .lg .middle } **[Rooms](somfy/rooms.md)**

    ---

    Organizing and dividing your home into zones.

-   :material-window-shutter:{ .lg .middle } **[Devices](somfy/devices.md)**

    ---

    Adding your devices (blinds, gates, garage doors…), and handling
    [pairing](somfy/devices.md#pair-motor),
    [remotes](somfy/devices.md#link-remotes)
    and the [rolling code](somfy/devices.md#rolling-code).

-   :material-group:{ .lg .middle } **[Groups](somfy/groups.md)**

    ---

    Bringing several devices together behind a single command.

-   :material-signal-distance-variant:{ .lg .middle } **[Repeaters](somfy/repeaters.md)**

    ---

    Extending the range of the radio signal.

-   :material-remote:{ .lg .middle } **[Virtual remote](somfy/virtual-remote.md)**

    ---

    Simulating a physical transmitter from the interface.

</div>

## 7. System { #system }

Hostname, security, firmware and updates.

<div class="grid cards" markdown>

-   :material-cog-outline:{ .lg .middle } **[Options](configuration/options.md)**

    ---

    *System* tab — hostname, time zone, language and look of the interface.

-   :material-lock-outline:{ .lg .middle } **[Security](configuration/security.md)**

    ---

    Protecting access with a PIN or a password, and choosing
    [the scope of protection](configuration/security.md#secure-config-only).

-   :material-chip:{ .lg .middle } **[Firmware](configuration/firmware.md)**

    ---

    The controller's status,
    [updates](configuration/firmware.md#updates) and
    [backup and restore](configuration/firmware.md#backup-restore).

-   :material-update:{ .lg .middle } **[Updating](configuration/update.md)**

    ---

    [The files of a release](configuration/update.md#release-files),
    the [update from GitHub](configuration/update.md#github-update)
    and [moving between v2.x.x and v3](configuration/update.md#v2-to-v3).

</div>

## 8. Integrations and home automation { #integrations }

Connecting your devices to your servers and applications.

<div class="grid cards" markdown>

-   :material-transit-connection-variant:{ .lg .middle } **[Integrations](integrations/index.md)**

    ---

    [Overview](integrations/index.md#connectivity)
    of the services to other systems, and
    [the REST interface](integrations/index.md#rest-api).

-   :material-swap-horizontal:{ .lg .middle } **[MQTT](integrations/mqtt.md)**

    ---

    [Published topics](integrations/mqtt.md#published-topics),
    [subscribed topics](integrations/mqtt.md#subscribed-topics)
    and
    [auto-discovery](integrations/mqtt.md#auto-discovery).

-   :material-home-assistant:{ .lg .middle } **[Home Assistant](../home-assistant/index.md)**

    ---

    [Installation through the Marketplace (formerly HACS)](../home-assistant/installation.md#marketplace)
    of the dedicated integration, and compatibility with the rstrouse one.

</div>

## 9. Maintenance { #maintenance }

<div class="grid cards" markdown>

-   :material-console-line:{ .lg .middle } **[Web installer logs](../tools/web-installer.md#logs)**

    ---

    **First thing to try** when nothing answers over the network any more: the ESPSomfy-RTS web
    installer shows, timestamped, everything the board writes on its serial port.

-   :material-console:{ .lg .middle } **[Serial port logs](../tools/serial-logs.md)**

    ---

    **As a second resort**, with a classic serial monitor, if the installer does not suit you:
    how to read the serial port and what it says.

-   :material-backup-restore:{ .lg .middle } **[Factory Reset](maintenance/factory-reset.md)**

    ---

    Restoring the controller to its original state, in two levels.

-   :material-file-tree:{ .lg .middle } **[Backup file anatomy](maintenance/backup-anatomy.md)**

    ---

    What a `.backup` contains, record by record — and what a partial restore really puts back.

</div>
