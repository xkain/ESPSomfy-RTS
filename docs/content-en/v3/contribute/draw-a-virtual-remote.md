---
fr_source: 91826655d615
---

# Draw a virtual remote

The [virtual remote](../dashboard/virtual-remote.md) of a device or a group takes on the look of a
real remote: a **shell**. Each shell is an SVG drawing in which some shapes are buttons, and a JSON
file that says what each button does. The project publishes an online catalog of them, where the
interface fetches them; you can add yours.

A shell matches **one radio address**: it has no channel selector. A multi-channel remote is drawn
like a single-channel one.

## The files { #files }

A shell is a folder of `remotes/src/`, named after its identifier:

```
remotes/
├── src/
│   └── telis-1-rts/
│       ├── remote.json      metadata and keys
│       └── remote.svg       the drawing
├── telis-1-rts.json         produced by the script, do not edit
└── manifest.json            produced by the script, do not edit
```

Take an existing shell as a model: `situo-1-rts` (four buttons), `telis-1-rts` (with the sun
switch), `telis-4-modulis` (wheel), `situo-1-variation-rts` (ring wheel), `keygo-rts` (a single
button, for doors and gates), `smoove-origin-rts` and `centralis-uno-rts` (wall-mounted, with
`shadow`).

## `remote.json` { #remote-json }

```json
{
  "contract": 1,
  "id": "telis-1-rts",
  "name": "Telis 1 RTS",
  "height": 420,
  "fits": { "bits": [56, 80], "group": true },
  "keys": [
    { "key": "up",   "cmd": "up",   "does": "press" },
    { "key": "my",   "cmd": "my",   "does": "press" },
    { "key": "down", "cmd": "down", "does": "press" },
    { "key": "prog", "cmd": "Prog", "does": "press" },
    { "key": "sun",  "does": "switch", "on": "SunFlag", "off": "Flag",
      "state": "sunFlag", "when": "sunSensor" }
  ],
  "author": "ESPSomfy-RTS",
  "version": "1.0.0"
}
```

| Field | Required | Content |
|---|---|---|
| `contract` | yes | `1`, the format version |
| `id` | yes | identical to the folder name: lowercase letters, digits and `-`, 32 characters at most |
| `name` | no, but expected | the name shown: *Looks like: Telis 1 RTS*. If missing, the interface shows the `id` |
| `author`, `version` | no | taken into the catalog |
| `height` | no | height of the drawing; the real size comes from the SVG's `viewBox` |
| `fits` | no | which devices the shell suits, see below |
| `shadow` | no | `"wall"` for a wall-mounted remote: shorter shadow |
| `keys` | no, but expected | the buttons, see below. Without them, the shell is just a drawing |

### `fits`: what the shell suits { #fits }

The shell picker only offers those that suit the device or the group.

