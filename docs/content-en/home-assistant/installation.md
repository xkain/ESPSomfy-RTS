---
fr_source: 89e9390d453d
---

# Installation and connection

This page explains how to install **ESPSomfy-RTS Enhanced**, add a controller to it, give it the
controller's PIN code or password, and change these settings later.

## 1. Install the integration { #install }

### From the Marketplace (formerly HACS) { #marketplace }

1. Open the **Marketplace** (Home Assistant 2026.11 or later), or **HACS** on an earlier version.
2. Search for **ESPSomfy-RTS Enhanced**.
3. Click `Download`, then restart Home Assistant.

### By hand { #manual }

Copy the `custom_components/espsomfy_rts_enhanced/` folder from the integration's repository into
the `custom_components/` folder of your Home Assistant configuration, then restart Home Assistant.

!!! note "A manual installation does not update itself"

    The Marketplace tells you when a new version of the integration comes out. A manual copy, on
    the other hand, has to be redone at each version.

## 2. Add a controller { #add }

### Automatic discovery { #discovery }

Once the integration is installed, Home Assistant finds by itself the ESPSomfy-RTS controllers on
the local network, which announce themselves over mDNS (zeroconf). They show as **discovered** in
**Settings** › **Devices & services**.

Click `Add`: the **ESPSomfy-RTS Discovered** window asks *"Do you want to add {model} with server
ID {server_id} to Home Assistant?"*, where **{model}** and **{server_id}** are replaced by the
controller's model and identifier. Confirm: the controller is added under its name.

![Controller discovered in Settings › Devices & services](home-assistant/img/ha-decouverte){ .on-glb }

