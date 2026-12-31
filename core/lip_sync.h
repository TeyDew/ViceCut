// Les lèvres de ceux que le jeu n'avait pas animées.
//
// Le jeu ne calcule un visage que s'il est à l'image et assez près. Pendant un enregistrement, celui qui crie dans le dos du joueur n'a donc pas de visage : au
// montage, sa voix sort d'une bouche fermée. Sur un clip de 277 s, 100 phrases sur 149 étaient dans ce cas.
//
// Sa voix, elle, est gardée à part (sound_sources.h), avec sa place. Le jeu a pour les paroles six courbes de distance à lui, dont tout le reste
// se passe (tirs, pas, vêtements, moteurs) ; leur numéro change d'une partie à l'autre, leur forme jamais. Elle sort à une cinquantaine de centimètres au-dessus du milieu du corps : on sait donc qui parle. De son volume et de son timbre, pris toutes les seize
// millisecondes, on tire la mâchoire et les lèvres, dans les proportions relevées sur les visages que le jeu a calculés.
//
// Rien ici ne touche à un visage que la prise a gardé, même immobile : c'est ce que le jeu montrait.
#pragma once
#include "face.h"
#include "sound_sources.h"

#include <array>

namespace paroles {
constexpr int PAS = 3, PAR_PAGE = voix::PAGE / PAS;            // en blocs : 16 ms
constexpr float DT = float(PAS * voix::BLOC) / voix::HZ;
constexpr int BANDES = 5;                                       // grave, ouverture (a), devant (i, é), souffle (s, ch), tout

struct Pas { float v[BANDES]{}; };
struct Phrase {
    uint32_t cle = 0;
    float t = 0;                                                // l'instant du premier pas
    int piste = -1;
    std::vector<Pas> pas;
    struct Lieu { float t, p[3]; };
    std::vector<Lieu> lieux;
    static constexpr int SORTIES = 7;
    std::vector<std::array<float, SORTIES>> bouche;             // ce que fait la bouche, pas à pas : une fois qu'on sait qui parle
    float fin() const { return t + float(std::max(pas.size(), bouche.size())) * DT; }
};

/// Un filtre passe-bande du second ordre.
struct Bande {
    float b0 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    Bande(float centre, float q) {
        const float w = 2 * place::PI * centre / voix::HZ, al = std::sin(w) / (2 * q), a0 = 1 + al;
        b0 = al / a0, a1 = -2 * std::cos(w) / a0, a2 = (1 - al) / a0;
    }
    float passer(float x) {
        const float y = b0 * (x - x2) - a1 * y1 - a2 * y2;
        x2 = x1, x1 = x, y2 = y1, y1 = y;
        return y;
    }
};

/// Les courbes des paroles, en décibels à 20, 30 et 50 mètres : parler, crier, hurler… Relevées dans six prises de trois parties.
inline constexpr float COURBES[][3]{{-11.9f, -17.9f, -32.7f}, {-5.9f, -8.6f, -12.f}, {-3.7f, -7.f, -18.1f}, {-6.7f, -11.3f, -21.4f}, {-2.2f, -4.f, -8.5f}, {-7.2f, -12.8f, -25.f}};
inline uint32_t reconnaitre(const voix::Fichier& f) {
    uint32_t r = 0;
    for (int c = 0; c < int(f.e.courbes) && c < 32; c++)
        for (const auto& x : COURBES) if (std::fabs(f.decibels(c, 20) - x[0]) < 0.3f && std::fabs(f.decibels(c, 30) - x[1]) < 0.4f && std::fabs(f.decibels(c, 50) - x[2]) < 0.6f) r |= 1u << c;
    return r;
}

/// Toutes les phrases d'une prise, dans l'ordre. ARRET : le clip est fermé, inutile de finir.
inline std::vector<Phrase> lire(const std::wstring& chemin, const std::atomic<bool>& arret) {
    std::vector<Phrase> r;
    voix::Fichier f;
    if (!f.ouvrir(chemin)) return r;
    struct Encours { size_t i; double fin; Bande b[4]{{300, 0.9f}, {850, 1.1f}, {2200, 1.f}, {6000, 0.8f}}; };
    std::unordered_map<uint32_t, Encours> en;
    const uint32_t siennes = reconnaitre(f);
    if (!siennes) return r;
    std::vector<uint8_t> o;
    for (const auto& w : f.pages) {
        if (arret) return {};
        o.resize(w.octets);
        if (!f.lire(w.ou, o.data(), w.octets)) break;
        size_t i = 0;
        for (uint32_t s = 0; s < w.suites; s++) {
            voix::EnTeteSuite h;
            if (i + sizeof h > o.size()) break;
            memcpy(&h, &o[i], sizeof h), i += sizeof h;
            const size_t c = size_t(h.cles) * sizeof(voix::Cle), n = size_t(h.n) * voix::BLOC;
            if (!h.n || h.de + h.n > voix::PAGE || h.pas > 88 || i + c + n / 2 > o.size()) break;
            const size_t ici = i;
            i += c + n / 2;
            if (h.genre != 1 || h.ca > 31 || !(siennes >> h.ca & 1) || !h.cles) continue;
            const double de = w.film + h.de * voix::DT;
            auto [it, neuf] = en.try_emplace(h.cle, Encours{r.size(), de});
            if (!neuf && de - it->second.fin > 0.2) it->second = {r.size(), de}, neuf = true;
            Encours& e = it->second;
            if (neuf) r.push_back({h.cle, float(de)});
            Phrase& p = r[e.i];
            p.pas.resize(size_t(std::max(0., std::round((de - p.t) / DT))));  // un trou au milieu : du silence
            for (int k = 0; k < int(h.cles); k++) {
                voix::Cle y;
                memcpy(&y, &o[ici + size_t(k) * sizeof y], sizeof y);
                const float t = float(w.film + (h.cles == 1 ? h.de : k * voix::SOUS) * voix::DT);
                if (h.cles == 1 || (k * voix::SOUS >= h.de && k * voix::SOUS <= h.de + h.n)) p.lieux.push_back({t, {y.p[0], y.p[1], y.p[2]}});
            }
            voix::Cle y0;
            memcpy(&y0, &o[ici], sizeof y0);
            const float gain = h.echelle * std::fabs(y0.base);
            voix::Ima m;
            m.v = h.depart, m.pas = h.pas;
            Pas q;
            size_t dans = 0;
            const auto poser = [&] { for (float& x : q.v) x = std::sqrt(x / float(dans)); p.pas.push_back(q), q = {}, dans = 0; };
            for (size_t j = 0; j < n; j++) {
                const uint8_t oct = o[ici + c + j / 2];
                const float x = float(m.suivre(j & 1 ? oct >> 4 : oct & 15)) * gain;
                for (int b = 0; b < 4; b++) { const float y = e.b[b].passer(x); q.v[b] += y * y; }
                q.v[4] += x * x;
                if (++dans == PAS * voix::BLOC) poser();
            }
            if (dans > voix::BLOC) poser();
            e.fin = de + h.n * voix::DT;
        }
    }
    std::erase_if(r, [](const Phrase& p) { return p.pas.size() < 6; });
    return r;
}

// ---------------------------------------------------------------- de la voix à la bouche
/// Appris sur vingt-cinq phrases dont le jeu avait calculé le visage (2 125 pas). Sur une phrase que le calcul n'a pas vue, sa mâchoire suit celle du
/// jeu avec une ressemblance de 0,79 (médiane), sans avance ni retard. Les lèvres se devinent moins bien : elles accompagnent. Pour chaque sortie : volume, volume
/// × force, puis quatre fois volume × part d'une bande, sur l'instant, juste avant et juste après.
inline constexpr float POIDS[Phrase::SORTIES][18]{
    {-0.0670f, -0.0433f, 0.0422f, -0.1092f, -0.0600f, 0.0538f, -0.0393f, -0.0203f, -0.0418f, -0.0634f, -0.0004f, 0.0332f, -0.0248f, -0.0679f, 0.0153f, -0.0929f, -0.0595f, 0.0300f},
    {-0.0215f, 0.0150f, -0.0454f, -0.0381f, 0.0141f, 0.0113f, 0.0028f, -0.0354f, -0.0489f, -0.0371f, 0.0434f, 0.0203f, -0.0107f, 0.0353f, -0.0573f, -0.0464f, -0.0052f, 0.0525f},
    {-0.0244f, 0.0027f, -0.0351f, -0.0383f, 0.0117f, 0.0046f, -0.0107f, -0.0405f, -0.0534f, -0.0253f, 0.0336f, 0.0086f, -0.0136f, 0.0294f, -0.0434f, -0.0472f, -0.0041f, 0.0395f},
    {-0.0469f, 0.0574f, -0.0684f, 0.0043f, -0.1347f, 0.0979f, -0.0202f, -0.0659f, -0.0831f, -0.0000f, -0.0511f, 0.0419f, -0.0990f, 0.0786f, -0.0490f, 0.0283f, -0.1747f, 0.0800f},
    {-0.0442f, 0.0649f, -0.0686f, 0.0048f, -0.1217f, 0.0853f, -0.0158f, -0.0356f, -0.0618f, -0.0135f, -0.0553f, 0.0484f, -0.0991f, 0.0716f, -0.0472f, 0.0107f, -0.1685f, 0.0667f},
    {0.0721f, 0.0141f, -0.0143f, -0.0148f, 0.0317f, 0.0415f, 0.1103f, -0.0105f, 0.0372f, -0.0875f, 0.0414f, 0.0500f, 0.0325f, 0.0594f, -0.0447f, 0.0176f, 0.0199f, 0.0609f},
    {0.0916f, 0.0441f, 0.0108f, -0.0228f, 0.1256f, -0.0055f, 0.0991f, 0.0414f, 0.1011f, -0.1617f, 0.0631f, 0.0257f, 0.0446f, 0.1090f, 0.0201f, -0.0677f, 0.0500f, 0.0476f}};
struct Commande { uint32_t cle; int sortie; };
/// Quatre commandes, à 1 au repos, collent la lèvre du haut à celle du bas : la mâchoire s'ouvrait derrière des lèvres scellées. Sortie COLLE : elles
/// lâchent dès qu'elle s'ouvre.
constexpr int COLLE = Phrase::SORTIES;
/// Mâchoire (deuxième nombre), lèvre du haut et du bas amincies, retroussées, la haute levée, la basse baissée ; à droite et à gauche. Par nom croissant.
inline const std::array<Commande, 17>& commandes() {
    static const auto t = [] {
        std::array<Commande, 17> v{{{0x2B0AAF63, COLLE}, {0x5919A1A2, COLLE}, {0x7C41602E, COLLE}, {0x9443172B, COLLE}, {0xFFA72C3Eu + 0x9E3779B9u, 0}, {0x19D649D2, 1}, {0xBC11FCBE, 1}, {0xEA1ACBAF, 2}, {0xC20A6996, 2}, {0xDAB0BAA2, 3}, {0x0C7D6BE3, 3},
                                    {0x060BB87A, 4}, {0xBBC54EE8, 4}, {0x69C86D97, 5}, {0x9E7C5DA4, 5}, {0x3F1E068A, 6}, {0x56833078, 6}}};
        std::sort(v.begin(), v.end(), [](const Commande& a, const Commande& b) { return a.cle < b.cle; });
        return v;
    }();
    return t;
}
inline void articuler(Phrase& p) {
    const int n = int(p.pas.size());
    std::vector<float> f(p.pas.size());
    for (int i = 0; i < n; i++) f[size_t(i)] = p.pas[size_t(i)].v[4] * 1e5f;
    std::vector<float> trie = f;
    std::nth_element(trie.begin(), trie.begin() + n * 9 / 10, trie.end());
    const float fort = trie[size_t(n * 9 / 10)] + 1e-3f, L = std::clamp(std::log(fort / 1000), -1.5f, 1.2f), peu = 0.01f * fort;
    std::vector<std::array<float, 6>> x(p.pas.size());
    for (int i = 0; i < n; i++) {
        const float E = std::log1p(10 * f[size_t(i)] / fort) / std::log(11.f);
        x[size_t(i)] = {E, E * L};
        for (int b = 0; b < 4; b++) x[size_t(i)][size_t(2 + b)] = E * std::log((p.pas[size_t(i)].v[b] * 1e5f + peu) / (f[size_t(i)] + peu));
    }
    constexpr int DE[]{-1, -5, 2}, A[]{1, -2, 5};
    p.bouche.assign(p.pas.size(), {});
    for (int i = 0; i < n; i++) {
        float t[18]{};
        for (int g = 0; g < 3; g++)
            for (int k = std::max(0, i + DE[g]); k <= std::min(n - 1, i + A[g]); k++)
                for (int j = 0; j < 6; j++) t[g * 6 + j] += x[size_t(k)][size_t(j)] / float(A[g] - DE[g] + 1);
        for (int o = 0; o < Phrase::SORTIES; o++) {
            float y = 0;
            for (int j = 0; j < 18; j++) y += POIDS[o][j] * t[j];
            p.bouche[size_t(i)][size_t(o)] = o ? std::clamp(y, 0.f, 0.6f) : std::clamp(y, -0.6f, 0.f);
        }
    }
    p.pas = {}, p.lieux = {};
}
/// La bouche de P à l'instant T, dans V et CLE, prêtes pour face.h ; POIDS_ : de 0 à 1, pour entrer et sortir sans saut. Rend combien de commandes, 0 s'il se tait.
constexpr float BORD = 0.12f;
inline int aLinstant(const Phrase& p, float t, float* v, uint32_t* cle, float& poids_) {
    const float fin = p.fin();
    if (p.bouche.empty() || t < p.t - BORD || t > fin + BORD) return 0;
    poids_ = std::min({1.f, (t - p.t + BORD) / BORD, (fin + BORD - t) / BORD});
    const float x = std::clamp((t - p.t) / DT - 0.5f, 0.f, float(p.bouche.size() - 1));
    const size_t i = size_t(x), j = std::min(i + 1, p.bouche.size() - 1);
    int n = 0;
    const auto dit = [&](int o) { return p.bouche[i][size_t(o)] + (p.bouche[j][size_t(o)] - p.bouche[i][size_t(o)]) * (x - float(i)); };
    for (const Commande& c : commandes()) cle[n] = c.cle, v[n++] = c.sortie == COLLE ? std::clamp(1 + dit(0) / 0.05f, 0.f, 1.f) : dit(c.sortie);
    return n;
}
}  // namespace paroles
