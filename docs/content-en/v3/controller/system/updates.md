---
fr_source: 33f3eb6bc096
---

# Firmware updates

Updates are done from the **Updates** tab of the **Controller › System** page — see
[System](index.md#update). It shows where your controller stands and lets you start an update.

## The "Installed version" tile { #installed-version }

The tile shows the installed version number in large type, then a **state** line:

| State | What the tile shows |
|---|---|
| **Your system is up to date** | nothing to do; the time of the last check follows (*checked 5 min ago*) |
| **Update available** | the installed version, an arrow, then the version offered; a **release notes** link opens its text, and an `Install v3.0.1` button starts the installation |
| **Automatic check disabled** | **Notify me of updates** is on `No` in the **Automatic check** tile (see [System](index.md#update)): no check is made when the interface opens, only `Check now` starts one |
| **Unable to check** | this browser cannot reach the catalog of versions published online |

When an update is available, it is also announced **outside this page**:

* a *v3.0.1 available* notification, with `Later` and `View`. It does not come back for the same
    version once either button has been touched, in this browser;
* an **Update available** box at the bottom of the sidebar (in the menu on a phone), with a
    `View` button; with the bar collapsed, only its icon remains, marked with a red dot;
* on a phone, a red dot on the menu button and on the menu's **System** entry.

Everything disappears as soon as the controller is up to date.

Two paths let you update:

* **Online**, in the **Installed version** tile: the install button when a version is available,
    or the **Choose another version** line. The controller is updated with a version published by
    the project. This is the recommended path. See [Online update](#online);
* **By hand**, in the **Manual installation** tile: **Install from a file**, when you send a file
    yourself, for example if the browser you use has no Internet. See [Manual update](#manual).

In both cases, a **backup** of the current configuration is offered automatically before the
installation starts, except from a phone or a tablet, where downloading a file is less handy:
then make it yourself from the [Backup](index.md#backup) tab.

The web interface is **built into the firmware**: there is **only one file** to install, and the
interface is updated at the same time. Your devices, groups, rooms, schedules, etc. are **never
rewritten** by an update.

!!! warning "Warning"

    Once started, the installation can **no longer be interrupted** before it ends: no Cancel
    button is offered during writing, because there is nothing left to cancel on the controller
    side anyway. Keep it powered until the end.

## Online update (recommended) { #online }

**Choose another version** opens the **Software update** window, which lists the versions
published by the project. Only those that exist **for your board** and for your controller's
**partition table** are offered.

![Software update window](v3/img/systeme-fen-github){ .on-glb }

!!! info "Internet access is needed, but from your browser"

    Checking, downloading the version and reading its notes are done from **the browser** of the
    computer or phone with which you open the interface: it fetches the files published by the
    project on its site (GitHub Pages), then sends them to the controller on your local network.
    **The controller itself no longer connects to GitHub directly since v3.0.0.**

    So this browser must have **access to the Internet *and* to the controller at the same
    time**. This is not the case, for example, when your phone is connected to the controller's
    [fallback access point](../../../help/access-point.md), which has no Internet. The tile then
    shows **Unable to check**: go through [installing from a file](#manual).

| Type | Tag / Name | Recommended use |
| :--- | :--- | :--- |
| **Stable** | `vX.Y.Z` | Official, tested for everyday use. |
| **Pre-release** | `vX.Y.Z-beta.N`, `vX.Y.Z-rc.N` | To try fixes before the official release. |

The online list keeps the **last five stable versions**, the **last three pre-releases** and the
development build. It is not limited to newer versions: going back to an earlier version is
offered too (without going below v3.0.0), and the confirmation window then flags it as a
rollback. Reinstalling the version already in place is also possible: its tile carries the
**Installed** badge and the button then reads `Reinstall`. The most recent stable version carries
the **Latest** badge.

The "update available" reminder depends on what is installed:

| Installed version | Reminder for |
| :--- | :--- |
| **Stable** or **development** | a more recent stable version |
| **Pre-release** (beta, rc) | a more recent pre-release or stable version |

A pre-release ranks before the final version of the same number (`beta` < `rc` < final): a
controller on `v3.0.0-beta.1` is therefore told when `v3.0.0` comes out.

The notes of the chosen version show below the versions; `Read the announcement on GitHub` opens
the release page. They are published with the catalog. On a phone, touching the notes opens them
in a panel, full size. When an update is available, the link in the **Installed version** tile
opens the notes of the version offered in a side panel.

![Release notes panel](v3/img/systeme-fen-notes){ .on-glb }

### Production or Developer channel { #channel }

In the window's left column, the **Channel** choice offers two lists (on a phone, in the ⋮ menu at
the top of the window):

![Channel choice](v3/img/systeme-fen-canal){ .on-glb }

| Channel | What the list offers |
| :--- | :--- |
| `Production` | **stable** versions only |
| `Developer` | in addition, the **pre-releases** and, at the top, the **latest development build**, built automatically |

The window opens on the installed version's channel: `Production` for a stable version,
`Developer` for a pre-release or a development build, without confirmation. Then installing a
stable version brings the controller back to `Production`.

The channel is **never remembered**. Switching from `Production` to `Developer` asks for **a
confirmation every time**, because these versions can make the controller unusable and require a
**reflash over USB**: you alone take responsibility for it. If no pre-release or development
build exists for your controller, a message tells you. A development build has no number
comparable to the others: it offers neither reinstall nor rollback.

!!! warning "A development build is not a pre-release"

    | | **Pre-release** (`vX.Y.Z-beta.N`, `-rc.N`) | **Development** |
    | :--- | :--- | :--- |
    | **Origin** | a version **published** in the repository, meant to be tried before the official release | an **automatic build** of the most recent code, redone at each firmware change |
    | **Testing** | not fully tested, but **identified and announced** with its release notes | **never tested**: it can contain work in progress |
    | **Identifier** | a version number with the `-beta.N` or `-rc.N` suffix | the base version followed by the **short commit code** |
    | **Where to find it** | `Developer` channel | `Developer` channel, at the top of the list |
    | **Warning** | "pre-released beta version that has not been fully tested" | "Untested development build: back up your configuration before installing." |
    | **Release notes** | the release page | the notes published with this development build |

    A pre-release is a **milestone you can follow**: it stays online and carries a number. The
    development build is a **moving snapshot** of the work in progress: it changes with each new
    build, and it is only useful to try a specific fix or help with testing. **Back up your
    configuration before installing it**, and prefer Stable for everyday use.

!!! important "Important"

    **Take the time to read the release notes before installing.** An update is not limited to
    quiet fixes: it can rename, move or change the default behavior of a setting you already use.
    Skipping this reading means risking discovering the change afterwards, once a device or a
    setting looks different from what you expected, without knowing why.

A warning banner also shows if the selected version is a pre-release or a development build.

### How the installation goes { #install-steps }

After clicking **Update**, a window asks you to confirm. Its text changes with the case: update,
**reinstall**, or **rollback** — the latter reminds you that the configuration will be read by
an older firmware, and that you must have downloaded the backup.

If you are on a computer, the backup is downloaded at this point. The installation then follows
**three steps**, with a single progress bar that starts again from zero at each one:

| Step | What happens |
| :--- | :--- |
| **1. Download** | the browser fetches your board's image and checks its size |
| **2. Installation** | the controller restarts on the [rescue firmware](rescue-firmware.md), which receives the image and writes it |
| **3. Restart** | the controller restarts on the new version; the bar gives way to a waiting message |

![Installation screen](v3/img/systeme-fen-installation){ .on-glb }

At step 3, the interface waits for the controller to come back, then **sends the active
language's pack again**, because the labels of a downloaded language may no longer match the new
version. The original language does not need this: it is built into the firmware. If sending it
again fails, a message says so: the pack can then be reinstalled from
[Manage languages](../preferences/languages.md). The installation ends with a success message,
and the page reloads on its own.

If the installed version brings another [rescue firmware](rescue-firmware.md#update), the
interface sends it too, just before that message ("Updating the rescue firmware…").

!!! note "What the controller checks, and how it protects itself"

    * **Fingerprint**: the browser sends its SHA-256 fingerprint with the image, read from the
      online list. The controller recalculates it during writing and **refuses** to make the image
      bootable if they differ.
    * **Compatibility**: the image carries a marker that indicates the partition table it was
      built for. The controller refuses an image that does not match its own.
    * **Rescue firmware**: the image is received and written by the
      [rescue firmware](rescue-firmware.md), a separate program that the installation never
      touches. If sending is cut off or the image refused, the controller stays on the rescue
      firmware, ready for a new attempt.
    * **Automatic rollback**: the new version is only considered valid after **60 seconds** of
      operation with access possible (network or access point). If it crashes before, the
      controller **goes back to the rescue firmware**, from which a version can be reinstalled.
    * **Safeguard**: if the controller does not respond within **three minutes** after sending,
      the window unlocks and shows an error, instead of staying stuck.

## Manual update (local file) { #manual }

Useful when the browser cannot reach the online list, or to install a version that is no longer
listed. **Install from a file** opens the **Manual update** window: you drop the **Firmware** file
there, the controller's complete program — radio, network, MQTT, schedules, and the web interface
it contains.

![Manual update window](v3/img/systeme-fen-manuelle){ .on-glb }

!!! note "There is no more \"Littlefs / application\" file"

    In the original firmware (rstrouse) and in the last v2.x.x versions, the web interface was a
    second file, called **"Application"** or **"LittleFs"**, to upload separately. This is no
    longer the case: the interface is **compiled into the firmware**.

The file can be found on the project's [Releases](https://github.com/xkain/ESPSomfy-RTS/releases)
page. A direct link is provided in the window.

### Recognizing the right file { #right-file }

Each GitHub release contains several files, one per board/chip — better make sure you have the
right one before uploading. The interface itself shows and highlights the name expected for your
controller, but here is how it is built:

```
ESPSomfyRTS_[1: vX.X.X]_ota_[2: board][3: suffix].bin
```

1. **Version** — for example `v3.0.1`.
2. **Board** — the chip detected: `esp32`, `esp32psram` (original ESP32 with PSRAM), `esp32s3`,
    `esp32c3` or `esp32c6`.
3. **Suffix** *(absent on a common generic board)* — a technical variant (e.g. flash size) for
    some boards that come in several versions.

> Example: `ESPSomfyRTS_v3.0.1_ota_esp32.bin`

!!! note "The other files of a release"

    A release also contains files that **are not used for updating** and that this window
    refuses:

    * `ESPSomfyRTS_vX.X.X_factory_….zip`: the complete images of the
      [Web Installer](../../../tools/web-installer.md), for a first installation over USB;
    * `installer_vX.X.X_fs_<language>_4mb.zip`, with their index `installer_vX.X.X_fs_langs.json`:
      the language images that the Web Installer writes after the firmware when you choose a
      language;
    * `symbols_vX.X.X_elf.zip`: what is needed to decode a crash recorded in the Troubleshooting
      tab;
    * `translation_vX.X.X_<code>.json.gz`: the language packs, to import by hand.

    The `ESPSomfyRTS_vX.X.X_rescue_<board>.bin` file is accepted too: it only replaces the
    [rescue firmware](rescue-firmware.md#update), without touching the main firmware.

    To update the firmware, the `_ota_` file is the one you need.

### Checks before sending { #checks }

Several checks block an incompatible upload before it even goes out:

* the name must start with `ESPSomfyRTS_` and end in `.bin`;
* a `SomfyController...` file (old v2.x.x naming) is recognized and refused with an explicit
    message;
* the file's **content** is checked too: it must carry the marker of the controller's partition
    table. A v2.x.x file renamed to the v3 format would not pass this second check either. This
    case (a major version change) is precisely the one the
    [Web Installer](../../../tools/web-installer.md) covers.

Unlike the online update, no fingerprint is provided: only this marker is checked. The
controller's protections (writing by the [rescue firmware](rescue-firmware.md), validation after
60 seconds, automatic rollback) stay identical.

There is a single progress bar; once the transfer is finished and validated, the controller
restarts and a waiting message stays shown until it comes back. The page then reloads on its own.
Unlike the online update, the **language pack is not sent again**: if interface labels seem to be
missing after the installation, reinstall it from [Manage languages](../preferences/languages.md).
