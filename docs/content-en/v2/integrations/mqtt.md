---
fr_source: f8d40e0e0595
---

# MQTT

This page describes **what travels over MQTT** once the broker is connected: the topics the
controller publishes, those it subscribes to in order to receive your commands, and
auto-discovery. The broker's **settings** (address, port, credentials) are made in the interface,
**Network → MQTT** tab.

!!! tip "Tip"

    Looking for the HTTP API or Home Assistant instead? See [Integrations](index.md#rest-api) and
    [Home Assistant](../../home-assistant/index.md).

ESPSomfy-RTS publishes attributes to your MQTT broker and subscribes to topics that let you control the devices. To turn your broker on, connect it in the configuration pages under the MQTT section. This starts reporting the devices' state to your broker under the topic you assigned.

<img class="on-glb" width="100%" src="../img/mqtt-1-clair.webp#only-light" /><img class="on-glb" width="100%" src="../img/mqtt-1-sombre.webp#only-dark" />

# Published topics { #published-topics }
ESPSomfy RTS publishes the information about the configured devices and groups in a hierarchical tree of topics. All ESPSomfy RTS topics are published under a root topic you define in the configuration.
At startup, all topics are published, but afterwards ESPSomfy RTS only publishes data when a change occurs. You can therefore subscribe to the topic and receive updates in real time. Although a full list of the available topics is given below, it is strongly recommended to use a tool such as **MQTT Explorer** while developing. It will save you many hours of trial and error.


## 1. System information (read-only) { #system-info }

| MQTT topic | Description |
| :--- | :--- |
| `[root topic]/status` | **Last will (LWT)** of the MQTT client. `online` if the controller is connected, `offline` if it is disconnected. |
| `[root topic]/mac` | **MAC address** of the controller's network adapter. |
| `[root topic]/ipAddress` | **IP address** assigned to the ESPSomfy RTS controller. |
| `[root topic]/host` | **Hostname** assigned to the controller. |
| `[root topic]/firmware` | **Firmware version** currently installed. |
| `[root topic]/serverId` | **Unique identifier** derived from the ESP32 chip ID. |


## 2. Device state (shades, read-only) { #device-state }

### Identification and configuration { #identification }
| MQTT topic | Description |
| :--- | :--- |
| `[root topic]/shades/[shadeId]/shadeId` | The device's numeric ID. |
| `[root topic]/shades/[shadeId]/name` | The name set for the device. |
| `[root topic]/shades/[shadeId]/remoteAddress` | The radio address assigned to the device. |
| `[root topic]/shades/[shadeId]/shadeType` | **Device type**: <br> `0` = Roller shade, `1` = Blind, `2` = Drapery (left), `3` = Awning, `4` = Shutter, `5` = Garage (1-button), `6` = Garage (3-button), `7` = Drapery (right), `8` = Drapery (center), `9` = Dry contact, `10` = Dry contact (2-button), `11` = Gate (left), `12` = Gate (center), `13` = Gate (right), `14` = Gate (1-button left), `15` = Gate (1-button center), `16` = Gate (1-button right) |
| `[root topic]/shades/[shadeId]/tiltType` | **Tilt type** (if a blind): <br> `0` = None, `1` = Tilt motor, `2`= Integrated tilt, `3` = Tilt only, `4` = Euro Tilt. |
| `[root topic]/shades/[shadeId]/flipCommands` | Whether the commands are reversed (Up=Down). `true` or `false`. |
| `[root topic]/shades/[shadeId]/flipPosition` | Whether 100% means open or closed. `true` or `false`. |



### Movement and position { #movement-position }
| MQTT topic | Description |
| :--- | :--- |
| `[root topic]/shades/[shadeId]/position` | Current lift position as a percentage (0-100%). |
| `[root topic]/shades/[shadeId]/tiltPosition` | Current tilt position as a percentage (0-100%). |
| `[root topic]/shades/[shadeId]/direction` | **Current direction**: `-1` (going up), `0` (stopped), `1` (going down). |
| `[root topic]/shades/[shadeId]/target` | Target lift position the device is trying to reach. |
| `[root topic]/shades/[shadeId]/tiltTarget` | Target tilt position the device is trying to reach. |
| `[root topic]/shades/[shadeId]/lastRollingCode` | Last rolling code used for the last command sent. |
| `[root topic]/shades/[shadeId]/mypos` | Current favorite position (lift). `-1` if not set. |
| `[root topic]/shades/[shadeId]/myTiltPos` | Current favorite position (tilt). `-1` if not set. |


### Sensors { #sensors }
| MQTT topic | Description |
| :--- | :--- |
| `[root topic]/shades/[shadeId]/sunSensor` | Whether a sun sensor exists (`true`/`false`). |
| `[root topic]/shades/[shadeId]/sunFlag` | Whether the sun sensor is on or not (`0` or `1`). |
| `[root topic]/shades/[shadeId]/sunny` | Whether the device considers it sunny (`0` or `1`). |
| `[root topic]/shades/[shadeId]/windy` | Whether the device considers it windy or not (`0` or `1`). |


## 3. Group state (groups, read-only) { #group-state }

| MQTT topic | Description |
| :--- | :--- |
| `[root topic]/groups/[groupId]/groupId` | The group's identifier. |
| `[root topic]/groups/[groupId]/name` | The name set for the group. |
| `[root topic]/groups/[groupId]/remoteAddress` | The radio address assigned to the group. |
| `[root topic]/groups/[groupId]/direction` | Direction of the members' movement: `-1` (going up), `0` (stopped), `1` (going down). |
| `[root topic]/groups/[groupId]/lastRollingCode` | Last rolling code used for the group. |
| `[root topic]/groups/[groupId]/sunSensor` | A sun sensor exists for at least one member of the group (`true`/`false`). |
| `[root topic]/groups/[groupId]/sunFlag` | Sun sensor on for at least one member of the group (`0` or `1`). |
| `[root topic]/groups/[groupId]/sunny` | Whether the group considers it sunny (`0` or `1`). |
| `[root topic]/groups/[groupId]/windy` | Whether the group considers it windy (`0` or `1`). |


---
# Subscribed topics { #subscribed-topics }
ESPSomfy-RTS subscribes to topics on your MQTT broker. These topics get an immediate response; so please do not set a retain flag or a QoS higher than 0 for them. Otherwise, when it connects to the broker, ESPSomfy-RTS will replay these commands, which leads to malfunctions. Likewise, do not publish to the topics ESPSomfy-RTS publishes. These topics are read-only: you must only subscribe to them. Publishing data to these topics will cause you serious problems.

!!! danger "Caution"

    Using a retain flag or a high QoS would make the commands be resent automatically each time ESPSomfy RTS reconnects to the broker, leading to unpredictable behavior.



### Individual control { #individual-control }
| MQTT topic | Value (payload) | Action |
| :--- | :--- | :--- |
| `[root topic]/shades/[shadeId]/direction/set` | `-1`, `0`, `1` | Moves the device in the direction: -1 (Up), 1 (Down), 0 (Stop or Toggle). |
| `[root topic]/shades/[shadeId]/target/set` | `0` to `100` | Moves to X % (0 = Open, 100 = Closed). |
| `[root topic]/shades/[shadeId]/tiltTarget/set` | `0` to `100` | Tilts to X % (0 = Open, 100 = Closed). |
| `[root topic]/shades/[shadeId]/mypos/set` | `0` to `100` | Sets the "My" position, or clears it if the value is the same as the current one. |
| `[root topic]/shades/[shadeId]/myTiltPos/set` | `0` to `100` | Sets the "My" tilt, or clears it if the value is the same. |
| `[root topic]/shades/[shadeId]/position/set` | `0` to `100` | **Syncs** the current position (without motor movement). |
| `[root topic]/shades/[shadeId]/tiltPosition/set` | `0` to `100` | **Syncs** the current tilt (without motor movement). |
| `[root topic]/shades/[shadeId]/sunFlag/set` | `0`, `1` | Turns the sun sensor on (1) or off (0). |
| `[root topic]/shades/[shadeId]/sunny/set` | `0`, `1` | Sets the sensor state to Sunny (1) or Not (0). |
| `[root topic]/shades/[shadeId]/windy/set` | `0`, `1` | Sets the sensor state to Windy (1) or Calm (0). |


### Group control { #group-control }
| MQTT topic | Value (payload) | Action |
| :--- | :--- | :--- |
| `[root topic]/groups/[groupId]/direction/set` | `-1`, `0`, `1` | Moves all the group's members: -1 (Up), 1 (Down), 0 (Stop or Toggle). |
| `[root topic]/groups/[groupId]/sunFlag/set` | `0`, `1` | Turns the sun function on/off for the group. |
| `[root topic]/groups/[groupId]/sunny/set` | `0`, `1` | Sets the sun state for all the group's motors. |
| `[root topic]/groups/[groupId]/windy/set` | `0`, `1` | Sets the wind state for all the group's motors. |

# MQTT auto-discovery { #auto-discovery }
ESPSomfy RTS supports MQTT auto-discovery. However, if you use **Home Assistant**, it is strongly recommended to use the dedicated [ESPSomfy-RTS-enhanced](https://github.com/xkain/ESPSomfy-RTS-enhanced) integration. The plugin offers many more features, including better sensor handling. For the other platforms that support MQTT auto-discovery, this option allows a very quick start.

### Configuration { #discovery-setup }

1. Go to the **Network** section of the configuration interface.
2. Tick the **Publish Discovery** option.
3. Fill in the **Discovery Topic** field (for example `homeassistant`).

<img class="on-glb" width="100%" alt="Screenshot_20261014_231259" src="../img/mqtt-2-clair.webp#only-light" /><img class="on-glb" width="100%" alt="Screenshot_20261014_231259" src="../img/mqtt-2-sombre.webp#only-dark" />

---

**Related pages:** [Integrations](index.md) for the REST API and WebSockets ·
[Home Assistant](../../home-assistant/index.md) for the dedicated integration.
