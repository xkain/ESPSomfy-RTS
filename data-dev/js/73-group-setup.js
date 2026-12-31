// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
class GroupSetup {
    t(key, vars) { let s = tr(key); Object.keys(vars || {}).forEach(k => { s = s.split(`{${k}}`).join(vars[k]); }); return s; }
    hasLed() { return typeof window.__ledPin === 'number' && window.__ledPin >= 0; }
    wired(sh) { return !!sh && sh.proto >= 8; }
    isFree(g) { return !!g && g.groupType === 1; }
    typeIcon(g) { return this.isFree(g) ? 'svg-linkOff' : 'svg-link'; }
    typeName(g) { return tr(this.isFree(g) ? 'GROUP_FREE' : 'GROUP_PAIRED'); }
    isPaired(g, id) { return !this.isFree(g) || (((g.pairedShades || 0) >>> (id - 1)) & 1) === 1; }
    // Members whose motor has to forget the group before leaving it. Not those that know its address
    // from a physical remote: forgetting it would unpair that remote.
    pairedIds(g) { return (g.linkedShades || []).map(x => x.shadeId).filter(id => this.isPaired(g, id) && !this.sharedRemote(g, id)); }
    // The linked remote of this device whose address the group uses, if any.
    sharedRemote(g, id) {
        const sh = (somfy.shades || []).find(x => x.shadeId === id), addr = Number(g.remoteAddress);
        return addr ? ((sh && sh.linkedRemotes) || []).find(r => Number(r.remoteAddress) === addr) : undefined;
    }
    // The physical remote whose address the group uses, if any.
    groupRemote(g) { return (g.linkedShades || []).map(x => this.sharedRemote(g, x.shadeId)).find(Boolean); }
    // Pairing a device with such a group also pairs it with the remote: said before anything is sent.
    remoteWarn(g, name) {
        const r = this.groupRemote(g);
        return r ? `<p class="wiz-warn">${this.t('GSETUP_L_REMOTE_WARN', { DEVICE: escHtml(name), NAME: escHtml(this.remoteLabel(r)) })}</p>` : '';
    }
    remoteLabel(r) { return r.name || `ID ${r.address || r.remoteAddress}`; }
    // Remotes that already control every ticked radio device, and at least two in all. `ids`: all the
    // devices linked to them, since a frame with their address moves them all.
    commonRemotes() {
        const shades = somfy.shades || [], picked = this.c.members.filter(id => !this.wired(shades.find(x => x.shadeId === id)));
        const map = new Map();
        shades.forEach(sh => (sh.linkedRemotes || []).forEach(r => {
            const address = Number(r.remoteAddress), e = map.get(address) || { address, name: '', ids: [], ok: true };
            e.name = e.name || r.name || '';
            e.ids.push(sh.shadeId);
            if (!this.canJoin(sh) || this.wired(sh)) e.ok = false;
            map.set(address, e);
        }));
        return [...map.values()].filter(e => e.address && e.ok && e.ids.length > 1 && picked.length && picked.every(id => e.ids.includes(id))
            && !somfy.remoteAddressOwner(e.address, 255, NaN));
    }
    canJoin(sh) { return !!sh && (sh.paired || this.wired(sh)); }
    icoOf(shade) { return (somfy.shadeTypes.find(x => x.type === shade.shadeType) || {}).indic || 'svg-indicShutter'; }
    $(sel) { return this.div ? this.div.querySelector(sel) : null; }

    close() { if (this.div) requestCloseOverlay(this.div); }
    onClose() {
        const s = this.s, cb = s && s.changed ? s.onDone : null;
        if (s && s.changed) somfy.updateGroupList();
        this.c = this.s = this.div = this.w = null;
        if (typeof cb === 'function') cb();
    }

