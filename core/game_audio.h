// Le son du jeu, gardé pendant l'enregistrement dans prises\<date>.wav (48 kHz, stéréo, 16 bits), calé sur le début de la
// prise. Windows sait donner le son d'un seul programme (« process loopback », Windows 10 2004 et plus) : ni la musique
// de l'utilisateur ni un appel en cours ne sont dans la prise.
//
// Pendant que l'éditeur est ouvert, le jeu (ralenti mille fois) est coupé dans le mélangeur de Windows. Windows retient ce
// réglage d'une fois sur l'autre : un fichier témoin permet de rendre le son au lancement suivant si le jeu s'est arrêté net.
#pragma once
#include <windows.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <audiopolicy.h>
#include <mmdeviceapi.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#pragma comment(lib, "mmdevapi.lib")
#pragma comment(lib, "ole32.lib")

namespace son {
inline void (*journal)(const std::wstring&);
constexpr int HZ = 48000, TRAME = 4;  // octets par trame : deux voies de 16 bits

template <class T>
struct Com {
    T* p = nullptr;
    Com() = default;
    Com(const Com&) = delete;
    ~Com() { if (p) p->Release(); }
    T* operator->() const { return p; }
    void** vide() { return reinterpret_cast<void**>(&p); }
};

/// La réponse de Windows à la demande de capture.
struct Attente : IActivateAudioInterfaceCompletionHandler, IAgileObject {
    std::atomic<ULONG> n{1};
    HANDLE pret = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    virtual ~Attente() { CloseHandle(pret); }
    STDMETHODIMP QueryInterface(REFIID i, void** o) override {
        if (i == __uuidof(IUnknown) || i == __uuidof(IActivateAudioInterfaceCompletionHandler)) *o = static_cast<IActivateAudioInterfaceCompletionHandler*>(this);
        else if (i == __uuidof(IAgileObject)) *o = static_cast<IAgileObject*>(this);
        else return *o = nullptr, E_NOINTERFACE;
        return AddRef(), S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return ++n; }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG r = --n;
        if (!r) delete this;
        return r;
    }
    STDMETHODIMP ActivateCompleted(IActivateAudioInterfaceAsyncOperation*) override { return SetEvent(pret), S_OK; }
};

struct Capture {
    std::thread fil;
    HANDLE stop = nullptr;
    std::wstring chemin;
    LONGLONG t0 = 0;      // le début de la prise (QueryPerformanceCounter)
    std::atomic<LONGLONG> t1{0};  // sa fin

