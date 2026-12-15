// Nachbauten aus D3D.dll, 0x10008000 bis 0x1000ffff, Beleg ghidra/dump.py --modul D3D <adresse>.
#include <cstdint>
#include <cstring>
#include <utility>

#include "../hook.h"
#include "../letterbox.h"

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
int& g_vertex_buffer_count() {
    return d3d::global<int>(0x10037254);
}

// Tabelle der Bitbreiten (vier floats) mit zwei Ergebniswerten je Eintrag, 6 Einträge ab 0x100284b0.
struct FormatBitsEntry {
    float bits[4];
    uint32_t out1;
    uint32_t out2;
};
FormatBitsEntry* g_format_bits_table() {
    return &d3d::global<FormatBitsEntry>(0x100284b0);
}

// 0x10000 Einträge zu 8 Byte ab 0x10039fd8, danach ein Wort an 0x100b9fd8.
struct Entry8 {
    uint32_t a;
    uint16_t b;
    uint16_t c;
};
Entry8* g_table_10039fd8() {
    return &d3d::global<Entry8>(0x10039fd8);
}
uint32_t& g_10039fb8() {
    return d3d::global<uint32_t>(0x10039fb8);
}
uint16_t& g_100b9fd8() {
    return d3d::global<uint16_t>(0x100b9fd8);
}

// Globals von 0x1000d0e0.
uint8_t*& g_100bb3d8() {
    return d3d::global<uint8_t*>(0x100bb3d8);
}  // Einträge zu 0x1c Byte
uint8_t*& g_100bb284() {
    return d3d::global<uint8_t*>(0x100bb284);
}  // Einträge zu 8 Byte
uint8_t*& g_100bb2d0() {
    return d3d::global<uint8_t*>(0x100bb2d0);
}  // Einträge zu 0x10 Byte
float*& g_100bb2cc() {
    return d3d::global<float*>(0x100bb2cc);
}  // drei floats
uint16_t& g_100bb2da() {
    return d3d::global<uint16_t>(0x100bb2da);
}
float& g_100bb3e0() {
    return d3d::global<float>(0x100bb3e0);
}
float& g_100bb3e4() {
    return d3d::global<float>(0x100bb3e4);
}
float& g_100bb3e8() {
    return d3d::global<float>(0x100bb3e8);
}
float& g_100bb280() {
    return d3d::global<float>(0x100bb280);
}
float& g_100bb29c() {
    return d3d::global<float>(0x100bb29c);
}
uint8_t* g_records_100ba140() {
    return &d3d::global<uint8_t>(0x100ba140);
}  // Einträge zu 0x24 Byte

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
inline uint32_t shr32(uint32_t v, uint32_t n) {
    return v >> (n & 31);
}
inline uint32_t shl32(uint32_t v, uint32_t n) {
    return v << (n & 31);
}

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
auto list_is_empty_10015ff0() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015ff0);
}
auto list_first_10015fd0() {
    return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0);
}
auto list_init_10015e50() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015e50);
}
auto list_push_back_10015ec0() {
    return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015ec0);
}
auto list_unlink_10015f00() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00);
}
auto list_next_10015ea0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t*)>(0x10015ea0);
}
auto list_splice_back_10016000() {
    return d3d::orig<uint32_t* __cdecl(uint32_t*, uint32_t*)>(0x10016000);
}
auto heap_free_10016620() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10016620);
}
auto heap_alloc_10016510() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510);
}
auto colour_float4_to_argb_10015a60() {
    return d3d::orig<const float* __cdecl(const float*, uint32_t*)>(0x10015a60);
}
auto vec3_transform_affine_10015c30() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015c30);
}
auto colour_net_contest_10007e00() {
    return d3d::orig<int __cdecl(int, int, int)>(0x10007e00);
}
auto colour_net_alter_single_10007ee0() {
    return d3d::orig<void __cdecl(int, int, int, int, int)>(0x10007ee0);
}
auto colour_net_alter_neighbours_10007f60() {
    return d3d::orig<void __cdecl(int, int, int, int, int)>(0x10007f60);
}

// Zeiger als 32-Bit-Wert bzw. umgekehrt (Win32).
inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}
inline uint32_t* p32(uint32_t v) {
    return reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(v));
}

// Globals von 0x1000d1a0.
uint32_t& g_100ba9f0() {
    return d3d::global<uint32_t>(0x100ba9f0);
}
uint32_t& g_100bb2dc() {
    return d3d::global<uint32_t>(0x100bb2dc);
}
uint16_t& g_100bb3c0() {
    return d3d::global<uint16_t>(0x100bb3c0);
}
uint32_t& g_100bb2a4() {
    return d3d::global<uint32_t>(0x100bb2a4);
}
uint16_t& g_100bb2d8() {
    return d3d::global<uint16_t>(0x100bb2d8);
}
uint16_t& g_100ba9f8() {
    return d3d::global<uint16_t>(0x100ba9f8);
}
uint16_t* g_100ba010() {
    return &d3d::global<uint16_t>(0x100ba010);
}  // Wörter, je Aufruf drei

// Globals von 0x1000bd90 (Beleuchtung).
float*& g_10039fd0() {
    return d3d::global<float*>(0x10039fd0);
}  // vier floats (Grundfarbe)
float* g_10039fa8() {
    return &d3d::global<float>(0x10039fa8);
}  // drei floats (Richtung)
float*& g_100ba008() {
    return d3d::global<float*>(0x100ba008);
}  // drei floats
uint32_t& g_100ba000() {
    return d3d::global<uint32_t>(0x100ba000);
}  // Anzahl der Lichter
uint8_t**& g_100ba004() {
    return d3d::global<uint8_t**>(0x100ba004);
}  // Zeiger auf die Lichter
float& g_float_zero_100231b0() {
    return d3d::global<float>(0x100231b0);
}
float& g_100231b8() {
    return d3d::global<float>(0x100231b8);
}

// Globals von 0x1000ca70.
uint8_t*& g_100b9fec() {
    return d3d::global<uint8_t*>(0x100b9fec);
}  // Eckpunkte zu 0x24 Byte
float*& g_100b9fe8() {
    return d3d::global<float*>(0x100b9fe8);
}  // Matrix für 0x10015c30
uint32_t& g_10039fb4() {
    return d3d::global<uint32_t>(0x10039fb4);
}
float& g_100231c0() {
    return d3d::global<float>(0x100231c0);
}
float* g_100baa94() {
    return &d3d::global<float>(0x100baa94);
}  // vier floats, +0x50/+0x54 zwei weitere

// Globals von 0x100080e0 (NeuQuant-Lernschleife), Namen wie in d3d_00.cpp.
int* g_colour_net_radpower() {
    return &d3d::global<int>(0x10039f18);
}
void*& g_colour_net_picture() {
    return d3d::global<void*>(0x10039708);
}
int& g_colour_net_sample() {
    return d3d::global<int>(0x1003970c);
}
int& g_colour_net_length() {
    return d3d::global<int>(0x10039710);
}
int& g_colour_net_alphadec() {
    return d3d::global<int>(0x10039714);
}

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

// Nachbauten aus dem Paket d3_2 (Texturcache, Feature-Typen und deren Flush).
extern "C" const GUID SPPD_GUID;  // d3d.cpp, gleiche 16 Byte wie das Original an 0x10026ee0

namespace {

// Namen wie in d3d_00.cpp bzw. d3d_10.cpp.
uint32_t* g_render_state() {
    return &d3d::global<uint32_t>(0x100baa80);
}
uint32_t& g_1003724c() {
    return d3d::global<uint32_t>(0x1003724c);
}
auto set_field8_10015e30() {
    return d3d::orig<int __cdecl(uint8_t*, uint32_t)>(0x10015e30);
}
auto list_insert_sorted_10015f20() {
    return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015f20);
}

// Noch nicht nachgebaute Originalfunktionen (Signatur aus PUSH und ADD ESP der Aufrufer).
auto format_list_pick_1000eb00() {
    return d3d::orig<int __cdecl(uint32_t, uint32_t, uint8_t**, uint8_t**)>(0x1000eb00);
}
auto texture_slot_load_10010f40() {
    return d3d::orig<int __cdecl(uint8_t*, uint32_t)>(0x10010f40);
}
auto texture_slot_unload_10010e80() {
    return d3d::orig<int __cdecl(uint8_t*, uint32_t, int)>(0x10010e80);
}
auto debug_printf_10016040() {
    return d3d::orig<int __cdecl(const char*, ...)>(0x10016040);
}  // Debugausgabe (printf-Format)
// CRT der Original-DLL (Bedeutung aus dem Gebrauch, nicht belegt): strncpy, _splitpath, _makepath, _strlwr, strstr,
// strncmp, sscanf.
auto crt_fullpath_10017cc6() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x10017cc6);
}
auto crt_splitpath_10017b7f() {
    return d3d::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x10017b7f);
}
auto crt_makepath_10017aee() {
    return d3d::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x10017aee);
}
auto fn_10022ad0() {
    return d3d::orig<char* __cdecl(char*)>(0x10022ad0);
}
auto crt_strstr_10017970() {
    return d3d::orig<char* __cdecl(const char*, const char*)>(0x10017970);
}
auto crt_strncmp_10017930() {
    return d3d::orig<int __cdecl(const char*, const char*, uint32_t)>(0x10017930);
}
auto crt_sscanf_100178f2() {
    return d3d::orig<int __cdecl(const char*, const char*, ...)>(0x100178f2);
}

uint32_t& g_10039f9c() {
    return d3d::global<uint32_t>(0x10039f9c);
}
void*& g_10039fa0() {
    return d3d::global<void*>(0x10039fa0);
}

// Zeichenkette der Original-DLL an va.
const char* str_at(uint32_t va) {
    return &d3d::global<const char>(va);
}

// Rückrufe eines Feature-Typs (cdecl, die Aufrufer räumen den Stapel mit dem nächsten ADD ESP).
using FeatureCb1 = void(__cdecl*)(uint8_t*);
using FeatureCb2 = void(__cdecl*)(uint8_t*, uint32_t);

}  // namespace

// Nachbauten weiter unten in dieser Datei, von den Funktionen hier direkt gerufen.
uint8_t* __cdecl texture_cache_desc_read_10008600(void* dev, const char* dir);
int __cdecl texture_cache_desc_write_10008920(void* dev, const char* path, uint8_t* desc);
int __cdecl precache_ppm_files_recursive_10008c20();
int __cdecl node_draw_batches_10009b00(uint8_t* node, int detach);

