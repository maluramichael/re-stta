// Nachbauten aus D3D.dll, 0x10008000 bis 0x1000ffff, Beleg ghidra/dump.py --modul D3D <adresse>.
#include <cstdint>
#include <cstring>

#include "../hook.h"

namespace {

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// COM-Methode über die Vtable des Objekts (Index = Byte-Offset / 4).
template <class F>
F* vfn(void* obj, int offset) {
    return *reinterpret_cast<F**>(*static_cast<uint8_t**>(obj) + offset);
}

// Zähler der angelegten Vertex-Puffer: +1 in 0x100090f0, -1 in 0x10009160.
int& g_vertex_buffer_count() { return d3d::global<int>(0x10037254); }

// Tabelle der Bitbreiten (vier floats) mit zwei Ergebniswerten je Eintrag, 6 Einträge ab 0x100284b0.
struct FormatBitsEntry {
    float bits[4];
    uint32_t out1;
    uint32_t out2;
};
FormatBitsEntry* g_format_bits_table() { return &d3d::global<FormatBitsEntry>(0x100284b0); }

// 0x10000 Einträge zu 8 Byte ab 0x10039fd8, danach ein Wort an 0x100b9fd8.
struct Entry8 {
    uint32_t a;
    uint16_t b;
    uint16_t c;
};
Entry8* g_table_10039fd8() { return &d3d::global<Entry8>(0x10039fd8); }
uint32_t& g_10039fb8() { return d3d::global<uint32_t>(0x10039fb8); }
uint16_t& g_100b9fd8() { return d3d::global<uint16_t>(0x100b9fd8); }

// Globals von 0x1000d0e0.
uint8_t*& g_100bb3d8() { return d3d::global<uint8_t*>(0x100bb3d8); }  // Einträge zu 0x1c Byte
uint8_t*& g_100bb284() { return d3d::global<uint8_t*>(0x100bb284); }  // Einträge zu 8 Byte
uint8_t*& g_100bb2d0() { return d3d::global<uint8_t*>(0x100bb2d0); }  // Einträge zu 0x10 Byte
float*& g_100bb2cc() { return d3d::global<float*>(0x100bb2cc); }      // drei floats
uint16_t& g_100bb2da() { return d3d::global<uint16_t>(0x100bb2da); }
float& g_100bb3e0() { return d3d::global<float>(0x100bb3e0); }
float& g_100bb3e4() { return d3d::global<float>(0x100bb3e4); }
float& g_100bb3e8() { return d3d::global<float>(0x100bb3e8); }
float& g_100bb280() { return d3d::global<float>(0x100bb280); }
float& g_100bb29c() { return d3d::global<float>(0x100bb29c); }
uint8_t* g_records_100ba140() { return &d3d::global<uint8_t>(0x100ba140); }  // Einträge zu 0x24 Byte

// *out = *s * *v + *a + *b als x87-Kette wie im Original (Zwischenwerte im Register, eine Rundung beim FSTP).
__declspec(naked) void __cdecl x87_mul_add_add(const float* /*s*/, const float* /*v*/, const float* /*a*/,
                                               const float* /*b*/, float* /*out*/) {
    __asm {
        mov eax, [esp+4]
        fld dword ptr [eax]
        mov eax, [esp+8]
        fmul dword ptr [eax]
        mov eax, [esp+12]
        fadd dword ptr [eax]
        mov eax, [esp+16]
        fadd dword ptr [eax]
        mov eax, [esp+20]
        fstp dword ptr [eax]
        ret
    }
}

// x86-Schiebebefehle maskieren die Anzahl auf 5 Bit.
inline uint32_t shr32(uint32_t v, uint32_t n) { return v >> (n & 31); }
inline uint32_t shl32(uint32_t v, uint32_t n) { return v << (n & 31); }

}  // namespace

// Leerer Export (RET), Exportnamen SPPD_RenderFeatureNode (Ordinal 52) und SPPD_UninitTerrain (Ordinal 71).
// FUNCTION: D3D 0x10009390
void __cdecl empty_export_10009390() {}
D3D_HOOK(0x10009390, empty_export_10009390, "c3 90 90 90 90 90");

// Zähler senken und vtbl+8 (vermutlich IDirect3DVertexBuffer7::Release) rufen; liefert dessen Ergebnis.
// FUNCTION: D3D 0x10009160
uint32_t __cdecl vertex_buffer_release_10009160(void* vb) {
    --g_vertex_buffer_count();
    return vfn<uint32_t __stdcall(void*)>(vb, 0x8)(vb);
}
D3D_HOOK(0x10009160, vertex_buffer_release_10009160, "a1 54 72 03 10 48 a3 54 72 03 10");

// Kleinste Zweierpotenz >= n (n = 0 liefert 1; ab n > 2^31 zählt die Schleife 32 und SHL ergibt 1).
// FUNCTION: D3D 0x1000e8e0
uint32_t __cdecl next_pow2_1000e8e0(uint32_t n) {
    if (n < 1) return 1;
    uint32_t count = 0;
    for (uint32_t v = n - 1; v != 0; v >>= 1) ++count;
    return shl32(1, count);
}
D3D_HOOK(0x1000e8e0, next_pow2_1000e8e0, "8b 44 24 04 33 c9 83 f8 01");

// vtbl+0x10 des Objekts an +0x28 (vermutlich IDirect3DVertexBuffer7::Unlock); bei Erfolg Zeiger +0x14/+0x18
// löschen. Liefert das HRESULT.
// FUNCTION: D3D 0x100092e0
int __cdecl vertex_buffer_unlock_100092e0(void* p) {
    if (!p) return 0;
    void* vb = at<void*>(p, 0x28);
    int hr = vfn<int __stdcall(void*)>(vb, 0x10)(vb);
    if (hr >= 0) {
        at<uint32_t>(p, 0x14) = 0;
        at<uint32_t>(p, 0x18) = 0;
    }
    return hr;
}
D3D_HOOK(0x100092e0, vertex_buffer_unlock_100092e0, "56 8b 74 24 08 85 f6 74 1b");

