---
fr_source: 5fc1d769c8fc
---

# Frequency scan

The **frequency scan** measures the real frequency of a remote. It is the tool to use when a remote
does not appear in the [Radio logs](logs.md) and you suspect a tuning gap — see
[the rule that decides whether a remote is heard](configure.md#reception-rule).

It is opened from the **Radio** sub-tab, with the **`SCAN`** button. A **Radio Frequency Scan**
window shows: *"Scan surrounding frequencies to identify and configure your radio devices."*

<img class="on-glb" width="100%" alt="Radio scanner interface" src="../img/balayage-de-frequence-clair.webp#only-light" /><img class="on-glb" width="100%" alt="Radio scanner interface" src="../img/balayage-de-frequence-sombre.webp#only-dark" />

---

# Procedure { #procedure }

1. Click **`START`**. The controller sweeps the **433.00 → 434.00 MHz** band in 10 kHz steps every 100 ms,
    that is a full pass in **a little over 10 seconds**, and starts again.
2. When the scan crosses the remote's frequency, a **peak** appears on the graph and the frequency
    shows (for example `433.19 MHz`), along with the RSSI.
3. Click **`STOP`**.
4. Click **`SET FREQUENCY`** to put the measured value into the **Base Frequency** field of the
    Radio sub-tab.
5. **Essential:** click **`SAVE`** at the bottom of the Radio sub-tab. Without it, nothing is
    stored.

!!! important "Important"

    **Do not expect it to work the first time, and do not try to hold the button until the end of
    the scan: it is physically impossible.** The scan only crosses your remote's frequency for
    **about 1.6 seconds per 10-second pass** — the remaining 85 % of the time, your transmission is
    lost. And a Somfy or generic remote **stops transmitting after 10 to 15 seconds** of the button
    held down, for safety.

    The right method: press, hold for 10 seconds, release, start again right away. No peak does not
    mean your remote is out of range, only that it has not been crossed yet.

!!! tip "Tip"

    **Do not hold the remote against the antenna.** At point-blank range, the receiver saturates
    and the peak spreads over the whole band, which makes the measurement useless. One to two
    meters is the right distance.

---

# Reading the result honestly { #reading-result }

The value the firmware keeps is the **top of the peak**. But this top is flat, and that is the
tool's main limit, measured on the bench:

* Over **five consecutive passes**, for a perfectly still remote, the value kept spreads over
    **40 kHz** (from 433.190 to 433.230 MHz). The top of the peak is flat over nearly 70 kHz: there
    is no clear maximum to find.
* The **edges**, on the other hand, are sharp: the signal drops by 12 dB in a single step.

**What to take from it:** do not treat the figure shown as a measurement to the kilohertz. Consider
it an **estimate within ± 20 kHz**, which is more than enough for what it is used for: deciding
which listening window to place yourself in.

!!! tip "Tip"

    **For a more reliable measurement, look at the graph rather than the figure.** Spot the first
    and last steps where the signal rises, and take the **middle** of that interval. This estimate
    is **four times more repeatable** than the top: it only varies by 10 kHz from one pass to the
    next, which is simply its own quantization step.

---

# Understanding the signal (RSSI) { #understanding-rssi }

The scan window shows, under the graph, a reminder of the RSSI scale and of what each level means.
It is the same scale as everywhere else in the interface, detailed in
[Reading the signal quality](configure.md#rssi-quality).

Here, the RSSI is not used to judge the quality of a link but to **spot the peak**: what counts is
less its absolute value than its gap with the neighboring steps. A peak that only rises 2 or 3 dB
above the background noise cannot be used — move closer and start again.

---

# What next? { #what-next }

Measuring a frequency does not settle anything by itself. What counts is the window you are going
to place yourself in, and it must suit **all** your remotes at once.

So measure each one before deciding, then see [Tuning the radio](configure.md#tuning), and in
particular the example ["6 devices out of 8 respond"](configure.md#example-6-of-8), which goes
through the full calculation.

!!! warning "Warning"

    **Beware of the "I measure, I set, I save" reflex.** If you click `SET FREQUENCY` after
    measuring a single remote, you re-center the radio on that one — and you risk losing all the
    others, as well as transmission to the motors that worked. Measure first, decide afterwards.

---

**Related pages:** [Configuring the radio](configure.md) · [Radio logs](logs.md)
