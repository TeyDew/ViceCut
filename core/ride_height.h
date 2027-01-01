// Une voiture sur ses roues, quand la prise ne le sait pas. Au-delà d'une cinquantaine de mètres de la caméra, le jeu n'anime plus les suspensions : la prise n'a que
// quelques os, ou aucun, et la copie, posée sans sa physique, gardait les roues pendantes, 10 à 20 cm dans la route. En vue libre, on les voyait de près.
// Chaque clip montre des dizaines de modèles de près : on retient comment chacun se tient, et on complète avec ça.
// Gardé d'un clip à l'autre dans « assises.bin » : [u64 modèle][u16 os][os...], petit-boutiste.
#pragma once
#include <fstream>
#include <mutex>

namespace assise {
using squelette::Os;
struct Garde { float p[3], q[4]; uint8_t la; };
struct Modele { std::vector<Garde> os; float note = 1e9f; };
inline std::unordered_map<uint64_t, Modele> g_modeles;
inline std::mutex g_verrou;
inline std::filesystem::path g_fichier;
inline std::atomic<int> g_appris{0}, g_completees{0};
inline bool g_lu;

inline void lireFichier() {
    if (std::exchange(g_lu, true) || g_fichier.empty()) return;
    std::ifstream f(g_fichier, std::ios::binary);
    uint64_t m = 0;
    uint16_t n = 0;
    while (f.read(reinterpret_cast<char*>(&m), 8) && f.read(reinterpret_cast<char*>(&n), 2) && n > 0 && n <= squelette::MAX_OS) {
        Modele x;
        x.os.resize(n), x.note = 0;
        if (!f.read(reinterpret_cast<char*>(x.os.data()), std::streamsize(n * sizeof(Garde)))) break;
        bool bon = true;
        for (const Garde& o : x.os) for (float v : {o.p[0], o.p[1], o.p[2], o.q[0], o.q[1], o.q[2], o.q[3]}) bon &= std::isfinite(v) && std::fabs(v) < 60;
        if (bon) g_modeles[m] = std::move(x);
    }
}
inline void ecrireFichier() {
    if (g_fichier.empty()) return;
    std::filesystem::path neuf = g_fichier;
    neuf += L".tmp";
    {
        std::ofstream f(neuf, std::ios::binary);
        for (const auto& [m, x] : g_modeles) {
            const uint16_t n = uint16_t(x.os.size());
            f.write(reinterpret_cast<const char*>(&m), 8), f.write(reinterpret_cast<const char*>(&n), 2), f.write(reinterpret_cast<const char*>(x.os.data()), std::streamsize(n * sizeof(Garde)));
        }
        if (!f) return;
    }
    std::error_code e;
    std::filesystem::rename(neuf, g_fichier, e);
}

/// Ce que les poses d'une voiture entière, qui roule, disent de son modèle. LIRE(i, os) déballe la pose I et rend combien d'os a son corps (0 : à passer).
template <class L> bool apprendre(uint64_t modele, int poses, L&& lire) {
    std::vector<Os> v;
    std::vector<double> somme;
    std::vector<float> min_, max_;
    std::vector<Garde> mieux;
    float note = 1e9f;
    int n = 0, vues = 0;
    for (int i = 0; i < poses; i++) {
        const int k = lire(i, v);
        if (k <= 0 || size_t(k) > v.size()) continue;
        if (n && k != n) return false;
        if (!n) n = k, somme.assign(size_t(k) * 3, 0), min_.assign(size_t(k) * 7, 1e9f), max_.assign(size_t(k) * 7, -1e9f);
        int la = 0;
        for (int j = 0; j < k; j++) la += v[size_t(j)].la;
        if (la < k * 95 / 100) continue;
        float ecart = 0;
        for (int j = 0; j < k; j++) {
            const Os& o = v[size_t(j)];
            for (int c = 0; c < 3; c++) somme[size_t(j * 3 + c)] += o.p[c];
            const float s = o.q[3] < 0 ? -1.f : 1.f, w[7]{o.p[0], o.p[1], o.p[2], o.q[0] * s, o.q[1] * s, o.q[2] * s, o.q[3] * s};
            for (int c = 0; c < 7; c++) min_[size_t(j * 7 + c)] = std::min(min_[size_t(j * 7 + c)], w[c]), max_[size_t(j * 7 + c)] = std::max(max_[size_t(j * 7 + c)], w[c]);
            if (max_[size_t(j * 7 + 6)] - min_[size_t(j * 7 + 6)] < 0.3f) ecart += 1 - std::fabs(o.q[3]);  // une roue qui tourne ne compte pas ; braquée, si
        }
        vues++;
        if (ecart >= note && !mieux.empty()) continue;
        note = ecart, mieux.resize(size_t(k));
        for (int j = 0; j < k; j++) { const Os& o = v[size_t(j)]; memcpy(mieux[size_t(j)].p, o.p, 12), memcpy(mieux[size_t(j)].q, o.q, 16), mieux[size_t(j)].la = o.la; }
    }
    if (vues < 6) return false;
    int vifs = 0;
    for (int j = 0; j < n; j++) {
        Garde& g = mieux[size_t(j)];
        bool bouge = false;  // seuls les os qui bougent quand elle roule : ses roues et ce qui les tient. Le reste, la copie l'a déjà comme il faut
        for (int c = 0; c < 7; c++) bouge |= max_[size_t(j * 7 + c)] - min_[size_t(j * 7 + c)] > (c < 3 ? 0.002f : 0.004f);
        g.la = g.la && bouge, vifs += g.la;
        for (int c = 0; c < 3; c++) g.p[c] = float(somme[size_t(j * 3 + c)] / vues);
    }
    if (vifs < 4) return false;
    std::lock_guard<std::mutex> l(g_verrou);
    Modele& m = g_modeles[modele];
    m.os = std::move(mieux), m.note = note, g_appris++;
    return true;
}
/// Une seule fois par modèle, c'est assez : il ne change pas.
inline bool connue(uint64_t modele) {
    std::lock_guard<std::mutex> l(g_verrou);
    return g_modeles.count(modele) != 0;
}
inline const Modele* de(uint64_t modele) {
    std::lock_guard<std::mutex> l(g_verrou);
    const auto it = g_modeles.find(modele);
    return it == g_modeles.end() ? nullptr : &it->second;  // les éléments d'une unordered_map ne bougent pas
}
/// Ses jantes de droite : les mêmes qu'à gauche, retournées d'un demi-tour. Le jeu ne les retourne qu'une fois la voiture dans le champ de la caméra ; d'ici là,
/// elles sont à l'envers, et une prise les garde ainsi.
inline std::vector<int16_t> retournees(const Modele& m) {
    std::vector<int16_t> r;
    for (size_t j = 0; j < m.os.size(); j++) {
        const Garde& g = m.os[j];
        const float cote = std::fabs(g.p[0]), ecart = std::max(std::fabs(g.p[1]), std::fabs(g.p[2]));
        if (g.q[0] * g.q[0] + g.q[3] * g.q[3] < 0.02f && ecart < (cote < 0.01f ? 0.01f : 0.002f)) r.push_back(int16_t(j));
    }
    return r;
}
/// SURES : connues d'après d'autres clips. Sinon le jeu les a données par leur nom, et seul un os sans décalage compte : ce qui porte la roue en a un.
inline void redresser(const std::vector<int16_t>& jantes, bool sures, Os* v, int n) {
    for (const int16_t j : jantes) {
        if (j >= n || !v[j].la || v[j].libre || v[j].parti) continue;
        Os& o = v[j];
        if (std::max({std::fabs(o.q[0]), std::fabs(o.q[1]), std::fabs(o.q[2])}) > 0.002f || (!sures && std::fabs(o.p[0]) + std::fabs(o.p[1]) + std::fabs(o.p[2]) > 0.01f)) continue;
        o.q[0] = o.q[2] = o.q[3] = 0, o.q[1] = 1;
    }
}
}  // namespace assise
