// Nachbauten aus dem Adressbereich 0x520000 bis 0x52ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, int a, int b)>(0x5381c0);
auto* const global_5b191c_get = re::orig<int __cdecl()>(0x402e70);
auto* const global_5b7ffc_get = re::orig<int __cdecl()>(0x4f0cb0);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// va_format(0x5610d4, ftol(x * g_55c3ec + g_55c308)), x87 wie im Original (Zwischenwerte in Erweiterung).
// FUNCTION: STTA 0x528680
__declspec(naked) const char* __cdecl format_scaled_int_528680(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x55c3ec
        fmul dword ptr [eax]
        mov eax, 0x55c308
        fadd dword ptr [eax]
        mov eax, 0x54dd50
        call eax
        push eax
        push 0x5610d4
        mov eax, 0x533ff0
        call eax
        add esp, 8
        ret
    }
}
RE_HOOK(0x528680, format_scaled_int_528680, "d9 44 24 04 d8 0d ec c3 55 00");

// Eintrag i (Größe 0x1c) der Tabelle, nur wenn sein Feld +4 gleich 1 ist, sonst nullptr.
// FUNCTION: STTA 0x52b580
void* __cdecl entry1c_if_state1_52b580(uint8_t* base, int i) {
    uint8_t* e = base + i * 0x1c;
    return at(e, 4) == 1 ? e : nullptr;
}
RE_HOOK(0x52b580, entry1c_if_state1_52b580, "8b 44 24 08 8b 54 24 04");

// Feld +0x14 des Eintrags i (Größe 0x1c), 0 bei Index -1.
// FUNCTION: STTA 0x52b5b0
int __cdecl entry1c_field14_52b5b0(uint8_t* base, int i) {
    if (i == -1) return 0;
    return at(base + i * 0x1c, 0x14);
}
RE_HOOK(0x52b5b0, entry1c_field14_52b5b0, "8b 44 24 08 83 f8 ff");

// Nachricht 0x1115 an das Objekt aus 0x5b191c, falls vorhanden.
// FUNCTION: STTA 0x52c990
int __cdecl send_1115_to_5b191c_52c990(int a, int b) {
    int t = global_5b191c_get();
    if (!t) return 0;
    return input_dispatch(t, 0x1115, a, b);
}
RE_HOOK(0x52c990, send_1115_to_5b191c_52c990, "e8 db 64 ed ff 85 c0");

// Nachricht 0x1117 (a, 0) an das Objekt aus 0x5b191c, ohne Objekt kommt a zurück.
// FUNCTION: STTA 0x52c9c0
int __cdecl send_1117_to_5b191c_52c9c0(int a) {
    int t = global_5b191c_get();
    if (!t) return a;
    return input_dispatch(t, 0x1117, a, 0);
}
RE_HOOK(0x52c9c0, send_1117_to_5b191c_52c9c0, "e8 ab 64 ed ff 85 c0");

// Nachricht 0x1118 (a, 0) an das Objekt aus 0x5b191c, ohne Objekt kommt a zurück.
// FUNCTION: STTA 0x52c9f0
int __cdecl send_1118_to_5b191c_52c9f0(int a) {
    int t = global_5b191c_get();
    if (!t) return a;
    return input_dispatch(t, 0x1118, a, 0);
}
RE_HOOK(0x52c9f0, send_1118_to_5b191c_52c9f0, "e8 7b 64 ed ff 85 c0");

// Nächster Eintrag (Größe 0x1c, 0xd6 Stück) nach i, dessen erstes Feld 1 ist, sonst -1.
// FUNCTION: STTA 0x52b520
int __cdecl entry1c_next_state1_52b520(uint8_t* base, int i) {
    for (++i; i < 0xd6; ++i) {
        if (at(base + i * 0x1c, 0) == 1) return i;
    }
    return -1;
}
RE_HOOK(0x52b520, entry1c_next_state1_52b520, "8b 44 24 08 40 3d d6 00 00 00");

// Vorheriger Eintrag (Größe 0x1c) vor i, dessen erstes Feld 1 ist, sonst -1.
// FUNCTION: STTA 0x52b550
int __cdecl entry1c_prev_state1_52b550(uint8_t* base, int i) {
    for (--i; i >= 0; --i) {
        if (at(base + i * 0x1c, 0) == 1) return i;
    }
    return -1;
}
RE_HOOK(0x52b550, entry1c_prev_state1_52b550, "8b 44 24 08 48 85 c0");

