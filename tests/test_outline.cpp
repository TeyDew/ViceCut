// Le contour d'une entité (silhouette.h) sur de faux volumes : justesse, trous, bords de l'image, derrière la caméra, os, coût.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace silhouette;
static int ko;
#define V(...) ((__VA_ARGS__) ? void(0) : void((printf("ECHEC ligne %d : %s\n", __LINE__, #__VA_ARGS__), ko++)))
static bool pres(float a_, float b, float e) { return std::fabs(a_ - b) <= e; }
struct Bornes { float g = 1e9f, d = -1e9f, h = 1e9f, b = -1e9f; };
static Bornes bornes(const std::vector<Boucle>& l) { Bornes r; for (auto& b : l) for (P2 p : b) r.g = std::min(r.g, p.x), r.d = std::max(r.d, p.x), r.h = std::min(r.h, p.y), r.b = std::max(r.b, p.y); return r; }
static float surface(const std::vector<Boucle>& l) { float s = 0; for (auto& b : l) s -= aire(b); return s; }
/// Un faux volume du jeu, et un assemblage.
struct Volume { alignas(16) uint8_t o[0x140]{}; Volume(int sorte, P3 b, P3 h) { o[0x10] = uint8_t(sorte), memcpy(o + 0x20, &h, 12), memcpy(o + 0x30, &b, 12); } };
template <class T> static void met(uint8_t* o, size_t ou, T v) { memcpy(o + ou, &v, sizeof v); }
struct Lot {
    alignas(16) uint8_t o[0x140]{};
    std::vector<const uint8_t*> l; std::vector<float> m;
    void ajoute(const Volume& v, P3 p) { l.push_back(v.o); for (float x : {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 4.f, 0.f, 0.f, 1.f, -3.f, p.x, p.y, p.z, 0.f}) m.push_back(x); }
    const uint8_t* fini() { o[0x10] = 6; met(o, 0x98, uint16_t(l.size())), met(o, 0x70, l.data()), met(o, 0x78, m.data()); return o; }
};
int main() {
    std::vector<Boucle> l;
    Forme f;
    const Camera c({0, 0, 0, 0}, {0, 0, 0, 0}, 90);  // regarde vers +y ; à 10 m, 10 m = une demi-hauteur
    // Une plaque de 4 m sur 2 à 10 m : 0,4 sur 0,2 à l'écran.
    f.boite({-2, 0, -1}, {2, 0.001f, 1}, {});
    V(contour(f, repere(Vec{0, 10, 0, 0}, {}), c, true, l) == 1);
    Bornes b = bornes(l);
    V(pres(b.g, -.2f, .007f) && pres(b.d, .2f, .007f) && pres(b.h, -.1f, .007f) && pres(b.b, .1f, .007f)), V(pres(surface(l), .08f, .006f)), V(l[0].size() < 40);
    // Décalée à droite et en haut ; puis tournée d'un quart de tour, elle se voit par la tranche.
    contour(f, repere(Vec{3, 10, 2, 0}, {}), c, true, l), b = bornes(l), V(pres((b.g + b.d) / 2, .3f, .007f) && pres((b.h + b.b) / 2, -.2f, .007f));
    contour(f, repere(Vec{0, 10, 0, 0}, {0, 0, 1.5707963f, 0}), c, true, l), b = bornes(l), V(b.d - b.g < .02f && pres(b.b - b.h, .25f, .01f));  // le bord proche est à 8 m
    // La caméra tournée : la même plaque, vue de l'autre côté du monde.
    const Camera c2({0, 20, 0, 0}, {0, 0, 3.14159265f, 0}, 90);
    contour(f, repere(Vec{3, 10, 0, 0}, {}), c2, true, l), b = bornes(l), V(pres((b.g + b.d) / 2, -.3f, .007f));
    // Un cadre : son trou se voit, sauf quand on n'en veut pas.
    f.vider(), f.boite({-2, 0, -2}, {-1.5f, .1f, 2}, {}), f.boite({1.5f, 0, -2}, {2, .1f, 2}, {}), f.boite({-2, 0, -2}, {2, .1f, -1.5f}, {}), f.boite({-2, 0, 1.5f}, {2, .1f, 2}, {});
    const Repere loin = repere(Vec{0, 10, 0, 0}, {});
    V(contour(f, loin, c, true, l) == 2), V(contour(f, loin, c, false, l) == 1), V(pres(surface(l), .16f, .012f));
    // Deux morceaux séparés, une boule, une gélule.
    f.vider(), f.gelules.push_back({{-2, 0, 0}, {-2, 0, 0}, 1}), f.gelules.push_back({{2, 0, -1}, {2, 0, 1}, .5f});
    V(contour(f, loin, c, true, l) == 2), V(pres(surface(l), .0314f + .02f + .00785f, .01f));
    // Derrière la caméra : rien. À cheval sur elle : seulement ce qui est devant, sans sortir de la grille.
    V(contour(f, repere(Vec{0, -10, 0, 0}, {}), c, true, l) == 0);
    f.vider(), f.boite({-1, -5, -1}, {1, 5, 1}, {});
    V(contour(f, repere(Vec{0, 0, -2, 0}, {}), c, true, l) >= 1), b = bornes(l), V(b.h > .15f && b.b < 1.3f && b.g > -2.8f && b.d < 2.8f);
    V(contour(f, repere(Vec{0, 0, 0, 0}, {}), c, true, l) >= 1);  // la caméra est dedans : tout l'écran
    V(contour(f, repere(Vec{500, 10, 0, 0}, {}), c, true, l) == 0);
    V(contour(f, repere(Vec{0, 5000, 0, 0}, {}), c, true, l) <= 1);
    // Les volumes du jeu.
    Volume boite(3, {-1, -1, -1}, {1, 1, 1}), gelule(1, {-.5f, -2, -.5f}, {.5f, 2, .5f}), roue(8, {-.1f, -.5f, -.5f}, {.1f, .5f, .5f}), tri(4, {0, 0, 0}, {2, 0, 2}), grosse(3, {-2, -4, -1}, {2, 4, 1});
    int16_t s[12]{0, 0, 0, 200, 0, 0, 200, 0, 200, 0, 0, 200}; uint8_t t[32]{}; const uint16_t i0[3]{0, 1, 2 | 0x8000}, i1[3]{0, 2, 3};
    memcpy(t + 4, i0, 6), memcpy(t + 20, i1, 6);
    met(tri.o, 0xD0, 4), met(tri.o, 0xD4, 2), met(tri.o, 0xB0, s), met(tri.o, 0x88, t), met(tri.o, 0x90, P3{.01f, .01f, .01f}), met(tri.o, 0xA0, P3{0, 0, 0});
    Lot a1; a1.ajoute(boite, {-5, 0, 0}), a1.ajoute(gelule, {0, 0, 0}), a1.ajoute(roue, {3, 0, 0}), a1.ajoute(tri, {5, 0, 0}), a1.ajoute(grosse, {0, 0, 0});
    const P3 modele[2]{{-2, -4, -1}, {2, 4, 1}};
    f.vider(), volumes(a1.fini(), f, modele);
    V(f.gelules.size() == 1 && pres(f.gelules[0].a.y, -1.5f, 1e-4f) && pres(f.gelules[0].b.y, 1.5f, 1e-4f)), V(f.faces.size() == 6 + 16 + 2);
    V(contour(f, loin, c, true, l) == 4), b = bornes(l), V(pres(b.d, .7f, .02f) && pres(b.g, -6.f / 9, .02f));
    f.vider(), volumes(a1.fini(), f, nullptr), V(f.faces.size() == 6 + 16 + 2 + 6);  // sans boîte de modèle, rien n'est écarté
    // Un personnage de trois os : tronc debout, bras en croix au repos. Le bras levé emporte son volume.
    alignas(16) static uint8_t sq[0x200], partie[0x80], poses[3 * 96 + 0x30 + 16]; static float lie[3 * 20]{}; static int16_t parents[3]{-1, 0, 1};
    auto os = [](float* o, P3 p, float w, float y) { o[0] = 0, o[1] = y, o[2] = 0, o[3] = w, o[4] = p.x, o[5] = p.y, o[6] = p.z; };
    os(lie, {0, 0, 0}, 1, 0), os(lie + 20, {0, 0, 1}, 1, 0), os(lie + 40, {1, 0, 0}, 1, 0);
    met(partie, 0x28, lie), met(partie, 0x40, parents), met(partie, 0x6C, uint16_t(3));
    met(sq, 0, poses), met(sq, 0x14, 1), met(sq, 0x18, partie), met(sq, 0x1D0, 3), met(sq, 0x1D8, 3);
    const int16_t place_[3]{0, 1, 2}; memcpy(poses + 3 * 96 + 0x30, place_, 6);
    auto objet = reinterpret_cast<float*>(poses + 3 * 48 + 48);
    const float q = std::sqrt(.5f);
    os(objet, {0, 0, 0}, 1, 0), os(objet + 12, {0, 0, 1}, q, -q), os(objet + 24, {0, 0, 2}, q, -q);  // le bras vers le haut
    squelette::Vue v; V(squelette::ouvrir(sq, v));
    Volume bras(1, {-.1f, -.5f, -.1f}, {.1f, .5f, .1f}); Lot a2;
    a2.l.push_back(bras.o); for (float x : {0.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, -1.f, 0.f, .5f, 0.f, 1.f, 0.f}) a2.m.push_back(x);  // couché le long de x, au milieu du bras
    Corps corps; v.premiers = 3;
    { squelette::Vue w = v; w.premiers = 4; static int16_t p4[4]{-1, 0, 1, 2}; static float l4[80]; memcpy(l4, lie, sizeof lie), os(l4 + 60, {.3f, 0, 0}, 1, 0); static int16_t e4[4]{0, 1, 2, 2}; w.parentsA = p4, w.place = e4; met(partie, 0x28, l4); attacher(a2.fini(), w, corps); }
    V(corps.pieces.size() == 1 && corps.pieces[0].os == 1);
    if (corps.pieces.size() == 1) {
        f.vider(), ajouter(corps.pieces[0].forme, repere(v.objet[1].q, v.objet[1].p), f);
        const Gelule g = f.gelules[0];
        V(pres(g.a.x, 0, 1e-3f) && pres(g.b.x, 0, 1e-3f) && pres((g.a.z + g.b.z) / 2, 1.5f, 1e-3f) && pres(std::fabs(g.a.z - g.b.z), .8f, 1e-3f));
    }
    // Le message, et ce que coûte une voiture faite de 1 500 triangles qui remplit l'image.
    std::string m; ecrire({{{.1f, -.2f}, {.3f, .4f}}, {{0, 0}}}, m), V(m == "1000,-2000,3000,4000;0,0");
    f.vider(); for (int i = 0; i < 1500; i++) { const float x = float(i % 50) / 12 - 2, z = float(i / 50) / 15 - 1; f.face({{x, 0, z}, {x + .3f, .1f, z}, {x, 0, z + .3f}}); }
    LARGE_INTEGER t0, t1, fr; QueryPerformanceFrequency(&fr), QueryPerformanceCounter(&t0);
    for (int i = 0; i < 200; i++) contour(f, repere(Vec{0, 2.5f, 0, 0}, {0, 0, .01f * float(i), 0}), c, false, l);
    QueryPerformanceCounter(&t1);
    { Grille g; g.l = 210, g.h = 140, g.plein.assign(210 * 140, 0); for (int y = 20; y < 110; y++) memset(&g.plein[size_t(y) * 210 + 20], 1, 160);
      LARGE_INTEGER p[5]; std::vector<Boucle> o; double s_[4]{};
      for (int k = 0; k < 100; k++) { QueryPerformanceCounter(p), g.distance(1), QueryPerformanceCounter(p + 1), g.fermer(3), QueryPerformanceCounter(p + 2), g.adoucir(), QueryPerformanceCounter(p + 3), o.clear(), g.suivre(o), QueryPerformanceCounter(p + 4); for (int j = 0; j < 4; j++) s_[j] += double(p[j + 1].QuadPart - p[j].QuadPart) * 10 / double(fr.QuadPart); }
      printf("temps : distance %.3f, fermer %.3f, adoucir %.3f, suivre %.3f ms\n", s_[0], s_[1], s_[2], s_[3]); }
    printf("%s ; %.2f ms par contour, %zu points\n", ko ? "RATE" : "contours : tout est bon", double(t1.QuadPart - t0.QuadPart) * 1000 / double(fr.QuadPart) / 200, l.empty() ? size_t(0) : l[0].size());
    return ko;
}
