---
fr_source: 86ddda9db0b7
---

# Backups and updates

The integration keeps a copy of the controller's configuration in Home Assistant, and installs the
new versions of its firmware.

## The controller's buttons { #buttons }

Three buttons in the configuration category are on the ESPSomfy-RTS controller's page in Home
Assistant:

| Button | Effect |
| :--- | :--- |
| `Backup` | copies the controller's configuration into Home Assistant |
| `Download backup` | makes a new backup, then shows a notification with a link to download it |
| `Restart` | restarts the controller; from firmware v2.3.0 |

The `Download backup` notification, titled **Backup of &lt;controller&gt;**, says: *"Download:
&lt;link&gt;. The link is valid for 10 minutes; the file restores from the device's own
interface."*

## The kept backups { #files }

Each backup is a file stored in Home Assistant's configuration:

```text
<config>/ESPSomfyRTS_<serverId>/YYYY-MM-DDTHH_MM_SS.backup
```

`<serverId>` is the controller's identifier, the date and time are Home Assistant's. The **5 most
recent** are kept; older ones are deleted by themselves at each new backup.

The **Last backup** diagnostic sensor gives the date of the most recent one; its `count` attribute
the number of files kept.

To delete files without touching the controller, the `espsomfy_rts_enhanced.delete_backups` action
(**Delete backups**) targets the `Backup` or `Download backup` button; its `keep` field (**Keep**)
is the number of recent backups to keep, **0** deletes them all. The panel also lets you download
or delete each file, see [Backups](panel.md#backups).

## Automatic backup { #automatic }

In the [panel](panel.md#backups)'s **Backups** tab, turn on **Automatic backup**, then choose the
**Days** and the **Time** (Home Assistant's time, 03:00 by default).

At the set time, the backup waits if:

* the controller is disconnected;
* a device is moving;
* a firmware update is in progress.

It then tries again **every 2 minutes** and gives up after **one hour**, with a warning in the Home
Assistant log. The same goes if the controller refuses the backup.

### In Home Assistant's backups { #ha-backup }

The `ESPSomfyRTS_<serverId>` folder is part of the configuration: a Home Assistant backup takes it
along. Just before, the integration makes a fresh backup of each controller. If a controller does
not answer within 20 seconds, is disconnected or has a device moving, the previous copy is taken
instead, with a warning in the log.

## Restoring { #restore }

Restoring is not done from Home Assistant: download the file, then restore it in the controller's
interface, see [Backup](../v3/controller/system/index.md#backup).

## Updating the firmware { #updates }

The **ESP32 Firmware** update entity (configuration category) compares the installed version with
the latest one published for your board. It behaves like any Home Assistant update: it shows in
**Settings** › **Updates** when a version is available, with its release notes and a box to make a
backup before installing.

!!! note "New version lookup"

    The entity only offers a version if the controller has **New version lookup** turned on in its
    [System](../v3/controller/system/index.md#update) page. Without this setting, it stays in the
    **Unknown** state and offers nothing to install.

| Item | Behavior |
| :--- | :--- |
| **Check** | the catalog of versions is read again every 6 hours, and when the controller announces its state |
| **Version offered** | the most recent one built for your board and its partition table |
| **Developer channel** | turned on in the [options](installation.md#options) or the [panel](panel.md#device-tab), it also offers the latest development build |
| **Release notes** | preceded by a reminder: this firmware is a project separate from the integration, with its own version numbers |
| **Backup before installing** | if the box is ticked and the backup fails, the update is cancelled |

!!! note "Firmware and integration"

    Updating the controller's firmware does not update the integration, and the other way round:
    the integration is updated through the Marketplace.

### How it goes { #how-it-goes }

With a recent firmware, the controller no longer downloads anything itself: Home Assistant fetches
the image, checks it, then sends it. The progress shown follows these steps:

| Progress | Step |
| :--- | :--- |
| 0 to 40 % | download of the image by Home Assistant, then check of its size and checksum |
| 40 to 45 % | restart of the controller on its [rescue firmware](../v3/controller/system/rescue-firmware.md), when the installed firmware announces it |
| 45 to 90 % | sending the image to the controller |
| 90 to 97 % | waiting for the restart on the new version |
| 97 to 100 % | update of the languages installed on the controller, then of the rescue firmware if the version brings another one |

A failure on the languages or on the rescue firmware does not cancel the update: the old rescue
firmware stays in place and still works.

With an older firmware, it is the controller that downloads the new version itself: installation is
then only offered if it has Internet access itself.

### Error messages { #errors }

| Message | Cause |
| :--- | :--- |
| *No &lt;version&gt; image for device &lt;board&gt; (partition layout &lt;layout&gt;)* | this version is not published for your board |
| *Firmware download failed: HTTP &lt;code&gt;* | the publishing server refused the download |
| *Firmware download truncated: &lt;received&gt;/&lt;expected&gt; bytes* | download interrupted |
| *Downloaded firmware does not match its published checksum* | damaged file: nothing is sent to the controller |
| *Device unreachable at &lt;address&gt;* | the controller does not answer |
| *Firmware upload to &lt;address&gt; interrupted: &lt;error&gt;* | the connection was cut during the upload |
| *Device refused the firmware (HTTP &lt;code&gt;): &lt;detail&gt;* | the controller rejected the image |
| *The rescue firmware is missing on the device at &lt;address&gt;: reinstall it with the Reinstall button of its Firmware Space tile* | see [Version and update](../v3/controller/system/rescue-firmware.md#update) |
| *The device at &lt;address&gt; did not answer on its rescue firmware; it returns to its main firmware by itself after 10 minutes* | the rescue firmware did not answer in time |
| *Device did not answer within 3 minutes after the update; check it at &lt;address&gt;* | the controller did not come back after the installation |
| *Device restarted on &lt;running version&gt; instead of &lt;version&gt; (rolled back?)* | the new version was not validated and the controller went back to the old one |
| *Configuration backup failed, update cancelled* | backup before installing impossible |
| *No firmware version to install* | no version available |
| *Firmware update failed: &lt;error&gt;* | other error, detailed in the log |

After an interrupted or refused upload that went through the rescue firmware, the integration
sends the controller back to its firmware in place.
