// Nachbauten aus dem Adressbereich 0x460000 bis 0x46ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const draw_beam_quad_461b70 = re::orig<int __cdecl(void* p, void* list, int i)>(0x461b70);
}  // namespace

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
float& g_float_one = re::global<float>(0x55c30c);
}  // namespace

// Erster Knoten der Liste ab +0xe0: Feld +0x98 um g_float_one verringern.
// FUNCTION: STTA 0x46b940
void* __cdecl first_sub_98_46b940(void* p) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0xe0);
    if (n) at<float>(n, 0x98) = at<float>(n, 0x98) - g_float_one;
    return n;
}
RE_HOOK(0x46b940, first_sub_98_46b940, "8b 44 24 04 05 e0 00 00 00 50");

namespace {
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
float& g_volume_min = re::global<float>(0x55c324);
float& g_5c5e8 = re::global<float>(0x55c5e8);
}  // namespace

// Wert +0x98 des ersten Knotens der Liste ab +0xe0 (sonst g_volume_min); out bekommt dann den Eintrag +0x58 +
// Index*0x9c der Tabelle aus global_5b7b3c.
// FUNCTION: STTA 0x46b8f0
float __cdecl first_value_46b8f0(void* p, int* out) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0xe0);
    if (!n) return g_volume_min;
    if (out) {
        int t = global_5b7b3c_get();
        *out = at<int>(reinterpret_cast<void*>(t), 0x58 + at<int>(n, 0x1c) * 0x9c);
    }
    return at<float>(n, 0x98);
}
RE_HOOK(0x46b8f0, first_value_46b8f0, "8b 44 24 04 56 05 e0 00 00 00");

// Erster Knoten der Liste ab (*pp)+0xe0: ist der Wert +0x98 nicht über der Schwelle (NaN zählt als nicht darüber),
// Knoten aushängen und Nachricht 0x114 senden; dann Nachricht 0x244 an (*pp)+0xcc. Liegt der Wert darüber: nichts.
// FUNCTION: STTA 0x46b970
int __cdecl first_node_expire_46b970(void** pp) {
    void* obj = *pp;
    void* n = list_first(static_cast<uint8_t*>(obj) + 0xe0);
    if (n) {
        if (at<float>(n, 0x98) > g_5c5e8) return 0;
        list_remove(n);
        send_114_49ae00(n);
    }
    return input_dispatch(at<int>(obj, 0xcc), 0x244, 0, 0);
}
RE_HOOK(0x46b970, first_node_expire_46b970, "56 57 8b 7c 24 0c 8b 07");

namespace {
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
void* ptr_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
}  // namespace

// Ziel +0x15c (über send_11a) fragen (Nachricht 0x216): am Antwortobjekt Bit 25 in +0xc löschen und die vier Werte
// +0x190 bis +0x19c nach +0x128 bis +0x134 kopieren. Rückgabe: Antwortobjekt oder 0.
// FUNCTION: STTA 0x46b7e0
int __cdecl copy_fields_46b7e0(void* p) {
    void* target = send_11a_49ad60(at<int>(p, 0x15c));
    if (!target) return 0;
    const int r = input_dispatch(at<int>(target, 0xcc), 0x216, 0, 0);
    if (r != 0) {
        void* obj = reinterpret_cast<void*>(static_cast<intptr_t>(r));
        at<uint32_t>(obj, 0xc) &= 0xfdffffff;
        at<int>(obj, 0x128) = at<int>(p, 0x190);
        at<int>(obj, 0x12c) = at<int>(p, 0x194);
        at<int>(obj, 0x130) = at<int>(p, 0x198);
        at<int>(obj, 0x134) = at<int>(p, 0x19c);
    }
    return r;
}
RE_HOOK(0x46b7e0, copy_fields_46b7e0, "56 8b 74 24 08 8b 86 5c 01 00 00 50");

// Ersten Eintrag der Liste a+0xe0 suchen, dessen Id (+0x1c) mit einem Eintrag der Liste send_122()->+0xa0 + 0x84 +
// b->+0x1c * 0x9c übereinstimmt (Eintrag +8 zeigt auf die Id); Rückgabe: der Eintrag aus a oder 0.
// FUNCTION: STTA 0x46cf30
void* __cdecl entry_in_slot_list_46cf30(void* a, void* b) {
    void* g = send_122_49ab00();
    void* own = ptr_at(a, 0xe0);
    for (void* e = list_first(own); e; e = list_next(own, e)) {
        for (void* it = list_first(ptr_at(at<void*>(g, 0xa0), 0x84 + at<int>(b, 0x1c) * 0x9c)); it;
             it = list_next(ptr_at(at<void*>(g, 0xa0), 0x84 + at<int>(b, 0x1c) * 0x9c), it)) {
            if (at<int>(at<void*>(it, 8), 0) == at<int>(e, 0x1c)) return e;
        }
    }
    return nullptr;
}
RE_HOOK(0x46cf30, entry_in_slot_list_46cf30, "53 55 56 57 e8 c7 db 02 00 8b f0");

// ---- Runde w9_12 (Adressen 0x46xxxx)

#include <cstring>

