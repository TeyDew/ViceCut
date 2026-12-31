// Écrit les vidéos de ViceCut, à part du jeu : s'il lui arrive quelque chose, le jeu n'en sait rien. Media Foundation, donc rien à installer : la carte
// graphique code l'image (NVENC, AMF ou Quick Sync, selon la carte), Windows le son.
//
//   ViceCutVideo ecrire <video.mp4> <largeur> <hauteur> <images par seconde> <h264|hevc> <bits par seconde>
//       lit les images sur l'entrée standard (NV12, bout à bout) jusqu'à ce qu'elle se ferme
//       couchee en plus : le fichier est tourné d'un quart de tour vers la droite (hauteur × largeur), pour un téléphone que l'on tient couché
//   ViceCutVideo joindre <video.mp4> <son.wav ou -> <film.mp4> <largeur> <hauteur>      l'image telle quelle, avec le son ; n'écrase jamais rien
//   ViceCutVideo dire <film.mp4>                                    ce qu'il y a dedans (essais)
//   ViceCutVideo extraire <film.mp4> <image> <image.nv12>           une image décodée (essais)
//   ViceCutVideo ecouter <film.mp4> <son.raw>                       le son décodé, 48 kHz, stéréo, 16 bits (essais)
//   ViceCutVideo musique <fichier> <musique.wav> <musique.json>    un son de l'ordinateur, prêt pour le montage (music.h)
//
// Il répond d'une ligne : « ok … » ou « erreur … », et rend 0 ou 1.
#include <windows.h>

#include <codecapi.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propvarutil.h>

#include "music.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace {
template <class T>
struct Com {
    T* p = nullptr;
    Com() = default;
    Com(const Com&) = delete;
    ~Com() { if (p) p->Release(); }
    T* operator->() const { return p; }
    operator T*() const { return p; }
    T** operator&() { if (p) p->Release(), p = nullptr; return &p; }
};
int rater(const char* quoi, HRESULT h) {
    printf("erreur %s (0x%08lX)\n", quoi, static_cast<unsigned long>(h));
    fflush(stdout);
    return 1;
}
#define VOIR(quoi, x) do { if (const HRESULT h_ = (x); FAILED(h_)) return rater(quoi, h_); } while (0)

/// Les couleurs de la télévision HD, comme les écrit core\shaders\export.hlsl. Sans le dire, un lecteur devine, et se trompe souvent.
void couleurs(IMFMediaType* t) {
    t->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
    t->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709);
    t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709);
    t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
    t->SetUINT32(MF_MT_VIDEO_CHROMA_SITING, MFVideoChromaSubsampling_MPEG2);
}
void sorte(IMFMediaType* t, const GUID& g, UINT32 l, UINT32 h, UINT32 ips) {
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), t->SetGUID(MF_MT_SUBTYPE, g);
    t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(t, MF_MT_FRAME_SIZE, l, h), MFSetAttributeRatio(t, MF_MT_FRAME_RATE, ips, 1), MFSetAttributeRatio(t, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    couleurs(t);
}
HRESULT ecrivain(const wchar_t* fichier, bool carte, IMFSinkWriter** w) {
    Com<IMFAttributes> a;
    MFCreateAttributes(&a, 4);
    a->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, carte);
    a->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4);
    Com<IMFByteStream> o;
    if (const HRESULT h = MFCreateFile(MF_ACCESSMODE_READWRITE, MF_OPENMODE_FAIL_IF_EXIST, MF_FILEFLAGS_NONE, fichier, &o); FAILED(h)) return h;
    return MFCreateSinkWriterFromURL(nullptr, o, a, w);
}
bool lireTout(HANDLE f, uint8_t* o, size_t n) {
    for (DWORD lu = 0; n; o += lu, n -= lu)
        if (!ReadFile(f, o, DWORD(std::min<size_t>(n, 1 << 20)), &lu, nullptr) || !lu) return false;
    return true;
}
LONGLONG quand(LONGLONG i, UINT32 ips) { return (i * 10000000 + ips / 2) / ips; }

