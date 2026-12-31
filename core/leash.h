// Le fil des laisses à enrouleur. La poignée et le chien sont dans la prise ; le fil, lui, est une corde que le jeu crée à part pour sa promenade
// (LOCO_DOG_LEASH_HANDLE), qui n'est pas une entité : il manquait à toute relecture. ViceCut le tend lui-même : quelques bouts droits, du nez
// de l'enrouleur au dos du chien. Chacun est la matraque du jeu, noire et ronde, étirée et amincie dans sa matrice.
// Vu : le jeu dessine la taille écrite dans les trois axes (entité + 0x40, 0x50, 0x60), et SET_ENTITY_COORDS_NO_OFFSET la garde.
#pragma once
#include "transforms.h"
#include "skeleton.h"

#include <algorithm>

namespace laisse {
constexpr uint64_t POIGNEES[]{0x08541e929aecfe23, 0xb9c9701d3f372463};  // prop_am_ped_leash_01a, _02a
constexpr uint64_t FIL = 0xbb1e16e30d84ebb2;                            // prop_am_cs_cop_baton_01a : son long est z
constexpr float LONG = 0.215f, GROS = 0.023f, MILIEU = 0.0035f;
constexpr int BOUTS = 5, OS_DOS = 55;                                   // l'os du dos, entre les épaules : le même rang chez tous les chiens du jeu
constexpr float TROP_LOIN = 7;                                          // au-delà, ce chien n'est pas au bout de cette poignée
constexpr uint64_t CHIENS[]{                                            // crm_dog_*
    0x696ad784718503c1, 0xdd858e36c43748f1, 0x9957513219147e9c, 0x524f727e17d9e3da, 0xc968e5447a26cb76, 0xbf0968d0e726b44c, 0xed4418e4994e2a59, 0xf32d888726e0b25e, 0x567e5686ee64e605,
    0x69b3ce595c36a94f, 0x757d29dd008c9a10, 0xa90728165725a86d, 0x1fc105f712ac5ffe, 0x4cef56f74a60d46a, 0xd0d9d90b4952d157, 0x4fe7ccdef490a242, 0xdbba7c3d07b76953, 0x3f6ac9cc05284f83,
    0x530119ce2c8c2c7b, 0xf214beddcca5d317, 0xf3928feb8b3a9e6a, 0x9358e3a84add3c63, 0x28aa5a0b4023564a, 0xeb46f3055cfcd3b6, 0x0d218d6d1bc9a48e, 0x72fa12a8666efef6, 0xa09e694941b76ec4,
    0x86f582c846a9860e, 0x90672f82474e460f, 0xac8542f2ac438a96, 0xc9b1f3598f911cb1, 0x3b7318464fd78059, 0x3cd15bc7ae86f886, 0xd067b5f0edeafccf, 0x7b17df6e9f694c8f, 0xcba22053e601503a,
    0x1cfe14f55d98ce23, 0xa4042cebcb47589e, 0x21c22a21438d2714, 0x93e7b25792c942f7, 0xe502dfe97ec6494e, 0x8948195e4814e12e, 0xa4bc403328d25299};
inline bool poignee(uint64_t m) { return std::find(std::begin(POIGNEES), std::end(POIGNEES), m) != std::end(POIGNEES); }
inline bool chien(uint64_t m) { return std::find(std::begin(CHIENS), std::end(CHIENS), m) != std::end(CHIENS); }

// Réglables au labo (« laisse ») : d'où part le fil dans le repère de la poignée, où il arrive au-dessus de l'os du dos, son épaisseur, de combien il pend.
struct Reglages { float de[3]{-0.125f, 0, 0}, a[3]{0, 0, 0.01f}, gros = 0.0045f, pend = 0.02f; };
inline Reglages g_r;
inline bool g_oui = true;

struct Fil { int poignee = -1, chien = -1; Entite e[BOUTS]{}; bool la = false, montre = false; long essaye = 0; };

/// Un point du repère d'une entité, dans le monde.
inline bool dehors(const uint8_t* s, const float* p, Vec& o) {
    const float* m = reinterpret_cast<const float*>(s + 0x40);
    int16_t c[2];
    memcpy(c, s + 0x7C, 4);
    float r[3];
    for (int k = 0; k < 3; k++) r[k] = m[k] * p[0] + m[4 + k] * p[1] + m[8 + k] * p[2] + m[12 + k] + (k < 2 ? 32.f * float(c[k]) : 0);
    o = {r[0], r[1], r[2], 0};
    return std::fabs(r[0]) < 60000 && std::fabs(r[1]) < 60000 && std::fabs(r[2]) < 20000;
}
inline bool bouts(const Entite& poignee, const Entite& chien, Vec& a, Vec& b) {
    __try {
        const uint8_t *p = place::g_resoudre(&poignee), *c = place::g_resoudre(&chien);
        squelette::Vue v;
        if (!p || !c || !dehors(p, g_r.de, a) || !squelette::pret() || !squelette::ouvrir(squelette::tout(chien), v) || v.os <= OS_DOS) return false;
        const int k = v.place[OS_DOS];
        if (k < 0 || k >= v.places) return false;
        const float q[3]{v.objet[k].p[0] + g_r.a[0], v.objet[k].p[1] + g_r.a[1], v.objet[k].p[2] + g_r.a[2]};
        return dehors(c, q, b);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Les trois axes d'un bout, à sa taille : son long va de A vers B.
inline bool etirer(const Entite& e, const Vec& a, const Vec& b, Vec& milieu) {
    float z[3]{b.x - a.x, b.y - a.y, b.z - a.z};
    const float n = std::sqrt(z[0] * z[0] + z[1] * z[1] + z[2] * z[2]);
    if (!(n > 1e-3f && n < TROP_LOIN)) return false;
    for (float& x : z) x /= n;
    float x[3]{z[1], -z[0], 0};
    float h = std::sqrt(x[0] * x[0] + x[1] * x[1]);
    if (h < 1e-3f) x[0] = 1, x[1] = 0, h = 1;
    x[0] /= h, x[1] /= h;
    const float y[3]{z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]};
    const float l = n * 1.015f / LONG, g = g_r.gros / GROS;  // un rien plus long : ses voisins le recouvrent, sans jour entre eux
    float m[3][3];
    for (int k = 0; k < 3; k++) m[0][k] = x[k] * g, m[1][k] = y[k] * g, m[2][k] = z[k] * l;
    milieu = {(a.x + b.x) / 2 - z[0] * MILIEU * l, (a.y + b.y) / 2 - z[1] * MILIEU * l, (a.z + b.z) / 2 - z[2] * MILIEU * l, 0};
    __try {
        uint8_t* s = place::g_resoudre(&e);
        if (!s) return false;
        for (int i = 0; i < 3; i++) memcpy(s + 0x40 + 16 * i, m[i], 12);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Sans fil à montrer : réduit à un point, sous terre. SET_ENTITY_VISIBLE ne va pas : une fois cachés, ces bouts ne se remontraient plus, quoi qu'on demande.
inline void reduire(const Entite& e) {
    __try {
        if (uint8_t* s = place::g_resoudre(&e)) for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) *reinterpret_cast<float*>(s + 0x40 + 16 * i + 4 * k) = i == k ? 1e-3f : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
constexpr float DESSOUS = 40;
/// Le fil au point U (0 à la poignée, 1 au chien) : à peine creusé, l'enrouleur le tend.
inline Vec point(const Vec& a, const Vec& b, float u) {
    const float d = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z));
    return {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u - g_r.pend * d * 4 * u * (1 - u), 0};
}
}  // namespace laisse
