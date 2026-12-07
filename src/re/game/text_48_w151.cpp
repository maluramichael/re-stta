// Nachbauten aus dem Adressbereich 0x480000 bis 0x48ffff (Paket w15_4): Knotenvorgaben des KI-Editors aus der Registry,
// Netzwerkdatei lesen und schreiben, Knoten nach Typ umnummerieren, Strahltest, Ausrichtung der Prog-Gruppen.
// Beleg: ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = int>
T& at(int p, int offset) {
    return at<T>(reinterpret_cast<void*>(p), offset);
}
const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
// FCOMP + FNSTSW + TEST AH,0x40: gleich oder ungeordnet (NaN).
bool eq_or_unordered(double a, double b) {
    return !(a < b) && !(a > b);
}

auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_fprintf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e502);
auto* const fn_54e534 = re::orig<int __cdecl(void*, int, int, void*)>(0x54e534);  // qsort
auto* const ai_edit_node_save_registry_485b40 = re::orig<int __cdecl(void*)>(0x485b40);
auto* const scan_value_fmt_56a388_5452f0 = re::orig<int __cdecl(const char*, uint32_t*)>(0x5452f0);
auto* const list_find_obj_field8_48bc40 = re::orig<uint8_t* __cdecl(int, uint32_t)>(0x48bc40);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const triangle_hit_normal_5491a0 =
    re::orig<int __cdecl(void*, float*, float*, float, float*, float*, void*, void*)>(0x5491a0);
auto* const fn_548fb0 = re::orig<int __cdecl(void*, float*, float*, float, float*, float*, void*)>(0x548fb0);
auto* const grid_tri_vec3_543f60 = re::orig<int __cdecl(int, const float*, void*)>(0x543f60);
auto* const grid_color_at_544cf0 = re::orig<uint32_t __cdecl(int, float, float)>(0x544cf0);
auto* const read_line_48bf30 = re::orig<int __cdecl(void*, char*)>(0x48bf30);
auto* const line_kind_48bf90 = re::orig<int __cdecl(const char*)>(0x48bf90);
auto* const parse_record_n_48c040 = re::orig<int __cdecl(void*, const char*)>(0x48c040);
auto* const parse_record_l_48c0a0 = re::orig<int __cdecl(void*, const char*)>(0x48c0a0);
auto* const tree_find_by_scanned_key_48c150 = re::orig<void* __cdecl(void*, const char*)>(0x48c150);
auto* const scan_c_int_int_match_48c1a0 = re::orig<int __cdecl(void*, const char*, int)>(0x48c1a0);
auto* const scan_c_int_str_48c1f0 = re::orig<int __cdecl(void*, const char*, int, char*)>(0x48c1f0);
auto* const graph_node_find_or_add_48bc80 = re::orig<void* __cdecl(void*, const void*, void*, uint32_t)>(0x48bc80);
auto* const obj_link_pair_48ad00 = re::orig<int __cdecl(void*, void*, void*)>(0x48ad00);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const heap_alloc_zero = re::orig<void* __cdecl(int, int)>(0x5323e0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const fn_48a240 = re::orig<int __cdecl(void*)>(0x48a240);
auto* const tree_build_1c_48a080 = re::orig<int __cdecl(void*)>(0x48a080);
auto* const tree_build_24_489ed0 = re::orig<int __cdecl(void*)>(0x489ed0);
auto* const text_draw_quads_4813a0 = re::orig<int __cdecl(int, const char*, const float*, int, uint32_t)>(0x4813a0);
auto* const segment_ray_hit_48d250 =
    re::orig<int __cdecl(void*, void*, float, const float*, const float*, float*, float*)>(0x48d250);
auto* const ray_hit_sphere_48d540 =
    re::orig<int __cdecl(void*, void*, const float*, const float*, float*, float*)>(0x48d540);
auto* const sort_entries_by_58_48dc70 = re::orig<int __cdecl(void*, uint32_t)>(0x48dc70);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
auto* const quat_from_vectors_fallback_53c220 =
    re::orig<void __cdecl(const float*, const float*, const float*, float*)>(0x53c220);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const best_entry_48e740 = re::orig<void* __cdecl(void*, uint32_t*)>(0x48e740);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const send_12f_48dc90 = re::orig<int __cdecl(int, int)>(0x48dc90);
auto* const array_resolve_handles_48e690 = re::orig<unsigned __cdecl(int, void*, int)>(0x48e690);
auto* const array_compact_48e620 = re::orig<unsigned __cdecl(void*)>(0x48e620);
auto* const collect_nonzero_entries_48e7b0 = re::orig<int __cdecl(void*, int*)>(0x48e7b0);
auto* const source_release_48dba0 = re::orig<int __cdecl(void*, void*)>(0x48dba0);
auto* const align_set_direction_48e4f0 = re::orig<void __cdecl(int, void*, int, int, int)>(0x48e4f0);
auto* const copy_entries_48e700 = re::orig<void* __cdecl(void*, void*)>(0x48e700);
auto* const send_prog_list_48e890 = re::orig<int __cdecl(int)>(0x48e890);
auto* const source_set_48db10 = re::orig<int __cdecl(void*, void*)>(0x48db10);
auto* const fn_48dcb0 = re::orig<int __cdecl(int, void*, int, int, const float*, uint32_t, int)>(0x48dcb0);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);  // ST0
auto* const effect_spawn_4a48f0 = re::orig<int __cdecl(void*, const void*)>(0x4a48f0);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);

