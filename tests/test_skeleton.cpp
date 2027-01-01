// Vérifie skeleton.h sur un squelette fabriqué : lire une pose, la serrer, la remettre sur une autre pose, comparer.
#include <barrier>
#include <memory>
#include <thread>
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "../core/bodywork.h"

using namespace squelette;
constexpr int N = 90, A = 70, B = 20;  // deux parties : le corps et des pièces ajoutées
struct Faux {
    alignas(16) uint8_t s[0x200]{}, p0[0x80]{}, p1[0x80]{};
    alignas(16) uint8_t poses[N * 96 + 0x30 + (A + B) * 2 + 16]{};
    int16_t pa[A], pb[B];
    Faux(unsigned graine, int absent) {
        srand(graine);
        auto h = [](float k) { return (rand() / float(RAND_MAX) - 0.5f) * 2 * k; };
        *reinterpret_cast<uint8_t**>(s) = poses, *reinterpret_cast<int*>(s + 0x14) = 2;
        *reinterpret_cast<uint8_t**>(s + 0x18) = p0, *reinterpret_cast<uint8_t**>(s + 0x20) = p1;
        *reinterpret_cast<int*>(s + 0x1D0) = A, *reinterpret_cast<int*>(s + 0x1D8) = N;
        *reinterpret_cast<int16_t**>(s + 0x198) = pb, *reinterpret_cast<int16_t**>(p0 + 0x40) = pa;
        *reinterpret_cast<uint16_t*>(p0 + 0x6C) = A, *reinterpret_cast<uint16_t*>(p1 + 0x6C) = B;
        for (int i = 0; i < A; i++) pa[i] = int16_t(i ? i * 2 / 3 : -1);
        for (int i = 0; i < B; i++) pb[i] = int16_t((A + i) / 2);
        auto R = reinterpret_cast<Pose48*>(poses + N * 48);
        *R = {{0, 0, 0, 1}, {0, 0, 0}, {1, 1, 1}};
        auto L = reinterpret_cast<Pose48*>(poses), O = R + 1;
        auto place = reinterpret_cast<int16_t*>(poses + N * 96 + 0x30);
        for (int i = 0, k = 0; i < A + B; i++) {
            if (i == absent) { place[i] = -1; continue; }
            place[i] = int16_t(k);
            Pose48& l = L[k];
            float n = 0;
            for (float& q : l.q) q = h(1), n += q * q;
            for (float& q : l.q) q /= std::sqrt(n);
            for (float& p : l.p) p = h(0.2f);
            for (float& e : l.e) e = 1;
            int p = i < A ? pa[i] : pb[i - A];
            const Pose48& P = p < 0 || place[p] < 0 ? *R : O[place[p]];
            float t[3];
            multiplier(P.q, l.q, O[k].q), tourner(P.q, l.p, t);
            for (int j = 0; j < 3; j++) O[k].p[j] = P.p[j] + t[j], O[k].e[j] = 1;
            k++;
        }
    }
};
void* ref(const Entite* e) { return reinterpret_cast<void*>(e->a); }
void* sq(void* e) { return static_cast<Faux*>(e)->s; }

