// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
class MQTT {
    initialized = false;
    // Root topic actually stored by the firmware. The panel is only loaded when the socket opens
    // (20-shell.js), not when the tab is revisited, so a rejected root topic would otherwise stay
    // on screen as if it had been saved. Used to put the field back in line on a rejection.
    storedRootTopic = '';
    init() {
        this.initialized = true;
        const page = get('divMQTT');
        bindGenSections(page);
        // Deferred one tick: _markDirty (watchDirty) runs after this listener.
        ['input', 'change'].forEach(evt => page.addEventListener(evt, () => setTimeout(() => this.updateDirtyCount(), 0)));
        this._saveBar = new SaveBar(page, { onSave: () => this.connectMQTT(), onRevert: () => this.revertPage() });
    }

    async loadMQTT() {
        getJSONSync('/mqttsettings', (err, settings) => {
            if (err) {
                ui.serviceError(err);
            } else {
                this._settings = settings;
                this.storedRootTopic = settings.rootTopic || '';
                this._applySettings();
                watchDirty(get('divMQTT'));
                this.updateDirtyCount();
            }
        });
    }
    // Shows the saved state: on load, after a save and on Cancel.
    _applySettings() {
        const s = this._settings;
        ui.toElement(get('divMQTT'), { mqtt: s });
        // The server never returns the password, only whether one is set: show a dummy mask.
        resetSecretField(get('fldMqttPassword'), s.hasPassword);
        this._render();
    }
    // Hero and topic previews follow the input before anything is saved.
    _render() {
        const on = get('cbMqttEnabled').checked, disco = get('cbPubDisco').checked;
        const root = get('fldMqttTopic').value.trim() || '…';
        const dTopic = get('fldDiscoTopic').value.trim() || '…';
        const user = get('fldMqttUsername').value.trim();
        const st = this._status(on);
        get('mqttHeroSvg').setAttribute('class', st.cls);
        get('mqttHeroTitle').textContent = st.text;
        get('mqttHeroBroker').textContent = `mqtt://${get('fldMqttHost').value.trim() || '…'}:${get('fldMqttPort').value.trim() || '…'}`;
        get('mqttHeroRoot').textContent = root;
        get('mqttHeroDisco').textContent = disco ? tr('MQTT_HERO_DISCO_ON').replace('{TOPIC}', dTopic) : tr('MQTT_HERO_DISCO_OFF');
        get('mqttHeroCred').textContent = user ? tr('MQTT_HERO_CRED_USER').replace('{USER}', user) : tr('NONE');
        get('mqttHeroSum').textContent = `${get('mqttHeroBroker').textContent.replace('mqtt://', '')} · ${root}`;
        get('mqttOffNote').hidden = on;
        get('divMQTT').classList.toggle('mqtt-off', !on);
        get('haDiscoState').textContent = `${tr(on && disco ? 'ENABLED' : 'IS_DISABLED')} · ${tr('HA_DISCO_LINK')}`;
        get('codeMqttStatus').textContent = root + '/status';
        get('codeMqttPos').textContent = root + '/shades/1/position';
        get('codeMqttCmd').textContent = root + '/shades/1/target/set';
        get('codeMqttDisco').textContent = dTopic + '/cover/1/config';
        get('mqttPrevDisco').hidden = !disco;
        get('mqttPrevDiscoOff').hidden = disco;
        get('fldDiscoTopic').disabled = !disco;
    }
    _status(on) {
        const s = this._settings || {};
        if (!on) return { cls: 'is-off', text: tr('IS_DISABLED') };
        if (!s.enabled || s.connected === undefined) return { cls: 'is-good', text: tr('ENABLED') };
        if (s.connected) return { cls: 'is-good', text: tr('NET_STATUS_UP') };
        if (s.connState === -1) return { cls: 'is-medium', text: tr('MQTT_STATE_CONNECTING') };
        const why = { '-2': 'MQTT_FAIL_UNREACHABLE', '-4': 'MQTT_FAIL_TIMEOUT', 4: 'MQTT_FAIL_CREDENTIALS', 5: 'MQTT_FAIL_UNAUTHORIZED' }[s.connState] || 'MQTT_FAIL_RETRY';
        return { cls: 'is-medium', text: `${tr('NET_STATUS_DOWN')} · ${tr(why)}` };
    }
    refreshStatus(polls = 0) {
        clearTimeout(this._statusTimer);
        if (!this._settings) return;
        getJSON('/mqttsettings', (err, s) => {
            if (err || !s || !this._settings) return;
            this._settings.connected = s.connected;
            this._settings.connState = s.connState;
            this._render();
            if (polls > 0 && s.enabled && !s.connected && get('divMQTT').offsetParent) this._statusTimer = setTimeout(() => this.refreshStatus(polls - 1), 3000);
        });
    }
    _fields() {
        const s = this._settings || {};
        const yesNo = (v) => tr(v ? 'BT_YES' : 'BT_NO');
        const field = (label, id, saved, now, show = (v) => v, secret = false) => ({ label, el: get(id), saved, now, show, secret });
        const val = (id) => get(id).value;
        return [
            field('MQTT_HERO_ENABLE', 'cbMqttEnabled', !!s.enabled, get('cbMqttEnabled').checked, yesNo),
            field('MQTT_HOST', 'fldMqttHost', s.hostname || '', val('fldMqttHost')),
            field('MQTT_PORT', 'fldMqttPort', String(s.port ?? ''), val('fldMqttPort')),
            field('MQTT_USERNAME', 'fldMqttUsername', s.username || '', val('fldMqttUsername')),
            field('SECURITY_PASSWORD', 'fldMqttPassword', '', secretValue(get('fldMqttPassword')), undefined, true),
            field('MQTT_ROOT_TOPIC', 'fldMqttTopic', s.rootTopic || '', val('fldMqttTopic')),
            field('MQTT_CLIENT_ID', 'fldMqttClientId', s.clientId || '', val('fldMqttClientId')),
            field('MQTT_PUB_DISCOVERY', 'cbPubDisco', !!s.pubDisco, get('cbPubDisco').checked, yesNo),
            field('MQTT_DISCOVERY_TOPIC', 'fldDiscoTopic', s.discoTopic || '', val('fldDiscoTopic'))
        ].filter(f => String(f.saved) !== String(f.now));
    }
    updateDirtyCount() {
        if (!this._settings) return;
        const diffs = this._fields(), page = get('divMQTT');
        if (this._saveBar && page.offsetParent) {
            page.querySelectorAll('.is-dirty').forEach(el => el.classList.remove('is-dirty'));
            diffs.forEach(f => f.el.classList.add('is-dirty'));
            this._saveBar.update(diffs.map(f => ({ label: tr(f.label), from: f.show(f.saved), to: f.show(f.now), secret: f.secret })));
        }
        _recomputeIsDirty();
        if (!isDirty) document.body.classList.remove('dirty-alerted');
        this._render();
    }
    revertPage() {
        if (!this._settings) return;
        this._applySettings();
        this.updateDirtyCount();
    }

