---
fr_source: cac188313a75
---

# Rescue firmware

The rescue firmware is a second program, stored separately in the controller. It drives no
device, but it can **install a firmware** and **reset settings**, and it stays available even
when the main firmware is damaged, erased or unable to start.

---

![rescue firmware](v3/img/firmware-de-secours-1){ .on-glb }

## Why it exists { #why }

It takes over from the power-cut reset introduced in v2.5.0, and goes further on three points.

**More room for the firmware.** A classic online update (OTA) reserves two slots of the same
size: the firmware runs in one while the next one is written into the other. On a 4 MB flash
memory, each had only 1,792 KB, and one of the two stayed empty most of the time. Here, the main
firmware has only one slot, and it is the rescue firmware, much smaller, that writes it. The main
firmware thus has 2,368 KB, that is 576 KB more (a third), without giving up online updates.

**An update that never leaves the controller with nothing.** The main firmware never writes
itself. Each update goes through the rescue firmware: the controller restarts on it, receives the
image, writes it, then restarts on the new firmware. Your configuration (network, security,
devices, schedules) is not touched. If something goes wrong (upload cut off, image refused, new
firmware crashing at startup), the controller comes back on the rescue firmware instead of
staying unusable.

**Troubleshooting that does not depend on the broken firmware.** The old reset lived in the main
firmware: if it no longer started, the reset went with it. The rescue firmware is stored
separately. Wrong Wi-Fi, forgotten PIN code, a setting that blocks the interface: it erases
exactly what is needed, even when the main firmware no longer starts. The main firmware is
lighter by about 16 KB as a result.

