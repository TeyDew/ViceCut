// Un peu de géométrie commune à la lecture et aux caméras : angles du jeu (radians), repères, et passage de l'un à l'autre.
#pragma once
#include "transforms.h"
#include "vicehook.h"

#include <algorithm>
#include <cmath>

namespace lecture {
inline Vec vec(const float* f) { return {f[0], f[1], f[2], 0}; }
/// Le plus court chemin de A à B, entre -pi et pi.
inline float ecartAngle(float a, float b) {
    float d = std::fmod(b - a, 2 * place::PI);  // le jeu compte en radians
    if (d > place::PI) d -= 2 * place::PI;
    if (d < -place::PI) d += 2 * place::PI;
    return d;
}
inline float melerAngle(float a, float b, float k) { return a + ecartAngle(a, b) * k; }

struct Axes { float m[3][3]; };  // droite, avant et haut, en colonnes
inline Axes axes(const Vec& r) {
    const float cx = std::cos(r.x), sx = std::sin(r.x), cy = std::cos(r.y), sy = std::sin(r.y), cz = std::cos(r.z), sz = std::sin(r.z);
    return {{{cz * cy - sz * sx * sy, -sz * cx, cz * sy + sz * sx * cy}, {sz * cy + cz * sx * sy, cz * cx, sz * sy - cz * sx * cy}, {-cx * sy, sx, cx * cy}}};
}
inline Vec angles(const Axes& a) {
    return {std::asin(std::clamp(a.m[2][1], -1.f, 1.f)), std::atan2(-a.m[2][0], a.m[2][2]), std::atan2(-a.m[0][1], a.m[1][1]), 0};
}
/// Ce qui est en (o, r) dans le monde, vu depuis (vo, vr).
inline void dedans(const Vec& vo, const Vec& vr, const Vec& o, const Vec& r, Vec& p, Vec& u) {
    const Axes v = axes(vr), a = axes(r);
    const float d[3]{o.x - vo.x, o.y - vo.y, o.z - vo.z};
    float q[3]{};
    Axes l{};
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 3; k++) {
            q[i] += v.m[k][i] * d[k];
            for (int j = 0; j < 3; j++) l.m[i][j] += v.m[k][i] * a.m[k][j];
        }
    p = {q[0], q[1], q[2], 0}, u = angles(l);
}
/// Et l'inverse.
inline void dehors(const Vec& vo, const Vec& vr, const Vec& p, const Vec& u, Vec& o, Vec& r) {
    const Axes v = axes(vr), l = axes(u);
    const float d[3]{p.x, p.y, p.z};
    float q[3]{};
    Axes a{};
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 3; k++) {
            q[i] += v.m[i][k] * d[k];
            for (int j = 0; j < 3; j++) a.m[i][j] += v.m[i][k] * l.m[k][j];
        }
    o = {vo.x + q[0], vo.y + q[1], vo.z + q[2], 0}, r = angles(a);
}
}  // namespace lecture
