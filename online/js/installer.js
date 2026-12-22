// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
/* ESPSomfy-RTS web installer (GitHub Pages, HTTPS), built on ESP Web Tools.
 *
 * A wizard showing one step at a time, see goStep():
 *
 *   step1 Connect ──> step2 Hardware ──> step3 Version ──> step4 Install ──> step5 Done
 *                 ──[Upload]──> manual upload window
 *                 ──[Logs]────> serial console
 *
 * The port is requested first and kept in `port` until the flash or a disconnect, so a browser
 * without Web Serial or a charge-only USB cable shows up before any other question.
 *
 * FLASH: flash.js, the low-level module exported by esp-web-tools (esptool-js Transport/ESPLoader),
 * is driven directly. It is the engine of <esp-web-install-button>; only its dialog is replaced
 * (light theme only, not styleable) by step 4, which follows the site theme and translations.
 *
 * SERIAL CONSOLE (#logsOverlay): Web Serial only, no esp-web-tools. There is a single port, so the
 * console and the flash cannot run together: startFlash() closes the console first (stopLogs()).
 *
 * FIRMWARE VERSIONS: the last five published releases are copied onto the site at each deployment
 * by tools/pages/mirror_releases.py (run by .github/workflows/pages.yml) and listed in
 * manifests/index.json. They must be hosted here: release-assets.githubusercontent.com sends no
 * CORS header, whatever the URL form. They are .zip archives, unpacked here by lireArchive(), the
 * same function as the manual upload. Older releases are listed greyed out: manual upload only.
 *
 * DEVICE LANGUAGE: releases that publish a language descriptor (the "langues" block of
 * index.json) get a selector. The factory image is then followed by a SECOND part, the filesystem
 * image holding the chosen language, written at the spiffs offset over the empty one the merged
 * image has just written: the order of the parts matters. The factory language (en, fr on the
 * BOX) is in the application. Hidden without a descriptor and for the BOX.
 *
 * The full erase before writing is requested by the last argument of flash(), not by the
 * manifest's "new_install_prompt_erase", which only the default dialog reads.
 *
 * Language choice, dictionary, banner, footer and theme come from js/layout.js, shared by all
 * pages of the site.
 */
'use strict';

// Local bundle rather than a CDN import: unpkg and esm.sh each broke on esptool-js's atob-lite
// dependency, one at import time, the other in the middle of a real flash. Built by
// tools/esp-flash-bundle/ and published by .github/workflows/pages.yml.
import { flash } from './vendor/esp-flash.js';

const SITE_ROOT = new URL('../', import.meta.url);

// `kind` only picks the grid: picture for the boxes, label and description for the boards.
// Box pictures are hosted on the site: from github.com they load visibly late.
//
// Each `id` must match matrix.env in build.yaml and the PUCES keys of
// tools/pages/mirror_releases.py: index.json lists each version's archives under these ids.
// cores/ramKB/nativeUsb/psram feed coreReliability() (boards only):
//   - ramKB is INTERNAL RAM, never the external PSRAM (the `psram` field);
//   - nativeUsb/psram describe THIS project's builds, not the chip: psram comes from
//     -D BOARD_HAS_PSRAM, set only on [env:esp32psram] (S3 builds ignore their PSRAM); the C3
//     build uses esp32-c3-devkitm-1, the variant with a CP2102N bridge, hence nativeUsb false.
// Boards are listed best score first: the grid shows them in this order.
const HARDWARE = [
    { kind: 'box', id: 'box_wifi', titleKey: 'installer_box_wifi_title', image: new URL('img/box-wifi.webp', SITE_ROOT).href, alt: 'ESPSomfy-RTS, Wi-Fi edition' },
    { kind: 'box', id: 'box_eth', titleKey: 'installer_box_eth_title', image: new URL('img/box-eth.webp', SITE_ROOT).href, alt: 'ESPSomfy-RTS, Ethernet & Wi-Fi edition' },
    { kind: 'diy', id: 'esp32psram', label: 'ESP32 + PSRAM', cores: 2, ramKB: 520, nativeUsb: false, psram: true },
    { kind: 'diy', id: 'esp32s3', label: 'ESP32-S3', cores: 2, ramKB: 512, nativeUsb: true, psram: false },
    { kind: 'diy', id: 'esp32', label: 'ESP32', cores: 2, ramKB: 520, nativeUsb: false, psram: false },
    { kind: 'diy', id: 'esp32c6', label: 'ESP32-C6', cores: 1, ramKB: 512, nativeUsb: true, psram: false },
    { kind: 'diy', id: 'esp32c3', label: 'ESP32-C3', cores: 1, ramKB: 400, nativeUsb: false, psram: false },
    { kind: 'diy', id: 'esp32c5', label: 'ESP32-C5', cores: 1, ramKB: 384, nativeUsb: true, psram: false },
];