namespace {
const char (&s_NerveGas_5654bc)[9] = re::global<const char[9]>(0x5654bc);
const char (&s_NovaBomb_5654c8)[9] = re::global<const char[9]>(0x5654c8);
const char (&g_str_565688)[12] = re::global<const char[12]>(0x565688);
const char (&g_str_56560c)[8] = re::global<const char[8]>(0x56560c);
const char (&g_str_565634)[5] = re::global<const char[5]>(0x565634);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, 4, Größe, 0) vorbereiten; der Rest bleibt 0.
TableEntry table_entry_base(int id, uint32_t callback, int size) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = 4;
    e.w[3] = size;
    return e;
}
}  // namespace

// Tabelleneintrag 0xed (Rückruf 0x468020, 4, 0x16c) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x468b30
int __cdecl table_entry_ed_468b30() {
    return table_entry_set_537960(table_entry_base(0xed, 0x468020, 0x16c));
}
RE_HOOK(0x468b30, table_entry_ed_468b30, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xec (Rückruf 0x469b30, 4, 0x1b4) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x46a370
int __cdecl table_entry_ec_46a370() {
    return table_entry_set_537960(table_entry_base(0xec, 0x469b30, 0x1b4));
}
RE_HOOK(0x46a370, table_entry_ec_46a370, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xc0 (Rückruf 0x46dbb0, 4, 0x34, acht Byte aus 0x56560c) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x46db40
int __cdecl table_entry_c0_46db40() {
    TableEntry e = table_entry_base(0xc0, 0x46dbb0, 0x34);
    memcpy(&e.w[5], g_str_56560c, 8);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x46db40, table_entry_c0_46db40, "83 ec 34 8b 0d 10 56 56 00");

// Tabelleneintrag 0xe2 (Rückruf 0x46e050, 4, 0x78, fünf Byte aus 0x565634) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x46dfe0
int __cdecl table_entry_e2_46dfe0() {
    TableEntry e = table_entry_base(0xe2, 0x46e050, 0x78);
    memcpy(&e.w[5], g_str_565634, 5);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x46dfe0, table_entry_e2_46dfe0, "83 ec 34 8a 0d 38 56 56 00");

// Tabelleneintrag 0xe3 (Rückruf 0x463ba0, 4, 0x40, Name "NerveGas") setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x463b30
int __cdecl table_entry_e3_nervegas_463b30() {
    TableEntry e = table_entry_base(0xe3, 0x463ba0, 0x40);
    memcpy(&e.w[5], s_NerveGas_5654bc, 9);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x463b30, table_entry_e3_nervegas_463b30, "83 ec 34 8b 0d c0 54 56 00");

// Tabelleneintrag 0xe4 (Rückruf 0x4642e0, 4, 0x54, Name "NovaBomb") setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x464270
int __cdecl table_entry_e4_novabomb_464270() {
    TableEntry e = table_entry_base(0xe4, 0x4642e0, 0x54);
    memcpy(&e.w[5], s_NovaBomb_5654c8, 9);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x464270, table_entry_e4_novabomb_464270, "83 ec 34 8b 0d cc 54 56 00");

// Tabelleneintrag 0xc1 (Rückruf 0x46f6c0, 4, 0x78, zwölf Byte aus 0x565688) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x46f650
int __cdecl table_entry_c1_46f650() {
    TableEntry e = table_entry_base(0xc1, 0x46f6c0, 0x78);
    memcpy(&e.w[5], g_str_565688, 12);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x46f650, table_entry_c1_46f650, "83 ec 34 8b 0d 8c 56 56 00");

// Mit a und dem Objekt b (bei Typ +0x1c == 0xc2 das Objekt aus Nachricht 0x427 an +0xcc) den Typ bestimmen: erster
// Eintrag der Liste +0xe0, sonst Nachricht 0x245, sonst entry_in_slot_list_46cf30; Vorgabe 0xd6. Typ nach *out;
// Rückgabe: Typ != 0xd6. Ohne a oder out: Rückgabe 0, *out unverändert.
// FUNCTION: STTA 0x46cfd0
int __cdecl slot_type_lookup_46cfd0(void* a, void* b, int* out) {
    int r = 0xd6;
    if (a == nullptr || out == nullptr) return 0;
    send_122_49ab00();
    void* obj = b;
    if (at<int>(b, 0x1c) == 0xc2) {
        obj = reinterpret_cast<void*>(static_cast<intptr_t>(input_dispatch(at<int>(b, 0xcc), 0x427, 0, 0)));
    }
    if (obj != nullptr) {
        bool ask = true;
        void* e = list_first(ptr_at(obj, 0xe0));
        if (e != nullptr) {
            r = at<int>(e, 0x1c);
            if (r != 0xd6) ask = false;
        }
        if (ask) {
            r = input_dispatch(at<int>(obj, 0xcc), 0x245, 0, 0);
            if (r == 0xd6) {
                void* f = entry_in_slot_list_46cf30(a, obj);
                if (f != nullptr) r = at<int>(f, 0x1c);
            }
        }
    }
    *out = r;
    return r != 0xd6;
}
RE_HOOK(0x46cfd0, slot_type_lookup_46cfd0, "53 8b 5c 24 08 55 56 57");

// ---- Paket w11_0
namespace {
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
}  // namespace

// Ersten Knoten der Liste (*p)+0x30 über list_move_back_14_497300 abräumen (send_122_49ab00() als Ziel), dessen Objekt
// (+8) freigeben und p[1] nullen. Rückgabe: Ergebnis der Freigabe, ohne Knoten 0.
// FUNCTION: STTA 0x464110
int __cdecl list_first_release_464110(void* p) {
    void* const target = send_122_49ab00();
    void* const n = list_first(at<uint8_t*>(p, 0) + 0x30);
    int r = 0;
    if (n != nullptr) {
        void* const obj = at<void*>(n, 8);
        list_move_back_14_497300(target, n);
        r = spw_object_free_53f970(obj);
    }
    at<int>(p, 4) = 0;
    return r;
}
RE_HOOK(0x464110, list_first_release_464110, "53 56 e8 e9 69 03 00 8b 74 24 0c");

// ---- Welle 14: Nachrichten 0x11a an Ziele, Töne nach Modus (+0x3c) und Pow-Felder (0x462c10 bis 0x46f5e0)
namespace {
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const locator_resolve_checked_42d5d0 = re::orig<int __cdecl(int, const void*, const void*, int)>(0x42d5d0);
auto* const table_5bb148_float = re::orig<float __cdecl(int)>(0x4fec10);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, int, int*, uint32_t)>(0x545d20);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c358 = re::global<const float>(0x55c358);
uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);

// Pow-Datei name laden (0x545d20, Typindex in *idx). Bei Erfolg die Felder +0xe0, +0xe4, +0xb4, +0xb8 des Typeintrags
// (g_spw_types + idx * 0x60, +0x28, +0xc) nach dst+base, +4, +8, +0xc kopieren, sonst dst+base+8 und +0xc löschen.
int pow_fields_load(const char* name, void* dst, int* idx, int base) {
    if (file_load_dispatch_wrapper_545d20(name, display_get(), idx, 0x3f800000) == 0) {
        at<int>(dst, base + 8) = 0;
        at<int>(dst, base + 0xc) = 0;
        return 0;
    }
    auto ent = [&]() { return at<uint8_t*>(at<uint8_t*>(g_spw_types + *idx * 0x60, 0x28), 0xc); };
    at<int>(dst, base) = at<int>(ent(), 0xe0);
    at<int>(dst, base + 4) = at<int>(ent(), 0xe4);
    at<int>(dst, base + 8) = at<int>(ent(), 0xb4);
    at<int>(dst, base + 0xc) = at<int>(ent(), 0xb8);
    return 1;
}
}  // namespace

