// Nachbauten aus D3D.dll, 0x1000e000 bis 0x10011fff (Welle D3), Beleg ghidra/dump.py --modul D3D <adresse>.
// Methoden mit this in ECX (thiscall im Original) als __fastcall mit ungenutztem zweitem Parameter (EDX):
// der Aufgerufene räumt die Stapelargumente ab wie beim RET n des Originals.
#include <cstdint>
#include <cstring>

#include "../hook.h"

namespace {

template <class T = uint32_t>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
uint32_t u(const void* p) { return reinterpret_cast<uint32_t>(p); }
uint32_t* up(uint32_t a) { return reinterpret_cast<uint32_t*>(a); }
uint8_t* bp(uint32_t a) { return reinterpret_cast<uint8_t*>(a); }

// Originalfunktionen (Namen wie in src/d3d vorhanden, sonst fn_ADR).
auto terrain_set_ambient_colour_1000e8d0() { return d3d::orig<uint32_t __cdecl(uint32_t)>(0x1000e8d0); }
auto sppd_return_success_10003800() { return d3d::orig<int __cdecl(uint8_t*, int)>(0x10003800); }
auto owner_slot_release_com_10010e40() { return d3d::orig<int __cdecl(uint8_t*, int)>(0x10010e40); }
auto slot_groups_release_all_10011160() { return d3d::orig<int __cdecl(uint8_t*)>(0x10011160); }
auto path_slashes_to_backslashes_100117b0() { return d3d::orig<void __cdecl(char*)>(0x100117b0); }
auto list_init_10015e50() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015e50); }
auto list_free_all_10015e70() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015e70); }
auto list_next_10015ea0() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t*)>(0x10015ea0); }
auto list_first_10015fd0() { return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0); }
auto heap_free_10016620() { return d3d::orig<int __cdecl(uint32_t)>(0x10016620); }
auto heap_realloc_100166d0() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x100166d0); }
auto vec3_transform_affine_10015c30() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015c30);
}
// Noch nicht nachgebaut, Signatur aus PUSH/ADD ESP der Aufrufer.
auto fn_1000fd10() {
    return d3d::orig<int __cdecl(uint8_t*, int, uint32_t, int*, uint32_t*, int*)>(0x1000fd10);
}
auto fn_10010c00() { return d3d::orig<int __cdecl(uint8_t*, int, int, uint32_t, int)>(0x10010c00); }
// thiscall mit drei Stapelargumenten (Aufrufer räumt nicht ab), hier als __fastcall mit Dummy-EDX.
auto fn_10011950() {
    return d3d::orig<int __fastcall(uint8_t*, void*, int, const char*, const char*)>(0x10011950);
}
auto patch_emit_100128b0() { return d3d::orig<int __cdecl(uint32_t, uint8_t*, float*, uint32_t, uint32_t)>(0x100128b0); }
auto node_list_update_10013490() { return d3d::orig<int __cdecl(uint8_t*, uint32_t, uint32_t)>(0x10013490); }
auto terrain_init_cells_10013ee0() { return d3d::orig<int __cdecl(uint8_t*)>(0x10013ee0); }
auto mem_free_10016450() { return d3d::orig<int __cdecl(uint32_t)>(0x10016450); }
auto fn_100171d0() { return d3d::orig<int __cdecl(uint8_t*)>(0x100171d0); }
auto fn_10017aee() { return d3d::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x10017aee); }
auto fn_10017b7f() { return d3d::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x10017b7f); }
auto fn_10017f8d() { return d3d::orig<int __cdecl(uint8_t*)>(0x10017f8d); }
auto fn_10018066() { return d3d::orig<int __cdecl(int)>(0x10018066); }
auto fn_1001808e() { return d3d::orig<int __cdecl(int)>(0x1001808e); }
auto fn_100180b6() { return d3d::orig<uint32_t __cdecl(void*, uint32_t, uint32_t, uint8_t*)>(0x100180b6); }
auto fn_1001834e() { return d3d::orig<int __cdecl(uint8_t*)>(0x1001834e); }
auto fn_100183c4() { return d3d::orig<uint8_t* __cdecl(const char*, const char*)>(0x100183c4); }
auto fn_100183e5() { return d3d::orig<void __cdecl(void*)>(0x100183e5); }
auto fn_100183f0() { return d3d::orig<int __cdecl(char*, int)>(0x100183f0); }
auto fn_10022ad0() { return d3d::orig<int __cdecl(char*)>(0x10022ad0); }

