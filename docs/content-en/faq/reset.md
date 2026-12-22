---
fr_source: bcbfc30337a6
---

# How do I reset my controller?

Whatever your line, resetting is done by **three quick power cuts**, each within the 5 seconds
following the previous startup. What follows this gesture depends on the version.

=== "v3.x and later"

    The gesture leads to the **rescue firmware**: an `ESPSomfy-RESCUE` Wi-Fi network, without a
    password, which serves a page where **you choose what to erase** (network, security, radio,
    system settings, devices and schedules, downloaded languages, or everything). Nothing is
    erased until you have confirmed, and `Back to firmware` restarts the controller without
    touching anything.

    See [Rescue firmware](../v3/controller/system/rescue-firmware.md#reset).

=== "v2.x"

    The gesture has two levels, **done blind** (no light guides you): three cycles erase the
    network and security, six cycles do a complete return to factory state.

    See [Factory Reset](../v2/maintenance/factory-reset.md).

!!! warning "Before any complete erase"

    Make a **backup** if the controller still starts: without it, you will have to pair all your
    devices again. Erased rolling codes leave the motors deaf to the controller until they have
    been paired again.
