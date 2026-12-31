// Essai de la tôle qu'une voiture perd juste avant d'être retirée (playback.h, toleVidee), sans le jeu.
#include <windows.h>
#include "../core/recorder.h"
#include "../core/playback.h"
#include <cstdio>
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
static bool essai(std::vector<std::pair<float, uint16_t>> toles, float fin, std::vector<std::pair<float, float>> carrosserie = {}, size_t* reste = nullptr) {
    lecture::Prise P;
    lecture::Piste p;
    P.o.assign(16, 0);
    for (const auto& [t, points] : toles) {
        const uint32_t ou = uint32_t(P.o.size());
        P.o.resize(ou + 16), memcpy(P.o.data() + ou + 4, &points, 2);
        p.toles.push_back({t, ou, true});
    }
    for (const auto& [t, c] : carrosserie) { prise::EtatVoiture e{1, 1, 1}; e.carrosserie = c; p.voitures.emplace_back(t, e); }
    p.fin = fin;
    const bool r = lecture::toleVidee(P, p);
    if (reste) *reste = p.toles.size();
    return r;
}
/// Combien d'états restent, l'état relu pendant le retrait étant le dernier.
static size_t etats(uint8_t vitres, uint8_t hautes, uint8_t avant, float quand, float fin, float caisse = 1) {
    lecture::Prise P;
    lecture::Piste p;
    prise::EtatVoiture a{0.15f, 0, 0}, b{caisse, 1, 1};
    a.vitres = avant, a.hautes = avant == 0xFF ? 0x0F : 0, b.vitres = vitres, b.hautes = hautes;
    p.voitures = {{100, a}, {quand, b}}, p.fin = fin;
    lecture::toleVidee(P, p);
    return p.voitures.size();
}
int main() {
    size_t n = 0;
    verifier(essai({{10, 900}, {134.15f, 900}, {134.22f, 0}}, 134.50f, {{10, 1}, {101, 0.15f}}, &n) && n == 2, "l'épave retirée 0,28 s plus tard garde sa tôle");
    verifier(essai({{10, 900}, {20, 0}}, 20.3f), "une voiture cabossée sans état noté aussi");
    verifier(!essai({{10, 900}, {20, 0}}, 1e9f), "réparée et toujours là : elle redevient neuve");
    verifier(!essai({{10, 900}, {20, 0}}, 21), "réparée une seconde avant de partir : neuve aussi");
    verifier(!essai({{10, 900}, {20, 0}}, 20.3f, {{10, 0.8f}, {20, 1}}), "réparée pour de bon au dernier moment : sa carrosserie remonte");
    verifier(essai({{10, 900}, {20, 0}}, 20.3f, {{5, 0.5f}, {8, 1}, {10, 0.8f}}), "une réparation d'avant ne compte pas");
    verifier(!essai({{20, 0}}, 20.3f), "jamais cabossée");
    verifier(!essai({{10, 0}, {20, 0}}, 20.3f), "déjà vide avant");
    verifier(!essai({{10, 900}, {20, 900}}, 20.3f, {}, &n) && n == 2, "une tôle pleine reste");
    verifier(!essai({}, 20.3f), "sans tôle");
    verifier(!essai({{10, 900}, {20, 900}, {20.03f, 0}}, 20.3f, {{10, 0.8f}, {20, 1}}), "réparée à l'image même de la dernière tôle pleine");
    verifier(etats(0xFF, 0x0F, 48, 226.78f, 226.88f) == 1, "l'état relu pendant le retrait est ôté : l'épave reste une épave");
    verifier(etats(0xFF, 0x0F, 48, 226.78f, 1e9f) == 2, "elle ne part pas : il reste");
    verifier(etats(0xFF, 0x0F, 48, 226, 226.88f) == 2, "trop tôt avant son départ : il reste");
    verifier(etats(48, 0, 48, 226.78f, 226.88f) == 2, "une vraie réparation garde les vitres du modèle");
    verifier(etats(0xFF, 0x0F, 0xFF, 226.78f, 226.88f) == 1, "l'épave avait déjà perdu toutes ses vitres : ôté aussi");
    verifier(etats(0xFF, 0x0F, 48, 226.78f, 226.88f, 0.31f) == 2, "une vraie explosion juste avant son départ : il reste");
    printf("%d faute(s)\n", fautes);
    return fautes != 0;
}