int& g_5b234c = re::global<int>(0x5b234c);
uint32_t& g_5b312c = re::global<uint32_t>(0x5b312c);
int& g_56a854 = re::global<int>(0x56a854);
uint32_t& g_56a85c = re::global<uint32_t>(0x56a85c);
int& g_5b318c = re::global<int>(0x5b318c);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c78c = re::global<const float>(0x55c78c);

// Zeichenpuffer der Meldungen im Bindungsdialog.
char* msg_buffer() {
    return reinterpret_cast<char*>(0x5b21f4);
}
}  // namespace

// KI-Editor: Vorgaben eines Knotens aus der Registry lesen (Schlüssel wie 0x485b40: HKLM\software,
// "BTS\AI_Edit\v1.00.000", Text 1 der Ressourcen, "Node Type %d" mit dem Byte +0xe). Je Schalter fFlags nach +0xc,
// fRadius nach +0x1c, szNote nach +0x44; fehlt ein Wert, gilt der Eintrag der Tabelle 0x5692d8 (16 Byte je Typ) und am
// Ende wird der Knoten über 0x485b40 zurückgeschrieben (dessen Ergebnis ist die Rückgabe). Sonst 1, auch wenn +0xc den
// Wert 2 hat.
// FUNCTION: STTA 0x485d00
int __cdecl ai_edit_node_load_registry_485d00(uint8_t* a, int want_flags, int want_radius, int want_note) {
    uint32_t* const data = reinterpret_cast<uint32_t*>(a + 0xc);
    if (*data == 2) return 1;
    HKEY software = nullptr, edit_key = nullptr, type_key = nullptr, node_key = nullptr;
    int missing = 0;
    DWORD size = 0, type = 0;
    char name[0x100];
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, str_at(0x560054), 0, 0x2001f, &software) == 0 &&
        RegCreateKeyExA(software, str_at(0x56a300), 0, nullptr, 0, 0x2001f, nullptr, &edit_key, &size) == 0 &&
        LoadStringA(static_cast<HINSTANCE>(re::resource_module()), 1, name, 0x100) != 0 &&
        RegCreateKeyExA(edit_key, name, 0, nullptr, 0, 0x2001f, nullptr, &type_key, &size) == 0) {
        crt_sprintf(name, str_at(0x56a2f0), a[0xe]);
        if (RegCreateKeyExA(type_key, name, 0, nullptr, 0, 0x2001f, nullptr, &node_key, &size) == 0) {
            if (want_flags == 1) {
                size = 4;
                if (RegQueryValueExA(node_key, str_at(0x56a2e8), nullptr, &type, reinterpret_cast<BYTE*>(data),
                                     &size) != 0) {
                    missing = 1;
                    const uint32_t t = a[0xe];
                    *data = (re::global<uint32_t>(0x5692e0 + t * 16) & 0xff00ffff) | (t << 16);
                }
            }
            if (want_radius == 1) {
                size = 4;
                if (RegQueryValueExA(node_key, str_at(0x56a2e0), nullptr, &type, a + 0x1c, &size) != 0) {
                    missing = 1;
                    at<uint32_t>(a, 0x1c) = re::global<uint32_t>(0x5692e4 + a[0xe] * 16);
                }
            }
            if (want_note == 1) {
                size = 7;
                if (RegQueryValueExA(node_key, str_at(0x56a2d8), nullptr, &type, a + 0x44, &size) != 0) {
                    strncpy_crt(reinterpret_cast<char*>(a + 0x44), str_at(0x5692d8 + a[0xe] * 16), 7);
                    missing = 1;
                }
            }
        }
    }
    if (node_key) RegCloseKey(node_key);
    if (type_key) RegCloseKey(type_key);
    if (edit_key) RegCloseKey(edit_key);
    if (software) RegCloseKey(software);
    if (missing) return ai_edit_node_save_registry_485b40(a);
    return 1;
}
RE_HOOK(0x485d00, ai_edit_node_load_registry_485d00, "81 ec 1c 01 00 00");

// Bindungsdialog: ist Schalter 0x416 gesetzt, für die Felder 0x412 und 0x413 den Hexwert aus 0x5b2350 lesen, Knoten in
// g_5b234c suchen (muss grün sein, Typ 0x10000 in +0xc) und in die obere (Feld 0x417 die untere) Hälfte von *binding
// schreiben, Feldtext neu setzen. Fehler: Meldung in 0x5b21f4, MessageBox, *binding = 0, Rückgabe 0. Sonst 1.
// FUNCTION: STTA 0x486280
int __cdecl binding_dialog_apply_486280(HWND dlg, uint32_t* binding) {
    const int ids[2] = {0x412, 0x413};
    for (uint32_t i = 0; i < 2; ++i) {
        const int id = ids[i];
        HWND const item = GetDlgItem(dlg, id);
        if (!IsDlgButtonChecked(dlg, 0x416)) continue;
        uint32_t value = 0;
        if (!scan_value_fmt_56a388_5452f0(str_at(0x5b2350), &value) || static_cast<int>(value) < 0) {
            crt_sprintf(msg_buffer(), str_at(0x56a340));
        } else {
            uint8_t* const node = list_find_obj_field8_48bc40(g_5b234c, value);
            if (!node) {
                crt_sprintf(msg_buffer(), str_at(0x56a374), value);
            } else if ((at<uint32_t>(node, 0xc) & 0xff0000) != 0x10000) {
                crt_sprintf(msg_buffer(), str_at(0x56a35c), value);
            } else {
                const uint32_t old = *binding;
                if (id == 0x417) {
                    *binding = ((old ^ value) & 0xffff) ^ old;
                } else {
                    *binding = (old & 0xffff) | (value << 16);
                }
                char text[0x100];
                crt_sprintf(text, str_at(0x56a388), value);
                SetWindowTextA(item, text);
                InvalidateRect(item, nullptr, FALSE);
                continue;
            }
        }
        MessageBoxA(dlg, msg_buffer(), str_at(0x56a324), 0);
        *binding = 0;
        return 0;
    }
    return 1;
}
RE_HOOK(0x486280, binding_dialog_apply_486280, "81 ec 14 01 00 00 53");

