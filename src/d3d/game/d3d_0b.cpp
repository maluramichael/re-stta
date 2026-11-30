// Nachbauten aus D3D.dll, 0x1000b000 bis 0x1000dfff (Welle D3), Beleg ghidra/dump.py --modul D3D <adresse>.
#include <cstdint>

#include "../hook.h"

namespace {

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Zeiger als 32-Bit-Wert bzw. umgekehrt (Win32).
inline uint32_t u32(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }
inline uint8_t* ptr8(uint32_t v) { return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(v)); }
inline uint16_t& w16(uint32_t addr) { return *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(addr)); }

// Originalfunktionen, schon nachgebaut (Namen wie in src/d3d).
auto list_first_10015fd0() { return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0); }
auto list_unlink_10015f00() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00); }
auto list_push_front_10015f90() { return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015f90); }
auto heap_alloc_10016510() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510); }
auto record_fill_add_indices_1000d1a0() { return d3d::orig<uint32_t __cdecl(int, int)>(0x1000d1a0); }
auto vertex_batch_add_triangle_1000ca70() { return d3d::orig<int __cdecl(uint8_t*, uint8_t*)>(0x1000ca70); }

// Originalfunktionen, noch nicht nachgebaut (Signatur aus PUSHes und ADD ESP).
auto fn_1000aa00() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                      uint32_t)>(0x1000aa00);
}
auto fn_1000bec0() { return d3d::orig<int __cdecl(uint8_t*)>(0x1000bec0); }
auto fn_1000c0d0() { return d3d::orig<int __cdecl(uint8_t*)>(0x1000c0d0); }
auto fn_1000c260() { return d3d::orig<int __cdecl(uint8_t*)>(0x1000c260); }
auto fn_1000c410() { return d3d::orig<int __cdecl(uint8_t*, uint32_t)>(0x1000c410); }
auto fn_1000c610() { return d3d::orig<int __cdecl(uint8_t*, uint32_t)>(0x1000c610); }
auto fn_1000c790() { return d3d::orig<int __cdecl(uint8_t*, uint32_t)>(0x1000c790); }
auto fn_1000d220() { return d3d::orig<int __cdecl(int, int, int, int)>(0x1000d220); }
auto fn_1000d970() { return d3d::orig<int __cdecl(int, int)>(0x1000d970); }
auto fn_1000dfb0() { return d3d::orig<int __cdecl(int, int, int, int)>(0x1000dfb0); }
auto node_acquire_vertex_batch_10009950() { return d3d::orig<uint8_t* __cdecl(uint8_t*, int, int)>(0x10009950); }
auto features_flush_opaque_10009eb0() { return d3d::orig<int __cdecl(uint32_t)>(0x10009eb0); }
auto debug_printf_10016040() { return d3d::orig<int __cdecl(const char*, ...)>(0x10016040); }

// Globals (Namen wie in src/d3d, wo vorhanden).
uint8_t*& g_100b9fe4() { return d3d::global<uint8_t*>(0x100b9fe4); }
uint8_t*& g_100b9fec() { return d3d::global<uint8_t*>(0x100b9fec); }  // Eckpunkte zu 0x24 Byte
float* g_100b9ff0() { return &d3d::global<float>(0x100b9ff0); }       // drei floats (0x100b9ff0..f8)
float& g_float_zero_100231b0() { return d3d::global<float>(0x100231b0); }
uint32_t& g_10037250() { return d3d::global<uint32_t>(0x10037250); }
const char* g_str_unable_to_allocate_10028448() { return &d3d::global<const char>(0x10028448); }
uint32_t& g_100d2400() { return d3d::global<uint32_t>(0x100d2400); }
uint32_t& g_100bb3dc() { return d3d::global<uint32_t>(0x100bb3dc); }
uint32_t& g_100bb3bc() { return d3d::global<uint32_t>(0x100bb3bc); }
uint32_t& g_100bb360() { return d3d::global<uint32_t>(0x100bb360); }
uint32_t& g_100bb2dc() { return d3d::global<uint32_t>(0x100bb2dc); }
uint16_t& g_100bb2d8() { return d3d::global<uint16_t>(0x100bb2d8); }
uint16_t& g_100bb2da() { return d3d::global<uint16_t>(0x100bb2da); }
uint32_t& g_100ba9f0() { return d3d::global<uint32_t>(0x100ba9f0); }
uint16_t& g_100ba9f8() { return d3d::global<uint16_t>(0x100ba9f8); }
uint32_t& g_100bb2a4() { return d3d::global<uint32_t>(0x100bb2a4); }
uint16_t& g_100bb3c0() { return d3d::global<uint16_t>(0x100bb3c0); }
uint32_t& g_100bb2a8() { return d3d::global<uint32_t>(0x100bb2a8); }
uint32_t& g_100bb2ac() { return d3d::global<uint32_t>(0x100bb2ac); }
uint32_t& g_100bb2b4() { return d3d::global<uint32_t>(0x100bb2b4); }
uint32_t& g_100bb2b8() { return d3d::global<uint32_t>(0x100bb2b8); }
uint32_t& g_100bb2d4() { return d3d::global<uint32_t>(0x100bb2d4); }

