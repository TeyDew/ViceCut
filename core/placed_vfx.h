// Les effets spéciaux du montage, les « VFX » de l'éditeur : fumées, feux, étincelles, explosions du jeu, posés dans la scène.
//
// Un artifice se place comme une lumière (lights.h) : mêmes points, même façon de s'accrocher à quelqu'un. Ses particules vivent au temps de la prise
// (vfx.h) : elles ralentissent avec elle, et sont les mêmes à l'export. Un effet sans fin dure autant que son bloc ; un coup part au début, et peut se répéter.
#pragma once
#include "lights.h"
#include "vfx.h"

namespace artifices {
enum Valeur { Rouge, Vert, Bleu, Opacite, Taille, Force, VALEURS };
/// Un coup, ou l'effet sans fin (rang 0). SUITE : le même, refait avec ses nouveaux réglages, qui le remplace dès qu'il a rattrapé l'instant.
struct Tir { int n = 0; vfx::Vie vie, suite; bool refait = false; uint64_t pose = 0, prevu = 0; };
struct Artifice {
    lumieres::Lumiere l;
    uint32_t effet = 0;
    uint64_t cle = 0, pose = 0;  // son numéro dans la page ; et ce qui, changé, demande de le refaire à l'arrêt
    float repete = 0, avant = 4;
    int son = 0;                 // son bruit (vfx_sound.h), sa hauteur et son volume
    float hauteur = 1, volume = 0;
    bool coup = false, deja = false, force = false, chaud = false;  // CHAUD : la couleur est celle de ses flammes, non de sa fumée
    std::vector<Tir> tirs;
};
struct Film { float film = 0, prise = 0, fin = 0; std::vector<Artifice> l; };

inline std::mutex g_verrou;
inline Film g_film;
inline std::atomic<int> g_version{0}, g_choisi{-1};
inline std::atomic<bool> g_montrer{false};
/// Ce que la page demande de toucher du bout d'un rayon : le sol sous un effet, ce que l'on regarde. Fait par le script.
struct Sonde { int n = 0; Vec a{}, b{}; };
inline std::vector<Sonde> g_sondes;

inline uint64_t meler(uint64_t h, const void* p, size_t n) {
    for (size_t i = 0; i < n; i++) h = (h ^ static_cast<const uint8_t*>(p)[i]) * 0x100000001B3ull;
    return h;
}
/// « artifices <film> <prise> <fin> <artifice>;… », un artifice étant « <clé>,<numéro de l'effet : haut>,<bas>,<de>,<a>,<xde>,<xa>,<sujet>,<suit>,<coup>,<répète>,
/// <déjà là>,<avant>,<force réglable>,<entrée>,<sortie>,<doux>,<chaud>[,<son>,<hauteur>,<volume>]/<point>… » et un point « <t>,<tc>,<ta>,<tx>,<x>,<y>,<z>,<rx>,<ry>,<rz>,<r>,<v>,<b>,<opacité>,<taille>,<force>
/// [,<x1>,<y1>,<x2>,<y2>] ».
inline Film lire(const std::string& a) {
    Film f;
    int k = 0;
    if (sscanf_s(a.c_str(), "%f %f %f %n", &f.film, &f.prise, &f.fin, &k) != 3 || !std::isfinite(f.film + f.prise + f.fin)) return {};
    const char* s = a.data();
    for (size_t i = size_t(k); i < a.size() && f.l.size() < 64;) {
        const size_t bout = std::min(a.find(';', i), a.size());
        size_t d = std::min(a.find('/', i), bout);
        Artifice x;
        float v[21]{};
        if ((cameras::nombres(s + i, s + d, v, 21) || cameras::nombres(s + i, s + d, v, 18)) && v[0] >= 0 && v[1] >= 0 && v[1] < 65536 && v[2] >= 0 && v[2] < 65536) {
            cameras::Plan& p = x.l.plan;
            x.cle = uint64_t(v[0]), x.effet = uint32_t(v[1]) << 16 | uint32_t(v[2]);
            p.de = v[3], p.a = v[4], p.xde = v[5], p.xa = v[6], p.sujet = int(v[7]), p.suit = int(v[8]);
            p.genre = p.sujet == -1 ? 'l' : 'f', p.doux = v[16] != 0, p.plus = VALEURS;
            x.coup = v[9] != 0, x.repete = v[10] > 0 ? std::max(0.1f, v[10]) : 0, x.deja = v[11] != 0, x.avant = std::clamp(v[12], 0.5f, 20.f), x.force = v[13] != 0, x.chaud = v[17] != 0;
            x.son = int(v[18]), x.hauteur = v[19] > 0 ? std::clamp(v[19], 0.25f, 4.f) : 1, x.volume = std::clamp(v[20], 0.f, 3.f);
            x.l.entree = std::max(0.f, v[14]), x.l.sortie = std::max(0.f, v[15]);
            const float garde[]{p.xde, float(p.sujet), float(p.suit), x.repete, v[11], x.avant, v[16]};
            x.pose = meler(0xCBF29CE484222325ull ^ x.effet, garde, sizeof garde);
            while (d < bout && p.points.size() < 200) {
                const size_t e = std::min(a.find('/', d + 1), bout);
                float w[14 + VALEURS]{};
                if (const bool courbe = cameras::nombres(s + d + 1, s + e, w, 14 + VALEURS); courbe || cameras::nombres(s + d + 1, s + e, w, 10 + VALEURS)) {
                    cameras::Point q;
                    if (courbe) q.tirer(w + 10 + VALEURS);
                    q.t = w[0], q.tc = w[1], q.ta = w[2], q.tx = w[3], q.p = {w[4], w[5], w[6], 0}, q.r = {w[7], w[8], w[9], 0};
                    std::copy_n(w + 10, int(VALEURS), q.v);
                    if (p.points.empty() || q.t > p.points.back().t + 1e-4f) p.points.push_back(q), x.pose = meler(meler(x.pose, w, 40), w + 10 + Taille, 8);
                }
                d = e;
            }
            if (!p.points.empty() && p.a > p.de) f.l.push_back(std::move(x));
        }
        i = bout + 1;
    }
    return f;
}
inline void oublier() {
    std::lock_guard<std::mutex> g(g_verrou);
    g_film = {}, g_choisi = -1, g_sondes.clear(), g_version++;
}
/// Vrai si c'en était un d'ici. « voirArtifices <0|1> <rang choisi> » ; « sonder <n> <x0> <y0> <z0> <x1> <y1> <z1> » : la réponse est « touche <n> <0|1> <x> <y> <z> ».
inline bool ordre(const std::string& o, const std::string& a) {
    if (o == "artifices") {
        Film f = lire(a);
        std::lock_guard<std::mutex> g(g_verrou);
        g_film = std::move(f), g_version++;
    } else if (o == "voirArtifices") {
        int v = 0, c = -1;
        sscanf_s(a.c_str(), "%d %d", &v, &c);
        g_montrer = v != 0, g_choisi = c;
    } else if (o == "sonder") {
        Sonde s;
        if (sscanf_s(a.c_str(), "%d %f %f %f %f %f %f", &s.n, &s.a.x, &s.a.y, &s.a.z, &s.b.x, &s.b.y, &s.b.z) != 7) return true;
        std::lock_guard<std::mutex> g(g_verrou);
        if (g_sondes.size() < 32) g_sondes.push_back(s);
    } else return false;
    return true;
}
/// Le nouveau montage garde les effets de l'ancien : ils continuent de vivre, ou seront refaits. Rend ceux dont il ne veut plus.
inline std::vector<Tir> reprendre(Film& neuf, Film& vieux) {
    std::vector<Tir> fini;
    for (Artifice& v : vieux.l) {
        const auto it = std::find_if(neuf.l.begin(), neuf.l.end(), [&](const Artifice& n) { return n.cle == v.cle && n.effet == v.effet && n.coup == v.coup && n.tirs.empty(); });
        auto& vers = it != neuf.l.end() ? it->tirs : fini;
        for (Tir& t : v.tirs) vers.push_back(std::move(t));
    }
    return fini;
}
/// Les coups qui se voient encore quand la prise en est à X ; l'effet sans fin n'en a qu'un.
inline void compter(const Artifice& a, float x, int& de, int& vers) {
    constexpr float DURE = 20;
    const float xa = std::max(a.l.plan.xde + 0.01f, a.l.plan.xa);
    de = vers = 0;
    if (!a.coup || a.repete <= 0) return;
    vers = std::max(0, int(std::floor((std::min(x, xa - 0.01f) - a.l.plan.xde) / a.repete + 1e-4f)));
    de = std::max({0, vers - 23, int(std::ceil((x - DURE - a.l.plan.xde) / a.repete))});
}
}  // namespace artifices
