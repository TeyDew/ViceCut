// Les pièces dessinées des véhicules. Chacune garde l'adresse d'une liste de matières qui appartient à son modèle. Quand le jeu décharge
// ce modèle (la réserve tourne beaucoup pendant une relecture, surtout quand on revient en arrière), l'adresse reste, et le dessin suit
// une liste déjà remplacée par autre chose : il tombe (game+0x11622F). Ici, juste après la mise à jour qui précède
// chaque dessin, un véhicule dont une liste est perdue n'est pas dessiné cette fois, et le jeu est prié de refaire ses pièces.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace pieces {
constexpr size_t ETAT = 0xB14, NOMBRE = 0x854, GROUPES = 0x858, PRET = 0xB16;  // dans le dessin d'un véhicule
constexpr uint16_t REFAIRE = 4;  // le jeu refait toutes les pièces dès que le modèle est là
constexpr uint8_t OUI = 8;       // PRET : peut être dessiné

using Fn = uint8_t(__fastcall*)(uint8_t*, void*, void*);
inline Fn g_vraie;
inline uint8_t* g_cible;
inline uintptr_t g_debut, g_fin;  // le programme du jeu
inline int g_crochet, g_etat = -1, g_fois = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0}, g_simuler{0};         // g_simuler : tenir les n prochains véhicules pour perdus (essai)
inline std::atomic<long> g_passes{0}, g_total{0}, g_perdues{0};  // véhicules regardés, dessins évités depuis le chargement du mod, et depuis le dernier clip

/// Une liste vivante est précédée de sa classe, qui est dans le programme du jeu, et chacune de ses matières se lit.
inline bool saine(const uint8_t* liste, uintptr_t debut, uintptr_t fin) {
    __try {
        const uintptr_t classe = *reinterpret_cast<const uintptr_t*>(liste - 8);
        const uint32_t n = *reinterpret_cast<const uint32_t*>(liste + 4);
        if (classe < debut || classe >= fin || n > 4096) return false;
        for (uint32_t k = 0; k < n; k++) {
            const auto matiere = *reinterpret_cast<const volatile uint8_t* const*>(liste + 8 + 8 * size_t(k));
            if (!matiere) return false;
            (void)matiere[0x8C];  // l'octet que le jeu va lire
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// Vrai si toutes les pièces de ce véhicule peuvent être dessinées.
inline bool entier(const uint8_t* dessin, uintptr_t debut, uintptr_t fin) {
    __try {
        const uint32_t n = *reinterpret_cast<const uint32_t*>(dessin + NOMBRE);
        const auto groupes = *reinterpret_cast<const uint8_t* const* const*>(dessin + GROUPES);
        for (uint32_t g = 0; g < n && g < 256; g++) {
            const uint8_t* groupe = groupes[g];
            if (!groupe) continue;
            const uint32_t m = *reinterpret_cast<const uint32_t*>(groupe + 0x14);
            for (uint32_t k = 0; k < m && k < 64; k++) {
                const uint8_t* piece = *reinterpret_cast<const uint8_t* const*>(groupe + 0x18 + 8 * size_t(k));
                if (!piece || !*reinterpret_cast<const uintptr_t*>(piece + 0x18) || piece[0x3C] == 2) continue;  // pas chargée : le jeu la saute déjà
                const uint8_t* liste = *reinterpret_cast<const uint8_t* const*>(piece + 0x70);
                if (liste && !saine(liste, debut, fin)) return false;
            }
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// Après la mise à jour du jeu : ce qu'elle a répondu, ou non si une pièce est perdue.
inline uint8_t apres(uint8_t* dessin, uint8_t oui, uintptr_t debut, uintptr_t fin) {
    if (!oui) return oui;
    bool perdu = !entier(dessin, debut, fin);
    if (!perdu && g_simuler > 0) perdu = g_simuler-- > 0;
    if (!perdu) return oui;
    g_perdues++, g_total++;
    *reinterpret_cast<uint16_t*>(dessin + ETAT) |= REFAIRE;
    dessin[PRET] &= uint8_t(~OUI);
    return 0;
}
inline uint8_t __fastcall jour(uint8_t* dessin, void* modele, void* pret) {
    g_dedans++, g_passes++;
    const uint8_t r = apres(dessin, g_vraie(dessin, modele, pret), g_debut, g_fin);
    g_dedans--;
    return r;
}
/// Le programme du jeu : celui où est cette fonction (GetModuleHandle(nullptr) peut donner celui du lanceur).
inline bool programme(const uint8_t* f, uintptr_t& debut, uintptr_t& fin) {
    __try {
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(f, &m, sizeof m) || !m.AllocationBase) return false;
        const auto base = static_cast<const uint8_t*>(m.AllocationBase);
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
        debut = uintptr_t(base), fin = debut + nt->OptionalHeader.SizeOfImage;
        return uintptr_t(f) >= debut && uintptr_t(f) < fin;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 28 4C 89 81 40 08 00 00 48 89 CE 8A 81 16 0B 00 00 89 C1 80 E1 F7 88 8E 16 0B 00 00 48 85 D2 0F 84", &n));
    g_fois = n;
    if (n != 1 || !g_cible) return false;
    if (!programme(g_cible, g_debut, g_fin)) return false;
    g_vraie = reinterpret_cast<Fn>(g_cible);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&jour);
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
}  // namespace pieces
