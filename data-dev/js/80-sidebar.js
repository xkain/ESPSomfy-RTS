const sidebar = {
    AUTO_W: 1100,
    PER: 4,
    HAB: { rooms: 'SUBTAB_ROOMS', groups: 'SUBTAB_GROUPS', devices: 'SUBTAB_DEVICES' },
    MODES: ['auto', 'open', 'mini'],
    mode: 'auto',
    treeOpen: true,
    rows: [],
    lastQ: '',
    expanded: {},
    el: null,
    isDrawer() { return innerWidth < 768; },
    isMini() { return !this.isDrawer() && (this.mode === 'mini' || (this.mode === 'auto' && innerWidth < this.AUTO_W)); },
    init() {
        const side = this.el = document.querySelector('.sidebar');
        try {
            this.mode = localStorage.getItem('sidebarMode') || 'auto';
            this.treeOpen = localStorage.getItem('sidebarTree') !== '0';
        } catch (e) { /* storage denied */ }
        document.documentElement.classList.toggle('sb-tree-closed', !this.treeOpen);
        this.input = side.querySelector('.sb-search-input');
        this.input.addEventListener('input', () => this.run(this.input.value));
        this.input.addEventListener('keydown', (e) => this.onKey(e));
        this.input.addEventListener('blur', () => setTimeout(() => { if (!this.input.value) side.classList.remove('is-searching'); }, 150));
        side.querySelector('.sb-search-box').addEventListener('click', (e) => { if (this.isMini()) { e.preventDefault(); this.openAndFocus(); } });
        side.querySelector('.sb-search-clear-btn').addEventListener('click', (e) => { e.preventDefault(); this.clearSearch(); this.input.focus(); });
        side.addEventListener('click', (e) => this.onClick(e), true);
        side.addEventListener('click', (e) => {
            if (this.isDrawer() && e.target.closest('.sb-res-row, [data-hab], .sidebar-nav a[data-grpid], .sb-upd-btn, #btnReboot')) setTimeout(() => this.drawer(false), 0);
        });
        document.addEventListener('keydown', (e) => {
            if (e.key === 'Escape' && document.documentElement.classList.contains('sb-drawer-open')) return this.drawer(false);
            const a = document.activeElement;
            const typing = a && (/^(INPUT|TEXTAREA|SELECT)$/.test(a.tagName) || a.isContentEditable);
            if ((e.key === '/' && !typing) || ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k')) {
                if (this.isDrawer() || document.body.classList.contains('onboarding-active')) return;
                e.preventDefault();
                if (this.isMini()) this.openAndFocus(); else { this.input.focus(); this.input.select(); }
            }
        });
        let x0 = null;
        side.addEventListener('touchstart', (e) => { x0 = e.touches[0].clientX; }, { passive: true });
        side.addEventListener('touchend', (e) => { if (x0 !== null && x0 - e.changedTouches[0].clientX > 60) this.drawer(false); x0 = null; }, { passive: true });
        addEventListener('hashchange', () => { this.drawer(false); this.habSync(); });
        addEventListener('resize', () => { this.apply(); if (!this.isDrawer()) this.drawer(false); });
        let taps = 0, tapT;
        document.addEventListener('pointerdown', (e) => {
            if (!this.isDrawer() || !e.target.closest('.modal-overlay.is-panel .side-panel-head .hero-media[data-obj="reseau"]')) return;
            clearTimeout(tapT);
            tapT = setTimeout(() => { taps = 0; }, 2000);
            if (++taps < 5) return;
            taps = 0;
            e.target.closest('.modal-overlay').querySelector('[data-close]')?.click();
            setTimeout(() => somfy.vwLayer(), 250);
        });
        this.bindTips();
        this.apply();
    },
    apply() {
        const H = document.documentElement, mini = this.isMini();
        if (mini !== H.classList.contains('sb-mini')) {
            if (this.isDrawer()) H.classList.toggle('sb-mini', mini);
            else this.flip(() => H.classList.toggle('sb-mini', mini), mini);
        }
        const btn = this.el.querySelector('.sb-collapse-btn');
        btn.title = tr(mini ? 'SIDEBAR_EXPAND' : 'SIDEBAR_COLLAPSE');
        this.el.querySelector('.sb-tree-btn').setAttribute('aria-expanded', this.treeOpen);
        this.habSync();
    },
    flip(change, toMini) {
        const els = [get('divContainer'), document.querySelector('.top-bar')].filter(Boolean);
        const from = this.el.getBoundingClientRect().width;
        change();
        const delta = from - (toMini ? 68 : 248);
        if (!delta || matchMedia('(prefers-reduced-motion: reduce)').matches || !document.body.classList.contains('lang-loaded')) return;
        const H = document.documentElement;
        H.style.overflowX = 'clip';
        const anims = els.map(el => el.animate([{ transform: `translateX(${delta}px)` }, { transform: 'none' }], { duration: 180, easing: 'cubic-bezier(.2, 0, 0, 1)' }));
        Promise.all(anims.map(a => a.finished)).finally(() => { H.style.overflowX = ''; });
    },
    useMode(v) {
        this.mode = this.MODES[v] || 'auto';
        try { localStorage.setItem('sidebarMode', this.mode); } catch (e) { /* storage denied */ }
        this.hideTip();
        this.apply();
    },
    setMode(m) {
        const v = Math.max(0, this.MODES.indexOf(m));
        this.useMode(v);
        putJSON('/setgeneral', { sidebarMode: v }, (err) => { if (err) ui.serviceError(err); else general.sidebarSaved(v); });
    },
    toggleMini() { this.setMode(this.isMini() ? 'open' : 'mini'); },
    openAndFocus() { this.setMode('open'); setTimeout(() => this.input.focus(), 300); },
    toggleTree(e) {
        e.preventDefault();
        e.stopPropagation();
        this.treeOpen = !this.treeOpen;
        try { localStorage.setItem('sidebarTree', this.treeOpen ? '1' : '0'); } catch (err) { /* storage denied */ }
        document.documentElement.classList.toggle('sb-tree-closed', !this.treeOpen);
        this.apply();
    },
    drawer(open) {
        if (open && !this.isDrawer()) return;
        const H = document.documentElement;
        if (!open && !H.classList.contains('sb-drawer-open')) return;
        H.classList.toggle('sb-drawer-open', open);
        document.querySelector('.sb-scrim').hidden = !open;
        if (open) setTimeout(() => this.el.querySelector('.nav-dash.active, .sub-nav-item.active')?.scrollIntoView({ block: 'nearest' }), 0);
        else this.clearSearch();
    },
    openStatus() { this.drawer(false); wifi.openStatus(); },
    onClick(e) {
        if (e.target.closest('.sb-tree-btn')) return;
        let slug = e.target.closest('[data-hab]')?.dataset.hab;
        const chip = !this.treeOpen && e.target.closest('.nav-dash small[data-hab-sub] > span');
        if (chip) slug = Object.keys(this.HAB).find(k => chip.title === tr(this.HAB[k]));
        if (!slug) return;
        e.preventDefault();
        e.stopPropagation();
        confirmDiscardChanges(() => { location.hash = `home/${slug}`; });
    },
    habSync() {
        if (!this.el || typeof somfy === 'undefined') return;
        const cur = (location.hash.match(/^#home\/(rooms|groups|devices)$/) || [])[1] || '';
        const n = { rooms: Math.max(0, (_rooms || []).length - 1), groups: (somfy.groups || []).length, devices: (somfy.shades || []).length };
        this.el.querySelectorAll('.sb-tree-item').forEach(a => {
            a.classList.toggle('active', a.dataset.hab === cur);
            a.querySelector('.sb-tree-n').textContent = n[a.dataset.hab];
        });
        this.el.querySelectorAll('.nav-dash small[data-hab-sub] > span').forEach(sp => sp.classList.toggle('is-on', !!cur && sp.title === tr(this.HAB[cur])));
        this.el.classList.toggle('sb-hab-filtered', !!cur);
    },

    norm: (s) => String(s || '').normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase(),
    txt: (el) => (el ? el.textContent.replace(/\s+/g, ' ').trim() : ''),
    cats() {
        return [
            { k: 'page', label: tr('SIDEBAR_RES_PAGES'), icon: 'svg-list', c: 'var(--color-accent)' },
            { k: 'shade', label: tr('SUBTAB_DEVICES'), icon: 'svg-indicShutter', c: 'var(--cat-equipement)', slug: 'shades', tabs: 'shdTabs', gear: 'settings' },
            { k: 'group', label: tr('SUBTAB_GROUPS'), icon: 'svg-group', c: 'var(--cat-groupe)', slug: 'groups', tabs: 'grpTabs', gear: 'general' },
            { k: 'room', label: tr('SUBTAB_ROOMS'), icon: 'svg-navRoom', c: 'var(--cat-piece)' },
            { k: 'scene', label: tr('SUBTAB_SCENES'), icon: 'svg-scene', c: 'var(--cat-scene)', slug: 'scenes', tabs: 'scnTabs' },
            { k: 'schedule', label: tr('SUBTAB_SCHEDULES'), icon: 'svg-navSchedule', c: 'var(--cat-planning)' },
            { k: 'setting', label: tr('SUBTAB_SETTINGS'), icon: 'svg-tabSettings', c: '#8b919c' }
        ];
    },
    tabsOf(stripId) { return [...document.querySelectorAll(`#${stripId} .gen-tab`)].map((t, i) => ({ i, slug: t.dataset.slug || '', label: this.txt(t) })); },
    roomName(id) { const r = (_rooms || []).find(x => x.roomId === id && id !== 0); return r ? r.name : ''; },
    nDevices(n) { return tr('N_DEVICES').replace('{n}', n); },
    pageIndex() {
        const out = [];
        this.el.querySelectorAll('.sidebar-nav [data-grpid]').forEach(a => {
            const id = a.dataset.grpid, slug = ROUTE_SLUGS[id], page = get(id);
            if (!slug || !page) return;
            const label = this.txt(a.querySelector('b') || a.querySelector('span:not(.nav-dash-icon)'));
            const sect = this.txt(a.closest('.nav-section')?.querySelector('.nav-section-label'));
            const icon = (a.querySelector('use')?.getAttribute('href') || '#svg-list').slice(1);
            out.push({ k: 'page', name: label, sub: sect, hay: `${label} ${sect}`, hash: slug, icon });
            if (ROUTE_EDITORS[id]) return;
            const strip = page.querySelector('.gen-tabs');
            const tabs = strip ? [...strip.querySelectorAll('.gen-tab')] : [];
            tabs.forEach((t, i) => {
                const tl = this.txt(t), hash = i ? `${slug}/${t.dataset.slug}` : slug;
                if (i || tabs.length > 1) out.push({ k: 'page', name: `${label} › ${tl}`, sub: sect, hay: `${label} ${tl}`, hash, icon });
            });
            page.querySelectorAll('.gen-tile-title, .gen-tile > h3').forEach(h => {
                const title = h.dataset.ref ? tileRefs.title(h) : this.txt(h);
                if (!title) return;
                const panel = h.closest('[data-tab]');
                const t = panel && tabs.find(x => x.dataset.tab === panel.dataset.tab);
                const where = t ? `${label} › ${this.txt(t)}` : label;
                const hash = t && t !== tabs[0] ? `${slug}/${t.dataset.slug}` : slug;
                out.push({ k: 'setting', name: title, sub: where, hay: `${title} ${where}`, hash, el: h.closest('.gen-tile') || h, ref: h.dataset.ref });
            });
        });
        return out;
    },
    objIndex() {
        const out = [], shades = somfy.shades || [];
        shades.forEach(s => {
            const room = this.roomName(s.roomId), type = tr(somfy.shadeTypeKey(s.shadeType) || '');
            out.push({ k: 'shade', id: s.shadeId, name: s.name, sub: [room, type].filter(Boolean).join(' · '), hay: [s.name, room, type].join(' ') });
        });
        (somfy.groups || []).forEach(g => {
            const m = somfy.groupMemberNames(g);
            out.push({ k: 'group', id: g.groupId, name: g.name, sub: [this.roomName(g.roomId), this.nDevices(m.length)].filter(Boolean).join(' · '), hay: [g.name, this.roomName(g.roomId), ...m].join(' ') });
        });
        (_rooms || []).filter(r => r.roomId !== 0).forEach(r => {
            out.push({ k: 'room', id: r.roomId, name: r.name, sub: this.nDevices(shades.filter(s => s.roomId === r.roomId).length), hay: r.name });
        });
        (somfy.scenes || []).forEach(sc => {
            const names = (sc.steps || []).map(x => (shades.find(s => s.shadeId === x.shadeId) || {}).name || '');
            out.push({ k: 'scene', id: sc.id, name: sc.name, sub: this.nDevices((sc.steps || []).length), hay: [sc.name, ...names].join(' ') });
        });
        somfy._groupSchedules(somfy.schedules || []).forEach(g => {
            const target = somfy.scheduleTargetName(g);
            const times = g.steps.map(({ effectiveMinutes }) => formatMinutesOfDay(effectiveMinutes).main).join(', ');
            out.push({ k: 'schedule', id: g.key, name: target, sub: [times, g.name].filter(Boolean).join(' · '), hay: [target, g.name, times].join(' ') });
        });
        return out;
    },
    objTabs(objs, words, CAT) {
        const out = [], norm = this.norm;
        const byName = objs.filter(o => CAT[o.k].gear && words.every(w => norm(o.name).includes(w)));
        if (byName.length <= 3) byName.forEach(o => {
            const cat = CAT[o.k], t = this.tabsOf(cat.tabs).find(x => x.slug === cat.gear);
            if (t) out.push({ k: 'page', name: `${o.name} › ${t.label}`, sub: cat.label, hay: o.name, hash: `${cat.slug}/${o.id}${t.i ? '/' + t.slug : ''}`, icon: cat.icon });
        });
        objs.forEach(o => {
            const cat = CAT[o.k];
            if (!cat.tabs) return;
            const nameHit = words.filter(w => norm(o.name).includes(w));
            if (!nameHit.length || nameHit.length === words.length) return;
            this.tabsOf(cat.tabs).forEach(t => {
                if (!words.every(w => norm(`${o.name} ${t.label}`).includes(w))) return;
                out.push({ k: 'page', name: `${o.name} › ${t.label}`, sub: cat.label, hay: `${o.name} ${t.label}`, hash: `${cat.slug}/${o.id}${t.i ? '/' + t.slug : ''}`, icon: cat.icon });
            });
        });
        return out;
    },
    hl(name, words) {
        const n = this.norm(name), mark = new Array(name.length).fill(false);
        words.forEach(w => { let i = n.indexOf(w); while (i >= 0) { for (let j = i; j < i + w.length; j++) mark[j] = true; i = n.indexOf(w, i + w.length); } });
        let out = '', open = false;
        [...name].forEach((ch, i) => {
            if (mark[i] && !open) { out += '<mark>'; open = true; }
            if (!mark[i] && open) { out += '</mark>'; open = false; }
            out += escHtml(ch);
        });
        return out + (open ? '</mark>' : '');
    },
    run(raw) {
        const code = raw.trim().replace(/,/g, '.');
        if (tileRefs.isCode(code)) return tileRefs.render(raw, code);
        const norm = this.norm, words = norm(raw.trim()).split(/\s+/).filter(Boolean), q = words.join(' ');
        this.el.querySelector('.sb-search').classList.toggle('has-q', !!raw);
        this.el.classList.toggle('is-searching', !!q);
        if (q !== this.lastQ) this.expanded = {};
        this.lastQ = q;
        const res = this.el.querySelector('.sb-res');
        if (!q) { res.innerHTML = ''; return; }
        const CATS = this.cats(), CAT = Object.fromEntries(CATS.map(c => [c.k, c]));
        const hit = (it) => words.every(w => norm(it.hay).includes(w));
        const objs = this.objIndex();
        const all = [...this.objTabs(objs, words, CAT), ...this.pageIndex().filter(hit), ...objs.filter(hit)];
        const nameScore = (it) => words.filter(w => norm(it.name).includes(w)).length;
        all.sort((a, b) => (nameScore(b) - nameScore(a)) || a.name.localeCompare(b.name, undefined, { sensitivity: 'base', numeric: true }));
        const seen = new Set();
        const list = all.filter(it => { const key = `${it.k}|${it.name}|${it.hash || it.id}`; if (seen.has(key)) return false; seen.add(key); return true; });
        const rows = this.rows = [];
        const ico = (id) => `<svg><use href="#${id}"></use></svg>`;
        let html = '';
        CATS.forEach(cat => {
            const items = list.filter(it => it.k === cat.k);
            if (!items.length) return;
            const shown = this.expanded[cat.k] ? items : items.slice(0, this.PER);
            html += `<div class="sb-res-head" style="--c:${cat.c}"><i></i>${escHtml(cat.label)}<span>${items.length}</span></div>`;
            html += shown.map(it => {
                const n = rows.push(it) - 1;
                const end = cat.gear ? `<span class="sb-res-gear" role="button" tabindex="-1" data-gear="${n}" title="${escAttr(`${tr('SUBTAB_SETTINGS')} · ${it.name}`)}">${ico('svg-tabSettings')}</span>`
                    : it.ref ? `<span class="sb-res-ref-badge">${it.ref}</span>` : '<svg class="sb-res-go"><use href="#svg-arrowRight"></use></svg>';
                return `<button type="button" class="sb-res-row" style="--c:${cat.c}" data-n="${n}"><span class="sb-res-ic">${ico(it.icon || cat.icon)}</span>`
                    + `<span class="sb-res-txt"><b>${this.hl(it.name, words)}</b>${it.sub ? `<small>${escHtml(it.sub)}</small>` : ''}</span>${end}</button>`;
            }).join('');
            if (items.length > shown.length) html += `<button type="button" class="sb-res-more-btn" data-k="${cat.k}">${escHtml(tr('SIDEBAR_RES_MORE').replace('{n}', items.length))}</button>`;
        });
        res.innerHTML = html || `<div class="sb-res-none"><b>${escHtml(tr('LIST_NOMATCH_TITLE'))}</b>${escHtml(tr('SIDEBAR_RES_NONE').replace('{q}', raw.trim()))}</div>`;
        res.querySelectorAll('.sb-res-row').forEach(b => b.onclick = (e) => {
            const g = e.target.closest('[data-gear]');
            return g ? this.openGear(rows[g.dataset.gear], CAT) : this.open(rows[b.dataset.n]);
        });
        res.querySelectorAll('.sb-res-more-btn').forEach(b => b.onclick = () => { this.expanded[b.dataset.k] = true; this.run(this.input.value); });
        res.querySelector('.sb-res-row')?.classList.add('is-cur');
    },
    onKey(e) {
        const list = [...this.el.querySelectorAll('.sb-res .sb-res-row')];
        const cur = list.findIndex(r => r.classList.contains('is-cur'));
        if (e.key === 'Escape') { e.preventDefault(); e.stopPropagation(); if (e.target.value) this.clearSearch(); else e.target.blur(); return; }
        if (!list.length) return;
        if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
            e.preventDefault();
            const n = (cur + (e.key === 'ArrowDown' ? 1 : -1) + list.length) % list.length;
            list.forEach(r => r.classList.remove('is-cur'));
            list[n].classList.add('is-cur');
            list[n].scrollIntoView({ block: 'nearest' });
        } else if (e.key === 'Enter') {
            e.preventDefault();
            const it = this.rows[(list[cur] || list[0]).dataset.n], CAT = Object.fromEntries(this.cats().map(c => [c.k, c]));
            if (e.shiftKey && CAT[it.k]?.gear) this.openGear(it, CAT); else this.open(it);
        }
    },
    clearSearch() {
        if (!this.input) return;
        this.input.value = '';
        this.run('');
    },
    done() { this.clearSearch(); this.input.blur(); },
    go(hash, then) {
        confirmDiscardChanges(() => {
            if (location.hash.slice(1) === hash) { if (then) then(); return; }
            location.hash = hash;
            if (then) setTimeout(then, 150);
        });
    },
    openGear(it, CAT) {
        this.done();
        const cat = CAT[it.k];
        this.go(`${cat.slug}/${it.id}${cat.gear !== 'general' ? '/' + cat.gear : ''}`);
    },
    openSheetHere(kind, id) {
        const home = get('divHomePnl');
        if (home.getClientRects().length) return somfy.openCardSheet(kind, id);
        const ghosts = [];
        for (let el = home; el && el !== document.body; el = el.parentElement) {
            if (getComputedStyle(el).display === 'none') ghosts.push([el, el.style.getPropertyValue('display'), el.style.getPropertyPriority('display')]);
        }
        ghosts.forEach(([el]) => { el.style.setProperty('display', 'block', 'important'); el.classList.add('sb-ghost'); });
        if (ghosts.length) ghosts[ghosts.length - 1][0].classList.add('sb-ghost-root');
        somfy.openCardSheet(kind, id);
        const mo = new MutationObserver(() => {
            if (home.querySelector(':scope > .side-panel-overlay')) return;
            mo.disconnect();
            ghosts.forEach(([el, v, p]) => { el.classList.remove('sb-ghost', 'sb-ghost-root'); if (v) el.style.setProperty('display', v, p); else el.style.removeProperty('display'); });
        });
        mo.observe(home, { childList: true });
    },
    open(it) {
        if (it.act) return it.act();
        this.done();
        if (it.k === 'page') return this.go(it.hash);
        if (it.k === 'setting') return this.go(it.hash, () => {
            if (!it.el.getClientRects().length) {
                const panel = it.el.closest('[data-tab]') || it.el.parentElement;
                panel.querySelectorAll('button[aria-expanded="false"]').forEach(b => { if (!it.el.getClientRects().length) b.click(); });
            }
            if (!it.el.getClientRects().length) return;
            it.el.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' });
            it.el.classList.remove('sb-flash');
            void it.el.offsetWidth;
            it.el.classList.add('sb-flash');
        });
        if (it.k === 'shade' || it.k === 'group') return this.openSheetHere(it.k, it.id);
        if (it.k === 'room') return confirmDiscardChanges(() => {
            activateGrpid('divSomfyRooms');
            habitation.q = it.name;
            habitation.kind = 'all';
            const inp = document.querySelector('#divSomfyRooms .gen-search-input');
            if (inp) inp.value = it.name;
            habitation.render();
        });
        if (it.k === 'scene') return this.go(`scenes/${it.id}`);
        if (it.k === 'schedule') return this.go(`schedules/${it.id}`);
    },

    hideTip() { this.tip?.classList.remove('show'); },
    bindTips() {
        const tip = this.tip = document.createElement('div');
        tip.className = 'sb-tip';
        document.body.appendChild(tip);
        this.el.addEventListener('mouseover', (e) => {
            if (!document.documentElement.classList.contains('sb-mini')) return this.hideTip();
            const el = e.target.closest('.nav-dash, .sub-nav-item, .sb-search-box, .sb-upd-ic, .status-cell, #btnReboot');
            if (!el || !this.el.contains(el) || el.id === 'sidebarNetStatus') return this.hideTip();
            let label, sub = '';
            if (el.classList.contains('sb-search-box')) { label = this.input.placeholder; sub = '/ · Ctrl+K'; }
            else if (el.classList.contains('sb-upd-ic')) { label = tr('FW_UPDATE_AVAILABLE'); sub = this.el.querySelector('.sb-upd-ver').textContent; }
            else {
                label = this.txt(el.querySelector('b') || el.querySelector('.sb-foot-lbl') || el.querySelector(':scope > span:not(.nav-dash-icon)'));
                const sm = el.querySelector('small');
                if (sm) sub = sm.getAttribute('aria-label') || this.txt(sm);
                const val = el.querySelector('.sb-foot-val');
                if (val) sub = val.textContent;
            }
            if (!label) return this.hideTip();
            tip.innerHTML = escHtml(label) + (sub ? `<small>${escHtml(sub)}</small>` : '');
            const r = el.getBoundingClientRect();
            tip.style.left = (r.left + 58) + 'px';
            tip.style.top = (r.top + r.height / 2 - tip.offsetHeight / 2) + 'px';
            tip.classList.add('show');
        });
        this.el.addEventListener('mouseleave', () => this.hideTip());
    }
};