// Datei löschen; 1, wenn gelöscht oder nicht vorhanden (ERROR_FILE_NOT_FOUND), sonst 0.
// FUNCTION: D3D 0x10008af0
int __cdecl delete_file_if_exists_10008af0(const char* path) {
    if (DeleteFileA(path)) return 1;
    if (GetLastError() == 2) return 1;
    return 0;
}
D3D_HOOK(0x10008af0, delete_file_if_exists_10008af0, "8b 44 24 04 56 50 be 01 00 00 00");

// Aufruf aus SPPD_Create: 0x10000 Einträge ab 0x10039fd8 nullen, 0x10039fb8 und Wort 0x100b9fd8 auf 1.
// FUNCTION: D3D 0x1000bd60
int __cdecl table_10039fd8_clear_1000bd60() {
    Entry8* e = g_table_10039fd8();
    for (int i = 0; i < 0x10000; ++i) {
        e[i].a = 0;
        e[i].c = 0;
        e[i].b = 0;
    }
    g_10039fb8() = 1;
    g_100b9fd8() = 1;
    return 1;
}
D3D_HOOK(0x1000bd60, table_10039fd8_clear_1000bd60, "b8 de 9f 03 10 33 c9");

// Bytes als Hex-Text (Großbuchstaben), je Byte erst das untere, dann das obere Halbbyte, mit Nullbyte am Ende.
// EAX beim RET: das letzte Zeichen des unteren Halbbytes, bei count == 0 der Zielzeiger.
// FUNCTION: D3D 0x100085a0
uint32_t __cdecl bytes_to_hex_low_first_100085a0(const uint8_t* src, uint32_t count, char* dst) {
    if (count == 0) {
        *dst = 0;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst));
    }
    uint32_t lo = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t b = src[i];
        lo = b & 0xf;
        uint32_t hi = b >> 4;
        lo += lo < 10 ? 0x30 : 0x37;
        hi += hi < 10 ? 0x30 : 0x37;
        *dst++ = static_cast<char>(lo);
        *dst++ = static_cast<char>(hi);
    }
    *dst = 0;
    return lo;
}
D3D_HOOK(0x100085a0, bytes_to_hex_low_first_100085a0, "53 8b 5c 24 0c 56 33 f6");

// vtbl+0xc des Objekts an +0x28 mit Flags 0x2800 bzw. 0x2801 und Zielzeiger +0x14 (vermutlich
// IDirect3DVertexBuffer7::Lock); bei Erfolg +0x18 = +0x14 + [+0x10] * [+0x8] und 1, sonst +0x14 = 0 und 0.
// FUNCTION: D3D 0x10009280
int __cdecl vertex_buffer_lock_10009280(void* p, int wait) {
    if (!p) return 0;
    void* vb = at<void*>(p, 0x28);
    uint32_t* data = &at<uint32_t>(p, 0x14);
    int hr = vfn<int __stdcall(void*, uint32_t, uint32_t*, uint32_t)>(vb, 0xc)(vb, wait ? 0x2801u : 0x2800u, data, 0);
    if (hr < 0) {
        *data = 0;
        return 0;
    }
    at<uint32_t>(p, 0x18) = at<uint32_t>(p, 0x10) * at<uint32_t>(p, 0x8) + *data;
    return 1;
}
D3D_HOOK(0x10009280, vertex_buffer_lock_10009280, "56 8b 74 24 08 85 f6 57");

// Prüft die Bitbreiten +0x24, +0x28, +0x2c, +0x30 (Summe 16 oder 32, +0x30 nicht größer als die übrigen, diese
// nicht 0). Bedingung vorab: mit flag != 0 muss +0x38 gesetzt sein, mit flag == 0 null.
// FUNCTION: D3D 0x1000e9d0
int __cdecl format_bits_valid_1000e9d0(void* fmt, int flag) {
    bool cond = flag == 0 ? at<int>(fmt, 0x38) == 0 : at<int>(fmt, 0x38) != 0;
    if (!cond) return 0;
    uint32_t a = at<uint32_t>(fmt, 0x24);
    uint32_t b = at<uint32_t>(fmt, 0x28);
    uint32_t c = at<uint32_t>(fmt, 0x2c);
    uint32_t d = at<uint32_t>(fmt, 0x30);
    uint32_t sum = a + b + c + d;
    if (sum != 0x20 && sum != 0x10) return 0;
    if (d > a || d > b || d > c) return 0;
    if (a == 0 || b == 0 || c == 0) return 0;
    return 1;
}
D3D_HOOK(0x1000e9d0, format_bits_valid_1000e9d0, "8b 4c 24 08 53 33 c0 56");

// vtbl+0x14 des Objekts an +0x358 (vermutlich IDirect3D7::CreateVertexBuffer) mit Beschreibung
// {0x10, 0x10001, FVF 0x1c4, count}; liefert den neuen Puffer (in den Parameterplatz geschrieben) oder 0.
// FUNCTION: D3D 0x100090f0
uint32_t __cdecl vertex_buffer_create_100090f0(void* dev, uint32_t count) {
    uint32_t desc[4] = {0x10, 0x10001, 0x1c4, count};
    void* d3d7 = at<void*>(dev, 0x358);
    uint32_t out = count;
    int hr = vfn<int __stdcall(void*, uint32_t*, uint32_t*, uint32_t)>(d3d7, 0x14)(d3d7, desc, &out, 0);
    if (hr < 0) return 0;
    ++g_vertex_buffer_count();
    return out;
}
D3D_HOOK(0x100090f0, vertex_buffer_create_100090f0, "83 ec 10 8b 54 24 14 33 c0");

// Sucht die Bitbreiten +0x24..+0x30 in der Tabelle 0x100284b0 und schreibt deren zwei Werte nach out1/out2
// (vorher beide 0). Das erste Feld (+0x30) wird wie im Original vorher auf float gerundet, die übrigen ganzzahlig
// genau verglichen. TEST AH,0x40 nach FCOMP: NaN gälte als gleich, die Tabelle enthält keins.
// FUNCTION: D3D 0x1000e910
void __cdecl format_bits_lookup_1000e910(void* fmt, uint32_t* out1, uint32_t* out2) {
    *out1 = 0;
    *out2 = 0;
    float f30 = static_cast<float>(static_cast<double>(at<uint32_t>(fmt, 0x30)));
    FormatBitsEntry* t = g_format_bits_table();
    for (int i = 0; i < 6; ++i) {
        if (!(t[i].bits[3] == f30)) continue;
        if (!(static_cast<double>(at<uint32_t>(fmt, 0x2c)) == static_cast<double>(t[i].bits[2]))) continue;
        if (!(static_cast<double>(at<uint32_t>(fmt, 0x28)) == static_cast<double>(t[i].bits[1]))) continue;
        if (!(static_cast<double>(at<uint32_t>(fmt, 0x24)) == static_cast<double>(t[i].bits[0]))) continue;
        *out1 = t[i].out1;
        *out2 = t[i].out2;
        return;
    }
}
D3D_HOOK(0x1000e910, format_bits_lookup_1000e910, "83 ec 18 8b 54 24 1c 53");

