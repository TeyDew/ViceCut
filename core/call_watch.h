// Noter ce que reçoit une fonction du jeu, chaque fois qu'il l'appelle, sans rien y changer. Le guet lui-même est du labo ; ses relais servent aussi à vfx.h.
//
// Un relais écrit à la main garde les registres, appelle « noter », les remet tous et saute dans la vraie fonction : quel que soit le nombre d'arguments,
// ceux de la pile compris, elle reçoit exactement ce qu'elle aurait reçu.
#pragma once
#include "engine.h"
#include "vicehook.h"

#include <atomic>
#include <string>
#include <vector>

namespace guet {
struct Contexte { uint8_t ombre[0x20]; float xmm[6][4]; uint64_t vide, r11, r10, r9, r8, rdx, rcx, rax, drapeaux, retour, pile[12]; };
static_assert(offsetof(Contexte, r11) == 0x88 && offsetof(Contexte, retour) == 0xC8);
struct Note {
    int qui;
    uint32_t image;
    uint64_t r[4], retour, pile[8];
    float x[4];
    uint8_t vu[4][0xD0];  // ce que visent les quatre premiers arguments, s'ils sont des adresses
    bool la[4];
};
struct Relais { uint8_t code[256]; void* vraie; int crochet; uint8_t* ou; };
constexpr int PLACES = 512, MAX = 8;
inline Relais* g_relais;
inline int g_nombre;
inline std::vector<Note> g_notes(PLACES);
inline std::atomic<uint32_t> g_n{0}, g_total[MAX];
inline std::atomic<int> g_par{PLACES};  // au plus tant de notes par fonction

inline bool copier(uint8_t* d, uint64_t p, size_t n) {
    if (p < 0x10000 || p > 0x7FFFFFFFFFFF) return false;
    __try { memcpy(d, reinterpret_cast<const void*>(p), n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline void __fastcall noter(const Contexte* c, int qui) {
    if (g_total[qui]++ >= uint32_t(g_par)) return;
    const uint32_t i = g_n++;
    if (i >= PLACES) return;
    Note& o = g_notes[i];
    o.qui = qui, o.image = GetTickCount(), o.retour = c->retour;
    o.r[0] = c->rcx, o.r[1] = c->rdx, o.r[2] = c->r8, o.r[3] = c->r9;
    memcpy(o.pile, c->pile + 4, sizeof o.pile);  // après l'ombre
    for (int k = 0; k < 4; k++) o.x[k] = c->xmm[k][0], o.la[k] = copier(o.vu[k], o.r[k], sizeof o.vu[k]);
}
inline void oter() {
    for (int i = 0; i < g_nombre; i++) if (g_relais[i].crochet > 0) vh::hookRemove(g_relais[i].crochet);
    g_nombre = 0;  // le relais reste en mémoire : un fil du jeu peut encore y être
}
/// Écrit un relais qui appelle NOTER(les registres, QUI), puis la vraie fonction.
inline bool ecrire(Relais& r, void(__fastcall* noter)(const Contexte*, int), int qui) {
    std::vector<uint8_t> c{0x9C, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53, 0x48, 0x81, 0xEC, 0x88, 0, 0, 0};  // pushfq ; push rax rcx rdx r8 r9 r10 r11 ; sub rsp, 88h
    const auto xmm = [&](uint8_t op) { for (int i = 0; i < 6; i++) c.insert(c.end(), {0x0F, op, uint8_t(0x44 | i << 3), 0x24, uint8_t(0x20 + 16 * i)}); };
    xmm(0x11);
    c.insert(c.end(), {0x48, 0x89, 0xE1, 0xBA, uint8_t(qui), 0, 0, 0, 0x48, 0xB8});  // mov rcx, rsp ; mov edx, qui ; mov rax, noter
    const uint64_t f = reinterpret_cast<uint64_t>(noter);
    for (int i = 0; i < 8; i++) c.push_back(uint8_t(f >> 8 * i));
    c.insert(c.end(), {0xFF, 0xD0});
    xmm(0x10);
    c.insert(c.end(), {0x48, 0x81, 0xC4, 0x88, 0, 0, 0, 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58, 0x9D, 0xFF, 0x25});
    const int32_t d = int32_t(offsetof(Relais, vraie)) - int32_t(c.size() + 4);
    for (int i = 0; i < 4; i++) c.push_back(uint8_t(uint32_t(d) >> 8 * i));
    if (c.size() > sizeof r.code) return false;
    memcpy(r.code, c.data(), c.size());
    return FlushInstructionCache(GetCurrentProcess(), r.code, sizeof r.code), true;
}
/// Pose le guet sur la fonction à game+OU ; son numéro, ou -1.
inline int poser(HMODULE m, uint64_t ou) {
    if (!moteur::image() || g_nombre >= MAX) return -1;
    if (!g_nombre) g_relais = static_cast<Relais*>(VirtualAlloc(nullptr, sizeof(Relais) * MAX, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!g_relais) return -1;
    Relais& r = g_relais[g_nombre];
    if (!ecrire(r, &noter, g_nombre)) return -1;
    g_total[g_nombre] = 0;
    r.ou = moteur::g_base + ou;
    r.crochet = vh::hookInstall(m, r.ou, r.code, &r.vraie, nullptr, 0);
    return r.crochet > 0 ? g_nombre++ : -1;
}
}  // namespace guet
