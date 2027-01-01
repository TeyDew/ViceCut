// Ce qui casse sur place dans un objet de la carte (breakage.h) : lire les parties, puis tenir l'état du clip avec de vraies balles qui cassent aussi.
#include <windows.h>
#include <cstdio>
#include <fstream>
#include "../core/recorder.h"
#include "../core/playback.h"
static int ko;
#define V(x) do { if (!(x)) printf("ECHEC ligne %d : %s\n", __LINE__, #x), ko++; } while (0)
using bris::Masque; using bris::Etats;
static Masque M(std::initializer_list<int> l) { Masque m; for (int i : l) m.mettre(i); return m; }

static uint8_t objet[0x110], inst[0x200], modele[0x40], etat[0x200], morceaux[6 * 0x50];
static uint16_t parties[200];
template <class T> static void mets(uint8_t* o, size_t ou, T v) { memcpy(o + ou, &v, sizeof v); }

/// Un lampadaire de cinq parties dans une fausse réserve, le vrai lecteur, et un faux jeu qui répare et casse.
static uint8_t pool[4 * 0x110]; static uint32_t dr[4]; static int reparees, coupsDonnes, perimes; static bool refuse; static int tarde, demande; static uint64_t serie = 1;
static uint64_t fonction; static std::vector<uint64_t> args;
static void placer(int i, uint64_t id, float x, float y, float z, bool libre) {
    uint8_t* e = pool + i * 0x110; memset(e, 0, 0x110), e[0x30] = 4, e[0xB0] = 0x10, e[0x32] = libre ? 0x20 : 0;
    mets(e, 0x20, uint64_t(77)), mets(e, 0xA8, id), mets(e, 8, serie++); float m[16]{}; m[0] = m[5] = m[10] = 1, m[12] = x, m[13] = y, m[14] = z; memcpy(e + 0x40, m, 64), mets(e, 0x7C, 0); dr[i] = 0x1FFFF;
}
static uint64_t* repondre() {
    static uint64_t r[4]; r[0] = 1;
    if (fonction != buissons::REPARER && fonction != buissons::CASSER) return r;
    const Entite x{args[0], args[1]};
    if (place::g_resoudre(&x) != pool) { perimes++; return r; }
    if (fonction == buissons::REPARER) { reparees++; if (tarde) demande = tarde; else if (!refuse) memset(parties, 0, sizeof parties), pool[0xB0] &= 0xFD; }
    else { coupsDonnes++; if (!refuse) { uint16_t g; memcpy(&g, morceaux + args[2] * 0x50 + 0x48, 2), parties[g] = 0xFFFF; } }
    return r;
}
struct Scene {
    std::unique_ptr<lecture::Lecteur> L = std::make_unique<lecture::Lecteur>();
    std::vector<std::pair<float, Masque>> balles;  // ce que chaque balle du clip casse, cette fois
    Scene(bool avecBris, Etats l, Masque trouve = {}) {
        reparees = coupsDonnes = perimes = 0, refuse = false, tarde = demande = 0, placer(0, 9, 10, 10, 2, false), memset(dr + 1, 0, 12), memset(parties, 0, sizeof parties), ecrire(trouve);
        L->P = std::make_unique<lecture::Prise>(), L->P->duree = 20, L->P->avecBris = avecBris, L->pret = true, L->tv = 0; if (!l.empty()) L->P->bris[9] = l;
    }
    void tir(float t, Masque m, float x = 11) { tirs::BlocTir b{}; b.genre = tirs::BALLE, b.impact[0] = x, b.impact[1] = 10, b.impact[2] = 9, L->P->tirs.push_back({t, b}), balles.push_back({t, m}); }
    static void ecrire(const Masque& m) { for (int g = 0; g < 5; g++) if (m.a(g)) parties[g] = 0xFFFF, pool[0xB0] |= 2; }
    static Masque vrai() { Masque k; bris::lire(pool, k); return k; }
    void passer(float a, bool lu) {
        if (lu) for (auto& [q, m] : balles) if (q > L->tv && q <= a) ecrire(m);
        L->tv = a, L->joue = lu;
        if (demande && !--demande) memset(parties, 0, sizeof parties), pool[0xB0] &= 0xFD;
        const bool premier = !L->tics;
        if (L->tics++ % 4) return;
        decor::parcourir([&](const decor::Vu& v) { if (premier && !v.identifiant && v.peut) L->morceauxLa.push_back(v); if (v.identifiant) L->regarderCasse(v, 0, premier); });
        L->briser(premier);
    }
    void lire(float a, float pas = 1 / 60.f) { while (L->tv + pas < a) passer(L->tv + pas, true); passer(a, true); }
    void sauter(float a, int n = 24) { for (int i = 0; i < n; i++) passer(a, false); }
};
#define EST(...) V(Scene::vrai() == M(__VA_ARGS__))

