// Les ombres des lumières posées au montage : ce que le jeu reçoit pour chacune. Il ne calcule l'ombre que d'une lampe qui a ses drapeaux d'ombre et un numéro à elle,
// le même d'une image à l'autre (lamp.h).
#include <windows.h>
#include <cstdio>
#include <set>
#include "../core/lights.h"
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
struct Recue { uint32_t genre, drapeaux; uint64_t numero; };
static std::vector<Recue> recues;
static void* __fastcall creer(void* o, uint32_t drapeaux, const Vec*, const Vec*, float) {
    memset(o, 0, 0x3D0);
    const uint32_t ampoule = 1;
    memcpy(static_cast<uint8_t*>(o) + 0x7C, &drapeaux, 4), memcpy(static_cast<uint8_t*>(o) + 0x84, &ampoule, 4);
    return o;
}
static void __fastcall numeroter(void* o, uint64_t n) { memcpy(static_cast<uint8_t*>(o) + 0x340, &n, 8); }
static int __fastcall poser(void* o, const void*, uint32_t, const void*) {
    Recue r;
    memcpy(&r.genre, static_cast<uint8_t*>(o) + 0x84, 4), memcpy(&r.drapeaux, static_cast<uint8_t*>(o) + 0x7C, 4), memcpy(&r.numero, static_cast<uint8_t*>(o) + 0x340, 8);
    recues.push_back(r);
    return 0;
}
/// Le tri du jeu avant de calculer les ombres (game+0x54C1C20).
static bool aSonOmbre(const Recue& r) { return r.numero && (r.drapeaux & 0x180); }
/// Ceux que le jeu donne à la lumière d’une explosion (game+0x1180340), plus 0x400 : les arbres.
constexpr uint32_t COMME_LE_JEU = 0x5D0;
static std::vector<Recue> image(const char* genres, const char* ombres) {
    const float v[lumieres::VALEURS]{1, 1, 1, 2, 20, 20, 60, 0.5f, 1};
    std::vector<lampe::Lampe> l;
    for (uint32_t i = 0; genres[i]; i++) lumieres::lampes(genres[i], ombres[i] == '1' ? i + 1 : 0, {float(i), 0, 2, 0}, {}, v, 1, l);
    recues.clear();
    for (const auto& x : l) lampe::poser(x);
    return recues;
}
int main() {
    SetConsoleOutputCP(65001);
    lampe::g_creer = creer, lampe::g_numeroter = numeroter, lampe::g_poser = poser, lampe::g_etat = 1;
    lampe::g_tourner = [](void*, const Vec*, const Vec*) {}, lampe::g_portee = [](void*, float) {}, lampe::g_finir = [](void*) {};
    const auto a = image("pfbran", "111111"), b = image("pfbran", "111111");
    verifier(a.size() == 13 && !lampe::g_fautes, "six lumières, treize lampes (l'anneau en a huit)");
    bool toutes = true, memes = true;
    std::set<uint64_t> numeros;
    for (size_t i = 0; i < a.size(); i++) toutes &= aSonOmbre(a[i]) && a[i].drapeaux == COMME_LE_JEU, memes &= a[i].numero == b[i].numero, numeros.insert(a[i].numero);
    verifier(toutes, "chacune a son ombre, avec les drapeaux du jeu");
    verifier(memes, "le même numéro à l'image suivante");
    verifier(numeros.size() == a.size(), "jamais deux fois le même numéro");
    bool aucune = true;
    for (const auto& r : image("pfbran", "000000")) aucune &= !aSonOmbre(r) && !(r.drapeaux & lampe::AVEC_OMBRE) && !r.numero;
    verifier(aucune, "aucune quand « Ombres » est éteint");
    const auto c = image("pp", "01");
    verifier(!aSonOmbre(c[0]) && aSonOmbre(c[1]), "le réglage de l'une ne change pas l'autre");
    std::set<uint64_t> plein;
    size_t n = 0;
    for (const auto& r : image("nnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn", "1111111111111111111111111111111111111111111111111111111111111111")) plein.insert(r.numero), n++;
    verifier(n == 512 && plein.size() == n, "64 anneaux : 512 numéros différents");
    printf(rates ? "%d échec(s)\n" : "Tout est bon.\n", rates);
    return rates;
}
