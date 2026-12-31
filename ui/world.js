// L'heure et la météo du film. Chaque morceau a les siennes : { h, mn, ref, fige, meteo }, absentes tant qu'il garde celles de l'enregistrement ;
// et la neige, de 0 à 100 : { sol, flocons }.
// `ref` : l'instant du clip où il est h:mn. Un morceau coupé en deux continue ainsi la même journée.
const CIEL_NEIGE = 'AM_HighPressure';  // le ciel de « Neige », y compris des films d'avant la 1.39.5, qui ont gardé leur ciel couvert
const METEOS = [
  ['AM_HighPressure', 'Grand bleu'], ['AM_Sunny', 'Ensoleillé'], ['AM_Clear', 'Dégagé'], ['AM_Scattered_Clouds', 'Quelques nuages'], ['AM_Clouds', 'Nuageux'],
  ['AM_Overcast', 'Couvert'], ['AM_Mixed_Heavy', 'Ciel lourd'], ['AM_VeryHaze', 'Brume de chaleur'], ['AM_Misty', 'Brume'], ['AM_Fog', 'Brouillard'], ['AM_VeryFoggy', 'Brouillard épais'],
  ['AM_Drizzle', 'Bruine'], ['AM_Rain', 'Pluie'], ['AM_HeavyRain', 'Forte pluie'], ['AM_Thunder_Storm', 'Orage'], ['AM_Tropical_Storm', 'Tempête tropicale'], ['AM_Hurricane', 'Ouragan'],
];
/** L'empreinte d'un nom, comme le jeu la calcule. */
function empreinte(nom) {
  let h = 0;
  for (const c of nom.toLowerCase()) { h = (h + c.charCodeAt(0)) >>> 0; h = (h + (h << 10)) >>> 0; h = (h ^ (h >>> 6)) >>> 0; }
  h = (h + (h << 3)) >>> 0; h = (h ^ (h >>> 11)) >>> 0;
  return (h + (h << 15)) >>> 0;
}
const ALLURE = 30;  // secondes dans le jeu pour une seconde de clip

