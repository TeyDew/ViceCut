// Le bruit des VFX : une explosion posée au montage s'entend, si on le veut.
//
// Une douzaine de bruits (dossier sounds\, sons\ une fois installé : 48 kHz, une voie), choisis par la page pour chaque modèle avec leur hauteur et leur volume. L'explosion et les
// feux sont ceux du jeu, repris couche par couche d'une prise ; la vapeur, l'eau, les arcs électriques et la meule sont calculés. Un bruit qui dure
// boucle sans couture. Tout part de l'instant de la prise : au ralenti il traîne comme les autres, et l'export donne le même son que l'aperçu.
#pragma once
#include "sound_sources.h"

#include <mutex>
#include <string>
#include <vector>

namespace bruitage {
constexpr int MAX = 16;
/// Un bruit à une image : lequel, quand il a commencé dans la prise, où il est.
struct Bruit { uint64_t cle = 0; int son = 0; float t0 = 0, hauteur = 1, volume = 0; Vec p{}; };
struct Liste { Bruit l[MAX]; int n = 0; };
/// FORCE : ce qu'il vaut à deux mètres ; PORTEE : les mètres au bout desquels il en a perdu la moitié.
struct Son { const wchar_t* nom; bool boucle; float force, portee; std::vector<int16_t> pcm; };
inline Son g_sons[]{{L"", false, 0, 1, {}}, {L"explosion", false, 1.25f, 22, {}}, {L"brasier", true, 0.8f, 7, {}}, {L"feu", true, 0.55f, 4, {}}, {L"vapeur", true, 0.4f, 4, {}},
                    {L"eau", true, 0.6f, 5, {}}, {L"jet", true, 0.45f, 6, {}}, {L"gerbe", false, 0.8f, 9, {}}, {L"arc", true, 0.55f, 5, {}}, {L"claquement", false, 0.9f, 10, {}},
                    {L"meule", true, 0.35f, 6, {}}, {L"souffle", true, 0.8f, 14, {}}, {L"artifice", false, 1.1f, 45, {}}};
constexpr int NB = int(std::size(g_sons));
inline std::wstring dossier;
inline std::once_flag g_une;
inline std::atomic<int> g_prets{0};  // combien sont lus

/// Lus une fois, avant le premier film qui s'ouvre.
inline void charger() {
    std::call_once(g_une, [] {
        int n = 0;
        for (Son& s : g_sons) {
            if (!*s.nom) continue;
            const HANDLE f = CreateFileW((dossier + L"\\" + s.nom + L".wav").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f == INVALID_HANDLE_VALUE) continue;
            LARGE_INTEGER t{};
            uint8_t e[44];
            DWORD lu = 0;
            if (GetFileSizeEx(f, &t) && t.QuadPart > 1000 && t.QuadPart < 20'000'000 && ReadFile(f, e, 44, &lu, nullptr) && lu == 44 && !memcmp(e, "RIFF", 4) && !memcmp(e + 36, "data", 4) && e[22] == 1 && e[34] == 16) {
                s.pcm.resize(size_t(t.QuadPart - 44) / 2);
                if (!ReadFile(f, s.pcm.data(), DWORD(s.pcm.size() * 2), &lu, nullptr) || lu != s.pcm.size() * 2) s.pcm.clear();
                n += !s.pcm.empty();
            }
            CloseHandle(f);
        }
        g_prets = n;
    });
}

struct Melange {
    struct Voie { Bruit b; float g = 0, d = 0, passe = 0; bool vu = false; };
    std::vector<Voie> voies;
    void oublier() { voies.clear(); }
    /// Ajoute à G et D les N échantillons de la prise à partir de X.
    void verser(const Liste& l, double x, int n, const voix::Oreille& o, float* G, float* D) {
        if (!g_prets || (!l.n && voies.empty())) return;
        for (Voie& v : voies) v.vu = false;
        for (int i = 0; i < l.n && i < MAX; i++) {
            const Bruit& b = l.l[i];
            if (b.son <= 0 || b.son >= NB) continue;
            auto v = std::find_if(voies.begin(), voies.end(), [&](const Voie& y) { return y.b.cle == b.cle && y.b.son == b.son; });
            if (v == voies.end()) {
                voies.push_back({b}), v = voies.end() - 1;
                if (!g_sons[b.son].boucle) entendu(b, o, v->g, v->d);  // un coup part à plein, une flamme monte
            }
            v->b = b, v->vu = true;
        }
        for (Voie& v : voies) {
            const Son& s = g_sons[v.b.son];
            float vg = 0, vd = 0;
            const float loin = entendu(v.b, o, vg, vd);
            if (!v.vu) vg = vd = 0;
            vg = v.g + (vg - v.g) * 0.25f, vd = v.d + (vd - v.d) * 0.25f;
            const float pg = (vg - v.g) / float(n), pd = (vd - v.d) / float(n), coupe = 1 - std::exp(-2 * place::PI * std::min(16000.f / (1 + loin / 60), 16000.f) / voix::HZ);
            const double T = double(s.pcm.size());
            for (int i = 0; i < n && T > 1; i++) {
                double k = (x - double(v.b.t0) + double(i) / voix::HZ) * v.b.hauteur * voix::HZ;
                float y = 0;
                if (s.boucle) k -= std::floor(k / T) * T;
                if (k >= 0 && k < T) {
                    const size_t a = std::min(size_t(k), s.pcm.size() - 1), b = a + 1 < s.pcm.size() ? a + 1 : s.boucle ? 0 : a;
                    y = (float(s.pcm[a]) + (float(s.pcm[b]) - float(s.pcm[a])) * float(k - double(a))) / 32768;
                }
                v.passe += (y - v.passe) * coupe;
                G[i] += v.passe * (v.g + pg * float(i)), D[i] += v.passe * (v.d + pd * float(i));
            }
            v.g = vg, v.d = vd;
        }
        std::erase_if(voies, [](const Voie& v) { return !v.vu && v.g + v.d < 1e-4f; });
    }
    /// Ce qu'une oreille en O entend de B, à gauche et à droite. Rend sa distance.
    static float entendu(const Bruit& b, const voix::Oreille& o, float& g, float& d) {
        const float v[3]{b.p.x - o.p[0], b.p.y - o.p[1], b.p.z - o.p[2]}, loin = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        const Son& s = g_sons[b.son];
        const float r = loin / (s.portee * 14), a = s.force * b.volume * s.portee / (s.portee + std::max(0.f, loin - 2)) / (1 + r * r), c = voix::Table::cote(v, loin, o);
        return g = a * std::cos(c), d = a * std::sin(c), loin;
    }
};
}  // namespace bruitage
