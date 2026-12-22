// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
/* ESPSomfy-RTS — shared chrome of the GitHub Pages site (online/): icon sprite, header, footer,
 * light/dark theme and translation engine. A new page only needs a <script> in its <head>.
 *
 * Loaded in <head> as a classic (blocking) script: the theme must be set on <html> before the
 * first paint, or the page flashes light then switches. Header and footer heights are reserved
 * in CSS (--site-header-h / --site-footer-h), so injecting them shifts nothing.
 *
 * API used by the page scripts (js/geo.js, js/installer.js, ...):
 *     SiteLayout.ready              promise resolved after the first translated render
 *     SiteLayout.lang / .dict       active language and raw dictionary
 *     SiteLayout.t(key, tokens)     translated label, with {token} substitution
 *     SiteLayout.apply()            retranslates the document (after injecting markup)
 *     document 'i18n:changed'       fired on every translation, the first one included
 *
 * Per-page attributes on <body>:
 *     data-footer-key="..."   key of the footer text (default: security_text)
 *     data-nav="home"         marks the nav link of the current page
 */
'use strict';

(function () {
    // Must match the files in online/lang/; any other requested language falls back to
    // DEFAULT_LANG.
    const SUPPORTED_LANGS = ['en', 'fr', 'de', 'es', 'it', 'nl', 'pl', 'pt', 'cs', 'da', 'hu', 'sv', 'tr', 'uk'];
    const DEFAULT_LANG = 'en';

    // Each language is named in itself (a German reader looks for "Deutsch"), so these are not
    // translated.
    const LANG_NAMES = {
        en: 'English', fr: 'Français', de: 'Deutsch', es: 'Español',
        it: 'Italiano', nl: 'Nederlands', pl: 'Polski', pt: 'Português',
        cs: 'Čeština', da: 'Dansk', hu: 'Magyar', sv: 'Svenska', tr: 'Türkçe', uk: 'Українська',
    };

    const SITE_ROOT = new URL('../', document.currentScript.src);
    const DOC_URL = new URL('guide/', SITE_ROOT).href;
    const HOME_URL = SITE_ROOT.href;

    const STORE_THEME = 'espsomfy-theme';
    const STORE_LANG = 'espsomfy-lang';

    let dict = {};
    let lang = DEFAULT_LANG;

    /* ------------------------------------------------------------------ Local storage */

    // Some browsers throw on any localStorage access in private browsing: the site must keep
    // working without remembered preferences.
    function readStore(key) {
        try { return window.localStorage.getItem(key); } catch (e) { return null; }
    }

    function writeStore(key, value) {
        try { window.localStorage.setItem(key, value); } catch (e) { /* preference not remembered */ }
    }

    /* ------------------------------------------------------------------ Light/dark theme */

    // The effective theme (stored choice, else system setting) is always written on <html>, so
    // style.css needs a single set of dark variables.
    function systemTheme() {
        return window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches
            ? 'dark' : 'light';
    }

    function currentTheme() {
        return document.documentElement.getAttribute('data-theme') === 'dark' ? 'dark' : 'light';
    }

    function initTheme() {
        const stored = readStore(STORE_THEME);
        const theme = (stored === 'light' || stored === 'dark') ? stored : systemTheme();
        document.documentElement.setAttribute('data-theme', theme);

        // Until the visitor picks a theme here, the page follows the system live.
        if (!window.matchMedia) return;
        const mq = window.matchMedia('(prefers-color-scheme: dark)');
        const follow = () => {
            if (readStore(STORE_THEME)) return;
            document.documentElement.setAttribute('data-theme', systemTheme());
            updateThemeButton();
        };
        if (mq.addEventListener) mq.addEventListener('change', follow);
        else if (mq.addListener) mq.addListener(follow);
    }

    function toggleTheme() {
        const next = currentTheme() === 'dark' ? 'light' : 'dark';
        document.documentElement.setAttribute('data-theme', next);
        writeStore(STORE_THEME, next);
        updateThemeButton();
    }

    // The button shows the target theme, not the current one: the moon in light theme.
    function updateThemeButton() {
        const btn = document.getElementById('siteThemeBtn');
        if (!btn) return;
        const goingDark = currentTheme() === 'light';
        const icon = goingDark ? '#svg-moon' : '#svg-sun';
        const label = t(goingDark ? 'nav_to_dark' : 'nav_to_light');
        btn.innerHTML = `<svg class="site-nav-icon" width="20" height="20"><use href="${icon}"/></svg>`;
        btn.setAttribute('aria-label', label);
        btn.setAttribute('title', label);
    }

    /* ------------------------------------------------------------------ Translations */

    // Priority: ?lang=xx in the URL (passed by the device UI, where the user already chose a
    // language), then the choice stored here, then the browser language, then DEFAULT_LANG.
    function resolveLang() {
        const asked = new URLSearchParams(window.location.search).get('lang');
        const candidates = [asked, readStore(STORE_LANG), (navigator.language || '')].map(
            (v) => (v || '').toLowerCase().slice(0, 2)
        );
        return candidates.find((c) => SUPPORTED_LANGS.includes(c)) || DEFAULT_LANG;
    }

    // ?lang=xx counts as a choice: stored so it follows the visitor across pages, then removed
    // from the address bar.
    function adoptUrlLang() {
        const url = new URL(window.location.href);
        if (!url.searchParams.has('lang')) return;
        const asked = (url.searchParams.get('lang') || '').toLowerCase().slice(0, 2);
        if (SUPPORTED_LANGS.includes(asked)) writeStore(STORE_LANG, asked);
        url.searchParams.delete('lang');
        window.history.replaceState(null, '', url);
    }

    async function fetchDict(code) {
        const res = await fetch(new URL(`lang/${code}.json`, SITE_ROOT));
        if (!res.ok) throw new Error(`lang/${code}.json: HTTP ${res.status}`);
        return res.json();
    }

    // A missing dictionary falls back to DEFAULT_LANG, then to the labels hard-coded in the HTML,
    // never to a mix.
    async function loadDict(code) {
        try {
            dict = await fetchDict(code);
            lang = code;
            return;
        } catch (err) {
            console.warn('Language unavailable, falling back to', DEFAULT_LANG, err);
        }
        if (code === DEFAULT_LANG) return;
        try {
            dict = await fetchDict(DEFAULT_LANG);
            lang = DEFAULT_LANG;
        } catch (err) {
            console.error('No dictionary could be loaded, keeping the HTML labels', err);
        }
    }

    // Falls back to the key itself; should not happen, tools/version_docs.py --check keeps all
    // dictionaries on the same key set.
    function t(key, tokens) {
        let s = dict[key] !== undefined ? dict[key] : key;
        if (tokens) {
            for (const [k, v] of Object.entries(tokens)) s = s.replaceAll(`{${k}}`, v);
        }
        return s;
    }

    // The documentation exists in French and English only: every other language gets the English
    // one. Runs after the data-i18n pass, which recreates the links held in the dictionaries.
    function localizeDocLinks() {
        const target = lang === 'fr' ? DOC_URL : `${DOC_URL}en/`;
        document.querySelectorAll('a[href]').forEach((a) => {
            if (!a.href.startsWith(DOC_URL)) return;
            a.href = target + a.href.slice(DOC_URL.length).replace(/^en\//, '');
        });
    }

    // innerHTML on purpose: some values hold markup (security_text, footer_credit), and the
    // dictionaries ship with the site.
    function apply() {
        document.documentElement.lang = lang;
        document.querySelectorAll('[data-i18n]').forEach((el) => {
            const key = el.getAttribute('data-i18n');
            if (dict[key] !== undefined) el.innerHTML = dict[key];
        });
        localizeDocLinks();
        document.querySelectorAll('[data-i18n-placeholder]').forEach((el) => {
            const key = el.getAttribute('data-i18n-placeholder');
            if (dict[key] !== undefined) el.placeholder = dict[key];
        });
        // Icon-only controls (home, language) need an aria-label, or screen readers announce an
        // empty link.
        document.querySelectorAll('[data-i18n-label]').forEach((el) => {
            const key = el.getAttribute('data-i18n-label');
            if (dict[key] === undefined) return;
            el.setAttribute('aria-label', dict[key]);
            if (el.hasAttribute('title')) el.setAttribute('title', dict[key]);
        });
        const code = document.querySelector('.site-lang-code');
        if (code) code.textContent = lang.toUpperCase();
        updateThemeButton();
        document.dispatchEvent(new CustomEvent('i18n:changed', { detail: { lang } }));
    }

    async function setLang(code) {
        if (!SUPPORTED_LANGS.includes(code) || code === lang) return;
        await loadDict(code);
        writeStore(STORE_LANG, lang);
        apply();
    }

    /* ------------------------------------------------------------------ Header and footer */

    function buildSprite() {
        const svg = document.createElement('div');
        // The logo gradient lives outside the sprite: a gradient inside a display:none <svg> is
        // not reliably referenceable.
        svg.innerHTML = `
        <svg width="0" height="0" style="position:absolute" aria-hidden="true">
          <defs><linearGradient id="logo-s" gradientUnits="userSpaceOnUse" x1="15.5" x2="35.2"><stop offset="0" stop-color="#3a9cf0"/><stop offset="1" stop-color="#36b4ff"/></linearGradient></defs>
        </svg>
        <svg class="site-sprite" aria-hidden="true">
          <symbol id="svg-logo" viewBox="0 0 36 36">
            <path fill="#1d7be6" d="M0 32.5V15.6q0-1.5 1.2-2.5L13.6 3l5.5 6L8 19.9v12.6q0 1.5-1.5 1.5h-5Q0 34 0 32.5z"/>
            <path fill="#145bb9" d="M0 23.4l8-3.5V34H1.5Q0 34 0 32.5z"/>
            <path fill="#30a7fa" d="M13.6 3q1.2-1 2.6-1h3.9q1.3 0 2.3.8L36 14.2v6.7L19.1 9z"/>
            <path fill="#165eaf" d="M13.6 3l5.5 6-1.2 1.2-5.6-6.2z"/>
            <g fill="url(#logo-s)"><path d="M16 17h12.5l3 2H16z"/><rect x="16" y="21" width="19" height="2" rx=".25"/><rect x="16" y="25" width="19" height="2" rx=".25"/><rect x="16" y="29" width="19" height="2" rx=".25"/></g>
            <g fill="#3a9df1"><rect x="32" y="21" width="3" height="2" rx=".25"/><rect x="32" y="25" width="3" height="2" rx=".25"/><rect x="32" y="29" width="3" height="2" rx=".25"/></g>
            <path fill="#2386ec" d="M16 18.34h14.51l.99.66H16zM16 22.34h16V23H16.25q-.25 0-.25-.25zM16 26.34h16V27H16.25q-.25 0-.25-.25zM16 30.34h16V31H16.25q-.25 0-.25-.25z"/>
            <path fill="#2276d6" d="M32 22.34h3v.41q0 .25-.25.25H32zM32 26.34h3v.41q0 .25-.25.25H32zM32 30.34h3v.41q0 .25-.25.25H32z"/>
          </symbol>
          <symbol id="svg-home" viewBox="0 0 48 48 ">
            <path fill="currentColor" d="M46 22.9l-7-6.7V6c0-.8-.7-1.5-1.5-1.5h-4.5c-.8 0-1.5.7-1.5 1.5v3l-5.4-5.2a3.1 3.1 0 0 0-4.1 0L2 22.9c-.6.6-.7 1.5-.1 2.1s1.5.6 2.1 0L23.5 6.5a.7.7 0 0 1 1 0l19.6 18.5c.6.6 1.5.6 2.1 0s.6-1.5-.3-2.1zM24.5 9.5a.7.7 0 0 0-1 0L6.2 26c-.2.2-.2.4-.2.5L6 42a3 3 0 0 0 3 3h9a1.5 1.5 0 0 0 1.5-1.5V30.8a.7.7 0 0 1 .8-.8h7.5a.7.7 0 0 1 .7.8V43.5a1.5 1.5 0 0 0 1.5 1.5h9a3 3 0 0 0 3-3V26c0-.1-.1-.3-.2-.5L24.5 9.5z"/>
          </symbol>
          <symbol id="svg-doc" viewBox="0 0 24 24">
            <g fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="1.5">
            <path d="M4 16V8c0-2.828 0-4.243.879-5.121C5.757 2 7.172 2 10 2h4.172c.408 0 .613 0 .797.076c.183.076.328.22.617.51l3.828 3.828c.29.29.434.434.51.618c.076.183.076.388.076.796V16c0 2.828 0 4.243-.879 5.121C18.243 22 16.828 22 14 22h-4c-2.828 0-4.243 0-5.121-.879C4 20.243 4 18.828 4 16m4-5h8m-8 3h8m-8 3h4.17" />
            </g>
          </symbol>
          <symbol id="svg-globe" viewBox="0 0 24 24">
            <path fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M2 5h14M9 2v3m4 0q-2 8-9 11m2-7q2 4 6 6m1 7l5-11l5 11m-1.4-3h-7.2" />
          </symbol>
          <symbol id="svg-sun" viewBox="0 0 24 24">
            <path fill="currentColor" d="M12 7a5 5 0 1 0 0 10a5 5 0 0 0 0-10m0 8a3 3 0 1 1 0-6a3 3 0 0 1 0 6"/>
            <path fill="currentColor" d="M11 1h2v3h-2zm0 19h2v3h-2zM1 11h3v2H1zm19 0h3v2h-3zM3.5 4.93l1.42-1.42l2.12 2.12L5.62 7.05zm13.46 13.46l1.41-1.41l2.12 2.12l-1.41 1.41zM5.62 16.95l1.42 1.41l-2.12 2.12l-1.42-1.41zM18.37 3.51l1.41 1.42l-2.12 2.12l-1.41-1.42z"/>
          </symbol>
          <symbol id="svg-moon" viewBox="0 0 24 24">
            <path fill="currentColor" d="M12.34 2.02A10 10 0 1 0 22 13.66A8 8 0 0 1 12.34 2.02"/>
          </symbol>
          <symbol id="svg-lock" viewBox="0 0 24 24">
            <path fill="currentColor" d="M18 8h-1V6c0-2.76-2.24-5-5-5S7 3.24 7 6v2H6c-1.1 0-2 .9-2 2v10c0 1.1.9 2 2 2h12c1.1 0 2-.9 2-2V10c0-1.1-.9-2-2-2m-6 9c-1.1 0-2-.9-2-2s.9-2 2-2s2 .9 2 2s-.9 2-2 2M9 8V6c0-1.66 1.34-3 3-3s3 1.34 3 3v2z"/>
          </symbol>
        </svg>`;
        const frag = document.createDocumentFragment();
        frag.append(...svg.children);
        return frag;
    }

    // The language shows as its code ("FR") with the real <select> invisible on top: the open
    // list keeps the full names, and the bar fits at 360px without a folded menu.
    function buildHeader() {
        const header = document.createElement('header');
        header.className = 'site-header';
        header.innerHTML = `
        <div class="site-brand">
          <svg class="site-brand-logo" width="48" height="48"><use href="#svg-logo"/></svg>
          <span class="site-brand-name">ESPSomfy-RTS</span>
        </div>
        <div class="site-actions">
          <nav class="site-nav">
            <a class="site-nav-link" href="${DOC_URL}" target="_blank" rel="noopener noreferrer"
               title="" data-i18n-label="nav_doc">
              <svg class="site-nav-icon" width="18" height="18"><use href="#svg-doc"/></svg>
              <span class="site-nav-label" data-i18n="nav_doc">Documentation</span>
            </a>
            <div class="site-lang">
              <svg class="site-nav-icon" width="18" height="18"><use href="#svg-globe"/></svg>
              <span class="site-lang-code" aria-hidden="true"></span>
              <select class="site-lang-select" id="siteLangSelect" title="" data-i18n-label="nav_lang"></select>
            </div>
          </nav>
          <button type="button" class="site-nav-link is-icon-only" id="siteThemeBtn" title=""></button>
          <a class="site-nav-link is-icon-only site-home-link" id="siteHomeLink" href="${HOME_URL}"
             title="" data-i18n-label="nav_home">
            <svg class="site-nav-icon" width="20" height="20"><use href="#svg-home"/></svg>
          </a>
        </div>`;
        return header;
    }

    // The footer is fixed, so the space below the content is reserved by --site-footer-h (body
    // padding in style.css). On mobile its text wraps to 2-3 lines depending on language and
    // width, so the real height is measured and published; otherwise the page end hides under it.
    function mesurerFooter(footer) {
        const publier = () => {
            const h = Math.ceil(footer.getBoundingClientRect().height);
            if (h) document.documentElement.style.setProperty('--site-footer-h', h + 'px');
        };
        publier();
        // Covers language change, screen rotation and window resize at once.
        if (window.ResizeObserver) new ResizeObserver(publier).observe(footer);
        else window.addEventListener('resize', publier);
    }

    // The left text belongs to the page (data-footer-key on <body>): privacy note, or firmware
    // origin on the installer.
    function buildFooter() {
        const key = document.body.getAttribute('data-footer-key') || 'security_text';
        const footer = document.createElement('footer');
        footer.className = 'site-footer';
        footer.innerHTML = `
        <span class="site-footer-item">
          <svg class="site-footer-icon" width="14" height="14"><use href="#svg-lock"/></svg>
          <span data-i18n="${key}"></span>
        </span>
        <span class="site-footer-sep" aria-hidden="true">·</span>
        <span class="site-footer-item site-footer-credit" data-i18n="footer_credit"></span>`;
        return footer;
    }

    function buildLangSelect() {
        const sel = document.getElementById('siteLangSelect');
        if (!sel) return;
        sel.innerHTML = '';
        SUPPORTED_LANGS.forEach((code) => {
            const opt = document.createElement('option');
            opt.value = code;
            opt.textContent = LANG_NAMES[code] || code.toUpperCase();
            sel.appendChild(opt);
        });
        sel.value = lang;
        sel.addEventListener('change', () => setLang(sel.value));
    }

    function injectChrome() {
        document.body.prepend(buildHeader());
        const footer = buildFooter();
        document.body.appendChild(footer);
        mesurerFooter(footer);
        // Sprite at the end of <body>, like the one in each page: <use> resolves its target
        // anywhere in the document.
        document.body.appendChild(buildSprite());
        buildLangSelect();
        // On the home page the CSS hides the home link; aria-current is set anyway so the link
        // stays meaningful if that rule goes away.
        const current = document.body.getAttribute('data-nav');
        if (current === 'home') {
            const link = document.getElementById('siteHomeLink');
            if (link) link.setAttribute('aria-current', 'page');
        }
        document.getElementById('siteThemeBtn').addEventListener('click', toggleTheme);
    }

    /* ------------------------------------------------------------------ Startup */

    initTheme();

    const domReady = new Promise((resolve) => {
        if (document.readyState === 'loading') {
            document.addEventListener('DOMContentLoaded', resolve, { once: true });
        } else {
            resolve();
        }
    });

    // The dictionary fetch starts before DOMContentLoaded so both waits overlap.
    lang = resolveLang();
    adoptUrlLang();
    const dictReady = loadDict(lang);

    const ready = Promise.all([dictReady, domReady]).then(() => {
        injectChrome();
        apply();
    });

    window.SiteLayout = {
        ready,
        apply,
        t,
        setLang,
        get lang() { return lang; },
        get dict() { return dict; },
        get supportedLangs() { return SUPPORTED_LANGS.slice(); },
    };
})();
