// Un faux ViceHook pour les essais : fait tourner les scripts dans des fibres, une fois toutes les 16 ms, comme le vrai
// (une fibre par script, un script terminé reste garé dans le code de ViceHook). Les fonctions du jeu répondent 0, sauf
// quelques-unes qui donnent une valeur reconnaissable. Chaque appel est compté dans faux_vicehook.txt.
#include <windows.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {
struct Script { HMODULE m; void (*main)(); void* fibre = nullptr; ULONGLONG reveil = 0; bool mort = false; };
std::mutex g_verrou;
std::vector<Script*> g_scripts;
void* g_tic;
Script* g_courant;
uint64_t g_id, g_ret[16], g_vueMise[3];
std::vector<uint64_t> g_args;
std::atomic<long> g_appels{0}, g_echelle{-1};
// Ce que la relecture a fait au faux monde.
struct Posee { float p[3], r[3]; bool place = false, tourne = false; };
std::map<uint64_t, Posee> g_posees;
std::map<uint64_t, uint64_t> g_crees;      // créées : entité -> modèle
std::map<uint64_t, int> g_genre;
std::set<uint64_t> g_tenues;                // celles que le script tient
#ifdef FAUX_RESERVE  // les 400 places de script, dont FAUX_RESERVE tenues par le jeu : le vrai s'arrête net s'il en manque une
struct Reserve { uint8_t* entites = nullptr; uint32_t pas = 120, places = 400, occupees = 0, vide = 0; uint64_t reste[4]{}; } g_reserve, *g_ouReserve = &g_reserve;
int g_debordees = 0, g_auMoins = 400;
int g_auJeu = [] { wchar_t t[16]{}; return GetEnvironmentVariableW(L"FAUX_RESERVE", t, 16) ? _wtoi(t) : 60; }();
void compterPlaces() {
    const int n = g_auJeu + int(g_tenues.size());
    g_debordees += n > 400, g_auMoins = std::min(g_auMoins, 400 - n), g_reserve.occupees = uint32_t(std::min(n, 400));
}
#else
void compterPlaces() {}
#endif
int g_permis = [] { wchar_t t[16]{}; return GetEnvironmentVariableW(L"FAUX_PLAFOND", t, 16) ? _wtoi(t) : 120; }();
int g_laches;
std::set<uint64_t> g_partis, g_caches, g_sansChoc, g_figes;
std::map<uint64_t, float> g_sante;
std::map<uint64_t, uint64_t> g_assis;      // personnage -> véhicule
bool g_sans1104 = GetEnvironmentVariableW(L"FAUX_SANS_1104", nullptr, 0) != 0;  // la voiture de 1004 n'est jamais listée
uint64_t g_prochain = 5000;
std::map<uint64_t, ULONGLONG> g_modeles;   // demandés : modèle -> quand
std::map<std::pair<uint64_t, uint64_t>, float> g_portes;  // (véhicule, portière) -> ouverture donnée
int g_gestes = 0, g_armements = 0, g_donnees = 0, g_coups = 0, g_etoiles = 5;
std::map<uint64_t, uint32_t> g_mains{{1000, 0x362C337E}, {1004, 0xA13BCF8E}};  // qui tient quelle arme
std::map<uint32_t, std::array<float, 4>> g_effets;  // la force, puis celle de chaque couche
uint32_t g_meteo = 0;
int g_camera = 0, g_cree = 0, g_supprime = 0, g_heure = -1;
uint64_t modele(uint64_t e) { return 0x5A5A00000000ull | (0xAB000000u + e); }
// FAUX_ALLEGE : un personnage rendu perd ses fiches ; repris, il les retrouve au bout de tant de millisecondes (-1 : jamais).
const int g_allege = [] { wchar_t t[16]{}; return GetEnvironmentVariableW(L"FAUX_ALLEGE", t, 16) ? _wtoi(t) : 0; }();
std::map<uint64_t, ULONGLONG> g_entierA;  // allégés : quand ils redeviennent entiers, 0 s'ils sont encore rendus
int g_tirsFautifs = 0, g_alleges = 0, g_rappeles = 0;
bool pedEntier_(uint64_t e) { const auto it = g_entierA.find(e); return it == g_entierA.end() || (it->second && GetTickCount64() >= it->second); }
// FAUX_STRICT : l'horloge du jeu ralentit avec lui, et des témoins repensent à chaque coup de feu 0,3, 1,5 et 3 s de jeu plus tard (délais supposés).
// Le vrai jeu tombe si le tireur existe encore sans être entier.
double g_horloge = 0;
std::vector<std::pair<uint64_t, double>> g_temoins;
int g_reactions = 0, g_chutes = 0, g_absents = 0;
bool existe(uint64_t e) {
    if (g_partis.count(e)) return false;
    return g_crees.count(e) || (e >= 1000 && e < 1010) || (e >= 1100 && e < 1105) || (e >= 1200 && e < 1220) || (e >= 1300 && e < 1310);
}

