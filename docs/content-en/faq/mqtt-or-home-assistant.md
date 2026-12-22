---
fr_source: 3bced4fc6606
---

# MQTT or Home Assistant integration?

ESPSomfy-RTS connects to home automation in several ways: REST commands, WebSockets, **MQTT** and
the **dedicated Home Assistant integration**.

- **You use Home Assistant**: the dedicated integration is the natural path. Your devices are
  recognized there as standard `cover` entities, controllable by voice and usable in your
  automations, with services specific to the RTS protocol on top. See
  [Home Assistant integration](../home-assistant/index.md) and its
  [installation](../home-assistant/installation.md#marketplace).
- **You use another system**, or you already have an MQTT broker: the
  [MQTT](../v3/home-automation/mqtt/topics.md) page describes the two-way connection (commands
  and state feedback).

Overview: [Integration options](../v3/home-automation/index.md).
