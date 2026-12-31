// Avant de dessiner un véhicule ou un objet, le jeu demande à chacune de ses parties sa forme du moment, et ne vérifie que zéro. Une partie que l'on vient de
// créer ou de rendre peut encore dire « -1 », l'adresse qui veut dire personne : le jeu la lit et tombe (un clip lu à la suite d'un export).
// Ici, elle n'a rien à dessiner pour cette image, ce que le jeu accepte déjà. Actif tout le temps, comme part_counts.h.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace vides {
using Fn = void(__fastcall*)(void*, uint8_t*, void*, uint8_t);  // l'objet, sa partie (sa forme à 0x18), la liste à remplir, avec les sous-parties
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_vides{0};

/// Une adresse de forme qui n'en est pas une. « -1 », ou ce qui reste dans la mémoire d'une partie déjà rendue : 0x50000510 a fait tomber le jeu dans un clip où des
/// centaines d'objets se faisaient et se défaisaient sans fin. Rien du jeu ne vit sous les quatre premiers gigaoctets ; et ce que la
/// fonction va lire doit pouvoir se lire.
inline bool personne(const uint8_t* partie) {
    __try {
        const uint64_t forme = *reinterpret_cast<const uint64_t*>(partie + 0x18);
        if (!forme) return false;  // zéro : le jeu sait faire
        if (forme < 0x100000000 || forme >= 0x0000800000000000 || forme & 7) return true;
        static_cast<void>(*reinterpret_cast<const volatile float*>(forme + 0x2C));
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
}
inline void __fastcall passe(void* a, uint8_t* partie, void* l, uint8_t f) {
    g_dedans++, g_passes.fetch_add(1, std::memory_order_relaxed);
    if (personne(partie)) g_vides++;
    else g_vraie(a, partie, l, f);
    g_dedans--;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("41 56 56 57 55 53 48 83 EC 20 4C 8B 72 18 48 89 CB 44 89 CD 4C 89 C6 48 89 D7 4C 89 F1 E8", &n));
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
}  // namespace vides