// Network reliability score out of 5, computed from four traits:
//   - cores (2 pts): on dual-core chips async_tcp runs on core 0 and loopTask on core 1
//     (CONFIG_ASYNC_TCP_RUNNING_CORE in platformio.ini); single-core chips share one core;
//   - internal RAM (2 pts): heap margin with several web/WebSocket clients;
//   - native USB (1 pt): no CP2102/CH340 driver, the usual cause of #noPortHint. Install comfort
//     only, not network stability;
//   - PSRAM (1 pt): the core places Wi-Fi/lwIP buffers and mallocs above 4 KB there, which frees
//     internal RAM (+20 to +30 KB measured on an S3 N16R8).
// Cores and RAM alone cap at 4/5: a plain ESP32 is "mid", 5/5 needs native USB or PSRAM on top.
// Math.min() is only a guard: no board in the list reaches 6.
function coreReliability(item) {
    const coreScore = item.cores >= 2 ? 2 : 0;
    const ramScore = item.ramKB >= 512 ? 2 : item.ramKB >= 400 ? 1 : 0;
    const bonus = (item.nativeUsb ? 1 : 0) + (item.psram ? 1 : 0);
    const score = Math.min(5, coreScore + ramScore + bonus);
    const tier = score >= 5 ? 'good' : score >= 3 ? 'mid' : 'low';
    return { score, tier };
}

// Written at deployment by tools/pages/mirror_releases.py:
// { puces, versions[{tag, cartes{id: .zip path}, langues?}], manuelles[] }.
const INDEX_PATH = new URL('manifests/index.json', SITE_ROOT);

let t = {};
let port = null;
let selected = null;
let catalogue = null;

const $ = (id) => document.getElementById(id);

/* ------------------------------------------------------------------ Translations */

// Translation lives in js/layout.js; this page only keeps a copy of the dictionary for the
// texts it builds in JavaScript.
function onTranslationsChanged() {
    t = SiteLayout.dict;
    updateRatingLabels();
    majOngletBoitier();
}

document.addEventListener('i18n:changed', onTranslationsChanged);

// t[key] with {token} -> value substitution; falls back to the key itself (all dictionaries
// share one key set, checked by version_docs.py --check).
function tr(key, tokens) {
    let s = t[key] !== undefined ? t[key] : key;
    if (tokens) {
        for (const [k, v] of Object.entries(tokens)) s = s.replaceAll(`{${k}}`, v);
    }
    return s;
}

/* ------------------------------------------------------------------ Wizard navigation */

const STEP_IDS = ['step1', 'step2', 'step3', 'step4', 'step5'];
let currentStep = 1;
// Step to return to when the flash fails: 3 from the wizard, 1 from the manual upload.
let stepBeforeFlash = 1;
let flashOk = false;

function goStep(n) {
    currentStep = n;
    STEP_IDS.forEach((id, i) => { $(id).hidden = (i + 1) !== n; });
    document.querySelectorAll('#stepsRail .pip').forEach((pip) => {
        const p = parseInt(pip.dataset.step, 10);
        pip.classList.toggle('on', n <= 4 && p === n);
        pip.classList.toggle('done', p < n || n === 5);
    });
    window.scrollTo({ top: 0 });
}

/* ------------------------------------------------------------------ Connection state */

function isCompatible() {
    return 'serial' in navigator && window.isSecureContext;
}

// Step 1 title and text switch their data-i18n key; SiteLayout.apply() then sets the text in the
// current language.
function setConnected(connecte) {
    $('connBadge').hidden = !connecte;
    $('btnConnect').hidden = connecte;
    $('mainActions').hidden = !connecte;
    $('toolsSecondary').hidden = !connecte;
    $('cardTitle').setAttribute('data-i18n', connecte ? 'installer_connected_title' : 'installer_connect_title');
    $('cardBody').setAttribute('data-i18n', connecte ? 'installer_connected_body' : 'installer_connect_body');
    if (connecte) $('noPortHint').hidden = true;
    SiteLayout.apply();
}

async function connect() {
    if (!isCompatible()) return;
    $('noPortHint').hidden = true;
    try {
        port = await navigator.serial.requestPort();
    } catch (err) {
        // NotFoundError covers both a picker closed without a choice and a picker with an empty
        // list: the browser does not tell them apart, so the hint answers the second.
        $('noPortHint').hidden = false;
        return;
    }
    setConnected(true);
    oublierMateriel();
    goStep(2);
}

// forget() revokes the site's permission, otherwise the native picker would offer the device as
// already allowed. It only exists since Chrome 103: without it the permission simply stays.
async function disconnect() {
    await stopLogs();
    closeLogs();
    if (port && port.forget) {
        try { await port.forget(); } catch (err) { /* nothing depends on it */ }
    }
    port = null;
    selected = null;
    catalogue = null;
    setConnected(false);
    goStep(1);
}

/* ------------------------------------------------------------------ Hardware step */

// Only the .active class is set here: the CSS styles the selected tab from it.
function initTabs(idFenetre) {
    const fenetre = $(idFenetre);
    fenetre.querySelectorAll('.tab-btn').forEach((btn) => {
        btn.addEventListener('click', () => activerOnglet(btn));
    });
}

