// Où se dessine une entité à l'écran : pour poser son nom au bon endroit, et l'entourer quand le jeu ne peut pas la faire briller
// lui-même (playback.h, surligner).
//
// La forme vient de ses volumes de choc, bien plus fins qu'une boîte :
//   entité +0x38 -> +0x08 -> +0x20 : son assemblage. Un volume : +0x10 sa sorte, +0x20 et +0x30 ses coins haut et bas ;
//     sorte 6, un assemblage : +0x70 les volumes, +0x78 leurs matrices (64 octets), +0x98 combien (u16) ;
//     sortes 4 et 5, des triangles : +0x88 les triangles (16 octets, sommets en u16 à +4), +0x90 le pas, +0xA0 le centre, +0xB0 les
//     sommets (3 x i16), +0xD0 combien de sommets puis de triangles ;
//     0 boule, 1 et 2 gélules le long de y, 3 boîte, 8 roue autour de x, 9 et 14 cylindres autour de y.
//   Un personnage : ses volumes de chute (+0x28 -> +0x08, à une place qui dépend du modèle), donnés dans la pose de repos. Chacun est
//   attaché à l'os le plus proche, et suit donc la pose montrée.
// Les volumes sont projetés comme le fait la caméra, remplis sur une petite grille, et le bord de la tache est suivi. La page
// n'a plus qu'une ligne à dessiner.
#pragma once
#include "transforms.h"
#include "skeleton.h"
#include "vicehook.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace silhouette {
struct P3 { float x, y, z; };
/// Des axes et une place : v -> x*v.x + y*v.y + z*v.z + p.
struct Repere {
    P3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, p{0, 0, 0};
    P3 tourner(const P3& v) const { return {x.x * v.x + y.x * v.y + z.x * v.z, x.y * v.x + y.y * v.y + z.y * v.z, x.z * v.x + y.z * v.y + z.z * v.z}; }
    P3 operator()(const P3& v) const { const P3 r = tourner(v); return {r.x + p.x, r.y + p.y, r.z + p.z}; }
    Repere operator*(const Repere& o) const { return {tourner(o.x), tourner(o.y), tourner(o.z), (*this)(o.p)}; }
    /// Le retour (axes à angle droit, sans échelle).
    Repere inverse() const {
        Repere r{{x.x, y.x, z.x}, {x.y, y.y, z.y}, {x.z, y.z, z.z}, {0, 0, 0}};
        const P3 q = r.tourner(p);
        return r.p = {-q.x, -q.y, -q.z}, r;
    }
};
/// Place et rotation (ordre 2) du jeu.
inline Repere repere(const Vec& p, const Vec& r) {
    const float cx = std::cos(r.x), sx = std::sin(r.x), cy = std::cos(r.y), sy = std::sin(r.y), cz = std::cos(r.z), sz = std::sin(r.z);
    return {{cz * cy - sz * sx * sy, sz * cy + cz * sx * sy, -cx * sy}, {-sz * cx, cz * cx, sx}, {cz * sy + sz * sx * cy, sz * sy - cz * sx * cy, cx * cy}, {p.x, p.y, p.z}};
}
inline Repere repere(const float* q, const float* p) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    return {{1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)}, {2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)},
            {2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)}, {p[0], p[1], p[2]}};
}
inline float carre(const P3& a, const P3& b) { return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z); }

/// Une forme : des faces plates (bout à bout dans `sommets`) et des gélules.
struct Gelule { P3 a, b; float r; };
struct Forme {
    std::vector<P3> sommets;
    std::vector<int> faces;          // combien de sommets a chacune
    std::vector<Gelule> gelules;
    void vider() { sommets.clear(), faces.clear(), gelules.clear(); }
    bool vide() const { return faces.empty() && gelules.empty(); }
    void face(std::initializer_list<P3> l) { sommets.insert(sommets.end(), l), faces.push_back(int(l.size())); }
    void boite(const P3& b, const P3& h, const Repere& m) {
        P3 c[8];
        for (int i = 0; i < 8; i++) c[i] = m({i & 1 ? h.x : b.x, i & 2 ? h.y : b.y, i & 4 ? h.z : b.z});
        face({c[0], c[1], c[3], c[2]}), face({c[4], c[5], c[7], c[6]}), face({c[0], c[1], c[5], c[4]});
        face({c[2], c[3], c[7], c[6]}), face({c[0], c[2], c[6], c[4]}), face({c[1], c[3], c[7], c[5]});
    }
    /// Autour de y (roue faux) ou de x.
    void cylindre(float r, float demi, bool roue, const Repere& m) {
        constexpr int N = 14;
        P3 c[2][N];
        for (int i = 0; i < N; i++) {
            const float a = 6.2831853f * float(i) / N, u = r * std::cos(a), v = r * std::sin(a);
            for (int k = 0; k < 2; k++) {
                const float d = k ? demi : -demi;
                c[k][i] = m(roue ? P3{d, u, v} : P3{u, d, v});
            }
        }
        for (int k = 0; k < 2; k++) sommets.insert(sommets.end(), c[k], c[k] + N), faces.push_back(N);
        for (int i = 0; i < N; i++) face({c[0][i], c[0][(i + 1) % N], c[1][(i + 1) % N], c[1][i]});
    }
};

