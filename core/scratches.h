// Les rayures, éraflures et impacts d'une carrosserie, et sa saleté.
//
// Le jeu colle ces marques une à une : chaque choc dépose des demandes dans une file, qu'une fonction du jeu vide à chaque image. On
// l'écoute en permanence, pour savoir aussi quelles rayures une voiture porte déjà quand une prise commence. Une demande dit quel dessin,
// sur quel véhicule et où, par rapport à lui : la relecture en refait une pour la voiture qui joue la prise, et la met dans la même file.
//
// Une demande fait 0x1B0 octets : +0x00 la famille et +0x08 le dessin (des adresses, gardées par leur numéro), +0x10 le genre de marque,
// +0x18 l'identifiant que le jeu lui donne (à demander, puis à retenir), +0x1C le numéro interne du véhicule, +0x50 à +0x8F sa place et ses axes
// dans le monde, +0x90 à +0xCF les mêmes par rapport au véhicule, +0xD0 à +0x10F par rapport à l'os, +0x110 sa taille, +0x134 une image
// prise dans une réserve à compteur, +0x1AD ses drapeaux (2 : à faire).
//
// Les impacts dans le sol, les murs et les objets passent par la même file : sans propriétaire pour le décor (seule compte alors leur place dans le monde,
// et +0x80 y sort de la surface), avec le numéro de l'objet sinon. Ils ne sont gardés que pendant une prise, et reposés eux aussi (depuis la 1.33).
#pragma once
#include "tires.h"
#include "hooks.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace rayures {
constexpr size_t TAILLE = 0x1B0;
constexpr int FILE_JEU = 1024, PAR_VEHICULE = 400, EN_TOUT = 6000;

struct Marque { uint8_t o[TAILLE]; };
struct Evenement { uint64_t rang; uint32_t qui; bool efface; Marque m; };
struct Demande { uint32_t qui; Marque m; };

using Vider = void(__fastcall*)(void*, void*, void*, void*);
using Oter = void(__fastcall*)(void*, void*, void*, void*);
using Donner = uint32_t(__fastcall*)();
using Retenir = void(__fastcall*)(uint32_t);
using Composant = uint8_t*(__fastcall*)(uint32_t);
inline Vider g_vraie;
inline Oter g_oter;
inline Donner g_donner;
inline const uint8_t* g_generations;                      // par identifiant : le numéro qu'il a tant qu'il sert
inline Retenir g_retenir;
inline Composant g_composant;
inline uint8_t *g_cible, *g_cibleOter, *g_file, *g_genres;
inline uint8_t *g_familles, *g_dessins;                   // les deux tables par numéro : leur taille, puis où elles sont
inline volatile int32_t *g_queue, *g_nombre;
inline int g_crochet = 0, g_crochetOter = 0, g_etat = -1;  // -1 pas encore cherchées, 0 introuvables, 1 prêtes
inline relais::Reprise g_reprise, g_repriseOter;
inline std::atomic<int> g_dedans{0};
inline std::atomic<bool> g_ecoute{false};                 // une prise est en cours
inline std::atomic<long> g_vues{0}, g_posees{0}, g_tues{0}, g_perdues{0}, g_fautes{0};
inline std::atomic<int> g_attente{0};

inline std::mutex g_verrou;
inline uint64_t g_rang = 0;
inline std::unordered_map<uint32_t, std::vector<Evenement>> g_connues;  // ce que chaque véhicule porte
inline int g_total = 0;
inline std::vector<Evenement> g_neuves;                                // depuis la dernière récolte
inline std::vector<Demande> g_aposer;                                  // dans l'ordre
inline std::unordered_map<uint32_t, std::vector<uint32_t>> g_ids;       // les identifiants de ce qu'on a posé sur chaque copie
inline std::vector<uint32_t> g_muets;                                  // les copies de la relecture : le jeu n'y ajoute rien de lui-même

