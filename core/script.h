// Ce que ViceCut fait sur le fil des scripts du jeu, où les fonctions du jeu sont permises : ViceHook y fait tourner
// `principal` dans une fibre, une fois par image. Pour l'instant : la pause de l'éditeur, et le labo (essais en direct).
//
// Arrêt : `principal` se termine d'elle-même. ViceHook garde alors la fibre dans son propre code, plus rien du nôtre
// n'y tourne, et la copie du coeur peut être retirée.
#pragma once
#include "recorder.h"
#include "hud.h"
#include "lamp.h"
#include "headlights.h"
#include "focus.h"
#include "garage.h"
#include "call_watch.h"
#include "playback.h"
#include "engine.h"
#include "transforms.h"
#include "scratches.h"
#include "silhouette.h"
#include "studio.h"
#include "vfx.h"
#include "vicehook.h"

#include <fstream>
#include <map>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace script {
inline std::atomic<bool> arret{false}, demarre{false};
inline std::atomic<bool> pause{false};       // l'éditeur est ouvert : le monde ne bouge plus
inline std::atomic<float> vitesse{0.0f};     // vitesse du jeu pendant la pause
inline HANDLE fini;                          // posé quand `principal` est terminée
inline void (*journal)(const std::wstring&);

// ---------------------------------------------------------------- la pause
// Le jeu mille fois plus lent (une milliseconde par seconde), l'heure arrêtée, personne de nouveau : à l'œil, tout est
// figé, et ViceCut continue de tourner. La vraie pause du jeu (SET_GAME_PAUSED) ne convient pas : elle arrête tous les
// scripts, donc celui de ViceCut, qui ne peut plus ni rejouer une prise ni la lever.
// Le jeu garde la vitesse donnée : c'est à ViceCut de la remettre, et il insiste (jeu resté en pause après l'éditeur).
constexpr float VITESSE_PAUSE = 0.001f;
inline std::atomic<ULONGLONG> battement{0};    // dernier passage du script (GetTickCount64)
inline bool enPause;
inline int relances;  // passages où la vitesse normale est encore redonnée

inline void tenirPause() {
    const bool pause = (script::pause && !lecture::g_retour.actif) || couche::phase != couche::Rien;  // une piste s'ajoute : même monde vide et même heure, mais le temps coule
    if (pause) {
        const float va = float(vitesse) > 0 ? float(vitesse) : lecture::enMarche && !lecture::enPanne ? float(lecture::tempsVa) : lecture::g_l && lecture::g_l->enCuisson ? 1.0f : lecture::affiner ? 0.1f : VITESSE_PAUSE;
        if (!cadence::g_tenus) vh::appel(jeu::SET_TIME_SCALE, va);
        // Un saut dans le temps, à l'arrêt : le corps change de pose d'un coup et ses cheveux s'envolent. Ils ont un instant pour retomber avant d'être figés à leur tour.
        static float instant = -1;
        static bool marchait = false;
        static ULONGLONG figerA = 0;
        const bool marche = lecture::enMarche;
        if (const float t = lecture::g_l ? lecture::g_l->tv : -1; t != instant) { if (!marche && !marchait) figerA = GetTickCount64() + 1200; instant = t; }
        marchait = marche;
        meches::g_arret = va == VITESSE_PAUSE && !cadence::g_tenus, meches::g_editeur = true;
        cadence::calmer(meches::g_arret && GetTickCount64() >= figerA && !meches::eblouis(GetTickCount64()));
        for (uint64_t f : {jeu::SET_PED_DENSITY, jeu::SET_SCENARIO_PED_DENSITY, jeu::SET_AMBIENT_PED_DENSITY,
                           jeu::SET_PARKED_VEHICLE_DENSITY, jeu::SET_RANDOM_VEHICLE_DENSITY, jeu::SET_VEHICLE_DENSITY})
            vh::appel(f, 0.0f);
        if (!enPause) vh::appel(jeu::PAUSE_CLOCK, true, false);
        relances = 60;
    } else {
        cadence::calmer(false), meches::g_arret = false, meches::g_editeur = false;
        if (relances > 0) relances--, vh::appel(jeu::SET_TIME_SCALE, 1.0f);
        if (enPause) vh::appel(jeu::PAUSE_CLOCK, false, false);
    }
    enPause = pause;
}

// ---------------------------------------------------------------- le labo
// Un tuyau local (\\.\pipe\vicecut-labo-<numéro du processus du jeu>), ouvert seulement si le fichier « labo » est dans le dossier du mod. Une ligne
// par ordre, une ligne de réponse. Sert à essayer les fonctions du jeu sans recompiler.
struct Demande {
    std::string ligne, reponse;
    HANDLE pret = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    ~Demande() { CloseHandle(pret); }
};
inline std::atomic<long> tours{0};  // passages du script
inline std::mutex verrou;
inline std::deque<Demande*> file;

inline std::vector<lampe::Lampe> g_lampes;  // labo : allumées jusqu'à « lampe » seul

inline Entite moi() { return vh::appel<Entite>(jeu::PLAYER_PED_ID); }

inline std::string format(const char* f, ...) {
    char b[1024];
    va_list a;
    va_start(a, f);
    vsnprintf(b, sizeof b, f, a);
    va_end(a);
    return b;
}

inline std::string monde() {
    int p = vh::worldGetAll ? vh::worldGetAll(0, nullptr, 0) : -1, v = vh::worldGetAll ? vh::worldGetAll(1, nullptr, 0) : -1,
        o = vh::worldGetAll ? vh::worldGetAll(2, nullptr, 0) : -1;
    Vec m = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
    return format("personnes %d, vehicules %d, objets %d ; joueur %.1f %.1f %.1f ; heure %02d:%02d:%02d ; meteo %08x -> %08x ; minuterie %d",
                  p, v, o, m.x, m.y, m.z, vh::appel<int>(jeu::GET_CLOCK_HOURS), vh::appel<int>(jeu::GET_CLOCK_MINUTES),
                  vh::appel<int>(jeu::GET_CLOCK_SECONDS), vh::appel<uint32_t>(jeu::GET_PREV_WEATHER),
                  vh::appel<uint32_t>(jeu::GET_NEXT_WEATHER), vh::appel<int>(jeu::GET_GAME_TIMER));
}

/// « n <numéro> [arguments] » : moi = le joueur (2 cellules), v x y z = un vecteur, p = une réponse par adresse, 1.5 = un flottant, sinon un entier.
inline std::string native(std::istringstream& s) {
    std::string t;
    s >> t;
    uint64_t id = strtoull(t.c_str(), nullptr, 16);
    // Elle attend une adresse, pas une entité : trois appels de travers, et ViceHook la coupait à tout le monde jusqu'à la fin du jeu, relecture comprise.
    if (id == jeu::DELETE_ENTITY) return "non : « retirer <a> <b> »";
    hud::Nous nous;  // ce que demande le labo n'est pas retenu
    if (vh::nativeExists && !vh::nativeExists(id)) return "fonction inconnue";
    std::vector<uint64_t> c;
    alignas(16) static uint64_t sorties[6][4];
    int ns = 0;
    memset(sorties, 0, sizeof sorties);
    while (s >> t) {
        if (t == "moi") {
            Entite e = moi();
            c.push_back(e.a), c.push_back(e.b);
        } else if (t == "p" && ns < 6) {  // une réponse par adresse
            c.push_back(uint64_t(sorties[ns++]));
        } else if (t == "v") {
            float f[4]{};
            s >> f[0] >> f[1] >> f[2];
            uint64_t d[2];
            memcpy(d, f, 16);
            c.push_back(d[0]), c.push_back(d[1]);
        } else if (t == "true" || t == "false") {
            c.push_back(t == "true");
        } else if (t.find('.') != std::string::npos) {
            float f = strtof(t.c_str(), nullptr);
            uint32_t u;
            memcpy(&u, &f, 4);
            c.push_back(u);
        } else {
            c.push_back(t[0] == '-' ? uint64_t(strtoll(t.c_str(), nullptr, 0)) : strtoull(t.c_str(), nullptr, 0));
        }
    }
    vh::nativeInit(id);
    for (uint64_t x : c) vh::nativePush64(x);
    uint64_t* r = vh::nativeCall();
    float f[4];
    memcpy(f, r, 16);
    std::string o = format("%016llx %016llx %016llx | %g %g %g", r[0], r[1], r[2], f[0], f[1], f[2]);
    for (int i = 0; i < ns; i++) o += format(" | p%d %016llx %016llx", i, sorties[i][0], sorties[i][1]);
    return o;
}


