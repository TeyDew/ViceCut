// Essai des panneaux qui défilent (billboards.h), sans le jeu.
#include "../core/billboards.h"
#include <cstdio>
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
int main() {
    const uintptr_t table = 0x100000000;
    struct Vue { uint8_t a[0x18]; uintptr_t x; } v[4]{};
    struct Image { uint8_t a[0x28]; const void* vue; } im[4]{};
    const uint8_t* l[4];
    for (int k = 0; k < 4; k++) v[k].x = table + 32 * uintptr_t(100 + k), im[k].vue = &v[k], l[k] = reinterpret_cast<uint8_t*>(&im[k]);
    panneaux::Panneau p{};
    p.n = p.place = 4, p.images = l;
    uint32_t r = 7;
    bool ordre = true;
    for (uint32_t k = 1; k < 9; k++) panneaux::suivante(&p, &r, table), ordre &= r == 100 + k % 4 && p.i == k % 4;
    verifier(ordre && !panneaux::g_mortes, "les images defilent dans l'ordre du jeu");
    p.i = 0, im[1].vue = nullptr;  // un plantage déjà vu : lecture en 0x18
    panneaux::suivante(&p, &r, table);
    verifier(r == 102 && p.i == 2 && panneaux::g_mortes == 1, "image pas chargee : la suivante");
    p.i = 0, im[1].vue = reinterpret_cast<void*>(0xbf80000037360001), im[2].vue = reinterpret_cast<void*>(0x3feccccd);  // deux autres
    panneaux::suivante(&p, &r, table);
    verifier(r == 103 && p.i == 3, "memoire deja reprise : sautee");
    l[3] = reinterpret_cast<const uint8_t*>(0x10), v[0].x = 0, p.i = 3;
    panneaux::suivante(&p, &r, table);
    verifier(r == 103 && p.i == 3 && panneaux::g_vides == 1, "aucune image prete : celle d'avant reste");
    p.images = reinterpret_cast<const uint8_t* const*>(0x20);
    panneaux::suivante(&p, &r, table);
    verifier(r == 103, "liste perdue : rien ne change");
    p.n = 0;
    panneaux::suivante(&p, &r, table);
    verifier(r == 0, "aucune image : zero, comme le jeu");
    im[1].vue = &v[1], im[2].vue = &v[2], l[3] = reinterpret_cast<uint8_t*>(&im[3]), v[0].x = table + 3200, p.images = l, p.n = 4, p.hasard = 1;
    int vues[4]{};
    for (int k = 0; k < 4000; k++) panneaux::suivante(&p, &r, table), vues[r - 100]++;
    verifier(vues[0] > 700 && vues[1] > 700 && vues[2] > 700 && vues[3] > 700, "au hasard : toutes passent");
    printf(fautes ? "ECHEC\n" : "BON\n");
    return fautes;
}
