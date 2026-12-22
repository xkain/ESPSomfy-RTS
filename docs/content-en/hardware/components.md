---
fr_source: 3b24c36f671a
---

# Components

This guide explains how to build an ESPSomfy-RTS controller. Neither a soldering iron nor advanced development knowledge is required: a few components and Dupont connectors are all it takes.

## Required components { #required-components }

* 1 - ESP32 module
* 1 - CC1101 transceiver module
* 8 - Dupont connector wires (female/female)

## Choosing your ESP32 { #choosing-esp32 }
You first have to choose between a Wi-Fi or an Ethernet connection.

**Minimum specifications**: the board must have at least 4 MB of flash memory.<br>
**Updates**: once the first flash is done, software updates are made remotely (OTA) without touching the module.


### Wi-Fi { #wifi }
Most meet the specifications above.

The supported boards:

* ESP32 (ESP-WROOM-32, D1 mini) <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-S3 <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-C3, not recommended <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-C6 <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-C5, not recommended <span class="rts-fw rts-fw--v3">v3.x</span>
* ESP32-S2 <span class="rts-fw">v2.x</span>

### Ethernet { #ethernet }
The supported Ethernet boards (PoE or wired):

* Wireless Tag WT32-ETH01 <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>
* Olimex ESP32-POE <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>
* Olimex ESP32-EVB <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>
* LILYGO T-Internet POE <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>
* Silicognition wESP32 (all versions) <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>
* Everything Smart EST-PoE-32 <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>


> Note: Ethernet models often have fewer pins available and may require unplugging the CC1101 for the first serial flash.

!!! important "Important"

    Always check your board's configuration. Although these settings are based on the latest manufacturer data, technical specifications can vary from one batch to another. A wrong Ethernet configuration can cause irreversible hardware damage to your ESP32.