// Bodenhöhe an pos (0x544540, 0 bei Fehlschlag). Mit Objektliste (objs+0x28, Zähler und Zeiger) senkrecht von z = 1000
// nach unten gegen alle Objekte ohne Bit 2 in +0x20 testen (mit normal über 0x5491a0, sonst 0x548fb0); bei Treffer gilt
// dessen z, wenn es über dem Boden liegt. Ohne Treffer Normale (0x543f60) und Farbe des Bodens (0x544cf0, dreifach).
// Rückgabe 1.
// FUNCTION: STTA 0x488fd0
int __cdecl ground_height_objects_488fd0(int grid, int /*unbenutzt*/, uint8_t* objs, float* pos, void* normal,
                                         uint32_t* color) {
    int hit = 0;
    float best = 1000000.0f;
    float origin[3] = {pos[0], pos[1], 1000.0f};
    float dir[3] = {0.0f, 0.0f, -1.0f};
    float point[3];
    if (!grid_tri_height_544540(grid, pos)) return 0;
    const float ground = pos[2];
    if (objs) {
        const uint32_t* const list = at<uint32_t*>(objs, 0x28);
        if (list && list[0]) {
            for (uint32_t i = 0; i < at<uint32_t*>(objs, 0x28)[0]; ++i) {
                uint8_t* const o = reinterpret_cast<uint8_t*>(at<uint32_t*>(objs, 0x28)[i + 1]);
                if (!o || (o[0x20] & 4)) continue;
                const int r = normal ? triangle_hit_normal_5491a0(o, origin, dir, 1000.0f, point, &best, normal, color)
                                     : fn_548fb0(o, origin, dir, 1000.0f, point, &best, color);
                if (r) hit = 1;
            }
        }
        if (hit) {
            if (point[2] > ground) pos[2] = point[2];
            return 1;
        }
        if (normal) grid_tri_vec3_543f60(grid, pos, normal);
    }
    if (color) {
        const uint32_t c = grid_color_at_544cf0(grid, pos[0], pos[1]);
        color[0] = c;
        color[1] = c;
        color[2] = c;
    }
    return 1;
}
RE_HOOK(0x488fd0, ground_height_objects_488fd0, "83 ec 30 56 8b 74 24 44");

// Netzwerkdatei path zeilenweise lesen (0x48bf30, Art per 0x48bf90): N beginnt einen Knoten (Satz 0x54 Byte, 0x48c040),
// L sammelt Verbindungen (je 0x18 Byte), Zeilen der Art 4 suchen Objekte in tree, 5 und 6 füllen +0x38 und +0x3c des
// Satzes, Art 7 beendet. Vor jedem neuen Knoten und am Ende: g_5b312c über die Knotennummer heben, Knoten anlegen
// (0x48bc80) und die gesammelten Objekte verknüpfen (0x48ad00, Bit 0 in +0x20). Rückgabe fclose, 0 ohne Datei. Rahmen
// wie im Original.
// FUNCTION: STTA 0x48c240
int __cdecl fn_48c240(int tree, uint8_t* graph, const char* path) {
    struct Frame {
        uint8_t rec[0x54];
        char line[0xbb8];
        uint8_t* objs[1000];
        uint8_t links[3000 * 0x18];
    };
    Frame fr;
    void* const f = crt_fopen(path, str_at(0x560a78));
    if (!f) return 0;
    uint32_t nobj = 0;
    uint32_t nlink = 0;
    int have = 0;
    const auto flush = [&] {
        const uint32_t id = at<uint32_t>(fr.rec, 0);
        if (!(id < g_5b312c)) g_5b312c = id + 1;
        at<uint32_t>(fr.rec, 4) &= 0xfffffe02;
        uint8_t* const node = static_cast<uint8_t*>(graph_node_find_or_add_48bc80(graph, fr.rec, fr.links, nlink));
        if (node && nobj) {
            for (uint32_t i = 0; i < nobj; ++i) {
                uint8_t* const o = fr.objs[i];
                if (obj_link_pair_48ad00(graph, node, o)) at<uint32_t>(o, 0x20) |= 1;
            }
            nobj = 0;
        }
        nlink = 0;
    };
    for (;;) {
        const int more = read_line_48bf30(f, fr.line);
        bool stop = false;
        switch (line_kind_48bf90(fr.line)) {
            case 2:
                if (have) flush();
                have = parse_record_n_48c040(fr.rec, fr.line);
                break;
            case 3:
                if (have && parse_record_l_48c0a0(fr.links + nlink * 0x18, fr.line)) ++nlink;
                break;
            case 4:
                if (have && tree) {
                    fr.objs[nobj] =
                        static_cast<uint8_t*>(tree_find_by_scanned_key_48c150(reinterpret_cast<void*>(tree), fr.line));
                    if (fr.objs[nobj]) ++nobj;
                }
                break;
            case 5:
                if (have) {
                    const int v = scan_c_int_int_match_48c1a0(graph, fr.line, at<int>(fr.rec, 0));
                    if (v) at<int>(fr.rec, 0x38) = v;
                }
                break;
            case 6:
                if (have)
                    scan_c_int_str_48c1f0(graph, fr.line, at<int>(fr.rec, 0), reinterpret_cast<char*>(fr.rec + 0x3c));
                break;
            case 7:
                stop = true;
                break;
            default:
                break;
        }
        if (stop || !more) break;
    }
    if (have) flush();
    return crt_fclose(f);
}
RE_HOOK(0x48c240, fn_48c240, "b8 f4 34 01 00 e8 c6 24 0c 00");

