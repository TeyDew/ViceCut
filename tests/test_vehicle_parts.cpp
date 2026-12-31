// Essai de la garde des pièces de véhicules (vehicle_parts.h), sans le jeu.
#include "../core/part_effects.h"
#include "../core/engine_sound.h"
#include <cstdio>
#include <vector>
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
template <class T> static void met(uint8_t* p, size_t d, T v) { memcpy(p + d, &v, sizeof v); }
int main() {
    const uintptr_t debut = 0x7FF900000000, fin = debut + 0xC000000, classe = debut + 0x65462D0;
    alignas(16) static uint8_t dessin[0xC00], groupe[2][0x100], piece[3][0x140], liste[3][0x80], matiere[4][0xA0];
    static uint8_t* groupes[2]{groupe[0], groupe[1]};
    auto remettre = [&] {
        met(dessin, 0x854, 2u), met(dessin, 0x858, groupes), met(dessin, 0xB14, uint16_t(0x10)), dessin[0xB16] = 8;
        met(groupe[0], 0x14, 2u), met(groupe[0], 0x18, piece[0]), met(groupe[0], 0x20, piece[1]);
        met(groupe[1], 0x14, 1u), met(groupe[1], 0x18, piece[2]);
        for (int k = 0; k < 3; k++) {
            met(piece[k], 0x18, uintptr_t(0x28d0e5c000)), piece[k][0x3C] = 1, met(piece[k], 0x70, liste[k] + 8);
            met(liste[k], 0, classe), met(liste[k], 8, 0x12u), met(liste[k], 12, 2u);
            met(liste[k], 16, matiere[k]), met(liste[k], 24, matiere[k + 1]);
        }
    };
    auto passe = [&] { return pieces::apres(dessin, 1, debut, fin); };
    auto etat = [&] { uint16_t e; memcpy(&e, dessin + 0xB14, 2); return e; };
    remettre();
    verifier(passe() == 1 && etat() == 0x10 && dessin[0xB16] == 8 && !pieces::g_total, "vehicule sain : rien ne change");
    met(liste[2], 0, uintptr_t(0x13aeb14f0)), met(liste[2], 16, uintptr_t(0x7800000077));  // un plantage déjà vu
    verifier(passe() == 0 && etat() == 0x14 && dessin[0xB16] == 0 && pieces::g_total == 1, "liste remplacee : pas dessine, a refaire");
    remettre(), met(liste[0], 16, uintptr_t(0xc6ff56ffc6ff56ff));  // des bytes d'image
    verifier(passe() == 0, "matiere illisible : pas dessine");
    remettre(), met(liste[1], 24, uintptr_t(0));
    verifier(passe() == 0, "matiere absente : pas dessine");
    remettre(), met(piece[0], 0x70, uintptr_t(0x10));
    verifier(passe() == 0, "liste illisible : pas dessine");
    remettre(), met(liste[0], 0, uintptr_t(0x300000003)), met(liste[0], 12, 1056964608u);
    verifier(passe() == 0, "nombre de matieres absurde : pas dessine");
    remettre(), met(liste[0], 0, uintptr_t(0)), piece[0][0x3C] = 2;
    verifier(passe() == 1, "piece que le jeu saute deja : ne compte pas");
    remettre(), met(piece[0], 0x18, uintptr_t(0)), met(liste[0], 0, uintptr_t(0));
    verifier(passe() == 1, "piece sans modele : ne compte pas");
    remettre(), met(dessin, 0x858, uintptr_t(0x20));
    verifier(passe() == 0, "groupes illisibles : pas dessine");
    remettre(), met(dessin, 0x854, 0u);
    verifier(passe() == 1, "vehicule sans piece : comme le jeu");
    remettre(), met(liste[0], 0, uintptr_t(0));
    verifier(pieces::apres(dessin, 0, debut, fin) == 0 && etat() == 0x10, "le jeu dit non : on n'y touche pas");
    remettre(), pieces::g_simuler = 1;
    verifier(passe() == 0 && etat() == 0x14, "essai : tenu pour perdu une fois");
    remettre();
    verifier(passe() == 1 && pieces::g_simuler == 0, "et une seule");
    uintptr_t a = 0, b = 0;
    verifier(pieces::programme(reinterpret_cast<const uint8_t*>(&main), a, b) && a == uintptr_t(GetModuleHandleW(nullptr)) && b > a, "le programme se retrouve depuis une fonction");
    verifier(!pieces::programme(new uint8_t[64]{}, a, b), "pas depuis ailleurs");
    // Ce qui est accroché à une pièce (part_effects.h).
    alignas(16) static uint8_t entite[0x80], place[0x40];
    static uint8_t rate;
    static int vues;
    remettre(), met(entite, 0x28, dessin), met(entite, 0x30, 3u), met(groupe[0], 0, 0xAAu), met(groupe[1], 0, 0xBBu);
    for (int k = 0; k < 3; k++) met(piece[k], 0x4C, 100u + k), met(piece[k], 0x54, 0u);
    greffe::g_vraie = [](uint8_t*, uint8_t* r, const uint8_t*, uint32_t, uint32_t) { vues++, *r = 7; };
    auto cherche = [&](uint32_t ou, uint32_t quoi) { vues = 0, rate = 0, memset(place, 9, sizeof place), greffe::chercher(place, &rate, entite, ou, quoi); };
    cherche(0xAA, 101);
    verifier(vues == 1 && rate == 7 && place[0] == 9, "piece la : le jeu cherche lui-meme");
    cherche(0xBB, 101);
    verifier(!vues && rate == 1 && !place[0] && !place[0x3F] && greffe::g_total == 1, "piece partie : plus de place, et le jeu ne cherche pas");
    met(piece[2], 0x54, -1), cherche(0xBB, 102);
    verifier(!vues && rate == 1, "piece en attente : comme partie, le jeu ne la voit pas non plus");
    cherche(0xCC, 101);
    verifier(vues == 1, "emplacement inconnu : le jeu le traite deja");
    met(dessin, 0xB14, uint16_t(0x14)), cherche(0xBB, 5);
    verifier(vues == 1, "vehicule en travaux : le jeu le traite deja");
    met(entite, 0x28, uintptr_t(0)), cherche(0xBB, 5);
    verifier(vues == 1, "sans dessin : le jeu le traite deja");
    met(entite, 0x28, uintptr_t(0x20)), cherche(0xBB, 5);
    verifier(vues == 1 && !greffe::g_dedans, "dessin illisible : on ne se prononce pas");
    // Le son du moteur changé plusieurs fois (engine_sound.h) : ici, le jeu ajoute une voix à chaque fois, comme le vrai.
    alignas(16) static uint8_t moteur[0x100];
    static int parties;
    using Partir = void(__fastcall*)(void*, int);
    static Partir table[1]{[](void*, int libre) { parties += libre; }};
    static Partir* voixs[8];
    static int nees;
    met(moteur, 0x80, 0x12345678u);
    voixmoteur::g_vraie = [](uint8_t* m) {
        auto& n = *reinterpret_cast<int32_t*>(m + 0x78);
        const int ou = n++;
        voixs[nees] = table, reinterpret_cast<void**>(m + 0x68)[ou] = &voixs[nees], nees++;
    };
    for (int k = 0; k < 6; k++) voixmoteur::preparer(moteur);
    verifier(nees == 6 && parties == 5 && moteur[0x78] == 1 && !moteur[0x79], "six sons de moteur de suite : une seule voix gardee, les cinq autres rendues");
    verifier(*reinterpret_cast<void**>(moteur + 0x68) == &voixs[5] && *reinterpret_cast<uint32_t*>(moteur + 0x80) == 0x12345678u && !voixmoteur::g_dedans, "la derniere est a sa place, rien n'est ecrase derriere");
    met(moteur, 0x70, &voixs[4]), met(moteur, 0x78, 2), parties = 0, voixmoteur::preparer(moteur);
    verifier(parties == 2 && moteur[0x78] == 1, "un moteur deja plein se vide avant");
    printf(fautes ? "ECHEC\n" : "BON\n");
    return fautes;
}
