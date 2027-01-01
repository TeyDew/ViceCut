// L'export, de bout en bout : les images de export_frames.h vont au programme qui les code (video\video.cpp), le son du film se mélange à part, sans carte son,
// puis les deux sont réunis dans le fichier voulu. Tant que ce n'est pas fini, rien ne porte le nom du film ; et rien n'est jamais écrasé.
//
// La page mène : elle ouvre chaque clip, puis donne les instants à prendre. Ses ordres (« lecture film … ») :
//   ouvrir <l> <h> <ips> <h264|hevc> <bits/s> <pose> <côté> <repos> <gardées> <netteté> <son> <instants> <gardés> <ouvert>|<fichier>      passage <chauffe> <instant> …[|<viseur> …[|<fondu> …]]      finir      annuler      taille
//   musique <instant du film où la vidéo commence> <volume des clips> [<fichier>,<t>,<de>,<durée>,<force>,<entrée>,<sortie> …], juste avant « ouvrir »
//   apercu <l> <h> <ips> <pose> <côté> <repos> <gardées> <netteté> <instants> <gardés> <ouvert>      natif <0|1>
// Un aperçu se fait comme la vidéo, avec un seul passage : sa dernière image est écrite dans export\apercu<0|1>.bmp au lieu d'être codée.
// Les réponses : « film ouvert », « film avance <images écrites> », « film passe <images écrites> », « film fini <octets>|<fichier> », « film rate <pourquoi> », « film taille <l> <h> » (l'image du jeu),
// « film vu <nom de l'image> » (l'aperçu), « film natif <1|0> » (le DLSS a pu être coupé, ou non).
#pragma once
#include "film_audio.h"
#include "export_frames.h"
#include "frame_tick.h"
#include "music_mix.h"

#include <sstream>

namespace video {
inline void (*journal)(const std::wstring&);
inline std::function<void(const std::string&)> annoncer;
inline std::wstring dossier, programme;  // mods\vicecut\export ; ViceCutVideo.exe
inline int (*tailleJeu)(bool haut);        // l'image du jeu, en pixels
inline std::mutex g_menees;              // un seul ordre à la fois
inline std::thread g_finition;

inline std::wstring large(const std::string& s) {
    std::wstring w(s.size(), 0);
    return w.resize(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size())))), w;
}
inline std::string etroit(const std::wstring& w) {
    std::string s(w.size() * 3, 0);
    return s.resize(size_t(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), int(s.size()), nullptr, nullptr))), s;
}
inline void dire(const std::string& m) { if (annoncer) annoncer("film " + m); }

