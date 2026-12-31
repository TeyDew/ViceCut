// Le jeu refuse d'asseoir quelqu'un, ou sa voiture est refaite sous lui : combien de temps ne le voit-on pas ; et ce que disent les marques des effets d'une prise.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
/// Le temps qu'il passe caché, en ms, quand le jeu refuse de l'asseoir pendant REFUS ms. Soixante images par seconde ; le script le redemande toutes les quatre.
static int cache(Lecteur& l, bool joueur, int refus, bool juste_apres_un_saut, bool* porte = nullptr) {
    Piste p;
    p.joueur = joueur;
    Acteur a;
    a.montre = !juste_apres_un_saut || joueur, a.auto_ = 5, a.enSiege = false;
    l.tics = 1000, l.ticsSaut = juste_apres_un_saut ? 1000 : 0, a.assisLe = 1000;
    int n = 0;
    for (int i = 0; i < 240; i++, l.tics++) {
        const ULONGLONG m = 50000 + ULONGLONG(i) * 1000 / 60;
        if (a.essaisAssis >= 3) a.auto_ = -1;
        else if (i % 4 == 0) Lecteur::asseoir(a, i * 1000 / 60 >= refus, m);
        a.montre = l.assisSeVoit(a, p);
        n += !a.montre;
    }
    if (porte) *porte = a.auto_ == -1;
    return n * 1000 / 60;
}
/// Sa voiture est refaite sous lui toutes les 3 s, et le jeu refuse d'y asseoir quelqu'un pendant REFUS ms : le temps caché en 12 s. AVANT : la règle de la 0.6.1.
static int refaite(Lecteur& l, int refus, bool avant) {
    Piste p;
    p.joueur = true;
    Acteur a;
    a.montre = true, a.auto_ = 5, a.enSiege = true;
    l.tics = 1000, l.ticsSaut = 0;
    int n = 0;
    for (int i = 0; i < 720; i++, l.tics++) {
        const int ms = i * 1000 / 60, de = ms % 3000;
        if (i % 180 == 0) a.enSiege = false, a.auto_ = 5, a.essaisAssis = 0, a.deboutDe = 0, a.assisLe = l.tics;
        if (a.essaisAssis >= 3) a.auto_ = -1;
        else if (i % 4 == 0) {
            if (!avant) Lecteur::asseoir(a, de >= refus, 50000 + ULONGLONG(ms));
            else a.enSiege = de >= refus;
        }
        a.montre = avant ? a.auto_ == -1 || a.enSiege : l.assisSeVoit(a, p);
        n += !a.montre;
    }
    return n * 1000 / 60;
}
int main() {
    SetConsoleOutputCP(65001);
    static Lecteur l;
    bool porte = false;
    verifier(cache(l, true, 0, false) == 0, "le joueur que le jeu assoit tout de suite se voit");
    verifier(cache(l, true, 100000, false, &porte) == 0 && porte, "le joueur que le jeu n'assoit jamais (voiture refaite) se voit, et finit porté");
    verifier(cache(l, true, 100000, true) == 0, "de même juste après un saut");
    verifier(cache(l, false, 150, false, &porte) == 0 && !porte, "un conducteur assis en 150 ms ne clignote pas, et n'est pas porté");
    const int long_ = cache(l, false, 100000, true, &porte);
    printf("      un conducteur jamais assis, après un saut : caché %d ms\n", long_);
    verifier(long_ <= 550 && porte, "un conducteur que le jeu n'assoit jamais revient en une demi-seconde");
    printf("      voiture refaite 4 fois, siège refusé 1,2 s : caché %d ms avant, %d ms maintenant\n", refaite(l, 1200, true), refaite(l, 1200, false));
    verifier(refaite(l, 1200, true) > 4000 && refaite(l, 1200, false) == 0, "le joueur dont la voiture est refaite sous lui ne disparaît plus");
    Acteur lent;
    lent.auto_ = 5;
    Lecteur::asseoir(lent, false, 1000), Lecteur::asseoir(lent, false, 3000);
    verifier(lent.essaisAssis < 3, "un à-coup de deux secondes entre deux refus ne le fait pas porter");
    Acteur arrete, roule;
    arrete.auto_ = roule.auto_ = 5;
    for (int i = 0; i < 12; i++) Lecteur::asseoir(arrete, false, 1000 + 66 * i, true), Lecteur::asseoir(roule, false, 1000 + 66 * i, false);
    verifier(arrete.essaisAssis == 3 && arrete.porteArret && roule.essaisAssis == 3 && !roule.porteArret, "porté pendant l'arrêt, il retrouve son siège au départ ; porté en pleine lecture, il le reste");
    Lecteur::asseoir(lent, true, 3100);
    verifier(!lent.deboutDe, "assis, il repart de zéro");
    const struct { const char* quoi; std::vector<uint8_t> m; bool douilles, gestes; } prises[]{{"ancienne, sans marque", {}, false, false}, {"0.5.4 à 0.6.1", {1}, true, false},
        {"flammes des tirs", {2}, true, false}, {"gestes", {1, 3}, true, true}, {"flammes et gestes", {2, 3}, true, true}, {"gestes seuls", {3}, false, true}};
    for (const auto& x : prises) {
        Prise P;
        for (uint8_t m : x.m) P.marquer(m);
        verifier(P.avecDouilles == x.douilles && P.avecGestes == x.gestes, x.quoi);
    }
    puts(rates ? "RATE" : "tout est bon");
    return rates;
}