/// Une prise au corps + trois pièces ; ici la deuxième est partie et une nouvelle est venue.
bool vetements() {
    auto P = [](uint64_t a, uint32_t m, int n) { Partie p; p.adresse = a, p.marque = m, p.os = uint16_t(n); return p; };
    const std::vector<Partie> prise{P(1, 10, 5), P(2, 20, 2), P(3, 20, 2), P(4, 30, 3)};
    const Partie ici[]{P(1, 10, 5), P(3, 20, 2), P(9, 99, 4), P(4, 30, 3)};
    std::vector<int16_t> o, o2;
    correspondre(prise, ici, 4, o);
    const std::vector<int16_t> veut{0, 1, 2, 3, 4, 7, 8, -1, -1, -1, -1, 9, 10, 11};
    // Jeu relancé : plus d'adresses, la forme seule ; la première pièce de même forme est prise.
    std::vector<Partie> autre = prise;
    for (auto& p : autre) p.adresse = 0;
    correspondre(autre, ici, 4, o2);
    const std::vector<int16_t> veut2{0, 1, 2, 3, 4, 5, 6, -1, -1, -1, -1, 9, 10, 11};
    const bool ok = o == veut && o2 == veut2;
    printf("vêtements retrouvés pièce par pièce : %s\n", ok ? "oui" : "NON");
    return ok;
}
/// Une tôle de 3 groupes : le résultat doit être celui du jeu si l'on veut l'état actuel, zéro si l'on veut la voiture neuve,
/// et FF pour une pièce partie ; rien ne doit changer dans la tôle elle-même.
bool bosses() {
    constexpr int NP = 12, NO = 40;
    alignas(16) static uint8_t t[0x200]{}, m[0x80]{}, os_[NO * 0x80]{}, gr[3 * 22 + 8]{};
    alignas(16) static float act[NP * 4], neuf[NP * 3];
    for (int i = 0; i < NP; i++) for (int j = 0; j < 3; j++) neuf[i * 3 + j] = 0.1f * float(i) - 0.3f * float(j), act[i * 4 + j] = neuf[i * 3 + j] + 0.01f * float(i + j);
    const int n[]{5, 3, 4}, de[]{0, 5, 8}, o[]{0, 35, 7};
    for (int g = 0; g < 3; g++) { auto d = reinterpret_cast<uint16_t*>(gr + g * 22); d[2] = uint16_t(n[g]), d[3] = uint16_t(de[g]), d[6] = uint16_t(o[g]); }
    *reinterpret_cast<uint8_t**>(t + 0x78) = m, *reinterpret_cast<int*>(t + 0x108) = NO, *reinterpret_cast<uint8_t**>(t + 0x110) = os_;
    *reinterpret_cast<int*>(t + 0x138) = NP, *reinterpret_cast<float**>(t + 0x140) = act;
    *reinterpret_cast<uint8_t**>(m + 0x30) = gr, *reinterpret_cast<uint16_t*>(m + 0x38) = 3, *reinterpret_cast<float**>(m + 0x40) = neuf;
    std::vector<tole::Point> p(tole::MAX_POINTS);
    std::vector<uint8_t> partis(tole::MAX_OS);
    int no = 0;
    const int lus = tole::lire(t, p.data(), partis.data(), &no);
    tole::Etat e;
    e.points.assign(p.begin(), p.begin() + lus), e.partis.assign(partis.begin(), partis.begin() + no);
    e.partis[35] = 1;
    uint8_t avant[sizeof act];
    memcpy(avant, act, sizeof act);
    // La même chose que le jeu, à travers le crochet : la vraie fonction est remplacée par une qui salit la sortie.
    alignas(16) uint8_t sortie[NP * 16 + 16];
    tole::g_vraie = [](uint8_t*, uint8_t* s, int k, const uint32_t*) { memset(s, 0x55, size_t(k) * 16); };
    uint32_t masque[4]{1u << 7, 0, 0, 0};
    tole::Voulues v{{t, std::make_shared<const tole::Etat>(e)}};
    tole::publier(v);
    sortie[NP * 16] = 0x77;
    tole::passe(t, sortie, NP, masque);
    float pire = 0;
    bool ok = lus == NP && no == NO && sortie[NP * 16] == 0x77;
    auto f = reinterpret_cast<const float*>(sortie);
    for (int i = 0; i < NP; i++) {
        const bool parti = i >= 5 && i < 8;
        for (int j = 0; j < 3; j++) if (!parti) pire = std::max(pire, std::fabs(f[i * 4 + j] - (act[i * 4 + j] - neuf[i * 3 + j])));
        for (int j = 0; j < 16; j++) if (parti) ok = ok && sortie[i * 16 + j] == 0xFF;
        if (!parti) ok = ok && sortie[i * 16 + 15] == (i >= 8 ? 0x80 : 0) && !sortie[i * 16 + 12];
    }
    tole::Voulues w{{t, std::make_shared<const tole::Etat>()}};
    tole::publier(w);
    tole::passe(t, sortie, NP, nullptr);
    for (int i = 0; i < NP * 4; i++) ok = ok && f[i] == 0;
    tole::oublier();
    tole::passe(t, sortie, NP, nullptr);
    ok = ok && sortie[0] == 0x55 && !memcmp(avant, act, sizeof act) && pire < 0.0004f && !tole::g_fautes;
    printf("bosses : %d points, au pire %.2f mm, %s\n", lus, pire * 1000, ok ? "bon" : "RATÉ");
    return ok;
}

