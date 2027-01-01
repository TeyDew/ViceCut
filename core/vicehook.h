// Le lien avec ViceHook : ses fonctions sont cherchées dans ViceHook.dll une fois qu'il est chargé (tequila charge les
// mods dans l'ordre alphabétique, vicecut.dll avant ViceHook.dll). Sans ViceHook, le menu et l'éditeur marchent quand même.
#pragma once
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <type_traits>

/// La version de ViceCut. Chaque prise garde celle qui l'a faite (bloc Auteur), pour qu'une correction sache à quelles prises elle s'adresse.
constexpr int versionDe(int a, int b, int c) { return a * 1000000 + b * 1000 + c; }
constexpr int VERSION_VICECUT = versionDe(0, 5, 4);
constexpr char VERSION_TEXTE[] = "0.6.2";

/// Une entité du jeu : deux cellules, comme les fonctions du jeu les prennent.
struct Entite {
    uint64_t a = 0, b = 0;
    bool operator==(const Entite& o) const { return a == o.a && b == o.b; }
    explicit operator bool() const { return a || b; }
};
/// Un vecteur : trois flottants et un quatrième ignoré (deux cellules).
struct Vec {
    float x = 0, y = 0, z = 0, w = 0;
};
struct VhPiece { uint32_t objet, categorie; };
struct VhCorps { uint32_t numero; float valeur; };

