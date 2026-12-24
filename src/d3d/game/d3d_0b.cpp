// Nachbauten aus D3D.dll, 0x1000b000 bis 0x1000dfff (Welle D3), Beleg ghidra/dump.py --modul D3D <adresse>.
#include <cstdint>

#include "../hook.h"

// Original code in the player's exe (RST-4031).
namespace {
template <class... A>
auto render_tri_batch_1000bec0(A... a) {
    return d3d::orig<uint32_t __cdecl(uint8_t* tri)>(0x1000bec0)(a...);
}
template <class... A>
auto render_tri_sorted_1000c0d0(A... a) {
    return d3d::orig<uint32_t __cdecl(uint8_t* tri)>(0x1000c0d0)(a...);
}
template <class... A>
auto render_tri_sorted_alpha_1000c260(A... a) {
    return d3d::orig<uint32_t __cdecl(uint8_t* tri)>(0x1000c260)(a...);
}
template <class... A>
auto render_tri_clipped_batch_1000c410(A... a) {
    return d3d::orig<uint32_t __cdecl(uint8_t* tri, uint32_t planes)>(0x1000c410)(a...);
}
template <class... A>
auto render_tri_clipped_sorted_1000c610(A... a) {
    return d3d::orig<uint32_t __cdecl(uint8_t* tri, uint32_t planes)>(0x1000c610)(a...);
}
template <class... A>
auto render_tri_clipped_sorted_alpha_1000c790(A... a) {
    return d3d::orig<uint32_t __cdecl(uint8_t* tri, uint32_t planes)>(0x1000c790)(a...);
}
template <class... A>
auto record_fill_dual_1000d970(A... a) {
    return d3d::orig<uint32_t __cdecl(int a, int b)>(0x1000d970)(a...);
}
}  // namespace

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

}  // namespace

// Nachbauten weiter unten in dieser Datei, von den Exporten oben direkt gerufen.
int __cdecl record_fill_subdivide_1000d220(int a, int b, int c, int n);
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

void fill_va() {
    if (g_va_ready) return;
    g_va_ready = true;
}

}  // namespace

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
