// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
const DASH_PERMS = ['GES', 'EGS', 'SGE', 'SEG', 'GSE', 'ESG'];
const DASH_HIDE = { S: 4, G: 8, E: 16 };
const DASH_H = { S: 11, G: 20, E: 30 };
function dashCols(blocks, desk) {
    const n = blocks.length, sizes = n < 2 || !desk ? [n] : n === 2 ? [1, 1] : [[3], [1, 2], [2, 1], [1, 1, 1]][desk];
    let i = 0;
    return sizes.map(s => blocks.slice(i, i += s));
}
function dashRect(c, x, y, w, h, rx = 1.6) {
    return `<rect class="${c}" x="${x.toFixed(1)}" y="${y.toFixed(1)}" width="${Math.max(w, 0).toFixed(1)}" height="${Math.max(h, 0).toFixed(1)}" rx="${rx}"/>`;
}
class General {
    initialized = false;
    appVersion = 'v3.0.0';
    reloadApp = false;
    _currentSecurityType = 0;
    // Languages whose browser relay failed with github-fetch-failed (no Internet from this
    // browser): renderLangCatalog() offers a manual file import instead. Reset by openLangManager().
    _manualImportPending = new Set();
    _feedbackListenersBound = false;
    init() {
        if (this.initialized) return;

        const savedTheme = localStorage.getItem('themeMode') || '0';
        this._savedTheme = savedTheme;
        this.applyTheme(savedTheme);
        this._defaultAccent = this.readAccent();
        const savedColor = localStorage.getItem('accentColor');
        if (savedColor) {
            document.documentElement.style.setProperty('--color-accent', savedColor);
        }
        this.bindAccentColor(savedColor || this._defaultAccent);
        this._initCatColors();
        this.applyFeedbackPrefs();
        this.applyTileCodes();
        this.setAppVersion();
        this.setTimeZones();
        this._bindGeneralPage();
        if (sockIsOpen && ui.isConfigOpen()) socket.send('join:0');
        ui.toElement(get('divSystemSettings'), {
            general: { username: '', password: '', posixZone: 'UTC0', ntpServer: 'pool.ntp.org' }
        });

        this.initialized = true;
    }
    // =====================================================================
    // SECTION: GENERAL PAGE (tabs, identity column, change counter)
    // =====================================================================
    _bindGeneralPage() {
        const page = get('divSystemOptions');
        this._tabs = bindGenTabs({ tabs: 'genTabs', panels: 'genPanels', pager: 'genPager', prev: 'btnGenPrev', next: 'btnGenNext', route: 'divSystemOptions' });
        [['genTheme', 'selThemeMode'], ['genSidebar', 'selSidebarMode']].forEach(([name, id]) => page.querySelectorAll(`input[name="${name}"]`).forEach(r => r.addEventListener('change', () => {
            const sel = get(id);
            sel.value = r.value;
            sel.dispatchEvent(new Event('change', { bubbles: true }));
        })));
        get('selSidebarMode').addEventListener('change', (e) => sidebar.useMode(+e.target.value));
        get('cbTileCodes').addEventListener('change', (e) => document.documentElement.toggleAttribute('data-tile-codes', e.target.checked));
        get('genSwatches').addEventListener('click', (e) => {
            const sw = e.target.closest('.gen-swatch');
            if (!sw) return;
            const input = get('fldAccentColor');
            input.value = sw.dataset.color;
            input.dispatchEvent(new Event('input', { bubbles: true }));
            input.dispatchEvent(new Event('change', { bubbles: true }));
        });
        get('selTimeZone').addEventListener('change', () => this._renderHero());
        // Deferred: watchDirty's listener sits on the ancestor #divSystemSettings and runs after
        // this one, so the field just marked is only counted on the next tick.
        ['input', 'change'].forEach(evt => page.addEventListener(evt, () => setTimeout(() => this.updateDirtyCount(), 0)));
        this._bindGeo();
        this._saveBar = new SaveBar(page, { onSave: () => this.setGeneral(), onRevert: () => this.revertGeneral() });
        // The Security page has its own save bar; Revert redraws from the saved state.
        const sec = get('divSecurity');
        ['input', 'change'].forEach(evt => sec.addEventListener(evt, () => setTimeout(() => this.updateSecurityDirty(), 0)));
        this._secBar = new SaveBar(sec, { onSave: () => this.saveSecurity(), onRevert: () => this.renderSecurityTile() });
        this.renderSecurityTile();
    }
    // Differences between input and saved state; secrets are never shown in clear.
    updateSecurityDirty() {
        if (!this._secBar) return;
        const sec = get('divSecurity');
        sec.querySelectorAll('.is-dirty').forEach(el => el.classList.remove('is-dirty'));
        const diffs = [], mark = (el, d) => { if (el) el.classList.add('is-dirty'); diffs.push(d); };
        const saved = this._currentSecurityType || 0;
        const radio = sec.querySelector('input[name="secTypeGroup"]:checked');
        const type = radio ? parseInt(radio.value, 10) : saved;
        if (type !== saved) mark(radio, { label: tr('SECURITY_TILE_MODE'), from: this._securityLabel(saved), to: this._securityLabel(type) });
        if (type === 1 && secretPinValue(sec.querySelectorAll('#divPopupPin .pin-digit')).length) mark(sec.querySelector('.pin-digit-row'), { label: tr('SECURITY_PIN_CODE'), from: '', to: '', secret: true });
        if (type === 2) {
            const user = get('fldUsername'), savedUser = (this._securityData && this._securityData.username) || '';
            if (user && user.value !== savedUser) mark(user, { label: tr('SECURITY_USERNAME'), from: savedUser, to: user.value });
            const pwd = get('fldPassword'), again = get('fldRenterPassword');
            if ((pwd && secretValue(pwd)) || (again && secretValue(again))) mark(pwd, { label: tr('SECURITY_PASSWORD'), from: '', to: '', secret: true });
        }
        const cb = get('cbSecureConfigOnly'), savedCfg = !!(this._securityData && this._securityData.permissions && this._securityData.permissions.configOnly);
        if (type !== 0 && cb && cb.checked !== savedCfg) mark(cb, { label: tr('SECURITY_SECURE_CONFIG_ONLY'), from: tr(savedCfg ? 'BT_YES' : 'BT_NO'), to: tr(cb.checked ? 'BT_YES' : 'BT_NO') });
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this._secBar.update(diffs);
    }
    showGeneralTab(i) {
        this._tabs.show(i);
    }
    // Security is saved separately (saveSecurity) and is not part of this list. Theme, colour and
    // position have their own saved reference; feedback prefs live in the browser.
    _generalFields() {
        const s = this._lastSettings || {};
        const page = get('divSystemOptions');
        const radios = (name) => Array.from(page.querySelectorAll(`input[name="${name}"]`));
        const radioVal = (name) => radios(name).find(r => r.checked)?.value || '';
        const radioText = (name) => (v) => radios(name).find(r => r.value === String(v))?.nextElementSibling.textContent || v;
        const yesNo = (v) => tr(v ? 'BT_YES' : 'BT_NO');
        const tz = get('selTimeZone');
        const tzText = (v) => Array.from(tz.options).find(o => o.value === v)?.text || v;
        const geo = this._geoSettings || { geoLat: 99, geoLon: 0 };
        const geoSet = geo.geoLat >= -90 && geo.geoLat <= 90;
        const num = (v) => v === '' || isNaN(parseFloat(v)) ? v : String(parseFloat(v));
        const fb = this.getFeedbackPrefs();
        const fbStyle = (on, style) => on ? (style === 'flash' ? 'flash' : 'scale') : 'off';
        const field = (label, els, saved, now, show = (v) => v, same = (a, b) => a === b) => ({ label, els, saved, now, show, same });
        return [
            field('GENERAL_NTP_SERVER', [get('fldNtptimesever')], s.ntpServer || '', get('fldNtptimesever').value),
            field('GENERAL_TIMEZONE', [tz], s.posixZone || '', tz.value, tzText),
            field('GEO_LAT', [get('inputGeoLat')], geoSet ? geo.geoLat.toFixed(2) : '', get('inputGeoLat').value.trim(), undefined, (a, b) => num(a) === num(b)),
            field('GEO_LON', [get('inputGeoLon')], geoSet ? geo.geoLon.toFixed(2) : '', get('inputGeoLon').value.trim(), undefined, (a, b) => num(a) === num(b)),
            field('GENERAL_DISPLAY_MODE', [get('selThemeMode'), ...radios('genTheme')], String(this._savedTheme ?? '0'), get('selThemeMode').value, radioText('genTheme')),
            field('GENERAL_SIDEBAR', [get('selSidebarMode'), ...radios('genSidebar')], String(s.sidebarMode ?? 0), get('selSidebarMode').value, radioText('genSidebar')),
            field('GENERAL_COLOR', [get('fldAccentColor')], (this._savedAccent || '').toLowerCase(), get('fldAccentColor').value.toLowerCase()),
            field('GENERAL_CAT_CUSTOM', [get('cbCatColors')], !!this._catSaved, get('cbCatColors').checked, yesNo),
            ...General.CATS.map((k, i) => field(General.CAT_LABELS[i], [this._catInputs()[i]], this._catColor(this._catSaved, i), this._catColor(this._readCatColors(), i))),
            field('FEEDBACK_VISUAL_COMMANDS', radios('genFbCommands'), fbStyle(fb.visualCommands, fb.styleCommands), radioVal('genFbCommands'), radioText('genFbCommands')),
            field('FEEDBACK_VISUAL_UI', radios('genFbUi'), fbStyle(fb.visualUI, fb.style), radioVal('genFbUi'), radioText('genFbUi')),
            field('FEEDBACK_VISUAL_FORMS', [get('cbFeedbackForms')], !!fb.visualForms, get('cbFeedbackForms').checked, yesNo),
            field('FEEDBACK_HAPTIC_TOGGLE', [get('cbFeedbackHaptic')], !!fb.haptic, get('cbFeedbackHaptic').checked, yesNo),
            field('GENERAL_TILE_CODES', [get('cbTileCodes')], this.getTileCodes(), get('cbTileCodes').checked, yesNo)
        ];
    }
    // A field set back to its saved value loses .is-dirty too, so the leave guard
    // (confirmDiscardChanges) and the save bar agree.
    updateDirtyCount() {
        if (!this._saveBar) return;
        const diffs = [];
        if (this._generalReady) this._generalFields().forEach(f => {
            f.els.forEach(el => el.classList.remove('is-dirty'));
            if (f.same(f.saved, f.now)) return;
            (f.els.find(el => el.checked) || f.els[0]).classList.add('is-dirty');
            diffs.push({ label: tr(f.label), from: f.show(f.saved), to: f.show(f.now) });
        });
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this._saveBar.update(diffs);
    }
    _clearPageDirty() {
        const sec = get('divSecurity');
        get('divSystemSettings').querySelectorAll('.is-dirty').forEach(el => { if (!sec.contains(el)) el.classList.remove('is-dirty'); });
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this.updateDirtyCount();
    }
    revertGeneral() {
        if (this._lastSettings) ui.toElement(get('divSystemOptions'), { general: this._lastSettings });
        this._renderGeo();
        this._renderFeedback();
        this._renderTileCodes();
        this.revertClientPreviews();
        this._clearPageDirty();
        this._renderHero();
    }
    // "Leave without saving" restores the saved values: the bar compares values and would
    // otherwise reappear when coming back to the page.
    discardChanges(scope) {
        if (!scope || scope.contains(get('divSystemOptions'))) this.revertGeneral();
        else this.revertClientPreviews(scope);
        if (!scope || scope.contains(get('fwAutoRebootTile'))) firmware.revertAutoReboot();
    }
    onHostnameSaved(host) {
        this._lastSettings = Object.assign(this._lastSettings || {}, { hostname: host });
        this._renderHero();
    }
    _renderHero() {
        const set = (id, v) => { const el = get(id); if (el) el.textContent = v; };
        set('genChipLang', get('currentLangDisplay')?.textContent || '');
        const tz = get('selTimeZone');
        set('genChipTz', tz && tz.selectedIndex >= 0 ? tz.options[tz.selectedIndex].text : '');
        const theme = document.querySelector('input[name="genTheme"]:checked');
        set('genChipTheme', theme ? theme.nextElementSibling.textContent : '');
        set('genHeroSum', ['genChipLang', 'genChipTheme'].map(id => get(id)?.textContent).filter(Boolean).join(' · '));
        this._renderClock();
        if (!this._clockTimer) this._clockTimer = setInterval(() => this._renderClock(), 15000);
    }
    _renderClock() {
        const zone = get('genChipTz')?.textContent || undefined, lang = document.documentElement.lang || undefined, now = new Date();
        const fmt = (o) => { try { return new Intl.DateTimeFormat(lang, Object.assign({ timeZone: zone }, o)).format(now); } catch (e) { return new Intl.DateTimeFormat(lang, o).format(now); } };
        const day = fmt({ weekday: 'long', day: 'numeric', month: 'long' });
        const clock = get('genHeroClock'), date = get('genHeroDate');
        if (clock) clock.textContent = fmt({ hour: '2-digit', minute: '2-digit' });
        if (date) date.textContent = [day.charAt(0).toUpperCase() + day.slice(1), zone].filter(Boolean).join(' · ');
    }
    readAccent() {
        const v = getComputedStyle(document.documentElement).getPropertyValue('--color-accent').trim();
        return /^#[0-9a-f]{6}$/i.test(v) ? v : '#1a5fb4';
    }
    bindAccentColor(saved) {
        const input = get('fldAccentColor');
        if (!input) return;
        this._savedAccent = saved;
        input.value = saved;
        this._syncSwatches();
        input.addEventListener('input', (e) => {
            document.documentElement.style.setProperty('--color-accent', e.target.value);
            this._syncSwatches();
        });
    }
    _syncSwatches() {
        const v = (get('fldAccentColor')?.value || '').toLowerCase();
        document.querySelectorAll('#genSwatches .gen-swatch').forEach(b => b.classList.toggle('selected', b.dataset.color === v));
    }
    revertAccentPreview(scope) {
        if (!this._savedAccent) return;
        const input = get('fldAccentColor');
        if (scope && !(input && scope.contains(input))) return;
        document.documentElement.style.setProperty('--color-accent', this._savedAccent);
        if (input) input.value = this._savedAccent;
        this._syncSwatches();
    }
    revertThemePreview(scope) {
        if (!this._savedTheme) return;
        const sel = get('selThemeMode');
        if (scope && !(sel && scope.contains(sel))) return;
        this.applyTheme(this._savedTheme);
    }
    static CATS = ['equipement', 'groupe', 'piece', 'scene', 'planning'];
    static CAT_LABELS = ['SUBTAB_DEVICES', 'SUBTAB_GROUPS', 'SUBTAB_ROOMS', 'SUBTAB_SCENES', 'SUBTAB_SCHEDULES'];
    _initCatColors() {
        const st = document.documentElement.style, cached = General.CATS.map(k => st.getPropertyValue('--cat-' + k));
        General.CATS.forEach(k => st.removeProperty('--cat-' + k));
        const cs = getComputedStyle(document.documentElement);
        this._catDef = General.CATS.map(k => cs.getPropertyValue('--cat-' + k).trim().toLowerCase());
        General.CATS.forEach((k, i) => { if (cached[i]) st.setProperty('--cat-' + k, cached[i]); });
        this._catSaved = localStorage.getItem('catColors') || '';
        this._renderCatColors(this._catSaved);
        get('cbCatColors').addEventListener('change', (e) => {
            if (!e.target.checked) this._catInputs().forEach((el, i) => { el.value = this._catDef[i]; });
            this._renderCatColors(e.target.checked ? this._catInputs().map(el => el.value.toLowerCase()).join('') : '');
            this.applyCatColors(this._readCatColors());
        });
        get('genCatList').addEventListener('input', () => this.applyCatColors(this._readCatColors()));
    }
    _catInputs() { return Array.from(document.querySelectorAll('#genCatList input')); }
    _catColor(str, i) { return str ? str.substr(i * 7, 7) : this._catDef[i]; }
    _readCatColors() { return get('cbCatColors').checked ? this._catInputs().map(el => el.value.toLowerCase()).join('') : ''; }
    _renderCatColors(str) {
        get('cbCatColors').checked = !!str;
        this._catInputs().forEach((el, i) => { el.value = this._catColor(str, i); el.disabled = !str; });
    }
    applyCatColors(str) {
        const st = document.documentElement.style;
        General.CATS.forEach((k, i) => { if (str) st.setProperty('--cat-' + k, this._catColor(str, i)); else st.removeProperty('--cat-' + k); });
        document.documentElement.classList.toggle('cat-custom', !!str);
    }
    _setCatSaved(str) {
        this._catSaved = str;
        if (str) localStorage.setItem('catColors', str); else localStorage.removeItem('catColors');
    }
    revertCatPreview(scope) {
        const cb = get('cbCatColors');
        if (scope && !(cb && scope.contains(cb))) return;
        this._renderCatColors(this._catSaved);
        this.applyCatColors(this._catSaved);
    }
    revertSidebarPreview(scope) {
        const sel = get('selSidebarMode');
        if (scope && !(sel && scope.contains(sel))) return;
        const v = (this._lastSettings || {}).sidebarMode || 0;
        sel.value = v;
        this._syncSidebarRadios();
        sidebar.useMode(v);
    }
    _syncSidebarRadios() {
        const v = get('selSidebarMode').value;
        document.querySelectorAll('input[name="genSidebar"]').forEach(r => { r.checked = r.value === v; });
    }
    sidebarSaved(v) {
        this._lastSettings = Object.assign(this._lastSettings || {}, { sidebarMode: v });
        get('selSidebarMode').value = v;
        this._syncSidebarRadios();
        this.updateDirtyCount();
    }
    revertClientPreviews(scope) {
        this.revertAccentPreview(scope);
        this.revertThemePreview(scope);
        this.revertSidebarPreview(scope);
        this.revertCatPreview(scope);
        this.revertTileCodesPreview(scope);
    }
    revertTileCodesPreview(scope) {
        const cb = get('cbTileCodes');
        if (scope && !scope.contains(cb)) return;
        cb.checked = this.getTileCodes();
        this.applyTileCodes();
    }
    applyTheme(val) {
        if (val === '1') {
            document.documentElement.setAttribute('data-theme', 'dark');
        } else if (val === '2') {
            document.documentElement.setAttribute('data-theme', 'light');
        } else {
            const dark = window.matchMedia('(prefers-color-scheme: dark)').matches;
            document.documentElement.setAttribute('data-theme', dark ? 'dark' : 'light');
        }
        const sel = get('selThemeMode');
        if (sel) sel.value = val;
        document.querySelectorAll('input[name="genTheme"]').forEach(r => { r.checked = r.value === String(val); });
        this._renderHero();
    }
    // =====================================================================
    // SECTION: HAPTIC & VISUAL FEEDBACK (#genFeedbackTile on the General page)
    // =====================================================================
    // Browser-only preference, never sent to the firmware: one JSON blob in localStorage, like
    // cardUIPrefs() (70-somfy.js). Theme and accent colour are stored on the device
    // (themeMode/accentColor); localStorage only caches them for the first paint.
    // Stored locally, but applied by the page's Save button like server settings (setGeneral()).
    static FEEDBACK_PREFS_DEFAULT = { haptic: true, visualCommands: true, visualUI: true, visualForms: true, style: 'scale', styleCommands: 'scale' };
    getFeedbackPrefs() {
        let saved = {};
        try { saved = JSON.parse(localStorage.getItem('feedbackPrefs') || '{}'); } catch (e) { saved = {}; }
        return Object.assign({}, General.FEEDBACK_PREFS_DEFAULT, saved);
    }
    setFeedbackPrefs(patch) {
        const merged = Object.assign(this.getFeedbackPrefs(), patch);
        localStorage.setItem('feedbackPrefs', JSON.stringify(merged));
        this.applyFeedbackPrefs();
    }
    // The data-feedback-* attributes on <html> are all the CSS needs (base.css).
    applyFeedbackPrefs() {
        const p = this.getFeedbackPrefs();
        const root = document.documentElement;
        root.setAttribute('data-feedback-commands', p.visualCommands ? 'on' : 'off');
        root.setAttribute('data-feedback-ui', p.visualUI ? 'on' : 'off');
        root.setAttribute('data-feedback-forms', p.visualForms ? 'on' : 'off');
        root.setAttribute('data-feedback-style', p.style === 'flash' ? 'flash' : 'scale');
        root.setAttribute('data-feedback-style-commands', p.styleCommands === 'flash' ? 'flash' : 'scale');
        this._bindFeedbackListeners();
    }
    // Vibration cannot be done in CSS: one global delegated listener, bound once, rather than a
    // vibrate() in every click handler. Buttons pulse on pointerdown; form fields (.dirty-target)
    // on focusin, never on each keystroke.
    _bindFeedbackListeners() {
        if (this._feedbackListenersBound) return;
        this._feedbackListenersBound = true;

        const HAPTIC_PRESS_SELECTOR = '.btn-somfy-svg, .animScale, .welcomeCard, .radioBtnPrec, [close], button';
        const vibrate = () => {
            if (this.getFeedbackPrefs().haptic && navigator.vibrate) navigator.vibrate(15);
        };
        document.addEventListener('pointerdown', (e) => {
            if (e.target.closest(HAPTIC_PRESS_SELECTOR)) vibrate();
        }, { passive: true });
        document.addEventListener('focusin', (e) => {
            const el = e.target;
            if (/^(INPUT|SELECT|TEXTAREA)$/.test(el.tagName) && el.closest('.dirty-target')) vibrate();
        });
    }
    // navigator.vibrate exists on most desktop browsers even without a vibration motor: require
    // a touch screen too.
    _hapticSupported() {
        const hasTouch = ('ontouchstart' in window) || navigator.maxTouchPoints > 0;
        return !!navigator.vibrate && hasTouch;
    }
    _renderFeedback() {
        const tile = get('genFeedbackTile');
        if (!tile) return;
        const p = this.getFeedbackPrefs();
        const pick = (name, on, style) => {
            const v = on ? (style === 'flash' ? 'flash' : 'scale') : 'off';
            tile.querySelectorAll(`input[name="${name}"]`).forEach(r => { r.checked = r.value === v; });
        };
        pick('genFbCommands', p.visualCommands, p.styleCommands);
        pick('genFbUi', p.visualUI, p.style);
        get('cbFeedbackForms').checked = p.visualForms;
        const haptic = get('cbFeedbackHaptic');
        const supported = this._hapticSupported();
        haptic.checked = p.haptic;
        haptic.disabled = !supported;
        get('genHapticDesc').textContent = tr(supported ? 'FEEDBACK_HAPTIC_TOGGLE_DESC' : 'FEEDBACK_HAPTIC_UNSUPPORTED');
    }
    _readFeedback() {
        const radio = (name) => get('genFeedbackTile').querySelector(`input[name="${name}"]:checked`)?.value || 'scale';
        const cmd = radio('genFbCommands'), ui = radio('genFbUi');
        // "None" turns the effect off but keeps the previous style for when it is turned back on.
        const prev = this.getFeedbackPrefs();
        return {
            haptic: get('cbFeedbackHaptic').checked,
            visualCommands: cmd !== 'off',
            styleCommands: cmd === 'off' ? prev.styleCommands : cmd,
            visualUI: ui !== 'off',
            style: ui === 'off' ? prev.style : ui,
            visualForms: get('cbFeedbackForms').checked
        };
    }
    // Tile codes (81-tile-refs.js) stay searchable when hidden; the badge is opt-in, per browser,
    // so the documentation screenshots match the default screen.
    getTileCodes() { try { return localStorage.getItem('tileCodes') === '1'; } catch (e) { return false; } }
    setTileCodes(on) {
        try { localStorage.setItem('tileCodes', on ? '1' : '0'); } catch (e) { /* storage denied */ }
        this.applyTileCodes();
    }
    applyTileCodes() { document.documentElement.toggleAttribute('data-tile-codes', this.getTileCodes()); }
    _renderTileCodes() { get('cbTileCodes').checked = this.getTileCodes(); }
    reload() {
        let addMetaTag = (name, content) => {
            let meta = document.createElement('meta');
            meta.httpEquiv = name;
            meta.content = content;
            document.getElementsByTagName('head')[0].appendChild(meta);
        };
        addMetaTag('pragma', 'no-cache');
        addMetaTag('expires', '0');
        addMetaTag('cache-control', 'no-cache');
        document.location.reload();
    }
    timeZones = [
        "Africa/Cairo|EET-2",
        "Africa/Johannesburg|SAST-2",
        "Africa/Juba|CAT-2",
        "Africa/Lagos|WAT-1",
        "Africa/Mogadishu|EAT-3",
        "Africa/Tunis|CET-1",
        "America/Adak|HST10HDT,M3.2.0,M11.1.0",
        "America/Anchorage|AKST9AKDT,M3.2.0,M11.1.0",
        "America/Asuncion|<-04>4<-03>,M10.1.0/0,M3.4.0/0",
        "America/Bahia_Banderas|CST6CDT,M4.1.0,M10.5.0",
        "America/Barbados|AST4",
        "America/Bermuda|AST4ADT,M3.2.0,M11.1.0",
        "America/Cancun|EST5",
        "America/Central_Time|CST6CDT,M3.2.0,M11.1.0",
        "America/Chihuahua|MST7MDT,M4.1.0,M10.5.0",
        "America/Eastern_Time|EST5EDT,M3.2.0,M11.1.0",
        "America/Godthab|<-03>3<-02>,M3.5.0/-2,M10.5.0/-1",
        "America/Havana|CST5CDT,M3.2.0/0,M11.1.0/1",
        "America/Mexico_City|CST6",
        "America/Miquelon|<-03>3<-02>,M3.2.0,M11.1.0",
        "America/Mountain_Time|MST7MDT,M3.2.0,M11.1.0",
        "America/Pacific_Time|PST8PDT,M3.2.0,M11.1.0",
        "America/Phoenix|MST7",
        "America/Santiago|<-04>4<-03>,M9.1.6/24,M4.1.6/24",
        "America/St_Johns|NST3:30NDT,M3.2.0,M11.1.0",
        "Antarctica/Troll|<+00>0<+02>-2,M3.5.0/1,M10.5.0/3",
        "Asia/Amman|EET-2EEST,M2.5.4/24,M10.5.5/1",
        "Asia/Beirut|EET-2EEST,M3.5.0/0,M10.5.0/0",
        "Asia/Colombo|<+0530>-5:30",
        "Asia/Damascus|EET-2EEST,M3.5.5/0,M10.5.5/0",
        "Asia/Gaza|EET-2EEST,M3.4.4/50,M10.4.4/50",
        "Asia/Hong_Kong|HKT-8",
        "Asia/Jakarta|WIB-7",
        "Asia/Jayapura|WIT-9",
        "Asia/Jerusalem|IST-2IDT,M3.4.4/26,M10.5.0",
        "Asia/Kabul|<+0430>-4:30",
        "Asia/Karachi|PKT-5",
        "Asia/Kathmandu|<+0545>-5:45",
        "Asia/Kolkata|IST-5:30",
        "Asia/Makassar|WITA-8",
        "Asia/Manila|PST-8",
        "Asia/Seoul|KST-9",
        "Asia/Shanghai|CST-8",
        "Asia/Tehran|<+0330>-3:30",
        "Asia/Tokyo|JST-9",
        "Atlantic/Azores|<-01>1<+00>,M3.5.0/0,M10.5.0/1",
        "Australia/Adelaide|ACST-9:30ACDT,M10.1.0,M4.1.0/3",
        "Australia/Brisbane|AEST-10",
        "Australia/Darwin|ACST-9:30",
        "Australia/Eucla|<+0845>-8:45",
        "Australia/Lord_Howe|<+1030>-10:30<+11>-11,M10.1.0,M4.1.0",
        "Australia/Melbourne|AEST-10AEDT,M10.1.0,M4.1.0/3",
        "Australia/Perth|AWST-8",
        "Etc/GMT-1|<+01>-1",
        "Etc/GMT-2|<+02>-2",
        "Etc/GMT-3|<+03>-3",
        "Etc/GMT-4|<+04>-4",
        "Etc/GMT-5|<+05>-5",
        "Etc/GMT-6|<+06>-6",
        "Etc/GMT-7|<+07>-7",
        "Etc/GMT-8|<+08>-8",
        "Etc/GMT-9|<+09>-9",
        "Etc/GMT-10|<+10>-10",
        "Etc/GMT-11|<+11>-11",
        "Etc/GMT-12|<+12>-12",
        "Etc/GMT-13|<+13>-13",
        "Etc/GMT-14|<+14>-14",
        "Etc/GMT+0|GMT0",
        "Etc/GMT+1|<-01>1",
        "Etc/GMT+2|<-02>2",
        "Etc/GMT+3|<-03>3",
        "Etc/GMT+4|<-04>4",
        "Etc/GMT+5|<-05>5",
        "Etc/GMT+6|<-06>6",
        "Etc/GMT+7|<-07>7",
        "Etc/GMT+8|<-08>8",
        "Etc/GMT+9|<-09>9",
        "Etc/GMT+10|<-10>10",
        "Etc/GMT+11|<-11>11",
        "Etc/GMT+12|<-12>12",
        "Etc/UTC|UTC0",
        "Europe/Athens|EET-2EEST,M3.5.0/3,M10.5.0/4",
        "Europe/Berlin|CEST-1CET,M3.2.0/2:00:00,M11.1.0/2:00:00",
        "Europe/Brussels|CET-1CEST,M3.5.0,M10.5.0/3",
        "Europe/Chisinau|EET-2EEST,M3.5.0,M10.5.0/3",
        "Europe/Dublin|IST-1GMT0,M10.5.0,M3.5.0/1",
        "Europe/Lisbon|WET0WEST,M3.5.0/1,M10.5.0",
        "Europe/London|GMT0BST,M3.5.0/1,M10.5.0",
        "Europe/Moscow|MSK-3",
        "Europe/Paris|CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00",
        "Indian/Cocos|<+0630>-6:30",
        "Pacific/Auckland|NZST-12NZDT,M9.5.0,M4.1.0/3",
        "Pacific/Chatham|<+1245>-12:45<+1345>,M9.5.0/2:45,M4.1.0/3:45",
        "Pacific/Easter|<-06>6<-05>,M9.1.6/22,M4.1.6/22",
        "Pacific/Fiji|<+12>-12<+13>,M11.2.0,M1.2.3/99",
        "Pacific/Guam|ChST-10",
        "Pacific/Honolulu|HST10",
        "Pacific/Marquesas|<-0930>9:30",
        "Pacific/Midway|SST11",
        "Pacific/Norfolk|<+11>-11<+12>,M10.1.0,M4.1.0/3"
    ];
    loadGeneral() {
        // divSystemSettings holds both General and Device: checkForUpdate and enableDebugLogs
        // live in Device, which saves them separately (firmware.setOption).
        const pnl = get('divSystemSettings');

        getJSONSync('/modulesettings', (err, settings) => {
            if (err) {
                logger.error('Failed to load general settings:', err);
                return;
            }
            logger.setDebugEnabled(settings.enableDebugLogs);
            logger.debug('General settings loaded:', settings);

            firmware.renderVersion(settings.fwVersion);
            get('spanHwVersion').innerText = settings.chipModel.length > 0 ? '-' + settings.chipModel : '';
            get('divContainer').setAttribute('data-chipmodel', settings.chipModel);

            // initPins() after data-chipmodel: loadPins() reads it to pick the pin table (pinMaps).
            // The generic ESP32 table excludes GPIO 3 and 6-9, so a valid C3 pin would show as GPIO 2.
            if (typeof somfy !== 'undefined') somfy.initPins();
            // Board token of the release asset name, computed by the firmware (FwInfo::boardToken);
            // see assetNameParts() in 95-firmware.js.
            get('divContainer').setAttribute('data-assetdevice', settings.assetDevice || '');

            if (settings.hardwareProfile) {
                get('divContainer').setAttribute('data-hardwareprofile', settings.hardwareProfile);
                get('info-hwprofile').innerText = tr(settings.hardwareProfile);
            }
            this.setAppVersion();

            // The LED window (LedOverlay()) is outside #divSystemSettings: keep its state for the
            // window and the tile badge.
            this._ledSettings = { ledPin: settings.ledPin, ledActiveLow: settings.ledActiveLow, ledAddressable: settings.ledAddressable,
                                  ledColorActivity: settings.ledColorActivity, ledColorOrder: settings.ledColorOrder, ledRfBlink: settings.ledRfBlink };
            window.__ledPin = typeof settings.ledPin === 'number' ? settings.ledPin : -1;
            this.updateLedBadge();

            // Position for sunrise/sunset schedules: geoLat=99 is the firmware's "not set" value.
            this._geoSettings = { geoLat: settings.geoLat, geoLon: settings.geoLon };
            this._renderGeo();
            this._renderFeedback();
            this._renderTileCodes();
            this._lastSettings = settings;
            firmware.renderAutoReboot(settings);

            // Dashboard prefs (somfy.openDashOrder()) are stored on the device so they follow the
            // user across browsers.
            this._dashboardPrefs = {
                headerMobileDisplay: typeof settings.headerMobileDisplay === 'number' ? settings.headerMobileDisplay : 0,
                showRadioActivity: !!settings.showRadioActivity,
                // On by default in the firmware: a missing value means true.
                showMovementIndicator: settings.showMovementIndicator !== false,
                dashCompact: (parseInt(settings.dashCompact, 10) || 0) & 7,
                ...this._dashLayoutPrefs(parseInt(settings.dashLayout, 10) || 0)
            };
            this.applyDashboardPrefs(this._dashboardPrefs);
            this._homeName = (settings.homeName || '').trim();
            if (typeof somfy !== 'undefined') somfy.applyHomeName();
            const dashOrder = (parseInt(settings.dashOrder, 10) || 0) & 31;
            if (dashOrder !== (this._dashOrder || 0)) {
                this._dashOrder = dashOrder;
                if (typeof somfy !== 'undefined' && somfy.shades) somfy._cfgRefresh('room');
                if (typeof somfy !== 'undefined' && somfy.scenes) somfy.renderDashScenes();
            }
            this._dashHideS = (settings.dashHideS || 0) >>> 0;
            this._dashHideG = (settings.dashHideG || 0) >>> 0;
            if (typeof somfy !== 'undefined') somfy.applyDashHidden();
            // The starting mobile tab applies once only: replaying it on every loadGeneral() would
            // pull the user away from the tab they are on.
            if (!this._startTabApplied) {
                this._startTabApplied = true;
                if (typeof somfy !== 'undefined' && typeof somfy.switchMobileTab === 'function') {
                    somfy.switchMobileTab(somfy.dashFirstTab());
                }
            }

            this._generalReady = false;
            loadLang(() => {
                ui.toElement(pnl, { general: settings });
                // uPnP lives in Connection > Advanced, outside #divSystemSettings.
                get('cbSsdpBroadcast').checked = !!settings.ssdpBroadcast;

                this.populateLangSelect(settings.language);
                this._renderHero();
                this._generalReady = true;
                this.updateDirtyCount();
            });
            if (settings.accentColor) {
                this._savedAccent = settings.accentColor;
                localStorage.setItem('accentColor', settings.accentColor);
            }
            else {
                this._savedAccent = this._defaultAccent;
                localStorage.removeItem('accentColor');
            }
            if (typeof settings.themeMode !== 'undefined') {
                this._savedTheme = String(settings.themeMode);
                localStorage.setItem('themeMode', this._savedTheme);
            }
            this._setCatSaved(settings.catColors || '');
            this.revertClientPreviews();

            watchDirty(pnl);
            // Back from the external position page (GEO_HELPER_URL): prefill after watchDirty so it
            // counts as an unsaved change; never save without the user.
            if (_pendingGeoFromUrl) {
                const prefill = _pendingGeoFromUrl;
                _pendingGeoFromUrl = null;
                this.applyGeoPrefill(prefill);
            }
            this.updateDirtyCount();
        });
    }

