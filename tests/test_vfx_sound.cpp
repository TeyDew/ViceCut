// Le son des VFX (vfx_sound.h, placed_vfx.h), hors du jeu, avec les vrais fichiers (build\sons, faits par build.ps1) : il part à l'instant voulu, boucle sans couture, vient du bon
// côté, baisse avec la distance, et le même instant donne toujours le même son.
#include "../core/placed_vfx.h"
#include "../core/vfx_sound.h"
int rates = 0;
void verifier(bool oui, const char* quoi, double v = 0) { printf("%s %s (%.6f)\n", oui ? "bien " : "RATÉ ", quoi, v); rates += !oui; }
struct Son { std::vector<float> g, d; };
int main() {
    SetConsoleOutputCP(65001);
    bruitage::dossier = L"build\\sons";
    bruitage::charger();
    verifier(bruitage::g_prets == bruitage::NB - 1, "tous les fichiers sont lus", bruitage::g_prets);
    constexpr int PAS = 64, HZ = voix::HZ;
    const voix::Oreille o = voix::oreille({0, 0, 0}, {0, 0, 0});  // regarde vers +y, la droite est +x
    auto rendre = [&](std::vector<bruitage::Bruit> l, double de, double a) {
        bruitage::Melange m;
        Son s;
        for (int64_t k = 0; k < int64_t((a - de) * HZ) / PAS; k++) {
            const double x = de + double(k * PAS) / HZ;
            bruitage::Liste q;
            for (auto& b : l) if (x > b.t0 - 0.12) q.l[q.n++] = b;
            s.g.resize(size_t(k + 1) * PAS), s.d.resize(size_t(k + 1) * PAS);
            m.verser(q, x, PAS, o, &s.g[size_t(k) * PAS], &s.d[size_t(k) * PAS]);
        }
        return s;
    };
    auto force = [](const std::vector<float>& s, double de = 0, double a = 1e9) { double e = 0; size_t n = 0; for (size_t i = size_t(de * HZ); i < s.size() && i < a * HZ; i++) e += double(s[i]) * s[i], n++; return std::sqrt(e / double(std::max<size_t>(n, 1))); };
    const Son e = rendre({{1, 1, 11, 1, 1, {0, 10, 0}}}, 10, 14);
    size_t i = 0;
    while (i < e.g.size() && std::fabs(e.g[i]) < 0.005f) i++;
    verifier(force(e.g, 0, 0.999) == 0, "rien avant l'explosion"), verifier(std::fabs(double(i) / HZ - 1) < 0.004, "elle part à son instant", double(i) / HZ);
    verifier(std::fabs(force(e.g) / force(e.d) - 1) < 1e-3, "en face : autant des deux côtés", force(e.g) / force(e.d));
    const Son dr = rendre({{1, 1, 0, 1, 1, {10, 0, 0}}}, 0, 2), loin = rendre({{1, 1, 0, 1, 1, {0, 200, 0}}}, 0, 2), pres = rendre({{1, 1, 0, 1, 1, {0, 3, 0}}}, 0, 2);
    verifier(force(dr.d) > 4 * force(dr.g), "à droite, on l'entend à droite", force(dr.d) / force(dr.g));
    verifier(force(loin.g) < force(pres.g) / 6 && force(loin.g) > force(pres.g) / 60, "à 200 m, bien plus faible, mais là", force(pres.g) / force(loin.g));
    const double t = double(bruitage::g_sons[2].pcm.size()) / HZ;
    const Son feu = rendre({{1, 2, 0, 1, 1, {0, 5, 0}}}, 1, 2 * t + 2);
    double saut = 0, ici = 0;
    for (size_t k = HZ; k + 1 < feu.g.size(); k++) saut = std::max(saut, double(std::fabs(feu.g[k + 1] - feu.g[k])));
    for (size_t k = size_t((t - 1.01) * HZ); k < size_t((t - 0.99) * HZ); k++) ici = std::max(ici, double(std::fabs(feu.g[k + 1] - feu.g[k])));
    verifier(ici <= saut * 0.9, "le feu boucle sans claquer", ici / saut), verifier(force(feu.g, t, t + 1) > force(feu.g, 1, 2) * 0.4, "et ne s'arrête pas", force(feu.g, t, t + 1));
    const Son b = rendre({{1, 2, 0, 1, 1, {0, 5, 0}}}, 1, 2 * t + 2);
    verifier(b.g == feu.g && b.d == feu.d, "le même instant, le même son");
    const Son muet = rendre({{1, 1, 0, 1, 0, {0, 5, 0}}, {2, 99, 0, 1, 1, {0, 5, 0}}}, 0, 1);
    verifier(force(muet.g) == 0, "volume nul ou bruit inconnu : rien");
    const std::string tete = "0 0 10 7,1,2,1,5,1,5,-1,0,1,0,0,4,0,0,0,1,0", pt = "/0,0,1,1,1,2,3,0,0,0,1,1,1,1,1,1";
    const auto vieux = artifices::lire(tete + pt), neuf = artifices::lire(tete + ",3,0.8,1.5" + pt);
    verifier(vieux.l.size() == 1 && vieux.l[0].son == 0, "l'ordre d'avant se lit encore, muet"), verifier(neuf.l.size() == 1 && neuf.l[0].son == 3 && std::fabs(neuf.l[0].hauteur - 0.8f) < 1e-6f && std::fabs(neuf.l[0].volume - 1.5f) < 1e-6f, "le nouveau dit son bruit");
    puts(rates ? "RATÉ" : "tout va bien");
    return rates;
}
