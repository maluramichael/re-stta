// Nachbauten aus D3D.dll, 0x1000b000 bis 0x1000dfff (Welle D3), Beleg ghidra/dump.py --modul D3D <adresse>.
#include <cstdint>

#include "../hook.h"

namespace {

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Zeiger als 32-Bit-Wert bzw. umgekehrt (Win32).
inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}
inline uint8_t* ptr8(uint32_t v) {
    return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(v));
}
inline uint16_t& w16(uint32_t addr) {
    return *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(addr));
}

// Originalfunktionen, schon nachgebaut (Namen wie in src/d3d).
auto list_first_10015fd0() {
    return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0);
}
auto list_unlink_10015f00() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00);
}
auto list_push_front_10015f90() {
    return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015f90);
}
auto heap_alloc_10016510() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510);
}
auto record_fill_add_indices_1000d1a0() {
    return d3d::orig<uint32_t __cdecl(int, int)>(0x1000d1a0);
}
auto vertex_batch_add_triangle_1000ca70() {
    return d3d::orig<int __cdecl(uint8_t*, uint8_t*)>(0x1000ca70);
}

// Originalfunktionen, noch nicht nachgebaut (Signatur aus PUSHes und ADD ESP).
auto render_polygon_biased_1000aa00() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        0x1000aa00);
}
auto node_acquire_vertex_batch_10009950() {
    return d3d::orig<uint8_t* __cdecl(uint8_t*, int, int)>(0x10009950);
}
auto features_flush_opaque_10009eb0() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10009eb0);
}
auto debug_printf_10016040() {
    return d3d::orig<int __cdecl(const char*, ...)>(0x10016040);
}

// Globals (Namen wie in src/d3d, wo vorhanden).
uint8_t*& g_100b9fe4() {
    return d3d::global<uint8_t*>(0x100b9fe4);
}
uint8_t*& g_100b9fec() {
    return d3d::global<uint8_t*>(0x100b9fec);
}  // Eckpunkte zu 0x24 Byte
float* g_100b9ff0() {
    return &d3d::global<float>(0x100b9ff0);
}  // drei floats (0x100b9ff0..f8)
float& g_float_zero_100231b0() {
    return d3d::global<float>(0x100231b0);
}
uint32_t& g_10037250() {
    return d3d::global<uint32_t>(0x10037250);
}
const char* g_str_unable_to_allocate_10028448() {
    return &d3d::global<const char>(0x10028448);
}
uint32_t& g_100d2400() {
    return d3d::global<uint32_t>(0x100d2400);
}
uint32_t& g_100bb3dc() {
    return d3d::global<uint32_t>(0x100bb3dc);
}
uint32_t& g_100bb3bc() {
    return d3d::global<uint32_t>(0x100bb3bc);
}
uint32_t& g_100bb360() {
    return d3d::global<uint32_t>(0x100bb360);
}
uint32_t& g_100bb2dc() {
    return d3d::global<uint32_t>(0x100bb2dc);
}
uint16_t& g_100bb2d8() {
    return d3d::global<uint16_t>(0x100bb2d8);
}
uint16_t& g_100bb2da() {
    return d3d::global<uint16_t>(0x100bb2da);
}
uint32_t& g_100ba9f0() {
    return d3d::global<uint32_t>(0x100ba9f0);
}
uint16_t& g_100ba9f8() {
    return d3d::global<uint16_t>(0x100ba9f8);
}
uint32_t& g_100bb2a4() {
    return d3d::global<uint32_t>(0x100bb2a4);
}
uint16_t& g_100bb3c0() {
    return d3d::global<uint16_t>(0x100bb3c0);
}
uint32_t& g_100bb2a8() {
    return d3d::global<uint32_t>(0x100bb2a8);
}
uint32_t& g_100bb2ac() {
    return d3d::global<uint32_t>(0x100bb2ac);
}
uint32_t& g_100bb2b4() {
    return d3d::global<uint32_t>(0x100bb2b4);
}
uint32_t& g_100bb2b8() {
    return d3d::global<uint32_t>(0x100bb2b8);
}
uint32_t& g_100bb2d4() {
    return d3d::global<uint32_t>(0x100bb2d4);
}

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

// Nachbauten weiter unten in dieser Datei, von den Exporten oben direkt gerufen.
uint32_t __cdecl render_tri_batch_1000bec0(uint8_t* tri);
uint32_t __cdecl render_tri_sorted_1000c0d0(uint8_t* tri);
uint32_t __cdecl render_tri_sorted_alpha_1000c260(uint8_t* tri);
uint32_t __cdecl render_tri_clipped_batch_1000c410(uint8_t* tri, uint32_t planes);
uint32_t __cdecl render_tri_clipped_sorted_1000c610(uint8_t* tri, uint32_t planes);
uint32_t __cdecl render_tri_clipped_sorted_alpha_1000c790(uint8_t* tri, uint32_t planes);
int __cdecl record_fill_subdivide_1000d220(int a, int b, int c, int n);
uint32_t __cdecl record_fill_dual_1000d970(int a, int b);
int __cdecl record_fill_subdivide_dual_1000dfb0(int a, int b, int c, int n);

// Export SPPD_RenderFVFPolygonLayer: render_polygon_biased_1000aa00 mit der Textur [[[p1+0x74]+8] + 0x13c + layer*4]
// statt layer, übrige Argumente unverändert. EAX beim RET: Ergebnis von render_polygon_biased_1000aa00.
// FUNCTION: D3D 0x1000b400
uint32_t __cdecl render_fvf_polygon_layer_1000b400(uint32_t p1, uint32_t layer, uint32_t p3, uint32_t p4, uint32_t p5,
                                                   uint32_t p6, uint32_t p7, uint32_t p8) {
    uint8_t* tab = at<uint8_t*>(at<uint8_t*>(ptr8(p1), 0x74), 8);
    uint32_t tex = at<uint32_t>(tab, 0x13c + layer * 4);
    return render_polygon_biased_1000aa00()(p1, tex, p3, p4, p5, p6, p7, p8);
}
D3D_HOOK(0x1000b400, render_fvf_polygon_layer_1000b400, "8b 44 24 20 8b 4c 24 1c");

// Export SPPD_RenderNodeNonClippedAlwaysAlpha: 0x1000c260 für jedes Dreieck (0x24 Byte ab [node+0x68],
// Anzahl [node+0x38]). EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000c930
uint32_t __cdecl render_node_non_clipped_always_alpha_1000c930(uint8_t* node, float* /*m*/) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i)
        render_tri_sorted_alpha_1000c260(at<uint8_t*>(node, 0x68) + i * 0x24);
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000c930, render_node_non_clipped_always_alpha_1000c930, "53 8b 5c 24 08 56 33 f6");

// Export SPPD_RenderNodeClippedAlwaysAlpha: 0x1000c790(dreieck, planes) für jedes Dreieck. EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000c970
uint32_t __cdecl render_node_clipped_always_alpha_1000c970(uint8_t* node, float* /*m*/, uint32_t planes) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i)
        render_tri_clipped_sorted_alpha_1000c790(at<uint8_t*>(node, 0x68) + i * 0x24, planes);
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000c970, render_node_clipped_always_alpha_1000c970, "53 8b 5c 24 08 56 33 f6");

// Export SPPD_RenderNodeNonClipped: je Dreieck 0x1000c0d0, wenn das Flag 0x10 des Eintrags [tri] (12 Byte) in
// der Tabelle [[[0x100b9fe4]+0x178]+0x8018] gesetzt ist, sonst 0x1000bec0. EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000c9b0
uint32_t __cdecl render_node_non_clipped_1000c9b0(uint8_t* node, float* /*m*/) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i) {
        uint8_t* tri = at<uint8_t*>(node, 0x68) + i * 0x24;
        uint8_t* flags = at<uint8_t*>(at<uint8_t*>(g_100b9fe4(), 0x178), 0x8018);
        if (flags[at<uint32_t>(tri, 0) * 12] & 0x10)
            render_tri_sorted_1000c0d0(tri);
        else
            render_tri_batch_1000bec0(tri);
    }
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000c9b0, render_node_non_clipped_1000c9b0, "53 57 8b 7c 24 0c 33 db");

// Export SPPD_RenderNodeClipped: wie 0x1000c9b0 mit 0x1000c610 bzw. 0x1000c410 (dreieck, planes).
// FUNCTION: D3D 0x1000ca10
uint32_t __cdecl render_node_clipped_1000ca10(uint8_t* node, float* /*m*/, uint32_t planes) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i) {
        uint8_t* tri = at<uint8_t*>(node, 0x68) + i * 0x24;
        uint8_t* flags = at<uint8_t*>(at<uint8_t*>(g_100b9fe4(), 0x178), 0x8018);
        if (flags[at<uint32_t>(tri, 0) * 12] & 0x10)
            render_tri_clipped_sorted_1000c610(tri, planes);
        else
            render_tri_clipped_batch_1000c410(tri, planes);
    }
    return at<uint32_t>(node, 0x38);
}
D3D_HOOK(0x1000ca10, render_node_clipped_1000ca10, "53 57 8b 7c 24 0c 33 db");