    setAppVersion() { const el = get('spanAppVersion'); if (el) el.innerText = this.appVersion; }
    setTimeZones() {
        const dd = get('selTimeZone');
        dd.innerHTML = this.timeZones.map(tz => {
            const [city, code] = tz.split('|');
            return `<option value="${code}">${city}</option>`;
        }).join('');

        dd.value = 'UTC0';
    }
    setGeneral(done) {
        let valid = true;
        let pnl = get('divSystemSettings');
        let obj = ui.fromElement(pnl).general;
        logger.setDebugEnabled(obj.enableDebugLogs);
        if (valid && typeof obj.ntpServer === 'string' && obj.ntpServer.length > 64) {
            ui.fieldError('fldNtptimesever', tr('ERR_NTP_LENGTH'));
            valid = false;
        }
        const geo = valid ? this._readGeo() : null;
        if (valid && !geo) valid = false;
        if (valid) {
            obj.geoLat = geo.geoLat;
            obj.geoLon = geo.geoLon;
            obj.catColors = this._readCatColors();
            putJSONSync('/setgeneral', obj, (err, response) => {
                if (err) {
                    if (err.code === 'GEO_LAT_INVALID') ui.fieldError('inputGeoLat', tr('ERR_GEO_LAT_INVALID'));
                    else if (err.code === 'GEO_LON_INVALID') ui.fieldError('inputGeoLon', tr('ERR_GEO_LON_INVALID'));
                    else ui.serviceError(err);
                } else {
                    ui.toast(tr('MSG_SAVE_SUCCESS'));
                    logger.debug('General settings saved:', response);
                    if (obj.accentColor) {
                        this._savedAccent = obj.accentColor;
                        localStorage.setItem('accentColor', obj.accentColor);
                    }
                    if (typeof obj.themeMode !== 'undefined') {
                        this._savedTheme = String(obj.themeMode);
                        localStorage.setItem('themeMode', this._savedTheme);
                    }
                    this._setCatSaved(obj.catColors);
                    const r2 = (v) => Math.round(v * 100) / 100;
                    this._geoSettings = geo.geoLat === 99 ? geo : { geoLat: r2(geo.geoLat), geoLon: r2(geo.geoLon) };
                    this._renderGeo();
                    this._lastSettings = Object.assign(this._lastSettings || {}, obj);
                    this.setFeedbackPrefs(this._readFeedback());
                    this.setTileCodes(get('cbTileCodes').checked);
                    this._clearPageDirty();
                }
                if (typeof done === 'function') done(err);
            });
        }
        else if (typeof done === 'function') done(new Error('invalid'));
    }
    // Tile badge: the board name for boxes (fixed wiring, always on), the GPIO or "Disabled" for
    // generic boards.
    updateLedBadge() {
        const badge = get('badgeLedState');
        if (!badge) return;
        const profile = get('divContainer').getAttribute('data-hardwareprofile') || '';
        const s = this._ledSettings || { ledPin: -1 };
        badge.classList.remove('state-disabled', 'state-success');
        if (profile && profile !== 'GENERIC') {
            badge.textContent = this._ledBoardLabel(profile);
            badge.classList.add('state-success');
        } else if (s.ledPin >= 0) {
            badge.textContent = `GPIO ${s.ledPin}`;
            badge.classList.add('state-success');
        } else {
            badge.textContent = tr('IS_DISABLED');
            badge.classList.add('state-disabled');
        }
    }
    // geoLat=99 (outside -90..90) means "not set" in the firmware (ConfigSettings.h): shown as
    // empty fields, and two empty fields send it back.
    _renderGeo() {
        const s = this._geoSettings || { geoLat: 99, geoLon: 0 };
        const isSet = s.geoLat >= -90 && s.geoLat <= 90;
        get('inputGeoLat').value = isSet ? s.geoLat.toFixed(2) : '';
        get('inputGeoLon').value = isSet ? s.geoLon.toFixed(2) : '';
    }
    _readGeo() {
        const rawLat = get('inputGeoLat').value.trim(), rawLon = get('inputGeoLon').value.trim();
        if (rawLat === '' && rawLon === '') return { geoLat: 99, geoLon: 0 };
        const lat = parseFloat(rawLat), lon = parseFloat(rawLon);
        if (isNaN(lat) || lat < -90 || lat > 90) { ui.fieldError('inputGeoLat', tr('ERR_GEO_LAT_INVALID')); return null; }
        if (isNaN(lon) || lon < -180 || lon > 180) { ui.fieldError('inputGeoLon', tr('ERR_GEO_LON_INVALID')); return null; }
        return { geoLat: lat, geoLon: lon };
    }
    // Fills the fields like typing (events included): the user checks, then saves.
    applyGeoPrefill(pos) {
        if (currentLeafId !== 'divSystemOptions') activateGrpid('divSystemOptions');
        this.showGeneralTab(0);
        [['inputGeoLat', pos.lat], ['inputGeoLon', pos.lon]].forEach(([id, v]) => {
            const el = get(id);
            el.value = Number(v).toFixed(2);
            el.dispatchEvent(new Event('input', { bubbles: true }));
        });
    }
    _bindGeo() {
        // A pasted "lat, lon" pair (e.g. "43.4, -0.57" from a map) fills both fields.
        const GEO_PASTE_RE = /^(-?\d+(?:[.,]\d+)?)[\s,;]+(-?\d+(?:[.,]\d+)?)$/;
        const smartPaste = (e) => {
            const raw = ((e.clipboardData || window.clipboardData)?.getData('text') || '').trim();
            const m = raw.match(GEO_PASTE_RE);
            if (!m) return;
            const lat = parseFloat(m[1].replace(',', '.')), lon = parseFloat(m[2].replace(',', '.'));
            if (!(lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180)) return;
            e.preventDefault();
            this.applyGeoPrefill({ lat, lon });
        };
        get('inputGeoLat').addEventListener('paste', smartPaste);
        get('inputGeoLon').addEventListener('paste', smartPaste);

        // navigator.geolocation needs a secure context: over the device's plain HTTP it always
        // fails, so the button only exists on HTTPS/localhost.
        const detect = get('btnGeoDetect');
        if (!window.isSecureContext) detect.remove();
        else detect.addEventListener('click', () => {
            if (!navigator.geolocation) { ui.errorMessage(tr('GENERAL_GEO_TITLE'), tr('ERR_GEO_UNAVAILABLE')); return; }
            navigator.geolocation.getCurrentPosition(
                (pos) => this.applyGeoPrefill({ lat: pos.coords.latitude, lon: pos.coords.longitude }),
                () => ui.errorMessage(tr('GENERAL_GEO_TITLE'), tr('ERR_GEO_DENIED')),
                { timeout: 10000 }
            );
        });
        get('btnGeoExternal').onclick = () => {
            // `return`: this device's origin, where the external page sends the coordinates back.
            // `lang`: the language chosen here rather than the browser's.
            const params = new URLSearchParams({ return: window.location.origin });
            const lang = localStorage.getItem('selectedLang');
            if (lang) params.set('lang', lang);
            // No 'noopener': the popup needs window.opener to postMessage the coordinates back
            // (sendToESP() in online/js/geo.js).
            window.open(`${GEO_HELPER_URL}?${params.toString()}`, '_blank');
        };
    }
    // =====================================================================
    // SECTION: DASHBOARD PREFERENCES (somfy.openDashOrder())
    // =====================================================================
    // Idempotent and does not touch the current mobile tab: safe on load and after Save.
    applyDashboardPrefs(p) {
        const root = document.documentElement;
        root.setAttribute('data-header-mobile-display', String(p.headerMobileDisplay));
        root.setAttribute('data-show-radio-activity', p.showRadioActivity ? 'on' : 'off');
        // CSS tests :not([data-show-movement="off"]): before this runs the attribute is absent and
        // the default (indicator shown) applies, so a moving equipment does not light up late.
        root.setAttribute('data-show-movement', p.showMovementIndicator ? 'on' : 'off');
        const homePnl = get('divHomePnl');
        if (homePnl) {
            homePnl.classList.toggle('dash-mlist', p.dashMobile === 1);
            // dashCompact: bit 0 = groups on one line, bit 1 = equipment without scene, bit 2 = scenes as pills.
            homePnl.classList.toggle('dash-compact-groups', !!(p.dashCompact & 1));
            const wasCompact = homePnl.classList.contains('dash-compact-shades');
            homePnl.classList.toggle('dash-compact-shades', !!(p.dashCompact & 2));
            if (wasCompact !== !!(p.dashCompact & 2) && typeof somfy !== 'undefined' && somfy.shades) somfy.setShadesList(somfy.shades);
            const wasPills = homePnl.classList.contains('dash-compact-scenes');
            homePnl.classList.toggle('dash-compact-scenes', !!(p.dashCompact & 4));
            if (wasPills !== !!(p.dashCompact & 4) && typeof somfy !== 'undefined' && somfy.scenes) somfy.renderDashScenes();
            if (typeof somfy !== 'undefined' && typeof somfy.layoutDash === 'function') somfy.layoutDash();
        }
        clearInterval(this._skyTimer);
        if (p.dashSky) this._skyTimer = setInterval(() => this.applySky(), 60000);
        this.applySky();
    }
    applySky() {
        const geo = this._geoSettings || {}, m24 = x => (x % 1440 + 1440) % 1440;
        const sun = this._dashPrefs().dashSky && typeof geo.geoLat === 'number' && geo.geoLat >= -90 && geo.geoLat <= 90 ? computeSunUtcMinutes(geo.geoLat, geo.geoLon, new Date()) : null;
        let sky = '';
        if (sun) {
            const now = new Date(), m = now.getUTCHours() * 60 + now.getUTCMinutes(), rise = m24(sun.sunriseUtcMinutes), set = m24(sun.sunsetUtcMinutes);
            const near = x => Math.min(m24(m - x), m24(x - m)) <= 30;
            sky = near(rise) || near(set) ? 'dusk' : (rise < set ? m >= rise && m < set : m >= rise || m < set) ? '' : 'night';
        }
        if (sky) document.documentElement.setAttribute('data-sky', sky);
        else document.documentElement.removeAttribute('data-sky');
    }
    _dashPrefs() {
        return this._dashboardPrefs || Object.assign({ headerMobileDisplay: 0, showRadioActivity: false, showMovementIndicator: true, dashCompact: 0 }, this._dashLayoutPrefs(4));
    }
    _dashLayoutPrefs(v) {
        return { dashDesk: v & 3, dashSky: v >> 2 & 1, dashMobile: v >> 3 & 1, dashRail: v >> 4 & 1 ? 0 : 1, dashBlocks: DASH_PERMS[v >> 5] || DASH_PERMS[0] };
    }
    dashBlocks(has = { S: 1, G: 1, E: 1 }) {
        const hide = this._dashOrder || 0;
        return [...this._dashPrefs().dashBlocks].filter(k => !(hide & DASH_HIDE[k]) && has[k]);
    }
    _dashBlk(k, x, y, w, h) {
        const [per, gap, ph, step] = k === 'S' ? [w > 50 ? 4 : w > 26 ? 2 : 1, 2, 4.5, 6.5] : k === 'G' ? [w > 60 ? 2 : 1, 2.5, 6, 8] : [w > 70 ? 4 : w > 40 ? 3 : 2, 2.5, 8, 10.5];
        const pw = (w - (per - 1) * gap) / per, rows = Math.max(1, Math.min(k === 'S' ? 3 : 9, Math.floor((h - 3) / step)));
        let o = dashRect('n', x, y, Math.min(w * .35, 16), 2.4, 1);
        for (let r = 0; r < rows; r++) for (let i = 0; i < per; i++) o += dashRect(k.toLowerCase(), x + i * (pw + gap), y + 5 + r * step, pw, ph, k === 'S' ? 2.2 : 1.6);
        return o;
    }
    _dashDeskSvg(cols, rail) {
        const W = { S: 1, G: 1.25, E: 2 }, used = cols.filter(c => c.length);
        let o = dashRect('fr', 0, 0, 120, 76, 4), y = 4;
        if (rail) {
            for (let i = 0; i < 3; i++) o += dashRect('s', 3, y + i * 6, 25, 4.5, 2.2);
            y += 20;
        }
        o += dashRect('n', 3, y, 13, 2.4, 1);
        for (let i = 0; i < 4; i++) o += dashRect('p', 3, y + 5 + i * 7, 25, 5, 2.5);
        const ws = used.map(c => Math.max(...c.map(k => W[k]))), tot = ws.reduce((a, b) => a + b, 0), free = 84 - 4 * (used.length - 1);
        let x = 33;
        used.forEach((c, i) => {
            const w = free * ws[i] / tot, f = Math.min(1, 68 / (c.reduce((a, k) => a + DASH_H[k], 0) + 4 * (c.length - 1)));
            let cy = 4;
            c.forEach((k, j) => {
                const h = c.length === 1 ? Math.max(DASH_H[k], Math.min(68, DASH_H[k] * 2.2)) : j === c.length - 1 ? 72 - cy : DASH_H[k] * f;
                o += this._dashBlk(k, x, cy, w, Math.min(h, 72 - cy));
                cy += DASH_H[k] * f + 4;
            });
            x += w + 4;
        });
        return `<svg viewBox="0 0 120 76" aria-hidden="true">${o}</svg>`;
    }
    _dashMobSvg(blocks, stack) {
        let o = dashRect('fr', 0, 0, 44, 80, 5) + dashRect('n', 3, 3, 16, 2.6, 1);
        for (let i = 0; i < 3; i++) o += dashRect('p', 3 + i * 13, 8, 12, 4, 2);
        if (blocks.length && !stack) {
            const sw = 38 / blocks.length;
            blocks.forEach((k, i) => { o += dashRect(i ? 'n' : k.toLowerCase(), 3 + i * sw + .6, 15, sw - 1.2, i ? 2.5 : 3.4, 1.2); });
            o += this._dashBlk(blocks[0], 3, 21, 38, 56).replace(/^<rect[^>]*>/, '');
        }
        else {
            let y = 16;
            blocks.forEach(k => {
                if (y > 70) return;
                const h = Math.min(DASH_H[k] * 1.05, 77 - y);
                o += this._dashBlk(k, 3, y, 38, h);
                y += h + 3;
            });
        }
        return `<svg class="dp-mob" viewBox="0 0 44 80" aria-hidden="true">${o}</svg>`;
    }
    _dpRow(k, d, ctl, cls) {
        return `<div class="gen-row dirty-target${cls ? ' ' + cls : ''}"><span class="gen-row-text"><b>${tr(k)}</b><span>${tr(d)}</span></span>${ctl}</div>`;
    }
    _dpBool(id, on, off) {
        return `<span class="gen-seg gen-seg-bool"><input id="${id}" type="checkbox"${on ? ' checked' : ''}${off ? ' disabled' : ''}>
            <span class="gen-seg-yes">${tr('BT_YES')}</span><span class="gen-seg-no">${tr('BT_NO')}</span></span>`;
    }
    dashPrefsState() {
        const p = this._dashPrefs();
        return { blocks: p.dashBlocks, hide: (this._dashOrder || 0) & 28, rail: p.dashRail, desk: p.dashDesk, mobile: p.dashMobile };
    }
    _dashDispoHtml(st) {
        const vis = [...st.blocks].filter(k => !(st.hide & DASH_HIDE[k])), rail = st.rail && vis.includes('S');
        const desk = vis.filter(k => !(k === 'S' && rail)), n = desk.length;
        const nm = { S: 'SUBTAB_SCENES', G: 'SUBTAB_GROUPS', E: 'SUBTAB_DEVICES' }, ic = { S: 'svg-scene', G: 'svg-group', E: 'svg-indicShutter' };
        const btn = (a, icon, title, off) => `<button type="button" class="dp-blk-btn" data-blk-act="${a}" title="${escAttr(tr(title))}"${off ? ' disabled' : ''}><svg><use href="#${icon}"></use></svg></button>`;
        const list = [...st.blocks].map(k => {
            const off = !vis.includes(k), sub = off ? 'DASHB_PREFS_BLOCK_OFF' : k === 'S' && rail ? 'DASHB_PREFS_BLOCK_RAIL' : '';
            return `<div class="dp-blk${off ? ' is-off' : ''}" data-blk="${k}"><svg class="dp-blk-grip"><use href="#svg-grip"></use></svg><span class="dp-blk-ic"><svg><use href="#${ic[k]}"></use></svg></span>
                <span class="dp-blk-txt"><b>${tr(nm[k])}</b>${sub ? `<small>${tr(sub)}</small>` : ''}</span>${off ? '' : `<span class="dp-blk-n">${vis.indexOf(k) + 1}</span>`}
                ${btn('eye', off ? 'svg-eyeOff' : 'svg-eyeOn', off ? 'BT_SHOW' : 'BT_HIDE', !off && vis.length < 2)}</div>`;
        }).join('');
        const lay = (name, opts, val, svg) => `<span class="dp-lay">${opts.map(([v, k]) => `<label><input type="radio" name="${name}" value="${v}"${v === val ? ' checked' : ''}>${svg(v)}<span>${k.includes('|') ? k : tr(k)}</span></label>`).join('')}</span>`;
        const deskOpts = n === 2 ? [[0, 'DASHB_PREFS_LAYOUT_STACK'], [1, 'DASHB_PREFS_LAYOUT_SIDE']] : [[0, 'DASHB_PREFS_LAYOUT_STACK'], [1, '1 | 2'], [2, '2 | 1'], [3, 'DASHB_PREFS_LAYOUT_COLS3']];
        return this._dpRow('DASHB_PREFS_BLOCKS', 'DASHB_PREFS_BLOCKS_DESC', `<div class="dp-blks">${list}</div>`, 'dp-row-col')
            + this._dpRow('DASHB_PREFS_RAIL', 'DASHB_PREFS_RAIL_DESC', this._dpBool('cbDashRail', st.rail, !vis.includes('S')))
            + (n < 2 ? this._dpRow('DASHB_PREFS_LAYOUT', 'DASHB_PREFS_LAYOUT_ONE', '')
                : this._dpRow('DASHB_PREFS_LAYOUT', 'DASHB_PREFS_LAYOUT_DESC', lay('dashDesk', deskOpts, n === 2 && st.desk ? 1 : st.desk, v => this._dashDeskSvg(dashCols(desk, v), rail)), 'dp-row-col'))
            + this._dpRow('DASHB_PREFS_MOBILE', 'DASHB_PREFS_MOBILE_DESC', lay('dashMobile', [[0, 'DASHB_PREFS_MOBILE_TABS'], [1, 'DASHB_PREFS_LAYOUT_STACK']], st.mobile, v => this._dashMobSvg(vis, v)), 'dp-row-col');
    }
    dashPrefsBody(flat) {
        const p = this._dashPrefs();
        return `
            <h3 class="dp-sec">${tr('DASHB_PREFS_SECTION_HOME')}</h3>
            ${this._dpRow('DASHB_PREFS_HOME_NAME', 'DASHB_PREFS_HOME_NAME_DESC', `<span class="gen-input-box dp-sel"><input id="inpHomeName" class="gen-input" type="text" maxlength="20" value="${escAttr(this._homeName || '')}" placeholder="${escAttr(tr('DASH_HOUSE_TITLE'))}"></span>`)}
            <h3 class="dp-sec">${tr('DASHB_PREFS_SECTION_HEADER_1')}</h3>
            ${this._dpRow('DASHB_PREFS_COMPACT_CARDS', 'DASHB_PREFS_COMPACT_CARDS_DESC', `<span class="dp-chks">${[[4, 'SUBTAB_SCENES'], [1, 'SUBTAB_GROUPS'], [2, 'SUBTAB_DEVICES']].map(([b, k]) => `<label class="dp-chk"><input type="checkbox" name="dashCompact" value="${b}"${p.dashCompact & b ? ' checked' : ''}><span>${tr(k)}</span></label>`).join('')}</span>`, 'dp-row-col')}
            ${this._dpRow('DASHB_PREFS_MOVEMENT_INDICATOR', 'DASHB_PREFS_MOVEMENT_INDICATOR_DESC', this._dpBool('cbShowMovementIndicator', p.showMovementIndicator))}
            ${this._dpRow('DASHB_PREFS_SKY', 'DASHB_PREFS_SKY_DESC', this._dpBool('cbDashSky', p.dashSky))}
            <h3 class="dp-sec">${tr('DASHB_PREFS_SECTION_HEADER_2')}</h3>
            <div class="dp-dispo"></div>
            ${this._dpRow('DASH_ORDER_BY_ROOM', flat ? 'DASH_ORDER_BY_ROOM_OFF' : 'DASH_ORDER_BY_ROOM_ON', this._dpBool('cbDordRooms', !flat))}
            <h3 class="dp-sec">${tr('DASHB_PREFS_SECTION_HEADER')}</h3>
            ${this._dpRow('DASHB_PREFS_RADIO_ACTIVITY', 'DASHB_PREFS_RADIO_ACTIVITY_DESC', this._dpBool('cbShowRadioActivity', p.showRadioActivity))}`;
    }
    dashPrefsPreviewHtml() {
        return '<div class="dp-prev"></div>';
    }
    dashPrefsPreview(div, e) {
        const st = div._dash, t = e?.target;
        if (t?.name === 'dashDesk') st.desk = parseInt(t.value, 10);
        if (t?.name === 'dashMobile') st.mobile = parseInt(t.value, 10);
        if (t?.id === 'cbDashRail') st.rail = t.checked ? 1 : 0;
        div.querySelector('.dp-dispo').innerHTML = this._dashDispoHtml(st);
        const vis = [...st.blocks].filter(k => !(st.hide & DASH_HIDE[k])), rail = st.rail && vis.includes('S');
        const prev = div.querySelector('.dp-prev');
        if (prev) prev.innerHTML = this._dashDeskSvg(dashCols(vis.filter(k => !(k === 'S' && rail)), st.desk), rail);
        if (t) div.querySelector(t.id ? '#' + t.id : `input[name="${t.name}"][value="${t.value}"]`)?.focus();
    }
    dashPrefsClick(div, e) {
        const b = e.target.closest('.dp-blk-btn');
        if (!b || b.disabled) return false;
        const st = div._dash, k = b.closest('.dp-blk').dataset.blk;
        st.hide ^= DASH_HIDE[k];
        this.dashPrefsPreview(div);
        div.querySelector(`.dp-blk[data-blk="${k}"] .dp-blk-btn`)?.focus();
        return true;
    }
    dashBlkDrag(div, e, done) {
        const row = e.target.closest('.dp-blk');
        if (!row || e.target.closest('.dp-blk-btn') || (e.pointerType === 'mouse' ? e.button !== 0 : !e.target.closest('.dp-blk-grip'))) return;
        e.preventDefault();
        const st = div._dash, k = row.dataset.blk, pid = e.pointerId;
        let moved = false;
        const move = (ev) => {
            if (ev.pointerId !== pid) return;
            const rows = [...div.querySelectorAll('.dp-blk')], to = rows.findIndex(r => ev.clientY < r.getBoundingClientRect().bottom);
            const i = st.blocks.indexOf(k), j = to < 0 ? rows.length - 1 : to;
            if (i === j) return;
            const a = [...st.blocks];
            a.splice(i, 1);
            a.splice(j, 0, k);
            st.blocks = a.join('');
            moved = true;
            this.dashPrefsPreview(div);
            div.querySelector(`.dp-blk[data-blk="${k}"]`)?.classList.add('is-drag');
        };
        const up = (ev) => {
            if (ev.pointerId !== pid) return;
            ['pointermove', 'pointerup', 'pointercancel'].forEach((t, n) => window.removeEventListener(t, n ? up : move));
            div.querySelector('.dp-blk.is-drag')?.classList.remove('is-drag');
            if (moved) done();
        };
        row.classList.add('is-drag');
        window.addEventListener('pointermove', move);
        window.addEventListener('pointerup', up);
        window.addEventListener('pointercancel', up);
    }
    dashPrefsPayload(div) {
        const st = div._dash;
        return {
            // No longer edited in the UI: send the stored value back unchanged.
            headerMobileDisplay: this._dashPrefs().headerMobileDisplay,
            dashLayout: st.desk | (div.querySelector('#cbDashSky').checked ? 4 : 0) | (st.mobile ? 8 : 0) | (st.rail ? 0 : 16) | DASH_PERMS.indexOf(st.blocks) << 5,
            showRadioActivity: div.querySelector('#cbShowRadioActivity').checked,
            showMovementIndicator: div.querySelector('#cbShowMovementIndicator').checked,
            dashCompact: [...div.querySelectorAll('input[name="dashCompact"]:checked')].reduce((a, cb) => a | cb.value, 0),
            homeName: div.querySelector('#inpHomeName').value.trim()
        };
    }
    dashPrefsSaved(payload) {
        this._dashboardPrefs = Object.assign({}, payload, this._dashLayoutPrefs(payload.dashLayout));
        this.applyDashboardPrefs(this._dashboardPrefs);
        this._homeName = payload.homeName;
        if (typeof somfy !== 'undefined') somfy.applyHomeName();
        // Unlike loadGeneral(), the user just chose which block comes first: show that tab now.
        if (typeof somfy !== 'undefined' && typeof somfy.switchMobileTab === 'function') {
            somfy.switchMobileTab(somfy.dashFirstTab());
        }
        ui.toast(tr('MSG_SAVE_SUCCESS'));
    }
    // Board product name, not the hardwareProfile label (which names the box edition); proper
    // names, not translated, like radioBoardTypes.
    _ledBoardLabel(profile) {
        if (profile === 'BOX-ETH') return 'WT32-ETH01';
        if (profile === 'BOX-WIFI') return 'ESP32-D1 mini';
        return tr(profile);
    }
    // Radio pins only, for immediate feedback: the server is the real check (it also knows the
    // equipment relays).
    _getRadioPins() {
        const pk = ['SCKPin', 'CSNPin', 'MOSIPin', 'MISOPin', 'TXPin', 'RXPin'];
        const bv = parseInt(get('selRadioBoardType')?.value, 10);
        const isM = (bv === 255);
        const out = {};
        pk.forEach(k => {
            const el = get((isM ? 'inputTrans' : 'selTrans') + k);
            if (el && el.value !== '') out[k] = parseInt(el.value, 10);
        });
        return out;
    }
    _ledPinConflict(pin) {
        const radio = this._getRadioPins();
        for (const k in radio) {
            if (radio[k] === pin) return k.replace('Pin', '');
        }
        return null;
    }
    // Error shown above the selector, not in a dialog that would hide the field and its shake.
    _setLedPinError(msgKey, params) {
        const el = get('ledPinError');
        if (!el) return;
        if (!msgKey) { el.textContent = ''; el.style.display = 'none'; return; }
        let msg = tr(msgKey);
        for (const k in (params || {})) msg = msg.replace(`{${k}}`, params[k]);
        el.textContent = msg;
        el.style.display = '';
    }