// ---------------------------------------------------------------- l'autre programme
struct Autre {
    PROCESS_INFORMATION p{};
    HANDLE tache = nullptr, entree = nullptr, sortie = nullptr;
    ~Autre() { fermer(true); }
    bool lancer(const std::wstring& ordre, bool avecEntree) {
        fermer(true);
        HANDLE litEnfant = nullptr, ecritEnfant = nullptr;
        SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
        if (!CreatePipe(&sortie, &ecritEnfant, &sa, 1 << 16)) return false;
        SetHandleInformation(sortie, HANDLE_FLAG_INHERIT, 0);
        if (avecEntree) CreatePipe(&litEnfant, &entree, &sa, 1 << 22), SetHandleInformation(entree, HANDLE_FLAG_INHERIT, 0);
        HANDLE liste[]{ecritEnfant, litEnfant};
        SIZE_T n = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &n);
        std::vector<char> place(n);
        STARTUPINFOEXW si{};
        si.StartupInfo.cb = sizeof si, si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        si.StartupInfo.hStdInput = litEnfant, si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = ecritEnfant;
        si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(place.data());
        InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &n);
        UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, liste, avecEntree ? sizeof liste : sizeof liste[0], nullptr, nullptr);
        std::wstring c = L"\"" + programme + L"\" " + ordre;
        const BOOL ok = CreateProcessW(nullptr, c.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, dossier.c_str(), &si.StartupInfo, &p);
        const DWORD e = GetLastError();
        DeleteProcThreadAttributeList(si.lpAttributeList);
        if (litEnfant) CloseHandle(litEnfant);
        CloseHandle(ecritEnfant);
        if (!ok) {
            if (journal) journal(L"export : " + programme + L" ne se lance pas (erreur " + std::to_wstring(e) + L")");
            return p = {}, fermer(true), false;
        }
        tache = CreateJobObjectW(nullptr, nullptr);  // le jeu s'arrête : lui aussi
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{};
        li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(tache, JobObjectExtendedLimitInformation, &li, sizeof li), AssignProcessToJobObject(tache, p.hProcess);
        ResumeThread(p.hThread);
        return true;
    }
    bool ecrire(const uint8_t* o, size_t n) const {
        for (DWORD fait = 0; n; o += fait, n -= fait)
            if (!WriteFile(entree, o, DWORD(std::min<size_t>(n, 1 << 20)), &fait, nullptr) || !fait) return false;
        return true;
    }
    /// Plus rien à lui donner : attend sa réponse. Faux avec POURQUOI si ça s'est mal passé.
    bool finir(std::string& pourquoi, std::string* dit = nullptr) {
        if (entree) CloseHandle(entree), entree = nullptr;
        std::string s;
        char t[512];
        for (DWORD lu; sortie && ReadFile(sortie, t, sizeof t, &lu, nullptr) && lu;) s.append(t, lu);
        DWORD code = 1;
        if (p.hProcess) WaitForSingleObject(p.hProcess, 10000), GetExitCodeProcess(p.hProcess, &code);
        fermer(true);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        if (dit) *dit = s;
        if (!code) return true;
        const size_t i = s.rfind("erreur ");
        pourquoi = i == std::string::npos ? "le programme qui écrit la vidéo s’est arrêté" : s.substr(i + 7);
        return false;
    }
    void fermer(bool force) {
        if (force && p.hProcess) TerminateProcess(p.hProcess, 1), WaitForSingleObject(p.hProcess, 3000);
        for (HANDLE* h : {&entree, &sortie, &tache, &p.hThread, &p.hProcess}) if (*h) CloseHandle(*h), *h = nullptr;
    }
};
inline Autre g_codeur;

// ---------------------------------------------------------------- le son
/// Un passage du film : ce que l'on entendait à chacune de ses images. Une copie des bandes : le clip suivant peut s'ouvrir pendant que l'on mélange.
struct Passe {
    std::shared_ptr<ecoute::Bande> b;
    std::vector<ecoute::Ajout> a;
    std::vector<ecoute::Ordre> o;
    std::vector<double> t;
    long premiere = 0;
};
inline std::mutex g_verrou;
inline std::unique_ptr<Passe> g_passe;
inline std::unique_ptr<ecoute::Moteur> g_moteur;
inline HANDLE g_wav = INVALID_HANDLE_VALUE;
inline int64_t g_trames = 0;
inline bool g_avecSon = true;
inline fond::Fond g_fond;                // les musiques du film, et le volume des clips

