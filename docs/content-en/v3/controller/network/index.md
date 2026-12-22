---
fr_source: 9d580b3a493f
---

# Network

The **Network** page connects the controller to your local network, over Wi-Fi, Ethernet or
both, and sets how it is found: hostname, IP address and fallback network. It reads as four tabs;
**Wi-Fi** and **Ethernet** only appear if the chosen connection type uses them.

!!! tip "First installation"

    For a first network setup, the [connection wizard](connection-wizard.md) is simpler: it sets
    the same settings in three steps. This page is for adjusting a specific setting once the
    controller is on your network.

## The banner { #banner }

The banner, on the left on a computer and at the top of the page on a tablet and a phone,
describes what the controller is doing **now**, not what is set:

* the icon: Wi-Fi waves, the Ethernet socket, or the access point when you are connected to the
    controller's network. It takes the color of the quality below: green, orange or red; orange
    also on the access point;
* the state: *Connected over Wi-Fi*, *Connected over Ethernet* or *Controller access point*;
* the name of the Wi-Fi network joined, *Ethernet*, or the controller's name on its access point;
* the quality. On Wi-Fi, it is read from the strength of the signal received from the router, in
    dBm: the closer the number is to zero, the better the reception. *Very good signal* above
    −70 dBm, *Fair signal* down to −80, *Weak signal* below: then move the controller or the
    access point closer. On Ethernet, *Link up* means the cable is plugged in at both ends.
    *Disconnected* otherwise;
* the facts: **IP address**, **Addressing** (`Automatic` or `Fixed`), **Channel** (on Wi-Fi: the
    access point's radio channel, then the signal in dBm), **Speed** (on Ethernet: 10 or
    100 Mbit/s, and *full duplex* when the link sends and receives at the same time) and
    **MAC address**, the controller's hardware identifier, the one your router asks for to reserve
    an address for it;
* the `Relaunch the initial setup wizard` button, which opens the
    [connection wizard](connection-wizard.md).

On a computer, the facts and the button are shown directly, and behind **Details** on a tablet.
On a phone, the banner keeps only one summary line: its ⋮ menu offers **Details**, which opens
this information in a panel, and **Help on this page**.

## Connection { #summary }

