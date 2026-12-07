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
uint32_t u(const void* p) {
    return reinterpret_cast<uint32_t>(p);
}
uint32_t* up(uint32_t a) {
    return reinterpret_cast<uint32_t*>(a);
}
uint8_t* bp(uint32_t a) {
    return reinterpret_cast<uint8_t*>(a);
}

// Originalfunktionen (Namen wie in src/d3d vorhanden, sonst fn_ADR).
auto terrain_set_ambient_colour_1000e8d0() {
    return d3d::orig<uint32_t __cdecl(uint32_t)>(0x1000e8d0);
}
auto sppd_return_success_10003800() {
    return d3d::orig<int __cdecl(uint8_t*, int)>(0x10003800);
}
auto owner_slot_release_com_10010e40() {
    return d3d::orig<int __cdecl(uint8_t*, int)>(0x10010e40);
}
auto slot_groups_release_all_10011160() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x10011160);
}
auto path_slashes_to_backslashes_100117b0() {
    return d3d::orig<void __cdecl(char*)>(0x100117b0);
}
auto list_init_10015e50() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015e50);
}
auto list_free_all_10015e70() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015e70);
}
auto list_next_10015ea0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t*)>(0x10015ea0);
}
auto list_first_10015fd0() {
    return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0);
}
auto heap_free_10016620() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10016620);
}
auto heap_realloc_100166d0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x100166d0);
}
auto vec3_transform_affine_10015c30() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015c30);
}
// Noch nicht nachgebaut, Signatur aus PUSH/ADD ESP der Aufrufer.
auto texture_cache_convert_1000fd10() {
    return d3d::orig<int __cdecl(uint8_t*, int, uint32_t, int*, uint32_t*, int*)>(0x1000fd10);
}
auto patch_emit_100128b0() {
    return d3d::orig<int __cdecl(uint32_t, uint8_t*, float*, uint32_t, uint32_t)>(0x100128b0);
}
auto node_list_update_10013490() {
    return d3d::orig<int __cdecl(uint8_t*, uint32_t, uint32_t)>(0x10013490);
}
auto terrain_init_cells_10013ee0() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x10013ee0);
}
auto mem_free_10016450() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10016450);
}
auto list_set_flag1_100171d0() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x100171d0);
}
auto crt_makepath_10017aee() {
    return d3d::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x10017aee);
}
auto crt_splitpath_10017b7f() {
    return d3d::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x10017b7f);
}
auto crt_filbuf_10017f8d() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x10017f8d);
}
auto crt_isdigit_10018066() {
    return d3d::orig<int __cdecl(int)>(0x10018066);
}
auto crt_isspace_1001808e() {
    return d3d::orig<int __cdecl(int)>(0x1001808e);
}
auto crt_fread_100180b6() {
    return d3d::orig<uint32_t __cdecl(void*, uint32_t, uint32_t, uint8_t*)>(0x100180b6);
}
auto crt_fclose_1001834e() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x1001834e);
}
auto crt_fopen_100183c4() {
    return d3d::orig<uint8_t* __cdecl(const char*, const char*)>(0x100183c4);
}
auto crt_operator_delete_100183e5() {
    return d3d::orig<void __cdecl(void*)>(0x100183e5);
}
auto crt_getcwd_100183f0() {
    return d3d::orig<int __cdecl(char*, int)>(0x100183f0);
}
auto fn_10022ad0() {
    return d3d::orig<int __cdecl(char*)>(0x10022ad0);
}

const char* g_str_10028400() {
    return &d3d::global<char>(0x10028400);
}
const char* g_str_100285ac() {
    return &d3d::global<char>(0x100285ac);
}
const char* g_str_100285b0() {
    return &d3d::global<char>(0x100285b0);
}
float* g_matrix_100ba9b0() {
    return &d3d::global<float>(0x100ba9b0);
}
uint32_t& g_100bb2e4() {
    return d3d::global<uint32_t>(0x100bb2e4);
}
char* g_l4_path_100bba70() {
    return &d3d::global<char>(0x100bba70);
}
char* g_path_100bbb74() {
    return &d3d::global<char>(0x100bbb74);
}

// strcat inline wie im Original (REPNE SCASB, REP MOVSD/MOVSB).
void append_str(char* dst, const char* src) {
    std::memcpy(dst + std::strlen(dst), src, std::strlen(src) + 1);
}

// strcpy wie REPNE SCASB + REP MOVSD/MOVSB: Länge samt Nullbyte.
void copy_str(char* dst, const char* src) {
    std::memcpy(dst, src, std::strlen(src) + 1);
}

// Inline-getc des MSVC-CRT: --_cnt, bei < 0 _filbuf (0x10017f8d), sonst *_ptr++ (FILE: +0 _ptr, +4 _cnt).
int file_getc(uint8_t* f) {
    if (--at<int32_t>(f, 4) < 0) return crt_filbuf_10017f8d()(f);
    uint8_t*& p = at<uint8_t*>(f, 0);
    return *p++;
}

}  // namespace

// Weiter unten nachgebaut, schon vorher aufgerufen.
void __fastcall tex_paths_build_10011950(uint8_t* self, void*, int name, const char* dir, const char* extra);
int __cdecl texture_load_surface_10010c00(uint8_t* owner, int index, int hdr, uint32_t data, int palette);

// Objekt der Texturpfade (obj+0x8028 der Texturtabelle): +0, +4 aus dem Konstruktor, +8 Ergebnispfad (0x104),
// +0x10c L4-Pfad (SPPD_SetL4Path), +0x210 zweiter Pfad, +0x314 Puffer 0x104, ab +0x418 256 Listenköpfe je 8 Byte.

// crt_getcwd_100183f0(this+0x314, 0x104), Rückgabe deren Ergebnis (EAX beim RET).
// FUNCTION: D3D 0x10011930
int __fastcall tex_paths_fill_314_10011930(uint8_t* self) {
    return crt_getcwd_100183f0()(reinterpret_cast<char*>(self + 0x314), 0x104);
}
D3D_HOOK(0x10011930, tex_paths_fill_314_10011930, "81 c1 14 03 00 00");

// Pfad zu name im Verzeichnis +0x10c ohne Zusatz nach this+8 bauen (0x10011950), gibt this+8 zurück.
// FUNCTION: D3D 0x10011e40
char* __fastcall tex_paths_build_l4_10011e40(uint8_t* self, void*, int name) {
    tex_paths_build_10011950(self, nullptr, name, reinterpret_cast<const char*>(self + 0x10c), nullptr);
    return reinterpret_cast<char*>(self + 8);
}
D3D_HOOK(0x10011e40, tex_paths_build_l4_10011e40, "56 8b f1 8b 4c 24 08");