/// Un quart de tour vers la droite : le haut de l'image part à droite. T : un point (1 octet de lumière, ou les 2 de la couleur). Par blocs : la mémoire se lit
/// en travers, et ligne à ligne une image 4K prendrait dix fois plus de temps.
template <class T>
void tourner(const T* de, T* vers, size_t l, size_t h) {
    constexpr size_t B = 32;
    for (size_t y0 = 0; y0 < h; y0 += B)
        for (size_t x0 = 0; x0 < l; x0 += B)
            for (size_t x = x0; x < std::min(l, x0 + B); x++)
                for (size_t y = y0; y < std::min(h, y0 + B); y++) vers[x * h + h - 1 - y] = de[y * l + x];
}

int ecrire(const wchar_t* fichier, UINT32 l, UINT32 h, UINT32 ips, bool hevc, UINT32 debit, bool couchee) {
    std::vector<uint8_t> droite(couchee ? size_t(l) * h * 3 / 2 : 0);  // l'image reçue, avant d'être tournée
    if (couchee) std::swap(l, h);
    Com<IMFSinkWriter> w;
    VOIR("le fichier ne s’ouvre pas", ecrivain(fichier, true, &w));
    Com<IMFMediaType> s, e;
    MFCreateMediaType(&s), MFCreateMediaType(&e);
    sorte(s, hevc ? MFVideoFormat_HEVC : MFVideoFormat_H264, l, h, ips), s->SetUINT32(MF_MT_AVG_BITRATE, debit);
    s->SetUINT32(MF_MT_VIDEO_PROFILE, hevc ? UINT32(eAVEncH265VProfile_Main_420_8) : UINT32(eAVEncH264VProfile_High));
    sorte(e, MFVideoFormat_NV12, l, h, ips), e->SetUINT32(MF_MT_DEFAULT_STRIDE, l), e->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    DWORD n = 0;
    VOIR("cette taille n’est pas acceptée", w->AddStream(s, &n));
    Com<IMFAttributes> r;
    MFCreateAttributes(&r, 6);
    r->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_PeakConstrainedVBR);
    r->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, debit), r->SetUINT32(CODECAPI_AVEncCommonMaxBitRate, UINT32(std::min<uint64_t>(uint64_t(debit) * 2, 800000000)));
    r->SetUINT32(CODECAPI_AVEncMPVGOPSize, ips * 2);
    r->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 100);
    if (FAILED(w->SetInputMediaType(n, e, r))) VOIR("la carte graphique ne sait pas coder cette taille à cette cadence", w->SetInputMediaType(n, e, nullptr));
    VOIR("le codage ne démarre pas", w->BeginWriting());
    const size_t taille = size_t(l) * h * 3 / 2;
    const HANDLE entree = GetStdHandle(STD_INPUT_HANDLE);
    printf("pret\n"), fflush(stdout);
    LONGLONG i = 0;
    for (;; i++) {
        Com<IMFMediaBuffer> m;
        Com<IMFSample> x;
        VOIR("plus de mémoire", MFCreateAlignedMemoryBuffer(DWORD(taille), MF_64_BYTE_ALIGNMENT, &m));
        BYTE* o = nullptr;
        m->Lock(&o, nullptr, nullptr);
        const bool lu = lireTout(entree, couchee ? droite.data() : o, taille);
        if (lu && couchee) {
            tourner(droite.data(), o, h, l);
            tourner(reinterpret_cast<const uint16_t*>(droite.data() + size_t(l) * h), reinterpret_cast<uint16_t*>(o + size_t(l) * h), h / 2, l / 2);
        }
        m->Unlock();
        if (!lu) break;
        m->SetCurrentLength(DWORD(taille));
        MFCreateSample(&x), x->AddBuffer(m), x->SetSampleTime(quand(i, ips)), x->SetSampleDuration(quand(i + 1, ips) - quand(i, ips));
        VOIR("l’image n’a pas pu être codée", w->WriteSample(n, x));
    }
    if (!i) return rater("aucune image", E_FAIL);
    VOIR("la vidéo n’a pas pu être terminée (disque plein ?)", w->Finalize());
    printf("ok %lld images\n", i);
    return 0;
}