    // ---------- Creation wizard in the wiz- shell (overlays.css) ----------
    // Name and room → devices → type (4) → linking one by one → options; a free group stops at its type.
    // The group is created when leaving the type, or the devices when all are wired: linking needs its address. The linking steps reuse openMemory / holdStart /
    // confirmLink from the single-task mode (group sheet).
    open(opts = {}) {
        if (somfy.groups?.length >= (somfy.maxGroups ? somfy.maxGroups - 2 : 14)) return ui.errorMessage(get('divSomfySettings'), tr('ERR_GROUP_LIMIT_REACHED'));
        getJSONSync('/getNextGroup', (err, next) => {
            if (err) return ui.serviceError(err);
            this.s = null;
            this.c = { name: '', roomId: opts.roomId || 0, members: [], free: false, remote: null, addr: next.remoteAddress, bits: next.bitLength || 56, proto: next.proto || 0 };
            this.w = { step: 0 };
            this.mountWiz();
            this.renderWiz();
        });
    }
    mountWiz(titleKey = 'GSETUP_TITLE') {
        get('divGroupSetup')?.remove();
        const div = document.createElement('div');
        div.id = 'divGroupSetup';
        div.className = 'modal-overlay genmod-overlay wiz-overlay';
        div.innerHTML = `<div class="message-content wiz-window">${wizCloseHtml()}
            <aside class="wiz-side hero-skin" data-obj="groupe">
            <div class="wiz-side-head"></div>
            <div class="wiz-sum"><span class="wiz-sum-icon"><svg><use href="#svg-group"></use></svg></span><span class="wiz-sum-text"><h2 class="wiz-title">${tr(titleKey)}</h2><b></b><span></span><small class="wiz-now"></small></span></div>
            <ol class="wiz-steps"></ol><div class="wiz-pbar" aria-hidden="true"></div>
            </aside>
            <section class="wiz-main"></section>
            <footer class="wiz-foot"></footer></div>`;
        this.div = div;
        div._onClosed = () => { if (this.div === div) this.onClose(); };
        div.onclick = (e) => { if (e.target.closest('[data-wiz-close]')) this.close(); };
        shOverlay(div);
    }
    // keepMain: called while the name is being typed, only the column and the footer are redrawn.
    renderWiz(keepMain) {
        if (this.w.mode) return this.renderLink();
        const c = this.c, s = this.s, step = this.w.step, name = c.name.trim(), shadeOf = (id) => (somfy.shades || []).find(x => x.shadeId === id);
        const links = s ? s.tasks : [];
        const linked = links.filter(T => T.state === 'done').length;
        const n = c.members.length;
        const steps = [
            ['NAME_AND_ROOM', name || tr('GSETUP_W_TO_CHOOSE')],
            ['GSETUP_W_STEP_DEVICES', tr('GSETUP_W_CHOSEN').replace('{N}', n)],
            ['GSETUP_W_STEP_LINK', tr('GSETUP_W_LINKED').replace('{N}', linked).replace('{T}', n)],
            ['GSETUP_W_STEP_OPTS', tr('GSETUP_W_OPTS_DESC')],
            ['DEVICE_TYPE', c.remote ? this.remoteLabel(c.remote) : this.typeName({ groupType: c.free ? 1 : 0 })],
            ['GSETUP_W_STEP_SYNC', tr(s && s.sync && s.sync.ok ? 'GSETUP_SYNC_S_OK' : 'SETUP_S_TODO')]
        ];
        const order = this.wizOrder(), at = order.indexOf(step);
        const bar = wizStepsHtml(order.map((k, i) => ({ title: tr(steps[k][0]), desc: steps[k][1], state: i === at ? 'on' : i < at ? 'done' : '' })));
        this.$('.wiz-steps').innerHTML = bar.steps;
        this.$('.wiz-pbar').innerHTML = bar.bar;
        this.$('.wiz-now').textContent = bar.now;
        // Guided / expert: on linking only, ⋮ menu in the column corner (left of the close button).
        const expert = pairMode.expert();
        this.$('.wiz-side-head .pair-mode-menu')?.remove();
        this.$('.pair-mode-badge')?.remove();
        if (step === 2 && s.tasks[s.cur]) {
            this.$('.wiz-side-head').insertAdjacentHTML('beforeend', pairMode.menu('groupSetup.setPairMode'));
            if (expert) this.$('.wiz-pbar').insertAdjacentHTML('afterend', pairMode.badge());
        }
        this.$('.wiz-sum-text b').textContent = name || tr('GSETUP_W_NEW');
        this.$('.wiz-sum-text span').textContent = tr('GSETUP_W_COUNT').replace('{N}', n);
        // The step number is in the column: the kicker only carries what the column does not say.
        const head = (title, extra = '') => `<div class="wiz-head">${extra ? `<div class="wiz-kick">${extra}</div>` : ''}<h2 class="wiz-h">${title}</h2></div>`;
        const main = keepMain ? document.createElement('section') : this.$('.wiz-main');
        let ok = true, hint = '';
        if (step === 0) {
            const rooms = _rooms.map(r => `<option value="${r.roomId}"${r.roomId === c.roomId ? ' selected' : ''}>${escHtml(r.name)}</option>`).join('');
            main.innerHTML = `${head(tr('GSETUP_W_NAME_H'))}
            <div class="wiz-grid">
            <div class="gen-tile"><div class="gen-field"><label class="gen-field-label" for="gsetupName">${tr('NAME')}</label>
              <div class="gen-input-box"><input id="gsetupName" class="gen-input" maxlength="20" placeholder="${escAttr(tr('ENTER_NAME'))}" value="${escAttr(c.name)}" oninput="groupSetup.c.name = this.value; groupSetup.renderWiz(true)"></div></div></div>
            <div class="gen-tile"><div class="gen-field"><label class="gen-field-label" for="gsetupRoom">${tr('ROOM')}</label>
              <div class="gen-input-box"><select id="gsetupRoom" class="gen-input" onchange="groupSetup.c.roomId = parseInt(this.value, 10)">${rooms}</select></div></div>
              <button type="button" class="gen-btn wiz-add-room" onclick="somfy.openAddRoomInline('gsetup')"><svg><use href="#svg-add"></use></svg><span>${tr('BT_ADD_ROOM')}</span></button>
              <p class="gen-tile-desc">${tr('GSETUP_ADV_NOTE')}</p></div>
            </div>
            <details class="wiz-adv"><summary>${tr('SETUP_ADVANCED')}<span>${somfy.frameProtoLabel(c.proto)} · ${c.bits} bits · ID ${c.addr}</span></summary>
              <div class="wiz-grid">
              <div class="gen-field"><label class="gen-field-label" for="gsetupBits">${tr('BIT')}</label><div class="gen-input-box"><select id="gsetupBits" class="gen-input" onchange="groupSetup.c.bits = parseInt(this.value, 10)">${[56, 80].map(v => `<option value="${v}"${c.bits === v ? ' selected' : ''}>${v}</option>`).join('')}</select></div></div>
              <div class="gen-field"><label class="gen-field-label" for="gsetupAddr">${tr('GROUP_ID')}</label><div class="gen-input-box"><input id="gsetupAddr" class="gen-input" type="number" min="1" max="16777215" value="${c.addr}" oninput="groupSetup.c.addr = parseInt(this.value, 10)"></div></div>
              </div></details>`;
            ok = name.length > 0 && c.name.length <= 20;
            if (!ok) hint = tr('GSETUP_W_HINT_NAME');
        } else if (step === 1) {
            const shades = somfy.shades || [];
            main.innerHTML = `${head(tr('GSETUP_MEMBERS_Q'))}<p class="wiz-lead">${tr(shades.length ? 'GSETUP_MEMBERS_DESC' : 'GSETUP_NO_DEVICE')}</p>
            <div class="wiz-grid">${shades.map(sh => {
                const on = c.members.includes(sh.shadeId), off = !this.canJoin(sh);
                return `<button type="button" class="wiz-check${on ? ' on' : ''}" ${off ? 'disabled' : ''} aria-pressed="${on}" onclick="groupSetup.toggle(${sh.shadeId})">
                <span class="wiz-check-icon"><svg><use href="#${this.icoOf(sh)}"></use></svg></span>
                <span class="wiz-check-text"><b>${escHtml(sh.name)}</b><small>${escHtml(this.memberSub(sh, on, off))}</small></span>
                <span class="wiz-check-box"><svg><use href="#svg-check"></use></svg></span></button>`;
            }).join('')}</div>${this.memberNotes(c.members)}`;
            ok = n > 0;
            if (!ok) hint = tr('GSETUP_W_HINT_DEVICES');
        } else if (step === 4) {
            const radio = c.members.filter(id => !this.wired(shadeOf(id))).length;
            const secs = Math.max(1, Math.round((radio - 1) * ((somfy._radioApplied?.txGap ?? 100) + 370) / 1000));
            const card = (free, desc, tag = '') => `<button type="button" class="wiz-check wiz-type${!c.remote && c.free === free ? ' on' : ''}" aria-pressed="${!c.remote && c.free === free}" onclick="groupSetup.setFree(${free})">
                <span class="wiz-check-icon"><svg><use href="#${free ? 'svg-linkOff' : 'svg-link'}"></use></svg></span>
                <span class="wiz-check-text"><b>${tr(free ? 'GROUP_FREE' : 'GROUP_PAIRED')}${tag ? ` <em>${tag}</em>` : ''}</b><small>${desc}</small></span>
                <span class="wiz-check-box"><svg><use href="#svg-check"></use></svg></span></button>`;
            const rcard = (r) => `<button type="button" class="wiz-check wiz-type${c.remote?.address === r.address ? ' on' : ''}" aria-pressed="${c.remote?.address === r.address}" onclick="groupSetup.setRemote(${r.address})">
                <span class="wiz-check-icon"><svg><use href="#svg-remote"></use></svg></span>
                <span class="wiz-check-text"><b>${this.t('GSETUP_TYPE_REMOTE', { NAME: escHtml(this.remoteLabel(r)) })}</b><small>${this.t('GSETUP_TYPE_REMOTE_DESC', { N: r.ids.length })}</small></span>
                <span class="wiz-check-box"><svg><use href="#svg-check"></use></svg></span></button>`;
            main.innerHTML = `${head(tr('GSETUP_TYPE_Q'))}<div class="wiz-grid">${this.commonRemotes().map(rcard).join('')}${card(false, tr('GSETUP_TYPE_PAIRED_DESC'), tr('WELCOME_RECOMMENDED'))}${card(true, tr('GSETUP_TYPE_FREE_DESC') + (radio > 1 ? ' ' + tr('GSETUP_TYPE_FREE_DELAY').replace('{N}', secs) : ''))}</div>`;
        } else if (step === 5) {
            const rn = escHtml(this.remoteLabel(c.remote));
            main.innerHTML = `${head(this.t('GSETUP_SYNC_H', { NAME: rn }))}<div class="wiz-grid"><div class="gen-tile"><p class="gen-tile-desc">${tr('GSETUP_SYNC_DESC')}</p>
                ${s.sync.ok ? `<p class="wiz-ok"><svg><use href="#svg-check"></use></svg>${tr('GSETUP_SYNC_OK')}</p>` : `<div class="gen-btn-row"><button type="button" class="gen-btn wiz-busy" aria-disabled="true"><span class="wiz-spin"></span>${tr('GSETUP_SYNC_WAIT')}</button></div>`}</div></div>
                <p class="wiz-info">${this.t('GSETUP_SYNC_NOTE', { NAME: rn })}</p>
                ${s.sync.ok ? '' : `<button type="button" class="wiz-link wiz-skip-in" onclick="groupSetup.wizStep(3)">${tr('SETUP_SKIP')}</button>`}`;
            ok = s.sync.ok;
            if (!ok) hint = tr('GSETUP_SYNC_HINT');
        } else if (step === 2) {
            const T = s.tasks[s.cur];
            const progress = `<div class="gen-tile"><h3 class="gen-tile-title">${tr('GSETUP_W_PROGRESS')}</h3>${links.map((L, k) => {
                const st = L.state === 'done' ? 'done' : L.state === 'skipped' ? 'skipped' : k === s.cur ? 'cur' : '';
                return `<div class="wiz-task ${st}"><span class="wiz-task-n">${st === 'done' ? '<svg><use href="#svg-check"></use></svg>' : k + 1}</span><b>${escHtml(L.name)}</b><span>${tr({ done: 'GSETUP_S_LINKED', skipped: 'GSETUP_W_S_SKIPPED', cur: 'GSETUP_W_S_CUR' }[st] || 'SETUP_S_TODO')}</span></div>`;
            }).join('')}</div>`;
            if (T) {
                const nm = escHtml(T.name), memOk = T.sub === 'grp' || T.sub === 'grpq';
                const memBody = this.memBody(T, nm, 'GSETUP_MEM_DESC'), grpBody = this.pairBody(T, nm, false, memOk);
                // Expert: plain buttons for the current device; the last one links it and moves to the next.
                const xBody = `<div class="gen-tile"><div class="pair-mode-col">
                    <button type="button" class="gen-btn" onclick="groupSetup.xMem()">${tr('GSETUP_MEM_BTN')}</button>
                    <button type="button" class="gen-btn" onmousedown="groupSetup.holdStart(event)" ontouchstart="event.preventDefault(); groupSetup.holdStart()" onmouseup="groupSetup.holdEnd(event)" ontouchend="groupSetup.holdEnd()">${tr('PAIR_X_GRP_PROG')}</button>
                    <button type="button" class="gen-btn gen-btn-primary" onclick="groupSetup.confirmLink()">${tr('PAIR_X_JOGGED')}</button></div>
                    <p class="gen-tile-desc">${tr('PAIR_X_NOTE_LINK')}</p><p class="pair-mode-status" id="gsetupXStatus" aria-live="polite"></p></div>`;
                main.innerHTML = `${head(this.t('GSETUP_T_LINK', { name: nm }), tr('GSETUP_W_LINK_POS').replace('{I}', s.cur + 1).replace('{T}', links.length))}
                <div class="wiz-grid">${expert ? xBody : `
                <div class="gen-tile"><h3 class="gen-tile-title">${this.t('GSETUP_MEM_TITLE', { name: nm })}</h3>${memBody}</div>
                <div class="gen-tile"><h3 class="gen-tile-title">${tr('GSETUP_GRP_TITLE')}</h3>${grpBody}</div>`}
                ${progress}</div>`;
                main.innerHTML += `<button type="button" class="wiz-link wiz-skip-in" onclick="groupSetup.skip()">${tr('SETUP_SKIP')}</button>`;
            } else main.innerHTML = `${head(tr('GSETUP_W_STEP_LINK'))}<div class="wiz-grid">${progress}</div>`;
            ok = !T;
            if (!ok) hint = tr('GSETUP_W_HINT_LINK');
        } else {
            const unsynced = !!s.sync && !s.sync.ok, all = !unsynced && links.every(T => T.state === 'done'), gname = escHtml(s.group.name);
            const seg = (k, opts) => `<span class="gen-seg">${opts.map(([v, l]) => `<button type="button" class="wiz-opt${s[k] === v ? ' on' : ''}" aria-pressed="${s[k] === v}" onclick="groupSetup.opt('${k}','${v}')">${tr(l)}</button>`).join('')}</span>`;
            // Normal = 1 repeat (factory value), Reinforced = 3; the exact count stays within reach, folded,
            // for those who know what they want. When in doubt, the advice is to leave it alone.
            const reach = `<span class="gen-seg"><button type="button" class="wiz-opt${s.rep <= 1 ? ' on' : ''}" aria-pressed="${s.rep <= 1}" onclick="groupSetup.setRep(1)">${tr('SETUP_REACH_NORMAL')}</button><button type="button" class="wiz-opt${s.rep > 1 ? ' on' : ''}" aria-pressed="${s.rep > 1}" onclick="groupSetup.setRep(3)">${tr('SETUP_REACH_STRONG')}</button></span>
                <p class="gen-tile-desc">${tr('SETUP_REACH_HINT')}</p>
                <details class="wiz-adv"${s.rep === 1 || s.rep === 3 ? '' : ' open'}><summary>${tr('SETUP_REACH_CUSTOM')}</summary>
                <div class="gen-input-box"><select class="gen-input" aria-label="${escAttr(tr('FRAME_REPEATS'))}" onchange="groupSetup.setRep(parseInt(this.value, 10))">${[1, 2, 3, 4, 5, 6, 7].map(v => `<option value="${v}"${s.rep === v ? ' selected' : ''}>${tr(`OPT_${v}TIME`)}</option>`).join('')}</select></div></details>`;
            const led = this.hasLed() ? `<div class="gen-tile"><h3 class="gen-tile-title">${tr('LED_FEEDBACK')}</h3><p class="gen-tile-desc">${tr({ 'BOX-WIFI': 'GSETUP_LED_Q_BOX_WIFI', 'BOX-ETH': 'GSETUP_LED_Q_BOX_ETH' }[window.__hardwareProfile] || 'GSETUP_LED_Q')}</p>${seg('led', [['oui', 'BT_YES'], ['non', 'BT_NO']])}</div>` : '';
            main.innerHTML = `${head(this.t(all ? 'GSETUP_READY' : 'GSETUP_CREATED', { name: gname }))}
            <p class="${all ? 'wiz-ok' : 'wiz-warn'}">${all ? '<svg><use href="#svg-check"></use></svg>' : ''}${unsynced ? this.t('GSETUP_SYNC_MISSING', { NAME: escHtml(this.remoteLabel(c.remote)) }) : tr(all ? 'GSETUP_READY_DESC' : 'GSETUP_PARTIAL_DESC')}</p>
            <div class="wiz-grid">
            <div class="gen-tile"><h3 class="gen-tile-title">${tr('GSETUP_FLIP_Q')}</h3><p class="gen-tile-desc">${tr('GSETUP_FLIP_DESC')}</p>${seg('flip', [['normal', 'GSETUP_FLIP_NORMAL'], ['inv', 'GSETUP_FLIP_INV']])}</div>
            <div class="gen-tile"><h3 class="gen-tile-title">${tr('SETUP_REACH_Q')}</h3><p class="gen-tile-desc">${tr('GSETUP_REACH_DESC')}</p>${reach}</div>
            ${led}
            <div class="gen-tile"><h3 class="gen-tile-title">${tr('RC_GROUP_TITLE')}</h3><p class="gen-tile-desc">${tr('RC_GROUP_DESC')}</p><div class="rcpick-cards"></div></div></div>`;
            this.paintRc();
        }
        const created = !!s;
        if (!keepMain) wizScrollTop(this.w, main, `${step}:${s ? s.cur : ''}`);
        const btn = (cls, attrs, key) => `<button type="button" class="gen-btn${cls}" ${attrs}>${tr(key)}</button>`;
        // Back on the left; on the right, the exit just before the main action, where users look for it.
        this.$('.wiz-foot').innerHTML = `${step === 1 || step === 4 ? btn('', `onclick="groupSetup.wizStep(${step === 4 ? 1 : 0})"`, 'BT_GO_BACK') : ''}
            <span class="wiz-foot-gap"></span><span class="wiz-foot-hint">${escHtml(hint)}</span>
            ${step === 2 && s.tasks[s.cur] ? btn(' wiz-skip', 'onclick="groupSetup.skip()"', 'SETUP_SKIP') : step === 5 && !s.sync.ok ? btn(' wiz-skip', 'onclick="groupSetup.wizStep(3)"', 'SETUP_SKIP') : ''}
            ${btn(' wiz-quit', 'data-wiz-close', created ? 'SETUP_LATER' : 'BT_CANCEL')}
            ${btn(' gen-btn-primary', `onclick="groupSetup.wizNext()"${ok ? '' : ' disabled'}`, step === 3 || (this.w.conv && step === 2 && s.tasks.some(T => T.state !== 'done')) ? 'SETUP_FINISH' : step === 4 && c.free ? 'BT_CREATE' : 'BT_CONTINUE')}`;
    }
    allWired() { return this.c.members.every(id => this.wired((somfy.shades || []).find(x => x.shadeId === id))); }
    wizOrder() { return this.w.conv ? [2, 3] : this.c.members.length && this.allWired() ? [0, 1, 2, 3] : this.c.free ? [0, 1, 4] : this.c.remote ? (this.s && this.s.sync && this.s.sync.known ? [0, 1, 4, 3] : [0, 1, 4, 5, 3]) : [0, 1, 4, 2, 3]; }
    setFree(v) { this.c.free = v; this.c.remote = null; this.renderWiz(); }
    setRemote(address) { this.c.free = false; this.c.remote = this.commonRemotes().find(r => r.address === address) || null; this.renderWiz(); }
    // The firmware takes the code from the presses it hears (SomfyGroup::followRemote): wait for the
    // group's code to change.
    syncPoll() {
        const s = this.s, live = () => this.s === s && this.div && this.w && this.w.step === 5 && !s.sync.ok;
        clearTimeout(s.sync.timer);
        s.sync.timer = setTimeout(() => {
            if (!live()) return;
            getJSON(`/group?groupId=${s.group.groupId}`, (err, g) => {
                if (!live()) return;
                if (!err && g && typeof g.lastRollingCode === 'number' && g.lastRollingCode !== s.sync.from) { s.sync.ok = true; return this.renderWiz(); }
                this.syncPoll();
            });
        }, 1000);
    }
    memberNotes(ids) {
        const types = ids.map(id => (somfy.shades || []).find(x => x.shadeId === id)).filter(Boolean).map(sh => sh.shadeType);
        const awning = types.filter(t => somfy.awningShadeTypes.includes(t)).length;
        return awning && awning < types.length ? `<p class="wiz-info">${tr('GSETUP_NOTE_AWNING')}</p>` : '';
    }
    memberSub(sh, on, off) {
        if (off) return tr('GSETUP_S_UNPAIRED');
        if (on && somfy.gateShadeTypes.includes(sh.shadeType)) return tr('GSETUP_NOTE_GATE');
        return `${tr(somfy.shadeTypeKey(sh.shadeType) || 'SETUP_S_PAIRED')} · ${somfy._cfgRoomName(sh.roomId)}`;
    }
    wizStep(i) { this.w.step = i; this.renderWiz(); }
    wizNext() {
        const step = this.w.step;
        if (step === 0) return this.wizStep(1);
        if (step === 1 && !this.allWired()) return this.wizStep(4);
        if (step === 1) { this.c.free = false; this.c.remote = null; return this.create(); }
        if (step === 4) return this.create();
        if (step === 2 && this.w.conv && this.s.tasks.some(T => T.state !== 'done')) return this.closeDone();
        if (step === 2 || step === 5) return this.wizStep(3);
        this.finishWiz();
    }
    toggle(id) {
        const m = this.c.members, i = m.indexOf(id);
        if (i >= 0) m.splice(i, 1); else m.push(id);
        this.c.remote = null;
        if (m.length === 1 && i < 0) this.c.bits = (somfy.shades.find(x => x.shadeId === id) || {}).bitLength || this.c.bits;
        this.renderWiz();
    }
    create() {
        const c = this.c, addr = c.remote ? c.remote.address : c.addr;
        if (isNaN(addr) || addr < 1 || addr > 16777215) return ui.errorMessage(tr('ERR_REMOTE_ADDRESS_INVALID'));
        const owner = somfy.remoteAddressOwner(addr, 255, NaN);
        if (owner) return ui.errorMessage(tr(owner.isGroup ? 'ERR_REMOTE_ADDRESS_USED_GROUP' : 'ERR_REMOTE_ADDRESS_USED_DEVICE').replace('{name}', escHtml(owner.name)));
        const obj = { name: c.name.trim(), roomId: c.roomId, remoteAddress: addr, bitLength: c.bits, proto: c.proto, groupType: c.free ? 1 : 0 };
        // A frame with the remote's address moves all its devices: all of them are members.
        if (c.remote) c.members = [...new Set([...c.members, ...c.remote.ids])];
        if (c.free || c.remote) obj.linkedShades = c.members;
        putJSONSync('/addGroup', obj, (err, group) => {
            if (err) return ui.serviceError(err);
            if (!somfy.groups) somfy.groups = [];
            if (!somfy.groups.some(g => g.groupId === group.groupId)) somfy.groups.push(group);
            if (c.free) {
                this.s = { group, tasks: [], changed: true };
                ui.toast(tr('MSG_ADD_SUCCESS'));
                return this.closeDone();
            }
            if (c.remote) {
                // Remote heard since startup: the firmware already gave its code to the group.
                const known = group.lastRollingCode > 0;
                this.s = { group, tasks: [], cur: 0, changed: true, sync: { from: group.lastRollingCode, known, ok: known },
                    flip: group.flipCommands ? 'inv' : 'normal', rep: group.repeats ?? 1, led: group.ledFeedback ? 'oui' : 'non' };
                if (known) return this.wizStep(3);
                this.wizStep(5);
                return this.syncPoll();
            }
            const shs = c.members.map(id => somfy.shades.find(x => x.shadeId === id)).filter(Boolean);
            const wired = shs.filter(sh => this.wired(sh)), tasks = [...wired, ...shs.filter(sh => !this.wired(sh))]
                .map(sh => ({ id: 'link', shadeId: sh.shadeId, name: sh.name, sub: 'mem', state: null }));
            this.s = { group, tasks, cur: 0, changed: true,
                flip: group.flipCommands ? 'inv' : 'normal', rep: group.repeats ?? 1, led: group.ledFeedback ? 'oui' : 'non' };
            this.autoLink(0, wired.length);
        });
    }
    // The wired devices come first in the tasks: nothing to do on their side.
    autoLink(k, end) {
        const s = this.s;
        if (k >= end) return this.wizStep(2);
        putJSONSync('/linkToGroup', this.linkBody(s.tasks[k].shadeId), (e) => {
            if (e) { ui.serviceError(e); return this.wizStep(2); }
            s.tasks[k].state = 'done'; s.tasks[k].note = tr('GSETUP_S_LINKED'); s.cur = k + 1;
            this.autoLink(k + 1, end);
        });
    }
    linkBody(shadeId) { return Object.assign({ groupId: this.s.group.groupId, shadeId }, this.w.conv ? { paired: true } : {}); }

