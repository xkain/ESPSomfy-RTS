---
fr_source: 0b74e32d6318
---

# Preferences

The **Preferences** page sets the interface language, the controller's time and position, and the
look of the interface. It reads as two tabs.

The hostname and SSDP broadcast are in [Network connection](../network/index.md), update checking
in [System](../system/index.md#update), and access security in
[Controller security](../security.md).

## The banner { #banner }

The banner, on the left on a computer and at the top of the page on a tablet and a phone, shows
the time and the date in the chosen **Time zone**, for example *23:18* and
*Tuesday, December 15 · Europe/Paris*. They are calculated by your browser from your computer's
or phone's clock: they show whether the time zone is right, not whether the controller is on
time. The banner also sums up the **Language**, the **Time zone** and the **Theme** in use:
directly on a computer, behind the **Details** button on a tablet.

On a phone, the banner keeps only one summary line: its ⋮ menu offers **Details**, which opens
this information in a panel, and **Help on this page**.

## Language & region { #region }

![Preferences, Language & region tab](v3/img/preferences-region){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Language** | the interface language; `Manage languages` opens the language manager, see [Manage languages](languages.md) |
| **Date and time** | the **Time zone**, on which the switch to daylight saving time also depends, and the **NTP server**, which gives the exact time to the [schedules](../../home/schedules/index.md) (`pool.ntp.org` by default) |
| **Geographic position** | **Latitude** and **Longitude** of your home, for schedules at sunrise or sunset, see [Geographic position](#position) |

To go further: [Manage languages](languages.md).

### Geographic position { #position }

A [schedule](../../home/schedules/index.md) can trigger at sunrise or sunset rather than at a
fixed time. These two moments depend on where you are, and the controller has no way of guessing
it: it needs a latitude and a longitude. Once is enough, unless you move, and the name of your
town is precise enough. Not needed if you only schedule at fixed times.

The tile does not show while the controller is on its
[fallback access point](../../../help/access-point.md).

!!! note "Privacy: your coordinates stay in the controller"

    They are **rounded to 2 decimal places** (about 1 km) before being saved: enough for a
    calculation to the minute, without keeping your exact address. They are only used for the
    local calculation of sunrise and sunset, and the controller sends them nowhere: neither to
    the Internet, nor to MQTT.

Three ways to fill in the fields, from the simplest to the most manual:

| Method | How | What leaves your browser |
|---|---|---|
| `Location via GitHub assistant` | opens the [geolocation assistant](../../../tools/geolocation.md) in a new tab, served over HTTPS: detection by the browser or search by town. The chosen position comes back to fill in the tile's fields, and the assistant's tab closes | nothing with detection; with search, the town name or postcode typed, sent to OpenStreetMap |
| `Location via browser` | reads the position on the spot. This button only shows if the page is served over HTTPS or from `localhost`: this is not the case of the controller, served over HTTP on the local network | nothing |
| Typing or pasting | a `latitude, longitude` pair pasted in one go, copied from a map for example, is split across the two fields | nothing |

The fields filled in by the assistant or the browser are treated as typed: check them, then save.
To remove the position, empty both fields and save: schedules at sunrise or sunset then stay
inactive.

| Message | What it means |
|---|---|
| *Your browser does not support geolocation.* | the browser lacks the required interface |
| *Location access was denied or unavailable. Enter the coordinates manually.* | you refused the permission, or the system could not locate the machine |
| *Latitude must be between -90 and 90.* / *Longitude must be between -180 and 180.* | a value out of range was typed; the controller refuses it too |

## Appearance { #appearance }

![Preferences, Appearance tab](v3/img/preferences-appearance){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Display mode** | `Automatic` (follows the browser's light or dark setting), `Light` or `Dark`. Below, **Tile codes** (`No` by default) shows, on `Yes`, the code of each tile at the top right of its title, for this browser only: see [Tile codes](../../search.md#codes) |
| **Sidebar** | `Automatic`, `Expanded` or `Collapsed`, see [Sidebar](#sidebar) |
| **Accent color** | six shades to choose from, or `Other…` for any color |
| **Category colors** | one color per category (**Devices**, **Groups**, **Rooms**, **Scenes**, **Schedules**), which tints the pages, the windows and the entries of that category; on `No`, the original colors |
| **Haptic & visual feedback** | press confirmations, specific to this browser, see [Haptic & visual feedback](#feedback) |

### Sidebar { #sidebar }

![Sidebar expanded, then collapsed](v3/img/preferences-barre-laterale){ .on-glb width="384" }

`Automatic` collapses the bar into a column of icons when the window is less than 1,100 px wide.
The button at the top of the bar changes this setting and saves it right away, without going
through the save bar. On a phone, below 768 px, the bar becomes a menu opened by the ☰ button:
this setting changes nothing there.

### Haptic & visual feedback { #feedback }

These settings are saved **in your browser**, not on the controller: they only apply to the
browser where you set them.

| Setting | Effect |
|---|---|
| **Control buttons** | `Pressed`, `Flash / Glow` or `None` when pressing the command buttons (up, down, My, toggle and [virtual remote](../../dashboard/virtual-remote.md)); useful if the radio activity indicator is disabled |
| **Navigation & cards** | the same choice for the general buttons, the cards and the other interactive elements |
| **Forms & settings** | `Yes` / `No`: highlights the field, the menu or the option you select |
| **Vibration on touch** | `Yes` / `No`: a short vibration at each interaction, on a touch screen only; grayed out with "Not supported by this device or browser." elsewhere |

## Saving { #save }

A change brings up the save bar at the bottom of the screen, with the number of pending changes;
its list button details them, before and after. `Save` applies them, `Cancel` discards them. The
theme, the accent color, the sidebar and the category colors are saved on the controller, and
included in its backups: they apply to all browsers. Haptic & visual feedback goes through the
same bar, but is saved in this browser only.

## Related pages { #related }

* [Manage languages](languages.md)
* [Geolocation assistant](../../../tools/geolocation.md)
* [Customize the dashboard](../../dashboard/customize.md)