/// La pose déposée dans l'entrée du jeu : relue comme il la lit (place, rotation, échelle par os), ce doit être la nôtre, sauf
/// pour les cases que deux os partagent et les os que la prise n'a pas, qui gardent la leur.
/// Une copie du jeu, en faux : seize nombres d’un tampon à l’autre.
bool __fastcall fausseCopie(uint8_t* t) { memcpy(dansTache<void*>(t, 0x28), dansTache<void*>(t, 0x30), 64); return true; }
/// Les copies du jeu doivent partir avec la pose de la prise, sans que rien ne soit gardé ni rappelé d'une tâche à l'autre.
std::atomic<int> g_copiesFaites{0};
bool __fastcall copieComptee(uint8_t* t) { g_copiesFaites++; return fausseCopie(t); }
bool copies() {
    constexpr int M = 4, FILS = 8, TOURS = 100000;
    static Faux gens[FILS + 1]{{11, M}, {12, M}, {13, M}, {14, M}, {15, M}, {16, M}, {17, M}, {18, M}, {19, M}};
    static uint16_t table[M * 6], fausseTable[M * 6];
    static const int tache = 0;
    g_tachePasse = &tache;
    for (int i = 0; i < M * 6; i++) fausseTable[i] = uint16_t(64 + i * 4);  // mène droit dans les tâches
    for (int i = 0; i < M; i++) for (int j = 0; j < 3; j++) table[i * 6 + j] = uint16_t((i * 3 + j) * 4);
    uint8_t* s[FILS + 1];
    for (int i = 0; i <= FILS; i++) { Entite e{}; e.a = uint64_t(&gens[i]); s[i] = de(e); }
    g_vraieCopie = &copieComptee;
    g_vraie = [](void*, void*, void*) {};
    oublier();
    for (int i = 0; i < FILS; i++) {  // le dernier n'est pas dans la prise
        Voulue& v = derriere().ajouter(s[i]);
        v.os.assign(M, Os{}), v.n = M;
        for (Os& o : v.os) { for (float& f : o.p) f = float(100 + i); o.la = true; }
    }
    publier();
    struct Liste {  // les tâches d’un personnage, comme le jeu les range
        alignas(16) float tampon[64]{};  // les tâches juste après leur tampon, comme dans le jeu
        alignas(16) uint8_t t[0x78 * 6]{};
        alignas(16) float d1[64]{}, d2[64]{};
        void met(int i, size_t ou, const void* v) { memcpy(t + 0x78 * i + ou, &v, 8); }
        void batir(void* s) {
            memset(t, 0, sizeof t);
            for (int i = 0; i < 5; i++) met(i, 0x10, t + 0x78 * (i + 1)), t[0x78 * i + 0xA] = 1;
            // Entre la copie et `passe`, un sosie : même tampon, même squelette, mais ce n'est pas une table.
            met(0, 0x28, d1), met(0, 0x30, tampon), met(1, 0x28, d2), met(1, 0x30, tampon);
            met(2, 0, &g_tachePasse), met(2, 0x28, tampon), met(2, 0x30, s), met(2, 0x38, fausseTable);
            met(3, 0, g_tachePasse), met(3, 0x28, tampon), met(3, 0x30, s), met(3, 0x38, table);
        }
        void jouer(void* s) {
            for (float& f : tampon) f = 1;
            copier(t), copier(t + 0x78), passe(s, tampon, table);
        }
    };
    auto un = [&](int i, int tours) {
        auto l = std::make_unique<Liste>();
        const float veut = i < FILS ? float(100 + i) : 1.f;
        int rates = 0;
        for (int k = 0; k < tours; k++) {
            l->batir(s[i]), l->jouer(s[i]);
            rates += l->d1[0] != veut || l->d2[0] != veut || l->tampon[0] != veut || l->d2[15] != 1.f;
            memset(l->t, 0xCD, sizeof l->t);  // la mémoire des tâches ressert à autre chose : y retoucher planterait
            for (uint8_t c : l->t) if (c != 0xCD) { rates++; break; }
        }
        return rates;
    };
    const bool oui = !un(0, 3), autre = !un(FILS, 3);
    const int avant = g_copiesFaites;
    un(1, 10);
    const bool nombre = g_copiesFaites - avant == 20;  // deux par tour, celles du jeu : aucune de plus
    std::atomic<int> rates{0};
    std::vector<std::thread> fils;
    for (int f = 0; f < FILS; f++) fils.emplace_back([&, f] { rates += un(f, TOURS); });
    for (auto& f : fils) f.join();
    // Une tâche dont la suite ne mène nulle part, ou n'importe où : la copie part telle quelle.
    auto l = std::make_unique<Liste>();
    l->batir(s[0]), l->met(0, 0x10, reinterpret_cast<void*>(~0ull)), l->tampon[0] = 5, copier(l->t);
    const bool perdue = l->d1[0] == 5;
    // Et si la vraie tâche menait à une mauvaise table : rien d'écrit, la copie part telle quelle.
    l->batir(s[0]), l->met(3, 0x38, fausseTable), l->tampon[0] = 6;
    const std::vector<uint8_t> tachesAvant(l->t, l->t + sizeof l->t);
    copier(l->t);
    const bool borne = l->d1[0] == 6 && !memcmp(l->t, tachesAvant.data(), sizeof l->t) && g_refusees.exchange(0) == 1;
    const bool fautes = !g_fautes.exchange(0), tard = !g_tard;
    oublier();
    const bool ok = oui && autre && nombre && !rates && perdue && borne && fautes && tard;
    printf("pose donnée avant les copies du jeu : %s (%d%d%d%d%d%d%d%d)\n", ok ? "bon" : "RATÉ", oui, autre, nombre, !rates, perdue, borne, fautes, tard);
    return ok;
}
/// Ce que les cheveux reçoivent, quand le jeu range ses tâches autrement ou retouche la pose entre deux copies.
bool tissus() {
    constexpr int M = 4;
    static Faux a{21, M}, b{22, M};
    static uint16_t table[M * 6];
    static const int bis = 0;
    g_tacheBis = &bis;
    for (int i = 0; i < M; i++) for (int j = 0; j < 3; j++) table[i * 6 + j] = uint16_t((i * 3 + j) * 4);
    Entite ea{}, eb{};
    ea.a = uint64_t(&a), eb.a = uint64_t(&b);
    uint8_t *sa = de(ea), *sb = de(eb);
    struct Bloc {  // tampon, tâches, et bien plus loin ce que lisent les cheveux
        alignas(16) float tampon[64]{};
        alignas(16) uint8_t t[0x78 * 64]{};
        uint8_t vide[0x180000]{};
        alignas(16) float cheveux[64]{}, autre[64]{};
        void met(int i, size_t ou, const void* v) { memcpy(t + 0x78 * i + ou, &v, 8); }
        void suite(int i, int vers) { met(i, 0x10 + size_t(t[0x78 * i + 0xA]++) * 8, t + 0x78 * vers); }
        void copie(int i, void* ou) { met(i, 0x28, ou), met(i, 0x30, tampon); }
        void fin(int i, const void* f, void* s) { met(i, 0, f), met(i, 0x28, tampon), met(i, 0x30, s), met(i, 0x38, table); }
        void neuf() { memset(t, 0, sizeof t); for (float& f : tampon) f = 1; }
    };
    auto l = std::make_unique<Bloc>();
    auto banque = [&](bool avecA) {
        derriere().vider();
        for (uint8_t* s : {sa, sb}) {
            if (s == sa && !avecA) continue;
            Voulue& v = derriere().ajouter(s);
            v.os.assign(M, Os{}), v.n = M;
            for (Os& o : v.os) o.p[0] = s == sa ? 7.f : 9.f, o.q[3] = 1, o.la = true;
        }
        publier(), g_image++;
    };
    oublier(), g_refusees = 0, g_tard = 0;
    bool retouche = true, loin, second, autre, tard, seule, lachee, export_;
    banque(true), l->neuf(), l->copie(0, l->cheveux), l->copie(1, l->autre), l->suite(0, 1), l->suite(1, 2), l->fin(2, g_tachePasse, sa);
    copier(l->t), l->tampon[0] = 3, copier(l->t + 0x78), passe(sa, l->tampon, table);
    retouche = l->cheveux[0] == 7 && l->autre[0] == 7 && l->tampon[0] == 7;
    const Tissu* x = tissuDe(sa);
    retouche = retouche && x && x->images[0] == 1 && x->reprises[0] == 1 && !x->ratees[0];
    banque(true), l->neuf(), l->copie(0, l->cheveux);
    for (int i = 0; i < 20; i++) l->suite(i, i + 1);
    l->fin(20, g_tachePasse, sa), copier(l->t), passe(sa, l->tampon, table), loin = l->cheveux[0] == 7;
    banque(true), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 40), l->suite(0, 3), l->fin(3, g_tachePasse, sa), copier(l->t), passe(sa, l->tampon, table), second = l->cheveux[0] == 7;
    banque(true), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, &bis, sa), copier(l->t), autre = l->cheveux[0] == 7 && g_bis == 1;
    second = second && x->images[0] == 4 && !x->ratees[0] && !x->alternes[0];
    banque(true), l->neuf(), l->copie(0, l->cheveux), copier(l->t), passe(sa, l->tampon, table);  // rien ne dit pour qui
    tard = l->cheveux[0] == 1 && g_inconnues == 1 && x->ratees[0] == 1 && x->alternes[0] == 1;
    banque(true), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, g_tachePasse, sa), copier(l->t), passe(sa, l->tampon, table);
    l->copie(2, l->autre), copier(l->t + 0x78 * 2);  // une copie après `passe` : normale
    l->tampon[0] = 1, g_image++, passe(sa, l->tampon, table);  // et personne ne copie cette image-là
    seule = x->alternes[0] == 2 && x->ratees[0] == 1 && g_inconnues == 1 && x->images[0] == 6;
    banque(false), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, g_tachePasse, sa), copier(l->t), lachee = !g_lachees && x->ratees[0] == 1;
    banque(true), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, g_tachePasse, sa), copier(l->t), lachee = lachee && g_lachees == 1 && x->ratees[0] == 2;
    for (int i = 0; i < 50; i++) banque(false), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, g_tachePasse, sa), copier(l->t);
    lachee = lachee && g_lachees == 1 && x->ratees[0] == 2;  // parti hors de vue : rien à signaler
    g_export = true;
    banque(true), l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, g_tachePasse, sb), copier(l->t), g_export = false;
    const void* pire = nullptr;
    const std::wstring d = bilanTissus(pire);
    export_ = tissuDe(sb) && tissuDe(sb)->images[1] == 1 && pire == sa && d.find(L"lecture 7 poses, 2 parties sans celle du clip, 4 alternances, 1 retouchées") != std::wstring::npos && d.find(L"export 1 poses, 0 parties") != std::wstring::npos;
    Tissu z;
    std::barrier ensemble(2, []() noexcept { g_image++; });
    auto fil = [&](bool bonne) { for (int i = 0; i < 100000; i++) ensemble.arrive_and_wait(), noterCopie(z, bonne); };
    std::thread f([&] { fil(true); });
    fil(false), f.join();
    export_ = export_ && z.images[0] == 100000 && z.ratees[0] == 100000 && !z.alternes[0];
    oublier();
    for (int i = 0; i < 9; i++)  // copié une image sur six, lâché une fois sur deux
        banque(!(i & 1)), g_image += 5, l->neuf(), l->copie(0, l->cheveux), l->suite(0, 1), l->fin(1, g_tachePasse, sa), copier(l->t);
    export_ = export_ && g_lachees == 4 && tissuDe(sa)->alternes[0] == 8;
    Tissu m;
    auto lacher = [&] { m.lachee = g_image.load(), m.lachees++; };
    noterCopie(m, true), g_image++, lacher(), g_image++, noterCopie(m, false), g_image++, noterCopie(m, true);
    export_ = export_ && m.alternes[0] == 2 && m.ratees[0] == 2;  // lâché, raté, repris : il n'a changé que deux fois
    g_image++, lacher(), g_image += 20, noterCopie(m, true);
    export_ = export_ && m.alternes[0] == 2 && m.ratees[0] == 2;  // caché un moment
    oublier();
    const bool vide = !tissuDe(sa) && !g_inconnues && !g_fautes;
    g_tacheBis = nullptr, g_tard = 0;
    const bool ok = retouche && loin && second && autre && tard && seule && lachee && export_ && vide;
    printf("ce que reçoivent les cheveux : %s (%d%d%d%d%d%d%d%d%d)\n", ok ? "bon" : "RATÉ", retouche, loin, second, autre, tard, seule, lachee, export_, vide);
    return ok;
}
bool entree() {
    constexpr int M = 40;
    alignas(16) static float t[(M * 3 + 1) * 4], avant[(M * 3 + 1) * 4];
    static uint16_t table[M * 6]{};
    std::vector<Os> o(M);
    for (float& f : t) f = float(rand() % 1000) / 1000;
    memcpy(avant, t, sizeof t);
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < 3; j++) table[i * 6 + j] = uint16_t((i * 3 + j + 1) * 4 | (i % 5 == j ? 0x8000 : 0));
        for (int j = 0; j < 4; j++) o[size_t(i)].q[j] = float(i) + 0.1f * float(j);
        for (int j = 0; j < 3; j++) o[size_t(i)].p[j] = float(-i) - 0.1f * float(j);
        o[size_t(i)].la = i != 9;
    }
    table[4 * 6 + 1] = table[3 * 6 + 1];
    deposer(t, table, o.data(), M);
    bool ok = !memcmp(t, avant, 16);
    for (int i = 0; i < M; i++) {
        const float *p = t + (table[i * 6] & 0x7FFF), *q = t + (table[i * 6 + 1] & 0x7FFF), *e = t + (table[i * 6 + 2] & 0x7FFF);
        const bool garde = i == 9, partage = i == 3 || i == 4;
        ok = ok && !memcmp(p, garde ? avant + (p - t) : o[size_t(i)].p, 12) && p[3] == avant[p - t + 3];
        ok = ok && !memcmp(q, garde || partage ? avant + (q - t) : o[size_t(i)].q, 16) && !memcmp(e, avant + (e - t), 16);
    }
    printf("pose donnée au jeu avant son calcul : %s\n", ok ? "bon" : "RATÉ");
    return ok;
}

