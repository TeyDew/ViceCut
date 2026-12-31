// Les vitres des véhicules : baissées, fissurées, trouées.
//
// Une vitre touchée ne disparaît pas : le jeu en fait un carreau étoilé, où chaque nouveau coup ouvre ou agrandit un trou. Toute la voiture passe par une
// fonction pour les chocs (balles, coups, tôle qui plie) et une pour les explosions, appelées une fois par coup. On écoute les deux, tout le temps : une
// voiture déjà touchée quand l'enregistrement commence a aussi son histoire. À la relecture, la copie reçoit les mêmes coups au même instant, au même
// endroit d'elle, par les mêmes fonctions.
//
// Un choc fait 0xD0 octets : +0 la place, +0x10 la même dans le repère de la voiture, +0x20 la normale, +0x40 la direction, +0x50 d'où il part, +0x70 le
// coupable, +0x74 la voiture, +0x80 sa physique, +0x84 la pièce touchée, +0x98 la force, +0xC8 combien de coups le jeu y a additionnés.
// Une explosion en fait 0x20 : +0 la place, +0x10 la voiture, +0x14 le rayon, le reste tel quel.
#pragma once
#include "scratches.h"
#include "hooks.h"
#include "bodywork.h"
#include "vfx.h"

#include <atomic>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace vitres {
constexpr uint32_t CHOC = 0xD0, EXPLOSION = 0x20, PERSONNE = 0x1FFFF, NOMBRE = 12;
constexpr size_t MAX_COUPS = 160, MAX_VOITURES = 256;
/// Tel qu'il va dans la prise : ses places et ses directions sont dans le repère de la voiture.
struct Coup {
    uint8_t genre = 0;  // 0 un choc, 1 une explosion
    uint8_t o[CHOC]{};
    uint32_t taille() const { return genre ? EXPLOSION : CHOC; }
};
/// Un bit par vitre, dans l'ordre des fonctions du jeu (IS_VEHICLE_WINDOW_INTACT…).
struct Etat {
    uint16_t baissees = 0, touchees = 0, absentes = 0;
    bool operator==(const Etat& o) const { return baissees == o.baissees && touchees == o.touchees && absentes == o.absentes; }
};
#pragma pack(push, 1)
struct BlocEtat { uint32_t id; Etat e; };
#pragma pack(pop)

using Recevoir = void(__fastcall*)(uint8_t*);
using Avancer = void(__fastcall*)();
using Baisser = void(__fastcall*)(uint8_t*, uint32_t, uint32_t, uint32_t);
inline Recevoir g_choc, g_explosion;
inline Avancer g_avancer;
inline Baisser g_baisser;
struct Prise { uint8_t* cible = nullptr; void* detour = nullptr; void** vraie = nullptr; int crochet = 0; relais::Reprise reprise; };
inline Prise g_prises[3];
inline volatile uint8_t* g_verrouJeu;  // à 1 : quelqu'un taille des éclats dans la mémoire de l'image, et le suivant n'en a pas
inline uint8_t* g_genres;  // les réserves d'entités, par genre
inline int g_etat = -1;    // -1 pas encore cherchées, 0 introuvables, 1 prêtes
inline std::atomic<int> g_dedans{0};
inline std::atomic<bool> g_barrage{false};  // un clip est ouvert : seuls comptent les coups de la prise
inline std::atomic<long> g_fautes{0}, g_entendus{0}, g_retenus{0}, g_rendus{0};

struct Histoire { std::vector<Coup> coups; uint32_t serie = 0; };  // SERIE change quand la voiture a été réparée
struct Demande { uint32_t qui = PERSONNE; Coup c; bool vieux = false; };  // VIEUX : reçu bien avant l'instant montré, ses éclats sont déjà par terre
inline std::mutex g_verrou;
inline std::unordered_map<uint32_t, Histoire> g_histoires;  // par numéro de voiture
inline std::deque<Demande> g_demandes;
struct Servie { uint32_t qui = PERSONNE; long image = -10; };
inline Servie g_servies[32];  // les dernières voitures servies, et à quelle image
inline long g_images = 0;
inline uint32_t g_series = 0;

