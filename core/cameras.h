// Les caméras posées au montage, et la vue libre.
//
// La page donne les plans du film (de quand à quand, quel genre, par quels points passe la caméra), en secondes du film ; à chaque image,
// `voir` dit où est la caméra. Tout vient de la prise et du temps, rien de l'image d'avant : le même instant donne toujours la même image,
// qu'on y arrive en jouant ou en sautant. C'est ce qu'il faudra pour rendre la vidéo image par image.
//
// Un point garde la vue telle qu'elle était dans le monde quand on l'a posée, et l'instant de la prise où c'était. Pour une caméra
// accrochée à quelqu'un, sa place par rapport à lui s'en déduit (`preparer`) : changer de genre ou de sujet ne perd donc rien.
#pragma once
#include "axes.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace cameras {
using lecture::angles;
using lecture::Axes;
using lecture::axes;
using lecture::ecartAngle;

/// Ce que montre une caméra. Le champ est de haut en bas, en degrés ; la mise au point, en mètres ; le diaphragme, comme sur un objectif (f/2,8).
struct Vue { Vec p{}, r{}; float champ = 50, map = 10, diaph = 2.8f; bool flou = false; Vec vise{}, autour{}; bool la = false; };  // vise : ce qu'elle regarde ; autour : ce à quoi elle est accrochée ; la : elle a l'un ou l'autre

constexpr int SUITE = -9, DEVANT = -1;  // Point::regarde : comme avant ; droit devant
/// T : l'instant du point depuis le début du plan. Posé à l'instant TC du plan et TA de la prise. TX : où en est la prise à l'instant T.
struct Point { float t = 0, tc = 0, ta = 0, tx = 0; Vec p{}, r{}; float champ = 50, map = 10; Vec lp{}, lr{};
    float v[9]{};  // ce que les lumières y ajoutent (lights.h)
    bool courbe = false;  // son départ et l'arrivée au point suivant sont dessinés (bezier)
    float b[4]{};
    int regarde = SUITE;  // dès ce point, elle regarde quelqu'un d'autre (son rang dans la prise), ou droit devant ; elle s'y tourne en TOURNEE secondes
    float tournee = 0;
    bool cadre = false;   // posé alors qu'elle regardait déjà ce que dit un point d'avant : sa rotation est un cadrage de celui-là
    void tirer(const float* q) { courbe = true, b[0] = std::clamp(q[0], 0.f, 1.f), b[1] = std::clamp(q[1], -1.f, 2.f), b[2] = std::clamp(q[2], 0.f, 1.f), b[3] = std::clamp(q[3], -1.f, 2.f); }
};
/// Un tremblement soudain, D secondes à partir de T, et un éclair de flash à l'instant T (secondes depuis le début du plan).
struct Secousse { float t, d, force; };
struct Plan;
/// À partir de T, elle regarde QUI : elle s'y tourne en D secondes. COMMENT : les mêmes points, dont la rotation est le cadrage de QUI (ou la vue
/// droit devant) ; TOUR : de combien elle tourne au départ, pour ne pas changer de sens en route.
struct Regard { float t = 0, d = 0; int qui = DEVANT; std::shared_ptr<Plan> comment; float tour = 0; };
/// Genre : l libre, f fixée à son sujet, p poursuite, r regarde son sujet, o tourne autour de lui.
/// Suit (genre f) : 0 toute sa rotation, 1 sa direction seulement, 2 sa place seulement.
struct Plan {
    char genre = 'l';
    float de = 0, a = 0, xde = 0, xa = 0;
    int sujet = -1, suit = 0;
    float lisse = 0, tremble = 0, tourne = 0;
    bool flou = false, nette = false, doux = true;  // nette : la mise au point suit le sujet
    float diaph = 2.8f;
    int vise = -1;         // ce qu'elle regarde, si ce n'est pas ce à quoi elle est accrochée
    bool fixe = false;     // genre o : elle tourne autour d'un endroit du monde (centre), sans sujet
    Vec centre{};
    bool seul = true, mire = false;  // sans son sujet, elle reste où elle est ; mire : VISE est bien dans la prise (voir preparer)
    std::vector<Point> points;
    int plus = 0;  // combien de valeurs de Point::v servent
    std::vector<Secousse> secousses;
    float flash = 0;  // sa lumière, de 0 (éteinte) à 1, allumée tout le long du plan
    std::vector<Regard> regards;  // voir preparer
};
/// À l'instant PRISE de la prise, le film en est à FILM ; ce passage du film s'arrête à FIN dans la prise.
/// Tout commence et finit un rien en avance, pour qu'une image posée pile sur un bord ne tombe pas du mauvais côté d'un arrondi. La même avance pour les
/// caméras, les lumières, les effets et les morceaux (BORD, ui/film_data.js) : sinon, une image mêle deux plans (vu à 144 images par seconde).
constexpr float BORD = 0.002f;
struct Film { float film = 0, prise = 0, fin = 0; std::vector<Plan> plans; };

inline std::mutex g_verrou;
inline Film g_film;
inline std::atomic<int> g_version{0};
inline std::atomic<int> g_choisie{-1};
inline std::atomic<bool> g_montrer{false}, g_guide{false};  // la page dessine les caméras ; le guide de mise au point du jeu

