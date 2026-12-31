// « Garder neuve » : un véhicule que ses dégâts ne marquent pas, du début à la fin du clip (Lecteur::garderNeuves).
#pragma once
#include <algorithm>
#include <atomic>
#include <mutex>
#include <unordered_set>
#include <vector>
#include "vfx.h"

namespace neuve {
/// Les effets que le jeu ne fait qu'à un véhicule abîmé : moteur qui fume ou qui brûle, fuites, verres brisés, épave (lus dans ses fichiers).
inline constexpr const char* EFFETS[]{
    "fire_spread_veh", "fire_spread_veh_int", "glass_breakable_tempered", "glass_breakable_tempered_veh", "glass_breakable_veh",
    "sp_veh_damage_boat_console_exp", "sp_veh_damage_console_electric_spark", "sp_veh_engine_fire_grd", "sp_veh_light_smash_spark", "sp_veh_plane_prop_exp",
    "sp_veh_rotor_break_sparks", "sp_veh_sub_leak", "sp_veh_wreck_fire_grd", "veh_damage_boat_bow_fire", "veh_damage_boat_console_exp",
    "veh_damage_boat_console_fire", "veh_damage_boat_console_smoke", "veh_damage_boat_fueltank_exp", "veh_damage_boat_fueltank_fire",
    "veh_damage_boat_fueltank_smoke", "veh_damage_boat_hull", "veh_damage_boat_hull_fire", "veh_damage_boat_hull_smoke", "veh_damage_console_electric_sparks",
    "veh_damage_heli_console", "veh_damage_heli_console_exp", "veh_damage_heli_fueltank", "veh_damage_heli_fueltank_exp", "veh_damage_yacht_fueltank_fire",
    "veh_engine_damage_exp", "veh_engine_damage_exp_bottom", "veh_engine_damage_plane_exp", "veh_engine_fire_bonnet", "veh_engine_fire_bonnet_truck",
    "veh_engine_fire_falling_embers", "veh_engine_fire_jetski", "veh_engine_fire_jetski_plume", "veh_engine_fire_plane", "veh_engine_fire_plane_prop",
    "veh_engine_fire_wrecked", "veh_engine_fire_wrecked_int", "veh_engine_fire_wrecked_plume", "veh_engine_fire_wrecked_plume_truck",
    "veh_engine_fire_wrecked_truck", "veh_engine_fire_wrecked_window", "veh_engine_leak_fluid_brake", "veh_engine_leak_fluid_steering",
    "veh_engine_leak_fluid_transmission", "veh_engine_leak_oil", "veh_engine_leak_oil_water", "veh_engine_leak_rad", "veh_engine_overturned",
    "veh_engine_smoke_ev", "veh_engine_smoke_grille", "veh_engine_smoke_heli", "veh_engine_smoke_heli_grille", "veh_engine_smoke_jetski",
    "veh_engine_smoke_motorbike", "veh_engine_smoke_motorboat", "veh_engine_smoke_nopanel", "veh_engine_smoke_open_to_shut", "veh_engine_smoke_panelopen",
    "veh_engine_smoke_panelshut", "veh_engine_smoke_panelshut_front", "veh_engine_smoke_panelshut_van", "veh_engine_smoke_plane",
    "veh_engine_smoke_plane_jet", "veh_engine_smoke_plane_jet_fighter", "veh_engine_smoke_plane_prop", "veh_engine_smoke_rad_dir", "veh_engine_smoke_rad_pop",
    "veh_engine_smoke_rear", "veh_engine_smoke_shut_to_open", "veh_engine_smoke_speedboat", "veh_engine_smoke_tracked_grille",
    "veh_engine_smoke_truck_grille", "veh_engine_smoke_under_arch", "veh_engine_smoke_under_platform", "veh_engine_sparks_battery",
    "veh_engine_sparks_battery_ev", "veh_engine_sparks_battery_ev_var", "veh_engine_sparks_battery_scooter", "veh_exhaust_misfire", "veh_fire_petrol",
    "veh_fire_petrol_motorbike", "veh_fire_wheel", "veh_fire_wheel_motorbike", "veh_leak_petrol", "veh_light_smash_amber", "veh_light_smash_clear",
    "veh_light_smash_red", "veh_plane_prop_exp", "veh_rotor_break", "veh_rotor_break_tail", "veh_rotor_exp", "veh_rotor_main_smoke", "veh_rotor_rear_smoke",
    "veh_sub_leak", "veh_wreck_fire", "veh_wreck_fire_ev", "veh_wreck_fire_heli", "veh_wreck_fire_heli_plume", "veh_wreck_fire_heli_tail",
    "veh_wreck_fire_heli_var", "veh_wreck_fire_int", "veh_wreck_fire_jetski", "veh_wreck_fire_motorbike", "veh_wreck_fire_motorboat",
    "veh_wreck_fire_motorboat_deck", "veh_wreck_fire_motorboat_var", "veh_wreck_fire_plane", "veh_wreck_fire_plane_lrg_plume",
    "veh_wreck_fire_plane_med_plume", "veh_wreck_fire_plane_plume", "veh_wreck_fire_plane_var", "veh_wreck_fire_plume", "veh_wreck_fire_speedboat",
    "veh_wreck_fire_speedboat_deck", "veh_wreck_fire_speedboat_var", "veh_wreck_fire_tanker", "veh_wreck_fire_tanker_var", "veh_wreck_fire_truck",
    "veh_wreck_fire_truck_plume", "veh_wreck_fire_var", "veh_wreck_fire_yacht", "veh_wreck_fire_yacht_deck", "veh_wreck_fire_yacht_var",
    "veh_wrecked_fire_smoulder", "veh_wrecked_fire_smoulder_plane", "veh_wrecked_fire_smoulder_truck", "wheel_susp_damage",
};
inline bool casse(uint32_t effet) {
    static const std::vector<uint32_t> l = [] {
        std::vector<uint32_t> v;
        for (const char* s : EFFETS) v.push_back(vfx::joaat(s));
        std::sort(v.begin(), v.end());
        return v;
    }();
    return std::binary_search(l.begin(), l.end(), effet);
}

/// Ceux que la page a choisis, par leur numéro dans « Dans le film ».
inline std::mutex g_verrou;
inline std::unordered_set<int> g_voulus;
inline std::atomic<int> g_version{0};
inline void vouloir(std::unordered_set<int>&& l) {
    std::lock_guard<std::mutex> g(g_verrou);
    if (l != g_voulus) g_voulus.swap(l), g_version++;
}
inline std::unordered_set<int> voulus() {
    std::lock_guard<std::mutex> g(g_verrou);
    return g_voulus;
}
}  // namespace neuve