// Ton nach Modus +0x3c (2: 0x31b, 4: 0xb1, sonst 0x2fd) an der Position p->+8 + 0x18.
// FUNCTION: STTA 0x46f570
int __cdecl sound_by_mode_46f570(void* p) {
    const void* pos = at<uint8_t*>(p, 8) + 0x18;
    switch (at<uint32_t>(p, 0x3c)) {
        case 2:
            return sound_play_slot_plain_4f4870(0x31b, pos);
        case 4:
            return sound_play_slot_plain_4f4870(0xb1, pos);
        default:
            return sound_play_slot_plain_4f4870(0x2fd, pos);
    }
}
RE_HOOK(0x46f570, sound_by_mode_46f570, "8b 44 24 04 8b 48 3c 83 f9 04");

// FUNCTION: STTA 0x46f5e0
int __cdecl sound_by_mode_46f5e0(void* p) {
    const void* pos = at<uint8_t*>(p, 8) + 0x18;
    switch (at<uint32_t>(p, 0x3c)) {
        case 2:
            return sound_play_slot_plain_4f4870(0x31c, pos);
        case 4:
            return sound_play_slot_plain_4f4870(0xb2, pos);
        default:
            return sound_play_slot_plain_4f4870(0x2fe, pos);
    }
}
RE_HOOK(0x46f5e0, sound_by_mode_46f5e0, "8b 44 24 04 8b 48 3c 83 f9 04");

// Nachricht 0x11a mit q->+0x44 holen, Ergebnis mit 0x42d5d0 (q+0x4c, p+0x14) verarbeiten, bei p->+0x38 > g_float_55c340
// q->+0x48 löschen.
// FUNCTION: STTA 0x467fc0
int __cdecl input_11a_clear_48_467fc0(void* p, void* q) {
    const int t = input_dispatch(global_5b7ec4_get(), 0x11a, at<int>(q, 0x44), 0);
    if (t) locator_resolve_checked_42d5d0(t, &at<int>(q, 0x4c), &at<int>(p, 0x14), 0);
    if (at<float>(p, 0x38) > g_float_55c340) at<int>(q, 0x48) = 0;
    return 1;
}
RE_HOOK(0x467fc0, input_11a_clear_48_467fc0, "56 8b 74 24 0c 57 6a 00 8b 46 44");

// Wie 0x467fc0 mit q->+0x40, q+0x44 und Tabellenwert 0x17: q->+0x3c löschen, wenn Tabelle - g_float_55c358 < p->+0x38
// (auch ungeordnet).
// FUNCTION: STTA 0x462c10
int __cdecl input_11a_clear_3c_462c10(void* p, void* q) {
    const int t = input_dispatch(global_5b7ec4_get(), 0x11a, at<int>(q, 0x40), 0);
    if (t) locator_resolve_checked_42d5d0(t, &at<int>(q, 0x44), &at<int>(p, 0x14), 0);
    const double lim = static_cast<double>(table_5bb148_float(0x17)) - static_cast<double>(g_float_55c358);
    if (!(lim >= static_cast<double>(at<float>(p, 0x38)))) at<int>(q, 0x3c) = 0;
    return 1;
}
RE_HOOK(0x462c10, input_11a_clear_3c_462c10, "56 8b 74 24 0c 57 6a 00 8b 46 40");