/// La montre : un os de la racine recopié du poignet, une image trop tôt.
bool montre() {
    auto faux = std::make_unique<Faux>(7, 200), autre = std::make_unique<Faux>(8, 200);
    for (Faux* f : {faux.get(), autre.get()}) {
        f->pa[69] = 0, *reinterpret_cast<uint16_t*>(f->p1 + 0x6C) = 5;
        const int16_t p[5]{50, 40, 69, 69, 71};
        memcpy(f->pb, p, sizeof p);
    }
    Entite e{}, e2{};
    e.a = uint64_t(faux.get()), e2.a = uint64_t(autre.get());
    std::vector<Os> x(MAX_OS), y(MAX_OS);
    int pr = 0;
    auto ecartMontre = [&](const std::vector<Os>& o, int n) {
        remettre(autre->s, o.data(), n), lire(e2, y.data(), MAX_OS, &pr, true);
        float c = 0, d = 0;
        for (int j = 0; j < 4; j++) c += y[69].q[j] * y[70].q[j];
        for (int j = 0; j < 3; j++) d = std::max(d, std::fabs(y[69].p[j] - y[70].p[j]));
        return d + 2 * std::acos(std::min(1.f, std::fabs(c)));
    };
    remettre(faux->s, nullptr, 0);
    const int n = lire(e, x.data(), MAX_OS, &pr);
    const std::vector<Os> pris(x.begin(), x.begin() + n);
    std::vector<Os> o = pris;
    const float avant = ecartMontre(o, n);
    const int faits = recollerMontre(faux->s, o.data(), n);
    const float apres = ecartMontre(o, n);
    bool seul = true;
    for (int i = 0; i < n; i++) seul &= i == 69 || !memcmp(o[size_t(i)].q, pris[size_t(i)].q, 28);
    std::vector<Os> loin = pris;  // de loin, le premier os de la pièce manque
    loin[70].la = false;
    const int deLoin = recollerMontre(faux->s, loin.data(), n);
    const bool memes = std::fabs(loin[69].p[0] - o[69].p[0]) < 1e-5f && std::fabs(loin[69].q[3] - o[69].q[3]) < 1e-5f;
    std::vector<Os> bras = pris;  // un os du bras manque : rien n'est touché
    bras[33].la = false;
    const bool laisse = recollerMontre(faux->s, bras.data(), n) == 0 && !memcmp(bras[69].q, pris[69].q, 28);
    faux->pb[2] = faux->pb[3] = 1;  // une tête, dont des os pendent au bassin
    std::vector<Os> tete = pris;
    const bool bassin = recollerMontre(faux->s, tete.data(), n) == 0;
    printf("montre : %.3f avant, %.5f après, %d posée, seule touchée %d, de loin %d %d, bras absent %d, bassin %d\n", avant, apres, faits, seul, deLoin, memes, laisse, bassin);
    return avant > 0.05f && apres < 0.002f && faits == 1 && seul && deLoin == 1 && memes && laisse && bassin;
}

