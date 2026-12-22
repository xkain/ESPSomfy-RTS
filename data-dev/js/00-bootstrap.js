// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
//var hst = '192.168.1.56';
//var hst = '192.168.4.1';
var hst = '192.168.1.42';
//var hst = '192.168.1.49';
//var hst = '192.168.2.232';

var _rooms = [];
let LANG = {};
// Language built into the firmware, used key by key when the active language (a downloaded pack,
// possibly older) does not have a key yet.
let LANG_FALLBACK = {};
// Dev mode: data-dev/ served from file:// or a local server, with API and WebSocket calls sent
// to the real device at `hst`.
const isDevHost = window.location.protocol === 'file:' || ['localhost', '127.0.0.1'].includes(window.location.hostname);
var baseUrl = isDevHost ? `http://${hst}` : '';
// Replaced at build time by the repository that builds the image (tools/repo_identity.py): a test
// repository reads its own catalogues, the official one its own. Kept as is in data-dev/.
const GITHUB_REPO = 'xkain/ESPSomfy-RTS';
const PAGES_ROOT = `https://${GITHUB_REPO.split('/')[0].toLowerCase()}.github.io/${GITHUB_REPO.split('/')[1]}/`;
const GITHUB_RAW_ROOT = `https://raw.githubusercontent.com/${GITHUB_REPO}/`;
const GITHUB_RELEASES_URL = `https://github.com/${GITHUB_REPO}/releases`;
// Published on Pages by tools/pages/mirror_ota.py. The browser downloads the image and posts it to
// /updateFirmware: Pages sends Access-Control-Allow-Origin: *, GitHub release assets do not.
// Paths in the catalogue are relative to this URL.
const OTA_CATALOG_URL = PAGES_ROOT + 'ota/index.json';
// navigator.geolocation needs a secure context, and the device serves plain HTTP: location is
// detected on this HTTPS page (online/geolocalisation/, renaming that folder breaks this URL).
const GEO_HELPER_URL = PAGES_ROOT + 'geolocalisation/';
const GEO_HELPER_ORIGIN = new URL(GEO_HELPER_URL).origin;
const DOC_BASE_URL = PAGES_ROOT + 'guide/';
// Fallback for when postMessage cannot be used (popup blocked, page opened by hand, opener
// dropped): ?lat=&lon= is kept for general.loadGeneral() and removed from the URL at once so a
// reload does not apply it again.
let _pendingGeoFromUrl = null;
(function() {
    const params = new URLSearchParams(window.location.search);
    if (!params.has('lat') || !params.has('lon')) return;
    const lat = parseFloat(params.get('lat'));
    const lon = parseFloat(params.get('lon'));
    if (!isNaN(lat) && !isNaN(lon) && lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180) {
        _pendingGeoFromUrl = { lat, lon };
    }
    params.delete('lat');
    params.delete('lon');
    const qs = params.toString();
    history.replaceState(null, '', window.location.pathname + (qs ? '?' + qs : '') + window.location.hash);
})();
// The geo page posts the coordinates and closes itself only after 'espsomfy-geo-ack' (sendToESP()
// in online/js/geo.js): online/ and the firmware ship separately, so an older firmware that ignores
// the message must not let the tab close with nothing sent. The fields are filled, not saved.
window.addEventListener('message', (event) => {
    if (event.origin !== GEO_HELPER_ORIGIN) return;
    const d = event.data;
    if (!d || d.source !== 'espsomfy-geo') return;
    const lat = Number(d.lat), lon = Number(d.lon);
    if (!Number.isFinite(lat) || lat < -90 || lat > 90) return;
    if (!Number.isFinite(lon) || lon < -180 || lon > 180) return;
    general.applyGeoPrefill({ lat, lon });
    event.source?.postMessage({ source: 'espsomfy-geo-ack' }, event.origin);
});
// Native names of every project language, including ones the loaded translation lacks. Read from
// the Pages copy on purpose (pages.yml): unlike language content (fetchGithubRawContent), it is not
// pinned to the firmware tag, and no branch has to carry it.
const LANG_MANIFEST_URL = PAGES_ROOT + 'locales/manifest.json';
// Same cap as MAX_INSTALLED_LANGS (WebI18n.cpp), factory language included.
const LANG_MAX_INSTALLED = 3;
// Default IP of the device's own access point (first boot, no Wi-Fi configured).
const isApMode = window.location.hostname === '192.168.4.1';
var waitLoad;
var waitLoadTimer;
const LANG_WAIT_OVERLAY_DELAY = 1200;
const get = id => document.getElementById(id);