// ((e[2]-v[2])*n[2] + (e[1]-v[1])*n[1]) + (e[0]-v[0])*n[0] > *zero als x87-Kette wie 0x1000cc4d
// (Zwischenwerte im Register; NaN ergibt 0 wie TEST AH,0x41).
__declspec(naked) int __cdecl x87_facing_test(const float* /*e*/, const float* /*v*/, const float* /*n*/,
                                              const float* /*zero*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 12]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 4]
        fld dword ptr [eax + 8]
        fsub dword ptr [ecx + 8]
        fmul dword ptr [edx + 8]
        fxch st(1)
        fmul dword ptr [edx + 4]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [edx]
        faddp st(1), st(0)
        mov eax, [esp + 16]
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz no
        mov eax, 1
        ret
    no:
        xor eax, eax
        ret
    }
}

}  // namespace

// Export SPPD_RenderFVFPolygonLayer: fn_1000aa00 mit der Textur [[[p1+0x74]+8] + 0x13c + layer*4] statt layer,
// übrige Argumente unverändert. EAX beim RET: Ergebnis von fn_1000aa00.
// FUNCTION: D3D 0x1000b400
uint32_t __cdecl render_fvf_polygon_layer_1000b400(uint32_t p1, uint32_t layer, uint32_t p3, uint32_t p4,
                                                  uint32_t p5, uint32_t p6, uint32_t p7, uint32_t p8) {
    uint8_t* tab = at<uint8_t*>(at<uint8_t*>(ptr8(p1), 0x74), 8);
    uint32_t tex = at<uint32_t>(tab, 0x13c + layer * 4);
    return fn_1000aa00()(p1, tex, p3, p4, p5, p6, p7, p8);
}
D3D_HOOK(0x1000b400, render_fvf_polygon_layer_1000b400, "8b 44 24 20 8b 4c 24 1c");

// Export SPPD_RenderNodeNonClippedAlwaysAlpha: fn_1000c260 für jedes Dreieck (0x24 Byte ab [node+0x68],
// Anzahl [node+0x38]). EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000c930
uint32_t __cdecl render_node_non_clipped_always_alpha_1000c930(uint8_t* node, float* /*m*/) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i) fn_1000c260()(at<uint8_t*>(node, 0x68) + i * 0x24);
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000c930, render_node_non_clipped_always_alpha_1000c930, "53 8b 5c 24 08 56 33 f6");

// Export SPPD_RenderNodeClippedAlwaysAlpha: fn_1000c790(dreieck, planes) für jedes Dreieck. EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000c970
uint32_t __cdecl render_node_clipped_always_alpha_1000c970(uint8_t* node, float* /*m*/, uint32_t planes) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i)
        fn_1000c790()(at<uint8_t*>(node, 0x68) + i * 0x24, planes);
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000c970, render_node_clipped_always_alpha_1000c970, "53 8b 5c 24 08 56 33 f6");

