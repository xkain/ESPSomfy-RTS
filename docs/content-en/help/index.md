---
title: Help
hide:
  - toc
fr_source: 8b86430538ab
---

# Help

A problem, a question? Here is where to look, then where to ask.

## Troubleshooting on your own { #self-help }

<div class="grid cards" markdown>

-   :material-help-circle-outline:{ .lg .middle } **[FAQ](../faq/index.md)**

    ---

    Short answers to the most frequent questions.

-   :material-radio-tower:{ .lg .middle } **[Radio troubleshooting](../v3/controller/radio/troubleshooting.md)**

    ---

    When devices do not obey, or obey badly.

-   :material-console:{ .lg .middle } **[Serial port logs](../tools/serial-logs.md)**

    ---

    What the controller says over the USB cable.

-   :material-wifi-cog:{ .lg .middle } **[Fallback access point](access-point.md)**

    ---

    The network the controller opens when it has no network, and how to connect to it.

-   :material-lifebuoy:{ .lg .middle } **[Rescue firmware](../v3/controller/system/rescue-firmware.md)**

    ---

    Take back control of an unreachable controller. It succeeds the v2
    [Factory Reset](../v2/maintenance/factory-reset.md) and goes much further: installing a
    firmware, resetting item by item, even when the main firmware no longer starts.

</div>

## Asking for help { #ask }

<div class="grid cards" markdown>

-   :material-forum-outline:{ .lg .middle } **[GitHub discussions](https://github.com/xkain/ESPSomfy-RTS/discussions)**

    ---

    A question, a setting that resists, an installation to fine-tune.
    When in doubt, this is the first place to ask.

-   :material-bug-outline:{ .lg .middle } **[Report a problem](https://github.com/xkain/ESPSomfy-RTS/issues)**

    ---

    A reproducible defect, a mistake in the documentation, a dead link:
    open an *issue* on GitHub.

-   :material-account-group-outline:{ .lg .middle } **[The HACF forum](https://forum.hacf.fr/t/espsomfy-rts-pour-la-gestion-de-vos-volets-rts-nouvelle-version/77935)**

    ---

    The French-speaking home automation community: users with the same devices,
    who share their tips and experience, especially around Home Assistant.

</div>

!!! tip "For a useful report"

    Give the **firmware version** (**Controller › System** on v3, **System › Firmware** on v2) and
    the board model. Attach the controller's logs: on v3, the
    [Troubleshooting](../v3/controller/system/index.md#troubleshoot) tab shows them in the
    interface; otherwise, see [Serial port logs](../tools/serial-logs.md).
