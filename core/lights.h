// Les lumières du film : celles du mode photo (projecteur, boîte à lumière, réflecteur, ampoule, anneau lumineux), posées au montage.
//
// Une lumière va de point en point comme une caméra libre ou fixée (cameras.h) : mêmes images clés, même façon de s'accrocher à quelqu'un.
// Chaque point garde aussi sa couleur, son intensité, sa portée, son ouverture et sa taille. Tout vient du temps du film.
#pragma once
#include "cameras.h"
#include "lamp.h"

namespace lumieres {
constexpr int SUJET_CAMERA = -2;  // accrochée à la caméra du film
enum Valeur { Rouge, Vert, Bleu, Force, Portee, Dedans, Dehors, Taille, Doux, VALEURS };  // Force : son logarithme décimal, de -2 (éteinte) à 8
/// Genre : p projecteur, b boîte à lumière, r réflecteur, a ampoule, n anneau lumineux. Vise : la piste qu'elle regarde, -1 : sa propre direction.
struct Lumiere { char genre = 'p'; cameras::Plan plan; int vise = -1; bool ombre = true; float entree = 0, sortie = 0; };
struct Film { float film = 0, prise = 0, fin = 0; std::vector<Lumiere> l; };

inline std::mutex g_verrou;
inline Film g_film;
inline std::atomic<int> g_version{0}, g_choisie{-1};
inline std::atomic<bool> g_montrer{false};

/// « lumieres <film> <prise> <fin> <lumière>;… », une lumière étant « <genre>,<de>,<a>,<xde>,<xa>,<sujet>,<suit>,<vise>,<ombre>,<entrée>,<sortie>,<doux>/<point>… » et un
/// point « <t>,<tc>,<ta>,<tx>,<x>,<y>,<z>,<rx>,<ry>,<rz>,<r>,<v>,<b>,<force>,<portée>,<dedans>,<dehors>,<taille>,<adoucissement>[,<x1>,<y1>,<x2>,<y2>] ».
inline Film lire(const std::string& a) {
    Film f;
    int k = 0;
    if (sscanf_s(a.c_str(), "%f %f %f %n", &f.film, &f.prise, &f.fin, &k) != 3 || !std::isfinite(f.film + f.prise + f.fin)) return {};
    const char* s = a.data();
    for (size_t i = size_t(k); i < a.size() && f.l.size() < 64;) {
        const size_t bout = std::min(a.find(';', i), a.size());
        size_t d = std::min(a.find('/', i), bout);
        Lumiere l;
        float v[11];
        if (d > i + 2 && cameras::nombres(s + i + 2, s + d, v, 11) && strchr("pfbran", a[i])) {
            cameras::Plan& p = l.plan;
            l.genre = a[i], p.de = v[0], p.a = v[1], p.xde = v[2], p.xa = v[3], p.sujet = int(v[4]), p.suit = int(v[5]);
            p.genre = p.sujet == -1 ? 'l' : 'f', p.doux = v[10] != 0, p.plus = VALEURS;
            l.vise = int(v[6]), l.ombre = v[7] != 0, l.entree = std::max(0.f, v[8]), l.sortie = std::max(0.f, v[9]);
            while (d < bout && p.points.size() < 200) {
                const size_t e = std::min(a.find('/', d + 1), bout);
                float w[14 + VALEURS];
                if (const bool courbe = cameras::nombres(s + d + 1, s + e, w, 14 + VALEURS); courbe || cameras::nombres(s + d + 1, s + e, w, 10 + VALEURS)) {
                    cameras::Point q;
                    if (courbe) q.tirer(w + 10 + VALEURS);
                    q.t = w[0], q.tc = w[1], q.ta = w[2], q.tx = w[3], q.p = {w[4], w[5], w[6], 0}, q.r = {w[7], w[8], w[9], 0};
                    std::copy_n(w + 10, int(VALEURS), q.v);
                    if (p.points.empty() || q.t > p.points.back().t + 1e-4f) p.points.push_back(q);
                }
                d = e;
            }
            if (!p.points.empty() && p.a > p.de) f.l.push_back(std::move(l));
        }
        i = bout + 1;
    }
    return f;
}
inline void oublier() {
    std::lock_guard<std::mutex> g(g_verrou);
    g_film = {}, g_choisie = -1, g_version++;
}
/// Vrai si c'en était un d'ici. « voirLumieres <0|1> <rang choisi> » : la page les dessine.
inline bool ordre(const std::string& o, const std::string& a) {
    if (o == "lumieres") {
        Film f = lire(a);
        std::lock_guard<std::mutex> g(g_verrou);
        g_film = std::move(f), g_version++;
    } else if (o == "voirLumieres") {
        int v = 0, c = -1;
        sscanf_s(a.c_str(), "%d %d", &v, &c);
        g_montrer = v != 0, g_choisie = c;
    } else return false;
    return true;
}

/// Où elle est et vers où elle éclaire quand le film en est à F et la prise à X ; S : ses autres valeurs. N : à la place du point N plutôt qu'à l'instant F.
inline void placer(const Lumiere& l, float F, float x, const cameras::Monde& m, Vec& p, Vec& r, cameras::Point& s) {
    cameras::entrePoints(l.plan, F - l.plan.de, s);
    p = s.lp, r = s.lr;
    Vec o, q;
    if (!l.plan.seul && cameras::cadre(m, l.plan.sujet, l.plan.suit, 0, x, o, q)) lecture::dehors(o, q, s.lp, s.lr, p, r);
    if (l.vise >= 0 && m.ou(l.vise, x, o, q)) {
        o.z += m.haut(l.vise);
        const Vec v = cameras::viser(p, o);
        r = {v.x, r.y, v.z, 0};
    }
}
/// Ce qu'il en reste à l'instant F : elle s'allume et s'éteint en douceur si on l'a demandé.
inline float fondu(const Lumiere& l, float F) {
    if (F < l.plan.de - cameras::BORD || F >= l.plan.a - cameras::BORD) return 0;
    float k = 1;
    if (l.entree > 0.001f) k = std::min(k, (F - l.plan.de) / l.entree);
    if (l.sortie > 0.001f) k = std::min(k, (l.plan.a - F) / l.sortie);
    k = std::clamp(k, 0.f, 1.f);
    return k * k * (3 - 2 * k);
}
/// Les lampes du jeu qui font cette lumière. Ombre : son numéro à partir de 1, 0 : sans ombre.
inline void lampes(char genre, uint32_t ombre, const Vec& p, const Vec& r, const float* v, float k, std::vector<lampe::Lampe>& vers) {
    const lecture::Axes a = lecture::axes(r);
    if (v[Force] < -1.999f) return;
    lampe::Lampe l;
    l.p = p, l.vers = {a.m[0][1], a.m[1][1], a.m[2][1], 0}, l.travers = {a.m[0][0], a.m[1][0], a.m[2][0], 0};
    l.r = std::clamp(v[Rouge], 0.f, 1.f), l.v = std::clamp(v[Vert], 0.f, 1.f), l.b = std::clamp(v[Bleu], 0.f, 1.f);
    l.force = std::pow(10.f, std::clamp(v[Force], -2.f, 8.f)) * k, l.portee = std::clamp(v[Portee], 0.1f, 500.f);
    l.dedans = v[Dedans], l.dehors = v[Dehors], l.doux = v[Doux], l.large = l.haut = std::clamp(v[Taille], 0.02f, 20.f);
    if (ombre) l.drapeaux |= lampe::AVEC_OMBRE, l.numero = ombre * 8;
    if (genre == 'a') return l.genre = lampe::Ampoule, vers.push_back(l);
    if (genre == 'p' || genre == 'f') return l.genre = lampe::Projecteur, vers.push_back(l);
    l.genre = lampe::Panneau;
    if (genre != 'n') return vers.push_back(l);
    // L'anneau : huit petits panneaux en cercle.
    constexpr int N = 8;  // pas plus : les numéros d'ombre vont de 8 en 8
    const float rayon = l.large / 2;
    l.force /= N, l.large = l.haut = std::max(0.03f, rayon * 0.5f);
    for (int i = 0; i < N; i++) {
        const float t = 2 * place::PI * float(i) / N, c = std::cos(t) * rayon, s = std::sin(t) * rayon;
        l.p = {p.x + a.m[0][0] * c + a.m[0][2] * s, p.y + a.m[1][0] * c + a.m[1][2] * s, p.z + a.m[2][0] * c + a.m[2][2] * s, 0};
        vers.push_back(l);
        if (ombre) l.numero++;
    }
}
}  // namespace lumieres