// Export SPPD_RenderNodeNonClippedNCVB: Vertex-Batch [e+0x10] des Eintrags e = [[0x100b9fe4]+0x160]+0x2c +
// [erstes Dreieck]*32; reicht der Platz nicht (Vertices [b+0xc]-[b+0x10] < [node+0x34] oder Indizes
// [b+0x1c]-[b+0x20] < 3*Anzahl, vorzeichenlos), neuer Batch über node_acquire_vertex_batch_10009950(e, 1000, 3000), bei
// Fehlschlag einmal features_flush_opaque_10009eb0([[e+0x14]+0x3c]) und erneut. Dann jedes Dreieck, dessen Normale (+4)
// zum Punkt 0x100b9ff0 zeigt (Skalarprodukt mit Punkt minus Eckpunkt [tri+0x14] > 0), an den Batch hängen. EAX beim
// RET: Anzahl, 0 bei leerem Knoten oder ohne Batch.
// FUNCTION: D3D 0x1000cbb0
uint32_t __cdecl render_node_non_clipped_ncvb_1000cbb0(uint8_t* node, float* /*m*/) {
    uint32_t count = at<uint32_t>(node, 0x38);
    if (count == 0) return 0;
    uint8_t* e = at<uint8_t*>(at<uint8_t*>(g_100b9fe4(), 0x160), 0x2c) + at<uint32_t>(at<uint8_t*>(node, 0x68), 0) * 32;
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

// Export SPPD_RenderNodeClippedNCVB: 0x1000c410(dreieck, planes) für jedes Dreieck. EAX beim RET: Anzahl.
// FUNCTION: D3D 0x1000ccb0
uint32_t __cdecl render_node_clipped_ncvb_1000ccb0(uint8_t* node, float* /*m*/, uint32_t planes) {
    for (uint32_t i = 0; i < at<uint32_t>(node, 0x38); ++i)
        render_tri_clipped_batch_1000c410(at<uint8_t*>(node, 0x68) + i * 0x24, planes);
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
// 0x1000d220(a, b, c, n - 1). EAX beim RET: dessen Ergebnis.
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
    return record_fill_subdivide_1000d220(a, b, c, n - 1);
}
D3D_HOOK(0x1000d3f0, record_fill_strip_1000d3f0, "8b 44 24 14 56 8b 74 24 08");

// 0x1000d970(a, b); ist [0x100ba9f0] != [0x100bb2dc], zusätzlich je drei Indexwörter an [0x100bb2a8] und
// [0x100bb2ac] + [0x100bb3c0]*2 ([0x100bb2d8] und [0x100ba9f8] je nach Bit [0x100bb2a4] vertauscht, dann
// [0x100bb2da], jeweils plus [0x100bb2b8] bzw. [0x100bb2d4]); [0x100bb2b4] = Zeiger, [0x100bb3c0] += 3.
// EAX beim RET: Ergebnis von 0x1000d970 bzw. der zweite Zeiger.
// FUNCTION: D3D 0x1000db70
uint32_t __cdecl record_fill_add_indices_dual_1000db70(int a, int b) {
    if (g_100ba9f0() == g_100bb2dc()) return static_cast<uint32_t>(record_fill_dual_1000d970(a, b));
    record_fill_dual_1000d970(a, b);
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

// Wie 0x1000d3f0 mit der Tabelle [0x100bb3dc], 0x1000db70 und 0x1000dfb0.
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
    return record_fill_subdivide_dual_1000dfb0(a, b, c, n - 1);
}
D3D_HOOK(0x1000df00, record_fill_strip_dual_1000df00, "8b 44 24 14 56 8b 74 24 08");

// Welle D4: größere Funktionen und Nicht-Blätter aus diesem Bereich.

namespace {

// Globals für 0x1000dc80 (Namen wie in src/d3d, wo vorhanden).
uint32_t& g_100bb3f0() {
    return d3d::global<uint32_t>(0x100bb3f0);
}
uint32_t& g_100bb374() {
    return d3d::global<uint32_t>(0x100bb374);
}  // Batch 1 der Terrainfüllung
uint32_t& g_100bb3ec() {
    return d3d::global<uint32_t>(0x100bb3ec);
}  // Batch 2 der Terrainfüllung
uint32_t& g_100ba9f4() {
    return d3d::global<uint32_t>(0x100ba9f4);
}
uint32_t& g_100bb2a0() {
    return d3d::global<uint32_t>(0x100bb2a0);
}
float& g_100bb280() {
    return d3d::global<float>(0x100bb280);
}
float& g_100bb29c() {
    return d3d::global<float>(0x100bb29c);
}
uint8_t*& g_100bb284() {
    return d3d::global<uint8_t*>(0x100bb284);
}  // Einträge zu 8 Byte
float& g_float_one_100231b4() {
    return d3d::global<float>(0x100231b4);
}  // 1.0f

// Die großen x87-Funktionen laufen 1:1 als naked Rumpf. Jeder Zugriff des Originals auf eine absolute Adresse X
// der DLL geht über die Zelle va_X, die X + delta enthält (fill_va, einmalig): Speicheroperanden als
// push r / mov r, va_X / Befehl mit [r] / pop r (r im Befehl unbenutzt, Flags und x87 bleiben unberührt; lädt
// mov ein 32-Bit-Register, ohne push/pop über dieses Register), Aufrufe als
// call [va_X], Adressen als Direktwert als push [va_X]. Alle übrigen Befehle sind bytegleich mit dem Original
// (geprüft per dumpbin gegen die Disassembly).
bool g_va_ready = false;
uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

// Adressen der Original-DLL für die naked-Helfer (Ghidra-Adresse + delta, gefüllt von fill_va()).
uint32_t va_10001320;
uint32_t va_10001700;
uint32_t va_10001b40;
uint32_t va_10009950;
uint32_t va_10009eb0;
uint32_t va_1000bd90;
uint32_t va_1000c930;
uint32_t va_1000c970;
uint32_t va_1000c9b0;
uint32_t va_1000ca10;
uint32_t va_1000cff0;
uint32_t va_1000d040;
uint32_t va_1000d0e0;
uint32_t va_1000d1a0;
uint32_t va_1000d3f0;
uint32_t va_10015bf0;
uint32_t va_10015c30;
uint32_t va_10015db0;
uint32_t va_10017504;
uint32_t va_100231b0;
uint32_t va_100231b4;
uint32_t va_100231b8;
uint32_t va_100231bc;
uint32_t va_100231c0;
uint32_t va_100231cc;
uint32_t va_100231d0;
uint32_t va_100231d4;
uint32_t va_10028420;
uint32_t va_10028424;
uint32_t va_1002847c;
uint32_t va_10039fa8;
uint32_t va_10039fb4;
uint32_t va_10039fb8;
uint32_t va_10039fc0;
uint32_t va_10039fcc;
uint32_t va_10039fd0;
uint32_t va_10039fd8;
uint32_t va_10039fdc;
uint32_t va_10039fde;
uint32_t va_100b9fe0;
uint32_t va_100b9fe4;
uint32_t va_100b9fe8;
uint32_t va_100b9fec;
uint32_t va_100b9ff0;
uint32_t va_100b9ff4;
uint32_t va_100b9ff8;
uint32_t va_100b9ffc;
uint32_t va_100ba000;
uint32_t va_100ba004;
uint32_t va_100ba008;
uint32_t va_100ba010;
uint32_t va_100ba140;
uint32_t va_100ba9f4;
uint32_t va_100baa78;
uint32_t va_100baa84;
uint32_t va_100baa88;
uint32_t va_100baa94;
uint32_t va_100baa98;
uint32_t va_100baa9c;
uint32_t va_100baaa0;
uint32_t va_100baadc;
uint32_t va_100baae4;
uint32_t va_100baae8;
uint32_t va_100badf4;
uint32_t va_100baf74;
uint32_t va_100bb280;
uint32_t va_100bb284;
uint32_t va_100bb29c;
uint32_t va_100bb2a0;
uint32_t va_100bb2a4;
uint32_t va_100bb2cc;
uint32_t va_100bb2d0;
uint32_t va_100bb2d8;
uint32_t va_100bb2da;
uint32_t va_100bb2dc;
uint32_t va_100bb360;
uint32_t va_100bb3bc;
uint32_t va_100bb3c0;
uint32_t va_100bb3d8;
uint32_t va_100bb3e0;
uint32_t va_100bb3e4;
uint32_t va_100bb3e8;
uint32_t va_100bb3f0;
uint32_t va_100d2400;

void fill_va() {
    if (g_va_ready) return;
    va_10001320 = resolve_va(0x10001320);
    va_10001700 = resolve_va(0x10001700);
    va_10001b40 = resolve_va(0x10001b40);
    va_10009950 = resolve_va(0x10009950);
    va_10009eb0 = resolve_va(0x10009eb0);
    va_1000bd90 = resolve_va(0x1000bd90);
    va_1000c930 = resolve_va(0x1000c930);
    va_1000c970 = resolve_va(0x1000c970);
    va_1000c9b0 = resolve_va(0x1000c9b0);
    va_1000ca10 = resolve_va(0x1000ca10);
    va_1000cff0 = resolve_va(0x1000cff0);
    va_1000d040 = resolve_va(0x1000d040);
    va_1000d0e0 = resolve_va(0x1000d0e0);
    va_1000d1a0 = resolve_va(0x1000d1a0);
    va_1000d3f0 = resolve_va(0x1000d3f0);
    va_10015bf0 = resolve_va(0x10015bf0);
    va_10015c30 = resolve_va(0x10015c30);
    va_10015db0 = resolve_va(0x10015db0);
    va_10017504 = resolve_va(0x10017504);
    va_100231b0 = resolve_va(0x100231b0);
    va_100231b4 = resolve_va(0x100231b4);
    va_100231b8 = resolve_va(0x100231b8);
    va_100231bc = resolve_va(0x100231bc);
    va_100231c0 = resolve_va(0x100231c0);
    va_100231cc = resolve_va(0x100231cc);
    va_100231d0 = resolve_va(0x100231d0);
    va_100231d4 = resolve_va(0x100231d4);
    va_10028420 = resolve_va(0x10028420);
    va_10028424 = resolve_va(0x10028424);
    va_1002847c = resolve_va(0x1002847c);
    va_10039fa8 = resolve_va(0x10039fa8);
    va_10039fb4 = resolve_va(0x10039fb4);
    va_10039fb8 = resolve_va(0x10039fb8);
    va_10039fc0 = resolve_va(0x10039fc0);
    va_10039fcc = resolve_va(0x10039fcc);
    va_10039fd0 = resolve_va(0x10039fd0);
    va_10039fd8 = resolve_va(0x10039fd8);
    va_10039fdc = resolve_va(0x10039fdc);
    va_10039fde = resolve_va(0x10039fde);
    va_100b9fe0 = resolve_va(0x100b9fe0);
    va_100b9fe4 = resolve_va(0x100b9fe4);
    va_100b9fe8 = resolve_va(0x100b9fe8);
    va_100b9fec = resolve_va(0x100b9fec);
    va_100b9ff0 = resolve_va(0x100b9ff0);
    va_100b9ff4 = resolve_va(0x100b9ff4);
    va_100b9ff8 = resolve_va(0x100b9ff8);
    va_100b9ffc = resolve_va(0x100b9ffc);
    va_100ba000 = resolve_va(0x100ba000);
    va_100ba004 = resolve_va(0x100ba004);
    va_100ba008 = resolve_va(0x100ba008);
    va_100ba010 = resolve_va(0x100ba010);
    va_100ba140 = resolve_va(0x100ba140);
    va_100ba9f4 = resolve_va(0x100ba9f4);
    va_100baa78 = resolve_va(0x100baa78);
    va_100baa84 = resolve_va(0x100baa84);
    va_100baa88 = resolve_va(0x100baa88);
    va_100baa94 = resolve_va(0x100baa94);
    va_100baa98 = resolve_va(0x100baa98);
    va_100baa9c = resolve_va(0x100baa9c);
    va_100baaa0 = resolve_va(0x100baaa0);
    va_100baadc = resolve_va(0x100baadc);
    va_100baae4 = resolve_va(0x100baae4);
    va_100baae8 = resolve_va(0x100baae8);
    va_100badf4 = resolve_va(0x100badf4);
    va_100baf74 = resolve_va(0x100baf74);
    va_100bb280 = resolve_va(0x100bb280);
    va_100bb284 = resolve_va(0x100bb284);
    va_100bb29c = resolve_va(0x100bb29c);
    va_100bb2a0 = resolve_va(0x100bb2a0);
    va_100bb2a4 = resolve_va(0x100bb2a4);
    va_100bb2cc = resolve_va(0x100bb2cc);
    va_100bb2d0 = resolve_va(0x100bb2d0);
    va_100bb2d8 = resolve_va(0x100bb2d8);
    va_100bb2da = resolve_va(0x100bb2da);
    va_100bb2dc = resolve_va(0x100bb2dc);
    va_100bb360 = resolve_va(0x100bb360);
    va_100bb3bc = resolve_va(0x100bb3bc);
    va_100bb3c0 = resolve_va(0x100bb3c0);
    va_100bb3d8 = resolve_va(0x100bb3d8);
    va_100bb3e0 = resolve_va(0x100bb3e0);
    va_100bb3e4 = resolve_va(0x100bb3e4);
    va_100bb3e8 = resolve_va(0x100bb3e8);
    va_100bb3f0 = resolve_va(0x100bb3f0);
    va_100d2400 = resolve_va(0x100d2400);
    g_va_ready = true;
}

// Rumpf von 0x1000c610 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000c610(uint8_t* /*tri*/, uint32_t /*planes*/) {
    __asm {
        sub esp, 0xc
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push ebp
        push edi
        mov al, byte ptr [ebx + 0x10]
        mov dword ptr [esp + 0xc], 0x3
        test al, 0x1
        jnz l_1000c676
        mov eax, dword ptr [ebx + 0x14]
        mov ecx, va_100b9fec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100b9ff0
        fld dword ptr [eax]
        pop eax
        lea eax, [eax + eax*0x8]
        fsub dword ptr [ecx + eax*0x4]
        push eax
        mov eax, va_100b9ff4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ecx + eax*0x4 + 0x4]
        push eax
        mov eax, va_100b9ff8
        fld dword ptr [eax]
        pop eax
        lea eax, [ecx + eax*0x4]
        fsub dword ptr [eax + 0x8]
        fmul dword ptr [ebx + 0xc]
        fxch st(1)
        fmul dword ptr [ebx + 0x8]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [ebx + 0x4]
        faddp st(1), st(0)
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000c787
    l_1000c676:
        mov eax, dword ptr [esp + 0x20]
        mov edx, va_100b9fe4
        mov edx, dword ptr [edx]
        push 0x1
        lea ecx, [esp + 0x10]
        mov ebp, dword ptr [edx + 0x16c]
        push eax
        push ecx
        push 0x1
        push ebx
        mov dword ptr [esp + 0x30], ebp
        call dword ptr [va_10001b40]
        mov edi, eax
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x14
        cmp eax, 0x2
        jbe l_1000c787
        push eax
        push ebp
        call dword ptr [va_1000cff0]
        add esp, 0x8
        test eax, eax
        jz l_1000c787
        mov edx, dword ptr [esp + 0xc]
        push esi
        push eax
        mov eax, va_100231b0
        fld dword ptr [eax]
        pop eax
        xor esi, esi
        lea ecx, [eax + 0x14]
        test edx, edx
        jbe l_1000c74a
    l_1000c6d2:
        mov edx, dword ptr [edi]
        add ecx, 0x20
        inc esi
        add edi, 0x8
        fsub dword ptr [edx + 0x10]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edx + 0x10]
        mov ebp, dword ptr [edx + 0x14]
        mov dword ptr [ecx - 0x8], ebp
        mov ebp, dword ptr [edx + 0x18]
        mov dword ptr [ecx - 0x4], ebp
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edx + 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ecx - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edx + 0xc]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ecx - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fstp dword ptr [ecx - 0x18]
        mov edx, dword ptr [edx + 0x4]
        mov dword ptr [ecx - 0x10], edx
        mov edx, va_10039fb4
        mov edx, dword ptr [edx]
        fstp dword ptr [ecx - 0x14]
        mov dword ptr [ecx - 0xc], edx
        mov edx, dword ptr [esp + 0x10]
        cmp esi, edx
        jb l_1000c6d2
        mov ebp, dword ptr [esp + 0x20]
    l_1000c74a:
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], 0x0
        fild qword ptr [esp + 0x14]
        mov ecx, va_100b9ffc
        mov ecx, dword ptr [ecx]
        push eax
        push ebp
        fdivr st(0), st(1)
        push eax
        mov eax, va_100baa84
        fsub dword ptr [eax]
        pop eax
        fmul dword ptr [ecx + 0x18]
        fstp dword ptr [eax + 0x10]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [ebx]
        fstp st(0)
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [va_1000d040]
        add esp, 0x8
        pop esi
    l_1000c787:
        pop edi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}