// Nachricht 0x1213 mit Zeiger auf (a, b) an das Objekt aus 0x5b7ffc.
// FUNCTION: STTA 0x52cf50
int __cdecl send_1213_to_5b7ffc_52cf50(int a, int b) {
    int v[2];
    v[0] = a;
    v[1] = b;
    int t = global_5b7ffc_get();
    return input_dispatch(t, 0x1213, reinterpret_cast<int>(v), 0);
}
RE_HOOK(0x52cf50, send_1213_to_5b7ffc_52cf50, "83 ec 08 8b 44 24 0c 8b 4c 24 10");

// Setzt drei Felder (+0x2c, +0x30, +0x34) auf Konstanten (Float-Bitmuster), +0x28 auf 0 und 0x5ad10c auf 1. Gibt p zurück.
// FUNCTION: STTA 0x52d6d0
void* __cdecl set_defaults_2c_30_34_52d6d0(void* p) {
    at<uint32_t>(p, 0x2c) = 0xbe900000;
    at<uint32_t>(p, 0x30) = 0xc118c000;
    at<uint32_t>(p, 0x34) = 0x421d2000;
    at(p, 0x28) = 0;
    re::global<int>(0x5ad10c) = 1;
    return p;
}
RE_HOOK(0x52d6d0, set_defaults_2c_30_34_52d6d0, "8b 44 24 04 c7 40 2c 00 00 90 be");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const locale_text_1bc = re::orig<const char* __cdecl(int)>(0x4aed30);
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const bt_fatal = re::orig<int __cdecl(const char*, ...)>(0x531f30);
}  // namespace

// Zähler +0x98 in 0 bis 8 umlaufen lassen (>= 9 gibt 0, < 0 gibt 8), Text locale_text_1bc davon an das Objekt (+0xa0)->+0xc (Nachricht 0x8a5).
// FUNCTION: STTA 0x527010
int __cdecl cycle_text_send_8a5_527010(uint8_t* p) {
    if (at<int>(p, 0x98) >= 9) at<int>(p, 0x98) = 0;
    if (at<int>(p, 0x98) < 0) at<int>(p, 0x98) = 8;
    const char* s = locale_text_1bc(at<int>(p, 0x98));
    return input_dispatch(at<int>(at<uint8_t*>(p, 0xa0), 0xc), 0x8a5, reinterpret_cast<int>(s), 0);
}
RE_HOOK(0x527010, cycle_text_send_8a5_527010, "56 8b 74 24 08 83 be 98 00 00 00 09");

// Qualitätsstufe 0 bis 2 als Menütext (0x400 + q); sonst bt_fatal und 0.
// FUNCTION: STTA 0x528630
const char* __cdecl quality_text_528630(int q) {
    if (q == 0) return locale_get_string(0x400);
    if (q == 1) return locale_get_string(0x401);
    if (q == 2) return locale_get_string(0x402);
    bt_fatal(reinterpret_cast<const char*>(0x58b790));
    return nullptr;
}
RE_HOOK(0x528630, quality_text_528630, "8b 44 24 04 83 e8 00 74 32");

// Winkel x und y (Grad) im Objekt (+0x54)->+8 ablegen (+0x9c, +0xa0) und tan(x * k), tan(y * k) in +0xa4, +0xa8.
// FUNCTION: STTA 0x52cf80
__declspec(naked) void __cdecl store_angles_tan_52cf80(void*, float, float) {
    __asm {
        push esi
        mov eax, [esp + 8]
        mov edx, [esp + 0xc]
        mov ecx, [eax + 0x54]
        mov esi, [ecx + 8]
        mov eax, [esp + 0x10]
        mov [esi + 0x9c], edx
        mov [esi + 0xa0], eax
        mov ecx, 0x55c308
        fld dword ptr [esp + 0xc]
        fmul dword ptr [ecx]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esi + 0xa4]
        mov ecx, 0x55c308
        fld dword ptr [esp + 0x14]
        fmul dword ptr [ecx]
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esi + 0xa8]
        add esp, 4
        pop esi
        ret
    }
}
RE_HOOK(0x52cf80, store_angles_tan_52cf80, "8b 44 24 04 8b 54 24 08 d9 44 24 08");

// ---- Welle 7, Paket 3 (101 bis 160 Byte)
namespace {
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);  // Anzeigeobjekt, die Stapelargumente des Aufrufers ignoriert es
}  // namespace