??? note "Comparing the chips: why the C3 and the C5 are not recommended"

    The chips are scored as in the [web installer](../tools/web-installer.md#boards-tab).

    | Board | Particularity | Score | Firmware |
    |---|---|---|---|
    | ESP32 (ESP-WROOM-32, D1 mini) | dual core, 520 KB of RAM | 4/5 — Workable | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32 + PSRAM | dual core, 520 KB, with PSRAM | 5/5 — Recommended | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-C3 | single core, 400 KB | 1/5 — Limited | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-S3 | dual core, 512 KB, native USB | 5/5 — Recommended | <span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-C6 | single core, 512 KB, native USB | 3/5 — Workable | <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-C5 | single core, 384 KB, native USB | 1/5 — Limited | <span class="rts-fw rts-fw--v3">v3.x</span> |
    | ESP32-S2 | single core | not scored | <span class="rts-fw">v2.x</span> |

    The score combines the number of cores and the internal RAM (network connection stability),
    native USB (installation without a driver) and PSRAM. The ESP32-S2 is no longer supported on
    v3: it is less capable than the ESP32-C3, which is already at the limit for the firmware.

## Choosing the CC1101 module { #choosing-cc1101 }
Preferred model: the E07-M1101D-SMA (recognizable by its blue PCB). It is the most reliable module for this project, offering the best reception sensitivity and optimal range.

* **Models to avoid**: boards marked D-SUN. Tests have shown poor reliability (hardware failures, unstable reception and a range limited to less than 5 meters).
* **Antenna**: prefer versions with an SMA connector (removable "duck" antenna) rather than soldered spring antennas, for better signal stability.

!!! tip "Tip"

    To identify the right module easily, look for the blue PCB identical to the picture below.
![20260317_225207](img/composants-1.jpg)


### Optimizing the range (antenna) { #antenna }
Although the 5 cm "duck" antenna supplied by default performs surprisingly well, some environments (thick stone walls, stucco, or installation in a server rack) may call for a better signal.

* **Antennas to avoid**: beware of cheap 433 MHz antennas or ones meant for other uses (e.g. gate motors). Tests have shown that some badly tuned antennas can literally "kill" the ESPSomfy's range.
* **Recommended antennas**: a 3 dBi antenna of 10 cm (4 inches) takes a signal for example from -56 dBm to -31 dBm (the closer the number is to zero, the better the signal).

Thanks to this simple change, the controller can be placed in a metal patch cabinet or behind several load-bearing walls without a single failed command.

Range works in two directions:

* **When transmitting**, when the controller commands a motor, it depends on the module and its antenna. The maker of the E07-M1101D-SMA states about 500 meters in open field; indoors, the walls decide. The controller reaches much further than a Somfy remote.
* **When receiving**, when the controller listens to a remote, the remote is the limit: its antenna is a simple trace on the circuit board, with no amplifier. A better antenna on the controller hears it from further away, but does not make the remote any stronger.

If you still have reception problems after this change, the antenna is not to blame: check your frequency settings instead.

!!! tip "Tip"

    [Example of a suitable 3 dBi antenna](https://fr.aliexpress.com/item/1005005200440286.html)

## Assembling the hardware { #assembly }
Assembly is extremely simple and needs no soldering or breadboard. Eight female-female Dupont wires (10 cm) are enough to connect the CC1101 transceiver directly to the ESP32.

Connection tips:

* **Identify the pins**: on many CC1101 modules, the pins are not named but simply numbered. Always refer to the wiring diagram given in the next section.
* **10-pin variant**: if you have a 10-pin module, it is a standard version with doubled VCC and GND pins. You can use either of the two power ports.
* **Ethernet (PoE) models**: the wiring differs because the Ethernet port takes up many GPIO pins.
    * RX: preferably use an "input-only" pin (typically GPIO 32 or higher).

!!! note "Note"

    If you use a classic Wi-Fi model, you do not even need to unplug the radio to program the controller. Everything is handled transparently by the software.


## Pin configuration { #pin-configuration }

The settings below are suggestions suited to the most common ESP32 models. Most of them are also presets in the board selector of the **Radio** page (on v2 since v2.5.3, and on v3): one choice in the drop-down list is enough, no need to enter the pins one by one.

Under each board, the <span class="rts-fw">v2.x</span> and <span class="rts-fw rts-fw--v3">v3.x</span> badges show which firmware supports it. An Ethernet board marked <span class="rts-fw rts-fw--v3 rts-fw--untested">v3.x · untested</span> was tried on v2 by the community, but not yet on a controller running v3: nothing suggests it does not work there.

ESPSomfy-RTS can use one and the same pin for transmission (TX) and reception (RX). The software switches the pin's state automatically as needed.

* **Wiring**: only connect the CC1101's GDO0 pin to the ESP32.
* **Software configuration**: in the radio settings, assign the same GPIO number to the RX and TX fields.
* **Advantage**: this frees a pin on your ESP32, which is especially useful on Ethernet (PoE) models where available pins are limited.

!!! note "Note"

    This simplified configuration works with all the board models listed in this documentation.

The diagrams below show, for each board, where to connect the eight wires. Each label carries the CC1101 pin number (the digit in the circle) and, above the line, the GPIO to enter on the Radio page. The boards are drawn in a simplified way: their look, and sometimes the order of their pins, changes from one manufacturer or revision to another. What counts is the wiring: go by the GPIO names printed on your board, not by the position of the pins in the drawing.

![CC1101 E07-M1101D module pinout](hardware/img/cablage-cc1101.svg)

<sup>E07-M1101D module seen from above: pin 1 at the top left, antenna on the right. The D-SUN module, not recommended, has another order: 1 GND, 2 VCC, 3 MOSI, 4 SCK, 5 MISO, 6 GDO0, 7 GDO2, 8 CSN.</sup>

### ESP-WROOM-32 / ESP32S { #esp-wroom-32 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

This is the simplest, most reliable and cheapest option for a Wi-Fi connection. These boards usually include a USB port, which makes the initial programming much easier.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 13 |
| 4 | CSN | GPIO 5 |
| 5 | SCK | GPIO 18 |
| 6 | MOSI | GPIO 23 |
| 7 | MISO | GPIO 19 |
| 8 | GDO2 - this is the RX pin | GPIO 12 |

<sup>Note: this diagram is based on the E07-M1101D module. If you use another CC1101 model, go by the functions in the middle column.</sup>

Installation tips:

* **Touch pins**: do not choose "Touch" (capacitive) pins for radio signals (such as GDO0), as they are extremely sensitive to electromagnetic interference as soon as you bring your hand near the case.
* **Restarts at power-up**: GPIO 12 is read by the ESP32 at startup to choose its flash memory voltage. With some CC1101 modules, GDO2 pulls it high at that moment: the controller then restarts several times in a row after a power cut, and may seem to drop off the network often. If that is your case, connect GDO2 to GPIO 35 (or GPIO 14) and choose the same pin for RX on the Radio page.
* **Flexibility**: you can change these predefined assignments in the software interface, but the diagram above is tested and validated to work without conflict.

![CC1101 wiring on an ESP32 DevKit](hardware/img/cablage-devkit.svg)


### ESP32 D1 mini { #esp32-d1-mini }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

This miniature ESP32 variant combines the compactness of the old D1 Mini format (ESP8266) with all the power of the standard ESP32. Its small, standardized format makes it the ideal choice, while offering a native USB-C/Micro-USB port.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 21 |
| 4 | CSN | GPIO 5 |
| 5 | SCK | GPIO 18 |
| 6 | MOSI | GPIO 23 |
| 7 | MISO | GPIO 19 |
| 8 | GDO2 - this is the RX pin | GPIO 22 |

<sup>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sup>

![CC1101 wiring on an ESP32 D1 mini](hardware/img/cablage-d1mini.svg)

The eight wires go on the two inner rows. The "VCC" pin on the right is 5 V: take 3V3 on the left.



### WT32-ETH01 { #wt32-eth01 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

The WT32-ETH01 model allows a connection over Ethernet cable or Wi-Fi. Beware: the Ethernet port takes up a large share of the ESP32's pins, which considerably reduces the number of ports available for the transceiver.

!!! important "Important"

    On this board, you **must** use the pinout below (on v3, the "WT32-ETH01" preset of the
    Radio page) rather than the default pins. The default pins (SCK=18, MOSI=23) conflict
    directly with the fixed pins of the Ethernet chip (MDC=23, MDIO=18): keeping them would
    prevent Ethernet from working.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 02 |
| 4 | CSN | GPIO 12 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 15 |
| 7 | MISO | GPIO 04 |
| 8 | GDO2 - this is the RX pin | GPIO 35 |

<sup>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sup>

![CC1101 wiring on a WT32-ETH01](hardware/img/cablage-wt32-eth01.svg)

### Olimex ESP32-PoE/EVB { #olimex-esp32-poe-evb }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>

These boards support Power over Ethernet (PoE), powering the controller and carrying the data over a single network cable. They offer more flexibility than the WT32-ETH01 model thanks to the UEXT connector.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 04 |
| 4 | CSN | GPIO 13 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 15 |
| 7 | MISO | GPIO 16 |
| 8 | GDO2 - this is the RX pin | GPIO 36 |

<sup>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sup>

![CC1101 wiring on an Olimex ESP32-PoE](hardware/img/cablage-olimex-esp32-poe.svg)

The same GPIOs also come out on the UEXT connector: connect to the side headers **or** to the UEXT, not both.

![CC1101 wiring on the Olimex UEXT connector](hardware/img/cablage-olimex-uext.svg)

Tips and safety:

* **Simplicity**: all the suggested pins are grouped on the UEXT connector. You can make a direct adapter without using a breadboard.
* **microSD reader**: GPIO 14 and 15 are also used by the microSD reader. Leave it empty.
* **Flashing**: the board has a built-in micro-USB port, which makes initial programming easy without an external converter.
* **Beware (non-ISO models)**: if you do not have the isolated (ISO) version, never connect the PoE Ethernet cable and the USB cable at the same time, or you may damage the board.
    
    
### LilyGO T-Internet POE { #lilygo-t-internet-poe }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>

Another compact option supporting power over Ethernet (PoE). Although the number of available pins is limited, it is still enough to connect the CC1101 transceiver.

![CC1101 wiring on a LilyGO T-Internet-POE](hardware/img/cablage-lilygo-t-internet-poe.svg)

GPIO 14 and 15 are also used by the microSD reader: leave it empty.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 04 |
| 4 | CSN | GPIO 12 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 15 |
| 7 | MISO | GPIO 16 |
| 8 | GDO2 - this is the RX pin | GPIO 35 |

<sup>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sup>

!!! note "Note"

    **Programming**: this board needs a small interface board (the "programmer card") for the first firmware flash. Once this step is done, the controller can be updated remotely (OTA).


### wESP POE { #wesp-poe }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>

This board is interesting because it offers more available pins than most other Ethernet options.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 04 |
| 4 | CSN | GPIO 05 |
| 5 | SCK | GPIO 18 |
| 6 | MOSI | GPIO 13 |
| 7 | MISO | GPIO 32 |
| 8 | GDO2 - this is the RX pin | GPIO 39 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on a wESP32](hardware/img/cablage-wesp32.svg)

Everything connects to the JP1 connector. Pin 20 (V+) carries the board's supply voltage, not 3.3 V: never connect the CC1101 to it.

!!! note "Note"

    **Programming**: as with other compact models, you will need a serial converter (USB dongle) for the initial firmware flash. Later updates can be done over the network (OTA).
    
### ESP-PoE-32 { #est-poe-32 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3 rts-fw--untested" title="Not yet tried on a controller running v3">v3.x · untested</span>

A robust solution for a wired Ethernet connection with PoE support. Here is the recommended pin configuration:

![CC1101 wiring on an EST-PoE-32](hardware/img/cablage-est-poe-32.svg)

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 04 |
| 4 | CSN | GPIO 05 |
| 5 | SCK | GPIO 14 |
| 6 | MOSI | GPIO 13 |
| 7 | MISO | GPIO 32 |
| 8 | GDO2 - this is the RX pin | GPIO 35 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>


### ESP32-S3 Mini (XIAO ESP32-S3) { #esp32s3-mini }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

This board is ideal for projects [(see example)](https://github.com/rstrouse/ESPSomfy-RTS/wiki/Mini-ESP32s3-Device-Build) of extreme miniaturization ("postage stamp" format). Despite its small size, it performs excellently.

![CC1101 wiring on a XIAO ESP32-S3](hardware/img/cablage-xiao-esp32s3.svg)

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 03 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 07 |
| 6 | MOSI | GPIO 09 |
| 7 | MISO | GPIO 08 |
| 8 | GDO2 - this is the RX pin | GPIO 04 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

### Waveshare ESP32-S3-Zero { #esp32-s3-zero }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

A very compact format: an ESP32-S3 with 4 MB of flash. "ESP32-S3 Zero" preset in the board
selector of the Radio page: same pinout as the ESP32-S3 Mini, on the side headers. The board's
RGB LED (GPIO 21) has its own [preset](../v3/controller/system/status-led.md#led-pin) too. On v2, choose the
"XIAO ESP32 S3" preset: same pinout.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 03 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 07 |
| 6 | MOSI | GPIO 09 |
| 7 | MISO | GPIO 08 |
| 8 | GDO2 - this is the RX pin | GPIO 04 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on an ESP32-S3-Zero](hardware/img/cablage-esp32-s3-zero.svg)

### XIAO ESP32-C3 { #xiao-esp32-c3 }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

!!! warning "Not recommended"

    The ESP32-C3 has a single core and little working memory: a busy configuration or several
    open pages can exhaust it. Prefer an ESP32-S3, or failing that a classic ESP32.


Another very compact format. Preset available directly in the board selector of the Radio page.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 03 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 08 |
| 6 | MOSI | GPIO 10 |
| 7 | MISO | GPIO 09 |
| 8 | GDO2 - this is the RX pin | GPIO 04 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on a XIAO ESP32-C3](hardware/img/cablage-xiao-esp32c3.svg)

### ESP32-C3 SuperMini { #esp32-c3-supermini }

<span class="rts-fw">v2.x</span> <span class="rts-fw rts-fw--v3">v3.x</span>

!!! warning "Not recommended"

    The ESP32-C3 has a single core and little working memory: a busy configuration or several
    open pages can exhaust it. Prefer an ESP32-S3, or failing that a classic ESP32.

A small, widespread and cheap board. "ESP32-C3 SuperMini" preset in the board selector of the
Radio page. The two radio wires go to GPIO 20 and 21, the RX and TX pins of the serial port: the
controller's console goes through USB and leaves them free.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 21 |
| 4 | CSN | GPIO 07 |
| 5 | SCK | GPIO 04 |
| 6 | MOSI | GPIO 06 |
| 7 | MISO | GPIO 05 |
| 8 | GDO2 - this is the RX pin | GPIO 20 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on an ESP32-C3 SuperMini](hardware/img/cablage-esp32-c3-supermini.svg)

