// Nachbauten aus dem Adressbereich 0x480000 bis 0x48ffff (Welle 16, Paket 4): nächster Punkt auf Polygonkanten,
// Randverfolgung über Kantenwinkel, Wegsuche über Knotenliste, Partikel und Nachrichten von GENERIC_FLAME. Beleg:
// ghidra/dump.py <adresse>. Gleitkomma in float wie die x87-FPU unter D3D7 (24 Bit, docs/architektur.md), FPATAN als
// Originalbefehl.
#include "re.h"

#include <windows.h>

#include <cstdint>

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
void copy3(void* dst, const void* src) {
    for (int i = 0; i < 3; ++i) static_cast<uint32_t*>(dst)[i] = static_cast<const uint32_t*>(src)[i];
}

// FPATAN wie im Original: atan2(y, x) auf der x87-FPU. Ist das Ergebnis größer als *best (FCOM + TEST AH,0x41, NaN gilt
// nicht als größer), wird es als float nach *best geschrieben und 1 zurückgegeben, sonst 0.
__declspec(naked) int __cdecl fpatan_store_if_greater(float /*y*/, float /*x*/, float* /*best*/) {
    __asm {
        fld dword ptr [esp + 4]
        fld dword ptr [esp + 8]
        fpatan
        mov ecx, [esp + 12]
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 0x41
        jnz L_keep
        fstp dword ptr [ecx]
        mov eax, 1
        ret
    L_keep:
        fstp st(0)
        xor eax, eax
        ret
    }
}

uint32_t& g_56a858 = re::global<uint32_t>(0x56a858);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c788 = re::global<const float>(0x55c788);
const float& g_float_55c794 = re::global<const float>(0x55c794);
const float& g_float_55c790 = re::global<const float>(0x55c790);
const float& g_float_55c354 = re::global<const float>(0x55c354);
void*& x7_g_5b313c = re::global<void*>(0x5b313c);
void*& x7_g_5b3140 = re::global<void*>(0x5b3140);
void*& g_main_heap = re::global<void*>(0x869d3c);

auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const heap_alloc = re::orig<void* __cdecl(void* heap, int size)>(0x532310);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const segments_intersect_4889c0 =
    re::orig<int __cdecl(const float*, const float*, const float*, const float*)>(0x4889c0);
auto* const edge_matches_48a7e0 = re::orig<int __cdecl(void*, uint32_t)>(0x48a7e0);
auto* const list_clone_48ae30 = re::orig<int __cdecl(void*, void*, void*)>(0x48ae30);
auto* const lists_merge_bump_48af10 = re::orig<unsigned __cdecl(void*)>(0x48af10);
auto* const list_pop_first_28_48b190 = re::orig<void* __cdecl(void*)>(0x48b190);
auto* const list_push_back_at20_48b1c0 = re::orig<int __cdecl(void*, void*)>(0x48b1c0);
auto* const list_reinsert_by_f20_48b1e0 = re::orig<int __cdecl(void*, void*)>(0x48b1e0);
auto* const sorted_insert_f20_48b250 = re::orig<int __cdecl(void*, void*)>(0x48b250);
auto* const list_pop_first_18_48b2c0 = re::orig<void* __cdecl(void*)>(0x48b2c0);
auto* const list_push_front_at28_48b2f0 = re::orig<int __cdecl(void*, void*)>(0x48b2f0);
auto* const list_remove_48b310 = re::orig<int __cdecl(void*, void*)>(0x48b310);
auto* const track_nearest_manhattan_48b320 = re::orig<double __cdecl(void*)>(0x48b320);
auto* const entry_move_to_list20_48f860 = re::orig<int __cdecl(void*, void*, int)>(0x48f860);
auto* const moving_entries_update_48fc80 = re::orig<void __cdecl(uint8_t*)>(0x48fc80);
auto* const list_move_unflagged_48ff00 = re::orig<int __cdecl(void*)>(0x48ff00);
auto* const centroid_radius_48ff80 = re::orig<void __cdecl(void*)>(0x48ff80);
auto* const grid_visit_cells_at_30_4900c0 = re::orig<int __cdecl(uint8_t*)>(0x4900c0);
auto* const fn_490360 = re::orig<int __cdecl(void*, void*)>(0x490360);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const ray_cast_bounds_4a5c00 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int*, int, int)>(0x4a5c00);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
}  // namespace

