<p align="center">
  <img src="images/banner.png" alt="ESPSomfy-RTS — Firmware for ESP32 + CC1101, 433 MHz" width="100%">
</p>

<p align="center">
  <a href="https://github.com/xkain/ESPSomfy-RTS/releases"><img src="https://img.shields.io/github/release/xkain/ESPSomfy-RTS.svg?style=for-the-badge" alt="GitHub Release"></a>
  <a href="https://github.com/xkain/ESPSomfy-RTS/commits/main"><img src="https://img.shields.io/github/last-commit/xkain/ESPSomfy-RTS?style=for-the-badge" alt="GitHub Activity"></a>
  <a href="https://platformio.org"><img src="https://img.shields.io/badge/PlatformIO-Compatible-orange?style=for-the-badge&logo=platformio&logoColor=white" alt="PlatformIO"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/xkain/ESPSomfy-RTS.svg?style=for-the-badge" alt="License"></a>
  <a href="https://github.com/xkain"><img src="https://img.shields.io/badge/maintainer-xkain-blue.svg?style=for-the-badge" alt="Project Maintenance"></a>
  <a href="https://github.com/xkain/ESPSomfy-RTS/stargazers"><img src="https://img.shields.io/github/stars/xkain/ESPSomfy-RTS?style=for-the-badge&logo=github&color=blue" alt="GitHub stars"></a>
  <a href="https://ko-fi.com/xkain"><img src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white" alt="Support the project on Ko-fi"></a>
</p>

<p align="center">
  <a href="https://xkain.github.io/ESPSomfy-RTS/guide/en/"><b>Documentation</b></a> ·
  <a href="https://xkain.github.io/ESPSomfy-RTS/installer/"><b>Easy install</b></a> ·
  <a href="README_fr.md"><b>🇫🇷 Version française</b></a>
</p>

**Your Somfy RTS devices go smart, without changing a single motor.** ESPSomfy-RTS is a firmware for the ESP32 that, with a CC1101 radio module, behaves like one more remote: it drives your roller shutters, blinds, awnings, curtains and garage doors from its web app, from Home Assistant or over MQTT. Since the motor never answers, it works out the position from the travel time, and it listens to your remotes: a press on one of them updates the position on screen too.

<p align="center">
  <img src="images/showcase-light.webp#gh-light-mode-only" alt="The ESPSomfy-RTS interface on a computer and a phone: dashboard, search, scenes, wizards, device page, schedules" width="100%">
  <img src="images/showcase-dark.webp#gh-dark-mode-only" alt="The ESPSomfy-RTS interface on a computer and a phone: dashboard, search, scenes, wizards, device page, schedules" width="100%">
  <br>
  <sub>Twelve views of the interface, on a computer and a phone. <a href="https://xkain.github.io/ESPSomfy-RTS/">Browse them at your own pace →</a></sub>
</p>

