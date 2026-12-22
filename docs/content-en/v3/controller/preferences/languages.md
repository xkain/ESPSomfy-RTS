---
fr_source: 6bba6f2dccf2
---

# Manage languages

The controller keeps up to **three installed languages**, its original language included. In the
**Language & region** tab of the [Preferences](index.md#region) page, the `Manage languages`
button opens the window that installs, activates and deletes them.

![Manage languages window](v3/img/preferences-fen-langues){ .on-glb }

!!! note "The original language"

    The original language is compiled into the firmware: it cannot be deleted, and guarantees that
    the interface always shows something, whatever happens to the other languages. On a
    [generic board](../system/status-led.md#box-or-generic), it is **English**.

## The window { #window }

The left column reminds you of the **Active language**, or the **Selected language** when you pick
another one. On the right, the counter (`2/3 installed`, for example) then one tile per language
offered, with its name in the language itself and in English:

| Badge | Meaning |
|---|---|
| **Active** | the language shown right now |
| **Installed** | present on the controller, ready to be used |
| **Pending** | chosen for later, see [If the browser has no Internet](#offline) |
| *(none, dotted border)* | offered for download |

A language is selected with a click on its tile; the window's footer then offers the matching
action. When three languages are already installed, a message says so and the languages to
download are grayed out: delete one first.

## Changing the active language { #switch }

Select an **Installed** language, then `Use`. As the window's footer reminds you, the chosen
language applies after a page reload.

## Installing a new language { #install }

Select a language without a badge, then `Download`: a progress bar shows on its tile, then the
language is installed and activated. Do not close the window during the operation.

It is **your browser** that downloads the language file from GitHub, then sends it to the
controller: the controller itself does not connect to the Internet. The file is taken at **the
version of the installed firmware**, so that the translation matches your interface exactly, and
failing that from the project's latest version.

### If the browser has no Internet { #offline }

When the browser cannot reach GitHub (a phone connected to the
[fallback access point](../../../help/access-point.md), for example), the language's tile offers
two solutions:

* **Open the file on GitHub**: a link to the project's language file. Open it with a device that
  has Internet, save the file, then drop it in the import area that shows just below.
* `Apply as soon as possible`: the language becomes **Pending**. The first browser that opens the
  interface with Internet access, outside the fallback access point, will download and apply it;
  a message confirms it at the next load. `Cancel pending download` removes this choice.

## Importing a file { #import }

![Language pack import area](v3/img/preferences-langue-import){ .on-glb width="660" }

The **Choose a language pack (e.g. en.json)** area, below the tiles, accepts a `.json` or
`.json.gz` file that you got yourself. The page reloads at the end of the import.

| Where to find it | File |
|---|---|
| The window's **Open the file on GitHub** link, or the `locales` folder of the [project repository](https://github.com/xkain/ESPSomfy-RTS/tree/main/locales) | `<code>.json` (for example `de.json`) |
| The files attached to a [release](https://github.com/xkain/ESPSomfy-RTS/releases) | `translation_<version>_<code>.json.gz` |

In the `locales` folder, open the file of the language you want, then use GitHub's download
button (**Download raw file**).

!!! tip "Create and propose a new language"

    This same import method lets you test your own translation. Start from an existing language
    file (same key structure, only the values change), translate it, then import it to check how
    it looks in the interface, without reflashing.

    The file's structure, the checking tools and how to propose your language to the project are
    described in [Create a language pack](../../contribute/language-pack.md).

## Deleting an installed language { #delete }

Select an **Installed** language other than the active one, then `Delete`. The original language
does not have this button.
