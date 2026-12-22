---
fr_source: 873fd72ebfbf
---

# Options and favorite position

**Options** is the last step of the setup. It comes at the end of the
[creation wizard](create.md#setup), or on its own from the [Setup](edit.md#setup) tile of the
device's page. The favorite position question also reopens on its own with
`Set the favorite position`, in the ["My" position](edit.md#my) tile of the device's page.

## The last questions { #options }

![Wizard, Options step](v3/img/equipements-assistant-etape-options){ .on-glb }

The last step, **Last questions**, asks for a few settings. If steps were skipped, it reminds you:
*Everything done so far is already saved. Some steps remain: its card will remind you, and you can
resume them from the device list.*

| Question | Answers |
|---|---|
| **Does your motor have a favorite position set (My button)?** | `Yes`, `No`, `I don’t know`: see below. Not for types with no favorite position |
| **Is a sun sensor paired with this motor?** | `Yes`, `No`: *A small sensor fitted near the device, which controls it according to sunshine.* Not for garage doors, gates and switches |
| **What should 100 % show?** | `Closed` or `Open`: *The device position is shown as a percentage, in the direction you choose.* Not for a one-button type |
| **Radio range** | from *1 time* to *20 times*: *Each repeat stretches the transmission, like a button held a little longer: useful for a distant or slow-to-respond motor. On a device with tilting slats, it can turn a full travel into a small step. When unsure, keep “1 time”: you can change it later from its page.* |
| **Blink the status LED on each command?** | `Yes`, `No`. Only if a LED is configured |

The favorite position and the sun sensor need an answer: *An answer is needed to confirm.*
`Finish` saves the options and closes the wizard: *“Roller shade” is ready*, or
*“Roller shade” has been created* if steps remain.

## The favorite position { #favorite-position }

*An intermediate position stored in the motor: pressing My while it is stopped sends the device
there.* With `I don’t know`, the wizard offers to check: with the device stopped, **■ My**;
`It moved to a position` or `It did not move`.

**The motor has one**: ESPSomfy-RTS must learn it. Otherwise, when you press My, the motor does
go to its position, but the controller does not know where it stops: the displayed position goes
wrong.

1. `Learn its position`, then bring the device **fully open** (**▲ Up**): this is the starting
   point of the measurement. `It is fully open`.
2. **■ My**: the device heads for its favorite position. Click `It stopped` **as soon as it
   stops**.
3. The result is shown, adjustable in steps of 1 %, with the calculation: *Click at 4.3 s, minus
   0.3 s of reaction time: 4.0 s out of 11.7 s of useful descent.* `Save this position`.

The motor stops on its own, without sending anything: the click gives the duration of the trip,
hence the position. If the device barely moved, or went all the way to the end of its travel, the
favorite position may be right at the top, or not set: the wizard says so. `Later` postpones the
learning; until then, the displayed position will be wrong after each press of My.

**The motor has none**: *You can create one:*

| Choice | Effect |
|---|---|
| `Set it on the motor` | *It will be stored in the motor: the original remote will be able to use it too.* You pick the position with the slider; `Store on the motor` sends the device there, then a long press of My stores it. The wizard asks whether the motor made a **short back-and-forth**: `Yes`, or `No, try again` |
| `Simulate it` | *ESPSomfy-RTS will bring the device to this position itself when you press My. The original remote will not know it.* |
| `No favorite position` | nothing is saved |

These measurements need the travel times: without them, the wizard offers
`Measure the travel times`. For a blind with a tilt motor, a single motor or in Euro mode, a
second slider sets the slats' **Favorite tilt**, **by eye**: the stopwatch only measures travel.
The button becomes `Save these positions`. For a tilt-only blind, the favorite slat position is
set from its page.

## Related pages { #related }

* [Creating a device](create.md)
* [Editing a device](edit.md)
* [Pairing and direction](pairing.md)
* [Travel time and slats](calibration.md)
