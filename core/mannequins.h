// Les mannequins des vitrines (ui/models.txt, « Peds/Mannequins »). Ils ne bougent jamais, et c'est le jeu qui les habille. Recréés par ViceCut, ils
// n'avaient pas leur vêtement : son tissu, que rien ne tenait, s'étalait en une nappe crème de 40 m sur la rue.
#pragma once
#include <algorithm>
#include <cstdint>
#include <iterator>

namespace mannequins {
constexpr uint64_t G_TOUS[] = {
    0x04fc02dbeb6609f9, 0x10b7a9c30ad012b5, 0x3b25fac19c2803ae, 0x3daaf0b2c6aedd4e, 0x3df1454645e078a6,
    0x5846e28d5235e2f1, 0x64634af5143f2b02, 0x6f81efa6509fe0e4, 0xa0e5e0badae1f8d1, 0xa6f2dc6cfa29c915,
    0xaf42f835b1358e45, 0xaf5ac7ecb5b222ae, 0xc95bb813d5a517d7, 0xdd012af692224e08, 0xe00ab09b542cd384,
};
inline bool en(uint64_t modele) { return std::binary_search(std::begin(G_TOUS), std::end(G_TOUS), modele); }
}  // namespace mannequins