const char* g_str_10028400() { return &d3d::global<char>(0x10028400); }
const char* g_str_100285ac() { return &d3d::global<char>(0x100285ac); }
const char* g_str_100285b0() { return &d3d::global<char>(0x100285b0); }
const float* g_matrix_100ba9b0() { return &d3d::global<float>(0x100ba9b0); }
uint32_t& g_100bb2e4() { return d3d::global<uint32_t>(0x100bb2e4); }
char* g_l4_path_100bba70() { return &d3d::global<char>(0x100bba70); }
char* g_path_100bbb74() { return &d3d::global<char>(0x100bbb74); }

// strcpy wie REPNE SCASB + REP MOVSD/MOVSB: Länge samt Nullbyte.
void copy_str(char* dst, const char* src) { std::memcpy(dst, src, std::strlen(src) + 1); }

// Inline-getc des MSVC-CRT: --_cnt, bei < 0 _filbuf (0x10017f8d), sonst *_ptr++ (FILE: +0 _ptr, +4 _cnt).
int file_getc(uint8_t* f) {
    if (--at<int32_t>(f, 4) < 0) return fn_10017f8d()(f);
    uint8_t*& p = at<uint8_t*>(f, 0);
    return *p++;
}

}  // namespace

// Objekt der Texturpfade (obj+0x8028 der Texturtabelle): +0, +4 aus dem Konstruktor, +8 Ergebnispfad (0x104),
// +0x10c L4-Pfad (SPPD_SetL4Path), +0x210 zweiter Pfad, +0x314 Puffer 0x104, ab +0x418 256 Listenköpfe je 8 Byte.

// fn_100183f0(this+0x314, 0x104), Rückgabe deren Ergebnis (EAX beim RET).
// FUNCTION: D3D 0x10011930
int __fastcall tex_paths_fill_314_10011930(uint8_t* self) {
    return fn_100183f0()(reinterpret_cast<char*>(self + 0x314), 0x104);
}
D3D_HOOK(0x10011930, tex_paths_fill_314_10011930, "81 c1 14 03 00 00");

// Pfad zu name im Verzeichnis +0x10c ohne Zusatz nach this+8 bauen (0x10011950), gibt this+8 zurück.
// FUNCTION: D3D 0x10011e40
char* __fastcall tex_paths_build_l4_10011e40(uint8_t* self, void*, int name) {
    fn_10011950()(self, nullptr, name, reinterpret_cast<const char*>(self + 0x10c), nullptr);
    return reinterpret_cast<char*>(self + 8);
}
D3D_HOOK(0x10011e40, tex_paths_build_l4_10011e40, "56 8b f1 8b 4c 24 08");

// Wie 0x10011e40 mit Verzeichnis +0x210 und Zusatz 0x10028400.
// FUNCTION: D3D 0x10011e60
char* __fastcall tex_paths_build_alt_10011e60(uint8_t* self, void*, int name) {
    fn_10011950()(self, nullptr, name, reinterpret_cast<const char*>(self + 0x210), g_str_10028400());
    return reinterpret_cast<char*>(self + 8);
}
D3D_HOOK(0x10011e60, tex_paths_build_alt_10011e60, "56 8b f1 8b 4c 24 08");

// Alle 256 Listen ab +0x418 freigeben, die vier Strings leeren. EAX beim RET: letztes list_free_all mit AL = 0.
// FUNCTION: D3D 0x100116d0
int __fastcall tex_paths_clear_100116d0(uint8_t* self) {
    int r = 0;
    uint8_t* head = self + 0x418;
    for (int i = 0x100; i != 0; --i) {
        r = list_free_all_10015e70()(reinterpret_cast<uint32_t*>(head));
        head += 8;
    }
    self[8] = 0;
    self[0x10c] = 0;
    self[0x210] = 0;
    self[0x314] = 0;
    return static_cast<int>(static_cast<uint32_t>(r) & 0xffffff00u);
}
D3D_HOOK(0x100116d0, tex_paths_clear_100116d0, "53 56 57 8b f9 bb 00 01 00 00");

