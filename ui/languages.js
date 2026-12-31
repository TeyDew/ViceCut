// Les langues. Le mod est écrit en français ; ce qui s'affiche passe ici juste avant d'être dessiné, et translations.js donne chaque phrase
// dans les autres langues. Rien d'autre dans le code n'a à y penser, et changer de langue se voit aussitôt, sans rien recharger.
// Tout nouveau texte se traduit dans translations.js : node --expose-internals tests/test_languages.mjs dit ce qui manque.
const LANGUES = [['en', 'English'], ['fr', 'Français'], ['es', 'Español'], ['de', 'Deutsch'], ['it', 'Italiano'], ['pt', 'Português (Brasil)']];
const Langue = {
  code: 'en',
  exacts: new Map(),    // phrase française -> traduction
  modeles: [],          // phrases à trous : [expression, traduction, rangs des trous]
  gardees: new Map(),   // ce qui a déjà été cherché
  manque: new Set(),    // ce qui n'a pas de traduction, pour l'essai
  ecrits: new WeakMap(), // nœud ou élément -> { ce que le code a écrit, ce qui est affiché }
  ATTRIBUTS: ['title', 'aria-label', 'placeholder', 'alt'],

  /** L'anglais d'abord. Ceux qui avaient déjà ViceCut avant les langues le gardent en français. */
  premiere() {
    const l = localStorage.getItem('langue');
    if (LANGUES.some(([c]) => c === l)) return l;
    const c = localStorage.getItem('film') ? 'fr' : 'en';
    localStorage.setItem('langue', c);
    return c;
  },
  charger(code) {
    this.code = code; this.exacts.clear(); this.gardees.clear(); this.manque.clear(); this.modeles = [];
    document.documentElement.lang = code === 'pt' ? 'pt-BR' : code;
    const n = LANGUES.filter(([c]) => c !== 'fr').findIndex(([c]) => c === code);
    if (n >= 0) for (const l of TEXTES.split('\n')) {
      const p = l.split('|');
      if (p.length < 6) continue;
      if (!/\{\d\}|#\d/.test(p[0])) { this.exacts.set(p[0], p[n + 1]); continue; }
      // {0} : n'importe quoi, traduit à son tour ; #0 : un nombre.
      const rangs = [], motif = p[0].replace(/[.*+?^$()|[\]\\]/g, '\\$&').replace(/\{(\d)\}|#(\d)/g, (_, a, b) => { rangs.push(a ?? b); return a ? '(.+?)' : '([−-]?\\d[\\d ,.:]*?)'; });
      this.modeles.push([new RegExp(`^${motif}$`, 's'), p[n + 1], rangs, p[0].replace(/\{\d\}/g, '').replace(/#\d/g, '#').length]);
    }
    this.modeles.sort((a, b) => b[3] - a[3]);
    document.documentElement.style.setProperty('--sans-photo', JSON.stringify(this.dire('Pas de photo')));
    hote.envoyer({ t: 'langue', dits: Object.fromEntries(DITS_HOTE.map((x) => [x, this.dire(x)])) });
  },
  choisir(code) {
    if (code === this.code || !LANGUES.some(([c]) => c === code)) return;
    localStorage.setItem('langue', code); this.charger(code); this.tout();
  },

  // ------------------------------------------------------------ les phrases
  nombres(s) { return this.code === 'en' ? s.replace(/(\d),(\d)/g, '$1.$2').replace(/(\d)[ \u00a0\u202f](?=\d{3}(?!\d))/g, '$1,').replace(/(\d)[ \u00a0]%/g, '$1%') : s; },
  chercher(s) {
    const e = this.exacts.get(s);
    if (e != null) return e;
    if (!/\p{L}{2}|\d \p{L}/u.test(s)) return this.nombres(s);
    const p = s[0].toLowerCase() + s.slice(1), n = p !== s && this.exacts.get(p);  // « Beige », tiré de « beige »
    if (n) return n[0].toUpperCase() + n.slice(1);
    if (/^\p{Lu}.* (clair|foncé|rosé|doré|vert|bleu|violet)$/u.test(s)) { const c = this.chercher(s[0].toLowerCase() + s.slice(1)); if (c) return c[0].toUpperCase() + c.slice(1); }  // une couleur en tête de phrase
    // « fumée », tiré de « Fumée »
    const g = s[0].toUpperCase() + s.slice(1), m = g !== s && this.exacts.get(g);
    if (m) return this.code === 'de' ? m : m[0].toLowerCase() + m.slice(1);
    for (const [r, vers, rangs] of this.modeles) {
      const x = r.exec(s);
      if (!x) continue;
      const v = {}; rangs.forEach((n, i) => { v[n] = this.chercher(x[i + 1]) ?? this.nombres(x[i + 1]); });
      return vers.replace(/\{(\d)\}|#(\d)/g, (_, a, b) => v[a ?? b]);
    }
    const k = /^(.*\p{L}|.*\p{L} \d+) (\d+|\(\d+\))$/u.exec(s), q = k && this.chercher(k[1]);  // « Lumière 2 »
    if (q != null) return `${q} ${k[2]}`;
    // Une suite de morceaux connus : « Femme, à la plage », « , figée », « Freins : »
    const b = /^([\s,;:.(‹]*)(.*?)([\s,;:.…)›]*)$/s.exec(s);
    if (b[2] && b[2] !== s) { const x = this.chercher(b[2]); if (x != null) return (this.code === 'en' ? b[1].replace(/ :/, ':') : b[1]) + x + b[3].replace(/^ :/, ':'); }
    for (const c of ['\n', ' / ', ', ', ' : ', ' ']) {
      const l = s.split(c);
      if (l.length < 2 || (c === ' ' && !/^[−-]?[\d ,.]+$/.test(l.slice(0, -1).join(' ')))) continue;
      const t = l.map((x) => (x ? this.chercher(x) : x));
      if (t.every((x) => x != null)) return t.join(c === ' : ' ? ': ' : c);
    }
    return null;
  },
  /** Une phrase dans la langue choisie ; ce qui n'est pas du mod (un nom donné par le joueur) reste tel quel. */
  dire(s) {
    if (this.code === 'fr' || !s) return s;
    let d = this.gardees.get(s);
    if (d == null) {
      const [, a, m, b] = /^(\s*)(.*?)(\s*)$/s.exec(s), u = m.replace(/[^\S\n]+/g, ' ');
      let c = m && (this.chercher(u.replace(/\n/g, ' ')) ?? this.chercher(u));
      if (c == null) {
        // « Fixée, Ganado » : ce qui se traduit, sans toucher aux noms propres.
        const g = /\n/.test(u) ? '\n' : ', ', l = u.split(g).map((x) => this.chercher(x));
        if (l.length > 1 && l.some((x) => x != null)) c = u.split(g).map((x, i) => l[i] ?? x).join(g);
        this.manque.add(m);
      }
      d = c == null ? s : a + c + b;
      if (this.gardees.size > 6000) this.gardees.clear();
      this.gardees.set(s, d);
    }
    return d;
  },
  /** Un nom que le joueur a pu changer : seuls ceux que ViceCut donne lui-même se traduisent. */
  nom(s) { return /^(Film sans titre|Caméra|Lumière|Repère|Piste)( \d+)?( \(copie\))?$|^\d+ \S+ (\d+ )?à \d+ h \d\d$/.test(s) ? this.dire(s) : s; },

  // ------------------------------------------------------------ la page
  texte(n) {
    const e = this.ecrits.get(n), d = n.data;
    if (e && e.mis === d) return;
    if (!/\p{L}{2}|\d \p{L}|\d[,\u00a0 ][\d%]/u.test(d)) return;
    const mis = n.parentElement?.closest('[data-brut], nom-clip') ? this.nom(d) : this.dire(d);
    if (mis !== d) { this.ecrits.set(n, { de: d, mis }); n.data = mis; } else if (e) this.ecrits.delete(n);
  },
  attribut(el, a) {
    const d = el.getAttribute(a);
    if (!d) return;
    let e = this.ecrits.get(el);
    if (e?.[a]?.mis === d) return;
    const mis = this.dire(d);
    if (mis === d) { if (e) delete e[a]; return; }
    if (!e) this.ecrits.set(el, e = {});
    e[a] = { de: d, mis }; el.setAttribute(a, mis);
  },
  /** Un champ où ViceCut a mis un nom de lui (« Caméra 2 ») le montre dans la langue choisie. Ce que l'on tape n'est jamais touché. */
  champ(el) {
    if (el.type !== 'text' || !el.value || document.activeElement === el) return;
    const v = this.ecrits.get(el)?.valeur?.de ?? el.value, mis = el.classList.contains('nom') ? this.dire(v) : this.nom(v);
    if (mis === el.value) return;
    const e = this.ecrits.get(el) || {}; e.valeur = { de: v, mis }; this.ecrits.set(el, e); el.value = mis;
  },
  element(el) {
    if (el.nodeType === 3) return this.texte(el);
    if (el.nodeType !== 1) return;
    const un = (x) => { for (const a of this.ATTRIBUTS) if (x.hasAttribute(a)) this.attribut(x, a); if (x.localName === 'input') this.champ(x); };
    un(el);
    const w = document.createTreeWalker(el, 5);
    for (let n = w.nextNode(); n; n = w.nextNode()) if (n.nodeType === 3) this.texte(n); else un(n);
  },
  /** Toute la page dans la nouvelle langue, à partir de ce que le code avait écrit. */
  tout() {
    const w = document.createTreeWalker(document.documentElement, 5);
    for (let n = w.currentNode; n; n = w.nextNode()) {
      const e = this.ecrits.get(n);
      if (!e) continue;
      this.ecrits.delete(n);
      if (n.nodeType === 3) { if (e.mis === n.data) n.data = e.de; continue; }
      for (const a of this.ATTRIBUTS) if (e[a] && n.getAttribute(a) === e[a].mis) n.setAttribute(a, e[a].de);
      if (e.valeur && n.value === e.valeur.mis) n.value = e.valeur.de;
    }
    if (this.code !== 'fr') this.element(document.body);
    this.guet.takeRecords();
  },
  /** Le navigateur prévient avant de dessiner : une phrase en français n'apparaît jamais, même une image. */
  brancher() {
    this.guet = new MutationObserver((l) => {
      if (this.code === 'fr') return;
      for (const m of l) {
        if (m.type === 'childList') { for (const n of m.addedNodes) if (n.isConnected) this.element(n); }
        else if (m.type === 'characterData') this.texte(m.target);
        else this.attribut(m.target, m.attributeName);
      }
      this.guet.takeRecords();
    });
    this.guet.observe(document.documentElement, { subtree: true, childList: true, characterData: true, attributes: true, attributeFilter: this.ATTRIBUTS });
    this.charger(this.premiere());
  },
};
/** Ce que le programme affiche lui-même : la bande de l'enregistrement et les fenêtres de Windows. */
const DITS_HOTE = ['Arrêter', 'Refaire', 'Maintenir', 'Lancer', 'Menu', 'Le clip se met en place', 'Prépare-toi', 'Attendre encore', 'Où ranger les vidéos de ViceCut', 'Musiques et vidéos', 'Tous les fichiers', 'Choisis une musique', 'Importer', 'Choisir ce dossier'];
Langue.brancher();