// Beschreibung des aktuellen Geräts für den Texturcache: aus s = [[dev+0x74]+8] (mit s+0x384 != 0) über 0x1000eb00
// zwei Blöcke; Kopf 0x28 Byte (16 Byte aus [s+0x384]+4, SPPD_GUID an +0x10, +0x20 = 2, +0x24 = Puffer 0x40 Byte mit
// beiden 32-Byte-Blöcken), Heap [s+0x10c]. 0 bei Fehler.
// FUNCTION: D3D 0x10008300
uint8_t* __cdecl texture_cache_desc_create_10008300(void* dev) {
    if (!dev) return nullptr;
    uint8_t* a = at<uint8_t*>(dev, 0x74);
    if (!a) return nullptr;
    uint8_t* s = at<uint8_t*>(a, 8);
    if (!s) return nullptr;
    if (at<uint32_t>(s, 0x384) == 0) return nullptr;
    uint8_t* blk_hi = nullptr;                     // Stapelplatz [ESP+0xc]
    uint8_t* blk_lo = static_cast<uint8_t*>(dev);  // Parameterplatz, von 0x1000eb00 überschrieben
    if (format_list_pick_1000eb00()(at<uint32_t>(s, 0x3a0), at<uint32_t>(s, 0x1b0), &blk_hi, &blk_lo) != 1)
        return nullptr;
    uint8_t* d = reinterpret_cast<uint8_t*>(p32(heap_alloc_10016510()(at<uint32_t>(s, 0x10c), 0x28)));
    if (!d) return nullptr;
    uint8_t* buf = reinterpret_cast<uint8_t*>(p32(heap_alloc_10016510()(at<uint32_t>(s, 0x10c), 0x40)));
    at<uint8_t*>(d, 0x24) = buf;
    if (!buf) {
        heap_free_10016620()(u32(d));
        return nullptr;
    }
    std::memcpy(d + 0x10, &SPPD_GUID, 16);
    std::memcpy(d, at<uint8_t*>(s, 0x384) + 4, 16);
    std::memcpy(buf, blk_lo + 4, 0x20);
    std::memcpy(at<uint8_t*>(d, 0x24) + 0x20, blk_hi + 4, 0x20);
    at<uint32_t>(d, 0x20) = 2;
    return d;
}
D3D_HOOK(0x10008300, texture_cache_desc_create_10008300, "51 8b 44 24 08 53 56 57");

// Sucht in text (len Positionen) eine Stelle, an der key steht und sscanf " %s = %s " zwei Felder liest, und wandelt
// den Wert als Hexbytes, je Byte erst das untere, dann das obere Halbbyte (Gegenstück zu 0x100085a0). Ist *size
// kleiner als len(wert)/2 oder steht ein Nicht-Hexzeichen darin: 0 (Bytes bis dahin schon geschrieben). Sonst
// *size = len(wert)/2 und 1. Ghidra führt sie als stdcall ohne Parameter, das Original endet mit RET ohne Operand.
// FUNCTION: D3D 0x10008460
int __cdecl text_read_hex_value_10008460(const char* text, uint32_t len, const char* key, uint8_t* out,
                                         uint32_t* size) {
    char value[0x800];
    char name[0x800];
    if (len == 0) return 0;
    uint32_t i = 0;
    for (;;) {
        if (crt_strncmp_10017930()(text, key, static_cast<uint32_t>(std::strlen(key))) == 0 &&
            crt_sscanf_100178f2()(text, str_at(0x1002836c), name, value) == 2) {
            break;
        }
        ++i;
        ++text;
        if (i >= len) return 0;
    }
    uint32_t vlen = static_cast<uint32_t>(std::strlen(value));
    uint32_t half = vlen >> 1;
    if (*size < half) return 0;
    uint32_t phase = 0;
    uint8_t acc = 0;
    for (uint32_t k = 0; k < vlen; ++k) {
        if (phase == 0) acc = 0;
        uint8_t c = static_cast<uint8_t>(value[k]);
        uint8_t digit;
        if (c >= 0x61 && c <= 0x66) {
            digit = static_cast<uint8_t>(c - 0x57);
        } else if (c >= 0x41 && c <= 0x46) {
            digit = static_cast<uint8_t>(c - 0x37);
        } else if (c >= 0x30 && c <= 0x39) {
            digit = static_cast<uint8_t>(c - 0x30);
        } else {
            return 0;
        }
        uint8_t mul = phase ? 16 : 1;
        acc = static_cast<uint8_t>(acc + mul * digit);
        phase ^= 1;
        if (phase == 0) *out++ = acc;
    }
    *size = half;
    return 1;
}
D3D_HOOK(0x10008460, text_read_hex_value_10008460, "b8 04 10 00 00 e8 76 f1 00 00");

// 1, wenn die Cachedatei zu path (Verzeichnis + "tcache", gleicher Name, Endung "txf") existiert und ihr
// Schreibzeitpunkt nicht vor *time liegt (CompareFileTime >= 0), sonst 0.
// FUNCTION: D3D 0x10008b20
int __cdecl texture_cache_file_current_10008b20(const char* path, const FILETIME* time) {
    char drive[4];
    char dir[256];
    char fname[256];
    char ext[256];
    char full[264];
    char out[260];
    int result = 0;
    crt_fullpath_10017cc6()(full, path, 0x104);
    crt_splitpath_10017b7f()(full, drive, dir, fname, ext);
    const char* sub = str_at(0x10028404);  // strcat wie im Original inline (REPNE SCASB, REP MOVSD/MOVSB)
    std::memcpy(dir + std::strlen(dir), sub, std::strlen(sub) + 1);
    crt_makepath_10017aee()(out, drive, dir, fname, str_at(0x10028400));
    HANDLE h = CreateFileA(out, 0x80000000, 1, nullptr, 3, 0x80, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        BY_HANDLE_FILE_INFORMATION info;
        GetFileInformationByHandle(h, &info);
        if (CompareFileTime(&info.ftLastWriteTime, time) >= 0) result = 1;
        CloseHandle(h);
    }
    return result;
}
D3D_HOOK(0x10008b20, texture_cache_file_current_10008b20, "8b 44 24 04 81 ec 44 05 00 00");

// Texturen vorab in den Cache im Verzeichnis dir laden: Gerätebeschreibung (0x10008300) mit der gespeicherten
// (0x10008600) vergleichen; passen sie nicht oder hat 0x10008600 das Flag 0x10039f9c zurückgesetzt, im Verzeichnis
// tstamp.txt löschen, 0x10008c20 (Ergebnis = Rückgabe) und tstamp.txt neu schreiben (0x10008920). Sonst 0.
// FUNCTION: D3D 0x10008e80
int __cdecl precache_textures_10008e80(void* dev, const char* dir) {
    int result = 0;
    uint8_t* desc = texture_cache_desc_create_10008300(dev);
    if (!desc) return 0;
    g_10039f9c() = 1;
    uint8_t* saved = texture_cache_desc_read_10008600(dev, dir);
    bool rebuild;
    if (!saved || !descriptions_match_10008da0(saved, desc)) {
        g_10039f9c() = 0;
        rebuild = true;
    } else {
        rebuild = g_10039f9c() == 0;
    }
    if (rebuild) {
        g_10039fa0() = dev;
        char cwd[0x104];
        GetCurrentDirectoryA(0x104, cwd);
        SetCurrentDirectoryA(dir);
        if (delete_file_if_exists_10008af0(str_at(0x100283ac)) == 1) {
            result = precache_ppm_files_recursive_10008c20();
            texture_cache_desc_write_10008920(dev, str_at(0x100283ac), desc);
        }
        SetCurrentDirectoryA(cwd);
    }
    if (saved) object_free_with_buffer2c_100088f0(u32(dev), saved);
    buffer24_free_10008430(desc);
    return result;
}
D3D_HOOK(0x10008e80, precache_textures_10008e80, "81 ec 08 01 00 00 55 56");

// Aufruf aus SPPD_PreCacheTextures, reicht an 0x10008e80 weiter.
// FUNCTION: D3D 0x10008f70
int __cdecl precache_textures_call_10008f70(void* dev, const char* dir) {
    return precache_textures_10008e80(dev, dir);
}
D3D_HOOK(0x10008f70, precache_textures_call_10008f70, "8b 44 24 08 8b 4c 24 04");

// Zählt im aktuellen Verzeichnis und rekursiv in Unterverzeichnissen (außer "." und "..") die Dateien, deren Name
// nach 0x10022ad0 (vermutlich _strlwr) ".ppm" enthält. Das Original schließt den Suchhandle nicht.
// FUNCTION: D3D 0x10008f90
int __cdecl count_ppm_files_recursive_10008f90() {
    WIN32_FIND_DATAA fd;
    int count = 0;
    HANDLE h = FindFirstFileA(str_at(0x1002841c), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        fn_10022ad0()(fd.cFileName);
        if (fd.dwFileAttributes & 0x10) {
            if (std::strcmp(fd.cFileName, str_at(0x10028418)) != 0 &&
                std::strcmp(fd.cFileName, str_at(0x10028414)) != 0) {
                SetCurrentDirectoryA(fd.cFileName);
                count += count_ppm_files_recursive_10008f90();
                SetCurrentDirectoryA(str_at(0x10028418));
            }
        } else if (crt_strstr_10017970()(fd.cFileName, str_at(0x1002840c))) {
            ++count;
        }
    } while (FindNextFileA(h, &fd));
    return count;
}
D3D_HOOK(0x10008f90, count_ppm_files_recursive_10008f90, "81 ec 40 01 00 00 8d 44 24 00");

// Aufruf aus SPPD_PreCacheCount: 0x10039fa0 = dev, Anzahl der .ppm-Dateien unter dir (0x10008f90).
// FUNCTION: D3D 0x100090a0
int __cdecl precache_count_100090a0(void* dev, const char* dir) {
    g_10039fa0() = dev;
    char cwd[0x104];
    GetCurrentDirectoryA(0x104, cwd);
    SetCurrentDirectoryA(dir);
    int n = count_ppm_files_recursive_10008f90();
    SetCurrentDirectoryA(cwd);
    return n;
}
D3D_HOOK(0x100090a0, precache_count_100090a0, "8b 44 24 04 81 ec 04 01 00 00");

// Rückruf +0x20 eines Feature-Typs mit Flag 0x1000000 (gesetzt in 0x10009870): Typ t = [node+0x14]; mit t+0xc den
// Rückruf t+0x18 und 0x10009b00(node, 0), sonst 0x10009a60(node, 0). Der zweite Parameter (alter Batch, so ruft
// 0x10009950) bleibt unbenutzt. EAX beim RET: Ergebnis des letzten Aufrufs.
// FUNCTION: D3D 0x10009360
int __cdecl feature_node_release_10009360(uint8_t* node, uint32_t /*batch*/) {
    uint8_t* t = at<uint8_t*>(node, 0x14);
    if (at<uint32_t>(t, 0xc) != 0) {
        at<FeatureCb1>(t, 0x18)(t);
        return node_draw_batches_10009b00(node, 0);
    }
    return vertex_batch_detach_10009a60(node, 0);
}
D3D_HOOK(0x10009360, feature_node_release_10009360, "56 8b 74 24 08 8b 46 14");

