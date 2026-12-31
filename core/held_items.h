// Ce que les gens tiennent : téléphone, sandwich, verre, poignée de laisse, cigarette. Le jeu replace un objet accroché après son porteur : la prise l'a donc lu une
// image trop tard, et sa trace n'a ni la cadence ni l'arrondi des gestes. Rejoué d'après elle, il traînait derrière la main. On retrouve ici l'os qui
// le tient, celui dans le repère duquel il ne bouge pas ; la lecture le pose ensuite d'après la main montrée, à la même image qu'elle.
#pragma once
#include "transforms.h"
#include "skeleton.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace mains {
using squelette::Os;
struct Repere { float q[4], p[3]; };
/// De DE à A, il est tenu par l'os OS, à cette place dans son repère. RESTE : de combien il s'en écarte d'habitude, dans la prise.
struct Lien { float de, a; int os; Repere ou; float reste; int tard; };  // OS à -1 : entre deux places, une arme que l'on dégaine
/// La position d'un corps est lue une image avant ses os et avant l'arme qu'il porte : EnRetard dit cette image-là, comme TARD.
constexpr int EnRetard = 1;
/// Un instant de la prise : tous les os du corps, et l'objet, dans le repère du personnage. OBJET[1] : celui que la prise n'a lu qu'à l'image d'après.
struct Temoin { float t; std::vector<Repere> os; std::vector<char> la; Repere objet[9]; };

