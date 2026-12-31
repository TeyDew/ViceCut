// L'aspect d'un véhicule : ses pièces (la peinture en est) et le texte de sa plaque.
//
// Lu dès son arrivée, il est souvent incomplet : le jeu monte certaines pièces plus tard, et n'écrit la plaque que vue de près (vide pour trois
// véhicules sur quatre). Rejoué tel quel, chaque copie d'une même voiture tirait sa plaque au sort.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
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

/// Ce que l'enregistrement sait d'un véhicule, relu de temps en temps.
struct Suivi {
    Pieces gardees, perdues, vues;  // telles qu'écrites en dernier ; parties depuis, sans rien à la place ; et la fois d'avant, si elle disait autre chose
    char plaque[16]{}, plaqueVue[16]{};
    double vuesDe = 0;
    bool ecrit = false;

    void noter(Pieces p, const char* texte) { gardees = std::move(p), perdues.clear(), vues.clear(), ecrit = true, memcpy(plaque, texte, 16); }
    /// Vrai s'il faut écrire GARDEES et PLAQUE, qui valent depuis VUESDE. Rien n'est cru avant d'être lu deux fois de suite pareil. Une pièce perdue dans un
    /// choc n'est pas un autre aspect : elle reste dans la liste, même quand la voiture est repeinte ensuite.
    bool relire(const Pieces& p, const char* texte, double t) {
        if (!ecrit || p.empty()) return false;
        const bool autre = lisible(texte) && memcmp(texte, plaque, 8);
        if (!autre && difference(p, gardees).empty()) return perdues = difference(gardees, p), vues.clear(), false;
        if (p != vues || memcmp(texte, plaqueVue, 8)) return vues = p, memcpy(plaqueVue, texte, 16), vuesDe = t, false;
        Pieces tout = p;
        for (uint32_t x : perdues) if (!a(p, x)) tout.push_back(x);
        gardees = std::move(tout), vues.clear();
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
}
}  // namespace aspect