/// La vue libre : la page dit quelles touches sont tenues et de combien la souris a tourné, l'image suivante avance.
struct Vol {
    bool oui = false, prend = false, posee = false, neuve = false;
    int plan = -1;  // la caméra que l'on pilote : son objectif, sa mise au point
    Vue v;
    float avant = 0, cote = 0, haut = 0, vite = 6, dx = 0, dy = 0, penche = 0;
    Vec elan{};
    ULONGLONG dit = 0;
};
inline Vol g_vol;

// ---------------------------------------------------------------- ce que dit la page
/// Les nombres d'une ligne, séparés par des virgules ; vrai s'il y en a au moins N et qu'ils sont tous finis.
inline bool nombres(const char* s, const char* fin, float* v, int n) {
    int i = 0;
    for (; i < n && s < fin; i++) {
        char* e;
        v[i] = strtof(s, &e);
        if (e == s || !std::isfinite(v[i])) return false;
        for (s = e; s < fin && *s == ',';) s++;
    }
    return i == n;
}
/// « cameras <film> <prise> <fin> <plan>;<plan>… », un plan étant
/// « <genre>,<de>,<a>,<xde>,<xa>,<sujet>,<suit>,<lisse>,<tremble>,<tourne>,<flou>,<nette>,<doux>,<diaphragme>/<point>/<point>… » et un point
/// « <t>,<tc>,<ta>,<tx>,<x>,<y>,<z>,<rx>,<ry>,<rz>,<champ>,<mise au point>[,<x1>,<y1>,<x2>,<y2>] », les quatre derniers : sa courbe jusqu'au suivant. Seul : la caméra de l'enregistrement.
/// Parmi les points, « /s<t>,<durée>,<force> » : un tremblement soudain ; « /f<force> » : son flash est allumé ; « /v<piste> » : ce qu'elle regarde ; « /c<x>,<y>,<z> » : l'endroit autour duquel elle tourne.
/// Juste après un point, « /r<piste|-1>,<secondes> » : dès lui, elle regarde quelqu'un d'autre, ou droit devant ; « /k » : Point::cadre.
inline Film lire(const std::string& a) {
    Film f;
    int k = 0;
    if (sscanf_s(a.c_str(), "%f %f %f %n", &f.film, &f.prise, &f.fin, &k) != 3 || !std::isfinite(f.film + f.prise + f.fin)) return {};
    for (size_t i = size_t(k); i < a.size() && f.plans.size() < 200;) {
        const size_t bout = std::min(a.find(';', i), a.size());
        Plan p;
        size_t d = std::min(a.find('/', i), bout);
        float v[13];
        if (d > i + 2 && nombres(&a[i + 2], &a[0] + d, v, 13)) {
            p.genre = a[i], p.de = v[0], p.a = v[1], p.xde = v[2], p.xa = v[3], p.sujet = int(v[4]), p.suit = int(v[5]);
            p.lisse = std::clamp(v[6], 0.f, 3.f), p.tremble = std::clamp(v[7], 0.f, 2.f), p.tourne = v[8];
            p.flou = v[9] != 0, p.nette = v[10] != 0, p.doux = v[11] != 0, p.diaph = std::clamp(v[12], 0.1f, 64.f);
            while (d < bout && p.points.size() < 200) {
                const size_t e = std::min(a.find('/', d + 1), bout);
                float w[16];
                if (d + 1 < e && a[d + 1] == 's') {
                    if (nombres(&a[0] + d + 2, &a[0] + e, w, 3) && w[1] > 0.01f) p.secousses.push_back({w[0], std::min(w[1], 30.f), std::clamp(w[2], 0.f, 1.f)});
                } else if (d + 1 < e && a[d + 1] == 'f') {
                    if (nombres(&a[0] + d + 2, &a[0] + e, w, 1)) p.flash = std::clamp(w[0], 0.f, 1.f);
                } else if (d + 1 < e && a[d + 1] == 'v') {
                    if (nombres(&a[0] + d + 2, &a[0] + e, w, 1)) p.vise = int(w[0]);
                } else if (d + 1 < e && a[d + 1] == 'r') {
                    if (nombres(&a[0] + d + 2, &a[0] + e, w, 2) && !p.points.empty()) p.points.back().regarde = std::max(DEVANT, int(w[0])), p.points.back().tournee = std::clamp(w[1], 0.f, 30.f);
                } else if (d + 1 < e && a[d + 1] == 'k') {
                    if (!p.points.empty()) p.points.back().cadre = true;
                } else if (d + 1 < e && a[d + 1] == 'c') {
                    if (nombres(&a[0] + d + 2, &a[0] + e, w, 3)) p.fixe = true, p.centre = {w[0], w[1], w[2], 0};
                } else if (const bool courbe = nombres(&a[0] + d + 1, &a[0] + e, w, 16); courbe || nombres(&a[0] + d + 1, &a[0] + e, w, 12)) {
                    Point q;
                    if (courbe) q.tirer(w + 12);
                    q.t = w[0], q.tc = w[1], q.ta = w[2], q.tx = w[3], q.p = {w[4], w[5], w[6], 0}, q.r = {w[7], w[8], w[9], 0};
                    q.champ = std::clamp(w[10], 1.f, 130.f), q.map = std::clamp(w[11], 0.05f, 5000.f);
                    if (p.points.empty() || q.t > p.points.back().t + 1e-4f) p.points.push_back(q);
                }
                d = e;
            }
            if (!p.points.empty() && p.a > p.de && strchr("lfpro", p.genre)) f.plans.push_back(std::move(p));
        }
        i = bout + 1;
    }
    return f;
}
inline void oublier() {
    std::lock_guard<std::mutex> g(g_verrou);
    g_film = {}, g_vol = {}, g_version++;
}
/// Les ordres de la page ; vrai si c'en était un d'ici.
inline bool ordre(const std::string& o, const std::string& a) {
    if (o == "cameras") {
        Film f = lire(a);
        std::lock_guard<std::mutex> g(g_verrou);
        g_film = std::move(f), g_version++;
    } else if (o == "voirCameras") {  // voirCameras <0|1> [<rang de la choisie>]
        int v = 0, c = -1;
        sscanf_s(a.c_str(), "%d %d", &v, &c);
        if (g_choisie = c; g_montrer.exchange(v != 0) != (v != 0)) g_version++;
    }
    else if (o == "guide") g_guide = a == "1";
    else if (o == "libre") {  // libre 0 | libre 1 [neuve | <x> <y> <z> <rx> <ry> <rz> <champ>] : d'où l'on regarde (neuve : tous ses réglages à zéro), ou d'ici
        std::lock_guard<std::mutex> g(g_verrou);
        Vue v;
        const bool pose = sscanf_s(a.c_str(), "1 %f %f %f %f %f %f %f", &v.p.x, &v.p.y, &v.p.z, &v.r.x, &v.r.y, &v.r.z, &v.champ) == 7;
        const bool oui = !a.empty() && a[0] == '1', deja = g_vol.oui;
        if (!oui) g_vol = {};
        else if (g_vol.oui = true; pose) g_vol.v = v, g_vol.prend = false, g_vol.posee = true, g_vol.elan = {};
        else if (!deja) g_vol.prend = true, g_vol.neuve = a.find("neuve") != std::string::npos;
    } else if (o == "voler") {  // voler <avant> <côté> <haut> <mètres par seconde>
        std::lock_guard<std::mutex> g(g_verrou);
        float v[4]{};
        if (sscanf_s(a.c_str(), "%f %f %f %f", &v[0], &v[1], &v[2], &v[3]) == 4)
            g_vol.avant = std::clamp(v[0], -1.f, 1.f), g_vol.cote = std::clamp(v[1], -1.f, 1.f), g_vol.haut = std::clamp(v[2], -1.f, 1.f), g_vol.vite = std::clamp(v[3], 0.05f, 300.f), g_vol.dit = GetTickCount64();
    } else if (o == "tourner") {  // tourner <dx> <dy> : la souris, en hauteurs d'image
        std::lock_guard<std::mutex> g(g_verrou);
        if (float x, y; sscanf_s(a.c_str(), "%f %f", &x, &y) == 2 && std::isfinite(x + y)) g_vol.dx += x, g_vol.dy += y;
    } else if (o == "pencher") {
        std::lock_guard<std::mutex> g(g_verrou);
        if (float x; sscanf_s(a.c_str(), "%f", &x) == 1 && std::isfinite(x)) g_vol.v.r.y = x;
    } else if (o == "champ") {
        std::lock_guard<std::mutex> g(g_verrou);
        if (float x; sscanf_s(a.c_str(), "%f", &x) == 1 && std::isfinite(x)) g_vol.v.champ = std::clamp(x, 1.f, 130.f);
    } else if (o == "piloter") {
        std::lock_guard<std::mutex> g(g_verrou);
        g_vol.plan = a.empty() ? -1 : atoi(a.c_str());
    } else return false;
    return true;
}

