// L'enregistrement : tout ce qui vit autour du joueur, dans un fichier de « prise » (prises\<date>.prise, un résumé
// <date>.json pour l'éditeur, et le son du jeu <date>.wav). Les places, la caméra et les poses sont lues à chaque image du
// jeu (frame_tick.h) ; qui est là, dans quel état et habillé comment, à chaque passage du script.
//
// Ce qui est gardé :
// - le monde : météo (la précédente, la suivante et le mélange des deux), heure et date du jeu, chaque seconde ;
// - la caméra du jeu (place, rotation, champ), à chaque image ;
// - chaque personnage (animaux compris), véhicule et objet à moins de `rayon` mètres (les véhicules : `rayonVoitures`) : son modèle, s'il est le
//   joueur ou tenu par une mission, sa place et sa rotation (seulement quand elles changent), son départ ;
// - les personnages : leur tenue entière (copie gardée par le jeu, et la liste des pièces), sa vie, mort ou non, au
//   sol ou non, la place qu'il occupe dans quel véhicule ; une tenue changée en route est gardée de nouveau ;
// - les véhicules : carrosserie, moteur, réservoir, pneus crevés, vitres cassées, portes arrachées, sirène.
// - la pose exacte des corps et des véhicules proches (portes, roues), os par os : à chaque image tout près de la
//   caméra, une sur deux ou une sur quatre plus loin (la relecture comble) ;
// - les bosses de carrosserie, point par point, et les pièces parties (bodywork.h).
//
// Depuis la version 2, les modèles sont des clés de 64 bits (32 dans la version 1) ; depuis la version 3, les blocs
// Pose sont là, chaque os par rapport à son parent ; depuis la version 4, une place qui ne change pas n'a pas changé
// jusqu'à l'image d'avant (six images avant dans les autres), et les pièces (peinture, jantes...) et la plaque des
// véhicules sont là ; depuis la version 5, les véhicules ont leurs poses et leurs bosses (bloc Tole), et le bloc Parties
// dit de quelles pièces un squelette est fait : une tenue change le nombre d'os ; depuis la version 7, les objets de la carte que
// l'on bouscule sont suivis, et le bloc Origine dit où ils étaient (props.h ; la 6 l'écrivait trop tard). Les angles sont en radians.
// Depuis la 1.10.0, les blocs Fumee, Dessin et Trace gardent ce que font les pneus (tires.h) ; une version plus ancienne les saute.
// Le bloc Aspect redit les pièces et la plaque d'un véhicule, et depuis quand, si elles ont changé après le bloc Pieces (vehicle_look.h).
// Le bloc Graine suit le bloc Pieces : le nombre d'où le jeu tire la plaque et les autocollants du véhicule (plate_seed.h).
// Format : 16 octets « REGIEPRISE », u32 version, puis des blocs [u8 type][u16 taille][données], petit-boutiste.
#pragma once
#include "axes.h"
#include "vehicle_version.h"
#include "plate_seed.h"
#include "appearance.h"
#include "added_track.h"
#include "bushes.h"
#include "breakage.h"
#include "doors.h"
#include "wind.h"
#include "props.h"
#include "headlights.h"
#include "entity_lists.h"
#include "transforms.h"
#include "tires.h"
#include "scratches.h"
#include "frame_tick.h"
#include "game_audio.h"
#include "sound_sources.h"
#include "skeleton.h"
#include "face.h"
#include "billboards.h"
#include "hair_clock.h"
#include "part_counts.h"
#include "part_pool.h"
#include "outfit_slots.h"
#include "empty_parts.h"
#include "vehicle_parts.h"
#include "part_effects.h"
#include "engine_sound.h"
#include "gunshots.h"
#include "bodywork.h"
#include "vfx.h"
#include "vehicle_glass.h"
#include "vehicle_look.h"
#include "weapon_parts.h"
#include "vicehook.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <deque>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace prise {
enum Bloc : uint8_t { Image = 1, Apparition = 2, Position = 3, Depart = 4, Vehicule = 5, Personne = 6, Tenue = 7, Monde = 8, Camera = 9, Fin = 10, Pose = 11, Pieces = 12, Tole = 13, Parties = 14, Portes = 15, Origine = 16, Version = 17, Fumee = 18, Dessin = 19, Trace = 20, Rayure = 21, Efface = 22, Salete = 23, Arme = 24, Tir = 25, Allure = 26, Feux = 27, Effet = 28, EffetChange = 29, EffetFini = 30, Morceau = 31, Eclats = 32, Optiques = 33, Usure = 34, Vitrage = 35, Choc = 36, Impact = 37, Buisson = 38, NomsVisage = 39, Visage = 40, Auteur = 41, Porte = 42, Rameau = 43, Vent = 44, Monture = 45, Taille = 46, Aspect = 47, Teinte = 48, Graine = 49, Bris = 50 };
/// Un bloc Allure : le numéro du personnage, ce que c'est, puis les données (appearance.h).
enum : uint8_t { AllurePieces = 0, AllureCrasse = 1, AllureTaches = 2, AllureCorps = 3, AllureNom = 4 };
enum Genre : uint8_t { Ped = 0, Voiture = 1, Objet = 2 };

inline std::atomic<bool> demande{false}, actif{false};
inline std::atomic<bool> essai{false};          // labo : sans témoin, tenues rendues au jeu à la fin
inline bool (*seVoit)(const Entite&);         // ce que le jeu dit caché alors que ViceCut vient de le remontrer compte comme visible
inline std::atomic<bool> enPanne{false};        // une faute dans l'enregistreur : coupé jusqu'au prochain rechargement
inline std::atomic<ULONGLONG> debutMs{0};
inline std::string nomActuel;                       // posé avant que `actif` passe à vrai
inline std::wstring dossier;                       // le dossier « prises » du mod
/// Compté dans le jeu, en pleine ville : 113 personnes, dont 106 à moins de 150 m et plus une après 210 m ; 166 objets, le dernier à 213 m. Aller plus loin ne
/// garderait rien de plus. La vue libre va voir ces gens-là de près.
inline float rayon = 230.0f;
inline int pasLoin = 3, pasTresLoin = 5;  // une pose sur tant, au-delà de 60 m et de 100 m (labo : portee)
constexpr float VOISIN = 170;  // un véhicule plus loin que ça n'est gardé qu'une image sur trois
/// Les véhicules, de bien plus loin : gardés à 150 m seulement, ils surgissaient au milieu d'une route droite à la relecture.
inline float rayonVoitures = 400.0f;
inline float rayonDe(int g) { return g == 1 ? rayonVoitures : rayon; }
inline std::function<void(const std::string&)> annoncer;  // vers l'interface (fil du coeur)
inline void (*journal)(const std::wstring&);

#pragma pack(push, 1)
struct EtatVoiture {
    float carrosserie = 0, moteur = 0, reservoir = 0;
    uint8_t pneus = 0, vitres = 0, portes = 0, sirene = 0;
    uint8_t hautes = 0;     // les quatre dernières vitres (custodes), depuis la 1.33 : le jeu en compte douze
    uint8_t jantes = 0;     // les pneus partis, qui ne laissent que la jante ; crevé, un pneu reste sur sa roue
    bool operator==(const EtatVoiture& o) const { return !memcmp(this, &o, sizeof *this); }
};
struct EtatPed {
    int32_t vie = 0;
    uint8_t mort = 0, sol = 0;
    int8_t place = -3;      // -1 conducteur, 0.. passagers, -3 à pied
    uint32_t voiture = 0;   // numéro de la prise du véhicule, 0 à pied
    bool operator==(const EtatPed& o) const { return !memcmp(this, &o, sizeof *this); }
};
#pragma pack(pop)

/// Les portières : IS_VEHICLE_DOOR_BROKEN se dit aussi d'une portière déverrouillée ou voilée, encore en place (une Futo rejouée sans sa
/// portière droite, des coffres « arrachés » trois secondes sur des voitures neuves). Seul son os dit qu'elle est partie. SURES : vérifié ainsi.
constexpr uint8_t PORTES_SURES = 0x80;
inline uint8_t portesParties(Entite e) {
    static const uint32_t OS[]{vfx::joaat("door_dside_f"), vfx::joaat("door_dside_r"), vfx::joaat("door_pside_f"), vfx::joaat("door_pside_r"), vfx::joaat("bonnet"), vfx::joaat("boot")};
    uint8_t r = 0;
    for (int i = 0; i < 6; i++)
        if (vh::appel<bool>(jeu::IS_VEHICLE_DOOR_BROKEN, e, i) && tole::parti(e, vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, e, OS[i]))) r |= uint8_t(1 << i | PORTES_SURES);
    return r;
}
/// Une prise d'avant la 1.38.1 ne l'a pas vérifié. Sa vitre encore entière, ou une tôle à qui rien ne manque : la portière y est. Un capot ou un coffre
/// ne s'arrache pas sans une bosse. TOLE : -1 aucune à cet instant, 0 elle est entière, 1 il lui manque des os.
inline uint8_t portesCrues(uint8_t portes, uint8_t vitres, int tole) {
    if (!portes || portes & PORTES_SURES) return portes;
    if (!tole) return 0;
    static constexpr int VITRE[]{0, 2, 1, 3};
    uint8_t r = 0;
    for (int i = 0; i < 6; i++) if (portes >> i & 1 && (i < 4 ? vitres >> VITRE[i] & 1 : tole > 0)) r |= uint8_t(1 << i | PORTES_SURES);
    return r;
}

/// L'état d'un véhicule, par les fonctions du jeu (une trentaine d'appels).
inline EtatVoiture etatDuVehicule(Entite e) {
    EtatVoiture v;
    v.carrosserie = vh::appel<float>(jeu::GET_VEHICLE_BODY_HEALTH, e);
    v.moteur = vh::appel<float>(jeu::GET_VEHICLE_ENGINE_HEALTH, e);
    v.reservoir = vh::appel<float>(jeu::GET_VEHICLE_PETROL_TANK_HEALTH, e);
    for (int i = 0; i < 8; i++) {
        if (vh::appel<bool>(jeu::IS_VEHICLE_TYRE_BURST, e, i, false)) {
            v.pneus |= 1 << i;
            if (vh::appel<bool>(jeu::IS_VEHICLE_TYRE_BURST, e, i, true)) v.jantes |= 1 << i;
        }
        if (!vh::appel<bool>(jeu::IS_VEHICLE_WINDOW_INTACT, e, i)) v.vitres |= 1 << i;
    }
    v.portes = portesParties(e);
    for (int i = 0; i < 4; i++) if (!vh::appel<bool>(jeu::IS_VEHICLE_WINDOW_INTACT, e, i + 8)) v.hautes |= 1 << i;
    // Baissée n'est pas cassée.
    if (vitres::Etat t; vitres::etat(e, t)) v.vitres &= uint8_t(~(t.baissees & ~t.touchees)), v.hautes &= uint8_t(~((t.baissees & ~t.touchees) >> 8));
    v.sirene = vh::appel<bool>(jeu::IS_VEHICLE_SIREN_ON, e);
    return v;
}
inline std::string etroit(const std::wstring& w) {  // un nom de prise : chiffres, tirets, soulignés
    std::string s;
    for (wchar_t c : w) s += char(c);
    return s;
}
struct Suivi {
    uint32_t id;
    Genre genre;
    Entite e;
    Vec p{}, r{};
    bool place = false;
    uint32_t tenue = 0;
    EtatVoiture v;
    EtatPed q;
    int passe = 0;          // dernier balayage où on l'a vu dans le jeu
    int immobile = 0;       // images de suite sans bouger
    std::vector<squelette::OsCourt> pose;  // la dernière gardée
    std::vector<uint8_t> poseLa;
    uint64_t poseCle = 0;                  // image de la dernière pose entière
    std::vector<uint64_t> adresses;        // les parties de son squelette, à la dernière pose
    std::vector<tole::Point> tole;         // ses bosses, telles que gardées en dernier
    std::vector<uint8_t> partis;
    std::vector<uint8_t> eclats;           // un bit par os au verre cassé, tels que gardés en dernier
    uint64_t toleCle = 0;
    uint8_t portes[8]{};    // leur ouverture, sur 200, telle que gardée en dernier
    bool portesLues = false;
    uint64_t rayure = 0;    // la dernière marque gardée (scratches.h)
    rayures::Salete salete;
    bool saleteLue = false;
    rayures::Usure usure;
    bool usureLue = false;
    vitres::Etat vitrage;                  // ses vitres, et combien de ses coups sont gardés
    bool vitrageLu = false;
    uint32_t serieChocs = 0;
    size_t chocsFaits = 0;
    uint32_t interne = 0;   // son numéro interne, celui que portent ses effets (vfx.h)
    int feux = -1;          // ses lumières allumées (headlights.h), telles que gardées en dernier
    std::vector<uint32_t> optiques;  // ses verres de phares et de feux cassés, idem
    bool plie = false;      // un objet : ses os sont gardés aussi
    int teinte = -1;        // et sa couleur parmi celles du modèle, telle que gardée en dernier
    int calme = 0;          // et depuis combien de poses ils ne bougent plus
    allure::Crasse crasse;
    bool crasseLue = false, tachesLues = false;
    uint64_t taches = 0;    // ce que ses taches de sang et de boue étaient, telles que gardées en dernier
    ULONGLONG allureVue = 0;
    const visage::Gabarit* gabarit = nullptr;  // son visage : quelles commandes, et leurs valeurs telles que gardées en dernier
    std::vector<int16_t> mine;
    uint64_t mineCle = 0;
    ULONGLONG etatVu = 0;   // dernière lecture de son état (véhicule : une fois par seconde, personnage : deux)
    aspect::Suivi aspectDe;                // ses pièces et sa plaque, relues de temps en temps
    ULONGLONG aspectVu = 0, decritA = 0;
};

