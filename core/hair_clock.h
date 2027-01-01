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

/// Une autre heure choisie à l'arrêt : l'œil du jeu s'y fait à l'horloge du jeu, presque arrêtée elle aussi, et l'écran restait blanc. Elle reprend un instant le
/// peu de marche qu'elle a d'habitude au ralenti (calmer, export_clock.h) ; eux n'en voient rien.
inline std::atomic<ULONGLONG> g_oeilJusque{0};
inline bool eblouis(ULONGLONG ici) { return g_arret && ici < g_oeilJusque; }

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
    uint8_t tours[0x30], va[0xC], coup, repere[0x40], place[0x10];
    float pas;
    explicit Elan(const uint8_t* p) : coup(p[0x205] & 2), pas(*reinterpret_cast<const float*>(p + 0x1EC)) { memcpy(tours, p + 0x148, sizeof tours), memcpy(va, p + 0x1B4, sizeof va), memcpy(repere, p + 0x20, sizeof repere), memcpy(place, p + 0x1C0, sizeof place); }
    /// VOYAGE : elle avance pendant l'arrêt. Le prochain calcul doit partir de là où elle était au dernier, sinon il la croit presque immobile.
    void rendre(uint8_t* p, bool voyage) const {
        memcpy(p + 0x148, tours, sizeof tours), memcpy(p + 0x1B4, va, sizeof va);
        p[0x205] = uint8_t((p[0x205] & ~2) | coup), *lisse(p) = pas;
        if (voyage) memcpy(p + 0x20, repere, sizeof repere), memcpy(p + 0x1C0, place, sizeof place);
    }
};
/// Ce qu'on retient de chaque personne tant que l'éditeur tient le monde. VECU : où en était le film à son dernier calcul. Une image du film en fait douze du
/// jeu, qui n'anime au loin qu'une image sur deux, trois ou six : celle où le corps avance pouvait ne jamais être la sienne.
/// POSE : calculs qu'il reste à faire, au pas normal, même le temps arrêté : quelqu'un qui apparaît, ou que le clip vient de déplacer, a les cheveux en position
/// de départ, et figés ainsi ils ne retombaient qu'une fois le film reparti.
struct Vu { std::atomic<const void*> qui{nullptr}; uint32_t image = 0; double vecu = 0; ULONGLONG saut = 0; int pose = 0; };
inline Vu g_vus[4096];
inline std::atomic<bool> g_editeur{false};     // l'éditeur tient le monde
constexpr int POSER = 24;                      // calculs
constexpr int32_t ABSENT = 24, OUBLIE = 600;   // images du jeu
inline Vu* trouver(const void* p, double total) {
    const size_t k = (reinterpret_cast<uintptr_t>(p) >> 4) * 11400714819323198485u >> 52;
    const uint32_t ici = squelette::g_image;
    Vu* v = nullptr;
    const void* q = nullptr;
    for (size_t i = 0; i < 64; i++) {
        Vu& x = g_vus[(k + i) % std::size(g_vus)];
        const void* la = x.qui;
        if (la == p) {
            // À l'export, deux images du film en font déjà vingt-quatre du jeu : quelqu'un caché un instant par un poteau garde son élan.
            const bool parti = int32_t(ici - std::exchange(x.image, ici)) > ABSENT;
            if (cadence::g_tenus ? total - x.vecu > 0.25 : parti) x.pose = POSER, x.vecu = total;
            return &x;
        }
        if (!v && (!la || int32_t(ici - x.image) > OUBLIE)) v = &x, q = la;
        if (!la) break;
    }
    if (!v || !v->qui.compare_exchange_strong(q, p)) return nullptr;
    v->image = ici, v->vecu = total, v->saut = g_sautA, v->pose = POSER;
    return v;
}
inline float vecu(Vu& v, float ici, double total) {
    const double d = total - std::exchange(v.vecu, total);
    return d > 0.25 ? ici : std::max(ici, std::min(float(d), 0.05f));
}
/// Par personne et par image du jeu, avant le calcul.
inline uintptr_t __fastcall passe(uint8_t* p, void* b, float dt, void* d, void* e) {
    g_dedans++;
    if (!g_coupe && eblouis(GetTickCount64())) dt = 0;
    const double total = cadence::g_corpsVecu;
    Vu* v = !g_coupe && (g_editeur || cadence::g_tenus) ? trouver(p, total) : nullptr;
    float film = cadence::g_tenus ? float(cadence::g_corps) : -1;
    if (film >= 0 && v) film = vecu(*v, film, total);
    Pas x = g_coupe ? Pas{dt, false} : decider(dt, *lisse(p), film, g_arret && GetTickCount64() - g_sautA < RETOMBER);
    if (v) {
        if (const ULONGLONG s = g_sautA; std::exchange(v->saut, s) != s) v->pose = POSER;
        if (x.donne < NUL && v->pose > 0) x = {NORMAL, true};
        if (x.donne >= NUL && v->pose > 0) v->pose--;
    }
    const Elan elan(p);
    if (x.oublier) {
        (x.donne < NUL ? g_geles : x.donne == dt ? g_repris : g_donnes)++;
        *lisse(p) = 0;
    }
    const uintptr_t r = g_vraie(p, b, x.donne, d, e);
    if (x.oublier && x.donne < NUL) elan.rendre(p, cadence::g_voyage);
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
