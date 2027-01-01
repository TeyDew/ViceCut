// Des traits, des faces et des noms dans l'image du jeu : les lampes et les caméras du film, comme celles du mode photo, et le contour de
// ce qui est choisi.
//
// Le jeu n'a pas de fonction qui trace. Son mode photo dessine les siennes lui-même, sans objet ni modèle (rien n'apparaît
// dans ses réserves quand on change de lampe). On fait pareil : ViceHook donne la main dans l'image juste avant qu'elle parte à l'écran
// (presentRegister, Direct3D 12). La copie qu'en montre l'éditeur les a donc aussi.
//
// Le fil du jeu remplit un dessin par image, dans le monde et non à l'écran. Celui de l'affichage le place, à chaque image affichée, comme le
// voyait la caméra à cet instant : la carte peut inventer trois images entre deux du jeu (display.h), et le dessin doit avancer dans chacune.
// Rien n'est tracé en plein écran ni quand l'éditeur est fermé : le film n'en a jamais.
#pragma once
#include "display.h"
#include "axes.h"
#include "labels.h"
#include "export_frames.h"
#include "frozen_image.h"
#include "mask.h"
#include "vicehook.h"

#include <d3d12.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <vector>

namespace trace {
#include "shaders/overlay_pixel.h"
#include "shaders/overlay_vertex.h"

struct Sommet { float x, y, d, demi; uint32_t c, image, taille; };
struct Presente {
    uint32_t taille;
    void *chaine, *file, *carte, *liste, *image;
    uint64_t rtv;
    int l, h;
    uint32_t format;
};
constexpr uint32_t couleur(uint32_t rvb, float a) { return ((rvb >> 16) & 255) | (rvb & 0xFF00) | ((rvb & 255) << 16) | (uint32_t(a * 255 + 0.5f) << 24); }

// ---------------------------------------------------------------- ce que voit la caméra
struct V3 { float x, y, z; };
inline V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(const V3& a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float long_(const V3& a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
/// Une place et ses axes : à droite, devant, en haut.
struct Repere {
    V3 p, d, a, h;
    Repere(const Vec& o, const Vec& r) {
        const lecture::Axes m = lecture::axes(r);
        p = {o.x, o.y, o.z}, d = {m.m[0][0], m.m[1][0], m.m[2][0]}, a = {m.m[0][1], m.m[1][1], m.m[2][1]}, h = {m.m[0][2], m.m[1][2], m.m[2][2]};
    }
    V3 operator()(float x, float y, float z) const { return p + d * x + a * y + h * z; }
};

inline std::atomic<int> g_large{2560}, g_haut{1440};
inline std::atomic<ULONGLONG> g_vuA{0};
inline std::atomic<long> g_montres{0}, g_ratees{0};
inline std::atomic<int> g_retard{1};  // de combien d'images le rendu suit le fil du jeu
inline const char* g_pourquoi = "pas encore demandé";
inline int g_abonne = 0;

/// D'où l'on voit.
struct Oeil {
    V3 o{}, d{1, 0, 0}, a{0, 1, 0}, h{0, 0, 1};
    float champ = 50;
    V3 voir(const V3& p) const { const V3 q = p - o; return {q.x * d.x + q.y * d.y + q.z * d.z, q.x * a.x + q.y * a.y + q.z * a.z, q.x * h.x + q.y * h.y + q.z * h.z}; }
};
inline V3 vers(const V3& a, const V3& b, float u) { return a + (b - a) * u; }
inline V3 droit(const V3& v) { const float n = long_(v); return n > 1e-6f ? v * (1 / n) : v; }
/// Entre deux images qui se suivent. Un changement de plan ne se traverse pas : c'est l'une ou l'autre.
inline bool memePlan(const Oeil& x, const Oeil& y) { return long_(x.o - y.o) < 8 && x.a.x * y.a.x + x.a.y * y.a.y + x.a.z * y.a.z > 0.8f && std::fabs(x.champ - y.champ) < 15; }
inline Oeil entre(const Oeil& x, const Oeil& y, float u) {
    Oeil r;
    r.o = vers(x.o, y.o, u), r.a = droit(vers(x.a, y.a, u)), r.d = vers(x.d, y.d, u), r.champ = x.champ + (y.champ - x.champ) * u;
    r.d = droit(r.d - r.a * (r.d.x * r.a.x + r.d.y * r.a.y + r.d.z * r.a.z));
    r.h = {r.d.y * r.a.z - r.d.z * r.a.y, r.d.z * r.a.x - r.d.x * r.a.z, r.d.x * r.a.y - r.d.y * r.a.x};
    return r;
}

/// Le dessin d'une image, dans le monde.
class Dessin {
public:
    enum Quoi : uint8_t { Trait, Point, Face, Nom };
    /// N points à partir de I. Un nom : l'écart de son coin au point, en pixels, est dans (epais, haut).
    struct Forme { Quoi quoi; uint8_t n; uint32_t i, c; float epais, haut; int nom; };
    /// Ce qui bouge d'un bloc : on le retrouve d'une image à l'autre par son numéro.
    struct Groupe { uint32_t cle, forme, point; V3 ancre; };
    struct Cible { uint32_t cle; float x, y, l, h; };  // une étiquette, en pixels de l'image, pour que la page sache où l'on clique
    std::vector<V3> p;
    std::vector<Forme> f;
    std::vector<Groupe> g;
    std::vector<etiquette::Image> noms;
    std::vector<Cible> cibles;
    Oeil oeil;
    long rang = -1;
    bool marque = false;   // ce qui est choisi est aussi marqué dans le jeu : sa forme exacte remplace le contour
    uint32_t contour = 0;  // le groupe qu'elle remplace
    V3 centre{};

    void debut(const Vec& o, const Vec& r, float champ) {
        p.clear(), f.clear(), g.clear(), noms.clear(), cibles.clear(), marque = false;
        const Repere v(o, r);
        oeil = {v.p, v.d, v.a, v.h, std::max(1.f, champ)};
        l2 = float(g_large) / 2, h2 = float(g_haut) / 2, zoom = h2 / std::tan(oeil.champ / 2 / 57.29578f), ech = std::max(0.5f, h2 / 720);
    }
    void groupe(uint32_t cle, const V3& ancre) { g.push_back({cle, uint32_t(f.size()), uint32_t(p.size()), ancre}); }
    void groupe(uint32_t cle, const Vec& ancre) { groupe(cle, V3{ancre.x, ancre.y, ancre.z}); }
    float demi() const { return h2; }
    float loin(const V3& q) const { return long_(q - oeil.o); }
    /// Combien de pixels fait un mètre, là-bas.
    float parMetre(const V3& q) const { return zoom / std::max(0.05f, loin(q)); }
    float pixels() const { return ech; }
    /// EPAIS en pixels d'une image de 1440 de haut.
    void ligne(const V3& a, const V3& b, uint32_t c, float epais = 2) { if (const V3 q[2]{a, b}; f.size() < MAX) mettre(Trait, q, 2, c, epais); }
    void point(const V3& a, uint32_t c, float cote) { if (f.size() < MAX) mettre(Point, &a, 1, c, cote); }
    /// Une face plate, sans creux.
    void face(const V3* q, int n, uint32_t c) { if (n >= 3 && n <= 16 && f.size() < MAX) mettre(Face, q, n, c, 0); }
    /// Un disque face à nous, et son bord. RAYON en pixels d'une image de 1440 de haut.
    void disque(const V3& m, float rayon, uint32_t c, uint32_t bord, float epais, int n = 14, float tourne = 0) {
        const float r = rayon * ech / parMetre(m);
        V3 q[16];
        for (int i = 0; i < n; i++) { const float x = 6.2831853f * float(i) / float(n) + tourne; q[i] = m + oeil.d * (std::cos(x) * r) + oeil.h * (std::sin(x) * r); }
        if (c >> 24) face(q, n, c);
        for (int i = 0; i < n; i++) ligne(q[i], q[(i + 1) % n], bord, epais);
    }
    /// Un point de l'image (en hauteurs de demi-image depuis le milieu, vers le haut), à cette distance devant nous.
    V3 dansLeMonde(float x, float y, float profond) const { const float k = h2 / zoom * profond; return oeil.o + oeil.a * profond + oeil.d * (x * k) + oeil.h * (y * k); }
    /// Un nom à côté de A : son milieu à (DX, DY) pixels de lui, vers la droite et le bas. Il se pousse si un autre est déjà là. CLE : 0 si l'on n'y clique pas.
    void nom(const V3& a, float dx, float dy, etiquette::Image image, uint32_t cle, bool pousse = true) {
        const V3 v = oeil.voir(a);
        if (v.y < PRES || !image || f.size() >= MAX) return;
        const float l = float(image->l), h = float(image->h), x = l2 + v.x / v.y * zoom, y = h2 - v.z / v.y * zoom;
        if (x < -l || x > 2 * l2 + l || y < -h * 2 || y > 2 * h2 + h * 2) return;
        float X = std::clamp(x + dx - l / 2, 4.f, std::max(4.f, 2 * l2 - l - 4)), Y = std::clamp(y + dy - h / 2, 4.f, std::max(4.f, 2 * h2 - h - 4));
        const float sens = dy < 0 ? -1.f : 1.f;
        for (int tour = 0; pousse && tour < 8; tour++) {
            bool libre = true;
            for (const Cible& c : cibles) if (X < c.x + c.l && X + l > c.x && Y < c.y + c.h && Y + h > c.y) { Y = sens < 0 ? c.y - h - 3 * ech : c.y + c.h + 3 * ech, libre = false; break; }
            if (libre) break;
        }
        mettre(Nom, &a, 1, 0xFFFFFFFF, X - x), f.back().haut = Y - y, f.back().nom = int(noms.size());
        noms.push_back(std::move(image));
        if (pousse) cibles.push_back({cle, X, Y, l, h});
    }
    static constexpr float PRES = 0.06f;

private:
    static constexpr size_t MAX = 12000;
    float l2 = 1280, h2 = 720, zoom = 1000, ech = 1;
    void mettre(Quoi quoi, const V3* q, int n, uint32_t c, float epais) {
        if (g.empty()) groupe(0, V3{});
        f.push_back({quoi, uint8_t(n), uint32_t(p.size()), c, epais, 0, -1}), p.insert(p.end(), q, q + n);
    }
};

// ---------------------------------------------------------------- du monde à l'écran
/// Un dessin vu d'un œil, en triangles. Sur le fil de l'affichage.
class Projete {
public:
    std::vector<Sommet> s;
    struct Pose { size_t sommet; etiquette::Image image; };
    std::vector<Pose> noms;
    void debut(const Oeil& o, int l, int h) {
        s.clear(), noms.clear(), oeil = o;
        l2 = float(l) / 2, h2 = float(h) / 2, zoom = h2 / std::tan(o.champ / 2 / 57.29578f), ech = std::max(0.5f, h2 / 720);
    }
    /// D : le dessin ; AVANT : celui d'avant, ou nul ; U : la part du chemin de l'un à l'autre.
    void tout(const Dessin& d, const Dessin* avant, float u, uint32_t sans = 0) {
        for (size_t k = 0; k < d.g.size(); k++) {
            const auto& g = d.g[k];
            const uint32_t finF = k + 1 < d.g.size() ? d.g[k + 1].forme : uint32_t(d.f.size()), finP = k + 1 < d.g.size() ? d.g[k + 1].point : uint32_t(d.p.size());
            // Le même objet à l'image d'avant : ses points un par un s'il a la même forme, sinon tout d'un bloc.
            const Dessin::Groupe* q = nullptr;
            uint32_t finQ = 0;
            if (avant && g.cle) for (size_t j = 0; j < avant->g.size(); j++) if (avant->g[j].cle == g.cle) { q = &avant->g[j], finQ = j + 1 < avant->g.size() ? avant->g[j + 1].point : uint32_t(avant->p.size()); break; }
            const bool unParUn = q && finQ - q->point == finP - g.point;
            const V3 bloc = q && !unParUn ? (q->ancre - g.ancre) * (1 - u) : V3{};
            for (uint32_t i = g.forme; i < finF; i++) {
                const auto& f = d.f[i];
                V3 v[16];
                for (int j = 0; j < f.n; j++) v[j] = unParUn ? vers(avant->p[q->point + (f.i - g.point) + uint32_t(j)], d.p[f.i + uint32_t(j)], u) : d.p[f.i + uint32_t(j)] + bloc;
                if (sans && g.cle == sans && f.quoi != Dessin::Nom) continue;
                if (f.quoi == Dessin::Trait) ligne(v[0], v[1], f.c, f.epais);
                else if (f.quoi == Dessin::Point) point(v[0], f.c, f.epais);
                else if (f.quoi == Dessin::Face) face(v, f.n, f.c);
                else nom(v[0], f.epais, f.haut, d.noms[size_t(f.nom)]);
            }
        }
    }

    /// Le masque du jeu (mask.h), pris de DE et montré d'ici : posé à plat à la distance de son milieu, il suit la vue et l'objet.
    bool masquer(const masque::Copie& m, const Oeil& de, const V3& la, const V3& ici, uint32_t c) {
        const float loin = oeil.voir(ici).y;
        if (loin < PRES || de.voir(la).y < PRES) return false;
        const float zoomDe = h2 / std::tan(de.champ / 2 / 57.29578f), pas = 0.2f * loin;
        float e[3][2], q[3][2];
        for (int i = 0; i < 3; i++) {
            const V3 v = (i == 1 ? de.d : i == 2 ? de.h : V3{}) * pas, x = de.voir(la + v), y = oeil.voir(ici + v);
            if (x.y < PRES || y.y < PRES) return false;
            e[i][0] = l2 + x.x / x.y * zoomDe, e[i][1] = h2 - x.z / x.y * zoomDe, q[i][0] = l2 + y.x / y.y * zoom, q[i][1] = h2 - y.z / y.y * zoom;
        }
        const float ax = e[1][0] - e[0][0], ay = e[1][1] - e[0][1], bx = e[2][0] - e[0][0], by = e[2][1] - e[0][1], det = ax * by - ay * bx;
        if (std::fabs(det) < 1e-3f) return false;
        Sommet s4[4];
        for (int k = 0; k < 4; k++) {
            const float X = k & 1 ? float(m.l) : 0, Y = k & 2 ? float(m.h) : 0, dx = float(m.x) + X - e[0][0], dy = float(m.y) + Y - e[0][1];
            const float u = (dx * by - dy * bx) / det, v = (ax * dy - ay * dx) / det;
            const float x = q[0][0] + u * (q[1][0] - q[0][0]) + v * (q[2][0] - q[0][0]), y = q[0][1] + u * (q[1][1] - q[0][1]) + v * (q[2][1] - q[0][1]);
            s4[k] = {x / l2 - 1, 1 - y / h2, X, Y, c, 0, 0xFFFFFFFF};
        }
        for (const int k : {0, 1, 2, 2, 1, 3}) s.push_back(s4[k]);
        return true;
    }

private:
    static constexpr float PRES = Dessin::PRES;
    static constexpr size_t MAX = 70000;
    Oeil oeil;
    float l2 = 1280, h2 = 720, zoom = 1000, ech = 1;
    void ligne(const V3& p, const V3& q, uint32_t c, float epais) {
        V3 u = oeil.voir(p), v = oeil.voir(q);
        if (u.y < PRES && v.y < PRES) return;
        if (u.y < PRES) u = v + (u - v) * ((v.y - PRES) / (v.y - u.y));
        if (v.y < PRES) v = u + (v - u) * ((u.y - PRES) / (u.y - v.y));
        trait(u.x / u.y * zoom, u.z / u.y * zoom, v.x / v.y * zoom, v.z / v.y * zoom, c, epais);
    }
    void trait(float x0, float y0, float x1, float y1, uint32_t c, float epais) {
        if (!borner(x0, y0, x1, y1) || s.size() > MAX) return;
        float dx = x1 - x0, dy = y1 - y0;
        const float n = std::sqrt(dx * dx + dy * dy);
        if (n < 0.01f) return;
        const float demi = std::max(0.5f, epais * ech / 2), k = demi + 1;
        dx /= n, dy /= n;
        x0 -= dx * 0.5f, y0 -= dy * 0.5f, x1 += dx * 0.5f, y1 += dy * 0.5f;
        const float nx = -dy * k, ny = dx * k;
        const Sommet q[4]{{(x0 + nx) / l2, (y0 + ny) / h2, k, demi, c, 0, 0}, {(x0 - nx) / l2, (y0 - ny) / h2, -k, demi, c, 0, 0}, {(x1 + nx) / l2, (y1 + ny) / h2, k, demi, c, 0, 0}, {(x1 - nx) / l2, (y1 - ny) / h2, -k, demi, c, 0, 0}};
        for (const int i : {0, 1, 2, 2, 1, 3}) s.push_back(q[i]);
    }
    void face(const V3* p, int n, uint32_t c) {
        V3 l[40];
        int m = 0;
        for (int i = 0; i < n; i++) {
            const V3 u = oeil.voir(p[i]), v = oeil.voir(p[(i + 1) % n]);
            if (u.y >= PRES) l[m++] = u;
            if ((u.y >= PRES) != (v.y >= PRES)) l[m++] = u + (v - u) * ((PRES - u.y) / (v.y - u.y));
        }
        if (m < 3 || s.size() > MAX) return;
        for (int i = 0; i < m; i++) l[i] = {l[i].x / l[i].y * zoom / l2, l[i].z / l[i].y * zoom / h2, 0};
        for (int i = 0; i < m; i++) if (std::fabs(l[i].x) > 200 || std::fabs(l[i].y) > 200) return;
        for (int i = 2; i < m; i++) for (const V3& q : {l[0], l[i - 1], l[i]}) s.push_back({q.x, q.y, 0, 9, c, 0, 0});
    }
    void point(const V3& p, uint32_t c, float cote) {
        const V3 u = oeil.voir(p);
        if (u.y < PRES) return;
        const float x = u.x / u.y * zoom, y = u.z / u.y * zoom, k = std::max(0.1f, cote * ech / 2 - 0.5f);
        trait(x - k, y, x + k, y, c, cote);
    }
    void nom(const V3& p, float dx, float dy, const etiquette::Image& i) {
        const V3 u = oeil.voir(p);
        if (u.y < PRES || s.size() > MAX) return;
        const float l = float(i->l), h = float(i->h), x = u.x / u.y * zoom + dx, y = u.z / u.y * zoom - dy;
        const uint32_t t = uint32_t(i->l) | uint32_t(i->h) << 16;
        const Sommet q[4]{{(x - 1) / l2, (y + 1) / h2, -1, -1, 0xFFFFFFFF, 0, t}, {(x - 1) / l2, (y - h - 1) / h2, -1, h + 1, 0xFFFFFFFF, 0, t}, {(x + l + 1) / l2, (y + 1) / h2, l + 1, -1, 0xFFFFFFFF, 0, t}, {(x + l + 1) / l2, (y - h - 1) / h2, l + 1, h + 1, 0xFFFFFFFF, 0, t}};
        noms.push_back({s.size(), i});
        for (const int k : {0, 1, 2, 2, 1, 3}) s.push_back(q[k]);
    }
    /// Coupe le trait à un peu plus que l'image ; faux s'il n'y passe pas.
    bool borner(float& x0, float& y0, float& x1, float& y1) const {
        const float X = l2 + 50, Y = h2 + 50, dx = x1 - x0, dy = y1 - y0;
        float a0 = 0, a1 = 1;
        for (const auto& [p, q] : {std::pair{-dx, x0 + X}, {dx, X - x0}, {-dy, y0 + Y}, {dy, Y - y0}}) {
            if (std::fabs(p) < 1e-6f) { if (q < 0) return false; continue; }
            const float r = q / p;
            if (p < 0) a0 = std::max(a0, r); else a1 = std::min(a1, r);
        }
        if (!(a0 <= a1)) return false;
        x1 = x0 + dx * a1, y1 = y0 + dy * a1, x0 += dx * a0, y0 += dy * a0;
        return true;
    }
};

// ---------------------------------------------------------------- du fil du jeu à celui de l'affichage
constexpr int FILE_ = 12;
inline std::mutex g_verrou;
inline Dessin g_file[FILE_];
inline ULONGLONG g_donneA;
inline std::atomic<long> g_rang{0};
inline void donner(Dessin& d) {
    std::lock_guard<std::mutex> g(g_verrou);
    d.rang = g_rang + 1;
    std::swap(g_file[size_t(d.rang) % FILE_], d), g_rang++, g_donneA = GetTickCount64();
}
/// Des images du jeu sont passées sans nous : leur rang aussi. Sans ça, l'écart entre les deux comptes changeait à chacune, et l'export photographiait l'image d'à côté.
inline void sauter(long n) { g_rang += n; }
/// Le rang de l'image que le jeu prépare, même quand nous n'y sommes pas passés.
inline long rangVivant() { return g_rang + cadence::enAttente(); }
/// Celui que montre l'image affichée. SU : display.h le connaît ; sinon, le rendu suit le jeu de près.
inline double rangMontre(bool su, double r) { return (su ? r : double(rangVivant())) - double(g_retard); }
/// Sans repère (le jeu derrière une autre fenêtre), le rang se lit pendant que le fil du jeu l'avance : parfois un cran trop haut, puis deux fois le même, et
/// l'export perdait celui d'entre les deux. Une image affichée est alors une image du jeu : on compte, calé sur le plus bas des derniers écarts.
inline long suivi(long r, bool compte) {
    static long ecarts[16], n;
    if (!compte) return n = 0, r;
    const long t = n++, e = r - t;
    if (!t) std::fill(ecarts, ecarts + 16, e);
    for (long& x : ecarts) x = std::max(x, e - 1);  // plus d'un cran : des images du jeu n'ont vraiment pas été affichées
    ecarts[t % 16] = e;
    return t + *std::min_element(ecarts, ecarts + 16);
}
inline void effacer() {
    std::lock_guard<std::mutex> g(g_verrou);
    for (auto& f : g_file) f = {};
}
inline double g_vise;  // labo : le rang que montrait la dernière image affichée
/// La forme exacte à montrer avec, si le jeu l'a donnée.
struct Forme { ID3D12Resource* r = nullptr; uint32_t l = 0, h = 0, pas = 0; };
inline std::atomic<long> g_exactes{0}, g_voisines{0}, g_replis{0};  // labo : la forme de cette image, celle d'une image voisine, aucune
/// Le dessin du rang R, entre deux images du jeu s'il le faut. IMAGE : de combien le numéro de l'image du jeu dépasse le rang. Verrou tenu.
inline bool projeter(Projete& o, double r, int l, int h, long image = 0, Forme* forme = nullptr) {
    const long b = long(std::ceil(r - 1e-4));
    auto un = [](long k) -> const Dessin* { return k > 0 && g_file[size_t(k) % FILE_].rang == k ? &g_file[size_t(k) % FILE_] : nullptr; };
    const Dessin *B = un(b), *A = un(b - 1);
    if (!B && !(B = A)) return false;
    const float u = float(r - double(b - 1));
    if (!A || A == B || u > 0.999f) A = nullptr;
    if (A && !memePlan(A->oeil, B->oeil)) { if (u < 0.5f) B = A; A = nullptr; }
    if (B->f.empty() && !B->marque && !(A && A->marque)) return false;
    o.debut(A ? entre(A->oeil, B->oeil, u) : B->oeil, l, h);
    bool exacte = false;
    if (const Dessin* la = B->marque ? B : A; forme && la && la->marque) {
        std::lock_guard<std::mutex> g(masque::g_verrou);
        // La plus proche dans le temps : il en manque parfois une, et sa voisine, ramenée à la vue de cette image, ne s'en distingue pas.
        const long pres = std::lround(r);
        for (int i = 0; i < 2 * masque::NB && !exacte; i++) {
            const Dessin* x = un(pres + (i & 1 ? -(i + 1) / 2 : i / 2));
            const masque::Copie* m = x && x->marque ? masque::de(x->rang + image) : nullptr;
            if (!m) continue;
            const float bat = 0.15f + 0.05f * float(std::sin(double(GetTickCount64() % 1600) / 1600 * 6.283185307));
            exacte = o.masquer(*m, x->oeil, x->centre, A && A->marque && B->marque ? vers(A->centre, B->centre, u) : la->centre, couleur(0xFF8DB7, bat));
            if (exacte) *forme = {m->r, m->l, m->h, m->pas}, (i > 1 ? g_voisines : g_exactes)++;
        }
        if (!exacte) g_replis++;
    }
    o.tout(*B, A, u, exacte || (forme && masque::seul()) ? B->contour : 0);
    return !o.s.empty();
}

// ---------------------------------------------------------------- le rendu
constexpr UINT TAMPONS = 24, PLACE = 1 << 21;  // six images du jeu d'avance, quatre fois affichées : la carte a toujours fini avec celui que l'on réécrit
inline ID3D12Device* g_carte;
inline ID3D12RootSignature* g_racine;
inline ID3D12PipelineState* g_etat;
inline ID3D12Resource* g_tampon;
inline uint8_t* g_octets;
inline uint32_t g_format;
inline UINT g_tour;
inline bool g_refuse;
inline std::mutex g_rendu;
inline void lacher() {
    if (g_tampon) g_tampon->Release();
    if (g_etat) g_etat->Release();
    if (g_racine) g_racine->Release();
    g_tampon = nullptr, g_etat = nullptr, g_racine = nullptr, g_carte = nullptr, g_octets = nullptr;
}
inline bool preparer(ID3D12Device* c, uint32_t format) {
    if (c == g_carte && format == g_format) return !g_refuse;
    g_refuse = true;
    if (g_carte) return g_pourquoi = "la carte ou le format d'image a changé", false;  // l'ancien sert peut-être encore : on n'y touche plus
    g_carte = c, g_format = format;
    const auto ecrire = reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeRootSignature"));
    if (!ecrire) return g_pourquoi = "d3d12.dll", false;
    D3D12_ROOT_PARAMETER lus[3]{{D3D12_ROOT_PARAMETER_TYPE_SRV, {}, D3D12_SHADER_VISIBILITY_PIXEL}, {D3D12_ROOT_PARAMETER_TYPE_SRV, {}, D3D12_SHADER_VISIBILITY_PIXEL}, {D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS, {}, D3D12_SHADER_VISIBILITY_PIXEL}};
    lus[0].Descriptor = {0, 0}, lus[1].Descriptor = {1, 0}, lus[2].Constants = {0, 0, 4};
    D3D12_ROOT_SIGNATURE_DESC r{3, lus, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
    ID3DBlob* o = nullptr;
    if (FAILED(ecrire(&r, D3D_ROOT_SIGNATURE_VERSION_1, &o, nullptr)) || !o) return g_pourquoi = "signature", false;
    const HRESULT hr = c->CreateRootSignature(0, o->GetBufferPointer(), o->GetBufferSize(), IID_PPV_ARGS(&g_racine));
    o->Release();
    if (FAILED(hr)) return g_pourquoi = "signature refusée", false;
    const D3D12_INPUT_ELEMENT_DESC e[]{{"PLACE", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                                       {"BORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                                       {"COULEUR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                                       {"IMAGE", 0, DXGI_FORMAT_R32G32_UINT, 0, 20, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};
    D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};
    p.pRootSignature = g_racine, p.VS = {g_sommet, sizeof g_sommet}, p.PS = {g_point, sizeof g_point};
    auto& m = p.BlendState.RenderTarget[0];
    m.BlendEnable = TRUE, m.SrcBlend = D3D12_BLEND_SRC_ALPHA, m.DestBlend = D3D12_BLEND_INV_SRC_ALPHA, m.BlendOp = D3D12_BLEND_OP_ADD;
    m.SrcBlendAlpha = D3D12_BLEND_ZERO, m.DestBlendAlpha = D3D12_BLEND_ONE, m.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    m.RenderTargetWriteMask = 7;  // l'opacité de l'image du jeu reste la sienne
    p.SampleMask = ~0u, p.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID, p.RasterizerState.CullMode = D3D12_CULL_MODE_NONE, p.RasterizerState.DepthClipEnable = TRUE;
    p.InputLayout = {e, 4}, p.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE, p.NumRenderTargets = 1, p.RTVFormats[0] = DXGI_FORMAT(format), p.SampleDesc.Count = 1;
    if (FAILED(c->CreateGraphicsPipelineState(&p, IID_PPV_ARGS(&g_etat)))) return g_pourquoi = "tracé refusé", false;
    D3D12_HEAP_PROPERTIES t{D3D12_HEAP_TYPE_UPLOAD, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
    D3D12_RESOURCE_DESC b{D3D12_RESOURCE_DIMENSION_BUFFER, 0, UINT64(TAMPONS) * PLACE, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE};
    if (FAILED(c->CreateCommittedResource(&t, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&g_tampon)))) return g_pourquoi = "mémoire refusée", false;
    const D3D12_RANGE rien{0, 0};
    void* q = nullptr;
    if (FAILED(g_tampon->Map(0, &rien, &q)) || !q) return g_pourquoi = "mémoire inaccessible", false;
    return g_octets = static_cast<uint8_t*>(q), g_refuse = false, g_pourquoi = "", true;
}
inline void (*g_avant)(const Presente*, double rang, long image);  // la neige : dans l'image, donc avant ce qu'on trace, et dans l'export aussi (falling_snow.h)
inline void (*g_studio)(ID3D12GraphicsCommandList*, ID3D12Resource*, ID3D12Device*, int, int, uint32_t, double);  // les photos des véhicules (studio.h)
/// Sur le fil de l'affichage, à chaque image, inventée ou non.
inline void rendre(const Presente* i, void*) {
    if (!i || !i->carte || !i->liste || i->l <= 0 || i->h <= 0) return;
    masque::g_large = g_large = i->l, masque::g_haut = g_haut = i->h, g_vuA = GetTickCount64();
    std::lock_guard<std::mutex> tenir(g_rendu);
    auto* l = static_cast<ID3D12GraphicsCommandList*>(i->liste);
    static Projete o;
    Forme forme;
    double r = 0;
    if (g_abonne <= 0) return;
    const bool su = affichage::suivante(l, static_cast<ID3D12Resource*>(i->image), r);
    const double estime = rangMontre(su, r);
    const long brut = std::lround(estime), rang = suivi(brut, film::g_ouvert && !su && !cadence::g_secours);
    const double montre = film::g_ouvert ? double(rang) : estime;
    if (g_avant) g_avant(i, montre, long(g_retard) - long(affichage::g_decalage));
    if (g_studio) g_studio(l, static_cast<ID3D12Resource*>(i->image), static_cast<ID3D12Device*>(i->carte), i->l, i->h, i->format, montre);
    if (film::g_ouvert) {  // l'export prend l'image telle que le jeu l'a faite, et la neige : rien d'autre n'y est tracé
        film::g_sansRepere += !su;
        film::ramasser(l, static_cast<ID3D12Resource*>(i->image), static_cast<ID3D12CommandQueue*>(i->file), static_cast<ID3D12Device*>(i->carte), i->l, i->h, i->format, rang, brut);
        return void(figee::montrer(l, static_cast<ID3D12Resource*>(i->image), static_cast<ID3D12Device*>(i->carte)));  // après : le film, lui, garde les vraies
    }
    if (figee::montrer(l, static_cast<ID3D12Resource*>(i->image), static_cast<ID3D12Device*>(i->carte))) return;
    {
        std::lock_guard<std::mutex> g(g_verrou);
        if (!su) r = double(g_rang);
        r -= double(g_retard), g_vise = r;
        if (GetTickCount64() - g_donneA > 500 || !projeter(o, r, i->l, i->h, long(g_retard) - long(affichage::g_decalage), &forme)) return;  // le jeu charge ou s'est arrêté : rien plutôt qu'un vieux dessin
    }
    if (!preparer(static_cast<ID3D12Device*>(i->carte), i->format)) return void(g_ratees++);
    const UINT n = UINT(std::min(o.s.size(), size_t(PLACE) * 3 / 4 / sizeof(Sommet)) / 3 * 3);
    g_tour = (g_tour + 1) % TAMPONS;
    // Les sommets, puis les images des noms, dans la même part du tampon.
    size_t ou = (n * sizeof(Sommet) + 15) & ~size_t(15);
    for (const auto& p : o.noms) {
        const size_t t = p.image->octets.size() * 4;
        if (p.sommet + 6 > n || ou + t > PLACE) { if (p.sommet + 6 <= n) for (size_t k = 0; k < 6; k++) o.s[p.sommet + k].c = 0; continue; }
        memcpy(g_octets + size_t(g_tour) * PLACE + ou, p.image->octets.data(), t);
        for (size_t k = 0; k < 6; k++) o.s[p.sommet + k].image = uint32_t(ou);
        ou += t;
    }
    memcpy(g_octets + size_t(g_tour) * PLACE, o.s.data(), n * sizeof(Sommet));
    const D3D12_GPU_VIRTUAL_ADDRESS ici = g_tampon->GetGPUVirtualAddress() + UINT64(g_tour) * PLACE;
    const D3D12_VERTEX_BUFFER_VIEW v{ici, UINT(n * sizeof(Sommet)), sizeof(Sommet)};
    l->SetGraphicsRootSignature(g_racine), l->SetPipelineState(g_etat), l->SetGraphicsRootShaderResourceView(0, ici);
    const struct { uint32_t l, h, pas; float rayon; } reglages{forme.l, forme.h, forme.pas, 2.2f * std::max(0.5f, float(i->h) / 1440)};
    l->SetGraphicsRootShaderResourceView(1, forme.r ? forme.r->GetGPUVirtualAddress() : ici), l->SetGraphicsRoot32BitConstants(2, 4, &reglages, 0);
    l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST), l->IASetVertexBuffers(0, 1, &v);
    l->DrawInstanced(n, 1, 0, 0);
    g_montres++;
}
/// Vrai quand ce que l'on trace se voit : l'image du jeu passe bien par ici.
inline bool pret() { return g_abonne > 0 && !g_refuse && GetTickCount64() - g_vuA < 2000; }
/// Une fois, quand un clip s'ouvre.
inline void demander() {
    if (g_abonne) return;
    int (*abonner)(void (*)(const Presente*, void*), void*) = nullptr;
    if (!vh::prendre(abonner, "presentRegister")) return g_abonne = -1, void(g_pourquoi = "ce ViceHook ne donne pas l'image");
    g_abonne = abonner(rendre, nullptr);
    if (g_abonne <= 0) g_abonne = -1, g_pourquoi = "l'image du jeu ne peut pas être prise ici";
    else g_pourquoi = "";
}
/// Avant que cette copie parte de la mémoire.
inline void arreter() {
    effacer();
    if (g_abonne > 0) {
        BOOL (*finir)(int) = nullptr;
        if (vh::prendre(finir, "presentUnregister")) finir(g_abonne);
        Sleep(300);  // la carte finit ses images
    }
    g_abonne = 0;
    std::lock_guard<std::mutex> tenir(g_rendu);
    lacher(), figee::lacher();
}

// ---------------------------------------------------------------- les formes du mode photo
constexpr float TAU = 6.2831853f;
/// Le cercle autour du regard, à DEVANT et de ce RAYON ; POINTILLE : une suite de points.
inline void cercle(Dessin& t, const Repere& m, float devant, float rayon, uint32_t c, float epais, bool pointille = false) {
    const int n = pointille ? 28 : 64;
    V3 a = m(rayon, devant, 0);
    for (int i = 1; i <= n; i++) {
        const float x = TAU * float(i) / float(n);
        const V3 b = m(rayon * std::cos(x), devant, rayon * std::sin(x));
        if (pointille) t.point(b, c, epais + 1.5f); else t.ligne(a, b, c, epais);
        a = b;
    }
}
inline void carre(Dessin& t, const Repere& m, float devant, float demi, uint32_t c, float epais, bool pointille = false) {
    const float x[5]{-1, 1, 1, -1, -1}, z[5]{-1, -1, 1, 1, -1};
    for (int i = 0; i < 4; i++) {
        const V3 a = m(x[i] * demi, devant, z[i] * demi), b = m(x[i + 1] * demi, devant, z[i + 1] * demi);
        if (!pointille) { t.ligne(a, b, c, epais); continue; }
        for (int k = 0; k < 9; k++) t.point(a + (b - a) * (float(k) / 9), c, epais + 1.5f);
    }
}
inline void plaque(Dessin& t, std::initializer_list<V3> p, uint32_t fond, uint32_t bord, float epais) {
    t.face(p.begin(), int(p.size()), fond);
    for (size_t i = 0; i < p.size(); i++) t.ligne(p.begin()[i], p.begin()[(i + 1) % p.size()], bord, epais);
}
/// Le tronc de pyramide de y0 (demi-côtés a, b) à y1 (demi-côtés c, e), centré sur (x, z).
inline void tronc(Dessin& t, const Repere& m, float y0, float a, float b, float y1, float c, float e, uint32_t fond, uint32_t bord, float epais, float x = 0, float z = 0) {
    V3 q[8];
    for (int i = 0; i < 4; i++) {
        const float sx = i == 0 || i == 3 ? -1.f : 1.f, sz = i < 2 ? -1.f : 1.f;
        q[i] = m(x + sx * a, y0, z + sz * b), q[i + 4] = m(x + sx * c, y1, z + sz * e);
    }
    t.face(q, 4, fond), t.face(q + 4, 4, fond);
    for (int i = 0; i < 4; i++) {
        const int j = (i + 1) % 4;
        const V3 f[4]{q[i], q[j], q[j + 4], q[i + 4]};
        t.face(f, 4, fond), t.ligne(q[i], q[j], bord, epais), t.ligne(q[i + 4], q[j + 4], bord, epais), t.ligne(q[i], q[i + 4], bord, epais);
    }
}
/// La taille d'une forme : la sienne, comme le reste du décor ; très loin, juste assez pour la voir encore ; tout près de l'objectif, pas assez pour
/// le boucher. La page fait le même calcul (Cameras.echelle).
inline float echelle(const Dessin& t, const V3& p) {
    const float loin = 26 * t.pixels() / (0.34f * t.parMetre(p));
    return std::min(3.4f * loin, std::max(1.f, loin));
}
/// Des traits plus fins quand elle est petite.
inline float finesse(const Dessin& t, const V3& p) { return std::clamp(t.parMetre(p) * echelle(t, p) * 0.34f / (80 * t.pixels()), 0.55f, 1.f); }
/// Le projecteur du mode photo : son boîtier et ses quatre volets. K : son échelle.
inline void projecteur(Dessin& t, const Repere& m, float k, uint32_t fond, uint32_t bord, float epais) {
    tronc(t, m, -0.17f * k, 0.105f * k, 0.105f * k, 0.1f * k, 0.15f * k, 0.15f * k, fond, bord, epais);
    for (int i = 0; i < 4; i++) {
        const float c = std::cos(TAU / 4 * float(i)), s = std::sin(TAU / 4 * float(i));
        // Le long du bord (u), et de plus en plus loin de lui (v) : le volet s'ouvre vers l'extérieur.
        auto p = [&](float u, float v) { const float x = 0.165f + v * 0.8f, y = 0.115f + v * 0.6f; return m((c * x - s * u) * k, y * k, (s * x + c * u) * k); };
        plaque(t, {p(-0.075f, 0), p(0.075f, 0), p(0.155f, 0.075f), p(0.155f, 0.22f), p(-0.155f, 0.22f), p(-0.155f, 0.075f)}, fond, bord, epais);
    }
}
/// L'ampoule du mode photo : un losange plein, plus haut que large.
inline void losange(Dessin& t, const Repere& m, float k, uint32_t fond, uint32_t bord, float epais) {
    const float x = 0.13f * k, z = 0.2f * k;
    const V3 q[4]{m(x, 0, 0), m(0, x, 0), m(-x, 0, 0), m(0, -x, 0)}, s[2]{m(0, 0, z), m(0, 0, -z)};
    for (int i = 0; i < 4; i++) {
        const V3 &a = q[i], &b = q[(i + 1) % 4];
        t.ligne(a, b, bord, epais);
        for (const V3& h : s) { const V3 f[3]{a, b, h}; t.face(f, 3, fond), t.ligne(a, h, bord, epais); }
    }
}
/// Où est le bout qu'on tire pour tourner une lumière : à portée de main, mais jamais plus loin que ce qu'elle éclaire. La page fait le même calcul.
inline float poignee(float k, float portee) { return std::clamp(portee, 1.2f * k, 2.7f * k); }
/// Une lumière comme la montre le mode photo. CHOISIE : avec son faisceau, dont le trait est long comme sa PORTEE ; BUT : ce qu'elle éclaire, ou nul.
inline void lampe(Dessin& t, char genre, const Vec& p, const Vec& r, uint32_t teinte, float dedans, float dehors, float taille, float portee, bool choisie, bool allumee, const Vec* but) {
    const Repere m(p, r);
    if (t.loin(m.p) < 0.3f) return;
    const float k = echelle(t, m.p), epais = (choisie ? 2.5f : 2) * finesse(t, m.p);
    const uint32_t bord = couleur(allumee ? teinte : 0x9A9A9A, 1), fond = couleur(allumee ? 0xE4E8EC : 0x8C8C8C, 0.3f);
    if (genre == 'a') losange(t, Repere(p, {}), k, fond, bord, epais); else projecteur(t, m, k, fond, bord, epais);
    if (!choisie) return;
    if (genre == 'a' && t.loin(m.p) < portee * 1.05f) return;  // on est dedans : son cercle nous entoure
    if (genre == 'a') return cercle(t, Repere(p, {TAU / 4, 0, 0, 0}), 0, std::max(portee, 0.3f * k), bord, epais);  // elle éclaire tout autour
    const bool plat = genre == 'b' || genre == 'r';
    const float x_ = std::min(1.f, poignee(k, portee) / (2.7f * k)), R[2]{0.75f * k * x_, 1.8f * k * x_}, ext = std::clamp(dehors, 1.f, 85.f) / 57.29578f, in_ = std::clamp(dedans, 1.f, 85.f) / 57.29578f;
    const float base = plat ? taille / 2 : genre == 'n' ? taille / 2 : 0;
    for (const float x : R) {
        if (plat) carre(t, m, x * std::cos(ext), base + x * std::sin(ext), bord, epais); else cercle(t, m, x * std::cos(ext), base + x * std::sin(ext), bord, epais);
    }
    if (plat) carre(t, m, R[1] * std::cos(in_), base + R[1] * std::sin(in_), bord, epais, true); else cercle(t, m, R[1] * std::cos(in_), base + R[1] * std::sin(in_), bord, epais, true);
    t.ligne(m(0, R[0] * std::cos(ext), -base - R[0] * std::sin(ext)), m(0, R[1] * std::cos(ext), -base - R[1] * std::sin(ext)), bord, epais);
    const V3 bout = m(0, std::max(portee, 1.2f * k), 0);
    t.ligne(m.p, bout, bord, epais), t.point(bout, bord, 9);
    if (but) t.point({but->x, but->y, but->z}, bord, 7);
}
/// Une caméra du film, dans le même dessin : son boîtier, son objectif, son viseur, et le cadre de ce qu'elle voit.
inline void camera(Dessin& t, const Vec& p, const Vec& r, float champ, float format, uint32_t teinte, bool choisie) {
    const Repere m(p, r);
    if (t.loin(m.p) < 0.3f) return;
    const float k = echelle(t, m.p), epais = (choisie ? 2.5f : 2) * finesse(t, m.p);
    const uint32_t bord = couleur(teinte, 1), fond = couleur(0xE4E8EC, 0.3f);
    tronc(t, m, -0.34f * k, 0.075f * k, 0.105f * k, -0.07f * k, 0.075f * k, 0.105f * k, fond, bord, epais);
    tronc(t, m, -0.07f * k, 0.045f * k, 0.045f * k, 0.05f * k, 0.09f * k, 0.09f * k, fond, bord, epais);
    tronc(t, m, -0.3f * k, 0.03f * k, 0.025f * k, -0.1f * k, 0.03f * k, 0.025f * k, fond, bord, epais, 0, 0.145f * k);
    const float d = (choisie ? 1.5f : 0.6f) * k, h = d * std::tan(std::clamp(champ, 1.f, 150.f) / 2 / 57.29578f), l = h * format;
    const V3 q[4]{m(-l, d, h), m(l, d, h), m(l, d, -h), m(-l, d, -h)};
    const uint32_t cadre = couleur(teinte, choisie ? 0.9f : 0.55f);
    for (int i = 0; i < 4; i++) t.ligne(q[i], q[(i + 1) % 4], cadre, epais), t.ligne(m(0, 0.05f * k, 0), q[i], cadre, epais * 0.75f);
}
}  // namespace trace
