// L'outil qui déplace, tourne et agrandit ce qui est choisi (caméra, lumière ou effet), tracé dans l'image du jeu. La page calcule les mêmes
// poignées (ui/gizmo.js) : c'est elle qui sait sur laquelle on clique, et ce que le geste veut dire.
#pragma once
#include "overlay.h"

namespace gizmo {
enum Mode { Deplacer, Tourner, Agrandir };
enum Poignee { Rien, X, Y, Z, XY, YZ, XZ, Centre, RX, RY, RZ, RVue, Taille };
inline std::atomic<int> g_mode{0}, g_vise{0}, g_tient{0};
inline std::atomic<bool> g_propre{false};  // ses axes à lui plutôt que ceux du monde
constexpr float TAILLE = 0.343f;           // en demi-hauteurs d'image, comme dans la page
constexpr uint32_t COULEURS[3]{0xFF6A5C, 0x66D17C, 0x62A8FF}, CLAIR = 0xFFFFFF, ROSE = 0xFF8DB7;

/// « gizmo <mode> <axes du monde 0 | à lui 1> <poignée visée> <poignée tenue> ».
inline bool ordre(const std::string& o, const std::string& a) {
    if (o != "gizmo") return false;
    int m = 0, p = 0, v = 0, t = 0;
    if (sscanf_s(a.c_str(), "%d %d %d %d", &m, &p, &v, &t) == 4) g_mode = std::clamp(m, 0, 2), g_propre = p != 0, g_vise = v, g_tient = t;
    return true;
}
inline float fois(const trace::V3& a, const trace::V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline trace::V3 croix(const trace::V3& a, const trace::V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

/// K : l'épaisseur d'un pixel de la page. TOURNE, AGRANDIT : ce que l'on peut lui faire d'autre que le déplacer.
inline void tracer(trace::Dessin& d, uint32_t cle, const Vec& ou, const Vec& r, bool tourne, bool agrandit, float k) {
    using trace::V3, trace::couleur;
    const V3 p{ou.x, ou.y, ou.z};
    const float loin = d.loin(p);
    if (loin < 0.05f) return;
    const float s = std::max(0.02f, loin * std::tan(d.oeil.champ / 2 / 57.29578f) * TAILLE);
    const int mode = (g_mode == Tourner && !tourne) || (g_mode == Agrandir && !agrandit) ? int(Deplacer) : int(g_mode), vise = g_vise, tient = g_tient;
    V3 u[3]{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    if (g_propre) { const trace::Repere m(ou, r); u[0] = m.d, u[1] = m.a, u[2] = m.h; }
    const V3 vue = trace::droit(p - d.oeil.o);
    const auto la = [&](int i) { return vise == i || tient == i; };
    const auto vu = [&](int i) { return !tient || tient == i; };
    const uint32_t noir = couleur(0, 0.6f);
    d.groupe(cle, p);
    if (mode == Deplacer) {
        for (int i = 0; i < 3; i++) {  // les plans d'abord : les flèches passent devant
            const V3 a = u[i], b = u[(i + 1) % 3], n = u[(i + 2) % 3];
            const int q = i == 0 ? XY : i == 1 ? YZ : XZ;
            if (!vu(q) || std::fabs(fois(n, vue)) < 0.15f) continue;
            const uint32_t c = la(q) ? CLAIR : COULEURS[(i + 2) % 3];
            const float x = 0.26f * s, y = 0.46f * s;
            const V3 f[4]{p + a * x + b * x, p + a * y + b * x, p + a * y + b * y, p + a * x + b * y};
            d.face(f, 4, couleur(c, la(q) ? 0.7f : 0.32f));
            for (int j = 0; j < 4; j++) d.ligne(f[j], f[(j + 1) % 4], couleur(c, 0.95f), 1.5f * k);
        }
        for (int i = 0; i < 3; i++) {
            if (!vu(X + i)) continue;
            const uint32_t c = la(X + i) ? CLAIR : COULEURS[i];
            if (tient) d.ligne(p - u[i] * (s * 8), p + u[i] * (s * 8), couleur(COULEURS[i], 0.6f), 1.5f * k);
            if (std::fabs(fois(u[i], vue)) > 0.985f) continue;  // elle pointe vers nous
            const V3 a = p + u[i] * (0.12f * s), b = p + u[i] * (0.84f * s), l = trace::droit(croix(u[i], vue)) * (0.055f * s);
            const V3 gros[3]{p + u[i] * (1.03f * s), p + u[i] * (0.8f * s) + l * 1.35f, p + u[i] * (0.8f * s) - l * 1.35f}, t[3]{p + u[i] * s, p + u[i] * (0.82f * s) + l, p + u[i] * (0.82f * s) - l};
            d.ligne(a, b, noir, 6 * k), d.face(gros, 3, noir), d.ligne(a, b, couleur(c, 1), (la(X + i) ? 4.f : 3.f) * k), d.face(t, 3, couleur(c, 1));
        }
        if (vu(Centre)) d.disque(p, (la(Centre) ? 9.f : 7.f) * k, couleur(la(Centre) ? ROSE : CLAIR, 1), couleur(0, 0.75f), 2 * k);
    } else if (mode == Tourner) {
        constexpr int N = 48;
        const auto anneau = [&](int q, const V3& e, const V3& f, float rayon, uint32_t teinte, bool entier) {
            if (!vu(q)) return;
            const uint32_t c = la(q) ? (q == RVue ? ROSE : CLAIR) : teinte;
            V3 l[N + 1];
            for (int i = 0; i <= N; i++) { const float x = 6.2831853f * float(i) / N; l[i] = p + e * (std::cos(x) * rayon) + f * (std::sin(x) * rayon); }
            for (int tour = 0; tour < 2; tour++)
                for (int i = 0; i < N; i++) {
                    const bool devant = entier || fois((l[i] + l[i + 1]) * 0.5f - p, vue) < 0.02f * s;
                    if (tour) d.ligne(l[i], l[i + 1], couleur(c, devant ? 1 : 0.18f), (devant ? la(q) ? 4.f : 3.f : 1.5f) * k);
                    else d.ligne(l[i], l[i + 1], couleur(0, devant ? 0.5f : 0), 5.5f * k);
                }
        };
        for (int i = 0; i < 3; i++) anneau(RX + i, u[(i + 1) % 3], u[(i + 2) % 3], 0.8f * s, COULEURS[i], tient || std::fabs(fois(u[i], vue)) > 0.97f);
        anneau(RVue, d.oeil.d, d.oeil.h, 1.02f * s, CLAIR, true);
        d.point(p, couleur(CLAIR, 1), 5 * k);
    } else {
        const V3 e = d.oeil.d, f = d.oeil.h;
        const uint32_t c = la(Taille) ? ROSE : CLAIR;
        const float x = 0.6f * s;
        const V3 l[4]{p + e * x + f * x, p - e * x + f * x, p - e * x - f * x, p + e * x - f * x};
        for (int i = 0; i < 4; i++) d.ligne(l[i], l[(i + 1) % 4], noir, 5 * k);
        for (int i = 0; i < 4; i++) d.ligne(l[i], l[(i + 1) % 4], couleur(c, 1), 2.5f * k);
        for (const V3& q : l) d.point(q, noir, 15 * k), d.point(q, couleur(c, 1), 11 * k);
        d.point(p, couleur(CLAIR, 1), 5 * k);
    }
}
}  // namespace gizmo