// Nächster Punkt auf den Kanten eines Polygons. Eckpunkte: Zeigerliste mesh+0x14 und Flagliste mesh+0x18 ab Index
// poly+0x30, Anzahl poly+0x2c; nur Kanten, deren Flag (Wert & 0x56a858 & 3) == 0 und (Wert >> 2) & 0xfffff == key+8
// ist. Jede Kante (Vorgänger -> Eckpunkt, xy aus +0x10/+0x14, z = 0) wird an beiden Enden um r gekürzt (nur bei Länge
// >= 2r). Schneidet die Strecke p -> q die Kante (0x4889c0): *out = q, *best = 0, Rückgabe 1. Sonst nächster
// Kantenpunkt zu p, Abstand im Quadrat (beim Lot auf die Kante durch die Kantenlänge im Quadrat geteilt) nach *best,
// wenn kleiner als bisher. Rückgabe 1 bei Treffer.
// FUNCTION: STTA 0x488a30
int __cdecl nearest_edge_point_488a30(void* mesh, void* poly, void* key, const float* p, const float* q, float r,
                                      float* out, float* best) {
    const int first = at<int>(poly, 0x30) * 4;
    void** const verts = reinterpret_cast<void**>(at<uint8_t*>(mesh, 0x14) + first);
    const uint32_t* const flags = reinterpret_cast<const uint32_t*>(at<uint8_t*>(mesh, 0x18) + first);
    const uint32_t n = at<uint32_t>(poly, 0x2c);
    int found = 0;
    if (n == 0) return 0;
    uint32_t prev = n - 1;
    for (uint32_t i = 0; i < n; prev = i, ++i) {
        const uint32_t f = flags[i];
        if ((f & g_56a858) & 3) continue;
        if (((f >> 2) & 0xfffff) != at<uint32_t>(key, 8)) continue;
        float a[3] = {at<float>(verts[prev], 0x10), at<float>(verts[prev], 0x14), 0.0f};
        float b[3] = {at<float>(verts[i], 0x10), at<float>(verts[i], 0x14), 0.0f};
        const float dx = b[0] - a[0];
        const float dy = b[1] - a[1];
        const float len = static_cast<float>(sqrt_guarded_53c9f0(dy * dy + dx * dx));
        if (!(len >= r + r)) continue;
        const float t = r / len;
        const float sx = t * dx;
        const float sy = t * dy;
        a[0] = sx + a[0];
        a[1] = sy + a[1];
        a[2] = 0.0f + a[2];
        b[0] = b[0] - sx;
        b[1] = b[1] - sy;
        b[2] = b[2] - 0.0f;
        if (segments_intersect_4889c0(a, b, p, q)) {
            *best = 0.0f;
            copy3(out, q);
            return 1;
        }
        const float ex = b[0] - a[0];
        const float ey = b[1] - a[1];
        const float px = p[0] - a[0];
        const float py = p[1] - a[1];
        const float dot = py * ey + px * ex;
        if (!(dot >= g_volume_min)) {
            const float d = py * py + px * px;
            if (found && d >= *best) continue;
            *best = d;
            found = 1;
            copy3(out, a);
            continue;
        }
        const float l2 = ey * ey + ex * ex;
        const float dot2 = dot * dot;
        if (dot2 > l2 * l2) {
            const float qx = p[0] - b[0];
            const float qy = p[1] - b[1];
            const float d = qy * qy + qx * qx;
            if (found && d >= *best) continue;
            *best = d;
            found = 1;
            copy3(out, b);
            continue;
        }
        const float h = (py * py + px * px) * l2 - dot2;
        if (found && !(l2 * *best > h)) continue;
        const float inv = g_float_one / l2;
        found = 1;
        const float s = inv * dot;
        const float ez = b[2] - a[2];
        out[0] = ex * s + a[0];
        out[1] = ey * s + a[1];
        out[2] = ez * s + a[2];
        *best = inv * h;
    }
    return found;
}
RE_HOOK(0x488a30, nearest_edge_point_488a30, "83 ec 4c 8b 54 24 54 53");

