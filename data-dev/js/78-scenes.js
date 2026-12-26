// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS

// =========================================================================
// SCENES
// =========================================================================
class _SomfyScene {
    setSceneList(scenes) {
        this.scenes = scenes || [];
        document.querySelectorAll('[data-scene-sub]').forEach(el => { el.textContent = tr('N_SCENES').replace('{n}', this.scenes.length); });
        this.renderCfgPage('scene');
        this.renderDashScenes();
    }
    updateSceneList(cb) {
        getJSONSync('/scenes', (err, scenes) => {
            if (err) return ui.serviceError(err);
            this.setSceneList(scenes);
            if (typeof cb === 'function') cb();
        });
    }
    _sceneFull() {
        const max = this._cfgConf('scene').max;
        return !!max && this._cfgUsed('scene') >= max;
    }
    _sceneShade(id) {
        return (this.shades || []).find(s => s.shadeId === id);
    }
    _sceneFlip(shade, v) {
        return shade && shade.flipPosition && v >= 0 ? 100 - v : v;
    }
    // Steps store the raw position: 99 opens the slots whatever flipPosition says.
    _sceneIsSlots(st) {
        const s = this._sceneShade(st.shadeId);
        return !!s && st.mode === 'position' && st.pos === 99 && coverCtl.hasSlots(s);
    }
    _scenePosWord(shade, v) {
        return this.shadeStateText(Object.assign({}, shade, { position: v, direction: 0 }));
    }
    _sceneWhere(sc) {
        return sc.roomId ? this._cfgRoomName(sc.roomId) : tr('DASH_HOUSE_ALL');
    }
    _sceneStepParts(st) {
        const s = this._sceneShade(st.shadeId);
        if (!s) return [null, null];
        if (st.mode === 'my') return ['My', null];
        return [st.mode === 'tiltonly' ? null : this._scenePosWord(s, this._sceneFlip(s, st.pos)), s.tiltType && st.tilt >= 0 ? `${this._sceneFlip(s, st.tilt)} %` : null];
    }
    _sceneStepTile(st) {
        const [a, b] = this._sceneStepParts(st);
        return [a && escHtml(a), b && `<svg><use href="#svg-tilt"></use></svg>${b}`].filter(Boolean).join(' · ');
    }
    _sceneStepVals(st) {
        const [a, b] = this._sceneStepParts(st);
        if (this._sceneIsSlots(st)) return `<span class="scene-step-val is-slots"><svg aria-hidden="true"><use href="#svg-slots"></use></svg><span>${escHtml(a)}</span></span>`;
        return (a ? `<span class="scene-step-val">${escHtml(a)}</span>` : '') + (b ? `<span class="scene-step-val is-tilt"><svg><use href="#svg-tilt"></use></svg>${b}</span>` : '');
    }
    _sceneIcon(s) {
        return (this.shadeTypes.find(t => t.type === this.shadeTypeOf(s)) || { indic: 'svg-indicRoller' }).indic;
    }
    _sceneItems() {
        return (this.scenes || []).map(sc => ({
            name: sc.name, scene: sc, filters: [],
            text: `${sc.name} ${this._sceneWhere(sc)} ${sc.steps.map(st => (this._sceneShade(st.shadeId) || {}).name || '').join(' ')}`,
            html: () => this.sceneTileHtml(sc)
        }));
    }
    _sceneBody(items, mode) {
        const az = (a, b) => a.name.localeCompare(b.name, undefined, { sensitivity: 'base', numeric: true });
        if (mode !== 'room') return items.slice().sort(az).map(it => it.html()).join('');
        const byRoom = new Map();
        items.forEach(it => { const k = it.scene.roomId || 0; if (!byRoom.has(k)) byRoom.set(k, []); byRoom.get(k).push(it); });
        return [...byRoom.keys()].sort((a, b) => (a === 0) - (b === 0) || this._cfgRoomName(a).localeCompare(this._cfgRoomName(b))).map(k => {
            const g = byRoom.get(k);
            return `<div class="cfg-tiles-title"><svg><use href="#svg-navRoom"></use></svg>${escHtml(k ? this._cfgRoomName(k) : tr('DASH_HOUSE_ALL'))}<span>${g.length}</span></div>` + g.sort(az).map(it => it.html()).join('');
        }).join('');
    }
    _sceneFit() {
        const list = get('divSceneList');
        if (!list || !list.offsetParent) return;
        list.classList.remove('is-compact');
        list.classList.toggle('is-compact', [...list.querySelectorAll('.scene-tile-step span')].some(s => s.scrollWidth > s.clientWidth));
    }
    sceneTileHtml(sc) {
        const shown = sc.steps.slice(0, 3), more = sc.steps.length - shown.length;
        const rows = shown.map(st => {
            const s = this._sceneShade(st.shadeId) || { name: '' };
            return `<div class="scene-tile-step"><svg><use href="#${this._sceneIcon(s)}"></use></svg><span>${escHtml(s.name)}</span><b>${this._sceneStepTile(st)}</b></div>`;
        }).join('') + (more ? `<div class="scene-tile-step scene-tile-more"><svg><use href="#svg-add"></use></svg><span>${tr('SCENE_MORE').replace('{n}', more)}</span></div>` : '');
        const menu = this.cfgTileMenu(`somfy.deleteScene(${sc.id})`,
            `<div class="dropdown-item" onclick="this.parentElement.classList.remove('show'); somfy.duplicateScene(${sc.id});"><svg><use href="#svg-clipboard"></use></svg>${tr('BT_DUPLICATE')}</div>`);
        return `<div class="cfg-tile scene-tile" role="button" tabindex="0" onclick="somfy.openEditScene(${sc.id});">
        <div class="cfg-tile-top"><span class="cfg-tile-icon"><svg><use href="#svg-scene"></use></svg></span>${menu}</div>
        <div class="cfg-tile-name"><span class="name-text">${escHtml(sc.name)}</span><span class="cfg-tile-sub">${escHtml(this._sceneWhere(sc))} · ${tr('N_DEVICES').replace('{n}', sc.steps.length)}</span></div>
        <div class="scene-tile-steps">${rows}</div>
        <div class="cfg-tile-foot"><button type="button" class="gen-btn scene-apply" data-scene-run="${sc.id}" onclick="event.stopPropagation(); somfy.applyScene(${sc.id});"${sc.steps.length ? '' : ' disabled'}><svg><use href="#svg-play"></use></svg><span class="scene-run-lbl">${tr('BT_APPLY')}</span></button></div>
        </div>`;
    }

