// Les musiques dans l'export (core\music_mix.h) : au bon endroit à l'échantillon près, fondus, volume des clips, sans saturer. tests\tmp sert de dossier.
#include "../core/music_mix.h"

#include <cstdio>
#include <fstream>

static int rates = 0;
static void voir(const char* quoi, bool oui, const std::string& dit = "") { rates += !oui, printf("%s %s%s%s\n", oui ? "ok  " : "RATE", quoi, dit.empty() ? "" : " : ", dit.c_str()); }
static void ecrire(const std::wstring& f, const std::vector<int16_t>& s) {
    std::ofstream o(f, std::ios::binary);
    char tete[44]{};
    o.write(tete, 44), o.write(reinterpret_cast<const char*>(s.data()), std::streamsize(s.size() * 2));
}
/// Comme l'export : une image après l'autre, à IPS.
static std::vector<float> rendre(fond::Fond& f, double duree, double ips, float clips) {
    std::vector<float> tout, s;
    const auto ou = [&](long i) { return int64_t(std::llround(double(i) * 48000 / ips)); };
    for (long i = 0; i < long(std::lround(duree * ips)); i++) {
        s.assign(size_t(ou(i + 1) - ou(i)) * 2, clips);
        f.mixer(s.data(), int(ou(i + 1) - ou(i)), ou(i));
        tout.insert(tout.end(), s.begin(), s.end());
    }
    return tout;
}
int main(int, char** a) {
    SetConsoleOutputCP(CP_UTF8);
    const std::string p = a[0];
    const std::wstring d = L"tests\\tmp";
    const std::wstring f1 = d + L"\\00000000000000aa.wav";
    // Une seconde de rien, puis des repères d'un échantillon à 1 s, 1,5 s, 2 s… ; le canal droit est l'opposé du gauche.
    std::vector<int16_t> s(48000 * 6 * 2);
    for (int k = 48000; k < 48000 * 6; k += 24000) s[size_t(k) * 2] = 16384, s[size_t(k) * 2 + 1] = -16384;
    ecrire(f1, s);
    const auto fait = [&](const char* o, double duree, double ips, float clips, bool* bien = nullptr) {
        fond::Fond f;
        std::istringstream q(o);
        const bool b = f.lire(q) && f.ouvrir(d);
        if (bien) *bien = b;
        return b ? rendre(f, duree, ips, clips) : std::vector<float>();
    };
    for (const double ips : {24.0, 60.0, 144.0}) {
        // La vidéo commence à 10 s du film ; la musique, prise à 0,5 s, à 9 s : ses repères de 1,5 s, 2 s… tombent à 0 s, 0,5 s, 1 s de la vidéo.
        const auto r = fait("10 1 00000000000000aa,9,0.5,4,0.5,0,0", 3, ips, 0);
        bool bon = r.size() == 48000 * 3 * 2;
        int n = 0;
        for (size_t i = 0; bon && i < r.size() / 2; i++) {
            const bool la = i % 24000 == 0 && i / 48000.0 < 2.99;
            bon = std::fabs(r[i * 2] - (la ? 0.25f : 0)) < 2e-4 && std::fabs(r[i * 2 + 1] + (la ? 0.25f : 0)) < 2e-4, n += la;
        }
        voir((std::to_string(int(ips)) + " images par seconde : chaque repère à son échantillon").c_str(), bon && n == 6);
    }
    std::vector<int16_t> plein(48000 * 6 * 2, 16384);
    ecrire(d + L"\\00000000000000bb.wav", plein);
    auto r = fait("0 0.5 00000000000000bb,1,0,3,1,1,0.5", 5, 60, 0.2f);
    const auto en = [&](double t) { return r[size_t(t * 48000) * 2]; };
    voir("avant et après, le clip seul, à son volume", std::fabs(en(0.5) - 0.1) < 1e-4 && std::fabs(en(4.5) - 0.1) < 1e-4);
    voir("elle arrive, tient, repart", std::fabs(en(1.5) - 0.35) < 1e-3 && std::fabs(en(2.5) - 0.6) < 1e-3 && std::fabs(en(3.75) - 0.35) < 1e-3, std::to_string(en(1.5)) + " " + std::to_string(en(2.5)) + " " + std::to_string(en(3.75)));
    float saut = 0, haut = 0;
    r = fait("0 1 00000000000000bb,1,0,2,1.5,0,0 00000000000000bb,1.5,0,1,1.5,0,0", 4, 60, 0.3f);
    for (size_t i = 1; i < r.size() / 2; i++) saut = std::max(saut, std::fabs(r[i * 2] - r[i * 2 - 2])), haut = std::max(haut, std::fabs(r[i * 2]));
    voir("trop fort : rien ne dépasse ni ne claque", haut <= 1 && saut < 0.12f, std::to_string(haut) + ", au plus " + std::to_string(saut) + " d’un échantillon au suivant");
    bool b = true;
    fait("0 1 00000000000000cc,0,0,1,1,0,0", 1, 60, 0, &b), voir("un fichier disparu se dit", !b);
    fait("0 1 ..\\x,0,0,1,1,0,0", 1, 60, 0, &b), voir("un nom qui n’en est pas un est refusé", !b);
    r = fait("2.5 1", 1, 60, 0.4f, &b), voir("sans musique, le son des clips passe tel quel", b && r.size() == 96000 && r[500] == 0.4f && r.back() == 0.4f);
    // Les effets posés sur les sons : un silence continu ne passe pas un téléphone (il coupe les graves), chacun ne touche que ce qu'il vise.
    const auto avec = [&](const char* effets, float clips, const char* o) {
        fond::Fond f;
        std::istringstream q(o);
        f.lire(q), f.ouvrir(d), f.effets = std::make_shared<const timbre::Liste>(timbre::lire(effets));
        return rendre(f, 4, 60, clips);
    };
    const char* une = "10 1 00000000000000bb,10,0,4,1,0,0";
    r = avec("4,11,1,1,0,0,1", 0.2f, une);
    voir("sur les clips : la musique reste, avant et après rien ne change", std::fabs(en(0.9) - 0.7) < 1e-3 && std::fabs(en(1.9) - 0.5) < 5e-3 && std::fabs(en(3) - 0.7) < 5e-3, std::to_string(en(0.9)) + " " + std::to_string(en(1.9)) + " " + std::to_string(en(3)));
    r = avec("4,11,1,1,0,0,2", 0.2f, une);
    voir("sur la musique : les clips restent", std::fabs(en(0.9) - 0.7) < 1e-3 && std::fabs(en(1.9) - 0.2) < 5e-3 && std::fabs(en(3) - 0.7) < 5e-3, std::to_string(en(1.9)));
    r = avec("4,11,1,1,0,0,3", 0.2f, une), voir("sur tout", std::fabs(en(1.9)) < 5e-3, std::to_string(en(1.9)));
    r = avec("4,11,1,1,0,0,1", 0.2f, "10 1"), voir("sans musique aussi", std::fabs(en(0.9) - 0.2) < 1e-3 && std::fabs(en(1.9)) < 5e-3, std::to_string(en(1.9)));
    DeleteFileW(f1.c_str()), DeleteFileW((d + L"\\00000000000000bb.wav").c_str());
    puts(rates ? "ECHEC" : "BON");
    return rates;
}
