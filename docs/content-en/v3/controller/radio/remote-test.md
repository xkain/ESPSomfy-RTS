---
fr_source: 3c60ca5e9999
---

# Remote test

ESPSomfy-RTS must **recognize the signal of your remotes** to drive your devices. This test
checks it, **one remote after another**. For those that are not recognized, it **measures their
frequency** and proposes a setting. **If all your remotes are recognized, no radio setting is
needed.**

It opens from the [Reception](index.md#reception) tab of the Radio page, **Reception wizard**
tile, with `Test my physical remotes`. The radio must be enabled and saved. On its first step,
`Scan the band without the wizard` closes the test and opens the
[frequency scan](frequency-scan.md).

![Remote test window](v3/img/radio-fen-test){ .on-glb }

The left column (at the top on a phone) reminds you of the **Current listening window** and the
three steps: **Prepare**, **Test**, **Settings**.

!!! note "When to use it"

    Useful if only some devices obey: it is the sign that your remotes do not all transmit on
    exactly the same frequency.

## How it goes { #steps }

1. **Gather all your remotes**, then `Start`. Those that ESPSomfy-RTS already recognizes need
   nothing; for the others, it will measure their frequency. Nothing is saved without your
   consent.
2. **Remote 1 — press a button.** Any button, within range of the controller; a **short press**
   is enough. The wizard listens with the current settings, **12 seconds** per remote. A remote
   that transmits outside the listening window is **not recognized**, even if you insist: if one
   or two presses give nothing, its frequency is most often the cause. Let the 12 seconds run
   out, then choose `Measure its frequency`. `Stop here` closes the test, which the tile lets you
   resume; from the second remote on, `I have no other` goes straight to the summary.
3. It shows the result, then asks *Do you have another remote?*: `Yes, another one` or
   `No, I'm done`, and so on. Below the result, the **Remotes tested** list grows.

### What the test can answer { #results }

| Result | Meaning |
|---|---|
| *Remote 1 recognized* | it is decoded with the current settings: the wizard gives its **ID** and its **signal** (in dBm). It works as is |
| *This remote has already been tested* | you pressed a remote already tested; press another one |
| *Remote 2 not recognized* | nothing was decoded: check the battery and the range, `Retry`, or `Measure its frequency` |

To **measure the frequency**, **hold a button down**; if it stops, release and press again. Only
the frequency matters here: the signal shown during the measurement says nothing about reception
where you usually use the remote. A chart follows the scan live: the current listening window,
the **Scan position** moving along the band, and one bar per step, colored according to the
signal. Once the measurement is done, the **Selected frequency** shows for two seconds in the
middle of the bars that exceed the threshold (see
[How the measurement is made](#how-it-is-measured)). With no measurable signal after
26 seconds, about two and a half passes, the measurement stops. `Cancel`, or closing the window,
stops it too. `Skip` skips this remote. The measurement then says:

| Measurement | Meaning |
|---|---|
| *transmits on … MHz, outside the listening window* | the frequency will need adjusting |
| *transmits on … MHz, already inside the listening window* | the frequency is not the cause: check the **decoding** (**Decoding** tile of the Reception tab), the battery or the range |
| *No signal was received* | hold a button down firmly, check the battery, move closer |
| a signal too short | press again, holding the button until the measurement shows |

![Remote test, Test step: one remote recognized, another measured outside the listening window](v3/img/radio-fen-test-2){ .on-glb }

### The end of the test { #end }

- **All recognized**: *Your 3 remotes are recognized*. No need to change the frequencies.
- **Some to adjust**: for example *Recognized: 1, to adjust: 2*. Of the three remotes tested, one
  was recognized as is, and two transmit outside the listening window, so their frequency was
  measured. Next come the **Suggested settings** (listening frequency and bandwidth, with their
  current value), on a chart of the **Measured frequencies**: current window, suggested window.
  The transmit frequency to your devices does not change. `Save` applies them; then run the test
  again to confirm.
  If none was recognized, the text only says whether the factory bandwidth is enough for them
  (*Your remotes are closely grouped…*) or whether it had to be widened.
- **Only unrecognized ones**: changing the frequency would not help, since they already transmit
  inside the listening window.

![Remote test, Settings step: the proposed settings](v3/img/radio-fen-test-3){ .on-glb }

## The result stays shown { #result-kept }

The **Reception wizard** tile keeps the result for the session: the list of remotes tested,
then *All your remotes are recognized*, or `See the proposed settings`, or an interrupted test
that can be resumed (`Continue the test`). Closing the window loses nothing.

Saving new radio settings **erases this result**: run the test again to confirm that all your
remotes are recognized with the new settings.

## How the measurement is made { #how-it-is-measured }

The wizard drives the same scan as the manual tool (the whole 433-434 MHz band, in 10 kHz
steps), but keeps **neither** the raw peak **nor** the frequency the scan highlights on its own.
On a bench, repeating the measurement five times on a remote that does not move gives:

| Method | Spread over 5 measurements |
|---|---|
| Top of the peak (what the raw scan shows) | 40 kHz |
| **Middle of the detection window** (what the wizard keeps) | 10 kHz — its own quantization step, not noise |

The receive filter is ~100 kHz wide: its top is flat over a good part of that width, which makes
the strongest point unreliable from one pass to the next. The edges, on the other hand, drop
sharply (about 12 dB) from the next step — the wizard detects these two edges and keeps their
middle, a much more repeatable measurement.

## An isolated measurement: keep or exclude? { #outlier }

If one of the measurements is very far from the others, the wizard points it out before
concluding. It does so from three remotes to adjust, when they spread over more than 100 kHz and
removing the farthest one reduces that spread by at least 70 %. Including it would force the
band to be widened to the point of degrading the reception of **all** the other remotes, for a
signal that is probably a third-party device picked up by mistake rather than a real remote of
yours. `Remove this measurement` sets it aside; `Keep all` takes it into account, if it really is
one of your remotes. The wizard never decides on its own.

## The calculation { #calculation }

Once the measurements are kept:

* **Listening frequency** = midpoint between the lowest and the highest measurement (and not
    their average, which would be swayed by a group of close measurements at the expense of an
    isolated case).
* **RX bandwidth** = the gap between the lowest and the highest, plus a safety margin of 10 kHz
    on each side (the resolution of the measurement itself) — **without ever going below the
    factory width (99.97 kHz)**. When some remotes are already recognized, the proposed settings
    **also cover the current listening window**, not only the measured remotes. If all your
    remotes are grouped (the most common case), the wizard therefore finds exactly the factory
    bandwidth: it confirms rather than tinkers, and only widens when the measurements truly
    require it.

!!! note "Note"

    Widening the band is never free: a wider window also picks up more ambient noise — see
    [Understanding the listening window](index.md#listening-window). If the gap between your
    remotes exceeds what the CC1101 can cover, the wizard tells you rather than proposing a
    setting that would degrade all reception for nothing — in that rare case, check that it is
    not actually two different transmitters.