template <class T> inline T lireA(const uint8_t* p) { T v; memcpy(&v, p, sizeof v); return v; }
inline float* vecteur(uint8_t* o, size_t ou) { return reinterpret_cast<float*>(o + ou); }

/// L'entité de ce numéro, nulle si elle n'est plus. Sous garde.
inline uint8_t* entite(uint32_t q) {
    const uint32_t i = q & PERSONNE;
    if (i == PERSONNE || !g_genres) return nullptr;
    const uint8_t* r = lireA<const uint8_t*>(g_genres + 8 * size_t(q >> 17 & 31));
    if (!r) return nullptr;
    const uint32_t marque = lireA<uint32_t>(lireA<const uint8_t*>(r + 0x28) + 4 * size_t(i)), vivante = lireA<uint32_t>(r + 0x30);
    if ((marque >> 17 & 0x3FF) != q >> 22 || (marque & vivante) != vivante) return nullptr;
    uint8_t* b = lireA<uint8_t*>(r);
    return b ? b + size_t(i) * lireA<uint32_t>(r + 8) : nullptr;
}
/// La fiche RANG d'une voiture. Sous garde.
inline uint8_t* fiche(uint32_t q, size_t rang, uint64_t taille) {
    if (rayures::g_etatUsure != 1 || (q & 0x3E0000) != 0x40000) return nullptr;
    const uint16_t i = lireA<uint16_t>(lireA<uint8_t*>(rayures::g_rangs) + 2 * (size_t(q & PERSONNE) * lireA<uint32_t>(rayures::g_pasRangs) + rang));
    const uint8_t* r = lireA<uint8_t*>(rayures::g_reserves);
    if (i == 0xFFFF || !r || lireA<uint64_t>(r + 16 * rang + 8) != taille) return nullptr;
    uint8_t* b = lireA<uint8_t*>(r + 16 * rang);
    return b ? b + size_t(i) * taille : nullptr;
}
/// L'os de chaque vitre : 51 et 52 le pare-brise et la lunette, 53 à 5C les autres.
constexpr uint8_t os[NOMBRE]{0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x51, 0x52, 0x59, 0x5A, 0x5B, 0x5C};
inline bool etatSansGarde(uint32_t q, Etat& e) {
    const uint8_t *v = fiche(q, 15, 0x560), *c = fiche(q, 1, 0x5E0);
    if (!v || !c) return false;
    const uint8_t* touches = lireA<const uint8_t*>(c + 0x128);
    Etat r;
    for (uint32_t k = 0; k < NOMBRE; k++) {
        const int piece = lireA<int>(v + 0x4F0 + 4 * size_t(os[k] - 0x51));
        if (piece == -2) return false;  // le jeu va la rechercher
        if (piece < 0) { r.absentes |= uint16_t(1 << k); continue; }
        if (os[k] >= 0x53 && v[0x51E - os[k]]) r.baissees |= uint16_t(1 << k);
        if (touches && piece < 512 && touches[piece >> 3] >> (piece & 7) & 1) r.touchees |= uint16_t(1 << k);
    }
    e = r;
    return true;
}
/// Fil du script. Faux si rien ne se lit.
inline bool etat(const Entite& e, Etat& r) {
    __try {
        const uint8_t* p = g_etat == 1 && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        return p && p[0x30] == 2 && etatSansGarde(lireA<uint32_t>(p + 0x9C), r);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}

/// Un vecteur du monde dans le repère de la voiture, et retour. PLACE : un point plutôt qu'une direction.
inline void versVoiture(const uint8_t* e, float* v, bool place_) {
    const float* m = reinterpret_cast<const float*>(e + 0x40);
    float d[3]{v[0], v[1], v[2]};
    if (place_) for (int k = 0; k < 3; k++) d[k] -= m[12 + k] + 32.f * (k < 2 ? lireA<int16_t>(e + 0x7C + 2 * size_t(k)) : 0);
    for (int i = 0; i < 3; i++) v[i] = d[0] * m[i * 4] + d[1] * m[i * 4 + 1] + d[2] * m[i * 4 + 2];
}
inline void versMonde(const uint8_t* e, float* v, bool place_) {
    const float* m = reinterpret_cast<const float*>(e + 0x40);
    const float d[3]{v[0], v[1], v[2]};
    for (int k = 0; k < 3; k++) {
        v[k] = d[0] * m[k] + d[1] * m[4 + k] + d[2] * m[8 + k];
        if (place_) v[k] += m[12 + k] + 32.f * (k < 2 ? lireA<int16_t>(e + 0x7C + 2 * size_t(k)) : 0);
    }
}
inline bool copier(const uint8_t* p, uint8_t genre, uint32_t& qui, Coup& c, bool& neuve) {
    __try {
        c.genre = genre;
        memcpy(c.o, p, c.taille());
        qui = lireA<uint32_t>(p + (genre ? 0x10 : 0x74));
        const uint8_t* e = (qui & 0x3E0000) == 0x40000 ? entite(qui) : nullptr;
        if (!e) return false;
        if (genre) versVoiture(e, vecteur(c.o, 0), true);
        else {
            // Le jeu additionne les coups d'une même image, et fait la moyenne en les recevant : elle est faite ici.
            if (const uint8_t n = c.o[0xC8]; n >= 2)
                for (size_t ou : {0x00, 0x10, 0x20, 0x40}) for (int k = 0; k < 3; k++) vecteur(c.o, ou)[k] /= n;
            c.o[0xC8] = 1;
            memset(c.o + 0xC9, 0, 7);
            versVoiture(e, vecteur(c.o, 0), true), versVoiture(e, vecteur(c.o, 0x50), true), versVoiture(e, vecteur(c.o, 0x20), false), versVoiture(e, vecteur(c.o, 0x40), false);
        }
        for (size_t ou : {0x00, 0x20, 0x40}) if (!genre || !ou) for (int k = 0; k < 3; k++) if (!std::isfinite(vecteur(c.o, ou)[k])) return false;
        Etat t;
        neuve = etatSansGarde(qui, t) && !t.touchees;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline void garder(const uint8_t* p, uint8_t genre) {
    Coup c;
    uint32_t qui;
    bool neuve = false;
    if (!copier(p, genre, qui, c, neuve)) return;
    std::lock_guard<std::mutex> l(g_verrou);
    if (g_histoires.size() >= MAX_VOITURES && !g_histoires.count(qui)) g_histoires.erase(g_histoires.begin());
    Histoire& h = g_histoires[qui];
    if (neuve || !h.serie) h.coups.clear(), h.serie = ++g_series;  // réparée depuis, ou jamais vue
    if (h.coups.size() < MAX_COUPS) h.coups.push_back(c);
    g_entendus++;
}
inline void refuser(uint8_t* p, uint8_t genre) {
    __try { *reinterpret_cast<uint32_t*>(p + (genre ? 0x10 : 0x74)) = PERSONNE; } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
inline void __fastcall passeChoc(uint8_t* p) {
    g_dedans++;
    if (g_barrage) refuser(p, 0), g_retenus++;
    else garder(p, 0), g_choc(p);
    g_dedans--;
}
inline void __fastcall passeExplosion(uint8_t* p) {
    g_dedans++;
    if (g_barrage) refuser(p, 1), g_retenus++;
    else garder(p, 1), g_explosion(p);
    g_dedans--;
}
/// Sous garde. La voiture QUI reçoit ce coup : tout y est remis à sa place et à son nom.
inline void donner(uint32_t qui, const Coup& c) {
    uint8_t* e = entite(qui);
    if (!e) return;
    alignas(32) uint8_t o[CHOC];
    memcpy(o, c.o, CHOC);
    versMonde(e, vecteur(o, 0), true);
    if (c.genre) {
        memcpy(o + 0x10, &qui, 4);
        g_explosion(o);
    } else {
        versMonde(e, vecteur(o, 0x50), true), versMonde(e, vecteur(o, 0x20), false), versMonde(e, vecteur(o, 0x40), false);
        const uint8_t* physique = tole::g_etat == 1 ? tole::g_versX(e) : nullptr;
        if (!physique) return;
        memcpy(o + 0x74, &qui, 4), memcpy(o + 0x80, physique + 0x10, 4);
        const uint32_t personne = PERSONNE;
        memcpy(o + 0x70, &personne, 4), memcpy(o + 0x78, &personne, 4);
        g_choc(o);
    }
    g_rendus++;
}
inline std::atomic<uint64_t> g_fauteOu{0}, g_fauteQuoi{0};
inline int noterFaute(const EXCEPTION_POINTERS* x) {
    g_fauteOu = uint64_t(x->ExceptionRecord->ExceptionAddress), g_fauteQuoi = x->ExceptionRecord->NumberParameters > 1 ? x->ExceptionRecord->ExceptionInformation[1] : 0;
    return g_fautes++, EXCEPTION_EXECUTE_HANDLER;
}
inline void donnerGarde(uint32_t qui, const Coup& c) {
    __try { donner(qui, c); } __except (noterFaute(GetExceptionInformation())) {
        *g_verrouJeu = 0;  // resté fermé, il ferait tomber le jeu à la vitre suivante ; il était ouvert avant nous
    }
}
/// Le jeu fait avancer ses vitres : c'est là, sur son fil, que la copie reçoit ses coups. Pas plus tôt : la mémoire où il taille les éclats ne lui est prêtée
/// qu'à cette étape de l'image. Et quatre par image, comme lui : elle n'a la place que de 4096 triangles.
inline void __fastcall passeAvancer() {
    g_dedans++;
    Demande miennes[4];
    size_t n = 0;
    if (!*g_verrouJeu && g_fautes < 8) {
        std::lock_guard<std::mutex> l(g_verrou);
        // Une même voiture n'en reçoit qu'un toutes les deux images : de deux coups donnés ensemble, le second perdait souvent son étoile.
        const long image = ++g_images;
        for (size_t i = 0; n < 4 && i < g_demandes.size() && i < 64;) {
            const uint32_t qui = g_demandes[i].qui;
            const auto dernier = std::find_if(std::begin(g_servies), std::end(g_servies), [&](const Servie& s) { return s.qui == qui; });
            if (dernier != std::end(g_servies) && image - dernier->image < 2) { i++; continue; }
            if (dernier != std::end(g_servies)) dernier->image = image;
            else *std::min_element(std::begin(g_servies), std::end(g_servies), [](const Servie& x, const Servie& y) { return x.image < y.image; }) = {qui, image};
            miennes[n++] = g_demandes[i];
            g_demandes.erase(g_demandes.begin() + ptrdiff_t(i));
        }
    }
    for (size_t i = 0; i < n; i++) {
        if (miennes[i].vieux) vfx::g_sansEclats = 4;
        donnerGarde(miennes[i].qui, miennes[i].c);
    }
    if (!n && vfx::g_sansEclats > 0) vfx::g_sansEclats--;
    g_avancer();
    g_dedans--;
}
inline size_t enAttente() { std::lock_guard<std::mutex> l(g_verrou); return g_demandes.size(); }

inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    if (!vh::patternFind) return false;
    g_etat = 0;
    if (!rayures::fichesPretes() || !tole::pret()) return false;
    const auto seule = [](const char* motif) { int n = 0; auto p = static_cast<uint8_t*>(relais::chercher(motif, &n)); return n == 1 ? p : nullptr; };
    uint8_t* a = seule("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 68 C5 F8 29 7C 24 50 C5 F8 29 74 24 40 8B 05 ? ? ? ? FF C8 79 20 C5 F8 28 74 24 40");
    uint8_t* c = seule("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 58 C5 F8 29 74 24 40 8B 41 74 48 89 CE 48 89 C1 48 81 E1 FF FF 01 00 48 81 F9 FF FF 01 00 0F 84 ? ? ? ? BA 11 05 00 00 4C 8D 05");
    uint8_t* x = seule("41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC C8 00 00 00 8B 51 10 48 89 CE 48 89 D0 48 25 FF FF 01 00 48 3D FF FF 01 00 0F 84 ? ? ? ? B9 11 05 00 00 4C 8D 05");
    uint8_t* b = seule("56 57 53 48 83 EC 20 48 85 C9 74 4C 8B 89 9C 00 00 00 44 89 CE 44 89 C7 89 D3 E8 ? ? ? ? 48 85 C0 74 34 48 63 CF 48 8D 15 ? ? ? ? C5 E8 57 D2 40 84 F6 75 08");
    const uint8_t* m = seule("C5 F8 57 C0 C5 F8 29 81 D0 02 00 00 F0 44 0F B0 0D ? ? ? ? 40 0F 95 C5 75 07 48 8B 3D");
    if (!a || !c || !x || !m) return false;
    g_verrouJeu = const_cast<uint8_t*>(m) + 21 + lireA<int32_t>(m + 17);
    g_genres = c + 0x3F + lireA<int32_t>(c + 0x3B);
    g_avancer = reinterpret_cast<Avancer>(a), g_choc = reinterpret_cast<Recevoir>(c), g_explosion = reinterpret_cast<Recevoir>(x), g_baisser = reinterpret_cast<Baisser>(b);
    g_prises[0] = {a, reinterpret_cast<void*>(&passeAvancer), reinterpret_cast<void**>(&g_avancer)};
    g_prises[1] = {c, reinterpret_cast<void*>(&passeChoc), reinterpret_cast<void**>(&g_choc)};
    g_prises[2] = {x, reinterpret_cast<void*>(&passeExplosion), reinterpret_cast<void**>(&g_explosion)};
    return g_etat = 1, true;
}
inline bool accrochees() { return g_prises[0].crochet > 0 && g_prises[1].crochet > 0 && g_prises[2].crochet > 0; }
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (accrochees()) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    for (Prise& p : g_prises) {
        if (p.crochet > 0) continue;
        p.crochet = vh::hookInstall(m, p.cible, p.detour, p.vraie, nullptr, 0);
        if (p.crochet <= 0 && relais::reprendre(p.cible, p.detour, p.vraie, p.reprise)) p.crochet = squelette::REPRIS;
        if (p.crochet <= 0) *p.vraie = p.cible;
    }
    return accrochees();
}
inline bool decrocher() {
    g_barrage = false;
    for (Prise& p : g_prises) {
        if (p.crochet > 0 && !relais::rendre(p.reprise)) vh::hookRemove(p.crochet);
        p.crochet = 0;
    }
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
/// Les coups de cette voiture à partir du FAITS-ième. SERIE est celle d'avant ; changée, tout est à reprendre.
inline void nouveaux(uint32_t qui, uint32_t& serie, size_t& faits, std::vector<Coup>& v) {
    v.clear();
    std::lock_guard<std::mutex> l(g_verrou);
    const auto h = g_histoires.find(qui);
    if (h == g_histoires.end()) return;
    if (h->second.serie != serie) serie = h->second.serie, faits = 0;
    for (; faits < h->second.coups.size(); faits++) v.push_back(h->second.coups[faits]);
}
/// Ses coups demandés et pas encore reçus ne comptent plus ; PERSONNE : ceux de toutes.
inline void oublier(uint32_t qui) {
    std::lock_guard<std::mutex> l(g_verrou);
    g_demandes.erase(std::remove_if(g_demandes.begin(), g_demandes.end(), [&](const Demande& d) { return qui == PERSONNE || d.qui == qui; }), g_demandes.end());
}
inline void demander(uint32_t qui, const Coup& c, bool vieux = false) {
    std::lock_guard<std::mutex> l(g_verrou);
    if (g_demandes.size() < 4096) g_demandes.push_back({qui, c, vieux});
}
/// Baisse ou remonte une vitre ; D'UN COUP : sans la voir glisser. Fil du script.
inline bool baisser(const Entite& e, uint32_t k, bool oui, bool dUnCoup) {
    __try {
        uint8_t* p = g_etat == 1 && g_baisser && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        if (!p || p[0x30] != 2 || k >= NOMBRE) return false;
        g_baisser(p, !oui, k, dUnCoup);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
}  // namespace vitres
