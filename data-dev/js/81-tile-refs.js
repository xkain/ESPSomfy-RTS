const tileRefs = {
    // A released code keeps its tile for the whole major version: a removed tile's code goes to
    // RETIRED, a tile moved to another page gets a new code and its old one goes to MOVED.
    // tools/check_tile_refs.py holds the rule at build time.
    RETIRED: [],
    MOVED: {},
    OBJ: {
        divSomfyMotors: { slug: 'shades', label: 'SUBTAB_DEVICES', icon: 'svg-indicShutter', list: () => (somfy.shades || []).map(s => [s.shadeId, s.name, sidebar.roomName(s.roomId)]) },
        divSomfyGroups: { slug: 'groups', label: 'SUBTAB_GROUPS', icon: 'svg-group', list: () => (somfy.groups || []).map(g => [g.groupId, g.name, sidebar.roomName(g.roomId)]) },
        divSomfyScenes: { slug: 'scenes', label: 'SUBTAB_SCENES', icon: 'svg-scene', list: () => (somfy.scenes || []).map(s => [s.id, s.name, sidebar.nDevices((s.steps || []).length)]) }
    },
    isCode: (q) => /^\d+(\.\d*)?$/.test(q),
    cmp(a, b) { const x = a.split('.').map(Number), y = b.split('.').map(Number); return (x[0] - y[0]) || ((x[1] || 0) - (y[1] || 0)); },
    init() {
        document.querySelectorAll('[data-ref]').forEach(h => this.badge(h));
    },
    // A tap also fires mouseover before click, so the shared tooltip handler would open then
    // close at once: the mouse opens on hover, a finger opens on tap and closes on a second tap.
    badge(h) {
        const c = h.dataset.ref, b = Object.assign(document.createElement('span'), { className: 'gen-tile-ref-badge', textContent: c });
        let type = 'mouse';
        const show = () => {
            b.dataset.tooltipTitle = escHtml(tr('SIDEBAR_REF_TIP_TITLE').replace('{code}', c));
            b.dataset.tooltipText = tr('SIDEBAR_REF_TIP').replace('{code}', c);
            clearTimeout(appTooltipHideTimer);
            showAppTooltip(b);
        };
        b.addEventListener('pointerover', (e) => { type = e.pointerType; });
        b.addEventListener('mouseover', (e) => { e.stopPropagation(); if (type !== 'touch') show(); });
        b.addEventListener('mouseout', (e) => { e.stopPropagation(); if (type !== 'touch') appTooltipHideTimer = setTimeout(hideAppTooltip, 150); });
        b.addEventListener('click', (e) => {
            e.stopPropagation();
            if (type === 'touch' && appTooltipTrigger === b) hideAppTooltip(); else show();
        });
        h.append(b);
    },
    title: (h) => sidebar.txt(h.firstElementChild),
    pageEl: (n) => document.querySelector(`[data-ref-page="${n}"]`),
    tab(h) {
        const panel = h.closest('[data-tab]:not(.gen-tab)'), strip = h.closest('[data-ref-page]').querySelector('.gen-tabs');
        const tabs = strip ? [...strip.querySelectorAll('.gen-tab')] : [];
        const i = panel ? tabs.findIndex(b => b.dataset.tab === panel.dataset.tab) : -1;
        return i < 0 ? null : { i, btn: tabs[i], slug: tabs[i].dataset.slug, label: sidebar.txt(tabs[i]), many: tabs.length > 1 };
    },
    page(pg) {
        const a = document.querySelector(`.sidebar-nav [data-grpid="${pg.id}"]`), obj = this.OBJ[pg.id];
        return {
            id: pg.id, slug: ROUTE_SLUGS[pg.id], obj,
            label: a ? sidebar.txt(a.querySelector('b') || a.querySelector('span:not(.nav-dash-icon)')) : tr(obj ? obj.label : 'SIDEBAR_RES_PAGES'),
            icon: obj ? obj.icon : (a?.querySelector('use')?.getAttribute('href') || '#svg-list').slice(1)
        };
    },
    info(h) {
        const t = this.tab(h), pg = this.page(h.closest('[data-ref-page]'));
        return { h, c: h.dataset.ref, t, pg, name: this.title(h) || tr('SETUP_RESUME_TITLE'), where: t && t.many ? `${pg.label} › ${t.label}` : pg.label, absent: !!(t && t.btn.hidden) };
    },
    reveal(i, tries = 0) {
        // The router asks for the PIN first and opens the page after 'afterlogin': wait with it.
        if (security.type !== 0 && !security.authenticated) {
            return get('divContainer').addEventListener('afterlogin', () => { if (security.authenticated) this.reveal(i); }, { once: true });
        }
        const tile = i.h.closest('.gen-tile') || i.h;
        if (!tile.getClientRects().length) {
            const panel = tile.closest('[data-tab]') || tile.parentElement;
            panel.querySelectorAll('button[aria-expanded="false"]').forEach(b => { if (!tile.getClientRects().length) b.click(); });
        }
        if (!tile.getClientRects().length) {
            if (tries < 12) return setTimeout(() => this.reveal(i, tries + 1), 150);
            return ui.toast({ level: 'info', title: tr('SIDEBAR_REF_HIDDEN').replace('{code}', i.c) });
        }
        tile.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' });
        tile.classList.remove('sb-flash');
        void tile.offsetWidth;
        tile.classList.add('sb-flash');
    },
    openTile(i, id) {
        sidebar.done();
        const tab = i.t && i.t.i ? '/' + i.t.slug : '';
        sidebar.go(id !== undefined ? `${i.pg.obj.slug}/${id}${tab}` : i.pg.slug + tab, () => this.reveal(i));
    },
    render(raw, q) {
        const sb = sidebar, res = sb.el.querySelector('.sb-res'), rows = sb.rows = [];
        sb.el.querySelector('.sb-search').classList.add('has-q');
        sb.el.classList.add('is-searching');
        sb.lastQ = q;
        let key = q.replace(/\.$/, '');
        key = this.MOVED[key] || key;
        const all = [...document.querySelectorAll('[data-ref]')].map(h => this.info(h));
        const exact = all.find(i => i.c === key);
        const badge = (c) => `<span class="sb-res-ref-badge">${c}</span>`;
        const head = (label, n) => `<div class="sb-res-head" style="--c:var(--color-accent)"><i></i>${escHtml(label)}${n ? `<span>${n}</span>` : ''}</div>`;
        const row = (it) => {
            const n = rows.push(it) - 1;
            return `<button type="button" class="sb-res-row${it.off ? ' is-off' : ''}" style="--c:var(--color-accent)" data-n="${n}"${it.off ? ' aria-disabled="true"' : ''}>`
                + `<span class="sb-res-ic"><svg><use href="#${it.icon}"></use></svg></span><span class="sb-res-txt"><b>${escHtml(it.name)}</b><small>${escHtml(it.sub)}</small></span>${badge(it.code)}</button>`;
        };
        let html = '';
        const pgEl = /^\d+$/.test(key) && this.pageEl(key);
        if (pgEl) {
            const pg = this.page(pgEl), n = all.filter(i => i.pg.id === pg.id).length;
            html += head(tr('SIDEBAR_RES_PAGES'));
            html += row({ code: key, icon: pg.icon, name: pg.label, sub: n ? tr('SIDEBAR_REF_PAGE_N').replace('{n}', n).replace('{first}', key + '.1').replace('{last}', `${key}.${n}`) : tr('SIDEBAR_REF_PAGE_NONE'), act: () => { sb.done(); sb.go(pg.slug); } });
        }
        if (exact && exact.pg.obj) {
            html += `<div class="sb-res-ask">${badge(exact.c)}<span><b>${escHtml(exact.name)}</b>${escHtml(`${exact.where} · ${tr('SIDEBAR_REF_WHICH')}`)}</span></div>`;
            html += exact.pg.obj.list().map(([id, name, sub]) => row({ code: exact.c, icon: exact.pg.icon, name, sub: sub || exact.where, act: () => this.openTile(exact, id) })).join('');
        }
        const prefix = key.includes('.') ? key : key + '.';
        const near = all.filter(i => (i.c === key || i.c.startsWith(prefix)) && !(i === exact && i.pg.obj))
            .sort((a, b) => (a.c === key ? -1 : b.c === key ? 1 : this.cmp(a.c, b.c)));
        if (near.length) {
            html += head(tr(exact && exact.pg.obj ? 'SIDEBAR_REF_OTHERS' : 'SIDEBAR_REF_TILES'), near.length);
            html += near.slice(0, 40).map(i => i.absent
                ? row({ code: i.c, icon: i.pg.icon, name: i.name, sub: `${i.where} · ${tr('SIDEBAR_REF_ABSENT')}`, off: true, act: () => ui.toast({ level: 'info', title: tr('SIDEBAR_REF_HIDDEN').replace('{code}', i.c) }) })
                : row({ code: i.c, icon: i.pg.icon, name: i.name, sub: i.pg.obj ? `${i.where} · ${tr('SIDEBAR_REF_PICK')}` : i.where, act: () => i.pg.obj ? (sb.input.value = i.c, this.render(i.c, i.c)) : this.openTile(i) })).join('');
        }
        if (!html) html = `<div class="sb-res-none"><b>${escHtml(tr('LIST_NOMATCH_TITLE'))}</b>${escHtml(tr(this.RETIRED.includes(key) ? 'SIDEBAR_REF_RETIRED' : 'SIDEBAR_REF_NONE').replace('{code}', raw.trim()))}</div>`;
        res.innerHTML = html;
        res.querySelectorAll('.sb-res-row').forEach(b => b.onclick = () => sb.open(rows[b.dataset.n]));
        res.querySelector('.sb-res-row:not(.is-off)')?.classList.add('is-cur');
    },
    // Support link: http://<address>/#ref/9.8 opens the tile, or the search when it needs an item.
    fromHash: (hash) => (String(hash).match(/^#ref\/([\d.]+)$/) || [])[1],
    openRef(code, n = 0) {
        if (security.type !== 0 && !security.authenticated && !(security.permissions & 0x01)) {
            return get('divContainer').addEventListener('afterlogin', () => { if (security.authenticated) this.openRef(code); }, { once: true });
        }
        if (!(somfy.shades || []).length && n < 20) return setTimeout(() => this.openRef(code, n + 1), 200);
        const h = document.querySelector(`[data-ref="${this.MOVED[code] || code}"]`), i = h && this.info(h);
        if (i && !i.pg.obj && !i.absent) return this.openTile(i);
        if (sidebar.isDrawer()) sidebar.drawer(true); else if (sidebar.isMini()) sidebar.openAndFocus();
        sidebar.input.value = code;
        sidebar.input.focus();
        this.render(code, code);
    }
};
