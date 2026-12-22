---
fr_source: 05e70db63c60
---

# Connection wizard

The wizard is the first thing you see at the very first startup: when you connect to the
controller's [access point](../../../help/access-point.md), it is what shows up, before any other
page. It connects the controller to your network in three steps: the connection type, its
settings, then where to find the controller again. It can be relaunched at any time from the
banner of the [Network](index.md) page, with `Relaunch the initial setup wizard`.

The left column follows the steps. On the access point, it also reminds you that you are
connected directly to the controller, on `192.168.4.1`, and that you will have to go back to your
usual network at the end.

## 1. Connection { #connection }

![Connection wizard, step 1](v3/img/assistant-connexion-mode){ .on-glb }

*How does the controller join your network?* Three cards, which only decide the settings of the
next step:

| Card | For |
|---|---|
| **Wi-Fi** (*Most common*) | joining your usual wireless network |
| **Ethernet** | a wired or PoE connection, with no wireless fallback |
| **Ethernet + fallback Wi-Fi** | the cable first, Wi-Fi if the cable stops responding |

What the controller does in each case, and when it opens its access point again, is described in
[What each type does](index.md#types).

*Replacing an old controller?* `Restore a backup` opens the
[restore](../system/index.md#backup), set to take back everything except the network, which the
wizard sets up right after.

## 2. Network { #network }

The settings of the chosen type, in numbered tiles in the order they are filled in.

=== "Wi-Fi"

    ![Connection wizard, step 2 on Wi-Fi](v3/img/assistant-connexion-wifi){ .on-glb }

=== "Ethernet + fallback Wi-Fi"

    ![Connection wizard, step 2 on Ethernet + fallback Wi-Fi](v3/img/assistant-connexion-both){ .on-glb }

| Tile | What it asks for |
|---|---|
| **Choose your Ethernet board** | on Ethernet: the **Board type**, as in the [Ethernet](index.md#ethernet) tab of the Network page; with manual setting, the pins show underneath. |
| **Choose your Wi-Fi network** (or **Choose the fallback Wi-Fi**) | the wizard searches for networks as soon as this step opens and lists them from strongest to weakest. Touching a network fills in its name. `+ My network is not listed (hidden network)` lets you type it, `Search again` starts the search again. |
| **Enter its password** | the **Network SSID** and the **Password**, *Your router’s, often printed underneath it.* |
| **Name the controller (optional)** | the **Hostname**, letters, digits or hyphen, 31 characters at most. The `http://<name>.local` address updates live. |

As long as something is missing, the window's footer says so (*Choose a network and enter its
password*, a password shorter than 8 characters, an invalid hostname) and `Save and connect`
stays grayed out. An empty password is allowed: open network, or password already saved and
unchanged.

`Save and connect` sends the network and the name at once. On Ethernet, with a generic board, the
pins' [critical confirmation](index.md#critical-confirmation) comes first. `Go back` returns to
step 1.

## 3. Done { #done }

![Connection wizard, step 3](v3/img/assistant-connexion-done){ .on-glb }

*Saved: the controller is joining “…”* (your Wi-Fi, or *your network over the cable*). Its own
Wi-Fi network is going to disappear: this is normal. Three tiles say how to find it again:

1. **Go back to your network**: reconnect this phone or this computer to your usual network.
2. **Open the interface at this address**: the `http://<name>.local` link, which only answers
    once you are back on your network.
3. **Address not responding? Go through your router**: look for the controller's name in your
    router's list of connected devices, and open the IP address it gave it.

Opened from the access point, the wizard stops there: the controller leaves that network.
Relaunched from the Network page, `Close` brings you back to the interface.

## Skipping the wizard { #skip }

`Skip wizard` (or `Skip`, at the top of the column) closes the wizard without saving anything and
no longer opens it at startup. The network is then set from the [Network](index.md) page.
