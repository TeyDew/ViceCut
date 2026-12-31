// Le surlignage du jeu sans son effet sur le reste de l'image.
//
// La pile « HintCamHighlight » empile sept couches : vignette, éclaircissement, teinte du monde, flou, teinte de ce qui est marqué, une
// déformation et une dernière qui ne se voit pas. Seule la cinquième ne touche que ce qui est marqué (vu en photo : le
// reste de l'image ne bouge plus). Le temps du surlignage, la force des six autres est mise à zéro dans la fiche de la pile, puis rendue.
//   fiche -> +0 la pile : +118 les couches (nombre, place, adresse) ; une couche : 0x80 octets, +24 sa force, +68 son rang, +6C son genre
#pragma once
#include "vicehook.h"

#include <cmath>
#include <cstring>

namespace isole {
constexpr int COUCHES = 7, ENTITE = 4;
constexpr float ORDINAIRES[COUCHES]{1, 1, 0.75f, 1, 1, 1, 1};
inline void*(__fastcall* g_fiche)(uint32_t);
inline int g_etat = -1;          // -1 pas cherché, 0 introuvable ou différent, 1 isolé quand on veut
inline uint8_t* g_couches = nullptr;  // celles que l'on a changées
inline const char* g_pourquoi = "pas encore cherché";

inline bool ecrire(uint8_t* c, const float* v) {
    bool bon = true;
    for (int i = 0; i < COUCHES; i++) bon &= vh::memWrite(c + size_t(i) * 0x80 + 0x24, &v[i], 4) != 0;
    return bon;
}
/// Avant de jouer la pile. Faux : elle garde ses effets sur toute l'image.
inline bool isoler(uint32_t pile) {
    if (g_etat == 0) return false;
    if (!g_fiche) {
        g_etat = 0;
        if (!vh::patternFind || !vh::memRead || !vh::memWrite) return g_pourquoi = "ce ViceHook ne lit pas la mémoire", false;
        int n = 0;
        void* p = vh::patternFind("85 C9 74 76 44 8B 05 ? ? ? ? 45 85 C0 74 6A 48 8B 05 ? ? ? ? 41 FF C8 44 89 C2 21 CA 44 8B 14 D0 45 85 D2 41 0F 95 C1 41 0F 94 C3 41 39 CA", &n);
        if (!p || n != 1) return g_pourquoi = "la fonction des piles d'effets est introuvable", false;
        g_fiche = reinterpret_cast<decltype(g_fiche)>(p);
    }
    g_etat = 0;
    uint8_t *f = static_cast<uint8_t*>(g_fiche(pile)), *d = nullptr, *c = nullptr;
    struct { uint32_t n, place; uint8_t* p; } t{};
    if (!f || !vh::memRead(f, &d, 8) || !d || !vh::memRead(d + 0x118, &t, sizeof t) || t.n != COUCHES || !(c = t.p)) return g_pourquoi = "la pile n'a pas la forme attendue", false;
    for (int i = 0; i < COUCHES; i++) {
        float v = -1;
        if (!vh::memRead(c + size_t(i) * 0x80 + 0x24, &v, 4) || (std::fabs(v - ORDINAIRES[i]) > 0.01f && v != 0)) return g_pourquoi = "les couches de la pile sont différentes", false;
    }
    float v[COUCHES]{};
    v[ENTITE] = 1;
    if (!ecrire(c, v)) return ecrire(c, ORDINAIRES), g_pourquoi = "les couches ne se changent pas", false;
    return g_couches = c, g_etat = 1, g_pourquoi = "", true;
}
inline void rendre() {
    if (g_couches) ecrire(g_couches, ORDINAIRES), g_couches = nullptr;
}
}  // namespace isole