// Fragt über renderer_table()+0x100 (Methode (Anzeigeobjekt, Index, Puffer, arg), 0 am Ende) die Anzeigemodi ab und
// sucht den ersten mit Wert 0x20 bei Puffer+8 (Bedeutung des Felds nicht belegt). 1 wenn gefunden, sonst 0.
// FUNCTION: STTA 0x528460
int __cdecl display_mode_has_32_528460(int arg) {
    uint8_t buf[0x40] = {};
    int i = 0;
    for (;;) {
        uint8_t* table = renderer_table();
        void* dev = display_get();
        auto fn = at<int(__cdecl*)(void*, int, void*, int)>(table, 0x100);
        if (fn(dev, i, buf, arg) == 0) return 0;
        if (at<int>(buf, 8) == 0x20) return 1;
        ++i;
    }
}
RE_HOOK(0x528460, display_mode_has_32_528460, "83 ec 14 53 55 56 57 33 f6");

// Baut aus g_video_cd_path (0x5bb3b0) und dem Dateinamen aus der Tabelle bei 0x58cf04 den Pfad in 0x5bb2ac,
// 0 wenn der Tabelleneintrag leer ist.
// FUNCTION: STTA 0x52d0d0
char* __cdecl video_path_52d0d0(int index) {
    const char* name = re::global<const char*>(0x58cf04 + index * 4);
    if (!name) return nullptr;
    char* buf = &re::global<char>(0x5bb2ac);
    strcpy(buf, &re::global<char>(0x5bb3b0));
    strcat(buf, name);
    return buf;
}
RE_HOOK(0x52d0d0, video_path_52d0d0, "8b 44 24 04 8b 14 85 04 cf 58 00");

// ---- Welle 8, Paket 8 (bis 250 Byte)
namespace {
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const find_entry_56d318_4b17a0 = re::orig<int* __cdecl(int)>(0x4b17a0);
auto* const unit_type_index_by_name_49b890 = re::orig<int __cdecl(const char*)>(0x49b890);
auto* const table_500_find_by_key_5382c0 = re::orig<void* __cdecl(int)>(0x5382c0);
const float& g_float_one = re::global<const float>(0x55c30c);   // 1.0
const float& g_volume_min = re::global<const float>(0x55c324);  // 0.0
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& x7_const_55c5bc = re::global<const float>(0x55c5bc);

// Setzt bei Einsatznamen name das Feld off in Eintrag (Größe 0x1c) des Einheitentyps auf 1; unbekannter Name: bt_fatal
// mit fmt. Leerer Name oder unbekannt: 0, sonst 1.
int briefing_flag_set(const char* name, uint8_t* base, int off, uintptr_t fmt) {
    if (*name == 0) return 0;
    const int i = unit_type_index_by_name_49b890(name);
    if (i != -1) {
        at<int>(base, off + i * 0x1c) = 1;
        return 1;
    }
    bt_fatal(reinterpret_cast<const char*>(fmt), name);
    return 0;
}

// Nachricht 0x35fff mit den vier Werten des Eintrags idx aus der Tabelle 0x560990 und den Feldern +0x14/+0x18 von p2
// über die Methode +0x74 des Objekts ((p1+0x50)->0x74)->8.
int send_35fff_table(uint8_t* p1, uint8_t* p2, int idx) {
    int L[20] = {};
    uint8_t* iv = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(p1, 0x50), 0x74), 8);
    L[7] = at<int>(p2, 0x14);
    L[5] = 0x3f800000;
    L[8] = at<int>(p2, 0x18);
    L[6] = 0x3f800000;
    for (int k = 0; k < 4; k++) L[1 + k] = at<int>(table_560990_entry(idx), k * 4);
    L[0] = 0x35fff;
    at<int(__cdecl*)(void*, void*)>(iv, 0x74)(p1, L);
    return 1;
}
}  // namespace

// Erstes Feld des Eintrags aus 0x56d318 zu v, sonst v selbst (Argument a wird nicht benutzt).
// FUNCTION: STTA 0x521a40
int __cdecl entry_first_or_self_521a40(int, int v) {
    const int* e = find_entry_56d318_4b17a0(v);
    return e ? e[0] : v;
}
RE_HOOK(0x521a40, entry_first_or_self_521a40, "56 8b 74 24 0c 56");