// Wie 0x10011e40 mit Verzeichnis +0x210 und Zusatz 0x10028400.
// FUNCTION: D3D 0x10011e60
char* __fastcall tex_paths_build_alt_10011e60(uint8_t* self, void*, int name) {
    tex_paths_build_10011950(self, nullptr, name, reinterpret_cast<const char*>(self + 0x210), g_str_10028400());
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
    crt_splitpath_10017b7f()(path, drive, dir, nullptr, nullptr);
    crt_makepath_10017aee()(dst, drive, dir, nullptr, nullptr);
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
        crt_operator_delete_100183e5()(bp(paths));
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
    while (crt_isspace_1001808e()(static_cast<int>(c))) {
        if (!pnm_read_char_1000ec50(f, &c)) return 0;
    }
    if (!crt_isdigit_10018066()(static_cast<int>(c))) return 0;
    int v = static_cast<int>(c) - 0x30;
    for (;;) {
        if (!pnm_read_char_1000ec50(f, &c)) return 0;
        if (!crt_isdigit_10018066()(static_cast<int>(c))) break;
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
    if (crt_fread_100180b6()(buf, 3, 1, f) != 1) return 0;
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
        list_set_flag1_100171d0()(node);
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
    uint8_t* f = crt_fopen_100183c4()(buf, g_str_100285ac());
    if (!f) return -1;
    crt_fclose_1001834e()(f);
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
    uint8_t* f = crt_fopen_100183c4()(path, g_str_100285b0());
    if (!f) return 0;
    int a, b, c;
    if (pnm_read_header_p7_1000edf0(f, &c, &a, &b)) entry[0] |= 0x10;
    return crt_fclose_1001834e()(f);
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
            if (texture_cache_convert_1000fd10()(owner, index, at(owner, 0x1b0), &a, &buffer, &b) != 1) break;
            state = 2;
            ret = 1;
            [[fallthrough]];
        case 2:
            if (texture_load_surface_10010c00(owner, index, a, buffer, b) != 1) {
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

// ---- Welle D4: größere Funktionen aus 0x1000e000 bis 0x10011fff (Terrain und Texturen) ----

namespace {

// Originalfunktionen (Namen wie in src/d3d vorhanden, sonst fn_ADR).
auto heap_alloc_zeroed_100165e0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x100165e0);
}
auto heap_alloc_10016510() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510);
}
auto list_push_back_10015ec0() {
    return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015ec0);
}
auto list_is_empty_10015ff0() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015ff0);
}
auto list_unlink_10015f00() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00);
}
auto crt_operator_new_100183d7() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x100183d7);
}
auto format_bits_lookup_1000e910() {
    return d3d::orig<void __cdecl(void*, uint32_t*, uint32_t*)>(0x1000e910);
}
auto format_pick_more_colour_bits_1000ea40() {
    return d3d::orig<uint8_t* __cdecl(uint8_t*, uint8_t*, int)>(0x1000ea40);
}
auto format_pick_more_alpha_bits_1000eaa0() {
    return d3d::orig<uint8_t* __cdecl(uint8_t*, uint8_t*, int)>(0x1000eaa0);
}
auto terrain_fill_patch_clipped_1000d4a0() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x1000d4a0);
}
auto terrain_fill_patch_dual_1000dc80() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x1000dc80);
}
auto terrain_block_classify_10014970() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x10014970);
}
auto mem_compare_100163e0() {
    return d3d::orig<int __cdecl(const uint8_t*, const uint8_t*, uint32_t)>(0x100163e0);
}
auto colour_net_init_10007b20() {
    return d3d::orig<void __cdecl(void*, int, int)>(0x10007b20);
}
auto colour_net_learn_100080e0() {
    return d3d::orig<int __cdecl()>(0x100080e0);
}
auto colour_net_unbias_10007b90() {
    return d3d::orig<void __cdecl()>(0x10007b90);
}
auto colour_net_write_map_10007bc0() {
    return d3d::orig<void __cdecl(uint8_t*)>(0x10007bc0);
}
auto colour_net_build_index_10007bf0() {
    return d3d::orig<void __cdecl()>(0x10007bf0);
}
auto colour_net_search_10007d00() {
    return d3d::orig<int __cdecl(int, int, int)>(0x10007d00);
}
auto crt_strstr_10017970() {
    return d3d::orig<char* __cdecl(const char*, const char*)>(0x10017970);
}
auto crt_fullpath_10017cc6() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x10017cc6);
}
auto name_checksum_ff_100117d0() {
    return d3d::orig<uint32_t __cdecl(const char*)>(0x100117d0);
}
auto name_checksum_7ff_10011200() {
    return d3d::orig<uint32_t __cdecl(const char*)>(0x10011200);
}
auto fn_10022ba0() {
    return d3d::orig<int __cdecl(const char*, const char*)>(0x10022ba0);
}
auto fn_10022c30() {
    return d3d::orig<int __cdecl(const char*, const char*, uint32_t)>(0x10022c30);
}
auto crt_strncpy_100179f0() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x100179f0);
}
auto next_pow2_1000e8e0() {
    return d3d::orig<uint32_t __cdecl(uint32_t)>(0x1000e8e0);
}
auto dx_error_string_10002250() {
    return d3d::orig<const char* __cdecl(int)>(0x10002250);
}
auto debug_printf_10016040() {
    return d3d::orig<int __cdecl(const char*, ...)>(0x10016040);
}
// Rückruf für EnumAttachedSurfaces (LAB_10010540), nur als Adresse weitergereicht.
auto fn_10010540() {
    return d3d::orig<HRESULT __stdcall(void*, void*, void*)>(0x10010540);
}
auto crt_fseek_100181b8() {
    return d3d::orig<int __cdecl(uint8_t*, int, int)>(0x100181b8);
}
auto crt_getc_1001819e() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x1001819e);
}
auto mem_alloc_10016440() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10016440);
}
auto vec3_transform_bias_10015ca0() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015ca0);
}
auto terrain_box_query_100148e0() {
    return d3d::orig<uint32_t __cdecl(uint8_t*, int, int, int, int, int, int, int, uint32_t)>(0x100148e0);
}
auto sphere_list_cull_10016c60() {
    return d3d::orig<uint32_t __cdecl(uint8_t*, uint8_t*, uint32_t)>(0x10016c60);
}
auto terrain_node_metrics_10013570() {
    return d3d::orig<void __cdecl(const uint8_t*, float*, float*)>(0x10013570);
}
// _CIpow-artig: Argumente in ST1/ST0, Ergebnis in ST0; nur über den naked Helfer aufrufbar.
void* fn_10017d70() {
    return reinterpret_cast<void*>(d3d::orig<void()>(0x10017d70));
}

