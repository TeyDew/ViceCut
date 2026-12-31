// Le HUD du jeu (carte, argent, armes, aides) : une seule fonction du jeu le dessine, quatre fois par image. Tant que
// l'éditeur est ouvert, elle ne fait rien, sauf pour les messages du système, qui doivent toujours se voir.
#pragma once
#include "vicehook.h"

#include <intrin.h>

#include <atomic>
#include <string>
#include <vector>

namespace hud {
using DessinFn = uint64_t(__fastcall*)(void**, void*, void*, void*);
inline DessinFn g_vraie;
inline int g_crochet;
inline std::atomic<bool> g_cache{false};
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_sautes{0};

inline uint64_t __fastcall dessin(void** a, void* b, void* c, void* d) {
    g_dedans++;
    uint64_t r = 0;
    // a[1] est le tri des éléments à dessiner ; celui du système est « mov al, [rdx+11h] ; ret ».
    const bool systeme = a && a[1] && *static_cast<const uint32_t*>(a[1]) == 0xC311428A;
    if (g_cache.load(std::memory_order_relaxed) && !systeme) g_sautes++;
    else r = g_vraie(a, b, c, d);
    g_dedans--;
    return r;
}
/// Depuis le script. Le crochet n'est posé qu'au premier besoin.
inline void cacher(HMODULE m, bool oui) {
    g_cache = oui;
    if (!oui || g_crochet || !vh::hookInstall || !vh::hookRemove || !vh::patternFind) return;
    g_crochet = -1;
    int n = 0;
    void* p = vh::patternFind("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 28 44 8B 35 ? ? ? ? 4C 8D 3D ? ? ? ? 43 8B 04 B7 85 C0 0F 8E ? ? ? ? "
                              "48 8D 15 ? ? ? ? 48 89 CE 45 31 E4 4C 8D 2D", &n);
    if (!p || n != 1) return;
    const int id = vh::hookInstall(m, p, reinterpret_cast<void*>(&dessin), reinterpret_cast<void**>(&g_vraie), nullptr, 0);
    if (id > 0) g_crochet = id;
}
// Le HUD a une autre moitié : des effets posés sur toute l'image (dégradé jaune dans un coin quand l'honneur change, voile rouge,
// lueurs de la police, etc.), les mêmes « piles » que les filtres du mode photo. Le jeu les demande toutes par une seule fonction.
// Éditeur ouvert, il n'en part plus aucune que ViceCut n'ait demandée ; celles qui jouaient déjà sont ramenées à rien, puis rendues.
using PileFn = void(__fastcall*)(uint32_t, uint32_t, uint32_t, float, uint8_t);
inline PileFn g_vraiePile;
inline int g_crochetPile;
inline std::atomic<DWORD> g_nous{0};  // le fil où ViceCut est en train d'en demander une
struct Vue { std::atomic<uint32_t> pile{0}; std::atomic<int> retenues{0}; std::atomic<void*> qui{nullptr}; };
inline Vue g_vues[128];  // celles que le jeu a demandées depuis le début
struct Nous { Nous() { g_nous = GetCurrentThreadId(); } ~Nous() { g_nous = 0; } };

inline void __fastcall pile(uint32_t h, uint32_t b, uint32_t c, float d, uint8_t e) {
    g_dedans++;
    if (g_nous.load(std::memory_order_relaxed) == GetCurrentThreadId()) g_vraiePile(h, b, c, d, e);
    else {
        const bool retenir = g_cache.load(std::memory_order_relaxed);
        for (Vue& v : g_vues) {
            uint32_t rien = 0;
            if (v.pile != h && !v.pile.compare_exchange_strong(rien, h) && rien != h) continue;
            if (retenir) v.retenues++, v.qui = _ReturnAddress();
            break;
        }
        if (!retenir) g_vraiePile(h, b, c, d, e);
    }
    g_dedans--;
}
/// Depuis le script, dès le début : il faut savoir ce qui joue déjà quand l'éditeur s'ouvre.
inline bool accrocherPiles(HMODULE m) {
    if (g_crochetPile || !vh::hookInstall || !vh::hookRemove || !vh::patternFind) return g_crochetPile > 0;
    g_crochetPile = -1;
    int n = 0;
    void* p = vh::patternFind("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 C5 F8 29 74 24 60 C5 F8 28 F3 44 89 C5 89 D3 89 CF E8 ? ? ? ? "
                              "48 85 C0 0F 84 ? ? ? ? 48 8B 00 8A 88 28 01 00 00", &n);
    if (!p || n != 1) return false;
    const int id = vh::hookInstall(m, p, reinterpret_cast<void*>(&pile), reinterpret_cast<void**>(&g_vraiePile), nullptr, 0);
    if (id > 0) g_crochetPile = id;
    return id > 0;
}
/// À chaque passage du script.
inline std::vector<uint32_t> g_eteintes;
inline void eteindre(bool oui) {
    static bool avant = false;
    if (oui && !avant)
        for (Vue& v : g_vues) if (v.pile && vh::appel<bool>(jeu::ANIMPOSTFX_IS_PLAYING, uint32_t(v.pile))) g_eteintes.push_back(v.pile);
    if (oui) for (uint32_t h : g_eteintes) vh::appel(jeu::ANIMPOSTFX_SET_STRENGTH, h, 0.0f);
    if (!oui && avant) {
        for (uint32_t h : g_eteintes) if (vh::appel<bool>(jeu::ANIMPOSTFX_IS_PLAYING, h)) vh::appel(jeu::ANIMPOSTFX_SET_STRENGTH, h, 1.0f);
        g_eteintes.clear();
    }
    avant = oui;
}
/// Ce qui a été retenu depuis la dernière fois, pour le journal : « empreinte ×fois depuis game+adresse ».
inline std::wstring retenues() {
    std::wstring r;
    size_t t = 0;
    const char* base = vh::getGameImage ? static_cast<const char*>(vh::getGameImage(&t)) : nullptr;
    for (Vue& v : g_vues)
        if (const int n = v.retenues.exchange(0)) {
            wchar_t x[80];
            swprintf_s(x, L"%s%x ×%d depuis game+%llx", r.empty() ? L"" : L", ", uint32_t(v.pile), n, (unsigned long long)(static_cast<const char*>(v.qui.load()) - base));
            r += x;
        }
    return r;
}

/// Rend les fonctions au jeu. Vrai quand plus personne n'est dans notre code.
inline bool decrocher() {
    g_cache = false;
    if (g_crochetPile > 0) vh::hookRemove(g_crochetPile);
    if (g_crochetPile > 0 && g_crochet <= 0) {
        for (int i = 0; i < 200 && g_dedans; i++) Sleep(5);
        Sleep(30);
    }
    g_crochetPile = 0;
    if (g_crochet <= 0) return !g_dedans;
    vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 200 && g_dedans; i++) Sleep(5);
    Sleep(30);
    return !g_dedans;
}
}  // namespace hud