// FUNCTION: STTA 0x52b850
int __cdecl briefing_set_14_52b850(const char* name, uint8_t* base) {
    return briefing_flag_set(name, base, 0x14, 0x58cca8);
}
RE_HOOK(0x52b850, briefing_set_14_52b850, "56 8b 74 24 08 80 3e 00");

// FUNCTION: STTA 0x52b8a0
int __cdecl briefing_set_18_52b8a0(const char* name, uint8_t* base) {
    return briefing_flag_set(name, base, 0x18, 0x58ccf0);
}
RE_HOOK(0x52b8a0, briefing_set_18_52b8a0, "56 8b 74 24 08 80 3e 00");

// FUNCTION: STTA 0x52b6d0
int __cdecl briefing_set_0_52b6d0(const char* name, uint8_t* base) {
    return briefing_flag_set(name, base, 0, 0x58cb9c);
}
RE_HOOK(0x52b6d0, briefing_set_0_52b6d0, "56 8b 74 24 08 80 3e 00");

// Zählt, wie viele der vier Werte ab +0x88 dem Wert v oder (wenn v im Eintrag aus 0x56d318 steht) dessen Paarwert
// entsprechen.
// FUNCTION: STTA 0x522050
int __cdecl count_matching_88_522050(uint8_t* p, int v) {
    int a = v, b = v;
    if (const int* e = find_entry_56d318_4b17a0(v)) {
        a = e[0];
        b = e[1];
    }
    int n = 0;
    for (int i = 0; i < 4; i++) {
        const int x = at<int>(p, 0x88 + i * 4);
        if (x == a || x == b) n++;
    }
    return n;
}
RE_HOOK(0x522050, count_matching_88_522050, "53 56 57 8b 7c 24 14 57");

// Nächster Index nach i (bis 0x18) in der Tabelle 0x596478 (Größe 200), dessen Schlüssel in der 500er-Tabelle
// vorkommt, sonst i.
// FUNCTION: STTA 0x52a3a0
int __cdecl next_known_key_index_52a3a0(int i) {
    for (int j = i + 1; j < 0x19; j++) {
        if (table_500_find_by_key_5382c0(re::global<int>(0x596478 + j * 200))) return j;
    }
    return i;
}
RE_HOOK(0x52a3a0, next_known_key_index_52a3a0, "53 8b 5c 24 08 56 57 8d 7b 01");

// obj_set_flag4(a, c == 1); obj_set_flag4(b, d == 1).
// FUNCTION: STTA 0x523eb0
uint32_t __cdecl set_flags4_pair_523eb0(void* a, void* b, int c, int d) {
    obj_set_flag4_4056e0(a, c == 1);
    return obj_set_flag4_4056e0(b, d == 1);
}
RE_HOOK(0x523eb0, set_flags4_pair_523eb0, "83 7c 24 0c 01 75 09 8b 44 24 04");

// Wert *pv auf 0..2 begrenzen; Flag-Bit 2 von b setzen, wenn *pv (vor der Begrenzung) 0 oder 1 ist, von a bei 1 oder 2.
// Beide vorher gelöscht.
// FUNCTION: STTA 0x528500
uint32_t __cdecl set_flags4_by_level_528500(int* pv, void* a, void* b) {
    const int v = *pv;
    obj_set_flag4_4056e0(a, 0);
    uint32_t r = obj_set_flag4_4056e0(b, 0);
    if (v < 0) *pv = 0;
    if (v > 2) *pv = 2;
    if (v == 0 || v == 1) r = obj_set_flag4_4056e0(b, 1);
    if (v == 2 || v == 1) r = obj_set_flag4_4056e0(a, 1);
    return r;
}
RE_HOOK(0x528500, set_flags4_by_level_528500, "53 55 8b 6c 24 10 56 57 8b 7c 24 14");

// FUNCTION: STTA 0x52c2a0
int __cdecl send_35fff_table560990_0_52c2a0(uint8_t* p1, uint8_t* p2) { return send_35fff_table(p1, p2, 0); }
RE_HOOK(0x52c2a0, send_35fff_table560990_0_52c2a0, "83 ec 60 53 56 57 8b 7c 24 70");

// FUNCTION: STTA 0x5239f0
int __cdecl send_35fff_table560990_9_5239f0(uint8_t* p1, uint8_t* p2) { return send_35fff_table(p1, p2, 9); }
RE_HOOK(0x5239f0, send_35fff_table560990_9_5239f0, "83 ec 60 53 56 57 8b 7c 24 70");

