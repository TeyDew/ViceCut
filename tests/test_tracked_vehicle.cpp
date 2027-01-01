// La voiture du joueur qu'un script du jeu retient (playback.h). Vu en jeu : pendant le clip, ce script lâche la vraie. Supposé, et recopié ici : il suit la copie, et
// celle-ci supprimée, il en refait une neuve sur la vraie.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

enum { MOI = 1, VRAIE = 2, COPIE = 3, AUTRE = 4, NEUVE = 5 };
struct Chose { bool la = false, mission = false, fige = false; int chauffeur = 0; };
static Chose monde[6];
static int suivie, dans, lent, assises;  // ce que suit le script, où est le joueur, combien de millisecondes de jeu il dort
static float msJeu, reveil, echelle = 1, rue = 1;
static std::atomic<bool> arret{false};
static int arretA = -1;  // combien d'images avant que le mod s'en aille
static uint64_t id, args[16], ret[4];
static int nArgs;
static Entite numero(int i) { return i ? Entite{uint64_t(i), 9} : Entite{}; }
/// Une image. Le script dort à l'horloge du jeu ; réveillé, il retient celle où il voit le joueur et lâche l'autre ; la sienne partie, une neuve, et celle qui est dessous s'en va.
static void script() {
    if (arretA > 0 && !--arretA) arret = true;
    msJeu += 16 * echelle;
    if (msJeu < reveil) return;
    reveil = msJeu + float(lent);
    if (dans && dans != suivie) {
        if (suivie && monde[suivie].la) monde[suivie].mission = monde[suivie].fige = false;
        suivie = dans, monde[dans].mission = true;
    }
    if (suivie && !monde[suivie].la) {
        if (monde[VRAIE].la && !monde[VRAIE].mission) monde[VRAIE] = {};
        monde[NEUVE] = {true, true}, suivie = NEUVE;
    }
}
static uint64_t* appeler() {
    memset(ret, 0, sizeof ret);
    const auto rendre = [](int i) { const Entite e = numero(i); memcpy(ret, &e, 16); };
    const int i = args[0] < 6 ? int(args[0]) : 0;
    if (id == jeu::PLAYER_PED_ID) rendre(MOI);
    else if (id == jeu::DOES_ENTITY_EXIST) ret[0] = monde[i].la;
    else if (id == jeu::IS_ENTITY_A_MISSION_ENTITY) ret[0] = monde[i].mission;
    else if (id == jeu::GET_PED_IN_VEHICLE_SEAT) rendre(monde[i].chauffeur);
    else if (id == jeu::FREEZE_ENTITY_POSITION) monde[i].fige = args[2] & 1;
    else if (id == jeu::SET_VEHICLE_DENSITY || id == jeu::SET_PED_DENSITY) { const auto x = uint32_t(args[0]); memcpy(&rue, &x, 4); }
    else if (id == jeu::SET_TIME_SCALE) { const auto x = uint32_t(args[0]); memcpy(&echelle, &x, 4); }
    else if (id == jeu::SET_PED_INTO_VEHICLE) monde[dans].chauffeur = 0, dans = int(args[2]), monde[dans].chauffeur = MOI, assises++;
    return ret;
}
static void scene(Lecteur& l, bool bouge = true) {
    for (Chose& c : monde) c = {};
    monde[MOI].la = monde[VRAIE].la = monde[COPIE].la = monde[AUTRE].la = true;
    monde[VRAIE].mission = monde[COPIE].mission = true;
    echelle = 1, reveil = 0, suivie = VRAIE, dans = COPIE, monde[COPIE].chauffeur = MOI, assises = 0;
    l.acteurs.clear(), l.parEntite.clear(), rue = 1;
    Acteur a{};
    a.e = numero(MOI), a.genre = prise::Ped, a.bouge = bouge, l.acteurs.push_back(std::move(a));
    Acteur v{};
    v.e = numero(VRAIE), v.genre = prise::Voiture, l.parEntite[Lecteur::cle(v.e)] = 1, l.acteurs.push_back(std::move(v));  // gel refusé pendant le clip
    l.suivies = {numero(AUTRE), numero(VRAIE)}, monde[AUTRE].mission = true;
    monde[VRAIE].fige = true;
    for (int k = 0; k < 2 + lent / 8; k++) script();
    echelle = 0.001f;  // ce que laisse la relecture
}
static void fermer() {
    monde[COPIE] = {}, dans = 0, echelle = 1;
    for (int k = 0; k < 5 + lent / 2; k++) script();
}
int main() {
    SetConsoleOutputCP(65001);
    vh::nativeInit = [](uint64_t x) { id = x, nArgs = 0; };
    vh::nativePush64 = [](uint64_t x) { args[nArgs++ & 15] = x; };
    vh::nativeCall = appeler;
    vh::scriptWait = [](auto) { Sleep(1), script(); };
    static Lecteur l;
    for (int n : {0, 100, 700}) {
        lent = n;
        scene(l);
        verifier(!monde[VRAIE].mission && suivie == COPIE, "pendant le clip, le script est passé à la copie");
        fermer();
        verifier(!monde[VRAIE].la && monde[NEUVE].la, "sans rien faire, la vraie est remplacée");
        scene(l);
        verifier(l.rattacher() == numero(MOI) && monde[VRAIE].mission && suivie == VRAIE && dans == VRAIE && monde[VRAIE].fige && l.acteurs[1].gele && !rue, "il repasse par la sienne, figée, et le script la retient de nouveau");
        monde[VRAIE].chauffeur = 0;
        fermer();
        verifier(monde[VRAIE].la && !monde[NEUVE].la, "la copie partie, la vraie reste et rien ne naît");
    }
    lent = 50;
    scene(l), monde[VRAIE].mission = true;
    verifier(!l.rattacher() && !assises, "toujours retenue : il ne bouge pas");
    scene(l, false);
    verifier(!l.rattacher() && !assises, "joueur que la fermeture ne remettra pas à sa place : on n'y touche pas");
    scene(l), monde[VRAIE].chauffeur = AUTRE;
    verifier(!l.rattacher() && !assises, "quelqu'un au volant : personne n'est délogé");
    scene(l), monde[VRAIE].la = false;
    verifier(!l.rattacher() && !assises, "partie pendant le clip : rien");
    scene(l), reveil = 1e9f;
    const ULONGLONG t = GetTickCount64();
    verifier(l.rattacher() == numero(MOI) && GetTickCount64() - t < 2500 && l.suivies.empty(), "le script ne répond pas : la fermeture continue");
    g_arret = &arret, scene(l), reveil = 1e9f, arretA = 20;
    const ULONGLONG u = GetTickCount64();
    verifier(l.rattacher() == numero(MOI) && GetTickCount64() - u < 900, "le mod s'en va : il n'attend presque pas");
    printf(rates ? "%d ratés\n" : "tout est bon\n", rates);
    return rates;
}
