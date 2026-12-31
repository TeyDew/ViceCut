// « Garder neuve » et les phares réglés au montage : ce que la page garde, et ce qu'elle dit au jeu.  node tests/test_headlights.mjs
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';

const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {};
let k = 0, dits = 0;
const decor = { console, FILM: { feux: [], morceaux: [{ id: 'm1', prise: 'A', de: 2, a: 10 }] }, S: { t: 1, replis: [] }, Vitesse: { duree: (m) => m.a - m.de, instant: (m, t) => m.de + t - m.debut, place: (m, t) => m.debut + t - m.de },
  modifier: (f) => { decor.avant = JSON.stringify(decor.FILM); f(); }, nouveau: (p) => p + ++k, Temps: { court: String, aller: (t) => { decor.S.t = t; } },
  majAnnuler: rien, Lecture: { regler: () => dits++ }, majFiche: rien, garder: rien, annoncer: rien, ips: () => 60, sousImage: () => 0.01, icone: () => '', choixFiche: (nom, act, actif) => `[${nom} ${actif}]`, x: { n: 4, genre: 1 },
  section: (cle, titre, corps) => `<${cle}>${corps}`, bascule: (nom, cle, v) => `[${nom} ${cle} ${v ? 'oui' : 'non'}]` };
vm.createContext(decor);
const prendre = (f, de, a) => { const s = readFileSync(join(ui, f), 'utf8').replace(/\r\n/g, '\n'), i = s.indexOf(de); return s.slice(i, s.indexOf(a, i) + a.length); };
vm.runInContext([prendre('film_data.js', 'function places()', '\n}'), prendre('film_data.js', 'const morceauA', ';\n'), prendre('film_data.js', 'function fendre(t)', '\n}\n'),
  "const Scene = { choisie: () => x, clip: () => morceauA(S.t)?.prise, t() { return Vitesse.instant(morceauA(S.t), S.t); } };", readFileSync(join(ui, 'headlights.js'), 'utf8'), 'Object.assign(globalThis, { Feux, fendre, places, morceauA });'].join('\n'), decor);
const { Feux, FILM, S, fendre } = decor;
let rates = 0;
const voir = (nom, oui, dit = '') => { if (!oui) rates++; console.log(`${oui ? 'ok  ' : 'RATE'} ${nom}${dit && ` : ${dit}`}`); };
const ordre = () => Feux.ordre(decor.morceauA(S.t));
/** Ce que le jeu en fait à l'instant T du clip : le dernier réglage passé ; null : comme dans l'enregistrement. */
const jeu = (t, quoi = 'p', n = 4, o = ordre()) => { let v = null; for (const [a, b, q, w] of o.split(';').filter(Boolean).map((x) => x.split(','))) if (+a === n && q === quoi && +b <= t + 5e-4) v = +w < 0 ? null : +w; return v; };

voir('au départ : décochée, rien à dire au jeu', Feux.pourNeuve(decor.x).includes('neuve non') && ordre() === '');
Feux.garderNeuve(true); Feux.garderNeuve(true);
voir('gardée neuve : une seule fois, dès le début du clip', FILM.feux.length === 1 && ordre() === '4,0.0000,v,1' && dits === 1, ordre());
voir('la case le montre, un autre véhicule et un autre clip non', Feux.pourNeuve(decor.x).includes('neuve oui') && !Feux.neuve('A', 5) && !Feux.neuve('B', 4));
voir('un personnage n’a pas cette option', Feux.pourNeuve({ n: 4, genre: 0 }) === '');

// Le cas demandé : éteints avant la coupe, allumés après.
S.t = 4; fendre(4);  // la coupe est à 6 s de l'enregistrement
S.t = 1; Feux.regler('p', 0); S.t = 5; Feux.regler('p', 1);
voir('éteints avant la coupe, allumés après', jeu(2) === 0 && jeu(5.99) === 0 && jeu(6) === 1 && jeu(9.9) === 1, ordre());
S.t = 1; const un = ordre(); S.t = 5;
voir('le jeu reçoit la même chose des deux côtés : rien ne change à la coupe', un === ordre());
voir('le film entier n’en garde rien, et la garde à neuf vit avec', FILM.feux.length === 1 && jeu(3, 'v') === 1);
voir('la fiche ne montre que ceux du morceau', Feux.du('A', 4).length === 1 && Feux.du('A', 4)[0].v === 1 && Feux.pour(decor.x).includes('ce clip') && !Feux.pour(decor.x).includes('undefined'));
Feux.regler('p', 1);
voir('le même deux fois ne compte qu’une', FILM.morceaux[1].feux.length === 1);

