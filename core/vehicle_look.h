// L'aspect d'un véhicule : ses pièces (la peinture en est) et le texte de sa plaque.
//
// Lu dès son arrivée, il est souvent incomplet : le jeu monte certaines pièces plus tard, et n'écrit la plaque que vue de près (vide pour trois
// véhicules sur quatre). Rejoué tel quel, chaque copie d'une même voiture tirait sa plaque au sort.
#pragma once
#include "transforms.h"
#include "vehicle_version.h"

#include <algorithm>
#include <bitset>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <unordered_map>
#include <vector>

namespace aspect {
using Pieces = std::vector<uint32_t>;
constexpr float DEBUT = 3;  // secondes : ce qui change si tôt, le jeu finissait de la monter

/// Un texte que le jeu a vraiment écrit : ni nul, ni huit espaces.
inline bool lisible(const char* plaque) {
    for (int i = 0; i < 8 && plaque[i]; i++) if (plaque[i] != ' ') return true;
    return false;
}
/// Une plaque pour qui n'en a pas de connue, la même à chaque lecture et pour toutes ses copies. De la forme la plus courante du jeu.
inline void inventer(char (&plaque)[16], uint64_t modele, uint32_t id) {
    uint64_t s = (modele ^ (uint64_t(id) + 1) * 0x9E3779B97F4A7C15ull) | 1;
    const auto n = [&](int m) { s ^= s >> 12, s ^= s << 25, s ^= s >> 27; return int((s * 0x2545F4914F6CDD1Dull >> 33) % uint64_t(m)); };
    memset(plaque, 0, sizeof plaque), memset(plaque, ' ', 8);
    for (const int i : {0, 1, 7}) plaque[i] = char('A' + n(26));
    for (const int i : {2, 5, 6}) plaque[i] = char('0' + n(10));
}
inline bool a(const Pieces& v, uint32_t x) { return std::find(v.begin(), v.end(), x) != v.end(); }
/// Ce que DE a et que MOINS n'a pas, dans l'ordre de DE.
inline Pieces difference(const Pieces& de, const Pieces& moins) {
    Pieces r;
    std::copy_if(de.begin(), de.end(), std::back_inserter(r), [&](uint32_t x) { return !a(moins, x); });
    return r;
}

/// L'emplacement de chaque pièce déjà vue montée : le jeu n'en garde qu'une par emplacement, et refuse la seconde.
inline std::unordered_map<uint32_t, uint16_t> g_places;
constexpr uint16_t PLACES = 0x420;
/// Dans le composant des pièces (vehicle_version.h) : combien sont montées, puis lesquelles. Dans une pièce : son empreinte, puis son emplacement.
inline int placesGarde(const Entite& e, uint32_t (&pieces)[256], uint16_t (&places)[256]) {
    __try {
        const auto o = static_cast<const uint8_t*>(static_cast<const void*>(place::g_resoudre(&e)));
        const uint8_t* c = o ? version::g_composant(*reinterpret_cast<const uint32_t*>(o + 0x9C)) : nullptr;
        if (!c) return 0;
        const uint32_t n = *reinterpret_cast<const uint32_t*>(c + 0x304);
        const auto l = *reinterpret_cast<const uint8_t* const* const*>(c + 0x308);
        if (n > 256 || !l) return 0;
        for (uint32_t i = 0; i < n; i++) pieces[i] = *reinterpret_cast<const uint32_t*>(l[i] + 0x20), places[i] = *reinterpret_cast<const uint16_t*>(l[i] + 0x6C);
        return int(n);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
inline void apprendre(const Entite& e) {
    if (!version::pret() || !place::g_resoudre) return;
    uint32_t p[256];
    uint16_t q[256];
    const int n = placesGarde(e, p, q);
    std::bitset<PLACES> vues;
    for (int i = 0; i < n; i++) {  // deux au même endroit : ce n'est pas ce que l'on croit lire
        if (q[i] >= PLACES || vues[q[i]]) return;
        vues[q[i]] = true;
    }
    for (int i = 0; i < n; i++) g_places[p[i]] = q[i];
}
/// Vrai, faux, ou -1 : pas encore vues montées toutes les deux.
inline int memePlace(uint32_t x, uint32_t y) {
    const auto a_ = g_places.find(x), b = g_places.find(y);
    return a_ == g_places.end() || b == g_places.end() ? -1 : a_->second == b->second;
}
/// La place de X est-elle libre parmi P ? -1 : on ne sait pas.
inline int libre(uint32_t x, const Pieces& p) {
    int r = 1;
    for (uint32_t y : p) if (const int m = memePlace(x, y); m > 0) return 0; else if (m < 0) r = -1;
    return r;
}

/// Ce que l'enregistrement sait d'un véhicule, relu de temps en temps.
struct Suivi {
    Pieces gardees, perdues, vues;  // telles qu'écrites en dernier ; parties depuis, sans rien à la place ; et la fois d'avant, si elle disait autre chose
    char plaque[16]{}, plaqueVue[16]{};
    double vuesDe = 0;
    bool ecrit = false;

    void noter(Pieces p, const char* texte) { gardees = std::move(p), perdues.clear(), vues.clear(), ecrit = true, memcpy(plaque, texte, 16); }
    /// Vrai s'il faut écrire GARDEES et PLAQUE, qui valent depuis VUESDE. Rien n'est cru avant d'être lu deux fois de suite pareil. Une pièce perdue dans un
    /// choc n'est pas un autre aspect : elle reste dans la liste, même quand la voiture est repeinte ensuite, tant qu'aucune autre n'a pris sa place.
    bool relire(const Pieces& p, const char* texte, double t) {
        if (!ecrit || p.empty()) return false;
        const bool autre = lisible(texte) && memcmp(texte, plaque, 8), neuves = !difference(p, gardees).empty();
        const Pieces parties = difference(gardees, p);
        if (!autre && !neuves && parties.empty()) return perdues.clear(), vues.clear(), false;
        if (p != vues || memcmp(texte, plaqueVue, 8)) return vues = p, memcpy(plaqueVue, texte, 16), vuesDe = t, false;
        if (!autre && !neuves) return perdues = parties, false;
        if (neuves) {
            Pieces tout = p;
            for (uint32_t x : parties) if (const int k = libre(x, p); k > 0 || (k < 0 && a(perdues, x))) tout.push_back(x);
            gardees = std::move(tout);
        } else perdues = parties;
        vues.clear();
        if (autre) memcpy(plaque, texte, 16);
        return true;
    }
};

/// Ce que la prise en dit, à partir de T.
struct Etape { float t; Pieces pieces; char plaque[16]{}; };
/// L'étape de l'instant T ; -1 : comme à son arrivée.
inline int etape(const std::vector<Etape>& v, float t) {
    return int(std::upper_bound(v.begin(), v.end(), t, [](float x, const Etape& e) { return x < e.t; }) - v.begin()) - 1;
}
/// Ce qui a été su trop tard vaut depuis l'arrivée du véhicule (VUE) : ses dernières pièces, et sa première plaque connue.
inline void ranger(Pieces& pieces, char (&plaque)[16], std::vector<Etape>& v, float vue) {
    size_t k = 0;
    for (; k < v.size() && (pieces.empty() || v[k].t - vue <= DEBUT); k++) {
        if (!v[k].pieces.empty()) pieces = v[k].pieces;
        if (lisible(v[k].plaque)) memcpy(plaque, v[k].plaque, 16);
    }
    v.erase(v.begin(), v.begin() + std::ptrdiff_t(k));
    for (size_t i = 0; i < v.size() && !lisible(plaque); i++) if (lisible(v[i].plaque)) memcpy(plaque, v[i].plaque, 16);
    const char* d = plaque;
    for (Etape& e : v) {
        if (!lisible(e.plaque)) memcpy(e.plaque, d, 16);
        d = e.plaque;
    }
    // Une plaque sue en retard, et rien d'autre : elle vaut déjà depuis le début.
    const Pieces* q = &pieces;
    d = plaque;
    for (auto e = v.begin(); e != v.end();) {
        if (!memcmp(e->plaque, d, 8) && difference(*q, e->pieces).empty() && difference(e->pieces, *q).empty()) e = v.erase(e);
        else q = &e->pieces, d = e->plaque, ++e;
    }
}
/// De AVANT à APRES, une pièce a-t-elle pris la place d'une autre ? Une perdue, ou une montée en retard, ne repeint rien. DOUTE : la réponse quand leurs places sont inconnues.
inline bool remplace(const Pieces& avant, const Pieces& apres, bool doute) {
    const Pieces parties = difference(avant, apres), venues = difference(apres, avant);
    return std::any_of(parties.begin(), parties.end(), [&](uint32_t x) { const int k = libre(x, venues); return k == 0 || (k < 0 && doute); });
}
}  // namespace aspect