// Also called by onManualFile() to show the tab that describes the chosen file.
function activerOnglet(btn) {
    const fenetre = btn.closest('.tab-scope');
    const change = !btn.classList.contains('active');
    fenetre.querySelectorAll('.tab-btn').forEach((b) => {
        b.classList.toggle('active', b === btn);
    });
    fenetre.querySelectorAll('.hw-panel').forEach((p) => {
        p.classList.toggle('is-active', p.id === btn.dataset.panel);
    });
    // The selected board sits in the tab just left and is no longer visible: keeping it would let
    // Install write an image for a board the user cannot see.
    if (change && fenetre.closest('#step2')) oublierMateriel();
}

// The boxes are sold in France only: elsewhere a visitor could flash a box image onto a board
// that is not one.
function majOngletBoitier() {
    const fr = SiteLayout.lang === 'fr';
    $('tabBox').closest('.tabs').hidden = !fr;
    $('boxPanel').hidden = !fr;
    if (!fr && $('tabBox').classList.contains('active')) activerOnglet($('tabDiy'));
}

// Nothing selected: no card marked, no version, buttons disabled. Used on connect and on tab
// change.
function oublierMateriel() {
    selected = null;
    document.querySelectorAll('#step2 .box-card, #step2 .hw-card').forEach((el) => {
        el.classList.remove('is-selected');
    });
    $('boxEthBootNotice').hidden = true;
    $('preReleaseNotice').hidden = true;
    $('btnToVersion').disabled = true;

    const sel = $('fwVersion');
    const invite = document.createElement('option');
    invite.disabled = true;
    invite.textContent = tr('installer_version_pick_hw');
    sel.replaceChildren(invite);
    sel.disabled = true;
    $('startFlashBtn').disabled = true;
    $('langField').hidden = true;
}

function renderHardware() {
    const boxGrid = $('boxGrid');
    const diyGrid = $('diyGrid');
    boxGrid.innerHTML = '';
    diyGrid.innerHTML = '';

    HARDWARE.forEach((item) => {
        const card = document.createElement('button');
        card.type = 'button';
        card.dataset.id = item.id;
        if (item.kind === 'box') {
            card.className = 'box-card';
            card.innerHTML = `
        <img class="box-card-img" src="${item.image}" alt="${item.alt}" loading="lazy">
        <span class="box-card-foot">
            <span class="box-card-label" data-i18n="${item.titleKey}"></span>
            <span class="card-radio" aria-hidden="true"></span>
        </span>
        `;
            boxGrid.appendChild(card);
        } else {
            card.className = 'hw-card';
            const { score, tier } = coreReliability(item);
            // Stars are fixed here; the accessible label and the traits are filled by
            // updateRatingLabels(), since data-i18n does not interpolate tokens.
            const stars = Array.from({ length: 5 }, (_, i) =>
                `<svg width="13" height="13"${i >= score ? ' class="is-empty"' : ''}><use href="#svg-star"/></svg>`
            ).join('');
            card.innerHTML = `
            <span class="hw-card-head">
                <span class="hw-card-label">${item.label}</span>
                <span class="card-radio" aria-hidden="true"></span>
            </span>
            <span class="hw-card-rating tier-${tier}" data-score="${score}">${stars}</span>
            <span class="hw-card-traits"></span>
        `;
            diyGrid.appendChild(card);
        }
        card.addEventListener('click', () => selectHardware(item));
    });
    updateRatingLabels();
}

// Traits of each board, derived from the same fields as the score.
function hwTraits(item) {
    const parts = [
        tr(item.cores >= 2 ? 'installer_trait_dual' : 'installer_trait_single'),
        tr('installer_trait_ram', { ram: item.ramKB }),
    ];
    if (item.nativeUsb) parts.push(tr('installer_trait_usb'));
    if (item.psram) parts.push(tr('installer_trait_psram'));
    return parts;
}

// Called on first render AND on every language change (onTranslationsChanged): renderHardware()
// runs only once.
function updateRatingLabels() {
    document.querySelectorAll('.hw-card').forEach((card) => {
        const item = HARDWARE.find((h) => h.id === card.dataset.id);
        const traits = card.querySelector('.hw-card-traits');
        if (!item || !traits) return;
        traits.replaceChildren(...hwTraits(item).map((text) => {
            const el = document.createElement('span');
            el.className = 'hw-card-trait';
            el.textContent = text;
            return el;
        }));
    });
    document.querySelectorAll('.hw-card-rating').forEach((el) => {
        const label = tr('installer_hw_rating_aria', { score: el.dataset.score });
        el.setAttribute('title', label);
        el.setAttribute('aria-label', label);
    });
}

// Selecting does not start anything: the footer button moves on, which leaves room to pick a
// version.
async function selectHardware(item) {
    selected = item;

    document.querySelectorAll('#step2 .box-card, #step2 .hw-card').forEach((el) => {
        el.classList.toggle('is-selected', el.dataset.id === item.id);
    });
    $('btnToVersion').disabled = false;

    // Push-button notice: only the Wi-Fi & Ethernet box needs the button to enter flash mode.
    $('boxEthBootNotice').hidden = item.id !== 'box_eth';

    // buildVersionSelect() enables Install: a board may have no version online.
    await buildVersionSelect();
}

/* ------------------------------------------------------------------ Version */

