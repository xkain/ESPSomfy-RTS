// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS

// =========================================================================
// SCHEDULES
// =========================================================================
// These methods are copied onto Somfy.prototype at the end of this file. Prototype lookup is
// dynamic, so the load order against `var somfy = new Somfy()` (70-somfy.js) does not matter.
class _SomfySchedule {
    updateScheduleList(cb) {
        getJSONSync('/schedules', (err, schedules) => {
            if (err) {
                logger.error('Failed to load schedules:', err);
                ui.serviceError(err);
            }
            else this.setScheduleList(schedules);
            if (typeof cb === 'function') cb();
        });
    }
    // Rules with the same target and days form one schedule: the grouping is derived, nothing
    // extra is stored. Changing target or days therefore moves a rule to another group.
    groupKeyOf(sc) {
        if (!sc) return '';
        return `${sc.targetType === 'group' ? 'g' : sc.targetType === 'scene' ? 'c' : 's'}${sc.targetId}-${sc.dayMask || 0}`;
    }
    _groupSchedules(list) {
        const byKey = new Map();
        (list || []).forEach(sc => {
            const key = this.groupKeyOf(sc);
            let group = byKey.get(key);
            if (!group) {
                group = {
                    key: key,
                    targetType: sc.targetType,
                    targetId: sc.targetId,
                    dayMask: sc.dayMask || 0,
                    name: '',
                    enabled: false,
                    steps: []
                };
                byKey.set(key, group);
            }
            group.steps.push(sc);
        });
        const groups = Array.from(byKey.values());
        groups.forEach(group => {
            group.steps = this._sortSchedulesByEffectiveTime(group.steps);
            group.name = (group.steps[0] && group.steps[0].sc.name) || '';
            group.enabled = group.steps.some(step => makeBool(step.sc.enabled));
        });
        groups.sort((a, b) => {
            const ea = a.steps[0] ? (a.steps[0].effectiveMinutes ?? 9999) : 9999;
            const eb = b.steps[0] ? (b.steps[0].effectiveMinutes ?? 9999) : 9999;
            return ea - eb;
        });
        return groups;
    }
    getScheduleGroup(key) {
        return this._groupSchedules(this.schedules).find(group => group.key === key) || null;
    }
    _sunTimesToday() {
        const geo = (typeof general !== 'undefined' && general._geoSettings) || {};
        const hasGeo = typeof geo.geoLat === 'number' && geo.geoLat >= -90 && geo.geoLat <= 90;
        return hasGeo ? computeSunUtcMinutes(geo.geoLat, geo.geoLon, new Date()) : null;
    }
    // null = no time TODAY: sun rule without a configured location, or polar day/night. The
    // firmware skips the rule then (ScheduleController::_getEffectiveTime); the UI sorts it last.
    _effectiveMinutesOf(sc, sunTimes) {
        if (sc.timeRef === 'sunrise' || sc.timeRef === 'sunset') {
            const baseUtc = sunTimes ? (sc.timeRef === 'sunrise' ? sunTimes.sunriseUtcMinutes : sunTimes.sunsetUtcMinutes) : null;
            const baseLocal = baseUtc !== null ? sunUtcMinutesToLocal(baseUtc) : null;
            return baseLocal !== null ? baseLocal + (sc.sunOffset || 0) : null;
        }
        return sc.hour * 60 + sc.minute;
    }
    // Sorts by EFFECTIVE time (local minutes, sun offset applied), not raw hour/minute: for a sun
    // rule those two fields are unused by the firmware (Schedule.cpp::checkSchedules).
    _sortSchedulesByEffectiveTime(list) {
        const sunTimes = this._sunTimesToday();
        const withEffective = list.map(sc => ({ sc, effectiveMinutes: this._effectiveMinutesOf(sc, sunTimes) }));
        withEffective.sort((a, b) => (a.effectiveMinutes ?? 9999) - (b.effectiveMinutes ?? 9999));
        return withEffective;
    }
    // Same icon as the target's type (shadeTypes[].indic), as on the device and group cards.
    _scheduleTargetIcon(group) {
        if (group.targetType === 'group') return '#svg-group';
        if (group.targetType === 'scene') return '#svg-scene';
        const shade = (this.shades || []).find(s => s.shadeId === group.targetId);
        const st = shade ? this.shadeTypes.find(x => x.type === shade.shadeType) : null;
        return `#${st ? st.indic : 'svg-indicShutter'}`;
    }
    _scheduleTriggerInfoHtml(sc) {
        if (sc.timeRef !== 'sunrise' && sc.timeRef !== 'sunset') return tr('SCHEDULE_TIME_REF_CLOCK');
        const isRise = sc.timeRef === 'sunrise';
        const phaseLabel = tr(isRise ? 'SCHEDULE_TIME_REF_SUNRISE' : 'SCHEDULE_TIME_REF_SUNSET');
        const offset = sc.sunOffset || 0;
        const offsetSuffix = offset !== 0 ? ` (${offset > 0 ? '+' : ''}${offset}m)` : '';
        const iconHref = isRise ? '#indic-sun' : '#svg-night';
        return `<svg class="schedule-trigger-icon"><use href="${iconHref}"></use></svg>${phaseLabel}${offsetSuffix}`;
    }
    // Same Open/Close thresholds as setPosChoice in ScheduleHourOverlay: both must name a position
    // the same way.
    _scheduleActionText(sc) {
        if (sc.targetType === 'scene') return tr('SCENE_LABEL');
        if (sc.positionMode === 'my') return 'MY';
        if (sc.positionMode === 'tiltonly') return `${sc.targetTilt}%`;
        if (sc.targetPos === 0) return tr('BT_OPEN');
        if (sc.targetPos === 100) return tr('BT_CLOSE');
        if (this._scheduleIsSlots(sc)) return tr('VR_SLOTS');
        return `${sc.targetPos}%`;
    }
    // 99 % opens the slots (coverCtl.hasSlots). A group offers them as soon as one member has them.
    _scheduleHasSlots(type, id) {
        const grp = type === 'group' ? (this.groups || []).find(g => g.groupId === id) : null;
        const ids = type === 'shade' ? [id] : ((grp && grp.linkedShades) || []).map(s => s.shadeId);
        return (this.shades || []).some(s => ids.includes(s.shadeId) && coverCtl.hasSlots(s));
    }
    _scheduleIsSlots(sc) {
        return sc.targetPos === 99 && this._scheduleHasSlots(sc.targetType, sc.targetId);
    }
    _buildScheduleTooltipHtml(targetType, targetId) {
        const titleHtml = `<div class="schedule-popover-title">${tr('SUBTAB_SCHEDULES')}</div>`;
        const list = (this.schedules || []).filter(sc => sc.targetType === targetType && sc.targetId === targetId);
        if (list.length === 0) {
            return `${titleHtml}<div class="schedule-popover-empty">${tr('EMPTY_SCHEDULE_TITLE')}</div>`;
        }
        const rowsHtml = this._sortSchedulesByEffectiveTime(list).map(({ sc, effectiveMinutes }) => {
            const { main: timeMain, ampm } = formatMinutesOfDay(effectiveMinutes);
            const daysHtml = SCHEDULE_DAY_DEFS.map(d => {
                const active = (sc.dayMask & d.bit) !== 0;
                return `<span${active ? ' class="active"' : ''}>${tr(d.key).charAt(0)}</span>`;
            }).join('');
            return `<div class="schedule-popover-row${sc.enabled ? '' : ' is-off'}">
            <span class="schedule-popover-time">${timeMain}${ampm ? `<span class="ampm">${ampm}</span>` : ''}${this._scheduleTriggerBadgeHtml(sc)}</span>
            <span class="schedule-popover-days">${daysHtml}</span>
            <span class="schedule-popover-pos">${this._scheduleActionText(sc)}</span>
            </div>`;
        }).join('');
        return `${titleHtml}${rowsHtml}`;
    }
    // Nested in .schedule-popover-time and absolutely positioned (CSS) rather than a flex child,
    // so the days column never shifts whether the icon is there or not.
    _scheduleTriggerBadgeHtml(sc) {
        if (sc.timeRef !== 'sunrise' && sc.timeRef !== 'sunset') return '';
        const iconHref = sc.timeRef === 'sunrise' ? '#indic-sun' : '#svg-night';
        return `<svg class="schedule-popover-trigger-icon"><use href="${iconHref}"></use></svg>`;
    }
    // Called after loading schedules (setScheduleList) and cards (setShadesList/setGroupsList):
    // their order is not guaranteed at startup (loadSomfy), so each one resyncs on its own.
    _syncScheduleIndicators() {
        if (typeof this.refreshCardSheet === 'function') {
            this.refreshCardSheet('shade');
            this.refreshCardSheet('group');
        }
    }
    renderScheduleBadges(containerId, targetType, targetId) {
        const container = get(containerId);
        if (!container) return;

        const list = (this.schedules || []).filter(sc => sc.targetType === targetType && sc.targetId === targetId);
        // Global quota (SOMFY_MAX_SCHEDULES), shared by every target.
        const max = this.maxSchedules || 30, left = Math.max(0, max - (this.schedules || []).length);
        container.innerHTML = `<button type="button" class="cfg-tile cfg-tile-add" onclick="somfy.openAddScheduleInline('${targetType}', ${targetId});"${left ? '' : ' disabled'}><svg><use href="#svg-add"></use></svg><span>${tr('SCHEDULE_ADD')}</span><small id="${{ group: 'spanScheduleSlotsGroup', scene: 'spanScheduleSlotsScene' }[targetType] || 'spanScheduleSlotsShade'}">${tr('SCHEDULE_SLOTS_REMAINING').replace('{n}', left)}</small></button>`
            + this._groupSchedules(list).map(g => this.scheduleTileHtml(g, 'openEditScheduleGroupInline')).join('');
    }
    refreshOpenTargetScheduleBadges() {
        const shadeForm = get('somfyShade');
        if (shadeForm && shadeForm.style.display !== 'none') {
            const shadeId = parseInt(get('spanShadeId').innerText, 10);
            if (!isNaN(shadeId)) {
                this.renderScheduleBadges('divShadeScheduleBadges', 'shade', shadeId);
                if (this._shdData && this._shdData.shadeId === shadeId) this.renderShadeSummary(this._shdData);
            }
        }
        const groupForm = get('somfyGroup');
        if (groupForm && groupForm.style.display !== 'none') {
            const groupId = parseInt(get('spanGroupId').innerText, 10);
            if (!isNaN(groupId)) this.renderScheduleBadges('divGroupScheduleBadges', 'group', groupId);
        }
        const sceneForm = get('somfyScene');
        if (sceneForm && sceneForm.style.display !== 'none') {
            const sceneId = parseInt(get('spanSceneId').innerText, 10);
            if (!isNaN(sceneId)) this.renderScheduleBadges('divSceneScheduleBadges', 'scene', sceneId);
        }
    }
    scheduleGroupLabel(group) {
        if (!group) return '';
        if (group.name) return group.name;
        return `${this.scheduleGroupTimesText(group)} - ${this.scheduleTargetName(group)}`;
    }
    scheduleTargetName(sc) {
        if (!sc) return '';
        if (sc.targetType === 'group') {
            const grp = (this.groups || []).find(x => x.groupId === sc.targetId);
            return grp ? grp.name : `${tr('SUBTAB_GROUPS')} #${sc.targetId}`;
        }
        if (sc.targetType === 'scene') {
            const scn = (this.scenes || []).find(x => x.id === sc.targetId);
            return scn ? scn.name : `${tr('SUBTAB_SCENES')} #${sc.targetId}`;
        }
        const shd = (this.shades || []).find(x => x.shadeId === sc.targetId);
        return shd ? shd.name : `${tr('SUBTAB_DEVICES')} #${sc.targetId}`;
    }
    setScheduleList(schedules) {
        this.schedules = schedules || [];
        this.renderCfgPage('schedule');
        this._syncScheduleIndicators();
    }
    scheduleTileHtml(group, openFn = 'openEditScheduleGroup', withTarget = false) {
        const key = group.key;
        const steps = group.steps.length > 2 ? group.steps.slice(0, 1) : group.steps;
        const hours = steps.map(({ sc, effectiveMinutes }) => {
            const t = formatMinutesOfDay(effectiveMinutes);
            const tilt = this._scheduleTiltSuffix(sc, true);
            const paused = group.enabled && !makeBool(sc.enabled) ? `<span class="schedule-badge-off">${tr('DISABLED_F')}</span>` : '';
            return `<div class="sched-tile-hour">
            <svg><use href="${this._scheduleHourIcon(sc)}"></use></svg>
            <span class="sched-tile-time">${t.main}${t.ampm ? `<span class="ampm">${t.ampm}</span>` : ''}</span>
            <span class="sched-tile-act"><b>${this._scheduleActionMain(sc)}${tilt ? ` · ${tilt}` : ''}</b><small>${this._scheduleTriggerInfoHtml(sc)}</small></span>
            ${paused}
            </div>`;
        }).join('') + (group.steps.length > 2 ? `<div class="sched-tile-hour sched-tile-more"><svg><use href="#svg-add"></use></svg><span>${tr('SCHEDULE_MORE_HOURS').replace('{n}', group.steps.length - 1)}</span></div>` : '');
        const days = SCHEDULE_DAY_DEFS.map(d => `<span${(group.dayMask & d.bit) ? ' class="on"' : ''}>${tr(d.key).charAt(0)}</span>`).join('');
        const first = group.steps[0];
        const title = group.name || (first ? formatMinutesOfDay(first.effectiveMinutes).full : '');
        return `<div class="cfg-tile sched-tile${group.enabled ? '' : ' is-off'}" data-groupkey="${key}" onclick="somfy.${openFn}('${key}');">
        <div class="cfg-tile-top"><span class="cfg-tile-icon"><svg><use href="${this._scheduleTargetIcon(group)}"></use></svg></span>
        ${this.cfgTileMenu(`somfy.deleteScheduleGroup('${key}')`, `<div class="dropdown-item" onclick="this.parentElement.classList.remove('show'); somfy.toggleScheduleGroup('${key}', ${!group.enabled});"><svg><use href="#svg-${group.enabled ? 'stop' : 'play'}"></use></svg>${tr(group.enabled ? 'BT_PAUSE' : 'BT_RESUME')}</div>`)}</div>
        <div class="cfg-tile-name"><span class="name-text">${escHtml(title)}</span>
        <span class="sched-tile-meta">${withTarget ? `<span class="sched-tile-for">${escHtml(this.scheduleTargetName(group))}</span>` : ''}${group.enabled ? '' : `<span class="schedule-badge-off">${tr('DISABLED_F')}</span>`}</span></div>
        <div class="sched-tile-hours">${hours}</div>
        <div class="sched-tile-days">${days}</div>
        </div>`;
    }
    populateScheduleTargetSelect(selectedType, selectedId) {
        const sel = get('selScheduleTarget');
        if (!sel) return;
        sel.innerHTML = '';

        const shadeGrp = document.createElement('optgroup');
        shadeGrp.setAttribute('label', tr('SUBTAB_DEVICES'));
        (this.shades || []).forEach(s => {
            const opt = document.createElement('option');
            opt.value = `shade:${s.shadeId}`;
            opt.text = s.name;
            shadeGrp.appendChild(opt);
        });
        if (shadeGrp.children.length > 0) sel.appendChild(shadeGrp);

        const groupGrp = document.createElement('optgroup');
        groupGrp.setAttribute('label', tr('SUBTAB_GROUPS'));
        (this.groups || []).forEach(grp => {
            const opt = document.createElement('option');
            opt.value = `group:${grp.groupId}`;
            opt.text = grp.name;
            groupGrp.appendChild(opt);
        });
        if (groupGrp.children.length > 0) sel.appendChild(groupGrp);

        const sceneGrp = document.createElement('optgroup');
        sceneGrp.setAttribute('label', tr('SUBTAB_SCENES'));
        (this.scenes || []).forEach(scn => {
            const opt = document.createElement('option');
            opt.value = `scene:${scn.id}`;
            opt.text = scn.name;
            sceneGrp.appendChild(opt);
        });
        if (sceneGrp.children.length > 0) sel.appendChild(sceneGrp);

        if (selectedType && typeof selectedId !== 'undefined') sel.value = `${selectedType}:${selectedId}`;
    }
    // Without any device or group the save would only fail at the end (ERR_SCHEDULE_NO_TARGET), so
    // the add button explains instead of opening the editor; it stays enabled on purpose. An empty
    // group is still a valid target for the firmware.
    hasScheduleTarget() {
        return (this.shades || []).length > 0 || (this.groups || []).length > 0 || (this.scenes || []).length > 0;
    }
    // From the Schedules page: the target stays selectable.
    openEditScheduleGroup(key) {
        confirmDiscardChanges(() => this._openEditScheduleGroup(key, undefined, false));
    }
    // From a device/group form: skips confirmDiscardChanges on purpose, the parent form stays open
    // behind with its pending changes. The target is locked to that device/group.
    openAddScheduleInline(targetType, targetId) {
        if (isNaN(targetId)) return;
        this._openEditScheduleGroup(undefined, { targetType, targetId }, true);
    }
    // Same as openAddScheduleInline: locked target, parent isDirty kept.
    openEditScheduleGroupInline(key) {
        this._openEditScheduleGroup(key, undefined, true);
    }
    // `key` is a group key (groupKeyOf), not a rule id; it is also the URL segment
    // (#schedules/s3-127).
    _openEditScheduleGroup(key, presetTarget, lockedTarget, opts) {
        const isNew = typeof key === 'undefined';

        if (isNew && !presetTarget && !this.hasScheduleTarget()) {
            routeSetEditor('divSomfySchedules', null, { replace: true });
            return ui.infoMessage('SCHEDULE_NO_TARGET_TITLE', 'SCHEDULE_NO_TARGET_MSG');
        }

        // this.maxSchedules comes from /controller (loadSomfy); 30 until it resolves, matching the
        // default SOMFY_MAX_SCHEDULES - 2.
        if (isNew && this.schedules && this.schedules.length >= (this.maxSchedules || 30)) {
            routeSetEditor('divSomfySchedules', null, { replace: true });
            return ui.errorMessage(get('divSomfySettings'), tr('ERR_SCHEDULE_LIMIT_REACHED'));
        }

        if (isNew) {
            const targetType = (presetTarget && presetTarget.targetType) || ((this.shades || []).length ? 'shade' : 'group');
            let targetId = presetTarget ? presetTarget.targetId : undefined;
            if (typeof targetId === 'undefined') {
                const first = targetType === 'shade' ? (this.shades || [])[0] : (this.groups || [])[0];
                targetId = first ? (targetType === 'shade' ? first.shadeId : first.groupId) : undefined;
            }
            this.ScheduleOverlay({ key: undefined, name: '', targetType, targetId, dayMask: 0, steps: [] }, lockedTarget);
            return;
        }

        const group = this.getScheduleGroup(key);
        if (!group || group.steps.length === 0) {
            routeSetEditor('divSomfySchedules', null, { replace: true });
            return (opts && opts.silentError) ? undefined : ui.errorMessage(get('divSomfySettings'), tr('ERR_SCHEDULE_NOT_FOUND'));
        }
        this.ScheduleOverlay(group, lockedTarget);
    }
    shadeTypeSupportsMy(shadeType) {
        return !this.noMyShadeTypes.includes(shadeType);
    }