// ---------------------------------------------------------------- lire les volumes du jeu (sous garde)
template <class T>
T a(const uint8_t* p, size_t o) { T v; memcpy(&v, p + o, sizeof v); return v; }
constexpr int MAX_VOLUMES = 400, MAX_SOMMETS = 20000;

inline bool assemblage(const uint8_t* b) {
    if (!b || b[0x10] != 6) return false;
    const int n = a<uint16_t>(b, 0x98);
    return n > 0 && n <= MAX_VOLUMES && a<uint8_t*>(b, 0x70) && a<uint8_t*>(b, 0x78);
}
/// Ajoute un volume simple. BOITE : celle du modèle ; un volume grossier qui la remplit presque toute n'apprend rien.
inline void volume(const uint8_t* v, const Repere& m, Forme& f, const P3* boite) {
    const P3 h = a<P3>(v, 0x20), b = a<P3>(v, 0x30);
    if (!(h.x >= b.x && h.y >= b.y && h.z >= b.z && h.x - b.x < 300 && h.y - b.y < 300 && h.z - b.z < 300)) return;
    const int sorte = v[0x10], ns = sorte == 4 || sorte == 5 ? a<int>(v, 0xD0) : 0, nt = ns ? a<int>(v, 0xD4) : 0;
    if (boite && ns <= 16 && h.x - b.x > 0.8f * (boite[1].x - boite[0].x) && h.y - b.y > 0.8f * (boite[1].y - boite[0].y)) return;
    if (sorte == 4 || sorte == 5) {
        const auto s = a<const int16_t*>(v, 0xB0);
        const auto t = a<const uint8_t*>(v, 0x88);
        const P3 pas = a<P3>(v, 0x90), c = a<P3>(v, 0xA0);
        if (!s || !t || ns < 3 || ns > MAX_SOMMETS || nt < 1 || nt > 2 * MAX_SOMMETS) return;
        for (int i = 0; i < nt; i++) {
            if (sorte == 5 && (t[i * 16] & 7)) continue;  // une boule ou une boîte rangée parmi les triangles
            P3 q[3];
            bool bon = true;
            for (int k = 0; k < 3 && bon; k++) {
                const int j = a<uint16_t>(t, size_t(i) * 16 + 4 + size_t(k) * 2) & 0x7FFF;
                bon = j < ns;
                if (bon) q[k] = m({s[j * 3] * pas.x + c.x, s[j * 3 + 1] * pas.y + c.y, s[j * 3 + 2] * pas.z + c.z});
            }
            if (bon) f.face({q[0], q[1], q[2]});
        }
        return;
    }
    const P3 mi{(h.x + b.x) / 2, (h.y + b.y) / 2, (h.z + b.z) / 2}, d{(h.x - b.x) / 2, (h.y - b.y) / 2, (h.z - b.z) / 2};
    if (sorte == 0) f.gelules.push_back({m(mi), m(mi), d.x});
    else if (sorte == 1 || sorte == 2) {
        const float l = std::max(0.f, d.y - d.x);
        f.gelules.push_back({m({mi.x, mi.y - l, mi.z}), m({mi.x, mi.y + l, mi.z}), d.x});
    } else if (sorte == 8) {
        Repere c = m;
        c.p = m(mi), f.cylindre(d.y, d.x, true, c);
    } else if (sorte == 9 || sorte == 14) {
        Repere c = m;
        c.p = m(mi), f.cylindre(d.x, d.y, false, c);
    } else f.boite(b, h, m);
}
inline Repere matrice(const uint8_t* p) { return {a<P3>(p, 0), a<P3>(p, 16), a<P3>(p, 32), a<P3>(p, 48)}; }
inline void volumes(const uint8_t* b, Forme& f, const P3* boite) {
    if (!assemblage(b)) { if (b && b[0x10] != 6) volume(b, {}, f, boite); return; }
    const int n = a<uint16_t>(b, 0x98);
    const auto l = a<const uint8_t* const*>(b, 0x70);
    const auto m = a<const uint8_t*>(b, 0x78);
    for (int i = 0; i < n; i++)
        if (l[i] && l[i][0x10] != 6) volume(l[i], matrice(m + size_t(i) * 64), f, boite);
}

