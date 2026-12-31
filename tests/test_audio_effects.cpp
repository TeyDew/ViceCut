// Essai des effets de son (core/audio_effects.h), sans le jeu : écrit ce que chacun fait d'un même son, que test_audio_effects.mjs compare à ui/audio_effects.js.
#include "../core/audio_effects.h"
#include <cstdio>
#include <cstdint>
int main(int n, char** a) {
    if (n < 2) return 1;
    FILE* f = nullptr;
    if (fopen_s(&f, a[1], "wb")) return 1;
    for (int quoi = 1; quoi <= 8; quoi++) {
        const timbre::Liste l = timbre::lire(std::to_string(quoi) + ",0.1,0.8,0.8,0.2,0.15,2;" + std::to_string(quoi % 8 + 1) + ",0.5,0.3,1,0,0,3;1,0,1,1,0,0,1");
        timbre::Bus b;
        std::vector<float> s(48000 * 2);
        uint32_t g = 7;
        for (size_t i = 0; i < s.size(); i++) g = g * 1664525u + 1013904223u, s[i] = float(double(g) / 4294967296.0 - 0.5) * (i / 2 % 24000 < 3000 ? 0.8f : 0.1f);
        for (int i = 0; i < 48000; i += 128) b.passer(l, 2, s.data() + i * 2, 128, double(i) / 48000);
        fwrite(s.data(), 4, s.size(), f);
    }
    fclose(f);
}