    // ---------- Pairing a free group, in place: the linking and options steps of the wizard ----------
    pairLock(g) {
        const m = (g.linkedShades || []).map(x => (somfy.shades || []).find(s => s.shadeId === x.shadeId) || x);
        if (m.some(s => somfy.noMyShadeTypes.includes(s.shadeType))) return 'GROUP_PAIR_NO_TYPE';
        return m.some(s => s.proto !== m[0].proto || s.bitLength !== m[0].bitLength) ? 'GROUP_PAIR_NO_PROTO' : '';
    }
    runPair(groupId) {
        getJSONSync(`/group?groupId=${groupId}`, (err, group) => {
            if (err) return ui.serviceError(err);
            const m = group.linkedShades || [];
            if (!m.length || this.pairLock(group)) return;
            const start = () => {
                const state = (sh) => this.isPaired(group, sh.shadeId) ? 'done' : null;
                const tasks = [...m].sort((a, b) => (state(b) ? 1 : 0) - (state(a) ? 1 : 0)).map(sh => ({ id: 'link', shadeId: sh.shadeId, name: sh.name, sub: 'mem', state: state(sh) }));
                const cur = tasks.filter(T => T.state).length;
                this.c = { name: group.name, roomId: group.roomId, members: m.map(x => x.shadeId), free: false };
                this.s = { group, tasks, cur, changed: true, onDone: () => somfy.openEditGroup(groupId),
                    flip: group.flipCommands ? 'inv' : 'normal', rep: group.repeats ?? 1, led: group.ledFeedback ? 'oui' : 'non' };
                this.w = { step: 2, conv: true };
                this.mountWiz('GROUP_PAIR_BTN');
                if (this.wired(m[0])) return this.autoLink(cur, tasks.length);
                this.renderWiz();
            };
            const p = m[0];
            if (this.wired(p) || (group.proto === p.proto && group.bitLength === p.bitLength)) return start();
            putJSONSync('/saveGroup', { groupId, proto: p.proto, bitLength: p.bitLength }, (e) => { if (e) ui.serviceError(e); else start(); });
        });
    }
    paintRc() {
        const s = this.s, box = this.$('.wiz-main .rcpick-cards');
        if (!s || !box) return;
        const m = this.c.members.map(id => (somfy.shades || []).find(x => x.shadeId === id)).filter(Boolean);
        const t = somfy.rcTarget('group', Object.assign({}, s.group, { linkedShades: m, remoteModel: s.rc || '' }));
        t.onPick = (id) => { s.rc = id; this.renderWiz(); };
        remotePicker.cards(box, t);
    }
    finishWiz() {
        const s = this.s, fields = { groupId: s.group.groupId, flipCommands: s.flip === 'inv', repeats: s.rep };
        if (this.hasLed()) fields.ledFeedback = s.led === 'oui';
        putJSONSync('/saveGroup', fields, (err) => {
            if (err) return ui.serviceError(err);
            if (s.rc) remotePacks.assign([{ type: 'group', id: s.group.groupId }], s.rc).catch(e => ui.serviceError(e && e.htmlError ? e : { desc: tr(e && e.status === 413 ? 'ERR_RC_TOO_LARGE' : 'ERR_RC_INSTALL') }));
            ui.toast(tr(this.w.conv ? 'MSG_SAVE_SUCCESS' : 'MSG_ADD_SUCCESS'));
            this.closeDone();
        });
    }