HRESULT& g_last_result() {
    return d3d::global<HRESULT>(0x10037ee4);
}
uint32_t& g_100bb3dc() {
    return d3d::global<uint32_t>(0x100bb3dc);
}
uint32_t& g_100bb3f4() {
    return d3d::global<uint32_t>(0x100bb3f4);
}
float& g_100bb3e0() {
    return d3d::global<float>(0x100bb3e0);
}
uint32_t& g_100bb288() {
    return d3d::global<uint32_t>(0x100bb288);
}
uint32_t& g_100bb3b8() {
    return d3d::global<uint32_t>(0x100bb3b8);
}
uint32_t& g_100bb3f0() {
    return d3d::global<uint32_t>(0x100bb3f0);
}
uint32_t& g_100bb3d4() {
    return d3d::global<uint32_t>(0x100bb3d4);
}
uint32_t& g_100bb2d0() {
    return d3d::global<uint32_t>(0x100bb2d0);
}
uint32_t& g_100bb3d8() {
    return d3d::global<uint32_t>(0x100bb3d8);
}
uint32_t& g_100bb2cc() {
    return d3d::global<uint32_t>(0x100bb2cc);
}
uint16_t& g_100bb2da() {
    return d3d::global<uint16_t>(0x100bb2da);
}
uint16_t& g_100bb3c0() {
    return d3d::global<uint16_t>(0x100bb3c0);
}
uint32_t* g_100bb378() {
    return &d3d::global<uint32_t>(0x100bb378);
}
float* g_100bb3c8() {
    return &d3d::global<float>(0x100bb3c8);
}
float* g_100bb368() {
    return &d3d::global<float>(0x100bb368);
}
float* g_100bb290() {
    return &d3d::global<float>(0x100bb290);
}
float* g_100bb2c0() {
    return &d3d::global<float>(0x100bb2c0);
}
uint32_t* g_render_state() {
    return &d3d::global<uint32_t>(0x100baa80);
}
uint32_t& g_100bb400() {
    return d3d::global<uint32_t>(0x100bb400);
}
uint32_t& g_100bb864() {
    return d3d::global<uint32_t>(0x100bb864);
}
char* g_texture_replace_extension_100bb96c() {
    return &d3d::global<char>(0x100bb96c);
}
char* g_texture_comparison_extension_100bb868() {
    return &d3d::global<char>(0x100bb868);
}
uint32_t& g_texture_preload_100284a8() {
    return d3d::global<uint32_t>(0x100284a8);
}
const uint8_t* g_sppd_guid_10026ee0() {
    return &d3d::global<uint8_t>(0x10026ee0);
}
using PathRelativePathToFn = BOOL(WINAPI*)(LPSTR, LPCSTR, DWORD, LPCSTR, DWORD);
PathRelativePathToFn g_path_relative_path_to_1002314c() {
    return d3d::global<PathRelativePathToFn>(0x1002314c);  // IAT-Eintrag shlwapi!PathRelativePathToA
}
const char* g_str_tcache_10028404() {
    return &d3d::global<char>(0x10028404);
}
const char* g_str_sphere_10028484() {
    return &d3d::global<char>(0x10028484);
}
const char* g_str_100286c0() {
    return &d3d::global<char>(0x100286c0);
}
const char* g_str_effects_100286c4() {
    return &d3d::global<char>(0x100286c4);
}
const char* g_str_not_pow2_1002861c() {
    return &d3d::global<char>(0x1002861c);
}
const char* g_str_set_palette_failed_10028638() {
    return &d3d::global<char>(0x10028638);
}
const char* g_str_lock_failed_10028658() {
    return &d3d::global<char>(0x10028658);
}
const char* g_str_create_surface_failed_10028678() {
    return &d3d::global<char>(0x10028678);
}
const char* g_str_create_palette_failed_1002869c() {
    return &d3d::global<char>(0x1002869c);
}
const float* g_100231d8() {
    return &d3d::global<float>(0x100231d8);
}
const double* g_100231e0() {
    return &d3d::global<double>(0x100231e0);
}
const double* g_100231e8() {
    return &d3d::global<double>(0x100231e8);
}
const double* g_100231f0() {
    return &d3d::global<double>(0x100231f0);
}
const float* g_100231f8() {
    return &d3d::global<float>(0x100231f8);
}
const float* g_100231fc() {
    return &d3d::global<float>(0x100231fc);
}
const double* g_10023200() {
    return &d3d::global<double>(0x10023200);
}

const char* cp(uint32_t a) {
    return reinterpret_cast<const char*>(a);
}
char* mp(uint32_t a) {
    return reinterpret_cast<char*>(a);
}

// COM-Methode an Vtable-Offset off.
template <class F>
F* vfn(uint32_t obj, int off) {
    return *reinterpret_cast<F**>(*up(obj) + off);
}

// FILD dword *v, FMUL float *k, FSTP float *out (Skalierung in 0x1000ee60).
__declspec(naked) void __cdecl fild_fmul_fstp(const int32_t* /*v*/, const float* /*k*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        fild dword ptr [eax]
        mov eax, [esp + 8]
        fmul dword ptr [eax]
        mov eax, [esp + 0xc]
        fstp dword ptr [eax]
        ret
    }
}

// FILD dword v, FMUL float *k, dann abgeschnitten wie __ftol (FISTP qword mit Rundung "chop"); unteres Dword.
__declspec(naked) uint32_t __cdecl fild_fmul_ftol(int32_t /*v*/, const float* /*k*/) {
    __asm {
        fild dword ptr [esp + 4]
        mov eax, [esp + 8]
        fmul dword ptr [eax]
        sub esp, 0xc
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        add esp, 0xc
        ret
    }
}

// FLDLN2, FILD qword (lo, hi), FYL2X, FMUL double *k, abgeschnitten wie __ftol (Mipmap-Stufen in 0x100105c0).
__declspec(naked) uint32_t __cdecl ln_mul_ftol(uint32_t /*lo*/, uint32_t /*hi*/, const double* /*k*/) {
    __asm {
        fldln2
        fild qword ptr [esp + 4]
        fyl2x
        mov eax, [esp + 0xc]
        fmul qword ptr [eax]
        sub esp, 0xc
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        add esp, 0xc
        ret
    }
}