// Randverfolgung: unter den Gruppen der Liste mesh+8 (Typ (+0xc & 0xff0000) == 0x10000) die Kante suchen, die key
// trifft (0x48a7e0), sonst die Kante mit beiden z (+0x18) in p.z +- 0x55c788, die die Waagerechte durch p kreuzt, mit
// dem kleinsten x-Abstand. Deren Endpunkte nach out[0], out[1] (Reihenfolge nach dem Vorzeichen des Kreuzprodukts),
// dann je Schritt am aktuellen Eckpunkt die Nachbarkante mit dem größten Winkel (FPATAN) zur bisherigen Richtung
// nehmen, bis der Startpunkt wieder erreicht ist (Rückgabe Anzahl) oder max erreicht bzw. keine Kante da ist (Rückgabe
// 0).
// FUNCTION: STTA 0x48a830
int __cdecl edge_loop_trace_48a830(void* mesh, const float* p, uint32_t max, uint32_t key, void** out) {
    if (max < 3 || !out || !mesh || !p) return 0;
    void* const groups = static_cast<uint8_t*>(mesh) + 8;
    float nearest = 1000000.0f;  // 0x49742400
    int found = 0;
    void* edge = nullptr;
    for (void* it = list_first(groups); it; it = list_next(groups, it)) {
        if (found) break;
        void* const g = at<void*>(it, 8);
        if ((at<uint32_t>(g, 0xc) & 0xff0000) != 0x10000) continue;
        for (void* jt = list_first(g); jt && !found; jt = list_next(g, jt)) {
            const float hi = p[2] + g_float_55c788;
            const float lo = p[2] - g_float_55c788;
            void* const e = at<void*>(jt, 8);
            if (edge_matches_48a7e0(e, key) == 1) {
                edge = e;
                found = 1;
                continue;
            }
            void* const v0 = at<void*>(e, 0xc);
            if (!(at<float>(v0, 0x18) > lo) || at<float>(v0, 0x18) >= hi) continue;
            void* const v1 = at<void*>(e, 0x10);
            if (!(at<float>(v1, 0x18) > lo) || at<float>(v1, 0x18) >= hi) continue;
            const float py = p[1];
            const float y0 = at<float>(v0, 0x14);
            const float y1 = at<float>(v1, 0x14);
            // y0 < py: weiter, wenn py < y1 oder ungeordnet (C0); sonst nur bei py > y1.
            const bool cross = (py > y0) ? !(py >= y1) : (py > y1);
            if (!cross) continue;
            float x = (py - y0) / (y1 - y0) * (at<float>(v1, 0x10) - at<float>(v0, 0x10)) + at<float>(v0, 0x10) - p[0];
            if (!(x >= g_volume_min)) x = -x;
            if (nearest > x) {
                nearest = x;
                edge = e;
            }
        }
    }
    if (!edge) return 0;
    void* const v0 = at<void*>(edge, 0xc);
    void* const v1 = at<void*>(edge, 0x10);
    const float a0 = at<float>(v0, 0x10) - p[0];
    const float b0 = at<float>(v0, 0x14) - p[1];
    const float a1 = at<float>(v1, 0x10) - p[0];
    const float b1 = at<float>(v1, 0x14) - p[1];
    const float cr = b1 * a0 - a1 * b0;
    void* const start = cr > g_volume_min ? v1 : v0;
    void* cur = cr > g_volume_min ? v0 : v1;
    out[0] = start;
    out[1] = cur;
    void* prev_edge = edge;
    float dir[3] = {at<float>(cur, 0x10) - at<float>(start, 0x10), at<float>(cur, 0x14) - at<float>(start, 0x14), 0.0f};
    vec3_normalize_53ca50(dir);
    void** o = out + 2;
    uint32_t count = 2;
    void* next_edge = nullptr;
    float next_dir[3] = {};
    for (;;) {
        float best_angle = -3.14159274f;  // 0xc0490fdb
        void* next = nullptr;
        for (void* it = list_first(cur); it; it = list_next(cur, it)) {
            void* const e = at<void*>(it, 8);
            if (e == prev_edge) continue;
            void* v = at<void*>(e, 0xc);
            if (cur == v) v = at<void*>(e, 0x10);
            float d[3] = {at<float>(v, 0x10) - at<float>(cur, 0x10), at<float>(v, 0x14) - at<float>(cur, 0x14), 0.0f};
            vec3_normalize_53ca50(d);
            const float y = d[0] * dir[1] - d[1] * dir[0];
            const float x = (d[2] * dir[2] + d[1] * dir[1]) + d[0] * dir[0];
            if (fpatan_store_if_greater(y, x, &best_angle)) {
                copy3(next_dir, d);
                next = v;
                next_edge = e;
            }
        }
        if (next == out[0]) return static_cast<int>(count);
        if (!next || count == max) return 0;
        ++count;
        cur = next;
        *o++ = next;
        prev_edge = next_edge;
        copy3(dir, next_dir);
    }
}
RE_HOOK(0x48a830, edge_loop_trace_48a830, "8b 44 24 0c 83 ec 3c");