> [!IMPORTANT]
> **What matters is the protocol, not the brand.**
>
> ✅ **RTS**, Somfy's radio protocol (433.42 MHz), and its **RTW** and **RTV** variants, usually found in the motors of the Somfy group's brands (Simu, BFT…) and of other makers (ASA, Mantion…).
>
> ❌ **io** (io-homecontrol), Somfy's other protocol (868 MHz).
>
> **RTS** is a one-way radio: the remote transmits, the motor obeys without answering. **io** is two-way: the motor answers. It is a different technology, which the device can neither receive nor transmit.
>
> To know which one you have, look for the **RTS** or **io** mark on the remote, its manual or the motor. Many product lines exist in both versions under an almost identical name: trust the mark, not the model name. Proven models: [compatible remotes](https://xkain.github.io/ESPSomfy-RTS/guide/en/hardware/compatible-remotes/).
>
> **An io motor is not a lost cause**: an io remote taken apart and wired to the ESP32's pins can be driven with the [IO_Remote](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/hardware/gpio-motor-control/#io-remote) protocol. ESPSomfy-RTS cannot be held responsible for a soldering mistake that damages your remote.

## Features

- **Drive your Somfy RTS devices** from your phone or your computer: roller shutters, blinds, awnings, curtains, garage doors and gates.
- **Everything stays at home**: no account, no cloud. The device drives your devices without the Internet; only the schedules' clock comes from a time server, which can be one on your own network.
- **Motors without a radio too**, driven through relays on the ESP32's pins.
- **Keep your remotes.** Up to 15 per device: the device hears them, and the positions on screen stay right.
- **A spare remote becomes a button**: its presses are passed on to your home automation to run a scene or an automation.
- **Somfy sun and wind sensors**: the device hears them like a remote.
- **A repeater for distant motors**: the device re-sends your remotes' orders to the motors that hear them poorly.
- **The "My" favourite position** is supported, and simulated by the device when the motor has none: it remembers the position and drives the device there.
- **Organise by rooms and groups**: up to 30 devices, 30 rooms and 14 groups, each with a virtual remote that looks like yours ([add yours to the catalogue](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/draw-a-virtual-remote/#propose)).
- **Scenes**: one press sends several devices each to its own position, by hand, from a schedule or from your home automation ([what a scene does](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/home/scenes/)).
- **An interface to your taste**: dashboard layout (detailed or compact cards, in one column or side by side), light or dark theme, accent colour, a press effect on buttons and touch vibration on the phones that support it.
- **Cards that follow the sun**: the sky behind the windows goes from daytime blue to the orange tones of sunrise and sunset, then to night. On by default; just set the device's location.
- **Search finds everything**: a setting, a device, a room or a schedule, from the sidebar ([search](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/search/)).
- **A code for every setting**: each tile of the interface has its own, the same in every language. Type `9.8` in the search and the **Frequency and power** tile opens: handy to find an option again, or to tell someone where it is ([tile codes](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/search/#codes)).
- **Schedule times**, fixed or at sunrise and sunset, without a home automation server.
- **Let yourself be guided.** Wizards walk you through the network, listening to your remotes, then creating each device and group.
- **The documentation one click away**: every page of the interface has a help button that opens its own page in the documentation.
- **Connect it your way**: Wi-Fi, Ethernet or PoE, on most ESP32 boards.
- **A status LED**, if you turn it on, flashes for every command sent and every radio signal received, on your ESP32's built-in LED or one you add, in colour if it is RGB ([settings](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/controller/system/status-led/)).
- **Online updates** in one click, on every supported board: ESP32, ESP32-S3, ESP32-C3, ESP32-C6 and ESP32-C5.
- **Protect it** with a PIN code or a password.
- **Backup and rescue.** Back up your configuration and restore it, choosing what comes back. If something goes wrong, a [rescue firmware](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/controller/system/rescue-firmware/) lets you reinstall the firmware or reset only what is stuck.
- **In your language**: 14 languages, downloaded from the interface, and [what you need to add one](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/language-pack/).
- **Connect it to your home automation**: Home Assistant (all the details below), MQTT or a REST API.

## Detailed features

> [!TIP]
> **Radio, devices, schedules, network, security, integrations and maintenance: all the technical detail is here.**
>
> <details>
> <summary><b>👉 Show the technical specifications</b></summary>
>
> #### Radio
> - **Somfy RTS, RTW and RTV protocols**, 56-bit and 80-bit frames, with each device's rolling code kept across reboots and updates.
> - **Transmit and receive are tuned separately.** A motor keeps its frequency for years, a remote drifts: each side therefore has its own setting.
>   - Transmit: the Somfy standard, 433.42 MHz (RTS) or 433.92 MHz (RTV), adjustable from 433.000 to 434.399 MHz, and transmit power on the CC1101's 11 steps, from −30 to +12 dBm.
>   - Receive: a listening frequency and a bandwidth (58 to 812 kHz) of their own.
> - **A reception wizard listens to your remotes, one after the other.** It reports which ones are decoded, measures the frequency of the others, then proposes a listening frequency and a bandwidth that cover all of them, never narrower than the factory width. A measurement far from the rest is shown to you instead of silently widening the band.
> - **Live band scan** of 433 to 434 MHz in 10 kHz steps, drawn as a graph. The middle of the detection window is taken as the frequency, far more repeatable from one measurement to the next than the top of the peak.
> - **Radio log**: frames received with their signal strength, invalid frames recognised, and the list of transmitters heard.
> - **Transmit queue.** Orders from the web, MQTT, Home Assistant and schedules leave one at a time, with an adjustable delay between two devices (0 to 1 s). A group leaves as a single frame. Stop always goes first and cancels the orders still waiting for the same device. The queue holds 32 orders; refusals are counted.
> - **Frame repeats** from 1 to 40, at least one on 80-bit frames as the original remote does, and a silence between two bursts.
> - **Up to 15 linked remotes per device**, each with a name, plus Somfy sun and wind sensors.
> - **A repeater** that re-sends up to 7 remotes for the motors that hear them poorly.
> - **Up to 14 listened remotes**: presses of unpaired Somfy remotes passed on to your home automation as triggers.
> - **Unique radio addresses**: a duplicate is refused, and renumbered after a load or a restore.
> - **Motors without a radio**, driven through relays on the ESP32's pins.
>
> #### Devices and home
> - **17 device types**: shutters, roller shades, venetian blinds, awnings, curtains (left, centre, right), garage doors and gates with one or three buttons, and one- or two-button dry contact switches.
> - **Slat tilt** in four modes (tilt motor, integrated, tilt only, Euro Tilt), separate up and down tilt times, tilt before or after travel, and a favourite tilt.
> - **Position computed from the travel times**, followed when a physical remote is pressed, with a "My" favourite position. Variable speed between the end stops is accounted for, with a dead zone near the low end stop.
> - **Dry contacts as switches**: On/Off, pulse mode, output mode and state wording per device.
> - **30 devices, 30 rooms, 14 groups, 14 scenes, 30 schedules.**
> - **Scenes**: for each device, a position, a tilt or its "My" position. Commands leave one after the other; a Stop on a device drops it from the running scene, the others carry on.
> - **Whole-home or per-room Open / Stop / Close**, run by the device in a single request.
> - **A virtual remote for every device and every group**, whose shell is picked from a downloadable catalogue; [suggest a shell](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/draw-a-virtual-remote/#propose).
> - Each device page shows **the last command sent and the last remote heard**.
>
> #### Schedules
> - **Run by the device, from its own clock**: no home automation server needed.
> - At a fixed time, or at **sunrise and sunset** with an offset, computed from the device's latitude and longitude.
> - Several times per schedule, chosen days, a position or tilt target for a device or a group, or a scene to run.
> - Network time with time zones, half-hour zones included.
>
> #### Network
> - **Wi-Fi or wired Ethernet**, DHCP or a static address, power over the cable (PoE) where the board allows it.
> - **Ethernet with Wi-Fi fallback** when the cable is unplugged, and a **rescue access point** when no network answers.
> - Wi-Fi reassociates on its own when the gateway stops answering.
> - Ethernet and PoE boards: WT32-ETH01, Olimex ESP32-POE and ESP32-EVB, LilyGO T-Internet POE, Everything Smart EST-PoE-32 and Silicognition wESP32.
> - Reachable at its **`.local` name** (mDNS) and discovered over SSDP.
> - **First-start wizard**: Wi-Fi, Ethernet or both, the device's address and name.
> - **Board presets** set the radio, Ethernet and status LED pins. A pin chosen by hand is checked against its role, with the reason for a refusal.
>
> #### Security
> - **No protection, a 4-digit PIN, or a username and a password**, for the whole interface or for the settings only: commands and dashboards keep working.
> - **Lockout per address**: three wrong attempts lock that address for 15 s, then twice as long, up to 15 min. Nobody can lock you out of your own device.
> - **Secrets never leave the device**: Wi-Fi password, MQTT password and PIN are never sent to the browser.
> - The **rescue access point**, open by default, can be given a password.
> - Requests from another site's page are refused, uploads are authenticated before anything is written, and a value that is too long is refused rather than truncated.
>
> #### Integrations
> - **[ESPSomfy-RTS Enhanced](https://github.com/xkain/ESPSomfy-RTS-enhanced)** for Home Assistant, which also signs in to a protected device.
> - **MQTT with Home Assistant discovery**: position while moving, remote signal strength, uptime, schedules, scenes, groups set to a percentage and a whole-home command.
> - **REST API**, and a **real-time WebSocket** channel for up to 10 clients.
>
> #### Firmware and maintenance
> - **Interface compiled into the firmware**, minified and compressed, served by an asynchronous web server: interface and firmware never drift apart.
> - **A rescue firmware, separate from the main one**, installs every update and resets settings item by item, even when the main firmware no longer starts. It opens after three power cuts in a row, and when a new firmware crashes before 60 s.
> - **Checked updates**: SHA-256, header and partition layout verified before writing; the browser downloads the image and sends it to the device, which carries no TLS client.
> - **Production and Developer channels**; every release stays installable, a downgrade asks for confirmation.
> - **Backup and selective restore**: the file's content is shown item by item, and you tick what comes back.
> - **14 languages**: the one chosen at flash time is built in, up to three more install as packs, downloaded or imported from a file.
> - **Troubleshooting in the browser**: serial output, last crash and cause of the last reboot.
> - **ESP32, ESP32-S3 and ESP32-C3** on Arduino core 2.0.17; **ESP32-C6 and ESP32-C5** on Arduino core 3 (3.3.12, ESP-IDF 5.5).
> - **Status LED**, plain or addressable RGB, on the board's LED or one you add: a flash for every command or frame received, colour of your choice in RGB.
> - **Adjustable interface**: light or dark theme, accent colour, dashboard and header, press effect and touch vibration; every page has its own address.
> - **Sidebar**, automatic, expanded or collapsed, with a search (`/` or Ctrl+K).
> - **Tile codes**, fixed for the whole of v3: type one in the search, or open it as a direct link (`http://<address>/#ref/9.8`). Showing them on the titles is a preference.
>
> </details>

## Reliable day to day

**Orders do not trip over each other.** Home Assistant, a schedule or the whole-home command can target ten devices at once: the device sends them one at a time, with an adjustable delay between two devices, and Stop always goes first. The page answers at once, and the position on screen follows each device's real movement.

**Updates go through a rescue firmware.** It receives the new firmware, checks that it is intact and made for your board before writing anything, then restarts on it. If that firmware crashes within 60 seconds, the device comes back to the rescue firmware instead of staying out of service.

**Protection never turns against you.** Three wrong codes lock out the address that typed them, not the others. A forgotten PIN or a lost network is solved with three power cuts, without reflashing.

## Home Assistant

The device works very well on its own. Add [Home Assistant](https://www.home-assistant.io/) and the [ESPSomfy-RTS Enhanced](https://github.com/xkain/ESPSomfy-RTS-enhanced) integration, and it becomes part of your whole home. The integration installs from the Marketplace (Home Assistant 2026.11 and later) or through HACS, finds the device on your network by itself and signs in even when it is protected by a PIN.

**What you will be able to do:**

- **Drive your devices from anywhere.** If your Home Assistant is reachable from outside, so are your devices and groups, from the Home Assistant app, without opening the device itself to the Internet.
- **Let the house react.** Lower the south-facing blinds above 26 °C, raise them when the weather station reports gusts, open everything when a smoke detector goes off, close the shutters when the last phone leaves home.
- **Turn your weather station into a Somfy sensor.** Home Assistant can announce sun and wind to your motors, as a Somfy sensor would.
- **Control your devices by voice**, from Home Assistant's assistant or the one you linked to it.
- **Turn a spare remote into a button**: each of its presses can run a scene or an automation.
- **Manage everything from a panel in Home Assistant**: devices, groups, schedules, backups and firmware updates, without opening the device's interface.
- **Automatic backups** on the days and at the time you choose; the last five are kept and downloadable.
- **All your devices, nothing to type**: they appear by themselves, with their position, their tilt and the whole-home command, tracked in real time even when you use a physical remote.

On another network (VLAN), add the device by its IP address.

## Get started in 6 steps

1. **[Gather the hardware](https://xkain.github.io/ESPSomfy-RTS/guide/en/hardware/components/)**: an ESP32 board, a CC1101 radio module and 8 Dupont wires. No soldering.
2. **[Install the firmware](https://xkain.github.io/ESPSomfy-RTS/installer/)**: plug the board in over USB and open the web installer in Chrome or Edge. It writes the firmware in the language you pick; nothing to install on the computer.
   *Rather build it yourself? See [Building the firmware](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/build/).*
3. **[Connect](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/getting-started/#connect)**: join the open **ESPSomfyRTS** Wi-Fi network and open `http://192.168.4.1`. The connection wizard links the device to your router, over Wi-Fi or Ethernet.
4. **[Set your preferences](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/getting-started/#preferences)**: time zone and location for sun-based schedules, theme and colour to your liking.
5. **[Set up the radio](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/getting-started/#radio)**: choose your radio module and turn it on, so the device can talk to your motors and hear your remotes.
6. **[Add a device](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/getting-started/#first-device)**: with a remote in hand, the wizard pairs the device as one more remote, then measures the travel times.

Allow about 10 minutes from first power-on to the first device that obeys.

### Already using ESPSomfy-RTS?

Whether your device runs rstrouse's original firmware or my fork, moving to **v3.0.0** takes a USB install: the memory layout changed and a new OTA logic is in place, so an online update is not enough for the move to v3.0.0.

1. **Back up** from your current interface, and write down your Wi-Fi and MQTT passwords: the backup does not contain them.
2. **Install v3.0.0** over USB with the [web installer](https://xkain.github.io/ESPSomfy-RTS/installer/).
3. **Restore the backup**: devices, groups, remotes and rolling codes come back, with nothing to pair again.

Later versions then install online. A backup made before v2.5.0 does not restore the radio pins: check them afterwards. The [migration guide](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/migration/) has the details.

## When nothing answers

| Situation | What to do |
| --- | --- |
| The device is on no network: first start, Wi-Fi changed | It opens its own Wi-Fi network, named after the device (**ESPSomfyRTS** by default), with no password unless you set one. Join it and open `http://192.168.4.1`. |
| Forgotten PIN, interface unreachable, firmware that no longer starts | **Cut and restore the power three times**, each time within 5 seconds of power-on. The device starts its rescue firmware and opens the **ESPSomfy-RESCUE** Wi-Fi network, with no password: join it and open `http://192.168.4.1`. Install a firmware or tick what to reset; nothing is erased without confirmation. |

<p align="center">
  <img src="images/rescue-light.webp#gh-light-mode-only" alt="The three rescue firmware screens on a phone: the home screen in the middle, leading to installing a firmware on the left and to resetting on the right, Network and Security ticked" width="100%">
  <img src="images/rescue-dark.webp#gh-dark-mode-only" alt="The three rescue firmware screens on a phone: the home screen in the middle, leading to installing a firmware on the left and to resetting on the right, Network and Security ticked" width="100%">
  <br>
  <sub>The rescue firmware: reinstall a firmware, or reset only what is stuck.</sub>
</p>

After 10 minutes without activity, the device goes back to its main firmware by itself. Details: [rescue firmware](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/controller/system/rescue-firmware/).

## Hardware

Classic ESP32, ESP32-S3, ESP32-C3, ESP32-C6 and ESP32-C5 are supported. The radio is a CC1101 433 MHz module. Wiring diagrams for each board are on the [components page](https://xkain.github.io/ESPSomfy-RTS/guide/en/hardware/components/).

Each board's score combines four traits: the number of cores and the internal RAM, which make the network connection stable; native USB, which saves installing a driver; PSRAM, which takes the Wi-Fi and large memory blocks and so frees internal RAM. The detail is in the [web installer](https://xkain.github.io/ESPSomfy-RTS/installer/), under "Understanding the score".

| Board | Score | Traits |
| --- | --- | --- |
| **ESP32-S3** | <img src="images/etoiles-5-clair.svg#gh-light-mode-only" alt="5/5" height="16"><img src="images/etoiles-5-sombre.svg#gh-dark-mode-only" alt="5/5" height="16"> Recommended | Dual-core · 512 KB RAM · native USB |
| **ESP32 + PSRAM** | <img src="images/etoiles-5-clair.svg#gh-light-mode-only" alt="5/5" height="16"><img src="images/etoiles-5-sombre.svg#gh-dark-mode-only" alt="5/5" height="16"> Recommended | Dual-core · 520 KB RAM · PSRAM |
| **ESP32** | <img src="images/etoiles-4-clair.svg#gh-light-mode-only" alt="4/5" height="16"><img src="images/etoiles-4-sombre.svg#gh-dark-mode-only" alt="4/5" height="16"> Functional | Dual-core · 520 KB RAM |
| **ESP32-C6** | <img src="images/etoiles-3-clair.svg#gh-light-mode-only" alt="3/5" height="16"><img src="images/etoiles-3-sombre.svg#gh-dark-mode-only" alt="3/5" height="16"> Functional | Single core · 512 KB RAM · native USB |
| **ESP32-C3** | <img src="images/etoiles-1-clair.svg#gh-light-mode-only" alt="1/5" height="16"><img src="images/etoiles-1-sombre.svg#gh-dark-mode-only" alt="1/5" height="16"> Limited | Single core · 400 KB RAM |
| **ESP32-C5** | <img src="images/etoiles-1-clair.svg#gh-light-mode-only" alt="1/5" height="16"><img src="images/etoiles-1-sombre.svg#gh-dark-mode-only" alt="1/5" height="16"> Limited | Single core · 384 KB RAM · native USB |

- **Recommended** (5/5): dual-core and full RAM, plus one extra edge (native USB or PSRAM). The network stack runs on its own core, with a comfortable margin.
- **Functional** (3-4/5): a trade-off. Dual-core with no extra edge, or a single core offset by generous RAM and native USB. A decent margin, though not optimal.
- **Limited** (1-2/5): a single core with little to offset it. The network stack shares the application's core, with the smallest margin: not recommended.

Ready-made units, assembled, flashed and tested, are sold in France only: see the [French README](README_fr.md#boîtiers-prêts-à-lemploi).

## Need help?

- **The documentation** is on [the project site](https://xkain.github.io/ESPSomfy-RTS/guide/en/), in English and French, with a search engine; the GitHub wiki points to it. The site is built with [Zensical](https://zensical.org/).
- **A question, a setting that will not behave** (pairing, wiring, Home Assistant): start with the [FAQ](https://xkain.github.io/ESPSomfy-RTS/guide/en/faq/), then ask in the [discussions](https://github.com/xkain/ESPSomfy-RTS/discussions).
- **A bug**: [open an issue](https://github.com/xkain/ESPSomfy-RTS/issues/new/choose), picking the matching topic. Give the firmware version and the exact board model, and attach the [serial log](https://xkain.github.io/ESPSomfy-RTS/guide/en/tools/serial-logs/) if you can.
- **Contribute without writing code**: add a [language](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/language-pack/) to the interface, or a [virtual remote](https://xkain.github.io/ESPSomfy-RTS/guide/en/v3/contribute/draw-a-virtual-remote/) that looks like yours. A text editor, Python 3 and a browser are all you need.
- **Contribute code**: read the [contribution rules](CONTRIBUTING.md) first. They explain what to discuss before you start, how to present a pull request and what is checked before it is accepted.

## Support the project

ESPSomfy-RTS is free, with no ads and no account to create, and I develop it in my spare time. If it makes your days a little easier, you can [buy me a coffee on Ko-fi](https://ko-fi.com/xkain): it is a lovely way to say thank you and to encourage what comes next. A ⭐ on the repository also helps others find it.

## Licence and credits

ESPSomfy-RTS was created by [Robert Strouse (rstrouse)](https://github.com/rstrouse/ESPSomfy-RTS) and released into the public domain. This fork, including the complete rewrite of the web interface and the rework of the firmware core, is © 2026 xkain and licensed under the [AGPL-3.0-or-later](LICENSE), with attribution terms under section 7(b) ([LICENSE.ADDITIONAL-TERMS](LICENSE.ADDITIONAL-TERMS)). The attribution chain is in [AUTHORS](AUTHORS) and [NOTICE](NOTICE).

Thanks to everyone who helps move the project forward: [y-streibel-uiris](https://github.com/y-streibel-uiris) · [glich34](https://github.com/glich34) · [dirstel](https://github.com/dirstel) · [Peethiplatsch](https://github.com/Peethiplatsch) · [jcrespoc](https://github.com/jcrespoc) · [sledwina](https://github.com/sledwina) · [olliemaller](https://github.com/olliemaller) · [schnidrig](https://github.com/schnidrig) · [FredM67](https://github.com/FredM67)
