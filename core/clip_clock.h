// L'heure de chaque image d'une prise, retrouvée d'après ce qui roule.
//
// Le jeu fait avancer les voitures du temps entre deux images ; nous datons l'image quand notre code passe, un peu plus tôt ou un peu plus tard
// selon ce que fait le processeur. À 100 km/h, trois millièmes de seconde font déjà huit centimètres : à la relecture, la voiture tressaute.
// Une voiture ne change pas de vitesse d'une image à l'autre : le chemin fait, divisé par sa vitesse alentour, donne le vrai temps écoulé.
// Vérifié sur quatre prises : l'heure tirée d'une seule voiture rend aussi régulières toutes les autres, qui n'ont pas servi au calcul.
//
// Les pistes ajoutées avant la 1.30.0 étaient datées de l'heure du clip, avancée à pas réguliers (playback.h, regulier) : `brut` refait le
// calcul à l'envers. On garde celle des deux heures où les voitures roulent le mieux.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace horloge {
/// Le chemin fait par une voiture entre l'image J et la suivante, en mètres ; négatif : on ne sait pas.
using Chemin = std::vector<float>;

/// Où sont les images et les voitures dans les octets d'une prise (recorder.h).
inline void lire(const std::vector<uint8_t>& o, std::vector<double>& T, std::vector<Chemin>& voitures) {
    struct V { int i = -9; float p[3]{}; double long_ = 0; std::vector<std::pair<int, float>> pas; };
    std::unordered_map<uint32_t, V> l;
    for (size_t i = 20; i + 3 <= o.size();) {
        const uint8_t type = o[i];
        uint16_t n;
        memcpy(&n, &o[i + 1], 2), i += 3;
        if (i + n > o.size()) break;
        const uint8_t* d = o.data() + i;
        uint32_t id;
        if (type == 1 && n >= 8) { double t; memcpy(&t, d, 8), T.push_back(t); }
        else if (type == 2 && n >= 5) { if (memcpy(&id, d, 4); d[4] == 1) l[id]; }
        else if (type == 3 && n >= 28) {
            memcpy(&id, d, 4);
            if (const auto it = l.find(id); it != l.end()) {
                V& v = it->second;
                float p[3];
                memcpy(p, d + 4, 12);
                const int k = int(T.size()) - 1;
                if (k > 0 && v.i == k - 1) {
                    const float x = p[0] - v.p[0], y = p[1] - v.p[1], z = p[2] - v.p[2], s = std::sqrt(x * x + y * y + z * z);
                    if (s < 6) v.pas.push_back({k - 1, s}), v.long_ += s;
                }
                v.i = k, memcpy(v.p, p, 12);
            }
        }
        i += n;
    }
    std::vector<const V*> t;
    for (const auto& [id, v] : l) if (v.long_ > 20) t.push_back(&v);
    std::sort(t.begin(), t.end(), [](const V* a, const V* b) { return a->long_ > b->long_; });
    for (size_t k = 0; k < t.size() && k < 24; k++) {
        Chemin c(T.size() > 1 ? T.size() - 1 : 0, -1.f);
        for (const auto& [j, s] : t[k]->pas) c[size_t(j)] = s;
        voitures.push_back(std::move(c));
    }
}

/// De combien les voitures sautent, en mètres, si l'heure est T : l'écart moyen entre le chemin fait et la moyenne des pas voisins.
inline double sauts(const std::vector<double>& T, const std::vector<Chemin>& voitures) {
    double s = 0;
    long n = 0;
    for (const Chemin& c : voitures)
        for (size_t j = 1; j < c.size(); j++) {
            if (c[j - 1] < 0 || c[j] < 0) continue;
            const double a = T[j] - T[j - 1], b = T[j + 1] - T[j];
            if (a <= 0 || b <= 0 || a > 0.09 || b > 0.09 || (c[j - 1] + c[j]) / (a + b) < 5) continue;
            s += std::fabs(c[j - 1] - (c[j - 1] + c[j]) * a / (a + b)), n++;
        }
    return n ? s / double(n) : 0;
}