// Export SPPD_RenderNodeNonClipped: je Dreieck fn_1000c0d0, wenn das Flag 0x10 des Eintrags [tri] (12 Byte) in
// der Tabelle [[[0x100b9fe4]+0x178]+0x8018] gesetzt ist, sonst fn_1000bec0. EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000c9b0
uint32_t __cdecl render_node_non_clipped_1000c9b0(uint8_t* node, float* /*m*/) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i) {
        uint8_t* tri = at<uint8_t*>(node, 0x68) + i * 0x24;
        uint8_t* flags = at<uint8_t*>(at<uint8_t*>(g_100b9fe4(), 0x178), 0x8018);
        if (flags[at<uint32_t>(tri, 0) * 12] & 0x10)
            fn_1000c0d0()(tri);
        else
            fn_1000bec0()(tri);
    }
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000c9b0, render_node_non_clipped_1000c9b0, "53 57 8b 7c 24 0c 33 db");

// Export SPPD_RenderNodeClipped: wie 0x1000c9b0 mit fn_1000c610 bzw. fn_1000c410 (dreieck, planes).
// FUNCTION: D3D 0x1000ca10
uint32_t __cdecl render_node_clipped_1000ca10(uint8_t* node, float* /*m*/, uint32_t planes) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i) {
        uint8_t* tri = at<uint8_t*>(node, 0x68) + i * 0x24;
        uint8_t* flags = at<uint8_t*>(at<uint8_t*>(g_100b9fe4(), 0x178), 0x8018);
        if (flags[at<uint32_t>(tri, 0) * 12] & 0x10)
            fn_1000c610()(tri, planes);
        else
            fn_1000c410()(tri, planes);
    }
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000ca10, render_node_clipped_1000ca10, "53 57 8b 7c 24 0c 33 db");

// Export SPPD_RenderNodeNonClippedNCVB: Vertex-Batch [e+0x10] des Eintrags e = [[0x100b9fe4]+0x160]+0x2c +
// [erstes Dreieck]*32; reicht der Platz nicht (Vertices [b+0xc]-[b+0x10] < [node+0x34] oder Indizes
// [b+0x1c]-[b+0x20] < 3*Anzahl, vorzeichenlos), neuer Batch über node_acquire_vertex_batch_10009950(e, 1000, 3000), bei Fehlschlag
// einmal features_flush_opaque_10009eb0([[e+0x14]+0x3c]) und erneut. Dann jedes Dreieck, dessen Normale (+4) zum Punkt
// 0x100b9ff0 zeigt (Skalarprodukt mit Punkt minus Eckpunkt [tri+0x14] > 0), an den Batch hängen.
// EAX beim RET: Anzahl, 0 bei leerem Knoten oder ohne Batch.
// FUNCTION: D3D 0x1000cbb0
uint32_t __cdecl render_node_non_clipped_ncvb_1000cbb0(uint8_t* node, float* /*m*/) {
    uint32_t count = at<uint32_t>(node, 0x38);
    if (count == 0) return 0;
    uint8_t* e = at<uint8_t*>(at<uint8_t*>(g_100b9fe4(), 0x160), 0x2c) +
                 at<uint32_t>(at<uint8_t*>(node, 0x68), 0) * 32;
    uint8_t* b = at<uint8_t*>(e, 0x10);
    if (!b || at<uint32_t>(node, 0x34) > at<uint32_t>(b, 0xc) - at<uint32_t>(b, 0x10) ||
        count * 3 > at<uint32_t>(b, 0x1c) - at<uint32_t>(b, 0x20)) {
        b = node_acquire_vertex_batch_10009950()(e, 1000, 3000);
        if (!b) {
            features_flush_opaque_10009eb0()(at<uint32_t>(at<uint8_t*>(e, 0x14), 0x3c));
            b = node_acquire_vertex_batch_10009950()(e, 1000, 3000);
            if (!b) return 0;
        }
    }
    if (at<uint32_t>(node, 0x38) == 0) return 0;
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i) {
        uint8_t* tri = at<uint8_t*>(node, 0x68) + i * 0x24;
        const float* v = reinterpret_cast<const float*>(g_100b9fec() + at<uint32_t>(tri, 0x14) * 0x24);
        if (x87_facing_test(g_100b9ff0(), v, &at<float>(tri, 4), &g_float_zero_100231b0()))
            vertex_batch_add_triangle_1000ca70()(tri, b);
    }
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000cbb0, render_node_non_clipped_ncvb_1000cbb0, "53 8b 5c 24 08 55 56 8b 43 38");

