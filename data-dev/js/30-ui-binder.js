// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
class UIBinder {
    setValue(el, val) {
        if (el instanceof HTMLInputElement) {
            switch (el.type.toLowerCase()) {
                case 'checkbox':
                    el.checked = makeBool(val);
                    break;
                case 'range':
                    let dt = el.getAttribute('data-datatype');
                    let mult = parseInt(el.getAttribute('data-mult') || 1, 10);
                    switch (dt) {
                        // We always range with integers
                        case 'float':
                            el.value = Math.round(parseInt(val * mult, 10));
                            break;
                        case 'index':
                            let ivals = JSON.parse(el.getAttribute('data-values'));
                            for (let i = 0; i < ivals.length; i++) {
                                if (ivals[i].toString() === val.toString()) {
                                    el.value = i;
                                    break;
                                }
                            }
                            break;
                        default:
                            el.value = parseInt(val, 10) * mult;
                            break;
                    }
                    syncSliderProgress(el);
                    break;
                default:
                    el.value = val;
                    break;
            }
        }
        else if (el instanceof HTMLSelectElement) {
            let ndx = 0;
            for (let i = 0; i < el.options.length; i++) {
                let opt = el.options[i];
                if (opt.value === val.toString()) {
                    ndx = i;
                    break;
                }
            }
            el.selectedIndex = ndx;
        }
        else if (el instanceof HTMLElement) el.innerHTML = val;
    }
    getValue(el, defVal) {
        let val = defVal;
        if (el instanceof HTMLInputElement) {
            switch (el.type.toLowerCase()) {
                case 'checkbox':
                    val = el.checked;
                    break;
                case 'range':
                    let dt = el.getAttribute('data-datatype');
                    let mult = parseInt(el.getAttribute('data-mult') || 1, 10);
                    switch (dt) {
                        // We always range with integers
                        case 'float':
                            val = parseInt(el.value, 10) / mult;
                            break;
                        case 'index':
                            let ivals = JSON.parse(el.getAttribute('data-values'));
                            val = ivals[parseInt(el.value, 10)];
                            break;
                        default:
                            val = parseInt(el.value / mult, 10);
                            break;
                    }
                    break;
                default:
                    val = el.value;
                    break;
            }
        }
        else if (el instanceof HTMLSelectElement) val = el.value;
        else if (el instanceof HTMLElement) val = el.innerHTML;
        return val;
    }
    toElement(el, val) {
        let flds = el.querySelectorAll('*[data-bind]');
        flds.forEach((fld) => {
            let prop = fld.getAttribute('data-bind');
            let arr = prop.split('.');
            let tval = val;
            for (let i = 0; i < arr.length; i++) {
                var s = arr[i];
                if (typeof s === 'undefined' || !s) continue;
                let ndx = s.indexOf('[');
                if (ndx !== -1) {
                    const ord = parseInt(s.substring(ndx + 1, s.indexOf(']')), 10);
                    s = s.substring(0, ndx);
                    ndx = ord;
                }
                tval = tval[s];
                if (typeof tval === 'undefined') break;
                if (ndx >= 0) tval = tval[ndx];
            }
            if (typeof tval !== 'undefined') {
                if (typeof fld.val === 'function') fld.val(tval);
                else {
                    if (fld.getAttribute('data-fmttype') === 'number') {
                        if (typeof tval !== 'number') tval = parseFloat(tval);
                        tval = tval.fmt(fld.getAttribute('data-fmtmask'), fld.getAttribute('data-fmtempty') || '');
                    }
                    this.setValue(fld, tval);
                }
            }
        });
    }
    fromElement(el, obj, arrayRef) {
        if (typeof arrayRef === 'undefined' || arrayRef === null) arrayRef = [];
        if (typeof obj === 'undefined' || obj === null) obj = {};
        if (el.hasAttribute('data-bind')) this._bindValue(obj, el, this.getValue(el), arrayRef);
        let flds = el.querySelectorAll('*[data-bind]');
        flds.forEach((fld) => {
            if (!makeBool(fld.getAttribute('data-setonly')))
                this._bindValue(obj, fld, this.getValue(fld), arrayRef);
        });
        return obj;
    }
    parseNumber(val) {
        if (val === null) return;
        if (typeof val === 'undefined') return val;
        if (typeof val === 'number') return val;
        if (typeof val.getMonth === 'function') return val.getTime();
        var tval = val.replace(/[^0-9\.\-]+/g, '');
        return tval.indexOf('.') !== -1 ? parseFloat(tval) : parseInt(tval, 10);
    }
    _bindValue(obj, el, val, arrayRef) {
        var binding = el.getAttribute('data-bind');
        var dataType = el.getAttribute('data-datatype');
        if (binding && binding.length > 0) {
            var sRef = '';
            var arr = binding.split('.');
            var t = obj;
            for (var i = 0; i < arr.length - 1; i++) {
                let s = arr[i];
                if (typeof s === 'undefined' || s.length === 0) continue;
                sRef += '.' + s;
                var ndx = s.lastIndexOf('[');
                if (ndx !== -1) {
                    var v = s.substring(0, ndx);
                    var ndxEnd = s.lastIndexOf(']');
                    var ord = parseInt(s.substring(ndx + 1, ndxEnd), 10);
                    if (isNaN(ord)) ord = 0;
                    if (typeof arrayRef[sRef] === 'undefined') {
                        if (typeof t[v] === 'undefined') {
                            t[v] = new Array();
                            t[v].push(new Object());
                            t = t[v][0];
                            arrayRef[sRef] = ord;
                        }
                        else {
                            let k = arrayRef[sRef];
                            if (typeof k === 'undefined') {
                                let a = t[v];
                                k = a.length;
                                arrayRef[sRef] = k;
                                a.push(new Object());
                                t = a[k];
                            }
                            else
                                t = t[v][k];
                        }
                    }
                    else {
                        let k = arrayRef[sRef];
                        if (typeof k === 'undefined') {
                            let a = t[v];
                            k = a.length;
                            arrayRef[sRef] = k;
                            a.push(new Object());
                            t = a[k];
                        }
                        else
                            t = t[v][k];
                    }
                }
                else if (typeof t[s] === 'undefined') {
                    t[s] = new Object();
                    t = t[s];
                }
                else
                    t = t[s];
            }
            if (typeof dataType === 'undefined') dataType = 'string';
            t[arr[arr.length - 1]] = this.parseValue(val, dataType);
        }
    }
    parseValue(val, dataType) {
        switch (dataType) {
            case 'int':
                return Math.floor(this.parseNumber(val));
            case 'uint':
                return Math.abs(this.parseNumber(val));
            case 'float':
            case 'real':
            case 'double':
            case 'decimal':
            case 'number':
                return this.parseNumber(val);
            default:
                return val;
        }
    }
    // Long wait covering the screen. msgKey: what is in progress, under the spinner; it can change
    // later (ui.setWaitMessage). opts.steps: [[key, 'done' | 'cur' | 'todo'], ...] for an operation
    // that cuts the interface off; opts.note: an instruction under the steps.
    waitMessage(el, msgKey, opts = {}) {
        let div = document.createElement('div');
        const steps = (opts.steps || []).map(([k, st]) => `<li class="is-${st}">${tr(k)}</li>`).join('');
        div.innerHTML = `
        <div class="wait-overlay-inner">
        <svg class="wait-spinner" viewBox="25 25 50 50"><circle class="wait-spinner-track" cx="50" cy="50" r="20" fill="none" stroke-width="3"/><circle class="wait-spinner-arc" cx="50" cy="50" r="20" fill="none" stroke-width="3" stroke-miterlimit="10"/></svg>
        <div class="wait-overlay-text"></div>
        ${steps ? `<ul class="wait-overlay-steps">${steps}</ul>` : ''}
        ${opts.note ? `<p class="wait-overlay-note">${tr(opts.note)}</p>` : ''}
        </div>`;
        div.classList.add('wait-overlay');
        if (typeof el === 'undefined') el = get('divContainer');
        el.appendChild(div);
        // Force a reflow before adding .overlay-entered, or the entry transition may not run
        // (a single requestAnimationFrame is not reliable). Same as shOverlay() in 20-shell.js.
        void div.offsetWidth;
        div.classList.add('overlay-entered');
        this.setWaitMessage(div, msgKey);
        return div;
    }
    advanceWaitSteps(overlay) {
        const cur = overlay && overlay.querySelector('.wait-overlay-steps .is-cur');
        if (!cur) return;
        cur.className = 'is-done';
        if (cur.nextElementSibling) cur.nextElementSibling.className = 'is-cur';
    }
    // Without a key the label is hidden: the spinner alone suits waits too short or too generic
    // for a text.
    setWaitMessage(overlay, msgKey) {
        if (!overlay) return;
        const txt = overlay.querySelector('.wait-overlay-text');
        if (!txt) return;
        txt.textContent = msgKey ? tr(msgKey) : '';
        txt.style.display = msgKey ? '' : 'none';
        // No text: a small pill; with text: a real window (bottom sheet on mobile).
        overlay.classList.toggle('has-text', !!msgKey);
    }
    // Short wait inside the button that started it: it keeps its width, colour and label. aria-disabled
    // rather than disabled, which base.css greys out with !important; clicks, keyboard included, are
    // stopped in 10-core-utils.js.
    busy(btn) {
        if (!btn || btn.classList.contains('is-busy')) return () => {};
        btn.style.minWidth = btn.offsetWidth + 'px';
        btn.classList.add('is-busy');
        btn.setAttribute('aria-busy', 'true');
        btn.setAttribute('aria-disabled', 'true');
        return () => {
            btn.classList.remove('is-busy');
            btn.removeAttribute('aria-busy');
            btn.removeAttribute('aria-disabled');
            btn.style.minWidth = '';
        };
    }
    // Request error text in the interface language, as HTML: user input (owner, for instance) is
    // escaped here. Used by the banner and by onConfirm dialogs.
    errorText(err) {
        if (err && (err.noResponse || err instanceof TypeError)) return '';
        let msg = '';
        if (typeof err === 'string' && err.startsWith('{')) {
            // A truncated body is not JSON: show the raw text rather than throw.
            let e = null;
            try { e = JSON.parse(err); } catch (ex) { e = null; }
            msg = (e && typeof e.desc === 'string') ? e.desc : err;
        }
        else if (typeof err === 'string') msg = err;
        else if (typeof err === 'number') {
            switch (err) {
                case 404:
                    msg = `404: Service not found`;
                    break;
                default:
                    msg = `${err}: Service Error`;
                    break;
            }
        }
        else if (typeof err !== 'undefined') {
            if (typeof err.desc === 'string') {
                msg = typeof err.desc !== 'undefined' ? err.desc : err.message;
                if (typeof err.code === 'number') {
                    const e = errors.find(x => x.code === err.code);
                    if (e) msg = e.desc;
                }
            }
        }
        // Firmware errors carry a stable string code and fields (pin, line, line2, owner/ownerKey):
        // translated through ERR_<code>, falling back to the firmware's English desc when the key is
        // missing. A numeric err.code is the internal error table handled above, not this.
        if (err && typeof err === 'object' && typeof err.code === 'string') {
            const proprio = typeof err.owner === 'string' ? err.owner
                          : (err.ownerKey ? tr(err.ownerKey) : '');
            const modele = trOr('ERR_' + err.code, null);
            // msg goes into innerHTML and owner is user input: escape it, in the English fallback too.
            // Global regex: a translation may repeat a token.
            const champs = {
                pin: escHtml(String(err.pin ?? '')),
                line: escHtml(String(err.line ?? '')),
                line2: escHtml(String(err.line2 ?? '')),
                owner: escHtml(proprio)
            };
            msg = modele
                ? modele.replace(/\{(pin|line2|line|owner)\}/g, (m, k) => champs[k])
                : escHtml(msg);
        }

        // Generic English HTTP status text (Unauthorized, Not Found...): the translated title already says it.
        if (err && typeof err === 'object' && err.code === undefined && msg === httpStatusText[err.htmlError]) msg = '';
        return msg;
    }
    _errorKind(err) {
        const o = err && typeof err === 'object' ? err : {};
        if (o.noResponse || err instanceof TypeError) return 'none';
        if (o.code === 'RESP_MALFORMED' || o.code === 'RESP_TRUNCATED') return 'unreadable';
        if (o.code !== undefined || (o.htmlError >= 400 && o.htmlError < 500)) return 'refused';
        return 'failed';
    }
    errorTitle(err) {
        return { none: tr('ERR_BANNER_NO_RESPONSE'), unreadable: tr('ERR_BANNER_UNREADABLE'),
                 refused: tr('ERR_BANNER_REFUSED'), failed: tr('ERR_BANNER_FAILED') }[this._errorKind(err)];
    }
    serviceError(el, err) {
        if (arguments.length === 1) err = el;
        logger.error('Service error:', err);
        const o = err && typeof err === 'object' ? err : {};
        const kind = this._errorKind(err);
        return this.banner({
            id: 'service',
            // Unreadable or refused: the device answers, so a warning rather than a failure.
            level: kind === 'unreadable' || kind === 'refused' ? 'warn' : 'danger',
            title: this.errorTitle(err),
            text: this.errorText(err),
            details: [o.service, kind === 'none' ? '' : o.htmlError].filter(Boolean).join(' · ')
        });
    }
    // Top banner, above windows: request errors and lost connection. A banner with an id replaces the
    // previous one with that id; first puts it on top. title, details: text; text: HTML.
    banner(o) {
        let stack = get('divBannerStack');
        if (!stack) {
            stack = document.createElement('div');
            stack.id = 'divBannerStack';
            stack.className = 'banner-stack';
            document.body.appendChild(stack);
        }
        const lvl = o.level || 'danger';
        const el = (o.id && stack.querySelector(`[data-banner-id="${o.id}"]`)) || document.createElement('div');
        el.className = `banner banner-${lvl}`;
        el.setAttribute('role', 'alert');
        if (o.id) el.dataset.bannerId = o.id;
        el.innerHTML = `<span class="banner-icon"><svg><use href="#${o.icon || { info: 'svg-info', warn: 'svg-warning', danger: 'svg-error' }[lvl]}"></use></svg></span>
        <div class="banner-texts"><p class="banner-line"><b class="banner-title"></b>${o.text ? ` <span class="banner-text">${o.text}</span>` : ''}</p>
        ${o.details ? `<details class="banner-details"><summary>${tr('ERR_TECH_DETAILS')}</summary><code></code></details>` : ''}</div>
        <span class="banner-actions"></span>`;
        el.querySelector('.banner-title').textContent = o.title || '';
        if (o.details) el.querySelector('.banner-details code').textContent = o.details;
        const acts = el.querySelector('.banner-actions');
        (o.actions || []).forEach(act => {
            const btn = document.createElement('button');
            btn.type = 'button';
            btn.className = 'banner-btn';
            btn.textContent = act.label;
            btn.onclick = act.onClick;
            acts.appendChild(btn);
        });
        if (o.closable !== false) {
            const x = document.createElement('button');
            x.type = 'button';
            x.className = 'banner-close';
            x.setAttribute('aria-label', tr('BT_CLOSE'));
            x.innerHTML = '<svg><use href="#svg-close"></use></svg>';
            x.onclick = () => el.remove();
            acts.appendChild(x);
        }
        if (!el.parentNode) o.first ? stack.prepend(el) : stack.appendChild(el);
        return el;
    }
    closeBanner(id) {
        document.querySelector(`#divBannerStack [data-banner-id="${id}"]`)?.remove();
    }
    // Single message window: confirmation, error, information. The Promise resolves to
    // { button, checked } on click, then the window fades out; close button, Escape or
    // clearErrors() give 'cancel'. title and labels: text. desc, cons, html: HTML, the caller
    // escapes user input.
    dialog(o) {
        const lvl = o.level || 'info';
        const id = `msgTitle${this._msgN = (this._msgN || 0) + 1}`;
        const icon = o.icon || { info: 'svg-info', warn: 'svg-warning', danger: 'svg-warning', ok: 'svg-check' }[lvl];
        const body = [
            o.cons && o.cons.length ? `<ul class="msg-cons">${o.cons.map(c => `<li>${c}</li>`).join('')}</ul>` : '',
            o.html || '',
            o.check ? `<label class="msg-check"><input type="checkbox"><span></span></label>` : ''
        ].join('');
        const div = document.createElement('div');
        div.className = 'modal-overlay';
        div.innerHTML = `
        <div class="message-content msg-window msg-alert msg-${lvl}" role="alertdialog" aria-modal="true" aria-labelledby="${id}">
        <div class="msg-head">
        <span class="msg-icon"><svg><use href="#${icon}"></use></svg></span>
        <div class="msg-texts"><h2 class="msg-title" id="${id}"></h2>${o.desc ? `<div class="msg-desc">${o.desc}</div>` : ''}</div>
        </div>
        ${body ? `<div class="msg-body">${body}</div>` : ''}
        <p class="msg-error" role="alert" hidden></p>
        <div class="msg-foot"></div>
        </div>`;
        const win = div.firstElementChild, foot = win.querySelector('.msg-foot');
        win.querySelector('.msg-title').textContent = o.title || '';
        const check = win.querySelector('.msg-check input');
        if (check) check.nextElementSibling.textContent = o.check.label;
        (o.buttons || [{ id: 'cancel', label: tr('BT_CLOSE'), kind: 'primary' }]).forEach(b => {
            const btn = document.createElement('button');
            btn.type = 'button';
            btn.className = 'gen-btn' + (b.kind ? ` gen-btn-${b.kind}` : '');
            btn.dataset.id = b.id;
            btn.innerHTML = `<span class="msg-btn-long"></span>${b.short ? '<span class="msg-btn-short"></span>' : ''}`;
            btn.firstChild.textContent = b.label;
            if (b.short) btn.lastChild.textContent = b.short;
            foot.appendChild(btn);
        });
        // Only 'cancel' stays enabled until the box is checked.
        const gate = () => foot.querySelectorAll('button:not([data-id="cancel"])').forEach(b => { b.disabled = !check.checked; });
        if (check && o.check.required) { check.onchange = gate; gate(); }

        return new Promise(resolve => {
            let done = false;
            const finish = (button) => {
                if (done) return;
                done = true;
                document.removeEventListener('keydown', onKey);
                resolve({ button, checked: !!(check && check.checked) });
            };
            const onKey = (e) => {
                if (e.key !== 'Escape' || win.classList.contains('is-busy')) return;
                if (div !== [...document.querySelectorAll('.modal-overlay:not(.overlay-exit)')].pop()) return;
                e.stopPropagation();
                finish('cancel');
                closeOverlay(div);
            };
            document.addEventListener('keydown', onKey);
            div._onClosed = () => finish('cancel');
            foot.onclick = async (e) => {
                const btn = e.target.closest('button');
                if (!btn || btn.disabled || btn.classList.contains('is-busy')) return;
                // Async onConfirm: the window stays open with a busy button and shows a refusal
                // in place instead of opening a second window.
                if (btn.dataset.id !== 'cancel' && typeof o.onConfirm === 'function') {
                    const others = [...foot.querySelectorAll('button')].filter(b => b !== btn);
                    const err = win.querySelector('.msg-error');
                    others.forEach(b => { b.disabled = true; });
                    win.classList.add('is-busy');
                    const release = this.busy(btn);
                    err.hidden = true;
                    try { await o.onConfirm(btn.dataset.id); }
                    catch (x) {
                        others.forEach(b => { b.disabled = false; });
                        if (check && o.check.required) gate();
                        win.classList.remove('is-busy');
                        release();
                        err.innerHTML = this.errorText(x) || this.errorTitle(x);
                        err.hidden = false;
                        return;
                    }
                }
                finish(btn.dataset.id);
                closeOverlay(div);
            };
            shOverlay(div);
            // A destructive action must not fire on a reflex Enter.
            const focus = lvl === 'danger' ? foot.querySelector('[data-id="cancel"]') : foot.lastElementChild;
            if (focus) focus.focus();
        });
    }
    async confirm(o) {
        const r = await this.dialog(Object.assign({ level: 'warn' }, o, {
            buttons: [
                { id: 'cancel', label: o.cancel || tr('BT_CANCEL') },
                { id: 'ok', label: o.confirm, kind: o.level === 'danger' ? 'danger' : 'primary' }
            ]
        }));
        return r.button === 'ok';
    }
    alert(o) {
        return this.dialog(Object.assign({ level: 'info' }, o, {
            buttons: [{ id: 'cancel', label: o.close || tr('BT_CLOSE'), kind: 'primary' }]
        }));
    }