// ---------------------------------------------------------------- écriture (un fil à part : le script n'attend pas le disque)
struct Fichier {
    HANDLE h = INVALID_HANDLE_VALUE;
    std::mutex verrou;
    std::vector<uint8_t> plein;
    std::thread fil;
    HANDLE stop = nullptr;
    uint64_t octets = 0;

    void ouvrir(const std::wstring& chemin) {
        h = CreateFileW(chemin.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        fil = std::thread([this] {
            while (WaitForSingleObject(stop, 300) == WAIT_TIMEOUT) vider();
            vider();
        });
    }
    void vider() {
        std::vector<uint8_t> b;
        {
            std::lock_guard<std::mutex> l(verrou);
            b.swap(plein);
        }
        DWORD n;
        if (!b.empty() && h != INVALID_HANDLE_VALUE) WriteFile(h, b.data(), DWORD(b.size()), &n, nullptr), octets += n;
    }
    void ajouter(std::vector<uint8_t>& b) {
        std::lock_guard<std::mutex> l(verrou);
        plein.insert(plein.end(), b.begin(), b.end());
        b.clear();
    }
    void fermer() {
        SetEvent(stop);
        if (fil.joinable()) fil.join();
        CloseHandle(stop);
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        h = INVALID_HANDLE_VALUE;
    }
};

// ---------------------------------------------------------------- l'enregistreur (fil du script seulement)
struct Enregistreur {
    Fichier f;
    son::Capture son;
    voix::Capture bruits;
    std::wstring nom;
    std::vector<uint8_t> lot;
    std::unordered_map<uint64_t, Suivi> suivis;  // clé : cle(entité)
    uint32_t prochain = 1;
    LARGE_INTEGER t0{}, freq{};
    ULONGLONG balaye = 0, monde = 0;
    int passe = 0;
    uint64_t images = 0;
    uint32_t vus[3]{};
    std::map<uint64_t, uint32_t> conduits;  // passages du joueur dans chaque modèle, 0 : à pied
    uint32_t monteDans = 0;
    uint64_t modeleConduit = 0;
    double msTotal = 0, msPire = 0;
    Vec lieu{};
    Entite moi;
    int heure[3]{};
    uint32_t meteo[2]{};
    float melange = 0;
    std::vector<uint32_t> tenues;
    std::vector<Entite> tampon = std::vector<Entite>(4096);
    // Le travail est réparti sur les images, pour ne jamais retenir le jeu longtemps :
    uint64_t tic = 0;
    std::deque<uint64_t> aVetir;                                   // personnages dont la tenue reste à garder
    std::vector<std::pair<Entite, Genre>> candidats;               // vus dans le jeu, pas encore situés
    size_t ic = 0;
    std::unordered_map<uint64_t, ULONGLONG> loin;                  // hors du rayon : quand les revoir
    std::deque<uint64_t> aDecrire;                                 // véhicules dont les pièces restent à garder
    double msScript = 0;
    uint64_t passages = 0;
    std::vector<uint64_t> tourVoitures, tourPeds, tourObjets;                  // chacun son tour pour l'état
    size_t iv = 0, ip = 0, io = 0, iq = 0;
    std::unordered_map<uint64_t, std::pair<uint32_t, int8_t>> places;  // personnage -> (véhicule, place)
    std::unordered_map<uint32_t, std::vector<uint64_t>> occupants;     // véhicule -> personnages vus dedans
    // Les objets de la carte (props.h) : où est chacun, pour voir lequel bouge.
    struct Connu {
        uint64_t modele, identifiant;
        float p[3], axes[6], r[3];   // là où la prise l'a vu en premier
        float d[3];                  // là où il était au dernier regard
        bool suivi = false, morceau = false;
        bool apparu = false;         // créé sous nos yeux pendant la prise : un chargeur sorti de la poche
        bool entame = false;         // il n'en reste que le pied
        ULONGLONG endormi = 0, casse = 0;  // depuis quand il dort ; l'instant où il a été cassé sous nos yeux
        std::vector<squelette::Os> droit;  // ses os, tels qu'on les a vus en premier
        int premiers = 0;
        bool plie = false;                 // et depuis, ils ont bougé
        bool vuePorte = false;             // on sait si c'est une porte, et la prise dit comment elle était
    };
    std::unordered_map<uint8_t*, Connu> connus;
    std::vector<uint8_t*> pres;                                        // ceux que le joueur peut heurter d'un passage à l'autre
    std::unordered_set<uint64_t> deracines;                            // ceux dont la prise dit déjà ce qu'ils deviennent
    std::unordered_set<uint64_t> partages;                             // les originaux cassés qui ont donné leur morceau
    struct Nouveau { uint32_t id; Entite e; ULONGLONG quand; };
    std::vector<Nouveau> aEnraciner;                                   // objets nouveaux : d'où viennent-ils ?
    uint32_t morceau = 0;
    pneus::Numeros roues;                                              // fumée et traces des pneus (tires.h)
    std::vector<pneus::Appel> effets;
    long fumees = 0, traces = 0;
    const couche::Sujet couche_ = couche::sujet;                       // une piste ajoutée à un clip ; vide d'ordinaire
    /// L'instant de la prise au moment Q : celui du clip pour une piste, sinon le temps passé.
    double instant(const LARGE_INTEGER& q) const {
        return couche_.instant ? std::max(0.0, couche_.instant() - couche_.a) : double(q.QuadPart - t0.QuadPart) / double(freq.QuadPart);
    }

    template <class T>
    void bloc(Bloc t, const T& d) {
        lot.push_back(t);
        uint16_t n = sizeof(T);
        lot.insert(lot.end(), reinterpret_cast<uint8_t*>(&n), reinterpret_cast<uint8_t*>(&n) + 2);
        lot.insert(lot.end(), reinterpret_cast<const uint8_t*>(&d), reinterpret_cast<const uint8_t*>(&d) + sizeof(T));
    }
    void blocOctets(Bloc t, const void* d, size_t taille) {
        lot.push_back(t);
        const uint16_t n = uint16_t(taille);
        lot.insert(lot.end(), reinterpret_cast<const uint8_t*>(&n), reinterpret_cast<const uint8_t*>(&n) + 2);
        lot.insert(lot.end(), static_cast<const uint8_t*>(d), static_cast<const uint8_t*>(d) + taille);
    }
    void blocBrut(Bloc t, const std::vector<uint8_t>& d) {
        lot.push_back(t);
        uint16_t n = uint16_t(d.size());
        lot.insert(lot.end(), reinterpret_cast<uint8_t*>(&n), reinterpret_cast<uint8_t*>(&n) + 2);
        lot.insert(lot.end(), d.begin(), d.end());
    }

    static uint64_t cle(const Entite& e) { return e.a * 0x9E3779B97F4A7C15ull ^ e.b; }
    static Vec position(Entite e) { return vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false); }
    static float distance2(const Vec& a, const Vec& b) { float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z; return x * x + y * y + z * z; }

    void lireMonde(bool forcer) {
        ULONGLONG m = GetTickCount64();
        if (!forcer && m - monde < 1000) return;
        monde = m;
#pragma pack(push, 1)
        struct { uint32_t avant, apres; float melange; int32_t h, mn, s, jour, mois, annee; } d{};
#pragma pack(pop)
        uint64_t a = 0, b = 0, c = 0;  // des cases de 8 octets, comme les variables des scripts du jeu
        vh::appel(jeu::GET_CURR_WEATHER_STATE, &a, &b, &c);
        d.avant = uint32_t(a), d.apres = uint32_t(b);
        memcpy(&d.melange, &c, 4);
        if (!d.avant) d.avant = vh::appel<uint32_t>(jeu::GET_PREV_WEATHER), d.apres = vh::appel<uint32_t>(jeu::GET_NEXT_WEATHER);
        d.h = vh::appel<int>(jeu::GET_CLOCK_HOURS), d.mn = vh::appel<int>(jeu::GET_CLOCK_MINUTES), d.s = vh::appel<int>(jeu::GET_CLOCK_SECONDS);
        d.jour = vh::appel<int>(jeu::GET_CLOCK_DAY_OF_MONTH), d.mois = vh::appel<int>(jeu::GET_CLOCK_MONTH), d.annee = vh::appel<int>(jeu::GET_CLOCK_YEAR);
        bloc(Monde, d);
        if (forcer) heure[0] = d.h, heure[1] = d.mn, heure[2] = d.s, meteo[0] = d.avant, meteo[1] = d.apres, melange = d.melange;
    }

    /// Un même modèle existe en plusieurs couleurs, et celui que l'on crée a la première : deux caisses, une bleue et une beige, devenaient vertes.
    void garderTeinte(Suivi& s) {
#pragma pack(push, 1)
        struct { uint32_t id; int32_t teinte; } d{s.id, vh::appel<int>(jeu::GET_OBJECT_TINT_INDEX, s.e)};
#pragma pack(pop)
        if (d.teinte >= 0 && d.teinte != s.teinte) s.teinte = d.teinte, bloc(Teinte, d);
    }