    renderDashScenes() {
        const pnl = get('divHomePnl'), blk = get('divDashScenes');
        if (!pnl || !blk) return;
        const list = (this.scenes || []).filter(sc => sc.dash && sc.steps.length);
        const az = (a, b) => a.name.localeCompare(b.name, undefined, { sensitivity: 'base', numeric: true });
        list.sort((a, b) => general._dashOrder & 1 ? az(a, b) : a.sortOrder - b.sortOrder || az(a, b));
        pnl.classList.toggle('has-scenes', list.length > 0);
        blk.hidden = !list.length;
        blk.querySelector('.dash-rooms-count').textContent = list.length;
        const ic = '<span class="dash-scene-ic"><svg><use href="#svg-play"></use></svg><i></i><svg><use href="#svg-check"></use></svg></span>';
        const hold = escAttr(tr('DASH_SCENE_HOLD')), apply = escAttr(tr('BT_APPLY'));
        blk.querySelector('.dash-scene-list').innerHTML = list.map(sc => `<button type="button" class="dash-scene-btn" data-scene-id="${sc.id}" data-scene-run="${sc.id}" title="${escAttr(sc.name)} · ${hold}">${ic}<span class="dash-scene-name">${escHtml(sc.name)}</span></button>`).join('');
        get('divSceneCards').innerHTML = pnl.classList.contains('dash-compact-scenes') ? blk.querySelector('.dash-scene-list').innerHTML : list.map(sc => `<div class="dash-scene-card" role="button" tabindex="0" data-scene-id="${sc.id}" data-scene-run="${sc.id}">
            <span class="dash-scene-card-txt"><b>${escHtml(sc.name)}</b><small>${tr('N_DEVICES').replace('{n}', sc.steps.length)}</small></span><button type="button" class="dash-scene-go" data-scene-go aria-label="${apply}" title="${apply}">${ic}</button></div>`).join('');
        this._bindDashScenes(pnl);
        document.querySelectorAll('.scene-tab-count').forEach(el => { el.textContent = list.length || ''; });
        this.layoutDash();
    }
    // Card: the body opens the sheet, only the button applies. Pill: a tap applies, a long press opens the sheet.
    _bindDashScenes(pnl) {
        if (this._dashScnBound) return;
        this._dashScnBound = true;
        let hold = null, mute = 0;
        const idOf = (el) => parseInt(el.dataset.sceneId, 10);
        const drop = () => { if (!hold) return; clearTimeout(hold.t); hold.el.classList.remove('is-hold'); hold = null; };
        // The click ending a long press lands on the sheet's backdrop and would close it straight away.
        document.addEventListener('click', (e) => { if (Date.now() < mute) { e.stopPropagation(); e.preventDefault(); } }, true);
        pnl.addEventListener('click', (e) => {
            const pill = e.target.closest('.dash-scene-btn[data-scene-id]'), card = e.target.closest('.dash-scene-card');
            if (pill) this.runDashScene(idOf(pill));
            else if (card) e.target.closest('[data-scene-go]') ? this.runDashScene(idOf(card)) : this.openCardSheet('scene', idOf(card));
        });
        pnl.addEventListener('keydown', (e) => {
            if ((e.key === 'Enter' || e.key === ' ') && e.target.classList.contains('dash-scene-card')) { e.preventDefault(); this.openCardSheet('scene', idOf(e.target)); }
        });
        pnl.addEventListener('pointerdown', (e) => {
            const el = e.target.closest('.dash-scene-btn[data-scene-id]');
            if (!el || (e.pointerType === 'mouse' && e.button !== 0)) return;
            drop();
            el.classList.add('is-hold');
            hold = { el, x: e.clientX, y: e.clientY, t: setTimeout(() => { mute = Date.now() + 600; drop(); navigator.vibrate?.(12); this.openCardSheet('scene', idOf(el)); }, 500) };
        });
        pnl.addEventListener('pointermove', (e) => { if (hold && Math.hypot(e.clientX - hold.x, e.clientY - hold.y) > 10) drop(); });
        ['pointerup', 'pointercancel'].forEach(t => pnl.addEventListener(t, drop));
        pnl.addEventListener('contextmenu', (e) => { if (e.target.closest('.dash-scene-btn[data-scene-id]')) e.preventDefault(); });
    }
    _sceneTarget(st) {
        const s = this._sceneShade(st.shadeId);
        if (!s) return null;
        const pos = st.mode === 'position' ? this._sceneFlip(s, st.pos) : st.mode === 'my' ? s.myPos : s.position;
        if (pos < 0) return null;
        return Object.assign({}, s, { position: pos, tiltPosition: st.tilt >= 0 ? this._sceneFlip(s, st.tilt) : s.tiltPosition, direction: 0, tiltDirection: 0 });
    }
    sceneSheetTabs(sc) {
        return [{ icon: 'svg-scene', label: 'SCENE_LABEL', html: () => this.sceneSheetStepsHtml(sc), bind: (pane) => this.drawSceneSheetSteps(pane, sc) },
            { icon: 'svg-tabSettings', label: 'OPTION', html: () => this.sceneSheetOptionsHtml(sc) }];
    }
    drawSceneSheetSteps(pane, sc) {
        const ms = sc.steps.filter(st => this._sceneShade(st.shadeId)).map(st => this._sceneTarget(st) || this._sceneShade(st.shadeId));
        pane.querySelectorAll('.sheet-mem-art').forEach((a, i) => { if (ms[i]) this.dashDrawArt(a, ms[i]); });
    }
    sceneSheetStepsHtml(sc) {
        const rows = sc.steps.map(st => {
            const s = this._sceneShade(st.shadeId);
            if (!s) return '';
            const t = this._sceneTarget(st), m = t || Object.assign({}, s, { direction: 0, tiltDirection: 0 });
            const same = !!t && m.position === s.position && (!s.tiltType || m.tiltPosition === s.tiltPosition);
            const now = same ? `<span class="sheet-mem-room scene-now is-same">${tr('CARD_SCENE_SAME')}</span>`
                : `<span class="sheet-mem-room scene-now">${tr('CARD_SCENE_NOW').replace('{state}', `<b>${escHtml(this.shadeStateText(s))}${s.tiltType ? ` · ${s.tiltPosition} %` : ''}</b>`)}</span>`;
            return this.groupSheetMemberHtml(m, this._sceneStepTile(st), now);
        }).join('');
        return `<div class="cover-btns"><button type="button" class="cmd-button cover-btn scene-sheet-go" data-scene-run="${sc.id}" onclick="somfy.runDashScene(${sc.id});"><svg><use href="#svg-play"></use></svg><span class="scene-run-lbl">${tr('BT_APPLY_SCENE')}</span></button></div>
        <div class="sheet-mems"><div class="sheet-mems-head"><b>${tr('N_DEVICES').replace('{n}', sc.steps.length)}</b><span>${tr('CARD_SCENE_TARGET')}</span></div>${rows}</div>`;
    }
    sceneSheetOptionsHtml(sc) {
        const edit = (t) => `somfy.closeCardSheet(); somfy.openEditScene(${sc.id}, { tab: '${t}' });`, row = this.sheetStateRowHtml, yn = (v) => tr(v ? 'BT_YES' : 'BT_NO');
        return `<div class="card-block"><div class="card-block-head"><span>${tr('CARD_INFO')}</span></div><div class="sheet-state">${row(tr('NAME_AND_ROOM'), escHtml(this._sceneWhere(sc)), edit('general'))}${row(tr('SUBTAB_DEVICES'), String(sc.steps.length), edit('devices'))}${row(tr('SCENE_CONFIRM'), yn(sc.confirm), edit('general'))}${row(tr('DASH_SHOW'), yn(sc.dash), edit('general'))}</div></div>
        ${this.cardSchedulesHtml('scene', sc.id)}`;
    }
    async runDashScene(id) {
        const sc = (this.scenes || []).find(x => x.id === id);
        if (!sc) return;
        if (sc.confirm && !await ui.confirm({ icon: 'svg-scene', title: tr('PROMPT_APPLY_SCENE').replace('{name}', escHtml(sc.name)),
            desc: `<p>${escHtml(this._sceneWhere(sc))} · ${tr('N_DEVICES').replace('{n}', sc.steps.length)}</p>`, confirm: tr('BT_APPLY_SCENE') })) return;
        this.applyScene(id);
    }
    applyScene(id) {
        putJSONSync('/applyScene', { id: id }, (err) => { if (err) ui.serviceError(err); });
    }
    procSceneProgress(msg) {
        document.querySelectorAll(`[data-scene-run="${msg.sceneId}"]`).forEach(btn => {
            const lbl = btn.querySelector('.scene-run-lbl');
            if (lbl && btn._sceneTxt === undefined) btn._sceneTxt = lbl.textContent;
            clearTimeout(btn._sceneTimer);
            btn.style.setProperty('--p', msg.steps ? msg.step / msg.steps : 1);
            btn.classList.toggle('is-running', !msg.done);
            btn.classList.toggle('is-done', !!msg.done);
            if (lbl) lbl.textContent = msg.done ? tr('MSG_SCENE_SENT') : lbl.classList.contains('is-short') ? `${msg.step}/${msg.steps}` : tr('SCENE_SENDING').replace('{k}', msg.step).replace('{n}', msg.steps);
            if (!msg.done) return;
            btn._sceneTimer = setTimeout(() => {
                if (lbl) lbl.textContent = btn._sceneTxt;
                btn._sceneTxt = undefined;
                btn.classList.remove('is-done');
                btn.style.removeProperty('--p');
            }, 1500);
        });
    }

