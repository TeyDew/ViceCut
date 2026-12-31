// Le jeu croit que quelqu'un joue. Au bout d'un moment sans une touche, il lance sa vue cinématique d'inactivité ; l'éditeur ouvert, clavier, souris et
// manette vont à la page, et ses deux bandes noires finissaient par couvrir le film.
//
//   GET_CONTROL_HOW_LONG_AGO rend : maintenant - (manette + 0x3814), l'heure de la dernière vraie touche. SET_CONTROL_VALUE_NEXT_FRAME n'y change rien.
// L'heure est donc ramenée à maintenant, une fois par seconde. Rien d'autre du jeu n'est touché : aucune touche n'est envoyée.
// (IS_CINEMATIC_IDLE_CAM_RENDERING, dans la liste de ViceHook, est mal nommée : elle dit que l'horloge est arrêtée.)
#pragma once
#include "frame_tick.h"

namespace oisif {
inline int g_etat = -1;           // -1 pas cherché, 0 introuvable, 1 prêt
inline uint8_t*(__fastcall* g_manette)(int);
inline int g_remises = 0;

inline uint8_t* suivre(uint8_t* p, uint8_t code) {
    uint8_t c[5];
    int32_t d;
    if (!p || !vh::memRead(p, c, 5) || c[0] != code) return nullptr;
    memcpy(&d, c + 1, 4);
    return p + 5 + d;
}
inline bool chercher() {
    static const uint8_t lit[]{0x2B, 0x86, 0x14, 0x38, 0, 0};  // sub eax, [rsi+3814h]
    uint8_t c[6];
    if (!vh::memRead) return false;
    auto f = static_cast<uint8_t*>(reinterpret_cast<void*>(moteur::fonction(jeu::GET_CONTROL_HOW_LONG_AGO)));
    uint8_t* g = suivre(f ? f + 0x23 : nullptr, 0xE8);
    uint8_t* m = suivre(g ? g + 4 : nullptr, 0xE8);
    uint8_t* age = suivre(g ? g + 0x10 : nullptr, 0xE9);
    if (!m || !age || !vh::memRead(age + 0xD, c, 6) || memcmp(c, lit, 6)) return false;
    g_manette = reinterpret_cast<uint8_t*(__fastcall*)(int)>(m);
    return true;
}
inline void remettre(int age) {
    __try {
        if (uint8_t* m = g_manette(0)) *reinterpret_cast<volatile int32_t*>(m + 0x3814) += age, g_remises++;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_etat = 0;
    }
}
/// Fil du script, éditeur ouvert.
inline void tic() {
    static ULONGLONG avant = 0;
    const ULONGLONG m = GetTickCount64();
    if (!g_etat || m - avant < 1000) return;
    avant = m;
    if (g_etat < 0) g_etat = chercher();
    if (g_etat != 1) return;
    const int age = vh::appel<int>(jeu::GET_CONTROL_HOW_LONG_AGO, 0, 0xA987235Fu);  // INPUT_LOOK_LR : n'importe laquelle donne la même heure
    if (age > 0) remettre(age);
}
}  // namespace oisif
