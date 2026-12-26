// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
class Wifi {
    initialized = false;
    ethBoardTypes = [];
    ethClockModes = [];
    ethPhyTypes = [];
    // On the access point (or with no valid saved connType) no connection type is preselected.
    _pending = false;

    init() {
        this.ethBoardTypes = [
            { val: 0, label: tr("MANUAL_SETTINGS") },
            { val: 1, label: 'WT32-ETH01 - Wireless Tag', clk: 0, ct: 0, addr: 1, pwr: 16, mdc: 23, mdio: 18 },
            { val: 7, label: 'EST-PoE-32 - Everything Smart', clk: 3, ct: 0, addr: 0, pwr: 12, mdc: 23, mdio: 18 },
            { val: 3, label: 'ESP32-EVB - Olimex', clk: 0, ct: 0, addr: 0, pwr: -1, mdc: 23, mdio: 18 },
            { val: 2, label: 'ESP32-POE - Olimex', clk: 3, ct: 0, addr: 0, pwr: 12, mdc: 23, mdio: 18 },
            { val: 4, label: 'T-Internet POE - LILYGO', clk: 3, ct: 0, addr: 0, pwr: 16, mdc: 23, mdio: 18 },
            { val: 5, label: 'wESP32 v7+ - Silicognition', clk: 0, ct: 2, addr: 0, pwr: -1, mdc: 16, mdio: 17 },
            { val: 6, label: 'wESP32 < v7 - Silicognition', clk: 0, ct: 0, addr: 0, pwr: -1, mdc: 16, mdio: 17 }
        ];
        this.ethClockModes = [
            { val: 0, label: 'GPIO0 IN' },
            { val: 1, label: 'GPIO0 OUT' },
            { val: 2, label: 'GPIO16 OUT' },
            { val: 3, label: 'GPIO17 OUT' }
        ];
        this.ethPhyTypes = [
            { val: 0, label: 'LAN8720' },
            { val: 1, label: 'TLK110' },
            { val: 2, label: 'RTL8201' },
            { val: 3, label: 'DP83848' },
            { val: 4, label: 'DM9051' },
            { val: 5, label: 'KZ8081' }
        ];

        this.procWifiStrength({strength: -100, ssid: '', channel: -1});

        if (this.initialized) return;

        this.loadETHDropdown(get('selETHClkMode'), this.ethClockModes);
        this.loadETHDropdown(get('selETHPhyType'), this.ethPhyTypes);
        this.loadETHDropdown(get('selETHBoardType'), this.ethBoardTypes);

        let addr = [];
        for (let i = 0; i < 32; i++) {
            addr.push({ val: i, label: `PHY ${i}` });
        }
        this.loadETHDropdown(get('selETHAddress'), addr);

        // Five clicks on the hero icon reveal the Ethernet board on BOX-ETH (main.css). Same
        // `show-expert-gpio` class as the radio pins; the Ethernet tab depends on it, hence the re-render.
        initMultiClickToggle('#netHeroHalo', () => {
            document.body.classList.add('show-expert-gpio');
            ui.toast(tr('MSG_ADVANCED_UNLOCKED'));
            this.useEthernetClicked();
        }, 5);

        ui.toElement(get('divNetAdapter'), {
            wifi: { ssid: '', passphrase: '' },
            ethernet: {
                boardType: 1,
                wirelessFallback: false,
                dhcp: true,
                dns1: '',
                dns2: '',
                ip: '',
                gateway: ''
            }
        });
        this.onETHBoardTypeChanged(get('selETHBoardType'));
        this._bindNetPage();
        this.initialized = true;

        const inputPwr = get('inputETHPWRPin');
        if (inputPwr) {
            inputPwr.addEventListener('focus', () => {
                if (inputPwr.value === 'None') {
                    inputPwr.type = 'number';
                    inputPwr.value = -1;
                }
            });
            inputPwr.addEventListener('blur', () => {
                if (inputPwr.value === '-1' || inputPwr.value === '') {
                    inputPwr.type = 'text';
                    inputPwr.value = 'None';
                }
            });
        }
    }
    loadETHDropdown(sel, arr, selected) {
        if (!sel) return;
        while (sel.firstChild) sel.removeChild(sel.firstChild);
        for (let i = 0; i < arr.length; i++) {
            let elem = arr[i];
            sel.options[sel.options.length] = new Option(elem.label, elem.val, elem.val === selected, elem.val === selected);
        }
    }
    onETHBoardTypeChanged(sel) {
        if (!sel) return;
        let type = this.ethBoardTypes.find(elem => parseInt(sel.value, 10) === elem.val);
        if (typeof type !== 'undefined') {
            if (typeof type.ct !== 'undefined') get('selETHPhyType').value = type.ct;
            if (typeof type.clk !== 'undefined') get('selETHClkMode').value = type.clk;
            if (typeof type.addr !== 'undefined') get('selETHAddress').value = type.addr;

            const inputPwr = get('inputETHPWRPin');
            if (inputPwr && typeof type.pwr !== 'undefined') {
                const isNone = (type.pwr === -1);
                if (isNone) {
                    inputPwr.type = 'text';
                    inputPwr.value = 'None';
                } else {
                    inputPwr.type = 'number';
                    inputPwr.value = type.pwr;
                }
                this.togglePowerIcon(isNone);
            }

            if (typeof type.mdc !== 'undefined') get('inputETHMDCPin').value = type.mdc;
            if (typeof type.mdio !== 'undefined') get('inputETHMDIOPin').value = type.mdio;

            get('divETHSettings').style.display = type.val === 0 ? '' : 'none';
        }
        if (this.initialized) {
            this._renderEth();
            this._renderSummary();
        }
    }
    togglePowerIcon(isNone) {
        const btnIcon = document.querySelector('#btnEthPwrShortcut use');
        if (btnIcon) {
            btnIcon.setAttribute('href', isNone ? '#svg-powerOff' : '#svg-power');
        }
    }
    stepGpio(pinKey, direction) {
        const inputEl = get(`inputETH${pinKey}`);

        if (pinKey === 'PWRPin' && inputEl && inputEl.value === 'None' && direction === 1) {
            inputEl.type = 'number';
            inputEl.value = 0;
            inputEl.dispatchEvent(new Event('change', { bubbles: true }));
            this.togglePowerIcon(false);
            return;
        }

        // pinMaps (GPIO count per chip variant) belongs to Somfy (70-somfy.js); do not duplicate it
        // here: a missing table silently falls back to 39 pins for every chip.
        const newValue = stepDeviceGpio(pinKey, direction, 'ETH', 'selETHBoardType', val => val === 0, (typeof somfy !== 'undefined' && somfy.pinMaps) || [{ name: '', maxPins: 39 }]);

        if (newValue === undefined) return;
        if (pinKey === 'PWRPin' && inputEl) {
            const isNone = (parseInt(newValue, 10) === -1 || newValue === '');
            if (isNone) {
                inputEl.type = 'text';
                inputEl.value = 'None';
            } else {
                inputEl.type = 'number';
            }
            this.togglePowerIcon(isNone);
        }
    }
    setPowerToNone() {
        const inputPwr = get('inputETHPWRPin');
        if (!inputPwr) return;
        if (inputPwr.value === 'None') {
            inputPwr.type = 'number';
            inputPwr.value = 0;
            inputPwr.dispatchEvent(new Event('change', { bubbles: true }));
            this.togglePowerIcon(false);
            return;
        }
        inputPwr.type = 'text';
        inputPwr.value = -1;
        inputPwr.dispatchEvent(new Event('change', { bubbles: true }));
        inputPwr.type = 'text';
        inputPwr.value = 'None';
        this.togglePowerIcon(true);
    }
    // =====================================================================
    // NETWORK PAGE (tabs by connection type, summary, save bar)
    // =====================================================================
    _bindNetPage() {
        const page = get('divNetAdapter');
        this._tabs = bindGenTabs({ tabs: 'netTabs', panels: 'netPanels', pager: 'netPager', prev: 'btnNetPrev', next: 'btnNetNext', route: 'divNetAdapter' });
        get('cbNetDhcp').addEventListener('change', () => this._renderIp());
        get('cbNetApProtect').addEventListener('change', () => this._renderAp());
        get('netSummary').addEventListener('click', (e) => {
            const row = e.target.closest('.net-sum-row');
            if (row) this._goTab(parseInt(row.dataset.tab, 10));
        });
        // Deferred one tick: _markDirty (watchDirty) runs after this listener.
        ['input', 'change'].forEach(evt => page.addEventListener(evt, () => setTimeout(() => this.updateDirtyCount(), 0)));
        this._saveBar = new SaveBar(page, { onSave: () => this.savePage(), onRevert: () => this.revertPage() });
        // Empty name = hidden network: focus stays on the SSID field.
        this._near = new WifiNear('netNear', {
            picked: () => (get('fldSsid').value || '').trim(),
            onPick: (name) => {
                const fld = get('fldSsid');
                fld.value = name;
                fld.dispatchEvent(new Event('input', { bubbles: true }));
                (name ? get('fldPassphrase') : fld).focus();
            }
        });
        this._near.render();
    }
    loadNetwork() {
        getJSONSync('/networksettings', (err, settings) => {
            if (err) {
                ui.serviceError(err);
                return;
            }
            this._settings = settings;
            this._applySettings();
            watchDirty(get('divNetAdapter'));
            this.updateDirtyCount();
        });
    }
    // Shows the saved state: on load, after a save and on Cancel.
    _applySettings() {
        const s = this._settings, pnl = get('divNetAdapter');
        const ct = parseInt(s.connType, 10);
        this._pending = !!this.isHotspot || !(ct >= 1 && ct <= 3);
        ui.toElement(pnl, s);
        get('fldHostname').value = s.hostname || '';
        get('cbHardwired').checked = ct >= 2;
        get('cbFallbackWireless').checked = ct === 3;

        const inputPwr = get('inputETHPWRPin');
        if (inputPwr && s.ethernet && s.ethernet.PWRPin !== undefined) {
            const isNone = parseInt(s.ethernet.PWRPin, 10) === -1;
            inputPwr.type = isNone ? 'text' : 'number';
            inputPwr.value = isNone ? 'None' : parseInt(s.ethernet.PWRPin, 10);
            this.togglePowerIcon(isNone);
        }
        this._ipData = s.ip || { dhcp: true, ip: '', subnet: '', gateway: '', dns1: '', dns2: '' };
        // The server never returns secrets, only whether they are set.
        this._hasApPassword = !!(s.wifi && s.wifi.hasApPassword);
        this._hasPassphrase = !!(s.wifi && s.wifi.hasPassphrase);
        resetSecretField(get('fldPassphrase'), this._hasPassphrase);
        get('cbNetApProtect').checked = this._hasApPassword;
        resetSecretField(get('fldAPPassword'), this._hasApPassword);
        get('divETHSettings').style.display = s.ethernet && s.ethernet.boardType === 0 ? '' : 'none';

        this.updateStatusBadge(s);
        this.hiddenSSIDClicked();
        this._renderIp();
        this._renderAp();
        this.useEthernetClicked();
        this._renderHero();
    }
    // Kept apart from updateStatusBadge(), which needs the authenticated /networksettings: the
    // header stays visible behind the PIN, so Security.loadContext() calls this with ctx.netType
    // from the public /loginContext (WebAuth::handleLoginContext).
    // type: "hotspot" | "wifi" | "lan" | "poe".
    applyNetType(type) {
        const isAP = type === 'hotspot';
        const wifiBadge = document.getElementById('wifiBadge');
        if (wifiBadge) {
            wifiBadge.textContent = isAP ? 'AP' : 'WIFI';
            wifiBadge.setAttribute('data-conn', isAP ? 'hotspot' : 'wifi');
            wifiBadge.setAttribute('title', tr(isAP ? 'TOPBAR_TOOLTIP_AP' : 'TOPBAR_TOOLTIP_WIFI'));
        }
        // The active MODE only changes here; the link STATE comes from socket events.
        this._netType = type;
        this.updateMobileNetStatus();
    }
    // Same lan/poe rule as WebAuth::handleLoginContext, so both sources pick the same badge and
    // it does not jump at login.
    updateStatusBadge(settings) {
        let activeType = "wifi";

        if (this.isHotspot) {
            activeType = "hotspot";
        }
        else if (settings && parseInt(settings.connType) >= 2) {
            const boardType = (settings.ethernet && settings.ethernet.boardType !== undefined) ? parseInt(settings.ethernet.boardType) : 0;
            const pwrPin = (settings.ethernet && settings.ethernet.PWRPin !== undefined) ? parseInt(settings.ethernet.PWRPin) : -1;
            if (boardType === 1) {
                activeType = "lan";
            } else if (pwrPin !== -1) {
                activeType = "poe";
            } else {
                activeType = "lan";
            }
        }
        this.applyNetType(activeType);
    }
    // The mode sets the icon, the link state sets the dot colour. socket.onclose forces
    // procWifiStrength()/procEthernet() to "disconnected", so a lost connection turns it red.
    updateMobileNetStatus() {
        if (typeof somfy !== 'undefined') somfy.updateWelcomeSteps();
        const use = get('mobileNetIcon'), dot = get('mobileNetDot'), wrap = get('mobileNetStatus');
        const type = this._netType || (this.isHotspot ? 'hotspot' : 'wifi');
        const s = this._settings || {};
        const live = ((type === 'lan' || type === 'poe') && parseInt(s.connType, 10) === 3 && !this._ethLinkUp && this._wifiLinkUp) ? 'wifi' : type;
        document.querySelectorAll('.opt-badge').forEach(opt => {
            opt.classList.toggle('active', opt.getAttribute('data-conn') === live);
        });
        const ICONS = { hotspot: '#svg-hotspot', wifi: '#svg-wifi', lan: '#svg-ethernet', poe: '#svg-ethernet0' };
        // The device hosts the hotspot itself: there is no remote link to lose.
        const up = (live === 'hotspot') ? true
                 : (live === 'wifi') ? !!this._wifiLinkUp
                 : !!this._ethLinkUp;
        get('sidebarNetIcon')?.setAttribute('href', ICONS[live] || '#svg-wifi');
        get('sidebarNetDot')?.classList.toggle('is-up', up);
        get('sidebarNetDot')?.classList.toggle('is-down', !up);
        document.querySelector('#sidebarNetStatus .sb-foot-lbl').textContent = tr(live === 'lan' || live === 'poe' ? 'CONNEXION_ETHERNET' : live === 'hotspot' ? 'TOPBAR_NET_AP_SHORT' : 'CONNEXION_WIFI');
        this.updateNetBanner(type);
        if (!use || !dot) return;
        use.setAttribute('href', ICONS[live] || '#svg-wifi');

        dot.classList.toggle('is-up', up);
        dot.classList.toggle('is-down', !up);
        if (wrap) {
            const label = (live === 'hotspot') ? 'HOTSPOT' : live.toUpperCase();
            wrap.setAttribute('title', `${label} — ${tr(up ? 'NET_STATUS_UP' : 'NET_STATUS_DOWN')}`);
        }
    }
    // Only what is still reachable but fragile: a lost link already has its own screen.
    // Below -80 dBm relayed radio frames get lost.
    netBannerState(type) {
        const s = this._settings || {}, saved = (s.wifi && s.wifi.ssid) || '';
        if (type === 'hotspot') return saved
            ? { tone: 'warn', icon: 'hotspot', text: tr('NETBANNER_AP').replace('{SSID}', saved), go: true }
            : { tone: 'info', icon: 'hotspot', text: tr('NETBANNER_FIRST'), go: false };
        if (parseInt(s.connType, 10) === 3 && !this._ethLinkUp && this._wifiLinkUp)
            return { tone: 'warn', icon: 'ethernet', text: tr('NETBANNER_FALLBACK'), go: true };
        if (type === 'wifi' && this._wifiLinkUp && this._wifiRssi <= -80)
            return { tone: 'warn', icon: 'wifi', text: tr('NETBANNER_WEAK').replace('{DBM}', this._wifiRssi), go: true };
        return null;
    }
    netLabel(type) {
        if (type === 'hotspot') return tr('CONNEXION_HERO_AP');
        const s = this._settings || {};
        if ((type === 'lan' || type === 'poe') && !(parseInt(s.connType, 10) === 3 && !this._ethLinkUp && this._wifiLinkUp))
            return type === 'poe' ? 'PoE' : tr('CONNEXION_ETHERNET');
        return this._wifiSsid || (s.wifi && s.wifi.ssid) || tr('CONNEXION_WIFI');
    }
    updateNetBanner(type) {
        const st = this.netBannerState(type);
        document.querySelector('.sb-did-name').textContent = window.__currentHostname || 'ESPSomfy-RTS';
        const b = get('netBanner');
        if (!b) return;
        b.hidden = !st;
        this._bannerGo = !!(st && st.go);
        if (!st) return;
        b.dataset.tone = st.tone;
        b.querySelector('.net-banner-icon use').setAttribute('href', '#svg-' + st.icon);
        b.querySelector('.net-banner-text').textContent = st.text;
    }
    _onWifi(type) {
        return this._wifiLinkUp && type !== 'hotspot' && type !== 'poe' && this.netLabel(type) !== tr('CONNEXION_ETHERNET');
    }
    openStatus() {
        const type = this._netType || (this.isHotspot ? 'hotspot' : 'wifi');
        const st = this.netBannerState(type);
        const txt = (sel) => document.querySelector(sel)?.textContent.trim() || '--';
        const kv = (k, v) => `<div class="side-panel-kv"><span>${tr(k)}</span><b>${escHtml(String(v))}</b></div>`;
        const host = window.__currentHostname || 'ESPSomfy RTS';
        const div = document.createElement('div');
        div.className = 'modal-overlay is-panel';
        div.innerHTML = `<div class="message-content">
            ${panelHead({ icon: 'svg-logo', obj: 'reseau', tone: st && st.tone === 'warn' ? 'medium' : '', title: escHtml(host), close: true, center: true,
                desc: escHtml([document.querySelector('.fw-version')?.textContent.trim(), tr('NET_STATUS_UP')].filter(Boolean).join(' · ')) })}
            <div class="side-panel-body">
            ${st ? `<p class="dstat-alert" data-tone="${st.tone}">${escHtml(st.text)}</p>` : ''}
            <div class="side-panel-sec"><h3>${tr('SUBTAB_CONNECTION')}</h3>
                ${kv('TAB_NETWORK', this.netLabel(type))}
                ${this._onWifi(type) ? kv('M_SIGNAL', `${this._wifiRssi} ${tr('UNIT_DBM')}`) : ''}
                ${kv('RADIO_ADDRESS', location.hostname)}
            </div>
            <div class="side-panel-sec">
                ${kv('TOPBAR_UPTIME', txt('.uptime-display'))}
                ${kv('FW_DIAG_RESET', txt('.info-reset'))}
                ${kv('FIRMWARE_MT_INSTALLED', txt('.fw-version'))}
            </div>
            <a class="dstat-help" onclick="openPageHelp();"><svg><use href="#svg-navHelp"></use></svg>${tr('HELP_THIS_PAGE')}<svg><use href="#svg-linkOut"></use></svg></a>
            </div>
        </div>`;
        shOverlay(div);
    }
    onBannerClick() {
        if (this._bannerGo) confirmDiscardChanges(() => activateGrpid('divNetAdapter'));
    }
    // mode: 1 Wi-Fi, 2 Ethernet, 3 Ethernet + Wi-Fi fallback (= connType).
    pickConnType(mode) {
        this._pending = false;
        get('cbHardwired').checked = mode >= 2;
        get('cbFallbackWireless').checked = mode === 3;
        this.useEthernetClicked();
        this.updateDirtyCount();
    }
    _mode() {
        if (this._pending) return 0;
        return get('cbHardwired').checked ? (get('cbFallbackWireless').checked ? 3 : 2) : 1;
    }
    _savedMode() {
        const ct = parseInt(this._settings && this._settings.connType, 10);
        return ct >= 1 && ct <= 3 ? ct : 0;
    }
    // On a BOX the Ethernet board is fixed: without the advanced mode the tab has nothing to show.
    _ethEditable() {
        const profile = (get('divContainer') && get('divContainer').getAttribute('data-hardwareprofile')) || '';
        return !profile.startsWith('BOX') || document.body.classList.contains('show-expert-gpio');
    }
    // Also called by the first-connection wizard after it sets the real checkboxes.
    useEthernetClicked() {
        const m = this._mode(), usesWifi = m === 1 || m === 3, usesEth = m >= 2 && this._ethEditable();
        const active = this.isHotspot ? 0 : this._savedMode();
        get('netTypeList').querySelectorAll('.net-type-btn').forEach(b => {
            const v = parseInt(b.dataset.mode, 10);
            b.classList.toggle('selected', v === m);
            b.setAttribute('aria-pressed', v === m ? 'true' : 'false');
            b.classList.toggle('is-active', v === active);
        });
        get('netApNote').hidden = !this.isHotspot;
        const wifiKey = m === 3 ? 'CONNEXION_WIFI_FALLBACK' : 'CONNEXION_WIFI';
        get('divNetAdapter').querySelectorAll('.net-wifi-tab, .net-wifi-title').forEach(el => {
            el.setAttribute('tr', wifiKey);
            el.textContent = tr(wifiKey);
        });
        [[1, usesEth], [2, usesWifi]].forEach(([i, on]) => {
            get('netTabs').querySelector(`[data-tab="${i}"]`).hidden = !on;
            get('netPanels').querySelector(`:scope > [data-tab="${i}"]`).classList.toggle('net-off', !on);
        });
        if (this._tabs) {
            const cur = get('netTabs').querySelector(`[data-tab="${this._tabs.current()}"]`);
            if (!cur || cur.hidden) this._tabs.show(0);
            else this._tabs.update();
        }
        this._renderEth();
        this._renderSummary();
    }
    _renderEth() {
        const board = parseInt(get('selETHBoardType').value, 10) || 0;
        const det = get('netEthDetail'), btn = get('btnNetEthDetail');
        get('netEthManualTile').hidden = board !== 0;
        get('netEthPresetTile').hidden = board === 0;
        if (board === 0) det.hidden = true;
        btn.querySelector('span').textContent = tr(det.hidden ? 'CONNEXION_SHOW_DETAIL' : 'CONNEXION_HIDE_DETAIL');
        if (!det.hidden) det.innerHTML = this._ethDetailHtml();
        genGridSpan(get('netPanels').querySelector(':scope > [data-tab="1"]'));
    }
    toggleEthDetail() {
        const det = get('netEthDetail');
        det.hidden = !det.hidden;
        this._renderEth();
    }
    // Board and chip labels come from fixed lists: no free input, so no escaping.
    _ethDetailHtml() {
        const text = (id) => { const s = get(id); return s.options[s.selectedIndex] ? s.options[s.selectedIndex].text : '--'; };
        const pwr = get('inputETHPWRPin').value;
        const row = (key, value) => `<div class="ed-ro"><span>${tr(key)}</span><b>${value}</b></div>`;
        return row('ETH_SETTINGS_PHY_TYPE', text('selETHPhyType'))
            + row('ETH_SETTINGS_PHY_ADDRESS', text('selETHAddress'))
            + row('ETH_SETTINGS_CLOCK_MODE', text('selETHClkMode'))
            + row('ETH_SETTINGS_POWER_PIN', pwr === 'None' || pwr === '-1' ? tr('ETH_SETTINGS_NONE') : escHtml(pwr))
            + row('ETH_SETTINGS_MDC_PIN', escHtml(get('inputETHMDCPin').value))
            + row('ETH_SETTINGS_MDIO_PIN', escHtml(get('inputETHMDIOPin').value));
    }
    hiddenSSIDClicked() {
        const cbHidden = get('cbHiddenSSID');
        const cbRoaming = get('cbRoaming');
        const divRoaming = get('divRoaming');

        if (!cbHidden || !cbRoaming) return;

        const isHiddenActive = cbHidden.checked;

        if (isHiddenActive) {
            cbRoaming.checked = false;
        }
        cbRoaming.disabled = isHiddenActive;

        if (divRoaming) {
            if (isHiddenActive) {
                divRoaming.classList.add('is-disabled');
            } else {
                divRoaming.classList.remove('is-disabled');
            }
        }
    }

