// Une pièce accrochée à un os que le véhicule n'a pas.
//
// Pour ses calculs, le jeu dresse la liste des pièces de chaque véhicule et de l'os où chacune tient. Quand il n'en trouve pas,
// une de ses fonctions (MASQUE) se sert quand même du « aucun » (-1) comme d'un numéro et écrit 512 Mo plus loin : plantage. Dans
// une partie normale cela n'arrive pas ; ViceCut, lui, change les pièces d'un véhicule après l'avoir créé, et une pièce peut rester
// sans celle qui la portait (deux plantages, au même endroit d'une prise, à l'arrivée d'un taxi de 137 pièces : vehicle_version.h).
//
// Deux détours : AJOUTER laisse de côté la pièce sans os, comme si elle n'était pas là ; MASQUE, que d'autres fonctions du jeu
// appellent aussi, rend alors « aucun os ». Rien ne change pour les autres pièces.
#pragma once
#include "skeleton.h"

namespace attache {
struct Contexte { void* table; const uint8_t* piece; const uint8_t* objet; const void* garde; };
using AjouterFn = void(__fastcall*)(void*, const uint8_t*, const uint8_t*);
using OsFn = uint32_t(__fastcall*)(const Contexte*);
using MasqueFn = void(__fastcall*)(Contexte*, uint32_t*, uint16_t*, uint8_t);
inline uint8_t *g_ajouter, *g_masque;
inline OsFn g_os;
inline AjouterFn g_vraiAjouter;
inline MasqueFn g_vraiMasque;
inline int g_crochets[2];
inline relais::Reprise g_reprises[2];
inline int g_etat = -1;  // -1 pas encore cherché, 0 introuvable, 1 prêt
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_ecartees{0}, g_appels{0};
inline std::atomic<uint32_t> g_vues[8];  // les premières pièces écartées, pour le journal

inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind || !vh::memRead) return false;
    int n = 0;
    auto p = static_cast<uint8_t*>(relais::chercher(
        "41 57 41 56 41 54 56 57 53 48 81 EC E8 00 00 00 C5 78 29 84 24 D0 00 00 00 C5 F8 29 BC 24 C0 00 00 00 C5 F8 29 B4 24 B0 00 00 00 "
        "4C 8D 74 24 30 48 89 CF 45 31 C9 4C 89 C6 49 89 D7 4C 89 F1 E8 ? ? ? ? 8B 16 48 89 F9 E8 ? ? ? ? 4C 89 F1 48 89 C3 E8 ? ? ? ? "
        "4C 8D 64 24 70 4C 89 F1 89 83 F8 00 00 00 4C 89 E2 E8 ? ? ? ? C4 C1 78 28 04 24 48 8D 53 40 4C 8D 44 24 2E 4C 89 F1 45 31 C9 "
        "C5 F8 29 83 E0 00 00 00 E8", &n));
    if (!p || n != 1) return false;
    auto appelee = [&](size_t ou) { int32_t d; memcpy(&d, p + ou + 1, 4); return p + ou + 5 + d; };
    uint8_t *os = appelee(0x54), *masque = appelee(0x8C), a[24], b[22];
    // « L'os de cette pièce » : garde en +0x18, objet en +0x10. MASQUE commence par lire la même garde.
    static const uint8_t debutOs[]{0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x41, 0x18, 0x48, 0x85, 0xC0, 0x74, 0x0C, 0x8B, 0x80, 0xF8, 0, 0, 0, 0x48, 0x83, 0xC4, 0x30};
    static const uint8_t suiteMasque[]{0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB8, 0, 0, 0, 0x48, 0x8B, 0x41, 0x18, 0x48, 0x89, 0xCB, 0x4C, 0x89, 0xC6};
    if (!vh::memRead(os, a, sizeof a) || memcmp(a, debutOs, sizeof a) || !vh::memRead(masque + 7, b, sizeof b) || memcmp(b, suiteMasque, sizeof b)) return false;
    g_ajouter = p, g_masque = masque, g_os = reinterpret_cast<OsFn>(os), g_etat = 1;
    return true;
}

inline bool sansOs(const Contexte& c) {
    if (g_os(&c) < 1024) return false;  // le masque a 1024 cases
    g_ecartees++;
    uint32_t id = 0;
    memcpy(&id, c.piece, 4);
    for (auto& v : g_vues) {
        uint32_t vide = 0;
        if (v.load() == id || v.compare_exchange_strong(vide, id)) break;
    }
    return true;
}
inline void __fastcall ajouter(void* liste, const uint8_t* objet, const uint8_t* piece) {
    g_dedans++;
    if (!sansOs({nullptr, piece, objet, nullptr})) g_vraiAjouter(liste, objet, piece);
    g_dedans--;
}
inline void __fastcall masque(Contexte* c, uint32_t* cases, uint16_t* premier, uint8_t refaire) {
    g_dedans++;
    g_appels.fetch_add(1, std::memory_order_relaxed);
    if ((!c->garde || refaire) && sansOs({c->table, c->piece, c->objet, nullptr})) memset(cases, 0, 128), *premier = 0xFFFF;
    else g_vraiMasque(c, cases, premier, refaire);
    g_dedans--;
}

/// Fil du script. Vrai quand les deux détours sont en place.
inline bool accrocher(HMODULE m) {
    if (g_crochets[0] > 0 && g_crochets[1] > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    void *cibles[]{g_ajouter, g_masque}, *detours[]{reinterpret_cast<void*>(&ajouter), reinterpret_cast<void*>(&masque)};
    void** vraies[]{reinterpret_cast<void**>(&g_vraiAjouter), reinterpret_cast<void**>(&g_vraiMasque)};
    for (int i = 0; i < 2; i++) {
        if (g_crochets[i] > 0) continue;
        g_crochets[i] = vh::hookInstall(m, cibles[i], detours[i], vraies[i], nullptr, 0);
        if (g_crochets[i] <= 0 && relais::reprendre(cibles[i], detours[i], vraies[i], g_reprises[i])) g_crochets[i] = squelette::REPRIS;
    }
    return g_crochets[0] > 0 && g_crochets[1] > 0;
}
inline bool decrocher() {
    for (int i = 0; i < 2; i++) {
        if (g_crochets[i] > 0 && !relais::rendre(g_reprises[i])) vh::hookRemove(g_crochets[i]);
        g_crochets[i] = 0;
    }
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
/// Pour le journal : combien de pièces écartées, et lesquelles.
inline std::wstring bilan() {
    const long n = g_ecartees.exchange(0);
    std::wstring r = std::to_wstring(n) + L" pièces sans os écartées";
    wchar_t t[16];
    for (auto& v : g_vues)
        if (const uint32_t x = v.exchange(0)) swprintf(t, 16, L" %08x", x), r += t;
    return r;
}
}  // namespace attache
