# tools/lang/

Internationalization (i18n) scripts. `locales/fr.json` is the only hand-edited source of
truth; the other files (`en`, `de`, `es`, `it`, `nl`, `pl`, `pt`, `cs`, `da`, `hu`, `sv`, `tr`, `uk`) are derived from it or checked against it by the
tools below.

## check_i18n.py

Build guard (`pre:` in `platformio.ini`). Stops the build on: a key called but missing from
a locale, a literal passed to `tr()` instead of a key, hard-coded visible text, out-of-sync
locales, a diverging substitution token (`{LANG}`, `%1`...), a malformed key (full list of
checks: script header).

```bash
python3 tools/lang/check_i18n.py            # what the build runs
python3 tools/lang/check_i18n.py --full     # + audit of keys never used
```

## locale_sync.py

**Manual** tool, never run automatically (neither by the build nor in the background):
compares the other locales with `fr.json` and rewrites them, only on the
user's explicit request.

```bash
python3 tools/lang/locale_sync.py status
python3 tools/lang/locale_sync.py renames
python3 tools/lang/locale_sync.py apply                    # preview, changes nothing
python3 tools/lang/locale_sync.py apply --write             # actually rewrites
python3 tools/lang/locale_sync.py apply --write --langs de  # a single language
```

## package_langs.py

Packages each file of `locales/` as its own `.json.gz`, attached as a GitHub release asset
(see `.github/workflows/build.yaml`, job `littlefs`). Separate from
`tools/build_data_image.py`, which only embeds the build environment's default language in
the firmware; this one handles every language of the project, embedded or not.

```bash
python3 tools/lang/package_langs.py [output_dir]   # default: dist_langs/
```