// Rückruf Typ+0x18 (Code ohne Ghidra-Funktion, #3175): Render-Zustand für den Feature-Typ f am Gerät [[f+0x3c]+0x35c]
// setzen. FILLMODE (8) Drahtgitter bei Bit 0x40000 von 0x100baa80, CULLMODE (0x16) 2 bei Bit 0x2000000 von f+0x10,
// dann je Mischart (f+0x10 & 0xff, 0 bis 8) Stufe 1 aus, SRC/DESTBLEND (0x13/0x14), Stufe 0 COLOR/ALPHA-Argumente
// und -Operationen, Nebelfarbe (0x22), ALPHABLEND (0xe), ALPHAREF (0x2f). Art 6 nimmt die Blendfaktoren aus den
// Bytes 1 und 2 von f+0x10 und die Nebelfarbe als quadrierte Bytes von 0x100baad8 (x87 wie im Original).
// FUNCTION: D3D 0x100093a0
void __cdecl feature_set_render_state_100093a0(uint8_t* f) {
    using SetRenderStateFn = int __stdcall(void*, uint32_t, uint32_t);
    using SetTssFn = int __stdcall(void*, uint32_t, uint32_t, uint32_t);
    const uint32_t mode = at<uint32_t>(f, 0x10) & 0xff;
    void* d = at<void*>(at<uint8_t*>(f, 0x3c), 0x35c);
    auto rs = [d](uint32_t state, uint32_t value) { vfn<SetRenderStateFn>(d, 0x50)(d, state, value); };
    auto tss = [d](uint32_t stage, uint32_t type, uint32_t value) { vfn<SetTssFn>(d, 0x94)(d, stage, type, value); };
    const uint32_t fog = g_render_state()[0x58 / 4];  // 0x100baad8
    rs(8, (g_render_state()[0] & 0x40000) ? 2 : 3);
    rs(0x16, (at<uint32_t>(f, 0x10) & 0x2000000) ? 2 : 1);
    // Stufe 0: COLORARG1 (0x12) bzw. Folge 0xc, 0x11, 0x10, 0x12 wie im Original, dann ALPHAOP (4) = 4.
    auto stage0 = [&](uint32_t c, uint32_t a11, uint32_t a10, uint32_t a12) {
        tss(0, 0xc, c);
        tss(0, 0x11, a11);
        tss(0, 0x10, a10);
        tss(0, 0x12, a12);
    };
    switch (mode) {
        case 0:
        case 1:
            tss(1, 1, 1);
            if (mode == 0 && at<uint32_t>(at<uint8_t*>(at<uint8_t*>(f, 0x3c), 0x150), 0xc) != 0) {
                rs(0x13, 9);
            } else {
                rs(0x13, 2);
            }
            rs(0x14, 1);
            stage0(3, 2, 2, 3);
            tss(0, 4, 4);
            rs(0x22, fog);
            rs(0xe, 1);
            rs(0x2f, 0);
            return;
        case 2:
            tss(1, 1, 1);
            rs(0x13, 2);
            rs(0x14, 2);
            stage0(3, 2, 2, 3);
            rs(0x22, fog);
            rs(0xe, 0);
            tss(0, 4, 4);
            rs(0x2f, 1);
            return;
        case 3:
            tss(1, 1, 1);
            rs(0x13, 2);
            rs(0x14, 2);
            stage0(3, 2, 2, 3);
            tss(0, 4, 4);
            rs(0x22, fog);
            rs(0xe, 0);
            rs(0x2f, 0x10);
            return;
        case 6: {
            tss(1, 1, 1);
            const uint32_t flags = at<uint32_t>(f, 0x10);
            rs(0x13, (flags >> 8) & 0xff);
            rs(0x14, (flags >> 16) & 0xff);
            stage0(1, 2, 2, 3);
            tss(0, 4, 4);
            const uint8_t* bytes = &d3d::global<uint8_t>(0x100baad8);
            static const uint32_t kInv255 = 0x3b808081;  // [0x100231bc] 1/255
            static const float k255 = 255.0f;            // [0x100231b8]
            // Kanal 3 ist im Original ungesetzter Stapel (Alpha der Nebelfarbe, von D3D nicht genutzt); hier 0.
            float col[4] = {0, 0, 0, 0};
            for (int i = 0; i < 3; ++i) {
                int v = bytes[i];
                float res;
                __asm {
                fild v
                fmul dword ptr [kInv255]
                fld st(0)
                fmul st, st(1)
                fmul k255
                fstp res
                fstp st(0)
                }
                col[i] = res;
            }
            std::swap(col[0], col[2]);
            uint32_t argb = 0;
            colour_float4_to_argb_10015a60()(col, &argb);
            rs(0x22, argb);
            rs(0xe, 1);
            tss(0, 4, 4);
            rs(0x2f, 0);
            return;
        }
        case 7:
            tss(1, 1, 1);
            rs(0x13, 5);
            rs(0x14, 6);
            stage0(1, 2, 2, 3);
            tss(0, 4, 4);
            rs(0x22, fog);
            rs(0xe, 0);
            rs(0x2f, 0xf);
            return;
        case 8:
            tss(1, 1, 1);
            rs(0x13, 5);
            rs(0x14, 6);
            stage0(3, 1, 1, 1);
            tss(0, 4, 4);
            rs(0x22, fog);
            rs(0xe, 1);
            rs(0x2f, 0);
            return;
        default:
            return;
    }
}
D3D_HOOK(0x100093a0, feature_set_render_state_100093a0, "83 ec 10 53 56 57 8b 7c 24 20");

// Aufruf aus SPPD_Create: Feature-Typ (0x48 Byte, Heap [dev+0x114]) mit count Fächern zu 0x20 Byte anlegen,
// +8 = key (0x10015e30), +0x10 = flags, +0x30 = count, Listen +0x34/+0x40, sortiert in die Liste dev+0x118,
// Fächer (0x10009180), +0x3c = dev, +0xc = 1, Rückrufe +0x14..+0x28 = SPPD_RenderFeatureNode (leer), +0x18 =
// 0x100093a0, bei flags & 0x1000000 +0x20 = 0x10009360. Codeadressen der Original-DLL (mit Ladeverschiebung).
// FUNCTION: D3D 0x10009870
uint8_t* __cdecl feature_create_10009870(uint8_t* dev, uint32_t key, uint32_t flags, uint32_t count) {
    uint8_t* f = reinterpret_cast<uint8_t*>(p32(heap_alloc_10016510()(at<uint32_t>(dev, 0x114), 0x48)));
    if (!f) return nullptr;
    uint32_t buckets = heap_alloc_10016510()(at<uint32_t>(dev, 0x114), count << 5);
    at<uint32_t>(f, 0x2c) = buckets;
    if (!buckets) {
        heap_free_10016620()(u32(f));
        return nullptr;
    }
    set_field8_10015e30()(f, key);
    at<uint32_t>(f, 0x10) = flags;
    at<uint32_t>(f, 0x30) = count;
    list_init_10015e50()(&at<uint32_t>(f, 0x34));
    list_init_10015e50()(&at<uint32_t>(f, 0x40));
    list_insert_sorted_10015f20()(&at<uint32_t>(dev, 0x118), reinterpret_cast<uint32_t*>(f));
    buckets_init_10009180(u32(dev), f);
    const uint32_t empty_cb = u32(d3d::orig<void __cdecl()>(0x10009390));
    at<uint8_t*>(f, 0x3c) = dev;
    at<uint32_t>(f, 0xc) = 1;
    at<uint32_t>(f, 0x14) = empty_cb;
    at<uint32_t>(f, 0x1c) = empty_cb;
    at<uint32_t>(f, 0x20) = empty_cb;
    at<uint32_t>(f, 0x24) = empty_cb;
    at<uint32_t>(f, 0x28) = empty_cb;
    at<uint32_t>(f, 0x18) = u32(d3d::orig<void __cdecl()>(0x100093a0));
    if (flags & 0x1000000) at<uint32_t>(f, 0x20) = u32(d3d::orig<void __cdecl()>(0x10009360));
    return f;
}
D3D_HOOK(0x10009870, feature_create_10009870, "53 56 57 8b 7c 24 10");

// Gibt dem Knoten node (Typ [node+0x14], Gerät g = [Typ+0x3c]) einen Vertex-Batch: einen freien aus der Liste
// g+0x120 (gesperrt mit 0x10009280; misslingt das, neu mit 0x100091d0) oder einen neuen. Den alten Batch [node+0x10]
// entsperren und Rückruf Typ+0x20(node, alt), ohne alten Batch node in die Liste Typ+0x34; dann neuen Batch in die
// Liste node+8, node+0x10 = Batch, Rückruf Typ+0x1c(node, Batch), Batch+0x24 = Wort 0x100b9fd8 (danach +1).
// Liefert den Batch oder 0.
// FUNCTION: D3D 0x10009950
uint8_t* __cdecl node_acquire_vertex_batch_10009950(uint8_t* node, uint32_t count, uint32_t n) {
    // ABWEICHUNG (#3989): Das Original (0x10009995, 0x100099e3) ignoriert, dass sich der frische Puffer nicht sperren
    // ließ, und schreibt hinein. Batch freigeben, 0: batch_with_room leert dann und versucht es noch einmal.
    auto locked = [](uint8_t* fresh) -> uint8_t* {
        if (!fresh || vertex_buffer_lock_10009280(fresh, 1) != 0) return fresh;
        vertex_buffer_release_10009160(at<void*>(fresh, 0x28));
        object_free_with_buffer2c_100088f0(0, fresh);
        return nullptr;
    };
    uint8_t* b;
    if (list_is_empty_10015ff0()(p32(u32(at<uint8_t*>(at<uint8_t*>(node, 0x14), 0x3c)) + 0x120)) == 0) {
        uint32_t* free_list = p32(u32(at<uint8_t*>(at<uint8_t*>(node, 0x14), 0x3c)) + 0x120);
        b = reinterpret_cast<uint8_t*>(p32(list_first_10015fd0()(free_list)));
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(b));
        if (vertex_buffer_lock_10009280(b, 0) == 0) {
            b = locked(vertex_batch_create_100091d0(at<uint8_t*>(at<uint8_t*>(node, 0x14), 0x3c), count, n));
        }
    } else {
        b = locked(vertex_batch_create_100091d0(at<uint8_t*>(at<uint8_t*>(node, 0x14), 0x3c), count, n));
    }
    if (!b) return nullptr;
    uint32_t old = at<uint32_t>(node, 0x10);
    if (old) {
        vertex_buffer_unlock_100092e0(p32(old));
        FeatureCb2 release = at<FeatureCb2>(at<uint8_t*>(node, 0x14), 0x20);
        if (release) release(node, at<uint32_t>(node, 0x10));
    } else {
        list_push_back_10015ec0()(p32(u32(at<uint8_t*>(node, 0x14)) + 0x34), reinterpret_cast<uint32_t*>(node));
    }
    list_push_back_10015ec0()(&at<uint32_t>(node, 8), reinterpret_cast<uint32_t*>(b));
    at<uint8_t*>(node, 0x10) = b;
    FeatureCb2 bind = at<FeatureCb2>(at<uint8_t*>(node, 0x14), 0x1c);
    if (bind) bind(node, u32(b));
    at<uint16_t>(b, 0x24) = g_100b9fd8();
    ++g_100b9fd8();
    return b;
}
D3D_HOOK(0x10009950, node_acquire_vertex_batch_10009950, "56 8b 74 24 08 57 8b 46 14");

