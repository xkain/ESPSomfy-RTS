// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS

class Firmware {
    initialized = false;
    init() {
        this.initialized = true;
        // Registered once rather than per overlay: fitFileName() is a no-op when no overlay is open,
        // so there is nothing to remove when it is destroyed.
        window.addEventListener('resize', () => this.fitFileName());
        const page = get('divFirmware');
        this._tabs = bindGenTabs({ tabs: 'fwTabs', panels: 'fwPanels', pager: 'fwPager', prev: 'btnFwPrev', next: 'btnFwNext', route: 'divFirmware', onShow: () => { this.pollLog(); this.loadCrash(); } });
        setInterval(() => this.pollLog(), 2000);
        // Every setting here is applied at once (setOption): it must not mark the page dirty for
        // watchDirty on the #divSystemSettings ancestor.
        ['input', 'change'].forEach(evt => page.addEventListener(evt, (e) => e.stopPropagation()));
        const ar = get('fwAutoRebootTile');
        ['input', 'change'].forEach(evt => ar.addEventListener(evt, () => this.updateAutoRebootDirty()));
        this._arBar = new SaveBar(page, { onSave: () => this.saveAutoReboot(), onRevert: () => this.revertAutoReboot() });
    }
    // Sends only this field (the route reads the keys present), never the General form, which may
    // hold unsaved input.
    setOption(key, el) {
        const val = el.checked;
        putJSONSync('/setgeneral', { [key]: val }, (err) => {
            if (err) {
                el.checked = !val;
                return ui.serviceError(err);
            }
            if (general._lastSettings) general._lastSettings[key] = val;
            if (key === 'enableDebugLogs') logger.setDebugEnabled(val);
            if (key === 'checkForUpdate') {
                if (this.fwInfo) this.fwInfo.checkForUpdate = val;
                this.refreshUpdateBadge();
            }
            ui.toast(tr('MSG_SAVE_SUCCESS'));
        });
    }
    renderAutoReboot(s) {
        const tile = get('fwAutoRebootTile');
        if (!tile || !s || typeof s.arMode !== 'number') return;
        this._ar = { arMode: s.arMode, arHour: s.arHour, arMinute: s.arMinute, arDays: s.arDays, arHeapKb: s.arHeapKb };
        this.revertAutoReboot();
    }
    revertAutoReboot() {
        const tile = get('fwAutoRebootTile'), ar = this._ar;
        if (!tile || !ar) return;
        const radio = tile.querySelector(`input[name="fwArMode"][value="${ar.arMode}"]`);
        if (radio) radio.checked = true;
        get('fwArHour').value = `${String(ar.arHour).padStart(2, '0')}:${String(ar.arMinute).padStart(2, '0')}`;
        get('fwArDays').value = String(ar.arDays);
        get('fwArHeap').value = ar.arHeapKb;
        this._renderAutoRebootState();
        this.updateAutoRebootDirty();
    }
    renderArLast(last) {
        this._arLast = last && last.cause ? last : null;
        this._renderAutoRebootState();
    }
    _autoRebootForm() {
        const tile = get('fwAutoRebootTile'), ar = this._ar;
        const radio = tile.querySelector('input[name="fwArMode"]:checked');
        const [h, m] = (get('fwArHour').value || '').split(':').map(n => parseInt(n, 10));
        const heap = Math.round(parseFloat(get('fwArHeap').value));
        return {
            arMode: radio ? parseInt(radio.value, 10) : ar.arMode,
            arHour: isNaN(h) ? ar.arHour : h,
            arMinute: isNaN(m) ? ar.arMinute : m,
            arDays: parseInt(get('fwArDays').value, 10) || ar.arDays,
            arHeapKb: isNaN(heap) ? ar.arHeapKb : Math.min(40, Math.max(12, heap))
        };
    }
    updateAutoRebootDirty() {
        const tile = get('fwAutoRebootTile'), ar = this._ar;
        if (!tile || !ar || !this._arBar) return;
        const f = this._autoRebootForm();
        tile.querySelector('.fw-ar-time').hidden = f.arMode !== 1;
        tile.querySelector('.fw-ar-heap').hidden = f.arMode !== 2;
        this._checkAutoRebootClash(f);
        tile.querySelectorAll('.is-dirty').forEach(el => el.classList.remove('is-dirty'));
        const diffs = [], mark = (el, d) => { el.classList.add('is-dirty'); diffs.push(d); };
        const modeText = (v) => tile.querySelector(`input[name="fwArMode"][value="${v}"]`)?.nextElementSibling.textContent || v;
        const hhmm = (h, m) => `${String(h).padStart(2, '0')}:${String(m).padStart(2, '0')}`;
        const dayText = (v) => Array.from(get('fwArDays').options).find(o => o.value === String(v))?.text || v;
        if (f.arMode !== ar.arMode) mark(tile.querySelector('input[name="fwArMode"]:checked'), { label: tr('FW_AUTOREBOOT_MODE'), from: modeText(ar.arMode), to: modeText(f.arMode) });
        if (f.arMode === 1 && (f.arHour !== ar.arHour || f.arMinute !== ar.arMinute)) mark(get('fwArHour'), { label: tr('FW_AUTOREBOOT_AT'), from: hhmm(ar.arHour, ar.arMinute), to: hhmm(f.arHour, f.arMinute) });
        if (f.arMode === 1 && f.arDays !== ar.arDays) mark(get('fwArDays'), { label: tr('FW_AUTOREBOOT_EVERY'), from: dayText(ar.arDays), to: dayText(f.arDays) });
        if (f.arMode === 2 && f.arHeapKb !== ar.arHeapKb) mark(get('fwArHeap'), { label: tr('FW_AUTOREBOOT_BELOW'), from: `${ar.arHeapKb} ${tr('UNIT_KO')}`, to: `${f.arHeapKb} ${tr('UNIT_KO')}` });
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this._arBar.update(diffs);
    }
    saveAutoReboot() {
        if (!this._ar) return;
        const f = this._autoRebootForm();
        putJSONSync('/setgeneral', f, (err) => {
            if (err) return ui.serviceError(err);
            this._ar = f;
            if (general._lastSettings) Object.assign(general._lastSettings, f);
            this.revertAutoReboot();
            ui.toast(tr('MSG_SAVE_SUCCESS'));
        });
    }
    _renderAutoRebootState() {
        const tile = get('fwAutoRebootTile'), ar = this._ar;
        if (!tile || !ar) return;
        const q = (s) => tile.querySelector(s);
        tile.dataset.mode = ar.arMode;
        const lang = document.documentElement.lang || undefined;
        const fmt = (d) => d.toLocaleString(lang, { weekday: 'short', day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit' });
        let next = '';
        clearTimeout(this._arNextTimer);
        if (ar.arMode === 1) {
            const now = Date.now();
            const earliest = now + (ar.arDays * 86400 - 82800 - deviceUptimeSeconds) * 1000;
            const d = new Date(now);
            d.setHours(ar.arHour, ar.arMinute, 0, 0);
            while (d.getTime() < Math.max(now, earliest)) d.setDate(d.getDate() + 1);
            next = fmt(d);
            this._arNextTimer = setTimeout(() => this._renderAutoRebootState(), d.getTime() - now + 60000);
        }
        let last = '';
        if (this._arLast) {
            const l = this._arLast;
            last = tr(l.cause === 1 ? 'FW_AUTOREBOOT_TIME' : 'FW_AUTOREBOOT_HEAP');
            if (l.cause === 2) last += ` (${l.kb} ${tr('UNIT_KO')})`;
            if (l.epoch > 1700000000) last = `${fmt(new Date(l.epoch * 1000))} · ${last}`;
        }
        q('.fw-ar-next').textContent = next;
        q('.fw-ar-last').textContent = last;
        q('.fw-ar-next-row').hidden = !next;
        q('.fw-ar-last-row').hidden = !last;
        q('.fw-ar-facts').hidden = !next && !last;
    }
    _checkAutoRebootClash(f) {
        const p = get('fwAutoRebootTile')?.querySelector('.fw-ar-clash');
        if (!p) return;
        if (f.arMode !== 1) { p.hidden = true; return; }
        const t = f.arHour * 60 + f.arMinute;
        const check = (list) => {
            p.hidden = !(list || []).some(sc => {
                if (sc.enabled === false || (sc.timeRef && sc.timeRef !== 'clock')) return false;
                const dt = Math.abs(sc.hour * 60 + sc.minute - t);
                return Math.min(dt, 1440 - dt) <= 2;
            });
        };
        if (Array.isArray(somfy.schedules)) return check(somfy.schedules);
        if (this._arSchedules) return check(this._arSchedules);
        getJSONSync('/schedules', (err, list) => { if (!err) { this._arSchedules = list; check(list); } });
    }
    checkNow() {
        this._catalog = null;
        this.refreshUpdateBadge(true);
    }
    _log = { pos: null, text: '', paused: false, busy: false, dec: new TextDecoder() };
    async pollLog() {
        const lg = this._log;
        if (lg.busy || lg.paused || document.hidden || currentLeafId !== 'divFirmware' || !this._tabs || this._tabs.current() !== 3) return;
        lg.busy = true;
        try {
            const r = await fetch(baseUrl + '/log' + (lg.pos === null ? '' : '?from=' + lg.pos), { cache: 'no-store', headers: { apikey: security.apiKey || '' } });
            if (!r.ok) { noteAuthFailure({ htmlError: r.status }); return; }
            const start = parseInt(r.headers.get('X-Log-Start'), 10) || 0;
            const bytes = new Uint8Array(await r.arrayBuffer());
            if (lg.pos !== null && start !== lg.pos) lg.text += '\n\u0001' + tr(start > lg.pos ? 'FW_LOG_GAP' : 'FW_LOG_REBOOT') + '\n';
            else if (lg.pos !== null && !bytes.length) return;
            lg.pos = start + bytes.length;
            lg.text = (lg.text + lg.dec.decode(bytes, { stream: true }).replace(/\r/g, '')).slice(-65536);
            this.renderLog();
        }
        catch (e) { }
        finally { lg.busy = false; }
    }
    renderLog() {
        const pre = get('preFwLog');
        const atEnd = pre.scrollHeight - pre.scrollTop - pre.clientHeight < 40;
        pre.innerHTML = this._log.text.split('\n').map(l => {
            const ts = (l.match(/^(\d\d:\d\d:\d\d|\+\d+\.\ds) /) || [''])[0], b = l.slice(ts.length);
            const cls = b.startsWith('\u0001') ? 'is-mark' : /^(E \(|\[E\])/.test(b) ? 'is-err' : /^(W \(|\[W\])/.test(b) ? 'is-warn' : '';
            const txt = escHtml(b.replace('\u0001', ''));
            return (ts ? `<span class="fw-log-ts">${ts}</span>` : '') + (cls ? `<span class="${cls}">${txt}</span>` : txt);
        }).join('\n');
        if (atEnd) pre.scrollTop = pre.scrollHeight;
    }
    toggleLogPause() {
        const lg = this._log;
        lg.paused = !lg.paused;
        const btn = get('btnFwLogPause');
        btn.setAttribute('aria-pressed', lg.paused);
        btn.querySelector('use').setAttribute('href', lg.paused ? '#svg-play' : '#svg-stop');
        const label = btn.querySelector('span');
        label.setAttribute('tr', lg.paused ? 'BT_RESUME' : 'BT_PAUSE');
        label.textContent = tr(lg.paused ? 'BT_RESUME' : 'BT_PAUSE');
        if (!lg.paused) this.pollLog();
    }
    logPlainText() {
        return this._log.text.replace(/\u0001/g, '');
    }
    logToClipboard() {
        this.copyText(this.logPlainText());
    }
    copyText(text) {
        if (navigator.clipboard && window.isSecureContext) navigator.clipboard.writeText(text);
        else {
            const ta = document.createElement('textarea');
            ta.value = text;
            document.body.appendChild(ta);
            ta.select();
            document.execCommand('copy');
            ta.remove();
        }
    }
    loadCrash() {
        if (currentLeafId !== 'divFirmware' || !this._tabs || this._tabs.current() !== 3) return;
        getJSON('/crash', (err, c) => { if (!err) this.renderCrash(c); });
    }
    renderCrash(c) {
        const tile = get('fwCrashTile');
        tile.querySelectorAll(':scope > :not(.gen-tile-title)').forEach(el => el.remove());
        this._crash = c;
        if (!c.present) return tile.insertAdjacentHTML('beforeend', `<p class="gen-tile-desc is-ok">${tr('FW_CRASH_NONE')}</p>`);
        const fact = (k, v) => `<div class="fw-fact"><dt>${tr(k)}</dt><dd>${escHtml(v)}</dd></div>`;
        tile.insertAdjacentHTML('beforeend', `<p class="gen-tile-desc is-warning">${tr('FW_CRASH_DESC')}</p>
            <dl class="fw-facts">${fact('FW_CRASH_TASK', c.task)}${fact('FW_CRASH_PC', c.pc)}${fact('FW_CRASH_VERSION', tr(c.sameElf ? 'FW_CRASH_THIS_VERSION' : 'FW_CRASH_OTHER_VERSION'))}</dl>
            <pre class="fw-log-pre fw-crash-trace">${escHtml(c.bt)}</pre>
            <p class="gen-tile-desc">${tr('FW_CRASH_HINT')}</p>
            <div class="lg-tools">
            <button type="button" class="gen-btn" onclick="firmware.crashToClipboard();"><svg><use href="#svg-clipboard"></use></svg><span>${tr('BT_COPY')}</span></button>
            <button type="button" class="gen-btn" onclick="firmware.downloadCrash();"><svg><use href="#svg-download"></use></svg><span>${tr('BT_DOWNLOAD')}</span></button>
            <button type="button" class="gen-btn" onclick="firmware.eraseCrash();"><svg><use href="#svg-trash"></use></svg><span>${tr('BT_CLEAR')}</span></button>
            </div>`);
    }
    crashToClipboard() {
        const c = this._crash;
        const ver = c.sameElf ? document.querySelector('.fw-version').textContent : '?';
        this.copyText(`ESPSomfy-RTS ${ver}  elf ${c.elf}\ntask ${c.task}  pc ${c.pc}  cause ${c.cause}${c.corrupted ? '  (corrupted)' : ''}\nBacktrace: ${c.bt}`);
    }
    async eraseCrash() {
        if (!await ui.confirm({ level: 'danger', icon: 'svg-trash', title: tr('PROMPT_CRASH_CLEAR'), confirm: tr('BT_CLEAR') })) return;
        putJSONSync('/crash', {}, (err, c) => err ? ui.serviceError(err) : this.renderCrash(c));
    }
    async downloadCrash() {
        const r = await fetch(baseUrl + '/crash?raw=1', { cache: 'no-store', headers: { apikey: security.apiKey || '' } });
        if (!r.ok) { noteAuthFailure({ htmlError: r.status }); return this.loadCrash(); }
        this.saveBlob(await r.blob(), `ESPSomfyRTS coredump ${this._crash.elf}.bin`);
    }
    downloadLog() {
        this.saveBlob(new Blob([this.logPlainText()], { type: 'text/plain' }), 'ESPSomfyRTS ' + new Date().toISOString().slice(0, 19).replace(/:/g, '_') + '.log');
    }
    saveBlob(blob, name) {
        const a = document.createElement('a');
        a.href = URL.createObjectURL(blob);
        a.download = name;
        document.body.appendChild(a);
        a.click();
        a.remove();
        setTimeout(() => URL.revokeObjectURL(a.href), 1000);
    }
    // A dev build carries the sha after the version (v3.0.0-6e58fe6, see build.yaml); a local
    // build keeps the bare FW_VERSION and therefore shows as stable.
    renderVersion(name) {
        if (!name) return;
        const dev = /^v?\d+\.\d+\.\d+-/.test(name);
        get('spanFwVersion').innerText = name;
        document.querySelectorAll('.fw-version').forEach(el => { el.textContent = name; });
        get('fwChannelTile').setAttribute('data-channel', dev ? 'dev' : 'stable');
        document.querySelectorAll('.fw-channel-short').forEach(el => { el.textContent = tr(dev ? 'CHANNEL_DEV' : 'CHANNEL_STABLE'); });
    }
    isMobile() {
        return /Android|iPhone|iPad|iPod|BlackBerry|BB|PlayBook|IEMobile|Windows Phone|Kindle|Silk|Opera Mini/i.test(navigator.userAgent);
    }
    async backup() {
        let overlay = ui.waitMessage(get('divContainer'));
        return await new Promise((resolve, reject) => {
            let xhr = new XMLHttpRequest();
            xhr.responseType = 'blob';
            xhr.onreadystatechange = (evt) => {
                if (xhr.readyState === 4 && xhr.status === 200) {
                    let obj = window.URL.createObjectURL(xhr.response);
                    var link = document.createElement('a');
                    document.body.appendChild(link);
                    let header = xhr.getResponseHeader('content-disposition');
                    let fname = 'backup';
                    if (header) {
                        let start = header.indexOf('filename="');
                        if (start >= 0) {
                            let length = header.length;
                            fname = header.substring(start + 10, length - 1);
                        }
                    }
                    logger.debug('Backup file downloaded:', fname);
                    link.setAttribute('download', fname);
                    link.setAttribute('href', obj);
                    link.click();
                    link.remove();
                    setTimeout(() => { window.URL.revokeObjectURL(obj); }, 0);
                }
            };
            xhr.onload = (evt) => {
                if (typeof overlay !== 'undefined') overlay.remove();
                let status = xhr.status;
                if (status !== 200) {
                    let err = xhr.response || {};
                    err.htmlError = status;
                    err.service = `GET /backup`;
                    if (typeof err.desc === 'undefined') err.desc = xhr.statusText || httpStatusText[xhr.status || 500];
                    logger.error('Backup download failed:', err);
                    reject(err);
                }
                else {
                    resolve();
                }
            };
            xhr.onerror = (evt) => {
                if (typeof overlay !== 'undefined') overlay.remove();
                let err = {
                    htmlError: xhr.status || 500,
                    service: `GET /backup`
                };
                if (typeof err.desc === 'undefined') err.desc = xhr.statusText || httpStatusText[xhr.status || 500];
                logger.error('Backup request failed:', err);
                reject(err);
            };
            xhr.onabort = (evt) => {
                if (typeof overlay !== 'undefined') overlay.remove();
                reject({ htmlError: xhr.status || 500, service: 'GET /backup' });
            };
            xhr.open('GET', baseUrl.length > 0 ? `${baseUrl}/backup` : '/backup', true);
            // /backup is a configuration route: without this header it answers 401 as soon as a
            // PIN or password is set, which also blocks the OTA path (it starts with backup()).
            xhr.setRequestHeader('apikey', (typeof security !== 'undefined' ? security.apiKey : '') || '');
            xhr.send();
        });
    }

    restore(o = {}) {
        this._rstMigrate = !!o.migrate;
        // A skin with no known data-obj: the hero takes the neutral tint of the Maintenance page.
        const div = this.createFileUploader('/restore', {
            titleKey: 'RESTORE_TITLE', descKey: 'RESTORE_DESC', icon: 'svg-restore', skin: 'fw',
            stateKey: tr('RESTORE_STATE_FILE'), stateValue: '—',
            sectionKey: 'RESTORE_SECTION', hintKey: 'RESTORE_CONFIRM_SUB',
            afterDrop: `
            <div id="rstIntro" class="genmod-note is-info"><svg><use href="#svg-info"></use></svg><span><b>${tr('RESTORE_INTRO_TITLE')}</b>${tr('RESTORE_INTRO')}</span></div>
            <div id="rstBody" class="genmod-form"></div>`
        });
        div.querySelector('#rstBody').addEventListener('change', () => this.syncRestore(div));
        const btn = div.querySelector('#btnUploadFile');
        btn.textContent = tr('BT_RESTORE');
        btn.disabled = true;
        shOverlay(div);
    }
    // The file is read before anything is sent: a v3 backup (NDJSON) tells where it comes from and
    // what it holds. The old format is not decoded, only its generation number is read.
    readBackup(file) {
        const r = new FileReader();
        r.onload = () => this.renderRestore(file, String(r.result));
        r.readAsText(file.slice(0, 65537));
    }
    renderRestore(file, txt) {
        const w = get('divUploadFile'), body = w && w.querySelector('#rstBody');
        if (!body) return;
        const h = escHtml;
        const f = { shade: [], group: [], room: [], schedule: [], repeater: [], listener: [], scene: [] };
        const old = txt[0] !== '{';
        if (!old) txt.split('\n').forEach(l => {
            try { const x = JSON.parse(l); if (Array.isArray(f[x.rec])) f[x.rec].push(x); else f[x.rec] = x; } catch (e) { }
        });
        const meta = f.meta;
        if (!old && !meta) return ui.errorMessage(tr('MSG_ALERT'), tr('ERR_INVALID_FILE_BACKUP'));
        this._rstFile = old ? null : f;
        const s = f.settings || {}, net = f.net || {}, mq = f.mqtt || {}, rd = f.radio || {};
        const same = !old && meta.serverId === window.__serverId;
        const profile = get('divContainer').getAttribute('data-hardwareprofile') || '';
        const otherBoard = !old && meta.profile && meta.profile !== profile;
        const fam = c => c === 'wrover' ? '' : (c || '');
        const otherChip = !old && 'chip' in meta && fam(meta.chip) !== fam(get('divContainer').getAttribute('data-chipmodel'));
        const chipName = c => fam(c) ? `ESP32-${fam(c).toUpperCase()}` : 'ESP32';
        const d = !old && new Date(meta.created), date = d && d.getFullYear() > 2020 ? d.toLocaleDateString() : '';
        const cur = [(somfy.shades || []).length, (somfy.groups || []).length, _rooms.filter(r => r.roomId).length,
            (somfy.schedules || []).length, (somfy.repeaters || []).length, (somfy.listeners || []).length, (somfy.scenes || []).length];
        const fil = [f.shade.length, f.group.length, f.room.length, f.schedule.length, f.repeater.length, f.listener.length, f.scene.length];
        const diff = i => tr('RESTORE_DIFF').replace('%1', fil[i]).replace('%2', cur[i]);
        const emptied = i => !fil[i] && cur[i] && [tr('RESTORE_EMPTIED').replace('%s', cur[i]), 'is-warn'];
        const wipes = !old && !fil[0] && !fil[1] && !fil[2] && (cur[0] || cur[1] || cur[2]);
        const names = new Set(f.schedule.map(x => x.name));
        const lost = (somfy.schedules || []).filter(x => !names.has(x.name)).map(x => h(x.name));
        const conn = [, 'CONNEXION_WIFI', 'CONNEXION_ETHERNET', 'CONNEXION_ETHERNET'][net.connType];
        const rows = [
            ['shades', 'RESTORE_DEVICES_GROUPS', [
                !old && tr('RESTORE_DEVICES_DIFF').replace(/%(\d)/g, (m, i) => i < 4 ? fil[i - 1] : cur[i - 4]),
                wipes && [tr('RESTORE_EMPTIED').replace('%s', cur.slice(0, 3).join(', ')), 'is-warn'],
                tr('RESTORE_ROLLING')]],
            ['', 'SUBTAB_SCHEDULES', [
                !old && diff(3),
                !old && lost.length && [tr('RESTORE_SCHED_LOST').replace('%s', lost.join(', ')), 'is-warn'],
                [tr('RESTORE_SCHED_DEP'), 'rst-dep-note']]],
            ['', 'SUBTAB_SCENES', [
                !old && diff(6),
                !old && emptied(6),
                old && cur[6] && [tr('RESTORE_SCENES_OLD').replace('%s', cur[6]), 'is-warn'],
                [tr('RESTORE_SCENES_DEP'), 'rst-dep-note']]],
            ['repeaters', 'RESTORE_REPEATERS', [!old && diff(4), !old && emptied(4)]],
            ['listeners', 'RESTORE_LISTENERS', [!old && diff(5), !old && emptied(5)]],
            ['settings', 'RESTORE_SYSTEM_SETTINGS', [!old && tr('RESTORE_SYSTEM_SUM').replace('%s', `<em>${h(s.hostname)}</em>`)]],
            ['network', 'RESTORE_NETWORK_SETTINGS', [
                !old && conn && `${tr(conn)} · ${net.dhcp ? 'DHCP' : tr('RESTORE_NET_FIXED').replace('%s', h(net.ip))}`,
                !old && !same && net.connType > 1 && [tr('RESTORE_ETH_IGNORED'), 'is-info']]],
            ['mqtt', 'RESTORE_MQTT_SETTINGS', [!old && (mq.enabled ? tr('RESTORE_MQTT_SUM').replace('%s', h(`${mq.hostname}:${mq.port}`)) : tr('IS_DISABLED'))]],
            ['transceiver', 'RESTORE_RADIO_SETTINGS', [
                !old && rd.frequency && `${(+rd.frequency).fmt('#,##0.00')} ${tr('UNIT_MHZ')}`,
                otherChip ? [tr('RESTORE_RADIO_CHIP').replace('%s', h(chipName(meta.chip))), 'is-warn']
                    : otherBoard && [tr('RESTORE_RADIO_BOARD').replace('%s', h(tr(meta.profile))), 'is-warn'],
                old && parseInt(txt) < 25 && [tr('RESTORE_OLD_RADIO'), 'is-warn']]]
        ];
        // Migration (setup wizard): everything but the network, which the wizard configures right
        // after; the connType of other hardware could lock the device out.
        const on = b => b === 'shades' ? !wipes : this._rstMigrate && b !== 'network';
        const seg = (b, c) => `<span class="gen-seg gen-seg-bool"><input type="checkbox" ${b ? `data-bind="${b}"` : 'disabled'}${c ? ' checked' : ''}><span class="gen-seg-yes">${tr('BT_YES')}</span><span class="gen-seg-no">${tr('BT_NO')}</span></span>`;
        const chip = (t, c = '') => `<span class="rst-chip ${c}">${t}</span>`;
        body.innerHTML = `
        <div class="rst-file">
        <span class="rst-file-ico"><svg><use href="#svg-save"></use></svg></span>
        <b class="rst-file-name">${h(file.name)}</b>
        <span class="rst-file-sub">${(file.size / 1024).fmt('#,##0.0')} ${tr('UNIT_KO')} · ${old ? tr('RESTORE_OLD_READ') : tr('RESTORE_CREATED').replace('%s', date || '—')}</span>
        <label for="fileName" class="gen-btn">${tr('BT_CHANGE')}</label>
        <div class="rst-meta">${old ? chip(tr('RESTORE_OLD_FORMAT'), 'is-info') : chip(tr(same ? 'RESTORE_SAME_DEVICE' : 'RESTORE_OTHER_DEVICE'), same ? 'is-ok' : 'is-info')
            + chip(h(meta.fw)) + chip(h([meta.chip, meta.profile && tr(meta.profile)].filter(Boolean).join(' · ')), otherBoard || otherChip ? 'is-warn' : '')}</div>
        </div>
        <div class="icon-pack-label"><span>${tr('RESTORE_WHAT')}</span><span id="restoreCount"></span></div>
        <div id="jsUniRestore" class="rst-checks">${rows.map(([b, k, l]) => `
        <div class="gen-row rst-row${b ? '' : ' rst-dep'}"><span class="gen-row-text"><b>${tr(k)}</b>${l.filter(Boolean).map(x => Array.isArray(x)
            ? `<span class="${x[1]}">${x[0]}</span>` : `<span>${x}</span>`).join('')}</span>${seg(b, b ? on(b) : on('shades'))}</div>`).join('')}
        </div>
        <div class="genmod-note rst-never"><svg><use href="#svg-lock"></use></svg><span><b>${tr('RESTORE_NEVER_TITLE')}</b>${tr('RESTORE_NEVER')}</span></div>`;
        w.querySelectorAll('#rstIntro, .file-drop').forEach(e => { e.style.display = 'none'; });
        w.querySelector('#uploadState .genmod-state-val').innerHTML = old ? tr('RESTORE_OLD_FORMAT') : `${h(s.hostname)}${date ? `<small>${date}</small>` : ''}`;
        this.syncRestore(w);
    }
    // Schedules have no option of their own in the firmware (they follow opts.shades): their Yes/No mirrors it.
    syncRestore(w) {
        const ins = [...w.querySelectorAll('#jsUniRestore input[data-bind]')], n = ins.filter(c => c.checked).length;
        w.querySelectorAll('.rst-dep input').forEach(c => { c.checked = ins[0].checked; });
        w.querySelector('#restoreCount').textContent = tr('RESTORE_COUNT').replace('%1', n).replace('%2', ins.length);
        const btn = w.querySelector('#btnUploadFile');
        btn.disabled = !n;
        btn.textContent = n ? `${tr('BT_RESTORE')} (${n})` : tr('BT_RESTORE');
        this.restoreDupes(w);
    }
    // Duplicate ids in the state after the restore: each category comes from the file (Yes) or stays
    // the device's (No). The order replays the firmware: kept repeaters and listeners, file repeaters,
    // devices then groups (the first one keeps its id), file listeners last.
    restoreDupes(w) {
        w.querySelectorAll('.rst-dup').forEach(e => e.remove());
        const f = this._rstFile, on = b => !!w.querySelector(`#jsUniRestore input[data-bind="${b}"]`)?.checked;
        const row = w.querySelector('#jsUniRestore input[data-bind="shades"]')?.closest('.gen-row').querySelector('.gen-row-text');
        if (!f || !row) return;
        const r = on('repeaters'), l = on('listeners'), s = on('shades'), seen = new Map(), h = escHtml;
        const add = (fromFile, list, dev) => list.forEach(x => {
            const addr = +(dev ? x.remoteAddress : x.address), name = x.name || String(addr), first = seen.get(addr);
            if (!addr) return;
            if (!first) return seen.set(addr, { fromFile, name });
            if (!first.fromFile && !fromFile) return;
            const kept = first.fromFile ? '' : first.name;
            row.insertAdjacentHTML('beforeend', `<span class="is-warn rst-dup">${tr(dev ? 'RESTORE_DUP_MOVED' : 'RESTORE_DUP_DROPPED')
                .replace('%1', addr).replace('%2', h(first.name)).replace(/%3/g, h(name))}${kept ? ' ' + tr('RESTORE_DUP_KEPT').replace('%s', h(kept)) : ''}</span>`);
        });
        if (!r) add(false, (somfy.repeaters || []).map(a => ({ address: a })));
        if (!l) add(false, somfy.listeners || []);
        if (r) add(true, f.repeater);
        add(s, [...(s ? f.shade : somfy.shades || []), ...(s ? f.group : somfy.groups || [])], true);
        if (l) add(true, f.listener);
    }


    // Release asset name expected by this device, split for display. The hardware part comes from
    // the firmware (FwInfo::boardToken), the only place the naming rule lives: do not rebuild a
    // chip -> suffix table here, it would drift (C6, FW_ASSET_VARIANT).
    assetNameParts() {
        const cont = get('divContainer');
        const profile = (cont.getAttribute('data-hardwareprofile') || '').toUpperCase();
        // The profile is not part of the name (the firmware token already holds the box suffix):
        // it only picks a help paragraph.
        const box = profile === 'BOX-ETH' || profile === 'BOX-WIFI';
        return { middle: '_ota_', device: cont.getAttribute('data-assetdevice') || '', box: box };
    }

    fileIdCard() {
        const p = this.assetNameParts();
        const device = p.device ? `<span class="fw-you">${p.device}</span>` : '';
        // data-tooltip-tr takes several keys and joins them as paragraphs (showAppTooltip(),
        // 20-shell.js): only the paragraphs relevant to this device are listed.
        const tips = ['FIRMWARE_MA_FILE_TOOLTIP_VERSION'];
        tips.push(p.device ? 'FIRMWARE_MA_FILE_TOOLTIP_GREEN' : 'FIRMWARE_MA_FILE_TOOLTIP_ANYBOARD');
        tips.push('FIRMWARE_MA_FILE_TOOLTIP_KIND_FW', 'FIRMWARE_MA_FILE_TOOLTIP_KIND_INSTALL');
        if (p.box) tips.push('FIRMWARE_MA_FILE_TOOLTIP_BOX');
        return `
        <div class="fw-band fw-id">
        <div class="fw-band-label">
        <span>${tr('FIRMWARE_MA_FILE_FOR_DEVICE')}</span>
        <div class="help-container" data-tooltip-title-tr="FIRMWARE_MA_FILE_TOOLTIP_TITLE" data-tooltip-tr="${tips.join(',')}">
        <svg class="help-svg"><use href="#icon-question"></use></svg>
        </div>
        </div>
        <div class="fw-id-name"><span class="fw-lit">ESPSomfyRTS_</span><span class="fw-ver">${tr('FIRMWARE_MA_FILE_TOK_VERSION')}</span><span class="fw-lit">${p.middle}</span>${device}<span class="fw-lit">.bin</span></div>
        <ul class="fw-id-help">${tips.map(k => `<li>${tr(k)}</li>`).join('')}</ul>
        </div>`;
    }

    // The file name must stay on one line, so it is shrunk rather than wrapped. CSS cannot do it:
    // the length depends on the chip (42 to 49 characters) and on the system monospace font, so it
    // is measured once the overlay is in the document. The 8px floor is only a safety net.
    fitFileName(root) {
        const el = (root || document).querySelector('.fw-id-name');
        if (!el) return;
        el.style.fontSize = '';
        // When the name fits, scrollWidth equals clientWidth exactly: test without a margin. The
        // 1px margin belongs to the computation only (integer rounding of scrollWidth, subpixels).
        const avail = el.clientWidth, natural = el.scrollWidth;
        if (avail <= 0 || natural <= avail) return;
        const base = parseFloat(getComputedStyle(el).fontSize) || 13;
        el.style.fontSize = Math.max(8, Math.floor(base * (avail - 1) / natural * 10) / 10) + 'px';
    }

    // Backup row: GitHub window footer, upload step 3, factory reset.
    backupRow(descKey) {
        return `<button type="button" id="btnBackupCfg" class="genmod-backup backup-row" onclick="firmware.backup()">
        <span class="genmod-backup-ico"><svg><use href="#svg-save"></use></svg></span>
        <span class="gen-row-text"><b>${tr('FIRMWARE_MT_SAVE_BACKUP')}</b><span>${tr(descKey || (this.isMobile() ? 'FIRMWARE_MT_SAVE_BACKUP_DESC_MOB' : 'FIRMWARE_MT_SAVE_BACKUP_DESC'))}</span></span>
        <svg class="genmod-backup-go"><use href="#svg-download"></use></svg>
        </button>`;
    }
    factoryReset() {
        const div = document.createElement('div');
        div.className = 'side-panel-overlay';
        const btn = (id, key, kind = '') => `<button type="button" class="gen-btn${kind}" data-id="${id}" disabled>${tr(key)}</button>`;
        div.innerHTML = `
        <aside class="side-panel is-danger" role="alertdialog" aria-modal="true" aria-labelledby="factoryPanelTitle">
        ${panelHead({ icon: 'svg-trash', tone: 'bad', id: 'factoryPanelTitle', title: tr('PROMPT_FACTORY_TITLE'), close: true, center: true })}
        <div class="side-panel-body">
        <div class="genmod-note is-danger"><svg><use href="#svg-warning"></use></svg><div>${tr('PROMPT_FACTORY_SUB')}</div></div>
        <ul class="msg-cons">${['DEVICES', 'SETTINGS', 'LANGS', 'MOTORS'].map(k => `<li>${tr('PROMPT_FACTORY_CONS_' + k)}</li>`).join('')}</ul>
        ${this.backupRow('FIRMWARE_MT_SAVE_BACKUP_DESC')}
        <label class="msg-check"><input type="checkbox"><span>${tr('PROMPT_FACTORY_CHECK')}</span></label>
        </div>
        <div class="side-panel-foot"><div class="genmod-foot-btns">
        ${btn('net', 'BT_FACTORY_KEEP_NET')}${btn('all', 'BT_FACTORY_ALL', ' gen-btn-danger')}
        </div></div>
        </aside>`;
        const acts = div.querySelectorAll('[data-id]');
        div.querySelector('.msg-check input').onchange = (e) => acts.forEach(b => { b.disabled = !e.target.checked; });
        const close = openSidePanel(div);
        div.querySelector('.genmod-close').focus();
        acts.forEach(b => b.onclick = () => {
            const keepNetwork = b.dataset.id === 'net';
            close();
            putJSON('/factoryReset', { confirm: 'factory', keepNetwork }, (err) => {
                if (err) return ui.serviceError(get('divContainer'), err);
                general.reloadApp = keepNetwork;
                document.querySelectorAll('.socket-wait').forEach(w => w.remove());
                ui.waitMessage(get('divContainer'), 'WAIT_MSG_FACTORY', {
                    steps: keepNetwork
                        ? [['WAIT_STEP_ERASE', 'cur'], ['WAIT_STEP_REBOOT', 'todo'], ['WAIT_STEP_RECONNECT', 'todo']]
                        : [['WAIT_STEP_ERASE', 'cur']],
                    note: keepNetwork ? 'WAIT_MSG_DONT_UNPLUG' : ''
                }).classList.add('socket-wait');
                expectReboot(keepNetwork ? null : () => this.factoryGoneWait());
            });
        });
    }
    // Full reset: the device comes back as new on its own access point, never on this network.
    factoryGoneWait() {
        const ov = document.querySelector('.socket-wait');
        const inner = ov && ov.querySelector('.wait-overlay-inner');
        if (!inner) return;
        ov.classList.add('is-final');
        const em = (t) => `<b class="wait-overlay-em">${t}</b>`;
        inner.innerHTML = `<span class="wait-overlay-done"><svg><use href="#svg-wifi"></use></svg></span>
        <div class="wait-overlay-text">${tr('WAIT_MSG_FACTORY_DONE')}</div>
        <p class="wait-overlay-lead">${tr('WAIT_MSG_FACTORY_DONE_DESC')}</p>
        <ul class="wait-overlay-steps">
        <li class="is-todo">${tr('WAIT_STEP_JOIN_AP').replace('{NAME}', em('ESPSomfyRTS'))}</li>
        <li class="is-todo">${tr('WAIT_STEP_OPEN_AP').replace('{URL}', em('http://192.168.4.1'))}</li>
        </ul>`;
    }
    // Task window (GitHub, upload, restore): the genmod- shell, full screen on mobile
    // (genmod-task, overlays.css).
    taskWindow(id, o, extraClass = '') {
        const div = document.createElement('div');
        div.id = id;
        div.className = `modal-overlay genmod-overlay genmod-task ${extraClass}`.trim();
        div.innerHTML = `<div class="message-content genmod-window">${genModalShell(o)}</div>`;
        div.onclick = (e) => { if (e.target.closest('[data-genmod-close]')) requestCloseOverlay(div); };
        return div;
    }
    createFileUploader(service, o) {
        const isRestore = service === '/restore';
        const pickKey = isRestore ? 'FILE_PICK_BACKUP' : 'FILE_PICK_FIRMWARE';
        const step = (n, content) => `
        <div class="genmod-step">
        <div class="genmod-step-rail"><span class="genmod-step-num">${n}</span><span class="genmod-step-line"></span></div>
        <div class="genmod-step-body">${content}</div>
        </div>`;
        const drop = `
        <input id="fileName" type="file" name="updateFS" style="display:none"
        onchange="const f=this.files[0];if(f){get('span-selected-file').innerText=f.name;if(get('rstBody'))firmware.readBackup(f)}"/>
        ${fileDropZone('fileName', pickKey, 'span-selected-file')}`;
        const inProgress = (titleKey, msgKey) => `
        <p id="divUploadInProgressNotice" class="gen-tile-desc is-warning" style="display:none"><b>${tr(titleKey)}</b><br>${tr(msgKey)}</p>`;
        // no-feedback: no press or flash effect on the buttons during this sensitive flow.
        const div = this.taskWindow('divUploadFile', Object.assign({
            id: 'upload', footId: 'uploadFoot',
            bodyHtml: `
            <form method="POST" action="#" enctype="multipart/form-data" id="frmUploadApp" class="genmod-form">
            <div id="divInstText"></div>
            ${isRestore ? drop : `
            <div class="vertical-steps-container">
            ${step(1, `<div><b>${tr('FIRMWARE_MA_UPDATE_GET_FILE')}</b>
            <a href="${GITHUB_RELEASES_URL}" target="_blank" class="link genmod-link">${tr('FIRMWARE_MA_UPDATE_FROM_GITHUB')}<svg class="svgInTextSmall"><use href="#svg-linkOut"></use></svg></a>
            ${this.fileIdCard()}</div>`)}
            ${step(2, drop)}
            ${step(3, this.backupRow())}
            </div>`}
            ${o.afterDrop || ''}
            <div id="divFileUploadProgress" style="display:none">
            <div class="progress-bar-header"><span class="progress-bar-label"></span><span class="progress-bar-value" id="progFileUpload-value">0%</span></div>
            <div class="progress-bar" id="progFileUpload"><div class="progress-bar-fill"></div></div>
            </div>
            ${inProgress(isRestore ? 'PROMPT_RESTORE_IN_PROGRESS_TITLE' : 'PROMPT_UPDATE_IN_PROGRESS_TITLE', isRestore ? 'PROMPT_RESTORE_IN_PROGRESS_MSG' : 'PROMPT_UPDATE_IN_PROGRESS_MSG')}
            </form>`
        }, o), 'no-feedback');
        div.querySelector('#uploadFoot').innerHTML = `
        <button id="btnClose" type="button" class="gen-btn" data-genmod-close>${tr('BT_CANCEL_1')}</button>
        <button id="btnUploadFile" type="button" class="gen-btn gen-btn-primary" onclick="firmware.uploadFile('${service}',get('divUploadFile'),ui.fromElement(get('divUploadFile')))">${tr('BT_UPLOAD_FILE')}</button>`;
        return div;
    }
    procMemoryStatus(mem) {
        // The firmware sends bytes (NetManager::emitHeap); shown here in KB. Exact bytes remain
        // available on /discovery.
        const ko = (v) => (typeof v === 'number' ? (v / 1024).fmt('#,##0.0') : '--');
        const set = (id, v) => { const sp = get(id); if (sp) sp.textContent = v; };
        set('spanFreeMemory', ko(mem.free));
        set('spanMaxMemory', ko(mem.max));
        set('spanMinMemory', ko(mem.min));
        document.querySelectorAll('.fw-free-mem').forEach(el => { el.textContent = ko(mem.free); });
        document.querySelectorAll('.fw-ar-heap-now').forEach(el => { el.textContent = ko(mem.max); });
        if (mem && mem.free) {
            const totalRam = mem.total ? mem.total : 265672;
            const usedPct = Math.min(100, Math.max(0, Math.round(((totalRam - mem.free) / totalRam) * 100)));
            get('fwRamBar')?.style.setProperty('--progress', `${usedPct}%`);
        }
    }


    // fwStatus (FwInfo::toJSON): installed version, board token, partition table generation and
    // checkForUpdate. The device does not know the latest release: the browser finds it in the
    // catalog (refreshUpdateBadge). Sent on every socket connection, so it also signals the
    // device's return after an install (finishInstall).
    procFwStatus(info) {
        this.fwInfo = info;
        this.renderInstallSpace(info.install);
        // Back from Install mode after a successful upload (home('?installed') on its page).
        if (!this._installedSeen) {
            this._installedSeen = true;
            if (new URLSearchParams(location.search).has('installed')) {
                ui.toast({ title: tr('GIT_RELEASE_SUCCESS_TITLE'), detail: tr('MSG_FW_INSTALLED').replace('%1', `v${info.appVersion?.name || ''}`) });
                history.replaceState(null, '', location.pathname + location.hash);
            }
        }
        const gitInst = get('divGitInstall');
        if (gitInst && this._pendingInstall && this._pendingInstall.sent) {
            this.finishInstall(gitInst, info);
            return;
        }
        this.refreshUpdateBadge();
    }

    renderInstallSpace(ins) {
        if (!ins?.size) return;
        if (ins.valid) fwMeter('fwInstallBar', 'spanInstallPct', 'info-install-status', ins.size, ins.used);
        else {
            get('spanInstallPct').textContent = '—';
            get('info-install-status').textContent = tr('FW_INSTALL_ABSENT');
            const bar = get('fwInstallBar');
            bar.style.setProperty('--progress', '0%');
            bar.classList.remove('is-full');
        }
        const ver = !ins.valid ? tr('FW_INSTALL_ABSENT') : ins.ver ? `v${ins.ver}` : '—';
        document.querySelectorAll('.fw-rescue-ver').forEach(e => { e.textContent = ver; });
        get('btnInstallRepair').hidden = !!ins.valid;
    }
    // Without Install mode, the 3 power cuts lead nowhere: reinstall the image of the running
    // version, else of the latest stable in the catalog.
    async repairInstallMode() {
        const wait = ui.waitMessage(get('divContainer'), 'WAIT_MSG_LOADING');
        try {
            const vs = (await this.loadCatalog()).versions || [];
            const cur = this.fwInfo?.fwVersion?.name || '';
            const img = x => x.boards?.[this.boardKey()]?.install;
            const v = vs.find(x => (x.tag === cur || x.tag === `v${cur}`) && img(x)) || vs.find(x => !x.dev && img(x)) || vs.find(img);
            const inst = v && img(v);
            if (!inst) throw new Error('no install image');
            await this.updateInstallMode(inst);
            general.reload();
        }
        catch (e) { ui.errorMessage(`${tr('ERR_INSTALL_MODE_REPAIR')} (${e.message})`); }
        finally { wait.remove(); }
    }

    // "Update available" badge: highest catalog release for this board and this partition table,
    // compared with the installed version.
    async refreshUpdateBadge(force) {
        const info = this.fwInfo || {};
        const blk = get('divFwUpd');
        document.body.classList.remove('fw-update');
        if (blk) {
            this.renderVersion(info.fwVersion?.name);
            get('spanFwFileDesc').innerText = tr('FW_UPDATE_FILE_DESC').replace('%1', this.boardKey() || 'esp32');
        }
        if (info.checkForUpdate === false && !force) return this.setUpdateState('off');
        let latest = null;
        try {
            const rel = await this.loadReleases(this.isPreRelease(info.appVersion));
            const current = this.verNum(info.appVersion);
            for (const r of rel.releases) {
                if (!r.asset || r.main) continue;
                if (this.verNum(r.version) > current && (!latest || this.verNum(r.version) > this.verNum(latest.version))) latest = r;
            }
        } catch (e) {
            logger.debug('Update catalog unavailable:', e);
            return this.setUpdateState('error');
        }
        if (!latest) return this.setUpdateState('idle');
        const name = latest.version.name, msg = tr('FW_BADGE_NEW').replace('%1', name);
        document.querySelector('.sub-nav-item[data-grpid="divFirmware"]').dataset.upd = name;
        document.querySelector('.sb-upd-ver').textContent = msg;
        document.body.classList.add('fw-update');
        this.setUpdateState('new', latest);
        if (force || document.body.classList.contains('onboarding-active')) return;
        let seen = null;
        try { seen = localStorage.getItem('fwUpdSeen'); } catch (e) { /* storage denied */ }
        if (seen === name) return;
        const done = t => {
            t.close();
            try { localStorage.setItem('fwUpdSeen', name); } catch (e) { /* storage denied */ }
        };
        ui.toast({
            id: 'fwUpd', level: 'info', icon: 'svg-download', title: msg,
            detail: escHtml(`${tr('FIRMWARE_MT_INSTALLED')} ${info.fwVersion?.name || ''}`),
            actions: [{ label: tr('SETUP_LATER_SHORT'), onClick: done },
                { label: tr('BT_SEE'), onClick: t => { done(t); activateGrpid('divFirmware'); } }]
        });
    }
    setUpdateState(state, latest) {
        const blk = get('divFwUpd');
        if (!blk) return;
        blk.setAttribute('data-state', state);
        get('fwHero').setAttribute('data-state', state);
        if (this._checkedTimer) { clearInterval(this._checkedTimer); this._checkedTimer = null; }
        if (state === 'new') {
            this._latestTag = latest.version.name;
            get('spanFwLatest').innerText = latest.version.name;
            get('spanFwInstall').innerText = tr('FW_INSTALL_VER').replace('%1', latest.version.name);
        }
        get('fwHeroTitle').innerText = tr({ new: 'FW_UPDATE_AVAILABLE', idle: 'FW_BADGE_UPTODATE', off: 'FW_BADGE_OFF', error: 'FW_UPDATE_CHECK_FAIL' }[state]);
        const title = get('gitUpdateDesc'), sub = get('gitUpdateChecked');
        title.innerText = tr({ new: 'FW_UPDATE_AVAILABLE', idle: 'FW_UPDATE_UPTODATE', off: 'FW_UPDATE_CHECK_OFF', error: 'FW_UPDATE_CHECK_FAIL' }[state]);
        if (state === 'error') { sub.innerText = tr('FW_UPDATE_CHECK_FAIL_DESC'); return; }
        if (state === 'off') { sub.innerText = ''; return; }
        const paint = () => { sub.innerText = `${tr('FW_UPDATE_CHECKED')} ${shadeSetup.agoText(this._catalogAt || Date.now())}`; };
        paint();
        this._checkedTimer = setInterval(paint, 30000);
    }

    async showReleaseNotes() {
        if (!this._latestTag) return;
        const r = await this.getReleaseInfo(this._latestTag);
        this.notesModal(this._latestTag, r?.info?.body ? this.parseMarkdown(r.info.body) : `<p>${tr('ERR_GIT_NOTE')}</p>`);
    }
    // Side panel (bottom sheet on mobile). Not ui.infoMessage(): that is a critical alert, which
    // does not close on an outside click.
    notesModal(tag, html) {
        const url = `${GITHUB_RELEASES_URL}/tag/${encodeURIComponent(tag)}`;
        const div = document.createElement('div');
        div.className = 'side-panel-overlay';
        div.innerHTML = `
        <aside class="side-panel" role="dialog" aria-modal="true" aria-labelledby="notesPanelTitle">
        ${panelHead({ icon: 'svg-doc', id: 'notesPanelTitle', title: tr('NOTES_KICKER'), desc: escHtml(tag) })}
        <div class="side-panel-body"><div class="side-panel-sec side-panel-md">${html}</div></div>
        <div class="side-panel-foot"><div class="genmod-foot-btns">
        <a class="gen-btn" href="${url}" target="_blank" rel="noopener"><span>${tr('NOTES_GITHUB')}</span><svg><use href="#svg-linkOut"></use></svg></a>
        <button type="button" class="gen-btn gen-btn-primary" data-close>${tr('BT_CLOSE')}</button>
        </div></div>
        </aside>`;
        openSidePanel(div);
    }

    setInstallBar(id, pct) {
        const p = get(id);
        if (!p) return;
        p.style.setProperty('--progress', `${pct}%`);
        const val = get(`${id}-value`);
        if (val) val.textContent = `${pct}%`;
    }
    setInstallStatus(text) {
        const status = get('divGitPostStatus');
        const textEl = get('spanGitPostStatusText');
        if (!status || !textEl) return;
        status.hidden = false;
        textEl.textContent = text;
    }
    // One bar measures the current step and is reset on each change. Step 3 has nothing to
    // measure (waiting for the device, then the language packs): the divGitPostStatus spinner
    // replaces the bar.
    setInstallPhase(div, step, label) {
        div.querySelectorAll('.git-istep').forEach(el => {
            const n = parseInt(el.dataset.istep, 10);
            el.classList.toggle('is-done', n < step);
            el.classList.toggle('is-current', n === step);
            el.querySelector('.genmod-step-num').innerHTML = n < step ? '<svg><use href="#svg-check"></use></svg>' : n;
        });
        const busy = div.querySelector('#btnGitInstBusy span:last-child');
        if (busy) busy.textContent = tr(step < 3 ? 'GIT_INSTALL_BUSY' : 'GIT_INSTALL_REBOOTING');
        const bar = div.querySelector('#divInstallBar');
        if (bar) bar.style.display = step < 3 ? '' : 'none';
        if (step < 3) {
            const l = div.querySelector('#spanInstallPhase');
            if (l) l.textContent = label;
            this.setInstallBar('progInstall', 0);
        }
        else this.setInstallStatus(label);
    }

    getMainVersion(verStr) {
        if (!verStr) return 0;
        const match = verStr.match(/[vV]?(\d+)/);
        return match ? parseInt(match[1], 10) : 0;
    }

    // Steps: 1 = download from Pages, 2 = send to /updateFirmware, 3 = reboot then language packs.
    // Removing genmod-task turns the full-screen mobile window into a bottom sheet.
    renderGitInstallProgress(div, verName) {
        div.classList.remove('genmod-task');
        if (div.getAttribute('data-mode') !== 'dev') div.removeAttribute('data-mode');
        const step = (n, k, d) => `<div class="genmod-step git-istep" data-istep="${n}">
            <div class="genmod-step-rail"><span class="genmod-step-num">${n}</span><span class="genmod-step-line"></span></div>
            <div class="genmod-step-body"><b>${tr(k)}</b><span>${tr(d)}</span></div></div>`;
        div.innerHTML = `<div class="message-content genmod-window">${genModalShell({
            id: 'gitInst', icon: 'svg-cloudDownload', titleKey: 'FIRMWARE_OTA_TITLE', descKey: 'GIT_INSTALL_DESC', skin: 'fw',
            stateKey: tr('GIT_INSTALL_UPDATE'), stateValue: `<span class="git-old">v${escHtml(this.fwInfo?.appVersion?.name || '')} →</span> ${escHtml(verName)}`,
            sectionKey: 'GIT_RELEASE_TITLE', hintKey: 'GIT_INSTALL_HINT', footId: 'gitInstFoot',
            bodyHtml: `<div class="git-isteps">
                ${step(1, 'GIT_RELEASE_TITLE_STEP1', 'GIT_INSTALL_STEP1_DESC')}
                ${step(2, 'GIT_RELEASE_TITLE_STEP2', 'GIT_INSTALL_STEP2_DESC')}
                ${step(3, 'GIT_RELEASE_TITLE_STEP3', 'GIT_INSTALL_STEP3_DESC')}</div>
                <div id="divInstallBar">
                <div class="progress-bar-header"><span class="progress-bar-label" id="spanInstallPhase"></span><span class="progress-bar-value" id="progInstall-value">0%</span></div>
                <div class="progress-bar" id="progInstall"><div class="progress-bar-fill"></div></div></div>
                <div id="divGitPostStatus" class="genmod-note is-info git-post-status" hidden><span class="wiz-spin" aria-hidden="true"></span><div><b id="spanGitPostStatusText"></b><span>${tr('GIT_INSTALL_RECONNECT')}</span></div></div>
                <div class="genmod-note is-warn"><svg><use href="#svg-warning"></use></svg><div><b>${tr('GIT_INSTALL_POWER_TITLE')}</b><span>${tr('GIT_INSTALL_POWER_DESC')}</span></div></div>`
        })}</div>`;
        div.querySelector('.genmod-head-title').textContent = tr('GIT_INSTALL_HEAD').replace('%1', verName);
        div.querySelector('#gitInstFoot').innerHTML = `<button type="button" class="gen-btn gen-btn-primary" id="btnGitInstBusy" disabled><span class="wiz-spin" aria-hidden="true"></span><span>${tr('GIT_INSTALL_BUSY')}</span></button>`;
        // No close button: the install cannot be interrupted. The 'hard' lock set by
        // installGitRelease() also guards the backdrop.
        div.querySelectorAll('.genmod-close').forEach(b => { b.disabled = true; });
        this.setInstallPhase(div, 1, tr('GIT_RELEASE_PHASE_DOWNLOAD').replace('%1', verName));
    }

    // The progress screen cannot be closed and the flash cannot be cancelled on the device: this
    // confirmation is the last point where the user can back out.
    async confirmInstallGitRelease(div) {
        // Recomputed rather than stored: the selection may change between rendering and this click.
        // The button label has only two cases (update, reinstall); the downgrade is said here.
        const sel = div.querySelector('#selVersion');
        const opt = sel && sel.selectedIndex !== -1 ? sel.options[sel.selectedIndex] : null;
        const vernum = opt ? Number(opt.getAttribute('data-vernum')) : 0;
        const currentVerNum = Number(div.getAttribute('data-currentvernum'));
        // Keep the keys as literals in tr('...'): check_i18n.py only sees those (TR_LITERAL), a
        // tr(variable) would escape the missing-key check.
        // The dev build (data-vernum -1) has no comparable number: neither reinstall nor downgrade.
        const isDevBuild = opt && opt.getAttribute('data-devbuild') === 'true';
        const reinstall = !isDevBuild && (!opt || opt.getAttribute('data-installed') === 'true');
        const downgrade = !isDevBuild && !reinstall && vernum < currentVerNum;
        const ok = await ui.confirm({
            level: downgrade ? 'danger' : 'warn',
            icon: 'svg-cloudDownload',
            title: tr('GIT_RELEASE_CONFIRM_TITLE'),
            desc: `<p>${reinstall ? tr('GIT_RELEASE_CONFIRM_SUB_REINSTALL') : downgrade ? tr('GIT_RELEASE_CONFIRM_SUB_DOWNGRADE') : tr('GIT_RELEASE_CONFIRM_SUB')}</p>`,
            confirm: reinstall ? tr('BT_REINSTALL') : downgrade ? tr('BT_INSTALL') : tr('BT_UPDATE')
        });
        if (ok) this.installGitRelease(div);
    }

    async installGitRelease(div) {
        let obj = ui.fromElement(div);


        const rel = (div._rel?.releases || []).find(r => r.version.name === obj.version);
        if (!rel || !rel.asset) return ui.errorMessage(tr('ERR_UNSPECIFIED'));

        if (!this.isMobile()) {
            try { await firmware.backup(); }
            catch (err) { return ui.serviceError(div, err); }
        }
        // 'hard' lock until the device returns (finishInstall): closing would not stop the install,
        // it would only hide the result.
        setOverlayLock(div, 'hard', {
            titleKey: 'PROMPT_UPDATE_IN_PROGRESS_TITLE',
            msgKey: 'PROMPT_UPDATE_IN_PROGRESS_MSG',
        });
        this.renderGitInstallProgress(div, rel.name);
        this._pendingInstall = { tag: rel.version.name, sent: false, install: rel.asset.install };
        try {
            const bin = await this.downloadImage(rel.asset, pct => this.setInstallBar('progInstall', pct));
            this.setInstallPhase(div, 2, tr('GIT_RELEASE_PHASE_INSTALL_MODE'));
            await this.installThroughMode(bin, rel.asset.sha256,
                () => this.setInstallPhase(div, 2, tr('GIT_RELEASE_PHASE_INSTALL')),
                pct => this.setInstallBar('progInstall', pct));
            this._pendingInstall.sent = true;
            this.setInstallPhase(div, 3, tr('GIT_RELEASE_PHASE_REBOOT'));
            // The rest comes with the fwStatus of the socket reconnection (finishInstall). Safety net
            // if the device never returns: otherwise the 'hard' lock would trap the UI.
            this._installTimer = setTimeout(() => this.failInstall(div, tr('ERR_UNSPECIFIED')), 180000);
        }
        catch (err) {
            this.failInstall(div, err.message);
        }
    }
    failInstall(div, msg) {
        clearTimeout(this._installTimer);
        this._pendingInstall = null;
        clearOverlayLock(div);
        closeOverlay(div);
        ui.errorMessage(msg);
    }
    // The version the device reports tells whether the image took. Otherwise it refused the image
    // or the bootloader rolled back to the previous slot (FwInfo::loopRollback).
    async finishInstall(div, info) {
        const pending = this._pendingInstall;
        clearTimeout(this._installTimer);
        const got = info.fwVersion?.name || '';
        const ok = pending.tag === 'dev' || got === pending.tag || `v${got}` === pending.tag;
        if (!ok) return this.failInstall(div, `${tr('ERR_UNSPECIFIED')} (${got})`);
        this._pendingInstall = null;
        // The active language pack belongs to the old version: resend it from the new firmware's
        // tag (fetchGithubRawContent). The factory language ships with the image.
        window.__fwVersionTag = got;
        const codes = [window.__activeLangCode].filter(c => c && c !== window.__defaultLangCode);
        let langFailed = false;
        for (let i = 0; i < codes.length; i++) {
            this.setInstallStatus(tr('GIT_LANG_RESTORE_IN_PROGRESS').replace('%1', codes[i]));
            try { await relayLangViaBrowser(codes[i]); }
            catch (e) { langFailed = true; logger.error('Language pack refresh failed for ' + codes[i] + ':', e); }
        }
        // Install mode is not in the firmware image: it is updated separately when the catalog
        // lists another one. A failure leaves the current one, which still works.
        let installFailed = false;
        const inst = pending.install;
        if (inst && info.install?.id !== inst.id) {
            this.setInstallStatus(tr('GIT_RELEASE_PHASE_INSTALL_UPDATE'));
            try { await this.updateInstallMode(inst); }
            catch (e) { installFailed = true; logger.error('Install mode update failed:', e); }
        }
        // Past the last step: all three steps show as done.
        this.setInstallPhase(div, 4, '');
        clearOverlayLock(div);
        closeOverlay(div);
        let subMsg = langFailed
            ? `${tr('GIT_RELEASE_SUCCESS_1')}<br>${tr('GIT_LANG_RESTORE_FAILED').replace('%1', codes.join(', '))}`
            : `${tr('GIT_RELEASE_SUCCESS_1')}<br>${tr('GIT_RELEASE_SUCCESS_2')}`;
        if (installFailed) subMsg += `<br>${tr('GIT_INSTALL_MODE_UPDATE_FAILED')}`;
        ui.toast({ title: tr('GIT_RELEASE_SUCCESS_TITLE'), detail: subMsg });
        general.reloadApp = true;
        setTimeout(() => general.reload(), 3000);
    }

    // --- Pages catalog (OTA_CATALOG_URL) ---
    verNum(v) {
        const m = /^(alpha|beta|rc)\.?(\d*)$/.exec(v?.suffix || '');
        return (v?.major || 0) * 1e10 + (v?.minor || 0) * 1e7 + (v?.build || 0) * 1e4
            + (m ? ['alpha', 'beta', 'rc'].indexOf(m[1]) + 1 : 4) * 1000 + (m ? Math.min(+m[2] || 0, 999) : 0);
    }
    isPreRelease(v) { return /^(alpha|beta|rc)\b/.test(v?.suffix || ''); }
    async loadCatalog() {
        // Cached five minutes: the badge and the version picker reuse it.
        if (this._catalog && Date.now() - this._catalogAt < 300000) return this._catalog;
        const resp = await fetch(OTA_CATALOG_URL, { cache: 'no-cache' });
        if (!resp.ok) throw new Error('catalog HTTP ' + resp.status);
        this._catalog = await resp.json();
        this._catalogAt = Date.now();
        return this._catalog;
    }
    // Firmware board token (esp32, esp32c6, esp32_BOX_eth...) to the catalog key, the same as the
    // web installer's (box_eth, box_wifi).
    boardKey() {
        const t = this.fwInfo?.board || '';
        return t.includes('_BOX_') ? 'box_' + t.split('_BOX_')[1] : t;
    }
    // `asset` is set only if an image exists for this board and this partition table: an image
    // built for another table would be refused by the /updateFirmware marker anyway.
    async loadReleases(includeDev) {
        const cat = await this.loadCatalog();
        const board = this.boardKey();
        const layout = this.fwInfo?.layout;
        const parse = tag => {
            const m = /^v?(\d+)\.(\d+)\.(\d+)(?:[-.+](.+))?/.exec(tag || '');
            return m ? { name: tag, major: +m[1], minor: +m[2], build: +m[3], suffix: m[4] || '' } : { name: tag, major: 0, minor: 0, build: 0, suffix: '' };
        };
        const releases = (cat.versions || []).filter(v => includeDev || (!v.dev && !v.prerelease)).map(v => {
            const a = (v.boards || {})[board];
            return {
                name: v.name || v.tag,
                version: parse(v.tag),
                preRelease: !!v.prerelease || !!v.dev,
                draft: false,
                main: !!v.dev,
                notes: v.notes,
                date: v.date,
                asset: a && (layout === undefined || a.layout === layout) ? a : undefined,
            };
        });
        return { appVersion: this.fwInfo?.appVersion || {}, releases };
    }
    catalogFetch(includeDev, cb) {
        const overlay = ui.waitMessage(get('divContainer'), 'WAIT_MSG_LOADING');
        this.loadReleases(includeDev)
            .then(rel => { overlay.remove(); cb(null, rel); })
            .catch(err => { overlay.remove(); cb({ desc: `${tr('ERR_GIT_NOTE')} (${err.message})` }, null); });
    }
    // No hash check here: crypto.subtle does not exist on a page served over http://; the device
    // verifies it.
    async downloadImage(asset, onPct) {
        const resp = await fetch(new URL(asset.path, OTA_CATALOG_URL), { cache: 'no-cache' });
        if (!resp.ok || !resp.body) throw new Error('download HTTP ' + resp.status);
        const total = asset.size || Number(resp.headers.get('Content-Length')) || 0;
        const reader = resp.body.getReader();
        const chunks = [];
        let loaded = 0;
        for (;;) {
            const { done, value } = await reader.read();
            if (done) break;
            chunks.push(value);
            loaded += value.length;
            if (total) onPct(Math.min(100, Math.round((loaded / total) * 100)));
        }
        if (asset.size && loaded !== asset.size) throw new Error(`download size ${loaded}/${asset.size}`);
        return new Blob(chunks, { type: 'application/octet-stream' });
    }
    // XMLHttpRequest rather than fetch: only it reports upload progress. The hash goes in the
    // X-Firmware-SHA256 header, checked by the firmware.
    sendImage(blob, sha256, onPct, route = '/updateFirmware') {
        const fd = new FormData();
        fd.append('update', blob, 'firmware.bin');
        return new Promise((resolve, reject) => {
            const xhr = new XMLHttpRequest();
            xhr.open('POST', baseUrl + route);
            xhr.setRequestHeader('apikey', security.apiKey || '');
            if (sha256) xhr.setRequestHeader('X-Firmware-SHA256', sha256);
            xhr.upload.onprogress = e => { if (e.lengthComputable) onPct(Math.round((e.loaded / e.total) * 100)); };
            xhr.onload = () => {
                let body = {};
                try { body = JSON.parse(xhr.responseText); } catch (e) { /* non-JSON body */ }
                if (xhr.status === 200) return resolve(body);
                reject(new Error(body.desc || ('HTTP ' + xhr.status)));
            };
            xhr.onerror = () => reject(new Error('upload failed'));
            xhr.send(fd);
        });
    }
    // The firmware reboots after /updateInstall as soon as it started writing (radio and MQTT
    // stopped), refusal included: wait for it, or the page reload that follows would hit the reboot.
    async updateInstallMode(inst) {
        const bin = await this.downloadImage(inst, () => {});
        if (typeof socket !== 'undefined') socket.close(3000, 'install');
        let err = null;
        try { await this.sendImage(bin, inst.sha256, () => {}, '/updateInstall'); }
        catch (e) { err = e; }
        const start = Date.now();
        let down = false;
        while (Date.now() - start < 90000) {
            await new Promise(r => setTimeout(r, 1500));
            let up = false;
            try { up = (await fetch(baseUrl + '/loginContext', { cache: 'no-store', signal: AbortSignal.timeout(1500) })).ok; }
            catch (e) { /* rebooting */ }
            if (!up) down = true;
            else if (down || Date.now() - start > 6000) break;
        }
        if (err) throw err;
    }
    // The firmware does not write itself: it reboots into Install mode, which answers on the same
    // address and accepts the same token (same secret, same formula as /login).
    async rebootToInstall() {
        if (typeof socket !== 'undefined') socket.close(3000, 'install');
        const resp = await fetch(baseUrl + '/rebootInstall', { method: 'POST', headers: { apikey: security.apiKey || '' } });
        if (resp.ok) return;
        let body = {};
        try { body = await resp.json(); } catch (e) { /* non-JSON body */ }
        throw new Error(trOr('ERR_' + body.code, body.desc || ('HTTP ' + resp.status)));
    }
    async waitInstallMode(timeoutMs = 90000) {
        const end = Date.now() + timeoutMs;
        while (Date.now() < end) {
            await new Promise(r => setTimeout(r, 2000));
            try {
                const resp = await fetch(baseUrl + '/install', { cache: 'no-store' });
                if (resp.ok && (await resp.json()).install) return;
            }
            catch (e) { /* still rebooting */ }
        }
        throw new Error(tr('ERR_INSTALL_MODE_TIMEOUT'));
    }
    // After a failure, Install mode boots back to the firmware only if its image is intact;
    // otherwise it stays and the next page can retry.
    leaveInstallMode() {
        return fetch(baseUrl + '/bootApp', { method: 'POST', headers: { apikey: security.apiKey || '' } }).catch(() => {});
    }
    async installThroughMode(blob, sha256, onReady, onPct) {
        await this.rebootToInstall();
        await this.waitInstallMode();
        onReady();
        try { return await this.sendImage(blob, sha256, onPct); }
        catch (e) { await this.leaveInstallMode(); throw e; }
    }
    async restartInstallMode() {
        if (!await ui.confirm({ icon: 'svg-restart', title: tr('PROMPT_INSTALL_MODE_TITLE'), desc: `<p>${tr('PROMPT_INSTALL_MODE_MSG')}</p>`, confirm: tr('BT_REBOOT') })) return;
        const wait = ui.waitMessage(get('divContainer'), 'WAIT_MSG_INSTALL_MODE');
        wait.classList.add('socket-wait');
        try {
            await this.rebootToInstall();
            await this.waitInstallMode();
            window.location.href = baseUrl + '/';
        }
        catch (e) {
            wait.remove();
            ui.errorMessage(e.message);
        }
    }

    // The mode is never remembered: each opening starts in Production, the dev build stays a
    // deliberate choice.
    setGitMode(el, mode) {
        const div = el.closest('#divGitInstall');
        if (!div || !div.setGitMode) return;
        // The radio stays on the real mode until applyMode() changes it: declining the Developer
        // confirmation must not leave Developer checked.
        const cur = div.getAttribute('data-mode');
        this.showGitMode(div, cur);
        if (cur === mode) return;
        if (mode !== 'dev') return div.setGitMode(mode);
        ui.confirm({ level: 'danger', title: tr('FIRMWARE_DEV_CONFIRM_TITLE'), desc: `<p>${tr('FIRMWARE_DEV_CONFIRM')}</p>`, confirm: tr('BT_ENABLE') })
            .then(ok => { if (ok) div.setGitMode('dev'); });
    }
    showGitMode(div, mode) {
        div.querySelectorAll('input[name="gitMode"]').forEach(r => { r.checked = r.value === mode; });
        div.querySelectorAll('.pair-mode-item').forEach(i => {
            const on = i.dataset.mode === mode;
            i.setAttribute('aria-checked', on);
            i.firstElementChild.innerHTML = on ? '<svg><use href="#svg-check"></use></svg>' : '';
        });
    }

    updateGithub() {
        this.catalogFetch(true, (err, all) => {
            if (err) return ui.serviceError(err);


            all.releases.sort((a, b) => a.preRelease - b.preRelease);
            const rel = { ...all, releases: all.releases.filter(r => !r.preRelease) };

            const currentVerNum = this.verNum(rel.appVersion);


            // The dev build (r.main) goes first: with no number in its tag it would fall below the
            // major-version floor.
            const isCompatible = r => !!r.asset;
            const buildOpts = rel => {
            const devBuild = rel.releases.find(r => r.main && isCompatible(r));
            return (devBuild ? `<option value="${escAttr(devBuild.version.name)}" data-prerelease="true" data-devbuild="true" data-vernum="-1">${escHtml(devBuild.name)}</option>` : '') + rel.releases.map(r => {
                const name = r.name.toLowerCase();
                if (r.main || name === 'main' || name === 'master' || !isCompatible(r)) return '';

                // Only floor: the major. A v2 cannot be installed by OTA from a v3 (different
                // partition table). Older v3 releases stay listed: rolling back is legitimate.
                const targetMajor = this.getMainVersion(r.version.name);
                if (targetMajor < 3) return '';

                // Name and version come from the remote catalog: escaped.
                const installed = r.version.name.replace(/^v/i, '') === rel.appVersion.name;
                return `<option value="${escAttr(r.version.name)}" data-prerelease="${r.preRelease}" data-installed="${installed}" data-vernum="${this.verNum(r.version)}">${escHtml(r.name)}${r.preRelease ? ' - Pre' : ''}</option>`;
            }).join('');
            };
            const optsHtml = buildOpts(rel);
            const modeItem = m => `<div class="dropdown-item pair-mode-item" role="menuitemradio" data-mode="${m}" onclick="this.parentElement.classList.remove('show'); firmware.setGitMode(this, '${m}')"><span class="pair-mode-check"></span><span><b>${tr(m === 'dev' ? 'FIRMWARE_MODE_DEV' : 'FIRMWARE_MODE_PROD')}</b></span></div>`;
            const div = this.taskWindow('divGitInstall', {
                id: 'git', icon: 'svg-cloudDownload', footId: 'gitFoot', skin: 'fw',
                titleKey: 'FIRMWARE_OTA_TITLE', descKey: 'FIRMWARE_OTA_TITLE_DESC',
                stateKey: tr('FIRMWARE_MT_INSTALLED'), stateValue: `v${escHtml(rel.appVersion.name || '')}`,
                sideExtra: `
                <div class="genmod-state">
                <span class="genmod-state-key">${tr('CHANNEL')}</span>
                <span class="gen-seg genmod-seg">
                <label><input type="radio" name="gitMode" value="prod" checked onchange="firmware.setGitMode(this, 'prod')"><span>${tr('FIRMWARE_MODE_PROD')}</span></label>
                <label><input type="radio" name="gitMode" value="dev" onchange="firmware.setGitMode(this, 'dev')"><span>${tr('FIRMWARE_MODE_DEV')}</span></label>
                </span>
                <span class="genmod-state-note">${tr('FIRMWARE_OTA_CHANNEL_NOTE')}</span>
                </div>`,
                sectionKey: 'FIRMWARE_OTA_SECTION', hintKey: 'FIRMWARE_MT_SAVE_BACKUP',
                bodyHtml: `
                <div class="icon-pack-label"><span id="gitCount"></span>
                ${/* Releases page as the initial href, never "#" (resolved against the current
                     page): updateNotes() narrows it to the selected version. */ ''}
                <a id="lnkGithubRelease" href="${GITHUB_RELEASES_URL}" target="_blank" class="link genmod-link">${tr('FIRMWARE_OTA_NOTE_GITHUB')}<svg class="svgInTextSmall"><use href="#svg-linkOut"></use></svg></a></div>
                <select id="selVersion" data-bind="version" hidden>${optsHtml}</select>
                <div class="icon-pack-grid" id="gitVersions"></div>
                <p id="divPrereleaseWarning" class="gen-tile-desc is-warning" style="display:none"><span id="spanUpdateWarning"></span></p>
                <div class="genmod-notes-wrap">
                <div id="notesPreview" class="release-notes-preview genmod-notes">
                <div class="wifiConnectScan">
                <svg class="wait-spinner" viewBox="25 25 50 50"><circle class="wait-spinner-track" cx="50" cy="50" r="20" fill="none" stroke-width="3"/><circle class="wait-spinner-arc" cx="50" cy="50" r="20" fill="none" stroke-width="3" stroke-miterlimit="10"/></svg>
                </div>
                </div>
                <button type="button" class="genmod-notes-open"><svg><use href="#svg-doc"></use></svg>${tr('FIRMWARE_OTA_NOTES_OPEN')}</button>
                </div>
                <p class="gen-tile-desc">${tr('FIRMWARE_MT_CACHE')}</p>`
            });
            div.setAttribute('data-currentvernum', currentVerNum);
            div.setAttribute('data-mode', 'prod');
            div._rel = rel;
            div.querySelector('.genmod-side-title').insertAdjacentHTML('afterend', `<div class="pair-mode-menu overlayHeader-dropdown-container" onclick="event.stopPropagation();">
            <button type="button" class="pair-mode-btn" aria-label="${escAttr(tr('CHANNEL'))}" aria-haspopup="menu" onclick="somfy.toggleTileMenu(this);"><svg><use href="#svg-menuVertical"></use></svg></button>
            <div class="overlayHeader-dropdown-menu" role="menu">${modeItem('prod')}${modeItem('dev')}</div></div>`);
            this.showGitMode(div, 'prod');
            div.querySelector('#gitHint').innerHTML = this.backupRow();
            div.querySelector('#gitFoot').innerHTML = `
            <button id="btnClose" type="button" class="gen-btn" data-genmod-close>${tr('BT_CANCEL_1')}</button>
            <button id="btnUpdate" type="button" class="gen-btn gen-btn-primary" onclick="firmware.confirmInstallGitRelease(get('divGitInstall'))">${tr('BT_UPDATE')}</button>`;

            shOverlay(div);
            const sel = div.querySelector('#selVersion');

            const updateNotes = async () => {
                const nDiv = div.querySelector('#notesPreview'), lnk = div.querySelector('#lnkGithubRelease');
                // Empty picker (no compatible release): show the error, since #notesPreview starts
                // with a spinner that a bare return would leave spinning forever.
                if (!nDiv) return;
                if (!sel || !sel.value) {
                    nDiv.innerHTML = `
                    <div class="divGitNoteError">
                    <div class="gitNoteError">${tr('ERR_GIT_NOTE')}</div>
                    <div class="gitNoteErrorSub">${tr('FIRMWARE_OTA_NOTE_UPDATE')}</div>
                    </div>`;
                    return;
                }

                nDiv.innerHTML = '<div class="wifiConnectScan"><svg class="wait-spinner" viewBox="25 25 50 50"><circle class="wait-spinner-track" cx="50" cy="50" r="20" fill="none" stroke-width="3"/><circle class="wait-spinner-arc" cx="50" cy="50" r="20" fill="none" stroke-width="3" stroke-miterlimit="10"/></svg></div>';

                // Link set before the fetch: if it fails, the link stays right, which is what the
                // FIRMWARE_OTA_NOTE_UPDATE error message tells the user to click.
                if (lnk) lnk.href = `${GITHUB_RELEASES_URL}/tag/${encodeURIComponent(sel.value)}`;

                try {
                    const r = await firmware.getReleaseInfo(sel.value, true);
                    if (r?.info?.body) {
                        nDiv.innerHTML = firmware.parseMarkdown(r.info.body);
                        if (lnk && r.info.html_url) lnk.href = r.info.html_url;
                    } else {
                        throw new Error("No body");
                    }
                } catch (e) {
                    nDiv.innerHTML = `
                    <div class="divGitNoteError">
                    <div class="gitNoteError">${tr('ERR_GIT_NOTE')}</div>
                    <div class="gitNoteErrorSub">${tr('FIRMWARE_OTA_NOTE_UPDATE')}</div>
                    </div>`;
                }
            };
            sel.addEventListener('change', () => { this.gitReleaseSelected(div); updateNotes(); });
            div.querySelector('#gitVersions').addEventListener('click', (e) => {
                const t = e.target.closest('[data-ver]');
                if (!t || sel.value === t.dataset.ver) return;
                sel.value = t.dataset.ver;
                sel.dispatchEvent(new Event('change'));
            });
            // Mobile: the notes open in a panel; elsewhere they have room.
            div.querySelector('.genmod-notes-wrap').addEventListener('click', () => {
                if (!window.matchMedia('(max-width: 767px)').matches) return;
                this.notesModal(sel.value, div.querySelector('#notesPreview').innerHTML);
            });
            this.renderGitTiles(div);
            this.gitReleaseSelected(div);
            updateNotes();

            const applyMode = (mode, list) => {
                div.setAttribute('data-mode', mode);
                div._rel = list;
                this.showGitMode(div, mode);
                sel.innerHTML = buildOpts(list);
                this.renderGitTiles(div);
                this.gitReleaseSelected(div);
                updateNotes();
            };
            div.setGitMode = mode => {
                if (mode !== 'dev') return applyMode('prod', rel);
                if (!all.releases.some(r => r.preRelease && isCompatible(r))) ui.errorMessage(tr('FIRMWARE_DEV_NONE'));
                applyMode('dev', all);
            };
            if (all.appVersion?.suffix) applyMode('dev', all);
        });
    }
    // Versions as tiles; the hidden <select> stays the source of truth for gitReleaseSelected(),
    // confirmInstallGitRelease() and ui.fromElement().
    renderGitTiles(div) {
        const sel = div.querySelector('#selVersion');
        const opts = [...sel.options];
        const stable = opts.filter(o => o.getAttribute('data-prerelease') !== 'true').map(o => Number(o.getAttribute('data-vernum')));
        const latest = stable.length ? Math.max(...stable) : null;
        get('gitCount').textContent = tr('FIRMWARE_OTA_COUNT').replace('%1', opts.length);
        div.querySelector('#gitVersions').innerHTML = opts.map(o => {
            const dev = o.getAttribute('data-devbuild') === 'true', pre = o.getAttribute('data-prerelease') === 'true';
            const vn = Number(o.getAttribute('data-vernum'));
            const m = /^v?(\d+)\.(\d+)/.exec(o.value);
            const inst = o.getAttribute('data-installed') === 'true';
            const badge = inst ? `<span class="lang-catalog-badge active">${tr('INSTALLED')}</span>`
                : vn === latest ? `<span class="lang-catalog-badge">${tr('FIRMWARE_OTA_TAG_LATEST')}</span>` : '';
            return `<div class="icon-pack-tile${inst ? ' is-default' : ''}" data-ver="${escAttr(o.value)}">
            <span class="lang-catalog-code">${dev ? 'dev' : m ? `${m[1]}.${m[2]}` : '?'}</span>
            <div class="icon-pack-name">${escHtml(o.value)}</div>
            <div class="icon-pack-meta">${tr(dev ? 'CHANNEL_DEV' : pre ? 'FIRMWARE_OTA_TAG_PRE' : 'CHANNEL_STABLE')}</div>
            <span class="icon-pack-tag">${badge}</span></div>`;
        }).join('');
    }
    gitReleaseSelected(div) {
        const sel = div.querySelector('#selVersion');
        if (!sel || sel.selectedIndex === -1) return;

        const opt = sel.options[sel.selectedIndex];
        div.querySelectorAll('#gitVersions [data-ver]').forEach(t => t.classList.toggle('selected', t.dataset.ver === sel.value));
        const isPre = opt.getAttribute('data-prerelease') === "true";
        const divPre = div.querySelector('#divPrereleaseWarning');
        const spanWarning = div.querySelector('#spanUpdateWarning');
        const btnUpdate = div.querySelector('#btnUpdate');

        if (btnUpdate) {
            btnUpdate.disabled = false;
            // Compared on the exact name (data-installed): two pre-releases of one version share
            // major/minor/build.
            const isReinstall = opt.getAttribute('data-installed') === 'true';
            btnUpdate.textContent = tr(isReinstall ? 'BT_REINSTALL' : 'BT_UPDATE');
        }

        if (divPre) {
            if (isPre) {
                if (spanWarning) spanWarning.innerHTML = opt.getAttribute('data-devbuild') === 'true' ? tr('FIRMWARE_OTA_RELEASE_DEV') : tr('FIRMWARE_OTA_RELEASE_BETA');
                divPre.style.display = '';
            } else {
                divPre.style.display = 'none';
            }
        }
    }
    // Release notes published with the catalog (notes/<tag>.md): same origin, so no GitHub API
    // rate limit, and the dev build has its own.
    async getReleaseInfo(tag, silent = false) {
        let overlay = null;
        if (!silent) overlay = ui.waitMessage(document.getElementById('divContainer'));
        try {
            const cat = await this.loadCatalog();
            const v = (cat.versions || []).find(x => x.tag === tag);
            if (!v || !v.notes) return { resp: { ok: false }, info: null };
            const resp = await fetch(new URL(v.notes, OTA_CATALOG_URL), { cache: 'no-cache' });
            const info = resp.ok ? { body: await resp.text(), html_url: `${GITHUB_RELEASES_URL}/tag/${encodeURIComponent(tag)}` } : null;
            return { resp, info };
        }
        catch (err) {
            return { resp: { ok: false }, err: err };
        }
        finally {
            if (overlay) overlay.remove();
        }
    }
    formatInlineMarkdown(txt) {
        if (!txt) return '';
        return txt
        .replace(/\*\*(.*?)\*\*/g, '<strong>$1</strong>')
        .replace(/\*(.*?)\*/g, '<i>$1</i>')
        .replace(/`([^`]+)`/g, '<code class="md-code-inline">$1</code>')
        .replace(/\[([^\]]+)\]\(([^)]+)\)/g, '<a href="$2" target="_blank" class="md-link">$1</a>')
        .replace(/(?<!["=>])(https?:\/\/[^\s<]+)/g, '<a href="$1" target="_blank" class="md-link-auto">$1</a>');
    }
    parseMarkdown(bodyText) {
        const self = this;
        const ctx = {
            lines: (bodyText || "").split(/\r?\n/),
            ndx: 0,
            html: '',
            token(txt) {
                const trimmed = txt.trim();
                if (!trimmed) return { type: 'empty' };
                const firstChar = txt.match(/\S/);
                const indent = firstChar ? txt.indexOf(firstChar[0]) : 0;
                if (trimmed.startsWith('#')) return { type: 'head', txt: trimmed, indent };
                if (trimmed.startsWith('* ')) return { type: 'list', txt: trimmed.substring(2), indent };
                return { type: 'text', txt: trimmed, indent };
            },
            renderHead(token) {
                const level = (token.txt.match(/^#+/) || ["#"])[0].length;
                const content = token.txt.replace(/^#+\s*/, '');
                return `<h${level} style="margin: 10px 0 5px 0;">${self.formatInlineMarkdown(content)}</h${level}>`;
            },
            renderList() {
                let listHtml = '<ul class="md-list" style="padding:0; margin:5px 0;">';
                while (this.ndx < this.lines.length) {
                    const t = this.token(this.lines[this.ndx]);
                    if (t.type !== 'list') break;
                    const margin = (t.indent * 8) + 20;
                    listHtml += `<li style="margin-left:${margin}px; text-align:left; list-style-type:disc;">${self.formatInlineMarkdown(t.txt)}</li>`;
                    this.ndx++;
                }
                listHtml += '</ul>';
                return listHtml;
            },
            parse() {
                while (this.ndx < this.lines.length) {
                    const t = this.token(this.lines[this.ndx]);
                    switch (t.type) {
                        case 'head': this.html += this.renderHead(t); this.ndx++; break;
                        case 'list': this.html += this.renderList(); break;
                        case 'empty': this.html += '<div style="height:8px"></div>'; this.ndx++; break;
                        default:
                            const margin = (t.indent * 8) + (t.indent > 0 ? 20 : 0);
                            this.html += `<p style="margin: 2px 0; margin-left:${margin}px; text-align:left; line-height:1.4;">${self.formatInlineMarkdown(t.txt)}</p>`;
                            this.ndx++;
                            break;
                    }
                }
            }
        };
        ctx.parse();
        return ctx.html;
    }
    // Manual firmware upload. The UI is built into the firmware: there is no separate filesystem
    // image to send.
    updateManual() {
        const div = this.createFileUploader('/updateFirmware', {
            titleKey: 'FIRMWARE_MA_UPDATE_TITLE', descKey: 'FIRMWARE_MA_FIRMWARE_DESC', icon: 'svg-upload', skin: 'fw',
            stateKey: tr('FIRMWARE_MT_INSTALLED'), stateValue: get('spanFwVersion').innerText || '?.?.?',
            sectionKey: 'FW_UPDATE_FILE', hintKey: 'FIRMWARE_MA_HINT'
        });
        shOverlay(div);
        // After shOverlay(): measuring needs the block in the document with its final width.
        this.fitFileName(div);
    }
    async uploadFile(service, el, data) {
        let field = el.querySelector('input[type="file"]'),
        filename = field.value,
        file = field.files[0],
        title = tr('MSG_ALERT'),
        err = null,
        customErrMsg = null;

        if (!filename) {
            err = (service === '/restore')
            ? 'ERR_NO_FILE_BACKUP_SELECTED'
            : 'ERR_NO_FILE_FIRMWARE_SELECTED';
        }
        else {
            // Strips the browser's C:\fakepath\ prefix.
            const cleanFileName = filename.split(/(\\|\/)/).pop();

            // v2 files (name containing SomfyController) are refused with a dedicated message.
            if (cleanFileName.includes('SomfyController')) {
                const isOldFS = cleanFileName.includes('littlefs');
                const fileTypeKey = isOldFS ? 'ERR_FIRMWARE_TYPE_LITTLEFS' : 'IS_FIRMWARE';

                customErrMsg = tr('ERR_FIRMWARE_V2_INCOMPATIBLE')
                .replace('%file%', cleanFileName)
                .replace('%type%', tr(fileTypeKey));
            }
            else if (service === '/updateFirmware' && (!cleanFileName.startsWith('ESPSomfyRTS_') || cleanFileName.includes('_filesystem') || !cleanFileName.endsWith('.bin'))) {
                err = 'ERR_INVALID_FILE_FIRMWARE';
            }
            else if (service === '/restore') {
                // 64 KB: a full configuration exceeds 40 KB in NDJSON. The firmware writes in chunks,
                // with no limit of its own.
                if (file.size > 65536) {
                    const msg = tr('ERR_BACKUP_TOO_LARGE').replace('%s', file.size.fmt("#,##0"));
                    ui.errorMessage(title, msg);
                    return;
                }
                if (!cleanFileName.endsWith('.backup')) err = 'ERR_INVALID_FILE_BACKUP';
                else if (!['shades', 'settings', 'network', 'transceiver', 'repeaters', 'listeners', 'mqtt'].some(k => data[k])) err = 'ERR_NO_RESTORE_OPTION';
            }
        }

        if (customErrMsg || err) {
            const message = customErrMsg ? customErrMsg : tr(err);
            ui.errorMessage(title, message);
            return;
        }

        // The checks above only look at the file name; a renamed v2 binary would pass them. The
        // content is checked here to save a useless upload; /updateFirmware has the final word.
        if (service === '/updateFirmware') {
            const text = await this.imageText(file);
            if (text !== null && window.__fwImageMarker && text.indexOf(window.__fwImageMarker) < 0) {
                ui.errorMessage(title, tr('ERR_GIT_PARTITION_BLOCKED'));
                return;
            }
            // Sent to Install mode, this file would overwrite the firmware before being recognised:
            // it goes to the main firmware, which only writes the Install mode partition.
            if (text !== null && /ESPSomfyRTS-INSTALL\/[0-9a-f]{12}/.test(text)) service = '/updateInstall';
        }

        // Confirm before anything starts: past this point the transfer cannot be cancelled
        // ('hard' lock in _startUpload(), no cancel route in the firmware).
        this.confirmUploadFile(service, el, data, file);
    }
    // 'latin1' maps each byte to one code unit, so the markers can be found with a native indexOf()
    // instead of a JS byte scan over more than a megabyte.
    async imageText(file) {
        try {
            return new TextDecoder('latin1').decode(new Uint8Array(await file.arrayBuffer()));
        }
        catch (err) {
            // Unreadable file: do not block on a doubt, the firmware refuses it if needed.
            logger.warn('Firmware image check skipped:', err);
            return null;
        }
    }
    async confirmUploadFile(service, el, data, file) {
        const isRestore = service === '/restore';
        const ok = await ui.confirm({
            icon: isRestore ? 'svg-restore' : 'svg-upload',
            title: tr(isRestore ? 'RESTORE_CONFIRM_TITLE' : 'GIT_RELEASE_CONFIRM_TITLE'),
            desc: `<p>${service === '/updateInstall' ? tr('PROMPT_INSTALL_FILE_MSG') : tr(isRestore ? 'RESTORE_CONFIRM_SUB' : 'GIT_RELEASE_CONFIRM_SUB')}</p>`,
            confirm: tr(isRestore ? 'BT_RESTORE' : 'BT_INSTALL')
        });
        if (ok) this._startUpload(service, el, data, file);
    }
    async _startUpload(service, el, data, file) {
        if (service === '/updateFirmware' && !this.isMobile()) {
            try { await firmware.backup(); }
            catch (e) { return ui.serviceError(el, e); }
        }

        let formData = new FormData();
        formData.append('file', file);
        if (service === '/restore') formData.append('data', JSON.stringify(data));

        ['btnBackupCfg', 'btnUploadFile'].forEach(id => { let b = el.querySelector('#' + id); if (b) b.style.display = 'none'; });
        let field = el.querySelector('input[type="file"]');
        field.disabled = true;
        let steps = el.querySelector('.vertical-steps-container');
        if (steps) steps.style.display = 'none';
        let progWrap = el.querySelector('#divFileUploadProgress'),
        prog = el.querySelector('#progFileUpload'),
        progVal = el.querySelector('#progFileUpload-value'),
        btnCancel = el.querySelector('#btnClose'),
        backupRow = el.querySelector('.backup-row'),
        inProgressNotice = el.querySelector('#divUploadInProgressNotice');
        progWrap.style.display = '';

        // Cancel could not close anything under the 'hard' lock below: hide it, and the backup
        // row, in favour of the do-not-unplug notice.
        if (backupRow) backupRow.style.display = 'none';
        btnCancel.style.display = 'none';
        if (inProgressNotice) inProgressNotice.style.display = '';

        // Closing would not stop the device's processing, only hide the result: 'hard' lock until
        // xhr.onload/onerror.
        setOverlayLock(el, 'hard', {
            titleKey: service === '/restore' ? 'PROMPT_RESTORE_IN_PROGRESS_TITLE' : 'PROMPT_UPDATE_IN_PROGRESS_TITLE',
            msgKey: service === '/restore' ? 'PROMPT_RESTORE_IN_PROGRESS_MSG' : 'PROMPT_UPDATE_IN_PROGRESS_MSG',
        });

        let xhr = new XMLHttpRequest();
        xhr.open('POST', baseUrl ? `${baseUrl}${service}` : service, true);
        // These routes require a configuration key once security is enabled.
        xhr.setRequestHeader('apikey', (typeof security !== 'undefined' ? security.apiKey : '') || '');

        xhr.upload.onprogress = (evt) => {
            let pct = evt.total ? Math.round((evt.loaded / evt.total) * 100) : 0;
            prog.style.setProperty('--progress', `${pct}%`);
            progVal.textContent = `${pct}%`;
        };

        xhr.onload = async () => {
            clearOverlayLock(el);
            // A refusal by the device (invalid file, no room...) arrives here as a 500 with a JSON
            // {status,desc} body, not in onerror, which only covers network failures.
            if (xhr.status !== 200) {
                if (service === '/updateFirmware') this.leaveInstallMode();
                if (inProgressNotice) inProgressNotice.style.display = 'none';
                btnCancel.style.display = '';
                btnCancel.innerText = tr('BT_CLOSE');
                let desc = '';
                try { desc = JSON.parse(xhr.responseText).desc || ''; } catch (e) { /* non-JSON body */ }
                ui.serviceError(el, { htmlError: xhr.status, service: `POST ${service}`, desc: desc || xhr.statusText || httpStatusText[xhr.status || 500] });
                return;
            }
            if (service === '/restore') {
                await somfy.init();
                closeOverlay(get('divUploadFile'));
            }
            else {
                // The device reboots ~500 ms after the 200 (rebootDelay). socket-wait makes this the
                // only message of the disconnection: socket.onclose adds no second one, and
                // socket.onopen removes it or reloads the page (reloadApp).
                general.reloadApp = true;
                closeOverlay(get('divUploadFile'));
                document.querySelectorAll('.socket-wait').forEach(w => w.remove());
                ui.waitMessage(get('divContainer'), 'WAIT_MSG_UPDATE_REBOOTING', {
                    steps: [['WAIT_STEP_INSTALL', 'done'], ['WAIT_STEP_REBOOT', 'cur'], ['WAIT_STEP_RECONNECT', 'todo']],
                    note: 'WAIT_MSG_DONT_UNPLUG'
                }).classList.add('socket-wait');
            }
        };
        xhr.onerror = () => {
            clearOverlayLock(el);
            if (service === '/updateFirmware') this.leaveInstallMode();
            if (inProgressNotice) inProgressNotice.style.display = 'none';
            btnCancel.style.display = '';
            btnCancel.innerText = tr('BT_CLOSE');
            ui.serviceError(el, 'Upload Failed');
        };
        // No xhr.abort(): under the 'hard' lock, requestCloseOverlay() only flashes the overlay, and
        // closes it normally once the lock is lifted.
        btnCancel.onclick = () => requestCloseOverlay(el);
        if (service === '/updateFirmware') {
            const label = progWrap.querySelector('.progress-bar-label');
            label.textContent = tr('WAIT_MSG_INSTALL_MODE');
            try {
                await this.rebootToInstall();
                await this.waitInstallMode();
            }
            catch (e) {
                clearOverlayLock(el);
                if (inProgressNotice) inProgressNotice.style.display = 'none';
                btnCancel.style.display = '';
                btnCancel.innerText = tr('BT_CLOSE');
                ui.errorMessage(e.message);
                return;
            }
            label.textContent = '';
        }
        xhr.send(formData);
    }
}
var firmware = new Firmware();