    _renderIp() {
        const dhcp = get('cbNetDhcp').checked;
        get('netStaticIp').hidden = dhcp;
        get('netIpTip').hidden = !dhcp;
        this._renderSummary();
    }
    _renderAp() {
        const on = get('cbNetApProtect').checked;
        get('netApPwdField').hidden = !on;
        get('netApWarning').textContent = tr(on ? 'AP_MODAL_WARNING' : 'AP_MODAL_OPEN_WARNING');
        this._renderSummary();
    }
    _renderSummary() {
        const box = get('netSummary');
        if (!box || !this._settings) return;
        const m = this._mode(), rows = [];
        const add = (key, value, tab, missing = false) => rows.push({ key, value, tab, missing });
        const host = get('fldHostname').value.trim();
        add('GENERAL_HOSTNAME', host || tr('CONNEXION_TO_FILL'), 3, !host);
        if (m === 1 || m === 3) {
            const ssid = get('fldSsid').value.trim();
            add(m === 3 ? 'CONNEXION_WIFI_FALLBACK' : 'CONNEXION_TITLE_WIFI', ssid || tr('CONNEXION_TO_FILL'), 2, !ssid);
            add('CONNEXION_ROAMING', tr(get('cbRoaming').checked ? 'BT_YES' : 'BT_NO'), 2);
        }
        if (m >= 2) {
            const sel = get('selETHBoardType');
            add('CONNEXION_ETH_BOARD', sel.options[sel.selectedIndex] ? sel.options[sel.selectedIndex].text : '--', 1);
        }
        const dhcp = get('cbNetDhcp').checked;
        add('CONNEXION_CURRENT_IP', dhcp ? tr('CONNEXION_IP_AUTO') : `${tr('CONNEXION_IP_STATIC')} · ${get('fldIPAddress').value.trim()}`, 3);
        const protect = get('cbNetApProtect').checked;
        add('AP_FALLBACK_TITLE', tr(protect ? 'AP_PROTECTED' : 'IS_OPEN'), 3,
            protect && !this._hasApPassword && secretValue(get('fldAPPassword')).length < 8);
        // SSID and addresses come from free input: textContent, never innerHTML.
        box.replaceChildren(...rows.map(r => {
            const b = document.createElement('button');
            b.type = 'button';
            b.className = 'net-sum-row' + (r.missing ? ' is-missing' : '');
            b.dataset.tab = r.tab;
            b.innerHTML = '<span></span><b></b><svg><use href="#svg-arrowRight"></use></svg>';
            b.children[0].textContent = tr(r.key);
            b.children[1].textContent = r.value;
            return b;
        }));
    }
    _goTab(i) {
        const tab = get('netTabs').querySelector(`[data-tab="${i}"]`);
        if (!tab || tab.hidden) return;
        const reduce = window.matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth';
        this._tabs.show(i);
        window.scrollTo({ top: 0, behavior: reduce });
    }
    // Each group is saved through its own route.
    _netFields() {
        const s = this._settings || {}, w = s.wifi || {}, e = s.ethernet || {}, ip = s.ip || {};
        const yesNo = (v) => tr(v ? 'BT_YES' : 'BT_NO');
        const modeKeys = { 1: 'CONNEXION_WIFI', 2: 'CONNEXION_ETHERNET', 3: 'CONNEXION_ETH_FALLBACK' };
        const selText = (id) => (v) => { const o = Array.from(get(id).options).find(x => x.value === String(v)); return o ? o.text : v; };
        const pin = (v) => (v === 'None' || v === '' || v === undefined || v === null) ? '-1' : String(v);
        const field = (group, label, el, saved, now, show = (v) => v, secret = false) => ({ group, label, el, saved, now, show, secret });
        const savedMode = this._savedMode();
        const board = get('selETHBoardType').value;
        const dhcp = get('cbNetDhcp').checked;
        const list = [
            field('host', 'GENERAL_HOSTNAME', get('fldHostname'), s.hostname || '', get('fldHostname').value.trim()),
            field('conn', 'CONNEXION_TYPE', get('cbHardwired'), savedMode, this._pending ? savedMode : this._mode(), (v) => modeKeys[v] ? tr(modeKeys[v]) : ''),
            field('conn', 'CONNEXION_WIFI_SSID', get('fldSsid'), w.ssid || '', get('fldSsid').value),
            field('conn', 'SECURITY_PASSWORD', get('fldPassphrase'), '', secretValue(get('fldPassphrase')), undefined, true),
            field('conn', 'CONNEXION_HIDDEN_SSID', get('cbHiddenSSID'), !!w.hidden, get('cbHiddenSSID').checked, yesNo),
            field('conn', 'CONNEXION_ROAMING', get('cbRoaming'), !!w.roaming, get('cbRoaming').checked, yesNo),
            field('conn', 'SETTINGS_BOARD_TYPE', get('selETHBoardType'), String(e.boardType ?? 0), board, selText('selETHBoardType'))
        ];
        // A known board fixes chip and pins itself: only the board counts then.
        if (board === '0') list.push(
            field('conn', 'ETH_SETTINGS_PHY_TYPE', get('selETHPhyType'), String(e.phyType ?? 0), get('selETHPhyType').value, selText('selETHPhyType')),
            field('conn', 'ETH_SETTINGS_PHY_ADDRESS', get('selETHAddress'), String(e.phyAddress ?? 0), get('selETHAddress').value, selText('selETHAddress')),
            field('conn', 'ETH_SETTINGS_CLOCK_MODE', get('selETHClkMode'), String(e.CLKMode ?? 0), get('selETHClkMode').value, selText('selETHClkMode')),
            field('conn', 'ETH_SETTINGS_POWER_PIN', get('inputETHPWRPin'), pin(e.PWRPin), pin(get('inputETHPWRPin').value)),
            field('conn', 'ETH_SETTINGS_MDC_PIN', get('inputETHMDCPin'), String(e.MDCPin ?? ''), get('inputETHMDCPin').value),
            field('conn', 'ETH_SETTINGS_MDIO_PIN', get('inputETHMDIOPin'), String(e.MDIOPin ?? ''), get('inputETHMDIOPin').value));
        list.push(field('ip', 'CONNEXION_ADDRESSING', get('cbNetDhcp'), ip.dhcp !== false, dhcp, (v) => tr(v ? 'CONNEXION_IP_AUTO' : 'CONNEXION_IP_STATIC')));
        if (!dhcp) [['DHCP_OVERLAY_STATIC_IP', 'fldIPAddress', 'ip'], ['DHCP_OVERLAY_SUBNET_MASK', 'fldSubnetMask', 'subnet'],
            ['DHCP_OVERLAY_GATEWAY', 'fldGateway', 'gateway'], ['DHCP_OVERLAY_DNS1', 'fldDNS1', 'dns1'], ['DHCP_OVERLAY_DNS2', 'fldDNS2', 'dns2']]
            .forEach(([label, id, k]) => list.push(field('ip', label, get(id), ip[k] || '', get(id).value.trim())));
        const protect = get('cbNetApProtect').checked;
        list.push(field('ap', 'CONNEXION_AP_PASSWORD', get('cbNetApProtect'), this._hasApPassword, protect, yesNo));
        if (protect) list.push(field('ap', 'SECURITY_PASSWORD', get('fldAPPassword'), '', secretValue(get('fldAPPassword')), undefined, true));
        return list.filter(f => String(f.saved) !== String(f.now));
    }
    // Hidden page: nothing to count, and the first-connection wizard writes into these fields.
    updateDirtyCount() {
        if (!this._saveBar || !this._settings || !get('divNetAdapter').offsetParent) return;
        get('divNetAdapter').querySelectorAll('.is-dirty').forEach(el => el.classList.remove('is-dirty'));
        const diffs = this._netFields();
        diffs.forEach(f => f.el.classList.add('is-dirty'));
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this._saveBar.update(diffs.map(f => ({ label: tr(f.label), from: f.show(f.saved), to: f.show(f.now), secret: f.secret })));
        this._renderSummary();
    }
    revertPage() {
        if (!this._settings) return;
        this._applySettings();
        this.updateDirtyCount();
    }
    // Hostname, AP password and IP apply without a reboot; the connection goes last since it may
    // cut the session.
    savePage() {
        const diffs = this._netFields(), has = (g) => diffs.some(f => f.group === g);
        const m = this._mode();
        if ((m === 1 || m === 3) && !get('fldSsid').value.trim()) return ui.fieldError('fldSsid', tr('ERR_WIFI_SSID_INVALID'));
        const protect = get('cbNetApProtect').checked, apPwd = secretValue(get('fldAPPassword'));
        if (has('ap') && protect) {
            // 63 is the WPA2 limit, not the firmware buffer size.
            if ((apPwd.length === 0 && !this._hasApPassword) || (apPwd.length > 0 && apPwd.length < 8))
                return ui.fieldError('fldAPPassword', tr('ERR_AP_PASSWORD_INVALID_DESC'));
            if (apPwd.length > 63) return ui.fieldError('fldAPPassword', tr('ERR_AP_PASSWORD_MAX_LENGTH_63'));
        }
        // Firmware keeps 31 chars (char hostname[32]) and silently truncates the rest.
        const host = get('fldHostname').value.trim();
        if (has('host')) {
            const why = !host ? 'ERR_INVALID_HOSTNAME' : !/^[a-zA-Z0-9-]+$/.test(host) ? 'ERR_HOSTNAME_CHARS' : host.length > 31 ? 'ERR_HOSTNAME_LENGTH' : '';
            if (why) return ui.fieldError('fldHostname', tr(why));
        }
        const ip = { dhcp: get('cbNetDhcp').checked };
        ['ip', 'subnet', 'gateway', 'dns1', 'dns2'].forEach((k, i) => { ip[k] = get(['fldIPAddress', 'fldSubnetMask', 'fldGateway', 'fldDNS1', 'fldDNS2'][i]).value.trim(); });
        if (has('ip') && !this._validateIp(ip)) return;

        const put = (url, body) => new Promise((resolve, reject) => putJSONSync(url, body, (err) => err ? reject(err) : resolve()));
        let chain = Promise.resolve();
        if (has('host')) chain = chain
            .then(() => put('/setNetwork', { hostname: host }))
            .then(() => this._hostnameSaved(host));
        if (has('ap')) chain = chain
            // An empty field means "unchanged" to the firmware: apPasswordClear opens the AP.
            .then(() => put('/setNetwork', { wifi: protect ? { apPassword: apPwd } : { apPasswordClear: true } }))
            .then(() => {
                this._hasApPassword = protect && (apPwd.length > 0 || this._hasApPassword);
                this._settings.wifi = Object.assign({}, this._settings.wifi, { hasApPassword: this._hasApPassword });
                resetSecretField(get('fldAPPassword'), this._hasApPassword);
            });
        if (has('ip')) chain = chain
            .then(() => put('/setIP', ip))
            .then(() => { this._settings.ip = ip; this._ipData = ip; });
        chain.then(() => {
            if (has('conn')) { this.saveNetwork(); return; }
            ui.toast(tr('MSG_SAVE_SUCCESS'));
            this.updateDirtyCount();
            this._renderHero();
        }).catch(err => ui.serviceError(err));
    }
    _validateIp(obj) {
        if (obj.dhcp) return true;
        const valid = (a) => /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/.test(a);
        const checks = [
            ['ip', 'ERR_STATIC_IP_REQUIRED', 'ERR_STATIC_IP_INVALID'],
            ['subnet', 'ERR_NETMASK_REQUIRED', 'ERR_NETMASK_INVALID'],
            ['gateway', 'ERR_GATEWAY_REQUIRED', 'ERR_GATEWAY_INVALID']
        ];
        const fld = { ip: 'fldIPAddress', subnet: 'fldSubnetMask', gateway: 'fldGateway' };
        for (const [k, required, invalid] of checks) {
            if (!obj[k] || obj[k] === '0.0.0.0') { ui.fieldError(fld[k], tr(required)); return false; }
            if (!valid(obj[k])) { ui.fieldError(fld[k], tr(invalid)); return false; }
        }
        if (obj.dns1 && !valid(obj.dns1)) { ui.fieldError('fldDNS1', tr('ERR_DNS1_INVALID')); return false; }
        if (obj.dns2 && !valid(obj.dns2)) { ui.fieldError('fldDNS2', tr('ERR_DNS2_INVALID')); return false; }
        return true;
    }
    // Hero shows what the device does now, not what is configured.
    _renderHero() {
        const hero = get('netHero');
        if (!hero) return;
        const ap = !!this.isHotspot, eth = !ap && !!this._ethLinkUp;
        const kind = ap ? 'ap' : eth ? 'eth' : 'wifi';
        const s = this._settings || {};
        hero.dataset.net = kind;
        get('netHeroWave').style.display = kind === 'wifi' ? '' : 'none';
        get('netHeroIconSvg').style.display = kind === 'wifi' ? 'none' : '';
        get('netHeroIcon').setAttribute('href', ap ? '#svg-hotspot' : '#svg-ethernet');
        get('netHeroState').textContent = tr({ ap: 'CONNEXION_HERO_AP', eth: 'CONNEXION_HERO_ETH', wifi: 'CONNEXION_HERO_WIFI' }[kind]);
        get('netHeroName').textContent = ap ? (window.__currentHostname || 'ESPSomfy RTS')
            : eth ? tr('CONNEXION_ETHERNET') : (this._wifiSsid || (s.wifi && s.wifi.ssid) || '--');
        let qKey = '', qCls = '';
        if (eth) { qKey = 'CONNEXION_LINK_UP'; qCls = 'is-good'; }
        else if (!ap && !this._wifiLinkUp) { qKey = 'NET_STATUS_DOWN'; qCls = 'is-bad'; }
        else if (!ap) {
            const lvl = this.calcWaveStrength(this._wifiRssi);
            qKey = lvl >= 2 ? 'CONNEXION_SIGNAL_GOOD' : lvl === 1 ? 'CONNEXION_SIGNAL_MEDIUM' : 'CONNEXION_SIGNAL_BAD';
            qCls = lvl >= 2 ? 'is-good' : lvl === 1 ? 'is-medium' : 'is-bad';
        }
        const lvl = this._wifiLinkUp ? this.calcWaveStrength(this._wifiRssi) : -1;
        get('netHeroWave').querySelectorAll('use').forEach((u, i) => u.classList.toggle('on', i <= lvl));
        const tone = ap ? 'is-medium' : qCls;
        get('netHeroWave').setAttribute('class', 'net-hero-wave ' + tone);
        get('netHeroIconSvg').setAttribute('class', tone);
        const q = get('netHeroQuality');
        q.hidden = !qKey;
        q.className = 'hero-sub net-hero-quality ' + qCls;
        q.textContent = qKey ? tr(qKey) : '';
        // With DHCP, NetManager copies the obtained address into the settings: ip.ip is the real one.
        const host = window.location.hostname;
        const known = this._ipData && this._ipData.ip && this._ipData.ip !== '0.0.0.0' ? this._ipData.ip : '';
        const ipNow = known || (/^\d+\.\d+\.\d+\.\d+$/.test(host) ? host : '--');
        get('spanCurrentIP').textContent = ap ? '192.168.4.1' : ipNow;
        get('netHeroAddr').textContent = tr(this._ipData && this._ipData.dhcp === false ? 'CONNEXION_IP_STATIC' : 'CONNEXION_IP_AUTO');
        get('netHeroSignalRow').hidden = kind !== 'wifi' || !this._wifiLinkUp;
        get('netHeroSignal').textContent = `${this._wifiChannel} · ${this._wifiRssi} ${tr('UNIT_DBM')}`;
        get('netHeroSpeedRow').hidden = !eth;
        get('netHeroSpeed').textContent = isNaN(this._ethSpeed) ? '--' : `${this._ethSpeed} Mbit/s${this._ethDuplex ? ' · full duplex' : ''}`;
        get('netHeroSum').textContent = [get('spanCurrentIP').textContent, get('netHeroAddr').textContent, eth ? '' : `${tr('CHANNEL')} ${this._wifiChannel}`,
            kind === 'wifi' && this._wifiLinkUp ? `${this._wifiRssi} ${tr('UNIT_DBM')}` : ''].filter(Boolean).join(' · ');
    }
    // One entry per name, keeping the strongest signal; sorted strongest first.
    groupAPs(aps) {
        let nets = [];
        if (aps && aps.accessPoints) {
            for (let i = 0; i < aps.accessPoints.length; i++) {
                let ap = aps.accessPoints[i];
                let p = nets.find(elem => elem.name === ap.name);
                if (p) {
                    p.channel = p.strength > ap.strength ? p.channel : ap.channel;
                    p.macAddress = p.strength > ap.strength ? p.macAddress : ap.macAddress;
                    p.strength = Math.max(p.strength, ap.strength);
                } else {
                    nets.push(ap);
                }
            }
        }
        nets.sort((a, b) => b.strength - a.strength);
        return nets;
    }
    // Final save step for both connection modes. Without pendingObj it calls saveNetwork() again
    // (which re-reads the fields); with it, it sends the object saveNetwork() already built, which
    // avoids reopening this panel in a loop.
    networkConfirmationOverlay(hostname, pendingObj) {
        if (get('divNetworkConfirmationOverlay')) return;
        const host = hostname || 'espsomfyrts';
        const ext = `<svg><use href="#svg-linkOut"></use></svg>`;
        // The "leave the ESPSomfyRTS Wi-Fi" steps only apply when the page is served by the AP.
        const steps = this.isHotspot ? `<div class="side-panel-sec"><h3>${tr('SAVEWIFI_STEP')}</h3><ol class="side-panel-steps">
            <li><i>1</i><span>${tr('SAVEWIFI_STEP_0')}</span></li><li><i>2</i><span>${tr('SAVEWIFI_STEP_1')}</span></li><li><i>3</i><span>${tr('SAVEWIFI_STEP_2')}</span></li></ol></div>` : '';
        const div = document.createElement('div');
        div.id = 'divNetworkConfirmationOverlay';
        div.className = 'side-panel-overlay is-full';
        div.innerHTML = `
        <aside class="side-panel" role="dialog" aria-modal="true" aria-labelledby="netPanelTitle">
        ${panelHead({ icon: 'svg-save', obj: 'reseau', id: 'netPanelTitle', title: tr('SAVEWIFI_TITLE'), desc: tr('NETSAVE_KICKER') })}
        <div class="side-panel-body" data-part="form">
        <div class="genmod-note is-info"><svg><use href="#svg-info"></use></svg><div><span>${tr('SAVEWIFI_INTRO')}</span></div></div>
        <div class="side-panel-sec"><h3>${tr('NETSAVE_NAME')}</h3>
        <div class="gen-field"><label class="gen-field-label" for="txtConfirmHostname">${tr('GENERAL_HOSTNAME')}</label>
        <div class="gen-input-box"><input id="txtConfirmHostname" class="gen-input" type="text" maxlength="31" value="${escAttr(host)}"></div>
        <p class="gen-tile-desc">${tr('NETSAVE_HOST_HINT')}</p></div></div>
        <div class="side-panel-sec"><h3>${tr('SAVEWIFI_ACCES_AFTER')}</h3>
        <a class="side-panel-link" id="lnkConfirmHostLocal" target="_blank"><span></span>${ext}</a>
        <a class="side-panel-link" id="lnkConfirmHostPlain" target="_blank"><span></span>${ext}</a>
        <p class="gen-tile-desc">${tr('SAVEWIFI_AFTER_DESC_2')}</p></div>
        ${steps}
        </div>
        <div class="side-panel-body" data-part="busy" hidden>
        <div class="side-panel-wait"><span class="side-panel-spin" aria-hidden="true"></span><b>${tr('NETSAVE_BUSY_TITLE')}</b><span>${tr('WAIT_MSG_NET_SWITCH')}</span></div>
        <div class="side-panel-sec"><h3>${tr('NETSAVE_NEW_ADDR')}</h3><a class="side-panel-link" id="lnkConfirmHostBusy" target="_blank"><span></span>${ext}</a></div>
        </div>
        <div class="side-panel-foot">
        <span class="genmod-foot-hint">${tr('NETSAVE_HINT')}</span>
        <div class="genmod-foot-btns">
        <button id="btnConfirmNetCancel" type="button" class="gen-btn" data-close>${tr('BT_CANCEL_1')}</button>
        <button id="btnConfirmNetSave" type="button" class="gen-btn gen-btn-primary"><svg><use href="#svg-save"></use></svg><span>${tr('BT_SAVE')}</span></button>
        </div></div>
        </aside>`;
        const q = (s) => div.querySelector(s);
        const close = () => {
            if (div.dataset.closing || div.dataset.busy) return;
            div.dataset.closing = 'true';
            document.removeEventListener('keydown', onKey);
            div.classList.remove('open');
            setTimeout(() => div.remove(), 250);
        };
        const onKey = (e) => { if (e.key === 'Escape') close(); };
        document.addEventListener('keydown', onKey);
        div.onclick = (e) => { if (e.target === div || e.target.closest('[data-close]')) close(); };

        // Always lowercase: mDNS is case-insensitive and "Salon.local" would suggest case matters.
        // textContent/href properties, never innerHTML: the value comes from free input.
        const hostFld = q('#txtConfirmHostname');
        const syncHostLinks = () => {
            const h = ((hostFld.value || '').trim() || 'espsomfyrts').toLowerCase();
            [['#lnkConfirmHostLocal', `http://${h}.local`], ['#lnkConfirmHostPlain', `http://${h}`], ['#lnkConfirmHostBusy', `http://${h}.local`]]
                .forEach(([sel, url]) => { const a = q(sel); a.href = url; a.firstElementChild.textContent = url; });
        };
        hostFld.oninput = syncHostLinks;
        syncHostLinks();
        const busy = (on) => {
            if (on) div.dataset.busy = 'true'; else delete div.dataset.busy;
            q('[data-part="form"]').hidden = on;
            q('[data-part="busy"]').hidden = !on;
            q('.side-panel-foot .genmod-foot-hint').hidden = on;
            div.querySelectorAll('[data-close]').forEach(b => { b.disabled = on; });
            const save = q('#btnConfirmNetSave');
            save.disabled = on;
            save.innerHTML = on ? `<span class="side-panel-btn-spin" aria-hidden="true"></span><span>${tr('WAIT_MSG_SAVING')}</span>`
                : `<svg><use href="#svg-save"></use></svg><span>${tr('BT_SAVE')}</span>`;
        };

        q('#btnConfirmNetSave').onclick = () => {
            // Blocking here: last chance to fix the hostname before the device changes network.
            const hostVal = (hostFld.value || '').trim();
            const why = !hostVal ? 'ERR_INVALID_HOSTNAME' : !/^[a-zA-Z0-9-]+$/.test(hostVal) ? 'ERR_HOSTNAME_CHARS' : hostVal.length > 31 ? 'ERR_HOSTNAME_LENGTH' : '';
            if (why) return ui.fieldError(hostFld, tr(why));
            // The panel stays open: the device saves then changes network, so the page will lose
            // the connection. A send failure makes it editable again.
            busy(true);
            const onFail = () => busy(false);
            // The device reboots: socket.onopen removes the panel once it is back.
            const onSent = () => {
                ui.toast(tr('MSG_SAVE_SUCCESS'));
                div.classList.add('socket-wait');
                expectReboot();
            };
            // Same /setNetwork call: the firmware saves the hostname before scheduling any reboot.
            const hostname = hostVal !== (window.__currentHostname || '') ? hostVal : undefined;
            if (pendingObj) {
                if (hostname) pendingObj.hostname = hostname;
                this.sendNetworkSettings(pendingObj, { onSent, onFail });
            }
            else this.saveNetwork({ hostname, onFail });
        };
        get('divContainer').appendChild(div);
        void div.offsetWidth;
        div.classList.add('open');
    }
    calcWaveStrength(sig) {
        let wave = 0;
        if (sig > -90) wave = 0;
        if (sig > -80) wave = 1;
        if (sig > -70) wave = 2;
        if (sig > -60) wave = 3;
        return wave;
    }
    // opts: { hostname, onSent, onFail }. With onSent (first-connection wizard) the confirmation
    // panel is not opened: the hostname was already entered there.
    saveNetwork(opts = null) {
        let pnl = get('divNetAdapter'), obj = ui.fromElement(pnl);

        if (!obj.ethernet) obj.ethernet = {};

        // During onboarding #divETHSettings is moved out of #divNetAdapter
        // (Onboarding._hostEthSettings()), so ui.fromElement() above misses its data-bind: read it
        // separately and merge, or manually entered pins would be lost.
        const ethPnl = get('divETHSettings');
        if (ethPnl && !pnl.contains(ethPnl)) {
            const extra = ui.fromElement(ethPnl);
            if (extra && extra.ethernet) obj.ethernet = Object.assign({}, obj.ethernet, extra.ethernet);
        }

        const cbHardwired = get('cbHardwired');
        if (cbHardwired) {
            obj.ethernet.hardwired = cbHardwired.checked;
        }
        // Dummy mask = unchanged: the firmware keeps the passphrase on an empty string.
        if (obj.wifi) obj.wifi.passphrase = secretValue(get('fldPassphrase'));
        delete obj.ip;
        if (opts && opts.hostname) obj.hostname = opts.hostname;

        const eth = obj.ethernet;

        if (isNaN(eth.PWRPin) || eth.PWRPin === 'None' || eth.PWRPin === '') {
            eth.PWRPin = -1;
        }

        obj.connType = eth.hardwired ? (eth.wirelessFallback ? 3 : 2) : 1;

        // Ethernet: pin summary first (ethernetConfirmationOverlay), then the final panel shared
        // with Wi-Fi. BOX-ETH skips the summary: its wiring is fixed.
        if (obj.connType >= 2) {
            const container = get('divContainer');
            const isBOXEth = container && container.getAttribute('data-hardwareprofile') === 'BOX-ETH';
            if (opts && opts.onSent) {
                if (isBOXEth) this.sendNetworkSettings(obj, opts);
                else this.ethernetConfirmationOverlay(obj, () => this.sendNetworkSettings(obj, opts), opts.onFail);
            }
            else if (isBOXEth) this.networkConfirmationOverlay(this._currentHostname(), obj);
            else this.ethernetConfirmationOverlay(obj);
            return;
        }
        // Changing type reboots the device, often to another IP: the panel gives the address.
        if (!opts && this._settings && obj.connType !== parseInt(this._settings.connType, 10)) {
            this.networkConfirmationOverlay(this._currentHostname(), obj);
            return;
        }
        this.sendNetworkSettings(obj, opts);
    }
    _hostnameSaved(host) {
        if (this._settings) this._settings.hostname = host;
        window.__currentHostname = host;
        general.onHostnameSaved(host);
    }
    _currentHostname() {
        return window.__currentHostname || (window.settings && window.settings.hostname) || 'espsomfyrts';
    }
    // Without onConfirm, "Continue" chains to networkConfirmationOverlay; any other exit calls onCancel.
    ethernetConfirmationOverlay(obj, onConfirm = null, onCancel = null) {
        if (get('divEthernetConfirmationOverlay')) return;
        const div = document.createElement('div');
        div.id = 'divEthernetConfirmationOverlay';
        div.className = 'side-panel-overlay is-full';
        div.innerHTML = `
        <aside class="side-panel is-danger" role="alertdialog" aria-modal="true" aria-labelledby="ethPanelTitle">
        ${panelHead({ icon: 'svg-ethernet', tone: 'bad', id: 'ethPanelTitle', title: tr('ETH_SETTINGS_TITLE'), desc: tr('ETH_CONFIRM_KICKER') })}
        <div class="side-panel-body">
        <div class="genmod-note is-danger"><svg><use href="#svg-warning"></use></svg><div><b>${tr('PIN_SAFETY_TITLE')}</b><span>${tr('PIN_SAFETY_DESC')}</span></div></div>
        ${this._ethSummaryHtml(obj.ethernet)}
        <p class="side-panel-q">${tr('ETH_CONFIRM_QUESTION')}</p>
        </div>
        <div class="side-panel-foot">
        <span class="genmod-foot-hint">${onConfirm ? '' : tr('ETH_CONFIRM_HINT')}</span>
        <div class="genmod-foot-btns">
        <button id="btnEthConfirmCancel" type="button" class="gen-btn" data-close>${tr('BT_CANCEL_1')}</button>
        <button id="btnEthConfirmNext" type="button" class="gen-btn gen-btn-danger">${tr(onConfirm ? 'BT_SAVE' : 'BT_CONTINUE')}</button>
        </div></div>
        </aside>`;
        const close = (confirmed) => {
            if (div.dataset.closing) return;
            div.dataset.closing = 'true';
            document.removeEventListener('keydown', onKey);
            div.classList.remove('open');
            setTimeout(() => {
                div.remove();
                if (confirmed) {
                    if (onConfirm) onConfirm();
                    else this.networkConfirmationOverlay(this._currentHostname(), obj);
                } else if (onCancel) onCancel();
            }, 250);
        };
        const onKey = (e) => { if (e.key === 'Escape') close(false); };
        document.addEventListener('keydown', onKey);
        div.onclick = (e) => { if (e.target === div || e.target.closest('[data-close]')) close(false); };
        div.querySelector('#btnEthConfirmNext').onclick = () => close(true);
        get('divContainer').appendChild(div);
        void div.offsetWidth;
        div.classList.add('open');
    }
    _ethSummaryHtml(eth) {
        const board = this.ethBoardTypes.find(e => eth.boardType === e.val);
        const phy = this.ethPhyTypes.find(e => eth.phyType === e.val);
        const clk = this.ethClockModes.find(e => eth.CLKMode === e.val);
        const gpio = (v) => (v === undefined || v === -1) ? tr('ETH_SETTINGS_NONE') : 'GPIO' + v;
        const line = (labelKey, value) => `<div class="side-panel-kv"><span>${tr(labelKey)}</span><b>${escHtml(String(value))}</b></div>`;
        return `
        <div class="side-panel-sec"><h3>${tr('ETH_CONFIRM_BOARD')}</h3>
        ${line('SETTINGS_BOARD_TYPE', board ? board.label : tr('MANUAL_SETTINGS'))}
        ${line('ETH_SETTINGS_PHY_TYPE', phy ? phy.label : '---')}
        ${line('ETH_SETTINGS_PHY_ADDRESS', eth.phyAddress ?? 0)}
        ${line('ETH_SETTINGS_CLOCK_MODE', clk ? clk.label : '---')}</div>
        <div class="side-panel-sec"><h3>${tr('ETH_CONFIRM_PINS')}</h3>
        ${line('ETH_SETTINGS_POWER_PIN', gpio(eth.PWRPin))}
        ${line('ETH_SETTINGS_MDC_PIN', gpio(eth.MDCPin ?? 0))}
        ${line('ETH_SETTINGS_MDIO_PIN', gpio(eth.MDIOPin ?? 0))}</div>`;
    }
    sendNetworkSettings(obj, opts = null) {
        // Saving the network is what actually ends the first-boot wizard: onboarding.skip() is
        // never called on this path, so anything due at the end of the wizard must happen here too.
        const isOnboarding = isApMode && !window.__onboardingDone;
        const doSend = () => {
            putJSONSync('/setNetwork', obj, (err, response) => {
                if (err) {
                    ui.serviceError(err);
                    if (opts && opts.onFail) opts.onFail();
                    return;
                }
                if (obj.hostname) this._hostnameSaved(obj.hostname);
                if (opts && opts.onSent) opts.onSent();
                else ui.toast(tr('MSG_SAVE_SUCCESS'));
                logger.debug("Network settings updated:", response);
                clearDirty();
                this._rebaseline(obj);
            });
        };
        // In AP mode the network save drops the hotspot, so the onboarding flag is persisted
        // BEFORE (awaited, to keep the order of the two requests): once reconnected the device
        // opens the normal dashboard instead of a wizard that can no longer be reached.
        const go = () => {
            if (!isOnboarding) return doSend();
            // No retry: the network save cannot wait several seconds. Send anyway on failure;
            // losing the flag only means the wizard shows again.
            onboarding.markDone()
            .then(doSend)
            .catch(err => {
                logger.error('Failed to auto-complete onboarding before network save:', err);
                doSend();
            });
        };
        go();
    }