// Wegsuche von start nach goal über die Knotenliste (offene Liste ctx+0x18 nach +0x20 sortiert, Kosten g in +0x18,
// Schätzung h über 0x48b320 = Manhattan-Abstand zu goal in +0x1c, f = g + h in +0x20). Kantenkosten: vom Start aus
// Abstand from -> Nachbar, zum Ziel Abstand to -> Knoten, sonst Kantenwert +0 bzw. +4 je Richtung. Übersprungen: Kante
// zum Vorgänger, Gewicht +8 über max_cost (ohne Vorzeichen), Kantenbit 4 in +0x14, Knoten mit Typ in +0xc oder Breite
// +0x1c unter min_width. Ziel erreicht: Weg über 0x48ae30 nach path, Rückgabe 1; offene Liste leer: Rückgabe 0. Zweck
// aus dem Rechenmuster geschlossen (A*).
// FUNCTION: STTA 0x48b3c0
int __cdecl fn_48b3c0(int /*unused*/, void* ctx, void* start, void* goal, void* path, uint32_t max_cost,
                      const float* from, const float* to, float min_width) {
    x7_g_5b313c = goal;
    x7_g_5b3140 = nullptr;
    void* const n0 = list_pop_first_28_48b190(ctx);
    if (!n0) {  // ABWEICHUNG (#3989): Original prüft nicht (0x48b3dd); leerer Vorrat ist "kein Weg"
        lists_merge_bump_48af10(ctx);
        x7_g_5b313c = nullptr;
        return 0;
    }
    at<int>(n0, 0x18) = 0;
    const double h0 = track_nearest_manhattan_48b320(start);
    at<float>(n0, 0x1c) = static_cast<float>(h0);
    at<float>(n0, 0x20) = static_cast<float>(h0);
    at<void*>(n0, 0x10) = start;
    at<int>(n0, 0x14) = 0;
    at<int>(n0, 8) = 0;
    at<void*>(start, 0x24) = n0;
    at<int>(start, 0x20) = at<int>(ctx, 0x14);
    if (start == goal) {
        list_clone_48ae30(ctx, n0, path);
        list_push_front_at28_48b2f0(ctx, n0);
        lists_merge_bump_48af10(ctx);
        return 1;
    }
    sorted_insert_f20_48b250(ctx, n0);
    float from_buf[3];
    float to_buf[3];
    if (!from) {
        copy3(from_buf, static_cast<uint8_t*>(start) + 0x10);
        from = from_buf;
    }
    if (!to) {
        copy3(to_buf, static_cast<uint8_t*>(goal) + 0x10);
        to = to_buf;
    }
    auto dist = [](const float* a, void* b) {
        const float dx = a[0] - at<float>(b, 0x10);
        const float dy = a[1] - at<float>(b, 0x14);
        return sqrt_guarded_53c9f0(dy * dy + dx * dx);
    };
    for (void* cur = list_pop_first_18_48b2c0(ctx); cur; cur = list_pop_first_18_48b2c0(ctx)) {
        void* const n = at<void*>(cur, 0x10);
        for (void* it = list_first(n); it; it = list_next(n, it)) {
            void* const e = at<void*>(it, 8);
            void* other;
            double cost;
            if (at<void*>(e, 0xc) == n) {
                other = at<void*>(e, 0x10);
                cost = n == start ? dist(from, other) : goal == other ? dist(to, n) : at<float>(e, 0);
            } else {
                other = at<void*>(e, 0xc);
                cost = n == start ? dist(from, other) : goal == other ? dist(to, n) : at<float>(e, 4);
            }
            if (e == at<void*>(cur, 8) || at<uint32_t>(e, 8) > max_cost || (at<uint8_t>(e, 0x14) & 4) ||
                (at<uint32_t>(other, 0xc) & 0xff0000) || !(at<float>(other, 0x1c) >= min_width)) {
                continue;
            }
            const float g = static_cast<float>(cost + at<float>(cur, 0x18));
            if (at<uint32_t>(other, 0x20) < at<uint32_t>(ctx, 0x10)) {
                void* const m = list_pop_first_28_48b190(ctx);
                if (!m) {  // ABWEICHUNG (#3989): wie oben (0x48b61d); cur vorher zurückgeben
                    list_push_front_at28_48b2f0(ctx, cur);
                    lists_merge_bump_48af10(ctx);
                    x7_g_5b313c = nullptr;
                    return 0;
                }
                at<void*>(m, 0x14) = cur;
                at<void*>(m, 8) = e;
                at<void*>(m, 0x10) = other;
                if (other == goal) {
                    list_clone_48ae30(ctx, m, path);
                    list_push_front_at28_48b2f0(ctx, cur);
                    list_push_front_at28_48b2f0(ctx, m);
                    lists_merge_bump_48af10(ctx);
                    return 1;
                }
                at<float>(m, 0x18) = g;
                const double h = track_nearest_manhattan_48b320(other);
                at<float>(m, 0x1c) = static_cast<float>(h);
                at<float>(m, 0x20) = static_cast<float>(h + at<float>(m, 0x18));
                at<void*>(other, 0x24) = m;
                at<int>(other, 0x20) = at<int>(ctx, 0x14);
                sorted_insert_f20_48b250(ctx, m);
            } else {
                void* const m = at<void*>(other, 0x24);
                if (at<float>(m, 0x18) > g) {
                    at<float>(m, 0x18) = g;
                    const double h = track_nearest_manhattan_48b320(other);
                    at<float>(m, 0x1c) = static_cast<float>(h);
                    at<void*>(m, 0x14) = cur;
                    at<void*>(m, 8) = e;
                    at<float>(m, 0x20) = static_cast<float>(h + at<float>(m, 0x18));
                    if (at<uint8_t>(other, 0x20) & 1) {
                        list_reinsert_by_f20_48b1e0(ctx, m);
                    } else {
                        list_remove_48b310(ctx, m);
                        sorted_insert_f20_48b250(ctx, m);
                    }
                    at<uint32_t>(other, 0x20) |= 1;
                }
            }
        }
        at<uint32_t>(at<void*>(cur, 0x10), 0x20) &= ~1u;
        list_push_back_at20_48b1c0(ctx, cur);
    }
    lists_merge_bump_48af10(ctx);
    x7_g_5b313c = nullptr;
    return 0;
}
RE_HOOK(0x48b3c0, fn_48b3c0, "8b 44 24 10 83 ec 24 a3 3c 31 5b 00");