// Rumpf von 0x1000c0d0 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000c0d0(uint8_t* /*tri*/) {
    __asm {
        sub esp, 0x1c
        push ebx
        mov ebx, dword ptr [esp + 0x24]
        push esi
        test byte ptr [ebx + 0x10], 0x1
        jnz l_1000c12c
        mov eax, dword ptr [ebx + 0x14]
        mov ecx, va_100b9fec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100b9ff0
        fld dword ptr [eax]
        pop eax
        lea eax, [eax + eax*0x8]
        fsub dword ptr [ecx + eax*0x4]
        push eax
        mov eax, va_100b9ff4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ecx + eax*0x4 + 0x4]
        push eax
        mov eax, va_100b9ff8
        fld dword ptr [eax]
        pop eax
        lea eax, [ecx + eax*0x4]
        fsub dword ptr [eax + 0x8]
        fmul dword ptr [ebx + 0xc]
        fxch st(1)
        fmul dword ptr [ebx + 0x8]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [ebx + 0x4]
        faddp st(1), st(0)
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000c259
    l_1000c12c:
        mov edx, va_100b9fe4
        mov edx, dword ptr [edx]
        push 0x3
        mov eax, dword ptr [edx + 0x16c]
        push eax
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [va_1000cff0]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        mov dword ptr [esp + 0x10], esi
        jz l_1000c259
        push ebp
        lea eax, [ebx + 0x4]
        push edi
        push eax
        mov dword ptr [esp + 0x14], 0x0
        call dword ptr [va_1000bd90]
        add esp, 0x4
        add esi, 0x14
        mov dword ptr [esp + 0x14], eax
        add ebx, 0x14
        mov ebp, 0x3
    l_1000c17a:
        mov eax, dword ptr [ebx]
        mov edx, va_100b9fec
        mov edx, dword ptr [edx]
        lea ecx, [eax + eax*0x8]
        lea eax, [esp + 0x20]
        push eax
        lea edi, [edx + ecx*0x4]
        mov ecx, va_100b9fe8
        mov ecx, dword ptr [ecx]
        push edi
        push ecx
        call dword ptr [va_10015c30]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x34]
        mov edx, dword ptr [edi + 0x1c]
        add esp, 0xc
        add esi, 0x20
        add ebx, 0x4
        dec ebp
        fstp dword ptr [esp + 0x10]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [esp + 0x28]
        mov dword ptr [esi - 0x8], edx
        mov eax, dword ptr [edi + 0x20]
        mov dword ptr [esi - 0x4], eax
        mov edx, dword ptr [esp + 0x14]
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x20]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x24]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x18]
        fstp dword ptr [esi - 0x14]
        mov ecx, va_10039fb4
        mov ecx, dword ptr [ecx]
        mov dword ptr [esi - 0x10], edx
        mov dword ptr [esi - 0xc], ecx
        jnz l_1000c17a
        fld dword ptr [esp + 0x10]
        push eax
        mov eax, va_100231d4
        fmul dword ptr [eax]
        pop eax
        mov eax, va_100b9ffc
        mov eax, [eax]
        mov ecx, dword ptr [esp + 0x30]
        push eax
        mov eax, va_100baa84
        fsub dword ptr [eax]
        pop eax
        fmul dword ptr [eax + 0x18]
        mov eax, dword ptr [esp + 0x18]
        push eax
        mov dword ptr [eax + 0xc], 0x3
        fstp dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x20]
        push eax
        call dword ptr [va_1000d040]
        add esp, 0x8
        pop edi
        pop ebp
    l_1000c259:
        pop esi
        pop ebx
        add esp, 0x1c
        ret
    }
}

// Rumpf von 0x1000c790 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000c790(uint8_t* /*tri*/, uint32_t /*planes*/) {
    __asm {
        sub esp, 0xc
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push ebp
        push edi
        mov al, byte ptr [ebx + 0x10]
        mov dword ptr [esp + 0xc], 0x3
        test al, 0x1
        jnz l_1000c7f6
        mov eax, dword ptr [ebx + 0x14]
        mov ecx, va_100b9fec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100b9ff0
        fld dword ptr [eax]
        pop eax
        lea eax, [eax + eax*0x8]
        fsub dword ptr [ecx + eax*0x4]
        push eax
        mov eax, va_100b9ff4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ecx + eax*0x4 + 0x4]
        push eax
        mov eax, va_100b9ff8
        fld dword ptr [eax]
        pop eax
        lea eax, [ecx + eax*0x4]
        fsub dword ptr [eax + 0x8]
        fmul dword ptr [ebx + 0xc]
        fxch st(1)
        fmul dword ptr [ebx + 0x8]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [ebx + 0x4]
        faddp st(1), st(0)
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000c920
    l_1000c7f6:
        mov eax, dword ptr [esp + 0x20]
        mov edx, va_100b9fe4
        mov edx, dword ptr [edx]
        push 0x1
        lea ecx, [esp + 0x10]
        mov ebp, dword ptr [edx + 0x16c]
        push eax
        push ecx
        push 0x1
        push ebx
        mov dword ptr [esp + 0x30], ebp
        call dword ptr [va_10001b40]
        mov edi, eax
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x14
        cmp eax, 0x2
        jbe l_1000c920
        push eax
        push ebp
        call dword ptr [va_1000cff0]
        add esp, 0x8
        test eax, eax
        jz l_1000c920
        mov edx, dword ptr [esp + 0xc]
        push esi
        push eax
        mov eax, va_100231b0
        fld dword ptr [eax]
        pop eax
        xor esi, esi
        lea ecx, [eax + 0x14]
        test edx, edx
        jbe l_1000c8e3
    l_1000c856:
        mov edx, dword ptr [edi]
        add ecx, 0x20
        add edi, 0x8
        fsub dword ptr [edx + 0x10]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edx + 0x10]
        mov ebp, dword ptr [edx + 0x14]
        mov dword ptr [ecx - 0x8], ebp
        mov ebp, dword ptr [edx + 0x18]
        mov dword ptr [ecx - 0x4], ebp
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edx + 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ecx - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edx + 0xc]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ecx - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fstp dword ptr [ecx - 0x18]
        mov edx, dword ptr [edx + 0x4]
        and edx, 0xffffff
        mov dword ptr [ecx - 0x10], edx
        mov ebp, va_10039fcc
        mov ebp, dword ptr [ebp]
        or edx, ebp
        inc esi
        mov dword ptr [ecx - 0x10], edx
        mov edx, va_10039fb4
        mov edx, dword ptr [edx]
        fstp dword ptr [ecx - 0x14]
        mov dword ptr [ecx - 0xc], edx
        mov edx, dword ptr [esp + 0x10]
        cmp esi, edx
        jb l_1000c856
        mov ebp, dword ptr [esp + 0x20]
    l_1000c8e3:
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], 0x0
        fild qword ptr [esp + 0x14]
        mov ecx, va_100b9ffc
        mov ecx, dword ptr [ecx]
        push eax
        push ebp
        fdivr st(0), st(1)
        push eax
        mov eax, va_100baa84
        fsub dword ptr [eax]
        pop eax
        fmul dword ptr [ecx + 0x18]
        fstp dword ptr [eax + 0x10]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [ebx]
        fstp st(0)
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [va_1000d040]
        add esp, 0x8
        pop esi
    l_1000c920:
        pop edi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}

// Rumpf von 0x1000c260 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000c260(uint8_t* /*tri*/) {
    __asm {
        sub esp, 0x1c
        push ebp
        mov ebp, dword ptr [esp + 0x24]
        push esi
        test byte ptr [ebp + 0x10], 0x1
        jnz l_1000c2bc
        mov eax, dword ptr [ebp + 0x14]
        mov ecx, va_100b9fec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100b9ff0
        fld dword ptr [eax]
        pop eax
        lea eax, [eax + eax*0x8]
        fsub dword ptr [ecx + eax*0x4]
        push eax
        mov eax, va_100b9ff4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ecx + eax*0x4 + 0x4]
        push eax
        mov eax, va_100b9ff8
        fld dword ptr [eax]
        pop eax
        lea eax, [ecx + eax*0x4]
        fsub dword ptr [eax + 0x8]
        fmul dword ptr [ebp + 0xc]
        fxch st(1)
        fmul dword ptr [ebp + 0x8]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [ebp + 0x4]
        faddp st(1), st(0)
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000c402
    l_1000c2bc:
        mov edx, va_100b9fe4
        mov edx, dword ptr [edx]
        push 0x3
        mov eax, dword ptr [edx + 0x16c]
        push eax
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [va_1000cff0]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        mov dword ptr [esp + 0x10], esi
        jz l_1000c402
        push ebx
        lea eax, [ebp + 0x4]
        push edi
        push eax
        mov dword ptr [esp + 0x14], 0x0
        call dword ptr [va_1000bd90]
        mov ebx, eax
        add esp, 0x4
        add esi, 0x14
        and ebx, 0xffffff
        add ebp, 0x14
        mov dword ptr [esp + 0x14], 0x3
    l_1000c311:
        mov eax, dword ptr [ebp]
        mov edx, va_100b9fec
        mov edx, dword ptr [edx]
        lea ecx, [eax + eax*0x8]
        lea eax, [esp + 0x20]
        push eax
        lea edi, [edx + ecx*0x4]
        mov ecx, va_100b9fe8
        mov ecx, dword ptr [ecx]
        push edi
        push ecx
        call dword ptr [va_10015c30]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x34]
        mov edx, dword ptr [edi + 0x1c]
        add esp, 0xc
        add esi, 0x20
        add ebp, 0x4
        fstp dword ptr [esp + 0x10]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [esp + 0x28]
        mov dword ptr [esi - 0x8], edx
        mov eax, dword ptr [edi + 0x20]
        mov dword ptr [esi - 0x4], eax
        mov eax, dword ptr [esp + 0x14]
        mov edx, ebx
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x20]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x24]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x18]
        fstp dword ptr [esi - 0x14]
        mov ecx, va_10039fb4
        mov ecx, dword ptr [ecx]
        mov dword ptr [esi - 0x10], ebx
        mov dword ptr [esi - 0xc], ecx
        mov edi, va_10039fcc
        mov edi, dword ptr [edi]
        or edx, edi
        dec eax
        mov dword ptr [esi - 0x10], edx
        mov dword ptr [esp + 0x14], eax
        jnz l_1000c311
        fld dword ptr [esp + 0x10]
        push eax
        mov eax, va_100231d4
        fmul dword ptr [eax]
        pop eax
        mov eax, va_100b9ffc
        mov eax, [eax]
        mov ecx, dword ptr [esp + 0x30]
        push eax
        mov eax, va_100baa84
        fsub dword ptr [eax]
        pop eax
        fmul dword ptr [eax + 0x18]
        mov eax, dword ptr [esp + 0x18]
        push eax
        mov dword ptr [eax + 0xc], 0x3
        fstp dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x20]
        push eax
        call dword ptr [va_1000d040]
        add esp, 0x8
        pop edi
        pop ebx
    l_1000c402:
        pop esi
        pop ebp
        add esp, 0x1c
        ret
    }
}

// Rumpf von 0x1000c410 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000c410(uint8_t* /*tri*/, uint32_t /*planes*/) {
    __asm {
        push ecx
        mov ecx, dword ptr [esp + 0x8]
        push ebx
        push esi
        push edi
        mov al, byte ptr [ecx + 0x10]
        mov dword ptr [esp + 0xc], 0x3
        test al, 0x1
        jnz l_1000c474
        mov eax, dword ptr [ecx + 0x14]
        mov edx, va_100b9fec
        mov edx, dword ptr [edx]
        push eax
        mov eax, va_100b9ff0
        fld dword ptr [eax]
        pop eax
        lea eax, [eax + eax*0x8]
        fsub dword ptr [edx + eax*0x4]
        push eax
        mov eax, va_100b9ff4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [edx + eax*0x4 + 0x4]
        push eax
        mov eax, va_100b9ff8
        fld dword ptr [eax]
        pop eax
        lea eax, [edx + eax*0x4]
        fsub dword ptr [eax + 0x8]
        fmul dword ptr [ecx + 0xc]
        fxch st(1)
        fmul dword ptr [ecx + 0x8]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [ecx + 0x4]
        faddp st(1), st(0)
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000c5fc
    l_1000c474:
        mov eax, va_100b9fe4
        mov eax, [eax]
        push 0x1
        mov edx, dword ptr [eax + 0x160]
        mov eax, dword ptr [ecx]
        shl eax, 0x5
        mov edi, dword ptr [edx + 0x2c]
        mov edx, dword ptr [esp + 0x1c]
        add edi, eax
        lea eax, [esp + 0x10]
        push edx
        push eax
        mov esi, dword ptr [edi + 0x10]
        push 0x1
        push ecx
        call dword ptr [va_10001b40]
        mov ecx, dword ptr [esp + 0x20]
        add esp, 0x14
        cmp ecx, 0x2
        mov ebx, eax
        jbe l_1000c5fc
        test esi, esi
        jz l_1000c4ce
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x10]
        sub edx, eax
        cmp ecx, edx
        ja l_1000c4ce
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x20]
        sub eax, edx
             // ABWEICHUNG (#3989): Platz für alle 3*(ecx-2) Indizes des Fächers (ecx >= 3), das Original prüft nur ecx.
        lea edx, [ecx + ecx * 2 - 6]
        cmp edx, eax
        jbe l_1000c514
    l_1000c4ce:
        push 0xbb8
        push 0x3e8
        push edi
        call dword ptr [va_10009950]
        mov esi, eax
        add esp, 0xc
        test esi, esi
        jnz l_1000c510
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [ecx + 0x3c]
        push edx
        call dword ptr [va_10009eb0]
        push 0xbb8
        push 0x3e8
        push edi
        call dword ptr [va_10009950]
        mov esi, eax
        add esp, 0x10
        test esi, esi
        jz l_1000c5fc
    l_1000c510:
        mov ecx, dword ptr [esp + 0xc]
    l_1000c514:
        mov eax, dword ptr [esi + 0x18]
        xor edx, edx
        test ecx, ecx
        jbe l_1000c5a2
        mov edi, ebx
    l_1000c523:
        mov ecx, dword ptr [edi]
        add eax, 0x20
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [ecx + 0x10]
        mov ebx, dword ptr [ecx + 0x14]
        add edi, 0x8
        mov dword ptr [eax - 0x8], ebx
        mov ebx, dword ptr [ecx + 0x18]
        mov dword ptr [eax - 0x4], ebx
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ecx + 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [eax - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ecx + 0xc]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [eax - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fst dword ptr [ecx + 0x10]
        fstp dword ptr [eax - 0x18]
        mov ecx, dword ptr [ecx + 0x4]
        mov dword ptr [eax - 0x10], ecx
        mov ecx, va_10039fb4
        mov ecx, dword ptr [ecx]
        fstp dword ptr [eax - 0x14]
        mov dword ptr [eax - 0xc], ecx
        mov ecx, dword ptr [esi + 0x8]
        mov ebx, dword ptr [esi + 0x18]
        add ebx, ecx
        inc edx
        mov dword ptr [esi + 0x18], ebx
        mov ecx, dword ptr [esp + 0xc]
        cmp edx, ecx
        jb l_1000c523
    l_1000c5a2:
        mov edx, dword ptr [esi + 0x20]
        mov eax, 0x1
        dec ecx
        cmp ecx, eax
        jbe l_1000c5ed
        lea ecx, [edx + edx*0x1 + 0x4]
    l_1000c5b3:
        mov edi, dword ptr [esi + 0x2c]
        mov bx, word ptr [esi + 0x10]
        add edx, 0x3
        mov word ptr [edi + ecx*0x1 - 0x4], bx
        mov di, word ptr [esi + 0x10]
        mov ebx, dword ptr [esi + 0x2c]
        add di, ax
        mov word ptr [ebx + ecx*0x1 - 0x2], di
        mov di, word ptr [esi + 0x10]
        mov ebx, dword ptr [esi + 0x2c]
        add di, ax
        inc edi
        mov word ptr [ebx + ecx*0x1], di
        mov edi, dword ptr [esp + 0xc]
        add ecx, 0x6
        inc eax
        dec edi
        cmp eax, edi
        jb l_1000c5b3
    l_1000c5ed:
        mov eax, dword ptr [esi + 0x10]
        mov dword ptr [esi + 0x20], edx
        mov edx, dword ptr [esp + 0xc]
        add eax, edx
        mov dword ptr [esi + 0x10], eax
    l_1000c5fc:
        pop edi
        pop esi
        pop ebx
        pop ecx
        ret
    }
}

