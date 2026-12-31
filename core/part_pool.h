// Quand le jeu ajoute un morceau à une entité (un sac, un accessoire, une pièce chargée après coup), elle prend une place dans une réserve de 150, commune à
// tout le jeu, et la rend une fois le morceau posé. À la 151e, il s'arrête volontairement (éditeur ouvert et clip à l'arrêt) : une relecture
// refait des centaines de passants et de voitures en peu de temps. Ici, une réserve de 8 192 places prend la sienne, d'un seul échange de pointeur, à un moment
// où aucune place n'est prise. Elle reste au jeu quand ViceCut s'en va ou se recharge : quelqu'un peut encore y tenir une place.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace reserves {
struct Reserve {
    uint8_t* places;
    uint32_t pas, combien;
    volatile uint32_t prises;
    uint32_t vide;
    void* naissance;
    volatile uint64_t libre;  // la première place libre, et un numéro qui change à chaque fois au-dessus
    uint32_t* suite;          // pour chaque place : la libre suivante (17 bits), et combien de fois elle a servi
    uint32_t masque, fin;
};
static_assert(sizeof(Reserve) == 0x38 && offsetof(Reserve, prises) == 0x10 && offsetof(Reserve, libre) == 0x20 && offsetof(Reserve, suite) == 0x28 && offsetof(Reserve, masque) == 0x30);
constexpr uint32_t PAS = 0x810, PLACES = 8192, AUCUNE = 0x1FFFE, MASQUE = 0x1FFFF, ORIGINE = 150;

using Fn = void(__fastcall*)(void*);
inline Reserve* volatile* g_ou;  // où le jeu garde la sienne
inline Fn g_vraie;               // la fin du jeu, qui rend la réserve à sa façon : la nôtre ne lui appartient pas
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;  // 0 : introuvable ; 1 : trouvée ; 2 : agrandie
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline uint32_t g_pic = 0;  // le plus de places prises en même temps depuis le dernier clip

inline bool saine(const Reserve* r, uint32_t n) { return r && r->places && r->suite && r->pas == PAS && r->combien == n && !r->naissance && r->masque == MASQUE; }
inline Reserve* faire() {
    const size_t tete = 0x1000, suite = PLACES * 4;
    auto m = static_cast<uint8_t*>(VirtualAlloc(nullptr, tete + suite + size_t(PLACES) * PAS, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));  // à zéro, prise pour de bon à l'usage
    if (!m) return nullptr;
    auto r = reinterpret_cast<Reserve*>(m);
    r->suite = reinterpret_cast<uint32_t*>(m + tete), r->places = m + tete + suite;
    r->pas = PAS, r->combien = PLACES, r->masque = MASQUE;
    for (uint32_t i = 0; i < PLACES; i++) r->suite[i] = i + 1 < PLACES ? i + 1 : AUCUNE;
    return r;
}
/// Vrai si la grande réserve est en place. Rien n'est tenté tant qu'une place de l'ancienne est prise : elle doit lui revenir.
inline bool echanger(Reserve* volatile* ou) {
    static Reserve* neuve;
    __try {
        Reserve* r = *ou;
        if (saine(r, PLACES)) return true;  // une copie précédente du mod l'a déjà fait
        if (!saine(r, ORIGINE) || r->prises) return false;
        if (!neuve && !(neuve = faire())) return false;
        if (InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(ou), neuve, r) != r) return false;
        for (int i = 0; i < 2000 && !r->prises; i++) YieldProcessor();
        if (r->prises && !neuve->prises) {  // quelqu'un se servait au même instant : on lui laisse l'ancienne, ce sera pour plus tard
            InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(ou), r, neuve);
            return false;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline void __fastcall fermeture(void* a) {
    g_dedans++;
    __try {
        if (g_ou && saine(*g_ou, PLACES)) *g_ou = nullptr;  // le jeu passe alors son chemin
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_vraie(a);
    g_dedans--;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat > 0;
    g_etat = 0;
    if (!vh::patternFind || !vh::memRead) return false;
    int n = 0;
    auto p = static_cast<uint8_t*>(vh::patternFind("41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC 58 04 00 00 48 89 CE 45 89 C7 48 89 D7 44 8B 42 20 8B 89 04 03 00 00", &n));
    uint8_t c[7];
    if (!p || n != 1 || !vh::memRead(p + 0xC0, c, sizeof c) || memcmp(c, "\x48\x8B\x0D", 3)) return false;
    int32_t d;
    memcpy(&d, c + 3, 4);
    g_ou = reinterpret_cast<Reserve* volatile*>(p + 0xC7 + d);
    return g_etat = 1, true;
}
/// Fil du script, à chaque passage.
inline void tic() {
    if (g_etat < 1) return;
    __try {
        if (g_etat == 1 && echanger(g_ou)) g_etat = 2;
        if (const Reserve* r = *g_ou; r && r->prises > g_pic && r->prises <= r->combien) g_pic = r->prises;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_etat = 0; }
}
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("41 56 56 57 53 48 83 EC 28 8B 81 D4 00 00 00 48 89 CE 85 C0 75 68 E8 ? ? ? ? E8 ? ? ? ? 48 8B 0D", &n));
    if (n != 1 || !g_cible) return false;
    g_vraie = reinterpret_cast<Fn>(g_cible);
    auto detour = reinterpret_cast<void*>(&fermeture);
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
}  // namespace reserves