// Füllt den Eintrag [0x100bb2da] (0x24 Byte) ab 0x100ba140 aus Eintrag a von 0x100bb3d8/0x100bb284 und
// Eintrag b von 0x100bb2d0; liefert den Eintragszeiger. Die Kette s * v + x + y läuft wie im Original im x87.
// FUNCTION: D3D 0x1000d0e0
uint8_t* __cdecl record_fill_1000d0e0(int a, int b) {
    float* src = reinterpret_cast<float*>(g_100bb3d8() + a * 0x1c);
    uint32_t* uv = reinterpret_cast<uint32_t*>(g_100bb284() + a * 8);
    float s = *reinterpret_cast<float*>(g_100bb2d0() + b * 0x10);
    uint8_t* rec = g_records_100ba140() + static_cast<uint32_t>(g_100bb2da()) * 0x24;
    x87_mul_add_add(&s, &g_100bb2cc()[0], &src[2], &g_100bb3e0(), &at<float>(rec, 0x8));
    x87_mul_add_add(&s, &g_100bb2cc()[1], &src[3], &g_100bb3e4(), &at<float>(rec, 0xc));
    x87_mul_add_add(&s, &g_100bb2cc()[2], &src[4], &g_100bb3e8(), &at<float>(rec, 0x10));
    at<float>(rec, 0x14) = g_100bb280() + src[0];
    at<float>(rec, 0x18) = g_100bb29c() + src[1];
    at<uint32_t>(rec, 0x1c) = uv[0];
    at<uint32_t>(rec, 0x20) = uv[1];
    int8_t alpha = static_cast<int8_t>(g_100bb2d0()[b * 0x10 + 9]);
    at<uint32_t>(rec, 0x4) = (static_cast<uint32_t>(static_cast<int>(alpha)) << 24) | 0xffffff;
    return rec;
}
D3D_HOOK(0x1000d0e0, record_fill_1000d0e0, "8b 44 24 04 8b 15 d8 b3 0b 10");

// Vergleicht zwei Beschreibungen: Anzahl p1+0x28 == p2+0x20, 16 Byte p1+0x18 == p2+0x10, 16 Byte p1+8 == p2+0,
// und jeder 32-Byte-Eintrag von p2+0x24 kommt in der Liste p1+0x2c vor. 1 bei Gleichheit, sonst 0.
// FUNCTION: D3D 0x10008da0
int __cdecl descriptions_match_10008da0(void* p1, void* p2) {
    uint32_t n1 = at<uint32_t>(p1, 0x28);
    uint32_t n2 = at<uint32_t>(p2, 0x20);
    if (n2 != n1) return 0;
    if (std::memcmp(&at<uint8_t>(p1, 0x18), &at<uint8_t>(p2, 0x10), 16) != 0) return 0;
    if (std::memcmp(&at<uint8_t>(p1, 0x8), &at<uint8_t>(p2, 0x0), 16) != 0) return 0;
    for (uint32_t i = 0; i < n2; ++i) {
        const uint8_t* want = at<uint8_t*>(p2, 0x24) + i * 0x20;
        const uint8_t* list = at<uint8_t*>(p1, 0x2c);
        uint32_t j = 0;
        while (j < n1 && std::memcmp(list + j * 0x20, want, 0x20) != 0) ++j;
        if (j == n1) return 0;
    }
    return 1;
}
D3D_HOOK(0x10008da0, descriptions_match_10008da0, "83 ec 10 8b 44 24 14 53");

// 24-Bit-Bild (3 Byte je Pixel, Zeilen von unten) in ein Pixelformat mit den Bitbreiten fmt+0x24..+0x30 umsetzen
// (Alpha voll); je Pixel bpp Byte nach dst, fortlaufend. 0, wenn src oder dst fehlt, sonst 1.
// FUNCTION: D3D 0x1000f410
int __cdecl convert_rgb24_1000f410(const uint8_t* src, uint32_t width, uint32_t height, int bpp, void* fmt,
                                   uint8_t* dst) {
    uint32_t b24 = at<uint32_t>(fmt, 0x24);
    uint32_t b28 = at<uint32_t>(fmt, 0x28);
    uint32_t b2c = at<uint32_t>(fmt, 0x2c);
    uint32_t b30 = at<uint32_t>(fmt, 0x30);
    uint32_t alpha = shl32(shr32(0xff, 8 - b30), b2c + b28 + b24);
    if (!src || !dst) return 0;
    uint32_t off = 0;
    for (uint32_t y = 0; y < height; ++y) {
        if (width == 0) continue;
        const uint8_t* p = src + (height - y - 1) * width * 3 + 1;
        for (uint32_t x = width; x != 0; --x) {
            uint32_t v = shl32(shr32(p[-1], 8 - b24), b2c + b28) | shl32(shr32(p[0], 8 - b28), b2c) |
                         shr32(p[1], 8 - b2c) | alpha;
            if (bpp > 0) {
                // Bei bpp > 4 läse das Original die folgenden Stapelplätze mit; hier nur die 4 Byte des Pixels.
                std::memcpy(dst + off, &v, bpp < 4 ? bpp : 4);
                off += bpp;
            }
            p += 3;
        }
    }
    return 1;
}
D3D_HOOK(0x1000f410, convert_rgb24_1000f410, "83 ec 2c 8b 54 24 40 53");