    // Neutral Yes / No: neither must look already chosen.
    memBody(T, nm, descKey) {
        if (T.sub === 'memwait') return `<p class="gen-tile-desc">${tr(descKey)}</p><div class="gen-btn-row"><button type="button" class="gen-btn gen-btn-primary wiz-busy" aria-disabled="true"><span class="wiz-spin"></span>${tr('GSETUP_MEM_SENDING')}</button></div>`;
        if (T.sub === 'mem') return `<p class="gen-tile-desc">${tr(descKey)}</p><div class="gen-btn-row"><button type="button" class="gen-btn gen-btn-primary" onclick="groupSetup.openMemory()">${tr('GSETUP_MEM_BTN')}</button></div>`;
        if (T.sub === 'memq') return `<p class="wiz-q">${this.t('GSETUP_MEM_Q', { name: nm })}</p><div class="gen-btn-row"><button type="button" class="gen-btn" onclick="groupSetup.sub('memno')">${tr('BT_NO')}</button><button type="button" class="gen-btn" onclick="groupSetup.sub('grp')">${tr('BT_YES')}</button></div>`;
        if (T.sub === 'memno') return `<p class="wiz-warn">${this.t('GSETUP_MEM_NO', { name: nm })}</p><div class="gen-btn-row"><button type="button" class="gen-btn" onclick="groupSetup.sub('mem')">${tr('BT_RETRY')}</button><button type="button" class="gen-btn" onclick="groupSetup.sub('grp')">${tr('GSETUP_MEM_OTHER')}</button></div>`;
        return `<p class="wiz-ok"><svg><use href="#svg-check"></use></svg>${tr('GSETUP_MEM_OK')}</p>`;
    }
    // Pairing: long press held; removal: a short press is enough.
    pairBody(T, nm, un, memOk) {
        if (T.state === 'done') return `<p class="wiz-ok"><svg><use href="#svg-check"></use></svg>${this.t(un ? 'GSETUP_L_UNDONE' : 'GSETUP_L_DONE', { name: nm })}</p>`;
        if (T.sub === 'grpq') return `<p class="wiz-q">${this.t('GSETUP_GRP_Q', { name: nm })}</p><div class="gen-btn-row"><button type="button" class="gen-btn" onclick="groupSetup.sub('grp')">${tr('SETUP_RETRY_NO')}</button><button type="button" class="gen-btn" onclick="groupSetup.confirmLink()">${tr(un ? 'GSETUP_UNGRP_YES' : 'GSETUP_GRP_YES')}</button></div>`;
        if (un) return `<p class="gen-tile-desc">${tr('GSETUP_UNGRP_DESC')}</p><div class="gen-btn-row"><button type="button" class="gen-btn gen-btn-primary" onclick="groupSetup.groupProgOnce()">${tr('GSETUP_UNGRP_BTN')}</button></div>`;
        return `<p class="gen-tile-desc">${tr('GSETUP_GRP_DESC')}</p><div class="gen-btn-row"><button type="button" id="btnGsetupHold" class="gen-btn gen-btn-primary"${memOk ? '' : ' disabled'} onmousedown="groupSetup.holdStart(event)" ontouchstart="event.preventDefault(); groupSetup.holdStart()" onmouseup="groupSetup.holdEnd(event)" ontouchend="groupSetup.holdEnd()">${tr('GSETUP_GRP_BTN')}</button></div>`;
    }

