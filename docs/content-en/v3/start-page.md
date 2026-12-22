---
fr_source: 47f6b6fc102a
---

# Start page

As long as no room, no device and no group exists, the interface opens on a **start page** that
guides the setup in four steps. This page first presents the frame of the interface, the same on
every page, then the start page itself.

For a step-by-step path, from the first power-up to the first device, see
[Getting started](getting-started.md).

![Start page of the interface](v3/img/accueil-page){ .on-glb }

## The frame of the interface { #layout }

### The sidebar { #menu }

![Sidebar, expanded and collapsed](v3/img/accueil-barre-laterale){ .on-glb }

The sidebar holds, from top to bottom:

| Area | What it shows or does |
|---|---|
| **Header** | the logo, the ESPSomfy-RTS name and a button that collapses or expands the bar |
| **Search** | `Search…` finds a page, a setting or an object by its name (see [below](#search)) |
| **Dashboard** | the main screen; under it, the number of devices and how many are open |
| **Home** | its three lists, [Devices](home/devices/index.md), [Groups](home/groups/index.md) and [Rooms](home/rooms.md), each with its count. The arrow collapses these three lines: the counts then move under **Home**, and clicking one of them opens its list. |
| **Scenes**, **Schedules** | [Scenes](home/scenes/index.md) and [Schedules](home/schedules/index.md), with their count |
| **Home automation** | [Home Assistant](home-automation/home-assistant/index.md), [MQTT](home-automation/mqtt/index.md), [Triggers](home-automation/triggers.md) |
| **Controller** | [Network](controller/network/index.md), [Radio](controller/radio/index.md), [Security](controller/security.md), [Preferences](controller/preferences/index.md), [System](controller/system/index.md) |
| **Update available** | only when a newer version exists: its number and `View`, which opens [System](controller/system/updates.md) |
| **Footer** | the network status, the radio and `Reboot` (see below) |

The footer of the bar sums up the controller's status:

| Indicator | What it shows |
|---|---|
| **Wi-Fi** or **Ethernet** | the active link, with a green dot (up) or a red one (down), and the uptime since the last start. On hover: **Controller** (since startup) and the link, **Wi-Fi**, **Ethernet / PoE** or **Access point (AP)** (since the current connection). |
| **Radio** | `Active` or `Disabled`. If the radio activity indicator is turned on in [Customizing the dashboard](dashboard/customize.md#display), the cell lights up at each frame sent or received. |

Above the pages, except on the dashboard, a bar reminds you where you are (the section, the page,
then the open tab or object) and carries `Help on this page`, which opens the page of this
documentation that describes it.

#### Expanded or collapsed bar { #collapsed }

Collapsed, the bar keeps only the icons; each entry's name shows on hover. The **Sidebar**
setting in [Preferences › Appearance](controller/preferences/index.md) chooses:

| Choice | Effect |
|---|---|
| `Automatic` | collapsed when the window is less than 1,100 px wide, expanded beyond |
| `Expanded` | always expanded |
| `Collapsed` | always collapsed |

The button in the bar's header changes this same setting.

#### Search { #search }

The `/` key or ++ctrl+k++ puts the cursor in the search, wherever you are. It finds a page, a
setting, a device, a group, a room, a scene or a schedule, and takes tile codes too: see
[Search](search.md).

### On a phone: the header and the menu { #phone }

Below 768 px, the sidebar leaves the screen:

* **at the top**, the header shows the page title and a back arrow. On the dashboard, it carries
    instead the whole-house commands (up, stop, down), the number of open devices and a ⋯ menu:
    `Add` and `Customize`. The **radio activity** indicator, if turned on, blinks there at each
    frame;
* the **Menu** button (☰), top right, opens the sidebar over the page. Its header then carries
    the controller's name, which opens its detailed status (network, signal, address, uptime,
    last reboot, version), and `Help on this page`. The Home automation and Controller sections
    show as tiles there. A swipe to the left, or the cross, closes it.

![Menu on a phone](v3/img/accueil-menu-telephone){ .on-glb width="300" }

When the network needs your attention, a **banner** shows under the header. Except for the first
one, it leads to the [Network](controller/network/index.md) page:

| Banner | When |
|---|---|
| *You are connected to the controller's own network.* | no network is saved yet and you are on the controller's [access point](../help/access-point.md) |
| *Backup access point: “…” is not responding* | the saved network does not answer and the controller has opened its backup access point |
| *Ethernet cable unplugged: the controller switched to Wi-Fi* | in Ethernet mode with Wi-Fi fallback, the cable no longer answers |
| *Weak Wi-Fi signal* | at -80 dBm or less |

## The start page: four steps { #steps }

*Ready to start? Follow the guide.* The main button always leads to the step to do:
`Set up the network`, `Set your preferences`, `Set up the radio`, then `Add my first device`.
Under it, two links: `Restore a backup`, if you are replacing an old controller, and
`See the guide`, which opens this page.

| Step | What it asks | When it is done |
|---|---|---|
| **1. Connect** | connect the controller to your router, over Wi-Fi or Ethernet | *Done: the controller has joined the Wi-Fi network* (with its name), or *connected to your network over Ethernet* |
| **2. Set your preferences** | the time and location for your schedules, the theme and color | the controller's time zone is the browser's and the location is set |
| **3. Set up the radio** | choose the radio module and turn it on | *The radio is on* |
| **4. Add a device** | pair your first device with its remote in hand | — |

The current step is highlighted. A card still to do, and not waiting for an earlier step,
carries a button to the page that sets it; a done step shows **Done**. Once the radio is on, the
preferences still to set are marked *Recommended*: they do not block adding the first device.

* As long as the controller is not connected to your network, the preferences wait:
    *Available once the controller is connected to the internet, where it gets the time from.*
* The preferences are advised, never blocking: the radio stays reachable before them.
* Step 4 opens only once the radio is on.

The statuses update on their own, at each network or radio change and each time the page is
shown. At the bottom, **What next?** gives three ideas: open at sunrise, close everything in one
go, control from Home Assistant.

!!! note "Note"

    As soon as a room, a device or a group exists, the start page is no longer shown: the
    [dashboard](dashboard/index.md) takes its place.

## Step by step { #step-by-step }

1. **Network**: the [connection wizard](controller/network/connection-wizard.md), or the
    [Network](controller/network/index.md) page.
2. **Preferences**: the [Preferences](controller/preferences/index.md) page, **Language & region** tab.
3. **Radio**: the [Radio](controller/radio/index.md) page and the
    [remote test](controller/radio/remote-test.md). If all your remotes are recognized, no
    radio setting is needed.
4. **First device**: [setting up a device](home/devices/create.md).
