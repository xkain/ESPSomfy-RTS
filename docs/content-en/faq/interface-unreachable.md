---
fr_source: f2d5edc3d3e4
---

# The interface no longer responds

Several emergency exits exist, from the lightest to the most complete. They depend on the
firmware version.

=== "v3.x and later"

    1. **The [fallback access point](../help/access-point.md)**: without Wi-Fi or without a
       network, the controller opens its own access point, to join to set it up again.
    2. **The rescue firmware**: three quick power cuts, each within the 5 seconds following the
       previous startup. It repairs a controller whose interface is in trouble without depending
       on what is broken: it reinstalls a firmware or erases what you choose. See
       [Rescue firmware](../v3/controller/system/rescue-firmware.md).
    3. **The serial port logs**: when nothing answers over the network any more, the USB cable is
       the only witness left. See [Serial port logs](../tools/serial-logs.md).
    4. **A new flash**, with the [Web installer](../tools/web-installer.md) (or, if it does not
       work, the [fallback installer](../tools/esphome-installer.md)), then
       [restoring a backup](../v3/controller/system/restore.md).

=== "v2.x"

    1. **The [fallback access point](../help/access-point.md)**: without Wi-Fi or without a
       network, the controller opens its own access point, to join to set it up again.
    2. **Reset by power cycles** (since v2.5.1): **three** quick cuts, each within the 5 seconds
       following the previous startup, erase the network and security while keeping your
       devices; **six** cuts do a complete return to factory state. There is no rescue firmware
       on v2.x: the procedure is done blind, without a light. See
       [Factory Reset](../v2/maintenance/factory-reset.md).
    3. **The serial port logs**: when nothing answers over the network any more, the USB cable is
       the only witness left. See [Serial port logs](../tools/serial-logs.md).
    4. **A new flash**, with the [Web installer](../tools/web-installer.md) (or, if it does not
       work, the [fallback installer](../tools/esphome-installer.md)), then
       [restoring a backup](../v2/configuration/firmware.md#backup-restore).