namespace vh {
inline HMODULE g_dll;
inline void (*scriptRegister)(HMODULE, void (*)());
inline void (*scriptUnregister)(HMODULE);
inline void (*scriptWait)(DWORD);
inline void (*nativeInit)(uint64_t);
inline void (*nativePush64)(uint64_t);
inline uint64_t* (*nativeCall)();
inline BOOL (*nativeExists)(uint64_t);
inline int (*worldGetAll)(int, Entite*, int);
inline void (*drawRect)(float, float, float, float, uint32_t);
inline void (*drawTextFont)(const char*, float, float, float, uint32_t, int, int);
inline float (*getTextWidthFont)(const char*, float, int);
inline uint32_t (*outfitSave)(Entite);
inline BOOL (*outfitApply)(Entite, uint32_t);
inline void (*outfitRelease)(uint32_t);
inline int (*pedWorn)(Entite, VhPiece*, int);
inline int (*pedsDressed)(Entite*, int);
inline int (*pedBody)(Entite, VhCorps*, int);          // sa silhouette : maigre, gros, musclé, partie par partie
inline BOOL (*pedBodySet)(Entite, uint32_t, float);
inline void* (*gameFn)(const char*);
inline BOOL (*memRead)(const void*, void*, size_t);
inline BOOL (*memWrite)(void*, const void*, size_t);
inline void* (*getGameImage)(size_t*);
inline int (*scriptList)(uint32_t*, uint32_t*, int);
inline BOOL (*scriptNativeAs)(uint32_t, uint64_t, const uint64_t*, int, uint64_t*, int);
inline int (*getVehicleParts)(Entite, uint32_t*, int);
inline BOOL (*addVehiclePart)(Entite, uint32_t);
inline BOOL (*removeVehiclePart)(Entite, uint32_t);
inline BOOL (*vehiclePlateGet)(Entite, char*, int);
inline BOOL (*vehiclePlateSet)(Entite, const char*);
inline void (*logLine)(const char*);
inline int (*hookInstall)(HMODULE, void*, void*, void**, const void*, int);
inline BOOL (*hookRemove)(int);
inline void* (*patternFind)(const char*, int*);
inline BOOL (*spawnObject)(uint64_t, Vec, Entite*);
inline BOOL (*spawnVehicle)(uint64_t, Vec, float, Entite*);
inline BOOL (*spawnPed)(uint64_t, Vec, float, Entite*);
inline BOOL (*giveWeapon)(Entite, uint32_t);  // attend le jeu
inline BOOL (*timecycleVarSet)(uint32_t, float);
inline BOOL (*timecycleVarGet)(uint32_t, float*);
inline void (*timecycleVarClear)(uint32_t);
inline BOOL (*poolCapacity)(int, int*, int*);  // la réserve du jeu : combien de prises, combien en tout
inline BOOL (*pedEntier)(const uint64_t*);  // le faux jeu seulement (tests/fake_vicehook.cpp)
inline BOOL (*scriptSpawnCount)(int, int*, int*);  // combien le script en tient, et combien le jeu lui en permet

template <class F>
bool prendre(F*& f, const char* nom) {
    f = reinterpret_cast<F*>(GetProcAddress(g_dll, nom));
    return f != nullptr;
}
/// Vrai quand ViceHook est là et donne au moins ce qui sert à faire tourner un script.
inline bool lier() {
    if (g_dll) return true;
    HMODULE m = GetModuleHandleW(L"ViceHook.dll");
    if (!m) return false;
    g_dll = m;
    bool ok = prendre(scriptRegister, "scriptRegister") & prendre(scriptUnregister, "scriptUnregister") &
              prendre(scriptWait, "scriptWait") & prendre(nativeInit, "nativeInit") & prendre(nativePush64, "nativePush64") &
              prendre(nativeCall, "nativeCall");
    prendre(nativeExists, "nativeExists"), prendre(worldGetAll, "worldGetAll"), prendre(drawRect, "drawRect");
    prendre(drawTextFont, "drawTextFont"), prendre(getTextWidthFont, "getTextWidthFont");
    prendre(outfitSave, "outfitSave"), prendre(outfitApply, "outfitApply"), prendre(outfitRelease, "outfitRelease");
    prendre(pedWorn, "pedWorn"), prendre(pedsDressed, "pedsDressed"), prendre(pedBody, "pedBody"), prendre(pedBodySet, "pedBodySet"), prendre(gameFn, "gameFn"), prendre(memRead, "memRead");
    prendre(memWrite, "memWrite"), prendre(getGameImage, "getGameImage"), prendre(scriptList, "scriptList");
    prendre(scriptNativeAs, "scriptNativeAs"), prendre(giveWeapon, "giveWeapon");
    prendre(getVehicleParts, "getVehicleParts"), prendre(vehiclePlateGet, "vehiclePlateGet"), prendre(vehiclePlateSet, "vehiclePlateSet");
    prendre(addVehiclePart, "addVehiclePart"), prendre(removeVehiclePart, "removeVehiclePart"), prendre(logLine, "logLine");
    prendre(hookInstall, "hookInstall"), prendre(hookRemove, "hookRemove"), prendre(patternFind, "patternFind");
    prendre(spawnObject, "spawnObject"), prendre(spawnVehicle, "spawnVehicle"), prendre(spawnPed, "spawnPed");
    prendre(scriptSpawnCount, "scriptSpawnCount"), prendre(pedEntier, "pedEntier"), prendre(poolCapacity, "poolCapacity"), prendre(timecycleVarSet, "timecycleVarSet"), prendre(timecycleVarGet, "timecycleVarGet"), prendre(timecycleVarClear, "timecycleVarClear");
    if (!ok) g_dll = nullptr;
    return ok;
}

template <class T>
void pousser(const T& v) {
    if constexpr (std::is_same_v<T, bool>) {
        nativePush64(v ? 1 : 0);
    } else if constexpr (sizeof(T) <= 8) {
        uint64_t c = 0;
        std::memcpy(&c, &v, sizeof(T));
        nativePush64(c);
    } else {
        static_assert(sizeof(T) == 16, "une ou deux cellules");
        uint64_t c[2];
        std::memcpy(c, &v, 16);
        nativePush64(c[0]), nativePush64(c[1]);
    }
}
/// Appelle une fonction du jeu par son numéro. Seulement depuis le script (la fibre que ViceHook fait tourner).
template <class R = void, class... A>
R appel(uint64_t id, A... a) {
    nativeInit(id);
    (pousser(a), ...);
    uint64_t* r = nativeCall();
    if constexpr (!std::is_void_v<R>) {
        R out{};
        if constexpr (std::is_same_v<R, bool>) out = (r[0] & 0xFF) != 0;
        else std::memcpy(&out, r, sizeof(R));
        return out;
    }
}
}  // namespace vh

