// Une piste ajoutée à un clip : le clip se rejoue autour du joueur, resté libre, et seuls lui et son véhicule sont enregistrés.
//
// Le résultat est une prise comme les autres (recorder.h), dont le temps est celui du clip et non celui de la montre : si le jeu
// marque un temps, les deux attendent ensemble, et la piste reste calée à l'image près. La relecture mêle ensuite les deux
// (playback.h, fusionner).
//
// Le déroulé, piloté par un seul bouton (F8, ou R1 + flèche droite sur la DualSense ; F12 et R1 + flèche gauche ouvrent le menu, comme toujours) : le clip s'installe, figé à l'instant de départ ;
// le joueur se prépare aussi longtemps qu'il veut ; un appui lance le décompte ; un autre arrête et garde. Bouton maintenu : on
// recommence, ou on renonce si rien ne tourne.
#pragma once
#include "vicehook.h"
#include "breakage.h"

#include <atomic>
#include <string>

namespace couche {
enum Phase : int { Rien, Installe, Prepare, Compte, Tourne };
inline std::atomic<int> phase{Rien};
inline std::atomic<bool> frappe{false}, maintenu{false};  // un appui bref ; un appui long
inline std::atomic<ULONGLONG> enfonce{0};                 // depuis quand le bouton est tenu
constexpr ULONGLONG LONG = 700;
constexpr int DECOMPTE = 3;

/// N'importe quel fil. Le bouton descend ou remonte.
inline void bouton(bool bas) {
    const ULONGLONG t = GetTickCount64();
    if (bas) return void(enfonce = t);
    if (const ULONGLONG d = enfonce.exchange(0); d && t - d < LONG) frappe = true;
}
/// Fil du script : un appui qui dure compte dès qu'il est assez long, sans attendre qu'on lâche.
inline void ecouter() {
    ULONGLONG d = enfonce;
    if (d && GetTickCount64() - d >= LONG && enfonce.compare_exchange_strong(d, 0)) maintenu = true;
}
inline void oublier() { frappe = maintenu = false, enfonce = 0; }

/// Ce que l'enregistreur doit savoir : à quel clip la piste s'ajoute, et à partir de quand.
struct Sujet {
    std::string sur;      // vide : un enregistrement ordinaire
    double a = 0, reste = 0;  // et combien de temps jusqu'à la fin du clip
    double (*instant)() = nullptr;                                 // où en est le clip
    bool (*garde)(const Entite&, int genre, bool carte) = nullptr;  // cette entité est-elle à la piste (CARTE : un objet du décor qui vient de bouger)
    bris::Masque (*casse)(uint64_t identifiant) = nullptr;          // ce que le clip a déjà cassé dans cet objet de la carte
};
inline Sujet sujet;                       // fil du script
inline std::atomic<bool> jeter{false};    // la piste en cours est ratée : rien n'en reste
}  // namespace couche
