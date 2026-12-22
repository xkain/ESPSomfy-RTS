---
fr_source: 2f4d91b16385
---

# Radio logs

The **Logs** sub-tab (`Radio → Logs`) shows the radio frames received, live. It is the central
diagnostic tool: as long as a remote does not appear here, nothing will work.

<img class="on-glb" width="100%" alt="Radio logs" src="../img/journaux-radio-clair.webp#only-light" /><img class="on-glb" width="100%" alt="Radio logs" src="../img/journaux-radio-sombre.webp#only-dark" />

The most recent frames show **at the top** of the list. Each frame received creates a line. A
remote repeats its frame as long as the button is held: a short press often gives a single line, a
slightly longer press gives several, with the same code.

---

# The columns { #columns }

| Column | Content |
| :--- | :--- |
| **Key** | The frame's obfuscation key. Depending on the protocol, it also holds the raw command value: the controller extracts the command byte from it for the RTW and RTV protocols. |
| **Address** | The 24-bit address of the transmitting remote. |
| **Command** | The button pressed (see the list below). |
| **Code** | The rolling code carried by the frame. |
| **RSSI** | The strength of the signal received for this frame. |
| **Bits** | The number of bits of the frame, and the protocol. Most often 56 or 80. |
| **Time** | Local time, in the time zone set in [Options](../configuration/options.md). |

<details markdown="1">
<summary>👉 The possible values of the "Command" column</summary>

`Up` · `Down` · `My` · `My+Up` · `My+Down` · `My+Up+Down` · `Up+Down` · `Prog` · `SunFlag` ·
`Sensor` · `Step Up` · `Step Down`

</details>

## The buttons { #buttons }

* **`COPY`**: copies the whole log to the clipboard.
* **`CLEAR`**: empties the list, to start a clean test session.

## Asking for help { #asking-for-help }

The copied log is **the most useful attachment** you can provide: it holds your remotes' addresses,
the protocol, the RSSI and the timestamps. Start with `CLEAR`, reproduce the problem, then `COPY`:
you get a short, readable trace rather than hundreds of lines.

Three places, depending on what you are looking for:

| Your situation | Where to go |
| :--- | :--- |
| **A question, a setting that resists, an installation to fine-tune** | A topic dedicated to ESPSomfy-RTS is open on the [HACF forum](https://forum.hacf.fr/t/espsomfy-rts-pour-la-gestion-de-vos-volets-rts-nouvelle-version/77935) (in French). Other users may be able to answer you before I do. |
| **A doubt about the expected behavior, an idea, a request** | The repository's [GitHub Discussions](https://github.com/xkain/ESPSomfy-RTS/discussions). |
| **A reproducible firmware defect** | A [GitHub issue](https://github.com/xkain/ESPSomfy-RTS/issues): the expected behavior, the one observed, and the firmware version. |

!!! tip "Tip"

    When in doubt, the **forum** first. A configuration problem usually finds its answer there
    faster, and if it turns out the firmware is at fault, the issue will be opened afterwards with
    a diagnosis already roughed out.

!!! note "Note"

    Remember to attach, on top of the log: the **firmware version** (visible in
    [Firmware](../configuration/firmware.md)), your **board model**, and your radio settings —
    base frequency, bandwidth, and so on.

---

# Testing transmission { #transmission-test }

Since v2.6.5, the page hides a transmission tool. The log proves that a remote is **received**;
this test checks the reverse: that the controller **transmits**.

To show it, click the blue table header **five times in a row**. The **Transmission test** block
appears between the table and the `CLEAR` / `COPY` buttons.

<img class="on-glb" width="100%" alt="Transmission test" src="../img/journaux-radio-emission-clair.webp#only-light" /><img class="on-glb" width="100%" alt="Transmission test" src="../img/journaux-radio-emission-sombre.webp#only-dark" />

* **Transmitted address**: the remote address placed in the frame, in decimal, or in hexadecimal
    with a `0x` prefix. The default is `15066597` (`0xE5E5E5`), an address that belongs to no
    device: nothing moves. The circular arrow restores this value.
* **`TRANSMIT`** sends one `My` frame.
* **`SERIES OF 10`** sends ten, 1.5 seconds apart, with consecutive rolling codes.
* A line then shows the time, the address and the code of each transmission.

A controller cannot hear itself: **read the frame in the log of another controller**, or of a test
bench within range. Compare the address and the codes shown on both sides. With the series of 10,
a code missing from the receiving controller's log is a lost frame.

!!! warning "Warning"

    Keep the default address. Another address may be one of your remotes, and the frame then goes
    to the motors that know it.

!!! note "Note"

    Nothing is saved: reloading the page hides the block and restores the default address. If the
    radio is disabled, the block says so and transmits nothing.

---

# Identifying the protocol (Bits column) { #identify-protocol }

This is the most useful use of this page: knowing what to choose when adding a device.

| Value shown | Protocol to select |
|---|---|
| **56-S** | standard **RTS** (56 bits) |
| **80-S** | extended **RTS** (80 bits) |
| **56-W** | **RTW** (often ASA brand motors) |
| **56-V** | **RTV** |

!!! tip "Tip"

    Unsure about the type of your motors? Do not guess: open this page, operate the original
    remote, and read the suffix. `-S`, `-W` or `-V` gives you the exact configuration to apply in
    [Configuring the radio](configure.md#protocols-defaults) or on the device itself.

---

# Reading the RSSI { #reading-rssi }

The scale of values is given once and for all in
[Reading the signal quality](configure.md#rssi-quality).

What is specific to this page is reading it **frame by frame**: a weak RSSI on a frame that still
appears is not necessarily a problem, since the frame was decoded. What should alert you is a
remote that **only appears one time out of three**: the signal is then on the edge of dropping out.
Move the controller closer, or rethink its placement.

---

# Troubleshooting guide { #troubleshooting }

## The radio is disabled, or the radio icon stays crossed out in red { #radio-disabled }

The ESP32 cannot talk to the CC1101 module. The problem is upstream of the radio:

* **Wiring**: check the solder joints and the pin order. Careful, the order is reversed
    (right/left) when you turn the CC1101 module over to plug it in.
* **Configuration**: check that the GPIOs entered in [GPIO assignment](configure.md#gpio-assignment)
    match the real wiring, SCLK/CSN/MOSI/MISO first.
* **GPIO conflict**: on an Ethernet board, make sure no SPI pin is shared with the network
    controller.

## The RSSI moves, but nothing appears in the logs { #rssi-no-frames }

The radio picks up energy without managing to decode anything. Three causes, in this order:

1. **RX and TX pins swapped.** This is the most frequent one, and the quickest to rule out.
2. **Listening window badly placed.** Push the **RX Bandwidth** to the maximum (`812.50 kHz`) and
    save: if frames appear, it is a frequency gap, and the [tuning procedure](configure.md#tuning)
    is what you need.
3. **Ambient noise.** Microwave oven, Wi-Fi router, switching power supply right nearby.

!!! note "Note"

    Do not look at the **deviation**, contrary to what you often read: it has **no effect on
    reception**, this has been measured. The explanation is in
    [Who does what](configure.md#who-does-what).

## Some remotes appear, others do not { #some-remotes-missing }

This is a tuning gap between your remotes, not a fault. The case is dealt with step by step in
["6 devices out of 8 respond"](configure.md#example-6-of-8).

## Reception OK but transmission impossible { #no-transmission }

The frames scroll by when you use the remote, but the interface moves no device:

* **RX/TX swap**: the CC1101 can only transmit through **GDO0**. If GDO0 and GDO2 are swapped in
    your settings, reception will work and transmission will fail — exactly this symptom.
* **Transmission frequency**: transmission only uses the **Base Frequency**, with no bandwidth to
    catch up. If you moved the frequency off center to recover a remote in reception, you may have
    lost transmission to the other motors.
* **Motor memory**: Somfy motors have a limited number of slots. If it is full, the motor ignores
    new pairing attempts.

To find out whether the controller really transmits, run the [transmission test](#transmission-test)
and read the frame in the log of another controller.

---

**Related pages:** [Configuring the radio](configure.md) ·
[Frequency scan](frequency-scan.md) · [Devices](../somfy/devices.md)