// Zeichnet die Knoten der Fachliste bucket+0x18 als Dreiecksfächer (DrawPrimitive, FVF 0x1c4) auf dem Gerät
// [[[bucket+0x14]+0x3c]+0x35c]. Wechselt die Textur gegenüber tex (und ist Bit 0x40000 von 0x100baa80 aus), wird sie
// über 0x10010f40 gewählt, eine verlorene Oberfläche (IsLost == DDERR_SURFACELOST) neu geladen, dann SetTexture.
// Mit Bit 0x40000 vorab SetTexture(0, 0). Danach Liste leeren. Zweiter Parameter unbenutzt.
// EAX beim RET: zuletzt gesetzte Textur.
// FUNCTION: D3D 0x10009c80
uint32_t __cdecl bucket_draw_fans_10009c80(uint8_t* bucket, uint32_t /*unused*/, uint32_t tex) {
    using SetTextureFn = int __stdcall(void*, uint32_t, uint32_t);
    using DrawPrimitiveFn = int __stdcall(void*, uint32_t, uint32_t, void*, uint32_t, uint32_t);
    uint8_t* dev = at<uint8_t*>(at<uint8_t*>(bucket, 0x14), 0x3c);
    void* d3ddev = at<void*>(dev, 0x35c);
    if (g_render_state()[0] & 0x40000) vfn<SetTextureFn>(d3ddev, 0x8c)(d3ddev, 0, 0);
    uint32_t* head = &at<uint32_t>(bucket, 0x18);
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_next_10015ea0()(u32(head), p32(n))) {
        uint8_t* node = reinterpret_cast<uint8_t*>(p32(n));
        uint32_t t = at<uint32_t>(node, 8);
        if (t != tex && (g_render_state()[0] & 0x40000) == 0) {
            tex = t;
            texture_slot_load_10010f40()(dev, tex);
            uint8_t* entry = at<uint8_t*>(at<uint8_t*>(dev, 0x178), 0x8018) + tex * 12;
            void* surf = at<void*>(entry, 8);
            if (surf && vfn<int __stdcall(void*)>(surf, 0x60)(surf) == static_cast<int>(0x887601c2)) {
                uint8_t* rec = at<uint8_t*>(entry, 4);
                debug_printf_10016040()(str_at(0x10028428), at<uint8_t*>(rec, 0x30) + 8, rec + 8);
                texture_slot_unload_10010e80()(dev, tex, 1);
                at<uint32_t>(entry, 0) |= 3;
                texture_slot_load_10010f40()(dev, tex);
            }
            vfn<SetTextureFn>(d3ddev, 0x8c)(d3ddev, 0, at<uint32_t>(entry, 8));
        }
        ++g_1003724c();
        vfn<DrawPrimitiveFn>(d3ddev, 0x64)(d3ddev, 6, 0x1c4, node + 0x14, at<uint32_t>(node, 0xc), 0);
    }
    list_init_10015e50()(head);
    return tex;
}
D3D_HOOK(0x10009c80, bucket_draw_fans_10009c80, "51 53 55 56 57 8b 7c 24 18");

// Flush eines Feature-Typs f: Rückrufe f+0x18 und f+0x14, dann die Knoten der Liste f+0x34 abarbeiten, bis sie leer
// ist: mit draw und f+0xc über 0x10009b00(knoten, 1), sonst 0x10009a60(knoten, 1). EAX beim RET: 0.
// FUNCTION: D3D 0x10009dc0
int __cdecl feature_flush_10009dc0(uint8_t* f, int draw) {
    at<FeatureCb1>(f, 0x18)(f);
    at<FeatureCb1>(f, 0x14)(f);
    uint32_t* head = &at<uint32_t>(f, 0x34);
    uint32_t n = list_first_10015fd0()(head);
    if (draw && at<uint32_t>(f, 0xc)) {
        while (n) {
            node_draw_batches_10009b00(reinterpret_cast<uint8_t*>(p32(n)), 1);
            n = list_first_10015fd0()(head);
        }
    } else {
        while (n) {
            vertex_batch_detach_10009a60(reinterpret_cast<uint8_t*>(p32(n)), 1);
            n = list_first_10015fd0()(head);
        }
    }
    return 0;
}
D3D_HOOK(0x10009dc0, feature_flush_10009dc0, "56 8b 74 24 08 57 56");

// Flush eines sortierten Feature-Typs f (Flag 0x4000000): Rückrufe f+0x18 und f+0x14, dann die Fächer von hinten
// nach vorn: nicht leere mit draw und f+0xc über 0x10009c80 zeichnen (Textur durchgereicht, Start -1), sonst nur
// leeren; zum Schluss 0x10009310. EAX beim RET: dessen Ergebnis.
// FUNCTION: D3D 0x10009e30
int __cdecl feature_flush_sorted_10009e30(uint8_t* f, int draw) {
    at<FeatureCb1>(f, 0x18)(f);
    at<FeatureCb1>(f, 0x14)(f);
    uint32_t tex = 0xffffffffu;
    int last = at<int>(f, 0x30) - 1;
    if (last >= 0) {
        uint32_t off = static_cast<uint32_t>(last) << 5;
        for (uint32_t left = static_cast<uint32_t>(last) + 1; left != 0; --left, off -= 0x20) {
            uint8_t* e = at<uint8_t*>(f, 0x2c) + off;
            uint32_t* head = &at<uint32_t>(e, 0x18);
            if (*head == u32(head)) continue;
            if (draw && at<uint32_t>(f, 0xc)) {
                tex = bucket_draw_fans_10009c80(e, 1, tex);
            } else {
                list_init_10015e50()(head);
            }
        }
    }
    return list40_move_to_owner128_10009310(f);
}
D3D_HOOK(0x10009e30, feature_flush_sorted_10009e30, "53 56 8b 74 24 0c 56");

// Flush aller Feature-Typen der Liste dev+0x118 ohne Flag 0x4000000 (0x10009dc0 mit draw = 1). Aufrufer u. a.
// SPPD_Flush, SPPD_EndScene. EAX beim RET: 0.
// FUNCTION: D3D 0x10009eb0
int __cdecl features_flush_opaque_10009eb0(uint8_t* dev) {
    uint32_t* head = &at<uint32_t>(dev, 0x118);
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_next_10015ea0()(u32(head), p32(n))) {
        if ((p32(n)[4] & 0x4000000) == 0) feature_flush_10009dc0(reinterpret_cast<uint8_t*>(p32(n)), 1);
    }
    return 0;
}
D3D_HOOK(0x10009eb0, features_flush_opaque_10009eb0, "8b 44 24 04 56 57 8d b8 18 01 00 00");

// Wie 0x10009eb0, aber ohne den Typ [dev+0x164] (Aufrufer SPPD_FlushNoHud). EAX beim RET: 0.
// FUNCTION: D3D 0x10009f00
int __cdecl features_flush_no_hud_10009f00(uint8_t* dev) {
    uint32_t* head = &at<uint32_t>(dev, 0x118);
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_next_10015ea0()(u32(head), p32(n))) {
        if ((p32(n)[4] & 0x4000000) == 0 && n != at<uint32_t>(dev, 0x164)) {
            feature_flush_10009dc0(reinterpret_cast<uint8_t*>(p32(n)), 1);
        }
    }
    return 0;
}
D3D_HOOK(0x10009f00, features_flush_no_hud_10009f00, "53 8b 5c 24 08 56 57");

// Flush nur des Typs [dev+0x164] (Aufrufer SPPD_FlushHUD). EAX beim RET: 0 (Ergebnis von 0x10009dc0).
// FUNCTION: D3D 0x10009f50
int __cdecl feature_flush_hud_10009f50(uint8_t* dev) {
    return feature_flush_10009dc0(at<uint8_t*>(dev, 0x164), 1);
}
D3D_HOOK(0x10009f50, feature_flush_hud_10009f50, "8b 44 24 04 6a 01");

// Flush aller Feature-Typen der Liste dev+0x118 mit Flag 0x4000000 (0x10009e30 mit draw = 1). Aufrufer u. a.
// SPPD_FlushAlpha. EAX beim RET: 0.
// FUNCTION: D3D 0x10009f70
int __cdecl features_flush_sorted_10009f70(uint8_t* dev) {
    uint32_t* head = &at<uint32_t>(dev, 0x118);
    for (uint32_t n = list_first_10015fd0()(head); n; n = list_next_10015ea0()(u32(head), p32(n))) {
        if (p32(n)[4] & 0x4000000) feature_flush_sorted_10009e30(reinterpret_cast<uint8_t*>(p32(n)), 1);
    }
    return 0;
}
D3D_HOOK(0x10009f70, features_flush_sorted_10009f70, "8b 44 24 04 56 57 8d b8 18 01 00 00");

namespace {

// Namen wie in d3d_00.cpp.
uint32_t& g_10037248() {
    return d3d::global<uint32_t>(0x10037248);
}  // Zähler gezeichneter Dreiecke
float& g_float_one_100231b4() {
    return d3d::global<float>(0x100231b4);
}  // 1.0f
auto clip_line_10001000() {
    return d3d::orig<float* __cdecl(const uint32_t*, const uint32_t*, uint32_t, uint32_t, const uint8_t*, uint32_t*)>(
        0x10001000);
}
auto clip_polygon_10001320() {
    return d3d::orig<uint32_t* __cdecl(uint8_t*, uint32_t, uint32_t*, uint32_t, uint8_t)>(0x10001320);
}

// Konstanten der Polygon-Exporte (Bedeutung nicht belegt).
float& g_100231c4() {
    return d3d::global<float>(0x100231c4);
}
float& g_100231c8() {
    return d3d::global<float>(0x100231c8);
}
float& g_100231cc() {
    return d3d::global<float>(0x100231cc);
}
float& g_100231d0() {
    return d3d::global<float>(0x100231d0);
}

// Noch nicht nachgebaute Originalfunktionen. 0x100179f0 laut Function ID crt_strncpy_100179f0, 0x100174b0 dem Gebrauch
// nach sprintf (nicht belegt). 0x1000b970 ist der Export SPPD_RenderFVFPolygonAlpha.
auto texture_cache_update_txf_1000f5a0() {
    return d3d::orig<int __cdecl(uint8_t*, const char*, uint32_t, int)>(0x1000f5a0);
}
auto crt_strncpy_100179f0() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x100179f0);
}
auto crt_sprintf_100174b0() {
    return d3d::orig<int __cdecl(char*, const char*, ...)>(0x100174b0);
}
auto render_fvf_polygon_alpha_1000b970() {
    return d3d::orig<uint32_t __cdecl(uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        0x1000b970);
}