// FUNCTION: STTA 0x52ce00
int __cdecl send_35fff_table560990_3_52ce00(uint8_t* p1, uint8_t* p2) { return send_35fff_table(p1, p2, 3); }
RE_HOOK(0x52ce00, send_35fff_table560990_3_52ce00, "83 ec 60 53 56 57 8b 7c 24 70");

// *pv = ftol(*pv * k1 + k2) * k3 (float), danach Flag-Bit 2 von a und b löschen und wieder setzen: b bei Wert unter
// 1.0 (oder nicht über 0), a bei Wert über 0 (oder 1.0 erreicht). Rückgabe: Ergebnis des letzten Flag-Aufrufs.
// FUNCTION: STTA 0x528570
uint32_t __cdecl set_flags4_by_scaled_value_528570(float* pv, void* a, void* b) {
    const int n = static_cast<int>(*pv * g_float_55c3ec + x7_const_55c308);
    float f = static_cast<float>(n) * x7_const_55c5bc;
    *pv = f;
    obj_set_flag4_4056e0(a, 0);
    uint32_t r = obj_set_flag4_4056e0(b, 0);
    if (!(f >= g_volume_min)) {
        f = 0.0f;
        r = obj_set_flag4_4056e0(b, 1);
    } else if (f > g_float_one) {
        return obj_set_flag4_4056e0(a, 1);
    } else if (f < g_float_one) {
        r = obj_set_flag4_4056e0(b, 1);
    }
    if (f > g_float_one) return r;
    if (f <= g_volume_min) return r;
    return obj_set_flag4_4056e0(a, 1);
}
RE_HOOK(0x528570, set_flags4_by_scaled_value_528570, "56 8b 74 24 08 57 d9 06");

// Objekt (+0x18)-Liste: Objekte 0x79 und 0x7a ausschalten, 0x79 wieder an, wenn +0x20 > 0 (sonst +0x20 = 0, höchstens 7).
// Sammelt bis zu 3 Indizes ab +0x20, an denen p2[0x98 + i*4] == 1 ist, in +0x24 bis +0x2c (sonst -1); bei mehr als 3
// Treffern wird 0x7a eingeschaltet. Rückgabe: wie im Original EAX (-1 ohne p2, sonst 8 oder Ergebnis des letzten Aufrufs).
// FUNCTION: STTA 0x525a40
int __cdecl list_slots_update_525a40(uint8_t* p1, uint8_t* p2) {
    void* list = at<void*>(p1, 0x18);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(list, 0x79), 0);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p1, 0x18), 0x7a), 0);
    if (at<int>(p1, 0x20) <= 0) at<int>(p1, 0x20) = 0;
    else obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p1, 0x18), 0x79), 1);
    if (at<int>(p1, 0x20) >= 8) at<int>(p1, 0x20) = 7;
    int* o = &at<int>(p1, 0x24);
    o[0] = o[1] = o[2] = -1;
    int r = -1;
    if (p2 != nullptr) {
        int i = at<int>(p1, 0x20);
        r = i;
        if (i < 8) {
            int cnt = 0;
            for (; i < 8; i++) {
                if (at<int>(p2, 0x98 + i * 4) == 1) {
                    if (cnt < 3) *o = i;
                    cnt++;
                    o++;
                }
            }
            r = 8;
            if (cnt > 3) r = obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p1, 0x18), 0x7a), 1);
        }
    }
    return r;
}
RE_HOOK(0x525a40, list_slots_update_525a40, "56 8b 74 24 08 57 33 ff 8b 46 18");

// ---- Welle 9, Paket 9 (bis 300 Byte)
namespace {
auto* const value_248_by_entry_4b1750 = re::orig<int __cdecl(void*, int)>(0x4b1750);
auto* const global_5b7b3c_get = re::orig<uint8_t* __cdecl()>(0x4b08d0);
auto* const record_with_flags_5_4b0c30 = re::orig<uint8_t* __cdecl(int)>(0x4b0c30);
auto* const slot_rule_check_4b0f30 = re::orig<int __cdecl(void*, void*, int)>(0x4b0f30);
auto* const last_not_minus1_of3_at48_4aea90 = re::orig<int __cdecl(int)>(0x4aea90);
auto* const table_entry_set_537960 = re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
int& g_58cfc8 = re::global<int>(0x58cfc8);
int& g_58cfcc = re::global<int>(0x58cfcc);

// Trägt Eintrag idx (Handler, Modus, Größe, zwei weitere Werte) über table_entry_set_537960 ein, 1 bei Erfolg. Die übrigen
// Stapelwörter des Originals sind unbelegter Stapelinhalt und werden hier 0.
int register_table_entry(int idx, int handler, int mode, int size, int w5 = 0, int w6 = 0) {
    return table_entry_set_537960(idx, handler, mode, size, 0, w5, w6, 0, 0, 0, 0, 0, 0) != 0;
}
}  // namespace

