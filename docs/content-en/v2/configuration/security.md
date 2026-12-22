---
fr_source: 7151f3f5b119
---

# Security

This page covers the **Security** sub-tab of the **System** tab. It protects access to the
interface so that nobody operates your devices or changes your configuration without your consent.

---
<img class="on-glb" width="100%" src="../img/securite-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/securite-sombre.webp#only-dark" />

## 1. Security type { #security-type }

A single list, three choices. As long as **None** is selected, the rest of the page stays hidden.

| Choice | What is asked |
| --- | --- |
| **None** | Nothing. The interface is open to anyone on your local network. This is the factory setting. |
| **Pin Code** | Four characters, entered in four separate boxes. |
| **Password** | A username and a password, 32 characters at most each. The password must be entered twice; the eye icon lets you check what you type. |

!!! note "Note"

    The PIN code is exactly **4 characters**, no more, no less. On a phone, the interface shows a
    numeric keypad; on a computer, it also accepts letters and symbols. This is inherited from
    rstrouse's firmware, which already accepted them: **it is not advisable**. Choose four digits,
    which you can type again from any device, and which v3 requires.

    It is not a strong secret; it is there to prevent an accidental operation, not to withstand
    an attack.

## 2. Secure configuration only { #secure-config-only }

This switch only appears once a security type is chosen. It decides **the scope** of the
protection, and it is the most important setting on this page.

| State | What stays open | What requires authentication |
| --- | --- | --- |
| **On** | Seeing the list of devices, rooms and groups, and sending them commands (up, down, My, position, tilt). | All the settings: system, network, MQTT, radio, GPIO, and creating, changing or deleting a device, a room or a group. |
| **Off** | Nothing, apart from the login page itself. | Everything, including simply reading the state of your devices. |

!!! important "Important"

    **If you use Home Assistant, enter the PIN code or the password in the integration.** It asks
    for them at installation, and asks you to sign in again by itself if the key stops being valid.
    Without them, it gets a `401` error on each of its requests and its real-time connection is
    refused over and over: the controller keeps working, but it disappears from Home Assistant —
    see [Home Assistant](../../home-assistant/index.md).

    This authentication needs integration **v2.6.0 or newer**. Earlier versions could not present a
    key and were cut off as soon as a security was set. Keeping **Secure configuration only** on
    avoids the question: the integration only needs the access this mode leaves open.


## 3. Saving { #saving }

The `SAVE` button at the bottom of the page applies the protection. A confirmation window then
shows.

!!! important "Important"

    Write your code or password down before leaving the page. If you lose it, the way out is the
    **network and security reset**: three power cycles, which turn security off and erase the
    Wi-Fi, but **keep your devices, groups, rooms, radio and MQTT**. The controller then restarts on
    its own `ESPSomfyRTS` network and has to be connected again. Only at the **sixth** cycle is
    everything erased — see [Factory Reset](../maintenance/factory-reset.md).

## 4. What happens when you sign in { #signing-in }

Once the protection is active, the interface asks for the code or password when it opens.

* **As long as you stay in the same tab, you are not asked again.** The session survives page
    reloads. It disappears, however, when the **tab is closed**; opening the interface again then
    asks for authentication once more.
* **After three failed attempts, you have to wait.** The fourth mistake locks the address that
    tried for 15 seconds, and each new failure doubles that delay — 30 seconds, 1 minute,
    2 minutes… up to a ceiling of 15 minutes. The failure counter clears by itself after 15 minutes
    without any attempt; a lock already started runs to its end.
* **The screen tells you where you stand.** Each failure shows the attempt number under the form —
    `Attempt 2/3`. When locked, the **Login** button is disabled and the message becomes *Too many
    attempts. Retry in 15s*, counted down every second, then the button becomes active again by
    itself at the end of the countdown.

!!! note "Note"

    This on-screen feedback comes with **v2.6.1**. In v2.6.0, a failure said nothing about the
    number of attempts left and you discovered the lock by running into it.

!!! note "Note"

    The lock only targets **the address that gets it wrong**. Another device in the house, or Home
    Assistant, keeps its normal access meanwhile.

## What security does not cover { #not-covered }

* **Traffic is not encrypted.** The interface is served over plain HTTP and the MQTT link is in
    clear text on the local network. A PIN code or password controls who can act, it does not make
    the exchanges confidential.
* **The authentication key depends on the client's IP address.** A device whose address changes
    (DHCP lease renewed) has to sign in again. One more reason to set a DHCP reservation — see
    [DHCP and static IP](dhcp-static-ip.md).
* **The Wi-Fi and MQTT passwords are never written into a backup.** After a restore, they have to
    be entered again — see [Backup file anatomy](../maintenance/backup-anatomy.md).

---

## Next step { #next-step }

* [Firmware](firmware.md) — the controller's status, updates, backup and restore.
* [Options](options.md) — hostname, time, language and appearance.
