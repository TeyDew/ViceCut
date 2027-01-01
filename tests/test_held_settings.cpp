// Les réglages du clip affiché (playback.h) : ils ne changent ni pendant le chargement du suivant, ni quand on demande la fermeture, seulement une fois le clip parti.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

static std::string ecrire(int n) {
    std::string s = "lumieres 0 0 10 ";
    for (int i = 0; i < n; i++) s += std::string(i ? ";" : "") + "a,0,10,0,10,-2,0,-1,0,0,0,0/0,0,0,0,1,2,3,0,0,0,1,1,1,5,10,20,40,1,0";
    return s;
}
static size_t lampes() { return lumieres::g_film.l.size(); }
static int pistesReglees() { return int(g_feux.size()); }
int main() {
    SetConsoleOutputCP(65001);
    reglerEnfin();
    ordre(ecrire(1)), ordre("monde 0 22 30 1 0"), ordre("feux 3,1.0,n,1"), ordre("cachees 5"), ordre("voirLumieres 1 0");
    verifier(lampes() == 1 && ambiance::g_monde.h == 22 && pistesReglees() == 1 && g_cachees == 5, "sans rien en route, un réglage vaut tout de suite");
    ordre("ouvrir 0000-00-00_00-00-00 0 0 #1");
    ordre(ecrire(2)), ordre("monde 0 6 15 1 0");
    verifier(lampes() == 1 && ambiance::g_monde.h == 22 && pistesReglees() == 1 && g_cachees == 5, "pendant que le suivant se charge, le clip garde les siens");
    reglerEnfin();
    verifier(lampes() == 2 && ambiance::g_monde.h == 6, "parti, ceux du suivant valent");
    verifier(pistesReglees() == 0 && g_cachees == 0, "et ce que le suivant n'a pas redit est oublié");
    ordre("ouvrir 0000-00-00_00-00-00 0 0 #2"), ordre(ecrire(1)), ordre("ouvrir 0000-00-00_00-00-00 0 0 #3"), ordre(ecrire(3));
    reglerEnfin();
    verifier(lampes() == 3, "deux demandes de suite : la dernière l'emporte");
    ordre("voirLumieres 1 0"), ordre("monde 0 6 15 1 0");
    ordre("fermer"), ordre("montrer 4");
    verifier(lampes() == 3 && ambiance::g_monde.h == 6 && !lumieres::g_montrer, "à la fermeture, il garde ses lampes mais plus leurs repères");
    reglerEnfin();
    verifier(lampes() == 0 && ambiance::g_monde.h == 0 && !lumieres::g_montrer, "fermé, plus rien");
    verifier(g_montrer == 4, "sauf un contour demandé entre-temps");
    ordre(ecrire(1));
    verifier(lampes() == 1, "et un réglage vaut de nouveau tout de suite");
    if (chargeur.joinable()) chargeur.join();
    printf(rates ? "%d ratés\n" : "tout est bon\n", rates);
    return rates;
}