int main() {
    g_ref = ref, g_squel = sq, g_etat = 1;
    Faux a(1, 89), b(2, 89);
    Entite ea{}, eb{};
    ea.a = uint64_t(&a), eb.a = uint64_t(&b);
    std::vector<Os> x(MAX_OS), y(MAX_OS);
    int pr = 0, n = lire(ea, x.data(), MAX_OS, &pr);
    std::vector<Os> v(x.begin(), x.begin() + n);
    lire(ea, x.data(), MAX_OS, &pr, true);  // pour comparer : dans le repère de l'entité
    float pireP = 0, pireQ = 0;
    auto comparer = [&](int de, int jusqua) {
        for (int i = de; i < jusqua; i++) {
            if (!x[size_t(i)].la || !y[size_t(i)].la) continue;
            float c = 0;
            for (int j = 0; j < 4; j++) c += x[size_t(i)].q[j] * y[size_t(i)].q[j];
            pireQ = std::max(pireQ, 2 * std::acos(std::min(1.f, std::fabs(c))) * 57.3f);
            for (int j = 0; j < 3; j++) pireP = std::max(pireP, std::fabs(x[size_t(i)].p[j] - y[size_t(i)].p[j]));
        }
    };
    for (Os& o : v) if (o.la) o = ouvrirOs(serrer(o));
    remettre(b.s, v.data(), n);
    lire(eb, y.data(), MAX_OS, &pr, true);
    comparer(0, n);
    printf("%d os (%d du corps) ; tout remis : %.2f mm, %.3f degré\n", n, pr, pireP * 1000, pireQ);
    bool ok = n == A + B && pr == A && pireP < 0.006f && pireQ < 0.3f;
    // Les poses locales rebâties doivent redonner la même pose dans le repère de l'entité.
    Vue w; ouvrir(b.s, w);
    float pireL = 0;
    for (int i = 0; i < w.os; i++) {
        int k = w.place[i], p = w.parent(i);
        if (k < 0) continue;
        const Pose48 P = p < 0 ? Pose48{{0, 0, 0, 1}, {0, 0, 0}, {1, 1, 1}} : w.objet[w.place[p]];
        float t[3]; tourner(P.q, w.locale[k].p, t);
        for (int j = 0; j < 3; j++) pireL = std::max(pireL, std::fabs(P.p[j] + t[j] - w.objet[k].p[j]));
    }
    printf("poses locales : %.3f mm\n", pireL * 1000);
    ok = ok && pireL < 0.0005f;
    // Le corps seulement : les pièces ajoutées doivent suivre leur parent, donc garder leur pose locale.
    Faux c(3, 89); Entite ec{}; ec.a = uint64_t(&c);
    Vue u; ouvrir(c.s, u);
    std::vector<Pose48> avant(u.locale + u.place[A], u.locale + u.place[A] + 5);
    v.resize(A);
    remettre(c.s, v.data(), A);
    bool suivi = !memcmp(avant.data(), u.locale + u.place[A], 5 * 48);
    float q[4], t[3]; const Pose48 &P = u.objet[u.place[u.parent(A)]], &L = u.locale[u.place[A]];
    multiplier(P.q, L.q, q), tourner(P.q, L.p, t);
    float ecart = 0;
    for (int j = 0; j < 3; j++) ecart = std::max(ecart, std::fabs(P.p[j] + t[j] - u.objet[u.place[A]].p[j]));
    printf("pièces ajoutées : %s, %.3f mm ; fautes %d\n", suivi ? "suivent" : "NE SUIVENT PAS", ecart * 1000, int(g_fautes));
    ok = ok && suivi && ecart < 0.0005f && !g_fautes;
    ok = copies() && tissus() && entree() && vetements() && bosses() && montre() && ok;
    puts(ok ? "BON" : "RATÉ");
    return !ok;
}
