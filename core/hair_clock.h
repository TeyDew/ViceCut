// Les cheveux, les chaînes et les vêtements souples des gens, quand le temps s'arrête ou avance par à-coups.
// À chaque image, le jeu donne à chaque personne un pas de temps lissé sur les précédents. Le temps arrêté par ViceCut, ce pas mettait plusieurs images à
// tomber, puis restait presque nul à la reprise pendant que le corps bougeait déjà : ils se ramassaient en boule, puis s'envolaient. Le jeu a pourtant sa
// propre pause : sous un dix-millième de seconde, il ne les calcule pas, et ils restent tels quels, avec leur élan. Autour d'un arrêt, le lissage est donc
// oublié : le vrai pas tombe aussitôt sous ce seuil, et la reprise se fait au vrai pas.
#pragma once
#include "export_clock.h"
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>
#include <cstring>

namespace meches {
constexpr float NUL = 1e-4f;             // en dessous, le jeu ne calcule rien
constexpr float NORMAL = 1.0f / 60;
inline std::atomic<bool> g_arret{false};        // la pause de l'éditeur
inline std::atomic<ULONGLONG> g_sautA{0};       // le dernier saut dans le clip : à l'arrêt, ils retombent un instant sur leur nouvelle pose avant d'être figés
constexpr ULONGLONG RETOMBER = 1200;            // ms

inline bool g_coupe;                     // labo : comme si rien n'était tenu

struct Pas { float donne; bool oublier; };
/// DT : le pas de l'image ; LISSE : le dernier pas lissé de cette personne.
inline Pas decider(float dt, float lisse, float film, bool retombe) {
    if (film >= 0) return {film, true};
    if (retombe) return {NORMAL, true};
    return {dt, dt < NUL || lisse < NUL};
}

using Fn = uintptr_t(__fastcall*)(uint8_t*, void*, float, void*, void*);
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_geles{0}, g_donnes{0}, g_repris{0};  // labo : arrêts, pas donnés à la place de celui du jeu, reprises
inline float* lisse(uint8_t* p) { return reinterpret_cast<float*>(p + 0x1EC); }
/// Ce que le jeu sait du mouvement de la personne : ses vitesses (+0x148 à +0x177, +0x1B4), et si elle vient de faire un à-coup (+0x205, bit 1). D'une image à
/// l'autre sans temps, il en tirait une accélération énorme, la prenait pour un à-coup et remettait ses vitesses à zéro : à la reprise, les cheveux partaient
/// de l'arrêt sur un corps en pleine course. Un arrêt n'y change donc rien.
struct Elan {
    uint8_t tours[0x30], va[0xC], coup;
    float pas;
    explicit Elan(const uint8_t* p) : coup(p[0x205] & 2), pas(*reinterpret_cast<const float*>(p + 0x1EC)) { memcpy(tours, p + 0x148, sizeof tours), memcpy(va, p + 0x1B4, sizeof va); }
    void rendre(uint8_t* p) const {
        memcpy(p + 0x148, tours, sizeof tours), memcpy(p + 0x1B4, va, sizeof va);
        p[0x205] = uint8_t((p[0x205] & ~2) | coup), *lisse(p) = pas;
    }
};
/// Export : ce que cette personne a vécu depuis son dernier calcul. Une image du film en fait douze du jeu, qui n'anime au loin qu'une image sur deux, trois ou
/// six : celle où le corps avance pouvait ne jamais être la sienne.
struct Vu { std::atomic<const void*> qui{nullptr}; double vecu = 0; };
inline Vu g_vus[4096];
inline float vecu(const void* p, float ici, double total) {
    const size_t k = (reinterpret_cast<uintptr_t>(p) >> 4) * 11400714819323198485u >> 52;
    for (size_t i = 0; i < 64; i++) {
        Vu& v = g_vus[(k + i) % std::size(g_vus)];
        const void* q = nullptr;
        if (v.qui.compare_exchange_strong(q, p)) return v.vecu = total, ici;
        if (q != p) continue;
        const double d = total - std::exchange(v.vecu, total);
        return d > 0.25 ? ici : std::max(ici, std::min(float(d), 0.05f));
    }
    return ici;
}
/// Par personne et par image du jeu, avant le calcul.
inline uintptr_t __fastcall passe(uint8_t* p, void* b, float dt, void* d, void* e) {
    g_dedans++;
    const float film = cadence::g_tenus ? float(cadence::g_corps) : -1;
    const Pas x = g_coupe ? Pas{dt, false} : decider(dt, *lisse(p), film >= 0 ? vecu(p, film, cadence::g_corpsVecu) : -1, g_arret && GetTickCount64() - g_sautA < RETOMBER);
    const Elan elan(p);
    if (x.oublier) {
        (x.donne < NUL ? g_geles : x.donne == dt ? g_repris : g_donnes)++;
        *lisse(p) = 0;
    }
    const uintptr_t r = g_vraie(p, b, x.donne, d, e);
    if (x.oublier && x.donne < NUL) elan.rendre(p);
    g_dedans--;
    return r;
}
inline bool pret() {
    static int etat = -1;
    if (etat >= 0) return etat == 1;
    etat = 0;
    int n = 0;
    // Le lissage lui-même, à 0x2D1 du début : le dernier pas lissé (+0x1EC) n'est suivi que s'il n'est pas nul.
    uint8_t* q = static_cast<uint8_t*>(relais::chercher("C5 FA 10 B7 EC 01 00 00 4C 8B 84 24 F0 02 00 00 C5 78 29 F1 C5 F8 2E 35 ? ? ? ? 0F 86", &n));
    static const uint8_t pas[]{0x48, 0x89, 0xCF, 0x8B, 0x89, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x89, 0xD3, 0xC5, 0x78, 0x28, 0xCA};
    uint8_t x[0x80];
    if (n != 1 || !q || !vh::memRead || !vh::memRead(q - 0x2D1, x, sizeof x) || (x[0] != 0x41 && x[0] != 0xE9 && x[0] != 0xFF) || memcmp(x + 0x6D, pas, sizeof pas)) return false;
    g_cible = q - 0x2D1, g_vraie = reinterpret_cast<Fn>(g_cible);
    return etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&passe);
    auto vraie = reinterpret_cast<void**>(&g_vraie);
    g_crochet = vh::hookInstall(m, g_cible, detour, vraie, nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_cible, detour, vraie, g_reprise)) g_crochet = squelette::REPRIS;
    return cadence::g_tenable = g_crochet > 0;
}
inline bool decrocher() {
    cadence::g_tenable = false;
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
}  // namespace meches
