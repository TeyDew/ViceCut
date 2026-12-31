// Lire les pièces d'une arme dans un faux inventaire : un pistolet et une M4, l'une au dos, l'autre en main, avec un canon décroché resté dans la liste.
#include "../core/weapon_parts.h"

#include <cstdio>
#include <map>

struct Chose { uint64_t dans; uint32_t quoi, ou; bool enPlace; };
static std::map<uint64_t, Chose> sac;
static uint64_t id, args[16], r[2];
static int nArgs, appels, echecs;
static uint64_t meilleure;
static void verifier(bool bon, const char* quoi) { printf("%s %s\n", bon ? "bien " : "ECHEC", quoi), echecs += !bon; }
static uint64_t cleEn(int k) { return *reinterpret_cast<const uint64_t*>(args[k]); }
static void rendre(int k, uint64_t c) {
    monture::Objet o;
    const Chose& x = sac[c];
    o.cle[0] = uint32_t(c), o.cle[2] = 7, o.quoi = x.quoi, o.dans[0] = uint32_t(x.dans), o.dans[2] = 7, o.ou = x.ou;
    memcpy(reinterpret_cast<void*>(args[k]), &o, sizeof o), r[0] = 1;
}
static uint64_t* appeler() {
    r[0] = r[1] = 0, appels++;
    if (id == jeu::INVENTORY_GET_INVENTORY_ID_FROM_PED) r[0] = args[0] == 1 ? 0xffffffffa10001d5 : 0;
    if (id == jeu::GET_BEST_PED_WEAPON_IN_INVENTORY && meilleure) reinterpret_cast<uint64_t*>(args[3])[0] = meilleure, reinterpret_cast<uint64_t*>(args[3])[1] = 7, r[0] = 1;
    if (id == jeu::INVENTORY_GET_INVENTORY_ITEM && sac.count(cleEn(1))) rendre(2, cleEn(1));
    if (id == jeu::INVENTORY_GET_INVENTORY_ITEM_CHILD || id == jeu::INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT) {
        const bool place = id == jeu::INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT;
        uint64_t n = args[place ? 3 : 2];
        for (const auto& [c, x] : std::map(sac))
            if (x.dans == cleEn(1) && (!place || (x.enPlace && x.ou == args[2])) && !n--) return rendre(place ? 4 : 3, c), r;
    }
    return r;
}
int main() {
    vh::nativeInit = [](uint64_t x) { id = x, nArgs = 0; };
    vh::nativePush64 = [](uint64_t x) { args[nArgs++] = x; };
    vh::nativeCall = appeler;
    const uint32_t M4 = 0x298D4E30, K17 = 0x5875B5DC;
    sac = {{1, {0, 9, 0, true}}, {2, {1, K17, 5, true}}, {3, {1, M4, 5, true}}, {10, {3, 0xCA5732BE, 0x57D30765, true}}, {11, {10, 0x2B2BF784, 0xDFC84584, false}},
           {12, {10, 0x4FE8C0F5, 0xDFC84584, true}}, {13, {10, 0x456F700D, 0xA6768E58, true}}, {20, {2, 0x8926A49B, 0xBE0CA251, true}}, {21, {20, 0x5FF0D82F, 0x0A8F7D14, true}}};
    meilleure = 3;
    const Entite lui{1, 2};
    using L = std::vector<monture::Piece>;
    const L m4{{0x57D30765, 0xCA5732BE}, {0xA6768E58, 0x456F700D}, {0xDFC84584, 0x4FE8C0F5}}, k17{{0x0A8F7D14, 0x5FF0D82F}, {0xBE0CA251, 0x8926A49B}};
    verifier(monture::lire(lui, M4) == m4, "la M4 : ses pieces, sans le canon decroche");
    verifier(monture::lire(lui, K17) == k17, "le pistolet, qui n'est pas sa meilleure arme");
    verifier(monture::lire(lui, 0x5DD5E66D).empty(), "une arme qu'il n'a pas : rien");
    verifier(monture::lire(Entite{5, 0}, M4).empty() && monture::lire(lui, 0).empty(), "sans inventaire, ou sans arme : rien");
    sac[4] = {1, K17, 6, true}, sac[40] = {4, 0x8926A49B, 0xBE0CA251, true}, sac[41] = {40, 0x5FF0D82F, 0x0A8F7D14, true};
    verifier(monture::lire(lui, K17) == k17 && monture::lire(lui, M4) == m4, "deux pistolets pareils : les memes pieces");
    sac[41].quoi = 1;
    verifier(monture::lire(lui, K17).empty() && monture::lire(lui, M4) == m4, "deux pistolets differents : on ne sait pas lequel il tient");
    appels = 0, meilleure = 0;
    verifier(monture::lire(lui, M4).empty() && appels == 2, "le jeu n'en dit aucune : rien");
    sac[30] = {10, 1, 1, true}, sac[1].dans = 30, meilleure = 3;
    for (uint64_t k = 100; k < 200; k++) sac[k] = {10, uint32_t(k), 0x1000, true};
    verifier(monture::lire(lui, M4).size() <= size_t(monture::AU_PLUS), "une liste sans fin s'arrete");
    printf("%d ECHEC\n", echecs);
    return echecs != 0;
}