// FAUX_PIECES : les véhicules ont des pièces, une par emplacement. Demandées, elles se disent là aussitôt ; elles se montent à l'image d'après, dans l'ordre
// des demandes. Une copie arrive avec une peinture au sort, parfois encore en attente ; une vraie finit de se monter une seconde et demie après sa première lecture.
const bool g_avecPieces = GetEnvironmentVariableW(L"FAUX_PIECES", nullptr, 0) > 0;
constexpr uint32_t PEINTURES[]{0x07446F7B, 0xE99C8FA2, 0x7EDEED60, 0x75C3687D};
struct Monte { std::vector<uint32_t> la, plus, moins; ULONGLONG tardive = 0; };
std::map<uint64_t, Monte> g_montes;
uint32_t emplacement(uint32_t x) { return std::find(std::begin(PEINTURES), std::end(PEINTURES), x) != std::end(PEINTURES) ? 0 : x >> 8; }
Monte& monte(uint64_t e) {
    const auto [it, neuf] = g_montes.try_emplace(e);
    Monte& m = it->second;
    if (neuf) {
        for (uint32_t k = 1; k <= 12; k++) m.la.push_back(k << 8 | uint32_t(e * k % 5));
        (g_crees.count(e) && e % 2 ? m.plus : m.la).push_back(PEINTURES[e % 4]);
        if (!g_crees.count(e)) m.tardive = GetTickCount64() + 1500;
    }
    return m;
}
void monter() {
    for (auto& [e, m] : g_montes) {
        if (m.tardive && GetTickCount64() >= m.tardive) m.tardive = 0, m.plus.push_back(0x4001);
        for (uint32_t x : m.moins) std::erase(m.la, x);
        for (uint32_t x : m.plus) if (std::none_of(m.la.begin(), m.la.end(), [&](uint32_t y) { return emplacement(x) == emplacement(y); })) m.la.push_back(x);
        m.plus.clear(), m.moins.clear();
    }
}
std::vector<uint32_t> dites(const Monte& m) {
    std::vector<uint32_t> r;
    for (uint32_t x : m.la) if (std::find(m.moins.begin(), m.moins.end(), x) == m.moins.end()) r.push_back(x);
    for (uint32_t x : m.plus) if (std::find(r.begin(), r.end(), x) == r.end()) r.push_back(x);
    return r;
}

void WINAPI entree(void* p) {
    auto s = static_cast<Script*>(p);
    s->main();
    s->mort = true;
    for (;;) SwitchToFiber(g_tic);
}
DWORD g_filDuJeu = 0;
std::atomic<long> g_horsScript{0};  // FAUX_STRICT : les appels refusés, comme le vrai, parce qu'ils ne viennent pas d'un script
const bool g_strict = GetEnvironmentVariableW(L"FAUX_STRICT", nullptr, 0) > 0;
DWORD WINAPI boucle(void*) {
    g_tic = ConvertThreadToFiber(nullptr), g_filDuJeu = GetCurrentThreadId();
    for (;;) {
        Sleep(16);
        std::lock_guard<std::mutex> l(g_verrou);
        static ULONGLONG vu = GetTickCount64();
        const ULONGLONG ici = GetTickCount64();
        g_horloge += double(ici - std::exchange(vu, ici)) * g_echelle / 1000;
        std::erase_if(g_temoins, [](const auto& x) {
            if (g_horloge < x.second) return false;
            return g_reactions++, g_chutes += existe(x.first) && !pedEntier_(x.first), g_absents += !existe(x.first), true;
        });
        monter();
        for (Script* s : g_scripts) {
            if (s->mort || GetTickCount64() < s->reveil) continue;
            if (!s->fibre) s->fibre = CreateFiber(1 << 20, entree, s);
            g_courant = s;
            SwitchToFiber(s->fibre);
            g_courant = nullptr;
        }
        for (auto it = g_scripts.begin(); it != g_scripts.end();) {
            if ((*it)->mort) { if ((*it)->fibre) DeleteFiber((*it)->fibre); delete *it; it = g_scripts.erase(it); }
            else ++it;
        }
    }
}
}  // namespace

