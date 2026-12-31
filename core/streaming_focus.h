// Le jeu charge la ville autour du joueur, pas autour de la caméra d'un script. Tant que le joueur tenait son rôle dans la prise, il y était, et tout
// se chargeait. Resté ailleurs (un autre personnage que dans la prise, un sujet lointain), la route n'était plus qu'une forme lisse, sans fin
// (un clip à dix kilomètres). ViceCut dit donc au jeu d'où l'on regarde dès que la caméra s'éloigne de lui, et le lui rend à la fermeture.
//
// Là où il attend, le sol n'est plus chargé : il y reste figé, puis encore à la fermeture, jusqu'à ce que son sol soit revenu.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include "vicehook.h"

namespace foyer {
constexpr float LOIN = 40, PRES = 25;    // m entre la caméra et le joueur : au-delà, le jeu charge autour de la caméra (150 et 100 : en vue libre, tout restait grossier à cent mètres)
constexpr float SAUT = 150;              // d'un bond pareil, ce qu'elle montre est à charger de zéro
inline void (*journal)(const std::wstring&);
inline bool g_tient, g_non;              // non : labo, pour comparer
inline Vec g_la{};
inline ULONGLONG g_quand;
inline long g_dits, g_retenus;
inline ULONGLONG g_mis;                  // depuis quand le foyer est à cet endroit : la dernière fois qu'il a sauté
inline bool g_attendre;                  // ce qu'il montre se charge encore
inline ULONGLONG g_dureeSol;             // ce qu'a pris le dernier chargement, en ms
inline struct Retenu { Entite e; ULONGLONG depuis; } g_retenu;

inline float ecart(const Vec& a, const Vec& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }
inline bool solLa(const Vec& p) { return vh::appel<bool>(jeu::HAS_COLLISION_LOADED_AROUND_POSITION, p); }
/// Rend au jeu son habitude : charger autour du joueur.
inline void lacher() {
    if (std::exchange(g_tient, false)) vh::appel(jeu::CLEAR_FOCUS);
    g_attendre = false;
}
/// À chaque passage : d'où l'on regarde, où l'on sera dans deux secondes, et où est le joueur.
inline void suivre(const Vec& regard, const Vec& bientot, const Vec& joueur) {
    const ULONGLONG t = GetTickCount64();
    if (g_non || ecart(regard, joueur) < (g_tient ? PRES : LOIN)) return lacher();
    const float pas = ecart(regard, g_la);
    if ((g_tient ? pas : ecart(regard, joueur)) > SAUT) g_mis = t, g_attendre = true;
    if (!g_tient || pas > 1 || t - g_quand > 500) {
        vh::appel(jeu::SET_FOCUS_POS_AND_VEL, regard, Vec{(bientot.x - regard.x) / 2, (bientot.y - regard.y) / 2, (bientot.z - regard.z) / 2, 0});
        g_tient = true, g_la = regard, g_quand = t, g_dits++;
    }
    // Le jeu dit encore oui un instant pour l'endroit d'avant : pas de réponse trop tôt.
    if (g_attendre && t - g_mis > 300 && (solLa(regard) || t - g_mis > 12000)) g_attendre = false, g_dureeSol = t - g_mis;
}
/// La fermeture : lui, ou son véhicule, ne tombe pas à travers un sol qui n'est pas revenu.
inline void retenir(const Entite& q, const Vec& ou) {
    lacher();
    if (g_retenu.e || !q || solLa(ou) || vh::appel<bool>(jeu::IS_ENTITY_FROZEN, q)) return;
    vh::appel(jeu::FREEZE_ENTITY_POSITION, q, true);
    g_retenu = {q, GetTickCount64()}, g_retenus++;
}
inline void relacher() {
    if (g_retenu.e && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, g_retenu.e)) vh::appel(jeu::FREEZE_ENTITY_POSITION, g_retenu.e, false);
    g_retenu = {};
}
/// Sans clip ouvert, à chaque passage.
inline void tic() {
    if (!g_retenu.e) return;
    const ULONGLONG t = GetTickCount64() - g_retenu.depuis;
    if (t < 300) return;
    if (t > 15000 || solLa(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, g_retenu.e, false))) {
        if (journal) journal(L"sol du joueur revenu en " + std::to_wstring(t) + L" ms");
        relacher();
    }
}
}  // namespace foyer
