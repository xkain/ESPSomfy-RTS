---
fr_source: 02ecd7f48b47
---

# An “ESPSomfyRTS” network appeared, or the address 192.168.4.1

It is your controller's **fallback access point**: a Wi-Fi network it opens itself when it cannot
join yours (first startup, wrong Wi-Fi password, router down, Ethernet cable unplugged).

- Its name is the controller's **hostname**, `ESPSomfyRTS` by default.
- It gives access to the interface at the address **`http://192.168.4.1`**, to set up the
  controller even without a network.
- It has **no Internet access**, and it disappears as soon as the controller has joined your
  network.

All you have to do is connect to it (on v3, with its password if you have set one), then join
your network. On v3, an **AP** badge in the interface's top bar shows you are on it.

All the details, and what differs between v2.x and v3.x:
[Fallback access point](../help/access-point.md).