// Wie 0x1000f410 für 32-Bit-Bilder (4 Byte je Pixel, viertes Byte als Alpha mit Breite fmt+0x30).
// FUNCTION: D3D 0x1000f270
int __cdecl convert_rgb32_1000f270(const uint8_t* src, uint32_t width, uint32_t height, int bpp, void* fmt,
                                   uint8_t* dst) {
    uint32_t b24 = at<uint32_t>(fmt, 0x24);
    uint32_t b28 = at<uint32_t>(fmt, 0x28);
    uint32_t b2c = at<uint32_t>(fmt, 0x2c);
    uint32_t b30 = at<uint32_t>(fmt, 0x30);
    if (!src || !dst) return 0;
    uint32_t off = 0;
    for (uint32_t y = 0; y < height; ++y) {
        if (width == 0) continue;
        const uint8_t* p = src + (height - y - 1) * width * 4 + 1;
        for (uint32_t x = width; x != 0; --x) {
            uint32_t v = shl32(shr32(p[2], 8 - b30), b2c + b28 + b24) | shl32(shr32(p[-1], 8 - b24), b2c + b28) |
                         shl32(shr32(p[0], 8 - b28), b2c) | shr32(p[1], 8 - b2c);
            if (bpp > 0) {
                // Bei bpp > 4 läse das Original die folgenden Stapelplätze mit; hier nur die 4 Byte des Pixels.
                std::memcpy(dst + off, &v, bpp < 4 ? bpp : 4);
                off += bpp;
            }
            p += 4;
        }
    }
    return 1;
}
D3D_HOOK(0x1000f270, convert_rgb32_1000f270, "83 ec 34 8b 4c 24 48 53");

namespace {

// Originalfunktionen aus anderen Dateien (d3d_00.cpp, d3d_10.cpp); der Hook leitet auf deren Nachbau.
auto list_is_empty_10015ff0() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015ff0); }
auto list_first_10015fd0() { return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0); }
auto list_init_10015e50() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015e50); }
auto list_push_back_10015ec0() { return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015ec0); }
auto list_unlink_10015f00() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00); }
auto list_next_10015ea0() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t*)>(0x10015ea0); }
auto list_splice_back_10016000() { return d3d::orig<uint32_t* __cdecl(uint32_t*, uint32_t*)>(0x10016000); }
auto heap_free_10016620() { return d3d::orig<int __cdecl(uint32_t)>(0x10016620); }
auto heap_alloc_10016510() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510); }
auto colour_float4_to_argb_10015a60() { return d3d::orig<const float* __cdecl(const float*, uint32_t*)>(0x10015a60); }
auto vec3_transform_affine_10015c30() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015c30);
}
auto colour_net_contest_10007e00() { return d3d::orig<int __cdecl(int, int, int)>(0x10007e00); }
auto colour_net_alter_single_10007ee0() { return d3d::orig<void __cdecl(int, int, int, int, int)>(0x10007ee0); }
auto colour_net_alter_neighbours_10007f60() {
    return d3d::orig<void __cdecl(int, int, int, int, int)>(0x10007f60);
}

// Zeiger als 32-Bit-Wert bzw. umgekehrt (Win32).
inline uint32_t u32(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }
inline uint32_t* p32(uint32_t v) { return reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(v)); }

// Globals von 0x1000d1a0.
uint32_t& g_100ba9f0() { return d3d::global<uint32_t>(0x100ba9f0); }
uint32_t& g_100bb2dc() { return d3d::global<uint32_t>(0x100bb2dc); }
uint16_t& g_100bb3c0() { return d3d::global<uint16_t>(0x100bb3c0); }
uint32_t& g_100bb2a4() { return d3d::global<uint32_t>(0x100bb2a4); }
uint16_t& g_100bb2d8() { return d3d::global<uint16_t>(0x100bb2d8); }
uint16_t& g_100ba9f8() { return d3d::global<uint16_t>(0x100ba9f8); }
uint16_t* g_100ba010() { return &d3d::global<uint16_t>(0x100ba010); }  // Wörter, je Aufruf drei

// Globals von 0x1000bd90 (Beleuchtung).
float*& g_10039fd0() { return d3d::global<float*>(0x10039fd0); }  // vier floats (Grundfarbe)
float* g_10039fa8() { return &d3d::global<float>(0x10039fa8); }   // drei floats (Richtung)
float*& g_100ba008() { return d3d::global<float*>(0x100ba008); }  // drei floats
uint32_t& g_100ba000() { return d3d::global<uint32_t>(0x100ba000); }  // Anzahl der Lichter
uint8_t**& g_100ba004() { return d3d::global<uint8_t**>(0x100ba004); }  // Zeiger auf die Lichter
float& g_float_zero_100231b0() { return d3d::global<float>(0x100231b0); }
float& g_100231b8() { return d3d::global<float>(0x100231b8); }

// Globals von 0x1000ca70.
uint8_t*& g_100b9fec() { return d3d::global<uint8_t*>(0x100b9fec); }  // Eckpunkte zu 0x24 Byte
float*& g_100b9fe8() { return d3d::global<float*>(0x100b9fe8); }      // Matrix für 0x10015c30
uint32_t& g_10039fb4() { return d3d::global<uint32_t>(0x10039fb4); }
float& g_100231c0() { return d3d::global<float>(0x100231c0); }
float* g_100baa94() { return &d3d::global<float>(0x100baa94); }  // vier floats, +0x50/+0x54 zwei weitere

// Globals von 0x100080e0 (NeuQuant-Lernschleife), Namen wie in d3d_00.cpp.
int* g_colour_net_radpower() { return &d3d::global<int>(0x10039f18); }
void*& g_colour_net_picture() { return d3d::global<void*>(0x10039708); }
int& g_colour_net_sample() { return d3d::global<int>(0x1003970c); }
int& g_colour_net_length() { return d3d::global<int>(0x10039710); }
int& g_colour_net_alphadec() { return d3d::global<int>(0x10039714); }

// FILD qword {n, 0}, FMUL float *s, FSTP float, FLD, FISTP dword wie 0x1000d040 (Rundung nach dem Steuerwort).
__declspec(naked) int __cdecl x87_u32_mul_float_to_int(uint32_t /*n*/, const float* /*s*/) {
    __asm {
        sub esp, 8
        mov eax, [esp + 12]
        mov [esp], eax
        mov dword ptr [esp + 4], 0
        fild qword ptr [esp]
        mov eax, [esp + 16]
        fmul dword ptr [eax]
        fstp dword ptr [esp]
        fld dword ptr [esp]
        fistp dword ptr [esp]
        mov eax, [esp]
        add esp, 8
        ret
    }
}