// Export SPPD_RenderNodeClippedNCVB: fn_1000c410(dreieck, planes) für jedes Dreieck. EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000ccb0
uint32_t __cdecl render_node_clipped_ncvb_1000ccb0(uint8_t* node, float* /*m*/, uint32_t planes) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i)
        fn_1000c410()(at<uint8_t*>(node, 0x68) + i * 0x24, planes);
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000ccb0, render_node_clipped_ncvb_1000ccb0, "53 8b 5c 24 08 56 33 f6");

// Neuer Speicherblock für die Blockliste owner+0x40: aus der Freiliste [[owner+0x3c]+0x128] oder neu aus dem
// Heap [[owner+0x3c]+0x10c] (0xe2a0 Byte, Zähler 0x10037250 +1, bei Fehlschlag Meldung über debug_printf_10016040).
// Vorn in die Liste, belegt [+0xc] = 0, Größe [+8] = 0xe290. EAX beim RET: Block oder 0.
// FUNCTION: D3D 0x1000cf70
uint8_t* __cdecl chunk_new_1000cf70(uint8_t* owner) {
    uint8_t* blk = ptr8(list_first_10015fd0()(reinterpret_cast<uint32_t*>(at<uint8_t*>(owner, 0x3c) + 0x128)));
    if (blk) {
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(blk));
    } else {
        blk = ptr8(heap_alloc_10016510()(at<uint32_t>(at<uint8_t*>(owner, 0x3c), 0x10c), 0xe2a0));
        if (!blk) debug_printf_10016040()(g_str_unable_to_allocate_10028448());
        ++g_10037250();
    }
    if (blk) {
        list_push_front_10015f90()(reinterpret_cast<uint32_t*>(owner + 0x40), reinterpret_cast<uint32_t*>(blk));
        at<uint32_t>(blk, 0xc) = 0;
        at<uint32_t>(blk, 8) = 0xe290;
    }
    return blk;
}
D3D_HOOK(0x1000cf70, chunk_new_1000cf70, "56 57 8b 7c 24 0c 8b 47 3c");

