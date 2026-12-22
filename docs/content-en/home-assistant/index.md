---
fr_source: 46a9fe94bf7c
---

# Overview

The **ESPSomfy-RTS Enhanced** integration connects an ESPSomfy-RTS controller to Home Assistant.
It takes over its devices, groups, scenes and schedules, follows their state in real time and adds
a panel to set them up without leaving Home Assistant.

The integration's domain is `espsomfy_rts_enhanced`: its actions are called in the form
`espsomfy_rts_enhanced.<action>`.

![The ESPSomfy-RTS Enhanced integration page in Home Assistant](home-assistant/img/ha-integration){ .on-glb }

## How it works { #how-it-works }

Everything goes through your local network, without a cloud:

* **commands** (open, close, set position, back up…) go to the controller over HTTP;
* **the state** comes back through a WebSocket connection the controller keeps open: a movement
    started from a physical remote or from the controller's interface shows at once in Home
    Assistant, without periodic polling.

Only firmware updates and their release notes need Internet access.

## What it brings { #features }

| Area | What you get |
| :--- | :--- |
| **Devices and groups** | one `cover` entity per device and per group, with position, slat tilt and favorite position (My); and **Whole home**, which opens, stops or closes the shutters, blinds and curtains in one go |
| **Scenes** | one `scene` entity per scene of the controller, to run from a dashboard or an automation; a schedule can also run one |
| **Controller sensors** | network, Wi-Fi or Ethernet, memory, last restart, see [Diagnostics](diagnostics.md) |
| **Schedules** | the controller's schedules, to enable, create or edit from Home Assistant, see [Schedules](schedules.md) |
| **Backups** | a copy of the configuration kept in Home Assistant, on demand or on fixed days, see [Backups and updates](backups-and-updates.md) |
| **Updates** | the controller's firmware updates like any Home Assistant device, if the controller has **New version lookup** turned on |
| **Listened remotes** | each press on a listened remote becomes an event, see [Listened remotes](listened-remotes.md) |
| **ESPSomfy RTS panel** | a dedicated page to rename, set up and group, see [The ESPSomfy RTS panel](panel.md) |

## Requirements { #requirements }

| Item | Requirement |
| :--- | :--- |
| **Home Assistant** | version **2026.8** or later |
| **Installation from the built-in Marketplace** | Home Assistant **2026.11** or later, the version where HACS became the Marketplace. Between 2026.8 and 2026.10, still go through HACS |
| **Controller** | an ESPSomfy-RTS controller on the same network, whose devices are already paired with their motors |

!!! note "Why 2026.8"

    The integration attaches each device, group and listened remote to the ESPSomfy-RTS
    controller through a method Home Assistant only offers from version 2026.8.0.

## Firmware v2 or v3 { #v2-or-v3 }

The integration works with both firmware lines, but some features depend on its version:

| Feature | Firmware v2 | Firmware v3 |
| :--- | :--- | :--- |
| Devices, groups, controller sensors | yes | yes |
| **Whole home** | no | yes |
| Scenes | no: the panel shows *"This device has no scenes: they come with firmware v3."* | yes |
| `Restart` button | from v2.3.0 | yes |
| Firmware update from Home Assistant (**ESP32 Firmware**) | from v2.2.1 | yes |
| Schedules | no: the panel shows *"This device has no schedules: they come with firmware v3."* | yes |
| Signal strength of the remotes linked to a device | no | yes |
| Listened remotes | no | yes |
| Update through the rescue firmware | no | when the firmware announces it, see [Backups and updates](backups-and-updates.md#updates) |

## The pages of this tab { #pages }

### Discover { #discover }

| Page | Content |
| :--- | :--- |
| Overview | this page: principle, requirements, v2 / v3 differences |
| [Installation and connection](installation.md) | install, add a controller, PIN or password, takeover from the original integration |
| [The ESPSomfy RTS panel](panel.md) | the integration's panel and its six tabs |
| [Exposed entities](entities.md) | what the integration creates: devices, groups, scenes, sensors, buttons |
| [Diagnostics](diagnostics.md) | the controller's sensors: network, Wi-Fi, Ethernet, memory |
| [Attributes in templates](attributes.md) | read a position, the My position, the last command |

### Act { #act }

| Page | Content |
| :--- | :--- |
| [Schedules](schedules.md) | the controller's schedules as seen from Home Assistant |
| [Backups and updates](backups-and-updates.md) | back up, download, restart, update the firmware |
| [Listened remotes](listened-remotes.md) | react to a press on a physical remote |
| [Services](services.md) | the integration's own actions |
| [Events](events.md) | the events published on the Home Assistant bus |
| [Automation recipes](automations.md) | complete, commented automations |
| [Pitfalls and limits](pitfalls-and-limits.md) | what the RTS protocol does not allow, and what to plan for |

!!! note "And the controller's Home Assistant page?"

    The controller's interface also has a **Home Assistant** page. It is described in the
    controller documentation: [Home Assistant](../v3/home-automation/home-assistant/index.md).