// FLD double *base, FLD float *x, FMUL double *mul, FSUB double *sub, CALL pow (ST1, ST0 -> ST0), FSTP float *out.
__declspec(naked) void __cdecl pow_chain_fstp(const double* /*base*/, const float* /*x*/, const double* /*mul*/,
                                              const double* /*sub*/, void* /*pow*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        fld qword ptr [eax]
        mov eax, [esp + 8]
        fld dword ptr [eax]
        mov eax, [esp + 0xc]
        fmul qword ptr [eax]
        mov eax, [esp + 0x10]
        fsub qword ptr [eax]
        call dword ptr [esp + 0x14]
        mov eax, [esp + 0x18]
        fstp dword ptr [eax]
        ret
    }
}

// FLD float *a, FMUL float *b, FMUL float *c, FSTP float *out (ohne Zwischenrundung).
__declspec(naked) void __cdecl fmul3_fstp(const float* /*a*/, const float* /*b*/, const float* /*c*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        fld dword ptr [eax]
        mov eax, [esp + 8]
        fmul dword ptr [eax]
        mov eax, [esp + 0xc]
        fmul dword ptr [eax]
        mov eax, [esp + 0x10]
        fstp dword ptr [eax]
        ret
    }
}

// DDSURFACEDESC2 (0x7c) für eine Textur aus dem Kopf hdr: +8 Breite, +0xc Höhe, +0x2c DDPIXELFORMAT (0x20 Byte).
// Mit mip: Stufen = (int)(ln(Breite) * [0x10023200]) - 2, nur wenn > 0 (sonst 0, ohne MIPMAPCOUNT).
void surface_desc_fill(uint32_t* d, const uint8_t* hdr, bool mip) {
    std::memset(d, 0, 0x7c);
    d[0] = 0x7c;
    d[1] = 0x1007;
    d[2] = at(const_cast<uint8_t*>(hdr), 0xc);
    d[3] = at(const_cast<uint8_t*>(hdr), 8);
    d[0x68 / 4] = 0x1000;
    d[0x6c / 4] = 0x10;
    std::memcpy(d + 0x48 / 4, hdr + 0x2c, 0x20);
    if (mip) {
        const uint32_t n = ln_mul_ftol(d[3], 0, g_10023200());
        if (n > 2) {
            d[6] = n - 2;
            d[1] = 0x21007;
            d[0x68 / 4] = 0x401008;
        } else {
            d[6] = 0;
        }
    }
}

// Fehler eines DirectDraw-Aufrufs: Ergebnis nach 0x10037ee4, bei < 0 Meldung fmt mit Fehlertext. true bei Fehler.
bool dd_failed(HRESULT hr, const char* fmt) {
    g_last_result() = hr;
    if (hr >= 0) return false;
    debug_printf_10016040()(fmt, dx_error_string_10002250()(hr));
    return true;
}

}  // namespace

// Texturtabelle anlegen (Aufrufer SPPD_Create, SPPD_PurgeTextures): Objekt 0x802c und Tabelle n * 12 Byte aus dem
// Heap display+0x10c; 0x800 Knoten je 16 Byte (Listenkopf bei +8) in die Freiliste +0x8008, Felder +0x8010.. setzen,
// Pfadobjekt (0xc18 Byte, Konstruktor 0x10011710) nach +0x8028. Ohne Speicher 0 (der andere Block wird freigegeben).
// FUNCTION: D3D 0x10011240
uint8_t* __cdecl texture_table_create_10011240(uint8_t* display, uint32_t n) {
    const uint32_t heap = at(display, 0x10c);
    const uint32_t a = at(display, 0x110);
    const uint32_t b = at(display, 0x114);
    uint8_t* obj = bp(heap_alloc_zeroed_100165e0()(heap, 0x802c));
    const uint32_t table = heap_alloc_zeroed_100165e0()(heap, n * 12);
    if (!obj) {
        if (table) heap_free_10016620()(table);
        return nullptr;
    }
    if (!table) {
        heap_free_10016620()(u(obj));
        return nullptr;
    }
    list_init_10015e50()(up(u(obj) + 0x8000));
    list_init_10015e50()(up(u(obj) + 0x8008));
    uint8_t* node = obj;
    for (int i = 0x800; i != 0; --i) {
        list_push_back_10015ec0()(up(u(obj) + 0x8008), up(u(node)));
        list_init_10015e50()(up(u(node) + 8));
        node += 0x10;
    }
    at(obj, 0x8018) = table;
    at(obj, 0x8010) = n;
    at(obj, 0x8014) = 1;
    at(obj, 0x801c) = heap;
    at(obj, 0x8020) = a;
    at(obj, 0x8024) = b;
    void* mem = crt_operator_new_100183d7()(0xc18);
    at(obj, 0x8028) =
        mem ? u(tex_paths_construct_10011710(static_cast<uint8_t*>(mem), nullptr, at(obj, 0x8020), u(obj))) : 0u;
    return obj;
}
D3D_HOOK(0x10011240, texture_table_create_10011240, "83 ec 08 8b 44 24 0c");

// Aus der Formatliste (next bei +0) zwei Formate wählen: mode 0 nach den Werten aus 0x1000e910 (größter erster
// -> *out_b, größter zweiter -> *out_a; fehlt einer, Auswahl per 0x1000eaa0 bzw. 0x1000ea40 mit flag 0). Sonst
// *out_a per 0x1000ea40(flag 0), *out_b per 0x1000eaa0(flag 1), ersatzweise flag 0 (der vierte Durchlauf mit
// 0x1000ea40 flag 1 wird verworfen). 1, wenn beide gefunden, sonst -1.
// FUNCTION: D3D 0x1000eb00
int __cdecl format_list_pick_1000eb00(uint8_t* list, uint32_t mode, uint8_t** out_a, uint8_t** out_b) {
    if (!list || !out_a || !out_b) return -1;
    auto next = [](uint8_t* p) { return *reinterpret_cast<uint8_t**>(p); };
    uint8_t* pa = nullptr;
    uint8_t* pb = nullptr;
    if (mode == 0) {
        uint32_t best1 = 0;
        uint32_t best2 = 0;
        for (uint8_t* p = list; p; p = next(p)) {
            uint32_t v1;
            uint32_t v2;
            format_bits_lookup_1000e910()(p, &v1, &v2);
            if (v1 > best1) {
                best1 = v1;
                pb = p;
            }
            if (v2 > best2) {
                best2 = v2;
                pa = p;
            }
        }
        if (!pb) {
            for (uint8_t* p = list; p; p = next(p)) pb = format_pick_more_alpha_bits_1000eaa0()(pb, p, 0);
        }
        if (!pa) {
            for (uint8_t* p = list; p; p = next(p)) pa = format_pick_more_colour_bits_1000ea40()(pa, p, 0);
        }
        *out_b = pb;
    } else {
        for (uint8_t* p = list; p; p = next(p)) pb = format_pick_more_alpha_bits_1000eaa0()(pb, p, 0);
        for (uint8_t* p = list; p; p = next(p)) pa = format_pick_more_colour_bits_1000ea40()(pa, p, 0);
        uint8_t* pb1 = nullptr;
        for (uint8_t* p = list; p; p = next(p)) pb1 = format_pick_more_alpha_bits_1000eaa0()(pb1, p, 1);
        uint8_t* pa1 = nullptr;
        for (uint8_t* p = list; p; p = next(p)) pa1 = format_pick_more_colour_bits_1000ea40()(pa1, p, 1);
        *out_b = pb1 ? pb1 : pb;
    }
    *out_a = pa;
    return (pa && *out_b) ? 1 : -1;
}
D3D_HOOK(0x1000eb00, format_list_pick_1000eb00, "83 ec 0c 53 55 56");

// Export SPPD_TERRAIN_RenderTerrainData: die Knotenlisten t+0x1df4 (0x1000d4a0, 0x1000e180 mit [Knoten+0x48]),
// t+0x1dec und t+0x1de4 (je 0x1000dc80, 0x1000e180 mit 0) abarbeiten; vorher Knoten+0x4c..+0x54 nach
// 0x100bb3e0..e8, 0x1000e180 nur bei Bit 0xc0 in +0x44, danach Bit 0x10 löschen. t = [0x100bb3dc]. Immer 1.
// FUNCTION: D3D 0x1000e6c0
int __cdecl terrain_render_data_1000e6c0() {
    static const int kLists[3] = {0x1df4, 0x1dec, 0x1de4};
    for (int k = 0; k < 3; ++k) {
        uint32_t node = list_first_10015fd0()(up(g_100bb3dc() + kLists[k]));
        while (node) {
            std::memcpy(&g_100bb3e0(), bp(node + 0x4c), 12);
            const uint32_t next = list_next_10015ea0()(g_100bb3dc() + kLists[k], up(node));
            if (k == 0) {
                terrain_fill_patch_clipped_1000d4a0()(bp(node));
            } else {
                terrain_fill_patch_dual_1000dc80()(bp(node));
            }
            if (bp(node)[0x44] & 0xc0) {
                terrain_render_node_1000e180(bp(node), g_100bb3f4(), k == 0 ? *up(node + 0x48) : 0u);
            }
            *up(node + 0x44) &= 0xffffffefu;
            node = next;
        }
    }
    return 1;
}
D3D_HOOK(0x1000e6c0, terrain_render_data_1000e6c0, "a1 dc b3 0b 10 53");

// Pfad aus Texturname-Eintrag name (+8 Dateiname, +0x30 Verzeichniseintrag mit Pfad bei +8) nach this+8. Ohne
// Verzeichniseintrag nur der Name. Sonst Laufwerk/Verzeichnis des Verzeichniseintrags, Name/Endung des Eintrags;
// mit extra wird an das Verzeichnis 0x10028404 gehängt und extra ist die Endung. Ist dir nicht leer: dir plus
// PathRelativePathToA(this+0x314 -> zusammengesetzter Pfad), sonst der zusammengesetzte Pfad selbst.
// thiscall mit RET 0xc; EAX beim RET hat keine Bedeutung (Aufrufer 0x10011e40/0x10011e60 verwerfen es).
// FUNCTION: D3D 0x10011950
void __fastcall tex_paths_build_10011950(uint8_t* self, void*, int name, const char* dir, const char* extra) {
    const uint32_t rec = static_cast<uint32_t>(name);
    char* out = reinterpret_cast<char*>(self + 8);
    const uint32_t parent = *up(rec + 0x30);
    if (!parent) {
        copy_str(out, cp(rec + 8));
        return;
    }
    char p_dir[0x104];
    char p_drive[0x104];
    char fname[0x104];
    char ext[0x104];
    crt_splitpath_10017b7f()(cp(parent + 8), p_drive, p_dir, nullptr, nullptr);
    crt_splitpath_10017b7f()(cp(rec + 8), nullptr, nullptr, fname, ext);
    const char* e = ext;
    if (extra) {
        append_str(p_dir, g_str_tcache_10028404());
        e = extra;
    }
    if (*dir) {
        char full[0x104];
        char rel[0x104];
        crt_makepath_10017aee()(full, p_drive, p_dir, fname, e);
        g_path_relative_path_to_1002314c()(rel, reinterpret_cast<const char*>(self + 0x314), 0x10, full, 0x80);
        copy_str(out, dir);
        append_str(out, rel);
    } else {
        crt_makepath_10017aee()(out, p_drive, p_dir, fname, e);
    }
}
D3D_HOOK(0x10011950, tex_paths_build_10011950, "81 ec 18 06 00 00 53 55");

// PNM laden: Kopf "P6" (3 Kanäle, Rückgabe 6), sonst zurückspulen (0x100181b8) und "P7" (4 Kanäle, Rückgabe 7);
// 0 ohne gültigen Kopf oder Speicher. Pixel (je Kanal 0x1001819e) * (float)(maxval * [0x100231fc]), abgeschnitten,
// zeilenweise von unten nach oben in einen neuen Block (0x10016440). *out_buf, *out_h, *out_w.
// FUNCTION: D3D 0x1000ee60
int __cdecl pnm_load_1000ee60(uint8_t* f, uint32_t* out_w, uint32_t* out_h, uint32_t* out_buf) {
    int w;
    int h;
    int maxval;
    uint32_t channels = 3;
    if (!pnm_read_header_p6_1000ed80(f, &w, &h, &maxval)) {
        crt_fseek_100181b8()(f, 0, 0);
        if (!pnm_read_header_p7_1000edf0(f, &w, &h, &maxval)) return 0;
        channels = 4;
    }
    const uint32_t uw = static_cast<uint32_t>(w);
    const uint32_t uh = static_cast<uint32_t>(h);
    uint8_t* buf = static_cast<uint8_t*>(mem_alloc_10016440()(uw * uh * channels));
    if (!buf) return 0;
    float scale;
    fild_fmul_fstp(&maxval, g_100231fc(), &scale);
    for (uint32_t row = 0; row < uh; ++row) {
        for (uint32_t col = 0; col < uw; ++col) {
            const uint32_t off = ((uh - row - 1) * uw + col) * channels;
            for (uint32_t c = 0; c < channels; ++c) {
                const int v = crt_getc_1001819e()(f);
                buf[off + c] = static_cast<uint8_t>(fild_fmul_ftol(v, &scale));
            }
        }
    }
    *out_buf = u(buf);
    *out_h = uh;
    *out_w = uw;
    return channels == 4 ? 7 : 6;
}
D3D_HOOK(0x1000ee60, pnm_load_1000ee60, "83 ec 14 8d 44 24 0c");

namespace {
struct ColourCacheEntry {
    uint32_t r;
    uint32_t g;
    uint32_t b;
    uint32_t index;
};
}  // namespace

// RGB-Bild (3 Byte je Pixel) auf 8 Bit quantisieren: Farbnetz 0x10007b20 (Länge w*h, Faktor 10), 0x100080e0,
// 0x10007b90, Palette nach palette (0x10007bc0), 0x10007bf0; dann Index je Pixel per 0x10007d00 mit Cache
// (Schlüssel b + 2r + 4g der drei Bytes, Zähler 0x100bb400 neu, 0x100bb864 Kollision). Die Zeilen laufen von unten,
// die innere Schleife zählt wie im Original h Pixel. 0 bei fehlendem Zeiger, sonst 1.
// FUNCTION: D3D 0x1000f0c0
int __cdecl image_quantize_8bit_1000f0c0(uint8_t* rgb, uint32_t w, uint32_t h, uint8_t* palette, uint8_t* out) {
    if (!rgb || !palette || !out) return 0;
    ::GetTickCount();
    ColourCacheEntry cache[0x6fa];
    for (ColourCacheEntry& e : cache) {
        e.r = 0xffffffffu;
        e.g = 0xffffffffu;
        e.b = 0xffffffffu;
    }
    colour_net_init_10007b20()(rgb, static_cast<int>(w * h), 10);
    colour_net_learn_100080e0()();
    colour_net_unbias_10007b90()();
    colour_net_write_map_10007bc0()(palette);
    colour_net_build_index_10007bf0()();
    ::GetTickCount();
    uint32_t k = 0;
    for (uint32_t row = 0; row < h; ++row) {
        const uint8_t* p = rgb + (h - row - 1) * w * 3 + 1;
        for (uint32_t n = h; n != 0; --n) {
            const uint32_t c0 = p[-1];
            const uint32_t c1 = p[0];
            const uint32_t c2 = p[1];
            ColourCacheEntry& e = cache[c2 + (c0 + c1 * 2) * 2];
            int idx;
            if (e.r == 0xffffffffu) {
                ++g_100bb400();
                idx = colour_net_search_10007d00()(static_cast<int>(c0), static_cast<int>(c1), static_cast<int>(c2));
                e.r = c0;
                e.g = c1;
                e.b = c2;
                e.index = static_cast<uint32_t>(idx);
            } else if (e.r == c0 && e.g == c1 && e.b == c2) {
                idx = static_cast<int>(e.index);
            } else {
                ++g_100bb864();
                idx = colour_net_search_10007d00()(static_cast<int>(c0), static_cast<int>(c1), static_cast<int>(c2));
            }
            out[k] = static_cast<uint8_t>(idx);
            ++k;
            p += 3;
        }
    }
    ::GetTickCount();
    return 1;
}
D3D_HOOK(0x1000f0c0, image_quantize_8bit_1000f0c0, "b8 b0 6f 00 00");

// Texturname-Eintrag zu path suchen (Pfad bis 0x104 kopiert, 0x10022ad0, '/' -> '\', zerlegt): Verzeichnis in der
// Liste this+0x418 + Prüfsumme(0x100117d0)*8 (strcmpi), Datei (Name.Endung, strnicmp 0x28) mit passendem
// Verzeichnis in der Liste [this+4] + Prüfsumme(0x10011200)*16 + 8. Mit create fehlende Einträge anlegen (Heap
// [this], Eintrag 0x38 aus Heap [[this+4]+0x8020], ID = [[this+4]+0x8014]++, Knoten aus der Freiliste in die
// Belegtliste +0x8000 wenn die Dateiliste leer war, Tabelle bei Bedarf vergrößern, 0x10011060). Gibt den Eintrag
// zurück, 0 wenn nicht gefunden bzw. kein Speicher. thiscall mit RET 8.
// FUNCTION: D3D 0x10011b70
uint8_t* __fastcall tex_paths_find_10011b70(uint8_t* self, void*, const char* path, int create) {
    char buf[0x104];
    char drive[0x104];
    char dir[0x104];
    char fname[0x104];
    char ext[0x104];
    char dirpath[0x104];
    char file[0x104];
    crt_fullpath_10017cc6()(buf, path, 0x104);
    fn_10022ad0()(buf);
    path_slashes_to_backslashes_100117b0()(buf);
    crt_splitpath_10017b7f()(buf, drive, dir, fname, ext);
    crt_makepath_10017aee()(dirpath, drive, dir, nullptr, nullptr);
    crt_makepath_10017aee()(file, nullptr, nullptr, fname, ext);
    const uint32_t h1 = name_checksum_ff_100117d0()(dirpath);
    const uint32_t h2 = name_checksum_7ff_10011200()(fname);
    uint32_t* head = up(u(self) + h1 * 8 + 0x418);
    uint32_t d = list_first_10015fd0()(head);
    while (d && fn_10022ba0()(cp(d + 8), dirpath) != 0) d = list_next_10015ea0()(u(head), up(d));
    if (d) {
        uint32_t* head2 = up(h2 * 16 + at(self, 4) + 8);
        uint32_t e = list_first_10015fd0()(head2);
        while (e && !(*up(e + 0x30) == d && fn_10022c30()(cp(e + 8), file, 0x28) == 0)) {
            e = list_next_10015ea0()(u(head2), up(e));
        }
        if (!create || e) return bp(e);
    } else {
        if (!create) return nullptr;
        d = heap_alloc_10016510()(at(self, 0), 0x10c);
        if (d) {
            copy_str(mp(d + 8), dirpath);
            list_push_back_10015ec0()(head, up(d));
        }
    }
    if (!d) return nullptr;
    const uint32_t e = heap_alloc_10016510()(*up(at(self, 4) + 0x8020), 0x38);
    if (!e) return nullptr;
    crt_strncpy_100179f0()(mp(e + 8), file, 0x28);
    const uint32_t off = h2 << 4;
    *up(e + 0x34) = *up(at(self, 4) + 0x8014);
    *up(at(self, 4) + 0x8014) += 1;
    *up(e + 0x30) = d;
    if (list_is_empty_10015ff0()(up(at(self, 4) + off + 8))) {
        list_unlink_10015f00()(up(at(self, 4) + off));
        list_push_back_10015ec0()(up(at(self, 4) + 0x8000), up(at(self, 4) + off));
    }
    list_push_back_10015ec0()(up(at(self, 4) + off + 8), up(e));
    const uint32_t t = at(self, 4);
    if (*up(t + 0x8014) == *up(t + 0x8010)) texture_table_grow_10011400(bp(t), 0);
    const uint32_t t2 = at(self, 4);
    texture_slot_register_10011060(bp(t2), static_cast<int>(*up(t2 + 0x8014) - 1), e);
    return bp(e);
}
D3D_HOOK(0x10011b70, tex_paths_find_10011b70, "81 ec 24 07 00 00");

// Export SPPD_TextureGetID: Textur-ID zum Namen. Mit owner+0x1b8 (oder +0x1bc und "effects" im Namen) wird an
// den Dateinamen 0x100286c0 gehängt; enthält der kleingeschriebene Dateiname 0x100bb868 und ist 0x100bb96c nicht
// leer, wird dieser an der Fundstelle eingesetzt (ohne Nullbyte). Eintrag per 0x10011b70, ID = [Eintrag+0x34];
// mit [0x100284a8] == 1 sofort laden (0x10010f40). 1 bei Erfolg, sonst -1; *out_id vorher 0.
// FUNCTION: D3D 0x10011450
int __cdecl texture_get_id_10011450(uint8_t* obj, const char* name, uint32_t* out_id, int create) {
    if (out_id) *out_id = 0;
    if (!obj || !at(obj, 0x74)) return -1;
    uint8_t* owner = bp(*up(at(obj, 0x74) + 8));
    const uint32_t tex = at(owner, 0x178);
    const char* path = name;
    char drive[0x104];
    char dir[0x104];
    char fname[0x104];
    char ext[0x104];
    char full[0x104];
    if (at(owner, 0x1b8) != 0 || (at(owner, 0x1bc) != 0 && crt_strstr_10017970()(name, g_str_effects_100286c4()))) {
        crt_splitpath_10017b7f()(name, drive, dir, fname, ext);
        append_str(fname, g_str_100286c0());
        crt_makepath_10017aee()(full, drive, dir, fname, ext);
        path = full;
    }
    if (!out_id || !path) return -1;
    char full2[0x104];
    if (*g_texture_replace_extension_100bb96c()) {
        char drive2[0x104];
        char dir2[0x104];
        char fname2[0x104];
        char ext2[0x104];
        crt_splitpath_10017b7f()(path, drive2, dir2, fname2, ext2);
        fn_10022ad0()(fname2);
        char* hit = crt_strstr_10017970()(fname2, g_texture_comparison_extension_100bb868());
        if (hit) {
            for (const char* s = g_texture_replace_extension_100bb96c(); *s; ++s) *hit++ = *s;
            crt_makepath_10017aee()(full2, drive2, dir2, fname2, ext2);
            path = full2;
        }
    }
    uint8_t* e = tex_paths_find_10011b70(bp(at(bp(tex), 0x8028)), nullptr, path, create);
    if (!e) return -1;
    const uint32_t id = at(e, 0x34);
    *out_id = id;
    if (g_texture_preload_100284a8() == 1) texture_slot_load_10010f40(owner, static_cast<int>(id));
    return 1;
}
D3D_HOOK(0x10011450, texture_get_id_10011450, "81 ec 20 06 00 00 57");

// Rückruf von EnumAttachedSurfaces (Code ohne Ghidra-Funktion, #3175), ctx = Ausgangsoberfläche: für jede andere
// angehängte Oberfläche erst deren Anhänge (rekursiv, wieder dieser Rückruf), dann Blt von ctx mit DDBLT_WAIT | 0x800
// und genullter DDBLTFX. Fehler: Debug-Meldung mit DirectX-Text, Rückgabe des Fehlers (Aufzählung endet), sonst 1.
// FUNCTION: D3D 0x10010540
HRESULT __stdcall copy_to_attached_surface_10010540(void* surf, void* /*desc*/, void* ctx) {
    const uint32_t s = reinterpret_cast<uint32_t>(surf);
    if (surf == ctx) return 1;
    vfn<HRESULT __stdcall(uint32_t, void*, void*)>(s, 0x24)(s, ctx, reinterpret_cast<void*>(fn_10010540()));
    uint32_t fx[25] = {};
    fx[0] = 0x64;
    const HRESULT hr = vfn<HRESULT __stdcall(uint32_t, void*, void*, void*, uint32_t, void*)>(s, 0x14)(
        s, nullptr, ctx, nullptr, 0x1000800, fx);
    if (hr < 0) {
        debug_printf_10016040()(&d3d::global<const char>(0x100285fc), dx_error_string_10002250()(hr));
        return hr;
    }
    return 1;
}
D3D_HOOK(0x10010540, copy_to_attached_surface_10010540, "83 ec 64 53 8b 5c 24 74");