struct Son {
    HANDLE f = INVALID_HANDLE_VALUE;
    uint32_t hz = 0, trames = 0, faites = 0;
    ~Son() { if (f != INVALID_HANDLE_VALUE) CloseHandle(f); }
    bool ouvrir(const wchar_t* p) {
        uint8_t e[44];
        f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        LARGE_INTEGER t{};
        if (f == INVALID_HANDLE_VALUE || !lireTout(f, e, 44) || memcmp(e + 36, "data", 4) || !GetFileSizeEx(f, &t)) return false;
        memcpy(&hz, e + 24, 4), trames = uint32_t((t.QuadPart - 44) / 4);
        return hz && trames;
    }
};
int joindre(const wchar_t* video, const wchar_t* wav, const wchar_t* film, UINT32 l, UINT32 h) {
    Com<IMFSourceReader> v;
    VOIR("la vidéo ne se relit pas", MFCreateSourceReaderFromURL(video, nullptr, &v));
    Com<IMFMediaType> t;
    VOIR("la vidéo est vide", v->GetNativeMediaType(DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0, &t));
    couleurs(t);
    // Un codeur arrondit sa taille au bloc (2160 lignes deviennent 2176) et garde la vraie à part : c'est elle que doit annoncer le fichier.
    MFSetAttributeSize(t, MF_MT_FRAME_SIZE, l, h);
    const std::wstring partiel = std::wstring(film) + L".partiel";
    DeleteFileW(partiel.c_str());
    Son son;
    const bool avecSon = son.ouvrir(wav);
    {
        Com<IMFSinkWriter> w;
        VOIR("le film ne peut pas être écrit dans ce dossier", ecrivain(partiel.c_str(), false, &w));
        DWORD iv = 0, is = 0;
        VOIR("la vidéo ne se recopie pas", w->AddStream(t, &iv));
        VOIR("la vidéo ne se recopie pas", w->SetInputMediaType(iv, t, nullptr));
        if (avecSon) {
            Com<IMFMediaType> a, p;
            MFCreateMediaType(&a), MFCreateMediaType(&p);
            for (IMFMediaType* x : {a.p, p.p}) {
                x->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), x->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, son.hz);
                x->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2), x->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            }
            a->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC), a->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000);
            p->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM), p->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4), p->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, son.hz * 4);
            VOIR("le son ne se code pas", w->AddStream(a, &is));
            VOIR("le son ne se code pas", w->SetInputMediaType(is, p, nullptr));
        }
        VOIR("le film ne démarre pas", w->BeginWriting());
        auto sonJusqua = [&](LONGLONG ou) -> HRESULT {
            while (avecSon && son.faites < son.trames && LONGLONG(son.faites) * 10000000 / son.hz <= ou) {
                const uint32_t n = std::min(son.hz / 10, son.trames - son.faites);
                Com<IMFMediaBuffer> m;
                Com<IMFSample> x;
                BYTE* o = nullptr;
                if (const HRESULT h = MFCreateMemoryBuffer(n * 4, &m); FAILED(h)) return h;
                m->Lock(&o, nullptr, nullptr);
                const bool lu = lireTout(son.f, o, n * 4);
                m->Unlock();
                if (!lu) return E_FAIL;
                const LONGLONG a = LONGLONG(son.faites) * 10000000 / son.hz, b = LONGLONG(son.faites + n) * 10000000 / son.hz;
                m->SetCurrentLength(n * 4), MFCreateSample(&x), x->AddBuffer(m), x->SetSampleTime(a), x->SetSampleDuration(b - a);
                if (const HRESULT h = w->WriteSample(is, x); FAILED(h)) return h;
                son.faites += n;
            }
            return S_OK;
        };
        LONGLONG fin = 0;
        long images = 0;
        for (;;) {
            DWORD drapeaux = 0;
            LONGLONG q = 0;
            Com<IMFSample> x;
            VOIR("la vidéo ne se relit pas jusqu’au bout", v->ReadSample(DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0, nullptr, &drapeaux, &q, &x));
            if (drapeaux & MF_SOURCE_READERF_ENDOFSTREAM) break;
            if (!x) continue;
            fin = std::max(fin, q), images++;
            VOIR("le son n’a pas pu être ajouté", sonJusqua(q));
            VOIR("le film n’a pas pu être écrit (disque plein ?)", w->WriteSample(iv, x));
        }
        VOIR("le son n’a pas pu être ajouté", sonJusqua(fin + 10000000));
        VOIR("le film n’a pas pu être terminé (disque plein ?)", w->Finalize());
        printf("%ld images, ", images);
    }
    if (!MoveFileExW(partiel.c_str(), film, MOVEFILE_WRITE_THROUGH)) {
        const HRESULT h = HRESULT_FROM_WIN32(GetLastError());
        DeleteFileW(partiel.c_str());
        return rater("un fichier de ce nom existe déjà", h);
    }
    printf("ok\n");
    return 0;
}

