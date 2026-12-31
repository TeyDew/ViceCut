// Essai des morceaux de véhicules pas prêts (part_counts.h), sans le jeu.
#include "../core/part_counts.h"
#include "../core/empty_parts.h"
#include "../core/part_pool.h"
#include <algorithm>
#include <cstdio>
#include <thread>
#include <vector>
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
static uint16_t recu[3];
static void __fastcall vraie(void* a, void* b, void* c, void* d, uint8_t e, comptes::Liste* l, uint8_t f) {
    verifier(a == (void*)1 && b == (void*)2 && c == (void*)3 && d == (void*)4 && e == 5 && f == 6, "les arguments arrivent tous");
    for (uint32_t i = 0; l && i < l->n; i++) recu[i] = l->m[i].n;
}
int main() {
    comptes::Morceau m[3]{};
    m[0].n = 1, m[1].n = 38768, m[2].n = 1200;  // celui d'un plantage déjà vu
    comptes::Liste l{3, 3, m};
    comptes::g_vraie = &vraie;
    comptes::passe((void*)1, (void*)2, (void*)3, (void*)4, 5, &l, 6);
    verifier(recu[0] == 1 && recu[1] == 0 && recu[2] == 1200, "le nombre impossible devient zero, les autres restent");
    verifier(comptes::g_total == 1 && comptes::g_plus == 1200 && !comptes::g_dedans, "il est compte");
    comptes::passe((void*)1, (void*)2, (void*)3, (void*)4, 5, nullptr, 6);
    l.m = reinterpret_cast<comptes::Morceau*>(0x10);
    l.n = 0;
    comptes::passe((void*)1, (void*)2, (void*)3, (void*)4, 5, &l, 6);
    l.n = 3;
    comptes::nettoyer(&l);
    verifier(true, "liste absente ou perdue : rien ne tombe");
    {
        // Une pièce montée dont le jeu a déchargé le modèle : sa fiche est là, son contenu non.
        static int au_jeu, suites;
        const long deja = comptes::g_sansFormeTotal;
        static uint8_t forme[8], contenu[0x28]{}, creux[0x28]{}, fiche[0x40]{}, sansContenu[0x40]{}, sansDessin[0x40]{};
        auto poser = [](uint8_t* o, size_t d, const void* v) { memcpy(o + d, &v, 8); };
        poser(contenu, 0x20, forme), poser(fiche, 0x10, contenu), poser(sansDessin, 0x10, creux);
        comptes::g_vraie = [](void*, void*, void*, void*, uint8_t, comptes::Liste*, uint8_t) { au_jeu++; };
        comptes::g_vraieSuite = [](void*, const uint8_t*, uint64_t, uint32_t) { suites++; };
        auto essai = [&](void* objet, comptes::Liste* x) { const int avant = au_jeu; comptes::passe(objet, nullptr, nullptr, nullptr, 0, x, 0); return au_jeu > avant; };
        comptes::Morceau p[3]{};
        comptes::Liste x{3, 3, p};
        const uint64_t modele = 0x1122334455667788;
        for (auto& k : p) k.n = 1;
        poser(p[1].a, comptes::FICHE, fiche);
        verifier(essai(nullptr, &x), "sans fiche, ou avec une fiche pleine : au jeu");
        poser(p[2].a, comptes::FICHE, sansContenu), memcpy(p[2].a + comptes::MODELE, &modele, 8);
        verifier(!essai(nullptr, &x) && comptes::g_modele == modele, "une fiche vide : pas au jeu, et son modele est note");
        poser(p[2].a, comptes::FICHE, sansDessin);
        verifier(!essai(nullptr, &x), "un contenu sans forme : pas au jeu");
        poser(p[2].a, comptes::FICHE, reinterpret_cast<void*>(0x50000510));
        verifier(!essai(nullptr, &x) && !comptes::g_modele, "une fiche illisible : pas au jeu, et rien ne tombe");
        for (auto& k : p) k.n = 0;
        poser(p[2].a, comptes::FICHE, sansContenu);
        verifier(essai(nullptr, &x), "aucune piece a dessiner : le jeu vide sa liste lui-meme");
        p[0].n = 1;
        uint8_t objet[0x40]{};
        const void* siens[2]{p, p + 2};
        const uint32_t deux = 2;
        memcpy(objet + comptes::SIENS, &deux, 4), poser(objet, comptes::LES_SIENS, siens);
        verifier(!essai(objet, nullptr), "sans liste nouvelle, ceux que l'objet a deja sont regardes");
        siens[1] = p + 1;
        verifier(essai(objet, nullptr) && essai(nullptr, nullptr), "les siens tous bons, ou rien du tout : au jeu");
        siens[1] = p + 2, x.n = 2;
        verifier(essai(objet, &x), "une liste nouvelle remplace les siens : les vieux ne comptent plus");
        comptes::suite(nullptr, fiche, modele, 0), comptes::suite(nullptr, sansContenu, modele, 0), comptes::suite(nullptr, sansDessin, modele, 0);
        verifier(suites == 2, "la seconde liste : seule la fiche sans contenu est retenue");
        verifier(comptes::g_sansFormeTotal == deja + 5 && !comptes::g_dedans, "tout est compte");
        static comptes::Morceau grand[64]{};
        for (auto& k : grand) k.n = 1, poser(k.a, comptes::FICHE, fiche);
        comptes::Liste g{64, 64, grand};
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
        for (int i = 0; i < 100000; i++) comptes::passe(nullptr, nullptr, nullptr, nullptr, 0, &g, 0);
        QueryPerformanceCounter(&b);
        const double ns = double(b.QuadPart - a.QuadPart) * 1e9 / double(f.QuadPart) / 100000;
        printf("   64 morceaux : %.0f ns par passage\n", ns);
        verifier(ns < 5000, "la garde coute peu");
    }
    static long appels;
    vides::g_vraie = [](void*, uint8_t*, void*, uint8_t) { appels++; };
    uint64_t partie[8]{};
    static uint64_t bonne[8]{};  // la troisième : celle du plantage, une pièce déjà rendue à la réserve
    for (const uint64_t forme : {0ull, uint64_t(reinterpret_cast<uintptr_t>(bonne)), 0x50000510ull, ~0ull, 0x800000000000ull, 0x27d4cf493ull}) partie[3] = forme, vides::passe(nullptr, reinterpret_cast<uint8_t*>(partie), nullptr, 0);
    printf("   parties : %ld au jeu, %ld refusées\n", appels, long(vides::g_vides));
    verifier(appels == 2 && vides::g_vides == 4 && !vides::g_dedans, "une partie sans forme lisible ne va pas au jeu, les autres si");
    // La réserve de 150 places : prises et rendues comme le fait le jeu, à plusieurs fils, pendant l'échange.
    using reserves::Reserve;
    static uint8_t places[150 * reserves::PAS];
    static uint32_t suite[150];
    static Reserve vieille{places, reserves::PAS, 150, 0, 0, nullptr, 0, suite, reserves::MASQUE, 0};
    for (uint32_t i = 0; i < 150; i++) suite[i] = i < 149 ? i + 1 : reserves::AUCUNE;
    static Reserve* volatile ou = &vieille;
    auto prendre = [](Reserve* r) -> uint8_t* {
        for (;;) {
            const uint64_t l = r->libre;
            const uint32_t i = uint32_t(l);
            if (i == reserves::AUCUNE) return nullptr;
            const uint64_t s = (l & 0xFFFFFFFF00000000ull) | (r->suite[i] & reserves::MASQUE);
            if (InterlockedCompareExchange64((volatile LONG64*)&r->libre, LONG64(s), LONG64(l)) != LONG64(l)) continue;
            InterlockedIncrement((volatile LONG*)&r->prises), r->suite[i] |= r->masque;
            return r->places + size_t(i) * r->pas;
        }
    };
    auto rendre = [](Reserve* r, uint8_t* p) {
        const uint32_t i = uint32_t((p - r->places) / r->pas), g = (r->suite[i] & 0xFFFE0000u) + 0x20000u;
        InterlockedDecrement((volatile LONG*)&r->prises);
        for (;;) {
            const uint64_t l = r->libre;
            r->suite[i] = g | (uint32_t(l) & reserves::MASQUE);
            if (InterlockedCompareExchange64((volatile LONG64*)&r->libre, LONG64(((l & 0xFFFFFFFF00000000ull) | i) + 0x100000000ull), LONG64(l)) == LONG64(l)) return;
        }
    };
    uint8_t* un = prendre(ou);
    verifier(!reserves::echanger(&ou) && ou == &vieille, "une place prise : l'ancienne reserve reste");
    rendre(ou, un);
    verifier(reserves::echanger(&ou) && ou != &vieille && ou->combien == reserves::PLACES, "plus aucune place prise : la grande la remplace");
    verifier(reserves::echanger(&ou), "une deuxieme fois : rien a faire");
    static std::vector<uint8_t*> tout(reserves::PLACES);
    bool bon = true;
    for (auto& p : tout) bon &= (p = prendre(ou)) != nullptr, p && (memset(p, 0xAB, reserves::PAS), 0);
    auto tri = tout;
    std::sort(tri.begin(), tri.end());
    verifier(bon && std::adjacent_find(tri.begin(), tri.end()) == tri.end() && !prendre(ou), "8192 places, toutes differentes, puis plus aucune");
    for (auto p : tout) rendre(ou, p);
    verifier(!ou->prises, "toutes rendues");
    std::vector<std::thread> fils;
    for (int k = 0; k < 6; k++) fils.emplace_back([&] { for (int i = 0; i < 100000; i++) { uint8_t *a = prendre(ou), *b = prendre(ou); rendre(ou, a), rendre(ou, b); } });
    for (auto& f : fils) f.join();
    int n = 0;
    while (prendre(ou)) n++;
    verifier(n == int(reserves::PLACES), "six fils a la fois : rien de perdu");
    static bool vu;
    reserves::g_ou = &ou, reserves::g_vraie = [](void*) { vu = true; };
    reserves::fermeture(nullptr);
    verifier(vu && !ou, "a la fermeture du jeu, il ne trouve pas notre reserve");
    ou = &vieille;
    reserves::fermeture(nullptr);
    verifier(ou == &vieille, "il retrouve la sienne");
    printf(fautes ? "ECHEC\n" : "BON\n");
    return fautes;
}
