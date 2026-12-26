// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// =========================================================================
// SECTION: LONG PRESS / COMMAND REPEAT
// =========================================================================
// One document-level `mouseDown` shared by every repeating button (virtual remote, pairing, group
// linking). A missed release would keep the repeat loop sending RTS frames, and
// mouseup/touchend/touchcancel only fire when the release happens on the page, hence the extra
// signals: pointerup/pointercancel (stylus, gesture taken by the browser), mouseleave (cursor
// leaves the window), mousemove with buttons === 0 (catches a missed release), hidden tab, and
// window blur (alt-tab). blur is registered WITHOUT capture: with capture, element blurs reach
// window and a plain click on a button would stop the repeat.
// Only the primary button arms the repeat: a right click opens a context menu that swallows the
// mouseup. POINTER_HOLD_MAX_MS is the last resort if the browser sends nothing at all (pairing
// hold on Prog takes 3 s).
// No event, or a TouchEvent (it has no `button`), counts as a primary press.
const isPrimaryPress = (evt) => !evt || typeof evt.button !== 'number' || evt.button === 0;
var mouseDown = false;
const POINTER_HOLD_MAX_MS = 15000;
let pointerHoldTimer = null;
const setPointerDown = (down) => () => {
    mouseDown = down;
    if (pointerHoldTimer) { clearTimeout(pointerHoldTimer); pointerHoldTimer = null; }
    if (down) pointerHoldTimer = setTimeout(() => { pointerHoldTimer = null; mouseDown = false; }, POINTER_HOLD_MAX_MS);
};
const releasePointer = setPointerDown(false);
const pressPointer = setPointerDown(true);
document.addEventListener('mousedown', (evt) => { if (isPrimaryPress(evt)) pressPointer(); }, true);
document.addEventListener('mouseup', releasePointer, true);
document.addEventListener('touchstart', pressPointer, { capture: true, passive: true });
document.addEventListener('touchend', releasePointer, true);
document.addEventListener('touchcancel', releasePointer, true);
document.addEventListener('pointerup', releasePointer, true);
document.addEventListener('pointercancel', releasePointer, true);
document.addEventListener('mouseleave', releasePointer, true);
document.addEventListener('mousemove', (evt) => { if (mouseDown && evt.buttons === 0) releasePointer(); }, true);
document.addEventListener('visibilitychange', () => { if (document.hidden) releasePointer(); }, true);
window.addEventListener('blur', releasePointer);

let deviceUptimeSeconds = 0;
let netUptimeSeconds = 0;
let uptimeInterval = null;

// debug/info are printed only when the `enableDebugLogs` setting is on; warn/error always are.
const logger = {
    _debugEnabled: false,
    setDebugEnabled(enabled) { this._debugEnabled = !!enabled; },
    debug(...args) { if (this._debugEnabled) console.log(...args); },
    info(...args) { if (this._debugEnabled) console.info(...args); },
    warn(...args) { console.warn(...args); },
    error(...args) { console.error(...args); }
};

// `action` is a class name added to <body>, or a function. Elements matched by the selector share
// one counter, so two equivalent anchors (only one visible at a given width) can be wired at once.
function initMultiClickToggle(triggerSelector, action, requiredClicks = 3) {
    const triggers = document.querySelectorAll(triggerSelector);
    if (!triggers.length) return;

    let clickCount = 0;
    let clickTimeout;
    const fire = typeof action === 'function' ? action : () => {
        document.body.classList.add(action);
        if (typeof ui?.toast === 'function') {
            ui.toast(tr('MSG_ADVANCED_UNLOCKED'));
        }
    };

    triggers.forEach((trigger) => trigger.addEventListener('pointerdown', (e) => {
        // A control inside the trigger (a tile's buttons) keeps its own job and counts for nothing.
        if (e.button !== 0 || e.target.closest('button, a, input, select, textarea')) return;

        clickCount++;
        clearTimeout(clickTimeout);
        clickTimeout = setTimeout(() => { clickCount = 0; }, 2000);

        if (clickCount >= requiredClicks) {
            clickCount = 0;
            fire();
        }
    }));
}


