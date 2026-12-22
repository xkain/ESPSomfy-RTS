---
title: Compatible remotes
fr_source: fb85b7bbdfb1
---

# Compatible remotes

This page lists the remotes, sensors and radio accessories whose behavior with ESPSomfy-RTS users
have reported. It applies to v2.x as well as to v3.x.

!!! info "Where this information comes from"

    It is drawn from reading **all the tickets** of the original v2.x repository
    ([rstrouse/ESPSomfy-RTS](https://github.com/rstrouse/ESPSomfy-RTS/issues)), open and closed,
    and their comments, as of October 28, 2026. The tickets of
    [this fork](https://github.com/xkain/ESPSomfy-RTS/issues) were read too: they mention no
    further remote model. These are **user reports**, not tests run by the project: a model missing
    from the list is not incompatible for all that, and a listed model may behave differently
    depending on its series or the motor's. The numbers in brackets point to the ticket concerned.

## The rule that decides everything { #the-rule }

ESPSomfy-RTS speaks **Somfy's RTS protocol, on 433.42 MHz**. The only useful question is therefore:
*are the remote, and the motor it controls, RTS?*

* The **RTS** label appears on the product or in its manual: **compatible**.
* The **io** label (io-homecontrol) appears on the product: **incompatible**. It is another
  technology, on 868 MHz, two-way and secured, which the firmware can neither decode nor transmit.
  The CC1101 chip also covers the 868 MHz band, but the modules sold for 433 MHz are tuned for
  that band only ([#99](https://github.com/rstrouse/ESPSomfy-RTS/issues/99),
  [#503](https://github.com/rstrouse/ESPSomfy-RTS/issues/503)).

!!! warning "Beware of ranges with two versions"

    Many models exist in two versions, **RTS** and **io**, with almost identical names
    (*Situo 5 RTS Pure II* and *Situo 5 Variation A/M io Pure II*, *Smoove Origin RTS* and
    *Smoove Origin io*…). Read the complete label, not just the range name.

## Confirmed remotes { #confirmed }

These models have been seen working: their buttons show in the radio log, they link to a device,
and for many the device was also paired with the controller.

| Model | Remarks | Tickets |
| --- | --- | --- |
| **Telis 1 RTS Pure** | One channel. A very common control for awnings. | [#307](https://github.com/rstrouse/ESPSomfy-RTS/issues/307), [#399](https://github.com/rstrouse/ESPSomfy-RTS/issues/399), [#417](https://github.com/rstrouse/ESPSomfy-RTS/issues/417) |
| **Telis 4 RTS Pure** | Five channels: the fifth controls them all. One remote links to several devices; several remotes link to the same one (up to 7 on v2, 15 on v3). | [#25](https://github.com/rstrouse/ESPSomfy-RTS/issues/25), [#131](https://github.com/rstrouse/ESPSomfy-RTS/issues/131), [#256](https://github.com/rstrouse/ESPSomfy-RTS/issues/256) |
| **Telis 4 Modulis** (central wheel) | Sends up/down step commands: set the frame length to **80 bits** for the controller to reproduce them. | [#161](https://github.com/rstrouse/ESPSomfy-RTS/issues/161), [#237](https://github.com/rstrouse/ESPSomfy-RTS/issues/237) |
| **Telis 16 RTS Pure** | Do not give the same address to a device and to a group (rolling codes out of sync). | [#371](https://github.com/rstrouse/ESPSomfy-RTS/issues/371), [#655](https://github.com/rstrouse/ESPSomfy-RTS/issues/655) |
| **Situo 1 RTS Pure II** and **Situo 5 RTS Pure II** | The most cited models. | [#20](https://github.com/rstrouse/ESPSomfy-RTS/issues/20), [#32](https://github.com/rstrouse/ESPSomfy-RTS/issues/32), [#72](https://github.com/rstrouse/ESPSomfy-RTS/issues/72), [#120](https://github.com/rstrouse/ESPSomfy-RTS/issues/120), [#127](https://github.com/rstrouse/ESPSomfy-RTS/issues/127) |
| **Smoove 1 RTS** and **Smoove Origin RTS** | Wall controls. Check that it is not the *io* version. | [#3](https://github.com/rstrouse/ESPSomfy-RTS/issues/3), [#48](https://github.com/rstrouse/ESPSomfy-RTS/issues/48), [#243](https://github.com/rstrouse/ESPSomfy-RTS/issues/243), [#678](https://github.com/rstrouse/ESPSomfy-RTS/issues/678) |
| **Decoflex RTS** | Wall control, reported compatible just like the Smoove RTS. | [#319](https://github.com/rstrouse/ESPSomfy-RTS/issues/319) |
| **Centralis RTS** (central wall control) | Links normally. Presses on the wall control and on the controller get mixed up if rolling codes diverge. | [#202](https://github.com/rstrouse/ESPSomfy-RTS/issues/202), [#307](https://github.com/rstrouse/ESPSomfy-RTS/issues/307) |
| **Chronis RTS** (timer) | Links once the radio is tuned. The remote's internal programs are not relayed, only the commands it transmits are. | [#202](https://github.com/rstrouse/ESPSomfy-RTS/issues/202) |

## Gates and garage doors { #gates }

Gate remotes often have no **PROG** button: pairing mode is entered on the motor (power button
held for about 2 seconds), then the controller transmits the command in turn. They only send a
single `Toggle` command, on **80 bits** in most reported cases. The device type to choose is a
**one-button** *Gate* or *Garage*.

| Model | Reported state | Tickets |
| --- | --- | --- |
| **Keytis 2 NS RTS** | Works, including when linking several remotes. | [#388](https://github.com/rstrouse/ESPSomfy-RTS/issues/388) |
| **Keypop 2 RTS** (Evolvia / Exavia gate) | Works: one device per button, the addresses of the two buttons being 65,536 apart. | [#199](https://github.com/rstrouse/ESPSomfy-RTS/issues/199), [#469](https://github.com/rstrouse/ESPSomfy-RTS/issues/469), [#593](https://github.com/rstrouse/ESPSomfy-RTS/issues/593) |
| **Keytis RTS** with Dexxo Optimo / Evolvia 400 motor | Correct reception, but several users did not manage the pairing; the cause is most often the transmit wiring (TX/RX pins swapped in the settings). | [#442](https://github.com/rstrouse/ESPSomfy-RTS/issues/442), [#472](https://github.com/rstrouse/ESPSomfy-RTS/issues/472), [#498](https://github.com/rstrouse/ESPSomfy-RTS/issues/498), [#657](https://github.com/rstrouse/ESPSomfy-RTS/issues/657) |
| **Keygo RTS** | One-button Keygos link and open the gate fine, but a gate's position cannot be deduced from a `Toggle`. A case of frames all reported invalid with the *Keygo 4 RTS* is still open. | [#156](https://github.com/rstrouse/ESPSomfy-RTS/issues/156), [#677](https://github.com/rstrouse/ESPSomfy-RTS/issues/677) |
| **Dexxo Pro / Optimo RTS** motors | Work in 1- or 3-button mode depending on the motor's setting. | [#138](https://github.com/rstrouse/ESPSomfy-RTS/issues/138), [#143](https://github.com/rstrouse/ESPSomfy-RTS/issues/143), [#243](https://github.com/rstrouse/ESPSomfy-RTS/issues/243) |

## Sensors and radio accessories { #sensors }

| Model | Reported state | Tickets |
| --- | --- | --- |
| **Soliris RTS** (sun and wind sensor) | Links like a remote. Sun and wind can also be simulated from the controller. | [#54](https://github.com/rstrouse/ESPSomfy-RTS/issues/54), [#147](https://github.com/rstrouse/ESPSomfy-RTS/issues/147), [#443](https://github.com/rstrouse/ESPSomfy-RTS/issues/443) |
| **Eolis RTS** (wind sensor) | Links. The **Eolis 3D RTS** model, with vibration detection and 80-bit frames, is not received consistently. | [#282](https://github.com/rstrouse/ESPSomfy-RTS/issues/282), [#594](https://github.com/rstrouse/ESPSomfy-RTS/issues/594) |
| **Sunis RTS** (sun sensor) | Reception reported only during the frequency scan, not in the normal log: open case. The **Sunis WireFree II io** version is incompatible. | [#495](https://github.com/rstrouse/ESPSomfy-RTS/issues/495), [#682](https://github.com/rstrouse/ESPSomfy-RTS/issues/682) |
| RTS dry contact (ref. **1841022**) | Works in one-button *Garage* mode; its control interface is unusual (it had first answered only `My + Up` / `My + Down`). | [#153](https://github.com/rstrouse/ESPSomfy-RTS/issues/153) |

## Remotes from other brands { #other-brands }

A few motors sold under other brands speak a **dialect** of Somfy. They are controlled by choosing
the **RTW** or **RTV** protocol for the device, and their remote links the same way.

* **ASA / Mantion SMT motors** (RTW): work. The defect reported on the original line, where the
  `Up` and `Down` buttons of a linked remote were read as `My`, has been **fixed in this fork**
  ([#38](https://github.com/rstrouse/ESPSomfy-RTS/issues/38),
  [#664](https://github.com/rstrouse/ESPSomfy-RTS/issues/664)).
* **PL01 transmitter** (RTV, **433.92 MHz**): works. The CC1101 only listens to one frequency at a
  time, so this transmitter and a classic Somfy remote are not received at the same time
  ([#77](https://github.com/rstrouse/ESPSomfy-RTS/issues/77),
  [#292](https://github.com/rstrouse/ESPSomfy-RTS/issues/292)).
* **Silent Gliss SG10948**: reported with no reception at 433.42 MHz; to be tried on 433.92 MHz in
  RTV, with no result reported ([#178](https://github.com/rstrouse/ESPSomfy-RTS/issues/178)).

## Incompatible { #incompatible }

| Model | Reason | Tickets |
| --- | --- | --- |
| **Situo 1 / 5 io**, **Situo 5 Variation A/M io** | io-homecontrol, 868 MHz | [#9](https://github.com/rstrouse/ESPSomfy-RTS/issues/9), [#89](https://github.com/rstrouse/ESPSomfy-RTS/issues/89), [#503](https://github.com/rstrouse/ESPSomfy-RTS/issues/503) |
| **Smoove Origin io**, **Smoove Uno A/M io** | io-homecontrol | [#495](https://github.com/rstrouse/ESPSomfy-RTS/issues/495), [#567](https://github.com/rstrouse/ESPSomfy-RTS/issues/567) |
| **Keygo io**, **Maestria io**, **Sunis WireFree II io** | io-homecontrol | [#412](https://github.com/rstrouse/ESPSomfy-RTS/issues/412), [#495](https://github.com/rstrouse/ESPSomfy-RTS/issues/495), [#529](https://github.com/rstrouse/ESPSomfy-RTS/issues/529) |
| **TaHoma** and **Connexoon** hubs | io-homecontrol gateways (their RTS side can be controlled, but not their io devices) | [#355](https://github.com/rstrouse/ESPSomfy-RTS/issues/355), [#495](https://github.com/rstrouse/ESPSomfy-RTS/issues/495) |
| **40-bit** remotes (Nobily / Dooya type) | Frame of another family, not decoded | [#178](https://github.com/rstrouse/ESPSomfy-RTS/issues/178) |

## If your model is not in the list { #not-listed }

The method is always the same: press a button on the remote with the radio log open.

* A line appears with the `RTS`, `RTW` or `RTV` protocol: the model can be read, and it is quite
  likely to link and be controlled.
* Nothing appears: first check the wiring and the receiver's tuning (a Somfy RTS remote that
  cannot be heard is almost always a wiring or settings problem). Then run a frequency scan: if
  the remote shows up nowhere, it is most likely not RTS on 433 MHz.
* An invalid frame or an unknown command: the remote speaks a neighboring dialect. Try the `RTW`
  or `RTV` protocols, and a frequency of 433.92 MHz.

For the detailed steps, see the [Radio troubleshooting](../v3/controller/radio/troubleshooting.md)
page and the [components](components.md) needed.