    deleteScene(id) {
        const sc = (this.scenes || []).find(x => x.id === id);
        if (!sc) return;
        this.updateScheduleList(async () => {
            const n = (this.schedules || []).filter(x => x.targetType === 'scene' && x.targetId === id).length;
            if (!await ui.confirm({ level: 'danger', icon: 'svg-trash', title: tr('PROMPT_DELETE_NAMED').replace('{name}', escHtml(sc.name)),
                desc: `<p>${tr('PROMPT_IRREVERSIBLE')}</p>`, confirm: tr('BT_DELETE'),
                cons: n > 0 ? [tr('PROMPT_DELETE_TARGET_SCHEDULES').replace('{n}', n)] : [] })) return;
            putJSONSync('/deleteScene', { id: id }, (err) => {
                if (err) return ui.serviceError(err);
                if (get('spanSceneId').innerText === String(id)) this.showEditScene(false);
                this.updateSceneList();
                if (n > 0) this.updateScheduleList();
            });
        });
    }
    duplicateScene(id) {
        const sc = (this.scenes || []).find(x => x.id === id);
        if (!sc) return;
        if (this._sceneFull()) return ui.errorMessage(tr('ERR_SCENE_LIMIT_REACHED'));
        const copy = { name: `${sc.name.slice(0, 18)} 2`, roomId: sc.roomId, dash: sc.dash, confirm: sc.confirm, steps: sc.steps };
        putJSONSync('/addScene', copy, (err, added) => {
            if (err) return ui.serviceError(err);
            this.updateSceneList(() => this.openEditScene(added.id));
        });
    }