// index.json has no ?v= in its URL like the CSS and JS (version_docs.py): `no-cache` forces a
// revalidation, usually a 304, so a new release shows up at once.
async function chargerCatalogue() {
    if (catalogue) return catalogue;
    const res = await fetch(INDEX_PATH, { cache: 'no-cache' });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    catalogue = await res.json();
    return catalogue;
}

// Three kinds of entries, in this order: versions installable in one click for THIS board;
// versions on the site without this board (2.x has no box, and its ESP32-S3 comes in two flash
// sizes that cannot be told apart); then the other releases. The last two are greyed out: manual
// upload only.
async function buildVersionSelect() {
    const sel = $('fwVersion');
    const attente = document.createElement('option');
    attente.textContent = tr('installer_version_loading');
    sel.replaceChildren(attente);
    sel.disabled = true;
    $('startFlashBtn').disabled = true;

    let cat;
    try {
        cat = await chargerCatalogue();
    } catch (err) {
        attente.textContent = tr('installer_version_unavailable');
        return;
    }

    const options = [];
    let installables = 0;
    for (const v of cat.versions) {
        const zip = v.cartes[selected.id];
        const o = document.createElement('option');
        if (zip) {
            o.value = zip;
            o.dataset.puce = cat.puces[selected.id];
            o.dataset.tag = v.tag;
            o.textContent = v.prerelease ? tr('installer_version_pre', { version: v.tag }) : v.tag;
            if (v.prerelease) o.dataset.pre = '1';
            installables++;
        } else {
            o.disabled = true;
            o.textContent = tr('installer_version_manual', { version: v.tag });
        }
        options.push(o);
    }
    for (const v of cat.manuelles || []) {
        const o = document.createElement('option');
        o.disabled = true;
        o.textContent = tr('installer_version_manual', { version: v.tag });
        options.push(o);
    }

    if (!installables) {
        const aucune = document.createElement('option');
        aucune.disabled = true;
        aucune.textContent = tr('installer_version_none');
        options.unshift(aucune);
    }
    sel.replaceChildren(...options);
    // All entries greyed out: the list stays disabled.
    sel.disabled = !installables;
    $('startFlashBtn').disabled = !installables;
    majPreReleaseNotice();
    majLangSelect();
}

// The pre-release label disappears once the list closes; the notice stays until Install.
function majPreReleaseNotice() {
    const choix = $('fwVersion').selectedOptions[0];
    $('preReleaseNotice').hidden = !(choix && choix.dataset.pre === '1');
}

function versionCourante() {
    const choix = $('fwVersion').selectedOptions[0];
    if (!choix || !choix.dataset.tag || !catalogue) return null;
    return catalogue.versions.find((v) => v.tag === choix.dataset.tag) || null;
}

// Up to partition table generation 5 the C6 had its own 8 MB table: its releases from then still
// publish a "c6" variant; later ones share the "4mb" one.
function varianteFs(langues) {
    if (!selected || selected.kind === 'box') return null;
    return selected.id === 'esp32c6' && langues && langues.offsets && langues.offsets.c6 ? 'c6' : '4mb';
}

function majLangSelect() {
    const champ = $('langField');
    const sel = $('fsLang');
    const version = versionCourante();
    const langues = version && version.langues;
    const variante = varianteFs(langues);
    const nomNatif = (code) => (langues && langues.natives && langues.natives[code]) || code;
    const codes = langues && variante && langues.offsets && langues.offsets[variante]
        ? Object.keys(langues.packs).filter((c) => langues.packs[c][variante])
        : [];
    if (!codes.length) {
        champ.hidden = true;
        sel.replaceChildren();
        return;
    }
    codes.sort((a, b) => nomNatif(a).localeCompare(nomNatif(b)));
    const anglais = document.createElement('option');
    anglais.value = '';
    anglais.textContent = tr('installer_lang_english_only');
    const options = [anglais];
    for (const code of codes) {
        const o = document.createElement('option');
        o.value = code;
        o.textContent = nomNatif(code);
        options.push(o);
    }
    sel.replaceChildren(...options);
    if (codes.includes(SiteLayout.lang)) sel.value = SiteLayout.lang;
    champ.hidden = false;
}

/* ------------------------------------------------------------------ Manual upload */

/* Full images ONLY. They are written at address 0 and bring their own partition table, so they
 * are right whatever is on the chip. A partial install would need the offsets of the table
 * ALREADY ON the chip, which differ between generations (tools/check_partition_layout.py), and
 * reading them would need ESPLoader, which the bundle does not export.
 *
 * The file name gives the target chip, in three conventions:
 *   v3            ESPSomfyRTS_<ver>_factory_esp32s3.zip, ..._factory_esp32_BOX_wifi.zip
 *   v2 (2.5.x)    SomfyController.onboard.esp32s3_4mb.bin.zip
 *   v2 (<= 2.4.7) SomfyController.onboard.esp32s3.bin.zip
 * "esp32" is a prefix of all the others, so it must come last. */
const FAMILLES = [
    [/esp32-?s3/i, 'ESP32-S3'],
    [/esp32-?s2/i, 'ESP32-S2'],
    [/esp32-?c3/i, 'ESP32-C3'],
    [/esp32-?c6/i, 'ESP32-C6'],
    [/esp32-?c5/i, 'ESP32-C5'],
    [/esp32/i, 'ESP32'],
];