// ---------------------------------------------------------------- le calcul
/// Où est quelqu'un de la prise à l'instant X, et de combien viser au-dessus de ses pieds ou de son milieu.
struct Monde {
    std::function<bool(int, float, Vec&, Vec&)> ou;
    std::function<float(int)> haut;
};

/// Où est le sujet à l'instant X, adouci sur LISSE secondes de part et d'autre : la prise connaît la suite, l'adoucir ne le retarde donc pas.
/// SUIT : ce que l'on garde de sa rotation (voir Plan).
inline bool cadre(const Monde& m, int sujet, int suit, float lisse, float x, Vec& o, Vec& r) {
    if (sujet == -1 || !m.ou(sujet, x, o, r)) return false;  // -2 : la caméra du film (lights.h)
    if (lisse > 0.01f) {
        constexpr int N = 8;
        const Vec o0 = o;
        double p[3]{}, a[3][3]{}, poids = 0;
        for (int i = -N; i <= N; i++) {
            Vec q = o, u = r;
            const float dt = lisse * float(i) / N;
            if (i && !m.ou(sujet, x + dt, q, u)) continue;
            const float ex = q.x - o0.x, ey = q.y - o0.y, ez = q.z - o0.z, max = 3 + 150 * std::fabs(dt);
            if (ex * ex + ey * ey + ez * ez > max * max) continue;  // il a été déplacé d'un coup
            const double k = 0.5 + 0.5 * std::cos(place::PI * double(i) / (N + 1));
            p[0] += k * ex, p[1] += k * ey, p[2] += k * ez, poids += k;
            const Axes b = axes(u);
            for (int j = 0; j < 3; j++) for (int l = 0; l < 3; l++) a[j][l] += k * b.m[j][l];
        }
        o = {o0.x + float(p[0] / poids), o0.y + float(p[1] / poids), o0.z + float(p[2] / poids), 0};
        // La moyenne des repères, redressée : l'avant d'abord, puis la droite.
        double f[3]{a[0][1], a[1][1], a[2][1]}, d[3]{a[0][0], a[1][0], a[2][0]};
        const double nf = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
        if (nf > 1e-3 * poids) {
            for (double& v : f) v /= nf;
            const double s = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
            for (int j = 0; j < 3; j++) d[j] -= s * f[j];
            const double nd = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (nd > 1e-3 * poids) {
                for (double& v : d) v /= nd;
                const double h[3]{d[1] * f[2] - d[2] * f[1], d[2] * f[0] - d[0] * f[2], d[0] * f[1] - d[1] * f[0]};
                Axes b;
                for (int j = 0; j < 3; j++) b.m[j][0] = float(d[j]), b.m[j][1] = float(f[j]), b.m[j][2] = float(h[j]);
                r = angles(b);
            }
        }
    }
    if (suit == 1) {  // sa direction : celle de son nez, même sur le toit
        const Axes b = axes(r);
        r = {0, 0, std::fabs(b.m[0][1]) + std::fabs(b.m[1][1]) > 1e-4f ? std::atan2(-b.m[0][1], b.m[1][1]) : r.z, 0};
    } else if (suit == 2) r = {};
    return true;
}
/// Vers où regarder depuis P pour voir T au milieu : la hauteur dans x, la direction dans z.
inline Vec viser(const Vec& p, const Vec& t) {
    const float x = t.x - p.x, y = t.y - p.y, z = t.z - p.z;
    return {std::atan2(z, std::sqrt(x * x + y * y)), 0, std::atan2(-x, y), 0};
}
inline int suitDe(const Plan& c) { return c.genre == 'p' ? 1 : c.genre == 'f' ? c.suit : 2; }

