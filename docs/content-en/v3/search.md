---
fr_source: 41c2685c805e
---

# Search

The sidebar holds a search that finds everything the interface contains: a page, a tab, a
setting, a device, a group, a room, a scene or a schedule. It also takes a **tile code**, such as
`9.8`, which leads straight to a given setting, in any language.

![Search for code 9: the Radio page, then its numbered tiles](v3/img/recherche-code){ .on-glb width="247" }

## Opening the search { #open }

The `Search…` field sits at the top of the sidebar. The `/` key or ++ctrl+k++ puts the cursor in
it wherever you are; `/` does nothing while you are filling in a field.

| Screen | Where the search is |
|---|---|
| Computer, sidebar expanded | at the top of the bar |
| Computer, sidebar collapsed | the magnifier: a click, or the `/` key, expands the bar and puts the cursor in it. The bar then stays expanded, as if you had chosen so in [Preferences › Appearance](controller/preferences/index.md#sidebar) |
| Phone (under 768 px) | at the top of the ☰ menu; keyboard shortcuts do not apply there |

## Searching by name { #by-name }

Type one or more words: case and accents do not matter, and every word must be found in the
result. Results are sorted by category, four per category, with a `See all` button when there
are more.

| Category | What the search reads | Example |
|---|---|---|
| **Pages** | the name of the pages and of their tabs | “transmission” finds **Radio › Transmission** |
| **Devices** | the name, the room and the type | “kitchen” finds **Sink window** and **French window**, placed in the Kitchen room |
| **Groups** | the name, the room and the names of the member devices | “sink” also finds the groups that contain **Sink window** |
| **Rooms** | the name | “kitchen” finds the **Kitchen** room |
| **Scenes** | the name and the names of the scene's devices | “nap” finds the **Nap** scene |
| **Schedules** | the targeted device or scene, the name and the times | “07:30” finds the 7:30 schedules |
| **Settings** | the title of each tile, with its page and its tab | “power” finds **Frequency and power**, *Radio › Transmission* |

The name of a device, a group or a scene followed by the name of a tab leads straight to that
tab: “sink settings” offers **Sink window › Settings**.

### What a result opens { #open-result }

| Result | What opens |
|---|---|
| Page | the page, on the tab shown |
| Setting | the page and tab of the tile, unfolds the manual settings that hide it if needed, then the tile lights up for a moment |
| Device, group | its [control window](dashboard/control-window.md), without leaving the current page; the gear at the end of the line opens its settings instead |
| Room | the **Home** page, filtered on that room |
| Scene, schedule | its sheet |

With the keyboard: ++arrow-up++ and ++arrow-down++ move from one result to the next, ++enter++
opens the highlighted result, ++shift+enter++ opens the settings of a device or a group, ++esc++
clears the search, then leaves the field.

## Tile codes { #codes }

Every tile of the interface carries a fixed code, such as `9.8`: the first number is the page,
the second the tile within that page.

A tile title changes with the language, and sometimes from one version to the next; two tiles on
different pages can also share a title (**Behavior**, **Summary**). The code is short, the same in
every language, and points at one tile only. It is mostly for asking for help or giving it:
“type 9.8 in the search” leads to the right setting, whether the interface is in French, English
or German.

Codes are hidden by default. To show them in a small badge at the top right of each title, set
**Tile codes** to `Yes` in [Preferences › Appearance](controller/preferences/index.md#appearance),
**Display mode** tile, then save. This choice belongs to the browser, not to the controller.
Hidden or not, a code typed in the search works, and the results of the **Settings** category
recall theirs at the end of the line.

### Typing a code { #type-a-code }

Type the code in the search, with a dot or a comma (`9.8` or `9,8`):

| You type | The search offers |
|---|---|
| `9.8` | the **Frequency and power** tile: the **Radio** page opens on the **Transmission** tab, unfolds the manual settings that hide it, and the tile lights up for a moment |
| `9` | the **Radio** page, then all its numbered tiles, from `9.1` to `9.18` (screenshot above) |
| `13.5` | the **Travel time** tile, then the list of your devices: it belongs to a given device, pick which one, for example **Sink window** |

When badges are shown, hover over the one of a title (or tap it on a phone): a tooltip recalls
the code to type.

A tile your controller does not show stays in the results, greyed out, marked
*not on this controller*; a tile hidden by another setting is reported instead of being opened.

### The direct link { #link }

Add `#ref/` and the code to the controller's address: `http://192.168.1.40/#ref/9.8` opens the
same tile, and `http://192.168.1.40/#ref/13.5` opens the search on the choice of device. If the
interface is protected by a PIN code or a password, it is asked first, then the tile opens.

### Codes that do not move { #stability }

!!! tip "Good to know"

    A code given in an answer or on a forum points at the same tile for the whole of v3, whatever
    version is installed:

    * a new tile takes the next free number of its page;
    * a tile that moves to another page gets a new code, and the old one still leads to it;
    * the code of a removed tile is never given again: the search says it is no longer used;
    * numbering is only put back in order at the next major version, v4.

## All codes { #code-list }

The tables below are taken from the interface when this page is published. Pages without a
numbered tile are listed too: their number alone opens the page from the search.

<!-- tile-codes:start -->

### 1 · Dashboard { #page-1 }

See the [Dashboard](dashboard/index.md) page.

No numbered tile on this page.

### 2 · Home { #page-2 }

See the [Home](home/index.md) page.

No numbered tile on this page.

### 3 · Scenes { #page-3 }

See the [Scenes](home/scenes/index.md) page.

These tiles belong to a given item: after the code, the search asks which one.

| Code | Tile | Tab |
|---|---|---|
| `3.1` | What the scene does | Devices |
| `3.2` | Good to know | Devices |
| `3.3` | Name and room | General |
| `3.4` | Behavior | General |

### 4 · Schedules { #page-4 }

See the [Schedules](home/schedules/index.md) page.

No numbered tile on this page.

### 5 · Home Assistant { #page-5 }

See the [Home Assistant](home-automation/home-assistant/index.md) page.

| Code | Tile | Tab |
|---|---|---|
| `5.1` | What is this integration for? | — |
| `5.2` | Install from the Marketplace | — |
| `5.3` | Other method: MQTT discovery | — |

### 6 · MQTT { #page-6 }

See the [MQTT](home-automation/mqtt/index.md) page.

| Code | Tile | Tab |
|---|---|---|
| `6.1` | Broker address | — |
| `6.2` | Credentials | — |
| `6.3` | Naming | — |
| `6.4` | Topic preview | — |
| `6.5` | Automatic discovery | — |
| `6.6` | Preview | — |

### 7 · Triggers { #page-7 }

See the [Triggers](home-automation/triggers.md) page.

No numbered tile on this page.

### 8 · Network { #page-8 }

See the [Network](controller/network/index.md) page.

| Code | Tile | Tab |
|---|---|---|
| `8.1` | Connection type | [Connection](controller/network/index.md#summary) |
| `8.2` | Summary | [Connection](controller/network/index.md#summary) |
| `8.3` | Ethernet board | [Ethernet](controller/network/index.md#ethernet) |
| `8.4` | Settings of this board | [Ethernet](controller/network/index.md#ethernet) |
| `8.5` | Manual settings | [Ethernet](controller/network/index.md#ethernet) |
| `8.6` | Nearby networks | [Wi-Fi](controller/network/index.md#wifi) |
| `8.7` | Wi-Fi | [Wi-Fi](controller/network/index.md#wifi) |
| `8.8` | Wi-Fi options | [Wi-Fi](controller/network/index.md#wifi) |
| `8.9` | Name and discovery | [Access](controller/network/index.md#advanced) |
| `8.10` | IP address | [Access](controller/network/index.md#advanced) |
| `8.11` | Fallback network | [Access](controller/network/index.md#advanced) |

### 9 · Radio { #page-9 }

See the [Radio](controller/radio/index.md) page.

| Code | Tile | Tab |
|---|---|---|
| `9.1` | Frequencies in use | — |
| `9.2` | Reception wizard | [Reception](controller/radio/index.md#reception) |
| `9.3` | Receive — remotes | [Reception](controller/radio/index.md#reception) |
| `9.4` | About reception | [Reception](controller/radio/index.md#reception) |
| `9.5` | Decoding | [Reception](controller/radio/index.md#reception) |
| `9.6` | Back to factory values | [Reception](controller/radio/index.md#reception) |
| `9.7` | Transmit — devices | [Transmission](controller/radio/index.md#transmission) |
| `9.8` | Frequency and power | [Transmission](controller/radio/index.md#transmission) |
| `9.9` | Command sequencing | [Transmission](controller/radio/index.md#transmission) |
| `9.10` | About transmission | [Transmission](controller/radio/index.md#transmission) |
| `9.11` | Your controller | [Hardware](controller/radio/index.md#hardware) |
| `9.12` | GPIO assignment | [Hardware](controller/radio/index.md#hardware) |
| `9.13` | Radio module pins | [Hardware](controller/radio/index.md#hardware) |
| `9.14` | Frames received | [Log](controller/radio/index.md#log) |
| `9.15` | Activity | [Log](controller/radio/index.md#log) |
| `9.16` | Transmission test | [Log](controller/radio/index.md#log) |
| `9.17` | Transmitters heard | [Log](controller/radio/index.md#log) |
| `9.18` | Repeated remotes | [Repeater](controller/radio/index.md#repeater) |

### 10 · Security { #page-10 }

See the [Security](controller/security.md) page.

| Code | Tile | Tab |
|---|---|---|
| `10.1` | Protection mode | — |
| `10.2` | Scope | — |

### 11 · Preferences { #page-11 }

See the [Preferences](controller/preferences/index.md) page.

| Code | Tile | Tab |
|---|---|---|
| `11.1` | Language | [Language & region](controller/preferences/index.md#region) |
| `11.2` | Date and time | [Language & region](controller/preferences/index.md#region) |
| `11.3` | Geographic position | [Language & region](controller/preferences/index.md#region) |
| `11.4` | Display mode | [Appearance](controller/preferences/index.md#appearance) |
| `11.5` | Sidebar | [Appearance](controller/preferences/index.md#appearance) |
| `11.6` | Accent color | [Appearance](controller/preferences/index.md#appearance) |
| `11.7` | Category colors | [Appearance](controller/preferences/index.md#appearance) |
| `11.8` | Haptic & visual feedback | [Appearance](controller/preferences/index.md#appearance) |

### 12 · System { #page-12 }

See the [System](controller/system/index.md) page.

| Code | Tile | Tab |
|---|---|---|
| `12.1` | Installed version | [Updates](controller/system/index.md#update) |
| `12.2` | Automatic check | [Updates](controller/system/index.md#update) |
| `12.3` | Channel | [Updates](controller/system/index.md#update) |
| `12.4` | Manual installation | [Updates](controller/system/index.md#update) |
| `12.5` | Backup | [Backup](controller/system/index.md#backup) |
| `12.6` | Restore | [Backup](controller/system/index.md#backup) |
| `12.7` | Reset | [Backup](controller/system/index.md#backup) |
| `12.8` | Hardware | [System status](controller/system/index.md#status) |
| `12.9` | Operation | [System status](controller/system/index.md#status) |
| `12.10` | System memory (RAM) | [System status](controller/system/index.md#status) |
| `12.11` | Flash memory | [System status](controller/system/index.md#status) |
| `12.12` | Firmware space | [System status](controller/system/index.md#status) |
| `12.13` | Preventive restart | [System status](controller/system/index.md#status) |
| `12.14` | Firmware log | [Troubleshooting](controller/system/index.md#troubleshoot) |
| `12.15` | Last crash | [Troubleshooting](controller/system/index.md#troubleshoot) |
| `12.16` | Browser | [Troubleshooting](controller/system/index.md#troubleshoot) |
| `12.17` | Help | [About](controller/system/index.md#about) |
| `12.18` | Project credits | [About](controller/system/index.md#about) |
| `12.19` | Project contributors | [About](controller/system/index.md#about) |

### 13 · Devices { #page-13 }

See the [Devices](home/devices/edit.md) page.

These tiles belong to a given item: after the code, the search asks which one.

| Code | Tile | Tab |
|---|---|---|
| `13.1` | Identity | [General](home/devices/edit.md#general) |
| `13.2` | Summary | [General](home/devices/edit.md#general) |
| `13.3` | Activity | [General](home/devices/edit.md#general) |
| `13.4` | Setup | [Settings](home/devices/edit.md#settings) |
| `13.5` | Travel time | [Settings](home/devices/edit.md#settings) |
| `13.6` | Contact | [Settings](home/devices/edit.md#settings) |
| `13.7` | Behavior | [Settings](home/devices/edit.md#settings) |
| `13.8` | "My" position | [Settings](home/devices/edit.md#settings) |
| `13.9` | Communication | [Settings](home/devices/edit.md#settings) |
| `13.10` | Virtual remote | [Settings](home/devices/edit.md#settings) |
| `13.11` | Sensitive area | [Settings](home/devices/edit.md#settings) |
| `13.12` | Slat tilt | [Settings](home/devices/edit.md#settings) |

### 14 · Groups { #page-14 }

See the [Groups](home/groups/edit.md) page.

These tiles belong to a given item: after the code, the search asks which one.

| Code | Tile | Tab |
|---|---|---|
| `14.1` | Name and room | [General](home/groups/edit.md#general) |
| `14.2` | Behavior | [General](home/groups/edit.md#general) |
| `14.3` | Communication | [General](home/groups/edit.md#general) |
| `14.4` | Sensitive area | [General](home/groups/edit.md#general) |

<!-- tile-codes:end -->

## Related pages

* [Getting started](getting-started.md)
* [Start page](start-page.md#menu), for the sidebar that holds the search
* [System](controller/system/index.md), for the log and the last crash to attach to a request
  for help
