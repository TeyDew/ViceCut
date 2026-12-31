// Ce que porte un personnage est une liste rangée par pages de seize. Quand le jeu y ajoute une tenue, il fait la place qu'il faut, puis marque la première pièce
// ajoutée, sans vérifier qu'il y en a une. Une tenue sans aucune pièce, sur quelqu'un qui en porte juste seize (ou trente-deux), et il écrit dans une page qui
// n'existe pas (à l'ouverture d'un clip). Ici, une tenue vide n'ajoute rien. Actif tout le temps, comme empty_parts.h.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace creuses {
using Fn = void*(__fastcall*)(int32_t*, const int32_t*);  // la liste portée et celle à y ajouter : le nombre, la place, puis les pages
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_vides{0};

inline void* __fastcall passe(int32_t* porte, const int32_t* ajout) {
    g_dedans++, g_passes.fetch_add(1, std::memory_order_relaxed);
    void* r = nullptr;
    if (*ajout <= 0) g_vides++;
    else r = g_vraie(porte, ajout);
    g_dedans--;
    return r;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("56 57 48 83 EC 68 48 63 39 8B 02 48 89 CE 48 8D 4C 24 58 4C 8D 4C 24 48 4C 8D 44 24 38 48 89 11", &n));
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
}  // namespace creuses