    // Only on Apply: while typing, the user goes through invalid values (2 to 5 crosses 3 and 4).
    _shakeLedPinInput() {
        const container = get('divLedPinCustom');
        // Hidden in preset mode: nothing to shake.
        if (!container || !container.offsetParent) return;
        container.classList.remove('input-error');
        void container.offsetWidth;
        container.classList.add('input-error');
        setTimeout(() => container.classList.remove('input-error'), 500);
    }



    LedOverlay() {
        if (get('divLedOverlay')) return;
        const profile = get('divContainer').getAttribute('data-hardwareprofile') || '';
        const isGeneric = !profile || profile === 'GENERIC';
        // Same defaults as ConfigSettings.h, for a window opened before the firmware answers.
        const s = this._ledSettings || { ledPin: -1, ledActiveLow: false, ledAddressable: false,
                                         ledColorActivity: '#ffffff', ledColorOrder: 0, ledRfBlink: false };

        // NONE (-1) = no LED; PICK (0) = enabled but no pin chosen yet, never saved as is.
        const NONE = -1, PICK = 0, MANUAL = 255;
        const chip = (typeof somfy !== 'undefined' && somfy.chipFamily) ? somfy.chipFamily() : 'esp32';
        const ledOpts = ((typeof somfy !== 'undefined' && somfy.ledBoardTypes) || [])
            .filter(b => !b.chips || b.chips.includes(chip));
        // "Manual" is not stored: it means no preset matches exactly (pin, type, then polarity or
        // colour order). Matching on the pin alone fails: XIAO ESP32-S3 (plain) and ESP32-S3 Zero
        // (RGB) both use GPIO21, and the next save would overwrite a manual setup.
        const preset = ledOpts.find(b => b.pin === s.ledPin && !!b.addressable === !!s.ledAddressable
                                         && (b.addressable ? (b.order || 0) === (s.ledColorOrder || 0)
                                                           : b.activeLow === !!s.ledActiveLow));
        let presetVal = String(NONE);
        if (preset) presetVal = String(preset.val);
        else if (s.ledPin > 0) presetVal = String(MANUAL);
        const enabled = s.ledPin >= 0;
        // Default manual pin: 4 is free on every known chip profile and is not a strapping pin.
        this._lastValidLedPin = (presetVal === String(MANUAL)) ? s.ledPin : 4;

        const seg = (id, on, yesKey = 'BT_YES', noKey = 'BT_NO') => `
        <span class="gen-seg gen-seg-bool">
        <input id="${id}" type="checkbox" ${on ? 'checked' : ''}>
        <span class="gen-seg-yes">${tr(yesKey)}</span>
        <span class="gen-seg-no">${tr(noKey)}</span>
        </span>`;
        const row = (id, labelKey, descKey, control) => `
        <div class="gen-row dirty-target"${id ? ` id="${id}"` : ''}>
        <span class="gen-row-text"><b>${tr(labelKey)}</b>${descKey ? `<span>${tr(descKey)}</span>` : ''}</span>
        ${control}
        </div>`;
        const color = s.ledColorActivity || '#ffffff';
        const pinText = s.ledPin > 0 ? `GPIO ${s.ledPin} · ${tr(s.ledAddressable ? 'LED_MODAL_TYPE_RGB' : 'LED_MODAL_TYPE_PLAIN')}` : '';
        const rfRow = row('', 'LED_MODAL_RF_BLINK', 'LED_MODAL_RF_BLINK_DESC', seg('cbLedRfBlink', s.ledRfBlink));

        const div = document.createElement('div');
        div.id = 'divLedOverlay';
        div.className = 'modal-overlay genmod-overlay';
        div.innerHTML = `
        <div class="message-content genmod-window" id="divLedPopupContent">
        ${genModalShell({
            id: 'led', icon: 'svg-led', footId: 'ledFoot', skin: 'fw',
            titleKey: 'FW_LED_TITLE', descKey: 'LED_MODAL_DESC',
            stateKey: tr('LED_MODAL_LED'),
            stateValue: tr(isGeneric ? (enabled ? 'ENABLED' : 'IS_DISABLED') : 'INTEGRATED'),
            stateNote: isGeneric ? pinText : tr('LED_MODAL_STATE_BOARD').replace('%1', this._ledBoardLabel(profile)),
            sideExtra: `
            <span class="led-preview" id="ledPreview" style="--lc:${!isGeneric ? (profile === 'BOX-WIFI' ? '#3b82f6' : 'var(--ok)') : s.ledAddressable ? color : 'var(--ok)'}" aria-hidden="true"><i></i></span>
            <button id="btnLedTest" type="button" class="gen-btn"><svg><use href="#svg-led"></use></svg><span>${tr('LED_MODAL_TEST')}</span></button>`,
            sectionKey: 'LED_MODAL_SECTION', hintKey: 'LED_MODAL_HINT',
            bodyHtml: isGeneric ? `
            <p class="genmod-error" id="ledPinError" style="display:none"></p>
            <p class="gen-tile-desc is-info">${tr('LED_MODAL_GENERIC_INFO')}</p>
            <section class="genmod-sect">
            <h3 class="gen-tile-title">${tr('LED_MODAL_LED')}</h3>
            ${row('ledEnableSwitch', 'LED_MODAL_ENABLE', 'LED_MODAL_ENABLE_DESC', seg('cbLedEnabled', enabled))}
            </section>
            <section class="genmod-sect">
            <h3 class="gen-tile-title">${tr('LED_MODAL_PIN_SECTION')}</h3>
            <div class="gen-field dirty-target">
            <label class="gen-field-label" for="selLedBoardPreset">${tr('LED_MODAL_BOARD_PRESET')}</label>
            <div class="gen-input-box">
            <select id="selLedBoardPreset" class="gen-input">
            ${ledOpts.map(b => `<option value="${b.val}" ${b.placeholder ? 'disabled hidden' : ''} ${presetVal === String(b.val) ? 'selected' : ''}>${tr(b.label)}</option>`).join('')}
            </select>
            </div>
            </div>
            <div id="divLedManualBlock" style="display:${presetVal === String(MANUAL) ? 'contents' : 'none'};">
            <div class="gen-pin-grid">
            <div class="gen-field">
            <label class="gen-field-label" for="inputLedPinManual">GPIO</label>
            <div class="gen-input-box gen-pin-box dirty-target" id="divLedPinCustom">
            <input type="number" id="inputLedPinManual" class="gen-input" min="0" max="48" value="${this._lastValidLedPin}" autocomplete="new-password">
            <span class="gen-pin-steps">
            <button class="btn" type="button" id="btnLedPinMinus" aria-label="-1">−</button>
            <button class="btn" type="button" id="btnLedPinPlus" aria-label="+1">+</button>
            </span>
            </div>
            </div>
            </div>
            <p class="gen-tile-desc is-warning" id="ledPinWarn" style="display:none"></p>
            ${pinSafetyBlock('cbLedManualSafety')}
            </div>
            <p class="gen-tile-desc">${tr('LED_MODAL_PIN_DESC')}</p>
            </section>
            <section class="genmod-sect">
            <h3 class="gen-tile-title">${tr('LED_MODAL_SECT_TYPE')}</h3>
            <div class="gen-row dirty-target" id="ledTypeSwitch">
            <span class="gen-row-text"><b>${tr('LED_MODAL_TYPE')}</b></span>
            <span class="gen-seg">
            <label><input type="radio" name="ledType" id="rbLedPlain" value="plain" ${!s.ledAddressable ? 'checked' : ''}><span>${tr('LED_MODAL_TYPE_PLAIN')}</span></label>
            <label><input type="radio" name="ledType" id="rbLedRgb" value="rgb" ${s.ledAddressable ? 'checked' : ''}><span>${tr('LED_MODAL_TYPE_RGB')}</span></label>
            </span>
            </div>
            ${row('rowLedActiveLow', 'LED_MODAL_ACTIVE_LOW', 'LED_MODAL_ACTIVE_LOW_DESC', seg('cbLedActiveLow', s.ledActiveLow))}
            ${row('rowLedColorActivity', 'LED_MODAL_COLOR_ACTIVITY', 'LED_MODAL_COLOR_ACTIVITY_DESC', `
            <label class="led-color">
            <span class="accent-swatch led-swatch" id="swLedColorActivity" style="--led-swatch:${color}">
            <input id="fldLedColorActivity" class="general-accent-color" type="color" value="${color}">
            </span>
            <code id="ledColorHex">${color}</code>
            </label>`)}
            ${/* Real names rather than Yes/No; RGB = checked, GRB shown first (CSS). */ ''}
            ${row('rowLedColorOrder', 'LED_MODAL_COLOR_ORDER', 'LED_MODAL_COLOR_ORDER_DESC', `
            <span class="gen-seg gen-seg-bool led-order">
            <input id="cbLedColorOrder" type="checkbox" ${s.ledColorOrder ? 'checked' : ''}>
            <span class="gen-seg-yes">${tr('LED_MODAL_ORDER_RGB')}</span>
            <span class="gen-seg-no">${tr('LED_MODAL_ORDER_GRB')}</span>
            </span>`)}
            </section>
            <section class="genmod-sect">
            <h3 class="gen-tile-title">${tr('LED_MODAL_SECT_RF')}</h3>
            ${rfRow}
            </section>` : `
            <p class="genmod-error" id="ledPinError" style="display:none"></p>
            <p class="gen-tile-desc is-info">${tr('LED_MODAL_BOARD_INFO')}</p>
            <section class="genmod-sect">
            <h3 class="gen-tile-title">${tr('LED_MODAL_SECT_RF')}</h3>
            ${rfRow}
            </section>`
        })}
        </div>`;
        div.querySelector('#ledFoot').innerHTML = `
        <button id="btnLedCancel" type="button" class="gen-btn">${tr('BT_CANCEL')}</button>
        <button id="btnLedApply" type="button" class="gen-btn gen-btn-primary" disabled><svg><use href="#svg-save"></use></svg><span>${tr('BT_SAVE')}</span></button>`;
        div.onclick = (e) => { if (e.target.closest('[data-genmod-close]')) requestCloseOverlay(div); };

        get('divContainer').appendChild(div);
        shOverlay(div);
        watchDirty(div);

        const markDirty = () => { get('btnLedApply').disabled = false; };

        const btnTest = get('btnLedTest');
        const sendTest = (payload) => {
            this._setLedPinError(null);
            btnTest.disabled = true;
            putJSON('/testLed', payload, (err) => {
                if (err) {
                    if (err.code === 'LED_PIN_IN_USE') this._setLedPinError('ERR_LED_PIN_IN_USE_SHORT', { pin: err.pin, owner: err.owner || '?' });
                    else if (err.code === 'LED_PIN_INVALID') this._setLedPinError('ERR_LED_PIN_INVALID');
                    else if (err.code !== 'LED_TEST_BUSY') ui.serviceError(err);
                    btnTest.disabled = false;
                    return;
                }
                setTimeout(() => { btnTest.disabled = false; }, 2000);
            });
        };

        if (isGeneric) {
            const swEnabled = get('cbLedEnabled');
            const presetSel = get('selLedBoardPreset');
            const manualBlock = get('divLedManualBlock');
            const inputPin = get('inputLedPinManual');
            const warn12 = get('ledPinWarn');

            const cm = (get('divContainer').getAttribute('data-chipmodel') || '').toLowerCase();
            const pm = (typeof somfy !== 'undefined' && somfy.pinMaps.find(x => x.name === cm)) || { maxPins: 39 };

            // The strapping warning shows live (it does not block); range and conflict errors wait for Apply.
            const updateWarn = () => {
                const v = parseInt(inputPin.value, 10);
                // MTDI is GPIO 12 only on the original ESP32.
                const risky = v === 12 && (cm === '' || cm === 'esp32');
                warn12.textContent = risky ? tr('LED_MODAL_PIN_WARN_12') : '';
                warn12.style.display = risky ? '' : 'none';
            };
            updateWarn();

            // A preset describes the wiring (type, polarity, colour order, set by syncPreset()):
            // only Manual shows them. Polarity applies to a plain LED, colour order to an
            // addressable one. The colour is a preference, offered whenever the LED is addressable.
            // Rows that do not apply are hidden, not greyed out.
            const syncPreview = () => {
                const p = get('ledPreview');
                p.style.setProperty('--lc', !swEnabled.checked ? 'var(--sunken)'
                    : get('rbLedRgb').checked ? get('fldLedColorActivity').value : 'var(--ok)');
            };
            const syncAddressable = () => {
                syncPreview();
                const addr = get('rbLedRgb').checked;
                const manuel = parseInt(presetSel.value, 10) === MANUAL;
                const vis = (id, on) => { const row = get(id); if (row) row.style.display = on ? '' : 'none'; };
                vis('ledTypeSwitch', manuel);
                vis('rowLedActiveLow', manuel && !addr);
                vis('rowLedColorOrder', manuel && addr);
                vis('rowLedColorActivity', addr);
                // Hide the whole section when all its rows are hidden, or only its title would remain.
                const sect = get('ledTypeSwitch').closest('.genmod-sect');
                sect.style.display = ['ledTypeSwitch', 'rowLedActiveLow', 'rowLedColorActivity', 'rowLedColorOrder']
                    .some(id => get(id).style.display !== 'none') ? '' : 'none';
            };
            syncAddressable();

            // The swatch colour is an inline custom property (.led-swatch, main.css), not the input's value.
            const bindSwatch = (fldId, swId) => {
                const fld = get(fldId);
                const sw = get(swId);
                if (!fld || !sw) return;
                fld.addEventListener('input', () => {
                    sw.style.setProperty('--led-swatch', fld.value);
                    get('ledColorHex').textContent = fld.value;
                    syncPreview();
                    markDirty();
                });
            };
            bindSwatch('fldLedColorActivity', 'swLedColorActivity');

            const syncPreset = () => {
                const val = parseInt(presetSel.value, 10);
                manualBlock.style.display = (val === MANUAL) ? 'contents' : 'none';
                swEnabled.checked = (val !== NONE);
                const board = ledOpts.find(b => b.val === val);
                if (board && typeof board.activeLow === 'boolean') get('cbLedActiveLow').checked = board.activeLow;
                // No typeof test: a plain preset has no `addressable` field and must still reset it.
                // Both radios are set: unchecking one does not check the other.
                if (board && !board.placeholder && val !== MANUAL) {
                    get('rbLedRgb').checked = !!board.addressable;
                    get('rbLedPlain').checked = !board.addressable;
                }
                // Same: a preset without `order` goes back to standard GRB.
                if (board && !board.placeholder && val !== MANUAL) get('cbLedColorOrder').checked = (board.order || 0) === 1;
                syncAddressable();
                if (val === MANUAL) updateWarn();
                this._setLedPinError(null);
            };

            presetSel.addEventListener('change', () => { syncPreset(); markDirty(); });

            btnTest.addEventListener('click', () => {
                const val = parseInt(presetSel.value, 10);
                if (val === NONE || val === PICK) { this._setLedPinError('ERR_LED_PIN_UNSET'); return; }
                const board = ledOpts.find(b => b.val === val);
                let pin = board?.pin ?? val;
                if (val === MANUAL) {
                    pin = parseInt(inputPin.value, 10);
                    if (isNaN(pin) || pin < 0 || pin > pm.maxPins) {
                        this._setLedPinError('ERR_GPIO_NOT_EXIST', { pin: inputPin.value, maxPins: pm.maxPins });
                        this._shakeLedPinInput();
                        return;
                    }
                    if (!get('cbLedManualSafety')?.checked) { this._setLedPinError('ERR_PIN_SAFETY_REQUIRED'); return; }
                }
                const owner = this._ledPinConflict(pin);
                if (owner) {
                    this._setLedPinError('ERR_LED_PIN_IN_USE_SHORT', { pin: pin, owner: owner });
                    this._shakeLedPinInput();
                    return;
                }
                sendTest({
                    ledPin: pin,
                    ledActiveLow: !!get('cbLedActiveLow').checked,
                    ledAddressable: !!get('rbLedRgb').checked,
                    ledColorActivity: String(get('fldLedColorActivity').value || '#ffffff').toLowerCase(),
                    ledColorOrder: get('cbLedColorOrder').checked ? 1 : 0
                });
            });

            swEnabled.addEventListener('change', () => {
                if (!swEnabled.checked) {
                    presetSel.value = String(NONE);
                } else if (parseInt(presetSel.value, 10) === NONE) {
                    // Enabled without a pin: stop on PICK, which asks for a choice, rather than pick a GPIO.
                    presetSel.value = String(PICK);
                }
                syncPreset();
                markDirty();
            });

            const onManualEdit = () => { updateWarn(); this._setLedPinError(null); markDirty(); };
            inputPin.addEventListener('input', onManualEdit);
            get('btnLedPinMinus').addEventListener('click', () => {
                inputPin.value = Math.max(0, (parseInt(inputPin.value, 10) || 0) - 1);
                onManualEdit();
            });
            get('btnLedPinPlus').addEventListener('click', () => {
                inputPin.value = Math.min(pm.maxPins, (parseInt(inputPin.value, 10) || 0) + 1);
                onManualEdit();
            });

            // Generic boards only: a box forces ledAddressable to false in the firmware.
            ['rbLedPlain', 'rbLedRgb'].forEach(id =>
                get(id).addEventListener('change', () => { syncAddressable(); markDirty(); }));
            get('cbLedColorOrder').addEventListener('change', markDirty);

            this._ledPinMax = pm.maxPins;
        }

        get('cbLedActiveLow')?.addEventListener('change', markDirty);
        get('cbLedRfBlink').addEventListener('change', markDirty);
        if (!isGeneric) btnTest.addEventListener('click', () => sendTest({}));

        get('btnLedCancel').onclick = () => requestCloseOverlay(div);
        get('btnLedApply').onclick = () => this.saveLedSettings(div, isGeneric);
    }
    saveLedSettings(div, isGeneric) {
        const payload = { ledRfBlink: !!get('cbLedRfBlink').checked };

        if (isGeneric) {
            const NONE = -1, PICK = 0, MANUAL = 255;
            const presetVal = parseInt(get('selLedBoardPreset').value, 10);
            const board = ((typeof somfy !== 'undefined' && somfy.ledBoardTypes) || []).find(b => b.val === presetVal);
            let pin = board?.pin ?? presetVal;

            if (presetVal === PICK) {
                this._setLedPinError('ERR_LED_PIN_UNSET');
                return;
            }
            if (presetVal === MANUAL) {
                pin = parseInt(get('inputLedPinManual').value, 10);
                const max = this._ledPinMax ?? 39;
                if (isNaN(pin) || pin < 0 || pin > max) {
                    this._setLedPinError('ERR_GPIO_NOT_EXIST', { pin: get('inputLedPinManual').value, maxPins: max });
                    this._shakeLedPinInput();
                    return;
                }
            }
            // Presets too: a preset pin may already be used by the radio (WT32-ETH01 offers 5, the
            // default CSN).
            if (pin >= 0) {
                const owner = this._ledPinConflict(pin);
                if (owner) {
                    this._setLedPinError('ERR_LED_PIN_IN_USE_SHORT', { pin: pin, owner: owner });
                    this._shakeLedPinInput();
                    return;
                }
            }
            if (presetVal === MANUAL) {
                // Like the Radio page, the safety switch blocks saving, not typing.
                if (!get('cbLedManualSafety')?.checked) {
                    this._setLedPinError('ERR_PIN_SAFETY_REQUIRED');
                    return;
                }
                this._lastValidLedPin = pin;
            }
            this._setLedPinError(null);
            payload.ledPin = pin;
            payload.ledActiveLow = !!get('cbLedActiveLow').checked;
            payload.ledAddressable = !!get('rbLedRgb').checked;
            // Sent even when the row is hidden, so the value survives a type switch. /setgeneral only
            // accepts #rrggbb.
            payload.ledColorActivity = String(get('fldLedColorActivity').value || '#ffffff').toLowerCase();
            // 0 = GRB (standard WS2812B), 1 = RGB. An integer in the firmware, open to other orders.
            payload.ledColorOrder = get('cbLedColorOrder').checked ? 1 : 0;
        }

        putJSONSync('/setgeneral', payload, (err, response) => {
            if (err) {
                // The radio may have been reconfigured while the window was open.
                if (err.code === 'LED_PIN_IN_USE') {
                    this._setLedPinError('ERR_LED_PIN_IN_USE_SHORT', { pin: err.pin, owner: err.owner || '?' });
                    this._shakeLedPinInput();
                } else if (err.code === 'LED_PIN_INVALID') {
                    this._setLedPinError('ERR_LED_PIN_INVALID');
                    this._shakeLedPinInput();
                } else {
                    ui.serviceError(err);
                }
                return;
            }
            this._ledSettings = {
                ledPin: typeof payload.ledPin === 'number' ? payload.ledPin : this._ledSettings.ledPin,
                ledActiveLow: typeof payload.ledActiveLow === 'boolean' ? payload.ledActiveLow : this._ledSettings.ledActiveLow,
                ledAddressable: typeof payload.ledAddressable === 'boolean' ? payload.ledAddressable : this._ledSettings.ledAddressable,
                ledColorActivity: typeof payload.ledColorActivity === 'string' ? payload.ledColorActivity : this._ledSettings.ledColorActivity,
                ledColorOrder: typeof payload.ledColorOrder === 'number' ? payload.ledColorOrder : this._ledSettings.ledColorOrder,
                ledRfBlink: payload.ledRfBlink
            };
            if (typeof payload.ledPin === 'number') window.__ledPin = payload.ledPin;
            this.updateLedBadge();
            if (typeof somfy !== 'undefined') somfy.applyLedFeedbackVisibility();
            ui.toast(tr('MSG_SAVE_SUCCESS'));
            logger.debug('LED settings saved:', response);
            clearDirty(div);
            closeOverlay(div);
        });
    }
    setSecurityConfig(security) {
        this._currentSecurityType = security.type;
        // The server only says whether a PIN/password is set, never its value.
        this._hasPin = !!security.hasPin;
        this._hasPassword = !!security.hasPassword;
        this._securityData = {
            username: security.username || '',
            password: '',
            repeatpassword: '',
            permissions: { configOnly: makeBool(security.permissions & 0x01) },
            pin: { d0: '', d1: '', d2: '', d3: '' }
        };
        this.onSecurityTypeChanged();
    }
    async rebootDevice() {
        if (!await ui.confirm({ level: 'danger', icon: 'svg-restart', title: tr('PROMPT_REBOOT_CONFIRM_TITLE'), desc: `<p>${tr('PROMPT_REBOOT_CONFIRM_SUB')}</p>`, confirm: tr('BT_REBOOT') })) return;
        // socket-wait: socket.onopen removes this overlay when the device is back.
        ui.waitMessage(get('divContainer'), 'WAIT_MSG_REBOOTING', {
            steps: [['WAIT_STEP_REBOOT', 'cur'], ['WAIT_STEP_RECONNECT', 'todo']]
        }).classList.add('socket-wait');
        expectReboot();
        putJSONSync('/reboot', {}, (err, response) => {
            logger.debug('Reboot requested:', response);
        });
    }

