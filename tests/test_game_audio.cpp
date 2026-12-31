// Essai de core\game_audio.h : ce programme joue un son à peine audible (-54 dB) entre 1 s et 2 s, se capture lui-même et
// vérifie que le fichier dure 3 s et que le son y est au bon moment. Puis la sourdine : coupée, rendue.
#include "../core/game_audio.h"

#include <cmath>
#include <cstdio>

int main() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    son::journal = [](const std::wstring& m) { wprintf(L"%ls\n", m.c_str()); };
    wchar_t d[MAX_PATH];
    GetTempPathW(MAX_PATH, d);
    const std::wstring f = std::wstring(d) + L"vicecut-essai-son.wav";
    LARGE_INTEGER fq, t0, t;
    QueryPerformanceFrequency(&fq), QueryPerformanceCounter(&t0);
    auto depuis = [&] { QueryPerformanceCounter(&t); return double(t.QuadPart - t0.QuadPart) / double(fq.QuadPart); };
    son::Capture c;
    c.commencer(f, t0.QuadPart);

    son::Com<IMMDeviceEnumerator> e;
    son::Com<IMMDevice> s;
    son::Com<IAudioClient> a;
    son::Com<IAudioRenderClient> r;
    WAVEFORMATEX w{WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0};
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), e.vide());
    if (FAILED(e->GetDefaultAudioEndpoint(eRender, eConsole, &s.p)) || FAILED(s->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, a.vide())) ||
        FAILED(a->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM, 1000000, 0, &w, nullptr)) || FAILED(a->GetService(__uuidof(IAudioRenderClient), r.vide())))
        return puts("pas de sortie audio"), 1;
    UINT32 taille = 0, reste;
    a->GetBufferSize(&taille);
    while (depuis() < 1) Sleep(1);
    a->Start();
    for (int k = 0; depuis() < 2; Sleep(5)) {
        a->GetCurrentPadding(&reste);
        const UINT32 n = taille - reste;
        BYTE* b;
        if (!n || FAILED(r->GetBuffer(n, &b))) continue;
        for (UINT32 i = 0; i < n; i++, k++) reinterpret_cast<int16_t*>(b)[2 * i] = reinterpret_cast<int16_t*>(b)[2 * i + 1] = int16_t(64 * std::sin(k * 0.0576));
        r->ReleaseBuffer(n, 0);
    }
    a->Stop();
    const int muets = son::sourdine(true);
    int coupe = -1, rendu = -1;
    son::Com<ISimpleAudioVolume> v;
    BOOL m = FALSE;
    if (SUCCEEDED(a->GetService(__uuidof(ISimpleAudioVolume), v.vide()))) v->GetMute(&m), coupe = m;
    son::sourdine(false);
    if (v.p) v->GetMute(&m), rendu = m;
    while (depuis() < 3) Sleep(1);
    QueryPerformanceCounter(&t);
    c.finir(t.QuadPart);

    HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    std::vector<int16_t> o(48000 * 2 * 5);
    DWORD n = 0;
    SetFilePointer(h, 44, nullptr, FILE_BEGIN);
    if (!ReadFile(h, o.data(), DWORD(o.size() * 2), &n, nullptr)) n = 0;
    CloseHandle(h), DeleteFileW(f.c_str());
    int premier = -1, dernier = -1;
    for (int i = 0; i < int(n / 4); i++) if (std::abs(o[size_t(i) * 2]) > 8) { if (premier < 0) premier = i; dernier = i; }
    printf("durée %.3f s, son de %.3f à %.3f s, pistes coupées %d, coupée %d, rendue %d\n", n / 4 / 48000.0, premier / 48000.0, dernier / 48000.0, muets, coupe, rendu);
    const bool ok = std::fabs(n / 4 / 48000.0 - 3) < 0.05 && premier > 48000 * 0.95 && premier < 48000 * 1.15 && dernier > 48000 * 1.8 && dernier < 48000 * 2.2 && coupe == 1 && rendu == 0;
    puts(ok ? "BON" : "RATÉ");
    return !ok;
}
