---
fr_source: 6c43405fa19d
---

# Control my devices away from home?

ESPSomfy-RTS is made for your local network. To control your devices from outside, go through
Home Assistant or through your router's VPN: **never open the controller directly to the
Internet.**

---

## What not to do { #avoid }

A **port forward** on the router to the controller would make it reachable by anyone. But it is
not designed for that:

- the interface and the API travel **in clear text** (HTTP, without encryption): the code or the
  password crosses the Internet readable by anyone on the path;
- a **4-digit PIN code** does not hold out long against automated attempts from many addresses;
- with the *Configuration only* scope, controlling the devices asks for **no code**.

!!! danger "No port forward to the controller"
    Neither on port 80, nor on ports 8080 and 8081. If you created one to try, delete it in your
    router's interface.

## You have Home Assistant { #home-assistant }

This is the simplest path: the controller stays on your local network, and it is Home Assistant
that is reachable from outside, with its own secure access (mobile app, Home Assistant Cloud or
your own setup). With the [dedicated integration](../home-assistant/index.md), your devices can be
controlled there just as at home.

Nothing to set on the controller.

## Your router has a VPN server { #router-vpn }

A VPN connects your phone to your local network through an encrypted tunnel: once connected, you
open the controller's interface with the same address as at home. Nothing is exposed on the
Internet, and nothing needs setting on the controller.

| Router | Built-in VPN server |
|---|---|
| **Freebox** Pop, Delta, Ultra, Révolution, Mini 4K | yes, **WireGuard** (and OpenVPN), since Freebox OS 4.5 |
| **FRITZ!Box** (AVM) | yes, **WireGuard**, since FRITZ!OS 7.50 on most recent models |
| **Swisscom** Internet-Box 3, 4 and 5 Pro | yes, **WireGuard** (and IKEv2, L2TP) |
| **Telekom** Speedport Smart 4 | announced with WireGuard |
| **Livebox** (Orange, Sosh) | no (only the Livebox Pro offer it) |
| **Bbox** (Bouygues Telecom) | no |
| **SFR box** (Box 8, 8X, THD) | no |
| **Vodafone Station** | no |

*Status noted in December 2026 from the manufacturers' and operators' documentation: check in your
router's interface, features change with its updates.*

**In practice**, with WireGuard:

1. In the router's interface, enable the **WireGuard VPN server** and create an access for your
   phone.
2. Install the **WireGuard** app on the phone and import the access, most often by scanning the
   QR code shown by the router.
3. Away from home, turn the tunnel on in the app, then open the controller's usual address.

!!! warning "Two conditions on the router side"
    - **A public IPv4 address.** If your operator shares your address between several
      subscribers (CGNAT, common with 4G/5G routers), the router's VPN server cannot be reached
      from outside. Some operators provide a full address on request, from the customer area.
    - **Access to the local network** must be allowed for this VPN access, not limited to the
      Internet alone.

## Neither of the two { #neither }

Without Home Assistant or a router with a VPN server, there is no safe solution without extra
hardware. A router placed behind the main one can carry the VPN in its place (FRITZ!Box, ASUS and
GL.iNet offer this, for example), but that is one more purchase and one more setup.

In every case, keep the [controller's protection](../v3/controller/security.md) on, preferably
with a **password**: it also protects your local network.
