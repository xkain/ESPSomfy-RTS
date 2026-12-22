---
fr_source: a307c632dcc1
---

# DHCP and static IP

This sub-tab handles the controller's **IP address** on your network: the one you will type in
your browser, and the one Home Assistant will use. It is in the **Network** tab, second sub-tab,
next to [Connection](connection.md) and [MQTT](../integrations/mqtt.md).

!!! note "Note"

    This page is only for **fixing** the address. If the controller is not on your network yet,
    start with [Connection](connection.md), which covers Wi-Fi, Ethernet and connection
    troubleshooting.

---

# What you see on screen { #on-screen }

From top to bottom:

* **`IP Address`** — read-only, the address currently used by the controller.
* **`DHCP`** — *"Automatically obtain an IP address (DHCP)"*. **On by default**: your router gives
    the address.
* **The manual addressing fields**, which only appear if you **turn off** DHCP:
    `Static IP Address`, `Subnet Mask`, `Gateway`, `DNS Server 1` and `DNS Server 2`.
* **The `SAVE` and `REBOOT` buttons**, preceded by a reminder: *"Settings will only be applied
    after restarting the ESPSomfy RTS module"*.

!!! important "Important"

    Unlike the interface's other settings, an addressing change **only takes effect after a
    restart**. Save, then use the `REBOOT` button right next to it.

<img class="on-glb" width="1600" alt="Screenshot 2026-05-21 at 18 01 13" src="../img/dhcp-et-ip-statique-clair.webp#only-light" /><img class="on-glb" width="1600" alt="Screenshot 2026-05-21 at 18 01 13" src="../img/dhcp-et-ip-statique-sombre.webp#only-dark" />

---

# Why fix the address? { #why-fix }

By default, your router gives the controller an address, and **nothing guarantees it stays the
same**. After a power cut or a router restart, the controller may well get another address. As a
result, your browser bookmark no longer answers, and a Home Assistant integration set up by IP ends
up disconnected.

Two methods solve this problem. **They are not equal** — the first is far better.

## The right method: DHCP reservation { #dhcp-reservation }

The most reliable method is **not** in this interface: it consists of creating a **DHCP
reservation** (also called a *static lease* or *fixed IP* depending on the router) in your router's
settings, from the controller's [MAC address](connection.md#info-block). You then leave `DHCP`
on in ESPSomfy-RTS, and the router will always hand it the same address.

**Why is it better?** Because your router keeps the books of your network's addresses. By leaving
it in charge, you avoid any risk of address conflict, and the controller stays reachable even if
the mDNS service (`.local`) is slow to spread.

!!! tip "Tip"

    **Where to find the MAC address?** In the information block at the top of the
    [Connection](connection.md#info-block) sub-tab.

!!! note "Note"

    A reservation only applies to **one** MAC address. But Wi-Fi and Ethernet are two separate
    interfaces, each with its own: if you use Ethernet, or `Wi-Fi fallback`, you need **one
    reservation per interface** — see
    [The IP address is no longer the same](connection.md#ip-changes).

## Static IP (advanced users) { #static-ip }

If you prefer to handle addressing by hand, turn off the `DHCP` switch, fill in the five fields,
then `SAVE` and `REBOOT`.

| Field | What to put in it |
|---|---|
| `Static IP Address` | A free address on your network, **outside the range handed out by your router**, so that it is not given twice. |
| `Subnet Mask` | Almost always `255.255.255.0` on a home network. |
| `Gateway` | Your router's address (often `192.168.1.1` or `192.168.0.1`). |
| `DNS Server 1` | Usually your router's address, the same as the gateway. |
| `DNS Server 2` | Optional — a backup DNS. |

!!! danger "Caution"

    **A mistake here makes the controller invisible on your network.** If you are not sure of your
    subnet's address range, your gateway and your DNS servers, do not touch these settings: stay
    on `DHCP` and make a reservation on your router.

!!! tip "Tip"

    **If you find yourself locked out:** after a prolonged connection failure, the controller turns
    its `ESPSomfyRTS` access point back on by itself, and you can connect to it again at
    `http://192.168.4.1` to fix the addressing. If it stays unreachable, see
    [Factory Reset](../maintenance/factory-reset.md).
