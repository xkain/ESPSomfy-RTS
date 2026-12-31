---
fr_source: 9eaea0e2bbe7
---

# Travel time and slats

To show an **accurate position**, ESPSomfy-RTS needs to know the **duration of a full travel**.
We **time it together**: you start it, you click when the device reaches its end stop.

These measurements are steps of the [setup](create.md), where the wizard chains them. They can
then be redone one by one from the [Settings](edit.md#setup) tab of the device's page. The travel
times then have [their own window](#window), with one tab per setting.

!!! tip "Stand where you can see"

    *Stand where you can see the device clearly from start to finish.*

## Travel time { #travel-time }

The step measures the rise and the descent, or the opening and the closing, the retraction and
the extension, depending on the type. Two boxes at the top show both times as they come.

1. `Start`.

    ![Travel time: the introduction](v3/img/calibration-course-1){ .on-glb }

2. The device must be **fully closed**: `Down first` brings it there. `Start`, then
    `The device is open` **as soon as it reaches its end stop**.

    ![Travel time: timing the rise](v3/img/calibration-course-2){ .on-glb }

3. The time is shown, adjustable by ± 0.1 s if the click was too early or too late. `Redo`, or
    `Measure: descent`.

    ![Travel time: the rise measured](v3/img/calibration-course-3){ .on-glb }

4. The same in the other direction, then `Next`.

    ![Travel time: both directions measured](v3/img/calibration-course-4){ .on-glb }

While timing, `Cancel the measurement` stops the device, and `I know the times: enter them`
switches to typing them in. A duration under 0.5 s or over 180 s is refused: *Too short for a
real movement -- measurement ignored, try again.*

If you **already know the times**, `I already know the times`, from the introduction, opens the
entry: from **0.5 to 180 seconds** per direction. Under the two times, two fine settings are set
with `Yes` / `No`: **Slat packing** (Shutter type) and **Variable speed** (Shutter, Roller shade,
Awning, Blind). On `Yes`, their fields appear; they are described below. `Confirm` saves.

![Travel time: entering the times, with slat packing and variable speed](v3/img/calibration-course-5){ .on-glb }

When the wizard is run again on a device already set up, the step shows the saved times, with
`Edit the times`, `Measure again` and, if the type allows it, `Fine tuning: variable speed`.

### From the device's page { #window }

Once the device is in service, there are two ways to go back to its times:

* **correct them by hand**: they are all in the [Travel time](edit.md#travel-time) tile of the
  **Settings** tab;
* **measure them**: `Measure again`, in that tile, or the **Travel time** line of the setup open
  the window below.

![Travel time window, Travel time tab](v3/img/calibration-fenetre-course){ .on-glb }

| Tab | For which types | What it sets |
|---|---|---|
| **Travel time** | all | the duration of a full travel, in each direction |
| **Packing** | Shutter | [slat packing](#slat-packing), up and down |
| **Variable speed** | Shutter, Roller shade, Awning, Blind | [the halfway point](#variable-speed), in each direction |

Each tab has its two fields and its `Measure` button, or `Measure again` if there is already a
value. The measurement runs as in the wizard, for this setting only, then fills in the fields of
the tab. **Nothing is saved before** `Save`, which covers all three tabs at once; closing the
window before that asks for confirmation. While timing, the tabs are greyed out.

The banner recalls the **saved** times of the open tab, *not set* if there are none, or *to do* if
the device has never been measured. In that last case, start with the travel times: the other two
tabs rely on them.

Measuring slat packing redoes the full travel: the travel times are updated along with it.

### Slat packing { #slat-packing }

For a device of the **Shutter** type, after the measurement, the wizard asks: **Do the slats pack
together at the end of closing?**

On many devices, at the end of the descent, the motor keeps going for a few seconds once the
bottom has landed: **the slats pack together** and the gaps between them close. At the start of
the rise, it is the other way round: **the slats spread apart** first, then the bottom lifts off.
*Measuring it lets the device stop at the
right height when you ask for a position.* If the slats stay apart once at the bottom, there is
nothing to measure.

![Slat packing: the question](v3/img/calibration-tassement-1){ .on-glb }

* `No, finish`: no slat packing is saved.
* `Yes, measure it`: each direction is redone, **in two steps**.
    * For the **rise**: a first click, `The bottom lifts off`, **when the slats have finished
      spreading apart**, then a second one when it reaches its end stop.
    * For the **descent**: a first click, `The bottom lands`, **when the slats start packing
      together**, then a second one, `The motor has stopped`.
    * `No slat packing in this direction` if the motor stops at the same time as the device
      lands.

    ![Slat packing: the rise, first mark set](v3/img/calibration-tassement-2){ .on-glb }

* `Confirm the times` ends the measurement. The line on the device's page then shows *packing
  1.3 s* next to the time concerned.

To take it up again later, open the **Packing** tab of the [Travel time window](#window). `Remove
the slat packing` empties both fields there, and `Save` removes it: the **Slots** button goes away
with it.

![Travel time window, Packing tab](v3/img/calibration-fenetre-tassement){ .on-glb }

### The slots { #slots }

The **slots** are the small holes between the slats: the device is down, but still lets a little
air and light through. Once slat packing is measured **both up and down**, the controller knows
how to stop there, and tells two positions apart at the bottom of travel:

| Position | The device | State shown |
|---|---|---|
| **99 %** | the bottom has landed, the slats are apart | *Slots open* |
| **100 %** | the slats are packed together, nothing gets through | *Closed* |

There is nothing to turn on: the **Slots** button appears by itself.

| Where | What it does |
|---|---|
| [Control window](../../dashboard/control-window.md#controls) and [banner of the device's page](edit.md#banner) | opens the slots, whether the device is closed or open; if the slots are already open, closes fully |
| [Schedules](../schedules/create.md#position) | opens the slots at the chosen time |
| [Scenes](../scenes/edit.md#devices) | sets the slots as the device's target |

The slots are also available over [MQTT](../../home-automation/mqtt/topics.md).

Slots are only for the **Shutter** type, without tilt. If either slat packing time is missing or
goes back to 0, the button disappears.

!!! tip "The slots open too much or not enough"

    RTS radio sends nothing back: the controller stops the motor at the measured time. Correct
    **Slat packing up** and **Slat packing down** in the [Travel time](edit.md#travel-time) tile
    of the device's page, or measure again.

### Variable speed { #variable-speed }

An apron, a fabric or the lift tapes of a slatted blind wind onto a tube and do not move at a
constant speed: the motor turns at a fixed speed, but **the bigger the roll, the faster the device
moves**. It therefore goes down fast at first and slows down as it nears the bottom; on the way up, it starts slowly and speeds up. With a
speed assumed constant, a 50 % target stops it too low.

For a **Shutter**, a **Roller shade**, an **Awning** or a **Blind**, the wizard asks one
last, **optional** question: **Fine tuning: does its speed change along the way?**

![Variable speed: the question](v3/img/calibration-vitesse-1){ .on-glb }

* `No, finish`: the speed stays assumed constant.
* `Yes, measure it`: the **halfway point** is timed in each direction.
    * Start from an end stop (**closed** for the rise, **open** for the descent), `Start`, then
      `Halfway` when the device has covered **half of its travel**. It then carries on to the end
      stop.
    * Adjust the mark by ± 0.1 s if needed, `Halfway point: descent`, then `Confirm the times`.

    ![Variable speed: the rise timed up to halfway](v3/img/calibration-vitesse-2){ .on-glb }

A single measurement per direction is enough: ESPSomfy-RTS works out the full curve from it, and
the displayed position follows the device's real pace over the whole travel.

The setting can be taken up again **at any time** in the **Variable speed** tab of the [Travel time
window](#window): measure again, correct **Halfway up** and **Halfway down**, in seconds from the
motor starting at the end stop, or `Go back to a constant speed`, which empties both fields.
`Save` applies it. As long as a halfway point is set, the line on the device's page shows *variable
speed*.

![Travel time window, Variable speed tab](v3/img/calibration-fenetre-vitesse){ .on-glb }

!!! note "Halfway point and slat packing"

    On a shutter that has slat packing, timing the rise always starts when the motor starts: the
    spreading time is included in the measurement, and ESPSomfy-RTS takes it out itself. The
    halfway point must fall **after** that time and **before** the end stop, otherwise: *The
    halfway point must fall during the movement: after the slats have spread apart and before
    reaching the end stop.*

## Slat tilt { #slat-tilt }

For a **blind** that tilts its slats, the **Slat tilt** step measures the time they take to turn
completely, in each direction: **Slats opening** and **Slats closing**. An 80-bit motor can also tilt
them [by steps](#tilt-steps), without measuring any time.

![Slat tilt: measuring the opening](v3/img/calibration-lames-1){ .on-glb }

1. The slats must be **fully closed**: `Close the slats first` brings them there. `Start`, then
   `Stop` **as soon as the slats are flat**.
2. Then the other way: `Flatten the slats first`, `Start`, and `Stop` **as soon as the slats are
   fully closed**.

For a blind with a **single (integrated) motor**, the motor turns the slats **before** moving the
device: click **as soon as the slats stop moving and the device starts to travel**.
`I already know the times` lets you type them in.

A **tilt-only** blind has no travel: only this measurement is made.

### By steps { #tilt-steps }

Some motors can turn the slats **in small steps**, as with the scroll wheel of a remote. ESPSomfy-RTS
then sends them a number of steps, and the motor stops by itself: this is more precise than a time,
especially for a small tilt.

For an **80-bit** blind, `RTS` protocol, with a **single (integrated) motor**, the step therefore
starts with a trial:

1. Stop the device halfway, then press `▲ 6 steps` and `▼ 6 steps` while watching the slats.
2. **Did the slats tilt a little, then stop by themselves?** If nothing moves, press `▲ 6 steps` once
   or twice more before you answer: after a move down, the first steps may do nothing.
    * `No`: the step measures a time, as above.
    * `Yes`: it counts the steps with you.

First set the slats fully flat, then count, one press of `One step` at a time:

| Counter | What you do | When to stop |
|---|---|---|
| **Close** | `▼ One step` | all the slats are closed, including the bottom ones |
| **Reopen** | `▲ One step` | the slats are flat again. One step more than for closing is normal |
| **No effect** | lower the device for two or three seconds, stop it, then `▲ One step` | the slats start to tilt. The step that moves them is not counted |

`One press too many: remove 1` corrects the counter, without sending anything to the motor. `Confirm`
saves, `Correct the numbers` lets you edit them by hand. If you already have them, `I already know the
numbers of steps` skips the count.

The numbers are also in the [Slat tilt](edit.md#slat-tilt) tile of the device page, where you can
switch from one method to the other.

!!! note "What changes with steps"

    * The tilt goes to the nearest step. With 13 steps, one step is about 8 %.
    * After a full opening or closing, the tilt waits until the motor is at rest, up to about
      15 seconds on a slow blind.
    * To close or open the slats completely, ESPSomfy-RTS sends a few more steps, to bring them
      against their stop. Halfway up, the device may then move a little.

#### Refine the ratio between closing and opening { #tilt-steps-ratio }

Optional. A step up often turns the slats a little less than a step down, and the count only gives
whole steps: a motor that needs 13.9 steps to reopen shows 14. To find the decimal, let the
difference add up over several back-and-forth turns of the slats.

1. Stop the device halfway. Open the [virtual remote](../../dashboard/virtual-remote.md#advanced),
   **Advanced** tab, **Step by step** section.
2. With a **Number of steps** of 1, set the slats **fully flat** with `Step up`, without going
   further. Then set the **Number of steps** to 10.
3. Five times in a row: `Step down`, then `Step up`. Wait for the slats to stop before each press,
   otherwise the motor is interrupted. The slats must **never close completely**: if they do, start
   again with fewer steps.
4. The slats are now slightly closed. Set the **Number of steps** back to 1 and count the `Step up`
   presses needed to make them flat again.
5. In the [Slat tilt](edit.md#slat-tilt) tile, correct **To reopen them**:

    **To reopen them** = **To close the slats** × (steps down + steps counted) ÷ steps down

Example: 13 steps to close the slats, 5 × 10 = 50 steps down and 3 steps counted at the end give
13 × 53 ÷ 50 = 13.8.

### Delay before tilting { #tilt-delay }

On some integrated motors, the motor runs for a moment before it drives the slats. ESPSomfy-RTS
works out the tilt from a timer: without this setting, that time counts as tilting, and a small
tilt stops before the slats have really moved. With slats that turn in 1.3 s, a 25 % tilt runs
the motor for 0.3 s: on a motor that takes 0.5 s to drive the slats, nothing moves.

For a blind with a **single (integrated) motor**, the wizard asks after measuring **Slats
closing**: **Does the motor run for a moment before it drives the slats?** `Yes` shows the
**Delay before tilting (s)** field, `Confirm` saves. The same choice is in the
`I already know the times` entry, and the field in the [Slat tilt](edit.md#slat-tilt) tile of the
device page. It is not used when the slats tilt [by steps](#tilt-steps).

![Slat tilt: the delay before tilting](v3/img/calibration-pivotement-1){ .on-glb }

The delay is **included** in the slat times, like slat packing in the travel times: the
measurement timer starts when the motor starts, and ESPSomfy-RTS takes the delay off by itself. It
applies at the start of every slat turn, including before or after a movement; during that time,
the displayed tilt does not change. 0 by default, 5 s at most, and at least half a second shorter
than the slat times.

To set it, start with closed slats and ask for a small tilt, 10 or 20 %. If the slats do not
move, raise the delay in 0.1 s steps until they just start to turn.

## Slats / travel order { #slats-travel-order }

On a blind with a **single (integrated) motor**, the wizard needs to know **what moves first**:
*Some integrated tilt motors tilt the slats before moving the device, others do the opposite
depending on direction.*

![Slats / travel order: the question](v3/img/calibration-ordre-1){ .on-glb }

1. *Press **Up** and watch what moves **first**.* `■ Stop` stops it.
2. **What moved first?** `The slats tilted`, or `The device moved`.
3. *Same in the other direction.*

The line then shows **slats first** or **travel first**, for each direction. Reopened from the
device's page, the step shows two switches, **Tilt before opening** and **Tilt before closing**,
with `Test again` and `Save`.

## Related pages { #related }

* [Creating a device](create.md)
* [Editing a device](edit.md)
* [The favorite position](options.md#favorite-position): measuring it needs the travel times
