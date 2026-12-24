---
fr_source: 18c06063a62e
---

# Web installer

![Web installer, Connection step](tools/img/installateur-web-1){ .on-glb }

Writes the firmware to your ESP32 **over the USB cable, from the browser**. It replaces esptool,
PlatformIO and any other tool to install: the page opens the serial port itself and drives the
chip.

[Open the web installer](https://xkain.github.io/ESPSomfy-RTS/installer/){ .md-button .md-button--primary }

## Why it exists { #why }

The ordinary update of a controller already in service is done **from its interface**, over the
network — the controller downloads its new version by itself. The web installer is for the cases
where that path does not exist or no longer responds:

- **first build**: a new board has no firmware yet, so no interface;
- **controller that no longer starts**: no more Wi-Fi, no more page, no more update;
- **changing line**: moving from a 2.x to a 3.x, or going back;
- **starting clean**: erasing a configuration that has become inconsistent.

In all other cases, updating over the network is simpler and **loses nothing**.

## What you need { #requirements }

- **Chrome, Edge, Brave, Opera, or Firefox (from version 151, May 2026)**, on a computer. Safari
    cannot talk to the serial port; the page warns you and offers
    [web.esphome.io](esphome-installer.md) as a fallback. On a Firefox version older than 151,
    the same warning shows.
- A **USB data cable**. Many cables only carry power: they charge a phone but carry no signal.
    This is the first cause of failure.
- The **USB-serial converter driver** of your board, CP2102 or CH340 depending on the model.

## Before installing, back up { #back-up-first }

!!! danger "Warning"

    Installation starts with a **complete erase of the memory**. Everything disappears:

    | What is lost | Consequence |
    |---|---|
    | Wi-Fi credentials | the controller starts again as an access point, to be set up again |
    | Declared devices | to declare again one by one |
    | Paired remotes and rolling codes | **the motors will no longer respond** until pairing is redone |
    | Schedules, groups, settings | to enter again |

From the controller's interface, **Controller › System › Backup**, the `Back up` button produces a
file that contains all of this. After installation, `Restore a backup` in the same place gives
you back your installation intact, rolling codes included.

If the controller no longer starts, this backup is of course no longer possible — all the more
reason to keep one ahead of time.

## How it goes { #how-it-goes }

The installer moves through **four steps**, recalled at the top of the page: `Connection`,
`Hardware`, `Version`, `Installation`. Each shows in turn, with `Back` to return to the previous
one and `Continue` to move to the next.

### 1. Connection { #connection-step }

Plug in the controller, then click `Connect`. The browser, not the page, opens a window that
lists your computer's serial ports: choose yours. The installer then moves on to the `Hardware`
step by itself.

**No port in the list?** Four causes, in order of frequency: a charging cable without data wires,
missing USB-serial driver, incompatible browser, or controller plugged in *after* the window
opened. Change the cable, check the driver, then try again.

### 2. Hardware { #hardware-step }

**Which hardware are you installing?** lists the generic ESP32 boards.
`Continue` stays grayed out as long as no board is chosen.

#### ESP32 boards { #boards-tab }

![Web installer, Hardware step, ESP32 boards](tools/img/installateur-web-2){ .on-glb }

Each board of the catalog shows with its characteristics and a **score out of 5 stars**,
from the best scored to the lowest.

| Board | Particularity | Score |
|---|---|---|
| ESP32 + PSRAM | dual core, 520 KB of RAM, with PSRAM | 5/5 — Recommended |
| ESP32-S3 | dual core, 512 KB, native USB | 5/5 — Recommended |
| ESP32 | dual core, 520 KB | 4/5 — Workable |
| ESP32-C6 | single core, 512 KB, native USB | 3/5 — Workable |
| ESP32-C3 | single core, 400 KB | 1/5 — Limited |
| ESP32-C5 | single core, 384 KB, native USB | 1/5 — Limited |

!!! note "ESP32-C6"

    All ESP32-C6 boards with 4 MB of flash or more are suitable, like the other chips. See
    [Components](../hardware/components.md).

!!! warning "ESP32-C5"

    Limited support, not recommended: the firmware has very little working memory there. See
    [Components](../hardware/components.md#esp32-c5-devkitc-1).

**Understanding the score.** This link, under the grid, unfolds the explanation of the score and
its three zones.

![Web installer, explanation of the score](tools/img/installateur-web-3){ .on-glb }

The score adds up four hardware characteristics:

| Characteristic | Points | Why |
|---|---|---|
| Dual core | 2 | the network stack runs on its own core; on a single core, it shares the application's and copes less well with load |
| Internal RAM | 2 (512 KB or more), 1 (400 KB or more) | the margin before fragmentation when several browsers are connected |
| Native USB | 1 | installation without a USB-serial driver; **does not affect network stability**, only installation comfort |
| PSRAM | 1 | Wi-Fi and large blocks are placed there, which leaves more internal memory to the network stack; only the ESP32 + PSRAM entry enables it, the S3 firmware ignores the PSRAM some of these boards carry |

Three zones follow from it:

- **Recommended (5/5)**: dual core and full memory, plus one more asset (native USB or PSRAM);
- **Workable (3 or 4/5)**: a compromise, single core offset by the memory and native USB, or
  dual core without an extra asset;
- **Limited (2/5 or less)**: single core without real compensation, the thinnest margin in the
  catalog.

A low score does not mean "does not work": only a smaller margin when the controller is under
heavy load.

!!! tip "The choice of board matters"

    ESP32 boards are cheap: better to invest a little more in a well-rated board, on which
    ESPSomfy-RTS will run **comfortably**, than to look for the cheapest and live with its
    limits. An **ESP32 with PSRAM (WROVER)** or an **ESP32-S3** (5/5) is the best choice; a
    classic **ESP32** (4/5) remains a very good compromise.

### 3. Version and language { #version-step }

![Web installer, Version and language step](tools/img/installateur-web-5){ .on-glb }

**Version to install** offers the **last five published versions**, directly installable; those
with no image for the chosen hardware are grayed out. Older ones are listed too, grayed out and
marked "manual upload": they
still exist, and are installed through [Upload](#upload). A **pre-release** shows a warning: it is
published to be tried out, not for everyday use.

Next to it, **Device language** chooses the interface language from the first startup. The list
is sorted by language name, and your browser's is preselected. **English only** installs the
controller as it leaves the factory. English is always installed, in addition to the chosen
language: it is the interface's fallback language.

This choice only shows for versions that publish their language images. A version without
language images starts in English. In every case, other languages are added afterwards from
[Manage languages](../v3/controller/preferences/languages.md).

A reminder announces what comes next: the installation completely erases the controller and takes
about two minutes. `Install` starts it.

### 4. Installation { #installation }

![Web installer, writing the firmware](tools/img/installateur-web-9){ .on-glb }

The step follows the installation, **to leave alone**:

1. **Connecting to the device.** The installer opens the link with the chip and recognizes it:
   *Device found* followed by its model. If the image does not support this chip, an error
   message says so and the installation stops.
2. **Downloading the firmware.** The image is fetched by your browser, never by an intermediate
   server.
3. **Erasing the flash memory.** The whole memory is erased, as announced above: the backup must
   therefore have been made **before** starting the installation.
4. **Writing the firmware.** A bar and a percentage follow the writing. If you chose a language,
   its image is written right after, in the same installation. **Do not unplug the controller and
   do not close the tab** before the end.

The `Show logs` link unrolls the technical detail of each event, and its `Download` button turns
it into a text file, useful to attach to a request for help if the installation fails. On
failure, `Close` takes you back to the `Version` step.

!!! note "“Couldn't connect to the device”"

    Try again, or hold the board's **BOOT** button down while you click `Install` (see
    [Boards that do not enter write mode on their own](#write-mode)).

### Installation complete { #done }

![Web installer, installation complete](tools/img/installateur-web-10){ .on-glb }

The controller restarts by itself. Having no Wi-Fi credentials any more, it opens after a few
seconds its **[fallback access point](../help/access-point.md)**, named after its hostname:
`ESPSomfyRTS` by default. Connect to it to run the first startup wizard, then restore your
backup.

`Serial console` opens the [console](#logs) to follow this first startup; `Start over` goes back
to the `Connection` step.

## Boards that do not enter write mode on their own { #write-mode }

Some boards do not enter write mode by themselves. **Hold the BOOT button down** before clicking
`Install`, and release it once the erase is finished and the writing has started. At the end,
the board leaves this mode by restarting on its own.

## Uploading a file { #upload }

`Back` from the `Hardware` step returns to the `Connection` step, which has become **Device
connected**. It then offers `Continue`, `Upload`, and two icon buttons: **Logs** (the
[serial console](#logs)) and **Disconnect**.

![Web installer, device connected](tools/img/installateur-web-6){ .on-glb }

`Upload` is for installing a file you downloaded yourself: a version grayed out in the list, or
an image you built. Only **complete images** are suitable: they contain the bootloader, the
partition table, the rescue firmware (on v3), the firmware and the interface, and are therefore
written correctly whatever is already on the chip. The `.zip` archive is given as is, no need to
extract it.

The **Install a file** window has two tabs, **v3.x images** and **v2.x images**. They filter
nothing: they only explain the naming convention of the file you have. The right tab opens by
itself when you choose a file. `Install` then starts the same [Installation step](#installation).

### Understanding a file name { #file-names }

The **chip model is deduced from the file name**: keep the original name. If it says nothing, the
installation is refused rather than guessed, because writing an ESP32-C3 image to an ESP32 would
only produce a mute controller.

**v3.x images**: the key term is **factory**.

![Web installer, v3.x images](tools/img/installateur-web-7){ .on-glb }

```text
ESPSomfyRTS_[1]_factory_[2]_[3].zip
```

1. **Version** of the image, for example `v3.0.0`;
2. **Board**: `esp32`, `esp32psram`, `esp32c3`, `esp32c5`, `esp32c6` or `esp32s3`;
3. **Option**: a hardware variant. This part is **absent** from images for generic boards.

Example: `ESPSomfyRTS_v3.0.0_factory_esp32.zip`.

**v2.x images**: the key term is **onboard**.

![Web installer, v2.x images](tools/img/installateur-web-8){ .on-glb }

```text
SomfyController.onboard.[1]_[2].bin.zip
```

1. **Board**: `esp32`, `esp32wrover`, `esp32c3`, `esp32s2` or `esp32s3`;
2. Flash **memory**, `4mb` or `8mb`. Present on the ESP32-S3 images only, absent everywhere else
   (and the `_` before it along with it).

Examples: `SomfyController.onboard.esp32c3.bin.zip`,
`SomfyController.onboard.esp32s3_4mb.bin.zip`.

## The serial logs { #logs }

The terminal icon button, **Logs**, at the `Connection` step once the controller is connected, or
`Serial console` at the end of the installation, opens a console that shows, timestamped,
**everything the controller writes to the serial port**: the same stream as an IDE's serial
monitor.

![Web installer, serial console](tools/img/installateur-web-11){ .on-glb }

It is the diagnosis tool when nothing else answers: a controller that restarts in a loop, gets no
IP address or crashes at startup says so here.

Four commands: `Reset device` (restarts it without unplugging, handy to see the startup from the
first line), `Download` the log as a text file, `Clear` the display, `Stop` reading to free the
port. The green dot, at the bottom left, blinks as long as reading is in progress.

!!! note "Note"

    The serial port cannot be shared. As long as the console is open, no installation is
    possible — and the other way round. The page closes the console by itself when you start an
    installation.

## What does not leave your computer { #stays-local }

The firmware is downloaded from the site to **your browser**, then written directly to the ESP32
over the cable. It goes through no intermediate server, and nothing the controller says in the
logs is sent anywhere.

## If this installer does not work { #if-it-fails }

Your board is not detected, the writing fails along the way, or nothing happens despite a good
cable? There is a **second path**, independent of this page: the ESPHome project's flashing tool,
**web.esphome.io**. It writes the same image, with its own screens.

The full step-by-step procedure is on the
[Fallback installer: web.esphome.io](esphome-installer.md) page.