extern "C" {
__declspec(dllexport) void scriptRegister(HMODULE m, void (*main)()) {
    static std::once_flag une;
    std::call_once(une, [] { CloseHandle(CreateThread(nullptr, 0, boucle, nullptr, 0, nullptr)); });
    std::lock_guard<std::mutex> l(g_verrou);
    g_scripts.push_back(new Script{m, main});
}
// Le vrai ne prend pas de verrou que la boucle tient pendant les scripts ; ici non plus, pour ne pas bloquer l'arrêt.
__declspec(dllexport) void scriptUnregister(HMODULE m) {
    for (Script* s : g_scripts) if (s->m == m) s->mort = true;
}
__declspec(dllexport) void scriptWait(DWORD ms) {
    if (!g_courant) return;
    g_courant->reveil = GetTickCount64() + ms;
    SwitchToFiber(g_tic);
}
__declspec(dllexport) void nativeInit(uint64_t id) { g_id = id; memset(g_ret, 0, sizeof g_ret); g_args.clear(); }
__declspec(dllexport) void nativePush64(uint64_t c) {
    g_args.push_back(c);
    if (g_id == 0xAF7AB7A9697D509F) { float f; memcpy(&f, &c, 4); g_echelle = long(f * 1000); }  // SET_TIME_SCALE
}
__declspec(dllexport) uint64_t* nativeCall() {
    g_appels++;
    if (g_strict && (!g_courant || GetCurrentThreadId() != g_filDuJeu)) { g_horsScript++; return g_ret; }
    // Un petit monde : personnages 1000 à 1009 (1000 : le joueur, au volant du véhicule 1100), véhicules 1100 à 1104,
    // objets 1200 à 1219. Les personnages et le premier véhicule tournent en rond, le reste ne bouge pas.
    auto a = [](size_t i) { return i < g_args.size() ? g_args[i] : 0; };
    auto vec = [](float x, float y, float z) { float f[4]{x, y, z, 0}; memcpy(g_ret, f, 16); };
    auto flottant = [](float f) { memcpy(g_ret, &f, 4); };
    double t = GetTickCount64() / 1000.0;
    uint64_t e = a(0);
    auto lireV = [&](size_t i, float* f) { uint64_t c[2]{a(i), a(i + 1)}; memcpy(f, c, 12); };  // un vecteur : deux cases
    switch (g_id) {
    case 0x53E25C7ADC65CCAE: { Posee& q = g_posees[e]; lireV(2, q.p); q.place = true; break; }     // SET_ENTITY_COORDS_NO_OFFSET
    case 0x0121BBE16337CEB2: { Posee& q = g_posees[e]; lireV(2, q.r); q.tourne = true; break; }    // SET_ENTITY_ROTATION
    case 0xC9AB631CDA6A22BD: case 0xBE729DC69D64058B: case 0xA45A5C19C51DD214: { uint64_t* x = reinterpret_cast<uint64_t*>(e); g_laches += int(g_tenues.erase(*x)); if (g_allege && g_crees.count(*x) && g_genre[*x] == 0) g_entierA[*x] = 0, g_alleges++; *x = 0; break; }  // rendu au jeu
    case 0xF7D1A79123E63D77: if (g_crees.count(e)) { g_tenues.insert(e); if (auto it = g_entierA.find(e); it != g_entierA.end() && !it->second && g_allege > 0) it->second = GetTickCount64() + ULONGLONG(g_allege), g_rappeles++; } break;                     // repris
    case 0xB24B442EEC7E6F09: g_ret[0] = g_tenues.count(e); break;
    case 0xEC63BA54940423B9: g_ret[0] = 1; break;  // HAS_COLLISION_LOADED_AROUND_POSITION
    case 0xD1F0E9882BD42914: g_ret[0] = existe(e); break;                                         // DOES_ENTITY_EXIST
    case 0x37B27ED0E86B4B03: {  // SET_ENTITY_VISIBLE. Comme le vrai : le joueur caché depuis une image ignore « montre-toi », sauf par la voiture où il est
        static ULONGLONG depuis = 0;
        if (!(a(2) & 1)) { if (g_caches.insert(e).second && e == 1000) depuis = GetTickCount64(); break; }
        if (e != 1000 || GetTickCount64() - depuis < 16) g_caches.erase(e);
        if ((g_assis.count(1000) ? g_assis[1000] : 1100) == e) g_caches.erase(1000);
        break;
    }
    case 0x805BFB3500369134: g_ret[0] = !g_caches.count(e); break;                                 // IS_ENTITY_VISIBLE
    // Le joueur tient l'objet 1205, le personnage 1004 l'objet 1206 : deux armes.
    case 0xA8FED2547BDA3A0F: g_ret[0] = g_mains.count(e) ? g_mains[e] : 0; break;                   // l'arme en main
    case 0x650F4A03C4C6F56C: g_ret[0] = !g_mains.count(e) || !g_mains[e] || a(2) ? 0 : e == 1000 ? 1205 : e == 1004 ? 1206 : g_strict && g_crees.count(e) ? 1206 : 0; break;  // et son objet
    // Le joueur tire un coup par seconde, 120 ms durant, tant qu'il a son arme. Relu, chaque coup passe par SHOOT_TRIGGER_AT_COORDS.
    case 0x32F80E5ECB9E97D7: g_ret[0] = e == 1000 && g_mains.count(e) && g_mains[e] && GetTickCount64() % 1000 < 120; break;
    case 0x389F90D37989AB34: case 0xEAAB194FB3A80D82: {
        const auto qui = g_id == 0x389F90D37989AB34 ? a(7) : e;  // SHOOT_SINGLE_BULLET_BETWEEN_COORDS : son tireur vient après
        g_coups++, g_tirsFautifs += !pedEntier_(qui); if (g_strict && qui != 1000) for (double d : {300., 1500., 3000.}) g_temoins.push_back({qui, g_horloge + d}); g_ret[0] = 1; break;
    }
    case 0xAA86B93EC62DDFCE: g_ret[0] = 63; break;
    case 0x1D4867B52FB3052E: g_ret[0] = g_etoiles; break;
    case 0x11DC91E6D75B42D3: g_etoiles = int(a(0)); break;
    case 0x770BD74372134FD0: g_ret[0] = g_mains.count(e); break;                                   // HAS_PED_GOT_WEAPON
    case 0xAB6883F352096D4D: g_mains[e] = uint32_t(a(2)) == 0x5595784F ? 0 : uint32_t(a(2)); g_armements++; break;  // SET_CURRENT_PED_WEAPON
    case 0xF0BA562555D0522C: g_ret[0] = g_sansChoc.count(e); break;                                  // GET_ENTITY_COLLISION_DISABLED
    case 0xA848BFF0F7C2B682: g_ret[0] = g_figes.count(e); break;                                     // IS_ENTITY_FROZEN
    case 0xF6BAC47309907DF6: if (a(2) & 1) g_sansChoc.erase(e); else g_sansChoc.insert(e); break;  // SET_ENTITY_COLLISION
    case 0x294E68AB82610485: if (a(2) & 1) g_figes.insert(e); else g_figes.erase(e); break;        // FREEZE_ENTITY_POSITION
    case 0x0D73985FAA33551B: { float f; uint64_t c = a(2); memcpy(&f, &c, 4); g_sante[e] = f; break; }  // SET_VEHICLE_BODY_HEALTH
    case 0x0D0FFA028A20618C: g_ret[0] = 1; break;                                                  // GET_ENTITY_CAN_BE_DAMAGED
    case 0xF848F103C6D37271: g_ret[0] = 1; break;                                                  // IS_MODEL_VALID
    case 0x9DB903CF05D701C5: g_modeles.emplace(e, GetTickCount64()); break;                        // REQUEST_MODEL
    case 0x622A2E49ED7C4747: { auto it = g_modeles.find(e); g_ret[0] = it != g_modeles.end() && GetTickCount64() - it->second > 400; break; }  // HAS_MODEL_LOADED
    case 0x098A5D55219FEBD4:                                                                       // l'ouverture d'une portière
        if (g_portes.count({e, a(2)})) flottant(g_portes[{e, a(2)}]);
        else flottant(e == 1100 && a(2) == 0 ? 0.5f + 0.5f * float(sin(t * 2)) : 0.f);
        break;
    case 0x457EB1302A80EF14: { float f; uint64_t c = a(4); memcpy(&f, &c, 4); g_portes[{e, a(2)}] = f; g_gestes++; break; }  // SET_VEHICLE_DOOR_CONTROL
    case 0x562E51A9867EED7D: g_sante[e] = 1; break;                                                // SET_VEHICLE_FIXED
    case 0x61E3F9C208A4F29D: g_assis[e] = a(2); break;                                             // SET_PED_INTO_VEHICLE
    case 0x834CDF67555CB075: g_assis[e] = 0; break;                                                // CLEAR_PED_TASKS_IMMEDIATELY
    case 0x42E65B68B32C7387: { uint64_t x = *reinterpret_cast<uint64_t*>(e); if (g_crees.count(x) && !g_tenues.erase(x)) break; if (g_crees.erase(x)) g_supprime++; else g_partis.insert(x); break; }
    case 0xD81D29F467466460: g_ret[0] = 77; break;                                                 // CREATE_CAMERA_WITH_PARAMS
    case 0xB7CB1BED799F158E: g_ret[0] = !g_camera; break;                                          // IS_GAMEPLAY_CAM_RENDERING
    case 0x1B6BD1B0CCD7EE98: g_camera = int(a(0) & 1); break;                                      // RENDER_SCRIPT_CAMS
    case 0x5E2192A205C1C357: g_meteo = uint32_t(e); break;                                         // SET_CURR_WEATHER_STATE
    case 0x4750A74C6472A2B3: g_effets[uint32_t(e)] = {1, -1, -1, -1}; break;                       // ANIMPOSTFX_PLAY
    case 0x0A91EC79125A3413: g_effets.erase(uint32_t(e)); break;                                   // ANIMPOSTFX_STOP
    case 0xA4D48DB9354B22D2: { float f; uint64_t c = a(1); memcpy(&f, &c, 4); if (g_effets.count(uint32_t(e))) g_effets[uint32_t(e)][0] = f; break; }
    case 0xE923AD9F068D0F54: { float f; uint64_t c = a(2); memcpy(&f, &c, 4); if (g_effets.count(uint32_t(e)) && a(1) < 3) g_effets[uint32_t(e)][1 + size_t(a(1))] = f; break; }
    case 0x04D21127C5AD3A60: g_heure = int(a(0)) * 100 + int(a(1)); break;                         // SET_CLOCK_TIME
    case 0x3D4E6E6637D30DF7: g_ret[0] = 19; break;    // GET_CLOCK_HOURS
    case 0x47DC2440B1E9DDCE: g_ret[0] = 42; break;    // GET_CLOCK_MINUTES
    case 0x6471F11FF69D8A77: g_ret[0] = 1000; break;  // PLAYER_PED_ID
    case 0x582C0998B0981713: g_ret[0] = g_strict ? uint64_t(g_horloge) : GetTickCount64() & 0x7FFFFFFF; break;  // GET_GAME_TIMER
    case 0x6C660BB25792A0F9:                          // GET_ENTITY_COORDS
        if (auto it = g_posees.find(e); it != g_posees.end() && it->second.place) { vec(it->second.p[0], it->second.p[1], it->second.p[2]); break; }
        if (e >= 1000 && e < 1010) vec(float(e - 1000) + 10 * float(cos(t)), 10 * float(sin(t)), 30);
        else if (e == 1104 && g_sans1104) vec(4 + 10 * float(cos(t)), 10 * float(sin(t)), 30);  // sous son conducteur, 1004
        else if (e == 1100) vec(10 * float(cos(t)), 10 * float(sin(t)), 30);
        else if (e > 1100 && e < 1105) vec(float(e - 1100) * 20, 5, 30);
        else if (e >= 1200 && e < 1220) vec(float(e - 1200) * 3, -20, 30);
        else if (e >= 1300 && e < 1310) vec(900, 900, 30);  // trop loin : jamais enregistrés
        break;
    case 0x3CD34B701F635079: vec(0, 0, e < 1101 ? float(remainder(t, 6.2831853)) : 0); break;  // GET_ENTITY_ROTATION
    case 0x6DEF2C9A2589560C: g_ret[0] = g_crees.count(e) ? g_crees[e] : modele(e); break;   // GET_ENTITY_MODEL
    case 0x73934974EDACB3CB: g_ret[0] = e == 1000; break;                                    // IS_PED_A_PLAYER
    case 0x158C3F087DC97878: g_ret[0] = 200; break;                                          // GET_ENTITY_HEALTH
    case 0x81CC3E91BDEEC47A: flottant(g_sante.count(e) ? g_sante[e] : 1.f); break;                  // GET_VEHICLE_BODY_HEALTH
    case 0xBC4DDF7E6F240053: case 0x92AF6741E1A564CA: flottant(1000.f); break;
    case 0x0522993D57192214: g_ret[0] = g_sante.count(e) && g_sante[e] < 0.7f && a(2) == 1; break;                       // IS_VEHICLE_TYRE_BURST
    case 0xE5D157829F6B52FE: g_ret[0] = g_assis.count(e) ? g_assis[e] : e == 1000 ? 1100 : e == 1004 ? 1104 : 0; break;  // GET_VEHICLE_PED_IS_USING
    case 0xEA19D1F9563AA0E3: g_ret[0] = 3; break;                                            // GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS
    case 0x8F49AC9944BF22DD: if (int32_t(a(2)) == -1) { for (auto& [q, v] : g_assis) if (v && v == e) g_ret[0] = q; if (e == 1100 && !g_assis.count(1000)) g_ret[0] = 1000; if (e == 1104 && !g_assis.count(1004)) g_ret[0] = 1004; } break;  // GET_PED_IN_VEHICLE_SEAT
    case 0xC1FA4ED3F186EF59: g_ret[0] = 1; break;                                            // IS_VEHICLE_WINDOW_INTACT
    case 0x611B6219061182BE: g_vueMise[0] = a(1), g_vueMise[1] = a(2), g_vueMise[2] = 1; break;  // SET_CAM_COORD
    case 0x2802AEBAB1981F49: g_vueMise[2] = 0; break;                                         // DESTROY_CAM
    case 0x13D4BE90ACAD1FDA:                                                                 // GET_FINAL_RENDERED_CAM_COORD
        if (g_vueMise[2]) g_ret[0] = g_vueMise[0], g_ret[1] = g_vueMise[1]; else vec(1, 2, 33);
        break;
    case 0xE1AF7095FB508868: flottant(50.f); break;                                          // GET_FINAL_RENDERED_CAM_FOV
    case 0xCBD0EB0DF539864D:                                                                 // GET_CURR_WEATHER_STATE
        if (auto p = reinterpret_cast<uint32_t*>(a(0))) *p = 0x36A83D84;
        if (auto p = reinterpret_cast<uint32_t*>(a(1))) *p = 0x97AA0A79;
        if (auto p = reinterpret_cast<float*>(a(2))) *p = 0.25f;
        break;
    }
    compterPlaces();
    return g_ret;
}
__declspec(dllexport) BOOL giveWeapon(const uint64_t* e, uint32_t arme) { g_mains[e[0]] = 0; g_donnees += arme != 0; return TRUE; }
__declspec(dllexport) BOOL nativeExists(uint64_t) { return TRUE; }
__declspec(dllexport) int worldGetAll(int kind, uint64_t* out, int cap) {
    MEMORY_BASIC_INFORMATION voir;  // comme le vrai : une question à Windows avant chaque lecture
    VirtualQuery(&voir, &voir, sizeof voir);

    if (!out) return kind == 0 ? 42 : kind == 1 ? 7 : 300;  // le labo ne veut que les nombres
    int n = 0;
    auto mettre = [&](uint64_t e) { if (!existe(e)) return; if (n < cap) out[2 * n] = e, out[2 * n + 1] = 0; n++; };
    if (kind == 0) { for (int i = 0; i < 10; i++) mettre(1000 + i); for (int i = 0; i < 10; i++) mettre(1300 + i); }
    if (kind == 1) for (int i = 0; i < (g_sans1104 ? 4 : 5); i++) mettre(1100 + i);
    if (kind == 2) for (int i = 0; i < 20; i++) mettre(1200 + i);
    for (auto& [e, m] : g_crees) if (g_genre[e] == kind) mettre(e);
    return n;
}
static int tenues(int genre) { int n = 0; for (uint64_t e : g_tenues) n += g_genre[e] == genre; return n; }
__declspec(dllexport) BOOL scriptSpawnCount(int genre, int* n, int* permis) { *n = tenues(genre), *permis = genre < 2 ? g_permis : 0; return TRUE; }
static BOOL creer(int genre, uint64_t m, uint64_t* o) {
    scriptWait(30);  // comme le vrai : le modèle se charge d'abord
    if (GetEnvironmentVariableW(L"FAUX_SANS_CREER", nullptr, 0)) return FALSE;
    static const bool vraies = GetEnvironmentVariableW(L"FAUX_CLES", nullptr, 0) > 0;  // un clip du vrai jeu
    if (!vraies && (m >> 32) != 0x5A5A) return FALSE;  // une clé de 32 bits ne suffit pas
    if (genre < 2 && tenues(genre) >= g_permis) return FALSE;  // comme le vrai : un script n'en tient pas plus
    g_tenues.insert(g_prochain), o[0] = g_prochain++, o[1] = 0, g_crees[o[0]] = m, g_genre[o[0]] = genre, g_cree++;
    compterPlaces();
    return TRUE;
}
__declspec(dllexport) int getVehicleParts(const uint64_t* e, uint32_t* t, int cap) {
    if (!g_avecPieces || !existe(e[0])) return 0;
    const auto v = dites(monte(e[0]));
    const int n = std::min(int(v.size()), cap);
    std::copy_n(v.begin(), n, t);
    return n;
}
__declspec(dllexport) BOOL addVehiclePart(const uint64_t* e, uint32_t x) { return g_avecPieces && existe(e[0]) ? monte(e[0]).plus.push_back(x), TRUE : FALSE; }
__declspec(dllexport) BOOL removeVehiclePart(const uint64_t* e, uint32_t x) {
    if (!g_avecPieces || !existe(e[0])) return FALSE;
    Monte& m = monte(e[0]);
    return std::erase(m.plus, x), m.moins.push_back(x), TRUE;
}
__declspec(dllexport) BOOL spawnPed(uint64_t m, const float*, float, uint64_t* o) { return creer(0, m, o); }
__declspec(dllexport) BOOL spawnVehicle(uint64_t m, const float*, float, uint64_t* o) { return creer(1, m, o); }
__declspec(dllexport) BOOL spawnObject(uint64_t m, const float*, uint64_t* o) { return creer(2, m, o); }
#ifdef FAUX_RESERVE
__declspec(dllexport) void* gameFn(const char*) { return nullptr; }
__declspec(dllexport) void* patternFind(const char* motif, int* n) {
    static uint8_t code[7]{0x48, 0x8B, 0x0D};
    if (strncmp(motif, "48 8B 0D ? ? ? ? 40 8A AC 24 98", 31)) return *n = 0, nullptr;
    const int32_t d = int32_t(reinterpret_cast<uint8_t*>(&g_ouReserve) - (code + 7));
    memcpy(code + 3, &d, 4), compterPlaces();
    return *n = 1, code;
}
/// Les missions du jeu en prennent d'un coup : autant qu'il en faut pour qu'il n'en reste que LIBRES (-1 : elles rendent tout).
__declspec(dllexport) void fauxServir(int libres) {
    std::lock_guard<std::mutex> l(g_verrou);
    g_auJeu = libres < 0 ? 60 : std::max(0, 400 - libres - int(g_tenues.size())), compterPlaces();
}
__declspec(dllexport) const char* fauxReserve() {
    static char t[80];
    snprintf(t, sizeof t, "places : %d libres au plus juste, %d prises de trop, %zu à nous", g_auMoins, g_debordees, g_tenues.size());
    return t;
}
#endif
/// Pour le faux jeu : fait partir des entités, comme quand on s'éloigne ; et dit l'état du monde.
__declspec(dllexport) void fauxPartir(uint64_t de, uint64_t a) { std::lock_guard<std::mutex> l(g_verrou); for (; de <= a; de++) g_partis.insert(de); }
__declspec(dllexport) void fauxAbimer(uint64_t e) { std::lock_guard<std::mutex> l(g_verrou); g_sante[e] = 0.6f; }
/// Le jeu remontre de lui-même une entité cachée.
__declspec(dllexport) void fauxMontrer(uint64_t e) { std::lock_guard<std::mutex> l(g_verrou); g_caches.erase(e); }
/// L'arme en main d'un personnage : 0, il l'a rangée ; -1, il ne l'a plus du tout.
__declspec(dllexport) void fauxMains(uint64_t e, long long arme) { std::lock_guard<std::mutex> l(g_verrou); if (arme < 0) g_mains.erase(e); else g_mains[e] = uint32_t(arme); }
__declspec(dllexport) int fauxCache(uint64_t e) { std::lock_guard<std::mutex> l(g_verrou); return int(g_caches.count(e)); }
/// Qui se voit parmi les véhicules : numéro, place, santé, figé.
__declspec(dllexport) const char* fauxVehicules() {
    std::lock_guard<std::mutex> l(g_verrou);
    static char t[2000];
    int n = 0;
    auto un = [&](uint64_t e) {
        if (g_partis.count(e) || g_caches.count(e)) return;
        auto& q = g_posees[e];
        n += snprintf(t + n, sizeof t - size_t(n), "[%llu%s %.2f %.2f %.2f santé %.2f%s] ", e, g_crees.count(e) ? " doublure ou créé" : "", q.p[0], q.p[1], q.p[2], g_sante.count(e) ? g_sante[e] : 1.f, g_figes.count(e) ? " figé" : "");
    };
    for (uint64_t e = 1100; e < 1105; e++) un(e);
    for (auto& [e, m] : g_crees) if (g_genre[e] == 1) un(e);
    snprintf(t + n, sizeof t - size_t(n), "figés %zu", g_figes.size());
    return t;
}
__declspec(dllexport) const char* fauxMonde() {
    std::lock_guard<std::mutex> l(g_verrou);
    static char t[1800];
    auto& j = g_posees[1002]; auto& v = g_posees[1100];
    std::string qui;
    for (uint64_t e : g_sansChoc) qui += " " + std::to_string(e) + (g_crees.count(e) ? "c" : "") + (g_genre.count(e) ? g_genre[e] == 0 ? "p" : g_genre[e] == 1 ? "v" : "o" : "?");
    std::string fx;
    for (auto& [pile, q] : g_effets) { char b[80]; snprintf(b, sizeof b, " %x[%.2f %.2f %.2f %.2f]", pile, q[0], q[1], q[2], q[3]); fx += b; }
    snprintf(t, sizeof t, "créées %d supprimées %d restantes %zu ; cachées %zu, sans chocs %zu (%s ) ; caméra %d ; heure %d ; joueur dans %llu ; 1002 en %.2f %.2f %.2f ; voiture 1100 en %.2f %.2f %.2f cap %.1f ; vitesse %ld ; modèles %zu, gestes de portière %d (1100 : %.2f), figées %zu ; en main %x et %x, sorties %d, données %d, coups %d, étoiles %d ; météo %x ; effets%s",
             g_cree, g_supprime, g_crees.size(), g_caches.size(), g_sansChoc.size(), qui.c_str(), g_camera, g_heure, g_assis.count(1000) ? g_assis[1000] : 0,
             j.p[0], j.p[1], j.p[2], v.p[0], v.p[1], v.p[2], v.r[2], long(g_echelle), g_modeles.size(), g_gestes, g_portes.count({1100, 0}) ? g_portes[{1100, 0}] : -1.f, g_figes.size(), g_mains.count(1000) ? g_mains[1000] : -1, g_mains.count(1004) ? g_mains[1004] : -1, g_armements, g_donnees, g_coups, g_etoiles, g_meteo, fx.c_str());
    return t;
}
// Une entité de 16 octets passe par adresse (convention x64), chez ViceHook comme ici.
// FAUX_FAUTE=1 : la sauvegarde de tenue fait une faute, pour vérifier que ViceCut coupe l'enregistrement sans tomber.
__declspec(dllexport) uint32_t outfitSave(const uint64_t* e) {
    if (GetEnvironmentVariableW(L"FAUX_FAUTE", nullptr, 0)) *static_cast<volatile int*>(nullptr) = 0;
    return e[0] == 1000 ? 77 : uint32_t(e[0]);
}
int g_rendues;
__declspec(dllexport) void outfitRelease(uint32_t) { g_rendues++; }
__declspec(dllexport) int pedWorn(const uint64_t*, uint32_t* out, int cap) {
    if (cap >= 2) out[0] = 0x1111, out[1] = 3, out[2] = 0x2222, out[3] = 7;
    return 2;
}
// L'image du « jeu » : celle du faux jeu, qui n'a aucune fonction du jeu (fonction répond introuvable).
__declspec(dllexport) void* getGameImage(size_t* taille) {
    auto b = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    *taille = reinterpret_cast<IMAGE_NT_HEADERS*>(b + reinterpret_cast<IMAGE_DOS_HEADER*>(b)->e_lfanew)->OptionalHeader.SizeOfImage;
    return b;
}
__declspec(dllexport) BOOL memRead(const void* a, void* o, size_t n) { SIZE_T lu = 0; return ReadProcessMemory(GetCurrentProcess(), a, o, n, &lu) && lu == n; }
/// Pour le faux jeu : la dernière vitesse donnée au jeu (en millièmes, -1 si aucune), et le nombre d'appels.
__declspec(dllexport) long fauxEchelle() { return g_echelle; }
__declspec(dllexport) long fauxAppels() { return g_appels; }
__declspec(dllexport) BOOL pedEntier(const uint64_t* e) { return pedEntier_(*e); }
/// Pour le faux jeu : les personnages allégés, repris, et les coups tirés par l'un d'eux encore incomplet.
__declspec(dllexport) const char* fauxGens() {
    std::lock_guard<std::mutex> l(g_verrou);
    static char t[400];
    int restent = 0;
    for (auto& [e, q] : g_entierA) restent += existe(e) && !pedEntier_(e);
    snprintf(t, sizeof t, "gens : rendus %d fois, repris %d fois, encore incomplets %d ; coups %d, dont %d par un incomplet ; témoins %d, tireur incomplet (chute) %d, tireur parti %d ; appels refusés hors script %ld", g_alleges, g_rappeles, restent, g_coups, g_tirsFautifs, g_reactions, g_chutes, g_absents, g_horsScript.load());
    return t;
}
__declspec(dllexport) int fauxScripts() { std::lock_guard<std::mutex> l(g_verrou); return int(g_scripts.size()); }
}