// 0x1000bd90, Grundteil: d = c[2]*n[2] + c[1]*n[1] + c[0]*n[0] im Register; d < *zero oder NaN (TEST AH,1):
// col[k] = col[k] - d * g[k] für k = 0..2.
__declspec(naked) void __cdecl x87_ambient_minus(const float* /*c*/, const float* /*n*/, const float* /*zero*/,
                                                 const float* /*g*/, float* /*col*/) {
    __asm {
        mov ecx, [esp + 4]
        mov edx, [esp + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [edx + 8]
        fld dword ptr [ecx + 4]
        fmul dword ptr [edx + 4]
        faddp st(1), st
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        faddp st(1), st
        mov ecx, [esp + 12]
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 1
        jz skip
        mov ecx, [esp + 16]
        mov edx, [esp + 20]
        fld st(0)
        fmul dword ptr [ecx]
        fsubr dword ptr [edx]
        fstp dword ptr [edx]
        fld st(0)
        fmul dword ptr [ecx + 4]
        fsubr dword ptr [edx + 4]
        fstp dword ptr [edx + 4]
        fmul dword ptr [ecx + 8]
        fsubr dword ptr [edx + 8]
        fstp dword ptr [edx + 8]
        ret
    skip:
        fstp st(0)
        ret
    }
}

// 0x1000bd90, ein Licht L: d = L48*n[2] + L44*n[1] + L40*n[0] im Register; d > *zero (TEST AH,0x41, NaN nein):
// d *= L5c, col[k] += d * L[0xa0 + 4k].
__declspec(naked) void __cdecl x87_light_add(const uint8_t* /*light*/, const float* /*n*/, const float* /*zero*/,
                                             float* /*col*/) {
    __asm {
        mov ecx, [esp + 4]
        mov edx, [esp + 8]
        fld dword ptr [ecx + 0x48]
        fmul dword ptr [edx + 8]
        fld dword ptr [ecx + 0x44]
        fmul dword ptr [edx + 4]
        faddp st(1), st
        fld dword ptr [ecx + 0x40]
        fmul dword ptr [edx]
        faddp st(1), st
        mov eax, [esp + 12]
        fcom dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz skip
        mov eax, [esp + 16]
        fmul dword ptr [ecx + 0x5c]
        fld st(0)
        fmul dword ptr [ecx + 0xa0]
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        fld st(0)
        fmul dword ptr [ecx + 0xa4]
        fadd dword ptr [eax + 4]
        fstp dword ptr [eax + 4]
        fmul dword ptr [ecx + 0xa8]
        fadd dword ptr [eax + 8]
        fstp dword ptr [eax + 8]
        ret
    skip:
        fstp st(0)
        ret
    }
}

// 0x1000ca70, Projektion: w = *c / t[2] im Register; out[0] = vp[0]*t[0]*w + vp[2], out[1] = vp[1]*t[1]*w + vp[3],
// out[2] = t[2] = vp[0x14] - vp[0x15]*w, out[3] = w.
__declspec(naked) void __cdecl x87_project_vertex(float* /*t*/, const float* /*c*/, const float* /*vp*/,
                                                  float* /*out*/) {
    __asm {
        mov ecx, [esp + 4]
        mov eax, [esp + 8]
        mov edx, [esp + 12]
        fld dword ptr [eax]
        fdiv dword ptr [ecx + 8]
        mov eax, [esp + 16]
        fld dword ptr [edx]
        fmul dword ptr [ecx]
        fmul st, st(1)
        fadd dword ptr [edx + 8]
        fstp dword ptr [eax]
        fld dword ptr [edx + 4]
        fmul dword ptr [ecx + 4]
        fmul st, st(1)
        fadd dword ptr [edx + 0xc]
        fstp dword ptr [eax + 4]
        fld dword ptr [edx + 0x54]
        fmul st, st(1)
        fsubr dword ptr [edx + 0x50]
        fst dword ptr [ecx + 8]
        fstp dword ptr [eax + 8]
        fstp dword ptr [eax + 0xc]
        ret
    }
}

}  // namespace

// Gibt den Puffer an +0x2c und dann das Objekt selbst frei (Heap 0x10016510/0x10016620); erster Parameter
// unbenutzt. EAX beim RET: Ergebnis des zweiten heap_free.
// FUNCTION: D3D 0x100088f0
int __cdecl object_free_with_buffer2c_100088f0(uint32_t /*unused*/, uint8_t* p) {
    heap_free_10016620()(at<uint32_t>(p, 0x2c));
    at<uint32_t>(p, 0x2c) = 0;
    at<uint32_t>(p, 0x28) = 0;
    return heap_free_10016620()(u32(p));
}
D3D_HOOK(0x100088f0, object_free_with_buffer2c_100088f0, "56 8b 74 24 0c 8b 46 2c");

// Gibt den Puffer an +0x24 frei und nullt +0x24/+0x20. EAX beim RET: Ergebnis von heap_free, 0 ohne Puffer.
// FUNCTION: D3D 0x10008430
int __cdecl buffer24_free_10008430(uint8_t* p) {
    if (!p) return 0;  // Original: EAX unverändert
    uint32_t buf = at<uint32_t>(p, 0x24);
    if (!buf) return 0;
    int r = heap_free_10016620()(buf);
    at<uint32_t>(p, 0x24) = 0;
    at<uint32_t>(p, 0x20) = 0;
    return r;
}
D3D_HOOK(0x10008430, buffer24_free_10008430, "56 8b 74 24 08 85 f6");

// Ruft für jeden Knoten der Liste p+0x118 dessen Rückruf +0x24 (cdecl, Knoten als Argument); Aufrufer
// SPPD_BeginScene. EAX beim RET: 0 (letztes list_first/list_next).
// FUNCTION: D3D 0x10009fc0
int __cdecl listeners_call_begin_scene_10009fc0(uint8_t* p) {
    uint32_t* head = &at<uint32_t>(p, 0x118);
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_next_10015ea0()(u32(head), p32(n))) {
        at<void(__cdecl*)(uint32_t)>(p32(n), 0x24)(n);
    }
    return 0;
}
D3D_HOOK(0x10009fc0, listeners_call_begin_scene_10009fc0, "8b 44 24 04 56 57 8d b8 18 01 00 00");