    // No server reload: the device may reboot within a second.
    _rebaseline(obj) {
        if (!this._settings) return;
        const s = this._settings, w = obj.wifi || {};
        s.connType = obj.connType;
        s.wifi = Object.assign({}, s.wifi, { ssid: w.ssid, hidden: w.hidden, roaming: w.roaming, hasPassphrase: this._hasPassphrase || !!w.passphrase });
        s.ethernet = Object.assign({}, s.ethernet, obj.ethernet);
        this._applySettings();
        this.updateDirtyCount();
    }
    procWifiStrength(strength) {
        if (!strength) return;
        const ssid = strength.ssid || strength.name;
        this._wifiSsid = ssid || '';
        this._wifiRssi = parseInt(strength.strength);
        this._wifiChannel = parseInt(strength.channel);
        // -100 dBm is what socket.onclose injects to mean "no link".
        this._wifiLinkUp = !isNaN(this._wifiRssi) && this._wifiRssi < 0 && this._wifiRssi > -100;
        this.updateMobileNetStatus();
        this._renderHero();
    }
    procEthernet(ethernet) {
        logger.debug('Ethernet status:', ethernet);
        this._ethLinkUp = !!ethernet.connected;
        this._ethSpeed = parseInt(ethernet.speed);
        this._ethDuplex = !!ethernet.fullduplex;
        this.updateMobileNetStatus();
        this._renderHero();
    }
}
var wifi = new Wifi();

