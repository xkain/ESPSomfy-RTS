---
fr_source: 9cddab85389b
---

# Repeaters

ESPSomfy-RTS includes a signal repeating feature. The controller "listens" to the radio frames of your physical remotes and retransmits them instantly.

<img class="on-glb" width="100%" src="../img/repeteur-repeaters-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/repeteur-repeaters-1-sombre.webp#only-dark" />

### Why use the repeater? { #why-repeater }
This feature is useful when a physical remote is too far from a device to operate it directly. ESPSomfy-RTS picks up the signal and sends it again with the power of its own radio, acting as a "bridge" between the remote and the motor.

### ⚙️ How it works { #how-it-works }

* **Frame analysis**: at each reception, ESPSomfy-RTS checks whether the source address is in its list of repeaters.
* **Moment of silence**: to avoid radio collisions (two transmitters talking at the same time), the system waits for a brief moment of radio silence after the original transmission ends before repeating the frame.
* **Range**: since the range of ESPSomfy-RTS is generally greater than that of a small remote, the repeated signal reaches the target motors more easily.


### ⚠️ Precautions and limitations { #precautions }
Using repeaters increases radio traffic. Excessive use can saturate the 433 MHz frequency band.

!!! danger "Caution"

    **Risk of an infinite loop:**
    If you have several ESPSomfy-RTS controllers, **never set up the same remote as a repeater on more than one controller**.
    The controllers would send the signal back to each other endlessly (A repeats to B, B repeats to A, and so on), completely paralyzing your radio installation. **One remote = one single repeating controller.**


### Setting up a repeater { #setup }

The procedure is automated thanks to the scan feature:

1.  **Access**: go to the `Somfy` section > `Repeater` tab. It takes 7 remotes at most.
2.  **Start the scan**: click the `SEARCH REMOTE` button.
3.  **Capture**: the wizard shows. Press any button on your physical remote.

    <img class="on-glb" width="500" src="../img/repeteur-repeaters-2-clair.webp#only-light" /><img class="on-glb" width="500" src="../img/repeteur-repeaters-2-sombre.webp#only-dark" />

4.  **Confirmation**: as soon as the signal is heard, the wizard closes and the remote's address is added to the list of active repeaters.

    <img class="on-glb" width="500" src="../img/repeteur-repeaters-3-clair.webp#only-light" /><img class="on-glb" width="500" src="../img/repeteur-repeaters-3-sombre.webp#only-dark" />