/// Le milieu de ce que regarde le plan C (genres r et o) à l'instant X : son sujet, ou un endroit fixe.
inline bool milieu(const Plan& c, const Monde& m, float x, Vec& o) {
    if (c.genre == 'o' && c.fixe) return o = c.centre, true;
    Vec r;
    if (!cadre(m, c.sujet, 2, c.lisse, x, o, r)) return false;
    return o.z += m.haut(c.sujet), true;
}
/// Ce que regarde le plan C à l'instant X, quand ce n'est pas ce à quoi il est accroché.
inline bool mire(const Plan& c, const Monde& m, float x, Vec& o) {
    Vec r;
    if (!c.mire || !cadre(m, c.vise, 2, c.lisse, x, o, r)) return false;
    return o.z += m.haut(c.vise), true;
}
/// De combien le point Q regarde à côté de T : T garde dans l'image la place qu'il y avait quand on a posé le point ; s'il n'y était pas, il va au milieu.
inline Vec aCote(const Point& q, const Vec& t) {
    const Vec v = viser(q.p, t);
    float dx = ecartAngle(v.x, q.r.x), dz = ecartAngle(v.z, q.r.z);
    const float moitie = q.champ * 0.5f * place::PI / 180;
    if (std::fabs(dx) > moitie || std::fabs(dz) > std::atan(std::tan(moitie) * 16 / 9)) dx = dz = 0;
    return {dx, q.r.y, dz, 0};
}
inline Vec regarder(const Vec& p, const Vec& t, const Vec& ecart) {
    const Vec w = viser(p, t);
    return {std::clamp(w.x + ecart.x, -1.56f, 1.56f), ecart.y, w.z + ecart.z, 0};
}

/// La place de chaque point par rapport au sujet, d'après l'instant où il a été posé.
inline void placer(Plan& c, const Monde& m) {
    Vec o, r;
    const float t0 = c.points.front().ta;
    c.seul = c.genre == 'l' || (!(c.genre == 'o' && c.fixe) && (c.sujet == -1 || !m.ou(c.sujet, t0, o, r)));
    c.mire = c.genre != 'l' && c.genre != 'r' && c.vise >= 0 && m.ou(c.vise, t0, o, r);
    for (Point& q : c.points) {
        q.lp = q.p, q.lr = q.r;
        if (c.genre == 'f' || c.genre == 'p') {
            if (!c.seul && cadre(m, c.sujet, suitDe(c), c.lisse, q.ta, o, r)) lecture::dedans(o, r, q.p, q.r, q.lp, q.lr);
        } else if (!c.seul && milieu(c, m, q.ta, o)) {
            q.lr = aCote(q, o);
            if (c.genre == 'o') {
                const float a = -c.tourne * q.tc, s = std::sin(a), k = std::cos(a), x = q.p.x - o.x, y = q.p.y - o.y;
                q.lp = {k * x - s * y, s * x + k * y, q.p.z - o.z, 0};
            }
        }
        if (mire(c, m, q.ta, o)) q.lr = aCote(q, o);
    }
}