let manualBlob = null;
// Chip family from the file NAME, the only source: a merged image does not say which chip it is
// for. A renamed file is refused rather than asking the user to pick the chip.
let manualChip = null;

function familleDepuisNom(nom) {
    for (const [motif, famille] of FAMILLES) {
        if (motif.test(nom)) return famille;
    }
    return null;
}

function manualErreur(message) {
    const el = $('manualError');
    el.textContent = message || '';
    el.hidden = !message;
}

// Hand-written zip reader: one entry to extract, and DecompressionStream does the inflating.
// Reads the CENTRAL directory, not the local header: a streamed zip leaves the compressed size
// at zero in the local header.
async function lireArchive(fichier) {
    const buf = new Uint8Array(await fichier.arrayBuffer());
    const dv = new DataView(buf.buffer);

    let eocd = -1;
    const plancher = Math.max(0, buf.length - 65557);
    for (let i = buf.length - 22; i >= plancher; i--) {
        if (dv.getUint32(i, true) === 0x06054b50) { eocd = i; break; }
    }
    if (eocd < 0) throw new Error(tr('installer_manual_zip_error'));

    const entrees = dv.getUint16(eocd + 10, true);
    let p = dv.getUint32(eocd + 16, true);
    for (let n = 0; n < entrees; n++) {
        if (dv.getUint32(p, true) !== 0x02014b50) throw new Error(tr('installer_manual_zip_error'));
        const methode = dv.getUint16(p + 10, true);
        const taille = dv.getUint32(p + 20, true);
        const lNom = dv.getUint16(p + 28, true);
        const lExtra = dv.getUint16(p + 30, true);
        const lComm = dv.getUint16(p + 32, true);
        const debutLocal = dv.getUint32(p + 42, true);
        const nom = new TextDecoder().decode(buf.subarray(p + 46, p + 46 + lNom));
        p += 46 + lNom + lExtra + lComm;
        if (!nom.toLowerCase().endsWith('.bin')) continue;

        // The LOCAL header's name/extra lengths may differ from the central directory's: they
        // give the real start of the data.
        const lNom2 = dv.getUint16(debutLocal + 26, true);
        const lExtra2 = dv.getUint16(debutLocal + 28, true);
        const debut = debutLocal + 30 + lNom2 + lExtra2;
        const donnees = buf.subarray(debut, debut + taille);

        if (methode === 0) return { nom, blob: new Blob([donnees]) };
        if (methode === 8) {
            const flux = new Blob([donnees]).stream().pipeThrough(new DecompressionStream('deflate-raw'));
            return { nom, blob: await new Response(flux).blob() };
        }
        throw new Error(tr('installer_manual_zip_error'));
    }
    throw new Error(tr('installer_manual_no_bin'));
}

async function onManualFile() {
    manualBlob = null;
    manualChip = null;
    manualErreur('');
    $('manualFlashBtn').disabled = true;
    $('manualStatus').textContent = '';

    const fichier = $('manualFile').files[0];
    const libelle = $('manualFileName');
    libelle.textContent = fichier ? fichier.name : tr('installer_manual_choose');
    libelle.classList.toggle('is-set', !!fichier);
    if (!fichier) return;

    manualChip = familleDepuisNom(fichier.name);
    if (!manualChip) {
        manualErreur(tr('installer_manual_chip_unknown'));
        return;
    }

    // Show the tab that describes the file's naming convention.
    const nomBas = fichier.name.toLowerCase();
    if (nomBas.includes('onboard')) activerOnglet($('tabV2'));
    else if (nomBas.includes('factory')) activerOnglet($('tabV3'));

    $('manualStatus').textContent = tr('installer_manual_reading');
    try {
        if (fichier.name.toLowerCase().endsWith('.zip')) {
            const { nom, blob } = await lireArchive(fichier);
            manualBlob = blob;
            $('manualStatus').textContent = tr('installer_manual_ready', { nom, taille: Math.round(blob.size / 1024), puce: manualChip });
        } else {
            manualBlob = fichier;
            $('manualStatus').textContent = tr('installer_manual_ready', { nom: fichier.name, taille: Math.round(fichier.size / 1024), puce: manualChip });
        }
    } catch (err) {
        $('manualStatus').textContent = '';
        manualErreur(err.message || String(err));
        return;
    }
    $('manualFlashBtn').disabled = false;
}

// flash.js accepts a blob: manifest URL, and a blob: URL in `path` resolves to itself, so the
// local file goes through the bundle unchanged.
// The manifest names only the chip family read from the file name: if the detected chip differs,
// flash.js stops on "not_supported" before writing anything.
async function startManualFlash() {
    if (!isCompatible() || !port || !manualBlob || !manualChip) return;

    closeManualOverlay();
    await stopLogs();
    closeLogs();

    const url = URL.createObjectURL(manualBlob);
    const manifest = {
        name: $('manualFile').files[0].name,
        version: '',
        builds: [{ chipFamily: manualChip, parts: [{ path: url, offset: 0 }] }],
    };

    if (port.readable || port.writable) {
        try { await port.close(); } catch (err) { /* flash() then fails cleanly */ }
    }

    openFlashDialog();
    try {
        await flash(onFlashEvent, port, url, manifest, true);
    } finally {
        URL.revokeObjectURL(url);
    }
}