/// Les volumes de chute d'un personnage et l'os que suit chacun. Lus une fois par personnage choisi.
struct Corps {
    const uint8_t *assemblage = nullptr, *os = nullptr;  // à qui ils sont
    struct Piece { int os; Forme forme; };              // la forme est dans le repère de l'os
    std::vector<Piece> pieces;
};
inline const uint8_t* chute(const uint8_t* p) {
    const auto x = a<const uint8_t*>(p, 0x28);
    const auto q = x ? a<const uint8_t*>(x, 8) : nullptr;
    const uint8_t* mieux = nullptr;
    int n = 3;
    if (q)
        for (size_t o = 0x100; o <= 0x500; o += 8) {
            uint8_t* b;
            uint8_t t[0x100];
            if (!vh::memRead(q + o, &b, 8) || uintptr_t(b) < 0x100000 || uintptr_t(b) & 15 || !vh::memRead(b, t, sizeof t) || !silhouette::assemblage(t)) continue;
            if (const int k = a<uint16_t>(t, 0x98); k > n && k < 80) n = k, mieux = b;
        }
    return mieux;
}
inline void attacher(const uint8_t* b, const squelette::Vue& v, Corps& c) {
    const auto partie = a<const uint8_t*>(v.s, 0x18);
    const auto lie = a<const uint8_t*>(partie, 0x28);  // la pose de repos : 0x50 octets par os, rotation puis place
    c.assemblage = b, c.os = partie, c.pieces.clear();
    if (!lie || v.premiers < 4) return;
    std::vector<Repere> repos(static_cast<size_t>(v.premiers));
    for (int i = 0; i < v.premiers; i++) {
        const auto f = reinterpret_cast<const float*>(lie + size_t(i) * 0x50);
        const Repere l = repere(f, f + 4);
        const int pa = v.parentsA[i];
        repos[size_t(i)] = pa >= 0 && pa < i ? repos[size_t(pa)] * l : l;
    }
    const int n = a<uint16_t>(b, 0x98);
    const auto l = a<const uint8_t* const*>(b, 0x70);
    const auto m = a<const uint8_t*>(b, 0x78);
    for (int i = 0; i < n; i++) {
        if (!l[i] || l[i][0x10] == 6) continue;
        const Repere r = matrice(m + size_t(i) * 64);
        const P3 h = a<P3>(l[i], 0x20), q = a<P3>(l[i], 0x30), mi = r({(h.x + q.x) / 2, (h.y + q.y) / 2, (h.z + q.z) / 2});
        // L'os dont le trajet jusqu'à l'un de ses suivants passe le plus près du milieu du volume.
        int os = -1;
        float mieux = 1e9f;
        for (int k = 1; k < v.premiers; k++) {
            const int pa = v.parentsA[k];
            if (pa < 0 || pa >= k || v.place[pa] < 0) continue;
            const P3 u = repos[size_t(pa)].p, w = repos[size_t(k)].p;
            const float d = carre(u, w);
            if (d < 0.02f * 0.02f) continue;
            float t = ((mi.x - u.x) * (w.x - u.x) + (mi.y - u.y) * (w.y - u.y) + (mi.z - u.z) * (w.z - u.z)) / d;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const float e = carre(mi, {u.x + (w.x - u.x) * t, u.y + (w.y - u.y) * t, u.z + (w.z - u.z) * t}) - 0.0004f * std::min(1.f, d * 10);  // à égalité, le plus long
            if (e < mieux) mieux = e, os = pa;
        }
        if (os < 0) continue;
        c.pieces.push_back({os, {}});
        volume(l[i], repos[size_t(os)].inverse() * r, c.pieces.back().forme, nullptr);
    }
}
inline void ajouter(const Forme& de, const Repere& m, Forme& f) {
    for (const P3& p : de.sommets) f.sommets.push_back(m(p));
    f.faces.insert(f.faces.end(), de.faces.begin(), de.faces.end());
    for (const Gelule& g : de.gelules) f.gelules.push_back({m(g.a), m(g.b), g.r});
}
inline void lirePersonnage(const uint8_t* p, uint8_t* s, Corps& c, Forme& f) {
    squelette::Vue v;
    if (!squelette::ouvrir(s, v)) return;
    const auto partie = a<const uint8_t*>(v.s, 0x18);
    if (c.os != partie) {
        if (const uint8_t* b = chute(p)) attacher(b, v, c);
        else c = {}, c.os = partie;
    }
    for (const auto& q : c.pieces) {
        const int k = v.place[q.os];
        if (k >= 0 && k < v.places) ajouter(q.forme, repere(v.objet[k].q, v.objet[k].p), f);
    }
    if (!f.vide()) return;
    // Pas de volumes de chute (certains poissons) : une gélule par os, plus ou moins épaisse selon la taille de la bête.
    P3 h{-1e9f, -1e9f, -1e9f}, b{1e9f, 1e9f, 1e9f};
    for (int tour = 0; tour < 2; tour++) {
        const float r = std::clamp(0.06f * std::sqrt(carre(h, b)), 0.01f, 0.2f);
        for (int i = 1; i < v.premiers; i++) {
            const int pa = v.parentsA[i], k = v.place[i], kp = pa >= 0 ? v.place[pa] : -1;
            if (k < 0 || k >= v.places || kp < 0 || kp >= v.places) continue;
            const float *u = v.objet[k].p, *w = v.objet[kp].p;
            const P3 x{u[0], u[1], u[2]}, y{w[0], w[1], w[2]};
            if (!(carre(x, {}) < 400 && carre(x, y) < 4)) continue;
            if (tour) f.gelules.push_back({x, y, r});
            else h = {std::max(h.x, x.x), std::max(h.y, x.y), std::max(h.z, x.z)}, b = {std::min(b.x, x.x), std::min(b.y, x.y), std::min(b.z, x.z)};
        }
    }
}
/// La forme d'une entité, dans son repère. BOITE : le bas et le haut de son modèle. Vide si rien ne se lit.
inline void lire(const Entite& e, bool personnage, const P3* boite, Corps& c, Forme& f) {
    f.vider();
    const uint8_t* p = place::g_resoudre ? place::g_resoudre(&e) : nullptr;
    if (!p) return;
    if (personnage) {
        if (squelette::pret())
            if (uint8_t* s = squelette::de(e)) lirePersonnage(p, s, c, f);
        return;
    }
    const auto x = a<const uint8_t*>(p, 0x38);
    const auto q = x ? a<const uint8_t*>(x, 8) : nullptr;
    if (q) volumes(a<const uint8_t*>(q, 0x20), f, boite);
}
inline int g_fautes;
inline bool faute() { return g_fautes++, true; }
/// Sous garde : une entité peut partir pendant qu'on la lit. Trop de fautes : la boîte du modèle suffira.
inline void lireGarde(const Entite* e, bool personnage, const P3* boite, Corps* c, Forme* f) {
    __try {
        lire(*e, personnage, boite, *c, *f);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faute();
    }
}
/// La boîte d'un modèle. Fil du script.
inline bool boiteDe(uint64_t modele, P3* b) {
    alignas(16) float u[16]{}, v[16]{};  // plus de place que nécessaire : le jeu écrit dedans
    vh::appel(jeu::GET_MODEL_DIMENSIONS, modele, static_cast<void*>(u), static_cast<void*>(v));
    b[0] = {u[0], u[1], u[2]}, b[1] = {v[0], v[1], v[2]};
    return b[1].x > b[0].x && b[1].y > b[0].y && b[1].z > b[0].z && b[1].x - b[0].x < 300 && b[1].z - b[0].z < 300;
}