// Projektion wie in den Render-Exporten: w = *c / t[2] im Register; out[0] = vp[0]*t[0]*w + vp[2],
// out[1] = vp[1]*t[1]*w + vp[3], out[2] = vp[0x14] - vp[0x15]*w, out[3] = w (vp = 0x100baa94). Anders als
// x87_project_vertex ohne Rückschreiben nach t[2].
__declspec(naked) void __cdecl x87_project_screen(const float* /*t*/, const float* /*c*/, const float* /*vp*/,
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
        fstp dword ptr [eax + 8]
        fstp dword ptr [eax + 0xc]
        ret
    }
}

// Wie x87_project_screen, z aber mit Vorspannung (0x1000aa00): FST z, FCOMP *bias mit dem Registerwert; z <= *bias
// oder NaN (TEST AH,0x41): out[2] = 0, sonst out[2] = out[2] - *bias (vom gespeicherten float).
__declspec(naked) void __cdecl x87_project_bias(const float* /*t*/, const float* /*c*/, const float* /*vp*/,
                                                const float* /*bias*/, float* /*out*/) {
    __asm {
        mov ecx, [esp + 4]
        mov eax, [esp + 8]
        mov edx, [esp + 12]
        fld dword ptr [eax]
        fdiv dword ptr [ecx + 8]
        mov eax, [esp + 20]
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
        fst dword ptr [eax + 8]
        mov ecx, eax
        mov edx, [esp + 16]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x41
        jnz zero
        fld dword ptr [ecx + 8]
        fsub dword ptr [edx]
        fstp dword ptr [ecx + 8]
        jmp done
    zero:
        mov dword ptr [ecx + 8], 0
    done:
        fstp dword ptr [ecx + 0xc]
        ret
    }
}

// SPPD_RenderFVFPolygonAdditive, ein Vertex v (x +8, y +0xc, z +0x10, Farbe BGRA +4): w = *c / v[+0x10] als float
// im Speicher, x/y/z daraus wie x87_project_screen, out[3] = w. z <= *thr oder NaN: Rückgabe 0. Sonst
// k = (*one - out[2]) * *scale im Register, col = {R, G, B, A} * k (Bytes +6, +5, +4, +7) und Rückgabe 1.
__declspec(naked) int __cdecl x87_project_additive(const uint8_t* /*v*/, const float* /*c*/, const float* /*vp*/,
                                                   const float* /*thr*/, const float* /*one*/, const float* /*scale*/,
                                                   float* /*out*/, float* /*col*/) {
    __asm {
        push ebx
        push esi
        sub esp, 8
        mov ecx, [esp + 20]
        mov eax, [esp + 24]
        mov edx, [esp + 28]
        mov esi, [esp + 44]
        fld dword ptr [eax]
        fdiv dword ptr [ecx + 0x10]
        fstp dword ptr [esp + 4]
        fld dword ptr [edx]
        fmul dword ptr [ecx + 8]
        fmul dword ptr [esp + 4]
        fadd dword ptr [edx + 8]
        fstp dword ptr [esi]
        fld dword ptr [edx + 4]
        fmul dword ptr [ecx + 0xc]
        fmul dword ptr [esp + 4]
        fadd dword ptr [edx + 0xc]
        fstp dword ptr [esi + 4]
        fld dword ptr [edx + 0x54]
        fmul dword ptr [esp + 4]
        fsubr dword ptr [edx + 0x50]
        fst dword ptr [esi + 8]
        mov eax, [esp + 32]
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz nolight
        mov eax, [esp + 36]
        fld dword ptr [eax]
        fsub dword ptr [esi + 8]
        mov eax, [esp + 40]
        fmul dword ptr [eax]
        mov ebx, [esp + 48]
        movzx eax, byte ptr [ecx + 6]
        mov [esp], eax
        fild dword ptr [esp]
        fmul st, st(1)
        fstp dword ptr [ebx]
        movzx eax, byte ptr [ecx + 5]
        mov [esp], eax
        fild dword ptr [esp]
        fmul st, st(1)
        fstp dword ptr [ebx + 4]
        movzx eax, byte ptr [ecx + 4]
        mov [esp], eax
        fild dword ptr [esp]
        fmul st, st(1)
        fstp dword ptr [ebx + 8]
        movzx eax, byte ptr [ecx + 7]
        mov [esp], eax
        fild dword ptr [esp]
        fmul st, st(1)
        fstp dword ptr [ebx + 0xc]
        fstp st(0)
        mov eax, 1
        jmp done
    nolight:
        xor eax, eax
    done:
        mov edx, [esp + 4]
        mov [esi + 0xc], edx
        add esp, 8
        pop esi
        pop ebx
        ret
    }
}

// SPPD_RenderFVFPolygon mit Nebel: x/y/z/w wie x87_project_screen. reload == 0 (geschnittene Liste): FST z, Vergleich
// mit dem Registerwert; reload != 0: FSTP z, FSTP w, FLD z. z > *thr: f = (*one - out[2]) * *scale, sonst (auch NaN)
// f = *fog. Liefert f abgeschnitten wie __ftol (unteres Dword), bei reload == 0 danach out[3] = w.
__declspec(naked) uint32_t __cdecl x87_project_fog(const float* /*t*/, const float* /*c*/, const float* /*vp*/,
                                                   const float* /*thr*/, const float* /*one*/, const float* /*scale*/,
                                                   const float* /*fog*/, float* /*out*/, int /*reload*/) {
    __asm {
        push esi
        sub esp, 0xc
        mov ecx, [esp + 0x14]
        mov eax, [esp + 0x18]
        mov edx, [esp + 0x1c]
        mov esi, [esp + 0x30]
        fld dword ptr [eax]
        fdiv dword ptr [ecx + 8]
        fld dword ptr [edx]
        fmul dword ptr [ecx]
        fmul st, st(1)
        fadd dword ptr [edx + 8]
        fstp dword ptr [esi]
        fld dword ptr [edx + 4]
        fmul dword ptr [ecx + 4]
        fmul st, st(1)
        fadd dword ptr [edx + 0xc]
        fstp dword ptr [esi + 4]
        fld dword ptr [edx + 0x54]
        fmul st, st(1)
        fsubr dword ptr [edx + 0x50]
        mov ecx, [esp + 0x20]
        cmp dword ptr [esp + 0x34], 0
        jne reload_z
        fst dword ptr [esi + 8]
        jmp compare
    reload_z:
        fstp dword ptr [esi + 8]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [esi + 8]
    compare:
        fcomp dword ptr [ecx]
        fnstsw ax
        test ah, 0x41
        jnz fogconst
        mov eax, [esp + 0x24]
        fld dword ptr [eax]
        fsub dword ptr [esi + 8]
        mov eax, [esp + 0x28]
        fmul dword ptr [eax]
        jmp to_int
    fogconst:
        mov eax, [esp + 0x2c]
        fld dword ptr [eax]
    to_int:
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        cmp dword ptr [esp + 0x34], 0
        jne done
        fstp dword ptr [esi + 0xc]
    done:
        mov eax, [esp + 4]
        add esp, 0xc
        pop esi
        ret
    }
}

// SPPD_RenderFVFPolygonPhysical, ein Vertex (t = v + 8): w = *one / t[2] im Register; out[0] = ftol(t[0]) - *k,
// out[1] = ftol(t[1]) - *k (FILD des unteren Dwords, ftol abgeschnitten wie __ftol), out[2] = vp[0x14] - vp[0x15]*w,
// out[3] = w.
__declspec(naked) void __cdecl x87_physical_vertex(const float* /*t*/, const float* /*one*/, const float* /*k*/,
                                                   const float* /*vp*/, float* /*out*/) {
    __asm {
        push esi
        sub esp, 0xc
        mov ecx, [esp + 0x14]
        mov eax, [esp + 0x18]
        mov edx, [esp + 0x1c]
        mov esi, [esp + 0x24]
        fld dword ptr [eax]
        fdiv dword ptr [ecx + 8]
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fld dword ptr [ecx]
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        fild dword ptr [esp + 4]
        fsub dword ptr [edx]
        fstp dword ptr [esi]
        fld dword ptr [ecx + 4]
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        fild dword ptr [esp + 4]
        fsub dword ptr [edx]
        fstp dword ptr [esi + 4]
        mov edx, [esp + 0x20]
        fld dword ptr [edx + 0x54]
        fmul st, st(1)
        fsubr dword ptr [edx + 0x50]
        fstp dword ptr [esi + 8]
        fstp dword ptr [esi + 0xc]
        add esp, 0xc
        pop esi
        ret
    }
}

// Batch für n Vertices im Fach bucket: b (vorher aus [bucket+0x10] gelesen), wenn vorhanden und Platz für n Vertices
// (+0xc - +0x10) und die Fächer-Indizes (+0x1c - +0x20) ist, sonst neu über 0x10009950(bucket, 1000, 3000); misslingt
// das, erst 0x10009eb0 auf dem Gerät [[bucket+0x14]+0x3c], dann noch einmal. 0, wenn keiner.
uint8_t* batch_with_room(uint8_t* bucket, uint8_t* b, uint32_t n) {
    // ABWEICHUNG (#3989): ein Fächer (fan_indices) braucht 3*(n-2) Indizes, das Original prüft nur n.
    const uint32_t indices = n >= 3 ? 3 * (n - 2) : n;
    if (b && n <= at<uint32_t>(b, 0xc) - at<uint32_t>(b, 0x10) &&
        indices <= at<uint32_t>(b, 0x1c) - at<uint32_t>(b, 0x20)) {
        return b;
    }
    b = node_acquire_vertex_batch_10009950(bucket, 1000, 3000);
    if (b) return b;
    features_flush_opaque_10009eb0(at<uint8_t*>(at<uint8_t*>(bucket, 0x14), 0x3c));
    return node_acquire_vertex_batch_10009950(bucket, 1000, 3000);
}

