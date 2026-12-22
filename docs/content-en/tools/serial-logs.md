---
fr_source: dfe8394297e4
---

# Serial port logs

<img width="100%"  src="img/journaux-du-port-serie-1.jpg" />

While it runs, the controller writes a continuous commentary of what it does over the
**USB cable**: what it starts, which network it connects to, what the radio receives, and —
above all — what happened just before a crash. This stream is called the **serial port**, or
*serial monitor*.

It is the only witness still talking when the web interface no longer responds. This page
explains how to read it **without installing anything**, from a simple web page, then gives the
usual tools for those who already have them.

## When do you need it? { #when-needed }

Never day to day. You come to it in four situations:

- the controller **does not start**, or restarts in a loop;
- it does not **join the network**, or gets no IP address;
- it **crashes at random** and you are looking for what precedes the cut;
- you are asked for a log **to go with a bug report**.

!!! note "Note"

    For radio problems only — a motor that does not respond, a remote that is not recognized —
    the interface already has its own view, the **radio log**, far more readable. The serial
    port only brings something if the controller itself is unwell.

## What you need { #requirements }

| Item | Why | Common pitfall |
|---|---|---|
| A **computer** | reading is done over the cable | impossible from a phone |
| A **USB data cable** | it must carry a signal, not just power | many cables only charge: **first cause of failure** |
| The board's **USB-serial driver** | it is what makes the port appear | CP2102 or CH340 depending on the model |
| A **compatible browser** | Chrome, Edge, Brave, Opera, or Firefox from version 151 | Safari cannot talk to the serial port |

Nothing else: no account, no software to install.

!!! note "Note"

    The communication **speed** is **115,200 baud**. It is the firmware's, and it is the one the
    page uses by default — you have nothing to set. Remember it all the same: with another tool,
    a wrong speed does not give an error, it gives **unreadable characters**.

---

## The simple method: web.esphome.io { #simple-method }