// GENERIC_FLAME: ein Partikel an pos mit Geschwindigkeit vel ausstoßen. Ohne Bit 2 in p+4 vorher Nachricht 0x1c13 an
// den Besitzer, ohne Klang (+0x48 < 0) Klang +0x58 starten. Eintrag aus p+0x20 oder neu (0x48 Byte) nach p+0x18; mit
// Bit 4 ohne Sprite (Knoten +0x74 einmalig über 0x491fa0), sonst Sprite über 0x538f00 mit Rückruf 0x48f4c0. Lebensweg
// +0x30 aus dem Besitzer +0x88, durch Strahltest (0x4a5c00) gekürzt; mit Bit 1 zusätzlich ein Spureintrag nach p+8.
// Rückgabe 1, Fehler 0.
// FUNCTION: STTA 0x48f550
int __cdecl generic_flame_emit_48f550(uint8_t* p, const float* pos, const float* vel, int ignore) {
    int dispatched = 0;
    at<int>(p, 0x50) = 0;
    if (!(at<uint8_t>(p, 4) & 2)) {
        input_dispatch(at<int>(at<int>(p, 0), 0xcc), 0x1c13, 0, 0);
        dispatched = 1;
    }
    if (at<int>(p, 0x48) < 0) {
        const int s = sound_play_plain_volume_4f4c10(at<int>(p, 0x58), pos);
        at<int>(p, 0x48) = s;
        sound_set_entry_value_4f5410(s, at<int>(at<int>(p, 0), 0xcc));
    }
    uint8_t* e = static_cast<uint8_t*>(list_take_first(p + 0x20));
    if (!e) {
        e = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0x48));
        if (!e) {
            bt_log(str_at(0x56adbc));
            return 0;
        }
    }
    list_push_back(p + 0x18, e);
    if (at<uint8_t>(p, 4) & 4) {
        at<int>(e, 0x38) = 0;
        copy3(e + 0x24, pos);
        at<int>(e, 0x44) = 0;
        if (!at<void*>(p, 0x74)) {
            at<void*>(p, 0x74) = node_acquire_491fa0(global_5b7f1c_get(), at<int>(at<int>(p, 0), 0xcc), nullptr, 1, 1);
        }
    } else {
        int s[7] = {0, 0, 0, 0, 0, 0, 0x3f800000};
        copy3(s, pos);
        void* const r = list_d0_add_entry_538f00(global_5b7f14_get(), at<int>(p, 0x40), s, at<int>(p, 0x6c),
                                                 at<int>(p, 0x6c), 0x3f800000, nullptr, 0x1008c8);
        at<void*>(e, 0x38) = r;
        if (!r) {
            bt_log(str_at(0x56ad74));
            entry_move_to_list20_48f860(p, e, 0);
            return 0;
        }
        fields58_5c_set_538ee0(r, 0x48f4c0, reinterpret_cast<int>(e));  // particle_init_48f4c0
    }
    at<int>(e, 8) = 2;
    copy3(e + 0xc, pos);
    copy3(e + 0x18, vel);
    at<uint8_t*>(e, 0x3c) = p;
    at<int>(e, 0x30) = at<int>(at<int>(p, 0), 0x88);
    if (at<uint8_t>(p, 4) & 4) {
        at<int>(e, 0x34) = 0;
    } else {
        at<float>(e, 0x34) = static_cast<float>(crt_rand_54e0bf()) * g_float_55c794;
    }
    at<float>(e, 0x40) = static_cast<float>(crt_rand_54e0bf()) * g_float_55c790 - g_float_55c354;
    float hit[3];
    float normal[3];
    if (ray_cast_bounds_4a5c00(pos, vel, at<float>(e, 0x30), hit, normal, nullptr, 3, ignore) == 1) {
        at<uint32_t>(e, 8) |= 1;
        const float dx = hit[0] - pos[0];
        const float dy = hit[1] - pos[1];
        const float dz = hit[2] - pos[2];
        at<float>(e, 0x30) = static_cast<float>(sqrt_guarded_53c9f0(dz * dz + dy * dy + dx * dx));
    }
    if (at<uint8_t>(p, 4) & 1) {
        uint8_t* l = static_cast<uint8_t*>(list_take_first(p + 0x10));
        if (!l) {
            l = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0x10));
            if (!l) {
                bt_log(str_at(0x56ad30));
                at<uint32_t>(p, 4) &= ~1u;
                return 1;
            }
        }
        at<uint8_t*>(l, 8) = e;
        at<int>(l, 0xc) = 0;
        if (!dispatched) at<uint32_t>(l, 0xc) |= 1;
        list_push_back(p + 8, l);
        at<uint32_t>(p, 4) &= ~1u;
    }
    return 1;
}
RE_HOOK(0x48f550, generic_flame_emit_48f550, "83 ec 38 53 55 56 57");

