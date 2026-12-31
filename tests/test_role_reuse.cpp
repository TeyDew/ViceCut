// Une copie change de rôle, puis l'ancien rôle revient (playback.h, demander) : il doit la redemander avec sa tenue ou ses pièces, pas la reprendre telle quelle.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
static uint64_t ret[4];
static int posees;
static std::string posee;
static uint64_t* appeler() { memset(ret, 0, sizeof ret); return ret; }

static std::unique_ptr<Lecteur> scene(uint8_t genre) {
    auto l = std::make_unique<Lecteur>();
    aFaire.clear(), livrees.clear();
    l->P = std::make_unique<Prise>(), l->P->pistes.resize(2), l->P->duree = 100, l->P->version = 7;
    for (int i = 0; i < 2; i++) {
        Piste& p = l->P->pistes[size_t(i)];
        p.genre = genre, p.modele = 7, p.id = uint32_t(i + 1), p.debut = p.vue = i ? 50.f : 0.f, p.fin = i ? 100.f : 40.f;
        p.cles = {{p.debut, {1, 1, 0}, {}}, {p.fin, {1, 1, 0}, {}}};
        if (genre == prise::Voiture) p.pieces = {uint32_t(10 + i), 5}, memcpy(p.plaque, i ? "BB2  22B" : "AA1  11A", 9);
        else p.tenues = {{0.f, {allure::Piece{}}}}, p.tenues[0].second[0].objet = uint32_t(100 + i);
    }
    Acteur a{};
    a.e = {77, 88}, a.genre = genre, a.modele = 7, a.cree = true, a.habits = 1, a.piste = -1, a.p = {1, 1, 0, 0}, a.ne = 1;
    l->parEntite[Lecteur::cle(a.e)] = 0, l->acteurs.push_back(std::move(a));
    l->P->pistes[0].acteur = l->P->pistes[1].acteur = 0;
    l->t = l->tv = 10;
    return l;
}
static const Demande* demandee(int piste) {
    for (const Demande& d : aFaire) if (d.piste == piste) return &d;
    return nullptr;
}
int main() {
    SetConsoleOutputCP(65001);
    vh::nativeInit = [](uint64_t) {}, vh::nativePush64 = [](uint64_t) {}, vh::nativeCall = appeler;
    for (uint8_t genre : {uint8_t(prise::Voiture), uint8_t(prise::Ped)}) {
        printf("%s\n", genre == prise::Voiture ? "voiture" : "passant");
        auto l = scene(genre);
        l->demander();
        const Demande* d = demandee(0);
        verifier(d && d->deja == Entite{77, 88}, "le rôle revenu fait rhabiller sa copie");
        verifier(d && (genre == prise::Voiture ? d->pieces == std::vector<uint32_t>{10, 5} && d->plaque == "AA1  11A" : d->porte.size() == 1 && d->porte[0].objet == 100), "avec ce que dit la prise pour lui");
        verifier(l->acteurs[0].habits == 0 && l->acteurs[0].loge, "la copie est retenue pour lui");
        const size_t n = aFaire.size();
        l->demander();
        verifier(aFaire.size() == n, "une seule fois");
        livrees.push_back({session, 0, {77, 88}, true, 7, genre, false, true, false});
        aFaire.clear(), l->demander();
        verifier(l->P->pistes[0].acteur == 0 && !demandee(0), "rhabillée, il la garde");
        l->demander();
        verifier(!demandee(0), "et n'en redemande plus");

        l = scene(genre);
        l->acteurs[0].habits = 0, l->demander();
        verifier(!demandee(0) && l->P->pistes[0].acteur == 0, "une copie qui porte déjà la sienne n'est pas rhabillée");
        l = scene(genre);
        l->P->pistes[1].pieces = l->P->pistes[0].pieces, memcpy(l->P->pistes[1].plaque, l->P->pistes[0].plaque, 16), l->P->pistes[1].tenues = l->P->pistes[0].tenues, l->demander();
        verifier(!demandee(0) && l->P->pistes[0].acteur == 0, "ni celle d'un rôle qui porte la même chose");
        l = scene(genre);
        l->P->pistes[0].pieces.clear(), l->P->pistes[0].tenues.clear(), l->demander();
        verifier(!demandee(0) && l->P->pistes[0].acteur == 0 && (genre == prise::Ped || l->acteurs[0].habits == 0), "un rôle dont la prise ne dit pas l'allure garde sa copie");
        l = scene(genre);
        l->acteurs[0].loge = true, l->demander();
        verifier(!demandee(0) && l->P->pistes[0].acteur == 0, "ni celle que l'on habille en ce moment");
        // l'autre rôle commence dans six secondes, et garde la même copie
        l = scene(genre);
        l->P->pistes[0].fin = 15, l->P->pistes[1].debut = 16, l->demander();
        verifier(demandee(0) && demandee(0)->deja == Entite{77, 88} && !(demandee(1) && demandee(1)->deja), "un rôle à venir ne la retient pas : celui qui est en scène la rhabille");
        l = scene(genre);
        l->P->pistes[0].fin = 15, l->P->pistes[1].debut = 16;
        for (Cle& c : l->P->pistes[0].cles) c.p[0] = 50;
        l->demander();
        verifier(demandee(0) && demandee(0)->deja == Entite{77, 88} && l->P->pistes[1].acteur < 0, "même s'il est plus près de la caméra");
    }
    vh::vehiclePlateSet = [](Entite, const char* x) -> BOOL { return posees++, posee = x, TRUE; };
    for (int joue : {0, 1})
        for (bool vide : {false, true}) {
            printf("voiture en scène de rang %d, %s, l'autre rôle dans six secondes\n", joue, vide ? "sans pièces connues" : "les mêmes pièces");
            auto l = scene(prise::Voiture);
            Piste &j = l->P->pistes[size_t(joue)], &s = l->P->pistes[size_t(1 - joue)];
            j.debut = 0, j.fin = 15, s.debut = 16, s.fin = 60, j.cles[0].t = 0, j.cles[1].t = 15, s.cles[0].t = 16, s.cles[1].t = 60;
            if (vide) j.pieces.clear(), s.pieces.clear(); else s.pieces = j.pieces, memcpy(s.plaque, j.plaque, 16);
            posees = 0, l->acteurs[0].habits = 1 - joue;
            l->demander(), l->acteurs[0].aspectBon = true;
            for (int k = 0; k < 4; k++) l->demander();
            verifier(l->acteurs[0].habits == joue && l->acteurs[0].aspectBon && j.acteur == 0, "elle reste à celui qui est en scène, sans va-et-vient");
            if (vide) verifier(posees == 1 && posee == std::string(j.plaque), "avec sa plaque, posée une fois");
        }
    printf("la voiture en scène change de peinture pendant que l'autre rôle attend\n");
    for (int joue : {0, 1}) {
        auto l = scene(prise::Voiture);
        Piste &j = l->P->pistes[size_t(joue)], &s = l->P->pistes[size_t(1 - joue)];
        j.debut = 0, j.fin = 15, s.debut = 16, s.fin = 60, j.cles[0].t = 0, j.cles[1].t = 15, s.cles[0].t = 16, s.cles[1].t = 60;
        s.pieces = j.pieces, memcpy(s.plaque, j.plaque, 16), l->acteurs[0].habits = joue;
        aspect::Etape e{};
        e.t = 9, e.pieces = {33, 5}, memcpy(e.plaque, j.plaque, sizeof e.plaque), j.aspects = {e};
        l->t = l->tv = 8.5f, l->demander();
        l->t = l->tv = 9.5f, l->demander(), l->demander();
        verifier(j.acteur == 0 && l->acteurs[0].habits == joue && !demandee(joue), "elle garde sa copie");
    }
    printf("passant qui approche\n");
    auto l = scene(prise::Ped);
    l->regard = {1, 90, 0, 0}, l->demander();
    verifier(l->P->pistes[0].acteur == 0 && l->P->pistes[0].nu && !demandee(0), "de loin, il joue en attendant");
    l->regard = {1, 50, 0, 0}, l->demander();
    verifier(l->P->pistes[0].acteur == 0 && demandee(0) && demandee(0)->enScene && demandee(0)->deja, "de près, il se rhabille sans quitter la scène");
    l = scene(prise::Ped);
    l->P->pistes[0].debut = 16, l->P->pistes[0].cles[0].t = 16, l->P->pistes[1].debut = 60, l->regard = {1, 90, 0, 0}, l->demander();
    verifier(!l->P->pistes[0].nu, "pas encore en scène, il n'attend pas d'y être");
    l->regard = {1, 20, 0, 0}, l->demander();
    verifier(demandee(0) && !demandee(0)->enScene, "la caméra s'approche avant lui : il est rhabillé d'avance");
    printf(rates ? "RATES : %d\n" : "tout est bon\n", rates);
    return rates;
}