// Rumpf von 0x1000d970 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000d970(int /*a*/, int /*b*/) {
    __asm {
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x10]
        mov ecx, va_100bb3d8
        mov ecx, dword ptr [ecx]
        push ebx
        push esi
        lea eax, [edx*0x8 + 0x0]
        mov esi, va_100bb2d0
        mov esi, dword ptr [esi]
        sub eax, edx
        push edi
        mov edi, va_100ba9f4
        mov edi, dword ptr [edi]
        lea eax, [ecx + eax*0x4]
        mov ecx, dword ptr [esp + 0x20]
        shl ecx, 0x4
        fld dword ptr [ecx + esi*0x1]
        mov esi, va_100bb2cc
        mov esi, dword ptr [esi]
        fld st(0)
        fmul dword ptr [esi]
        fadd dword ptr [eax + 0x8]
        push eax
        mov eax, va_100bb3e0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0xc]
        fld st(0)
        fmul dword ptr [esi + 0x4]
        fadd dword ptr [eax + 0xc]
        push eax
        mov eax, va_100bb3e4
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x8]
        mov esi, va_100bb284
        mov esi, dword ptr [esi]
        fadd dword ptr [eax + 0x10]
        lea esi, [esi + edx*0x8]
        xor edx, edx
        push eax
        mov eax, va_100bb2da
        mov dx, word ptr [eax]
        pop eax
        push eax
        mov eax, va_100bb3e8
        fadd dword ptr [eax]
        pop eax
        shl edx, 0x5
        add edx, edi
        mov edi, va_1002847c
        mov edi, dword ptr [edi]
        push eax
        mov eax, va_100231c0
        fdivr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100baa78
        mov dword ptr [eax], edx
        pop eax
        mov dword ptr [edx + 0x10], edi
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        push eax
        mov eax, va_100bb280
        fld dword ptr [eax]
        pop eax
        fadd dword ptr [eax]
        fstp dword ptr [edx + 0x18]
        push eax
        mov eax, va_100bb29c
        fld dword ptr [eax]
        pop eax
        fadd dword ptr [eax + 0x4]
        mov eax, va_100baa78
        mov eax, [eax]
        fstp dword ptr [eax + 0x1c]
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        fmul dword ptr [esp + 0xc]
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fld st(0)
        fstp dword ptr [edx]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(2)
        mov eax, va_100baa78
        mov eax, [eax]
        fmul dword ptr [esp + 0x10]
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [eax + 0x4]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        fmul st(0), st(2)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fst dword ptr [esp + 0x20]
        fstp dword ptr [edx + 0x8]
        mov eax, va_100baa78
        mov eax, [eax]
        fld st(1)
        fstp dword ptr [eax + 0xc]
        mov edi, va_100baa78
        mov edi, dword ptr [edi]
        mov edx, va_100bb2d0
        mov edx, dword ptr [edx]
        fld dword ptr [edi + 0x8]
        push eax
        mov eax, va_100231cc
        fcomp dword ptr [eax]
        pop eax
        mov bl, byte ptr [ecx + edx*0x1 + 0x9]
        test bl, bl
        fnstsw ax
        jz l_1000dad1
        test ah, 0x41
        jnz l_1000dab9
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [edi + 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000dabf
    l_1000dab9:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000dabf:
        call dword ptr [va_10017504]
        or cl, 0xff
        sub cl, bl
        cmp cl, al
        jae l_1000daf2
        mov al, cl
        jmp l_1000daf2
    l_1000dad1:
        test ah, 0x41
        jnz l_1000dae7
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [edi + 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000daed
    l_1000dae7:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000daed:
        call dword ptr [va_10017504]
    l_1000daf2:
        movsx eax, al
        shl eax, 0x18
        xor ecx, ecx
        mov dword ptr [edi + 0x14], eax
        push eax
        mov eax, va_100bb2da
        mov cx, word ptr [eax]
        pop eax
        mov edx, va_100bb2a0
        mov edx, dword ptr [edx]
        shl ecx, 0x5
        add ecx, edx
        pop edi
        push eax
        mov eax, va_100baa78
        mov dword ptr [eax], ecx
        pop eax
        mov edx, dword ptr [esi]
        mov dword ptr [ecx + 0x18], edx
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        mov ecx, dword ptr [esi + 0x4]
        pop esi
        mov dword ptr [edx + 0x1c], ecx
        mov ecx, va_100baa78
        mov ecx, dword ptr [ecx]
        pop ebx
        mov dword ptr [ecx + 0x10], 0xffffffff
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        fstp dword ptr [edx]
        fld dword ptr [esp + 0x10]
        mov ecx, va_100baa78
        mov ecx, dword ptr [ecx]
        fstp dword ptr [ecx + 0x4]
        fld dword ptr [esp + 0x14]
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        fstp dword ptr [edx + 0x8]
        mov ecx, va_100baa78
        mov ecx, dword ptr [ecx]
        fstp dword ptr [ecx + 0xc]
        mov edx, va_100baa78
        mov edx, dword ptr [edx]
        mov dword ptr [edx + 0x14], eax
        add esp, 0xc
        ret
    }
}

// Rumpf von 0x1000bec0 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000bec0(uint8_t* /*tri*/) {
    __asm {
        sub esp, 0x14
        push ebx
        mov ebx, dword ptr [esp + 0x1c]
        push esi
        push edi
        test byte ptr [ebx + 0x10], 0x1
        jnz l_1000bf1d
        mov eax, dword ptr [ebx + 0x14]
        mov ecx, va_100b9fec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100b9ff0
        fld dword ptr [eax]
        pop eax
        lea eax, [eax + eax*0x8]
        fsub dword ptr [ecx + eax*0x4]
        push eax
        mov eax, va_100b9ff4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ecx + eax*0x4 + 0x4]
        push eax
        mov eax, va_100b9ff8
        fld dword ptr [eax]
        pop eax
        lea eax, [ecx + eax*0x4]
        fsub dword ptr [eax + 0x8]
        fmul dword ptr [ebx + 0xc]
        fxch st(1)
        fmul dword ptr [ebx + 0x8]
        faddp st(1), st(0)
        fxch st(1)
        fmul dword ptr [ebx + 0x4]
        faddp st(1), st(0)
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000c0c6
    l_1000bf1d:
        mov edx, va_100b9fe4
        mov edx, dword ptr [edx]
        mov ecx, dword ptr [ebx]
        shl ecx, 0x5
        mov eax, dword ptr [edx + 0x160]
        mov edi, dword ptr [eax + 0x2c]
        add edi, ecx
        mov esi, dword ptr [edi + 0x10]
        test esi, esi
        jz l_1000bf54
        mov edx, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x10]
        sub edx, ecx
        cmp edx, 0x3
        jb l_1000bf54
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x20]
        sub eax, edx
        cmp eax, 0x3
        jae l_1000bf96
    l_1000bf54:
        push 0xbb8
        push 0x3e8
        push edi
        call dword ptr [va_10009950]
        mov esi, eax
        add esp, 0xc
        test esi, esi
        jnz l_1000bf96
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [ecx + 0x3c]
        push edx
        call dword ptr [va_10009eb0]
        push 0xbb8
        push 0x3e8
        push edi
        call dword ptr [va_10009950]
        mov esi, eax
        add esp, 0x10
        test esi, esi
        jz l_1000c0c6
    l_1000bf96:
        lea eax, [ebx + 0x4]
        push ebp
        push eax
        call dword ptr [va_1000bd90]
        mov edi, dword ptr [esi + 0x18]
        add esp, 0x4
        add ebx, 0x14
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x10], 0x3
    l_1000bfb9:
        mov ebx, dword ptr [ebx]
        mov edx, va_100b9fec
        mov edx, dword ptr [edx]
        mov eax, va_10039fb8
        mov eax, [eax]
        lea ecx, [ebx + ebx*0x8]
        lea ebp, [edx + ecx*0x4]
        mov ecx, va_10039fd8
        mov ecx, dword ptr [ecx + ebx*0x8]
        cmp ecx, eax
        jnz l_1000bfe9
        push eax
        mov eax, va_10039fde
        mov cx, word ptr [eax + ebx*0x8]
        pop eax
        cmp cx, word ptr [esi + 0x24]
        jz l_1000c08f
    l_1000bfe9:
        push ecx
        mov ecx, va_10039fd8
        mov dword ptr [ecx + ebx*0x8], eax
        pop ecx
        mov dx, word ptr [esi + 0x24]
        push eax
        mov eax, va_10039fde
        mov word ptr [eax + ebx*0x8], dx
        pop eax
        mov ax, word ptr [esi + 0x10]
        push ecx
        mov ecx, va_10039fdc
        mov word ptr [ecx + ebx*0x8], ax
        pop ecx
        mov eax, dword ptr [esi + 0x10]
        inc eax
        lea ecx, [esp + 0x18]
        mov dword ptr [esi + 0x10], eax
        mov edx, va_100b9fe8
        mov edx, dword ptr [edx]
        push ecx
        push ebp
        push edx
        call dword ptr [va_10015c30]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebp + 0x1c]
        add esp, 0xc
        mov dword ptr [edi + 0x18], eax
        mov ecx, dword ptr [ebp + 0x20]
        mov dword ptr [edi + 0x1c], ecx
        mov eax, dword ptr [esp + 0x14]
        add edi, 0x20
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x18]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [edi - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x1c]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [edi - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fst dword ptr [esp + 0x20]
        fstp dword ptr [edi - 0x18]
        fstp dword ptr [edi - 0x14]
        mov edx, va_10039fb4
        mov edx, dword ptr [edx]
        mov dword ptr [edi - 0x10], eax
        mov dword ptr [edi - 0xc], edx
    l_1000c08f:
        mov ecx, dword ptr [esi + 0x20]
        mov edx, dword ptr [esi + 0x2c]
        push ecx
        mov ecx, va_10039fdc
        mov ax, word ptr [ecx + ebx*0x8]
        pop ecx
        mov ebx, dword ptr [esp + 0x28]
        mov word ptr [edx + ecx*0x2], ax
        mov edx, dword ptr [esi + 0x20]
        mov eax, dword ptr [esp + 0x10]
        inc edx
        add ebx, 0x4
        dec eax
        mov dword ptr [esi + 0x20], edx
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x10], eax
        jnz l_1000bfb9
        mov dword ptr [esi + 0x18], edi
        pop ebp
    l_1000c0c6:
        pop edi
        pop esi
        pop ebx
        add esp, 0x14
        ret
    }
}