    connectMQTT() {
        const d = get('divMQTT');
        let obj = ui.fromElement(d);
        // Empty string if the dummy mask was never cleared (password unchanged).
        obj.mqtt.password = secretValue(get('fldMqttPassword'));

        if (obj.mqtt.enabled && (typeof obj.mqtt.hostname !== 'string' || obj.mqtt.hostname.length === 0)) {
            return ui.fieldError('fldMqttHost', tr('ERR_MQTT_HOSTNAME_REQUIRED'));
        }
        if (typeof obj.mqtt.hostname === 'string' && obj.mqtt.hostname.length > 64) {
            return ui.fieldError('fldMqttHost', tr('ERR_HOSTNAME_MAX_LENGTH_64'));
        }

        // The field is type="text" and the firmware stores the port as a uint16_t, which silently
        // truncates anything above 65535 instead of rejecting it.
        if (isNaN(obj.mqtt.port) || obj.mqtt.port < 1 || obj.mqtt.port > 65535) {
            return ui.fieldError('fldMqttPort', tr('ERR_MQTT_PORT_HINT'));
        }

        if (typeof obj.mqtt.username === 'string' && obj.mqtt.username.length > 32) {
            return ui.fieldError('fldMqttUsername', tr('ERR_USERNAME_MAX_LENGTH_32'));
        }

        if (typeof obj.mqtt.password === 'string' && obj.mqtt.password.length > 32) {
            return ui.fieldError('fldMqttPassword', tr('ERR_PASSWORD_MAX_LENGTH_32'));
        }

        if (typeof obj.mqtt.rootTopic === 'string' && obj.mqtt.rootTopic.length > 64) {
            return ui.fieldError('fldMqttTopic', tr('ERR_ROOT_TOPIC_MAX_LENGTH_64'));
        }

        // An empty or wildcard root topic would expose the command topics (shades/+/target/set) to
        // any broker client. The firmware rejects it with a 400 (MQTTSettings::fromJSON); checked
        // here to explain why. Checked even when MQTT is disabled: the setting is saved either way.
        if (typeof obj.mqtt.rootTopic !== 'string' || obj.mqtt.rootTopic.trim().length === 0
            || /[+#]/.test(obj.mqtt.rootTopic) || /^[\/$]/.test(obj.mqtt.rootTopic)) {
            ui.errorMessage(tr('ERR_ROOT_TOPIC_INVALID'), tr('ERR_ROOT_TOPIC_HINT'));
            // Restore the stored value: nothing reloads this panel before the next socket open, so
            // the rejected value would stay on screen and read as saved.
            const fld = get('fldMqttTopic');
            fld.value = this.storedRootTopic;
            fld.focus();
            fld.select();
            return;
        }

        putJSONSync('/connectmqtt', obj.mqtt, (err, response) => {
            if (err) {
                ui.serviceError(err);
                logger.error('Failed to save MQTT settings:', err);
            } else {
                ui.toast(tr('MSG_SAVE_SUCCESS'));
                logger.debug('MQTT settings saved:', response);
                // The response is the settings as stored: the only reference for a later rejection.
                if (response && typeof response.rootTopic === 'string') this.storedRootTopic = response.rootTopic;
                if (response && typeof response.hostname === 'string') this._settings = Object.assign(response, { connected: false, connState: -1 });
                this._applySettings();
                this._statusTimer = setTimeout(() => this.refreshStatus(10), 3000);
                clearDirty(get('divMQTT'));
                this.updateDirtyCount();
            }
        });
    }
}

var mqtt = new MQTT();