inline std::shared_ptr<ecoute::Bande> copie(const ecoute::Bande& x) {
    auto b = std::make_shared<ecoute::Bande>();
    return b->nom = x.nom, b->cams = x.cams, b->siens = x.siens, b->seule = true, b;
}
/// Fil de l'image : ce que l'on entend de là où est la caméra, à cette image du film.
inline void entendre(const ecoute::Ordre& o) {
    if (!film::g_tourne || film::g_tic.image < 0) return;
    std::lock_guard<std::mutex> g(g_verrou);
    if (!g_passe) return;
    if (const long i = film::g_tic.image - g_passe->premiere; i >= 0 && size_t(i) < g_passe->o.size()) g_passe->o[size_t(i)] = o;
}
inline bool melanger(Passe& p) {
    constexpr int SORT = 384;  // huit millièmes de seconde : une coupe ne claque pas
    const double ips = film::g_r.ips;
    bruitage::charger();
    p.b->preparer(false);
    for (ecoute::Ajout& x : p.a) x.b->preparer(false);
    if (!g_moteur) g_moteur = std::make_unique<ecoute::Moteur>();
    ecoute::Moteur& m = *g_moteur;
    m.lacher(), m.b = p.b, m.ajouts = std::make_shared<const std::vector<ecoute::Ajout>>(p.a), m.voies.resize(p.a.size()), m.tient = false, m.env = 0;
    const auto ou = [&](long i) { return int64_t(std::llround(double(i) * ecoute::HZ / ips)); };
    const long n = long(p.o.size());
    const int64_t fin = ou(p.premiere + n);
    std::vector<float> s;
    std::vector<int16_t> v;
    for (long i = 0; i < n; i++) {
        const size_t k = size_t(i);
        const double suite = i + 1 < n ? p.t[k + 1] - p.t[k] : i ? p.t[k] - p.t[k - 1] : 1 / ips;
        const int64_t de = ou(p.premiere + i), a = ou(p.premiere + i + 1), coupe = std::clamp(fin - SORT, de, a);
        const double pas = suite * ecoute::HZ / double(a - de);
        s.assign(size_t(a - de) * 2, 0);
        p.o[k].t = p.t[k];
        if (coupe > de) m.image(p.o[k], s.data(), int(coupe - de), pas, false);
        if (a > coupe) m.image(p.o[k], s.data() + (coupe - de) * 2, int(a - coupe), pas, true);
        g_fond.mixer(s.data(), int(a - de), de);
        for (float x : s) v.push_back(int16_t(std::lround(std::clamp(x, -1.f, 1.f) * 32767)));
    }
    m.lacher();
    DWORD fait = 0;
    const DWORD octets = DWORD(v.size() * 2);
    g_trames += int64_t(v.size() / 2);
    return WriteFile(g_wav, v.data(), octets, &fait, nullptr) && fait == octets;
}
inline void enTeteSon() {
    struct { char riff[4]; uint32_t t; char wave[8]; uint32_t seize; uint16_t pcm, voies; uint32_t hz, debit; uint16_t bloc, bits; char data[4]; uint32_t n; } e{
        {'R', 'I', 'F', 'F'}, 0, {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}, 16, 1, 2, ecoute::HZ, ecoute::HZ * 4, 4, 16, {'d', 'a', 't', 'a'}, 0};
    static_assert(sizeof e == 44);
    e.n = uint32_t(g_trames * 4), e.t = e.n + 36;
    DWORD n;
    SetFilePointer(g_wav, 0, nullptr, FILE_BEGIN), WriteFile(g_wav, &e, sizeof e, &n, nullptr), SetFilePointer(g_wav, 0, nullptr, FILE_END);
}

// ---------------------------------------------------------------- l'export
inline std::wstring g_vers;              // le film voulu
inline std::atomic<bool> g_dit{false};   // la panne a été dite
inline std::atomic<bool> g_ouvert{false};
inline ULONGLONG g_quand, g_debut;
inline long g_longueur;                  // où finit le passage en cours
inline bool g_apercu = false;             // on ne fait qu'une image, pour la montrer
inline std::vector<uint8_t> g_vue;       // cette image
inline int g_tourVue = 0;
inline std::wstring vue_(int n) { return dossier + L"\\apercu" + std::to_wstring(n) + L".bmp"; }
inline std::wstring image_() { return dossier + L"\\image.mp4"; }
inline std::wstring son_() { return dossier + L"\\son.wav"; }