// Wie 0x462c10 mit q->+0x44, q+0x48, Tabellenwert 0x18 und q->+0x4c.
// FUNCTION: STTA 0x468f00
int __cdecl input_11a_clear_4c_468f00(void* p, void* q) {
    const int t = input_dispatch(global_5b7ec4_get(), 0x11a, at<int>(q, 0x44), 0);
    if (t) locator_resolve_checked_42d5d0(t, &at<int>(q, 0x48), &at<int>(p, 0x14), 0);
    const double lim = static_cast<double>(table_5bb148_float(0x18)) - static_cast<double>(g_float_55c358);
    if (!(lim >= static_cast<double>(at<float>(p, 0x38)))) at<int>(q, 0x4c) = 0;
    return 1;
}
RE_HOOK(0x468f00, input_11a_clear_4c_468f00, "56 8b 74 24 0c 57 6a 00 8b 46 44");

// FUNCTION: STTA 0x46e820
int __cdecl pow_fields_load_46e820(const char* name, void* dst, int* idx) {
    return pow_fields_load(name, dst, idx, 4);
}
RE_HOOK(0x46e820, pow_fields_load_46e820, "56 8b 74 24 10 68 00 00 80 3f 56");

// ---- Welle 18, Paket w18_0 (Adressen 0x46xxxx): Strahl-Quad mit Zielverfolgung, Nachschub für Einheiten in Reichweite

namespace {
struct QuadVertex {
    uint32_t w0;
    uint32_t color;
    float pos[3];
    float s;
    float t;
};
using QuadDrawFn = int(__cdecl*)(void* dev, const void* verts, int count, int one, int tex, const float* normal,
                                 int m1);
void* w18_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
int w18_int(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
// __ftol der Exe: abschneiden über einen 64-Bit-Wert, EAX = unteres Wort.
int w18_ftol(float f) {
    return static_cast<int>(static_cast<int64_t>(f));
}
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const first_of_list_i_49b550 = re::orig<int __cdecl(int)>(0x49b550);
auto* const dispatch_23d_repeat_49b590 = re::orig<int __cdecl(int, int, int)>(0x49b590);
auto* const list_entry_set_flag8_496fb0 = re::orig<void* __cdecl(int)>(0x496fb0);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
int& g_5b1c14 = re::global<int>(0x5b1c14);
const float& g_const_55c32c = re::global<const float>(0x55c32c);   // 0.2
const float& x7_const_55c308 = re::global<const float>(0x55c308);  // 0.5
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);   // 4.0
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);   // 30.0
const float& g_float_55c61c = re::global<const float>(0x55c61c);   // 1/256
const float& g_float_55c69c = re::global<const float>(0x55c69c);   // 128.0
const float& g_float_55c6bc = re::global<const float>(0x55c6bc);   // 0.1171875
const float& g_float_55c6c0 = re::global<const float>(0x55c6c0);   // 3.93924
const float& g_float_55c718 = re::global<const float>(0x55c718);   // 4.5
}  // namespace

