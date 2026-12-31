// Ce que le jeu accroche à une pièce d'un véhicule (fumée, lumière, bruit) garde l'emplacement et le numéro de cette pièce, et la recherche à chaque
// image pour se placer. Si la pièce vient d'être échangée, la recherche ne trouve rien, et le jeu suit quand même la réponse : il tombe
// (game+0x735A3E, en essayant des pièces dans le menu). Ici, il reçoit la réponse qu'il sait traiter : « plus de place ».
#pragma once
#include "vehicle_parts.h"

namespace greffe {
using Fn = void(__fastcall*)(uint8_t* place, uint8_t* rate, const uint8_t* entite, uint32_t emplacement, uint32_t piece);
constexpr size_t CHUTE = 0xAE;  // l'instruction qui suit la réponse, dans la fonction
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_total{0}, g_rattrapees{0};

/// Vrai si l'emplacement est là, mais plus la pièce. Tout le reste, le jeu le regarde lui-même.
inline bool perdue(const uint8_t* e, uint32_t emplacement, uint32_t piece) {
    __try {
        const uint8_t* dessin = *reinterpret_cast<const uint8_t* const*>(e + 0x28);
        const uint32_t genre = *reinterpret_cast<const uint32_t*>(e + 0x30);
        if (!dessin || !(0x1C >> (genre & 31) & 1) || *reinterpret_cast<const uint16_t*>(dessin + pieces::ETAT) != 0x10) return false;
        const uint32_t n = *reinterpret_cast<const uint32_t*>(dessin + pieces::NOMBRE);
        const auto groupes = *reinterpret_cast<const uint8_t* const* const*>(dessin + pieces::GROUPES);
        for (uint32_t g = 0; g < n; g++) {
            const uint8_t* groupe = groupes[g];
            if (*reinterpret_cast<const uint32_t*>(groupe) != emplacement) continue;
            const uint32_t m = *reinterpret_cast<const uint32_t*>(groupe + 0x14);
            for (uint32_t k = 0; k < m; k++) {
                const uint8_t* p = *reinterpret_cast<const uint8_t* const*>(groupe + 0x18 + 8 * size_t(k));
                if (*reinterpret_cast<const int32_t*>(p + 0x54) >= 0 && *reinterpret_cast<const uint32_t*>(p + 0x4C) == piece) return false;
            }
            return true;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline int filtre(const EXCEPTION_POINTERS* x) {
    return x->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && x->ExceptionRecord->ExceptionAddress == g_cible + CHUTE ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}
inline void __fastcall chercher(uint8_t* place, uint8_t* rate, const uint8_t* e, uint32_t emplacement, uint32_t piece) {
    g_dedans++, g_passes++;
    bool non = perdue(e, emplacement, piece);
    // Un autre fil peut échanger la pièce entre ce regard et celui du jeu.
    if (!non) __try { g_vraie(place, rate, e, emplacement, piece); } __except (filtre(GetExceptionInformation())) { non = true, g_rattrapees++; }
    if (non) memset(place, 0, 0x40), *rate = 1, g_total++;
    g_dedans--;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("41 57 41 56 41 54 56 57 55 53 48 83 EC 70 C5 78 29 4C 24 60 C5 78 29 44 24 50 C5 F8 29 7C 24 40 C5 F8 29 74 24 30 C5 F8 57 C0 C5 FC 11 41 20 C5 FC 11 01 "
                                                     "49 8B 78 28 48 85 FF 0F 84 ? ? ? ? 41 8B 40 30 48 89 D6 BA 1C 00 00 00 0F A3 C2", &n));
    uint8_t c[6];
    if (n != 1 || !g_cible || !vh::memRead(g_cible + CHUTE - 3, c, sizeof c) || memcmp(c, "\x48\x89\xC3\x48\x8B\x00", 6)) return false;
    g_vraie = reinterpret_cast<Fn>(g_cible);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&chercher);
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
}  // namespace greffe