const Monde = {
  tenu: false,   // on glisse un réglage : le panneau ne se redessine pas sous la souris
  /** Le morceau que l'on règle : celui qui est choisi, sinon celui sous la tête de lecture. */
  morceau() { return places().find((m) => m.id === S.choix) || morceauA(S.t); },
  /** L'heure au début du morceau, en minutes. */
  minutes(m, p = prise(m.prise)) {
    const w = m.monde;
    if (w?.h == null) { const [h, mn, s] = (p?.heure || '12:00:00').split(':').map(Number); return h * 60 + mn + ((s || 0) + m.de * ALLURE) / 60; }
    return w.h * 60 + w.mn + (w.fige ? 0 : ((m.de - w.ref) * ALLURE) / 60);
  },
  texte: (mn) => { const t = ((Math.floor(mn + 1e-6) % 1440) + 1440) % 1440; return [Math.floor(t / 60), t % 60]; },
  /** Fait-il jour ? */
  jour(m) { const h = this.minutes(m) / 60 % 24; return h > 6.3 && h < 19.7; },
  heure(m) { const [h, mn] = this.texte(this.minutes(m)); return `${String(h).padStart(2, '0')}:${String(mn).padStart(2, '0')}`; },
  meteo: (m) => (m.monde?.flocons ? 'Neige' : METEOS.find(([id]) => id === m.monde?.meteo)?.[1]),
  /** Il neige : le grand bleu, des flocons, et le sol se couvre s'il ne l'était pas. */
  mettreMeteo(v) {
    this.changer((w) => { if (v === 'neige') { w.meteo = CIEL_NEIGE; w.flocons = 60; w.sol ||= 80; } else { w.meteo = v; delete w.flocons; } });
    majGauche(); majFiche(); Temps.dessiner();
    if (v === 'neige') document.getElementById('m-sol')?.scrollIntoView({ block: 'nearest' }); // ses réglages sont sous la liste, souvent hors du panneau
  },
  enneiger(oui) { this.changer((w) => { if (oui) w.sol = 80; else delete w.sol; }); majGauche(); majFiche(); Temps.dessiner(); },
  ordre(m) {
    const w = m?.monde;
    if (!w || (w.h == null && !w.meteo && !w.sol)) return '';
    return `${(w.ref || 0).toFixed(3)} ${w.h ?? -1} ${w.mn ?? 0} ${w.fige ? 1 : 0} ${w.flocons || w.meteo ? empreinte(w.flocons ? CIEL_NEIGE : w.meteo).toString(16) : 0}${w.sol || w.flocons ? ` ${((w.sol || 0) / 100).toFixed(3)} ${((w.flocons || 0) / 100).toFixed(3)}` : ''}`;
  },
  /** Change le réglage du morceau, toujours en entier. `geste` : la suite d'un même glissement, déjà dans « Annuler ». */
  changer(f, geste = false) {
    const m = this.morceau();
    if (!m) return;
    const faire = () => {
      const x = FILM.morceaux.find((q) => q.id === m.id), w = { ...x.monde };
      f(w, m);
      if (w.h == null) { delete w.h; delete w.mn; delete w.ref; delete w.fige; }
      if (!w.meteo) delete w.meteo;
      if (!w.sol) delete w.sol;
      if (!w.flocons) delete w.flocons;
      if (Object.keys(w).length) x.monde = w; else delete x.monde;
    };
    if (geste) { faire(); garderFilm(); } else { modifier(faire); majAnnuler(); }
    // On règle ce que l'on voit : la tête de lecture vient sur ce morceau.
    if (morceauA(S.t)?.id !== m.id) Temps.aller(m.debut); else Lecture.regler();
  },
  mettreHeure(h, mn, geste) { this.changer((w, m) => { w.h = h; w.mn = mn; w.ref = m.de; w.fige = !!w.fige; }, geste); },
  figer(oui) {
    this.changer((w, m) => { const [h, mn] = this.texte(this.minutes(m)); w.h = h; w.mn = mn; w.ref = m.de; w.fige = oui; });
    majGauche(); majFiche();
  },
  partout() {
    const m = this.morceau(), w = m?.monde;
    modifier(() => { for (const x of FILM.morceaux) if (w) x.monde = { ...w, ...(w.h == null ? {} : (([h, mn]) => ({ h, mn, ref: x.de }))(this.texte(this.minutes(m)))) }; else delete x.monde; });
    majAnnuler(); majGauche(); majFiche(); Temps.dessiner(); Lecture.regler();
    annoncer(w ? 'Même heure et même météo sur tous les morceaux.' : 'Tous les morceaux reprennent leur heure et leur météo d’origine.', 'bien');
  },

  panneau() {
    const m = this.morceau(), p = m && prise(m.prise);
    if (!p) return ['L’heure et la météo du film', '<p class="vide">Pose un clip dans le film : tu pourras changer son heure et sa météo ici.</p>'];
    const n = FILM.morceaux.length, i = FILM.morceaux.findIndex((x) => x.id === m.id), w = m.monde || {}, mn = this.minutes(m), [h, min] = this.texte(mn);
    return [n > 1 ? `Morceau ${i + 1} sur ${n} : ${titrePrise(p)}` : 'Pour ce clip', `
      <div class="ciel" id="ciel" style="${ciel(((mn / 60) % 24 + 24) % 24)}"></div>
      <div class="horloge"><input type="number" id="m-h" min="0" max="23" value="${String(h).padStart(2, '0')}" aria-label="Heures"><b>:</b><input type="number" id="m-mn" min="0" max="59" value="${String(min).padStart(2, '0')}" aria-label="Minutes">
        <span>${w.h == null ? 'heure de l’enregistrement' : w.fige ? 'du début à la fin' : 'au début du morceau'}</span></div>
      <input type="range" id="m-jour" min="0" max="1439" value="${h * 60 + min}" aria-label="Heure de la journée">
      ${bascule('Figer l’heure', 'figer', w.fige)}
      <p class="aide">${w.fige ? 'Le soleil ne bouge pas pendant le morceau.' : 'L’heure avance avec le clip : une demi-minute dans le jeu par seconde.'}</p>
      <label class="reglage"><span>Traces de pneus${info('Pour tout le film. Tout à gauche, ce sont celles du jeu. Vers la droite, la gomme laissée sur la route est plus foncée ; dans l’herbe et la terre, rien ne change.')}</span><output id="m-traces-dit">${this.appui()}</output><input type="range" id="m-traces" min="0" max="100" step="5" value="${FILM.appui}" aria-label="Force des traces de pneus"></label>
      <h3>Météo</h3>
      <div class="puces">${[['', 'De l’enregistrement'], ...METEOS, ['neige', 'Neige']].map(([id, nom]) => { const oui = (w.flocons ? 'neige' : w.meteo || '') === id; return `<button class="puce ${oui ? 'actif' : ''}" aria-pressed="${oui}" data-act="meteo" data-valeur="${id}">${nom}</button>`; }).join('')}</div>
      ${w.flocons ? this.reglette('flocons', 'Flocons', w.flocons) : ''}
      ${bascule('Sol enneigé', 'enneiger', !!w.sol, 'La neige couvre le sol et les plantes, par n’importe quelle météo. En dessous de 60 %, le bitume et l’herbe réapparaissent par plaques ; au-dessus de 80 %, les arbres et les murs givrent.')}
      ${w.sol ? this.reglette('sol', 'Épaisseur', w.sol) : ''}
      <div class="actions">${n > 1 ? '<button class="bt large" data-act="mondePartout">Appliquer à tous les morceaux</button>' : ''}
      <button class="bt large" data-act="mondeOrigine" ${m.monde ? '' : 'disabled'}>${icone('annuler')}Revenir à l’enregistrement</button></div>`];
  },
  appui: () => (FILM.appui ? `+${FILM.appui} %` : 'comme dans le jeu'),
  reglette: (cle, nom, v) => `<label class="reglage"><span>${nom}</span><output id="m-${cle}-dit">${v} %</output><input type="range" id="m-${cle}" min="5" max="100" step="5" value="${v}" aria-label="${nom}"></label>`,
  brancher() {
    let geste = null;
    const ecrire = (h, mn, sauf) => {
      const met = (id, v) => { const c = $(id); if (c && c !== sauf) c.value = v; };
      met('#m-h', String(h).padStart(2, '0')); met('#m-mn', String(mn).padStart(2, '0')); met('#m-jour', h * 60 + mn);
      const c = $('#ciel'), j = $('#m-jour');
      if (c) c.style.cssText = ciel(h + mn / 60);
      if (j) remplir(j);
    };
    addEventListener('input', (ev) => {
      const id = ev.target.id;
      if (id === 'm-traces') {
        const faire = () => { FILM.appui = +ev.target.value; };
        if (geste === ev.target) { faire(); garderFilm(); } else { modifier(faire); majAnnuler(); }
        geste = ev.target; this.tenu = true; remplir(ev.target); $('#m-traces-dit').textContent = this.appui();
        return Lecture.regler();
      }
      if (id === 'm-sol' || id === 'm-flocons') {
        const cle = id.slice(2), v = +ev.target.value;
        this.tenu = true; this.changer((w) => { w[cle] = v; }, geste === ev.target); geste = ev.target; remplir(ev.target); $(`#${id}-dit`).textContent = `${v} %`;
        return;
      }
      if (id !== 'm-jour' && id !== 'm-h' && id !== 'm-mn') return;
      let h, mn;
      if (id === 'm-jour') { h = Math.floor(ev.target.value / 60); mn = ev.target.value % 60; }
      else {
        if (ev.target.value === '') return;
        h = Math.min(23, Math.max(0, Math.floor(+$('#m-h').value || 0))); mn = Math.min(59, Math.max(0, Math.floor(+$('#m-mn').value || 0)));
      }
      this.tenu = true; this.mettreHeure(h, mn, geste === ev.target); geste = ev.target;
      ecrire(h, mn, ev.target);
    });
    addEventListener('change', (ev) => { if (['m-jour', 'm-h', 'm-mn', 'm-traces', 'm-sol', 'm-flocons'].includes(ev.target.id)) { geste = null; this.tenu = false; majGauche(); majFiche(); Temps.dessiner(); } });
  },
};