    // Input error under a .gen-field: shows its tab, focuses the field, and clears on the next
    // change. Outside .gen-field, falls back to a window. html: the caller escapes user input.
    fieldError(field, html) {
        const el = typeof field === 'string' ? get(field) : field;
        const wrap = el && el.closest('.gen-field');
        if (!wrap) return this.errorMessage(html);
        this.clearFieldError(el);
        const panel = el.closest('[role="tabpanel"][data-tab]');
        if (panel && panel.hidden) {
            const sel = `.gen-tab[data-tab="${panel.dataset.tab}"]`;
            let n = panel.parentElement;
            while (n && !n.querySelector(sel)) n = n.parentElement;
            n?.querySelector(sel)?.click();
        }
        (wrap.querySelector('.gen-input-box') || el).classList.add('is-invalid');
        const msg = document.createElement('p');
        msg.className = 'gen-field-error';
        msg.id = `${el.id || 'fld'}Error`;
        msg.innerHTML = html;
        wrap.appendChild(msg);
        el.setAttribute('aria-invalid', 'true');
        el.setAttribute('aria-describedby', msg.id);
        el.focus({ preventScroll: true });
        el.scrollIntoView({ block: 'center', behavior: 'smooth' });
        // Whole tile: a value is often judged against its neighbours, and fixing any of them is enough.
        const scope = el.closest('.gen-tile') || wrap, clear = () => this.clearFieldError(el);
        scope.addEventListener('input', clear, { once: true });
        scope.addEventListener('change', clear, { once: true });
        return msg;
    }
    clearFieldError(field) {
        const el = typeof field === 'string' ? get(field) : field;
        const wrap = el && el.closest('.gen-field');
        if (!wrap) return;
        wrap.querySelector('.gen-input-box.is-invalid')?.classList.remove('is-invalid');
        wrap.querySelector('.gen-field-error')?.remove();
        const input = wrap.querySelector('[aria-invalid]');
        input?.removeAttribute('aria-invalid');
        input?.removeAttribute('aria-describedby');
    }
    errorMessage(el, title, subMsg, extraMsg) {
        const args = (el instanceof HTMLElement ? [title, subMsg, extraMsg] : [el, title, subMsg, extraMsg])
            .filter(a => a !== undefined && a !== null && a !== '');
        const head = args.length > 1 ? args[0] : tr('ERROR');
        const lines = args.length > 1 ? args.slice(1) : args;
        this.clearErrors();
        return this.alert({ level: 'danger', title: head, desc: lines.map(m => `<p>${m}</p>`).join('') });
    }
    infoMessage(el, title, msg, onOk) {
        if (typeof el === 'string') {
            onOk = msg;
            msg = title;
            title = el;
        }
        this.clearErrors();
        return this.alert({ level: 'info', title: tr(title), desc: msg != null ? `<p>${tr(msg)}</p>` : '' })
            .then(() => { if (typeof onOk === 'function') onOk(); });
    }