// Reserviert n*32 + 0x14 Byte im ersten Block der Liste owner+0x40 (belegt [+0xc], Größe [+8], vorzeichenbehafteter
// Vergleich), sonst in einem neuen Block (0x1000cf70). EAX beim RET: Block + 0x10 + alter Füllstand, 0 ohne Block.
// FUNCTION: D3D 0x1000cff0
uint8_t* __cdecl chunk_alloc_1000cff0(uint8_t* owner, int n) {
    int size = n * 32 + 0x14;
    uint8_t* blk = ptr8(list_first_10015fd0()(reinterpret_cast<uint32_t*>(owner + 0x40)));
    if (!blk || static_cast<int>(at<uint32_t>(blk, 0xc) + static_cast<uint32_t>(size)) > at<int>(blk, 8)) {
        blk = chunk_new_1000cf70(owner);
        if (!blk) return nullptr;
    }
    int used = at<int>(blk, 0xc);
    at<int>(blk, 0xc) = used + size;
    return blk + used + 0x10;
}
D3D_HOOK(0x1000cff0, chunk_alloc_1000cff0, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Ist [0x100bb360] gerade (Bit 0 frei): [0x100ba9f0] = [0x100bb2dc], Wort [0x100ba9f8] = [0x100bb2d8],
// Bit 0 von [0x100bb2a4] kippen. Bei last == 0 vorher record_fill_add_indices_1000d1a0(a, [[0x100d2400] + a*0x1c +
// 0x1470] + [[0x100bb3bc]+8]). Dann [0x100bb2d8] = [0x100bb2da]++, [0x100bb360] = n, [0x100bb2dc] = a und
// fn_1000d220(a, b, c, n - 1). EAX beim RET: dessen Ergebnis.
// FUNCTION: D3D 0x1000d3f0
int __cdecl record_fill_strip_1000d3f0(int a, int b, int c, int n, int last) {
    if (last == 0) {
        uint32_t off = at<uint32_t>(ptr8(g_100d2400()), a * 0x1c + 0x1470) + at<uint32_t>(ptr8(g_100bb3bc()), 8);
        record_fill_add_indices_1000d1a0()(a, static_cast<int>(off));
    }
    if ((static_cast<uint8_t>(g_100bb360()) & 1) == 0) {
        g_100ba9f0() = g_100bb2dc();
        g_100ba9f8() = g_100bb2d8();
        g_100bb2a4() ^= 1;
    }
    uint16_t k = g_100bb2da();
    g_100bb2d8() = k;
    g_100bb2da() = static_cast<uint16_t>(k + 1);
    g_100bb360() = static_cast<uint32_t>(n);
    g_100bb2dc() = static_cast<uint32_t>(a);
    return fn_1000d220()(a, b, c, n - 1);
}
D3D_HOOK(0x1000d3f0, record_fill_strip_1000d3f0, "8b 44 24 14 56 8b 74 24 08");

// fn_1000d970(a, b); ist [0x100ba9f0] != [0x100bb2dc], zusätzlich je drei Indexwörter an [0x100bb2a8] und
// [0x100bb2ac] + [0x100bb3c0]*2 ([0x100bb2d8] und [0x100ba9f8] je nach Bit [0x100bb2a4] vertauscht, dann
// [0x100bb2da], jeweils plus [0x100bb2b8] bzw. [0x100bb2d4]); [0x100bb2b4] = Zeiger, [0x100bb3c0] += 3.
// EAX beim RET: Ergebnis von fn_1000d970 bzw. der zweite Zeiger.
// FUNCTION: D3D 0x1000db70
uint32_t __cdecl record_fill_add_indices_dual_1000db70(int a, int b) {
    if (g_100ba9f0() == g_100bb2dc()) return static_cast<uint32_t>(fn_1000d970()(a, b));
    fn_1000d970()(a, b);
    uint32_t p = g_100bb2a8() + static_cast<uint32_t>(g_100bb3c0()) * 2;
    g_100bb2b4() = p;
    w16(p + g_100bb2a4() * 2) = static_cast<uint16_t>(g_100bb2b8() + g_100bb2d8());
    w16(g_100bb2b4() + (g_100bb2a4() ^ 1) * 2) = static_cast<uint16_t>(g_100ba9f8() + g_100bb2b8());
    w16(g_100bb2b4() + 4) = static_cast<uint16_t>(g_100bb2da() + g_100bb2b8());
    p = g_100bb2ac() + static_cast<uint32_t>(g_100bb3c0()) * 2;
    g_100bb2b4() = p;
    w16(p + g_100bb2a4() * 2) = static_cast<uint16_t>(g_100bb2d4() + g_100bb2d8());
    w16(g_100bb2b4() + (g_100bb2a4() ^ 1) * 2) = static_cast<uint16_t>(g_100bb2d4() + g_100ba9f8());
    w16(g_100bb2b4() + 4) = static_cast<uint16_t>(g_100bb2d4() + g_100bb2da());
    g_100bb3c0() = static_cast<uint16_t>(g_100bb3c0() + 3);
    return g_100bb2b4();
}
D3D_HOOK(0x1000db70, record_fill_add_indices_dual_1000db70, "a1 f0 a9 0b 10 8b 0d dc b2 0b 10");

// Wie 0x1000d3f0 mit der Tabelle [0x100bb3dc], 0x1000db70 und fn_1000dfb0.
// FUNCTION: D3D 0x1000df00
int __cdecl record_fill_strip_dual_1000df00(int a, int b, int c, int n, int last) {
    if (last == 0) {
        uint32_t off = at<uint32_t>(ptr8(g_100bb3dc()), a * 0x1c + 0x1470) + at<uint32_t>(ptr8(g_100bb3bc()), 8);
        record_fill_add_indices_dual_1000db70(a, static_cast<int>(off));
    }
    if ((static_cast<uint8_t>(g_100bb360()) & 1) == 0) {
        g_100ba9f0() = g_100bb2dc();
        g_100ba9f8() = g_100bb2d8();
        g_100bb2a4() ^= 1;
    }
    uint16_t k = g_100bb2da();
    g_100bb2d8() = k;
    g_100bb2da() = static_cast<uint16_t>(k + 1);
    g_100bb360() = static_cast<uint32_t>(n);
    g_100bb2dc() = static_cast<uint32_t>(a);
    return fn_1000dfb0()(a, b, c, n - 1);
}
D3D_HOOK(0x1000df00, record_fill_strip_dual_1000df00, "8b 44 24 14 56 8b 74 24 08");