    static void entete(HANDLE h, uint32_t octets) {
#pragma pack(push, 1)
        struct { char riff[4]; uint32_t t; char wave[8]; uint32_t n; uint16_t pcm, voies; uint32_t hz, debit; uint16_t trame, bits; char data[4]; uint32_t o; } e{
            {'R', 'I', 'F', 'F'}, 36 + octets, {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '}, 16, 1, 2, HZ, HZ * TRAME, TRAME, 16, {'d', 'a', 't', 'a'}, octets};
#pragma pack(pop)
        DWORD n;
        SetFilePointer(h, 0, nullptr, FILE_BEGIN);
        WriteFile(h, &e, sizeof e, &n, nullptr);
    }
    static HRESULT ouvrir(IAudioClient** c) {
        AUDIOCLIENT_ACTIVATION_PARAMS p{};
        p.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
        p.ProcessLoopbackParams.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
        p.ProcessLoopbackParams.TargetProcessId = GetCurrentProcessId();
        PROPVARIANT v{};
        v.vt = VT_BLOB, v.blob.cbSize = sizeof p, v.blob.pBlobData = reinterpret_cast<BYTE*>(&p);
        auto a = new Attente;
        Com<IActivateAudioInterfaceAsyncOperation> op;
        HRESULT h = ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &v, a, &op.p);
        if (SUCCEEDED(h)) {
            h = E_FAIL;
            HRESULT r = E_FAIL;
            Com<IUnknown> u;
            if (WaitForSingleObject(a->pret, 3000) == WAIT_OBJECT_0 && SUCCEEDED(op->GetActivateResult(&r, &u.p)) && SUCCEEDED(h = r))
                h = u->QueryInterface(__uuidof(IAudioClient), reinterpret_cast<void**>(c));
        }
        a->Release();
        return h;
    }

    std::wstring capter() {  // rend la raison d'un échec, vide sinon
        Com<IAudioClient> c;
        HRESULT h = ouvrir(&c.p);
        auto raison = [&](const wchar_t* ou) { wchar_t t[80]; swprintf_s(t, L"%s (%08x)", ou, unsigned(h)); return std::wstring(t); };
        if (FAILED(h)) return raison(L"Windows ne donne pas le son du jeu");
        WAVEFORMATEX f{WAVE_FORMAT_PCM, 2, HZ, HZ * TRAME, TRAME, 16, 0};
        h = c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM, 2000000, 0, &f, nullptr);
        if (FAILED(h)) return raison(L"format refusé");
        HANDLE la = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        Com<IAudioCaptureClient> k;
        if (FAILED(h = c->SetEventHandle(la)) || FAILED(h = c->GetService(__uuidof(IAudioCaptureClient), k.vide())) || FAILED(h = c->Start())) return CloseHandle(la), raison(L"capture refusée");
        HANDLE w = CreateFileW(chemin.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (w == INVALID_HANDLE_VALUE) return CloseHandle(la), L"fichier impossible à créer";
        entete(w, 0);
        LARGE_INTEGER fq, q;
        QueryPerformanceFrequency(&fq);
        LONGLONG ecrites = 0;      // trames dans le fichier
        std::vector<int16_t> s;
        const std::vector<char> blanc(HZ / 10 * TRAME, 0);
        DWORD n;
        auto silence = [&](LONGLONG trames) {
            for (; trames > 0; trames -= HZ / 10) {
                const LONGLONG m = trames < HZ / 10 ? trames : HZ / 10;
                WriteFile(w, blanc.data(), DWORD(m * TRAME), &n, nullptr), ecrites += m;
            }
        };
        auto ou = [&](LONGLONG t) { return LONGLONG(double(t - t0) * HZ / double(fq.QuadPart)); };
        HANDLE hs[]{stop, la};
        // Un en-tête à jour chaque seconde : même coupé net, le fichier se lit.
        for (LONGLONG dit = 0;;) {
            const DWORD r = WaitForMultipleObjects(2, hs, FALSE, 200);
            UINT32 t = 0;
            while (SUCCEEDED(k->GetNextPacketSize(&t)) && t) {
                BYTE* d;
                DWORD drapeaux;
                UINT64 pos = 0, quand = 0;
                if (FAILED(k->GetBuffer(&d, &t, &drapeaux, &pos, &quand))) break;
                // Où ce morceau tombe dans la prise : Windows date sa première trame (en centaines de ns), sinon il vient de finir.
                QueryPerformanceCounter(&q);
                LONGLONG a = quand ? ou(LONGLONG(double(quand) * double(fq.QuadPart) / 1e7)) : ou(q.QuadPart) - t;
                const LONGLONG ecart = a - ecrites;
                UINT32 saute = 0;
                if (ecart > HZ / 25) silence(ecart);                                  // rien ne sonnait : Windows ne donne alors rien
                else if (ecart < -HZ / 25) saute = UINT32(-ecart < t ? -ecart : t);   // d'avant la prise, ou en trop
                if (drapeaux & AUDCLNT_BUFFERFLAGS_SILENT) silence(t - saute);
                else WriteFile(w, d + saute * TRAME, (t - saute) * TRAME, &n, nullptr), ecrites += t - saute;
                k->ReleaseBuffer(t);
            }
            if (ecrites - dit > HZ) {
                dit = ecrites;
                const LARGE_INTEGER fin{.QuadPart = 0};
                entete(w, uint32_t(ecrites * TRAME));
                SetFilePointerEx(w, fin, nullptr, FILE_END);
            }
            if (r == WAIT_OBJECT_0) break;
        }
        c->Stop();
        if (t1) {  // la même longueur que la prise
            const LONGLONG fin = ou(t1);
            if (ecrites < fin) silence(fin - ecrites);
            else if (ecrites > fin && fin > 0) {
                LARGE_INTEGER x{.QuadPart = 44 + fin * TRAME};
                SetFilePointerEx(w, x, nullptr, FILE_BEGIN), SetEndOfFile(w), ecrites = fin;
            }
        }
        entete(w, uint32_t(ecrites * TRAME));
        CloseHandle(w), CloseHandle(la);
        return L"";
    }

    void commencer(const std::wstring& ou, LONGLONG debut) {
        chemin = ou, t0 = debut, t1 = 0;
        stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        fil = std::thread([this] {
            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            const std::wstring r = capter();
            CoUninitialize();
            if (!r.empty() && journal) journal(L"son de la prise : " + r);
        });
    }
    void finir(LONGLONG fin) {
        if (!stop) return;
        t1 = fin;
        SetEvent(stop);
        if (fil.joinable()) fil.join();
        CloseHandle(stop), stop = nullptr;
    }
};

// ---------------------------------------------------------------- le silence du jeu pendant l'édition
inline std::wstring temoin;                              // le fichier « le son est coupé »
inline std::mutex verrou;
inline bool coupe;
/// La piste que ViceCut ouvre lui-même (film_audio.h) : jamais coupée avec le jeu. On la reconnaît à ce numéro, que Windows met dans son nom : une liste tenue
/// en mémoire était vide après un rechargement du mod.
constexpr GUID NOUS{0x6f1d3c52, 0x9a41, 0x4e0b, {0x8c, 0x27, 0x51, 0x0e, 0xb7, 0x3a, 0x9d, 0x14}};
constexpr wchar_t NOUS_ECRIT[] = L"6f1d3c52-9a41-4e0b-8c27-510eb73a9d14";
inline bool notre(IAudioSessionControl2* c) {
    LPWSTR i = nullptr;
    if (FAILED(c->GetSessionInstanceIdentifier(&i))) return false;
    std::wstring n = i;
    CoTaskMemFree(i);
    for (wchar_t& x : n) if (x >= L'A' && x <= L'Z') x += 32;
    return n.find(NOUS_ECRIT) != n.npos;
}

/// Coupe ou rend le son de ce programme (toutes ses pistes dans le mélangeur, sur toutes les sorties). Rend leur nombre. La nôtre s'entend toujours.
/// REMIS : combien de pistes du jeu, et combien des nôtres, n'étaient pas comme il faut.
inline int sourdine(bool oui, int* remis = nullptr) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    int n = 0;
    {
        Com<IMMDeviceEnumerator> e;
        Com<IMMDeviceCollection> l;
        UINT nb = 0;
        if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), e.vide())) &&
            SUCCEEDED(e->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &l.p)))
            l->GetCount(&nb);
        for (UINT i = 0; i < nb; i++) {
            Com<IMMDevice> d;
            Com<IAudioSessionManager2> m;
            Com<IAudioSessionEnumerator> s;
            int k = 0;
            if (FAILED(l->Item(i, &d.p)) || FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, m.vide())) ||
                FAILED(m->GetSessionEnumerator(&s.p)) || FAILED(s->GetCount(&k)))
                continue;
            for (int j = 0; j < k; j++) {
                Com<IAudioSessionControl> c;
                Com<IAudioSessionControl2> c2;
                Com<ISimpleAudioVolume> v;
                DWORD pid = 0;
                if (FAILED(s->GetSession(j, &c.p)) || FAILED(c->QueryInterface(__uuidof(IAudioSessionControl2), c2.vide())) ||
                    FAILED(c2->GetProcessId(&pid)) || pid != GetCurrentProcessId() || FAILED(c->QueryInterface(__uuidof(ISimpleAudioVolume), v.vide())))
                    continue;
                const bool nous = notre(c2.p), veut = oui && !nous;
                BOOL muet = FALSE;
                if (FAILED(v->GetMute(&muet))) continue;
                if (bool(muet) != veut && SUCCEEDED(v->SetMute(veut, nullptr)) && remis) remis[nous]++;
                n += !nous;
            }
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    return n;
}
/// Le jeu se tait (éditeur ouvert), ou reparle.
inline void taire(bool oui) {
    std::lock_guard<std::mutex> l(verrou);
    if (oui == coupe) return;
    if (oui) CloseHandle(CreateFileW(temoin.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
    coupe = oui;
    sourdine(oui);
    if (!oui) DeleteFileW(temoin.c_str());
}
/// Pendant l'édition, chaque seconde : le jeu est bien coupé, et la piste de ViceCut s'entend. Le, les deux étaient inversées : on n'entendait que la
/// partie en cours, de loin, à la place du clip. Un casque rallumé donne aussi au jeu une piste neuve, qui n'est pas coupée.
inline void veiller() {
    std::lock_guard<std::mutex> l(verrou);
    if (!coupe) return;
    int remis[2]{};
    sourdine(true, remis);
    static int dit = 0;
    if ((remis[0] || remis[1]) && journal && ++dit <= 20) journal(L"son remis d'aplomb pendant l'édition : " + std::to_wstring(remis[0]) + L" pistes du jeu s'entendaient, " + std::to_wstring(remis[1]) + L" de ViceCut étaient coupées");
}
/// Au départ : le jeu s'était arrêté pendant l'édition, Windows a gardé son son coupé. Le jeu a une piste par sortie et les
/// ouvre à des moments différents, chacune avec le réglage gardé : on les rend toutes, pendant trois minutes.
inline void reparer() {
    std::lock_guard<std::mutex> l(verrou);
    if (coupe || GetFileAttributesW(temoin.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    static int rendues = 0;
    static ULONGLONG debut = 0;
    const int n = sourdine(false);
    if (n > rendues) {
        if (journal) journal(L"son du jeu rendu (il était resté coupé), pistes : " + std::to_wstring(n));
        if (!rendues) debut = GetTickCount64();
        rendues = n;
    }
    if (rendues && GetTickCount64() - debut > 180000) DeleteFileW(temoin.c_str());
}
}  // namespace son
