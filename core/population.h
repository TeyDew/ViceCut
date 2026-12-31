// Pourquoi une entité est dans le jeu, d'après le jeu : 1 à 5, un passant ou une voiture de la rue, qu'il retire quand il veut ;
// 7, une entité de mission, tenue par un script, 120 personnages et 98 véhicules au plus par script ; 8, un figurant de
// rediffusion : ni retiré, ni compté. L'éditeur de Rockstar crée tous les siens ainsi ; ViceCut y passe ceux qu'il a créés
// au-delà de ce que le jeu permet à un script.
//
// Quatre bits d'un mot de l'entité. Où il est se lit dans la fonction GET_ENTITY_POPULATION_TYPE elle-même :
//   mov ecx, 412h ; bextr ecx, [rax + <où>], ecx
//
// Le jeu tient aussi, pour les véhicules, combien il y en a de chaque type, et en refuse un de plus dès que les types 7 passent 100.
// Il compte à la naissance et au départ, d'après le type du moment : en changer un sans le lui dire lui faisait retirer du 7 ce
// qu'il avait ajouté au 5. Ce compte passait sous zéro, se lisait comme un nombre énorme, et plus aucun véhicule ne naissait
// jusqu'au redémarrage du jeu, ni les siens ni les nôtres (vu, en ouvrant un clip à peine enregistré : -249).
//   mov eax, [compte des 7] ; add eax, ecx ; cmp eax, 101 ; setb al ; ret
#pragma once
#include "engine.h"
#include "entity_lists.h"
#include "transforms.h"

namespace population {
enum Type : uint32_t { Passant = 5, Mission = 7, Rediffusion = 8 };
inline int g_ou = -1;  // -1 pas cherché, 0 introuvable
inline volatile long* g_comptes;  // véhicules par type, dix de suite

inline bool chercher() {
    if (g_ou >= 0) return g_ou > 0;
    g_ou = 0;
    uint8_t c[64], d[96];
    int32_t s;
    int n = 0;
    if (auto q = vh::patternFind ? static_cast<const uint8_t*>(vh::patternFind("8B 05 ? ? ? ? 01 C8 83 F8 65 0F 92 C0 C3", &n)) : nullptr; q && n == 1) {
        memcpy(&s, q + 2, 4);
        g_comptes = reinterpret_cast<volatile long*>(const_cast<uint8_t*>(q) + 6 + s) - Mission;
    }
    const uint8_t* f = moteur::fonction(0x492847A4521D779D);
    if (!f || !vh::memRead || !vh::memRead(f, c, sizeof c)) return false;
    int appels = 0;
    for (size_t i = 0; i + 5 < sizeof c; i++) {
        if (c[i] != 0xE8 || ++appels != 2) { if (c[i] == 0xE8) i += 4; continue; }  // le premier prend le verrou des scripts
        memcpy(&s, c + i + 1, 4);
        if (!vh::memRead(f + i + 5 + s, d, sizeof d)) return false;
        static const uint8_t motif[]{0xB9, 0x12, 0x04, 0, 0, 0xC4, 0xE2, 0x70, 0xF7, 0x88};
        for (size_t k = 0; k + sizeof motif + 4 < sizeof d; k++)
            if (!memcmp(d + k, motif, sizeof motif)) {
                memcpy(&s, d + k + sizeof motif, 4);
                if (s > 0x40 && s < 0x400) g_ou = s;
                return g_ou > 0;
            }
        return false;
    }
    return false;
}
/// 0 : illisible, ou plus là.
inline uint32_t lire(const Entite& e) {
    __try {
        const uint8_t* s = g_ou > 0 && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        return s ? *reinterpret_cast<const volatile uint32_t*>(s + g_ou) >> 18 & 15 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
inline bool mettre(const Entite& e, uint32_t type) {
    __try {
        uint8_t* s = g_ou > 0 && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        if (!s) return false;
        auto* m = reinterpret_cast<volatile long*>(s + g_ou);
        for (int i = 0; i < 100; i++) {
            const long v = *m;
            if (InterlockedCompareExchange(m, (v & ~(15l << 18)) | long(type << 18), v) != v) continue;
            const uint32_t avant = uint32_t(v) >> 18 & 15;
            if (g_comptes && avant != type && avant < 10 && type < 10 && vh::appel<bool>(jeu::IS_ENTITY_A_VEHICLE, e)) InterlockedDecrement(g_comptes + avant), InterlockedIncrement(g_comptes + type);
            return true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return false;
}
/// Un compte passé sous zéro, d'une version d'avant ou d'un autre mod : refait d'après les véhicules présents. Combien ont été corrigés.
inline int recompter() {
    if (!g_comptes || (g_comptes[Mission] >= 0 && g_comptes[Rediffusion] >= 0)) return 0;
    static std::vector<Entite> t(4096);
    long c[10]{};
    int faits = 0;
    const int n = listes::toutes(1, t.data(), int(t.size()));
    for (int i = 0; i < n; i++) c[lire(t[size_t(i)]) % 10]++;
    for (uint32_t k : {uint32_t(Passant), uint32_t(Mission), uint32_t(Rediffusion)})
        if (const long d = c[k] - g_comptes[k]; d) InterlockedExchangeAdd(g_comptes + k, d), faits++;
    return faits;
}
}  // namespace population
