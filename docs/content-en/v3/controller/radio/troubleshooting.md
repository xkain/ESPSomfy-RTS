---
fr_source: 44c8d7c5f8ba
---

# Radio troubleshooting

The starting point when devices do not obey, or obey poorly — this page gathers the radio
diagnosis, in the order to carry it out. To check that your remotes are recognized, see the
[remote test](remote-test.md); for the manual scan tool, see
[Frequency scan](frequency-scan.md).

## 1. First check that the radio is running { #radio-running }

One sign can be read even before opening the Radio page: at the bottom of the sidebar, the
**Radio** line shows *Disabled* instead of *Active*. The CC1101 module is then not in service, and
no frequency setting can help as long as this point is not fixed:

* **Radio off**: the Radio page banner shows *Radio is disabled*, or *Save to apply changes*.
    Nothing is listened to or transmitted. Set **Radio module** to `Yes`, then save.
* **The module does not respond**: **Radio module** is on `Yes` and saved, but the radio stays
    disabled. The ESP32 cannot talk to the CC1101 module.
    * Check the wiring and the order of the pins — careful, the pins are swapped (left/right)
        depending on which way you plug the module in.
    * If you are on an Ethernet board, make sure no radio pin (SCK, CSN, MOSI, MISO) is shared
        with the Ethernet controller — see the [Hardware](index.md#hardware) tab.
    * Check that the **Board model** of the Hardware tab, or the pins typed by hand, really match
        your physical wiring.

## 2. The remote test { #remote-test }

Before any setting, run the [remote test](remote-test.md) from the **Reception** tab of the Radio
page. A **recognized** remote was decoded with the current settings: your devices will respond.
It is the only end-to-end proof, not a mere frequency measurement. If they all are, **the
frequencies do not need to change**. For a simpler sign of life, the Radio page banner also
counts the **Frames received**.

* **Remote heard but the device still does not move** → see
    [§4 Reception OK, but nothing moves](#reception-ok).
* **Remote not recognized** → if one or two presses give nothing, it is most often neither the
    battery nor the range, but its frequency: choose `Measure its frequency`. Outside the
    listening window, the test proposes a setting; inside, it points to the decoding, the battery
    or the range. This path requires no technical knowledge.

## 3. Understanding why a frequency offset prevents reception { #frequency-offset }

The CC1101 only listens to a narrow slice around its **base frequency**, as wide as its **RX
bandwidth** — in practice a window of `[frequency − band/2, frequency + band/2]`. A remote that
transmits outside this window, even slightly, is simply not seen: nothing shows up in the log,
even if you keep pressing the button. See
[Understanding the listening window](index.md#listening-window) for the details and worked
examples.

This is common with older Somfy remotes, or simply a unit that drifts a little from the nominal
433.42 MHz value — nothing abnormal, the standard tolerates this offset, and it is up to the
controller to adapt to it rather than the other way round.

**Two tools to correct it**, from the simplest to the most complete:

* The [remote test](remote-test.md) (recommended): measures each remote and calculates by itself
    the center frequency and the bandwidth that cover them all.
* The [scan](frequency-scan.md) (`Scan the band without the wizard` link, on the wizard's first
    step): shows the signal live across the whole 433 MHz band while you hold a button down, and
    keeps the middle of the range where the remote is heard; `Listen at …` copies it into the
    **Listening frequency**. Rawer, useful if you want to understand what is happening rather
    than let the wizard calculate for you.

!!! tip "Tip"

    In both cases, do not hold the remote against the antenna: at point-blank range, the receiver
    can saturate and skew the measurement. The signal measured says nothing about reception where
    you usually use the remote.

## 4. Reception OK, but nothing moves { #reception-ok }

If the log (**Radio → Log tab**) does show the frames of your original remote, the problem is no
longer reception:

* **The device obeys the interface's commands poorly or not at all**: first raise the **Transmit
    power** to 11 dBm ([Transmission](index.md#transmission) tab). If even at 11 dBm nothing
    changes, the motor's frequency may have drifted a little. Then lower the **Transmit
    frequency** slightly, **in small steps**, toward the frequency on which this motor's remote
    transmits, as measured by the [remote test](remote-test.md) or the
    [scan](frequency-scan.md). Try the device after each step.
* **Transmission impossible (TX)**: the CC1101 can only transmit through the **GDO0** pin — not
    GDO2. If your GDO0/GDO2 settings are swapped, reception keeps working (it accepts both pins)
    but any command sent from the interface stays silent: remotes recognized, devices motionless.
    To check transmission itself, use the [transmission test](index.md#transmit-test) with
    another controller within range.
* **Motor memory full**: Somfy motors have a limited number of slots for stored remotes. If it is
    full, the motor silently ignores any new pairing attempt — see
    [Pairing](../../home/devices/pairing.md).
* **Unknown address in the log**: if the row shows *Unknown remote*, the frame comes from a remote
    that you have not (yet) linked to this device — see
    [Linked remotes](../../home/devices/edit.md#remotes).

## 5. Reading the log to understand what is happening { #reading-the-log }

The **Log** tab of **Radio** shows each decoded frame in real time, the most recent at the top —
see the [Log](index.md#log) tab for the full details of each column and button. For a quick
diagnosis:

* A frame marked **invalid** (red badge) was received but does not follow the expected format —
    the typical symptom of a setting still at the limit, not necessarily of a total failure. See
    [Recognizing an invalid frame](index.md#invalid-frame) for the exact causes.
* **RSSI**: the closer the value is to 0, the better the reception — 🟢 green above -70 dBm,
    🟠 orange between -70 and -85 dBm, 🔴 red below -85 dBm (see
    [the threshold details](index.md#rssi)).
* `Copy` puts the frames currently shown (search and **Valid** filter applied) on the clipboard —
    essential for asking for help on the forum or GitHub.

!!! important "Important"

    Avoid placing the controller near a microwave or a Wi-Fi router: both sources generate noise
    in the 433-434 MHz band that can drown out your remotes.