inline float cubique(float d, float m0, float m1, float h, float k) {  // de 0 à D en H secondes, avec les pentes M0 et M1 aux bouts
    const float k2 = k * k, k3 = k2 * k;
    return (k3 - 2 * k2 + k) * h * m0 + (3 * k2 - 2 * k3) * d + (k3 - k2) * h * m1;
}
/// La courbe de Bézier d'une feuille de style : de (0, 0) à (1, 1), tirée par (B0, B1) et (B2, B3). Ce qu'elle vaut en X.
inline float bezier(const float* b, float x) {
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    auto en = [](float a, float c, float t) { return ((1 - 3 * c + 3 * a) * t + 3 * c - 6 * a) * t * t + 3 * a * t; };
    float g = 0, d = 1;  // X ne recule jamais (B0 et B2 sont entre 0 et 1) : on coupe en deux jusqu'à le trouver
    for (int i = 0; i < 22; i++) { const float t = (g + d) / 2; (en(b[0], b[2], t) < x ? g : d) = t; }
    return en(b[1], b[3], (g + d) / 2);
}
/// Entre plus de deux points le chemin est courbe : la place après une part E de la longueur qui va du point I au suivant, écrite dans D (écart
/// avec le point I). Elle ne dépend pas de la vitesse, pour que « linéaire » avance bien toujours pareil. Au-delà des bouts : tout droit.
inline void surLeChemin(const Plan& c, size_t i, float e, float* d) {
    const auto& p = c.points;
    const Vec o = p[i].lp;
    const float h = p[i + 1].t - p[i].t;
    float t[3], m[2][3];
    auto trajet = [&](size_t j, float* v) { v[0] = p[j + 1].lp.x - p[j].lp.x, v[1] = p[j + 1].lp.y - p[j].lp.y, v[2] = p[j + 1].lp.z - p[j].lp.z; };
    trajet(i, t);
    for (int k = 0; k < 2; k++) {
        const size_t j = i + size_t(k);
        for (int v = 0; v < 3; v++) m[k][v] = t[v] / h;
        if (j == 0 || j + 1 == p.size()) continue;
        float a[3], b[3], n0 = 0, n1 = 0, nm = 0;  // la même direction que sans courbe (pentes, plus bas) : les deux se suivent sans angle
        const float h0 = p[j].t - p[j - 1].t, h1 = p[j + 1].t - p[j].t;
        trajet(j - 1, a), trajet(j, b);
        for (int v = 0; v < 3; v++) m[k][v] = (a[v] / h0 * h1 + b[v] / h1 * h0) / (h0 + h1), n0 += a[v] * a[v] / (h0 * h0), n1 += b[v] * b[v] / (h1 * h1), nm += m[k][v] * m[k][v];
        const float max = 2.5f * std::sqrt(std::min(n0, n1));
        if (nm = std::sqrt(nm); nm > max) for (float& v : m[k]) v *= nm > 1e-6f ? max / nm : 0;
    }
    auto ou = [&](float k, float* v) { for (int q = 0; q < 3; q++) v[q] = cubique(t[q], m[0][q], m[1][q], h, k); };
    constexpr int N = 48;
    float s[N + 1]{}, a[3]{}, b[3];
    for (int k = 1; k <= N; k++) ou(float(k) / N, b), s[k] = s[k - 1] + std::sqrt((b[0] - a[0]) * (b[0] - a[0]) + (b[1] - a[1]) * (b[1] - a[1]) + (b[2] - a[2]) * (b[2] - a[2])), std::copy_n(b, 3, a);
    if (s[N] < 1e-4f) return;
    if (e <= 0 || e >= 1) {  // un élan pris en arrière, ou une arrivée dépassée
        const float* v = m[e >= 1], n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), l = n > 1e-6f ? (e >= 1 ? e - 1 : e) * s[N] / n : 0;
        for (int q = 0; q < 3; q++) d[q] = (e >= 1 ? t[q] : 0) + v[q] * l;
        return;
    }
    const float but = e * s[N];
    int k = 1;
    while (k < N && s[k] < but) k++;
    ou((float(k) - 1 + (but - s[k - 1]) / std::max(1e-9f, s[k] - s[k - 1])) / N, d);
}
/// D'un point au suivant, à U secondes du début du plan. La place suit une courbe qui passe par tous les points sans à-coup ; les angles, le champ
/// et la mise au point ne dépassent jamais leurs points. Le départ et l'arrivée sont doux si on l'a demandé.
inline void entrePoints(const Plan& c, float u, Point& s) {
    const auto& p = c.points;
    const size_t n = p.size();
    if (n == 1 || u <= p.front().t) return void(s = p.front());
    if (u >= p.back().t) return void(s = p.back());
    size_t i = 0;
    while (i + 2 < n && u >= p[i + 1].t) i++;
    const float h = p[i + 1].t - p[i].t, k = (u - p[i].t) / h;
    auto ecart = [&](size_t j, int v) {  // de combien change la valeur V entre le point J et le suivant
        const Point &a = p[j], &b = p[j + 1];
        switch (v) {
        case 0: return b.lp.x - a.lp.x;
        case 1: return b.lp.y - a.lp.y;
        case 2: return b.lp.z - a.lp.z;
        case 3: return ecartAngle(a.lr.x, b.lr.x);
        case 4: return ecartAngle(a.lr.y, b.lr.y);
        case 5: return ecartAngle(a.lr.z, b.lr.z);
        case 6: return b.champ - a.champ;
        case 7: return b.map - a.map;
        default: return b.v[v - 8] - a.v[v - 8];
        }
    };
    const int nb = 8 + c.plus;
    if (p[i].courbe) {  // son départ et son arrivée sont dessinés : la courbe dit où l'on en est du chemin, à chaque instant
        const float e = bezier(p[i].b, k);
        float d[17];
        for (int v = 0; v < nb; v++) d[v] = ecart(i, v) * e;
        if (n > 2) surLeChemin(c, i, e, d);
        s = p[i];
        s.lp.x += d[0], s.lp.y += d[1], s.lp.z += d[2], s.lr.x += d[3], s.lr.y += d[4], s.lr.z += d[5], s.champ = std::clamp(s.champ + d[6], 1.f, 130.f), s.map = std::max(0.05f, s.map + d[7]);
        for (int v = 8; v < nb; v++) s.v[v - 8] += d[v];
        return;
    }
    auto duree = [&](size_t j) { return p[j + 1].t - p[j].t; };
    auto pentes = [&](size_t j, float* m) {  // au point J, pour toutes les valeurs
        if (j == 0 || j == n - 1) {
            for (int v = 0; v < nb; v++) m[v] = c.doux ? 0 : ecart(j ? j - 1 : 0, v) / duree(j ? j - 1 : 0);
            return;
        }
        const float h0 = duree(j - 1), h1 = duree(j);
        float a[17], b[17], n0 = 0, n1 = 0, nm = 0;
        for (int v = 0; v < nb; v++) a[v] = ecart(j - 1, v) / h0, b[v] = ecart(j, v) / h1;
        for (int v = 0; v < 3; v++) m[v] = (a[v] * h1 + b[v] * h0) / (h0 + h1), n0 += a[v] * a[v], n1 += b[v] * b[v], nm += m[v] * m[v];
        const float max = 2.5f * std::sqrt(std::min(n0, n1));
        if (nm = std::sqrt(nm); nm > max) for (int v = 0; v < 3; v++) m[v] *= nm > 1e-6f ? max / nm : 0;
        for (int v = 3; v < nb; v++) m[v] = a[v] * b[v] <= 0 ? 0 : 3 * (h0 + h1) / ((2 * h1 + h0) / a[v] + (h1 + 2 * h0) / b[v]);
    };
    float m0[17], m1[17], d[17];
    pentes(i, m0), pentes(i + 1, m1);
    for (int v = 0; v < nb; v++) d[v] = cubique(ecart(i, v), m0[v], m1[v], h, k);
    s = p[i];
    s.lp.x += d[0], s.lp.y += d[1], s.lp.z += d[2], s.lr.x += d[3], s.lr.y += d[4], s.lr.z += d[5], s.champ += d[6], s.map += d[7];
    for (int v = 8; v < nb; v++) s.v[v - 8] += d[v];
}

