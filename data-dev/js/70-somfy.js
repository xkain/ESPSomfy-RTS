// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
class Somfy {
    // =========================================================================
    // SECTION: CORE / RADIO / TRANSCEIVER / RF DIAGNOSTICS
    // =========================================================================
    initialized = false;
    // Set once the first /controller response is handled (loadSomfy()). Until then
    // checkEmptyState() leaves the display alone, so the empty state does not flash
    // on page load before the data arrives.
    dataLoaded = false;
    frames = [];
    frameLimit = 300;
    frameCount = 0;
    frameBaseSeq = 0;
    frameFilter = '';
    frameValidOnly = false;
    frameLogPaused = false;
    frameLogStale = false;
    frameLogBound = false;
    frameLogVisible = false;
    frameStamps = [];
    frameRateTimer = null;
    _scanRunning = false;
    _scanStopping = false;
    // CC1101 output powers in dBm. #slidTxPower carries the INDEX into this table (0-10),
    // not the value, so an intermediate dBm (3 for instance) cannot be represented.
    txPowerLevels = [-30, -20, -15, -10, -6, 0, 5, 7, 10, 11, 12];
    // indic: simplified pictogram (svg-indic* symbols, index.html) for the compact icon badge of
    // the equipment list cards. Left/center/right variants of a family share one indicator.
    shadeTypes = [
        { type: 0, name: 'Roller Shade', indic: 'svg-indicRoller', lift: true, sun: true, fcmd: true, fpos: true },
        { type: 1, name: 'Blind', indic: 'svg-indicblind', lift: true, tilt: true, sun: true, fcmd: true, fpos: true },
        { type: 2, name: 'Drapery (left)', indic: 'svg-indicDrapery', lift: true, sun: true, fcmd: true, fpos: true },
        { type: 3, name: 'Awning', indic: 'svg-indicAwning', lift: true, sun: true, fcmd: true, fpos: true },
        { type: 4, name: 'Shutter', indic: 'svg-indicShutter', lift: true, sun: true, fcmd: true, fpos: true },
        { type: 5, name: 'Garage (1-button)', indic: 'svg-indicGarage', lift: true, fpos: true },
        { type: 6, name: 'Garage (3-button)', indic: 'svg-indicGarage', lift: true, fcmd: true, fpos: true },
        { type: 7, name: 'Drapery (right)', indic: 'svg-indicDrapery', lift: true, sun: true, fcmd: true, fpos: true },
        { type: 8, name: 'Drapery (center)', indic: 'svg-indicDrapery', lift: true, sun: true, fcmd: true, fpos: true },
        { type: 9, name: 'Switch (1-button)', indic: 'svg-indicSwitch1', fpos: true },
        { type: 10, name: 'Switch (2-button)', indic: 'svg-indicSwitch2', fcmd: true, fpos: true },
        { type: 11, name: 'Gate (left)', indic: 'svg-indicGate', lift: true, fcmd: true, fpos: true },
        { type: 12, name: 'Gate (center)', indic: 'svg-indicGate', lift: true, fcmd: true, fpos: true },
        { type: 13, name: 'Gate (right)', indic: 'svg-indicGate', lift: true, fcmd: true, fpos: true },
        { type: 14, name: 'Gate (1-button left)', indic: 'svg-indicGate', lift: true, fcmd: true, fpos: true },
        { type: 15, name: 'Gate (1-button center)', indic: 'svg-indicGate', lift: true, fcmd: true, fpos: true },
        { type: 16, name: 'Gate (1-button right)', indic: 'svg-indicGate', lift: true, fcmd: true, fpos: true },
    ];
    // Types with no stored My position: 1-button garage/gate (SomfyShade::isToggle() in the
    // firmware) and dry contacts. Used to hide the MY button of schedules.
    noMyShadeTypes = [5, 9, 10, 14, 15, 16];
    // Types driven by a single toggle button: the isToggle() 1-button types plus the 1-button dry
    // contact, which SomfyDispatch treats the same way. The 2-button dry contact has no My either but
    // takes two distinct orders (Up closes the relay, Down opens it): a toggle would do nothing.
    toggleShadeTypes = [5, 9, 14, 15, 16];
    // The two dry contacts, handled together wherever the firmware singles them out (SomfyDispatch
    // drops Prog/MyUp/MyDown/MyUpDown/UpDown/Sensor; SomfyGpio drives the relay from `currentPos == 100`).
    dryContactShadeTypes = [9, 10];
    // Types whose CLOSED position is 0, not 100: only the awning, open when deployed. SomfyExpose.cpp
    // declares the same to Home Assistant (position_open = 100, position_closed = 0 for awnings only):
    // keep both lists in sync or the dashboard and HA contradict each other.
    awningShadeTypes = [3];
    gateShadeTypes = [5, 6, 11, 12, 13, 14, 15, 16];
    // requestAnimationFrame token that coalesces column summary refreshes (queueColumnSummary).
    _summaryRaf = null;
    // Word pairs for a switch state, indexed by switch_vocab_t (Somfy.h), order [on, off] as in the
    // firmware enum. In en and es the first two pairs translate the same: not a translation error.
    stateVocabKeys = [
        ['IS_ON', 'IS_OFF'],
        ['IS_LIT', 'IS_UNLIT'],
        ['IS_OPEN', 'IS_CLOSED'],
        ['IS_ACTIVE', 'IS_INACTIVE']
    ];
    radioBoardTypes = [
        { val: 0, label: 'DEFAULT', showGPIO: false },
        { val: 1, label: 'ESP32-D1 mini', showGPIO: false, chips: ['esp32'], pins: { SCKPin: 18, CSNPin: 5, MOSIPin: 23, MISOPin: 19, TXPin: 21, RXPin: 22 } },
        { val: 2, label: 'WT32-ETH01', showGPIO: false, chips: ['esp32'], pins: { SCKPin: 14, CSNPin: 12, MOSIPin: 15, MISOPin: 4, TXPin: 2, RXPin: 35 } },
        { val: 3, label: 'Olimex ESP32-PoE/EVB', showGPIO: false, chips: ['esp32'], pins: { SCKPin: 14, CSNPin: 13, MOSIPin: 15, MISOPin: 16, TXPin: 4, RXPin: 36 } },
        { val: 4, label: 'LilyGO T-Internet POE', showGPIO: false, chips: ['esp32'], pins: { SCKPin: 14, CSNPin: 12, MOSIPin: 15, MISOPin: 16, TXPin: 4, RXPin: 35 } },
        { val: 5, label: 'wESP POE', showGPIO: false, chips: ['esp32'], pins: { SCKPin: 18, CSNPin: 5, MOSIPin: 13, MISOPin: 32, TXPin: 4, RXPin: 39 } },
        { val: 6, label: 'ESP-PoE-32', showGPIO: false, chips: ['esp32'], pins: { SCKPin: 14, CSNPin: 5, MOSIPin: 13, MISOPin: 32, TXPin: 4, RXPin: 35 } },
        { val: 7, label: 'ESP32-S3 Mini', showGPIO: false, chips: ['s3'], pins: { SCKPin: 7, CSNPin: 6, MOSIPin: 9, MISOPin: 8, TXPin: 3, RXPin: 4 } },
        { val: 8, label: 'XIAO-ESP32-C3', showGPIO: false, chips: ['c3'], pins: { SCKPin: 8, CSNPin: 6, MOSIPin: 10, MISOPin: 9, TXPin: 3, RXPin: 4 } },
        // Same number and pinout as the v2 preset, so a v2 backup restores the same board.
        { val: 9, label: 'ESP32-C3 SuperMini', showGPIO: false, chips: ['c3'], pins: { SCKPin: 4, CSNPin: 7, MOSIPin: 6, MISOPin: 5, TXPin: 21, RXPin: 20 } },
        // Waveshare ESP32-S3 Zero: same pinout as the S3 Mini, all six pins on its side headers (GPIO1-13),
        // unlike the S3 default where 14/15 are not. Avoid 0 (BOOT), 19/20 (USB), 21 (RGB LED) and 26-37
        // (flash and PSRAM). Tested on the board.
        { val: 10, label: 'ESP32-S3 Zero', showGPIO: false, chips: ['s3'], pins: { SCKPin: 7, CSNPin: 6, MOSIPin: 9, MISOPin: 8, TXPin: 3, RXPin: 4 } },
        { val: 11, label: 'XIAO-ESP32-C6', showGPIO: false, chips: ['c6'], pins: { SCKPin: 19, CSNPin: 21, MOSIPin: 18, MISOPin: 20, TXPin: 1, RXPin: 2 } },
        // Waveshare ESP32-C6-Zero (8 MB C6 board). Pinout from lenoxys/somfy-thread, which drives a CC1101
        // from this board. Avoid 12/13 (USB), 14 (RF antenna switch), 8 (RGB LED), 23 (back pad) and 24-30
        // (in-package flash). GPIO4/5 (external JTAG) are free: the console uses the internal USB-Serial-JTAG.
        // Must match the default in SomfyRadioDriver.cpp.
        { val: 12, label: 'ESP32-C6-Zero', showGPIO: false, chips: ['c6'], pins: { SCKPin: 19, CSNPin: 21, MOSIPin: 4, MISOPin: 20, TXPin: 22, RXPin: 5 } },
        { val: 255, label: 'MANUAL_SETTINGS', showGPIO: true }
    ];
    ledBoardTypes = [
        { val: -1, label: 'LED_MODAL_PIN_NONE' },
        { val: 0, label: 'LED_MODAL_PRESET_PICK', placeholder: true },
        { val: 1, label: 'WT32-ETH01', pin: 5, activeLow: true, chips: ['esp32'] },
        { val: 2, label: 'ESP32-D1 mini', pin: 2, activeLow: false, chips: ['esp32'] },
        { val: 3, label: 'XIAO ESP32-S3', pin: 21, activeLow: true, chips: ['s3'] },
        // Waveshare ESP32-C6-Zero: its only user LED is an addressable WS2812 on GPIO8, hence `addressable`
        // and no `activeLow`. GPIO8 is a strapping pin but the LED is only driven after boot. `order: 1` = RGB,
        // not the usual GRB: measured on the board (orange came out green). The pixel protocol cannot reveal
        // its wiring, so the preset must carry it.
        { val: 4, label: 'ESP32-C6-Zero', pin: 8, addressable: true, order: 1, chips: ['c6'] },
        { val: 6, label: 'XIAO ESP32-C6', pin: 15, activeLow: true, chips: ['c6'] },
        // Waveshare ESP32-S3 Zero: addressable WS2812 on GPIO21, same pin as the XIAO ESP32-S3 plain LED;
        // the type tells them apart on reload. Standard GRB order, unlike the C6-Zero.
        { val: 5, label: 'ESP32-S3 Zero', pin: 21, addressable: true, chips: ['s3'] },
        { val: 255, label: 'MANUAL_SETTINGS' }
    ];
    // Delegated listener: the carousel arrows are rebuilt by every setShadesList(), per-element binding
    // would pile up. A class rather than :active, which only lasts as long as the click.
    bindCarouselNavFeedback() {
        document.addEventListener('pointerdown', (e) => {
            const btn = e.target.closest('.btn-nav');
            if (!btn || btn.disabled) return;
            btn.classList.add('btn-nav-press');
            btn.addEventListener('animationend', () => btn.classList.remove('btn-nav-press'), { once: true });
        }, { passive: true });
    }
    init() {
        if (this.initialized) return;
        this.bindCarouselNavFeedback();
        this.bindVRKeyboard();
        initMultiClickToggle('#rdcHalo', () => {
            document.body.classList.add('show-expert-gpio');
            ui.toast(tr('MSG_ADVANCED_UNLOCKED'));
            this.syncRadioHardwareTab();
        }, 5);
        initMultiClickToggle('#rdcSrcTile', () => this.revealTxTest(), 5);
        initMultiClickToggle('.sidebar-logo', () => this.vwLayer(), 5);
        this.initialized = true;
    }
    initPins() {
        // One-time setup per page load. loadGeneral() calls initPins() on every socket reopen: without this
        // guard each reconnect added a 'change' listener and replayed the defaults below, overwriting the
        // pinout loaded by loadSomfy(). Separate from this.initialized, which guards init().
        if (this.pinsInitialized) return;
        this.pinsInitialized = true;

        const sel = get('selRadioBoardType');

        sel.addEventListener('change', e => this.onRadioBoardTypeChanged(e.target));

        this.loadPins('inout', get('selTransSCKPin'));
        this.loadPins('inout', get('selTransCSNPin'));
        this.loadPins('inout', get('selTransMOSIPin'));
        this.loadPins('input', get('selTransMISOPin'));
        this.loadPins('out', get('selTransTXPin'));
        this.loadPins('input', get('selTransRXPin'));

        if (!this._radioApplied) ui.toElement(get('divTransceiverSettings'), {
            transceiver: { config: { proto: 0, radioBoardType: 0, SCKPin: 18, CSNPin: 5, MOSIPin: 23, MISOPin: 19, TXPin: 13, RXPin: 12, frequency: 433.42, rxFrequency: 433.42, rxBandwidth: 97.96, type: 56, txPower: 10, txGap: 100, enabled: false } }
        });

        this.loadPins('out', get('selShadeGPIOUp'));
        this.loadPins('out', get('selShadeGPIODown'));
        this.loadPins('out', get('selShadeGPIOMy'));
        this.loadRadioBoardTypes(get('selRadioBoardType'));
        this.loadRadioBoardTypes(sel);
        // /getRadio may have answered first, before the chip was known: show its board again, not the default.
        if (this._radioApplied) this.showRadioBoard(sel);
        else this.onRadioBoardTypeChanged(sel);
    }
    chipFamily() {
        const cm = (get('divContainer').getAttribute('data-chipmodel') || "").toLowerCase().trim();
        if (cm.includes("s3")) return "s3";
        if (cm.includes("c6")) return "c6";
        if (cm.includes("c5")) return "c5";
        if (cm.includes("c3")) return "c3";
        return "esp32";
    }
    loadRadioBoardTypes(sel) {
        while (sel.firstChild) sel.removeChild(sel.firstChild);

        const cm = this.chipFamily();

        this.radioBoardTypes.forEach(t => {
            if (t.chips && !t.chips.includes(cm)) {
                return;
            }

            let labelKey = t.label;
            if (t.val === 0 && labelKey === 'DEFAULT') {
                labelKey = `BOARD_DEFAULT_${cm.toUpperCase()}`;
            }

            const labelText = tr(labelKey);
            sel.options.add(new Option(labelText, t.val));
        });
    }
    radioDefaultPins() {
        const cm = (get('divContainer').getAttribute('data-chipmodel') || "").toLowerCase();
        if (cm === "s3") return { SCKPin: 12, CSNPin: 10, MOSIPin: 11, MISOPin: 13, TXPin: 15, RXPin: 14 };
        if (cm === "c3") return { SCKPin: 15, CSNPin: 14, MOSIPin: 16, MISOPin: 17, TXPin: 13, RXPin: 12 };
        if (cm === "c6") return { SCKPin: 19, CSNPin: 21, MOSIPin: 4, MISOPin: 20, TXPin: 22, RXPin: 5 };
        if (cm === "c5") return { SCKPin: 10, CSNPin: 6, MOSIPin: 8, MISOPin: 9, TXPin: 4, RXPin: 5 };
        return { SCKPin: 18, CSNPin: 5, MOSIPin: 23, MISOPin: 19, TXPin: 13, RXPin: 12 };
    }
    // A board number unknown to this chip, or whose pins differ from the wiring in service, shows as the
    // preset with the same pins, else as manual. Only with the radio enabled for the latter: a new BOX
    // carries its board number with generic pins, and its first save must send the preset's.
    showRadioBoard(sel) {
        const a = this._radioApplied, pk = ['SCKPin', 'CSNPin', 'MOSIPin', 'MISOPin', 'TXPin', 'RXPin'],
        listed = v => [...sel.options].some(o => parseInt(o.value, 10) === v);
        pk.forEach(k => {
            const p = get(`selTrans${k}`);
            p.value = a[k];
            if (!p.value) p.options.add(new Option(`GPIO-${a[k]}`, a[k], true, true));
        });
        const val = a.savedBoard ??= a.radioBoardType || 0, wired = p => pk.every(k => p[k] === a[k]),
        pins = val === 0 ? this.radioDefaultPins() : this.radioBoardTypes.find(t => t.val === val)?.pins;
        a.radioBoardType = listed(val) && (!pins || !a.enabled || wired(pins)) ? val
            : this.radioBoardTypes.find(t => t.pins && listed(t.val) && wired(t.pins))?.val ?? 255;
        sel.value = a.radioBoardType;
        this.onRadioBoardTypeChanged(sel);
    }
    onRadioBoardTypeChanged(sel) {
        const val = parseInt(sel.value, 10),
        def = this.radioDefaultPins(),
        divS = get('divGPIOSummary'),
        divG = get('divShowGpio'),
        pk = ['SCKPin', 'CSNPin', 'MOSIPin', 'MISOPin', 'TXPin', 'RXPin'],
        isM = (val === 255),
        board = this.radioBoardTypes.find(t => t.val === val);

        const target = val === 0 ? def : (board?.pins || null);

        if (target) {
            const labels = ['SCK:', 'CSN:', 'MOSI:', 'MISO:', 'TX:', 'RX:'];
            // The help '?' sits in the selector block (index.html): here it would vanish with the summary in
            // manual mode, exactly when help is needed most.
            let html = `<div class="gpioRadio-container">`;

            pk.forEach((k, i) => {
                const v = target[k], selP = get(`selTrans${k}`), inpP = get(`inputTrans${k}`);
                if (selP) {
                    if (![...selP.options].some(o => parseInt(o.value, 10) === v)) {
                        selP.options.add(new Option(`GPIO-${v < 10 ? '0' + v : v}`, v));
                    }
                    selP.value = v;
                }
                if (inpP) inpP.value = v;
                html += `<div class="gpioRadio-item"><span class="gpioRadio-label">${labels[i]}</span><span class="gpioRadio-val">GPIO${v}</span></div>${i < 5 ? `<div class="gpioRadio-sep${i === 2 ? ' gpioRadioSep' : ''}">|</div>` : ''}`;
            });
            divS.innerHTML = html + `</div>`;
        }

        pk.forEach(k => {
            const selP = get(`selTrans${k}`), inpP = get(`inputTrans${k}`);
            if (selP) selP.style.display = target ? 'inline-block' : 'none';
            if (inpP) {
                // The manual field starts from what is displayed, i.e. the pinout of the board just left (the loop
                // above does not run when target is null). isNaN rather than `|| def[k]`: GPIO 0 is a valid pin.
                if (isM) {
                    const courant = parseInt(selP ? selP.value : inpP.value, 10);
                    inpP.value = isNaN(courant) ? def[k] : courant;
                }
                inpP.style.display = isM ? 'inline-block' : 'none';
            }
        });

        get('divManualSafety').style.display = isM ? '' : 'none';
        divS.style.display = target ? 'block' : 'none';
        divG.style.display = target ? 'none' : '';
        this.updateRadioPins();
    }
    updateRadioPins() {
        const tile = get('divRadioPins'), sel = get('selRadioBoardType');
        if (!tile || !sel) return;
        const manual = parseInt(sel.value, 10) === 255;
        tile.hidden = !manual;
        const cb = get('cbManualSafety'), ap = this._radioApplied;
        // Same rule as saveRadio(): a manual wiring already in service needs no confirmation.
        const trusted = !!ap?.enabled && ap.radioBoardType === 255;
        get('rdcSafetyNote').hidden = !manual || trusted || !!cb?.checked;
        genGridSpan(tile.parentElement);
    }

    _radioFaultKey() {
        return ['', 'RADIO_FAULT_CHIP', 'RADIO_FAULT_BLOCKED'][this._radioFault] || '';
    }
    setRadioEnabled(isEnabled) {
        const txtStatus = get('divRadioEnableStatus');
        const isActuallyEnabled = !this.radioOff;
        if (txtStatus) {
            if (isEnabled === isActuallyEnabled) {
                txtStatus.textContent = isEnabled ? tr('RADIO_ENABLED') : tr('RADIO_DISABLED');
            } else if (isEnabled && this._radioFaultKey()) {
                txtStatus.textContent = tr(this._radioFaultKey());
            } else {
                txtStatus.textContent = tr('RADIO_SAVE_REQUIRED');
            }
        }
        // The status follows the displayed choice, the dot what the device actually runs.
        get('rdcHaloSvg').classList.toggle('is-good', isActuallyEnabled);
        this.updateRadioDirty();
    }

    async loadSomfy() {
        getJSONSync('/controller', (err, somfy) => {
            // Set before handling success or error, so checkEmptyState() can show a final state even on
            // a network error instead of leaving the dashboard empty forever.
            this.dataLoaded = true;
            // `truncated`: the firmware reports that an item overflowed its serialization buffer
            // (controllerProduceNext, WebSystem.cpp). The JSON is valid but whole sections are missing; loading it
            // would show a partial state that a later save could write back. Treated as a service error, with its
            // own code: RESP_MALFORMED means an unreadable body, and serviceError() shows the ERR_<code> label.
            if (!err && somfy && somfy.truncated) {
                err = { htmlError: 200, service: 'GET /controller', code: 'RESP_TRUNCATED',
                        desc: 'The device could not serialize its full configuration.' };
            }
            if (err) {
                logger.error('Failed to load Somfy controller data:', err);
                ui.serviceError(err);
                this.checkEmptyState();
            } else {
                logger.debug('Somfy controller data loaded');
                const spanMaxRooms = get('spanMaxRooms');
                const spanMaxShades = get('spanMaxShades');
                const spanMaxGroups = get('spanMaxGroups');

                if (spanMaxRooms)  spanMaxRooms.innerText = (somfy.maxRooms - 2);
                if (spanMaxShades) spanMaxShades.innerText = (somfy.maxShades - 2);
                if (spanMaxGroups) spanMaxGroups.innerText = (somfy.maxGroups - 2);
                this.maxRooms = somfy.maxRooms;
                this.maxShades = somfy.maxShades;
                this.maxGroups = somfy.maxGroups;
                ['shade', 'group', 'room'].forEach(k => this.renderCfgPage(k));

                // Read later for the remaining schedule quota (_openEditScheduleGroup(), renderScheduleBadges()).
                // Taken from /controller so it follows SOMFY_MAX_SCHEDULES in the firmware.
                this.maxSchedules = somfy.maxSchedules - 2;

                ui.toElement(get('divTransceiverSettings'), somfy);

                if (typeof this.updateRadioGraph === 'function') {
                    this.updateRadioGraph();
                }

                this.watchRadioEdits();
                // First reference of what the board runs: /controller just gave it, no need to ask /getRadio.
                if (somfy.transceiver && somfy.transceiver.config)
                    this._radioApplied = Object.assign({}, somfy.transceiver.config);
                this.openTxManualIfCustom();

                const selBoard = get('selRadioBoardType');
                if (selBoard) {
                    this.loadRadioBoardTypes(selBoard);
                }

                if (somfy.transceiver && somfy.transceiver.config) this.showRadioBoard(selBoard);

                const cbEnableRadio = get('cbEnableRadio');
                const row = get('divRadioEnableColor');

                const isConfigEnabled = !!(somfy.transceiver && somfy.transceiver.config && somfy.transceiver.config.enabled);
                if (cbEnableRadio) {
                    cbEnableRadio.checked = isConfigEnabled;
                    cbEnableRadio.parentElement.classList.remove('sel-pending');
                }
        
                const isRadioInit = somfy.transceiver?.config?.radioInit;
                this.radioOff = !isRadioInit;
                this._radioFault = somfy.transceiver?.config?.radioFault || 0;
                setSidebarRadioState(!!isRadioInit);
                if (row) row.classList.toggle('radioOn', !!isRadioInit);
                this.renderRadioFleet();
                this.updateWelcomeSteps();
                this.setVRRadioState(isConfigEnabled && !!isRadioInit);

                this.setRadioEnabled(isConfigEnabled);
                watchDirty(get('divTransceiverSettings'));

                this.setRoomsList(somfy.rooms);
                this.setShadesList(somfy.shades);
                this.setGroupsList(somfy.groups);
                this.maxRepeaters = somfy.maxRepeaters || 7;
                this.setRepeaterList(somfy);
                this.maxListeners = somfy.maxListeners || 14;
                this.maxLinkedRemotes = somfy.maxLinkedRemotes || 15;
                this.maxRemoteNames = somfy.maxRemoteNames || 64;
                this.setListenerList(somfy.listeners);
                this.maxScenes = somfy.maxScenes;
                this.setSceneList(somfy.scenes);
                this.setScheduleList(somfy.schedules);
                if (typeof somfy.version !== 'undefined') {
                    firmware.procFwStatus(somfy.version);
                }
            }
        });
    }
    stepGpio(pinKey, direction) {
        // The +/- buttons live only in #divShowGpio, shown in manual mode only, when #divGPIOSummary
        // is hidden: refreshing the summary here would never be seen.
        stepDeviceGpio(pinKey, direction, 'Trans', 'selRadioBoardType', val => val === 255, this.pinMaps);
    }
    saveRadio() {
        let valid = true;
        const d = get('divTransceiverSettings'),
        t = ui.fromElement(d).transceiver,
        pk = ['SCKPin', 'CSNPin', 'MOSIPin', 'MISOPin', 'TXPin', 'RXPin'],
        bv = parseInt(get('selRadioBoardType').value, 10),
        isM = (bv === 255);

        if (!t.config) t.config = {};
        t.config.radioBoardType = bv;

        pk.forEach(k => {
            const el = get((isM ? 'inputTrans' : 'selTrans') + k);
            if (el) t.config[k] = parseInt(el.value, 10);
        });

        // The safety switch and the confirmation validate a manual wiring. If the board already runs the
        // radio enabled in manual mode with these same pins, re-saving asks nothing. A changed pin, a switch
        // from a preset to manual, or enabling a disabled radio keep the full path.
        const ap = this._radioApplied,
        pinsTrusted = isM && !!ap?.enabled &&
            ap.radioBoardType === bv && pk.every(k => ap[k] === t.config[k]);

        if (isM && !pinsTrusted && !get('cbManualSafety')?.checked) {
            return ui.errorMessage(d, tr('ERR_PIN_SAFETY_REQUIRED'));
        }

        // The sliders carry data-setonly="true", so ui.fromElement() skips them: read them explicitly.
        // Otherwise an unpopulated display span sent null, which the firmware's containsKey() accepts and
        // reads as 0. ui.getValue() applies the conversions declared in index.html (data-mult; data-datatype=
        // "index" + data-values for the power: index on the slider, dBm in the firmware). No deviation: the
        // setting was removed from the firmware.
        [['rxBandwidth', 'slidRxBandwidth'], ['frequency', 'slidFrequency'], ['rxFrequency', 'slidRxFrequency'], ['txPower', 'slidTxPower']]
        .forEach(([k, id]) => {
            const el = get(id);
            if (!el) return;
            const v = ui.getValue(el);
            if (typeof v === 'number' && !isNaN(v)) t.config[k] = v;
        });

            if (!t.config.type || t.config.type === 'none') {
                ui.fieldError('selRadioType', tr('ERR_RADIO_TYPE_REQUIRED'));
                valid = false;
            }

            if (valid && !pinsTrusted) {
                const cm = (get('divContainer').getAttribute('data-chipmodel') || "").toLowerCase(),
                pm = this.pinMaps.find(x => x.name === cm) || { maxPins: 39 };

                try {
                    for (const k of pk) {
                        const v = t.config[k];
                        if (v === undefined || isNaN(v)) {
                            ui.errorMessage(d, tr('ERR_RADIO_PINS_REQUIRED'));
                            valid = false; break;
                        }
                        if (v < 0 || v > pm.maxPins) {
                            ui.errorMessage(d, tr('ERR_GPIO_NOT_EXIST').replace('{pin}', v).replace('{maxPins}', pm.maxPins));
                            valid = false; break;
                        }
                        for (let s in t.config) {
                            if (s.endsWith('Pin') && s !== k && t.config[s] === v) {
                                if ((k === 'TXPin' && s === 'RXPin') || (k === 'RXPin' && s === 'TXPin')) continue;
                                ui.errorMessage(d, tr('ERR_GPIO_PIN_DUPLICATED').replace('%1', k.replace('Pin', '')).replace('%2', s.replace('Pin', '')));
                                valid = false; break;
                            }
                        }
                        if (!valid) break;
                    }
                } catch (err) {
                    logger.error('Radio settings validation error:', err);
                    valid = false;
                }
            }

            if (!valid) return;

            const proceedSave = () => {
                putJSONSync('/saveRadio', t, (err, res) => {
                    if (err) return ui.serviceError(err);

                    ui.toast(tr('MSG_SAVE_SUCCESS'));
                    clearDirty();

                    // What the BOARD runs just changed: without this the summary kept showing unsaved changes after a
                    // successful save. The device's response is authoritative, not the form.
                    this._radioApplied = Object.assign({}, res.config);
                    this.updateRadioDirty();
                    this.radioFleet = null;
                    this._radioAfterWiz = !!this._wizPending;
                    this._wizPending = false;
                    this.updateRadioGraph();

                    const init = res.config.radioInit,
                            cb = get('cbEnableRadio');
                    this._radioFault = res.config.radioFault || 0;
                    const show = (on) => {
                        this.radioOff = !on;
                        setSidebarRadioState(!!on);
                        get('divRadioEnableColor').classList.toggle('radioOn', !!on);
                        this.updateWelcomeSteps();
                        if (cb) {
                            this.setRadioEnabled(cb.checked);
                            this.renderRadioFleet();
                        }
                    };
                    show(init);
                    // loopTask applies the radio AFTER the response, which still says radioInit:false when enabling:
                    // poll until the radio is up.
                    if (cb && cb.checked && !init) {
                        let n = 0;
                        const poll = () => getJSON('/getRadio', (e, r) => {
                            if (!e && r && r.config) {
                                this._radioFault = r.config.radioFault || 0;
                                if (r.config.radioInit) return show(true);
                                if (this._radioFault) return show(false);
                            }
                            if (++n < 6) setTimeout(poll, 500);
                        });
                        setTimeout(poll, 500);
                    }
                });
            };

            if (isM && !pinsTrusted) {
                ui.confirm({ title: tr('PROMPT_RADIO_MANUAL_TITLE'), desc: `<p>${tr('PROMPT_RADIO_MANUAL_WARNING')}</p>`, confirm: tr('BT_SAVE') })
                    .then(ok => { if (ok) proceedSave(); });
            } else {
                proceedSave();
            }
    }
    pinMaps = [
        { name: '', maxPins: 39, inputs: [0, 1, 6, 7, 8, 9, 10, 11, 37, 38], outputs: [3, 6, 7, 8, 9, 10, 11, 34, 35, 36, 37, 38, 39] },
        { name: 's3', maxPins: 48, inputs: [19, 20, 22, 23, 24, 25, 27, 28, 29, 30, 31, 32], outputs: [19, 20, 22, 23, 24, 25, 27, 28, 29, 30, 31, 32] },
        { name: 'c3', maxPins: 21, inputs: [11, 12, 13, 14, 15, 16, 17, 18, 19, 20], outputs: [11, 12, 13, 14, 15, 16, 17, 21] },
        // ESP32-C6: GPIO0-30. Excluded: 12/13 (USB D-/D+; cutting them kills the serial console AND flashing
        // on native-USB boards like the XIAO) and 24-30 (internal SPI flash bus). Strapping pins (4, 5, 8, 9, 15)
        // stay available: usable once booted, as on the other chips of this table.
        { name: 'c6', maxPins: 30, inputs: [12, 13, 24, 25, 26, 27, 28, 29, 30], outputs: [12, 13, 24, 25, 26, 27, 28, 29, 30] },
        { name: 'c5', maxPins: 28, inputs: [13, 14, 15, 16, 17, 18, 19, 20, 21, 22], outputs: [13, 14, 15, 16, 17, 18, 19, 20, 21, 22] }
    ];
    loadPins(type, sel, opt) {
        if (!sel) return;
        let currentVal = (typeof opt !== 'undefined') ? opt : parseInt(sel.value, 10);
        while (sel.firstChild) sel.removeChild(sel.firstChild);

        let cm = get('divContainer').getAttribute('data-chipmodel');
        let pm = this.pinMaps.find(x => x.name === cm);
        if (!pm) {
            pm = { name: '', maxPins: 39, inputs: [0, 1, 6, 7, 8, 9, 10, 11, 37, 38], outputs: [3, 6, 7, 8, 9, 10, 11, 34, 35, 36, 37, 38, 39] };
        }

        for (let i = 0; i <= pm.maxPins; i++) {
            if (type.includes('in') && pm.inputs.includes(i)) continue;
            if (type.includes('out') && pm.outputs.includes(i)) continue;

            sel.options[sel.options.length] = new Option(
                `GPIO-${i > 9 ? i.toString() : '0' + i.toString()}`,
                                                         i
            );
        }
        if (!isNaN(currentVal)) {
            // A pin already configured on the device must stay displayable even if the table does not offer it
            // (manual pinout, or generic table without data-chipmodel); otherwise the select falls back to its
            // first option and shows a pin the device does not use. Same catch-up as onRadioBoardTypeChanged().
            if (![...sel.options].some(o => parseInt(o.value, 10) === currentVal)) {
                sel.options.add(new Option(`GPIO-${currentVal > 9 ? currentVal : '0' + currentVal}`, currentVal));
            }
            sel.value = currentVal;
        }
    }
    procFrequencyScan(scan) {
        // The wizard runs its OWN scan: without this return the code below would treat its frames as a
        // troubleshooting scan. The guard covers the wizard's whole life: endFrequencyScan() still emits ONE
        // frame after stopping (SomfyRadioDriver.cpp). wizStopping holds until the device confirms with
        // scanning:false, which also covers closing the wizard (this.wiz is already null by then).
        if (this.wiz || this.wizStopping) {
            if (this.wiz && this.wiz.etat === 'ecoute') this.wizOnScan(scan);
            if (!scan.scanning) this.wizStopping = false;
            return;
        }
        // Leftover frames of a scan just stopped: ignored until the device sends scanning:false.
        if (this._scanStopping) { if (!scan.scanning) this._scanStopping = false; return; }
        const div = get('divScanWindow');
        if (!div) { this.scanToast(scan.scanning); return; }
        if (scan.scanning && !this._scanRunning) { this._scanRunning = true; this.scanSetMode(div, 'run'); }
        const s = this._scan || this.scanReset();
        const f = parseFloat(scan.testFreq), r = parseInt(scan.testRSSI, 10);
        if (isFinite(f) && isFinite(r)) {
            this.scanStep(f, r);
            const k = Math.round(f * 100);
            this.scanPas(s.max, k, r, s.prec);
            s.prec = [...(s.prec || []).slice(-1), { k, r }];
            div.querySelector('#spanTestFreq').textContent = f.toFixed(2);
            this.scanRead(div, 'Test', r);
        }
        // Center of the detection window, as in the wizard (wizFenetre): the peak published by the firmware
        // (scan.frequency) drifts by 40 kHz between passes. Only used until the window is closed on both sides.
        const fen = this.wizFenetre(s.max);
        if (fen) s.ferme = true;
        const m = fen || (scan.RSSI !== -100 && !s.ferme ? { freq: parseFloat(scan.frequency), rssi: scan.RSSI } : null);
        if (m) {
            s.best = m;
            div.setAttribute('data-frequency', m.freq);
            div.setAttribute('data-rssi', m.rssi);
            div.querySelector('#spanBestFreq').textContent = m.freq.toFixed(3);
            this.scanRead(div, 'Best', m.rssi);
        }
        this.scanDraw(div);
    }
    // Legend levels: excellent above -60 dBm, weak down to -90, noise below.
    scanLevel(r) { return r >= -60 ? 'ok' : r >= -90 ? 'weak' : 'noise'; }
    // Max per 10 kHz step. Steps visited before the remote was first heard are dropped: they would close the
    // window on its first strong step (seen on the .42: 433.170 instead of 433.220).
    scanPas(pas, k, r, prec) {
        const seuil = this.wizConst.seuil;
        if (r > seuil && !Object.values(pas).some(v => v > seuil)) {
            for (const j in pas) delete pas[j];
            (prec || []).forEach(q => { if (k - q.k === 1 || k - q.k === 2) pas[q.k] = q.r; });
        }
        pas[k] = Math.max(pas[k] ?? -100, r);
    }
    scanReset() { return (this._scan = { pts: Array(100).fill(null), max: {}, idx: -1, pass: 1 }); }
    scanStep(f, r) {
        const s = this._scan, i = Math.min(99, Math.max(0, Math.round((f - 433) * 100)));
        if (i < s.idx) s.pass++;
        s.idx = i;
        s.pts[i] = r;
    }
    scanRead(div, which, r) {
        const lvl = this.scanLevel(r);
        div.querySelector(`#span${which}RSSI`).textContent = r;
        const q = div.querySelector(`#scan${which}Q`);
        q.className = 'scan-q is-' + lvl;
        q.textContent = tr({ ok: 'SCANFREQ_RSSI_EXCELLENT_DESC', weak: 'SCANFREQ_RSSI_WEAK_DESC', noise: 'SCANFREQ_RSSI_NOISE_DESC' }[lvl]);
    }
    scanDraw(div) {
        const s = this._scan;
        if (!s) return;
        const d = { ok: '', weak: '', noise: '' };
        s.pts.forEach((r, i) => {
            if (r === null) return;
            const v = Math.min(-30, Math.max(-110, r));
            const y = 10 + (-30 - v) / 80 * 160;
            d[this.scanLevel(v)] += `M${i * 6 + 0.5} 170V${y.toFixed(1)}h5V170z`;
        });
        div.querySelector('#scanBarsN').setAttribute('d', d.noise);
        div.querySelector('#scanBarsW').setAttribute('d', d.weak);
        div.querySelector('#scanBarsG').setAttribute('d', d.ok);
        const x = (s.idx < 0 ? 0 : s.idx * 6 + 3).toFixed(1);
        const cur = div.querySelector('#scanCursor');
        cur.setAttribute('x1', x); cur.setAttribute('x2', x);
        div.querySelector('#scanPass').textContent = tr('SCANFREQ_PASS').replace('{n}', s.pass);
    }
    scanLegend() {
        const row = (lvl, k) => `<div class="scan-leg-row"><i class="is-${lvl}"></i><b>${tr(k)}</b><span>${tr(k + '_DESC')}</span></div>`;
        return `<span class="genmod-state-key">${tr('SCANFREQ_LEGEND')}</span>`
            + row('ok', 'SCANFREQ_RSSI_EXCELLENT') + row('weak', 'SCANFREQ_RSSI_WEAK') + row('noise', 'SCANFREQ_RSSI_NOISE');
    }
    // run: scan in progress; found: a frequency kept; none: nothing above the noise;
    // idle: window opened, no scan yet.
    scanSetMode(div, mode) {
        // toggleAttribute rather than .hidden: the SVG elements of the chart lack that property.
        const show = (sel, on) => { const e = div.querySelector(sel); if (e) e.toggleAttribute('hidden', !on); };
        div.querySelectorAll('[data-st]').forEach(e => e.classList.toggle('is-off', e.dataset.st !== mode));
        div.querySelector('#scanReadCur').classList.toggle('is-off', mode !== 'run');
        if (mode !== 'run') {
            div.querySelector('#spanTestFreq').textContent = '---.--';
            div.querySelector('#spanTestRSSI').textContent = '--';
            div.querySelector('#scanTestQ').textContent = '';
        }
        show('#scanCursor', mode === 'run');
        show('#scanBestMark', mode === 'found');
        show('#scanBestBand', false);
        show('#btnScanClose', mode !== 'found');
        show('#btnStopScanning', mode === 'run');
        show('#btnRestartScanning', mode !== 'run');
        show('#btnCopyFrequency', mode === 'found');
        const restart = div.querySelector('#btnRestartScanning');
        restart.textContent = tr(mode === 'idle' ? 'BT_BEGIN' : 'BT_RESTART');
        restart.classList.toggle('gen-btn-primary', mode !== 'found');
        if (mode !== 'found') return;
        const f = parseFloat(div.getAttribute('data-frequency')), r = div.getAttribute('data-rssi');
        div.querySelector('#scanFoundTitle').textContent = tr('SCANFREQ_FOUND_TITLE').replace('{f}', f.toFixed(3));
        div.querySelector('#scanFoundDesc').textContent = tr('SCANFREQ_FOUND_DESC').replace('{rssi}', r);
        div.querySelector('#btnCopyFrequency').textContent = tr('BT_COPY_FREQUENCY').replace('{f}', f.toFixed(3));
        this.scanMark(div, this._scan?.best || { freq: f });
    }
    // Label over the kept frequency; band = steps above the threshold, known only from wizFenetre().
    scanMark(box, m) {
        const X = (f) => Math.min(99, Math.max(0, Math.round((f - 433) * 100))) * 6 + 3;
        const x = X(m.freq), lx = Math.min(560, Math.max(40, x)), g = box.querySelector('#scanBestMark');
        const line = g.querySelector('line'), t = g.querySelector('text');
        line.setAttribute('x1', x); line.setAttribute('x2', x);
        g.querySelector('rect').setAttribute('x', lx - 40);
        t.setAttribute('x', lx);
        t.textContent = m.freq.toFixed(3);
        g.querySelector('path').setAttribute('d', `M${x - 6} 28h12l-6 7z`);
        const band = box.querySelector('#scanBestBand');
        band.toggleAttribute('hidden', !m.min);
        if (m.min) {
            band.setAttribute('x', X(m.min) - 3);
            band.setAttribute('width', X(m.max) - X(m.min) + 6);
        }
    }
    // Live sweep chart: scan window and wizard measuring step. leg = what follows the window in the legend.
    scanChartHtml(leg) {
        const axis = [['433.00', 0, 'start'], ['433.25', 150, 'middle'], ['433.50', 300, 'middle'], ['433.75', 450, 'middle'], ['434.00 MHz', 600, 'end']]
            .map(([t, x, a]) => `<text x="${x}" y="190" text-anchor="${a}">${t}</text>`).join('');
        return `<div class="scan-chart">
            <div class="scan-chart-head"><span class="genmod-state-key">${tr('SCANFREQ_GRAPH_TITLE')}</span><span id="scanPass"></span></div>
            <svg viewBox="0 0 600 196" role="img" aria-label="${escAttr(tr('SCANFREQ_GRAPH_TITLE'))}">
            <rect id="scanWinRect" class="scan-win" y="6" height="164" rx="6"></rect>
            <path class="scan-grid" d="M0 50H600M0 110H600"></path><path class="scan-axis" d="M0 170H600"></path>
            <rect id="scanBestBand" class="scan-best-band" y="38" height="132" rx="4" hidden></rect>
            <path id="scanBarsN" class="scan-bar is-noise"></path><path id="scanBarsW" class="scan-bar is-weak"></path><path id="scanBarsG" class="scan-bar is-ok"></path>
            <line id="scanCursor" class="scan-cursor" x1="0" y1="2" x2="0" y2="172"></line>
            <g id="scanBestMark" class="scan-best" hidden><line y1="35" y2="170"></line><rect y="4" width="80" height="24" rx="12"></rect>
            <text y="21" text-anchor="middle"></text><path></path></g>
            <g class="scan-ticks">${axis}</g>
            </svg>
            <div class="scan-chart-leg"><span><i class="scan-leg-win"></i>${tr('SCANFREQ_WINDOW')}</span>${leg}</div>
            </div>`;
    }
    scanWinRect(box, min, max) {
        const X = (f) => Math.min(600, Math.max(0, (f - 433) * 600));
        const r = box.querySelector('#scanWinRect');
        r.setAttribute('x', X(min).toFixed(1));
        r.setAttribute('width', Math.max(3, X(max) - X(min)).toFixed(1));
    }
    scanWindow() {
        let div = get('divScanWindow');
        if (div) return div;
        const read = (id, key, best) => `<div class="scan-read${best ? ' is-best' : ''}" id="${id}">
            <span class="genmod-state-key">${tr(key)}</span>
            <span class="scan-read-val"><b id="span${best ? 'Best' : 'Test'}Freq">---.--</b><small>${tr('UNIT_MHZ')}</small></span>
            <span class="scan-read-sig"><span id="span${best ? 'Best' : 'Test'}RSSI">--</span> ${tr('UNIT_DBM')} <span class="scan-q" id="scan${best ? 'Best' : 'Test'}Q"></span></span></div>`;
        const status = (st, cls, ico, title, desc) => `<div class="genmod-note ${cls}" data-st="${st}"><svg><use href="#svg-${ico}"></use></svg>
            <div>${title}<span>${desc}</span></div></div>`;
        div = document.createElement('div');
        div.id = 'divScanWindow';
        div.className = 'modal-overlay genmod-overlay wiz-overlay';
        div.innerHTML = `<div class="message-content wiz-window scan-window">${wizCloseHtml('close')}
            <aside class="wiz-side hero-skin" data-obj="radio" data-sys>
            <div class="wiz-sum"><span class="wiz-sum-icon"><svg><use href="#svg-scan"></use></svg></span><span class="wiz-sum-text"><h2 class="wiz-title">${tr('SCANFREQ_TITLE')}</h2>
            <b id="scanWinVal">—</b><span>${tr('SCANFREQ_WINDOW')}</span></span></div>
            <div class="scan-legend">${this.scanLegend()}</div>
            </aside>
            <section class="wiz-main"><div class="rw-body">
            <div class="scan-stack scan-status">
            ${status('idle', 'is-info', 'info', '', tr('SCANFREQ_HOLD_DESC'))}
            ${status('run', 'is-info', 'scan', `<b>${tr('SCANFREQ_RUNNING')}</b>`, tr('SCANFREQ_HOLD_DESC'))}
            ${status('found', 'is-ok', 'succes', '<b id="scanFoundTitle"></b>', `<span id="scanFoundDesc"></span> ${tr('SCANFREQ_HINT_FOUND')}`)}
            ${status('none', 'is-warn', 'warning', `<b>${tr('SCANFREQ_NO_SIGNAL')}</b>`, tr('SCANFREQ_NO_SIGNAL_DESC'))}
            </div>
            <div class="scan-reads">${read('scanReadCur', 'SCANFREQ_SCAN', false)}${read('scanReadBest', 'SCANFREQ_FREQUENCY', true)}</div>
            ${this.scanChartHtml(`<span class="scan-stack"><span data-st="run"><i class="scan-leg-cur"></i>${tr('SCANFREQ_CURSOR')}</span>
            <span data-st="found"><i class="scan-leg-best"></i>${tr('SCANFREQ_BEST')}</span></span>`)}
            <div class="scan-legend scan-legend-mob">${this.scanLegend()}</div>
            </div></section>
            <footer class="wiz-foot">
            <button id="btnScanClose" type="button" class="gen-btn" onclick="requestCloseOverlay(get('divScanWindow'));">${tr('BT_CLOSE')}</button>
            <span class="wiz-foot-gap"></span>
            <button id="btnRestartScanning" type="button" class="gen-btn" onclick="somfy.scanFrequency(true);" hidden>${tr('BT_RESTART')}</button>
            <button id="btnStopScanning" type="button" class="gen-btn gen-btn-danger" onclick="somfy.stopScanningFrequency();">${tr('BT_STOP_SCAN')}</button>
            <button id="btnCopyFrequency" type="button" class="gen-btn gen-btn-primary" onclick="somfy.setScannedFrequency();" hidden></button>
            </footer></div>`;
        div._onClosed = () => this.scanLeave();
        shOverlay(div);
        return div;
    }
    // Listening settings of the Radio page, re-read on each start: they may have changed between visits.
    scanWin(page) {
        const rx = (parseFloat(get('slidRxFrequency')?.value) || 433420) / 1000;
        const bw = (parseFloat(get('slidRxBandwidth')?.value) || 9997) / 100;
        this.scanWinRect(page, rx - bw / 2000, rx + bw / 2000);
        page.querySelector('#scanWinVal').textContent = `${rx.toFixed(3)} ${tr('UNIT_MHZ')} ± ${Math.round(bw / 2)} ${tr('UNIT_KHZ')}`;
    }
    // Scan button of the Radio page: opens the window idle; initScan starts (or restarts) the scan.
    scanFrequency(initScan) {
        // Same guard as the test and the wizard: the scan NEEDS the radio.
        if (!this.radioPrete()) return;
        const div = this.scanWindow();
        this.scanWin(div);
        if (!initScan) { this.scanSetMode(div, this._scanRunning ? 'run' : 'idle'); return; }
        // EXPLICIT request: overrides any leftover of the wizard or of a stop in flight.
        this.wizStopping = this._scanStopping = false;
        div.removeAttribute('data-frequency');
        this.scanReset();
        ['spanTestFreq', 'spanBestFreq'].forEach(id => { div.querySelector('#' + id).textContent = '---.--'; });
        ['Test', 'Best'].forEach(w => { div.querySelector(`#span${w}RSSI`).textContent = '--'; div.querySelector(`#scan${w}Q`).textContent = ''; });
        this.scanDraw(div);
        this.scanSetMode(div, 'run');
        putJSONSync('/beginFrequencyScan', {}, (err) => { if (!err) this._scanRunning = true; });
    }
    // Window closed, a scan started elsewhere (or abandoned) makes the radio deaf: say so without
    // taking over the screen.
    scanToast(on) {
        const t = ui.findToast('scan');
        if (!on) { if (t) t.close(); return; }
        if (t) return;
        ui.toast({ id: 'scan', level: 'warn', icon: 'svg-scan', duration: 0, title: tr('SCANFREQ_RUNNING'), actions: [
            { label: tr('BT_SEE'), onClick: (x) => { x.close(); this._scanRunning = true; this.scanFrequency(); } },
            { label: tr('BT_STOP'), onClick: (x) => { x.close(); this._scanStopping = true; putJSONSync('/endFrequencyScan', {}, () => {}); } },
        ] });
    }
    // Closing the window or leaving the page: the scan must not outlive the screen that shows it.
    scanLeave() {
        if (!this._scanRunning) return;
        this._scanRunning = false;
        this._scanStopping = true;
        putJSONSync('/endFrequencyScan', {}, (err) => { if (err) logger.error('Failed to end frequency scan:', err); });
    }
    // The scan measures a remote: it sets RECEPTION, never transmission (see refreshRadio).
    setScannedFrequency() {
        const div = get('divScanWindow');
        if (!div) return;
        this._scanCopy = parseFloat(div.getAttribute('data-frequency'));
        closeOverlay(div);
        if (currentLeafId === 'divTransceiverSettings') this.refreshRadio();
        else activateGrpid('divTransceiverSettings');
    }
    stopScanningFrequency() {
        const page = get('divScanWindow');
        if (!page) return;
        this._scanStopping = true;
        putJSONSync('/endFrequencyScan', {}, (err) => {
            if (err) { ui.serviceError(err); return; }
            this._scanRunning = false;
            const freq = parseFloat(page.getAttribute('data-frequency'));
            this.scanSetMode(page, freq > 0 ? 'found' : 'none');
        });
    }

    btnDown = null;
    btnTimer = null;

    // --- Hold on the +/- buttons of the Radio page ---------------------------------------
    // Single repeat rate: above the browser setTimeout floor (~4 ms) and smooth enough that the
    // value does not seem to jump.
    holdTickMs = 60;
    // Time a full-speed hold takes to sweep the WHOLE range of the setting. This budget makes the
    // acceleration comparable from one slider to another.
    holdSweepMs = 6000;
    // Ramp-up after the hold threshold.
    holdRampMs = 2000;
    // Delay before the hold takes over from the first click.
    holdDelayMs = 500;

    stepValue(sliderId, direction, multiplier = 1) {
        const slider = get(sliderId);
        if (!slider) return;
        const currentVal = parseFloat(slider.value);
        const step = parseFloat(slider.step) || 1;
        const min = parseFloat(slider.min);
        const max = parseFloat(slider.max);
        let newVal = currentVal + (step * direction * multiplier);
        if (newVal < min) newVal = min;
        if (newVal > max) newVal = max;

        slider.value = newVal;
        // bubbles REQUIRED: watchDirty() (20-shell.js) listens to 'input' on the CONTAINER
        // (#divTransceiverSettings), and new Event() does not bubble by default: the +/- buttons would
        // change the value without marking the form modified.
        slider.dispatchEvent(new Event('input', { bubbles: true }));
    }

    // Hold on the +/- buttons: FIXED rate, the step grows. It is derived from the slider range so a
    // continuous hold always takes about holdSweepMs over the whole range (the power has 10 notches, the
    // bandwidth 75447). Quadratic ramp: right after the threshold it still moves one notch at a time,
    // so a precise value can be reached; full speed only after holdRampMs.
    startStepHold(sliderId, direction) {
        this.stopStepHold();

        this.stepValue(sliderId, direction, 1);
        this.sliderStartTime = Date.now();

        // Maximum step, computed ONCE for this slider: its notch count spread over the ticks of a full sweep.
        const slider = get(sliderId);
        const span = slider
            ? Math.abs(parseFloat(slider.max) - parseFloat(slider.min)) / (parseFloat(slider.step) || 1)
            : 1;
        const maxStep = Math.max(1, span * this.holdTickMs / this.holdSweepMs);

        const runHold = () => {
            const held = Date.now() - this.sliderStartTime - this.holdDelayMs;
            if (held >= 0) {
                const t = Math.min(1, held / this.holdRampMs);
                this.stepValue(sliderId, direction, Math.max(1, Math.round(maxStep * t * t)));
            }
            this.sliderTimer = setTimeout(runHold, this.holdTickMs);
        };

        this.sliderTimer = setTimeout(runHold, this.holdDelayMs);
    }

    stopStepHold() {
        if (this.sliderTimer) {
            clearTimeout(this.sliderTimer);
            this.sliderTimer = null;
        }
    }

    updateWelcomeSteps() {
        const root = get('divGetStarted');
        if (!root) return;
        const net = typeof wifi !== 'undefined' ? wifi : {};
        const netOk = !net.isHotspot;
        const eth = net._netType === 'lan' || net._netType === 'poe';
        const radioOn = this._isRadioOn();
        const prefs = this._welcomePrefs();
        const stage = !netOk ? 'net' : (radioOn ? 'ready' : 'radio');
        root.dataset.stage = stage;
        const setKey = (el, key) => { if (el) { el.setAttribute('tr', key); el.textContent = tr(key); } };
        // Recommended preferences, never blocking: without internet the device has no time; after the
        // network they come before the radio, which stays reachable ('next' state).
        const pref = !netOk ? 'waiting' : prefs.ok ? 'done' : (radioOn ? 'reco' : 'current');
        setKey(get('btnWelcomeCta').firstElementChild, !netOk ? 'BT_SETUP_NETWORK'
            : pref === 'current' ? 'WELCOME_PREF_TITLE' : radioOn ? 'BT_ADD_FIRST_DEVICE' : 'BT_SETUP_RADIO');
        const steps = {
            Net: [netOk ? 'done' : 'current', netOk ? (eth ? 'WELCOME_NET_DONE_ETH' : 'WELCOME_NET_DONE_WIFI') : 'WELCOME_NET_DESC'],
            Pref: [pref, pref === 'waiting' ? 'WELCOME_PREF_WAIT' : pref === 'done' ? 'WELCOME_PREF_DONE' : 'WELCOME_PREF_DESC'],
            Radio: [radioOn ? 'done' : (!netOk ? 'waiting' : pref === 'current' ? 'next' : 'current'), radioOn ? 'WELCOME_RAD_DONE' : 'WELCOME_RAD_DESC'],
            Device: [stage === 'ready' ? 'current' : 'waiting', 'WELCOME_ADD_DEVICE_DESC']
        };
        for (const [id, [state, key]] of Object.entries(steps)) {
            const card = root.querySelector(`.home-step-card[data-step="${id}"]`);
            if (!card) continue;
            card.dataset.state = state;
            setKey(card.querySelector('.home-step-desc > span'), key);
        }
        const prefDesc = root.querySelector('[data-step="Pref"] .home-step-desc > span');
        if (prefDesc && pref === 'done') prefDesc.textContent = prefDesc.textContent.replace('{TZ}', prefs.zone);
        const ssid = root.querySelector('.home-step-ssid');
        if (ssid) ssid.textContent = netOk && !eth ? (net._wifiSsid || '') : '';
    }
    // 'Done' = device time zone same as the browser's AND location set (geoLat=99 means not set).
    // Nothing extra is stored on the device.
    _welcomePrefs() {
        const g = typeof general !== 'undefined' ? general : {};
        const zone = g._lastSettings?.posixZone || '', lat = g._geoSettings?.geoLat;
        const zones = g.timeZones || [];
        let iana = '';
        try { iana = Intl.DateTimeFormat().resolvedOptions().timeZone || ''; } catch (e) { /* old browser */ }
        const browser = zones.find(z => z.startsWith(iana + '|'));
        const name = (browser && browser.endsWith('|' + zone) ? browser : zones.find(z => z.endsWith('|' + zone)) || '').split('|')[0];
        const ok = !!zone && lat >= -90 && lat <= 90 && (!browser || browser.endsWith('|' + zone));
        return { ok, zone: name || zone };
    }
    // Read on click, not from data-stage: the radio may come on after the last render of the home page.
    welcomeNextStep() {
        const pref = get('divGetStarted')?.querySelector('[data-step="Pref"]')?.dataset.state;
        if (get('divGetStarted')?.dataset.stage === 'net') ui.showNetworkConfig();
        else if (pref === 'current') this.welcomePrefs();
        else if (this._isRadioOn()) ui.showShadeConfig();
        else ui.showRadioConfig();
    }
    welcomePrefs() {
        confirmDiscardChanges(() => { activateGrpid('divSystemOptions'); general.showGeneralTab(0); });
    }
    _isRadioOn() {
        return !!(this._radioApplied?.radioInit ?? this.transceiver?.config?.radioInit);
    }
    checkEmptyState() {
        // #divGetStarted is a SIBLING of #divAuthenticated, not a descendant: hiding divAuthenticated during
        // onboarding never hides it. This also runs on socket events that arrive as soon as the socket opens,
        // independently of navigation, so the guard in activateGrpid() alone is not enough.
        if (isApMode && !window.__onboardingDone) return;
        // Until loadSomfy() has handled its first response, an empty list may only mean the data has not
        // arrived yet: leave the default DOM. Every setXxxList()/procXxx calls checkEmptyState() again
        // once the data is there.
        if (!this.dataLoaded) return;
        const getEl = id => get(id);
        const setDisp = (el, show, style = 'block') => { if (el) el.style.display = show ? style : 'none'; };

        const divShadeControls = getEl('divShadeControls');
        const divGroupControls = getEl('divGroupControls');
        const divConfigPnl = getEl('divConfigPnl');
        const divHomePnl = getEl('divHomePnl');
        if (!divShadeControls || !divGroupControls) return;

        const activePill = document.querySelector('.room-pill.active');
        const currentRoomId = activePill ? parseInt(activePill.getAttribute('data-roomid'), 10) : 0;
        const isConfigOpen = divConfigPnl && divConfigPnl.style.display !== 'none';

        const shades = divShadeControls.querySelectorAll('.somfyShadeCtl');
        const groups = divGroupControls.querySelectorAll('.somfyGroupCtl');
        const hasRooms = _rooms.length > 1;
        const totalDevices = shades.length + groups.length;


        let visibleShadesCount = 0, visibleGroupsCount = 0, roomCount = 0;
        const inRoom = el => currentRoomId === 0 || parseInt(el.getAttribute('data-roomid'), 10) === currentRoomId;
        shades.forEach(el => { if (inRoom(el)) { roomCount++; if (!el.classList.contains('card-hidden')) visibleShadesCount++; } });
        groups.forEach(el => { if (inRoom(el)) { roomCount++; if (!el.classList.contains('card-hidden')) visibleGroupsCount++; } });
        const visibleCount = visibleShadesCount + visibleGroupsCount;
        const allHidden = visibleCount === 0 && roomCount > 0;
        // divGetStarted and divHomePnl are mutually exclusive: the first shows ONLY in the empty state.
        const isEmptyState = totalDevices === 0 && !hasRooms;
        if (divHomePnl) divHomePnl.style.display = (isConfigOpen || isEmptyState) ? 'none' : '';

        const divGetStarted = getEl('divGetStarted');
        const divNoDevice = getEl('divNoDevice');

        if (isEmptyState) {
            setDisp(divGetStarted, !isConfigOpen, 'flex');
            this.updateWelcomeSteps();
            setDisp(divNoDevice, false);
            setDisp(divShadeControls, false);
            setDisp(divGroupControls, false);
        } else {
            setDisp(divGetStarted, false);
            setDisp(divNoDevice, visibleCount === 0 && !isConfigOpen, 'flex');
            if (divNoDevice) {
                divNoDevice.querySelector('p').textContent = tr(allHidden ? 'DASH_ALL_HIDDEN' : 'NO_DEVICE');
                divNoDevice.querySelector('.gen-btn').hidden = !allHidden;
            }

            if (divShadeControls) divShadeControls.style.display = isConfigOpen ? 'none' : '';
            if (divGroupControls) divGroupControls.style.display = isConfigOpen ? 'none' : '';
        }
        document.body.classList.toggle('is-home-welcome', isEmptyState && !isConfigOpen);

        // Hide the Groups column (Equipment full width) when no group is visible in the active room,
        // whether there is none at all or none in this room.
        if (divHomePnl) divHomePnl.classList.toggle('no-groups', visibleGroupsCount === 0);
        if (divHomePnl) divHomePnl.classList.toggle('no-shades', visibleShadesCount === 0 && visibleGroupsCount > 0);
        this.layoutDash();
        this.syncColumnSummary();
    }

    // Column header summary: '2/10 open' for equipment, the visible group count for groups, and on both
    // sides a marker saying something moves elsewhere in the list: the card halo is useless once the card
    // has scrolled out of view.
    // 
    // Reads ONLY the DOM: the cards already carry data-position/direction/tiltdirection/shadetype/
    // flipposition, kept live by procShadeState() (data-moving/data-direction for groups, from
    // syncGroupMovement()). The room filter is read from style.display, set by selectRoom().
    // 
    // A device is CLOSED at closedPosition() (mirrors the firmware's Home Assistant discovery), open
    // anywhere else, mid-travel included. Dry contacts are EXCLUDED from the ratio: their convention is
    // inverted (shadeStateLabel reports the up state for p >= 50) and their words are not about opening
    // (On/Off, Lit/Unlit...). They still count for movement.
    syncColumnSummary() {
        const visible = sel => [...document.querySelectorAll(sel)].filter(el => el.style.display !== 'none' && !el.classList.contains('card-hidden'));

        // --- Equipment column ---
        let open = 0, positioned = 0, moving = 0, dir = 0, mixed = false;
        visible('#divShadeControls .somfyShadeCtl').forEach(c => {
            const d = parseInt(c.dataset.direction, 10) || 0;
            if (d !== 0 || (parseInt(c.dataset.tiltdirection, 10) || 0) !== 0) moving++;
            // Same rule as syncGroupMovement(): the direction is shown only when unanimous; a tilting slat
            // counts as movement without voting on the direction.
            if (d !== 0) { if (dir === 0) dir = d; else if (dir !== d) mixed = true; }
            const type = parseInt(c.dataset.shadetype, 10);
            if (this.dryContactShadeTypes.includes(type)) return;
            positioned++;
            const pos = parseInt(c.dataset.position, 10) || 0;
            if (pos !== this.closedPosition(type, c.dataset.flipposition === 'true')) open++;
        });
        // Nothing positioned (only dry contacts here): no '0/0 open'. The movement marker stays.
        this.setColumnSummary('shade',
            positioned > 0 ? tr('IS_SUMMARY_OPEN').replace('{n}', open).replace('{t}', positioned) : '',
            positioned > 0 ? `${open}/${positioned}` : '',
            moving, mixed ? 0 : dir, mixed);
        const shadeCards = visible('#divShadeControls .somfyShadeCtl');
        const colCount = get('spanShadeColumnCount');
        if (colCount) colCount.textContent = shadeCards.length ? tr('N_DEVICES').replace('{n}', shadeCards.length) : '';
        const activePill = document.querySelector('.room-pill.active');
        const activeRoom = activePill ? parseInt(activePill.getAttribute('data-roomid'), 10) : 0;
        const roomLabel = document.querySelector('.dash-summary-room');
        if (roomLabel) {
            const r = activeRoom ? _rooms.find(x => x.roomId === activeRoom) : null;
            roomLabel.textContent = r ? `${r.name} :` : '';
        }
        document.body.classList.toggle('dash-house-off', this.houseShades().length === 0);
        document.querySelectorAll('#divShadeControls .dash-room-title').forEach(t => {
            const rid = parseInt(t.dataset.roomid, 10);
            let o = 0, n = 0;
            shadeCards.forEach(c => {
                if (parseInt(c.dataset.roomid, 10) !== rid) return;
                const type = parseInt(c.dataset.shadetype, 10);
                if (this.dryContactShadeTypes.includes(type)) return;
                n++;
                if ((parseInt(c.dataset.position, 10) || 0) !== this.closedPosition(type, c.dataset.flipposition === 'true')) o++;
            });
            const cnt = t.querySelector('.dash-room-count');
            if (cnt) cnt.textContent = n ? tr('IS_SUMMARY_OPEN').replace('{n}', o).replace('{t}', n) : '';
        });

        // --- Groups column ---
        const groups = visible('#divGroupControls .somfyGroupCtl');
        let gMoving = 0, gDir = 0, gMixed = false;
        groups.forEach(c => {
            if (c.dataset.moving !== 'true') return;
            gMoving++;
            const d = parseInt(c.dataset.direction, 10) || 0;
            if (d !== 0) { if (gDir === 0) gDir = d; else if (gDir !== d) gMixed = true; }
        });
        const gCount = groups.length > 0 ? String(groups.length) : '';
        this.setColumnSummary('group', gCount && tr('N_GROUPS').replace('{n}', gCount), gCount, gMoving, gMixed ? 0 : gDir, gMixed);
        document.querySelectorAll('.tab-count').forEach(el => { el.textContent = el.dataset.count === 'group' ? gCount : (shadeCards.length ? String(shadeCards.length) : ''); });
        this.syncHouseBar();
    }
    // Devices driven by 'Whole house': shutters, blinds and drapes. Gate, garage door and awning are
    // excluded (Open all would open one, Close all would deploy the other), as are dry contacts, which
    // have no up or down.
    houseShades() { return (this.shades || []).filter(sh => [0, 1, 2, 4, 7, 8].includes(sh.shadeType)); }
    // The type list of houseShades() is duplicated in RadioJobQueue::homeCommand (firmware).
    houseCommand(cmd, roomId) {
        putJSON('/homeCommand', roomId === undefined ? { command: cmd } : { command: cmd, roomId: roomId }, (err) => { if (err) ui.serviceError(err); });
    }
    homeLabel(key) { return (typeof general !== 'undefined' && general._homeName) || tr(key); }
    applyHomeName() {
        document.querySelectorAll('[tr="DASH_HOUSE_TITLE"]').forEach(el => {
            const label = this.homeLabel('DASH_HOUSE_TITLE');
            if (el.hasAttribute('title')) el.title = label;
            else el.textContent = label;
        });
    }
    cmdSegHtml(roomId, moving) {
        const btn = (cmd, key, icon) => `<button type="button" class="cmd-seg-btn${cmd === 'stop' ? ' is-stop' + (moving ? ' is-moving' : '') : ''}" onclick="somfy.houseCommand('${cmd}', ${roomId});" aria-label="${escAttr(tr(key))}" title="${escAttr(tr(key))}">${icon}</button>`;
        return `<div class="cmd-seg" role="group">${btn('up', 'DASH_OPEN_ALL', '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 15l6-6 6 6"/></svg>')}${btn('stop', 'DASH_STOP_ALL', '<i></i>')}${btn('down', 'DASH_CLOSE_ALL', '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 9l6 6 6-6"/></svg>')}</div>`;
    }
    roomSheetRows() {
        const active = parseInt(document.querySelector('.room-pill.active')?.dataset.roomid || '0', 10);
        const isMoving = (sh) => (parseInt(sh.direction, 10) || 0) !== 0 || (parseInt(sh.tiltDirection, 10) || 0) !== 0;
        const row = (id, name) => {
            const all = (this.shades || []).filter(sh => id === 0 || sh.roomId === id);
            const positioned = all.filter(sh => !this.dryContactShadeTypes.includes(sh.shadeType));
            const open = positioned.filter(sh => sh.position !== this.closedPosition(sh.shadeType, sh.flipPosition)).length;
            const moving = all.filter(isMoving).length;
            const sum = moving ? `<small class="is-moving">${tr('IS_SUMMARY_MOVING').replace('{n}', moving)}</small>`
                : `<small>${positioned.length ? tr('IS_SUMMARY_OPEN').replace('{n}', open).replace('{t}', positioned.length) : ''}</small>`;
            const cmds = id !== 0 && this.houseShades().filter(sh => sh.roomId === id).length ? this.cmdSegHtml(id, moving > 0) : '';
            return `<div class="room-sheet-row${id === active ? ' is-active' : ''}"><button type="button" class="room-sheet-name" data-close onclick="somfy.selectRoom(${id});"><b>${escHtml(name)}</b>${sum}</button>${cmds}</div>`;
        };
        return row(0, tr('DASH_SHOW_ALL')) + _rooms.filter(r => r.roomId !== 0).map(r => row(r.roomId, r.name)).join('');
    }
    openRoomSheet() {
        const div = document.createElement('div');
        div.className = 'side-panel-overlay room-sheet';
        div.innerHTML = `<aside class="side-panel" role="dialog" aria-modal="true" aria-labelledby="roomSheetTitle">
        ${panelHead({ icon: 'svg-navRoom', obj: 'piece', id: 'roomSheetTitle', title: tr('DASH_ALL_ROOMS'), close: true })}
        <div class="side-panel-body">${this.roomSheetRows()}</div>
        </aside>`;
        this._roomSheet = div;
        openSidePanel(div);
    }
    // 'Whole house' row and movement message: re-read on every summary.
    syncHouseBar() {
        this.syncRoomSums();
        this.applyHomeName();
        const house = this.houseShades();
        const houseOpen = house.filter(sh => sh.position !== this.closedPosition(sh.shadeType, sh.flipPosition)).length;
        const sum = tr('IS_SUMMARY_OPEN').replace('{n}', houseOpen).replace('{t}', house.length);
        document.querySelectorAll('.dash-house-sum').forEach(el => {
            if (!el.closest('#appHeader')) { el.textContent = sum; return; }
            el.title = sum;
            el.innerHTML = `<svg aria-hidden="true"><use href="#svg-indicblind"></use></svg><b aria-hidden="true">${houseOpen}/${house.length}</b><span class="sr-only">${escHtml(sum)}</span>`;
        });
        // Subtitle of the Dashboard entry (sidebar, mobile Menu): 'n devices · o/t open'.
        const all = this.shades || [], positioned = all.filter(sh => !this.dryContactShadeTypes.includes(sh.shadeType));
        const open = positioned.filter(sh => sh.position !== this.closedPosition(sh.shadeType, sh.flipPosition)).length;
        const navSub = tr('N_DEVICES').replace('{n}', all.length) + (positioned.length ? ' · ' + tr('IS_SUMMARY_OPEN').replace('{n}', open).replace('{t}', positioned.length) : '');
        document.querySelectorAll('[data-dash-sub]').forEach(el => { el.textContent = navSub; });
        const moving = (this.shades || []).filter(sh => (parseInt(sh.direction, 10) || 0) !== 0 || (parseInt(sh.tiltDirection, 10) || 0) !== 0);
        document.querySelectorAll('.dash-house-stop').forEach(stop => stop.classList.toggle('is-moving', moving.length > 0));
        if (this._roomSheet && this._roomSheet.isConnected) this._roomSheet.querySelector('.side-panel-body').innerHTML = this.roomSheetRows();
        const toast = document.querySelector('.dash-move-toast');
        if (!toast) return;
        toast.hidden = moving.length === 0;
        if (!moving.length) return;
        const dirs = [...new Set(moving.map(sh => this.dashArrow(sh)).filter(Boolean))];
        toast.dataset.arrow = dirs.length === 1 ? dirs[0] : '';
        toast.querySelector('.dash-move-txt b').textContent = tr('IS_SUMMARY_MOVING').replace('{n}', moving.length);
        toast.querySelector('.dash-move-txt span').textContent = moving.length === 1
            ? `${moving[0].name} · ${moving[0].position}%`
            : moving.map(sh => sh.name).join(', ');
    }
    // Summary of each room in the column: the device state if it is alone, otherwise 'n/t open'.
    syncRoomSums() {
        document.querySelectorAll('.room-pill[data-roomid]').forEach(pill => {
            const id = parseInt(pill.dataset.roomid, 10), sum = pill.querySelector('.room-pill-sum');
            if (!sum || id === 0) return;
            const list = (this.shades || []).filter(sh => sh.roomId === id && !this.dryContactShadeTypes.includes(sh.shadeType));
            const open = list.filter(sh => sh.position !== this.closedPosition(sh.shadeType, sh.flipPosition)).length;
            sum.textContent = list.length === 1 ? this.shadeStateText(list[0]) : list.length ? tr('IS_SUMMARY_OPEN').replace('{n}', open).replace('{t}', list.length) : '';
            let seg = pill.querySelector('.cmd-seg');
            if (this.houseShades().filter(sh => sh.roomId === id).length > 1) {
                if (!seg) { pill.insertAdjacentHTML('beforeend', this.cmdSegHtml(id, false)); seg = pill.lastElementChild; seg.onclick = (e) => e.stopPropagation(); }
                seg.querySelector('.is-stop').classList.toggle('is-moving', (this.shades || []).some(sh => sh.roomId === id && ((parseInt(sh.direction, 10) || 0) !== 0 || (parseInt(sh.tiltDirection, 10) || 0) !== 0)));
            } else seg?.remove();
        });
    }
    // 'See' in the movement message: show the room and tab holding the first moving card, then
    // bring it to the center of the screen.
    showMovingCard() {
        const sel = '#divShadeControls .somfyShadeCtl:is([data-direction="1"],[data-direction="-1"],[data-tiltdirection="1"],[data-tiltdirection="-1"])';
        let card = document.querySelector(sel);
        if (!card) return;
        if (card.style.display === 'none') this.selectRoom(0);
        this.switchMobileTab('devices');
        card = document.querySelector(sel);
        if (card) card.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' });
    }
    // The position that means CLOSED for this device: 0 or 100. Direct transposition of the
    // `position_closed` that SomfyExpose.cpp publishes in the Home Assistant discovery, so the two
    // interfaces cannot contradict each other.
    // 
    // Two inversions combine: the TYPE (the awning is open when deployed, so closed at 0; all other types
    // at 100) and flipPosition, which flips either case, exactly as in the firmware.
    // flipCommands is deliberately NOT used: it swaps the radio commands SENT for a motor wired backwards,
    // and transformCommand() is applied TWICE to a command from the UI (sendCommand() setting
    // lastFrame.cmd, then processFrame() re-reading that frame; Somfy.cpp / SomfyDispatch.cpp). Both cancel
    // out, so the position follows the intent: Up always leads to 0. The firmware ignores it for
    // position_open/position_closed too; using it here would count reverse-wired devices backwards.
    closedPosition(shadeType, flipPosition) {
        return (this.awningShadeTypes.includes(shadeType) !== !!flipPosition) ? 0 : 100;
    }
    // Two holders per column (desktop header and mobile tab, never visible together), hence
    // querySelectorAll. Hence also TWO labels: the mobile tab gets the short form ('3/11'), the desktop
    // header the full sentence. The two tabs share 375 px: a long text widened one tab and shifted the
    // .mobile-tabs::after underline, which is width:50% and assumes two equal tabs. The full sentence
    // stays in the title.
    setColumnSummary(col, countText, shortText, moving, dir, mixed) {
        // The title gives the full count even when the badge shows no number (a single device moving),
        // plus the mixed-direction note, the only thing a missing arrow does not say by itself.
        const title = moving > 0
            ? tr('IS_SUMMARY_MOVING').replace('{n}', moving) + (mixed ? ' — ' + tr('IS_SUMMARY_MIXED') : '')
            : '';
        document.querySelectorAll(`.column-summary[data-col="${col}"]`).forEach(el => {
            el.dataset.moving = String(moving);
            el.dataset.direction = String(dir);
            const inTab = !!el.closest('.tab-btn');
            const cnt = el.querySelector('.column-summary-count');
            if (cnt) {
                cnt.textContent = inTab ? shortText : countText;
                // The full sentence stays available on hover and to assistive tech where the display is
                // shortened, and only there: for groups both forms are the same number.
                cnt.title = (inTab && countText !== shortText) ? countText : '';
            }
            const mc = el.querySelector('.sum-moving-count');
            if (mc) mc.textContent = moving ? tr('IS_SUMMARY_MOVING').replace('{n}', moving) : '';
            const btn = el.querySelector('.column-summary-moving');
            if (btn) { btn.title = title; btn.setAttribute('aria-label', title); }
        });
    }
    // During a movement the firmware sends shadeState at a high rate for each device involved: one
    // requestAnimationFrame coalesces the burst into one render per frame. checkEmptyState() does not
    // need this (only called on a list render or a room change).
    queueColumnSummary() {
        if (this._summaryRaf) return;
        this._summaryRaf = requestAnimationFrame(() => {
            this._summaryRaf = null;
            this.syncColumnSummary();
        });
    }
    // Click on the movement marker: scroll the first moving card of this column into view.
    scrollToMovingCard(col) {
        const sel = col === 'group'
            ? '#divGroupControls .somfyGroupCtl[data-moving="true"]'
            : '#divShadeControls .somfyShadeCtl:is([data-direction="1"],[data-direction="-1"],[data-tiltdirection="1"],[data-tiltdirection="-1"])';
        const card = [...document.querySelectorAll(sel)].find(c => c.style.display !== 'none');
        if (!card) return;
        const list = card.parentElement;
        if (!list) return;
        if (list.scrollHeight <= list.clientHeight) { card.scrollIntoView({ block: 'center', behavior: 'smooth' }); return; }
        // getBoundingClientRect, not offsetTop: the lists are not position:relative, so their offsetParent
        // is a distant ancestor. The 40 px margin offsets the lists' mask-image, which fades their top
        // 35 px (#divShadeControls in main.css): aiming at the edge would leave the card half faded.
        const top = card.getBoundingClientRect().top - list.getBoundingClientRect().top + list.scrollTop - 40;
        list.scrollTo({
            top: Math.max(0, top),
            behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth'
        });
    }

    // Receives the 'radioActivity' socket event (emitRadioActivity() in src/somfy/Somfy.cpp). The
    // general.showRadioActivity check is done in the firmware: if it arrives, the setting is on.
    pulseRadioActivity() {
        const cell = document.getElementById('sidebarRadioStatus');
        if (cell?.offsetWidth) {
            cell.classList.add('is-active');
            clearTimeout(this._radioCellTimer);
            this._radioCellTimer = setTimeout(() => cell.classList.remove('is-active'), 250);
        }
        const hdr = document.getElementById('appHeader');
        if (!hdr || !hdr.offsetWidth) return;
        if (this._hdrWave) { this._hdrWavePending = true; return; }
        const still = matchMedia('(prefers-reduced-motion: reduce)').matches;
        this._hdrWave = hdr.animate(still ? [{ opacity: 1 }, { opacity: 0 }]
            : [{ opacity: 1, transform: 'scaleX(0)' }, { opacity: 1, transform: 'scaleX(1)', offset: 0.7 }, { opacity: 0, transform: 'scaleX(1)' }],
            { duration: 600, easing: 'ease-out', pseudoElement: '::after' });
        this._hdrWave.onfinish = this._hdrWave.oncancel = () => {
            this._hdrWave = null;
            if (this._hdrWavePending) { this._hdrWavePending = false; this.pulseRadioActivity(); }
        };
    }
    // `fromUser`: only the tabs themselves pass it (index.html). It triggers the scroll to the moving
    // card: the mobile tab carries the marker but cannot hold its own button (no button in a button), so
    // it chains both gestures. Automatic calls (initial tab on load, after Save in openDashOrder()) pass
    // nothing and cause no surprise scroll.
    switchMobileTab(tab, fromUser) {
        this._mobileTab = this._wantTab = tab;
        this.initMobileSwipe();
        this.scrollMobileTab();
        this._markMobileTab(tab);
        // After switching: the target column must be displayed for its size to be measurable
        // (scrollToMovingCard reads getBoundingClientRect).
        if (fromUser && tab !== 'scenes') this.scrollToMovingCard(tab === 'devices' ? 'shade' : 'group');
    }
    _markMobileTab(tab) {
        get('tabGroups')?.classList.toggle('active', tab === 'groups');
        get('tabDevices')?.classList.toggle('active', tab === 'devices');
        get('tabScenes')?.classList.toggle('active', tab === 'scenes');
        get('dashboardContainer')?.classList.toggle('show-devices', tab === 'devices');
    }
    // Under 1000 px the Groups and Equipment columns sit side by side in a horizontally scrolling
    // container (main.css): the tab brings the column, swiping updates the tab.
    isMobileSwipe() { return matchMedia('(max-width: 1000px)').matches && !get('divHomePnl')?.classList.contains('dash-mlist'); }
    scrollMobileTab() {
        const c = get('dashboardContainer');
        if (!c || !this.isMobileSwipe()) return;
        const col = c.querySelector({ devices: '.column-shades', scenes: '.column-scenes' }[this._mobileTab] || '.column-groups');
        if (!col || col.offsetParent === null) return;
        const left = col.getBoundingClientRect().left - c.getBoundingClientRect().left + c.scrollLeft;
        c.scrollTo({ left, behavior: 'auto' });
    }
    initMobileSwipe() {
        const c = get('dashboardContainer');
        if (!c || c._swipeInit) return;
        c._swipeInit = true;
        const tabs = document.querySelector('#divHomePnl .mobile-tabs');
        let raf = 0, settle = 0;
        c.addEventListener('scroll', () => {
            if (!this.isMobileSwipe() || raf) return;
            raf = requestAnimationFrame(() => {
                raf = 0;
                const max = c.scrollWidth - c.clientWidth;
                const p = max > 0 ? c.scrollLeft / max : 0;
                if (tabs) tabs.style.setProperty('--tab-p', p.toFixed(3));
                // The most visible column becomes the active tab once the gesture settles.
                clearTimeout(settle);
                settle = setTimeout(() => {
                    const cl = c.getBoundingClientRect().left, dist = x => Math.abs(x.getBoundingClientRect().left - cl);
                    // Left the dashboard within the 90 ms: no column is visible any more.
                    const cols = [...c.querySelectorAll('.dashboard-column')].filter(x => x.offsetParent !== null);
                    if (!cols.length) return;
                    const col = cols.reduce((a, x) => dist(x) < dist(a) ? x : a);
                    const tab = col.classList.contains('column-scenes') ? 'scenes' : col.classList.contains('column-shades') ? 'devices' : 'groups';
                    if (tab === this._mobileTab) return;
                    this._mobileTab = this._wantTab = tab;
                    this._markMobileTab(tab);
                }, 90);
            });
        }, { passive: true });
        // Panel shown later, rotation, width change: the active tab's column stays in place, unanimated.
        if (typeof ResizeObserver === 'function') new ResizeObserver(() => this.scrollMobileTab()).observe(c);
    }
    dashFirstTab() {
        return { S: 'scenes', G: 'groups', E: 'devices' }[general.dashBlocks()[0]] || 'groups';
    }
    dashColsFit() {
        const c = get('dashboardContainer'), cs = c && getComputedStyle(c);
        if (!cs) return 1;
        return Math.max(1, Math.floor((c.clientWidth - parseFloat(cs.paddingLeft) - parseFloat(cs.paddingRight) + 28) / (320 + 28)));
    }
    layoutDash() {
        const pnl = get('divHomePnl'), c = get('dashboardContainer');
        if (!pnl || !c) return;
        const p = general._dashPrefs(), tabOf = { S: 'scenes', G: 'groups', E: 'devices' };
        const vis = general.dashBlocks({ S: pnl.classList.contains('has-scenes'), G: !pnl.classList.contains('no-groups'), E: !pnl.classList.contains('no-shades') });
        const rail = !!p.dashRail && vis.includes('S'), fit = this._dashFit = this.dashColsFit();
        let cols = dashCols(vis.filter(k => !(k === 'S' && rail)), p.dashDesk);
        const band = cols.length === 3 && fit === 2 ? cols.findIndex(col => col[0] === 'S') : -1;
        if (cols.length > fit && band < 0) cols = fit < 2 ? [cols.flat()] : [cols[0], cols.slice(1).flat()];
        if (!this._dashRO && typeof ResizeObserver === 'function') {
            this._dashRO = new ResizeObserver(() => { if (this.dashColsFit() !== this._dashFit) this.layoutDash(); });
            this._dashRO.observe(c.parentElement);
        }
        const sec = { S: c.querySelector('.column-scenes'), G: c.querySelector('.column-groups'), E: c.querySelector('.column-shades') };
        const tab = { S: get('tabScenes'), G: get('tabGroups'), E: get('tabDevices') };
        const w = [...c.querySelectorAll(':scope > .dash-col')];
        while (w.length < 3) {
            const d = document.createElement('div');
            d.className = 'dash-col';
            c.appendChild(d);
            w.push(d);
        }
        Object.keys(sec).forEach(k => {
            const i = vis.indexOf(k), into = w[Math.max(0, cols.findIndex(col => col.includes(k)))];
            if (sec[k].parentNode !== into) into.appendChild(sec[k]);
            sec[k].style.order = tab[k].style.order = i < 0 ? 9 : i;
            sec[k].classList.toggle('is-dash-off', i < 0);
            sec[k].classList.toggle('dash-last', i >= 0 && i === vis.length - 1);
            tab[k].classList.toggle('is-dash-off', i < 0);
        });
        w.forEach((d, i) => {
            d.classList.toggle('is-empty', !cols[i]?.length);
            d.classList.toggle('dash-band', i === band);
            d.style.order = i === band ? (band ? 1 : -1) : '';
        });
        const side = cols.filter((col, i) => col.length && i !== band), wideE = side.some(col => col.includes('E'));
        c.style.gridTemplateColumns = side.map(col => col.includes('E') || !wideE ? 'minmax(320px, 1fr)' : 'minmax(320px, min(400px, 25%))').join(' ');
        pnl.classList.toggle('dash-band-top', band === 0);
        pnl.classList.toggle('dash-rail', rail);
        pnl.classList.toggle('dash-cols', cols.filter(x => x.length).length > 1);
        pnl.classList.toggle('dash-one-tab', vis.length < 2);
        pnl.querySelector('.mobile-tabs')?.style.setProperty('--tab-n', Math.max(vis.length, 1));
        const show = [this._wantTab, ...vis.map(k => tabOf[k])].find(t => vis.some(k => tabOf[k] === t));
        if (show && show !== this._mobileTab) {
            this._mobileTab = show;
            this._markMobileTab(this._mobileTab);
            this.scrollMobileTab();
        }
    }
    _byName(a, b) {
        return (a.name || '').localeCompare(b.name || '', undefined, { sensitivity: 'base', numeric: true });
    }
    _dashSort(list) {
        return list.sort(general._dashOrder & 1 ? this._byName : (a, b) => a.sortOrder - b.sortOrder);
    }
    // Order and room of each item, laid out like Habitation: a row of rooms, then per room a row of
    // groups and one of devices. A badge only leaves its row for the row of the same kind in another
    // room, and then changes room.
    _dashOrderBody(az, fromHab, work) {
        const R = (id) => _rooms.find(r => r.roomId === id), G = (id) => (this.groups || []).find(g => g.groupId === id), S = (id) => (this.shades || []).find(s => s.shadeId === id), C = (id) => (this.scenes || []).find(x => x.id === id);
        const lock = az ? ' is-locked' : '';
        const icon = (s) => (this.shadeTypes.find(x => x.type === s.shadeType) || { indic: 'svg-indicRoller' }).indic;
        const badge = (kind, id, name, ic, off = kind !== 'room' && this.dashHidden(kind, id)) => {
            return `<span class="dord-badge${off ? ' is-off' : ''}" role="button" tabindex="0" data-kind="${kind}" data-id="${id}"><svg><use href="#${ic}"></use></svg><span>${escHtml(name)}</span>${off ? '<svg class="dord-off"><use href="#svg-eyeOff"></use></svg>' : ''}</span>`;
        };
        const row = (sec, rid, items, empty) => `<div class="dord-badges${lock}${items.length ? '' : ' is-empty'}" data-sec="${sec}" data-room="${rid}">${items.join('') || `<span class="dord-drop">${empty}</span>`}</div>`;
        const gs = (rid) => work.group.filter(id => work.gRoom.get(id) === rid).map(id => badge('group', id, G(id).name, 'svg-group'));
        const ss = (rid) => work.shade.filter(id => work.sRoom.get(id) === rid).map(id => badge('shade', id, S(id).name, icon(S(id))));
        const block = (rid, name, ic, inner) => `<div class="dord-block"><div class="dord-block-name"><svg><use href="#${ic}"></use></svg>${escHtml(name)}</div>${inner}</div>`;
        const hs = work.shade.filter(id => this.dashHidden('shade', id)).length, hg = work.group.filter(id => this.dashHidden('group', id)).length;
        const note = hs || hg ? `<p class="dord-note"><svg><use href="#svg-eyeOff"></use></svg><span>${tr('DASH_ORDER_HIDDEN').replace('{list}', [hs ? tr('N_DEVICES').replace('{n}', hs) : '', hg ? tr('N_GROUPS').replace('{n}', hg) : ''].filter(Boolean).join(' · '))}</span></p>` : '';
        const head = fromHab ? (az ? `<p class="dord-note"><svg><use href="#svg-info"></use></svg><span>${tr('DASH_ORDER_AZ_NOTE')}</span></p>` : '')
            : `<div class="gen-row"><span class="gen-row-text"><b>${tr('LIST_SORT')}</b><span>${tr(az ? 'DASH_ORDER_HINT_AZ' : 'DASH_ORDER_HINT_MANUAL')}</span></span><span class="gen-seg"><label><input type="radio" name="dordMode" value="0"${az ? '' : ' checked'}><span>${tr('SORT_MANUAL')}</span></label><label><input type="radio" name="dordMode" value="1"${az ? ' checked' : ''}><span>${tr('SORT_AZ')}</span></label></span></div>`;
        const house = gs(0);
        const scenes = fromHab || !work.scene.length ? '' : `<h3 class="dp-sec dord-sec" style="--cat: var(--cat-scene)">${tr('SUBTAB_SCENES')}<small>${work.scene.length}</small></h3>${row('scene', -1, work.scene.map(id => badge('scene', id, C(id).name, 'svg-scene', !C(id).dash)), '')}
        <p class="dord-note"><svg><use href="#svg-info"></use></svg><span>${tr('DASH_ORDER_HINT_SCENES')}</span></p>`;
        return `${head}${note}${scenes}
        <h3 class="dp-sec dord-sec" style="--cat: var(--cat-piece)">${tr('SUBTAB_ROOMS')}<small>${work.room.length}</small></h3>${row('room', -1, work.room.map(id => badge('room', id, R(id).name, 'svg-navRoom')), '')}
        <p class="dord-note"><svg><use href="#svg-info"></use></svg><span>${tr('DASH_ORDER_HINT_ROOMS')}</span></p>
        <div class="dord-blocks">
            ${house.length ? block(0, tr('DASH_HOUSE_ALL'), 'svg-navRoom', row('group', 0, house, '')) : ''}
            ${work.room.map(rid => block(rid, R(rid).name, 'svg-navRoom', row('group', rid, gs(rid), tr('DASH_ORDER_NO_GROUP')) + row('shade', rid, ss(rid), tr('DASH_ORDER_NO_DEVICE')))).join('')}
            ${block(0, tr('HAB_LOOSE'), 'svg-indicShutter', row('shade', 0, ss(0), tr('DASH_ORDER_DROP_LOOSE')))}
        </div>`;
    }
    // From Habitation (fromHab): the order only, titled 'Reorganize'. From the dashboard: both tabs,
    // with the dashboard's own sort and display settings.
    openDashOrder(tab = 'order', opts = {}) {
        if (get('divDashOrder')) return;
        const fromHab = !!opts.fromHab;
        const so = (list, key) => list.slice().sort((a, b) => a.sortOrder - b.sortOrder).map(x => x[key]);
        const known = (id) => _rooms.some(r => r.roomId === id && id !== 0) ? id : 0;
        const work = {
            room: so(_rooms.filter(r => r.roomId !== 0), 'roomId'), group: so(this.groups || [], 'groupId'), shade: so(this.shades || [], 'shadeId'),
            gRoom: new Map((this.groups || []).map(g => [g.groupId, known(g.roomId)])), sRoom: new Map((this.shades || []).map(s => [s.shadeId, known(s.roomId)])),
            scene: (this.scenes || []).slice().sort((a, b) => a.sortOrder - b.sortOrder || this._byName(a, b)).map(x => x.id)
        };
        const scene0 = work.scene.join();
        const saved = general._dashOrder || 0;
        let az = !!(saved & 1), flat = !!(saved & 2), dirty = false, prefsDirty = false;
        const div = document.createElement('div');
        div.id = 'divDashOrder';
        div.className = 'modal-overlay genmod-overlay';
        div.innerHTML = `<div class="message-content genmod-window">${genModalShell({
            id: 'dashOrder', icon: fromHab ? 'svg-list' : 'svg-dashboard', skin: 'fw', titleKey: fromHab ? 'BT_REORGANIZE' : 'DASH_PERSO_TITLE', descKey: fromHab ? 'DASH_REORG_DESC' : 'DASH_PERSO_DESC',
            stateKey: fromHab ? '' : tr('DASHB_PREFS_PREVIEW'), stateValue: '', sectionKey: '', hintKey: '', footId: 'dashOrderFoot',
            bodyHtml: `<div class="dord-pane" data-pane="order"></div>${fromHab ? '' : `<div class="dord-pane" data-pane="display">${general.dashPrefsBody(flat)}</div>`}`
        })}</div>`;
        if (fromHab) div.querySelector('.genmod-state').innerHTML = `<p class="dord-legend">${tr('DASH_REORG_LEGEND')}</p>`;
        else div.querySelector('.genmod-state-val').outerHTML = general.dashPrefsPreviewHtml();
        div.querySelector('.genmod-head-title').outerHTML = fromHab ? `<span class="genmod-head-title">${tr('TAB_HABITATION')}</span>`
            : `<div class="dord-tabs" role="tablist">${[['order', 'DASH_TAB_ORDER'], ['display', 'CARD_DISPLAY']].map(([t, k]) => `<button type="button" class="dord-tab" role="tab" data-tab="${t}">${tr(k)}</button>`).join('')}</div>`;
        const show = (t) => {
            div.querySelectorAll('.dord-tab').forEach(b => b.setAttribute('aria-selected', String(b.dataset.tab === t)));
            div.querySelectorAll('.dord-pane').forEach(p => { p.hidden = p.dataset.pane !== t; });
        };
        show(fromHab ? 'order' : tab);
        if (!fromHab) {
            div._dash = general.dashPrefsState();
            general.dashPrefsPreview(div);
        }
        div.querySelector('#dashOrderFoot').innerHTML = `<button type="button" class="gen-btn" data-genmod-close>${tr('BT_CANCEL')}</button>
            <button type="button" class="gen-btn gen-btn-primary dord-save" disabled><svg><use href="#svg-save"></use></svg><span>${tr('BT_SAVE')}</span></button>`;
        const body = div.querySelector('[data-pane="order"]'), save = div.querySelector('.dord-save');
        const value = () => (az ? 1 : 0) | (flat ? 2 : 0) | (div._dash ? div._dash.hide : saved & 28);
        const state = () => { save.disabled = !dirty && !prefsDirty && value() === saved; };
        const render = () => { body.innerHTML = this._dashOrderBody(az, fromHab, work); };
        const listOf = { room: 'room', group: 'group', shade: 'shade', scene: 'scene' };
        // The touched rows give the new order; their items take back their own slots in the global list,
        // the rest does not move.
        const commit = (rows, moved) => {
            if (!rows.length && !moved) return render();
            rows.forEach(r => {
                const list = listOf[r.dataset.sec];
                const ids = [...r.querySelectorAll(':scope > .dord-badge')].map(b => parseInt(b.dataset.id, 10));
                const set = new Set(ids);
                let k = 0;
                work[list] = work[list].map(id => set.has(id) ? ids[k++] : id);
            });
            if (moved) (moved.kind === 'group' ? work.gRoom : work.sRoom).set(moved.id, moved.room);
            dirty = true;
            render();
            state();
            if (moved) this._dashOrderToast(div, moved);
        };
        render();
        this._bindDashOrderDrag(body, div, {
            drop: (rows, moved) => commit(rows, moved),
            refuse: (sec) => this._dashOrderToast(div, { refuse: sec }),
            menu: (el) => this._dashOrderMenu(div, el, work, (rows, moved) => commit(rows, moved))
        });
        div.addEventListener('change', (e) => {
            if (e.target.name === 'dordMode') { az = e.target.value === '1'; render(); }
            else if (e.target.id === 'cbDordRooms') {
                flat = !e.target.checked;
                e.target.closest('.gen-row').querySelector('.gen-row-text > span').textContent = tr(flat ? 'DASH_ORDER_BY_ROOM_OFF' : 'DASH_ORDER_BY_ROOM_ON');
            }
            else {
                prefsDirty = true;
                if (e.target.closest('.dp-dispo')) general.dashPrefsPreview(div, e);
            }
            state();
        });
        div.addEventListener('input', (e) => { if (e.target.id === 'inpHomeName') { prefsDirty = true; state(); } });
        div.addEventListener('pointerdown', (e) => { if (div._dash) general.dashBlkDrag(div, e, () => { prefsDirty = true; state(); }); });
        div.onclick = (e) => {
            if (!e.target.closest('.dord-menu, .dord-badge')) div.querySelector('.dord-menu')?.remove();
            if (div._dash && general.dashPrefsClick(div, e)) {
                prefsDirty = true;
                return state();
            }
            const t = e.target.closest('.dord-tab');
            if (t) show(t.dataset.tab);
            else if (e.target.closest('[data-genmod-close]')) requestCloseOverlay(div);
        };
        save.onclick = () => {
            const fail = (err) => { ui.serviceError(err); this._cfgRefresh('room'); };
            const done = () => {
                general._dashOrder = value();
                if (general._lastSettings) general._lastSettings.dashOrder = value();
                this._cfgRefresh('room');
                clearDirty(div);
                closeOverlay(div);
            };
            const setOrder = (list, key, order) => order.forEach((id, n) => { const it = list.find(x => x[key] === id); if (it) it.sortOrder = n; });
            // Room changed: same write as the room window (/saveShade, /saveGroup).
            const moves = [...(this.shades || []).filter(s => known(s.roomId) !== work.sRoom.get(s.shadeId)).map(s => ['/saveShade', { shadeId: s.shadeId, roomId: work.sRoom.get(s.shadeId) }, () => { s.roomId = work.sRoom.get(s.shadeId); }]),
                ...(this.groups || []).filter(g => known(g.roomId) !== work.gRoom.get(g.groupId)).map(g => ['/saveGroup', { groupId: g.groupId, roomId: work.gRoom.get(g.groupId) }, () => { g.roomId = work.gRoom.get(g.groupId); }])];
            const steps = dirty ? [...moves,
                ['/roomSortOrder', work.room, () => setOrder(_rooms, 'roomId', work.room)],
                ['/groupSortOrder', work.group, () => setOrder(this.groups || [], 'groupId', work.group)],
                ['/shadeSortOrder', work.shade, () => setOrder(this.shades || [], 'shadeId', work.shade)],
                ...(work.scene.join() === scene0 ? [] : [['/sceneSortOrder', work.scene, () => { setOrder(this.scenes, 'id', work.scene); this.renderDashScenes(); }]])
            ] : [];
            if (prefsDirty) {
                const prefs = general.dashPrefsPayload(div);
                steps.push(['/setgeneral', Object.assign({ dashOrder: value() }, prefs), () => {
                    general._dashOrder = value();
                    general.dashPrefsSaved(prefs);
                    this.renderDashScenes();
                }]);
            }
            else if (value() !== saved) steps.push(['/setgeneral', { dashOrder: value() }, () => { }]);
            const next = () => {
                const s = steps.shift();
                if (!s) return done();
                putJSONSync(s[0], s[1], (err) => { if (err) return fail(err); s[2](); next(); });
            };
            next();
        };
        get('divContainer').appendChild(div);
        shOverlay(div);
        watchDirty(div);
    }
    _dashOrderToast(div, o) {
        let t = div.querySelector('.dord-toast');
        if (!t) { t = document.createElement('div'); t.className = 'dord-toast'; div.querySelector('.genmod-main').appendChild(t); }
        const name = (id, list) => ((list || []).find(x => (x.shadeId ?? x.groupId) === id) || {}).name || '';
        const room = (rid) => rid ? (_rooms.find(r => r.roomId === rid) || {}).name : '';
        if (o.refuse) t.textContent = tr({ room: 'DASH_ORDER_NO_ROOMS', group: 'DASH_ORDER_NO_GROUPS', shade: 'DASH_ORDER_NO_SHADES', scene: 'DASH_ORDER_NO_SCENES' }[o.refuse]);
        else if (o.kind === 'group') t.textContent = tr('DASH_ORDER_MOVED_GROUP').replace('{NAME}', name(o.id, this.groups)).replace('{ROOM}', room(o.room) || tr('DASH_HOUSE_ALL'));
        else {
            const gs = (this.groups || []).filter(g => (g.linkedShades || []).some(l => l.shadeId === o.id)).map(g => tr('QUOTED_NAME').replace('{NAME}', g.name));
            t.textContent = tr('DASH_ORDER_MOVED_SHADE').replace('{NAME}', name(o.id, this.shades)).replace('{ROOM}', room(o.room) || tr('HAB_LOOSE'))
                + (gs.length ? ' ' + tr('DASH_ORDER_STILL_IN').replace('{GROUPS}', gs.join(', ')) : '');
        }
        t.classList.add('show');
        clearTimeout(t._h);
        t._h = setTimeout(() => t.classList.remove('show'), 4500);
    }
    // Tapping a badge: move it first, last, earlier, later, or to another room, without dragging.
    _dashOrderMenu(div, el, work, done) {
        div.querySelector('.dord-menu')?.remove();
        document.querySelector('body > .dord-menu')?.remove();
        const row = el.parentNode, sibs = [...row.querySelectorAll(':scope > .dord-badge')], i = sibs.indexOf(el);
        const kind = el.dataset.kind, id = parseInt(el.dataset.id, 10);
        const cur = kind === 'room' ? null : (kind === 'group' ? work.gRoom : work.sRoom).get(id);
        const dest = (r) => r ? escHtml((_rooms.find(x => x.roomId === r) || {}).name) : tr(kind === 'group' ? 'DASH_HOUSE_ALL' : 'HAB_LOOSE');
        const m = document.createElement('div');
        m.className = 'dord-menu';
        m.innerHTML = `<b>${escHtml(el.textContent.trim())}</b>
            <div class="dord-menu-row"><button class="btn" type="button" data-m="first"${i <= 0 ? ' disabled' : ''}>${tr('DASH_ORDER_FIRST')}</button><button class="btn" type="button" data-m="last"${i >= sibs.length - 1 ? ' disabled' : ''}>${tr('DASH_ORDER_LAST')}</button></div>
            <div class="dord-menu-row"><button class="btn" type="button" data-m="up"${i <= 0 ? ' disabled' : ''}>${tr('DASH_ORDER_BEFORE')}</button><button class="btn" type="button" data-m="down"${i >= sibs.length - 1 ? ' disabled' : ''}>${tr('DASH_ORDER_AFTER')}</button></div>
            ${kind === 'room' || kind === 'scene' ? '' : `<div class="dord-menu-sec">${tr('DASH_ORDER_MOVE_TO')}</div>${[...work.room, 0].map(r => `<button class="btn" type="button" data-m="to" data-room="${r}"${r === cur ? ' disabled' : ''}><svg><use href="#svg-navRoom"></use></svg>${dest(r)}</button>`).join('')}`}
            <button type="button" class="dord-menu-close" data-m="close">${tr('BT_CANCEL')}</button>`;
        if (innerWidth < 768) { m.classList.add('is-sheet'); document.body.appendChild(m); }
        else {
            const win = div.querySelector('.genmod-window');
            win.appendChild(m);
            const wb = win.getBoundingClientRect(), pb = el.getBoundingClientRect();
            m.style.left = Math.max(8, Math.min(pb.left - wb.left, wb.width - m.offsetWidth - 8)) + 'px';
            let top = pb.bottom - wb.top + 6;
            if (top + m.offsetHeight > wb.height - 8) top = Math.max(8, pb.top - wb.top - m.offsetHeight - 6);
            m.style.top = top + 'px';
        }
        m.addEventListener('click', (e) => {
            const b = e.target.closest('button[data-m]');
            if (!b || b.disabled) return;
            m.remove();
            const a = b.dataset.m;
            if (a === 'close') return;
            if (a === 'to') return done([], { kind, id, room: parseInt(b.dataset.room, 10) });
            if (a === 'first') row.insertBefore(el, sibs[0]);
            if (a === 'last') row.appendChild(el);
            if (a === 'up') row.insertBefore(el, sibs[i - 1]);
            if (a === 'down') row.insertBefore(el, sibs[i + 1].nextSibling);
            done([row]);
        });
    }
    // Drag: the badge follows the pointer in any row of the same kind; elsewhere the hovered row shows
    // a refusal. Near the edge the list scrolls by itself. A tap without dragging opens the menu.
    _bindDashOrderDrag(body, div, on) {
        let st = null;
        body.addEventListener('contextmenu', (e) => { if (e.target.closest('.dord-badge')) e.preventDefault(); });
        body.addEventListener('touchmove', (e) => { if (st?.live && e.cancelable) e.preventDefault(); }, { passive: false });
        body.addEventListener('keydown', (e) => { const b = e.target.closest('.dord-badges:not(.is-locked) .dord-badge'); if (b && (e.key === 'Enter' || e.key === ' ')) { e.preventDefault(); on.menu(b); } });
        body.addEventListener('pointerdown', (e) => {
            const el = e.target.closest('.dord-badges:not(.is-locked) .dord-badge');
            if (!el || st || (e.pointerType === 'mouse' && e.button !== 0)) return;
            if (e.pointerType === 'mouse') e.preventDefault();
            const r = el.getBoundingClientRect();
            st = { el, home: el.parentNode, row: el.parentNode, sec: el.parentNode.dataset.sec, x: e.clientX, y: e.clientY, x0: e.clientX, y0: e.clientY, gx: e.clientX - r.left, gy: e.clientY - r.top, pid: e.pointerId, live: false, no: null };
            const clear = () => body.querySelectorAll('.is-active, .is-no').forEach(n => n.classList.remove('is-active', 'is-no'));
            const place = () => {
                const { x, y } = st;
                st.ghost.style.transform = `translate(${x - st.gx}px, ${y - st.gy}px)`;
                clear();
                st.no = null;
                const row = document.elementFromPoint(x, y)?.closest('.dord-badges');
                if (!row || !body.contains(row)) return st.row.classList.add('is-active');
                if (row.dataset.sec !== st.sec) { row.classList.add('is-no'); st.no = st.sec; return; }
                if (row !== st.row) { row.querySelector('.dord-drop')?.remove(); st.row = row; }
                row.classList.add('is-active');
                const sibs = [...row.querySelectorAll(':scope > .dord-badge')].filter(c => c !== el);
                const hit = sibs.find(c => { const b = c.getBoundingClientRect(); return x >= b.left && x <= b.right && y >= b.top && y <= b.bottom; });
                if (hit) return row.insertBefore(el, (el.parentNode === row && el.compareDocumentPosition(hit) & Node.DOCUMENT_POSITION_FOLLOWING) ? hit.nextSibling : hit);
                const last = sibs[sibs.length - 1], lb = last && last.getBoundingClientRect();
                if ((!last || y > lb.bottom || (y >= lb.top && x > lb.right)) && el !== row.lastElementChild) row.appendChild(el);
            };
            const scroller = body.closest('.genmod-body') || document.scrollingElement;
            const autoScroll = () => {
                if (!st || !st.live) return;
                const b = scroller.getBoundingClientRect(), edge = 56;
                const dy = st.y < b.top + edge ? -(b.top + edge - st.y) : st.y > b.bottom - edge ? st.y - (b.bottom - edge) : 0;
                if (dy) { scroller.scrollTop += Math.max(-16, Math.min(16, dy / 3)); place(); }
                st.raf = requestAnimationFrame(autoScroll);
            };
            const lift = () => {
                div.querySelector('.dord-menu')?.remove();
                st.live = true;
                st.ghost = el.cloneNode(true);
                st.ghost.classList.add('dord-ghost');
                st.ghost.style.width = r.width + 'px';
                document.body.appendChild(st.ghost);
                el.classList.add('is-hole');
                if (navigator.vibrate) navigator.vibrate(15);
                place();
                autoScroll();
            };
            const off = () => {
                clearTimeout(st.timer);
                cancelAnimationFrame(st.raf);
                window.removeEventListener('pointermove', move);
                window.removeEventListener('pointerup', up);
                window.removeEventListener('pointercancel', up);
            };
            const move = (ev) => {
                if (ev.pointerId !== st.pid) return;
                st.x = ev.clientX; st.y = ev.clientY;
                if (st.live) return place();
                const d = Math.hypot(ev.clientX - st.x0, ev.clientY - st.y0);
                if (e.pointerType === 'mouse' && d > 4) lift();
                else if (e.pointerType !== 'mouse' && d > 8) { off(); st = null; }
            };
            const up = (ev) => {
                if (ev.pointerId !== st.pid) return;
                off();
                if (st.live) {
                    st.ghost.remove();
                    el.classList.remove('is-hole');
                    clear();
                    if (st.no) { on.drop([]); on.refuse(st.no); }
                    else if (st.row !== st.home) on.drop([st.row], { kind: el.dataset.kind, id: parseInt(el.dataset.id, 10), room: parseInt(st.row.dataset.room, 10) });
                    else on.drop([st.row]);
                } else if (ev.type === 'pointerup') on.menu(el);
                st = null;
            };
            window.addEventListener('pointermove', move);
            window.addEventListener('pointerup', up);
            window.addEventListener('pointercancel', up);
            if (e.pointerType !== 'mouse') st.timer = setTimeout(() => { if (st && !st.live) lift(); }, 300);
        });
    }
    // Links a listener or a repeater from the frame received during its waiting screen. Linking a
    // remote to a device goes through shadeSetup.onFrame.
    _handleLinkFrame(frame) {
        if (get('divLinkListener')) { this._handleListenerFrame(frame); return; }
        if (get('divLinkRepeater')) this._handleRepeaterFrame(frame);
    }
    // Live refresh of the signal badge of a linked remote shown in the remotes window, from the frame
    // RSSI: no server round trip.
    _updateLiveRemoteSignal(frame) {
        document.querySelectorAll(`#divShadeSetup .tw-rt[data-remoteaddress="${frame.address}"], #divShadeRemotes .cfg-tile[data-remoteaddress="${frame.address}"]`).forEach(row => {
            const signalEl = row.querySelector('.linkedRemote-signal');
            if (signalEl) signalEl.outerHTML = this.remoteSignalHtml(frame.rssi, frame.address);
        });
        if (typeof shadeSetup !== 'undefined') shadeSetup.onRemoteHeard(frame);
    }
    procRemoteFrame(frame) {
        this.wizOnFrame(frame);
        if (typeof shadeSetup !== 'undefined') shadeSetup.onFrame(frame);
        const dt = new Date();
        frame.time = `${dt.getHours().fmt('00')}:${dt.getMinutes().fmt('00')}:${dt.getSeconds().fmt('00')}.${dt.getMilliseconds().fmt('000')}`;

        const spanRssi = get('spanRssi');
        if (spanRssi) spanRssi.innerHTML = frame.rssi;
        const spanCount = get('spanFrameCount');
        if (spanCount) spanCount.innerHTML = parseInt(spanCount.innerHTML || 0, 10) + 1;
        const sum = get('rdcHeroSum');
        if (sum && spanCount) sum.textContent = `${spanCount.innerHTML} · ${frame.rssi} ${tr('UNIT_DBM')}`;
        const spanLast = get('spanRadioLastFrame');
        if (spanLast) {
            const known = this.frameAddressName(frame.address);
            spanLast.textContent = `${frame.time.slice(0, 8)} · ${known ? known.name : frame.address} · ${frame.command || '?'}`;
        }

        this._handleLinkFrame(frame);
        this._updateLiveRemoteSignal(frame);
        this._onRepeaterFrame(frame);

        this.frames.push(frame);
        this.frameCount++;
        while (this.frames.length > this.frameLimit) {
            this.frames.shift();
            this.frameBaseSeq++;
        }
        const now = Date.now();
        this.frameStamps.push(now);
        while (this.frameStamps.length && this.frameStamps[0] < now - 60000) this.frameStamps.shift();

        if (!this.isFrameLogVisible()) {
            this.frameLogStale = true;
            return;
        }
        this.updateFrameLogStatus();
        if (this.frameLogPaused) return;
        this.renderFrameSources();
        const list = get('divFrames');
        if (!list) return;
        if (this.frameMatches(frame)) {
            this.ensureFrameLogBound();
            list.insertAdjacentHTML('afterbegin', this.frameRowHtml(frame, this.frameBaseSeq + this.frames.length - 1, true));
            while (list.children.length > this.frameLimit) list.lastElementChild.remove();
            if (list.children.length === 1) this.updateFrameLogEmptyState();
        }
        else if (this.frames.length === 1) this.updateFrameLogEmptyState();
    }
    isFrameLogVisible() {
        return this.frameLogVisible;
    }
    // The log is tab 3 of Radio: rendered only when both the page AND the tab are shown.
    syncFrameLogVisible() {
        if (currentLeafId === 'divTransceiverSettings' && this._radioTabs && this._radioTabs.current() === 3) this.showFrameLog();
        else this.frameLogVisible = false;
    }
    showFrameLog() {
        this.frameLogVisible = true;
        const lim = get('spanLogLimit');
        if (lim) lim.textContent = this.frameLimit;
        this.ensureFrameLogBound();
        if (this.frameLogStale) {
            this.frameLogStale = false;
            this.renderFrameLog();
        }
        else {
            this.updateFrameLogStatus();
            this.updateFrameLogEmptyState();
            this.renderFrameSources();
        }
        this.startFrameRateTimer();
    }
    ensureFrameLogBound() {
        if (this.frameLogBound) return;
        const list = get('divFrames');
        if (!list) return;
        list.addEventListener('click', (evt) => {
            const row = evt.target.closest('.frame-row');
            if (row) this.toggleFrameDetails(row);
        });
        const sources = get('divLogSources');
        if (sources) sources.addEventListener('click', (evt) => {
            const btn = evt.target.closest('button');
            if (!btn) return;
            const addr = btn.dataset.addr;
            this.setFrameFilter(!addr || this.frameFilter === addr ? '' : addr);
        });
        this.frameLogBound = true;
    }
    startFrameRateTimer() {
        if (this.frameRateTimer) return;
        this.frameRateTimer = setInterval(() => {
            if (!this.isFrameLogVisible()) {
                clearInterval(this.frameRateTimer);
                this.frameRateTimer = null;
                return;
            }
            const now = Date.now();
            while (this.frameStamps.length && this.frameStamps[0] < now - 60000) this.frameStamps.shift();
            this.updateFrameLogStatus();
        }, 2000);
    }
    frameBySeq(seq) {
        const idx = seq - this.frameBaseSeq;
        return (idx >= 0 && idx < this.frames.length) ? this.frames[idx] : null;
    }
    frameMatches(frame) {
        if (this.frameValidOnly && !frame.valid) return false;
        if (!this.frameFilter) return true;
        const known = this.frameAddressName(frame.address);
        const hay = [frame.address, frame.command, frame.rcode, frame.encKey, known ? known.name : ''].join(' ').toLowerCase();
        return hay.indexOf(this.frameFilter) >= 0;
    }
    frameAddressName(address) {
        const addr = Number(address);
        for (const shade of (this.shades || [])) {
            if (Number(shade.remoteAddress) === addr) return { name: shade.name, own: true };
            const r = (shade.linkedRemotes || []).find(x => Number(x.remoteAddress) === addr);
            if (r) return { name: r.name ? `${r.name} · ${shade.name}` : shade.name, own: false };
        }
        const group = (this.groups || []).find(g => Number(g.remoteAddress) === addr);
        if (group) return { name: group.name, own: true };
        const listener = (this.listeners || []).find(l => Number(l.address) === addr);
        return listener ? { name: listener.name || String(listener.address), own: false } : null;
    }
    frameProtoLabel(proto) {
        return proto === 1 ? 'RTW' : proto === 2 ? 'RTV' : 'RTS';
    }
    frameCommandIcon(command) {
        switch (String(command || '').toLowerCase()) {
            case 'up':
            case 'step up':
                return 'svg-up';
            case 'down':
            case 'step down':
                return 'svg-down';
            case 'my':
                return 'svg-my';
            case 'my+up':
            case 'my+down':
            case 'my+up+down':
            case 'up+down':
            case 'toggle':
                return 'svg-toggle';
            case 'prog':
                return 'svg-pair';
            case 'sun flag':
                return 'vr-sunflag-o';
            case 'flag':
                return 'vr-sunflag-c';
            case 'sensor':
                return 'svg-sensorlight';
            case 'favorite':
                return 'svg-favori';
            case 'stop':
                return 'svg-stop';
            default:
                return 'svg-wave';
        }
    }
    rssiLevel(rssi) {
        if (typeof rssi !== 'number' || rssi <= -128) return 'unknown';
        return rssi > -70 ? 'good' : rssi > -85 ? 'medium' : 'bad';
    }
    frameRowHtml(frame, seq, isNew) {
        const known = this.frameAddressName(frame.address);
        const step = frame.stepSize ? `<sup>${escHtml(frame.stepSize)}</sup>` : '';
        const badge = frame.valid ? '' : `<span class="frame-badge-invalid">${tr('LOG_INVALID')}</span>`;
        const name = known
            ? `<span class="frame-addr-name${known.own ? ' is-own' : ''}">${escHtml(known.name)}</span>`
            : `<span class="frame-addr-name is-unknown">${tr('LOG_UNKNOWN')}</span>`;
        return `<div class="frame-row${isNew ? ' frame-row-new' : ''}" data-seq="${seq}" data-valid="${frame.valid}">
            <div class="frame-main">
                <span class="frame-cell frame-time" data-label="${escAttr(tr('RADIO_TIME'))}">${escHtml(frame.time)}</span>
                <span class="frame-cell frame-cmd" data-label="${escAttr(tr('RADIO_COMMAND'))}"><svg class="frame-cmd-icon"><use href="#${this.frameCommandIcon(frame.command)}"></use></svg><span class="frame-cmd-text">${escHtml(frame.command)}${step}</span>${badge}</span>
                <span class="frame-cell frame-addr" data-label="${escAttr(tr('RADIO_ADDRESS'))}"><span class="frame-addr-value">${escHtml(frame.address)}</span>${name}</span>
                <span class="frame-cell frame-rssi sig-${this.rssiLevel(frame.rssi)}" data-label="${escAttr(tr('SCANFREQ_RSSI'))}">${escHtml(frame.rssi)}<em>${tr('UNIT_DBM')}</em></span>
                <span class="frame-cell frame-key" data-label="${escAttr(tr('RADIO_KEY'))}">${escHtml(frame.encKey)}</span>
                <span class="frame-cell frame-code" data-label="${escAttr(tr('RADIO_CODE'))}">${escHtml(frame.rcode)}</span>
                <span class="frame-cell frame-bits" data-label="${escAttr(tr('RADIO_BITS'))}">${escHtml(frame.bits)}<em>${this.frameProtoLabel(frame.proto)}</em></span>
                <span class="frame-cell frame-toggle"><svg><use href="#svg-arrowDown"></use></svg></span>
            </div>
            <div class="frame-details"></div>
        </div>`;
    }
    frameDetailsHtml(frame) {
        const pulses = Array.isArray(frame.pulses) ? frame.pulses : [];
        const duration = pulses.reduce((sum, p) => sum + p, 0) / 1000;
        const items = [
            [tr('PROTOCOL'), this.frameProtoLabel(frame.proto)],
            [tr('LOG_SYNC'), frame.sync],
            [tr('IS_DURATION'), `${duration.toFixed(1)} ms`]
        ];
        const grid = items.map(([label, value]) =>
            `<div class="frame-detail-item"><span class="frame-detail-label">${escHtml(label)}</span><span class="frame-detail-value">${escHtml(value)}</span></div>`).join('');
        return `<div class="frame-detail-grid">${grid}</div>
        <div class="frame-pulses-block">
            <div class="frame-pulses-head"><span>${tr('LOG_PULSES')}</span><span class="frame-pulses-count">${pulses.length}</span></div>
            <div class="frame-pulses">${escHtml(pulses.join(', '))}</div>
        </div>`;
    }
    toggleFrameDetails(row) {
        const box = row.querySelector('.frame-details');
        if (!box) return;
        const open = row.classList.toggle('expanded');
        if (!open) {
            box.innerHTML = '';
            return;
        }
        const frame = this.frameBySeq(parseInt(row.dataset.seq, 10));
        box.innerHTML = frame ? this.frameDetailsHtml(frame) : '';
    }
    renderFrameLog() {
        const list = get('divFrames');
        if (!list) return;
        this.ensureFrameLogBound();
        let html = '';
        for (let i = this.frames.length - 1; i >= 0; i--) {
            if (this.frameMatches(this.frames[i])) html += this.frameRowHtml(this.frames[i], this.frameBaseSeq + i, false);
        }
        list.innerHTML = html;
        this.updateFrameLogStatus();
        this.updateFrameLogEmptyState();
        this.renderFrameSources();
    }
    renderFrameSources() {
        const box = get('divLogSources');
        if (!box) return;
        const seen = new Map();
        for (const f of this.frames) {
            const e = seen.get(f.address) || { address: f.address, count: 0 };
            e.count++;
            e.rssi = f.rssi;
            e.time = f.time;
            seen.set(f.address, e);
        }
        if (!seen.size) {
            box.innerHTML = `<p class="lg-src-empty">${tr('LOG_SRC_EMPTY')}</p>`;
            return;
        }
        const rows = [...seen.values()].sort((a, b) => b.count - a.count).map(e => {
            const known = this.frameAddressName(e.address);
            const on = this.frameFilter === String(e.address);
            const kind = known ? `${tr(known.own ? 'LOG_SRC_OWN' : 'LOG_SRC_LINKED')} · ` : '';
            return `<button type="button" class="lg-src-item${on ? ' on' : ''}${known ? '' : ' unk'}" data-addr="${escAttr(e.address)}">
                <svg><use href="#svg-remote"></use></svg>
                <div><b>${known ? escHtml(known.name) : tr('LOG_UNKNOWN')}</b><small>${kind}${escHtml(e.address)}</small><small>${e.count} ${tr('LOG_FRAMES')} · ${escHtml(String(e.time).slice(0, 8))}</small></div>
                <span class="lg-sig sig-${this.rssiLevel(e.rssi)}">${escHtml(e.rssi)}<em>${tr('UNIT_DBM')}</em></span>
            </button>`;
        }).join('');
        box.innerHTML = rows + (this.frameFilter ? `<button type="button" class="lg-src-all">${tr('LOG_SRC_ALL')}</button>` : '');
    }
    updateFrameLogStatus() {
        const count = get('spanLogCount');
        if (count) count.textContent = this.frameCount;
        const rate = get('spanLogRate');
        if (rate) rate.textContent = this.frameStamps.length;
        const last = this.frames.length ? this.frames[this.frames.length - 1] : null;
        const rssi = get('spanLogRssi');
        if (rssi) {
            rssi.textContent = last ? last.rssi : '--';
            rssi.className = `sig-${last ? this.rssiLevel(last.rssi) : 'unknown'}`;
        }
        const state = get('divLogLiveState');
        const text = get('spanLogLiveText');
        if (state && text) {
            const online = (typeof sockIsOpen === 'undefined') || sockIsOpen;
            const mode = this.frameLogPaused ? 'paused' : online ? 'live' : 'offline';
            const key = mode === 'paused' ? 'LOG_PAUSED' : mode === 'offline' ? 'LOG_OFFLINE' : 'LOG_LIVE';
            state.dataset.state = mode;
            text.setAttribute('tr', key);
            text.textContent = tr(key);
        }
    }
    updateFrameLogEmptyState() {
        const list = get('divFrames');
        const empty = get('divFramesEmpty');
        if (!list || !empty) return;
        const shown = list.children.length;
        list.style.display = shown ? '' : 'none';
        empty.style.display = shown ? 'none' : '';
        if (shown) return;
        const titleKey = this.frames.length ? 'LOG_NOMATCH_TITLE' : 'LOG_EMPTY_TITLE';
        const descKey = this.frames.length ? 'LOG_NOMATCH_DESC' : 'LOG_EMPTY_DESC';
        const title = get('spanFramesEmptyTitle');
        const desc = get('spanFramesEmptyDesc');
        if (title) {
            title.setAttribute('tr', titleKey);
            title.textContent = tr(titleKey);
        }
        if (desc) {
            desc.setAttribute('tr', descKey);
            desc.textContent = tr(descKey);
        }
    }
    setFrameFilter(value) {
        const raw = String(value || '');
        this.frameFilter = raw.trim().toLowerCase();
        const fld = get('fldLogFilter');
        if (fld && fld.value !== raw) fld.value = raw;
        this.renderFrameLog();
    }
    toggleFrameValidOnly() {
        this.frameValidOnly = !this.frameValidOnly;
        const btn = get('btnLogValidOnly');
        if (btn) btn.setAttribute('aria-pressed', this.frameValidOnly);
        this.renderFrameLog();
    }
    revealTxTest() {
        const tile = get('divTxTest');
        if (!tile || !tile.hidden) return;
        this.openRadioTab(3);
        tile.hidden = false;
        ui.toast(tr('MSG_TXTEST_SHOWN'));
        if (window.innerWidth < 1000) tile.scrollIntoView({ behavior: 'smooth', block: 'center' });
    }
    txTestAddress() {
        const fld = get('fldTxTestAddr'), v = fld.value.trim();
        const n = /^0x[0-9a-f]{1,6}$/i.test(v) ? parseInt(v, 16) : /^\d{1,8}$/.test(v) ? parseInt(v, 10) : 0;
        const ok = n > 0 && n <= 0xFFFFFF;
        fld.closest('.gen-input-box').classList.toggle('is-invalid', !ok);
        return ok ? n : 0;
    }
    resetTxTest() {
        const fld = get('fldTxTestAddr');
        fld.value = fld.defaultValue;
        this.txTestAddress();
    }
    sendTxTest(count) {
        const address = this.txTestAddress();
        if (!address || this._txTestBusy || !this.radioPrete()) return;
        const first = 1 + Math.floor(Math.random() * (65535 - count));
        const dt = new Date(), time = `${dt.getHours().fmt('00')}:${dt.getMinutes().fmt('00')}:${dt.getSeconds().fmt('00')}`;
        const addr = `${address} (0x${address.toString(16).toUpperCase().padStart(6, '0')})`;
        const btns = [get('btnTxTestOne'), get('btnTxTestSeries')];
        const result = get('pTxTestResult');
        this._txTestBusy = true;
        btns.forEach(b => b.disabled = true);
        let sent = 0;
        const next = () => putJSON('/sendRemoteCommand', { address, command: 'My', rcode: first + sent, repeats: 1 }, (err) => {
            if (!err && ++sent < count) return setTimeout(next, 1500);
            this._txTestBusy = false;
            btns.forEach(b => b.disabled = false);
            if (err) ui.serviceError(err);
            if (!sent) return;
            result.textContent = (sent === 1
                ? tr('LOG_TX_SENT').replace('{code}', first)
                : tr('LOG_TX_SENT_SERIES').replace('{n}', sent).replace('{first}', first).replace('{last}', first + sent - 1))
                .replace('{time}', time).replace('{addr}', addr);
            result.hidden = false;
        });
        next();
    }
    toggleFrameLogPause() {
        this.frameLogPaused = !this.frameLogPaused;
        const btn = get('btnLogPause');
        if (btn) btn.setAttribute('aria-pressed', this.frameLogPaused);
        const icon = get('svgLogPause');
        if (icon && icon.firstElementChild) icon.firstElementChild.setAttribute('href', this.frameLogPaused ? '#svg-play' : '#svg-stop');
        const label = get('spanLogPause');
        if (label) {
            const key = this.frameLogPaused ? 'BT_RESUME' : 'BT_PAUSE';
            label.setAttribute('tr', key);
            label.textContent = tr(key);
        }
        if (this.frameLogPaused) this.updateFrameLogStatus();
        else this.renderFrameLog();
    }
    clearFrames() {
        this.frames = [];
        this.frameStamps = [];
        this.frameCount = 0;
        this.frameBaseSeq = 0;
        const list = get('divFrames');
        if (list) list.innerHTML = '';
        this.updateFrameLogStatus();
        this.updateFrameLogEmptyState();
        this.renderFrameSources();
    }
    framesToClipboard() {
        const text = '[' + this.frames.filter(f => this.frameMatches(f)).map(f => JSON.stringify(f)).join(',\n') + ']';
        if (typeof navigator.clipboard !== 'undefined')
            navigator.clipboard.writeText(text);
        else {
            let dummy = document.createElement('textarea');
            document.body.appendChild(dummy);
            dummy.value = text;
            dummy.focus();
            dummy.select();
            document.execCommand('copy');
            document.body.removeChild(dummy);
        }
    }
    // The remote opens ON a target, of which only the type and id are stored. Everything else
    // (address, frame length, device type, flags) is re-read from this.shades/this.groups on each use,
    // never from a snapshot made stale by a list refresh. Returns null if the target vanished meanwhile
    // (device deleted while the remote is open): every caller then stops without sending anything.
    vrTarget() {
        const t = this._vrTarget;
        if (!t) return null;
        if (t.type === 'group') {
            const g = (this.groups || []).find(x => x.groupId === t.id);
            return g ? { type: 'group', id: t.id, name: g.name, address: g.remoteAddress, bitLength: g.bitLength, group: g } : null;
        }
        const s = (this.shades || []).find(x => x.shadeId === t.id);
        return s ? { type: 'shade', id: t.id, name: s.name, address: s.remoteAddress, bitLength: s.bitLength, shadeType: s.shadeType, shade: s } : null;
    }
    // The remote panel is a single block (#divVRContent) living in #divVRHome, MOVED into the overlay
    // while open rather than cloned: a clone would duplicate about fifteen ids and every get() would hit
    // the hidden copy. Moving also keeps the static `tr` translations and the keyboard listener bound
    // once by bindVRKeyboard().
    // Downside: if the overlay disappears without the panel coming back, it is lost until reload. Two exit
    // paths pass NO callback (a backdrop click calls requestCloseOverlay(overlay) alone; clearOverlays()
    // on tab change does a plain el.remove()), hence watching the container: the panel returns when the
    // node actually disappears, whatever the cause.
    // get() uses document.getElementById() and finds NOTHING while the panel sits in an overlay not yet
    // inserted or already removed, exactly when it is needed (setup before opening, return after
    // closing). Hence this reference, taken once: the node is static (index.html). Inner fields are
    // looked up from it, not by global id, for the same reason.
    vrContent() {
        if (!this._vrContent) this._vrContent = get('divVRContent');
        return this._vrContent;
    }
    vrEl(id) {
        const content = this.vrContent();
        return content ? content.querySelector('#' + id) : null;
    }
    restoreVRHome() {
        const home = get('divVRHome');
        const content = this.vrContent();
        if (home && content && content.parentElement !== home) home.appendChild(content);
        this._vrTarget = null;
    }
    // Visible feedback for a press: a step command really moves the device, but the card that would
    // show it is hidden behind the modal. A GROUP has no position (only SomfyShade has one): the line
    // stays empty and the CSS :empty rule drops its separator.
    // `root` serves at opening, when the overlay is not inserted yet: querySelector would not find it
    // and the line would stay empty until the first socket event.
    updateVRPosition(shade, root) {
        const ov = root || document.querySelector('.vr-overlay');
        const el = ov ? ov.querySelector('.side-panel-desc') : null;
        if (!el) return;
        let txt = '';
        if (shade && typeof shade.position === 'number') {
            if (this.dryContactShadeTypes.includes(this.shadeTypeOf(shade))) txt = this.shadeStateLabel(shade.position, shade.flipPosition, this.shadeVocabOf(shade));
            else {
                txt = `${tr('POS_SHORT')} ${Math.round(shade.position)}%`;
                if (shade.tiltType) txt += ` ${tr('TILT_SHORT')} ${Math.round(shade.tiltPosition)}%`;
            }
        }
        el.textContent = [tr('SUBTAB_VIRTUAL_REMOTE_L'), txt].filter(Boolean).join(' · ');
    }
    // FORCED close (the target just disappeared), unlike the user's exits: no requestCloseOverlay(),
    // nothing to confirm. The panel returns through the watcher set at opening.
    closeVirtualRemote() {
        const ov = document.querySelector('.vr-overlay');
        if (ov) closeOverlay(ov);
        else this.restoreVRHome();
    }
    openVirtualRemote(type, id) {
        const content = this.vrContent();
        if (!content || document.querySelector('.vr-overlay')) return;
        this._vrTarget = { type: type, id: parseInt(id, 10) };
        const info = this.vrTarget();
        if (!info) { this._vrTarget = null; return; }
        // data-radio is copied from the panel to the overlay: the header badge shows the radio state.
        // Two views of the same block: 'Remote', a sheet like the dashboard's, and 'Advanced', a window with
        // the remote shell on the left and the functions on the right.
        let div = document.createElement('div');
        div.className = 'modal-overlay vr-overlay is-panel';
        div.setAttribute('data-radio', content.getAttribute('data-radio') || 'on');
        div.setAttribute('data-view', 'remote');
        div.innerHTML = `
        <div class="message-content vr-overlay-content" role="dialog" aria-modal="true">
        ${panelHead({ icon: info.type === 'group' ? 'svg-group' : 'svg-remote', obj: info.type === 'group' ? 'groupe' : 'equipement', title: '', desc: ' ', close: true })}
        <div class="overlay-scroll-content"></div>
        <nav class="gen-tabs vr-tabs" role="tablist">
        <button type="button" class="gen-tab selected" role="tab" aria-selected="true" data-view="remote" onclick="somfy.setVRView('remote');"><svg><use href="#svg-remote"></use></svg><span>${tr('SUBTAB_VIRTUAL_REMOTE_S')}</span></button>
        <button type="button" class="gen-tab" role="tab" aria-selected="false" data-view="adv" onclick="somfy.setVRView('adv');"><svg><use href="#svg-tabSettings"></use></svg><span>${tr('VR_VIEW_ADV')}</span></button>
        </nav>
        </div>`;
        // The target name is set via textContent, not injected in the template: it is the only
        // user-provided string of this header.
        div.querySelector('.side-panel-head h2').textContent = info.name;
        this.updateVRPosition(info.shade, div);
        if (div.getAttribute('data-radio') === 'off') {
            div.querySelector('.side-panel-head .hero-media').setAttribute('title', tr('RADIO_DISABLED'));
        }
        // Layout and fields set BEFORE moving: get() uses document.getElementById(), blind to an overlay
        // not yet inserted. Done while the panel is still home rather than after shOverlay(), so the
        // previous target's layout does not show during the entry animation.
        this.syncVRLayout();
        this.loadVRState();
        div.querySelector('.overlay-scroll-content').appendChild(content);
        const obs = new MutationObserver(() => {
            if (div.isConnected) return;
            obs.disconnect();
            this.restoreVRHome();
        });
        obs.observe(get('divContainer'), { childList: true });
        shOverlay(div);
        genTabsSync(div.querySelector('.vr-tabs'));
    }
    setVRView(view) {
        const ov = document.querySelector('.vr-overlay');
        if (!ov) return;
        ov.setAttribute('data-view', view);
        ov.classList.toggle('genmod-overlay', view === 'adv');
        ov.classList.toggle('is-panel', view === 'remote');
        ov.querySelectorAll('.vr-tabs .gen-tab').forEach(b => {
            b.classList.toggle('selected', b.dataset.view === view);
            b.setAttribute('aria-selected', b.dataset.view === view);
        });
        genTabsSync(ov.querySelector('.vr-tabs'));
        const body = ov.querySelector('.overlay-scroll-content');
        if (body) body.scrollTop = 0;
    }
    sendVRCommand(el, evt, opts = {}) {
        if (!isPrimaryPress(evt)) return;
        const info = this.vrTarget();
        if (!info) { if (opts.done) opts.done(); return; }
        let o = {
            type: info.type,
            address: info.address,
            cmd: el.getAttribute('data-cmd')
        };
        if (info.type === 'group') o.groupId = info.id;
        else {
            o.shadeId = info.id;
            o.shadeType = info.shadeType;
        }
        // Read the settable fields explicitly, and only for the commands that carry them.
        if (o.cmd === 'Sensor') {
            const cbSunny = this.vrEl('cbSunny'), cbWindy = this.vrEl('cbWindy');
            if (cbSunny) o.sunny = cbSunny.checked;
            if (cbWindy) o.windy = cbWindy.checked;
        }
        else if (o.cmd === 'StepUp' || o.cmd === 'StepDown') {
            const slider = this.vrEl('vrslidStepSize');
            if (slider) o.stepSize = parseInt(slider.value, 10);
        }
        let fnVRError = (err) => { if (err) ui.serviceError(err); };
        // Tilt has its own route, /tiltCommand, and does NOT repeat: there is no /repeatCommand equivalent,
        // and a held press makes no sense for slats. One press, one send.
        // Over the air these are the same Up/Down/My frames as the lift (there is no RTS 'tilt' command); only
        // the repeat count differs, and only for tiltType = tiltmotor (TILT_REPEATS = 15,
        // SomfyShade::sendTiltCommand). For the other types the frame is identical and only the device's
        // position tracking changes.
        if (el.getAttribute('data-tilt') === 'true') {
            if (info.type !== 'shade') return;
            logger.debug('Virtual remote tilt command:', o);
            this.pulseVRBadge();
            // Tilt 'my' does NOT use the My command: sendTiltCommand(My) freezes the slats where they are
            // without reading myTiltPos, the opposite of a favorite. Target the stored position explicitly
            // through the `target` form of the route (moveToTiltTarget(), lift untouched). The remote shell's my
            // key cannot do this: it moves both together (moveToMyPosition, SomfyPositioning.cpp).
            // myTiltPos already travels transformed (transformPosition in toJSON and emitState) and the route
            // transforms it again on input: the round trip is neutral, transformPosition being an involution.
            if (o.cmd === 'My') {
                const my = info.shade.myTiltPos;
                if (typeof my !== 'number' || my < 0) return;
                somfy.sendTiltCommand(info.id, my, fnVRError);
            }
            else somfy.sendTiltCommand(info.id, o.cmd, fnVRError);
            return;
        }
        logger.debug('Virtual remote command:', o);
        this.pulseVRBadge();
        let fnRepeatCommand = (err, shade) => {
            if (this.btnTimer) {
                clearTimeout(this.btnTimer);
                this.btnTimer = null;
            }
            if (opts.done) opts.done(err);
            if (err) {
                ui.serviceError(err);
                return;
            }
            if (mouseDown && !opts.once) {
                if (o.cmd === 'Sensor')
                    somfy.sendSetSensor(o, fnVRError);
                else if (o.type === 'group')
                    somfy.sendGroupRepeat(o.groupId, o.cmd, null, fnRepeatCommand, o.stepSize);
                else
                    somfy.sendCommandRepeat(o, fnRepeatCommand);
            }
        }
        o.command = o.cmd;
        if (o.cmd === 'Sensor') {
            somfy.sendSetSensor(o, fnVRError);
        }
        else if (o.type === 'group')
            somfy.sendGroupCommand(o.groupId, o.cmd, null, (err, group) => { fnRepeatCommand(err, group); }, o.stepSize);
        else
            somfy.sendCommand(o, (err, shade) => { fnRepeatCommand(err, shade); });
    }
    sendSetSensor(obj, cb) {
        putJSON('/setSensor', obj, (err, device) => {
            if (typeof cb === 'function') cb(err, device);
        });
    }
    // An impulse device (1-button garage/gate, 1-button dry contact: toggleShadeTypes) has neither
    // position nor My memory: it gets the single-button shell (remotePacks.pickId) and no Advanced tab.
    // NOT noMyShadeTypes here: the 2-button dry contact is in it, yet Up and Down are its ONLY useful
    // orders. For a GROUP, same convention as schedules (groupMyIncompatible): position commands stay
    // available as soon as one member supports them, so a group is impulse only if ALL members are.
    vrIsImpulse(info) {
        if (!info) return false;
        if (info.type === 'group') {
            const linked = info.group.linkedShades || [];
            return linked.length > 0 && linked.every(s => this.toggleShadeTypes.includes(s.shadeType));
        }
        return this.toggleShadeTypes.includes(info.shadeType);
    }
    // A device's type by source: the `shades` list calls it `shadeType`, the socket event `type`
    // (procShadeState). A partial socket state may carry neither, hence the cache fallback.
    shadeTypeOf(shade) {
        if (!shade) return undefined;
        if (typeof shade.shadeType === 'number') return shade.shadeType;
        if (typeof shade.type === 'number') return shade.type;
        const full = (this.shades || []).find(s => s.shadeId === shade.shadeId);
        return full ? full.shadeType : undefined;
    }
    // A dry contact has no percentage: its position takes two values, the relay state
    // (`currentPos == 100` in the firmware, SomfyGpio::setGPIOs), so show On/Off where other devices
    // show 'POS: 60%'. flipPosition acts as on the icon: the firmware only uses it for serialization and
    // Home Assistant discovery (SomfyExpose.cpp), never to drive the pin, so it inverts the DISPLAYED state.
    shadeStateLabel(position, flipPosition, vocab) {
        const p = flipPosition ? 100 - position : position;
        const pair = this.stateVocabKeys[vocab] || this.stateVocabKeys[0];
        return tr(p >= 50 ? pair[0] : pair[1]);
    }
    // The vocabulary is a CONFIGURATION property that emitState deliberately does not carry: a socket
    // state alone lacks it, hence the fallback on the `shades` cache (filled by /shades via toJSON,
    // kept current by procShadeState).
    shadeVocabOf(shade) {
        if (!shade) return 0;
        if (typeof shade.stateVocab === 'number') return shade.stateVocab;
        const full = (this.shades || []).find(s => s.shadeId === shade.shadeId);
        return (full && typeof full.stateVocab === 'number') ? full.stateVocab : 0;
    }
    // Summary tile of General: the saved settings, read-only.
    renderShadeSummary(shade) {
        const box = get('shdSummary');
        if (!box || !shade) return;
        const type = shade.shadeType, st = this.shadeTypes.find(x => x.type === type) || {};
        const tt = st.tilt ? (shade.tiltType || 0) : 0, isDry = this.dryContactShadeTypes.includes(type);
        const setup = typeof shadeSetup !== 'undefined' ? shadeSetup : null;
        const opt = (id, v) => Array.from(get(id).options).find(o => o.value === String(v))?.text ?? '';
        const yn = (v) => tr(v ? 'BT_YES' : 'BT_NO'), sec = (ms) => setup?.fmt(ms) ?? '';
        const rows = [];
        const add = (label, val) => rows.push(`<div class="ed-ro"><span>${escHtml(label)}</span><b>${escHtml(val)}</b></div>`);
        add(tr('DEVICE_TYPE'), opt('selShadeType', type) + (tt ? ` · ${opt('selTiltType', tt)}` : ''));
        add(tr('ROOM'), (_rooms.find(r => r.roomId === shade.roomId) || { name: tr('NO_ROOM') }).name);
        this.renderShadeHero();
        const proto = shade.proto ?? 0;
        add(tr('PROTOCOL'), opt('selShadeProto', proto) + (proto < 8 ? ` · ${shade.bitLength} bits` : ''));
        if (proto < 8) add(tr('DEVICE_ID'), String(shade.remoteAddress));
        if (setup) add(setup.titleFor(shade, 'dir'), setup.valueFor(shade, 'dir'));
        if (st.lift && tt !== 3 && shade.upTime > 0) add(setup ? setup.titleFor(shade, 'cal') : '', `${sec(shade.upTime)} / ${sec(shade.downTime)}`);
        const pair = (key, a, b) => { if (st.lift && tt !== 3 && (a || b)) add(tr(key), `${a ? sec(a) : '–'} / ${b ? sec(b) : '–'}`); };
        pair('SETUP_DEADTIME', shade.slackUp, shade.slackDown);
        pair('SETUP_MID_TIME', shade.upMidTime, shade.downMidTime);
        if (tt > 0 && shade.tiltTimeUp > 0) add(setup ? setup.titleFor(shade, 'tilt') : '', setup?.byStep(shade) ? setup.valueFor(shade, 'tilt') : `${sec(shade.tiltTimeUp)} / ${sec(shade.tiltTimeDown)}`);
        if (this.shadeTypeSupportsMy(type) && setup) {
            const my = shade.myPos >= 0 ? setup.t(shade.simMy ? 'SETUP_S_MY_SIM' : 'SETUP_S_MY', { pos: shade.myPos }) + (tt && shade.myTiltPos >= 0 ? ` · ${setup.t('SETUP_S_MY_TILT', { tilt: shade.myTiltPos })}` : '') : tr('CARD_MY_NONE');
            add(tr('SETMYPOS_TITLE'), my);
        }
        if (isDry) add(tr('DEVICE_OUTPUT_MODE_DESC'), opt('selShadeOutputMode', shade.outputMode ?? 0));
        if (st.fpos) add(tr(isDry ? 'DEVICE_FLIP_STATE' : 'DEVICE_FLIP_POSITION'), yn(shade.flipPosition));
        if (st.sun) add(tr('DEVICE_SUN_SENSOR'), yn(shade.sunSensor));
        add(tr('FRAME_REPEATS'), opt('selRepeatCommands', shade.repeats ?? 1));
        if (typeof window.__ledPin === 'number' && window.__ledPin >= 0) add(tr('LED_FEEDBACK'), yn(shade.ledFeedback));
        add(tr('SUBTAB_REMOTES'), `${(shade.linkedRemotes || []).length}/${this.maxLinkedRemotes || 15}`);
        add(tr('SUBTAB_SCHEDULES'), String((this.schedules || []).filter(sc => sc.targetType === 'shade' && sc.targetId === shade.shadeId).length));
        box.innerHTML = rows.join('');
    }
    // A dry contact knows only two or three commands (Toggle for the 1-button, Up/Down for the
    // 2-button). Combined presses (MyUp, MyDown, UpDown, MyUpDown) and the Sensor frame carrying Sun/Wind
    // are not among them: the frame IS sent over the air (SomfyRemote::sendCommand() sends BEFORE calling
    // processFrame(), whose drycontact guards only skip internal bookkeeping) but nobody listens, so the
    // buttons are removed. Prog stays: it is pairing, not control, and is needed to pair or unpair.
    // Same group convention as vrIsImpulse: all members, or none.
    vrIsDryContact(info) {
        if (!info) return false;
        if (info.type === 'group') {
            const linked = info.group.linkedShades || [];
            return linked.length > 0 && linked.every(s => this.dryContactShadeTypes.includes(s.shadeType));
        }
        return this.dryContactShadeTypes.includes(info.shadeType);
    }
    // Single source of the attributes driving the remote layout. Carried by #divVRContent, the block
    // that travels into the overlay, so the CSS follows it. Called again on every list refresh
    // (setShadesList/setGroupsList): frame length or type may change while the remote is open.
    // Does NOT reload the settable fields: they compose a command to send (see loadVRState()).
    syncVRLayout() {
        const content = this.vrContent();
        if (!content) return;
        const info = this.vrTarget();
        if (!info) {
            if (this._vrTarget) this.closeVirtualRemote();
            return;
        }
        content.setAttribute('data-bitlength', info.bitLength);
        const impulse = this.vrIsImpulse(info);
        this.syncVRCoque(info, impulse);
        content.setAttribute('data-kind', impulse ? 'impulse' : 'standard');
        content.setAttribute('data-drycontact', this.vrIsDryContact(info) ? 'yes' : 'no');
        content.setAttribute('data-free', groupSetup.isFree(info.group) ? 'yes' : 'no');
        this.setVRSunFlag((info.shade || info.group).flags);
        this.setVRSunSensor(!!(info.shade || info.group).sunSensor);
        content.setAttribute('data-tilt', this.vrTiltUsable(info) ? 'yes' : 'no');
        this.setVRTiltMy(info.shade);
        this.setVRTiltLabels();
    }
    // Remounted only when the shell changes: syncVRLayout runs on every list refresh, and remounting
    // under the finger would cut a held press (repeat, armed Prog).
    syncVRCoque(info, impulse) {
        const host = this.vrEl('divVRCoque');
        if (!host) return;
        const target = info.shade || info.group;
        const id = remotePacks.pickId(target.remoteModel, impulse);
        const my = info.shade ? info.shade.myTiltPos : -1;
        const when = { sunSensor: !!target.sunSensor, tiltMy: typeof my === 'number' && my >= 0, bits80: info.bitLength === 80 };
        // A free group is paired from its sheet: a Prog sent here would go unrecorded.
        const noProg = groupSetup.isFree(info.group);
        const key = id + ':' + [...Object.values(when), noProg].map(Number).join('');
        if (host.dataset.pack === key && host.firstChild) return;
        host.dataset.pack = key;
        remotePacks.mount(host, id, {
            onPress: (el, evt, opts) => this.sendVRCommand(el, evt, opts),
            when, noProg,
            state: { sunFlag: ((target.flags || 0) & 0x01) === 0x01 }
        });
        const name = this.vrEl('vrModelName'), pack = remotePacks.get(id);
        if (name) name.textContent = tr('RC_LIKE_NAME').replace('{NAME}', pack ? pack.name : id);
    }
    rcTarget(type, o) {
        if (!o) return null;
        const grp = type === 'group', m = grp ? (o.linkedShades || []) : [o];
        const t = { type, id: grp ? o.groupId : o.shadeId, name: o.name, model: o.remoteModel || '', bits: [o.bitLength || 56],
            types: m.map(x => x.shadeType), impulse: m.length > 0 && m.every(x => this.toggleShadeTypes.includes(x.shadeType)),
            when: { sunSensor: !!o.sunSensor }, others: [] };
        if (!grp) t.others = (this.shades || []).filter(x => x.shadeId !== t.id && x.shadeType === o.shadeType && x.bitLength === o.bitLength)
            .map(x => ({ type: 'shade', id: x.shadeId, name: x.name }));
        return t;
    }
    pickRemote(type, id) {
        const grp = type === 'group', page = grp ? this._grpData : this._shdData;
        const o = ((grp ? this.groups : this.shades) || []).find(x => (grp ? x.groupId : x.shadeId) === id)
            || (page && (grp ? page.groupId : page.shadeId) === id ? page : null);
        const t = this.rcTarget(type, o);
        if (!t) return;
        t.onDone = (sel) => {
            if (page && (grp ? page.groupId : page.shadeId) === id) {
                page.remoteModel = sel;
                this.paintRcTile(type, page);
            }
            this.syncVRLayout();
        };
        remotePicker.open(t);
    }
    paintRcTile(type, o) {
        const pre = type === 'group' ? 'grp' : 'shd', t = this.rcTarget(type, o), name = get(pre + 'RcName');
        if (!t || !name) return;
        const id = remotePacks.pickId(t.model, t.impulse), pack = remotePacks.get(id);
        name.textContent = tr('RC_LIKE_NAME').replace('{NAME}', pack ? pack.name : id);
        remotePicker.thumb(get(pre + 'RcThumb'), id, type === 'group' ? 40 : 112);
    }
    // Sun/Wind and Step size restart from the target's state ON EACH OPENING, so a setting left from the
    // previous device is never sent.
    // Sun/Wind mirror the device's real state (Windy 0x10 and Sunny 0x20 bits of `flags`, somfy_flags_t
    // in src/somfy/Somfy.h). A GROUP has none (p_sunny/p_windy only exist on SomfyShade and are only set
    // by a Sensor frame): the boxes start unchecked.
    // The slider returns to its factory value: it carries the NUMBER OF STEPS of the command, a press
    // parameter. Not shade.stepSize (100 by default), the device-side step calibration, which has nothing
    // to do with a 1-127 scale.
    // Called at opening ONLY, deliberately not on the shadeState socket event: these fields compose a
    // command TO SEND, overwriting them under the user's fingers would be worse than leaving them.
    loadVRState() {
        const info = this.vrTarget();
        const cbSunny = this.vrEl('cbSunny'), cbWindy = this.vrEl('cbWindy'), slider = this.vrEl('vrslidStepSize');
        const flags = (info && info.type === 'shade') ? (info.shade.flags || 0) : 0;
        if (cbSunny) cbSunny.checked = (flags & 0x20) !== 0;
        if (cbWindy) cbWindy.checked = (flags & 0x10) !== 0;
        if (slider) {
            slider.value = slider.getAttribute('value') || 1;
            syncSliderProgress(slider);
            const span = this.vrEl('vrspanStepSize');
            if (span) span.innerText = slider.value;
        }
    }
    // One button for the two RTS sun-flag commands: SunFlag (0x9) enables, Flag (0xA) disables. The
    // button shows the CURRENT STATE (accented when on) and sends the command that changes it. Bit 0x01
    // of `flags`, the one read by the cards (setShadesList, setGroupsList) and procGroupState. The icon
    // changes with the color: color alone must not carry information, and the tooltip names the action.
    // The sun sensor is a DECLARED capability (SunSensor bit of `flags`, SomfyRemote::hasSunSensor()).
    // The firmware rule is asymmetric and kept as is: sunFlag/sunny only if hasSunSensor(), windy always
    // (publishFlags() in Somfy.h). Without a sensor the sun flag and the Sun box do nothing; wind and
    // Send keep their meaning. The dashboard cards already hide their sun button in that case.
    setVRSunSensor(has) {
        const content = this.vrContent();
        if (content) content.setAttribute('data-sunsensor', has ? 'yes' : 'no');
    }
    setVRSunFlag(flags) {
        const on = ((flags || 0) & 0x01) === 0x01;
        remotePacks.setState(this.vrEl('divVRCoque')?.firstElementChild, { sunFlag: on });
        const btn = this.vrEl('divVRSunFlag');
        const icon = this.vrEl('divVRSunFlagIcon');
        if (!btn || !icon) return;
        const cle = on ? 'VR_SUN_FLAG_OFF' : 'VR_SUN_FLAG_ON';
        btn.setAttribute('data-on', on ? 'true' : 'false');
        btn.setAttribute('data-cmd', on ? 'Flag' : 'SunFlag');
        btn.setAttribute('tr', cle);
        btn.setAttribute('title', tr(cle));
        icon.setAttribute('href', on ? '#vr-sunflag-o' : '#vr-sunflag-c');
    }
    // Tilt gets buttons only where they add something:
    //   - never for a GROUP: /tiltCommand is per device, with no group equivalent;
    //   - never for `none` (0);
    //   - never for `tiltonly` (3): the dispatch ALREADY redirects Up/Down to tilt (SomfyDispatch.cpp,
    //     `if(tiltType == tiltonly && !internal) p_tiltTarget(...)`), so the shell arrows tilt them.
    // Left: tiltmotor (1), integrated (2) and euromode (4).
    vrTiltUsable(info) {
        if (!info || info.type !== 'shade') return false;
        const t = parseInt(info.shade.tiltType, 10) || 0;
        return t === 1 || t === 2 || t === 4;
    }
    // The three buttons mean the same as the shell's: without context a screen reader would announce
    // two identical 'Open' in the same panel. The name is built from the row label rather than adding
    // three locale keys.
    setVRTiltLabels() {
        const pre = tr('OPT_PAGE_TILT');
        [['divVRTiltUp', 'BT_OPEN'], ['divVRTiltMy', 'BT_MY'], ['divVRTiltDown', 'BT_CLOSE']].forEach(([id, cle]) => {
            const el = this.vrEl(id);
            if (el) el.setAttribute('title', `${pre} · ${tr(cle)}`);
        });
    }
    // The tilt favorite is not always stored: myTiltPos is -1 until a long press (35 repeats,
    // SETMY_REPEATS) sets it. Without it the button would have nowhere to go.
    setVRTiltMy(shade) {
        const content = this.vrContent();
        if (!content) return;
        const my = shade ? shade.myTiltPos : -1;
        content.setAttribute('data-tiltmy', (typeof my === 'number' && my >= 0) ? 'yes' : 'no');
    }
    // The buttons are divs with role="button" and tabindex="0" (index.html): no native keyboard
    // activation, so add it. Delegated on #divVRContent, the block that travels into the overlay.
    // Space scrolls the page by default, hence preventDefault.
    // A keyboard activation sends ONE command: repetition depends on `mouseDown` (10-core-utils.js),
    // false here. Deliberate: a keyboard repeat would rely on the OS key repeat, whose rate we do not control.
    bindVRKeyboard() {
        const content = this.vrContent();
        if (!content) return;
        content.addEventListener('keydown', (evt) => {
            if (evt.key !== 'Enter' && evt.key !== ' ' && evt.key !== 'Spacebar') return;
            const btn = evt.target.closest('.vr-cmd-btn');
            if (!btn || !content.contains(btn)) return;
            evt.preventDefault();
            this.sendVRCommand(btn, evt);
        });
    }
    // Radio marker, on the header badge and the shell LED (data-radio, CSS). At rest NOTHING is added:
    // a permanent green ring would keep asserting something not asked for. Only the abnormal state
    // shows, in red. The flash on each command plays in both cases (--vr-radio-color).
    // The state is stored on #divVRContent, which always exists: setVRRadioState() runs at controller
    // load, long before a remote is opened. It is copied to the overlay at opening and updated here if
    // one is open. The title is set ONLY in the abnormal state, to explain the red ring; the permanent
    // text equivalent goes in the hidden status region.
    setVRRadioState(isOn) {
        const content = this.vrContent();
        if (!content) return;
        content.setAttribute('data-radio', isOn ? 'on' : 'off');
        const txt = tr(isOn ? 'RADIO_ENABLED' : 'RADIO_DISABLED');
        const status = this.vrEl('divVRRadioStatus');
        if (status) status.innerText = txt;
        const ov = document.querySelector('.vr-overlay');
        if (!ov) return;
        ov.setAttribute('data-radio', isOn ? 'on' : 'off');
        const badge = ov.querySelector('.side-panel-head .hero-media');
        if (badge) {
            if (isOn) badge.removeAttribute('title');
            else badge.setAttribute('title', txt);
        }
    }
    // Ring spreading from the header badge, like a physical remote's LED. Fired when the command is
    // SENT, not on the device's response: an HTTP round trip takes about 380 ms, the flash would feel
    // detached from the gesture. Removing the class then reading offsetWidth forces a reflow; without it
    // two quick presses would not replay the animation.
    pulseVRBadge() {
        const ov = document.querySelector('.vr-overlay');
        const badge = ov ? ov.querySelector('.side-panel-head .hero-media') : null;
        if (!badge) return;
        badge.classList.remove('pulse');
        void badge.offsetWidth;
        badge.classList.add('pulse');
        clearTimeout(badge._vrPulseTimer);
        badge._vrPulseTimer = setTimeout(() => badge.classList.remove('pulse'), 600);
    }
    // Factory values, copied from src/somfy/SomfyRadioDriver.h (transceiver_config_t). Hard-coded HERE,
    // not asked from the device: the button must work even when the radio is so misconfigured it no
    // longer responds, which is exactly when it is needed. Nothing links the two files: keep them in sync.
    get radioDefaults() {
        return { frequency: 433.42, rxFrequency: 433.42, rxBandwidth: 99.97, txPower: 10, txGap: 100 };
    }
    // CONFIRM BEFORE ACTING: confirming writes to the device at once, like the wizard does.
    async resetRadioSettings() {
        if (!await ui.confirm({ title: tr('PROMPT_RADIO_RESET_TITLE'), desc: `<p>${tr('PROMPT_RADIO_RESET_MSG')}</p>`, confirm: tr('BT_RESET') })) return;
        this.applyRadioDefaults();
        this.saveRadio();
    }
    applyRadioDefaults() {
        const d = this.radioDefaults;
        const put = (id, v, fn) => {
            const el = get(id);
            if (!el) return;
            el.value = v;
            // Go through the existing handlers rather than writing the fields by hand: they format the twin
            // numeric field and redraw the graph.
            if (typeof this[fn] === 'function') this[fn](el);
            // watchDirty() only listens to input/change (20-shell.js) and setting .value in JS fires neither:
            // without this the form stayed 'clean' while showing 'Save to apply', and leaving warned of nothing.
            // None of these fields has its own onchange handler: the event only feeds change detection.
            el.dispatchEvent(new Event('change', { bubbles: true }));
        };
        put('slidFrequency', Math.round(d.frequency * 1000), 'frequencyChanged');
        put('slidRxFrequency', Math.round(d.rxFrequency * 1000), 'rxFrequencyChanged');
        put('slidRxBandwidth', Math.round(d.rxBandwidth * 100), 'rxBandwidthChanged');
        const iTx = this.txPowerLevels.indexOf(d.txPower);
        if (iTx >= 0) put('slidTxPower', iTx, 'txPowerChanged');
        put('selRadioTxGap', d.txGap, null);
        // Protocol and frame length are PROTOCOL, with no physical consequence: safe to reset. The board
        // type (selRadioBoardType) is deliberately UNTOUCHED: changing it rewrites the six pins via
        // onRadioBoardTypeChanged(), i.e. the device's real wiring, which software cannot know. A user
        // resetting to repair would end up with a mute radio.
        put('selRadioProto', 0, null);
        put('selRadioType', 56, null);

        this.updateRadioGraph();

        const st = get('divRadioEnableStatus');
        if (st) st.textContent = tr('RADIO_SAVE_REQUIRED');
    }
    // ==========================================================================
    // RADIO SETUP WIZARD
    // ==========================================================================
    // It MEASURES the physical remotes and derives two values: reception frequency and RX bandwidth.
    // Never the transmit frequency: remotes drift, motors do not. It WRITES neither: it fills the sliders
    // through the existing handlers (rxFrequencyChanged / rxBandwidthChanged), like resetRadioSettings(),
    // and leaves the commit to Save. No new write path.
    get wizConst() {
        return {
            seuil: -75, // the firmware's own threshold (processFrequencyScan)
            pasKHz: 10, // scan step (currFreq += 0.01f)
            bwUsine: 99.97, // floor: never below the factory value
            bwMin: 58.03, bwMax: 812.50,
            silenceMs: 26000 // ~2.5 passes of 10.7 s: two chances to cross the frequency
        };
    }
    // What the BOARD runs: the only honest reference to compare with the displayed sliders, which may
    // differ from what the device actually received.
    get radioApplied() { return this._radioApplied || null; }

    // Reloads from the device and refills the form. Called on each entry to the page (activateGrpid), so
    // an abandoned edit cannot survive. /getRadio rather than /controller: same {config:{...}} shape
    // without every device's state. Wrapped in {transceiver:...} because that is the path the form's
    // data-bind expects. On a network failure touch NOTHING: dated values beat an empty form.
    refreshRadio() {
        getJSON('/getRadio', (err, res) => {
            // Frequency brought back from the Scan window: applied AFTER the form is reset to the board's state.
            const copy = () => {
                if (this._scanCopy > 0) {
                    const btn = document.querySelector('#rdcPanels .rd-manual-btn:not([data-tx])');
                    if (btn && btn.getAttribute('aria-expanded') !== 'true') this.toggleRadioManual(btn);
                    const slid = get('slidRxFrequency');
                    slid.value = Math.round(this._scanCopy * 1000);
                    this.rxFrequencyChanged(slid);
                    slid.dispatchEvent(new Event('change', { bubbles: true }));
                }
                this._scanCopy = 0;
            };
            if (err || !res || !res.config) return copy();
            this._radioApplied = Object.assign({}, res.config);
            ui.toElement(get('divTransceiverSettings'), { transceiver: res });
            const dropped = get('spanRadioTxDropped');
            if (dropped) {
                dropped.hidden = !res.txDropped;
                dropped.textContent = tr('RADIO_TX_DROPPED').replace('{n}', res.txDropped || 0);
            }
            const cb = get('cbEnableRadio');
            if (cb) {
                cb.checked = !!res.config.enabled;
                cb.parentElement.classList.remove('sel-pending');
            }
            const sel = get('selRadioBoardType');
            if (sel) this.showRadioBoard(sel);
            // The form now mirrors the board: nothing is pending, and a 'modified' state would make the leave
            // warning lie.
            clearDirty(get('divTransceiverSettings'));
            copy();
            this.setRadioEnabled(!!res.config.enabled);
            this._wizPending = false;
            this.renderRadioFleet();
            this.updateRadioGraph();
            this.syncRadioHardwareTab();
            this.openTxManualIfCustom();
        });
    }
    // Folded settings of the button's tab (Reception or Transmission): nothing is remembered, the page
    // reopens folded.
    toggleRadioManual(btn) {
        const open = btn.getAttribute('aria-expanded') !== 'true';
        btn.setAttribute('aria-expanded', open);
        const grid = btn.closest('.gen-grid');
        grid.querySelectorAll('.rdc-manual').forEach(t => { t.hidden = !open; });
        genGridSpan(grid);
        if (this._radioTabs) this._radioTabs.update();
    }
    // Transmission saved off-standard: no button is active and the gap would hide in the folded tile.
    // Judged on the applied config, not on the slider, which is still provisional at load.
    openTxManualIfCustom() {
        const f = this._radioApplied && this._radioApplied.frequency;
        const btn = document.querySelector('#rdcPanels .rd-manual-btn[data-tx]');
        if (typeof f !== 'number' || !btn || btn.getAttribute('aria-expanded') === 'true') return;
        if (Math.round(f * 1000) !== Math.round(this.nearestTxStandard(f) * 1000)) this.toggleRadioManual(btn);
    }
    // BOX profile: the board is wired at the factory, so the Hardware tab is hidden. Five clicks on
    // the hero icon (expert mode) show it: the factory wiring, then the board selector (main.css).
    syncRadioHardwareTab() {
        if (!this._radioTabs) return;
        const profile = get('divContainer').getAttribute('data-hardwareprofile') || '';
        const box = profile.startsWith('BOX'), tab = get('rdcTabs').querySelector('[data-tab="2"]');
        tab.hidden = box && !document.body.classList.contains('show-expert-gpio');
        if (tab.hidden && this._radioTabs.current() === 2) this._radioTabs.show(0);
        const tile = get('divRadioBoxInfo'), c = this._radioApplied;
        if (tile) {
            tile.hidden = !box;
            if (box && c) {
                get('spanRadioBoxName').textContent = tr(profile);
                get('spanRadioBoxBoard').textContent = this.radioBoardTypes.find(b => b.val === c.radioBoardType)?.label || '';
                get('divRadioBoxPins').innerHTML = ['SCK', 'MOSI', 'MISO', 'CSN', 'TX', 'RX']
                    .map(k => `<div><span>${k}</span><b>GPIO${escHtml(String(c[k + 'Pin']))}</b></div>`).join('');
            }
            genGridSpan(tile.parentElement);
        }
        this._radioTabs.update();
    }

    // ONE listener for the whole panel rather than the same line in each slider handler. Bound once
    // (_radioEditWatched): the page is never rebuilt.
    watchRadioEdits() {
        const panneau = get('divTransceiverSettings');
        if (!panneau || this._radioEditWatched) return;
        this._radioEditWatched = true;
        this._radioTabs = bindGenTabs({ tabs: 'rdcTabs', panels: 'rdcPanels', pager: 'rdcPager', prev: 'btnRdcPrev', next: 'btnRdcNext', route: 'divTransceiverSettings', onShow: () => this.syncFrameLogVisible() });
        this.syncFrameLogVisible();
        this._radioSaveBar = new SaveBar(panneau, { onSave: () => this.saveRadio(), onRevert: () => this.revertRadio() });
        const signaler = () => {
            const st = get('divRadioEnableStatus');
            if (st) st.textContent = tr('RADIO_SAVE_REQUIRED');
            this.updateRadioPins();
            // Deferred one tick: _markDirty (watchDirty) runs after this listener.
            setTimeout(() => this.updateRadioDirty(), 0);
        };
        panneau.addEventListener('input', signaler);
        panneau.addEventListener('change', signaler);
    }
    // Differences with what the board runs (_radioApplied), for the save bar.
    _radioFields() {
        const a = this._radioApplied;
        if (!a) return [];
        const num = (id, div) => parseFloat(get(id).value) / div;
        const optText = (id, v) => { const o = [...get(id).options].find(x => parseInt(x.value, 10) === v); return o ? o.text : String(v); };
        const f = (label, id, saved, now, show = (v) => v) => ({ label, el: get(id), saved, now, show });
        const mhz = (v) => v.toFixed(3) + ' ' + tr('UNIT_MHZ');
        const list = [
            f('TAB_RADIO', 'cbEnableRadio', !!a.enabled, get('cbEnableRadio').checked, (v) => tr(v ? 'BT_YES' : 'BT_NO')),
            f('RADIO_TX_FREQUENCY', 'slidFrequency', +a.frequency.toFixed(3), +num('slidFrequency', 1000).toFixed(3), mhz),
            f('RADIO_TX_POWER', 'slidTxPower', a.txPower, this.txPowerLevels[parseInt(get('slidTxPower').value, 10)], (v) => v + ' ' + tr('UNIT_DBM')),
            f('RADIO_TX_GAP', 'selRadioTxGap', a.txGap ?? 100, parseInt(get('selRadioTxGap').value, 10), (v) => optText('selRadioTxGap', v)),
            f('RADIO_RX_FREQUENCY', 'slidRxFrequency', +(a.rxFrequency ?? a.frequency).toFixed(3), +num('slidRxFrequency', 1000).toFixed(3), mhz),
            f('RADIO_RX_BANDWIDTH', 'slidRxBandwidth', +a.rxBandwidth.toFixed(2), +num('slidRxBandwidth', 100).toFixed(2), (v) => v.toFixed(2) + ' ' + tr('UNIT_KHZ')),
            f('PROTOCOL', 'selRadioProto', a.proto, parseInt(get('selRadioProto').value, 10), (v) => optText('selRadioProto', v)),
            f('BIT', 'selRadioType', a.type, parseInt(get('selRadioType').value, 10), (v) => optText('selRadioType', v)),
            f('RADIO_GPIO_BOARD_ASSIGN', 'selRadioBoardType', a.radioBoardType || 0, parseInt(get('selRadioBoardType').value, 10), (v) => optText('selRadioBoardType', v))
        ];
        if (parseInt(get('selRadioBoardType').value, 10) === 255) {
            [['SCK', 'SCKPin'], ['CSN', 'CSNPin'], ['MOSI', 'MOSIPin'], ['MISO', 'MISOPin'], ['TX', 'TXPin'], ['RX', 'RXPin']].forEach(([l, k]) =>
                list.push({ label: l, el: get('inputTrans' + k), saved: a[k], now: parseInt(get('inputTrans' + k).value, 10), show: (v) => 'GPIO' + v, raw: true }));
        }
        return list.filter(d => String(d.saved) !== String(d.now));
    }
    updateRadioDirty() {
        const page = get('divTransceiverSettings');
        if (!this._radioSaveBar || !page.offsetParent) return;
        page.querySelectorAll('.is-dirty').forEach(el => el.classList.remove('is-dirty'));
        const diffs = this._radioFields();
        diffs.forEach(d => (d.el.closest('.dirty-target') || d.el).classList.add('is-dirty'));
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this._radioSaveBar.update(diffs.map(d => ({ label: d.raw ? d.label : tr(d.label), from: d.show(d.saved), to: d.show(d.now) })));
    }
    // 'Cancel' of the bar and 'Leave without saving': back to what the board runs.
    revertRadio() {
        const a = this._radioApplied, page = get('divTransceiverSettings');
        if (!a) return;
        ui.toElement(page, { transceiver: { config: a } });
        get('cbEnableRadio').checked = !!a.enabled;
        const sel = get('selRadioBoardType');
        this.showRadioBoard(sel);
        const cb = get('cbManualSafety');
        if (cb) cb.checked = false;
        clearDirty(page);
        this.setRadioEnabled(!!a.enabled);
        this.updateRadioGraph();
    }
    // GUARD: with the radio off, neither the test, the wizard nor the scan can succeed. The firmware's
    // beginFrequencyScan() starts with `if(this->config.enabled)` and no frame is decoded: the test would
    // run its 15 seconds for nothing and the user would suspect a bug.
    // The DEVICE state decides, not the checkbox: checked but unsaved means the radio never started;
    // unchecked but still running on the device means the test would work. The box only picks the
    // ADVICE shown, never the permission.
    // Real state: this.radioOff, from config.radioInit reported by the device. somfy.transceiver is NOT
    // always populated client-side, and `=== false` on undefined never fires. Unknown state: let it
    // through rather than block a legitimate action.
    radioPrete() {
        if (!this.radioOff) return true;
        const cb = get('cbEnableRadio');
        ui.infoMessage('RADIO_DISABLED', this._radioFaultKey() || ((cb && cb.checked) ? 'RADIO_OFF_UNSAVED' : 'RADIO_OFF_MSG'));
        return false;
    }
    radioWizard(mode) {
        if (!this.radioPrete()) return;
        // Defensive reset: if the device never confirmed the previous stop (network cut), the flag would
        // stay set and block the troubleshooting page.
        this.wizStopping = false;
        if (mode === 'restart' || !this.radioFleet) this.radioFleet = { remotes: [], done: false };
        this._radioAfterWiz = false;
        const f = this.radioFleet;
        this.wiz = { etat: 'intro', pas: {}, meilleur: -100, depuis: 0, dup: null };
        if (mode === 'resume') { f.done = false; this.wiz.etat = 'decode'; }
        else if (mode === 'result') this.wiz.etat = 'resultat';
        else if (f.remotes.length) { f.remotes = []; f.done = false; }
        let div = get('divRadioWizard');
        if (!div) {
            const win = this.radioWindow;
            div = document.createElement('div');
            div.id = 'divRadioWizard';
            div.className = 'modal-overlay genmod-overlay wiz-overlay';
            div.innerHTML = `<div class="message-content wiz-window">${wizCloseHtml('close')}
            <aside class="wiz-side hero-skin" data-obj="radio" data-sys>
            <div class="wiz-sum"><span class="wiz-sum-icon"><svg><use href="#svg-remote"></use></svg></span><span class="wiz-sum-text"><h2 class="wiz-title">${tr('RADIO_WIZ_TITLE')}</h2>
            <b>${win ? `${win.min.toFixed(3)} – ${win.max.toFixed(3)} ${tr('UNIT_MHZ')}` : '—'}</b><span>${tr('RADIO_WIZ_WINDOW')}</span><small class="wiz-now"></small></span></div>
            <ol class="wiz-steps"></ol><div class="wiz-pbar" aria-hidden="true"></div>
            </aside>
            <section class="wiz-main"><div id="wizBody" class="rw-body"></div><div id="rwFleet" class="rw-fleet"></div></section>
            <footer class="wiz-foot" id="wizFooter"></footer></div>`;
            div._onClosed = () => this.wizAbandon();
            shOverlay(div);
        }
        if (this.wiz.etat === 'decode') this.wizDecoder();
        else this.wizRender();
        return div;
    }
    get radioWindow() {
        const a = this.radioApplied;
        if (!a || typeof a.rxFrequency !== 'number' || typeof a.rxBandwidth !== 'number') return null;
        return { min: a.rxFrequency - a.rxBandwidth / 2000, max: a.rxFrequency + a.rxBandwidth / 2000 };
    }
    wizRender() {
        const w = this.wiz, f = this.radioFleet, body = get('wizBody'), foot = get('wizFooter'), div = get('divRadioWizard');
        if (!w || !f || !body || !foot || !div) return;
        const btn = (id, key, cls, action) =>
            `<button id="${id}" type="button" class="gen-btn${cls ? ' ' + cls : ''}" onclick="somfy.${action}">${tr(key)}</button>`;
        const note = (cls, ico, titre, texte) => `<div class="genmod-note ${cls}"><svg><use href="#svg-${ico}"></use></svg>
            <div><b>${titre}</b><span>${texte}</span></div></div>`;
        const listen = (heard, label, chrono, pct) => `<div class="rw-listen${heard ? ' is-heard' : ''}">
            <span class="rw-listen-icon"><svg><use href="#svg-tabRadio"></use></svg></span>
            <div class="rw-listen-text"><b id="wizNiveau">${label}</b><div class="rw-bar" id="wizBarre"><i style="width:${pct}%"></i></div></div>
            <span class="rw-chrono" id="wizChrono">${chrono}</span></div>`;
        const titre = (t, d) => `<h3 class="rw-title">${t}</h3>${d ? `<p class="rw-desc">${d}</p>` : ''}`;
        const question = `<h3 class="rw-title">${tr('RADIO_WIZ_ANOTHER_Q')}</h3>`;
        const n = f.remotes.length;
        const dernier = f.remotes[n - 1];
        const autreOuFin = btn('btnWizDone', 'BT_FINISH', '', 'wizTerminer();') + btn('btnWizMore', 'BT_ANOTHER', 'gen-btn-primary', 'wizDecoder();');
        let hint = '', chart = null, step = 1;
        switch (w.etat) {
            case 'intro': {
                step = 0;
                const conseil = (k) => `<li><b>${tr(k)}</b><span>${tr(k + '_DESC')}</span></li>`;
                body.innerHTML = titre(tr('RADIO_WIZ_STEP1_TITLE'), tr('RADIO_WIZ_STEP1_DESC'))
                    + `<ul class="rw-tips">${conseil('RADIO_WIZ_INTRO_A')}${conseil('RADIO_WIZ_INTRO_B')}${conseil('RADIO_WIZ_INTRO_C')}</ul>`
                    + `<button type="button" class="rd-link rw-scan-link" onclick="somfy.wizFermer();somfy.scanFrequency();"><svg><use href="#svg-scan"></use></svg>${tr('RADIO_WIZ_FREE_SCAN')}</button>`;
                foot.innerHTML = btn('btnWizCancel', 'BT_CANCEL', '', 'wizFermer();')
                               + btn('btnWizGo', 'BT_BEGIN', 'gen-btn-primary', 'wizDecoder();');
                break;
            }
            case 'decode': {
                const k = w.dup;
                body.innerHTML = titre(tr('RADIO_WIZ_DECODE_TITLE').replace('{n}', n + 1), tr('RADIO_WIZ_DECODE_DESC'))
                    + listen(false, tr('RADIO_WIZ_DECODE_LISTEN'), Math.ceil(this.wizDecodeMs / 1000) + ' s', 0)
                    + (k !== null ? note('is-info', 'info', tr('RADIO_WIZ_DUP_TITLE'), tr('RADIO_WIZ_DUP_DESC')
                        .replace('{n}', k + 1).replace('{id}', escHtml(String(f.remotes[k].address)))) : '');
                foot.innerHTML = btn('btnWizStop', 'BT_STOP_HERE', '', 'wizFermer();')
                               + (n ? btn('btnWizNoMore', 'BT_NO_MORE', 'gen-btn-primary', 'wizTerminer();') : '');
                hint = tr('RADIO_WIZ_DECODE_HINT');
                break;
            }
            case 'reconnue':
                body.innerHTML = note('is-ok', 'succes', tr('RADIO_WIZ_OK_TITLE').replace('{n}', n),
                        tr('RADIO_WIZ_OK_DESC').replace('{id}', escHtml(String(dernier.address))).replace('{rssi}', dernier.rssi)) + question;
                foot.innerHTML = autreOuFin;
                break;
            case 'nonreconnue':
                body.innerHTML = note('is-warn', 'warning', tr('RADIO_WIZ_NOTREC_TITLE').replace('{n}', n + 1), tr('RADIO_WIZ_NOTREC_DESC'));
                foot.innerHTML = btn('btnWizRetry', 'BT_RETRY', '', 'wizDecoder();')
                               + btn('btnWizMeasure', 'BT_MEASURE_FREQ', 'gen-btn-primary', 'wizEcouter();');
                break;
            case 'ecoute': {
                body.innerHTML = titre(tr('RADIO_WIZ_PRESS_TITLE').replace('{n}', n + 1), tr('RADIO_WIZ_PRESS_DESC'))
                    + listen(false, tr('RADIO_WIZ_LISTENING'), '0 s', 0)
                    + this.scanChartHtml(`<span id="wizScanLeg"><i class="scan-leg-cur"></i>${tr('SCANFREQ_CURSOR')}</span>`);
                const win = this.radioWindow;
                if (win) this.scanWinRect(body, win.min, win.max);
                this.scanDraw(body);
                foot.innerHTML = btn('btnWizStop', 'BT_CANCEL', '', 'wizFermer();');
                hint = tr('RADIO_WIZ_LISTEN_HINT');
                break;
            }
            case 'mesuree': {
                const win = this.radioWindow;
                const texte = (dernier.kind === 'shift' ? tr('RADIO_WIZ_SHIFT_DESC') : tr('RADIO_WIZ_INWIN_DESC'))
                    .replace('{freq}', dernier.freq.toFixed(3))
                    .replace('{min}', win ? win.min.toFixed(3) : '?').replace('{max}', win ? win.max.toFixed(3) : '?');
                body.innerHTML = note('is-warn', 'wave', tr('RADIO_WIZ_MEASURED_TITLE').replace('{n}', n), texte) + question;
                foot.innerHTML = autreOuFin;
                chart = { shifts: this.wizShifts().map(r => r.freq) };
                break;
            }
            case 'silence':
                body.innerHTML = note('is-warn', 'warning', tr('RADIO_WIZ_SILENT_TITLE'),
                        tr(w.meilleur > this.wizConst.seuil ? 'RADIO_WIZ_PARTIAL_DESC' : 'RADIO_WIZ_SILENT_DESC'));
                foot.innerHTML = btn('btnWizSkip', 'BT_SKIP', '', n ? 'wizTerminer();' : 'wizFermer();')
                               + btn('btnWizRetry', 'BT_RETRY', 'gen-btn-primary', 'wizEcouter();');
                break;
            case 'fin': {
                step = 2;
                const ok = f.remotes.filter(r => r.kind === 'ok').length;
                const autres = n - ok;
                body.innerHTML = `<div class="rw-done${autres ? ' is-warn' : ''}"><span class="rw-done-icon"><svg><use href="#svg-${autres ? 'warning' : 'succes'}"></use></svg></span>
                    <h3 class="rw-title">${autres ? tr('RADIO_FLEET_OTHER_TITLE')
                        : (ok === 1 ? tr('RADIO_WIZ_END_OK_ONE') : tr('RADIO_WIZ_END_OK_TITLE').replace('{n}', ok))}</h3>
                    <p class="rw-desc">${tr(autres ? 'RADIO_WIZ_END_OTHER_DESC' : 'RADIO_WIZ_END_OK_DESC')}</p></div>`;
                foot.innerHTML = btn('btnWizClose', 'BT_CLOSE', 'gen-btn-primary', 'wizFermer();');
                break;
            }
            case 'aberrante': {
                step = 2;
                const r = this.wizCalcul(), i = this.wizAberrante(), m = this.wizShifts()[i];
                body.innerHTML = note('is-warn', 'warning', tr('RADIO_WIZ_OUTLIER_TITLE'), tr('RADIO_WIZ_OUTLIER_DESC')
                        .replace('{n}', f.remotes.indexOf(m) + 1)
                        .replace('{freq}', m.freq.toFixed(3))
                        .replace('{ecart}', Math.round(r.etendueKHz)));
                foot.innerHTML = btn('btnWizKeepAll', 'BT_KEEP_ALL', '', 'wizGarderTout();')
                               + btn('btnWizDrop', 'BT_SKIP_DROP', 'gen-btn-primary', `wizExclure(${i});`);
                chart = { shifts: this.wizShifts().filter(x => x !== m).map(x => x.freq), outlier: m.freq };
                break;
            }
            case 'resultat': {
                step = 2;
                const r = this.wizCalcul();
                if (!r) { w.etat = 'fin'; this.wizRender(); return; }
                const ok = f.remotes.filter(x => x.kind === 'ok').length;
                const usine = Math.abs(r.bande - this.wizConst.bwUsine) < 0.01;
                const texte = ok
                    ? tr('RADIO_WIZ_RESULT_MIXED').replace('{ok}', ok).replace('{shift}', this.wizShifts().length)
                    : tr(usine ? 'RADIO_WIZ_RESULT_STOCK' : 'RADIO_WIZ_RESULT_WIDENED');
                const a = this.radioApplied || {};
                const val = (k, v, was) => `<div class="rw-val"><span class="genmod-state-key">${tr(k)}</span><b>${v}</b>${was ? `<small>${tr('RADIO_WIZ_WAS').replace('{v}', was)}</small>` : ''}</div>`;
                body.innerHTML = titre(tr('RADIO_WIZ_RESULT_TITLE'), texte)
                    + `<div class="rw-vals">${val('RADIO_RX_FREQUENCY', r.centre.toFixed(3) + ' MHz', a.rxFrequency?.toFixed(3))}${val('RADIO_RX_BANDWIDTH', r.bande.toFixed(2) + ' kHz', a.rxBandwidth?.toFixed(2))}</div>
                    <p class="rw-desc rw-small">${tr('RADIO_WIZ_TX_KEPT').replace('{f}', (a.frequency ?? this.radioDefaults.frequency).toFixed(3))}</p>`;
                foot.innerHTML = btn('btnWizMore', 'BT_ANOTHER', '', 'wizDecoder();')
                               + btn('btnWizApply', 'BT_SAVE', 'gen-btn-primary', 'wizAppliquer();');
                hint = tr('RADIO_WIZ_RESULT_HINT');
                chart = { shifts: this.wizShifts().map(x => x.freq), prop: r };
                break;
            }
        }
        if (chart) body.insertAdjacentHTML('beforeend', this.wizChart(chart));
        foot.insertAdjacentHTML('afterbegin', `<span class="wiz-foot-gap"></span><span class="wiz-foot-hint">${escHtml(hint)}</span>`);
        const bar = wizStepsHtml(['RADIO_WIZ_STEP_PREP', 'RADIO_WIZ_STEP_TEST', 'RADIO_WIZ_STEP_SET'].map((k, i) => ({ title: tr(k),
            state: i === step ? 'on' : i < step ? 'done' : '', desc: i === 1 && n ? `${tr('RADIO_FLEET_TESTED')} · ${n}` : '' })));
        div.querySelector('.wiz-steps').innerHTML = bar.steps;
        div.querySelector('.wiz-pbar').innerHTML = bar.bar;
        div.querySelector('.wiz-now').textContent = bar.now;
        this.wizFleetSide();
        this.wizMajVerrou();
        this.renderRadioFleet();
    }
    // Tested remotes, in the identity column: what the device knows.
    wizFleetSide() {
        const box = get('rwFleet'), w = this.wiz, f = this.radioFleet;
        if (!box || !f) return;
        const ligne = (dot, nom, txt) => `<div class="rw-row"><i class="rw-dot ${dot}"></i><b>${nom}</b><span>${txt}</span></div>`;
        const nom = (i) => tr('RADIO_WIZ_REMOTE').replace('{n}', i + 1);
        let rows = f.remotes.map((r, i) => r.kind === 'ok'
            ? ligne('is-ok', nom(i), `${tr('RADIO_FLEET_OK')} · ${r.rssi} ${tr('UNIT_DBM')}`)
            : ligne(r.kind === 'shift' ? 'is-shift' : 'is-no', nom(i), r.kind === 'shift' ? `${tr('RADIO_FLEET_SHIFT')} · ${r.freq.toFixed(3)}` : tr('RADIO_FLEET_OTHER'))).join('');
        if (w && ['decode', 'nonreconnue', 'ecoute', 'silence'].includes(w.etat)) rows += ligne('is-cur', nom(f.remotes.length), tr('RADIO_WIZ_PENDING'));
        box.innerHTML = `<span class="genmod-state-key">${tr('RADIO_FLEET_TESTED')}${f.remotes.length ? ' · ' + f.remotes.length : ''}</span>`
            + (rows || `<span class="rw-none">${tr('RADIO_WIZ_FLEET_NONE')}</span>`);
    }
    // Current window, proposed window and measured frequencies on one axis, bounded to what must be
    // shown (window and measures, plus a margin).
    wizChart(c) {
        const win = this.radioWindow;
        const fs = [...c.shifts, ...(c.outlier ? [c.outlier] : []), ...(win ? [win.min, win.max] : []), ...(c.prop ? [c.prop.centre - c.prop.bande / 2000, c.prop.centre + c.prop.bande / 2000] : [])];
        const lo = Math.floor((Math.min(...fs) - 0.05) * 20) / 20, hi = Math.ceil((Math.max(...fs) + 0.05) * 20) / 20;
        const X = (f) => ((f - lo) / (hi - lo) * 600).toFixed(1);
        const rect = (a, b, cls, y, h) => `<rect class="${cls}" x="${X(a)}" y="${y}" width="${Math.max(3, X(b) - X(a)).toFixed(1)}" height="${h}" rx="8"></rect>`;
        const dot = (f, cls) => `<circle class="${cls}" cx="${X(f)}" cy="70" r="8"></circle>`;
        const leg = (cls, k) => `<span><i class="${cls}"></i>${tr(k)}</span>`;
        return `<div class="rw-chart"><div class="rw-chart-head"><span class="genmod-state-key">${tr('RADIO_WIZ_CHART_TITLE')}</span></div>
            <svg viewBox="0 0 600 120" role="img" aria-label="${escAttr(tr('RADIO_WIZ_CHART_TITLE'))}">
            <path class="rw-axis" d="M0 70H600"></path>
            ${win ? rect(win.min, win.max, 'rw-win', 40, 60) : ''}
            ${c.prop ? rect(c.prop.centre - c.prop.bande / 2000, c.prop.centre + c.prop.bande / 2000, 'rw-prop', 30, 80) : ''}
            ${c.shifts.map(f => dot(f, 'rw-shift')).join('')}${c.outlier ? dot(c.outlier, 'rw-outlier') : ''}
            <text x="0" y="16">${lo.toFixed(2)}</text><text x="600" y="16" text-anchor="end">${hi.toFixed(2)} MHz</text>
            </svg><div class="rw-chart-leg">${win ? leg('rw-leg-win', 'RADIO_WIZ_LEG_CURRENT') : ''}${c.prop ? leg('rw-leg-prop', 'RADIO_WIZ_LEG_PROPOSED') : ''}${leg('rw-leg-shift', 'RADIO_FLEET_SHIFT')}${c.outlier ? leg('rw-leg-outlier', 'RADIO_WIZ_LEG_OUTLIER') : ''}</div></div>`;
    }
    get wizDecodeMs() { return 12000; }
    wizDecoder() {
        const w = this.wiz;
        if (!w) return;
        this.radioFleet.done = false;
        w.etat = 'decode'; w.depuis = Date.now(); w.dup = null;
        this.wizRender();
        if (this._wizTick) clearInterval(this._wizTick);
        this._wizTick = setInterval(() => {
            if (!this.wiz || this.wiz.etat !== 'decode') return;
            const ecoule = Date.now() - this.wiz.depuis;
            const c = get('wizChrono'), b = get('wizBarre');
            if (c) c.textContent = Math.max(0, Math.ceil((this.wizDecodeMs - ecoule) / 1000)) + ' s';
            if (b && b.firstElementChild) b.firstElementChild.style.width = Math.min(100, ecoule / this.wizDecodeMs * 100).toFixed(1) + '%';
            if (ecoule >= this.wizDecodeMs) {
                clearInterval(this._wizTick); this._wizTick = null;
                this.wiz.etat = 'nonreconnue';
                this.wizRender();
            }
        }, 250);
    }
    wizOnFrame(frame) {
        const w = this.wiz, f = this.radioFleet;
        if (!w || !f || w.etat !== 'decode' || !frame || frame.valid === false) return;
        const k = f.remotes.findIndex(r => r.kind === 'ok' && String(r.address) === String(frame.address));
        if (k >= 0) {
            w.dup = k; w.depuis = Date.now();
            this.wizRender();
            return;
        }
        if (this._wizTick) { clearInterval(this._wizTick); this._wizTick = null; }
        f.remotes.push({ kind: 'ok', address: frame.address, rssi: frame.rssi });
        w.etat = 'reconnue';
        this.wizRender();
    }
    wizEcouter() {
        const w = this.wiz;
        if (!w) return;
        w.etat = 'ecoute'; w.pas = {}; w.prec = []; w.meilleur = -100; w.depuis = Date.now();
        this.scanReset();
        this.wizRender();
        if (this._wizTick) clearInterval(this._wizTick);
        this._wizTick = setInterval(() => this.wizMajEcoute(), 250);
        putJSONSync('/beginFrequencyScan', {}, (err) => {
            if (err) { ui.serviceError(err); this.wizFermer(); return; }
        });
    }
    // 'I hear you' feedback: THE breaking point of the flow. The user holds a button while watching a
    // screen held in the other hand; without an immediate sign of life everybody lets go after three
    // seconds. Refreshed apart from the full render, which would flicker at the event rate.
    wizMajEcoute() {
        const w = this.wiz, C = this.wizConst;
        if (!w || w.etat !== 'ecoute') return;
        const ecoule = Date.now() - w.depuis;
        const el = get('wizNiveau');
        if (el) {
            const entendu = w.meilleur > C.seuil;
            el.textContent = entendu
                ? tr('RADIO_WIZ_HEARD').replace('{rssi}', w.meilleur)
                : tr('RADIO_WIZ_LISTENING');
            el.closest('.rw-listen')?.classList.toggle('is-heard', entendu);
        }
        const c = get('wizChrono');
        if (c) c.textContent = Math.floor(ecoule / 1000) + ' s';
        const b = get('wizBarre');
        if (b && b.firstElementChild)
            b.firstElementChild.style.width = Math.min(100, ecoule / C.silenceMs * 100).toFixed(1) + '%';
        this.wizVerifierDelai();
    }
    // The give-up delay is checked TWICE: here from the display timer, and from wizOnScan() on each
    // frame. The two sources fail in opposite ways:
    //   - background tab: the browser throttles setInterval (seen: 21 s shown for 36 s real, the wizard
    //     would have listened forever) while WebSocket frames keep coming;
    //   - silent socket (device not answering, scan never started): no frame arrives, only the timer can
    //     end the wait.
    // Someone holding a remote has good reasons to look elsewhere: the first case is the likelier.
    wizVerifierDelai() {
        const w = this.wiz;
        if (!w || w.etat !== 'ecoute') return;
        if (Date.now() - w.depuis > this.wizConst.silenceMs) this.wizSilence();
    }
    wizOnScan(scan) {
        const w = this.wiz;
        if (!w || w.etat !== 'ecoute') return;
        const f = parseFloat(scan.testFreq), r = parseInt(scan.testRSSI, 10);
        if (!isFinite(f) || !isFinite(r)) return;
        const k = Math.round(f * 100); // 10 kHz grid, in hundredths of MHz
        this.scanPas(w.pas, k, r, w.prec);
        w.prec = [...w.prec.slice(-1), { k, r }];
        if (r > w.meilleur) w.meilleur = r;
        this.scanStep(f, r);
        const body = get('wizBody');
        if (body) this.scanDraw(body);
        const m = this.wizFenetre();
        if (m) this.wizMesureFinie(m);
        else this.wizVerifierDelai();
    }
    // THE MIDDLE OF THE DETECTION WINDOW, NOT THE TOP OF THE PEAK. The RX filter is 100 kHz wide, so the
    // top is flat over ~70 kHz and its argmax (what the firmware publishes in scan.frequency / markFreq)
    // drifts over 40 kHz between passes for a still source. The edges drop 12 dB in a single 10 kHz step.
    // Bench measures, five passes on the same remote:
    //   argmax          433.190 / 433.200 / 433.210 / 433.230 / 433.230  -> 40 kHz spread
    //   window middle   433.210 / 433.215 / 433.215 / 433.215 / 433.220  -> 10 kHz spread
    // The remaining 10 kHz is the quantization step of the estimator, not noise. Hence scan.frequency is
    // never read here. The window WIDTH depends on the signal level: it is not a measure.
    // The Radio page scan uses this too, on the maximum seen at each step.
    wizFenetre(pas = this.wiz.pas) {
        const C = this.wizConst;
        const cles = Object.keys(pas).map(Number).sort((a, b) => a - b);
        const plages = [];
        let cur = null;
        for (const k of cles) {
            if (pas[k] > C.seuil) {
                if (cur && k - cur.fin <= 2) cur.fin = k; // tolerates ONE missing step in the middle
                else { if (cur) plages.push(cur); cur = { debut: k, fin: k }; }
            }
        }
        if (cur) plages.push(cur);
        if (!plages.length) return null;
        const pic = (p) => Math.max(...cles.filter(k => k >= p.debut && k <= p.fin).map(k => pas[k]));
        // Several sources may be in the band (a neighbor transmitting): keep the strongest.
        plages.sort((a, b) => pic(b) - pic(a));
        const p = plages[0];
        // CLOSED ON BOTH SIDES: the step before and the step after must have been VISITED and found below
        // the threshold. Otherwise we would measure the middle of a window still opening, and the center
        // would be off by half of what is missing.
        // TWO quiet steps on each side, as the merge above tolerates one: a single -100 can be a gap
        // between two frames (seen on the .42: -58 then -100 mid-plateau, 433.190 instead of ~433.22).
        const calme = (k) => pas[k] !== undefined && pas[k] <= C.seuil;
        if (![p.debut - 1, p.debut - 2, p.fin + 1, p.fin + 2].every(calme)) return null;
        return { freq: (p.debut + p.fin) / 200, rssi: pic(p), min: p.debut / 100, max: p.fin / 100 };
    }
    wizMesureFinie(m) {
        this.wizArreterBalayage();
        const win = this.radioWindow;
        const dedans = !!win && m.freq >= win.min && m.freq <= win.max;
        this.radioFleet.remotes.push({ kind: dedans ? 'other' : 'shift', freq: m.freq, rssi: m.rssi });
        const w = this.wiz, body = get('wizBody');
        w.etat = 'pose';
        this.wizMajVerrou();
        if (body) {
            this.scanMark(body, m);
            body.querySelector('#scanBestMark').removeAttribute('hidden');
            body.querySelector('#scanCursor').setAttribute('hidden', '');
            get('wizScanLeg').innerHTML = `<i class="scan-leg-best"></i>${tr('SCANFREQ_BEST')}`;
        }
        setTimeout(() => {
            if (this.wiz !== w || w.etat !== 'pose') return;
            w.etat = 'mesuree';
            this.wizRender();
        }, 2000);
    }
    wizSilence() {
        this.wizArreterBalayage();
        this.wiz.etat = 'silence';
        this.wizRender();
    }
    wizShifts() { return this.radioFleet ? this.radioFleet.remotes.filter(r => r.kind === 'shift') : []; }
    wizTerminer() {
        const w = this.wiz, f = this.radioFleet;
        if (!w || !f) return;
        if (!f.remotes.length) { this.wizFermer(); return; }
        f.done = true;
        if (!this.wizShifts().length) { w.etat = 'fin'; this.wizRender(); return; }
        const r = this.wizCalcul();
        w.etat = (r.horsPortee || this.wizSuspecte() !== null) ? 'aberrante' : 'resultat';
        this.wizRender();
    }
    // A lone reading far from a TIGHT group. A shape test, not a model fitted to one case: does removing
    // it collapse the spread? It never DECIDES, it asks the user: nothing distinguishes from outside an
    // off-center real remote from interference. Under three measures there is no group to compare with.
    wizSuspecte() {
        const shifts = this.wizShifts();
        if (shifts.length < 3) return null;
        const etendue = (l) => (Math.max(...l) - Math.min(...l)) * 1000;
        const fs = shifts.map(m => m.freq);
        const avec = etendue(fs);
        if (avec <= 100) return null; // group already tight: nothing to report
        const i = this.wizAberrante();
        const sans = etendue(fs.filter((_, k) => k !== i));
        // Removal must cut the spread by at least 70%: three truly scattered remotes remove badly, an
        // intruder removes very well.
        return (sans < 0.3 * avec) ? i : null;
    }
    // The measure farthest from the median of the others: with three or more it is the intruder; with
    // two it is arbitrary, but then there is no group to settle.
    wizAberrante() {
        const fs = this.wizShifts().map(m => m.freq);
        const med = [...fs].sort((a, b) => a - b)[Math.floor(fs.length / 2)];
        let pire = 0;
        fs.forEach((f, i) => { if (Math.abs(f - med) > Math.abs(fs[pire] - med)) pire = i; });
        return pire;
    }
    wizGarderTout() {
        this.wiz.etat = 'resultat';
        this.wizRender();
    }
    wizExclure(i) {
        const m = this.wizShifts()[i];
        this.radioFleet.remotes = this.radioFleet.remotes.filter(r => r !== m);
        this.wizTerminer();
    }
    // centre = MIDPOINT OF THE EXTREMES, which minimizes the worst-case gap, not the mean, which is
    //          pulled by grouped values.
    // bande  = what |f - centre| <= bande/2 requires for ALL remotes, i.e. (max - min) plus one scan
    //          step on each side. That 20 kHz margin comes from the MEASUREMENT RESOLUTION (10 kHz grid),
    //          not from a model fitted to one case.
    // The floor at the factory value is deliberate: with grouped remotes (the vast majority) the wizard
    // returns EXACTLY the Somfy values. It confirms instead of tinkering, and only widens when the
    // measures require it. Widening lowers sensitivity.
    wizCalcul() {
        const C = this.wizConst, fs = this.wizShifts().map(m => m.freq);
        if (!fs.length) return null;
        const win = this.radioWindow;
        if (win && this.radioFleet.remotes.some(r => r.kind === 'ok')) fs.push(win.min, win.max);
        const min = Math.min(...fs), max = Math.max(...fs);
        const etendueKHz = (max - min) * 1000;
        const voulue = Math.max(C.bwUsine, etendueKHz + 2 * C.pasKHz);
        return {
            centre: (min + max) / 2,
            bande: Math.min(Math.max(voulue, C.bwMin), C.bwMax),
            min, max, etendueKHz,
            horsPortee: voulue > C.bwMax
        };
    }
    wizAppliquer() {
        const r = this.wizCalcul();
        if (!r) { this.wizFermer(); return; }
        const put = (id, v, fn) => {
            const el = get(id);
            if (!el) return;
            el.value = v;
            // Go through the existing handlers, like applyRadioDefaults(): they format the twin numeric field
            // and redraw the graph.
            if (typeof this[fn] === 'function') this[fn](el);
        };
        put('slidRxFrequency', Math.round(r.centre * 1000), 'rxFrequencyChanged');
        put('slidRxBandwidth', Math.round(r.bande * 100), 'rxBandwidthChanged');
        this.updateRadioGraph();
        const st = get('divRadioEnableStatus');
        if (st) st.textContent = tr('RADIO_SAVE_REQUIRED');
        // CLOSE BEFORE saving: saveRadio() validates the whole panel (pins, board type, manual mode safety)
        // and shows its errors in divTransceiverSettings, i.e. BEHIND this overlay where nobody would see
        // them. Closing first makes a failure visible, in front of the filled sliders.
        this.wizFermer();
        this._wizPending = true;
        this.saveRadio();
    }
    wizMajVerrou() {
        const div = get('divRadioWizard');
        if (!div) return;
        if (this.wiz && this.wiz.etat === 'ecoute') {
            setOverlayLock(div, 'confirm', { titleKey: 'PROMPT_FREQ_SCAN_TITLE', msgKey: 'PROMPT_FREQ_SCAN_MSG' });
            // Like the scan: the close button stays active and asks for confirmation.
            div.querySelectorAll('.wiz-close').forEach(b => { b.disabled = false; });
        } else {
            clearOverlayLock(div);
        }
    }
    wizArreterBalayage() {
        // Set BEFORE the PUT: the device's final frame may arrive while the wizard closes, after this.wiz
        // has been reset to null.
        this.wizStopping = true;
        if (this._wizTick) { clearInterval(this._wizTick); this._wizTick = null; }
        putJSONSync('/endFrequencyScan', {}, (err) => {
            if (err) logger.error('Failed to end frequency scan:', err);
        });
    }
    // Called by shOverlay() on ALL exit paths (close button, backdrop, mobile swipe), so the scan cannot
    // stay active on the device after closing.
    wizAbandon() {
        if (this.wiz && this.wiz.etat === 'ecoute') this.wizArreterBalayage();
        if (this._wizTick) { clearInterval(this._wizTick); this._wizTick = null; }
        this.wiz = null;
        if (this.radioFleet && !this.radioFleet.remotes.length) this.radioFleet = null;
        this.renderRadioFleet();
    }
    wizFermer() {
        const div = get('divRadioWizard');
        this.wizAbandon();
        if (div) closeOverlay(div);
    }
    renderRadioFleet() {
        const box = get('divRadioFleet');
        if (!box) return;
        const f = this.radioFleet && this.radioFleet.remotes.length ? this.radioFleet : null;
        const off = !!this.radioOff;
        const verdict = (cls, ico, t, d, action, key) => `<div class="rd-verdict ${cls}">${ico}<div><b>${t}</b><span>${d}</span></div>${
            action ? `<button type="button" class="rd-verdict-btn" onclick="somfy.${action}">${tr(key)}</button>` : ''}</div>`;
        const svg = (id) => `<svg><use href="#svg-${id}"></use></svg>`;
        const cta = `<button type="button" class="rd-cta" onclick="somfy.radioWizard('restart');">
            <span class="rd-pulse">${svg('remote')}</span>
            <span class="rd-cta-t"><b>${tr('RADIO_FLEET_CTA')}</b><small>${tr('RADIO_FLEET_CTA_DESC')}</small></span>
            <svg class="btnArrowRight"><use href="#svg-arrowRight"></use></svg></button>`;
        if (off) { box.innerHTML = verdict('off', svg('warning'), tr('RADIO_DISABLED'), tr(this._radioFaultKey() || 'RADIO_REMOTES_OFF_DESC')); return; }
        if (!f) {
            box.innerHTML = (this._radioAfterWiz ? verdict('info', svg('info'), tr('RADIO_REMOTES_WIZ_DONE'), tr('RADIO_REMOTES_WIZ_DONE_DESC')) : '') + cta;
            return;
        }
        const ok = f.remotes.filter(r => r.kind === 'ok').length;
        const shifts = f.remotes.filter(r => r.kind === 'shift').length;
        let tete;
        if (!f.done) tete = verdict('info', svg('info'), tr('RADIO_FLEET_PAUSED'),
            tr('RADIO_FLEET_PAUSED_DESC').replace('{n}', f.remotes.length), "radioWizard('resume');", 'RADIO_FLEET_CONTINUE');
        else if (shifts) tete = verdict('warn', svg('warning'), tr('RADIO_FLEET_SHIFT_TITLE'), tr('RADIO_FLEET_SHIFT_DESC'), "radioWizard('result');", 'RADIO_FLEET_SHOW');
        else if (ok < f.remotes.length) tete = verdict('warn', svg('warning'), tr('RADIO_FLEET_OTHER_TITLE'), tr('RADIO_FLEET_OTHER_DESC'));
        else tete = verdict('ok', svg('succes'), tr('RADIO_FLEET_ALL_OK'), tr('RADIO_FLEET_ALL_OK_DESC'));
        const ligne = (r, i) => {
            const nom = tr('RADIO_WIZ_REMOTE').replace('{n}', i + 1);
            if (r.kind === 'ok') return `<div class="rd-row">${svg('remote')}<div class="rd-row-t"><b>${nom}</b><small>ID ${escHtml(String(r.address))}</small></div>`
                + `<span class="rd-sig sig-${this.rssiLevel(r.rssi)}">${r.rssi} ${tr('UNIT_DBM')}</span><svg class="rd-row-ok"><use href="#svg-succes"></use></svg></div>`;
            return `<div class="rd-row warn">${svg('remote')}<div class="rd-row-t"><b>${nom}</b><small>${tr('RADIO_FLEET_EMITS').replace('{freq}', r.freq.toFixed(3))}</small></div>`
                + `<span class="rd-row-tag">${tr(r.kind === 'shift' ? 'RADIO_FLEET_SHIFT' : 'RADIO_FLEET_OTHER')}</span></div>`;
        };
        box.innerHTML = tete
            + `<div class="rd-head"><span>${tr('RADIO_FLEET_TESTED')}</span><span>${tr('RADIO_FLEET_COUNT').replace('{n}', ok)}</span></div>`
            + `<div class="rd-rows">${f.remotes.map(ligne).join('')}</div>`
            + `<div class="rd-foot"><button type="button" class="rd-link" onclick="somfy.radioWizard('restart');">${tr('RADIO_FLEET_RESTART')}</button></div>`;
    }
    // Two links on one ruler:
    //     listening window = reception frequency  +/-  (RX bandwidth / 2)
    // the rectangle, and the transmit carrier, the solid line.
    // The WINDOW is judged against nothing: it follows remotes that drift, leaving 433.42 is legitimate.
    // Only TRANSMISSION is compared with the nearest standard (433.42 RTS, 433.92 RTV): motors do not
    // drift, and no measure is possible on a link without feedback.
    updateRadioGraph() {
        const g = (id) => document.getElementById(id);
        const freqTx = (parseFloat(g('slidFrequency')?.value) || 433000) / 1000;        // MHz
        const freqCentral = (parseFloat(g('slidRxFrequency')?.value) || 433000) / 1000; // MHz
        const bandeKHz = (parseFloat(g('slidRxBandwidth')?.value) || 5803) / 100;       // kHz
        const demi = (bandeKHz / 2) / 1000;                                             // MHz
        const fMin = freqCentral - demi, fMax = freqCentral + demi;
        const ap = this._radioApplied, rx = ap ? ap.rxFrequency : freqCentral, half = (ap ? ap.rxBandwidth : bandeKHz) / 2000;
        if (g('spanRadioListen')) g('spanRadioListen').textContent = rx.toFixed(3) + ' ' + tr('UNIT_MHZ');
        if (g('spanRadioListenRange')) g('spanRadioListenRange').textContent =
            (rx - half).toFixed(3) + ' – ' + (rx + half).toFixed(3) + ' ' + tr('UNIT_MHZ');

        // FIXED scale: the slider bounds themselves. A scale fitted to the content would stand still, the
        // drawing keeping the same look whatever is turned. Here a slider step always moves something.
        // 20 and 760 are the track origin and width in the viewBox (index.html).
        const BAS = 433.000, HAUT = 434.399;
        const X = (f) => 20 + Math.min(Math.max((f - BAS) / (HAUT - BAS), 0), 1) * 760;

        const zone = g('tunerZone');
        if (zone) {
            const x0 = X(fMin), x1 = X(fMax);
            zone.setAttribute('x', x0.toFixed(2));
            // 2 px floor: the CC1101's minimum band (58.03 kHz) is only 4% of the ruler, and a zero-width
            // rectangle would look like a rendering bug.
            zone.setAttribute('width', Math.max(x1 - x0, 2).toFixed(2));
        }
        const centre = g('tunerCenter');
        if (centre) {
            const xc = X(freqCentral).toFixed(2);
            centre.setAttribute('x1', xc); centre.setAttribute('x2', xc);
        }
        const ligneTx = g('tunerTx');
        if (ligneTx) {
            const xt = X(freqTx).toFixed(2);
            ligneTx.setAttribute('x1', xt); ligneTx.setAttribute('x2', xt);
        }
        const ref = this.nearestTxStandard(freqTx);
        const ecartKHz = Math.round((freqTx - ref) * 1000);
        const refTxt = ref.toFixed(2);
        const std = g('spanTxFreqStd');
        if (std) {
            std.hidden = ecartKHz === 0;
            std.textContent = tr('RADIO_TX_FREQ_OFFSET').replace('{d}', (ecartKHz > 0 ? '+' : '') + ecartKHz).replace('{f}', refTxt);
        }
        document.querySelectorAll('#divTransceiverSettings .rdc-preset-btn').forEach(b => {
            const on = Math.round(parseFloat(b.dataset.freq) * 1000) === Math.round(freqTx * 1000);
            b.classList.toggle('selected', on);
            b.setAttribute('aria-pressed', on);
        });

        // Bounds are shown AS IS, even outside the settable range: a wide band near an edge really
        // overflows, and rounding to 433.000 would suggest a coincidence. Only the rectangle is clamped,
        // as it cannot leave its track.
        const mhz = (v) => v.toFixed(3) + ' ' + tr('UNIT_MHZ');
        if (g('graphFreqMin')) g('graphFreqMin').textContent = mhz(fMin);
        if (g('graphFreqCentral')) g('graphFreqCentral').textContent = mhz(freqCentral);
        if (g('graphFreqMax')) g('graphFreqMax').textContent = mhz(fMax);
        // Under the ruler, the width in plain text: the value of the second slider, next to the rectangle
        // it sizes.
        if (g('tunerScaleMid')) g('tunerScaleMid').textContent =
            '↔ ' + bandeKHz.toFixed(2) + ' ' + tr('UNIT_KHZ');

        // preserveAspectRatio="none" rules out any readable <text> in the SVG: this <title> is the only
        // screen reader support.
        const title = g('radioGraphTitle');
        if (title) {
            title.textContent = tr('RADIO_TUNER_ALT')
                .replace('{min}', fMin.toFixed(3))
                .replace('{max}', fMax.toFixed(3))
                .replace('{bande}', bandeKHz.toFixed(2))
                .replace('{tx}', freqTx.toFixed(3));
        }
    }
    // ==========================================================================
    // SLIDER CHANGE -> UPDATES THE NUMBER INPUT
    // ==========================================================================
    static RADIO_SLIDERS = { frequency: ['slidFrequency', 'inputFrequency', 1000, '#,##0.000'],
        rxFrequency: ['slidRxFrequency', 'inputRxFrequency', 1000, '#,##0.000'], rxBandwidth: ['slidRxBandwidth', 'inputRxBandwidth', 100, '#,##0.00'] };
    _radioSlid(k, el) {
        const [, inp, div, mask] = Somfy.RADIO_SLIDERS[k];
        get(inp).value = (el.value / div).fmt(mask);
        this.updateRadioGraph();
    }
    frequencyChanged(el) { this._radioSlid('frequency', el); }
    rxFrequencyChanged(el) { this._radioSlid('rxFrequency', el); }
    rxBandwidthChanged(el) { this._radioSlid('rxBandwidth', el); }

    // Two Somfy standards coexist: 433.42 (RTS) and 433.92 (RTV). The protocol is set per device, so
    // it cannot decide the single transmit frequency.
    nearestTxStandard(f) {
        return [433.42, 433.92].reduce((a, b) => Math.abs(f - b) < Math.abs(f - a) ? b : a);
    }
    // Touches ONLY transmission. Like Reset, fills the slider and leaves the commit to Save; the
    // change event feeds watchDirty() (see applyRadioDefaults).
    setTxPreset(f) {
        const el = get('slidFrequency');
        if (!el) return;
        el.value = Math.round(f * 1000);
        this.frequencyChanged(el);
        el.dispatchEvent(new Event('change', { bubbles: true }));
    }

    txPowerChanged(el) {
        const lvls = this.txPowerLevels;
        get('inputTxPower').value = lvls[el.value] !== undefined ? lvls[el.value] : '';
        this.updateRadioGraph();
    }

    stepSizeChanged(el) {
        // The value goes in a <span> (#spanStepSize): write innerText, not .value. The mask matches the
        // span's data-fmtmask, as written by ui.toElement on load.
        const span = get('spanStepSize');
        if (span) span.innerText = parseInt(el.value, 10).fmt('#,##0');
    }

    // ==========================================================================
    // NUMBER INPUT (KEYBOARD) CHANGE -> UPDATES THE SLIDER
    // ==========================================================================

    // The field's own min/max are used as is: the field and the slider count in different units.
    _radioInput(k, el) {
        const [slid, , div] = Somfy.RADIO_SLIDERS[k], v = parseFloat(el.value);
        if (!isNaN(v) && v >= parseFloat(el.min) && v <= parseFloat(el.max)) {
            get(slid).value = Math.round(v * div);
            this.updateRadioGraph();
        } else {
            this.showInputError(el);
            this._radioSlid(k, get(slid));
        }
    }
    frequencyInputChanged(el) { this._radioInput('frequency', el); }
    rxFrequencyInputChanged(el) { this._radioInput('rxFrequency', el); }
    rxBandwidthInputChanged(el) { this._radioInput('rxBandwidth', el); }

    // Keyboard counterpart of txPowerChanged(). The typed value must exist IN the table (indexOf): the
    // CC1101 only takes these eleven levels, not a continuum. A refused value is flagged, then the
    // field returns to what the slider shows.
    txPowerInputChanged(el) {
        const ndx = this.txPowerLevels.indexOf(parseFloat(el.value));
        if (ndx !== -1) {
            get('slidTxPower').value = ndx;
            this.updateRadioGraph();
        } else {
            this.showInputError(el);
            this.txPowerChanged(get('slidTxPower'));
        }
    }

    showInputError(el) {
        el.classList.add('input-error');
        // Remove the class after 500 ms so the animation can replay later.
        setTimeout(() => {
            el.classList.remove('input-error');
        }, 500);
    }


    // =========================================================================
    // SECTION: ROOMS
    // =========================================================================
    procRoomAdded(room) {
        let r = _rooms.find(x => x.roomId === room.roomId);
        if (typeof r === 'undefined' || !r) {
            _rooms.push(room);
            _rooms.sort((a, b) => { return a.sortOrder - b.sortOrder });
            this.setRoomsList(_rooms);
            this.checkEmptyState();
        }
    }
    procRoomRemoved(room) {
        if (room.roomId === 0) return;
        let r = _rooms.find(x => x.roomId === room.roomId);
        if (typeof r !== 'undefined' && r.roomId === room.roomId) {
            _rooms = _rooms.filter(x => x.roomId !== room.roomId);
            _rooms.sort((a, b) => { return a.sortOrder - b.sortOrder });
            this.setRoomsList(_rooms);
            this.checkEmptyState();
            let rs = get('divRoomSelector');
            let ss = get('divShadeControls');
            let gs = get('divGroupControls');
            let ctls = ss.querySelectorAll('.somfyShadeCtl');
            for (let i = 0; i < ctls.length; i++) {
                let x = ctls[i];
                if (parseInt(x.getAttribute('data-roomid'), 10) === room.roomId)
                    x.setAttribute('data-roomid', '0');
            }
            ctls = gs.querySelectorAll('.somfyGroupCtl');
            for (let i = 0; i < ctls.length; i++) {
                let x = ctls[i];
                if (parseInt(x.getAttribute('data-roomid'), 10) === room.roomId)
                    x.setAttribute('data-roomid', '0');
            }
            if (parseInt(rs.getAttribute('data-roomid'), 10) === room.roomId) this.selectRoom(0);
        }
    }
    selectRoom(roomId) {
        document.querySelectorAll('#divHomePnl .dash-house').forEach(h => h.classList.toggle('is-active', roomId === 0));
        document.querySelectorAll('.room-pill').forEach(pill => {
            const pId = parseInt(pill.getAttribute('data-roomid'), 10);
            pill.classList.toggle('active', pId === roomId);
        });

        document.querySelectorAll('.somfyShadeCtl, #divShadeControls .dash-room-title').forEach(x => {
            const rId = parseInt(x.getAttribute('data-roomid'), 10);
            x.style.display = (roomId === 0 || rId === roomId) ? '' : 'none';
        });
        document.querySelectorAll('.somfyGroupCtl').forEach(x => {
            const rId = parseInt(x.getAttribute('data-roomid'), 10);
            x.style.display = (roomId === 0 || rId === roomId) ? '' : 'none';
        });

        const activePill = document.querySelector(`.room-pill[data-roomid="${roomId}"]`);
        if (activePill) {
            activePill.scrollIntoView({ behavior: 'smooth', inline: 'center', block: 'nearest' });
        }

        this.checkEmptyState();
    }
    // Count badge (devices + groups) of each room pill, from this.shades/this.groups rather than the
    // DOM, so it stays right when a column is hidden (no group) or filtered by room.
    updateRoomCounts() {
        const shades = this.shades || [];
        const groups = this.groups || [];
        document.querySelectorAll('.room-pill').forEach(pill => {
            const roomId = parseInt(pill.getAttribute('data-roomid'), 10);
            const countEl = pill.querySelector('.room-count');
            if (!countEl) return;
            const count = (roomId === 0)
                ? shades.length + groups.length
                : shades.filter(s => s.roomId === roomId).length + groups.filter(g => g.roomId === roomId).length;
            countEl.innerText = count;
        });
        this.syncRoomSums();
        this.renderCfgPage('room');
    }

    // =====================================================================
    // SECTION: LIST PAGES (Equipment, Groups, Rooms, Schedules, Scenes)
    // =====================================================================
    // List page engine, only used by Schedules and Scenes (the other kinds are rendered by habitation): the
    // items come from _cfgItems; filter, search and sort apply, then the identity column (capacity,
    // filters) is filled. _cfgConf().max and _cfgUsed() also feed the capacity of every kind in the
    // Settings tiles and the add menu (20-shell.js).
    _cfgConf(kind) {
        return {
            shade: { max: this.maxShades ? this.maxShades - 2 : 0 },
            group: { max: this.maxGroups ? this.maxGroups - 2 : 0 },
            room: { max: this.maxRooms ? this.maxRooms - 2 : 0 },
            schedule: { root: 'divScheduleListContainer', list: 'divScheduleList', max: this.maxSchedules || 30, modes: ['az', 'time'] },
            scene: { root: 'divSceneListContainer', list: 'divSceneList', max: this.maxScenes ? this.maxScenes - 2 : 0, modes: ['az', 'room'] }
        }[kind];
    }
    _cfgStateOf(kind) {
        if (!this._cfgState) this._cfgState = {};
        return this._cfgState[kind] || (this._cfgState[kind] = { q: '', filter: 'all' });
    }
    _cfgRoomName(roomId) {
        return (_rooms.find(r => r.roomId === roomId) || { name: tr('NO_ROOM') }).name;
    }
    _cfgItems(kind) {
        if (kind === 'scene') return this._sceneItems();
        return this._groupSchedules(this.schedules).map(g => {
            const target = this.scheduleTargetName(g);
            return {
                name: target, group: g,
                filters: [...new Set(g.steps.map(({ sc }) => sc.timeRef === 'sunrise' || sc.timeRef === 'sunset' ? 'sun' : 'time'))],
                text: `${target} ${g.name} ${g.steps.map(({ effectiveMinutes }) => formatMinutesOfDay(effectiveMinutes).main).join(' ')}`,
                html: (withTarget) => this.scheduleTileHtml(g, undefined, withTarget)
            };
        });
    }
    _cfgUsed(kind, items) {
        return kind === 'schedule' ? (this.schedules || []).length : kind === 'scene' ? (this.scenes || []).length : kind === 'room' ? _rooms.length - 1 : ((kind === 'group' ? this.groups : this.shades) || []).length;
    }
    _cfgFilters(kind, items) {
        if (kind === 'scene') return [{ key: 'all', n: items.length }];
        const count = (key) => items.filter(it => it.filters.includes(key)).length;
        return [{ key: 'all', label: tr('LIST_FILTER_ALL_M'), n: items.length }, { key: 'time', label: tr('SCHEDULE_TIME_REF_CLOCK'), n: count('time'), dot: 'accent' }, { key: 'sun', label: tr('VR_SUN'), n: count('sun'), dot: 'sun' }];
    }
    _cfgBody(kind, items, mode) {
        const head = (label, n, icon, roomId) => `<div class="cfg-tiles-title"${roomId == null ? '' : ` data-roomid="${roomId}"`}>${icon ? `<svg><use href="${icon}"></use></svg>` : ''}${escHtml(label)}<span>${n}</span></div>`;
        if (kind === 'scene') return this._sceneBody(items, mode);
        if (mode === 'time') return items.map(it => it.html(true)).join('');
        const byTarget = new Map();
        items.forEach(it => { if (!byTarget.has(it.name)) byTarget.set(it.name, []); byTarget.get(it.name).push(it); });
        return [...byTarget.keys()].sort((a, b) => a.localeCompare(b, undefined, { sensitivity: 'base', numeric: true })).map(name => {
            const g = byTarget.get(name);
            return head(name, g.length, this._scheduleTargetIcon(g[0].group)) + g.map(it => it.html()).join('');
        }).join('');
    }
    renderCfgPage(kind) {
        if (kind !== 'schedule' && kind !== 'scene') { if (typeof habitation !== 'undefined') habitation.render(); return; }
        if (kind === 'schedule') document.querySelectorAll('[data-sched-sub]').forEach(el => { el.textContent = tr('N_SCHEDULES').replace('{n}', (this.schedules || []).length); });
        const conf = this._cfgConf(kind);
        const root = get(conf.root), list = get(conf.list);
        if (!root || !list) return;
        const st = this._cfgStateOf(kind);
        const items = this._cfgItems(kind);
        const filters = this._cfgFilters(kind, items);
        if (!filters.some(f => f.key === st.filter && f.n)) st.filter = 'all';
        const q = st.q.trim().toLowerCase();
        const vis = items.filter(it => (st.filter === 'all' || it.filters.includes(st.filter)) && (!q || it.text.toLowerCase().includes(q)));
        const mode = this.syncCfgSort(kind);
        const n = items.length, used = this._cfgUsed(kind, items), max = conf.max;
        const body = n && !vis.length
            ? `<div class="cfg-nomatch"><b>${tr('LIST_NOMATCH_TITLE')}</b><span>${tr('LIST_NOMATCH_DESC')}</span><button type="button" class="gen-btn" onclick="somfy.resetCfgFilters('${kind}');">${tr('BT_SHOW_ALL')}</button></div>`
            : this._cfgBody(kind, vis, mode);
        list.innerHTML = this.cfgAddTileHtml(kind, max && used >= max) + body;
        list.classList.toggle('cfg-sort-az', mode === 'az');
        root.classList.toggle('is-empty', n === 0);

        const left = Math.max(0, max - used);
        root.querySelector('.gen-cap-n').innerHTML = max ? `${used} <small>${tr('LIST_CAP_OF').replace('{MAX}', max)}</small>` : `${n}`;
        root.querySelector('.gen-cap-left').textContent = max ? tr(left === 1 ? 'LIST_CAP_FREE_ONE' : 'LIST_CAP_FREE_MANY').replace('{N}', left) : '';
        root.querySelector('.gen-cap').classList.toggle('is-full', !!max && left === 0);
        root.querySelector('.gen-meter i').style.width = max ? `${Math.min(100, Math.round(used / max * 100))}%` : '0';
        if (kind === 'schedule') root.querySelector('.gen-filters-list').innerHTML = filters.map(f => `<button type="button" class="gen-filter${f.warn ? ' is-warn' : ''}${st.filter === f.key ? ' on' : ''}" data-dot="${f.key === 'all' ? 'all' : f.dot || ''}" aria-pressed="${st.filter === f.key}" onclick="somfy.setCfgFilter('${kind}', '${f.key}');"><i class="gen-filter-dot"></i>${escHtml(f.label)}<span class="gen-filter-n">${f.n}</span></button>`).join('');
        // Schedules: the note only matters while the location is missing.
        if (kind === 'schedule') root.querySelector('.gen-hero-note').hidden = !!this._sunTimesToday();
        root.querySelector('.gen-hero-menu').classList.toggle('has-query', !!q || st.filter !== 'all');
        root.querySelector('.tools-more-btn')?.classList.toggle('has-query', st.filter !== 'all');
        if (kind === 'scene') {
            this._sceneFit();
            if (!this._sceneRo && window.ResizeObserver) {
                let w = 0;
                (this._sceneRo = new ResizeObserver(([e]) => { if (e.contentRect.width !== w) { w = e.contentRect.width; this._sceneFit(); } })).observe(list);
            }
        }
    }
    setCfgFilter(kind, key) {
        const st = this._cfgStateOf(kind);
        st.filter = st.filter === key && key !== 'all' ? 'all' : key;
        this.renderCfgPage(kind);
    }
    setCfgSearch(kind, value) {
        this._cfgStateOf(kind).q = value;
        this.renderCfgPage(kind);
    }
    resetCfgFilters(kind) {
        const st = this._cfgStateOf(kind);
        st.q = '';
        st.filter = 'all';
        const input = get(this._cfgConf(kind).root).querySelector('.gen-search-input');
        if (input) input.value = '';
        this.renderCfgPage(kind);
    }
    // PC and tablet: the filters live in a ⋮ menu right of the sort (flat on mobile).
    toggleCfgFilters(kind) {
        const box = get(this._cfgConf(kind).root).querySelector('.tools-more');
        const btn = box.querySelector('.tools-more-btn');
        const open = box.classList.toggle('is-open');
        btn.setAttribute('aria-expanded', open);
        if (!open) return;
        const close = (e) => {
            if (box.contains(e.target)) return;
            box.classList.remove('is-open');
            btn.setAttribute('aria-expanded', false);
            document.removeEventListener('pointerdown', close, true);
        };
        document.addEventListener('pointerdown', close, true);
    }
    // Mobile: search and sort live in a ⋮ menu at the end of the title row.
    toggleCfgTools(kind) {
        const root = get(this._cfgConf(kind).root);
        const btn = root.querySelector('.gen-hero-menu');
        const open = !root.classList.contains('tools-open');
        root.classList.toggle('tools-open', open);
        btn.setAttribute('aria-expanded', open);
        if (!open) return;
        root.querySelector('.gen-search-input').focus();
        const close = (e) => {
            if (root.querySelector('.gen-tools').contains(e.target) || btn.contains(e.target)) return;
            root.classList.remove('tools-open');
            btn.setAttribute('aria-expanded', false);
            document.removeEventListener('pointerdown', close, true);
        };
        document.addEventListener('pointerdown', close, true);
    }
    cfgNoteAction(kind) {
        if (kind === 'schedule') confirmDiscardChanges(() => { activateGrpid('divSystemOptions'); general.showGeneralTab(0); });
    }
    cfgSortMode(kind) {
        let mode = null;
        try { mode = localStorage.getItem('cfgSort.' + kind); } catch (e) { mode = null; }
        const modes = this._cfgConf(kind).modes;
        return modes.includes(mode) ? mode : modes[0];
    }
    setCfgSort(kind, mode) {
        try { localStorage.setItem('cfgSort.' + kind, mode); } catch (e) { }
        this.renderCfgPage(kind);
    }
    syncCfgSort(kind) {
        const mode = this.cfgSortMode(kind);
        document.querySelectorAll(`.cfg-sort[data-kind="${kind}"] button`).forEach(b => {
            const on = b.dataset.sort === mode;
            b.classList.toggle('on', on);
            b.setAttribute('aria-pressed', on ? 'true' : 'false');
        });
        return mode;
    }
    // Redraws from the model the list page and what depends on it on the dashboard.
    _cfgRefresh(kind) {
        const active = parseInt(document.querySelector('.room-pill.active')?.dataset.roomid || '0', 10);
        if (kind === 'room') this.setRoomsList(_rooms.filter(r => r.roomId !== 0));
        if (kind !== 'group') this.setShadesList(this.shades || []);
        if (kind !== 'shade') this.setGroupsList(this.groups || []);
        this.updateRoomCounts();
        if (active && _rooms.some(r => r.roomId === active)) this.selectRoom(active);
    }
    // The whole tile opens the record: the menu only carries what a tile click does not do.
    cfgTileMenu(deleteJs, extraHtml = '', deleteKey = 'BT_DELETE') {
        return `<div class="cfg-tile-menu overlayHeader-dropdown-container" onclick="event.stopPropagation();">
        <button type="button" class="cfg-tile-more" title="${tr('OPTION')}" onclick="somfy.toggleTileMenu(this);"><svg><use href="#svg-menuVertical"></use></svg></button>
        <div class="overlayHeader-dropdown-menu">
        ${extraHtml}
        <div class="dropdown-item is-danger" onclick="this.parentElement.classList.remove('show'); ${deleteJs};"><svg><use href="#svg-trash"></use></svg>${tr(deleteKey)}</div>
        </div>
        </div>`;
    }
    shadeTypeKey(shadeType) {
        return document.querySelector(`#selShadeType option[value="${shadeType}"]`)?.getAttribute('tr') || '';
    }
    groupMemberNames(group) {
        return (group.linkedShades || []).map(m => ((this.shades || []).find(x => x.shadeId === m.shadeId) || m).name || '');
    }
    toggleTileMenu(btn) {
        const menu = btn.nextElementSibling;
        document.querySelectorAll('.overlayHeader-dropdown-menu.show').forEach(m => { if (m !== menu) m.classList.remove('show'); });
        menu.classList.toggle('show');
    }
    cfgAddTileHtml(kind, full) {
        const conf = {
            schedule: ['somfy.openEditScheduleGroup();', `<span tr="SCHEDULE_ADD">${tr('SCHEDULE_ADD')}</span><small tr="LIST_ADD_SCHEDULE_DESC">${tr('LIST_ADD_SCHEDULE_DESC')}</small>`],
            scene: ['somfy.openEditScene();', `<span tr="SCENE_ADD">${tr('SCENE_ADD')}</span><small tr="LIST_ADD_SCENE_DESC">${tr('LIST_ADD_SCENE_DESC')}</small>`]
        }[kind];
        return `<button type="button" class="cfg-tile cfg-tile-add" onclick="${conf[0]}"${full ? ' disabled' : ''}><svg><use href="#svg-add"></use></svg>${conf[1]}</button>`;
    }

    setRoomsList(rooms) {
        const homeName = tr('NO_ROOM');
        const slider = get('divRoomSelector');
        let divPills = `<div class="room-pill active" data-roomid="0" onclick="somfy.selectRoom(0)"><small class="room-pill-sum">${tr('DASH_SHOW_ALL')}</small></div>`;
        let divOpts = `<option value="0">${homeName}</option>`;
        _rooms = [{ roomId: 0, name: homeName }];

        this._dashSort(rooms);
        rooms.forEach(room => {
            divPills += `<div class="room-pill animScale" data-roomid="${room.roomId}" onclick="somfy.selectRoom(${room.roomId})"><span class="room-pill-name">${escHtml(room.name)}</span><span class="room-count">0</span><small class="room-pill-sum"></small></div>`;
            divOpts += `<option value="${room.roomId}">${escHtml(room.name)}</option>`;
            _rooms.push(room);
        });

        slider.innerHTML = divPills;
        slider.style.display = 'flex';

        const navContainer = document.querySelector('.room-nav-container');
        if(navContainer) navContainer.style.display = rooms.length === 0 ? 'none' : 'flex';
        const roomsRow = document.querySelector('.dash-rooms-row');
        if (roomsRow) roomsRow.hidden = rooms.length === 0;
        get('divHomePnl').classList.toggle('no-rooms', rooms.length === 0);
        document.querySelector('.dash-rooms-label .dash-rooms-count').textContent = tr('N_ROOMS').replace('{n}', rooms.length);

        get('selShadeRoom').innerHTML = divOpts;
        get('selGroupRoom').innerHTML = divOpts;
        get('selSceneRoom').innerHTML = divOpts;

        this.checkEmptyState();
        this.updateRoomCounts();

        this.initHorizontalScroll(slider);
    }
    // Horizontally scrolling row: side fades set on the parent (mask-* classes), mouse wheel and drag.
    // Used by the room bar (#divRoomSelector).
    initHorizontalScroll(c) {
        if (!c) return;

        // setRoomsList() calls this again on every room list refresh, on the same element (never
        // recreated, only its innerHTML changes): bind the listeners once per element, otherwise they pile
        // up (the wheel would scroll N times faster after N refreshes).
        if (!c._scrollInit) {
            c._scrollInit = true;

            // Stored on the element so it can be called again (resize, next render) without rebinding.
            c._updateScrollMasks = () => {
                const parent = c.parentElement;
                if (!parent) return;

                const maxScroll = c.scrollWidth - c.clientWidth;

                if (maxScroll <= 5) {
                    parent.classList.remove('mask-right', 'mask-both', 'mask-left');
                    parent.classList.add('mask-none');
                    return;
                }

                const currentScroll = c.scrollLeft;
                const isAtStart = currentScroll <= 5;
                const isAtEnd = currentScroll >= maxScroll - 5;

                parent.classList.remove('mask-none', 'mask-right', 'mask-both', 'mask-left');
                parent.classList.add(isAtStart ? 'mask-right' : (isAtEnd ? 'mask-left' : 'mask-both'));
            };

            // Throttled with requestAnimationFrame: a scroll (wheel, touch, drag) can fire much faster than
            // the screen refresh.
            let scrollTicking = false;
            c.addEventListener('scroll', () => {
                if (scrollTicking) return;
                scrollTicking = true;
                requestAnimationFrame(() => { c._updateScrollMasks(); scrollTicking = false; });
            }, { passive: true });

            // Recompute on resize (mobile rotation, sidebar fold, browser zoom...): the number of visible
            // pills may change without the room list being re-rendered.
            window.addEventListener('resize', () => c._updateScrollMasks());

            // A tab loaded in the background (or minimized) suspends requestAnimationFrame: the update
            // scheduled by _scheduleScrollMaskUpdate() only runs once back in the foreground.
            document.addEventListener('visibilitychange', () => {
                if (document.visibilityState === 'visible') c._updateScrollMasks();
            });

            // Wheel scroll only when the bar really overflows, so the page's vertical scroll is not captured
            // when everything already fits.
            c.addEventListener('wheel', (e) => {
                if (!e.deltaY) return;
                if (c.scrollWidth - c.clientWidth <= 5) return;
                e.preventDefault();
                c.scrollLeft += e.deltaY * 2.5;
            }, { passive: false });

            // Mouse drag-to-scroll (PC)
            let isDown = false, startX, scrollLeft;
            c.onmousedown = (e) => {
                isDown = true;
                c.style.cursor = 'grabbing';
                startX = e.pageX - c.offsetLeft;
                scrollLeft = c.scrollLeft;
            };

            const stop = () => {
                isDown = false;
                c.style.cursor = 'grab';
            };
            c.onmouseleave = c.onmouseup = stop;

            c.onmousemove = (e) => {
                if (!isDown) return;
                e.preventDefault();
                c.scrollLeft = scrollLeft - (e.pageX - c.offsetLeft - startX) * 1.5;
            };
        }

        // Recompute after each (re)render: the number or width of the pills may have changed (room added or
        // removed, language change...).
        this._scheduleScrollMaskUpdate(c);
    }
    // Let the browser lay out the injected innerHTML before measuring scrollWidth: double rAF normally;
    // in a background tab requestAnimationFrame is suspended until the tab is visible again (covered by
    // the visibilitychange listener), so use a plain setTimeout instead.
    _scheduleScrollMaskUpdate(c) {
        if (!c || !c._updateScrollMasks) return;
        if (document.visibilityState === 'hidden') {
            setTimeout(() => c._updateScrollMasks(), 100);
        } else {
            requestAnimationFrame(() => requestAnimationFrame(() => c._updateScrollMasks()));
        }
    }

    showEditRoom(bShow) {
        closeOverlay(get('divLinkRepeater'));
        // Unlike devices and groups, a room is edited in a modal built on the fly (RoomOverlay ->
        // #divEditRoomOverlay), not in an in-place panel: there is nothing to show here.
        let el = get('divRoomListContainer');
        if (el) el.style.display = bShow ? 'none' : '';
        if (bShow) {
            this.showEditGroup(false);
            this.showEditShade(false);
        }
    }
    openEditRoom(roomId) {
        // Normal opening (from the room list): never a return to a device or group.
        this._roomInlineReturnContext = null;
        confirmDiscardChanges(() => this._openEditRoom(roomId));
    }
    // Room created on the fly from a device or group record (+ button next to the room selector):
    // deliberately skips confirmDiscardChanges, the original form stays open behind and its changes must
    // not be questioned. `context` tells which selector to reselect after creation.
    openAddRoomInline(context) {
        this._roomInlineReturnContext = context;
        this._openEditRoom(undefined);
    }
    _openEditRoom(roomId) {
        if (typeof roomId === 'undefined') {
            if (_rooms.length - 1 >= (this.maxRooms ? this.maxRooms - 2 : 30)) {
                ui.errorMessage(get('divSomfySettings'), tr('ERR_ROOM_LIMIT_REACHED'));
                return;
            }
            getJSONSync('/getNextRoom', (err, room) => {
                if (err) ui.serviceError(err);
                else {
                    room.name = '';
                    this.RoomOverlay('*', room);
                }
            });
        }
        else {
            getJSONSync(`/room?roomId=${roomId}`, (err, room) => {
                if (err) ui.serviceError(err);
                else {
                    this.RoomOverlay(roomId, room);
                }
            });
        }
    }

    // =====================================================================
    // SECTION: ROOM WINDOW (create, edit, create from a record)
    // =====================================================================
    // A room only has a name: its content is the roomId of each device and group. The window lists them
    // as checkboxes, then saves each moved item with only its roomId (fromJSON only touches the fields
    // present). `inline`: called from the + of a record, it keeps only the name and reselects the new
    // room in the record left behind.
    RoomOverlay(roomId, roomData) {
        if (get('divEditRoomOverlay')) return;
        const isEdit = roomId && roomId !== '*';
        const ctx = isEdit ? null : this._roomInlineReturnContext;
        const mode = isEdit ? 'edit' : ctx ? 'inline' : 'create';
        const rid = isEdit ? parseInt(roomId, 10) : 0;
        const formName = ctx === 'gsetup' ? (groupSetup.c?.name || '').trim() : ctx === 'ssetup' ? (shadeSetup.c?.name || '').trim() : ctx ? (get(ctx === 'group' ? 'fldGroupName' : 'fldShadeName')?.value || '') : '';
        const items = mode === 'inline' ? [] : [
            ...(this.shades || []).map(s => ({ kind: 'shade', id: s.shadeId, name: s.name, roomId: s.roomId, type: tr(this.shadeTypeKey(s.shadeType) || ''), icon: (this.shadeTypes.find(x => x.type === s.shadeType) || { indic: 'svg-indicRoller' }).indic })),
            ...(this.groups || []).map(g => ({ kind: 'group', id: g.groupId, name: g.name, roomId: g.roomId, type: tr('GROUP_LABEL'), icon: 'svg-group' }))
        ].map(it => Object.assign(it, { on: isEdit && it.roomId === rid })).sort((a, b) => (a.name || '').localeCompare(b.name || '', undefined, { sensitivity: 'base', numeric: true }));
        const savedName = isEdit ? (roomData.name || '') : '';
        const maxRooms = this.maxRooms ? this.maxRooms - 2 : 30;
        const nRooms = _rooms.length - 1;
        const presets = mode === 'edit' ? '' : `<div class="room-win-presets">${Array.from({ length: 8 }, (_, i) => `<button type="button" class="room-win-preset" data-preset>${tr(`ROOM_PRESET_${i}`)}</button>`).join('')}</div>`;
        const content = mode === 'inline'
            ? `<p class="room-win-info"><svg><use href="#svg-info"></use></svg><span id="roomWinInfo"></span></p>`
            : `<div class="room-win-label"><b id="roomWinCount"></b><span>${tr('ROOM_WIN_CONTENT_HINT')}</span></div><div class="room-win-items" id="roomWinItems"></div>`;

        const div = document.createElement('div');
        div.id = 'divEditRoomOverlay';
        div.className = 'modal-overlay genmod-overlay';
        div.innerHTML = `<div class="message-content genmod-window">${genModalShell({
            id: 'roomWin',
            icon: 'svg-navRoom',
            skin: 'piece',
            titleKey: isEdit ? 'ROOM_TITLE_EDIT' : 'ROOM_TITLE_ADD',
            descKey: isEdit ? 'ROOM_TITLE_EDIT_DESC' : 'ROOM_TITLE_ADD_DESC',
            sectionKey: { edit: 'ROOM_WIN_SECTION_EDIT', create: 'ROOM_WIN_SECTION_ADD', inline: 'ROOM_WIN_SECTION_INLINE' }[mode],
            stateKey: tr(isEdit ? 'ROOM_WIN_STATE_CONTENT' : ctx ? 'ROOM_WIN_STATE_FOR' : 'SUBTAB_ROOMS'),
            stateValue: '',
            hintKey: 'ROOM_WIN_HINT_NAME',
            footId: 'roomWinFoot',
            bodyHtml: `<div class="gen-field">
            <label class="gen-field-label" for="fldRoomName">${tr('NAME')}</label>
            <div class="gen-input-box dirty-target"><input id="fldRoomName" class="gen-input" type="text" maxlength="20" placeholder="${tr('ROOM_NAME_PHL')}"></div>
            </div>${presets}${content}`
        })}</div>`;
        const foot = div.querySelector('#roomWinFoot');
        foot.innerHTML = isEdit
            ? `<button type="button" class="gen-btn genmod-btn-danger" id="btnRoomDelete">${tr('BT_DELETE')}</button><button type="button" class="gen-btn gen-btn-primary" id="btnSaveRoom">${tr('BT_SAVE')}</button>`
            : `<button type="button" class="gen-btn" data-genmod-close>${tr('BT_CANCEL')}</button><button type="button" class="gen-btn gen-btn-primary" id="btnSaveRoom">${tr(ctx ? 'BT_CREATE_CHOOSE' : 'BT_CREATE')}</button>`;
        const input = div.querySelector('#fldRoomName');
        input.value = savedName;

        // Texts via textContent only: the names are typed by the user.
        const render = () => {
            const name = input.value.trim();
            const inside = items.filter(it => it.on);
            const moved = items.filter(it => it.on !== (isEdit && it.roomId === rid));
            const changes = moved.length + (name !== savedName ? 1 : 0);
            if (isEdit) div.querySelector('.genmod-side-title').textContent = name || tr('ROOM_TITLE_EDIT');
            const nS = inside.filter(it => it.kind === 'shade').length;
            const state = isEdit ? tr('LIST_ROOM_STATS').replace('{S}', nS).replace('{G}', inside.length - nS)
                : ctx ? formName : `${nRooms} ${tr('LIST_CAP_OF').replace('{MAX}', maxRooms)}`;
            div.querySelector('#roomWinState .genmod-state-val').textContent = state;
            const count = div.querySelector('#roomWinCount');
            if (count) count.textContent = tr('ROOM_WIN_CONTENT').replace('{N}', inside.length);
            const info = div.querySelector('#roomWinInfo');
            if (info) info.textContent = tr('ROOM_WIN_INLINE_INFO').replace('{NAME}', formName);
            const list = div.querySelector('#roomWinItems');
            if (list) {
                list.innerHTML = items.map((it, i) => `<button type="button" class="room-win-item${it.on ? ' on' : ''}" data-item="${i}" aria-pressed="${it.on}">
                <span class="room-win-item-icon"><svg><use href="#${it.icon}"></use></svg></span>
                <span class="room-win-item-text"><b></b><small></small></span>
                <span class="room-win-item-box"><svg><use href="#svg-check"></use></svg></span></button>`).join('');
                items.forEach((it, i) => {
                    const el = list.querySelector(`[data-item="${i}"]`);
                    const where = it.on
                        ? (isEdit && it.roomId === rid ? tr('ROOM_WIN_HERE') : it.roomId ? tr('ROOM_WIN_LEAVES').replace('{ROOM}', this._cfgRoomName(it.roomId)) : tr('ROOM_WIN_COMES'))
                        : (isEdit && it.roomId === rid ? tr('ROOM_WIN_OUT') : it.roomId ? tr('ROOM_WIN_IN').replace('{ROOM}', this._cfgRoomName(it.roomId)) : tr('NO_ROOM'));
                    el.querySelector('b').textContent = it.name;
                    el.querySelector('small').textContent = `${it.type} · ${where}`;
                    el.querySelector('small').classList.toggle('is-move', moved.includes(it));
                });
            }
            let hint;
            if (!name) hint = tr('ROOM_WIN_HINT_NAME');
            else if (isEdit) hint = changes ? tr('ROOM_WIN_HINT_CHANGES').replace('{N}', changes) : tr('ROOM_WIN_HINT_NONE');
            else if (ctx) hint = tr('ROOM_WIN_HINT_INLINE').replace('{NAME}', formName);
            else hint = inside.length ? tr('ROOM_WIN_HINT_FILL').replace('{N}', inside.length) : tr('ROOM_WIN_HINT_LATER');
            div.querySelector('#roomWinHint').textContent = hint;
            div.querySelector('#btnSaveRoom').disabled = !name || (isEdit && !changes);
            // The exit guard (requestCloseOverlay) reads .is-dirty inside the window.
            div.querySelector('.gen-input-box').classList.toggle('is-dirty', changes > 0 || (!isEdit && !!name));
        };

        shOverlay(div);
        render();
        input.addEventListener('input', render);
        div.onclick = (e) => {
            const t = e.target;
            if (t.closest('[data-genmod-close]')) { requestCloseOverlay(div, () => { this._roomInlineReturnContext = null; }); return; }
            const preset = t.closest('[data-preset]');
            if (preset) { input.value = preset.textContent; render(); return; }
            const item = t.closest('[data-item]');
            if (item) { const it = items[+item.dataset.item]; it.on = !it.on; render(); return; }
            if (t.closest('#btnRoomDelete')) { closeOverlay(div); this.deleteRoom(rid); return; }
            if (t.closest('#btnSaveRoom')) this.saveRoom(div, { isEdit, rid, ctx, items, name: input.value.trim(), nameChanged: input.value.trim() !== savedName });
        };
    }
    saveRoom(div, o) {
        if (!o.name || o.name.length > 20) return ui.errorMessage(get('divSomfySettings'), tr('ERR_ROOM_NAME_INVALID'));
        const moves = (roomId) => o.items.filter(it => it.on !== (o.isEdit && it.roomId === o.rid)).map(it => ({
            url: it.kind === 'shade' ? '/saveShade' : '/saveGroup',
            body: Object.assign(it.kind === 'shade' ? { shadeId: it.id } : { groupId: it.id }, { roomId: it.on ? roomId : 0 })
        }));
        const finish = (roomId, ops) => this._putSequence(ops, (err) => {
            if (err) ui.serviceError(err);
            else ui.toast(tr(o.isEdit ? 'MSG_SAVE_SUCCESS' : 'MSG_ADD_SUCCESS'));
            clearDirty(div);
            closeOverlay(div);
            const ctx = o.ctx;
            this._roomInlineReturnContext = null;
            this.updateRoomsList(() => {
                if (ops.some(op => op.url === '/saveShade')) this.updateShadeList();
                if (ops.some(op => op.url === '/saveGroup')) this.updateGroupList();
                if (!ctx) return;
                // 'Create a group' and 'Add a device' wizards: they redraw their selector from _rooms.
                if (ctx === 'gsetup') { if (groupSetup.c) { groupSetup.c.roomId = roomId; groupSetup.renderWiz(); } return; }
                if (ctx === 'ssetup') { if (shadeSetup.c) { shadeSetup.c.roomId = roomId; shadeSetup.renderWiz(); } return; }
                // Created from a record: the new option must exist before being selected.
                const sel = get(ctx === 'group' ? 'selGroupRoom' : 'selShadeRoom');
                if (!sel) return;
                sel.value = roomId;
                sel.dispatchEvent(new Event('change', { bubbles: true }));
            });
        });
        if (o.isEdit) {
            const ops = (o.nameChanged ? [{ url: '/saveRoom', body: { roomId: o.rid, name: o.name } }] : []).concat(moves(o.rid));
            finish(o.rid, ops);
            return;
        }
        putJSONSync('/addRoom', { name: o.name }, (err, room) => {
            if (err) { ui.serviceError(err); return; }
            finish(room.roomId, moves(room.roomId));
        });
    }
    deleteRoom(roomId) {
        let valid = true;
        if (isNaN(roomId) || roomId >= 255 || roomId <= 0) {
            ui.errorMessage(tr('ERR_ROOM_ID_REQUIRED'));
            valid = false;
        }
        if (valid) {
            getJSONSync(`/room?roomId=${roomId}`, (err, room) => {
                if (err) ui.serviceError(err);
                else {
                    ui.confirm({ level: 'danger', icon: 'svg-trash', title: tr('PROMPT_DELETE_NAMED').replace('{name}', room.name),
                        desc: `<p>${tr('PROMPT_DELETE_ROOM_WARNING')}</p>`, confirm: tr('BT_DELETE_ROOM') }).then(ok => {
                        if (!ok) return;
                        putJSONSync('/deleteRoom', { roomId: roomId }, (err) => {
                            if (err) return ui.serviceError(err);
                            this.updateRoomsList();
                            if ((this.scenes || []).some(sc => sc.roomId === roomId)) this.updateSceneList();
                        });
                    });
                }
            });
        }
    }
    updateRoomsList(cb) {
        getJSONSync('/rooms', (err, shades) => {
            if (err) {
                logger.error('Failed to load rooms:', err);
                ui.serviceError(err);
            }
            else {
                this.setRoomsList(shades);
                if (typeof cb === 'function') cb();
            }
        });
    }

    // =========================================================================
    // SECTION: EQUIPMENT (DEVICES/SHADES)
    // =========================================================================

    setShadesList(shades) {
        this.shades = shades;
        let divCtl = '';
        this._dashSort(shades);
        logger.debug('Shade list updated,', shades.length, 'shades');
        let roomId = document.querySelector('.room-pill.active') ? parseInt(document.querySelector('.room-pill.active').getAttribute('data-roomid'), 10) : 0;
        const byRoom = new Map(), flat = [];
        for (let i = 0; i < shades.length; i++) {
            let shade = shades[i];
            let room = _rooms.find(x => x.roomId === shade.roomId) || { roomId: 0, name: '' };
            const card = this.dashCardHtml(shade, roomId === 0 || roomId === room.roomId);
            if (!byRoom.has(shade.roomId)) byRoom.set(shade.roomId, []);
            byRoom.get(shade.roomId).push(card);
            flat.push(card);
        }
        const roomOrder = _rooms.map(r => r.roomId).filter(id => byRoom.has(id));
        byRoom.forEach((v, id) => { if (!roomOrder.includes(id)) roomOrder.push(id); });
        const withTitles = _rooms.length > 1;
        if (general._dashOrder & 2) divCtl = flat.join('');
        else roomOrder.forEach(id => {
            const cards = byRoom.get(id);
            if (withTitles) {
                const room = _rooms.find(r => r.roomId === id) || { name: tr('NO_ROOM') };
                const vis = roomId === 0 || roomId === id ? '' : 'display:none';
                divCtl += `<div class="dash-room-title" data-roomid="${id}" style="${vis}"><span>${escHtml(room.name)}</span><span class="dash-room-count"></span></div>`;
            }
            divCtl += cards.join('');
        });
        this.syncVRLayout();
        this.renderCfgPage('shade');
        let shadeControls = get('divShadeControls');
        shadeControls.innerHTML = divCtl;
        this._artRO?.disconnect();
        this._artRO = new ResizeObserver(list => {
            const names = list.filter(e => e.target.classList.contains('shadectl-name'));
            const over = names.map(e => e.target.firstElementChild.scrollWidth - e.target.clientWidth);
            names.forEach((e, i) => this.ccMarquee(e.target, over[i]));
            list.forEach(e => {
                const el = e.target;
                if (el.classList.contains('shadectl-name')) return;
                const id = parseInt(el.closest('[data-shadeid]').dataset.shadeid, 10), sh = (this.shades || []).find(s => s.shadeId === id);
                if (sh) this.dashDrawArt(el, sh, 0, e.contentRect);
            });
        });
        shadeControls.querySelectorAll('.dcard-art, .cc-art, :is(.cc, .dcard-name) .shadectl-name').forEach(el => this._artRO.observe(el));
        this.checkEmptyState();
        this.bindShadeCmdButtons(shadeControls);
        shadeControls.onclick = (e) => this.dashCardClick(e, 'shade');
        this.applyDashHidden();
        this.updateRoomCounts();
        this._syncScheduleIndicators();
    }
    dashCardHtml(shade, visible) {
        const id = shade.shadeId, type = shade.shadeType;
        const toggle = this.toggleShadeTypes.includes(type), dry = this.dryContactShadeTypes.includes(type);
        const hasMy = this.shadeTypeSupportsMy(type) && !dry;
        const p = shade.flipPosition ? 100 - shade.position : shade.position, t = shade.tiltType ? shade.tiltPosition : 0;
        const tiltOnly = shade.tiltType === 3, flip = shade.tiltType > 0 && !tiltOnly;
        const ico = (d, slat) => `<svg class="dcard-chev" viewBox="0 0 24 24" aria-hidden="true"><path d="${d === 'up' ? 'M6 15l6-6 6 6' : 'M6 9l6 6 6-6'}"/></svg>`
            + (slat ? `<svg class="dcard-slat" viewBox="0 0 24 24" aria-hidden="true"><path d="${d === 'up' ? 'M5 10.5 19 6M5 15.5 19 11M5 20.5 19 16' : 'M5 6l14 4.5M5 11l14 4.5M5 16l14 4.5'}"/></svg>` : '');
        const use = (sym) => `<svg aria-hidden="true"><use href="#${sym}"></use></svg>`;
        const btn = (cmd, label, icon, cls) => `<button type="button" class="cmd-button dcard-kb${cls || ''}" data-cmd="${cmd}" data-shadeid="${id}" aria-label="${label}">${icon}</button>`;
        let trio;
        if (toggle) trio = btn('toggle', tr('VR_TOGGLE'), use('svg-toggle'));
        else if (dry) trio = btn('up', tr('IS_ON'), use('svg-power')) + btn('down', tr('IS_OFF'), use('svg-powerOff'));
        else {
            const awn = type === 3, slat = shade.tiltType > 0;
            trio = btn('up', tr(awn ? 'SETUP_DO_RETRACT' : 'BT_OPEN'), ico('up', slat))
                + btn('my', hasMy ? 'My' : tr('BT_STOP'), '<span class="dcard-my">my</span><i class="dcard-sq"></i>', ` is-mid${hasMy ? '' : ' no-my'}`)
                + btn('down', tr(awn ? 'SETUP_DO_DEPLOY' : 'BT_CLOSE'), ico('down', slat));
        }
        const attrs = ` data-shadeid="${id}" data-roomid="${shade.roomId}" data-direction="${shade.direction}" data-remoteaddress="${shade.remoteAddress}" data-position="${shade.position}" data-target="${shade.target}" data-mypos="${shade.myPos}" data-mytiltpos="${shade.myTiltPos}" data-shadetype="${type}" data-tilt="${shade.tiltType}" data-tiltposition="${shade.tiltPosition}" data-tilttarget="${shade.tiltTarget}" data-tiltdirection="${shade.tiltDirection || 0}" data-flipposition="${shade.flipPosition ? 'true' : 'false'}" data-windy="${(shade.flags & 0x10) === 0x10 ? 'true' : 'false'}" data-sunny="${(shade.flags & 0x20) === 0x20 ? 'true' : 'false'}" data-open="${this.dashIsOpen(shade) ? 'true' : 'false'}" data-tmode="${tiltOnly ? 'tilt' : 'pos'}"`;
        if (get('divHomePnl')?.classList.contains('dash-compact-shades')) {
            const tool = flip ? `<button type="button" class="dcard-sun-btn cc-flip" aria-pressed="false" aria-label="${tr('SETUP_T_TILT')}" onclick="somfy.dashTiltMode(${id});"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v16M8 8l4-4 4 4M8 16l4 4 4-4"/></svg></button>` : '';
            return `<div class="somfyShadeCtl dcard cc" style="${visible ? '' : 'display:none'}"${attrs}>
            <div class="cc-head"><span class="cc-art">${dashScene.tileArt()}${this.ccSunHtml(`data-shadeid="${id}" data-on="${(shade.flags & 0x01) ? 'true' : 'false'}"`, shade.sunSensor)}</span>
            <button type="button" class="gcard-name" onclick="somfy.openCardSheet('shade', ${id});"><span class="shadectl-name"><span>${escHtml(shade.name)}</span></span><span class="cc-state">${this.dashChipHtml(shade)}</span></button>${tool}</div>
            <div class="cc-meta">${this.ccBarsHtml(shade)}</div>
            <div class="dcard-trio">${trio}</div>
            </div>`;
        }
        const mode = flip ? `<button type="button" class="dcard-flip" aria-pressed="false" aria-label="${tr('SETUP_T_TILT')}" onclick="somfy.dashTiltMode(${id});"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v16M8 8l4-4 4 4M8 16l4 4 4-4"/></svg></button>` : '';
        return `<div class="somfyShadeCtl dcard${flip ? ' has-flip' : ''}" style="${visible ? '' : 'display:none'}"${attrs}>
            <div class="dcard-art${dashScene.tileArtClass(type)}">${dashScene.tileArt(shade, p)}${this.dashChipHtml(shade)}
            <button type="button" class="cmd-button button-sunflag dcard-fsun" data-cmd="sunflag" data-shadeid="${id}" data-on="${(shade.flags & 0x01) ? 'true' : 'false'}" title="${tr('VR_SUN_FLAG')}" aria-label="${tr('VR_SUN_FLAG')}" style="${shade.sunSensor ? '' : 'display:none'}">${use('svg-sun')}</button>${mode}</div>
            <div class="dcard-body">
            <button type="button" class="dcard-name" onclick="somfy.openCardSheet('shade', ${id});"><span class="shadectl-name"><span>${escHtml(shade.name)}</span></span></button>
            <div class="dcard-trio">${trio}</div>
            </div>
            </div>`;
    }
    dashCardClick(e, kind) {
        if (e.target.closest('button, .dcard-trio')) return;
        const card = e.target.closest(kind === 'shade' ? '.somfyShadeCtl' : '.somfyGroupCtl');
        if (card) this.openCardSheet(kind, parseInt(card.dataset[kind + 'id'], 10));
    }
    dashIsOpen(shade) {
        const type = this.shadeTypeOf(shade);
        if (this.dryContactShadeTypes.includes(type)) return (shade.flipPosition ? 100 - shade.position : shade.position) >= 50;
        return shade.position !== this.closedPosition(type, shade.flipPosition);
    }
    dashArrow(shade) {
        const d = parseInt(shade.direction, 10) || 0;
        if (d === 0) return '';
        return d > 0 ? 'down' : 'up';
    }
    dashChipHtml(shade) {
        const type = this.shadeTypeOf(shade), dry = this.dryContactShadeTypes.includes(type);
        const dir = parseInt(shade.direction, 10) || 0, mv = dir !== 0 && !dry;
        const tiltOnly = shade.tiltType === 3, slat = shade.tiltType > 0;
        const alert = !dry && [5, 6, 11, 12, 13, 14, 15, 16].includes(type) && this.dashIsOpen(shade);
        const dot = mv || (parseInt(shade.tiltDirection, 10) || 0) !== 0 || alert ? '<i class="dcard-dot"></i>' : '';
        const num = `${shade.position} %`, word = mv || dry ? '' : this.shadeStateText(shade);
        let vals = tiltOnly ? '' : dry ? this.shadeStateText(shade) : mv || word === num ? num : slat ? `<span class="dcard-word">${word}</span><span class="dcard-num">${num}</span>` : word;
        const tl = slat ? (vals ? '<i class="dcard-cs"></i>' : '') + `<span class="dcard-cv">${shade.tiltPosition} %</span>` : '';
        const sunny = (shade.flags & 0x20) === 0x20, windy = (shade.flags & 0x10) === 0x10;
        const ind = shade.sunSensor && (sunny || windy) ? `<span class="dcard-ind" role="img" aria-label="${[sunny && tr('VR_SUN'), windy && tr('VR_WIND')].filter(Boolean).join(', ')}">${sunny ? '<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.5 1.5M17.5 17.5 19 19M5 19l1.5-1.5M17.5 6.5 19 5"/></svg>' : ''}${windy ? '<svg viewBox="0 0 24 24"><path d="M3 8h10a3 3 0 1 0-3-3M3 12h15a3 3 0 1 1-3 3M3 16h7"/></svg>' : ''}</span>` : '';
        if (mv) return `<span class="dcard-chip is-moving"><span class="dcard-verb">${this.shadeStateText(shade)}</span><span class="dcard-vals">${dot}${vals}${tl}${ind}</span></span>`;
        return `<span class="dcard-chip">${dot}${vals}${tl}${ind}</span>`;
    }
    ccSunHtml(attrs, shown) {
        return `<i class="cc-sunb" ${attrs} role="img" aria-label="${tr('VR_SUN_FLAG')}" style="${shown ? '' : 'display:none'}"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="5"/><path d="M12 1.5v3M12 19.5v3M1.5 12h3M19.5 12h3M4.6 4.6l2.1 2.1M17.3 17.3l2.1 2.1M4.6 19.4l2.1-2.1M17.3 6.7l2.1-2.1"/></svg></i>`;
    }
    ccBarsHtml(shade) {
        const bar = (v, cls) => `<i class="cc-bar${cls}"><b style="width:${v}%"></b></i>`;
        return `<span class="cc-bars">${shade.tiltType === 3 ? '' : bar(shade.position, '')}${shade.tiltType > 0 ? bar(shade.tiltPosition || 0, ' is-tilt') : ''}</span>`;
    }
    syncDashCard(card, shade) {
        card.dataset.open = this.dashIsOpen(shade) ? 'true' : 'false';
        const chip = card.querySelector('.dcard-chip');
        if (chip) chip.outerHTML = this.dashChipHtml(shade);
        const bars = card.querySelector('.cc-bars');
        if (bars) bars.outerHTML = this.ccBarsHtml(shade);
        const art = card.querySelector('.dcard-art, .cc-art');
        if (art) this.dashDrawArt(art, shade);
    }
    // A card name too long scrolls back and forth instead of being cut.
    ccMarquee(el, d = el.firstElementChild.scrollWidth - el.clientWidth) {
        el.classList.toggle('mq', d > 2);
        if (d > 2) { el.style.setProperty('--mqx', `${-d - 4}px`); el.style.setProperty('--mqd', `${Math.max(3, d / 25)}s`); }
    }
    dashDrawArt(art, shade, again, box) {
        if (box) art._box = box;
        const bx = art._box?.width ? art._box : null;
        const W = bx ? Math.round(bx.width) : art.clientWidth, H = bx ? Math.round(bx.height) : art.clientHeight, fx = art.querySelector('svg.cover-fx');
        if (!fx) return;
        if (!W || !H) { if (!again) requestAnimationFrame(() => this.dashDrawArt(art, shade, 1)); return; }
        const a = (this.shades || []).includes(shade) && coverCtl.anim[shade.shadeId];
        fx.outerHTML = `<svg class="cover-fx" viewBox="0 0 ${W} ${H}" aria-hidden="true">${dashScene.paint(shade, W, H, { a: { dpos: a ? a.dpos : coverCtl.disp(shade), cmp: a ? a.cmp : +(coverCtl.disp(shade) >= 100), wv: 0, ph: 0 }, slats: shade.tiltType ? (a ? a.dtilt : shade.tiltPosition) : 0 })}</svg>`;
    }
    drawLiveArts(sh) {
        const id = sh.shadeId;
        document.querySelectorAll(`.somfyShadeCtl.dcard[data-shadeid="${id}"] :is(.dcard-art, .cc-art), .gc-art[data-shadeid="${id}"], .card-sheet[data-groupid] .sheet-mem[data-shadeid="${id}"] .sheet-mem-art`).forEach(art => this.dashDrawArt(art, sh));
        if (get('artShade')?._box?.width && get('spanShadeId').innerText == id) this.drawShadeHeroArt();
    }
    drawShadeHeroArt(box) {
        const g = get, art = g('artShade'), id = parseInt(g('spanShadeId').innerText, 10);
        if (!art) return;
        const sh = (this.shades || []).find(s => s.shadeId === id);
        const shadeType = parseInt(g('selShadeType').value, 10), tiltType = parseInt(g('selTiltType').value, 10);
        const cls = 'dcard-art' + dashScene.tileArtClass(shadeType);
        if (art.className !== cls) art.className = cls;
        if (!art.firstChild) art.innerHTML = dashScene.tileArt();
        const saved = sh && sh.shadeType === shadeType && (sh.tiltType || 0) === tiltType;
        this.dashDrawArt(art, saved ? sh : { position: 0, ...sh, shadeType, tiltType }, 0, box);
    }
    edShadeCmd(cmd) {
        const id = parseInt(get('spanShadeId').innerText, 10);
        if (get('divshowSomfyButtons').dataset.tmode === 'tilt') this.sendTiltCommand(id, cmd);
        else this.sendCommand(id, cmd);
    }
    edTiltMode(on) {
        const row = get('divshowSomfyButtons'), tilt = on ?? row.dataset.tmode !== 'tilt';
        row.dataset.tmode = tilt ? 'tilt' : 'pos';
        get('btnShadeTiltMode').setAttribute('aria-pressed', tilt);
    }
    edSlots() {
        const sh = this._edSlots;
        if (sh) this.sendCommand(sh.shadeId, coverCtl.real(sh, coverCtl.slotsOn(sh) ? 100 : 99));
    }
    // The state event carries no slack times: they come from the record as saved.
    edPaintSlots(shade) {
        const btn = get('btnShadeSlots'), sh = this._edSlots = shade ? Object.assign({}, this._shdData, shade) : null;
        btn.hidden = !sh || !coverCtl.hasSlots(sh) || get('selShadeType').value !== '4' || get('selTiltType').value !== '0';
        btn.setAttribute('aria-pressed', !btn.hidden && coverCtl.slotsOn(sh));
    }
    dashTiltMode(shadeId) {
        const card = document.querySelector(`#divShadeControls .dcard[data-shadeid="${shadeId}"]`);
        if (!card) return;
        const tilt = card.dataset.tmode !== 'tilt';
        card.dataset.tmode = tilt ? 'tilt' : 'pos';
        card.querySelector('.dcard-flip, .cc-flip')?.setAttribute('aria-pressed', tilt);
    }
    // Long press on the command buttons: holding up/down for 2 s triggers tilt (devices with tilt), not
    // 'my'. Also handles a touch gesture turning into a page scroll (touchmove) before the 2 s.
    bindShadeCmdButtons(root) {
        let btns = root.querySelectorAll('.cmd-button');
        const clearTiltTimer = () => {
            if (this.btnTimer) { clearTimeout(this.btnTimer); this.btnTimer = null; }
        };
        const armTiltTimer = (btn, fn) => {
            this.btnTimer = setTimeout(() => { this.btnTimer = null; fn(); }, 2000);
        };
        const onCmdButtonPress = (event) => {
            if (!isPrimaryPress(event)) return;
            const btnEl = event.currentTarget;
            clearTiltTimer();
            let elShade = btnEl.closest('[data-tilt]');
            let cmd = btnEl.getAttribute('data-cmd');
            let shadeId = parseInt(btnEl.getAttribute('data-shadeid'), 10);
            this.btnDown = new Date().getTime();
            if (cmd === 'sunflag') return;
            if (cmd !== 'my' && makeBool(elShade.getAttribute('data-tilt')) && elShade.dataset.tmode !== 'tilt') {
                armTiltTimer(btnEl, () => this.confirmCardCommand('shade', shadeId, () => this.sendTiltCommand(shadeId, cmd)));
            }
        };
        const onCmdButtonRelease = (event) => {
            if (!isPrimaryPress(event)) return;
            const btnEl = event.currentTarget;
            let cmd = btnEl.getAttribute('data-cmd');
            let shadeId = parseInt(btnEl.getAttribute('data-shadeid'), 10);
            if (this.btnTimer) {
                clearTiltTimer();
                // Released before the 2 s threshold: a plain press, send the command. Beyond it, the long press
                // action already left from the timer.
                if (new Date().getTime() - this.btnDown <= 2000) this.confirmCardCommand('shade', shadeId, () => this.sendCommand(shadeId, cmd));
            }
            else if (cmd === 'sunflag') {
                if (makeBool(btnEl.getAttribute('data-on')))
                    this.sendCommand(shadeId, 'flag');
                else
                    this.sendCommand(shadeId, 'sunflag');
            }
            else if (btnEl.closest('.dcard')?.dataset.tmode === 'tilt') this.confirmCardCommand('shade', shadeId, () => this.sendTiltCommand(shadeId, cmd));
            else this.confirmCardCommand('shade', shadeId, () => this.sendCommand(shadeId, cmd));
        };
        for (let i = 0; i < btns.length; i++) {
            btns[i].addEventListener('mousedown', onCmdButtonPress, true);
            btns[i].addEventListener('mouseup', onCmdButtonRelease, true);
            btns[i].addEventListener('mouseleave', clearTiltTimer, true);
            btns[i].addEventListener('touchstart', (event) => { this._cmdTouchScrolled = false; onCmdButtonPress(event); }, true);
            // A scroll starting on the button must not trigger the command.
            btns[i].addEventListener('touchmove', (event) => { this._cmdTouchScrolled = true; clearTiltTimer(); }, true);
            // preventDefault: stops the browser from synthesizing a mouseup afterwards, which would send the
            // command a second time.
            btns[i].addEventListener('touchend', (event) => {
                event.preventDefault();
                if (!this._cmdTouchScrolled) onCmdButtonRelease(event); else clearTiltTimer();
            }, true);
            btns[i].addEventListener('touchcancel', clearTiltTimer, true);
        }
    }
    shadeStateText(shade) {
        const type = this.shadeTypeOf(shade);
        if (this.dryContactShadeTypes.includes(type)) return this.shadeStateLabel(shade.position, shade.flipPosition, this.shadeVocabOf(shade));
        const closed = this.closedPosition(type, shade.flipPosition);
        const dir = parseInt(shade.direction, 10) || 0;
        if (dir !== 0) return tr((dir > 0) === (this.closedPosition(type, false) === 100) ? 'IS_CLOSING' : 'IS_OPENING');
        if (shade.position === closed) return tr('IS_CLOSED');
        if (shade.position === 100 - closed) return tr('IS_OPEN');
        if (coverCtl.hasSlots(shade) && coverCtl.disp(shade) === 99) return tr('IS_SLOTS_OPEN');
        return `${shade.position} %`;
    }
    myBadgeText(shade) {
        const tiltType = shade.tiltType || 0;
        const myPos = typeof shade.myPos === 'number' ? shade.myPos : -1;
        const myTilt = typeof shade.myTiltPos === 'number' ? shade.myTiltPos : -1;
        if (!this.shadeTypeSupportsMy(this.shadeTypeOf(shade))) return '';
        if (tiltType === 3) return myTilt >= 0 ? ` · My ∠ ${myTilt} %` : '';
        if (myPos < 0) return '';
        return ` · My ${myPos} %${tiltType !== 0 && myTilt >= 0 ? ` ∠ ${myTilt} %` : ''}`;
    }
    openCardSheet(kind, id, tab) {
        const host = get('divHomePnl');
        if (!host) return;
        let ov = host.querySelector('.side-panel-overlay:not([data-closing])');
        if (!ov) {
            ov = document.createElement('div');
            ov.className = 'side-panel-overlay';
            ov.onclick = (e) => { if (e.target === ov || e.target.closest('[data-close]')) this.closeCardSheet(); };
            host.appendChild(ov);
        }
        if (!this._cardSheetKey) {
            this._cardSheetKey = (e) => { if (e.key === 'Escape') this.closeCardSheet(); };
            document.addEventListener('keydown', this._cardSheetKey);
        }
        coverCtl._my = null;
        this._cardSheet = { kind: kind, id: parseInt(id, 10), tab: tab || 0 };
        this.renderCardSheet();
        if (!this._cardSheet) return;
        void ov.offsetHeight;
        ov.classList.add('open');
    }
    closeCardSheet() {
        this._cardSheet = null;
        if (this._cardSheetKey) { document.removeEventListener('keydown', this._cardSheetKey); this._cardSheetKey = null; }
        const ov = document.querySelector('#divHomePnl > .side-panel-overlay:not([data-closing])');
        if (!ov) return;
        ov.dataset.closing = 'true';
        ov.classList.remove('open');
        setTimeout(() => ov.remove(), 250);
    }
    refreshCardSheet(kind, id) {
        const cs = this._cardSheet;
        if (!cs) return;
        if (cs.kind === 'scene' && kind === 'shade') {
            const sc = (this.scenes || []).find(x => x.id === cs.id);
            if (sc && (typeof id === 'undefined' || sc.steps.some(st => st.shadeId === id))) this.renderCardSheet();
            return;
        }
        if (cs.kind !== kind || (typeof id !== 'undefined' && cs.id !== id)) return;
        this.renderCardSheet();
    }
    fitCardSheetHeight(ov) {
        const body = ov.querySelector('.card-sheet-body');
        const panes = [...ov.querySelectorAll('.card-sheet-pane')];
        if (!body || !panes.length) return;
        const top = body.scrollTop;
        const shown = panes.map(p => p.hidden);
        let h = 0;
        panes.forEach((p, i) => {
            panes.forEach((q, j) => { q.hidden = j !== i; });
            h = Math.max(h, p.offsetHeight);
        });
        panes.forEach((p, i) => { p.hidden = shown[i]; });
        const pad = parseFloat(getComputedStyle(body).paddingTop) + parseFloat(getComputedStyle(body).paddingBottom);
        body.style.flex = `0 1 ${Math.ceil(h + pad)}px`;
        body.scrollTop = top;
    }
    cardSheetTab(index) {
        if (!this._cardSheet) return;
        this._cardSheet.tab = index;
        const body = document.querySelector('.card-sheet-body');
        if (body) body.scrollTop = 0;
        this.renderCardSheet();
    }
    renderCardSheet() {
        const cs = this._cardSheet;
        const ov = document.querySelector('#divHomePnl > .side-panel-overlay:not([data-closing])');
        if (!cs || !ov) return;
        if (ov.querySelector('input[type=range]:active, [data-dragging="true"]')) return;
        const isShade = cs.kind === 'shade', isScene = cs.kind === 'scene';
        const item = isShade ? (this.shades || []).find(x => x.shadeId === cs.id) : isScene ? (this.scenes || []).find(x => x.id === cs.id) : (this.groups || []).find(x => x.groupId === cs.id);
        if (!item) { this.closeCardSheet(); return; }
        const tabs = isShade ? this.shadeSheetTabs(item) : isScene ? this.sceneSheetTabs(item) : this.groupSheetTabs(item);
        cs.tab = Math.min(cs.tab, tabs.length - 1);
        const tab = tabs[cs.tab];
        if (!tab.my) coverCtl._my = null;
        else if (!coverCtl.myOn(item)) coverCtl.myInit(item);
        const prev = ov.querySelector('.card-sheet-body');
        const top = prev ? prev.scrollTop : 0;
        const room = isScene ? this._sceneWhere(item) : (_rooms.find(r => r.roomId === item.roomId) || { name: '' }).name;
        const keyFocus = ov.contains(document.activeElement) && document.activeElement.classList.contains('cover-draw');
        const nav = tabs.length > 1 ? `<nav class="gen-tabs vr-tabs" role="tablist">${tabs.map((t, i) => `<button type="button" class="gen-tab${i === cs.tab ? ' selected' : ''}" role="tab" aria-selected="${i === cs.tab}" onclick="somfy.cardSheetTab(${i});"><svg><use href="#${t.icon}"></use></svg><span>${tr(t.label)}</span></button>`).join('')}</nav>` : '';
        ov.innerHTML = `<aside class="side-panel card-sheet" role="dialog" aria-modal="true" ${isShade ? `data-shadeid="${item.shadeId}" data-tilt="${item.tiltType || 0}" data-direction="${item.direction || 0}"` : isScene ? `data-sceneid="${item.id}"` : `data-groupid="${item.groupId}"`}>
        ${panelHead({ media: isShade ? false : `<svg><use href="#svg-${isScene ? 'scene' : 'group'}"></use></svg>`, obj: isShade ? 'equipement' : isScene ? 'scene' : 'groupe', title: escHtml(item.name), desc: room ? escHtml(room) : '', close: true })}
        <div class="card-sheet-body"><div class="card-sheet-pane">${tab.html()}</div></div>${nav}
        </aside>`;
        ov.querySelector('.card-sheet-body').scrollTop = top;
        if (tab.bind) tab.bind(ov.querySelector('.card-sheet-pane'));
        if (keyFocus) ov.querySelector('.cover-draw')?.focus({ preventScroll: true });
        genTabsSync(ov.querySelector('.vr-tabs'));
        this.fitCardSheetHeight(ov);
        if (!this._cardAgoTimer && ov.querySelector('.card-ago')) this._cardAgoTimer = setInterval(() => this.tickCardAgo(), 1000);
    }
    shadeSheetTabs(shade) {
        const bind = (pane) => { this.bindShadeCmdButtons(pane); coverCtl.mount(pane); pane.querySelectorAll('.card-sheet-hero > .dcard-art').forEach(a => this.dashDrawArt(a, shade)); };
        const tabs = [{ icon: 'svg-ctl', label: 'RADIO_COMMAND', html: () => this.shadeSheetControlsHtml(shade), bind }];
        if (this.shadeTypeSupportsMy(this.shadeTypeOf(shade))) tabs.push({ icon: 'svg-star', label: 'VR_MY', html: () => coverCtl.html(shade), bind, my: true });
        tabs.push({ icon: 'svg-tabSettings', label: 'OPTION', html: () => this.shadeSheetOptionsHtml(shade) });
        return tabs;
    }
    groupSheetTabs(group) {
        return [{ icon: 'svg-ctl', label: 'RADIO_COMMAND', html: () => this.groupSheetControlsHtml(group), bind: (pane) => this.drawSheetMembers(pane) },
            { icon: 'svg-tabSettings', label: 'OPTION', html: () => this.groupSheetOptionsHtml(group) }];
    }
    drawSheetMembers(root) {
        root.querySelectorAll('.sheet-mem').forEach(row => {
            const sh = (this.shades || []).find(x => x.shadeId === parseInt(row.dataset.shadeid, 10));
            if (sh) this.dashDrawArt(row.querySelector('.sheet-mem-art'), sh);
        });
    }
    shadeSheetControlsHtml(shade) {
        const id = shade.shadeId;
        if (!this.dryContactShadeTypes.includes(this.shadeTypeOf(shade))) {
            return coverCtl.html(shade);
        }
        const p = shade.flipPosition ? 100 - shade.position : shade.position;
        const btn = (cmd) => `<div class="button-outline cmd-button btn-somfy-svg animScale" data-cmd="${cmd}" data-shadeid="${id}"><svg><use href="#svg-${cmd}"></use></svg></div>`;
        const buttons = this.toggleShadeTypes.includes(shade.shadeType) ? btn('toggle') : `${btn('up')}${btn('my')}${btn('down')}`;
        return `<div class="card-sheet-hero">
        <span class="dcard-art${dashScene.tileArtClass(shade.shadeType)}">${dashScene.tileArt(shade, p)}</span>
        <span class="card-sheet-state"><span class="val-pos">${this.shadeStateText(shade)}</span></span>
        </div>
        <div class="card-sheet-buttons">${buttons}</div>`;
    }
    sheetStateRowHtml(label, val, js) {
        return js
            ? `<button type="button" class="sheet-state-row" onclick="${js}"><span>${label}</span><b>${val}<svg class="sheet-state-chev"><use href="#svg-arrowRight"></use></svg></b></button>`
            : `<div class="sheet-state-row"><span>${label}</span><b>${val}</b></div>`;
    }
    sheetActHtml(js, icon, key) {
        return `<button type="button" class="sheet-act-btn" onclick="${js}"><span><svg><use href="#${icon}"></use></svg></span>${tr(key)}</button>`;
    }
    sheetConfirmRowHtml(kind, id) {
        const confirm = this.cardUIPrefs(kind, id).confirm;
        return `<button type="button" class="sheet-state-row" onclick="somfy.setCardUIPrefs('${kind}', ${id}, { confirm: ${!confirm} }); somfy.renderCardSheet();"><span>${tr('CARD_OPT_CONFIRM')}</span><b>${tr(confirm ? 'BT_YES' : 'BT_NO')}</b></button>`;
    }
    sheetRoomName(item) {
        return escHtml((_rooms.find(r => r.roomId === item.roomId) || { name: '' }).name) || '—';
    }
    groupSheetControlsHtml(group) {
        const id = group.groupId;
        const btn = (cmd, key, inner) => `<button type="button" class="cmd-button cover-btn" data-cmd="${cmd}" data-groupid="${id}" aria-label="${escAttr(tr(key))}" onclick="somfy.cardGroupCommand(${id}, '${cmd}');">${inner}</button>`;
        const sun = group.sunSensor ? `<button type="button" class="cmd-button cover-btn button-sunflag" data-cmd="sunflag" data-groupid="${id}" data-on="${(group.flags & 0x01) ? 'true' : 'false'}" aria-label="${escAttr(tr('VR_SUN_FLAG'))}" title="${escAttr(tr('VR_SUN_FLAG'))}" onclick="somfy.sendGroupCommand(${id}, makeBool(this.dataset.on) ? 'flag' : 'sunflag');"><svg><use href="#svg-sun"></use></svg></button>` : '';
        return `<div class="cover-btns">${btn('up', 'BT_OPEN', `<svg><use href="#svg-up"></use></svg><span>${tr('BT_OPEN')}</span>`)}${btn('my', 'BT_MY', '<span class="cover-my-rest"><svg><use href="#svg-my"></use></svg></span>')}${btn('down', 'BT_CLOSE', `<svg><use href="#svg-down"></use></svg><span>${tr('BT_CLOSE')}</span>`)}${sun}</div>
        ${this.groupSheetMembersHtml(group)}`;
    }
    groupSheetOptionsHtml(group) {
        const id = group.groupId, edit = (t) => `somfy.closeCardSheet(); somfy.openCardEditor('group', ${id}, ${t});`, row = this.sheetStateRowHtml;
        return `<div class="sheet-acts is-one">${this.sheetActHtml(`somfy.closeCardSheet(); somfy.openVirtualRemote('group', ${id});`, 'svg-remote', 'SUBTAB_VIRTUAL_REMOTE_S')}</div>
        <div class="card-block"><div class="card-block-head"><span>${tr('CARD_INFO')}</span></div><div class="sheet-state">${row(tr('NAME_AND_ROOM'), this.sheetRoomName(group), edit(0))}${row(tr('SUBTAB_DEVICES'), String((group.linkedShades || []).length), edit(1))}${row(tr('DEVICE_TYPE'), groupSetup.typeName(group))}${groupSetup.isFree(group) ? '' : row(tr('PROTOCOL'), `${escHtml(this.frameProtoLabel(group.proto))} · ${group.bitLength} bits`, edit(0))}${this.sheetConfirmRowHtml('group', id)}</div></div>
        ${this.cardSchedulesHtml('group', id)}`;
    }
    groupSheetMembersHtml(group) {
        const members = (group.linkedShades || []).map(m => (this.shades || []).find(x => x.shadeId === m.shadeId) || m);
        const positioned = members.filter(m => !this.dryContactShadeTypes.includes(m.shadeType));
        const open = positioned.filter(m => m.position !== this.closedPosition(m.shadeType, m.flipPosition)).length;
        const moving = members.filter(m => (parseInt(m.direction, 10) || 0) !== 0).length;
        const sum = positioned.length ? tr('IS_SUMMARY_OPEN').replace('{n}', open).replace('{t}', positioned.length) : tr('N_DEVICES').replace('{n}', members.length);
        const meta = tr('N_DEVICES').replace('{n}', members.length) + (moving ? ` · ${tr('IS_SUMMARY_MOVING').replace('{n}', moving)}` : '');
        return `<div class="sheet-mems"><div class="sheet-mems-head"><b>${sum}</b><span>${meta}</span></div>${members.map(m => this.groupSheetMemberHtml(m)).join('')}</div>`;
    }
    groupSheetMemberHtml(m, val, sub) {
        const p = m.flipPosition ? 100 - m.position : m.position, moving = (parseInt(m.direction, 10) || 0) !== 0;
        const room = (_rooms.find(r => r.roomId === m.roomId && r.roomId !== 0) || { name: '' }).name;
        const sun = m.sunSensor && (m.flags & 0x01) ? `<svg><title>${tr('VR_SUN_FLAG')}</title><use href="#svg-sun"></use></svg>` : '';
        return `<button type="button" class="sheet-mem${moving ? ' is-move' : ''}" data-shadeid="${m.shadeId}" onclick="somfy.openCardSheet('shade', ${m.shadeId});"><span class="sheet-mem-art${dashScene.tileArtClass(m.shadeType)}" data-open="${this.dashIsOpen(m) ? 'true' : 'false'}">${dashScene.tileArt(m, p)}</span><span class="sheet-mem-txt"><span class="sheet-mem-line"><b>${escHtml(m.name)}</b>${sun}<em>${val ?? `${escHtml(this.shadeStateText(m))}${m.tiltType ? ` · ${m.tiltPosition} %` : ''}`}</em></span>${sub ?? (room ? `<span class="sheet-mem-room">${escHtml(room)}</span>` : '')}<span class="sheet-mem-bar"><i style="width:${m.position}%"></i></span></span><svg class="sheet-mem-chev"><use href="#svg-arrowRight"></use></svg></button>`;
    }
    openCardEditor(kind, id, tab) {
        const slug = tab === undefined ? '' : genTabSlug(kind === 'shade' ? 'shdTabs' : 'grpTabs', tab);
        mobileNav.willPush(location.hash.slice(1) || 'dashboard');
        location.hash = _routeSlug(kind === 'shade' ? 'divSomfyMotors' : 'divSomfyGroups', id, slug);
    }

    // lastSentAgo is a gap frozen when /shades loaded: converted once into an absolute date (_sentAt),
    // which onCardShadeCommand() moves on each send and tickCardAgo() re-reads every second to age the
    // 'ago' text without a reload; the text is only rewritten when it changes.
    cardAgoText(at) {
        if (typeof shadeSetup !== 'undefined' && typeof shadeSetup.agoText === 'function') return shadeSetup.agoText(at);
        return '';
    }
    tickCardAgo() {
        document.querySelectorAll('#divHomePnl .card-ago[data-at]').forEach(el => {
            const txt = this.cardAgoText(parseInt(el.dataset.at, 10));
            if (el.textContent !== txt) el.textContent = txt;
        });
        if (!document.querySelector('#divHomePnl .card-ago[data-at]')) { clearInterval(this._cardAgoTimer); this._cardAgoTimer = null; }
    }
    // Counterpart of shadeSetup.onShadeCommand() for the dashboard cards: shadeState carries neither
    // the last command sent nor the RSSI of a frame that does not move the device.
    onCardShadeCommand(msg) {
        const shade = (this.shades || []).find(s => s.shadeId === msg.shadeId);
        if (!shade) return;
        if (msg.source !== 'remote') { shade._sentAt = Date.now(); shade.lastSentAgo = 0; shade.lastSentCmd = msg.cmd; }
        else {
            const r = (shade.linkedRemotes || []).find(x => Number(x.remoteAddress) === Number(msg.sourceAddress));
            if (!r) return;
            r.lastRssi = msg.lastRssi;
        }
        this.refreshCardSheet('shade', shade.shadeId);
    }
    cardSchedulesHtml(kind, id) {
        const rows = (this.schedules || []).some(sc => sc.targetType === kind && sc.targetId === id)
            ? this._buildScheduleTooltipHtml(kind, id).replace(/^<div class="schedule-popover-title">[\s\S]*?<\/div>/, '').replace(/(<div class="schedule-popover-row[^"]*">)/g, '$1<svg class="sheet-li-ico"><use href="#svg-schedule"></use></svg>')
            : `<div class="card-empty">${tr('EMPTY_SCHEDULE_TITLE')}</div>`;
        return `<div class="card-block"><div class="card-block-head"><span>${tr('SUBTAB_SCHEDULES')}</span><button type="button" class="card-link" onclick="somfy.closeCardSheet(); somfy.openAddScheduleInline('${kind}', ${id});">+ ${tr('BT_ADD')}</button></div><div class="card-sched sheet-list">${rows}</div></div>`;
    }
    // Dry contact: Up sets target 0 (relay at rest), Down target 100 (SomfyGpio::setGPIOs): name the
    // resulting state rather than a movement.
    sentCommandLabel(shade, cmd) {
        const type = this.shadeTypeOf(shade);
        if (this.dryContactShadeTypes.includes(type) && (cmd === 'Up' || cmd === 'Down'))
            return this.shadeStateLabel(cmd === 'Up' ? 0 : 100, shade.flipPosition, this.shadeVocabOf(shade));
        const W = typeof shadeSetup !== 'undefined' ? shadeSetup.words(type) : {};
        return { Up: W.up, Down: W.down }[cmd] || cmd || '';
    }
    shadeSheetOptionsHtml(shade) {
        const id = shade.shadeId, type = this.shadeTypeOf(shade), row = this.sheetStateRowHtml;
        const edit = (t) => `somfy.closeCardSheet(); somfy.openCardEditor('shade', ${id}, ${t});`;
        const rows = [row(tr('NAME_AND_ROOM'), this.sheetRoomName(shade), edit(0))];
        if (typeof shade.lastSentAgo === 'number') {
            if (typeof shade._sentAt !== 'number') shade._sentAt = shade.lastSentAgo >= 0 ? Date.now() - shade.lastSentAgo * 1000 : 0;
            rows.push(row(tr('SHADE_ACT_SENT'), shade._sentAt ? `<span class="sheet-cmd">${escHtml(this.sentCommandLabel(shade, shade.lastSentCmd))}</span><span class="card-ago" data-at="${shade._sentAt}">${this.cardAgoText(shade._sentAt)}</span>` : tr('SHADE_ACT_NEVER')));
        }
        if (this.shadeTypeSupportsMy(type)) rows.push(row(tr('SETMYPOS_TITLE'), escHtml(this.myBadgeText(shade).replace(/^ · My /, '')) || tr('CARD_MY_NONE'), 'somfy.cardSheetTab(1);'));
        const remotes = (shade.linkedRemotes || []).map((r, i) => {
            let rssi = r.lastRssi;
            if (!(typeof rssi === 'number' && rssi > -128)) rssi = this._getStoredRemoteSignal(r.remoteAddress);
            const has = typeof rssi === 'number' && rssi > -128;
            return `<i class="sheet-sig sig-${has ? this.rssiLevel(rssi) : 'unknown'}" title="${r.remoteAddress}${has ? ` · ${rssi} dBm` : ''}">${i + 1}</i>`;
        }).join('');
        rows.push(row(tr('SUBTAB_REMOTES'), remotes || tr('REMOTESLIST_EMPTY'), edit(1)));
        if (shade.sunSensor) {
            const sunny = (shade.flags & 0x20) === 0x20, windy = (shade.flags & 0x10) === 0x10;
            rows.push(row(tr('CARD_SENSORS'), sunny ? tr('VR_SUN') : windy ? tr('VR_WIND') : tr('CARD_CALM')));
        }
        const missing = typeof shadeSetup !== 'undefined' ? shadeSetup.missingSteps(shade) : 0;
        rows.push(missing
            ? row(tr('SUBTAB_SETTINGS'), `<em class="sheet-state-warn">${missing > 1 ? shadeSetup.t('SETUP_BADGE_MANY', { n: missing }) : tr('SETUP_BADGE_ONE')}</em>`, `somfy.closeCardSheet(); shadeSetup.resume(${id});`)
            : row(tr('SUBTAB_SETTINGS'), '', edit(2)));
        rows.push(this.sheetConfirmRowHtml('shade', id));
        return `<div class="sheet-acts is-two">${this.sheetActHtml(`somfy.closeCardSheet(); somfy.openVirtualRemote('shade', ${id});`, 'svg-remote', 'SUBTAB_VIRTUAL_REMOTE_S')}${this.sheetActHtml(`somfy.openCardRadioLog(${id});`, 'svg-wave', 'SUBTAB_LOGS')}</div>
        <div class="card-block"><div class="card-block-head"><span>${tr('CARD_INFO')}</span></div><div class="sheet-state">${rows.join('')}</div></div>
        ${this.cardSchedulesHtml('shade', id)}`;
    }
    vwLayer() {
        if (document.querySelector('.vw-layer, [data-lock-mode="hard"]')) return;
        if (document.body.classList.contains('onboarding-active')) return;
        // Durations match vw-a / vw-b (overlays.css), reduced-motion fallback included.
        const reduced = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
        const downMs = reduced ? 300 : 2600;
        const upMs = reduced ? 300 : 2200;
        const MAX = 190;

        const el = document.createElement('div');
        el.className = 'vw-layer';
        el.innerHTML = `<div class="vw-band"><i class="vw-grip"></i><b class="vw-hint">${tr('ERR_RTSDEVICE_0')}</b></div>`;
        const band = el.firstChild;

        let running = true, asked = false, done = false, y0 = null, dy = 0;
        const raise = (pulled) => {
            if (done) return;
            // Asked before the end of vw-a: deferred, cutting the animation would visibly jump.
            if (running) { asked = true; return; }
            done = true;
            clearTimeout(safety);
            document.removeEventListener('keydown', onKey, true);
            if (pulled === true) {
                el.classList.add('is-up');
                el.style.transform = 'translateY(-100%)';
            } else el.classList.add('is-open');
            setTimeout(() => el.remove(), pulled === true ? 1600 : upMs);
        };
        const onKey = (e) => {
            if (['Shift', 'Control', 'Alt', 'Meta'].includes(e.key)) return;
            raise();
        };
        const nudge = () => {
            if (running) return;
            band.classList.remove('is-nudge');
            void band.offsetWidth;
            band.classList.add('is-nudge');
        };
        const pull = (d) => {
            dy = Math.max(0, Math.min(MAX, d));
            band.style.setProperty('--vw-p', dy + 'px');
            el.style.transform = `translateY(${-dy / MAX * 25}%)`;
            band.style.transform = `translateY(${dy / MAX * 25}vh)`;
        };
        const release = () => {
            if (y0 === null) return;
            y0 = null;
            el.classList.remove('is-drag');
            if (dy >= MAX * .63) raise(true);
            else if (dy) pull(0);
            else nudge();
        };
        band.addEventListener('pointerdown', (e) => {
            if (running || done) return;
            band.setPointerCapture(e.pointerId);
            y0 = e.clientY;
            el.classList.add('is-free', 'is-drag');
        });
        band.addEventListener('pointermove', (e) => { if (y0 !== null) pull(e.clientY - y0); });
        band.addEventListener('pointerup', release);
        band.addEventListener('pointercancel', release);
        // On the element, not on document: document would also get the click that just created it.
        el.addEventListener('click', (e) => { if (!band.contains(e.target)) nudge(); });
        document.addEventListener('keydown', onKey, true);
        const safety = setTimeout(raise, downMs + 30000);
        setTimeout(() => { running = false; if (asked) raise(); }, downMs);

        document.body.appendChild(el);
    }
    sendShadeMyPosition(shadeId, pos, tilt) {
        logger.debug(`Sending My Position for shade id ${shadeId} to ${pos} and ${tilt}`);
        let overlay = ui.waitMessage(get('divContainer'));
        putJSON('/setMyPosition', { shadeId: shadeId, pos: pos, tilt: tilt }, (err, response) => {
                        overlay.remove();
            if (err) { logger.error('Failed to set My Position:', err); ui.serviceError(err); return; }
            logger.debug('My Position command sent:', response);
            // Align the local cache (myPos/myTiltPos) on the firmware response, already current since
            // setMyPosition() sets them synchronously before replying. Otherwise the schedules' MY button check
            // and the My badge would keep the old value until the next full reload of the device list.
            const idx = (this.shades || []).findIndex(s => s.shadeId === shadeId);
            if (idx >= 0) Object.assign(this.shades[idx], response);
            // Also apply it to the DOM rather than wait for a WebSocket broadcast: data-mypos would otherwise
            // stay stale until another movement event on this device (procShadeState).
            if (response && typeof response.myPos !== 'undefined') {
                document.querySelectorAll(`.somfyShadeCtl[data-shadeid="${shadeId}"]`).forEach(d => {
                    d.dataset.mypos = response.myPos;
                    d.dataset.mytiltpos = response.myTiltPos ?? -1;
                });
                this.refreshCardSheet('shade', shadeId);
            }
            ui.toast(tr('MSG_SAVE_SUCCESS'));
        });
    }
    _cardPrefs(kind) {
        const key = kind === 'shade' ? 'somfyShadeUIPrefs' : 'somfyGroupUIPrefs';
        try { return [key, JSON.parse(localStorage.getItem(key) || '{}')]; } catch (e) { return [key, {}]; }
    }
    cardUIPrefs(kind, id) {
        return { confirm: (this._cardPrefs(kind)[1][id] || {}).confirm === true };
    }
    setCardUIPrefs(kind, id, patch) {
        const [key, all] = this._cardPrefs(kind);
        all[id] = Object.assign(all[id] || {}, patch);
        try { localStorage.setItem(key, JSON.stringify(all)); } catch (e) { }
    }
    dashHidden(kind, id) {
        return !!(((kind === 'shade' ? general._dashHideS : general._dashHideG) || 0) & (1 << (id - 1)));
    }
    setDashHidden(kind, id, on, then) {
        const key = kind === 'shade' ? 'dashHideS' : 'dashHideG', bit = 1 << (id - 1);
        const mask = ((((general['_' + key] || 0) & ~bit) | (on ? bit : 0)) >>> 0);
        putJSONSync('/setgeneral', { [key]: mask }, (err) => {
            if (err) return ui.serviceError(err);
            general['_' + key] = mask;
            this.applyDashHidden();
            if (typeof then === 'function') then();
        });
    }
    applyDashHidden() {
        document.querySelectorAll('#divShadeControls .somfyShadeCtl').forEach(c => c.classList.toggle('card-hidden', this.dashHidden('shade', parseInt(c.dataset.shadeid, 10))));
        document.querySelectorAll('#divGroupControls .somfyGroupCtl').forEach(c => c.classList.toggle('card-hidden', this.dashHidden('group', parseInt(c.dataset.groupid, 10))));
        this.checkEmptyState();
        this.queueColumnSummary();
    }
    confirmCardCommand(kind, id, fn) {
        if (!this.cardUIPrefs(kind, id).confirm) { fn(); return; }
        const item = kind === 'shade' ? (this.shades || []).find(x => x.shadeId === id) : (this.groups || []).find(x => x.groupId === id);
        ui.confirm({ level: 'info', title: tr('CARD_CONFIRM_SEND').replace('{name}', item ? item.name : ''), confirm: tr('BT_SEND') })
            .then(ok => { if (ok) fn(); });
    }
    cardGroupCommand(groupId, cmd) {
        this.confirmCardCommand('group', groupId, () => this.sendGroupCommand(groupId, cmd));
    }
    openCardRadioLog(shadeId) {
        const shade = (this.shades || []).find(x => x.shadeId === shadeId);
        this.closeCardSheet();
        this.openRadioTab(3);
        if (shade) setTimeout(() => this.setFrameFilter(String(shade.remoteAddress)), 0);
    }
    // Radio tabs: 3 Log, 4 Repeater.
    openRadioTab(i) {
        if (currentLeafId === 'divTransceiverSettings' && this._radioTabs) return this._radioTabs.show(i);
        location.hash = _routeSlug('divTransceiverSettings', null, genTabSlug('rdcTabs', i));
    }
    // The linked remotes list lives in the 'Commissioning' area of the record.
    setLinkedRemotesList(shade) {
        if (typeof shadeSetup !== 'undefined') shadeSetup.renderRemotes(shade);
    }
    // Browser cache (localStorage) of the last known RSSI per remote, so the signal badge is not empty
    // right after an ESP32 reboot: lastRssi is RAM-only in the firmware (SomfyLinkedRemote::lastRssi),
    // back to -128 at boot. Keyed by remoteAddress (unique across all remotes), deliberately not by shadeId.
    _remoteSignalCacheKey() { return 'somfyRemoteSignalCache'; }
    _getStoredRemoteSignal(remoteAddress) {
        try {
            const cache = JSON.parse(localStorage.getItem(this._remoteSignalCacheKey()) || '{}');
            const v = cache[remoteAddress];
            return typeof v === 'number' ? v : null;
        } catch (e) { return null; }
    }
    _storeRemoteSignal(remoteAddress, rssi) {
        try {
            const cache = JSON.parse(localStorage.getItem(this._remoteSignalCacheKey()) || '{}');
            cache[remoteAddress] = rssi;
            localStorage.setItem(this._remoteSignalCacheKey(), JSON.stringify(cache));
        } catch (e) { /* localStorage unavailable (private browsing, quota full...): not blocking */ }
    }
    // 'SIGNAL | -63 dBm' line of a linked remote, from lastRssi (refreshed on each frame from that
    // remote). -128 = no frame since the last ESP32 reboot: fall back on the browser-cached RSSI
    // (_getStoredRemoteSignal) when one is known. The level colors the icon AND the value, never the label
    // or the separator. The root class stays '.linkedRemote-signal': _updateLiveRemoteSignal() targets
    // it to patch a badge live without a full re-render.
    remoteSignalHtml(rssi, remoteAddress) {
        let hasSignal = typeof rssi === 'number' && rssi > -128;
        if (hasSignal && remoteAddress) {
            this._storeRemoteSignal(remoteAddress, rssi);
        } else if (!hasSignal && remoteAddress) {
            const stored = this._getStoredRemoteSignal(remoteAddress);
            if (typeof stored === 'number') {
                rssi = stored;
                hasSignal = true;
            }
        }
        const level = hasSignal ? this.rssiLevel(rssi) : 'unknown';
        const valueText = hasSignal ? `${rssi} dBm` : '—';
        return `
        <div class="linkedRemote-signal">
        <svg class="linkedRemote-signal-icon sig-${level}"><use href="#svg-tabRadio"></use></svg>
        <span class="linkedRemote-signal-label">${tr('M_SIGNAL')}</span>
        <span class="linkedRemote-sep">|</span>
        <span class="linkedRemote-signal-value sig-${level}">${valueText}</span>
        </div>`;
    }
    procShadeState(state) {
        const g = get, sId = state.shadeId;
        // Keep `this.shades` current too, not only the DOM: everything that re-reads the list (vrTarget()
        // first) would otherwise work on a stale snapshot. `type` is the only field named differently
        // between the event and the list (shadeType).
        const cached = (this.shades || []).find(s => s.shadeId === sId);
        if (cached) {
            coverCtl.state(cached);
            Object.assign(cached, state);
            if (typeof state.type !== 'undefined') cached.shadeType = state.type;
        }
        if (this._vrTarget && this._vrTarget.type === 'shade' && this._vrTarget.id === sId) {
            this.updateVRPosition(state);
            this.setVRSunFlag(state.flags);
            this.setVRSunSensor(!!state.sunSensor);
            this.setVRTiltMy(state);
        }
        if (g('spanShadeId')?.innerText == sId) {
            this.renderShadeHeroState(state);
            this.drawShadeHeroArt();
            this.refreshRollingCode('shade', sId);
            const ed = typeof shadeSetup !== 'undefined' && shadeSetup.editShade && shadeSetup.editShade.shadeId === sId ? shadeSetup.editShade : null;
            if (ed) {
                ['myPos', 'myTiltPos'].forEach(k => { if (typeof state[k] !== 'undefined') ed[k] = state[k]; });
                this.setEditorMyValue(ed);
            }


        }
        document.querySelectorAll(`:is(.button-sunflag, .cc-sunb)[data-shadeid="${sId}"]`).forEach(btn => {
            btn.style.display = state.sunSensor ? '' : 'none';
            btn.dataset.on = (state.flags & 0x01) === 0x01;
        });
        document.querySelectorAll(`.somfyShadeCtl[data-shadeid="${sId}"], .card-sheet[data-shadeid="${sId}"]`).forEach(d => {
            Object.assign(d.dataset, {
                direction: state.direction,
                position: state.position,
                target: state.target,
                mypos: state.myPos,
                windy: (state.flags & 0x10) === 0x10,
                          sunny: (state.flags & 0x20) === 0x20,
                          mytiltpos: state.myTiltPos ?? -1
            });

            if (state.tiltType !== 0) {
                Object.assign(d.dataset, {
                    tiltdirection: state.tiltDirection,
                    tiltposition: state.tiltPosition,
                    tilttarget: state.tiltTarget
                });
            }
            // .val-pos/.val-tilt-pos carry only the value; the label is static text in the template: do NOT
            // add a prefix here, or it shows twice.
            d.querySelectorAll('.val-pos').forEach(posEl => { posEl.innerText = this.shadeStateText(cached || state); });
            d.querySelectorAll('.val-pos-pct').forEach(el => { el.textContent = `${state.position} %`; });
            if (state.tiltType !== 0) d.querySelectorAll('.val-tilt-pct').forEach(el => { el.textContent = `${state.tiltPosition} %`; });
            if (state.tiltType !== 0) d.querySelectorAll('.val-tilt-pos').forEach(tiltEl => { tiltEl.innerText = `${state.tiltPosition}%`; });
            if (d.classList.contains('dcard')) this.syncDashCard(d, cached || state);
        });
        coverCtl.kick();
        if ((parseInt(state.direction, 10) || 0) === 0 && (parseInt(state.tiltDirection, 10) || 0) === 0) this.refreshCardSheet('shade', sId);
        this.syncGroupMovement(sId);
        document.querySelectorAll(`.card-sheet[data-groupid] .sheet-mem[data-shadeid="${sId}"]`).forEach(row => {
            const sh = cached || state;
            row.outerHTML = this.groupSheetMemberHtml(sh);
            document.querySelectorAll(`.card-sheet[data-groupid] .sheet-mem[data-shadeid="${sId}"] .sheet-mem-art`).forEach(a => this.dashDrawArt(a, sh));
        });
        // After syncGroupMovement: the summary reads the data-moving/data-direction it just set on the
        // group cards.
        this.queueColumnSummary();
    }
    // Movement marker of the GROUP card. The device card needs nothing (it already carries
    // data-direction and data-tiltdirection), but a group's state event carries no direction
    // (SomfyGroup::emitState in the firmware): derive it from the members, whose directions this.shades
    // keeps current. `linkedShades` holds full device records (SomfyGroup::toJSON -> toJSONRef), but as a
    // snapshot of the last list load: re-read this.shades for the live state.
    // The direction is shown only when unanimous: with one member going up and another down no button
    // is accented, only the halo lights. A tilting slat counts as movement but does not vote.
    syncGroupMovement(shadeId) {
        (this.groups || []).forEach(group => {
            const members = (group.linkedShades || []).map(m => m.shadeId);
            if (typeof shadeId !== 'undefined' && !members.includes(shadeId)) return;
            let moving = false, dir = 0, mixed = false;
            members.forEach(id => {
                const shade = (this.shades || []).find(x => x.shadeId === id);
                if (!shade) return;
                const d = shade.direction || 0;
                if (d !== 0 || (shade.tiltDirection || 0) !== 0) moving = true;
                if (d !== 0) {
                    if (dir === 0) dir = d;
                    else if (dir !== d) mixed = true;
                }
            });
            let open = 0, positioned = 0;
            members.forEach(id => {
                const shade = (this.shades || []).find(x => x.shadeId === id);
                if (!shade || this.dryContactShadeTypes.includes(shade.shadeType)) return;
                positioned++;
                if (shade.position !== this.closedPosition(shade.shadeType, shade.flipPosition)) open++;
            });
            document.querySelectorAll(`.somfyGroupCtl[data-groupid="${group.groupId}"]`).forEach(d => {
                d.dataset.moving = moving ? 'true' : 'false';
                d.dataset.direction = mixed ? 0 : dir;
                const sum = positioned > 0 ? tr('IS_SUMMARY_OPEN').replace('{n}', open).replace('{t}', positioned) : tr('N_DEVICES').replace('{n}', members.length);
                d.querySelectorAll('.groupctl-open').forEach(el => { el.textContent = sum; });
                const segs = d.querySelectorAll('.gc-seg i');
                members.forEach((id, i) => {
                    const sh = (this.shades || []).find(x => x.shadeId === id);
                    if (sh && segs[i]) segs[i].className = (sh.direction || 0) !== 0 ? 'is-mv' : this.dashIsOpen(sh) ? 'is-open' : '';
                    if (sh && (typeof shadeId === 'undefined' || id === shadeId)) d.querySelectorAll(`.gc-art[data-shadeid="${id}"]`).forEach(a => this.dashDrawArt(a, sh));
                });
            });
            if (!moving) this.refreshCardSheet('group', group.groupId);
        });
    }
    onShadeTypeChanged(el) {
        const g = get,
        type = parseInt(g('selShadeType').value, 10),
        tilt = parseInt(g('selTiltType').value, 10),
        isNew = g('spanShadeId').innerText === '*',
        st = this.shadeTypes.find(x => x.type === type) || { type };

        g('somfyShade').setAttribute('data-shadetype', type);

        this.drawShadeHeroArt();
        // Header commands: one button for toggle types, no My without a favorite position.
        const isToggle = this.toggleShadeTypes.includes(type), supportsMy = this.shadeTypeSupportsMy(type);
        g('divshowSomfyButtons')?.querySelectorAll('.ed-cmd[data-cmd]').forEach(b => {
            const c = b.dataset.cmd;
            b.hidden = c === 'toggle' ? !isToggle : c === 'my' ? !supportsMy : isToggle;
        });
        const hasLift = !!st.lift;
        const curTilt = st.tilt ? tilt : 0;
        const flip = curTilt > 0 && curTilt !== 3;
        g('btnShadeTiltMode').hidden = !flip;
        if (!flip) this.edTiltMode(false);
        this.edPaintSlots(this._edSlots);
        const disp = (id, cond, d = 'flex') => {
            const e = g(id);
            if (e) e.style.display = cond ? d : 'none';
        };

            disp('divTiltSettings', st.tilt, 'flex');
            disp('shdTravelTimes', hasLift && curTilt !== 3, 'grid');
            disp('divShadeTilt', curTilt > 0, 'flex');
            disp('divShadeTimings', hasLift && curTilt !== 3, 'flex');
            this.showTiltFields();
            disp('divShadeMyTile', supportsMy, 'flex');
            disp('divShadeContact', this.dryContactShadeTypes.includes(type), 'flex');
            const W = typeof shadeSetup !== 'undefined' ? shadeSetup.words(type) : null;
            if (W) {
                g('lblShadeUpTime').textContent = shadeSetup.timeOf(W.upN).replace(/\s*\(s\)$/, '');
                g('lblShadeDownTime').textContent = shadeSetup.timeOf(W.downN).replace(/\s*\(s\)$/, '');
                g('shdTimesUp').textContent = shadeSetup.cap(W.upN);
                g('shdTimesDown').textContent = shadeSetup.cap(W.downN);
            }
            g('lblShadeTiltUp').textContent = tr('SETUP_TILT_OPEN');
            g('lblShadeTiltDown').textContent = tr('SETUP_TILT_CLOSE');
            [['SlackUp', 'DEVICE_DEADZONE_UP'], ['SlackDown', 'DEVICE_DEADZONE_DOWN'], ['MidUp', 'DEVICE_MIDCOURSE_UP'], ['MidDown', 'DEVICE_MIDCOURSE_DOWN']]
                .forEach(([n, k]) => { g('lblShade' + n).textContent = tr(k).replace(/\s*\(s\)$/, ''); });
            this.showShadeExtraTimes();
            disp('divSunSensor', st.sun);
            disp('divFlipPosition', st.fpos);
            disp('divFlipCommands', st.fcmd);
            // 'Simulate favorite position' only makes sense for a device with a My position: for the
            // noMyShadeTypes, the firmware never reaches a branch that reads simMy().
            disp('divSimMy', supportsMy);

        // A dry contact has no travel (st.lift is false) but does have a state to report: the row stays,
        // with the matching label.
        const isDry = this.dryContactShadeTypes.includes(type);
        // Switch-only settings. The duration shows only in pulse mode: in latching mode the contact holds,
        // there is nothing to time.
        disp('divShadeOutputMode', isDry, 'flex');
        disp('divShadePulseTime', isDry && g('selShadeOutputMode')?.value === '1', 'flex');
        disp('divShadeStateVocab', isDry, 'flex');

        // For a dry contact the inversion row still applies, but to something else: no '% open' to invert,
        // only the displayed state, so the label and its description follow the type. The `tr` attribute is
        // updated AS WELL as the text: the text serves now, the attribute at the next translator pass
        // (language change, translator.init()), as in setVRSunFlag.
        const fp = g('divFlipPosition');
        if (fp) {
            [['.gen-row-text > b', isDry ? 'DEVICE_FLIP_STATE' : 'DEVICE_FLIP_POSITION'],
             ['.gen-row-text > span', isDry ? 'DEVICE_STATE_DESC' : 'DEVICE_POSITION_DESC']].forEach(([sel, cle]) => {
                const el = fp.querySelector(sel);
                if (el) { el.setAttribute('tr', cle); el.innerText = tr(cle); }
            });
        }
        if (!st.sun && g('cbHasSunsensor')) g('cbHasSunsensor').checked = false;
        if (!supportsMy && g('cbSimMy')) g('cbSimMy').checked = false;
        this.relayoutOptionGrids();
        const prev = typeof shadeSetup !== 'undefined' && shadeSetup.editShade;
        if (!isNew && prev && prev.shadeId === parseInt(g('spanShadeId').innerText, 10)) {
            const preview = Object.assign({}, prev, { shadeType: type, tiltType: curTilt });
            shadeSetup.renderEditPanel(preview);
            this.setEditorMyValue(preview);
        }
        if (this._shdLoaded) this.renderShadeHero();
        get('shdPanels').querySelectorAll('.gen-grid').forEach(genGridSpan);
    }
    setEditorMyValue(shade) {
        const pos = get('valShadeMyPos'), tiltRow = get('rowShadeMyTilt');
        if (!pos || !shade) return;
        const st = this.shadeTypes.find(x => x.type === shade.shadeType);
        const val = (v) => typeof v === 'number' && v >= 0 ? `${v} %` : tr('CARD_MY_NONE');
        pos.textContent = val(shade.myPos);
        tiltRow.hidden = !(st && st.tilt) || !(shade.tiltType > 0);
        get('valShadeMyTilt').textContent = val(shade.myTiltPos);
    }
    // Travel times: milliseconds in the firmware, seconds in the record. Outside ui.toElement/fromElement,
    // hence tracked separately in the save bar and at save time.
    static SHADE_TIMES = [['fldShadeUpTime', 'upTime'], ['fldShadeDownTime', 'downTime'], ['fldShadeTiltUp', 'tiltTimeUp'], ['fldShadeTiltDown', 'tiltTimeDown'],
        ['fldShadeSlackUp', 'slackUp'], ['fldShadeSlackDown', 'slackDown'], ['fldShadeMidUp', 'upMidTime'], ['fldShadeMidDown', 'downMidTime'],
        ['fldShadeTiltDead', 'tiltDeadTime']];
    fillShadeTimes(shade) {
        Somfy.SHADE_TIMES.forEach(([id, k]) => { get(id).value = this.shadeTimeOf(shade, k); });
        this.fillTiltSteps(shade);
        this.showShadeExtraTimes();
        get('btnShadeTimes').querySelector('span').textContent = tr(shadeSetup.timesKnown(shade) ? 'SETUP_REMEASURE' : 'SETUP_MEASURE_TIMES');
    }
    // What a time field shows for a device, in seconds. The factory travel times of a device never timed stay blank.
    shadeTimeOf(d, k) { return !(d[k] > 0) || ['upTime', 'downTime'].includes(k) && !shadeSetup.timesKnown(d) ? '' : d[k] / 1000; }
    // Slat tilt by time or by motor steps. The duration of a step is the step size of the Behaviour
    // tile, which hides there meanwhile (see data-tiltsteps).
    static TILT_STEPS = [['fldTiltStepsClose', 'n'], ['fldTiltStepsOpen', 'm'], ['fldTiltStepsIdle', 'x']];
    canTiltSteps() {
        const v = (id) => parseInt(get(id).value, 10);
        return typeof shadeSetup !== 'undefined' && shadeSetup.canStep({ shadeType: v('selShadeType'), tiltType: v('selTiltType'), proto: v('selShadeProto'), bitLength: v('selShadeBitLength') });
    }
    fillTiltSteps(shade) {
        const on = shade.tiltSteps > 0, k = on ? shadeSetup.stepsOf(shade) : {};
        document.querySelector(`[name="shdTiltMethod"][value="${on ? 'steps' : 'time'}"]`).checked = true;
        Somfy.TILT_STEPS.forEach(([id, f]) => { get(id).value = get(id).defaultValue = k[f] ?? ''; });
        get('fldTiltStepTime').value = (shade.stepSize || 100) / 1000;
        this.showTiltFields();
    }
    showTiltFields() {
        const can = this.canTiltSteps(), steps = can && get('rbTiltSteps').checked, integ = get('selTiltType').value === '2';
        const show = (id, on, d) => { get(id).style.display = on ? d : 'none'; };
        show('shdTiltMethod', can, 'flex');
        show('shdTiltTimes', !steps, 'grid');
        show('shdTiltDead', !steps && integ, 'grid');
        show('shdTiltSteps', steps, 'grid');
        get('somfyShade').toggleAttribute('data-tiltsteps', steps);
        get('pShadeTilt').textContent = tr(steps ? 'DEVICE_TILT_STEPS_DESC' : 'DEVICE_TILT_TIMES_DESC');
        get('divShadeTilt').querySelector('.gen-btn span').textContent = tr(steps ? 'SETUP_STEP_RECOUNT' : 'SETUP_REMEASURE');
    }
    tiltStepTimeChanged(el) {
        const ms = Math.round(parseFloat(el.value) * 1000), sl = get('slidStepSize');
        if (!(ms >= 10 && ms <= 1000)) return;
        sl.value = ms;
        syncSliderProgress(sl);
        this.stepSizeChanged(sl);
    }
    changedTiltSteps() {
        const d = this._shdData;
        if (!d || !this.canTiltSteps()) return null;
        const was = d.tiltSteps > 0, on = get('rbTiltSteps').checked, name = (v) => tr(v ? 'DEVICE_TILT_BY_STEPS' : 'DEVICE_TILT_BY_TIME');
        const diffs = was === on ? [] : [{ label: tr('DEVICE_TILT_METHOD'), from: name(was), to: name(on) }];
        get('rbTiltSteps').classList.toggle('is-dirty', was !== on);
        if (!on) return was ? { diffs, fields: { tiltSteps: 0, tiltExtraSteps: 0 } } : null;
        Somfy.TILT_STEPS.forEach(([id]) => {
            const el = get(id);
            el.classList.toggle('is-dirty', el.value !== el.defaultValue);
            if (el.value !== el.defaultValue) diffs.push({ label: get(id.replace('fld', 'lbl')).textContent, from: el.defaultValue, to: el.value });
        });
        const ms = parseInt(get('slidStepSize').value, 10);
        if (!diffs.length && ms === d.stepSize) return null;
        const num = (id) => Number(get(id).value || NaN), k = { n: num('fldTiltStepsClose'), m: num('fldTiltStepsOpen'), x: Number(get('fldTiltStepsIdle').value) };
        return { diffs, fields: shadeSetup.stepsValid(k) ? shadeSetup.stepFields(k, ms) : null };
    }
    // "By steps" just chosen, nothing filled in: go straight to counting instead of saving an empty form.
    tiltSetup() {
        const id = parseInt(get('spanShadeId').innerText, 10), start = get('rbTiltSteps').checked && this.canTiltSteps() && !get('fldTiltStepsClose').value;
        if (start) { this.fillTiltSteps(this._shdData); this.updateShadeDirty(); }
        shadeSetup.fromEdit(id, 'tilt', start ? 'stry' : undefined);
    }
    showShadeExtraTimes() {
        const d = this._shdData || {}, type = parseInt(get('selShadeType').value, 10);
        const lift = get('shdTravelTimes').style.display !== 'none', saved = lift && d.shadeType === type;
        get('shdSlackTimes').style.display = lift && SETUP_SLACK_TYPES.includes(type) || saved && (d.slackUp || d.slackDown) ? 'grid' : 'none';
        get('shdMidTimes').style.display = lift && SETUP_CURVE_TYPES.includes(type) || saved && (d.upMidTime || d.downMidTime) ? 'grid' : 'none';
    }
    // Hidden by the device type, not by its tab: offsetParent would also drop a time typed in a tab left since.
    timeShown(id) { return !get(id).closest('#somfyShade [style*="display: none"]'); }
    // Fields this device uses whose value differs from the loaded one.
    changedShadeTimes() {
        if (!this._shdData) return [];
        return Somfy.SHADE_TIMES.filter(([id, k]) => {
            return this.timeShown(id) && get(id).value !== String(this.shadeTimeOf(this._shdData, k));
        }).map(([id, k]) => ({ id, k, el: get(id) }));
    }
    relayoutOptionGrids() {
        document.querySelectorAll('.options-grid').forEach(grid => {
            const items = [...grid.children];
            items.forEach(e => e.classList.remove('opt-span2'));
            const vis = items.filter(e => getComputedStyle(e).display !== 'none');
            if (vis.length % 2) vis[vis.length - 1].classList.add('opt-span2');
        });
    }
    onShadeBitLengthChanged(el) {
        get('somfyShade').setAttribute('data-bitlength', el.value);
        this.onShadeTypeChanged(el);
    }
    onShadeProtoChanged(el) {
        get('somfyShade').setAttribute('data-proto', el.value);
        this.showTiltFields();
        this.relayoutOptionGrids();
    }

    showEditShade(bShow) {
        closeOverlay(get('divLinkRepeater'));
        let el = get('somfyShade');
        if (el) el.style.display = bShow ? '' : 'none';
        if (!bShow) {
            clearDirty();
            if (this._shdSaveBar) this._shdSaveBar.update([]);
            routeSetEditor('divSomfyMotors', null);
            if (!isRouting && currentLeafId === 'divSomfyMotors') activateGrpid('divSomfyMotors', { replace: true });
        }
        if (bShow) {
            this.showEditGroup(false);
            this.showEditRoom(false);
        }
    }

    // A record reloaded onto itself (after a window, a save) keeps its tab and scroll; opened from the
    // list or on page reload, it takes the tab remembered for this item (bindGenTabs), otherwise General.
    _keepView(pageId, spanId, id, tabs) {
        const page = get(pageId), same = id !== undefined && page && page.style.display !== 'none' && get(spanId).innerText === String(id);
        const tab = same ? tabs.current() : 0, y = window.scrollY;
        const routeTab = routeEditorTab;
        routeEditorTab = '';
        return () => { if (same) { tabs.show(tab); window.scrollTo(0, y); } else tabs.select(routeTab); };
    }

    // =====================================================================
    // SECTION: DEVICE RECORD (same template as the group record)
    // =====================================================================
    _bindShadePage() {
        if (this._shdTabs) return;
        const page = get('somfyShade');
        this._shdTabs = bindGenTabs({ tabs: 'shdTabs', panels: 'shdPanels', pager: 'shdPager', prev: 'btnShdPrev', next: 'btnShdNext', route: 'divSomfyMotors', editor: true });
        ['input', 'change'].forEach(evt => page.addEventListener(evt, () => setTimeout(() => this.updateShadeDirty(), 0)));
        this._shdSaveBar = new SaveBar(page, { onSave: () => this.saveShade(), onRevert: () => this.revertShade() });
        new ResizeObserver(l => this.drawShadeHeroArt(l[0].contentRect)).observe(get('artShade'));
    }
    _dirtyDiffs(page, LB, loaded, skip) {
        const now = ui.fromElement(page), diffs = [];
        page.querySelectorAll('.is-dirty').forEach(el => el.classList.remove('is-dirty'));
        Object.keys(LB).forEach(k => {
            const el = page.querySelector(`[data-bind="${k}"]`);
            if (!el || String(now[k]) === String(loaded[k]) || skip?.(el)) return;
            el.classList.add('is-dirty');
            const show = (v) => el.type === 'checkbox' ? tr(v ? 'BT_YES' : 'BT_NO')
                : el.tagName === 'SELECT' ? (Array.from(el.options).find(o => o.value === String(v))?.text ?? v) : v;
            diffs.push({ label: tr(LB[k]), from: show(loaded[k]), to: show(now[k]) });
        });
        return { now, diffs };
    }
    _dirtyBar(bar, diffs) {
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        bar.update(diffs);
    }
    updateShadeDirty() {
        const page = get('somfyShade');
        if (!this._shdSaveBar || !this._shdLoaded || page.style.display === 'none') return;
        const LB = { name: 'NAME', shadeType: 'DEVICE_TYPE', tiltType: 'DEVICE_TILT_TYPE', roomId: 'ROOM', proto: 'PROTOCOL', bitLength: 'BIT', remoteAddress: 'DEVICE_ID',
            gpioUp: 'DEVICE_GPIO_UP', gpioMy: 'DEVICE_GPIO_MY', gpioDown: 'DEVICE_GPIO_DOWN', gpioLLTrigger: 'DEVICE_LL_TRIGGER', sunSensor: 'DEVICE_SUN_SENSOR',
            flipCommands: 'DEVICE_FLIP_COMMANDS', flipPosition: 'DEVICE_FLIP_POSITION', simMy: 'DEVICE_FAVORITE_POSITION', outputMode: 'DEVICE_OUTPUT_MODE_DESC',
            pulseTime: 'DEVICE_PULSE_TIME_DESC', stateVocab: 'DEVICE_STATE_VOCAB_DESC', repeats: 'FRAME_REPEATS', stepSize: page.hasAttribute('data-tiltsteps') ? 'DEVICE_STEP_TIME' : 'DEVICE_STEP_SIZE', ledFeedback: 'LED_FEEDBACK', dashShow: 'DASH_SHOW' };
        const { now, diffs } = this._dirtyDiffs(page, LB, this._shdLoaded);
        const times = this.changedShadeTimes();
        times.forEach(({ el }) => {
            el.classList.add('is-dirty');
            diffs.push({ label: get(el.id.replace('fld', 'lbl')).textContent, from: el.defaultValue, to: el.value });
        });
        const steps = this.changedTiltSteps();
        if (steps) diffs.push(...steps.diffs);
        this.previewSetupSteps(now, times, steps);
        this._dirtyBar(this._shdSaveBar, diffs);
        this.renderShadeHero();
    }
    // Setting by hand what a commissioning step sets counts as that step: it shows 'done' in the tile
    // at once, and the mask goes with the save (see saveShade).
    static STEP_OF_FIELD = { flipCommands: 'dir', upTime: 'cal', downTime: 'cal', slackUp: 'cal', slackDown: 'cal', upMidTime: 'cal', downMidTime: 'cal', tiltTimeUp: 'tilt', tiltTimeDown: 'tilt', tiltDeadTime: 'tilt',
        flipPosition: 'opts', sunSensor: 'opts', repeats: 'opts', ledFeedback: 'opts', simMy: 'opts' };
    previewSetupSteps(now, times, steps) {
        const d = this._shdData;
        if (!d || typeof shadeSetup === 'undefined' || get('spanShadeId').innerText === '*') return;
        const loaded = d.setupSteps || 0;
        let mask = loaded;
        const changed = Object.keys(Somfy.STEP_OF_FIELD).filter(k => k in now && String(now[k]) !== String(this._shdLoaded[k])).concat(times.map(t => t.k));
        changed.forEach(k => { mask |= SETUP_BIT[Somfy.STEP_OF_FIELD[k]]; });
        if (steps?.fields) mask |= SETUP_BIT.tilt;
        const preview = Object.assign({}, d, now, steps?.fields, { setupSteps: mask });
        times.forEach(({ el, k }) => { const v = parseFloat(el.value); if (!isNaN(v)) preview[k] = Math.round(v * 1000); });
        this._shdSteps = mask;
        const sig = JSON.stringify([mask, preview.flipCommands, preview.upTime, preview.downTime, preview.tiltTimeUp, preview.tiltTimeDown, preview.tiltSteps, preview.tiltExtraSteps, preview.sunSensor, preview.repeats]);
        if (sig === this._shdStepsSig) return;
        this._shdStepsSig = sig;
        shadeSetup.renderEditPanel(preview);
    }
    revertShade() {
        if (!this._shdData) return;
        const g = get;
        ui.toElement(g('somfyShade'), this._shdData);
        this.fillShadeTimes(this._shdData);
        g('somfyShade').setAttribute('data-bitlength', g('selShadeBitLength').value);
        this.onShadeProtoChanged(g('selShadeProto'));
        this.onShadeTypeChanged(g('selShadeType'));
        this.updateShadeDirty();
    }
    renderShadeHero() {
        const g = get, isNew = g('spanShadeId').innerText === '*';
        const name = g('fldShadeName').value.trim();
        const room = g('selShadeRoom').selectedOptions[0]?.text || tr('NO_ROOM');
        const type = g('selShadeType').selectedOptions[0]?.text || '';
        const proto = parseInt(g('selShadeProto').value, 10), protoTxt = g('selShadeProto').selectedOptions[0]?.text || '';
        // The type is the title: the name already appears in the mobile header and the breadcrumb.
        g('somfyHeaderTitle').textContent = isNew ? tr('DEVICE_CREATE_TITLE') : type || name || tr('DEVICE_EDIT_TITLE');
        g('somfyHeaderDesc').textContent = isNew ? tr('DEVICE_CREATE_DESC') : room;
        g('shdChipRoom').textContent = room;
        // IO relays have neither a frame length nor a radio address worth showing.
        g('shdChipRadio').textContent = proto >= 8 ? protoTxt : `${protoTxt} · ${g('selShadeBitLength').value} bits · ID ${g('fldShadeAddress').value}`;
    }
    renderShadeHeroState(shade) {
        const el = get('somfyHeaderState');
        if (!el) return;
        this.edPaintSlots(shade);
        const pos = shade && shade.tiltType !== 3 ? this.shadeStateText(this._edSlots) : '';
        const tilt = shade?.tiltType > 0 ? `<span title="${tr('SETUP_T_TILT')}">${shade.tiltPosition} %</span>` : '';
        el.innerHTML = pos && tilt ? `${pos}<i class="ed-state-sep"></i>${tilt}` : pos || tilt;
    }
    // Each frame advances the rolling counter, which the socket does not broadcast (that would allow
    // forging a frame): re-read the item, debounced, and only while its record is shown.
    refreshRollingCode(kind, id) {
        const S = kind === 'shade' ? 'Shade' : 'Group', page = get('somfy' + S), span = get(`span${S}Id`);
        if (!page || page.style.display === 'none' || span.innerText !== String(id)) return;
        clearTimeout(this['_roll' + S]);
        this['_roll' + S] = setTimeout(() => getJSON(`/${kind}?${kind}Id=${id}`, (err, x) => {
            if (err || !x || typeof x.lastRollingCode !== 'number' || span.innerText !== String(id)) return;
            get(`span${S}RollingCode`).textContent = x.lastRollingCode;
            const d = kind === 'shade' ? this._shdData : this._grpData;
            if (d) d.lastRollingCode = x.lastRollingCode;
        }), 800);
    }
    askRollingCode(kind) {
        const S = kind === 'shade' ? 'Shade' : 'Group', input = get(`fld${S}RollingCode`), shown = get(`span${S}RollingCode`);
        const id = parseInt(get(`span${S}Id`).innerText, 10), code = parseInt(input.value, 10);
        if (isNaN(code) || code < 0 || code > 65535) return ui.errorMessage(tr('ERR_ROLLING_CODE_INVALID'));
        ui.confirm({ title: tr(kind === 'shade' ? 'PROMPT_DEVICE_ROLLING' : 'PROMPT_GROUP_ROLLING'), confirm: tr('BT_APPLY'),
            desc: `<p>${tr(kind === 'shade' ? 'PROMPT_DEVICE_ROLLING_CONFIRM' : 'PROMPT_GROUP_ROLLING_CONFIRM').replace('{CODE}', code).replace('{OLD}', escHtml(shown.textContent))}</p>` }).then(ok => {
            if (!ok) return;
            putJSONSync('/setRollingCode', { [kind + 'Id']: id, rollingCode: code }, (err, x) => {
                if (err) return ui.serviceError(err);
                shown.textContent = x && typeof x.lastRollingCode === 'number' ? x.lastRollingCode : code;
                input.value = '';
                get(`btn${S}RollingCode`).disabled = true;
                ui.toast(tr('MSG_SAVE_SUCCESS'));
            });
        });
    }
    // Per-device LED feedback only makes sense if an LED is wired: without a pin the switch would
    // promise an effect that never happens. window.__ledPin comes from /loginContext, available before
    // any modal opens.
    applyLedFeedbackVisibility() {
        const has = typeof window.__ledPin === 'number' && window.__ledPin >= 0;
        document.querySelectorAll('.ledFeedbackRow').forEach(el => { el.style.display = has ? '' : 'none'; });
    }
    // Entry point for opening a device (new or existing): guards against losing the unsaved changes
    // of another item being edited.
    openEditShade(shadeId, opts) {
        if (shadeId !== undefined && currentLeafId !== 'divSomfyMotors') return activateGrpid('divSomfyMotors', { editor: shadeId, tab: (opts && opts.tab) || '' });
        confirmDiscardChanges(() => this._openEditShade(shadeId, opts));
    }
    _openEditShade(shadeId, opts) {
        const g = get,
        isNew = shadeId === undefined;

        if (isNew && this.shades?.length >= (this.maxShades ? this.maxShades - 2 : 30)) {
            routeSetEditor('divSomfyMotors', null, { replace: true });
            return ui.errorMessage(g('divSomfySettings'), tr('ERR_DEVICE_LIMIT_REACHED'));
        }

        const s = (id, d) => { const e = g(id); if(e) e.style.display = d; };
        this._bindShadePage();
        const restore = this._keepView('somfyShade', 'spanShadeId', shadeId, this._shdTabs);
        this.applyLedFeedbackVisibility();

        // A schedule targets an existing shadeId: impossible until the device is created.
        s('divScheduleSectionShade', isNew ? 'none' : 'flex');

        s('divshowSomfyButtons', 'flex');

        getJSONSync(isNew ? '/getNextShade' : `/shade?shadeId=${shadeId}`, (err, shade) => {
            if (err) {
                routeSetEditor('divSomfyMotors', null, { replace: true });
                return (opts && opts.silentError) ? undefined : ui.serviceError(err);
            }

            if (isNew) {
                Object.assign(shade, {
                    name: '', shadeType: 4, roomId: 0, downTime: 10000, upTime: 10000,
                    tiltTimeUp: 7000, tiltTimeDown: 7000, tiltFirstOnOpen: true, tiltFirstOnClose: true,
                    tiltType: 0, flipCommands: 0, flipPosition: 0, paired: 0, position: 0, tiltPosition: 0
                });
            }
            if (!isNew) {
                this.setLinkedRemotesList(shade);
                // Schedules attached to this device: reload the list on each opening, it may have changed elsewhere.
                this.updateScheduleList(() => { this.renderScheduleBadges('divShadeScheduleBadges', 'shade', shadeId); this.renderShadeSummary(shade); });
            }
            if (typeof shadeSetup !== 'undefined') shadeSetup.renderEditPanel(isNew ? null : shade);
            this.setEditorMyValue(isNew ? null : shade);



            g('spanShadeId').innerText = isNew ? '*' : shadeId;
            this.edTiltMode(false);
            // Creating goes through the wizard; a blank record stays reachable by URL (see .ed-new).
            g('somfyShade').classList.toggle('ed-new', isNew);

            // Slat order has no field: its commissioning task sets it.
            shade.dashShow = isNew || !this.dashHidden('shade', shadeId);
            ui.toElement(g('somfyShade'), shade);
            if (g('selShadeBitLength')) g('somfyShade').setAttribute('data-bitlength', g('selShadeBitLength').value);
            // data-proto is only set by onShadeProtoChanged (select change event): ui.toElement() above fills
            // selShadeProto but fires no change, so without this call the attribute kept the previous record's
            // value (e.g. new RTS device after leaving an IO-relay one unsaved) and divGPIOControl stayed visible.
            this.onShadeProtoChanged(g('selShadeProto'));
            this.onShadeTypeChanged(g('selShadeType'));
            this._shdData = shade;
            this._shdSteps = shade.setupSteps || 0;
            this._shdStepsSig = '';
            this.fillShadeTimes(shade);
            Somfy.SHADE_TIMES.forEach(([id]) => { g(id).defaultValue = g(id).value; });
            this._shdLoaded = ui.fromElement(g('somfyShade'));
            const paired = g('valShadePaired');
            paired.textContent = tr(shade.paired ? 'SETUP_PILL_PAIRED' : 'DEVICE_NOT_PAIRED');
            paired.classList.toggle('is-ok', !!shade.paired);
            g('valShadeInternalId').textContent = isNew ? '' : shadeId;
            g('fldShadeRollingCode').value = '';
            g('btnShadeRollingCode').disabled = true;
            g('spanShadeRollingCode').textContent = shade.lastRollingCode ?? '';
            this.renderShadeHeroState(isNew ? null : shade);
            if (!isNew) {
                this.renderShadeSummary(shade);
                this.paintRcTile('shade', shade);
            }
            this.showEditShade(true);
            restore();
            routeSetEditor('divSomfyMotors', isNew ? 'new' : shadeId, { label: isNew ? tr('DEVICE_CREATE_TITLE') : shade.name });
            // Start tracking changes only once the form holds the current values, so this programmatic fill
            // is not marked as modified.
            watchDirty(g('somfyShade'));
            this.updateShadeDirty();
        });
    }
    // Duplicated in the firmware (code -14): this check only exists to NAME the conflict. Domain = own
    // addresses of devices and groups, not linkedRemotes (listened to, not sent).
    remoteAddressOwner(address, exceptShadeId, exceptGroupId) {
        const addr = Number(address);
        if (!addr) return null;
        const shade = (this.shades || []).find(s => s.shadeId !== exceptShadeId && Number(s.remoteAddress) === addr);
        if (shade) return { name: shade.name, isGroup: false };
        const group = (this.groups || []).find(g => g.groupId !== exceptGroupId && Number(g.remoteAddress) === addr);
        return group ? { name: group.name, isGroup: true } : null;
    }
    // then: called after a successful save instead of reopening the record (see shadeSetup.fromEdit,
    // which saves the edited record before starting a task).
    saveShade(then) {
        const g = get,
        sId = parseInt(g('spanShadeId').innerText, 10),
        obj = ui.fromElement(g('somfyShade'));

        // Slat order is not sent from here: absent from the request, it stays as its task saved it.
        // Emptied pulse duration field: ui.fromElement returns `null`, which the firmware would clamp to its
        // lower bound (50 ms), too short for many relays and substituted silently. Drop the key instead:
        // absent from a request, it leaves the stored value unchanged, like the rest of fromJSON.
        if (obj.pulseTime === null || obj.pulseTime === '' || isNaN(obj.pulseTime)) delete obj.pulseTime;
        if (this._shdData && typeof this._shdSteps === 'number' && this._shdSteps !== (this._shdData.setupSteps || 0)) obj.setupSteps = this._shdSteps;
        // Only modified times are sent: the others stay as the wizard measured them.
        const times = this.changedShadeTimes();
        for (const { el, k } of times) {
            const slack = k.startsWith('slack'), mid = k.endsWith('MidTime'), dead = k === 'tiltDeadTime', v = el.value === '' && (slack || mid || dead) ? 0 : parseFloat(el.value);
            if (isNaN(v) || v < (slack || mid || dead ? 0 : 0.5) || v > (dead ? 5 : 180))
                return ui.fieldError(el, tr(dead ? 'ERR_TILT_DEADTIME_INVALID' : slack ? 'ERR_DEADZONE_INVALID' : mid ? 'ERR_MIDCOURSE_INVALID' : k.startsWith('tilt') ? 'SETUP_ERR_TILT_TIMES' : 'SETUP_ERR_TIMES'));
            obj[k] = Math.round(v * 1000);
        }
        const steps = this.changedTiltSteps();
        if (steps && !steps.fields) return ui.fieldError('fldTiltStepsClose', shadeSetup.t('ERR_TILT_STEPS_INVALID', { MAX: TILT_STEPS_MAX }));
        // First: a tilt time typed after going back to "By time" must win.
        if (steps) Object.assign(obj, steps.fields, times.length ? Object.fromEntries(times.map(t => [t.k, obj[t.k]])) : null);
        if (times.some(t => !t.k.startsWith('tilt'))) {
            const T = Object.assign({}, this._shdData, obj), su = T.slackUp || 0, sd = T.slackDown || 0, mu = T.upMidTime || 0, md = T.downMidTime || 0;
            // The time just typed is the one at fault, even when its neighbour fails the check.
            const at = (...ids) => ids.find(id => times.some(t => t.id === id)) || ids.find(id => this.timeShown(id));
            if (T.upTime - su < SETUP_MIN_MS) return ui.fieldError(at('fldShadeSlackUp', 'fldShadeUpTime'), tr('ERR_DEADZONE_TOO_LONG'));
            if (T.downTime - sd < SETUP_MIN_MS) return ui.fieldError(at('fldShadeSlackDown', 'fldShadeDownTime'), tr('ERR_DEADZONE_TOO_LONG'));
            if (mu && !(mu > su && mu < T.upTime)) return ui.fieldError(at('fldShadeMidUp', 'fldShadeSlackUp', 'fldShadeUpTime'), tr('ERR_MIDCOURSE_INVALID'));
            if (md && !(md < T.downTime - sd)) return ui.fieldError(at('fldShadeMidDown', 'fldShadeSlackDown', 'fldShadeDownTime'), tr('ERR_MIDCOURSE_INVALID'));
        }
        if (times.some(t => t.k.startsWith('tilt')) && parseInt(obj.tiltType ?? (this._shdData || {}).tiltType, 10) === 2) {
            const T = Object.assign({}, this._shdData, obj);
            if (T.tiltDeadTime && Math.min(T.tiltTimeUp, T.tiltTimeDown) - T.tiltDeadTime < SETUP_MIN_MS) return ui.fieldError('fldShadeTiltDead', tr('ERR_TILT_DEADTIME_TOO_LONG'));
        }

        if (!obj.name || obj.name.length > 20) return ui.fieldError('fldShadeName', tr('ERR_DEVICE_NAME_INVALID'));
        if (isNaN(obj.remoteAddress) || obj.remoteAddress < 1 || obj.remoteAddress > 16777215)
            return ui.fieldError('fldShadeAddress', tr('ERR_REMOTE_ADDRESS_INVALID'));
        // sId is NaN on creation: nothing is excluded from the scan, on purpose. The name goes into an
        // innerHTML, hence escHtml.
        const addrOwner = this.remoteAddressOwner(obj.remoteAddress, sId, 255);
        if (addrOwner) return ui.fieldError('fldShadeAddress', tr(addrOwner.isGroup ? 'ERR_REMOTE_ADDRESS_USED_GROUP' : 'ERR_REMOTE_ADDRESS_USED_DEVICE').replace('{name}', escHtml(addrOwner.name)));
        if (obj.proto === 8 || obj.proto === 9) {
            const isSp = [5, 14, 15, 16, 10].includes(obj.shadeType);

            if (obj.gpioUp === obj.gpioDown && !(isSp && obj.proto === 9)) {
                return ui.fieldError('selShadeGPIODown', tr('ERR_GPIO_UP_DOWN_NOT_UNIQUE'));
            }
            if (!isSp && obj.proto === 9 && (obj.gpioMy === obj.gpioUp || obj.gpioMy === obj.gpioDown)) {
                return ui.fieldError('selShadeGPIOMy', tr('ERR_GPIO_UP_DOWN_MY_NOT_UNIQUE'));
            }
        }
        const isNew = isNaN(sId) || sId >= 255;
        if (!isNew) obj.shadeId = sId;
        const dashShow = obj.dashShow !== false;
        delete obj.dashShow;

        putJSONSync(isNew ? '/addShade' : '/saveShade', obj, (err, shade) => {
            if (err) return ui.serviceError(err);

            logger.debug("Shade saved/added:", shade);
            const done = () => {
                ui.toast(isNew ? tr('MSG_ADD_SUCCESS') : tr('MSG_SAVE_SUCCESS'));
                clearDirty();
                if (this._shdSaveBar) this._shdSaveBar.update([]);
                this.updateShadeList()
                if (typeof then === 'function') return then(shade);
                this.openEditShade(shade.shadeId);
            };
            if (dashShow === this.dashHidden('shade', shade.shadeId)) this.setDashHidden('shade', shade.shadeId, !dashShow, done);
            else done();
        });
    }
    deleteShade(shadeId) {
        let valid = true;
        if (isNaN(shadeId) || shadeId >= 255 || shadeId <= 0) {
            ui.errorMessage(tr('ERR_DEVICE_ID_REQUIRED'));
            valid = false;
        }
        if (valid) {
            getJSONSync(`/shade?shadeId=${shadeId}`, (err, shade) => {
                if (err) ui.serviceError(err);
                else if (shade.inGroup) ui.errorMessage(tr('ERR_DEVICE_IN_GROUP'));
                else this.updateScheduleList(async () => {
                    const scheduleCount = (this.schedules || []).filter(sc => sc.targetType === 'shade' && sc.targetId === shadeId).length;
                    const sceneCount = (this.scenes || []).filter(sc => sc.steps.some(st => st.shadeId === shadeId)).length;
                    const cons = scheduleCount > 0 ? [tr('PROMPT_DELETE_TARGET_SCHEDULES').replace('{n}', scheduleCount)] : [];
                    if (sceneCount > 0) cons.push(tr('PROMPT_DELETE_SHADE_SCENES').replace('{n}', sceneCount));
                    const groupCount = (this.groups || []).filter(g => (g.linkedShades || []).some(x => x.shadeId === shadeId)).length;
                    if (groupCount > 0) cons.push(tr('PROMPT_DELETE_SHADE_GROUPS').replace('{n}', groupCount));
                    cons.push(tr('PROMPT_DELETE_DEVICE_WARNING'));
                    if (!await ui.confirm({ level: 'danger', icon: 'svg-trash', title: tr('PROMPT_DELETE_NAMED').replace('{name}', shade.name),
                        desc: `<p>${tr('PROMPT_IRREVERSIBLE')}</p>`, cons, confirm: tr('BT_DELETE_DEVICE') })) return;
                    putJSONSync('/deleteShade', { shadeId: shadeId }, (err) => {
                        if (err) ui.serviceError(err);
                        else if (get('spanShadeId').innerText === String(shadeId)) this.showEditShade(false);
                        this.updateShadeList(() => { if (groupCount > 0) this.updateGroupList(); });
                        if (scheduleCount > 0) this.updateScheduleList();
                        if (sceneCount > 0) this.updateSceneList();
                    });
                });
            });
        }
    }
    updateShadeList(cb) {
        getJSONSync('/shades', (err, shades) => {
            if (err) {
                logger.error('Failed to load shades:', err);
                ui.serviceError(err);
            }
            else {
                this.setShadesList(shades);
                if (typeof cb === 'function') cb();
            }
        });
    }

    sendCommand(shadeId, command, repeat, cb) {
        let obj = {};
        if (typeof shadeId.shadeId !== 'undefined') {
            obj = shadeId;
            cb = command;
            shadeId = obj.shadeId;
            repeat = obj.repeat;
            command = obj.command;
        }
        else {
            obj = { shadeId: shadeId };
            if (isNaN(parseInt(command, 10))) obj.command = command;
            else obj.target = parseInt(command, 10);
            if (typeof repeat === 'number') obj.repeat = parseInt(repeat);
        }
        this._cmd('/shadeCommand', obj, cb, () => this.refreshRollingCode('shade', shadeId));
    }
    _cmd(url, obj, cb, ok) {
        putJSON(url, obj, (err, r) => {
            if (!err && ok) ok();
            if (typeof cb === 'function') cb(err, r);
        });
    }
    sendCommandRepeat(shadeId, command, repeat, cb) {
        let obj = {};
        if (typeof shadeId.shadeId !== 'undefined') {
            obj = shadeId;
            cb = command;
            shadeId = obj.shadeId;
            repeat = obj.repeat;
            command = obj.command;
        }
        else {
            obj = { shadeId: shadeId, command: command };
            if (typeof repeat === 'number') obj.repeat = parseInt(repeat);
        }
        this._cmd('/repeatCommand', obj, cb);
    }
    sendTiltCommand(shadeId, command, cb) {
        const n = parseInt(command, 10);
        this._cmd('/tiltCommand', isNaN(n) ? { shadeId, command } : { shadeId, target: n }, cb);
    }
    async unlinkRemote(shadeId, remoteAddress) {
        const shade = (this.shades || []).find(x => x.shadeId === shadeId);
        if (!await ui.confirm({ title: tr('PROMPT_UNLINK_REMOTE'), confirm: tr('BT_UNLINK'),
            desc: `<p>${tr('PROMPT_UNLINK_REMOTE_DESC').replace('{name}', escHtml(shade ? shade.name : ''))}</p>` })) return;
        putJSONSync('/unlinkRemote', { shadeId: shadeId, remoteAddress: remoteAddress }, (err, shade) => {
            if (err) return ui.serviceError(err);
            this.setLinkedRemotesList(shade);
        });
    }

    // =========================================================================
    // SECTION: GROUPS
    // =========================================================================

    setGroupsList(groups) {
        this.groups = groups;
        let divCtl = '';
        let roomId = document.querySelector('.room-pill.active') ? parseInt(document.querySelector('.room-pill.active').getAttribute('data-roomid'), 10) : 0;

        if (typeof groups !== 'undefined') {
            this._dashSort(groups);

            for (let i = 0; i < groups.length; i++) {
                let group = groups[i];
                let room = _rooms.find(x => x.roomId === group.roomId) || { roomId: 0, name: '' };

                let memberCount = typeof group.linkedShades !== 'undefined' ? group.linkedShades.length : 0;
                let isSunActive = (group.flags & 0x01) ? 'true' : 'false';
                let equipmentText = tr('N_DEVICES').replace('{n}', memberCount);

                divCtl += this.dashGroupHtml(group, roomId === 0 || roomId === room.roomId, equipmentText, isSunActive);
            }
        }
        this.syncVRLayout();
        this.renderCfgPage('group');
        let groupControls = get('divGroupControls');
        groupControls.innerHTML = divCtl;
        this._gcRO?.disconnect();
        this._gcRO = new ResizeObserver(list => list.forEach(e => {
            const sh = (this.shades || []).find(x => x.shadeId === +e.target.dataset.shadeid);
            if (sh) this.dashDrawArt(e.target, sh, 0, e.contentRect);
        }));
        groupControls.querySelectorAll('.gc-art').forEach(el => this._gcRO.observe(el));
        groupControls.onclick = (e) => this.dashCardClick(e, 'group');
        this.checkEmptyState();
        let btns = groupControls.querySelectorAll('.cmd-button');
        for (let i = 0; i < btns.length; i++) {
            btns[i].addEventListener('click', (event) => {
                let groupId = parseInt(event.currentTarget.getAttribute('data-groupid'), 10);
                let cmd = event.currentTarget.getAttribute('data-cmd');
                if (cmd === 'sunflag') {
                    if (makeBool(event.currentTarget.getAttribute('data-on')))
                        this.sendGroupCommand(groupId, 'flag');
                    else
                        this.sendGroupCommand(groupId, 'sunflag');
                }
                else
                    this.cardGroupCommand(groupId, cmd);
            }, true);
        }
        this.applyDashHidden();
        this.updateRoomCounts();
        this.syncGroupMovement();
        this._syncScheduleIndicators();
    }
    // Group card: same bar as the devices, without icon. In compact mode (.dash-compact-groups) a single
    // row: name and summary on the left, up/my/down on the right (.gcard).
    dashGroupHtml(group, visible, summary, sunOn) {
        const id = group.groupId, members = group.linkedShades || [];
        const chev = (d) => `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${d === 'up' ? 'M6 15l6-6 6 6' : 'M6 9l6 6 6-6'}"/></svg>`;
        const key = (cmd, label, inner, cls = '') => `<button type="button" class="cmd-button dcard-kb${cls}" data-cmd="${cmd}" data-groupid="${id}" aria-label="${label}">${inner}</button>`;
        return `<div class="somfyGroupCtl gcard" style="${visible ? '' : 'display:none'}" data-groupid="${id}" data-roomid="${group.roomId}" data-remoteaddress="${group.remoteAddress}">
            <div class="gcard-head">
            <button type="button" class="gcard-name" onclick="somfy.openCardSheet('group', ${id});"><span class="groupctl-name">${escHtml(group.name)}${this.ccSunHtml(`data-groupid="${id}" data-on="${sunOn}"`, group.sunSensor)}</span><span class="gcard-sum">${groupSetup.isFree(group) ? '' : `<svg class="gc-link" role="img" aria-label="${escAttr(tr('GROUP_PAIRED'))}"><title>${tr('GROUP_PAIRED')}</title><use href="#svg-link"></use></svg>`}<span class="groupctl-open">${summary}</span></span>${members.length ? `<span class="gc-seg">${'<i></i>'.repeat(members.length)}</span>` : ''}</button>
            ${members.length ? `<span class="gc-pile">${members.slice(0, 4).map(m => `<span class="gc-art" data-shadeid="${m.shadeId}">${dashScene.tileArt()}</span>`).join('')}${members.length > 4 ? `<i class="gc-more">+${members.length - 4}</i>` : ''}</span>` : ''}
            <button type="button" class="cmd-button button-sunflag dcard-sun-btn" data-cmd="sunflag" data-groupid="${id}" data-on="${sunOn}" title="${tr('VR_SUN_FLAG')}" style="${group.sunSensor ? '' : 'display:none'}"><svg><use href="#svg-sun"></use></svg></button>
            </div>
            <div class="dcard-trio">${key('up', tr('BT_OPEN'), chev('up'))}${key('my', 'My', '<span class="dcard-my">my</span><i class="dcard-sq"></i>', ' is-mid')}${key('down', tr('BT_CLOSE'), chev('down'))}</div>
            </div>`;
    }
    setLinkedShadesList(group) {
        const hasShades = (group.linkedShades || []).length > 0;
        get('divSomfyGroupButtons')?.classList.toggle('disabled', !hasShades);
        groupSetup.renderMembers(group);
        ui.setFocus(get('btnLinkShade'), !hasShades);
    }
    procGroupState(state) {
        logger.debug('Group state update:', state);
        this.refreshRollingCode('group', state.groupId);
        if (this._vrTarget && this._vrTarget.type === 'group' && this._vrTarget.id === state.groupId) {
            this.setVRSunFlag(state.flags);
            this.setVRSunSensor(!!state.sunSensor);
        }
        let flags = document.querySelectorAll(`:is(.button-sunflag, .cc-sunb)[data-groupid="${state.groupId}"]`);
        for (let i = 0; i < flags.length; i++) {
            flags[i].style.display = state.sunSensor ? '' : 'none';
            // SunFlag = 0x01 (Sunny = 0x20 is the sensor state, not the sun mode).
            flags[i].setAttribute('data-on', (state.flags & 0x01) === 0x01 ? 'true' : 'false');
        }
    }


    showEditGroup(bShow) {
        closeOverlay(get('divLinkRepeater'));
        let el = get('somfyGroup');
        if (el) el.style.display = bShow ? '' : 'none';
        if (!bShow) {
            clearDirty();
            if (this._grpSaveBar) this._grpSaveBar.update([]);
            routeSetEditor('divSomfyGroups', null);
            if (!isRouting && currentLeafId === 'divSomfyGroups') activateGrpid('divSomfyGroups', { replace: true });
        }
        if (bShow) {
            this.showEditRoom(false);
            this.showEditShade(false);
        }
    }

    // =====================================================================
    // SECTION: GROUP RECORD (General template: tabs, save bar)
    // =====================================================================
    _bindGroupPage() {
        if (this._grpTabs) return;
        const page = get('somfyGroup');
        this._grpTabs = bindGenTabs({ tabs: 'grpTabs', panels: 'grpPanels', pager: 'grpPager', prev: 'btnGrpPrev', next: 'btnGrpNext', route: 'divSomfyGroups', editor: true });
        // After _markDirty (watchDirty), as in General: deferred one tick.
        ['input', 'change'].forEach(evt => page.addEventListener(evt, () => setTimeout(() => this.updateGroupDirty(), 0)));
        this._grpSaveBar = new SaveBar(page, { onSave: () => this.saveGroup(), onRevert: () => this.revertGroup() });
    }
    // The rolling code is not in the bar: it is applied separately, after confirmation.
    updateGroupDirty() {
        const page = get('somfyGroup');
        if (!this._grpSaveBar || !this._grpLoaded || page.style.display === 'none') return;
        const LB = { name: 'NAME', roomId: 'ROOM', proto: 'PROTOCOL', bitLength: 'BIT', remoteAddress: 'GROUP_ID', flipCommands: 'DEVICE_FLIP_COMMANDS', repeats: 'FRAME_REPEATS', ledFeedback: 'LED_FEEDBACK', dashShow: 'DASH_SHOW' };
        this._dirtyBar(this._grpSaveBar, this._dirtyDiffs(page, LB, this._grpLoaded, (el) => el.closest('.ledFeedbackRow')?.style.display === 'none').diffs);
        this.renderGroupHero();
    }
    revertGroup() {
        if (this._grpData) ui.toElement(get('somfyGroup'), this._grpData);
        this.updateGroupDirty();
    }
    renderGroupHero() {
        const g = get, isNew = g('spanGroupId').innerText === '*';
        const room = g('selGroupRoom').selectedOptions[0]?.text || tr('NO_ROOM');
        const n = ((this._grpData && this._grpData.linkedShades) || []).length;
        g('somfyGroupHeaderTitle').textContent = isNew ? tr('GROUP_CREATE_TITLE') : tr('GROUP_LABEL');
        g('somfyGroupHeaderDesc').textContent = isNew ? tr('GROUP_CREATE_DESC') : `${room} · ${tr('N_DEVICES').replace('{n}', n)}`;
        g('grpChipRoom').textContent = room;
        g('grpChipType').textContent = groupSetup.typeName(this._grpData);
        g('grpChipTypeIcon').setAttribute('href', `#${groupSetup.typeIcon(this._grpData)}`);
        g('grpChipRadio').textContent = `${this.frameProtoLabel(parseInt(g('selGroupProto').value, 10))} · ${g('selGroupBitLength').value} bits · ID ${g('fldGroupAddress').value}`;
    }
    openEditGroup(groupId, opts) {
        if (groupId !== undefined && currentLeafId !== 'divSomfyGroups') return activateGrpid('divSomfyGroups', { editor: groupId, tab: (opts && opts.tab) || '' });
        confirmDiscardChanges(() => this._openEditGroup(groupId, opts));
    }
    _openEditGroup(groupId, opts) {
        const g = get, isNew = groupId === undefined, page = g('somfyGroup');
        if (isNew && this.groups?.length >= (this.maxGroups ? this.maxGroups - 2 : 14)) {
            routeSetEditor('divSomfyGroups', null, { replace: true });
            return ui.errorMessage(g('divSomfySettings'), tr('ERR_GROUP_LIMIT_REACHED'));
        }
        this._bindGroupPage();
        const restore = this._keepView('somfyGroup', 'spanGroupId', groupId, this._grpTabs);
        this.applyLedFeedbackVisibility();
        g('divGroupMembers').innerHTML = '';
        g('divGroupScheduleBadges').innerHTML = '';
        getJSONSync(isNew ? '/getNextGroup' : `/group?groupId=${groupId}`, (err, group) => {
            if (err) {
                routeSetEditor('divSomfyGroups', null, { replace: true });
                return (opts && opts.silentError) ? undefined : ui.serviceError(err);
            }
            // Creating goes through the wizard; a blank record stays reachable by URL: with no saved group
            // there is nothing to pair or schedule (see .ed-new).
            if (isNew) Object.assign(group, { name: '', flipCommands: false, shades: [], linkedShades: [] });
            page.classList.toggle('ed-new', isNew);
            page.classList.toggle('grp-free', groupSetup.isFree(group));
            g('spanGroupId').innerText = isNew ? '*' : groupId;
            group.dashShow = isNew || !this.dashHidden('group', groupId);
            ui.toElement(page, group);
            this._grpData = group;
            this._grpLoaded = ui.fromElement(page);
            g('fldGroupRollingCode').value = '';
            g('btnGroupRollingCode').disabled = true;
            g('spanGroupRollingCode').textContent = group.lastRollingCode ?? '';
            if (!isNew) {
                this.setLinkedShadesList(group);
                this.paintRcTile('group', group);
                this.updateScheduleList(() => this.renderScheduleBadges('divGroupScheduleBadges', 'group', groupId));
            }
            this.showEditGroup(true);
            restore();
            routeSetEditor('divSomfyGroups', isNew ? 'new' : groupId, { label: isNew ? tr('GROUP_CREATE_TITLE') : group.name });
            watchDirty(page);
            this.updateGroupDirty();
        });
    }
    saveGroup() {
        const g = get,
        sId = g('spanGroupId').innerText,
        groupId = parseInt(sId, 10),
        obj = ui.fromElement(g('somfyGroup')),
        isNew = isNaN(groupId) || groupId >= 255;

        if (!obj.name || obj.name.length > 20) return ui.fieldError('fldGroupName', tr('ERR_DEVICE_NAME_INVALID'));
        if (isNaN(obj.remoteAddress) || obj.remoteAddress < 1 || obj.remoteAddress > 16777215)
            return ui.fieldError('fldGroupAddress', tr('ERR_REMOTE_ADDRESS_INVALID'));
        // groupId is NaN on creation: same exclusion as saveShade.
        const addrOwner = this.remoteAddressOwner(obj.remoteAddress, 255, groupId);
        if (addrOwner) return ui.fieldError('fldGroupAddress', tr(addrOwner.isGroup ? 'ERR_REMOTE_ADDRESS_USED_GROUP' : 'ERR_REMOTE_ADDRESS_USED_DEVICE').replace('{name}', escHtml(addrOwner.name)));
        if (!isNew) obj.groupId = groupId;
        const dashShow = obj.dashShow !== false;
        delete obj.dashShow;

        putJSONSync(isNew ? '/addGroup' : '/saveGroup', obj, (err, group) => {
            if (err) return ui.serviceError(err);
            const done = () => {
                ui.toast(tr(isNew ? 'MSG_ADD_SUCCESS' : 'MSG_SAVE_SUCCESS'));
                clearDirty();
                this._grpSaveBar.update([]);
                if (isNew && !(this.groups || []).some(x => x.groupId === group.groupId)) (this.groups = this.groups || []).push(group);
                this.openEditGroup(group.groupId);
                this.updateGroupList();
            };
            if (dashShow === this.dashHidden('group', group.groupId)) this.setDashHidden('group', group.groupId, !dashShow, done);
            else done();
        });
    }
    deleteGroup(groupId) {
        let valid = true;
        if (isNaN(groupId) || groupId >= 255 || groupId <= 0) {
            ui.errorMessage(tr('ERR_INVALID_GROUP_ID'));
            valid = false;
        }
        if (valid) {
            getJSONSync(`/group?groupId=${groupId}`, (err, group) => {
                if (err) ui.serviceError(err);
                else {
                    if (groupSetup.pairedIds(group).length > 0) {
                        ui.errorMessage(tr('ERR_GROUP_NOT_EMPTY'));
                    }
                    else this.updateScheduleList(async () => {
                        const scheduleCount = (this.schedules || []).filter(sc => sc.targetType === 'group' && sc.targetId === groupId).length;
                        if (!await ui.confirm({ level: 'danger', icon: 'svg-trash', title: tr('PROMPT_DELETE_NAMED').replace('{name}', group.name),
                            desc: `<p>${tr('PROMPT_IRREVERSIBLE')}</p>`, confirm: tr('BT_DELETE_GROUP'),
                            cons: scheduleCount > 0 ? [tr('PROMPT_DELETE_TARGET_SCHEDULES').replace('{n}', scheduleCount)] : [] })) return;
                        putJSONSync('/deleteGroup', { groupId: groupId }, (err) => {
                            if (err) ui.serviceError(err);
                            else if (get('spanGroupId').innerText === String(groupId)) this.showEditGroup(false);
                            this.updateGroupList();
                            if (scheduleCount > 0) this.updateScheduleList();
                        });
                    });
                }
            });
        }
    }
    updateGroupList(cb) {
        getJSONSync('/groups', (err, groups) => {
            if (err) {
                logger.error('Failed to load groups:', err);
                ui.serviceError(err);
            }
            else {
                logger.debug('Group list updated,', groups.length, 'groups');
                this.setGroupsList(groups);
                if (typeof cb === 'function') cb();
            }
        });
    }
    sendGroupRepeat(groupId, command, repeat, cb, stepSize) {
        let obj = { groupId: groupId, command: command };
        if (typeof repeat === 'number') obj.repeat = parseInt(repeat);
        if (typeof stepSize === 'number') obj.stepSize = parseInt(stepSize);
        // Same pattern as sendCommandRepeat(): `obj` (repeat/stepSize included) goes in the JSON body, the
        // URL has no query string: WebRadioCommands::handleRepeatCommand reads "repeat" from the query
        // string OR the JSON body, never both.
        this._cmd('/repeatCommand', obj, cb);
    }
    sendGroupCommand(groupId, command, repeat, cb, stepSize) {
        let obj = { groupId: groupId };
        if (isNaN(parseInt(command, 10))) obj.command = command;
        if (typeof repeat === 'number') obj.repeat = parseInt(repeat);
        if (typeof stepSize === 'number') obj.stepSize = parseInt(stepSize);
        this._cmd('/groupCommand', obj, cb, () => this.refreshRollingCode('group', groupId));
    }


    // =========================================================================
    // SECTION: REPEATERS
    // =========================================================================


    // `repeaters` and `repeaterNames` at the same level, in /controller as in the route responses. Each
    // repeater's last frame and signal are those seen by this browser since the page opened
    // (_onRepeaterFrame).
    setRepeaterList(data) {
        const list = data && Array.isArray(data.repeaters) ? data.repeaters : [];
        const names = data && Array.isArray(data.repeaterNames) ? data.repeaterNames : [];
        this.repeaters = list.map(Number);
        this.repeaterNames = {};
        this.repeaters.forEach((a, i) => { this.repeaterNames[a] = names[i] || ''; });
        this._renderRepeaters();
        if (typeof shadeSetup !== 'undefined' && shadeSetup.editShade) shadeSetup.renderRemoteTiles(shadeSetup.editShade);
    }
    // 'Repeat' switch of a linked remote (record): its address is known, no capture needed.
    setRemoteRepeated(address, on, cb) {
        const done = (err, data) => {
            if (err) ui.serviceError(err);
            else this.setRepeaterList(data);
            if (cb) cb(!err);
        };
        if (on) putJSON('/linkRepeater', { address: address }, done);
        else putJSONSync('/unlinkRepeater', { address: address }, done);
    }
    _renderRepeaters() {
        const seen = this._repeaterSeen || {}, list = this.repeaters || [], box = get('divRepeatList');
        const recent = list.reduce((a, r) => (seen[r] && (a === null || seen[r].at > seen[a].at)) ? r : a, null);
        const max = this.maxRepeaters || 7;
        const keep = this._rxKeepFocus(box);
        box.innerHTML = this._rxAddTileHtml('somfy.linkRepeatRemote()', 'REPEATER_CAPTURE', 'REPEATER_CAPTURE_DESC', list.length >= max)
            + list.map(r => this._repeaterCardHtml(r, seen[r], r === recent)).join('');
        keep();
        this._rxHero('divRepeaterPage', list.length, max);
        get('spanRepeaterFrames').innerText = this._repeaterFrames || 0;
        get('spanRepeaterLast').innerText = recent !== null ? this._listenerTime(seen[recent].at) : '—';
    }
    _repeaterCardHtml(address, seen, recent) {
        const known = this.frameAddressName(address);
        const hint = known && !known.own ? tr('REPEATER_OF').replace('%s', known.name) : tr('REPEATER_ADDRESS');
        const last = seen ? `${escHtml(seen.cmd || '?')} · ${this._listenerTime(seen.at)}` : tr('REPEATER_NO_FRAME');
        return `<div class="rx-tile${recent ? ' is-recent' : ''}" data-address="${address}">
            ${this._rxNameHtml(address, (this.repeaterNames || {})[address], hint, 'somfy.renameRepeater(this)')}
            <div class="ed-ro-list">
                <div class="ed-ro"><span>${tr('RADIO_RX_LAST')}</span><b>${last}</b></div>
                <div class="ed-ro"><span>${tr('M_SIGNAL')}</span><b>${this._rxSignalHtml(seen ? seen.rssi : -128, address)}</b></div>
                <div class="ed-ro"><span>${tr('RADIO_ADDRESS')}</span><b class="rx-mono">${address}</b></div>
            </div>
            <button type="button" class="gen-btn gen-btn-danger" onclick="somfy.unlinkRepeater('${address}');">${tr('BT_UNREPEAT')}</button>
        </div>`;
    }
    // Triggers and Repeater pages: add tile, column title, capacity gauge.
    _rxAddTileHtml(onclick, label, desc, full) {
        return `<button type="button" class="cfg-tile cfg-tile-add" onclick="${onclick};"${full ? ' disabled' : ''}><svg><use href="#svg-add"></use></svg><span>${tr(label)}</span><small>${tr(desc)}</small></button>`;
    }
    _rxHero(rootId, n, max) {
        const root = get(rootId);
        root.classList.toggle('is-empty', n === 0);
        const left = Math.max(0, max - n);
        root.querySelector('.gen-cap-n').innerHTML = `${n} <small>${tr('LIST_CAP_OF').replace('{MAX}', max)}</small>`;
        root.querySelector('.gen-cap-left').textContent = tr(left === 1 ? 'LIST_CAP_FREE_ONE' : 'LIST_CAP_FREE_MANY').replace('{N}', left);
        root.querySelector('.gen-cap').classList.toggle('is-full', left === 0);
        root.querySelector('.gen-meter i').style.width = `${Math.min(100, Math.round(n / max * 100))}%`;
    }
    _rxNameHtml(address, name, hint, onchange) {
        return `<div class="gen-input-box rx-name">
                <input class="gen-input" type="text" maxlength="20" value="${escAttr(name || '')}" placeholder="${escAttr(hint)}" aria-label="${escAttr(tr('NAME'))}" data-address="${escAttr(address)}" onchange="${onchange};" onkeydown="if (event.key === 'Enter') this.blur();">
                <svg class="rx-pen"><use href="#svg-edit"></use></svg>
            </div>`;
    }
    // A press or a frame redraws the whole list: the name being typed must survive it.
    _rxKeepFocus(box) {
        const act = box.contains(document.activeElement) ? document.activeElement : null;
        if (!act || !act.dataset.address) return () => {};
        const k = { addr: act.dataset.address, value: act.value, from: act.selectionStart, to: act.selectionEnd };
        return () => {
            const fld = box.querySelector(`input[data-address="${k.addr}"]`);
            if (fld) { fld.value = k.value; fld.focus(); fld.setSelectionRange(k.from, k.to); }
        };
    }
    _rxSignalHtml(rssi, address) {
        if (typeof rssi === 'number' && rssi > -128) this._storeRemoteSignal(address, rssi);
        else rssi = this._getStoredRemoteSignal(address);
        if (typeof rssi !== 'number') return '—';
        const n = rssi > -70 ? 4 : rssi > -80 ? 3 : 2;
        const bars = [4, 7, 10, 14].map((h, i) => `<i${i < n ? ' class="on"' : ''} style="height:${h}px"></i>`).join('');
        return `<span class="rx-bars sig-${this.rssiLevel(rssi)}" aria-hidden="true">${bars}</span>${rssi} ${tr('UNIT_DBM')}`;
    }
    _onRepeaterFrame(frame) {
        const addr = Number(frame.address);
        if (frame.valid === false || !(this.repeaters || []).includes(addr)) return;
        (this._repeaterSeen = this._repeaterSeen || {})[addr] = { cmd: frame.command, at: Date.now(), rssi: frame.rssi };
        this._repeaterFrames = (this._repeaterFrames || 0) + 1;
        this._renderRepeaters();
    }
    _frameFactsHtml(frame) {
        return `<div class="setup-facts"><span>${this.frameProtoLabel(frame.proto)}</span><span>${tr('SETUP_FACT_BITS').replace('{n}', frame.bits)}</span><span>${tr('SETUP_FACT_ADDR').replace('{addr}', frame.address)}</span><span>${frame.rssi} dBm</span></div>`;
    }
    // Link windows of the Triggers and Repeater pages: same shell (genmod-), same SETUP_LISTEN_MS
    // listening with a countdown; only the texts and the outcome differ.
    _rxLinkWin(id, o) {
        const div = document.createElement('div');
        const warn = o.warnKey ? `<p class="rx-link-warn"><svg><use href="#svg-warning"></use></svg><span>${tr(o.warnKey)}</span></p>` : '';
        div.id = id;
        div.className = 'modal-overlay genmod-overlay genmod-task';
        div.innerHTML = `<div class="message-content genmod-window">${genModalShell({
            id, icon: o.icon, skin: 'radio', sys: o.sys, titleKey: o.titleKey, descKey: o.descKey,
            stateKey: tr(o.countKey), stateValue: '', sectionKey: 'LINK_HEAD_LISTEN', hintKey: '', footId: id + 'Foot', bodyHtml: '',
            sideExtra: warn
        })}</div>`;
        if (warn) div.querySelector('.genmod-head').insertAdjacentHTML('afterend', warn);
        div.querySelector('.genmod-state').insertAdjacentHTML('beforeend', '<div class="rx-link-meter"><i></i></div>');
        div._max = o.max;
        this._rxLinkCount(div, o.count);
        div.onclick = (e) => { if (e.target.closest('[data-genmod-close]')) requestCloseOverlay(div); };
        div._onClosed = () => this._rxLinkStop(div);
        return div;
    }
    _rxLinkCount(div, n) {
        div.querySelector('.genmod-state-val').innerHTML = `${n}<small>${tr('LIST_CAP_OF').replace('{MAX}', div._max)}</small>`;
        div.querySelector('.rx-link-meter i').style.width = Math.min(100, Math.round(n / div._max * 100)) + '%';
    }
    _rxLinkStop(div) {
        clearTimeout(div._lkTimer);
        clearInterval(div._lkTick);
        div._lkTimer = div._lkTick = null;
    }
    _rxLinkListen(div, render) {
        this._rxLinkStop(div);
        const t0 = Date.now();
        div._lkTimer = setTimeout(() => { this._rxLinkStop(div); render('timeout'); }, SETUP_LISTEN_MS);
        render('listen');
        div._lkTick = setInterval(() => {
            const left = SETUP_LISTEN_MS - (Date.now() - t0);
            const c = div.querySelector('.rw-chrono'), b = div.querySelector('.rw-bar i');
            if (c) c.textContent = Math.max(0, Math.ceil(left / 1000)) + ' s';
            if (b) b.style.width = Math.min(100, (1 - left / SETUP_LISTEN_MS) * 100).toFixed(1) + '%';
        }, 250);
    }
    _rxLinkPanel(div, head, body, hint, btns) {
        div.querySelector('.genmod-head-title').textContent = tr(head);
        div.querySelector('.genmod-body').innerHTML = body;
        div.querySelector(`#${div.id}Hint`).textContent = hint ? tr(hint) : '';
        div.querySelector(`#${div.id}Foot`).innerHTML = btns;
    }
    _rxListenHtml(desc) {
        return `<h3 class="rw-title">${tr('LINK_PRESS_TITLE')}</h3><p class="rw-desc">${desc}</p>
            <div class="rw-listen"><span class="rw-listen-icon"><svg><use href="#svg-tabRadio"></use></svg></span>
            <div class="rw-listen-text"><b>${tr('SETUP_LISTEN_TITLE')}</b><div class="rw-bar"><i style="width:0%"></i></div></div>
            <span class="rw-chrono">${Math.round(SETUP_LISTEN_MS / 1000)} s</span></div>`;
    }
    _rxNoteHtml(cls, ico, title, html) {
        return `<div class="genmod-note ${cls}"><svg><use href="#svg-${ico}"></use></svg><div><b>${title}</b>${html}</div></div>`;
    }
    _rxBtn(key, attr, primary) {
        return `<button type="button" class="gen-btn${primary ? ' gen-btn-primary' : ''}" ${attr}>${tr(key)}</button>`;
    }
    // No naming step here: the firmware repeats as soon as it is saved.
    linkRepeatRemote() {
        const list = this.repeaters || [], max = this.maxRepeaters || 7;
        if (list.length >= max) {
            ui.errorMessage(tr('REPEAT_REMOTE_TITLE'), tr('ERR_REPEATER_FULL'));
            return;
        }
        const div = this._rxLinkWin('divLinkRepeater', { icon: 'svg-repeater', sys: true, titleKey: 'REPEATER_WIN_TITLE', descKey: 'REPEATER_WIN_DESC',
            countKey: 'REPEATER_LIST_TITLE', count: list.length, max, warnKey: 'REPEATER_WIN_WARN' });
        shOverlay(div);
        this._repeaterListen(div);
        return div;
    }
    _repeaterListen(div) {
        this._rxLinkListen(div, (st) => this._repeaterRender(div, st));
    }
    _repeaterRender(div, state, frame) {
        div._rpState = state;
        const close = this._rxBtn('BT_CLOSE', 'data-genmod-close');
        const facts = frame ? this._frameFactsHtml(frame) : '';
        if (state === 'listen') this._rxLinkPanel(div, 'LINK_HEAD_LISTEN', this._rxListenHtml(tr('REPEATER_LISTEN_DESC')), 'LINK_HINT_LISTEN', close);
        else if (state === 'timeout') this._rxLinkPanel(div, 'LINK_HEAD_RESULT', this._rxNoteHtml('is-warn', 'warning', tr('SETUP_TIMEOUT_TITLE'), `<span>${tr('SETUP_LINK_TIMEOUT_DESC')}</span>`), '', close + this._rxBtn('BT_RETRY', 'data-rp="listen"', true));
        else if (state === 'already') this._rxLinkPanel(div, 'LINK_HEAD_RESULT', this._rxNoteHtml('is-warn', 'warning', tr('REPEATER_ALREADY'), facts), '', close + this._rxBtn('BT_LISTEN_ANOTHER', 'data-rp="listen"', true));
        else {
            this._rxLinkPanel(div, 'LINK_HEAD_RESULT', this._rxNoteHtml('is-ok', 'check', tr('REPEATER_LINKED'), facts + `<span>${tr('REPEATER_LINKED_DESC')}</span>`), '', close + this._rxBtn('BT_REPEAT_ANOTHER', 'data-rp="listen"', true));
            this._rxLinkCount(div, (this.repeaters || []).length);
        }
        div.querySelectorAll('[data-rp="listen"]').forEach(b => b.onclick = () => {
            if ((this.repeaters || []).length >= div._max) { ui.errorMessage(tr('REPEAT_REMOTE_TITLE'), tr('ERR_REPEATER_FULL')); return; }
            this._repeaterListen(div);
        });
    }
    _handleRepeaterFrame(frame) {
        const div = get('divLinkRepeater');
        if (!div || div._rpState !== 'listen' || !frame.valid) return;
        this._rxLinkStop(div);
        if ((this.repeaters || []).includes(Number(frame.address))) return this._repeaterRender(div, 'already', frame);
        div._rpState = 'busy';
        const overlay = ui.waitMessage(div);
        putJSON('/linkRepeater', { address: frame.address }, (err, data) => {
            overlay.remove();
            if (err) {
                ui.serviceError(err);
                if (err.code === -18) return closeOverlay(div);
                return this._repeaterListen(div);
            }
            (this._repeaterSeen = this._repeaterSeen || {})[Number(frame.address)] = { cmd: frame.command, at: Date.now(), rssi: frame.rssi };
            this.setRepeaterList(data);
            this._repeaterRender(div, 'linked', frame);
        });
    }

    renameRepeater(fld) {
        const addr = Number(fld.dataset.address), old = (this.repeaterNames || {})[addr] || '';
        const name = fld.value.trim();
        if (name === old) return;
        putJSON('/renameRepeater', { address: addr, name: name }, (err, data) => {
            if (err) { ui.serviceError(err); fld.value = old; return; }
            this.setRepeaterList(data);
        });
    }
    async unlinkRepeater(address) {
        if (!await ui.confirm({ title: tr('PROMPT_UNLINK_REPEATER'), desc: `<p>${tr('PROMPT_UNLINK_REPEATER_DESC')}</p>`, confirm: tr('BT_UNREPEAT') })) return;
        putJSONSync('/unlinkRepeater', { address: address }, (err, repeaters) => {
            if (err) ui.serviceError(err);
            else this.setRepeaterList(repeaters);
        });
    }

    // =========================================================================
    // SECTION: LISTENED REMOTES (LISTENERS)
    // =========================================================================
    // Remotes paired with no device, whose presses are relayed to Home Assistant (`event` entity via
    // MQTT). Same visual language as the repeaters; the name is editable in place, since it is what
    // appears in Home Assistant.

    setListenerList(listeners) {
        this.listeners = Array.isArray(listeners) ? listeners : [];
        // Time of the last press, browser side: the firmware gives an age in seconds, frozen at read time.
        // Converted to a time, it can be shown without a refresh timer.
        this.listeners.forEach(l => {
            if (l.lastRxAt === undefined) l.lastRxAt = (typeof l.lastRxAgo === 'number' && l.lastRxAgo >= 0) ? Date.now() - l.lastRxAgo * 1000 : null;
        });
        this._renderListeners();
    }
    // The whole list is redrawn on each press (14 tiles at most): the 'last press' frame must leave the
    // previous tile. A name being typed survives the redraw.
    _renderListeners() {
        const list = this.listeners, box = get('divListenList');
        const recent = list.reduce((a, l) => (l.lastRxAt && (!a || l.lastRxAt > a.lastRxAt)) ? l : a, null);
        const max = this.maxListeners || 14;
        const keep = this._rxKeepFocus(box);
        box.innerHTML = this._rxAddTileHtml('somfy.linkListenRemote()', 'LISTENER_CAPTURE', 'LISTENER_CAPTURE_DESC', list.length >= max)
            + list.map(l => this._listenerCardHtml(l, l === recent)).join('');
        keep();
        this._rxHero('divListenerPage', list.length, max);
    }
    _listenerTime(t) {
        const d = new Date(t);
        return `${d.getHours().fmt('00')}:${d.getMinutes().fmt('00')}:${d.getSeconds().fmt('00')}`;
    }
    _listenerCardHtml(l, recent) {
        const addr = escAttr(l.address);
        const shade = l.linkedShadeId !== 255 ? (this.shades || []).find(s => s.shadeId === l.linkedShadeId) : null;
        const warn = shade ? `<p class="gen-tile-desc is-warning">${escHtml(tr('LISTENER_ALSO_MOVES').replace('%s', shade.name))}</p>` : '';
        const last = l.lastRxAt ? `${escHtml(l.lastCommand || '?')} · ${this._listenerTime(l.lastRxAt)}` : tr('LISTENER_NEVER_HEARD');
        return `<div class="rx-tile${recent ? ' is-recent' : ''}" data-address="${addr}">
            ${this._rxNameHtml(l.address, l.name, String(l.address), 'somfy.renameListenRemote(this)')}
            ${warn}
            <div class="ed-ro-list">
                <div class="ed-ro"><span>${tr('LISTENER_LAST_PRESS')}</span><b>${last}</b></div>
                <div class="ed-ro"><span>${tr('M_SIGNAL')}</span><b>${this._rxSignalHtml(l.lastRssi, l.address)}</b></div>
                <div class="ed-ro"><span>${tr('RADIO_ADDRESS')}</span><b class="rx-mono">${escHtml(l.address)}</b></div>
            </div>
            <button type="button" class="gen-btn gen-btn-danger" onclick="somfy.unlinkListenRemote('${addr}');">${tr('BT_UNLISTEN')}</button>
        </div>`;
    }
    // WebSocket `listenerEvent` (SomfyShadeController::processListenerFrame): a kept press, already
    // deduplicated by the firmware.
    procListenerEvent(evt) {
        const l = (this.listeners || []).find(x => Number(x.address) === Number(evt.address));
        if (!l) return;
        l.lastCommand = evt.command;
        l.lastRxAt = Date.now();
        l.lastRssi = evt.rssi;
        this._renderListeners();
    }

    linkListenRemote() {
        const list = this.listeners || [], max = this.maxListeners || 14;
        if (list.length >= max) {
            ui.errorMessage(tr('LISTENER_TITLE'), tr('ERR_LISTENER_FULL'));
            return;
        }
        const div = this._rxLinkWin('divLinkListener', { icon: 'svg-remote', titleKey: 'LISTENER_CAPTURE', descKey: 'LISTENER_WIN_DESC',
            countKey: 'LISTENER_PAGE_TITLE', count: list.length, max });
        shOverlay(div);
        this._listenerListen(div);
        return div;
    }
    _listenerListen(div) {
        this._rxLinkListen(div, (st) => this._listenerRender(div, st));
    }
    _listenerRender(div, state, frame) {
        div._llState = state;
        const close = this._rxBtn('BT_CLOSE', 'data-genmod-close');
        const facts = frame ? this._frameFactsHtml(frame) : '';
        if (state === 'listen') this._rxLinkPanel(div, 'LINK_HEAD_LISTEN', this._rxListenHtml(`${tr('LISTENER_SCAN_STEP_1')} ${tr('LISTENER_SCAN_STEP_2')}`), 'LINK_HINT_LISTEN', close);
        else if (state === 'timeout') this._rxLinkPanel(div, 'LINK_HEAD_RESULT', this._rxNoteHtml('is-warn', 'warning', tr('SETUP_TIMEOUT_TITLE'), `<span>${tr('SETUP_LINK_TIMEOUT_DESC')}</span>`), '', close + this._rxBtn('BT_RETRY', 'data-ll="listen"', true));
        else if (state === 'already') {
            const l = this.listeners.find(x => Number(x.address) === Number(frame.address));
            this._rxLinkPanel(div, 'LINK_HEAD_RESULT', this._rxNoteHtml('is-warn', 'warning', escHtml(tr('LISTENER_ALREADY').replace('%s', l.name || l.address)), facts), '', close + this._rxBtn('BT_LISTEN_ANOTHER', 'data-ll="listen"', true));
        } else {
            const known = this.frameAddressName(frame.address);
            const shared = known && !known.own ? this._rxNoteHtml('is-warn', 'warning', '', `<span>${escHtml(tr('LISTENER_ALSO_MOVES').replace('%s', known.name))}</span>`) : '';
            this._rxLinkPanel(div, 'LINK_HEAD_RESULT', this._rxNoteHtml('is-ok', 'check', tr('SETUP_REMOTE_OK'), facts) + shared
                + `<div class="gen-field rx-link-name"><label class="gen-field-label" for="fldListenerName">${tr('NAME')}</label>
                <div class="gen-input-box"><input id="fldListenerName" class="gen-input" type="text" maxlength="20" placeholder="${escAttr(String(frame.address))}"></div>
                <p class="gen-tile-desc">${tr('LISTENER_NAME_DESC')}</p></div>`,
                'LISTENER_NAME_HINT', this._rxBtn('BT_CANCEL', 'data-genmod-close') + this._rxBtn('BT_SAVE', 'data-ll="save"', true));
        }
        div.querySelectorAll('[data-ll="listen"]').forEach(b => b.onclick = () => this._listenerListen(div));
        const save = div.querySelector('[data-ll="save"]');
        if (save) save.onclick = () => {
            const overlay = ui.waitMessage(div);
            putJSON('/linkListener', { address: Number(frame.address), name: div.querySelector('#fldListenerName').value.trim() }, (err, data) => {
                overlay.remove();
                if (err) { ui.serviceError(err); return; }
                closeOverlay(div);
                this.setListenerList(data);
            });
        };
        const fld = div.querySelector('#fldListenerName');
        if (fld) {
            fld.focus();
            fld.onkeydown = (e) => { if (e.key === 'Enter') save.click(); };
        }
    }
    // Frame received while listening. A frame from a device's or group's own address cannot come from
    // here (the device does not hear itself transmit); the firmware would refuse it (code -14).
    _handleListenerFrame(frame) {
        const div = get('divLinkListener');
        if (!div || div._llState !== 'listen' || !frame.valid) return;
        this._rxLinkStop(div);
        const exists = (this.listeners || []).some(x => Number(x.address) === Number(frame.address));
        this._listenerRender(div, exists ? 'already' : 'captured', frame);
    }
    renameListenRemote(fld) {
        const l = (this.listeners || []).find(x => String(x.address) === fld.dataset.address);
        if (!l) return;
        const name = fld.value.trim();
        if (name === (l.name || '')) return;
        putJSON('/renameListener', { address: Number(l.address), name: name }, (err, data) => {
            if (err) { ui.serviceError(err); fld.value = l.name || ''; return; }
            this.setListenerList(data);
        });
    }
    async unlinkListenRemote(address) {
        if (!await ui.confirm({ title: tr('PROMPT_UNLINK_LISTENER'), desc: `<p>${tr('PROMPT_UNLINK_LISTENER_DESC')}</p>`, confirm: tr('BT_UNLISTEN') })) return;
        putJSONSync('/unlinkListener', { address: Number(address) }, (err, listeners) => {
            if (err) ui.serviceError(err);
            else this.setListenerList(listeners);
        });
    }

}
var somfy = new Somfy();