// Verschiebt alle Knoten der Liste p+0x40 ans Ende der Liste [p+0x3c]+0x128. EAX beim RET: 1 (list_is_empty).
// FUNCTION: D3D 0x10009310
int __cdecl list40_move_to_owner128_10009310(uint8_t* p) {
    uint32_t* head = &at<uint32_t>(p, 0x40);
    int empty = list_is_empty_10015ff0()(head);
    while (empty == 0) {
        uint32_t n = list_first_10015fd0()(head);
        list_unlink_10015f00()(p32(n));
        list_push_back_10015ec0()(p32(at<uint32_t>(p, 0x3c) + 0x128), p32(n));
        empty = list_is_empty_10015ff0()(head);
    }
    return empty;
}
D3D_HOOK(0x10009310, list40_move_to_owner128_10009310, "53 8b 5c 24 08 57 8d 7b 40");

// Hängt die Liste p+0x130 an p+0x120 und ruft dann für jeden Knoten der Liste p+0x118 dessen Rückruf +0x28
// (cdecl); Aufrufer SPPD_EndScene. EAX beim RET: 0.
// FUNCTION: D3D 0x1000a000
int __cdecl listeners_call_end_scene_1000a000(uint8_t* p) {
    list_splice_back_10016000()(&at<uint32_t>(p, 0x120), &at<uint32_t>(p, 0x130));
    uint32_t* head = &at<uint32_t>(p, 0x118);
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_next_10015ea0()(u32(head), p32(n))) {
        at<void(__cdecl*)(uint32_t)>(p32(n), 0x28)(n);
    }
    return 0;
}
D3D_HOOK(0x1000a000, listeners_call_end_scene_1000a000, "56 8b 74 24 08 57 8d 86 30 01 00 00");

// Legt [p+0x30] Fächer zu 0x20 Byte ab [p+0x2c] an: drei leere Listen (+0, +8, +0x18), +0x10 = 0, +0x14 = p.
// Erster Parameter unbenutzt. EAX beim RET: [p+0x30].
// FUNCTION: D3D 0x10009180
uint32_t __cdecl buckets_init_10009180(uint32_t /*unused*/, uint8_t* p) {
    uint32_t count = at<uint32_t>(p, 0x30);
    if (count == 0) return count;
    uint32_t i = 0;
    uint32_t off = 0;
    do {
        uint8_t* e = at<uint8_t*>(p, 0x2c) + off;
        list_init_10015e50()(&at<uint32_t>(e, 0));
        list_init_10015e50()(&at<uint32_t>(e, 8));
        list_init_10015e50()(&at<uint32_t>(e, 0x18));
        at<uint32_t>(e, 0x10) = 0;
        at<uint8_t*>(e, 0x14) = p;
        count = at<uint32_t>(p, 0x30);
        ++i;
        off += 0x20;
    } while (i < count);
    return count;
}
D3D_HOOK(0x10009180, buckets_init_10009180, "53 57 8b 7c 24 10 33 db");

// Auswahl des Pixelformats: cand gilt (0x1000e9d0 mit flag) und hat mehr Farbbits (+0x24+0x28+0x2c), bei
// Gleichstand weniger Alphabits (+0x30) als best, oder best fehlt: cand, sonst best.
// FUNCTION: D3D 0x1000ea40
uint8_t* __cdecl format_pick_more_colour_bits_1000ea40(uint8_t* best, uint8_t* cand, int flag) {
    if (!format_bits_valid_1000e9d0(cand, flag)) return best;
    if (!best) return cand;
    uint32_t sb = at<uint32_t>(best, 0x2c) + at<uint32_t>(best, 0x28) + at<uint32_t>(best, 0x24);
    uint32_t sc = at<uint32_t>(cand, 0x2c) + at<uint32_t>(cand, 0x28) + at<uint32_t>(cand, 0x24);
    if (sb < sc) return cand;
    if (sb != sc) return best;
    return at<uint32_t>(best, 0x30) > at<uint32_t>(cand, 0x30) ? cand : best;
}
D3D_HOOK(0x1000ea40, format_pick_more_colour_bits_1000ea40, "8b 44 24 0c 56 8b 74 24 0c");

// Wie 0x1000ea40, aber zuerst mehr Alphabits (+0x30), bei Gleichstand mehr Farbbits.
// FUNCTION: D3D 0x1000eaa0
uint8_t* __cdecl format_pick_more_alpha_bits_1000eaa0(uint8_t* best, uint8_t* cand, int flag) {
    if (!format_bits_valid_1000e9d0(cand, flag)) return best;
    if (!best) return cand;
    uint32_t ab = at<uint32_t>(best, 0x30);
    uint32_t ac = at<uint32_t>(cand, 0x30);
    if (ab < ac) return cand;
    if (ab != ac) return best;
    uint32_t sb = at<uint32_t>(best, 0x2c) + at<uint32_t>(best, 0x28) + at<uint32_t>(best, 0x24);
    uint32_t sc = at<uint32_t>(cand, 0x28) + at<uint32_t>(cand, 0x2c) + at<uint32_t>(cand, 0x24);
    return sb < sc ? cand : best;
}
D3D_HOOK(0x1000eaa0, format_pick_more_alpha_bits_1000eaa0, "8b 44 24 0c 56 8b 74 24 0c");