inline void ranger() {
    if (g_wav != INVALID_HANDLE_VALUE) CloseHandle(g_wav), g_wav = INVALID_HANDLE_VALUE;
    DeleteFileW(image_().c_str()), DeleteFileW(son_().c_str());
    std::lock_guard<std::mutex> g(g_verrou);
    g_passe.reset(), g_moteur.reset(), g_trames = 0, g_fond.fermer();
}
inline void rater(const std::string& m) {
    if (g_dit.exchange(true)) return;
    if (journal) journal(L"export arrêté : " + large(m));
    dire("rate " + m);
}
/// De ce que veulent les vidéos (NV12) à une image que la page sait montrer.
inline bool ecrireVue(const std::wstring& ou) {
    const int l = film::g_r.l, h = film::g_r.h;
    const size_t ligne = (size_t(l) * 3 + 3) & ~size_t(3), n = ligne * size_t(h);
    if (g_vue.size() != size_t(l) * size_t(h) * 3 / 2) return false;
#pragma pack(push, 1)
    struct { uint16_t bm = 0x4D42; uint32_t taille; uint32_t rien = 0, debut = 54, quarante = 40; int32_t l, h; uint16_t plans = 1, bits = 24; uint32_t suite[6]{}; } e;
#pragma pack(pop)
    static_assert(sizeof e == 54);
    e.taille = uint32_t(54 + n), e.l = l, e.h = h;
    std::vector<uint8_t> o(54 + n);
    memcpy(o.data(), &e, 54);
    const auto borne = [](float v) { return uint8_t(std::clamp(v + 0.5f, 0.f, 255.f)); };
    for (int y = 0; y < h; y++) {
        const uint8_t *yy = g_vue.data() + size_t(y) * size_t(l), *uv = g_vue.data() + size_t(l) * size_t(h) + size_t(y / 2) * size_t(l);
        uint8_t* d = o.data() + 54 + size_t(h - 1 - y) * ligne;  // la première ligne du fichier est celle du bas
        for (int x = 0; x < l; x++) {
            const float g = (float(yy[x]) - 16) * 1.16438f, u = float(uv[x & ~1]) - 128, v = float(uv[x | 1]) - 128;
            *d++ = borne(g + 2.1124f * u), *d++ = borne(g - 0.21325f * u - 0.53291f * v), *d++ = borne(g + 1.79274f * v);
        }
    }
    const HANDLE f = CreateFileW(ou.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD fait = 0;
    const BOOL ok = WriteFile(f, o.data(), DWORD(o.size()), &fait, nullptr);
    return CloseHandle(f), ok && fait == o.size();
}
/// Fil des images d'un aperçu.
inline void suivreVue() {
    if (film::g_rate) return rater(film::g_erreur);
    if (film::g_tourne || !g_longueur || film::g_ecrites < g_longueur || g_dit.exchange(true)) return;
    g_finition = std::thread([] {  // ce fil-ci s'arrête avec l'export : un autre finit
        film::fermer();
        const int n = g_tourVue ^= 1;
        const bool ok = ecrireVue(vue_(n));
        g_ouvert = false, g_apercu = false, g_vue = {};
        dire(ok ? "vu apercu" + std::to_string(n) + ".bmp" : "rate l’aperçu n’a pas pu être écrit");
    });
}
/// Fil des images, après chacune et quand rien n'arrive.
inline void suivre() {
    if (film::g_rate) {
        std::string m = film::g_erreur, x;
        if (m == "la vidéo n’a pas pu être écrite" && g_codeur.p.hProcess && !g_codeur.finir(x)) m = x;
        return rater(m);
    }
    const long n = film::g_ecrites;
    if (const ULONGLONG t = GetTickCount64(); t - g_quand >= 100) g_quand = t, dire("avance " + std::to_string(n) + (film::g_charge ? " charge" : ""));
    std::unique_ptr<Passe> p;
    {
        std::lock_guard<std::mutex> g(g_verrou);
        if (g_passe && !film::g_tourne && n >= g_longueur) p = std::move(g_passe);
    }
    if (!p) return;
    if (g_avecSon && !melanger(*p)) return film::rater("le son n’a pas pu être écrit (disque plein ?)");
    if (journal) {
        wchar_t t[240];
        swprintf_s(t, L"export : %ld images écrites en %.1f s ; %ld attentes, %ld images du jeu sautées, %ld vues deux fois, %ld refaites", n, double(GetTickCount64() - g_debut) / 1000, long(film::g_attentes), long(film::g_trous), long(film::g_doubles), long(film::g_videes));
        journal(t);
        if (film::g_sansRepere) swprintf_s(t, L"export : %ld images affichées sans repère, %ld écartées", long(film::g_sansRepere), long(film::g_ecartees)), journal(t);
        if (cadence::g_secours) swprintf_s(t, L"export : mode de secours, un passage toutes les %.1f images du jeu", cadence::g_rythme), journal(t);
        if (film::g_reprises) swprintf_s(t, L"export : une autre caméra a pris l'image %ld fois, instants refaits", long(film::g_reprises)), journal(t);
    }
    dire("passe " + std::to_string(n));
}
inline void annuler() {
    if (g_finition.joinable()) g_finition.join();
    if (!g_ouvert.exchange(false)) return;
    g_dit = true;
    if (g_codeur.p.hProcess) TerminateProcess(g_codeur.p.hProcess, 1);  // d'abord : le fil des images attend peut-être qu'il lise
    film::fermer(), g_codeur.fermer(true);
    if (g_finition.joinable()) g_finition.join();
    ranger();
    if (journal && !g_apercu) journal(L"export annulé");
    g_apercu = false;
}
inline bool vont(const film::Reglages& r) {
    return r.l >= 64 && r.h >= 64 && r.l <= 8192 && r.h <= 8192 && r.l % 4 == 0 && r.h % 2 == 0 && r.ips >= 1 && r.ips <= 240 && r.cote >= 1 && r.cote <= 4 && r.repos >= 1 && r.gardees >= 1 && r.gardees <= r.repos && r.pose >= 0 &&
           r.sous >= 0 && r.sous <= 256 && (!r.sous || (r.expo >= r.sous && r.ouvertes() <= film::OUVERTES && r.ouvert > 0.001f && r.ouvert <= 1));
}
/// Une seule image, telle qu'elle sera dans la vidéo. Le passage qui suit la donne : sa dernière.
inline void apercu(const film::Reglages& r) {
    annuler();
    g_dit = false, g_debut = GetTickCount64(), g_longueur = 0;
    if (!vont(r)) return rater("ces réglages ne vont pas");
    CreateDirectoryW(dossier.c_str(), nullptr);
    g_ouvert = g_apercu = true;
    if (!film::ouvrir(r, [](const uint8_t* i, size_t n) { return g_vue.assign(i, i + n), true; }, suivreVue)) return rater(film::g_erreur), annuler();
    dire(compteur::g_reste ? "compteur 0" : "compteur 1");
    dire("ouvert");
}
/// Le DLSS coupé tant que la page est là ; ses images d'aperçu partent avec elle.
inline void couperDlss(bool oui) {
    if (oui) {
        const bool mis = natif::mettre();
        if (journal && !mis) journal(L"export : le DLSS ne se laisse pas couper dans cette version de tequila");
        dire(compteur::possible() ? "compteur 1" : "compteur 0");
        dire(cadence::g_secours ? "rythme 0" : "rythme 1");
        return dire(mis ? "natif 1" : "natif 0");
    }
    if (!g_ouvert) neuronal::rendre(), natif::rendre(), compteur::rendre();
    for (int i : {0, 1}) DeleteFileW(vue_(i).c_str());
}
inline void ouvrir(const film::Reglages& r, const std::string& codec, uint32_t debit, bool son, const std::wstring& vers) {
    annuler();
    g_dit = false, g_vers = vers, g_avecSon = son, g_quand = 0, g_debut = GetTickCount64();
    if (!vont(r)) return rater("ces réglages ne vont pas");
    if (vers.size() < 5 || GetFileAttributesW(vers.c_str()) != INVALID_FILE_ATTRIBUTES) return rater("une vidéo de ce nom existe déjà");
    CreateDirectoryW(dossier.c_str(), nullptr);
    ranger();
    g_wav = CreateFileW(son_().c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (g_wav == INVALID_HANDLE_VALUE) return rater("le dossier de ViceCut ne laisse pas écrire");
    enTeteSon();
    if (son && !g_fond.ouvrir(dossier.substr(0, dossier.rfind(L'\\')) + L"\\musiques")) return ranger(), rater("le fichier d’une musique du film a disparu");
    wchar_t o[600];
    swprintf_s(o, L"ecrire \"%s\" %d %d %d %S %u%s", image_().c_str(), r.l, r.h, int(r.ips), codec.c_str(), debit, r.couchee ? L" couchee" : L"");
    if (!g_codeur.lancer(o, true)) return ranger(), rater("le programme qui écrit la vidéo ne se lance pas");
    g_ouvert = true;
    if (!film::ouvrir(r, [](const uint8_t* i, size_t n) { return g_codeur.ecrire(i, n); }, suivre)) return rater(film::g_erreur), annuler();
    dire(compteur::g_reste ? "compteur 0" : "compteur 1");
    dire(cadence::g_secours ? "rythme 0" : "rythme 1");
    if (journal && cadence::g_secours) journal(std::wstring(L"export en mode de secours, ViceCut ne passe pas à chaque image du jeu : ") + rythme::g_pourquoi);
    if (journal) {
        wchar_t t[300];
        const wchar_t* s = son ? L"" : L", sans le son";
        if (r.sous) swprintf_s(t, L"export : %d × %d, %g images/s, %S à %.0f Mb/s ; flou, %d instants par image, %d gardés, ouvert %.2f, %d × %d décalages%s", r.l, r.h, r.ips, codec.c_str(), debit / 1e6, r.sous, r.expo, r.ouvert, r.cote, r.cote, s);
        else swprintf_s(t, L"export : %d × %d, %g images/s, %S à %.0f Mb/s ; pose %d, %d × %d décalages, %d images chacun dont %d gardées%s", r.l, r.h, r.ips, codec.c_str(), debit / 1e6, r.pose, r.cote, r.cote, r.repos, r.gardees, s);
        journal(t);
        swprintf_s(t, L"export : DLSS %s, images générées coupées", natif::g_mis ? L"coupé" : L"laissé comme il est (tequila différent)");
        journal(t);
    }
    dire("ouvert");
}
/// Les images suivantes, prises dans le clip ouvert : les CHAUFFE premiers instants mettent la scène en route sans être gardés.
inline void passage(std::vector<double> t, int chauffe, std::vector<float> viseur, std::vector<float> voile) {
    if (!g_ouvert || t.size() <= size_t(std::max(0, chauffe)) || chauffe < 0) return;
    auto p = std::make_unique<Passe>();
    {
        std::lock_guard<std::mutex> g(ecoute::g_verrou);
        if (ecoute::g_bande) p->b = copie(*ecoute::g_bande);
        if (ecoute::g_ajouts) for (const ecoute::Ajout& x : *ecoute::g_ajouts) p->a.push_back({copie(*x.b), x.a, x.de, x.fin, x.rang});
    }
    if (!p->b) p->b = std::make_shared<ecoute::Bande>();
    p->t.assign(t.begin() + chauffe, t.end()), p->o.resize(p->t.size()), p->premiere = film::g_decidees;
    {
        std::lock_guard<std::mutex> g(g_verrou);
        g_longueur = p->premiere + long(p->t.size()), g_passe = std::move(p);
    }
    film::passage(std::move(t), chauffe, std::move(viseur), std::move(voile));
}
/// Toutes les images sont là : on ferme la vidéo, puis on y met le son.
inline void finir() {
    if (!g_ouvert || g_apercu) return;
    if (g_finition.joinable()) g_finition.join();
    g_finition = std::thread([] {
        film::fermer();
        std::string m;
        bool ok = g_codeur.finir(m);
        enTeteSon(), CloseHandle(g_wav), g_wav = INVALID_HANDLE_VALUE;
        if (ok) {
            wchar_t o[1400];
            swprintf_s(o, L"joindre \"%s\" \"%s\" \"%s\" %d %d", image_().c_str(), g_avecSon ? son_().c_str() : L"-", g_vers.c_str(), film::g_r.couchee ? film::g_r.h : film::g_r.l, film::g_r.couchee ? film::g_r.l : film::g_r.h);
            ok = g_codeur.lancer(o, false) ? g_codeur.finir(m) : (m = "le programme qui écrit la vidéo ne se lance pas", false);
        }
        g_ouvert = false, ranger();
        if (!ok) return rater(m);
        WIN32_FILE_ATTRIBUTE_DATA f{};
        GetFileAttributesExW(g_vers.c_str(), GetFileExInfoStandard, &f);
        const uint64_t taille = uint64_t(f.nFileSizeHigh) << 32 | f.nFileSizeLow;
        if (journal) journal(L"export fini en " + std::to_wstring((GetTickCount64() - g_debut) / 1000) + L" s : " + g_vers + L" (" + std::to_wstring(taille >> 20) + L" Mo)");
        dire("fini " + std::to_string(taille) + "|" + etroit(g_vers));
    });
}
inline void ordre(const std::string& a) {
    std::lock_guard<std::mutex> un(g_menees);
    const size_t barre = a.find('|');
    std::istringstream s(a.substr(0, barre));
    std::string o, codec;
    s >> o;
    if (o == "taille") return dire("taille " + std::to_string(tailleJeu(false)) + " " + std::to_string(tailleJeu(true)));
    if (o == "musique") {
        if (!g_fond.lire(s)) rater("les musiques du film ne se lisent pas");
        std::lock_guard<std::mutex> g(ecoute::g_verrou);
        g_fond.effets = ecoute::g_timbres;
        return;
    }
    if (o == "ouvrir" && barre != std::string::npos) {
        film::Reglages r;
        uint32_t debit = 0;
        int son = 1;
        s >> r.l >> r.h >> r.ips >> codec >> debit >> r.pose >> r.cote >> r.repos >> r.gardees >> r.net >> son >> r.sous >> r.expo >> r.ouvert;
        const bool lus = !s.fail();
        if (!(s >> r.couchee)) r.couchee = 0;
        if (!lus || (codec != "h264" && codec != "hevc") || debit < 100000) return rater("ces réglages ne vont pas");
        ouvrir(r, codec, debit, son != 0, large(a.substr(barre + 1)));
    } else if (o == "apercu") {
        film::Reglages r;
        s >> r.l >> r.h >> r.ips >> r.pose >> r.cote >> r.repos >> r.gardees >> r.net >> r.sous >> r.expo >> r.ouvert;
        if (s.fail()) return rater("ces réglages ne vont pas");
        apercu(r);
    } else if (o == "natif") {
        int n = 0;
        s >> n, couperDlss(n != 0);
    } else if (o == "dlss5") {  // dlss5 <intensité en %> ; 0 : comme le joueur l'a réglé
        int n = 0;
        s >> n;
        if (n <= 0) return void(neuronal::rendre());
        const bool mis = neuronal::mettre(float(n) / 100);
        if (journal && !mis) journal(L"export : le DLSS 5 ne se laisse pas allumer dans cette version de tequila");
        dire(mis ? "dlss5 1" : "dlss5 0");
    } else if (o == "passage") {
        int chauffe = 0;
        std::vector<double> t;
        std::vector<float> v, w;
        s >> chauffe;
        for (double x; s >> x;) t.push_back(std::max(0.0, x));
        if (barre != std::string::npos) {
            const size_t deux = a.find('|', barre + 1);
            std::istringstream q(a.substr(barre + 1, deux == std::string::npos ? deux : deux - barre - 1)), k(deux == std::string::npos ? "" : a.substr(deux + 1));
            for (float x; q >> x;) v.push_back(std::clamp(x, 0.f, 1.f));
            for (float x; k >> x;) w.push_back(std::clamp(x, -1.f, 1.f));
        }
        passage(std::move(t), chauffe, std::move(v), std::move(w));
    } else if (o == "finir") finir();
    else if (o == "annuler") annuler();
}
}  // namespace video
