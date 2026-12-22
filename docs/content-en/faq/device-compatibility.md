---
fr_source: 37243d28bca4
---

# Is my device compatible?

It all depends on one thing: **the motor, and the remote that controls it, must be RTS**.
ESPSomfy-RTS speaks Somfy's RTS protocol, on 433.42 MHz.

- The **RTS** label appears on the product or in its manual: **compatible**.
- The **io** label (io-homecontrol) appears on the product: **incompatible**. It is another
  technology, on 868 MHz, which the controller can neither receive nor transmit.

Beware, many ranges exist in two versions, RTS and io, with almost identical names: read the
complete label, not just the range name.

The [Compatible remotes](../hardware/compatible-remotes.md) page lists the models users have
reported working (Telis, Situo, Smoove, Centralis…), with their particularities, as well as gates
and garage doors. A model missing from the list is not incompatible for all that.
