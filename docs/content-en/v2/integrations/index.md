---
fr_source: 7e929715e885
---

# Integrations

# Available connectivity options { #connectivity }

The primary aim of ESPSomfy-RTS is not only to offer a user interface, but to serve as an integration platform for your devices towards other systems.

* **REST commands**: using HTTP commands (GET, POST, PUT) — **described on this page**.
* **Websockets**: real-time notifications during movements.
* **[MQTT](mqtt.md)**: two-way connection for control and state feedback.
* **[Home Assistant](../../home-assistant/index.md)**: native "turnkey" integration (the project's
    main reason for being).

The last two have their own page. The rest of this one documents the **REST interface**.


## REST interface (API) { #rest-api }

The REST interface allows remote control from your local network. It answers on two ports:

* **Port 80**: every route except `/discovery`, configuration included.
* **Port 8081**: only part of them. The commands and state of devices, groups and rooms, `/login`
    and `/discovery`, plus backup, firmware download and reboot.

Commands and state therefore answer on both ports.

## Security and API key { #security }

Without security, every route answers without a key. Since v2.6.0, as soon as a PIN code or a
password is set in [Security](../configuration/security.md), every request must carry the
`apikey` HTTP header, obtained through [`/login`](#login). Only the interface itself, `/login` and
the language stay open. Without a valid key, the controller answers `401 Unauthorized API Key`.

With the **Secure configuration only** option, reading the state and sending commands stay open
(`/controller`, `/discovery`, `/shades`, `/groups`, `/rooms`, `/shadeCommand`, `/groupCommand`,
`/tiltCommand`, `/setPositions`, `/setSensor`, among others). Everything else needs the key.

!!! note "Note"

    When security is set, a request without a valid key gets the devices without their radio
    secrets: `remoteAddress` and `lastRollingCode` are `0`, and `linkedRemotes` is empty. These two
    values would be enough to forge a valid frame and drive the motors without going through the
    controller.



## Testing your devices right away (GET method) { #test-get }

You can test your devices by simply typing an address into your web browser (Chrome, Firefox, Safari).

### Example with your current configuration: { #test-example }

* **Example IP address**: `192.168.1.13`
* **Port**: `8081`
* **Device ID**: `1`

| Action wanted | URL to copy into your browser |
| :--- | :--- |
| **Up** | `http://192.168.1.13:8081/shadeCommand?shadeId=1&command=up` |
| **Down** | `http://192.168.1.13:8081/shadeCommand?shadeId=1&command=down` |
| **Stop** | `http://192.168.1.13:8081/shadeCommand?shadeId=1&command=stop` |

!!! important "Important"

    **Security**: if security is set without the **Secure configuration only** option, these
    addresses answer `401`. The key goes in the `apikey` HTTP header, which a browser does not send
    from the address bar: use `curl` or a tool like **Postman** instead. See
    [Security and API key](#security).

---

## GET /controller { #controller }

This command returns the controller's public configuration (limits and software versions, radio settings and current state).


| Parameter | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| None | JSON |**GET** | `80` | `http://192.168.1.13:80/controller` |

### Parameters: { #controller-params }
None

### Return: { #controller-return }
JSON

See the `GET /shades` endpoint for the description of the device reference objects.

See the `GET /groups` endpoint for the description of the group reference objects.

<details markdown="1">
<summary>Return example</summary>

```json
{
  "maxRooms": 16,
  "maxShades": 32,
  "maxGroups": 16,
  "maxGroupedShades": 32,
  "maxLinkedRemotes": 7,
  "startingAddress": 656296,
  
  
  "transceiver": {
    "config": {
      "type": 56,
      "TXPin": 13,
      "RXPin": 12,
      "SCKPin": 18,
      "MOSIPin": 23,
      "MISOPin": 19,
      "CSNPin": 5,
      "rxBandwidth": 99.97000122,
      "frequency": 433.4200134,
      "deviation": 47.59999847,
      "txPower": 10,
      "proto": 0,
      "enabled": true,
      "radioInit": true,
      "radioBoardType": 0
    }
  },
  "version": {
    "available": false,
    "status": 0,
    "error": 0,
    "cancelled": false,
    "checkForUpdate": true,
    "inetAvailable": true,
    "fwVersion": {
      "name": "v2.5.0",
      "major": 2,
      "minor": 5,
      "build": 1,
      "suffix": ""
    },
    "appVersion": {
      "name": "2.5.0",
      "major": 2,
      "minor": 5,
      "build": 0,
      "suffix": ""
    },
    "latest": {
      "name": "v2.5.0",
      "major": 2,
      "minor": 5,
      "build": 0,
      "suffix": ""
    }
  },
  "shades": [],
  "groups": []
}
```
</details>


## GET /discovery { #discovery }

Returns a discovery object holding the unique identifier and the firmware version of the ESPSomfy-RTS controller. This endpoint is similar to `/controller` but does not hold the configuration information. Use it to get a lighter output. The device and group references leave out the configuration data, and the transceiver configuration is not included.


| Parameter | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| None | JSON |**GET** | `8081` | `http://192.168.1.13:8081/discovery` |


* `authType` - The type of authentication required for a valid API key
    * `0` = No authentication
    * `1` = PIN entry
    * `2` = Username / Password
* `permissions` - The bitmask of the permissions granted at login
    * `0x00` - All permissions, including configuration
    * `0x01` - Only the configuration functions require authentication



### Parameters { #discovery-params }
None

### Return { #discovery-return }
JSON

* `authType` - The type of authentication required for a valid API key
    * `0` = No authentication
    * `1` = PIN entry
    * `2` = Username / Password
* `permissions` - The bitmask of the permissions granted at login
    * `0x00` - All permissions, including configuration
    * `0x01` - Only the configuration functions require authentication

See the `GET /shades` endpoint for the description of the device reference objects.

See the `GET /groups` endpoint for the description of the group reference objects.

<details markdown="1">
<summary>Return example</summary>

```json
{
  "serverId": "49E4AC",
  "version": "v2.5.0",
  "latest": "v2.5.0",
  "model": "ESPSomfyRTS",
  "hostname": "ESPSomfyRTS",
  "authType": 0,
  "permissions": 0,
  "chipModel": "",
  "connType": "Wifi",
  "checkForUpdate": true,
  "memory": {
    "max": 110580,
    "free": 164008,
    "min": 110924,
    "total": 266040
  },
  "shades": [],
  "groups": []
}
```
</details>

## GET|PUT|POST /groupCommand { #group-command }
Sends a command to a group.
This command drives all the devices saved in a specific group at the same time. It is the ideal tool for global actions such as "Close everything".


| Parameter | Return | Method | Port | Example URL (Group 1) |
| :--- | :--- | :--- | :--- | :--- |
| `groupId`, `command` | JSON | **GET** | `8081` | `http://192.168.1.13:8081/groupCommand?groupId=1&command=down` |

### Parameters { #group-command-params }

* `groupId` - The identifier of the group to send the command to [1-14].
* `command` - The command to send to the group.
    * `m | My | my` - My (favorite position)
    * `u | Up | up` - Up
    * `d | Down | down` - Down
* `repeat` - The number of repeats to send for the group. ESPSomfy RTS sends 1 frame plus 1 repeat for a total of 2 frames.

`GET /groupCommand?groupId=1&command=up` - Moves all the devices of the group to the fully open position.
`GET /groupCommand?groupId=1&command=my` - Moves all the group's devices that are currently still to their favorite position.

### Return { #group-command-return }
JSON reference of the group.

## GET /groups { #groups }
Retrieves an array of the groups set up on the controller.


| Parameter | Return | Method | Port | Example URL (Group 1) |
| :--- | :--- | :--- | :--- | :--- |
| None | JSON | **GET** | `8081` | `http://192.168.1.13:8081/groups` |

### Parameters { #groups-params }
None

### Return { #groups-return }
JSON

* `proto` - The protocol assigned to the group for transmission.
    * `0` = RTS
    * `1` = RTW
    * `2` = RTV
* `linkedShades` - An array of references to the member devices of the group.

See the `GET /shades` endpoint for the description of the `linkedShade` objects.

<details markdown="1">
<summary>Return example</summary>

```json
[
  {
    "groupId": 1,
    "roomId": 0,
    "name": "My Group",
    "remoteAddress": 515023,
    "lastRollingCode": 120,
    "bitLength": 56,
    "proto": 0,
    "sunSensor": false,
    "flipCommands": false,
    "flags": 0,
    "repeats": 0,
    "sortOrder": 1,
    "linkedShades": [
      {
        "shadeId": 1,
        "roomId": 0,
        "name": "My Awning",
        "remoteAddress": 515021,
        "paired": false,
        "shadeType": 4,
        "flipCommands": false,
        "flipPosition": false,
        "bitLength": 56,
        "proto": 0,
        "flags": 0,
        "sunSensor": false,
        "hasLight": false,
        "repeats": 0
      },
      {
        "shadeId": 2,
        "roomId": 0,
        "name": "My Blind",
        "remoteAddress": 515022,
        "paired": false,
        "shadeType": 1,
        "flipCommands": false,
        "flipPosition": false,
        "bitLength": 56,
        "proto": 0,
        "flags": 0,
        "sunSensor": false,
        "hasLight": false,
        "repeats": 0
      },
      {
        "shadeId": 3,
        "roomId": 0,
        "name": "My Shutter",
        "remoteAddress": 515024,
        "paired": false,
        "shadeType": 0,
        "flipCommands": false,
        "flipPosition": false,
        "bitLength": 56,
        "proto": 0,
        "flags": 0,
        "sunSensor": false,
        "hasLight": false,
        "repeats": 0
      }
    ]
  }
]
```
</details>

## GET|PUT|POST /login { #login }
Retrieves an API key for the following calls: it goes in the `apikey` header of each request (see [Security and API key](#security)).

| Parameter | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| `pin`, `user`, `password` | JSON | **GET** | `80` | `http://192.168.1.13/login?pin=1234` |


### Parameters { #login-params }
All parameters are passed as JSON or as encoded URL parameters. When the `authType` is "Pin Entry", the PIN code must be provided. When the `authType` is "Password", the username and password must be provided.


* `pin` - The PIN code set in the security configuration
* `username` - The username set in the security configuration
* `password` - The password set in the security configuration

You can pass all three, but ESPSomfy-RTS will only authenticate using the applicable parameters.
`GET /login?pin=1234&username=myUsername&password=myPassword`

<details markdown="1">
<summary>JSON payload example</summary>

```json
{
   "pin": "1234",
   "username": "myUser",
   "password": "myPassword"
}

```
</details>

### Return { #login-return }
JSON

* `type` - The type of authentication used to authenticate the user
* `success` - true if the login succeeded
* `msg` - A message shown for the login
* `apiKey` - The token to pass in the `apikey` header: an HMAC-SHA256 signature of the PIN code (or of the username and password) and of the client's IP address. It is only valid from that address, and as long as the code or password does not change.

<details markdown="1">
<summary>Return example</summary>

```json
{
  "type": 1,
  "success": true,
  "msg": "Login successful",
  "apiKey": "9b92ba08950cd40451eeb41d8e137e3c35bc6dc6ed0b695f7a4724cfc0ba702f"
}
```

</details>


## GET|PUT|POST /shadeCommand { #shade-command }
Sends a command to the identified device.

| Parameter | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| `shadeId`, `command`, `target`, `repeat`, `stepSize` | JSON | **GET** | `8081` | `http://192.168.1.13:8081/shadeCommand?shadeId=1&command=up` |



### Parameters { #shade-command-params }
The parameters can be given in the URL or as a JSON object in the request body.

* `shadeId` - Required numeric identifier of the device [1-32].
* `target` - Optional target percentage [0-100] the device should move to if the command is not provided.
* `command` - Optional command value, required if `target` is not sent. You can use any of the '|'-separated forms below:
    * `m | My | my` - My (favorite position)
    * `u | Up | up` - Up
    * `d | Down | down` - Down
    * `mu | MyUp | myup` - My + Up
    * `md | MyDown | mydown` - My + Down
    * `ud | UpDown | updown` - Up + Down
    * `mud | MyUpDown | myupdown` - My + Up + Down
    * `p | Prog | prog` - Programming (Prog)
    * `s | SunFlag | sunflag` - SunFlag (turns the sun sensor on)
    * `f | Flag | flag` - Flag (turns the sun sensor off)
    * `su | StepUp | stepup` - StepUp (80-bit only, simulates the wheel)
    * `sd | StepDown | stepdown` - StepDown (80-bit only, simulates the wheel)
    * `fav | Favorite | favorite` - Favorite (80-bit only, on compatible motors)
    * `stop | Stop` - Stop (80-bit only, on compatible motors)
* `repeat` - Optional number of repeats to send. By default, ESPSomfy RTS sends 1 repeat (2 commands in total).
* `stepSize` - Optional number between 1 and 127 giving the size of the step command (80-bit only, on compatible motors).

`GET /shadeCommand?shadeId=1&command=up` - Moves the device to the fully open position.
`GET /shadeCommand?shadeId=1&target=50` - Moves the device to 50% closed.
`GET /shadeCommand?shadeId=1&command=prog&repeat=40` - Opens the motor's memory so that it can learn a remote.

If you include the command structure in the request body:

<details markdown="1">
<summary>JSON payload examples for the request</summary>

```json
{
  "shadeId":1,
  "command":"up",
  "repeat": 2
}
```
or...
```json
{
  "shadeId":1,
  "target":"35"
}
```

</details>

### Return { #shade-command-return }
JSON

Object of the target device


## GET /shades { #shades }
Returns a reference of all the devices set up.

| Parameter | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| None | JSON (Array) | **GET** | `8081` | `http://192.168.1.13:8081/shades` |


### Parameters { #shades-params }
None

### Return { #shades-return }
JSON

An array of device reference objects:

* `shadeType` - The type of device referenced

    * `0` - Roller shade
    * `1` - Blind
    * `2` - Drapery (left)
    * `3` - Awning
    * `4` - Shutter
    * `5` - Garage (1-button)
    * `6` - Garage (3-button)
    * `7` - Drapery (right)
    * `8` - Drapery (center)
    * `9` - Dry contact
    * `10` - Dry contact (2-button)
    * `11` - Gate (left)
    * `12` - Gate (center)
    * `13` - Gate (right)
    * `14` - Gate (1-button left)
    * `15` - Gate (1-button center)
    * `16` - Gate (1-button right)
* `tiltType` - The type of tilt mechanism associated with the motor
    * `0` - None
    * `1` - Separate tilt motor
    * `2` - Integrated tilt mechanism
    * `3` - Tilt only
    * `4` - Euro Tilt
* `myPos` - The percentage position of the favorite (-1 if not set)
* `myTiltPos` - The percentage tilt position of the favorite (-1 if not set)
* `position` - The device's current lift position
* `tiltPosition` - The slats' current tilt position
* `direction` - The direction the device is moving in
    * `-1` - The device is going up
    * `0` - The device is stopped
    * `1` - The device is going down
* `tiltDirection` - The direction the slats are moving in
    * `-1` - The slats are opening
    * `0` - The slats are stopped
    * `1` - The slats are closing
* `flags` - Bitmask for the sensor flags
    * `0x01` - The sun sensor is on
    * `0x04` - The sensor is in demo mode
    * `0x10` - It is windy
    * `0x20` - It is sunny
* `inGroup` - Whether the device is a member of a group (true if it is)
* `proto` - The protocol assigned to the motor
    * `0` - RTS
    * `1` - RTW
    * `2` - RTV
* `target` - The target lift position for the device [0-100]. If it is moving, this shows where it should stop. If it is stopped, this value equals `position`.
* `tiltTarget` - The target tilt position for the slats [0-100]. This is the final position of the slats once the movement is over.
* `linkedRemotes` - An array of the remotes linked to the device. It is empty when security is set and the request has no valid key (see [Security and API key](#security)).

<details markdown="1">
<summary>Return example</summary>

```json
[
  {
    "shadeId": 1,
    "name": "My Awning",
    "remoteAddress": 515021,
    "upTime": 10000,
    "downTime": 10000,
    "paired": true,
    "lastRollingCode": 25,
    "position": 0,
    "tiltPosition": 0,
    "tiltDirection": 0,
    "tiltTime": 7000,
    "stepSize": 100,
    "tiltTarget": 0,
    "target": 0,
    "myPos": 38,
    "myTiltPos": -1,
    "direction": 0,
    "tiltType": 0,
    "shadeType": 3,
    "bitLength": 56,
    "proto": 0,
    "flags": 0,
    "flipCommands": false,
    "flipPosition": false,
    "inGroup": true,
    "linkedRemotes": [
      {
        "remoteAddress": 4886592,
        "lastRollingCode": 1054
      }
    ]
  },
  {
    "shadeId": 2,
    "name": "My Blind",
    "remoteAddress": 515022,
    "upTime": 10000,
    "downTime": 10000,
    "paired": true,
    "lastRollingCode": 44,
    "position": 0,
    "tiltPosition": 0,
    "tiltDirection": 0,
    "tiltTime": 7000,
    "stepSize": 100,
    "tiltTarget": 0,
    "target": 0,
    "myPos": 63,
    "myTiltPos": 84,
    "direction": 0,
    "tiltType": 2,
    "shadeType": 1,
    "bitLength": 56,
    "proto": 0,
    "flags": 0,
    "flipCommands": false,
    "flipPosition": false,
    "inGroup": true,
    "linkedRemotes": [
      {
        "remoteAddress": 4886593,
        "lastRollingCode": 1357
      }
    ]
  },
  {
    "shadeId": 3,
    "name": "My Shutter",
    "remoteAddress": 515024,
    "upTime": 10000,
    "downTime": 10000,
    "paired": true,
    "lastRollingCode": 13,
    "position": 0,
    "tiltPosition": 0,
    "tiltDirection": 0,
    "tiltTime": 7000,
    "stepSize": 100,
    "tiltTarget": 0,
    "target": 0,
    "myPos": -1,
    "myTiltPos": -1,
    "direction": 0,
    "tiltType": 0,
    "shadeType": 4,
    "bitLength": 56,
    "proto": 0,
    "flags": 0,
    "flipCommands": false,
    "flipPosition": false,
    "inGroup": true,
    "linkedRemotes": [
      {
        "remoteAddress": 4886594,
        "lastRollingCode": 1315
      }
    ]
  },
  {
    "shadeId": 4,
    "name": "My Shade",
    "remoteAddress": 515025,
    "upTime": 10000,
    "downTime": 10000,
    "paired": true,
    "lastRollingCode": 4,
    "position": 32,
    "tiltPosition": 0,
    "tiltDirection": 0,
    "tiltTime": 7000,
    "stepSize": 100,
    "tiltTarget": 0,
    "target": 32,
    "myPos": -1,
    "myTiltPos": -1,
    "direction": 0,
    "tiltType": 0,
    "shadeType": 0,
    "bitLength": 56,
    "proto": 0,
    "flags": 0,
    "flipCommands": false,
    "flipPosition": false,
    "inGroup": false,
    "linkedRemotes": [
      {
        "remoteAddress": 4886595,
        "lastRollingCode": 14415
      }
    ]
  }
]
```

</details>


## GET|PUT|POST /tiltCommand { #tilt-command }
Tilts the slats of a blind.

| Parameter | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| `shadeId`, `command`, `target`, `repeat` | JSON | **GET** | `8081` | `http://192.168.1.13:8081/tiltCommand?shadeId=1&command=up` |


### Parameters { #tilt-command-params }

* `shadeId` - The identifier of the device to send the command to [1-30].
* `command` - Optional tilt command. You must provide either the target (`target`) or the command.
    * `m | My | my` - My (favorite position)
    * `u | Up | up` - Up (open the tilt)
    * `d | Down | down` - Down (close the tilt)
    * `su | StepUp | stepup` - StepUp (80-bit only, simulates the wheel)
    * `sd | StepDown | stepdown` - StepDown (80-bit only, simulates the wheel)
* `target` - Optional target for the slats' position [0-100].
* `repeat` - The number of repeats to send. ESPSomfy RTS sends 1 frame plus 1 repeat for a total of 2 frames.

`GET /tiltCommand?shadeId=1&command=up` - Tilts the slats to the open position.
`GET /tiltCommand?shadeId=1&command=my` - Moves the slats to the favorite position if they are still, or stops the movement if they are moving.
`GET /tiltCommand?shadeId=1&target=35` - Moves the slats' tilt to 35%.

### Return { #tilt-command-return }
JSON reference of the device.

## GET|PUT|POST /setPositions { #set-positions }
Sets the motor's recorded position without moving it. This is handy in situations where other sensors are used to identify the motor's final position. For example, if you have a tilt sensor on a garage door or a magnetic sensor on a gate, you can use this command to tell ESPSomfy RTS that the position is closed or open depending on the sensor's state.

### Parameters { #set-positions-params }

* `shadeId` - The identifier of the device to set the position for [1-30].
* `position` - Optional lift position from 0 to 100%.
* `tiltPosition` - Optional tilt position from 0 to 100%.

`GET /setPositions?shadeId=1&position=50` - Sets the lift position to 50%.
`GET /setPositions?shadeId=1&liftPosition=50` - Sets the lift position to 50%.

You can also send this information as a JSON payload.

<details markdown="1">
<summary>JSON payload example</summary>

You can leave out `position` or `tiltPosition`.

```json
{
   "shadeId": 1,
   "position": 50,
   "tiltPosition": 100
}
```
</details>

### Return { #set-positions-return }
JSON reference of the device.

## GET|PUT|POST /setSensor { #set-sensor }
Sends a sensor frame to the motor. These can be sent for a device or a group to simulate an Eolis (wind) or Sunis (sun) sensor. You can build your own wind or sun sensors and have the motor react to them. See the documentation of the Sunis Sun/Wind sensor.

For most motors, if you report wind, the device will retract for at least 2 minutes after the first calm signal is sent. If you tell the motor it is sunny, it will extend it 2 minutes after receiving this signal and retract it 20 minutes after the sunny condition ends. This works together with the "Sun Flag" setting on the motor; it only extends or retracts if this mode is on.

This works for groups as well as for devices, depending on whether you send the group's identifier or the device's.

| Available parameters | Return | Method | Port | Example URL |
| :--- | :--- | :--- | :--- | :--- |
| `shadeId` **OR** `groupId`, `sunny`, `windy` | JSON | **GET** | `8081` | `http://192.168.1.13:8081/setSensor?shadeId=1&windy=1` |

### Parameters { #set-sensor-params }

* `shadeId` - The identifier of the device to apply the sun or wind attributes to [1-30].
* `groupId` - The identifier of the group to apply the sun or wind attributes to [1-14].
* `sunny` - 1 for sunny, 0 for not sunny.
* `windy` - 1 for windy, 0 for calm.

`GET /setSensor?shadeId=1&windy=1` - Tells the device it is windy.
`GET /setSensor?groupId=1&windy=1` - Tells a group it is windy.
`GET /setSensor?shadeId=1&windy=0&sunny=1` - Tells the device it is sunny and the weather is calm.
`GET /setSensor?groupId=1&windy=0&sunny=1` - Tells a group it is sunny and the weather is calm.


You can also send this information through a JSON payload.

<details markdown="1">
<summary>JSON payload examples</summary>

Send either `groupId` or `shadeId`, with `sunny`, `windy` or both.

This example tells the motor that it is sunny and calm:

```json
{
   "shadeId": 1,
   "windy": 0,
   "sunny": 1
}
```
This one gives the same information to the group members:

```json
{
   "groupId": 1,
   "windy": 0,
   "sunny": 1
}
```
</details>


### Return { #set-sensor-return }
JSON reference of the device or group

---

**Related pages:** [MQTT](mqtt.md) · [Home Assistant](../../home-assistant/index.md)
