// Nachbauten aus dem Adressbereich 0x460000 bis 0x46ffff (Paket w16_3), Beleg ghidra/dump.py <adresse>.
// Eigene Datei neben text_46.cpp, weil dort parallel gearbeitet wird.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* str_at(uint32_t addr) { return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr)); }

auto* const spw_find_named_child_then_541430_541a60 =
    re::orig<int __cdecl(int handle, const char* name, void* out, int* scratch)>(0x541a60);
auto* const nearest_hit_or_target_42d0a0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int*, int*)>(0x42d0a0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const first_sub_98_46b940 = re::orig<void* __cdecl(void*)>(0x46b940);
auto* const first_node_expire_46b970 = re::orig<int __cdecl(void**)>(0x46b970);
auto* const fn_55bacd = re::orig<char* __cdecl(char*)>(0x55bacd);
auto* const crt_strstr_54d710 = re::orig<char* __cdecl(const char*, const char*)>(0x54d710);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const obj_init_free_slot_452350 = re::orig<int __cdecl(void*, void*)>(0x452350);

uint8_t*& g_dat_86287c = re::global<uint8_t*>(0x86287c);
const float& g_float_55c340 = re::global<const float>(0x55c340);
}  // namespace

// Viereck entlang der Strecke seg+0x24 nach seg+0x30 (quer zur Kamerarichtung aus Matrix 0x5d0760, Breiten
// 0x55c398/0x55c34c), Texturspalte zufällig (rand % 3), Eckpunkte über die Matrix aus 0x5cee40 transformiert und über
// die Renderer-Tabelle (+0xf0) gezeichnet. Bei Kreuzprodukt der Länge 0 wird ohne Eckpunkte gezeichnet wie im Original.
// Rückgabe: Ergebnis des Renderer-Aufrufs. x87 bitgleich (Befehlsfolge des Originals).
// FUNCTION: STTA 0x468b90
__declspec(naked) int __cdecl draw_quad_seg_468b90(void* obj, void* seg) {
    __asm {
        sub esp, 0xc0
        mov eax, dword ptr [esp + 0xc4]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5d0760
        mov edx, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x48], ebp
        mov eax, dword ptr [ebp + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xc4], 0xbf800000
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        push 0x5cee40
        mov esi, eax
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        mov ebx, eax
        lea edx, [esp + 0x3c]
        lea eax, [esp + 0xc0]
        push edx
        push eax
        push esi
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov esi, dword ptr [esp + 0xec]
        lea ecx, [esp + 0x24]
        push ecx
        fld dword ptr [esi + 0x30]
        fsub dword ptr [esi + 0x24]
        lea edi, [esi + 0x24]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x34]
        fsub dword ptr [esi + 0x28]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x38]
        fsub dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_468ecb
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x50], eax
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x54], ecx
        mov ecx, dword ptr [edi + 0x4]
        mov edx, dword ptr [edx + 0x8]
        lea eax, [esp + 0x1c]
        mov dword ptr [esp + 0x58], edx
        mov edx, dword ptr [edi + 0x8]
        push eax
        mov dword ptr [esp + 0x74], ecx
        mov dword ptr [esp + 0x78], edx
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c398]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]
        add esp, 0x4
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x74]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c34c]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c34c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xac]
        mov eax, 0x54e0bf  // crt_rand_54e0bf
        call eax
        cdq
        mov ecx, 0x3
        mov dword ptr [esp + 0x2c], 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x3f060000
        mov dword ptr [esp + 0x60], 0x3f060000
        mov dword ptr [esp + 0x98], 0x3f440000
        mov dword ptr [esp + 0x7c], 0x3f440000
        lea edi, [esp + 0x50]
        mov ebp, 0x4
        mov eax, edx
        xor edx, edx
        div ecx
        mov dword ptr [esp + 0x28], edx
        fild qword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c6c4]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c418]  // g_float_55c418
        fst dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x94]
    L_468e89:
        lea edx, [esp + 0xc4]
        push edx
        push edi
        push ebx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xcc]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_468e89
        mov ebp, dword ptr [esp + 0x44]
    L_468ecb:
        mov eax, dword ptr [esi + 0xc]
        lea edx, [esp + 0x34]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0x48]
        push eax
        push 0x1
        lea ecx, [esp + 0x58]
        push 0x4
        push ecx
        push ebp
        call dword ptr [edx + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x468b90, draw_quad_seg_468b90, "81 ec c0 00 00 00");