    // =====================================================================
    // SECTION: SCENE RECORD (General template: tabs, save bar)
    // =====================================================================
    _bindScenePage() {
        if (this._scnTabs) return;
        const page = get('somfyScene');
        this._scnTabs = bindGenTabs({ tabs: 'scnTabs', panels: 'scnPanels', pager: 'scnPager', prev: 'btnScnPrev', next: 'btnScnNext', route: 'divSomfyScenes', editor: true });
        ['input', 'change'].forEach(evt => page.addEventListener(evt, () => setTimeout(() => this.updateSceneDirty(), 0)));
        this._scnSaveBar = new SaveBar(page, { onSave: () => this.saveScene(), onRevert: () => this.revertScene() });
        const box = get('divSceneSteps');
        box.addEventListener('click', (e) => {
            const del = e.target.closest('[data-del]');
            if (del) {
                this._scnSteps.splice(parseInt(del.dataset.del, 10), 1);
                this._scnOpen = -1;
                return this.renderSceneSteps();
            }
            const row = e.target.closest('.scene-step');
            if (!row || e.target.closest('.scene-step-ctl')) return;
            const i = parseInt(row.dataset.row, 10);
            this._scnOpen = this._scnOpen === i ? -1 : i;
            this.renderSceneSteps();
        });
        box.addEventListener('change', (e) => {
            const r = e.target.closest('.scene-step-seg input');
            if (!r) return;
            const st = this._scnSteps[parseInt(r.dataset.i, 10)];
            // "Slots" is position 99: leaving it for "Position" needs another value to start from.
            if (r.value === 'slots') st.pos = 99;
            else if (r.value === 'position' && st.pos === 99 && coverCtl.hasSlots(this._sceneShade(st.shadeId) || {})) st.pos = 50;
            st.mode = r.value === 'slots' ? 'position' : r.value;
            this.renderSceneSteps();
        });
        box.addEventListener('input', (e) => {
            const r = e.target.closest('.md3-range-input');
            if (!r) return;
            const i = parseInt(r.dataset.i, 10), st = this._scnSteps[i], s = this._sceneShade(st.shadeId), v = parseInt(r.value, 10);
            st[r.dataset.k] = this._sceneFlip(s, v);
            syncSliderProgress(r);
            r.closest('.scene-step-slider').querySelector('.gen-field-label b').textContent = r.dataset.k === 'tilt' ? `${v} %` : this._scenePosWord(s, v);
            box.querySelector(`.scene-step[data-row="${i}"] .scene-step-vals`).innerHTML = this._sceneStepVals(st);
        });
    }
    showEditScene(bShow) {
        const el = get('somfyScene');
        if (el) el.style.display = bShow ? '' : 'none';
        get('divSceneListContainer').style.display = bShow ? 'none' : '';
        if (bShow) return;
        clearDirty();
        if (this._scnSaveBar) this._scnSaveBar.update([]);
        routeSetEditor('divSomfyScenes', null);
    }
    openEditScene(id, opts) {
        if (id !== undefined && currentLeafId !== 'divSomfyScenes') return activateGrpid('divSomfyScenes', { editor: id, tab: (opts && opts.tab) || '' });
        confirmDiscardChanges(() => this._openEditScene(id, opts));
    }
    _openEditScene(id, opts) {
        const g = get, isNew = id === undefined, page = g('somfyScene');
        if (isNew && this._sceneFull()) {
            routeSetEditor('divSomfyScenes', null, { replace: true });
            return ui.errorMessage(g('divSomfySettings'), tr('ERR_SCENE_LIMIT_REACHED'));
        }
        this._bindScenePage();
        const restore = this._keepView('somfyScene', 'spanSceneId', id, this._scnTabs);
        const done = (scene) => {
            page.classList.toggle('ed-new', isNew);
            g('spanSceneId').innerText = isNew ? '*' : id;
            ui.toElement(page, scene);
            this._scnData = scene;
            this._scnLoaded = ui.fromElement(page);
            this._scnSteps = scene.steps.map(st => Object.assign({}, st));
            this._scnStepsLoaded = JSON.stringify(this._scnSteps);
            this._scnOpen = -1;
            this.renderSceneSteps();
            get('divSceneScheduleBadges').innerHTML = '';
            if (!isNew) this.updateScheduleList(() => this.renderScheduleBadges('divSceneScheduleBadges', 'scene', id));
            this.showEditScene(true);
            restore();
            routeSetEditor('divSomfyScenes', isNew ? 'new' : id, { label: isNew ? tr('SCENE_ADD') : scene.name });
            watchDirty(page);
            this.updateSceneDirty();
        };
        if (isNew) return done({ name: '', roomId: 0, dash: true, confirm: false, steps: [] });
        getJSONSync(`/scene?sceneId=${id}`, (err, scene) => {
            if (err) {
                routeSetEditor('divSomfyScenes', null, { replace: true });
                return (opts && opts.silentError) ? undefined : ui.serviceError(err);
            }
            done(scene);
        });
    }
    renderSceneHero() {
        const g = get, isNew = g('spanSceneId').innerText === '*';
        const roomId = parseInt(g('selSceneRoom').value, 10) || 0;
        const where = roomId ? this._cfgRoomName(roomId) : tr('DASH_HOUSE_ALL');
        const n = (this._scnSteps || []).length;
        g('sceneHeaderTitle').textContent = isNew ? tr('SCENE_ADD') : (this._scnData.name || tr('SCENE_LABEL'));
        g('sceneHeaderDesc').textContent = isNew ? tr('SCENE_CREATE_DESC') : `${where} · ${tr('N_DEVICES').replace('{n}', n)}`;
        g('sceneChipRoom').textContent = where;
        g('btnSceneRun').disabled = isNew || !n;
        g('btnSceneRun').dataset.sceneRun = isNew ? '' : g('spanSceneId').innerText;
    }
    _sceneStepRow(st, i) {
        const s = this._sceneShade(st.shadeId) || { name: `#${st.shadeId}`, tiltType: 0 };
        const tiltOnly = s.tiltType === 3, my = st.mode === 'my', slots = this._sceneIsSlots(st);
        const modes = [['position', tr('IS_POSITION')], ...(coverCtl.hasSlots(s) ? [['slots', tr('VR_SLOTS')]] : []), ['my', 'My']], mode = slots ? 'slots' : st.mode;
        const seg = !tiltOnly && this.shadeTypeSupportsMy(this.shadeTypeOf(s)) ? `<span class="gen-seg scene-step-seg">${modes.map(([m, label]) => `<label><input type="radio" name="scnMode${i}" data-i="${i}" value="${m}"${mode === m ? ' checked' : ''}><span>${label}</span></label>`).join('')}</span>` : '';
        const slider = (lbl, k, v, a, b) => `<div class="gen-field scene-step-slider"><span class="gen-field-label"><span>${lbl}</span> <b>${k === 'tilt' ? v + ' %' : escHtml(this._scenePosWord(s, v))}</b></span>
            <div class="slider-wrapper"><div class="slider-progress"><div class="slider-thumb-line"></div></div><input class="md3-range-input" type="range" min="0" max="100" step="1" value="${v}" data-i="${i}" data-k="${k}"></div>
            <div class="ed-slider-ends"><span>${a}</span><span>${b}</span></div></div>`;
        const ctl = my ? `<p class="scene-step-mynote">${tr('SCENE_MY_NOTE')}</p>`
            : (tiltOnly || slots ? '' : slider(tr('IS_POSITION'), 'pos', this._sceneFlip(s, st.pos), escHtml(this._scenePosWord(s, 0)), escHtml(this._scenePosWord(s, 100))))
            + (s.tiltType ? slider(tr('OPT_PAGE_TILT'), 'tilt', this._sceneFlip(s, Math.max(0, st.tilt)), '0 %', '100 %') : '');
        return `<div class="scene-step${this._scnOpen === i ? ' open' : ''}" data-row="${i}">
            <span class="scene-step-icon"><svg><use href="#${this._sceneIcon(s)}"></use></svg></span>
            <span class="scene-step-txt"><b>${escHtml(s.name)}</b><small>${escHtml(this._cfgRoomName(s.roomId || 0))}</small></span>
            <span class="scene-step-vals">${this._sceneStepVals(st)}</span><svg class="scene-step-chev"><use href="#svg-arrowRight"></use></svg>
            <div class="scene-step-ctl"><div class="scene-step-ctl-head">${seg}<button type="button" class="scene-step-del" data-del="${i}" aria-label="${tr('BT_REMOVE_FROM_SCENE')}"><svg><use href="#svg-trash"></use></svg><span>${tr('BT_REMOVE_FROM_SCENE')}</span></button></div>${ctl}</div></div>`;
    }
    renderSceneSteps() {
        const box = get('divSceneSteps');
        box.innerHTML = this._scnSteps.length ? this._scnSteps.map((st, i) => this._sceneStepRow(st, i)).join('') : `<p class="scene-steps-empty">${tr('SCENE_STEPS_EMPTY')}</p>`;
        box.querySelectorAll('.md3-range-input').forEach(syncSliderProgress);
        get('btnSceneCapture').disabled = !this._scnSteps.length;
        this.updateSceneDirty();
    }
    updateSceneDirty() {
        const page = get('somfyScene');
        if (!this._scnSaveBar || !this._scnLoaded || page.style.display === 'none') return;
        const LB = { name: 'NAME', roomId: 'ROOM', dash: 'DASH_SHOW', confirm: 'SCENE_CONFIRM' };
        const { diffs } = this._dirtyDiffs(page, LB, this._scnLoaded);
        const was = JSON.parse(this._scnStepsLoaded), now = this._scnSteps;
        const changed = JSON.stringify(now) !== this._scnStepsLoaded, nDev = (n) => tr('N_DEVICES').replace('{n}', n);
        get('divSceneSteps').classList.toggle('is-dirty', changed);
        if (changed) diffs.push({ label: tr('SUBTAB_DEVICES'), from: nDev(was.length), to: was.length === now.length ? tr('SCENE_STEPS_EDITED') : nDev(now.length) });
        this._dirtyBar(this._scnSaveBar, diffs);
        this.renderSceneHero();
    }
    revertScene() {
        if (!this._scnData) return;
        ui.toElement(get('somfyScene'), this._scnData);
        this._scnSteps = JSON.parse(this._scnStepsLoaded);
        this._scnOpen = -1;
        this.renderSceneSteps();
    }
    captureSceneSteps() {
        this._scnSteps.forEach(st => {
            const s = this._sceneShade(st.shadeId);
            if (!s) return;
            st.mode = s.tiltType === 3 ? 'tiltonly' : 'position';
            st.pos = this._sceneFlip(s, s.position);
            st.tilt = s.tiltType ? this._sceneFlip(s, s.tiltPosition || 0) : -1;
        });
        this.renderSceneSteps();
    }
    saveScene() {
        const g = get, sId = g('spanSceneId').innerText, id = parseInt(sId, 10), isNew = isNaN(id);
        const obj = ui.fromElement(g('somfyScene'));
        if (!obj.name || obj.name.length > 20) return ui.fieldError('fldSceneName', tr('ERR_SCENE_NAME_INVALID'));
        obj.steps = this._scnSteps;
        if (!isNew) obj.id = id;
        putJSONSync(isNew ? '/addScene' : '/saveScene', obj, (err, scene) => {
            if (err) return ui.serviceError(err);
            ui.toast(tr(isNew ? 'MSG_ADD_SUCCESS' : 'MSG_SAVE_SUCCESS'));
            clearDirty();
            this._scnSaveBar.update([]);
            this.updateSceneList(() => this.openEditScene(scene.id));
        });
    }