    // Working copy of a time slot: no value may live only in the DOM. No `id` = not yet in the
    // firmware.
    _defaultScheduleStep() {
        return {
            id: undefined, hour: 9, minute: 0, timeRef: 'clock', sunOffset: 0,
            positionMode: 'position', targetPos: 0, targetTilt: -1, retries: 0, enabled: true
        };
    }
    _scheduleStepModel(sc) {
        return {
            id: sc.id,
            hour: sc.hour || 0,
            minute: sc.minute || 0,
            timeRef: (sc.timeRef === 'sunrise' || sc.timeRef === 'sunset') ? sc.timeRef : 'clock',
            sunOffset: sc.sunOffset || 0,
            positionMode: sc.positionMode || 'position',
            targetPos: sc.targetPos || 0,
            targetTilt: (typeof sc.targetTilt === 'number') ? sc.targetTilt : -1,
            retries: sc.retries || 0,
            enabled: (typeof sc.enabled === 'undefined') ? true : makeBool(sc.enabled)
        };
    }
    // Longer than _scheduleActionText (compact list badge): used in the editor rows.
    _scheduleActionMain(step) {
        if (step.targetType === 'scene') return tr('BT_APPLY_SCENE');
        if (step.positionMode === 'my') return tr('SCHEDULE_POS_MY');
        if (step.positionMode === 'tiltonly') return `${tr('SCHEDULE_POS_TILT_ONLY')} ${step.targetTilt} %`;
        if (step.targetPos === 0) return tr('BT_OPEN');
        if (step.targetPos === 100) return tr('BT_CLOSE');
        if (this._scheduleIsSlots(step)) return tr('VR_SLOTS');
        return `${step.targetPos} %`;
    }
    // Tilt requested IN ADDITION to a position, kept as a separate fragment so it can wrap on
    // mobile. Empty for MY and tilt-only, where it is meaningless or already in the label.
    // `short` is for list tiles, where the full setting label takes a whole line on mobile.
    _scheduleTiltSuffix(step, short) {
        if (step.positionMode !== 'position' || !(step.targetTilt >= 0)) return '';
        if (short) return tr('SCHEDULE_TILT_SHORT').replace('{tilt}', step.targetTilt);
        return `${tr('SETMYPOS_TARGET_TILT_POS')} ${step.targetTilt} %`;
    }
    _scheduleHourActionLabel(step) {
        const suffix = this._scheduleTiltSuffix(step);
        return this._scheduleActionMain(step) + (suffix ? ` · ${suffix}` : '');
    }
    _scheduleHourIcon(step) {
        if (step.targetType === 'scene') return '#svg-scene';
        if (step.positionMode === 'my') return '#svg-my';
        if (step.positionMode === 'tiltonly') return '#svg-indicblind';
        if (step.targetPos === 0) return '#svg-up';
        if (step.targetPos === 100) return '#svg-down';
        if (this._scheduleIsSlots(step)) return '#svg-slots';
        return '#svg-target';
    }
    // No subject in the sentence: the target is already named at the top of the editor.
    _scheduleHourSummary(step, timeMain) {
        let key = 'SCHEDULE_HOUR_SUMMARY_POS';
        if (step.targetType === 'scene') key = 'SCHEDULE_HOUR_SUMMARY_SCENE';
        else if (step.positionMode === 'my') key = 'SCHEDULE_HOUR_SUMMARY_MY';
        else if (step.positionMode === 'tiltonly') key = 'SCHEDULE_HOUR_SUMMARY_TILT';
        else if (step.targetPos === 0) key = 'SCHEDULE_HOUR_SUMMARY_OPEN';
        else if (step.targetPos === 100) key = 'SCHEDULE_HOUR_SUMMARY_CLOSE';
        else if (this._scheduleIsSlots(step)) key = 'SCHEDULE_HOUR_SUMMARY_SLOTS';
        return tr(key)
            .replace('{pos}', step.targetPos)
            .replace('{tilt}', step.targetTilt)
            .replace('{time}', timeMain);
    }
    // The trash button only removes the slot from the model: nothing is sent before the schedule
    // itself is saved.
    _scheduleHourRowHtml(step, index, effectiveMinutes) {
        const t = formatMinutesOfDay(effectiveMinutes);
        const isSolar = (step.timeRef === 'sunrise' || step.timeRef === 'sunset');
        // The sun reference has its own span so it wraps as a whole on narrow screens.
        const summary = `<span>${this._scheduleHourSummary(step, t.full)}</span>`;
        const detail = isSolar
            ? `${summary}<span class="schedule-hour-trigger">· ${this._scheduleTriggerInfoHtml(step)}</span>`
            : summary;
        const offBadge = step.enabled ? '' : `<span class="schedule-badge-off">${tr('DISABLED_F')}</span>`;
        return `<div class="sw-hr schedule-hour-row${step.enabled ? '' : ' is-off'}" data-step="${index}">
        <span class="sw-hr-time">${t.main}${t.ampm ? `<span class="ampm">${t.ampm}</span>` : ''}</span>
        <span class="sw-hr-ico"><svg><use href="${this._scheduleHourIcon(step)}"></use></svg></span>
        <span class="sw-hr-t"><b>${this._scheduleHourActionLabel(step)}${offBadge}</b><small class="schedule-hour-time">${detail}</small></span>
        <button type="button" class="sw-hr-del" data-delete="1" aria-label="${escAttr(tr('BT_DELETE'))}"><svg><use href="#svg-trash"></use></svg></button>
        </div>`;
    }
    // Each time slot is edited in its own panel (ScheduleHourOverlay).
    ScheduleOverlay(group, lockedTarget) {
        if (get('divEditScheduleOverlay')) return;

        const isEdit = !!group.key;
        const titleKey = isEdit ? 'SCHEDULE_EDIT_TITLE' : 'SCHEDULE_CREATE_TITLE';
        const descKey = isEdit ? 'SCHEDULE_EDIT_DESC' : 'SCHEDULE_CREATE_DESC';
        const buttonText = isEdit ? tr('BT_SAVE') : tr('BT_CREATE');

        // Detached from this.schedules; it is the reference until saved. `removed` keeps the rule
        // ids to delete so saveSchedule() can build its diff. A NEW schedule starts with no slot,
        // rather than a prefilled one the user might save without looking at it.
        const model = {
            key: group.key,
            name: group.name || '',
            targetType: group.targetType || 'shade',
            targetId: group.targetId,
            dayMask: group.dayMask || 0,
            steps: (group.steps || []).map(({ sc }) => this._scheduleStepModel(sc)),
            removed: []
        };
        this._editScheduleModel = model;

        let div = document.createElement('div');
        div.id = 'divEditScheduleOverlay';
        div.className = 'modal-overlay genmod-overlay';
        div.setAttribute('data-groupkey', group.key || '');
        // Always set, even with a free target: saveSchedule() falls back on them when there is no
        // selector, and ScheduleHourOverlay reads the target here to pick the actions it offers.
        div.setAttribute('data-targettype', model.targetType);
        div.setAttribute('data-targetid', model.targetId);

        const dayBtn = (bit, key) => `<button type="button" class="schedule-day-btn" data-bit="${bit}" aria-label="${escAttr(tr(key))}" onclick="this.classList.toggle('active'); this.dispatchEvent(new Event('change', {bubbles:true}));">${tr(key).charAt(0)}</button>`;

        const targetBlock = lockedTarget
            ? `<div class="gen-field"><span class="gen-field-label">${tr('SCHEDULE_TARGET')}</span><div class="gen-input-box schedule-target-locked"><span class="gen-input">${escHtml(this.scheduleTargetName(model))}</span></div></div>`
            : `<div class="gen-field"><label class="gen-field-label" for="selScheduleTarget">${tr('SCHEDULE_TARGET')}</label><div class="gen-input-box dirty-target"><select id="selScheduleTarget" class="gen-input"></select></div></div>`;
        const max = this.maxSchedules || 30;
        div.innerHTML = `<div class="message-content genmod-window">${genModalShell({
            id: 'schedWin', icon: 'svg-schedule', skin: 'planning', titleKey, descKey, sectionKey: titleKey,
            stateKey: tr('SCHEDULE_TARGET'), stateValue: escHtml(this.scheduleTargetName(model)), hintKey: 'SCHEDULE_SLOTS_REMAINING', footId: 'schedWinFoot',
            sideExtra: `<span class="overlayHeader-state sw-off" style="display:none;">${tr('DISABLED_F')}</span>`,
            bodyHtml: `<input type="hidden" id="fldScheduleStepsDirty">
            <div class="gen-field-pair">
            ${targetBlock}
            <div class="gen-field"><label class="gen-field-label" for="fldScheduleName">${tr('NAME')}</label>
            <div class="gen-input-box dirty-target"><input id="fldScheduleName" class="gen-input" name="scheduleName" type="text" maxlength="20" placeholder="${tr('SCHEDULE_NAME_PHL')}"></div></div>
            </div>
            <div class="sw-sec"><span>${tr('SCHEDULE_DAYS')}</span></div>
            <div id="divScheduleDayPicker" class="sw-days dirty-target">
            ${dayBtn(2, 'SCHEDULE_MON')}${dayBtn(4, 'SCHEDULE_TUE')}${dayBtn(8, 'SCHEDULE_WED')}${dayBtn(16, 'SCHEDULE_THU')}${dayBtn(32, 'SCHEDULE_FRI')}${dayBtn(64, 'SCHEDULE_SAT')}${dayBtn(1, 'SCHEDULE_SUN')}
            <button type="button" id="btnScheduleAllDays" class="tw-link">${tr('BT_SELECT_ALL_DAYS')}</button>
            </div>
            <div class="sw-sec"><span>${tr('SCHEDULE_HOURS')}</span>
            <span class="gen-seg gen-seg-bool" title="${escAttr(tr('SCHEDULE_HOURS_ENABLE_ALL'))}"><input id="cbScheduleHoursEnabled" type="checkbox" aria-label="${escAttr(tr('SCHEDULE_HOURS_ENABLE_ALL'))}"><span class="gen-seg-yes" tr="BT_YES">${tr('BT_YES')}</span><span class="gen-seg-no" tr="BT_NO">${tr('BT_NO')}</span></span></div>
            <div class="sw-hours"><div id="divScheduleHourList" class="sw-hours"></div>
            <button type="button" class="sw-add" id="rowScheduleAddHour"><svg><use href="#svg-add"></use></svg><span>${tr('SCHEDULE_HOUR_ADD')}</span></button></div>`
        })}</div>`;
        div.querySelector('#schedWinFoot').innerHTML = `<button id="btnScheduleGoBack" class="gen-btn" type="button">${tr('BT_CLOSE')}</button>
        <button id="btnSaveSchedule" class="gen-btn gen-btn-primary" type="button"><span id="btnSaveScheduleText">${buttonText}</span></button>`;
        div.addEventListener('click', (e) => { if (e.target.closest('[data-genmod-close]')) requestCloseOverlay(div); });

        shOverlay(div);

        if (!lockedTarget) {
            div._onClosed = () => routeSetEditor('divSomfySchedules', null);
            routeSetEditor('divSomfySchedules', group.key || 'new', { label: isEdit ? this.scheduleGroupLabel(group) : tr('SCHEDULE_CREATE_TITLE') });
            this.populateScheduleTargetSelect(model.targetType, model.targetId);
            div.querySelector('#selScheduleTarget').addEventListener('change', (e) => {
                const [tType, tIdStr] = (e.target.value || '').split(':');
                div.setAttribute('data-targettype', tType);
                div.setAttribute('data-targetid', tIdStr);
                div.querySelector('#schedWinState .genmod-state-val').textContent =
                    this.scheduleTargetName({ targetType: tType, targetId: parseInt(tIdStr, 10) });
                renderHours();
            });
        }
        div.querySelector('#fldScheduleName').value = model.name;
        div.querySelectorAll('.schedule-day-btn').forEach(btn => {
            const bit = parseInt(btn.getAttribute('data-bit'), 10);
            btn.classList.toggle('active', (model.dayMask & bit) !== 0);
        });

        const listEl = div.querySelector('#divScheduleHourList');
        const dirtyFlag = div.querySelector('#fldScheduleStepsDirty');
        // Slot changes touch no field watched by watchDirty (they live in the model and a panel
        // that closes): this hidden marker lives in the shell and is cleared by clearDirty.
        const markStepsDirty = () => dirtyFlag.classList.add('is-dirty');

        const headerState = div.querySelector('.overlayHeader-state');
        const syncEnabledBadge = () => {
            headerState.style.display = (model.steps.length > 0 && model.steps.some(step => step.enabled)) ? 'none' : '';
        };
        // Master switch: REFLECTS the slots (on if any is enabled) and, when toggled, sets them all.
        const hoursSwitch = div.querySelector('#cbScheduleHoursEnabled');
        const syncHoursSwitch = () => {
            hoursSwitch.disabled = model.steps.length === 0;
            hoursSwitch.checked = model.steps.some(step => step.enabled);
        };
        hoursSwitch.addEventListener('change', () => {
            const on = hoursSwitch.checked;
            model.steps.forEach(step => { step.enabled = on; });
            markStepsDirty();
            renderHours();
        });
        // Sorted by today's EFFECTIVE time, like the lists.
        const renderHours = () => {
            const sunTimes = this._sunTimesToday();
            const ordered = model.steps
                .map((step, i) => ({ step: step, index: i, eff: this._effectiveMinutesOf(step, sunTimes) }))
                .sort((a, b) => (a.eff ?? 9999) - (b.eff ?? 9999));
            listEl.innerHTML = ordered.map(x => this._scheduleHourRowHtml(Object.assign({ targetType: div.getAttribute('data-targettype'), targetId: parseInt(div.getAttribute('data-targetid'), 10) }, x.step), x.index, x.eff)).join('');
            const used = (this.schedules || []).length - (group.steps || []).length + model.steps.length;
            div.querySelector('#schedWinHint').textContent = tr('SCHEDULE_SLOTS_REMAINING').replace('{n}', Math.max(0, max - used));
            syncEnabledBadge();
            syncHoursSwitch();
        };
        renderHours();

        listEl.addEventListener('click', (e) => {
            const row = e.target.closest('.schedule-hour-row');
            if (!row) return;
            const index = parseInt(row.getAttribute('data-step'), 10);
            if (e.target.closest('[data-delete]')) {
                const removed = model.steps.splice(index, 1)[0];
                if (removed && typeof removed.id !== 'undefined') model.removed.push(removed.id);
                markStepsDirty();
                renderHours();
                return;
            }
            this.ScheduleHourOverlay(index, lockedTarget, () => { markStepsDirty(); renderHours(); });
        });
        div.querySelector('#rowScheduleAddHour').onclick = () => {
            this.ScheduleHourOverlay(undefined, lockedTarget, () => { markStepsDirty(); renderHours(); });
        };

        watchDirty(div);

        // One `change` per button, for isDirty tracking.
        div.querySelector('#btnScheduleAllDays').onclick = () => {
            const dayBtns = div.querySelectorAll('.schedule-day-btn');
            const allActive = Array.from(dayBtns).every(b => b.classList.contains('active'));
            dayBtns.forEach(b => {
                b.classList.toggle('active', !allActive);
                b.dispatchEvent(new Event('change', { bubbles: true }));
            });
        };

        div.querySelector('#btnScheduleGoBack').onclick = () => requestCloseOverlay(div);
        div.querySelector('#btnSaveSchedule').onclick = () => this.saveSchedule(div);
    }
    // Writes only to this._editScheduleModel: the firmware is touched when the schedule is saved,
    // hence "Confirm" rather than a second "Save". No `index` = new slot.
    ScheduleHourOverlay(index, lockedTarget, onDone) {
        if (get('divEditScheduleHourOverlay')) return;
        const model = this._editScheduleModel;
        if (!model) return;
        const isNew = (typeof index !== 'number');
        const step = isNew ? this._defaultScheduleStep() : Object.assign({}, model.steps[index]);
        if (!step) return;

        const parent = get('divEditScheduleOverlay');
        const targetType = parent ? parent.getAttribute('data-targettype') : model.targetType;
        const targetId = parent ? parseInt(parent.getAttribute('data-targetid'), 10) : model.targetId;

        // geoLat=99 = location not configured (ConfigSettings.h); general._geoSettings is filled by
        // general.loadGeneral() at startup.
        const geo = (typeof general !== 'undefined' && general._geoSettings) || {};
        const hasGeo = typeof geo.geoLat === 'number' && geo.geoLat >= -90 && geo.geoLat <= 90;
        const sunTimes = hasGeo ? computeSunUtcMinutes(geo.geoLat, geo.geoLon, new Date()) : null;
        const sunRefSuffix = hasGeo ? '' : ` ${tr('SCHEDULE_SUN_NOT_CONFIGURED_SHORT')}`;

        let div = document.createElement('div');
        div.id = 'divEditScheduleHourOverlay';
        div.className = 'modal-overlay is-panel';
        div.innerHTML = `
        <div class="message-content sw-hour" id="divScheduleHourContent" role="dialog" aria-modal="true" aria-labelledby="swHourTitle">
        ${panelHead({ icon: 'svg-horloge', obj: 'planning', id: 'swHourTitle', title: tr(isNew ? 'SCHEDULE_HOUR_CREATE_TITLE' : 'SCHEDULE_HOUR_EDIT_TITLE'),
            desc: escHtml(get('fldScheduleName')?.value || model.name || '') })}
        <div class="side-panel-body">
        <div class="sw-sec"><span>${tr('SCHEDULE_TIME')}</span></div>
        <div class="gen-field-pair">
        <div class="gen-field"><label class="gen-field-label" for="selScheduleTimeRef">${tr('SCHEDULE_TIME_REF')}</label>
        <div class="gen-input-box dirty-target"><select id="selScheduleTimeRef" class="gen-input">
        <option value="clock">${tr('SCHEDULE_TIME_REF_CLOCK')}</option>
        <option value="sunrise">${tr('SCHEDULE_TIME_REF_OPT_SUNRISE')}${sunRefSuffix}</option>
        <option value="sunset">${tr('SCHEDULE_TIME_REF_OPT_SUNSET')}${sunRefSuffix}</option>
        </select></div></div>
        <div id="divScheduleClockTime" class="gen-field"><label class="gen-field-label" for="fldScheduleTime">${tr('SCHEDULE_TIME_REF_CLOCK')}</label>
        <div class="gen-input-box dirty-target"><input id="fldScheduleTime" class="gen-input" type="time"></div></div>
        </div>
        <p id="divScheduleSunGeoHint" class="gen-tile-desc is-warning" style="display:none;">${tr('SCHEDULE_SUN_NOT_CONFIGURED')}</p>
        <div id="divScheduleSunBlock" class="sw-col" style="display:none;">
        <p id="divScheduleSunTimeInfo" class="gen-tile-desc is-info"></p>
        <label class="gen-row dirty-target" for="cbScheduleSunOffsetEnabled"><span class="gen-row-text"><b>${tr('SCHEDULE_SUN_OFFSET_ENABLE')}</b></span>
        <span class="gen-seg gen-seg-bool"><input id="cbScheduleSunOffsetEnabled" type="checkbox"><span class="gen-seg-yes">${tr('BT_YES')}</span><span class="gen-seg-no">${tr('BT_NO')}</span></span></label>
        <div id="divScheduleSunOffsetBlock" class="sw-col" style="display:none;">
        <div class="schedule-sun-offset-row">
        <div class="slider-wrapper schedule-sun-offset-slider dirty-target">
        <div class="slider-progress"><div class="slider-thumb-line"></div></div>
        <input id="slidScheduleSunOffset" class="md3-range-input" type="range" min="-720" max="720" step="1" value="0">
        </div>
        <div class="gen-input-box schedule-sun-offset-field dirty-target">
        <input id="inputScheduleSunOffset" class="gen-input schedule-sun-offset-number" type="number" min="-720" max="720" step="1" value="0">
        <span class="gen-input-unit">${tr('SCHEDULE_SUN_OFFSET_UNIT')}</span>
        </div>
        </div>
        <p id="divScheduleSunOffsetSummary" class="gen-tile-desc"></p>
        </div>
        </div>
        <p class="gen-tile-desc is-info sw-scene-only">${tr('SCHEDULE_SCENE_NOTE')}</p>
        <div class="sw-sec sw-not-scene"><span>${tr('IS_POSITION')}</span></div>
        <div class="schedule-position-quick sw-chips sw-not-scene">
        <button type="button" id="btnSchedulePosOpen" class="schedule-quickpos-btn"><svg><use href="#svg-up"></use></svg><span>${tr('BT_OPEN')}</span></button>
        <button type="button" id="btnSchedulePosClose" class="schedule-quickpos-btn"><svg><use href="#svg-down"></use></svg><span>${tr('BT_CLOSE')}</span></button>
        <button type="button" id="btnSchedulePosSlots" class="schedule-quickpos-btn" style="display:none;"><svg><use href="#svg-slots"></use></svg><span>${tr('VR_SLOTS')}</span></button>
        <button type="button" id="btnSchedulePosCustom" class="schedule-quickpos-btn"><svg><use href="#svg-target"></use></svg><span>${tr('SCHEDULE_POS_CUSTOM')}</span></button>
        <button type="button" id="btnSchedulePosTiltOnly" class="schedule-quickpos-btn" style="display:none;"><svg><use href="#svg-indicblind"></use></svg><span>${tr('SCHEDULE_POS_TILT_ONLY')}</span></button>
        <button type="button" id="btnSchedulePosMy" class="schedule-quickpos-btn"><svg><use href="#svg-my"></use></svg><span>${tr('SCHEDULE_POS_MY')}</span></button>
        </div>
        <p id="divScheduleMyGroupNote" class="gen-tile-desc is-warning schedule-my-note sw-not-scene" style="display:none;"></p>
        <input type="hidden" id="fldSchedulePositionMode" value="position">
        <div id="divScheduleSliderGroup" class="sw-col sw-not-scene">
        <div class="sw-slh"><span class="gen-field-label">${tr('SETMYPOS_TARGET_POS')}</span><b><span id="spanScheduleTargetPos">0</span> %</b></div>
        <div class="slider-wrapper">
        <div class="slider-progress"><div class="slider-thumb-line"></div></div>
        <input id="slidScheduleTargetPos" class="md3-range-input" type="range" min="0" max="100" step="1" value="0" oninput="syncSliderProgress(this); get('spanScheduleTargetPos').innerText = this.value;">
        </div>
        </div>
        <div id="divScheduleTiltSliderGroup" class="sw-col sw-not-scene" style="display:none;">
        <div class="sw-slh"><span class="gen-field-label">${tr('SETMYPOS_TARGET_TILT_POS')}</span><b><span id="spanScheduleTargetTilt">0</span> %</b></div>
        <div class="slider-wrapper tilt-slider">
        <div class="slider-progress"><div class="slider-thumb-line"></div></div>
        <input id="slidScheduleTargetTilt" class="md3-range-input" type="range" min="0" max="100" step="1" value="0" oninput="syncSliderProgress(this); get('spanScheduleTargetTilt').innerText = this.value;">
        </div>
        </div>
        <div class="sw-sec"><span>${tr('OPTION')}</span></div>
        <div id="divScheduleRetries" class="gen-field sw-not-scene"><label class="gen-field-label" for="selScheduleRetries">${tr('REPEAT_COMMANDS')}</label>
        <div class="gen-input-box dirty-target"><select id="selScheduleRetries" class="gen-input">
        ${[0,1,2,3,4,5,6,7,8,9,10].map(n => `<option value="${n}">${tr(n === 0 ? 'OPT_NO_REPEAT' : 'OPT_' + n + 'TIME')}</option>`).join('')}
        </select></div></div>
        <label class="gen-row dirty-target" for="cbScheduleEnabled"><span class="gen-row-text"><b>${tr('SCHEDULE_HOUR_ENABLED')}</b><span>${tr('SCHEDULE_ENABLED_DESC')}</span></span>
        <span class="gen-seg gen-seg-bool"><input id="cbScheduleEnabled" type="checkbox" checked><span class="gen-seg-yes">${tr('BT_YES')}</span><span class="gen-seg-no">${tr('BT_NO')}</span></span></label>
        </div>
        <div class="side-panel-foot"><div class="genmod-foot-btns">
        <button id="btnScheduleHourCancel" class="gen-btn" type="button">${tr('BT_CANCEL')}</button>
        <button id="btnScheduleHourConfirm" class="gen-btn gen-btn-primary" type="button">${tr('BT_CONFIRM')}</button>
        </div></div>
        </div>`;

        div.classList.toggle('is-scene', targetType === 'scene');
        get('divContainer').appendChild(div);
        shOverlay(div);

        const clockRow = div.querySelector('#divScheduleClockTime');
        const sunBlock = div.querySelector('#divScheduleSunBlock');
        const sunTimeInfo = div.querySelector('#divScheduleSunTimeInfo');
        const sunGeoHint = div.querySelector('#divScheduleSunGeoHint');
        const offsetToggle = div.querySelector('#cbScheduleSunOffsetEnabled');
        const offsetBlock = div.querySelector('#divScheduleSunOffsetBlock');
        const offsetSlider = div.querySelector('#slidScheduleSunOffset');
        const offsetNumber = div.querySelector('#inputScheduleSunOffset');
        const offsetSummary = div.querySelector('#divScheduleSunOffsetSummary');
        const timeRefSelect = div.querySelector('#selScheduleTimeRef');

        timeRefSelect.value = step.timeRef;
        div.querySelector('#fldScheduleTime').value =
            `${step.hour.toString().padStart(2, '0')}:${step.minute.toString().padStart(2, '0')}`;
        offsetSlider.value = step.sunOffset;
        offsetNumber.value = step.sunOffset;
        offsetToggle.checked = step.sunOffset !== 0;
        syncSliderProgress(offsetSlider);

        const currentPhase = () => timeRefSelect.value === 'sunset' ? 'sunset' : 'sunrise';
        const updateSunTimeInfo = () => {
            if (!sunTimes) {
                sunTimeInfo.textContent = tr('SCHEDULE_SUN_NO_EVENT_TODAY');
            } else {
                const isRise = currentPhase() === 'sunrise';
                const utcMinutes = isRise ? sunTimes.sunriseUtcMinutes : sunTimes.sunsetUtcMinutes;
                const key = isRise ? 'SCHEDULE_SUN_TIME_SUNRISE_TODAY' : 'SCHEDULE_SUN_TIME_SUNSET_TODAY';
                sunTimeInfo.textContent = tr(key).replace('{time}', formatSunTime(utcMinutes));
            }
        };
        const updateOffsetSummary = () => {
            if (!sunTimes) { offsetSummary.textContent = ''; return; }
            const isRise = currentPhase() === 'sunrise';
            const phaseNoun = tr(isRise ? 'SCHEDULE_SUN_PHASE_SUNRISE_NOUN' : 'SCHEDULE_SUN_PHASE_SUNSET_NOUN');
            const baseUtc = isRise ? sunTimes.sunriseUtcMinutes : sunTimes.sunsetUtcMinutes;
            const minutes = parseInt(offsetNumber.value, 10) || 0;
            const resultTime = formatSunTime(baseUtc + minutes);
            let key = 'SCHEDULE_SUN_OFFSET_SUMMARY_NONE';
            if (minutes > 0) key = 'SCHEDULE_SUN_OFFSET_SUMMARY_AFTER';
            else if (minutes < 0) key = 'SCHEDULE_SUN_OFFSET_SUMMARY_BEFORE';
            offsetSummary.textContent = tr(key)
                .replace('{minutes}', Math.abs(minutes))
                .replace('{phase}', phaseNoun)
                .replace('{time}', resultTime);
        };
        const syncModeUI = () => {
            const isClock = timeRefSelect.value === 'clock';
            clockRow.style.display = isClock ? '' : 'none';
            sunBlock.style.display = (isClock || !hasGeo) ? 'none' : '';
            sunGeoHint.style.display = (isClock || hasGeo) ? 'none' : '';
            if (!isClock && hasGeo) { updateSunTimeInfo(); updateOffsetSummary(); }
        };
        const syncOffsetUI = () => {
            offsetBlock.style.display = offsetToggle.checked ? '' : 'none';
            if (!offsetToggle.checked) {
                offsetNumber.value = 0;
                offsetSlider.value = 0;
                syncSliderProgress(offsetSlider);
            }
            updateOffsetSummary();
        };
        syncModeUI();
        syncOffsetUI();
        timeRefSelect.addEventListener('change', syncModeUI);
        offsetToggle.addEventListener('change', syncOffsetUI);
        offsetSlider.addEventListener('input', () => {
            offsetNumber.value = offsetSlider.value;
            offsetNumber.dispatchEvent(new Event('change', { bubbles: true }));
            syncSliderProgress(offsetSlider);
            updateOffsetSummary();
        });
        offsetNumber.addEventListener('input', () => {
            let v = parseInt(offsetNumber.value, 10);
            if (isNaN(v)) return;
            v = Math.min(720, Math.max(-720, v));
            offsetSlider.value = v;
            offsetSlider.dispatchEvent(new Event('change', { bubbles: true }));
            syncSliderProgress(offsetSlider);
            updateOffsetSummary();
        });

        div.querySelector('#slidScheduleTargetPos').value = step.targetPos;
        div.querySelector('#spanScheduleTargetPos').innerText = step.targetPos;
        syncSliderProgress(div.querySelector('#slidScheduleTargetPos'));
        const initialTilt = step.targetTilt >= 0 ? step.targetTilt : 0;
        div.querySelector('#slidScheduleTargetTilt').value = initialTilt;
        div.querySelector('#spanScheduleTargetTilt').innerText = initialTilt;
        syncSliderProgress(div.querySelector('#slidScheduleTargetTilt'));

        div.querySelector('#cbScheduleEnabled').checked = step.enabled;
        div.querySelector('#selScheduleRetries').value = step.retries;

        // Three exclusive firmware modes: position (plus tilt if any), tilt only (height unchanged)
        // and MY (real RTS My command, follows later changes of the favourite position). Tilt only
        // and the tilt slider are offered only when the target supports tilt.
        let targetSupportsTilt = false;
        // In the UI the "position" mode splits into open (0 %), close (100 %), slots (99 %) and custom (slider):
        // posChoice carries that, #fldSchedulePositionMode is what the firmware gets.
        let posChoice = 'open';
        const isPositionChoice = c => c === 'open' || c === 'close' || c === 'slots' || c === 'custom';
        const posChoiceButtons = {
            open: '#btnSchedulePosOpen', close: '#btnSchedulePosClose', slots: '#btnSchedulePosSlots', custom: '#btnSchedulePosCustom',
            tiltonly: '#btnSchedulePosTiltOnly', my: '#btnSchedulePosMy'
        };
        const updateSliderVisibility = () => {
            // The tilt slider stays relevant for EVERY position choice on a tilting target.
            div.querySelector('#divScheduleSliderGroup').style.display = (posChoice === 'custom') ? '' : 'none';
            div.querySelector('#divScheduleTiltSliderGroup').style.display =
                (posChoice === 'tiltonly' || (isPositionChoice(posChoice) && targetSupportsTilt)) ? '' : 'none';
        };
        let groupMyIncompatible = false, groupTiltIncompatible = false, groupSlotsIncompatible = false;
        const updateIncompatibilityNote = () => {
            const mode = div.querySelector('#fldSchedulePositionMode').value;
            const note = div.querySelector('#divScheduleMyGroupNote');
            if (mode === 'my' && groupMyIncompatible) {
                note.innerText = tr('SCHEDULE_MY_GROUP_NOTE');
                note.style.display = '';
            } else if (mode === 'tiltonly' && groupTiltIncompatible) {
                note.innerText = tr('SCHEDULE_TILT_GROUP_NOTE');
                note.style.display = '';
            } else if (posChoice === 'slots' && groupSlotsIncompatible) {
                note.innerText = tr('SCHEDULE_SLOTS_GROUP_NOTE');
                note.style.display = '';
            } else {
                note.style.display = 'none';
            }
        };
        const setPosChoice = (choice, markDirty) => {
            posChoice = choice;
            const hidden = div.querySelector('#fldSchedulePositionMode');
            hidden.value = isPositionChoice(choice) ? 'position' : choice;
            Object.entries(posChoiceButtons).forEach(([key, sel]) => {
                div.querySelector(sel).classList.toggle('active', key === choice);
            });
            // The hidden slider stays the source of targetPos. 0 % = open, 100 % = closed.
            if (choice === 'open' || choice === 'close' || choice === 'slots') {
                const slider = div.querySelector('#slidScheduleTargetPos');
                slider.value = { open: 0, close: 100, slots: 99 }[choice];
                div.querySelector('#spanScheduleTargetPos').innerText = slider.value;
                syncSliderProgress(slider);
            }
            updateSliderVisibility();
            updateIncompatibilityNote();
            if (markDirty) hidden.dispatchEvent(new Event('change', { bubbles: true }));
        };
        // The firmware only stores positionMode + targetPos; open/close/custom are derived.
        setPosChoice(
            step.positionMode === 'my' ? 'my'
                : step.positionMode === 'tiltonly' ? 'tiltonly'
                    : step.targetPos === 100 ? 'close'
                        : (step.targetPos ? 'custom' : 'open'),
            false);

        // tilt_types::tiltonly: SomfyShade::moveToTarget forces pos = 100 and drives tilt ONLY, the
        // requested height is never sent, so only tilt-only (and MY) are offered.
        const TILT_TYPE_TILTONLY = 3;
        const positionBtns = ['open', 'close', 'custom'].map(k => div.querySelector(posChoiceButtons[k]));
        let supportsMy = true;
        let targetIsTiltOnly = false;
        let targetHasSlots = this._scheduleHasSlots(targetType, targetId);
        // Dry contacts have a state, not a percentage. Not applied to a GROUP even with only dry
        // contact members: SomfyGroup::moveToTarget delegates to each member, whose guard maps the
        // target to its binary state.
        let dryContact1 = false, dryContact2 = false;
        if (targetType === 'group') {
            const grp = (this.groups || []).find(g => g.groupId === targetId);
            const linked = (grp && grp.linkedShades) || [];
            // A free group sends My only to the members that have one.
            groupMyIncompatible = linked[groupSetup.isFree(grp) ? 'every' : 'some'](s => this.noMyShadeTypes.includes(s.shadeType));
            targetSupportsTilt = linked.some(ls => {
                const full = (this.shades || []).find(s => s.shadeId === ls.shadeId);
                return full && full.tiltType > 0;
            });
            groupTiltIncompatible = targetSupportsTilt && linked.some(ls => {
                const full = (this.shades || []).find(s => s.shadeId === ls.shadeId);
                return !full || !(full.tiltType > 0);
            });
            groupSlotsIncompatible = targetHasSlots && linked.some(ls => !this._scheduleHasSlots('shade', ls.shadeId));
            // A group is tilt-only only if ALL its members are.
            targetIsTiltOnly = linked.length > 0 && linked.every(ls => {
                const full = (this.shades || []).find(s => s.shadeId === ls.shadeId);
                return full && full.tiltType === TILT_TYPE_TILTONLY;
            });
        } else if (targetType !== 'scene') {
            let shadeType, tiltType;
            if (lockedTarget) {
                // Opened from the device form, which is shown behind: read its LIVE values, not
                // somfy.shades, which is only updated after an explicit save.
                const typeEl = get('selShadeType');
                if (typeEl) {
                    shadeType = parseInt(typeEl.value, 10);
                    const st = this.shadeTypes.find(x => x.type === shadeType);
                    const tiltEl = get('selTiltType');
                    tiltType = (st && st.tilt && tiltEl) ? parseInt(tiltEl.value, 10) : 0;
                }
            }
            if (typeof shadeType === 'undefined') {
                const shade = (this.shades || []).find(s => s.shadeId === targetId);
                shadeType = shade ? shade.shadeType : undefined;
                tiltType = shade ? shade.tiltType : 0;
            }
            supportsMy = (typeof shadeType === 'undefined') ? true : this.shadeTypeSupportsMy(shadeType);
            targetSupportsTilt = !!(tiltType > 0);
            targetIsTiltOnly = (tiltType === TILT_TYPE_TILTONLY);
            dryContact1 = (shadeType === 9);
            dryContact2 = (shadeType === 10);
            targetHasSlots = targetHasSlots && shadeType === 4 && !targetSupportsTilt;
        }
        const myBtn = div.querySelector('#btnSchedulePosMy');
        const tiltOnlyBtn = div.querySelector('#btnSchedulePosTiltOnly');
        // 1-button dry contact: a single pulse, carried by the `my` mode (ScheduleController sends
        // My, which SomfyDispatch toggles). A `position` mode would go through moveToTarget, whose
        // dry contact guard sends nothing when the state already matches. The MY button is
        // relabelled and forced visible, although supportsMy is false for this type.
        // 2-button dry contact: open/close relabelled off/on (0 % opens the relay, 100 % closes it).
        // Neither gets custom or the slider.
        const relabel = (btn, cle, icone) => {
            const span = btn.querySelector('span'), use = btn.querySelector('use');
            if (span) { span.setAttribute('tr', cle); span.innerText = tr(cle); }
            if (use && icone) use.setAttribute('href', icone);
        };
        if (dryContact1) {
            relabel(myBtn, 'VR_TOGGLE', '#svg-toggle');
            supportsMy = true;
            // A repeat would toggle it back.
            div.querySelector('#divScheduleRetries').style.display = 'none';
            div.querySelector('#selScheduleRetries').value = 0;
        }
        else if (dryContact2) {
            relabel(div.querySelector(posChoiceButtons.open), 'IS_OFF');
            relabel(div.querySelector(posChoiceButtons.close), 'IS_ON');
        }
        myBtn.style.display = supportsMy ? '' : 'none';
        myBtn.disabled = !supportsMy;
        tiltOnlyBtn.style.display = targetSupportsTilt ? '' : 'none';
        tiltOnlyBtn.disabled = !targetSupportsTilt;
        const slotsBtn = div.querySelector(posChoiceButtons.slots);
        slotsBtn.style.display = targetHasSlots ? '' : 'none';
        slotsBtn.disabled = !targetHasSlots;
        if (targetHasSlots && posChoice === 'custom' && step.targetPos === 99) setPosChoice('slots', false);
        positionBtns.forEach(btn => {
            const off = targetIsTiltOnly || dryContact1
                || (dryContact2 && btn === div.querySelector(posChoiceButtons.custom));
            btn.style.display = off ? 'none' : '';
            btn.disabled = off;
        });
        const choiceUnavailable = (!supportsMy && posChoice === 'my')
            || (!targetSupportsTilt && posChoice === 'tiltonly')
            || (targetIsTiltOnly && isPositionChoice(posChoice))
            || (dryContact1 && posChoice !== 'my')
            || (dryContact2 && (posChoice === 'my' || posChoice === 'custom'));
        // The target cannot do the saved choice: fall back to one it surely supports.
        if (choiceUnavailable) setPosChoice(dryContact1 ? 'my' : targetIsTiltOnly ? 'tiltonly' : 'open', false);
        else { updateSliderVisibility(); updateIncompatibilityNote(); }

        Object.entries(posChoiceButtons).forEach(([choice, sel]) => {
            div.querySelector(sel).onclick = () => setPosChoice(choice, true);
        });

        watchDirty(div);

        const readHour = () => {
            const [hourStr, minuteStr] = (div.querySelector('#fldScheduleTime').value || '00:00').split(':');
            step.hour = parseInt(hourStr, 10) || 0;
            step.minute = parseInt(minuteStr, 10) || 0;
            step.timeRef = timeRefSelect.value || 'clock';
            step.sunOffset = offsetToggle.checked ? (parseInt(offsetNumber.value, 10) || 0) : 0;
            step.positionMode = div.querySelector('#fldSchedulePositionMode').value || 'position';
            step.targetPos = parseInt(div.querySelector('#slidScheduleTargetPos').value, 10) || 0;
            // -1 = not applicable (Schedule.h): only keep a value when the tilt slider is visible
            // (in MY mode the command uses its own stored tilt).
            const tiltGroup = div.querySelector('#divScheduleTiltSliderGroup');
            step.targetTilt = (tiltGroup && tiltGroup.style.display !== 'none')
                ? parseInt(div.querySelector('#slidScheduleTargetTilt').value, 10)
                : -1;
            step.retries = parseInt(div.querySelector('#selScheduleRetries').value, 10) || 0;
            step.enabled = div.querySelector('#cbScheduleEnabled').checked;
            if (targetType === 'scene') Object.assign(step, { positionMode: 'position', targetPos: 0, targetTilt: -1, retries: 0 });
        };

        div.querySelector('#btnScheduleHourCancel').onclick = () => requestCloseOverlay(div);
        div.querySelector('#btnScheduleHourConfirm').onclick = () => {
            readHour();
            // Two slots with the same trigger would both run and the last would win (also checked
            // in saveSchedule()).
            const timeKeyOf = (s) => s.timeRef === 'clock' ? `c${s.hour}:${s.minute}` : `${s.timeRef}${s.sunOffset}`;
            const clash = model.steps.some((other, i) => i !== index && timeKeyOf(other) === timeKeyOf(step));
            if (clash) {
                const eff = this._effectiveMinutesOf(step, sunTimes);
                return ui.errorMessage(tr('ERR_SCHEDULE_HOUR_DUPLICATE').replace('{time}', formatMinutesOfDay(eff).full));
            }
            if (isNew) model.steps.push(step);
            else model.steps[index] = step;
            clearDirty(div);
            closeOverlay(div);
            if (typeof onDone === 'function') onDone();
        };
    }
    // The firmware only knows single rules, so saving is a diff: deletions kept during editing,
    // adds for slots without id, updates for the others. Name, days and target are rewritten on
    // every rule (they carry the group membership, see groupKeyOf).
    saveSchedule(overlayEl) {
        if (!overlayEl) overlayEl = get('divEditScheduleOverlay');
        if (!overlayEl) return;
        const model = this._editScheduleModel;
        if (!model) return;
        if (model.steps.length === 0) return ui.errorMessage(tr('ERR_SCHEDULE_NO_HOUR'));

        let dayMask = 0;
        overlayEl.querySelectorAll('.schedule-day-btn.active').forEach(btn => {
            dayMask |= parseInt(btn.getAttribute('data-bit'), 10);
        });

        // Locked target: no selector, use the data attributes set by ScheduleOverlay.
        const targetSel = overlayEl.querySelector('#selScheduleTarget');
        let targetType, targetId;
        if (targetSel) {
            const targetVal = targetSel.value || '';
            [targetType, targetId] = targetVal.split(':');
            targetId = parseInt(targetId, 10);
        } else {
            targetType = overlayEl.getAttribute('data-targettype');
            targetId = parseInt(overlayEl.getAttribute('data-targetid'), 10);
        }

        const checks = [
            [dayMask === 0, 'ERR_SCHEDULE_NO_DAYS'],
            [!targetType || isNaN(targetId), 'ERR_SCHEDULE_NO_TARGET']
        ];
        const error = checks.find(c => c[0]);
        if (error) return ui.errorMessage(tr(error[1]));

        model.name = overlayEl.querySelector('#fldScheduleName').value || '';
        model.dayMask = dayMask;
        model.targetType = targetType;
        model.targetId = targetId;

        // Same trigger twice: the firmware would run both (each rule has its own
        // lastTriggeredMinuteKey) and the last would win. Compares the DEFINITION, not today's
        // effective time: 18:03 and "sunset - 2 h" only coincide today.
        const timeKeyOf = (step) => step.timeRef === 'clock'
            ? `c${step.hour}:${step.minute}`
            : `${step.timeRef}${step.sunOffset}`;
        const seenTimes = new Set();
        const duplicate = model.steps.find(step => {
            const k = timeKeyOf(step);
            if (seenTimes.has(k)) return true;
            seenTimes.add(k);
            return false;
        });
        if (duplicate) {
            const eff = this._effectiveMinutesOf(duplicate, this._sunTimesToday());
            const label = formatMinutesOfDay(eff).full;
            return ui.errorMessage(tr('ERR_SCHEDULE_HOUR_DUPLICATE').replace('{time}', label));
        }

        // The quota counts SLOTS. The current schedule's rules are subtracted first, or growing an
        // existing schedule would always look over the limit.
        const groupRuleCount = model.key
            ? (this.schedules || []).filter(sc => this.groupKeyOf(sc) === model.key).length
            : 0;
        const totalAfter = (this.schedules || []).length - groupRuleCount + model.steps.length;
        if (totalAfter > (this.maxSchedules || 30)) return ui.errorMessage(tr('ERR_SCHEDULE_LIMIT_REACHED'));

        const bodyOf = (step) => ({
            name: model.name,
            dayMask: model.dayMask,
            hour: step.hour,
            minute: step.minute,
            targetType: model.targetType,
            targetId: model.targetId,
            targetPos: step.targetPos,
            targetTilt: step.targetTilt,
            positionMode: step.positionMode,
            enabled: step.enabled,
            retries: step.retries,
            timeRef: step.timeRef,
            sunOffset: step.sunOffset
        });
        // Unchanged rules are not rewritten: each /saveSchedule commits schedules.cfg to flash.
        const unchanged = (step, body) => {
            const cur = (this.schedules || []).find(x => x.id === step.id);
            if (!cur) return false;
            const curRef = (cur.timeRef === 'sunrise' || cur.timeRef === 'sunset') ? cur.timeRef : 'clock';
            return (cur.name || '') === body.name && (cur.dayMask || 0) === body.dayMask
                && (cur.hour || 0) === body.hour && (cur.minute || 0) === body.minute
                && cur.targetType === body.targetType && cur.targetId === body.targetId
                && (cur.targetPos || 0) === body.targetPos && cur.targetTilt === body.targetTilt
                && (cur.positionMode || 'position') === body.positionMode
                && makeBool(cur.enabled) === body.enabled && (cur.retries || 0) === body.retries
                && curRef === body.timeRef && (cur.sunOffset || 0) === body.sunOffset;
        };

        const ops = model.removed.map(id => ({ url: '/deleteSchedule', body: { id: id } }));
        model.steps.forEach(step => {
            const body = bodyOf(step);
            if (typeof step.id === 'undefined') ops.push({ url: '/addSchedule', body: body });
            else if (!unchanged(step, body)) ops.push({ url: '/saveSchedule', body: Object.assign({ id: step.id }, body) });
        });

        const isNew = !model.key;
        if (ops.length === 0) {
            clearDirty(overlayEl);
            closeOverlay(overlayEl);
            return;
        }
        const run = () => this._putSequence(ops, (err) => {
            if (err) {
                // Stopped halfway: reload so the screen shows the real firmware state.
                this.updateScheduleList(() => this.refreshOpenTargetScheduleBadges());
                return ui.serviceError(err);
            }
            ui.toast(tr(isNew ? 'MSG_ADD_SUCCESS' : 'MSG_SAVE_SUCCESS'));
            clearDirty(overlayEl);
            this.updateScheduleList(() => this.refreshOpenTargetScheduleBadges());
            closeOverlay(overlayEl);
        });

        // A new target or days moves the schedule to another key (groupKeyOf): if that key is taken
        // both schedules merge on the next load, so ask first.
        const newKey = this.groupKeyOf({ targetType: model.targetType, targetId: model.targetId, dayMask: model.dayMask });
        const existing = (newKey !== model.key) ? this.getScheduleGroup(newKey) : null;
        if (!existing) return run();
        ui.confirm({ title: tr('PROMPT_SCHEDULE_MERGE'), confirm: tr('BT_MERGE'),
            desc: `<p>${tr('PROMPT_SCHEDULE_MERGE_CONFIRM')
                .replace('{target}', this.scheduleTargetName(model))
                .replace('{n}', existing.steps.length + model.steps.length)}</p>` }).then(ok => { if (ok) run(); });
    }
    // One PUT at a time, stopping at the first error: each call writes a config file, parallel
    // calls would race. The caller must reload in every case, since a halfway stop leaves the
    // screen out of sync with the firmware.
    _putSequence(ops, done) {
        const next = (i) => {
            if (i >= ops.length) return done(null);
            putJSONSync(ops[i].url, ops[i].body, (err) => {
                if (err) return done(err);
                next(i + 1);
            });
        };
        next(0);
    }
    scheduleGroupTimesText(group) {
        return group.steps
            .map(({ effectiveMinutes }) => formatMinutesOfDay(effectiveMinutes).full)
            .join(' · ');
    }
    // Applied immediately, one request per slot to change. No confirmation: a second click undoes it.
    toggleScheduleGroup(key, enabled) {
        const group = this.getScheduleGroup(key);
        if (!group) return;
        const ops = group.steps
            .filter(({ sc }) => makeBool(sc.enabled) !== enabled)
            .map(({ sc }) => ({ url: '/saveSchedule', body: Object.assign({}, sc, { enabled: enabled }) }));
        if (ops.length === 0) return;
        this._putSequence(ops, (err) => {
            if (err) ui.serviceError(err);
            this.updateScheduleList(() => this.refreshOpenTargetScheduleBadges());
        });
    }
    async deleteScheduleGroup(key) {
        const group = this.getScheduleGroup(key);
        if (!group) return;
        const desc = `${this.scheduleGroupTimesText(group)} – ${this.scheduleTargetName(group)}`;
        if (!await ui.confirm({ level: 'danger', icon: 'svg-trash', title: tr('PROMPT_DELETE_SCHEDULE'), confirm: tr('BT_DELETE_SCHEDULE'),
            desc: `<p>${tr('PROMPT_DELETE_SCHEDULE_DESC').replace('{SCHEDULE_DESC}', desc)}</p>` })) return;
        const ops = group.steps.map(({ sc }) => ({ url: '/deleteSchedule', body: { id: sc.id } }));
        this._putSequence(ops, (err) => {
            if (err) ui.serviceError(err);
            this.updateScheduleList(() => this.refreshOpenTargetScheduleBadges());
        });
    }
}
for (const k of Object.getOwnPropertyNames(_SomfySchedule.prototype)) {
    if (k !== 'constructor') Somfy.prototype[k] = _SomfySchedule.prototype[k];
}