| Key | Content |
|---|---|
| `bits` | frame length: `[56]`, `[80]` or `[56, 80]` |
| `types` | numbers of the allowed [device types](../home/devices/create.md#types), from 0 to 16 (table below). If missing: all |
| `group` | `false`: the shell is not offered for a group |

| No. | Type | No. | Type |
|---|---|---|---|
| 0 | Roller shade | 9 | Switch (1 button) |
| 1 | Blind | 10 | Switch (2 buttons) |
| 2 | Curtain (left) | 11 | Sliding gate (left) |
| 3 | Awning | 12 | Swing gate |
| 4 | Shutter | 13 | Sliding gate (right) |
| 5 | Garage (1-button) | 14 | Sliding gate (1-button left) |
| 6 | Garage (3-button) | 15 | Swing gate (1-button) |
| 7 | Curtain (right) | 16 | Sliding gate (1-button right) |
| 8 | Curtain (center) | | |

One rule is added, whatever `fits` says: a shell that has a `toggle` button only goes to
**single-button** devices (types 5, 9, 14, 15 and 16), and a shell that has `up` or `down` never
goes to those.

### `keys`: the buttons { #keys }

Each entry links a shape of the drawing (`key`, the value of its `data-key`) to a behavior
(`does`).

| `does` | Fields | What the button does |
|---|---|---|
| `press` | `cmd`: `up`, `down`, `my`, `toggle`, `stop`, `favorite` or `Prog` | sends the command, repeated as long as the button stays pressed. `Prog` only goes out after a one-second press |
| `switch` | `on`: `SunFlag`, `off`: `Flag`, `state`: `sunFlag` | the sun switch: toggles at each press, and shows the device's real state |
| `wheel` | `up`, `down` (optional, `StepUp` and `StepDown` by default), `axis`: `"x"` for a ring wheel | one step command per notch: mouse wheel, drag, touching one half, keyboard arrows |

A button can carry a `when` condition: it is only drawn if the device lends itself to it.

| `when` | Button drawn if |
|---|---|
| `sunSensor` | the device has a sun sensor |
| `tiltMy` | the device has a favorite tilt position |
| `bits80` | the device transmits 80-bit frames |

The button names, read by screen readers, come from the command: you have nothing to translate.

## `remote.svg` { #remote-svg }

A single root `<svg>` element, with a `viewBox`. The shell is shown at the size of its `viewBox`,
in pixels.

### The markers { #markers }

| Marker | Where | Effect |
|---|---|---|
| `data-key="up"` | a shape or a `<g>` | the button's clickable area; the value points to an entry of `keys` |
| `data-press=""` | inside a button | only visible during the press: a halo, a shadow |
| `data-led=""` | a shape | the indicator light: it lights up for less than a second at each press, preview included, and stays red as long as the radio is off |
| `data-knob=""` `data-travel="36"` | inside a `switch` button | the switch's moving part, shifted 36 px to the right when it is active |
| `data-ribs=""` | inside a `wheel` button | the ribs, which scroll at each notch (or turn by 15°, with `axis: "x"`). Clip them with a `clipPath` |

Markers without a value are written `=""`: the file is XML.

A transparent area is only clickable if it is painted: `fill="#000" fill-opacity="0"`.

Excerpt from the Telis 1, the sun switch:

```xml
<g data-key="sun">
  <path d="…" fill="url(#trk)"/>
  <g data-knob="" data-travel="36">
    <path d="…" fill="#000" fill-opacity=".18"/>
    …
  </g>
</g>
```

### What is allowed { #allowed }

For security, a drawing can contain neither code nor style. The project's script and the browser
apply the same list of elements and attributes, and the browser ignores a faulty shell.

| Allowed | Elements `svg`, `defs`, `g`, `path`, `rect`, `circle`, `ellipse`, `line`, `polyline`, `polygon`, `linearGradient`, `radialGradient`, `stop`, `pattern`, `clipPath`, `mask`, `use`; the geometry, fill, stroke, gradient and clipping attributes |
|---|---|
| **Forbidden** | `<text>`, `<style>`, `<script>`, `<image>`, `filter`; the `class`, `style`, `on…` and `xlink:href` attributes (write `href`); any link that is not an anchor in the same file (`href="#id"`, `url(#id)`) |

* **No text**: "my", "PROG" or an arrow are drawn as paths. Convert the text to paths in your
  editor (Inkscape: *Path › Object to Path*).
* The `id`s can be short: they are made unique when displayed.
* `var(--color-accent)` takes the interface's accent color, for a halo for example.
* Clean up your editor's export: it often adds refused attributes (`style`, `inkscape:…`,
  `sodipodi:…`).

### Brands and appearance { #brands }

The shells are **drawings inspired** by commercial remotes: faithful shapes, proportions and
colors, but **no logo or brand name** on the drawing. The name shows as *Looks like: …*, and the
interface reminds you that the brands mentioned belong to their owners.

## Build and check { #build }

From the repository root:

```bash
python3 tools/remotes/build_remote_packs.py
```

For each shell, the script:

* checks the `id`, the `contract` and the folder name;
* checks the SVG: allowed elements and attributes, internal links only;
* checks the buttons **in both directions**: each `data-key` has its entry in `keys`, each entry
  of `keys` is drawn;
* measures the compressed shell: **16 KB at most**;
* writes `remotes/<id>.json` and regenerates `remotes/manifest.json`.

It shows the size of each shell, or its errors. The project's shells are under 3 KB compressed.
Keep it lean: the controller keeps all the shells in use within **24 KB**.

## Try it on your controller { #try }

The `remotes/<id>.json` file produced by the script can be tried on your controller before any
proposal:

1. open a device's page, **Settings** tab, **Virtual remote** tile, then `Change`; or, in the
   virtual remote, `Change remote`;
2. in the **Choose the remote** window, **From a file** section, choose your file;
3. your shell is added to the list if it suits the device (see [`fits`](#fits)); otherwise, its
   name shows in the *Not suitable: …* note. It is shown large: **try its buttons**, nothing is
   transmitted until you have chosen. In this preview, only the `sunSensor` condition is applied:
   a button subject to `tiltMy` or `bits80` does not show there;
4. `Install and choose` installs it on the controller and assigns it to the device: you find it in
   its virtual remote, this time transmitting for real.

The browser checks less than the script: it does not require a `viewBox`, does not flag a `keys`
entry missing from the drawing and does not apply the 16 KB limit. A shell accepted in the trial
must therefore still pass the script before being proposed. A refused file shows *Remote file
rejected:* followed by the reason, for example `attribute style`. An `id` already taken by a
catalog or built-in shell is refused: to rework a project shell, try it under another `id`.

## Propose your shell to the project { #propose }

In your *pull request* (see [Contribute](index.md#propose)), attach:

* the `remotes/src/<id>/` folder;
* `remotes/<id>.json` and `remotes/manifest.json`, as the script produced them;
* a photo of the real remote, to judge the likeness.

The interface reads the catalog directly from the repository's `main` branch: as soon as the
shell is merged there, it shows up in the shell picker of every controller, without a firmware
update.

## Related pages { #related }

* [Virtual remote](../dashboard/virtual-remote.md)
* [Contribute](index.md)