// Konstruktor: Listen initialisieren, +0x210 aus 0x100bbb74, +0x10c aus 0x100bba70, +4 = b, +0x314 füllen
// (0x10011930), +0 = a. Gibt this zurück.
// FUNCTION: D3D 0x10011710
uint8_t* __fastcall tex_paths_construct_10011710(uint8_t* self, void*, uint32_t a, uint32_t b) {
    uint8_t* head = self + 0x418;
    for (int i = 0x100; i != 0; --i) {
        list_init_10015e50()(reinterpret_cast<uint32_t*>(head));
        head += 8;
    }
    self[8] = 0;
    copy_str(reinterpret_cast<char*>(self + 0x210), g_path_100bbb74());
    copy_str(reinterpret_cast<char*>(self + 0x10c), g_l4_path_100bba70());
    self[0x314] = 0;
    at(self, 4) = b;
    tex_paths_fill_314_10011930(self);
    at(self, 0) = a;
    return self;
}
D3D_HOOK(0x10011710, tex_paths_construct_10011710, "53 55 8b d9 56 57");

// Verzeichnis aus src (Kopie, 0x10022ad0, '/' -> '\', Laufwerk und Verzeichnis per 0x10017b7f, neu
// zusammengesetzt per 0x10017aee) nach dst, mit '\' am Ende. Liest dst[len-1] auch bei leerem dst wie das
// Original. EAX beim RET: 0.
// FUNCTION: D3D 0x10011810
int __cdecl tex_path_dir_of_10011810(const char* src, char* dst) {
    char path[0x104];
    char dir[0x104];
    char drive[0x104];
    copy_str(path, src);
    fn_10022ad0()(path);
    path_slashes_to_backslashes_100117b0()(path);
    fn_10017b7f()(path, drive, dir, nullptr, nullptr);
    fn_10017aee()(dst, drive, dir, nullptr, nullptr);
    const uint32_t len = static_cast<uint32_t>(std::strlen(dst));
    const char last = *(dst + static_cast<int32_t>(len) - 1);
    if (last != '/' && last != '\\') {
        dst[len] = '\\';
        dst[len + 1] = 0;
    }
    return 0;
}
D3D_HOOK(0x10011810, tex_path_dir_of_10011810, "81 ec 10 03 00 00");

// SPPD_SetL4Path-Rumpf: Verzeichnis von path nach this+0x10c (0x10011810), Kopie nach 0x100bba70. EAX beim RET: 0.
// FUNCTION: D3D 0x100118f0
int __fastcall tex_paths_set_l4_100118f0(uint8_t* self, void*, const char* path) {
    char* l4 = reinterpret_cast<char*>(self + 0x10c);
    tex_path_dir_of_10011810(path, l4);
    copy_str(g_l4_path_100bba70(), l4);
    return 0;
}
D3D_HOOK(0x100118f0, tex_paths_set_l4_100118f0, "8b 44 24 04 56 57");

// Texturtabelle obj+0x8018 (12 Byte je Eintrag) auf obj+0x8010 + max(n, 0x100) Einträge vergrößern (Heap-realloc,
// bei 0 bleibt der alte Block). Immer -1.
// FUNCTION: D3D 0x10011400
int __cdecl texture_table_grow_10011400(uint8_t* obj, uint32_t n) {
    if (obj) {
        if (n < 0x100) n = 0x100;
        const uint32_t p = heap_realloc_100166d0()(at(obj, 0x8018), (at(obj, 0x8010) + n) * 12);
        if (p) at(obj, 0x8018) = p;
    }
    return -1;
}
D3D_HOOK(0x10011400, texture_table_grow_10011400, "56 8b 74 24 08 85 f6");

// Texturtabelle freigeben: Pfadobjekt +0x8028 leeren (0x100116d0) und löschen (0x100183e5), Gruppen freigeben,
// Liste +0x8008 neu, Zähler auf 0, Tabelle +0x8018 und obj selbst freigeben. EAX beim RET: letztes heap_free,
// ohne obj der Eingangswert (hier 0).
// FUNCTION: D3D 0x10011390
int __cdecl texture_table_free_10011390(uint8_t* obj) {
    if (!obj) return 0;
    const uint32_t paths = at(obj, 0x8028);
    if (paths) {
        tex_paths_clear_100116d0(bp(paths));
        fn_100183e5()(bp(paths));
    }
    slot_groups_release_all_10011160()(obj);
    list_init_10015e50()(reinterpret_cast<uint32_t*>(obj + 0x8008));
    const uint32_t table = at(obj, 0x8018);
    at(obj, 0x8014) = 0;
    at(obj, 0x8010) = 0;
    at(obj, 0x801c) = 0;
    at(obj, 0x8024) = 0;
    at(obj, 0x8020) = 0;
    heap_free_10016620()(table);
    return heap_free_10016620()(u(obj));
}
D3D_HOOK(0x10011390, texture_table_free_10011390, "53 56 8b 74 24 0c");

