// Nachbauten aus dem Adressbereich 0x510000 bis 0x51ffff (Welle 16, Paket 7), Beleg ghidra/dump.py <adresse>.
// Zeichenfunktionen der Bildschirme und der Leser der Missionstexte.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
using u32 = uint32_t;
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, void*, float, float, u32)>(0x53b030);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const list_58_find_next_by_key_539f20 = re::orig<uint8_t* __cdecl(void*, int, int)>(0x539f20);
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int id)>(0x401740);
auto* const locale_current = re::orig<const char** __cdecl()>(0x4017d0);  // erstes Feld: Endung der Sprache
auto* const locale_split_colon_51e040 = re::orig<int __cdecl(int, const char**, const char**)>(0x51e040);
auto* const font_get_402d70 = re::orig<void* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<void* __cdecl()>(0x402da0);
auto* const global_56d318_addr = re::orig<const int* __cdecl()>(0x4b1790);
auto* const string_draw_5386a0 = re::orig<int __cdecl(void*, void*, const char*, float, float, float, u32)>(0x5386a0);
auto* const string_draw_minus_width_538730 =
    re::orig<int __cdecl(void*, void*, const char*, float, float, float, u32)>(0x538730);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, void*, const char*, float, float, float, u32)>(0x5386e0);
auto* const glyphs_draw_538550 =
    re::orig<int __cdecl(void*, void*, const char*, int, float, float, float, u32)>(0x538550);
auto* const text_draw_until_width_538c40 =
    re::orig<int __cdecl(void*, void*, const char*, float, float, float, float, float, u32)>(0x538c40);
auto* const quad_submit_53a900 = re::orig<int __cdecl(void*, void*, float, float, u32, u32)>(0x53a900);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
auto* const value_248_by_entry_4b1750 = re::orig<int __cdecl(void*, int)>(0x4b1750);
auto* const table_entry_match_4b1830 = re::orig<int __cdecl(void*, int)>(0x4b1830);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const ini_read_section = re::orig<void __cdecl(const char*, const char*, void*, void*, void*, int)>(0x403820);
void*& g_main_heap = re::global<void*>(0x869d3c);
int& g_5cee08 = re::global<int>(0x5cee08);
const float& g_float_55c960 = re::global<const float>(0x55c960);
const float& g_float_one = re::global<const float>(0x55c30c);     // 1.0
const float& g_volume_min = re::global<const float>(0x55c324);    // 0.0
const float& g_volume_scale = re::global<const float>(0x55c314);  // 255.0

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* str(u32 addr) {
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
}
// Zeiger aus der Layouttabelle ab 0x58b078 (je Eintrag 12 Byte, das erste Wort zeigt auf ein Rechteck x +0xc, y +0x10,
// Breite +0x14)
uint8_t* layout(u32 addr) {
    return re::global<uint8_t*>(addr);
}

