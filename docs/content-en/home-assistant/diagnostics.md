---
fr_source: f7e2f69d6fd3
---

# Diagnostics

The ESPSomfy-RTS controller carries a series of sensors that describe its identity, its network
and its memory. They are all in the **Diagnostic** category: they are in the "Diagnostic" block of
the controller's card, not among the controls.

They are used like any sensor: in a template, a condition, a graph or an alert.

![The controller's diagnostic sensors](home-assistant/img/ha-appareil-hub){ .on-glb }

!!! note "Other diagnostic sensors"

    The **Transmitter N** sensors of linked remotes, the schedule sensors and the **Last backup**
    sensor are also in the Diagnostic category. They are described in
    [Exposed entities](entities.md).

## Overview { #overview }

| Sensor | Content | Unit | Update |
| :--- | :--- | :--- | :--- |
| **Hostname** | network name of the controller | — | fixed |
| **Chip type** | ESP32 model, for example `ESP32`, `ESP32-S3` or `ESP32-C6` | — | fixed |
| **Hardware Profile** | `GENERIC` on a generic board | — | at each connection |
| **Last restart** | cause of the last restart, see [below](#restart-causes) | — | at each connection |
| **Started** | date and time the controller started | timestamp | at each connection |
| **Network connected since** | date and time of the controller's last connection to the network | timestamp | at each connection |
| **Connection** | `Wifi`, `Ethernet` or `Unknown` | — | fixed |
| **Wi-Fi signal strength** | Wi-Fi reception level | dBm | smoothed |
| **Wi-Fi SSID** | Wi-Fi network the controller is associated with | — | at each change |
| **Wi-Fi channel** | channel of the access point | — | at each change |
| **Connection speed** | negotiated rate of the Ethernet link | Mbit/s | at each change |
| **Full Duplex** | `True` or `False` | — | at each change |
| **Free memory** | available RAM | bytes | smoothed |
| **Largest free block** | largest contiguous block still allocatable | bytes | smoothed |
| **Minimum memory** | lowest level of free memory reached since startup | bytes | smoothed |
| **IP address** | address the integration uses to reach the controller | — | fixed |

Not all of them are always created:

| Sensors | Created when |
| :--- | :--- |
| **Wi-Fi signal strength**, **Wi-Fi SSID**, **Wi-Fi channel** | **Connection** is `Wifi` |
| **Connection speed**, **Full Duplex** | **Connection** is `Ethernet` |
| **Hardware Profile**, **Last restart**, **Started**, **Network connected since** | v3 firmware |
| the others | always |

When **Connection** is `Unknown`, no Wi-Fi or Ethernet sensor is created.

## The fixed sensors { #fixed }

**Hostname**, **Chip type**, **Connection** and **IP address** are read once, when the integration
starts. Nothing updates them afterwards.

!!! warning "IP address"

    **IP address** shows the address entered in the integration, not the one the controller gives
    itself. If you entered a hostname, that name is shown. To change the address, go through
    [reconfiguration](installation.md#reconfigure).

## The sensors read again at each connection { #on-connection }

**Hardware Profile**, **Last restart**, **Started** and **Network connected since** are read again
every time the link with the controller comes back. A restart of the controller cuts this link:
these four sensors therefore update after each restart.

**Started** and **Network connected since** are timestamps: Home Assistant shows them as "3 hours
ago" and keeps them up to date by itself. A gap of less than 60 seconds with the previous value is
ignored: a mere reconnection does not move the startup time.

### Restart causes { #restart-causes }

Home Assistant shows the label; a template or an automation reads the value, in lowercase.

| Value | Label shown | Meaning |
| :--- | :--- | :--- |
| `poweron` | Power loss | power-up |
| `ext` | Reset button | external reset pin |
| `sw` | Restart requested (interface or update) | `Restart` button, end of an update… |
| `prevent_time` | Preventive restart (set time) | the [preventive restart](../v3/controller/system/index.md#preventive-restart) scheduled at a set time |
| `prevent_heap` | Preventive restart (low memory) | the preventive restart triggered by memory running too low |
| `panic` | Internal error | firmware crash |
| `int_wdt`, `task_wdt`, `wdt` | Safety restart… | watchdog: a task stayed stuck |
| `brownout` | Insufficient supply voltage | drop in the supply voltage |
| `deepsleep` | Wake from sleep | wake from deep sleep |
| `sdio` | SDIO reset | reset through the SDIO bus |
| `unknown` | Unknown cause | cause not identified |

## Wi-Fi sensors { #wifi }

The three Wi-Fi sensors are fed by the same message from the controller. It sends it when the
reception level moves by more than 1 dBm or when the channel changes.

* **Wi-Fi SSID** and **Wi-Fi channel** take the last value received, without filtering.
* **Wi-Fi signal strength** is [smoothed](#smoothing). Its "signal strength" class lets Home
    Assistant plot its history.

When the integration starts, **Wi-Fi signal strength** and **Wi-Fi channel** are **Unknown**, and
**Wi-Fi SSID** is empty, until the controller's first message.

## Ethernet sensors { #ethernet }

**Connection speed** and **Full Duplex** update when the link state changes.

**Connection speed** is declared as a data rate, in Mbit/s: you can choose another unit in the
entity's settings.

## Memory sensors { #memory }

| Sensor | What it measures | What it is for |
| :--- | :--- | :--- |
| **Free memory** | total available RAM | overview of memory health |
| **Largest free block** | largest contiguous block still allocatable | this is what really limits: plenty of free memory does not guarantee a large block can be allocated |
| **Minimum memory** | lowest level of free memory since startup | reveals a past consumption peak, invisible on the other two |

These sensors are declared as data sizes, in bytes: you can show them in kB or KiB in the entity's
settings.

The gap between **Free memory** and **Largest free block** is the indicator to watch: if it grows
over time, memory is fragmenting.

## Smoothing { #smoothing }

**Wi-Fi signal strength**, **Free memory**, **Largest free block** and **Minimum memory** are not
recorded at each measurement received. The integration accumulates the values and keeps only one,
the **median**, as soon as one of these conditions is met:

| Condition | Value |
| :--- | :--- |
| time since the last record | 25 s for **Free memory**, 30 s for the other three |
| number of values accumulated | 15 |

When the integration starts, the memory sensors start from the value read at setup; **Wi-Fi signal
strength** takes the first value received without waiting.

This is deliberate: without this filter, these sensors would keep writing to the Home Assistant
database for a signal that says no more.

!!! note "Consequence"

    These sensors **lag** by about half a minute, and an isolated value disappears in the median.
    Do not use them to spot a brief event.

## Availability { #availability }

All these sensors become **unavailable** when the WebSocket link with the controller drops, and
become available again on reconnection. It is the simplest way to know whether the controller
answers:

```jinja
{{ states('sensor.<controller>_ip_address') not in ['unavailable', 'unknown'] }}
```

## Downloading the diagnostics { #download }

To report a problem, Home Assistant can produce a diagnostics file: on the integration's page, the
entry's menu, then **Download diagnostics**.

The file contains the entry's settings, the configuration read from the controller and its
connection context, its schedules and its scenes, the state of the link (connected or not, number
of reconnections and of authentication refusals), the update mode and the last known firmware
version.

Before the file is written, the integration masks:

* the username, the password and the PIN;
* the controller's access key;
* the radio addresses and rolling codes: together, they would be enough to imitate a remote;
* the MAC address and the Wi-Fi SSID.

## Reading the values { #reading }

The identifiers depend on the controller's name and on Home Assistant's language when they were
created: look them up in **Developer tools › States**, filtering on `sensor.`. The examples below
assume an installation in English.

```jinja
{{ states('sensor.<controller>_ip_address') }}
{{ states('sensor.<controller>_wi_fi_channel') }}
{{ states('sensor.<controller>_wi_fi_signal_strength') }}
{{ states('sensor.<controller>_free_memory') }}
{{ states('sensor.<controller>_last_restart') }}
```

### Hours elapsed since startup { #uptime-hours }

```jinja
{% set since = states('sensor.<controller>_started') | as_datetime(none) %}
{{ ((now() - since).total_seconds() / 3600) | round(1) if since else none }} h
```

### Free memory in kilobytes { #free-kb }

```jinja
{{ (states('sensor.<controller>_free_memory') | int(0) / 1024) | round(1) }} kB
```

### Memory fragmentation { #fragmentation }

```jinja
{% set free = states('sensor.<controller>_free_memory') | int(0) %}
{% set block = states('sensor.<controller>_largest_free_block') | int(0) %}
{{ ((free - block) / free * 100) | round(1) if free > 0 else none }}
```

### Wi-Fi quality in plain words { #wifi-quality }

```jinja
{% set rssi = states('sensor.<controller>_wi_fi_signal_strength') %}
{% if not is_number(rssi) %}unknown
{% elif rssi | int >= -55 %}excellent
{% elif rssi | int >= -67 %}good
{% elif rssi | int >= -75 %}fair
{% else %}weak{% endif %}
```

## Recipes { #recipes }

### Alert when memory collapses { #alert-memory }

```yaml
alias: ESPSomfy-RTS memory low
triggers:
  - trigger: numeric_state
    entity_id: sensor.<controller>_largest_free_block
    below: 20000
    for: "00:05:00"
actions:
  - action: persistent_notification.create
    data:
      title: ESPSomfy-RTS memory
      message: >
        Largest free block: {{ states('sensor.<controller>_largest_free_block') }} bytes.
        Free memory: {{ states('sensor.<controller>_free_memory') }} bytes.
```

The threshold is to be tuned to your installation: note the value at rest for a few days before
choosing it.

### Alert when Wi-Fi degrades { #alert-wifi }

```yaml
alias: ESPSomfy-RTS Wi-Fi signal weak
triggers:
  - trigger: numeric_state
    entity_id: sensor.<controller>_wi_fi_signal_strength
    below: -80
    for: "00:15:00"
actions:
  - action: persistent_notification.create
    data:
      title: Weak Wi-Fi signal
      message: >
        {{ states('sensor.<controller>_wi_fi_signal_strength') }} dBm on channel
        {{ states('sensor.<controller>_wi_fi_channel') }}.
```

### Alert on an abnormal restart { #alert-restart }

The **Started** sensor changes at each restart. The short pause gives **Last restart** time to take
its new value.

```yaml
alias: ESPSomfy-RTS abnormal restart
triggers:
  - trigger: state
    entity_id: sensor.<controller>_started
    not_from:
      - unavailable
      - unknown
    not_to:
      - unavailable
      - unknown
actions:
  - delay: "00:00:02"
  - condition: template
    value_template: >
      {{ states('sensor.<controller>_last_restart')
         in ['panic', 'int_wdt', 'task_wdt', 'wdt', 'brownout'] }}
  - action: persistent_notification.create
    data:
      title: ESPSomfy-RTS restarted
      message: >
        Cause: {{ states('sensor.<controller>_last_restart') }}.
```

### Alert on a lost link { #alert-link }

```yaml
alias: ESPSomfy-RTS unreachable
triggers:
  - trigger: state
    entity_id: sensor.<controller>_ip_address
    to: unavailable
    for: "00:02:00"
actions:
  - action: persistent_notification.create
    data:
      title: ESPSomfy-RTS unreachable
      message: The link with the controller has been down for 2 minutes.
```

### Following fragmentation over time { #fragmentation-history }

A `template` sensor, in `configuration.yaml`, to plot its curve:

```yaml
template:
  - sensor:
      - name: "ESPSomfy-RTS fragmentation"
        unique_id: espsomfy_fragmentation
        unit_of_measurement: "%"
        state_class: measurement
        state: >
          {% set free = states('sensor.<controller>_free_memory') | int(0) %}
          {% set block = states('sensor.<controller>_largest_free_block') | int(0) %}
          {{ ((free - block) / free * 100) | round(1) if free > 0 else none }}
        availability: >
          {{ states('sensor.<controller>_free_memory') | int(0) > 0 }}
```
