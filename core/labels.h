// Les noms dessinés dans l'image du jeu : une petite image par nom, faite une fois avec la police de l'interface, gardée tant qu'elle sert.
#pragma once
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace etiquette {
struct Dessinee { int l = 0, h = 0; std::vector<uint32_t> octets; };
using Image = std::shared_ptr<const Dessinee>;
struct Style { uint32_t fond, encre; float opacite; bool petite; };  // couleurs en 0xRRVVBB

inline std::wstring large(const std::string& s) {
    std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size()));
    return w;
}
/// La police de la page (ui\\Outfit-Regular.ttf), pour ce programme seulement ; celle de Windows tant qu'elle manque.
inline const wchar_t* famille = L"Segoe UI";
inline std::wstring fichier;
inline void charger(const std::wstring& f) { if (AddFontResourceExW(f.c_str(), FR_PRIVATE, nullptr)) fichier = f, famille = L"Outfit"; }
inline void rendre() { if (!fichier.empty()) RemoveFontResourceExW(fichier.c_str(), FR_PRIVATE, nullptr); fichier.clear(), famille = L"Segoe UI"; }
/// TEXTE, puis SOUS. ECH : pixels de l'image par pixel de la page.
inline Image faire(const std::string& texte, const std::string& sous, const Style& y, float ech) {
    auto o = std::make_shared<Dessinee>();
    const HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return o;
    auto police = [&](float t, int gras, const wchar_t* nom) { return CreateFontW(-int(std::lround(t * ech)), 0, 0, 0, gras, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, nom); };
    const HFONT a = police(y.petite ? 12.5f : 13.5f, FW_NORMAL, famille), b = police(12.5f, FW_NORMAL, famille);
    std::wstring t = large(texte), u = large(sous);
    if (t.size() > 48) t.resize(47), t += L'…';
    SIZE ta{}, tu{};
    const HGDIOBJ avant = SelectObject(dc, a);
    GetTextExtentPoint32W(dc, t.c_str(), int(t.size()), &ta);
    SelectObject(dc, b);
    if (!u.empty()) GetTextExtentPoint32W(dc, u.c_str(), int(u.size()), &tu);
    const int bord = int(std::lround((y.petite ? 5 : 9) * ech)), ecart = u.empty() ? 0 : int(std::lround(8 * ech));
    const int l = std::min(1400, int(ta.cx) + ecart + int(tu.cx) + 2 * bord), h = int(std::lround((y.petite ? 18 : 25) * ech));
    BITMAPINFO i{};
    i.bmiHeader = {sizeof(BITMAPINFOHEADER), l, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* q = nullptr;
    if (const HBITMAP m = l > 0 && h > 0 ? CreateDIBSection(dc, &i, DIB_RGB_COLORS, &q, nullptr, 0) : nullptr; m && q) {
        const HGDIOBJ vieux = SelectObject(dc, m);
        SetBkMode(dc, TRANSPARENT), SetTextColor(dc, 0xFFFFFF), SelectObject(dc, a);
        TextOutW(dc, bord, (h - int(ta.cy)) / 2, t.c_str(), int(t.size()));
        SelectObject(dc, b);
        if (!u.empty()) TextOutW(dc, bord + int(ta.cx) + ecart, (h - int(tu.cy)) / 2 + int(std::lround(0.5f * ech)), u.c_str(), int(u.size()));
        GdiFlush();
        o->l = l, o->h = h, o->octets.resize(size_t(l) * size_t(h));
        const float r = 2 * ech;
        for (int Y = 0; Y < h; Y++)
            for (int X = 0; X < l; X++) {
                const float c = float(static_cast<const uint32_t*>(q)[Y * l + X] & 255) / 255;
                const float dx = std::max(0.f, std::fabs(float(X) + 0.5f - float(l) / 2) - (float(l) / 2 - r)), dy = std::max(0.f, std::fabs(float(Y) + 0.5f - float(h) / 2) - (float(h) / 2 - r));
                const float dans = std::clamp(r + 0.5f - std::sqrt(dx * dx + dy * dy), 0.f, 1.f), op = (y.opacite + (1 - y.opacite) * c) * dans;
                uint32_t v = uint32_t(op * 255 + 0.5f) << 24;
                for (int k = 0; k < 3; k++) { const float f = float((y.fond >> (16 - 8 * k)) & 255), e = float((y.encre >> (16 - 8 * k)) & 255); v |= uint32_t(f + (e - f) * c + 0.5f) << (8 * k); }
                o->octets[size_t(Y) * size_t(l) + size_t(X)] = v;
            }
        SelectObject(dc, vieux), DeleteObject(m);
    }
    SelectObject(dc, avant), DeleteObject(a), DeleteObject(b), DeleteDC(dc);
    return o;
}
/// Celles qui ont déjà servi. Un seul fil.
class Reserve {
public:
    const Image& prendre(const std::string& texte, const std::string& sous, const Style& y, float ech) {
        const std::string cle = texte + '\n' + sous + '\n' + std::to_string(y.fond) + (y.petite ? 'p' : 'g') + std::to_string(int(ech * 1000));
        if (la.size() > 160) la.clear();
        Image& i = la[cle];
        if (!i) i = faire(texte, sous, y, ech);
        return i;
    }
    void vider() { la.clear(); }
private:
    std::unordered_map<std::string, Image> la;
};
}  // namespace etiquette
