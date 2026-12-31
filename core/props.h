// Les objets de la carte (panneaux, poubelles, barrières...) que l'on bouscule ou que l'on casse.
//
// Le jeu en a près de 10 000 autour du joueur, mais les scripts n'en connaissent qu'une soixantaine : ViceCut n'enregistrait donc
// pas la plupart de ceux que l'on percute. Et à la relecture, le jeu ayant remis l'objet intact entre-temps, la voiture passait au
// travers.
//
//   objet (0x110 octets, réserve 2 de entity_lists.h) : +0x20 son modèle, +0x31 bit 2 accroché à autre chose, +0x32 bit 5 peut bouger,
//   +0x40 et +0x60 deux de ses axes, +0x70 sa place, +0xA8 son identifiant sur la carte (toujours le même ; nul pour les plantes et
//   les morceaux), +0xB0 bit 4 il a une forme à l'écran, bit 1 il est entamé : il n'en reste que le pied.
// Vu dans le jeu, en lançant une voiture dessus :
//   une poubelle : le même objet bouge, et garde son identifiant ;
//   un panneau : un nouvel objet du même modèle, sans identifiant, s'en détache ; l'original reste là (son pied) ou s'endort (plus de
//   forme) ;
//   une plante, un caillou : le même objet, sans identifiant, se met à pouvoir bouger.
// Aucun drapeau ne dit de façon sûre qu'un objet a été bousculé : on retient donc où est chacun, et l'on regarde lequel bouge. Quand
// le jeu recharge le coin, tout est remis intact à sa place.
#pragma once
#include "entity_lists.h"
#include "transforms.h"

#include <atomic>
#include <cstring>
#include <vector>

