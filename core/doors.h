// Les portes battantes qu'une prise n'a pas vues s'ouvrir.
//
// Une porte est un objet de la carte dont un os, le gond, tourne : l'enregistreur note ses os dès qu'ils bougent, et la relecture les remet. Mais dans une
// prise d'avant, ou quand le jeu ne l'a pas laissé la lire, la porte reste fermée et l'on passe au travers (un battant de restaurant).
// Ici, on la devine : si quelqu'un du clip franchit le battant fermé, il l'a poussé. Le battant s'écarte juste assez pour lui laisser la place, puis se
// referme. Rien n'est inventé pour qui ne fait que passer devant.
// Une prise récente note aussi l'angle de chaque porte quand elle la découvre (bloc 42) : le battant du restaurant n'avait pas bougé, le jeu le
// tenait ouvert pendant l'enregistrement, et l'avait refermé après le braquage.
//
// Vu dans le jeu (restaurant, supérette, bar) : les os 0 à 3 sont au gond, le 4 à la poignée, à un mètre du sol et presque au bout du battant ; tourner
// l'os 3 tourne tout.
#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace portes {
constexpr int GOND = 3, POIGNEE = 4;
constexpr float CORPS = 0.36f, MAXI = 1.75f, PORTEE = 3.f;
struct Pas { float t, u, w; };  // quelqu'un, vu du gond : le long du battant fermé, et en travers
#pragma pack(push, 1)
struct Bloc { uint64_t identifiant; float angle; };  // une porte, comme la prise l'a trouvée : le jeu en tient certaines grandes ouvertes
#pragma pack(pop)
using Course = std::vector<std::pair<float, float>>;  // instant, angle

/// Ces os (dans le repère de l'objet) sont-ils ceux d'un battant ? Rend le bout du battant, à plat.
template <class Os>
bool battant(const Os* o, int n, float* bout) {
    if (n < 6 || n > 48) return false;
    for (int i = 0; i <= GOND; i++) if (!o[i].la || std::fabs(o[i].p[0]) > 0.03f || std::fabs(o[i].p[1]) > 0.03f || std::fabs(o[i].p[2]) > 0.03f) return false;
    const float* h = o[POIGNEE].p;
    const float l = std::hypot(h[0], h[1]);
    if (!o[POIGNEE].la || h[2] < 0.8f || h[2] > 1.4f || l < 0.6f || l > 1.4f) return false;
    for (int i = POIGNEE; i < n; i++) if (o[i].la && (std::hypot(o[i].p[0], o[i].p[1]) > l + 0.35f || o[i].p[2] < -0.1f || o[i].p[2] > 2.6f)) return false;
    bout[0] = h[0] * (l + 0.08f) / l, bout[1] = h[1] * (l + 0.08f) / l;
    return true;
}
/// De combien est-il ouvert ? Les os dans le repère de l'objet.
template <class Os>
float angle(const Os* o) {
    const float a = 2 * std::atan2(o[GOND].q[2], o[GOND].q[3]), T = 6.2831853f;
    return a > T / 2 ? a - T : a < -T / 2 ? a + T : a;
}
/// Franchit-il le battant fermé, long de LARGE ?
inline bool franchit(const std::vector<Pas>& q, float large) {
    for (size_t i = 0; i + 1 < q.size(); i++) {
        const Pas &a = q[i], &b = q[i + 1];
        if (b.t - a.t > 0.5f || (a.w < 0) == (b.w < 0)) continue;
        const float u = a.u + (b.u - a.u) * a.w / (a.w - b.w);
        if (u > 0.05f && u < large + 0.04f) return true;
    }
    return false;
}
/// L'angle du battant au fil du clip, d'après ceux qui le franchissent. Vide : personne.
inline Course ouvrir(const std::vector<std::vector<Pas>>& gens, float large) {
    constexpr float DT = 1.f / 60;
    float debut = 1e9f, fin = -1e9f;
    for (const auto& q : gens) if (!q.empty()) debut = std::min(debut, q.front().t), fin = std::max(fin, q.back().t);
    Course r;
    if (fin < debut) return r;
    std::vector<size_t> i(gens.size(), 0);
    std::vector<int> cote(gens.size(), 0);  // de quel côté il pousse, tant qu'il touche le battant
    float a = 0, libre = 0;  // depuis quand plus personne ne la touche
    const int n = int(std::min((fin - debut + 6) / DT, 60.f * 3600));
    for (int k = 0; k < n; k++) {
        const float t = debut + float(k) * DT;
        bool tenu = false;
        for (size_t g = 0; g < gens.size(); g++) {
            const auto& q = gens[g];
            if (q.size() < 2) continue;
            while (i[g] + 2 < q.size() && q[i[g] + 1].t <= t) i[g]++;
            const Pas &x = q[i[g]], &y = q[i[g] + 1];
            if (t < x.t || t > y.t || y.t - x.t > 0.5f) { cote[g] = 0; continue; }
            const float m = y.t > x.t ? (t - x.t) / (y.t - x.t) : 0, u = x.u + (y.u - x.u) * m, w = x.w + (y.w - x.w) * m, d = std::hypot(u, w);
            if (d > large + CORPS * 0.6f || d < CORPS * 0.5f) { cote[g] = 0; continue; }
            const float ou = std::atan2(w, u), place = std::asin(std::min(1.f, CORPS / d));
            if (!cote[g]) cote[g] = ou < a ? 1 : -1;
            const float voulu = ou + float(cote[g]) * place;
            if (cote[g] > 0 ? voulu > a : voulu < a) a = std::clamp(voulu, -MAXI, MAXI);
            tenu |= std::fabs(ou - a) < place + 0.12f;
        }
        libre = tenu ? 0 : libre + DT;
        if (libre > 0.7f) { const float v = std::min(1.f, 1.6f * std::fabs(a) + 0.1f) * DT; a = std::fabs(a) <= v ? 0 : a - std::copysign(v, a); }  // le groom la referme
        r.push_back({t, a});
    }
    // Un corps n'est pas un coin : on adoucit.
    Course s = r;
    constexpr int L = 5;
    for (int k = 0; k < int(r.size()); k++) {
        float somme = 0;
        int c = 0;
        for (int j = std::max(0, k - L); j <= std::min(int(r.size()) - 1, k + L); j++) somme += r[size_t(j)].second, c++;
        s[size_t(k)].second = somme / float(c);
    }
    while (!s.empty() && std::fabs(s.back().second) < 1e-4f) s.pop_back();
    return s;
}
inline float aLinstant(const Course& c, float t) {
    if (c.empty() || t <= c.front().first) return 0;
    const auto b = std::lower_bound(c.begin(), c.end(), t, [](const auto& x, float v) { return x.first < v; });
    if (b == c.end()) return t - c.back().first < 0.1f ? c.back().second : 0;
    const auto& x = *(b - 1);
    return x.second + (b->second - x.second) * (t - x.first) / std::max(1e-5f, b->first - x.first);
}
}  // namespace portes