// Textur aus Pixeln im Speicher: Breite/Höhe müssen Zweierpotenzen sein (sonst Meldung, -1). Bei Bit 0 in hdr+0x18
// Palette aus colours (IDirectDraw7::CreatePalette, DDPCAPS_8BIT|ALLOW256), Oberfläche (CreateSurface, Mipmaps
// bei owner+0x1a4 ohne Bit 1), sperren, w*h*Bytes (hdr+0x10) kopieren, entsperren, Palette setzen, entry+8 =
// Oberfläche, EnumAttachedSurfaces mit 0x10010540. 1 bei Erfolg, -1 bei Fehler (Meldung mit DirectX-Fehlertext).
// FUNCTION: D3D 0x100105c0
int __cdecl texture_surface_from_memory_100105c0(uint8_t* owner, uint8_t* hdr, uint8_t* entry, const uint8_t* data,
                                                 const void* colours) {
    at(entry, 8) = 0;
    if (next_pow2_1000e8e0()(at(hdr, 8)) != at(hdr, 8) || next_pow2_1000e8e0()(at(hdr, 0xc)) != at(hdr, 0xc)) {
        debug_printf_10016040()(g_str_not_pow2_1002861c(), at(hdr, 8), at(hdr, 0xc));
        return -1;
    }
    uint32_t pal = 0;
    if (hdr[0x18] & 1) {
        const uint32_t dd = at(owner, 0x354);
        const HRESULT hr = vfn<HRESULT __stdcall(uint32_t, uint32_t, const void*, uint32_t*, void*)>(dd, 0x14)(
            dd, 0x44, colours, &pal, nullptr);
        if (dd_failed(hr, g_str_create_palette_failed_1002869c())) return -1;
    }
    uint32_t desc[31];
    surface_desc_fill(desc, hdr, at(owner, 0x1a4) != 0 && !(hdr[0x18] & 2));
    uint32_t surf = 0;
    const uint32_t dd = at(owner, 0x354);
    HRESULT hr = vfn<HRESULT __stdcall(uint32_t, uint32_t*, uint32_t*, void*)>(dd, 0x18)(dd, desc, &surf, nullptr);
    if (dd_failed(hr, g_str_create_surface_failed_10028678())) return -1;
    std::memset(desc, 0, sizeof(desc));
    desc[0] = 0x7c;
    hr = vfn<HRESULT __stdcall(uint32_t, void*, uint32_t*, uint32_t, void*)>(surf, 0x64)(surf, nullptr, desc, 0,
                                                                                         nullptr);
    if (dd_failed(hr, g_str_lock_failed_10028658())) return -1;
    std::memcpy(bp(desc[9]), data, at(hdr, 0x10) * at(hdr, 0xc) * at(hdr, 8));
    vfn<HRESULT __stdcall(uint32_t, void*)>(surf, 0x80)(surf, nullptr);
    if (hdr[0x18] & 1) {
        hr = vfn<HRESULT __stdcall(uint32_t, uint32_t)>(surf, 0x7c)(surf, pal);
        if (dd_failed(hr, g_str_set_palette_failed_10028638())) return -1;
    }
    at(entry, 8) = surf;
    vfn<HRESULT __stdcall(uint32_t, uint32_t, void*)>(surf, 0x24)(surf, surf, reinterpret_cast<void*>(fn_10010540()));
    return 1;
}
D3D_HOOK(0x100105c0, texture_surface_from_memory_100105c0, "8b 44 24 0c 81 ec 8c 00 00 00");

