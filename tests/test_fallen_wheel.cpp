// Une roue tombée que montre son double ne se voit plus sur l'essieu (playback.h, morceler), et l'état de tôle suit l'instant même sans tôle (toles). Sans le jeu.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
static uint64_t ret[4];
static uint64_t* appeler() { memset(ret, 0, sizeof ret); return ret; }

constexpr int ROUE = 2, FIL = 3, OS = 5;
/// La voiture (piste 0), sa roue par terre (1), et le double réduit à elle (2).
static std::unique_ptr<Lecteur> scene() {
    auto l = std::make_unique<Lecteur>();
    l->P = std::make_unique<Prise>(), l->P->pistes.resize(3), l->P->duree = 100, l->P->version = 7;
    for (int i = 0; i < 3; i++) {
        Piste& p = l->P->pistes[size_t(i)];
        p.genre = i == 1 ? prise::Objet : prise::Voiture, p.modele = 7, p.id = uint32_t(i + 1), p.debut = p.vue = i ? 48.f : 0.f, p.fin = 90;
        p.cles = {{p.debut, {i ? 6.f : 0.f, 0, 0}, {}}, {p.fin, {i ? 6.f : 0.f, 0, 0}, {}}};
        Acteur a{};
        a.e = {uint64_t(70 + i), 1}, a.genre = prise::Voiture, a.cree = a.montre = true, a.piste = i;
        for (int j = 0; j < OS; j++) a.os.push_back(int16_t(j));
        p.joue = p.acteur = int(l->acteurs.size()), l->acteurs.push_back(std::move(a));
    }
    Arrache m{1, 48};
    m.os = {ROUE, FIL}, m.marques = {0, 0}, m.ou.assign(2, Os{{0, 0, 0, 1}, {0, 0, 0}}), m.sur = 48, m.relais = 2;
    l->P->pistes[0].arraches = {m};
    l->t = l->tv = 50;
    return l;
}
static std::vector<Os> pose(Lecteur& l) {
    std::vector<Os> v(OS, Os{{0, 0, 0, 1}, {1, 1, 0}, true});
    l.morceler(l.P->pistes[0], l.acteurs[0], v.data(), OS);
    return v;
}
int main() {
    SetConsoleOutputCP(65001);
    vh::nativeInit = [](uint64_t) {}, vh::nativePush64 = [](uint64_t) {}, vh::nativeCall = appeler;
    auto l = scene();
    auto v = pose(*l);
    verifier(v[ROUE].parti && !v[ROUE].la && !v[ROUE].libre, "son double la montre : elle n'est plus sur l'essieu");
    verifier(v[0].la && !v[0].parti && v[1].la && v[4].la, "le reste de la voiture ne change pas");
    l->P->pistes[0].arraches[0].tiennent = 2;
    v = pose(*l);
    verifier(v[ROUE].parti && !v[FIL].parti && v[FIL].la, "l'os resté au pied du fil reste");
    l = scene(), l->acteurs[2].montre = false;
    v = pose(*l);
    verifier(v[ROUE].libre && !v[ROUE].parti && std::fabs(v[ROUE].p[0] - 6) < 0.01f, "double pas encore là : la voiture la montre où elle est tombée");
    l = scene(), l->tv = 47;
    v = pose(*l);
    verifier(v[ROUE].la && !v[ROUE].parti, "avant qu'elle parte : sur l'essieu");
    l = scene(), std::swap(l->acteurs[0].os[ROUE], l->acteurs[0].os[4]);
    v = pose(*l);
    verifier(v[4].parti && !v[ROUE].parti, "une copie aux os rangés autrement : le bon os");

    // L'état de tôle, sur une copie qui n'a pas de tôle.
    l = scene();
    Piste& p = l->P->pistes[0];
    l->P->o.assign(64, 0), tole::g_crochet = 1;
    p.toles = {{40, 0, true}};
    auto vieux = std::make_shared<tole::Etat>();
    vieux->partis.assign(OS, 1), p.etatTole = vieux, p.toleLue = 7;
    l->tv = 30, l->toles();
    verifier(!p.etatTole, "revenu avant la première bosse : plus rien n'est parti");
    p.etatTole = vieux, p.toleLue = 7, l->tv = 50, l->toles();
    verifier(p.etatTole && p.etatTole != vieux && p.etatTole->partis.empty(), "après : l'état de cet instant, pas celui d'un autre");
    verifier(l->voulues.empty(), "sans tôle, rien n'est demandé au jeu");
    printf("%s\n", rates ? "des échecs" : "tout est bon");
    return rates;
}