// ---------------------------------------------------------------- projeter, remplir, suivre le bord
// À l'écran, l'unité est la moitié de la hauteur de l'image : (0, 0) au milieu, y vers le bas. La largeur ne compte donc pas ici.
struct P2 { float x, y; };
struct Camera {
    Repere r;
    float zoom = 1;
    Camera(const Vec& p, const Vec& rot, float champ) : r(repere(p, rot)), zoom(1 / std::tan(std::clamp(champ, 1.f, 170.f) * 0.00872664626f)) {}
    /// Dans le repère de la caméra : x à droite, y devant, z en haut.
    P3 voir(const P3& v) const {
        const P3 d{v.x - r.p.x, v.y - r.p.y, v.z - r.p.z};
        return {d.x * r.x.x + d.y * r.x.y + d.z * r.x.z, d.x * r.y.x + d.y * r.y.y + d.z * r.y.z, d.x * r.z.x + d.y * r.z.y + d.z * r.z.z};
    }
    P2 ecran(const P3& v) const { return {zoom * v.x / v.y, -zoom * v.z / v.y}; }
};
constexpr float PRES = 0.05f, BORD_X = 2.7f, BORD_Y = 1.15f;  // au-delà, c'est hors de l'image même sur un écran très large
constexpr int COTE = 230, MARGE = 5;
using Boucle = std::vector<P2>;

