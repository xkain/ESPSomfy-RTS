---
fr_source: 1fbf2bb780b8
---

# Controller security

The **Controller › Security** page protects access to your controller with a PIN code or a
password, against any tampering with your devices or the configuration. It fits in two tiles:
the **protection mode**, then its **scope**.

![Security](v3/img/securite-page){ .on-glb }

## The banner { #banner }

The banner, on the left on a computer and at the top of the page on a tablet and a phone, says in
one line what is saved on the controller, for example *Protected: PIN code · Whole interface*, or
*No protection: anyone on the local network can do anything*. It also carries the following
lines, shown directly on a computer, tucked behind the **Details** button on a tablet and in the
banner's ⋮ menu on a phone:

| Line | What it says |
|---|---|
| **Mode** | `Disabled`, `PIN code` or `Password` |
| **Scope** | *Whole interface* or *Configuration only*; a dash when protection is disabled |
| **Dashboard** | *Open* or *Protected*: does driving the devices ask for the code? |

The padlock turns green when a protection is saved. The banner always shows the **saved** state,
never what is being typed: choosing `PIN code` without saving changes neither the padlock nor the
line.

## Protection mode { #mode }

Three choices, each with its description below the selector:

| Mode | What is asked for |
|---|---|
| `Disabled` | nothing: anyone on your local network can drive the devices and change the configuration. The description shows as a warning |
| `PIN code` | a **4-digit** code, typed box by box. Quick, including from a phone |
| `Password` | a **Username** and a **Password**, typed twice (**Confirm password**), 32 characters at most each. Sturdier. For access from outside your home, see [Control from outside my home](../../faq/remote-access.md) |

![Protection mode, PIN code](v3/img/securite-mode-pin){ .on-glb }

![Protection mode, Password](v3/img/securite-mode-password){ .on-glb }

If a PIN code or a password is already saved, its fields stay masked and a line reminds you (*A
PIN code is already saved on the controller.*): the secret is never shown nor sent back by the
controller. Leaving these fields as they are keeps the secret in place; filling them in replaces
it. The eye on the right of a password field shows what you type.

Only one secret exists at a time: switching to the PIN code erases the saved password, and
disabling protection erases both. The confirmation window reminds you of it.

At the bottom of the tile, the **Fallback network** line says whether the
[fallback access point](../../help/access-point.md) is *Open* or *Protected*, and leads to the
**Access** tab of the Network page, where its password is set: it is independent of this one.

### Who asks for this code { #who-asks }

When protection is on, a note in the tile reminds you: *The same PIN code or password will be
asked of Home Assistant and of any other software that drives the controller, as well as by the
rescue firmware.* In detail:

| Access | Protected |
|---|---|
| The web interface | yes |
| The controller's HTTP API, used by the [Home Assistant integration](../../home-assistant/index.md) and any script or other home automation software | yes: you must first log in with the code or the password |
| The real-time connection (WebSocket), which carries the devices' state | yes |
| The [rescue firmware](system/rescue-firmware.md) | yes, except after the three power cuts |
| Commands received over [MQTT](../home-automation/mqtt/index.md) | **no**: only your MQTT broker's credentials protect them |

## Scope { #scope }

**Secure configuration only**: `Yes` / `No`.

| Answer | Effect |
|---|---|
| `No` | the whole interface asks for the code, dashboard included |
| `Yes` | the dashboard, driving devices and groups, and the real-time connection stay open; only the settings ask for the code. Handy for letting the whole family drive the devices while protecting the configuration |

As long as the mode is `Disabled`, this tile is grayed out: it has no purpose.

## Saving { #save }

A change brings up the save bar at the bottom of the screen. `Save` opens a confirmation window:

| To | Window |
|---|---|
| `Disabled` | *Turn off security?*: the interface becomes freely accessible on the local network again. `Turn off security` button |
| `PIN code` | *Protect the interface with a PIN?*: write the code down, the *I have written the PIN down somewhere safe.* box must be ticked. `Turn on protection` button |
| `Password` | *Protect the interface with a password?*: same principle, with the username and the password |

If the entry is incomplete, a message explains it before any window:

| Message | Cause |
|---|---|
| *Invalid PIN code* | the code must have exactly 4 digits |
| *No username provided* | password mode requires a username |
| *No password provided* / *Re-enter password* | one of the two fields is empty |
| *Passwords do not match* | type the confirmation again, identically |
| *Invalid username* / *Invalid password* | more than 32 characters |

## Once logged in { #logged-in }

The PIN code or the password is not asked again for each action: once typed, it stays valid for
**this browser tab**, as long as it stays open, including after a page reload. It is asked again
if you close the tab, open a new one, or if your computer's address on the network changes.

## If you forget it { #forgotten }

The [rescue firmware](system/rescue-firmware.md#reset) erases the PIN code or the
password without touching the rest: tick **Security** on its reset screen. Without the code, you
first have to get in through the
[three power cuts](system/rescue-firmware.md#three-power-cuts): this physical gesture guarantees
that you are in front of the controller.
