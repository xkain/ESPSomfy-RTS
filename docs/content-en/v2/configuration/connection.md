---
fr_source: 21618cb547c7
---

# Connection

This page covers the **Connection** sub-tab, described in the order in which the settings appear on
screen.

!!! note "Note"

    **First setup?** At first startup, the controller opens its own Wi-Fi network
    ([fallback access point](../../help/access-point.md)) named `ESPSomfyRTS`, and its interface can be reached at `http://192.168.4.1`. It is
    from this interface that you will fill in this tab. And if your module has a wired RJ45
    Ethernet port, plug the cable in now: it will make things simpler later.

---

<img class="on-glb" width="100%" src="../img/connexion-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/connexion-1-sombre.webp#only-dark" />

## 1. The information block (at the top) { #info-block }

The first block is not a setting: it is a **report** on the current connection. Its content
depends on the active mode.

* **Over Wi-Fi**: the `Network:` (SSID) the controller is connected to, the `Channel:` used, and
    the signal strength in dBm with its bar icon.
* **Over Ethernet**: the link `Status:` and its `Speed:` (10 or 100 Mbit/s).
* **In both cases**: the controller's `MAC Address`, at the bottom of the block.

!!! tip "Tip"

    Write this MAC address down somewhere. It is the one you will give your router to create a
    **DHCP reservation** — see
    [DHCP / Static IP](dhcp-static-ip.md#dhcp-reservation).

## 2. Choosing Wi-Fi or Ethernet { #wifi-or-ethernet }

Just below, two large tick buttons decide **the whole rest of the page**:

* **Wi-Fi** — *"Use the wireless connection via Wi-Fi network"*
* **Ethernet** — *"Uses Ethernet cable instead of Wi-Fi"*

Selecting one or the other shows the matching settings and hides those of the other mode.

!!! important "Important"

    **Only one adapter works at a time.** So as not to overload the ESP32's processor, Wi-Fi and
    Ethernet are never active at the same time. There is no "dual WAN".

## Using a Wi-Fi connection { #use-wifi }

With **Wi-Fi** selected, the page shows, from top to bottom:

### a. The two switches { #wifi-switches }

**`Hidden Wi-Fi network`** — *"Allows connection to a network that does not broadcast its name"*

Turn it on only if your router does not publicly broadcast its network's name. In that case, the
scan is of no use: you will have to type the `Network SSID` by hand.

!!! danger "Caution"

    Ticking this box **disables roaming** just below: its switch goes back to Off and stops
    working. Both mechanisms rely on scanning the surroundings, which cannot be done on a network
    that does not let itself be seen. In practice, a hidden SSID brings three limitations:

    1. **No choice of the best signal:** the controller connects to the first access point that
        answers, not to the strongest one.
    2. **Hazardous network restart:** after a general power cut, it may bind to your main router
        even if a closer repeater offers a much better signal.
    3. **No roaming:** smooth handover from one access point to another is unavailable.

!!! tip "Tip"

    **Hiding your SSID does not improve security.** On the contrary, it forces your devices to
    actively look for the network, which can make them easier to identify from outside. For real
    security, rely on a long password and **WPA2/WPA3** encryption. For a stable connection, keep
    your SSID visible.

**`Enable roaming`** — *"Always targets the nearest Wi-Fi access point"*

**Off by default.** This setting is meant for **mesh networks** made of several access points
broadcasting the same network name. Once turned on, the controller follows the access point with
the best signal without ever turning its Wi-Fi radio off:

* **Background scan:** every 30 seconds, it looks for the other access points
    broadcasting the same SSID, without interrupting the connection.
* **Switching threshold:** it only changes access point if the current connection is **completely
    lost**, or if another access point offers a signal at least **10 dBm** stronger. This
    deliberately wide gap avoids the "ping-pong" effect between two access points of similar
    strength.

Keep roaming **off** in these cases, which cover most installations:

* you only have one router / access point;
* your network does not use mesh technology;
* you force the controller onto a specific access point through an AP binding on the router.

!!! tip "Tip"

    Conversely, if you notice frequent disconnections while roaming is on and your controller does
    not move, turn it off: it will steady the connection on a single access point.

### b. The scan and the credentials { #wifi-scan }

The **`SCAN WI-FI`** button starts a search for the networks in range. The list appears just
above the button, sorted by signal strength (the several access points of a same mesh network are
merged on the strongest signal). **Click your network** in the list: its name is copied
automatically into the `Network SSID` field.

All that is left is to enter your Wi-Fi `Password` — the eye icon lets you check what you typed
before confirming.

!!! note "Note"

    If your network does not appear in the list, you can always type its name directly into the
    `Network SSID` field. This is required for a hidden network.

Finish with the **`SAVE`** button at the bottom of the page, then go on to the step
[Joining your local network](#join-network).

## Using an Ethernet connection { #use-ethernet }

!!! danger "Caution"

    **Read this before touching the settings.** Many ESP32 boards have no protection between the
    microcontroller and the Ethernet chip. A wrong pin assignment can **physically and permanently
    damage** the hardware. Take the time to check.

With **Ethernet** selected, the page shows, from top to bottom:

### a. `Wi-Fi fallback` { #wifi-fallback }

*"Switches to Wi-Fi if Ethernet fails"*

Lets the controller go back to Wi-Fi automatically if the cable is unplugged or the wired link
fails.

!!! important "Important"

    **The order of operations matters.** In Ethernet mode, the Wi-Fi fields are hidden. For this
    fallback to work, you therefore have to:

    1. set up and **save** the Wi-Fi first (previous section);
    2. then come back, select **Ethernet**, turn on `Wi-Fi fallback` and save.

    Without a Wi-Fi network really saved, ticking the box is of no use.

### b. `Board Type` { #board-type }

This drop-down list offers the most common Ethernet/PoE boards. Choosing one fills in all the
hardware parameters automatically (PHY type, clock mode, address and pins) and **hides the
detailed settings** — you have nothing else to do.

| Board | Power | MDC | MDIO |
|---|---|---|---|
| **WT32-ETH01 — Wireless Tag** | GPIO16 | GPIO23 | GPIO18 |
| EST-PoE-32 — Everything Smart | GPIO12 | GPIO23 | GPIO18 |
| ESP32-EVB — Olimex | None | GPIO23 | GPIO18 |
| ESP32-POE — Olimex | GPIO12 | GPIO23 | GPIO18 |
| T-Internet POE — LilyGO | GPIO16 | GPIO23 | GPIO18 |
| wESP32 v7+ — Silicognition | None | GPIO16 | GPIO17 |
| wESP32 < v7 — Silicognition | None | GPIO16 | GPIO17 |

The table above only lists the pins taken by the Ethernet chip. To find out **which pins you have
left** to wire the CC1101 transceiver on each of these boards, see
[Components → Pin configuration](../../hardware/components.md#pin-configuration), which gives the
full diagram board by board:
[WT32-ETH01](../../hardware/components.md#wt32-eth01) · [Olimex ESP32-PoE/EVB](../../hardware/components.md#olimex-esp32-poe-evb) ·
[LilyGO T-Internet POE](../../hardware/components.md#lilygo-t-internet-poe) · [wESP POE](../../hardware/components.md#wesp-poe) ·
[EST-PoE-32](../../hardware/components.md#est-poe-32).

!!! note "Note"

    An Ethernet port takes up a large part of the ESP32's pins. On these boards, the number of
    GPIOs left for the CC1101 is therefore much smaller than on a Wi-Fi model.

The **`Set manually (advanced user)`** option, on the contrary, shows all the fields
(`PHY Chip Type`, `PHY Address`, `Clock mode`, `Power pin`, `MDC pin`, `MDIO pin`) for a board
missing from the list. Then refer to its technical documentation.

<img class="on-glb" width="500" src="../img/connexion-2-clair.webp#only-light" /><img class="on-glb" width="500" src="../img/connexion-2-sombre.webp#only-dark" />

!!! warning "Warning"

    Even if your board is in the list, check that the manufacturer has not changed the hardware
    revision in the meantime: a different pinout under the same trade name does exist.

### c. Confirming the save { #confirm-save }

Since a wrong Ethernet setting can destroy the hardware, the **`SAVE`** button writes nothing
directly: it first opens an **`Ethernet Settings`** window summarizing the pins chosen.

1. **Read** each line of the summary again.
2. **Tick** the confirmation box ("I confirm these settings are correct for my hardware…").
3. The window's `SAVE` button then **becomes active**.
4. **Click it** to write the configuration and restart the network interface.

    <img class="on-glb" width="600" src="../img/connexion-3-clair.webp#only-light" /><img class="on-glb" width="600" src="../img/connexion-3-sombre.webp#only-dark" />

Once confirmed, the controller tries to connect through the cable. You follow the result in the
information block at the top of this same tab, which now shows `Status:` and `Speed:`.

<img class="on-glb" width="600" src="../img/connexion-4-clair.webp#only-light" /><img class="on-glb" width="600" src="../img/connexion-4-sombre.webp#only-dark" />

### d. The IP address is no longer the same { #ip-changes }

!!! warning "Warning"

    **When moving from Wi-Fi to Ethernet, the controller's IP address changes.** If you usually
    reach the interface by its IP address, the old one will no longer answer.

The reason is simple: Wi-Fi and Ethernet are **two separate network interfaces**, each with its own
MAC address. Your router therefore sees them as two different devices and gives them **two
different IP addresses**. Three practical consequences:

* **Finding the controller:** open your router's administration interface and look at the list of
    connected devices (often called "Connected devices", "Network" or "DHCP") to read the new
    address given. The hostname (`http://<hostname>.local`) stays valid in both modes and spares
    you this trouble entirely.
* **Your reservations and bookmarks:** a browser bookmark, a Home Assistant integration set up by
    IP or a [DHCP reservation](dhcp-static-ip.md#dhcp-reservation) made for
    Wi-Fi do **not** follow the move to Ethernet. They have to be redone with the new address.
* **The information block shows only one MAC at a time** — that of the active interface. To note
    both MAC addresses, look at this block once over Wi-Fi and once over Ethernet.

!!! tip "Tip"

    **If you use `Wi-Fi fallback`**, the address will change at each switch between the cable and
    wireless. Then create a
    [DHCP reservation](dhcp-static-ip.md#dhcp-reservation) **for both MAC
    addresses** in your router, giving them two fixed addresses you know — or better, get used to
    using the hostname.

---

# Joining your local network { #join-network }

Saving the credentials is not enough: **as long as a device stays connected to the `ESPSomfyRTS`
access point, the controller will not switch** to your network. This is what the blue banner at
the bottom of the Connection tab reminds you.

### The procedure { #procedure }

1. **Disconnect** your computer or phone from the `ESPSomfyRTS` Wi-Fi network, and join your usual
    network.
2. **Wait.** Seeing nobody on its own access point any more, the controller closes it and tries to
    join your network with the credentials entered.
3. **The address changes.** `http://192.168.4.1` can no longer be reached: it is now your router
    that gives the controller an IP address.

### Finding the interface { #find-interface }

* **By hostname (the simplest)**
    * `http://<hostname>.local`, on macOS, iOS, Linux and Windows 10 or later. The hostname is set
        in [Options](options.md).
    * On Windows, the **uPnP Broadcast (SSDP)** option also shows the controller in
        *File Explorer > Network*.
* **By IP address** — if the hostname does not answer right away (the mDNS service sometimes takes
    a minute or two to spread), open your router's administration interface to read the address
    given to the controller.

### If nothing answers { #nothing-answers }

* **Wait 2 minutes**, then check there is no typo in the Wi-Fi password — it is by far the most
    common cause.
* After a prolonged failure, the controller **turns its `ESPSomfyRTS` network back on by itself**:
    you can connect to it again to fix the configuration.
* If it stays completely unreachable, see [Factory Reset](../maintenance/factory-reset.md).
* If the connection fails **without a password error**, read the section
    [The controller does not join my Wi-Fi](#wifi-not-joining) below.

---

# The controller does not join my Wi-Fi { #wifi-not-joining }

You entered the right network name and the right password, and yet the controller never appears on
your network. Before suspecting the hardware, go through the settings of **your router**, in this
order.

## 1. The router's security protocol { #router-security }

**This is the cause met most often, and the least obvious to guess.** Routers left in an old or
too permissive security mode (`WPA`, `WPA/PSK`, `WPA-TKIP`) keep the ESP32 from associating,
without any meaningful error message.

!!! tip "Tip"

    **The solution:** in your router's interface, Wi-Fi section, set the encryption to **WPA2**
    (or `WPA2-PSK (AES)`, or the mixed mode `WPA2/WPA3`). Then restart the ESPSomfy-RTS controller.
    This is exactly what unblocked a user after several days of searching:

    > *"I changed the router's Wi-Fi security protocol, which was on wpa/psk, to wpa2 and then
    > everything worked."*

Conversely, a network set to **WPA3 only** can also cause trouble: here again, the mixed mode
`WPA2/WPA3` is the safest setting.

## 2. The frequency band { #frequency-band }

The ESP32 **only works on 2.4 GHz**. It will never see a network broadcast only on 5 GHz or 6 GHz.
If your router splits its bands into two separate names, make sure you select the **2.4 GHz** one.

## 3. Filters and restrictions { #filters }

* **MAC address filtering**: if it is active on your router, add the controller's
    [MAC address](#info-block) to it, or turn it off for the first
    connection.
* **Guest portal / access control**: a "guest" network requiring a login page does not suit, the
    controller has no browser to sign in with.

## 4. The name and the password { #name-password }

* **Special characters:** a password or SSID containing accents, trailing spaces or exotic
    characters is a classic source of failure. When in doubt, test with a simple, long password
    (letters and digits).
* **Hidden SSID:** if your network is hidden, the `Hidden Wi-Fi network` option must be turned on
    — the scan will never find it.

## 5. As a last resort { #last-resort }

If nothing works, look at the [serial port logs](../../tools/serial-logs.md): they show in plain
text the reason the association was refused, which lets you tell a rejected password from an
incompatible protocol.