// x87 wie im Original (ein Rundungsschritt beim FSTP), unabhängig von der FPU-Genauigkeit.
float x87_add_int(int v, float acc) {  // v + acc
    float r;
    __asm {
        fild dword ptr [v]
        fadd acc
        fstp r
    }
    return r;
}
float x87_sub_int(float a, int n) {  // a - n
    float r;
    __asm {
        fild dword ptr [n]
        fsubr a
        fstp r
    }
    return r;
}
// Abschneiden mit dem Original-__ftol (0x54dd50), Zwischenwerte in Erweiterung.
__declspec(naked) int __cdecl ftol_w161(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
__declspec(naked) int __cdecl ftol_mul_w161(float, float) {  // a * b
    __asm {
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
__declspec(naked) int __cdecl ftol_sub_mul_w161(float, float, float) {  // (a - b) * c
    __asm {
        fld dword ptr [esp + 4]
        fsub dword ptr [esp + 8]
        fmul dword ptr [esp + 0xc]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
float rect_x(uint8_t* r, float off) {
    return x87_add_int(at(r, 0xc), off);
}
float rect_y(uint8_t* r) {
    return static_cast<float>(at(r, 0x10));
}
}  // namespace

// Zeichnet Hintergrund (0x53b030, x-Versatz g_float_55c960 - Feld +0x4c der Liste), Eingabeelemente (0x4054b0, Liste
// p+0x30) und Titel 0x435, dann zwei Texte "Name:Rest" (Text-IDs p+0xb3c und p+0xb40, je mit Bild aus der Liste +0x28
// und Teilung am ':' über 0x51e040) an den Rechtecken 1, 2, 3 der Liste. p+0xb38 < 0 (auch NaN): Überblendung, erster
// Text mit Deckkraft p+0xb34 * 255, zweiter mit (1 - p+0xb34) * 255; sonst nur der erste, voll deckend. Ohne beide
// Bilder Abbruch mit 0, sonst Rückgabe von 0x538c40.
// FUNCTION: STTA 0x51dc70
int __cdecl crossfade_texts_draw_51dc70(void* view, uint8_t* p) {
    uint8_t* const a = at<uint8_t*>(at<uint8_t*>(p, 0), 0x10);
    uint8_t* const list = at<uint8_t*>(at<uint8_t*>(a, 0xc), 0x24);
    const float off = x87_sub_int(g_float_55c960, at(list, 0x4c));
    list58_call_53a780_53b030(view, list, off, 0.0f, 0x40000000);
    input_dispatch_833_all_4054b0(view, at<void*>(p, 0x30), reinterpret_cast<void*>(-1));
    uint8_t* const t = list_58_find_next_by_key_539f20(list, 0, 1000);
    const float ty = rect_y(t);
    const float tx = x87_add_int(at(t, 0x14) / 2 + at(t, 0xc), off);
    const char* const title = locale_get_string(0x435);
    void* const title_font = font_get_402d70(2);
    string_draw_minus_scaled_width_5386e0(view, title_font, title, tx, ty, 1.0f, 0xff3b3b3b);
    uint8_t* const e2 = list_58_find_next_by_key_539f20(at<uint8_t*>(at<uint8_t*>(a, 0xc), 0x24), 0, 2);
    uint8_t* const e3 = list_58_find_next_by_key_539f20(at<uint8_t*>(at<uint8_t*>(a, 0xc), 0x24), 0, 3);
    uint8_t* const e1 = list_58_find_next_by_key_539f20(at<uint8_t*>(at<uint8_t*>(a, 0xc), 0x24), 0, 1);
    uint8_t* node1 = nullptr;
    uint8_t* node2 = nullptr;
    const char* str1 = nullptr;
    const char* rest1 = nullptr;
    const char* str2 = nullptr;
    const char* rest2 = nullptr;
    int len1 = 0;
    int len2 = 0;
    const int id1 = at(p, 0xb3c);
    if (id1 != -1) {
        node1 = list_58_find_next_by_key_539f20(at<uint8_t*>(at<uint8_t*>(a, 0xc), 0x28), 0, id1);
        len1 = locale_split_colon_51e040(at(p, 0xb3c), &str1, &rest1);
    }
    const int id2 = at(p, 0xb40);
    if (id2 != -1) {
        node2 = list_58_find_next_by_key_539f20(at<uint8_t*>(at<uint8_t*>(a, 0xc), 0x28), 0, id2);
        len2 = locale_split_colon_51e040(at(p, 0xb40), &str2, &rest2);
    }
    if (!node1 && !node2) return 0;
    const float e3w = static_cast<float>(at(e3, 0x14));
    const float e3h = static_cast<float>(at(e3, 0x18));
    if (!(at<float>(p, 0xb38) >= g_volume_min)) {
        u32 alpha = static_cast<u32>(ftol_mul_w161(at<float>(p, 0xb34), g_volume_scale) & 0xff) << 24;
        quad_submit_53a900(view, node1, rect_x(e1, off), rect_y(e1), 0x3fe66666, alpha | 0xffffff);
        glyphs_draw_538550(view, global_5b1910_get(), str1, len1, rect_x(e2, off), rect_y(e2), 1.0f, alpha | 0xff0000);
        text_draw_until_width_538c40(view, global_5b1910_get(), rest1, e3w, e3h, rect_x(e3, off), rect_y(e3), 1.0f,
                                     alpha | 0xcfe1ff);
        alpha = static_cast<u32>(ftol_sub_mul_w161(g_float_one, at<float>(p, 0xb34), g_volume_scale) & 0xff) << 24;
        quad_submit_53a900(view, node2, rect_x(e1, off), rect_y(e1), 0x3f800000, alpha | 0xffffff);
        glyphs_draw_538550(view, global_5b1910_get(), str2, len2, rect_x(e2, off), rect_y(e2), 1.0f, alpha | 0xff0000);
        return text_draw_until_width_538c40(view, global_5b1910_get(), rest2, e3w, e3h, rect_x(e3, off), rect_y(e3),
                                            1.0f, alpha | 0xcfe1ff);
    }
    quad_submit_53a900(view, node1, rect_x(e1, off), rect_y(e1), 0x3f800000, 0xffffffff);
    glyphs_draw_538550(view, global_5b1910_get(), str1, len1, rect_x(e2, off), rect_y(e2), 1.0f, 0xffff0000);
    return text_draw_until_width_538c40(view, global_5b1910_get(), rest1, e3w, e3h, rect_x(e3, off), rect_y(e3), 1.0f,
                                        0xffcfe1ff);
}
RE_HOOK(0x51dc70, crossfade_texts_draw_51dc70, "83 ec 28 53 55 8b 6c 24 38");

// Missionstexte lesen: Datei missions/<name>/missiontext.<Sprachendung> (Logzeile "Opening mission text file"),
// Abschnitte Objectives, Briefing, DeBriefing, Story und 0x58aeb4 über ini_read_section (Rückruf 0x4038f0, Zeilen nach
// buf), an jeden Text den String 0x5604e8 anhängen und als Kopie aus g_main_heap in den neuen Block (5 Zeiger, 0x14
// Byte) legen. Rückgabe: der Block, 0 wenn er nicht angelegt werden konnte.
// FUNCTION: STTA 0x51e130
char** __cdecl mission_text_load_51e130(const char* mission) {
    char path[0x104];
    char text[0x2710];
    crt_sprintf(path, str(0x58af0c), mission, *locale_current());
    bt_log(str(0x58aee8), path);
    char** const block = static_cast<char**>(heap_alloc_zero(g_main_heap, 0x14));
    if (!block) return nullptr;
    static const u32 sections[5] = {0x58aedc, 0x58aed0, 0x58aec4, 0x58aebc, 0x58aeb4};
    for (int i = 0; i < 5; ++i) {
        text[0] = 0;
        ini_read_section(path, str(sections[i]), reinterpret_cast<void*>(0x4038f0), text, nullptr, 10);
        strcat(text, str(0x5604e8));
        const size_t n = strlen(text) + 1;
        char* const copy = static_cast<char*>(heap_alloc_zero(g_main_heap, static_cast<int>(n)));
        block[i] = copy;
        memcpy(copy, text, n);
    }
    return block;
}
RE_HOOK(0x51e130, mission_text_load_51e130, "b8 14 28 00 00 e8 d6 05 03 00");

// Zeichnet die Überschriften 0x1e7 (mit Text p+0x304 +0x90), 0x1e8, 0x1e9 und 14 Zeilen (Schlüssel 0x21 bis 0x2e) aus
// der Tabelle 0x56d318 (je 12 Byte: Text-ID, -, Zahl): Element (p+0x24, Schlüssel) erst Flag 4 = 0; Farbe grau, wenn
// 0x4b1750(p+4 +0x18) gilt oder p+0x300 == 0, sonst grün (0x4b1750 mit p+0x304, Flag 4 = 1), hellgrün (0x4b1830 == 1,
// Flag 4 = 1) oder rot. Danach Text 0x1ea oder (g_5cee08 != 0) 0x3ee mit 0x425/0x426 in Rot und den Wert ftol(p+0x2fc).
// Rückgabe des letzten Aufrufs.
// FUNCTION: STTA 0x51fdd0
int __cdecl rows_14_draw_51fdd0(void* view, uint8_t* p) {
    uint8_t* const q = at<uint8_t*>(p, 0x304);
    uint8_t* const v4 = at<uint8_t*>(p, 4);
    uint8_t* const v10 = at<uint8_t*>(v4, 0x10);
    void* const ref = at<void*>(v4, 0x18);
    void* const font = global_5b1910_get();
    const float off = x87_sub_int(g_float_55c960, at(at<uint8_t*>(at<uint8_t*>(v10, 0xc), 0x7c), 0x4c));
    uint8_t* g = layout(0x58b078);
    float y = rect_y(g);
    float x = x87_add_int(at(g, 0x14) / 2 + at(g, 0xc), off);
    string_draw_minus_scaled_width_5386e0(view, font, va_format(locale_get_string(0x1e7), q + 0x90), x, y, 1.0f,
                                          0xffcfe1ff);
    g = layout(0x58b084);
    string_draw_5386a0(view, font, locale_get_string(0x1e8), rect_x(g, off), rect_y(g), 1.0f, 0xffcfe1ff);
    g = layout(0x58b090);
    string_draw_5386a0(view, font, locale_get_string(0x1e9), rect_x(g, off), rect_y(g), 1.0f, 0xffcfe1ff);
    const int* entry = global_56d318_addr();
    u32 row = 0x58b0a8;
    for (int key = 0x21; key - 0x21 < 0xe; ++key, entry += 3, row += 0x18) {
        obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p, 0x24), key), 0);
        u32 color;
        if (value_248_by_entry_4b1750(ref, entry[0]) != 0 || at(p, 0x300) == 0) {
            color = 0xff646464;
        } else if (value_248_by_entry_4b1750(q, entry[0]) != 0) {
            color = 0xff008000;
            obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p, 0x24), key), 1);
        } else if (table_entry_match_4b1830(q, entry[0]) == 1) {
            color = 0xff00e600;
            obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p, 0x24), key), 1);
        } else {
            color = 0xffc80000;
        }
        g = layout(row - 0xc);
        string_draw_5386a0(view, font, locale_get_string_offset(0, entry[0]), rect_x(g, off), rect_y(g), 1.0f, color);
        g = layout(row);
        y = rect_y(g);
        x = x87_add_int(at(g, 0x14) + at(g, 0xc), off);
        string_draw_minus_width_538730(view, font, va_format(str(0x5610d4), entry[2]), x, y, 1.0f, color);
    }
    g = layout(0x58b1ec);
    if (g_5cee08 == 0) {
        string_draw_5386a0(view, font, locale_get_string(0x1ea), rect_x(g, off), rect_y(g), 1.0f, 0xffcfe1ff);
    } else {
        const char* const s = locale_get_string(g_5cee08 == 1 ? 0x425 : 0x426);
        y = rect_y(g);
        x = rect_x(g, off);
        string_draw_5386a0(view, font, va_format(locale_get_string(0x3ee), g_5cee08, s), x, y, 1.0f, 0xffff0000);
    }
    g = layout(0x58b1f8);
    y = rect_y(g);
    x = x87_add_int(at(g, 0x14) + at(g, 0xc), off);
    return string_draw_minus_width_538730(view, font, va_format(str(0x5610d4), ftol_w161(at<float>(p, 0x2fc))), x, y,
                                          1.0f, 0xffcfe1ff);
}
RE_HOOK(0x51fdd0, rows_14_draw_51fdd0, "83 ec 10 8b 4c 24 18 53 55 56");
