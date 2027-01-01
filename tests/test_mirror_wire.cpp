// Essai du pied d'un rétroviseur tombé (playback.h, piedDuFil), sans le jeu.
#include <windows.h>
#include "../core/recorder.h"
#include "../core/playback.h"
#include <cstdio>
using squelette::Os;
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
static std::vector<Os> places(std::initializer_list<float> x) {
    std::vector<Os> r;
    for (float v : x) r.push_back(Os{{0, 0, 0, 1}, {0.88f + v, 0.58f, 0.34f}});
    return r;
}
int main() {
    using lecture::piedDuFil;
    verifier(piedDuFil(places({0, 0, 0.11f}), nullptr) == 3, "deux os confondus et un seul au loin : le fil reste au pied, la glace part");
    verifier(piedDuFil(places({0, 0.08f, 0.15f}), nullptr) == 3, "le deuxieme os a 8 cm : au pied quand meme");
    verifier(piedDuFil(places({0, 0.15f, 0.15f, 0.2f}), nullptr) == 3, "quatre os : seuls les deux premiers restent");
    verifier(piedDuFil(places({0, 0.01f, 0.02f, 0.2f}), nullptr) == 7, "un os de plus tout pres du pied reste aussi");
    verifier(piedDuFil(places({0, 0.2f, 0.01f}), nullptr) == 0, "plus rien ne montrerait la glace : on ne garde rien");
    verifier(piedDuFil(places({0, 0, 0}), nullptr) == 0, "tous confondus : on ne garde rien");
    const float la[4][3]{{0, 0, 0}, {0.1f, 0, 0}, {0.005f, 0, 0}, {0.2f, 0, 0}};
    verifier(piedDuFil(places({0, 0.1f, 0.3f, 0.35f}), la) == 7, "pose sur le pied quand la voiture est entiere, parti depuis : il reste");
    const float police[3][3]{{0, 0, 0}, {0, 0, 0}, {0.11f, 0, 0}};
    verifier(piedDuFil(places({0, 0.048f, 0.137f}), police) == 3, "la voiture de police : le deuxieme os colle au pied, ecarte par le choc");
    verifier(piedDuFil(places({0, 0.3f, 0.04f, 0.35f}), nullptr) == 7, "un grand retroviseur : 4 cm du pied, c'est encore le pied");
    verifier(piedDuFil(places({0, 0.1f, 0.04f, 0.12f}), nullptr) == 3, "un petit : a 4 cm, ce ne l'est plus");
    std::vector<Os> tous = places({0});
    tous.resize(64, tous[0]);
    verifier(piedDuFil(tous, nullptr) == 0, "soixante-quatre os confondus");
    tous[63].p[0] += 1;
    verifier(piedDuFil(tous, nullptr) == ~uint64_t(0) >> 1, "soixante-quatre os, le dernier au loin");
    Os o[4]{};
    for (int j = 0; j < 4; j++) o[j] = Os{{0, 0, 0, 1}, {float(j), 2, 3}, true, false, j == 2};
    Vec bas, tourne;
    lecture::dedans({10, 20, 30, 0}, {0.3f, 1.2f, -2.f, 0}, {10, 20, 30 - lecture::SOUS_TERRE, 0}, {}, bas, tourne);
    lecture::reduire(o, 4, bas);
    Vec ou, r;
    lecture::dehors({10, 20, 30, 0}, {0.3f, 1.2f, -2.f, 0}, {o[0].p[0], o[0].p[1], o[0].p[2], 0}, {}, ou, r);
    verifier(std::fabs(ou.x - 10) + std::fabs(ou.y - 20) + std::fabs(ou.z + 20) < 0.001f && o[0].parti && o[0].libre, "un morceau couche : la racine, et le fusil qui y tient, partent sous terre");
    verifier(o[1].p[0] == 2 && o[3].p[0] == 2 && o[1].parti && o[3].parti && !o[1].la, "les autres os sont reduits sur le morceau");
    verifier(o[2].p[0] == 2 && o[2].la && !o[2].parti, "le morceau ne bouge pas");
    Os seule[2]{{{0, 0, 0, 1}, {5, 0, 0}, true, false, true}, {{0, 0, 0, 1}, {6, 0, 0}, true, false, false}};
    lecture::reduire(seule, 2, bas);
    verifier(seule[0].p[0] == 5 && !seule[0].parti && seule[1].p[0] == 5, "la racine est le morceau : elle reste");
    lecture::reduire(seule, 0, bas);
    printf(fautes ? "%d FAUTES\n" : "tout est bon\n", fautes);
    return fautes != 0;
}