int main() {
    {   // une lampe cassée laisse sa lumière morte : réparer la rallume, sans toucher à une lampe éteinte exprès ni à la voisine
        static uint8_t objet[0x110], fich[0x60], l[3][0x110], ext[4], groupe[0x110], morceau[2 * 0x50], *liste[3]{l[0], l[1], l[2]}, *groupes[1]{groupe};
        const auto poser = [](uint8_t* o, size_t ou, auto v) { memcpy(o + ou, &v, sizeof v); };
        poser(fich, 0x2C, 3), poser(fich, 0x30, &liste[0]), poser(fich, 0x3C, 1), poser(fich, 0x40, &groupes[0]), poser(groupe, 0xF4, 2), poser(groupe, 0xF8, &morceau[0]);
        l[0][0xF0] = 3, l[1][0xF0] = 1, l[2][0xF9] = 1, poser(l[2], 0xF0, &ext[0]), ext[0] = 7, ext[1] = 3, morceau[0x44] = 1, morceau[0x94] = 2;
        static uint8_t* donne; donne = fich;
        bris::fiche(objet), bris::g_fiche = [](uint32_t) { return donne; };
        auto a = bris::lumieres(objet); V(a.combien == 3 && a.mortes == 3 && a.allumees == 0);
        bris::lumieres(objet, true), a = bris::lumieres(objet); V(a.mortes == 0 && a.allumees == 2);
        V(l[0][0xF0] == 2 && l[1][0xF0] == 0 && ext[0] == 7 && ext[1] == 2 && morceau[0x44] == 2 && morceau[0x94] == 2);
        donne = nullptr; V(bris::lumieres(objet, true).combien == -1); bris::g_fiche = nullptr;
    }
    setvbuf(stdout, nullptr, _IONBF, 0);
    Masque k;
    V(!bris::lire(objet, k));
    objet[0xB0] = 0x10; V(!bris::lire(objet, k));
    mets(objet, 0x38, inst); V(bris::lire(objet, k) && !k);
    mets(inst, 0x1A8, modele), mets(modele, 0x34, int16_t(3)), mets(modele, 0x36, uint16_t(6)), mets(modele, 0x28, morceaux), mets(etat, 0x180, parties), mets(inst, 0x170, etat);
    const uint16_t deQui[6]{0, 0, 2, 1, 1, 2}; for (int i = 0; i < 6; i++) mets(morceaux, size_t(i) * 0x50 + 0x48, deQui[i]);
    V(bris::lire(objet, k) && !k);
    parties[2] = 0xFFFF; V(bris::lire(objet, k) && k == M({2}));
    V(bris::morceauDe(objet, 0) == 0 && bris::morceauDe(objet, 1) == 3 && bris::morceauDe(objet, 2) == 2 && bris::morceauDe(objet, 5) == -1);
    mets(modele, 0x34, int16_t(0)); V(!bris::lire(objet, k)); mets(modele, 0x34, int16_t(129)); V(!bris::lire(objet, k)); mets(modele, 0x34, int16_t(3));
    mets(inst, 0x170, uint64_t(0x10));

    V(!bris::lire(objet, k) && !k);
    // la même lampe, cette fois dans le vrai lecteur
    mets(modele, 0x34, int16_t(5)), mets(modele, 0x36, uint16_t(6)), mets(inst, 0x170, etat); { const uint16_t q[6]{0, 1, 2, 3, 4, 2}; for (int i = 0; i < 6; i++) mets(morceaux, size_t(i) * 0x50 + 0x48, q[i]); }
    listes::Entete h{pool, 0x110, 4, 4, 0, 0, 0, dr, 0x1FFFF, 0}; listes::Entete* ph = &h; listes::g_liste[2] = &ph;
    listes::g_poignee = [](uint64_t e, uint64_t* q, int) { q[0] = e, memcpy(q + 1, reinterpret_cast<uint8_t*>(e) + 8, 8), q[1] |= 0x500000000ull; };
    place::g_resoudre = [](const Entite* x) -> uint8_t* { uint64_t q; memcpy(&q, reinterpret_cast<uint8_t*>(x->a) + 8, 8); return (q | 0x500000000ull) == uint64_t(x->b) ? reinterpret_cast<uint8_t*>(x->a) : nullptr; };
    vh::nativeInit = [](uint64_t f) { fonction = f, args.clear(); }, vh::nativePush64 = [](uint64_t x) { args.push_back(x); }, vh::nativeCall = repondre;
    const auto poser = [] { mets(pool, 0x38, inst); };

    {   // le cas du joueur : trouvé cassé à l'ouverture, entier au début, chaque lampe tombe à son tir, et se rallume au retour
        Scene s(true, {{2, M({1})}, {4, M({1, 2})}}, M({1, 2})); poser(); s.tir(2, M({1})), s.tir(4, M({2}));
        s.sauter(0); EST({}); V(reparees == 1);
        s.lire(1.95f); EST({}); s.lire(3); EST({1}); s.lire(6); EST({1, 2}); V(reparees == 1 && !coupsDonnes);
        s.sauter(0); EST({}); s.sauter(3); EST({1}); s.sauter(5); EST({1, 2}); s.sauter(3); EST({1}); s.lire(6); EST({1, 2});
        s.sauter(1); EST({}); s.L->rendreCassees(); EST({1, 2}); V(!perimes);
    }
    {   // la balle rejouée la manque : on casse à sa place, peu après
        Scene s(true, {{2, M({1})}}); poser(); s.sauter(0); s.lire(2.1f); EST({}); s.lire(2.3f); EST({1}); V(coupsDonnes == 1); s.L->rendreCassees(); EST({});
    }
    {   // elle casse plus que dans la prise, et une rafale recommence six fois
        Scene s(true, {{2, M({1})}}); poser(); for (int i = 0; i < 6; i++) s.tir(2 + i * 0.3f, M({1, 2})); s.sauter(0); s.lire(5); EST({1});
    }
    {   // l'état est daté un peu après la balle : pas de clignotement
        Scene s(true, {{2.1f, M({1})}}); poser(); s.tir(2, M({1})); s.sauter(0); s.lire(3); EST({1}); V(!reparees);
    }
    {   // déjà cassé avant la prise
        Scene s(true, {{-1, M({1})}}); poser(); s.sauter(0); EST({1}); s.lire(2); EST({1});
    }
    {   // le jeu refuse : on n'insiste pas sans fin, à l'arrêt non plus
        Scene s(true, {}, M({1})); poser(); refuse = true; s.sauter(0, 800); V(reparees == bris::ESSAIS); s.lire(10); V(reparees == bris::ESSAIS);
    }
    for (const bool avecBris : {true, false}) {   // le joueur casse pendant qu'il ajoute une piste, même quand l'image accroche ; il recommence : tout revient
        Scene s(avecBris, {}); poser(); s.L->P->tournage = true; s.sauter(0); s.lire(3); Scene::ecrire(M({1})); s.lire(4); EST({1}); s.lire(7, 0.2f); EST({1}); s.passer(8, true), s.lire(9); EST({1}); V(!reparees);
        V(s.L->casseParLeClip(9) == Masque{}); s.sauter(0); EST({});
    }
    {   // pendant une piste, la balle du clip casse la sienne : ce n'est pas à la piste de le dire
        Scene s(true, {{2, M({1})}}); poser(); s.tir(2, M({1})); s.L->P->tournage = true; s.sauter(0); s.lire(3); Scene::ecrire(M({2})); s.lire(4); EST({1, 2}); V(s.L->casseParLeClip(9) == M({1}));
    }
    {   // une prise d'avant, trouvée entière : ce que la balle casse le reste, et revient entier au retour
        Scene s(false, {}); poser(); s.tir(2, M({1})), s.tir(4, M({2})); s.sauter(0); s.lire(3); EST({1}); s.lire(6); EST({1, 2}); V(!reparees);
        s.sauter(0); EST({}); s.sauter(3); EST({1}); s.sauter(5); EST({1, 2}); s.sauter(0); s.lire(6); EST({1, 2});
    }
    {   // la même, trouvée cassée
        Scene s(false, {}, M({1, 2})); poser(); s.tir(2, M({1})), s.tir(4, M({2})); s.sauter(0); EST({}); s.lire(3); EST({1}); s.lire(6); EST({1, 2}); s.sauter(0); EST({}); s.sauter(3); EST({1});
    }
    for (const bool rate : {false, true}) {   // vu en jeu : lue jusqu'au bout, puis un saut de la fin au milieu ; RATE : la dernière balle la manque
        Scene s(false, {}, M({1, 2})); poser(); s.tir(1, {}), s.tir(2, M({1})), s.tir(4, rate ? Masque{} : M({2})); s.sauter(0); EST({}); s.lire(6); EST({1, 2});
        s.sauter(3); EST({1}); s.sauter(5); EST({1, 2}); s.sauter(1.5f); EST({}); s.lire(3); EST({1}); s.L->rendreCassees(); EST({1, 2});
    }
    for (int k = 0; k < 4; k++) for (const float pause : {2.01f, 2.04f}) {   // en pause juste après la balle, avant même qu'on ait regardé l'objet, puis un peu avant
        Scene s(false, {}, M({1, 2})); poser(); s.tir(1, {}), s.tir(2, M({1})), s.tir(4, M({2})); s.sauter(0, 24 + k); EST({}); s.lire(pause);
        s.sauter(pause + 0.02f); EST({1}); s.sauter(1.5f); EST({}); s.lire(6); EST({1, 2}); s.sauter(3); EST({1});
    }
    {   // le même, jamais lu : au milieu on ne sait pas, on laisse
        Scene s(false, {}, M({1, 2})); poser(); s.tir(1, {}), s.tir(4, M({1, 2})); s.sauter(2); EST({1, 2}); V(!reparees); s.sauter(0); EST({}); s.sauter(5); EST({1, 2});
    }
    for (const bool tourne : {false, true}) {   // le jeu met huit passages à réparer : ce n'est pas une nouvelle casse
        Scene s(false, {}); poser(); s.tir(2, M({1})), s.tir(4, M({2})); s.sauter(0); s.lire(6); EST({1, 2}); s.L->P->tournage = tourne; tarde = 8; s.sauter(0, 60); EST({}); s.sauter(0, 60); EST({});
        V(s.L->casseParLeClip(9) == Masque{});
    }
    {   // le clip lui plie les os : il se dessinerait entier après le choc, alors on le laisse
        Scene s(true, {{2, M({1})}}, M({1})); poser(); lecture::Racine q; q.identifiant = 9, q.t = 8, q.piste = 0; s.L->P->pistes.resize(1); s.L->P->pistes[0].poses.push_back({}); s.L->P->racines.push_back(q), s.L->parIdentifiant[9] = 0;
        s.sauter(0); V(!reparees); s.L->P->pistes[0].poses.clear(); s.sauter(0); EST({}); s.L->P->pistes[0].poses.push_back({}); q.piste = -1, s.L->P->racines[0].piste = -1, s.L->P->racines[0].suivante = 1; q.piste = 0, q.suivante = 0, s.L->P->racines.push_back(q); V(!s.L->enPlace([] { decor::Vu v{}; v.identifiant = 9, v.e = pool; return v; }()));
    }
    {   // une piste qui n'a vu que du déjà cassé n'en dit rien
        lecture::Prise A, B; B.bris[9] = {{-1, M({0})}}; lecture::fusionner(A, B, 1, 1); V(!A.bris.count(9)); B.bris[9] = {{2, M({0})}}; lecture::fusionner(A, B, 1, 1); V(A.bris.count(9) && A.bris[9][0].t == 3);
    }
    {   // vue cassée une fois, réparée, puis cassée pour de bon : l'instant est celui de la deuxième
        couche::sujet.casse = [](uint64_t) { return Masque{}; }; auto R = std::make_unique<prise::Enregistreur>(); couche::sujet = {}; decor::Vu v{}; v.identifiant = 9;
        R->direBris(v, {}), R->direBris(v, M({1})), R->direBris(v, {}); V(R->doutes.empty()); R->direBris(v, M({1})); V(!R->brisDits); R->direBris(v, M({1})); V(R->brisDits == 1);
    }
    {   // le joueur casse une lampe que le clip casse plus tard : la piste ne se dédit pas
        static Masque duClip; duClip = {}; couche::sujet.casse = [](uint64_t) { return duClip; }; auto R = std::make_unique<prise::Enregistreur>(); couche::sujet = {};
        decor::Vu v{}; v.identifiant = 9; const auto voir = [&](Masque k) { for (int i = 0; i < 3; i++) R->direBris(v, k); };
        voir({}); R->direBris(v, M({1})); R->doutes[9].quand -= 200; voir(M({1})); V(R->brises[9] == M({1}) && R->brisDits == 1);
        bris::Bloc dit{}; memcpy(&dit, R->lot.data() + R->lot.size() - sizeof dit, sizeof dit); V(dit.parties == M({1}) && dit.depuis > 0.19f && dit.depuis < 0.5f); duClip = M({1, 2}); voir(M({1, 2})); V(R->brises[9] == M({1}) && R->brisDits == 1);
        R->direBris(v, M({1, 2, 3})); R->doutes[9].quand -= 200; duClip = M({1, 2, 3}); voir(M({1, 2, 3})); V(R->brises[9] == M({1}) && R->brisDits == 1);  // la balle du clip, vue avant que le lecteur ne la compte
    }
    for (const bool avecBris : {true, false}) {   // suivi depuis le début sans que rien ne le touche, et ses lampes à 4,5 m du pied : l'original reste, et casse
        Scene s(avecBris, avecBris ? Etats{{2, M({1})}} : Etats{}, M({1})); poser(); s.tir(2, M({1}), 14.5f);
        lecture::Racine q; q.identifiant = 9, q.piste = 0, q.p[0] = q.p[1] = 10, q.p[2] = 2; lecture::Piste p; p.genre = prise::Objet, p.cles.push_back({0, {10, 10, 2}, {0, 0, 0}});
        lecture::Prise& P = *s.L->P; P.pistes.push_back(p), P.racines.push_back(q), s.L->parIdentifiant[9] = 0; lecture::laisserEnPlace(P); V(P.racines[0].t == lecture::JAMAIS);
        s.sauter(0); EST({}); P.racines[0].e = pool; s.lire(3); EST({1}); V(s.L->casseConnue(9, 1e9f)); s.lire(5); EST({1}); s.sauter(0); EST({}); s.L->rendreCassees(); EST({1});
        P.racines[0].t = 0, P.pistes[0].debut = 4, P.racines[0].ajoutee = true, P.pistes[0].ajoutees = 1, P.pistes[0].cles.insert(P.pistes[0].cles.begin(), lecture::Cle{3, {10, 10, 2}, {0, 0, 3.14f}}), lecture::laisserEnPlace(P); V(P.racines[0].t == lecture::JAMAIS);  // on arrive de loin
        P.racines[0].t = 0, P.pistes[0].fin = 12, lecture::laisserEnPlace(P); V(P.racines[0].t == 0);  // disparu sous nos yeux
        P.cams.push_back({0, {10, 10, 2}, {}, 50}), P.cams.push_back({11, {400, 10, 2}, {}, 50}), lecture::laisserEnPlace(P); V(P.racines[0].t == lecture::JAMAIS);  // perdu de vue
        for (const float x : {20.f, 110.f, 400.f}) { P.racines[0].t = 0, P.cams[1].p[0] = x, lecture::laisserEnPlace(P); V(P.racines[0].t == (x > 200 || (avecBris && x > 100) ? lecture::JAMAIS : 0)); }  // l'intérieur d'un magasin, déchargé à 100 m
        P.racines[0].t = 0, P.bris.clear(), P.tirs.clear(), lecture::laisserEnPlace(P); V(P.racines[0].t == 0); lecture::laisserEnPlace(P, true); V(P.racines[0].t == lecture::JAMAIS);
        P.racines[0].t = 0, P.pistes[0].cles.push_back({3, {12, 10, 2}, {0, 0, 0}}), lecture::laisserEnPlace(P, true); V(P.racines[0].t == 0);
    }
    {   // immobile dans le clip, renversé à 5 s dans la piste : c'est la piste qui le joue
        Scene s(true, {}); lecture::Prise& P = *s.L->P; lecture::Racine q; q.identifiant = 9, q.p[0] = q.p[1] = 10, q.p[2] = 2; lecture::Piste p; p.genre = prise::Objet, p.cles.push_back({0, {10, 10, 2}, {0, 0, 0}});
        for (int i : {0, 1}) q.piste = i, q.suivante = 1 - i, q.couche = i, q.t = i * 5.f, P.pistes.push_back(p), P.racines.push_back(q);
        P.pistes[1].cles.push_back({6, {12, 10, 2}, {1, 0, 0}}), P.pistes[1].couche = 1, lecture::laisserEnPlace(P, true); V(P.racines[0].t == lecture::JAMAIS && P.racines[1].t == 5 && s.L->premiere(0) == 1);
    }
    {   // en filmant, le joueur prend avant le clip un poteau que celui-ci renverse : c'est bien un pied
        Scene s(true, {{8, M({0})}}); poser(); s.L->P->tournage = true; s.sauter(0); s.lire(5); Scene::ecrire(M({0})); s.lire(6); V(!s.L->casseConnue(9, 8) && s.L->casseConnue(9, 1e9f));
    }
    {   // le clip le renverse à 8 s, une piste à 5 s : plus rien dès le premier
        Scene s(true, {{2, M({1})}}, M({1})); poser(); lecture::Racine q; q.identifiant = 9, q.t = 8, q.suivante = 1; s.L->P->racines.push_back(q); q.t = 5, q.suivante = 0; s.L->P->racines.push_back(q), s.L->parIdentifiant[9] = 0;
        s.sauter(6); V(!reparees && !coupsDonnes); s.sauter(1); EST({});
    }
    {   // rien dans le clip ne l'explique : on n'y touche pas
        Scene s(false, {}, M({3})); poser(); s.tir(2, {}, 300); s.sauter(0); s.lire(5); EST({3}); s.sauter(0); EST({3}); V(!reparees);
    }
    {   // le jeu recharge le coin et redonne la même place : jamais l'ancien numéro
        Scene s(true, {{2, M({1})}}); poser(); s.sauter(0); s.lire(3); EST({1}); placer(0, 9, 10, 10, 2, false), poser(), memset(parties, 0, sizeof parties); s.sauter(3); EST({1}); V(!perimes);
        placer(0, 9, 10, 10, 2, false), poser(); s.L->rendreCassees(); V(!perimes);
    }
    {   // tombé avant le clip, son morceau par terre : laissé à deduire() ; sans morceau, ou si le clip en parle, remis
        for (const int cas : {0, 1, 2}) {
            Scene s(true, cas == 2 ? Etats{{2, M({1})}} : Etats{}, M({1})); poser(); if (cas != 1) placer(1, 0, 14, 10, 2, true);
            s.sauter(0); V(bool(Scene::vrai()) == (cas == 0)); s.L->rendreCassees(); EST({1});
        }
    }
    {   // un objet que le clip renverse ensuite : ses lampes suivent le clip jusqu'au choc, puis on n'y touche plus
        Scene s(true, {{2, M({1})}, {8, M({0, 1})}}, M({1})); poser(); lecture::Racine q; q.identifiant = 9, q.t = 8, s.L->P->racines.push_back(q), s.L->parIdentifiant[9] = 0;
        s.sauter(0); EST({}); s.L->P->racines[0].e = pool; s.sauter(5); EST({1}); Scene::ecrire(M({0, 3})); const int n = reparees; s.sauter(9); EST({0, 1, 3}); V(reparees == n); s.sauter(5); EST({1});
    }
    {   // rogner une piste au milieu : la lampe cassée avant ne tombe pas avec la suivante
        lecture::Prise Q; Q.duree = 10; Q.bris[9] = {{-1, M({0})}, {2, M({0, 1})}, {5, M({0, 1, 2})}}; lecture::rogner(Q, 3, 9); V(Q.bris[9].size() == 1 && Q.bris[9][0].m == M({2}));
    }
    {   // deux couches
        const Etats l{{1, M({1}), 0}, {2, M({5}), 1}, {3, M({1, 2}), 0}};
        V(bris::aLinstant(l, 0.5f) == Masque{}); V(bris::aLinstant(l, 2.5f) == M({1, 5})); V(bris::aLinstant(l, 3) == M({1, 2, 5}));
        Etats q{{-1, M({1})}, {2, M({1, 4})}}; lecture::sansLeDeja(q); V(q.size() == 1 && q[0].m == M({4}));
    }
    {   // d'un fichier : l'instant du tir, pas celui où l'enregistreur l'a vu
        const float pied[3]{100, 100, 10}; lecture::Prise P; P.bris[7] = {{-1, {}}, {2.2f, M({1})}, {9, M({1, 2})}}; P.brisDits = {{7, {pied[0], pied[1], pied[2]}, 0}, {7, {pied[0], pied[1], pied[2]}, -1}};
        tirs::BlocTir loin{}, bon{}; loin.impact[0] = 300; bon.impact[0] = 101, bon.impact[1] = 100, bon.impact[2] = 19;
        P.tirs = {{1.5f, bon}, {2.05f, bon}, {2.15f, loin}}; lecture::dater(P);
        V(P.bris[7][1].t == 2.05f); V(P.bris[7][2].t == 9); V(P.bris[7][0].t == -1);
        P.bris[8] = {{-1, M({1})}}, P.brisDits = {{8, {pied[0], pied[1], pied[2]}, 6}}, lecture::dater(P); V(P.bris[8][0].t == 2.05f);  // vu de près bien après le tir
    }
    printf(ko ? "%d ECHECS\n" : "tout est bon\n", ko);
    return ko != 0;
}
