---
fr_source: df65e7c73f89
---

# Options

This page covers the **Options** sub-tab of the **System** tab, described in the order in which
the settings appear on screen.

---

<img class="on-glb" width="100%" src="../img/options-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/options-sombre.webp#only-dark" />

## 1. The help button (at the top) { #help-buttons }

Before the settings, the **Home Assistant** button opens a help window. It changes nothing by
itself: it recalls what the integration is for and how to install it through the Marketplace
(formerly HACS). The details are on the [Home Assistant](../../home-assistant/index.md) page.

## 2. Identity and time { #identity-time }

| Setting | What it does |
| --- | --- |
| **Hostname** | The controller's name on the network (31 characters at most). If you have several controllers, give them different names, otherwise they fight over the same name. |
| **Time zone** | Sets the local time. It is the one shown in the [Radio logs](../radio/logs.md). |
| **Language** | **French**, **English**, **German** or **Spanish**. |
| **NTP Server** | The server that gives the time (32 characters at most). `pool.ntp.org` by default; enter your own if your network has no Internet access. |

!!! note "Note"

    Changing the language reloads the page immediately; the choice is stored in the controller
    without needing to click the `SAVE` button.

## 3. Network and updates { #network-updates }

Two switches.

* **uPnP Broadcast (SSDP)** — the controller announces itself on the network so that other devices
    discover it by themselves. On Windows, it then appears in *File Explorer > Network*.
* **Updates** — the controller periodically asks GitHub whether a more recent version exists. When
    it does, a banner shows in the interface and in Home Assistant. The details are on the
    [Firmware](firmware.md) page.

!!! note "Note"

    This switch only governs the **check**. Nothing ever installs by itself: an update always stays
    an action you start.

## 4. Appearance { #appearance }

* **Display mode** — **Browser dependent** (the controller follows your system's light or dark
    preference), **Dark mode** or **Light mode**.
* **Color** — the accent color of buttons and menus, `#1a5fb4` by default.

!!! important "Important"

    The color applies on screen as soon as you choose it, but it is **not saved yet**. Without a
    click on `SAVE`, it goes back to the previous one at the next page load.

## 5. The two buttons at the bottom { #bottom-buttons }

* `REBOOT` — restarts the controller. Unsaved settings are lost.
* `SAVE` — writes to memory everything you changed on this page. Go through the options from top
    to bottom, then click once at the end.

---

## Next step { #next-step }

* [Security](security.md) — protecting access to the interface.
* [Firmware](firmware.md) — the controller's status, updates, backup and restore.
