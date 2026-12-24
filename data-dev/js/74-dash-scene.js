// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// Dashboard tile illustrations, drawn at the tile's real size: frames, posts, pillars, bars and
// stripes keep a fixed width, only the surfaces stretch.
const dashScene = {
    kind(type) {
        if (type === 0) return 'roller';
        if (type === 1) return 'blind';
        if (type === 2 || type === 7 || type === 8) return 'drapery';
        if (type === 3) return 'awning';
        if (type === 5 || type === 6) return 'garage';
        if (type === 9 || type === 10) return 'switch';
        if (type >= 11 && type <= 16) return 'gate';
        return 'shutter';
    },
    tileArtClass(type) {
        const k = this.kind(type);
        return k === 'drapery' || k === 'awning' ? ' is-drape' : '';
    },
    tileArt() { return '<svg class="cover-fx" aria-hidden="true"></svg>'; },
    // o: { a: animated coverCtl state (dpos…), ball, slats, want, full }. full = large control of the
    // device sheet: the cover spans the full height so that dragging lands right.
    paint(sh, W, H, o) {
        const k = this.kind(sh.shadeType), u = Math.min(1, H / 124);
        const c = { sh, W, H, u, o, p: coverCtl.height(sh, o.a.dpos), Hc: o.full ? H : H - 7 * u, id: this._n = (this._n || 0) + 1 };
        return k === 'switch' ? this.sw(c) : k === 'gate' ? this.gate(c) : k === 'garage' ? this.garage(c)
            : k === 'awning' ? this.awning(c) : k === 'drapery' ? this.drape(c) : this.roller(c, k);
    },
    swingMap(hx, w, k, cy) {
        const sn = Math.sqrt(Math.max(0, 1 - k * k));
        return (x, y) => { const s = 1 / (1 + coverCtl.SWINGD * sn * Math.abs(x - hx) / w); return [hx + (x - hx) * k * s, cy + (y - cy) * s]; };
    },
    quad(m, x, y, w, h, fill, more = '') {
        const pts = [m(x, y), m(x + w, y), m(x + w, y + h), m(x, y + h)].map(([a, b]) => `${a.toFixed(2)} ${b.toFixed(2)}`);
        return `<path d="M${pts.join('L')}Z" fill="${fill}"${more.replace(/ rx="[^"]*"/, '')}/>`;
    },
    swingFan(hx, w, side, k, cy, yb) {
        const pt = kk => this.swingMap(hx, w, kk, cy)(hx + side * w, yb), pts = [[hx, yb]];
        for (let i = 0; i <= 24; i++) { const kk = 1 - (1 - coverCtl.SWING0) * i / 24; if (kk >= k) pts.push(pt(kk)); }
        pts.push(pt(k));
        return `<path d="${pts.map(([x, y], i) => `${i ? 'L' : 'M'}${x.toFixed(2)} ${y.toFixed(2)}`).join('')}Z" fill="#000" opacity=".13"/>`;
    },
    R(x, y, w, h, fill, more = '') { const f = n => +(+n).toFixed(1); return `<rect x="${f(x)}" y="${f(y)}" width="${f(w)}" height="${f(h)}" fill="${fill}"${more}/>`; },
    cover(c, w, h) { const r = coverCtl.svg(c.sh, c.o.a, w, h, c.o.ball ?? null, c.o.slats || 0, c.o.want ?? null); this.grips = r.grips; return r.svg.replace(/^<svg[^>]*>|<\/svg>$/g, ''); },
    win(c) {
        const { W, H, u, id } = c, R = this.R, FR = 8 * u, SA = 5 * u, M = 2 * SA + u, SILL = 7 * u, FRB = 4 * u;
        const cx = Math.round(W / 2) + .5, top = FR + SA, gb = H - SILL - FRB - SA, gh = gb - top, oh = H - FR - SILL - FRB;
        let s = R(0, 0, W, H, 'url(#dt-frame)') + R(FR, FR, W - 2 * FR, oh, 'var(--surface)') + R(FR, FR, W - 2 * FR, oh, 'url(#dt-frame)', ' opacity=".7"');
        [[FR + SA, cx - M / 2], [cx + M / 2, W - FR - SA]].forEach(([a, b], i) => {
            const w = b - a, y0 = top + gh * (i ? .55 : .78), cid = `dtc${id}-${i}`;
            const band = (y, t) => `<path d="M${a} ${y}L${b} ${y - w * .9}V${y - w * .9 + t}L${a} ${y + t}Z" fill="var(--dt-refl)"/>`;
            s += `<clipPath id="${cid}">${R(a, top, w, gh, '')}</clipPath>` + R(a, top, w, gh, 'url(#dt-glass)')
                + `<g clip-path="url(#${cid})">${band(y0, 13 * u)}${band(y0 + 20 * u, 5 * u)}${R(a, top, w, 7 * u, 'url(#dt-dn)')}${R(a, top, 6 * u, gh, 'url(#dt-rt)')}${R(b - 5 * u, top, 5 * u, gh, 'url(#dt-lt)')}${R(a, gb - 4 * u, w, 4 * u, 'url(#dt-up)')}</g>`;
        });
        const mh = gb - FR + SA;
        s += R(cx - M / 2, FR, M, mh, 'url(#dt-frame)') + R(cx - .5, FR, 1, mh, '#000', ' opacity=".16"') + R(cx - M / 2, FR, 1, mh, '#fff', ' opacity=".55"') + R(cx + .5, FR, 1, mh, '#fff', ' opacity=".4"');
        s += R(FR, FR, W - 2 * FR, 9 * u, 'url(#dt-dn)') + R(FR, FR, 7 * u, H - FR - SILL, 'url(#dt-rt)') + R(W - FR - 5 * u, FR, 5 * u, H - FR - SILL, 'url(#dt-lt)');
        return s + R(0, H - SILL, W, SILL, 'url(#shd-stone)') + R(0, H - SILL, W, 1, '#fff', ' opacity=".55"') + R(FR, H - SILL - 2 * u, W - 2 * FR, 2 * u, '#000', ' opacity=".12"');
    },
    box(W, u) { return this.R(0, 0, W, 9 * u, 'var(--cv-bar)') + this.R(0, 0, W, 9 * u, 'url(#dt-bar)') + this.R(0, 9 * u, W, 6 * u, 'url(#dt-dn)'); },
    roller(c, k) {
        const { sh, W, u, p, Hc } = c, R = this.R;
        let s = this.win(c);
        if (coverCtl.tiltOnly(sh)) return s + this.cover(c, W, Hc);
        const edge = Hc * (k === 'blind' ? coverCtl.venEdge(p) : coverCtl.vEdge(p)), bar = 5 * Hc / 180;
        s += R(0, edge, W, 14 * u, 'url(#dt-dn)') + this.cover(c, W, Hc);
        if (sh.shadeType === 0) {
            s += R(0, 0, W, Math.max(0, edge - bar), 'url(#dt-roll)');
            for (let y = edge - 14 * u; y > 9 * u; y -= 9 * u) s += R(0, y, W, 1, '#000', ' opacity=".08"');
        }
        return k === 'blind' ? s : s + R(0, edge - bar, W, bar, 'url(#dt-bar)') + this.box(W, u);
    },
    drape(c) {
        const { sh, W, u, id, Hc } = c, R = this.R, t = sh.shadeType, cov = this.cover(c, W, Hc), hx = coverCtl.hemX;
        let s = this.win(c);
        (t === 2 ? [[hx, 1]] : t === 7 ? [[W - hx, -1]] : [[hx, 1], [W - hx, -1]]).forEach(([x, d]) => { s += R(d > 0 ? x : x - 14 * u, 0, 14 * u, Hc, `url(#dt-${d > 0 ? 'rt' : 'lt'})`); });
        s += cov + `<clipPath id="dtd${id}">${(cov.match(/<path class="cover-cur"[^>]*>/g) || []).join('')}</clipPath><g clip-path="url(#dtd${id})">`;
        for (let x = 0; x < W; x += 24 * u) s += R(x, 0, 24 * u, Hc, 'url(#dt-fold)');
        const r = 4 * u;
        return s + `</g>${R(0, 0, W, 5 * u, 'var(--dt-rod)')}${R(0, 0, W, 5 * u, 'url(#dt-bar)')}<circle cx="${5 * u}" cy="${2.5 * u}" r="${r}" fill="var(--dt-rod)"/><circle cx="${W - 5 * u}" cy="${2.5 * u}" r="${r}" fill="var(--dt-rod)"/>${R(0, 5 * u, W, 4 * u, 'url(#dt-dn)')}`;
    },
    awning(c) {
        const { sh, W, H, u, p } = c, R = this.R, N = Math.max(4, Math.round(W / (22 * u))), sw = W / N, sc = 6 * H / 180, hy = H * coverCtl.awEdge(p);
        const f = n => +n.toFixed(1);
        let s = this.win(c) + R(0, hy, W, Math.min(26 * u, H - hy), 'url(#dt-dn)'), sca = '';
        this.grips = [[W / 2, hy - 1.2 * H / 180, 0]];
        for (let i = N; i > 0; i--) sca += ` Q${f((i - .5) * sw)},${f(hy + sc)} ${f((i - 1) * sw)},${f(hy)}`;
        s += `<path class="cover-aw1" d="M0,0H${W}V${f(hy)}${sca}Z"/>`;
        for (let i = 1; i < N; i += 2) s += `<rect class="cover-aw2" x="${f(i * sw)}" width="${f(sw)}" height="${f(hy)}"/><path class="cover-aw2" d="M${f(i * sw)},${f(hy)}Q${f((i + .5) * sw)},${f(hy + sc)} ${f((i + 1) * sw)},${f(hy)}Z"/>`;
        s += R(0, 0, W, hy, 'url(#dt-dn)', ' opacity=".55"') + R(0, hy - 3 * u, W, 3 * u, 'var(--cv-bar)') + R(0, hy - 3 * u, W, 3 * u, 'url(#dt-bar)');
        return s + R(0, 0, W, 10 * u, 'var(--dt-rod)') + R(0, 0, W, 10 * u, 'url(#dt-bar)') + R(0, 10 * u, W, 5 * u, 'url(#dt-dn)');
    },
    garage(c) {
        const { W, H, u, p } = c, R = this.R, LIN = 10 * u, JB = 9 * u, TH = 4 * u, ow = W - 2 * JB, oh = H - LIN - TH;
        const ch = oh * .5, cw = ch * 15.6 / 11.8, edge = oh * coverCtl.vEdge(p), f = n => +n.toFixed(1);
        let s = R(0, 0, W, H, 'url(#dt-int)') + `<svg x="${f((W - cw) / 2)}" y="${f(H - TH - ch)}" width="${f(cw)}" height="${f(ch)}" viewBox="16.2 29 15.6 11.8"><path d="M20.8 29H27.2Q28.3 29 28.8 30L30.1 32.7Q30.6 32.4 31.1 32.6Q31.8 33 31.4 33.8Q31 34.3 30.7 34.4V40Q30.7 40.8 29.9 40.8H29.2Q28.4 40.8 28.4 40V39.3H19.6V40Q19.6 40.8 18.8 40.8H18.1Q17.3 40.8 17.3 40V34.4Q17 34.3 16.6 33.8Q16.2 33 16.9 32.6Q17.4 32.4 17.9 32.7L19.2 30Q19.7 29 20.8 29Z" fill="var(--dt-car)"/></svg>`;
        s += c.o.full ? this.cover(c, W, H) + R(0, 0, W, H * coverCtl.vEdge(p), 'url(#dt-roll)')
            : R(JB, LIN + edge, ow, 12 * u, 'url(#dt-dn)') + `<g transform="translate(${f(JB)} ${f(LIN)})">${this.cover(c, ow, oh)}${R(0, 0, ow, edge, 'url(#dt-roll)')}</g>`;
        s += R(0, 0, W, LIN, 'url(#shd-stone)') + R(0, LIN, W, 5 * u, 'url(#dt-dn)') + R(0, 0, W, 1, '#fff', ' opacity=".5"') + R(0, LIN, JB, H - LIN, 'url(#shd-stone)') + R(W - JB, LIN, JB, H - LIN, 'url(#shd-stone)');
        return s + R(JB, LIN, 5 * u, oh, 'url(#dt-rt)') + R(W - JB - 5 * u, LIN, 5 * u, oh, 'url(#dt-lt)') + R(0, H - TH, W, TH, 'url(#shd-stone)') + R(0, H - TH, W, 1, '#fff', ' opacity=".45"');
    },
    gate(c) {
        const { sh, W, H, u, p } = c, R = this.R, t = sh.shadeType, f = n => +n.toFixed(1);
        const PIL = 12 * u, POST = 4 * u, top = H * .14, gy0 = H * .26, gy1 = H - 10 * u, L = PIL + POST, Wg = W - 2 * L;
        let hd = `M0 ${f(H * .68)}`;
        for (let x = 0, i = 0; x < W; x += 26 * u, i++) hd += `Q${f(x + 13 * u)} ${f(H * .56 + (i % 2) * 4 * u)} ${f(x + 26 * u)} ${f(H * .66)}`;
        let s = R(0, 0, W, H, 'url(#dt-glass)') + `<path d="${hd}V${f(gy1)}H0Z" fill="var(--dt-hedge)"/>` + R(0, H * .76, W, gy1 - H * .76, 'var(--dt-lawn)')
            + `<path d="M${f(W / 2 - 22 * u)} ${f(gy1)}L${f(W / 2 - 9 * u)} ${f(H * .76)}H${f(W / 2 + 9 * u)}L${f(W / 2 + 22 * u)} ${f(gy1)}Z" fill="var(--dt-path)"/>` + R(0, gy1, W, H - gy1, 'var(--dt-ground)');
        const leaf = (x, w, Q = R) => {
            const h = gy1 - gy0 - 3 * u, st = 3 * u, lx = x + w * .38, lw = w * .62 - st - u;
            let o = Q(x, gy0, w, h, 'var(--dt-panel)') + Q(x, gy0, w, Math.max(.6, .8 * u), '#fff', ' opacity=".22"') + Q(x, gy0, w, Math.min(14 * u, h), 'url(#dt-dn)', ' opacity=".5"')
                + Q(x, gy0, st, h, 'var(--dt-stile)') + Q(x + w - st, gy0, st, h, 'var(--dt-stile)');
            for (const r of [.3, .45, .6]) {
                const y = gy0 + h * r;
                o += Q(lx - 2 * u, y - 2 * u, lw + 4 * u, 4.4 * u, 'var(--dt-led)', ' rx="2" style="opacity:var(--dt-glow)"') + Q(lx, y - .5 * u, lw, 1.2 * u, 'var(--dt-led)');
            }
            return o;
        };
        if (t === 12 || t === 15) {
            const k = coverCtl.swingP(p), hw = Wg / 2 - .6, yb = gy1 - 3 * u, cy = (gy0 + yb) / 2, mL = this.swingMap(L, hw, k, cy), mR = this.swingMap(W - L, hw, k, cy);
            s += this.swingFan(L, hw, 1, k, cy, yb) + this.swingFan(W - L, hw, -1, k, cy, yb) + leaf(L, hw, (...a) => this.quad(mL, ...a)) + leaf(W - L - hw, hw, (...a) => this.quad(mR, ...a));
        } else s += R(L, gy1 - 3 * u, Wg, 6 * u, '#000', ' opacity=".14"') + `<g transform="translate(${f((t === 13 || t === 16 ? 1 : -1) * (1 - coverCtl.slideP(p)) * (Wg + 2 * L))} 0)">${leaf(L, Wg)}</g>`;
        const pil = x => R(x, top, PIL, gy1 - top, 'var(--dt-wall)') + R(x - 1, top - 3 * u, PIL + 2, 4 * u, 'var(--dt-wall2)', ' rx="1"') + R(x, top + 1, PIL, 4 * u, 'url(#dt-dn)');
        return s + pil(0) + pil(W - PIL) + R(PIL, gy0 - 3 * u, POST, gy1 - gy0 + 3 * u, 'var(--dt-stile)', ' rx="1"') + R(W - L, gy0 - 3 * u, POST, gy1 - gy0 + 3 * u, 'var(--dt-stile)', ' rx="1"')
            + R(PIL, top, 5 * u, gy1 - top, 'url(#dt-rt)') + R(W - PIL - 5 * u, top, 5 * u, gy1 - top, 'url(#dt-lt)');
    },
    // Switch: fixed-size wall plate. 1 button = rocker whose pressed half is hollowed; 2 buttons =
    // I / O push buttons, the one matching the state pressed in. On = indicator and accent halo.
    sw(c) {
        const { sh, W, H, u, p } = c, R = this.R, on = p >= 50, f = n => +n.toFixed(1);
        const S = Math.round(Math.min(H - 22 * u, 96 * u)), px = Math.round((W - S) / 2), py = Math.round((H - S) / 2) + 1, r = 9 * u, I = 11 * u;
        let s = R(0, 0, W, H, 'url(#dt-swall)');
        if (on) s += `<ellipse cx="${W / 2}" cy="${py + S / 2}" rx="${f(S * 1.25)}" ry="${f(S * .9)}" fill="url(#dt-spill)"/>`;
        s += R(px, py + 4 * u, S, S, '#000', ` rx="${r}" opacity=".22" filter="url(#dt-blur)"`) + R(px, py, S, S, 'url(#dt-plate)', ` rx="${r}"`)
            + R(px + .5, py + .5, S - 1, S - 1, 'none', ` rx="${r}" stroke="#fff" style="stroke-opacity:var(--sw-hi)"`) + R(px + .5, py + .5, S - 1, S - 1, 'none', ` rx="${r}" stroke="#000" stroke-opacity=".1"`)
            + R(px + I - 1.5, py + I - 1.5, S - 2 * I + 3, S - 2 * I + 3, '#000', ` rx="${6 * u}" opacity=".12"`);
        const led = (x, y, lit) => (lit ? `<circle cx="${f(x)}" cy="${f(y)}" r="${12 * u}" fill="url(#dt-led)"/>` : '') + R(x - 6 * u, y - 1.8 * u, 12 * u, 3.6 * u, lit ? 'var(--color-accent)' : 'var(--sw-off)', ` rx="${1.8 * u}"`);
        const h = S - 2 * I, y = py + I, rr = ` rx="${5 * u}"`;
        if (sh.shadeType === 9) {
            const x = px + I, w = h, mid = y + h / 2;
            s += R(x, y + 2 * u, w, h, '#000', `${rr} opacity=".25" filter="url(#dt-blur2)"`) + R(x, y, w, h, 'url(#dt-rock)', rr)
                + `<clipPath id="dts${c.id}">${R(x, y, w, h, '', rr)}</clipPath><g clip-path="url(#dts${c.id})">${R(x, on ? mid : y, w, h / 2, 'url(#dt-press)')}${R(x, on ? mid : mid - 5 * u, w, 5 * u, on ? 'url(#dt-dn)' : 'url(#dt-up)', ' opacity=".7"')}</g>`
                + R(x + 2, mid - .5, w - 4, 1, '#000', ' opacity=".14"') + R(x + 3, on ? y + 1 : mid + 1, w - 6, 1, '#fff', ' opacity=".8"') + led(x + w / 2, y + 9 * u, on);
        } else {
            const g = 6 * u, w = (S - 2 * I - g) / 2;
            [[px + I, 'I', on], [px + I + w + g, 'O', !on]].forEach(([x, lab, down]) => {
                s += (down ? R(x, y + 1, w, h - 1, 'url(#dt-rock)', rr) + R(x, y + 1, w, h - 1, 'url(#dt-press)', rr) + R(x, y + 1, w, 5 * u, 'url(#dt-dn)', ' opacity=".6"')
                    : R(x, y + 2 * u, w, h, '#000', `${rr} opacity=".25" filter="url(#dt-blur2)"`) + R(x, y, w, h, 'url(#dt-rock)', rr) + R(x + 2, y + 1, w - 4, 1, '#fff', ' opacity=".8"'))
                    + led(x + w / 2, y + 9 * u, down && lab === 'I') + `<text x="${f(x + w / 2)}" y="${f(y + h / 2 + 8 * u)}" text-anchor="middle" font-size="${f(15 * u)}" font-weight="800" fill="var(--sw-mark)">${lab}</text>`;
            });
        }
        return s;
    },
    gateArt(type, pos) {
        const p = pos / 100, swing = type === 12 || type === 15, right = type === 13 || type === 16;
        const tr = 'transition:transform .4s ease-in-out', ns = 'vector-effect="non-scaling-stroke"';
        const y = 19, h = 51, cy = y + h / 2, n = v => +v.toFixed(2);
        const rect = (x, ry, w, rh, fill, more = '') => `<rect x="${n(x)}" y="${n(ry)}" width="${n(w)}" height="${n(rh)}" fill="${fill}"${more}/>`;
        const leaf = (x, w, Q = rect) => {
            const lx = x + w * .38, lw = w * .62 - 3.2;
            return Q(x, y, w, h, 'var(--dt-panel)') + Q(x, y, w, .6, '#fff', ' opacity=".22"') + Q(x, y, w, 9, 'url(#dt-dn)', ' opacity=".5"')
                + Q(x, y, 2.2, h, 'var(--dt-stile)') + Q(x + w - 2.2, y, 2.2, h, 'var(--dt-stile)')
                + [.3, .45, .6].map(r => Q(lx - 1, y + h * r - 1.1, lw + 2, 2.2, 'var(--dt-led)', ' rx="1" style="opacity:var(--dt-glow)"') + Q(lx, y + h * r - .4, lw, .8, 'var(--dt-led)')).join('');
        };
        const L = 11, W = 78, hw = W / 2 - .6, mL = this.swingMap(L, hw, p, cy), mR = this.swingMap(L + W, hw, p, cy);
        const leaves = swing
            ? this.swingFan(L, hw, 1, p, cy, y + h) + this.swingFan(L + W, hw, -1, p, cy, y + h) + leaf(L, hw, (...a) => this.quad(mL, ...a)) + leaf(L + W - hw, hw, (...a) => this.quad(mR, ...a))
            : `<g style="transform:translateX(${((right ? 1 : -1) * (1 - p) * (W + 14)).toFixed(1)}px);${tr}">${leaf(L, W)}</g>`;
        const wall = (x) => `<rect x="${x}" y="11" width="7.6" height="59" fill="var(--dt-wall)"/><rect x="${x}" y="11" width="7.6" height="1.6" fill="var(--dt-wall2)"/>`;
        return `<svg class="dcard-art-svg" viewBox="0 0 100 76" preserveAspectRatio="none" aria-hidden="true"><rect width="100" height="76" fill="url(#dt-glass)"/><path d="M0 52Q8 44 16 50Q24 43 33 49Q42 42 52 48Q61 41 70 48Q80 42 88 49Q95 44 100 48V70H0Z" fill="var(--dt-hedge)"/><rect y="58" width="100" height="12" fill="var(--dt-lawn)"/><path d="M40 70L46 58H54L60 70Z" fill="var(--dt-path)"/><rect y="70" width="100" height="6" fill="var(--dt-ground)"/><path d="M0 72.6H100" stroke="var(--dt-wall2)" stroke-width="1" ${ns}/>`
            + leaves + wall(0) + wall(92.4)
            + `<rect x="7.6" y="14" width="3.6" height="58" rx=".8" fill="var(--dt-stile)"/><rect x="88.8" y="14" width="3.6" height="58" rx=".8" fill="var(--dt-stile)"/></svg>`;
    }
};
