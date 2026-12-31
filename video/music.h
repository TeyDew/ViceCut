// Une musique du projet : décodée une fois pour toutes en WAV (48 kHz, stéréo), que la page et l'export lisent tel quel, donc au même endroit à
// l'échantillon près ; et ce qu'il faut pour la monter : sa forme, ses graves, et l'instant où chaque basse frappe.
//
// Une basse frappe quand l'enveloppe des graves (45 à 120 Hz) monte d'un coup. L'enveloppe vient d'une démodulation à 75 Hz et d'un lissage symétrique de 5 ms :
// pas de retard de filtre, pas d'ondulation à la fréquence de la note. L'instant gardé est celui de la mi-montée, ou du claquement qui la précède. La force compare cette montée à ce que
// la musique fait de plus fort autour : une intro calme garde ses basses, un silence n'en invente pas.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace musique {
constexpr int HZ = 48000, SOUS = 24, LENT = HZ / SOUS;  // 2 kHz : bien assez pour les graves
constexpr int PAR_S = 100;                              // la forme, en points par seconde
struct Basse { float t, force; };
struct Analyse { std::vector<uint8_t> forme, graves; std::vector<Basse> basses; };

/// Le plus grand de E entre I - A et I + B, pour chaque I.
inline std::vector<float> plusGrand(const std::vector<float>& e, int a, int b) {
    std::vector<float> r(e.size());
    std::vector<int> q(e.size());
    const int n = int(e.size());
    int tete = 0, fin = 0, j = 0;
    for (int i = 0; i < n; i++) {
        for (; j < n && j <= i + b; j++) {
            while (fin > tete && e[size_t(q[size_t(fin - 1)])] <= e[size_t(j)]) fin--;
            q[size_t(fin++)] = j;
        }
        while (q[size_t(tete)] < i - a) tete++;
        r[size_t(i)] = e[size_t(q[size_t(tete)])];
    }
    return r;
}

/// Une grosse caisse claque, puis descend dans les graves : son enveloppe a une dizaine de millièmes de retard. L'instant de ce claquement, cherché dans ce
/// qui dépasse 400 Hz juste avant T, s'il y en a un net ; sinon T. Au demi-millième.
inline float attaque(const int16_t* s, size_t n, float t) {
    constexpr int PAS = HZ / 2000, AVANT = 44, APRES = 8, MARGE = 24;  // en demi-millièmes
    const int64_t debut = int64_t(t * HZ) - int64_t(AVANT + MARGE) * PAS;
    float e[AVANT + APRES + 2 * MARGE]{};
    const double k = 1 - std::exp(-2 * 3.14159265358979 * 400 / HZ);
    double b1 = 0, b2 = 0;
    for (int i = -HZ / 100; i < int(std::size(e)) * PAS; i++) {
        const int64_t j = debut + i;
        const double x = j >= 0 && j < int64_t(n) ? double(s[j * 2]) + s[j * 2 + 1] : 0;
        b1 += k * (x - b1);
        const double y = x - b1;
        b2 += k * (y - b2);
        if (i >= 0) e[i / PAS] += float((y - b2) * (y - b2));
    }
    int ou = -1;
    float mieux = 3.2f;  // en énergie
    for (int i = MARGE; i < MARGE + AVANT + APRES; i++) {
        float avant = 1, apres = 0;
        for (int j = 1; j <= 16; j++) avant += e[i - j] / 16;
        for (int j = 0; j < 8; j++) apres += e[i + j] / 8;
        if (e[i] > avant * 1.5f && apres / avant > mieux) mieux = apres / avant, ou = i;
    }
    return ou < 0 ? t : std::max(0.f, float(double(debut + int64_t(ou) * PAS) / HZ));
}

