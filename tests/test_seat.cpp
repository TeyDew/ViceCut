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