// Knoten der Liste g+8 nach Typ (+0xe des Knotens) stabil absteigend umnummerieren (Zählsortierung über 255 Typen,
// Tabelle alte Nummer -> neue Nummer), Nummern in +8 und beide Hälften von +0x40 umsetzen, danach 0x48a240, 0x48a080,
// 0x489ed0. Rückgabe deren letztes Ergebnis, 0 ohne Speicher.
// FUNCTION: STTA 0x48c4a0
int __cdecl graph_renumber_by_type_48c4a0(uint8_t* g) {
    int count[256] = {};  // Original: 255 Zähler auf dem Stapel
    uint32_t max_id = 0;
    void* const list = g + 8;
    for (void* e = list_first(list); e; e = list_next(list, e)) {
        uint8_t* const n = at<uint8_t*>(e, 8);
        if (at<uint32_t>(n, 8) > max_id) max_id = at<uint32_t>(n, 8);
        ++count[n[0xe]];
    }
    int* const map = static_cast<int*>(heap_alloc_zero(at<int>(g, 4), static_cast<int>(max_id * 4 + 4)));
    if (!map) return 0;
    int sum = 0;
    for (int i = 0; i < 0xff; ++i) {
        sum += count[i];
        count[i] = sum;
    }
    for (void* e = list_first(list); e; e = list_next(list, e)) {
        uint8_t* const n = at<uint8_t*>(e, 8);
        map[at<uint32_t>(n, 8)] = --count[n[0xe]];
    }
    for (void* e = list_first(list); e; e = list_next(list, e)) {
        uint8_t* const n = at<uint8_t*>(e, 8);
        at<int>(n, 8) = map[at<uint32_t>(n, 8)];
        const uint32_t v = at<uint32_t>(n, 0x40);
        at<uint32_t>(n, 0x40) = (static_cast<uint32_t>(map[v >> 16]) << 16) | static_cast<uint32_t>(map[v & 0xffff]);
    }
    heap_free(map);
    fn_48a240(g);
    tree_build_1c_48a080(g);
    return tree_build_24_489ed0(g);
}
RE_HOOK(0x48c4a0, graph_renumber_by_type_48c4a0, "81 ec fc 03 00 00 b9 ff 00 00 00");

// Netzwerkdatei schreiben: Kopfzeile, je Knoten "N" (Nummer, +0xc, Position, Radius), seine Verbindungen "L" (eigene
// Nummer zuerst, Gewicht +0 bzw. +4 je Richtung), Namen aus +0x28 als "F", +0x40 als "B", Text +0x44 als "A", am Ende
// die Zähler. Ohne Datei Systemfehlertext per MessageBox. Rückgabe fclose bzw. MessageBoxA.
// FUNCTION: STTA 0x48c5d0
int __cdecl network_file_write_48c5d0(int /*unbenutzt*/, uint8_t* g, const char* path) {
    int nodes = 0, links = 0, names = 0;
    void* const f = crt_fopen(path, str_at(0x563c24));
    if (!f) {
        char* text = nullptr;
        GetLastError();
        FormatMessageA(0x3100, nullptr, GetLastError(), 0, reinterpret_cast<LPSTR>(&text), 0, nullptr);
        return MessageBoxA(nullptr, text, str_at(0x56aa0c), 0);
    }
    crt_fprintf(f, str_at(0x56aa90), '/', '/');
    void* const list = g + 8;
    for (void* e = list_first(list); e; e = list_next(list, e)) {
        uint8_t* const n = at<uint8_t*>(e, 8);
        ++nodes;
        crt_fprintf(f, str_at(0x56aa78), 'N', at<int>(n, 8), at<int>(n, 0xc), static_cast<double>(at<float>(n, 0x10)),
                    static_cast<double>(at<float>(n, 0x14)), static_cast<double>(at<float>(n, 0x18)),
                    static_cast<double>(at<float>(n, 0x1c)));
        for (void* le = list_first(n); le; le = list_next(n, le)) {
            uint8_t* const l = at<uint8_t*>(le, 8);
            ++links;
            uint8_t* const a = at<uint8_t*>(l, 0xc);
            uint8_t* const b = at<uint8_t*>(l, 0x10);
            if (a == n) {
                crt_fprintf(f, str_at(0x56aa64), 'L', at<int>(a, 8), at<int>(b, 8), at<int>(l, 0x14),
                            static_cast<double>(at<float>(l, 0)), at<int>(l, 8));
            } else {
                crt_fprintf(f, str_at(0x56aa64), 'L', at<int>(b, 8), at<int>(a, 8), at<int>(l, 0x14),
                            static_cast<double>(at<float>(l, 4)), at<int>(l, 8));
            }
        }
        const uint32_t* const arr = at<uint32_t*>(n, 0x28);
        if (arr && arr[0]) {
            for (uint32_t i = 0; i < at<uint32_t*>(n, 0x28)[0]; ++i) {
                crt_fprintf(f, str_at(0x56aa5c), 'F', reinterpret_cast<char*>(at<uint32_t*>(n, 0x28)[i + 1]) + 8);
                ++names;
            }
        }
        if (at<int>(n, 0x40)) crt_fprintf(f, str_at(0x56aa50), 'B', at<int>(n, 8), at<int>(n, 0x40));
        if (n[0x44]) crt_fprintf(f, str_at(0x56aa44), 'A', at<int>(n, 8), reinterpret_cast<char*>(n + 0x44));
    }
    crt_fprintf(f, str_at(0x56aa14), '/', '/', nodes, links, names);
    return crt_fclose(f);
}
RE_HOOK(0x48c5d0, network_file_write_48c5d0, "55 8b ec 83 e4 f8 83 ec 1c");

