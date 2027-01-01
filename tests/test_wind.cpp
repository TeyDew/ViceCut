// Vérifie wind.h : entre deux états notés, tout glisse d'un seul tenant, la distance des nappes comprise.
#include <windows.h>

#include <algorithm>
#include <cstdio>

#include "../core/wind.h"

int main() {
    vent::Etat x{{1, 0, 0}, 1, {1990, 0, 0, 150920}, {-10, 5, 0, 3018458}}, y{{0, 1, 0}, 2, {-1990, 0, 0, 150921}, {10, 5, 0, 3018482}}, z = y;
    z.large[3] = 0, z.fine[3] = 5;
    const std::vector<vent::Cle> l{{0, x}, {1, y}, {2, z}};
    const vent::Etat q = vent::a(l, 0.25f), m = vent::a(l, 0.5f), r = vent::a(l, 1.5f), f = vent::a(l, 9);
    const bool distance = q.large[3] == 150920.25f && q.fine[3] == 3018464 && m.fine[3] == 3018470;
    const bool remise = r.large[3] == 150921 && r.fine[3] == 3018482 && f.fine[3] == 5;
    const bool reste = m.force == 1.5f && m.large[0] == 2000 && m.fine[0] == 0 && q.fine[0] == -5;
    const bool ok = distance && remise && reste;
    printf("vent entre deux images : %s (%d%d%d)\n", ok ? "BON" : "RATÉ", distance, remise, reste);
    return !ok;
}