// Rumpf von 0x1000ccf0 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000ccf0(uint8_t*, uint8_t*, float*, float*, uint32_t, uint32_t, uint32_t*,
                                                uint32_t) {
    __asm {
        mov eax, va_100baadc
        mov eax, [eax]
        push ebx
        mov ebx, dword ptr [esp + 0xc]
        push esi
        mov ecx, dword ptr [eax + 0x54]
        mov eax, dword ptr [esp + 0xc]
        mov esi, dword ptr [esp + 0x14]
        push edi
        mov edx, dword ptr [ecx + 0x8]
        mov edi, dword ptr [esp + 0x28]
        push eax
        mov eax, va_100b9ffc
        mov dword ptr [eax], edx
        pop eax
        push ecx
        mov ecx, va_100b9fe0
        mov [ecx], eax
        pop ecx
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x2c]
        push eax
        mov eax, va_100b9fe4
        mov dword ptr [eax], ecx
        pop eax
        push eax
        mov eax, va_100b9fe8
        mov dword ptr [eax], esi
        pop eax
        mov edx, dword ptr [ebx + 0x64]
        push eax
        mov eax, va_100ba004
        mov dword ptr [eax], edi
        pop eax
        test eax, eax
        push eax
        mov eax, va_100b9fec
        mov dword ptr [eax], edx
        pop eax
        push ecx
        mov ecx, va_100ba000
        mov [ecx], eax
        pop ecx
        jbe l_1000cd64
        push ebp
        mov ebp, eax
    l_1000cd4a:
        mov eax, dword ptr [edi]
        lea ecx, [eax + 0x40]
        add eax, 0x34
        push ecx
        push eax
        push esi
        call dword ptr [va_10015db0]
        add esp, 0xc
        add edi, 0x4
        dec ebp
        jnz l_1000cd4a
        pop ebp
    l_1000cd64:
        lea edx, [esi + 0x30]
        push dword ptr [va_100b9ff0]
        push edx
        push esi
        call dword ptr [va_10015db0]
        mov edi, dword ptr [esp + 0x28]
        mov eax, va_100b9ffc
        mov eax, [eax]
        push eax
        mov eax, va_10039fd0
        mov dword ptr [eax], edi
        pop eax
        push dword ptr [va_10039fa8]
        mov ecx, dword ptr [eax]
        push dword ptr [va_10039fc0]
        add ecx, 0x148
        push esi
        push eax
        mov eax, va_100ba008
        mov dword ptr [eax], ecx
        pop eax
        call dword ptr [va_10015db0]
        mov edx, va_100b9fe8
        mov edx, dword ptr [edx]
        mov al, byte ptr [ebx + 0x2c]
        add esp, 0x18
        fld dword ptr [edx + 0x38]
        fchs
        fstp dword ptr [esp + 0x10]
        test al, 0x4
        jz l_1000ce48
        fld dword ptr [esp + 0x10]
        push eax
        mov eax, va_100baa84
        fcomp dword ptr [eax]
        pop eax
        xor esi, esi
        fnstsw ax
        test ah, 0x41
        jz l_1000cdda
        mov byte ptr [esp + 0x18], 0xff
        jmp l_1000cf06
    l_1000cdda:
        fld dword ptr [esp + 0x10]
        push eax
        mov eax, va_100baa88
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000cdf5
        mov byte ptr [esp + 0x18], 0x0
        jmp l_1000cf06
    l_1000cdf5:
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [esp + 0x10]
        push eax
        mov eax, va_100baae8
        fmul dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231cc
        fcom dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000ce32
        push eax
        mov eax, va_100231b4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        call dword ptr [va_10017504]
        mov byte ptr [esp + 0x18], al
        jmp l_1000cf06
    l_1000ce32:
        fstp st(0)
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
        call dword ptr [va_10017504]
        mov byte ptr [esp + 0x18], al
        jmp l_1000cf06
    l_1000ce48:
        fld dword ptr [esp + 0x10]
        fsub dword ptr [ebx + 0x78]
        push eax
        mov eax, va_100baa84
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000cf67
        fld dword ptr [esp + 0x10]
        push eax
        mov eax, va_100baa88
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000ce78
        mov byte ptr [esp + 0x18], 0x0
        jmp l_1000ceba
    l_1000ce78:
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [esp + 0x10]
        push eax
        mov eax, va_100baae8
        fmul dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231cc
        fcom dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000cea9
        push eax
        mov eax, va_100231b4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000ceb1
    l_1000cea9:
        fstp st(0)
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000ceb1:
        call dword ptr [va_10017504]
        mov byte ptr [esp + 0x18], al
    l_1000ceba:
        fld dword ptr [ebx + 0x78]
        fsub dword ptr [esp + 0x10]
        push eax
        mov eax, va_10028420
        fcom dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x1
        jz l_1000ced4
        fstp st(0)
        xor esi, esi
        jmp l_1000cf06
    l_1000ced4:
        push eax
        mov eax, va_100baa84
        fadd dword ptr [eax]
        pop eax
        mov esi, 0x1
        push eax
        mov eax, va_10028424
        fmul dword ptr [eax]
        pop eax
        fld dword ptr [edi + 0xc]
        push eax
        mov eax, va_100231bc
        fmul dword ptr [eax]
        pop eax
        fmulp st(1), st(0)
        push eax
        mov eax, va_100231b8
        fmul dword ptr [eax]
        pop eax
        call dword ptr [va_10017504]
        movsx eax, al
        shl eax, 0x18
        push ecx
        mov ecx, va_10039fcc
        mov [ecx], eax
        pop ecx
    l_1000cf06:
        mov ecx, dword ptr [esp + 0x18]
        mov edx, va_10039fb8
        mov edx, dword ptr [edx]
        mov eax, dword ptr [esp + 0x20]
        and ecx, 0xff
        shl ecx, 0x18
        inc edx
        push eax
        mov eax, va_10039fb4
        mov dword ptr [eax], ecx
        pop eax
        test eax, eax
        push eax
        mov eax, va_10039fb8
        mov dword ptr [eax], edx
        pop eax
        jnz l_1000cf4c
        test esi, esi
        push edi
        push ebx
        jz l_1000cf40
        call dword ptr [va_1000c930]
        add esp, 0x8
        pop edi
        pop esi
        pop ebx
        ret
    l_1000cf40:
        call dword ptr [va_1000c9b0]
        add esp, 0x8
        pop edi
        pop esi
        pop ebx
        ret
    l_1000cf4c:
        push eax
        push edi
        test esi, esi
        push ebx
        jz l_1000cf5f
        call dword ptr [va_1000c970]
        add esp, 0xc
        pop edi
        pop esi
        pop ebx
        ret
    l_1000cf5f:
        call dword ptr [va_1000ca10]
        add esp, 0xc
    l_1000cf67:
        pop edi
        pop esi
        pop ebx
        ret
    }
}

// Rumpf von 0x1000b970 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000b970(uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) {
    __asm {
        sub esp, 0x8
        mov eax, dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 0x18]
        push ebx
        push ebp
        mov edx, dword ptr [eax + 0x74]
        push esi
        push edi
        lea edi, [ecx*0x8 + 0x14]
        mov eax, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x10], edi
        mov dword ptr [esp + 0x28], 0x0
        mov esi, dword ptr [eax + 0x16c]
        mov eax, dword ptr [esp + 0x24]
        test eax, 0x80000000
        mov dword ptr [esp + 0x1c], esi
        jnz l_1000bb87
        mov edx, dword ptr [esp + 0x34]
        test edx, edx
        jz l_1000bab0
        mov eax, dword ptr [esp + 0x20]
        push 0x1
        push edx
        lea edx, [esp + 0x2c]
        push edx
        push ecx
        push eax
        call dword ptr [va_10001320]
        mov edi, eax
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x14
        cmp eax, 0x2
        jbe l_1000bd49
        push eax
        push esi
        call dword ptr [va_1000cff0]
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        jz l_1000bd49
        mov edx, dword ptr [esp + 0x24]
        xor ebp, ebp
        test edx, edx
        lea esi, [ebx + 0x14]
        jbe l_1000bcfe
        fld dword ptr [esp + 0x28]
    l_1000ba0b:
        mov eax, dword ptr [edi]
        fsub dword ptr [eax + 0x10]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esi + 0x18], ecx
        mov edx, dword ptr [eax + 0x18]
        mov dword ptr [esi + 0x1c], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esi + 0x10], ecx
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [eax + 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [eax + 0xc]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi + 0x4]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fst dword ptr [esi + 0x8]
        push eax
        mov eax, va_100231cc
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000ba81
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [esi + 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000ba87
    l_1000ba81:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000ba87:
        call dword ptr [va_10017504]
        fstp dword ptr [esi + 0xc]
        movsx edx, al
        shl edx, 0x18
        mov dword ptr [esi + 0x14], edx
        mov edx, dword ptr [esp + 0x24]
        add esi, 0x20
        inc ebp
        add edi, 0x8
        cmp ebp, edx
        jb l_1000ba0b
        jmp l_1000bd02
    l_1000bab0:
        push eax
        push esi
        call dword ptr [va_1000cff0]
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        jz l_1000bd49
        mov edx, dword ptr [esp + 0x24]
        xor ebp, ebp
        test edx, edx
        lea esi, [ebx + 0x14]
        jbe l_1000bcfe
        mov eax, dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x28]
        lea edi, [eax + 0x10]
    l_1000bae0:
        fsub dword ptr [edi]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edi]
        mov ecx, dword ptr [edi + 0x4]
        mov dword ptr [esi + 0x18], ecx
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [esi + 0x1c], edx
        mov eax, dword ptr [edi - 0xc]
        mov dword ptr [esi + 0x10], eax
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi - 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi - 0x4]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi + 0x4]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fstp dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [esi + 0x8]
        push eax
        mov eax, va_100231cc
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000bb58
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [esi + 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000bb5e
    l_1000bb58:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000bb5e:
        call dword ptr [va_10017504]
        movsx ecx, al
        mov eax, dword ptr [esp + 0x10]
        add esi, 0x20
        shl ecx, 0x18
        mov dword ptr [esi - 0xc], ecx
        mov edx, dword ptr [esp + 0x24]
        add edi, eax
        inc ebp
        cmp ebp, edx
        jb l_1000bae0
        jmp l_1000bd02
    l_1000bb87:
        mov edx, dword ptr [esp + 0x34]
        and eax, 0x7fffffff
        test edx, edx
        mov dword ptr [esp + 0x24], eax
        jz l_1000bc62
        mov eax, dword ptr [esp + 0x20]
        push 0x1
        push edx
        lea edx, [esp + 0x2c]
        push edx
        push ecx
        push eax
        call dword ptr [va_10001320]
        mov edi, eax
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x14
        cmp eax, 0x2
        jbe l_1000bd49
        push eax
        push esi
        call dword ptr [va_1000cff0]
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        jz l_1000bd49
        mov edx, dword ptr [esp + 0x24]
        xor esi, esi
        test edx, edx
        lea eax, [ebx + 0x14]
        jbe l_1000bcfe
        fld dword ptr [esp + 0x28]
        mov ebp, 0xff000000
    l_1000bbef:
        mov ecx, dword ptr [edi]
        add eax, 0x20
        inc esi
        add edi, 0x8
        fsub dword ptr [ecx + 0x10]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [ecx + 0x10]
        mov edx, dword ptr [ecx + 0x14]
        mov dword ptr [eax - 0x8], edx
        mov edx, dword ptr [ecx + 0x18]
        mov dword ptr [eax - 0x4], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax - 0x10], edx
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ecx + 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [eax - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ecx + 0xc]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [eax - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        mov dword ptr [eax - 0xc], ebp
        fstp dword ptr [eax - 0x18]
        fstp dword ptr [eax - 0x14]
        mov edx, dword ptr [esp + 0x24]
        cmp esi, edx
        jb l_1000bbef
        jmp l_1000bd02
    l_1000bc62:
        push eax
        push esi
        call dword ptr [va_1000cff0]
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        jz l_1000bd49
        mov edx, dword ptr [esp + 0x24]
        xor esi, esi
        test edx, edx
        lea eax, [ebx + 0x14]
        jbe l_1000bcfe
        mov ecx, dword ptr [esp + 0x20]
        mov ebp, 0xff000000
        fld dword ptr [esp + 0x28]
        add ecx, 0x10
    l_1000bc93:
        fsub dword ptr [ecx]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [ecx]
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x18], edx
        mov edx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x1c], edx
        mov edx, dword ptr [ecx - 0xc]
        mov dword ptr [eax + 0x10], edx
        add eax, 0x20
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ecx - 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [eax - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ecx - 0x4]
        add ecx, edi
        inc esi
        fmul st(0), st(1)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [eax - 0x1c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(1)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        mov dword ptr [eax - 0xc], ebp
        fstp dword ptr [eax - 0x18]
        fstp dword ptr [eax - 0x14]
        mov edx, dword ptr [esp + 0x24]
        cmp esi, edx
        jb l_1000bc93
        jmp l_1000bd02
    l_1000bcfe:
        fld dword ptr [esp + 0x28]
    l_1000bd02:
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], 0x0
        fild qword ptr [esp + 0x10]
        mov eax, va_100baadc
        mov eax, [eax]
        push ebx
        fdivr st(0), st(1)
        mov ecx, dword ptr [eax + 0x54]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esp + 0x30]
        push eax
        mov eax, va_100baa84
        fsub dword ptr [eax]
        pop eax
        fmul dword ptr [edx + 0x18]
        mov edx, dword ptr [esp + 0x20]
        push edx
        fstp dword ptr [ebx + 0x10]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [ebx + 0x8], ecx
        fstp st(0)
        mov dword ptr [ebx + 0xc], eax
        call dword ptr [va_1000d040]
        add esp, 0x8
    l_1000bd49:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    }
}

