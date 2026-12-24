---
fr_source: 40b495ee44e8
---

# Geolocation

Finds the **GPS coordinates of your home** and sends them to the controller, in one go.

![geolocation 1](tools/img/geolocalisation-1){ .on-glb }

[Open the geolocation page](https://xkain.github.io/ESPSomfy-RTS/geolocalisation/){ .md-button .md-button--primary }

## Why it exists { #why }

The controller can trigger a schedule "at sunrise" or "at sunset" rather than at a fixed time — a
device that follows the season without anyone touching it. But these two moments are not computed
from the time: they depend on **where you are**, and vary by more than an hour between the north
and the south of the same country.

The controller therefore needs a latitude and a longitude. It has no way to guess them: no GPS, no
geolocation service, and the IP address of a home network says little. This page provides them.

**You only need it once**, unless you move. And you do not need it at all if you only schedule at
fixed times.

High precision is pointless: the page actually rounds the position to a hundredth of a degree
(about 1 km), which only shifts sunrise by a second or two. The name of your town is perfectly
enough, no need to look for your street.

## Two ways to get the position { #two-ways }

### Automatic detection { #detect }

**Detect my position** asks the browser for the position, and the browser will ask for your
consent. It is the shortest path, and the most discreet: the position **goes nowhere**, it stays in
the page until you send it to your controller.

Depending on the machine, the precision comes from GPS, surrounding Wi-Fi or the network address —
plenty in every case.

![geolocation 2](tools/img/geolocalisation-2){ .on-glb }


If you refuse permission, or if the browser cannot answer, the page tells you so and manual entry
remains.

### Enter manually { #manual }

Type a **town or a postcode**, optionally filtering by country, then choose a suggestion from the
list. The position is only kept once you choose.

This search queries **OpenStreetMap**: the name you type leaves your machine. It is the only place
on the site where this happens. If that bothers you, automatic detection does not need it.

![geolocation 3](tools/img/geolocalisation-3){ .on-glb }

## Sending to the controller { #send }

Once the position is kept, the **Send to the device** tile shows the coordinates and the
*Position set* badge. Two paths are then open.

![geolocation 4](tools/img/geolocalisation-4){ .on-glb }

### Send directly { #send-directly }

The **Your ESPSomfy-RTS address** field expects the controller's name or IP on your network —
`espsomfyrts.local` by default, which suits most installations. An IP (`192.168.1.42`) does just as
well, and is safer if local name resolution is unreliable.

Two behaviors, depending on how you got here:

| You opened the page… | What happens |
|---|---|
| from the controller's interface | the coordinates go back to the original tab, and **this tab closes** — your interface stays where you left it |
| directly, through a bookmark or a link | the browser **goes to the controller**, passing it the coordinates in the address |

The first case is the most comfortable: start from the button provided in the controller's
interface rather than opening the page on its own.

A badly written address is refused before anything leaves, rather than sending you to a page that
does not exist.

### Copy the coordinates { #copy }

**Copy coordinates** puts them on the clipboard. Useful if the controller cannot be reached from
this computer, or if you prefer to paste them by hand into its settings.

## When it refuses { #errors }

| Message | What it means |
|---|---|
| *Geolocation is not supported by your browser.* | the browser does not have the interface, or the page is not served over HTTPS |
| *GPS error* | you refused permission, or the system could not locate the machine |
| *No results.* | spelling, or wrong country: specify the country, or try another spelling |
| *Search failed* | no Internet access, or OpenStreetMap unavailable |
| *Pick a position above first.* | you typed a town without choosing a suggestion from the list |
| *Invalid device address.* | the name or IP entered is not an acceptable address |

!!! tip "An installation erases everything"
    Installing a firmware from the web installer erases the whole memory before writing,
    including these settings. See [Web installer](web-installer.md#back-up-first).