    void apparaitre(Entite e, Genre g, const Vec& p) {
        Suivi s{prochain++, g, e};
        s.passe = passe;
#pragma pack(push, 1)
        struct { uint32_t id; uint8_t genre; Entite e; uint64_t modele; uint8_t joueur, mission; } d{};
#pragma pack(pop)
        d.id = s.id, d.genre = g, d.e = e, d.modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
        d.joueur = g == Ped && vh::appel<bool>(jeu::IS_PED_A_PLAYER, e);
        d.mission = vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e);
        bloc(Apparition, d);
#pragma pack(push, 1)
        struct { uint32_t id; float taille; } q{s.id, 0};  // moins un
#pragma pack(pop)
        if (g == Objet && place::lireTaille(e, q.taille)) bloc(Taille, q);
        vus[g]++;
        if (g == Voiture) aDecrire.push_back(cle(e));
        // Un objet du modèle d'un véhicule : un morceau qui s'en est arraché. Il ne vient pas de la carte, mais de sa voiture.
        if (g == Objet) vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, d.modele) ? arraches.push_back({s.id, 0, e, GetTickCount64()}) : aEnraciner.push_back({s.id, e, GetTickCount64()});
        if (g == Ped) d.joueur ? aVetir.push_front(cle(e)) : aVetir.push_back(cle(e));
        s.p = p;
        auto& t = suivis[cle(e)] = s;
        if (g == Objet) garderTeinte(t);
        bouger(t, true);
        if (g == Voiture) {  // les rayures qu'elle porte déjà
            rayures::deja(rayures::numero(e), marques);
            for (const auto& v : marques) garderRayure(t, v);
        }
    }

    /// Les objets de la carte : le jeu ne dit pas aux scripts lesquels ont été bousculés. On retient donc où est chacun ; celui qui
    /// bouge entre dans la prise, avec l'endroit où il était.
    /// Une plante touchée : la prise dit ce qu'il en reste, chaque fois que cela change (bushes.h).
    buissons::Fiches fiches;
    struct Verte {
        float p[3]; float reste;
        std::vector<squelette::OsCourt> pose;  // ses branches, comme on les a vues ou écrites en dernier
        bool dite = false;                     // cette pose est dans la prise
        uint64_t quand = 0;
        int calme = 0;
    };
    long rameauxDits = 0;
    /// Les branches que quelqu'un écarte, tant qu'elles bougent : au plus une image sur deux, la relecture passe de l'une à l'autre.
    void garderRameaux(const Vec& c) {
        const float cam[3]{c.x, c.y, c.z};
        int n = 0;
        for (auto& [e, w] : vertes) {
            if (++n > 400 || (w.calme > 30 ? (tic + uint64_t(n)) % 5 : tic - w.quand < 2) || decor::carre(w.p, cam) > 70 * 70) continue;
            decor::Vu v{};
            squelette::Os q[squelette::OS_CARTE];
            int premiers = 0;
            if (!decor::voir(e, v) || v.identifiant || v.endormi || decor::carre(v.p, w.p) > 0.3f * 0.3f) continue;
            const int k = squelette::lireDeLaCarte(e, q, squelette::OS_CARTE, &premiers, false);
            if (k < 2) continue;
            squelette::OsCourt o[squelette::OS_CARTE]{};
            const bool neuve = w.pose.size() != size_t(k);
            bool bouge = false;
            for (int i = 0; i < k; i++) {
                if (!q[i].la) continue;
                o[i] = squelette::serrer(q[i], squelette::PAS_OBJET);
                if (neuve) continue;
                for (int j = 0; j < 3 && !bouge; j++) bouge = std::abs(o[i].q[j] - w.pose[size_t(i)].q[j]) > 60 || std::abs(o[i].p[j] - w.pose[size_t(i)].p[j]) > 3;
            }
            if (neuve) { w.pose.assign(o, o + k), w.dite = false, w.calme = 0; continue; }
            w.calme = bouge ? 0 : w.calme + 1;
            if (!bouge) continue;
            if (!w.dite) ecrireRameau(w, w.pose.data(), k);  // d'où elle part
            w.pose.assign(o, o + k), w.dite = true, w.quand = tic;
            ecrireRameau(w, o, k);
        }
    }
    void ecrireRameau(const Verte& w, const squelette::OsCourt* o, int n) {
        const buissons::Rameau t{{w.p[0], w.p[1], w.p[2]}, uint16_t(n)};
        std::vector<uint8_t> d(sizeof t + (size_t(n) + 7) / 8);
        memcpy(d.data(), &t, sizeof t);
        for (int i = 0; i < n; i++) {
            const squelette::OsCourt vide{};
            if (!memcmp(o + i, &vide, sizeof vide)) continue;
            d[sizeof t + size_t(i) / 8] |= uint8_t(1 << (i % 8));
            d.insert(d.end(), reinterpret_cast<const uint8_t*>(o + i), reinterpret_cast<const uint8_t*>(o + i + 1));
        }
        blocBrut(Rameau, d), rameauxDits++;
    }
    std::unordered_map<uint8_t*, Verte> vertes;
    std::vector<decor::Vu> aVoirVertes;
    int buissonsDits = 0;
    bool verte(const decor::Vu& v) { return buissons::debout(v) && fiches.demander(v); }
    void regarderVertes() {
        for (const decor::Vu& v : aVoirVertes) {
            Entite e{};
            if (!fiches.demander(v, &e) || !e) continue;
            const float s = std::clamp(buissons::sante(e), 0.f, 1.f);
            const auto [it, neuve] = vertes.try_emplace(v.e, Verte{{v.p[0], v.p[1], v.p[2]}, 1});
            Verte& w = it->second;
            if (!neuve && decor::carre(w.p, v.p) > 0.3f * 0.3f) w = {{v.p[0], v.p[1], v.p[2]}, 1};  // une autre a pris sa place dans la réserve
            if (std::fabs(s - w.reste) < 0.005f) continue;
            w.reste = s;
            bloc(Buisson, buissons::Bloc{{w.p[0], w.p[1], w.p[2]}, s}), buissonsDits++;
        }
        aVoirVertes.clear();
    }
    void decors(const Vec& centre, bool tout = false) {
        const ULONGLONG m = GetTickCount64();
        const float c[3]{centre.x, centre.y, centre.z};
        constexpr uint32_t PARTS = 4;
        // Tout près du joueur, à chaque passage.
        for (uint8_t* e : pres) {
            auto it = connus.find(e);
            decor::Vu v{};
            if (it != connus.end() && !it->second.suivi && decor::voir(e, v)) entamer(it->second, v, m), regarderBouger(it->second, v);
            else if (it != connus.end() && !it->second.plie && decor::voir(e, v)) regarderPlier(it->second, v);
        }
        std::vector<decor::Vu> neufs;
        if (chercher > 0 && !tout) {  // une voiture vient de perdre un morceau : il est quelque part, et il vole déjà
            chercher--;
            decor::parcourir([&](const decor::Vu& v) { if (std::find(casses.begin(), casses.end(), v.modele) != casses.end() && !connus.count(v.e)) neufs.push_back(v); });
            for (const decor::Vu& v : neufs) prendre(connus[v.e] = connaitre(v), v);
            neufs.clear();
        } else if (!chercher) casses.clear();
        decor::parcourir([&](const decor::Vu& v) {
            const float d = decor::carre(v.p, c);
            if (bris::Masque k; v.identifiant && !v.endormi && d < bris::LOIN * bris::LOIN && bris::lire(v.e, k)) direBris(v, k);
            if (d > (v.peut || v.endormi ? 60 * 60 : 25 * 25)) return;
            if (v.peut && buissons::debout(v) && fiches.dit(v) != 0) aVoirVertes.push_back(v);
            auto it = connus.find(v.e);
            if (it != connus.end() && it->second.modele == v.modele && it->second.identifiant == v.identifiant && decor::carre(it->second.d, v.p) < 10 * 10) {
                entamer(it->second, v, m);
                if (!it->second.suivi) regarderBouger(it->second, v);
                else if (!it->second.plie) regarderPlier(it->second, v);
                memcpy(it->second.d, v.p, 12);
            } else if (!v.endormi) neufs.push_back(v);
        }, tout ? 0 : morceau % PARTS, tout ? 1 : PARTS);
        regarderVertes();
        for (const decor::Vu& v : neufs) {
            Connu& k = connus[v.e] = connaitre(v);
            if (!decor::angles(v.e, k.r)) { connus.erase(v.e); continue; }
            direPorte(k, v);
            k.apparu = !tout && !v.identifiant && decor::carre(v.p, c) < 18 * 18;  // plus loin, on vient peut-être seulement de s'en approcher
            // Un objet qui peut bouger, sans identifiant, apparu en cours de route : un morceau, ou une chose posée par le jeu.
            if (!v.identifiant && v.peut && (k.apparu || !verte(v))) k.morceau = !tout, prendre(k, v);
        }
        if (!tout) morceau++;
        enraciner();
        if (tout || morceau % PARTS == 0) {
            pres.clear();
            for (auto it = connus.begin(); it != connus.end();) {
                Connu& k = it->second;
                decor::Vu v{};
                const float d = decor::carre(k.d, c);
                const bool la = decor::voir(it->first, v) && v.modele == k.modele && v.identifiant == k.identifiant;
                if (d > 80 * 80 || (!la && !k.identifiant)) { it = connus.erase(it); continue; }
                if (la && !k.vuePorte && d < 25 * 25) direPorte(k, v);
                if (d < 20 * 20 && !k.suivi) pres.push_back(it->first);
                // Un original qui s'endort tout près sans qu'aucun morceau ne vienne de lui : il a disparu (une caisse en miettes).
                if (!la || !v.endormi || k.suivi || d > 25 * 25) k.endormi = 0;
                else if (!k.endormi) k.endormi = m;
                else if (m - k.endormi > 500) {
                    k.suivi = true;
                    if (deracines.insert(k.identifiant).second) {
                        decor::BlocOrigine b{0, k.identifiant, {k.p[0], k.p[1], k.p[2]}, {k.r[0], k.r[1], k.r[2]}, float(m - k.endormi) / 1000};
                        bloc(Origine, b), disparus++;
                    }
                }
                ++it;
            }
        }
    }
    int disparus = 0, enracines = 0, portesDites = 0, brisDits = 0;
    std::unordered_map<uint64_t, bris::Masque> brises;  // ceux qui peuvent casser, et ce qui leur manque
    struct Doute { bris::Masque vues; ULONGLONG quand = 0; };
    std::unordered_map<uint64_t, Doute> doutes;
    void direBris(const decor::Vu& v, bris::Masque k) {
        const ULONGLONG m = GetTickCount64();
        ULONGLONG depuis = m;
        if (!k) doutes.erase(v.identifiant);
        if (k && couche_.casse) {
            const auto d = brises.find(v.identifiant);
            const bris::Masque note = d == brises.end() ? bris::Masque{} : d->second;
            k = k.sans(couche_.casse(v.identifiant).sans(note));
            if (d != brises.end()) {  // le lecteur ne sait qu'au passage suivant que c'était une balle du clip
                Doute& q = doutes[v.identifiant];
                const bris::Masque plus = k.sans(note);
                k = k.sans(plus.sans(q.vues));
                if (k.sans(note)) depuis = q.quand;
                q = {plus, m};
            }
        }
        const auto [it, neuf] = brises.try_emplace(v.identifiant, k);
        if (neuf ? !k : it->second == k) return;
        it->second = k;
        bloc(Bris, bris::Bloc{v.identifiant, {v.p[0], v.p[1], v.p[2]}, k, neuf, float(m - depuis) / 1000}), brisDits++;
    }
    /// Une porte : la prise dit comment elle était, ouverte ou fermée. Ce qui la fait bouger ensuite, ses os le disent (regarderPlier).
    void direPorte(Connu& k, const decor::Vu& v) {
        if (k.vuePorte || !v.identifiant || !v.peut || v.endormi || couche_.garde) return;
        squelette::Os o[squelette::OS_CARTE];
        int premiers = 0;
        const int n = squelette::lireDeLaCarte(v.e, o, squelette::OS_CARTE, &premiers, true);
        if (n < 2) return;  // pas encore de squelette
        k.vuePorte = true;
        float b[2];
        if (portes::battant(o, n, b)) bloc(Porte, portes::Bloc{v.identifiant, portes::angle(o)}), portesDites++;
    }
    static Connu connaitre(const decor::Vu& v) {
        Connu k{v.modele, v.identifiant};
        k.entame = v.entame;
        memcpy(k.p, v.p, 12), memcpy(k.d, v.p, 12), memcpy(k.axes, v.axes, 24), memset(k.r, 0, 12);
        aPlie(k, v);
        return k;
    }
    // ---- les morceaux arrachés aux voitures
    // Le jeu en fait un objet du modèle de la voiture, avec tous ses os, dont il ne montre que ceux du morceau ; son repère est celui qu'avait la voiture
    // au moment où il s'en est détaché, et le suit d'un bloc. La prise dit de quelle voiture il vient et quels os il montre : la relecture n'a rien à
    // créer, la voiture rejouée a encore toutes ses pièces.
    struct Arrache { uint32_t id, voiture; Entite e; ULONGLONG quand, vu = 0; std::vector<tole::OsMorceau> os; };
    std::vector<Arrache> arraches;
    std::vector<uint64_t> casses;     // les modèles des voitures qui viennent de perdre quelque chose
    int chercher = 0, morceaux = 0;   // encore combien de passages à chercher partout ; combien ont retrouvé leur voiture
    size_t ia = 0;
    void rattacher() {
        const ULONGLONG m = GetTickCount64();
        std::erase_if(arraches, [&](const Arrache& a) { const auto it = suivis.find(cle(a.e)); return it == suivis.end() || it->second.id != a.id; });
        if (arraches.empty()) return;
        static std::vector<tole::OsMorceau> lus(squelette::MAX_OS);
        ia++;
        for (size_t i = 0; i < arraches.size(); i++) {
            Arrache& a = arraches[i];
            // Tant qu'il n'a pas sa voiture : souvent au début, puis de temps en temps. Ensuite, chacun son tour : il peut lui-même en perdre un bout.
            const size_t tour = std::min<size_t>(arraches.size(), 4);
            if (a.voiture ? ia % tour != i % tour : m - a.quand > 3000 && m - a.vu < 1500) continue;
            a.vu = m;
            const int n = tole::osDuMorceau(a.e, lus.data(), int(lus.size()));
            if (!n || (a.voiture && a.os.size() == size_t(n) && std::equal(a.os.begin(), a.os.end(), lus.begin(), [](const auto& x, const auto& y) { return x.os == y.os && x.marque == y.marque && !tole::plie(x.c, y.c); }))) continue;
            if (!a.voiture) a.voiture = saVoiture(a, lus.data(), n), morceaux += a.voiture != 0;
            if (!a.voiture) continue;
            a.os.assign(lus.begin(), lus.begin() + n);
            std::vector<uint8_t> d(8 + size_t(n) * sizeof lus[0]);
            memcpy(d.data(), &a.id, 4), memcpy(d.data() + 4, &a.voiture, 4), memcpy(d.data() + 8, lus.data(), size_t(n) * sizeof lus[0]);
            blocBrut(Morceau, d);
        }
    }
    /// La plus proche des voitures du même modèle à qui tous ces os manquent, sans qu'un autre morceau les ait déjà.
    uint32_t saVoiture(const Arrache& a, const tole::OsMorceau* o, int n) const {
        const auto moi_ = suivis.find(cle(a.e));
        const uint64_t modele = tole::modele(a.e);
        float mieux = 150 * 150;
        uint32_t id = 0;
        for (const auto& [k, s] : suivis) {
            if (s.genre != Voiture || moi_ == suivis.end()) continue;
            const float d = distance2(s.p, moi_->second.p);
            if (d >= mieux || tole::modele(s.e) != modele || !tole::manquent(s.e, o, n)) continue;
            if (std::any_of(arraches.begin(), arraches.end(), [&](const Arrache& x) { return x.voiture == s.id && std::any_of(x.os.begin(), x.os.end(), [&](const auto& y) { return y.os == o[0].os; }); })) continue;
            mieux = d, id = s.id;
        }
        return id;
    }
    /// Les os dont le verre est cassé : tous à la première lecture, puis quand l'un change.
    void garderEclats(Suivi& s) {
        uint8_t m[squelette::MAX_OS / 8]{};
        const size_t n = (size_t(tole::marques(s.e, m)) + 7) / 8;
        if (!n || (s.eclats.size() == n && !memcmp(s.eclats.data(), m, n))) return;
        s.eclats.assign(m, m + n);
        std::vector<uint8_t> d(4 + n);
        memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, m, n);
        blocBrut(Eclats, d);
    }

    static void entamer(Connu& k, const decor::Vu& v, ULONGLONG m) {
        if (v.entame && !k.entame) k.casse = m;
        k.entame = v.entame;
    }
    /// Ses os ont-ils bougé ? La première fois qu'il en a, ils sont seulement retenus.
    static bool aPlie(Connu& k, const decor::Vu& v) {
        if (!v.identifiant || v.endormi || k.premiers < 0) return false;
        squelette::Os q[squelette::OS_CARTE];
        int premiers = 0;
        const int n = squelette::lireDeLaCarte(v.e, q, squelette::OS_CARTE, &premiers, false);
        if (n < 2) return false;
        if (k.droit.size() != size_t(n)) return k.droit.assign(q, q + n), k.premiers = premiers, false;
        return squelette::ecart(q, k.droit.data(), n) > 0.02f;
    }
    void regarderBouger(Connu& k, const decor::Vu& v) {
        if (v.endormi || v.modele != k.modele || v.identifiant != k.identifiant || (!aPlie(k, v) && !decor::bouge(k.p, k.axes, v))) return;
        memcpy(k.d, v.p, 12);
        if (decor::carre(k.p, v.p) < 0.3f * 0.3f && verte(v)) return;  // une plante plie et perd ses branches sur place : regarderVertes le dit
        prendre(k, v);
    }
    /// Un objet entre dans la prise.
    void prendre(Connu& k, const decor::Vu& v) {
        k.suivi = true;
        const Entite e = decor::numero(v.e);
        if (!e || suivis.size() >= 1500) { k.suivi = false, manques++; return; }  // pas cette fois : on y revient au passage suivant, au lieu de l'oublier pour de bon
        if ((couche_.garde && !couche_.garde(e, Objet, true))) return;
        auto it = suivis.find(cle(e));
        if (it != suivis.end()) aEnraciner.push_back({it->second.id, e, GetTickCount64()});
        else apparaitre(e, Objet, Vec{v.p[0], v.p[1], v.p[2], 0});
        regarderPlier(k, v);
    }
    /// Un objet déjà suivi (un détritus que les voitures poussent, un panneau) : ses os comptent dès qu'ils bougent, pas avant.
    void regarderPlier(Connu& k, const decor::Vu& v) {
        if (v.modele != k.modele || v.identifiant != k.identifiant || !aPlie(k, v) || k.droit.size() > os.size()) return;
        const Entite e = decor::numero(v.e);
        const auto it = e ? suivis.find(cle(e)) : suivis.end();
        if (it == suivis.end()) return;
        k.plie = true;
        if (it->second.plie) return;
        // Ses os d'abord comme ils étaient, puis à chaque image comme ils sont.
        it->second.plie = true, plies++;
        std::copy(k.droit.begin(), k.droit.end(), os.begin());
        ecrirePose(it->second, int(k.droit.size()), k.premiers, 1);
    }
    int plies = 0, detaches_ = 0;
    long manques = 0;  // objets qui bougent et que le jeu n'a pas voulu nommer
    /// Le morceau V que le jeu vient de détacher d'un objet dont les os sont gardés : la relecture n'a rien à créer, l'objet qu'elle montre est entier.
    bool detacher(uint32_t id, const decor::Vu& v) {
        squelette::OsDonne q[squelette::OS_CARTE], w[squelette::OS_CARTE];
        const Suivi* mieux = nullptr;
        int n = 0;
        float d = 4;
        for (auto& [x, o] : connus) {
            if (!o.suivi || !o.identifiant || o.modele != v.modele || o.droit.empty() || decor::carre(o.p, v.p) > 80 * 80) continue;
            float l = 0;
            const int m = squelette::donnes(x, v.e, w, &l);
            if (!m || l >= d) continue;
            const Entite e = decor::numero(x);
            const auto it = e ? suivis.find(cle(e)) : suivis.end();
            if (it == suivis.end() || !it->second.plie) continue;
            mieux = &it->second, n = m, d = l, std::copy(w, w + m, q);
        }
        if (!mieux) return false;
        std::vector<uint8_t> o(8 + size_t(n) * sizeof(tole::OsMorceau));
        memcpy(o.data(), &id, 4), memcpy(o.data() + 4, &mieux->id, 4);
        for (int i = 0; i < n; i++) {
            const tole::OsMorceau m{q[i].os, 0, squelette::serrer(q[i].la)};
            memcpy(o.data() + 8 + size_t(i) * sizeof m, &m, sizeof m);
        }
        blocBrut(Morceau, o), detaches_++;
        return true;
    }
    /// Le véhicule où cet objet est rangé, ou dont il vient de tomber ; 0 : il est à la rue. Les gobelets et les mallettes ont un identifiant, comme ceux de la rue.
    uint32_t hoteDe(const Entite& e, const decor::Vu& v) {
        if (vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e))
            if (const Entite q = vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e))
                if (const auto it = suivis.find(cle(q)); it != suivis.end() && it->second.genre == Voiture) return it->second.id;
        uint32_t qui = 0;
        float mieux = 1e9f;
        for (const auto& [k, s] : suivis) {
            if (s.genre != Voiture || !s.place) continue;
            const Vec o{v.p[0], v.p[1], v.p[2], 0};
            const float x = o.x - s.p.x, y = o.y - s.p.y, z = o.z - s.p.z, d = x * x + y * y + z * z;
            if (d > 9 * 9 || d >= mieux) continue;
            alignas(16) float a[4]{}, b[4]{};
            vh::appel(jeu::GET_MODEL_DIMENSIONS, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, s.e), static_cast<void*>(a), static_cast<void*>(b));
            Vec q, u;
            lecture::dedans(s.p, s.r, o, {}, q, u);
            if (q.x > a[0] + 0.1f && q.x < b[0] - 0.1f && q.y > a[1] + 0.05f && q.y < b[1] - 0.3f && q.z > a[2] + 0.35f && q.z < b[2] + 0.5f) mieux = d, qui = s.id;
        }
        return qui;
    }
    void enraciner() {
        std::vector<Nouveau> reste;
        for (auto& [id, e, quand] : aEnraciner) {
            decor::Vu v{};
            if (!decor::fiche(e, v)) continue;
            auto it = connus.find(v.e);
            const Connu* k = it != connus.end() && it->second.modele == v.modele && it->second.identifiant == v.identifiant ? &it->second : nullptr;
            float depuis = 0;
            if (!k && !v.identifiant) continue;  // tenu par quelqu'un, ou loin : la prise le montre où elle le voit
            if (k && k->morceau) {
                if (detacher(id, v)) continue;
                // Un morceau : le premier original du même modèle cassé sous nos yeux qui n'a pas encore donné le sien. Dans une rangée de
                // poteaux, le plus proche était souvent le suivant, encore debout. Sinon le plus proche de ceux qui sont défaits.
                k = nullptr;
                const ULONGLONG m = GetTickCount64();
                float mieux = 8 * 8;
                ULONGLONG premier = ~0ull;
                for (auto& [x, o] : connus) {
                    if (!o.identifiant || o.modele != v.modele || partages.count(o.identifiant)) continue;
                    const float d = decor::carre(o.p, v.p);
                    if (o.casse && m - o.casse < 3000 && d < 80 * 80) { if (o.casse < premier) premier = o.casse, k = &o; continue; }
                    decor::Vu w{};
                    if (premier == ~0ull && d < mieux && !deracines.count(o.identifiant) && decor::voir(x, w) && (w.endormi || w.entame)) mieux = d, k = &o;
                }
                if (!k) { if (m - quand < 1500) reste.push_back({id, e, quand}); continue; }  // le pied est parfois marqué cassé juste après
                partages.insert(k->identifiant);
                if (premier != ~0ull) depuis = std::max(0.001f, float(m - premier) / 1000);
            }
            if (k && k->apparu && !k->morceau) continue;  // il n'était nulle part avant
            decor::BlocOrigine b{id, v.identifiant, {v.p[0], v.p[1], v.p[2]}, {}, depuis};
            if (k) b.identifiant = k->identifiant, memcpy(b.p, k->p, 12), memcpy(b.r, k->r, 12);
            else if (!decor::angles(v.e, b.r)) continue;
            const uint32_t hote = b.identifiant ? hoteDe(e, v) : 0;
            uint8_t o[sizeof b + 4];
            memcpy(o, &b, sizeof b), memcpy(o + sizeof b, &hote, 4);
            blocBrut(Origine, std::vector<uint8_t>(o, o + sizeof o)), enracines++;
            if (b.identifiant) deracines.insert(b.identifiant);
        }
        aEnraciner = std::move(reste);
    }

    /// Les pièces du véhicule (tout ce qui fait son allure est une pièce, la peinture aussi) et sa plaque.
    void garderPieces(Suivi& s) {
        uint32_t p[256];
        const int n = vh::getVehicleParts ? std::min(vh::getVehicleParts(s.e, p, 256), 256) : 0;
        char plaque[16]{};
        listes::plaque(s.e, plaque), aspect::apprendre(s.e);
        std::vector<uint8_t> d(20);
        memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, plaque, 16);
        if (n > 0) d.insert(d.end(), reinterpret_cast<uint8_t*>(p), reinterpret_cast<uint8_t*>(p + n));
        blocBrut(Pieces, d);
        s.aspectDe.noter({p, p + std::max(n, 0)}, plaque), s.decritA = s.aspectVu = GetTickCount64();