// Wie 0x100105c0, Palette (0x400 Byte) und Pixel aber aus der Datei f (0x100180b6) gelesen; schlägt das Lesen
// fehl, -1 (die Oberfläche bleibt dann wie im Original gesperrt).
// FUNCTION: D3D 0x100108d0
int __cdecl texture_surface_from_file_100108d0(uint8_t* owner, uint8_t* hdr, uint8_t* entry, uint8_t* f) {
    at(entry, 8) = 0;
    if (next_pow2_1000e8e0()(at(hdr, 8)) != at(hdr, 8) || next_pow2_1000e8e0()(at(hdr, 0xc)) != at(hdr, 0xc)) {
        debug_printf_10016040()(g_str_not_pow2_1002861c(), at(hdr, 8), at(hdr, 0xc));
        return -1;
    }
    uint32_t pal = 0;
    if (hdr[0x18] & 1) {
        uint8_t colours[0x400];
        if (!crt_fread_100180b6()(colours, 0x400, 1, f)) return -1;
        const uint32_t dd = at(owner, 0x354);
        const HRESULT hr = vfn<HRESULT __stdcall(uint32_t, uint32_t, const void*, uint32_t*, void*)>(dd, 0x14)(
            dd, 0x44, colours, &pal, nullptr);
        if (dd_failed(hr, g_str_create_palette_failed_1002869c())) return -1;
    }
    uint32_t desc[31];
    surface_desc_fill(desc, hdr, at(owner, 0x1a4) != 0 && !(hdr[0x18] & 2));
    uint32_t surf = 0;
    const uint32_t dd = at(owner, 0x354);
    HRESULT hr = vfn<HRESULT __stdcall(uint32_t, uint32_t*, uint32_t*, void*)>(dd, 0x18)(dd, desc, &surf, nullptr);
    if (dd_failed(hr, g_str_create_surface_failed_10028678())) return -1;
    std::memset(desc, 0, sizeof(desc));
    desc[0] = 0x7c;
    hr = vfn<HRESULT __stdcall(uint32_t, void*, uint32_t*, uint32_t, void*)>(surf, 0x64)(surf, nullptr, desc, 0,
                                                                                         nullptr);
    if (dd_failed(hr, g_str_lock_failed_10028658())) return -1;
    if (!crt_fread_100180b6()(bp(desc[9]), at(hdr, 0x10) * at(hdr, 0xc) * at(hdr, 8), 1, f)) return -1;
    vfn<HRESULT __stdcall(uint32_t, void*)>(surf, 0x80)(surf, nullptr);
    if (hdr[0x18] & 1) {
        hr = vfn<HRESULT __stdcall(uint32_t, uint32_t)>(surf, 0x7c)(surf, pal);
        if (dd_failed(hr, g_str_set_palette_failed_10028638())) return -1;
    }
    at(entry, 8) = surf;
    vfn<HRESULT __stdcall(uint32_t, uint32_t, void*)>(surf, 0x24)(surf, surf, reinterpret_cast<void*>(fn_10010540()));
    return 1;
}
D3D_HOOK(0x100108d0, texture_surface_from_file_100108d0, "8b 44 24 0c 81 ec 8c 04 00 00");