// Rumpf von 0x1000d4a0 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000d4a0(uint8_t* /*patch*/) {
    __asm {
        sub esp, 0x38
        push ebx
        push ebp
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        push esi
        mov esi, dword ptr [esp + 0x48]
        xor ebx, ebx
        push edi
        mov eax, dword ptr [esi + 0x48]
        push eax
        mov eax, va_100bb2da
        mov word ptr [eax], bx
        pop eax
        push eax
        mov eax, va_100bb3c0
        mov word ptr [eax], bx
        pop eax
        push eax
        mov eax, va_100bb3bc
        mov dword ptr [eax], esi
        pop eax
        mov ecx, dword ptr [esi + 0x28]
        mov dword ptr [esp + 0x34], eax
        push eax
        mov eax, va_100bb280
        mov dword ptr [eax], ecx
        pop eax
        fsub dword ptr [esi + 0x2c]
        push eax
        mov eax, va_100bb29c
        fstp dword ptr [eax]
        pop eax
        mov eax, dword ptr [esi + 0x1c]
        push eax
        mov eax, va_100bb2a4
        mov dword ptr [eax], 0x1
        pop eax
        shr eax, 0x1d
        push eax
        mov eax, va_100bb360
        mov dword ptr [eax], ebx
        pop eax
        push eax
        mov eax, va_100bb2dc
        mov dword ptr [eax], 0x4
        pop eax
        lea eax, [eax + eax*0x4]
        lea edx, [eax + eax*0x4]
        mov eax, va_100d2400
        mov eax, [eax]
        lea ecx, [eax + edx*0x8 + 0x1718]
        push eax
        mov eax, va_100bb284
        mov dword ptr [eax], ecx
        pop eax
        mov edx, dword ptr [eax + 0x14e0]
        add edx, dword ptr [esi + 0x8]
        push edx
        push 0x4
        call dword ptr [va_1000d0e0]
        push ecx
        mov ecx, va_100bb2da
        mov ax, [ecx]
        pop ecx
        push 0x1
        push 0x5
        push ebx
        push 0xc
        push 0x4
        push ecx
        mov ecx, va_100bb2d8
        mov [ecx], ax
        pop ecx
        call dword ptr [va_1000d3f0]
        push ebx
        push 0x5
        push 0x14
        push 0xc
        push ebx
        call dword ptr [va_1000d3f0]
        push ebx
        push 0x5
        push 0x18
        push 0xc
        push 0x14
        call dword ptr [va_1000d3f0]
        add esp, 0x44
        push ebx
        push 0x5
        push 0x4
        push 0xc
        push 0x18
        call dword ptr [va_1000d3f0]
        mov ecx, dword ptr [esi + 0x8]
        add ecx, 0x4
        push ecx
        push 0x4
        call dword ptr [va_1000d1a0]
        mov eax, va_100bb3f0
        mov eax, [eax]
        add esp, 0x1c
        push eax
        mov eax, va_100bb2da
        inc word ptr [eax]
        pop eax
        mov ecx, dword ptr [esi + 0x20]
        mov edx, dword ptr [eax + 0x13c]
        mov esi, dword ptr [esi + 0x1c]
        shl ecx, 0x5
        mov edi, dword ptr [edx + 0x2c]
        mov edx, dword ptr [eax + 0x144]
        and esi, 0x1fffffff
        add edi, ecx
        mov ecx, dword ptr [edx + 0x2c]
        mov dword ptr [esp + 0x38], edi
        mov eax, dword ptr [edi + 0x10]
        shl esi, 0x5
        add esi, ecx
        mov dword ptr [esp + 0x3c], esi
        cmp eax, ebx
        jnz l_1000d5de
        push 0x300
        push 0x100
        push edi
        call dword ptr [va_10009950]
        add esp, 0xc
        test eax, eax
        jz l_1000d95d
    l_1000d5de:
        cmp dword ptr [esi + 0x10], ebx
        jnz l_1000d5fe
        push 0x300
        push 0x100
        push esi
        call dword ptr [va_10009950]
        add esp, 0xc
        test eax, eax
        jz l_1000d95d
    l_1000d5fe:
        mov ebp, dword ptr [edi + 0x10]
        mov edi, dword ptr [esi + 0x10]
        push eax
        mov eax, va_100bb3c0
        cmp word ptr [eax], 0x0
        pop eax
        mov dword ptr [esp + 0x18], ebp
        mov eax, dword ptr [ebp + 0x20]
        mov ecx, dword ptr [ebp + 0x2c]
        mov ebx, dword ptr [ebp + 0x18]
        mov esi, dword ptr [edi + 0x18]
        lea edx, [ecx + eax*0x2]
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [edi + 0x20]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [edi + 0x2c]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x30], 0x0
        push eax
        mov eax, va_100ba010
        mov dword ptr [esp + 0x2c], eax
        pop eax
        lea eax, [edx + ecx*0x2]
        mov ecx, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x14], ecx
        jbe l_1000d95d
    l_1000d654:
        mov edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x28]
        push 0x1
        lea eax, [esp + 0x50]
        push edx
        push eax
        push 0x2
        push ecx
        push dword ptr [va_100ba140]
        mov dword ptr [esp + 0x64], 0x3
        call dword ptr [va_10001700]
        mov ecx, dword ptr [esp + 0x64]
        add esp, 0x18
        cmp ecx, 0x2
        mov dword ptr [esp + 0x1c], eax
        jbe l_1000d936
        mov edx, dword ptr [ebp + 0x10]
        mov eax, dword ptr [ebp + 0xc]
        add edx, ecx
        cmp edx, eax
        ja l_1000d6a8
        mov edx, dword ptr [ebp + 0x20]
        lea eax, [ecx + ecx*0x2]
        add eax, edx
        mov edx, dword ptr [ebp + 0x1c]
        cmp eax, edx
        jbe l_1000d6ea
    l_1000d6a8:
        mov ecx, dword ptr [esp + 0x38]
        push 0x300
        push 0x100
        push ecx
        call dword ptr [va_10009950]
        add esp, 0xc
        mov dword ptr [esp + 0x18], eax
        test eax, eax
        jz l_1000d95d
        mov edx, dword ptr [eax + 0x20]
        mov ecx, dword ptr [eax + 0x2c]
        mov ebx, dword ptr [eax + 0x18]
        mov eax, dword ptr [eax + 0x10]
        mov ebp, dword ptr [esp + 0x18]
        lea edx, [ecx + edx*0x2]
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x20], edx
        mov dword ptr [esp + 0x10], eax
    l_1000d6ea:
        mov edx, dword ptr [edi + 0x10]
        mov eax, dword ptr [edi + 0xc]
        add edx, ecx
        cmp edx, eax
        ja l_1000d705
        mov edx, dword ptr [edi + 0x20]
        lea eax, [ecx + ecx*0x2]
        add eax, edx
        mov edx, dword ptr [edi + 0x1c]
        cmp eax, edx
        jbe l_1000d741
    l_1000d705:
        mov ecx, dword ptr [esp + 0x3c]
        push 0x300
        push 0x100
        push ecx
        call dword ptr [va_10009950]
        mov edi, eax
        add esp, 0xc
        test edi, edi
        jz l_1000d95d
        mov edx, dword ptr [edi + 0x20]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [edi + 0x18]
        lea ecx, [eax + edx*0x2]
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x14], edx
    l_1000d741:
        test ecx, ecx
        mov dword ptr [esp + 0x2c], 0x0
        jbe l_1000d89c
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], eax
    l_1000d759:
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, va_1002847c
        mov edx, dword ptr [edx]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        mov ebp, dword ptr [ecx]
        fdiv dword ptr [ebp + 0x10]
        mov dword ptr [ebx + 0x10], edx
        mov eax, dword ptr [ebp + 0x14]
        mov dword ptr [ebx + 0x18], eax
        mov ecx, dword ptr [ebp + 0x18]
        mov dword ptr [ebx + 0x1c], ecx
        mov eax, dword ptr [esp + 0x18]
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ebp + 0x8]
        fmul st(0), st(1)
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fst dword ptr [ebx]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [ebp + 0xc]
        fmul st(0), st(2)
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fst dword ptr [esp + 0x40]
        fstp dword ptr [ebx + 0x4]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul st(0), st(2)
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fst dword ptr [esp + 0x44]
        fstp dword ptr [ebx + 0x8]
        fld st(1)
        fstp dword ptr [ebx + 0xc]
        mov edx, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x18]
        add ecx, edx
        mov dword ptr [eax + 0x18], ecx
        mov dword ptr [esi + 0x10], 0xffffffff
        fld dword ptr [ebx + 0x8]
        push eax
        mov eax, va_100231cc
        fcomp dword ptr [eax]
        pop eax
        mov al, byte ptr [ebp + 0x7]
        test al, al
        fnstsw ax
        jz l_1000d81b
        test ah, 0x41
        jnz l_1000d800
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ebx + 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000d806
    l_1000d800:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000d806:
        call dword ptr [va_10017504]
        mov dl, byte ptr [ebp + 0x7]
        or cl, 0xff
        sub cl, dl
        cmp cl, al
        jae l_1000d83c
        mov al, cl
        jmp l_1000d83c
    l_1000d81b:
        test ah, 0x41
        jnz l_1000d831
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [ebx + 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000d837
    l_1000d831:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000d837:
        call dword ptr [va_10017504]
    l_1000d83c:
        movsx eax, al
        shl eax, 0x18
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [ebx + 0x14], eax
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov dword ptr [esi + 0x18], eax
        mov ecx, dword ptr [ebp + 0x20]
        fstp dword ptr [esi]
        mov eax, dword ptr [esp + 0x44]
        mov ebp, dword ptr [esp + 0x1c]
        fstp dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x1c], ecx
        mov dword ptr [esi + 0x4], edx
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edi + 0x8]
        mov edx, dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0x2c]
        add edx, ecx
        add ebx, 0x20
        add esi, 0x20
        mov dword ptr [edi + 0x18], edx
        mov ecx, dword ptr [esp + 0x4c]
        inc eax
        add ebp, 0x8
        cmp eax, ecx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x1c], ebp
        jb l_1000d759
        mov ebp, dword ptr [esp + 0x18]
    l_1000d89c:
        mov eax, 0x1
        lea edx, [ecx - 0x1]
        cmp edx, eax
        jbe l_1000d90e
    l_1000d8a8:
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x10]
        mov word ptr [ecx], dx
        add edx, eax
        mov word ptr [ecx + 0x2], dx
        mov edx, dword ptr [esp + 0x10]
        add ecx, 0x6
        lea edx, [edx + eax*0x1 + 0x1]
        mov dword ptr [esp + 0x20], ecx
        mov word ptr [ecx - 0x2], dx
        mov edx, dword ptr [ebp + 0x20]
        mov ecx, dword ptr [esp + 0x24]
        add edx, 0x3
        mov dword ptr [ebp + 0x20], edx
        mov edx, dword ptr [esp + 0x14]
        mov word ptr [ecx], dx
        add edx, eax
        mov word ptr [ecx + 0x2], dx
        mov edx, dword ptr [esp + 0x14]
        add ecx, 0x6
        lea edx, [edx + eax*0x1 + 0x1]
        mov dword ptr [esp + 0x24], ecx
        mov word ptr [ecx - 0x2], dx
        mov edx, dword ptr [edi + 0x20]
        add edx, 0x3
        inc eax
        mov dword ptr [edi + 0x20], edx
        mov ecx, dword ptr [esp + 0x4c]
        lea edx, [ecx - 0x1]
        cmp eax, edx
        jb l_1000d8a8
    l_1000d90e:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [ebp + 0x10]
        add edx, ecx
        add eax, ecx
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [ebp + 0x10], eax
        mov eax, dword ptr [esp + 0x4c]
        mov ecx, dword ptr [edi + 0x10]
        add edx, eax
        add ecx, eax
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [edi + 0x10], ecx
    l_1000d936:
        mov ecx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x30]
        add ecx, 0x6
        add eax, 0x3
        mov dword ptr [esp + 0x28], ecx
        xor ecx, ecx
        push eax
        mov eax, va_100bb3c0
        mov cx, word ptr [eax]
        pop eax
        mov dword ptr [esp + 0x30], eax
        cmp eax, ecx
        jb l_1000d654
    l_1000d95d:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    }
}

