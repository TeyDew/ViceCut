// La version d'un véhicule. Un même modèle en a parfois plusieurs : la berline ordinaire et le taxi, par exemple.
//
// Ce n'est pas une pièce : le jeu la choisit en créant le véhicule, et ne la change plus. Une berline à qui l'on met toutes les pièces
// d'un taxi garde ses roues, son panneau et son chauffeur, mais n'a plus de carrosserie. C'était, dans la prise de la ville, un
// taxi sans tôle qui traversait l'écran ; et le même, rendu au jeu, perdait son squelette et faisait planter.
//
//   composant des pièces d'un véhicule : +0x2E0 sa version (32 bits). objet : +0x9C l'indice qui mène au composant.
//   bloc de création (96 octets) : +0x00 le modèle, +0x08 un lot (0 : aucun, on a la version de base), +0x20 la place.
//   un lot (3503 dans le jeu) : +0x10 ses choix, 0x48 octets chacun, le modèle en tête ; +0x18 combien. Le jeu refuse un lot sans le modèle.
// Rien ne dit simplement quelle version donne un lot : on l'apprend en créant le véhicule, et on le retient (versions.txt). ViceHook
// laisse le lot à 0. Un détour, à l'entrée de la création, y met celui qu'on a annoncé pour ce modèle à cette place.
#pragma once
#include "transforms.h"
#include "hooks.h"
#include "skeleton.h"
#include "vicehook.h"

#include <cstring>
#include <mutex>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace version {
using ComposantFn = uint8_t*(__fastcall*)(uint32_t);
using CreerFn = uint64_t(__fastcall*)(uint8_t*, uint64_t, uint32_t);
inline ComposantFn g_composant;
inline uint8_t* g_creer;
inline CreerFn g_vraiCreer;
inline int g_crochet = 0, g_etat = -1;  // état : -1 pas encore cherché, 0 introuvable, 1 prêt
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0}, g_mises{0}, g_appels{0}, g_vains{0};  // labo : créations demandées au jeu, et celles qui n'ont rien donné

inline uint8_t** g_fiches;  // le gestionnaire où le jeu range ses lots

struct Voulue { uint64_t modele; float p[3]; uint32_t lot; };
inline std::mutex g_verrou;
inline std::vector<Voulue> g_voulues;

inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind || !vh::memRead) return false;
    int n = 0;
    void* c = relais::chercher("89 C8 25 00 00 3E 00 3D 00 00 04 00 75 3A 81 E1 FF FF 01 00 0F AF 0D ? ? ? ? 48 8B 05 ? ? ? ? 83 C1 1E 0F B7 04 48 "
                               "48 3D FF FF 00 00 74 17 48 8B 0D ? ? ? ? 48 0F AF 81 E8 01 00 00 48 03 81 E0 01 00 00 C3", &n);
    if (!c || n != 1) return false;
    void* f = relais::chercher("41 56 56 57 55 53 48 81 EC B0 08 00 00 C5 F8 29 B4 24 A0 08 00 00 48 8D 84 24 80 00 00 00 48 89 CF 48 8D 4C 24 30 "
                               "48 89 10 48 89 C2 E8 ? ? ? ? 80 7F 38 00 75 04 C6 47 39 00", &n);
    if (!f || n != 1) return false;
    auto q = static_cast<uint8_t*>(relais::chercher("48 8B 3D ? ? ? ? BA 02 00 00 00 48 89 F9 E8 ? ? ? ? 85 C0 0F 88 ? ? ? ? 48 8B 8F 90 00 00 00", &n));
    if (q && n == 1) {
        int32_t d;
        memcpy(&d, q + 3, 4);
        g_fiches = reinterpret_cast<uint8_t**>(q + 7 + d);
    }
    g_composant = reinterpret_cast<ComposantFn>(c), g_creer = static_cast<uint8_t*>(f), g_etat = 1;
    return true;
}
inline uint32_t lireGarde(uint8_t* objet) {
    __try {
        uint32_t i, v;
        memcpy(&i, objet + 0x9C, 4);
        const uint8_t* c = g_composant(i);
        if (!c) return 0;
        memcpy(&v, c + 0x2E0, 4);
        return v;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
/// La version d'un véhicule ; 0 : on ne sait pas.
inline uint32_t lire(const Entite& e) {
    if (!pret() || !place::g_resoudre) return 0;
    auto o = static_cast<uint8_t*>(static_cast<void*>(place::g_resoudre(&e)));
    return o ? lireGarde(o) : 0;
}

/// Le bloc à compléter, s'il est à nous. Vrai si le lot y a été mis.
inline bool completer(uint8_t* bloc) {
    uint64_t modele;
    uint32_t deja;
    float p[3];
    memcpy(&modele, bloc, 8), memcpy(&deja, bloc + 8, 4), memcpy(p, bloc + 0x20, 12);
    if (deja) return false;
    std::lock_guard g(g_verrou);
    for (const Voulue& v : g_voulues)
        if (v.modele == modele && !memcmp(v.p, p, 12)) return memcpy(bloc + 8, &v.lot, 4), true;
    return false;
}
inline uint64_t __fastcall creer(uint8_t* bloc, uint64_t annulation, uint32_t jeton) {
    g_dedans++;
    if (completer(bloc)) g_mises++;
    const uint64_t r = g_vraiCreer(bloc, annulation, jeton);
    g_appels++, g_vains += !r;
    g_dedans--;
    return r;
}
/// À tenir pendant la création : le véhicule de ce modèle, créé à cette place, sera pris dans ce lot.
struct Annonce {
    Voulue v{};
    Annonce(uint64_t modele, const Vec& p, uint32_t lot) : v{modele, {p.x, p.y, p.z}, lot} {
        if (g_crochet <= 0) v.lot = 0;
        if (!v.lot) return;
        std::lock_guard g(g_verrou);
        g_voulues.push_back(v);
    }
    ~Annonce() {
        if (!v.lot) return;
        std::lock_guard g(g_verrou);
        for (size_t i = 0; i < g_voulues.size(); i++)
            if (!memcmp(&g_voulues[i], &v, sizeof v)) { g_voulues.erase(g_voulues.begin() + ptrdiff_t(i)); break; }
    }
    Annonce(const Annonce&) = delete;
    Annonce& operator=(const Annonce&) = delete;
};

// ---- quel lot pour quelle version (fil du script)
constexpr uint64_t BERLINE = 0xBF0A70C52349C98F;
constexpr uint32_t TAXI = 0xC9034744;
inline std::map<uint64_t, std::map<uint32_t, uint32_t>> g_appris{{BERLINE, {{0xAA93916C, TAXI}}}};  // modèle -> lot -> version
inline std::map<uint64_t, std::set<uint32_t>> g_refuses;  // le jeu n'en a rien fait : pas deux fois dans la même partie
inline std::map<uint64_t, std::vector<uint32_t>> g_lots;  // ceux où le modèle est exactement une fois
inline std::wstring g_fichier;

inline bool lotsGarde(uint64_t modele, uint32_t* out, int cap, int& n) {
    __try {
        const uint8_t* g = *g_fiches;
        uint16_t combien;
        const uint32_t* table;
        uint8_t* const* fiches;
        memcpy(&combien, g + 0xB0, 2), memcpy(&table, g + 0xA8, 8), memcpy(&fiches, g + 0x90, 8);
        for (uint32_t i = 0; i < combien && n < cap; i++) {
            const uint8_t *f = fiches[table[2 * i + 1]], *choix;
            uint16_t c;
            int fois = 0;
            if (!f) continue;
            memcpy(&choix, f + 0x10, 8), memcpy(&c, f + 0x18, 2);
            for (uint32_t k = 0; choix && k < c; k++) fois += !memcmp(choix + size_t(k) * 0x48, &modele, 8);
            if (fois == 1) out[n++] = table[2 * i];
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline const std::vector<uint32_t>& lotsDe(uint64_t modele) {
    auto [it, neuf] = g_lots.try_emplace(modele);
    if (neuf && pret() && g_fiches) {
        uint32_t t[256];
        int n = 0;
        if (lotsGarde(modele, t, 256, n)) it->second.assign(t, t + n);
    }
    return it->second;
}
/// Le lot à demander pour avoir cette version : celui qu'on connaît, sinon un qu'on n'a pas encore essayé, sinon aucun.
inline uint32_t lotPour(uint64_t modele, uint32_t version) {
    if (!version || g_crochet <= 0) return 0;
    const auto& connus = g_appris[modele];
    const auto& refuses = g_refuses[modele];
    for (auto [lot, v] : connus) if (v == version && !refuses.count(lot)) return lot;
    if (!connus.count(0)) return 0;  // la version de base d'abord
    for (uint32_t lot : lotsDe(modele)) if (!connus.count(lot) && !refuses.count(lot)) return lot;
    return 0;
}
inline void apprendre(uint64_t modele, uint32_t lot, uint32_t version) {
    uint32_t& v = g_appris[modele][lot];
    if (!version || v == version) return;
    v = version;
    if (g_fichier.empty()) return;
    char t[64];
    snprintf(t, sizeof t, "%016llx %08x %08x\n", (unsigned long long)modele, lot, version);
    std::ofstream(g_fichier.c_str(), std::ios::app) << t;
}
inline void refuser(uint64_t modele, uint32_t lot) { if (lot) g_refuses[modele].insert(lot); }
inline void charger(const std::wstring& chemin) {
    g_fichier = chemin;
    std::ifstream f(chemin.c_str());
    for (std::string l; std::getline(f, l);) {
        unsigned long long m;
        unsigned lot, v;
        if (sscanf_s(l.c_str(), "%llx %x %x", &m, &lot, &v) == 3 && m && v) g_appris[m][lot] = v;  // la dernière ligne a raison
    }
}

/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto vraie = reinterpret_cast<void**>(&g_vraiCreer);
    void* detour = reinterpret_cast<void*>(&creer);
    g_crochet = vh::hookInstall(m, g_creer, detour, vraie, nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_creer, detour, vraie, g_reprise)) g_crochet = squelette::REPRIS;
    return g_crochet > 0;
}
inline bool decrocher() {
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}

/// Les prises d'avant la 1.9.1 ne disent pas la version. Quand le châssis n'existe que dans une version, il suffit à la retrouver.
struct Chassis { uint32_t piece, version; };
constexpr Chassis CONNUS[]{{0x7E037C28, TAXI}};
inline uint32_t deviner(const std::vector<uint32_t>& pieces) {
    for (uint32_t x : pieces)
        for (const Chassis& c : CONNUS)
            if (c.piece == x) return c.version;
    return 0;
}
inline bool rare(uint32_t v) {
    for (const Chassis& c : CONNUS) if (c.version == v) return true;
    return false;
}
}  // namespace version