// record_fill_1000d0e0(a, b); ist [0x100ba9f0] != [0x100bb2dc], zusätzlich drei Indexwörter an
// 0x100ba010 + [0x100bb3c0]*2 schreiben ([0x100bb2d8] und [0x100ba9f8] je nach Bit [0x100bb2a4] vertauscht,
// dann [0x100bb2da]) und [0x100bb3c0] += 3. EAX beim RET: Eintragszeiger bzw. Zeiger auf die drei Wörter.
// FUNCTION: D3D 0x1000d1a0
uint32_t __cdecl record_fill_add_indices_1000d1a0(int a, int b) {
    if (g_100ba9f0() == g_100bb2dc()) return u32(record_fill_1000d0e0(a, b));
    record_fill_1000d0e0(a, b);
    uint32_t base = u32(g_100ba010()) + static_cast<uint32_t>(g_100bb3c0()) * 2;
    *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(base + g_100bb2a4() * 2)) = g_100bb2d8();
    *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(base + (g_100bb2a4() ^ 1) * 2)) = g_100ba9f8();
    *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(base + 4)) = g_100bb2da();
    g_100bb3c0() = static_cast<uint16_t>(g_100bb3c0() + 3);
    return base;
}
D3D_HOOK(0x1000d1a0, record_fill_add_indices_1000d1a0, "a1 f0 a9 0b 10 8b 0d dc b2 0b 10");

// Löst einen Vertex-Batch (Aufbau siehe 0x100091d0) vom Knoten: Knoten optional aus seiner Liste lösen, Batch
// [node+0x10] entsperren, ohne Indizes (+0x20 == 0) in die Liste owner+0x120 hängen; alle Knoten der Liste
// node+8 mit +0x20 = +0x10 = 0 in die Liste [owner+0x138] (owner = [[node+0x14]+0x3c]). EAX beim RET: 0.
// FUNCTION: D3D 0x10009a60
int __cdecl vertex_batch_detach_10009a60(uint8_t* node, int unlink) {
    if (at<uint32_t>(node, 0x10) == 0) return 0;  // Original: EAX unverändert
    uint8_t* owner = at<uint8_t*>(at<uint8_t*>(node, 0x14), 0x3c);
    if (unlink) list_unlink_10015f00()(reinterpret_cast<uint32_t*>(node));
    vertex_buffer_unlock_100092e0(at<void*>(node, 0x10));
    uint8_t* batch = at<uint8_t*>(node, 0x10);
    if (at<uint32_t>(batch, 0x20) == 0) {
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(batch));
        list_push_back_10015ec0()(&at<uint32_t>(owner, 0x120), at<uint32_t*>(node, 0x10));
    }
    uint32_t* head = &at<uint32_t>(node, 8);
    at<uint32_t>(node, 0x10) = 0;
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_first_10015fd0()(head)) {
        list_unlink_10015f00()(p32(n));
        at<uint32_t>(p32(n), 0x20) = 0;
        at<uint32_t>(p32(n), 0x10) = 0;
        list_push_back_10015ec0()(at<uint32_t*>(owner, 0x138), p32(n));
    }
    return 0;
}
D3D_HOOK(0x10009a60, vertex_batch_detach_10009a60, "53 55 56 8b 74 24 10");

// Sortiert item in die Fächerliste von p ein: Fach = round([p+0x30] * float item+0x10), höchstens [p+0x30]-1
// (vorzeichenbehaftet), Fächer zu 0x20 Byte ab [p+0x2c], Liste an +0x18. item kommt vor den ersten Knoten,
// dessen +0x10 (als uint32 verglichen) kleiner ist, sonst ans Ende. EAX beim RET: 1 (list_push_back).
// FUNCTION: D3D 0x1000d040
int __cdecl bucket_insert_sorted_1000d040(uint8_t* p, uint32_t* item) {
    int idx = x87_u32_mul_float_to_int(at<uint32_t>(p, 0x30), reinterpret_cast<const float*>(&item[4]));
    int count = at<int>(p, 0x30);
    if (idx >= count) idx = count - 1;
    uint32_t* head = p32((static_cast<uint32_t>(idx) << 5) + at<uint32_t>(p, 0x2c) + 0x18);
    uint32_t n = list_first_10015fd0()(head);
    while (n) {
        if (item[4] > p32(n)[4]) return list_push_back_10015ec0()(p32(n), item);
        n = list_next_10015ea0()(u32(head), p32(n));
    }
    return list_push_back_10015ec0()(head, item);
}
D3D_HOOK(0x1000d040, bucket_insert_sorted_1000d040, "55 8b ec 83 ec 08 8b 4d 08");

// Legt einen Vertex-Batch an: Vertex-Puffer (0x100090f0, count Eckpunkte zu 0x20 Byte) und aus dem Heap
// [dev+0x114] n Indexwörter und den Kopf (0x30 Byte): +8 = 0x20, +0xc = count, +0x10 = 0, +0x14/+0x18 = 0,
// +0x1c = n, +0x20 = 0, +0x28 = Puffer, +0x2c = Indizes. Bei Fehler wird das schon Angelegte freigegeben, 0.
// FUNCTION: D3D 0x100091d0
uint8_t* __cdecl vertex_batch_create_100091d0(uint8_t* dev, uint32_t count, uint32_t n) {
    uint32_t vb = vertex_buffer_create_100090f0(dev, count);
    if (!vb) return nullptr;
    uint32_t idx = heap_alloc_10016510()(at<uint32_t>(dev, 0x114), n * 2);
    if (!idx) {
        vertex_buffer_release_10009160(p32(vb));
        return nullptr;
    }
    uint8_t* b = reinterpret_cast<uint8_t*>(p32(heap_alloc_10016510()(at<uint32_t>(dev, 0x114), 0x30)));
    if (!b) {
        heap_free_10016620()(idx);
        vertex_buffer_release_10009160(p32(vb));
        return nullptr;
    }
    at<uint32_t>(b, 0x28) = vb;
    at<uint32_t>(b, 0xc) = count;
    at<uint32_t>(b, 0x2c) = idx;
    at<uint32_t>(b, 0x1c) = n;
    at<uint32_t>(b, 0x20) = 0;
    at<uint32_t>(b, 0x10) = 0;
    at<uint32_t>(b, 0x8) = 0x20;
    at<uint32_t>(b, 0x14) = 0;
    at<uint32_t>(b, 0x18) = 0;
    return b;
}
D3D_HOOK(0x100091d0, vertex_batch_create_100091d0, "8b 44 24 08 53 55 56");