int dire(const wchar_t* film, LONGLONG voulue, const wchar_t* vers) {
    Com<IMFAttributes> a;
    MFCreateAttributes(&a, 2);
    a->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
    Com<IMFSourceReader> v;
    VOIR("le film ne s’ouvre pas", MFCreateSourceReaderFromURL(film, a, &v));
    Com<IMFMediaType> t;
    VOIR("pas d’image", v->GetNativeMediaType(DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0, &t));
    UINT32 l = 0, h = 0, n = 0, d = 1, debit = 0;
    GUID g{};
    MFGetAttributeSize(t, MF_MT_FRAME_SIZE, &l, &h), MFGetAttributeRatio(t, MF_MT_FRAME_RATE, &n, &d), t->GetUINT32(MF_MT_AVG_BITRATE, &debit), t->GetGUID(MF_MT_SUBTYPE, &g);
    if (vers) {
        Com<IMFMediaType> x;
        MFCreateMediaType(&x), x->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), x->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
        v->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE), v->SetStreamSelection(DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM), TRUE);
        VOIR("Windows ne sait pas relire ce format", v->SetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM), nullptr, x));
    }
    PROPVARIANT p;
    PropVariantInit(&p);
    v->GetPresentationAttribute(DWORD(MF_SOURCE_READER_MEDIASOURCE), MF_PD_DURATION, &p);
    LONGLONG images = 0, sons = 0, finSon = 0, avant = -1, pasMin = 1ll << 60, pasMax = 0;
    std::vector<LONGLONG> heures;
    for (int quel = 0; quel < (vers ? 1 : 2); quel++)
        for (;;) {
            DWORD drapeaux = 0;
            LONGLONG q = 0, duree = 0;
            Com<IMFSample> x;
            if (FAILED(v->ReadSample(DWORD(quel ? MF_SOURCE_READER_FIRST_AUDIO_STREAM : MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0, nullptr, &drapeaux, &q, &x)) || (drapeaux & MF_SOURCE_READERF_ENDOFSTREAM)) break;
            if (!x) continue;
            x->GetSampleDuration(&duree);
            if (quel) sons++, finSon = q + duree;
            else heures.push_back(q);
            if (!quel && vers && images == voulue) {
                Com<IMFMediaBuffer> m;
                Com<IMF2DBuffer> m2;
                BYTE* o = nullptr;
                LONG pas = 0;
                x->GetBufferByIndex(0, &m);
                FILE* f = nullptr;
                if (_wfopen_s(&f, vers, L"wb") || !f) return rater("l’image ne s’écrit pas", E_FAIL);
                if (SUCCEEDED(m->QueryInterface(IID_PPV_ARGS(&m2))) && SUCCEEDED(m2->Lock2D(&o, &pas))) {
                    UINT32 hauteur = h;  // la mémoire du décodeur peut être plus haute que l'image
                    if (DWORD tout = 0; SUCCEEDED(m->GetMaxLength(&tout)) && pas > 0) hauteur = std::max(h, UINT32(tout) / UINT32(pas) * 2 / 3);
                    Com<IMFMediaType> c;
                    if (UINT32 cl = 0, ch = 0; SUCCEEDED(v->GetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM), &c)) && SUCCEEDED(MFGetAttributeSize(c, MF_MT_FRAME_SIZE, &cl, &ch))) hauteur = ch;
                    for (UINT32 y = 0; y < h; y++) fwrite(o + LONGLONG(y) * pas, 1, l, f);
                    for (UINT32 y = 0; y < h / 2; y++) fwrite(o + LONGLONG(hauteur + y) * pas, 1, l, f);
                    m2->Unlock2D();
                }
                fclose(f);
                printf("ok image %lld a %.4f s\n", images, double(q) / 1e7);
                return 0;
            }
            if (!quel) images++;
        }
    std::sort(heures.begin(), heures.end());
    for (LONGLONG q : heures) { if (avant >= 0) pasMin = std::min(pasMin, q - avant), pasMax = std::max(pasMax, q - avant); avant = q; }
    const char* codec = g == MFVideoFormat_H264 ? "h264" : g == MFVideoFormat_HEVC || g == MFVideoFormat_HEVC_ES ? "hevc" : "?";
    printf("ok %s %ux%u %.3f images/s, %lld images de %.4f a %.4f s (ecarts %.3f a %.3f ms), %u kb/s, duree %.4f s, son %lld morceaux jusqu'a %.4f s\n", codec, l, h, double(n) / d, images,
           heures.empty() ? 0 : double(heures.front()) / 1e7, double(avant) / 1e7, double(pasMin) / 1e4, double(pasMax) / 1e4, debit / 1000, double(p.uhVal.QuadPart) / 1e7, sons, double(finSon) / 1e7);
    return 0;
}
int ecouter(const wchar_t* film, const wchar_t* vers) {
    Com<IMFSourceReader> v;
    Com<IMFMediaType> x;
    VOIR("le film ne s’ouvre pas", MFCreateSourceReaderFromURL(film, nullptr, &v));
    MFCreateMediaType(&x), x->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), x->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM), x->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    v->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE), v->SetStreamSelection(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE);
    VOIR("pas de son", v->SetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, x));
    FILE* f = nullptr;
    if (_wfopen_s(&f, vers, L"wb") || !f) return rater("le son ne s’écrit pas", E_FAIL);
    LONGLONG debut = -1;
    size_t n = 0;
    for (;;) {
        DWORD drapeaux = 0;
        LONGLONG q = 0;
        Com<IMFSample> s;
        VOIR("le son ne se décode pas", v->ReadSample(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &drapeaux, &q, &s));
        if (drapeaux & MF_SOURCE_READERF_ENDOFSTREAM) break;
        if (!s) continue;
        if (debut < 0) debut = q;
        Com<IMFMediaBuffer> m;
        BYTE* o = nullptr;
        DWORD t = 0;
        s->ConvertToContiguousBuffer(&m), m->Lock(&o, nullptr, &t), fwrite(o, 1, t, f), m->Unlock(), n += t / 4;
    }
    fclose(f);
    printf("ok %zu trames, la premiere a %.5f s\n", n, double(debut) / 1e7);
    return 0;
}
/// Tout ce que Windows sait lire (MP3, M4A, WAV, FLAC, OGG, WMA, ou le son d'une vidéo), jusqu'à douze minutes : la page le garde entier en mémoire.
int musiquer(const wchar_t* de, const wchar_t* wav, const wchar_t* fiche) {
    Com<IMFSourceReader> v;
    Com<IMFMediaType> x;
    VOIR("Windows ne sait pas lire ce fichier", MFCreateSourceReaderFromURL(de, nullptr, &v));
    MFCreateMediaType(&x), x->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), x->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    x->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16), x->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2), x->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, musique::HZ);
    x->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4), x->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, musique::HZ * 4);
    v->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    VOIR("il n’y a pas de son dans ce fichier", v->SetStreamSelection(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE));
    VOIR("Windows ne sait pas lire ce son", v->SetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, x));
    constexpr size_t MAX = size_t(musique::HZ) * 60 * 12 * 2;
    std::vector<int16_t> s;
    while (s.size() < MAX) {
        DWORD drapeaux = 0;
        LONGLONG q = 0;
        Com<IMFSample> e;
        VOIR("ce son est abîmé", v->ReadSample(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &drapeaux, &q, &e));
        if (e) {
            Com<IMFMediaBuffer> m;
            BYTE* o = nullptr;
            DWORD t = 0;
            VOIR("plus de mémoire", e->ConvertToContiguousBuffer(&m));
            m->Lock(&o, nullptr, &t);
            s.insert(s.end(), reinterpret_cast<int16_t*>(o), reinterpret_cast<int16_t*>(o) + t / 4 * 2);
            m->Unlock();
        }
        if (drapeaux & MF_SOURCE_READERF_ENDOFSTREAM) break;
    }
    if (s.size() > MAX) s.resize(MAX);
    const size_t n = s.size() / 2;
    if (n < size_t(musique::HZ) / 10) return rater("ce son est vide", E_FAIL);
    const musique::Analyse a = musique::analyser(s.data(), n);
    const std::string j = musique::enJson(a, n);
    const uint32_t octets = uint32_t(n * 4), e[11]{0x46464952, octets + 36, 0x45564157, 0x20746D66, 16, 2u << 16 | 1, musique::HZ, musique::HZ * 4, 16u << 16 | 4, 0x61746164, octets};
    FILE *f = nullptr, *g = nullptr;
    bool ok = !_wfopen_s(&f, wav, L"wb") && f && fwrite(e, 1, sizeof e, f) == sizeof e && fwrite(s.data(), 4, n, f) == n;
    if (f) ok = !fclose(f) && ok;
    ok = ok && !_wfopen_s(&g, fiche, L"wb") && g && fwrite(j.data(), 1, j.size(), g) == j.size();
    if (g) ok = !fclose(g) && ok;
    if (!ok) return DeleteFileW(wav), DeleteFileW(fiche), rater("la musique n’a pas pu être gardée (disque plein ?)", E_FAIL);
    printf("ok %.3f s, %zu basses\n", double(n) / musique::HZ, a.basses.size());
    return 0;
}
}  // namespace

