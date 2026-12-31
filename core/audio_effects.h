// Les effets sur les sons : assourdi, au téléphone, en écho… Le même calcul, au chiffre près, est dans ui/audio_effects.js pour les musiques que joue la page : l'un ne
// change pas sans l'autre (tests/test_audio_effects.mjs les compare). Ici il sert au son des clips (film_audio.h) et à toute la vidéo (export.h, music_mix.h).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace timbre {
constexpr int HZ = 48000, PAS = 64, ECHO = 16320, ONDE = 1024, LARGE = 25;
constexpr double TAU = 6.283185307179586;
constexpr int PEIGNES[8]{1214, 1293, 1389, 1476, 1547, 1622, 1694, 1760}, PASSES[4]{605, 480, 371, 245};
struct Recette { double hp = 0, lp = 0, graves = 0, gain = 1, sature = 0, mono = 0, onde = 0, echo = 0, retour = 0, salle = 0; };
/// Ce que fait chaque effet à la force F, de 0 à 1.
inline Recette recette(int quoi, double f) {
    Recette r;
    const auto vers = [&](double a, double b) { return a * std::pow(b / a, f); };
    switch (quoi) {
        case 1: r.lp = vers(16000, 260), r.gain = 1 + 0.25 * f; break;                                                        // assourdi
        case 2: r.lp = vers(12000, 420), r.onde = 110 * f, r.salle = 0.3 * f, r.gain = 1 + 0.2 * f; break;                    // sous l'eau
        case 3: r.hp = vers(20, 180), r.lp = vers(16000, 1500), r.salle = 0.4 * f, r.gain = 1 - 0.5 * f; break;               // au loin
        case 4: r.hp = vers(20, 420), r.lp = vers(16000, 3000), r.sature = 0.55 * f, r.mono = f; break;                       // téléphone
        case 5: r.hp = vers(20, 240), r.lp = vers(16000, 4600), r.sature = f, r.mono = f, r.gain = 1 - 0.15 * f; break;       // vieille radio
        case 6: r.echo = 0.65 * f, r.retour = 0.2 + 0.4 * f; break;                                                           // écho
        case 7: r.salle = 0.75 * f; break;                                                                                    // grande salle
        case 8: r.graves = 14 * f, r.gain = 1 - 0.3 * f; break;                                                               // basses
    }
    return r;
}
/// Un filtre du second ordre, et ce qu'il garde pour chaque oreille.
struct Filtre {
    double k[5]{1}, z[4]{};
    void regler(bool haut, double f, double q) {
        const double w = TAU * std::min(f, 20000.0) / HZ, c = std::cos(w), a = std::sin(w) / (2 * q), n = 1 + a, x = haut ? 1 + c : 1 - c;
        k[0] = k[2] = x / 2 / n, k[1] = (haut ? -x : x) / n, k[3] = -2 * c / n, k[4] = (1 - a) / n;
    }
    void etagere(double f, double db) {
        const double A = std::pow(10, db / 40), w = TAU * f / HZ, c = std::cos(w), b = std::sqrt(2.0) * std::sqrt(A) * std::sin(w), n = A + 1 + (A - 1) * c + b;
        k[0] = A * (A + 1 - (A - 1) * c + b) / n, k[1] = 2 * A * (A - 1 - (A + 1) * c) / n, k[2] = A * (A + 1 - (A - 1) * c - b) / n;
        k[3] = -2 * (A - 1 + (A + 1) * c) / n, k[4] = (A + 1 + (A - 1) * c - b) / n;
    }
    double passer(double x, int o) {
        double* q = z + o * 2;
        const double y = k[0] * x + q[0];
        return q[0] = k[1] * x - k[3] * y + q[1], q[1] = k[2] * x - k[4] * y, y;
    }
};
struct Chaine {
    struct Tour { std::vector<double> t; size_t i = 0; double z = 0; void avancer() { i = i + 1 == t.size() ? 0 : i + 1; } };
    int quoi = 0, io = 0, ie = 0;
    double m = 0, f = -1, phase = 0, doux[2]{};
    Recette r;
    Filtre hp[2], lp[2], graves;
    std::vector<double> onde[2], echo[2];
    std::array<Tour, 8> peignes[2];
    std::array<Tour, 4> passes[2];