// Oberfläche zum Tabelleneintrag index anlegen (Aufrufer 0x10010f40, SPPD_ForceTextureL2). Pfad im Verzeichnis
// +0x210 (0x10011e60) bauen; mit data aus dem Speicher (0x100105c0, Kopf hdr, Palette palette), sonst die Datei
// öffnen, Kopf 0x2c + 0x30 Byte lesen und die GUIDs (Kopf+0x1c gegen SPPD_GUID, Kopf+0x4c gegen [owner+0x384]+4)
// prüfen, dann 0x100108d0. -1 bei fehlenden Zeigern oder Fehlern.
// FUNCTION: D3D 0x10010c00
int __cdecl texture_load_surface_10010c00(uint8_t* owner, int index, int hdr, uint32_t data, int palette) {
    if (!owner || !at(owner, 0x384) || !at(owner, 0x3a0)) return -1;
    const uint32_t tex = at(owner, 0x178);
    if (!tex) return -1;
    const uint32_t table = *up(tex + 0x8018);
    if (!table) return -1;
    uint8_t* entry = bp(table + index * 12);
    const uint32_t name = at(entry, 4);
    if (!name) return -1;
    char path[0x104];
    copy_str(path, tex_paths_build_alt_10011e60(bp(*up(tex + 0x8028)), nullptr, static_cast<int>(name)));
    if (data) {
        return texture_surface_from_memory_100105c0(owner, bp(static_cast<uint32_t>(hdr)), entry, bp(data),
                                                    bp(static_cast<uint32_t>(palette)));
    }
    uint8_t* f = crt_fopen_100183c4()(path, g_str_100285b0());
    if (!f) return -1;
    int ret = -1;
    uint8_t head[0x5c];
    if (crt_fread_100180b6()(head, 0x2c, 1, f) &&
        mem_compare_100163e0()(head + 0x1c, g_sppd_guid_10026ee0(), 0x10) == 0 &&
        crt_fread_100180b6()(head + 0x2c, 0x30, 1, f) &&
        mem_compare_100163e0()(head + 0x4c, bp(at(owner, 0x384) + 4), 0x10) == 0) {
        ret = texture_surface_from_file_100108d0(owner, head, entry, f);
    }
    crt_fclose_1001834e()(f);
    return ret;
}
D3D_HOOK(0x10010c00, texture_load_surface_10010c00, "81 ec 64 01 00 00 53 55");

