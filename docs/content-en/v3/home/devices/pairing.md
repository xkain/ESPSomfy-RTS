---
fr_source: 1c79e819b2de
---

# Pairing and direction

Pairing **stores ESPSomfy-RTS's address in the motor's memory**, the same way you add a new
remote to it. It is the first step of the [setup](create.md); it can be redone at any time from
the **Pairing** line of the [Settings](edit.md#setup) tab of the device's page.

!!! important "The back-and-forth is the motor's only feedback"

    RTS motors send back no confirmation. The only sign that an operation worked is a **short
    back-and-forth** of the device.

## Pairing { #pair }

In the wizard, the **Motor pairing** step holds two tiles: *The motor only obeys remotes it knows.
We will teach it to recognize ESPSomfy-RTS in two steps: first by opening its memory, then from
this screen.* From the device's page, the **Pairing** window follows the same two steps,
one after the other.

1. **Open the motor’s memory.** On the remote you just used at creation, or on a remote that
   already controls this device, hold the **Prog** button (often on the back) until the device
   makes a short back-and-forth. *The motor then stays in programming mode for about 2 minutes,
   the RTS standard: take your time.* Then `It moved back and forth`.
2. **Pair from this screen.** *Hold the Prog button below for about a second: the device should
   make another back-and-forth.* The button stays pressed while held, as on a real remote. The wizard then asks **What did the
   device do?**: `It moved back and forth` or `Nothing`.

If the device does not move: *Don’t worry: the memory may have closed, or the press was too
short. Hold Prog a little longer. Still nothing? Reopen the memory with your remote, then start
again.* `Try Prog again` or `Reopen the memory`.

### Garage door, gate, switch { #per-manual }

These devices do not always answer with a back-and-forth: the wizard relies on their manual. For
a switch, it speaks of the **receiver** rather than the motor (**Receiver pairing**).

1. *Open its memory as its manual explains: depending on the model, with the Prog button of a
   remote that already controls it, or with a button on the device itself.* *It usually stays
   open for 2 minutes: its manual gives the exact time.* Then `The memory is open`.
2. *Hold the Prog button below for about a second. The device confirms as described in its
   manual.* **Did the device confirm?** `It confirmed` or `Nothing`.

A device driven through a relay (`IO-Relay`, `IO_Remote`) has no radio: it has no pairing step.

![Pairing window, opened from the device's page](v3/img/equipements-tache-appairage){ .on-glb }

!!! warning "A single back-and-forth each time"

    Pairing and unpairing go through the **same command**. If the device makes more than one
    back-and-forth, you may just have removed the address instead of adding it. And do not answer
    `It moved back and forth` if it did not move: you would then have to unpair to start again
    cleanly.

!!! tip "Distance is rarely the cause"

    If pairing fails, it is most often because the motor's memory closed too soon, not because
    the controller is too far away.

## Unpairing { #unpair }

On a paired device, the **Pairing** window opens on **Pairing done**: *Paired: the motor
recognizes ESPSomfy-RTS.* — *Pair again if the device stops responding; unpair it before removing
or giving it away.* It offers `Pair again` and `Unpair`.

**Unpairing** follows the same gesture: *The motor forgets the ESPSomfy-RTS address; other
remotes stay paired.*

1. Open the motor's memory with a paired remote (**Prog** until the back-and-forth), then
   `It moved back and forth`.
2. **Send the unpairing**: `Prog`, then `It moved back and forth`.

The device goes back to *Not paired*, and the **Pairing** line of the device's page is to do
again.

## Expert mode { #expert-mode }

The window's ⋮ menu (or the wizard column's) switches between `Guided mode` and `Expert mode`. In
expert mode, the window keeps only two buttons: `Prog` and `It made another back-and-forth` (*The
second back-and-forth is the motor’s only feedback: this button records it.*). *Prog sent* confirms each press. The choice
is remembered by the browser.

## Direction { #direction }

Right after pairing, the **Direction** step checks that the device goes the right way. *If the
device goes the wrong way, no need to pair it again: “The opposite” fixes the direction, and it
can be changed at any time from its page.*

1. *Press **Up** and watch the device.* (`Open` for a door or a curtain, `Retract` for an
   awning.) `■ Stop` stops it.
2. **What did the device do?** `It went up` (or `It opened`, `It retracted`) ends the step.
   `The opposite` reverses the commands, saves them right away, and runs the test again: *The
   commands have been reversed. Let’s check it is right now.*
3. `Nothing`: *The device did not react: the pairing probably did not take.* `Test again`, or
   `Pair again`.

The line then shows **Normal direction** or **Reversed direction**. Reopened from the device's
page, the step offers `Reverse the direction` and `Test again`. The same setting exists in the
Settings tab, on the **Reversed commands** line.

For a tilt-only blind, the step is called **Slat direction**: you test `Open the slats`, and the
answer is `The slats opened`.

### Command test { #command-test }

A one-button door or gate, and a switch, have no direction: the step becomes a **Command test**.
*Press the button and watch the device.* The button is called `Operate`, or, for a switch,
depending on what it controls: `Turn on`, `Switch on`, `Open`, `Activate`. Then
`Nothing happened`, or `It reacted` (`It is on`…). The line then shows **responds**.

## Related pages { #related }

* [Creating a device](create.md)
* [Editing a device](edit.md)
* [Virtual remote](../../dashboard/virtual-remote.md): its **Prog** button also pairs
* [Groups](../groups/edit.md#link): pairing a device with a group