!!! tip "The web installer's console"

    The [ESPSomfy-RTS web installer](web-installer.md#logs) has its own serial console, with the
    same commands. web.esphome.io remains useful if that installer does not detect your board.

!!! important "Important"

    **Why a page from ESPHome, which is another firmware?** Because its serial console is
    **generic**: it opens the USB port and shows what comes out of it, whatever firmware is
    running on the other end. We are **not** going to install ESPHome, only borrow its reading
    window.

!!! danger "Warning"

    On this page, **two buttons must never be touched**:

    | Button | What it really does |
    |---|---|
    | **Prepare for first use** (blue button, rocket icon) | erases the chip and installs ESPHome on it |
    | **Install** (up-arrow icon) | writes another firmware in place of yours |

    In both cases, ESPSomfy-RTS, your configuration **and your pairings** disappear. We will
    only use the **Logs** button.

### 1. Plug in the controller { #plug-in }

Connect it to the computer with the USB cable. It can stay powered and run normally: reading the
serial port does not interrupt it.

### 2. Open the page and connect { #connect }

Go to **[web.esphome.io](https://web.esphome.io)**. A card titled **ESP Device** shows, marked
**Not connected**, with a **Connect** button.

!!! note "Note"

    The page follows your browser's language. The labels quoted here and the screenshot below are
    those of the English version.

Click it. A small window opens, listing your computer's serial ports. This window comes **from the
browser**, not from the site: it is the browser asking your permission to access the hardware.
Choose your controller, then **Connect**.

<img height="500" src="img/journaux-du-port-serie-2-clair.webp#only-light" /><img height="500" src="img/journaux-du-port-serie-2-sombre.webp#only-dark" />

!!! tip "Tip"

    **No port in the list?** Four causes, in order of frequency:

    1. the cable only carries power — try another one, this is the most frequent case;
    2. the USB-serial driver is not installed (the page itself offers the CP2102, CH340, CH9102 links);
    3. the browser does not handle the serial port (Safari, or a Firefox older than 151);
    4. the controller was plugged in **after** the window opened — close it and start again.

### 3. Open the logs { #open-logs }

Once connected, the card turns green and shows **Connected**. A row of buttons replaces the
connect button: a large blue button, then three small icons, then disconnect.

The one you need is **the second of these three icons, the one shaped like a page of text**. Its
tooltip, on hover, says **Logs** — hover over it to be sure rather than counting positions. It is
the only button of this card you need.

### 4. Read { #read }

A black window opens, first shows *"Waiting for serial port…"*, then the lines come in as they
go, timestamped.

As the controller was already running, you land **in the middle** of what it is saying. To see
the startup from the very first line — that is almost always where the answer lies — click
**Reset Device**: it restarts without being unplugged, and you watch its complete boot.

Four commands, at the top right of the window:

| Command | Effect |
|---|---|
| **Reset Device** | restarts it to see the startup from the beginning |
| **Download Logs** | saves everything shown to a text file |
| **Clear** | empties the display, without touching the controller |
| **Stop** / **Start** | pauses reading, then resumes it |

To attach a log to a report, the right gesture is: **Reset Device**, let it run until the problem
reproduces, then **Download Logs**.

### 5. Close { #close }

Click **Disconnect** when you are done.

!!! warning "Warning"

    **The serial port cannot be shared.** As long as this console is open, no other tool can read
    the port — and above all, **no firmware installation is possible**. An installer that answers
    "port busy" is almost always trying to tell you that a console was left open in another tab.

---

## When nothing shows { #nothing-shows }

| What you see | Most likely cause | What to do |
|---|---|---|
| No port offered | power-only cable, or missing driver | change the cable, then install the driver |
| "Failed to open serial port" | another console, an IDE or an installer already holds the port | close the other window, unplug/replug if needed |
| The window stays empty | the controller only talks when it has something to say | click **Reset Device**: a startup always talks |
| Unreadable characters | wrong speed, or board left in write mode | check 115,200 baud; unplug then replug the controller |
| Text, then nothing more, while the controller is running | reading was paused | click **Start** |

---

## For advanced users { #advanced }

All the tools below read exactly the same stream. The choice is a matter of habit — with one
exception: **only one program at a time** can open the port.

### VS Code { #vs-code }

Two paths, depending on what you have installed:

- **PlatformIO extension** — the plug icon in the status bar opens the monitor on the detected
    port. The speed is read from `platformio.ini` (`monitor_speed = 115200`), so nothing to set.
    On the command line: `pio device monitor -b 115200` (and `pio device list` to find the port's
    name);
- **Serial Monitor extension** (published by Microsoft) — a panel next to the terminal: choose
    the port, set **115200**, then *Start Monitoring*. Lighter if you do not build the firmware
    yourself.

### Arduino IDE { #arduino-ide }

**Tools → Port** to choose the controller, then **Tools → Serial Monitor**. In the window, set the
speed at the bottom right to **115200 baud**. This is the reflex to have: by default the IDE
offers 9,600, which only produces gibberish.

### On the command line { #command-line }

| System | Command |
|---|---|
| Linux | `tio -b 115200 /dev/ttyUSB0` (quit: `Ctrl+T` then `q`) |
| Linux | `screen /dev/ttyUSB0 115200` (quit: `Ctrl+A` then `K`) |
| Linux | `minicom -D /dev/ttyUSB0 -b 115200` |
| macOS | `screen /dev/cu.usbserial-0001 115200` |
| Windows | **PuTTY**, in *Serial* mode: `COM3`, speed `115200` |
| Anywhere | `pio device monitor -b 115200` if PlatformIO is installed |

**On Linux**, if the port exists but access is denied, it is a matter of permissions: your account
must belong to the group that owns the port — `dialout` on Debian and Ubuntu, `uucp` on Arch.

```bash
sudo usermod -aG dialout $USER
```

You have to **log out and log back in** for this change to take effect.

!!! tip "Tip"

    **To keep a log in a file**, prefer the tool's recording feature (`tio -l`, or the
    **Download** button of the web consoles) to a terminal redirect: several monitors — including
    PlatformIO's — **refuse to work** as soon as their output is no longer a real terminal, and
    you lose precisely the trace you wanted to keep.

---

## Before publishing a log { #before-publishing }

A log is plain text, and it describes your installation. **No password appears in it** — the
firmware replaces them with asterisks — but you will find:

- the **name of your Wi-Fi network**, and those of neighboring networks;
- the **IP and MAC addresses** of your installation;
- the **radio addresses** of your devices and remotes.

Nothing dangerous in itself, but read the file again before attaching it to a public message, and
replace what you do not want to publish. A partly redacted log remains perfectly usable for a
diagnosis.

!!! note "Note"

    All of this happens **between your browser and the USB cable**. Neither the ESPHome page nor
    the project's send anything to a server: nothing leaves your computer until you publish the
    file yourself.