// GENERIC_FLAME: Nachrichten an das Objekt (Daten bei obj+0x2c -> +8). 1: Listen anlegen, Zeitgeber 1000 / +0x64 ms,
// Wert +0x4c über Nachricht 0x113; 2: Klang stoppen, Sprites und Listen freigeben; 6: Bit 1 setzen; 0x10: bei data+0x10
// == 1 und Bit 4 0x490360; 0x213: Klangort nachführen, nach fünf Aufrufen 0x1c14 an sich selbst, Partikel bewegen;
// 0x1413: Klang vergessen; 0x1c13/0x1c14: Klang +0x54 bzw. +0x5c starten (0x1c14 hängt vorher den letzten Partikel an
// die Spur). Danach immer 0x538140.
// FUNCTION: STTA 0x48f8b0
int __cdecl generic_flame_on_message_48f8b0(uint8_t* obj, int a2, uint32_t msg, uint8_t* data, int a5) {
    uint8_t* const p = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    const int self = reinterpret_cast<int>(obj);
    switch (msg) {
        case 1: {
            at<int>(p, 4) = 0;
            list_init(p + 8);
            list_init(p + 0x10);
            list_init(p + 0x18);
            list_init(p + 0x20);
            at<void*>(p, 0x28) = timer_ms_add_e0_537530(self, 1000 / at<int>(p, 0x64), nullptr, 1);
            const int r = input_dispatch(global_5b7ec4_get(), 0x123, at<int>(at<int>(p, 0), 0x14), 0);
            const int owner = at<int>(p, 0);
            int m[14] = {};
            m[0] = 0x4f;
            m[1] = at<int>(r, 8);
            copy3(&m[2], reinterpret_cast<uint8_t*>(owner) + 0x20);
            m[8] = r + 0xc;
            m[9] = 0;
            m[10] = 1;
            m[11] = 0x3f800000;
            m[12] = 0;
            m[13] = 0;
            const int d = dispatch_113_49ade0(reinterpret_cast<int>(m), 0);
            at<int>(p, 0x4c) = 0;
            if (d) at<int>(p, 0x4c) = at<int>(d, 0x10);
            at<int>(p, 0x74) = 0;
            at<int>(p, 0x48) = -1;
            at<int>(p, 0x50) = 6;
            break;
        }
        case 2:
            sample_stop_4f4c70(at<int>(p, 0x48));
            for (void* it = list_first(p + 0x18); it; it = list_next(p + 0x18, it)) {
                if (at<void*>(it, 0x38)) {
                    list_delete_safe(at<void*>(it, 0x38));
                    at<void*>(it, 0x38) = nullptr;
                }
            }
            list_free_all(p + 8);
            list_free_all(p + 0x10);
            list_free_all(p + 0x18);
            list_free_all(p + 0x20);
            if (at<void*>(p, 0x28)) timer_delete(at<void*>(p, 0x28));
            if (at<void*>(p, 0x74)) {
                node_release_492030(at<void*>(p, 0x74));
                at<void*>(p, 0x74) = nullptr;
            }
            break;
        case 6:
            at<uint32_t>(p, 4) |= 1;
            break;
        case 0x10:
            if (at<int>(data, 0x10) == 1 && (at<uint8_t>(p, 4) & 4)) fn_490360(data, p);
            break;
        case 0x213: {
            if (at<int>(p, 0x48) != -1) {
                uint8_t* const o = at<uint8_t*>(at<uint8_t*>(p, 0), 0xf8);
                if (o) sound_set_entry_vec3_4f55d0(at<int>(p, 0x48), o + 0x20);
            }
            if (at<int>(p, 0x50) < 5) {
                const int c = at<int>(p, 0x50) + 1;
                at<int>(p, 0x50) = c;
                if (c >= 5) input_dispatch(self, 0x1c14, 0, 0);
            }
            moving_entries_update_48fc80(p);
            if (list_move_unflagged_48ff00(p) == 1) {
                centroid_radius_48ff80(p);
                grid_visit_cells_at_30_4900c0(p);
            }
            break;
        }
        case 0x1413:
            at<int>(p, 0x48) = -1;
            break;
        case 0x1c13: {
            if (at<int>(p, 0x48) >= 0) {
                sample_stop_4f4c70(at<int>(p, 0x48));
                at<int>(p, 0x48) = -1;
            }
            const int s = sound_play_slot_plain_4f4870(at<int>(p, 0x54), at<uint8_t*>(at<uint8_t*>(p, 0), 0xf8) + 0x20);
            at<int>(p, 0x48) = s;
            sound_set_entry_value_4f5410(s, self);
            at<uint32_t>(p, 4) |= 2;
            break;
        }
        case 0x1c14: {
            uint8_t* const a = static_cast<uint8_t*>(list_last(p + 8));
            if (a) {
                void* const b = list_last(p + 0x18);
                if (b && at<void*>(a, 8) != b) {
                    uint8_t* l = static_cast<uint8_t*>(list_take_first(p + 0x10));
                    if (!l) l = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0x10));
                    if (!l) {
                        bt_log(str_at(0x56adfc));
                    } else {
                        at<void*>(l, 8) = b;
                        at<int>(l, 0xc) = 0;
                        list_push_back(p + 8, l);
                        at<uint32_t>(a, 0xc) |= 1;
                    }
                }
            }
            at<uint32_t>(p, 4) &= ~2u;
            if (at<int>(p, 0x48) >= 0) {
                sample_stop_4f4c70(at<int>(p, 0x48));
                at<int>(p, 0x48) = -1;
            }
            const int s = sound_play_slot_plain_4f4870(at<int>(p, 0x5c), at<uint8_t*>(at<uint8_t*>(p, 0), 0xf8) + 0x20);
            at<int>(p, 0x48) = s;
            sound_set_entry_value_4f5410(s, self);
            break;
        }
        default:
            break;
    }
    return message_on_2_release_notify_538140(obj, a2, static_cast<int>(msg), reinterpret_cast<int>(data), a5);
}
RE_HOOK(0x48f8b0, generic_flame_on_message_48f8b0, "83 ec 40 53 55 56 57");