// Strahl i der Liste s (+0x1c+4i aktiv) zeichnen: Ziel über Nachricht 0x11a (+0xd0+4i); aus der Strecke +0x58+24i ->
// +0x64+24i und der Blickrichtung (0, 0, -1) über die Matrix 0x5d0760 ein Quad (Länge +0x44+4i, Kopf 2 Einheiten,
// Breite 0.2), Knoten +0x154+4i auf den Kopf setzen. Zielabstand (sqrt_guarded, ohne Ziel die Frame-Zeit) unter 3.93924
// oder Länge über +0x30+4i - 4: Strahl beenden (+0x44, +0x1c, Knoten +0x154 lösen) und mit Ziel Nachricht 0x23e an
// (*s)+0xcc sowie Effekt 0x1f über 0x538f00 an Ziel- bzw. Endpunkt. Texturkoordinaten aus dem Zähler +0x14c (0..5),
// Farbe +0x14, Textur 0x5b1c14; danach +0x44 += Frame-Zeit * 30. Bei Kreuzprodukt 0 oder NaN zeichnet das Original
// den unveränderten Eckpunktpuffer (dort Stapelinhalt, hier Nullen). Rückgabe: EAX des Originals (0 ohne aktiven
// Strahl, sonst der neue Zähler vor dem Zurücksetzen von 6 auf 0).
// FUNCTION: STTA 0x461450
int __cdecl beam_update_461450(void* ctx, void* s, int i) {
    if (at<int>(s, 0x1c + i * 4) == 0) return 0;
    if (at<int>(s, 0x120 + i * 4) != 0) {
        draw_beam_quad_461b70(ctx, s, i);
        at<int>(s, 0x120 + i * 4) = 0;
    }
    void* const tgt = send_11a_49ad60(at<int>(s, 0xd0 + i * 4));
    const float dt = frame_seconds_get();
    void* const dev = at<void*>(at<void*>(at<void*>(ctx, 8), 0x10), 0x50);
    void* const tbl = at<void*>(at<void*>(dev, 0x74), 8);
    const float down[3] = {0.0f, 0.0f, -1.0f};
    const float* const view = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760)));
    const float* const world = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    float d[3];
    matrix_transform_vec3_53c7d0(view, down, d);
    uint8_t* const q = static_cast<uint8_t*>(s) + i * 24;
    const float* const a = reinterpret_cast<const float*>(q + 0x58);
    const float* const b = reinterpret_cast<const float*>(q + 0x64);
    float e[3];
    e[0] = b[0] - a[0];
    e[1] = b[1] - a[1];
    e[2] = b[2] - a[2];
    float c[3];
    c[0] = d[2] * e[1] - d[1] * e[2];
    c[1] = d[0] * e[2] - d[2] * e[0];
    c[2] = d[1] * e[0] - d[0] * e[1];
    QuadVertex v[4] = {};
    const double len = vec3_normalize_53ca50(c);
    // FCOMP, TEST AH,0x40: bei Länge 0 oder NaN nur zeichnen.
    if (len < static_cast<double>(g_volume_min) || len > static_cast<double>(g_volume_min)) {
        vec3_normalize_53ca50(e);
        const float e2x = e[0] + e[0];
        const float e2y = e[1] + e[1];
        const float e2z = e[2] + e[2];
        e[0] = at<float>(s, 0x44 + i * 4) * e[0];
        e[1] = at<float>(s, 0x44 + i * 4) * e[1];
        e[2] = at<float>(s, 0x44 + i * 4) * e[2];
        v[0].pos[0] = e[0] + a[0];
        v[0].pos[1] = e[1] + a[1];
        v[0].pos[2] = e[2] + a[2];
        v[1].pos[1] = v[0].pos[1];
        v[1].pos[0] = v[0].pos[0];
        v[1].pos[2] = v[0].pos[2];
        v[2].pos[0] = v[0].pos[0] + e2x;
        v[2].pos[1] = v[0].pos[1] + e2y;
        v[2].pos[2] = v[0].pos[2] + e2z;
        v[3].pos[0] = v[1].pos[0] + e2x;
        v[3].pos[1] = v[1].pos[1] + e2y;
        v[3].pos[2] = v[1].pos[2] + e2z;
        if (void* const nd = at<void*>(s, 0x154 + i * 4))
            copy3_to_28_53f260(nd, reinterpret_cast<const int*>(v[0].pos));
        float t[3] = {0.0f, 0.0f, 0.0f};
        double dist;
        if (tgt) {
            locator_resolve_checked_42d5d0(w18_int(tgt), &at<int>(s, 0x134 + i * 4), t, 0);
            e[0] = t[0] - v[0].pos[0];
            e[1] = t[1] - v[0].pos[1];
            e[2] = t[2] - v[0].pos[2];
            dist = sqrt_guarded_53c9f0(e[2] * e[2] + e[1] * e[1] + e[0] * e[0]);
        } else {
            dist = static_cast<double>(dt);
        }
        // FCOMP, TEST AH,1: kleiner oder NaN beendet den Strahl am Ziel, sonst Länge gegen +0x30 - 4 (FCOMPP, nur echt
        // kleiner).
        bool done = false;
        bool at_target = false;
        if (!(dist >= static_cast<double>(g_float_55c6c0))) {
            done = true;
            at_target = true;
        } else if (at<float>(s, 0x30 + i * 4) - g_float_55c3b0 < at<float>(s, 0x44 + i * 4)) {
            done = true;
        }
        if (done) {
            at<int>(s, 0x44 + i * 4) = 0;
            at<int>(s, 0x1c + i * 4) = 0;
            if (void* const nd = at<void*>(s, 0x154 + i * 4)) {
                node_move_children_and_requeue_53f1f0(nd);
                at<int>(s, 0x154 + i * 4) = 0;
            }
            if (tgt) {
                float desc[7];
                const float* const src = at_target ? t : b;
                desc[0] = src[0];
                desc[1] = src[1];
                desc[2] = src[2];
                desc[3] = 0.0f;
                desc[4] = 0.0f;
                desc[5] = 0.0f;
                desc[6] = 1.0f;
                const int color = at<int>(s, 0x14);
                int size = 0x3f800000;  // 1.0
                if (at_target) {
                    input_dispatch(at<int>(at<void*>(s, 0), 0xcc), 0x23e, i, w18_int(tgt));
                    size = 0x40000000;  // 2.0
                }
                const int kind = table_5bb148_int(0x1f);
                const int owner = global_5b7f14_get();
                list_d0_add_entry_538f00(owner, kind, reinterpret_cast<const int*>(desc), size, size, 0x3f4ccccd,
                                         &color, 0x180a88);
            }
        }
        c[0] = c[0] * g_const_55c32c;
        c[1] = c[1] * g_const_55c32c;
        c[2] = c[2] * g_const_55c32c;
        const uint32_t frame = at<uint32_t>(s, 0x14c);
        for (int k = 0; k < 3; ++k) {
            v[0].pos[k] = v[0].pos[k] + c[k];
            v[1].pos[k] = v[1].pos[k] - c[k];
            v[2].pos[k] = v[2].pos[k] - c[k];
            v[3].pos[k] = v[3].pos[k] + c[k];
        }
        const float s0 = static_cast<float>(frame & 1u) * g_float_55c69c * g_float_55c61c;
        v[1].s = s0;
        v[0].s = s0;
        v[3].s = s0 + x7_const_55c308;
        v[2].s = v[3].s;
        const float t0 = static_cast<float>(frame / 5u) * g_float_55c3bc * g_float_55c61c;
        v[3].t = t0;
        v[0].t = t0;
        v[2].t = t0 + g_float_55c6bc;
        v[1].t = v[2].t;
        for (QuadVertex& qv : v) {
            float w[3];
            vec3_transform(world, qv.pos, w);
            qv.pos[0] = w[0];
            qv.pos[1] = w[1];
            qv.pos[2] = w[2];
            qv.color = at<uint32_t>(s, 0x14);
        }
    }
    at<QuadDrawFn>(tbl, 0xf0)(dev, v, 4, 1, g_5b1c14, d, -1);
    at<float>(s, 0x44 + i * 4) = dt * g_float_55c3bc + at<float>(s, 0x44 + i * 4);
    const int n = at<int>(s, 0x14c) + 1;
    at<int>(s, 0x14c) = n;
    if (n == 6) at<int>(s, 0x14c) = 0;
    return n;
}
RE_HOOK(0x461450, beam_update_461450, "81 ec 08 01 00 00 56");