// PNM-Kopf (Magie "P6"/"P7", Kommentare ab '#'): ein Zeichen lesen; ein Kommentar wird bis Zeilenende
// übersprungen und das Zeilenende geliefert. 0 bei Dateiende (-1), sonst 1.
// FUNCTION: D3D 0x1000ec50
int __cdecl pnm_read_char_1000ec50(uint8_t* f, char* out) {
    int c = file_getc(f);
    if (c == -1) return 0;
    if (static_cast<char>(c) == '#') {
        do {
            c = file_getc(f);
            if (c == -1) return 0;
        } while (static_cast<char>(c) != '\n' && static_cast<char>(c) != '\r');
    }
    *out = static_cast<char>(c);
    return 1;
}
D3D_HOOK(0x1000ec50, pnm_read_char_1000ec50, "56 8b 74 24 08 8b 46 04");

// Dezimalzahl lesen: Leerraum (0x1001808e) überspringen, Ziffern (0x10018066) sammeln; das erste
// Nicht-Ziffernzeichen beendet sie. 1 und *out bei Erfolg, 0 bei Dateiende oder ohne Ziffer.
// FUNCTION: D3D 0x1000ecc0
int __cdecl pnm_read_int_1000ecc0(uint8_t* f, int* out) {
    char c;
    if (!pnm_read_char_1000ec50(f, &c)) return 0;
    while (fn_1001808e()(static_cast<int>(c))) {
        if (!pnm_read_char_1000ec50(f, &c)) return 0;
    }
    if (!fn_10018066()(static_cast<int>(c))) return 0;
    int v = static_cast<int>(c) - 0x30;
    for (;;) {
        if (!pnm_read_char_1000ec50(f, &c)) return 0;
        if (!fn_10018066()(static_cast<int>(c))) break;
        v = static_cast<int>(c) + v * 10 - 0x30;
    }
    *out = v;
    return 1;
}
D3D_HOOK(0x1000ecc0, pnm_read_int_1000ecc0, "56 57 8b 7c 24 0c");

namespace {
// 3 Byte lesen (0x100180b6, size 3, count 1), Magie 'P' und magic, dann drei Zahlen. Das Original liest in den
// Stapelplatz des ersten Parameters (die Datei steht in ESI), hier in einen lokalen Puffer.
int pnm_read_header(uint8_t* f, char magic, int* a, int* b, int* c) {
    char buf[4];
    if (fn_100180b6()(buf, 3, 1, f) != 1) return 0;
    if (buf[0] != 'P' || buf[1] != magic) return 0;
    if (!pnm_read_int_1000ecc0(f, a)) return 0;
    if (!pnm_read_int_1000ecc0(f, b)) return 0;
    return pnm_read_int_1000ecc0(f, c) != 0 ? 1 : 0;
}
}  // namespace

// Kopf "P6" mit drei Zahlen; 1 wenn alles gelesen.
// FUNCTION: D3D 0x1000ed80
int __cdecl pnm_read_header_p6_1000ed80(uint8_t* f, int* a, int* b, int* c) {
    return pnm_read_header(f, '6', a, b, c);
}
D3D_HOOK(0x1000ed80, pnm_read_header_p6_1000ed80, "56 8b 74 24 08 56 6a 01");

// Kopf "P7" mit drei Zahlen; 1 wenn alles gelesen.
// FUNCTION: D3D 0x1000edf0
int __cdecl pnm_read_header_p7_1000edf0(uint8_t* f, int* a, int* b, int* c) {
    return pnm_read_header(f, '7', a, b, c);
}
D3D_HOOK(0x1000edf0, pnm_read_header_p7_1000edf0, "56 8b 74 24 08 56 6a 01");

