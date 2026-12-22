---
fr_source: 636bcf2b8275
---

# Frequency scan

The scan sweeps the 433 MHz band while you hold a button of your remote, and keeps the frequency
where ESPSomfy-RTS hears it best. It opens from the [Reception](index.md#reception) tab of the
Radio page: `Test my physical remotes`, then the `Scan the band without the wizard` link below
the tips. It only changes the **listening frequency**, never the transmit one.

![Band scan](v3/img/radio-balayage){ .on-glb }

For several remotes at once, without interpreting anything yourself, prefer the
[remote test](remote-test.md).

## The left column { #left-column }

The left column (at the top on a phone) reminds you of the **Current listening window**, for
example *433.420 MHz ± 50 kHz*: the listening frequency, plus or minus half the bandwidth, so here
from 433.370 to 433.470 MHz. A legend follows for **Reading the signal**:

| Color | Signal | Meaning |
|---|---|---|
| Green | −30 to −60 dBm | Excellent |
| Orange | −60 to −90 dBm | Weak |
| Gray | below −90 dBm | Noise |

## Starting the scan { #start }

`Start` begins the scan from 433.00 to 434.00 MHz: *Scanning*. Keep the remote's button pressed;
if it stops, release and press again. Do not hold the remote against the antenna: at point-blank
range, the receiver saturates and skews the measurement. The signal measured here says nothing
about reception where you usually use the remote.

During the scan:

* **Scanned frequency**: the one the radio is listening to at that moment, and its signal;
* **Best signal**: the frequency you are interested in. It is not the highest bar: as soon as the
  signal has been heard above −75 dBm and then dropped on either side, it is the **middle** of
  that range, a more stable measurement from one pass to the next (see
  [How the measurement is made](remote-test.md#how-it-is-measured));
* the **Signal received across the band** chart plots the measured signal, with the current
  listening window in the background and the scan position; the pass number shows above it.

`Stop scanning` ends it, as do `Close` or leaving the page: the scan does not outlive the window that
shows it. During a scan, the controller no longer hears your remotes. If a scan is running while
this window is not open, started from another browser for example, a *Scanning* message offers to
`View` the window or to `Stop`.

## Applying the result { #apply }

![Band scan, selected frequency](v3/img/radio-balayage-resultat){ .on-glb }

| Result | What the page offers |
|---|---|
| *Heard best at … MHz*, with the signal received | `Listen at …` copies this frequency into the **Listening frequency** of the Reception tab and goes back there. The selected frequency is marked on the chart |
| *No signal detected* | keep the button pressed, move closer and check the battery, then `Run again` |

The copied frequency **is not saved yet**: `Save`, in the bar at the bottom of the Radio page,
applies it.

## One remote at a time { #one-remote }

The scan picks up **one** frequency. If your remotes do not all transmit on the same one,
scanning them one by one and then choosing a value only gives a compromise. The
[remote test](remote-test.md) measures each one and calculates by itself a listening window that
covers them all.