namespace decor {
struct Vu {
    uint8_t* e;
    uint64_t modele, identifiant;  // le modèle : l'adresse de sa fiche, bonne tant que le jeu tourne
    float p[3], axes[6];
    bool peut, endormi;            // il peut bouger ; il n'a pas de forme à l'écran
    bool entame;                   // un original cassé : son morceau est parti, le pied reste
};
/// Un objet que le jeu est en train de défaire garde un moment sa place et son numéro, mais plus son type (le premier mot, le même pour tous les autres), ni son
/// squelette (+0x28), ni sa forme (+0x38). Donné à une fonction du jeu, il la fait tomber en faute ; à la troisième d'affilée ViceHook ne l'appelle plus de la
/// partie, et plus rien ne pouvait être caché : pickup en double, copies de trop (4 objets sur 4 en sautant dans un clip).
inline std::atomic<uint64_t> g_type{0};  // celui des objets entiers ; nul : pas encore appris
inline uint64_t mot(const uint8_t* e, int ou) { uint64_t v; memcpy(&v, e + ou, 8); return v; }
inline bool defait(const uint8_t* e) { return g_type && mot(e, 0) != g_type && !mot(e, 0x28) && !mot(e, 0x38); }
/// La même question sur une adresse gardée d'un tour à l'autre ; vrai si elle ne se lit plus.
inline bool defaitGarde(const uint8_t* e) {
    __try {
        return defait(e);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}
/// À appeler sous garde. Faux : rien d'intéressant à cette place (vide, accroché à autre chose, ou invisible et sans identifiant).
inline bool regarder(uint8_t* e, Vu& v, bool accroches = false) {
    if (e[0x30] != 4 || (!accroches && (e[0x31] & 4)) || defait(e)) return false;
    memcpy(&v.identifiant, e + 0xA8, 8);
    v.endormi = !(e[0xB0] & 0x10), v.peut = e[0x32] & 0x20, v.entame = v.identifiant && e[0xB0] & 2;
    if (v.endormi && !v.identifiant && !(e[0x31] & 4)) return false;  // caché dans un coffre, il n'a ni forme ni identifiant
    float m[4];
    int16_t carre[2];
    memcpy(m, e + 0x70, 16), memcpy(carre, m + 3, 4);
    v.p[0] = m[0] + 32.f * carre[0], v.p[1] = m[1] + 32.f * carre[1], v.p[2] = m[2];
    memcpy(v.axes, e + 0x40, 12), memcpy(v.axes + 3, e + 0x60, 12);
    memcpy(&v.modele, e + 0x20, 8);
    v.e = e;
    return true;
}
/// Parcourt les places I à FIN ; `f(vu)` pour chaque objet de la carte ou bousculé. Une place illisible est laissée de côté.
template <class F>
void tranche(const listes::Entete& h, uint32_t& i, uint32_t fin, F& f, bool accroches = false) {
    __try {
        while (i < fin) {
            const uint32_t k = i++;
            Vu v;
            if ((h.drapeaux[k] & h.masque) == h.masque && regarder(h.entites + size_t(k) * h.pas, v, accroches)) f(v);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
/// Le type de la plupart des objets de la réserve : celui des objets entiers.
inline void apprendreType(const listes::Entete& h) {
    __try {
        uint64_t mieux = 0;
        int voix = 0;
        for (uint32_t k = 0; k < h.places; k++) {
            if ((h.drapeaux[k] & h.masque) != h.masque) continue;
            const uint8_t* e = h.entites + size_t(k) * h.pas;
            if (e[0x30] != 4) continue;
            const uint64_t t = mot(e, 0);
            if (!voix) mieux = t;
            voix += t == mieux ? 1 : -1;
        }
        if (voix > 20) g_type = mieux;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
/// Tout le parcours (environ une milliseconde), ou seulement un morceau : PART sur PARTS. Fil du script.
template <class F>
void parcourir(F f, uint32_t part = 0, uint32_t parts = 1, bool accroches = false) {
    listes::Entete h{};
    if (!listes::enteteGarde(2, h) || h.pas != 0x110) return;  // une autre version du jeu : pas touche
    if (!g_type) apprendreType(h);
    const uint32_t un = std::min(h.places, h.occupees + 512) / parts, a = un * part, b = part + 1 == parts ? h.places : a + un;  // les places occupées sont au début
    uint32_t i = a;
    for (int fautes = 0; i < b && fautes < 16; fautes++) tranche(h, i, b, f, accroches);
}
inline std::atomic<int> g_partis{0};  // objets partis entre le moment où on les a vus et celui où on les a nommés
/// Le numéro par lequel les scripts désignent un objet ; il en reçoit un s'il n'en avait pas. Nul s'il n'en veut pas.
inline Entite numero(uint8_t* e) {
    __try {
        for (int mode : {0, 2}) {
            if (defait(e)) break;
            alignas(16) uint64_t q[2]{};
            listes::g_poignee(reinterpret_cast<uint64_t>(e), q, mode);
            bool bon = true;
            for (uint64_t x : q) bon &= x && uint32_t(x) != 0xFFFFFFFFu && (x >> 32) != 0xFFFFFFFFu;
            if (!bon) continue;
            // Le jeu a pu retirer l'objet depuis qu'on l'a vu : le numéro ne mène alors à rien, et la fonction du jeu à qui on le donne tombe en faute. À la
            // troisième d'affilée ViceHook ne l'appelle plus de la partie : plus rien ne pouvait être caché.
            const Entite x{q[0], q[1]};
            if (place::g_resoudre && place::g_resoudre(&x) != e) break;
            return x;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_partis++;
    return {};
}
/// L'objet que désigne un numéro, même accroché à autre chose ; faux si ce n'est pas un objet.
inline bool fiche(const Entite& e, Vu& v) {
    __try {
        uint8_t* x = place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        if (!x || x[0x30] != 4 || defait(x)) return false;
        if (!regarder(x, v)) {
            v = {};
            float m[4];
            int16_t c[2];
            memcpy(m, x + 0x70, 16), memcpy(c, m + 3, 4), memcpy(&v.modele, x + 0x20, 8);
            v.e = x, v.p[0] = m[0] + 32.f * c[0], v.p[1] = m[1] + 32.f * c[1], v.p[2] = m[2];
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Relit un objet dont on a gardé l'adresse ; faux s'il n'y en a plus à cet endroit de la réserve.
inline bool voir(uint8_t* e, Vu& v) {
    __try {
        return regarder(e, v);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Les angles (ordre 2) d'un objet dont on n'a que l'adresse.
inline bool angles(const uint8_t* e, float* r) {
    __try {
        float m[12];
        memcpy(m, e + 0x40, 48);
        r[0] = std::asin(m[6] < -1 ? -1.f : m[6] > 1 ? 1.f : m[6]), r[1] = std::atan2(-m[2], m[10]), r[2] = std::atan2(-m[4], m[5]);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline float carre(const float* a, const float* b) {
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return x * x + y * y + z * z;
}
/// A-t-il bougé (plus de 3 cm, ou plus de 2 degrés) ?
inline bool bouge(const float* p, const float* axes, const Vu& v) {
    if (carre(p, v.p) > 0.03f * 0.03f) return true;
    for (int i = 0; i < 6; i++) if (std::fabs(axes[i] - v.axes[i]) > 0.035f) return true;
    return false;
}
/// D'où vient un objet bousculé : l'original du même modèle le plus proche. Un original endormi est préféré.
struct Origine { uint8_t* e = nullptr; uint64_t identifiant = 0; float p[3]{}, r[3]{}; float loin = 0; bool endormi = false; };
struct Recherche { uint64_t modele; float p[3]; float rayon; Origine o; };
inline void origines(Recherche* q, size_t n) {
    parcourir([&](const Vu& v) {
        if (!v.identifiant) return;
        for (size_t i = 0; i < n; i++) {
            if (q[i].modele != v.modele) continue;
            const float d = carre(v.p, q[i].p), malus = v.endormi || v.entame ? d : d + 9;  // intact : seulement s'il n'y a pas mieux
            if (d > q[i].rayon * q[i].rayon || (q[i].o.e && malus >= q[i].o.loin)) continue;
            q[i].o.e = v.e, q[i].o.identifiant = v.identifiant, q[i].o.loin = malus, q[i].o.endormi = v.endormi || v.entame;
            memcpy(q[i].o.p, v.p, 12);
        }
    });
    for (size_t i = 0; i < n; i++)
        if (q[i].o.e && !angles(q[i].o.e, q[i].o.r)) q[i].o.e = nullptr;
}

/// Ce que l'enregistreur écrit : où était l'objet ID avant d'être bousculé, et l'identifiant de l'original (nul s'il n'en a pas).
/// ID nul : l'original a disparu sans laisser de morceau, il y a DEPUIS secondes. Sinon, DEPUIS non nul : le choc était à cet instant-là, exactement.
#pragma pack(push, 1)
struct BlocOrigine { uint32_t id; uint64_t identifiant; float p[3], r[3], depuis; };
#pragma pack(pop)
}  // namespace decor
