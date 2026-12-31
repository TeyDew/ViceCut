// Ce à quoi une caméra est accrochée et ce qu'elle regarde (cameras.h), hors du jeu : une voiture qui roule et tourne, un piéton qui marche.
#include "../core/cameras.h"
#if __has_include("tmp/vieux/cameras_vieux.h")
#include "tmp/vieux/cameras_vieux.h"
#define VIEILLES 1
#endif
int rates = 0;
void verifier(bool oui, const char* quoi, double v = 0) { printf("%s %s (%.6f)\n", oui ? "bien " : "RATÉ ", quoi, v); rates += !oui; }
bool ou(int i, float x, Vec& o, Vec& r) {
    if (i == 0) return o = {30 * std::sin(x * 0.4f), 12 * x, 2 + 0.3f * x, 0}, r = {0.05f, 0.1f * std::sin(x), 0.3f * std::sin(x * 0.7f), 0}, true;
    if (i == 1) return o = {20 - x, 40 + 1.5f * x, 1, 0}, r = {0, 0, 1, 0}, true;
    return false;
}
/// De combien T est loin du milieu de l'image de V, en degrés.
float aCoteDe(const cameras::Vue& v, const Vec& t) {
    const auto a = cameras::axes(v.r);
    const float x = t.x - v.p.x, y = t.y - v.p.y, z = t.z - v.p.z, n = std::sqrt(x * x + y * y + z * z);
    return std::acos(std::clamp((x * a.m[0][1] + y * a.m[1][1] + z * a.m[2][1]) / n, -1.f, 1.f)) * 57.29578f;
}
int main() {
    SetConsoleOutputCP(65001);
    const cameras::Monde m{ou, [](int i) { return i ? 0.45f : 0.3f; }};
    // Posée à 2 s de la prise, à côté de la voiture, tournée n'importe où.
    Vec o, r;
    ou(0, 2, o, r);
    char pt[200], plan[600];
    auto film = [&](char genre, int sujet, const char* plus, float tourne = 0.35f, float rz = 2.9f) {
        snprintf(pt, sizeof pt, "/0,0,2,2,%f,%f,%f,0.1,0,%f,50,8", o.x + 3, o.y - 4, o.z + 1.5f, rz);
        snprintf(plan, sizeof plan, "0 2 8 %c,0,6,2,8,%d,0,0.1,0,%f,1,1,1,2.8%s%s", genre, sujet, tourne, pt, plus);
        auto c = cameras::lire(plan).plans.at(0);
        return cameras::preparer(c, m), c;
    };
    auto pire = [&](const cameras::Plan& c, auto&& mesure) { float p = 0; for (int i = 0; i <= 600; i++) p = std::max(p, float(mesure(cameras::voir(c, i / 100.f, 2 + i / 100.f, m), 2 + i / 100.f))); return p; };
    auto cible = [&](int i, float x) { Vec q, u; ou(i, x, q, u); return q.z += i ? 0.45f : 0.3f, q; };
    for (const char g : {'f', 'p', 'o'}) {
        const auto seule = film(g, 0, ""), deux = film(g, 0, "/v1");
        verifier(deux.mire && pire(deux, [&](auto v, float x) { return aCoteDe(v, cible(1, x)); }) < 0.6f, "accrochée à la voiture, elle garde le piéton au milieu", pire(deux, [&](auto v, float x) { return aCoteDe(v, cible(1, x)); }));
        float d = 0;
        for (int i = 0; i <= 600; i++) { const auto a = cameras::voir(seule, i / 100.f, 2 + i / 100.f, m), b = cameras::voir(deux, i / 100.f, 2 + i / 100.f, m); d = std::max({d, std::fabs(a.p.x - b.p.x), std::fabs(a.p.y - b.p.y), std::fabs(a.p.z - b.p.z)}); }
        verifier(d == 0, "et reste au même endroit que si elle regardait ailleurs", d);
        const auto v = cameras::voir(deux, 3, 5, m);
        const Vec t = cible(1, 5);
        verifier(std::fabs(v.map - std::sqrt((t.x - v.p.x) * (t.x - v.p.x) + (t.y - v.p.y) * (t.y - v.p.y) + (t.z - v.p.z) * (t.z - v.p.z))) < 0.3f, "la mise au point est sur ce qu'elle regarde", v.map);
    }
    // Autour d'un endroit fixe : toujours à la même distance, et le garde au milieu, quoi que fasse la voiture.
    char endroit[80];
    snprintf(endroit, sizeof endroit, "/c%f,%f,%f", o.x, o.y, o.z);
    for (const int sujet : {-1, 0}) {
        const auto c = film('o', sujet, endroit);
        const Vec k{o.x, o.y, o.z, 0};
        verifier(!c.seul && pire(c, [&](auto v, float) { return aCoteDe(v, k); }) < 0.05f, "orbite sans sujet : l'endroit reste au milieu", pire(c, [&](auto v, float) { return aCoteDe(v, k); }));
        verifier(pire(c, [&](auto v, float) { return std::fabs(std::hypot(v.p.x - k.x, v.p.y - k.y) - 5); }) < 1e-3f, "et à la même distance");
        const auto v = cameras::voir(c, 0, 2, m), w = cameras::voir(c, 2, 4, m);
        verifier(std::fabs(cameras::ecartAngle(std::atan2(v.p.y - k.y, v.p.x - k.x), std::atan2(w.p.y - k.y, w.p.x - k.x)) - 0.7f) < 1e-3f, "elle a tourné de deux secondes");
    }
    // Un cadrage choisi (le piéton un peu à gauche) est gardé.
    {
        Vec t = cible(1, 2);
        const Vec p{o.x + 3, o.y - 4, o.z + 1.5f, 0}, vers = cameras::viser(p, t);
        const auto c = film('f', 0, "/v1", 0, vers.z + 0.2f);
        const float a0 = aCoteDe(cameras::voir(c, 0, 2, m), t), a1 = aCoteDe(cameras::voir(c, 5, 7, m), cible(1, 7));
        verifier(a0 > 8 && std::fabs(a0 - a1) < 1.5f, "la place du piéton dans l'image est gardée", a0 - a1);
    }
    // Ce qui n'est pas dans la prise ne change rien.
    {
        const auto a = film('f', 0, ""), b = film('f', 0, "/v9"), c = film('f', 9, "/v1");
        const auto v = cameras::voir(a, 3, 5, m), w = cameras::voir(b, 3, 5, m);
        verifier(v.p.x == w.p.x && v.r.z == w.r.z && !b.mire, "un regard perdu : comme avant");
        verifier(c.seul && c.mire && aCoteDe(cameras::voir(c, 3, 5, m), cible(1, 5)) < 0.6f, "une attache perdue : elle reste sur place et regarde quand même");
    }
// Un autre regard à partir d'un point (« /r »), tourné en douceur, d'un coup, puis droit devant de nouveau.
    {
        auto deux = [&](char genre, const char* un, const char* second, const char* tiers, float rz3 = 2.6f) {
            char l[1200];
            snprintf(l, sizeof l, "0 2 8 %c,0,6,2,8,%d,0,0.1,0,0.35,1,1,1,2.8/0,0,2,2,%f,%f,%f,0.1,0,2.9,50,8%s/2,2,4,4,%f,%f,%f,0.1,0,2.7,50,8%s/4,4,6,6,%f,%f,%f,0.1,0,%f,50,8%s", genre, genre == 'l' ? -1 : 0,
                o.x + 3, o.y - 4, o.z + 1.5f, un, o.x + 3, o.y - 3, o.z + 1.5f, second, o.x + 4, o.y - 2, o.z + 1.5f, rz3, tiers);
            auto c = cameras::lire(l).plans.at(0);
            return cameras::preparer(c, m), c;
        };
        auto entre = [&](const cameras::Plan& c, float a, float b, auto&& f) { float p = 0; for (float u = a; u <= b; u += 0.01f) p = std::max(p, float(f(cameras::voir(c, u, 2 + u, m), u))); return p; };
        auto angle = [](const cameras::Vue& a, const cameras::Vue& b) { return std::fabs(cameras::ecartAngle(a.r.x, b.r.x)) + std::fabs(cameras::ecartAngle(a.r.y, b.r.y)) + std::fabs(cameras::ecartAngle(a.r.z, b.r.z)); };
        for (const char g : {'l', 'f', 'p', 'r', 'o'}) {
            printf("  -- genre %c\n", g);
            const auto sans = deux(g, "", "", ""), avec = deux(g, "", "/r1,1", ""), sec = deux(g, "", "/r1,0", ""), retour = deux(g, "", "/r1,1", "/r-1,1");
            auto comme = [&](const cameras::Plan& c) { return [&](auto v, float u) { return angle(v, cameras::voir(sans, u, 2 + u, m)); }; };
            auto surLui = [&](auto v, float u) { return aCoteDe(v, cible(1, 2 + u)); };
            verifier(entre(avec, 0, 2, comme(avec)) == 0, "avant le point, rien ne change", entre(avec, 0, 2, comme(avec)));
            verifier(entre(avec, 3.001f, 6, surLui) < 0.6f, "une seconde après, elle le garde au milieu", entre(avec, 3.001f, 6, surLui));
            verifier(entre(sec, 2.001f, 6, surLui) < 0.6f, "d'un coup, tout de suite", entre(sec, 2.001f, 6, surLui));
            float saut = 0;
            for (float u = 0.01f; u <= 6; u += 0.01f) saut = std::max(saut, angle(cameras::voir(avec, u, 2 + u, m), cameras::voir(avec, u - 0.01f, 1.99f + u, m)));
            verifier(saut < 0.12f, "elle s'y tourne sans saut (radians en un centième de seconde)", saut);
            verifier(entre(avec, 0, 6, [&](auto v, float u) { const auto w = cameras::voir(sans, u, 2 + u, m); return std::fabs(v.p.x - w.p.x) + std::fabs(v.p.y - w.p.y) + std::fabs(v.p.z - w.p.z); }) == 0, "sa trajectoire est la même");
            verifier(entre(avec, 3.01f, 6, [&](auto v, float u) { const Vec t = cible(1, 2 + u); return std::fabs(v.map - std::sqrt((t.x - v.p.x) * (t.x - v.p.x) + (t.y - v.p.y) * (t.y - v.p.y) + (t.z - v.p.z) * (t.z - v.p.z))); }) < 0.3f, "la mise au point y va aussi");
            if (g == 'l' || g == 'f' || g == 'p') verifier(entre(retour, 5.01f, 6, comme(retour)) < 1e-4f, "puis droit devant, comme si de rien n'était", entre(retour, 5.01f, 6, comme(retour)));
            // Un point posé pendant ce regard garde son cadrage : ici, le piéton un peu sur le côté.
            const Vec k3 = cible(1, 6);
            const float rz = cameras::viser({o.x + 4, o.y - 2, o.z + 1.5f, 0}, k3).z + 0.2f;
            char l[700];
            for (const char* k : {"/k", ""}) {
                snprintf(l, sizeof l, "0 2 8 %c,0,6,2,8,%d,0,0,0,0,1,1,1,2.8/0,0,2,2,%f,%f,%f,0.1,0,2.9,50,8/2,2,4,4,%f,%f,%f,0.1,0,2.7,50,8/r1,1/4,4,6,6,%f,%f,%f,%f,0,%f,50,8%s", g, g == 'l' ? -1 : 0, o.x + 3, o.y - 4, o.z + 1.5f, o.x + 3, o.y - 3, o.z + 1.5f,
                    o.x + 4, o.y - 2, o.z + 1.5f, cameras::viser({o.x + 4, o.y - 2, o.z + 1.5f, 0}, k3).x, rz, k);
                auto c = cameras::lire(l).plans.at(0);
                cameras::preparer(c, m);
                const float d = aCoteDe(cameras::voir(c, 5, 7, m), cible(1, 7));
                verifier(*k ? d > 8 && d < 12 : d < 0.1f, *k ? "un cadrage choisi pendant ce regard est gardé (degrés)" : "posé avant ce regard, il n'en est pas un", d);
            }
        }
        // La cible passe juste derrière la caméra pendant qu'elle tourne.
        const cameras::Monde n{[](int i, float x, Vec& q, Vec& s) { if (i) return false; return q = {(x - 4.5f) * 8, -3, 0, 0}, s = {}, true; }, [](int) { return 0.f; }};
        auto c = cameras::lire("0 2 8 l,0,6,2,8,-1,0,0.1,0,0,0,0,1,2.8/0,0,2,2,0,0,0,0,0,0,50,8/2,2,4,4,0,0,0,0,0,0,50,8/r0,1").plans.at(0);
        cameras::preparer(c, n);
        float saut = 0;
        for (float u = 0.01f; u <= 6; u += 0.01f) saut = std::max(saut, angle(cameras::voir(c, u, 2 + u, n), cameras::voir(c, u - 0.01f, 1.99f + u, n)));
        verifier(saut < 0.15f, "il passe derrière elle pendant qu'elle tourne : pas de volte-face", saut);
    }
#ifdef VIEILLES
    float ecart = 0;
    const vieilles::Monde n{m.ou, m.haut};
    for (const char g : {'l', 'f', 'p', 'r', 'o'}) for (const int suit : {0, 1, 2}) for (const float rz : {2.9f, 0.6f}) {
        snprintf(plan, sizeof plan, "0 2 8 %c,0,6,2,8,0,%d,0.4,0.3,0.35,1,1,1,2.8/0,0,2,2,%f,%f,%f,0.1,0.2,%f,50,8/4,4,6,6,30,60,5,0,0,%f,30,4/s1,1,0.5", g, suit, o.x + 3, o.y - 4, o.z + 1.5f, rz, rz + 1);
        auto a = cameras::lire(plan).plans.at(0);
        auto b = vieilles::lire(plan).plans.at(0);
        cameras::preparer(a, m), vieilles::preparer(b, n);
        for (int i = 0; i <= 1200; i++) {
            const auto v = cameras::voir(a, i / 200.f, 2 + i / 200.f, m);
            const auto w = vieilles::voir(b, i / 200.f, 2 + i / 200.f, n);
            ecart = std::max({ecart, std::fabs(v.p.x - w.p.x), std::fabs(v.p.y - w.p.y), std::fabs(v.p.z - w.p.z), std::fabs(v.r.x - w.r.x), std::fabs(v.r.y - w.r.y), std::fabs(v.r.z - w.r.z), std::fabs(v.map - w.map), std::fabs(v.champ - w.champ)});
        }
    }
    verifier(ecart == 0, "sans second sujet : écart avec la version d'avant", ecart);
#endif
    printf("%d raté(s)\n", rates);
    return rates;
}