// Verbindung l zeichnen (nur wenn g_56a854): Farbe nach Bits 3/4 in +0x14 bzw. Bit 8 in +0xc beider Knoten, Linie über
// die Funktion in drv+0xe4. Zwischen gewöhnlichen Knoten (Typ unter 0x30000, nicht 1 oder 2) zusätzlich die Gewichte
// als Text in die Mitte (0x4813a0); sonst eigene Farben nach Bits 6/7/8.
// FUNCTION: STTA 0x48cd60
int __cdecl link_draw_48cd60(int ctx, uint8_t* drv, float* l) {
    using DrawFn = int(__cdecl*)(int, float*, float*, uint32_t*, uint32_t*);
    if (!g_56a854) return 0;
    const uint32_t flags = at<uint32_t>(l, 0x14);
    uint32_t c1 = 0, c2 = 0, c3 = 0;
    if (flags & 0x18) {
        c1 = c2 = (flags & 8) ? 0xfffc4373u : 0xffab6d02u;
    } else if ((at<uint32_t>(at<uint8_t*>(l, 0xc), 0xc) & 0x100) &&
               (at<uint32_t>(at<uint8_t*>(l, 0x10), 0xc) & 0x100)) {
        c1 = c2 = 0xffff0000u;
    } else {
        c1 = 0xff0000ffu;
        c2 = 0xff00ff00u;
    }
    uint8_t* const a = at<uint8_t*>(l, 0xc);
    const DrawFn draw = at<DrawFn>(drv, 0xe4);
    const uint32_t ta = at<uint32_t>(a, 0xc) & 0xff0000;
    if (ta != 0x10000) {
        uint8_t* const b = at<uint8_t*>(l, 0x10);
        const uint32_t tb = at<uint32_t>(b, 0xc) & 0xff0000;
        if (tb != 0x10000 && ta != 0x20000 && tb != 0x20000 && ta < 0x30000 && tb < 0x30000) {
            char text[0x100];
            if (eq_or_unordered(l[0], l[1])) {
                draw(ctx, reinterpret_cast<float*>(a + 0x10), reinterpret_cast<float*>(b + 0x10), &c1, nullptr);
                crt_sprintf(text, str_at(0x569208), static_cast<double>(l[0]));
            } else {
                draw(ctx, reinterpret_cast<float*>(a + 0x10), reinterpret_cast<float*>(b + 0x10), &c1, &c2);
                crt_sprintf(text, str_at(0x56aad0), static_cast<double>(l[0]), static_cast<double>(l[1]));
            }
            uint8_t* const nb = at<uint8_t*>(l, 0x10);
            uint8_t* const na = at<uint8_t*>(l, 0xc);
            float mid[3];
            mid[0] = (at<float>(nb, 0x10) + at<float>(na, 0x10)) * x7_const_55c308;
            mid[1] = (at<float>(nb, 0x14) + at<float>(na, 0x14)) * x7_const_55c308;
            mid[2] = (at<float>(nb, 0x18) + at<float>(na, 0x18)) * x7_const_55c308;
            return text_draw_quads_4813a0(0, text, mid, 0, g_56a85c);
        }
    }
    uint32_t* col = &c1;
    uint32_t* col2 = nullptr;
    if (!(flags & 0x18)) {
        if (flags & 0x100) {
            c3 = 0xff004f0fu;
            col = &c3;
        } else if (flags & 0x80) {
            c3 = 0xffff0080u;
            c1 = 0xffffffffu;
            col2 = &c3;
        } else {
            c3 = (flags & 0x40) ? 0xffff0080u : 0xffadd1d8u;
            col = &c3;
        }
    }
    return draw(ctx, reinterpret_cast<float*>(a + 0x10), reinterpret_cast<float*>(at<uint8_t*>(l, 0x10) + 0x10), col,
                col2);
}
RE_HOOK(0x48cd60, link_draw_48cd60, "a1 54 a8 56 00 81 ec 18 01 00 00");