    // Closes only alert windows (.msg-alert, from ui.dialog()): closing every div.modal-overlay
    // would also close a form open behind a validation error and lose its input.
    clearErrors() {
        document.querySelectorAll('div.modal-overlay:not(.overlay-exit)').forEach((el) => {
            if (el.querySelector('.msg-alert')) closeOverlay(el);
        });
    }
    // Short message at the bottom: one stack (language suggestions included), above the save bar
    // or the footer when on screen. title: text, detail: HTML. A toast with an id shows only once;
    // duration 0 = until close().
    toast(o) {
        if (typeof o === 'string') o = { title: o };
        let stack = get('divToastStack');
        if (!stack) {
            stack = document.createElement('div');
            stack.id = 'divToastStack';
            stack.className = 'toast-stack';
            stack.setAttribute('aria-live', 'polite');
            document.body.appendChild(stack);
        }
        this.placeToasts();
        if (o.id && this.findToast(o.id)) return this.findToast(o.id);

        const el = document.createElement('div');
        let timer = 0;
        const t = {
            el,
            close: () => {
                clearTimeout(timer);
                el.classList.add('is-leaving');
                setTimeout(() => el.remove(), 300);
            },
            update: (p) => {
                Object.assign(o, p);
                const lvl = o.level || 'ok';
                el.className = `toast toast-${lvl}${o.busy ? ' is-busy' : ''}${el.classList.contains('is-shown') ? ' is-shown' : ''}`;
                const icon = o.icon || { ok: 'svg-check', info: 'svg-info', warn: 'svg-warning', danger: 'svg-error' }[lvl];
                el.innerHTML = `<span class="toast-icon"><svg><use href="#${icon}"></use></svg></span>
                <span class="toast-texts"><b class="toast-title"></b>${o.detail ? `<span class="toast-detail">${o.detail}</span>` : ''}</span>
                <span class="toast-actions"></span>`;
                el.querySelector('.toast-title').textContent = o.title || '';
                (o.actions || []).forEach(act => {
                    const btn = document.createElement('button');
                    btn.type = 'button';
                    btn.className = 'toast-btn';
                    btn.textContent = act.label;
                    btn.onclick = () => act.onClick(t);
                    el.querySelector('.toast-actions').appendChild(btn);
                });
                clearTimeout(timer);
                const ms = o.duration ?? (o.actions && o.actions.length ? 6000 : 3500);
                if (ms > 0) timer = setTimeout(t.close, ms);
            }
        };
        el._toast = t;
        if (o.id) el.dataset.toastId = o.id;
        t.update({});
        stack.appendChild(el);
        void el.offsetWidth;
        el.classList.add('is-shown');
        return t;
    }
    // Called by the save bar when it slides in or out so the stack follows it.
    placeToasts() {
        const stack = get('divToastStack');
        if (!stack) return;
        const covered = [...document.querySelectorAll('.save-bar, .button-container-footerHtml')]
            .map(b => b.getBoundingClientRect()).filter(r => r.height > 0 && r.top < innerHeight)
            .map(r => innerHeight - r.top);
        stack.style.setProperty('--toast-offset', Math.max(0, ...covered) + 'px');
    }
    findToast(id) {
        const el = document.querySelector(`#divToastStack [data-toast-id="${id}"]:not(.is-leaving)`);
        return el ? el._toast : null;
    }
    setFocus(target, activate = true, color = null) {
        let el = (typeof target === 'string') ? document.getElementById(target) : target;
        if (!el) return;
        if (activate) {
            if (color) el.style.setProperty('--pulse-color', color);
            el.classList.add('ui-pulse');
        } else {
            el.classList.remove('ui-pulse');
            el.style.removeProperty('--pulse-color');
        }
    }
    pinKeyPressed(evt) {
        let el = evt.target || evt.srcElement;
        let parent = el.parentElement;
        let digits = Array.from(parent.querySelectorAll('.pin-digit'));
        let index = digits.indexOf(el);
        switch (evt.key) {
            case 'Backspace':
                if (el.value === '' && index > 0) digits[index - 1].focus();
                return;
            case 'ArrowLeft':
                if (index > 0) digits[index - 1].focus();
                return;
            case 'ArrowRight':
                if (index < digits.length - 1) digits[index + 1].focus();
                return;
            case 'Enter':
                if (typeof security !== 'undefined') security.login();
                return;
        }
        setTimeout(() => {
            if (el.value.length > 1) el.value = el.value.slice(-1);
            // Digits only: a letter would count toward the 4 digits, trigger a refused login and
            // raise the exponential backoff of handleLogin (WebAuth.cpp).
            if (!/^[0-9]$/.test(el.value)) el.value = "";
            if (el.value !== "" && index < digits.length - 1) {
                digits[index + 1].focus();
            }
            const pin = digits.map(d => d.value).join('');
            if (pin.length === 4) security.login();
        }, 20);
    }
    pinDigitFocus(evt) {
        evt.srcElement.select();
    }
    isConfigOpen() { return window.getComputedStyle(get('divConfigPnl')).display !== 'none'; }

