// L'ambiance choisie au montage : l'heure, la météo et les effets du mode photo.
//
// La page dit ce que veut le morceau en cours, en temps de la prise ; le lecteur l'applique à chaque passage.
// Les effets sont ceux du jeu lui-même (les « piles » de son mode photo), désignés par l'empreinte de leur nom. Plusieurs se superposent.
// Un réglage à deux sens (sombre ou clair) a deux couches, chacune avec sa force.
#pragma once
#include "hud.h"
#include "vicehook.h"

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace ambiance {
/// L'heure : à l'instant REF de la prise il est H:MN, puis elle avance comme pendant l'enregistrement, ou reste figée.
struct Monde { bool heure = false, fige = false; float ref = 0; int h = 0, mn = 0; uint32_t meteo = 0; float neige = 0, flocons = 0; };
/// De DE à A (temps de la prise), avec une entrée et une sortie progressives. FORCE de -1 à 1.
/// Genre : 's' une force, 'd' deux sens, 'c' le choix d'une couche sur trois.
struct Effet { uint32_t pile; char genre; int couche; float de, a, force, entree, sortie; };

inline std::mutex g_verrou;
inline Monde g_monde;
inline std::vector<Effet> g_effets;
inline int g_version = 0;

/// « monde » seul : comme pendant l'enregistrement. « monde <ref> <h> <mn> <fige 0|1> <météo> » ; h à -1 : l'heure de la prise ;
/// météo : son empreinte en hexadécimal, 0 : celle de la prise. Puis, s'il neige, « <au sol> <dans l'air> », de 0 à 1.
inline void lireMonde(const std::string& a) {
    Monde m;
    int fige = 0;
    unsigned meteo = 0;
    if (sscanf_s(a.c_str(), "%f %d %d %d %x %f %f", &m.ref, &m.h, &m.mn, &fige, &meteo, &m.neige, &m.flocons) >= 5 && std::isfinite(m.neige + m.flocons)) {
        m.heure = m.h >= 0 && m.h < 24 && m.mn >= 0 && m.mn < 60 && std::isfinite(m.ref), m.fige = fige != 0, m.meteo = meteo;
        m.neige = std::clamp(m.neige, 0.f, 1.f), m.flocons = std::clamp(m.flocons, 0.f, 1.f);
    } else m = {};
    std::lock_guard<std::mutex> g(g_verrou);
    g_monde = m, g_version++;
}
/// « effets <pile>,<genre>,<couche>,<de>,<a>,<force>,<entrée>,<sortie>;… » ; vide : aucun.
inline void lireEffets(const std::string& a) {
    std::vector<Effet> v;
    for (size_t i = 0; i < a.size() && v.size() < 64;) {
        const size_t f = std::min(a.find(';', i), a.size());
        const std::string l = a.substr(i, f - i);
        i = f + 1;
        unsigned pile = 0;
        Effet e{};
        if (sscanf_s(l.c_str(), "%x,%c,%d,%f,%f,%f,%f,%f", &pile, &e.genre, 1u, &e.couche, &e.de, &e.a, &e.force, &e.entree, &e.sortie) != 8) continue;
        if (!pile || !std::isfinite(e.de + e.a + e.force + e.entree + e.sortie) || e.couche < 0 || e.couche > 2) continue;
        e.pile = pile, e.force = std::clamp(e.force, -1.f, 1.f);
        v.push_back(e);
    }
    std::lock_guard<std::mutex> g(g_verrou);
    g_effets = std::move(v);
}
inline void oublier() {
    std::lock_guard<std::mutex> g(g_verrou);
    g_monde = {}, g_effets.clear(), g_version++;
}

/// Ce que vaut l'effet à l'instant T : sa force, adoucie à l'entrée et à la sortie.
inline float valeur(const Effet& e, float t) {
    float k = 1;
    if (e.entree > 0.001f) k = std::min(k, (t - e.de) / e.entree);
    if (e.sortie > 0.001f) k = std::min(k, (e.a - t) / e.sortie);
    k = std::clamp(k, 0.f, 1.f);
    return e.force * k * k * (3 - 2 * k);
}

/// Le jeu pose sur toute l'image un filtre dégradé, comme devant un objectif : le haut multiplié par 0,1 à 0,2, le milieu par 0,75, le bas par 1,1 à 1,3. Le haut
/// de l'écran en était noir, dans l'éditeur et dans les vidéos. Éditeur ouvert, les trois valent la même chose : l'image garde sa clarté, sans bords sombres.
/// Changer les valeurs (timecycleVarSet) ne suffit pas : le jeu les réécrit, et une image sur dix gardait la bande noire, qui clignotait. On change donc l'endroit où
/// les lisent les deux seules instructions qui les envoient à la carte graphique : une page à nous, assez près du jeu pour qu'elles l'atteignent.
///   vmovaps xmm0,[milieu bas] ; vunpcklpd xmm1,xmm0,[haut milieu] ; ...  ->  { haut, milieu, bas }
struct Degrade {
    static constexpr uint32_t MILIEU = 0x71dff9d7, BAS = 0x6f81e32e;
    uint8_t* code = nullptr;
    float* nous = nullptr;     // [3] haut, [4] milieu, [5] bas : le jeu lit « milieu » et la suite d'un bloc, à une adresse ronde
    const float* siens = nullptr;  // les siens, dans le même ordre
    float haut = -1;           // le dernier lu, pour le journal
    int32_t vrais[2]{}, notres[2]{};
    std::atomic<int> etat{-1};  // -1 pas cherché, 0 introuvable, 1 trouvé
    bool pose = false;
    /// Hors du fil du jeu : la recherche est longue.
    void chercher() {
        etat = 0;
        if (!vh::patternFind || !vh::memRead) return;
        int n = 0;
        auto p = static_cast<uint8_t*>(vh::patternFind("C5 F8 28 05 ? ? ? ? C5 F9 14 0D ? ? ? ? C5 F0 C6 C0 D2 C4 E3 79 21 05 ? ? ? ? 30 C5 FA 10 0D ? ? ? ? C5 F8 29 86 40 03 00 00", &n));
        // Les deux adresses partent de la fin de leur instruction, huit octets plus loin pour la seconde ; et « haut » est rangé juste avant « milieu ».
        if (!p || n != 1 || !vh::memRead(p + 4, &vrais[0], 4) || !vh::memRead(p + 12, &vrais[1], 4) || vrais[1] != vrais[0] - 12) return;
        for (uintptr_t a = (uintptr_t(p) & ~uintptr_t(0xFFFF)) - 0x10000, k = 0; !nous && k < 0x7000; k++, a -= 0x10000)
            nous = static_cast<float*>(VirtualAlloc(reinterpret_cast<void*>(a), 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!nous) return;
        std::fill(nous, nous + 8, 0.9f);
        const int64_t d = reinterpret_cast<uint8_t*>(nous) - p;
        notres[0] = int32_t(d + 16 - 8), notres[1] = int32_t(d + 12 - 16);
        siens = reinterpret_cast<const float*>(p + 16 + vrais[1]);
        code = p, etat = 1;
    }
    void suivre(bool oui) {
        if (etat != 1) return;
        float m = 0, b = 0;
        if (oui && vh::timecycleVarGet && vh::timecycleVarGet(MILIEU, &m) && vh::timecycleVarGet(BAS, &b) && m > 0.05f && b > 0.05f && m < 20 && b < 20) {
            // Certains temps (tempête au soleil) n'ont pas de bande noire : aplati quand même, leur ciel devenait plus sombre qu'en direct. On n'aplatit
            // que dans la mesure où le haut est plus sombre que le milieu.
            float h = 0;
            if (!vh::memRead(siens, &h, 4) || !(h >= 0) || h > 20) h = 0;
            haut = h;
            float k = std::clamp((h / m - 0.45f) / 0.35f, 0.f, 1.f);
            k = k * k * (3 - 2 * k);
            const float plat = std::sqrt(m * b);
            nous[3] = plat + (h - plat) * k, nous[4] = plat + (m - plat) * k, nous[5] = plat + (b - plat) * k;
        }
        if (oui == pose) return;
        DWORD p = 0;
        if (!VirtualProtect(code, 16, PAGE_EXECUTE_READWRITE, &p)) return void(etat = 0);
        const int32_t* v = oui ? notres : vrais;
        for (int i = 0; i < 2; i++) *reinterpret_cast<volatile int32_t*>(code + 4 + 8 * i) = v[i];  // d'un bloc : l'instruction lit l'une ou l'autre adresse, jamais un mélange
        VirtualProtect(code, 16, p, &p), FlushInstructionCache(GetCurrentProcess(), code, 16);
        pose = oui;
    }
};
inline Degrade g_degrade;
/// L'œil du jeu met huit secondes à s'habituer à une autre lumière. Après un saut ou une autre heure, il s'y fait aussitôt,
/// comme à une coupe dans ses cinématiques (la seule variable de son réglage « CS_EXP_ADAPTATION »).
struct Oeil {
    static constexpr uint32_t VITESSE = 0xae98c911;
    ULONGLONG jusque = 0;
    bool vif = false;
    void surprendre(int ms = 1200) { jusque = std::max<ULONGLONG>(jusque, GetTickCount64() + ms); }
    float mise = 0;
    /// ARRET : le temps du jeu est presque arrêté, et l'œil avec lui : il lui faut mille fois plus de vitesse pour s'y faire quand même.
    void suivre(bool arret = false) {
        const bool v = GetTickCount64() < jusque;
        const float x = arret ? 300000.0f : 300.0f;
        if ((v == vif && (!v || x == mise)) || !vh::timecycleVarSet || !vh::timecycleVarClear) return;
        vif = v, mise = x;
        if (v) vh::timecycleVarSet(VITESSE, x);
        else vh::timecycleVarClear(VITESSE);
    }
    static constexpr uint32_t MINI = 0xeaea376d, MAXI = 0x7987a432;  // postfx_exposure_min et postfx_exposure_max
    float tenue = 1000;
    /// Pendant un flash, il ne s'habitue pas : la nuit serait noire autour, et l'image changerait pendant des secondes. OUI : tenu près de
    /// NATUREL, son réglage ordinaire à cette heure ; sans marge la nuit, de plus en plus libre quand le jour se lève.
    void tenir(bool oui, float naturel) {
        const float x = oui && naturel > -10 ? naturel - 1 : 1000;
        if (std::fabs(x - tenue) < 0.02f || !vh::timecycleVarSet || !vh::timecycleVarClear) return;
        tenue = x;
        if (x == 1000) return void((vh::timecycleVarClear(MINI), vh::timecycleVarClear(MAXI)));
        const float marge = std::max(0.f, -1 - naturel) / 3;
        vh::timecycleVarSet(MINI, x - marge), vh::timecycleVarSet(MAXI, x + marge);
    }
    void laisser() { jusque = 0, suivre(), tenir(false, 0); }
};

/// Les effets posés dans le jeu. Seulement depuis le script.
struct Poseur {
    struct Pose { char genre; float v[3]; };
    std::unordered_map<uint32_t, Pose> la;
    long poses = 0;

    static void oter(uint32_t pile) { vh::appel(jeu::ANIMPOSTFX_STOP, int(pile)); }
    void appliquer(float t, float bord) {
        std::unordered_map<uint32_t, Pose> veut;
        {
            std::lock_guard<std::mutex> g(g_verrou);
            for (const Effet& e : g_effets) {
                if (t < e.de - bord || t >= e.a - bord) continue;
                const float x = valeur(e, t);
                Pose p{e.genre, {0, 0, 0}};
                if (e.genre == 'd') p.v[x < 0 ? 0 : 1] = std::fabs(x);
                else p.v[e.genre == 'c' ? e.couche : 0] = std::fabs(x);
                if (auto it = veut.find(e.pile); it != veut.end() && e.genre == 'c')  // deux couleurs gardées à la fois
                    for (int i = 0; i < 3; i++) p.v[i] = std::max(p.v[i], it->second.v[i]);
                veut[e.pile] = p;  // sinon, du même deux fois, le dernier l'emporte
            }
        }
        for (auto it = la.begin(); it != la.end();)
            if (!veut.count(it->first)) oter(it->first), it = la.erase(it);
            else ++it;
        for (const auto& [pile, p] : veut) {
            auto it = la.find(pile);
            const bool neuf = it == la.end();
            if (neuf) {
                hud::Nous n;
                vh::appel(jeu::ANIMPOSTFX_PLAY, pile), poses++;
            }
            const int n = p.genre == 'd' ? 2 : p.genre == 'c' ? 3 : 0;
            for (int i = 0; i < n; i++)
                if (neuf || std::fabs(it->second.v[i] - p.v[i]) > 0.002f) vh::appel(jeu::ANIMPOSTFX_SET_POTENCY, int(pile), i, p.v[i]);
            if (!n && (neuf || std::fabs(it->second.v[0] - p.v[0]) > 0.002f)) vh::appel(jeu::ANIMPOSTFX_SET_STRENGTH, int(pile), p.v[0]);
            la[pile] = p;
        }
    }
    void tout() {
        for (const auto& x : la) oter(x.first);
        la.clear();
    }
};
}  // namespace ambiance
