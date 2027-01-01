// La graine d'un véhicule : le jeu en tire sa plaque et ses autocollants.
//
// Une pièce d'autocollants ne dit que le thème : lesquels, et où, le jeu le tire de la graine. Une plaque ordinaire en est tirée tout entière, caractère par
// caractère, espaces compris. La prise garde la graine ; les plus anciennes non, on la retrouve alors par la plaque.
//
// Une pièce des voitures de police et des taxis porte le numéro peint sur le toit (trois chiffres). À chaque montage de la plaque, le jeu part de ce numéro, tire les cinq autres de la
// graine du véhicule et réécrit le tout : une plaque posée ne tient pas. La graine, elle, est tirée à la création et ne change plus. Redonnée à la copie, le
// jeu réécrit de lui-même la plaque de la prise, et le petit numéro du pare-chocs, qui en est tiré.
//
//   entité d'un véhicule : +0xF8 sa graine (16 bits). L'endroit est relu dans le code du jeu.
#pragma once
#include "transforms.h"
#include "vicehook.h"

#include <cstdint>
#include <cstring>

namespace graine {
constexpr int TOIT = 3, PLAQUE = 8;
constexpr uint64_t PAS = 0x5CDCFAA7;

/// Le tirage du jeu.
struct Tirage {
    uint64_t s;
    explicit Tirage(uint16_t g) : s((g ? g : 1) * PAS + ((uint32_t(g) << 16) ^ g)) {}
    uint32_t tirer() { s = uint32_t(s) * PAS + (s >> 32); return uint32_t(s & 0x7FFFFFFF); }
    int chiffre() { return int(tirer() % 10); }
};
inline bool deService(const char* plaque) {
    for (int i = 0; i < PLAQUE; i++) if (plaque[i] < '0' || plaque[i] > '9') return false;
    return true;
}
/// Ce tirage donne-t-il cette plaque ? Le modèle courant, « AB1  23C », ne commence que par A à I ; les autres, jamais par W.
inline bool donne(Tirage t, const char* p) {
    const bool courante = p[3] == ' ' && p[4] == ' ';
    for (int i = 0; i < PLAQUE; i++) {
        const uint32_t x = t.tirer();
        if (p[i] == ' ') continue;
        if (p[i] >= '0' && p[i] <= '9') {
            if (char('0' + x % 10) != p[i]) return false;
            continue;
        }
        const char c = char('A' + x % (!i && courante ? 9 : 26));
        if ((!i && c == 'W' ? 'X' : c) != p[i]) return false;
    }
    return true;
}
/// La graine d'une plaque ordinaire ; -1 : aucune. Une plaque refusée par le jeu est retirée à la suite, d'où les essais.
inline int ordinaire(const char* plaque) {
    bool lettre = false;
    for (int i = 0; i < PLAQUE; i++) {
        const char c = plaque[i];
        if (!(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != ' ') return -1;
        lettre |= c >= 'A';
    }
    if (!lettre || plaque[0] == 'W' || (plaque[3] == ' ' && plaque[4] == ' ' && plaque[0] > 'I')) return -1;
    for (int essai = 0; essai < 5; essai++)
        for (uint32_t g = 0; g < 0x10000; g++) {
            Tirage t{uint16_t(g)};
            for (int i = 0; i < essai * PLAQUE; i++) t.tirer();
            if (donne(t, plaque)) return int(g);
        }
    return -1;
}
/// Pour un numéro de service, celle qui le redonne. Le jeu refuse parfois son premier tirage et recommence : faute de savoir lesquels, on prend alors la plus proche, par la
/// gauche, où se lit le numéro du pare-chocs. Pour une autre plaque : une graine quelconque, toujours la même.
inline uint16_t de(const char* plaque) {
    if (!deService(plaque)) {
        uint32_t h = 2166136261u;
        for (int i = 0; i < PLAQUE && plaque[i]; i++) h = (h ^ uint8_t(plaque[i])) * 16777619u;
        return uint16_t(h ^ h >> 16);
    }
    int mieux = -1;
    uint16_t r = 0;
    for (uint32_t g = 0; g < 0x10000 && mieux < PLAQUE - TOIT; g++) {
        Tirage t{uint16_t(g)};
        int n = 0;
        while (n < PLAQUE - TOIT && t.chiffre() == plaque[TOIT + n] - '0') n++;
        if (n > mieux) mieux = n, r = uint16_t(g);
    }
    return r;
}

inline int g_ou = -1;  // où elle est dans l'entité ; -1 : pas encore cherché, 0 : introuvable
inline bool pret() {
    if (g_ou >= 0) return g_ou > 0;
    g_ou = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    const auto c = static_cast<const uint8_t*>(vh::patternFind("80 7F 30 02 75 07 0F B7 9F ? ? 00 00 48 89 F1 48 89 FA E8", &n));
    if (!c || n != 1) return false;
    uint16_t ou;
    memcpy(&ou, c + 9, sizeof ou);
    if (ou >= 0x40 && ou < 0x400 && !(ou & 1)) g_ou = ou;
    return g_ou > 0;
}
inline bool ecrireGarde(const Entite& e, uint16_t g) {
    __try {
        const auto o = const_cast<uint8_t*>(static_cast<const uint8_t*>(static_cast<const void*>(place::g_resoudre(&e))));
        if (!o || o[0x30] != 2) return false;
        memcpy(o + g_ou, &g, sizeof g);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline int lireGarde(const Entite& e) {
    __try {
        const auto o = static_cast<const uint8_t*>(static_cast<const void*>(place::g_resoudre(&e)));
        if (!o || o[0x30] != 2) return -1;
        uint16_t g;
        memcpy(&g, o + g_ou, sizeof g);
        return g;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
/// -1 : on ne sait pas.
inline int lire(const Entite& e) { return place::g_resoudre && pret() ? lireGarde(e) : -1; }
/// À une copie, dès sa création. Sans graine gardée, celle de la plaque. Faux : le jeu garde la sienne.
inline bool poser(const Entite& e, const char* plaque, int gardee = -1) {
    if (gardee < 0 && !*plaque) return false;
    return place::g_resoudre && pret() && ecrireGarde(e, gardee >= 0 ? uint16_t(gardee) : de(plaque));
}
}
