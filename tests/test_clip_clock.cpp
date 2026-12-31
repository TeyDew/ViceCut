// L'heure des images retrouvée d'après les voitures (clip_clock.h) : sur un cas inventé dont on connaît la réponse, puis sur les prises données (lues seulement).
#include "../core/clip_clock.h"

#include <chrono>
#include <cstdio>
#include <random>
int rates = 0;
void verifier(bool oui, const char* quoi, double v = 0) { printf("%s %s (%.5f)\n", oui ? "bien " : "RATE ", quoi, v); rates += !oui; }
int main(int n, char** a) {
    using namespace horloge;
    std::mt19937 g(4);
    std::normal_distribution<double> bruit(0, 0.0025);
    std::vector<double> vrai{0}, dit{0};
    for (int i = 1; i < 900; i++) vrai.push_back(vrai.back() + std::max(0.012, 0.02 + bruit(g))), dit.push_back(vrai.back() + bruit(g));
    for (size_t i = 1; i < dit.size(); i++) dit[i] = std::max(dit[i], dit[i - 1] + 0.001);
    auto roule = [&](double t, double v, double f) { return v * t + 6 * std::sin(t * f); };
    std::vector<Chemin> v(2, Chemin(vrai.size() - 1));
    for (size_t j = 0; j + 1 < vrai.size(); j++) v[0][j] = float(roule(vrai[j + 1], 25, 0.9) - roule(vrai[j], 25, 0.9)), v[1][j] = float(roule(vrai[j + 1], 14, 0.5) - roule(vrai[j], 14, 0.5));
    auto pire = [&](const std::vector<double>& t) { double s = 0; for (size_t j = 40; j + 41 < t.size(); j++) s = std::max(s, std::fabs((t[j + 1] - t[j]) - (vrai[j + 1] - vrai[j]))); return s * 1000; };
    const auto r = selon(dit, {v[0]});
    verifier(pire(dit) > 5 && pire(r) < 1.5, "avec une voiture, le temps entre deux images est retrouve (ms)", pire(r));
    verifier(sauts(r, {v[1]}) < 0.15 * sauts(dit, {v[1]}), "l'autre, qui n'a pas servi, ne saute plus", sauts(r, {v[1]}) / sauts(dit, {v[1]}));
    double loin = 0;
    for (size_t j = 0; j < r.size(); j++) loin = std::max(loin, std::fabs(r[j] - vrai[j]));
    verifier(loin < 0.012, "sans s'eloigner de l'heure", loin);
    // Datée de l'heure du clip, comme les anciennes pistes.
    std::vector<double> clip{0};
    float moyen = 0, du = 0;
    for (size_t j = 1; j < vrai.size(); j++) {
        const float dt = float(vrai[j] - vrai[j - 1]);
        moyen = moyen > 0 ? moyen + (dt - moyen) * 0.08f : dt, du += dt;
        const float pas = du > 2.2f * moyen || du < 0 ? std::max(du, 0.f) : std::clamp(moyen + (du - moyen) * 0.15f, 0.f, std::max(du, moyen));
        du -= pas, clip.push_back(clip.back() + pas);
    }
    verifier(pire(clip) > 3 && pire(brut(clip)) < 0.3, "le calcul du clip se refait a l'envers (ms)", pire(brut(clip)));
    // Une voiture qui percute un mur : l'heure ne bouge pas de plus de 12 ms par image, et reste croissante.
    auto mur = v[0];
    for (size_t j = 400; j < 460; j++) mur[j] *= 0.1f;
    const auto m = selon(vrai, {mur});
    double d = 0, recul = 1;
    for (size_t j = 1; j < m.size(); j++) d = std::max(d, std::fabs(m[j] - vrai[j])), recul = std::min(recul, m[j] - m[j - 1]);
    verifier(d < 0.05 && recul > 0, "un choc brutal ne derange l'heure que de quelques centiemes", d);
    for (int i = 1; i < n; i++) {
        std::vector<uint8_t> o;
        if (FILE* f = nullptr; !fopen_s(&f, a[i], "rb") && f) { fseek(f, 0, SEEK_END), o.resize(size_t(ftell(f))), rewind(f), fread(o.data(), 1, o.size(), f), fclose(f); }
        double x = 0, y = 0;
        const auto t0 = std::chrono::steady_clock::now();
        const auto r_ = juste(o, &x, &y);
        std::vector<double> T; std::vector<Chemin> l;
        lire(o, T, l);
        double e = 0; bool croit = true;
        for (size_t j = 0; j < T.size(); j++) e = std::max(e, std::fabs(T[j] - r_[j])), croit &= !j || r_[j] > r_[j - 1];
        printf("%s %s : %zu images, %zu voitures, sauts %.2f -> %.2f cm%s, heure decalee de %.0f ms au plus, %lld ms de calcul\n", croit && y <= x ? "bien " : "RATE ", strrchr(a[i], '/') ? strrchr(a[i], '/') + 1 : a[i], T.size(), l.size(), x * 100, y * 100, sauts(brut(T), l) < 0.8 * x ? " (date du clip)" : "", e * 1000, (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
        rates += !(croit && y <= x);
    }
    return printf("%d rate(s)\n", rates), rates;
}