// Dreiecksfächer über die n neuen Vertices: für i = 1 bis n - 2 die Wörter (base, base + i, base + i + 1) mit
// base = Wort [b+0x10] in den Puffer [b+0x2c] ab Position [b+0x20] (beides je Wort neu gelesen). Schleife wie im
// Original nur bei n - 1 > 1 (vorzeichenlos, n = 0 läuft also fast endlos). Liefert die neue Position.
uint32_t fan_indices(uint8_t* b, uint32_t n) {
    uint32_t pos = at<uint32_t>(b, 0x20);
    const uint32_t last = n - 1;
    if (last <= 1) return pos;
    uint32_t off = pos * 2 + 4;
    for (uint32_t i = 1; i < last; ++i, off += 6) {
        *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(at<uint32_t>(b, 0x2c) + off - 4)) = at<uint16_t>(b, 0x10);
        *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(at<uint32_t>(b, 0x2c) + off - 2)) =
            static_cast<uint16_t>(i + at<uint16_t>(b, 0x10));
        *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(at<uint32_t>(b, 0x2c) + off)) =
            static_cast<uint16_t>(i + at<uint16_t>(b, 0x10) + 1);
        pos += 3;
    }
    return pos;
}

// Fach idx (0x20 Byte) eines Feature-Typs.
uint8_t* type_bucket(uint8_t* type, uint32_t idx) {
    return at<uint8_t*>(type, 0x2c) + (idx << 5);
}

// Strecke für SPPD_RenderLine/SPPD_RenderLineV: an allen Ebenen schneiden (0x10001000; mit c1 die Farben *c0/*c1
// mitschneiden, sonst beide *c0), beide Endpunkte projizieren (x87_project_screen), Glanz 0xff000000, Textur 0/0.
// Mit [s+0x1b4] sofort zeichnen (bei blend vorher SetRenderState 0x13 = 2, 0x14 = 1, 0x2f = 2; SetTexture(0, 0),
// DrawPrimitive LINELIST, FVF 0x1c4), sonst als Knoten (0x48 Byte, Heap [s+0x10c], Vertices ab +8) in die Liste
// s+0x170. EAX beim RET: Ergebnis von DrawPrimitive bzw. 0x10015ec0, 0 ohne Strecke oder Speicher.
uint32_t line_emit(uint8_t* s, const uint32_t* p0, const uint32_t* p1, const uint32_t* c0, const uint32_t* c1,
                   bool blend) {
    using SetRenderStateFn = int __stdcall(void*, uint32_t, uint32_t);
    using SetTextureFn = int __stdcall(void*, uint32_t, uint32_t);
    using DrawPrimitiveFn = int __stdcall(void*, uint32_t, uint32_t, void*, uint32_t, uint32_t);
    float* pts;
    uint32_t col0;
    uint32_t col1;
    if (!c1) {
        pts = clip_line_10001000()(p0, p1, 0xffffffffu, 0, nullptr, nullptr);
        col0 = *c0;
        col1 = col0;
    } else {
        uint32_t c[2] = {*c0, *c1};  // Ein- und Ausgabe der Farben im selben Platz wie im Original
        pts = clip_line_10001000()(p0, p1, 0xffffffffu, 1, reinterpret_cast<const uint8_t*>(c), c);
        col0 = c[0];
        col1 = c[1];
    }
    if (!pts) return 0;
    uint32_t v[16];
    x87_project_screen(pts, &g_100231c0(), g_100baa94(), reinterpret_cast<float*>(v));
    v[4] = col0;
    v[5] = 0xff000000u;
    v[6] = 0;
    v[7] = 0;
    x87_project_screen(pts + 3, &g_100231c0(), g_100baa94(), reinterpret_cast<float*>(v + 8));
    v[12] = col1;
    v[13] = 0xff000000u;
    v[14] = 0;
    v[15] = 0;
    if (at<uint32_t>(s, 0x1b4) == 0) {
        uint8_t* n = reinterpret_cast<uint8_t*>(p32(heap_alloc_10016510()(at<uint32_t>(s, 0x10c), 0x48)));
        if (!n) return 0;
        std::memcpy(n + 8, v, 0x40);
        return static_cast<uint32_t>(list_push_back_10015ec0()(p32(u32(s) + 0x170), reinterpret_cast<uint32_t*>(n)));
    }
    void* d;
    if (blend) {
        d = at<void*>(s, 0x35c);
        vfn<SetRenderStateFn>(d, 0x50)(d, 0x13, 2);
        d = at<void*>(s, 0x35c);
        vfn<SetRenderStateFn>(d, 0x50)(d, 0x14, 1);
        d = at<void*>(s, 0x35c);
        vfn<SetRenderStateFn>(d, 0x50)(d, 0x2f, 2);
    }
    d = at<void*>(s, 0x35c);
    vfn<SetTextureFn>(d, 0x8c)(d, 0, 0);
    d = at<void*>(s, 0x35c);
    return static_cast<uint32_t>(vfn<DrawPrimitiveFn>(d, 0x64)(d, 3, 0x1c4, v, 2, 0));
}

// Ein Vertex von SPPD_RenderFVFPolygonAdditive: Texturpaar, x87_project_additive; liegt z über [0x100231cc], die
// Farbe mit (1 - z) * [0x100231c8] skaliert (0x10015a60), sonst unverändert; Glanz 0xff000000.
void additive_vertex(uint8_t* v, uint8_t* out) {
    at<uint32_t>(out, 0x18) = at<uint32_t>(v, 0x14);
    at<uint32_t>(out, 0x1c) = at<uint32_t>(v, 0x18);
    float col[4];
    if (x87_project_additive(v, &g_100231c0(), g_100baa94(), &g_100231cc(), &g_float_one_100231b4(), &g_100231c8(),
                             reinterpret_cast<float*>(out), col)) {
        colour_float4_to_argb_10015a60()(col, &at<uint32_t>(out, 0x10));
    } else {
        at<uint32_t>(out, 0x10) = at<uint32_t>(v, 4);
    }
    at<uint32_t>(out, 0x14) = 0xff000000u;
}

// Ein Vertex von SPPD_RenderFVFPolygon: Texturpaar, Farbe v+4; mit Nebel Glanz = (unteres Byte von
// x87_project_fog) << 24, ohne Nebel x87_project_screen und Glanz 0xff000000.
void polygon_vertex(uint8_t* v, uint8_t* out, bool fog, int reload) {
    at<uint32_t>(out, 0x18) = at<uint32_t>(v, 0x14);
    at<uint32_t>(out, 0x1c) = at<uint32_t>(v, 0x18);
    at<uint32_t>(out, 0x10) = at<uint32_t>(v, 4);
    if (fog) {
        const uint32_t f = x87_project_fog(reinterpret_cast<const float*>(v + 8), &g_100231c0(), g_100baa94(),
                                           &g_100231cc(), &g_float_one_100231b4(), &g_100231d0(), &g_100231b8(),
                                           reinterpret_cast<float*>(out), reload);
        at<uint32_t>(out, 0x14) = (f & 0xff) << 24;
    } else {
        x87_project_screen(reinterpret_cast<const float*>(v + 8), &g_100231c0(), g_100baa94(),
                           reinterpret_cast<float*>(out));
        at<uint32_t>(out, 0x14) = 0xff000000u;
    }
}

}  // namespace

// Zeichnet die Vertex-Batches des Knotens node (Typ [node+0x14], Gerät g = [Typ+0x3c], D3D-Gerät [g+0x35c]): mit detach
// node erst aus seiner Liste lösen; aktuellen Batch [node+0x10] entsperren (0x100092e0), ist er leer (+0x20 == 0) in
// die Freiliste g+0x120; node+0x10 = 0. Dann Textur des Fachs (Index (node - [Typ+0x2c]) >> 5, vorzeichenbehaftet)
// laden (0x10010f40) und wie 0x10009c80 setzen (verlorene Oberfläche neu laden, keine Debugausgabe), bei Bit 0x40000
// von 0x100baa80 SetTexture(0, 0). Jeden Batch der Liste node+8 lösen, mit DrawIndexedPrimitiveVB (Dreiecksliste)
// zeichnen, 0x10037248 += Indizes / 3, Batch geleert (+0x20, +0x10) in die Liste [g+0x138]. EAX beim RET: 0.
// FUNCTION: D3D 0x10009b00
int __cdecl node_draw_batches_10009b00(uint8_t* node, int detach) {
    using SetTextureFn = int __stdcall(void*, uint32_t, uint32_t);
    using DrawIndexedVbFn = int __stdcall(void*, uint32_t, void*, uint32_t, uint32_t, void*, uint32_t, uint32_t);
    if (at<uint32_t>(node, 0x10) == 0) return 0;
    uint8_t* dev = at<uint8_t*>(at<uint8_t*>(node, 0x14), 0x3c);
    void* d3ddev = at<void*>(dev, 0x35c);
    if (detach) list_unlink_10015f00()(reinterpret_cast<uint32_t*>(node));
    vertex_buffer_unlock_100092e0(at<void*>(node, 0x10));
    uint8_t* cur = at<uint8_t*>(node, 0x10);
    if (at<uint32_t>(cur, 0x20) == 0) {
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(cur));
        list_push_back_10015ec0()(p32(u32(dev) + 0x120), at<uint32_t*>(node, 0x10));
    }
    at<uint32_t>(node, 0x10) = 0;
    uint32_t* head = &at<uint32_t>(node, 8);
    uint32_t bn = list_first_10015fd0()(head);
    if (!bn) return 0;
    const int32_t idx = static_cast<int32_t>(u32(node) - at<uint32_t>(at<uint8_t*>(node, 0x14), 0x2c)) >> 5;
    uint8_t* entry = reinterpret_cast<uint8_t*>(
        p32(at<uint32_t>(at<uint8_t*>(dev, 0x178), 0x8018) + static_cast<uint32_t>(idx) * 12));
    texture_slot_load_10010f40()(dev, static_cast<uint32_t>(idx));
    if (g_render_state()[0] & 0x40000) {
        vfn<SetTextureFn>(d3ddev, 0x8c)(d3ddev, 0, 0);
    } else {
        void* surf = at<void*>(entry, 8);
        if (surf && vfn<int __stdcall(void*)>(surf, 0x60)(surf) == static_cast<int>(0x887601c2)) {
            texture_slot_unload_10010e80()(dev, static_cast<uint32_t>(idx), 1);
            at<uint32_t>(entry, 0) |= 3;
            texture_slot_load_10010f40()(dev, static_cast<uint32_t>(idx));
        }
        vfn<SetTextureFn>(d3ddev, 0x8c)(d3ddev, 0, at<uint32_t>(entry, 8));
    }
    do {
        uint8_t* b = reinterpret_cast<uint8_t*>(p32(bn));
        g_10037248() += at<uint32_t>(b, 0x20) / 3;
        list_unlink_10015f00()(p32(bn));
        vfn<DrawIndexedVbFn>(d3ddev, 0x80)(d3ddev, 4, at<void*>(b, 0x28), 0, at<uint32_t>(b, 0xc), at<void*>(b, 0x2c),
                                           at<uint32_t>(b, 0x20), 0);
        at<uint32_t>(b, 0x20) = 0;
        at<uint32_t>(b, 0x10) = 0;
        list_push_back_10015ec0()(at<uint32_t*>(dev, 0x138), p32(bn));
        bn = list_first_10015fd0()(head);
    } while (bn);
    return 0;
}
D3D_HOOK(0x10009b00, node_draw_batches_10009b00, "53 55 56 57 8b 7c 24 14");

