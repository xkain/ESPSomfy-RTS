---
fr_source: 846af770cd92
---

# Home automation

The controller works on its own: remotes, schedules and scenes need nothing else. A home
automation system can also drive your devices, follow their position and react to your remotes.
It has four ways to do so, all on your local network, with no cloud.

| Way | What for | Page |
|---|---|---|
| **Home Assistant integration** | the simplest path with Home Assistant: devices, groups, schedules and backups show up there on their own | [Home Assistant](#home-assistant) |
| **MQTT** | any system that speaks MQTT (Home Assistant, Jeedom, Node-RED…): the state is published, commands are listened to | [MQTT](mqtt/index.md) |
| **REST API** | plain HTTP requests, from a script, another piece of software or the browser | [REST API](api.md) |
| **Triggers** | an RTS remote that drives no device becomes a button for your automations | [Triggers](triggers.md) |

The controller also announces each movement in real time on a WebSocket channel, on port `8080`:
that is what the web interface and the Home Assistant integration use.

## Home Assistant { #home-assistant }

The controller works on its own. The **ESPSomfy-RTS Enhanced** integration also connects it to
Home Assistant: your devices and your groups become `cover` entities there. You can then control
them by voice, from the mobile app or in your automations. Everything goes through your local
network, with no cloud.

![ESPSomfy-RTS Enhanced integration page in Home Assistant](v3/img/domotique-ha-integration){ .on-glb }

| Area | What you get |
|---|---|
| **Devices and groups** | one `cover` entity each, with position, slat tilt and favorite position (My) |
| **Real-time state** | a movement started from a physical remote or from the controller's interface shows up right away in Home Assistant |
| **Schedules** | the controller's schedules, to turn on, create or edit from Home Assistant |
| **Backups and updates** | a copy of the configuration kept in Home Assistant, and the firmware updated like any other device |
| **Listened remotes** | each press becomes an event, usable in an automation |
| **ESPSomfy RTS panel** | a page in the sidebar to rename, set up and group without leaving Home Assistant |

![ESPSomfy RTS panel, Devices tab](v3/img/domotique-ha-panneau){ .on-glb }

To go further: [Integration overview](../../home-assistant/index.md).

### Installation { #installation-ha }

!!! note "Note"

    From Home Assistant **2026.11**, HACS is built into Home Assistant and becomes the **Marketplace** (**Settings → Marketplace**). There is nothing to download: the catalog and the custom repositories are the same. Before that version, still go through HACS.

The integration is installed from the Marketplace (or HACS before 2026.11); the button below opens
it there directly. The details are in [Installation and connection](../../home-assistant/installation.md).

| Resource | Download link |
| :--- | :--- |
| **Integration repository** | [ESPSomfy-RTS enhanced for Home Assistant](https://github.com/xkain/ESPSomfy-RTS-enhanced) |

<br />

<a href="https://my.home-assistant.io/redirect/hacs_repository/?owner=xkain&repository=ESPSomfy-RTS-enhanced">
  <img src="https://my.home-assistant.io/badges/hacs_repository.svg" alt="Open your Home Assistant instance and open a repository inside the Home Assistant Community Store.">
</a>

---

### The original integration (rstrouse) { #rstrouse }

rstrouse's original integration ([ESPSomfy-RTS-HA](https://github.com/rstrouse/ESPSomfy-RTS-HA)) works with the controller, with one limit: its release notes button points to rstrouse's repository.

When an update is offered, Home Assistant therefore does not show the notes for that version.

!!! important "Important"

    **Why does it matter?** <br>
    Since **v3.0.0**, the firmware needs a [manual update](../controller/system/updates.md#manual) (the firmware file to upload). Without the release notes in sight, you risk starting an automatic update that will fail.

!!! tip "Tip"

    If you update from a version **v2.5.3 to v2.5.8**, a defect in those versions kept the MQTT
    discovery record from reaching Home Assistant when a *root topic* was configured — fixed in
    v3.0.0. After the update, **restart Home Assistant** once: HA remembers the earlier discovery
    failure and does not retry on its own until it has read the records again from the broker.

#### Fixing the release notes link { #rstrouse-notes }

For the original integration to point to the right repository and show the update notes
correctly, you have to edit one of the integration's files by hand.

1. Open the following file on your Home Assistant server:
    `/config/custom_components/espsomfy_rts/update.py`
2. Find the `release_url` function, around **line 133**.
3. Replace the existing code block:

```python
@property
def release_url(self) -> str | None:
    """URL to the full release notes of the latest version available."""
    if (version := self.latest_version) is None:
        return None
    return f"https://github.com/rstrouse/ESPSomfy-RTS/releases/tag/{version}"
```

with:

```python
@property
def release_url(self) -> str | None:
    """URL to the full release notes of the latest version available."""
    if (version := self.latest_version) is None:
        return None
    return f"https://github.com/xkain/ESPSomfy-RTS/releases/tag/{version}"
```

4. Restart Home Assistant.
