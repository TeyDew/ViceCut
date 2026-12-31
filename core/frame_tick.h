// Être là à chaque image du jeu. ViceHook ne fait passer les scripts que lorsqu'un certain script du jeu appelle
// PLAYER_PED_ID : 16 à 40 fois par seconde quand le jeu en affiche 45 à 60. Tout ce qui doit être fluide (lire les places,
// les remettre, bouger la caméra) se fait donc ici, juste après que le jeu a fait tourner tous ses scripts.
//
// Le script de ViceHook passe à l'intérieur de cette fonction du jeu, sur le même fil : les deux ne se croisent jamais.
// Sans elle (autre version du jeu), le script fait tout lui-même, moins souvent.
#pragma once
#include "engine.h"
#include "hooks.h"

#include <atomic>

namespace rythme {
using TousFn = uint64_t(__fastcall*)(uint64_t);
inline TousFn g_vraie;
inline int g_crochet;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_images{0};
inline std::atomic<bool> g_arret{false};
inline void (*g_image)();          // ce qu'il y a à faire à chaque image
inline ULONGLONG g_vu;             // le dernier passage
constexpr int REPRIS = 1 << 30;    // le détour appartient à une ancienne copie du mod, on s'y est mis à sa place
inline relais::Reprise g_reprise;
inline const wchar_t* g_pourquoi = L"pas encore cherchée";  // ce qui manque quand le crochet n'est pas posé

inline uint64_t __fastcall passe(uint64_t a) {
    g_dedans++;
    const uint64_t r = g_vraie(a);
    g_images++, g_vu = GetTickCount64();
    if (g_image && !g_arret) g_image();
    g_dedans--;
    return r;
}
/// Depuis le script. Vrai quand le crochet est posé.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!vh::hookInstall || !vh::hookRemove || !vh::patternFind) return g_pourquoi = L"cette version de ViceHook ne pose pas de détour", false;
    int n = 0;
    void* p = relais::chercher("41 57 41 56 56 57 53 48 81 EC A0 00 00 00 89 CB E8 ? ? ? ? E8 ? ? ? ? 80 3D ? ? ? ? 01 C6 05 ? ? ? ? 00 "
                               "75 ? 48 8B 0D ? ? ? ? 44 0F B7 05", &n);
    if (!p || n != 1) return g_pourquoi = n > 1 ? L"plusieurs fonctions du jeu lui ressemblent" : L"la boucle des scripts du jeu est introuvable, autre version du jeu ?", false;
    const int id = vh::hookInstall(m, p, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), nullptr, 0);
    if (id > 0) return g_crochet = id, true;
    if (relais::reprendre(p, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), g_reprise)) return g_crochet = REPRIS, true;
    return g_pourquoi = L"la boucle des scripts du jeu est déjà prise par un autre mod ou une ancienne copie", false;
}
/// Vrai quand l'image s'occupe de tout ; faux : au script de le faire.
inline bool tient() { return g_crochet > 0 && g_vu && GetTickCount64() - g_vu < 1000; }
/// Une fois par passage du script. Vrai quand on ne peut plus compter sur le crochet : jamais posé, ou muet depuis longtemps. Une image qui dure ne suffit pas.
inline bool perdu() {
    static int sans;
    if (g_crochet <= 0) return true;
    sans = tient() ? 0 : sans + 1;
    if (sans < 30) return false;
    return g_pourquoi = L"le jeu n'appelle plus la boucle détournée", true;
}

/// Depuis un autre fil que celui du jeu, une fois le script fini : le script tourne à l'intérieur de `passe`.
inline bool decrocher() {
    if (g_crochet <= 0) return true;
    g_arret = true;
    if (!relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 400 && g_dedans; i++) Sleep(5);
    Sleep(50);  // le temps de sortir des dernières instructions, après le décompte
    return !g_dedans;
}
}  // namespace rythme

