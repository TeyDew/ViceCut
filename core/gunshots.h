// Les coups de feu.
//
// Toute arme du jeu tire par la même fonction, qu'elle soit au joueur ou à un autre. On l'écoute pendant l'enregistrement : qui tire, d'où et
// vers où. À la relecture, l'arme que le personnage a en main tire pour de bon au même instant vers le même point (le jeu en fait la
// flamme, la fumée, la douille, la balle et l'impact), sans rien blesser.
//
// Ses arguments : l'arme, puis une description du tir (+0x50 qui tire, +0x68 la place et les axes de la bouche du canon, +0x70 le départ et +0x78 l'arrivée
// s'ils sont imposés), puis le genre de tir s'il l'est (2 une balle, 1 et 3 un projectile, 4 un jet).
#pragma once
#include "tires.h"
#include "hooks.h"

#include <atomic>
#include <mutex>
#include <vector>

namespace tirs {
#pragma pack(push, 1)
/// Dans la prise : qui, avec quoi, vers où, et ce que la balle a touché (0 : rien de la prise).
struct BlocTir { uint32_t id, arme; uint8_t genre; float a[3], b[3], impact[3]; uint32_t touche; };
#pragma pack(pop)
struct Tir { const uint8_t* qui; uint8_t genre; float a[3], b[3]; };

using Tirer = uint32_t(__fastcall*)(uint8_t*, uint8_t*, void*, uint32_t);
inline Tirer g_vraie;
inline uint8_t* g_cible;
inline int g_crochet = 0, g_etat = -1;  // -1 pas encore cherchée, 0 introuvable, 1 prête
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<bool> g_ecoute{false};
inline std::atomic<long> g_fautes{0};
inline std::mutex g_verrou;
inline std::vector<Tir> g_neufs;
/// Pendant la lecture d'un clip, seuls tirent ceux à qui la prise le demande : les vrais policiers de la rue, cachés, tireraient encore.
inline std::atomic<bool> g_barrage{false};
inline std::atomic<long> g_retenus{0};
/// D : d'où la balle part, quand la prise le sait. L'arme rejouée n'est pas au millimètre celle d'alors, et ceux qu'elle frôle n'ont pas, pour les chocs, la pose
/// que l'on voit : une balle passée au-dessus d'une tête la touchait, et le sang giclait.
struct Permis { std::atomic<const uint8_t*> qui{nullptr}; std::atomic<ULONGLONG> fin{0}; std::atomic<float> d[3]{}; std::atomic<bool> depuis{false}; };
inline Permis g_permis[16];
inline void permettre(const uint8_t* e, const float* depuis = nullptr) {
    const ULONGLONG m = GetTickCount64();
    Permis* q = nullptr;
    for (Permis& p : g_permis) if (p.qui == e) { q = &p; break; }  // une seule place par tireur : la dernière balle dit d'où
    for (Permis& p : g_permis) if (!q && p.fin < m) q = &p;
    if (!q) return;
    q->depuis = false;
    for (int k = 0; k < 3 && depuis; k++) q->d[k] = depuis[k];
    q->qui = e, q->fin = m + 400, q->depuis = depuis != nullptr;
}
/// D reçoit le départ voulu (quatre nombres) ; DEPUIS dit s'il y en a un.
inline bool permis(const uint8_t* p, float* d, bool& depuis) {
    const uint8_t* qui;
    __try { memcpy(&qui, p + 0x50, 8); } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, true; }
    const ULONGLONG m = GetTickCount64();
    for (const Permis& x : g_permis)
        if (x.qui == qui && x.fin >= m) {
            if ((depuis = x.depuis)) for (int k = 0; k < 3; k++) d[k] = x.d[k];
            return true;
        }
    return false;
}
/// Change le départ de cette balle-là ; rend celui que le jeu avait mis.
inline bool partir(uint8_t* p, const float* d, const float*& avant) {
    __try { memcpy(&avant, p + 0x70, 8), memcpy(p + 0x70, &d, 8); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline void rendreDepart(uint8_t* p, const float* avant) {
    __try { memcpy(p + 0x70, &avant, 8); } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
constexpr float PORTEE = 120;
constexpr uint8_t BALLE = 2;

inline bool lire(const uint8_t* arme, const uint8_t* p, uint32_t genre, Tir& t) {
    __try {
        auto ptr = [](const uint8_t* o, size_t ou) { const uint8_t* r; memcpy(&r, o + ou, 8); return r; };
        t.qui = ptr(p, 0x50);
        if (!t.qui || t.qui[0x30] != 3) return false;  // un personnage
        if (!genre) memcpy(&genre, ptr(ptr(ptr(arme, 0x28), 0x28), 0x10) + 0x28, 4);
        t.genre = uint8_t(genre);
        const uint8_t *m = ptr(p, 0x68), *a = ptr(p, 0x70), *b = ptr(p, 0x78);
        if (!a && !m) return false;
        memcpy(t.a, a ? a : m + 0x30, 12);
        if (b) memcpy(t.b, b, 12);
        else if (m)
            for (int k = 0; k < 3; k++) t.b[k] = t.a[k] + PORTEE * reinterpret_cast<const float*>(m)[k];
        else return false;
        for (int k = 0; k < 3; k++) if (!std::isfinite(t.a[k]) || !std::isfinite(t.b[k])) return false;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline uint32_t __fastcall passe(uint8_t* arme, uint8_t* p, void* c, uint32_t genre) {
    g_dedans++;
    alignas(16) float d[4]{};
    bool depuis = false;
    if (g_barrage && !permis(p, d, depuis)) return g_retenus++, g_dedans--, 0;
    const float* avant = nullptr;
    depuis = depuis && partir(p, d, avant);
    Tir t{};
    const bool garder = g_ecoute && lire(arme, p, genre, t);
    const uint32_t r = g_vraie(arme, p, c, genre);
    if (depuis) rendreDepart(p, avant);
    if (garder && r & 0xFF) {
        std::lock_guard<std::mutex> l(g_verrou);
        if (g_neufs.size() < 256) g_neufs.push_back(t);
    }
    g_dedans--;
    return r;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("41 56 56 57 53 48 81 EC 38 02 00 00 4C 8D 74 24 20 4C 89 C7 49 89 D0 44 89 CE 48 89 CB 4C 89 F2 E8 ? ? ? ? 48 89 D9 4C 89 F2 49 89 F8 41 89 F1 E8", &n));
    if (n != 1 || !g_cible) return false;
    g_vraie = reinterpret_cast<Tirer>(g_cible);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&passe);
    auto vraie = reinterpret_cast<void**>(&g_vraie);
    g_crochet = vh::hookInstall(m, g_cible, detour, vraie, nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_cible, detour, vraie, g_reprise)) g_crochet = squelette::REPRIS;
    if (g_crochet <= 0) g_vraie = reinterpret_cast<Tirer>(g_cible);
    return g_crochet > 0;
}
inline bool decrocher() {
    g_ecoute = g_barrage = false;
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
inline void ecouter(bool oui) {
    std::lock_guard<std::mutex> l(g_verrou);
    g_neufs.clear(), g_ecoute = oui && g_crochet > 0;
}
inline void recolter(std::vector<Tir>& v) {
    v.clear();
    std::lock_guard<std::mutex> l(g_verrou);
    v.swap(g_neufs);
}
/// Ce qu'un tir de a vers b touche en premier. Seulement depuis le script.
inline bool toucher(const Vec& a, const Vec& b, const Entite& sauf, Vec& ou, Entite& quoi, int genres = 511) {
    const int h = vh::appel<int>(jeu::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE, a, b, genres, sauf, 7);
    if (!h) return false;
    alignas(16) uint64_t touche[2]{}, p[4]{}, n[4]{}, e[4]{};
    if (vh::appel<int>(jeu::GET_SHAPE_TEST_RESULT, h, static_cast<void*>(touche), static_cast<void*>(p), static_cast<void*>(n), static_cast<void*>(e), false) != 2 || !(touche[0] & 0xFF)) return false;
    memcpy(&ou, p, 12);
    memcpy(&quoi, e, sizeof quoi);
    return std::isfinite(ou.x) && std::isfinite(ou.y) && std::isfinite(ou.z);
}
}  // namespace tirs