// Nachschub für die Einheit p (Daten p+0x364 = s): Ziel t aus Nachricht 0x123 an global_5b7ec4. Für jede Einheit e der
// Liste s+0xf0 (Anzahl s+0xf4) mit Maske e+0x14 & t+0x14, anderer Partei (+0x10), ohne Flags 0x40c0, mit Flag 0x10000
// und Abstandsquadrat unter (s+0xa4 + 4.5)^2: in_range = 1; je Waffe der Liste e+0xd0 Munitionstyp über 0x46cfd0,
// Bedarf über Nachricht 0x261, Menge = min(Bedarf, p+0x36c / Preis (Tabelle +0xa0 von send_122, Eintrag 0x9c, +0x30))
// über 0x49b590 nachfüllen und p+0x36c belasten; bei Typ 0xb9 am Ende Nachricht 0x246 mit der letzten Kennung. Typen
// 0x62..0x65 zusätzlich Typ 0xc5, danach Spezialgegenstände (Slot über 0x4b03a0, Kosten +0x7704, Nachricht 0x240 mit 2
// bzw. 3). Danach Anzeige über 0x5402d0/0x5405b0 und Ton 0x321 je nach Wechsel von in_range (Merker p+0x37c).
// Rückgabe: 1, sobald eine Waffenliste ganz durchlaufen wurde (EAX des Originals).
// FUNCTION: STTA 0x46d0d0
int __cdecl unit_refill_in_range_46d0d0(void* p) {
    void* const s = at<void*>(p, 0x364);
    int result = 0;
    int in_range = 0;
    send_122_49ab00();
    void* const t = w18_ptr(input_dispatch(global_5b7ec4_get(), 0x123, at<int>(s, 0x14), 0));
    for (uint32_t i = 0; i < at<uint32_t>(s, 0xf4); ++i) {
        auto elem = [&] { return at<void**>(s, 0xf0)[i]; };
        void* const e = elem();
        const uint32_t mask = at<uint32_t>(e, 0x14);
        // Das Original führt hier bei t+0x18 & mask noch das kleinste Abstandsquadrat in einer lokalen Variable, die
        // nie gelesen wird.
        if ((at<uint32_t>(t, 0x14) & mask) == 0) continue;
        if (at<int>(e, 0x10) == at<int>(s, 0x10)) continue;
        const uint32_t flags = at<uint32_t>(e, 0x18);
        if (flags & 0x40c0u) continue;
        if (!(flags & 0x10000u)) continue;
        const float dx = at<float>(e, 0x20) - at<float>(s, 0x20);
        const float dy = at<float>(e, 0x24) - at<float>(s, 0x24);
        const float dz = at<float>(e, 0x28) - at<float>(s, 0x28);
        const float r = at<float>(s, 0xa4) + g_float_55c718;
        const float d2 = dz * dz + dy * dy + dx * dx;
        in_range = 1;
        // FCOMPP, TEST AH,0x41: weiter nur bei r*r echt größer (NaN: nein).
        if (!(r * r > d2)) continue;
        int has_b9 = 0;
        int last_id = -1;
        void* n = list_first(static_cast<uint8_t*>(e) + 0xd0);
        if (n) {
            if (at<int>(n, 0x1c) == 0xb9) has_b9 = 1;
            int slot = 0;
            do {
                if (slot_type_lookup_46cfd0(elem(), n, &slot) != 1) {
                    slot = 0xd6;
                    if (at<int>(n, 0x1c) != 0xb9) bt_log(reinterpret_cast<const char*>(0x5655c4));
                } else if (at<int>(elem(), 0xcc) != 0) {
                    int kind = at<int>(n, 0x1c);
                    if (kind == 0xc2) kind = input_dispatch(at<int>(n, 0xcc), 0x426, 0, 0);
                    const int need = input_dispatch(at<int>(elem(), 0xcc), 0x261, kind, 0);
                    if (need > 0) {
                        const float price = at<float>(at<void*>(send_122_49ab00(), 0xa0), 0x30 + slot * 0x9c);
                        if (price > g_volume_min) {
                            int cnt = w18_ftol(at<float>(p, 0x36c) / price);
                            if (cnt > need) cnt = need;
                            if (cnt > 0) {
                                if (dispatch_23d_repeat_49b590(at<int>(elem(), 0xcc), kind, cnt) != 1) break;
                                list_entry_set_flag8_496fb0(at<int>(elem(), 0x10));
                                dispatch_723_if_marked_4a7270();
                                at<float>(p, 0x36c) = at<float>(p, 0x36c) - static_cast<float>(cnt) * price;
                                if (at<int>(n, 0x1c) != 0xb9) last_id = at<int>(n, 0x10);
                            }
                        }
                    }
                }
                n = list_next(static_cast<uint8_t*>(elem()) + 0xd0, n);
                result = 1;
            } while (n);
            if (has_b9 == 1 && last_id > 0) input_dispatch(at<int>(elem(), 0xcc), 0x246, last_id, 0);
        }
        void* const c = elem();
        const uint32_t ctype = at<uint32_t>(c, 0x1c);
        if (ctype >= 0x62 && ctype <= 0x65 && at<int>(c, 0xcc) != 0) {
            const int idx = first_of_list_i_49b550(0xc5);
            const int need = input_dispatch(at<int>(elem(), 0xcc), 0x261, 0xc5, 0);
            if (need > 0 && idx >= 0) {
                const float price = at<float>(at<void*>(send_122_49ab00(), 0xa0), 0x30 + idx * 0x9c);
                if (price > g_volume_min) {
                    int cnt = w18_ftol(at<float>(p, 0x36c) / price);
                    if (cnt > need) cnt = need;
                    if (cnt > 0 && dispatch_23d_repeat_49b590(at<int>(elem(), 0xcc), 0xc5, cnt) == 1) {
                        list_entry_set_flag8_496fb0(at<int>(elem(), 0x10));
                        dispatch_723_if_marked_4a7270();
                        at<float>(p, 0x36c) = at<float>(p, 0x36c) - static_cast<float>(cnt) * price;
                    }
                }
            }
        }
        const int key = at<int>(elem(), 0x10);
        void* const sl = w18_ptr(slot_by_field40_164_4b03a0(w18_ptr(global_5b7e90_field_94_4f0290()), key));
        if (!sl) continue;
        const float cost = at<float>(at<void*>(send_122_49ab00(), 0xa0), 0x7704);
        // FCOMP, TEST AH,1: nur bei p+0x36c >= Kosten (NaN: nein).
        if (at<int>(sl, 0x90) == 0xc3 && (at<uint8_t>(sl, 0x44) & 0x80) && at<float>(p, 0x36c) >= cost &&
            input_dispatch(at<int>(elem(), 0xcc), 0x240, 0xc3, 2) != 0) {
            at<float>(p, 0x36c) = at<float>(p, 0x36c) - cost;
            at<uint32_t>(sl, 0x44) &= 0xffffff7fu;
            dispatch_723_if_marked_4a7270();
            bt_log(reinterpret_cast<const char*>(0x5655a0));
        }
        if (at<int>(sl, 0x94) == 0xc3 && (at<uint32_t>(sl, 0x44) & 0x100u) && at<float>(p, 0x36c) >= cost &&
            input_dispatch(at<int>(elem(), 0xcc), 0x240, 0xc3, 3) != 0) {
            at<float>(p, 0x36c) = at<float>(p, 0x36c) - cost;
            at<uint32_t>(sl, 0x44) &= 0xfffffeffu;
            dispatch_723_if_marked_4a7270();
            bt_log(reinterpret_cast<const char*>(0x5655a0));
        }
    }
    if (in_range == 1) {
        if (at<int>(p, 0x37c) != 0) return result;
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x358), at<uint32_t>(p, 0x35c), 0.0f);
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x358), at<int>(p, 0x35c), 0xffffffffu, 0x53f5d0, 0, 9,
                                            0x3f800000);
        at<int>(p, 0x37c) = 1;
    } else {
        if (at<int>(p, 0x37c) != 1) return result;
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x358), at<uint32_t>(p, 0x360), 0.0f);
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x358), at<int>(p, 0x360), 0xffffffffu, 0x53f5d0, 0, 9,
                                            0x3f800000);
        at<int>(p, 0x37c) = 0;
    }
    sound_play_slot_plain_4f4870(0x321, static_cast<uint8_t*>(at<void*>(p, 0x364)) + 0x20);
    return result;
}
RE_HOOK(0x46d0d0, unit_refill_in_range_46d0d0, "83 ec 2c 53 55 56 57");