// Strahl o + t*d gegen alle Knoten (Kugel, 0x48d540, nur mit out_node) und Verbindungen (Strecke mit Radius r,
// 0x48d250, nur mit out_link; jede Verbindung über Bit 6 in +0x14 nur einmal je Knotenpaar) des Graphen g testen,
// Startabstand *max_dist. Der nächste Treffer landet im passenden Ausgang, der andere wird 0. Rückgabe 1 bei Treffer,
// sonst 0.
// FUNCTION: STTA 0x48d660
int __cdecl graph_pick_nearest_48d660(uint8_t* g, const float* o, const float* d, float r, int, int,
                                      const float* max_dist, uint8_t** out_node, uint8_t** out_link) {
    uint8_t* best_link = nullptr;
    uint8_t* best_node = nullptr;
    float dist = *max_dist;
    float point[3];
    void* const list = g + 8;
    void* e = list_first(list);
    if (!e) return 0;
    do {
        uint8_t* const n = at<uint8_t*>(e, 8);
        if (out_link) {
            for (void* le = list_first(n); le; le = list_next(n, le)) {
                uint8_t* const l = at<uint8_t*>(le, 8);
                if (!(l[0x14] & 0x40) && segment_ray_hit_48d250(g, l, r, o, d, point, &dist)) {
                    best_link = l;
                    best_node = nullptr;
                }
                at<uint32_t>(l, 0x14) ^= 0x40;
            }
        }
        if (out_node && ray_hit_sphere_48d540(g, n, o, d, point, &dist)) {
            best_node = n;
            best_link = nullptr;
        }
        e = list_next(list, e);
    } while (e);
    if (best_link) {
        if (out_node) *out_node = nullptr;
        if (out_link) *out_link = best_link;
        return 1;
    }
    if (best_node) {
        if (out_node) *out_node = best_node;
        if (out_link) *out_link = nullptr;
        return 1;
    }
    return 0;
}
RE_HOOK(0x48d660, graph_pick_nearest_48d660, "83 ec 18 8b 44 24 34 53");

// Prog-Formation aus n Einheiten aufbauen: Einheiten sortieren (0x48dc70), Blickrichtung der ersten (+0xc4:
// +0x54/+0x58) als Drehung, je Einheit relative Position (+0xc4: +0x1c/+0x20) und Richtung gedreht in prog+0x48 (je
// 0x20 Byte, +0x18 = Einheit+0x10, +0x1c = Einheit) schreiben; Blickrichtung der Gruppe aus dem besten Eintrag
// (0x48e740) mit Protokoll. Ohne Richtung (Länge wie g_volume_min) Abbruch ohne +0x68. Am Ende prog+0x68 = n.
// FUNCTION: STTA 0x48e9d0
void __cdecl fn_48e9d0(int /*unbenutzt*/, uint8_t* prog, uint8_t** units, uint32_t n) {
    if (n == 0) {
        at<uint32_t>(prog, 0x68) = n;
        return;
    }
    sort_entries_by_58_48dc70(units, n);
    float up[3] = {0.0f, 1.0f, 0.0f};
    float fallback[3] = {0.0f, 0.0f, 1.0f};
    float dir[3] = {at<float>(at<uint8_t*>(units[0], 0xc4), 0x54), at<float>(at<uint8_t*>(units[0], 0xc4), 0x58), 0.0f};
    if (eq_or_unordered(vec3_normalize_53ca50(dir), g_volume_min)) return;
    float quat[4];
    float mat[16];
    quat_from_vectors_fallback_53c220(dir, up, fallback, quat);
    quat_to_matrix4_53cb90(mat, quat);
    for (uint32_t i = 0, off = 0; i < n; ++i, off += 0x20) {
        uint8_t* const u = units[i];
        float rel[3];
        rel[0] = at<float>(at<uint8_t*>(u, 0xc4), 0x1c) - at<float>(at<uint8_t*>(units[0], 0xc4), 0x1c);
        rel[1] = at<float>(at<uint8_t*>(u, 0xc4), 0x20) - at<float>(at<uint8_t*>(units[0], 0xc4), 0x20);
        rel[2] = 0.0f;
        matrix_transform_vec3_53c7d0(mat, rel, reinterpret_cast<float*>(at<uint8_t*>(prog, 0x48) + off + 0xc));
        matrix_transform_vec3_53c7d0(mat, &at<float>(at<uint8_t*>(u, 0xc4), 0x54),
                                     reinterpret_cast<float*>(at<uint8_t*>(prog, 0x48) + off));
        at<uint32_t>(at<uint8_t*>(prog, 0x48), off + 0x18) = at<uint32_t>(u, 0x10);
        at<uint8_t*>(at<uint8_t*>(prog, 0x48), off + 0x1c) = u;
    }
    at<int>(prog, 0x60) = 1;
    at<float>(prog, 0x5c) = 1.0f;
    uint8_t* const best = static_cast<uint8_t*>(best_entry_48e740(prog, nullptr));
    if (!best) {
        at<int>(prog, 0x50) = 0;
        at<float>(prog, 0x54) = -1.0f;
        at<int>(prog, 0x58) = 0;
        bt_log(str_at(0x56aca8));
    } else {
        float* const face = &at<float>(prog, 0x50);
        face[0] = -at<float>(at<uint8_t*>(best, 0xc4), 0x54);
        face[1] = -at<float>(at<uint8_t*>(best, 0xc4), 0x58);
        at<int>(prog, 0x58) = 0;
        if (eq_or_unordered(vec3_normalize_53ca50(face), g_volume_min)) {
            at<int>(prog, 0x50) = 0;
            at<float>(prog, 0x54) = -1.0f;
            at<int>(prog, 0x58) = 0;
        }
        uint8_t* const c4 = at<uint8_t*>(best, 0xc4);
        bt_log(str_at(0x56acc0), static_cast<double>(at<float>(c4, 0x54)), static_cast<double>(at<float>(c4, 0x58)));
    }
    at<uint32_t>(prog, 0x68) = n;
}
RE_HOOK(0x48e9d0, fn_48e9d0, "81 ec 84 00 00 00 53 55 56");

