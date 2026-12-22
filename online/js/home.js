// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
/* ESPSomfy-RTS — home page: screenshot carousel and latest-version badge. */
'use strict';

(function () {
    const car = document.getElementById('homeCar');
    const slides = [...car.querySelectorAll('.home-slide')];
    const cats = [...document.querySelectorAll('#homeCarCats button')];
    const dots = document.getElementById('homeCarDots');
    let cur = 0;

    function caption(slide) {
        const cap = slide.querySelector('figcaption');
        return { t: cap.querySelector('b').textContent, d: cap.querySelector('span').textContent };
    }

    function go(n) {
        cur = (n + slides.length) % slides.length;
        const cat = slides[cur].dataset.c;
        slides.forEach((s, i) => s.classList.toggle('is-on', i === cur));
        cats.forEach((b) => b.setAttribute('aria-current', String(b.dataset.c === cat)));
        // Dots only cover the current category: nine dots in a row are unreadable.
        const mine = slides.map((s, i) => [s, i]).filter(([s]) => s.dataset.c === cat);
        dots.replaceChildren(...mine.map(([s, i]) => {
            const b = document.createElement('button');
            b.type = 'button';
            b.setAttribute('aria-label', caption(s).t);
            b.setAttribute('aria-current', String(i === cur));
            b.addEventListener('click', () => go(i));
            return b;
        }));
        const c = caption(slides[cur]);
        document.getElementById('homeCarT').textContent = c.t;
        document.getElementById('homeCarD').textContent = c.d;
    }

    cats.forEach((b) => b.addEventListener('click', () => go(slides.findIndex((s) => s.dataset.c === b.dataset.c))));
    car.querySelector('.is-prev').addEventListener('click', () => go(cur - 1));
    car.querySelector('.is-next').addEventListener('click', () => go(cur + 1));
    car.addEventListener('keydown', (e) => {
        if (e.key === 'ArrowLeft') go(cur - 1);
        if (e.key === 'ArrowRight') go(cur + 1);
    });
    let x0 = null;
    car.addEventListener('touchstart', (e) => { x0 = e.touches[0].clientX; }, { passive: true });
    car.addEventListener('touchend', (e) => {
        if (x0 === null) return;
        const dx = e.changedTouches[0].clientX - x0;
        if (Math.abs(dx) > 40) go(cur + (dx < 0 ? 1 : -1));
        x0 = null;
    });

    // Screenshots exist in French and English only: every other language gets the English ones.
    const shots = [...document.querySelectorAll('img[src^="img/accueil/"]')].map((img) => [img, img.getAttribute('src').split('/').pop()]);
    function localizeShots() {
        const dir = SiteLayout.lang === 'fr' ? 'img/accueil/' : 'img/accueil/en/';
        shots.forEach(([img, name]) => { if (img.getAttribute('src') !== dir + name) img.src = dir + name; });
    }

    localizeShots();
    go(0);
    document.addEventListener('i18n:changed', () => { localizeShots(); go(cur); });

    // Same catalogue as the installer, published by pages.yml: missing locally, so the badge
    // just stays hidden.
    let version = null;
    function showVersion() {
        if (!version || !window.SiteLayout) return;
        document.getElementById('homeVersionText').textContent = SiteLayout.t('home_version', { v: version });
        document.getElementById('homeVersion').hidden = false;
    }
    fetch('manifests/index.json', { cache: 'no-cache' })
        .then((r) => (r.ok ? r.json() : null))
        .then((cat) => {
            // Only a stable v3 release is announced: no prerelease, no older line.
            const stable = cat && (cat.versions || []).find((v) => !v.prerelease && v.majeur >= 3);
            if (!stable) return;
            version = stable.tag;
            SiteLayout.ready.then(showVersion);
        })
        .catch(() => {});
    document.addEventListener('i18n:changed', showVersion);

    // Language tiles: keep the header select in sync; setLang stores the choice.
    const tiles = [...document.querySelectorAll('#homeLangs .home-lang')];
    const markLang = () => tiles.forEach((t) => t.setAttribute('aria-pressed', String(t.dataset.lang === SiteLayout.lang)));
    tiles.forEach((t) => t.addEventListener('click', () => {
        const sel = document.getElementById('siteLangSelect');
        if (sel && [...sel.options].some((o) => o.value === t.dataset.lang)) sel.value = t.dataset.lang;
        SiteLayout.setLang(t.dataset.lang);
    }));
    document.addEventListener('i18n:changed', markLang);
})();