// ---- Welle 19, Paket w19_1 (0x46e8e0)

namespace {
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);  // -1.0

// Zeichenfunktion des Geräts (+0xd4 bzw. +0xf0): Kontext, Eckpunkte, Anzahl, 1, Textur, Normale, Farbe.
using StripDrawFn_46e8e0 = int(__cdecl*)(void* ctx, void* verts, int count, int one, int tex, const float* normal,
                                         int color);

// Eckpunkt fürs Zeichnen (0x1c Byte): +4 Farbe, +8 Position, +0x14 UV; +0 bleibt ungeschrieben.
struct StripVertex46e8e0 {
    uint32_t unused;
    int color;
    float pos[3];
    float uv[2];
};

// Eckpunkt aus dem Index bei Zeilen-Offset off (Tabelle p+0x10): Ecke p+0xc + Index * 0x24 (Position +0, UV +0x1c),
// UV + (p+0x34, p+0x38), Position * p+0x30 + (p+0x24, +0x28, +0x2c), dann mit m transformiert.
void strip_vertex_46e8e0(uint8_t* p, int off, const float* m, int color, StripVertex46e8e0* out) {
    const int idx = *reinterpret_cast<int*>(at<uint8_t*>(p, 0x10) + off);
    uint8_t* corner = at<uint8_t*>(p, 0xc) + idx * 0x24;
    out->uv[0] = at<float>(corner, 0x1c);
    out->uv[1] = at<float>(corner, 0x20);
    out->uv[0] = out->uv[0] + at<float>(p, 0x34);
    out->uv[1] = out->uv[1] + at<float>(p, 0x38);
    out->pos[0] = at<float>(corner, 0);
    out->pos[1] = at<float>(corner, 4);
    out->pos[2] = at<float>(corner, 8);
    out->pos[0] = at<float>(p, 0x30) * out->pos[0];
    out->pos[1] = at<float>(p, 0x30) * out->pos[1];
    out->pos[2] = at<float>(p, 0x30) * out->pos[2];
    out->pos[0] = out->pos[0] + at<float>(p, 0x24);
    out->pos[1] = out->pos[1] + at<float>(p, 0x28);
    out->pos[2] = out->pos[2] + at<float>(p, 0x2c);
    float t[3];
    vec3_transform(m, out->pos, t);
    out->pos[0] = t[0];
    out->pos[1] = t[1];
    out->pos[2] = t[2];
    out->color = color;
}