### XIAO ESP32-C6 { #xiao-esp32-c6 }

<span class="rts-fw rts-fw--v3">v3.x</span>


!!! note "Note"

    Newly supported board: radio reception and transmission work, but we do not have any
    hindsight (user feedback) on this board yet. Preset available in the board selector
    of the Radio page.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 01 |
| 4 | CSN | GPIO 21 |
| 5 | SCK | GPIO 19 |
| 6 | MOSI | GPIO 18 |
| 7 | MISO | GPIO 20 |
| 8 | GDO2 - this is the RX pin | GPIO 02 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on a XIAO ESP32-C6](hardware/img/cablage-xiao-esp32c6.svg)

### Waveshare ESP32-C6-Zero { #esp32-c6-zero }

<span class="rts-fw rts-fw--v3">v3.x</span>


!!! note "Note"

    8 MB board. Newly supported board: radio reception and transmission work, but we do not have any
    hindsight (user feedback) on this board yet. "ESP32-C6-Zero" preset available in the
    board selector of the Radio page.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 22 |
| 4 | CSN | GPIO 21 |
| 5 | SCK | GPIO 19 |
| 6 | MOSI | GPIO 04 |
| 7 | MISO | GPIO 20 |
| 8 | GDO2 - this is the RX pin | GPIO 05 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on an ESP32-C6-Zero](hardware/img/cablage-esp32-c6-zero.svg)