    showRadioConfig() { activateGrpid('divTransceiverSettings'); }
    showNetworkConfig() { activateGrpid('divNetworkSettings'); }
    showShadeConfig() {
        activateGrpid('divSomfyMotors');
        if (typeof shadeSetup !== 'undefined') shadeSetup.open();
    }
}
var ui = new UIBinder();
// The setup wizard opens by itself only in AP mode and until it is finished or skipped
// (window.__onboardingDone). onboarding.relaunch() opens it directly, without this check.
function showAuthenticatedShellOrWizard() {
    if (isApMode && !window.__onboardingDone) {
        get('divAuthenticated').style.display = 'none';
        setOnboardingLock(true);
        onboarding.open();
    } else {
        const wiz = get('divOnboardingWizard');
        if (wiz) wiz.style.display = 'none';
        setOnboardingLock(false);
        get('divAuthenticated').style.display = '';
    }
}
// Locks navigation while the wizard fills the screen; used by both the automatic and the manual
// (onboarding.relaunch()) opening. body.onboarding-active blurs the sidebar (main.css), but
// pointer-events only stop the mouse: inert also takes #btnReboot out of the tab order, which
// activateGrpid()'s guard does not cover since it filters navigation, not actions.
function setOnboardingLock(active) {
    document.body.classList.toggle('onboarding-active', active);
    const sidebar = document.querySelector('.sidebar');
    if (sidebar) sidebar.inert = active;
}