// Nearby networks, shared by the first-connection wizard and the Wi-Fi tab.
// nets: undefined = not scanned yet, null = scanning, [] = nothing found.
// /scanaps blocks the device (~3 s, HTTP frozen) and drops the station when the AP is open:
// never start it automatically from the Network page.
class WifiNear {
    constructor(boxId, { picked, onPick }) {
        this.boxId = boxId;
        this.picked = picked;
        this.onPick = onPick;
        this.nets = undefined;
    }
    // In AP mode the device answers with the list made before its AP opened; fresh asks for a new scan.
    scan(fresh) {
        if (this.nets === null) return;
        this.nets = null;
        this.render();
        this._load(fresh ? '/scanaps?fresh=1' : '/scanaps', isApMode ? 10 : 0);
    }
    // The scan may have dropped this client from the AP: the device keeps the list, ask again.
    _load(url, tries) {
        getJSON(url, (err, aps) => {
            if (err) logger.error('Wi-Fi scan failed:', err);
            if (err && tries > 0) { setTimeout(() => this._load('/scanaps', tries - 1), 3000); return; }
            this.nets = err ? [] : wifi.groupAPs(aps);
            this.render();
        });
    }
    render() {
        const box = get(this.boxId);
        if (!box) return;
        box.onclick = (e) => {
            const b = e.target.closest('button');
            if (!b) return;
            if (b.dataset.act === 'scan') this.scan(true);
            else if (b.dataset.act === 'hidden') this.onPick('');
            else if (b.dataset.i) this.onPick(this.nets[parseInt(b.dataset.i, 10)].name);
            this.render();
        };
        const links = `<div class="wifi-near-links">
            <button type="button" class="wiz-link" data-act="hidden">${tr('WIFI_HIDDEN_NET')}</button>
            <button type="button" class="wiz-link" data-act="scan">${tr('BT_RESCAN')}</button></div>${isApMode ? `<p class="gen-tile-desc">${tr('WIFI_RESCAN_AP_NOTE')}</p>` : ''}`;
        if (this.nets === undefined) {
            box.innerHTML = `<p class="gen-tile-desc">${tr('CONNEXION_NEAR_IDLE')}</p>
            <button type="button" class="gen-btn gen-btn-primary" data-act="scan"><svg><use href="#svg-search"></use></svg><span>${tr('CONNEXION_FIND_WIFI')}</span></button>`;
        } else if (this.nets === null) {
            box.innerHTML = `<p class="wifi-near-wait"><span class="wiz-spin"></span>${tr('WAIT_MSG_SCANNING')}</p>`;
        } else if (!this.nets.length) {
            box.innerHTML = `<p class="gen-tile-desc">${tr('ERR_NO_WIFI_FOUND')}</p>${links}`;
        } else {
            const cur = this.picked();
            box.innerHTML = `<div class="wifi-near-list">${this.nets.map((ap, i) => {
                const lvl = wifi.calcWaveStrength(ap.strength), on = ap.name === cur;
                const q = tr(lvl >= 2 ? 'CONNEXION_SIGNAL_GOOD' : lvl === 1 ? 'CONNEXION_SIGNAL_MEDIUM' : 'CONNEXION_SIGNAL_BAD');
                return `<button type="button" class="wifi-near-net${on ? ' on' : ''}" aria-pressed="${on}" data-i="${i}">
                <span class="wifi-near-bars lvl-${lvl}" aria-hidden="true"><i></i><i></i><i></i><i></i></span>
                <span class="wifi-near-text"><b>${escHtml(ap.name)}</b><small>${q}</small></span></button>`;
            }).join('')}</div>${links}`;
        }
    }
}