// Les fonctions du jeu appelées sans ViceHook, qui les refuse hors de son script. Seulement depuis `rythme::g_image`, et
// seulement celles qui ne regardent pas quel script les appelle.
namespace direct {
struct Contexte { uint64_t* args; uint64_t* ret; int32_t nArgs, nRet; };
using Fn = void(__fastcall*)(Contexte*);
inline bool g_ici;  // vrai pendant l'image (hors du script)

template <class T>
void pousser(uint64_t* c, int& n, const T& v) {
    if constexpr (std::is_same_v<T, bool>) c[n++] = v ? 1 : 0;
    else if constexpr (sizeof(T) <= 8) c[n] = 0, memcpy(&c[n++], &v, sizeof(T));
    else memcpy(&c[n], &v, 16), n += 2;
}
struct Fonction {
    uint64_t id;
    Fn f = nullptr;
    bool cherchee = false;
    explicit Fonction(uint64_t i) : id(i) {}
    bool trouver() {
        if (!cherchee) cherchee = true, f = reinterpret_cast<Fn>(moteur::fonction(id));
        return f != nullptr;
    }
    template <class R = void, class... A>
    R operator()(A... a) {
        if (!g_ici) return vh::appel<R>(id, a...);
        alignas(16) uint64_t c[24], r[16]{};
        int n = 0;
        (pousser(c, n, a), ...);
        Contexte x{c, r, n, 4};
        f(&x);
        if constexpr (!std::is_void_v<R>) {
            R o{};
            memcpy(&o, r, sizeof(R));
            return o;
        }
    }
};
inline Fonction poserPlace{jeu::SET_ENTITY_COORDS_NO_OFFSET}, poserRotation{jeu::SET_ENTITY_ROTATION}, camPlace{jeu::SET_CAM_COORD}, camRotation{jeu::SET_CAM_ROT},
    camChamp{jeu::SET_CAM_FOV}, vuePlace{jeu::GET_FINAL_RENDERED_CAM_COORD}, vueRotation{jeu::GET_FINAL_RENDERED_CAM_ROT}, vueChamp{jeu::GET_FINAL_RENDERED_CAM_FOV},
    minuterie{jeu::GET_GAME_TIMER}, oterTraces{jeu::REMOVE_DECALS_IN_RANGE};  // la dernière, cherchée par le lecteur quand il en a besoin
/// Le verrou que chacune de ces fonctions prend en entrant (« lea rdi, [verrou] ; mov rcx, rdi ; call ») et rend en sortant.
inline uint8_t* g_verrou;
inline void(__fastcall* g_rendre)(uint8_t*);
/// Après une faute au milieu de l'une d'elles : sans ça, tous les scripts du jeu attendraient pour toujours.
inline void rendreVerrou() {
    if (g_verrou && *reinterpret_cast<volatile int32_t*>(g_verrou + 0x10) > 0) g_rendre(g_verrou);
}
inline bool trouverVerrou(const uint8_t* f) {
    uint8_t c[128];
    if (!f || !vh::memRead || !vh::memRead(f, c, sizeof c)) return false;
    for (size_t i = 0; i + 16 < sizeof c; i++)
        if (!g_verrou && c[i] == 0x48 && c[i + 1] == 0x8D && c[i + 2] == 0x3D && c[i + 7] == 0x48 && c[i + 8] == 0x89 && c[i + 9] == 0xF9) {
            int32_t d;
            memcpy(&d, c + i + 3, 4);
            g_verrou = const_cast<uint8_t*>(f) + i + 7 + d;
        } else if (g_verrou && c[i] == 0x5F && c[i + 1] == 0x5E && c[i + 2] == 0xE9) {  // pop rdi ; pop rsi ; jmp rendre
            int32_t d;
            memcpy(&d, c + i + 3, 4);
            g_rendre = reinterpret_cast<void(__fastcall*)(uint8_t*)>(const_cast<uint8_t*>(f) + i + 7 + d);
            return true;
        }
    return false;
}
inline std::atomic<int> g_etat{-1};  // -1 pas cherchées, 0 absentes, 1 prêtes
/// Les trouve toutes : quelques dizaines de millisecondes, donc hors du fil du jeu.
inline void chercher();
inline bool toutes() {
    bool ok = true;
    for (Fonction* f : {&poserPlace, &poserRotation, &camPlace, &camRotation, &camChamp, &vuePlace, &vueRotation, &vueChamp, &minuterie}) ok &= f->trouver();
    return ok && trouverVerrou(reinterpret_cast<const uint8_t*>(poserRotation.f));
}
inline void chercher() { if (g_etat < 0) g_etat = toutes() ? 1 : 0; }
/// Au lancement, le code du jeu n'est pas encore tout en place : une recherche ratée ne dit rien, il faut la refaire.
inline std::atomic<bool> g_abandon{false};
inline bool rechercher() {
    if (g_etat != 0) return g_etat == 1;
    for (Fonction* f : {&poserPlace, &poserRotation, &camPlace, &camRotation, &camChamp, &vuePlace, &vueRotation, &vueChamp, &minuterie}) if (!f->f) f->cherchee = false;
    g_verrou = nullptr, g_rendre = nullptr;
    if (!toutes()) return false;
    g_etat = 1;
    return true;
}
}  // namespace direct
