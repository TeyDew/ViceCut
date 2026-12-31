// fixed_props.h : les objets fixes de la carte qu'un choc emporte quand même (un rocher sous une voiture).
//
// Le jeu les dessine par paquets, sans entité à cacher : SET_ENTITY_VISIBLE ne leur fait rien, et le rocher de la prise apparaissait à côté de celui de la carte.
// Il a une fonction pour cela, qui cache un modèle à un endroit précis et laisse les copies créées par un script. L'objet revient intact quand on le rend.
#pragma once
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace fixes {
constexpr float PRES = 0.3f, LOIN = 150;
constexpr int AU_PLUS = 32;  // cachés en même temps
/// Un objet de la prise, et l'endroit de la carte d'où le choc l'a sorti.
struct Fixe {
    int piste;
    uint64_t modele;
    float p[3];
    bool vu = false, cache = false;  // la carte en a bien un là ; on le cache en ce moment
    bool voulu = false, relais = false;  // il doit l'être ; des copies le remplacent déjà, ou encore
    long depuis = -1000;                 // le passage où cela a changé
};
/// Retrouve vite, parmi des milliers d'objets de la carte, ceux qui sont à la place de l'un des nôtres.
struct Grille {
    std::unordered_map<int64_t, std::vector<int>> cases;
    static int64_t cle(float x, float y) { return int64_t(std::floor(x)) << 32 ^ (int64_t(std::floor(y)) & 0xFFFFFFFF); }
    void mettre(const float* p, int i) {
        int64_t faites[4];
        int n = 0;
        for (const float dx : {-PRES, PRES})
            for (const float dy : {-PRES, PRES}) {
                const int64_t k = cle(p[0] + dx, p[1] + dy);
                bool deja = false;
                for (int j = 0; j < n; j++) deja |= faites[j] == k;
                if (!deja) faites[n++] = k, cases[k].push_back(i);
            }
    }
    const std::vector<int>* la(const float* p) const {
        const auto it = cases.find(cle(p[0], p[1]));
        return it == cases.end() ? nullptr : &it->second;
    }
};
}  // namespace fixes