    openSceneAddPanel() {
        const inScene = new Set(this._scnSteps.map(st => st.shadeId));
        const rows = _rooms.slice(1).concat([_rooms[0]]).map(r => {
            const list = (this.shades || []).filter(s => (s.roomId || 0) === r.roomId);
            if (!list.length) return '';
            return `<div class="scene-add-room">${escHtml(r.roomId ? r.name : tr('NO_ROOM'))}</div>` + list.map(s => {
                const isIn = inScene.has(s.shadeId);
                return `<label class="scene-add-row${isIn ? ' is-in' : ''}"><span class="scene-step-icon"><svg><use href="#${this._sceneIcon(s)}"></use></svg></span>
                <span class="scene-step-txt"><b>${escHtml(s.name)}</b><small>${isIn ? tr('SCENE_IN') : escHtml(this.shadeStateText(s))}</small></span>
                <input type="checkbox" value="${s.shadeId}"${isIn ? ' checked disabled' : ''}></label>`;
            }).join('');
        }).join('');
        const div = document.createElement('div');
        div.className = 'modal-overlay is-panel';
        div.innerHTML = `<div class="message-content scene-add">${panelHead({ icon: 'svg-scene', obj: 'scene', title: tr('BT_ADD_DEVICES'), desc: tr('SCENE_ADD_DESC'), close: true })}
            <div class="side-panel-body"><div class="scene-add-list">${rows}</div></div>
            <div class="side-panel-foot"><div class="genmod-foot-btns"><button type="button" class="gen-btn" data-cancel>${tr('BT_CANCEL')}</button><button type="button" class="gen-btn gen-btn-primary" data-add disabled></button></div></div></div>`;
        const addBtn = div.querySelector('[data-add]');
        const picked = () => Array.from(div.querySelectorAll('input:checked:not(:disabled)')).map(x => parseInt(x.value, 10));
        const sync = () => { const n = picked().length; addBtn.disabled = !n; addBtn.textContent = n ? tr('BT_ADD_N').replace('{n}', n) : tr('BT_ADD'); };
        div.addEventListener('change', sync);
        div.querySelector('[data-cancel]').onclick = () => requestCloseOverlay(div);
        addBtn.addEventListener('click', () => {
            picked().forEach(id => {
                const s = this._sceneShade(id);
                this._scnSteps.push({ shadeId: id, mode: s.tiltType === 3 ? 'tiltonly' : 'position', pos: this._sceneFlip(s, s.position), tilt: s.tiltType ? this._sceneFlip(s, s.tiltPosition || 0) : -1 });
            });
            requestCloseOverlay(div);
            this.renderSceneSteps();
        });
        sync();
        shOverlay(div);
    }
}
for (const k of Object.getOwnPropertyNames(_SomfyScene.prototype)) {
    if (k !== 'constructor') Somfy.prototype[k] = _SomfyScene.prototype[k];
}