/// S : N trames, gauche et droite.
inline Analyse analyser(const int16_t* s, size_t n) {
    Analyse r;
    const size_t m = n / SOUS, pas = HZ / PAR_S;
    for (size_t i = 0; i < n; i += pas) {
        int c = 0;
        for (size_t k = i; k < std::min(n, i + pas); k++) c = std::max({c, std::abs(int(s[k * 2])), std::abs(int(s[k * 2 + 1]))});
        r.forme.push_back(uint8_t(std::min(255, c * 255 / 32767)));
    }
    if (m < size_t(LENT / 5)) return r.graves.assign(r.forme.size(), 0), r;
    // Vers 2 kHz : une moyenne double (triangle) étouffe tout ce qui se replierait dans les graves.
    std::vector<float> x(m);
    for (size_t i = 0; i < m; i++) {
        double v = 0;
        for (int k = -SOUS + 1; k < SOUS; k++) {
            const int64_t j = int64_t(i) * SOUS + k;
            if (j >= 0 && j < int64_t(n)) v += (SOUS - std::abs(k)) * (double(s[j * 2]) + s[j * 2 + 1]);
        }
        x[i] = float(v / (2.0 * 32768 * SOUS * SOUS));
    }
    constexpr double SIGMA = 0.005 * LENT;
    constexpr int BORD = int(SIGMA * 4);
    double g[BORD + 1], somme = 0;
    for (int k = 0; k <= BORD; k++) g[k] = std::exp(-0.5 * k * k / (SIGMA * SIGMA)), somme += k ? 2 * g[k] : g[k];
    std::vector<float> a(m), b(m), e(m);
    for (size_t i = 0; i < m; i++) {
        const double w = 2 * 3.14159265358979 * 75 * double(i % LENT) / LENT;
        a[i] = float(x[i] * std::cos(w)), b[i] = float(x[i] * std::sin(w));
    }
    for (size_t i = 0; i < m; i++) {
        double p = a[i] * g[0], q = b[i] * g[0];
        for (int k = 1; k <= BORD; k++) {
            if (i >= size_t(k)) p += a[i - size_t(k)] * g[k], q += b[i - size_t(k)] * g[k];
            if (i + size_t(k) < m) p += a[i + size_t(k)] * g[k], q += b[i + size_t(k)] * g[k];
        }
        e[i] = float(2 * std::sqrt(p * p + q * q) / somme);
    }
    std::vector<float> tri(e);
    const size_t rang = tri.size() * 98 / 100;
    std::nth_element(tri.begin(), tri.begin() + long(rang), tri.end());
    const float fort = std::max(tri[rang], 1e-6f);
    for (size_t i = 0; i < r.forme.size(); i++) {
        float c = 0;
        for (size_t k = i * LENT / PAR_S; k < std::min(m, (i + 1) * LENT / PAR_S); k++) c = std::max(c, e[k]);
        r.graves.push_back(uint8_t(std::min(255.f, c / fort * 235)));
    }
    if (fort < 0.004f) return r;  // aucun grave : une voix, un piano
    const std::vector<float> autour = plusGrand(e, 4 * LENT, 4 * LENT);
    constexpr int AVANT = LENT * 60 / 1000, APRES = LENT * 60 / 1000, ECART = LENT * 110 / 1000, PENTE = LENT * 20 / 1000;
    struct Vue { int i; float force; };
    std::vector<Vue> vues;
    const int N = int(m);
    const auto en = [&](int i) { return i < 0 ? 0.f : e[size_t(std::min(i, N - 1))]; };
    const auto pente = [&](int i) { return en(i + PENTE / 2) - en(i - PENTE / 2); };
    for (int i = 0; i < N; i++) {
        const float p = pente(i), ref = std::max(autour[size_t(i)], 0.3f * fort);
        if (p < 0.06f * ref || p < pente(i - 1) || p <= pente(i + 1)) continue;
        // Le creux juste avant, le sommet juste après, et la mi-montée entre les deux.
        int bas = i, haut = i;
        for (int k = i; k >= i - AVANT; k--) if (en(k) < en(bas)) bas = k;
        for (int k = i; k <= std::min(N - 1, i + APRES); k++) if (en(k) > en(haut)) haut = k;
        const float saut = en(haut) - en(bas), force = saut / ref;
        if (force < 0.12f || en(haut) < 1.35f * en(bas)) continue;
        int q = haut;
        while (q > bas && en(q) > en(bas) + saut * 0.5f) q--;
        vues.push_back({std::max(0, q), std::min(1.f, force)});
    }
    for (const Vue& v : vues) {
        if (!r.basses.empty() && v.i - int(std::lround(r.basses.back().t * LENT)) < ECART) {
            if (v.force > r.basses.back().force * 1.25f) r.basses.back() = {float(v.i) / LENT, v.force};
            continue;
        }
        r.basses.push_back({float(v.i) / LENT, v.force});
    }
    for (Basse& c : r.basses) c.t = attaque(s, n, c.t);
    return r;
}

inline std::string base64(const std::vector<uint8_t>& o) {
    static const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string s;
    for (size_t i = 0; i < o.size(); i += 3) {
        const uint32_t v = uint32_t(o[i]) << 16 | (i + 1 < o.size() ? uint32_t(o[i + 1]) << 8 : 0) | (i + 2 < o.size() ? o[i + 2] : 0u);
        s += A[v >> 18], s += A[v >> 12 & 63], s += i + 1 < o.size() ? A[v >> 6 & 63] : '=', s += i + 2 < o.size() ? A[v & 63] : '=';
    }
    return s;
}
inline std::string enJson(const Analyse& a, size_t n) {
    char t[64];
    snprintf(t, sizeof t, "{\"duree\":%.4f,\"parS\":%d,", double(n) / HZ, PAR_S);
    std::string s = t;
    s += "\"forme\":\"" + base64(a.forme) + "\",\"graves\":\"" + base64(a.graves) + "\",\"basses\":[";
    for (size_t i = 0; i < a.basses.size(); i++) snprintf(t, sizeof t, "%s[%.4f,%.2f]", i ? "," : "", double(a.basses[i].t), double(a.basses[i].force)), s += t;
    return s + "]}";
}
}  // namespace musique