/// Une main qui tremble un peu : trois lenteurs mêlées, toujours les mêmes au même instant.
inline float frisson(float t, float a) {
    constexpr float T = 2 * place::PI;
    return 0.55f * std::sin(T * 0.43f * t + a) + 0.3f * std::sin(T * 1.07f * t + 2.1f * a + 1) + 0.15f * std::sin(T * 2.9f * t + 3.7f * a + 2);
}

/// Ce que vaut une secousse K secondes après son début : elle part d'un coup, puis se calme.
inline float elan(const Secousse& s, float k) {
    if (k < 0 || k >= s.d) return 0;
    const float x = k / s.d, monte = std::min(1.f, k / std::min(0.06f, s.d * 0.15f));
    return s.force * monte * (1 - x) * (1 - x);
}

/// À combien est le sujet, le long du regard.
inline float distance(const Vue& v, const Vec& t) {
    const Axes a = axes(v.r);
    return std::clamp((t.x - v.p.x) * a.m[0][1] + (t.y - v.p.y) * a.m[1][1] + (t.z - v.p.z) * a.m[2][1], 0.1f, 5000.f);
}
/// La place du plan C et son premier regard, à U secondes de son début, la prise étant à X.
inline Vue poser(const Plan& c, float u, float x, const Monde& m) {
    Point s;
    entrePoints(c, u, s);
    Vue v;
    v.p = s.lp, v.r = s.lr, v.champ = std::clamp(s.champ, 1.f, 130.f), v.map = std::max(0.05f, s.map), v.diaph = c.diaph, v.flou = c.flou;
    Vec o, r;
    if (c.genre == 'f' || c.genre == 'p') {
        if (!c.seul && cadre(m, c.sujet, suitDe(c), c.lisse, x, o, r)) lecture::dehors(o, r, s.lp, s.lr, v.p, v.r), o.z += m.haut(c.sujet), v.la = true;
    } else if (!c.seul && milieu(c, m, x, o)) {
        if (c.genre == 'o') {
            const float a = c.tourne * u, n = std::sin(a), k = std::cos(a);
            v.p = {o.x + k * s.lp.x - n * s.lp.y, o.y + n * s.lp.x + k * s.lp.y, o.z + s.lp.z, 0};
        }
        v.r = regarder(v.p, o, s.lr), v.la = true;
    }
    if (v.la) v.autour = v.vise = o;
    if (mire(c, m, x, o)) {  // accrochée à l'un, elle regarde l'autre
        v.r = regarder(v.p, o, s.lr), v.vise = o;
        if (!v.la) v.autour = v.p;
        v.la = true;
    }
    if (v.la) {
        if (c.nette) v.map = distance(v, v.vise);
    } else if (c.nette && c.sujet >= 0 && m.ou(c.sujet, x, o, r)) o.z += m.haut(c.sujet), v.map = distance(v, o);  // une caméra libre peut aussi faire le point sur quelqu'un
    return v;
}
/// Vers où elle regarderait depuis V si elle suivait déjà le regard G. SUR : ce qu'elle regarde alors. Faux s'il n'est pas dans la prise.
inline bool vers(const Plan& c, const Regard& g, float u, float x, const Monde& m, const Vue& v, Vec& r, Vec& sur) {
    Point s;
    entrePoints(*g.comment, u, s);
    Vec o, w;
    if (g.qui == DEVANT) {
        r = s.lr;
        if ((c.genre == 'f' || c.genre == 'p') && !c.seul && cadre(m, c.sujet, suitDe(c), c.lisse, x, o, w)) lecture::dehors(o, w, s.lp, s.lr, sur, r);
        return true;
    }
    if (!cadre(m, g.qui, 2, c.genre == 'l' ? 0.15f : c.lisse, x, o, w)) return false;
    return o.z += m.haut(g.qui), r = regarder(v.p, o, s.lr), sur = o, true;
}
/// Les N premiers changements de regard, l'un après l'autre : chacun part de ce que montre le précédent, même s'il n'a pas fini de tourner.
inline void tourner(const Plan& c, size_t n, float u, float x, const Monde& m, Vue& v) {
    const float map0 = v.map;
    for (size_t i = 0; i < n && u >= c.regards[i].t; i++) {
        const Regard& g = c.regards[i];
        Vec r, sur;
        if (!vers(c, g, u, x, m, v, r, sur)) continue;
        float k = g.d > 0.001f ? std::min(1.f, (u - g.t) / g.d) : 1;
        k = k * k * k * (k * (6 * k - 15) + 10);  // part et arrive sans à-coup
        constexpr float T = 2 * place::PI;
        float dz = ecartAngle(v.r.z, r.z);
        dz += T * std::round((g.tour - dz) / T);  // il passe derrière elle pendant qu'elle tourne : elle continue dans le même sens
        v.r = {v.r.x + (r.x - v.r.x) * k, v.r.y + ecartAngle(v.r.y, r.y) * k, v.r.z + dz * k, 0};
        if (g.qui != DEVANT && !v.la) v.autour = v.p;
        const float map = !c.nette ? v.map : g.qui == DEVANT ? map0 : distance({v.p, r}, sur);
        v.map += (map - v.map) * k;
        if (g.qui != DEVANT) v.vise = v.la ? Vec{v.vise.x + (sur.x - v.vise.x) * k, v.vise.y + (sur.y - v.vise.y) * k, v.vise.z + (sur.z - v.vise.z) * k, 0} : sur, v.la = true;
    }
}
/// Avant de montrer le plan C : la place de ses points, puis ses changements de regard.
inline void preparer(Plan& c, const Monde& m) {
    const std::vector<Point> poses = c.points;
    placer(c, m);
    c.regards.clear();
    if (std::none_of(poses.begin(), poses.end(), [](const Point& q) { return q.regarde != SUITE; })) return;
    const size_t n = poses.size();
    // Une rotation cadrée sur un regard d'un point d'avant ne dit rien des autres : ceux-là gardent leur dernier cadrage. Le penché, lui, est à chaque point.
    auto suivre = [&](std::vector<Point>& l, auto&& bon) {
        size_t d = 0;
        while (d < n && !bon(d)) d++;
        for (size_t j = 0; j < n; j++) if (bon(j)) d = j; else l[j].lr = d < n ? Vec{l[d].lr.x, l[j].lr.y, l[d].lr.z, 0} : Vec{0, l[j].lr.y, 0, 0};
    };
    std::vector<Point> droit = poses;  // sans rien regarder : comme les points ont été posés
    for (Point& q : droit) {
        Vec o, r;
        q.lp = q.p, q.lr = q.r;
        if ((c.genre == 'f' || c.genre == 'p') && !c.seul && cadre(m, c.sujet, suitDe(c), c.lisse, q.ta, o, r)) lecture::dedans(o, r, q.p, q.r, q.lp, q.lr);
    }
    for (size_t i = 0; i < n; i++) {
        if (poses[i].regarde == SUITE) continue;
        Regard g{poses[i].t, poses[i].tournee, poses[i].regarde, std::make_shared<Plan>()};
        g.comment->doux = c.doux, g.comment->points = droit;
        if (g.qui == DEVANT) suivre(g.comment->points, [&](size_t j) { return !poses[j].cadre; });
        else {
            size_t fin = i + 1;  // le point du changement suivant est encore cadré sur celui-ci
            while (fin < n && poses[fin].regarde == SUITE) fin++;
            for (size_t j = 0; j < n; j++) g.comment->points[j].lr = poses[j].r;
            for (size_t j = i + 1; j < n && j <= fin; j++) {
                Vec o, r;
                if (poses[j].cadre && cadre(m, g.qui, 2, c.genre == 'l' ? 0.15f : c.lisse, poses[j].ta, o, r)) o.z += m.haut(g.qui), g.comment->points[j].lr = aCote(poses[j], o);
            }
            suivre(g.comment->points, [&](size_t j) { return j > i && j <= fin && poses[j].cadre; });
        }
        c.regards.push_back(std::move(g));
    }
    suivre(c.points, [&](size_t j) { return !poses[j].cadre; });
    for (size_t i = 0; i < c.regards.size(); i++) {  // de quel côté chacun tourne : le plus court quand il commence
        Regard& g = c.regards[i];
        const float x = std::find_if(poses.begin(), poses.end(), [&](const Point& q) { return q.t == g.t; })->tx;
        Vue v = poser(c, g.t, x, m);
        tourner(c, i, g.t, x, m, v);
        if (Vec r, sur; vers(c, g, g.t, x, m, v, r, sur)) g.tour = ecartAngle(v.r.z, r.z);
    }
}
/// Où est le plan C quand le film en est à F et la prise à X.
inline Vue voir(const Plan& c, float F, float x, const Monde& m) {
    const float u = F - c.de;
    Vue v = poser(c, u, x, m);
    tourner(c, c.regards.size(), u, x, m, v);
    if (float g = 0; !c.secousses.empty()) {
        for (const Secousse& s : c.secousses) g += elan(s, u - s.t);
        if (g = std::min(g, 1.5f); g > 0) {  // six fois plus vif qu'une main qui tremble
            const float z = std::min(1.f, v.champ / 50), t = F * 6;
            v.p.x += 0.035f * g * frisson(t, 1.1f), v.p.y += 0.035f * g * frisson(t, 3.3f), v.p.z += 0.045f * g * frisson(t, 0.4f);
            v.r.x = std::clamp(v.r.x + 0.05f * g * z * frisson(t, 5.9f), -1.56f, 1.56f), v.r.y += 0.03f * g * z * frisson(t, 2.2f), v.r.z += 0.045f * g * z * frisson(t, 4.7f);
        }
    }
    if (c.tremble > 0) {
        const float g = c.tremble, z = std::min(1.f, v.champ / 50);  // au téléobjectif, le même geste se verrait dix fois plus
        v.p.x += 0.02f * g * frisson(F, 0.3f), v.p.y += 0.02f * g * frisson(F, 1.9f), v.p.z += 0.016f * g * frisson(F, 4.1f);
        v.r.x = std::clamp(v.r.x + 0.013f * g * z * frisson(F, 2.6f), -1.56f, 1.56f), v.r.y += 0.007f * g * z * frisson(F, 5.3f), v.r.z += 0.015f * g * z * frisson(F, 0.8f);
    }
    return v;
}