/// Labo : l'écart entre l'os et la tôle de chaque panneau arraché, depuis la dernière demande.
static std::string ecartsTole() {
    std::string r;
    for (int i = 0; i < 512; i++) if (tole::g_ecarts[i] > 0) r += format(" %d:%.2f", i, double(tole::g_ecarts[i])), tole::g_ecarts[i] = 0;
    return r;
}
inline std::string executer(const std::string& l) {
    std::istringstream s(l);
    std::string o;
    s >> o;
    if (o == "n") return native(s);
    if (o == "monde") return monde();
    if (o == "creations") {
        std::string r = format("%d créations de véhicules par le jeu, %d vaines, détour %d ; comptes %s", int(version::g_appels), int(version::g_vains), version::g_crochet, population::chercher() && population::g_comptes ? "" : "introuvables");
        for (int k = 0; k < 10 && population::g_comptes; k++) r += format(" %ld", population::g_comptes[k]);
        return r;
    }
    if (o == "vent") {  // vent [<force> <x large> <y large> <x fine> <y fine>] : où en sont les rafales
        vent::Etat e;
        if (!vent::chercher() || !vent::lire(e)) return "vent introuvable";
        if (float f, a, b, c, d; s >> f >> a >> b >> c >> d) e.force = f, e.large[0] = a, e.large[1] = b, e.fine[0] = c, e.fine[1] = d, vent::poser(e);
        return format("force %.4f vers %.3f %.3f ; large %.2f %.2f ; fine %.2f %.2f ; remis %d", e.force, e.vers[0], e.vers[1], e.large[0], e.large[1], e.fine[0], e.fine[1], int(vent::g_mis));
    }
    if (o == "recompter") return population::chercher(), format("%d comptes refaits", population::recompter());
    if (o == "portee") {  // portee [<mètres> <pas de 60 à 100 m> <pas au-delà>] : jusqu'où une prise garde les gens et les objets, et une pose sur combien au loin
        if (float r; s >> r) prise::rayon = std::clamp(r, 20.f, 400.f);
        if (int a, b; s >> a >> b) prise::pasLoin = std::clamp(a, 1, 20), prise::pasTresLoin = std::clamp(b, 1, 20);
        return format("%.0f m, une pose sur %d puis %d", double(prise::rayon), prise::pasLoin, prise::pasTresLoin);
    }
    if (o == "feux") {  // feux <véhicule, deux nombres> [<1 phares + 2 pleins phares + 4 néons + 8 feux arrière…>|-1] : ses lumières allumées ; -1 : le jeu les reprend ; g<nom> <0|1> : un groupe
        uint64_t a = 0, b = 0;
        int veut = 0;
        uint32_t nom = 0;
        s >> a >> b;
        Entite e;
        memcpy(&e, &a, 8), memcpy(reinterpret_cast<uint8_t*>(&e) + 8, &b, 8);
        const bool la = feux::chercher();
        if (std::string x; la && s >> x && x == "refaire") return format("refaire %d, trouvée %p, faites %d, fautes %d", int(feux::refaire(e)), reinterpret_cast<void*>(feux::g_refaire), feux::g_refaits.load(), feux::g_fautes.load());
        else if (!x.empty() && x[0] == 'g') nom = uint32_t(strtoul(x.c_str() + 1, nullptr, 16)), s >> veut, feux::reglerGroupe(e, nom, veut);
        else if (!x.empty()) s = std::istringstream(x);
        const bool fait = la && !nom && s >> veut && (veut < 0 ? feux::lacher(e), true : feux::regler(e, veut));
        return format("cherchés %d (bits %u %u %u), réglé %d, groupes %llx, soit %d sur %d, fautes %d", int(la), feux::g_rang[0], feux::g_rang[1], feux::g_rang[2], int(fait), (unsigned long long)feux::groupes(e), feux::lire(e), feux::possede(e), feux::g_fautes.load()) + feux::brut(e);
    }
    if (o == "traces-avance") { int n = 1; s >> n; return pneus::g_avance = n, format("%d images d'avance", n); }
    if (o == "chute") {  // chute [<proche>] : la neige que l'on dessine
        if (float v; s >> v) chute::g_proche = v;
        return format("dessins %ld, ratées %ld, refus %d, profondeur vue %d, milieu %.7f soit %.2f m, lumière %.3f, toits %d connus, véhicules %u", long(chute::g_dessins), long(chute::g_ratees), int(chute::g_refus), int(chute::pret()), double(chute::g_milieu),
                      double(chute::g_proche / std::max(float(chute::g_milieu), 1e-9f)), double(chute::g_lumiere), lecture::g_l ? lecture::g_l->toitsConnus : 0, chute::g_combien);
    }
    if (o == "suie") {  // suie <genre> <x y z> : une marque de ce genre du clip ouvert, posée là
        int genre = 6;
        float p[3]{};
        s >> genre >> p[0] >> p[1] >> p[2];
        if (!lecture::g_l) return "pas de clip";
        int n = 0;
        for (const auto& x : lecture::g_l->P->impacts) {
            rayures::Marque m;
            memcpy(m.o, lecture::g_l->P->o.data() + x.ou, sizeof m.o);
            if (m.o[0x10] != genre || m.o[0x1C] || n >= 6) continue;
            const float q[3]{p[0] + 0.5f * float(n), p[1], p[2]};
            float w[3];
            memcpy(w, m.o + 0x50, 12);
            for (int k : {0x50, 0x90, 0xD0}) {
                float v[3];
                memcpy(v, m.o + k, 12);
                if (std::fabs(v[0] - w[0]) < 1) memcpy(m.o + k, q, 12);
            }
            rayures::poser(rayures::DECOR, m.o), n++;
        }
        return format("%d posées", n);
    }
    if (o == "corps") {  // corps <a> <b> : où sont le corps d'un personnage et sa saleté, pour les lire de dehors
        Entite e;
        if (!(s >> e.a >> e.b)) return "corps <a> <b>";
        if (!allure::pret() || !place::g_resoudre) return "pas encore prêt";
        const uint8_t* c = allure::corps(e);
        return format("corps %p saleté %p", static_cast<const void*>(c), c ? static_cast<const void*>(allure::crasseDe(c)) : nullptr);
    }
    if (o == "chrono") {  // chrono <numéro> <fois> [args comme n] : le prix d'une fonction du jeu
        std::string t;
        int fois = 100;
        s >> t >> fois;
        std::string reste;
        std::getline(s, reste);
        LARGE_INTEGER a, b, f;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
        for (int i = 0; i < fois; i++) {
            std::istringstream r(t + " " + reste);
            native(r);
        }
        QueryPerformanceCounter(&b);
        return format("%d appels : %.2f µs chacun", fois, double(b.QuadPart - a.QuadPart) * 1e6 / double(f.QuadPart) / (fois ? fois : 1));
    }
    if (o == "prix") {  // ce que coûtent les fonctions du jeu et la lecture directe, et l'écart entre les deux
        std::vector<Entite> t(4096);
        int n = 0;
        for (int g = 0; g < 3; g++) n += std::max(0, std::min(vh::worldGetAll(g, t.data() + n, 4096 - n), 4096 - n));
        LARGE_INTEGER f, x[5];
        QueryPerformanceFrequency(&f);
        const bool pret = place::pret(moi());
        if (!pret) {
            Vec p, r;
            const bool lu = place::g_resoudre && place::lireGarde(moi(), p, r);
            const Vec q = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false), u = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, moi(), 2);
            return format("pas prête : fonction %d (%s), lue %d ; %.3f %.3f %.3f / %.3f %.3f %.3f ; %.2f %.2f %.2f / %.2f %.2f %.2f", int(place::g_resoudre != nullptr),
                          moteur::nom(reinterpret_cast<void*>(place::g_resoudre)).c_str(), int(lu), p.x, p.y, p.z, q.x, q.y, q.z, r.x, r.y, r.z, u.x, u.y, u.z);
        }
        const int m = std::min(n, 400);
        std::vector<Vec> a(size_t(m) * 2), b(size_t(m) * 2);
        QueryPerformanceCounter(&x[0]);
        for (int i = 0; i < m; i++) a[size_t(i) * 2] = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, t[size_t(i)], false);
        QueryPerformanceCounter(&x[1]);
        for (int i = 0; i < m; i++) a[size_t(i) * 2 + 1] = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, t[size_t(i)], 2);
        QueryPerformanceCounter(&x[2]);
        int lues = 0, fausses = 0;
        for (int i = 0; i < m; i++) lues += place::lire(t[size_t(i)], b[size_t(i) * 2], b[size_t(i) * 2 + 1]);
        QueryPerformanceCounter(&x[3]);
        std::string ex;
        for (int i = 0; i < m; i++) {
            const Vec &p = a[size_t(i) * 2], &q = b[size_t(i) * 2], &r = a[size_t(i) * 2 + 1], &u = b[size_t(i) * 2 + 1];
            const float dp = std::fabs(p.x - q.x) + std::fabs(p.y - q.y) + std::fabs(p.z - q.z),
                        dr = place::ecartAngle(r.x, u.x) + place::ecartAngle(r.y, u.y) + place::ecartAngle(r.z, u.z);
            if (dp > 0.02f || dr > 0.004f) {
                if (!fausses++) ex = format(" ; ex. %d : %.2f %.2f %.2f / %.2f %.2f %.2f, %.1f %.1f %.1f / %.1f %.1f %.1f", i, p.x, p.y, p.z, q.x, q.y, q.z, r.x, r.y, r.z, u.x, u.y, u.z);
            }
        }
        auto us = [&](int i) { return double(x[i + 1].QuadPart - x[i].QuadPart) * 1e6 / double(f.QuadPart) / (m ? m : 1); };
        return format("%d entités ; place %.2f µs, rotation %.2f µs, les deux en direct %.2f µs (prête %d, lues %d, différentes %d)", m, us(0), us(1), us(2), int(pret), lues, fausses) + ex;
    }
    if (o == "prix-compte") {  // ce que coûte la question « combien d'acteurs tient ce script ? » (rien n'est changé)
        if (!vh::scriptSpawnCount) return "ViceHook ne sait pas compter";
        LARGE_INTEGER f, x, y;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&x);
        int n[2]{}, permis[2]{};
        for (int i = 0; i < 6; i++) vh::scriptSpawnCount(i & 1, &n[i & 1], &permis[i & 1]);
        QueryPerformanceCounter(&y);
        return format("personnages %d sur %d, véhicules %d sur %d ; %.2f ms par question", n[0], permis[0], n[1], permis[1], double(y.QuadPart - x.QuadPart) * 1000 / double(f.QuadPart) / 6);
    }
    if (o == "objets") {  // objets [<rayon>] : les objets autour du joueur, s'ils se voient et s'ils sont accrochés
        float rayon = 2;
        s >> rayon;
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        static std::vector<Entite> t(4096);
        const int n = listes::toutes(2, t.data(), int(t.size()));
        std::string r = format("%d objets", n);
        for (int i = 0; i < n; i++) {
            const Entite e = t[size_t(i)];
            const float d = std::sqrt(prise::Enregistreur::distance2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), ici));
            if (d > rayon) continue;
            r += format(" ; %llx à %.2f m, visible %d, accroché %d (personnage %d, véhicule %d), type %u", vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), double(d), int(vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)),
                        int(vh::appel<bool>(0x40A63F48119529C5, e)), int(vh::appel<bool>(0x12D3576537BEEAC2, e)), int(vh::appel<bool>(0xD18C98B6ED2091F2, e)), population::lire(e));
        }
        return r;
    }
    if (o == "coffres") {  // coffres : ce que portent nos véhicules, et ce qu'on en a fait
        if (!lecture::g_l) return "lecteur fermé";
        auto& l = *lecture::g_l;
        static std::vector<Entite> t(4096);
        const int n = listes::toutes(2, t.data(), int(t.size()));
        std::string r = format("%d objets, cachés %d, connus %zu, tour : %s ||", n, l.coffresCaches, l.vus_.size(), l.direDebris.c_str());
        for (int i = 0; i < n; i++) {
            const Entite e = t[size_t(i)];
            if (!vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e)) continue;
            const Entite q = vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e);
            const auto it = l.parEntite.find(lecture::Lecteur::cle(q));
            r += format(" ; %llx %llx sur %llx piste %d débris %d, au clip %d, vu %d", vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), (unsigned long long)e.b, (unsigned long long)q.b, it == l.parEntite.end() ? -9 : l.acteurs[size_t(it->second)].piste, int(l.debris(q)),
                        int(l.parEntite.count(lecture::Lecteur::cle(e))), int(vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)));
        }
        return r;
    }
    if (o == "gonds") {  // gonds <rayon> : les portes battantes autour de la caméra, et l'os qui les tient ouvertes
        float rayon = 25;
        s >> rayon;
        const Vec ou = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        const float p[3]{ou.x, ou.y, ou.z};
        std::vector<decor::Vu> l;
        decor::parcourir([&](const decor::Vu& v) { if (l.size() < 4000 && v.identifiant && !v.endormi && v.peut && decor::carre(v.p, p) < rayon * rayon) l.push_back(v); });
        std::string r;
        int n = 0, ouvertes = 0;
        for (const decor::Vu& v : l) {
            squelette::Os e[squelette::OS_CARTE], q[squelette::OS_CARTE];
            int k = 0;
            float b[2];
            const int os = squelette::lireDeLaCarte(v.e, e, squelette::OS_CARTE, &k, true);
            if (os < 2 || !portes::battant(e, os, b)) continue;
            squelette::lireDeLaCarte(v.e, q, squelette::OS_CARTE, &k, false);
            n++, ouvertes += std::fabs(portes::angle(e)) > 0.02f;
            r += format(" | %.2f %.2f %.2f modèle %llx, angle %.2f, os", double(v.p[0]), double(v.p[1]), double(v.p[2]), vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, decor::numero(v.e)), double(portes::angle(e)));
            for (int i = 0; i <= portes::POIGNEE; i++) r += format(" %.2f", double(2 * std::atan2(q[i].q[2], q[i].q[3])));
            r += format(", poignée %.2f %.2f", double(q[portes::POIGNEE].p[0]), double(q[portes::POIGNEE].p[1]));
        }
        if (const auto* g = lecture::g_l) r = format(" ; clip : %d portes notées, %d regardées, %d à tenir ou devinées", int(g->P->portes.size()), int(g->battantsVus.size()), int(g->battants.size())) + r;
        return format("%d objets, %d portes, %d ouvertes", int(l.size()), n, ouvertes) + r;
    }
    if (o == "racines") {  // racines [<rayon>] : les objets de la carte que le clip touche, et ce que l'on en sait à cet instant
        float rayon = 30;
        s >> rayon;
        if (!lecture::g_l || !lecture::g_l->P) return "pas de lecture";
        auto& l = *lecture::g_l;
        std::string r;
        int n = 0, connus = 0;
        const float c[3]{l.regard.x, l.regard.y, l.regard.z};
        for (size_t i = 0; i < l.P->racines.size(); i++) {
            const auto& q = l.P->racines[i];
            if (decor::carre(q.p, c) > rayon * rayon) continue;
            n++, connus += bool(q.carte);
            const auto* p = q.piste >= 0 ? &l.P->pistes[size_t(q.piste)] : nullptr;
            const auto* a = p && p->acteur >= 0 ? &l.acteurs[size_t(p->acteur)] : nullptr;
            r += format(" | %d piste %d id %016llx t %.2f, carte %d, debout %d, cachée %d, joue %d, pied %d, suivante %d, refus %d, taille %.3f, notre %d de taille %.3f%s", int(i), q.piste, (unsigned long long)q.identifiant, double(q.t), int(bool(q.carte)), int(q.debout), int(q.cachee), q.joue, int(q.pied), q.suivante, q.refus, double(1 + q.taille),
                        a ? int(a->montre) : -1, a ? double(1 + a->taille) : 0., p && l.encoreDebout(*p) ? ", encore debout" : "");
        }
        return format("%d racines, %d reconnues, à %.2f s, %d tailles données", n, connus, double(l.tv), l.tailles) + r;
    }
    if (o == "carte") {  // carte <x> <y> <z> [<rayon>] : les objets de la carte autour d'un point, endormis compris
        float p[3]{}, rayon = 5;
        uint64_t seul = 0;  // la fiche d'un modèle, pour ne voir que lui
        s >> p[0] >> p[1] >> p[2] >> rayon >> std::hex >> seul >> std::dec;
        std::string r;
        std::vector<decor::Vu> l;
        decor::parcourir([&](const decor::Vu& v) { if (l.size() < 200 && (!seul || v.modele == seul) && decor::carre(v.p, p) < rayon * rayon) l.push_back(v); });
        for (const decor::Vu& v : l) {
            const Entite e = decor::numero(v.e);
            r += format(" | @%llx fiche %llx %.2f %.2f %.2f à %.1f m, id %016llx, endormi %d, peut %d, modèle %llx, visible %d", reinterpret_cast<unsigned long long>(v.e), v.modele, double(v.p[0]), double(v.p[1]), double(v.p[2]), double(std::sqrt(decor::carre(v.p, p))), v.identifiant, int(v.endormi), int(v.peut),
                        e ? vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e) : 0ull, e ? int(vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) : -1);
            if (e && v.entame) r += ", entamé";
            if (e && rayon <= 3) r += format(", entité %lld %lld, os : ", (long long)e.a, (long long)e.b) + squelette::decrireMorceau(e);
        }
        return format("%d objets", int(l.size())) + r;
    }
    if (o == "accroches") {  // accroches : les objets qu'un véhicule ou un personnage porte, et si celui-ci se voit
        static std::vector<Entite> t(4096);
        const int n = listes::toutes(2, t.data(), int(t.size()));
        int total = 0, orphelins = 0;
        std::string r;
        for (int i = 0; i < n; i++) {
            const Entite e = t[size_t(i)];
            if (!vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e)) continue;
            const Entite q = vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e);
            const bool eux = vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e), lui = q && vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, q);
            int acteur = -1, piste = -1, sien = -1;
            if (lecture::g_l) {
                auto a = lecture::g_l->parEntite.find(lecture::cleDe(q)), b = lecture::g_l->parEntite.find(lecture::cleDe(e));
                if (a != lecture::g_l->parEntite.end()) acteur = a->second, piste = lecture::g_l->acteurs[size_t(acteur)].montre;
                if (b != lecture::g_l->parEntite.end()) sien = b->second;
            }
            total++, orphelins += eux && !lui;
            r += format(" ; %llx type %u visible %d acteur %d, porté par %llx visible %d acteur %d montré %d", vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), population::lire(e), int(eux), sien,
                        q ? vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, q) : 0ull, int(lui), acteur, piste);
        }
        // Et ceux de la prise : portés, sans leur véhicule à l'instant ; et ceux qui bougent sans qu'on sache qui les porte.
        int portes = 0, seuls = 0, bougent = 0;
        std::string s1, s2;
        if (lecture::g_l)
            for (const lecture::Piste& p : lecture::g_l->P->pistes) {
                if (p.genre != prise::Objet || p.ecartee || p.cles.empty()) continue;
                float d = 0;
                for (const lecture::Cle& c : p.cles) d = std::max(d, prise::Enregistreur::distance2(lecture::vec(c.p), lecture::vec(p.cles.front().p)));
                if (p.porteur < 0 && d > 4 && !p.arme) bougent++, s2 += format(" ; %llx de %.1f à %.1f, %d clés, %.1f m", p.modele, double(p.debut), double(p.fin), int(p.cles.size()), double(std::sqrt(d)));
                if (p.porteur < 0 || p.joue < 0 || !lecture::g_l->vivante(p, lecture::g_l->tv)) continue;
                portes++;
                if (!lecture::g_l->sansPorteur(p)) continue;
                seuls += lecture::g_l->acteurs[size_t(p.joue)].montre, s1 += format(" ; seul : %llx montré %d", p.modele, int(lecture::g_l->acteurs[size_t(p.joue)].montre));
            }
        return format("%d portés, %d visibles sans leur porteur ; prise : %d portés là, %d visibles sans leur véhicule, %d bougent sans porteur connu", total, orphelins, portes, seuls, bougent) + s1 + s2 + " ;" + r;
    }
    if (o == "autour") {  // autour [<rayon>] [<genre>] : les véhicules (ou personnages 0, objets 2) proches : à qui ils sont, et si ViceCut les a eus en main
        float rayon = 30;
        int g = 1;
        s >> rayon >> g;
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        static std::vector<Entite> t(4096);
        const int n = listes::toutes(g, t.data(), int(t.size()));
        const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi(), false);
        std::string r;
        for (int i = 0; i < n; i++) {
            const Entite e = t[size_t(i)];
            const float d = std::sqrt(prise::Enregistreur::distance2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), ici));
            if (d > rayon) continue;
            r += format("\n  %llx %llx, modèle %llx à %.2f m, type %u, mission %d, script %llx, visible %d, à nous %d, au clip %d%s", (unsigned long long)e.a, (unsigned long long)e.b, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), double(d), population::lire(e),
                        int(vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e)), vh::appel<uint64_t>(0x5B4D4934A2E49B9E, e), int(vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)), int(lecture::g_passees.count(lecture::Lecteur::cle(e))),
                        int(lecture::g_l && lecture::g_l->parEntite.count(lecture::Lecteur::cle(e))), g == 1 && v.a == e.a && v.b == e.b ? ", le joueur y est" : "");
            if (lecture::g_l)
                if (const auto it = lecture::g_l->parEntite.find(lecture::Lecteur::cle(e)); it != lecture::g_l->parEntite.end() && g == 1) {
                    const lecture::Acteur& q = lecture::g_l->acteurs[size_t(it->second)];
                    r += format(", joue la piste %d%s%s, montré %d, numéro %d de %d, à %.1f %.1f, lumières %d (données %d, avant %d)", q.piste, q.cree ? ", créé" : "", q.doublure ? ", doublure" : "", int(q.montre), int(&q - lecture::g_l->acteurs.data()), q.habits, double(q.p.x), double(q.p.y), feux::lire(e), q.feux, q.feux0);
                }
        }
        return r.empty() ? "personne" : r;
    }
    if (o == "mettre") {  // mettre <0x...> <32 bits en hexa> [<masque en hexa>] : écrit un mot, dans ce que l'on étudie ; rend l'ancien
        std::string x, y, z = "ffffffff";
        s >> x >> y >> z;
        auto p = reinterpret_cast<uint32_t*>(strtoull(x.c_str(), nullptr, 16));
        const uint32_t v = uint32_t(strtoul(y.c_str(), nullptr, 16)), m = uint32_t(strtoul(z.c_str(), nullptr, 16));
        uint32_t avant = 0;
        const auto poser = [](uint32_t* p, uint32_t v, uint32_t m, uint32_t& avant) { __try { avant = *p, *p = (avant & ~m) | (v & m); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } };
        return y.empty() || !poser(p, v, m, avant) ? "refus" : format("%x -> %x", avant, (avant & ~m) | (v & m));
    }
    if (o == "neige") {  // neige [<niveau>|off [<mode 0 à 3>]] : la neige au sol, sans clip
        std::string x;
        if (s >> x) {
            if (int k; s >> k) neige::g_mode = std::clamp(k, 0, 3);
            if (neige::g_forcer) { neige::poser(-1); for (auto& t : neige::g_nos) for (void*& b : t) b = nullptr; }
            for (float& v : neige::g_force) v = NAN;
            neige::g_forcer = false;
            float v;
            for (int k; s >> k >> v;) if (k >= 0 && k < 13) neige::g_force[k] = v, neige::g_forcer = true;
            if (neige::g_forcer) for (auto& t : neige::g_nos) for (void*& b : t) b = nullptr;
            neige::poser(neige::g_essai = x == "off" ? -1.f : std::strtof(x.c_str(), nullptr));
        }
        const uint8_t* g = neige::g_etat == 1 ? *neige::g_gestion : nullptr;
        return format("flocons : %d cases, %d sondées, %d couvertes, %d neigent, %d refusées ; neige : état %d, posée %d, mode %d, %ld fautes ; jeu : mode %d, niveau %.2f, carte %s", lecture::g_flocons[0], lecture::g_flocons[1], lecture::g_flocons[2], lecture::g_flocons[3], lecture::g_flocons[4], neige::g_etat, int(neige::g_mise), neige::g_mode, neige::g_fautes,
                      g ? *reinterpret_cast<const int*>(g + neige::MODE) : -1, g ? double(*neige::g_niveau) : 0., !g || !*neige::g_carte ? "aucune" : *neige::g_carte == *neige::g_blanc ? "blanche" : "une autre");
    }
    if (o == "adresse") {  // adresse <acteur> : son objet et son squelette dans la mémoire du jeu
        int i = -1;
        s >> i;
        if (!lecture::g_l || i < 0 || size_t(i) >= lecture::g_l->acteurs.size() || !place::g_resoudre) return "personne";
        const lecture::Acteur& a = lecture::g_l->acteurs[size_t(i)];
        const uint8_t* p = place::g_resoudre(&a.e);
        return p ? format("0x%llx 0x%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(p)), static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(squelette::tout(a.e)))) : "parti";
    }
    if (o == "coups") {  // les coups de feu du clip : refaits, faute d'arme en main, et ceux du vrai monde retenus
        if (!lecture::g_l) return "aucune lecture";
        const auto& l = *lecture::g_l;
        return format("%ld tirés, dont %ld sans l'arme en main, %d passés, %ld retenus, %ld marques posées, %ld perdues", l.tirsLa, l.tirsSansArme, int(l.tirsFaits), tirs::g_retenus.load(), l.impactsLa, l.impactsPerdus);
    }
    if (o == "marche") return format("raisons %d ; figé %d", lecture::g_l ? lecture::g_l->pourquoiMarche : -1, int(vfx::g_fige));  // ce qui garde le temps en marche à l'arrêt
    if (o == "fil") {  // fil <bits> : essai ; bit 0 : le pied du rétroviseur part avec lui ; bit k+1 : son os k reste au pied
        int v = 0;
        s >> v;
        lecture::g_fil = v;
        return format("fil %d", v);
    }
    if (o == "cuire") {  // combien de passages une épave brûle après un saut, et combien ont été noircies
        if (int k; s >> k) lecture::g_cuisson = k;
        std::string r = format("%d passages ; %ld noircies", lecture::g_cuisson, lecture::g_l ? lecture::g_l->cuites : 0L);
        if (lecture::g_l && lecture::g_l->P)
            for (const lecture::Piste& p : lecture::g_l->P->pistes) {  // les os que la copie a perdus d'elle-même, sauf le verre
                if (p.genre != prise::Voiture || p.joue < 0) continue;
                const lecture::Acteur& a = lecture::g_l->acteurs[size_t(p.joue)];
                if (a.cuite < 2) continue;
                const auto& t = p.etatPlus && p.plusDe == p.etatTole ? p.etatPlus : p.etatTole;
                if (!t) { r += format("\nid %u, état %d, sans tôle", p.id, a.cuite); continue; }
                r += format("\nid %u, état %d, perdus :", p.id, a.cuite);
                for (size_t k = 0; k < t->partis.size(); k++)
                    if (t->partis[k] != 1 && tole::parti(a.e, int(k), tole::Eclatee | tole::Optique)) r += format(t->partis[k] ? " %zu!" : " %zu", k);  // ! : un morceau tombé, qu'elle montre au loin
            }
        return r;
    }
    if (o == "vitres") {  // vitres [<a> <b>] [baisser|lever <n>] : ses vitres baissées, touchées, absentes (un bit chacune), ses coups ; sinon les compteurs
        Entite e{};
        if (!(s >> e.a >> e.b)) return format("état %d, posées %d ; %ld entendus, %ld retenus, %ld rendus, %ld fautes ; clip : %ld donnés, %ld glissées, %ld ôtées ; dernière faute à %llx (jeu+%llx) sur %llx", vitres::g_etat, int(vitres::accrochees()), vitres::g_entendus.load(), vitres::g_retenus.load(), vitres::g_rendus.load(), vitres::g_fautes.load(), lecture::g_l ? lecture::g_l->chocsLa : 0L, lecture::g_l ? lecture::g_l->vitresGlissees : 0L, lecture::g_l ? lecture::g_l->vitresOtees : 0L, (unsigned long long)vitres::g_fauteOu.load(), (unsigned long long)(vitres::g_fauteOu.load() - uint64_t(GetModuleHandleW(nullptr))), (unsigned long long)vitres::g_fauteQuoi.load());
        std::string q;
        uint32_t k = 0, serie = 0;
        size_t faits_ = 0;
        s >> q, s >> k;
        if (q == "baisser" || q == "lever") vitres::baisser(e, k, q == "baisser", true);
        static std::vector<vitres::Coup> coups_;
        static std::vector<rayures::Evenement> marques_;
        if (q == "garder") serie = 0, faits_ = 0, vitres::nouveaux(rayures::numero(e), serie, faits_, coups_), rayures::deja(rayures::numero(e), marques_);
        if (q == "coups") for (const auto& x : coups_) vitres::demander(rayures::numero(e), x);
        if (q == "marques") for (const auto& x : marques_) if (!x.efface) rayures::poser(rayures::numero(e), x.m.o);
        if (q == "garder" || q == "coups" || q == "marques") return format("%d coups, %d marques", int(coups_.size()), int(marques_.size()));
        vitres::Etat t;
        std::vector<vitres::Coup> c;
        size_t faits = 0;
        vitres::nouveaux(rayures::numero(e), serie, faits, c);
        return vitres::etat(e, t) ? format("baissées %03x touchées %03x absentes %03x ; %d coups", t.baissees, t.touchees, t.absentes, int(c.size())) : std::string("illisible");
    }
    if (o == "usure") {  // usure <véhicule, deux nombres> [<cabossée> <encrassée> <brûlée> <brûlée dedans>] : de 0 à 1
        Entite e{};
        s >> e.a >> e.b;
        rayures::Usure u;
        return rayures::lireUsure(e, u) ? format("%.3f %.3f %.3f %.3f", double(u.v[0]), double(u.v[1]), double(u.v[2]), double(u.v[3])) : format("introuvable (état %d)", rayures::g_etatUsure);
    }
    if (o == "salete") {  // salete <véhicule, deux nombres> [<poussière> <boue> <eau>] : ce que le jeu garde de sa saleté, nombre par nombre
        uint64_t a = 0, b = 0;
        s >> a >> b;
        Entite e;
        memcpy(&e, &a, 8), memcpy(reinterpret_cast<uint8_t*>(&e) + 8, &b, 8);
        if (rayures::Salete x; s >> x.v[0] >> x.v[1] >> x.v[2]) rayures::salir(e, x);
        const uint8_t* p = place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        const uint8_t* c = p && rayures::g_composant ? rayures::g_composant(*reinterpret_cast<const uint32_t*>(p + 0x9C)) : nullptr;
        uint32_t t[0x50]{};
        if (!c || !vh::memRead || !vh::memRead(c, t, sizeof t)) return "introuvable";
        std::string r;
        for (int i = 0; i < 0x50; i++) {
            float f;
            memcpy(&f, &t[i], 4);
            r += std::isfinite(f) && std::fabs(f) > 1e-6f && std::fabs(f) < 1e6f ? format("%X:%.4g ", i * 4, double(f)) : format("%X:#%x ", i * 4, t[i]);
        }
        return r;
    }
    if (o == "types") {  // types : combien d'entités de chaque type de population
        std::string r = population::chercher() ? format("à +0x%X", population::g_ou) : "introuvable";
        static std::vector<Entite> t(4096);
        for (int g = 0; g < 3; g++) {
            int c[16]{};
            const int n = listes::toutes(g, t.data(), int(t.size()));
            for (int i = 0; i < n; i++) c[population::lire(t[size_t(i)])]++;
            r += format(" ; genre %d :", g);
            for (int k = 0; k < 16; k++) if (c[k]) r += format(" %d×type %d", c[k], k);
        }
        return r;
    }
    if (o == "miens") {  // miens [<genre> <combien> <façon>] : ceux que le script tient et que le lecteur ne connaît plus ; façon : 0 rien, 1 supprimer, 2 rendre
        int genre = -1, combien = 0, facon = 0;
        s >> genre >> combien >> facon;
        std::string r;
        static std::vector<Entite> t(4096);
        const uint64_t moi_ = vh::appel<uint64_t>(0x5B4D4934A2E49B9E, moi());
        r = format("script du joueur %llx ; ", moi_);
        for (int g = 0; g < 3; g++) {
            const int n = listes::toutes(g, t.data(), int(t.size()));
            int mission = 0, connus = 0, vus = 0, geles = 0;
            std::unordered_map<uint64_t, int> scripts;
            std::vector<Entite> perdus;
            for (int i = 0; i < n; i++) {
                if (!vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, t[size_t(i)])) continue;
                mission++, scripts[vh::appel<uint64_t>(0x5B4D4934A2E49B9E, t[size_t(i)])]++;
                const bool c = lecture::g_l && lecture::g_l->parEntite.count(lecture::Lecteur::cle(t[size_t(i)]));
                connus += c;
                if (c) continue;
                perdus.push_back(t[size_t(i)]);
                vus += vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, t[size_t(i)]), geles += vh::appel<bool>(jeu::IS_ENTITY_FROZEN, t[size_t(i)]);
            }
            r += format("genre %d : %d, de mission %d, au lecteur %d, inconnus %d (visibles %d, figés %d), scripts", g, n, mission, connus, int(perdus.size()), vus, geles);
            for (auto& [x, k] : scripts) r += format(" %llx:%d", x, k);
            r += " ; ";
            if (g != genre || !facon) continue;
            if (int(perdus.size()) > combien) perdus.resize(size_t(combien));
            for (Entite& e : perdus) {
                Entite x = e;
                if (facon == 1) vh::appel(jeu::DELETE_ENTITY, &x);
                if (facon == 2) vh::appel(g ? jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED : jeu::SET_PED_AS_NO_LONGER_NEEDED, &x);
            }
            for (int k = 0, attente = 0; k < 6; k++) {
                int la = 0, m = 0;
                for (const Entite& e : perdus) if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) la++, m += vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e);
                r += format("[après %d passages : %d là, %d de mission] ", attente, la, m);
                const int w = k < 3 ? 1 : k == 3 ? 10 : 40;
                for (int j = 0; j < w; j++) vh::scriptWait(0);
                attente += w;
            }
        }
        return r;
    }
    if (o == "oisif") return format("dernière touche : état %d, %d remises", oisif::g_etat, oisif::g_remises);
    if (o == "visage") {  // visage : combien de commandes notées et remises ; visage <a> <b> : celles que le jeu règle sur ce personnage de la partie
        Entite e;
        std::string x = format("crochet %d, notées %ld, remises %ld, fautes %ld", visage::g_crochet, visage::g_notes.exchange(0), visage::g_poses.exchange(0), visage::g_fautes.load());
        if (!(s >> e.a >> e.b)) return x;
        float v[visage::MAX]; const visage::Gabarit* g = nullptr;
        const int n = visage::lire(squelette::de(e), v, g);
        x += format(" ; %d commandes :", n);
        for (int i = 0; i < n; i++) if (std::isfinite(v[i]) && std::fabs(v[i]) > 0.02f) x += format(" %08x %.2f", g->cle[i], double(v[i]));
        AcquireSRWLockShared(&squelette::g_verrou);  // et ce que la relecture met à la place
        if (const squelette::Voulue* w = squelette::g_banques[squelette::g_devant].chercher(squelette::de(e)); w && w->nv) {
            x += format(" ; à la place, %d :", w->nv);
            for (int i = 0; i < w->nv; i++) if (std::isfinite(w->visage[size_t(i)]) && (w->vCle[size_t(i)] == 0xFFA72C3Eu + 0x9E3779B9u || std::fabs(w->visage[size_t(i)]) > 0.02f)) x += format(" %08x %.3f", w->vCle[size_t(i)], double(w->visage[size_t(i)]));
        }
        ReleaseSRWLockShared(&squelette::g_verrou);
        return x;
    }
    if (o == "nettoyer") {  // nettoyer 0|1 : vider ou non la partie à l'ouverture d'un clip
        int k = 1;
        s >> k;
        return lecture::g_nettoyage.coupe = !k, k ? "la partie se vide à l'ouverture" : "la partie reste telle quelle";
    }
    if (o == "paroles") {  // paroles [0|1] : les lèvres d'après la voix ; seul : qui parle, et quand
        int k = -1;
        if (s >> k) lecture::g_levres = k != 0;
        if (!lecture::g_l) return "pas de clip";
        std::string x = format("%d, %zu phrases, données %ld fois :", int(lecture::g_levres), lecture::g_l->P->phrases.size(), lecture::g_l->parlent);
        for (const auto& p : lecture::g_l->P->phrases) {
            float m = 0, moy = 0; size_t ou = 0;
            for (size_t i = 0; i < p.bouche.size(); i++) { moy += p.bouche[i][0] / float(p.bouche.size()); if (p.bouche[i][0] < m) m = p.bouche[i][0], ou = i; }
            x += format(" | %.2f-%.2f piste %d mâchoire %.2f à %.2f, moyenne %.2f", double(p.t), double(p.fin()), p.piste, double(m), double(p.t + float(ou) * paroles::DT), double(moy));
        }
        return x;
    }
    if (o == "visage-pousser") {  // visage-pousser <commande en hexa> <valeur> : tout le visage à zéro, sauf elle ; sans rien : comme la prise
        uint32_t c = 0; float v = 0;
        visage::g_pousse.oui = false;
        if (!(s >> std::hex >> c >> std::dec >> v)) return "rendu";
        return visage::g_pousse.cle = c, visage::g_pousse.v = v, visage::g_pousse.oui = true, "poussé";
    }
    if (o == "visage-tout") {  // visage-tout <a> <b> : tout le tampon du visage de ce personnage ; + devant ce que la prise garde
        Entite e;
        std::string mot;
        const auto la = s.tellg();
        if (s >> mot && mot == "modele" && lecture::g_l) {  // visage-tout modele <hexa> : pendant une relecture
            uint64_t m = 0;
            s >> std::hex >> m;
            for (const lecture::Piste& p : lecture::g_l->P->pistes) if (p.modele == m && p.acteur >= 0) {
                e = lecture::g_l->acteurs[size_t(p.acteur)].e, visage::g_fouille.n = 0, visage::g_fouille.s = squelette::de(e);
                return format("attend, créé par nous %d", int(lecture::g_l->acteurs[size_t(p.acteur)].cree));
            }
            return "pas là";
        }
        s.clear(), s.seekg(la);
        if (!(s >> e.a >> e.b)) {
            std::string x = format("%d", visage::g_fouille.n.load());
            for (int i = 0; i < visage::g_fouille.n; i++) {
                const auto& f = visage::g_fouille;
                x += format("\n%c%08x %08x %d", f.garde[i] ? '+' : '-', f.nom[i], f.piste[i], int(f.genre[i]));
                for (int j = 0; j < (f.genre[i] == 4 ? 1 : f.genre[i] == 3 ? 2 : 4); j++) x += std::isfinite(f.v[i][j]) ? format(" %.4f", double(f.v[i][j])) : std::string(" .");
            }
            return x;
        }
        visage::g_fouille.n = 0, visage::g_fouille.s = squelette::de(e);
        return "attend";
    }
    if (o == "laisse") {  // laisse [0|1 | <x y z du départ> <x y z de l'arrivée> <épaisseur> <creux>] : le fil des laisses
        std::vector<float> v;
        for (float x; s >> x;) v.push_back(x);
        if (v.size() == 1) laisse::g_oui = v[0] != 0;
        if (v.size() == 8) std::copy_n(v.begin(), 3, laisse::g_r.de), std::copy_n(v.begin() + 3, 3, laisse::g_r.a), laisse::g_r.gros = v[6], laisse::g_r.pend = v[7];
        std::string x = format("fil %d", int(laisse::g_oui));
        if (lecture::g_l) for (const laisse::Fil& f : lecture::g_l->fils) x += format(" | poignée %u, chien %u : noué %d, montré %d", lecture::g_l->P->pistes[size_t(f.poignee)].id, lecture::g_l->P->pistes[size_t(f.chien)].id, int(f.la), int(f.montre));
        return x;
    }
    if (o == "mains") {  // mains [0|1] : les objets tenus en main ; pour chacun, l'os qui le tient, quand, et de combien l'objet affiché s'en écarte
        if (int n; s >> n) lecture::g_mains = n;
        if (!lecture::g_l) return "?";
        auto& q = *lecture::g_l;
        std::string x = format("mains %d, trouvées %d, posées %d, reste %d à voir", lecture::g_mains, q.mainsTrouvees, q.mainsPosees, int(q.P->pistes.size() - q.mainsA));
        x += format(" ; corps %d", int(q.corps.size()));
        if (s.clear(), lecture::g_direMains.size()) x += "\n" + lecture::g_direMains;
        for (const lecture::Piste& p : q.P->pistes) {
            if (p.main_ < 0) continue;
            const lecture::Piste& h = q.P->pistes[size_t(p.main_)];
            x += format("\n%u %llx par %u :", p.id, p.modele, h.id);
            for (const mains::Lien& l : p.liens) x += format(" [%.2f-%.2f os %d à %.3f %.3f %.3f, reste %.1f mm%s]", l.de, l.a, l.os, l.ou.p[0], l.ou.p[1], l.ou.p[2], l.reste * 1000, l.tard ? ", lu tard" : "");
        }
        return x;
    }
    if (o == "redonner") {  // redonner [0|1] : la pose remise au dernier moment ; combien de fois le jeu l'avait changée, et pour qui la dernière fois
        if (int n; s >> n) squelette::g_redonner = n != 0;
        const void* q = squelette::g_repris;
        int piste = -1;
        if (q && lecture::g_l) for (size_t i = 0; i < lecture::g_l->P->pistes.size() && piste < 0; i++) if (const auto& p = lecture::g_l->P->pistes[i]; p.acteur >= 0 && squelette::deGarde(lecture::g_l->acteurs[size_t(p.acteur)].e) == q) piste = int(i);
        return format("%d ; reprises %d, la dernière : piste %d, %d os", int(squelette::g_redonner), squelette::g_reprises_.exchange(0), piste, int(squelette::g_reprisOs));
    }
    if (o == "ossature" || o == "tordre") {  // ossature <piste> <fichier> : ses os ; tordre <piste> <os> <x y z de l'axe> <degrés> [<x y z>] : en tourner un
        size_t i = 0;
        if (!(s >> i) || !lecture::g_l || i >= lecture::g_l->P->pistes.size()) return lecture::g_tordre = {}, "?";
        const lecture::Piste& p = lecture::g_l->P->pistes[i];
        if (p.acteur < 0) return "pas là";
        if (o == "tordre") {
            lecture::Tordre t; float x = 0, y = 0, z = 0, d = 0;
            s >> t.os >> x >> y >> z >> d >> t.p[0] >> t.p[1] >> t.p[2];
            const float m = std::sqrt(x * x + y * y + z * z), h = d * 0.00872664626f;
            if (m > 0) t.q[0] = x / m * std::sin(h), t.q[1] = y / m * std::sin(h), t.q[2] = z / m * std::sin(h), t.q[3] = std::cos(h);
            return t.piste = int(i), lecture::g_tordre = t, "fait";
        }
        std::string f; s >> f;
        std::ofstream(f) << squelette::lister(lecture::g_l->acteurs[size_t(p.acteur)].e);
        return "écrit";
    }
    if (o == "roues") {  // la hauteur des roues sous la caisse, véhicule par véhicule : posée par la prise (=) ou laissée au jeu (?)
        if (!lecture::g_l) return "?";
        std::string r;
        for (size_t i = 0; i < lecture::g_l->P->pistes.size(); i++) {
            const lecture::Piste& p = lecture::g_l->P->pistes[i];
            if (p.genre != prise::Voiture || p.acteur < 0) continue;
            const lecture::Acteur& a = lecture::g_l->acteurs[size_t(p.acteur)];
            if (!a.e || !a.montre) continue;
            const Vec c = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, a.e, false);
            r += format("%d %llx %.1f %.1f %.2f poses %d", int(i), (unsigned long long)p.modele, double(c.x), double(c.y), double(c.z), int(p.poses.size()));
            for (const char* n : {"wheel_lf", "wheel_rf", "wheel_lr", "wheel_rr"}) {
                const int os = vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, a.e, vfx::joaat(n));
                if (os < 0) { r += " -"; continue; }
                const Vec w = vh::appel<Vec>(jeu::GET_WORLD_POSITION_OF_ENTITY_BONE, a.e, os);
                const int x = size_t(os) < a.os.size() ? a.os[size_t(os)] : -1;
                r += format(" %d:%.3f%s", os, double(w.z - c.z), x >= 0 && size_t(x) < p.avant.size() && p.avant[size_t(x)].la ? "=" : "?");
            }
            r += '\n';
        }
        return r;
    }
    if (o == "taches") {  // taches <piste> : les taches de la prise à cet instant, celles qu'il porte, et ce qui diffère
        size_t i = 0;
        if (!(s >> i) || !lecture::g_l || i >= lecture::g_l->P->pistes.size()) return "?";
        const lecture::Piste& p = lecture::g_l->P->pistes[i];
        if (p.acteur < 0) return "pas là";
        const lecture::Acteur& a = lecture::g_l->acteurs[size_t(p.acteur)];
        const allure::Taches t = allure::taches(a.e), v = a.taches >= 0 && size_t(a.taches) < p.taches.size() ? p.taches[size_t(a.taches)].second : allure::Taches{};
        std::string r = format("t %.2f rang %d : %d voulues, %d portées ; diffèrent (octet:combien)", double(lecture::g_l->tv), a.taches, int(v.size() / allure::TACHE), int(t.size() / allure::TACHE));
        r = format("horloge %d, perdues %d ; ", vh::appel<int>(jeu::GET_GAME_TIMER), allure::g_tachesPerdues.load()) + r;
        auto f = [](const uint8_t* x, int o) { float y; memcpy(&y, x + o, 4); return double(y); };
        if (std::string q; s >> q) {  // une à une : + portée en trop, - manquante, = les deux
            if (q == "tuiles") {  // +0x80 : où le jeu la dessine
                for (const allure::Taches* w : {&v, &t}) {
                    r += w == &v ? " | prise" : " | jeu";
                    for (size_t k = 0; k + allure::TACHE <= w->size(); k += allure::TACHE) { uint16_t z[4]; memcpy(z, &(*w)[k + 0x80], 8); r += format(" %x.%x", z[0], z[1]); }
                }
                return r;
            }
            for (int sens = 0; sens < 2; sens++) {
                const allure::Taches &A = sens ? t : v, &B = sens ? v : t;
                for (size_t k = 0; k + allure::TACHE <= A.size(); k += allure::TACHE) {
                    bool la = false;
                    for (size_t j = 0; j + allure::TACHE <= B.size(); j += allure::TACHE) la |= !memcmp(&A[k], &B[j], 12) && !memcmp(&A[k + 0x270], &B[j + 0x270], 4);
                    if (sens && la && q == "tout") r += format(" | = %.2f %.2f %.2f ages %.2f %.2f %.2f a %.2f %.2f %.2f force %.2f %.2f", f(&A[k], 0), f(&A[k], 4), f(&A[k], 8), f(&A[k], 0x90), f(&A[k], 0x120), f(&A[k], 0x1b0), f(&A[k], 0x98), f(&A[k], 0x128), f(&A[k], 0x1b8), f(&A[k], 0x240), f(&A[k], 0x244));
                    if (!la) r += format(" | %s %.3f %.3f %.3f type %x rang %d", sens ? "+" : "-", f(&A[k], 0), f(&A[k], 4), f(&A[k], 8), *reinterpret_cast<const uint32_t*>(&A[k + 0x270]), int(k / allure::TACHE));
                }
            }
            return r;
        }
        std::map<int, int> d;
        for (size_t k = 0; k + allure::TACHE <= std::min(t.size(), v.size()); k += allure::TACHE)
            for (int b = 0; b < int(allure::TACHE); b += 4) if (memcmp(&t[k + size_t(b)], &v[k + size_t(b)], 4)) d[b]++;
        for (auto [b, n] : d) {
            float x, y; memcpy(&x, &t[size_t(b)], 4), memcpy(&y, &v[size_t(b)], 4);
            r += format(" %x:%d(%.3g/%.3g)", b, n, double(x), double(y));
        }
        return r;
    }
    if (o == "habits") {  // habits <piste> : ses pièces dans le jeu, et celles que la prise a à cet instant
        size_t i = 0;
        if (!(s >> i) || !lecture::g_l || i >= lecture::g_l->P->pistes.size()) return "?";
        const lecture::Piste& p = lecture::g_l->P->pistes[i];
        if (p.acteur < 0) return "pas là";
        const lecture::Acteur& a = lecture::g_l->acteurs[size_t(p.acteur)];
        std::string r = format("%llu %llu, %d pièces lues, %d os ;", a.e.a, a.e.b, int(a.pieces.size()), int(a.os.size())) + squelette::decrirePieces(a.e);
        const int f = p.lue >= 0 && size_t(p.lue) < p.poses.size() ? p.poses[size_t(p.lue)].forme : -1;
        r += format(" ;; prise, forme %d :", f);
        if (f >= 0) for (const auto& q : p.formes[size_t(f)]) r += format(" %08x:%d", q.marque, q.os);
        int de = 0;
        r += " ;; trouvées :";
        for (const auto& q : a.pieces) r += format(" %d", size_t(de) < a.os.size() ? a.os[size_t(de)] : -2), de += q.os;
        return r;
    }
    if (o == "prix-suivi") {  // ce que coûte chaque lecture du suivi, une par une (rien n'est changé)
        Entite v[24], q[24], tout[4096];
        const int nv = std::clamp(vh::worldGetAll(1, v, 24), 0, 24), nq = std::clamp(vh::worldGetAll(0, q, 24), 0, 24);
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f);
        std::string r;
        auto mesurer = [&](const char* nom, int n, auto&& fait) {
            double total = 0, pire = 0;
            for (int i = 0; i < n; i++) {
                QueryPerformanceCounter(&a), fait(i), QueryPerformanceCounter(&b);
                const double us = double(b.QuadPart - a.QuadPart) * 1e6 / double(f.QuadPart);
                total += us, pire = std::max(pire, us);
            }
            r += format("%s %.1f µs (pire %.1f) ; ", nom, n ? total / n : 0.0, pire);
        };
        uint32_t t[256];
        char plaque[16];
        VhPiece w[96];
        for (int g = 0; g < 3; g++) mesurer(g == 0 ? "liste personnages" : g == 1 ? "liste véhicules" : "liste objets", 3, [&](int) { vh::worldGetAll(g, tout, 4096); });
        for (int g = 0; g < 3; g++) mesurer(g == 0 ? "personnages en direct" : g == 1 ? "véhicules en direct" : "objets en direct", 3, [&](int) { listes::toutes(g, tout, 4096); });
        mesurer("plaque en direct", nv, [&](int i) { listes::plaque(v[i], plaque); });
        r += format("vérifiées : listes %d %d %d, plaque %d ; ", listes::g_etat[0], listes::g_etat[1], listes::g_etat[2], listes::g_plaque);
        if (vh::getVehicleParts) mesurer("pièces", nv, [&](int i) { vh::getVehicleParts(v[i], t, 256); });
        if (vh::vehiclePlateGet) mesurer("plaque", nv, [&](int i) { vh::vehiclePlateGet(v[i], plaque, sizeof plaque); });
        mesurer("état véhicule", nv, [&](int i) { prise::etatDuVehicule(v[i]); });
        mesurer("places", nv, [&](int i) { const int n = vh::appel<int>(jeu::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS, v[i]); for (int p = -1; p < n && p < 15; p++) vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, v[i], p); });
        if (vh::pedWorn) mesurer("pièces de tenue", nq, [&](int i) { vh::pedWorn(q[i], w, 96); });
        if (vh::outfitSave && vh::outfitRelease) mesurer("tenue gardée puis rendue", nq, [&](int i) { if (uint32_t x = vh::outfitSave(q[i])) vh::outfitRelease(x); });
        return r;
    }
    if (o == "oublier") {  // oublier 0|1 : relire comme si le jeu avait redémarré depuis la prise ; combien habillés pièce par pièce
        int v = 0;
        if (s >> v) lecture::g_oublieux = v != 0, lecture::g_piecesUn = lecture::g_piecesManque = lecture::g_piecesTrop = lecture::g_piecesVoulues = lecture::g_piecesMs = 0;
        return format("oublier %d ; pièces inconnues %d, pas chargées %d, refusées %d ; %d habillés, %d pièces voulues, %d manquent, %d en trop, %d ms en tout ; %d désarmés", int(lecture::g_oublieux), lecture::g_motifs[0], lecture::g_motifs[1], lecture::g_motifs[2], lecture::g_piecesUn, lecture::g_piecesVoulues, lecture::g_piecesManque, lecture::g_piecesTrop, lecture::g_piecesMs, lecture::g_desarmes);
    }
    if (o == "mouiller") {  // mouiller 1|2 : essai ; trempé et en sueur, puis sans taches
        int v = 0;
        s >> v;
        if (v == 1) vh::appel<int>(0xA69C82E0D84FBFA0, moi(), 90.f), vh::appel<int>(0x8F175D3406300A44, moi(), 1.f);
        if (v == 2) allure::tacher(moi(), {});
        return "fait";
    }
    if (o == "peau") {  // peau garder|rendre : la saleté et les taches du joueur, le temps d'un essai
        static allure::Crasse c;
        static allure::Taches t;
        static bool lue = false;
        std::string v;
        s >> v;
        if (v == "garder") lue = allure::lireCrasse(moi(), c), t = allure::taches(moi());
        else if (v == "rendre" && lue) allure::salir(moi(), c), allure::tacher(moi(), t);
        return format("%d taches gardées, il en a %d", int(t.size() / allure::TACHE), int(allure::taches(moi()).size() / allure::TACHE));
    }
    if (o == "liste") {  // liste [entiere|oter <article>] : ce que le jeu a mis au joueur, dans l'ordre ; rendre sa tenue entière, ou ôter une pièce
        allure::Cle c[64];
        std::string v;
        s >> v;
        const int n = allure::pret() ? allure::liste(moi(), c, 64) : -1;
        std::string r = format("%d entrées", n);
        for (int i = 0; i < n && i < 64; i++) {
            uint32_t k[3];
            memcpy(k, c[i].k, 12), r += format(" ; %08x %08x %08x", k[0], k[1], k[2]);
        }
        if (lecture::g_l || lecture::g_moi.e || n < 1) return r;
        uint32_t objet = 0;
        if (v == "entiere") r += format(" ; tenue entière remise : %d", int(allure::mettre(moi(), c[0].k, false)));
        if (v == "oter" && s >> std::hex >> objet >> std::dec) allure::oter(moi(), objet), r += " ; ôtée";
        return r;
    }
    if (o == "rhabiller") {  // rhabiller <article> <lot> [...] : ajoute ces pièces à ce que porte le joueur
        std::vector<allure::Piece> v = allure::pieces(moi());
        const size_t n = v.size();
        s >> std::hex;
        for (allure::Piece p{}; s >> p.objet >> p.lot;) if (std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p);
        s >> std::dec;
        if (lecture::g_l || lecture::g_moi.e) return "une relecture est en cours";
        lecture::g_moi.e = moi(), lecture::g_moi.pieces = v, lecture::g_moi.taches = allure::taches(moi()), lecture::g_moi.dusHabits = true;
        lecture::g_moi.h.lancer(moi(), v);
        return format("%d pièces, %d à remettre", int(n), int(v.size() - n));
    }
    if (o == "enregistrer") {  // enregistrer [on|off|essai], seul : l'état
        std::string v;
        s >> v;
        if (v == "essai") prise::essai = true, prise::demande = true;  // sans témoin, tenues rendues à la fin
        else if (v == "on" || v == "off") {
            prise::demande = v == "on";
            if (!prise::actif) prise::essai = false;
        }
        return format("enregistrement demandé %d, en cours %d, essai %d, en panne %d", int(prise::demande), int(prise::actif), int(prise::essai), int(prise::enPanne));
    }
    if (o == "pause") {  // pause [<vitesse>|off]
        std::string v;
        s >> v;
        if (v == "off") pause = false;
        else if (!v.empty()) vitesse = strtof(v.c_str(), nullptr), pause = true;
        return format("demandée %d, tenue %d, vitesse %g ; %s", int(pause), int(enPause), double(vitesse), moteur::decrirePause().c_str());
    }
    if (o == "squelette") {  // le squelette du joueur, et de combien ses os s'écartent de ce que donne le jeu
        static std::vector<squelette::Os> os(squelette::MAX_OS);
        int premiers = 0, n = squelette::lire(moi(), os.data(), int(os.size()), &premiers, true), la = 0;
        for (int i = 0; i < n; i++) la += os[size_t(i)].la;
        std::string r = format("%s ; %d os (%d du corps), %d présents", squelette::g_pourquoi, n, premiers, la);
        Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false), d = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, moi(), 2);
        const float c = std::cos(d.z * 0.0174532925f), q = std::sin(d.z * 0.0174532925f);
        // Ce que coûterait ce geste dans une prise : le temps de lecture, et les os qui ont bougé depuis l'ordre précédent.
        static std::vector<squelette::OsCourt> avant;
        std::vector<squelette::Os> locaux(squelette::MAX_OS);
        LARGE_INTEGER t0, t1, f;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t0);
        for (int k = 0; k < 20; k++) squelette::lire(moi(), locaux.data(), int(locaux.size()), &premiers);
        QueryPerformanceCounter(&t1);
        int bouge = 0;
        avant.resize(size_t(n));
        for (int i = 0; i < n; i++) {
            if (!locaux[size_t(i)].la) continue;
            const squelette::OsCourt c1 = squelette::serrer(locaux[size_t(i)]);
            bool b = false;
            for (int j = 0; j < 3; j++) b |= std::abs(c1.q[j] - avant[size_t(i)].q[j]) > 12 || std::abs(c1.p[j] - avant[size_t(i)].p[j]) > 2;
            bouge += b, avant[size_t(i)] = c1;
        }
        r += format(" ; %.1f µs, %d os bougés", double(t1.QuadPart - t0.QuadPart) * 1e6 / double(f.QuadPart) / 20, bouge);
        for (int tag : {0x5226, 0xD3AB, 0x4F}) {  // tête, avant-bras droit, et un os absent
            int i = vh::appel<int>(jeu::GET_PED_BONE_INDEX, moi(), tag);
            if (i < 0 || i >= n || !os[size_t(i)].la) continue;
            Vec v = vh::appel<Vec>(jeu::GET_PED_BONE_COORDS, moi(), tag, Vec{});
            const float* o_ = os[size_t(i)].p;
            r += format(" ; os %X n° %d : jeu %.3f %.3f %.3f, lu %.3f %.3f %.3f", tag, i, v.x - p.x, v.y - p.y, v.z - p.z,
                        o_[0] * c - o_[1] * q, o_[0] * q + o_[1] * c, o_[2]);
        }
        return r;
    }
    if (o == "corps") {  // la pose du joueur : celle que le jeu calcule, et celle qui se voit
        squelette::g_suivi = squelette::deGarde(moi());
        const int n = squelette::g_suivis;
        const ULONGLONG fin = GetTickCount64() + 500;
        while (squelette::g_suivis < n + 2 && GetTickCount64() < fin) vh::scriptWait(0);
        std::string r = format("%d passages, t %.3f, le temps coule %d", int(squelette::g_suivis) - n, lecture::g_l ? double(lecture::g_l->tv) : -1., int(lecture::enMarche));
        for (const squelette::Point& p : squelette::g_points)
            r += format(" ; %d : %.2f %.2f %.2f / %.2f %.2f %.2f", p.os, p.propre[0], p.propre[1], p.propre[2], p.voulu[0], p.voulu[1], p.voulu[2]);
        return r;
    }
    if (o == "vehicule") {  // les véhicules proches : os et bosses lisibles
        Entite t[512];
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        const int n = std::min(listes::toutes(1, t, 512), 512);
        const int sans = listes::sansNumero(ici, 150, t + n, 512 - n);
        std::vector<std::pair<float, Entite>> proches;
        for (int i = 0; i < n + sans; i++) proches.push_back({prise::Enregistreur::distance2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, t[i], false), ici), t[i]});
        std::sort(proches.begin(), proches.end(), [](auto& a, auto& b) { return a.first < b.first; });
        tole::pret();
        std::string r = format("tôle : %s ; %d véhicules, %d sans numéro jusqu'ici ; passages %d ; tôle à la demande %s", tole::g_pourquoi, n, sans, int(tole::g_passages), tole::g_activer ? "prête" : "introuvable");
        for (size_t i = 0; i < proches.size() && i < 8; i++) {
            static std::vector<squelette::Os> os(squelette::MAX_OS);
            static std::vector<tole::Point> pts(tole::MAX_POINTS);
            static std::vector<uint8_t> partis(tole::MAX_OS);
            int pr = 0, la = 0, no = 0, bas = 0;
            const int k = squelette::lire(proches[i].second, os.data(), int(os.size()), &pr);
            for (int j = 0; j < k; j++) la += os[size_t(j)].la;
            const uint8_t* q = tole::de(proches[i].second);
            const int np = q ? tole::lire(q, pts.data(), partis.data(), &no) : 0;
            for (int j = 0; j < no; j++) bas += partis[size_t(j)];
            r += format(" | %lld %lld à %.1f m : %d os (%d là), %d points, %d os partis, carrosserie %.2f", (long long)proches[i].second.a, (long long)proches[i].second.b, double(std::sqrt(proches[i].first)), k, la, np, bas,
                        double(vh::appel<float>(jeu::GET_VEHICLE_BODY_HEALTH, proches[i].second)));
        }
        return r;
    }
    if (o == "plis") {  // plis [<rayon>] : les objets de la carte qui ont un squelette, et ceux dont les os ont bougé depuis le dernier « plis »
        float rayon = 60;
        s >> rayon;
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        const float c[3]{ici.x, ici.y, ici.z};
        static std::unordered_map<uint8_t*, std::vector<squelette::Os>> avant;
        std::vector<decor::Vu> l;
        decor::parcourir([&](const decor::Vu& v) { if (v.identifiant && !v.endormi && decor::carre(v.p, c) < rayon * rayon) l.push_back(v); });
        LARGE_INTEGER a_, b_, f_;
        QueryPerformanceFrequency(&f_), QueryPerformanceCounter(&a_);
        int avec = 0, os = 0, pr = 0;
        std::string r;
        squelette::Os q[squelette::OS_CARTE];
        std::map<int, int> tailles;
        for (const decor::Vu& v : l) {
            const int n = squelette::lireDeLaCarte(v.e, q, squelette::OS_CARTE, &pr, false);
            if (!n) continue;
            avec++, os += n, tailles[n]++;
            auto& x = avant[v.e];
            if (int(x.size()) == n)
                if (const float d = squelette::ecart(x.data(), q, n); d > 0.002f) r += format(" | id %016llx fiche %llx à %.1f m, peut %d, entamé %d : %.3f", v.identifiant, v.modele, double(std::sqrt(decor::carre(v.p, c))), int(v.peut), int(v.entame), double(d));
            x.assign(q, q + n);
        }
        QueryPerformanceCounter(&b_);
        std::string t;
        for (auto [n, k] : tailles) t += format(" %dx%d", k, n);
        return format("%zu objets, %d avec squelette, %d os, %.3f ms ; tailles", l.size(), avec, os, double(b_.QuadPart - a_.QuadPart) * 1000 / double(f_.QuadPart)) + t + r;
    }
    if (o == "lumiere") {  // lumiere <adresse de l'objet> [rallumer] : ses lumières, combien sont mortes, et les rallumer (breakage.h)
        uint64_t ou = 0;
        std::string quoi;
        s >> std::hex >> ou >> std::dec >> quoi;
        const uint8_t* e = nullptr;
        decor::parcourir([&](const decor::Vu& v) { if (reinterpret_cast<uint64_t>(v.e) == ou) e = v.e; });
        if (!e) return "pas un objet de la carte";
        const bris::Lumieres a = bris::lumieres(e, quoi == "rallumer"), b = bris::lumieres(e);
        return format("%d lumières, %d mortes, %d allumées, puis %d mortes, %d allumées ; %ld rallumées en tout", a.combien, a.mortes, a.allumees, b.mortes, b.allumees, bris::g_rallumees);
    }
    if (o == "bris") {  // bris [<rayon>] : les objets de la carte à qui il manque une partie, et ceux dont le clip dit qu'ils cassent (breakage.h)
        float rayon = 60;
        s >> rayon;
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        const float c[3]{ici.x, ici.y, ici.z};
        const lecture::Prise* lit = lecture::g_l ? lecture::g_l->P.get() : nullptr;
        LARGE_INTEGER a_, b_, f_;
        QueryPerformanceFrequency(&f_), QueryPerformanceCounter(&a_);
        int vus = 0;
        std::string r;
        decor::parcourir([&](const decor::Vu& v) {
            bris::Masque k;
            if (!v.identifiant || v.endormi || decor::carre(v.p, c) > rayon * rayon || !bris::lire(v.e, k)) return;
            vus++;
            const auto it = lit ? lit->bris.find(v.identifiant) : decltype(lit->bris.end()){};
            const bool dit = lit && it != lit->bris.end();
            if (!k && !dit) return;
            r += format(" | @%llx id %016llx %.2f %.2f %.2f, manque %llx %llx", reinterpret_cast<unsigned long long>(v.e), v.identifiant, double(v.p[0]), double(v.p[1]), double(v.p[2]), k.m[1], k.m[0]);
            if (dit) for (const bris::Etat& x : it->second) r += format(", %.2f s %llx %llx", double(x.t), x.m.m[1], x.m.m[0]);
        });
        QueryPerformanceCounter(&b_);
        return format("%d peuvent casser, %.3f ms, %ld réparés, %ld cassés", vus, double(b_.QuadPart - a_.QuadPart) * 1000 / double(f_.QuadPart), bris::g_repares, bris::g_casses) + r;
    }
    if (o == "os") {  // os <a> <b> : les os d'un véhicule qui manquent, sont réduits, ou dont la tôle est partie
        Entite e{};
        if (!(s >> e.a >> e.b)) return "os <a> <b>";
        static std::vector<tole::Point> pts(tole::MAX_POINTS);
        static std::vector<uint8_t> partis(tole::MAX_OS);
        int no = 0;
        const uint8_t* q = tole::de(e);
        if (q) tole::lire(q, pts.data(), partis.data(), &no);
        return squelette::decrire(e, partis.data(), no);
    }
    if (o == "optiques") {  // optiques <a> <b> [casser <nom en hexa>…] : les verres des phares et des feux d'un véhicule (headlights.h)
        Entite e{};
        std::string x, r;
        if (!(s >> e.a >> e.b)) return "optiques <a> <b> [casser <nom>…]";
        std::vector<uint32_t> v;
        if (s >> x && x == "casser") while (s >> x) v.push_back(uint32_t(strtoul(x.c_str(), nullptr, 16)));
        std::sort(v.begin(), v.end());
        const int n_ = feux::briser(e, v);
        feux::Optique q[feux::MAX_OPTIQUES];
        const int n = feux::chercher() ? feux::optiques(e, q) : -1;
        for (int i = 0; i < n; i++) r += format(" %08x%s", q[i].cle, q[i].cassee ? " CASSÉ" : "");
        return format("%d optiques (trouvées %d, entamées %d, cassées à l'instant %d)", n, int(feux::g_elements != nullptr), feux::entamee(e), n_) + r;
    }
    if (o == "drapeau") {  // drapeau <a> <b> <bits en hexa> <0|1> <os>… : pose ou ôte des drapeaux sur des os d'un véhicule (bodywork.h)
        Entite e{};
        std::string bits, r;
        int oui = 0;
        if (!(s >> e.a >> e.b >> bits >> oui)) return "drapeau <a> <b> <bits> <0|1> <os>…";
        if (tole::activer(e)) tole::redemander(const_cast<uint8_t*>(tole::de(e)));
        for (int i; s >> i;) r += format(" %d:%x", i, tole::drapeau(e, i, uint16_t(strtoul(bits.c_str(), nullptr, 16)), oui));
        return "drapeaux" + r;
    }
    if (o == "physique") {  // physique <a> <b> : où sont le composant, la physique et la tôle d'un véhicule ou d'un morceau
        Entite e{};
        if (!(s >> e.a >> e.b)) return "physique <a> <b>";
        return tole::decrireMorceau(e);
    }
    if (o == "morceaux") {  // morceaux [<rayon>] : les bouts de carrosserie arrachés, et les os que chacun montre
        float rayon = 60;
        s >> rayon;
        static std::vector<Entite> l(4096);
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, vh::appel<Entite>(jeu::PLAYER_PED_ID), false);
        const int n = listes::toutes(2, l.data(), int(l.size()));
        std::string r;
        for (int i = 0; i < n; i++) {
            const Entite e = l[size_t(i)];
            Vec p, u;
            const uint64_t m = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
            if (!place::lire(e, p, u) || !vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, m)) continue;
            const float d = std::sqrt((p.x - ici.x) * (p.x - ici.x) + (p.y - ici.y) * (p.y - ici.y) + (p.z - ici.z) * (p.z - ici.z));
            if (d > rayon) continue;
            const uint8_t* b = place::g_resoudre(&e);
            r += format("%s%lld %lld, %016llx à %.1f m (%.2f %.2f %.2f / %.1f %.1f %.1f) %p : %s", r.empty() ? "" : "\n", (long long)e.a, (long long)e.b, (unsigned long long)m, double(d), double(p.x), double(p.y), double(p.z),
                        double(u.x), double(u.y), double(u.z), (const void*)b, tole::decrireMorceau(e));
        }
        return r.empty() ? "aucun" : r;
    }
    if (o == "tenues-rendre") {  // tenues-rendre <n> [...] : rend au jeu des tenues gardées pour des prises effacées
        int n = 0;
        for (uint32_t t; s >> t;) if (t) allure::lacher(t), n++;
        return format("%d tenues rendues", n);
    }
    if (o == "studio") return studio::ordre(s);
    if (o == "meches") {  // meches [0|1] : les cheveux tenus en pause et à l'export, ou non
        int x = 1;
        if (s >> x) meches::g_coupe = !x, cadence::g_tenable = x && meches::g_crochet > 0;
        return format("crochet %d, coupé %d ; %ld arrêts, %ld pas donnés, %ld reprises", meches::g_crochet, int(meches::g_coupe), long(meches::g_geles), long(meches::g_donnes), long(meches::g_repris));
    }
    if (o == "aspects") return s >> o, lecture::g_l ? lecture::g_l->direAspects(o == "tout") : "lecteur fermé";  // aspects [tout] : les véhicules du clip qui n'ont pas les pièces ou la plaque de la prise
    if (o == "traceurs") {  // traceurs : combien de véhicules du monde en portent un, et combien des nôtres
        static std::vector<Entite> v(4096);
        uint32_t t[256];
        const int nv = listes::toutes(1, v.data(), int(v.size()));
        int avec = 0, miens = 0, de[std::size(garage::TRACEURS)]{};
        for (int i = 0; i < nv; i++) {
            const int n = std::clamp(vh::getVehicleParts(v[size_t(i)], t, 256), 0, 256);
            bool oui = false;
            for (int k = 0; k < n; k++) for (size_t j = 0; j < std::size(garage::TRACEURS); j++) if (t[k] == garage::TRACEURS[j]) de[j]++, oui = true;
            avec += oui, miens += oui && std::find(garage::g_miens.begin(), garage::g_miens.end(), v[size_t(i)]) != garage::g_miens.end();
        }
        std::string r = format("%d véhicules, %d avec un traceur, dont %d des %d du menu :", nv, avec, miens, int(garage::g_miens.size()));
        for (size_t j = 0; j < std::size(garage::TRACEURS); j++) r += format(" %08x ×%d", garage::TRACEURS[j], de[j]);
        return r;
    }
    if (o == "garage") {  // garage <ordre> : comme le menu
        std::string x;
        std::getline(s >> std::ws, x);
        if (x.rfind("ouvert ", 0) == 0) garage::ouvert = x[7] == '1'; else garage::ordre(x);
        return format("%d à nous", int(garage::g_miens.size()));
    }
    if (o == "naitre") {  // naitre <modèle> <distance> <options> <pièces> : comme pour une prise ; c caché, h habillé, p plaque, g figé, s sans chocs, n rendu, un chiffre : type de population
        std::string m, w;
        float loin = 14;
        s >> m >> loin >> w;
        lecture::Demande d;
        d.session = lecture::session, d.piste = -7, d.genre = prise::Voiture, d.modele = strtoull(m.c_str(), nullptr, 16);
        for (std::string x; s >> x;)
            if (x[0] == 'v') d.version = uint32_t(strtoul(x.c_str() + 1, nullptr, 16));
            else d.pieces.push_back(uint32_t(strtoul(x.c_str(), nullptr, 16)));
        auto a = [&](char c) { return w.find(c) != std::string::npos; };
        if (a('p')) d.plaque = "AB1  23C";
        Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false), r = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, moi(), 2);
        p.x -= std::sin(r.z * 0.0174532925f) * loin, p.y += std::cos(r.z * 0.0174532925f) * loin, p.z += 1;
        Entite e{};
        std::string reponseVersion;
        const bool pose = version::accrocher(lecture::module_);
        version::Annonce annonce(d.modele, p, d.version);
        if (!vh::spawnVehicle(d.modele, p, r.z + 90, &e)) return "refus";
        if (d.version) reponseVersion = format(" version %08x demandée, %08x obtenue, détour %d", d.version, version::lire(e), pose);
        const std::wstring avant = lecture::ossature(e);
        population::chercher();
        if (a('c')) vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);
        if (a('h')) lecture::habiller(e, d);
        if (a('g')) vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);
        if (a('s')) vh::appel(jeu::SET_ENTITY_COLLISION, e, false, false, false);
        if (a('n')) {
            Entite x = e;
            vh::appel(jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED, &x);
        }
        for (const char* c = w.c_str(); *c; c++) if (*c >= '1' && *c <= '9') population::mettre(e, uint32_t(*c - '0'));
        return format("%llu %llu avant %ls après %ls", (unsigned long long)e.a, (unsigned long long)e.b, avant.c_str(), lecture::ossature(e).c_str()) + reponseVersion;
    }
    if (o == "piece" || o == "veiller") {  // piece <a> <b> [+id|-id ...] : change et liste ; veiller <a> <b> <ms> : son ossature au fil du temps
        Entite e{};
        s >> e.a >> e.b;
        std::string r;
        if (o == "veiller") {
            ULONGLONG ms = 2000;
            s >> ms;
            const ULONGLONG t0 = GetTickCount64();
            std::wstring avant;
            for (ULONGLONG t = t0; t - t0 < std::min(ms, 9000ull); t = GetTickCount64()) {
                const std::wstring x = lecture::ossature(e);
                if (x != avant) r += format(" ; %llu ms : %ls", t - t0, x.c_str()), avant = x;
                vh::scriptWait(0);
            }
            return "suivi" + r;
        }
        for (std::string x; s >> x;) {
            const uint32_t id = strtoul(x.c_str() + 1, nullptr, 16);
            if (!(x[0] == '-' ? vh::removeVehiclePart(e, id) : vh::addVehiclePart(e, id))) r += " refus " + x;
        }
        uint32_t t[256];
        const int n = std::clamp(vh::getVehicleParts(e, t, 256), 0, 256);
        r += format(" existe %d, type %u, ossature %ls ; %d pièces :", int(vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)), population::lire(e), lecture::ossature(e).c_str(), n);
        for (int i = 0; i < n; i++) r += format(" %x", t[i]);
        return r;
    }
    if (o == "places") return s >> listes::g_simulees, format("places de script libres : %d (dont %d que l'on fait semblant de voir prises), %d écartés ; vêtements : %d libres, au plus juste %d, attendu %d fois ; en cours %d, à faire %d ; taches perdues %d ; allure %d, vouloir %p, réserve %p, sang %d",
            listes::placesDeScript(), listes::g_simulees, int(lecture::g_ecartes.size()), allure::placesDeVetements(), lecture::g_vetementsAuPlus, lecture::g_nus, lecture::enAttente, int(lecture::aFaire.size()), allure::g_tachesPerdues.load(), allure::g_etat, reinterpret_cast<void*>(allure::g_vouloir), static_cast<const void*>(allure::g_garderobe), int(allure::g_sang));
    if (o == "nom") {  // nom [n] : au nom de quels scripts l'éditeur a tourné ; N : comme si le script N avait demandé d'ignorer le joueur
        uint32_t n = 0;
        const Entite j = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        if (s >> n) nom::g_noms.push_back(n), nom::commeLui(n, jeu::SET_EVERYONE_IGNORE_PLAYER, j, true), nom::commeLui(n, jeu::SET_POLICE_IGNORE_PLAYER, j, true);
        std::string r = format("ici %u, rendus %d, partis %d, notés", nom::present(), nom::g_rendus, nom::g_partis);
        for (uint32_t x : nom::g_noms) r += format(" %u", x);
        uint32_t ids[64];
        const int k = vh::scriptList ? vh::scriptList(ids, nullptr, 64) : -1;
        r += format(" ; %d scripts :", k);
        for (int i = 0; i < std::min(k, 64); i++) r += format(" %u", ids[i]);
        return r;
    }
    if (o == "epingles") {  // epingles [n] : la table des scripts du jeu ; N : des places que l'on fait semblant de voir prises
        s >> epingles::g_simulees;
        return format("fonction %d, case %d ; %d places libres (dont %d que l'on fait semblant de voir prises), %ld tâches finies en vue, %ld rendues, %ld fautes%s", int(epingles::g_rendre != nullptr), epingles::g_case,
            epingles::g_libres, epingles::g_simulees, epingles::g_enVue, epingles::g_rendues, epingles::g_fautes, epingles::g_arret ? ", arrêté" : "");
    }
    if (o == "inspecter") return lecture::g_inspecter = !lecture::g_inspecter, lecture::g_inspecter ? "inspection oui" : "inspection non";
    if (o == "compteur") {  // compteur : le mode du compteur d'images de tequila (F9)
        const bool oui = compteur::trouver();
        return format("état %d, mode %ld, éteint par nous %d, frappes %d, F9 lue %d fois", compteur::g_etat, oui ? long(*compteur::g_mode) : -2L, int(compteur::g_mis), int(compteur::g_frappes), int(compteur::g_lues));
    }
    if (o == "etapes") {  // etapes : ce que coûte chaque étape d'une image depuis la dernière demande, en ms
        if (!lecture::g_l) return "lecteur fermé";
        auto& l = *lecture::g_l;
        const double n = std::max(1L, l.etapesDe);
        std::string r = format("%ld images ; camera %.3f, lumieres %.3f, places %.3f, tole %.3f, gestes %.3f, effets %.3f, traces %.3f, traces des cameras %.3f", l.etapesDe, l.etapes[0] / n, l.etapes[1] / n, l.etapes[2] / n,
                                     l.etapes[3] / n, l.etapes[4] / n, l.etapes[5] / n, l.etapes[6] / n, l.etapes[7] / n);
        for (int g = 0; g < 3; g++)
            for (int h = 0; h < 2; h++) {
                auto& q = l.redonnes[g][h];
                r += format("\n  %s %s : %.1f places %.3f ms, %.1f rotations %.3f ms", g == 0 ? "personnages" : g == 1 ? "vehicules" : "objets", h ? "hors champ" : "a l'image", q.places / n, q.msP / n, q.rotations / n, q.msR / n);
                q = {};
            }
        const double k = std::max(1L, l.etapesTicDe);
        r += format("\n  %zu places dont %zu vides ; passage du script (%ld) :", l.acteurs.size(), l.vides_.size(), l.etapesTicDe);
        for (size_t i = 0; i < std::size(l.etapesTic); i++) if (l.etapesTic[i] / k > 0.02) r += format(" %s %.2f,", l.NOMS_TIC[i], l.etapesTic[i] / k);
        for (double& e : l.etapesTic) e = 0;
        l.etapesTicDe = 0;
        for (double& e : l.etapes) e = 0;
        l.etapesDe = 0;
        return r;
    }
    if (o == "piste") {  // piste <id> : où en est celui qui doit la jouer
        uint32_t id = 0;
        s >> id;
        if (!lecture::g_l) return "pas de lecteur";
        auto& q = *lecture::g_l;
        const auto i = q.P->parId.find(id);
        if (i == q.P->parId.end()) return "inconnue";
        const lecture::Piste& p = q.P->pistes[size_t(i->second)];
        const ULONGLONG m = GetTickCount64();
        std::string x = format("%llx de %.2f à %.2f, vivante %d, acteur %d, joue %d, demandée %d, essais %d, à retenter dans %lld ms, perdu %d, écartée %d, nu %d, en scène %d, %d pièces, sans pilote %d", p.modele, double(p.debut), double(p.fin),
                               q.vivante(p, q.tv), p.acteur, p.joue, p.demandee, p.essais, p.retenter > m ? (long long)(p.retenter - m) : 0, p.perdu != 0, p.ecartee, p.nu, p.enScene, p.tenues.empty() ? -1 : int(p.tenues[0].second.size()), q.sansPilote(p));
        if (p.chapeauDe >= 0) x += format(" ; couvre-chef de %u", q.P->pistes[size_t(p.chapeauDe)].id);
        for (const auto& c : p.tombes) x += format(" ; perd %08x à %.2f, objet %u", c.marque, double(c.t), q.P->pistes[size_t(c.objet)].id);
        if (!p.tombes.empty() && p.acteur >= 0) {
            const auto& a = q.acteurs[size_t(p.acteur)];
            x += format(" ; tête nue %d, %d essais, pièces", a.nuTete, a.chutes);
            for (const auto& c : a.pieces) x += format(" %08x/%d", c.marque, int(c.os));
        }
        for (size_t k = 0; k < p.arraches.size(); k++) {
            const auto& c = p.arraches[k];
            const auto& w = q.P->pistes[size_t(c.piste)];
            Vec ou{}, tour{};
            if (!w.cles.empty()) lecture::placeEn(w, q.tv, ou, tour);
            const auto* e = p.etatTole.get();
            x += format("\n  morceau %u os %d (%d) de %.2f, su %.2f, objet %.2f à %.2f, %s, tôle %s, %d formes, en %.2f %.2f %.2f, premier os %.2f %.2f %.2f", w.id, int(c.os[0]), int(c.os.size()), double(c.t), double(c.sur), double(w.debut), double(w.fin),
                        q.detache(p, k) ? "détaché" : "attaché", !e ? "?" : c.os[0] < e->partis.size() ? e->partis[c.os[0]] ? "parti" : "là" : "muette", int(c.formes.size()), double(ou.x), double(ou.y), double(ou.z), double(c.ou[0].p[0]), double(c.ou[0].p[1]), double(c.ou[0].p[2]));
        }
        for (const auto& c : p.conduite) x += format(" ; conduit par %u de %.2f à %.2f", q.P->pistes[size_t(c.ped)].id, double(c.de), double(c.a));
        for (const auto& [t, e] : p.peds) x += format(" ; %.2f place %d de %u", double(t), e.place, e.voiture);
        if (p.acteur >= 0 && p.genre == prise::Ped) x += format(" ; porte %d pièces, prêt %d", allure::pret() ? int(allure::pieces(q.acteurs[size_t(p.acteur)].e).size()) : -1, vh::appel<bool>(jeu::IS_PED_READY_TO_RENDER, q.acteurs[size_t(p.acteur)].e));
        return x;
    }
    if (o == "fixes") {  // fixes : les objets fixes de la carte que la prise emporte, trouvés, cachés
        if (!lecture::g_l) return "pas de lecteur";
        auto& q = *lecture::g_l;
        std::string x;
        int vus = 0;
        for (const auto& f : q.fixes_) if (f.vu) vus++, x += format(" | piste %u %.2f %.2f %.2f %s", q.P->pistes[size_t(f.piste)].id, double(f.p[0]), double(f.p[1]), double(f.p[2]), f.cache ? "caché" : "montré");
        return format("%d possibles, %d trouvés, %d cachés", int(q.fixes_.size()), vus, q.fixesCaches) + format(", %d jumeaux, %d copies", int(q.jumeaux.size()), q.copiesJumeaux) + x;
    }
    if (o == "cessions") {  // cessions : les trente-deux dernières places prises à un plus lointain
        if (!lecture::g_l) return "aucune lecture";
        const auto& q = *lecture::g_l;
        std::string r = format("%d en tout, plafond d'objets %d, créés %d", q.cedes, q.plafonds[2], q.crees[2]);
        for (int k = std::max(0, q.cedes - 32); k < q.cedes; k++) { const auto& c = q.cessions[k % 32]; r += format(" | il y a %.1f s : %d à %.1f m prend celle de %d à %.1f m", double(GetTickCount64() - c.quand) / 1000, c.pour, double(c.pres), c.de, double(c.loin)); }
        return r;
    }
    if (o == "marques") {  // marques <acteur> [frapper|reparer <passages>] : ses coups et ses marques, faits et à faire ; ou les lui redonner
        int i = -1, n = 4;
        std::string q;
        s >> i >> q >> n;
        if (!lecture::g_l || i < 0 || size_t(i) >= lecture::g_l->acteurs.size() || lecture::g_l->acteurs[size_t(i)].piste < 0) return "personne";
        auto& l = *lecture::g_l;
        auto& a = l.acteurs[size_t(i)];
        const auto& p = l.P->pistes[size_t(a.piste)];
        if (q == "etoiles") {  // les demandes de la prise, mot par mot
            std::string r;
            for (const auto& c : p.rayures) if (rayures::etoile(l.P->o.data() + c.ou)) { r += format("t %.3f", double(c.t)); for (int k = 0; k < 108; k++) r += format(" %x", rayures::lireA<uint32_t>(l.P->o.data() + c.ou + 4 * k)); r += " | "; }
            return r;
        }
        if (q == "frapper") a.chocs = 0, a.chocsApres = 0, a.vitrage = -1;
        if (q == "reparer") vh::appel(jeu::SET_VEHICLE_FIXED, a.e), a.chocs = 0, a.chocsApres = l.tics + n, a.vitrage = -1, a.pisteRayee = -1, a.rayerApres = l.tics + n;
        const uint32_t qui = rayures::numero(a.e);
        int ids = 0, vivent = 0, etoiles = 0;
        { std::lock_guard<std::mutex> g(rayures::g_verrou); if (const auto it = rayures::g_ids.find(qui); it != rayures::g_ids.end()) ids = int(it->second.size()), vivent = int(std::count_if(it->second.begin(), it->second.end(), rayures::vit)); }
        for (const auto& c : p.rayures) if (c.t <= l.tv) etoiles += rayures::etoile(l.P->o.data() + c.ou);
        vitres::Etat e;
        vitres::etat(a.e, e);
        return format("%08x : coups %d faits sur %d à cet instant et %d en tout ; marques %d sur %d dont %d étoiles, posées %d, vivent %d, refaites %d ; vitres touchées %03x, %d états, rang %d, essais %d", qui, int(a.chocs), int(l.chocsA(p)), int(p.chocs.size()), a.rayee, int(p.rayures.size()), etoiles, ids, vivent, a.refaites, e.touchees, int(p.vitrages.size()), a.vitrage, a.essaisVitres);
    }
    if (o == "gyros") {  // gyros : où en est leur cycle pour cet instant du clip (0 : au bon point), et combien de fois on les a calés
        if (!lecture::g_l) return "aucune lecture";
        const auto& q = *lecture::g_l;
        std::string r = format("t %.3f, horloge %d, écart %.0f ms sur %.0f, à caler %d, calés %ld, manqués %ld", double(q.tv), vh::appel<int>(jeu::GET_GAME_TIMER), q.dephasage(), q.CYCLE_GYROS, int(q.aCaler), q.cales, q.calesPerdus);
        for (const auto& x : q.acteurs) if (x.gyro > 0) r += format(" | piste %d à %.0f m, cuite %d, le jeu dit %d", x.piste, double(std::sqrt(lecture::d2(x.p, q.regard))), int(x.cuite), int(vh::appel<bool>(jeu::IS_VEHICLE_SIREN_ON, x.e)));
        return r;
    }
    if (o == "sieges") {  // sieges : ceux que la prise met dans un véhicule, et s'ils y sont pour de vrai
        if (!lecture::g_l) return "pas de lecteur";
        auto& q = *lecture::g_l;
        int bien = 0;
        std::string x;
        for (size_t i = 0; i < q.acteurs.size(); i++) {
            const auto& a = q.acteurs[i];
            if (a.genre != prise::Ped || !a.e || a.piste < 0) continue;
            const auto* e = q.etatA(q.P->pistes[size_t(a.piste)].peds);
            if (!e || e->place < -1) continue;
            const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, a.e, false);
            const bool la = a.auto_ >= 0 && v == q.acteurs[size_t(a.auto_)].e;
            if (la) { bien++; continue; }
            const auto qui = a.auto_ >= 0 ? vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, q.acteurs[size_t(a.auto_)].e, a.place) : Entite{};
            int lui = -1;
            for (size_t k = 0; k < q.acteurs.size() && qui; k++) if (q.acteurs[k].e == qui) lui = int(k);
            Vec o, r;
            place::lire(a.e, o, r);
            x += format(" | acteur %d piste %u (inventé %d), auto %d place %d, montré %d, essais %d, à %.1f %.1f %.1f, ailleurs %d ; sa place est prise par %s %d (piste %d)", int(i), q.P->pistes[size_t(a.piste)].id, q.P->pistes[size_t(a.piste)].invente, a.auto_, a.place, a.montre, a.essaisAssis,
                        double(o.x), double(o.y), double(o.z), bool(v), qui ? "l'acteur" : "personne", lui, lui >= 0 ? q.acteurs[size_t(lui)].piste : -1);
        }
        int roulent = 0, vides = 0;
        std::string w;
        for (const auto& p : q.P->pistes) {  // et les voitures qui roulent sans personne
            if (p.genre != prise::Voiture || p.joue < 0 || !q.vivante(p, q.tv) || !q.acteurs[size_t(p.joue)].montre) continue;
            Vec o, r, o2, r2;
            q.placeA(p, q.tv, o, r), q.placeA(p, std::max(p.debut, q.tv - 0.5f), o2, r2);
            const float d = std::sqrt(lecture::d2(o, q.regard));
            if (lecture::d2(o, o2) < 1 || d > 250) continue;
            roulent++;
            if (vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, q.acteurs[size_t(p.joue)].e, -1)) continue;
            vides++;
            int c = -1;
            for (const auto& t : p.conduite) if (q.tv >= t.de && q.tv < t.a) c = t.ped;
            w += format(" | vide : piste %u à %.0f m, sorte %d, modèle %llx, conducteur prévu %d%s", p.id, double(d), q.sorte(p.modele), p.modele, c < 0 ? -1 : int(q.P->pistes[size_t(c)].id), c < 0 ? "" : q.P->pistes[size_t(c)].acteur < 0 ? " pas encore là" : " là");
        }
        return format("%d bien assis, %ld redits ; %d voitures roulent, %d vides", bien, q.sieges, roulent, vides) + w + x;
    }
    if (o == "manque") {  // manque : qui manque près de la caméra, et ce que font ceux que l'on tient
        if (!lecture::g_l) return "pas de lecteur";
        auto& q = *lecture::g_l;
        int m[3][3]{}, pied[2]{}, assis[2]{}, sansVoiture[2]{}, autres = 0, joues[3]{}, crees[3]{};
        const auto dedans = [&](const lecture::Piste& p) { const auto* e = q.etatA(p.peds); return e && e->place >= -1 ? int(e->voiture) : 0; };
        for (const auto& p : q.P->pistes) {
            if (!q.vivante(p, q.tv) || p.acteur >= 0 || p.cles.empty()) continue;
            Vec a, b;
            q.placeA(p, a, b);
            const float d = lecture::d2(a, q.regard);
            const int k = d < 60 * 60 ? 0 : d < 150 * 150 ? 1 : 2;
            if (p.invente && k) continue;
            m[p.genre][k]++;
            if (p.genre == prise::Ped && k < 2) (dedans(p) ? assis : pied)[k]++;
        }
        for (const auto& a : q.acteurs) {
            if (!a.cree || !a.e) continue;
            crees[a.genre]++;
            if (a.piste < 0) { autres += a.genre == 0; continue; }
            joues[a.genre]++;
            if (a.genre) continue;
            const auto& p = q.P->pistes[size_t(a.piste)];
            if (const int v = dedans(p)) if (const auto i = q.P->parId.find(uint32_t(v)); i != q.P->parId.end() && q.P->pistes[size_t(i->second)].joue < 0) sansVoiture[lecture::d2(a.p, q.regard) < 150 * 150 ? 0 : 1]++;
        }
        return format("manquent à 60 m : %d personnages (%d assis), %d véhicules, %d objets ; à 150 m : %d (%d assis), %d, %d ; plus loin %d, %d, %d ; créés %d %d %d, jouent %d %d %d ; personnages sans leur voiture %d près, %d loin, sans rôle %d ; voitures en vol %d libres %d places %d", m[0][0], assis[0], m[1][0], m[2][0],
                      m[0][1], assis[1], m[1][1], m[2][1], m[0][2], m[1][2], m[2][2], crees[0], crees[1], crees[2], joues[0], joues[1], joues[2], sansVoiture[0], sansVoiture[1], autres, q.enVol[1], q.libres_[1], q.places150);
    }
    if (o == "devancer") { int v = 1; s >> v; lecture::g_devancer = v; return format("devancer %d", v); }
    if (o == "conduite") {  // conduite : les conducteurs gardés ou inventés, et ce qui manque à cet instant
        if (!lecture::g_l) return "pas de lecteur";
        auto& q = *lecture::g_l;
        int la = 0, seuls = 0;
        for (const auto& p : q.P->pistes) la += p.invente && p.joue >= 0, seuls += p.genre == prise::Voiture && p.joue >= 0 && q.sansPilote(p);
        return format("t %.2f, gardés %d, inventés %d dont %d là, repris pour leurs vêtements %d, deux-roues qui attendent %d ; manquent %d, à moins de 60 m %d, de 150 m %d, faute de place %d", double(q.t), q.P->restes, q.P->inventes, la, q.rhabilles, seuls, q.absents.tous, q.absents.proches, q.absents.enVue, q.absents.plafond);
    }
    if (o == "ecarts") {  // ecarts [n] : pour les n dernières images du jeu, l'écart entre notre rang et le sien, et celui retenu, par plages
        int n = 2000;
        s >> n;
        std::string r;
        long de = 0;
        const long f = affichage::g_n;
        for (long m = std::max(0L, f - std::min(n, 2000)); m <= f; m++) {
            const int a = affichage::g_ecarts[m % 2048], b = affichage::g_choisis[m % 2048];
            if (m == f || a != affichage::g_ecarts[(m + 1) % 2048] || b != affichage::g_choisis[(m + 1) % 2048]) r += format("%d/%d×%ld ", a, b, m - de + (de ? 0 : 1)), de = m;
        }
        return format("retard %.2f, dernière %ld : ", double(trace::g_retard), f) + r;
    }
    if (o == "ronde") {  // ronde : qui part et pourquoi, depuis l'ouverture du clip
        if (!lecture::g_l) return "pas de lecteur";
        auto& q = *lecture::g_l;
        int tenus[2]{}, donnes[2]{};
        for (const auto& a : q.acteurs) if (a.cree && a.e && a.genre < 2) (a.rendu ? donnes : tenus)[a.genre]++;
        return format("retirés %ld dont cédés %d ; rendus au jeu %d (gardés de force %d), repris %d, que le jeu a retirés %d, vidés %d ; détaillés %d sur %d (au pire %d) ; oubliés %d ; permis %d %d, ailleurs %d %d, tenus %d %d, donnés %d %d ; places de script %d (au pire %d), à l'aise %d ; perdus près %ld hors champ, %ld dans l'image, loin %ld et %ld",
                      lecture::g_otes, q.cedes, q.rendus, q.gardes, q.rappeles, q.partis, q.vides, q.details_, q.detailsMax, q.detailsPire, q.oublies, q.permis_[0], q.permis_[1], q.ailleurs[0], q.ailleurs[1], tenus[0], tenus[1], donnes[0], donnes[1], listes::placesDeScript(), q.serreAuPlus, int(lecture::AISE), lecture::g_pertes[0][0], lecture::g_pertes[0][1], lecture::g_pertes[1][0], lecture::g_pertes[1][1]);
    }
    if (o == "sous") {  // sous <x> <y> [autres couples] : ce que la sélection trouve à ces points de l'image (demi-hauteurs, 0 0 au milieu)
        if (!lecture::g_l) return "pas de lecteur";
        std::string r;
        LARGE_INTEGER a, b, f;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
        int n = 0;
        for (float x, y; s >> x >> y; n++) {
            std::vector<silhouette::Boucle> l;
            for (const auto& v : lecture::g_l->sousLaSouris({x, y}, l)) r += format("%d,%.1f ", v.piste, double(v.loin));
            r += "; ";
        }
        QueryPerformanceCounter(&b);
        return format("%.2f ms par point : ", double(b.QuadPart - a.QuadPart) * 1000 / double(f.QuadPart) / std::max(1, n)) + r;
    }
    if (o == "tenircases") {  // tenircases [<game+0x…> <valeur>]… : ces nombres du jeu gardent cette valeur à chaque image ; sans rien, plus aucun
        std::vector<cadence::CaseTenue> l;
        std::string ou;
        float v = 0;
        auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
        const auto* pe = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
        while (s >> ou >> v) {
            const uint64_t d = strtoull(ou.c_str() + (ou.rfind("game+", 0) == 0 ? 5 : 0), nullptr, 16);
            float x = 0;
            if (d < 0x5f41000 || d + 4 > pe->OptionalHeader.SizeOfImage || !vh::memRead(base + d, &x, 4)) return "case refusée : " + ou;
            l.push_back({reinterpret_cast<volatile float*>(base + d), v});
        }
        std::lock_guard<std::mutex> g(cadence::g_verrouCases);
        cadence::g_cases = l;
        return format("%d cases tenues", int(l.size()));
    }
    if (o == "forge") return format("%d armes faites, %d ratées, la dernière en %d images, %d porteurs sous l'eau ; %d chapeaux tombés, %d ratés", lecture::g_forgees, lecture::g_forgesRatees, lecture::g_forgeAttente, lecture::g_noyes, lecture::g_chapeaux, lecture::g_chapeauxRates);
    if (o == "retirer") {  // retirer <a> <b> : une entité née de « naitre »
        Entite e{};
        s >> e.a >> e.b;
        return format("retirée %d", int(vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) && lecture::supprimer(e)));
    }
    if (o == "alleger") {  // alleger <a> <b> [0|1] : la pièce dont le jeu n'a que 150 places ; 0 la retire, 1 la remet
        Entite e{};
        int v = -1;
        s >> e.a >> e.b >> v;
        const int avant = allege::a(e), fait = v < 0 ? -1 : v ? allege::remettre(e) : allege::retirer(e);
        return format("fautes %ld à %llx, prêt %d, libres %d, avant %d, fait %d, après %d", allege::g_fautes, (unsigned long long)allege::g_ouFaute, allege::pret(), allege::libres(), avant, fait, allege::a(e));
    }
    if (o == "flash") return s >> lecture::g_flash[0] >> lecture::g_flash[1], format("flash %.2f + %.2f", double(lecture::g_flash[0]), double(lecture::g_flash[1]));  // flash <force à 0 %> <gain>
    if (o == "essai") return s >> lecture::g_essai, format("essai %d, %d panneaux arrachés dessinés d'après leurs points", lecture::g_essai, tole::g_parPoints.exchange(0)) + ecartsTole();
    if (o == "minpas") return s >> vfx::g_minPas, format("%g", double(vfx::g_minPas));
    if (o == "degrade") return format("haut %.3f ; posés %.3f %.3f %.3f ; état %d %d", double(ambiance::g_degrade.haut), double(ambiance::g_degrade.nous ? ambiance::g_degrade.nous[3] : 0), double(ambiance::g_degrade.nous ? ambiance::g_degrade.nous[4] : 0), double(ambiance::g_degrade.nous ? ambiance::g_degrade.nous[5] : 0), ambiance::g_degrade.etat.load(), int(ambiance::g_degrade.pose));
    if (o == "tc") {  // tc <variable>[=<valeur>|=x] … : les réglages d'image du jeu, par le numéro de leur nom
        std::string m, r;
        while (s >> m) {
            const uint32_t h = strtoul(m.c_str(), nullptr, 16);
            if (const size_t e = m.find('='); e != std::string::npos && vh::timecycleVarSet && vh::timecycleVarClear) m[e + 1] == 'x' ? void(vh::timecycleVarClear(h)) : void(vh::timecycleVarSet(h, float(atof(m.c_str() + e + 1))));
            float v = 0;
            r += vh::timecycleVarGet && vh::timecycleVarGet(h, &v) ? format("%08x %g | ", h, double(v)) : format("%08x - | ", h);
        }
        return r;
    }
    if (o == "vfx") {  // vfx : le moteur d'effets ; vfx pose <clé> <nom ou 0x…> <x y z> [<taille> [<r v b a> [<rx ry rz>]]] ; vfx regle <clé> <quoi> <valeur> ; vfx ote [<clé>]
        std::string v;
        if (!(s >> v)) {
            std::string x = format("vfx : %s, horloge %d, %ld fautes, %ld refusés, %d joués, porte %d (détour %d, %ld bloqués), %ld nés d'un autre (relais %d %d), %zu recettes teintées", vfx::g_pourquoi, int(vfx::g_horloge), long(vfx::g_fautes), long(vfx::g_refuses), int(vfx::g_nJoues), int(vfx::g_fermee), int(vfx::g_crochetPorte > 0), long(vfx::g_bloques), long(vfx::g_nes), vfx::g_crochetPartir, vfx::g_relais ? vfx::g_relais->crochet : 0, vfx::g_teintees.size());
            std::lock_guard<std::mutex> l(vfx::g_essaisVerrou);
            vfx::Tableau t;
            const bool la = t.lire();
            for (const auto& e : vfx::g_essais)
                x += format(" | %llu %08x état %d rang %d pas %.4f vécu %.2f%s", (unsigned long long)e.cle, e.effet, e.etat, e.p.rang, double(e.pas), e.vecu,
                            la && e.p.la(t) ? format(" jeu %d âge %.2f/%.2f particules %u %u", vfx::etat(e.p.e), double(vfx::en<float>(e.p.e, 0xC3C)), double(vfx::en<float>(e.p.e, 0x2A8)), vfx::en<uint32_t>(e.p.e, 0x2B8), vfx::en<uint32_t>(e.p.e, 0x2BC)).c_str() : " absent");
            return x;
        }
        if (v == "clip") {  // ceux du clip ouvert
            if (!lecture::g_l) return "lecteur fermé";
            const auto& q = *lecture::g_l;
            const auto dire = [&](const vfx::Vie& w, uint32_t h, int de) { return format(" | %08x piste %d à %.2f, tour %u, rang %d%s", h, de, double(w.te), w.tour, w.p.rang, w.p.e ? format(", état %d, particules %u", vfx::etat(w.p.e), vfx::en<uint32_t>(w.p.e, 0x2B8)).c_str() : ""); };
            std::string x = format("à %.2f : %zu effets, %zu de roues, %ld en vie, %zu enfants, prêts %d", double(q.tv), q.P->particules.size(), q.P->roues.size(), q.effetsLa, q.petits.l.size(), int(q.effetsPrets));
            for (const auto& e : q.P->particules) if (e.vie.phase == vfx::Vie::La) x += dire(e.vie, e.effet, e.porteur);
            for (const auto& e : q.P->roues) if (e.vie.phase == vfx::Vie::La) x += dire(e.vie, 0, e.piste);
            return x;
        }
        if (v == "ecoute") {  // vfx ecoute 1|0 : ce que le jeu demande, et si on l'a laissé faire
            if (int q = 0; s >> q) {
                vfx::g_noter = false;
                if (q) for (int i = 0; i < 512; i++) vfx::g_notes[i] = 0, vfx::g_combien[i] = 0;
                return vfx::g_noter = q != 0, "noté";
            }
            std::string x = "demandes";
            for (int i = 0; i < 512; i++)
                if (const uint64_t k = vfx::g_notes[i]) x += format(" | %08x %s porte %u laissé %u : %d (verdict %d)", uint32_t(k >> 32), vfx::nomDe(uint32_t(k >> 32)).c_str(), uint32_t(k) >> 1, uint32_t(k) & 1, vfx::g_combien[i].load(), vfx::verdict(uint32_t(k >> 32)));
            return x;
        }
        if (v == "liste") {  // vfx liste <morceau de nom> : parmi tous ceux que le jeu a chargés
            std::string q, x;
            s >> q;
            int n = 0, la = 0;
            for (uint32_t i = 0; i < 20000; i++) if (const std::string nom = vfx::nomDuRang(i); !nom.empty()) if (n++, nom.find(q) != std::string::npos && ++la <= 400) x += " " + nom;
            return format("%d chargés, %d trouvés :", n, la) + x;
        }
        if (int q; v == "anciens") return s >> q, vfx::g_anciens = q != 0, format("anciens %d", int(vfx::g_anciens));
        std::lock_guard<std::mutex> l(vfx::g_essaisVerrou);
        uint64_t cle = 0;
        s >> cle;
        if (v == "ote") return std::erase_if(vfx::g_essais, [&](const auto& e) { if (cle && e.cle != cle) return false; if (e.p.rang >= 0) vfx::g_pas[e.p.rang] = -1; return true; }), "ôté";
        if (v == "pose" || v == "coup") {
            std::string nom;
            vfx::Essai e;
            Vec p{}, r{};
            s >> nom >> p.x >> p.y >> p.z >> e.r.taille;
            for (float& c : e.r.teinte) if (float q; s >> q) c = q;
            s >> r.x >> r.y >> r.z;
            if (!s) s.clear();
            if (e.r.taille <= 0) e.r.taille = 1;
            e.cle = cle, e.uneFois = v == "coup", e.effet = nom.rfind("0x", 0) == 0 ? uint32_t(strtoul(nom.c_str(), nullptr, 16)) : vfx::numeroDe(nom.c_str());
            e.r.ou = vfx::repere(p, r);
            std::erase_if(vfx::g_essais, [&](const auto& q) { return q.cle == cle; });
            vfx::g_essais.push_back(e);
            return format("%08x posé", e.effet);
        }
        if (v == "regle") {
            std::string quoi;
            for (auto& e : vfx::g_essais) if (e.cle == cle && (s >> quoi)) {
                if (quoi == "pas") s >> e.pas;
                if (quoi == "taille") s >> e.r.taille;
                if (quoi == "teinte") for (float& c : e.r.teinte) s >> c;
                if (quoi == "ou") { Vec p{}, r{}; s >> p.x >> p.y >> p.z >> r.x >> r.y >> r.z; e.r.ou = vfx::repere(p, r); }
                if (int i, x; quoi == "evo" && s >> i >> x && i >= 0 && i < 12) e.r.evo[i] = uint8_t(x);
                if (int i; quoi == "facteur" && s >> i && i >= 0 && i < 4) s >> e.r.facteurs[i], e.r.lesquels = uint8_t(e.r.lesquels | 1 << i);
                return "réglé";
            }
            return "pas trouvé";
        }
        return "?";
    }
    if (o == "trace") {  // trace [<retard>] : le dessin dans l'image du jeu
        int n = -1;
        if (s >> n && n >= 0 && n < 4) trace::g_retard = n;
        return format("trace : prêt %d, %ld images, %ld ratées, retard %d, %dx%d, %s", int(trace::pret()), trace::g_montres.load(), trace::g_ratees.load(), trace::g_retard.load(), int(trace::g_large), int(trace::g_haut), trace::g_pourquoi)
             + format("\n  affichage : crochet %d, refus %d, image du jeu %ld, affichée %ld, %.2f par image, repère %ld=%ld, %ld repères (%ld justes, %ld à côté), %ld sans, décalage %d, vise %.2f sur %ld, écarts %.2f %.2f", affichage::g_crochet, int(affichage::g_refus), affichage::g_n.load(), affichage::g_j.load(), 1 / affichage::g_ancre.pas, affichage::g_ancre.j, affichage::g_ancre.n, affichage::g_ancres.load(), affichage::g_justes.exchange(0), affichage::g_fausses.exchange(0), affichage::g_egales.load(), affichage::g_decalage.load(), trace::g_vise, trace::g_rang.load(), double(affichage::g_dernier[0]), double(affichage::g_dernier[1]))
             + format("\n  masque : crochet %d, refus %d, %ld recopiées, %ld montrées, %ld par une voisine, %ld sans", masque::g_crochet, int(masque::g_refus), masque::g_faites.load(), trace::g_exactes.load(), trace::g_voisines.load(), trace::g_replis.load()) + "\n  surlignage isolé " + std::to_string(isole::g_etat) + " " + isole::g_pourquoi;
    }
    if (o == "masque") { int n = 0; s >> n, masque::g_permis = n != 0; return n ? "forme exacte" : "surlignage du jeu"; }  // au prochain choix
    if (o == "devant") { int n = 0; s >> n, focus::g_force = n != 0; return n ? "le jeu compte comme devant" : "comme Windows le dit"; }
    if (o == "film") {  // film : où en est l'export ; film pas <secondes> : le temps du jeu avance de tant par image (négatif : tout seul)
        std::string v;
        double x = -1;
        if (s >> v && v == "pas") s >> x, x > 0 ? cadence::prendre() : cadence::rendre(), cadence::mener(float(x));
        if (v == "dlss5") return format("DLSS 5 : trouvé %d, mis %d, état %ld, %ld images à %.2f, refus %d, lieu %p", neuronal::g_etat, int(neuronal::g_mis), neuronal::g_inter ? long(neuronal::g_inter[0]) * 10 + neuronal::g_inter[neuronal::g_lance] : neuronal::g_marche ? long(*neuronal::g_marche) : -1, neuronal::vues(), double(neuronal::g_force), neuronal::g_refus, static_cast<void*>(neuronal::g_lieu));
        return format("horloge %d %s, %ld images menées, pas %.6f ; ouvert %d, tourne %d, décidées %ld, ramassées %ld, écrites %ld ; %ld attentes, %ld trous, %ld perdues ; rang %ld ; retenu par : scène %ld, saut %ld, traces %ld, effets %ld, cuisson %ld, absents %ld, tenues %ld ; %s", cadence::g_etat, cadence::g_pourquoi, long(cadence::g_images), double(cadence::g_pas), int(film::g_ouvert), int(film::g_tourne),
                      long(film::g_decidees), long(film::g_ramassees), long(film::g_ecrites), long(film::g_attentes), long(film::g_trous), long(film::g_videes), film::g_rangVu,
                      film::g_raisons[0], film::g_raisons[1], film::g_raisons[2], film::g_raisons[3], film::g_raisons[4], film::g_raisons[5], film::g_raisons[6], film::g_erreur.c_str()) +
               format(" ; à l'image %ld (là %d, au pire %d, abandonnés %d) ; fichiers %d, %ld calages en %ld ms ; caméra au pire à %.4f m, prise %ld fois, %ld images ramassées trop tôt", film::g_raisons[7], lecture::g_l ? lecture::g_l->guettes : 0, lecture::g_l ? lecture::g_l->guettesPire : 0,
                      lecture::g_l ? lecture::g_l->lasses : 0, int(film::g_fichiers), long(film::g_calages), long(film::g_msFichiers),
                      lecture::g_l ? double(lecture::g_l->camPire) : 0, long(film::g_reprises), long(film::g_tropTot));
    }
    if (o == "tracer") return lecture::g_tracer = !lecture::g_tracer, lecture::g_tracer ? "trace oui" : "trace non";
    if (o == "suivi") {  // suivi <piste, depuis 0> : note chacun de ses passages ; suivi seul : les dit
        int n = -1;
        if (s >> n) return lecture::g_suivis.clear(), lecture::g_suivi = n, "noté";
        std::string x;
        lecture::g_suivi = -1;
        for (auto& q : lecture::g_suivis) { for (float v : q) x += format("%.6f ", double(v)); x += "| "; }
        return x;
    }
    if (o == "derives") {  // derives : ceux que le jeu a déplacés depuis la dernière fois qu'on l'a demandé, au pire de combien, et combien de fois
        if (!lecture::g_l) return "lecteur fermé";
        std::string x = format("t %.2f", double(lecture::g_l->tv));
        for (lecture::Acteur& a : lecture::g_l->acteurs) {
            if (a.derives) x += format(" | piste %d genre %d, %.2f m, %d fois, à %.0f m, figé %d, têtu %d", a.piste, int(a.genre), double(a.derive), a.derives, double(std::sqrt(lecture::d2(a.p, lecture::g_l->regard))), int(a.gele), int(a.sansGel));
            a.derives = 0, a.derive = 0;
        }
        return x;
    }
    if (o == "objet") {  // objet <modèle hex> <x> <y> <z> : fait naître un objet, et dit son entité (à supprimer ensuite)
        std::string h;
        Vec p{};
        Entite e{};
        s >> h >> p.x >> p.y >> p.z;
        if (!vh::spawnObject || !vh::spawnObject(strtoull(h.c_str(), nullptr, 16), p, &e)) return "refusé";
        return format("entité %llu %llu", (unsigned long long)e.a, (unsigned long long)e.b);
    }
    if (o == "rayon") {  // rayon <x y z> <x y z> : ce qu'un tir de l'un vers l'autre touche en premier (la page le demande par « lire sonder »)
        Vec a{}, b{}, ou{};
        Entite quoi{};
        s >> a.x >> a.y >> a.z >> b.x >> b.y >> b.z;
        if (!tirs::toucher(a, b, vh::appel<Entite>(jeu::PLAYER_PED_ID), ou, quoi)) return "rien";
        return format("%.3f %.3f %.3f ; %llu %llu", double(ou.x), double(ou.y), double(ou.z), (unsigned long long)quoi.a, (unsigned long long)quoi.b);
    }
    if (o == "plier") {  // plier <a> <b> <os> <x> <y> <z> : pose une fois un os d'un objet, pour voir si le jeu le laisse là
        Entite e{};
        int i = 0;
        float x = 0, y = 0, z = 0;
        s >> e.a >> e.b >> i >> x >> y >> z;
        std::vector<squelette::Os> v(squelette::OS_CARTE);
        int pr = 0;
        const int n = squelette::lire(e, v.data(), int(v.size()), &pr);
        uint8_t* q = squelette::deGarde(e);
        if (!q || i < 0 || i >= n) return format("%d os, squelette %p", n, (void*)q);
        v[size_t(i)].p[0] = x, v[size_t(i)].p[1] = y, v[size_t(i)].p[2] = z;
        squelette::remettre(q, v.data(), n);
        return format("%d os, squelette %p, posé", n, (void*)q);
    }
    if (o == "ecarter") {  // ecarter <0|1> <piste>… : ces pistes de la prise ne sont pas jouées (à dire avant qu'elles n'apparaissent)
        int oui = 1, k = 0;
        s >> oui;
        if (!lecture::g_l) return "lecteur fermé";
        for (uint32_t id; s >> id;) for (lecture::Piste& p : lecture::g_l->P->pistes) if (p.id == id) p.ecartee = oui, k++;
        return format("%d pistes", k);
    }
    if (o == "plies") {  // plies : les objets dont la prise garde les os : qui les joue, et de combien leurs os sont loin de ce qu'elle veut
        if (!lecture::g_l) return "lecteur fermé";
        auto& L_ = *lecture::g_l;
        std::string x = format("t %.2f, crochet %d, %d poses remises après la physique", double(L_.tv), squelette::g_crochetCorps, squelette::g_corpsPlies.exchange(0));
        for (size_t i = 0; i < L_.P->pistes.size(); i++) {
            const lecture::Piste& p = L_.P->pistes[i];
            if (p.genre != prise::Objet || p.poses.empty()) continue;
            x += format(" | %u : joue %d, %zu poses de %.2f à %.2f, écartée %d, racine %d, morceaux %zu", p.id, p.joue, p.poses.size(), double(p.poses.front().t), double(p.poses.back().t), int(p.ecartee), p.racine, p.arraches.size());
            if (p.joue < 0) continue;
            const lecture::Acteur& a = L_.acteurs[size_t(p.joue)];
            uint8_t* q = squelette::deGarde(a.e);
            squelette::Voulue* w = squelette::g_banques[squelette::g_devant].chercher(q);
            squelette::Os v[squelette::OS_CARTE];
            int pr = 0;
            const int n = squelette::lire(a.e, v, squelette::OS_CARTE, &pr);
            x += format(", créé %d, squelette %p, voulu %d os, refait par le jeu %d, a %d os, écart %.3f", int(a.cree), (void*)q, w ? w->n : -1, w ? int(w->passee) : -1, n, w && w->n == n ? double(squelette::ecart(w->os.data(), v, n)) : -1.0);
        }
        return x;
    }
    if (o == "prets") {  // prets : les personnages montrés à moins de 80 m que le jeu ne dit pas prêts à être dessinés
        if (!lecture::g_l || !lecture::g_l->P) return "rien";
        std::string x;
        int n = 0, non = 0;
        for (const lecture::Acteur& a : lecture::g_l->acteurs) {
            Vec p, u;
            if (a.genre != prise::Ped || !a.e || !a.montre || a.piste < 0 || !place::lire(a.e, p, u) || lecture::d2(p, lecture::g_l->regard) > 80 * 80) continue;
            n++;
            if (vh::appel<bool>(jeu::IS_PED_READY_TO_RENDER, a.e)) continue;
            non++;
            if (x.size() < 5000) x += format(" | piste %d %s modele %llx, %zu pieces, %d entrees, visible %d, a %.2f %.2f %.2f", a.piste, a.cree ? "cree" : "vrai", (unsigned long long)a.modele, allure::pieces(a.e).size(), allure::liste(a.e), int(vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, a.e)), double(p.x), double(p.y), double(p.z));
        }
        return format("%d pas prets sur %d", non, n) + x;
    }
    if (o == "grouper") return s >> allure::g_grouper, format("tenues : %d", allure::g_grouper);  // grouper <0|1|2> : voir g_grouper
    if (o == "rue") {  // rue <rayon> : la liste de tenues de ceux de la rue, et combien de pièces elle leur donne
        float r = 60;
        s >> r;
        static std::vector<Entite> t(4096);
        const int n = listes::toutes(0, t.data(), int(t.size()));
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        std::string x;
        for (int i = 0; i < n && x.size() < 60000; i++) {
            const Entite e = t[size_t(i)];
            if (prise::Enregistreur::distance2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), ici) > r * r) continue;
            allure::Cle k[64];
            const int m = allure::liste(e, k, 64);
            x += format("\n%llx pièces %zu liste %d", (unsigned long long)vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), allure::pieces(e).size(), m);
            for (int j = 0; j < std::min(m, 3); j++) { x += " "; for (uint8_t b : k[j].k) x += format("%02x", b); }
            uint32_t h = 0;
            for (const allure::Piece& p : allure::pieces(e)) h += p.objet * 2654435761u ^ p.lot;
            x += format(" somme %08x", h);
        }
        return x;
    }
    if (o == "catalogue") {  // catalogue <piste> <tenue>... : essaie sur ce passant du clip des tenues du catalogue du jeu ; laquelle lui donne ce qu'il portait
        size_t i = 0;
        s >> i;
        if (!lecture::g_l || !lecture::g_l->P || i >= lecture::g_l->P->pistes.size()) return "lecteur fermé";
        const lecture::Piste& q = lecture::g_l->P->pistes[i];
        if (q.acteur < 0 || q.tenues.empty()) return "personne";
        const Entite e = lecture::g_l->acteurs[size_t(q.acteur)].e;
        const std::vector<allure::Piece> veut = q.tenues.front().second;
        allure::Cle k[64];
        const auto ne = allure::g_nes.find(q.modele);
        if (ne == allure::g_nes.end()) return "modèle jamais vu naître";
        k[0] = ne->second;
        std::string x = format("modèle %llx, veut %zu, lot ", (unsigned long long)q.modele, veut.size());
        for (int j = 4; j < 12; j++) x += format("%02x", k[0].k[j]);
        for (std::string h; s >> h;) {
            const uint32_t v = _byteswap_ulong(uint32_t(strtoul(h.c_str(), nullptr, 16)));
            memcpy(k[0].k, &v, 4);
            const ULONGLONG de = GetTickCount64();
            alignas(16) uint8_t c[16]{};
            memcpy(c, k[0].k, 12);
            const int avant = allure::la(c);
            const bool demandee = avant != 1 && allure::vouloir(c);
            while (demandee && allure::la(c) != 1 && GetTickCount64() - de < 1200) vh::scriptWait(0);
            const int apres = allure::la(c);
            const bool ok = apres == 1 && allure::mettre(e, k[0].k, false);
            if (demandee) allure::plusVouloir(c);
            x += format(" [%d %d %d]", avant, int(demandee), apres);
            size_t n = 0;
            int manque = -1, trop = -1;
            ULONGLONG la = 0;
            for (int w = 0; ok && w < 40; w++) {
                vh::scriptWait(0);
                const auto a = allure::pieces(e);
                n = a.size(), manque = allure::Habilleur::absentes(veut, a), trop = allure::Habilleur::absentes(a, veut);
                if (!manque && !trop) { la = GetTickCount64() - de; break; }
            }
            x += format(" | %s ok %d pièces %zu manque %d trop %d en %llu", h.c_str(), int(ok), n, manque, trop, la);
            if (!manque && !trop && ok) break;
        }
        return x;
    }
    if (o == "tasser") {  // tasser <piste> : garder sa tenue et la lui remettre d'un bloc, et ce que le jeu en dit
        size_t i = 0;
        s >> i;
        if (!lecture::g_l || !lecture::g_l->P || i >= lecture::g_l->P->pistes.size() || lecture::g_l->P->pistes[i].acteur < 0) return "personne";
        const Entite e = lecture::g_l->acteurs[size_t(lecture::g_l->P->pistes[i].acteur)].e;
        allure::Cle k[64];
        const int n = allure::liste(e, k, 64);
        std::string x = format("liste %d, pièces %zu, essais %d ;", n, allure::pieces(e).size(), lecture::g_l->P->pistes[i].rattrape);
        for (int j = 0; j < std::min(n, 3); j++) { x += " "; for (uint8_t b : k[j].k) x += format("%02x", b); }
        const uint32_t t = vh::outfitSave ? vh::outfitSave(e) : 0;
        const int ok = t ? int(allure::mettreTenue(e, t)) : -1;
        x += format(" ; gardée %x, remise %d, liste %d", t, ok, allure::liste(e));
        if (t) allure::porter(e, t);
        return x;
    }
    if (o == "surmoi") {  // surmoi : ce que porte le joueur, et ce que le jeu en a chargé
        const Entite e = moi();
        const std::vector<allure::Piece> t = allure::pieces(e);
        std::string x = format("%zu portées, liste %d, prêt %d", t.size(), allure::liste(e), int(vh::appel<bool>(jeu::IS_PED_READY_TO_RENDER, e)));
        for (const allure::Piece& z : t) {
            alignas(16) uint8_t k[16]{};
            const bool su = allure::cle(e, z, k);
            x += format(" | %08x %08x %d", z.objet, z.lot, su ? int(allure::la(k)) : -1);
        }
        return x;
    }
    if (o == "manquantes") {  // manquantes <piste> [1] : les pièces que ce passant n'a pas, si le jeu les a sous la main ; 1 : les lui remettre
        size_t i = 0;
        int faire = 0;
        s >> i >> faire;
        if (!lecture::g_l || !lecture::g_l->P || i >= lecture::g_l->P->pistes.size()) return "lecteur fermé";
        const lecture::Piste& q = lecture::g_l->P->pistes[i];
        if (q.acteur < 0 || q.tenues.empty()) return "personne";
        const Entite e = lecture::g_l->acteurs[size_t(q.acteur)].e;
        const std::vector<allure::Piece> t = allure::pieces(e);
        std::string x = format("piste %zu, %zu portées, liste %d", i, t.size(), allure::liste(e));
        for (const allure::Piece& z : q.tenues.front().second) {
            if (std::find(t.begin(), t.end(), z) != t.end()) continue;
            alignas(16) uint8_t k[16]{};
            const bool su = allure::cle(e, z, k);
            x += format(" | %08x lot %08x connue %d là %d", z.objet, z.lot, int(su), su ? int(allure::la(k)) : -1);
            if (faire == 2 && su && !allure::la(k)) x += format(" voulue %d", int(allure::vouloir(k)));
            else if (faire && su) x += format(" mise %d", int(allure::mettre(e, k, true)));
        }
        for (const allure::Piece& z : t) if (allure::Habilleur::absentes({z}, q.tenues.front().second)) x += format(" | en trop %08x lot %08x", z.objet, z.lot);
        return x;
    }
    if (o == "habits") {  // habits <rayon> : ce que porte chacun, à relire pour voir ce qui va et vient
        float r = 40;
        s >> r;
        if (!lecture::g_l || !lecture::g_l->P) return "lecteur fermé";
        std::string x = format("t %.3f", double(lecture::g_l->tv));
        for (const lecture::Acteur& a : lecture::g_l->acteurs) {
            Vec p, u;
            if (a.genre != prise::Ped || !a.e || !a.montre || a.piste < 0 || x.size() > 60000 || !place::lire(a.e, p, u)) continue;
            const float d = std::sqrt(lecture::d2(p, lecture::g_l->regard));
            if (d > r) continue;
            const lecture::Piste& q = lecture::g_l->P->pistes[size_t(a.piste)];
            const std::vector<allure::Piece> t = allure::pieces(a.e);
            uint32_t somme = 0;
            for (const allure::Piece& z : t) somme ^= z.objet * 2654435761u;
            const int voulues = q.tenues.empty() ? 0 : int(q.tenues.front().second.size()), manque = q.tenues.empty() ? 0 : allure::Habilleur::absentes(q.tenues.front().second, t);
            x += format(" | %d %.0f m %s pieces %zu voulues %d manque %d liste %d somme %x a %.2f %.2f %.2f", a.piste, double(d), a.cree ? "cree" : "vrai", t.size(), voulues, manque, allure::liste(a.e), somme, double(p.x), double(p.y), double(p.z));
        }
        return x;
    }
    if (o == "vetements") {  // vetements : qui tient les places de la réserve du jeu (1300)
        int n = 0, p = 0, entrees = 0, na = 0, pa = 0, la = 0, vus = 0, caches = 0;
        static std::vector<decltype(lecture::Piste::e)> t(4096);
        const int tous = listes::toutes(0, t.data(), int(t.size()));
        for (int i = 0; i < tous; i++) {
            const int x = int(allure::pieces(t[size_t(i)]).size()), y = std::max<int>(0, allure::liste(t[size_t(i)]));
            const bool nous = lecture::g_l && lecture::g_l->parEntite.count(prise::Enregistreur::cle(t[size_t(i)]));
            (nous ? n : na)++, (nous ? p : pa) += x, (nous ? entrees : la) += y;
            if (nous) (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, t[size_t(i)]) ? vus : caches)++;
        }
        return format("libres %d ; au clip %d personnages (%d visibles, %d caches), %d pieces, %d entrees ; a la rue %d, %d pieces, %d entrees ; catalogue %d dont %d exactes, %d essayées ; copies %zu, portees %zu, a rendre %zu, %d groupes, %d perdues, %d remises ; au plus juste %d, promises %d, urgences %d ; rattrapages %d finis, %zu en cours, %d pieces", allure::placesDeVetements(), n, vus, caches, p, entrees, na, pa, la, allure::g_cataloguees, allure::g_exactes, allure::g_essayees, allure::g_copies.size(), allure::g_portees.size(), allure::g_aRendre.size(), allure::g_groupes, allure::g_perdues, allure::g_remises, lecture::g_vetementsAuPlus, allure::g_promises, lecture::g_l ? lecture::g_l->urgences : 0, lecture::g_l ? lecture::g_l->rattrapes : 0, lecture::g_l ? lecture::g_l->rattrapages.size() : size_t(0), lecture::g_l ? lecture::g_l->rattrapesPieces : 0);
    }
    if (o == "guettes") {  // guettes : ceux que l'export attend, ce qui leur manque (guetter), depuis quand
        if (!lecture::g_l || !lecture::g_l->P) return "rien";
        lecture::Lecteur& q = *lecture::g_l;
        const ULONGLONG m = GetTickCount64();
        std::string t = format("vetements %d, numeros %d, places %d, a faire %zu, en vol %d, departs %d, attendu %.1f s, credit %.1f | ", allure::placesDeVetements(), listes::numerosLibres(), listes::placesDeScript(), lecture::aFaire.size(), lecture::enAttente, q.departs, double(q.attenteTotale) / 1000, q.credit);
        t += format("permis %d/%d, crees %d/%d, cedes %d, rendus %d, partis %d | ", q.permis_[0], q.permis_[1], q.crees[0], q.crees[1], q.cedes, q.rendus, q.partis);
        for (size_t i = 0; i < q.P->pistes.size() && t.size() < 6000; i++) {
            const lecture::Piste& p = q.P->pistes[i];
            if (!p.manque || (!p.guette && !p.lasse)) continue;
            decltype(q.regard) u, r;
            q.placeA(p, u, r);
            t += format("%zu genre %d %c%c %.0f m %s %.1f s modele %llx essais %d retenter %d demandee %d orpheline %d invente %d nu %d acteur %d | ", i, int(p.genre), p.manque, p.parti, std::sqrt(lecture::d2(u, q.regard)), p.lasse ? "lasse" : "attend",
                        p.guette ? double(m - p.guette) / 1000 : 0, (unsigned long long)p.modele, int(p.essais), p.retenter > m ? int(p.retenter - m) : 0, p.demandee, p.orpheline, p.invente, p.nu, p.acteur);
        }
        return t;
    }
    if (o == "acteurs") {  // acteurs <genre> <rayon> : qui joue quoi autour de la caméra
        int g = 1;
        float r = 15;
        s >> g >> r;
        if (!lecture::g_l) return "lecteur fermé";
        std::string x = format("t %.2f", double(lecture::g_l->tv));
        for (size_t i = 0; i < lecture::g_l->acteurs.size() && x.size() < 200000; i++) {
            const lecture::Acteur& a = lecture::g_l->acteurs[i];
            Vec p, u;
            if (a.genre != g || !a.e || !place::lire(a.e, p, u)) continue;
            const float d = std::sqrt(lecture::d2(p, lecture::g_l->regard));
            if (d > r) continue;
            x += format(" | %d%s%s piste %d%s %.1f m, %s, vu %d, modèle %llx, à %.2f %.2f %.2f, portes %d %d (jeu %.2f), cuite %d, figé %d, %llu %llu", int(i), a.cree ? " créé" : " vrai", a.epaveDe >= 0 ? " épave" : a.doublure ? " doublure" : "", a.piste >= 0 ? int(lecture::g_l->P->pistes[size_t(a.piste)].id) : -1,
                        a.horsPrise ? " hors prise" : "", double(d), a.montre ? "montré" : "caché", int(vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, a.e)), (unsigned long long)a.modele, double(p.x), double(p.y), double(p.z),
                        g == 1 ? a.portes[0] : 0, g == 1 ? a.portes[1] : 0, g == 1 ? double(vh::appel<float>(jeu::GET_VEHICLE_DOOR_RATIO, a.e, 0)) : 0.0, a.cuite, int(a.gele), (unsigned long long)a.e.a, (unsigned long long)a.e.b);
        }
        return x;
    }
    if (o == "arraches") {  // arraches <piste de la voiture> : ses morceaux, s'ils sont détachés à cet instant, où, et ce que montrent leurs os dans le jeu
        size_t i = 0;
        s >> i;
        if (!lecture::g_l || !lecture::g_l->P || i >= lecture::g_l->P->pistes.size()) return "personne";
        auto& l = *lecture::g_l;
        const lecture::Piste& p = l.P->pistes[i];
        const Entite e = p.joue >= 0 ? l.acteurs[size_t(p.joue)].e : Entite{};
        std::string x = format("%zu morceaux", p.arraches.size());
        for (size_t k = 0; k < p.arraches.size(); k++) {
            const lecture::Arrache& m = p.arraches[k];
            const lecture::Piste& q = l.P->pistes[size_t(m.piste)];
            Vec u, r;
            lecture::placeEn(q, l.tv, u, r);
            const auto* t = p.etatTole.get();
            x += format("\n%zu piste %d t %.2f..%.2f detache %d (tole %d, os0 parti %d) à %.2f %.2f %.2f formes %zu tiennent %llx ; os", k, m.piste, double(m.t), double(q.fin), int(l.detache(p, k)), int(t != nullptr),
                        t && m.os[0] < t->partis.size() ? int(t->partis[m.os[0]]) : -1, double(u.x), double(u.y), double(u.z), m.formes.size(), (unsigned long long)m.tiennent);
            for (uint16_t j : m.os) x += format(" %d", int(j));
            x += ", dans le jeu :", x += squelette::objetDe(e, m.os.data(), int(m.os.size()));
        }
        return x;
    }
    if (o == "visage") {  // visage <acteur> <de> <à> : ses os tels qu'ils sont, et d'où vient leur place : r la prise, c complété, - le jeu
        int i = -1, de = 0, fin = 0;
        s >> i >> de >> fin;
        if (!lecture::g_l || i < 0 || size_t(i) >= lecture::g_l->acteurs.size()) return "personne";
        lecture::Acteur& a = lecture::g_l->acteurs[size_t(i)];
        if (!a.e || a.piste < 0) return "sans piste";
        const lecture::Piste& p = lecture::g_l->P->pistes[size_t(a.piste)];
        static std::vector<squelette::Os> os(squelette::MAX_OS);
        int pr = 0;
        const int n = squelette::lire(a.e, os.data(), int(os.size()), &pr);
        std::string x = format("riche %d %d chez %d forme %d %d mesure %.2f ; pièces", p.richeDe[0], p.richeDe[1], p.richeChez, p.richeForme[0], p.richeForme[1], double(p.richeK));
        for (const squelette::Partie& q : a.pieces) x += format(" %d:%08x", int(q.os), unsigned(q.marque));
        for (int j = de; j < std::min({n, fin, int(a.os.size())}); j++) {
            const int y = a.os[size_t(j)], z = size_t(j) < p.richeOs[0].size() ? p.richeOs[0][size_t(j)] : -2;
            const bool r = y >= 0 && size_t(y) < p.avant.size() && p.avant[size_t(y)].la, c = !r && z >= 0 && size_t(z) < p.riche[0].size() && p.riche[0][size_t(z)].la;
            const squelette::Os& u = os[size_t(j)];
            x += format("\n%d %s %d %d la %d p %.4f %.4f %.4f q %.3f %.3f %.3f %.3f", j, r ? "r" : c ? "c" : "-", y, z, int(u.la), double(u.p[0]), double(u.p[1]), double(u.p[2]), double(u.q[0]), double(u.q[1]), double(u.q[2]), double(u.q[3]));
            if (c) x += format(" / %.4f %.4f %.4f", double(p.riche[0][size_t(z)].p[0]), double(p.riche[0][size_t(z)].p[1]), double(p.riche[0][size_t(z)].p[2]));
        }
        return x;
    }
    if (o == "gestesde") {  // gestesde <acteur> : ses os, comparés à ceux de la prise à cet instant
        int i = -1;
        s >> i;
        if (!lecture::g_l || i < 0 || size_t(i) >= lecture::g_l->acteurs.size()) return "personne";
        auto& l = *lecture::g_l;
        lecture::Acteur& a = l.acteurs[size_t(i)];
        if (!a.e || a.piste < 0) return "sans piste";
        lecture::Piste& p = l.P->pistes[size_t(a.piste)];
        static std::vector<squelette::Os> os(squelette::MAX_OS);
        int pr = 0;
        const int n = squelette::lire(a.e, os.data(), int(os.size()), &pr);
        squelette::Partie q[squelette::MAX_PARTIES];
        const int np = squelette::parties(a.e, q);
        std::string x = format("poses %d, lue %d, prise %d os (%d du corps), ici %d (%d du corps), rangés %d, coupés %d ; parties", int(p.poses.size()), p.lue, int(p.avant.size()), int(p.premiers), n, pr, int(a.os.size()), l.gestesCoupes);
        for (int k = 0; k < np; k++) x += format(" %d", int(q[k].os));
        int sans = 0, loin = 0;
        for (int j = 0; j < n && j < int(a.os.size()); j++) {
            const int y = a.os[size_t(j)];
            if (y < 0 || size_t(y) >= p.avant.size() || !p.avant[size_t(y)].la || !os[size_t(j)].la) { sans++; continue; }
            const squelette::Os &u = os[size_t(j)], &w = p.avant[size_t(y)];
            const float d = std::sqrt((u.p[0] - w.p[0]) * (u.p[0] - w.p[0]) + (u.p[1] - w.p[1]) * (u.p[1] - w.p[1]) + (u.p[2] - w.p[2]) * (u.p[2] - w.p[2]));
            const float g = 114.6f * std::acos(std::min(1.f, std::fabs(u.q[0] * w.q[0] + u.q[1] * w.q[1] + u.q[2] * w.q[2] + u.q[3] * w.q[3])));
            if ((d > 0.008f || g > 2) && loin++ < 60) x += format(" | os %d (%d) %.3f m %.1f deg", j, y, double(d), double(g));
        }
        if (a.auto_ >= 0) {  // sa place par rapport à sa voiture, ici et dans la prise
            lecture::Acteur& v = l.acteurs[size_t(a.auto_)];
            Vec p1, r1, p2, r2, q1{}, s1{}, q2{}, s2{};
            place::lire(a.e, p1, r1), place::lire(v.e, p2, r2);
            q1 = p1, s1 = r1, q2 = p2, s2 = r2;
            l.placeA(p, q1, s1);
            if (v.piste >= 0) l.placeA(l.P->pistes[size_t(v.piste)], q2, s2);
            x += format(" | place ici %.3f %.3f %.3f (%.2f %.2f %.2f / %.2f %.2f %.2f), prise %.3f %.3f %.3f (%.2f %.2f %.2f / %.2f %.2f %.2f)", double(p1.x - p2.x), double(p1.y - p2.y), double(p1.z - p2.z), double(r1.x), double(r1.y), double(r1.z), double(r2.x), double(r2.y), double(r2.z),
                        double(q1.x - q2.x), double(q1.y - q2.y), double(q1.z - q2.z), double(s1.x), double(s1.y), double(s1.z), double(s2.x), double(s2.y), double(s2.z));
        }
        int diff = 0;
        float s0 = 0, s1 = 0;
        for (int j = 0; j < pr && size_t(j) < p.riche[0].size(); j++) {  // ses longueurs d'os, contre celles de sa pose complète
            if (!os[size_t(j)].la || !p.riche[0][size_t(j)].la) continue;
            const float *u = os[size_t(j)].p, *w = p.riche[0][size_t(j)].p, a0 = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]), a1 = std::sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
            s0 += a0, s1 += a1;
            if (std::fabs(a0 - a1) > 0.004f && diff++ < 40) x += format(" | long %d %.3f/%.3f", j, double(a0), double(a1));
        }
        {  // les os du corps que la prise n'a pas mais dont dépendent des os qu'elle a : ils suivent le jeu, et entraînent les autres
            squelette::Vue v;
            std::vector<squelette::Os> mo(squelette::MAX_OS);
            int pm = 0;
            const int nm = squelette::lire(a.e, mo.data(), int(mo.size()), &pm, true);
            if (squelette::ouvrir(squelette::tout(a.e), v)) {
                for (int j = 0; j < pr; j++) {
                    const int pa = v.parent(j);
                    auto tenu = [&](int k) { const int y = k >= 0 && size_t(k) < a.os.size() ? a.os[size_t(k)] : -1; return y >= 0 && ((size_t(y) < p.avant.size() && p.avant[size_t(y)].la) || (size_t(y) < p.riche[0].size() && p.riche[0][size_t(y)].la)); };
                    if (tenu(j) && pa >= 0 && !tenu(pa)) x += format(" | LIBRE %d parent de %d", pa, j);
                }
                for (const int j : {18, 20, 54, 56, 74, 80, 24, 60, 0, 1, 2, 3})
                    if (j < nm) x += format(" | en %d<%d: %.3f %.3f %.3f", j, v.parent(j), double(mo[size_t(j)].p[0]), double(mo[size_t(j)].p[1]), double(mo[size_t(j)].p[2]));
            }
        }
        x += format(" | longueurs %.3f ici, %.3f prise, %d différentes", double(s0), double(s1), diff);
        return x + format(" || %d sans vis-à-vis, %d de travers", sans, loin);
    }
    if (o == "absents") {  // absents <rayon> : ceux de la prise que le jeu n'a pas remis, et ce qui les retient
        float r = 60;
        s >> r;
        if (!lecture::g_l) return "lecteur fermé";
        const lecture::Lecteur& l = *lecture::g_l;
        std::string x = format("t %.2f ; créés %d %d %d sur %d %d %d ; en vol %d %d, libres %d %d", double(l.tv), l.crees[0], l.crees[1], l.crees[2], l.plafond(0), l.plafond(1), l.plafond(2), l.enVol[0], l.enVol[1], l.libres_[0], l.libres_[1]);
        for (size_t i = 0; i < l.P->pistes.size() && x.size() < 6000; i++) {
            const lecture::Piste& p = l.P->pistes[i];
            if (p.acteur >= 0 || !l.vivante(p, l.tv) || p.ecartee) continue;
            Vec q, u;
            l.placeA(p, q, u);
            const float d = std::sqrt(lecture::d2(q, l.regard));
            if (d <= r) x += format(" | piste %d genre %d à %.1f m, modèle %llx, demandé %d, essais %d, reprise dans %lld ms, attend %d", int(i), p.genre, double(d), (unsigned long long)p.modele, int(p.demandee), p.essais, p.retenter ? (long long)(p.retenter - GetTickCount64()) : 0ll, int(p.attendArme));
        }
        return x;
    }
    if (o == "bilan") {  // bilan <genre> : par modèle, combien la prise en veut, combien sont là, demandés, refusés, et si le modèle est chargé
        int g = 1;
        s >> g;
        int prises = -1, enTout = -1, script = -1, permis = -1;
        if (vh::poolCapacity) vh::poolCapacity(g, &prises, &enTout);
        if (vh::scriptSpawnCount) vh::scriptSpawnCount(g, &script, &permis);
        const std::string reserve = format("réserve %d sur %d, script %d sur %d, ", prises, enTout, script, permis);
        if (!lecture::g_l) return reserve + "lecteur fermé";
        const lecture::Lecteur& l = *lecture::g_l;
        struct B { int veut = 0, la = 0, demande = 0, essais = 0; };
        std::map<uint64_t, B> m;
        for (const lecture::Piste& p : l.P->pistes) {
            if (p.genre != g || p.ecartee || !l.vivante(p, l.tv)) continue;
            B& b = m[p.modele];
            b.veut++, b.la += p.acteur >= 0, b.demande += p.demandee, b.essais += p.essais;
        }
        std::string x = reserve + format("détails %d sur %d, au pire %d ; places150 %d, légères %d, sorties %d, rétablies %d ; ", l.details_, l.detailsMax, l.detailsPire, l.places150, int(std::count_if(l.acteurs.begin(), l.acteurs.end(), [](const lecture::Acteur& a) { return a.cree && a.e && a.leger; })), l.alleges, l.retablis) + format("t %.2f ; créés %d ; en vol %d ; tenus %d ; rendus %d", double(l.tv), l.crees[g], l.enVol[g], int(std::count_if(l.acteurs.begin(), l.acteurs.end(), [&](const lecture::Acteur& a) { return a.cree && a.e && !a.rendu && a.genre == g; })),
                               int(std::count_if(l.acteurs.begin(), l.acteurs.end(), [&](const lecture::Acteur& a) { return a.cree && a.e && a.rendu && a.genre == g; })));
        for (auto& [k, b] : m) x += format(" | %llx %d %d %d %d %d", (unsigned long long)k, b.veut, b.la, b.demande, b.essais, int(vh::appel<bool>(jeu::HAS_MODEL_LOADED, k)));
        return x;
    }
    if (o == "panneaux")  // panneaux : les panneaux publicitaires surveillés
        return format("  crochet %d, ", panneaux::g_crochet) + std::to_string(panneaux::g_passes) + " changements d'image, " + std::to_string(panneaux::g_total) + " images mortes évitées";
    if (o == "comptes")  // comptes : les morceaux de véhicules surveillés
        return format("  crochet %d, %ld passages, %ld nombres impossibles évités, au plus %d pièces ; morceaux sans forme : crochets %d %d, %ld évités, dernier %llx ; parties sans forme : crochet %d, %ld passages, %ld évitées ; tenues vides : crochet %d, %ld passages, %ld évitées ; morceaux ajoutés : état %d, crochet %d, au plus %u places prises", comptes::g_crochet, comptes::g_passes.load(), comptes::g_total.load(), comptes::g_plus.load(), comptes::g_crochet, comptes::g_crochetSuite, comptes::g_sansFormeTotal.load(), static_cast<unsigned long long>(comptes::g_modele.load()), vides::g_crochet, vides::g_passes.load(), vides::g_vides.load(), creuses::g_crochet, creuses::g_passes.load(), creuses::g_vides.load(), reserves::g_etat, reserves::g_crochet, reserves::g_pic);
    if (o == "foyer") {  // foyer [0|1] : d'où le jeu charge la ville ; 0 : autour du joueur, comme avant la 1.38.0
        if (int v; s >> v) foyer::g_non = !v;
        return format("tenu %d en %.1f %.1f %.1f, dit %ld fois, se charge %d, dernier sol en %llu ms, retenu %d (%ld fois)", int(foyer::g_tient), double(foyer::g_la.x), double(foyer::g_la.y), double(foyer::g_la.z), foyer::g_dits,
                      int(foyer::g_attendre), (unsigned long long)foyer::g_dureeSol, int(bool(foyer::g_retenu.e)), foyer::g_retenus);
    }
    if (o == "voixmoteur")  // voixmoteur : les changements de son de moteur, et les voix rendues au jeu avant d'en prendre une autre
        return format("crochet %d (état %d), %ld moteurs préparés, %ld voix rendues", voixmoteur::g_crochet, voixmoteur::g_etat, voixmoteur::g_passes.load(), voixmoteur::g_rendues.load());
    if (o == "greffe")  // greffe : ce qui est accroché aux pièces des véhicules, et les pièces parties entre-temps
        return format("  crochet %d (état %d), ", greffe::g_crochet, greffe::g_etat) + std::to_string(greffe::g_passes) + " recherches, " + std::to_string(greffe::g_total) + " pièces parties, dont " + std::to_string(greffe::g_rattrapees) + " rattrapées de justesse";
    if (o == "pieces") {  // pieces [n] : la garde des pièces de véhicules ; avec un nombre, tient les n prochains véhicules dessinés pour perdus
        if (int n = 0; s >> n && n > 0) pieces::g_simuler = std::min(n, 50);
        return format("  crochet %d (état %d, trouvée %d fois), ", pieces::g_crochet, pieces::g_etat, pieces::g_fois) + std::to_string(pieces::g_passes) + " véhicules regardés, " + std::to_string(pieces::g_total) + " dessins évités, " + std::to_string(pieces::g_perdues) + " depuis le dernier clip, reste à simuler " + std::to_string(pieces::g_simuler);
    }
    if (o == "guet") {  // guet [ms] : guette le véhicule de la prise le plus proche ; seul : ce qui a été vu
        if (int ms = 0; s >> ms) {
            if (!lecture::g_l) return "rien n'est ouvert";
            const lecture::Lecteur& l_ = *lecture::g_l;
            const lecture::Acteur* q = nullptr;
            for (const auto& p : l_.P->pistes)
                if (p.genre == prise::Voiture && p.joue >= 0 && !p.poses.empty())
                    if (const auto& a = l_.acteurs[size_t(p.joue)]; a.montre && (!q || lecture::d2(a.p, l_.regard) < lecture::d2(q->p, l_.regard))) q = &a;
            if (!q) return "aucun véhicule";
            squelette::guetter(squelette::deGarde(q->e), std::clamp(ms, 50, 5000));
            return format("guette la piste %d à %.1f m", q->piste, std::sqrt(lecture::d2(q->p, l_.regard)));
        }
        const squelette::Guet& G = squelette::g_guet;
        if (G.marche) return "en cours";
        std::string t;
        if (lecture::g_l) for (const auto& p : lecture::g_l->P->pistes) if (!p.roues.empty()) { long n = 0; for (int8_t q : p.roues[0].tours) n += q != 0; t += format(" | piste %u : %d roues, %ld poses sur %d", p.id, int(p.roues.size()), n, int(p.poses.size())); }
        std::string x = format("%ld regards, %ld faux, %ld encore l'image d'avant, %ld sans pose", G.regards, G.faux, G.retards, G.absents) + t;
        for (size_t i = 0; i < G.os.size(); i++) if (G.os[i]) x += format(" | os %d (parent %d) %ld fois, %.2f", int(i), int(G.parent[i]), G.os[i], G.pire[i]);
        return x;
    }
    if (o == "oeil") {  // oeil [trajets] : d'où l'on voit, quel plan, quel objectif ; et le chemin des caméras du passage
        if (!lecture::g_l) return "rien n'est ouvert";
        const lecture::Lecteur& l_ = *lecture::g_l;
        std::string m;
        if (s >> m && m == "trajets") return l_.decrireTrajets();
        if (m == "sujets") {  // les rangs des pistes, comme la page les donne
            for (size_t i = 0; i < l_.P->pistes.size(); i++)
                if (const auto& p = l_.P->pistes[i]; !p.ecartee && !p.seul && !p.cles.empty() && (p.joueur || p.genre == prise::Voiture)) {
                    Vec o, r;
                    l_.sujets.ou(int(i), l_.tv, o, r);
                    if (p.joueur || (p.debut <= l_.tv && p.fin > l_.tv && lecture::d2(o, l_.regard) < 400)) m += format(" | %d %s à %.2f %.2f %.2f ; %.3f %.3f %.3f", int(i), p.joueur ? "joueur" : "voiture", o.x, o.y, o.z, r.x, r.y, r.z);
                }
            return m;
        }
        const Vec q = vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_COORD), u = vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_ROT, 2);
        return format("t %.3f plan %d ; %.3f %.3f %.3f ; %.4f %.4f %.4f ; champ %.2f mise au point %.2f diaphragme %.2f flou %d ; le jeu montre %.3f %.3f %.3f ; %.4f %.4f %.4f champ %.2f",
                      l_.tv, l_.planLa, l_.regard.x, l_.regard.y, l_.regard.z, l_.sens.x, l_.sens.y, l_.sens.z, l_.champ, l_.optique.map, l_.optique.diaph, int(l_.optique.flou),
                      q.x, q.y, q.z, u.x, u.y, u.z, vh::appel<float>(jeu::GET_FINAL_RENDERED_CAM_FOV));
    }
    if (o == "dof") {  // dof [<diaphragme> <v1> <v2> <v3> <v4> <v5> <o1> <o2> <o3> <o4> <o5> [<distance>]] : l'objectif de la caméra du lecteur, brut ; seul : son numéro
        if (!lecture::g_l || !lecture::g_l->cam) return "pas de caméra";
        struct { float f[6]; uint8_t o[8]; } d{};
        bool lu = true;
        for (float& x : d.f) lu &= bool(s >> x);
        for (int i = 0, x; i < 5; i++) lu &= bool(s >> x), d.o[i] = uint8_t(x);
        if (lu) vh::appel(jeu::SET_CAM_DOF_PARAMS, lecture::g_l->cam, reinterpret_cast<uint64_t>(&d));
        if (float x; lu && s >> x) vh::appel(jeu::SET_CAM_FOCUS_DISTANCE, lecture::g_l->cam, x);
        return format("caméra %d%s", lecture::g_l->cam, lu ? ", objectif posé" : "");
    }
    if (o == "contour") {  // contour : le dernier envoyé à la page ; contour scene : la liste de ce que contient la prise
        std::string v;
        if (!lecture::g_l) return "lecteur fermé";
        if (s >> v) return lecture::g_l->decrire();
        std::lock_guard<std::mutex> tenu(lecture::g_verrouNote);
        lecture::g_noter = true;
        return lecture::g_note;
    }
    if (o == "lampe") {  // lampe <genre> <drapeaux> <place> <vers> <couleur> <force> <portée> <dedans> <dehors> <doux> <large> <haut> : l'allumer ; lampe : les éteindre ; lampe etat
        lampe::Lampe l;
        std::string g, d;
        if (!(s >> g)) return g_lampes.clear(), "éteintes";
        if (g == "etat") return format("%s ; %d allumées, %ld posées, %ld fautes", (lampe::pret(), lampe::g_pourquoi), int(g_lampes.size()), lampe::g_posees, lampe::g_fautes);
        s >> d >> l.p.x >> l.p.y >> l.p.z >> l.vers.x >> l.vers.y >> l.vers.z >> l.r >> l.v >> l.b >> l.force >> l.portee >> l.dedans >> l.dehors >> l.doux >> l.large >> l.haut;
        l.genre = strtoul(g.c_str(), nullptr, 16), l.drapeaux = strtoul(d.c_str(), nullptr, 16), l.numero = 0x10000 + uint32_t(g_lampes.size());
        if (std::fabs(l.vers.z) > 0.99f) l.travers = {1, 0, 0, 0}; else l.travers = {0, 0, 1, 0};
        return g_lampes.push_back(l), format("%d allumées", int(g_lampes.size()));
    }
    if (o == "composant") {  // composant <les deux nombres de l'entité> : où sont ses pièces en mémoire
        Entite e;
        s >> e.a >> e.b;
        const uint8_t* p = place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        if (!p || !version::pret()) return "rien";
        uint32_t i;
        memcpy(&i, p + 0x9C, 4);
        return format("entite %p composant %p", p, version::g_composant(i));
    }
    if (o == "forme") {  // forme <les deux nombres de l'entité> : ce que silhouette.h en lit
        Entite e;
        s >> e.a >> e.b;
        if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) return "personne";
        silhouette::P3 b[2]{};
        const uint64_t m = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
        const bool oui = silhouette::boiteDe(m, b);
        silhouette::Corps c;
        silhouette::Forme f;
        silhouette::lireGarde(&e, !vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, m) && squelette::g_ref && squelette::g_ref(&e), oui ? b : nullptr, &c, &f);
        return format("%p modèle %016llx ; boîte %d %.3f %.3f %.3f %.3f %.3f %.3f ; %d faces, %d gélules, %d volumes attachés, %d fautes", static_cast<void*>(place::g_resoudre ? place::g_resoudre(&e) : nullptr), (unsigned long long)m, int(oui),
                      double(b[0].x), double(b[0].y), double(b[0].z), double(b[1].x), double(b[1].y), double(b[1].z), int(f.faces.size()), int(f.gelules.size()), int(c.pieces.size()), silhouette::g_fautes);
    }
    if (o == "voix") {  // voix : l'état ; voix <fichier.wav> [<x> <y> <z> <rx> <ry> <rz>] : tout le clip ouvert, entendu de la caméra enregistrée ou de là
        std::string vers;
        if (!(s >> vers) || vers == "liste") {
            if (vers == "liste") {  // voix liste : ceux qui sonnent, leur place, d'où ils semblent venir, leur volume
                std::string r;
                const Vec c = vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_COORD);
                for (size_t i = 0; i < voix::NB; i++) {
                    const voix::Fiche f = voix::g_cases[i].f;
                    if (!f.genre || f.brut < 1e-4f) continue;
                    const auto l = [&](const float* p) { return std::sqrt(lecture::d2(Vec{p[0], p[1], p[2], 0}, c)); };
                    r += format("%zu genre %d sorte %d place %.2f %.2f %.2f a %.1f m ; semble %.2f %.2f %.2f a %.1f m ; base %.4f cote %.3f brut %.5f portee %.2f force %.1f m %p s %p | ", i, int(f.genre), int(f.sorte), double(f.p[0]), double(f.p[1]), double(f.p[2]), double(l(f.p)), double(f.q[0]), double(f.q[1]), double(f.q[2]), double(l(f.q)), double(f.base), double(f.droite), double(f.brut), double(f.portee), double(f.force), static_cast<const void*>(voix::g_cases[i].m), static_cast<const void*>(voix::g_cases[i].s));
                }
                return r;
            }
            const auto& m = ecoute::g_mesures;
            if (lecture::g_l) {
                std::lock_guard<std::mutex> g(ecoute::g_verrou);
                const auto& b = ecoute::g_bande;
                std::string plus;
                if (ecoute::g_ajouts) for (const auto& p : *ecoute::g_ajouts) plus += format(" ; piste %s : prête %d, bruits %d, retard %.1f ms, volume %.2f, %zu pages", p.b->nom.c_str(), int(p.b->prete), int(p.b->prete && p.b->f), p.b->prete && p.b->f ? p.b->f->retard * 1000 : 0, p.b->prete && p.b->f ? double(p.b->f->gain) : 0, p.b->pages.size());
                return format("%d bruits de VFX lus, %d ici ; ", int(bruitage::g_prets), ecoute::g_ordre.vfx.n) + format("sortie %d, muet %d, clip %s, bruits %d, retard %.1f ms, volume %.2f ; à %.3f s pour %.3f, écart %.1f ms ; %ld blocs de %.3f ms, au pire %.2f, %ld reprises, %ld trous", int(ecoute::g_pret), int(ecoute::g_muet), b ? b->nom.c_str() : "aucun", int(b && b->prete && b->f), b && b->prete && b->f ? b->f->retard * 1000 : 0,
                              b && b->prete && b->f ? double(b->f->gain) : 0, double(m.pos), ecoute::g_ordre.t, double(m.ecart) * 1000, long(m.blocs), double(m.cout), double(m.pire), long(m.sauts), long(m.trous)) + plus;
            }
            int n[3]{};
            for (const voix::Case& c : voix::g_cases) n[c.f.genre % 3]++;
            return format("crochets %d %d ; %d bruits placés, %d sans place ; écoute %d ; %ld perdus, %ld fautes", voix::g_crochets[0], voix::g_crochets[1], n[1], n[2], int(voix::g_ecoute), long(voix::g_perdus), long(voix::g_fautes));
        }
        if (!lecture::g_l || !lecture::g_l->P) return "lecteur fermé";
        if (vers == "temoin") {  // voix temoin <secondes> : garder ce qui part vers la carte son ; voix temoin <fichier> : l'écrire
            std::string x;
            s >> x;
            std::lock_guard<std::mutex> g(ecoute::g_verrouTemoin);
            if (const double sec = atof(x.c_str()); sec > 0) return ecoute::g_temoin.clear(), ecoute::g_temoinVoulu = size_t(sec * voix::HZ) * 2, "témoin en route";
            HANDLE h = CreateFileA(x.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE) return "fichier impossible";
            DWORD n;
            WriteFile(h, ecoute::g_temoin.data(), DWORD(ecoute::g_temoin.size() * 4), &n, nullptr), CloseHandle(h);
            return format("%zu échantillons", ecoute::g_temoin.size() / 2);
        }
        voix::Fichier f;
        if (!f.ouvrir(prise::dossier + L"\\" + std::wstring(lecture::g_l->P->nom.begin(), lecture::g_l->P->nom.end()) + L".voix")) return "pas de bruits gardés pour ce clip";
        Vec p{}, r{};
        const bool fixe = bool(s >> p.x >> p.y >> p.z >> r.x >> r.y >> r.z);
        std::vector<float> v;
        auto clip = [&](double x) { Vec q, u; float champ; lecture::g_l->enregistree(float(x), q, u, champ); return voix::oreille(q, u); };
        voix::rendre(f, 0, lecture::g_l->P->duree, [&](double x) { return fixe ? voix::oreille(p, r) : clip(x); }, clip, v);
        HANDLE h = CreateFileA(vers.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return "fichier impossible";
        DWORD n;
        WriteFile(h, v.data(), DWORD(v.size() * 4), &n, nullptr), CloseHandle(h);
        return format("%zu échantillons, %zu pages", v.size() / 2, f.pages.size());
    }
    if (o == "lire") {  // lire <ordre du lecteur> : ouvrir <nom>, jouer, pause, aller <t>, fermer
        std::string v;
        std::getline(s >> std::ws, v);
        lecture::ordre(v);
        return format("lecteur %s, en panne %d, poses remises %d, fautes %d", lecture::g_l ? "ouvert" : "fermé", int(lecture::enPanne),
                      int(squelette::g_remises), int(squelette::g_fautes));
    }
    return "ordres : n <numéro> [args], monde, squelette, enregistrer [on|off|essai], lire <ordre>, pause [<vitesse>|off], reprendre, fonction <numéro> [n], octets <adresse> <n>, etat-pause";
}