int wmain(int n, wchar_t** a) {
    SetConsoleOutputCP(CP_UTF8);
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) || FAILED(MFStartup(MF_VERSION))) return rater("Media Foundation manque (Windows « N » sans le pack multimédia ?)", E_FAIL);
    const std::wstring o = n > 1 ? a[1] : L"";
    int r = 1;
    if (o == L"ecrire" && (n == 8 || (n == 9 && !wcscmp(a[8], L"couchee")))) r = ecrire(a[2], UINT32(_wtoi(a[3])), UINT32(_wtoi(a[4])), UINT32(_wtoi(a[5])), !_wcsicmp(a[6], L"hevc"), UINT32(_wtoi(a[7])), n == 9);
    else if (o == L"joindre" && n == 7) r = joindre(a[2], a[3], a[4], UINT32(_wtoi(a[5])), UINT32(_wtoi(a[6])));
    else if (o == L"dire" && n == 3) r = dire(a[2], -1, nullptr);
    else if (o == L"extraire" && n == 5) r = dire(a[2], _wtoi64(a[3]), a[4]);
    else if (o == L"ecouter" && n == 4) r = ecouter(a[2], a[3]);
    else if (o == L"musique" && n == 5) r = musiquer(a[2], a[3], a[4]);
    else printf("erreur ordre inconnu\n");
    fflush(stdout);
    MFShutdown();
    return r;
}
