// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// sessionStorage, not localStorage: the key survives this tab's reloads (language installs and
// firmware updates end with location.reload()) but not closing the tab. No new exposure: the key
// already travels in clear in the `apikey` header and is deterministic, HMAC(secret, PIN + IP),
// see Web::createAPIToken.
const SECURITY_SESSION_KEY = 'espsomfy.apiKey';

// Usage gauge of System > Device > System status, in KB.
function fwMeter(bar, pctId, txtId, total, used) {
    if (!total) return;
    const pct = Math.round((used / total) * 100);
    const el = get(txtId);
    if (el) el.innerHTML = `<span class="status-detail">${total - used}</span> ${tr('UNIT_KO')} ${tr('FW_FREE_SUFFIX')}<span class="hide550"> ${tr('FW_ON')} <span class="status-detail">${total}</span></span>`;
    const pctEl = get(pctId);
    if (pctEl) pctEl.textContent = `${pct} %`;
    const b = get(bar);
    b?.style.setProperty('--progress', `${pct}%`);
    b?.classList.toggle('is-full', pct >= 90);
}

class Security {
    type = 0;
    authenticated = false;
    apiKey = '';
    permissions = 0;
    // sessionStorage throws SecurityError when storage is disabled by the browser or a policy: it
    // must never block login, the session then just lives in memory until the next reload.
    _restoreSessionKey() {
        try {
            const k = window.sessionStorage.getItem(SECURITY_SESSION_KEY);
            if (k) this.apiKey = k;
        } catch (err) { logger.debug('sessionStorage unavailable, session will not survive reloads'); }
    }
    _persistSessionKey() {
        try {
            if (this.apiKey) window.sessionStorage.setItem(SECURITY_SESSION_KEY, this.apiKey);
            else window.sessionStorage.removeItem(SECURITY_SESSION_KEY);
        } catch (err) { /* storage unavailable, see _restoreSessionKey */ }
    }
    _clearSessionKey() {
        try { window.sessionStorage.removeItem(SECURITY_SESSION_KEY); } catch (err) { /* same */ }
    }
    async init() {
        // The language checks skip themselves while login is required: retry them once logged in.
        get('divContainer').addEventListener('afterlogin', () => {
            checkActiveLangAvailability(window.__activeLangCode);
        });

        const userFld = get('divUnauthenticated').querySelector('#fldLoginUsername');
        const pwdFld = get('divUnauthenticated').querySelector('#fldLoginPassword');
        if (userFld) {
            userFld.addEventListener('keydown', (evt) => {
                if (evt.key !== 'Enter') return;
                evt.preventDefault();
                if (pwdFld && pwdFld.value.length === 0) pwdFld.focus();
                else security.login();
            });
        }
        if (pwdFld) {
            pwdFld.addEventListener('keydown', (evt) => {
                if (evt.key !== 'Enter') return;
                evt.preventDefault();
                security.login();
            });
        }

        // Before loadContext(): getJSONSync() sets the `apikey` header from security.apiKey at call
        // time, so a later restore would get "authenticated: false" from /loginContext.
        this._restoreSessionKey();
        await this.loadContext();
        if (this.type === 0 || (this.permissions & 0x01) === 0x01 || this.authenticated) { // No login required, only the config is protected, or session restored.
            this._ensureSockets();
            get('divUnauthenticated').style.display = 'none';
            showAuthenticatedShellOrWizard();
            get('divContainer').setAttribute('data-auth', true);
        }
    }
    _ensureSockets() {
        if (typeof socket === 'undefined' || !socket) (async () => { await initSockets(); })();
    }
    applyUptime(ctx) {
        if (ctx.uptime !== undefined) {
            deviceUptimeSeconds = ctx.uptime;
            displayUptime(deviceUptimeSeconds, 'uptime-display');
            displayUptimeShort(deviceUptimeSeconds);
            firmware.renderArLast(ctx.arLast);
        }
        if (ctx.resetReason) document.querySelectorAll('.info-reset').forEach(el => { el.textContent = trOr(`FW_RESET_${ctx.resetReason}`, tr('FW_RESET_UNKNOWN')); });
        if (ctx.netUptime !== undefined) {
            netUptimeSeconds = ctx.netUptime;
            displayUptime(netUptimeSeconds, 'net-display');
        }
        // ctx.netMode is the interface actually up ("ap"|"eth"|"wifi"), not the configured one,
        // so the label stays right during a temporary AP fallback.
        updateNetUptimeLabel(ctx.netMode);
    }
    async loadContext() {
        const pnl = get('divUnauthenticated');
        if (!pnl) return;

        const qs = (s) => pnl.querySelector(s);
        const btn = qs('#loginButtons'), pwd = qs('#divLoginPassword'), pin = qs('#divLoginPin');
        pnl.style.display = btn.style.display = pwd.style.display = pin.style.display = 'none';

        return new Promise(res => {
            loadLang(() => {
                getJSONSync('/loginContext', (err, ctx) => {
                    if (err) return ui.serviceError(err), res();

                    this.applyUptime(ctx);
                    // Header network badge: /networksettings is protected, but the header shows
                    // behind the login screen too, and ctx.netType is public.
                    if (ctx.netType && typeof wifi !== 'undefined') wifi.applyNetType(ctx.netType);

                    // Before login with full security, /loginContext omits uptime: the timer would
                    // count from undefined (NaN). The re-read after login (Security.login) starts it.
                    if (uptimeInterval) { clearInterval(uptimeInterval); uptimeInterval = null; }
                    if (ctx.uptime !== undefined) uptimeInterval = setInterval(() => {
                        deviceUptimeSeconds++;
                        displayUptime(deviceUptimeSeconds, 'uptime-display');
                        displayUptimeShort(deviceUptimeSeconds);

                        if (netUptimeSeconds > 0) {
                            netUptimeSeconds++;
                            displayUptime(netUptimeSeconds, 'net-display');
                        }
                    }, 1000);

                    if (ctx.cpuFreq) get('info-cpu').textContent = `${ctx.cores > 1 ? 'Dual' : 'Single'}-Core @ ${ctx.cpuFreq} ${tr('UNIT_MHZ')}`;
                    if (ctx.flashSize) {
                        get('info-flash').innerHTML = `<span>${tr('FW_TOTAL')}: </span><span class="status-detail">${ctx.flashSize}</span> ${tr('UNIT_MO')} (<span class="hide550">${tr('FW_SPEED')}: </span><span class="status-detail">${ctx.flashSpeed}</span> ${tr('UNIT_MHZ')})`;
                    }
                    fwMeter('fwFsBar', 'spanFsPct', 'info-fs-status', ctx.fsTotal, ctx.fsUsed);
                    fwMeter('fwAppBar', 'spanAppPct', 'info-app-status', ctx.appTotal, ctx.appUsed);
                    if (ctx.mac) document.querySelectorAll('.spanMacAddress').forEach(el => el.textContent = ctx.mac);

                    this.type = ctx.type;
                    this.permissions = ctx.permissions;
                    // The firmware's verdict on the key sent with this request: a stale key (PIN
                    // changed elsewhere, client IP changed, NVS secret regenerated) is rejected here.
                    // Stays false when type === 0 on purpose: callers test
                    // `security.type === 0 || security.authenticated`.
                    this.authenticated = (ctx.type !== 0) && !!ctx.authenticated;
                    // Drop a refused key, or every reload would start again with it and loop on 401.
                    if (ctx.type !== 0 && !this.authenticated) {
                        this.apiKey = '';
                        this._clearSessionKey();
                    }

                    const cont = get('divContainer');
                    if (cont) cont.setAttribute('data-securitytype', ctx.type);
                    if (ctx.type !== 0 && !this.authenticated) {
                        btn.style.display = '';
                        const targetDiv = ctx.type === 1 ? pin : pwd;

                        targetDiv.style.display = '';
                        this.focusLoginField();

                        const typeFld = qs('#fldLoginType');
                        if (typeFld) typeFld.value = ctx.type;
                        pnl.dataset.mode = ctx.type === 1 ? 'pin' : 'pwd';
                        pnl.style.display = 'flex';

                        // "Cancel" when a public dashboard exists to go back to (config-only security),
                        // "Clear" otherwise. No hostname or address here: this screen protects the
                        // device, it does not describe it.
                        const configOnly = (ctx.permissions & 0x01) === 0x01;
                        const setTr = (el, key) => { el.setAttribute('tr', key); if (typeof translator !== 'undefined') translator.translate(el); };
                        pnl.querySelectorAll('.login-cancel').forEach(b => setTr(b, configOnly ? 'BT_CANCEL_1' : 'BT_CLEAR'));
                        qs('#btnLoginBack').hidden = !configOnly;
                        setTr(qs('#loginTitle'), ctx.type === 1 ? 'SECURITY_PIN_CODE' : 'CREDENTIALS');
                        setTr(qs('#loginScope'), configOnly ? 'LOGIN_SCOPE_CONFIG' : 'LOGIN_SCOPE_ALL');
                    }
                    // For the retry on 'afterlogin' when login was required.
                    window.__activeLangCode = ctx.language;
                    // Exact firmware tag (e.g. "v3.0.1"): pins the language files fetched through
                    // the browser to this firmware rather than to the current main branch.
                    window.__fwVersionTag = ctx.version;
                    // Compared to a backup's meta.serverId: "this device" or another one.
                    window.__serverId = ctx.serverId;
                    // Factory language of this build (fr on BOX, en otherwise), which
                    // renderLangCatalog protects from deletion.
                    window.__defaultLangCode = ctx.defaultLang;
                    // Pending language (AP mode, /setPendingLang), empty if none. Persisted by the
                    // firmware, so right after a reload or from another device.
                    window.__pendingLangCode = ctx.pendingLang || '';
                    checkPendingLangApplied(ctx.language, window.__pendingLangCode);
                    checkActiveLangAvailability(ctx.language);
                    // Hostname prefilled in the wizard's closing network confirmation
                    // (Wifi.networkConfirmationOverlay()).
                    window.__onboardingDone = !!ctx.onboardingDone;
                    window.__currentHostname = ctx.hostname || '';
                    // Needed by the wizard's network panel before /modulesettings is loaded.
                    window.__hardwareProfile = ctx.hardwareProfile || '';
                    // WebSocket client limit (SOCK_MAX_CLIENTS), for the socket error message in 20-shell.js.
                    window.__maxClients = ctx.maxClients || 0;
                    // Marker expected in a firmware image (FW_IMAGE_MARKER): Firmware.uploadFile
                    // refuses an incompatible binary before uploading it.
                    window.__fwImageMarker = ctx.fwImageMarker || '';
                    // -1 = no LED wired. The LED feedback options of the equipment and group
                    // windows use it, and they often open before /modulesettings is loaded.
                    window.__ledPin = typeof ctx.ledPin === 'number' ? ctx.ledPin : -1;
                    res();
                });
            });
        });
    }
    authUser() {
        get('divAuthenticated').style.display = 'none';
        return this.loadContext().then(() => {
            // The session was still valid: no login screen, but divAuthenticated was hidden above,
            // which leaves a blank page (activateGrpid's deep-route guard calls this just in case).
            if (this.type !== 0 && this.authenticated) {
                get('divUnauthenticated').style.display = 'none';
                showAuthenticatedShellOrWizard();
                get('divContainer').setAttribute('data-auth', true);
            }
        });
    }
    focusLoginField() {
        const pnl = get('divUnauthenticated');
        if (!pnl) return;
        const fld = this.type === 1
            ? pnl.querySelector('.pin-digit[data-bind="login.pin.d0"]')
            : pnl.querySelector('#fldLoginUsername');
        if (fld) setTimeout(() => fld.focus(), 100);
    }
    cancelLogin() {
        const configOnly = (this.permissions & 0x01) === 0x01;
        if (this.type === 0 || configOnly) {
            let evt = new CustomEvent('afterlogin', { detail: { authenticated: this.authenticated } });
            showAuthenticatedShellOrWizard();
            get('divUnauthenticated').style.display = 'none';
            get('divContainer').dispatchEvent(evt);
        } else {
            // Full security: no public page to go back to, just clear the form.
            this.resetLoginForm();
        }
    }
    // On-screen keypad: fills the four .pin-digit inputs that login() reads.
    padKey(evt) {
        const k = evt.target.closest('button')?.dataset.k;
        if (!k) return;
        if (k === 'c') return this.cancelLogin();
        const digits = this._pinDigits();
        const n = digits.filter(d => d.value).length;
        if (k === 'b') { if (n) digits[n - 1].value = ''; }
        else if (n < 4) digits[n].value = k;
        this._syncPinDots();
        if (k !== 'b' && n === 3) this.login();
    }
    _pinDigits() { return [...get('divLoginPin').querySelectorAll('.pin-digit')]; }
    _syncPinDots() {
        const n = this._pinDigits().filter(d => d.value).length;
        get('divLoginPin').querySelectorAll('.login-dots i').forEach((d, i) => d.classList.toggle('on', i < n));
    }
    // Clear the digits, or the keypad would stay full after a refusal and accept no more input.
    _rejectPin() {
        if (this.type !== 1) return;
        this.resetLoginForm();
        document.querySelectorAll('#fldPinEntry, #divLoginPin .login-dots').forEach(el => {
            el.classList.add('is-invalid');
            setTimeout(() => el.classList.remove('is-invalid'), 400);
        });
    }
    // Called by every HTTP helper on 401: the session key is no longer valid (security changed
    // elsewhere, reboot, client IP changed; see Web::createAPIToken). The flag stops a burst of
    // parallel calls (socket reload) from prompting several times.
    handleUnauthorized() {
        if (this._reauthPending) return;
        this._reauthPending = true;
        this.authenticated = false;
        this.apiKey = '';
        this._clearSessionKey();
        setTimeout(() => { this._reauthPending = false; }, 2000);
        logger.warn('Session no longer authorized, prompting for login again');
        this.authUser();
    }
    resetLoginForm() {
        const pnl = get('divUnauthenticated');
        if (!pnl) return;
        const msg = pnl.querySelector('#spanLoginMessage');
        if (msg) msg.innerHTML = '';
        pnl.querySelectorAll('.pin-digit').forEach(inp => inp.value = '');
        this._syncPinDots();
        const userFld = pnl.querySelector('#fldLoginUsername');
        if (userFld) userFld.value = '';
        const pwdFld = pnl.querySelector('#fldLoginPassword');
        if (pwdFld) pwdFld.value = '';
        this.focusLoginField();
    }
    login(event) {
        if (event && typeof event.preventDefault === 'function') {
            event.preventDefault();
        }

        let pnl = get('divUnauthenticated');
        let btn = pnl.querySelector('#btnLogin');
        if (btn && btn.disabled) return; // Brute-force lockout active.

        let msg = pnl.querySelector('#spanLoginMessage');
        msg.innerHTML = '';
        let sec = ui.fromElement(pnl).login;
        let pin = '';
        switch (sec.type) {
            case 1:
                for (let i = 0; i < 4; i++) {
                    pin += sec.pin[`d${i}`];
                }
                if (pin.length !== 4) return;
                break;
            case 2:
                break;
        }
        sec.pin = pin;
        putJSONSync('/login', sec, (err, log) => {
            if (err) {
                if (err.htmlError === 429 && err.retryAfter) this.startLoginLockout(err.retryAfter);
                else ui.serviceError(err);
            }
            else {
                if (log.success) {
                    // apiKey before _ensureSockets(): initSockets() (20-shell.js) puts the key in
                    // the WebSocket URL at call time, and the server refuses an empty one.
                    this.apiKey = log.apiKey;
                    this.authenticated = true;
                    this._persistSessionKey();
                    this._ensureSockets();

                    get('divUnauthenticated').style.display = 'none';
                    showAuthenticatedShellOrWizard();
                    get('divContainer').setAttribute('data-auth', true);
                    // Re-read /loginContext with the key: anonymous callers do not get the device
                    // info (MAC, hostname, version, uptime, ledPin, fwImageMarker...). afterlogin is
                    // fired only after, so its listeners find the full context.
                    this.loadContext().then(() => {
                        let evt = new CustomEvent('afterlogin', { detail: { authenticated: true } });
                        get('divContainer').dispatchEvent(evt);
                    });
                }
                else {
                    let text = tr(log.msg);
                    if (log.maxAttempts) text += ` (${tr('LOGIN_ATTEMPT_LABEL')} ${log.attempt}/${log.maxAttempts})`;
                    this._rejectPin();
                    msg.innerHTML = text;
                }
            }
        });
    }
    startLoginLockout(seconds) {
        const pnl = get('divUnauthenticated');
        const msg = pnl.querySelector('#spanLoginMessage');
        const btn = pnl.querySelector('#btnLogin');
        if (this._lockoutInterval) clearInterval(this._lockoutInterval);

        let remaining = Math.max(1, parseInt(seconds, 10) || 0);
        const keys = pnl.querySelector('.login-keys');
        if (btn) { btn.disabled = true; btn.classList.add('disabled'); }
        keys?.classList.add('is-locked');
        msg.classList.add('is-lock');
        this._rejectPin();

        const render = () => {
            const m = Math.floor(remaining / 60);
            const s = remaining % 60;
            const time = m > 0 ? `${m}:${String(s).padStart(2, '0')}` : `${s}s`;
            msg.innerHTML = `${tr('ERR_LOGIN_LOCKED')} ${time}`;
        };
        render();

        this._lockoutInterval = setInterval(() => {
            remaining--;
            if (remaining <= 0) {
                clearInterval(this._lockoutInterval);
                this._lockoutInterval = null;
                if (btn) { btn.disabled = false; btn.classList.remove('disabled'); }
                keys?.classList.remove('is-locked');
                msg.classList.remove('is-lock');
                msg.innerHTML = '';
            } else {
                render();
            }
        }, 1000);
    }
    toggleFieldPassword(fieldId, el) {
        const fld = get(fieldId);
        const ico = el.querySelector('use');

        if (fld.type === 'password') {
            fld.type = 'text';
            if(ico) ico.setAttribute('href', '#svg-eyeOn');
        } else {
            fld.type = 'password';
            if(ico) ico.setAttribute('href', '#svg-eyeOff');
        }
    }
}
var security = new Security();
