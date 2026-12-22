# data-dev/js/

Sources of the web UI script. `tools/build_data_image.py` concatenates these files, in the order
of `JS_CHUNKS`, into one `index.js` that is minified, gzipped and compiled into the firmware. This
folder itself is never shipped.

## One global scope

The chunks are plain scripts, not modules: everything declared at the top level of one file is
visible in all the others. Order matters only for code that runs while the file loads; a function
may call one defined in a later chunk.

A new file must be added to `JS_CHUNKS`, otherwise the build stops.

## Who does what

| File | Global(s) | Role |
|---|---|---|
| `00-bootstrap.js` | `hst`, `baseUrl`, `isDevHost`, `LANG`, `get()`, catalogue and doc URLs | constants loaded first; dev mode |
| `10-core-utils.js` | `tr()`, `trOr()`, `escHtml()`, `deviceFetch()`, `getJSON()`/`putJSON()`, `loadLang()` | i18n, HTTP helpers, sun and uptime maths, language packs relayed by the browser |
| `20-shell.js` | `init()`, `bindNavigation()`, `watchDirty()`, `genModalShell()`, `closeOverlay()` | WebSocket, navigation and URL routes, overlays, unsaved-changes tracking |
| `30-ui-binder.js` | `ui` (`UIBinder`) | binding between forms and JSON, toasts, messages |
| `35-security.js` | `security` | PIN / password session, `loginContext`, API key |
| `40-general.js` | `general` | Preferences, languages, Security page, geolocation |
| `50-wifi.js` | `wifi` | Network page: Wi-Fi, Ethernet, access point |
| `60-onboarding.js` | `onboarding` | first connection wizard (network, then language) |
| `70-somfy.js` | `somfy` | devices, groups, rooms, repeaters, radio, dashboard |
| `71-schedule.js` | methods of `Somfy` | schedules, copied onto `Somfy.prototype` at load |
| `72-setup.js` | `shadeSetup` | add-device and commissioning wizard |
| `73-group-setup.js` | `groupSetup` | add-group and linking wizard |
| `74-dash-scene.js` | `dashScene` | SVG scenes of the dashboard cards |
| `75-cover-ctl.js` | `coverCtl` | interactive drawing of the device sheet |
| `76-remotes.js` | `remotePacks`, `remotePicker` | virtual remote shells and their catalogue |
| `77-habitation.js` | `habitation` | Habitation page (rooms, groups, devices) |
| `90-mqtt.js` | `mqtt` | MQTT page |
| `95-firmware.js` | `firmware` | System page: updates, backup, restore, rescue firmware |

## Rules that the build checks

- Visible text goes through `tr('KEY')`, `trOr('KEY', fallback)` or `tr="KEY"` in HTML. Keep the
  key literal: `tools/lang/check_i18n.py` reads `tr('...')` calls to know which keys are used, and
  stops the build on a missing key or hard-coded text. Keys built at run time are listed in its
  `DYNAMIC_PREFIXES`.
- Comments in English, only for a trap or a decision the code does not show (see `CLAUDE.md`).

## Trying a change

Serve `data-dev/` locally (`localhost` or `127.0.0.1`): `isDevHost` then sends API and WebSocket
calls to the device at `hst` (`00-bootstrap.js`). Browsers keep `js/*.js` in a hard cache: after
editing a chunk, open the page from another origin (127.0.0.2, 127.0.0.3...) or clear the cache.