// Wie 0x10008f90 (rekursiv über das aktuelle Verzeichnis, ohne "." und ".."), aber für jede .ppm-Datei den Texturcache
// pflegen (s = [[0x10039fa0+0x74]+8], r = 0x10008b20 für die Datei): mit Flag 0x10039f9c == 0 immer
// 0x1000f5a0(s, name, [s+0x1b0], r == 0) und zählen, mit Flag nur bei r == 0 mit 1 und zählen. Liefert die Anzahl.
// FUNCTION: D3D 0x10008c20
int __cdecl precache_ppm_files_recursive_10008c20() {
    WIN32_FIND_DATAA fd;
    int count = 0;
    uint8_t* s = at<uint8_t*>(at<uint8_t*>(g_10039fa0(), 0x74), 8);
    HANDLE h = FindFirstFileA(str_at(0x1002841c), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        fn_10022ad0()(fd.cFileName);
        if (fd.dwFileAttributes & 0x10) {
            if (std::strcmp(fd.cFileName, str_at(0x10028418)) != 0 &&
                std::strcmp(fd.cFileName, str_at(0x10028414)) != 0) {
                SetCurrentDirectoryA(fd.cFileName);
                count += precache_ppm_files_recursive_10008c20();
                SetCurrentDirectoryA(str_at(0x10028418));
            }
        } else if (crt_strstr_10017970()(fd.cFileName, str_at(0x1002840c))) {
            const uint32_t flag = g_10039f9c();
            const int current = texture_cache_file_current_10008b20(fd.cFileName, &fd.ftLastWriteTime);
            if (flag == 0) {
                texture_cache_update_txf_1000f5a0()(s, fd.cFileName, at<uint32_t>(s, 0x1b0), current == 0 ? 1 : 0);
                ++count;
            } else if (current == 0) {
                texture_cache_update_txf_1000f5a0()(s, fd.cFileName, at<uint32_t>(s, 0x1b0), 1);
                ++count;
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return count;
}
D3D_HOOK(0x10008c20, precache_ppm_files_recursive_10008c20, "81 ec 44 01 00 00");

// Gespeicherte Gerätebeschreibung lesen (Gegenstück zu 0x10008920): dir (ohne "tstamp.txt" darin wird
// 0x100283a8 + "tstamp.txt" angehängt) ganz einlesen (Heap [s+0x10c], s = [[dev+0x74]+8]); Beschreibung 0x30 Byte:
// +0/+4 Schreibzeit, D3DPFSETSIZE (4 Byte) nach +0x28, Puffer +0x2c = Anzahl * 0x20, BTGUID (16) nach +0x18, D3DGUID
// (16) nach +8, dann je D3DPFSET(i) 32 Byte (Abbruch beim ersten Fehler gilt als Erfolg). 0 bei Fehler. Der Textpuffer
// wird bei Erfolg nicht freigegeben (wie im Original).
// FUNCTION: D3D 0x10008600
uint8_t* __cdecl texture_cache_desc_read_10008600(void* dev, const char* dir) {
    char key[0x20];  // im Original 16 Byte direkt vor dem Pfad
    char path[0x104];
    int ok = 0;
    crt_strncpy_100179f0()(path, dir, 0x104);
    if (!crt_strstr_10017970()(path, str_at(0x100283ac))) {
        // zweimal strcat wie im Original inline (REPNE SCASB, REP MOVSD/MOVSB)
        const char* sep = str_at(0x100283a8);
        std::memcpy(path + std::strlen(path), sep, std::strlen(sep) + 1);
        const char* name = str_at(0x100283ac);
        std::memcpy(path + std::strlen(path), name, std::strlen(name) + 1);
    }
    if (!dev) return nullptr;
    uint8_t* a = at<uint8_t*>(dev, 0x74);
    if (!a) return nullptr;
    uint8_t* s = at<uint8_t*>(a, 8);
    if (!s) return nullptr;
    uint8_t* d = reinterpret_cast<uint8_t*>(p32(heap_alloc_10016510()(at<uint32_t>(s, 0x10c), 0x30)));
    if (!d) return nullptr;
    HANDLE h = CreateFileA(path, 0x80000000, 1, nullptr, 3, 1, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        heap_free_10016620()(u32(d));
        return nullptr;
    }
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileInformationByHandle(h, &info)) {
        const uint32_t len = info.nFileSizeLow;
        const uint32_t text = heap_alloc_10016510()(at<uint32_t>(s, 0x10c), len);
        if (text) {
            at<uint32_t>(d, 0x2c) = 0;
            DWORD got;
            ReadFile(h, p32(text), len, &got, nullptr);
            const char* t = reinterpret_cast<const char*>(p32(text));
            uint32_t size = 4;
            if (got == len && text_read_hex_value_10008460(t, len, str_at(0x10028398), d + 0x28, &size) && size == 4) {
                const uint32_t sets = heap_alloc_10016510()(at<uint32_t>(s, 0x10c), at<uint32_t>(d, 0x28) << 5);
                at<uint32_t>(d, 0x2c) = sets;
                if (sets) {
                    at<uint32_t>(d, 0) = info.ftLastWriteTime.dwLowDateTime;
                    at<uint32_t>(d, 4) = info.ftLastWriteTime.dwHighDateTime;
                    size = 0x10;
                    if (text_read_hex_value_10008460(t, len, str_at(0x10028390), d + 0x18, &size) && size == 0x10) {
                        size = 0x10;
                        if (text_read_hex_value_10008460(t, len, str_at(0x10028388), d + 8, &size) && size == 0x10) {
                            for (uint32_t i = 0, off = 0; i < at<uint32_t>(d, 0x28); ++i, off += 0x20) {
                                crt_sprintf_100174b0()(key, str_at(0x10028378), i);
                                uint32_t sz = 0x20;
                                if (!text_read_hex_value_10008460(t, len, key, at<uint8_t*>(d, 0x2c) + off, &sz) ||
                                    sz != 0x20) {
                                    break;
                                }
                            }
                            ok = 1;
                        }
                    }
                }
            }
            if (!ok) {
                heap_free_10016620()(text);
                if (at<uint32_t>(d, 0x2c)) heap_free_10016620()(at<uint32_t>(d, 0x2c));
            }
        }
    }
    CloseHandle(h);
    if (ok) return d;
    heap_free_10016620()(u32(d));
    return nullptr;
}
D3D_HOOK(0x10008600, texture_cache_desc_read_10008600, "81 ec 60 01 00 00");

// Gerätebeschreibung desc (aus 0x10008300) als Text nach path schreiben (OPEN_ALWAYS): "BTGUID = ..." (desc+0x10),
// "D3DGUID = ..." (desc), "D3DPFSETSIZE = ..." (desc+0x20, 4 Byte), je Satz "D3DPFSET(i) = ..." (32 Byte ab
// [desc+0x24]), Hex über 0x100085a0. Geschrieben werden strlen + 1 Byte; 1, wenn alle geschrieben, sonst 0. Erster
// Parameter unbenutzt.
// FUNCTION: D3D 0x10008920
int __cdecl texture_cache_desc_write_10008920(void* /*dev*/, const char* path, uint8_t* desc) {
    char text[0x800];
    char hex[0x800];
    int result = 0;
    HANDLE h = CreateFileA(path, 0x40000000, 0, nullptr, 4, 0x80, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 0;
    text[0] = 0;
    bytes_to_hex_low_first_100085a0(desc + 0x10, 0x10, hex);
    crt_sprintf_100174b0()(text + std::strlen(text), str_at(0x100283f0), hex);
    bytes_to_hex_low_first_100085a0(desc, 0x10, hex);
    crt_sprintf_100174b0()(text + std::strlen(text), str_at(0x100283e0), hex);
    bytes_to_hex_low_first_100085a0(desc + 0x20, 4, hex);
    crt_sprintf_100174b0()(text + std::strlen(text), str_at(0x100283cc), hex);
    for (uint32_t i = 0, off = 0; i < at<uint32_t>(desc, 0x20); ++i, off += 0x20) {
        bytes_to_hex_low_first_100085a0(at<uint8_t*>(desc, 0x24) + off, 0x20, hex);
        crt_sprintf_100174b0()(text + std::strlen(text), str_at(0x100283b8), i, hex);
    }
    DWORD written;
    if (WriteFile(h, text, static_cast<DWORD>(std::strlen(text) + 1), &written, nullptr) &&
        written == std::strlen(text) + 1) {
        result = 1;
    }
    CloseHandle(h);
    return result;
}
D3D_HOOK(0x10008920, texture_cache_desc_write_10008920, "b8 10 10 00 00 e8 b6 ec 00 00");

// Export SPPD_RenderLineV (Ordinal 54): Linie p0-p1 (schon im Sichtraum) über line_emit, ohne Blendzustände.
// FUNCTION: D3D 0x1000a050
uint32_t __cdecl render_line_view_1000a050(uint8_t* dev, const uint32_t* p0, const uint32_t* p1, const uint32_t* c0,
                                           const uint32_t* c1) {
    return line_emit(at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8), p0, p1, c0, c1, false);
}
D3D_HOOK(0x1000a050, render_line_view_1000a050, "8b 44 24 04 83 ec 48");

// Export SPPD_RenderLine (Ordinal 53): p0 und p1 erst mit der Sichtmatrix 0x100bb22c (0x10015c30) transformieren, dann
// über line_emit mit den Blendzuständen 0x13 = 2, 0x14 = 1, 0x2f = 2.
// FUNCTION: D3D 0x1000a220
uint32_t __cdecl render_line_1000a220(uint8_t* dev, const float* p0, const float* p1, const uint32_t* c0,
                                      const uint32_t* c1) {
    uint8_t* s = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    const float* view = reinterpret_cast<const float*>(g_render_state() + 491);
    float t0[3];
    float t1[3];
    vec3_transform_affine_10015c30()(view, p0, t0);
    vec3_transform_affine_10015c30()(view, p1, t1);
    return line_emit(s, reinterpret_cast<const uint32_t*>(t0), reinterpret_cast<const uint32_t*>(t1), c0, c1, true);
}
D3D_HOOK(0x1000a220, render_line_1000a220, "8b 44 24 04 83 ec 60");

// Export SPPD_RenderFVFPolygonPhysical (Ordinal 51): Polygon aus count Vertices (Abstand ntex * 8 + 0x14, ohne
// Schneiden) in den Batch des Fachs idx des Typs [s+0x164] (s = [[dev+0x74]+8]); Vertex über x87_physical_vertex,
// Farbe v+4, Glanz 0xff000000, erstes Texturpaar, Indizes als Fächer. EAX beim RET: neue Vertexzahl [b+0x10], 0 ohne
// Batch.
// FUNCTION: D3D 0x1000a450
uint32_t __cdecl render_fvf_polygon_physical_1000a450(uint8_t* dev, uint8_t* verts, uint32_t count, uint32_t ntex,
                                                      uint32_t idx) {
    const uint32_t stride = ntex * 8 + 0x14;
    uint8_t* s = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    uint8_t* bucket = type_bucket(at<uint8_t*>(s, 0x164), idx);
    uint8_t* b = batch_with_room(bucket, at<uint8_t*>(bucket, 0x10), count);
    if (!b) return 0;
    uint8_t* out = at<uint8_t*>(b, 0x18);
    uint8_t* v = verts;
    for (uint32_t k = count; k != 0; --k, v += stride, out += 0x20) {
        at<uint32_t>(out, 0x18) = at<uint32_t>(v, 0x14);
        at<uint32_t>(out, 0x1c) = at<uint32_t>(v, 0x18);
        x87_physical_vertex(reinterpret_cast<const float*>(v + 8), &g_float_one_100231b4(), &g_100231c4(), g_100baa94(),
                            reinterpret_cast<float*>(out));
        if (const int f = d3d::super_factor(); f > 1) {  // ABWEICHUNG (#4022): Bildschirmpixel mal Überabtastfaktor
            float* xy = reinterpret_cast<float*>(out);
            const float bias = g_100231c4();
            xy[0] = (xy[0] + bias) * static_cast<float>(f) - bias;
            xy[1] = (xy[1] + bias) * static_cast<float>(f) - bias;
        }
        at<uint32_t>(out, 0x14) = 0xff000000u;
        at<uint32_t>(out, 0x10) = at<uint32_t>(v, 4);
        at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
    }
    at<uint32_t>(b, 0x20) = fan_indices(b, count);
    at<uint32_t>(b, 0x10) += count;
    return at<uint32_t>(b, 0x10);
}
D3D_HOOK(0x1000a450, render_fvf_polygon_physical_1000a450, "51 8b 44 24 14 8b 54 24 08");

// Polygon aus count Vertices (Bit 31 ignoriert, Abstand ntex * 8 + 0x14) in den Batch des Fachs idx des Typs type;
// mit planes erst über 0x10001320 geschnitten (höchstens 2 übrig: nichts). z mit Vorspannung nach [type+0x10] & 0xff
// (2: 0x399d4952, 7: 0x38d1b717, sonst 0) über x87_project_bias. Aufrufer u. a. SPPD_RenderFVFPolygonLayer.
// EAX beim RET: mit planes die Vertexzahl nach dem Schneiden (höchstens 2: die Liste aus 0x10001320), ohne planes die
// neue Vertexzahl [b+0x10]; 0 ohne Batch.
// FUNCTION: D3D 0x1000aa00
uint32_t __cdecl render_polygon_biased_1000aa00(uint32_t /*p1*/, uint8_t* type, uint8_t* verts, uint32_t count,
                                                uint32_t ntex, uint32_t idx, uint32_t /*p7*/, uint32_t planes) {
    const uint32_t stride = ntex * 8 + 0x14;
    count &= 0x7fffffffu;
    uint8_t* bucket = type_bucket(type, idx);
    const uint32_t kind = at<uint32_t>(type, 0x10) & 0xff;
    uint8_t* b = at<uint8_t*>(bucket, 0x10);
    uint32_t bias_bits = 0;
    if (kind == 2) {
        bias_bits = 0x399d4952u;
    } else if (kind == 7) {
        bias_bits = 0x38d1b717u;
    }
    float bias;
    std::memcpy(&bias, &bias_bits, 4);
    if (planes) {
        const uint32_t* list = clip_polygon_10001320()(verts, ntex, &count, planes, 1);
        if (count <= 2) return u32(list);
        b = batch_with_room(bucket, b, count);
        if (!b) return 0;
        uint8_t* out = at<uint8_t*>(b, 0x18);
        for (uint32_t k = 0; k < count; ++k, out += 0x20) {
            uint8_t* v = reinterpret_cast<uint8_t*>(p32(list[k * 2]));
            at<uint32_t>(out, 0x18) = at<uint32_t>(v, 0x14);
            at<uint32_t>(out, 0x1c) = at<uint32_t>(v, 0x18);
            x87_project_bias(reinterpret_cast<const float*>(v + 8), &g_100231c0(), g_100baa94(), &bias,
                             reinterpret_cast<float*>(out));
            at<uint32_t>(out, 0x14) = 0xff000000u;
            at<uint32_t>(out, 0x10) = at<uint32_t>(v, 4);
            at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
        }
        at<uint32_t>(b, 0x20) = fan_indices(b, count);
        at<uint32_t>(b, 0x10) += count;
        return count;
    }
    b = batch_with_room(bucket, b, count);
    if (!b) return 0;
    uint8_t* out = at<uint8_t*>(b, 0x18);
    uint8_t* v = verts;
    for (uint32_t k = 0; k < count; ++k, v += stride, out += 0x20) {
        at<uint32_t>(out, 0x18) = at<uint32_t>(v, 0x14);
        at<uint32_t>(out, 0x1c) = at<uint32_t>(v, 0x18);
        x87_project_bias(reinterpret_cast<const float*>(v + 8), &g_100231c0(), g_100baa94(), &bias,
                         reinterpret_cast<float*>(out));
        at<uint32_t>(out, 0x14) = 0xff000000u;
        at<uint32_t>(out, 0x10) = at<uint32_t>(v, 4);
        at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
    }
    at<uint32_t>(b, 0x20) = fan_indices(b, count);
    at<uint32_t>(b, 0x10) += count;
    return at<uint32_t>(b, 0x10);
}
D3D_HOOK(0x1000aa00, render_polygon_biased_1000aa00, "51 8b 4c 24 18 8b 54 24 1c");

// Export SPPD_RenderFVFPolygonAdditive (Ordinal 47): wie 0x1000aa00 in den Typ [s+0x15c] (s = [[dev+0x74]+8]), Vertex
// über additive_vertex. EAX beim RET: Vertexzahl (nach dem Schneiden), höchstens 2 nach dem Schneiden: die Liste aus
// 0x10001320, 0 ohne Batch.
// FUNCTION: D3D 0x1000a5e0
uint32_t __cdecl render_fvf_polygon_additive_1000a5e0(uint8_t* dev, uint8_t* verts, uint32_t count, uint32_t ntex,
                                                      uint32_t idx, uint32_t /*p6*/, uint32_t planes) {
    const uint32_t stride = ntex * 8 + 0x14;
    uint8_t* s = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    count &= 0x7fffffffu;
    uint8_t* bucket = type_bucket(at<uint8_t*>(s, 0x15c), idx);
    uint8_t* b = at<uint8_t*>(bucket, 0x10);
    if (planes) {
        const uint32_t* list = clip_polygon_10001320()(verts, ntex, &count, planes, 1);
        if (count <= 2) return u32(list);
        b = batch_with_room(bucket, b, count);
        if (!b) return 0;
        uint8_t* out = at<uint8_t*>(b, 0x18);
        for (uint32_t k = 0; k < count; ++k, out += 0x20) {
            additive_vertex(reinterpret_cast<uint8_t*>(p32(list[k * 2])), out);
            at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
        }
    } else {
        b = batch_with_room(bucket, b, count);
        if (!b) return 0;
        uint8_t* out = at<uint8_t*>(b, 0x18);
        uint8_t* v = verts;
        for (uint32_t k = 0; k < count; ++k, v += stride, out += 0x20) {
            additive_vertex(v, out);
            at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
        }
    }
    at<uint32_t>(b, 0x20) = fan_indices(b, count);
    at<uint32_t>(b, 0x10) += count;
    return count;
}
D3D_HOOK(0x1000a5e0, render_fvf_polygon_additive_1000a5e0, "83 ec 14 8b 54 24 24");

// Export SPPD_RenderFVFPolygon (Ordinal 46): hat die Textur idx Flag 0x10 ([[s+0x178]+0x8018] + idx * 12, s =
// [[dev+0x74]+8]), alles an SPPD_RenderFVFPolygonAlpha (0x1000b970). Sonst in den Typ [s+0x160] wie 0x1000aa00; ohne
// Bit 31 in count mit Nebel (x87_project_fog: geschnitten mit Registervergleich, sonst mit dem gespeicherten z), mit
// Bit 31 ohne. EAX beim RET: geschnitten die neue Vertexzahl [b+0x10] (höchstens 2: die Liste aus 0x10001320), sonst
// die Vertexzahl; 0 ohne Batch.
// FUNCTION: D3D 0x1000ad80
uint32_t __cdecl render_fvf_polygon_1000ad80(uint8_t* dev, uint8_t* verts, uint32_t count, uint32_t ntex, uint32_t idx,
                                             uint32_t p6, uint32_t planes) {
    uint8_t* s = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    if (at<uint8_t>(at<uint8_t*>(at<uint8_t*>(s, 0x178), 0x8018), static_cast<int>(idx * 12)) & 0x10) {
        return render_fvf_polygon_alpha_1000b970()(dev, verts, count, ntex, idx, p6, planes);
    }
    const uint32_t stride = ntex * 8 + 0x14;
    const bool fog = (count & 0x80000000u) == 0;
    count &= 0x7fffffffu;
    uint8_t* bucket = type_bucket(at<uint8_t*>(s, 0x160), idx);
    uint8_t* b = at<uint8_t*>(bucket, 0x10);
    if (planes) {
        const uint32_t* list = clip_polygon_10001320()(verts, ntex, &count, planes, 1);
        if (count <= 2) return u32(list);
        b = batch_with_room(bucket, b, count);
        if (!b) return 0;
        uint8_t* out = at<uint8_t*>(b, 0x18);
        for (uint32_t k = 0; k < count; ++k, out += 0x20) {
            polygon_vertex(reinterpret_cast<uint8_t*>(p32(list[k * 2])), out, fog, 0);
            at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
        }
        at<uint32_t>(b, 0x20) = fan_indices(b, count);
        at<uint32_t>(b, 0x10) += count;
        return at<uint32_t>(b, 0x10);
    }
    b = batch_with_room(bucket, b, count);
    if (!b) return 0;
    uint8_t* out = at<uint8_t*>(b, 0x18);
    uint8_t* v = verts;
    for (uint32_t k = 0; k < count; ++k, v += stride, out += 0x20) {
        polygon_vertex(v, out, fog, 1);
        at<uint32_t>(b, 0x18) += at<uint32_t>(b, 8);
    }
    at<uint32_t>(b, 0x20) = fan_indices(b, count);
    at<uint32_t>(b, 0x10) += count;
    return count;
}
D3D_HOOK(0x1000ad80, render_fvf_polygon_1000ad80, "8b 54 24 04 53 55 56");
