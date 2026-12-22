// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
/* ESPSomfy-RTS — geolocation page (GitHub Pages, HTTPS, which the device UI is not).
 *
 * Produces a latitude/longitude pair and hands it back to the device UI, by postMessage or as
 * ?lat=..&lon=.. URL parameters. Everything runs in the browser: the position is only sent to
 * the user's device (and the city query to Nominatim).
 *
 * Header, footer, theme and translations come from js/layout.js.
 */
'use strict';

// ISO 3166-1 alpha-2 codes of the search filter. Names come from Intl.DisplayNames in the active
// language, so adding a country needs no translation.
const COUNTRY_CODES = [
    'af', 'za', 'de', 'sa', 'ar', 'au', 'bb', 'be', 'bm', 'ca', 'cl', 'cn', 'cy', 'co', 'kr',
    'cu', 'eg', 'es', 'us', 'fj', 'fr', 'gr', 'gl', 'hk', 'in', 'id', 'ir', 'il', 'it', 'jp',
    'jo', 'lb', 'mg', 'mx', 'md', 'np', 'ng', 'nz', 'pk', 'py', 'ph', 'pt', 'gb', 'ru', 'ss',
    'lk', 'ch', 'sy', 'tn'
];

// Nominatim allows at most one request per second; this debounce keeps normal typing under it.
const SEARCH_DEBOUNCE_MS = 600;

let selectedLat = null, selectedLon = null;   // null = no position chosen yet
let searchTimeout = null;
let t = {};                                   // active language dictionary
let activeLang = 'en';

const $ = (id) => document.getElementById(id);

/* ------------------------------------------------------------------ Translations */

// layout.js translates every data-i18n element; this only redoes the labels this script builds
// itself (country list, empty coordinates). The listener is added before DOMContentLoaded so it
// catches the first 'i18n:changed' that layout.js fires.
function syncTranslations() {
    t = SiteLayout.dict;
    activeLang = SiteLayout.lang;
    setText($('coordsText'), coordsLabel());
    buildCountrySelect();
}

function coordsLabel() {
    const tpl = t.coords_empty || 'Lat : -- | Lon : --';
    return selectedLat === null ? tpl : tpl.replace('--', selectedLat).replace('--', selectedLon);
}

document.addEventListener('i18n:changed', syncTranslations);

/* ------------------------------------------------------------------ Helpers */

function setText(el, txt) { if (el) el.textContent = txt; }

function showMsg(el, txt) {
    if (!el) return;
    el.textContent = txt || '';
    el.hidden = !txt;
}

/* ------------------------------------------------------------------ Country list */

function buildCountrySelect() {
    const sel = $('country');
    if (!sel) return;
    const previous = sel.value;

    let names = null;
    try {
        names = new Intl.DisplayNames([activeLang], { type: 'region' });
    } catch (e) {
        names = null;   // no Intl.DisplayNames: keep the raw code
    }

    const items = COUNTRY_CODES.map((code) => {
        let label = code.toUpperCase();
        if (names) {
            try {
                const n = names.of(code.toUpperCase());
                if (n) label = n;
            } catch (e) { /* code unknown to the browser: keep it raw */ }
        }
        return { code, label };
    }).sort((a, b) => a.label.localeCompare(b.label, activeLang));

    sel.innerHTML = '';
    const optAll = document.createElement('option');
    optAll.value = '';
    optAll.textContent = t.all_countries || 'Tous les pays';
    sel.appendChild(optAll);
    items.forEach(({ code, label }) => {
        const o = document.createElement('option');
        o.value = code;
        o.textContent = label;
        sel.appendChild(o);
    });
    // The list is rebuilt on every language change: keep the current choice.
    sel.value = previous && COUNTRY_CODES.includes(previous) ? previous : '';
}

/* ------------------------------------------------------------------ 1. Browser geolocation */