// Nachricht 0x17 an das Ziel (*p)->0x14, deren Ergebnis geht an list_slots_update_525a40.
// FUNCTION: STTA 0x525a10
int __cdecl list_slots_update_by_17_525a10(int* p) {
    int r = input_dispatch(at<int>(reinterpret_cast<void*>(*p), 0x14), 0x17, 0, 0);
    return list_slots_update_525a40(reinterpret_cast<uint8_t*>(p), reinterpret_cast<uint8_t*>(r));
}
RE_HOOK(0x525a10, list_slots_update_by_17_525a10, "56 8b 74 24 08 6a 00 6a 00");

// Paarwert des Eintrags aus 0x56d318, wenn dort Wert 1 (value_248_by_entry) vorliegt, sonst v.
// FUNCTION: STTA 0x521a00
int __cdecl entry_pair_value_if_set_521a00(void* a, int v) {
    const int* e = find_entry_56d318_4b17a0(v);
    if (e && value_248_by_entry_4b1750(a, v) == 1) return e[1];
    return v;
}
RE_HOOK(0x521a00, entry_pair_value_if_set_521a00, "56 57 8b 7c 24 10 57");

// Summe von count_matching_88 über die 0x12 Zeiger ab p+0x1f4 (leere übersprungen).
// FUNCTION: STTA 0x5220a0
int __cdecl count_matching_88_all_5220a0(uint8_t* p, int v) {
    int n = 0;
    for (int i = 0; i < 0x12; i++) {
        uint8_t* s = at<uint8_t*>(p, 0x1f4 + i * 4);
        if (s) n += count_matching_88_522050(s, v);
    }
    return n;
}
RE_HOOK(0x5220a0, count_matching_88_all_5220a0, "8b 44 24 04 53 55 8b 6c 24 10");

// Feld +0xc des Eintrags idx (Größe 0x1c) aus b; vorher bei gesetztem Bit 0x28 in Byte +0x94 des Datensatzes idx
// (Größe 0x9c, Tabelle 0x5b7b3c) entry_first_or_self (Ergebnis unbenutzt). 0 bei idx -1.
// FUNCTION: STTA 0x521a60
int __cdecl entry1c_field_c_521a60(int a, uint8_t* b, int idx) {
    if (idx == -1) return 0;
    uint8_t* g = global_5b7b3c_get();
    if (at<uint8_t>(g, idx * 0x9c + 0x94) & 0x28) entry_first_or_self_521a40(a, idx);
    return at<int>(b, idx * 0x1c + 0xc);
}
RE_HOOK(0x521a60, entry1c_field_c_521a60, "56 8b 74 24 10 83 fe ff");

// Geht die Datensätze (record_with_flags_5, ab Index 0) durch, nimmt die Treffer (Regel 0, Flag 0x10 nicht gesetzt)
// nach den ersten skip Treffern als (Zeiger, 0) in arr auf (höchstens count Stück, Rest vorbelegt mit (0, -1)).
// 1, wenn es mehr Treffer als count gab.
// FUNCTION: STTA 0x523ab0
int __cdecl collect_matching_records_523ab0(int, int a, uint8_t* c, int* arr, int count, int skip) {
    for (int i = 0; i < count; i++) {
        arr[i * 2] = 0;
        arr[i * 2 + 1] = -1;
    }
    int matched = 0;
    int hits = 0;
    int* cur = arr;
    uint8_t* rec = record_with_flags_5_4b0c30(0);
    while (rec) {
        int rule = slot_rule_check_4b0f30(reinterpret_cast<void*>(a), rec, at<int>(c, 0xc));
        int idx = last_not_minus1_of3_at48_4aea90(a);
        uint8_t* g = global_5b7b3c_get();
        if (!(at<uint8_t>(g, idx * 0x9c + 0x94) & 0x10) && rule == 0) {
            if (matched >= skip) {
                if (hits < count) {
                    cur[1] = rule;
                    cur[0] = reinterpret_cast<int>(rec);
                }
                hits++;
                cur += 2;
            }
            matched++;
        }
        rec = record_with_flags_5_4b0c30(at<int>(rec, 0) + 1);
    }
    return hits > count;
}
RE_HOOK(0x523ab0, collect_matching_records_523ab0, "83 ec 08 53 8b 5c 24 20 55 33 ed");