// Zeile i (0x24 Byte ab p+0x10: +0 Textur, +4 Normale, +0x14 Eckindizes) vorwärts mit Normale und rückwärts mit
// Normale * g_float_55c3a8 zeichnen.
void strip_row_46e8e0(uint8_t* p, int i, void* ctx, StripDrawFn_46e8e0 draw, const float* m, int color,
                      StripVertex46e8e0* verts) {
    const int row = i * 0x24;
    const int tex = *reinterpret_cast<int*>(at<uint8_t*>(p, 0x10) + row);
    for (int j = 0; j < at<int>(p, 0x18); ++j) strip_vertex_46e8e0(p, row + 0x14 + j * 4, m, color, &verts[j]);
    draw(ctx, verts, at<int>(p, 0x18), 1, tex, reinterpret_cast<const float*>(at<uint8_t*>(p, 0x10) + row + 4), color);
    const int last = row + 0x14 + (at<int>(p, 0x18) - 1) * 4;
    for (int j = 0; j < at<int>(p, 0x18); ++j) strip_vertex_46e8e0(p, last - j * 4, m, color, &verts[j]);
    const float* n = reinterpret_cast<const float*>(at<uint8_t*>(p, 0x10) + row + 4);
    float back[3];
    back[0] = n[0] * g_float_55c3a8;
    back[1] = n[1] * g_float_55c3a8;
    back[2] = n[2] * g_float_55c3a8;
    draw(ctx, verts, at<int>(p, 0x18), 1, tex, back, color);
}
}  // namespace

// Gitterzeilen zweiseitig zeichnen (Zeichen-Rückruf, kein direkter Aufrufer): Kontext scene+8 -> +0x10 -> +0x50, Gerät
// Kontext+0x74 -> +8, Zeichenfunktion Gerät+0xd4 (+0xf0 bei Bit 8 in grid+0x4c), Matrix oben auf dem Stapel 0x5cee40,
// Farbe grid+0x60. grid+0x3c == 1: nichts. Reihenfolge nach grid+0x48: 2 = Zeilen +0x14-1 abwärts bis +0x58, 3 = 0 bis
// unter +0x58, sonst 0 bis unter +0x14. Je Zeile höchstens 4 Ecken (+0x18). Rückgabe immer 1.
// FUNCTION: STTA 0x46e8e0
int __cdecl grid_rows_draw_two_sided_46e8e0(void* scene, void* grid) {
    uint8_t* p = static_cast<uint8_t*>(grid);
    void* ctx = at<void*>(at<void*>(at<void*>(scene, 8), 0x10), 0x50);
    void* dev = at<void*>(at<void*>(ctx, 0x74), 8);
    const float* m = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    const StripDrawFn_46e8e0 draw = at<StripDrawFn_46e8e0>(dev, (at<uint8_t>(p, 0x4c) & 8) ? 0xf0 : 0xd4);
    if (at<int>(p, 0x3c) == 1) return 1;
    const int color = at<int>(p, 0x60);
    StripVertex46e8e0 verts[4];
    const int mode = at<int>(p, 0x48);
    if (mode == 2) {
        for (int i = at<int>(p, 0x14) - 1; i >= at<int>(p, 0x58); --i)
            strip_row_46e8e0(p, i, ctx, draw, m, color, verts);
    } else if (mode == 3) {
        for (int i = 0; i < at<int>(p, 0x58); ++i) strip_row_46e8e0(p, i, ctx, draw, m, color, verts);
    } else {
        for (int i = 0; i < at<int>(p, 0x14); ++i) strip_row_46e8e0(p, i, ctx, draw, m, color, verts);
    }
    return 1;
}
RE_HOOK(0x46e8e0, grid_rows_draw_two_sided_46e8e0, "81 ec a0 00 00 00");

namespace {
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const screen_ray_dir_481330 = re::orig<float* __cdecl(float px, float py, float* out)>(0x481330);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const chain_491e60 = re::orig<int __cdecl(void* p)>(0x491e60);
}  // namespace
