// Les squelettes du jeu : lire la pose finale d'un personnage ou d'un véhicule (portes, roues), os par os, et la poser.
//
// Une entité donne son squelette par « ped.skeleton » (ViceHook le trouve à son motif). Le jeu bâtit la pose une fois
// par image dans la fonction ci-dessous (MOTIF) ; son code donne la disposition, relue et vérifiée au départ :
//   +0x00 poses, +0x14 nombre de parties, +0x18 parties[], +0x1D0 os de la première partie, +0x198 parents des autres,
//   +0x1D8 places N. Une partie : +0x28 os (0x50 chacun), +0x40 parents (i16), +0x6C nombre d'os (u16).
//   poses : N poses locales de 48 octets (quaternion, place, échelle), la racine, N poses dans le repère de l'entité,
//   puis à N*96+0x30 la place (i16) de chaque os, -1 pour un os absent à ce niveau de détail.
#pragma once
#include "export_clock.h"
#include "engine.h"
#include "transforms.h"
#include "hooks.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <string>
#include <thread>
#include <vector>

namespace squelette {
struct Pose48 { float q[4], p[4], e[4]; };
/// Un os gardé : rotation et place par rapport à son parent.
struct Os { float q[4]; float p[3]; bool la; bool parti; bool libre; };  // PARTI : arraché avec sa tôle ; LIBRE : posé dans le repère de l'entité, pas sur son parent

using RefFn = void*(__fastcall*)(const Entite*);
using SquelFn = void*(__fastcall*)(void*);
using PasseFn = void(__fastcall*)(void*, void*, void*);
inline RefFn g_ref;
inline SquelFn g_squel;
inline uint8_t* g_passe;
inline int g_etat = -1;  // -1 pas encore cherché, 0 introuvable, 1 prêt
inline const char* g_pourquoi = "pas encore cherché";
constexpr int MAX_OS = 2048;
constexpr float RIEN = 0.0005f;  // l'échelle d'une pièce arrachée

/// Vrai quand le code du jeu est bien celui que l'on connaît. Fil du script ou du labo.
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    auto non = [](const char* p) { g_pourquoi = p; return false; };
    if (!vh::gameFn || !vh::patternFind) return non("ViceHook trop ancien");
    g_ref = reinterpret_cast<RefFn>(vh::gameFn("entity.ref"));
    g_squel = reinterpret_cast<SquelFn>(vh::gameFn("ped.skeleton"));
    if (!g_ref || !g_squel) return non("fonctions du squelette introuvables");
    int n = 0;
    auto p = static_cast<uint8_t*>(relais::chercher(
        "41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC 28 01 00 00 C5 78 29 9C 24 10 01 00 00 C5 78 29 94 24 00 01 00 00 "
        "C5 78 29 8C 24 F0 00 00 00 C5 78 29 84 24 E0 00 00 00 C5 F8 29 BC 24 D0 00 00 00 C5 F8 29 B4 24 C0 00 00 00 "
        "8B 41 14 4C 89 44 24 68 48 89 94 24 80 00 00 00 48 89 44 24 60 48 85 C0 0F 84 ? ? ? ? 8B 81 D8 01 00 00", &n));
    if (!p || n != 1) return non("la fonction qui bâtit la pose est introuvable");
    // La lecture du parent, appelée à +0x25C : elle donne +0x18, +0x40, +0x1D0 et +0x198.
    static const uint8_t parent[] = {0x4C, 0x8B, 0x41, 0x18, 0x8B, 0x81, 0xD0, 0x01, 0, 0, 0x48, 0x81, 0xC1, 0x98, 0x01, 0, 0, 0x45, 0x31, 0xC9, 0x49, 0x83, 0xC0, 0x40};
    uint8_t c[5], q[sizeof parent];
    int32_t d;
    if (!vh::memRead(p + 0x25C, c, 5) || c[0] != 0xE8) return non("lecture du parent absente");
    memcpy(&d, c + 1, 4);
    if (!vh::memRead(p + 0x261 + d, q, sizeof q) || memcmp(q, parent, sizeof q)) return non("lecture du parent différente");
    g_passe = p, g_etat = 1, g_pourquoi = "prêt";
    return true;
}

struct Vue {
    uint8_t* s = nullptr;
    uint8_t* poses = nullptr;
    int places = 0, os = 0, parties = 0, premiers = 0;
    const int16_t *place = nullptr, *parentsA = nullptr, *parentsB = nullptr;
    Pose48* objet = nullptr;
    Pose48* locale = nullptr;
    int parent(int i) const { return i < premiers ? parentsA[i] : parentsB[i - premiers]; }
};
/// À appeler sous garde (__try) : suit les pointeurs du jeu.
inline bool ouvrir(uint8_t* s, Vue& v) {
    if (!s) return false;
    v.s = s;
    v.poses = *reinterpret_cast<uint8_t**>(s);
    v.parties = *reinterpret_cast<int*>(s + 0x14), v.places = *reinterpret_cast<int*>(s + 0x1D8), v.premiers = *reinterpret_cast<int*>(s + 0x1D0);
    if (!v.poses || v.parties < 1 || v.parties > 47 || v.places < 1 || v.places > 8192) return false;
    v.os = 0;
    for (int i = 0; i < v.parties; i++) {
        auto p = *reinterpret_cast<uint8_t**>(s + 0x18 + 8 * size_t(i));
        if (!p) return false;
        if (!i) v.parentsA = *reinterpret_cast<int16_t**>(p + 0x40);
        v.os += *reinterpret_cast<uint16_t*>(p + 0x6C);
    }
    v.parentsB = *reinterpret_cast<int16_t**>(s + 0x198);
    if (v.os < 1 || v.os > MAX_OS || !v.parentsA || (v.os > v.premiers && !v.parentsB)) return false;
    v.locale = reinterpret_cast<Pose48*>(v.poses);
    v.objet = reinterpret_cast<Pose48*>(v.poses + size_t(v.places) * 48 + 48);
    v.place = reinterpret_cast<int16_t*>(v.poses + size_t(v.places) * 96 + 0x30);
    return true;
}
inline uint8_t* de(const Entite& e) {
    void* p = g_ref(&e);  // rend nul pour tout ce qui n'est pas un personnage
    if (!p && place::g_resoudre)
        if (uint8_t* v = place::g_resoudre(&e); v && v[0x30] == 2) p = v;
    return p ? static_cast<uint8_t*>(g_squel(p)) : nullptr;
}

/// Un morceau arraché à un véhicule : un objet à part, qui a tout le squelette de la voiture, réduit à rien sauf ses propres os.
inline uint8_t* duMorceau(const Entite& e) {
    uint8_t* p = place::g_resoudre ? place::g_resoudre(&e) : nullptr;
    return p && p[0x30] == 4 ? static_cast<uint8_t*>(g_squel(p)) : nullptr;
}
/// Tout ce qui a un squelette : un personnage, un véhicule, un objet.
inline uint8_t* tout(const Entite& e) {
    uint8_t* s = de(e);
    return s ? s : duMorceau(e);
}
inline int decrireMorceauSansGarde(const Entite& e, char* t, int max) {
    Vue v;
    uint8_t* s = duMorceau(e);
    if (!s) return snprintf(t, size_t(max), "pas de squelette");
    if (!ouvrir(s, v)) return snprintf(t, size_t(max), "squelette fermé");
    int n = snprintf(t, size_t(max), "%d os, %d au corps, %d places", v.os, v.premiers, v.places);
    for (int i = 0; i < v.os && n < max - 120; i++) {
        const int k = v.place[i];
        if (k < 0 || k >= v.places) continue;
        const Pose48 &O = v.objet[k], &L = v.locale[k];
        if (std::fabs(O.e[0]) < 0.01f) continue;
        n += snprintf(t + n, size_t(max - n), " | %d<%d (%.2f %.2f %.2f) e %.2f l %.2f", i, v.parent(i), double(O.p[0]), double(O.p[1]), double(O.p[2]), double(O.e[0]), double(L.e[0]));
    }
    return n;
}
/// Labo : les os qu'il montre.
inline const char* decrireMorceau(const Entite& e) {
    static char t[8000];
    __try {
        if (!pret() || !decrireMorceauSansGarde(e, t, int(sizeof t))) return "illisible";
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "illisible";
    }
    return t;
}

