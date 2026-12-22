---
fr_source: 0d0aef748b93
---

# Configuring the radio

The **CC1101** module is the 433 MHz transceiver that talks to your Somfy devices. This page covers
the **Radio** sub-tab, where you declare the wiring and then tune the radio.

| Page | What it is for |
|---|---|
| **Radio** *(this page)* | Turning the radio on, declaring the pins, tuning the frequency. |
| **[Radio logs](logs.md)** | Seeing the frames received live: the diagnostic dashboard. |
| **[Frequency scan](frequency-scan.md)** | Measuring the real frequency of a remote. A tool started from this page. |

<img class="on-glb" width="100%" src="../img/configurer-la-radio-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/configurer-la-radio-1-sombre.webp#only-dark" />

---

# Protocols and default values { #protocols-defaults }

These settings define the parameters applied **by default** when any new device is added, without
affecting those already saved.

* **Radio**: off by default, to let you check your GPIO pins before putting it into service. The
    state shown under the switch tells you where you stand: *Radio is enabled*, *Radio is
    disabled*, or *Save to apply changes* if you have just flipped the switch without saving.
* **Protocol**: **RTS** (standard), **RTW** or **RTV**.
* **Bit**: **56-BIT** for RTS, **80-BIT** available depending on your devices.

!!! tip "Tip"

    Not sure which protocol to choose? Do not guess: operate your original remote and read the
    **Bits** column in the [Radio logs](logs.md#identify-protocol). The suffix
    shown (`-S`, `-W`, `-V`) gives you the exact answer.

!!! danger "Caution"

    **Ethernet users:** make sure no radio pin is shared with your Ethernet module (PHY). Nothing
    in the interface will warn you of such a conflict, and the result can range from Ethernet not
    coming up to the "destruction" of components.

---

# GPIO assignment { #gpio-assignment }

The **GPIO Assignment** drop-down list declares how your CC1101 is wired to the ESP32. Two cases: a
ready-made **profile**, or the **manual configuration**.

## Ready-made profiles { #profiles }

Choosing a profile fills in the six pins and **hides the detailed fields**: there is nothing else
to do. The list only offers the profiles compatible with the chip detected.

### Default (auto-detection) { #default-profile }

**This is the recommended option**, and the one active at the start. The controller identifies
your chipset and applies the matching standard pins — you have no number to enter.

<details markdown="1">
<summary>👉 The pins used depending on your chip (Standard, S2, S3, C3)</summary>

| CC1101 | Standard ESP32 | ESP32-S2 | ESP32-S3 | ESP32-C3 |
|---|---|---|---|---|
| SCLK | GPIO18 | GPIO36 | GPIO12 | GPIO15 |
| CSN | GPIO05 | GPIO34 | GPIO10 | GPIO14 |
| MOSI | GPIO23 | GPIO35 | GPIO11 | GPIO16 |
| MISO | GPIO19 | GPIO37 | GPIO13 | GPIO17 |
| GDO0 (TX) | GPIO13 | GPIO15 | GPIO15 | GPIO13 |
| GDO2 (RX) | GPIO12 | GPIO14 | GPIO14 | GPIO12 |

*Standard ESP32 = WROOM, WROVER, Devkit C/V1.*

</details>

> Still check that your model does match these GPIOs before wiring.

### Board profiles { #board-profiles }

If your board is in this list, choosing it spares you any typing.

| Profile | SCLK | CSN | MOSI | MISO | TX (GDO0) | RX (GDO2) |
|---|---|---|---|---|---|---|
| ESP32-D1 mini | 18 | 5 | 23 | 19 | 21 | 22 |
| WT32-ETH01 | 14 | 12 | 15 | 4 | 2 | 35 |
| Olimex ESP32-PoE/EVB | 14 | 13 | 15 | 16 | 4 | 36 |
| LilyGO T-Internet POE | 14 | 12 | 15 | 16 | 4 | 35 |
| wESP POE | 18 | 5 | 13 | 32 | 4 | 39 |
| ESP-PoE-32 | 14 | 5 | 13 | 32 | 4 | 35 |
| XIAO ESP32 S3 | 7 | 6 | 9 | 8 | 3 | 4 |
| XIAO ESP32 C3 | 8 | 6 | 10 | 9 | 3 | 4 |
| ESP32c3 SuperMini | 4 | 7 | 6 | 5 | 21 | 20 |

## Set manually (advanced user) { #manual-gpio }

This option is for when your board is not in the list, or when you wired to non-standard pins. It
replaces the drop-down lists with **free fields**.

Since v2.6.1, the controller refuses there a pin that does not exist on your chip, a pin given
twice (TX and RX may share one: that is multiplexed mode), a flash or PSRAM pin, an input-only pin
(34 to 39) on an output line, and a TX above GPIO31. It does accept the pins the ESP32 uses at
boot and those of the Ethernet chip: that is what makes this mode risky, and why the interface
sets **two safeguards in a row**.

<img class="on-glb" width="800" alt="GPIO selector" src="../img/configurer-la-radio-2-clair.webp#only-light" /><img class="on-glb" width="800" alt="GPIO selector" src="../img/configurer-la-radio-2-sombre.webp#only-dark" />

### 1. The safety switch { #safety-switch }

When switching to manual mode, a switch appears under the six fields:

> **"I understand the risks of misconfiguring the GPIOs."**

It applies no setting: it **simply unlocks saving**. As long as it is Off, the `SAVE` button
refuses to write and shows *"Enabling the safety switch is required to save the manual GPIO
configuration."* Its only role is to make sure nobody enters pins at random without having read the
warning.

This switch **only** concerns manual mode: with a profile, it does not appear and saving happens
directly.

### 2. The confirmation request { #confirmation }

Once the switch is on, `SAVE` opens a last question:

> **Are you sure about your manual settings?**
> *Incorrect GPIO pins can cause your ESP32 to crash or bootloop.*

Answering **No** cancels without writing anything. Answering **Yes** saves and applies the
configuration.

!!! danger "Caution"

    The bootloop is not a figure of speech: a pin reserved for the ESP32's startup or shared with
    the Ethernet chip can make the controller unreachable, and the only way out is then reflashing
    over USB. Read the six numbers again before confirming.

!!! note "Note"


    * **SPI interface:** **SCLK, CSN, MOSI and MISO** must match the physical wiring exactly. If
        the message *"Radio is disabled"* or the radio icon crossed out in red persists, check these
        four pins first.
    * **GDO0 / GDO2:** transmission (TX) **must** go through GDO0. Reception (RX) can use GDO0 or
        GDO2.
    * **Multiplexed mode:** save a pin by connecting only GDO0 and setting the same GPIO number for
        RX and TX. The controller switches the function by itself. Especially useful on Ethernet
        boards, where free pins are scarce — see
        [Components → Pin configuration](../../hardware/components.md#pin-configuration).
    * **Quick diagnosis:** if the RSSI moves but no frame appears in the logs, your RX and TX pins
        are probably swapped.

---

# Tuning the radio { #tuning }

This is the step that decides whether your remotes are heard and whether your motors obey. It is
worth understanding before trying things at random.

<p align="center">
  <img class="on-glb" alt="Full Radio interface" src="../img/configurer-la-radio-3-clair.webp#only-light" width="800" /><img class="on-glb" alt="Full Radio interface" src="../img/configurer-la-radio-3-sombre.webp#only-dark" width="800" />
</p>

The sliders are for overall adjustments, the **<** **>** buttons for fine precision, and the `1`
`10` `100` selectors set the increment step.

## Who does what { #who-does-what }

| Setting | Range | Default | What it really governs |
| :--- | :--- | :--- | :--- |
| **Base Frequency** | 433.000 → 434.399 MHz | **433.420 MHz** | The center frequency, used **for both reception and transmission**. The only setting that acts on transmission. |
| **RX Bandwidth** | 58.03 → 812.50 kHz | **99.97 kHz** | The width of the listening window, **in reception only**. |
| **Frequency Deviation** | 1.58 → 380.85 kHz | **47.60 kHz** | **No effect on reception** — see the box below. |
| **TX Power** | −30 → 12 dBm | **10 dBm** | The transmission power. At 10 dBm the range already goes well beyond that of a Somfy remote. |

!!! important "Important"

    **Deviation plays no role in reception.** It is counter-intuitive, and the interface's tooltip
    still suggests the opposite, but it has been measured: at the same bandwidth, the same remote
    held down gave **68 frames decoded at 47.60 kHz of deviation, and 68 frames decoded at
    380.85 kHz** — the chip's maximum — with the same RSSI.

    The reason lies in the modulation: the radio works in **ASK/OOK**, that is, the carrier is
    simply switched on or off. The CC1101 is only an envelope detector, and the software measures
    the length of the pulses. Deviation would only make sense in 2-FSK, where two distinct tones
    have to fit in the filter.

    **In practice: leave the deviation at its default value.** Touching it will not fix reception,
    and will not break it any further either.

    Its effect on **transmission**, on the other hand, has not been established yet. That is why
    the setting stays in the interface: as long as the question is not settled, removing it would
    be premature.

## The rule that decides whether a remote is heard { #reception-rule }

A remote is only decoded if its frequency falls within the listening window:

> **| remote frequency − Base Frequency | ≤ RX Bandwidth ÷ 2**

That is all. Two practical consequences:

* **At the factory values** (433.420 MHz and 99.97 kHz), the window goes from **433.370 to
    433.470 MHz**, that is ± 50 kHz. A remote that has drifted to 433.19 MHz is 230 kHz away: it is
    silent, whatever else you do.
* **At the maximum bandwidth** (812.50 kHz), the window covers **433.014 to 433.826 MHz**. Almost
    all the Somfy remotes on the market fit in, at the cost of a little more noise.

!!! tip "Tip"

    The bandwidth is your **free diagnostic tool**: widening it to the maximum risks nothing and
    only costs a little sensitivity. If a silent remote starts appearing in the logs as soon as you
    widen it, the problem is a **frequency offset**, not a hardware or wiring problem. You have just
    ruled out half the hypotheses in one move.

!!! warning "Warning"

    **Transmission knows nothing of the bandwidth.** There is no bandwidth setting for
    transmission: the controller transmits on the **Base Frequency**, full stop. Widening the band
    fixes the reception of a remote, but will never make a motor obey whose receiver is tuned
    elsewhere. For transmission, only the center frequency counts.

## Tuning procedure { #tuning-procedure }

1. **Start from the factory values.** Base Frequency `433.420 MHz`, Bandwidth `99.97 kHz`. Save.
    If everything works, stop there: there is nothing to optimize.
2. **Test at 1 meter.** Open the [Radio logs](logs.md), take a remote and press. A line must
    appear.
3. **Note the RSSI.** The closer to 0, the better — see
    [Reading the RSSI](#rssi-quality). A good module such as the
    E07-M1101D can go down to −32 dBm at this distance, a standard module will rather be around
    −60 dBm.
4. **Go through all your remotes**, one by one, before concluding. That is where the gaps show.
5. **If one stays silent**, widen the band to the maximum to confirm it really is a frequency gap,
    then measure its real frequency with the [Frequency scan](frequency-scan.md).

!!! tip "Tip"

    **Placement:** never place the controller on a microwave oven or right next to a Wi-Fi router
    (leave at least two meters) or a switching power supply. The noise they produce masks your
    devices' signal and no setting will make up for a bad placement.

## Example: 6 devices out of 8 respond { #example-6-of-8 }

Here is the typical case, and how to sort it out.

**The situation.** Eight devices saved. Six work perfectly. The last two do not move, and above
all: **when you press their original remote, nothing appears in the logs**.

**What this symptom already says.** Six devices that respond prove the wiring, the pins and the
module are fine. The problem is therefore neither hardware nor software: it is **frequency-related**,
and it only concerns these two. Somfy remotes age, and their crystal drifts — two remotes from the
same batch can end up 200 kHz apart after a few years.

**Step 1 — Confirm the hypothesis.** Push the **RX Bandwidth** to the maximum (`812.50 kHz`), save,
then press the two stubborn remotes again.

* *Frames appear* → it really is a frequency gap. Carry on.
* *Still nothing appears* → the problem is elsewhere. These remotes may be out of order (battery),
    or you are on the wrong protocol. Go to
    [the logs troubleshooting](logs.md#troubleshooting).

**Step 2 — Measure.** For each of the eight remotes, note its frequency with the
[Frequency scan](frequency-scan.md). Let us assume the following result:

| Remote | Frequency measured |
|---|---|
| The six that work | 433.40 to 433.44 MHz |
| The two silent ones | 433.19 and 433.21 MHz |

**Step 3 — Re-center and widen.** The total spread goes from 433.19 to 433.44 MHz, that is
**250 kHz**. You therefore need a window of at least 250 kHz, centered in the middle:

* **Base Frequency** = (433.19 + 433.44) ÷ 2 = **433.315 MHz**
* **RX Bandwidth** ≥ 250 kHz → take a margin, for example **325 kHz**

With these values, the window goes from 433.153 to 433.478 MHz: **all eight remotes are in the
window**. Save, and check in the logs that all eight do appear.

**Step 4 — And transmission?** This is the point many forget. You have just fixed **reception**,
but you have also moved the **transmission** frequency from 433.420 to 433.315 MHz — 105 kHz lower.
The six motors that worked may now no longer obey, since transmission has no bandwidth to catch
them.

So test a command on each of the eight devices from the interface. If all eight obey, you have
found your setting: keep it. Otherwise, go on to the next step.

**Step 5 — Look for the frequency that suits everyone.** If the six original motors no longer obey,
do not undo everything: you have not tried the right setting yet, you have tried only one. The
method now consists of **varying only one parameter**.

1. **Leave the bandwidth at the maximum** (`812.50 kHz`). That way reception no longer constrains
    you at all: your eight remotes will stay heard whatever center frequency you try. You have just
    brought the problem down to **a single unknown**.
2. **Vary only the Base Frequency**, in steps of 20 to 30 kHz between the two groups — in our
    example, from 433.20 up to 433.44 MHz.
3. **At each value, save and test a command on the eight devices.** Note how many respond. You get
    a curve: 6 here, 7 there, maybe 8 somewhere.
4. **Keep the value that satisfies the most.** There is a good chance that one step suits all
    eight: Somfy receivers are generally more tolerant than the CC1101's reception window.

!!! important "Important"

    **"433.420 MHz" is not the value to go back to.** It is the frequency of the Somfy standard,
    but it is not necessarily the figure *your* controller must show. CC1101 modules are tuned to
    within a few hundred ppm, which is **more than 100 kHz of offset** at 433 MHz: a module may
    well need to be set to 433.15 MHz to really transmit on 433.42.

    In other words, the right frequency is a value **to calibrate for your controller**, not a
    reference value to restore. If an unusual setting makes your eight devices work, it is the
    correct one — and "restoring" it to 433.420 would break your installation.

**If no value satisfies all eight.** This is the hard case, and two ways out remain:

* **Live with the widened band and the best compromise.** Nothing forces you to go back to the
    factory values: a setting that makes seven devices out of eight work is better than the one
    that made six work.
* **Pair the stubborn devices again** at the frequency you kept, from the
    [virtual remote](../somfy/virtual-remote.md) or through
    [pairing](../somfy/devices.md#pair-motor). The motor then learns to listen to the
    controller directly, and the gap with its original remote no longer matters.

!!! tip "Tip"

    **Write your values down before starting, and move one parameter at a time.** Base frequency,
    bandwidth, deviation: three numbers on a piece of paper, and you can always go back to the
    state that worked for six devices out of eight. A backup from
    [Firmware](../configuration/firmware.md) does the same job and takes the whole configuration
    with it.

!!! note "Note"

    **Why do you have to feel your way?** Because the firmware has only **one** frequency setting,
    shared by transmission and reception: it is impossible to optimize them separately. And because
    the tolerance of Somfy receivers cannot be measured from the interface. The only instrument you
    have is trying.

---

# RSSI diagnosis { #rssi }

The **RSSI** is the signal strength indicator, shown at the top of the Radio sub-tab:

* **The score**: the closer to 0, the stronger the signal.
* **The counter**: the small number next to it shows the number of frames received. Handy for
    testing a remote's responsiveness without leaving the page.

## Reading the signal quality (RSSI) { #rssi-quality }

* **🟢 −30 to −60 dBm — Excellent**: very strong signal, perfect communication.
* **🟡 −70 to −85 dBm — Weak**: borderline signal, risk of lost commands.
* **🔴 −90 to −110 dBm — Noise**: signal too weak or too disturbed.

!!! note "Note"

    An RSSI that moves without any frame appearing in the logs does **not** mean reception works.
    It means the radio picks up energy in its window, without managing to decode anything in it:
    RX/TX pins swapped, wrong frequency, or simply ambient noise.

---

**Related pages:** [Radio logs](logs.md) ·
[Frequency scan](frequency-scan.md) ·
[Components → Pin configuration](../../hardware/components.md#pin-configuration)