    // ---------- Link / unlink from the group sheet: same shell, 3 or 2 steps ----------
    startLink(mode, group, tasks) {
        this.c = null;
        this.s = { group, tasks, cur: 0, changed: false, onDone: () => somfy.openEditGroup(group.groupId) };
        this.w = { step: 0, mode, pick: null };
        this.mountWiz(mode === 'unlink' ? 'GSETUP_UNLINK_TIP' : 'BT_LINK_DEVICE');
        this.renderWiz();
    }
    // Free group: one checklist to add and remove, nothing to pair.
    openPick(group) {
        this.c = null;
        this.s = { group, tasks: [], changed: false, onDone: () => somfy.openEditGroup(group.groupId) };
        this.w = { step: 0, mode: 'free', ids: (group.linkedShades || []).map(x => x.shadeId) };
        this.mountWiz('HAB_CHOOSE_MEMBERS');
        this.renderWiz();
    }
    renderPick() {
        const w = this.w, g = this.s.group, main = this.$('.wiz-main');
        this.$('.wiz-sum-text b').textContent = g.name;
        this.$('.wiz-sum-text span').textContent = tr('GSETUP_W_COUNT').replace('{N}', w.ids.length);
        main.innerHTML = `<div class="wiz-head"><h2 class="wiz-h">${tr('GSETUP_MEMBERS_Q')}</h2></div><p class="wiz-lead">${tr('GROUP_PICK_DESC')}</p>
            <div class="wiz-grid">${(somfy.shades || []).map(sh => {
                const on = w.ids.includes(sh.shadeId), known = on && (g.linkedShades || []).some(x => x.shadeId === sh.shadeId) && this.isPaired(g, sh.shadeId), off = known || (!on && !this.canJoin(sh));
                return `<button type="button" class="wiz-check${on ? ' on' : ''}" ${off ? 'disabled' : ''} aria-pressed="${on}" onclick="groupSetup.togglePick(${sh.shadeId})">
                <span class="wiz-check-icon"><svg><use href="#${this.icoOf(sh)}"></use></svg></span>
                <span class="wiz-check-text"><b>${escHtml(sh.name)}</b><small>${escHtml(known ? tr('GSETUP_S_LINKED') : this.memberSub(sh, on, off))}</small></span>
                <span class="wiz-check-box"><svg><use href="#svg-check"></use></svg></span></button>`;
            }).join('')}</div>${this.memberNotes(w.ids)}`;
        wizScrollTop(w, main, 'free');
        this.$('.wiz-foot').innerHTML = `<span class="wiz-foot-gap"></span><button type="button" class="gen-btn wiz-quit" data-wiz-close>${tr('BT_CANCEL')}</button>
            <button type="button" class="gen-btn gen-btn-primary" onclick="groupSetup.savePick()">${tr('BT_SAVE')}</button>`;
    }
    togglePick(id) {
        const m = this.w.ids, i = m.indexOf(id);
        if (i >= 0) m.splice(i, 1); else m.push(id);
        this.renderWiz();
    }
    savePick() { this.saveMembers(this.s.group.groupId, this.w.ids, () => { this.s.changed = true; this.closeDone(); }); }
    saveMembers(groupId, ids, done) {
        putJSONSync('/saveGroup', { groupId, linkedShades: ids }, (err) => {
            if (err) return ui.serviceError(err);
            ui.toast(tr('MSG_SAVE_SUCCESS'));
            done();
        });
    }
    runLink(groupId) {
        if (this.isFree((somfy.groups || []).find(g => g.groupId === groupId))) return getJSONSync(`/group?groupId=${groupId}`, (err, group) => {
            if (err) return ui.serviceError(err);
            this.openPick(group);
        });
        getJSONSync(`/groupOptions?groupId=${groupId}`, (err, data) => {
            if (err) return ui.serviceError(err);
            const avail = data.availShades || [];
            if (!avail.some(a => this.canJoin(a))) return ui.errorMessage(tr('ERR_NO_DEVICE_AVAILABLE_GROUP'));
            // First those that already obey the group's remote: nothing to pair.
            const known = a => this.sharedRemote(data, a.shadeId) ? 0 : 1;
            this.avail = avail.sort((a, b) => known(a) - known(b));
            this.startLink('link', data, []);
        });
    }
    runUnlink(groupId, shadeId) {
        getJSONSync(`/group?groupId=${groupId}`, (err, group) => {
            if (err) return ui.serviceError(err);
            const sh = (group.linkedShades || []).find(x => x.shadeId === shadeId);
            if (!sh) return ui.errorMessage(tr('ERR_DEVICE_NOT_FOUND_GROUP'));
            if (!this.isPaired(group, shadeId)) return this.saveMembers(groupId, group.linkedShades.map(x => x.shadeId).filter(id => id !== shadeId), () => { somfy.updateGroupList(); somfy.openEditGroup(groupId); });
            // The motor obeys the group as long as it obeys the remote: it leaves with the remote's link.
            const shared = this.sharedRemote(group, shadeId);
            if (shared) return ui.alert({ title: this.t('GSETUP_T_UNLINK', { name: escHtml(sh.name) }), desc: `<p>${this.t('GSETUP_UNLINK_SHARED', { NAME: escHtml(this.remoteLabel(shared)) })}</p>` });
            if (this.wired(sh)) return this.linkWired(sh, true, group);
            this.startLink('unlink', group, [{ id: 'unlink', shadeId, name: sh.name, sub: 'mem', state: null }]);
        });
    }
    async linkWired(sh, un, group) {
        if (un && !await ui.confirm({ title: this.t('GSETUP_T_UNLINK', { name: escHtml(sh.name) }), confirm: tr('GSETUP_UNGRP_BTN') })) return;
        const gid = un ? group.groupId : this.s.group.groupId;
        putJSONSync(un ? '/unlinkFromGroup' : '/linkToGroup', { groupId: gid, shadeId: sh.shadeId }, (err) => {
            if (err) return ui.serviceError(err);
            ui.toast(this.t(un ? 'GSETUP_L_TOAST_UNLINK' : 'GSETUP_L_TOAST_LINK', { name: sh.name }));
            if (un) { somfy.updateGroupList(); return somfy.openEditGroup(gid); }
            this.s.changed = true;
            this.closeDone();
        });
    }
    linkKeys() { return this.w.mode === 'unlink' ? ['mem', 'pair'] : ['pick', 'mem', 'pair']; }
    renderLink() {
        if (this.w.mode === 'free') return this.renderPick();
        const x = pairMode.expert();
        this.$('.wiz-side-head .pair-mode-menu')?.remove();
        this.$('.pair-mode-badge')?.remove();
        this.$('.wiz-side-head').insertAdjacentHTML('beforeend', pairMode.menu('groupSetup.setPairMode'));
        this.$('.wiz-steps').hidden = x;
        this.$('.wiz-now').textContent = '';
        this.$('.wiz-pbar').hidden = x;
        if (x) return this.renderLinkExpert();
        const w = this.w, s = this.s, un = w.mode === 'unlink', L = this.linkKeys(), key = L[w.step], T = s.tasks[0];
        const nm = T ? escHtml(T.name) : '', memOk = !!T && (T.state === 'done' || T.sub === 'grp' || T.sub === 'grpq');
        const steps = {
            pick: ['GSETUP_L_STEP_DEVICE', T ? T.name : (this.avail.find(a => a.shadeId === w.pick) || {}).name || tr('GSETUP_W_TO_CHOOSE')],
            mem: ['GSETUP_L_STEP_MEM', tr(memOk ? 'GSETUP_L_MEM_OPEN' : 'SETUP_S_TODO')],
            pair: [un ? 'GSETUP_L_STEP_UNPAIR' : 'GSETUP_W_STEP_LINK', tr(T && T.state === 'done' ? (un ? 'GSETUP_S_UNLINKED' : 'GSETUP_S_LINKED') : 'SETUP_S_TODO')]
        };
        const bar = wizStepsHtml(L.map((k, i) => ({ title: tr(steps[k][0]), desc: steps[k][1], state: i === w.step ? 'on' : i < w.step ? 'done' : '' })));
        this.$('.wiz-steps').innerHTML = bar.steps;
        this.$('.wiz-pbar').innerHTML = bar.bar;
        this.$('.wiz-now').textContent = bar.now;
        this.$('.wiz-sum-text b').textContent = s.group.name;
        this.$('.wiz-sum-text span').textContent = tr('GSETUP_W_COUNT').replace('{N}', (s.group.linkedShades || []).length);
        const head = (title) => `<div class="wiz-head"><h2 class="wiz-h">${title}</h2></div>`;
        const main = this.$('.wiz-main');
        let ok, hint = '';
        if (key === 'pick') {
            main.innerHTML = `${head(tr('GSETUP_PICK_Q'))}<p class="wiz-lead">${this.t('GSETUP_L_PICK_DESC', { name: escHtml(s.group.name) })}</p>
            <div class="wiz-grid">${this.avail.map(a => {
                const sh = (somfy.shades || []).find(x => x.shadeId === a.shadeId) || a, on = w.pick === a.shadeId, off = !this.canJoin(a), known = !off && this.sharedRemote(s.group, a.shadeId);
                const sub = off ? tr('GSETUP_S_UNPAIRED') : [tr(somfy.shadeTypeKey(sh.shadeType) || ''), sh.roomId !== undefined ? somfy._cfgRoomName(sh.roomId) : '', known ? tr('GSETUP_L_NO_PAIR') : ''].filter(Boolean).join(' · ');
                return `<button type="button" class="wiz-check${on ? ' on' : ''}" ${off ? 'disabled' : ''} aria-pressed="${on}" onclick="groupSetup.pickLink(${a.shadeId})">
                <span class="wiz-check-icon"><svg><use href="#${this.icoOf(sh)}"></use></svg></span>
                <span class="wiz-check-text"><b>${escHtml(a.name)}</b>${sub ? `<small>${escHtml(sub)}</small>` : ''}</span>
                <span class="wiz-check-box"><svg><use href="#svg-check"></use></svg></span></button>`;
            }).join('')}</div>`;
            ok = w.pick !== null;
        } else if (key === 'mem') {
            main.innerHTML = `${head(this.t('GSETUP_L_MEM_H', { name: nm }))}${un ? '' : this.remoteWarn(s.group, T.name)}<div class="wiz-grid"><div class="gen-tile"><h3 class="gen-tile-title">${tr('GSETUP_L_MEM_T')}</h3>${this.memBody(T, nm, un ? 'GSETUP_MEM_DESC_UN' : 'GSETUP_MEM_DESC')}</div></div>`;
            ok = memOk;
            if (!ok) hint = tr('GSETUP_L_MEM_HINT');
        } else {
            main.innerHTML = `${head(this.t(un ? 'GSETUP_T_UNLINK' : 'GSETUP_L_PAIR_H', { name: nm }))}<div class="wiz-grid"><div class="gen-tile"><h3 class="gen-tile-title">${tr(un ? 'GSETUP_L_UNPAIR_T' : 'GSETUP_L_PAIR_T')}</h3>${this.pairBody(T, nm, un, true)}</div></div>`;
            ok = T.state === 'done';
            if (!ok) hint = tr(un ? 'GSETUP_L_UNPAIR_HINT' : 'GSETUP_L_PAIR_HINT');
        }
        wizScrollTop(this.w, main, `${w.step}`);
        const last = w.step === L.length - 1;
        const btn = (cls, attrs, k) => `<button type="button" class="gen-btn${cls}" ${attrs}>${tr(k)}</button>`;
        this.$('.wiz-foot').innerHTML = `${key === 'mem' && !un ? btn('', 'onclick="groupSetup.linkBack()"', 'BT_GO_BACK') : ''}
            <span class="wiz-foot-gap"></span><span class="wiz-foot-hint">${escHtml(hint)}</span>
            ${btn(' wiz-quit', 'data-wiz-close', 'BT_CANCEL')}
            ${btn(' gen-btn-primary', `onclick="groupSetup.linkNext()"${ok ? '' : ' disabled'}`, last ? 'SETUP_FINISH' : 'BT_CONTINUE')}`;
    }
    // Expert mode: plain buttons, no question. Only the second jog tells anything about the motor,
    // hence a button that records it rather than a "succeeded".
    renderLinkExpert() {
        const w = this.w, s = this.s, un = w.mode === 'unlink';
        if (!un && w.pick === null) w.pick = this.avail.find(a => this.canJoin(a)).shadeId;
        this.$('.wiz-pbar').insertAdjacentHTML('afterend', pairMode.badge());
        this.$('.wiz-sum-text b').textContent = s.group.name;
        this.$('.wiz-sum-text span').textContent = tr('GSETUP_W_COUNT').replace('{N}', (s.group.linkedShades || []).length);
        const dev = un ? `<p class="wiz-lead"><b>${escHtml(s.tasks[0].name)}</b></p>`
            : `<div class="gen-field"><label class="gen-field-label" for="gsetupXPick">${tr('GSETUP_L_STEP_DEVICE')}</label><div class="gen-input-box"><select id="gsetupXPick" class="gen-input" onchange="groupSetup.pickLink(parseInt(this.value, 10))">${this.avail.filter(a => this.canJoin(a)).map(a => `<option value="${a.shadeId}"${a.shadeId === w.pick ? ' selected' : ''}>${escHtml(a.roomId ? `${a.name} · ${somfy._cfgRoomName(a.roomId)}` : a.name)}</option>`).join('')}</select></div></div>`;
        const prog = un ? 'onclick="groupSetup.xProgOnce()"'
            : 'onmousedown="groupSetup.holdStart(event)" ontouchstart="event.preventDefault(); groupSetup.holdStart()" onmouseup="groupSetup.holdEnd(event)" ontouchend="groupSetup.holdEnd()"';
        const main = this.$('.wiz-main'), a = un ? null : this.avail.find(x => x.shadeId === w.pick);
        const known = !!a && (this.wired(a) || !!this.sharedRemote(s.group, a.shadeId));
        if (known) main.innerHTML = `${dev}<p class="gen-tile-desc">${tr('GSETUP_L_NO_PAIR')}</p><div class="pair-mode-col">
            <button type="button" class="gen-btn gen-btn-primary" onclick="groupSetup.linkNext()">${tr('BT_CONTINUE')}</button></div>`;
        else main.innerHTML = `${dev}${a ? this.remoteWarn(s.group, a.name) : ''}<div class="pair-mode-col">
            <button type="button" class="gen-btn" onclick="groupSetup.xMem()">${tr('GSETUP_MEM_BTN')}</button>
            <button type="button" class="gen-btn" ${prog}>${tr('PAIR_X_GRP_PROG')}</button>
            <button type="button" class="gen-btn gen-btn-primary" onclick="groupSetup.xDone()">${tr('PAIR_X_JOGGED')}</button></div>
            <p class="gen-tile-desc">${tr(un ? 'PAIR_X_NOTE_UNLINK' : 'PAIR_X_NOTE_LINK')}</p>
            <p class="pair-mode-status" id="gsetupXStatus" aria-live="polite"></p>`;
        wizScrollTop(w, main, 'x');
        this.$('.wiz-foot').innerHTML = `<span class="wiz-foot-gap"></span><button type="button" class="gen-btn wiz-quit" data-wiz-close>${tr('BT_CANCEL')}</button>`;
    }
    setPairMode(on) { pairMode.set(on); this.renderWiz(); }
    xShade() { return !this.w.mode ? this.task() : this.w.mode === 'unlink' ? this.s.tasks[0] : this.avail.find(a => a.shadeId === this.w.pick); }
    xStatus(text, busy) {
        const el = this.$('#gsetupXStatus');
        if (!el) return;
        el.textContent = text;
        el.classList.toggle('is-busy', !!busy);
    }
    xMem() {
        const sh = this.xShade();
        // 40 repeats: 5 to 8 s without feedback, so show it at once to avoid a second press.
        this.xStatus(tr('GSETUP_MEM_SENDING'), true);
        putJSONSync('/shadeCommand', { shadeId: sh.shadeId, command: 'prog', repeat: 40 }, (err) => {
            if (err) { this.xStatus(''); return ui.serviceError(err); }
            this.xStatus(this.t('PAIR_X_MEM_SENT', { name: sh.name }));
        });
    }
    xProgOnce() {
        putJSONSync('/groupCommand', { groupId: this.s.group.groupId, command: 'prog', repeat: 1 }, (err) => {
            if (err) return ui.serviceError(err);
            this.xStatus(tr('PAIR_X_PROG_SENT'));
        });
    }
    xDone() {
        const sh = this.xShade(), un = this.w.mode === 'unlink';
        putJSONSync(un ? '/unlinkFromGroup' : '/linkToGroup', { groupId: this.s.group.groupId, shadeId: sh.shadeId }, (err) => {
            if (err) return ui.serviceError(err);
            this.s.changed = true;
            ui.toast(this.t(un ? 'GSETUP_L_TOAST_UNLINK' : 'GSETUP_L_TOAST_LINK', { name: sh.name }));
            this.closeDone();
        });
    }
    pickLink(id) { this.w.pick = id; this.renderWiz(); }
    linkBack() { this.s.tasks = []; this.w.step = 0; this.renderWiz(); }
    linkNext() {
        const w = this.w, key = this.linkKeys()[w.step];
        if (key === 'pick') {
            const a = this.avail.find(x => x.shadeId === w.pick);
            // Nothing to pair either if the motor already obeys the remote whose address the group uses.
            if (this.wired(a) || this.sharedRemote(this.s.group, w.pick)) return this.linkWired(a, false);
            this.s.tasks = [{ id: 'link', shadeId: w.pick, name: a ? a.name : '', sub: 'mem', state: null }];
            this.s.cur = 0;
        }
        if (key !== 'pair') { w.step++; return this.renderWiz(); }
        const T = this.s.tasks[0];
        ui.toast(this.t(w.mode === 'unlink' ? 'GSETUP_L_TOAST_UNLINK' : 'GSETUP_L_TOAST_LINK', { name: T.name }));
        this.closeDone();
    }
    opt(k, v) { this.s[k] = v; this.renderWiz(); }
    setRep(v) { this.s.rep = v; this.renderWiz(); }
    sub(v) { this.s.tasks[this.s.cur].sub = v; this.renderWiz(); }
    task() { return this.s.tasks[this.s.cur]; }

