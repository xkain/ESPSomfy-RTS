// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// =====================================================================
// SECTION: HOME (rooms, groups and devices on a single page)
// =====================================================================
// Fills #divRoomListContainer. The sheets stay in the Devices and Groups pages, which are not in
// the navigation: #shades and #groups without a sheet lead back here (see _activateGrpid).
const habitation = {
    q: '', todo: false, empty: false, kind: 'all', open: {}, keepKind: false, arrived: false, del: false, picked: new Set(),

    init() {
        const root = get('divRoomListContainer');
        if (!root || root._habInit) return;
        root._habInit = true;
        root.querySelector('.gen-search-input').addEventListener('input', (e) => { this.q = e.target.value; this.render(); });
        root.addEventListener('click', (e) => this.onClick(e));
        root.addEventListener('keydown', (e) => {
            if ((e.key === 'Enter' || e.key === ' ') && e.target.matches('[role="button"]')) { e.preventDefault(); e.target.click(); }
        });
        document.addEventListener('keydown', (e) => {
            if (e.key === 'Escape' && this.del && root.offsetParent && !document.querySelector('.modal-overlay:not(.overlay-exit)')) { this.del = false; this.render(); }
        });
    },
    // Arriving through #shades / #groups: the flat list of that kind, except when coming back from a
    // sheet opened from here, where the previous filter is restored.
    arrive(grpid) {
        if (!this.keepKind) this.kind = grpid === 'divSomfyGroups' ? 'group' : 'shade';
        this.keepKind = false;
        this.arrived = true;
    },
    // Filter read from the URL (#home/devices), except right after arrive(), which already set it.
    select(slug) {
        if (this.arrived) this.arrived = false;
        else this.kind = { rooms: 'room', groups: 'group', devices: 'shade' }[slug] || 'all';
        this.del = false;
        this.render();
    },

    model() {
        const shades = somfy.shades || [], groups = somfy.groups || [];
        const rooms = _rooms.filter(r => r.roomId !== 0).slice().sort((a, b) => a.sortOrder - b.sortOrder);
        const known = (id) => rooms.some(r => r.roomId === id);
        const ord = (a, b) => a.sortOrder - b.sortOrder;
        const todo = (s) => typeof shadeSetup !== 'undefined' && shadeSetup.missingSteps(s) > 0;
        const buckets = rooms.map(r => ({ kind: 'room', id: r.roomId, name: r.name, groups: groups.filter(g => g.roomId === r.roomId).sort(ord), shades: shades.filter(s => s.roomId === r.roomId).sort(ord) }));
        const og = groups.filter(g => !known(g.roomId)).sort(ord), os = shades.filter(s => !known(s.roomId)).sort(ord);
        // Groups without a room: often whole-house controls, first. Devices without a room: to be
        // sorted, last.
        if (og.length) buckets.unshift({ kind: 'house', id: 'house', name: tr('DASH_HOUSE_ALL'), groups: og, shades: [] });
        if (os.length) buckets.push({ kind: 'loose', id: 'loose', name: tr('HAB_LOOSE'), groups: [], shades: os });
        const free = { shade: Math.max(0, somfy.maxShades - 2 - shades.length), group: Math.max(0, somfy.maxGroups - 2 - groups.length), room: Math.max(0, somfy.maxRooms - 2 - rooms.length) };
        return { shades, groups, rooms, buckets, todo, free };
    },
    icon(s) { return (somfy.shadeTypes.find(t => t.type === s.shadeType) || { indic: 'svg-indicRoller' }).indic; },
    roomName(id) { const r = _rooms.find(x => x.roomId === id && id !== 0); return r ? r.name : ''; },
    members(g) { return (g.linkedShades || []).map(l => (somfy.shades || []).find(s => s.shadeId === l.shadeId)).filter(Boolean); },
    freeText(m, k) { return m.free[k] ? tr('HAB_FREE').replace('{N}', m.free[k]) : tr('HAB_FULL'); },

    render() {
        const root = get('divRoomListContainer');
        if (!root || !somfy.shades) return;
        this.init();
        routeSyncTab('divSomfyRooms', false);
        const m = this.model(), q = this.q.trim().toLowerCase();
        const sub = [tr('N_DEVICES').replace('{n}', m.shades.length), tr('N_GROUPS').replace('{n}', m.groups.length), m.rooms.length ? tr('N_ROOMS').replace('{n}', m.rooms.length) : ''].filter(Boolean).join(' · ');
        const subIcons = [['svg-indicShutter', m.shades.length, 'SUBTAB_DEVICES'], ['svg-group', m.groups.length, 'SUBTAB_GROUPS'], ['svg-navRoom', m.rooms.length, 'SUBTAB_ROOMS']]
            .filter(([, n], i) => n || i < 2).map(([ic, n, key]) => `<span title="${escAttr(tr(key))}"><svg><use href="#${ic}"></use></svg>${n}</span>`).join('');
        document.querySelectorAll('[data-hab-sub]').forEach(el => { el.innerHTML = subIcons; el.setAttribute('aria-label', sub); });
        sidebar.habSync();
        root.querySelector('.hab-full').innerHTML = [['shade', 'svg-indicShutter', 'SUBTAB_DEVICES'], ['group', 'svg-group', 'SUBTAB_GROUPS'], ['room', 'svg-navRoom', 'SUBTAB_ROOMS']]
            .filter(([k]) => !m.free[k]).map(([, ic, key]) => `<span><svg><use href="#${ic}"></use></svg>${tr(key)} · ${tr('HAB_COMPLETE')}</span>`).join('');
        const blank = !m.shades.length && !m.groups.length && !m.rooms.length;
        root.classList.toggle('is-blank', blank);
        if (blank) {
            root.querySelector('.hab-list').innerHTML = `<div class="hab-blank"><span class="hab-blank-icon"><svg><use href="#svg-indicShutter"></use></svg></span>
                <b>${tr('EMPTY_DEVICE_TITLE')}</b><span>${tr('EMPTY_DEVICE_DESC')}</span>
                <button type="button" class="gen-btn gen-btn-primary" data-new="shade"><svg><use href="#svg-add"></use></svg><span>${tr('BT_ADD_DEVICE')}</span></button>
                <span role="button" tabindex="0" class="hab-link" data-new="room">${tr('HAB_BLANK_ROOMS')}</span></div>`;
            return;
        }
        this.renderFilters(root, m);
        const match = (t) => !q || (t || '').toLowerCase().includes(q);
        const hitShade = (s) => match(s.name) || match(tr(somfy.shadeTypeKey(s.shadeType) || '')) || match(String(s.remoteAddress)) || match(this.roomName(s.roomId));
        const hitGroup = (g) => match(g.name) || somfy.groupMemberNames(g).some(match) || match(String(g.remoteAddress));
        const list = root.querySelector('.hab-list');
        const nomatch = `<div class="cfg-nomatch"><b>${tr('LIST_NOMATCH_TITLE')}</b><span>${tr('LIST_NOMATCH_DESC')}</span></div>`;
        const plain = !q && !this.todo && !this.empty;
        const add = (kind) => {
            const [cat, icon, key] = { room: ['piece', 'svg-navRoom', 'BT_ADD_ROOM'], group: ['groupe', 'svg-group', 'BT_ADD_GROUP'], shade: ['equipement', 'svg-indicShutter', 'BT_ADD_DEVICE'] }[kind];
            return `<div class="hab-adds-btn" role="button" tabindex="0" data-new="${kind}" style="--c: var(--cat-${cat})"${m.free[kind] ? '' : ' aria-disabled="true"'}><svg><use href="#${icon}"></use></svg><span>${tr(key)}</span></div>`;
        };
        // Kind filter: a flat A-to-Z list of that kind.
        if (this.kind !== 'all') {
            const az = (a, b) => (a.name || '').localeCompare(b.name || '', undefined, { sensitivity: 'base', numeric: true });
            let rows = '';
            if (this.kind === 'room') rows = m.rooms.filter(r => match(r.name)).sort(az).map(r => this.roomRow(r, m)).join('');
            else if (this.kind === 'group') rows = this.groupSections(m.groups.filter(hitGroup).sort(az));
            else rows = m.shades.filter(s => hitShade(s) && (!this.todo || m.todo(s))).sort(az).map(s => this.shadeRow(s, -1, m)).join('');
            const del = `<div class="hab-adds-btn hab-adds-del" role="button" tabindex="0" data-del aria-label="${escAttr(tr('BT_DELETE'))}" title="${escAttr(tr('BT_DELETE'))}"><svg><use href="#svg-trash"></use></svg><span>${tr('BT_DELETE')}</span></div>`;
            const adds = !plain || this.del ? '' : this.delItems().length ? `<div class="hab-adds is-pair">${add(this.kind)}${del}</div>` : `<div class="hab-adds">${add(this.kind)}</div>`;
            list.innerHTML = `${adds}<div class="hab-rows">${rows || nomatch}</div>${this.del ? this.delFoot() : ''}`;
            return;
        }
        const sections = m.buckets.map(b => {
            const hit = q && match(b.name);
            let shades = b.shades, groups = b.groups;
            if (this.todo) { shades = shades.filter(m.todo); groups = []; if (!shades.length) return ''; }
            if (this.empty && (b.kind !== 'room' || shades.length || groups.length)) return '';
            if (q && !hit) { shades = shades.filter(hitShade); groups = groups.filter(hitGroup); if (!shades.length && !groups.length) return ''; }
            return this.section(b, shades, groups, m, !plain);
        }).join('');
        const adds = !plain ? '' : `<div class="hab-adds"><div class="hab-adds-row">${add('shade')}${add('group')}${add('room')}</div></div>`;
        list.innerHTML = adds + (sections || nomatch);
    },
    renderFilters(root, m) {
        const nTodo = m.shades.filter(m.todo).length, nEmpty = m.rooms.filter(r => !m.shades.some(s => s.roomId === r.roomId) && !m.groups.some(g => g.roomId === r.roomId)).length;
        if (!nTodo) this.todo = false;
        if (!nEmpty) this.empty = false;
        const chip = (attr, on, label, n, cls = '') => `<button type="button" class="gen-filter${cls}${on ? ' on' : ''}" ${attr}><i class="gen-filter-dot"></i>${label}${n == null ? '' : `<span class="gen-filter-n">${n}</span>`}</button>`;
        const kinds = [['shade', 'svg-indicShutter', 'equipement', 'SUBTAB_DEVICES', m.shades.length], ['group', 'svg-group', 'groupe', 'SUBTAB_GROUPS', m.groups.length], ['room', 'svg-navRoom', 'piece', 'SUBTAB_ROOMS', m.rooms.length]]
            .map(([k, ic, cat, key, n]) => `<button type="button" class="hab-kind${this.kind === k ? ' on' : ''}" style="--c: var(--cat-${cat})" data-kind="${k}" aria-pressed="${this.kind === k}" aria-label="${escAttr(tr(key))} (${n})" title="${escAttr(tr(key))}"><svg><use href="#${ic}"></use></svg><b>${n}</b></button>`).join('');
        const anyOpen = m.buckets.some(b => this.open[b.id] === true);
        root.querySelector('.hab-filters').innerHTML = chip('data-filter="all"', this.kind === 'all' && !this.todo && !this.empty, tr('DASH_ALL'))
            + `<span class="hab-kinds" role="group">${kinds}</span>`
            + (nTodo && this.kind !== 'room' && this.kind !== 'group' ? chip('data-filter="todo"', this.todo, tr('LIST_FILTER_TODO'), nTodo, ' is-warn') : '')
            + (nEmpty && this.kind === 'all' ? chip('data-filter="empty"', this.empty, tr('LIST_FILTER_EMPTY'), nEmpty) : '')
            + (this.kind === 'all' && m.rooms.length ? `<span role="button" tabindex="0" class="hab-link" data-unfold="${anyOpen ? 0 : 1}">${tr(anyOpen ? 'HAB_FOLD_ALL' : 'HAB_UNFOLD_ALL')}</span>` : '');
    },

    // ---------- Rows ----------
    node(kind, id, name, icon, meta, opts = {}) {
        if (this.del && kind === this.kind) {
            const o = this.delItems().find(x => this.delId(x) === id), why = o ? this.delLock(o) : '';
            meta = [meta, why ? `<em class="hab-why">${why}</em>` : ''].filter(Boolean).join(' · ');
            return `<div class="hab-node is-pick${this.picked.has(id) ? ' on' : ''}${why ? ' is-locked' : ''}" role="button" tabindex="0" data-pick="${id}" aria-pressed="${this.picked.has(id)}"${why ? ' aria-disabled="true"' : ''}>
            <span class="hab-node-icon"${opts.cat ? ` style="--c: var(--cat-${opts.cat})"` : ''}><svg><use href="#${icon}"></use></svg></span>
            <span class="hab-node-text"><b>${escHtml(name)}</b>${meta ? `<small>${meta}</small>` : ''}</span>
            <span class="hab-pick-box"><svg><use href="#svg-check"></use></svg></span></div>`;
        }
        return `<div class="hab-node${meta ? '' : ' is-single'}" role="button" tabindex="0" data-kind="${kind}" data-open="${kind}:${id}"${opts.attr || ''}>
            <span class="hab-node-icon"${opts.cat ? ` style="--c: var(--cat-${opts.cat})"` : ''}><svg><use href="#${icon}"></use></svg>${opts.dot ? '<i class="hab-dot"></i>' : ''}</span>
            <span class="hab-node-text"><b>${escHtml(name)}</b>${meta ? `<small${opts.pills ? ' class="is-pills"' : ''}>${meta}</small>` : ''}</span>
            <svg class="hab-node-go"><use href="#svg-arrowRight"></use></svg></div>`;
    },
    // The room is shown only where no section already says it (sec = -1: flat list).
    shadeRow(s, sec, m) {
        const todo = m.todo(s);
        const where = sec === s.roomId ? '' : this.roomName(s.roomId) ? escHtml(this.roomName(s.roomId)) : sec === -1 ? tr('HAB_LOOSE_ONE') : '';
        return this.node('shade', s.shadeId, s.name, this.icon(s), [where, todo ? `<em class="hab-todo">${tr('LIST_FILTER_TODO')}</em>` : ''].filter(Boolean).join(' · '), { dot: todo });
    },
    // A group names what it controls, as pills: tapping one reveals the device.
    groupRow(g, sec) {
        const ms = this.members(g);
        const where = sec === -1 ? `<span class="hab-gp-text">${escHtml(this.roomName(g.roomId) || tr('DASH_HOUSE_ALL'))} ·</span>` : '';
        const pills = !ms.length
            ? `<span class="hab-gp-text">${tr('HAB_COMMANDS_NONE')}</span><span class="dord-badge hab-gpill is-more" role="button" tabindex="0" data-members="${g.groupId}"><svg><use href="#svg-add"></use></svg><span>${tr('HAB_CHOOSE_MEMBERS')}</span></span>`
            : `<span class="hab-gp-text">${tr('HAB_COMMANDS')}</span>${ms.slice(0, 6).map(s => `<span class="dord-badge hab-gpill" role="button" tabindex="0" data-find="${s.shadeId}" data-from="${g.groupId}"><svg><use href="#${this.icon(s)}"></use></svg><span>${escHtml(s.name)}</span></span>`).join('')}${ms.length > 6 ? `<span class="dord-badge hab-gpill is-more" role="button" tabindex="0" data-open="group:${g.groupId}"><span>+${ms.length - 6}</span></span>` : ''}`;
        const type = sec === -1 ? '' : `<span class="hab-gp-type${groupSetup.isFree(g) ? ' is-free' : ''}"><svg><use href="#${groupSetup.typeIcon(g)}"></use></svg>${groupSetup.typeName(g)}</span>`;
        return this.node('group', g.groupId, g.name, 'svg-group', type + where + pills, { pills: true, cat: 'groupe' });
    },
    groupSections(groups) {
        return [0, 1].map(groupType => {
            const gs = groups.filter(g => groupSetup.isFree(g) === !!groupType);
            return gs.length ? `<h3 class="hab-gp-head${groupType ? ' is-free' : ''}"><svg><use href="#${groupSetup.typeIcon({ groupType })}"></use></svg>${tr(groupType ? 'HAB_GROUPS_FREE' : 'HAB_GROUPS_PAIRED')}<span>${gs.length}</span></h3>${gs.map(g => this.groupRow(g, -1)).join('')}` : '';
        }).join('');
    },
    roomRow(r, m) {
        const meta = tr('LIST_ROOM_STATS').replace('{S}', m.shades.filter(s => s.roomId === r.roomId).length).replace('{G}', m.groups.filter(g => g.roomId === r.roomId).length);
        return this.node('room', r.roomId, r.name, 'svg-navRoom', meta, { cat: 'piece', attr: ` data-arrange="${r.roomId}"` }).replace(` data-open="room:${r.roomId}"`, '');
    },
    slot({ kinds, label = tr('HAB_ADD_HERE'), room = 0, arrange = 0, m }) {
        const off = (k) => m.free[k] ? '' : ' aria-disabled="true"';
        const head = `<span class="hab-node-icon"><svg><use href="#svg-add"></use></svg></span><span class="hab-node-text"><b>${label}</b>${kinds.length === 1 ? `<small>${this.freeText(m, kinds[0])}</small>` : ''}</span>`;
        if (kinds.length === 1) return `<div class="hab-node hab-slot" role="button" tabindex="0" data-new="${kinds[0]}" data-room="${room}"${off(kinds[0])}>${head}</div>`;
        return `<div class="overlayHeader-dropdown-container hab-slot-wrap"><div class="hab-node hab-slot" role="button" tabindex="0" data-menu="1">${head}</div>
            <div class="overlayHeader-dropdown-menu">
                <div class="dropdown-item" data-new="shade" data-room="${room}"${off('shade')}><svg><use href="#svg-indicShutter"></use></svg>${tr('BT_ADD_DEVICE')}<small>${this.freeText(m, 'shade')}</small></div>
                <div class="dropdown-item" data-new="group" data-room="${room}"${off('group')}><svg><use href="#svg-group"></use></svg>${tr('BT_ADD_GROUP')}<small>${this.freeText(m, 'group')}</small></div>
                ${arrange ? `<div class="dropdown-item" data-arrange="${arrange}"><svg><use href="#svg-list"></use></svg>${tr('HAB_ARRANGE_HERE')}</div>` : ''}
            </div></div>`;
    },
    section(b, shades, groups, m, forceOpen) {
        const open = forceOpen || this.open[b.id] === true;
        const isRoom = b.kind === 'room';
        const count = (b.kind === 'house' ? tr('N_GROUPS').replace('{n}', b.groups.length) + ' · ' + tr('HAB_HOUSE_SUB')
            : b.kind === 'loose' ? tr('N_DEVICES').replace('{n}', b.shades.length) + ' · ' + tr('HAB_LOOSE_SUB')
            : [b.groups.length ? tr('N_GROUPS').replace('{n}', b.groups.length) : '', b.shades.length ? tr('N_DEVICES').replace('{n}', b.shades.length) : ''].filter(Boolean).join(' · ') || tr('HAB_ROOM_EMPTY'));
        const nTodo = b.shades.filter(m.todo).length;
        const menu = isRoom ? `<div class="overlayHeader-dropdown-container hab-more"><button type="button" class="hab-icon-btn" data-menu="1" title="${escAttr(tr('OPTION'))}"><svg><use href="#svg-menuVertical"></use></svg></button>
            <div class="overlayHeader-dropdown-menu"><div class="dropdown-item" data-arrange="${b.id}"><svg><use href="#svg-list"></use></svg>${tr('HAB_ARRANGE')}</div>
            <div class="dropdown-item is-danger" data-delroom="${b.id}"><svg><use href="#svg-trash"></use></svg>${tr('BT_DELETE_ROOM')}</div></div></div>` : '';
        const items = [...b.groups.map(() => ['groupe', 'svg-group']), ...b.shades.map(s => ['equipement', this.icon(s)])];
        const peek = open ? '' : `<span class="hab-peek">${items.slice(0, 3).map(([cat, ic]) => `<span style="--c: var(--cat-${cat})"><svg><use href="#${ic}"></use></svg></span>`).join('')}${items.length > 3 ? `<i class="cfg-tile-count">+${items.length - 3}</i>` : ''}</span>`;
        const head = `<header class="hab-room-head" data-fold="${b.id}">
            <svg class="hab-chev"><use href="#svg-arrowDown"></use></svg>
            <span class="hab-room-icon" style="--c: var(--cat-${b.kind === 'loose' ? 'equipement' : 'piece'})"><svg><use href="#${b.kind === 'loose' ? 'svg-indicShutter' : 'svg-navRoom'}"></use></svg></span>
            <span class="hab-room-title"><span class="hab-room-name">${escHtml(b.name)}</span>${isRoom ? `<button type="button" class="hab-icon-btn hab-pen" data-arrange="${b.id}" title="${escAttr(tr('ROOM_TITLE_EDIT'))}"><svg><use href="#svg-edit"></use></svg></button>` : ''}
            <small>${count}${nTodo ? ` · <em class="hab-todo">${tr('HAB_TODO_SHORT').replace('{N}', nTodo)}</em>` : ''}</small></span>
            ${peek}${menu}</header>`;
        if (!open) return `<section class="hab-room is-closed">${head}</section>`;
        const slot = forceOpen ? '' : b.kind === 'house' ? this.slot({ kinds: ['group'], label: tr('BT_ADD_GROUP'), m })
            : b.kind === 'loose' ? this.slot({ kinds: ['shade'], label: tr('BT_ADD_DEVICE'), m })
            : this.slot({ kinds: ['shade', 'group'], room: b.id, arrange: b.id, m });
        const sec = isRoom ? b.id : 0;
        return `<section class="hab-room">${head}<div class="hab-rows is-tree">${groups.map(g => this.groupRow(g, sec)).join('')}${shades.map(s => this.shadeRow(s, sec, m)).join('')}${slot}</div></section>`;
    },

    // ---------- Actions ----------
    onClick(e) {
        const t = e.target, closeMenu = (el) => el.closest('.overlayHeader-dropdown-menu')?.classList.remove('show');
        if (this.del) {
            if (t.closest('[data-del-cancel]')) { this.del = false; return this.render(); }
            if (t.closest('[data-del-go]')) return this.delRun();
            if (t.closest('[data-del-all]')) {
                const free = this.delItems().filter(o => !this.delLock(o)).map(o => this.delId(o));
                if (free.every(id => this.picked.has(id))) this.picked.clear(); else free.forEach(id => this.picked.add(id));
                return this.render();
            }
            const pk = t.closest('[data-pick]');
            if (pk) {
                const id = parseInt(pk.dataset.pick, 10);
                if (pk.getAttribute('aria-disabled') !== 'true') { if (this.picked.has(id)) this.picked.delete(id); else this.picked.add(id); this.render(); }
                return;
            }
        }
        if (t.closest('[data-del]')) { this.del = true; this.picked.clear(); return this.render(); }
        const menu = t.closest('[data-menu]');
        if (menu) { e.stopPropagation(); return somfy.toggleTileMenu(menu); }
        const find = t.closest('[data-find]');
        if (find) return this.findShade(+find.dataset.find, +find.dataset.from);
        const nw = t.closest('[data-new]');
        if (nw) {
            if (nw.getAttribute('aria-disabled') === 'true') return;
            closeMenu(nw);
            const room = parseInt(nw.dataset.room || '0', 10);
            return ({ shade: () => shadeSetup.open({ roomId: room }), group: () => groupSetup.open({ roomId: room }), room: () => somfy.openEditRoom() })[nw.dataset.new]();
        }
        const arr = t.closest('[data-arrange]');
        if (arr) { closeMenu(arr); return somfy.openEditRoom(parseInt(arr.dataset.arrange, 10)); }
        const del = t.closest('[data-delroom]');
        if (del) { closeMenu(del); return somfy.deleteRoom(parseInt(del.dataset.delroom, 10)); }
        const mem = t.closest('[data-members]');
        if (mem) { this.keepKind = true; return activateGrpid('divSomfyGroups', { editor: parseInt(mem.dataset.members, 10), tab: 'devices' }); }
        const op = t.closest('[data-open]');
        if (op) {
            const [k, id] = op.dataset.open.split(':');
            this.keepKind = true;
            return activateGrpid(k === 'shade' ? 'divSomfyMotors' : 'divSomfyGroups', { editor: parseInt(id, 10) });
        }
        if (t.closest('.hab-more')) return;
        const kd = t.closest('[data-kind].hab-kind');
        if (kd) { this.del = false; this.kind = this.kind === kd.dataset.kind ? 'all' : kd.dataset.kind; this.todo = this.todo && this.kind !== 'room' && this.kind !== 'group'; this.empty = false; return this.render(); }
        const f = t.closest('[data-filter]');
        if (f) {
            const k = f.dataset.filter;
            if (k === 'all') { this.kind = 'all'; this.todo = false; this.empty = false; this.del = false; }
            else this[k] = !this[k];
            return this.render();
        }
        const un = t.closest('[data-unfold]');
        if (un) { this.model().buckets.forEach(b => { this.open[b.id] = un.dataset.unfold === '1'; }); return this.render(); }
        const fold = t.closest('[data-fold]');
        if (fold) { const id = fold.dataset.fold; this.open[id] = !(this.open[id] === true); return this.render(); }
    },
    // ---------- Deleting several at once ----------
    delItems() { return this.kind === 'shade' ? somfy.shades || [] : this.kind === 'group' ? somfy.groups || [] : _rooms.filter(r => r.roomId !== 0); },
    delId(o) { return this.kind === 'shade' ? o.shadeId : this.kind === 'group' ? o.groupId : o.roomId; },
    // Same refusals as /deleteShade and the single group deletion.
    delLock(o) {
        if (this.kind === 'shade') return o.inGroup ? tr('HAB_DEL_IN_GROUP') : '';
        const n = this.kind === 'group' ? groupSetup.pairedIds(o).length : 0;
        return n ? tr('HAB_DEL_GROUP_PAIRED').replace('{n}', n) : '';
    },
    delFoot() {
        const items = this.delItems(), free = items.filter(o => !this.delLock(o)).map(o => this.delId(o));
        this.picked.forEach(id => { if (!free.includes(id)) this.picked.delete(id); });
        const n = this.picked.size, note = free.length < items.length ? tr(this.kind === 'group' ? 'HAB_DEL_NOTE_GROUP' : 'HAB_DEL_NOTE_DEVICE') : '';
        return `${note ? `<p class="hab-del-note">${note}</p>` : ''}<div class="hab-del-bar">
            <b>${tr('HAB_DEL_PICKED').replace('{n}', n)}</b>${free.length ? `<span role="button" tabindex="0" class="hab-link" data-del-all>${tr(n && n === free.length ? 'HAB_DEL_NONE' : 'HAB_DEL_ALL')}</span>` : ''}
            <span class="hab-del-acts"><button type="button" class="gen-btn" data-del-cancel>${tr('BT_CANCEL')}</button>
            <button type="button" class="gen-btn genmod-btn-danger" data-del-go${n ? '' : ' disabled'}><svg><use href="#svg-trash"></use></svg><span>${tr('BT_DELETE')}${n ? ` (${n})` : ''}</span></button></span></div>`;
    },
    // One request per item, in turn: the existing routes keep their checks and their purges.
    delRun() {
        const kind = this.kind, ids = [...this.picked], objs = this.delItems().filter(o => ids.includes(this.delId(o))), n = objs.length;
        if (!n) return;
        somfy.updateScheduleList(async () => {
            const sch = kind === 'room' ? 0 : (somfy.schedules || []).filter(sc => sc.targetType === kind && ids.includes(sc.targetId)).length;
            const scn = (somfy.scenes || []).filter(sc => kind === 'shade' ? sc.steps.some(st => ids.includes(st.shadeId)) : kind === 'room' && ids.includes(sc.roomId)).length;
            const grp = kind === 'shade' ? (somfy.groups || []).filter(g => (g.linkedShades || []).some(x => ids.includes(x.shadeId))).length : 0;
            const cons = sch ? [tr('PROMPT_DELETE_TARGETS_SCHEDULES').replace('{n}', sch)] : [];
            if (kind === 'shade') {
                if (scn) cons.push(tr('PROMPT_DELETE_SHADES_SCENES').replace('{n}', scn));
                if (grp) cons.push(tr('PROMPT_DELETE_SHADES_GROUPS').replace('{n}', grp));
                const paired = objs.filter(o => o.paired).length;
                if (paired) cons.push(tr('PROMPT_DELETE_DEVICES_PAIRED').replace('{n}', paired).replace('{total}', n));
            }
            if (kind === 'room') {
                const ns = (somfy.shades || []).filter(s => ids.includes(s.roomId)).length, ng = (somfy.groups || []).filter(g => ids.includes(g.roomId)).length;
                if (ns) cons.push(tr('PROMPT_DELETE_ROOMS_DEVICES').replace('{n}', ns).replace('{where}', tr('HAB_LOOSE')));
                if (ng) cons.push(tr('PROMPT_DELETE_ROOMS_GROUPS').replace('{n}', ng).replace('{where}', tr('DASH_HOUSE_ALL')));
            }
            const names = objs.slice(0, 5).map(o => escHtml(o.name)).join(', ') + (n > 5 ? ' ' + tr('PROMPT_DELETE_MORE').replace('{n}', n - 5) : '');
            const title = tr({ shade: 'PROMPT_DELETE_N_DEVICES', group: 'PROMPT_DELETE_N_GROUPS', room: 'PROMPT_DELETE_N_ROOMS' }[kind]).replace('{n}', n);
            if (!await ui.confirm({ level: 'danger', icon: 'svg-trash', title, desc: `<p>${names}</p><p>${tr('PROMPT_IRREVERSIBLE')}</p>`, cons, confirm: tr('BT_DELETE') })) return;
            const [url, key] = { shade: ['/deleteShade', 'shadeId'], group: ['/deleteGroup', 'groupId'], room: ['/deleteRoom', 'roomId'] }[kind];
            const done = _syncWait('WAIT_MSG_SAVING', 0);
            let err = null;
            for (const o of objs) {
                err = await new Promise(res => putJSON(url, { [key]: this.delId(o) }, res));
                if (err) break;
            }
            done();
            if (err) ui.serviceError(err);
            this.del = false;
            this.picked.clear();
            ({ shade: () => somfy.updateShadeList(() => { if (grp) somfy.updateGroupList(); }), group: () => somfy.updateGroupList(), room: () => somfy.updateRoomsList() })[kind]();
            if (sch) somfy.updateScheduleList();
            if (scn) somfy.updateSceneList();
            this.render();
        });
    },
    // Reveal a device from a group's pill: unfold its room, scroll it into view and make it blink;
    // if scrolling was needed, a floating pill leads back to the group.
    findShade(sid, gid) {
        const s = (somfy.shades || []).find(x => x.shadeId === sid);
        if (!s) return;
        const sel = `#divRoomListContainer .hab-list .hab-node[data-open="shade:${sid}"]`;
        let row = document.querySelector(sel);
        if (!row) {
            this.open[_rooms.some(r => r.roomId === s.roomId && r.roomId !== 0) ? s.roomId : 'loose'] = true;
            this.q = ''; this.todo = false; this.empty = false; this.kind = 'all';
            const inp = document.querySelector('#divRoomListContainer .gen-search-input');
            if (inp) inp.value = '';
            this.render();
            row = document.querySelector(sel);
        }
        if (!row) return;
        document.querySelectorAll(`#divRoomListContainer .hab-gpill[data-find="${sid}"][data-from="${gid}"]`).forEach(p => this.flash(p));
        if (!this.visible(row)) {
            this.bringIn(row);
            this.backChip(gid);
        }
        this.flash(row);
    },
    visible(el) { const b = el.getBoundingClientRect(); return b.top >= 70 && b.bottom <= innerHeight - 20; },
    bringIn(el) {
        el.scrollIntoView({ block: 'center', behavior: 'smooth' });
        setTimeout(() => { if (!this.visible(el)) el.scrollIntoView({ block: 'center' }); }, 700);
    },
    flash(el) {
        el.classList.remove('is-flash');
        void el.offsetWidth;
        el.classList.add('is-flash');
        setTimeout(() => el.classList.remove('is-flash'), 2200);
    },
    backChip(gid) {
        document.querySelector('.hab-back')?.remove();
        const g = (somfy.groups || []).find(x => x.groupId === gid);
        const c = document.createElement('button');
        c.type = 'button';
        c.className = 'hab-back';
        c.innerHTML = `<svg><use href="#svg-arrowDown"></use></svg><span>${escHtml(tr('HAB_BACK_TO').replace('{NAME}', g ? g.name : ''))}</span>`;
        c.onclick = () => {
            c.remove();
            const row = document.querySelector(`#divRoomListContainer .hab-node[data-open="group:${gid}"]`);
            if (row) { this.bringIn(row); this.flash(row); }
        };
        get('divContainer').appendChild(c);
        setTimeout(() => c.remove(), 8000);
    }
};
ROUTE_TABS.divSomfyRooms = {
    editor: false,
    select: (slug) => habitation.select(slug),
    slug: () => ({ room: 'rooms', group: 'groups', shade: 'devices' })[habitation.kind] || ''
};