// Rumpf von 0x1000b440 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_1000b440(uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                                float, float) {
    __asm {
        sub esp, 0x8
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0xc]
        push ebx
        push ebp
        lea eax, [ecx*0x8 + 0x14]
        push esi
        mov dword ptr [esp + 0xc], eax
        mov eax, dword ptr [edx + 0x74]
        push edi
        mov dword ptr [esp + 0x28], 0x0
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x24]
        test eax, 0x80000000
        mov esi, dword ptr [edx + 0x16c]
        mov dword ptr [esp + 0x1c], esi
        jnz l_1000b6f3
        mov edx, dword ptr [esp + 0x34]
        test edx, edx
        jz l_1000b5d7
        push 0x1
        lea eax, [esp + 0x28]
        push edx
        push eax
        push ecx
        mov ecx, dword ptr [esp + 0x30]
        push ecx
        call dword ptr [va_10001320]
        mov edi, eax
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x14
        cmp eax, 0x2
        jbe l_1000b959
        push eax
        push esi
        call dword ptr [va_1000cff0]
        add esp, 0x8
        mov dword ptr [esp + 0x34], eax
        test eax, eax
        jz l_1000b959
        lea ebx, [eax + 0x14]
        mov eax, dword ptr [esp + 0x24]
        xor ebp, ebp
        test eax, eax
        jbe l_1000b912
        lea esi, [ebx + 0x10]
        mov dword ptr [esp + 0x10], edi
    l_1000b4e0:
        mov edx, dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x28]
        mov edi, dword ptr [edx]
        fsub dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x28]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [edi + 0x10]
        fcomp dword ptr [esp + 0x38]
        fnstsw ax
        test ah, 0x1
        jz l_1000b513
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [esi], eax
        jmp l_1000b531
    l_1000b513:
        fld dword ptr [edi + 0x10]
        push eax
        mov eax, va_100badf4
        fsub dword ptr [eax]
        pop eax
        push ecx
        lea ecx, [edi + 0x4]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp]
        push esi
        push ecx
        call dword ptr [va_10015bf0]
        add esp, 0xc
    l_1000b531:
        mov edx, dword ptr [edi + 0x14]
        mov dword ptr [esi + 0x8], edx
        mov eax, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0xc], eax
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi + 0x8]
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ebx]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi + 0xc]
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0xc]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        fst dword ptr [esi - 0x8]
        push eax
        mov eax, va_100231cc
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000b599
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [esi - 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000b59f
    l_1000b599:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000b59f:
        call dword ptr [va_10017504]
        mov edx, dword ptr [esp + 0x20]
        add ebx, 0x20
        movsx ecx, al
        shl ecx, 0x18
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [esi - 0x4], edx
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x24]
        add esi, 0x20
        inc ebp
        add edx, 0x8
        cmp ebp, eax
        mov dword ptr [esp + 0x10], edx
        jb l_1000b4e0
        jmp l_1000b90e
    l_1000b5d7:
        push eax
        push esi
        call dword ptr [va_1000cff0]
        add esp, 0x8
        mov dword ptr [esp + 0x34], eax
        test eax, eax
        jz l_1000b959
        lea ebx, [eax + 0x14]
        mov eax, dword ptr [esp + 0x24]
        xor ebp, ebp
        test eax, eax
        jbe l_1000b912
        mov eax, dword ptr [esp + 0x20]
        lea esi, [ebx + 0x10]
        lea edi, [eax + 0x10]
    l_1000b608:
        fld dword ptr [esp + 0x28]
        fsub dword ptr [edi]
        fstp dword ptr [esp + 0x28]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edi]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [edi]
        fcomp dword ptr [esp + 0x38]
        fnstsw ax
        test ah, 0x1
        jz l_1000b632
        mov ecx, dword ptr [edi - 0xc]
        mov dword ptr [esi], ecx
        jmp l_1000b64f
    l_1000b632:
        fld dword ptr [edi]
        push eax
        mov eax, va_100baf74
        fsub dword ptr [eax]
        pop eax
        push ecx
        lea edx, [edi - 0xc]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp]
        push esi
        push edx
        call dword ptr [va_10015bf0]
        add esp, 0xc
    l_1000b64f:
        mov eax, dword ptr [edi + 0x4]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [esi + 0xc], ecx
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi - 0x8]
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ebx]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi - 0x4]
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0xc]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        mov dword ptr [esi - 0x4], edx
        fstp dword ptr [esi - 0x8]
        fld dword ptr [esi - 0x8]
        push eax
        mov eax, va_100231cc
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_1000b6c1
        push eax
        mov eax, va_100231b4
        fld dword ptr [eax]
        pop eax
        fsub dword ptr [esi - 0x8]
        push eax
        mov eax, va_100231d0
        fmul dword ptr [eax]
        pop eax
        jmp l_1000b6c7
    l_1000b6c1:
        push eax
        mov eax, va_100231b8
        fld dword ptr [eax]
        pop eax
    l_1000b6c7:
        call dword ptr [va_10017504]
        mov edx, dword ptr [esp + 0x10]
        add ebx, 0x20
        movsx eax, al
        shl eax, 0x18
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [esp + 0x24]
        add edi, edx
        add esi, 0x20
        inc ebp
        cmp ebp, eax
        jb l_1000b608
        jmp l_1000b90e
    l_1000b6f3:
        mov edx, dword ptr [esp + 0x34]
        and eax, 0x7fffffff
        test edx, edx
        mov dword ptr [esp + 0x24], eax
        jz l_1000b824
        mov eax, dword ptr [esp + 0x20]
        push 0x1
        push edx
        lea edx, [esp + 0x2c]
        push edx
        push ecx
        push eax
        call dword ptr [va_10001320]
        mov edi, eax
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x14
        cmp eax, 0x2
        jbe l_1000b959
        push eax
        push esi
        call dword ptr [va_1000cff0]
        add esp, 0x8
        mov dword ptr [esp + 0x34], eax
        test eax, eax
        jz l_1000b959
        lea ebx, [eax + 0x14]
        mov eax, dword ptr [esp + 0x24]
        xor ebp, ebp
        test eax, eax
        jbe l_1000b912
        lea esi, [ebx + 0x10]
        mov dword ptr [esp + 0x10], edi
    l_1000b75b:
        mov edi, dword ptr [edi]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x28]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [edi + 0x10]
        fcomp dword ptr [esp + 0x38]
        fnstsw ax
        test ah, 0x1
        jz l_1000b78a
        mov ecx, dword ptr [edi + 0x4]
        mov dword ptr [esi], ecx
        jmp l_1000b7a8
    l_1000b78a:
        fld dword ptr [edi + 0x10]
        push eax
        mov eax, va_100baf74
        fsub dword ptr [eax]
        pop eax
        push ecx
        lea edx, [edi + 0x4]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp]
        push esi
        push edx
        call dword ptr [va_10015bf0]
        add esp, 0xc
    l_1000b7a8:
        mov eax, dword ptr [edi + 0x14]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0xc], ecx
        add ebx, 0x20
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi + 0x8]
        add esi, 0x20
        inc ebp
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ebx - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi + 0xc]
        mov edi, dword ptr [esp + 0x10]
        add edi, 0x8
        fmul dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x10], edi
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x2c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        mov dword ptr [esi - 0x1c], 0xff000000
        mov dword ptr [esi - 0x24], edx
        fstp dword ptr [esi - 0x28]
        mov eax, dword ptr [esp + 0x24]
        cmp ebp, eax
        jb l_1000b75b
        jmp l_1000b90e
    l_1000b824:
        push eax
        push esi
        call dword ptr [va_1000cff0]
        add esp, 0x8
        mov dword ptr [esp + 0x34], eax
        test eax, eax
        jz l_1000b959
        lea ebx, [eax + 0x14]
        mov eax, dword ptr [esp + 0x24]
        xor ebp, ebp
        test eax, eax
        jbe l_1000b912
        mov eax, dword ptr [esp + 0x20]
        lea esi, [ebx + 0x10]
        lea edi, [eax + 0x10]
    l_1000b855:
        fld dword ptr [esp + 0x28]
        fsub dword ptr [edi]
        fstp dword ptr [esp + 0x28]
        push eax
        mov eax, va_100231c0
        fld dword ptr [eax]
        pop eax
        fdiv dword ptr [edi]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [edi]
        fcomp dword ptr [esp + 0x38]
        fnstsw ax
        test ah, 0x1
        jz l_1000b87f
        mov ecx, dword ptr [edi - 0xc]
        mov dword ptr [esi], ecx
        jmp l_1000b89c
    l_1000b87f:
        fld dword ptr [edi]
        push eax
        mov eax, va_100baf74
        fsub dword ptr [eax]
        pop eax
        push ecx
        lea edx, [edi - 0xc]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp]
        push esi
        push edx
        call dword ptr [va_10015bf0]
        add esp, 0xc
    l_1000b89c:
        mov eax, dword ptr [edi + 0x4]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [esi + 0xc], ecx
        add ebx, 0x20
        push eax
        mov eax, va_100baa94
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi - 0x8]
        add esi, 0x20
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baa9c
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ebx - 0x20]
        push eax
        mov eax, va_100baa98
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [edi - 0x4]
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baaa0
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esi - 0x2c]
        push eax
        mov eax, va_100baae8
        fld dword ptr [eax]
        pop eax
        fmul dword ptr [esp + 0x20]
        push eax
        mov eax, va_100baae4
        fsubr dword ptr [eax]
        pop eax
        mov dword ptr [esi - 0x24], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esi - 0x1c], 0xff000000
        add edi, edx
        fstp dword ptr [esi - 0x28]
        mov eax, dword ptr [esp + 0x24]
        inc ebp
        cmp ebp, eax
        jb l_1000b855
    l_1000b90e:
        mov esi, dword ptr [esp + 0x1c]
    l_1000b912:
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x14], 0x0
        fild qword ptr [esp + 0x10]
        mov eax, va_100baadc
        mov eax, [eax]
        fdivr dword ptr [esp + 0x28]
        mov ecx, dword ptr [eax + 0x54]
        mov eax, dword ptr [esp + 0x34]
        push eax
        push esi
        mov edx, dword ptr [ecx + 0x8]
        push eax
        mov eax, va_100baa84
        fsub dword ptr [eax]
        pop eax
        fmul dword ptr [edx + 0x18]
        mov edx, dword ptr [esp + 0x34]
        fstp dword ptr [eax + 0x10]
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x8], edx
        mov dword ptr [eax + 0xc], ecx
        call dword ptr [va_1000d040]
        add esp, 0x8
    l_1000b959:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    }
}

}  // namespace

// Opakes Dreieck (0x24 Byte) ohne Clipping in den Vertex-Batch des Materials [tri]: übersprungen, wenn Bit 0 von
// [tri+0x10] fehlt und die Normale (+4) nicht zum Punkt 0x100b9ff0 zeigt. Batch wie 0x1000cbb0 (Platz für 3
// Vertices und 3 Indizes, sonst node_acquire_vertex_batch_10009950, notfalls nach features_flush_opaque_10009eb0).
// Je Eckpunkt ein Cache-Eintrag bei 0x10039fd8 + i*8 (Stempel [0x10039fb8], Batch-Kennung [b+0x24], Index): bei
// Treffer nur der Index, sonst Vertex über 0x10015c30 transformiert und projiziert (Farbe aus 0x1000bd90, Specular
// [0x10039fb4]). Rechnung im x87 wie im Original, darum der Rumpf im naked Helfer. EAX beim RET wie im Original.
// FUNCTION: D3D 0x1000bec0
uint32_t __cdecl render_tri_batch_1000bec0(uint8_t* tri) {
    fill_va();
    return asm_1000bec0(tri);
}
D3D_HOOK(0x1000bec0, render_tri_batch_1000bec0, "83 ec 14 53 8b 5c 24 1c");

// Dreieck ohne Clipping als sortierter Eintrag: Sichtbarkeit wie 0x1000bec0, Platz für 3 Vertices über
// chunk_alloc_1000cff0([[0x100b9fe4]+0x16c]), Vertices über 0x10015c30 und 0x1000bd90 wie dort, Sortierwert
// [rec+0x10] = (Summe -z / 3 - [0x100baa84]) * [[0x100b9ffc]+0x18], dann bucket_insert_sorted_1000d040.
// Rumpf im naked Helfer (x87). EAX beim RET wie im Original.
// FUNCTION: D3D 0x1000c0d0
uint32_t __cdecl render_tri_sorted_1000c0d0(uint8_t* tri) {
    fill_va();
    return asm_1000c0d0(tri);
}
D3D_HOOK(0x1000c0d0, render_tri_sorted_1000c0d0, "83 ec 1c 53 8b 5c 24 24");

// Wie 0x1000c0d0, Farbe aber (0x1000bd90 & 0xffffff) | [0x10039fcc] (Alpha immer gesetzt). Rumpf im naked Helfer.
// FUNCTION: D3D 0x1000c260
uint32_t __cdecl render_tri_sorted_alpha_1000c260(uint8_t* tri) {
    fill_va();
    return asm_1000c260(tri);
}
D3D_HOOK(0x1000c260, render_tri_sorted_alpha_1000c260, "83 ec 1c 55 8b 6c 24 24");

// Opakes Dreieck mit Clipping: Sichtbarkeit wie 0x1000bec0, Clipping an planes über 0x10001b40, bei mehr als 2
// Vertices in den Vertex-Batch des Materials (Platz für n Vertices und n Indizes, sonst neuer Batch wie 0x1000bec0),
// je Vertex projiziert (Farbe [v+4], Specular [0x10039fb4], z auch zurück nach [v+0x10]), dazu ein Fächer aus n-2
// Dreiecken als 16-Bit-Indizes. Rumpf im naked Helfer (x87). EAX beim RET wie im Original.
// FUNCTION: D3D 0x1000c410
uint32_t __cdecl render_tri_clipped_batch_1000c410(uint8_t* tri, uint32_t planes) {
    fill_va();
    return asm_1000c410(tri, planes);
}
D3D_HOOK(0x1000c410, render_tri_clipped_batch_1000c410, "51 8b 4c 24 08 53 56 57");

// Dreieck mit Clipping als sortierter Eintrag: Clipping über 0x10001b40, n Vertices über chunk_alloc_1000cff0,
// je Vertex projiziert (Farbe [v+4], Specular [0x10039fb4]), Sortierwert (Summe -z / n - [0x100baa84]) *
// [[0x100b9ffc]+0x18] (Summe im x87-Register), dann bucket_insert_sorted_1000d040. Rumpf im naked Helfer.
// FUNCTION: D3D 0x1000c610
uint32_t __cdecl render_tri_clipped_sorted_1000c610(uint8_t* tri, uint32_t planes) {
    fill_va();
    return asm_1000c610(tri, planes);
}
D3D_HOOK(0x1000c610, render_tri_clipped_sorted_1000c610, "83 ec 0c 53 8b 5c 24 14");

// Wie 0x1000c610, Farbe aber ([v+4] & 0xffffff) | [0x10039fcc]. Rumpf im naked Helfer.
// FUNCTION: D3D 0x1000c790
uint32_t __cdecl render_tri_clipped_sorted_alpha_1000c790(uint8_t* tri, uint32_t planes) {
    fill_va();
    return asm_1000c790(tri, planes);
}
D3D_HOOK(0x1000c790, render_tri_clipped_sorted_alpha_1000c790, "83 ec 0c 53 8b 5c 24 14");

// Export SPPD_RenderNode(display, node, m, m2, planes, ?, lights, nlights): setzt die Globals des Knotens
// (0x100b9fe0 display, 0x100b9fe4 [[display+0x74]+8], 0x100b9fe8 m, 0x100b9fec [node+0x64], 0x100b9ffc
// [[0x100baadc]+0x54]+8 ...), transformiert die Lichter (+0x34 nach +0x40) und den Augpunkt (m+0x30 nach
// 0x100b9ff0) über 0x10015db0, rechnet aus -m[0xe] gegen [0x100baa84]/[0x100baa88] den Nebelwert (Specular-Alpha
// [0x10039fb4], ohne Flag 4 in [node+0x2c] auch Ausblendung über [node+0x78] mit Alpha [0x10039fcc]), zählt den
// Stempel [0x10039fb8] hoch und ruft je nach planes und Ausblendung 0x1000c930, 0x1000c970, 0x1000c9b0 oder
// 0x1000ca10. Rumpf im naked Helfer (x87, __ftol). EAX beim RET: Ergebnis des Aufrufs bzw. wie im Original.
// FUNCTION: D3D 0x1000ccf0
uint32_t __cdecl render_node_1000ccf0(uint8_t* display, uint8_t* node, float* m, float* m2, uint32_t planes,
                                      uint32_t p6, uint32_t* lights, uint32_t nlights) {
    fill_va();
    return asm_1000ccf0(display, node, m, m2, planes, p6, lights, nlights);
}
D3D_HOOK(0x1000ccf0, render_node_1000ccf0, "a1 dc aa 0b 10 53 8b 5c 24 0c");