// Export SPPD_InitTerrain: 0x10013ee0(t), dann in allen Zellen (t+0x1d98 Zeilen, t+0x1d94 Spalten, 0x74 Byte je
// Zelle ab [t+0x1dd8]) die Bits 6 bis 8 von +0x44 löschen, Umgebungsfarbe 0xffffffff. Immer 1.
// FUNCTION: D3D 0x1000e850
int __cdecl terrain_init_1000e850(uint32_t, uint8_t* t) {
    terrain_init_cells_10013ee0()(t);
    uint32_t k = 0;
    for (uint32_t row = 0; row < at(t, 0x1d98); ++row) {
        for (uint32_t col = 0; col < at(t, 0x1d94); ++col) {
            at(bp(at(t, 0x1dd8)), static_cast<int>(k * 0x74 + 0x44)) &= 0xfffffe3fu;
            ++k;
        }
    }
    terrain_set_ambient_colour_1000e8d0()(0xffffffffu);
    return 1;
}
D3D_HOOK(0x1000e850, terrain_init_1000e850, "53 56 8b 74 24 10 57");

// Terrainknoten (Aufrufer SPPD_TERRAIN_RenderTerrainData): Bit 0x40 in +0x44: für jeden Eintrag der Liste +0x64
// mit Objekt o = [Eintrag+0x10], o+0x94 != 0 und o+0x98 != 3, den Punkt o+0x28 mit der Matrix 0x100ba9b0
// transformieren und 0x100128b0 rufen. Bit 0x80: bei Bit 0x100 dieses löschen und 0x100171d0, dann 0x10013490.
// EAX beim RET: Ergebnis von 0x10013490, ohne Bit 0x80 das Flagwort +0x44.
// FUNCTION: D3D 0x1000e180
uint32_t __cdecl terrain_render_node_1000e180(uint8_t* node, uint32_t p2, uint32_t p3) {
    if (node[0x44] & 0x40) {
        uint32_t* list = reinterpret_cast<uint32_t*>(node + 0x64);
        for (uint32_t it = list_first_10015fd0()(list); it; it = list_next_10015ea0()(u(list), up(it))) {
            const uint32_t o = *up(it + 0x10);
            if (*up(o + 0x94) && *up(o + 0x98) != 3) {
                float v[3];
                vec3_transform_affine_10015c30()(g_matrix_100ba9b0(), reinterpret_cast<const float*>(o + 0x28), v);
                patch_emit_100128b0()(o, node, v, p2, p3);
            }
        }
    }
    const uint32_t flags = at(node, 0x44);
    if (!(flags & 0x80)) return flags;
    if (flags & 0x100) {
        at(node, 0x44) = flags & ~0x100u;
        fn_100171d0()(node);
    }
    return static_cast<uint32_t>(node_list_update_10013490()(node, g_100bb2e4(), p3));
}
D3D_HOOK(0x1000e180, terrain_render_node_1000e180, "83 ec 0c 53 8b 5c 24 14");

// 1, wenn die Datei zum Namen [Eintrag+4] im Verzeichnis +0x210 (0x10011e60) sich öffnen lässt (0x100183c4,
// sofort 0x1001834e), sonst -1. Tabelle [[owner+0x178]+0x8018], Pfadobjekt [[owner+0x178]+0x8028].
// FUNCTION: D3D 0x10010da0
int __cdecl texture_file_exists_10010da0(uint8_t* owner, int index) {
    if (!owner) return -1;
    const uint32_t table = at(owner, 0x178);
    const uint32_t name = *up(*up(table + 0x8018) + index * 12 + 4);
    if (!name) return -1;
    char buf[0x104];
    copy_str(buf, tex_paths_build_alt_10011e60(bp(*up(table + 0x8028)), nullptr, static_cast<int>(name)));
    uint8_t* f = fn_100183c4()(buf, g_str_100285ac());
    if (!f) return -1;
    fn_1001834e()(f);
    return 1;
}
D3D_HOOK(0x10010da0, texture_file_exists_10010da0, "8b 44 24 04 81 ec 04 01 00 00");

