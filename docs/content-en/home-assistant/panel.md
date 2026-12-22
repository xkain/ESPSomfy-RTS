---
fr_source: f471adfe417e
---

# The ESPSomfy RTS panel

The panel gathers, inside Home Assistant, what you set most often on an ESPSomfy-RTS controller:
the name and travel times of the devices, the groups, the scenes, the schedules, the backups and
the firmware update.

![ESPSomfy RTS panel, Equipment tab](home-assistant/img/ha-panneau-equipements){ .on-glb }

## Opening it { #open }

* From **Settings** › **Devices & services** › **ESPSomfy-RTS Enhanced**: the button at the top of
    the page, next to `Add hub`, opens the panel. Home Assistant 2026.12 labels it
    `ESPSomfy-RTS Enhanced settings`. The controller's cogwheel, on the other hand, opens the
    [Options](installation.md#options) window.
* From the sidebar, **ESPSomfy RTS** entry, if you put it there: it is not there at first. The
    **Sidebar entry** switch of the [Device](#device-tab) tab adds or removes it, for every user.

!!! note "For administrators only"

    The panel is only visible and usable by a Home Assistant administrator account.

## The header { #header }

| Item | Role |
| :--- | :--- |
| **Controller name** | with several controllers, a list to switch from one to another; the panel remembers the last one chosen on this browser |
| **Dot** | green when the controller is reachable, red otherwise |
| **Version** | the version of the installed firmware |
| **Address** | the controller's address; hidden on a narrow screen |
| `Device interface` | opens the controller's web interface in a new tab |

Under the header, six tabs: **Equipment**, **Groups**, **Scenes**, **Schedules**, **Backups** and
**Device**. The first four show their number of items.

The panel updates by itself when the controller reports a change: device added or removed, group
changed, scene run, schedule triggered, controller reconnected.

### Special states { #states }

| Message | Meaning |
| :--- | :--- |
| *No ESPSomfy RTS device is loaded.* | no controller is set up, or none could start |
| *Loading…* | the panel is reading the controller |
| *The device is not answering. The data will come back as soon as it is reachable.* | the chosen controller is unreachable |

## Equipment tab { #devices }

The devices are sorted by room, those without a room under **No room**. Each card shows:

* the name, which opens the entity in Home Assistant to control it;
* the state: *Open*, *Closed*, *Open at N %*, *Opening…*, *Closing…* or *Unavailable*, followed by
    *Slats at N %* for a device with tilting slats;
* a position gauge;
* badges: the travel times (up ↑, down ↓), those of the slats, and *Commands reversed* or
    *Position reversed* if the device is;
* the pencil, which opens the settings window.

The card carries no buttons: the device is controlled from its entity.

Dry contacts do not appear in this tab. Without a device: *No equipment on this device.*

### A device's "Edit" window { #edit-device }

![A device's Edit window](home-assistant/img/ha-panneau-modifier){ .on-glb }

| Field | Role |
| :--- | :--- |
| **Name** | *"The same name on the device, in MQTT and in Home Assistant."* A counter shows the size out of **20** |
| **Room** | the device's room, or **No room** |
| **Up (s)** and **Down (s)** | travel times, from 0 to 300 s, to a tenth of a second |
| **Slats opening (s)** and **Slats closing (s)** | only for a device with tilting slats; a v2 firmware, which has only one time for the slats, shows a single field, **Slats opening and closing (s)** |
| **Reverse the commands** | *"Up goes down and the other way round."* |
| **Reverse the position** | *"0 % becomes open."* |

`Cancel` closes without changing anything; `Save` sends to the controller and shows *Saved on the
device*.

!!! warning "20 bytes, not 20 letters"

    The controller keeps at most 20 bytes per name: **an accented letter counts as two**. Beyond
    that, the field turns red (*"Too long: the device would cut it. Shorten it (an accented letter
    counts as two)."*) and `Save` stays grayed out. An empty name is refused the same way (*"The
    name cannot be empty."*).

## Groups tab { #groups }

Each group card shows its name (which opens its entity), its room, its number of members (*3
pieces of equipment*), one badge per member (marked *reversed* if it has **Reverse the
position**; it opens the member's entity) and its state. Without a group: *No group on this
device.*

A group that mixes reversed members and normal members carries a banner: *"Members turn opposite
ways: one position would not mean the same for all of them. Schedules are refused for this
group."*

### A group's "Edit" window { #edit-group }

| Field | Role |
| :--- | :--- |
| **Name** | same rules as for a device: 20 bytes at most, not empty |
| **Room** | the group's room, or **No room** |
| **Members** | the members, read-only: *"To add or remove a piece of equipment, use the device interface: it must be paired with the group."* |

## Scenes tab { #scenes }

![ESPSomfy RTS panel, Scenes tab](home-assistant/img/ha-panneau-scenes){ .on-glb }

The scenes are sorted by room. Each card shows:

* the name and the number of steps (*Steps: 3*); during a run, *Step 2 of 3…*;
* `Run`, which runs the scene; if the scene asks for confirmation on the controller, the panel
    first asks *Run the scene "Movie"?*;
* one badge per step: the device and its position (*Open at 20 %*, *My position*…);
* **Last:**, the last run, whether it came from Home Assistant or elsewhere;
* `Schedules: N` when schedules run the scene: it opens the **Schedules** tab.

Scenes are created and edited in the controller's interface. Without a scene: *No scene on this
device.* On a v2 firmware: *"This device has no scenes: they come with firmware v3."*

## Schedules tab { #schedules }

This tab only exists with a v3 firmware. On a v2 firmware, it shows *"This device has no
schedules: they come with firmware v3."*

![ESPSomfy RTS panel, Schedules tab](home-assistant/img/ha-panneau-plannings){ .on-glb }

At the top, the **Today, &lt;day&gt;** timeline places the day's active schedules over 24 hours,
numbered; those already past are grayed out, a red line marks the current time.

Under **All schedules**, the `Add` button creates a schedule. Each card shows:

* the time, or **Sunrise** / **Sunset** with its offset (for example *Sunset −15 min*), the number
    and the name of the schedule;
* a switch to enable or disable it, without reloading the integration;
* the days, from Monday to Sunday;
* the target and the action: *Open*, *Closed*, *Open at N %*, *My position*, *Slats at N %* or
    *Run the scene*;
* **Last:** (*today*, *yesterday*, a date, or *never*) and **Next:** (*today*, *tomorrow*, a day of
    the week, or *disabled*). For a solar schedule, the next time is preceded by ≈: it is an
    estimate.

Without a schedule: *No schedule yet.*

### "New schedule" or "Edit" window { #edit-schedule }

| Field | Role |
| :--- | :--- |
| **Equipment, group or scene** | the target; a group whose members turn opposite ways is grayed out. For a scene, **Action** and **Position** disappear |
| **Days** | one button per day; by default, Monday to Friday |
| **When** | `Fixed time`, `Sunrise` or `Sunset` |
| **Time** | for a fixed time; 08:00 by default |
| **Offset (min)** | for sunrise or sunset, from −720 to 720 minutes: *"Negative = before, positive = after."* |
| **Action** | `Position`, `My position` or `Slats only` |
| **Position** or **Slats** | slider from 0 to 100 %, absent for `My position` |
| **Name** | **Optional**; if empty, the schedule takes its target's name. 20 bytes at most |
| **Enabled** | *"A disabled schedule is kept but does not run."* |

When editing, `Delete` asks for confirmation (*"Delete this schedule from the device?"*). See also
[Schedules](schedules.md).

## Backups tab { #backups }

![ESPSomfy RTS panel, Backups tab](home-assistant/img/ha-panneau-sauvegardes){ .on-glb }

| Item | Role |
| :--- | :--- |
| **Last backup: &lt;date&gt;** | the most recent of the kept backups, or *No backup kept.* |
| Five boxes | one per kept backup: *"The 5 newest are kept on Home Assistant; older ones are deleted by themselves."* |
| `Back up now` | copies the controller's configuration into Home Assistant at once; *Backup created* |
| **Automatic backup** | switch; when on, it shows **Next: &lt;date&gt;** |
| **Days** | one button per day, and `Every day` to tick or untick everything |
| **Time** | the time of the backup, 03:00 by default |
| **Kept backups** | the list, the most recent marked *newest*, with its size; download and delete buttons |
| `Delete all` | deletes all the backups kept for this controller, after confirmation |

Turning automatic backup on without any day ticks the whole week; unticking the last day turns it
off. These settings are kept in Home Assistant (*Saved in Home Assistant*) and do not reload the
integration. The details are in [Backups and updates](backups-and-updates.md).

## Device tab { #device-tab }

| Block | Content |
| :--- | :--- |
| **Installed firmware** | the version; then *Up to date.*, or *Version X is available.* with an `Install X` button, or *Installing: N %* |
| **Integration settings** | **Developer channel**: *"Also offers development builds. They may be unstable."* Changing it reloads the integration. Only present with a firmware that gets its updates from Home Assistant (see [Update the firmware](backups-and-updates.md#updates)). **Sidebar entry**: puts the panel in the sidebar, for every user |
| **Connection** | the controller's **Address**, and `Change the address or PIN`, which leads to the integration's page, see [Reconfigure](installation.md#reconfigure) |
| **In the device interface** | what remains to be done in the controller's interface, and the `Device interface` button |

Still to be done in the controller's interface:

* adding a device or linking it to a group, with pairing to its motor;
* creating or editing a scene;
* radio, network, security, MQTT;
* listened remotes and restoring a backup.

## What saving does { #saving }

| Action in the panel | Effect in Home Assistant |
| :--- | :--- |
| `Save` a device, a group or a schedule | the controller is changed, then the integration reloads so that the entities follow |
| `Delete` a schedule | same |
| Enable or disable a schedule | the controller is changed, nothing is reloaded |
| Set the automatic backup | setting kept in Home Assistant, nothing is reloaded |
| Change the **Developer channel** | setting kept in Home Assistant, the integration reloads |
| **Sidebar entry** | setting kept in Home Assistant, nothing is reloaded |
| `Run` a scene | the scene runs on the controller, nothing is reloaded |

During a reload, the controller's entities are briefly unavailable.

### Error messages { #errors }

| Message | Cause |
| :--- | :--- |
| *The device did not take the change: it is unreachable or refused it.* | the controller does not answer, or rejected the request |
| *This device is not loaded in Home Assistant.* | the controller did not start in Home Assistant |
| *Name empty or too long: 20 characters at most, an accented letter counts as two.* | name refused |
| *Choose an equipment or a group.* | schedule without a target |
| *Choose at least one day.* | schedule without a day |
| *Give the time.* | fixed-time schedule without a time |
| *Give the position.* / *Give the slat position.* | action without a value |
| *This group mixes equipment turning opposite ways: a schedule would not act the same on all of them.* | group whose members turn opposite ways |
| *This device has no schedules.* | v2 firmware |
| *The backup failed: the device did not send it.* | backup refused or controller unreachable |
| *The backup could not be deleted.* | file impossible to delete in Home Assistant |