// Formation von b nach a übernehmen: besten Eintrag von a (0x48e740) an die erste Stelle tauschen, die ersten
// min(a+0x68, b+0x68) Einträge (Position und Richtung) aus b kopieren, die Einheiten ab der zweiten sortieren (qsort,
// 0x48e7f0) und mit +0x10 wieder eintragen. Rückgabe 1, 0 ohne besten Eintrag.
// FUNCTION: STTA 0x48ec90
int __cdecl fn_48ec90(uint8_t* a, uint8_t* b) {
    uint32_t n = at<uint32_t>(a, 0x68);
    if (n >= at<uint32_t>(b, 0x68)) n = at<uint32_t>(b, 0x68);
    uint32_t idx = 0;
    uint8_t* units[40];
    uint8_t* const best = static_cast<uint8_t*>(best_entry_48e740(a, &idx));
    if (!best) return 0;
    if (idx) {
        uint32_t tmp[8];
        uint8_t* const arr = at<uint8_t*>(a, 0x48);
        std::memcpy(tmp, arr, 0x20);
        std::memcpy(arr, arr + idx * 0x20, 0x20);
        std::memcpy(at<uint8_t*>(a, 0x48) + idx * 0x20, tmp, 0x20);
    }
    units[0] = best;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t off = i * 0x20;
        std::memcpy(at<uint8_t*>(a, 0x48) + off, at<uint8_t*>(b, 0x48) + off, 12);
        std::memcpy(at<uint8_t*>(a, 0x48) + off + 0xc, at<uint8_t*>(b, 0x48) + off + 0xc, 12);
        units[i] = at<uint8_t*>(at<uint8_t*>(a, 0x48), off + 0x1c);
    }
    if (n > 1) fn_54e534(&units[1], static_cast<int>(n - 1), 4, reinterpret_cast<void*>(0x48e7f0));
    for (uint32_t i = 0; i < n; ++i) {
        at<uint32_t>(at<uint8_t*>(a, 0x48), i * 0x20 + 0x18) = at<uint32_t>(units[i], 0x10);
        at<uint8_t*>(at<uint8_t*>(a, 0x48), i * 0x20 + 0x1c) = units[i];
    }
    return 1;
}
RE_HOOK(0x48ec90, fn_48ec90, "81 ec cc 00 00 00 53");

// Prog name von target mit "Prog 0" abgleichen: beide auflösen und verdichten, gleiche Einheiten (nach 0x48e870
// sortiert, +0x10 je Stelle gleich) behalten die Ausrichtung (0x48e4f0, Nachricht 0x266), sonst neue Liste senden;
// Einträge von Prog 0 übernehmen und Quelle setzen. Rückgabe das Prog name (0 wenn eines fehlt).
// FUNCTION: STTA 0x48ef10
int __cdecl prog_sync_from_prog0_48ef10(int target, int name) {
    const int prog = send_12f_48dc90(target, name);
    const int prog0 = send_12f_48dc90(target, reinterpret_cast<int>(str_at(0x56ac58)));
    if (!prog || !prog0) return prog;
    void* const p = reinterpret_cast<void*>(prog);
    void* const p0 = reinterpret_cast<void*>(prog0);
    array_resolve_handles_48e690(target, p0, 0);
    array_resolve_handles_48e690(target, p, 0);
    array_compact_48e620(p0);
    array_compact_48e620(p);
    int same = 0;
    int list0[40];
    int list1[40];
    const uint32_t n0 = static_cast<uint32_t>(collect_nonzero_entries_48e7b0(p0, list0));
    const uint32_t n1 = static_cast<uint32_t>(collect_nonzero_entries_48e7b0(p, list1));
    if (n0 == n1) {
        fn_54e534(list0, static_cast<int>(n0), 4, reinterpret_cast<void*>(0x48e870));
        fn_54e534(list1, static_cast<int>(n1), 4, reinterpret_cast<void*>(0x48e870));
        uint32_t i = 0;
        for (; i < n0; ++i) {
            if (at<int>(list0[i], 0x10) != at<int>(list1[i], 0x10)) break;
        }
        if (i == n0) same = 1;
    }
    source_release_48dba0(p0, p);
    if (same) {
        align_set_direction_48e4f0(target, p, 0x266, 0x3f800000, 1);
        copy_entries_48e700(p0, p);
    } else {
        copy_entries_48e700(p0, p);
        send_prog_list_48e890(target);
    }
    source_set_48db10(p0, p);
    return prog;
}
RE_HOOK(0x48ef10, prog_sync_from_prog0_48ef10, "8b 44 24 08 81 ec 44 01 00 00");