#pragma pack(push, 1)
        struct { uint32_t id, version; } v{s.id, version::lire(s.e)};
#pragma pack(pop)
        if (v.version) bloc(Version, v);
#pragma pack(push, 1)
        struct { uint32_t id; uint16_t graine; } g{s.id, 0};
#pragma pack(pop)
        if (const int x = graine::lire(s.e); x >= 0) g.graine = uint16_t(x), bloc(Graine, g);
    }
    void garderAspect(Suivi& s, double t) {
        uint32_t p[256];
        const int n = vh::getVehicleParts ? std::min(vh::getVehicleParts(s.e, p, 256), 256) : 0;
        if (n <= 0) return;
        char plaque[16]{};
        listes::plaque(s.e, plaque), aspect::apprendre(s.e);
        if (!s.aspectDe.relire({p, p + n}, plaque, t)) return;
        const float de = float(s.aspectDe.vuesDe);
        std::vector<uint8_t> d(24 + s.aspectDe.gardees.size() * 4);
        memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, &de, 4), memcpy(d.data() + 8, s.aspectDe.plaque, 16), memcpy(d.data() + 24, s.aspectDe.gardees.data(), s.aspectDe.gardees.size() * 4);
        blocBrut(Aspect, d);
    }

    /// Le jeu ne garde qu'une dizaine de tenues : elles vont au joueur, puis aux premiers servis (les plus proches).
    bool tenuesPleines = false;
    std::vector<allure::Piece> vetu, vetuVu;  // ce que porte le joueur : tel que gardé en dernier, et au passage d'avant
    uint32_t vetuDe = 0;
    void garderTenue(Suivi& s) {
        std::vector<uint8_t> d(8);
        const bool joueur = s.e == moi;
        // Presque tous portent une tenue toute faite du jeu : son nom suffit à la leur rendre d'un bloc, même après un redémarrage. Les garder toutes remplissait
        // les 130 places du jeu en deux enregistrements ; plus rien ne se regroupait, et des policiers perdaient leur propre visage.
        allure::Cle nom{};
        const bool toute = allure::liste(s.e, &nom, 1) == 1 && nom.k[8] != 3;
        const bool garder = vh::outfitSave && (joueur || (!toute && !tenuesPleines));
        uint32_t t = garder ? vh::outfitSave(s.e) : 0;
        if (garder && !t) tenuesPleines = true;
        if (t) tenues.push_back(t), s.tenue = t;
        memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, &t, 4);
        if (vh::pedWorn) {
            VhPiece p[96];
            int n = vh::pedWorn(s.e, p, 96);
            if (n > 96) n = 96;
            for (int i = 0; i < n; i++) d.insert(d.end(), reinterpret_cast<uint8_t*>(&p[i]), reinterpret_cast<uint8_t*>(&p[i]) + 8);
        }
        blocBrut(Tenue, d);
        // La même chose sans dépendre de la mémoire du jeu : l'article et le lot de chaque pièce, cheveux, ongles et maquillage compris.
        if (const auto p = allure::pieces(s.e); !p.empty()) {
            garderAllure(s, AllurePieces, p.data(), p.size() * sizeof p[0]);
            if (joueur) vetu = p, vetuDe = s.id;
        }
        if (toute) garderAllure(s, AllureNom, nom.k, 4);
        if (joueur && vh::pedBody) {
            VhCorps c[128];
            if (const int n = vh::pedBody(s.e, c, 128); n > 0) garderAllure(s, AllureCorps, c, size_t(std::min(n, 128)) * sizeof c[0]);
        }
    }
    void garderAllure(const Suivi& s, uint8_t quoi, const void* o, size_t n) {
        if (n > 65000) return;
        std::vector<uint8_t> d(5 + n);
        memcpy(d.data(), &s.id, 4), d[4] = quoi;
        if (n) memcpy(d.data() + 5, o, n);
        blocBrut(Allure, d);
    }
    /// Sa saleté, sa sueur, l'eau, ses taches de sang et ses plaies : quand elles changent. Le joueur à chaque passage, les autres avec leur état.
    void garderPeau(Suivi& s, ULONGLONG maintenant) {
        const uint64_t signe = allure::signeTaches(s.e);
        if (signe != s.taches || (!s.tachesLues && signe)) {
            const allure::Taches t = allure::taches(s.e, &s.taches);
            garderAllure(s, AllureTaches, t.data(), t.size());
        }
        s.tachesLues = true, s.taches = signe;
        if (maintenant - s.allureVue < 200) return;
        s.allureVue = maintenant;
        if (allure::Crasse c; allure::lireCrasse(s.e, c) && (!s.crasseLue || c.loin(s.crasse))) s.crasse = c, s.crasseLue = true, garderAllure(s, AllureCrasse, &c, sizeof c);
    }

    void bouger(Suivi& s, bool forcer) {
        Vec p, r;
        if (!place::lire(s.e, p, r)) return;  // plus dans le jeu : le prochain balayage le dira
        auto ecart = [](float a, float b, float e) { return std::fabs(a - b) > e; };
        bool rot = ecart(r.x, s.r.x, 4e-4f) || ecart(r.y, s.r.y, 4e-4f) || ecart(r.z, s.r.z, 4e-4f);
        if (!forcer && s.place && !rot && distance2(p, s.p) < 1e-6f) return void(s.immobile++);
        s.p = p, s.r = r, s.place = true, s.immobile = 0;
#pragma pack(push, 1)
        struct { uint32_t id; float x, y, z, rx, ry, rz; } d{s.id, p.x, p.y, p.z, r.x, r.y, r.z};
#pragma pack(pop)
        bloc(Position, d);
    }

    /// La pose, os par os : entière toutes les deux secondes, sinon seulement ce qui a changé.
    std::vector<squelette::Os> os = std::vector<squelette::Os>(squelette::MAX_OS);
    uint64_t poses = 0;
    void garderPose(Suivi& s, int finesse) {
        int premiers = 0;
        if (const int n = squelette::lire(s.e, os.data(), int(os.size()), &premiers)) ecrirePose(s, n, premiers, finesse);
    }
    void ecrirePose(Suivi& s, int n, int premiers, int finesse) {
        const float fin = s.genre == Objet ? squelette::PAS_OBJET : squelette::PAS_OS;
        uint64_t a[squelette::MAX_PARTIES];
        const int na = squelette::adresses(s.e, a);
        const bool autre = s.adresses.size() != size_t(na) || memcmp(s.adresses.data(), a, size_t(na) * 8);
        if (autre) s.adresses.assign(a, a + na), garderParties(s);
        if (autre) s.pose.clear();  // d'autres os : la suivante est entière
        const bool entiere = s.pose.size() != size_t(n) || tic - s.poseCle >= 60 + s.id % 20;
        if (s.pose.size() != size_t(n)) s.pose.assign(n, {}), s.poseLa.assign(n, 0);
        if (entiere) s.poseCle = tic;
        std::vector<uint8_t> d(9 + (size_t(n) + 7) / 8);
        const uint16_t nn = uint16_t(n), np = uint16_t(premiers);
        memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, &nn, 2), memcpy(d.data() + 6, &np, 2), d[8] = entiere;
        bool bouge = false;
        for (int i = 0; i < n; i++) {
            if (!os[i].la) continue;
            const squelette::OsCourt c = squelette::serrer(os[i], fin);
            bool change = !s.poseLa[i];
            for (int j = 0; j < 3 && !change; j++) change = std::abs(c.q[j] - s.pose[i].q[j]) > 12 * finesse || std::abs(c.p[j] - s.pose[i].p[j]) > 2 * finesse;
            bouge |= change;
            if (!change && !entiere) continue;
            s.pose[i] = c, s.poseLa[i] = 1;
            d[9 + size_t(i) / 8] |= uint8_t(1 << (i % 8));
            d.insert(d.end(), reinterpret_cast<const uint8_t*>(&c), reinterpret_cast<const uint8_t*>(&c) + sizeof c);
        }
        s.calme = bouge ? 0 : s.calme + 1;
        blocBrut(Pose, d), poses++;  // même vide : la relecture sait alors que rien n'a bougé
    }

    /// Son visage : les commandes qui plient ses lèvres, ses joues, ses paupières (face.h). Entier toutes les deux secondes, sinon ce qui a changé.
    uint64_t mines = 0;
    void garderVisage(Suivi& s) {
        float v[visage::MAX];
        const visage::Gabarit* g = nullptr;
        const int n = visage::lire(squelette::deGarde(s.e), v, g);
        if (!n) {  // trop loin : le jeu ne le calcule plus
            if (!s.gabarit) return;
            std::vector<uint8_t> d(5);
            memcpy(d.data(), &s.id, 4), d[4] = 2, s.gabarit = nullptr;
            return blocBrut(Visage, d);
        }
        const bool entier = s.gabarit != g || tic - s.mineCle >= 60 + s.id % 20;
        if (s.gabarit != g) {
            std::vector<uint8_t> d(4 + size_t(n) * 4);
            memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, g->cle, size_t(n) * 4);
            blocBrut(NomsVisage, d), s.gabarit = g, s.mine.assign(size_t(n), visage::RIEN16);
        }
        if (entier) s.mineCle = tic;
        std::vector<uint8_t> d(5 + size_t(n + 7) / 8);
        memcpy(d.data(), &s.id, 4), d[4] = entier;
        for (int i = 0; i < n; i++) {
            const int16_t x = visage::serrer(v[i]);
            int16_t& a = s.mine[size_t(i)];
            if (!entier && (x == a || (x != visage::RIEN16 && a != visage::RIEN16 && std::abs(x - a) < 16))) continue;
            a = x, d[5 + size_t(i) / 8] |= uint8_t(1 << (i % 8));
            d.insert(d.end(), reinterpret_cast<const uint8_t*>(&x), reinterpret_cast<const uint8_t*>(&x) + 2);
        }
        blocBrut(Visage, d), mines++;
    }

    void garderParties(Suivi& s) {
        squelette::Partie q[squelette::MAX_PARTIES];
        const int n = squelette::parties(s.e, q);
        std::vector<uint8_t> d(4);
        memcpy(d.data(), &s.id, 4);
        for (int i = 0; i < n; i++) {
            uint8_t o[14];
            memcpy(o, &q[i].adresse, 8), memcpy(o + 8, &q[i].marque, 4), memcpy(o + 12, &q[i].os, 2);
            d.insert(d.end(), o, o + 14);
        }
        blocBrut(Parties, d);
    }

    /// Les bosses : tout la première fois et toutes les dix secondes, sinon les points qui ont bougé de plus d'un millimètre.
    std::vector<tole::Point> points = std::vector<tole::Point>(tole::MAX_POINTS);
    std::vector<uint8_t> parties_ = std::vector<uint8_t>(tole::MAX_OS);
    uint64_t toles = 0;
    void garderTole(Suivi& s) {
        const uint8_t* t = tole::de(s.e);
        int os_ = 0;
        const int n = t ? tole::lire(t, points.data(), parties_.data(), &os_) : 0;
        if (!n) {
            if (t || s.tole.empty()) return;
            // Réparée : le jeu lui a retiré sa tôle déformée. Zéro point, c'est la voiture neuve.
            s.tole.clear(), s.partis.clear();
            std::vector<uint8_t> d(9);
            memcpy(d.data(), &s.id, 4), d[8] = 1;
            blocBrut(Tole, d), toles++;
            return;
        }
        const bool entiere = s.tole.size() != size_t(n) || s.partis.size() != size_t(os_) || tic - s.toleCle >= 500 + s.id % 60;
        bool change = entiere || memcmp(s.partis.data(), parties_.data(), size_t(os_));
        const size_t bits = 9 + (size_t(os_) + 7) / 8;
        std::vector<uint8_t> d(bits + (size_t(n) + 7) / 8);
        if (entiere) s.tole.assign(size_t(n), {}), s.toleCle = tic;
        for (int i = 0; i < n; i++) {
            const int16_t *a = points[size_t(i)].p, *b = s.tole[size_t(i)].p;
            if (!entiere && std::abs(a[0] - b[0]) <= 2 && std::abs(a[1] - b[1]) <= 2 && std::abs(a[2] - b[2]) <= 2) continue;
            change = true, s.tole[size_t(i)] = points[size_t(i)];
            d[bits + size_t(i) / 8] |= uint8_t(1 << (i % 8));
            d.insert(d.end(), reinterpret_cast<const uint8_t*>(a), reinterpret_cast<const uint8_t*>(a) + 6);
        }
        if (!change) return;
        if (s.partis.size() == size_t(os_))
            for (int i = 0; i < os_; i++)
                if (parties_[size_t(i)] && !s.partis[size_t(i)]) { casses.push_back(tole::modele(s.e)), chercher = 12; break; }
        s.partis.assign(parties_.begin(), parties_.begin() + os_);
        const uint16_t nn = uint16_t(n), no = uint16_t(os_);
        memcpy(d.data(), &s.id, 4), memcpy(d.data() + 4, &nn, 2), memcpy(d.data() + 6, &no, 2), d[8] = entiere;
        for (int i = 0; i < os_; i++) if (s.partis[size_t(i)]) d[9 + size_t(i) / 8] |= uint8_t(1 << (i % 8));
        blocBrut(Tole, d), toles++;
    }

    /// L'ouverture de chaque portière. La pose ne suffit pas : sur une voiture déjà cabossée, le jeu place le panneau lui-même.
    void garderPortes(Suivi& s) {
#pragma pack(push, 1)
        struct { uint32_t id; uint8_t p[8]; } d{s.id, {}};
#pragma pack(pop)
        bool change = !s.portesLues;
        for (int i = 0; i < 8; i++) {
            const float r = i < 6 ? vh::appel<float>(jeu::GET_VEHICLE_DOOR_RATIO, s.e, i) : 0;
            d.p[i] = uint8_t(!(r > 0) ? 0 : r > 1 ? 200 : std::lround(r * 200));
            change |= d.p[i] != s.portes[i];
        }
        if (!change) return;
        s.portesLues = true, memcpy(s.portes, d.p, 8);
        bloc(Portes, d);
    }

    /// Vrai quand elle vient de changer : un choc, une balle, une explosion.
    bool garderUsure(Suivi& s) {
        rayures::Usure x;
        if (!rayures::lireUsure(s.e, x) || (s.usureLue && !x.loin(s.usure, 0.01f))) return false;
        s.usure = x, s.usureLue = true;
#pragma pack(push, 1)
        struct { uint32_t id; rayures::Usure v; } d{s.id, x};
#pragma pack(pop)
        bloc(Usure, d);
        return true;
    }
    /// Ses vitres : les coups qu'elles ont reçus, dès avant l'enregistrement, puis lesquelles sont baissées, touchées ou parties. Vrai quand ça change.
    bool garderVitres(Suivi& s) {
        if (vitres::g_etat != 1) return false;
        bool change = false;
        if (const uint32_t qui = rayures::numero(s.e)) {
            const uint32_t avant = s.serieChocs;
            vitres::nouveaux(qui, s.serieChocs, s.chocsFaits, chocs);
            if (avant && avant != s.serieChocs) blocBrut(Choc, choc(s.id, 2, nullptr, 0));  // réparée : ses anciens coups ne comptent plus
            for (const vitres::Coup& c : chocs) blocBrut(Choc, choc(s.id, c.genre, c.o, c.taille())), change = true;
        }
        if (vitres::Etat x; vitres::etat(s.e, x) && (!s.vitrageLu || !(x == s.vitrage))) {
            s.vitrage = x, s.vitrageLu = change = true;
            bloc(Vitrage, vitres::BlocEtat{s.id, x});
        }
        return change;
    }
    std::vector<vitres::Coup> chocs;
    static std::vector<uint8_t> choc(uint32_t id, uint8_t genre, const uint8_t* o, size_t n) {
        std::vector<uint8_t> d(5 + n);
        memcpy(d.data(), &id, 4), d[4] = genre;
        if (n) memcpy(d.data() + 5, o, n);
        return d;
    }
    void etatVoiture(Suivi& s) {
        garderUsure(s), garderVitres(s);
        if (rayures::Salete x; rayures::lireSalete(s.e, x) && (!s.saleteLue || x.loin(s.salete, 0.01f))) {
            s.salete = x, s.saleteLue = true;
#pragma pack(push, 1)
            struct { uint32_t id; float v[3]; } d{s.id, {x.v[0], x.v[1], x.v[2]}};
#pragma pack(pop)
            bloc(Salete, d);
        }
        const EtatVoiture v = etatDuVehicule(s.e);
        if (v == s.v) return;
        s.v = v;
#pragma pack(push, 1)
        struct { uint32_t id; EtatVoiture v; } d{s.id, v};
#pragma pack(pop)
        bloc(Vehicule, d);
    }

    /// Qui est dans ce véhicule, place par place.
    void placesDe(Suivi& s) {
        auto& occ = occupants[s.id];
        for (uint64_t k : occ)
            if (auto it = places.find(k); it != places.end() && it->second.first == s.id) places.erase(it);
        occ.clear();
        int n = vh::appel<int>(jeu::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS, s.e);
        for (int p = -1; p < n && p < 15; p++) {
            Entite q = vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, s.e, p);
            if (q) places[cle(q)] = {s.id, int8_t(p)}, occ.push_back(cle(q));
        }
    }

    /// Monter ou descendre se voit tout de suite, sans attendre le tour du véhicule.
    void monter(Suivi& s, uint64_t k) {
        const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, s.e, false);
        auto la = places.find(k);
        const uint32_t avant = la == places.end() ? 0 : la->second.first;
        auto it = v ? suivis.find(cle(v)) : suivis.end();
        if (v && it == suivis.end()) {  // son véhicule n'est pas encore suivi : tout de suite, sinon il serait assis dans le vide
            Vec p, r;
            if (place::lire(v, p, r) && distance2(p, s.p) < 60 * 60) apparaitre(v, Voiture, p), tourVoitures.push_back(cle(v)), it = suivis.find(cle(v));
        }
        if (it != suivis.end() && it->second.id != avant) placesDe(it->second);
        else if (avant && it == suivis.end())
            for (uint64_t c : tourVoitures)
                if (auto q = suivis.find(c); q != suivis.end() && q->second.id == avant) { placesDe(q->second); break; }
    }
    /// Les pièces de l'arme en main (weapon_parts.h), une fois pour chaque objet et chaque nom : le jeu nomme parfois déjà l'arme suivante. Il ne les dit pas
    /// toujours du premier coup.
    struct Monte { int essais = 0; ULONGLONG a = 0; bool dite = false; };
    std::unordered_map<uint64_t, Monte> montures;
    void monturesDe(const Suivi& s, uint32_t objet, uint32_t arme) {
        if (!objet) return;
        Monte& n = montures[uint64_t(objet) << 32 | arme];
        const ULONGLONG m = GetTickCount64();
        if (n.dite || n.essais >= 20 || m - n.a < 100) return;
        n.a = m, n.essais++;
        const std::vector<monture::Piece> l = monture::lire(s.e, arme);
        if (l.empty()) return;
        n.dite = true;
        std::vector<uint32_t> d{objet, arme};
        for (const monture::Piece& p : l) d.push_back(p.ou), d.push_back(p.quoi);
        blocOctets(Monture, d.data(), d.size() * 4);
    }
    /// L'arme qu'il tient : son nom, et quel objet de la prise c'est. Sans le nom, on ne pourrait la refaire qu'en ébauche.
    /// Dit à chaque changement, retours compris, et quand il n'a rien en main (objet 0), dès le premier regard : sans ça, la relecture ne savait pas laquelle de ses
    /// armes il tenait, ni s'il la tenait déjà avant qu'on le regarde.
    std::unordered_map<uint32_t, std::pair<uint32_t, uint32_t>> armes;  // porteur -> l'objet et l'arme déjà dits
    void armeDe(const Suivi& s) {
        const uint32_t arme = vh::appel<uint32_t>(jeu::GET_PED_CURRENT_HELD_WEAPON, s.e);
        const auto o = arme ? suivis.find(cle(vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, s.e, 0))) : suivis.end();
        const struct { uint32_t objet, porteur, arme; } d{o == suivis.end() || o->second.genre != Objet ? 0 : o->second.id, s.id, arme};
        monturesDe(s, d.objet, arme);
        const auto deja = armes.find(s.id);
        if (deja != armes.end() && deja->second == std::pair{d.objet, arme}) return;
        armes[s.id] = {d.objet, arme};
        bloc(Arme, d);
    }

    /// Les coups de feu tirés depuis le passage d'avant : qui, vers où, et ce que la balle a touché.
    std::vector<tirs::Tir> coups;
    std::unordered_set<uint32_t> tiraient;  // sans l'écoute : ceux qui tiraient déjà au passage d'avant
    long tires = 0;
    void garderTirs() {
        auto garder = [&](Suivi& s, const tirs::Tir& t) {
            tirs::BlocTir b{s.id, vh::appel<uint32_t>(jeu::GET_PED_CURRENT_HELD_WEAPON, s.e), t.genre};
            memcpy(b.a, t.a, 12), memcpy(b.b, t.b, 12), memcpy(b.impact, t.b, 12), b.touche = 0;
            if (!b.arme || tires >= 20000) return;
            const float d[3]{t.b[0] - t.a[0], t.b[1] - t.a[1], t.b[2] - t.a[2]}, l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (l < 0.01f) return;
            const float k = tirs::PORTEE / l;  // la balle continue après le point visé
            Vec ou;
            Entite quoi;
            if (tirs::toucher({t.a[0], t.a[1], t.a[2]}, {t.a[0] + d[0] * k, t.a[1] + d[1] * k, t.a[2] + d[2] * k}, s.e, ou, quoi)) {
                memcpy(b.impact, &ou, 12);
                if (auto it = quoi ? suivis.find(cle(quoi)) : suivis.end(); it != suivis.end()) b.touche = it->second.id;
            }
            armeDe(s);
            bloc(Tir, b), tires++;
        };
        if (tirs::g_crochet > 0) {
            tirs::recolter(coups);
            if (coups.empty() || !place::g_resoudre) return;
            for (auto& [k, s] : suivis)
                if (s.genre == Ped)
                    if (const uint8_t* e = place::g_resoudre(&s.e))
                        for (const tirs::Tir& t : coups) if (t.qui == e) garder(s, t);
            return;
        }
        // La fonction du jeu introuvable (une mise à jour) : ceux qu'il dit en train de tirer, dans l'axe de la caméra ou du personnage.
        for (uint64_t k : tourPeds) {
            const auto it = suivis.find(k);
            if (it == suivis.end()) continue;
            Suivi& s = it->second;
            if (!vh::appel<bool>(jeu::IS_PED_SHOOTING, s.e)) { tiraient.erase(s.id); continue; }
            if (!tiraient.insert(s.id).second) continue;
            tirs::Tir t{nullptr, tirs::BALLE};
            const bool joueur = s.e == moi;
            const Vec o = joueur ? direct::vuePlace.operator()<Vec>() : s.p, r = joueur ? direct::vueRotation.operator()<Vec>(2) : s.r;
            const float a[3]{s.p.x, s.p.y, s.p.z + 0.5f}, v[3]{-std::sin(r.z) * std::cos(r.x), std::cos(r.z) * std::cos(r.x), std::sin(r.x)}, c[3]{o.x, o.y, joueur ? o.z : a[2]};
            for (int j = 0; j < 3; j++) t.a[j] = a[j], t.b[j] = c[j] + 50 * v[j];
            garder(s, t);
        }
    }

    void etatPed(Suivi& s, uint64_t k) {
        monter(s, k);
        armeDe(s);
        EtatPed q;
        q.vie = vh::appel<int>(jeu::GET_ENTITY_HEALTH, s.e);
        q.mort = vh::appel<bool>(jeu::IS_PED_DEAD_OR_DYING, s.e, true);
        q.sol = vh::appel<bool>(jeu::IS_PED_RAGDOLL, s.e);
        if (auto it = places.find(k); it != places.end()) q.voiture = it->second.first, q.place = it->second.second;
        if (q == s.q) return;
        s.q = q;
#pragma pack(push, 1)
        struct { uint32_t id; EtatPed q; } d{s.id, q};
#pragma pack(pop)
        bloc(Personne, d);
    }

    /// Qui est là, deux fois par seconde : la liste du jeu (sans fonction du jeu, donc rapide) et les départs. Les
    /// nouveaux venus sont situés ensuite, quelques-uns par image (situer).
    void balayer(const Vec& centre) {
        passe++;
        const ULONGLONG maintenant = GetTickCount64();
        candidats.clear(), ic = 0;
        for (int g = 0; g < 3; g++) {
            const int n = listes::toutes(g, tampon.data(), int(tampon.size()));
            // Certains véhicules n'ont pas encore de numéro pour les scripts : ils en reçoivent un s'ils sont dans le rayon.
            const int n2 = g == Voiture ? listes::sansNumero(centre, rayonVoitures, tampon.data() + n, int(tampon.size()) - n) : 0;
            for (int i = 0; i < n + n2; i++) {
                if (couche_.garde && !couche_.garde(tampon[i], g, false)) continue;
                const uint64_t k = cle(tampon[i]);
                if (auto it = suivis.find(k); it != suivis.end()) it->second.passe = passe;
                else if (auto l = loin.find(k); l == loin.end() || l->second <= maintenant) candidats.push_back({tampon[i], Genre(g)});
            }
        }
        if (loin.size() > 8000) loin.clear();
        tourVoitures.clear(), tourPeds.clear(), tourObjets.clear();
        for (auto it = suivis.begin(); it != suivis.end();) {
            Suivi& s = it->second;
            Vec p, u;  // un véhicule peut être là sans être dans la liste des scripts
            if (s.passe != passe && s.genre == Voiture && place::lire(s.e, p, u)) s.passe = passe;
            if (s.passe != passe && s.genre == Objet && couche_.garde && place::lire(s.e, p, u)) s.passe = passe;  // un objet du décor qu'on a bousculé
            if (s.passe != passe || distance2(s.p, centre) > (rayonDe(s.genre) + 20) * (rayonDe(s.genre) + 20)) {
                bloc(Depart, s.id);
                occupants.erase(s.id);
                it = suivis.erase(it);
                continue;
            }
            if (s.genre == Voiture) tourVoitures.push_back(it->first);
            if (s.genre == Ped) tourPeds.push_back(it->first);
            if (s.genre == Objet) tourObjets.push_back(it->first);
            ++it;
        }
        iv = ip = 0;
    }

    /// Les nouveaux venus : situés (60 au plus par image, sauf au départ), suivis s'ils sont dans le rayon.
    void situer(const Vec& centre, bool tous) {
        const ULONGLONG maintenant = GetTickCount64();
        for (int fait = 0; ic < candidats.size() && (tous || fait < 60); ic++, fait++) {
            auto [e, g] = candidats[ic];
            Vec p, r;
            if (suivis.count(cle(e)) || !place::lire(e, p, r)) continue;  // un véhicule peut être venu avec son conducteur
            const float d2 = distance2(p, centre), r2 = rayonDe(g) * rayonDe(g), r2loin = (rayonDe(g) + 60) * (rayonDe(g) + 60);
            // Ce que le jeu ne montre pas n'est pas enregistré : l'arme que le joueur porte rangée est un objet invisible, qui
            // réapparaissait dans son corps à la relecture. S'il se montre plus tard, il entre à ce moment-là.
            if (d2 < r2 && !(e == moi) && !(seVoit ? seVoit(e) : vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e))) { loin[cle(e)] = maintenant + 300; continue; }
            if (d2 < r2 && suivis.size() < 1500) {
                apparaitre(e, g, p);
                if (g == Ped) if (auto it = suivis.find(cle(e)); it != suivis.end()) it->second.etatVu = maintenant, etatPed(it->second, it->first), fait++;
            }
            else loin[cle(e)] = maintenant + (d2 > r2loin ? 2000 : 500);
        }
    }

    // Le jeu garde environ 130 tenues en tout. Le fichier « tenues.txt » dit lesquelles sont à quelle prise : celles d'une
    // prise effacée sont rendues au jeu avant d'en garder de nouvelles.
    static uint64_t lancement() {
        FILETIME c{}, a, b, u;
        GetProcessTimes(GetCurrentProcess(), &c, &a, &b, &u);
        return uint64_t(c.dwHighDateTime) << 32 | c.dwLowDateTime;
    }
    static int rendreLesTenues() {
        const std::wstring chemin = dossier + L"\\tenues.txt";
        std::ifstream f(chemin.c_str());
        std::string ligne, reste;
        int n = 0;
        while (std::getline(f, ligne)) {
            std::istringstream s(ligne);
            uint64_t jeu = 0;
            std::string nom_;
            if (!(s >> jeu >> nom_) || jeu != lancement()) continue;  // un autre lancement du jeu : elles n'existent plus
            if (GetFileAttributesW((dossier + L"\\" + std::wstring(nom_.begin(), nom_.end()) + L".prise").c_str()) != INVALID_FILE_ATTRIBUTES) { reste += ligne + "\n"; continue; }
            for (uint32_t t; s >> t;) if (t) allure::lacher(t), n++;
        }
        f.close();
        std::ofstream(chemin.c_str(), std::ios::trunc | std::ios::binary) << reste;
        return n;
    }
    void noterLesTenues() {
        if (tenues.empty()) return;
        std::ofstream o((dossier + L"\\tenues.txt").c_str(), std::ios::app | std::ios::binary);
        o << lancement() << ' ' << etroit(nom);
        for (uint32_t t : tenues) o << ' ' << t;
        o << "\n";
    }

    void commencer() {
        SYSTEMTIME t;
        GetLocalTime(&t);
        wchar_t n[64];
        swprintf_s(n, L"%04d-%02d-%02d_%02d-%02d-%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        nom = n;
        CreateDirectoryW(dossier.c_str(), nullptr);
        const int rendues = rendreLesTenues();
        f.ouvrir(dossier + L"\\" + nom + L".prise");
        lot.assign({'R', 'E', 'G', 'I', 'E', 'P', 'R', 'I', 'S', 'E', 0, 0, 0, 0, 0, 0, 7, 0, 0, 0});
        blocOctets(Auteur, VERSION_TEXTE, sizeof VERSION_TEXTE - 1);
        QueryPerformanceFrequency(&freq), QueryPerformanceCounter(&t0);
        moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        place::pret(moi);
        if (!essai) son.commencer(dossier + L"\\" + nom + L".wav", t0.QuadPart), bruits.commencer(dossier + L"\\" + nom + L".voix", t0.QuadPart);
        lieu = position(moi);
        tole::pret();
        lireMonde(true);
        balayer(lieu);
        bloc(Bris, bris::Bloc{});
        decors(lieu, true);
        situer(lieu, true);
        f.ajouter(lot);
        rayures::ecouter(true);
        if (rayures::g_crochet > 0) blocOctets(Impact, "", 0);  // cette prise les garde tous, même si elle n'en a pas
        nomActuel = etroit(nom);
        debutMs = GetTickCount64();
        pneus::ecouter(true), tirs::ecouter(true);
        if (squelette::pret() && visage::accrocher()) visage::g_ecoute = true;
        actif = true;
        if (journal)
            journal(L"enregistrement commencé : " + nom + (squelette::pret() ? L"" : L" (sans les gestes)") + (tole::g_etat == 1 ? L"" : L" (sans les bosses)") +
                    (rythme::tient() ? L"" : L" (au rythme du script)") + (place::g_etat == 1 ? L"" : L" (places lues par les fonctions du jeu)") +
                    (rendues ? L", " + std::to_wstring(rendues) + L" tenues d'anciennes prises rendues" : L""));
    }

    /// Ce que les roues ont fait depuis l'image d'avant.
    /// Les rayures et les impacts posés depuis l'image d'avant sur les véhicules suivis, et ceux qu'on a effacés.
    std::vector<rayures::Evenement> marques;
    long rayees = 0, impacts = 0;
    void garderRayure(Suivi& s, const rayures::Evenement& v) {
        if (v.rang <= s.rayure) return;
        s.rayure = v.rang;
        if (v.efface) return bloc(Efface, s.id);
#pragma pack(push, 1)
        struct { uint32_t id; rayures::Marque m; } d{s.id, v.m};
#pragma pack(pop)
        if (rayees < 20000) bloc(Rayure, d), rayees++;
    }
    void garderRayures() {
        rayures::recolter(marques);
        if (marques.empty()) return;
        std::unordered_map<uint32_t, Suivi*> qui;
        for (auto& [k, s] : suivis)
            if (s.genre == Voiture || s.genre == Objet)
                if (const uint32_t n = rayures::numero(s.e)) qui[n] = &s;
        for (const auto& v : marques) {
            const auto it = qui.find(v.qui);
            if (rayures::estVehicule(v.qui)) { if (it != qui.end()) garderRayure(*it->second, v); continue; }
            // Dans le sol, un mur ou un objet. 0 : personne de la prise ; et sur l'un des objets de la carte, la marque elle-même le dit.
#pragma pack(push, 1)
            struct { uint32_t id; rayures::Marque m; } d{it == qui.end() ? 0 : it->second->id, v.m};
#pragma pack(pop)
            const uint32_t objet = rayures::estObjet(v.qui);
            memcpy(d.m.o + 0x1C, &objet, 4);
            if (impacts < 20000) bloc(Impact, d), impacts++;
        }
    }
    /// Les phares, les néons, les clignotants, et leurs verres quand ils cassent : à l'image où ils changent.
    void garderFeux() {
        if (feux::g_etat <= 0) return;
        std::vector<uint32_t> casses;
        for (auto& [k, s] : suivis) {
            if (s.genre != Voiture) continue;
            if (feux::cassees(s.e, casses) && casses != s.optiques) {
                std::vector<uint8_t> o(4 + casses.size() * 4);
                memcpy(o.data(), &s.id, 4);
                if (!casses.empty()) memcpy(o.data() + 4, casses.data(), casses.size() * 4);
                blocBrut(Optiques, o);
                s.optiques = casses;
            }
            const int f = feux::lire(s.e);
            if (f < 0 || f == s.feux) continue;
            s.feux = f;
            const struct { uint32_t id, feux; } d{s.id, uint32_t(f)};
            bloc(Feux, d);
        }
    }
    /// Les effets en cours dans le jeu (vfx.h) : fumées, feux, étincelles, éclaboussures. Un bloc vide, au départ, dit que cette prise les garde.
    std::unique_ptr<vfx::Ecoute> particules;
    /// Le jeu place ses effets avant de faire avancer ce qui les porte : à cette image, chacun est encore là où son porteur était à celle d'avant (mesuré :
    /// 0 mm d'écart ainsi, un demi-mètre à 100 km/h sinon). C'est donc par rapport à cette place-là qu'on les garde.
    struct Porteur { vfx::Repere avant, la; uint64_t vu; };
    std::unordered_map<uint64_t, Porteur> porteurs;
    void garderEffets() {
        if (vfx::g_etat != 1 || vfx::g_anciens || !place::g_resoudre || !pneus::pret()) return;
        if (!particules) particules = std::make_unique<vfx::Ecoute>(), blocOctets(Effet, "", 0), blocOctets(Effet, "\2", 1), blocOctets(Effet, "\3", 1);  // le second : ses douilles y sont aussi (0.5.4) ; 2, et ses flammes de canon ; le troisième : et les effets de gestes posés dans le décor
        std::erase_if(porteurs, [&](auto& x) {
            const auto it = suivis.find(x.first);
            Vec p, u;
            if (tic - x.second.vu > 120 || it == suivis.end() || !place::lire(it->second.e, p, u)) return true;
            return x.second.avant = x.second.la, x.second.la = vfx::repere(p, u), false;
        });
        particules->image([&](int quoi, const void* d, size_t n) { blocOctets(Bloc(Effet + quoi), d, n); },
                          [&](uint32_t interne, uint64_t& qui) -> uint32_t {
                              for (auto& [k, s] : suivis) {
                                  if (!s.interne) if (const uint8_t* e = place::g_resoudre(&s.e)) s.interne = pneus::numero(e);
                                  if (s.interne == interne) return qui = k, s.id;
                              }
                              return 0;
                          },
                          [&](uint64_t qui, vfx::Repere& r) {
                              auto it = porteurs.find(qui);
                              if (it == porteurs.end()) {
                                  const auto s = suivis.find(qui);
                                  Vec p, u;
                                  if (s == suivis.end() || !place::lire(s->second.e, p, u)) return false;
                                  const vfx::Repere la = vfx::repere(p, u);
                                  it = porteurs.emplace(qui, Porteur{s->second.place ? vfx::repere(s->second.p, s->second.r) : la, la, tic}).first;
                              }
                              return it->second.vu = tic, r = it->second.avant, true;
                          });
    }
    void garderPneus(double t) {
        pneus::recolter(effets);
        if (effets.empty()) return;
        std::unordered_map<const uint8_t*, uint32_t> qui;
        for (auto& [k, s] : suivis)
            if (s.genre == Voiture && place::g_resoudre)
                if (const uint8_t* e = place::g_resoudre(&s.e)) qui[e] = s.id;
        for (pneus::Appel& a : effets) {
            if (a.quoi == pneus::TRACE) {
                if (traces >= 60000) continue;
                pneus::BlocTrace b{roues.trace(a, t)};
                memcpy(b.p, a.o + 0x20, 12), memcpy(b.n, a.o + 0x30, 12), memcpy(&b.largeur, a.o + 0x40, 4), memcpy(&b.couleur, a.o + 0x48, 4);
                pneus::nettoyer(a.o);
                const auto [n, neuf] = roues.dessin(a.o);
                if (neuf) {
                    std::vector<uint8_t> d(2 + pneus::DESSIN);
                    memcpy(d.data(), &n, 2), memcpy(d.data() + 2, a.o, pneus::DESSIN);
                    blocBrut(Dessin, d);
                }
                b.dessin = n;
                bloc(Trace, b), traces++;
            } else if (const auto it = particules ? qui.end() : qui.find(a.entite); it != qui.end()) {  // avec tous les effets, ceux des roues y sont déjà
                pneus::BlocFumee b{uint8_t(a.quoi), it->second, roues.effet(a), a.teinte};
                memcpy(&b.effet, a.o + 0x18, 4), memcpy(&b.os, a.o + 0x28, 4), memcpy(b.reglages, a.o + 0x30, pneus::REGLAGES);
                bloc(Fumee, b), fumees++;
            }
        }
    }

    void image() {
        LARGE_INTEGER a;
        QueryPerformanceCounter(&a);
#pragma pack(push, 1)
        struct { double t; int32_t minuterie; } im{instant(a), direct::minuterie.operator()<int>()};
        struct { float x, y, z, rx, ry, rz, champ; } cam{};
#pragma pack(pop)
        bloc(Image, im);
        Vec c = direct::vuePlace.operator()<Vec>(), cr = direct::vueRotation.operator()<Vec>(2);
        cam = {c.x, c.y, c.z, cr.x, cr.y, cr.z, direct::vueChamp.operator()<float>()};
        bloc(Camera, cam);
        if (vent::Etat v; vent::chercher() && vent::lire(v)) bloc(Vent, v);
        garderEffets();
        garderPneus(im.t);
        garderFeux();
        garderRayures();
        tic++;
        // Ce qui bouge, à chaque image (sans la lecture directe : ce qui est immobile, une image sur six).
        const bool vite = place::g_etat == 1;
        for (auto& [k, s] : suivis) {
            if (s.genre == Voiture && (tic + s.id) % 3 && distance2(s.p, c) > VOISIN * VOISIN) continue;  // au loin, une image sur trois
            if (vite || s.immobile < 30 || (tic + s.id) % 6 == 0) bouger(s, false);
        }
        // Les poses, d'autant plus souvent que c'est près de la caméra.
        // Un budget par passage, pour ne pas retenir le jeu ; ce qui est tout près passe toujours.
        if (squelette::pret()) {
            LARGE_INTEGER p0, p1, fq;
            QueryPerformanceFrequency(&fq), QueryPerformanceCounter(&p0);
            bool plein = false;
            const auto q = places.find(cle(moi));
            const uint32_t mienne = q == places.end() ? 0 : q->second.first;
            for (auto& [k, s] : suivis) {
                if (s.genre == Objet && !s.plie) continue;
                const float d2 = distance2(s.p, c);
                if (s.genre != Ped && d2 > 120 * 120) continue;
                uint64_t pas = d2 < 25 * 25 ? 1 : d2 < 60 * 60 ? 2 : d2 < 100 * 100 ? uint64_t(pasLoin) : uint64_t(pasTresLoin);
                if (s.genre == Voiture && s.id != mienne) pas = d2 < 12 * 12 ? 1 : s.immobile > 30 ? 10 : std::max<uint64_t>(pas, 2);
                if (s.genre == Objet && s.calme > 60) pas = 20;  // tombé, il ne bouge plus
                if ((plein && pas > 1) || (tic + s.id) % pas) continue;
                if (s.genre == Voiture) garderTole(s), garderEclats(s);
                garderPose(s, pas > 3 ? 4 : 1);
                if (s.genre == Ped) garderVisage(s);
                QueryPerformanceCounter(&p1);
                plein = double(p1.QuadPart - p0.QuadPart) * 1000 > 1.5 * double(fq.QuadPart);
            }
        }
        if (squelette::pret()) garderRameaux(c);
        images++;
        f.ajouter(lot);
        LARGE_INTEGER b;
        QueryPerformanceCounter(&b);
        double ms = double(b.QuadPart - a.QuadPart) * 1000.0 / double(freq.QuadPart);
        msTotal += ms, msPire = ms > msPire ? ms : msPire;
    }

    /// Le reste, à chaque passage du script : qui arrive, qui part, dans quel état.
    void suivre() {
        LARGE_INTEGER a;
        QueryPerformanceCounter(&a);
        lireMonde(false);
        moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        const Vec centre = position(moi);
        const ULONGLONG maintenant = GetTickCount64();
        if (maintenant - balaye >= 500) balaye = maintenant, balayer(centre);
        decors(centre);
        situer(centre, false);
        rattacher();
        if (auto it = suivis.find(cle(moi)); it != suivis.end()) etatPed(it->second, it->first), garderPeau(it->second, maintenant);
        garderTirs();
        // Le véhicule du joueur : ses dégâts dix fois par seconde, pour qu'ils arrivent au bon moment à la relecture.
        if (auto q = places.find(cle(moi)); q != places.end()) {
            // Ce qu'il conduit le plus longtemps donne son nom au clip (« conduit » dans le résumé).
            if (monteDans != q->second.first)
                for (auto& [k, s] : suivis)
                    if (s.id == q->second.first) { monteDans = s.id, modeleConduit = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, s.e); break; }
            if (monteDans == q->second.first) conduits[modeleConduit]++;
            for (uint64_t k : tourVoitures)
                if (auto it = suivis.find(k); it != suivis.end() && it->second.id == q->second.first && maintenant - it->second.etatVu >= 100) {
                    it->second.etatVu = maintenant, etatVoiture(it->second), placesDe(it->second);
                    break;
                }
        } else conduits[0]++;
        // Les portières : à chaque passage tout près du joueur, sinon avec l'état.
        for (uint64_t k : tourVoitures)
            if (auto it = suivis.find(k); it != suivis.end() && distance2(it->second.p, centre) < 12 * 12) garderPortes(it->second);
        // L'usure et les vitres se lisent pour rien, et disent quelles voitures viennent de prendre un coup : leur état est gardé tout de suite, pas une
        // seconde plus tard.
        for (uint64_t k : tourVoitures)
            if (auto it = suivis.find(k); it != suivis.end() && distance2(it->second.p, centre) < 100 * 100 && int(garderUsure(it->second)) + int(garderVitres(it->second)) && maintenant - it->second.etatVu >= 60)
                it->second.etatVu = maintenant, etatVoiture(it->second);
        // Les états, chacun son tour : trois véhicules (et leurs places) et huit personnages par passage.
        for (int n = 0; n < 3 && iv < tourVoitures.size(); iv++)
            if (auto it = suivis.find(tourVoitures[iv]); it != suivis.end() && maintenant - it->second.etatVu >= 1000)
                it->second.etatVu = maintenant, etatVoiture(it->second), placesDe(it->second), garderPortes(it->second), n++;
        if (iv >= tourVoitures.size()) iv = 0;
        for (int n = 0; n < 8 && ip < tourPeds.size(); ip++)
            if (auto it = suivis.find(tourPeds[ip]); it != suivis.end() && maintenant - it->second.etatVu >= 500)
                it->second.etatVu = maintenant, etatPed(it->second, it->first), distance2(it->second.p, centre) < 80 * 80 ? garderPeau(it->second, maintenant) : void(), n++;
        if (ip >= tourPeds.size()) ip = 0;
        // Un objet que le jeu cache (une arme que l'on range) quitte la prise ; il y revient s'il se remontre.
        for (int n = 0; n < 8 && !tourObjets.empty(); n++) {
            const uint64_t k = tourObjets[io++ % tourObjets.size()];
            const auto it = suivis.find(k);
            if (it == suivis.end()) continue;
            if (seVoit ? seVoit(it->second.e) : vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, it->second.e)) {
                if (Vec p, u; place::lire(it->second.e, p, u)) garderTeinte(it->second);  // le jeu le peint parfois après sa naissance
            } else bloc(Depart, it->second.id), suivis.erase(it);
        }
        // Les tenues : les changées en route d'abord, puis les nouveaux venus, trois par image.
        if (vh::pedsDressed) {
            Entite d[64];
            int n = vh::pedsDressed(d, 64);
            for (int i = 0; i < n && i < 64; i++)
                if (suivis.count(cle(d[i]))) aVetir.push_front(cle(d[i]));
        }
        // Le jeu ne dit pas tout : il ôte sans un mot la sangle d'une arme reprise en main.
        if (const auto it = suivis.find(cle(moi)); it != suivis.end() && it->second.id == vetuDe) {
            std::vector<allure::Piece> p = allure::pieces(moi);
            if (!p.empty() && p != vetu && p == vetuVu) garderAllure(it->second, AllurePieces, p.data(), p.size() * sizeof p[0]), vetu = p;
            vetuVu = std::move(p);
        }
        for (int n = 0; n < 2 && !aDecrire.empty(); aDecrire.pop_front())
            if (auto it = suivis.find(aDecrire.front()); it != suivis.end()) garderPieces(it->second), n++;
        // Souvent au début, et tout près : c'est là que le jeu finit de la monter, écrit sa plaque, ou que le joueur la repeint.
        for (int n = 0; n < 2 && iq < tourVoitures.size(); iq++)
            if (auto it = suivis.find(tourVoitures[iq]); it != suivis.end() && it->second.aspectDe.ecrit &&
                maintenant - it->second.aspectVu >= (maintenant - it->second.decritA < 5000 || distance2(it->second.p, centre) < 30 * 30 ? 400u : 2000u))
                it->second.aspectVu = maintenant, garderAspect(it->second, instant(a)), n++;
        if (iq >= tourVoitures.size()) iq = 0;
        if (!tenuesPleines && aVetir.size() > 1) {  // le plus proche d'abord, tant qu'il reste de la place
            size_t m = 0;
            float md = 1e30f;
            for (size_t i = 0; i < aVetir.size(); i++)
                if (auto it = suivis.find(aVetir[i]); it != suivis.end())
                    if (const float d = distance2(it->second.p, centre); d < md) md = d, m = i;
            std::swap(aVetir[0], aVetir[m]);
        }
        for (int n = 0; n < (tenuesPleines ? 3 : 1) && !aVetir.empty(); aVetir.pop_front())
            if (auto it = suivis.find(aVetir.front()); it != suivis.end()) garderTenue(it->second), n++;
        LARGE_INTEGER b;
        QueryPerformanceCounter(&b);
        msScript += double(b.QuadPart - a.QuadPart) * 1000.0 / double(freq.QuadPart), passages++;
    }

    void finir() {
        LARGE_INTEGER a;
        QueryPerformanceCounter(&a);
        double duree = instant(a);
        bloc(Fin, duree);
        pneus::ecouter(false), rayures::ecouter(false), tirs::ecouter(false), visage::g_ecoute = false;
        son.finir(a.QuadPart), bruits.finir();
        f.ajouter(lot);
        f.fermer();
        actif = false;
        if (couche::jeter.exchange(false)) {
            for (uint32_t t : tenues) allure::lacher(t);
            for (const wchar_t* x : {L".prise", L".wav", L".voix"}) DeleteFileW((dossier + L"\\" + nom + x).c_str());  // ceux que cette piste vient de créer
            if (journal) journal(L"piste recommencée, " + nom + L" n'est pas gardée");
            return;
        }
        char plus[128]{};
        if (!couche_.sur.empty()) snprintf(plus, sizeof plus, "\"sur\":\"%s\",\"a\":%.4f,", couche_.sur.c_str(), couche_.a);
        // Le résumé, pour la liste des prises de l'éditeur.
        char conduit[40]{};
        if (couche_.sur.empty() && !conduits.empty()) {
            const uint64_t m = std::max_element(conduits.begin(), conduits.end(), [](const auto& x, const auto& y) { return x.second < y.second; })->first;
            m ? snprintf(conduit, sizeof conduit, "\"conduit\":\"%016llx\",", (unsigned long long)m) : snprintf(conduit, sizeof conduit, "\"conduit\":\"\",");
        }
        char j[1024];
        int n = snprintf(j, sizeof j,
                         "{%s%s\"version\":7,\"vicecut\":\"%s\",\"poses\":%llu,\"duree\":%.3f,\"images\":%llu,\"personnes\":%u,\"vehicules\":%u,\"objets\":%u,"
                         "\"lieu\":[%.2f,%.2f,%.2f],\"heure\":\"%02d:%02d:%02d\",\"meteo\":[%u,%u,%.3f],\"rayon\":%.0f,"
                         "\"octets\":%llu,\"ms_moyen\":%.3f,\"ms_pire\":%.3f,\"tenues\":%zu}\n",
                         plus, conduit, VERSION_TEXTE, (unsigned long long)poses, duree, (unsigned long long)images, vus[0], vus[1], vus[2], lieu.x, lieu.y, lieu.z, heure[0], heure[1], heure[2],
                         meteo[0], meteo[1], melange, rayon, (unsigned long long)f.octets, images ? msTotal / images : 0.0, msPire, tenues.size());
        if (!essai) noterLesTenues();
        else
            for (uint32_t t : tenues) allure::lacher(t);
        HANDLE h = CreateFileW((dossier + L"\\" + nom + L".json").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD e;
        if (h != INVALID_HANDLE_VALUE) WriteFile(h, j, DWORD(n), &e, nullptr), CloseHandle(h);
        char m[200];
        std::string u = etroit(nom);
        snprintf(m, sizeof m, "%s %s %.1f %u %u %u", couche_.sur.empty() ? "enregistrement 0" : "couche fini", u.c_str(), duree, vus[0], vus[1], vus[2]);
        if (annoncer && !essai) annoncer(m);
        if (journal)
            journal(L"enregistrement gardé : " + nom + L" (" + std::to_wstring(int(duree)) + L" s, " + std::to_wstring(images) + L" images, " +
                    std::to_wstring(vus[0]) + L" personnages, " + std::to_wstring(vus[1]) + L" véhicules, " + std::to_wstring(vus[2]) +
                    L" objets, " + std::to_wstring(tenues.size()) + L" tenues, " + std::to_wstring(toles) + L" états de tôle, " + std::to_wstring(mines) + L" états de visage, " + (particules ? std::to_wstring(particules->gardes) + L" effets (" + std::to_wstring(particules->laisses) + L" laissés), " : std::to_wstring(fumees) + L" fumées et ") + std::to_wstring(traces) + L" points de traces des pneus, " + std::to_wstring(f.octets / 1024) + L" Ko, " + std::to_wstring(images ? msTotal / images : 0.0).substr(0, 5) + L" ms par image, " +
                    std::to_wstring(passages ? msScript / double(passages) : 0.0).substr(0, 5) + L" ms par passage du script" + (manques ? L", " + std::to_wstring(manques) + L" objets sans numéro" : L"") + (rameauxDits ? L", " + std::to_wstring(rameauxDits) + L" poses de branches" : L"") + L")");
    }
};

