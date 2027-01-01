// La fin d'une chute (playback.h) : le jeu redresse d'un coup le repère du corps, l'arme dans son dos ne bouge pas. Sa trace a une image de retard sur lui.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

static Cle cle(float t, float x, float y, float z, float a, float b, float c) { return Cle{t, {x, y, z}, {a, b, c}}; }
/// De combien, au pire, l'arme rejouée s'écarte de sa trace, image par image, à IPS images par seconde.
static float pire(const Prise& P, float de, float a, float ips, float* saut = nullptr) {
    const Piste &q = P.pistes[0], &p = P.pistes[1];
    float mieux = 0;
    Vec avant{};
    for (int i = 0; de + i / ips <= a; i++) {
        const float x = de + i / ips;
        Vec o, r, u, v;
        placeEn(q, x, o, r), placeEn(p, x, u, v);
        const mains::Repere e = vuDe(P, p, q, x, mains::EnRetard), ici = mains::suite(enRepere(o, r), e.q, e.p);
        const Vec w{ici.p[0], ici.p[1], ici.p[2], 0};
        mieux = std::max(mieux, std::sqrt(d2(w, u)));
        if (saut && i) *saut = std::max(*saut, std::sqrt(d2(w, avant)));
        avant = w;
    }
    return mieux;
}
static Prise scene(float bond, float cap) {
    Prise P;
    P.pistes.resize(2);
    Piste &q = P.pistes[0], &p = P.pistes[1];
    q.genre = prise::Ped, p.genre = prise::Objet;
    for (int i = 0; i < 20; i++) {
        const float t = 10 + i * 0.022f, g = 0.004f * float(i);
        P.images.push_back(t);
        if (i < 10) q.cles.push_back(cle(t, 100 + g, 50, 2.79f, -0.4f, 1.1f, 2.1f));
        else q.cles.push_back(cle(t, 100 + g, 50, 2.79f + bond, 0, 0, cap));
        p.cles.push_back(cle(t, 99.8f + g, 49.8f, 2.77f, 0.4f, 2.6f, -1.4f));
    }
    P.duree = 11;
    return P;
}
int main() {
    SetConsoleOutputCP(65001);
    const Prise P = scene(0.79f, -1.8f);
    const Piste& q = P.pistes[0];
    verifier(redresse(q, P.images[9], P.images[10]) && redresse(q, P.images[10], P.images[9]), "le redressement est vu entre ses deux images, dans les deux sens");
    verifier(!redresse(q, P.images[8], P.images[9]) && !redresse(q, P.images[10], P.images[11]), "et pas à côté");
    verifier(!redresse(P.pistes[1], P.images[0], P.images[19]), "ni sur une arme");
    for (const float ips : {24.f, 30.f, 60.f, 144.f, 480.f}) {
        float saut = 0;
        const float e = pire(P, P.images[2], P.images[17], ips, &saut);
        printf("      %3.0f images/s : %.1f mm de sa trace au pire, %.1f mm d'une image à l'autre\n", double(ips), double(e * 1000), double(saut * 1000));
        verifier(e < 0.02f && saut < 0.03f, "l'arme reste dans son dos");
    }
    const Prise D = scene(0, 2.1f);  // couché puis assis sur place, sans changer de cap
    verifier(pire(D, D.images[2], D.images[17], 144) < 0.02f, "pareil sans changer de hauteur ni de cap");
    printf(rates ? "%d ratés\n" : "tout est bon\n", rates);
    return rates;
}
