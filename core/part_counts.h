// Quand le jeu met à jour les morceaux d'un véhicule, il dresse une liste où chacun dit combien il a de pièces, puis prend sur sa pile de quoi les noter
// toutes. Un morceau pas encore prêt garde un nombre jamais écrit, ce qui traînait en mémoire : 38 768 pièces, 4,3 Mo pris d'un coup sur
// une pile de 1 Mo, et le jeu tombe (« has overflowed its stack »). Une relecture recrée des centaines de voitures : c'est là que ça arrive.
// Ici, un nombre impossible devient zéro : le morceau attend le passage suivant. Actif tout le temps, c'est un défaut du jeu.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace comptes {
#pragma pack(push, 1)
struct Morceau { uint8_t a[0x60]; uint16_t n; uint8_t b[6]; };  // 0x68 octets
struct Liste { uint32_t places, n; Morceau* m; };
#pragma pack(pop)
static_assert(sizeof(Morceau) == 0x68 && offsetof(Morceau, n) == 0x60 && offsetof(Liste, m) == 8);
constexpr uint16_t MAX = 4096;  // de quoi en prendre deux pareils sur la pile sans la remplir

using Fn = void(__fastcall*)(void*, void*, void*, void*, uint8_t, Liste*, uint8_t);
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_faux{0}, g_total{0};  // passages ; nombres impossibles depuis le dernier clip, puis depuis le chargement du mod
inline std::atomic<int> g_plus{0};                            // le plus grand nombre plausible vu

inline void nettoyer(Liste* l) {
    __try {
        if (!l || !l->m || l->n > 4096) return;
        for (uint32_t i = 0; i < l->n; i++) {
            uint16_t& n = l->m[i].n;
            if (n > MAX) n = 0, g_faux++, g_total++;
            else if (n > g_plus.load(std::memory_order_relaxed)) g_plus = n;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
inline void __fastcall passe(void* a, void* b, void* c, void* d, uint8_t e, Liste* l, uint8_t f) {
    g_dedans++, g_passes++;
    nettoyer(l);
    g_vraie(a, b, c, d, e, l, f);
    g_dedans--;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 03 00 00 48 8D AC 24 80 00 00 00 C5 79 7F 8D A0 02 00 00 C5 79 7F 85 90 02 00 00 "
                                                     "C5 F8 29 BD 80 02 00 00 C5 F8 29 B5 70 02 00 00 80 B9 87 00 00 00 00 4C 89 8D C0 01 00 00", &n));
    if (n != 1 || !g_cible) return false;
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
}  // namespace comptes
