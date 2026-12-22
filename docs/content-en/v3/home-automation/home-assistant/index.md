---
fr_source: ea500b73fc45
---

# Home Assistant

The interface's **Home Assistant** page presents the **ESPSomfy-RTS Enhanced** integration and
says how to install it. It sets nothing on the controller: everything then happens in Home
Assistant. The integration has its own documentation, in the
[Home Assistant integration](../../../home-assistant/index.md) tab.

![Home Assistant page of the interface](v3/img/ha-page-appareil){ .on-glb }

## The banner { #banner }

The banner is on the left on a computer, at the top of the page on a tablet and a phone. It names
the integration, **ESPSomfy-RTS Enhanced Integration**, and reminds you that it is optional:
*Your controller works perfectly on its own.* Under 1000 px, this reminder and the
*Home Assistant* overline disappear.

On every screen, the blue `Open in Marketplace on MY` button opens the integration directly in
your Home Assistant's Marketplace. Below it, the requirement: *Home Assistant 2026.11 or later.
On an older version, use HACS.* The HACS link leads to the HACS website.

When you are connected to the controller's access point, the installation tile and the
Marketplace button are hidden: the controller must first be connected to your network.

## MQTT discovery { #mqtt-discovery }

If your setup already goes through an MQTT broker, Home Assistant can find your devices without
the integration, through **MQTT discovery**: the controller publishes one record per device, and
Home Assistant turns it into an entity.

At the bottom of the page, the **MQTT discovery** line shows *Enabled* when MQTT and discovery
publishing are both set to `Yes`, *Disabled* otherwise. It opens the MQTT page, where discovery is
set: see [Discovery](../mqtt/index.md#decouverte).

To go further: [Installation and connection](../../../home-assistant/installation.md),
[Integration overview](../../../home-assistant/index.md).