inline Enregistreur* g_en;

/// Une fois par passage du script.
inline void tenirSansGarde() {
    bool veut = demande;
    if (veut && !g_en) {
        g_en = new Enregistreur;
        g_en->commencer();
        char m[80];
        if (const auto& c = couche::sujet; c.sur.empty()) snprintf(m, sizeof m, "enregistrement 1 %s", etroit(g_en->nom).c_str());
        else snprintf(m, sizeof m, "couche tourne %s %.2f", etroit(g_en->nom).c_str(), c.reste);
        if (annoncer && !essai) annoncer(m);
    } else if (!veut && g_en) {
        g_en->finir();
        delete g_en;
        g_en = nullptr;
        essai = false;
    } else if (g_en) {
        g_en->suivre();
        if (!rythme::tient()) g_en->image();
    }
}
/// La même, gardée : une faute (une fonction du jeu qui ne répond pas comme prévu) coupe l'enregistrement au lieu de
/// faire tomber le jeu. Le fichier reste tel qu'il est, lisible jusqu'au dernier bloc complet.
inline int fauteEnregistreur(unsigned code) {
    enPanne = true, demande = false, actif = false;
    if (journal) journal(L"faute dans l'enregistreur (code " + std::to_wstring(code) + L") : enregistrement coupé jusqu'au prochain rechargement");
    if (annoncer) annoncer("enregistrement x L’enregistrement a rencontré une erreur et s’est coupé.");
    return EXCEPTION_EXECUTE_HANDLER;
}
inline void abandonner() {  // laissé tel quel : on ne touche plus à un état peut-être abîmé, sauf le fil du son
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    pneus::g_ecoute = false, rayures::g_ecoute = false, visage::g_ecoute = false;
    if (Enregistreur* e = std::exchange(g_en, nullptr)) e->son.finir(q.QuadPart), e->bruits.finir();
}
inline void tenir() {
    if (enPanne) return;
    __try {
        tenirSansGarde();
    } __except (fauteEnregistreur(GetExceptionCode())) {
        abandonner();
    }
}
inline void imageSansGarde() { g_en->image(); }
/// À chaque image du jeu (frame_tick.h).
inline void chaqueImage() {
    if (!g_en || !actif || enPanne) return;
    __try {
        imageSansGarde();
    } __except (fauteEnregistreur(GetExceptionCode())) {
        direct::rendreVerrou();
        abandonner();
    }
}
}  // namespace prise
