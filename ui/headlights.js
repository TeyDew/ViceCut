// Les phares et les néons d'un véhicule, réglés au montage par-dessus ceux de l'enregistrement (core/headlights.h).
// Un réglage : { id, clip, n, t, quoi, v } ; n : le véhicule dans « Dans le film » ; t : l'instant du clip ; quoi : « p » (phares : 0 éteints,
// 1 allumés, 2 pleins phares), « n » (néons : 0 ou 1) ou « g » (gyrophares : 0 ou 1). Il vaut jusqu'au suivant du même véhicule. Ceux de FILM.feux tiennent à
// l'enregistrement et valent dans tous ses morceaux ; ceux d'un morceau (morceau.feux, sans `clip`, depuis la 1.47) ne valent que dans lui.
// « v » à part : ce véhicule est gardé neuf, sans aucun de ses dégâts, sur tout le clip (t 0, v 1).
const Feux = {
  NOMS: { p: ['Phares éteints', 'Phares allumés', 'Pleins phares'], n: ['Néons éteints', 'Néons allumés'], g: ['Gyrophares éteints', 'Gyrophares allumés'] },
  /** Où vont les réglages : « clip », ce morceau de la table de montage ; « ici », de la tête de lecture à sa fin ; « tous », tous les morceaux de cet enregistrement. */
  ou: () => S.feuxOu || 'clip',
  /** Le morceau sous la tête de lecture. Ses réglages à lui, `feux` : [{ id, n, t, quoi, v }], passent devant ceux du clip ; coupé en deux, chaque moitié garde les siens. */
  morceau() { const m = morceauA(S.t); return m && m.prise === Scene.clip() ? FILM.morceaux.find((x) => x.id === m.id) : null; },
  /** La liste de la fiche : ceux du morceau qui comptent encore, puis ceux qui valent partout. */
  du(clip, n) {
    const m = this.morceau(), tri = (l) => l.filter((x) => x.n === n && this.NOMS[x.quoi]).sort((a, b) => a.t - b.t);
    const siens = tri(m?.feux || []).filter((x, i, l) => x.t < m.a && !l.some((y, k) => k > i && y.quoi === x.quoi && y.t <= m.de + 1e-3));
    return [...siens.map((x) => ({ ...x, sien: true, debut: x.t <= m.de + 1e-3 })), ...tri(FILM.feux.filter((x) => x.clip === clip))];
  },
  /** Ce que l'on dit au jeu pendant ce morceau. Ceux du même enregistrement qui ne le recouvrent pas y sont aussi, chacun à sa place : à une coupe, tout change à l'image près. -1 : comme dans l'enregistrement. */
  ordre(m) {
    const cle = (x) => `${x.n},${x.quoi}`, dire = (n, t, q, v) => `${n},${t.toFixed(4)},${q},${v}`;
    const zones = [m];
    for (const x of FILM.morceaux) if (x.id !== m.id && x.prise === m.prise && zones.every((z) => x.a <= z.de + 1e-3 || x.de >= z.a - 1e-3)) zones.push(x);
    zones.sort((a, b) => a.de - b.de);
    // Un peu d'avance et de retard dans les vides : la lecture arrive toujours sur un morceau déjà réglé.
    const l = zones.map((z, i) => ({ de: z.de, a: z.a, feux: z.feux || [], b0: Math.max(i ? zones[i - 1].a : 0, z.de - 1, 0) }));
    l.forEach((z, i) => { z.b1 = Math.min(l[i + 1] ? l[i + 1].b0 : Infinity, z.a + 1); });
    const partout = FILM.feux.filter((x) => x.clip === m.prise && x.quoi !== 'r'), siennes = new Set(l.flatMap((z) => z.feux.map(cle)));
    const r = partout.filter((x) => !siennes.has(cle(x))).map((x) => dire(x.n, x.t, x.quoi, x.v));
    const der = (q, t) => q.reduce((d, x) => (x.t <= t + 1e-6 && (!d || x.t >= d.t) ? x : d), null);
    for (const k of siennes) {
      const [n, quoi] = k.split(','), g = partout.filter((x) => cle(x) === k), z = l.map((x) => ({ ...x, feux: x.feux.filter((y) => cle(y) === k) }));
      const vaut = (t) => { const x = z.find((y) => t >= y.b0 - 1e-6 && t < y.b1 - 1e-6); return ((x && der(x.feux, Math.min(Math.max(t, x.de), x.a))) || der(g, t))?.v ?? -1; };
      const temps = [...new Set([0, ...g.map((x) => x.t), ...z.flatMap((x) => [x.b0, x.b1, ...x.feux.map((y) => y.t).filter((t) => t > x.de && t < x.a)])])].filter(Number.isFinite).sort((a, b) => a - b);
      let avant = -1;
      for (const t of temps) { const v = vaut(t); if (v !== avant) r.push(dire(n, t, quoi, avant = v)); }
    }
    return r.join(';');
  },
  /** Un clip supprimé emporte les siens. */
  sans: (l, clip) => (l || []).filter((x) => x.clip !== clip),

  /** « p2 », « n0 »… Là où on l'a demandé (`ou`) : ce réglage remplace ceux du même genre qu'il recouvre. */
  regler(quoi, v) {
    const x = Scene.choisie(), clip = Scene.clip(), m = this.morceau(), ou = this.ou();
    if (!x || x.genre !== 1 || !m) return;
    const meme = (y) => y.n === x.n && y.quoi === quoi, t = ou === 'ici' ? Math.round(Scene.t() * 1e4) / 1e4 : 0, neuf = { id: nouveau('f'), n: x.n, t, quoi, v };
    if (ou === 'tous') {
      const la = FILM.feux.filter((y) => y.clip === clip && meme(y)), siens = FILM.morceaux.filter((y) => y.prise === clip && y.feux?.some(meme));
      if (!siens.length && la.length === 1 && la[0].v === v && la[0].t === 0) return;
      modifier(() => {
        FILM.feux = [...FILM.feux.filter((y) => !la.includes(y)), { ...neuf, clip }];
        for (const y of siens) this.poser(y, y.feux.filter((q) => !meme(q)));
      });
    } else {
      const la = (m.feux || []).filter((y) => meme(y) && (ou === 'clip' || Math.abs(y.t - t) < 0.5 / ips()));
      if (la.length === 1 && la[0].v === v && Math.abs(la[0].t - t) < 0.5 / ips()) return;
      modifier(() => this.poser(m, [...(m.feux || []).filter((y) => !la.includes(y)), neuf]));
    }
    this.maj();
  },
  /** Une liste neuve à chaque fois : les deux moitiés d'un morceau coupé partagent l'ancienne. */
  poser(m, l) { if (l.length) m.feux = l; else delete m.feux; },
  choisirOu(ou) { S.feuxOu = ou; majFiche(); },
  /** Gardé neuf : le véhicule ne porte aucun des dégâts de l'enregistrement, du début à la fin du clip. */
  neuve: (clip, n) => FILM.feux.some((x) => x.clip === clip && x.n === n && x.quoi === 'v'),
  garderNeuve(oui) {
    const x = Scene.choisie(), clip = Scene.clip();
    if (!x || x.genre !== 1 || oui === this.neuve(clip, x.n)) return;
    modifier(() => { FILM.feux = FILM.feux.filter((y) => !(y.clip === clip && y.n === x.n && y.quoi === 'v')); if (oui) FILM.feux.push({ id: nouveau('f'), clip, n: x.n, t: 0, quoi: 'v', v: 1 }); });
    this.maj();
  },
  pourNeuve: (x) => (x.genre !== 1 ? '' : section('o-neuve', 'Dégâts', bascule('Garder neuve', 'neuve', Feux.neuve(Scene.clip(), x.n), 'Ce véhicule reste sans bosse, sans rayure et sans pièce arrachée du début à la fin du clip, même s’il s’abîme dans l’enregistrement. Vaut aussi pour la vidéo exportée.'))),
  retirer(id) {
    const m = this.morceau();
    modifier(() => { if (m?.feux?.some((x) => x.id === id)) this.poser(m, m.feux.filter((x) => x.id !== id)); else FILM.feux = FILM.feux.filter((x) => x.id !== id); });
    this.maj();
  },
  maj() { majAnnuler(); Lecture.regler(); majFiche(); garder(); },
  /** La tête de lecture va à ce réglage. */
  aller(id) {
    const sien = this.morceau(), s = sien?.feux?.find((y) => y.id === id), x = s || FILM.feux.find((y) => y.id === id);
    const m = x && places().find((y) => (s ? y.id === sien.id : y.prise === x.clip && x.t >= y.de - 1e-3 && x.t <= y.a + 1e-3));
    if (m) Temps.aller(Vitesse.place(m, Math.max(m.de, x.t))); else annoncer('Cet instant du clip n’est pas dans le film.');
  },

  /** Dans la fiche d'un véhicule. Ses lumières à cet instant, et celles qu'il a, dites par le jeu ; les boutons suivent (Fiche.ecrire). */
  pour(x) {
    if (x.genre !== 1) return '';
    const l = this.du(Scene.clip(), x.n);
    return section('o-feux', 'Phares, néons et gyrophares', `${choixFiche('Phares', 'feux', '', [['p0', 'Éteints'], ['p1', 'Allumés'], ['p2', 'Pleins']])}
      ${choixFiche('Néons', 'feux', '', [['n0', 'Éteints'], ['n1', 'Allumés']])}
      ${choixFiche('Gyrophares', 'feux', '', [['g0', 'Éteints'], ['g1', 'Allumés']])}
      ${choixFiche('Pour', 'feuxOu', this.ou(), [['clip', 'Ce clip'], ['ici', 'Dès ici'], ['tous', 'Tous']], '« Ce clip » : seulement le morceau de la table de montage qui est sous la tête de lecture. « Dès ici » : de la tête de lecture jusqu’à la fin de ce morceau. « Tous » : tous les morceaux tirés du même enregistrement.')}
      ${l.length ? `<ul class="lignes pistes">${l.map((y) => `<li><button data-act="allerFeux" data-valeur="${y.id}" title="Aller à cet instant">${icone('lumiere', 15)}<span>${this.NOMS[y.quoi][y.v]}</span><time>${y.sien ? (y.debut ? 'ce clip' : `dès ${Temps.court(y.t)}`) : y.t < 1e-3 ? 'tous' : `tous, dès ${Temps.court(y.t)}`}</time></button><button class="bt nu petit" title="Enlever ce réglage" aria-label="Enlever ce réglage" data-act="retirerFeux" data-valeur="${y.id}">${icone('poubelle', 14)}</button></li>`).join('')}</ul>` : ''}`,
    'Sans réglage, ce sont les feux de l’enregistrement. Les néons et les gyrophares ne changent rien sur un véhicule qui n’en a pas.');
  },
  montrer(el, bits, a) {
    const neons = el.querySelector('[data-valeur=n0]')?.closest('.choix-ligne');
    if (neons && a >= 0) neons.hidden = !(a & 4);  // beaucoup en ont l'emplacement sans rien dedans : ceux-là gardent le réglage
    const la = bits >= 0 ? [`p${bits & 2 ? 2 : bits & 1}`, `n${bits >> 2 & 1}`, `g${bits >> 14 & 1}`] : [];
    for (const b of el.querySelectorAll('[data-act=feux]')) {
      const oui = la.includes(b.dataset.valeur);
      if (b.classList.contains('actif') !== oui) { b.classList.toggle('actif', oui); b.setAttribute('aria-pressed', oui); }
    }
  },
};
