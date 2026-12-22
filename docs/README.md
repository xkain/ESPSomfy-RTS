# docs/

Sources of the ESPSomfy-RTS documentation site, built with [Zensical](https://zensical.org). It
covers both firmware lines, v3.x and v2.x, in French and English.

## Getting started

```bash
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/pip install -e tools/rts_images
.venv/bin/zensical serve
```

The French site is served on <http://127.0.0.1:8000> and reloads on every save. For the English
site, assemble its sources first:

```bash
python3 tools/assemble_en.py
.venv/bin/zensical serve -f mkdocs.en.yml
```

To check both sites after a change, without disturbing the preview server:

```bash
./verifier.sh            # strict build of both sites, in a temporary folder
./verifier.sh --serve    # same, then serve the French site on 127.0.0.1:8767
STRICT=1 ./verifier.sh   # also fail on an out-of-date translation (before a release)
```

It fails on a dead link, anchor or image, an out-of-date tile code table or a broken
translation structure. The GitHub Pages workflow builds without `--strict`, so that a dead
anchor never blocks publishing the firmware: this local check is what catches them.

## Why Zensical

Zensical is the successor of Material for MkDocs, by the same team. Material for MkDocs reaches
end of maintenance on **5 May 2027**, and MkDocs 1.x is no longer maintained.

Zensical reads `mkdocs.yml` as is, which is officially supported, and ships its own theme: neither
`mkdocs` nor `mkdocs-material` is installed. Two things not to bring back:

- MkDocs `hooks`: Zensical does not support them;
- MkDocs validation keys (`anchors`, `unrecognized_links`...): they do nothing here. Zensical has
  its own, `invalid_links` and `invalid_link_anchors`.

## Layout

`content/` is the only source, in French; `content-en/` holds the English pages at the same paths.

```
content/
  index.md                home page
  v3/, v2/                one folder per firmware line
  hardware/               pages shared by both lines
  home-assistant/         the Home Assistant integration
  tools/                  online tools (web installer, geolocation)
  faq/, help/             frequently asked questions, where to ask for help
  boitiers/               official boxes: French only
  assets/                 favicon, home banner and images, icon panel
  stylesheets/extra.css   palette, hero, cards, admonitions
content-en/               English pages, same paths as content/
mkdocs.yml                French site
mkdocs.en.yml             English site, built from .content-en/ (see assemble_en.py)
overrides/
  main.html, home.html    announcement bar, home page hero
  partials/               copies of two theme partials (tabs, language selector)
tools/
  rts_images/             Markdown extension for image paths
  assemble_en.py          lays content-en/ over content/ for the English build
  check_doc_sync.py       keeps the English pages in step with the French ones
  tile_codes.py           tile code tables of v3/search.md, from the firmware UI
  cablage_cc1101.py       ESP32 <-> CC1101 wiring diagrams, from the radio presets
  theme-partials.sha256   theme checksums: verifier.sh warns when the theme changes them
verifier.sh               strict check of both sites
```

Folder and page paths are in English in both languages: the English site only adds the `en/`
prefix, and the firmware help button (`DOC_PAGES` in `data-dev/js/20-shell.js`) targets the same
path in both. Image names and the `boitiers/` pages stay in French. A page targeted by
`DOC_PAGES` is never renamed without updating it, and once released, without a redirect.

## Images

Each section has its own `img/` folder (`v2/img/`, `v3/img/`, `hardware/img/`...). An image is
cited by its path **from the root of `content/`**, without counting `../`; the `rts_images`
extension resolves it:

```markdown
![Dashboard](v3/img/tableau-de-bord){ width="500" }
```

- the extension may be left out; `width`, `height` and other attributes go in braces, right
  after the image;
- when `x-clair.webp` **and** `x-sombre.webp` both exist, the citation `x` becomes two images and
  the theme shows only the right one; otherwise the cited file is used as is;
- a missing image is reported and `./verifier.sh` fails;
- relative paths (`../img/x.png`) and HTML `<img>` tags are left alone;
- a path is read from the root whenever its first folder exists at the root of `content/`: never
  create `content/img/`, or every page's relative `img/...` path would break.

Naming: base name, then `-clair` or `-sombre`, as `.webp`. No accent, space or capital letter in
a file name: GitHub Pages is case-sensitive. An English capture has the same name as the French
one, at the same path under `content-en/`; without it, the English page shows the French one.

The wiring diagrams (`hardware/img/cablage-*.svg`) are generated: never edit them by hand. They
read the GPIO from the radio presets (`data-dev/js/70-somfy.js`); after changing a preset or the
drawing of a board, run `python3 tools/cablage_cc1101.py` (`--check` tells whether one is out of
date). They suit both themes: no `-clair`/`-sombre` pair.

## English translation

Each page of `content-en/` names, in its front matter, the French text it translates:
`fr_source: <git blob of the French page>`. A page with no translation is served in French with a
"Not translated yet" banner; the `boitiers/` pages stay in French (`FR_ONLY` in
`tools/assemble_en.py`).

When a French page changes, its translation changes in the same commit:

```bash
python3 tools/check_doc_sync.py                       # pages behind
python3 tools/check_doc_sync.py --diff v3/index.md    # what changed in French since
python3 tools/check_doc_sync.py --mark v3/index.md    # translation up to date: record the source
```

Interface labels quoted in a page come from `locales/en.json`, never translated by hand. Online,
an out-of-date translation stays published with a "Translation may be out of date" banner.
