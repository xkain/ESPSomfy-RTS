# tools/

Build guards, packaging and publishing scripts. Each script explains how it works in its own
header; this page says when each one runs and how to unblock a build it stops.

## When each script runs

| Script | Runs | Does |
|---|---|---|
| `check_partition_layout.py` | build, `pre:` | stops a partition table change without a new `FW_PARTITION_LAYOUT` |
| `check_config_layout.py` | build, `pre:` | checks that `shades.cfg` / `schedules.cfg` records are read as written |
| `check_install_contract.py` | build, `pre:` (both firmwares) | checks that the rescue firmware reads the NVS keys and token the main one writes |
| `lang/check_i18n.py` | build, `pre:` | checks keys, tokens and sync of the locales ([lang/README.md](lang/README.md)) |
| `build_data_image.py` | build, `pre:` | builds the web UI from `data-dev/` into the application and `data/` |
| `check_image_header.py` | build, `post:` | checks the image magic, the declared flash size and the partition marker |
| `upload_offset.py` | build, `post:` | makes the VS Code Upload button write to the right partition |
| `factory_layout.py` | CI `build.yaml` | gives the factory image offsets and an otadata that boots app0 |
| `pr_size.py` | CI `build.yaml`, `pr-size-comment.yaml` | compares the flash and RAM of a pull request with its target branch |
| `lang/package_langs.py` | CI `build.yaml` | packages every locale as a `.json.gz` release asset |
| `pages/mirror_ota.py` | CI `build.yaml`, `pages.yml` | publishes the update catalogue `ota/index.json` and its images |
| `pages/mirror_releases.py` | CI `pages.yml` | copies the factory archives of the last releases for the web installer |
| `version_docs.py` | CI `pages.yml` | refreshes the `?v=` hashes of `online/` and checks its dictionaries |
| `pages/minify_site.py` | CI `pages.yml` | minifies the assembled site copy, never `online/` |
| `esp-flash-bundle/` | CI `pages.yml` (`npm ci && npm run build`) | bundles esp-web-tools into one `esp-flash.js` for the installer |
| `apply_spdx.py` | by hand | adds the SPDX header to new files |
| `decode_coredump.py` | by hand | decodes a coredump downloaded from System › Troubleshooting |
| `lang/locale_sync.py` | by hand, on request only | realigns the other locales on `fr.json` |
| `remotes/build_remote_packs.py` | by hand | builds the remote packs of the catalogue from `remotes/src/` |

The `pre:` and `post:` scripts are listed in `extra_scripts` of `platformio.ini`;
`install/platformio.ini` runs `install/main_contract.py` and `check_install_contract.py`.

## By hand

```bash
python3 tools/apply_spdx.py                  # list files without a header
python3 tools/apply_spdx.py --apply          # write the headers
python3 tools/decode_coredump.py <coredump.bin> <firmware.elf> [task]
python3 tools/remotes/build_remote_packs.py
python3 tools/version_docs.py                # after editing online/ css or js
python3 tools/version_docs.py --check
python3 tools/lang/check_i18n.py
```

`decode_coredump.py` needs pyelftools and the ELF whose hash is in the dump's file name (CI
artifact `elf-<env>` or release archive `symbols_<tag>_elf.zip`).

`build_data_image.py` reads three variables: `ESPSOMFY_EXTRA_LANG` adds one more language to the
filesystem image (used by the release job), `ESPSOMFY_BUILD_SUFFIX` replaces the commit hash in the
UI version (used by the size comparison), `ESBUILD` points to an esbuild binary.

## When the build stops

| Message | Cause | Fix |
|---|---|---|
| `[install] rescue firmware changed: set install/VERSION above X with fingerprint Y` | `install/src`, its `platformio.ini`, `partitions_common_4mb.csv` or a shared define changed | write the next version and fingerprint `Y` in `install/VERSION`; local builds only warn, CI fails |
| `[install] BUILD STOPPED -- n mismatch(es) with the rescue firmware` | an NVS key, type, enum or token format differs between `src/` and `install/` | change both sides together |
| `[partitions] BUILD STOPPED` | a `partitions_*.csv` changed | increment `FW_PARTITION_LAYOUT`, then add the printed fingerprint to `KNOWN_LAYOUTS` |
| `[config] BUILD STOPPED` | a `shades.cfg` / `schedules.cfg` field was added on one side only, or a `*_REC_SIZE` is wrong | write and read the same fields in the same order; copy the computed size into the macro |
| `[image] BUILD STOPPED` | not an ESP image, flash size above 4 MB or unknown, or `FW_IMAGE_MARKER` missing from the application | fix `board_upload.flash_size` of the environment; keep `/loginContext` serving the marker |
| `[i18n] BUILD STOPPED` | a key missing from a locale, a literal passed to `tr()`, a diverging token | see [lang/README.md](lang/README.md) |
| `[online] FAILED: n page(s) to regenerate` | `online/` css or js changed | `python3 tools/version_docs.py` |
| `[online] FAILED: language dictionaries out of sync` | a key missing from one `online/lang/*.json` | add it to every dictionary |

`check_config_layout.py` does not check that read fields land in the right members: only
reloading a real configuration after a restart shows that.
