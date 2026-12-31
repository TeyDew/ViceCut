// Les panneaux publicitaires qui font défiler des images. Le jeu garde l'adresse de chaque image, puis la suit sans regarder si elle est
// encore chargée : quand la réserve d'images tourne (beaucoup, pendant une relecture), il lit dans le vide et tombe (game+0xCFC28D).
// Ici, seule une image bien là est montrée ; sinon la suivante, ou celle d'avant reste. Actif tout le temps : c'est un défaut du jeu.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace panneaux {
#pragma pack(push, 1)
struct Panneau {  // 88 octets
    uint32_t place, n;           // images trouvées
    const uint8_t* const* images;
    uint8_t a[0x19];
    uint8_t hasard;              // +0x29
    uint8_t b[0x1E];
    uint32_t i;                  // +0x48 : celle qui est montrée
    uint8_t c[0x0C];
};
#pragma pack(pop)
static_assert(sizeof(Panneau) == 88 && offsetof(Panneau, hasard) == 0x29 && offsetof(Panneau, i) == 0x48);

using Fn = void(__fastcall*)(Panneau*, uint32_t*);
inline Fn g_vraie;
inline uint8_t* g_cible;
inline const uintptr_t* g_table;  // où le jeu garde l'adresse de sa table d'images
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_total{0};  // changements d'image et images mortes depuis le chargement du mod
inline std::atomic<long> g_mortes{0}, g_vides{0};  // depuis le dernier clip : images qui auraient fait tomber le jeu ; changements sans aucune image prête

/// La place d'une image dans la table du jeu. Faux si elle n'est pas (ou plus) chargée.
inline bool place(const uint8_t* image, uintptr_t table, uint32_t& r) {
    __try {
        if (!image) return false;
        const auto vue = *reinterpret_cast<const uint8_t* const*>(image + 0x28);
        if (!vue) return false;
        const uintptr_t x = *reinterpret_cast<const uintptr_t*>(vue + 0x18);
        if (x < table || (x - table) % 32 || (x - table) / 32 >= 0x200000) return false;
        return r = uint32_t((x - table) / 32), true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// Passe à l'image suivante. Laisse `montree` comme elle est si aucune n'est prête.
inline void suivante(Panneau* p, uint32_t* montree, uintptr_t table) {
    __try {
        const uint32_t n = p->n;
        if (!n) { *montree = 0; return; }
        static std::atomic<uint32_t> graine{0x2545F491};
        const uint32_t de = p->hasard == 1 ? (graine.fetch_add(0x9E3779B9) >> 7) % n : uint32_t((uint64_t(p->i) + 1) % n);
        for (uint32_t k = 0; k < n && k < 64; k++) {
            const uint32_t j = (de + k) % n;
            uint32_t r;
            if (place(p->images[j], table, r)) { p->i = j, *montree = r; return; }
            g_mortes++, g_total++;
        }
        g_vides++;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_vides++; }
}
inline void __fastcall passe(Panneau* p, uint32_t* montree) {
    g_dedans++, g_passes++;
    suivante(p, montree, *g_table);
    g_dedans--;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("44 8B 49 04 49 89 D0 45 85 C9 74 ? 80 79 29 01 74 ? 8B 41 48 31 D2 FF C0 41 F7 F1 89 51 48 48 8B 41 08 89 D1 48 8B 04 C8 "
                                                     "48 8B 40 28 48 8B 40 18 48 2B 05 ? ? ? ? 48 C1 E8 05 41 89 00 C3", &n));
    if (n != 1 || !g_cible) return false;
    int32_t d;
    memcpy(&d, g_cible + 52, 4);
    g_table = reinterpret_cast<const uintptr_t*>(g_cible + 56 + d);
    g_vraie = reinterpret_cast<Fn>(g_cible);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&passe);
    auto vraie = reinterpret_cast<void**>(&g_vraie);
    g_crochet = vh::hookInstall(m, g_cible, detour, vraie, nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_cible, detour, vraie, g_reprise)) g_crochet = squelette::REPRIS;
    return g_crochet > 0;
}
inline bool decrocher() {
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
}  // namespace panneaux