    void vider() {
        for (Filtre* x : {hp, hp + 1, lp, lp + 1, &graves}) *x = {};
        for (int o = 0; o < 2; o++) {
            onde[o].assign(ONDE, 0), echo[o].assign(ECHO, 0), doux[o] = 0;
            for (size_t i = 0; i < 8; i++) peignes[o][i] = {std::vector<double>(size_t(PEIGNES[i] + o * LARGE))};
            for (size_t i = 0; i < 4; i++) passes[o][i] = {std::vector<double>(size_t(PASSES[i] + o * LARGE))};
        }
        io = ie = 0, phase = 0, f = -1;
    }
    void regler(double v) {
        if (std::fabs(v - f) < 1e-5) return;
        f = v, r = recette(quoi, v);
        if (r.hp > 0) hp[0].regler(true, r.hp, 0.5412), hp[1].regler(true, r.hp, 1.3066);
        if (r.lp > 0) lp[0].regler(false, r.lp, 0.5412), lp[1].regler(false, r.lp, 1.3066);
        if (quoi == 8) graves.etagere(110, r.graves);
    }
    /// N trames au plus PAS, gauche et droite mêlées, sur place. VEUT à la force V ; 0, ou un autre effet : celui d'avant finit en un centième de seconde.
    void passer(float* s, int n, int veut, double v) {
        if (veut != quoi && m <= 0) { quoi = veut; if (veut) vider(); }
        if (!quoi) return;
        const bool reste = veut == quoi;
        const double vers = reste ? 1.0 / 480 : -1.0 / 480;
        if (reste || f < 0) regler(v);
        const double force = 1 + 7 * r.sature, dose = std::pow(force, 0.65);
        for (int i = 0; i < n; i++, s += 2) {
            m = std::clamp(m + vers, 0.0, 1.0);
            const double x[2]{s[0], s[1]}, c = (x[0] + x[1]) / 2;
            double y[2]{x[0], x[1]}, salle = 0;
            if (r.onde > 0) phase += TAU * 0.6 / HZ;
            for (int o = 0; o < 2; o++) {
                double w = y[o] + (c - y[o]) * r.mono;
                if (quoi == 2) {
                    onde[o][size_t(io)] = w;
                    const double p = io - 240 - r.onde * (0.7 * std::sin(phase + o * 0.9) + 0.3 * std::sin(phase * 2.7)) + ONDE, e = std::floor(p), q = p - e;
                    w = onde[o][size_t(e) % ONDE] * (1 - q) + onde[o][(size_t(e) + 1) % ONDE] * q;
                }
                if (r.hp > 0) w = hp[1].passer(hp[0].passer(w, o), o);
                if (r.lp > 0) w = lp[1].passer(lp[0].passer(w, o), o);
                if (quoi == 8) w = graves.passer(w, o);
                if (r.sature > 0) w = std::tanh(force * w) / dose;
                y[o] = w, salle += w;
            }
            if (quoi == 6) {
                const double g = echo[0][size_t(ie)], d = echo[1][size_t(ie)];
                doux[0] += (g - doux[0]) * 0.45, doux[1] += (d - doux[1]) * 0.45;
                echo[0][size_t(ie)] = y[0] + doux[1] * r.retour, echo[1][size_t(ie)] = y[1] + doux[0] * r.retour;  // il passe d'une oreille à l'autre
                ie = (ie + 1) % ECHO, y[0] += g * r.echo, y[1] += d * r.echo;
            }
            if (r.salle > 0) for (int o = 0; o < 2; o++) {
                double t = 0;
                for (Tour& p : peignes[o]) { const double w = p.t[p.i]; p.z = w * 0.65 + p.z * 0.35, p.t[p.i] = salle * 0.02 + p.z * 0.89, p.avancer(), t += w; }
                for (Tour& p : passes[o]) { const double w = p.t[p.i]; p.t[p.i] = t + w * 0.5, p.avancer(), t = w - t; }
                y[o] = y[o] * (1 - 0.45 * r.salle) + t * 2.2 * r.salle;
            }
            if (quoi == 2) io = (io + 1) % ONDE;
            for (int o = 0; o < 2; o++) s[o] = float(x[o] + (y[o] * r.gain - x[o]) * m);
        }
    }
};
/// Un effet du film : de T à T + D, en secondes du film ; SUR : 1 le son des clips, 2 les musiques, 3 tout.
struct Zone { int quoi = 0, sur = 3; double t = 0, d = 0, force = 1, entree = 0, sortie = 0; };
using Liste = std::vector<Zone>;
/// « <quoi>,<t>,<d>,<force>,<entrée>,<sortie>,<sur>;… »
inline Liste lire(std::string a) {
    Liste l;
    std::replace(a.begin(), a.end(), ',', ' '), std::replace(a.begin(), a.end(), ';', '\n');
    std::istringstream s(a);
    for (std::string x; std::getline(s, x);) {
        Zone z;
        std::istringstream y(x);
        y >> z.quoi >> z.t >> z.d >> z.force >> z.entree >> z.sortie >> z.sur;
        if (y.fail() || z.quoi < 1 || z.quoi > 8 || !(z.d > 0)) continue;
        z.force = std::clamp(z.force, 0.0, 1.0), l.push_back(z);
    }
    return l;
}
/// La force de l'effet à l'instant F du film ; négative : il n'y est pas.
inline double forceA(const Zone& z, double F) {
    const double x = F - z.t, reste = z.d - x;
    if (x < 0 || reste <= 0) return -1;
    const double k = std::max(0.0, std::min({1.0, z.entree > 0 ? x / z.entree : 1.0, z.sortie > 0 ? reste / z.sortie : 1.0}));
    return z.force * k * k * (3 - 2 * k);
}
/// Tous les effets qui portent sur un même son, l'un après l'autre.
struct Bus {
    std::vector<std::unique_ptr<Chaine>> chaines;
    bool sert(const Liste& l, int sur) const {
        return std::any_of(chaines.begin(), chaines.end(), [](const auto& c) { return bool(c); }) || std::any_of(l.begin(), l.end(), [&](const Zone& z) { return z.sur & sur; });
    }
    /// F : l'instant du film de la première trame ; négatif : on ne joue pas.
    void passer(const Liste& l, int sur, float* s, int n, double F) {
        if (!sert(l, sur)) return;
        if (chaines.size() < l.size()) chaines.resize(l.size());
        for (int de = 0; de < n; de += PAS) {
            const int m = std::min(PAS, n - de);
            for (size_t i = 0; i < chaines.size(); i++) {
                const double f = i < l.size() && (l[i].sur & sur) && F >= 0 ? forceA(l[i], F + double(de) / HZ) : -1;
                if (f < 0 && !chaines[i]) continue;
                if (!chaines[i]) chaines[i] = std::make_unique<Chaine>();
                chaines[i]->passer(s + de * 2, m, f < 0 ? 0 : l[i].quoi, std::max(0.0, f));
                if (f < 0 && chaines[i]->m <= 0) chaines[i].reset();
            }
        }
    }
};
}  // namespace timbre