// Les fonctions du jeu dont ViceCut se sert (numéros de natives.h, ViceHook 0.28.1).
namespace jeu {
constexpr uint64_t SET_TIME_SCALE = 0xAF7AB7A9697D509F, SET_GAME_PAUSED = 0xD74E21B50513F772,
                   SET_THIS_SCRIPT_CAN_BE_PAUSED = 0x860915E7CDEAC891, GET_GAME_TIMER = 0x582C0998B0981713,
                   GET_CLOCK_HOURS = 0x3D4E6E6637D30DF7, GET_CLOCK_MINUTES = 0x47DC2440B1E9DDCE,
                   GET_CLOCK_SECONDS = 0x9D4A0F7F49EFE541, GET_PED_BONE_INDEX = 0x41A551CEC0BD72F7, GET_PED_BONE_COORDS = 0xBF1794B1E83F8039, SET_CLOCK_TIME = 0x04D21127C5AD3A60, PAUSE_CLOCK = 0x6D40C881B2E5A6F3,
                   GET_PREV_WEATHER = 0x4358CD16B414BD51, GET_NEXT_WEATHER = 0x09D5557CAEFDE2C9,
                   GET_CURR_WEATHER_STATE = 0xCBD0EB0DF539864D, SET_CURR_WEATHER_STATE = 0x5E2192A205C1C357,
                   PLAYER_PED_ID = 0x6471F11FF69D8A77, GET_ENTITY_COORDS = 0x6C660BB25792A0F9,
                   GET_ENTITY_ROTATION = 0x3CD34B701F635079, GET_ENTITY_MODEL = 0x6DEF2C9A2589560C, GET_MODEL_DIMENSIONS = 0x2FAB58182347222A,
                   SET_ENTITY_COORDS_NO_OFFSET = 0x53E25C7ADC65CCAE, SET_ENTITY_ROTATION = 0x0121BBE16337CEB2, SET_PED_DESIRED_HEADING = 0xD557018F55A58131,
                   SET_ENTITY_VISIBLE = 0x37B27ED0E86B4B03, HEROS_AJOUTER = 0xD9EE36D7A7D55161, HEROS_RETIRER = 0xCCFB5B184D9361EA, IS_ENTITY_VISIBLE = 0x805BFB3500369134, IS_ENTITY_ATTACHED = 0x40A63F48119529C5, IS_ENTITY_IN_WATER = 0x53BB98DC221A3EDA, GET_ENTITY_ATTACHED_TO = 0x75A99B7EA928EC77, IS_ENTITY_VISIBLE_TO_SCRIPT = 0x1880CDE50DEC38DB,
                   GET_PED_CURRENT_HELD_WEAPON = 0xA8FED2547BDA3A0F, GET_CURRENT_PED_WEAPON_ENTITY_INDEX = 0x650F4A03C4C6F56C,
                   SET_CURRENT_PED_WEAPON = 0xAB6883F352096D4D, HAS_PED_GOT_WEAPON = 0x770BD74372134FD0,
                   GET_PED_WEAPON_GUID_AT_ATTACH_POINT = 0xA71ADD9A96D61DDE, INVENTORY_EQUIP_ITEM_WITH_GUID = 0x7AD89F2F8CBCEE1D,
                   INVENTORY_TRANSACTION_BEGIN = 0x63DA4F4BDF9233AA, INVENTORY_TRANSACTION_ADD = 0x3478D513180FEE2F, INVENTORY_TRANSACTION_COMMIT = 0x0F6ED769F4BE5742, INVENTORY_GET_INVENTORY_ID_FROM_PED = 0x5C09919CEC2DCB5D, INVENTORY_GET_INVENTORY_ITEM = 0x3B546F7668FF1710,
                   INVENTORY_GET_INVENTORY_ITEM_CHILD = 0xD4C7C4BB3265B7A0,
                   IS_PED_SHOOTING = 0x32F80E5ECB9E97D7, SHOOT_TRIGGER_AT_COORDS = 0xEAAB194FB3A80D82, SHOOT_SINGLE_BULLET_BETWEEN_COORDS = 0x389F90D37989AB34, REFILL_AMMO_IN_CURRENT_PED_WEAPON = 0x543FAA0BF5D54848,
                   GET_PED_AMMO_BY_TYPE = 0xAA86B93EC62DDFCE, SET_PED_AMMO_BY_TYPE = 0xEE189281A02E1E0F,
                   GET_CURRENT_PED_WEAPON_AMMO_TYPE = 0xCAA011EC8184E65B, CLEAR_PED_BLOOD_DAMAGE = 0x5A5BA7E8701DD98A,
                   GET_IS_TASK_ACTIVE = 0x3855BEAA4F89FCCE, CLEAR_PED_SECONDARY_TASK = 0x06DF28F8E8931309, SET_PED_CAN_PLAY_AMBIENT_ANIMS = 0x66DA58F19C8C2ECB,
                   GET_PLAYER_WANTED_LEVEL = 0xF6740262543ACD06, GET_MAX_WANTED_LEVEL = 0x1D4867B52FB3052E, SET_MAX_WANTED_LEVEL = 0x11DC91E6D75B42D3,
                   ANIMPOSTFX_PLAY = 0x4750A74C6472A2B3, ANIMPOSTFX_STOP = 0x0A91EC79125A3413, ANIMPOSTFX_IS_PLAYING = 0x651F95D81107C58A, ANIMPOSTFX_SET_STRENGTH = 0xA4D48DB9354B22D2,
                   ANIMPOSTFX_SET_POTENCY = 0xE923AD9F068D0F54,
                   ENABLE_ENTITYMASK = 0x85AB03EB0552DC21, DISABLE_ENTITYMASK = 0x5C23C2F2A366875D, ADD_ENTITY_TO_ENTITY_MASK_WITH_INTENSITY = 0xCAC3F6CA6A721426, REMOVE_ENTITY_FROM_ENTITY_MASK = 0x800ACB87A9587917,
                   SET_EVERYONE_IGNORE_PLAYER = 0x76DA47ADCB9CF589, SET_POLICE_IGNORE_PLAYER = 0x3CDC5451252F7504,
                   SET_BLOCKING_OF_NON_TEMPORARY_EVENTS_FOR_AMBIENT_PEDS_THIS_FRAME = 0xBB7A09AC66EE0B5D,
                   REMOVE_ALL_SHOCKING_EVENTS = 0xD546F23B2B85E973, SUPPRESS_SHOCKING_EVENTS_NEXT_FRAME = 0xB1B1B1967B66B052,
                   START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE = 0x5CE1AA79C886F927, GET_SHAPE_TEST_RESULT = 0xAEF704E212175383,
                   DOES_ENTITY_EXIST = 0xD1F0E9882BD42914, FREEZE_ENTITY_POSITION = 0x294E68AB82610485,
                   GET_ENTITY_HEALTH = 0x158C3F087DC97878, IS_ENTITY_CONSUMED_BY_FIRE = 0x3F29A69C323DACAA, GET_NUMBER_OF_FIRES_IN_RANGE = 0x0519E1F7069E8439, STOP_FIRE_IN_RANGE = 0x42BDE8F724C70DB8, IS_ENTITY_DEAD = 0x18AFB44582A4E077,
                   GET_OBJECT_TINT_INDEX = 0x04745BDC452B1AF1, SET_OBJECT_TINT_INDEX = 0xACDB2FCC68E25FFA,
                   SET_ENTITY_AS_MISSION_ENTITY = 0xF7D1A79123E63D77, IS_ENTITY_A_MISSION_ENTITY = 0xB24B442EEC7E6F09, IS_ENTITY_A_VEHICLE = 0xA03313B33C26950B, IS_ENTITY_A_PED = 0xD225B15A307E896E,
                   GET_FINAL_RENDERED_CAM_COORD = 0x13D4BE90ACAD1FDA, GET_PED_IN_VEHICLE_SEAT = 0x8F49AC9944BF22DD,
                   IS_PED_A_PLAYER = 0x73934974EDACB3CB, GET_IS_LOADING_SCREEN_ACTIVE = 0x6F9A64F38E2B40A7,
                   SET_PED_DENSITY = 0x20E10293D13ADD21, SET_SCENARIO_PED_DENSITY = 0x5E3FC76785AA9EBC,
                   SET_AMBIENT_PED_DENSITY = 0x1DF591DA54F2AAC0, SET_ALL_VEHICLE_GENERATORS_ACTIVE_IN_AREA = 0x62AF3F33444ECB04, SET_PARKED_VEHICLE_DENSITY = 0xC729E2B501205689,
                   SET_RANDOM_VEHICLE_DENSITY = 0x6F1E15F3E06E2BBB, SET_VEHICLE_DENSITY = 0x03D84ECC9F9C8B14,
                   GET_CLOCK_DAY_OF_MONTH = 0x3ABB7F5A20D02869, GET_CLOCK_MONTH = 0x86154E53D2BB1703, GET_CLOCK_YEAR = 0x73B5B7451EC9235D,
                   GET_FINAL_RENDERED_CAM_ROT = 0x7A22D9359FD97A42, GET_FINAL_RENDERED_CAM_FOV = 0xE1AF7095FB508868,
                   IS_PED_DEAD_OR_DYING = 0x7736AFC7CCE82124, IS_PED_FLEEING = 0xC7E07B7D44331FF4, IS_PED_IN_COMBAT = 0x9959D871B7A60E03, IS_PED_DUCKING = 0x4A3A181499F79EF6, IS_PED_RAGDOLL = 0xA7E3A4AAB81B1688,
                   GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS = 0xEA19D1F9563AA0E3, GET_VEHICLE_BODY_HEALTH = 0x81CC3E91BDEEC47A,
                   GET_VEHICLE_ENGINE_HEALTH = 0xBC4DDF7E6F240053, GET_VEHICLE_PETROL_TANK_HEALTH = 0x92AF6741E1A564CA,
                   IS_VEHICLE_TYRE_BURST = 0x0522993D57192214, IS_VEHICLE_WINDOW_INTACT = 0xC1FA4ED3F186EF59,
                   IS_VEHICLE_DOOR_BROKEN = 0xFD52CBFD168644A9, IS_VEHICLE_SIREN_ON = 0x2BD8340A7E0612F6,
                   SET_VEHICLE_SIREN = 0x1B9107B9A2DDFF65, SET_VEHICLE_HAS_MUTED_SIRENS = 0xA8F21F3C1960BF50, SET_SIREN_WITH_NO_DRIVER = 0x4691430DE010F97C;
// La relecture.
constexpr uint64_t IS_GAMEPLAY_CAM_RENDERING = 0xB7CB1BED799F158E, IS_CINEMATIC_CAM_RENDERING = 0xCE552407408387F8, IS_CAM_RENDERING = 0x3AC92C60BBEA0759,
                   IS_PLAYER_SWITCH_IN_PROGRESS = 0xAD6886E212DF34E0, IS_SCREEN_FADED_OUT = 0x20D007B80AB8D37F, IS_PED_BEING_ARRESTED = 0xBA0129776F5F60C5;
constexpr uint64_t CREATE_CAMERA_WITH_PARAMS = 0xD81D29F467466460, SET_CAM_COORD = 0x611B6219061182BE, SET_CAM_ROT = 0xF52878E69C20597E,
                   CREATE_MODEL_HIDE_EXCLUDING_SCRIPT_OBJECTS = 0x65554E822EC9F6F5, REMOVE_MODEL_HIDE = 0x8909DEC5C0C7567A,
                   SET_CAM_DOF_PARAMS = 0x0B0E404D1B486BA1, SET_CAM_FOCUS_DISTANCE = 0xE48A98CDEE0CD449, GUIDE_MISE_AU_POINT = 0x644F42ECD6C19481, SET_CAM_ACTIVE = 0x9EC7FF3778D6A435,
                   SET_CAM_FOV = 0x77262BD6D89991A6, REMOVE_DECALS_IN_RANGE = 0xFD6FD4BF7921A605, CLEAR_AREA = 0x15882A4EC477D569, GET_WEAPON_OBJECT_FROM_PED = 0x4BFA2EE339598764, KNOCK_OFF_PED_PROP = 0xC99EA0B790287E95, GET_PED_LAST_DROPPED_HAT = 0x625203BDE08EB185, SET_PED_CURRENT_WEAPON_VISIBLE = 0x0212658FF8DA5B33, GET_VEHICLE_MODEL_NUMBER_OF_SEATS = 0x00C5E83C65A878C9,
                   IS_THIS_MODEL_A_BOAT = 0xA48BC4EA86630383, IS_THIS_MODEL_A_HELI = 0x6241EB3F464A92E9, IS_THIS_MODEL_A_PLANE = 0x535078529427C5E3,
                   IS_THIS_MODEL_A_TRAIN = 0x3E120E8B03F73707, RENDER_SCRIPT_CAMS = 0x1B6BD1B0CCD7EE98, DESTROY_CAM = 0x2802AEBAB1981F49,
                   SET_VEHICLE_AUTOMATICALLY_ATTACHES = 0xE326BD21AFECAB6A, SET_ENTITY_COLLISION = 0xF6BAC47309907DF6, GET_ENTITY_COLLISION_DISABLED = 0xF0BA562555D0522C,
                   GET_ENTITY_SPEED_VECTOR = 0x95BE623A0D24F67E, SET_ENTITY_VELOCITY = 0x91692E90E3664484,
                   SET_PED_INTO_VEHICLE = 0x61E3F9C208A4F29D, CLEAR_PED_TASKS_IMMEDIATELY = 0x834CDF67555CB075,
                   SET_PED_AS_NO_LONGER_NEEDED = 0xC9AB631CDA6A22BD, SET_OBJECT_AS_NO_LONGER_NEEDED = 0xA45A5C19C51DD214, SET_VEHICLE_AS_NO_LONGER_NEEDED = 0xBE729DC69D64058B,
                   DELETE_ENTITY = 0x42E65B68B32C7387, SET_VEHICLE_BODY_HEALTH = 0x0D73985FAA33551B,
                   SET_VEHICLE_ENGINE_HEALTH = 0x74B9AB107423A466, SET_VEHICLE_TYRE_BURST = 0x7EBEF0D1E7E88C8D,
                   REMOVE_VEHICLE_WINDOW = 0xEA0D220E8BA0EA5D, SET_VEHICLE_DOOR_BROKEN = 0x5E39287F699930DF,
                   CLEAR_OVERRIDE_WEATHER = 0x9001C33C7F5C670E, CLEAR_WEATHER_TYPE_PERSIST = 0xECE1B51627A201A3,
                   SET_BLOCKING_OF_NON_TEMPORARY_EVENTS = 0x9268240B607556B2, REQUEST_COLLISION_AT_COORD = 0x9D5FCC36F5C8DF0E, HAS_COLLISION_LOADED_AROUND_POSITION = 0xEC63BA54940423B9,
                   SET_FOCUS_POS_AND_VEL = 0x99BABF1DDA091077, CLEAR_FOCUS = 0x1B6C104179335083,
                   GET_VEHICLE_PED_IS_USING = 0xE5D157829F6B52FE, GET_PLAYERS_LAST_VEHICLE = 0xF4F4E615D069188D, SET_VEHICLE_IS_CONSIDERED_BY_PLAYER = 0x93A7DA1AAB7FF2C7,
                   SET_VEHICLE_ON_GROUND_PROPERLY = 0xFE1F80AD8D9CCCDA, GET_ENTITY_HEIGHT_ABOVE_GROUND = 0x5F709C16F2C4A451, IS_PED_HUMAN = 0x566D8862467FF9E2,
                   ACTIVATE_PHYSICS = 0x0F1DF8CF8EFCEE52, SET_PED_WEAPON_ATTACH_POINT_VISIBILITY = 0xA3F368F3981DE533, GET_CONTROL_HOW_LONG_AGO = 0x6D512745282DD0AA,
                   INSTANTLY_FILL_PED_POPULATION = 0xF06B837EB8A6338C, IS_INSTANTLY_FILL_PED_POPULATION_FINISHED = 0x01333AB0F11C0F28,
                   INSTANTLY_FILL_VEHICLE_POPULATION = 0xCFD94ED0E00FF24B, HAS_INSTANT_FILL_VEHICLE_POPULATION_FINISHED = 0xA1E703CED8FE2FE2, SET_VEHICLE_ENGINE_ON = 0x3465D18749B305EB,
                   STOP_ENTITY_FIRE = 0x3BF3E1677C6F8AE2, START_ENTITY_FIRE = 0x5BB297DD3B238BE7,
                   IS_ENTITY_FROZEN = 0xA848BFF0F7C2B682, SET_VEHICLE_FIXED = 0x562E51A9867EED7D, EXPLODE_VEHICLE = 0x13A896288A231261, SET_VEHICLE_TYRES_CAN_BURST = 0xCAEF901A142F5B16,
                   SET_VEHICLE_TYRE_FIXED = 0xE96DF8FD94B93678, SET_VEHICLE_CAN_BREAK = 0x4B9B99EE3A1262A6, SET_VEHICLE_WHEELS_CAN_BREAK_OFF_WHEN_BLOW_UP = 0x8654434E3B9D386C,
                   GET_ENTITY_BONE_INDEX_BY_NAME = 0x3893EDB145357016, GET_WORLD_POSITION_OF_ENTITY_BONE = 0xCB97E35A7D305AF1, IS_THIS_MODEL_A_CAR = 0x53852E42645E00E9,
                   REMOVE_DECALS_FROM_VEHICLE = 0x28D1EA2EEAD34512, REMOVE_DECALS_FROM_OBJECT = 0x1FFECEBF04768D45, SET_VEHICLE_DIRT_LEVEL = 0x116EA2F58A73CB9F, SET_VEHICLE_MUD_LEVEL = 0x9B34CD75B2EA1B68,
                   SET_VEHICLE_WET_LEVEL = 0x9042E078A5544F60,
                   GET_VEHICLE_DOOR_RATIO = 0x098A5D55219FEBD4, SET_VEHICLE_DOOR_CONTROL = 0x457EB1302A80EF14,
                   SET_ENTITY_INVINCIBLE = 0x3BD903475A3C78C9, GET_ENTITY_CAN_BE_DAMAGED = 0x0D0FFA028A20618C,
                   REQUEST_MODEL = 0x9DB903CF05D701C5, HAS_MODEL_LOADED = 0x622A2E49ED7C4747, GET_NUMBER_OF_STREAMING_REQUESTS = 0x5E5F5D677AF55278, IS_MODEL_VALID = 0xF848F103C6D37271, IS_MODEL_A_VEHICLE = 0xD21824F5CAB09D98,
                   SET_MODEL_AS_NO_LONGER_NEEDED = 0xD742B065B5269106, SET_PED_GRAVITY = 0x495269F5600BB849,
                   SET_PED_CAN_RAGDOLL = 0xA95AB1D54ED7C88F, APPLY_ITEM_TO_PED = 0x33E80177B03DA5B6, IS_PED_READY_TO_RENDER = 0x273014C35F437051;
}  // namespace jeu