template <class T>
inline T lireA(const void* p) { T v; memcpy(&v, p, sizeof v); return v; }
/// L'étoile blanche d'un impact dans une vitre (+0x40 : la seule matière qui la reçoit, du verre). C'est le coup qui la fait : rejoué, il la refait, avec un
/// dessin et une taille tirés au hasard. Reposer celle de la prise ne montre rien, même après le coup.
inline bool etoile(const uint8_t* m) { return m[0x10] == 0x19 && lireA<uint32_t>(m + 0x40) != 0xFFFFFFFF; }

// ---------------------------------------------------------------- dans la mémoire du jeu
inline uint8_t* parNumero(const uint8_t* table, uint32_t n) {
    const uint32_t taille = lireA<uint32_t>(table);
    const uint8_t* t = lireA<const uint8_t*>(table + 8);
    if (!n || !taille || !t) return nullptr;
    for (uint32_t i = n & (taille - 1), k = 0; k < taille; k++, i = (i + 1) & (taille - 1)) {
        const uint32_t c = lireA<uint32_t>(t + size_t(i) * 16);
        if (c == n) return lireA<uint8_t*>(t + size_t(i) * 16 + 8);
        if (!c) break;
    }
    return nullptr;
}
inline uint8_t* entiteDe(uint32_t qui) {
    const uint8_t* t = pneus::g_tables[qui >> 17 & 31];
    if (!t) return nullptr;
    uint8_t* e = lireA<uint8_t*>(t) + size_t(lireA<uint32_t>(t + 8)) * (qui & 0x1FFFF);
    return pneus::numero(e) == qui ? e : nullptr;
}
constexpr uint32_t DECOR = 0x1FFFF;                       // pas de propriétaire
inline bool estDecor(uint32_t qui) { return (qui & 0x1FFFF) == 0x1FFFF; }
inline bool estObjet(uint32_t qui) { return (qui >> 17 & 31) == 4 && (qui & 0x1FFFF) != 0x1FFFF; }
inline std::atomic<int> g_sansDecor{0};                   // encore tant d'images sans nouvelle marque du jeu sur le décor : la balle rejouée en ferait une seconde
inline bool estVehicule(uint32_t qui) { return (qui >> 17 & 31) == 2 && (qui & 0x1FFFF) != 0x1FFFF; }
/// Une demande du jeu, sans rien de ce qui ne vaut que pour cette partie : les adresses deviennent des numéros.
inline bool traduire(const uint8_t* s, Marque& m) {
    const uint8_t *famille = lireA<const uint8_t*>(s), *dessin = lireA<const uint8_t*>(s + 8), *genre = lireA<const uint8_t*>(s + 0x10);
    if (!dessin || genre < g_genres || genre >= g_genres + 256 * 32 || (genre - g_genres) % 32) return false;
    memcpy(m.o, s, TAILLE);
    const uint64_t f = famille ? lireA<uint32_t>(famille) : 0, d = lireA<uint32_t>(dessin), g = uint64_t(genre - g_genres) / 32;
    memcpy(m.o, &f, 8), memcpy(m.o + 8, &d, 8), memcpy(m.o + 0x10, &g, 8);
    memset(m.o + 0x18, 0, 0x20);                        // identifiant, véhicule, un objet accroché, deux drapeaux
    memset(m.o + 0x134, 0xFF, 2), memset(m.o + 0x136, 0, 2);
    return true;
}
inline bool refaire(const Marque& m, uint8_t* o, uint32_t qui) {
    const uint8_t* e = estDecor(qui) ? nullptr : entiteDe(qui);
    if (!e && !estDecor(qui)) return false;
    uint8_t *famille = parNumero(g_familles, lireA<uint32_t>(m.o)), *dessin = parNumero(g_dessins, lireA<uint32_t>(m.o + 8));
    const uint8_t* genre = g_genres + size_t(m.o[0x10]) * 32;
    if (!dessin) return false;
    memcpy(o, m.o, TAILLE);
    memcpy(o, &famille, 8), memcpy(o + 8, &dessin, 8), memcpy(o + 0x10, &genre, 8), memcpy(o + 0x1C, &qui, 4);
    if (!e) return true;
    float a[16];
    memcpy(a, e + 0x40, 64);
    const float carre[3]{32.f * float(lireA<int16_t>(e + 0x7C)), 32.f * float(lireA<int16_t>(e + 0x7E)), 0};
    for (int k = 0; k < 4; k++) {  // la place, puis les trois axes
        const float* l = reinterpret_cast<const float*>(m.o + 0x90) + k * 4;
        float* w = reinterpret_cast<float*>(o + 0x50) + k * 4;
        for (int j = 0; j < 3; j++) w[j] = l[0] * a[j] + l[1] * a[4 + j] + l[2] * a[8 + j] + (k ? 0 : a[12 + j] + carre[j]);
    }
    return true;
}
// Les suivantes ne touchent à rien qui se défasse : une faute s'y arrête.
inline Evenement g_lues[FILE_JEU];                        // seulement dans `passe`, que le jeu appelle une fois par image
inline uint32_t g_muetsCopie[256];
inline int lireNeuves(int avant, int muets) {
    int n = 0;
    __try {
        for (int i = avant, fin = *g_queue, k = 0; i != fin && k < FILE_JEU; k++) {
            i = (i + 1) % FILE_JEU;
            uint8_t* s = g_file + size_t(i) * TAILLE;
            const uint32_t qui = lireA<uint32_t>(s + 0x1C);
            if (!(s[0x1AD] & 2)) continue;
            if (estDecor(qui) || estObjet(qui)) {
                if (g_sansDecor > 0) { s[0x1AD] &= ~2, g_tues++; continue; }
                if (!g_ecoute) continue;
            } else if (!estVehicule(qui)) continue;
            if (std::binary_search(g_muetsCopie, g_muetsCopie + muets, qui)) {
                if (lireA<uint8_t*>(s + 0x10) != g_genres + 0x19 * 32 || lireA<uint32_t>(s + 0x40) == 0xFFFFFFFF) s[0x1AD] &= ~2, g_tues++;
                continue;
            }
            Evenement& v = g_lues[n];
            v.qui = qui, v.efface = false;
            n += traduire(s, v.m);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_etat = 0; }
    return n;
}
inline bool vit(uint32_t id) { return id && ((id - 0x10000) >> 16) < 2500 && lireA<uint16_t>(g_generations + 2 * ((id - 0x10000) >> 16)) == uint16_t(id); }
/// Vrai : passée, ou à oublier. Faux : à réessayer à la prochaine image.
inline bool deposer(const Demande& d) {
    __try {
        if (*g_nombre >= 640) return false;
        const int i = (*g_queue + 1) % FILE_JEU;
        uint8_t* s = g_file + size_t(i) * TAILLE;
        if (lireA<uint16_t>(s + 0x134) != 0xFFFF) return false;
        alignas(32) uint8_t o[TAILLE];
        if (!refaire(d.m, o, d.qui)) return g_perdues++, true;
        const uint32_t id = g_donner();
        if (!id) return g_perdues++, true;                 // le jeu n'en a plus (2 500 en tout)
        memcpy(o + 0x18, &id, 4);
        memcpy(s, o, TAILLE);
        g_retenir(id);
        *g_queue = i, *g_nombre = *g_nombre + 1, g_posees++, g_ids[d.qui].push_back(id);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, g_etat = 0, true; }
}
inline uint32_t aOter(const uint8_t* q) {
    __try {
        if (q[0] != 2 || lireA<uint64_t>(q + 0x18)) return 0;  // une entité, tout entière
        const uint8_t* e = lireA<const uint8_t*>(q + 0x10);
        return e && e[0x30] == 2 ? pneus::numero(e) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}

// ---------------------------------------------------------------- ce qu'on retient (sous verrou)
inline void oublier(uint32_t qui) {
    if (auto it = g_connues.find(qui); it != g_connues.end()) g_total -= int(it->second.size()), g_connues.erase(it);
}
inline void retenirMarque(Evenement& v) {
    v.rang = ++g_rang, g_vues++;
    if (!estVehicule(v.qui)) return void(g_ecoute && g_neuves.size() < 4096 && (g_neuves.push_back(v), true));
    auto& l = g_connues[v.qui];
    if (l.size() >= size_t(PAR_VEHICULE)) l.erase(l.begin()), g_total--;
    l.push_back(v), g_total++;
    while (g_total > EN_TOUT && g_connues.size() > 1) {    // la voiture dont la dernière marque est la plus vieille
        auto vieille = std::min_element(g_connues.begin(), g_connues.end(), [](const auto& a, const auto& b) { return a.second.back().rang < b.second.back().rang; });
        oublier(vieille->first);
    }
    if (g_ecoute) g_neuves.push_back(v);
}
// ---------------------------------------------------------------- les places perdues
// Le jeu n'a que 2 500 identifiants de marque. Certains restent pris alors que leur marque n'existe plus : au bout d'une longue séance, 2 496 l'étaient ainsi,
// et plus rien ne se marquait, ni trous de balles, ni rayures, ni brûlures, dans le clip comme dans la rue. Celui qui n'appartient plus à aucune
// marque, à deux passages d'affilée, file vide, est rendu au jeu par sa propre fonction.
using Lacher = int(__fastcall*)(uint32_t);
inline Lacher g_lacher;
inline volatile uint32_t* g_teteLibre;                    // le premier libre, puis de l'un à l'autre
inline const uint8_t* g_instances;                        // les marques du monde, 0x290 octets chacune, leur identifiant à +0xCC
inline volatile int32_t* g_combien;
inline std::atomic<int> g_prises{0}, g_instancesLa{0}, g_orphelines{0};
inline std::atomic<long> g_rendues{0};
inline uint32_t g_suspectes[2500];
inline ULONGLONG g_ramasseA = 0;
inline void ramasser() {
    __try {
        if (!g_lacher || *g_nombre != 0) return;
        static uint8_t etat[2500];                        // 0 pris, 1 libre, 2 une marque l'a
        memset(etat, 0, sizeof etat);
        const auto* refs = reinterpret_cast<const uint16_t*>(g_generations + 5000);
        const auto* gens = reinterpret_cast<const uint16_t*>(g_generations);
        int prises = 2500, orphelines = 0;
        for (uint32_t k = *g_teteLibre & 0xFFFF; k < 2500 && !etat[k]; k = refs[k]) etat[k] = 1, prises--;
        const int n = *g_combien;
        if (n < 0 || n > 2500) return;
        for (int i = 0; i < n; i++)
            if (const uint32_t id = lireA<uint32_t>(g_instances + size_t(i) * 0x290 + 0xCC); id && ((id - 0x10000) >> 16) < 2500) etat[(id - 0x10000) >> 16] = 2;
        const bool rendre = prises > 400;
        for (uint32_t k = 0; k < 2500; k++) {
            const uint32_t id = !etat[k] && refs[k] == 1 ? (k << 16) + 0x10000 + gens[k] : 0;
            orphelines += id != 0;
            if (id && id == g_suspectes[k] && rendre && *g_nombre == 0) g_lacher(id), g_rendues++, g_suspectes[k] = 0;
            else g_suspectes[k] = id;
        }
        g_prises = prises, g_instancesLa = n, g_orphelines = orphelines;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_lacher = nullptr; }
}
inline void __fastcall passe(void* a, void* b, void* c, void* d) {
    g_dedans++;
    const int avant = *g_queue;
    g_vraie(a, b, c, d);
    if (g_etat == 1) {
        std::lock_guard<std::mutex> l(g_verrou);
        const int muets = int(std::min<size_t>(g_muets.size(), 256));
        std::copy_n(g_muets.begin(), muets, g_muetsCopie);
        const int n = lireNeuves(avant, muets);
        if (g_sansDecor > 0) g_sansDecor--;
        for (int i = 0; i < n; i++) retenirMarque(g_lues[i]);
        size_t k = 0;
        while (k < g_aposer.size() && k < 96 && g_etat == 1 && deposer(g_aposer[k])) k++;
        if (k) g_aposer.erase(g_aposer.begin(), g_aposer.begin() + ptrdiff_t(k));
        g_attente = int(g_aposer.size());
        if (const ULONGLONG m = GetTickCount64(); g_aposer.empty() && m - g_ramasseA > 2500) g_ramasseA = m, ramasser();
    }
    g_dedans--;
}
inline void __fastcall passeOter(void* a, void* b, void* c, void* d) {
    g_dedans++;
    if (g_etat == 1 && a)
        if (const uint32_t qui = aOter(static_cast<const uint8_t*>(a))) {
            std::lock_guard<std::mutex> l(g_verrou);
            oublier(qui);
            if (g_ecoute) g_neuves.push_back({++g_rang, qui, true, {}});
        }
    g_oter(a, b, c, d);
    g_dedans--;
}

// ---------------------------------------------------------------- les trouver
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind || !vh::memRead || !pneus::pret()) return false;
    auto un = [](const char* motif) {
        int n = 0;
        auto p = static_cast<uint8_t*>(relais::chercher(motif, &n));
        return n == 1 ? p : nullptr;
    };
    uint8_t* vider = un("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 28 B8 01 00 00 00 F0 0F C1 05 ? ? ? ? 85 C0 74 03 CC EB FD 8B 05 ? ? ? ? B9 89 88 88 88 48 0F AF C8");
    uint8_t* oter = un("48 83 EC 38 0F B6 01 48 83 F8 05 77 5C 48 8D 15 ? ? ? ? 48 63 04 82 48 01 D0 FF E0 48 8B 41 10 48 8B 51 18");
    // Celle qui crée les demandes : on n'y prend que des adresses.
    uint8_t* creer = un("41 57 41 56 41 55 41 54 56 57 55 53 B8 68 13 00 00 E8 ? ? ? ? 48 29 C4 C5 78 29 A4 24 50 13 00 00");
    if (!vider || !oter || !creer) return false;
    static uint8_t c[0x1500];
    auto rip = [](uint8_t* p, size_t ou, size_t reste = 0) { return p + ou + 4 + reste + lireA<int32_t>(c + ou); };
    if (!vh::memRead(vider, c, 0x110)) return false;
    static const uint8_t v1[]{0x8B, 0x0D}, v2[]{0x8B, 0x05}, v3[]{0x4C, 0x8D, 0xBC, 0x18};
    if (memcmp(c + 0xA1, v1, 2) || memcmp(c + 0xAF, v2, 2) || memcmp(c + 0xEA, v3, 4)) return false;
    g_nombre = reinterpret_cast<volatile int32_t*>(rip(vider, 0xA3)), g_queue = reinterpret_cast<volatile int32_t*>(rip(vider, 0xB1));
    g_file = rip(vider, 0x9B) + lireA<int32_t>(c + 0xEE);
    if (!vh::memRead(creer, c, sizeof c)) return false;
    static const uint8_t t1[]{0x44, 0x8B, 0x0D}, t2[]{0x48, 0x8B, 0x15}, g1[]{0x48, 0x8D, 0x15};
    if (memcmp(c + 0x123, t1, 3) || memcmp(c + 0x136, t2, 3) || memcmp(c + 0x1F3, t1, 3) || memcmp(c + 0x206, t2, 3) || memcmp(c + 0x432, g1, 3) || c[0x3D4] != 0xE8 || c[0x140B] != 0xE8) return false;
    g_familles = rip(creer, 0x126), g_dessins = rip(creer, 0x1F6), g_genres = rip(creer, 0x435);
    if (rip(creer, 0x139) != g_familles + 8 || rip(creer, 0x209) != g_dessins + 8) return false;
    g_donner = reinterpret_cast<Donner>(rip(creer, 0x3D5)), g_retenir = reinterpret_cast<Retenir>(rip(creer, 0x140C));
    uint8_t* lacher = un("56 48 83 EC 20 85 C9 74 46 8D 91 00 00 FF FF 89 D0 C1 E8 10 81 FA 00 00 C4 09 73 39 89 C0 48 8D 15 ? ? ? ? 66 39 8C 42 ? ? ? ?");
    if (!lacher || !vh::memRead(lacher, c, 0x30)) return false;
    g_generations = rip(lacher, 0x21) + lireA<int32_t>(c + 0x29);
    // De quoi rendre les identifiants perdus. Rien de tout cela n'est nécessaire au reste.
    static const uint8_t p1[]{0x66, 0xF0, 0xFF, 0x84, 0x42};
    if (uint8_t* naitre = un("56 57 48 83 EC 28 8B 05 ? ? ? ? 49 89 D0 3B 05 ? ? ? ? 0F 84 ? ? ? ? 8D 50 01 48 69 C0 90 02 00 00 48 89 CF 48 8D 0D ? ? ? ?");
        naitre && vh::memRead(naitre, c, 0x50) && c[60] == 0x48 && c[61] == 0x8D && c[62] == 0xB4 && c[63] == 0x08) {
        g_combien = reinterpret_cast<volatile int32_t*>(rip(naitre, 8)), g_instances = rip(naitre, 43) + lireA<int32_t>(c + 64);
        const auto* dit = reinterpret_cast<const uint8_t*>(g_retenir);
        const auto* donne = reinterpret_cast<const uint8_t*>(g_donner);
        if (vh::memRead(dit, c, 0x34) && !memcmp(c + 0x2A, p1, 5) && const_cast<uint8_t*>(dit) + 0x20 + lireA<int32_t>(c + 0x1C) + lireA<int32_t>(c + 0x2F) == g_generations + 5000 &&
            vh::memRead(donne, c, 0x10) && c[0x0A] == 0x8B && c[0x0B] == 0x05) {
            g_teteLibre = reinterpret_cast<volatile uint32_t*>(const_cast<uint8_t*>(donne) + 0x10 + lireA<int32_t>(c + 0x0C));
            g_lacher = reinterpret_cast<Lacher>(lacher);
        }
    }
    // La saleté : là où la fonction du jeu qui la règle trouve ce qu'elle change.
    if (uint8_t* s = un("8B 88 9C 00 00 00 E8 ? ? ? ? 48 85 C0 74 20 48 89 C1 C5 F8 28 CE 45 31 C0 45 31 C9 48 C7 44 24 28 00 00 00 00 C6 44 24 20 01 E8"); s && vh::memRead(s, c, 11))
        g_composant = reinterpret_cast<Composant>(rip(s, 7));
    g_cible = vider, g_vraie = reinterpret_cast<Vider>(vider), g_cibleOter = oter, g_oter = reinterpret_cast<Oter>(oter);
    g_etat = 1;
    return true;
}
/// Fil du script. Vrai quand tout est écouté.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0 && g_crochetOter > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto un = [&](int& crochet, uint8_t* cible, void* detour, void** vraie, relais::Reprise& r) {
        if (crochet > 0) return;
        crochet = vh::hookInstall(m, cible, detour, vraie, nullptr, 0);
        if (crochet <= 0 && relais::reprendre(cible, detour, vraie, r)) crochet = squelette::REPRIS;
        if (crochet <= 0) *vraie = cible;
    };
    un(g_crochet, g_cible, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), g_reprise);
    un(g_crochetOter, g_cibleOter, reinterpret_cast<void*>(&passeOter), reinterpret_cast<void**>(&g_oter), g_repriseOter);
    return g_crochet > 0 && g_crochetOter > 0;
}
inline bool decrocher() {
    g_ecoute = false;
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    if (g_crochetOter > 0 && !relais::rendre(g_repriseOter)) vh::hookRemove(g_crochetOter);
    g_crochet = g_crochetOter = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}

