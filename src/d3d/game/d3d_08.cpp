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
