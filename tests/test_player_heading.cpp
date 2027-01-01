// Un personnage remis à sa place (playback.h). Lu dans le jeu : il garde à part le cap qu'il veut prendre, et SET_ENTITY_ROTATION n'y touche pas. Supposé, et recopié
// ici sans le prouver : ce cap voulu, resté vers le nord, le faisait se retourner une fois rendu au joueur.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

static uint64_t id, args[16], ret[4];
static int nArgs;
static float cap, voulu;
static uint64_t* appeler() {
    memset(ret, 0, sizeof ret);
    if (id == jeu::SET_ENTITY_ROTATION) memcpy(&cap, reinterpret_cast<const char*>(args + 2) + 8, 4);
    else if (id == jeu::SET_PED_DESIRED_HEADING) memcpy(&voulu, args + 2, 4);
    return ret;
}
static void image() { cap += std::clamp(voulu - cap, -0.05f, 0.05f); }
int main() {
    SetConsoleOutputCP(65001);
    vh::nativeInit = [](uint64_t x) { id = x, nArgs = 0; };
    vh::nativePush64 = [](uint64_t x) { args[nArgs++ & 15] = x; };
    vh::nativeCall = appeler;
    const Entite e{1, 9};
    const Vec avant{0, 0, 1.89f, 0};
    cap = voulu = 0.01f;
    vh::appel(jeu::SET_ENTITY_ROTATION, e, avant, 2, true);
    verifier(cap == 1.89f, "la rotation seule le remet d'abord dans le bon sens");
    for (int k = 0; k < 100; k++) image();
    verifier(std::abs(cap - 0.01f) < 0.01f, "puis il se retourne vers le cap qu'il voulait");
    remettreCap(e, avant);
    for (int k = 0; k < 100; k++) image();
    verifier(cap == 1.89f, "son cap voulu rendu aussi, il ne bouge plus");
    printf(rates ? "%d ratés\n" : "tout est bon\n", rates);
    return rates;
}