It is different from the usual **fallback access point**, the one that opens when the controller
has no Wi-Fi or has lost it: see [the comparison below](#access-point).

## 1. When the controller goes there { #when }

| Case | What happens |
| :--- | :--- |
| **Update** (online or by file) | the interface switches the controller to the rescue firmware, sends the image, then brings it back on the new firmware; you have nothing to do |
| **Button** `Restart on the rescue firmware` | **Controller › System** page, **Updates** tab, **Manual installation** tile; its page then opens on its own |
| **Three power cuts** | for a controller whose interface no longer responds; see [the next section](#three-power-cuts) |
| **New firmware that crashes** | if it crashes, or loses power, before having run for 60 seconds, the controller goes back to the rescue firmware on its own |
| **Unreadable storage** | if the file system no longer mounts, even after formatting, the controller switches to it on its own |

## 2. Three power cuts { #three-power-cuts }

Unplug and plug the controller back in **three times in a row**, each cut within the 5 seconds
following the previous startup. It is a physical gesture, not a button to hold.

<figure>
  <iframe src="../../img/trois-coupures/index.html" title="Sequence of the three power cuts" loading="lazy"
    style="width:340px; max-width:100%; aspect-ratio:2/3; border:0;"></iframe>
  <figcaption>The three cuts must follow each other quickly, each within the 5-second window
  after the previous restart. Sped-up animation: the red glow is the board's power light, the
  blue glow the status LED described below.</figcaption>
</figure>

| Startup | LED |
| :--- | :--- |
| 1st and 2nd | **steady on** for the 5 seconds |
| 3rd | **fast blinking** for 1.5 seconds: that's it, the controller restarts on the rescue firmware |

The counter starts again from zero as soon as the controller stays powered for more than
5 seconds. Afterwards, on a generic board, the LED stays off while the controller is on the rescue
firmware: its pin is a setting, which the rescue firmware does not take over so as not to risk
interfering with Ethernet.

On a generic board, set its pin and polarity in [Status LED](status-led.md) to see the same
signal.

!!! note "Without a rescue firmware"

    If it is missing or damaged, the three cuts lead nowhere: the controller starts normally. The
    **Firmware space** tile says so and offers to reinstall it, see
    [Version and update](#update).

## 3. How to connect to it { #connect }

The rescue firmware takes over the controller's configuration: same Wi-Fi or Ethernet network,
same address, same name (for example `http://espsomfyrts.local`), same PIN code or password. If
several access points or repeaters share the name of your network, it joins the one it receives
best.

After the **three cuts**, it **also** opens an **open** Wi-Fi network, named
**`ESPSomfy-RESCUE`**, at the address `192.168.4.1`. A captive portal usually offers to open the
page on your phone.

If the controller has **no network** and you got there through the button, it opens **its usual
access point** again, with the same name and the same password; the controller answers at
`192.168.4.1`.

!!! tip "Automatic return"

    With no activity for **10 minutes**, the controller goes back to its main firmware on its
    own, if it is intact. An accidental entry therefore does not leave it out of service. After
    the three cuts, the delay does not run as long as a phone stays connected to the
    **`ESPSomfy-RESCUE`** network.

## 4. The page { #page }

The page opens on a question, **What do you want to do?**, and the header reminds you of the
rescue firmware's version, the controller's name and its address.

| Item | Role |
| :--- | :--- |
| **Installed firmware** | the version of the main firmware, or **No valid firmware** |
| `Install a firmware` | opens the installation screen, see [the next section](#install) |
| `Reset` | opens the reset screen, see [Reset](#reset) |
| `Back to firmware` | leaves the rescue firmware without changing anything; grayed out if there is no valid firmware |

## 5. Installing a firmware { #install }

![Rescue firmware, Install a firmware screen](v3/img/firmware-de-secours-installer){ .on-glb }

| Item | Role |
| :--- | :--- |
| **The file that matches your device** | the name of the file to choose, the part specific to your board in color, as in [Recognizing the right file](updates.md#manual) |
| **PIN code** or **password** | only present if security is on; asked even after the three cuts: only the Reset screen does without it then |
| Drop area | click, or drag the `.bin` file onto it |
| `Install` | sends the file; the controller restarts and the page reloads the usual interface |

The controller refuses a file built for another chip, for another partition table, or damaged. In
that case, the firmware already in place is not necessarily kept: install the right file.

!!! warning "No `_rescue_` file on this page"

    This page expects the **main firmware** (`_ota_`). A `_rescue_` file is only recognized once
    written in place of the firmware: it is refused, and the controller stays on the rescue
    firmware until the right file is sent. To replace the rescue firmware, go through the
    interface, see [Version and update](#update).

## 6. Reset { #reset }

![Rescue firmware, Reset screen](v3/img/firmware-de-secours-reinitialiser){ .on-glb }

Tick what must be erased, then `Reset and restart`: the button turns red and becomes
`Confirm erasing`. **Nothing is erased before this second click.** The controller then goes back
to its main firmware.

After **Network** or **Erase everything**, the controller restarts without a network: the page
gives the open Wi-Fi to join (the controller's name, or `ESPSomfyRTS` when **Erase everything**
or **System settings** is ticked, since the name is erased) and the address
`http://192.168.4.1`. After the three cuts, it invites you to join your usual network.

| Box | What is erased |
| :--- | :--- |
| **Network** | Wi-Fi, IP address, Ethernet, and the password of the [access point](../../../help/access-point.md), which becomes open again |
| **Security** | PIN code, username and password |
| **Radio** | module, pins, frequency, power |
| **System settings** | MQTT, time, controller name and all preferences, including those of the [status LED](status-led.md) |
| **Devices, groups and rooms** | with the schedules, repeaters and listened remotes |
| **Downloaded languages and remote models** | downloaded languages and remote models; the original language and the built-in models stay. Also erases storage that has become unreadable |
| **Erase everything** | back to the factory state, rolling codes included: your motors will need to be paired again |

!!! important "Without a code: after the three cuts only"

    If security is on, the rescue firmware asks for the PIN code or the password, like the
    **System** page. It only does without it after the **three cuts**, from the
    **`ESPSomfy-RESCUE`** network: this is how a forgotten code is reset, and the physical
    gesture guarantees that you are in front of the controller.

!!! tip "Before erasing"

    If the controller still works, make a [backup](index.md#backup): devices, groups and
    schedules only come back with it.

## 7. Version and update { #update }

The rescue firmware has its own version, **v1.0** for the first one. The **Firmware space** tile
(**System status** tab) shows it with the room it takes; its page reminds you of it in its
header.

It is not in the main firmware's file: it is updated separately.

* **Automatically**, after an [online update](updates.md#online): if the installed version brings
    another rescue firmware, the interface sends it at the end ("Updating the rescue
    firmware…"). If that fails, the success message says so and the old one stays in place: it
    still works.
* **By hand**, with `Install from a file`: choose the release's
    `ESPSomfyRTS_vX.X.X_rescue_<board>.bin` file. The interface recognizes it and asks for
    confirmation. The main firmware is not touched; the controller then restarts.
* **If it is missing or damaged**, the **Firmware space** tile shows **Missing or invalid** and a
    `Reinstall` button, which sends it from the published versions.

## 8. When USB is needed { #usb }

The rescue firmware is self-sufficient, except in two cases:

* **Moving from v2.x to v3**: the memory layout changes, see [the migration](../../migration.md);
* **Rescue firmware missing or damaged, and main firmware that no longer starts**. As long as the
  main firmware works, the `Reinstall` button is enough, see [Version and update](#update).

In both cases, use the [web installer](../../../tools/web-installer.md).

## 9. If you came from v2 { #v2 }

The rescue firmware replaces the [Factory Reset](../../../v2/maintenance/factory-reset.md) of
v2.x, which erased **without showing or choosing anything**.

| | v2.x: Factory Reset | v3.x: rescue firmware |
| :--- | :--- | :--- |
| **The gesture** | 3 or 6 power cuts | **3 power cuts** |
| **After the cuts** | erases the network and security, **without asking** | opens a page where **you choose** what to erase |
| **Back to factory state** | 6 cuts: complete erasing **blind** | the **Erase everything** box, deliberate and confirmed |
| **To leave everything intact** | impossible once started | `Back to firmware` changes nothing |
| **Reinstalling the firmware** | over USB | from the same page |

## 10. Difference from the fallback access point { #access-point }

See also the [Fallback access point](../../../help/access-point.md) page.

| | Fallback access point | Rescue firmware |
| :--- | :--- | :--- |
| **Network name** | your controller's hostname (`ESPSomfyRTS` by default) | `ESPSomfy-RESCUE` after the three cuts |
| **Password** | the one you set | none |
| **Triggers when** | the controller cannot join the configured Wi-Fi or Ethernet | three power cuts, the interface button, or a failing main firmware |
| **What runs** | the complete, normal interface | a separate page, without radio or MQTT |
| **What it is for** | reconfiguring the network | installing a firmware, resetting settings |

## Next step { #next }

* [Firmware updates](updates.md)
* [Back up and restore](index.md#backup)
* [Web installer](../../../tools/web-installer.md)