function openManualOverlay() {
    if (!port) return;
    $('manualOverlay').hidden = false;
}

function closeManualOverlay() {
    $('manualOverlay').hidden = true;
}

/* ------------------------------------------------------------------ Flash step */

// Same spinner markup as ui.waitMessage() in the device UI (data-dev/js/30-ui-binder.js). The
// svg-* icons are defined at the end of installer/index.html.
const WAIT_SPINNER = '<svg class="wait-spinner" viewBox="25 25 50 50">'
    + '<circle class="wait-spinner-track" cx="50" cy="50" r="20" fill="none" stroke-width="3"/>'
    + '<circle class="wait-spinner-arc" cx="50" cy="50" r="20" fill="none" stroke-width="3" stroke-miterlimit="10"/>'
    + '</svg>';
const flashIcons = {
    busy: WAIT_SPINNER,
    progress: WAIT_SPINNER,
    success: '<svg class="flash-dialog-svg-icon"><use href="#svg-success"/></svg>',
    error: '<svg class="flash-dialog-svg-icon"><use href="#svg-error"/></svg>',
};

// setFlashDialog() runs on every percentage while writing: rewriting the icon each time would
// restart the spinner before it completes a turn. The icon only changes with its category.
const ICON_CATEGORY = { busy: 'spinner', progress: 'spinner', success: 'success', error: 'error' };
let lastIconCategory = null;

let flashLogLines = [];

function logFlashLine(text) {
    const time = new Date().toLocaleTimeString();
    flashLogLines.push(`[${time}] ${text}`);
    const content = $('flashLogContent');
    content.textContent = flashLogLines.join('\n');
    content.scrollTop = content.scrollHeight;
}

function setFlashDialog(kind, title, message, pct) {
    const category = ICON_CATEGORY[kind] || 'spinner';
    if (category !== lastIconCategory) {
        $('flashDialogIcon').innerHTML = flashIcons[kind] || WAIT_SPINNER;
        lastIconCategory = category;
    }
    $('flashDialogTitle').textContent = title;
    $('flashDialogMessage').textContent = message || '';
    logFlashLine(message ? `${title} -- ${message}` : title);

    const progress = $('flashProgress');
    if (kind === 'progress' && typeof pct === 'number') {
        progress.hidden = false;
        progress.classList.remove('indeterminate');
        $('flashProgressBar').style.width = `${pct}%`;
    } else if (kind === 'busy') {
        progress.hidden = false;
        progress.classList.add('indeterminate');
    } else {
        progress.hidden = true;
    }

    const closable = kind === 'success' || kind === 'error';
    $('flashDialogActions').hidden = !closable;
    $('flashDialog').classList.toggle('is-error', kind === 'error');
}

function openFlashDialog() {
    flashOk = false;
    // Not overwritten if step 4 is already shown, so the step to return to is kept.
    if (currentStep !== 4) stepBeforeFlash = currentStep;
    flashLogLines = [];
    $('flashLogContent').textContent = '';
    $('flashLog').hidden = true;
    $('flashLogToggle').textContent = tr('installer_flash_show_logs');
    goStep(4);
    setFlashDialog('busy', tr('installer_flash_state_initializing'), '');
}

// Close after a failure goes back to where the flash started; after a success step 5 is
// already shown.
function closeFlashDialog() {
    goStep(flashOk ? 1 : stepBeforeFlash);
}

function toggleFlashLog() {
    const log = $('flashLog');
    log.hidden = !log.hidden;
    $('flashLogToggle').textContent = tr(log.hidden ? 'installer_flash_show_logs' : 'installer_flash_hide_logs');
    if (!log.hidden) $('flashLogContent').scrollTop = $('flashLogContent').scrollHeight;
}

