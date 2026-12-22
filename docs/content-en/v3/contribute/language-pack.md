---
fr_source: a1af022501cf
---

# Create a language pack

The interface is translated through **language files**: one JSON file per language, in the
repository's `locales/` folder. French, `fr.json`, is the reference; English, German, Spanish,
Italian, Dutch, Polish, Portuguese, Czech, Danish, Hungarian, Swedish, Turkish and Ukrainian follow
it key for key. Adding a language means writing one more file.

## How the interface finds its texts { #principle }

Each text of the interface is designated by a **key**: `BT_SAVE`, `TAB_DASHBOARD`… The interface
looks for the value of this key:

1. in the active language;
2. failing that, in the controller's **factory language**, built into the firmware: English on a
   generic board;
3. failing that, it shows the key's name.

A missing or empty key therefore blocks nothing: the text shows in the factory language. This is
what makes it possible to test an incomplete translation, and what keeps a pack usable when a
later version adds keys.

## The structure of the file { #structure }

```json
{
"INDEX_TOPBAR": "TOPBAR",
    "HELP_THIS_PAGE": "Help on this page",
    "NET_STATUS_UP": "Connected",
    "NETBANNER_WEAK": "Weak Wi-Fi signal ({DBM} dBm): commands may get lost",

"INDEX_TAB": "TAB",
    "TAB_DASHBOARD": "Dashboard",
```

* The file is arranged in **blocks**, one per page or window of the interface, in display order.
  Each block opens with an `INDEX_…` key, flush with the margin; its keys are indented by four
  spaces; a blank line separates two blocks.
* The `INDEX_…` keys are separators: **do not translate them**.
* **Only translate the values**, never the keys. Keep the order of the keys and the layout: the
  tools compare your file with `fr.json` line by line.
* UTF-8 encoding, accented characters written as they are.

The file has more than two thousand entries.

## The pitfalls of values { #values }

| Item | Rule |
|---|---|
| **Tokens** `{N}`, `{MAX}`, `{name}`, `{SSID}`… | the code replaces them with a value: copy them exactly, case included. You can move them within the sentence |
| **Tokens** `%1`, `%2`, `%s` | same rule |
| **HTML** `<b>`, `<br>`, `<i>` | only where the French value already contains some: elsewhere, it would show as is |
| **Plurals** | there is no automatic plural rule. The texts that need one exist as two keys, `…_ONE` for 1 and `…_MANY` (or the key without a suffix) for other numbers. Translate each one |
| **Length** | a button or a tab has little room: aim for a length close to the French |

## Writing your translation { #write }

1. Copy `locales/en.json` (or `fr.json`) under your language's name, with a **two-letter code**:
   `ro.json` for Romanian.
2. Translate the values.
3. Try it on your controller, then check it with the tools.

### Trying it on your controller { #try }

In [Manage languages](../controller/preferences/languages.md), the import area accepts your
`.json` or `.json.gz` file. The interface compresses it, sends it to the controller, activates it
and reloads the page.

* The language code is read from the **file name**: it is the two letters just before `.json`.
  `ro.json` does give Romanian, but `romanian.json` would be imported as the language `an`, and
  `listen.json` would replace English (`en`).
* The controller keeps **three languages** at most, factory language included: delete one if
  needed.
* A language that is not yet in the project's catalog shows under its code in capitals, *RO*.

### Checking with the tools { #tools }

From the repository root:

```bash
python3 tools/lang/check_i18n.py
```

It checks that the JSON is valid, with no duplicate key or empty value, that it has **the same
keys as `fr.json`, in the same order**, and the same `{…}` and `%1` tokens. The list of languages
checked is written in the script (`LANGS`, at the top of `check_i18n.py`): add your code to it for
the duration of the check.

To put your file back in `fr.json`'s order, or complete it after a project update:

```bash
python3 tools/lang/locale_sync.py status
python3 tools/lang/locale_sync.py apply --write --langs ro
```

`apply` keeps your translations, adds the missing keys **with the French text** (to translate
afterwards) and puts the keys that no longer exist into an `INDEX_UNSORTED` block. Without
`--write`, it shows what it would do. Its languages are listed in the script too
(`TARGET_LANGS`): add your code to it.

To get the compressed file the controller stores:

```bash
python3 tools/lang/package_langs.py
```

It writes one `<code>.json.gz` per language in `dist_langs/`.

## Proposing your language to the project { #propose }

In your *pull request* (see [Contribute](index.md#propose)):

1. add `locales/<code>.json`;
2. add your language to `locales/manifest.json`, which gives its name in English, its name in the
   language itself and the location of the file:

    ```json
    "ro": { "name": "Romanian", "native": "Română", "path": "locales/ro.json" }
    ```

This manifest is built into the firmware: once your language is accepted, it shows up in the
`Download` list of [Manage languages](../controller/preferences/languages.md) **from the next
firmware version on**. Until then, it is installed by import. Each published version also attaches
the file of each language, `translation_<version>_<code>.json.gz`.

When the project adds keys, your language shows them in the factory language until they are
translated: `locale_sync.py` adds them to the file, all that is left is to translate them.

## Related pages { #related }

* [Manage languages](../controller/preferences/languages.md)
* [Contribute](index.md)
