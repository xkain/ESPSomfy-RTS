---
fr_source: 55621cf10186
---

# Motor control with GPIO

ESPSomfy-RTS can drive motors through the GPIO pins, either with external relays or by modifying an existing remote ("dissected remote"). This setup lets you mix radio motors with wired motors controlled by relays or triggered from an unsupported remote. You can use any free output pin on your ESP32 to command up or down. The controller refuses a pin already taken by the active radio, by the Ethernet chip or by another device, as well as a pin that cannot be used as an output.

# IO-Relay protocol { #io-relay }
On top of the radio protocols, ESPSomfy-RTS supports two distinct GPIO protocols. If you bought "bare" motors without a controller, you can simply trigger them with a pair of relays.

!!! important "Important"

    Do not confuse the `IO-Relay protocol` with the `IO protocol`: they are two completely different things

## How it works { #io-relay-how }
When you select IO-Relay as the motor protocol, ESPSomfy RTS powers the selected pin for up or down depending on the direction wanted. When the target position is reached, the pin is turned off automatically.

* **Movement logic**: the ESP32 activates (pulls high) the up pin to move up and the down pin to move down. At rest, both pins are off (pulled low). The **Low Level Trigger** option inverts these two states: that is what most ready-made relay modules expect, as they switch on when their input goes low.
* **Same as radio**: in this setup, the motors work as if they were driven by radio. All the functions, such as the "My" button, work perfectly. Even positioning is supported!
* **Interoperability**: if you have a free channel on a radio remote, you can even link it to move this non-radio motor. You can also link this motor to a sun or wind sensor.

## Configuration { #io-relay-setup }

Select the `IO-Relay` protocol for the device. Two drop-down menus appear to choose the pins of the Up and Down relays.

* **Timing**: do not forget to set your travel times so that the motor knows when to stop, especially if you have no limit switches.
* **Dry contact**: if the type is "Dry Contact", ESPSomfy RTS simply toggles the relay (On/Off). Useful for adding simple switches (a single pin used).

<img class="on-glb" width="100%" src="../img/controle-des-moteurs-avec-gpio-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/controle-des-moteurs-avec-gpio-1-sombre.webp#only-dark" />

!!! note "Note"

    Only one pin is active at a time, to make sure no contradictory command reaches the motor. The activation time is set by your up/down travel time settings (handy if your motor is slower going up than going down).


# IO_Remote protocol { #io-remote }
If you have an unsupported radio protocol, you can add your own support by dissecting an original remote. ESPSomfy-RTS then simulates presses on the Up, Down and My buttons.

!!! important "Important"

    Do not confuse the `IO_Remote protocol` with the `IO protocol`: they are two completely different things

## How it works { #io-remote-how }
As with the IO-Relay protocol, all the functions remain available. However, since you get no state feedback from the motor while it runs, you can only control the motor through the ESPSomfy-RTS interface to keep it accurate.

Each command is a simulated press: the pin stays active for 200 ms per repeat, set by the device's **Frame repeats** setting. The **Low Level Trigger** option applies to this protocol too.

## Configuration { #io-remote-setup }
Select `IO_Remote`. Depending on the number of buttons of the remote you are emulating, you get between 1 and 3 pin selections. For example, a dry contact or a single-button garage door only shows the "Down" pin.

<img class="on-glb" width="100%" src="../img/controle-des-moteurs-avec-gpio-2-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/controle-des-moteurs-avec-gpio-2-sombre.webp#only-dark" />

!!! note "Note"

    It is advisable to do some research on the web for the wiring. Many remotes work perfectly when powered from the ESP32's 3.3V pins. The middle pin of the button is then connected to the pin provided for the `up`, `down` and/or `my` buttons.
