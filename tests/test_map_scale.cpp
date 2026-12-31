// La taille que la carte donne à ses objets (transforms.h, playback.h), hors du jeu.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
static uint8_t objet_[0x110], source_[0x110];
static float lu(const uint8_t* e, int ou) { float x; memcpy(&x, e + ou, 4); return x; }
static void met(uint8_t* e, int ou, float x) { memcpy(e + ou, &x, 4); }
static int poser(Prise& P, uint64_t modele, float x, float choc, bool racine, float bouge = 0) {
    Piste p;
    p.genre = prise::Objet, p.modele = modele, p.debut = 0, p.vue = choc, p.fin = 20;
    p.cles.push_back({0, {x, 0, 1}, {0, 0, 1}}), p.cles.push_back({choc, {x + bouge, 0, 1}, {0, 0, 1}});
    if (racine) {
        Racine q;
        q.t = choc, q.piste = int(P.pistes.size()), q.p[0] = x, q.p[2] = 1, q.r[2] = 1, p.racine = int(P.racines.size());
        P.racines.push_back(q);
    }
    P.pistes.push_back(std::move(p));
    return int(P.pistes.size()) - 1;
}
int main() {
    SetConsoleOutputCP(65001);
    const Entite e{1, 2};
    place::g_resoudre = [](const Entite*) -> uint8_t* { return objet_; };
    objet_[0x30] = 4;
    uint8_t* s = source_;
    memcpy(objet_ + 0x38, &s, 8);
    met(objet_, 0x5C, -0.2f), met(objet_, 0x6C, -0.2f), met(source_, 0x6C, -0.2f), met(source_, 0x7C, -0.2f);
    met(objet_, 0x40, 1);
    float a = 9;
    verifier(!place::mettreTaille(e, 0.25f) && lu(objet_, 0x5C) == -0.2f, "une zone de zeros n'est pas une matrice");
    met(source_, 0x50, 1);
    verifier(place::lireTaille(e, a) && a == -0.2f, "lue");
    verifier(place::mettreTaille(e, 0.25f) && lu(objet_, 0x5C) == 0.25f && lu(objet_, 0x6C) == 0.25f && lu(source_, 0x6C) == 0.25f && lu(source_, 0x7C) == 0.25f, "ecrite aux quatre places");
    met(source_, 0x7C, 7);
    verifier(!place::mettreTaille(e, 0.5f) && lu(objet_, 0x5C) == 0.25f && lu(source_, 0x6C) == 0.25f, "source inattendue : rien n'est ecrit");
    met(source_, 0x7C, 0.25f), objet_[0x30] = 3;
    verifier(!place::lireTaille(e, a) && !place::mettreTaille(e, 0.5f) && lu(objet_, 0x5C) == 0.25f, "un personnage n'est pas concerne");
    objet_[0x30] = 4, met(objet_, 0x6C, 0.1f);
    verifier(!place::lireTaille(e, a), "deux valeurs differentes : pas une taille");

    auto L = std::make_unique<Lecteur>();
    L->P = std::make_unique<Prise>();
    Prise& P = *L->P;
    P.duree = 20;
    const int pousse = poser(P, 1, 20, 5, true, 0.05f), penche = poser(P, 1, 40, 5, true), casse = poser(P, 1, 60, 5, true);
    const int morceau = poser(P, 1, 62, 5.2f, false), autre = poser(P, 2, 62, 5.2f, false), loin = poser(P, 1, 90, 5.2f, false), avant = poser(P, 1, 21, 3, false);
    const int plie = poser(P, 1, 120, 5, true), debut = poser(P, 1, 140, 0.1f, true);
    rattacher(P);
    const auto r = [&](int i) -> Racine& { return P.racines[size_t(P.pistes[size_t(i)].racine)]; };
    verifier(P.pistes[size_t(morceau)].bris == P.pistes[size_t(casse)].racine, "un morceau ne tout pres vient de lui");
    verifier(P.pistes[size_t(autre)].bris < 0 && P.pistes[size_t(loin)].bris < 0 && P.pistes[size_t(avant)].bris < 0, "ni un autre modele, ni trop loin, ni avant le choc");
    r(casse).taille = -0.2f, r(pousse).taille = 0.3f;
    verifier(L->tailleDe(P.pistes[size_t(casse)]) == -0.2f && L->tailleDe(P.pistes[size_t(morceau)]) == -0.2f, "la copie et le morceau ont la taille de la carte");
    verifier(L->tailleDe(P.pistes[size_t(autre)]) == 0 && L->tailleDe(P.pistes[size_t(penche)]) == 0, "sans rien savoir : celle du modele");
    P.pistes[size_t(morceau)].eclatDe = pousse;
    verifier(L->tailleDe(P.pistes[size_t(morceau)]) == 0.3f, "un eclat connu l'emporte sur le voisinage");
    P.pistes[size_t(morceau)].taille = 0;
    verifier(L->tailleDe(P.pistes[size_t(morceau)]) == 0, "la prise le dit a la taille de son modele");
    P.pistes[size_t(pousse)].taille = 0.1f;
    verifier(L->tailleDe(P.pistes[size_t(pousse)]) == 0.1f, "la prise l'emporte");
    r(penche).tete = P.pistes[size_t(casse)].racine;
    verifier(L->tailleDe(P.pistes[size_t(penche)]) == -0.2f, "touche deux fois : celle du premier choc");
    r(plie).suivante = P.pistes[size_t(debut)].racine, r(debut).suivante = P.pistes[size_t(plie)].racine;
    verifier(L->tailleDe(P.pistes[size_t(plie)]) == 0, "deux jumelles sans taille : pas de boucle");
    r(debut).taille = 0.5f;
    verifier(L->tailleDe(P.pistes[size_t(plie)]) == 0.5f, "une jumelle la donne");
    printf("%d ECHEC\n", rates);
    fflush(stdout), ExitProcess(UINT(rates));  // sans défaire le lecteur : il n'a pas de jeu
}