    // The label is the manifest's native name (langLabel()), not a locale key: a downloadable
    // language has no entry in the other languages.
    populateLangSelect(currentLang) {
        document.documentElement.lang = currentLang;

        const langDisplay = get('currentLangDisplay');
        if (!langDisplay) return;

        langDisplay.textContent = langLabel(currentLang);
        this._renderHero();

        loadLangManifest()
        .then(manifest => {
            if (manifest && manifest.langs && manifest.langs[currentLang]?.native) {
                langDisplay.textContent = manifest.langs[currentLang].native;
                this._renderHero();
            }
        })
        .catch(err => {
            logger.error('Failed to load manifest for current lang display:', err);
        });
    }

    // Returns the Promise: callers that show a ui.waitMessage() rely on the reload to remove it,
    // and must clean it up themselves if the reload never happens.
    onLanguageChanged(lang, reload = true) {
        const btn = get('btnOpenLangManager');
        if (btn) btn.disabled = true;

        return deviceFetch('/setLang?lang=' + lang)
        .then(resp => {
            if (resp.status !== "ok") throw new Error('unexpected /setLang response: ' + JSON.stringify(resp));
            if (!reload) {
                this.populateLangSelect(lang);
                if (btn) btn.disabled = false;
                return;
            }
            // A blocked reload does nothing visible: this timer is the only way to notice. A
            // successful reload destroys the page and the timer with it.
            return new Promise((resolve, reject) => {
                setTimeout(() => reject(new Error('reload-blocked: the page did not reload (unload blocked?)')), 5000);
                // appInitiatedReload() skips the beforeunload guard (20-shell.js), which a leftover
                // 'hard' lock (e.g. the OTA overlay, Firmware.procFwStatus) would otherwise trigger.
                appInitiatedReload();
            });
        })
        .catch(err => {
            logger.error("Failed to change language:", err);
            if (btn) btn.disabled = false;
            throw err;
        });
    }
    // Language catalogue: download from GitHub through the browser, delete an installed language.
    // Clicking a tile only selects it; the window footer acts on the selected language.
    openLangManager() {
        if (get('divLangManagerOverlay')) return;
        this._manualImportPending.clear();
        this._langSel = null;
        this._langBusy = false;

        const div = document.createElement('div');
        div.id = 'divLangManagerOverlay';
        div.className = 'modal-overlay genmod-overlay';
        div.innerHTML = `
        <div class="message-content genmod-window">
        ${genModalShell({
            id: 'lang',
            skin: 'fw',
            icon: 'svg-language',
            titleKey: 'GENERAL_LANGUAGE',
            descKey: 'LANG_MODAL_TITLE_DESC',
            sectionKey: 'LANG_MODAL_SECTION',
            stateKey: tr('LANG_MODAL_STATE_ACTIVE'),
            stateValue: langLabel(document.documentElement.lang || window.__defaultLangCode || 'en'),
            stateNote: document.documentElement.lang || '',
            hintKey: 'LANG_MODAL_HINT',
            footId: 'langFoot',
            bodyHtml: `
            <div class="icon-pack-label"><span id="langCount"></span>
                <label for="fileLangGlobalImport" class="icon-pack-import"><svg><use href="#svg-upload"></use></svg>${tr('FILE_PICK_LANG')}</label></div>
            <p id="langNotice" class="lang-catalog-manual-import-info margin0" style="display:none"></p>
            <div class="icon-pack-grid" id="langCatalog"></div>
            <div id="langSelInfo"></div>
            <div class="icon-pack-drop">${fileDropZone('fileLangGlobalImport', 'FILE_PICK_LANG')}</div>
            <input id="fileLangGlobalImport" type="file" accept="application/json,.json,application/gzip,.gz" style="display:none"
            onchange="general.handleGlobalLangUpload(this)"/>`,
        })}
        </div>`;

        shOverlay(div);

        div.onclick = (e) => {
            if (e.target.closest('[data-genmod-close]')) requestCloseOverlay(div);
        };

        this.loadLangCatalog();
    }
    handleGlobalLangUpload(input) {
        const file = input.files && input.files[0];
        if (!file) return;

        const fileName = file.name.toLowerCase();
        const codeMatch = fileName.match(/([a-z]{2})\.json(?:\.gz)?$/);
        const code = codeMatch ? codeMatch[1] : null;

        if (!code) {
            ui.serviceError({ desc: tr('ERR_INVALID_LANG_FILENAME') });
            input.value = '';
            return;
        }

        // Import then language switch end with a full reload several seconds later.
        const overlay = ui.waitMessage(get('divLangManagerOverlay') || get('divContainer'), 'WAIT_MSG_LANG_IMPORT');

        setOverlayLock(get('divLangManagerOverlay'), 'confirm', {
            titleKey: 'PROMPT_LANG_ACTION_TITLE',
            msgKey: 'PROMPT_LANG_ACTION_MSG',
        });

        importLangFileManually(code, file)
        .then(() => {
            clearOverlayLock(get('divLangManagerOverlay'));
            input.value = '';
            // Returned so a blocked reload reaches the .catch() below and removes the overlay.
            return this.onLanguageChanged(code);
        })
        .catch(err => {
            clearOverlayLock(get('divLangManagerOverlay'));
            input.value = '';
            if (overlay) overlay.remove();
            logger.error('Global manual language upload failed for ' + code + ':', err);
            ui.serviceError({ desc: err.message, service: '/uploadLang' });
        });
    }

