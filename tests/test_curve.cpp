// Les courbes entre deux points de caméra (cameras.h), hors du jeu : la courbe de Bézier, une vitesse constante en « linéaire » même sur un
// chemin courbe, le passage exact par les points, et rien de changé pour une caméra sans courbe (comparée à la version d'avant si elle est là).
#include "../core/cameras.h"
#if __has_include("tmp/vieux/cameras_vieux.h")
#include "tmp/vieux/cameras_vieux.h"
#define VIEILLES 1
#endif
int rates = 0;
void verifier(bool oui, const char* quoi, double v = 0) { printf("%s %s (%.6f)\n", oui ? "bien " : "RATÉ ", quoi, v); rates += !oui; }
int main() {
    SetConsoleOutputCP(65001);
    const float facile[4]{0.25f, 0.1f, 0.25f, 1}, entree[4]{0.42f, 0, 1, 1}, droite[4]{0, 0, 1, 1}, saut[4]{0.34f, 1.56f, 0.64f, 1};
    verifier(std::fabs(cameras::bezier(facile, 0.5f) - 0.80240f) < 1e-4f, "ease à la moitié", cameras::bezier(facile, 0.5f));
    verifier(std::fabs(cameras::bezier(entree, 0.5f) - 0.31536f) < 1e-4f, "ease-in à la moitié", cameras::bezier(entree, 0.5f));
    float pire = 0, haut = 0;
    for (int i = 0; i <= 1000; i++) pire = std::max(pire, std::fabs(cameras::bezier(droite, i / 1000.f) - i / 1000.f)), haut = std::max(haut, cameras::bezier(saut, i / 1000.f));
    verifier(pire < 1e-5f, "linéaire : écart au trait droit", pire), verifier(haut > 1.05f, "peut dépasser l'arrivée", haut);

    auto film = [](const std::string& courbe, const char* doux) {
        const std::string p[4]{"0,0,0,0,0,0,0,0,0,0,50,10", "1,1,1,1,10,0,0,0,0,1,40,5", "2.5,2.5,2.5,2.5,14,9,2,0,0.2,2,30,20", "4,4,4,4,2,16,2,0.1,0,3,60,8"};
        std::string o = std::string("0 0 10 l,0,5,0,5,-1,0,0,0,0,0,0,") + doux + ",2.8";
        for (auto& q : p) o += "/" + q + courbe;
        return cameras::lire(o).plans.at(0);
    };
    const cameras::Monde m{[](int, float, Vec&, Vec&) { return false; }, [](int) { return 0.f; }};
    auto c = film(",0,0,1,1", "1");
    cameras::preparer(c, m);
    verifier(c.points.size() == 4 && c.points[0].courbe, "les courbes sont lues");
    for (int i = 0; i < 3; i++) {  // la vitesse, dans chaque passage
        const float a = c.points[i].t, b = c.points[i + 1].t;
        float lent = 1e9f, vite = 0;
        cameras::Vue w = cameras::voir(c, a + 1e-4f, 0, m);
        const int N = 200;
        for (int k = 1; k <= N; k++) {
            const auto v = cameras::voir(c, a + (b - a) * (k == N ? 0.99995f : float(k) / N), 0, m);
            const float d = std::hypot(v.p.x - w.p.x, v.p.y - w.p.y, v.p.z - w.p.z);
            if (k > 1 && k < N) lent = std::min(lent, d), vite = std::max(vite, d);
            w = v;
        }
        verifier(vite / lent < 1.03f, "linéaire : la plus vite sur la plus lente", vite / lent);
        const auto v = cameras::voir(c, b - 1e-5f, 0, m), z = cameras::voir(c, b, 0, m);
        verifier(std::hypot(v.p.x - z.p.x, v.p.y - z.p.y, v.p.z - z.p.z) < 2e-3f && std::hypot(z.p.x - c.points[i + 1].p.x, z.p.y - c.points[i + 1].p.y) < 1e-4f, "elle passe par le point sans saut", std::hypot(v.p.x - z.p.x, v.p.y - z.p.y, v.p.z - z.p.z));
    }
    auto s = film(",0.34,1.56,0.64,1", "1");
    cameras::preparer(s, m);
    float saute = 0;
    for (cameras::Vue w = cameras::voir(s, 0, 0, m); float t : [] { std::vector<float> l; for (int i = 1; i <= 4000; i++) l.push_back(i / 1000.f); return l; }()) { const auto v = cameras::voir(s, t, 0, m); saute = std::max(saute, std::hypot(v.p.x - w.p.x, v.p.y - w.p.y, v.p.z - w.p.z)), w = v; }
    verifier(saute < 0.12f, "dépassement : le plus grand pas en 1 ms", saute);
#ifdef VIEILLES
    float ecart = 0;
    for (const char* doux : {"0", "1"}) {
        std::string o = std::string("0 0 10 l,0,5,0,5,-1,0,0,0.3,0,0,0,") + doux + ",2.8/0,0,0,0,0,0,0,0,0,0,50,10/1,1,1,1,10,0,0,0,0,1,40,5/2.5,2.5,2.5,2.5,14,9,2,0,0.2,2,30,20/4,4,4,4,2,16,2,0.1,0,3,60,8/s1,0.5,1";
        auto a = cameras::lire(o).plans.at(0);
        auto b = vieilles::lire(o).plans.at(0);
        const vieilles::Monde n{m.ou, m.haut};
        cameras::preparer(a, m), vieilles::preparer(b, n);
        for (int i = 0; i <= 5000; i++) {
            const auto v = cameras::voir(a, i / 1000.f, 0, m);
            const auto w = vieilles::voir(b, i / 1000.f, 0, n);
            ecart = std::max({ecart, std::fabs(v.p.x - w.p.x), std::fabs(v.p.y - w.p.y), std::fabs(v.p.z - w.p.z), std::fabs(v.r.x - w.r.x), std::fabs(v.r.y - w.r.y), std::fabs(v.r.z - w.r.z), std::fabs(v.champ - w.champ), std::fabs(v.map - w.map)});
        }
    }
    verifier(ecart == 0, "sans courbe : écart avec la version d'avant", ecart);
#endif
    // Entrer en vue libre : là où l'on était, sans rien garder de ses réglages.
    cameras::ordre("libre", "1 neuve");
    cameras::Vue v{{1, 2, 3, 0}, {0.2f, 0.4f, 1.5f, 0}, 22, 3, 1.4f, true};
    int k = 0;
    const bool oui = cameras::voler(0.016f, v, k);
    verifier(oui && v.p.x == 1 && v.r.z == 1.5f && v.r.y == 0 && v.champ == 50 && !v.flou, "vue libre remise à zéro", v.champ);
    cameras::ordre("libre", "0"), cameras::ordre("libre", "1");
    v = {{1, 2, 3, 0}, {0.2f, 0.4f, 1.5f, 0}, 22, 3, 1.4f, true};
    cameras::voler(0.016f, v, k);
    verifier(v.r.y == 0.4f && v.champ == 22, "piloter une caméra garde ses réglages", v.champ);
    printf("%d raté(s)\n", rates);
    return rates;
}
