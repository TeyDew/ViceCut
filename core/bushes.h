// Les buissons et les haies de la carte, que l'on traverse ou qu'une explosion dépouille.
//
// Le jeu les garde sans identifiant. Au premier choc, la plante se met à « pouvoir bouger » et perd ses branches une à une ; sa santé
// (GET_OBJECT_FRAGMENT_DAMAGE_HEALTH) dit ce qu'il en reste, de 1 à 0. Elle ne se remet pas toute seule : à la relecture, la haie de la station-service
// était déjà trouée au début du clip. Et ViceCut, qui ne la connaissait pas, la cachait tout à fait.
// FIX_OBJECT_FRAGMENT la rend entière, _DAMAGE_OBJECT_FRAGMENT_BY_INDEX en retire une branche, même à une plante que rien n'a touchée ; vu dans
// le jeu. La prise note donc ce qu'il reste de chacune, et la relecture la remet à cet état-là, à l'instant du clip.
//
// Quelqu'un qui les traverse écarte leurs branches : ce sont des os, que le jeu ne crée qu'au premier contact (22 pour un buisson fleuri, un tiers de mètre
// d'écart au passage de Lucia). La prise garde ces os tant qu'ils bougent (bloc 43), et la relecture les remet. Une plante que rien n'a touchée
// n'a pas de squelette : lui casser une brindille puis la réparer aussitôt lui en donne un ; ni ACTIVATE_PHYSICS ni SET_ENTITY_DYNAMIC n'y font rien.
#pragma once
#include "props.h"
#include "plants.h"
#include "vicehook.h"

#include <unordered_map>

namespace buissons {
#pragma pack(push, 1)
struct Bloc { float p[3]; float reste; };
struct Rameau { float p[3]; uint16_t n; };  // puis un bit par os présent, et ces os (squelette::OsCourt)
#pragma pack(pop)
constexpr uint64_t SANTE = 0x6472FA69490402F8, REPARER = 0xB83742EA063E97EC, CASSER = 0x406466F555530CC3;
inline int g_repares = 0, g_casses = 0;
/// Donner un squelette à une plante intacte.
inline void reveiller(const Entite& e) { vh::appel(CASSER, e, 3), vh::appel(REPARER, e); }
/// Une plante encore debout, sans identifiant : ses brindilles, elles, volent dans tous les sens.
inline bool debout(const decor::Vu& v) { return !v.identifiant && !v.endormi && v.axes[5] > 0.8f; }
/// La fiche d'un modèle dit-elle une plante ? À n'appeler que hors du parcours des objets : il faut un numéro d'entité. Fil du script.
struct Fiches {
    std::unordered_map<uint64_t, bool> la;
    int dit(const decor::Vu& v) const { const auto it = la.find(v.modele); return it == la.end() ? -1 : int(it->second); }
    bool demander(const decor::Vu& v, Entite* rendu = nullptr) {
        const auto it = la.find(v.modele);
        if (it != la.end() && (!it->second || !rendu)) return it->second;
        const Entite e = decor::numero(v.e);
        if (rendu) *rendu = e;
        if (it != la.end()) return true;
        return e && (la[v.modele] = vegetaux::en(vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e)));
    }
};
inline float sante(const Entite& e) { return vh::appel<float>(SANTE, e, false, false); }
/// La santé d'une plante que rien n'a touchée se lit 0 : c'est `peut` qui dit si elle l'a été.
/// La plante E, dont il reste ICI, est mise à VOULU. Ses branches partent toujours dans le même ordre : le même instant donne la même haie.
inline float mettre(const Entite& e, float ici, float voulu) {
    if (voulu > ici + 0.01f) vh::appel(REPARER, e), g_repares++, ici = 1;
    if (voulu >= ici - 0.01f) return ici;
    g_casses++;
    for (int i = 0; i < 64 && ici > voulu + 0.01f; i++) {
        vh::appel(CASSER, e, (i * 37 + 5) % 64);
        ici = sante(e);
    }
    return ici;
}
}  // namespace buissons