function getGPS() {
    showMsg($('gpsError'), '');
    if (!navigator.geolocation) {
        showMsg($('gpsError'), t.err_gps_unsupported || 'Géolocalisation non supportée par votre navigateur.');
        return;
    }
    navigator.geolocation.getCurrentPosition(
        (pos) => setCoordinates(pos.coords.latitude, pos.coords.longitude),
        (err) => showMsg($('gpsError'), (t.err_gps_prefix || 'Erreur GPS : ') + err.message),
        { timeout: 10000, enableHighAccuracy: false }
    );
}

/* ------------------------------------------------------------------ 2. City search */

function runSearch() {
    const cityInput = $('citySearch');
    const box = $('suggestions');
    const query = cityInput.value.trim();
    const country = $('country') ? $('country').value : '';

    showMsg($('searchError'), '');
    if (query.length < 2) { box.style.display = 'none'; return; }

    let url = 'https://nominatim.openstreetmap.org/search'
            + `?format=json&addressdetails=1&limit=5&q=${encodeURIComponent(query)}`
            + `&accept-language=${encodeURIComponent(activeLang)}`;
    if (country) url += `&countrycodes=${encodeURIComponent(country)}`;

    fetch(url)
        .then((res) => { if (!res.ok) throw new Error('HTTP ' + res.status); return res.json(); })
        .then((data) => {
            box.innerHTML = '';
            if (!Array.isArray(data) || data.length === 0) {
                box.style.display = 'none';
                showMsg($('searchError'), t.err_no_results || 'Aucun résultat.');
                return;
            }
            data.forEach((place) => {
                const addr = place.address || {};
                const city = String(place.display_name || '').split(',')[0];
                const postcode = addr.postcode ? ` (${addr.postcode})` : '';
                const region = [addr.state || addr.county || '', addr.country || '']
                    .filter(Boolean).join(' ');

                // Text nodes, not innerHTML: the content comes from an external API.
                const item = document.createElement('div');
                item.className = 'suggestion-item';
                const strong = document.createElement('strong');
                strong.textContent = city + postcode;
                const small = document.createElement('small');
                small.textContent = region;
                item.append(strong, small);

                item.onclick = () => {
                    cityInput.value = city + postcode;
                    box.style.display = 'none';
                    setCoordinates(parseFloat(place.lat), parseFloat(place.lon));
                };
                box.appendChild(item);
            });
            box.style.display = 'block';
        })
        .catch(() => {
            box.style.display = 'none';
            showMsg($('searchError'), t.err_search_failed || 'La recherche a échoué (connexion internet requise).');
        });
}

/* ------------------------------------------------------------------ 3. Chosen coordinates */

function setCoordinates(lat, lon) {
    if (!Number.isFinite(lat) || !Number.isFinite(lon)) return;
    // 2 decimals (~1 km), the precision the device UI shows.
    selectedLat = Math.round(lat * 100) / 100;
    selectedLon = Math.round(lon * 100) / 100;

    setText($('coordsText'), coordsLabel());
    showMsg($('sendMsg'), '');

    const box = $('resultBox');
    box.classList.add('active');
    box.scrollIntoView({ behavior: 'smooth', block: 'center' });
}

/* ------------------------------------------------------------------ 4. Send back to the device */

// Hostname or IPv4 only: strict on purpose, the target is a device on the local network.
const HOSTNAME_RE = /^[a-z0-9]([a-z0-9-]*[a-z0-9])?(\.[a-z0-9]([a-z0-9-]*[a-z0-9])?)*$/i;

