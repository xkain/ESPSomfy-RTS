---
fr_source: e0bb94c5a3a6
---

# MQTT

The **MQTT** page connects the controller to an **MQTT broker**. That is what lets a home
automation system (Home Assistant, Jeedom, Node-RED…) **read the state** of your devices and
**control them**, without going through the web interface. It is optional: without MQTT, the
controller works normally.

For what the controller publishes and listens to once connected, see
[Published topics and commands](topics.md).

![MQTT page](v3/img/mqtt-page){ .on-glb }

## The banner { #banner }

The banner's **MQTT client** switch turns the connection to the broker on or off. The summary
below follows what you type before saving. It is shown directly on a computer and behind
**Details** on a tablet. On a phone, the banner keeps only one line: the ⋮ menu opens this summary
in a panel.

The line under the title says where the link with the broker stands, and the icon takes its
color:

| Line under the title | Icon | What it means |
|---|---|---|
| `Disabled` | gray | client set to `No` |
| `Enabled` | green | client switched to `Yes`, not saved yet: nothing is tried before `Save` |
| `Connected` | green | link established with the broker |
| `Connecting…` | orange | attempt in progress, right after a save or a startup |
| `Disconnected · …` | orange | the last attempt failed; the reason follows the dot |

| Reason shown | Most common cause |
|---|---|
| broker unreachable, or expecting an encrypted connection | wrong address or port, broker off, a name that does not resolve, or the port of a TLS broker (often `8883`): the controller only speaks unencrypted MQTT |
| the broker does not answer | the connection opens, but the broker does not answer in time |
| credentials refused | wrong user name or password |
| access denied by the broker | account recognized, but not allowed by the broker |
| retrying every 10 seconds | link lost while running, or a refusal of another kind |

The controller retries on its own every 10 seconds. The page reads the state again each time it
opens, then every 3 seconds for 30 seconds as long as the link is not established: an address
that does not answer takes a few seconds to fail.

With the client set to `No`, the settings can still be changed and saved, but nothing is sent to
the broker.

## What the screen does not say { #rules }

| Setting | Good to know |
|---|---|
| **Host** | required when the client is set to `Yes`; 64 characters at most |
| **Port** | from `1` to `65535` |
| **Credentials** | 32 characters each; empty for an open broker. The controller never sends back a saved password: the masked field means "unchanged" |
| <span id="topics"></span>**Root topic** | by default `espsomfy-` followed by the controller's identifier (`espsomfy-CF8CF4`). It cannot be empty, contain `+` or `#`, or start with `/` or `$`: a refused value is put back to the old one, selected to be corrected, even with the client set to `No`. Two controllers on the same broker must have two different ones. See [The root topic](topics.md#root-topic) |
| **Client ID** | empty, it is built from the controller's MAC address (`client-…`). Only fill it in if your broker bases its rights on it; two clients must never carry the same one |
| <span id="decouverte"></span>**Discovery topic** | only editable with **Publish discovery** set to `Yes`. The detail of the published records is in [MQTT auto-discovery](topics.md#auto-discovery) |

!!! warning "The link is not encrypted"

    ESPSomfy-RTS only speaks **unencrypted** MQTT: user name and password travel in clear text.
    Use a broker on your local network, never exposed to the Internet, and a dedicated account.
    See [why](topics.md#enable-connection).

## Saving { #save }

`Save` sends all the settings; the controller then closes the connection to the broker and opens
it again with the new ones. The banner goes to `Connecting…`, then to `Connected` or to the reason
for the failure.

## Good to know: how MQTT works { #how-mqtt-works }

!!! info "The idea in a few words"

    MQTT is not a direct conversation between two devices: everything goes through a
    **broker**, a small server installed in your home, for example on the machine that hosts
    Home Assistant.

    - Everyone **publishes** messages on **topics**, like labels sorted in a tree:
      `espsomfy-CF8CF4/shades/1/position`.
    - Everyone **subscribes** to the topics they care about. The broker passes on to each
      subscriber the messages published on its topics.
    - ESPSomfy-RTS does both: it **publishes** the state of its devices (position, direction,
      etc.) and **subscribes** to the topics ending in `/set` to receive your orders.

    To **read** a state, your platform subscribes to the device's topic. To **control** it, it
    publishes a value on its `/set` topic: the controller receives it and sends the radio
    command.

    States are **retained** by the broker: a client that connects later right away receives the
    last known value, without waiting for the next change. The `status` topic acts as a witness:
    it goes to `offline` when the controller disappears, which lets your platform report it.

    To see what goes by, a tool such as [MQTT Explorer](http://mqtt-explorer.com/) shows the
    broker's tree live.

## Related pages { #related }

* [Published topics and commands](topics.md)
* [Triggers](../triggers.md)
* [Home Assistant](../home-assistant/index.md)