// Export SPPD_TERRAIN_RenderTerrainDataSetup(view, p2): Zustand fürs Terrainrendern. Globals 0x100bb2e4 (view),
// 0x100bb288 (Kamera [[view+0x54]+8]), 0x100bb3b8 (Szene [Kamera]), 0x100bb3f0 ([p2+0x30]), 0x100bb3d4
// ([view+0x50]), 0x100bb3dc (Terrain t = [Szene+0xe0]) und abgeleitete; Kugeltextur einmal über [[p2+0x30]+0x7c]
// laden. Mit t: Matrizen der Kamera nach 0x100bb378/0x100ba9b0, Eckpunkte, Achsen der Ansicht, 5x5-Gitter ab
// t+0x1464 (Abstand t+0x1da8), Listen neu, 0x100148e0, 0x10016c60, Faktor t+0x1dd4 =
// pow([0x100231f0], [0x100baad4]*[0x100231e8] - [0x100231e0]) * [Kamera+0xa8] * [0x100231d8]; dann die Knoten aus
// t+0x1ddc (0x10013570, 0x10014970) nach t+0x1df4 bzw. t+0x1dec (Knoten+0x5c >= +0x3c) / t+0x1de4. Immer 1.
// FUNCTION: D3D 0x1000e230
int __cdecl terrain_render_setup_1000e230(uint8_t* view, uint8_t* p2) {
    if (!view || !p2 || !at(view, 0x54)) return 1;
    g_100bb2e4() = u(view);
    const uint32_t cam = *up(at(view, 0x54) + 8);
    g_100bb288() = cam;
    const uint32_t scene = *up(cam);
    g_100bb3b8() = scene;
    const uint32_t api = at(p2, 0x30);
    g_100bb3f0() = api;
    const uint32_t dev = at(view, 0x50);
    g_100bb3d4() = dev;
    uint8_t* t = bp(*up(scene + 0xe0));
    g_100bb3dc() = u(t);
    g_100bb2d0() = at(t, 0x1dcc);  // liest wie das Original vor der Prüfung auf t == 0
    g_100bb3d8() = u(t) + 0x145c;
    g_100bb2da() = 0;
    g_100bb3c0() = 0;
    g_100bb2cc() = u(t) + 0x1d7c;
    if (!g_100bb3f4()) {
        using LoadFn = int(__cdecl*)(uint32_t, const char*, uint32_t*, int);
        (*reinterpret_cast<LoadFn*>(api + 0x7c))(dev, g_str_sphere_10028484(), &g_100bb3f4(), 1);
    }
    if (!t) return 1;
    const uint32_t c = g_100bb288();
    std::memcpy(g_100bb378(), bp(c + 0x1c), 0x40);
    float* m = g_matrix_100ba9b0();
    std::memcpy(m, bp(c + 0x5c), 0x40);
    const uint32_t one = 0x3f800000u;
    const uint32_t size = at(t, 0x1db0);
    uint32_t v[3] = {size, 0, 0};
    auto fv = [](uint32_t* p) { return reinterpret_cast<float*>(p); };
    vec3_transform_bias_10015ca0()(m, fv(v), &at<float>(t, 0x1d58));
    v[0] = 0;
    v[1] = at(t, 0x1db0);
    vec3_transform_bias_10015ca0()(m, fv(v), &at<float>(t, 0x1d70));
    v[0] = at(t, 0x1db0);
    v[1] = v[0];
    vec3_transform_bias_10015ca0()(m, fv(v), &at<float>(t, 0x1d64));
    v[0] = 0;
    v[1] = 0;
    v[2] = one;
    vec3_transform_bias_10015ca0()(m, fv(v), &at<float>(t, 0x1d7c));
    const float* view_m = reinterpret_cast<const float*>(g_render_state() + 491);  // 0x100bb22c
    uint32_t a[3] = {0, 0, one};
    vec3_transform_bias_10015ca0()(view_m, fv(a), g_100bb3c8());
    float* s = g_100bb368();
    s[0] = g_100bb3c8()[0] * *g_100231f8();
    s[1] = g_100bb3c8()[1] * *g_100231f8();
    s[2] = g_100bb3c8()[2] * *g_100231f8();
    a[0] = one;
    a[1] = 0;
    a[2] = 0;
    vec3_transform_bias_10015ca0()(view_m, fv(a), g_100bb290());
    a[0] = 0;
    a[1] = one;
    a[2] = 0;
    vec3_transform_bias_10015ca0()(view_m, fv(a), g_100bb2c0());
    float pos[3] = {0.0f, 0.0f, 0.0f};
    uint8_t* row = t + 0x1464;
    for (int i = 5; i != 0; --i) {
        uint8_t* p = row;
        row += 0x8c;
        for (int j = 5; j != 0; --j) {
            vec3_transform_bias_10015ca0()(m, pos, reinterpret_cast<float*>(p));
            pos[0] = pos[0] + at<float>(t, 0x1da8);
            p += 0x1c;
        }
        pos[0] = 0.0f;
        pos[1] = pos[1] + at<float>(t, 0x1da8);
    }
    list_init_10015e50()(up(u(t) + 0x1df4));
    list_init_10015e50()(up(u(t) + 0x1ddc));
    list_init_10015e50()(up(u(t) + 0x1de4));
    list_init_10015e50()(up(u(t) + 0x1dec));
    uint32_t* rs = g_render_state();
    float unused[3] = {};  // 4. Argument: im Original ein nicht gesetzter Stapelplatz, 0x100148e0 liest ihn nicht
    terrain_box_query_100148e0()(t, static_cast<int>(u(g_100bb378())), static_cast<int>(u(m)),
                                 static_cast<int>(u(unused)), static_cast<int>(rs[1]), static_cast<int>(rs[2]),
                                 static_cast<int>(u(rs + 27)), static_cast<int>(u(rs + 123)), rs[11]);
    sphere_list_cull_10016c60()(bp(g_100bb3b8()), bp(u(rs)), *up(api + 0x10c));
    pow_chain_fstp(g_100231f0(), reinterpret_cast<const float*>(rs + 21), g_100231e8(), g_100231e0(), fn_10017d70(),
                   &at<float>(bp(g_100bb3dc()), 0x1dd4));
    float* k = &at<float>(bp(g_100bb3dc()), 0x1dd4);
    fmul3_fstp(&at<float>(bp(g_100bb288()), 0xa8), k, g_100231d8(), k);
    uint32_t n = list_first_10015fd0()(up(g_100bb3dc() + 0x1ddc));
    while (n) {
        *up(n + 0x48) &= rs[14];  // 0x100baab8
        const uint32_t next = list_next_10015ea0()(g_100bb3dc() + 0x1ddc, up(n));
        float* m1 = &at<float>(bp(n), 0x3c);
        float* m2 = &at<float>(bp(n), 0x40);
        terrain_node_metrics_10013570()(bp(n), m1, m2);
        int list;
        if (at<float>(bp(n), 0x5c) >= *m1) {  // FCOMP/TEST AH,1: NaN geht in den anderen Zweig
            terrain_block_classify_10014970()(bp(n));
            *up(n + 0x58) = 1;
            list = *up(n + 0x48) ? 0x1df4 : 0x1dec;
        } else {
            terrain_block_classify_10014970()(bp(n));
            if (*up(n + 0x58)) *up(n + 0x58) = 0;
            list = *up(n + 0x48) ? 0x1df4 : 0x1de4;
        }
        list_push_back_10015ec0()(up(g_100bb3dc() + list), up(n));
        *up(n + 0x34) = *up(n + 0x3c);
        *up(n + 0x38) = *up(n + 0x40);
        n = next;
    }
    return 1;
}
D3D_HOOK(0x1000e230, terrain_render_setup_1000e230, "8b 4c 24 04 83 ec 24");