// ---------------------------------------------------------------- à l'enregistrement
inline void ecouter(bool oui) {
    std::lock_guard<std::mutex> l(g_verrou);
    g_neuves.clear(), g_ecoute = oui && g_crochet > 0;
}
inline void recolter(std::vector<Evenement>& v) {
    v.clear();
    std::lock_guard<std::mutex> l(g_verrou);
    v.swap(g_neuves);
}
/// Ce que ce véhicule porte déjà.
inline void deja(uint32_t qui, std::vector<Evenement>& v) {
    v.clear();
    std::lock_guard<std::mutex> l(g_verrou);
    if (auto it = g_connues.find(qui); it != g_connues.end()) v = it->second;
}

// ---------------------------------------------------------------- à la relecture
inline uint32_t numero(const Entite& e) {
    if (g_etat != 1 || !place::g_resoudre) return 0;
    const uint8_t* p = place::g_resoudre(&e);
    return p ? pneus::numero(p) : 0;
}
/// Une marque gardée dans le monde, pour l'objet QUI où elle tombe : sa place par rapport à lui.
inline bool attacher(uint32_t qui, uint8_t* o) {
    __try {
        const uint8_t* e = entiteDe(qui);
        if (!e) return false;
        float a[16];
        memcpy(a, e + 0x40, 64);
        const float carre[3]{32.f * float(lireA<int16_t>(e + 0x7C)), 32.f * float(lireA<int16_t>(e + 0x7E)), 0};
        for (int k = 0; k < 4; k++) {
            const float* w = reinterpret_cast<const float*>(o + 0x50) + k * 4;
            float d[4]{}, l[4]{};
            for (int j = 0; j < 3; j++) d[j] = w[j] - (k ? 0 : a[12 + j] + carre[j]);
            for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) l[i] += d[j] * a[i * 4 + j];
            memcpy(o + 0x90 + k * 16, l, 12), memcpy(o + 0xD0 + k * 16, l, 12);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline void poser(uint32_t qui, const uint8_t* o) {
    Demande d{qui, {}};
    memcpy(d.m.o, o, TAILLE);
    std::lock_guard<std::mutex> l(g_verrou);
    g_aposer.push_back(d), g_attente = int(g_aposer.size());
}
/// Tout enlever d'un véhicule, y compris ce qui attendait.
inline void nettoyer(const Entite& e, uint32_t qui) {
    {
        std::lock_guard<std::mutex> l(g_verrou);
        std::erase_if(g_aposer, [&](const Demande& d) { return d.qui == qui; });
        g_ids.erase(qui);
        g_attente = int(g_aposer.size());
    }
    vh::appel(jeu::REMOVE_DECALS_FROM_VEHICLE, e);
}
/// Le jeu avale parfois tout ce qu'on lui demande sur une voiture qui vient d'arriver, ou de sauter ailleurs : aucune marque n'en vit.
/// (Quand elles prennent, il en fond la plupart en quelques grandes : seules celles-là vivent encore.) Vrai : à refaire, et c'est oublié.
inline bool avalees(uint32_t qui) {
    std::lock_guard<std::mutex> l(g_verrou);
    auto it = g_ids.find(qui);
    if (g_etat != 1 || it == g_ids.end() || std::any_of(g_aposer.begin(), g_aposer.end(), [&](const Demande& d) { return d.qui == qui; })) return false;
    if (std::any_of(it->second.begin(), it->second.end(), vit)) return false;
    g_ids.erase(it);
    return true;
}
inline void taire(std::vector<uint32_t> l) {
    std::sort(l.begin(), l.end());
    std::lock_guard<std::mutex> g(g_verrou);
    g_muets.swap(l);
}
/// À la fermeture d'un clip.
inline void finir() {
    std::lock_guard<std::mutex> g(g_verrou);
    g_muets.clear(), g_aposer.clear(), g_ids.clear(), g_attente = 0, g_sansDecor = 0;
}

// ---------------------------------------------------------------- la saleté, la boue et l'eau : trois niveaux entre 0 et 1
struct Salete {
    float v[3]{};
    bool loin(const Salete& o, float e) const { return std::fabs(v[0] - o.v[0]) > e || std::fabs(v[1] - o.v[1]) > e || std::fabs(v[2] - o.v[2]) > e; }
};
inline bool lireSalete(const Entite& e, Salete& s) {
    if (!g_composant || !place::g_resoudre) return false;
    __try {
        const uint8_t* p = place::g_resoudre(&e);
        const uint8_t* c = p ? g_composant(lireA<uint32_t>(p + 0x9C)) : nullptr;
        if (!c) return false;
        Salete r;
        memcpy(&r.v[0], c + 0xA4, 4), memcpy(&r.v[1], c + 0xBC, 4), memcpy(&r.v[2], c + 0x24, 4);
        for (float x : r.v) if (!(x >= 0 && x <= 1)) return false;
        s = r;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, g_composant = nullptr, false; }
}
inline void salir(const Entite& e, const Salete& s) {
    vh::appel(jeu::SET_VEHICLE_DIRT_LEVEL, e, s.v[0]), vh::appel(jeu::SET_VEHICLE_MUD_LEVEL, e, s.v[1]), vh::appel(jeu::SET_VEHICLE_WET_LEVEL, e, s.v[2]);
}

// ---------------------------------------------------------------- l'usure : ce que le jeu entend dans une voiture abîmée
// La fiche des bruits d'un véhicule porte cinq niveaux entendus (+0xD4) et les cinq voulus (+0xE8), que le jeu refait à chaque image d'après ses vrais dégâts :
// cabossée, encrassée, brûlée. Ils ne changent rien à l'image, et on ne les écrit pas ; mais ils disent aussitôt qu'une voiture a pris un coup ou explosé.
struct Usure {
    float v[4]{};
    bool loin(const Usure& o, float e) const { for (int i = 0; i < 4; i++) if (std::fabs(v[i] - o.v[i]) > e) return true; return false; }
};
inline uint8_t *g_rangs, *g_pasRangs, *g_reserves;  // la table des fiches des véhicules
inline int g_etatUsure = -1;
inline bool fichesPretes() {
    if (g_etatUsure < 0) {
        g_etatUsure = 0;
        int n = 0;
        auto s = static_cast<uint8_t*>(vh::patternFind("48 83 EC 28 89 D0 25 00 00 3E 00 3D 00 00 04 00 75 ? 89 D0 4C 8B 05 ? ? ? ? 25 FF FF 01 00 0F AF 05 ? ? ? ? 83 C0 09 41 0F B7 04 40 48 3D FF FF 00 00 "
                                                       "74 ? 4C 8B 0D ? ? ? ? 4D 8B 81 90 00 00 00", &n));
        const auto vise = [](uint8_t* p, int o) { return p + o + 4 + lireA<int32_t>(p + o); };
        if (s && n == 1) g_rangs = vise(s, 0x17), g_pasRangs = vise(s, 0x23), g_reserves = vise(s, 0x3A), g_etatUsure = 1;
    }
    return g_etatUsure == 1;
}
inline uint8_t* ficheUsure(const Entite& e) {  // sous garde
    const uint8_t* p = fichesPretes() && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
    const uint32_t q = p ? lireA<uint32_t>(p + 0x9C) : 0;
    if ((q & 0x3E0000) != 0x40000) return nullptr;
    const uint16_t i = lireA<uint16_t>(lireA<uint8_t*>(g_rangs) + 2 * (size_t(q & 0x1FFFF) * lireA<uint32_t>(g_pasRangs) + 9));
    uint8_t* r = lireA<uint8_t*>(g_reserves);
    if (i == 0xFFFF || !r || lireA<uint64_t>(r + 0x98) != 0x140) return nullptr;
    uint8_t* c = lireA<uint8_t*>(r + 0x90);
    return c ? c + size_t(i) * 0x140 : nullptr;
}
inline bool lireUsure(const Entite& e, Usure& u) {
    __try {
        const uint8_t* c = ficheUsure(e);
        if (!c) return false;
        Usure r;
        memcpy(r.v, c + 0xE8, sizeof r.v);
        for (float x : r.v) if (!(x >= 0 && x <= 1)) return false;
        u = r;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, g_etatUsure = 0, false; }
}
}  // namespace rayures