/// Un ordre d'essai qui tombe en faute arrêtait ViceCut jusqu'au redémarrage du jeu.
inline void executerSansGarde(Demande* q) { q->reponse = executer(q->ligne); }
inline bool executerGarde(Demande* q) {
    __try {
        return executerSansGarde(q), true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline void servirLabo() {
    std::deque<Demande*> d;
    {
        std::lock_guard<std::mutex> l(verrou);
        d.swap(file);
    }
    for (Demande* q : d) {
        if (!executerGarde(q)) q->reponse = "cet ordre a fait une faute", journal(L"labo : un ordre a fait une faute, ViceCut continue");
        SetEvent(q->pret);
    }
}

/// Pour le labo : compter pendant deux secondes les passages de quelques fonctions du jeu. Le relais est fait de deux instructions, « ajoute un au
/// compteur, saute à la vraie » : il ne touche à aucun argument, sur la pile ou non. Le précédent n'en passait que quatre : une fonction à cinq
/// arguments a fait planter le jeu. Sa mémoire n'est jamais rendue : un fil du jeu peut encore y être.
inline const volatile uint32_t* g_compteur;
inline std::string compter(std::istringstream& s) {
    struct Relais { uint8_t code[32]; volatile uint64_t n; void* vraie; };
    int id[6]{}, n = 0;
    std::string t, r;
    auto* k = static_cast<Relais*>(VirtualAlloc(nullptr, sizeof(Relais) * 6, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!k || !moteur::image()) return "pas de mémoire, ou jeu inconnu";
    for (; n < 6 && s >> t; n++) {
        if (t.rfind("game+", 0) != 0) break;
        uint8_t* c = k[n].code;
        const int32_t a = int32_t(offsetof(Relais, n)) - 8, b = int32_t(offsetof(Relais, vraie)) - 14;
        const uint8_t debut[]{0xF0, 0x48, 0xFF, 0x05}, saut[]{0xFF, 0x25};  // lock inc qword [rip+a] ; jmp [rip+b]
        memcpy(c, debut, 4), memcpy(c + 4, &a, 4), memcpy(c + 8, saut, 2), memcpy(c + 10, &b, 4);
        FlushInstructionCache(GetCurrentProcess(), c, 32);
        id[n] = vh::hookInstall(lecture::module_, moteur::g_base + strtoull(t.c_str() + 5, nullptr, 16), c, &k[n].vraie, nullptr, 0);
    }
    const uint32_t i0 = g_compteur ? *g_compteur : 0;
    Sleep(2000);
    r = format("%u images ; ", (g_compteur ? *g_compteur : 0) - i0);
    for (int i = 0; i < n; i++) {
        if (id[i] > 0) vh::hookRemove(id[i]);
        r += format("[%d : %llu passages] ", id[i], (unsigned long long)(k[i].n));
    }
    return r;
}

/// Les ordres qui ne touchent pas au jeu (lecture de son code) : faits sur le fil du tuyau, sans attendre le script.
inline bool horsScript(const std::string& l, std::string& r) {
    std::istringstream s(l);
    std::string o, t;
    s >> o;
    if (o == "fonction") {  // fonction <numéro> [octets] : où est la fonction du jeu, et ses premiers octets
        s >> t;
        size_t n = 160;
        s >> n;
        uint8_t* f = moteur::fonction(strtoull(t.c_str(), nullptr, 16));
        r = f ? moteur::nom(f) + " " + moteur::octets(f, n) : "introuvable";
        return true;
    }
    if (o == "cadence") {  // cadence : pendant deux secondes, les images du jeu et celles où le script passe
        uint8_t* fn = moteur::fonction(0x030EFF3E882056A7);  // GET_FRAME_COUNT -> mov eax, [compteur]
        int32_t d;
        if (!fn || fn[0x0E] != 0xE8) return r = "compteur introuvable", true;
        memcpy(&d, fn + 0x0F, 4);
        uint8_t* g = fn + 0x13 + d;
        if (g[0] != 0x8B || g[1] != 0x05) return r = "compteur introuvable", true;
        memcpy(&d, g + 2, 4);
        auto c = reinterpret_cast<const volatile uint32_t*>(g + 6 + d);
        g_compteur = c;
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
        const uint32_t i0 = *c;
        const long t0 = tours;
        const int p0 = squelette::g_passages;
        Sleep(2000);
        QueryPerformanceCounter(&b);
        const double s_ = double(b.QuadPart - a.QuadPart) / double(f.QuadPart);
        return r = format("%.1f images par seconde, script %.1f, poses %.0f", (*c - i0) / s_, (tours - t0) / s_, (squelette::g_passages - p0) / s_), true;
    }
    if (o == "rayures") {  // rayures : ce qui est écouté, retenu et posé, et la saleté des véhicules à moins de 15 m
        r = format("crochets %d %d ; %ld vues, %d retenues sur %d véhicules ; %ld posées, %d en attente, %ld refusées aux copies, %ld perdues, %ld fautes ; places prises %d, marques %d, orphelines %d, rendues %ld (%d)", rayures::g_crochet, rayures::g_crochetOter,
                   rayures::g_vues.load(), rayures::g_total, int(rayures::g_connues.size()), rayures::g_posees.load(), rayures::g_attente.load(), rayures::g_tues.load(), rayures::g_perdues.load(), rayures::g_fautes.load(), rayures::g_prises.load(), rayures::g_instancesLa.load(), rayures::g_orphelines.load(), rayures::g_rendues.load(), int(rayures::g_lacher != nullptr));
        for (auto& [q, l] : rayures::g_ids) r += format("\n  posées %08x %d dont %d vivantes", q, int(l.size()), int(std::count_if(l.begin(), l.end(), rayures::vit)));
        std::vector<Entite> l(2048);
        const int n = std::clamp(vh::worldGetAll(1, l.data(), 2048), 0, 2048);
        const Vec c = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
        for (int i = 0; i < n; i++) {
            const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, l[size_t(i)], false);
            if (prise::Enregistreur::distance2(p, c) > 15 * 15) continue;
            rayures::Salete x;
            const bool lu = rayures::lireSalete(l[size_t(i)], x);
            const uint32_t q = rayures::numero(l[size_t(i)]);
            const auto it = rayures::g_connues.find(q);
            uint64_t h[2];
            memcpy(h, &l[size_t(i)], sizeof h);
            r += format("\n  %llu %llu numéro %08x : %d marques, saleté %d %.3f boue %.3f eau %.3f", h[0], h[1], q, it == rayures::g_connues.end() ? 0 : int(it->second.size()), int(lu), x.v[0], x.v[1], x.v[2]);
        }
        return true;
    }
    if (o == "guet") {  // guet poser <par fonction> game+0x… […≤8] | lire [<depuis>] | oter : les arguments que reçoivent des fonctions du jeu
        s >> t;
        if (t == "poser") {
            guet::oter(), guet::g_n = 0;
            int par = 64;
            s >> par, guet::g_par = par;
            r = "posés";
            while (s >> t) r += t.rfind("game+", 0) == 0 ? format(" %d", guet::poser(lecture::module_, strtoull(t.c_str() + 5, nullptr, 16))) : std::string(" ?");
        } else if (t == "lire") {
            uint32_t i = 0;
            s >> i;
            const uint32_t n = std::min<uint32_t>(guet::g_n, guet::PLACES);
            r = "passages";
            for (int k = 0; k < guet::g_nombre; k++) r += format(" %u", guet::g_total[k].load());
            const uint64_t base = uint64_t(moteur::g_base);
            for (; i < n && r.size() < 180000; i++) {
                const guet::Note& w = guet::g_notes[i];
                r += format(" | %u f%d t%u de +%llx : %llx %llx %llx %llx ; x %g %g %g %g ; pile", i, w.qui, w.image, (unsigned long long)(w.retour - base), (unsigned long long)w.r[0], (unsigned long long)w.r[1], (unsigned long long)w.r[2], (unsigned long long)w.r[3], double(w.x[0]), double(w.x[1]), double(w.x[2]), double(w.x[3]));
                for (uint64_t p : w.pile) r += format(" %llx", (unsigned long long)p);
                for (int k = 0; k < 4; k++) if (w.la[k]) { r += format(" ; [%d]", k); for (int j = 0; j < 0xD0; j += 4) r += format(" %08x", *reinterpret_cast<const uint32_t*>(w.vu[k] + j)); }
            }
        } else guet::oter(), r = "ôtés";
        return true;
    }
    if (o == "compter") return r = compter(s), true;  // compter game+0x... [...], après « cadence »
    if (o == "reprendre") return r = "scripts relancés : " + std::to_string(moteur::reprendre()), true;  // la vraie pause, restée posée
    if (o == "etat-pause") return r = moteur::decrirePause(), true;
    if (o == "octets") {  // octets <game+0x...|0x...> <n>
        s >> t;
        size_t n = 64;
        s >> n;
        uint8_t* a = t.rfind("game+", 0) == 0 && moteur::image() ? moteur::g_base + strtoull(t.c_str() + 5, nullptr, 16)
                                                                  : reinterpret_cast<uint8_t*>(strtoull(t.c_str(), nullptr, 16));
        r = moteur::nom(a) + " " + moteur::octets(a, n);
        if (r.back() == ' ') r += "illisible";
        return true;
    }
    return false;
}

/// Le fil du tuyau : attend les ordres et les confie au script.
inline void ecouterLabo(HANDLE stop) {
    while (WaitForSingleObject(stop, 0) == WAIT_TIMEOUT) {
        const std::wstring nom = L"\\\\.\\pipe\\vicecut-labo-" + std::to_wstring(GetCurrentProcessId());
        HANDLE p = CreateNamedPipeW(nom.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
                                    PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 1 << 16, 1 << 16, 0, nullptr);
        if (p == INVALID_HANDLE_VALUE) return;
        OVERLAPPED o{};
        o.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        auto attendre = [&]() {  // vrai quand l'opération est finie, faux à l'arrêt
            HANDLE h[]{o.hEvent, stop};
            if (WaitForMultipleObjects(2, h, FALSE, INFINITE) != WAIT_OBJECT_0) return CancelIoEx(p, &o), false;
            return true;
        };
        bool relie = ConnectNamedPipe(p, &o) || GetLastError() == ERROR_PIPE_CONNECTED || (GetLastError() == ERROR_IO_PENDING && attendre());
        std::string reste;
        char t[4096];
        while (relie) {
            DWORD n = 0;
            ResetEvent(o.hEvent);
            if (!ReadFile(p, t, sizeof t, nullptr, &o) && GetLastError() != ERROR_IO_PENDING) break;
            if (!attendre() || !GetOverlappedResult(p, &o, &n, FALSE) || !n) break;
            reste.append(t, n);
            for (size_t f; (f = reste.find('\n')) != std::string::npos; reste.erase(0, f + 1)) {
                std::string l = reste.substr(0, f);
                if (!l.empty() && l.back() == '\r') l.pop_back();
                std::string r;
                if (horsScript(l, r)) {
                } else if (!demarre || arret) {
                    r = "le script ne tourne pas (ViceHook absent, ou jeu en chargement)";
                } else {
                    Demande q;
                    q.ligne = l;
                    {
                        std::lock_guard<std::mutex> g(verrou);
                        file.push_back(&q);
                    }
                    if (WaitForSingleObject(q.pret, 5000) != WAIT_OBJECT_0) {
                        std::lock_guard<std::mutex> g(verrou);
                        auto it = std::find(file.begin(), file.end(), &q);
                        if (it != file.end()) file.erase(it);
                        else WaitForSingleObject(q.pret, INFINITE);  // en cours : la réponse arrive
                        r = q.reponse.empty() ? "pas de réponse en 5 s (le jeu ne fait pas tourner les scripts)" : q.reponse;
                    } else {
                        r = q.reponse;
                    }
                }
                r += "\n";
                DWORD e;
                ResetEvent(o.hEvent);
                if (!WriteFile(p, r.data(), DWORD(r.size()), nullptr, &o) && GetLastError() != ERROR_IO_PENDING) relie = false;
                else if (!attendre() || !GetOverlappedResult(p, &o, &e, FALSE)) relie = false;
            }
        }
        DisconnectNamedPipe(p);
        CloseHandle(o.hEvent);
        CloseHandle(p);
    }
}

// ---------------------------------------------------------------- le script
/// À chaque image du jeu, hors du script.
inline void chaqueImage() {
    direct::g_ici = true;
    // Une piste ajoutée : le clip avance d'abord, puis on garde où est le joueur à cet instant-là.
    const bool couche_ = couche::phase == couche::Tourne;
    if (!couche_) prise::chaqueImage();
    lecture::chaqueImage();
    if (couche_) prise::chaqueImage();
    vfx::essayer();
    direct::g_ici = false;
}
/// Se met au rythme des images dès que tout ce qu'il faut est trouvé et vérifié.
inline void prendreLeRythme() {
    static bool dit = false;
    static int essais = 0, encore = 0;
    static ULONGLONG prochain = 0;
    // Une ancienne copie du mod peut ne rendre la boucle qu'après coup.
    if (dit && encore > 0 && GetTickCount64() >= prochain && !film::g_ouvert && !prise::actif) {
        prochain = GetTickCount64() + 10000;
        if (rythme::accrocher(lecture::module_)) encore = 0, journal(L"au rythme des images du jeu, trouvé après coup");
        else encore--;
    }
    if (dit || direct::g_etat < 0 || GetTickCount64() < prochain || !moi()) return;
    prochain = GetTickCount64() + 500;
    if (direct::g_etat == 0 && !direct::g_abandon) return;  // cherchées trop tôt : le fil du coeur recommence
    // La lecture directe est comparée à celle du jeu. Le joueur bouge souvent (en voiture, les deux diffèrent toujours de
    // quelques centimètres) : des véhicules garés font l'affaire aussi.
    bool lu = place::pret(moi());
    if (!lu) {
        static Entite v[2048];
        const int n = std::min(listes::toutes(1, v, 2048), 2048);
        for (int i = 0; i < n && i < 40 && !lu; i++) lu = place::pret(v[i]);
    }
    const bool ok = lu && direct::g_etat == 1;
    if (!lu) {
        if (++essais == 60) journal(L"places pas encore lisibles en direct, ViceCut continue d'essayer");
        if (essais > 60) prochain += 1500;
        return;
    }
    dit = true;
    rythme::g_image = chaqueImage;
    const bool pose = ok && rythme::accrocher(lecture::module_);
    if (!ok) rythme::g_pourquoi = L"fonctions du jeu introuvables";
    else if (!pose) encore = 6, prochain = GetTickCount64() + 10000;
    journal(pose ? std::wstring(L"au rythme des images du jeu") : std::wstring(L"au rythme du script : ") + rythme::g_pourquoi);
    if (!pneus::accrocher(lecture::module_)) journal(L"fumée et traces des pneus pas gardées : fonctions du jeu introuvables");
    if (!vfx::accrocher(lecture::module_) && vfx::g_etat != 1) journal(L"effets visuels au rythme du jeu : fonctions introuvables");
    if (!rayures::accrocher(lecture::module_)) journal(L"rayures pas gardées : fonctions du jeu introuvables");
    else if (!rayures::g_composant) journal(L"saleté pas gardée : fonction du jeu introuvable");
    if (!hud::accrocherPiles(lecture::module_)) journal(L"effets du HUD pas retenus : fonction du jeu introuvable");
    if (!tirs::accrocher(lecture::module_)) journal(L"coups de feu gardés sans leur direction exacte : fonction du jeu introuvable");
    if (!vitres::accrocher(lecture::module_)) journal(L"coups sur les vitres pas gardés : fonctions du jeu introuvables");
    if (!panneaux::accrocher(lecture::module_)) journal(L"panneaux publicitaires pas surveillés : fonction du jeu introuvable");
    if (!meches::accrocher(lecture::module_)) journal(L"cheveux pas tenus en pause ni à l'export : fonction du jeu introuvable, l'export garde son ancien rythme");
    allure::reprendreTenues();
    if (!creuses::accrocher(lecture::module_)) journal(L"tenues vides pas surveillées : fonction du jeu introuvable");
    if (!vides::accrocher(lecture::module_)) journal(L"parties sans forme pas surveillées : fonction du jeu introuvable");
    if (!reserves::accrocher(lecture::module_)) journal(reserves::g_etat < 1 ? L"réserve des morceaux ajoutés pas agrandie : fonction du jeu introuvable" : L"fermeture du jeu pas surveillée : fonction introuvable");
    if (!comptes::accrocher(lecture::module_)) journal(L"morceaux des véhicules pas surveillés : fonction du jeu introuvable");
    else if (comptes::g_crochetSuite <= 0) journal(L"seconde liste des morceaux de véhicules pas surveillée");
    if (!greffe::accrocher(lecture::module_)) journal(L"effets accrochés aux pièces pas surveillés : fonction du jeu introuvable");
    if (!voixmoteur::accrocher(lecture::module_)) journal(L"son du moteur des motos pas modifiable : fonction du jeu introuvable");
    if (!pieces::accrocher(lecture::module_)) journal(L"pièces des véhicules pas surveillées : fonction du jeu introuvable");
    if (!voix::accrocher(lecture::module_)) journal(L"les bruits ne seront pas gardés un par un : fonctions du jeu introuvables");
}

inline void principal() {
    demarre = true;
    journal(L"script lancé par ViceHook");
    while (!arret) {
        battement = GetTickCount64(), tours++;
        prendreLeRythme();
        if (const bool x = rythme::perdu(); cadence::g_secours.exchange(x) != x) video::dire(x ? "rythme 0" : "rythme 1");
        reserves::tic();
        if (const int n = epingles::tic()) journal(L"créations oubliées par ViceHook : " + std::to_wstring(n) + L" épingles rendues au jeu, " + std::to_wstring(epingles::g_libres) + L" places libres");
        if (static bool serre = false; epingles::serre(0) != serre) {
            serre = !serre;
            journal(serre ? L"scripts du jeu : plus que " + std::to_wstring(epingles::g_libres) + L" places, ViceCut ne crée plus personne en attendant" : std::wstring(L"scripts du jeu : de la place à nouveau"));
        }
        if (vfx::g_etat == 1 && !vfx::g_horloge && tours % 64 == 0) vfx::accrocher(lecture::module_);  // il lui faut un effet en vie
        if (!pause) { const Vec v = vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_COORD); voix::g_ici[0] = v.x, voix::g_ici[1] = v.y, voix::g_ici[2] = v.z; }
        hud::cacher(lecture::module_, pause || studio::actif);
        hud::eteindre(pause || studio::actif);
        ambiance::g_degrade.suivre(pause);
        if (static bool avant = false; std::exchange(avant, bool(pause)) && !pause)
            if (const std::wstring r = hud::retenues(); !r.empty()) journal(L"effets du jeu retenus : " + r);
        if (pause && prise::demande.exchange(false) && !prise::actif) prise::essai = false;  // l'éditeur s'ouvre : l'enregistrement s'arrête
        prise::tenir();
        lecture::tenir(pause || couche::phase != couche::Rien);
        tenirPause();  // après : fermer un clip ralentit encore le jeu, le temps d'en retirer les voitures
        servirLabo();
        for (const auto& l : g_lampes) lampe::poser(l);
        vh::scriptWait(0);
    }
    couche::phase = couche::Rien;
    prise::demande = false;
    prise::tenir();  // une prise en cours est fermée proprement (rechargement du mod)
    lecture::tenir(false);  // rend le monde avant de le relancer
    lecture::viderEnPanne();
    pause = false;
    hud::g_cache = false;
    hud::eteindre(false);
    ambiance::g_degrade.suivre(false);
    tenirPause();
    const ULONGLONG fin = GetTickCount64() + 2000;
    while ((lecture::fibres > 0 || (foyer::tic(), bool(foyer::g_retenu.e)) || (lecture::rasseoir() | lecture::g_moi.tic()) || (lecture::laisserTireursEnPanne(), !lecture::g_tireurs.empty())) && GetTickCount64() < fin) figee::tic(), vh::scriptWait(0);  // les apparitions se terminent
    lecture::laisserTireursEnPanne(true);
    foyer::relacher();
    lecture::g_moi.finirSuite();
    allure::leguerTenues();
    // Même si une création traîne encore et garde cette copie en mémoire, le jeu et ViceHook sont rendus : la suivante s'y accroche.
    const bool rendus = meches::decrocher() & creuses::decrocher() & reserves::decrocher() & vides::decrocher() & (visage::decrocher(), squelette::decrocher()) & tole::decrocher() & attache::decrocher() & version::decrocher() & memoire::decrocher() & pneus::decrocher() & vitres::decrocher() & vfx::decrocher() & rayures::decrocher() & tirs::decrocher() & panneaux::decrocher() & comptes::decrocher() & pieces::decrocher() & greffe::decrocher() & voixmoteur::decrocher() & voix::decrocher();
    if (rendus && lecture::fibres == 0) SetEvent(fini);
}
}  // namespace script