![Network, Connection tab](v3/img/reseau-connexion){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Connection type** | three choices: **Wi-Fi** (*Wireless, through your router*), **Ethernet + fallback Wi-Fi** (*Switches to Wi-Fi if Ethernet stops responding*) and **Ethernet** (*Through the board's network socket*). The *Active* chip marks the saved type. |
| **Summary** | what would go out on save: hostname, Wi-Fi network and roaming, Ethernet board, IP address and fallback network. A line to complete turns orange (*To be filled in*). Touching a line opens the tab that sets it. |

Choosing a type shows or hides the **Ethernet** and **Wi-Fi** tabs right away, even before
saving. In **Ethernet + fallback Wi-Fi** mode, the Wi-Fi tab is called **Fallback Wi-Fi**.

When you are connected to the controller's access point, the tile reminds you: *You are connected
to the controller's access point. Choose how to link it to your network.*

### What each type does { #types }

| Type | The controller… | With no network |
|---|---|---|
| **Wi-Fi** | joins the saved Wi-Fi network | opens its access point after 20 s |
| **Ethernet** | only uses the cable, Wi-Fi is off | opens its access point if the cable link is missing |
| **Ethernet + fallback Wi-Fi** | uses the cable; if the link drops, joins the saved Wi-Fi, and goes back to the cable as soon as the link returns | opens its access point if the fallback Wi-Fi does not answer either after 20 s |

!!! important "The fallback Wi-Fi must be saved"

    The fallback only exists if a Wi-Fi network is **saved**, not just if the mode is chosen:
    fill in the **Fallback Wi-Fi** tab before saving. Both go out in the same save.

## Ethernet { #ethernet }

![Network, Ethernet tab](v3/img/reseau-ethernet){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Ethernet board** | the **Board type**: one preset per known board, or `Set manually (advanced user)` |
| **Settings of this board** | with a preset: *Filled in from the chosen model: nothing to set.* `Show details` shows the PHY chip type, the PHY address, the clock mode and the power, MDC and MDIO pins. |
| **Manual settings** | with manual setting only: **PHY**, **Clock**, **Address**, and the **Power**, **MDC** and **MDIO** pins, with `−` / `+`. The button next to **Power** sets the pin to *None*. |

The presets:

| Board | PHY chip | Power | MDC | MDIO |
|---|---|---|---|---|
| WT32-ETH01 - Wireless Tag | LAN8720 | GPIO16 | GPIO23 | GPIO18 |
| EST-PoE-32 - Everything Smart | LAN8720 | GPIO12 | GPIO23 | GPIO18 |
| ESP32-EVB - Olimex | LAN8720 | None | GPIO23 | GPIO18 |
| ESP32-POE - Olimex | LAN8720 | GPIO12 | GPIO23 | GPIO18 |
| T-Internet POE - LILYGO | LAN8720 | GPIO16 | GPIO23 | GPIO18 |
| wESP32 v7+ - Silicognition | RTL8201 | None | GPIO16 | GPIO17 |
| wESP32 < v7 - Silicognition | LAN8720 | None | GPIO16 | GPIO17 |

!!! danger "A wrong pin can lock up or damage the board"

    Nothing detects a pin already wired to another component (flash, radio…). Compare each pin
    with the manufacturer's documentation: saving sums them up in a
    [critical confirmation](#critical-confirmation) before sending anything.

## Wi-Fi { #wifi }

![Network, Wi-Fi tab](v3/img/reseau-wifi){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Nearby networks** | `Search for a Wi-Fi network` lists the networks the controller picks up, from strongest to weakest, with the signal quality; a network broadcast by several access points only appears once. Touching a network fills in its name and moves to the password. `+ My network is not listed (hidden network)` clears the name to type it by hand, `Search again` starts the search again. |
| **Wi-Fi** | the **Network SSID** (32 characters) and its **Password**. A saved password is never sent back by the controller: the masked field means "unchanged". |
| **Wi-Fi options** | **Hidden Wi-Fi network** and **Roaming**, below |

The search never starts on its own: it lasts a few seconds, during which the controller no longer
responds.

### Hidden Wi-Fi network { #hidden-network }

For a network that does not broadcast its name. The controller connects to it by targeting that
name directly, without scanning the access points around it. Setting this to `Yes` sets
**Roaming** to `No` and grays it out: it relies on a scan that this network does not allow.

### Roaming { #roaming }

For a network with several access points (Mesh, repeaters) that broadcast the same name. On
`Yes`, the controller looks for its network's access points every **30 seconds**, and switches
access point when another one picks it up at least **10 dBm** better than its own. The switch
cuts Wi-Fi while it reconnects. Leave it at `No` with a single access point, or if your router
ties the controller to a specific access point.

### Monitored link { #monitored-link }

On Wi-Fi, the controller queries the router every 15 seconds. If it stops answering three times
in a row while Wi-Fi seems connected, the controller reconnects on its own, without restarting.
The monitoring only starts once the router has answered at least once.

## Access { #advanced }

![Network, Access tab](v3/img/reseau-advanced){ .on-glb }

### Name and discovery { #name }

The **Hostname** gives the controller's local address, `http://<name>.local`: 31 characters at
most, letters, digits or hyphen. It applies to the network right away, but the new `.local`
address only answers after a restart. It is also the name of the fallback access point.

**UPnP broadcast (SSDP)** announces the controller on the local network so that other systems
find it on their own. This setting applies as soon as it changes, without going through `Save`.

### IP address { #ip-address }

**Addressing** `Automatic` lets your router assign the address. To always keep the same address,
reserve it in your router, with the banner's **MAC address**, rather than fixing it here.

`Fixed` opens the **Static IP address**, **Subnet mask** and **Gateway** fields (required),
**DNS server 1** and **DNS server 2** (optional), in the `XXX.XXX.XXX.XXX` format. They only apply
at the controller's next restart.

![IP address tile with fixed addressing](v3/img/reseau-ip-fixe){ .on-glb }

!!! warning "A wrong fixed address makes the controller unreachable"

    An address outside your router's range, already taken or with a wrong gateway cuts the
    controller off the network, without a message. To get out of it without losing anything else,
    the [rescue firmware](../system/rescue-firmware.md) resets the network alone: see
    [Reset](../system/rescue-firmware.md#reset).

### Fallback network { #access-point }

If no network can be reached (see [what each type does](#types)), the controller opens its own
Wi-Fi access point, named after the controller, on `192.168.4.1`: that is how it is
reconfigured. See [Connecting to the access point](../../../help/access-point.md).

**Access point password** on `Yes` requires a password to join it, from 8 to 63 characters (the
WPA2 limit). On `No`, the access point is open; this is the factory setting:

| Choice | Warning shown |
|---|---|
| `No` | *Without a password, this access point is open: anyone within range can connect to it and control your devices while it stays active.* |
| `Yes` | *If you forget this password and the main Wi-Fi fails, you will no longer be able to reconfigure the controller remotely […]*: you will have to go through the [rescue firmware](../system/rescue-firmware.md), whose `ESPSomfy-RESCUE` network stays open. |

## Saving { #save }

The save bar lists each changed setting, with the old and the new value; `Cancel` puts the page
back in its saved state. On save, the hostname, the access point password and the IP address go
out first, without a restart. The connection (type, Wi-Fi, Ethernet board) goes out last, through
the windows below, because it can cut the page off.

### Critical confirmation { #critical-confirmation }

![Critical confirmation window](v3/img/reseau-fen-confirmation-ethernet){ .on-glb }

In **Ethernet** or **Ethernet + fallback Wi-Fi**, a red panel sums up the board (type, PHY chip,
PHY address, clock) and the pins (power, MDC, MDIO): *Do these values match your board?*
`Continue` moves to the next step, `Cancel` changes nothing.

### Save the network { #save-network }

![Save the network window](v3/img/reseau-fen-enregistrer){ .on-glb }

The last panel reminds you that the page is going to lose the connection, lets you change the
**Hostname** one last time, and gives the addresses where to find the controller again:
`http://<name>.local`, `http://<name>`, or the IP address your router will give it. From the
controller's access point, it adds the steps to get back on your usual Wi-Fi. Nothing is sent
before `Save`.

After `Save`, the panel shows *Switching network* and the new address. The controller restarts a
second later:

* when the connection type changes;
* in **Wi-Fi** mode, when the network or its password change. If you save from the controller's
    access point, there is no restart: the controller joins the chosen network directly;
* in **Ethernet** or **Ethernet + fallback Wi-Fi** mode, at each save of the connection, even
    without a board change.

The hostname, the IP address and the access point password never cause a restart.

!!! tip "Still can't find the controller?"

    Wait a minute, check the Wi-Fi password, then look for the controller in your router's list
    of connected devices. If it does not join the network, it opens its access point again on its
    own. If it cannot be reached from anywhere, see the
    [rescue firmware](../system/rescue-firmware.md).

## Related pages { #related }

* [Connection wizard](connection-wizard.md)
* [Connecting to the access point](../../../help/access-point.md)
* [Rescue firmware](../system/rescue-firmware.md)
* [MQTT settings](../../home-automation/mqtt/index.md)
