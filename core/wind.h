// Le vent, tel que l'image s'en sert : cheveux, vêtements, palmes et herbe se balancent sur la carte graphique, d'après lui seul.
//
// Une direction, une force qui monte et descend lentement avec la météo, et deux nappes de rafales de 4000 unités de côté, que le jeu
// fait glisser au-dessus de la carte, dans le sens du vent, de 10 et de 200 par seconde. C'est leur place qui dit si une rafale passe ici à cet instant : sans elle,
// une chevelure couchée par le vent pendant l'enregistrement pendait toute droite à la relecture, et à l'export encore autrement.
// La prise note donc le vent (bloc 44) et la relecture le remet, à chaque image du jeu. Une prise d'avant n'en a pas : le jeu garde le sien.
//
// Où il est se lit dans la fonction qui le fait avancer :
//   vmulss xmm1, xmm6, [vitesse] ; vmovaps xmm0, [direction] ; vmovsd xmm7, […] ; vmovss xmm8, […] ; lea rcx, [nappe] ; lea r8, [rsp+40h]
#pragma once
#include "engine.h"

#include <cmath>
#include <vector>

namespace vent {
#pragma pack(push, 1)
struct Etat { float vers[3], force, large[4], fine[4]; };  // le quatrième nombre d'une nappe : la distance parcourue
#pragma pack(pop)
struct Cle { float t; Etat e; };
constexpr float COTE = 4000;
inline int g_la = -1;              // -1 pas cherché, 0 introuvable
inline float *g_vers, *g_nappes;   // direction et force ; les deux nappes, à huit nombres l'une de l'autre
inline volatile bool g_mis = false;
inline Etat g_avant{};             // celui du jeu, avant le nôtre

inline bool chercher() {
    if (g_la >= 0) return g_la > 0;
    g_la = 0;
    int n = 0;
    auto q = vh::patternFind ? static_cast<uint8_t*>(vh::patternFind("C5 CA 59 0D ? ? ? ? C5 F8 28 05 ? ? ? ? C5 FB 10 3D ? ? ? ? C5 7A 10 05 ? ? ? ? 48 8D 0D ? ? ? ? 4C 8D 44 24 40", &n)) : nullptr;
    if (!q || n != 1) return false;
    int32_t a, b, c;
    memcpy(&a, q + 12, 4), memcpy(&b, q + 35, 4), memcpy(&c, q + 0x73, 4);
    // La seconde nappe est prise à la même fonction, un peu plus loin : si elle n'est pas où on l'attend, le jeu a changé.
    if (q[0x70] != 0x48 || q[0x71] != 0x8D || q[0x72] != 0x0D || q + 0x77 + c != q + 39 + b + 32) return false;
    g_vers = reinterpret_cast<float*>(q + 16 + a), g_nappes = reinterpret_cast<float*>(q + 39 + b);
    return (g_la = 1) > 0;
}
inline bool sain(const Etat& e) {
    const float* v = e.vers;
    for (int i = 0; i < 12; i++) if (!std::isfinite(v[i])) return false;
    for (int i = 0; i < 3; i++) if (std::fabs(e.large[i]) > 2 * COTE || std::fabs(e.fine[i]) > 2 * COTE || std::fabs(v[i]) > 1.01f) return false;
    return e.force >= 0 && e.force < 100;
}
inline bool lire(Etat& e) {
    __try {
        if (g_la <= 0) return false;
        memcpy(e.vers, g_vers, 16), memcpy(e.large, g_nappes, 16), memcpy(e.fine, g_nappes + 8, 16);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_la = 0, false;
    }
    return sain(e);
}
inline void poser(const Etat& e) {
    __try {
        if (g_la > 0) memcpy(g_vers, e.vers, 16), memcpy(g_nappes, e.large, 16), memcpy(g_nappes + 8, e.fine, 16);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_la = 0;
    }
}
/// Entre deux états : une nappe qui sort d'un côté rentre de l'autre, ce n'est pas un grand trajet.
inline float glisser(float a, float b, float k) {
    float d = b - a;
    if (d > COTE / 2) d -= COTE;
    if (d < -COTE / 2) d += COTE;
    return a + d * k;
}
inline Etat a(const std::vector<Cle>& l, float t) {
    auto i = std::upper_bound(l.begin(), l.end(), t, [](float x, const Cle& c) { return x < c.t; });
    if (i == l.begin()) return l.front().e;
    if (i == l.end()) return l.back().e;
    const Cle &x = *(i - 1), &y = *i;
    const float k = y.t > x.t ? (t - x.t) / (y.t - x.t) : 0;
    Etat e = x.e;
    for (int n = 0; n < 4; n++) e.vers[n] += (y.e.vers[n] - x.e.vers[n]) * k;
    for (int n = 0; n < 3; n++) e.large[n] = glisser(x.e.large[n], y.e.large[n], k), e.fine[n] = glisser(x.e.fine[n], y.e.fine[n], k);
    // La distance ne fait que grandir ; si elle recule, le jeu l'a remise à zéro entre les deux.
    for (auto nappe : {&Etat::large, &Etat::fine})
        if (const float d = (y.e.*nappe)[3] - (x.e.*nappe)[3]; d > 0 && d < COTE) (e.*nappe)[3] += d * k;
    return e;
}
/// À chaque image du jeu. Fil du script.
inline void mettre(const std::vector<Cle>& l, float t) {
    if (l.empty() || !chercher()) return;
    if (!g_mis && !lire(g_avant)) return;
    g_mis = true, poser(a(l, t));
}
inline void rendre() {
    if (g_mis) poser(g_avant), g_mis = false;
}
}  // namespace vent
