// Reprendre une fonction du jeu à une ancienne copie du mod.
// ViceHook n'accepte qu'un détour par fonction. Quand une copie remplacée n'a pas pu finir (une création en cours la retenait), elle
// reste en mémoire et garde les siens : la suivante ne pouvait plus poser ni les squelettes ni les bosses. Ici, la nouvelle copie se
// met à sa place dans le relais du détour (le saut de MinHook), et l'y remet en partant.
#pragma once
#include "memory_query.h"
#include "vicehook.h"
#include <string>

namespace relais {
struct Reprise {
    volatile LONG64* saut = nullptr;  // l'adresse où saute le détour
    LONG64 avant = 0;
};
/// Comme patternFind, mais retrouve aussi une fonction déjà détournée : ses cinq premiers octets sont alors un saut.
inline void* chercher(const char* motif, int* n) {
    if (void* p = vh::patternFind(motif, n); p) return p;
    return vh::patternFind((std::string("E9 ? ? ? ?") + (motif + 14)).c_str(), n);
}
/// Vrai si la fonction est tenue par une ancienne copie et passe maintenant par `detour` ; `vraie` reçoit la fonction du jeu.
inline bool reprendre(void* cible, void* detour, void** vraie, Reprise& r) {
    __try {
        auto t = static_cast<uint8_t*>(cible);
        if (!t || t[0] != 0xE9) return false;
        int32_t d;
        memcpy(&d, t + 1, 4);
        uint8_t* s = t + 5 + d;
        static const uint8_t debut[6]{0xFF, 0x25, 0, 0, 0, 0};
        if (memcmp(s, debut, 6)) return false;
        LONG64 qui;
        memcpy(&qui, s + 6, 8);
        if (!memoire::ancienneCopie(reinterpret_cast<void*>(qui))) return false;
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(s, &m, sizeof m) || m.Protect != PAGE_EXECUTE_READWRITE) return false;
        // MinHook range par cases de 64 octets : le début de la fonction du jeu d'abord, puis ce relais.
        uint8_t* debutCase = reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(s) & ~uintptr_t(63));
        if (debutCase == s) return false;
        *vraie = debutCase;
        auto p = reinterpret_cast<volatile LONG64*>(s + 6);
        if (InterlockedCompareExchange64(p, reinterpret_cast<LONG64>(detour), qui) != qui) return false;
        r = {p, qui};
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Rend le relais à l'ancienne copie, qui ne fait plus que passer l'appel au jeu.
inline bool rendre(Reprise& r) {
    if (!r.saut) return false;
    InterlockedExchange64(r.saut, r.avant);
    r = {};
    return true;
}
}  // namespace relais