// tr() never returns a falsy value for a non-empty key: it returns the key itself, so
// `tr(k) || 'text'` never reaches the right-hand side. Use trOr() for a real fallback.
window.tr = function(id) {
    if (LANG && LANG[id]) return LANG[id];
    if (LANG_FALLBACK && LANG_FALLBACK[id]) return LANG_FALLBACK[id];
    return id;
};
// Only for the few screens that can show up with no dictionary (/lang answers 503 while git.lockFS
// is held: language install or OTA). Everywhere else plain tr() is right.
window.trOr = function(id, fallback) {
    const v = tr(id);
    return v === id ? fallback : v;
};
// For a double-quoted attribute value only. < and > are left as is on purpose: help tooltips
// (bindAppTooltips) read the attribute back and render the <br>/<b>/<i> of translated strings.
window.escAttr = function(str) {
    return String(str).replace(/&/g, '&amp;').replace(/"/g, '&quot;');
};
// Apply to ANY value that does not come from the locales (names, scanned SSIDs, hostnames...).
// A scanned SSID is chosen by any nearby access point, and the CSP allows 'unsafe-inline', so
// nothing else would stop injected script from running with security.apiKey in reach.
// Read an escaped value back with .textContent, not .innerHTML, or `&` comes back as `&amp;`.
window.escHtml = function(str) {
    return String(str ?? '').replace(/[&<>"']/g, c =>
        ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c]);
};
const translator = {
    isInitialized: false,
    observer: null,

    translate(el) {
        const key = el.getAttribute('tr');
        if (!key) return;

        const text = tr(key);
        if (el.tagName === 'INPUT' || el.tagName === 'TEXTAREA') {
            el.placeholder = text;
        } else if (el.hasAttribute('title')) {
            el.title = text;
        } else if (el.hasAttribute('tr-accent')) {
            this.translateAccented(el, text);
        } else if (el.hasAttribute('tr-html')) {
            el.innerHTML = text;
        } else {
            el.textContent = text;
        }
    },
    // tr-accent="<substring>": wraps the translated text FROM that substring to the end in a
    // span.tr-accent. Splitting the key instead would break on per-language punctuation (" !",
    // "!", a leading Spanish inverted mark). Substring not found: plain text.
    translateAccented(el, text) {
        const mark = el.getAttribute('tr-accent');
        const at = mark ? text.indexOf(mark) : -1;
        el.textContent = '';
        if (at < 0) { el.textContent = text; return; }
        const span = document.createElement('span');
        span.className = 'tr-accent';
        span.textContent = text.slice(at);
        el.append(text.slice(0, at), span);
    },
    init() {
        document.querySelectorAll('[tr]').forEach(el => this.translate(el));
        if (this.isInitialized) return;

        this.observer = new MutationObserver((mutations) => {
            mutations.forEach(m => m.addedNodes.forEach(node => {
                if (node.nodeType === 1) {
                    if (node.hasAttribute('tr')) this.translate(node);
                    node.querySelectorAll('[tr]').forEach(el => this.translate(el));
                }
            }));
        });
        this.observer.observe(document.body, { childList: true, subtree: true });
        this.isInitialized = true;
    }
};
function loadLang(callback) {
    if (Object.keys(LANG).length > 0) {
        logger.debug("Language already cached, skipping reload");
        if (callback) callback();
        return;
    }
    if (!waitLoad && !waitLoadTimer) {
        waitLoadTimer = setTimeout(() => {
            waitLoadTimer = null;
            if (document.body && typeof ui !== 'undefined' && ui.waitMessage) {
                waitLoad = ui.waitMessage(document.body);
            }
        }, LANG_WAIT_OVERLAY_DELAY);
    }
    fetch(baseUrl + '/lang')
    .then(r => r.json())
    .then(dict => {
        LANG = dict;
        // A downloaded pack can be older than this UI and miss keys: the built-in language,
        // always in step with the UI, fills them in. 204 = the active language is the built-in one.
        return fetch(baseUrl + '/langDefault')
            .then(r => (r.ok && r.status !== 204) ? r.json() : null)
            .then(d => { if (d) LANG_FALLBACK = d; })
            .catch(err => logger.warn('Fallback language unavailable:', err));
    })
    .then(() => {
        translator.init();
        finishLoad(callback);
    })
    .catch(err => {
        logger.error("Failed to load language file, falling back to defaults", err);
        LANG = { "BT_LOGIN": "Login", "NO_ROOM": "No room" };
        translator.init();
        finishLoad(callback);
    });
}
function finishLoad(callback) {
    document.body.classList.add('lang-loaded');
    if (waitLoadTimer) {
        clearTimeout(waitLoadTimer);
        waitLoadTimer = null;
    }
    if (waitLoad && typeof waitLoad.remove === 'function') {
        waitLoad.remove();
    }
    waitLoad = null;
    if (callback) callback();
}
let _langManifestCache = null;
// The device's own manifest first (reachable in AP mode with no Internet), then GitHub for
// languages added after this firmware.
function loadLangManifest() {
    if (_langManifestCache) return Promise.resolve(_langManifestCache);
    return fetch(baseUrl + '/manifest.json')
    .then(r => { if (!r.ok) throw new Error('HTTP ' + r.status); return r.json(); })
    .then(manifest => { _langManifestCache = manifest; return manifest; })
    .catch(() => fetch(LANG_MANIFEST_URL)
        .then(r => r.json())
        .then(manifest => { _langManifestCache = manifest; return manifest; })
        .catch(err => { logger.error('Failed to load language manifest:', err); return null; })
    );
}
// Synchronous: reads the cached manifest, else shows the code in upper case ("DE"), never a raw
// locale key.
window.langLabel = function(code) {
    if (!code) return '';
    const native = _langManifestCache && _langManifestCache.langs
        && _langManifestCache.langs[code] && _langManifestCache.langs[code].native;
    return native || String(code).toUpperCase();
};
// A language queued in AP mode (General.setPendingLang()) is confirmed by comparing, at page load,
// the code kept in localStorage with /loginContext: no browser may have stayed open to receive the
// langDownloadComplete socket event.
let pendingLangAppliedChecked = false;
function checkPendingLangApplied(activeLang, pendingLang) {
    if (pendingLangAppliedChecked) return;
    pendingLangAppliedChecked = true;
    // The device has no TLS client: the first browser outside AP mode relays the pending language.
    // Success goes through /setLang and a reload, and the toast below shows on the next load.
    if (pendingLang && !isApMode && typeof general !== 'undefined') {
        general.relayLangDownload(pendingLang);
        return;
    }
    const watched = localStorage.getItem('pendingLangWatch');
    if (!watched) return;
    if (pendingLang) return;
    localStorage.removeItem('pendingLangWatch');
    if (activeLang === watched && typeof general !== 'undefined') general.showLangAppliedToast(watched);
}
// Active language missing from LittleFS (after an erase): settings.language still names it while
// /lang silently serves the factory language. Shown instead of the browser language suggestion.
let activeLangAvailabilityChecked = false;
function checkActiveLangAvailability(activeLang) {
    if (activeLangAvailabilityChecked) return;
    if (!activeLang) return;
    if (typeof security !== 'undefined' && security.type !== 0 && !security.authenticated) return;
    activeLangAvailabilityChecked = true;

    deviceFetch('/getInstalledLangs')
    .then(installed => {
        if (installed.includes(activeLang)) {
            checkBrowserLangSuggestion(activeLang);
            return;
        }
        if (typeof general !== 'undefined') general.showLangMissingPrompt(activeLang);
    })
    .catch(err => logger.error('Failed to check active language availability:', err));
}
let langSuggestionChecked = false;
function checkBrowserLangSuggestion(activeLang) {
    if (langSuggestionChecked) return;
    if (typeof security !== 'undefined' && security.type !== 0 && !security.authenticated) return;
    // Never in AP mode: no language can be installed from there.
    if (isApMode) return;
    langSuggestionChecked = true;

    const browserLang = ((navigator.language || navigator.userLanguage || 'en').split('-')[0] || '').toLowerCase();
    if (!browserLang || browserLang === activeLang) return;
    if (localStorage.getItem('langPromptDismissed_' + browserLang) === '1') return;

    Promise.all([
        loadLangManifest(),
        deviceFetch('/getInstalledLangs').catch(() => [])
    ])
    .then(([manifest, installed]) => {
        if (!manifest || !manifest.langs || !manifest.langs[browserLang]) return;
        if (installed.includes(browserLang)) return;
        if (typeof general !== 'undefined') general.showBrowserLangPrompt(browserLang, manifest.langs[browserLang]);
    })
    .catch(err => logger.error('Failed to check browser language suggestion:', err));
}
// Browser relay: the device cannot reach the Internet, so the browser fetches the JSON from
// raw.githubusercontent.com (CORS allowed, unlike release assets), gzips it and posts it to
// /uploadLang.
async function gzipCompress(text) {
    const stream = new Blob([text]).stream().pipeThrough(new CompressionStream('gzip'));
    return await new Response(stream).blob();
}
// Pinned to the running firmware's tag (window.__fwVersionTag) so an older firmware does not get
// newer keys and labels from the latest copy, published on Pages: used only when the tag lacks the
// file or no tag is known.
async function fetchGithubRawContent(path) {
    const tag = window.__fwVersionTag;
    if (tag) {
        const pinnedUrl = `${GITHUB_RAW_ROOT}${tag}/${path}`;
        const r = await fetch(pinnedUrl);
        if (r.ok) return r.text();
        logger.debug(`Language source absent at tag ${tag}, falling back to the Pages copy:`, pinnedUrl);
    }
    const fallbackUrl = PAGES_ROOT + path;
    const r2 = await fetch(fallbackUrl);
    if (!r2.ok) throw new Error('HTTP ' + r2.status);
    return r2.text();
}
// One error per stage: the message is appended to the user-facing error, the only way to tell
// "no Internet on this phone" from a device-side failure. The `github-fetch-failed` prefix is
// tested by general.relayLangDownload().
async function relayLangViaBrowser(code) {
    if (typeof CompressionStream === 'undefined') {
        throw new Error('unsupported: CompressionStream API not available in this browser');
    }
    const manifest = await loadLangManifest();
    if (!manifest) {
        throw new Error('manifest-fetch-failed: no Internet route to raw.githubusercontent.com from this device');
    }
    const info = manifest.langs && manifest.langs[code];
    if (!info || !info.path) {
        throw new Error('unknown-language: ' + code + ' not in the manifest');
    }

    let text;
    try {
        text = await fetchGithubRawContent(info.path);
    } catch (err) {
        throw new Error('github-fetch-failed: no Internet route to raw.githubusercontent.com from this device (' + err.message + ')');
    }

    const gzBlob = await gzipCompress(text);
    await uploadLangGzBlob(code, gzBlob);
}
async function uploadLangGzBlob(code, gzBlob) {
    const fd = new FormData();
    fd.append('file', gzBlob, code + '.json.gz');
    let upResp;
    try {
        upResp = await fetch(baseUrl + '/uploadLang?code=' + code, { method: 'POST', body: fd, headers: { apikey: security.apiKey || '' } });
    } catch (err) {
        throw new Error('upload-failed: device unreachable from this browser (' + err.message + ')');
    }
    if (upResp.status === 409) {
        const err = new Error(tr('ERR_LANG_NO_SPACE'));
        err.code = 'lang-limit';
        throw err;
    }
    let json;
    try {
        json = await upResp.json();
    } catch (err) {
        throw new Error('upload-bad-response: HTTP ' + upResp.status);
    }
    if (json.status !== 'ok') {
        throw new Error('upload-rejected: ' + (json.error || json.desc || ('HTTP ' + upResp.status)));
    }
}
// Last resort when neither the device nor the browser can reach GitHub: a file fetched elsewhere.
// gzip is detected by its magic bytes, not the extension, and sent as is: /uploadLang checks the
// same header and would reject a double gzip.
async function importLangFileManually(code, file) {
    let buf;
    try {
        buf = await file.arrayBuffer();
    } catch (err) {
        throw new Error('read-failed: cannot read the selected file (' + err.message + ')');
    }
    const bytes = new Uint8Array(buf);
    const isGzip = bytes.length >= 2 && bytes[0] === 0x1F && bytes[1] === 0x8B;

    if (isGzip) {
        if (typeof DecompressionStream === 'undefined') {
            throw new Error('unsupported: DecompressionStream API not available in this browser, cannot check this .gz file');
        }
        let text;
        try {
            const ds = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
            text = await new Response(ds).text();
        } catch (err) {
            throw new Error('invalid-gzip: the selected .gz file is corrupt or unreadable (' + err.message + ')');
        }
        try {
            JSON.parse(text);
        } catch (err) {
            throw new Error('invalid-json: the selected .gz file does not contain valid JSON');
        }
        await uploadLangGzBlob(code, new Blob([bytes]));
        return;
    }

    let text;
    try {
        text = new TextDecoder('utf-8').decode(bytes);
    } catch (err) {
        throw new Error('read-failed: cannot read the selected file (' + err.message + ')');
    }
    try {
        JSON.parse(text);
    } catch (err) {
        throw new Error('invalid-json: the selected file is not valid JSON');
    }
    const gzBlob = await gzipCompress(text);
    await uploadLangGzBlob(code, gzBlob);
}
// mode: netMode of /loginContext, "ap" | "eth" | "wifi".
function updateNetUptimeLabel(mode) {
    const key = mode === 'ap' ? 'TOPBAR_NET_AP' : mode === 'eth' ? 'TOPBAR_NET_ETH' : 'TOPBAR_NET_WIFI';
    const text = tr(key);
    document.querySelectorAll('.net-uptime-label').forEach(el => {
        if (el.hasAttribute('title')) el.title = text;
        else el.textContent = text;
    });
}
function displayUptime(totalSeconds, className) {
    const elements = document.querySelectorAll('.' + className);
    if (elements.length === 0 || isNaN(totalSeconds)) return;

    let seconds = parseInt(totalSeconds, 10);
    let days = Math.floor(seconds / (24 * 3600));
    seconds %= (24 * 3600);
    let hours = Math.floor(seconds / 3600);
    seconds %= 3600;
    let minutes = Math.floor(seconds / 60);

    const fH = hours.toString().padStart(2, '0');
    const fM = minutes.toString().padStart(2, '0');
    const fS = (seconds % 60).toString().padStart(2, '0');
    const timeString = `${days}${tr('UNIT_DAY')} ${fH}${tr('UNIT_HOUR')} ${fM}${tr('UNIT_MIN')} ${fS}${tr('UNIT_SEC')}`;

    elements.forEach(el => {
        el.textContent = timeString;
    });
}
function displayUptimeShort(totalSeconds) {
    const elements = document.querySelectorAll('.uptime-short');
    if (elements.length === 0 || isNaN(totalSeconds)) return;
    const t = parseInt(totalSeconds, 10);
    const d = Math.floor(t / 86400), h = Math.floor((t % 86400) / 3600), m = Math.floor((t % 3600) / 60), s = t % 60;
    const p2 = n => String(n).padStart(2, '0');
    let text;
    if (d) text = `${d} ${tr('UNIT_DAY')} ${p2(h)}:${p2(m)}:${p2(s)}`;
    else if (h) text = `${h}:${p2(m)}:${p2(s)}`;
    else if (m) text = `${m} ${tr('UNIT_MIN')} ${p2(s)} ${tr('UNIT_SEC')}`;
    else text = `${s} ${tr('UNIT_SEC')}`;
    elements.forEach(el => { el.textContent = text; });
}
function setSidebarRadioState(on) {
    const cell = get('sidebarRadioStatus');
    if (!cell) return;
    cell.classList.toggle('is-off', !on);
    get('sidebarRadioDot')?.classList.toggle('is-up', on);
    get('sidebarRadioDot')?.classList.toggle('is-down', !on);
    cell.title = tr(on ? 'RADIO_ACTIVITY_TOOLTIP' : 'RADIO_DISABLED');
    cell.querySelector('.sb-foot-val').textContent = tr(on ? 'LANG_MODAL_ACTIVE' : 'DISABLED_F');
}
var errors = [
    { code: -10, key: 'ERR_PIN_TRANSCEIVER' },
    { code: -11, key: 'ERR_PIN_ETHERNET' },
    { code: -12, key: 'ERR_PIN_MOTOR' },
    // The UI usually catches -14 before sending (remoteAddressOwner): this entry is for direct REST calls.
    { code: -13, key: 'ERR_PIN_UNUSABLE' },
    { code: -14, key: 'ERR_REMOTE_ADDRESS_IN_USE' },
    // SomfyShadeController::linkListener, which also returns -14 for an equipment or group address.
    { code: -15, key: 'ERR_LISTENER_ADDRESS' },
    { code: -16, key: 'ERR_LISTENER_FULL' },
    { code: -17, key: 'ERR_LISTENER_REPEATER' },
    { code: -18, key: 'ERR_REPEATER_FULL' },
    { code: -19, key: 'ERR_REMOTES_FULL' },
    { code: -21, key: 'ERR_GIT_FLASH_WRITE' },
    { code: -22, key: 'ERR_GIT_FLASH_ERASE' },
    { code: -23, key: 'ERR_GIT_FLASH_READ' },
    { code: -24, key: 'ERR_GIT_SPACE' },
    { code: -25, key: 'ERR_GIT_FILE_SIZE' },
    { code: -26, key: 'ERR_GIT_TIMEOUT' },
    { code: -27, key: 'ERR_GIT_MD5' },
    { code: -28, key: 'ERR_GIT_MAGIC_BYTE' },
    { code: -29, key: 'ERR_GIT_ACTIVATE' },
    { code: -30, key: 'ERR_GIT_PARTITION' },
    { code: -31, key: 'ERR_GIT_ARGUMENT' },
    { code: -32, key: 'ERR_GIT_ABORTED' },
    { code: -40, key: 'ERR_GIT_HTTP' },
    { code: -41, key: 'ERR_GIT_BUFFER' },
    { code: -42, key: 'ERR_GIT_CONNECT' },
    { code: -43, key: 'ERR_GIT_DL_TIMEOUT' },
    { code: -46, key: 'ERR_GIT_LOW_HEAP' },
    { code: -47, key: 'ERR_LANG_NO_SPACE' }
].map(err => {

    return {
        code: err.code,
        key: err.key,
        get desc() { return tr(this.key); }
    };
});
document.oncontextmenu = (event) => {
    if (event.target && event.target.tagName.toLowerCase() === 'input' && (event.target.type.toLowerCase() === 'text' || event.target.type.toLowerCase() === 'password'))
        return;
    else {
        event.preventDefault(); event.stopPropagation(); return false;
    }
};
Number.prototype.round = function (dec) { return Number(Math.round(this + 'e' + dec) + 'e-' + dec); };
Number.prototype.fmt = function (format, empty) {
    if (isNaN(this)) return empty || '';
    if (typeof format === 'undefined') return this.toString();
    let isNegative = this < 0;
    let tok = ['#', '0'];
    let pfx = '', sfx = '', fmt = format.replace(/[^#\.0\,]/g, '');
    let dec = fmt.lastIndexOf('.') > 0 ? fmt.length - (fmt.lastIndexOf('.') + 1) : 0,
    fw = '', fd = '', vw = '', vd = '', rw = '', rd = '';
    let val = String(Math.abs(this).round(dec));
    let ret = '', commaChar = ',', decChar = '.';
    for (var i = 0; i < format.length; i++) {
        let c = format.charAt(i);
        if (c === '#' || c === '0' || c === '.' || c === ',')
            break;
        pfx += c;
    }
    for (let i = format.length - 1; i >= 0; i--) {
        let c = format.charAt(i);
        if (c === '#' || c === '0' || c === '.' || c === ',')
            break;
        sfx = c + sfx;
    }
    if (dec > 0) {
        let dp = val.lastIndexOf('.');
        if (dp === -1) {
            val += '.'; dp = 0;
        }
        else
            dp = val.length - (dp + 1);
        while (dp < dec) {
            val += '0';
            dp++;
        }
        fw = fmt.substring(0, fmt.lastIndexOf('.'));
        fd = fmt.substring(fmt.lastIndexOf('.') + 1);
        vw = val.substring(0, val.lastIndexOf('.'));
        vd = val.substring(val.lastIndexOf('.') + 1);
        let ds = val.substring(val.lastIndexOf('.'), val.length);
        for (let i = 0; i < fd.length; i++) {
            if (fd.charAt(i) === '#' && vd.charAt(i) !== '0') {
                rd += vd.charAt(i);
                continue;
            } else if (fd.charAt(i) === '#' && vd.charAt(i) === '0') {
                var np = vd.substring(i);
                if (np.match('[1-9]')) {
                    rd += vd.charAt(i);
                    continue;
                }
                else
                    break;
            }
            else if (fd.charAt(i) === '0' || fd.charAt(i) === '#')
                rd += vd.charAt(i);
        }
        if (rd.length > 0) rd = decChar + rd;
    }
    else {
        fw = fmt;
        vw = val;
    }
    var cg = fw.lastIndexOf(',') >= 0 ? fw.length - fw.lastIndexOf(',') - 1 : 0;
    var nw = Math.abs(Math.floor(this.round(dec)));
    if (!(nw === 0 && fw.substr(fw.length - 1) === '#') || fw.substr(fw.length - 1) === '0') {
        var gc = 0;
        for (let i = vw.length - 1; i >= 0; i--) {
            rw = vw.charAt(i) + rw;
            gc++;
            if (gc === cg && i !== 0) {
                rw = commaChar + rw;
                gc = 0;
            }
        }
        if (fw.length > rw.length) {
            var pstart = fw.indexOf('0');
            if (pstart >= 0) {
                var plen = fw.length - pstart;
                var pos = fw.length - rw.length - 1;
                while (rw.length < plen) {
                    let pc = fw.charAt(pos);
                    if (pc === ',') pc = commaChar;
                    rw = pc + rw;
                    pos--;
                }
            }
        }
    }
    if (isNegative) rw = '-' + rw;
    if (rd.length === 0 && rw.length === 0) return '';
    return pfx + rw + rd + sfx;
};
// Port of SunCalc::calculate() (src/SunCalc.cpp): any fix must be made in both copies.
// Returns UTC minutes since midnight, or null on a polar night or day.
function computeSunUtcMinutes(lat, lon, date) {
    const rad = d => d * Math.PI / 180;
    const deg = r => r * 180 / Math.PI;

    let y = date.getFullYear(), m = date.getMonth() + 1;
    const d = date.getDate();
    if (m <= 2) { y -= 1; m += 12; }
    const a = Math.floor(y / 100);
    const b = 2 - a + Math.floor(a / 4);
    const jd = Math.floor(365.25 * (y + 4716)) + Math.floor(30.6001 * (m + 1)) + d + b - 1524.5;
    const jc = (jd - 2451545.0) / 36525.0;

    let gml = (280.46646 + jc * (36000.76983 + jc * 0.0003032)) % 360.0;
    if (gml < 0) gml += 360.0;
    const gma = 357.52911 + jc * (35999.05029 - 0.0001537 * jc);
    const ecc = 0.016708634 - jc * (0.000042037 + 0.0000001267 * jc);
    const gmaRad = rad(gma);
    const ctr = Math.sin(gmaRad) * (1.914602 - jc * (0.004817 + 0.000014 * jc))
              + Math.sin(2 * gmaRad) * (0.019993 - 0.000101 * jc)
              + Math.sin(3 * gmaRad) * 0.000289;
    const al = gml + ctr - 0.00569 - 0.00478 * Math.sin(rad(125.04 - 1934.136 * jc));
    const oe = 23.0 + (26.0 + (21.448 - jc * (46.815 + jc * (0.00059 - jc * 0.001813))) / 60.0) / 60.0;
    const oc = oe + 0.00256 * Math.cos(rad(125.04 - 1934.136 * jc));
    const decl = deg(Math.asin(Math.sin(rad(oc)) * Math.sin(rad(al))));

    const vy = Math.pow(Math.tan(rad(oc / 2.0)), 2);
    const eot = 4.0 * deg(
        vy * Math.sin(2 * rad(gml))
        - 2 * ecc * Math.sin(gmaRad)
        + 4 * ecc * vy * Math.sin(gmaRad) * Math.cos(2 * rad(gml))
        - 0.5 * vy * vy * Math.sin(4 * rad(gml))
        - 1.25 * ecc * ecc * Math.sin(2 * gmaRad));

    const cosH = Math.cos(rad(90.833)) / (Math.cos(rad(lat)) * Math.cos(rad(decl)))
               - Math.tan(rad(lat)) * Math.tan(rad(decl));
    if (cosH > 1.0 || cosH < -1.0) return null;
    const ha = deg(Math.acos(cosH));

    const solarNoon = 720.0 - 4.0 * lon - eot;
    return { sunriseUtcMinutes: solarNoon - 4.0 * ha, sunsetUtcMinutes: solarNoon + 4.0 * ha };
}
function formatSunTime(utcMinutes) {
    if (utcMinutes === undefined || utcMinutes === null || isNaN(utcMinutes)) return '--:--';

    const now = new Date();
    // Round to the second THEN truncate to the minute, like SunCalc::toEpoch() + localtime_r() in
    // the firmware: rounding to the nearest minute would show one minute later than the trigger.
    const totalSeconds = Math.round(utcMinutes * 60);
    const flooredMinutes = Math.floor(totalSeconds / 60);
    const utcDate = new Date(Date.UTC(
        now.getFullYear(),
        now.getMonth(),
        now.getDate(),
        0,
        flooredMinutes
    ));

    return utcDate.toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
}
// Same rounding as formatSunTime(), as local minutes so a sunOffset can be added before display.
function sunUtcMinutesToLocal(utcMinutes) {
    if (utcMinutes === undefined || utcMinutes === null || isNaN(utcMinutes)) return null;
    const now = new Date();
    const totalSeconds = Math.round(utcMinutes * 60);
    const flooredMinutes = Math.floor(totalSeconds / 60);
    const utcDate = new Date(Date.UTC(now.getFullYear(), now.getMonth(), now.getDate(), 0, flooredMinutes));
    return utcDate.getHours() * 60 + utcDate.getMinutes();
}
function formatMinutesOfDay(totalMinutes) {
    if (totalMinutes === null || totalMinutes === undefined || isNaN(totalMinutes)) return { main: '--:--', ampm: '', full: '--:--' };
    totalMinutes = ((totalMinutes % 1440) + 1440) % 1440;
    const d = new Date();
    d.setHours(Math.floor(totalMinutes / 60), totalMinutes % 60, 0, 0);
    const parts = new Intl.DateTimeFormat([], { hour: '2-digit', minute: '2-digit' }).formatToParts(d);
    let hour = '', minute = '', ampm = '';
    parts.forEach(p => {
        if (p.type === 'hour') hour = p.value;
        else if (p.type === 'minute') minute = p.value;
        else if (p.type === 'dayPeriod') ampm = p.value;
    });
    const main = `${hour}:${minute}`;
    return { main, ampm, full: ampm ? `${main}\u00a0${ampm}` : main };
}
// bit0 = Sunday ... bit6 = Saturday (tm_wday), listed Monday first.
const SCHEDULE_DAY_DEFS = [
    { bit: 2, key: 'SCHEDULE_MON' }, { bit: 4, key: 'SCHEDULE_TUE' }, { bit: 8, key: 'SCHEDULE_WED' },
    { bit: 16, key: 'SCHEDULE_THU' }, { bit: 32, key: 'SCHEDULE_FRI' }, { bit: 64, key: 'SCHEDULE_SAT' }, { bit: 1, key: 'SCHEDULE_SUN' }
];
function makeBool(val) {
    if (typeof val === 'boolean') return val;
    if (typeof val === 'undefined') return false;
    if (typeof val === 'number') return val >= 1;
    if (typeof val === 'string') {
        if (val === '') return false;
        switch (val.toLowerCase().trim()) {
            case 'on':
            case 'true':
            case 'yes':
            case 'y':
                return true;
            case 'off':
            case 'false':
            case 'no':
            case 'n':
                return false;
        }
        if (!isNaN(parseInt(val, 10))) return parseInt(val, 10) >= 1;
    }
    return false;
}
var httpStatusText = { '200': 'OK', '400': 'Bad Request', '401': 'Unauthorized', '403': 'Forbidden', '404': 'Not Found', '413': 'Payload Too Large', '500': 'Internal Server Error', '503': 'Service Unavailable' };
function noteAuthFailure(err) {
    if (!err || err.htmlError !== 401) return;
    if (typeof security !== 'undefined' && security.handleUnauthorized) security.handleUnauthorized();
}
function _xhrError(xhr, method, url, data) {
    let err = xhr.response || {};
    if (typeof err !== 'object' || err === null) err = {};
    err.htmlError = xhr.status || 500;
    // Status 0: no response at all (device unreachable), which the 500 above hides.
    if (!xhr.status) err.noResponse = true;
    err.service = `${method} ${url}`;
    if (typeof data !== 'undefined') err.data = data;
    if (typeof err.desc === 'undefined') err.desc = xhr.statusText || httpStatusText[xhr.status || 500];
    noteAuthFailure(err);
    return err;
}
// With responseType='json' an unparsable 200 body throws nothing: xhr.response is just null and
// would reach the success branch. Only JSON responses are checked: a 200 with no body is also null.
function _jsonUnreadable(xhr) {
    return xhr.response === null && (xhr.getResponseHeader('content-type') || '').indexOf('json') >= 0;
}
// A string `code`: serviceError() shows ERR_<code> from the locales, `desc` until that key exists.
// htmlError stays the status received (200): the body is at fault, not the HTTP exchange.
function _malformedError(xhr, method, url, data) {
    let err = {
        htmlError: xhr.status || 200,
        service: `${method} ${url}`,
        code: 'RESP_MALFORMED',
        desc: 'The device returned a response that could not be read.'
    };
    if (typeof data !== 'undefined') err.data = data;
    logger.error('Malformed response:', method, url);
    return err;
}
// fetch() counterpart of the XHR helpers: adds the apikey header and rejects with the same
// error object, ready for ui.serviceError().
function deviceFetch(url, opts) {
    const options = Object.assign({}, opts);
    options.headers = Object.assign({}, options.headers, { apikey: (typeof security !== 'undefined' ? security.apiKey : '') || '' });
    const service = `${(options.method || 'GET').toUpperCase()} ${url}`;
    return fetch(baseUrl + url, options).then(resp => {
        return resp.text().then(txt => {
            if (!resp.ok) {
                let err = {};
                // The body can be empty (401) or not JSON.
                try { err = txt ? JSON.parse(txt) : {}; } catch (e) { /* not JSON */ }
                err.htmlError = resp.status;
                err.service = service;
                if (typeof err.desc === 'undefined') err.desc = resp.statusText || httpStatusText[resp.status] || httpStatusText['500'];
                noteAuthFailure(err);
                throw err;
            }
            if (!txt) return {};
            try { return JSON.parse(txt); }
            catch (e) { throw { htmlError: resp.status, service: service, desc: httpStatusText['500'] }; }
        });
    });
}
function getJSON(url, cb) {
    let xhr = new XMLHttpRequest();
    logger.debug('GET', url);
    xhr.open('GET', baseUrl.length > 0 ? `${baseUrl}${url}` : url, true);
    xhr.setRequestHeader('apikey', security.apiKey);
    xhr.responseType = 'json';
    xhr.onload = () => {
        if (xhr.status !== 200) cb(_xhrError(xhr, 'GET', url), null);
        else if (_jsonUnreadable(xhr)) cb(_malformedError(xhr, 'GET', url), null);
        else cb(null, xhr.response);
    };
    xhr.onerror = () => cb(_xhrError(xhr, 'GET', url), null);
    xhr.send();
}
// The button just pressed shows the wait of the *Sync request it starts. Safari does not focus a
// clicked button, hence the click listener.
let _lastPress = null;
document.addEventListener('click', (e) => {
    const b = e.target instanceof Element ? e.target.closest('button') : null;
    // Busy button (ui.busy): no second send, by mouse or Enter.
    if (b && b.classList.contains('is-busy')) { e.preventDefault(); e.stopImmediatePropagation(); return; }
    _lastPress = b ? { b, t: Date.now() } : null;
}, true);
// In the button if it is still on screen (not in a closing window), else the wait overlay after
// `delay` ms.
function _syncWait(msgKey, delay) {
    const p = _lastPress;
    if (p && Date.now() - p.t < 1000 && p.b.isConnected && p.b.getClientRects().length && !p.b.closest('.overlay-exit'))
        return ui.busy(p.b);
    let overlay = null;
    const show = () => { overlay = ui.waitMessage(get('divContainer'), msgKey); };
    const t = delay ? setTimeout(show, delay) : show();
    return () => { clearTimeout(t); if (overlay) overlay.remove(); };
}
function getJSONSync(url, cb) {
    const done = _syncWait('WAIT_MSG_LOADING', 400);
    try {
        let xhr = new XMLHttpRequest();
        logger.debug('GET', url);
        xhr.responseType = 'json';
        // done() before the callback: an exception in it would leave the wait shown for good, and
        // the callback may disable the button that carries the wait.
        xhr.onload = () => {
            done();
            if (xhr.status !== 200) cb(_xhrError(xhr, 'GET', url), null);
            else if (_jsonUnreadable(xhr)) cb(_malformedError(xhr, 'GET', url), null);
            else cb(null, xhr.response);
        };
        xhr.onerror = () => { done(); cb(_xhrError(xhr, 'GET', url), null); };
        xhr.onabort = done;
        xhr.open('GET', baseUrl.length > 0 ? `${baseUrl}${url}` : url, true);
        xhr.setRequestHeader('apikey', security.apiKey);
        xhr.send();
    } catch (err) { ui.serviceError(get('divContainer'), err); }
}

function putJSON(url, data, cb) {
    let xhr = new XMLHttpRequest();
    logger.debug('PUT', url, data);
    xhr.open('PUT', baseUrl.length > 0 ? `${baseUrl}${url}` : url, true);
    xhr.responseType = 'json';
    xhr.setRequestHeader('Content-Type', 'application/json; charset=utf-8');
    xhr.setRequestHeader('Accept', 'application/json');
    xhr.setRequestHeader('apikey', security.apiKey);
    xhr.onload = () => {
        if (xhr.status !== 200) cb(_xhrError(xhr, 'PUT', url, data), null);
        else if (_jsonUnreadable(xhr)) cb(_malformedError(xhr, 'PUT', url, data), null);
        else cb(null, xhr.response);
    };
    xhr.onerror = () => {
        logger.error('PUT failed:', url, xhr.status, xhr.statusText);
        cb(_xhrError(xhr, 'PUT', url, data), null);
    };
    xhr.send(JSON.stringify(data));
}
function putJSONSync(url, data, cb) {
    const done = _syncWait('WAIT_MSG_SAVING', 0);
    try {
        let xhr = new XMLHttpRequest();
        logger.debug('PUT', url, data);
        xhr.open('PUT', baseUrl.length > 0 ? `${baseUrl}${url}` : url, true);
        xhr.responseType = 'json';
        xhr.setRequestHeader('Content-Type', 'application/json; charset=utf-8');
        xhr.setRequestHeader('Accept', 'application/json');
        xhr.setRequestHeader('apikey', security.apiKey);
        xhr.onload = () => {
            done();   // see getJSONSync
            if (xhr.status !== 200) cb(_xhrError(xhr, 'PUT', url, data), null);
            else if (_jsonUnreadable(xhr)) cb(_malformedError(xhr, 'PUT', url, data), null);
            else cb(null, xhr.response);
        };
        xhr.onerror = () => {
            logger.error('PUT failed:', url, xhr.status, xhr.statusText);
            done();
            cb(_xhrError(xhr, 'PUT', url, data), null);
        };
        xhr.send(JSON.stringify(data));
    } catch (err) { ui.serviceError(get('divContainer'), err); }
}