// Export SPPD_RenderFVFPolygonAlpha(display, verts, n | 0x80000000, extra, key, ?, planes): n Vertices (Abstand
// extra*8 + 0x14) als sortierter Eintrag, mit planes vorher über 0x10001320 geclippt. Ohne Bit 31 Specular-Alpha
// aus z (wie 0x1000d970, __ftol), mit Bit 31 Specular 0xff000000. Sortierwert (Summe -z / n - [0x100baa84]) *
// [[[0x100baadc]+0x54]+8]+0x18], [rec+8] = key, dann bucket_insert_sorted_1000d040. Rumpf im naked Helfer.
// FUNCTION: D3D 0x1000b970
uint32_t __cdecl render_fvf_polygon_alpha_1000b970(uint8_t* display, uint8_t* verts, uint32_t n, uint32_t extra,
                                                   uint32_t key, uint32_t p6, uint32_t planes) {
    fill_va();
    return asm_1000b970(display, verts, n, extra, key, p6, planes);
}
D3D_HOOK(0x1000b970, render_fvf_polygon_alpha_1000b970, "83 ec 08 8b 44 24 0c");

// Export SPPD_RenderFVFPolygonNearBlend(display, verts, n | 0x80000000, extra, key, ?, planes, near, scale): wie
// 0x1000b970, die Farbe aber für z >= near über 0x10015bf0 mit (z - [0x100badf4] bzw. [0x100baf74]) * scale
// gemischt; Summe -z hier über den Stapel (float). Rumpf im naked Helfer.
// FUNCTION: D3D 0x1000b440
uint32_t __cdecl render_fvf_polygon_near_blend_1000b440(uint8_t* display, uint8_t* verts, uint32_t n, uint32_t extra,
                                                        uint32_t key, uint32_t p6, uint32_t planes, float near_z,
                                                        float scale) {
    fill_va();
    return asm_1000b440(display, verts, n, extra, key, p6, planes, near_z, scale);
}
D3D_HOOK(0x1000b440, render_fvf_polygon_near_blend_1000b440, "83 ec 08 8b 4c 24 18");

namespace {

// Unterteilt die Kante (b .. c) rekursiv mit eigenem Stapel aus 20-Byte-Rahmen {a, b, c, d, n}: Rahmen 0 =
// {a, c, b, [[tbl] + b*0x1c + 0x1470] + [[0x100bb3bc]+8], n}. Hat der Eintrag d in [[tbl]+0x1dcc] (16 Byte) Bit 7
// und ist n > 1, wird die Mitte (a + b) >> 1 als neuer Rahmen gelegt; sonst emit(c, d), sofern c weder
// [0x100ba9f0] noch [0x100bb2dc] ist, mit Strip-Buchführung wie 0x1000d3f0. Läuft label für label wie das Original.
int record_fill_subdivide(uint32_t& tblg, uint32_t(__cdecl* emit)(int, int), int a1, int a2, int a3, int a4) {
    struct Frame {
        int a, b, c, d, n;
    };
    Frame st[500];  // 0x2710 Byte wie im Original, ohne Grenzprüfung
    uint8_t* tbl = ptr8(tblg);
    uint8_t* flags = at<uint8_t*>(tbl, 0x1dcc);
    int base = at<int>(ptr8(g_100bb3bc()), 8);
    Frame* cur = &st[0];
    Frame* next = &st[1];
    uint32_t flag = 0;
    int v = 0, n = 0, mid = 0;
    uint16_t k = 0;
    st[0].a = a1;
    st[0].b = a3;
    st[0].c = a2;
    st[0].d = at<int>(tbl, a2 * 0x1c + 0x1470) + base;
    st[0].n = a4;
l_d291:
    flag = flags[static_cast<uint32_t>(cur->d) * 16 + 8] & 0x80;
    if (flag == 0) goto l_d2fc;
l_d2a6:
    if (cur->n <= 1) goto l_d2fc;
    next->a = cur->a;
    next->b = cur->c;
    mid = (cur->b + cur->a) >> 1;
    next->c = mid;
    next->n = cur->n - 1;
    cur = next;
    ++next;
    cur->d = at<int>(tbl, mid * 0x1c + 0x1470) + base;
    flag = flags[static_cast<uint32_t>(cur->d) * 16 + 8] & 0x80;
    if (flag != 0) goto l_d2a6;
    goto l_d38d;
l_d2fc:
    if (flag == 0) goto l_d38d;
    v = cur->c;
    if (g_100ba9f0() != static_cast<uint32_t>(v) && g_100bb2dc() != static_cast<uint32_t>(v)) {
        emit(v, cur->d);
        n = cur->n;
        if ((static_cast<uint32_t>(n) + g_100bb360()) & 1) {
            g_100ba9f0() = g_100bb2dc();
            g_100ba9f8() = g_100bb2d8();
            g_100bb2a4() ^= 1;
        }
        k = g_100bb2da();
        tbl = ptr8(tblg);
        g_100bb2d8() = k;
        g_100bb2dc() = static_cast<uint32_t>(v);
        g_100bb360() = static_cast<uint32_t>(n);
        g_100bb2da() = static_cast<uint16_t>(k + 1);
    }
    if (cur->n > 1) goto l_d3a5;
l_d38d:
    --next;
    if (next == &st[0]) return 0;
    cur = next - 1;
    flag = 1;
    goto l_d2fc;
l_d3a5:
    mid = (cur->b + cur->a) >> 1;
    cur->a = cur->c;
    base = at<int>(ptr8(g_100bb3bc()), 8);
    cur->n = cur->n - 1;
    cur->c = mid;
    cur->d = at<int>(tbl, mid * 0x1c + 0x1470) + base;
    goto l_d291;
}

}  // namespace

// Rekursive Kantenunterteilung des Terrains mit der Tabelle [0x100d2400] und record_fill_add_indices_1000d1a0
// (Rahmen siehe record_fill_subdivide). EAX beim RET im Original eine tote Stapeladresse, hier 0.
// FUNCTION: D3D 0x1000d220
int __cdecl record_fill_subdivide_1000d220(int a, int b, int c, int n) {
    return record_fill_subdivide(g_100d2400(), record_fill_add_indices_1000d1a0(), a, b, c, n);
}
D3D_HOOK(0x1000d220, record_fill_subdivide_1000d220, "b8 14 27 00 00 e8 b6 a3 00 00");

// Wie 0x1000d220 mit der Tabelle [0x100bb3dc] und 0x1000db70.
// FUNCTION: D3D 0x1000dfb0
int __cdecl record_fill_subdivide_dual_1000dfb0(int a, int b, int c, int n) {
    return record_fill_subdivide(g_100bb3dc(), &record_fill_add_indices_dual_1000db70, a, b, c, n);
}
D3D_HOOK(0x1000dfb0, record_fill_subdivide_dual_1000dfb0, "b8 14 27 00 00 e8 26 96 00 00");

// Schreibt Vertex a/b (Quelle wie 0x1000d0e0: [0x100bb3d8] + a*0x1c, [0x100bb2d0] + b*0x10, UV [0x100bb284] + a*8)
// projiziert an Stelle [0x100bb2da] beider Batches [0x100ba9f4] und [0x100bb2a0] (0x100baa78 zeigt danach auf den
// zweiten): erster mit UV aus der Quelle plus [0x100bb280]/[0x100bb29c] und Farbe [0x1002847c], zweiter mit UV aus
// 0x100bb284 und Farbe -1; Specular-Alpha beider aus z (z > [0x100231cc]: (1 - z) * [0x100231d0], sonst
// [0x100231b8], über __ftol; bei Byte 9 != 0 höchstens 0xff - Byte 9). Rumpf im naked Helfer (x87-Werte bleiben über
// __ftol im Register). EAX beim RET: Alpha << 24.
// FUNCTION: D3D 0x1000d970
uint32_t __cdecl record_fill_dual_1000d970(int a, int b) {
    fill_va();
    return asm_1000d970(a, b);
}
D3D_HOOK(0x1000d970, record_fill_dual_1000d970, "83 ec 0c 8b 54 24 10");

// Terrainfeld patch in zwei Batches (Einträge [[0x100bb3f0]+0x13c]+0x2c + [patch+0x20]*32 und
// [[0x100bb3f0]+0x144]+0x2c + ([patch+0x1c] & 0x1fffffff)*32, je Platz für 0x22 Vertices und 0x60 Indizes, sonst
// node_acquire_vertex_batch_10009950(e, 0x100, 0x300)): setzt die Strip-Globals, Mittelpunkt 4 über 0x1000d970,
// vier Kanten über 0x1000df00, Abschluss über 0x1000db70, dann Füllstände beider Batches um [0x100bb3c0] Indizes
// und [0x100bb2da] Vertices weiter. EAX beim RET: 0 ohne Batch, sonst [0x100bb3ec].
// FUNCTION: D3D 0x1000dc80
uint32_t __cdecl terrain_fill_patch_dual_1000dc80(uint8_t* patch) {
    float one = g_float_one_100231b4();
    g_100bb2da() = 0;
    g_100bb3c0() = 0;
    g_100bb3bc() = u32(patch);
    reinterpret_cast<uint32_t&>(g_100bb280()) = at<uint32_t>(patch, 0x28);
    uint32_t tbl = g_100bb3dc();
    g_100bb29c() = one - at<float>(patch, 0x2c);
    g_100bb2a4() = 1;
    g_100bb284() = ptr8(tbl + (at<uint32_t>(patch, 0x1c) >> 29) * 200 + 0x1718);
    uint8_t* r = ptr8(g_100bb3f0());
    uint8_t* e1 = at<uint8_t*>(at<uint8_t*>(r, 0x13c), 0x2c) + (at<uint32_t>(patch, 0x20) << 5);
    uint8_t* e2 = at<uint8_t*>(at<uint8_t*>(r, 0x144), 0x2c) + ((at<uint32_t>(patch, 0x1c) & 0x1fffffff) << 5);
    auto batch_ok = [](uint8_t* e) {
        uint8_t* b = at<uint8_t*>(e, 0x10);
        if (b && at<uint32_t>(b, 0xc) >= at<uint32_t>(b, 0x10) + 0x22 &&
            at<uint32_t>(b, 0x1c) >= at<uint32_t>(b, 0x20) + 0x60)
            return true;
        return node_acquire_vertex_batch_10009950()(e, 0x100, 0x300) != nullptr;
    };
    if (!batch_ok(e1) || !batch_ok(e2)) return 0;
    uint8_t* b1 = at<uint8_t*>(e1, 0x10);
    g_100bb374() = u32(b1);
    uint8_t* b2 = at<uint8_t*>(e2, 0x10);
    g_100bb3ec() = u32(b2);
    g_100ba9f4() = at<uint32_t>(b1, 0x18);
    g_100bb2a0() = at<uint32_t>(b2, 0x18);
    g_100bb2a8() = at<uint32_t>(b1, 0x2c) + at<uint32_t>(b1, 0x20) * 2;
    g_100bb360() = 0;
    g_100bb2ac() = at<uint32_t>(b2, 0x2c) + at<uint32_t>(b2, 0x20) * 2;
    g_100bb2b8() = at<uint32_t>(b1, 0x10);
    g_100bb2dc() = 4;
    g_100bb2d4() = at<uint32_t>(b2, 0x10);
    record_fill_dual_1000d970(4, at<int>(ptr8(g_100bb3dc()), 0x14e0) + at<int>(ptr8(g_100bb3bc()), 8));
    g_100bb2d8() = g_100bb2da();
    record_fill_strip_dual_1000df00(4, 0xc, 0, 5, 1);
    record_fill_strip_dual_1000df00(0, 0xc, 0x14, 5, 0);
    record_fill_strip_dual_1000df00(0x14, 0xc, 0x18, 5, 0);
    record_fill_strip_dual_1000df00(0x18, 0xc, 4, 5, 0);
    record_fill_add_indices_dual_1000db70(4, at<int>(patch, 8) + 4);
    g_100bb2da() = static_cast<uint16_t>(g_100bb2da() + 1);
    auto advance = [](uint8_t* b) {
        at<uint32_t>(b, 0x20) += g_100bb3c0();
        at<uint32_t>(b, 0x10) += g_100bb2da();
        at<uint32_t>(b, 0x18) += static_cast<uint32_t>(g_100bb2da()) << 5;
    };
    advance(ptr8(g_100bb374()));
    advance(ptr8(g_100bb3ec()));
    return g_100bb3ec();
}
D3D_HOOK(0x1000dc80, terrain_fill_patch_dual_1000dc80, "d9 05 b4 31 02 10 53 56");

// Terrainfeld mit Clipping: Strip-Globals wie 0x1000dc80, Mittelpunkt über record_fill_1000d0e0, Kanten über
// 0x1000d3f0, Abschluss über record_fill_add_indices_1000d1a0; dann je drei Indizes ab 0x100ba010 (Anzahl
// [0x100bb3c0]) ein Dreieck über clip_indexed_polygon_10001700 (Records 0x100ba140, planes [patch+0x48]) geclippt
// und in beide Batches geschrieben (Fächer aus 16-Bit-Indizes, Alpha wie 0x1000d970). Rumpf im naked Helfer.
// FUNCTION: D3D 0x1000d4a0
uint32_t __cdecl terrain_fill_patch_clipped_1000d4a0(uint8_t* patch) {
    fill_va();
    return asm_1000d4a0(patch);
}
D3D_HOOK(0x1000d4a0, terrain_fill_patch_clipped_1000d4a0, "83 ec 38 53 55 d9 05 b4 31 02 10");