    // loadLangManifest() falls back to GitHub when the embedded manifest is missing, which can
    // take seconds: hence the wait indicator.
    loadLangCatalog() {
        const panel = get('langCatalog');
        if (!panel) return;
        const overlay = ui.waitMessage(get('divLangManagerOverlay') || panel, 'WAIT_MSG_LANG_CATALOG');
        Promise.all([
            deviceFetch('/getAvailableLangs'),
            loadLangManifest()
        ])
        .then(([list, manifest]) => this.renderLangCatalog(list, manifest))
        .catch(err => {
            logger.error('Failed to load language catalog:', err);
            ui.serviceError(err);
        })
        .finally(() => { if (overlay) overlay.remove(); });
    }
    // Without arguments, redraws from the last catalogue received (selection change).
    renderLangCatalog(list, manifest) {
        const grid = get('langCatalog');
        if (!grid) return;
        if (list) {
            this._langCatalog = { list, manifest };
            this._langBusy = false;
            this.clearLangProgress();
        }
        if (!this._langCatalog) return;
        ({ list, manifest } = this._langCatalog);

        const activeLang = document.documentElement.lang || window.__defaultLangCode || 'en';
        const installed = list.filter(e => e.installed).length;
        const full = installed >= LANG_MAX_INSTALLED;
        if (!list.some(e => e.code === this._langSel)) this._langSel = activeLang;
        const sel = this._langSel;

        get('langCount').textContent = tr('LANG_COUNT').replace('{N}', installed).replace('{MAX}', LANG_MAX_INSTALLED);
        const notice = get('langNotice');
        notice.textContent = full ? tr('ERR_LANG_NO_SPACE') : '';
        notice.style.display = full ? '' : 'none';

        grid.innerHTML = list.map(entry => {
            const manifestInfo = manifest && manifest.langs ? manifest.langs[entry.code] : null;
            const label = (manifestInfo && manifestInfo.native) || langLabel(entry.code);
            const english = manifestInfo && manifestInfo.name && manifestInfo.name !== label ? manifestInfo.name : '';
            const isPending = window.__pendingLangCode === entry.code;

            let badge = '';
            if (entry.code === activeLang) badge = `<span class="lang-catalog-badge active">${tr('LANG_MODAL_ACTIVE')}</span>`;
            else if (entry.installed) badge = `<span class="lang-catalog-badge">${tr('INSTALLED')}</span>`;
            else if (isPending) badge = `<span class="lang-catalog-badge">${tr('LANG_PENDING_BADGE')}</span>`;

            // Device full: an online language can no longer be chosen, except the pending one
            // (it must stay cancellable).
            const off = !entry.installed && !isPending && (full || !entry.downloadable);
            const cls = (entry.installed ? '' : ' is-remote') + (off ? ' is-disabled' : '') + (entry.code === sel ? ' selected' : '');
            return `<div class="icon-pack-tile${cls}" data-lang="${entry.code}" onclick="general.selectLang('${entry.code}')">
                <span class="lang-catalog-code">${entry.code}</span>
                <div class="icon-pack-name">${label}</div>
                <div class="icon-pack-meta">${english}</div>
                <div class="lang-catalog-progress" id="langProgress_${entry.code}">
                    <div class="progress-bar"><div class="progress-bar-fill"></div></div>
                    <span class="progress-bar-value">0%</span>
                </div>
                <span class="icon-pack-tag">${badge}</span></div>`;
        }).join('');

        // Under the grid: pending language, or manual import when there is no Internet.
        const entry = list.find(e => e.code === sel);
        const manifestInfo = manifest && manifest.langs ? manifest.langs[sel] : null;
        let info = '';
        if (window.__pendingLangCode === sel && !entry.installed) {
            // Stored by the firmware (settings.pendingLang): survives reloads until a browser relays
            // it (checkPendingLangApplied) or the user cancels.
            info = `
            <div class="lang-catalog-manual-import">
                <p class="lang-catalog-manual-import-info">${tr('MSG_LANG_PENDING_INFO')}</p>
                <button class="btn" type="button" pop line onclick="general.cancelPendingLang('${sel}')">${tr('BT_CANCEL_PENDING')}</button>
            </div>`;
        }
        // github-fetch-failed (relayLangDownload): offer manual import or "apply later" instead
        // of an error.
        else if (this._manualImportPending.has(sel)) {
            const rawUrl = manifestInfo && manifestInfo.path ? PAGES_ROOT + manifestInfo.path : '';
            info = `
            <div class="lang-catalog-manual-import">
                <p class="lang-catalog-manual-import-info">${tr('MSG_LANG_MANUAL_IMPORT_INFO')}</p>
                ${rawUrl ? `<a href="${rawUrl}" target="_blank" rel="noopener" class="link" style="display:block; margin-bottom:8px;">${tr('LANG_MANUAL_IMPORT_LINK')}<svg class="svgInTextSmall"><use href="#svg-linkOut"></use></svg></a>` : ''}
                <input id="fileLangImport_${sel}" type="file" accept="application/json,.json,application/gzip,.gz" style="display:none"
                onchange="general.handleManualLangImport('${sel}', this)"/>
                ${fileDropZone(`fileLangImport_${sel}`, 'FILE_PICK_LANG')}
                <button class="btn" type="button" pop line style="margin-top:8px;" onclick="general.setPendingLang('${sel}')">${tr('BT_APPLY_LATER')}</button>
            </div>`;
        }
        get('langSelInfo').innerHTML = info;

        // Left column: the active language, or the selected one the footer acts on.
        const stateEl = get('langState');
        if (stateEl) {
            stateEl.innerHTML = sel === activeLang
                ? genModalState(tr('LANG_MODAL_STATE_ACTIVE'), langLabel(activeLang), activeLang)
                : genModalState(tr('LANG_MODAL_STATE_PICKED'), langLabel(sel), sel);
        }

        let actions = '';
        if (sel !== activeLang && !info) {
            if (entry.installed) {
                // The factory language (fr on BOX, en otherwise) is the firmware's fallback
                // (handleLang): never deletable.
                if (sel !== window.__defaultLangCode) {
                    actions += `<button type="button" class="gen-btn genmod-btn-danger" onclick="general.deleteLang('${sel}')">${tr('LANG_MODAL_DELETE_LANG')}</button>`;
                }
                actions += `<button type="button" class="gen-btn gen-btn-primary" onclick="general.useLang('${sel}')">${tr('LANG_MODAL_USE_LANG')}</button>`;
            } else if (entry.downloadable && !full) {
                actions = `<button type="button" class="gen-btn gen-btn-primary" onclick="general.downloadLang('${sel}')">${tr('BT_DOWNLOAD')}</button>`;
            }
        }
        get('langFoot').innerHTML = actions;
    }
    // Ignored during a download: redrawing would wipe the progress bar.
    selectLang(code) {
        if (this._langBusy) return;
        this._langSel = code;
        this.renderLangCatalog();
    }
    useLang(code) {
        this.onLanguageChanged(code).catch(err => ui.serviceError({ desc: err.message, service: '/setLang' }));
    }
    downloadLang(code) {
        this.showLangProgress(code);
        // The device has no TLS client: the browser always relays the pack.
        this.relayLangDownload(code);
    }
    // Best effort: without Internet in the browser or without CompressionStream, fall back to a
    // message or the manual import.
    relayLangDownload(code) {
        setOverlayLock(get('divLangManagerOverlay'), 'confirm', {
            titleKey: 'PROMPT_LANG_ACTION_TITLE',
            msgKey: 'PROMPT_LANG_ACTION_MSG',
        });
        // Returned for _relayLangFromToast(), which removes its toast when the chain settles.
        return relayLangViaBrowser(code)
        .then(() => { clearOverlayLock(get('divLangManagerOverlay')); return this.onLanguageChanged(code); })
        .catch(err => {
            clearOverlayLock(get('divLangManagerOverlay'));
            logger.error('Browser relay failed for language ' + code + ':', err);
            // github-fetch-failed: raw.githubusercontent.com unreachable from this browser; switch
            // to the manual import instead of an error.
            if (err.code === 'lang-limit') {
                ui.serviceError({ desc: err.message, service: '/uploadLang' });
                this.loadLangCatalog();
                return;
            }
            if (err.message.startsWith('github-fetch-failed')) {
                this._manualImportPending.add(code);
                this._langSel = code;
                // From a toast the catalogue may be closed: open it. openLangManager() clears
                // _manualImportPending and loads the catalogue, hence the two branches.
                if (get('divLangManagerOverlay')) {
                    this.loadLangCatalog();
                } else {
                    const pending = new Set(this._manualImportPending);
                    this.openLangManager();
                    this._manualImportPending = pending;
                    this._langSel = code;
                }
                return;
            }
            // err.message is appended on purpose: it tells "no Internet" from a device failure
            // without the client's console.
            ui.serviceError({ desc: `${tr('MSG_LANG_RELAY_UNAVAILABLE')} (${err.message})`, service: '/uploadLang' });
            this.loadLangCatalog();
        });
    }
    handleManualLangImport(code, input) {
        const file = input.files && input.files[0];
        if (!file) return;
        // As in handleGlobalLangUpload(): the reload comes seconds later.
        const overlay = ui.waitMessage(get('divLangManagerOverlay') || get('divContainer'), 'WAIT_MSG_LANG_IMPORT');
        setOverlayLock(get('divLangManagerOverlay'), 'confirm', {
            titleKey: 'PROMPT_LANG_ACTION_TITLE',
            msgKey: 'PROMPT_LANG_ACTION_MSG',
        });
        importLangFileManually(code, file)
        .then(() => {
            clearOverlayLock(get('divLangManagerOverlay'));
            this._manualImportPending.delete(code);
            // Returned so a blocked reload reaches the .catch() below.
            return this.onLanguageChanged(code);
        })
        .catch(err => {
            clearOverlayLock(get('divLangManagerOverlay'));
            if (overlay) overlay.remove();
            logger.error('Manual language import failed for ' + code + ':', err);
            ui.serviceError({ desc: err.message, service: '/uploadLang' });
        });
    }
    // Only records the choice on the firmware; the first browser connected outside AP mode
    // downloads it. 'pendingLangWatch' drives the confirmation toast (checkPendingLangApplied()).
    setPendingLang(code) {
        deviceFetch('/setPendingLang?code=' + code, { method: 'POST' })
        .then(resp => {
            if (resp.status === 'ok') {
                window.__pendingLangCode = code;
                localStorage.setItem('pendingLangWatch', code);
                this._manualImportPending.delete(code);
                this.loadLangCatalog();
            } else {
                ui.serviceError(resp);
            }
        })
        .catch(err => {
            logger.error('Failed to set pending language:', err);
            ui.serviceError({ desc: err.htmlError === 409 ? tr('ERR_LANG_NO_SPACE') : (err.message || err.desc), service: '/setPendingLang' });
        });
    }
    cancelPendingLang(code) {
        deviceFetch('/setPendingLang?clear=1', { method: 'POST' })
        .then(resp => {
            if (resp.status === 'ok') {
                window.__pendingLangCode = '';
                localStorage.removeItem('pendingLangWatch');
                this.loadLangCatalog();
            } else {
                ui.serviceError(resp);
            }
        })
        .catch(err => logger.error('Failed to cancel pending language:', err));
    }
    deleteLang(code) {
        deviceFetch('/deleteLang?code=' + code, { method: 'POST' })
        .then(resp => {
            if (resp.status !== 'ok') return ui.serviceError(resp);
            // The deleted tile would stay selected as a language to download: go back to the active one.
            this._langSel = null;
            this.loadLangCatalog();
        })
        .catch(err => logger.error('Failed to delete language:', err));
    }
    // Selection stays frozen until the next catalogue render (selectLang). The close button stops
    // responding because of relayLangDownload's lock; the left column says why.
    showLangProgress(code) {
        const prog = get(`langProgress_${code}`);
        if (!prog) return;
        prog.classList.add('active');
        this._langBusy = true;
        get('langFoot').innerHTML = '';
        const stateEl = get('langState'), hintEl = get('langHint');
        if (stateEl) stateEl.innerHTML = genModalState(tr('LANG_MODAL_STATE_DOWNLOAD'), langLabel(code), code);
        if (hintEl) hintEl.textContent = tr('LANG_MODAL_HINT_BUSY');
    }
    clearLangProgress() {
        const hintEl = get('langHint');
        if (hintEl) hintEl.textContent = tr('LANG_MODAL_HINT');
    }
    // Called by checkBrowserLangSuggestion(): a persistent toast, not a blocking window.
    showBrowserLangPrompt(code, info) {
        ui.toast({ id: 'langPrompt', level: 'info', duration: 0, title: tr('TOAST_LANG_MSG').replace('{LANG}', info.native), actions: [
            { label: tr('BT_INSTALL_LANG'), onClick: () => this._relayLangFromToast('langPrompt', code) },
            { label: tr('BT_REMIND_LATER'), onClick: t => t.close() },
            { label: tr('BT_DONT_ASK_AGAIN'), onClick: t => { localStorage.setItem('langPromptDismissed_' + code, '1'); t.close(); } }
        ] });
    }
    // The toast becomes the progress indicator: the download takes seconds and ends with a full
    // reload that would otherwise look unexplained.
    _relayLangFromToast(id, code) {
        ui.findToast(id)?.update({ title: tr('TOAST_LANG_DOWNLOADING_RELOAD'), actions: [], busy: true });
        // Success reloads the page; on failure relayLangDownload shows the error or the manual import.
        const done = () => ui.findToast(id)?.close();
        const chain = this.relayLangDownload(code);
        if (chain && typeof chain.then === 'function') chain.then(done, done);
        else done();
    }
    // Active language missing from the file system (e.g. after a LittleFS flash), from
    // checkActiveLangAvailability(). No "don't ask again": the UI falls back to English unexplained.
    showLangMissingPrompt(code) {
        ui.toast({ id: 'langMissing', level: 'warn', duration: 0, title: tr('TOAST_LANG_MISSING_MSG').replace('{LANG}', code.toUpperCase()), actions: [
            { label: tr('BT_INSTALL_LANG'), onClick: () => this._relayLangFromToast('langMissing', code) },
            { label: tr('BT_REMIND_LATER'), onClick: t => t.close() }
        ] });
    }
    // One-shot (checkPendingLangApplied()): a language pending from AP mode has been applied.
    showLangAppliedToast(code) {
        ui.toast({ id: 'langApplied', title: tr('TOAST_LANG_PENDING_APPLIED').replace('{LANG}', langLabel(code)) });
    }
    onModeThemeChanged() {
        const sel = get('selThemeMode');
        this.applyTheme(sel.value);
    }
    onSecurityTypeChanged() {
        this._renderHero();
        this.renderSecurityTile();
    }
    _securityLabel(type) {
        return tr(['IS_DISABLED', 'SECURITY_PIN_CODE', 'SECURITY_PASSWORD'][type] || 'IS_DISABLED');
    }
    openApSettings() {
        location.hash = _routeSlug('divNetAdapter', null, genTabSlug('netTabs', 3));
    }
    // Rebuilt from the saved state only (setSecurityConfig). Secret fields, confirmation included,
    // are reset on each render: the browser's password manager may refill a field right after
    // insertion (hence the autocomplete attributes).
    renderSecurityTile() {
        const tile = get('genSecTile'), body = get('genSecBody'), scope = get('secScopeBody');
        if (!tile || !body || !scope) return;
        const currentType = this._currentSecurityType || 0;
        const radio = (v, key) => `<label><input type="radio" name="secTypeGroup" value="${v}" ${currentType === v ? 'checked' : ''}><span>${tr(key)}</span></label>`;
        body.innerHTML = `
        <div class="gen-seg dirty-target">${radio(0, 'IS_DISABLED')}${radio(1, 'SECURITY_PIN_CODE')}${radio(2, 'SECURITY_PASSWORD')}</div>
        <p id="secTypeDesc" class="gen-tile-desc"></p>
        <p id="secAccessNote" class="gen-tile-desc is-info sec-access-note"><svg><use href="#svg-info"></use></svg><span>${tr('SECURITY_ACCESS_NOTE')}</span></p>

        <div id="divPopupPin" class="gen-field">
        <span class="gen-field-label">${tr('SECURITY_ENTER_PIN')}</span>
        <div class="pin-digit-row dirty-target">
        <input class="pin-digit" type="password" inputmode="numeric" pattern="[0-9]*" maxlength="1" autocomplete="off">
        <input class="pin-digit" type="password" inputmode="numeric" pattern="[0-9]*" maxlength="1" autocomplete="off">
        <input class="pin-digit" type="password" inputmode="numeric" pattern="[0-9]*" maxlength="1" autocomplete="off">
        <input class="pin-digit" type="password" inputmode="numeric" pattern="[0-9]*" maxlength="1" autocomplete="off">
        </div>
        <p id="secPinHint" class="gen-tile-desc"></p>
        </div>

        <div id="divPopupPassword" class="gen-sec-pwd">
        <div class="gen-field">
        <label class="gen-field-label" for="fldUsername">${tr('SECURITY_USERNAME')}</label>
        <div class="gen-input-box dirty-target"><input id="fldUsername" class="gen-input" name="secUsername" autocomplete="off" type="text" data-bind="security.username" placeholder="${tr('SECURITY_USERNAME_PLH')}"></div>
        </div>
        <div class="gen-field-pair">
        <div class="gen-field">
        <label class="gen-field-label" for="fldPassword">${tr('SECURITY_PASSWORD')}</label>
        <div class="gen-input-box dirty-target">
        <input id="fldPassword" class="gen-input" name="secNewPassword" autocomplete="new-password" type="password" placeholder="${tr('SECURITY_PASSWORD_PLH')}">
        <div class="password-eye" onclick="security.toggleFieldPassword('fldPassword', this)"><svg class="pwd-icon pwd-iconeye"><use href="#svg-eyeOff"></use></svg></div>
        </div>
        </div>
        <div class="gen-field">
        <label class="gen-field-label" for="fldRenterPassword">${tr('SECURITY_CONFIRM_PASSWORD')}</label>
        <div class="gen-input-box dirty-target">
        <input id="fldRenterPassword" class="gen-input" name="secConfirmPassword" autocomplete="new-password" type="password" placeholder="${tr('SECURITY_CONFIRM_PASSWORD')}">
        <div class="password-eye" onclick="security.toggleFieldPassword('fldRenterPassword', this)"><svg class="pwd-icon pwd-iconeye"><use href="#svg-eyeOff"></use></svg></div>
        </div>
        </div>
        </div>
        <p id="secPasswordHint" class="gen-tile-desc"></p>
        </div>`;
        scope.innerHTML = `        <div id="genSecConfigOnly" class="gen-row dirty-target">
        <span class="gen-row-text"><b>${tr('SECURITY_SECURE_CONFIG_ONLY')}</b><span>${tr('SECURITY_SECURE_CONFIG_DESC')}</span></span>
        <span class="gen-seg gen-seg-bool">
        <input id="cbSecureConfigOnly" name="hardwired" type="checkbox" data-bind="security.permissions.configOnly">
        <span class="gen-seg-yes">${tr('BT_YES')}</span>
        <span class="gen-seg-no">${tr('BT_NO')}</span>
        </span>
        </div>`;

        const secData = { security: this._securityData || { username: '', permissions: { configOnly: false } } };
        ui.toElement(body, secData);
        ui.toElement(scope, secData);
        initSecretPinGroup(body.querySelectorAll('#divPopupPin .pin-digit'), this._hasPin);
        initSecretField(body.querySelector('#fldPassword'), this._hasPassword);
        initSecretField(body.querySelector('#fldRenterPassword'), false);
        // The placeholder mask only means "a secret exists"; this hint says so, since it looks
        // like kept input.
        const setHint = (id, key, show) => {
            const el = body.querySelector(id);
            el.textContent = tr(key);
            el.style.display = show ? '' : 'none';
        };
        setHint('#secPasswordHint', 'SECURITY_PASSWORD_STORED', this._hasPassword);
        setHint('#secPinHint', 'SECURITY_PIN_STORED', this._hasPin);

        const SEC_DESC = { 0: 'SECURITY_INACTIVE_DESC', 1: 'SECURITY_PIN_CODE_DESC', 2: 'SECURITY_PASSWORD_DESC' };
        const applyType = () => {
            const val = parseInt(body.querySelector('input[name="secTypeGroup"]:checked')?.value || '0', 10);
            body.querySelector('#divPopupPin').hidden = val !== 1;
            body.querySelector('#divPopupPassword').hidden = val !== 2;
            // No protection: the scope row stays visible but disabled.
            scope.querySelector('#cbSecureConfigOnly').disabled = val === 0;
            get('secScopeTile').classList.toggle('is-off', val === 0);
            const desc = body.querySelector('#secTypeDesc');
            desc.textContent = tr(SEC_DESC[val]);
            desc.classList.toggle('is-warning', val === 0);
            body.querySelector('#secAccessNote').style.display = val === 0 ? 'none' : '';
        };
        body.querySelectorAll('input[name="secTypeGroup"]').forEach(r => r.addEventListener('change', applyType));
        applyType();
        const ap =typeof wifi !== 'undefined' && wifi._settings ? tr(wifi._hasApPassword ? 'AP_PROTECTED' : 'IS_OPEN') : '';
        get('secApState').textContent = [ap, tr('SECURITY_AP_LINK')].filter(Boolean).join(' · ');

        const pinInputs = body.querySelectorAll('.pin-digit');
        pinInputs.forEach((input, index) => {
            input.addEventListener('input', (e) => {
                // Digits only (char[5] compared as is, WebAuth.cpp); saveSecurity checks again for
                // paste and autofill.
                e.target.value = (e.target.value || '').replace(/\D/g, '');
                if (e.target.value.length === 1 && index < pinInputs.length - 1) pinInputs[index + 1].focus();
            });
            input.addEventListener('keydown', (e) => {
                if (e.key === 'Backspace' && e.target.value.length === 0 && index > 0) pinInputs[index - 1].focus();
            });
        });
        clearDirty(get('divSecurity'));
        this._renderSecurityHero();
        this.updateSecurityDirty();
    }
    // Security hero: the state saved on the device, never the current input.
    _renderSecurityHero() {
        const type = this._currentSecurityType || 0;
        const cfgOnly = !!(this._securityData && this._securityData.permissions && this._securityData.permissions.configOnly);
        const set = (id, v) => { const el = get(id); if (el) el.textContent = v; };
        const mode = this._securityLabel(type);
        const scope = type ? tr(cfgOnly ? 'SECURITY_SCOPE_CONFIG' : 'SECURITY_SCOPE_ALL') : '—';
        const sub = get('secHeroSub');
        if (sub) {
            sub.textContent = type ? tr('SECURITY_STATE_ON').replace('{MODE}', mode).replace('{SCOPE}', scope) : tr('SECURITY_STATE_NONE');
            sub.setAttribute('data-tone', type ? 'ok' : 'warn');
        }
        set('secFactMode', mode);
        set('secFactScope', scope);
        set('secFactDash', tr(!type || cfgOnly ? 'SECURITY_DASH_FREE' : 'SECURITY_DASH_LOCKED'));
        set('secHeroSum', type ? `${mode} · ${scope}` : mode);
        get('secHeroSvg').classList.toggle('is-good', !!type);
    }
    saveSecurity() {
        const popupContent = get('divSecurity');
        let s;
        let finalType = 0;
        let pinInputs = [];
        let pwdInput = null;
        let repeatInput = null;

        if (popupContent) {
            const boundData = ui.fromElement(popupContent);
            s = (boundData && boundData.security) ? boundData.security : { username: '', permissions: { configOnly: false } };
            pinInputs = popupContent.querySelectorAll('#divPopupPin .pin-digit');
            pwdInput = popupContent.querySelector('#fldPassword');
            repeatInput = popupContent.querySelector('#fldRenterPassword');
            const checkedRadio = popupContent.querySelector('input[name="secTypeGroup"]:checked');
            finalType = checkedRadio ? parseInt(checkedRadio.value, 10) : this._currentSecurityType;
        } else {
            s = this._securityData || { username: '', permissions: { configOnly: false } };
            finalType = this._currentSecurityType;
        }
        // A field still showing the placeholder mask means "unchanged", not "clear it".
        const pin = secretPinValue(pinInputs);
        const pinTouched = pin.length > 0;
        const password = pwdInput ? secretValue(pwdInput) : '';
        const repeatPassword = repeatInput ? secretValue(repeatInput) : '';
        const passwordTouched = !!password || !!repeatPassword;

        // Saving clears the secrets of the modes not chosen, so no hidden secret stays dormant.
        // The firmware's refusal to clear the secret the chosen mode needs is thus never hit from here.
        const clearPassword = finalType !== 2 && this._hasPassword;
        const clearPin = finalType !== 1 && this._hasPin;
        const cons = (clearPassword || clearPin) ? [tr('PROMPT_SECURITY_CLEAR_SECRET_DESC')] : [];

        let ask;
        if (finalType === 0) {
            ask = { level: 'warn', title: tr('PROMPT_SECURITY_CONFIRM'), desc: `<p>${tr('PROMPT_SECURITY_CONFIRM_DESACTIVE')}</p>`, confirm: tr('BT_DISABLE_SECURITY') };
        }
        else if (finalType === 1) {
            if (pinTouched) {
                // Paste or autofill can bypass the keystroke filter of renderSecurityTile.
                if (!/^[0-9]{4}$/.test(pin)) return this.secError('ERR_PIN_INVALID', 'ERR_PIN_INVALID_DESC');
            } else if (!this._hasPin) {
                return this.secError('ERR_PIN_INVALID', 'ERR_PIN_INVALID_DESC');
            }
            ask = { level: 'danger', title: tr('PROMPT_SECURITY_PIN_TITLE'), desc: `<p>${tr('PROMPT_SECURITY_PIN_WARNING')}</p>`,
                    check: { label: tr('PROMPT_SECURITY_PIN_CONFIRM'), required: true }, confirm: tr('BT_PROTECT') };
        }
        else if (finalType === 2) {
            if (!s.username) return this.secError('ERR_USERNAME_MISSING', 'ERR_USERNAME_MISSING_DESC');
            // No maxlength on purpose: it truncated silently. Refuse explicitly instead, as in
            // 90-mqtt.js; /saveSecurity also refuses over 32 (WebAuth.cpp).
            if (s.username.length > 32) return this.secError('ERR_USERNAME_INVALID', 'ERR_USERNAME_MAX_LENGTH_32');
            if (passwordTouched) {
                if (!password) return this.secError('ERR_PASSWORD_MISSING', 'ERR_PASSWORD_MISSING_DESC');
                if (password.length > 32) return this.secError('ERR_PASSWORD_INVALID', 'ERR_PASSWORD_MAX_LENGTH_32');
                if (!repeatPassword) return this.secError('ERR_PASSWORD_CONFIRM_MISSING', 'ERR_PASSWORD_CONFIRM_MISSING_DESC');
                if (password !== repeatPassword) return this.secError('ERR_PASSWORD_MISMATCH', 'ERR_PASSWORD_MISMATCH_DESC');
            } else if (!this._hasPassword) {
                return this.secError('ERR_PASSWORD_MISSING', 'ERR_PASSWORD_MISSING_DESC');
            }
            ask = { level: 'danger', title: tr('PROMPT_SECURITY_PASSWORD_TITLE'), desc: `<p>${tr('PROMPT_SECURITY_PASSWORD_WARNING')}</p>`,
                    check: { label: tr('PROMPT_SECURITY_PASSWORD_CONFIRM'), required: true }, confirm: tr('BT_PROTECT') };
        }

        const data = {
            type: finalType,
            username: s.username || '',
            password: passwordTouched ? password : '',
            pin: pinTouched ? pin : '',
            // An empty string means "unchanged" in the firmware (parseSecretString), so clearing
            // needs its own flag.
            clearPassword: clearPassword,
            clearPin: clearPin,
            permissions: (s.permissions && s.permissions.configOnly) ? 0x01 : 0x00
        };

        const applyLocalState = () => {
            this._currentSecurityType = finalType;
            if (pinTouched) this._hasPin = true;
            if (passwordTouched) this._hasPassword = true;
            if (clearPin) this._hasPin = false;
            if (clearPassword) this._hasPassword = false;

            if (popupContent) this._securityData = { username: s.username, permissions: s.permissions };

            this.onSecurityTypeChanged();
        };

        ui.confirm(Object.assign(ask, { cons, onConfirm: () => new Promise((res, rej) => putJSONSync('/saveSecurity', data, (e, resp) => {
                if (e) return rej(e);
                res();
                // The server computes an apiKey from the new settings (handleSaveSecurity): keep it,
                // or every later call fails with 401.
                if (resp && resp.apiKey) security.apiKey = resp.apiKey;
                security.type = finalType;
                security.permissions = data.permissions;
                security.authenticated = (finalType !== 0);
                // Store the key for the tab like a login (SECURITY_SESSION_KEY), or clear it when
                // security is turned off.
                if (finalType === 0) { security.apiKey = ''; security._clearSessionKey(); }
                else security._persistSessionKey();
                const cont = get('divContainer');
                if (cont) cont.setAttribute('data-securitytype', finalType);
                applyLocalState();
            })) }));
    }
    secError(title, desc) {
        ui.errorMessage(tr(title), tr(desc));
    }
}
var general = new General();