// Couper un morceau déjà réglé : les deux moitiés le gardent, et changer l'une ne touche pas l'autre.
S.t = 6; fendre(6); S.t = 7; Feux.regler('p', 2);
voir('coupé de nouveau : chaque moitié à la sienne', jeu(7) === 1 && jeu(8) === 2 && jeu(5) === 0, ordre());
Feux.retirer(FILM.morceaux[2].feux[0].id);
voir('enlevé : ce morceau redevient comme l’enregistrement, les autres non', jeu(8.5) === null && jeu(7) === 1 && !FILM.morceaux[2].feux, ordre());

// « Dès ici » : jusqu'à la fin du morceau seulement.
Feux.choisirOu('ici'); S.t = 5; Feux.regler('g', 1);
voir('dès ici : de la tête à la fin du morceau', jeu(6.9, 'g') === null && jeu(7, 'g') === 1 && jeu(7.9, 'g') === 1 && jeu(8, 'g') === null, ordre());

// « Tous » : remplace tout, dans le même enregistrement.
FILM.morceaux.push({ id: 'z', prise: 'B', de: 0, a: 3, feux: [{ id: 'fz', n: 4, t: 0, quoi: 'p', v: 0 }] });
Feux.choisirOu('tous'); Feux.regler('p', 2);
voir('tous : partout pareil, sauf dans un autre enregistrement', [2, 6, 8, 9.9].every((t) => jeu(t) === 2) && Feux.ordre(FILM.morceaux.at(-1)).includes('4,0.0000,p,0') && FILM.morceaux[1].feux.length === 1, ordre());
Feux.choisirOu('clip'); S.t = 5; Feux.regler('p', 0);
voir('un clip à part au milieu, puis on retrouve les autres', jeu(5) === 2 && jeu(6) === 0 && jeu(8) === 2, ordre());

// Un ancien projet : ses réglages valent comme avant, au mot près.
FILM.feux = [{ id: 'a', clip: 'A', n: 7, t: 3, quoi: 'n', v: 1 }, { id: 'b', clip: 'A', n: 7, t: 8, quoi: 'n', v: 0 }]; for (const m of FILM.morceaux) delete m.feux;
voir('un projet d’avant dit la même chose au jeu', ordre() === '7,3.0000,n,1;7,8.0000,n,0', ordre());

// Le même passage deux fois dans le film, réglé autrement : chacun le sien.
FILM.feux = []; FILM.morceaux = [{ id: 'p', prise: 'A', de: 0, a: 5, feux: [{ id: '1', n: 4, t: 0, quoi: 'p', v: 0 }] }, { id: 'q', prise: 'A', de: 2, a: 6, feux: [{ id: '2', n: 4, t: 0, quoi: 'p', v: 2 }] }];
voir('le même passage deux fois : chacun le sien', jeu(3, 'p', 4, Feux.ordre(FILM.morceaux[0])) === 0 && jeu(3, 'p', 4, Feux.ordre(FILM.morceaux[1])) === 2);
FILM.morceaux = [{ id: 'q', prise: 'A', de: 4, a: 6, feux: [{ id: '2', n: 4, t: 0, quoi: 'p', v: 2 }] }]; S.t = 0;
voir('réglé un peu avant le début, pour que la première image soit déjà juste', jeu(3.5) === 2 && jeu(2) === null, ordre());
voir('un clip supprimé emporte les siens', Feux.sans([{ clip: 'A', quoi: 'v' }, { clip: 'B', quoi: 'v' }], 'A').length === 1);
console.log(rates ? `${rates} RATÉS` : 'TOUT BON'); process.exit(rates ? 1 : 0);