// "Prog 0" von target bewegen: Maßstab aus *scale_in, sonst +0x5c (bei +0x60) oder 1.0; Richtung aus dir_in, sonst
// +0x50 (bei +0x60) oder umgekehrte Blickrichtung des besten Eintrags (Vorgabe 0,-1,0). Weiter an 0x48dcb0, Richtung
// und Maßstab nach +0x50/+0x5c (mit propagate auch ins Unter-Prog +0x64, Protokoll). Bei Nachricht 0x266 mit spawn:
// Effekt an 0x5b3160, wenn der beste Eintrag weiter als g_float_55c78c (Quadrat) entfernt ist und g_5b318c frei ist.
// FUNCTION: STTA 0x48f060
void __cdecl fn_48f060(int target, int msg, int arg2, const float* dir_in, const uint32_t* scale_in, int propagate,
                       int spawn) {
    uint8_t* const prog = reinterpret_cast<uint8_t*>(send_12f_48dc90(target, reinterpret_cast<int>(str_at(0x56ac58))));
    if (!prog) return;
    array_resolve_handles_48e690(target, prog, 0);
    array_compact_48e620(prog);
    uint32_t scale;
    if (scale_in) {
        scale = *scale_in;
    } else if (at<int>(prog, 0x60)) {
        scale = at<uint32_t>(prog, 0x5c);
    } else {
        scale = 0x3f800000;
    }
    float local[3];
    const float* dir = dir_in;
    if (!dir) {
        dir = local;
        if (at<int>(prog, 0x60)) {
            std::memcpy(local, prog + 0x50, 12);
        } else {
            bool ok = false;
            uint8_t* const best = static_cast<uint8_t*>(best_entry_48e740(prog, nullptr));
            if (best) {
                const float* const c = &at<float>(at<uint8_t*>(best, 0xc4), 0x54);
                local[0] = -c[0];
                local[1] = -c[1];
                local[2] = 0.0f;
                ok = !eq_or_unordered(vec3_normalize_53ca50(local), g_volume_min);
            }
            if (!ok) {
                local[0] = 0.0f;
                local[1] = -1.0f;
                local[2] = 0.0f;
            }
        }
    }
    fn_48dcb0(target, prog, msg, arg2, dir, scale, propagate);
    uint8_t* const sub = at<uint8_t*>(prog, 0x64);
    if (sub && propagate) {
        bt_log(str_at(0x56acd8), sub + 8, static_cast<double>(dir[0]), static_cast<double>(dir[1]));
        std::memcpy(at<uint8_t*>(prog, 0x64) + 0x50, dir, 12);
        at<uint32_t>(at<uint8_t*>(prog, 0x64), 0x5c) = scale;
        at<int>(at<uint8_t*>(prog, 0x64), 0x60) = 1;
    }
    std::memcpy(prog + 0x50, dir, 12);
    at<uint32_t>(prog, 0x5c) = scale;
    at<int>(prog, 0x60) = 1;
    if (spawn && msg == 0x266) {
        uint8_t* const best = static_cast<uint8_t*>(best_entry_48e740(prog, nullptr));
        if (best &&
            vec3_dist_sq_53c960(&at<float>(at<uint8_t*>(best, 0xc4), 0x1c), &re::global<const float>(0x5b3160)) >
                g_float_55c78c &&
            g_5b318c == 0) {
            g_5b318c = effect_spawn_4a48f0(best, &re::global<const float>(0x5b3160));
        }
    }
}
RE_HOOK(0x48f060, fn_48f060, "83 ec 0c 55 8b 6c 24 14 56");

// Die sieben Progs eines Trupps (Prog 1 bis 6, dann Prog 0) mit Einheiten füllen: je Prog Plätze ab squad+0x164
// (Tabelle im Original als Sprungtabelle 0x48f498) plus ein Zusatzplatz, nur lebende Einheiten (Nachricht 0x11a, 0x21c
// ergibt 0), höchstens 40; dann Formation 0x48e9d0.
// FUNCTION: STTA 0x48f270
void __cdecl progs_assign_units_48f270(int target, uint8_t* squad) {
    struct Entry {
        uint32_t slot;
        uint32_t name;
        uint32_t count;
        int extra;
    };
    static const Entry table[7] = {
        {0x24, 0x56ad28, 6, 0x36}, {0x2a, 0x56ad20, 6, 0x37}, {0x30, 0x56ad18, 6, 0x38},  {0x36, 0x56ad10, 1, -1},
        {0x37, 0x56ad08, 1, -1},   {0x38, 0x56ad00, 1, -1},   {0x24, 0x56ac58, 0x15, -1},
    };
    for (uint32_t i = 0; i < 7; ++i) {
        const Entry& t = table[i];
        const int prog = send_12f_48dc90(target, static_cast<int>(t.name));
        if (!prog) continue;
        uint8_t* units[40];
        uint32_t n = 0;
        const auto take = [&](int unit) {
            if (!unit) return false;
            const int u = input_dispatch(target, 0x11a, at<int>(unit, 0x40), 0);
            if (!u) return false;
            if (input_dispatch(at<int>(u, 0xcc), 0x21c, 0, 0)) return false;
            units[n++] = reinterpret_cast<uint8_t*>(u);
            return true;
        };
        const int* const slots = &at<int>(squad, static_cast<int>(0x164 + t.slot * 4));
        for (uint32_t j = 0; j < t.count; ++j) {
            if (take(slots[j]) && n == 0x28) break;
        }
        if (t.extra != -1 && take(at<int>(squad, 0x164 + t.extra * 4)) && n == 0x28) return;
        fn_48e9d0(target, reinterpret_cast<uint8_t*>(prog), units, n);
    }
}
RE_HOOK(0x48f270, progs_assign_units_48f270, "81 ec bc 00 00 00 53 8b 5c 24 10");