function download(name, text) {
    const blob = new Blob([text], { type: 'text/plain' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = name;
    a.click();
    URL.revokeObjectURL(url);
}

// Maps each flash.js event to the step 4 display. `details` differs with `state`: a missing or
// unexpected field falls back to the library's raw message.
function onFlashEvent(ev) {
    const chip = ev.chipFamily || '';
    switch (ev.state) {
        case 'initializing':
            setFlashDialog('busy',
                ev.details && ev.details.done
                    ? tr('installer_flash_state_connected', { chip })
                    : tr('installer_flash_state_initializing'),
                '');
            break;
        case 'preparing':
            setFlashDialog('busy', tr('installer_flash_state_preparing'), '');
            break;
        case 'erasing':
            setFlashDialog('busy', tr('installer_flash_state_erasing'), '');
            break;
        case 'writing': {
            const pct = ev.details && typeof ev.details.percentage === 'number' ? ev.details.percentage : 0;
            setFlashDialog('progress', tr('installer_flash_state_writing', { pct }), '', pct);
            break;
        }
        case 'finished':
            setFlashDialog('success', tr('installer_flash_state_finished_title'), tr('installer_flash_state_finished_body'));
            flashOk = true;
            goStep(5);
            break;
        case 'error': {
            const code = ev.details && ev.details.error;
            let msg;
            if (code === 'not_supported') msg = tr('installer_flash_error_not_supported', { chip });
            else if (code === 'failed_initialize') msg = tr('installer_flash_error_init');
            else msg = tr('installer_flash_error_generic', { message: ev.message || code || '?' });
            setFlashDialog('error', tr('installer_flash_error_title'), msg);
            break;
        }
        default:
            setFlashDialog('busy', ev.message || '', '');
    }
}

// Same path as the manual upload: an archive unpacked in the browser and handed to flash.js
// through an in-memory manifest.
async function startFlash() {
    const choix = $('fwVersion').selectedOptions[0];
    const zipUrl = choix ? choix.value : '';
    const puce = choix ? choix.dataset.puce : '';
    if (!isCompatible() || !port || !zipUrl || !puce) return;

    // The serial console keeps the port open: flash.js could not open it.
    await stopLogs();
    closeLogs();

    openFlashDialog();
    setFlashDialog('busy', tr('installer_flash_state_preparing'), '');

    const version = versionCourante();
    const codeLang = !$('langField').hidden ? $('fsLang').value : '';
    const langues = codeLang && version ? version.langues : null;
    const variante = varianteFs(version && version.langues);

    // Fetched and unpacked BEFORE touching the port: no erase if the image cannot be retrieved.
    let image;
    let imageFs = null;
    try {
        const res = await fetch(new URL(zipUrl, SITE_ROOT));
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        ({ blob: image } = await lireArchive(await res.blob()));
        if (langues) {
            const resFs = await fetch(new URL(langues.packs[codeLang][variante], SITE_ROOT));
            if (!resFs.ok) throw new Error(`HTTP ${resFs.status}`);
            ({ blob: imageFs } = await lireArchive(await resFs.blob()));
        }
    } catch (err) {
        setFlashDialog('error', tr('installer_flash_error_title'), tr('installer_flash_error_image'));
        return;
    }

    // NO port.open() here: flash.js opens the port itself (esploader.main() -> detectChip() ->
    // connect()), and an explicit open before flash() makes that fail with "Port is already
    // open". A port left open (console, interrupted attempt) is closed first.
    if (port.readable || port.writable) {
        try { await port.close(); } catch (err) { /* flash() then fails cleanly */ }
    }

    const url = URL.createObjectURL(image);
    const urlFs = imageFs ? URL.createObjectURL(imageFs) : null;
    const parts = [{ path: url, offset: 0 }];
    if (urlFs) parts.push({ path: urlFs, offset: parseInt(langues.offsets[variante], 16) });
    const manifest = {
        name: 'ESPSomfy-RTS',
        version: choix.dataset.tag || '',
        builds: [{ chipFamily: puce, parts }],
    };
    // Last argument true: full erase before writing.
    try {
        await flash(onFlashEvent, port, url, manifest, true);
    } finally {
        URL.revokeObjectURL(url);
        if (urlFs) URL.revokeObjectURL(urlFs);
    }
}

/* ------------------------------------------------------------------ Serial console */

// Web Serial only. stopLogs() awaits `logsPipe` so the port is really released before a flash
// claims it.
let logsReader = null;
let logsPipe = null;
let logsLines = [];
// Serial data arrives in USB packets, not lines: a line may span two packets and a packet may
// hold several lines. These hold the pending line and the time of its FIRST character, so a long
// line is stamped when the device started writing it.
let logsPartial = '';
let logsStamp = '';
const LOGS_BAUD = 115200;

function setLogsText(text) {
    $('logsContent').textContent = text;
}

// [HH:MM:SS] in the browser's local time: the device has no clock at boot, which is what these
// logs show.
function horodatage() {
    const d = new Date();
    const deuxChiffres = (n) => String(n).padStart(2, '0');
    return `[${deuxChiffres(d.getHours())}:${deuxChiffres(d.getMinutes())}:${deuxChiffres(d.getSeconds())}]`;
}

function appendLogs(chunk) {
    if (logsLines.length === 0 && !logsPartial) setLogsText('');
    if (!logsStamp) logsStamp = horodatage();

    // The ESP32 ends lines with either \r\n or \n, depending on the library writing.
    const morceaux = (logsPartial + chunk).split(/\r?\n/);
    // The last piece has no line end yet: it stays pending.
    logsPartial = morceaux.pop();
    for (const ligne of morceaux) {
        logsLines.push(`${logsStamp} ${ligne}`);
        logsStamp = horodatage();
    }
    if (!logsPartial) logsStamp = '';
    renderLogs();
}

function renderLogs() {
    const el = $('logsContent');
    // Stick to the bottom only if the user is already there: do not steal their scroll position.
    const stick = el.scrollTop + el.clientHeight >= el.scrollHeight - 4;
    // The pending line is shown with its timestamp before its line end, or slow output would stay
    // invisible until its last character.
    const attente = logsPartial ? `${logsLines.length ? '\n' : ''}${logsStamp} ${logsPartial}` : '';
    el.textContent = logsLines.join('\n') + attente;
    if (stick) el.scrollTop = el.scrollHeight;
}

async function openLogs() {
    if (!port) return;
    logsLines = [];
    logsPartial = '';
    logsStamp = '';
    setLogsText(tr('installer_logs_waiting'));
    $('logsOverlay').hidden = false;

    if (!port.readable) {
        try {
            await port.open({ baudRate: LOGS_BAUD });
        } catch (err) {
            setLogsText(tr('installer_logs_open_error', { message: err.message || String(err) }));
            return;
        }
    }
    readLogs();
}

// TextDecoderStream rather than decoding packet by packet: it rejoins multi-byte characters split
// across two USB packets.
async function readLogs() {
    const decoder = new TextDecoderStream();
    // Kept: it settles only once the pipe is torn down, and stopLogs() must await it before
    // closing the port.
    logsPipe = port.readable.pipeTo(decoder.writable).catch(() => {});
    logsReader = decoder.readable.getReader();
    $('logsDot').classList.add('is-live');
    try {
        for (;;) {
            const { value, done } = await logsReader.read();
            if (done) break;
            if (value) appendLogs(value);
        }
    } catch (err) {
        appendLogs(`\n[${tr('installer_logs_stopped')}] ${err.message || String(err)}\n`);
    } finally {
        $('logsDot').classList.remove('is-live');
    }
}

async function stopLogs() {
    if (logsReader) {
        try { await logsReader.cancel(); } catch (err) { /* already closed */ }
        try { logsReader.releaseLock(); } catch (err) { /* already released */ }
        logsReader = null;
    }
    if (logsPipe) {
        try { await logsPipe; } catch (err) { /* the pipe reports the cancel: expected */ }
        logsPipe = null;
    }
    if (port && (port.readable || port.writable)) {
        try { await port.close(); } catch (err) { /* the next open() then fails */ }
    }
    $('logsDot').classList.remove('is-live');
}

function closeLogs() {
    $('logsOverlay').hidden = true;
}

// Hardware reset as esptool does it: on the ESP32 auto-reset circuit RTS drives EN and DTR drives
// IO0. RTS asserted pulls EN low and resets the chip; DTR released keeps IO0 high, so it boots
// normally instead of entering the bootloader.
async function resetDevice() {
    if (!port || !port.readable) return;
    try {
        await port.setSignals({ dataTerminalReady: false, requestToSend: true });
        await new Promise((r) => setTimeout(r, 120));
        await port.setSignals({ dataTerminalReady: false, requestToSend: false });
    } catch (err) {
        appendLogs(`\n[${tr('installer_logs_reset_error')}] ${err.message || String(err)}\n`);
    }
}

function clearLogs() {
    logsLines = [];
    logsPartial = '';
    logsStamp = '';
    setLogsText('');
}

/* ------------------------------------------------------------------ Init */

function checkCompat() {
    if (!isCompatible()) {
        $('compatWarning').hidden = false;
        $('btnConnect').disabled = true;
    }
}

async function init() {
    checkCompat();
    initTabs('step2');
    initTabs('manualOverlay');
    renderHardware();

    $('btnConnect').addEventListener('click', connect);
    $('btnDisconnect').addEventListener('click', disconnect);
    $('btnToHardware').addEventListener('click', () => goStep(2));
    $('btnBackHw').addEventListener('click', () => goStep(1));
    $('btnToVersion').addEventListener('click', () => goStep(3));
    $('btnBackVer').addEventListener('click', () => goStep(2));
    $('btnRestart').addEventListener('click', () => goStep(1));
    $('btnDoneLogs').addEventListener('click', openLogs);
    $('fwVersion').addEventListener('change', () => { majPreReleaseNotice(); majLangSelect(); });
    $('startFlashBtn').addEventListener('click', startFlash);
    $('btnManual').addEventListener('click', openManualOverlay);
    $('manualClose').addEventListener('click', closeManualOverlay);
    $('manualFile').addEventListener('change', onManualFile);
    $('manualFlashBtn').addEventListener('click', startManualFlash);
    $('flashDialogClose').addEventListener('click', closeFlashDialog);
    $('flashLogToggle').addEventListener('click', toggleFlashLog);
    $('flashLogDownload').addEventListener('click', () => download('espsomfy-rts-flash-log.txt', flashLogLines.join('\n')));

    $('logsBtn').addEventListener('click', openLogs);
    $('logsClose').addEventListener('click', async () => { await stopLogs(); closeLogs(); });
    $('logsStop').addEventListener('click', stopLogs);
    $('logsClear').addEventListener('click', clearLogs);
    $('logsReset').addEventListener('click', resetDevice);
    // Include the pending line in the download.
    $('logsDownload').addEventListener('click', () => {
        const tout = logsPartial ? logsLines.concat(`${logsStamp} ${logsPartial}`) : logsLines;
        download('espsomfy-rts-serial-log.txt', tout.join('\n') + '\n');
    });

    // Close the port on leave so the device is not left locked for the next application.
    window.addEventListener('beforeunload', () => { if (port && port.readable) port.close().catch(() => {}); });

    // renderHardware() has just added data-i18n elements. layout.js's first translation may run
    // before (it does when the dictionary is cached) and leave the cards empty: run it again.
    await SiteLayout.ready;
    SiteLayout.apply();
    majOngletBoitier();
}

document.addEventListener('DOMContentLoaded', init);