### Espressif ESP32-C5-DevKitC-1 { #esp32-c5-devkitc-1 }

<span class="rts-fw rts-fw--v3">v3.x</span>


!!! warning "Limited support, not recommended"

    The firmware works on the ESP32-C5 (radio, updates, rescue firmware), but it has very
    little working memory there: a large configuration or several open pages can exhaust it.
    Its only advantage, 5 GHz Wi-Fi, brings nothing to the 433 MHz radio. Prefer an ESP32-S3,
    or failing that a classic ESP32 or an ESP32-C6.

!!! note "Pinout"

    No preset: leave the default entry in the board selector of the Radio page, these pins are
    the ones the firmware uses on the ESP32-C5.

!!! warning "Clones"

    Some clones of this board (sold as "ESP32-C5 N16R8") carry the same GPIOs in a different
    order on the headers. Wire according to the label printed next to each pin, never according
    to its position.

| Pin | Description | ESP32 Pin |
| --- | ----------- | ------- |
| 1 | GND | GND |
| 2 | VCC | 3v3 |
| 3 | GDO0 - this is the TX pin | GPIO 04 |
| 4 | CSN | GPIO 06 |
| 5 | SCK | GPIO 10 |
| 6 | MOSI | GPIO 08 |
| 7 | MISO | GPIO 09 |
| 8 | GDO2 - this is the RX pin | GPIO 05 |

<sup><sub>Note: diagram based on the E07-M1101D module. If you use another model, go by the functions in the middle column.</sub></sup>

![CC1101 wiring on an ESP32-C5-DevKitC-1](hardware/img/cablage-esp32-c5-devkitc-1.svg)