// Die folgenden Funktionen tragen je einen Eintrag (Nummer, Handler, Modus, Größe) in die Tabelle von
// table_entry_set_537960 ein; Rückgabe 1 bei Erfolg.
// FUNCTION: STTA 0x520170
int __cdecl register_entry_2c_520170() { return register_table_entry(0x2c, 0x5201d0, 8, 0x172c); }
RE_HOOK(0x520170, register_entry_2c_520170, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x520b00
int __cdecl register_entry_2b_520b00() { return register_table_entry(0x2b, 0x520b60, 8, 0xd94); }
RE_HOOK(0x520b00, register_entry_2b_520b00, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x5220e0
int __cdecl register_entry_2e_5220e0() { return register_table_entry(0x2e, 0x522140, 8, 0xb90); }
RE_HOOK(0x5220e0, register_entry_2e_5220e0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x5247a0
int __cdecl register_entry_2d_5247a0() { return register_table_entry(0x2d, 0x524800, 8, 0x30); }
RE_HOOK(0x5247a0, register_entry_2d_5247a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x525b10
int __cdecl register_entry_25_525b10() { return register_table_entry(0x25, 0x525b70, 8, 0x18ec); }
RE_HOOK(0x525b10, register_entry_25_525b10, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x526690
int __cdecl register_entry_24_526690() { return register_table_entry(0x24, 0x5266f0, 8, 0xb0); }
RE_HOOK(0x526690, register_entry_24_526690, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x527070
int __cdecl register_entry_36_527070() { return register_table_entry(0x36, 0x5270d0, 8, 0x158); }
RE_HOOK(0x527070, register_entry_36_527070, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x528810
int __cdecl register_entry_28_528810() { return register_table_entry(0x28, 0x528870, 8, 0xb0); }
RE_HOOK(0x528810, register_entry_28_528810, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x5293c0
int __cdecl register_entry_27_5293c0() { return register_table_entry(0x27, 0x529420, 8, 0x2c); }
RE_HOOK(0x5293c0, register_entry_27_5293c0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x529ba0
int __cdecl register_entry_23_529ba0() { return register_table_entry(0x23, 0x529c00, 8, 0x18); }
RE_HOOK(0x529ba0, register_entry_23_529ba0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52a3f0
int __cdecl register_entry_31_52a3f0() { return register_table_entry(0x31, 0x52a450, 8, 0x1c); }
RE_HOOK(0x52a3f0, register_entry_31_52a3f0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52b990
int __cdecl register_entry_34_52b990() { return register_table_entry(0x34, 0x52b9f0, 8, 0x2c); }
RE_HOOK(0x52b990, register_entry_34_52b990, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52c3a0
int __cdecl register_entry_3b_52c3a0() { return register_table_entry(0x3b, 0x52c400, 8, 0x234); }
RE_HOOK(0x52c3a0, register_entry_3b_52c3a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52ca20
int __cdecl register_entry_33_52ca20() { return register_table_entry(0x33, 0x52ca80, 8, 0x1c); }
RE_HOOK(0x52ca20, register_entry_33_52ca20, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52d140
int __cdecl register_entry_32_52d140() { return register_table_entry(0x32, 0x52d1a0, 8, 0x2c); }
RE_HOOK(0x52d140, register_entry_32_52d140, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52d670
int __cdecl register_entry_21_52d670() { return register_table_entry(0x21, 0x52d700, 8, 0x48); }
RE_HOOK(0x52d670, register_entry_21_52d670, "83 ec 34 56 57 83 ec 34 33 c0");

// Wie die übrigen, Modus 4 und zwei Werte aus 0x58cfc8 und 0x58cfcc.
// FUNCTION: STTA 0x52de40
int __cdecl register_entry_f3_52de40() { return register_table_entry(0xf3, 0x52deb0, 4, 0x489c, g_58cfc8, g_58cfcc); }
RE_HOOK(0x52de40, register_entry_f3_52de40, "83 ec 34 8b 0d cc cf 58 00");