/// L'heure vraie d'une prise datée de l'heure du clip (playback.h, regulier) : le calcul à l'envers, pas après pas.
inline std::vector<double> brut(const std::vector<double>& T) {
    std::vector<double> r = T;
    double moyen = 0, du = 0;
    for (size_t j = 1; j < T.size(); j++) {
        const double p = T[j] - T[j - 1];
        double x = p, m = p, d = p;
        if (moyen > 0) {
            auto avec = [&](double y) { x = y, m = moyen + 0.08 * (x - moyen), d = du + x; };
            avec((p - 0.782 * moyen - 0.15 * du) / 0.218);
            if (d > 2.2 * m || x < 0.002) avec(p - du);  // un accroc, rattrapé tout de suite
            if (x < 0.002) avec(p), d = p;
        }
        moyen = m, du = d - p, r[j] = T[j] + du;
    }
    for (size_t j = 1; j < r.size(); j++) r[j] = std::max(r[j], r[j - 1] + 1e-4);
    return r;
}

/// L'heure où les voitures avancent à vitesse régulière. L'écart avec T ne s'accumule pas : quelques millièmes de seconde, dans un sens puis dans l'autre.
inline std::vector<double> selon(const std::vector<double>& T, const std::vector<Chemin>& voitures) {
    constexpr int N = 5, LARGE = 25;
    const int n = int(T.size());
    std::vector<double> d(size_t(n), 0.0);
    for (int j = 0; j + 1 < n; j++) {
        const double la = T[size_t(j) + 1] - T[size_t(j)];
        double chemin = 0, vite = 0;
        const int a = std::max(0, j - N), b = std::min(n - 1, j + N + 1);
        bool va = b - a > N;
        for (int k = a; k < b && va; k++) if (const double x = T[size_t(k) + 1] - T[size_t(k)]; x > 0.09 || x <= 0) va = false;
        for (size_t v = 0; va && v < voitures.size(); v++) {
            const Chemin& c = voitures[v];
            // Sa vitesse au milieu, d'après la droite qui passe au mieux par les pas alentour.
            double s0 = 0, s1 = 0, s2 = 0, y0 = 0, y1 = 0;
            bool la_ = true;
            for (int k = a; k < b && la_; k++) {
                if (c[size_t(k)] < 0) la_ = false;
                const double w = T[size_t(k) + 1] - T[size_t(k)], x = k - j;
                s0 += w, s1 += w * x, s2 += w * x * x, y0 += c[size_t(k)], y1 += c[size_t(k)] * x;
            }
            const double det = s0 * s2 - s1 * s1;
            if (!la_ || y0 / s0 < 3 || det < 1e-12) continue;
            if (const double q = (y0 * s2 - y1 * s1) / det; q > 1) chemin += c[size_t(j)], vite += q;
        }
        d[size_t(j) + 1] = d[size_t(j)] + (vite > 0 ? std::clamp(chemin / vite - la, -0.012, 0.012) : 0);
    }
    std::vector<double> r = T;
    for (int j = 0; j < n; j++) {
        double s = 0;
        for (int k = j - LARGE; k <= j + LARGE; k++) s += d[size_t(std::clamp(k, 0, n - 1))];
        r[size_t(j)] += d[size_t(j)] - s / (2 * LARGE + 1);
    }
    return r;
}

/// L'heure de chaque image de la prise O. AVANT et APRES : de combien les voitures sautaient, et sautent encore.
inline std::vector<double> juste(const std::vector<uint8_t>& o, double* avant = nullptr, double* apres = nullptr) {
    std::vector<double> T;
    std::vector<Chemin> v;
    lire(o, T, v);
    const double s0 = sauts(T, v);
    if (avant) *avant = s0;
    if (apres) *apres = s0;
    if (T.size() < 30 || s0 <= 0) return T;
    std::vector<double> r = brut(T);
    if (sauts(r, v) > 0.8 * s0) r = T;
    r = selon(r, v);
    for (size_t j = 0; j < r.size(); j++) r[j] = std::clamp(r[j], j ? r[j - 1] + 1e-4 : 0.0, std::max(T.back(), j ? r[j - 1] + 1e-4 : 0.0));
    const double s1 = sauts(r, v);
    if (s1 >= s0) return T;
    if (apres) *apres = s1;
    return r;
}
}  // namespace horloge