// Tabelleneintrag index (12 Byte: Zustand in Bits 0 bis 1, Name, COM-Objekt) setzen: {3, tex, 0}; die Datei
// tex im L4-Verzeichnis (0x10011e40) öffnen und bei gültigem "P7"-Kopf Bit 0x10 setzen. Das Original kopiert
// tex+8 vorher in einen lokalen Puffer, den es nicht mehr liest; entfällt. EAX beim RET: 0 ohne Datei, sonst
// Ergebnis von 0x1001834e.
// FUNCTION: D3D 0x10011060
int __cdecl texture_slot_register_10011060(uint8_t* obj, int index, uint32_t tex) {
    uint32_t* entry = up(at(obj, 0x8018) + index * 12);
    entry[1] = tex;
    entry[0] = 3;
    entry[2] = 0;
    char* path = tex_paths_build_l4_10011e40(bp(at(obj, 0x8028)), nullptr, static_cast<int>(tex));
    uint8_t* f = fn_100183c4()(path, g_str_100285b0());
    if (!f) return 0;
    int a, b, c;
    if (pnm_read_header_p7_1000edf0(f, &c, &a, &b)) entry[0] |= 0x10;
    return fn_1001834e()(f);
}
D3D_HOOK(0x10011060, texture_slot_register_10011060, "81 ec 14 01 00 00");

// Zustand des Eintrags (Bits 0 bis 1) stufenweise von 0 auf 3: 0 -> 1 per 0x10003800, 1 -> 2 per 0x10010e40
// (COM-Objekt freigeben), mit keep != 0 dort Ende, sonst 2 -> 3 per 0x10010da0. Schon 3: 1. Der erreichte
// Zustand wird zurückgeschrieben; 1 wenn die letzte Stufe gelang, -1 beim ersten Fehlschlag.
// FUNCTION: D3D 0x10010e80
int __cdecl texture_slot_unload_10010e80(uint8_t* owner, int index, int keep) {
    uint32_t* entry = up(*up(at(owner, 0x178) + 0x8018) + index * 12);
    uint32_t state = *entry & 3;
    if (state == 3) return 1;
    *entry ^= state;
    int ret = -1;
    switch (state) {
        case 0:
            if (sppd_return_success_10003800()(owner, index) != 1) break;
            state = 1;
            [[fallthrough]];
        case 1:
            if (owner_slot_release_com_10010e40()(owner, index) != 1) break;
            state = 2;
            if (keep) {
                ret = 1;
                break;
            }
            [[fallthrough]];
        case 2:
            if (texture_file_exists_10010da0(owner, index) != 1) break;
            state = 3;
            ret = 1;
            break;
        default:
            break;
    }
    *entry ^= state;
    return ret;
}
D3D_HOOK(0x10010e80, texture_slot_unload_10010e80, "8b 4c 24 04 53 56 57");

// Gegenrichtung zu 0x10010e80: Zustand stufenweise auf 0. 3 -> 2 per 0x1000fd10 (mit owner+0x1b0, liefert
// a, Puffer, b), 2 -> 1 per 0x10010c00 (Puffer danach per 0x10016450 freigeben), 1 -> 0 per 0x10003800. Schon 0: 1.
// Der erreichte Zustand wird zurückgeschrieben; 1 wenn eine Stufe gelang, sonst -1.
// FUNCTION: D3D 0x10010f40
int __cdecl texture_slot_load_10010f40(uint8_t* owner, int index) {
    uint32_t buffer = 0;
    int b = 0;
    int a = 0;
    uint32_t* entry = up(*up(at(owner, 0x178) + 0x8018) + index * 12);
    uint32_t state = *entry & 3;
    if (state == 0) return 1;
    *entry ^= state;
    int ret = -1;
    switch (state) {
        case 3:
            if (fn_1000fd10()(owner, index, at(owner, 0x1b0), &a, &buffer, &b) != 1) break;
            state = 2;
            ret = 1;
            [[fallthrough]];
        case 2:
            if (fn_10010c00()(owner, index, a, buffer, b) != 1) {
                if (buffer) mem_free_10016450()(buffer);
                break;
            }
            if (buffer) mem_free_10016450()(buffer);
            state = 1;
            ret = 1;
            [[fallthrough]];
        case 1:
            if (sppd_return_success_10003800()(owner, index) == 1) {
                state = 0;
                ret = 1;
            }
            break;
        default:
            break;
    }
    *entry ^= state;
    return ret;
}
D3D_HOOK(0x10010f40, texture_slot_load_10010f40, "83 ec 0c 8b 4c 24 10");
