// Ce que le chargeur (vicecut.dll) et le coeur (coeur.dll) partagent.
// Le chargeur reste en mémoire toute la partie ; le coeur peut être remplacé pendant que le jeu tourne.
#pragma once
#include <windows.h>

struct Contexte {
    unsigned taille = sizeof(Contexte);
    HANDLE recharger = nullptr;   // le coeur le signale pour se faire remplacer
    wchar_t dossier[MAX_PATH]{};  // <mods>\vicecut
    wchar_t ouvre[16]{};          // ce qu'il faut rouvrir après un rechargement : "menu", "editeur" ou vide
    int tour = 0;                 // numéro de la copie en cours
    void (*journal)(const wchar_t* texte) = nullptr;
    wchar_t annonce[128]{};       // message à montrer au prochain affichage
    // Ajouter les nouveaux champs à la fin : un chargeur déjà en mémoire peut servir un coeur plus récent.
};
using Demarrer = bool (*)(Contexte*);
using Arreter = void (*)();