// Schuss/Strahl von p: Ursprung und Richtung aus dem Kindknoten 0x561128 von p[1] (Matrixzeile 3 bzw. 0), sonst Ursprung
// (*p)+0x20; Treffersuche 0x42d0a0 mit Reichweite (*p)+0x88. Ohne Abbruchflag: Ton 0x2db..0x2de (alt, rand % 2),
// p[2] = 0, 0x46b940/0x46b970; bei getroffenem Objekt Schaden über 0x4a5280 (Werte (*p)+0x80/+0x84 vorübergehend mit
// 0x55c340 skaliert, wenn der Name aus 0x86287c 0x563124 enthält) und Meldung 0x42df10; dann Effekt 0x1b am Treffpunkt
// (0x538f00) und Eintrag in die Slots p+0x1c (0x452350).
// FUNCTION: STTA 0x46a3d0
int __cdecl trace_hit_effect_46a3d0(void** p, int alt) {
    float m[16] = {};
    int scratch[4] = {};
    uint32_t pos[3];
    uint32_t dir[3] = {};
    uint32_t point[3] = {};
    float dist2 = 0.0f;
    int hit = 0;
    int stop = 0;  // Original: im Pfad ohne Kindknoten nicht gesetzt (Stapelrest), hier 0
    int r = 0;
    g_dat_86287c = nullptr;
    if (spw_find_named_child_then_541430_541a60(reinterpret_cast<int>(p[1]), str_at(0x561128), m, scratch) != 0) {
        std::memcpy(pos, &m[12], sizeof pos);
        std::memcpy(dir, &m[0], sizeof dir);
        r = nearest_hit_or_target_42d0a0(reinterpret_cast<const float*>(pos), reinterpret_cast<const float*>(dir),
                                         at<float>(p[0], 0x88), reinterpret_cast<float*>(point), &dist2, &hit, &stop);
    } else {
        pos[0] = at<uint32_t>(p[0], 0x20);
        pos[1] = at<uint32_t>(p[0], 0x24);
        pos[2] = at<uint32_t>(p[0], 0x28);
        r = static_cast<int>(pos[0]);
    }
    if (stop != 0) return r;

    const int odd = crt_rand_54e0bf() % 2;
    int sound;
    if (alt != 0) {
        sound = odd != 0 ? 0x2dd : 0x2de;
    } else {
        sound = odd != 0 ? 0x2db : 0x2dc;
    }
    sound_play_slot_plain_4f4870(sound, pos);
    at<int>(p, 8) = 0;
    first_sub_98_46b940(p[0]);
    first_node_expire_46b970(p);
    if (hit != 0) {
        const uint32_t save84 = at<uint32_t>(p[0], 0x84);
        const uint32_t save80 = at<uint32_t>(p[0], 0x80);
        if (g_dat_86287c != nullptr) {
            char name[256];
            const char* src = reinterpret_cast<const char*>(g_dat_86287c + 0xc);
            std::memcpy(name, src, std::strlen(src) + 1);
            fn_55bacd(name);
            if (crt_strstr_54d710(name, str_at(0x563124)) != nullptr) {
                at<float>(p[0], 0x84) = at<float>(p[0], 0x84) * g_float_55c340;
                at<float>(p[0], 0x80) = at<float>(p[0], 0x80) * g_float_55c340;
            }
        }
        const int dmg = fn_4a5280(p[0], reinterpret_cast<void*>(hit), 0, point, dir, 0);
        at<uint32_t>(p[0], 0x84) = save84;
        at<uint32_t>(p[0], 0x80) = save80;
        send_235_42df10(p[0], dmg, at<int>(p[0], 0x1c), at<int>(reinterpret_cast<void*>(hit), 0x1c), 0);
    }
    const int src7[7] = {static_cast<int>(point[0]), static_cast<int>(point[1]), static_cast<int>(point[2]), 0, 0, 0,
                         0x3f800000};
    const int tbl = table_5bb148_int(0x1b);
    const int g = global_5b7f14_get();
    list_d0_add_entry_538f00(g, tbl, src7, 0x3f800000, 0x3f800000, 0x3f800000, nullptr, 0x180888);
    int rec[14] = {};
    rec[1] = at<int>(p[0], 0x14);
    for (int i = 0; i < 3; ++i) {
        rec[2 + i] = static_cast<int>(pos[i]);
        rec[5 + i] = static_cast<int>(dir[i]);
    }
    rec[10] = 1;
    return obj_init_free_slot_452350(reinterpret_cast<uint8_t*>(p) + 0x1c, rec);
}
RE_HOOK(0x46a3d0, trace_hit_effect_46a3d0, "81 ec d8 01 00 00 53");