inline bool parentsSansGarde(const Entite& e, int16_t* v, int max, int* n) {
    squelette::Vue u;
    if (!squelette::ouvrir(squelette::de(e), u) || u.premiers < 1 || u.premiers > max) return false;
    memcpy(v, u.parentsA, size_t(u.premiers) * 2), *n = u.premiers;
    return true;
}
inline bool parents(const Entite& e, std::vector<int16_t>& v) {
    v.resize(squelette::MAX_OS);
    int n = 0;
    __try {
        if (!squelette::pret() || !parentsSansGarde(e, v.data(), int(v.size()), &n)) n = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { n = 0; }
    return v.resize(size_t(n)), n > 0;
}
/// L'os F, donné dans le repère P, dans celui où P est donné.
inline Repere suite(const Repere& P, const float* q, const float* p) {
    Repere r;
    squelette::multiplier(P.q, q, r.q), squelette::tourner(P.q, p, r.p);
    for (int k = 0; k < 3; k++) r.p[k] += P.p[k];
    return r;
}
/// B vu de A.
inline Repere dans(const Repere& a, const Repere& b) {
    const float inv[4]{-a.q[0], -a.q[1], -a.q[2], a.q[3]}, d[3]{b.p[0] - a.p[0], b.p[1] - a.p[1], b.p[2] - a.p[2]};
    Repere r;
    squelette::multiplier(inv, b.q, r.q), squelette::tourner(inv, d, r.p);
    return r;
}
/// Un os dans le repère du personnage, d'après ses os par rapport à leurs parents ; faux s'il en manque un.
inline bool remonter(const Os* o, int n, const std::vector<int16_t>& pa, int os, Repere& r) {
    if (os < 0 || os >= n || size_t(os) >= pa.size() || !o[os].la) return false;
    memcpy(r.q, o[os].q, 16), memcpy(r.p, o[os].p, 12);
    for (int k = pa[size_t(os)], tours = 0; k >= 0; k = pa[size_t(k)]) {
        if (k >= n || size_t(k) >= pa.size() || !o[k].la || ++tours > 64) return false;
        const Repere P{{o[k].q[0], o[k].q[1], o[k].q[2], o[k].q[3]}, {o[k].p[0], o[k].p[1], o[k].p[2]}};
        r = suite(P, r.q, r.p);
    }
    return true;
}
inline void tous(const std::vector<Os>& o, const std::vector<int16_t>& pa, std::vector<Repere>& r, std::vector<char>& la) {
    const size_t n = std::min(o.size(), pa.size());
    r.resize(n), la.assign(n, 0);
    for (size_t i = 0; i < n; i++) {
        const int k = pa[i];
        if (!o[i].la || k >= int(i) || (k >= 0 && !la[size_t(k)])) continue;
        la[i] = 1;
        if (k < 0) memcpy(r[i].q, o[i].q, 16), memcpy(r[i].p, o[i].p, 12);
        else r[i] = suite(r[size_t(k)], o[i].q, o[i].p);
    }
}
inline float loin(const Repere& a, const Repere& b) { return std::sqrt((a.p[0] - b.p[0]) * (a.p[0] - b.p[0]) + (a.p[1] - b.p[1]) * (a.p[1] - b.p[1]) + (a.p[2] - b.p[2]) * (a.p[2] - b.p[2])); }
inline float angle(const Repere& a, const Repere& b) { return 2 * std::acos(std::min(1.f, std::fabs(a.q[0] * b.q[0] + a.q[1] * b.q[1] + a.q[2] * b.q[2] + a.q[3] * b.q[3]))); }
inline float milieu(std::vector<float>& v) { std::nth_element(v.begin(), v.begin() + long(v.size() / 2), v.end()); return v[v.size() / 2]; }
/// La place habituelle : le milieu de chaque nombre, et la rotation la plus proche de toutes.
inline Repere habituelle(const std::vector<Repere>& v) {
    Repere m{};
    std::vector<float> x(v.size());
    for (int k = 0; k < 3; k++) { for (size_t i = 0; i < v.size(); i++) x[i] = v[i].p[k]; m.p[k] = milieu(x); }
    float q[4]{};
    for (const Repere& r : v) { const float s = r.q[0] * v[v.size() / 2].q[0] + r.q[1] * v[v.size() / 2].q[1] + r.q[2] * v[v.size() / 2].q[2] + r.q[3] * v[v.size() / 2].q[3] < 0 ? -1.f : 1.f; for (int k = 0; k < 4; k++) q[k] += s * r.q[k]; }
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (int k = 0; k < 4; k++) m.q[k] = n > 0 ? q[k] / n : k == 3;
    return m;
}
inline float g_angle = 0.1f;
constexpr float TENU = 0.05f;    // au-delà, il n'est plus dans cette main
constexpr float SERRE = 0.025f;  // d'habitude, il ne s'en écarte pas de plus
/// L'os qui le tient pendant ces témoins, et avec quel retard ; -1 : aucun. SEUL : le seul retard à essayer, -1 pour tous.
inline int chercher(const std::vector<Temoin>& w, Repere& ou, float& reste, int& tard, float* tous9 = nullptr, int seul = -1) {
    int mieux = -1;
    reste = 1e9f;
    if (w.size() < 6) return -1;
    std::vector<Repere> v;
    std::vector<float> d;
    for (size_t os = 0; os < w[0].os.size(); os++)
        for (int e = std::max(seul, 0); e < (seul < 0 ? 9 : seul + 1); e++) {
            v.clear(), d.clear();
            for (const Temoin& x : w) if (os < x.la.size() && x.la[os]) v.push_back(dans(x.os[os], x.objet[e]));
            if (v.size() < 6 || v.size() * 10 < w.size() * 7) continue;
            const Repere m = habituelle(v);
            if (m.p[0] * m.p[0] + m.p[1] * m.p[1] + m.p[2] * m.p[2] > 0.5f * 0.5f) continue;  // plus loin : son transat, pas ce qu'il tient
            for (const Repere& r : v) d.push_back(loin(r, m) + g_angle * angle(r, m));  // un tour d'un degré compte comme deux millimètres
            const float s = milieu(d);
            if (tous9 && s < tous9[e]) tous9[e] = s;
            if (s < reste) reste = s, mieux = int(os), ou = m, tard = e;
        }
    return mieux;
}
}  // namespace mains
