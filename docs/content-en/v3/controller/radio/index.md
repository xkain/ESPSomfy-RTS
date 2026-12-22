---
fr_source: 56a99be2d8ac
---

# Radio

The **Radio** page sets up the CC1101 module that listens to your remotes and commands your Somfy
motors. It reads as five tabs: **Reception**, **Transmission**, **Hardware**, **Log** and
**Repeater**.

!!! tip "If all your remotes are recognized, there is nothing to set"

    The [remote test](remote-test.md) checks it in a few seconds. The manual settings are only
    needed if a remote is not recognized, or if a device obeys poorly.

## The banner { #banner }

The banner, on the left on a computer and at the top of the page on a tablet and a phone, stays
shown whatever the tab:

* **Radio module**: `Yes` / `No` turns the radio on or off. Underneath, its state:
  *Radio is enabled*, *Radio is disabled*, or *Save to apply changes* as long as the choice is not
  saved. The radio is **disabled** at first setup, while the wiring is checked; without it,
  ESPSomfy-RTS hears no remote and commands nothing.
  The antenna icon turns green when the radio is actually running, not as soon as the switch is
  flipped.
* **Frequencies in use** (on a computer only): the listening frequency, the bounds of the
  listening window (**Freq. min**, **Freq. max**) and a chart of this window on the
  433.000-434.399 MHz band. See [Understanding the listening window](#listening-window).
* **Frames received**, **Last signal** and **Last frame**: a sign of life from reception, shown
  directly on a computer, behind the **Details** button on a tablet.

On a phone, the banner keeps only one summary line: its ⋮ menu offers **Details**, which opens
this information in a panel, and **Help on this page**.

## Reception { #reception }

![Radio, Reception tab](v3/img/radio-reception){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Reception wizard** | the state of your remotes, see [below](#assistant). Underneath, the **Listening frequency** the controller applies and the **Range heard**: any remote whose frequency falls between these two bounds is received. Compare it with the frequency the [remote test](remote-test.md) shows for a remote. These two lines only change on save, not when you move a slider. `Manual settings` unfolds the following tiles |
| **Receive — remotes** *(manual settings)* | **Listening frequency** (433.000 to 434.399 MHz) and **RX bandwidth** (58.03 to 812.50 kHz), usually set by the wizard or the scan |
| **About reception** | what these settings and decoding do |
| **Decoding** | **Protocol** (`RTS`, `RTW` or `RTV`) and **Bit** (`56-BIT` or `80-BIT`): what the radio expects from your remotes, and the setting offered to any new device |
| **Back to factory values** | `Reset` restores the original radio settings, except the pins, after confirmation; the values are saved right away. The scan measurement is erased |

![Radio, Reception tab, manual settings unfolded](v3/img/radio-reception-manuel){ .on-glb }

### Reception wizard { #assistant }

The tile sums up the result of the [remote test](remote-test.md):

| What it shows | Meaning |
|---|---|
| *Radio is disabled* | turn on the **Radio module** in the banner, then save; if it stays disabled, the module is not responding, see [Radio troubleshooting](troubleshooting.md#radio-running) |
| `Test my physical remotes` | no test yet: it opens the [remote test](remote-test.md) |
| *All your remotes are recognized* | no setting needed |
| *Some remotes need an adjustment* | at least one transmits outside the listening window; `See the proposed settings` |
| *A remote is not recognized* | its frequency is already within the window: check the decoding, the battery or the range |
| *Test interrupted* | `Continue the test` picks up where you stopped |

Below the result, each tested remote is listed with its state (*recognized*, *Frequency to
adjust*, *Not recognized*); `Run the test again` starts from scratch.

### Understanding the listening window { #listening-window }

ESPSomfy-RTS receives everything that falls within a slice of frequencies, centered on the
listening frequency:

```
listening window = [listening frequency − bandwidth / 2, listening frequency + bandwidth / 2]
```

Starting from the original frequency (433.420 MHz):

| RX bandwidth | Listening window | Effect |
|---|---|---|
| 99.97 kHz *(original)* | 433.370 – 433.470 MHz | covers nearly all Somfy remotes |
| 58.03 kHz *(minimum)* | 433.391 – 433.449 MHz | very narrow: a 29 kHz offset is enough to lose the signal |
| 812.50 kHz *(maximum)* | 433.014 – 433.826 MHz | covers almost the whole range, but picks up much more interference |

Recentering the window on a single shifted remote can push the others out of it: that is why the
[remote test](remote-test.md) calculates a window that covers them all at once.

!!! info "433.42 MHz is not a value to follow to the letter"

    Somfy remotes transmit on 433.42 MHz, but over the years each one can drift a little, and
    each radio module has its own offset. A listening frequency slightly off is not an error.
    Your motors are not affected: their frequency is set in the [Transmission](#transmission)
    tab.

!!! tip "The signal moves, but no frame gets decoded?"

    That is the sign of a remote transmitting outside the window: the radio picks up noise
    without ever receiving the carrier. The [Log](#log) shows it.

### Why frequency deviation is gone { #deviation }

Versions up to v3.0.0 exposed a **Frequency deviation** setting. It was removed: measured on a
bench, it has **no effect on reception**. Somfy RTS radio uses on-off keying (ASK/OOK), not FSK:
the CC1101 only detects the presence of the carrier, and it is the firmware that decodes the
pulse durations. Same remote, same bandwidth, deviation at 47.60 kHz then 380.85 kHz: 68 frames
decoded out of 68 in both cases, at the same signal.

## Transmission { #transmission }

![Radio, Transmission tab](v3/img/radio-transmission){ .on-glb }

| Tile | What it shows or allows |
|---|---|
| **Transmit — devices** | **Somfy standard**: `433.42 MHz` (RTS, the most common) or `433.92 MHz` (RTV), the frequency on which ESPSomfy-RTS commands your motors. `Manual settings` unfolds the following tile |
| **Frequency and power** *(manual settings)* | **Transmit frequency** (433.000 to 434.399 MHz) and **Transmit power**, on the CC1101's 11 levels: -30, -20, -15, -10, -6, 0, 5, 7, 10, 11 and 12 dBm |
| **Command sequencing** | **Delay between two devices**: `None`, `100 ms` (default), `200 ms`, `300 ms`, `500 ms` or `1000 ms`. *Several devices commanded at once go one after the other, separated by this delay.* |
| **About transmission** | what these three settings do |

![Radio, Transmission tab, manual settings unfolded](v3/img/radio-transmission-manuel){ .on-glb }

A motor does not drift, or very little, over the years: the transmit frequency usually stays on
its standard. 10 dBm is enough for a house. **If a distant device obeys poorly, raise the power
first**, before touching the frequency; only go to 12 dBm if your hardware is designed for it.

If even at 11 dBm the device does not obey better, its motor's frequency may have drifted a
little. Then lower the **Transmit frequency** slightly, **in small steps**, toward the frequency
on which this motor's remote transmits, as measured by the [remote test](remote-test.md) or the
[scan](frequency-scan.md). Try the device after each step.

### Command sequencing { #sequencing }

Home Assistant, a voice assistant, schedules at the same time or the whole-house command can ask
for several devices at once. The controller has only one radio: it transmits the orders **one by
one**, in the order they arrive, and waits for the **Delay between two devices** before moving to
another device. Two orders in a row to the same device are not spaced out; a group goes out in a
single frame.

A **Stop** always goes first: it jumps ahead of the waiting orders and cancels those for the same
device that had not gone out yet.

**If a device sometimes misses an order sent to several, lengthen the delay.** `None` chains the
devices without a pause.

The queue holds 32 orders. Beyond that, new orders are refused, and the tile says so: *n
command(s) refused since startup: too many orders waiting.*

## Hardware { #hardware }

![Radio, Hardware tab](v3/img/radio-hardware){ .on-glb }

On a generic board, the **GPIO assignment** tile offers a **Board model**, which fills in the six
pins, shown below. It only shows the models for your controller's chip:

| Board | SCK | CSN | MOSI | MISO | TX | RX |
|---|---|---|---|---|---|---|
| ESP32 *(default)* | 18 | 5 | 23 | 19 | 13 | 12 |
| ESP32-S3 *(default)* | 12 | 10 | 11 | 13 | 15 | 14 |
| ESP32-C3 *(default)* | 15 | 14 | 16 | 17 | 13 | 12 |
| ESP32-C6 *(default)* | 19 | 21 | 4 | 20 | 22 | 5 |
| ESP32-C5 *(default)* | 10 | 6 | 8 | 9 | 4 | 5 |
| ESP32-D1 mini | 18 | 5 | 23 | 19 | 21 | 22 |
| WT32-ETH01 | 14 | 12 | 15 | 4 | 2 | 35 |
| Olimex ESP32-PoE/EVB | 14 | 13 | 15 | 16 | 4 | 36 |
| LilyGO T-Internet POE | 14 | 12 | 15 | 16 | 4 | 35 |
| wESP POE | 18 | 5 | 13 | 32 | 4 | 39 |
| ESP-PoE-32 | 14 | 5 | 13 | 32 | 4 | 35 |
| ESP32-S3 Mini | 7 | 6 | 9 | 8 | 3 | 4 |
| ESP32-S3 Zero | 7 | 6 | 9 | 8 | 3 | 4 |
| XIAO-ESP32-C3 | 8 | 6 | 10 | 9 | 3 | 4 |
| ESP32-C6-Zero | 19 | 21 | 4 | 20 | 22 | 5 |
| XIAO-ESP32-C6 | 19 | 21 | 18 | 20 | 1 | 2 |

The WT32-ETH01, Olimex, LilyGO, wESP and ESP-PoE-32 models also carry an Ethernet controller:
their pins are chosen never to conflict with it.

**Set manually (advanced user)** shows the **Radio module pins** tile, with one field per pin, a
red warning and the **I have checked my wiring, pin by pin.** switch: as long as it is not on
`Yes`, no pin typed by hand is saved. `Save` asks for one more confirmation, *Save manually
entered pins?*.

![Radio, Hardware tab, pins typed by hand](v3/img/radio-hardware-pins){ .on-glb }

!!! danger "A wrong pin can lock up or damage the board"

    A pin already wired to another component (flash, Ethernet, radio…) can keep the controller
    from starting, or be damaged if two components drive it at the same time. Compare each pin
    with the manufacturer's documentation.

The interface refuses two identical radio pins, but **nothing detects a conflict with Ethernet**:
on an Ethernet board, check yourself that no radio pin is shared with it.

* **SCK, CSN, MOSI, MISO**: the SPI link to the module. A module that does not respond at all
  (see [Radio troubleshooting](troubleshooting.md#radio-running)) almost
  always comes from an error here.
* **TX / RX (GDO0 / GDO2)**: the CC1101 can only **transmit** through its **GDO0** pin; reception
  works on either. Swapping the two gives a reception that works and a silent transmission.
* **One pin for both**: wiring GDO0 alone and entering the **same GPIO** for TX and RX saves a
  pin, the controller switching between transmission and reception. It is the only duplicate the
  interface accepts.

## Log { #log }

![Radio, Log tab](v3/img/radio-log){ .on-glb }

Each radio frame decoded by the CC1101 (RTS, RTW or RTV, valid or not) shows up there as soon as
it is received, the most recent at the top. The **Radio log** button of a device's page also
leads there, already filtered on its address.

| Tile | What it shows or allows |
|---|---|
| **Frames received** | the frame table, with search, filters and the `Valid`, `Pause`, `Copy` and `Clear` buttons |
| **Activity** | the state of the stream and its counters |
| **Transmitters heard** | each identifier heard, only once |

!!! info "The log starts when the interface opens"

    It fills up from the moment the interface opens and is cleared when the page reloads. An
    "invalid" frame was picked up but badly decoded (weak signal or interference): it is ignored
    and drives nothing.

### Frames received { #frames-received }

| Column | Content |
|---|---|
| Time | time of reception, to the thousandth of a second |
| Commands | the command, the step exponent if it carries one, and a red **invalid** badge where applicable |
| Address | the remote's address, with the name of the associated device or group, or *Unknown remote* |
| RSSI | the signal strength in dBm, colored (see [RSSI color code](#rssi)) |
| key | the obfuscation key |
| Code | the rolling code |
| Bits | the number of bits, with the protocol as an exponent |

A row unfolds on click: **Protocol**, **Sync**, **Duration**, and the raw list of **Pulses**, the
material from which the firmware deduces bits and protocol.

* **Search**: the field filters on the address, the command, the rolling code, the key and the
  name of the recognized device or group.
* `Valid` hides invalid frames.
* `Pause` freezes the table without stopping anything: the counters keep going, and resuming
  shows everything again at once.
* `Copy` copies the **visible** frames (after search and filter), as indented JSON, ready to
  paste into a report.
* `Clear` empties the table **without confirmation**; nothing is sent to the controller.
* The table keeps at most **300 frames** (*Frames kept: 300*): beyond that, the oldest
  disappears. Copy regularly during a long test.

### Recognizing an invalid frame { #invalid-frame }

An invalid frame stays displayed (except with `Valid`), with a red badge and a red edge. Possible
causes: wrong checksum, address out of range, zero rolling code (except for the Sensor command),
parity of 80-bit frames, unhandled command or zero key. Noise picked up by chance almost always
gives an invalid frame: this is not a problem in itself. A **valid** frame from an **unknown
address**, on the other hand, signals a real link problem, see
[Radio troubleshooting](troubleshooting.md#reception-ok).

### Activity and transmitters heard { #activity }

**Activity** shows the state of the stream (*Listening*, *Paused*, or *Offline* if the real-time
connection with the controller is cut) and three counters: **frames** since opening or the last
`Clear` (not capped at 300), **frames/min** over the last minute, and the **RSSI** of the last
frame.

**Transmitters heard** lists each identifier only once: the device it matches (or *Unknown
remote*), the number of frames, the time of the last one and the last signal. Touch one to see
only its frames; `Show all` removes the filter.

### Transmission test { #transmit-test }

![Radio, Log tab, Transmission test tile](v3/img/radio-log-txtest){ .on-glb }

The log checks **reception**: a remote pressed shows up there. **Transmission**, on the other
hand, cannot be seen there, because the controller does not hear itself. A missing or loosely
screwed antenna can therefore go unnoticed: the controller receives well, but its orders carry
poorly. This test is for checking it. Its frames are read in the log of **another** ESPSomfy-RTS
controller placed within range.

The tile is hidden. To show it, touch the **Transmitters heard tile five times in a row**,
anywhere but on a transmitter, without leaving more than two seconds between two touches. The
test appears above it, with the message *Transmission test shown*. Reloading the page hides it again and puts back the default address.
Nothing is saved.

| Item | Role |
|---|---|
| **Transmitted address** | the address placed in the frame, in decimal or in hexadecimal preceded by `0x`, up to `0xFFFFFF`. By default `15066597` (`0xE5E5E5`), which belongs to no device: nothing moves. The round button puts this value back |
| `Transmit` | one **My** frame |
| `Series of 10` | ten **My** frames, 1.5 s apart and with consecutive rolling codes: the controller listening can count the missing ones |

The result line gives the time, the address and the codes transmitted. On the other controller,
open the Log and touch the address in **Transmitters heard**: the number of frames received out
of 10 and their RSSI tell how well the transmission carries.

!!! warning "Keep an address that belongs to no device"

    The rolling code sent is drawn at random, it is not a device's. This test is not for driving
    a device.

### RSSI color code { #rssi }

| Color | Threshold |
|---|---|
| Green | RSSI > -70 dBm |
| Orange | -85 dBm < RSSI ≤ -70 dBm |
| Red | RSSI ≤ -85 dBm |
| Gray | no measurement |

This scale differs from the [scan](frequency-scan.md) legend: they are two independent
references.

## Repeater { #repeater }

![Radio, Repeater tab](v3/img/radio-repeater){ .on-glb }

ESPSomfy-RTS can **retransmit** the frames of a specific remote, for a motor too far away to pick
it up itself. The **Repeated remotes** tile shows:

* the number of repeated remotes, **7 at most**, and the free slots;
* the **Last frame** repeated and the number of **Frames repeated since this page opened**;
* a warning: only if the motor picks up poorly a remote that ESPSomfy-RTS hears well, and never
  the same one on two controllers;
* one card per repeated remote: an editable **name** (20 characters, otherwise *Remote of “…”* or
  *Remote address*), the **Last frame**, the **Signal** and the **Address**, and
  `Stop repeating`, after confirmation. Changes apply right away.

The **Capture a remote to repeat** card opens the listening window, see
[Repeat a remote](repeat-a-remote.md).

The frame is retransmitted as is, as soon as no reception is in progress and after a short delay
(100 ms), so as not to transmit over an incoming frame. It is repeated even if it also drives one
of your devices. The last frame and the signal of each card are recorded by your browser since
the page opened; the controller only keeps the addresses and the names.

!!! danger "One remote, a single repeating controller"

    If you have several ESPSomfy-RTS controllers, never repeat the same remote on two of them:
    they would send the signal back to each other endlessly. Nothing detects this loop. Likewise,
    each repeated frame adds one more in the air: only repeat the remotes that need it.

For a remote to trigger an automation instead of being repeated, see
[Listened remotes](../../home-automation/triggers.md); a repeated remote cannot be added there.

## Saving { #save }

A change brings up the save bar at the bottom of the screen: `Save` applies the settings of the
Reception, Transmission and Hardware tabs, `Cancel` discards them. Saving new radio settings
erases the result of the remote test, to be run again afterwards. Repeaters apply right away.

## Related pages { #related }

* [Remote test](remote-test.md)
* [Frequency scan](frequency-scan.md)
* [Repeat a remote](repeat-a-remote.md)
* [Radio troubleshooting](troubleshooting.md)