// Farbe für die Normale n: Grundfarbe [0x10039fd0] (4 floats), bei Richtung 0x10039fa8 · n < 0 (oder NaN) minus
// d * [0x100ba008]; dazu je Licht aus [0x100ba004] (Anzahl [0x100ba000]) mit L40..48 · n > 0 der Beitrag
// d * L5c * La0..a8; Kanäle über [0x100231b8] auf 255, dann 0x10015a60. EAX beim RET: die ARGB-Farbe.
// FUNCTION: D3D 0x1000bd90
uint32_t __cdecl light_colour_for_normal_1000bd90(const float* n) {
    float col[4];
    const float* amb = g_10039fd0();
    col[0] = amb[0];
    col[1] = amb[1];
    col[2] = amb[2];
    col[3] = amb[3];
    const float* zero = &g_float_zero_100231b0();
    x87_ambient_minus(g_10039fa8(), n, zero, g_100ba008(), col);
    uint32_t count = g_100ba000();
    if (count != 0) {
        uint8_t** lights = g_100ba004();
        do {
            x87_light_add(*lights, n, zero, col);
            ++lights;
        } while (--count != 0);
    }
    for (int k = 0; k < 3; ++k) {
        if (col[k] > g_100231b8()) col[k] = 255.0f;
    }
    uint32_t out = 0;
    colour_float4_to_argb_10015a60()(col, &out);
    return out;
}
D3D_HOOK(0x1000bd90, light_colour_for_normal_1000bd90, "83 ec 10 a1 d0 9f 03 10");

// Hängt das Dreieck tri (Eckpunktindizes an +0x14..+0x1c) an den Vertex-Batch b: Eckpunkte, die in diesem Bild
// (Stempel 0x10039fb8, Kennung b+0x24 in der Tabelle 0x10039fd8) noch nicht im Batch stehen, werden mit
// 0x10015c30 transformiert, projiziert und an [b+0x18] geschrieben (Index [b+0x10]++); danach je Eckpunkt dessen
// Index an [b+0x2c][[b+0x20]++]. Aufrufer SPPD_RenderNodeNonClippedNCVB. EAX beim RET: 0.
// FUNCTION: D3D 0x1000ca70
int __cdecl vertex_batch_add_triangle_1000ca70(uint8_t* tri, uint8_t* b) {
    float* out = at<float*>(b, 0x18);
    const uint32_t* ids = &at<uint32_t>(tri, 0x14);
    Entry8* table = g_table_10039fd8();
    for (int k = 0; k < 3; ++k) {
        uint32_t id = ids[k];
        Entry8& e = table[id];
        uint8_t* v = g_100b9fec() + id * 0x24;
        uint32_t stamp = g_10039fb8();
        if (e.a != stamp || e.c != at<uint16_t>(b, 0x24)) {
            e.a = stamp;
            e.c = at<uint16_t>(b, 0x24);
            e.b = at<uint16_t>(b, 0x10);
            ++at<uint32_t>(b, 0x10);
            float t[3];
            vec3_transform_affine_10015c30()(g_100b9fe8(), reinterpret_cast<const float*>(v), t);
            uint32_t* o = reinterpret_cast<uint32_t*>(out);
            o[6] = at<uint32_t>(v, 0x1c);
            o[7] = at<uint32_t>(v, 0x20);
            o[4] = 0xffffffffu;
            x87_project_vertex(t, &g_100231c0(), g_100baa94(), out);
            o[5] = g_10039fb4();
            out += 8;
        }
        at<uint16_t*>(b, 0x2c)[at<uint32_t>(b, 0x20)] = e.b;
        ++at<uint32_t>(b, 0x20);
    }
    at<float*>(b, 0x18) = out;
    return 0;
}
D3D_HOOK(0x1000ca70, vertex_batch_add_triangle_1000ca70, "83 ec 0c 8b 44 24 10 53");

// Lernschleife des Farbnetzes (NeuQuant learn): Bild [0x10039708], Länge [0x10039710], Abtastfaktor
// [0x1003970c]; alpha 1024, Radius 2048 (>> 6), Schrittweite nach Teilbarkeit der Länge durch 499/491/487.
// EAX beim RET: Anzahl der Lernschritte length / (3 * sample).
// FUNCTION: D3D 0x100080e0
int __cdecl colour_net_learn_100080e0() {
    const int sample = g_colour_net_sample();
    const int length = g_colour_net_length();
    int alpha = 0x400;
    int radius = 0x800;
    g_colour_net_alphadec() = (sample - 1) / 3 + 30;
    const uint8_t* p = static_cast<const uint8_t*>(g_colour_net_picture());
    const uint8_t* lim = p + length;
    const int samplepixels = length / (sample * 3);
    int delta = samplepixels / 100;
    if (delta == 0) delta = 1;
    int rad = 0x20;
    int* radpower = g_colour_net_radpower();
    for (int i = 0; i < 32; ++i) radpower[i] = (((0x400 - i * i) << 8) / 1024) << 10;
    int step;
    if (length % 499 != 0) {
        step = 0x5d9;
    } else if (length % 491 != 0) {
        step = 0x5c1;
    } else {
        step = length % 487 != 0 ? 0x5b5 : 0x5e5;
    }
    for (int i = 0; i < samplepixels;) {
        const int b = p[0] << 4;
        const int g = p[1] << 4;
        const int r = p[2] << 4;
        const int j = colour_net_contest_10007e00()(b, g, r);
        colour_net_alter_single_10007ee0()(alpha, j, b, g, r);
        if (rad != 0) colour_net_alter_neighbours_10007f60()(rad, j, b, g, r);
        p += step;
        if (p >= lim) p -= g_colour_net_length();
        ++i;
        if (i % delta == 0) {
            alpha -= alpha / g_colour_net_alphadec();
            // radius -= radius / 30, wie im Original über die Multiplikation mit 0x77777777.
            int hi = static_cast<int>((static_cast<int64_t>(0x77777777) * radius) >> 32);
            hi = static_cast<int>(static_cast<uint32_t>(hi) - static_cast<uint32_t>(radius));
            hi >>= 4;
            hi += static_cast<int>(static_cast<uint32_t>(hi) >> 31);
            radius += hi;
            rad = radius >> 6;
            if (rad <= 1) rad = 0;
            for (int k = 0; k < rad; ++k) {
                radpower[k] = ((rad * rad - k * k) << 8) / (rad * rad) * alpha;
            }
        }
    }
    return samplepixels;
}
D3D_HOOK(0x100080e0, colour_net_learn_100080e0, "83 ec 24 53 55 56");