/// Une partie du squelette : le corps d'abord, puis une par vêtement ou pièce qui a ses propres os.
struct Partie {
    uint64_t adresse = 0;   // la même pièce a la même, tant que le jeu tourne
    uint32_t marque = 0;    // forme et point d'attache : reste d'une partie du jeu à l'autre
    uint16_t os = 0;
    bool operator==(const Partie& o) const { return adresse == o.adresse && marque == o.marque && os == o.os; }
};
constexpr int MAX_PARTIES = 48;
/// Les adresses seules (rapide), pour savoir si quelque chose a changé. Rend le nombre de parties.
inline int adresses(const Entite& e, uint64_t* a) {
    __try {
        Vue v;
        if (!pret() || !ouvrir(tout(e), v)) return 0;
        memcpy(a, v.s + 0x18, size_t(v.parties) * 8);
        return v.parties;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
inline int parties(const Entite& e, Partie* o) {
    __try {
        Vue v;
        if (!pret() || !ouvrir(tout(e), v)) return 0;
        for (int i = 0, b = 0; i < v.parties; i++) {
            auto p = *reinterpret_cast<uint8_t**>(v.s + 0x18 + 8 * size_t(i));
            o[i].adresse = reinterpret_cast<uint64_t>(p), o[i].os = *reinterpret_cast<uint16_t*>(p + 0x6C);
            uint32_t h = 2166136261u ^ o[i].os;
            auto parents = *reinterpret_cast<int16_t**>(p + 0x40);
            for (int k = 0; parents && k < o[i].os; k++) h = (h ^ uint16_t(parents[k])) * 16777619u;
            if (i && b < v.os) h = (h ^ uint16_t(v.parent(b))) * 16777619u;  // l'os du corps où elle s'attache
            o[i].marque = h, b += o[i].os;
        }
        return v.parties;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
/// Le premier os de la pièce qui porte ce nom, ou -1. La fonction du jeu donne son rang dans la pièce : toujours 0.
inline int piece(const Entite& e, uint32_t nom) {
    __try {
        Vue v;
        if (!pret() || !ouvrir(tout(e), v)) return -1;
        for (int i = 0, b = 0; i < v.parties; i++) {
            auto p = *reinterpret_cast<uint8_t**>(v.s + 0x18 + 8 * size_t(i));
            if (auto os = *reinterpret_cast<uint8_t**>(p + 0x28); os && *reinterpret_cast<uint32_t*>(os + 0x1C) == nom) return b;
            b += *reinterpret_cast<uint16_t*>(p + 0x6C);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return -1;
}
/// Le bout du canon d'une arme telle qu'elle est faite, dans son repère : celui de sa pièce AAP_Muzzle ou AAP_Suppressor, sinon celui du canon lui-même.
inline bool boutDuCanon(const Entite& e, float (&bout)[3]) {
    constexpr uint32_t BOUCHE = 0xC1E8985B, CANON = 0x7A7963D8;
    __try {
        Vue v;
        if (!pret() || !ouvrir(tout(e), v)) return false;
        bool la = false, bouche = false;
        for (int i = 0, b = 0; i < v.parties; i++) {
            auto p = *reinterpret_cast<uint8_t**>(v.s + 0x18 + 8 * size_t(i));
            auto os = *reinterpret_cast<uint8_t**>(p + 0x28);
            const int n = *reinterpret_cast<uint16_t*>(p + 0x6C);
            for (int k = 0; os && k < n; k++) {
                const uint32_t nom = *reinterpret_cast<uint32_t*>(os + 0x50 * size_t(k) + 0x1C);
                const int j = v.place[b + k];
                if ((nom != BOUCHE && (nom != CANON || bouche)) || j < 0 || j >= v.places) continue;
                const Pose48& o = v.objet[j];
                if (!(o.p[0] > 0 && o.p[0] < 2 && std::fabs(o.p[1]) < 0.5f && std::fabs(o.p[2]) < 0.5f)) continue;  // le jeu ne l'a pas encore posée
                if (la && (nom == CANON || bouche) && o.p[0] <= bout[0]) continue;  // un cache-flamme, puis un silencieux : le plus loin
                memcpy(bout, o.p, sizeof bout), la = true, bouche |= nom == BOUCHE;
            }
            b += n;
        }
        return la;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Labo : combien de places a son tableau de poses ; bien moins que d'os quand le jeu l'a allégé.
inline int places(const Entite& e) {
    __try {
        const uint8_t* s = pret() ? de(e) : nullptr;
        return s ? *reinterpret_cast<const int*>(s + 0x1D8) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
/// Un véhicule dont le squelette n'a plus que ses pièces, sans le corps qui les porte. Le jeu plante s'il doit lui poser des roues :
/// il ne faut ni le montrer, ni le reprendre, ni le supprimer. Voir lecture::fragiles.
inline bool sansCorps(const Entite& e) {
    __try {
        const uint8_t* s = pret() ? de(e) : nullptr;
        if (!s) return false;
        const int parties = *reinterpret_cast<const int*>(s + 0x14);
        return parties > 1 && parties < 48 && !*reinterpret_cast<const int*>(s + 0x1D8);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Quel os de la prise va sur chaque os d'ici (-1 : aucun). Les pièces se retrouvent par leur adresse, sinon par leur forme.
inline void correspondre(const std::vector<Partie>& prise, const Partie* ici, int n, std::vector<int16_t>& o) {
    std::vector<int> debut(prise.size() + 1, 0), qui(size_t(n), -1);
    std::vector<char> pris(prise.size(), 0);
    for (size_t i = 0; i < prise.size(); i++) debut[i + 1] = debut[i] + prise[i].os;
    for (int tour = 0; tour < 2; tour++)
        for (int i = 0; i < n; i++)
            for (size_t k = 0; k < prise.size() && qui[size_t(i)] < 0; k++) {
                if (pris[k] || (i == 0) != (k == 0) || prise[k].os != ici[i].os || prise[k].marque != ici[i].marque) continue;
                if (tour == 0 && prise[k].adresse != ici[i].adresse) continue;
                qui[size_t(i)] = int(k), pris[k] = 1;
            }
    o.clear();
    for (int i = 0; i < n; i++)
        for (int k = 0; k < ici[i].os; k++) o.push_back(qui[size_t(i)] < 0 ? int16_t(-1) : int16_t(debut[size_t(qui[size_t(i)])] + k));
}

inline void tourner(const float* q, const float* v, float* r) {  // r = v tourné par q
    float x = q[1] * v[2] - q[2] * v[1], y = q[2] * v[0] - q[0] * v[2], z = q[0] * v[1] - q[1] * v[0];
    x += x, y += y, z += z;
    float a = q[1] * z - q[2] * y, b = q[2] * x - q[0] * z, c = q[0] * y - q[1] * x;
    r[0] = v[0] + q[3] * x + a, r[1] = v[1] + q[3] * y + b, r[2] = v[2] + q[3] * z + c;
}
/// La rotation d'une matrice (lignes, puis colonnes), en quaternion.
inline void quaternion(const float (&m)[3][3], float* q) {
    if (const float t = m[0][0] + m[1][1] + m[2][2]; t > 0) {
        const float s = std::sqrt(t + 1) * 2;
        q[3] = s / 4, q[0] = (m[2][1] - m[1][2]) / s, q[1] = (m[0][2] - m[2][0]) / s, q[2] = (m[1][0] - m[0][1]) / s;
        return;
    }
    const int i = m[0][0] > m[1][1] && m[0][0] > m[2][2] ? 0 : m[1][1] > m[2][2] ? 1 : 2, j = (i + 1) % 3, k = (i + 2) % 3;
    const float s = std::sqrt(std::max(1e-9f, 1 + m[i][i] - m[j][j] - m[k][k])) * 2;
    q[i] = s / 4, q[3] = (m[k][j] - m[j][k]) / s, q[j] = (m[j][i] + m[i][j]) / s, q[k] = (m[k][i] + m[i][k]) / s;
}
inline void multiplier(const float* a, const float* b, float* o) {
    float r[4]{a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
               a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(o, r, 16);
}

/// La pose finale de l'entité, chaque os par rapport à son parent (ainsi un visage immobile ne change pas quand la
/// tête tourne), ou dans le repère de l'entité si ENTIERE. Rend le nombre d'os, 0 si elle ne se lit pas ; PREMIERS :
/// ceux du corps, sans les pièces ajoutées.
inline int lireSansGarde(uint8_t* s, Os* o, int max, int* premiers, bool entiere) {
    Vue v;
    if (!ouvrir(s, v) || v.os > max) return 0;
    *premiers = v.premiers;
    const Pose48 racine = *reinterpret_cast<Pose48*>(v.poses + size_t(v.places) * 48);
    for (int i = 0; i < v.os; i++) {
        const int k = v.place[i], pa = v.parent(i);
        o[i].la = k >= 0 && k < v.places && pa < i;
        const int kp = pa >= 0 && o[i].la ? v.place[pa] : -1;
        if (pa >= 0 && (kp < 0 || kp >= v.places)) o[i].la = false;
        if (!o[i].la) continue;
        const Pose48& O = v.objet[k];
        const float n = O.q[0] * O.q[0] + O.q[1] * O.q[1] + O.q[2] * O.q[2] + O.q[3] * O.q[3];
        if (!(n > 0.8f && n < 1.2f) || !(std::fabs(O.p[0]) < 60 && std::fabs(O.p[1]) < 60 && std::fabs(O.p[2]) < 60)) { o[i].la = false; continue; }
        if (entiere) { memcpy(o[i].q, O.q, 16), memcpy(o[i].p, O.p, 12); continue; }
        const Pose48& P = kp >= 0 ? v.objet[kp] : racine;
        const float inv[4]{-P.q[0], -P.q[1], -P.q[2], P.q[3]}, d[3]{O.p[0] - P.p[0], O.p[1] - P.p[1], O.p[2] - P.p[2]};
        multiplier(inv, O.q, o[i].q);
        tourner(inv, d, o[i].p);
        for (int j = 0; j < 3; j++) if (std::fabs(P.e[j]) > 1e-4f) o[i].p[j] /= P.e[j];
        const float m = o[i].q[0] * o[i].q[0] + o[i].q[1] * o[i].q[1] + o[i].q[2] * o[i].q[2] + o[i].q[3] * o[i].q[3];
        if (!(m > 0.5f && m < 2.f)) o[i].la = false;
    }
    return v.os;
}
inline int lire(const Entite& e, Os* o, int max, int* premiers, bool entiere = false) {
    __try {
        return pret() ? lireSansGarde(tout(e), o, max, premiers, entiere) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

// ---- les objets de la carte
// Un panneau que l'on percute ou qu'une explosion souffle reste d'abord le même objet, à la même place : ce sont ses os qui plient, tombent ou s'envolent.
// Le jeu n'en fait un morceau à part qu'une seconde ou deux plus tard, ou jamais.
constexpr int OS_CARTE = 64;  // un panneau en a 7 ; au-delà, c'est autre chose
inline int lireDeLaCarte(uint8_t* objet, Os* o, int max, int* premiers, bool entiere) {
    __try {
        return pret() ? lireSansGarde(static_cast<uint8_t*>(g_squel(objet)), o, max, premiers, entiere) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
/// De combien deux os sont écartés, en mètres ; un tour compte pour ce qu'il ferait au bout d'un poteau d'un mètre.
inline float ecart(const Os& a, const Os& b) {
    if (a.la != b.la) return a.la ? 9.f : 0;
    if (!a.la) return 0;
    const float x = a.p[0] - b.p[0], y = a.p[1] - b.p[1], z = a.p[2] - b.p[2];
    const float c = std::fabs(a.q[0] * b.q[0] + a.q[1] * b.q[1] + a.q[2] * b.q[2] + a.q[3] * b.q[3]);
    return std::max(std::sqrt(x * x + y * y + z * z), 2 * std::sqrt(std::max(0.f, 1 - c * c)));
}
inline float ecart(const Os* a, const Os* b, int n) {
    float m = 0;
    for (int i = 0; i < n; i++) m = std::max(m, ecart(a[i], b[i]));
    return m;
}
/// Les os de O, un objet cassé, que montre N, le morceau que le jeu vient d'en détacher : ceux qui ont bougé, et ce qu'ils portent, là où ils sont dans N.
/// LOIN : à combien de mètres N en est.
struct OsDonne { uint16_t os; Os la; };
inline int donnes(uint8_t* o, uint8_t* n, OsDonne* l, float* loin) {
    __try {
        Vue v, w;
        if (!pret() || !ouvrir(static_cast<uint8_t*>(g_squel(o)), v) || !ouvrir(static_cast<uint8_t*>(g_squel(n)), w) || v.os != w.os || v.os < 2 || v.os > OS_CARTE) return 0;
        const auto monde = [](const uint8_t* e, const float* p, float* r) {
            const float* m = reinterpret_cast<const float*>(e + 0x40);
            int16_t c[2];
            memcpy(c, e + 0x7C, 4);
            for (int k = 0; k < 3; k++) r[k] = m[k] * p[0] + m[4 + k] * p[1] + m[8 + k] * p[2] + m[12 + k] + (k < 2 ? 32.f * float(c[k]) : 0);
        };
        bool a[OS_CARTE]{};
        int k = 0;
        *loin = 1e9f;
        for (int i = 0; i < v.os; i++) {
            const int x = v.place[i], y = w.place[i], pa = v.parent(i);
            if (x < 0 || x >= v.places || y < 0 || y >= w.places || pa >= i) continue;
            Os A{}, B{};
            memcpy(A.q, v.objet[x].q, 16), memcpy(A.p, v.objet[x].p, 12), memcpy(B.q, w.objet[y].q, 16), memcpy(B.p, w.objet[y].p, 12), A.la = B.la = true;
            if (pa >= 0 && a[pa]) a[i] = true;
            else if (ecart(A, B) > 0.02f) {
                float p[3], q[3];
                monde(o, A.p, p), monde(n, B.p, q);
                const float d = std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]));
                *loin = std::min(*loin, d), a[i] = d < 4;
            }
            if (a[i]) l[k++] = {uint16_t(i), B};
        }
        return k;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

/// Labo : tous les os d'un personnage, un par ligne : numéro, parent, présent, place et rotation dans son repère.
inline int listerSansGarde(const Entite& e, char* t, int max) {
    Vue v;
    if (!ouvrir(de(e), v)) return 0;
    int n = snprintf(t, size_t(max), "%d os, %d au corps", v.os, v.premiers);
    for (int i = 0; i < v.os && n < max - 160; i++) {
        const int k = v.place[i];
        const bool la = k >= 0 && k < v.places;
        const Pose48 z{}, &O = la ? v.objet[k] : z;
        n += snprintf(t + n, size_t(max - n), "\n%d %d %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f", i, v.parent(i), int(la), double(O.p[0]), double(O.p[1]), double(O.p[2]), double(O.q[0]), double(O.q[1]), double(O.q[2]), double(O.q[3]));
    }
    return n;
}
inline const char* lister(const Entite& e) {
    static char t[120000];
    __try {
        return pret() && listerSansGarde(e, t, int(sizeof t)) ? t : "illisible";
    } __except (EXCEPTION_EXECUTE_HANDLER) { return "illisible"; }
}

/// Labo : les os absents, réduits, ou partis avec la tôle : numéro, parent, place dans le véhicule, échelles.
inline int decrireSansGarde(const Entite& e, const uint8_t* partis, int np, char* t, int max) {
    Vue v;
    if (!ouvrir(de(e), v)) return 0;
    int n = snprintf(t, size_t(max), "%d os, %d au corps, %d de tôle", v.os, v.premiers, np);
    for (int i = 0; i < v.os && n < max - 120; i++) {
        const int k = v.place[i];
        const bool la = k >= 0 && k < v.places, parti = i < np && partis[i];
        const Pose48 *O = la ? v.objet + k : nullptr, *L = la ? v.locale + k : nullptr;
        if (la && !parti && std::fabs(O->e[0] - 1) < 0.01f && std::fabs(L->e[0] - 1) < 0.01f) continue;
        n += snprintf(t + n, size_t(max - n), "\n%d<%d %s%s", i, v.parent(i), parti ? "PARTI " : "", la ? "" : "absent");
        if (la) n += snprintf(t + n, size_t(max - n), "(%.2f %.2f %.2f) e %.2f l %.2f", double(O->p[0]), double(O->p[1]), double(O->p[2]), double(O->e[0]), double(L->e[0]));
    }
    return n;
}
inline const char* decrire(const Entite& e, const uint8_t* partis, int np) {
    static char t[60000];
    __try {
        if (!pret() || !decrireSansGarde(e, partis, np, t, int(sizeof t))) return "illisible";
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "illisible";
    }
    return t;
}

/// Labo : chaque pièce de quelqu'un, l'os qui la porte, et où sont son premier os et celui-là.
inline const char* decrirePieces(const Entite& e) {
    static char t[8000];
    int n = 0;
    t[0] = 0;
    __try {
        Vue v;
        Partie o[MAX_PARTIES];
        const int m = parties(e, o);
        if (!pret() || !ouvrir(tout(e), v)) return "illisible";
        for (int i = 0, b = 0; i < m && n < 7700; b += o[i++].os) {
            const int k = b < v.os ? v.place[b] : -1, pa = b < v.os ? v.parent(b) : -1, kp = pa >= 0 ? v.place[pa] : -1;
            n += snprintf(t + n, sizeof t - size_t(n), " | %d %08x os %d de %d sur %d", i, o[i].marque, o[i].os, b, pa);
            if (k >= 0 && k < v.places) n += snprintf(t + n, sizeof t - size_t(n), " (%.2f %.2f %.2f) e %.3f", double(v.objet[k].p[0]), double(v.objet[k].p[1]), double(v.objet[k].p[2]), double(v.objet[k].e[0]));
            else n += snprintf(t + n, sizeof t - size_t(n), " absent");
            if (kp >= 0 && kp < v.places) n += snprintf(t + n, sizeof t - size_t(n), " porteur (%.2f %.2f %.2f)", double(v.objet[kp].p[0]), double(v.objet[kp].p[1]), double(v.objet[kp].p[2]));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "faute";
    }
    return t;
}

/// Labo : où sont ces os, dans le repère du véhicule, et leur échelle.
inline const char* objetDe(const Entite& e, const uint16_t* os, int n) {
    static char t[4000];
    int k = 0;
    t[0] = 0;
    __try {
        Vue v;
        if (!pret() || !ouvrir(de(e), v)) return " illisible";
        for (int i = 0; i < n && k < 3800; i++) {
            const int q = os[i] < v.os ? v.place[os[i]] : -1;
            if (q < 0 || q >= v.places) k += snprintf(t + k, sizeof t - size_t(k), " absent");
            else k += snprintf(t + k, sizeof t - size_t(k), " (%.2f %.2f %.2f e %.2f)", double(v.objet[q].p[0]), double(v.objet[q].p[1]), double(v.objet[q].p[2]), double(v.objet[q].e[0]));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return " faute"; }
    return t;
}

/// Où sont ces os dans le repère de l'entité ; faux s'il en manque un.
inline bool placesDe(const Entite& e, const uint16_t* os, int n, float (*p)[3]) {
    __try {
        Vue v;
        if (!pret() || !ouvrir(de(e), v)) return false;
        for (int i = 0; i < n; i++) {
            const int q = os[i] < v.os ? v.place[os[i]] : -1;
            if (q < 0 || q >= v.places) return false;
            for (int k = 0; k < 3; k++) p[i][k] = v.objet[q].p[k];
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// La montre d'un passant est une pièce de quelques os : le premier tient au poignet, le boîtier et le bracelet pendent à un os du corps rattaché à la
/// racine, que le jeu recopie du poignet (à moins d'un millimètre de ce premier os). Dès que le corps tombe, le jeu le recopie une image trop tôt : dans la
/// prise, la montre suivait le bras avec une image de retard, jusqu'à quinze centimètres à côté. Il est remis ici sur le poignet de la même image.
struct Attache { int poignet = -1, os = -1; Os la; };
inline std::vector<Attache> g_attaches;  // vu de loin, le premier os de la pièce manque : sa place, connue d'un autre passant
inline int recollerMontreSansGarde(uint8_t* s, Os* o, int n) {
    Vue v;
    if (!ouvrir(s, v) || v.os != n) return 0;
    int faits = 0;
    for (int i = 0, b = 0; i < v.parties; i++) {
        const int m = *reinterpret_cast<uint16_t*>(*reinterpret_cast<uint8_t**>(s + 0x18 + 8 * size_t(i)) + 0x6C), de = b;
        b += m;
        if (!i || m < 2 || m > 8 || de < v.premiers) continue;
        const int w = v.parent(de);
        int h = -1, pendus = 0;
        for (int j = de + 1; j < b; j++)
            if (const int pa = v.parent(j); pa > w && pa < v.premiers && v.parent(pa) == 0 && (h < 0 || pa == h)) h = pa, pendus++;
        if (w <= 0 || pendus < 2 || !o[h].la) continue;
        auto a = std::find_if(g_attaches.begin(), g_attaches.end(), [&](const Attache& x) { return x.poignet == w && x.os == h; });
        if (o[de].la) {
            if (a == g_attaches.end()) a = g_attaches.insert(a, {w, h, {}});
            a->la = o[de];
        } else if (a == g_attaches.end()) continue;
        Os r = a->la;
        int k = w;
        for (; k > 0 && o[k].la && v.parent(k) < k; k = v.parent(k)) {
            float q[4], p[3];
            multiplier(o[k].q, r.q, q), tourner(o[k].q, r.p, p);
            memcpy(r.q, q, 16);
            for (int y = 0; y < 3; y++) r.p[y] = o[k].p[y] + p[y];
        }
        if (k) continue;  // il manque un os du bras : on ne sait pas où est le poignet
        memcpy(o[h].q, r.q, 16), memcpy(o[h].p, r.p, 12), faits++;
    }
    return faits;
}
inline int recollerMontre(uint8_t* s, Os* o, int n) {
    __try {
        return recollerMontreSansGarde(s, o, n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
/// Pose les os donnés (par rapport à leur parent) ; les autres gardent leur pose locale. L'échelle reste celle du jeu.
inline void poserSansGarde(uint8_t* s, const Os* o, int n) {
    Vue v;
    if (!ouvrir(s, v)) return;
    const Pose48 racine = *reinterpret_cast<Pose48*>(v.poses + size_t(v.places) * 48);
    for (int i = 0; i < v.os; i++) {
        const int k = v.place[i], pa = v.parent(i);
        if (k < 0 || k >= v.places || pa >= i) continue;
        const int kp = pa >= 0 ? v.place[pa] : -1;
        if (pa >= 0 && (kp < 0 || kp >= v.places)) continue;  // parent absent à ce niveau de détail
        const Pose48& P = kp >= 0 ? v.objet[kp] : racine;
        Pose48 &O = v.objet[k], &L = v.locale[k];
        if (i < n && o[i].libre) {  // un morceau arraché, là où il est tombé : la voiture le dessine toujours, sans le porter
            const float inv[4]{-P.q[0], -P.q[1], -P.q[2], P.q[3]}, d[3]{o[i].p[0] - P.p[0], o[i].p[1] - P.p[1], o[i].p[2] - P.p[2]};
            memcpy(O.q, o[i].q, 16), memcpy(O.p, o[i].p, 12);
            multiplier(inv, O.q, L.q), tourner(inv, d, L.p);
            for (int j = 0; j < 3; j++) O.e[j] = L.e[j] = o[i].parti ? RIEN : 1;
            continue;
        }
        if (i < n && o[i].la) memcpy(L.q, o[i].q, 16), memcpy(L.p, o[i].p, 12);
        // Une pièce arrachée est réduite à rien : ce que le jeu dessine à part et y accroche (la plaque) part avec elle.
        // Une pièce ajoutée (le porte-plaque) n'est pas dans la tôle : elle part avec l'os du corps où elle s'attache.
        const bool sous = pa >= 0 && pa < n && o[pa].parti, parti = i < n && (o[i].parti || (sous && i >= v.premiers));
        if (parti) L.e[0] = L.e[1] = L.e[2] = RIEN;
        else if (L.e[0] == RIEN) L.e[0] = L.e[1] = L.e[2] = 1;
        const float E[3]{sous ? 1 : P.e[0], sous ? 1 : P.e[1], sous ? 1 : P.e[2]};
        const float t[3]{L.p[0] * E[0], L.p[1] * E[1], L.p[2] * E[2]};
        float r[3];
        tourner(P.q, t, r);
        multiplier(P.q, L.q, O.q);
        for (int j = 0; j < 3; j++) O.p[j] = P.p[j] + r[j], O.e[j] = E[j] * L.e[j];
    }
}

// ---------------------------------------------------------------- tenir des poses pendant la relecture
// Le jeu rebâtit chaque pose à chaque image, sur plusieurs fils : les poses voulues sont remises juste après lui.
// Deux banques : le lecteur prépare la suivante pendant que le jeu lit l'autre. Leurs tampons servent d'une image à l'autre.
struct Voulue {
    const void* s = nullptr;
    std::vector<Os> os;
    int n = 0;
    bool objet = false;  // un objet de la carte : sa pose vient de sa physique (corps)
    std::atomic<bool> passee{false};  // le jeu a rebâti ce squelette depuis que cette banque est en service
    std::atomic<const void*> donnee{nullptr};  // le tampon du jeu où cette pose est déjà
    // Et l'image où elle y a été mise. Le jeu reprend parfois deux images de suite le même tampon : la pose passait alors pour déjà donnée, et une image sur
    // huit montrait tous les personnages dans la pose du jeu.
    std::atomic<uint32_t> donneeA{0};
    bool dedans(const void* tampon) const;
    int nv = 0;  // les commandes de son visage (face.h), par nom croissant
    float poids = 1;  // moins de 1 : mêlées à ce que le jeu y met
    std::vector<uint32_t> vCle;
    std::vector<float> visage;
    Voulue() = default;
    Voulue(Voulue&& o) noexcept : s(o.s), os(std::move(o.os)), n(o.n), objet(o.objet), passee(o.passee.load()), donnee(o.donnee.load()), donneeA(o.donneeA.load()), nv(o.nv), poids(o.poids), vCle(std::move(o.vCle)), visage(std::move(o.visage)) {}
};
inline std::atomic<uint32_t> g_image{0};  // compte les images du jeu (playback.h)
inline bool Voulue::dedans(const void* tampon) const { return donnee == tampon && donneeA == g_image; }
struct Banque {
    std::vector<Voulue> v;
    std::vector<std::pair<const void*, int>> index;  // triée
    int n = 0;
    Voulue* chercher(const void* s) {
        auto it = std::lower_bound(index.begin(), index.end(), s, [](const auto& x, const void* y) { return x.first < y; });
        return it != index.end() && it->first == s ? &v[size_t(it->second)] : nullptr;
    }
    void vider() { n = 0, index.clear(); }
    Voulue& ajouter(const void* s) {
        if (size_t(n) == v.size()) v.emplace_back();
        Voulue& x = v[size_t(n)];
        x.s = s, x.n = x.nv = 0, x.poids = 1, x.objet = false, x.passee = false, x.donnee = nullptr;
        index.push_back({s, n++});
        return x;
    }
};
inline SRWLOCK g_verrou = SRWLOCK_INIT;
inline Banque g_banques[2];
inline int g_devant;  // celle que le jeu lit
inline std::atomic<int> g_nombre{0}, g_dedans{0}, g_remises{0}, g_fautes{0}, g_passages{0};
inline PasseFn g_vraie;
inline int g_crochet;
/// Labo : la pose que le jeu calcule pour un squelette, avant que celle de la prise la remplace.
inline std::atomic<const void*> g_suivi{nullptr};
struct Point { int os; float propre[3], voulu[3]; };
inline Point g_points[]{{0}, {114}, {218}, {118}, {326}, {119}, {327}, {3}};  // bassin, haut du dos, tête, coudes, mains, genou
inline std::atomic<int> g_suivis{0};
inline void noter(uint8_t* s, bool avant) {
    __try {
        Vue v;
        if (!ouvrir(s, v)) return;
        for (Point& p : g_points)
            if (p.os < v.places) memcpy(avant ? p.propre : p.voulu, v.objet[p.os].p, 12);
        g_suivis += avant;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

/// La fonction du jeu lit chaque os dans un tampon d'animation : `table` donne, par os, où sont sa place, sa rotation et son
/// échelle (u16, en quarts de 16 octets ; bit haut à part). On y dépose la pose voulue, sauf aux cases que plusieurs os partagent.
/// `borne` : combien de nombres on peut écrire. Si une seule case tombe au-delà, la table n'est pas la bonne : rien n'est écrit.
/// CHANGES : combien d'os n'avaient plus la pose voulue.
inline bool deposer(float* tampon, const uint16_t* table, const Os* o, int n, int borne = 0x8000 + 4, int* changes = nullptr) {
    static thread_local uint8_t vu[8192];
    memset(vu, 0, sizeof vu);
    auto lu = [&](int i, int j) { return int(table[i * 6 + j] & 0x7FFF); };
    for (int i = 0; i < n; i++)
        for (int j = 0; j < 3; j++) {
            if (lu(i, j) + 4 > borne) return false;
            if (uint8_t& c = vu[lu(i, j) >> 2]; c < 2) c++;
        }
    for (int i = 0; i < n; i++) {
        if (!o[i].la) continue;
        const int p = lu(i, 0), q = lu(i, 1);
        const bool tourne = !(q & 3) && vu[q >> 2] == 1, bouge = !(p & 3) && vu[p >> 2] == 1;
        if (changes) {
            const float *a = tampon + q, *b = o[i].q, *c = tampon + p, *d = o[i].p;
            *changes += (tourne && !(std::fabs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]) > 0.99999f)) ||
                        (bouge && !(std::fabs(c[0] - d[0]) + std::fabs(c[1] - d[1]) + std::fabs(c[2] - d[2]) < 0.001f));
        }
        if (tourne) memcpy(tampon + q, o[i].q, 16);
        if (bouge) memcpy(tampon + p, o[i].p, 12);
    }
    return true;
}
inline bool deposerGarde(void* s, void* tampon, void* table, const Os* o, int n, int borne = 0x8000 + 4, int* changes = nullptr) {
    __try {
        Vue v;
        return tampon && table && ouvrir(static_cast<uint8_t*>(s), v) && deposer(static_cast<float*>(tampon), static_cast<const uint16_t*>(table), o, std::min(n, v.os), borne, changes);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
        return false;
    }
}

// Les copies de la pose. Avant de bâtir le squelette d'un personnage, le jeu recopie sa pose dans une mémoire à part, et
// c'est là que ses vêtements et ses cheveux la lisent. Changer la pose après ces copies : le corps suit, le tissu reste
// debout sur la pose que le jeu calculait. La pose de la prise est donc donnée au jeu juste avant
// la première de ces copies, et c'est lui qui la recopie.
//
// Une copie est une tâche d'une liste : +0x10 la tâche suivante, +0x28 où, +0x30 d'où. Les tâches d'un personnage se
// suivent dans la même liste et finissent par celle qui appelle `passe` (+0 sa fonction, +0x28 le tampon, +0x30 S, +0x38 la
// table). Sa fonction doit être vérifiée : la tâche 0x48B3640 porte aussi un tampon et un squelette à ces places-là, mais pas
// de table. La 1.7.2 s'y trompait et écrivait la pose par-dessus les tâches du jeu, rangées juste après le tampon.
//
// Entre deux copies d'un même tampon, le jeu peut encore retoucher la pose (une couche d'animation), et c'est la dernière que lisent les
// cheveux et les vêtements : la pose est donc redonnée avant chacune. Une seule image sur vingt partie avec la pose du jeu suffit à les secouer comme dans une tornade, alors que le corps, lui, ne bouge pas.
//
// Ne JAMAIS garder l'adresse d'une tâche ni la rappeler plus tard : sa mémoire ressert aussitôt. La 1.7.1 les notait pour
// refaire les copies ; l'une d'elles, périmée, a ajouté son chronomètre (+0x58) à un nœud d'animation : trois plantages.
using CopieFn = bool(__fastcall*)(uint8_t*);
inline CopieFn g_vraieCopie;
inline int g_crochetCopie;
inline relais::Reprise g_reprise, g_repriseCopie;  // détours repris à une ancienne copie du mod
constexpr int REPRIS = 0x7FFFFFFF;
inline uint8_t* g_copie;
inline const void* g_tachePasse;             // la fonction de la tâche qui appelle `passe`
inline const void* g_tacheBis;               // celle que le jeu met parfois à sa place : mêmes arguments, mais elle bâtit elle-même
inline std::atomic<int> g_aTemps{0}, g_tard{0}, g_refusees{0};  // poses données avant les copies, ou seulement après ; tables refusées
inline std::atomic<long long> g_temps{0};        // tics d'horloge passés à donner et à remettre des poses, tous fils confondus
template <class T>
T dansTache(const uint8_t* t, size_t ou) { T v; memcpy(&v, t + ou, sizeof v); return v; }

struct Mesure {
    LARGE_INTEGER a;
    Mesure() { QueryPerformanceCounter(&a); }
    ~Mesure() { LARGE_INTEGER b; QueryPerformanceCounter(&b); g_temps.fetch_add(b.QuadPart - a.QuadPart, std::memory_order_relaxed); }
};

// Ce que les cheveux et les tissus ont reçu, squelette par squelette et image par image. Les adresses ne servent qu'à comparer : aucune n'est relue.
struct Tissu {
    std::atomic<const void*> s{nullptr};
    std::atomic_flag pris;
    std::atomic<uint32_t> image{0}, tenue{0}, lachee{0};  // dernière copie notée, dernière avec sa pose, dernière alors qu'il n'était plus tenu
    std::atomic<int> lachees{0};  // ses copies sans pose depuis la dernière bonne
    std::atomic<int> etat{-1}, avant{-1};  // cette image et celle d'avant : 1 toutes ses copies avec la pose du clip, 0 au moins une sans
    std::atomic<int> images[2]{}, ratees[2]{}, alternes[2]{}, reprises[2]{};  // [0] lecture, [1] export
};
inline Tissu g_tissus[512];
inline struct { std::atomic<const void*> tampon{nullptr}; std::atomic<uint32_t> image{0}; } g_sansNom[4096];  // copies parties sans qu'on sache pour qui
inline std::atomic<int> g_inconnues{0}, g_lachees{0}, g_bis{0}, g_sansPlace{0};
inline std::atomic<bool> g_export{false};
inline size_t caseDe(const void* p, size_t n) { return size_t((uint64_t(reinterpret_cast<uintptr_t>(p)) >> 4) * 0x9E3779B97F4A7C15ull >> 40) % n; }
inline Tissu* tissuDe(const void* s, bool neuf = false) {
    for (size_t k = 0, i = caseDe(s, 512); k < 16; k++, i = (i + 1) % 512) {
        const void* la = g_tissus[i].s;
        if (!la && !neuf) return nullptr;
        if (la == s || (!la && (g_tissus[i].s.compare_exchange_strong(la, s) || la == s))) return &g_tissus[i];
    }
    g_sansPlace += neuf;
    return nullptr;
}
inline void noterCopie(Tissu& x, bool bonne, bool reprise = false) {
    while (x.pris.test_and_set(std::memory_order_acquire)) YieldProcessor();  // ses copies peuvent partir de deux fils à la fois
    const int e = g_export;
    const uint32_t i = g_image;
    if (x.etat < 0 || x.image != i) {
        x.avant = i - x.image <= 12 ? x.etat.load() : -1, x.image = i, x.etat = 1, x.images[e]++;
        x.alternes[e] += !x.avant;
    }
    x.reprises[e] += reprise;
    if (!bonne && x.etat.exchange(0) == 1) x.ratees[e]++, x.alternes[e] += x.avant == 1 ? 1 : x.avant == 0 ? -1 : 0;
    if (bonne) {
        // Lâché le temps de quelques copies, puis repris : ses cheveux ont vu la pose du jeu entre deux des nôtres. Lâché pour de bon, il est hors de vue.
        if (x.lachees && x.lachees <= 3 && i - x.tenue <= 24 && i - x.lachee <= 8) x.ratees[e]++, x.alternes[e] += x.avant ? 2 : 0, g_lachees++;
        x.tenue = x.lachee = i, x.lachees = 0;
    }
    x.pris.clear(std::memory_order_release);
}
/// Pour le journal, avant `oublier`. PIRE : le squelette de celui dont les cheveux ont le plus changé de pose d'une image à l'autre.
inline std::wstring bilanTissus(const void*& pire) {
    long n[2][4]{}, gens = 0;
    long long g = 0;
    for (const Tissu& x : g_tissus) {
        if (!x.s) continue;
        long long de = 0;
        for (int e = 0; e < 2; e++) n[e][0] += x.images[e], n[e][1] += x.ratees[e], n[e][2] += x.alternes[e], n[e][3] += x.reprises[e], de += x.alternes[e] * 100000ll + x.ratees[e] * 10ll + x.reprises[e];
        gens++;
        if (de > g) g = de, pire = x.s;
    }
    auto w = [](long v) { return std::to_wstring(v); };
    auto partie = [&](const wchar_t* ou, const long* v) { return std::wstring(ou) + w(v[0]) + L" poses, " + w(v[1]) + L" parties sans celle du clip, " + w(v[2]) + L" alternances, " + w(v[3]) + L" retouchées entre deux copies et remises"; };
    return L"cheveux et tissus : détour " + std::wstring(g_crochetCopie > 0 ? L"posé" : g_crochetCopie ? L"REFUSÉ" : L"absent") + (g_tacheBis ? L"" : L", seconde façon de bâtir introuvable") + L", " + w(gens) + L" personnes ; " + partie(L"lecture ", n[0]) + L" ; " +
           partie(L"export ", n[1]) + L" ; suite introuvable " + w(g_inconnues) + L", personne lâchée puis reprise " + w(g_lachees) + L", table refusée " + w(g_refusees) + L", sans place " + w(g_sansPlace) + L", bâties autrement " + w(g_bis);
}
inline void oublierTissus() {
    for (Tissu& x : g_tissus) {
        x.s = nullptr, x.image = x.tenue = x.lachee = 0, x.lachees = 0, x.etat = x.avant = -1;
        for (int e = 0; e < 2; e++) x.images[e] = x.ratees[e] = x.alternes[e] = x.reprises[e] = 0;
    }
    for (auto& x : g_sansNom) x.tampon = nullptr;
    g_inconnues = g_lachees = g_bis = g_sansPlace = 0;
}

/// La tâche qui bâtira le squelette depuis ce tampon, parmi les suites de T. Le jeu les range dans un seul bloc, toujours plus loin que celle qui les attend.
inline const uint8_t* suite(const uint8_t* t, const uint8_t* tampon) {
    const uint8_t *vues[48], *fin = t + 0x1FF * 0x78;
    int n = 1;
    vues[0] = t;
    for (int k = 0; k < n; k++) {
        const int combien = std::min<int>(dansTache<uint8_t>(vues[k], 0xA), 3);
        for (int i = 0; i < combien; i++) {
            const uint8_t* y = dansTache<const uint8_t*>(vues[k], 0x10 + size_t(i) * 8);
            if (y <= vues[k] || y > fin || (y - t) % 0x78 || std::find(vues, vues + n, y) != vues + n) continue;
            const void* f = dansTache<const void*>(y, 0);
            if ((f == g_tachePasse || (g_tacheBis && f == g_tacheBis)) && dansTache<const uint8_t*>(y, 0x28) == tampon) return y;
            if (n < 48) vues[n++] = y;
        }
    }
    return nullptr;
}
/// Une copie va partir : si elle lit le tampon d'un personnage de la prise, sa pose y est mise d'abord. Verrou tenu.
inline void avantCopie(const uint8_t* t) {
    __try {
        uint8_t* tampon = dansTache<uint8_t*>(t, 0x30);
        constexpr ptrdiff_t BLOC = 0x100000;
        if (t <= tampon) return;  // les tâches suivent toujours leurs tampons
        const uint8_t* vers = dansTache<const uint8_t*>(t, 0x28);
        const bool dehors = vers > t + BLOC || vers < tampon - BLOC;  // celles qui restent dans le bloc ne sont pas pour le tissu
        const uint8_t* n = t - tampon > BLOC ? nullptr : suite(t, tampon);
        if (!n) {
            if (!dehors) return;
            auto& q = g_sansNom[caseDe(tampon, 4096)];  // après `passe`, c'est normal, et la pose y est encore ; avant, `passe` le dira
            q.image = g_image.load(), q.tampon = tampon;
            return;
        }
        void* s = dansTache<void*>(n, 0x30);
        Voulue* v = g_banques[g_devant].chercher(s);
        if (!v) {
            const uint32_t i = g_image;
            if (Tissu* x = dehors ? tissuDe(s) : nullptr; x && x->lachee.exchange(i) != i) x->lachees++;
            return;
        }
        int changes = 0;
        const bool deja = v->dedans(tampon), mise = deposerGarde(s, tampon, dansTache<void*>(n, 0x38), v->os.data(), v->n, int((t - tampon) / 4), deja ? &changes : nullptr);
        if (mise) v->donneeA = g_image.load(), v->donnee = tampon, g_aTemps += !deja, g_bis += dansTache<const void*>(n, 0) != g_tachePasse;
        else g_refusees++;
        if (Tissu* x = dehors && !v->objet ? tissuDe(s, true) : nullptr) noterCopie(*x, mise, changes > 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
    }
}
inline bool __fastcall copier(uint8_t* t) {
    g_dedans++;
    if (g_nombre.load(std::memory_order_relaxed)) {
        Mesure m;
        AcquireSRWLockShared(&g_verrou);
        avantCopie(t);
        ReleaseSRWLockShared(&g_verrou);
    }
    const bool r = g_vraieCopie(t);
    g_dedans--;
    return r;
}

// Les os d'un objet cassable (un panneau, un poteau) : à chaque image, le jeu les remet là où sa physique les a. Un objet que la relecture crée est entier :
// ses os revenaient droits 5 ms après qu'on les avait pliés. La pose de la prise est donc remise aussitôt après cette fonction. Son seul
// argument est le corps : +0x100 ce qui le dessine, dont +0x1A0 est le squelette.
inline void remettre(uint8_t* s, const Os* o, int n);
using CorpsFn = uint64_t(__fastcall*)(uint8_t*);
inline CorpsFn g_vraieCorps;
inline int g_crochetCorps;
inline relais::Reprise g_repriseCorps;
inline uint8_t* g_corps;
inline std::atomic<int> g_corpsPlies{0};
inline void* squeletteDuCorps(const uint8_t* c) {
    __try {
        const auto d = *reinterpret_cast<uint8_t* const*>(c + 0x100);
        return d ? *reinterpret_cast<void**>(d + 0x1A0) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}
inline uint64_t __fastcall corps(uint8_t* c) {
    g_dedans++;
    const uint64_t r = g_vraieCorps(c);
    if (g_nombre.load(std::memory_order_relaxed)) {
        AcquireSRWLockShared(&g_verrou);
        if (Voulue* v = g_banques[g_devant].chercher(squeletteDuCorps(c)); v && v->objet) { Mesure m; v->passee = true, remettre(static_cast<uint8_t*>(const_cast<void*>(v->s)), v->os.data(), v->n), g_corpsPlies++; }
        ReleaseSRWLockShared(&g_verrou);
    }
    g_dedans--;
    return r;
}

inline Banque& derriere() { return g_banques[1 - g_devant]; }
inline void publier() {
    Banque& b = derriere();
    std::sort(b.index.begin(), b.index.end());
    AcquireSRWLockExclusive(&g_verrou);
    g_devant = 1 - g_devant;
    g_nombre = b.n;
    ReleaseSRWLockExclusive(&g_verrou);
}
inline void oublier() {
    AcquireSRWLockExclusive(&g_verrou);
    g_nombre = 0;
    for (Banque& b : g_banques) b.vider();
    oublierTissus();
    ReleaseSRWLockExclusive(&g_verrou);
}

inline void remettre(uint8_t* s, const Os* o, int n) {
    __try {
        poserSansGarde(s, o, n);
        g_remises++;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
    }
}
/// D'une arme, cette seule pièce, ramenée à l'origine de l'objet ; le reste part sous le sol. Réduit à rien, il emportait la pièce avec lui. RACINE < 0 : tout part.
inline bool isolerSansGarde(uint8_t* s, Os* o, int n, int racine) {
    Vue v;
    if (!ouvrir(s, v) || v.os != n || racine >= n) return false;
    const auto la = [&](int k) { return k >= 0 && k < v.places; };
    if (racine >= 0 && !la(v.place[racine])) return false;
    const Pose48 z{{0, 0, 0, 1}}, &R = racine >= 0 ? v.objet[v.place[racine]] : z;
    const float inv[4]{-R.q[0], -R.q[1], -R.q[2], R.q[3]};
    for (int i = 0; i < n; i++) {
        const int k = v.place[i];
        o[i] = {{0, 0, 0, 1}, {0, 0, -40}, false, false, true};
        int de = i;
        while (de > racine && de >= 0) { const int pa = v.parent(de); de = pa < de ? pa : -1; }
        if (racine < 0 || de != racine) continue;
        if (!la(k)) return false;
        const Pose48& O = v.objet[k];
        const float d[3]{O.p[0] - R.p[0], O.p[1] - R.p[1], O.p[2] - R.p[2]};
        multiplier(inv, O.q, o[i].q), tourner(inv, d, o[i].p);
    }
    return true;
}
inline bool isoler(uint8_t* s, Os* o, int n, int racine) {
    __try {
        return isolerSansGarde(s, o, n, racine);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
        return false;
    }
}
inline std::atomic<bool> g_redonner{true};       // labo : redonner la pose au dernier moment, ou non
inline std::atomic<int> g_reprises_{0}, g_reprisOs{0};  // combien de fois le jeu l'avait changée, et de combien d'os la dernière fois
inline std::atomic<const void*> g_repris{nullptr};
inline void __fastcall passe(void* s, void* tampon, void* table) {
    g_dedans++, g_passages++;
    if (cadence::g_secours) cadence::accorder();  // personne d'autre ne mène la montre du dessin aux images où ViceCut ne passe pas
    if (g_nombre.load(std::memory_order_relaxed)) {
        AcquireSRWLockShared(&g_verrou);
        Voulue* v = g_banques[g_devant].chercher(s);
        if (v && !v->dedans(tampon)) {
            Mesure m;
            deposerGarde(s, tampon, table, v->os.data(), v->n), g_tard++;
            if (auto& q = g_sansNom[caseDe(tampon, 4096)]; !v->objet && q.tampon == tampon && q.image == g_image)
                if (Tissu* x = tissuDe(s, true)) noterCopie(*x, false), g_inconnues++;
        } else if (v) {  // donnée avant les copies ; mais le jeu a pu la reprendre depuis (il pose encore les pattes d'un chien sur le sol)
            Mesure m;
            int changes = 0;
            if (g_redonner) deposerGarde(s, tampon, table, v->os.data(), v->n, 0x8000 + 4, &changes);
            if (changes) g_reprises_++, g_repris = s, g_reprisOs = changes;
        }
        if (v) v->donnee = nullptr;  // à l'image suivante, le jeu aura recalculé la sienne
        ReleaseSRWLockShared(&g_verrou);
    }
    g_vraie(s, tampon, table);
    const bool suivi = s == g_suivi.load(std::memory_order_relaxed);
    if (suivi) noter(static_cast<uint8_t*>(s), true);
    if (g_nombre.load(std::memory_order_relaxed)) {
        AcquireSRWLockShared(&g_verrou);
        if (Voulue* v = g_banques[g_devant].chercher(s)) { Mesure m; v->passee = true, remettre(static_cast<uint8_t*>(s), v->os.data(), v->n); }
        ReleaseSRWLockShared(&g_verrou);
    }
    if (suivi) noter(static_cast<uint8_t*>(s), false);
    g_dedans--;
}
inline bool accrocher(HMODULE m) {
    if (g_crochet) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    g_crochet = vh::hookInstall(m, g_passe, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_passe, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), g_reprise)) g_crochet = REPRIS;
    if (g_crochet > 0 && !g_crochetCopie) {
        int n = 0;
        g_copie = static_cast<uint8_t*>(relais::chercher("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 38 48 8B 41 58 48 8B 71 28 48 8B 79 30 "
                                                        "48 8B 59 38 44 8A 61 40 44 8A 69 48 8B 69 50 45 31 FF 8A 48 0C 84 C9 4C 0F 45 F8", &n));
        const bool une = g_copie && n == 1;
        // La tâche qui appelle `passe` : son début, et l'appel lui-même, qui doit bien mener à `passe`.
        const auto* q = static_cast<const uint8_t*>(vh::patternFind("41 57 41 56 56 57 53 48 83 EC 30 48 8B 41 40 48 8B 71 28 48 8B 59 30 48 8B 79 38 45 31 FF 8A 48 0C 84 C9 4C 0F 45 F8", &n));
        int32_t saut = 0;
        if (q && n == 1) memcpy(&saut, q + 0x47, 4);
        g_tachePasse = q && n == 1 && q[0x46] == 0xE8 && q + 0x4B + saut == reinterpret_cast<const uint8_t*>(g_passe) ? q : nullptr;
        // Là où il choisit l'une ou l'autre : lea r14, [celle qui appelle `passe`] ; … ; lea rax, [l'autre] ; cmovne r14, rax.
        const auto* c = static_cast<const uint8_t*>(vh::patternFind("4C 8D 35 ? ? ? ? 66 BA 01 00 0F B6 8C 08 C0 00 00 00 48 8B 5C C8 10 8B 46 14 48 89 F1 80 7B 71 00 8B AC 86 ? ? ? ? 48 8D 05 ? ? ? ? 4C 0F 45 F0", &n));
        int32_t une_ = 0, autre = 0;
        if (c && n == 1) memcpy(&une_, c + 3, 4), memcpy(&autre, c + 0x2C, 4);
        g_tacheBis = c && n == 1 && g_tachePasse && c + 7 + une_ == q ? c + 0x30 + autre : nullptr;
        g_crochetCopie = une && g_tachePasse ? vh::hookInstall(m, g_copie, reinterpret_cast<void*>(&copier), reinterpret_cast<void**>(&g_vraieCopie), nullptr, 0) : -1;
        if (!g_crochetCopie && relais::reprendre(g_copie, reinterpret_cast<void*>(&copier), reinterpret_cast<void**>(&g_vraieCopie), g_repriseCopie)) g_crochetCopie = REPRIS;
    }
    if (g_crochet > 0 && !g_crochetCorps) {
        int n = 0;
        g_corps = static_cast<uint8_t*>(relais::chercher("55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 68 01 00 00 48 8D AC 24 80 00 00 00 C5 78 29 BD D0 00 00 00 C5 78 29 B5 C0 00 00 00 "
                                                        "C5 78 29 AD B0 00 00 00 C5 78 29 A5 A0 00 00 00 C5 78 29 9D 90 00 00 00 C5 78 29 95 80 00 00 00 C5 78 29 4D 70 C5 78 29 45 60 C5 F8 29 7D 50 "
                                                        "C5 F8 29 75 40 48 89 CE 0F B7 89 D4 01 00 00", &n));
        g_crochetCorps = g_corps && n == 1 ? vh::hookInstall(m, g_corps, reinterpret_cast<void*>(&corps), reinterpret_cast<void**>(&g_vraieCorps), nullptr, 0) : -1;
        if (!g_crochetCorps && relais::reprendre(g_corps, reinterpret_cast<void*>(&corps), reinterpret_cast<void**>(&g_vraieCorps), g_repriseCorps)) g_crochetCorps = REPRIS;
    }
    return g_crochet > 0;
}
/// Rend la fonction au jeu. Vrai quand plus personne n'est dans notre code.
inline bool decrocher() {
    if (!g_crochet) return true;
    g_nombre = 0;
    if (g_crochetCopie > 0 && !relais::rendre(g_repriseCopie)) vh::hookRemove(g_crochetCopie);
    g_crochetCopie = 0;
    if (g_crochetCorps > 0 && !relais::rendre(g_repriseCorps)) vh::hookRemove(g_crochetCorps);
    g_crochetCorps = 0;
    if (!relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);  // le temps de sortir des dernières instructions, après le décompte
    return !g_dedans;
}
inline uint8_t* deGarde(const Entite& e) {
    __try {
        return pret() ? tout(e) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

// Labo : guetter un squelette pendant une seconde, bien plus souvent que les images. Combien de fois, os par os, il n'est pas dans la pose voulue.
struct Guet { std::atomic<bool> marche{false}; const void* s = nullptr; long regards = 0, absents = 0, faux = 0; std::vector<long> os; std::vector<float> pire; std::vector<int16_t> parent; int devant = -1; std::vector<Os> la, avant; long retards = 0; };
inline Guet g_guet;
inline void regarderUneFois(Guet& G) {
    __try {
        Vue v;
        const Voulue* w = g_nombre ? g_banques[g_devant].chercher(G.s) : nullptr;
        if (!w || !ouvrir(static_cast<uint8_t*>(const_cast<void*>(G.s)), v)) { G.absents++; return; }
        G.regards++;
        if (G.devant != g_devant) G.devant = g_devant, G.avant.swap(G.la), G.la.assign(w->os.begin(), w->os.begin() + w->n);
        bool faux = false, retard = false;
        auto loin = [](const Pose48& L, const Os& o, float* pire) {
            const float c = std::fabs(L.q[0] * o.q[0] + L.q[1] * o.q[1] + L.q[2] * o.q[2] + L.q[3] * o.q[3]);
            const float a = c < 1 ? 2 * std::acos(c) : 0, d = std::fabs(L.p[0] - o.p[0]) + std::fabs(L.p[1] - o.p[1]) + std::fabs(L.p[2] - o.p[2]);
            return *pire = std::max(a, d), a >= 0.05f || d >= 0.01f;
        };
        for (int i = 0; i < std::min({w->n, v.os, int(G.os.size())}); i++) {
            const int k = v.place[i];
            G.parent[size_t(i)] = int16_t(v.parent(i));
            if (k < 0 || k >= v.places || !w->os[size_t(i)].la) continue;
            const Pose48& L = v.locale[k];
            const Os& o = w->os[size_t(i)];
            float p, u;
            if (!loin(L, o, &p)) continue;
            if (size_t(i) >= G.avant.size() || !loin(L, G.avant[size_t(i)], &u)) { retard = true; continue; }
            G.os[size_t(i)]++, G.pire[size_t(i)] = std::max(G.pire[size_t(i)], std::min(p, u)), faux = true;
        }
        G.faux += faux, G.retards += retard && !faux;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        G.absents++;
    }
}
inline void guetter(const void* s, int ms) {
    if (g_guet.marche.exchange(true)) return;
    g_guet.s = s, g_guet.regards = g_guet.absents = g_guet.faux = g_guet.retards = 0, g_guet.devant = -1, g_guet.la.clear(), g_guet.avant.clear();
    g_guet.os.assign(MAX_OS, 0), g_guet.pire.assign(MAX_OS, 0), g_guet.parent.assign(MAX_OS, -1);
    g_dedans++;
    std::thread([ms] {
        for (const ULONGLONG fin = GetTickCount64() + ULONGLONG(ms); GetTickCount64() < fin && g_crochet;) {
            AcquireSRWLockShared(&g_verrou);
            regarderUneFois(g_guet);
            ReleaseSRWLockShared(&g_verrou);
            LARGE_INTEGER f, a, b;
            QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
            do { YieldProcessor(); QueryPerformanceCounter(&b); } while ((b.QuadPart - a.QuadPart) * 5000 < f.QuadPart);  // 200 µs
        }
        g_guet.marche = false, g_dedans--;
    }).detach();
}

// ---------------------------------------------------------------- les os dans le fichier : 12 octets chacun
#pragma pack(push, 1)
struct OsCourt { int16_t q[3], p[3]; };
#pragma pack(pop)
/// Le quaternion par ses trois plus petites parts (15 bits, le bit bas de chacune porte le numéro de la quatrième) ; la place au demi-millimètre.
constexpr float PAS_OS = 2000, PAS_OBJET = 500;  // la tête d'un panneau percuté s'envole à plus de 16 m de son pied : ses os sont gardés à 2 mm
inline OsCourt serrer(const Os& o, float pas = PAS_OS) {
    OsCourt c;
    int g = 0;
    float n = std::sqrt(o.q[0] * o.q[0] + o.q[1] * o.q[1] + o.q[2] * o.q[2] + o.q[3] * o.q[3]);
    for (int i = 1; i < 4; i++) if (std::fabs(o.q[i]) > std::fabs(o.q[g])) g = i;
    const float s = (o.q[g] < 0 ? -1.f : 1.f) / n;
    for (int i = 0, k = 0; i < 4; i++) {
        if (i == g) continue;
        int v = int(std::lround(o.q[i] * s * 1.41421356f * 16383.f));
        v = v < -16383 ? -16383 : v > 16383 ? 16383 : v;
        const int bit = k == 0 ? g & 1 : k == 1 ? g >> 1 : 0;
        c.q[k++] = int16_t(v * 2 + bit);
    }
    for (int i = 0; i < 3; i++) {
        float v = o.p[i] * pas;
        c.p[i] = int16_t(std::lround(v < -32767 ? -32767 : v > 32767 ? 32767 : v));
    }
    return c;
}
inline Os ouvrirOs(const OsCourt& c, float pas = PAS_OS) {
    Os o{};
    const int g = (c.q[0] & 1) | (c.q[1] & 1) << 1;
    float s = 0;
    for (int i = 0, k = 0; i < 4; i++) {
        if (i == g) continue;
        o.q[i] = float(c.q[k++] >> 1) / (1.41421356f * 16383.f);
        s += o.q[i] * o.q[i];
    }
    o.q[g] = std::sqrt(s < 1 ? 1 - s : 0);
    for (int i = 0; i < 3; i++) o.p[i] = c.p[i] / pas;
    o.la = true;
    return o;
}
}  // namespace squelette