function buildEspUrl(rawHost) {
    let raw = (rawHost || '').trim() || 'espsomfyrts.local';
    if (!/^https?:\/\//i.test(raw)) raw = 'http://' + raw;
    // URL handles a trailing slash, a path and existing parameters (concatenation gave
    // "http://host//?lat=").
    const u = new URL(raw);
    // new URL() does not validate the hostname: "ht!tp://[bad" gives host "ht!tp" and "a b c"
    // gives "a%20b%20c". Without this check a typo would silently navigate to a bogus address.
    if (!HOSTNAME_RE.test(u.hostname)) throw new Error('invalid hostname: ' + u.hostname);
    u.searchParams.set('lat', String(selectedLat));
    u.searchParams.set('lon', String(selectedLon));
    return u.toString();
}

// Fallback: navigate to the device with ?lat=&lon=. Works with any device UI version; used when
// this page has no opener or postMessage gets no ack (see sendToESP()).
function navigateToEsp() {
    let target;
    try {
        target = buildEspUrl($('espIp').value);
    } catch (e) {
        showMsg($('sendMsg'), t.err_bad_host || 'Adresse d\'appareil invalide.');
        return;
    }
    window.location.href = target;
}

// Ample for a postMessage round trip between two tabs, short enough not to delay the fallback
// on a firmware without the ack.
const ESP_ACK_TIMEOUT_MS = 500;

function sendToESP() {
    showMsg($('sendMsg'), '');
    if (selectedLat === null) {
        showMsg($('sendMsg'), t.err_no_position || 'Choisissez d\'abord une position.');
        return;
    }

    // Tab opened by the device UI (btnGeoExternal, data-dev/js/40-general.js): post the
    // coordinates and close this tab, instead of loading a second copy of the device UI here.
    // targetOrigin '*': the device address (mDNS/IP) is unknown here, and the payload is two
    // numbers already on screen.
    //
    // This site and the firmware are deployed separately: a firmware without the 'espsomfy-geo'
    // handler would ignore the message and the tab would close having sent nothing. So close only
    // on 'espsomfy-geo-ack' (data-dev/js/00-bootstrap.js), else fall back to navigation.
    if (window.opener && !window.opener.closed) {
        try {
            let acked = false;
            const onAck = (ev) => {
                if (ev.source !== window.opener) return;
                if (!ev.data || ev.data.source !== 'espsomfy-geo-ack') return;
                acked = true;
                window.removeEventListener('message', onAck);
                window.close();
            };
            window.addEventListener('message', onAck);
            window.opener.postMessage({ source: 'espsomfy-geo', lat: selectedLat, lon: selectedLon }, '*');
            setTimeout(() => {
                if (acked) return;
                window.removeEventListener('message', onAck);
                navigateToEsp();
            }, ESP_ACK_TIMEOUT_MS);
            return;
        } catch (e) {
            // Falls through to navigation below.
        }
    }

    navigateToEsp();
}

/* ------------------------------------------------------------------ 5. Copy */

function copyCoords() {
    if (selectedLat === null) {
        showMsg($('sendMsg'), t.err_no_position || 'Choisissez d\'abord une position.');
        return;
    }
    const txt = `${selectedLat}, ${selectedLon}`;
    const done = () => showMsg($('sendMsg'), t.msg_coords_copied || 'Coordonnées copiées !');
    if (navigator.clipboard && window.isSecureContext) {
        navigator.clipboard.writeText(txt).then(done, () => showMsg($('sendMsg'), txt));
    } else {
        // No clipboard API outside a secure context (local file): show the value instead.
        showMsg($('sendMsg'), txt);
    }
}

/* ------------------------------------------------------------------ Startup */

document.addEventListener('DOMContentLoaded', () => {
    // Device address passed by the device UI (?return=http://192.168.1.x).
    const params = new URLSearchParams(window.location.search);
    const ret = params.get('return');
    if (ret) {
        const espInput = $('espIp');
        if (espInput) espInput.value = ret;
    }

    $('btnGps').addEventListener('click', getGPS);
    $('btnSend').addEventListener('click', sendToESP);
    $('btnCopy').addEventListener('click', copyCoords);

    const cityInput = $('citySearch');
    const box = $('suggestions');
    cityInput.addEventListener('input', () => {
        clearTimeout(searchTimeout);
        if (cityInput.value.trim().length < 2) { box.style.display = 'none'; return; }
        searchTimeout = setTimeout(runSearch, SEARCH_DEBOUNCE_MS);
    });
    if ($('country')) {
        $('country').addEventListener('change', () => {
            if (cityInput.value.trim().length >= 2) runSearch();
        });
    }
    document.addEventListener('click', (e) => {
        if (!cityInput.contains(e.target) && !box.contains(e.target)) box.style.display = 'none';
    });
});