struct Grille {
    int l = 0, h = 0;
    float pas = 1, x0 = 0, y0 = 0;
    std::vector<uint8_t> plein;
    std::vector<float> d, e;
    std::vector<uint16_t> dist;
    mutable std::vector<int> suite;
    /// Une face plate et sans creux ; une demi-case de plus tout autour, pour que le mince se voie.
    /// Chaque arête élargit, sur chacune de ses lignes, l'étendue de la face.
    void remplir(const P2* p, int n) {
        float haut = 1e9f, bas = -1e9f, gauche = 1e9f, droite = -1e9f;
        for (int i = 0; i < n; i++) haut = std::min(haut, p[i].y), bas = std::max(bas, p[i].y), gauche = std::min(gauche, p[i].x), droite = std::max(droite, p[i].x);
        if (bas < 0 || haut >= float(h) || droite < 0 || gauche >= float(l)) return;
        const int de = haut < 0 ? 0 : int(haut), a_ = bas >= float(h) ? h - 1 : int(bas);
        const int xg = gauche < 0 ? 0 : int(gauche), xd = droite >= float(l) ? l - 1 : int(droite);
        if (de == a_ || xg == xd) {  // une seule ligne ou une seule colonne : pleine
            for (int y = de; y <= a_; y++) memset(&plein[size_t(y) * size_t(l) + size_t(xg)], 1, size_t(xd - xg + 1));
            return;
        }
        float g[1024], dr[1024];
        if (a_ - de >= 1024) return;
        for (int y = de; y <= a_; y++) g[y - de] = 1e9f, dr[y - de] = -1e9f;
        for (int i = 0; i < n; i++) {
            const P2 *u = &p[i], *w = &p[i + 1 < n ? i + 1 : 0];
            if (u->y > w->y) std::swap(u, w);
            if (w->y < 0 || u->y >= float(h)) continue;
            const int ya = u->y < 0 ? 0 : int(u->y), yb = w->y >= float(h) ? h - 1 : int(w->y);
            const float k = w->y - u->y > 1e-6f ? (w->x - u->x) / (w->y - u->y) : 0;
            float x0_ = u->y < float(ya) ? u->x + (float(ya) - u->y) * k : u->x, bord = u->x + (float(ya + 1) - u->y) * k;
            for (int y = ya; y <= yb; y++, bord += k) {
                const float x1 = y == yb ? w->x : bord;
                g[y - de] = std::min(g[y - de], std::min(x0_, x1)), dr[y - de] = std::max(dr[y - de], std::max(x0_, x1));
                x0_ = x1;
            }
        }
        for (int y = de; y <= a_; y++) {
            const int x0i = g[y - de] < 0 ? 0 : int(g[y - de]), x1i = dr[y - de] >= float(l) ? l - 1 : int(dr[y - de]);
            if (dr[y - de] >= 0 && x1i >= x0i) memset(&plein[size_t(y) * size_t(l) + size_t(x0i)], 1, size_t(x1i - x0i + 1));
        }
    }
    void gelule(P2 u, float ru, P2 w, float rw) {
        const float r = std::max(ru, rw) + 0.5f, dx = w.x - u.x, dy = w.y - u.y, n = dx * dx + dy * dy;
        const int xa = std::max(0, int(std::min(u.x, w.x) - r)), xb = std::min(l - 1, int(std::max(u.x, w.x) + r));
        const int ya = std::max(0, int(std::min(u.y, w.y) - r)), yb = std::min(h - 1, int(std::max(u.y, w.y) + r));
        for (int y = ya; y <= yb; y++)
            for (int x = xa; x <= xb; x++) {
                const float cx = float(x) + 0.5f - u.x, cy = float(y) + 0.5f - u.y;
                float k = n > 1e-6f ? (cx * dx + cy * dy) / n : 0;
                k = k < 0 ? 0 : k > 1 ? 1 : k;
                const float ex = cx - dx * k, ey = cy - dy * k, q = ru + (rw - ru) * k + 0.5f;
                if (ex * ex + ey * ey <= q * q) plein[size_t(y) * size_t(l) + size_t(x)] = 1;
            }
    }
    /// La distance à la case VALEUR la plus proche, en cases (5 par case droite, 7 par case en biais). Le tour de la grille est vide.
    void distance(uint8_t valeur) {
        const int L = l;
        dist.assign(plein.size(), uint16_t(valeur ? 60000 : 0));
        for (int y = 1; y < h - 1; y++) {
            const uint8_t* p = &plein[size_t(y) * size_t(L)];
            uint16_t* q = &dist[size_t(y) * size_t(L)];
            for (int x = 1; x < L - 1; x++)
                q[x] = p[x] == valeur ? uint16_t(0) : uint16_t(std::min(std::min(q[x - 1], q[x - L]) + 5, std::min(q[x - L - 1], q[x - L + 1]) + 7));
        }
        for (int y = h - 2; y > 0; y--) {
            uint16_t* q = &dist[size_t(y) * size_t(L)];
            for (int x = L - 2; x > 0; x--)
                if (q[x]) q[x] = uint16_t(std::min<int>(q[x], std::min(std::min(q[x + 1], q[x + L]) + 5, std::min(q[x + L + 1], q[x + L - 1]) + 7)));
        }
    }
    /// Bouche les fentes et les petits trous de moins de R cases, et grossit le tout d'une case : un fil ne doit pas disparaître en
    /// s'adoucissant, et le trait se pose ainsi juste autour.
    void fermer(int r) {
        distance(1);
        for (size_t i = 0; i < plein.size(); i++) plein[i] = dist[i] <= r * 5;
        distance(0);
        for (size_t i = 0; i < plein.size(); i++) plein[i] = dist[i] > (r - 1) * 5;
    }
    /// Deux passes (1 2 1) dans chaque sens, soit (1 4 6 4 1) / 16.
    void adoucir() {
        const size_t L = size_t(l), n = plein.size();
        d.assign(n, 0), e.assign(n, 0);
        const uint8_t* p = plein.data();
        for (size_t i = 2; i + 2 < n; i++) e[i] = float(p[i - 2] + p[i + 2] + 4 * (p[i - 1] + p[i + 1]) + 6 * p[i]);
        for (size_t i = 2 * L; i + 2 * L < n; i++) d[i] = (e[i - 2 * L] + e[i + 2 * L] + 4 * (e[i - L] + e[i + L]) + 6 * e[i]) / 256;
    }
    /// Suit le bord des taches (là où l'adouci vaut un demi). Chaque arête coupée mène à une seule autre.
    void suivre(std::vector<Boucle>& o) const {
        const size_t L = size_t(l);
        suite.assign(size_t(l) * size_t(h) * 2, -1);  // arête horizontale 2i, verticale 2i+1
        auto V = [&](int x, int y) { return d[size_t(y) * L + size_t(x)]; };
        for (int y = 0; y + 1 < h; y++)
            for (int x = 0; x + 1 < l; x++) {
                const float* o4 = &d[size_t(y) * L + size_t(x)];
                if (o4[0] == o4[1] && o4[0] == o4[L] && o4[0] == o4[L + 1]) continue;
                const float v[4]{V(x, y), V(x + 1, y), V(x + 1, y + 1), V(x, y + 1)};
                const int c = (v[0] > 0.5f) | (v[1] > 0.5f) << 1 | (v[2] > 0.5f) << 2 | (v[3] > 0.5f) << 3;
                if (!c || c == 15) continue;
                const int i = int(size_t(y) * L) + x, H = 2 * i, D = 2 * (i + 1) + 1, B = 2 * (i + l), G = 2 * i + 1;
                auto va = [&](int de, int a_) { suite[size_t(de)] = a_; };  // la tache est à gauche du trajet
                const bool milieu = v[0] + v[1] + v[2] + v[3] > 2;
                switch (c) {
                case 1: va(G, H); break;
                case 2: va(H, D); break;
                case 3: va(G, D); break;
                case 4: va(D, B); break;
                case 5: if (milieu) va(G, B), va(D, H); else va(G, H), va(D, B); break;
                case 6: va(H, B); break;
                case 7: va(G, B); break;
                case 8: va(B, G); break;
                case 9: va(B, H); break;
                case 10: if (milieu) va(H, G), va(B, D); else va(H, D), va(B, G); break;
                case 11: va(B, D); break;
                case 12: va(D, G); break;
                case 13: va(D, H); break;
                case 14: va(H, G); break;
                }
            }
        for (size_t k = 0; k < suite.size(); k++) {
            if (suite[k] < 0) continue;
            Boucle b;
            for (int q = int(k); q >= 0;) {
                const int n = std::exchange(suite[size_t(q)], -1);
                if (n < 0) break;
                const int i = q >> 1, x = i % l, y = i / l;
                const float u = V(x, y), w = q & 1 ? V(x, y + 1) : V(x + 1, y), t = std::fabs(w - u) > 1e-6f ? (0.5f - u) / (w - u) : 0.5f;
                b.push_back({float(x) + 0.5f + (q & 1 ? 0 : t), float(y) + 0.5f + (q & 1 ? t : 0)});
                q = n;
            }
            o.push_back(std::move(b));
        }
    }
};
/// Moins de points, à ECART près (en cases).
inline void simplifier(const Boucle& b, size_t de, size_t a_, float ecart, Boucle& o) {
    const P2 u = b[de], w = b[a_ % b.size()];
    const float dx = w.x - u.x, dy = w.y - u.y, n = std::sqrt(dx * dx + dy * dy);
    size_t loin = de;
    float mieux = ecart;
    for (size_t i = de + 1; i < a_; i++) {
        const float x = b[i].x - u.x, y = b[i].y - u.y, d = n > 1e-4f ? std::fabs(x * dy - y * dx) / n : std::sqrt(x * x + y * y);
        if (d > mieux) mieux = d, loin = i;
    }
    if (loin == de) return o.push_back(u);
    simplifier(b, de, loin, ecart, o), simplifier(b, loin, a_, ecart, o);
}
inline float aire(const Boucle& b) {
    float s = 0;
    for (size_t i = 0; i < b.size(); i++) { const P2 u = b[i], w = b[(i + 1) % b.size()]; s += u.x * w.y - w.x * u.y; }
    return s / 2;
}

