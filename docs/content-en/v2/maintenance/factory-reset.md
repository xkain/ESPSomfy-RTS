---
fr_source: b110d80d31da
---

# Factory Reset

## Troubleshooting & Factory Reset { #troubleshooting }

If you lose access to the web interface (network configuration error or forgotten password) or if the controller behaves erratically, you can perform a reset to bring the controller back to its "out-of-the-box" state.


!!! tip "Tip"

    Use these procedures as a last resort, if the "Restore" button in the web interface can no longer be reached.

!!! important "Important"

    **No indicator LED since v2.5.4.** Whatever your board, no light will guide you: the
    procedure is done **blind**, counting the seconds. GPIO 02 was freed to widen compatibility
    across the ESP32 variants; the indicator LED came back with v3.0.0.

    From v2.5.1 to v2.5.3, on a classic ESP32, the LED wired to GPIO 02 blinked during the
    procedure.

    **The firmware does not change:** after a reset, you stay on the version you had.

# The reset by power cycles { #power-cycle-reset }

Two levels, so as not to lose your devices, your rooms and the rest for nothing.

**The window is 5 seconds.** Each time it is plugged in, the controller waits five seconds before
starting for good. Unplugging during this delay counts one cycle. Letting the five seconds go by
does not just miss the cycle: **the counter goes back to zero**, and you have to start over from
the beginning.

### The two levels (v2.5.1+) { #two-levels }

1. **Network and security reset: 3 cycles.**
   Unplug then plug back in 3 times, each time within five seconds.

    *Result: Wi-Fi erased, Ethernet choice forgotten, IP address back to DHCP and security
    turned off. Your devices, MQTT and the hostname are kept. The controller restarts in Access
    Point mode: the network carries its hostname, `ESPSomfyRTS` if you have not changed it.*

2. **Full reset: 6 cycles.**
   Carry on at the same pace up to the 6th plug-in.

    *Result: back to the "out-of-the-box" state, all configurations are lost. The controller
    restarts in Access Point mode, under the default name `ESPSomfyRTS`.*

<figure>
  <iframe src="../img/factory-reset/index.html" title="Animation of the reset sequence" loading="lazy"
    style="width:340px; max-width:100%; aspect-ratio:2/3; border:0;"></iframe>
  <figcaption>Animation of the reset sequence, sped up. The red glow is the board's power light,
  when it has one: it lights up as soon as the board is plugged in, the firmware has nothing to do
  with it.</figcaption>
</figure>

### The timing, cycle by cycle { #timing }

| After plugging in | What to do |
| :--- | :--- |
| **The first 5 seconds** | Unplug to count one cycle. |
| **Beyond 5 seconds** | Too late: the controller starts and the counter goes back to zero. |
| **At the 3rd or 6th cycle** | Do not unplug any more. Let the controller finish and restart on its own. |


!!! tip "Tip"

    Once access is back (http://192.168.4.1), remember to back up your configuration. It will save you from having to pair your devices again after a future full reset.


!!! important "Important"

    **Availability:** this two-level system has existed since **v2.5.1**. Earlier versions do not
    offer this manual reset.