    // The long press lasts 2 to 4 s before the response: show it at once, otherwise users click again.
    openMemory() {
        this.sub('memwait');
        putJSONSync('/shadeCommand', { shadeId: this.task().shadeId, command: 'prog', repeat: 40 }, (err) => {
            if (err) { this.sub('mem'); return ui.serviceError(err); }
            this.sub('memq');
        });
    }
    holdStart(evt) {
        if (!isPrimaryPress(evt) || this.holding) return;
        this.holding = true;
        const gid = this.s.group.groupId;
        const again = (err) => { if (!err && mouseDown && this.holding) somfy.sendGroupRepeat(gid, 'prog', null, again); };
        somfy.sendGroupCommand(gid, 'prog', null, again);
    }
    holdEnd(evt) {
        if (!isPrimaryPress(evt) || !this.holding) return;
        this.holding = false;
        if (pairMode.expert() && this.$('#gsetupXStatus')) return this.xStatus(tr('PAIR_X_PROG_SENT'));
        this.sub('grpq');
    }
    groupProgOnce() {
        putJSONSync('/groupCommand', { groupId: this.s.group.groupId, command: 'prog', repeat: 1 }, (err) => {
            if (err) return ui.serviceError(err);
            this.sub('grpq');
        });
    }
    confirmLink() {
        const T = this.task(), un = T.id === 'unlink';
        putJSONSync(un ? '/unlinkFromGroup' : '/linkToGroup', un ? { groupId: this.s.group.groupId, shadeId: T.shadeId } : this.linkBody(T.shadeId), (err, group) => {
            if (err) return ui.serviceError(err);
            if (group) this.s.group = group;
            this.s.changed = true;
            this.done(tr(un ? 'GSETUP_S_UNLINKED' : 'GSETUP_S_LINKED'));
        });
    }
    done(note) { const T = this.task(); T.state = 'done'; T.note = note; this.s.cur++; this.renderWiz(); }
    skip() { this.task().state = 'skipped'; this.s.cur++; this.renderWiz(); }
    closeDone() { if (this.div) closeOverlay(this.div); }
    pairTile(g) {
        const t = (g.linkedShades || []).length, n = this.pairedIds(g).length;
        if (!this.isFree(g) || !t) return '';
        const lock = this.pairLock(g);
        return `<button type="button" class="cfg-tile cfg-tile-add" onclick="groupSetup.runPair(${g.groupId})"${lock ? ' disabled' : ''}><svg><use href="#svg-link"></use></svg><span>${tr('GROUP_PAIR_BTN')}</span><small>${lock ? tr(lock) : n ? tr('GROUP_PAIR_PROGRESS').replace('{N}', n).replace('{T}', t) : tr('GROUP_PAIR_DESC')}</small></button>`;
    }
    // Group sheet: list-page tiles, the add tile first.
    renderMembers(group) {
        const list = get('divGroupMembers');
        if (!list) return;
        const gid = group.groupId, free = this.isFree(group);
        list.innerHTML = `<button type="button" id="btnLinkShade" class="cfg-tile cfg-tile-add" onclick="groupSetup.runLink(${gid})"><svg><use href="#svg-add"></use></svg><span>${tr(free ? 'HAB_CHOOSE_MEMBERS' : 'BT_LINK_DEVICE')}</span><small>${tr(free ? 'GROUP_PICK_DESC' : 'GROUP_LINK_DESC')}</small></button>${this.pairTile(group)}`
            + (group.linkedShades || []).map(sh => {
                const typeKey = somfy.shadeTypeKey(sh.shadeType);
                return `<div class="cfg-tile" data-shadeid="${sh.shadeId}" onclick="somfy.openEditShade(${sh.shadeId})">
            <div class="cfg-tile-top"><span class="cfg-tile-icon"><svg><use href="#${this.icoOf(sh)}"></use></svg></span>${somfy.cfgTileMenu(`groupSetup.runUnlink(${gid}, ${sh.shadeId})`, '', 'GSETUP_UNLINK_TIP')}</div>
            <div class="cfg-tile-name"><span class="name-text">${escHtml(sh.name)}</span>${typeKey ? `<span class="cfg-tile-sub">${tr(typeKey)}</span>` : ''}</div>
            <div class="cfg-tile-foot">${!this.isPaired(group, sh.shadeId) ? '<span></span>' : `<span class="grp-paired">${tr('GSETUP_S_LINKED')}</span>`}<span class="cfg-tile-id">${sh.remoteAddress}</span></div>
            </div>`;
            }).join('');
    }
}
const groupSetup = new GroupSetup();