/// Le contour de F (repère de l'entité, placée en M) vu par C. Rend le nombre de boucles ; 0 : rien dans l'image.
inline int contour(const Forme& f, const Repere& m, const Camera& c, bool trous, std::vector<Boucle>& o) {
    static thread_local std::vector<P2> pts;
    static thread_local std::vector<int> faces;
    struct G2 { P2 a, b; float ra, rb; };
    static thread_local std::vector<G2> gelules;
    static thread_local Grille g;
    o.clear(), pts.clear(), faces.clear(), gelules.clear();
    float xa = 1e9f, xb = -1e9f, ya = 1e9f, yb = -1e9f;
    auto borne = [&](P2 p, float r) { xa = std::min(xa, p.x - r), xb = std::max(xb, p.x + r), ya = std::min(ya, p.y - r), yb = std::max(yb, p.y + r); };
    size_t i0 = 0;
    P3 q[32];
    for (const int n : f.faces) {
        if (n > 24) { i0 += size_t(n); continue; }
        for (int i = 0; i < n; i++) q[i] = c.voir(m(f.sommets[i0 + size_t(i)]));
        i0 += size_t(n);
        int k = 0;
        for (int i = 0; i < n; i++) {  // la part qui est devant la caméra
            const P3 &u = q[i], &w = q[(i + 1) % n];
            if (u.y >= PRES) pts.push_back(c.ecran(u)), borne(pts.back(), 0), k++;
            if ((u.y >= PRES) != (w.y >= PRES)) {
                const float t = (PRES - u.y) / (w.y - u.y);
                pts.push_back(c.ecran({u.x + (w.x - u.x) * t, PRES, u.z + (w.z - u.z) * t})), borne(pts.back(), 0), k++;
            }
        }
        if (k > 2) faces.push_back(k); else pts.resize(pts.size() - size_t(k));
    }
    for (const Gelule& x : f.gelules) {
        P3 u = c.voir(m(x.a)), w = c.voir(m(x.b));
        if (u.y < PRES && w.y < PRES) continue;
        if (u.y < PRES || w.y < PRES) {
            const float t = (PRES - u.y) / (w.y - u.y);
            (u.y < PRES ? u : w) = {u.x + (w.x - u.x) * t, PRES, u.z + (w.z - u.z) * t};
        }
        gelules.push_back({c.ecran(u), c.ecran(w), std::min(4.f, c.zoom * x.r / u.y), std::min(4.f, c.zoom * x.r / w.y)});
        borne(gelules.back().a, gelules.back().ra), borne(gelules.back().b, gelules.back().rb);
    }
    xa = std::max(xa, -BORD_X), xb = std::min(xb, BORD_X), ya = std::max(ya, -BORD_Y), yb = std::min(yb, BORD_Y);
    if (xb <= xa || yb <= ya) return 0;
    g.pas = std::max({xb - xa, yb - ya, 0.012f}) / COTE;
    g.pas = std::max(g.pas, 0.0008f);  // plus fin qu'un point de l'écran ne sert à rien
    g.l = int(std::ceil((xb - xa) / g.pas)) + 2 * MARGE, g.h = int(std::ceil((yb - ya) / g.pas)) + 2 * MARGE;
    g.x0 = xa - MARGE * g.pas, g.y0 = ya - MARGE * g.pas;
    g.plein.assign(size_t(g.l) * size_t(g.h), 0);
    auto case_ = [&](P2 p) { return P2{(p.x - g.x0) / g.pas, (p.y - g.y0) / g.pas}; };
    size_t i1 = 0;
    for (const int n : faces) {
        for (int i = 0; i < n; i++) pts[i1 + size_t(i)] = case_(pts[i1 + size_t(i)]);
        g.remplir(&pts[i1], n), i1 += size_t(n);
    }
    for (const G2& x : gelules) g.gelule(case_(x.a), x.ra / g.pas, case_(x.b), x.rb / g.pas);
    g.fermer(3), g.adoucir(), g.suivre(o);
    std::vector<Boucle> gardees;
    for (Boucle& b : o) {
        const float s = -aire(b);  // une tache tourne dans l'autre sens que ses trous
        if (b.size() < 4 || std::fabs(s) < 6 || (s < 0 && (!trous || -s < 0.004f * float(g.l * g.h)))) continue;
        Boucle r;
        simplifier(b, 0, b.size() / 2, 0.8f, r), simplifier(b, b.size() / 2, b.size(), 0.8f, r);  // les marches des cases font une ligne droite
        for (P2& p : r) p = {g.x0 + p.x * g.pas, g.y0 + p.y * g.pas};
        gardees.push_back(std::move(r));
    }
    // Les plus grandes d'abord ; au-delà d'une vingtaine, ce sont des miettes.
    std::sort(gardees.begin(), gardees.end(), [](const Boucle& u, const Boucle& w) { return std::fabs(aire(u)) > std::fabs(aire(w)); });
    if (gardees.size() > 20) gardees.resize(20);
    o.swap(gardees);
    return int(o.size());
}
/// « x,y,x,y;x,y... » en dix-millièmes.
/// Un point de l'image est-il dedans ? Les trous comptent.
inline bool dedans(const std::vector<Boucle>& l, P2 p) {
    bool o = false;
    for (const Boucle& b : l)
        for (size_t i = 0, j = b.size() - 1; i < b.size(); j = i++)
            if ((b[i].y > p.y) != (b[j].y > p.y) && p.x < b[i].x + (b[j].x - b[i].x) * (p.y - b[i].y) / (b[j].y - b[i].y)) o = !o;
    return o;
}
/// À quelle distance de son bord est un point, en demi-hauteurs d'image.
inline float bord(const std::vector<Boucle>& l, P2 p) {
    float m = 1e9f;
    for (const Boucle& b : l)
        for (size_t i = 0, j = b.size() - 1; i < b.size(); j = i++) {
            const float dx = b[i].x - b[j].x, dy = b[i].y - b[j].y, n = dx * dx + dy * dy;
            const float t = n > 1e-12f ? std::clamp(((p.x - b[j].x) * dx + (p.y - b[j].y) * dy) / n, 0.f, 1.f) : 0, ex = p.x - b[j].x - dx * t, ey = p.y - b[j].y - dy * t;
            m = std::min(m, ex * ex + ey * ey);
        }
    return std::sqrt(m);
}
inline void ecrire(const std::vector<Boucle>& l, std::string& s) {
    char t[32];
    for (size_t i = 0; i < l.size(); i++) {
        if (i) s += ';';
        for (size_t k = 0; k < l[i].size(); k++) {
            const int n = snprintf(t, sizeof t, k ? ",%d,%d" : "%d,%d", int(std::lround(l[i][k].x * 10000)), int(std::lround(l[i][k].y * 10000)));
            s.append(t, size_t(n));
        }
    }
}
}  // namespace silhouette
