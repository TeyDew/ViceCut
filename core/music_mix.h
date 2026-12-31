// Les musiques du film dans l'export : lues dans mods\vicecut\musiques\<f>.wav (48 kHz, stéréo, 16 bits, écrits par video\music.h), mélangées au son des
// clips à l'échantillon près. L'instant 0 du son écrit est l'instant `debut` du film. La page fait la même chose en lecture (ui/music.js).
#pragma once
#include "audio_effects.h"
#include "sound_sources.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace fond {
constexpr int HZ = 48000, TETE = 44, ADOUCI = 144;  // trois millièmes : un début ou une fin en plein son ne claque pas
/// Un morceau de musique : du film [t, t + d[ on entend la musique à partir de DE.
struct Son {
    std::string f;
    double t = 0, de = 0, d = 0, force = 1, entree = 0, sortie = 0;
    HANDLE h = INVALID_HANDLE_VALUE;
    int64_t trames = 0;
};
struct Fond {
    double debut = 0;
    float voix = 1;  // le volume du son des clips
    std::vector<Son> l;
    voix::Limiteur limite;
    std::vector<int16_t> lu;
    std::vector<float> g, d, musiques;
    std::shared_ptr<const timbre::Liste> effets;  // ceux posés sur les sons du film, pris au début de l'export
    timbre::Bus surClips, surMusiques;

    Fond() = default;
    Fond(const Fond&) = delete;
    Fond& operator=(const Fond&) = delete;
    ~Fond() { fermer(); }
    void fermer() { for (Son& s : l) if (s.h != INVALID_HANDLE_VALUE) CloseHandle(s.h), s.h = INVALID_HANDLE_VALUE; }
    /// « <début> <volume des clips> [<f>,<t>,<de>,<d>,<force>,<entrée>,<sortie> …] »
    bool lire(std::istringstream& s) {
        fermer(), l.clear(), debut = 0, voix = 1, limite = {}, surClips = {}, surMusiques = {};
        s >> debut >> voix;
        if (s.fail()) return debut = 0, voix = 1, false;
        voix = std::clamp(voix, 0.f, 1.f);
        for (std::string x; s >> x;) {
            Son q;
            std::replace(x.begin(), x.end(), ',', ' ');
            std::istringstream y(x);
            y >> q.f >> q.t >> q.de >> q.d >> q.force >> q.entree >> q.sortie;
            if (y.fail() || q.f.find_first_not_of("0123456789abcdef") != std::string::npos || q.de < 0 || q.d <= 0) return l.clear(), false;
            l.push_back(q);
        }
        return true;
    }
    /// Faux si un fichier manque.
    bool ouvrir(const std::wstring& dossier) {
        for (Son& s : l) {
            s.h = CreateFileW((dossier + L"\\" + std::wstring(s.f.begin(), s.f.end()) + L".wav").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
            LARGE_INTEGER t{};
            if (s.h == INVALID_HANDLE_VALUE || !GetFileSizeEx(s.h, &t)) return false;
            s.trames = std::max<int64_t>(0, (t.QuadPart - TETE) / 4);
        }
        return true;
    }
    /// Ajoute les musiques aux N trames S (le son des clips), qui commencent à la trame DE du son écrit.
    void mixer(float* s, int n, int64_t de) {
        const int64_t origine = std::llround(debut * HZ) + de;
        const double film = double(origine) / HZ;
        if (effets) surClips.passer(*effets, 1, s, n, film);
        if (voix != 1) for (int i = 0; i < n * 2; i++) s[i] *= voix;
        if (l.empty()) return limiter(s, n);
        musiques.assign(size_t(n) * 2, 0);
        for (Son& m : l) {
            const int64_t t0 = std::llround(m.t * HZ), t1 = t0 + std::llround(m.d * HZ), a = std::max(origine, t0), b = std::min(origine + n, t1);
            if (b <= a) continue;
            const int64_t k = a - t0 + std::llround(m.de * HZ), la = std::min(b - a, m.trames - k);
            if (la <= 0) continue;
            lu.resize(size_t(la) * 2);
            LARGE_INTEGER ou{};
            ou.QuadPart = TETE + k * 4;
            DWORD lus = 0;
            if (!SetFilePointerEx(m.h, ou, nullptr, FILE_BEGIN) || !ReadFile(m.h, lu.data(), DWORD(la * 4), &lus, nullptr)) continue;
            for (int64_t i = 0; i < int64_t(lus / 4); i++) {
                const double x = double(a - t0 + i) / HZ, reste = m.d - x;
                double v = m.force * std::clamp(std::min({1.0, m.entree > 0 ? x / m.entree : 1.0, m.sortie > 0 ? reste / m.sortie : 1.0}), 0.0, 1.0);
                v *= std::min({1.0, double(a - t0 + i + 1) / ADOUCI, double(t1 - a - i) / ADOUCI});
                float* o = musiques.data() + (a - origine + i) * 2;
                o[0] += float(v * lu[size_t(i) * 2] / 32768), o[1] += float(v * lu[size_t(i) * 2 + 1] / 32768);
            }
        }
        if (effets) surMusiques.passer(*effets, 2, musiques.data(), n, film);
        for (int i = 0; i < n * 2; i++) s[i] += musiques[size_t(i)];
        limiter(s, n);
    }
    /// Une musique forte et une explosion ensemble dépassent : le tout baisse le temps qu'il faut, sans craquer.
    void limiter(float* s, int n) {
        if (l.empty() && !(effets && !effets->empty())) return;
        constexpr int PAS = 128;
        g.resize(PAS), d.resize(PAS);
        for (int i = 0; i < n; i += PAS) {
            const int p = std::min(PAS, n - i);
            for (int j = 0; j < p; j++) g[size_t(j)] = s[(i + j) * 2], d[size_t(j)] = s[(i + j) * 2 + 1];
            limite.passer(g.data(), d.data(), p);
            for (int j = 0; j < p; j++) s[(i + j) * 2] = g[size_t(j)], s[(i + j) * 2 + 1] = d[size_t(j)];
        }
    }
};
}  // namespace fond
