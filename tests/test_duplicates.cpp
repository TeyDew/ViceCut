// Le clip et une piste ajoutée ont touché les mêmes objets, ou en ont l'air (playback.h : jumeler, sansChargement), hors du jeu.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
template <class F>
static Piste piste(uint8_t genre, int couche, float de, float a, F&& ou) {
    Piste p;
    p.genre = genre, p.couche = couche, p.debut = de, p.fin = a;
    for (float t = de; t < a; t += 1 / 40.f) { Cle c{t, {}, {}}; ou(t, c.p, c.r), p.cles.push_back(c); }
    return p;
}
static int objet(Prise& P, Piste p, uint64_t id, float choc) {
    Racine q;
    q.identifiant = id, q.t = choc, q.couche = p.couche, q.piste = int(P.pistes.size()), p.racine = int(P.racines.size());
    P.racines.push_back(q), P.pistes.push_back(std::move(p));
    return q.piste;
}
int main() {
    SetConsoleOutputCP(65001);
    Prise P;
    P.duree = 20;
    auto camion = [](float t, float* p, float* r) { p[0] = 0, p[1] = 10 * t, p[2] = 1, r[2] = 0; };
    auto auto_ = [](float t, float* p, float* r) { p[0] = 30, p[1] = 15 * t, p[2] = 1, r[2] = 0; };
    P.pistes.push_back(piste(prise::Voiture, 0, 0, 20, camion));
    P.pistes.push_back(piste(prise::Voiture, 1, 0, 20, auto_));
    const int carton = objet(P, piste(prise::Objet, 1, 5, 5.5f, [&](float t, float* p, float* r) { camion(t, p, r), p[0] += 0.4f, p[1] -= 1.5f, p[2] += 0.6f; }), 101, 5);
    const int fantome = objet(P, piste(prise::Objet, 1, 7, 7.4f, [](float t, float* p, float*) { p[0] = 60, p[1] = 100 + 11 * t, p[2] = 2; }), 102, 7);
    // Un panneau que la voiture de la piste renverse : il part en tournant.
    const int panneau = objet(P, piste(prise::Objet, 1, 9, 10, [](float t, float* p, float* r) { p[0] = 30.5f, p[1] = 135 + 14 * (t - 9), p[2] = 2, r[0] = 5 * (t - 9); }), 103, 9);
    // Une borne poussée tout droit sans tourner, mais au pare-chocs de la voiture : c'est bien elle.
    const int borne = objet(P, piste(prise::Objet, 1, 12, 12.5f, [](float t, float* p, float*) { p[0] = 30, p[1] = 182.8f + 14 * (t - 12), p[2] = 1; }), 104, 12);
    const int bouge = objet(P, piste(prise::Objet, 1, 13, 14, [](float t, float* p, float*) { p[0] = 80, p[1] = 0.3f * (t - 13), p[2] = 1; }), 105, 13);
    // Le même chargement, mais vu par le clip : il est à lui.
    const int leur = objet(P, piste(prise::Objet, 0, 5, 5.5f, [](float t, float* p, float*) { p[0] = 90, p[1] = 11 * t, p[2] = 2; }), 106, 5);
    verifier(sansChargement(P, 1) == 2, "deux chargements reconnus");
    verifier(P.pistes[size_t(carton)].ecartee && P.pistes[size_t(fantome)].ecartee, "le carton du camion du clip et celui d'un camion cache");
    verifier(!P.racines[0].identifiant && P.racines[0].piste < 0 && P.pistes[size_t(carton)].racine < 0, "leur original n'est plus touche");
    verifier(!P.pistes[size_t(panneau)].ecartee, "le panneau renverse reste");
    verifier(!P.pistes[size_t(borne)].ecartee, "la borne poussee reste");
    verifier(!P.pistes[size_t(bouge)].ecartee && !P.pistes[size_t(leur)].ecartee, "ce qui bouge a peine et ce qui est au clip restent");

    // Le même poteau : la piste à 9 s, le clip à 11 s.
    const int duClip = objet(P, piste(prise::Objet, 0, 11, 12, [](float, float* p, float*) { p[0] = 31; }), 103, 11);
    jumeler(P);
    auto L = std::make_unique<Lecteur>();
    L->P = std::make_unique<Prise>(std::move(P));
    const Piste &a = L->P->pistes[size_t(panneau)], &b = L->P->pistes[size_t(duClip)];
    g_cachees = 0;
    verifier(L->vivante(a, 9.5f) && !L->vivante(b, 11.5f), "touche deux fois, il ne tombe qu'au premier choc");
    g_cachees = 2;
    verifier(!L->vivante(a, 9.5f) && L->vivante(b, 11.5f), "piste cachee : c'est le clip qui le fait tomber");
    g_cachees = 0;
    L->P->racines[size_t(b.racine)].prise = true;
    verifier(!L->vivante(b, 11.5f), "touche pendant l'ajout d'une piste avant le clip : le clip laisse faire");
    verifier(L->vivante(L->P->pistes[size_t(borne)], 12.2f), "un objet seul n'est pas concerne");

    // Les portières qu'une prise d'avant la 1.38.1 dit arrachées (0x04 : avant droite, vitre 1 ; 0x20 : le coffre).
    const uint8_t S = prise::PORTES_SURES;
    verifier(prise::portesCrues(0x04, 0x3c, -1) == 0, "portiere dite arrachee, sa vitre entiere : elle y est");
    verifier(prise::portesCrues(0x04, 0x3d, 0) == 0, "portiere dite arrachee, rien ne manque a la tole : elle y est");
    verifier(prise::portesCrues(0x04, 0x3e, -1) == (0x04 | S) && prise::portesCrues(0x04, 0x3e, 1) == (0x04 | S), "sans sa vitre : vraiment partie");
    verifier(prise::portesCrues(0x02, 0x04, -1) == (0x02 | S) && prise::portesCrues(0x02, 0x02, -1) == 0, "arriere gauche : la vitre 2, pas la 1");
    verifier(prise::portesCrues(0x20, 0x7c, -1) == 0 && prise::portesCrues(0x20, 0x7c, 1) == (0x20 | S), "un coffre ne part pas d'une voiture neuve");
    verifier(prise::portesCrues(0x04 | S, 0, 0) == (0x04 | S), "verifiee a l'enregistrement : crue");
    // Deux pompes à essence du même modèle, à 6 m : la première éclate en trois débris à 5 s, dont l'un dit venir de la seconde. Une troisième, que la prise
    // ne connaît que par ses débris, éclate à 6 s. Un cône du même coin est seulement poussé.
    {
        Prise Q;
        Q.duree = 10, Q.version = 7;
        const auto en = [](float x, float vite, float t0) { return [=](float t, float* p, float*) { p[0] = x + vite * (t - t0), p[1] = 0, p[2] = 5; }; };
        const auto mettre = [&](Piste p, uint64_t modele, uint64_t id, float x, bool exacte, float t) {
            p.modele = modele, p.vue = p.debut, p.id = uint32_t(Q.pistes.size() + 1);
            Q.parId[p.id] = int(Q.pistes.size());
            if (!id) return Q.pistes.push_back(std::move(p)), int(Q.pistes.size()) - 1;
            const int k = objet(Q, std::move(p), id, t);
            Q.racines.back().p[0] = x, Q.racines.back().p[2] = 5, Q.racines.back().exacte = exacte;
            return k;
        };
        const int un = mettre(piste(prise::Objet, 0, 0, 0.02f, en(0, 0, 0)), 7, 201, 0, false, 0), deux = mettre(piste(prise::Objet, 0, 2, 2.02f, en(6, 0, 0)), 7, 202, 6, false, 2);
        const int d1 = mettre(piste(prise::Objet, 0, 5, 6, en(0, 1, 5)), 7, 201, 0, true, 5), d2 = mettre(piste(prise::Objet, 0, 5.05f, 6, en(0.1f, 4, 5)), 7, 202, 6, true, 5), d3 = mettre(piste(prise::Objet, 0, 5.1f, 6, en(0.2f, 9, 5)), 7, 0, 0, false, 5);
        const int e1 = mettre(piste(prise::Objet, 0, 6, 7, en(20, 2, 6)), 7, 203, 20, true, 6), e2 = mettre(piste(prise::Objet, 0, 6.1f, 7, en(20, 3, 6)), 7, 0, 0, false, 6);
        const int cone = mettre(piste(prise::Objet, 0, 5, 6, en(1, 2, 5)), 8, 204, 1, false, 5);
        const size_t avant = Q.pistes.size();
        verifier(eclater(Q) == 2, "deux pompes ont eclate, pas celle d'a cote");
        const auto& p1 = Q.pistes[size_t(un)];
        verifier(p1.fin == 5 && p1.racine >= 0 && Q.racines[size_t(p1.racine)].eclatee && Q.racines[size_t(p1.racine)].identifiant == 201, "la premiere tient debout jusqu'a l'explosion");
        verifier(Q.pistes[size_t(d1)].eclatDe == un && Q.pistes[size_t(d2)].eclatDe == un && Q.pistes[size_t(d3)].eclatDe == un, "ses trois debris sont a elle");
        verifier(Q.pistes[size_t(d1)].racine < 0 && Q.pistes[size_t(d2)].racine < 0 && Q.pistes[size_t(d1)].debut == 5, "ils n'existent qu'a partir de la");
        verifier(Q.pistes[size_t(deux)].fin > 1 && Q.pistes[size_t(deux)].racine >= 0 && !Q.racines[size_t(Q.pistes[size_t(deux)].racine)].eclatee, "la seconde reste entiere");
        verifier(Q.pistes.size() == avant + 1 && Q.pistes.back().fin == 6 && Q.pistes[size_t(e1)].eclatDe == int(avant) && Q.pistes[size_t(e2)].eclatDe == int(avant), "la troisieme, jamais vue entiere, l'est avant d'eclater");
        verifier(Q.pistes[size_t(cone)].eclatDe < 0 && Q.pistes[size_t(cone)].racine >= 0, "le cone pousse n'est pas un debris");
        Q.pistes[size_t(d2)].acteur = 3;
        trierDebris(Q);
        verifier(Q.pistes[size_t(d1)].orpheline && Q.pistes[size_t(d3)].orpheline, "un vrai debris est encore dans le jeu : pas de copie des autres");
        verifier(!Q.pistes[size_t(e1)].orpheline && Q.pistes[size_t(e2)].orpheline, "aucun vrai : un seul tombe, celui qui part le moins loin");
    }
    // Les douilles et les flammes d'une prise d'avant qu'elles soient gardées : un pistolet vise le nord, puis un revolver.
    {
        Prise Q;
        Q.duree = 5, Q.avecEffets = true;
        tirs::BlocTir b{};
        b.genre = tirs::BALLE, b.arme = 0x362C337E, b.a[0] = 10, b.a[2] = 2, b.b[0] = 10, b.b[1] = 50, b.b[2] = 2;
        Q.tirs.push_back({1.5f, b});
        b.arme = 0xB0942FB7, Q.tirs.push_back({2, b});
        const auto [d, f] = ejecter(Q);
        const uint32_t DOUILLE = vfx::joaat("weap_eject_pistol_9"), FLAMME = vfx::joaat("weap_muz_handgun");
        const auto combien = [&](uint32_t e) { return std::count_if(Q.particules.begin(), Q.particules.end(), [&](const vfx::Effet& x) { return x.effet == e; }); };
        verifier(std::all_of(Q.particules.begin(), Q.particules.end(), [](const vfx::Effet& x) { return x.meurt < x.nait + 0.2f; }), "elles ne durent qu'un instant");
        verifier(d == 1 && f == 2 && combien(DOUILLE) == 1 && combien(FLAMME) == 2, "une douille par balle de pistolet, aucune pour le revolver, une flamme pour chacun");
        const auto c = std::find_if(Q.particules.begin(), Q.particules.end(), [&](const vfx::Effet& x) { return x.effet == DOUILLE; });
        const auto& r = c->ou.front().v;
        verifier(c->nait > 1.5f && c->nait < 1.6f && std::fabs(r.p[0] - 10) < 0.01f && std::fabs(r.p[1] + 0.18f) < 0.01f, "elle sort juste apres la balle, derriere le bout du canon");
        Q.avecDouilles = true;
        const auto [d2_, f2_] = ejecter(Q);
        verifier(d2_ == 0 && f2_ == 2, "la prise a deja ses douilles, pas ses flammes");
        Q.avecFlammes = true;
        const auto [d3_, f3_] = ejecter(Q);
        verifier(d3_ == 0 && f3_ == 0, "la prise a deja les deux");
    }
    // Trois policiers côte à côte tirent ensemble, puis en rafale. La caméra n'en voit qu'un : lui seul a ses flammes, d'une sorte puis de l'autre.
    {
        const uint32_t FLAMMES[]{vfx::joaat("weap_muz_handgun"), vfx::joaat("weap_muz_handgun_alt")};
        for (const float ecart : {0.6f, 3.f}) for (int vu = -1; vu < 3; vu++) {
            Prise Q;
            Q.duree = 5, Q.avecEffets = Q.avecDouilles = Q.avecFlammes = true;
            for (int k = 0; k < 3; k++) {
                Piste q, w;
                q.genre = prise::Ped, q.fin = 5, q.id = uint32_t(k + 1), q.cles.push_back(Cle{0, {ecart * float(k), 0, 0}, {0, 0, 0}});
                w.genre = prise::Objet, w.fin = 5, w.id = uint32_t(k + 11), w.arme = 0x5875B5DC, w.porteurArme = 2 * k, w.nomsArme.push_back({0, w.arme}), w.cles.push_back(Cle{0, {ecart * float(k), 0, 1}, {0, 0, 90}});
                Q.parId[q.id] = 2 * k, Q.pistes.push_back(q), Q.pistes.push_back(w);
            }
            for (int n = 0; n < 8; n++) for (int k = 0; k < 3; k++) {
                const float t = 1 + 0.07f * float(n);
                const vfx::Repere w = vfx::repere(Vec{ecart * float(k), 0, 1}, Vec{0, 0, 90});
                tirs::BlocTir b{};
                b.id = uint32_t(k + 1), b.genre = tirs::BALLE, b.arme = 0x5875B5DC;
                for (int j = 0; j < 3; j++) b.a[j] = w.m[12 + j] + 0.1f * w.m[j] + 0.047f * w.m[8 + j], b.b[j] = b.a[j] + 40 * w.m[j];
                Q.tirs.push_back({t, b});
                if (k != vu) continue;
                vfx::BlocEffet e{};
                e.effet = FLAMMES[n % 2];
                vfx::Repere m = w;
                memcpy(&m.m[12], b.a, 12), e.ou = vfx::dans(m.m, nullptr);
                Q.particules.emplace_back(e, t - (n % 3 ? 0.02f : 0.04f)), Q.particules.back().meurt = t + 0.09f;
            }
            const auto [d, f] = ejecter(Q);
            int chacun[3]{};
            for (const vfx::Effet& x : Q.particules) if (estFlamme(x.effet) && x.arme >= 0) chacun[(x.arme - 1) / 2]++;
            verifier(d == 24 && f == (vu < 0 ? 24 : 16) && chacun[0] == 8 && chacun[1] == 8 && chacun[2] == 8, "une flamme par balle et par tireur, vu ou pas, aucune en double");
        }
    }
    // Un fusil dont la flamme ne nous est pas connue : la prise le dit, ou son nom lu dans la recette du jeu. Une étincelle au même endroit n'en est pas une.
    for (const int cas : {0, 1, 2}) {
        const bool flamme = cas > 0;
        static const char* nom;
        static uint8_t recette[0x40];
        nom = cas == 1 ? "weap_muz_rifle_suppressed" : "sparks_metal", memcpy(recette + 0x20, &nom, sizeof nom);
        vh::memRead = [](const void* de, void* vers, size_t n) -> BOOL { return memcpy(vers, de, n), TRUE; };
        vfx::g_rang = [](uint32_t* rang, uint32_t effet) { return *rang = effet, rang; };
        vfx::g_recette = [](uint32_t rang) -> uint8_t* { return rang == 0x1234 ? recette : nullptr; };
        Prise Q;
        Q.duree = 5, Q.avecEffets = Q.avecDouilles = Q.avecFlammes = true;
        tirs::BlocTir b{};
        b.genre = tirs::BALLE, b.arme = 0xD20C3144, b.b[0] = 50, Q.tirs.push_back({1, b});
        vfx::BlocEffet e{};
        e.effet = 0x1234, e.quoi = cas == 2 ? 4 : 0, e.ou = vfx::dans(vfx::repere(Vec{}, Vec{}).m, nullptr), Q.particules.emplace_back(e, 0.98f);
        const auto [d, f] = ejecter(Q);
        verifier(d == 1 && f == (flamme ? 0 : 1), cas == 2 ? "une flamme que la prise dit en est une" : flamme ? "une flamme inconnue se reconnait a son nom" : "une etincelle ne passe pas pour une flamme");
        vfx::g_rang = nullptr, vfx::g_recette = nullptr, vh::memRead = nullptr;
    }
    // La même chose en roulant, et à peu d'images par seconde : la flamme est vue une ou deux images avant la balle, née encore un peu avant.
    // Dans l'axe du canon, puis de côté.
    for (const bool cote : {false, true}) for (const float vite : {0.f, 20.f, 40.f}) for (const int ips : {15, 20, 30, 60}) for (const int avant : {1, 2}) for (const bool gardees : {true, false}) {
        Prise Q;
        Q.duree = 5, Q.avecEffets = true, Q.avecDouilles = Q.avecFlammes = gardees;
        const float vx = cote ? 0 : vite, vy = cote ? vite : 0;
        Piste q, w;
        q.genre = prise::Ped, q.fin = 5, q.id = 1, w.genre = prise::Objet, w.fin = 5, w.id = 2, w.arme = gardees ? 0x5875B5DC : 0x63701876, w.porteurArme = 0, w.nomsArme.push_back({0, w.arme});
        q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}}), q.cles.push_back(Cle{5, {5 * vx, 5 * vy, 0}, {0, 0, 0}});
        w.cles.push_back(Cle{0, {0, 0, 1}, {0, 0, 0}}), w.cles.push_back(Cle{5, {5 * vx, 5 * vy, 1}, {0, 0, 0}});
        for (int k = 0; k < 5 * ips; k++) Q.images.push_back(float(k) / float(ips));
        Q.parId[1] = 0, Q.pistes.push_back(q), Q.pistes.push_back(w);
        for (int n = 0; n < 6; n++) {
            const int k = ips + n * ips * 2 / 5;
            const float t = Q.images[size_t(k)], t_ = Q.images[size_t(k - avant)];
            tirs::BlocTir b{};
            b.id = 1, b.genre = tirs::BALLE, b.arme = w.arme, b.a[0] = vx * t + 0.1f, b.a[1] = b.b[1] = vy * t, b.a[2] = 1.047f, b.b[0] = b.a[0] + 40, b.b[2] = 1.047f, Q.tirs.push_back({t, b});
            if (!gardees) continue;
            vfx::BlocEffet e{};
            e.effet = vfx::joaat("weap_muz_handgun_alt"), e.age = 0.02f, e.ou = vfx::dans(vfx::repere(Vec{vx * t_ + 0.1f, vy * t_, 1.047f}, Vec{}).m, nullptr);
            Q.particules.emplace_back(e, t_), Q.particules.back().meurt = t_ + 0.09f;
        }
        const auto [d, f] = ejecter(Q);
        bool bon = d == 6 && f == (gardees ? 0 : 6);
        for (const vfx::Effet& x : Q.particules) if (estFlamme(x.effet)) bon &= x.arme == 1 && std::fabs(x.ou.front().v.p[0] - 0.1f) < 0.02f && std::fabs(x.ou.front().v.p[1]) < 0.02f;
        verifier(bon, gardees ? "en roulant ou a peu d'images par seconde, aucune flamme en double" : "et celles d'un vieux clip suivent l'arme, meme au canon inconnu");
    }
    // La balle part parfois à côté de l'arme, pas la flamme ni la douille : elles restent au bout du canon et dans son axe, même quand il est plus long que d'habitude.
    // Une balle notée en retard depuis une voiture lancée ne rallonge ni ne raccourcit le canon.
    struct { float long_, vite, retard; } const CANONS[]{{0.374f, 0, 0}, {0.47f, 0, 0}, {0.374f, 15, 0.24f}, {0.374f, -15, -0.24f}};
    for (const auto& [long_, vite, retard] : CANONS) {
        Prise Q;
        Q.duree = 5, Q.avecEffets = true;
        Piste q;
        q.genre = prise::Ped, q.fin = 5, q.id = 1, q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}});
        Q.parId[1] = 0, Q.pistes.push_back(q);
        Piste w;
        w.genre = prise::Objet, w.fin = 5, w.id = 2, w.arme = 0x298D4E30, w.porteurArme = 0, w.nomsArme.push_back({0, w.arme});
        w.cles.push_back(Cle{0, {4, 7, 1}, {0, 0, 0}}), w.cles.push_back(Cle{5, {4 + 5 * vite, 7, 1}, {0, 0, 0}});
        Q.pistes.push_back(w);
        tirs::BlocTir b{};
        b.id = 1, b.genre = tirs::BALLE, b.arme = w.arme, b.a[0] = 4 + long_, b.a[1] = 7, b.a[2] = 1.062f, b.b[0] = 50, b.b[1] = 7, b.b[2] = 1.062f;
        for (int k = 0; k < 4; k++) {
            const float t = 1 + 0.1f * float(k);
            b.a[0] = 4 + long_ - retard + vite * t, b.b[0] = b.a[0] + 46, Q.tirs.push_back({t, b});
        }
        b.a[0] += vite * 0.7f, b.b[0] += vite * 0.7f;
        b.a[1] -= 0.4f, b.a[2] -= 0.2f, Q.tirs.push_back({2, b});
        ejecter(Q);
        bool bon = Q.particules.size() == 10;
        for (const vfx::Effet& x : Q.particules) {
            const vfx::Repere arme = surLui(Q, Q.pistes[1], x.nait, {}, {});
            const auto r = vfx::dans(vfx::hors(x.ou.front().v, &arme).m, nullptr);
            const bool flamme = x.effet == vfx::joaat("weap_muz_mg_compensator_2");
            bon &= std::fabs(r.p[0] - 4 - vite * x.nait - (flamme ? long_ : 0.024f)) < 0.002f && std::fabs(r.p[1] - 7) < 0.002f && std::fabs(r.p[2] - 1.062f) < 0.002f && r.a[0] > 32000 && (flamme ? r.a[4] > 32000 : r.a[4] < -32000);
        }
        verifier(bon, "la flamme et la douille sortent de l'arme, pas du depart de la balle");
    }
    // Il court en tirant : la prise lit son corps une image avant l'arme. Rejouées, l'arme et sa flamme sont dans sa main à chaque image, une vraie flamme aussi.
    for (const bool gardees : {false, true}) {
        constexpr float PAS = 0.02f, VITE = 7;
        Prise Q;
        Q.duree = 3, Q.avecEffets = true, Q.avecDouilles = Q.avecFlammes = gardees;
        Piste q, w;
        q.genre = prise::Ped, q.fin = 3, q.id = 1, w.genre = prise::Objet, w.fin = 3, w.id = 2, w.arme = 0x298D4E30, w.porteurArme = 0, w.nomsArme.push_back({0, w.arme});
        for (int k = 0; k < 150; k++) {
            const float t = PAS * float(k);
            Q.images.push_back(t), q.cles.push_back(Cle{t, {VITE * t, 0, 0}, {0, 0, 0}}), w.cles.push_back(Cle{t, {VITE * (t - PAS) + 0.3f, 0, 0.4f}, {0, 0, 0}});
        }
        Q.parId[1] = 0, Q.pistes.push_back(q), Q.pistes.push_back(w);
        tirs::BlocTir b{};
        b.id = 1, b.genre = tirs::BALLE, b.arme = w.arme, b.a[0] = VITE + 0.3f + 0.374f, b.a[2] = 0.462f, b.b[0] = b.a[0] + 40, b.b[2] = 0.462f;
        Q.tirs.push_back({1, b});
        if (gardees) {
            vfx::BlocEffet e{};
            e.effet = vfx::joaat("weap_muz_mg_compensator_2");
            for (int k = 0; k < 4; k++) {
                const float t = 1.02f + PAS * float(k);
                vfx::Repere m = vfx::repere(Vec{VITE * (t - PAS) + 0.674f, 0, 0.462f}, Vec{});
                e.ou = vfx::dans(m.m, nullptr);
                if (!k) Q.particules.emplace_back(e, t); else Q.particules.back().ou.push_back({t, e.ou});
            }
            Q.particules.back().meurt = 1.1f;
        }
        ejecter(Q);
        bool bon = !Q.particules.empty(), vue = false;
        for (const vfx::Effet& x : Q.particules) {
            if (x.effet != vfx::joaat("weap_muz_mg_compensator_2")) continue;
            vue = true;
            for (float t = x.nait; t < x.nait + 0.09f; t += 0.007f) {
                const vfx::Repere arme = surLui(Q, Q.pistes[1], t, {VITE * t}, {}), r = vfx::hors(x.ou.front().v, &arme);
                bon &= std::fabs(arme.m[12] - VITE * t - 0.3f) < 0.002f && std::fabs(r.m[12] - VITE * t - 0.674f) < 0.002f && std::fabs(r.m[14] - 0.462f) < 0.002f;
                // L'arme refaite a un canon plus long que la vraie : la flamme sort du bout de celui que l'on voit.
                const float bout[3]{0.511f, 0, 0.062f};
                vfx::Repere long_ = arme;
                auBout(long_, x.ou.front().v.p, bout);
                const vfx::Repere f = vfx::hors(x.ou.front().v, &long_);
                bon &= x.flamme && std::fabs(f.m[12] - VITE * t - 0.811f) < 0.002f && std::fabs(f.m[13]) < 0.002f && std::fabs(f.m[14] - 0.462f) < 0.002f;
            }
        }
        verifier(bon && vue, gardees ? "une vraie flamme suit l'arme de celui qui court" : "une flamme posee suit l'arme de celui qui court");
    }
    // Une arme dont on ne connaît pas le canon, tournée vers le nord, qui ne tire qu'une fois : sa flamme la suit aussi, dans son axe ; sa douille reste où part la balle.
    // Si l'arme connue à cet instant est loin de la balle ou vise ailleurs, c'est sa jumelle qui a tiré : la flamme reste où part la balle.
    for (const auto& [cote, tourne] : {std::pair{0.f, 0.f}, {0.6f, 0.f}, {0.f, 0.75f}}) {
        const bool sienne = cote == 0 && tourne == 0;
        Prise Q;
        Q.duree = 5, Q.avecEffets = true;
        Piste q, w;
        q.genre = prise::Ped, q.fin = 5, q.id = 1, q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}});
        w.genre = prise::Objet, w.fin = 5, w.id = 2, w.arme = 0xD20C3144, w.porteurArme = 0, w.nomsArme.push_back({0, w.arme}), w.cles.push_back(Cle{0, {4 + cote, 7, 1}, {0, 0, 1.5707963f + tourne}});
        Q.parId[1] = 0, Q.pistes.push_back(q), Q.pistes.push_back(w);
        tirs::BlocTir b{};
        b.id = 1, b.genre = tirs::BALLE, b.arme = w.arme, b.a[0] = 4, b.a[1] = 7.3f, b.a[2] = 1.05f, b.b[0] = 4, b.b[1] = 50, b.b[2] = 1.05f;
        Q.tirs.push_back({2, b});
        ejecter(Q);
        bool bon = Q.particules.size() == 2;
        for (const vfx::Effet& x : Q.particules) {
            const auto& r = x.ou.front().v;
            const bool flamme = x.effet == vfx::joaat("weap_muz_rifle");
            bon &= x.flamme == (flamme && sienne) && x.arme == (flamme && sienne ? 1 : -1);
            if (flamme && !sienne) bon &= std::fabs(r.p[0] - 4) < 0.002f && std::fabs(r.p[1] - 7.3f) < 0.002f && r.a[1] > 32000;
            else if (flamme) bon &= std::fabs(r.p[0] - 0.3f) < 0.002f && std::fabs(r.p[1]) < 0.002f && std::fabs(r.p[2] - 0.05f) < 0.002f && r.a[0] > 32000;
        }
        verifier(bon, sienne ? "une arme au canon inconnu : sa flamme la suit" : "une autre arme que celle du tir : la flamme reste au depart de la balle");
    }
    // L'arme d'un policier, ramassée par le joueur à 6 s : une piste pour chacun, et les autres gardent leur rang.
    {
        Prise Q;
        Q.duree = 10;
        for (int i = 0; i < 2; i++) { Piste q; q.genre = prise::Ped, q.fin = 10, q.id = uint32_t(i + 1), Q.parId[q.id] = i, Q.pistes.push_back(q); }
        Piste a = piste(prise::Objet, 0, 1, 10, [](float t, float* p, float*) { p[0] = t; });
        a.id = 3, a.modele = 9, a.arme = 7, a.porteurArme = 1, a.nomsArme = {{1.f, 7u}, {6.f, 7u}}, a.porteurs = {{1.f, 0}, {6.f, 1}};
        Q.parId[3] = 2, Q.pistes.push_back(a);
        Piste apres;
        apres.genre = prise::Voiture, apres.id = 4, Q.parId[4] = 3, Q.pistes.push_back(apres);
        const int combien = passer(Q);
        const Piste &un = Q.pistes[2], &deux = Q.pistes.back();
        verifier(combien == 1 && Q.pistes.size() == 5 && Q.pistes[3].id == 4 && Q.parId[3] == 2, "une arme passee d'une main a l'autre : sa suite va a la fin, rien ne change de rang");
        verifier(un.porteurArme == 0 && un.fin == 6 && un.nomsArme.size() == 1 && un.cles.back().t <= 6, "le premier l'a jusqu'a ce qu'on la lui prenne");
        verifier(deux.porteurArme == 1 && deux.debut == 6 && deux.nomsArme.size() == 1 && deux.cles.front().t == 6 && std::fabs(deux.cles.front().p[0] - 6) < 0.05f && deux.id != 3 && Q.parId[deux.id] == 4, "le second ne l'a que depuis");
        manier(Q);
        verifier(tenue(Q, Q.pistes[0], 3) == 2 && tenue(Q, Q.pistes[1], 3) < 0 && tenue(Q, Q.pistes[1], 8) == 4 && tenue(Q, Q.pistes[0], 8) < 0, "chacun la tient a son tour");
    }
    // La M4 d'un policier, ramassée par le joueur qui tire avec, puis une autre fois avec un autre nom : elle garde le modèle de son premier porteur et la longueur de son canon.
    for (const bool autreNom : {false, true}) {
        Prise Q;
        Q.duree = 10;
        for (int i = 0; i < 2; i++) { Piste q; q.genre = prise::Ped, q.fin = 10, q.id = uint32_t(i + 1), q.modele = uint64_t(100 + i), q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}}), Q.parId[q.id] = i, Q.pistes.push_back(q); }
        const uint32_t M4 = 0x298D4E30, SUITE = autreNom ? 0x5875B5DC : M4;
        Piste a = piste(prise::Objet, 0, 1, 10, [](float, float* p, float*) { p[0] = 1; });
        a.montures = {{M4, {{1, 11}, {2, 22}}}, {0x5875B5DC, {{3, 33}}}};
        a.id = 3, a.modele = 9, a.arme = SUITE, a.porteurArme = 1, a.nomsArme = {{1.f, M4}, {6.f, SUITE}}, a.porteurs = {{1.f, 0}, {6.f, 1}};
        Q.parId[3] = 2, Q.pistes.push_back(a);
        passer(Q), manier(Q);
        tirs::BlocTir b{};
        b.id = 2, b.genre = tirs::BALLE, b.arme = SUITE, b.a[2] = 0.062f, b.b[0] = 50, b.b[2] = 0.062f;
        for (const float x : {0.36f, 0.374f, 0.40f}) b.a[0] = 1 + x, Q.tirs.push_back({8 + x, b});
        Q.pistes[0].arme = M4, Q.pistes[1].arme = 0x77;
        provenances(Q);
        const Piste &un = Q.pistes[2], &deux = Q.pistes.back();
        if (!autreNom) verifier(un.chez == 100 && deux.chez == 100 && std::fabs(un.canon - 0.374f) < 0.002f && un.canon == deux.canon, "une arme ramassee garde ses pieces : celles de son premier porteur");
        else verifier(un.chez == 100 && un.canon == 0 && deux.chez == 101 && std::fabs(deux.canon - 0.374f) < 0.002f, "un autre nom : ce n'est plus la meme arme");
        verifier(un.monture.size() == 2 && deux.monture.size() == (autreNom ? 1u : 2u) && un.monture[0].quoi == 11, "chaque arme a les pieces dites a son nom");
        verifier(Q.pistes[0].monture == un.monture && Q.pistes[1].monture.empty(), "et celui qui la recoit a sa naissance les connait");
    }
    // Les chargeurs : né contre l'arme de celui qui la tient, oui ; loin d'elle, ou contre une arme que personne ne tient, non.
    {
        Prise Q;
        Q.duree = 10;
        const auto objet = [&](uint64_t modele, float x, float debut) {
            Piste p;
            p.genre = prise::Objet, p.modele = modele, p.debut = p.vue = debut, p.fin = 10;
            p.cles.push_back(Cle{debut, {x, 0, 0}, {0, 0, 0}});
            Q.pistes.push_back(p);
            return int(Q.pistes.size()) - 1;
        };
        Piste q;
        q.genre = prise::Ped, q.fin = 10, q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}});
        Q.pistes.push_back(q);
        const int arme = objet(1, 0, 0), posee = objet(2, 5, 0);
        Q.pistes[size_t(arme)].arme = 0x5DD5E66D, Q.pistes[size_t(arme)].porteurArme = 0, Q.pistes[size_t(arme)].nomsArme.push_back({0, 0x5DD5E66D});
        Q.pistes[size_t(posee)].arme = 0x241C85A2;
        const int bon = objet(3, 0.1f, 4), main = objet(3, 0.5f, 5), parTerre = objet(3, 8, 0), loin = objet(4, 3, 4), autre = objet(5, 5, 4), ecarte = objet(6, 0.3f, 4);
        manier(Q);
        verifier(chargeurs(Q) == 3 && Q.pistes[size_t(bon)].chargeurDe == 0x5DD5E66D && Q.pistes[size_t(main)].chargeurDe && Q.pistes[size_t(parTerre)].chargeurDe && !Q.pistes[size_t(ecarte)].chargeurDe && !Q.pistes[size_t(loin)].chargeurDe && !Q.pistes[size_t(autre)].chargeurDe, "un chargeur, reconnu contre l'arme tenue");
    }
    // Au début d'une prise, chacun est regardé à son tour : ce qu'il avait alors en main, il le tenait déjà. Une vieille prise ne dit pas les mains vides.
    {
        Prise Q;
        Q.duree = 10;
        for (int k = 0; k < 2; k++) {
            Piste ped, arme;
            ped.genre = prise::Ped, ped.fin = 10;
            arme.genre = prise::Objet, arme.fin = 7, arme.arme = 0x5DD5E66D, arme.porteurArme = k * 2, arme.nomsArme.push_back({k ? 3.f : 1.5f, 0x5DD5E66D});
            if (k) ped.mainsVides.push_back(1.5f);
            Q.pistes.push_back(ped), Q.pistes.push_back(arme);
        }
        manier(Q);
        const Piste &deja = Q.pistes[0], &apres = Q.pistes[2];
        verifier(tenue(Q, deja, 0.2f) == -1 && tenue(Q, deja, 1) == 1, "vieille prise : une demi-seconde avant qu'on la nomme, pas plus");
        for (Piste& p : Q.pistes) p.regarde = true;
        verifier(tenue(Q, deja, 0.2f) == 1 && tenue(Q, deja, 2) == 1 && tenue(Q, deja, 8) == -1, "il la tenait des la premiere image, et plus apres l'avoir lachee");
        verifier(tenue(Q, apres, 0.2f) == -1 && tenue(Q, apres, 2.8f) == -1 && tenue(Q, apres, 3.1f) == 3, "sortie plus tard : les mains vides jusque-la");
        Q.pistes[3].debut = Q.pistes[3].vue = 2.6f;
        verifier(tenue(Q, apres, 2.5f) == -1 && tenue(Q, apres, 2.7f) == 3, "nee depuis le dernier regard : dans sa main avant qu'on la nomme");
        Q.pistes[3].vue = 0;
        verifier(tenue(Q, apres, 2.7f) == -1, "par terre depuis le debut, dans une piste coupee : pas ramassee avant l'heure");
        Q.pistes[3].debut = 0, Q.pistes[2].mainsVides = {0, 0.3f}, Q.pistes[2].annoncees = {{0.f, 0x5DD5E66D}};
        manier(Q);
        verifier(tenue(Q, apres, 1) == -1 && tenue(Q, apres, 3.1f) == 3, "rangee avant d'etre suivie : pas en main jusqu'a ce qu'il la ressorte");
        Q.pistes[2].mainsVides = {1.5f}, Q.pistes[2].annoncees.clear(), Q.pistes[2].annoncees = {{1.5f, 0x5DD5E66D}};
        manier(Q);
        verifier(tenue(Q, apres, 0.2f) == 3 && tenue(Q, apres, 2) == 3, "tenue avant d'etre suivie : dans sa main des le debut");
        Q.pistes[2].annoncees = {{1.5f, 0x298D4E30}};
        manier(Q);
        verifier(tenue(Q, apres, 0.2f) == -1 && tenue(Q, apres, 2) == -1, "il en tenait une autre, perdue : celle qu'il ramasse n'est pas dans sa main");
        Q.pistes[2].annoncees.clear(), Q.pistes[0].mainsVides = {0.5f, 6};
        for (Piste& p : Q.pistes) p.regarde = false;
        manier(Q);
        verifier(tenue(Q, deja, 1) == -1 && tenue(Q, deja, 2) == 1 && tenue(Q, deja, 6.5f) == -1 && tenue(Q, apres, 2.8f) == -1, "vieille prise : les mains dites vides le restent");
    }
    // Une recharge : l'arme est vide entre le départ de l'ancien chargeur et la fin du neuf, que l'ancien traîne par terre ou finisse dans une poche.
    {
        Prise Q;
        Q.duree = 60;
        const auto objet = [&](uint64_t modele, float x, float debut, float fin) {
            Piste p;
            p.genre = prise::Objet, p.modele = modele, p.debut = p.vue = debut, p.fin = fin;
            p.cles.push_back(Cle{debut, {x, 0, 0}, {0, 0, 0}});
            Q.pistes.push_back(p);
            return int(Q.pistes.size()) - 1;
        };
        Piste q;
        q.genre = prise::Ped, q.fin = 60, q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}});
        Q.pistes.push_back(q);
        const int arme = objet(1, 0, 0, 60);
        Q.pistes[size_t(arme)].arme = 0x5DD5E66D, Q.pistes[size_t(arme)].porteurArme = 0, Q.pistes[size_t(arme)].nomsArme.push_back({0, 0x5DD5E66D});
        objet(3, 0.29f, 10, 11), objet(3, 0.3f, 10.4f, 40);     // le vieux, tombé, n'est pas le plus près
        objet(3, 0.4f, 20, 21.3f), objet(3, 0.05f, 20.5f, 21.8f);  // le vieux, dans une poche, dure plus que le neuf
        objet(3, 0.05f, 30, 31);                                   // seul : rien à vider
        manier(Q), chargeurs(Q);
        const auto& v = Q.pistes[size_t(arme)].vides;
        const auto est = [](const auto& x, float de, float a) { return std::fabs(x.first - de) < 0.001f && std::fabs(x.second - a) < 0.001f; };
        verifier(v.size() == 2 && est(v[0], 10.4f, 11) && est(v[1], 20.5f, 21.3f), "une arme n'a plus de chargeur pendant la recharge");
    }
    // Un fusil à pompe : des cartouches vont à l'arme une par une, aucune n'est un chargeur.
    for (const uint64_t modele : {CARTOUCHE, uint64_t(3)}) {
        Prise Q;
        Q.duree = 60;
        const auto objet = [&](uint64_t m, float x, float debut, float fin) {
            Piste p;
            p.genre = prise::Objet, p.modele = m, p.debut = p.vue = debut, p.fin = fin;
            p.cles.push_back(Cle{debut, {x, 0, 0}, {0, 0, 0}});
            Q.pistes.push_back(p);
        };
        Piste q;
        q.genre = prise::Ped, q.fin = 60, q.cles.push_back(Cle{0, {0, 0, 0}, {0, 0, 0}});
        Q.pistes.push_back(q);
        objet(1, 0, 0, 60);
        Q.pistes[1].arme = 0x5DD5E66D, Q.pistes[1].porteurArme = 0, Q.pistes[1].nomsArme.push_back({0, 0x5DD5E66D});
        objet(modele, 0.05f, 10, 11), objet(modele, 0.05f, 12, 12.6f), objet(modele, 0.05f, 12.5f, 13.2f);
        manier(Q), chargeurs(Q);
        verifier(Q.pistes[1].vides.empty() && !Q.pistes[2].chargeurDe && !Q.pistes[3].chargeurDe && !Q.pistes[4].chargeurDe, "une cartouche n'est pas un chargeur");
    }
    // La sangle d'une arme : la prise en note la mise, son corps seul dit qu'elle s'en va. Celle de Jason, puis celle de Lucia.
    for (const auto& [SANGLE, OS_SANGLE] : SANGLES) {
        const auto personne = [SANGLE = SANGLE, OS_SANGLE = OS_SANGLE](bool joueur) {
            Piste q;
            q.genre = prise::Ped, q.joueur = true, q.copie = !joueur, q.fin = 60;
            std::vector<squelette::Partie> sans(4), avec(5);
            for (uint32_t i = 0; i < 5; i++) { if (i < 4) sans[i].marque = 10 + i; avec[i].marque = i < 4 ? 10 + i : OS_SANGLE; }
            q.formes = {sans, avec};
            for (const auto& [t, f] : {std::pair{0.f, 0}, {5.03f, 1}, {9.f, 0}, {20.02f, 1}}) { RefPose r{}; r.t = t, r.forme = f; q.poses.push_back(r); }
            const std::vector<allure::Piece> nu{{1, 7}, {2, 7}}, sangle{{1, 7}, {2, 7}, {SANGLE, 7}};
            q.tenues = {{0.02f, nu}, {5.f, sangle}, {20.f, sangle}};
            return q;
        };
        Prise Q;
        Q.duree = 60;
        Q.pistes = {personne(true), personne(false), personne(true), personne(true), personne(true)};
        Q.pistes[4].tenues = {{0.02f, {{1, 7}}}, {5.f, {{1, 7}, {99, 7}}}, {9.05f, {{1, 7}}}, {20.f, {{1, 7}, {99, 7}}}};
        for (auto& [t, v] : Q.pistes[2].tenues) for (auto& p : v) if (p.objet == SANGLE) p.objet = 99;  // celle d'un autre personnage, que l'on ne connaît pas
        for (int i : {2, 4}) for (auto& f : Q.pistes[size_t(i)].formes) for (auto& p : f) if (p.marque == OS_SANGLE) p.marque = 77;
        Q.pistes[3].poses.resize(1);
        sangler(Q), muer(Q);
        for (int i : {0, 2}) {
            const auto& t = Q.pistes[size_t(i)].tenues;
            const auto est = [&](size_t k, float x, size_t n) { return std::fabs(t[k].first - x) < 0.001f && t[k].second.size() == n; };
            verifier(t.size() == 4 && est(0, 0.02f, 2) && est(1, 5.03f, 3) && est(2, 9, 2) && est(3, 20.02f, 3) && Q.pistes[size_t(i)].sangles.size() == 1, i ? "une sangle inconnue se reconnait a sa mise" : "la sangle s'en va avec l'arme prise en main");
        }
        Piste& c = Q.pistes[1];
        c.joueur = false, muer(c);  // à l'ouverture : un autre tient déjà le rôle
        verifier(tenueA(c, 6).size() == 3 && tenueA(c, 10).size() == 2 && tenueA(c, 21).size() == 3, "sur une copie du joueur aussi");
        verifier(Q.pistes[4].sangles.empty() && Q.pistes[4].tenues.size() == 4, "une veste mise puis otee n'est pas une sangle");
        verifier(Q.pistes[3].tenues.size() == 3 && Q.pistes[3].sangles.empty(), "sans corps qui change, la tenue reste celle de la prise");
    }
    printf("%d ECHEC\n", rates);
    fflush(stdout), ExitProcess(UINT(rates));  // sans défaire le lecteur : il n'a pas de jeu
}