If the controller's security is turned on, Home Assistant then asks you for its PIN code or
password, see [PIN or password](#security).

!!! tip "Changing address"

    A controller already set up that reappears under another IP address is updated by itself:
    Home Assistant keeps the new address and reloads the integration.

### Manual addition { #manual-add }

If the controller is not discovered, for example because it is on another subnet:

1. **Settings** › **Devices & services** › `Add integration`.
2. Search for **ESPSomfy-RTS Enhanced**.
3. Fill in the **Configure ESPSomfy-RTS** window (*"Provide the security options configured for
    your device"*):

| Field | What to enter |
| :--- | :--- |
| **Host address for the ESPSomfy-RTS device** | the controller's IP address, or its hostname. Required |
| **Username** | only if the controller is protected by a password |
| **Password** | only if the controller is protected by a password |
| **PIN Code** | only if the controller is protected by a PIN code |

Leave empty the fields the controller's security does not use.

![Configure ESPSomfy-RTS window](home-assistant/img/ha-ajout-manuel){ .on-glb }

## 3. PIN or password { #security }

The integration uses the PIN code or password set on the controller's **Security** page. It keeps
them in Home Assistant and uses them to get an access key.

### When Home Assistant asks for them again { #reauth }

Home Assistant opens a **re-authentication** in **Settings** › **Devices & services** when:

* the controller requires authentication and no credentials are saved, typically after an
    automatic discovery, or after turning security on on the controller;
* the controller refuses the saved credentials when the integration starts;
* the controller repeatedly refuses the connection, for example after a PIN code change.

The **ESPSomfy-RTS authentication** window explains: *"This device requires authentication. Enter
the PIN or password set in ESPSomfy-RTS so that Home Assistant can connect to it."* Once
confirmed, it closes on **Re-authentication was successful** and the integration reloads. If the
connection comes back on its own in the meantime, the request disappears by itself.

### Fields suited to the controller { #fields }

For re-authentication and reconfiguration, the integration first asks the controller which kind
of security it applies, and only shows the useful fields:

| Controller security | Fields shown |
| :--- | :--- |
| none | **Host address for the ESPSomfy-RTS device** alone |
| PIN code | the address and **PIN Code**, required |
| password | the address, **Username** and **Password**, required |
| unknown (controller unreachable) | the address and the three fields, all optional |

### Error messages { #errors }

| Message | Cause |
| :--- | :--- |
| **Invalid hostname or IP address** | the address entered is neither a valid IP address nor a valid hostname |
| **Device not found** | no ESPSomfy-RTS controller answers at this address (off, unreachable), or it asks for credentials that were not given |
| **Failed to connect** | the connection to the controller was interrupted during the check |
| **Invalid PIN code** | the PIN code does not match the controller's |
| **Invalid username or password** | the username or the password do not match |
| **The device refused the login** | the controller refused the credentials without saying whether it expected a PIN code or a password |
| **Invalid login credentials** | the controller answered the login with an error |
| **Too many attempts. Try again in N seconds.** | the controller locked itself after several failed attempts; wait for the time shown |
| **Unexpected error** | unforeseen error, detailed in the Home Assistant log |
| **This address answers for another ESPSomfy-RTS device** | during reconfiguration or re-authentication, the address entered leads to another controller than the one of this entry |

!!! warning "Every attempt counts"

    The controller locks itself after a few refused credentials. Check the PIN code or the
    password on the controller's **Security** page before trying again.

!!! note "Security for configuration only"

    If the controller only protects its configuration and no credentials are saved, the devices'
    state and commands work, but backup, restart, firmware update and the signal strength of
    linked remotes stay unavailable. Enter the PIN code or the password through a
    [reconfiguration](#reconfigure).

## 4. Reconfigure { #reconfigure }

To change the controller's address or its credentials: **Settings** › **Devices & services** ›
**ESPSomfy-RTS Enhanced**, the controller's ⋮ menu › `Reconfigure`. The
`Change the address or PIN` button of the [panel](panel.md#device-tab)'s **Device** tab leads to
this page of the integration.

The **Reconfigure ESPSomfy-RTS** window (*"Change the address of the device or the credentials set
in ESPSomfy-RTS."*) shows the [fields suited](#fields) to the controller's security. It closes on
**Reconfiguration was successful** and the integration reloads.

## 5. Options { #options }

The controller's `Configure` button opens the **ESPSomfy-RTS** window, which reminds you that
*"Equipment, groups, scenes, schedules and backups are edited in the ESPSomfy RTS panel. It opens
from the button at the top of the integration page, next to “Add hub”, or from the sidebar if you
have added its entry."* It carries a single setting:

| Setting | Effect |
| :--- | :--- |
| **Developer channel** | *"Firmware updates can also list the latest development build, published at each change. Meant for testing: such a build can be unstable."* |

Saving reloads the integration. The same setting exists in the [panel](panel.md#device-tab)'s
**Device** tab.

## 6. Coming from the original integration { #migration }

If the controller is already in Home Assistant through rstrouse's original integration
(`ESPSomfy-RTS-HA`, domain `espsomfy_rts`), install **ESPSomfy-RTS Enhanced** without removing the
old one: when the controller is added, discovered or entered by hand, the **This board is already
set up** window offers two choices.

| Choice | Effect |
| :--- | :--- |
| `Take over its entities…` | the controller's entities move to ESPSomfy-RTS Enhanced with their displayed name, their history and their area: your dashboards keep working |
| `Add it separately…` | new entities are created; the original integration is left alone |

The takeover happens in three stages:

1. **First disable the original integration**: Home Assistant does not move an entity that is in
    use. In **Settings** › **Devices & services** › **ESPSomfy RTS**, the controller's ⋮ menu ›
    `Disable`, then come back to confirm. Disabling deletes nothing.
2. **Taking over &lt;name&gt;**: the window details what will change, before any change: the
    number of entities taken over, the automations and scripts to fix, and the entities with no
    equivalent, which the **Also remove the entities with no equivalent** box deletes (otherwise
    they stay, unavailable, in the original integration). Tick **I approve the takeover** and
    confirm.
3. **Finish taking over &lt;name&gt;**, in **Settings** › **Repairs**, lists what remains to be
    done: fix the automations, delete the original entry that has become empty, uninstall the
    original integration. The message disappears once all this is done.

!!! important "The domain changes"

    The actions are now called `espsomfy_rts_enhanced.<action>` instead of
    `espsomfy_rts.<action>`, with the same action name. The takeover does not change your
    automations: it lists them, fixing them is up to you. Device actions have to be chosen
    again.

!!! warning "Original firmware"

    A controller on firmware older than v2.5.0 cannot move to the current versions through an
    online update. A **&lt;name&gt; runs the original firmware** repair says so: confirming it
    saves a backup in Home Assistant and gives the link to download it, before the complete
    installation over USB, which erases the controller's memory.