/// Fait avancer la vue libre de DT secondes. V : ce que montrait le film, d'où elle part. Faux si on n'y est pas.
inline bool voler(float dt, Vue& v, int& plan) {
    std::lock_guard<std::mutex> g(g_verrou);
    Vol& f = g_vol;
    if (!f.oui) return false;
    if (f.prend) {
        f.v = v, f.prend = false, f.posee = true, f.elan = {};
        if (std::exchange(f.neuve, false)) f.v = {v.p, {v.r.x, 0, v.r.z, 0}};  // ni penchée, ni zoomée, ni floue comme la caméra d'où l'on part
    }
    if (!f.posee) return false;
    const float k = f.v.champ * place::PI / 180;  // la scène suit la souris, quel que soit le zoom
    f.v.r.z = std::remainder(f.v.r.z - std::exchange(f.dx, 0.f) * k, 2 * place::PI), f.v.r.x = std::clamp(f.v.r.x - std::exchange(f.dy, 0.f) * k, -1.55f, 1.55f);
    if (GetTickCount64() - f.dit > 600) f.avant = f.cote = f.haut = 0;  // la page ne dit plus rien : les touches sont lâchées
    const Axes a = axes({f.v.r.x, 0, f.v.r.z, 0});
    const float s = f.vite / std::max(1.f, std::sqrt(f.avant * f.avant + f.cote * f.cote + f.haut * f.haut)), d = 1 - std::exp(-dt / 0.09f);
    const Vec c{(a.m[0][1] * f.avant + a.m[0][0] * f.cote) * s, (a.m[1][1] * f.avant + a.m[1][0] * f.cote) * s, (a.m[2][1] * f.avant + a.m[2][0] * f.cote + f.haut) * s, 0};
    f.elan.x += (c.x - f.elan.x) * d, f.elan.y += (c.y - f.elan.y) * d, f.elan.z += (c.z - f.elan.z) * d;
    if (f.elan.x * f.elan.x + f.elan.y * f.elan.y + f.elan.z * f.elan.z < 1e-6f) f.elan = {};
    f.v.p.x += f.elan.x * dt, f.v.p.y += f.elan.y * dt, f.v.p.z += f.elan.z * dt;
    v = f.v, plan = f.plan;
    v.flou = false;
    return true;
}
}  // namespace cameras
