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

// Setzt drei Felder (+0x2c, +0x30, +0x34) auf Konstanten (Float-Bitmuster), +0x28 auf 0 und 0x5ad10c auf 1. Gibt p
// zurück.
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

// Zähler +0x98 in 0 bis 8 umlaufen lassen (>= 9 gibt 0, < 0 gibt 8), Text locale_text_1bc davon an das Objekt
// (+0xa0)->+0xc (Nachricht 0x8a5).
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
auto* const display_get =
    re::orig<void* __cdecl()>(0x402450);  // Anzeigeobjekt, die Stapelargumente des Aufrufers ignoriert es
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
int __cdecl send_35fff_table560990_0_52c2a0(uint8_t* p1, uint8_t* p2) {
    return send_35fff_table(p1, p2, 0);
}
RE_HOOK(0x52c2a0, send_35fff_table560990_0_52c2a0, "83 ec 60 53 56 57 8b 7c 24 70");

// FUNCTION: STTA 0x5239f0
int __cdecl send_35fff_table560990_9_5239f0(uint8_t* p1, uint8_t* p2) {
    return send_35fff_table(p1, p2, 9);
}
RE_HOOK(0x5239f0, send_35fff_table560990_9_5239f0, "83 ec 60 53 56 57 8b 7c 24 70");

// FUNCTION: STTA 0x52ce00
int __cdecl send_35fff_table560990_3_52ce00(uint8_t* p1, uint8_t* p2) {
    return send_35fff_table(p1, p2, 3);
}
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

// Objekt (+0x18)-Liste: Objekte 0x79 und 0x7a ausschalten, 0x79 wieder an, wenn +0x20 > 0 (sonst +0x20 = 0, höchstens
// 7). Sammelt bis zu 3 Indizes ab +0x20, an denen p2[0x98 + i*4] == 1 ist, in +0x24 bis +0x2c (sonst -1); bei mehr als
// 3 Treffern wird 0x7a eingeschaltet. Rückgabe: wie im Original EAX (-1 ohne p2, sonst 8 oder Ergebnis des letzten
// Aufrufs).
// FUNCTION: STTA 0x525a40
int __cdecl list_slots_update_525a40(uint8_t* p1, uint8_t* p2) {
    void* list = at<void*>(p1, 0x18);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(list, 0x79), 0);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p1, 0x18), 0x7a), 0);
    if (at<int>(p1, 0x20) <= 0)
        at<int>(p1, 0x20) = 0;
    else
        obj_set_flag4_4056e0(list_find_obj_by_10_405530(at<void*>(p1, 0x18), 0x79), 1);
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
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
int& g_58cfc8 = re::global<int>(0x58cfc8);
int& g_58cfcc = re::global<int>(0x58cfcc);

// Trägt Eintrag idx (Handler, Modus, Größe, zwei weitere Werte) über table_entry_set_537960 ein, 1 bei Erfolg. Die
// übrigen Stapelwörter des Originals sind unbelegter Stapelinhalt und werden hier 0.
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
int __cdecl register_entry_2c_520170() {
    return register_table_entry(0x2c, 0x5201d0, 8, 0x172c);
}
RE_HOOK(0x520170, register_entry_2c_520170, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x520b00
int __cdecl register_entry_2b_520b00() {
    return register_table_entry(0x2b, 0x520b60, 8, 0xd94);
}
RE_HOOK(0x520b00, register_entry_2b_520b00, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x5220e0
int __cdecl register_entry_2e_5220e0() {
    return register_table_entry(0x2e, 0x522140, 8, 0xb90);
}
RE_HOOK(0x5220e0, register_entry_2e_5220e0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x5247a0
int __cdecl register_entry_2d_5247a0() {
    return register_table_entry(0x2d, 0x524800, 8, 0x30);
}
RE_HOOK(0x5247a0, register_entry_2d_5247a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x525b10
int __cdecl register_entry_25_525b10() {
    return register_table_entry(0x25, 0x525b70, 8, 0x18ec);
}
RE_HOOK(0x525b10, register_entry_25_525b10, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x526690
int __cdecl register_entry_24_526690() {
    return register_table_entry(0x24, 0x5266f0, 8, 0xb0);
}
RE_HOOK(0x526690, register_entry_24_526690, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x527070
int __cdecl register_entry_36_527070() {
    return register_table_entry(0x36, 0x5270d0, 8, 0x158);
}
RE_HOOK(0x527070, register_entry_36_527070, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x528810
int __cdecl register_entry_28_528810() {
    return register_table_entry(0x28, 0x528870, 8, 0xb0);
}
RE_HOOK(0x528810, register_entry_28_528810, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x5293c0
int __cdecl register_entry_27_5293c0() {
    return register_table_entry(0x27, 0x529420, 8, 0x2c);
}
RE_HOOK(0x5293c0, register_entry_27_5293c0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x529ba0
int __cdecl register_entry_23_529ba0() {
    return register_table_entry(0x23, 0x529c00, 8, 0x18);
}
RE_HOOK(0x529ba0, register_entry_23_529ba0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52a3f0
int __cdecl register_entry_31_52a3f0() {
    return register_table_entry(0x31, 0x52a450, 8, 0x1c);
}
RE_HOOK(0x52a3f0, register_entry_31_52a3f0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52b990
int __cdecl register_entry_34_52b990() {
    return register_table_entry(0x34, 0x52b9f0, 8, 0x2c);
}
RE_HOOK(0x52b990, register_entry_34_52b990, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52c3a0
int __cdecl register_entry_3b_52c3a0() {
    return register_table_entry(0x3b, 0x52c400, 8, 0x234);
}
RE_HOOK(0x52c3a0, register_entry_3b_52c3a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52ca20
int __cdecl register_entry_33_52ca20() {
    return register_table_entry(0x33, 0x52ca80, 8, 0x1c);
}
RE_HOOK(0x52ca20, register_entry_33_52ca20, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52d140
int __cdecl register_entry_32_52d140() {
    return register_table_entry(0x32, 0x52d1a0, 8, 0x2c);
}
RE_HOOK(0x52d140, register_entry_32_52d140, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x52d670
int __cdecl register_entry_21_52d670() {
    return register_table_entry(0x21, 0x52d700, 8, 0x48);
}
RE_HOOK(0x52d670, register_entry_21_52d670, "83 ec 34 56 57 83 ec 34 33 c0");

// Wie die übrigen, Modus 4 und zwei Werte aus 0x58cfc8 und 0x58cfcc.
// FUNCTION: STTA 0x52de40
int __cdecl register_entry_f3_52de40() {
    return register_table_entry(0xf3, 0x52deb0, 4, 0x489c, g_58cfc8, g_58cfcc);
}
RE_HOOK(0x52de40, register_entry_f3_52de40, "83 ec 34 8b 0d cc cf 58 00");

// ---- Welle 10, Paket 9
namespace {
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const global_5b1b24_get = re::orig<int __cdecl()>(0x402db0);
auto* const message_deliver_recursive_nodata_538250 = re::orig<int __cdecl(void*, int, int, int)>(0x538250);
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const sub_402f70 = re::orig<void __cdecl(void*)>(0x402f70);
auto* const sub_402fe0 = re::orig<void __cdecl(void*)>(0x402fe0);
auto* const count_slots_of_type_4b05d0 = re::orig<int __cdecl(void*, int, int)>(0x4b05d0);
auto* const table_register_29_51cc10 = re::orig<int __cdecl()>(0x51cc10);
auto* const table_register_2a_51e4f0 = re::orig<int __cdecl()>(0x51e4f0);
auto* const record_with_flags_9_4b0c70 = re::orig<uint8_t* __cdecl(int)>(0x4b0c70);
auto* const row_check_4b1050 = re::orig<int __cdecl(void*, void*)>(0x4b1050);
auto* const entry_56d318_matches_4b17e0 = re::orig<int __cdecl(void*, int)>(0x4b17e0);
auto* const entry52_unless_dead_4aead0 = re::orig<void* __cdecl(void*, int)>(0x4aead0);
auto* const entry_by_flags_4aeaf0 = re::orig<void* __cdecl(void*, int)>(0x4aeaf0);
auto* const chain_405570 = re::orig<uint8_t* __cdecl(void*)>(0x405570);
}  // namespace

// Zählt je nach Bit 0x28 im Byte +0x94 des Datensatzes idx (Größe 0x9c, Tabelle 0x5b7b3c) mit count_matching_88_all
// oder count_slots_of_type (Modus 1).
// FUNCTION: STTA 0x529280
int __cdecl count_slots_or_matching_529280(int, void* a, int idx) {
    uint8_t* g = global_5b7b3c_get();
    if (!(at<uint8_t>(g, idx * 0x9c + 0x94) & 0x28)) return count_slots_of_type_4b05d0(a, idx, 1);
    return count_matching_88_all_5220a0(static_cast<uint8_t*>(a), idx);
}
RE_HOOK(0x529280, count_slots_or_matching_529280, "e8 4b 76 f8 ff 8b 4c 24 0c");

// Trägt Eintrag 0x22 ein und ruft bei Erfolg die übrigen Eintragsfunktionen auf, 1 bei Erfolg.
// FUNCTION: STTA 0x52ab50
int __cdecl register_entries_all_52ab50() {
    if (!register_table_entry(0x22, 0x52abf0, 8, 0x1818)) return 0;
    table_register_29_51cc10();
    table_register_2a_51e4f0();
    register_entry_28_528810();
    register_entry_2c_520170();
    register_entry_23_529ba0();
    register_entry_2b_520b00();
    register_entry_2e_5220e0();
    register_entry_2d_5247a0();
    register_entry_27_5293c0();
    register_entry_24_526690();
    register_entry_31_52a3f0();
    register_entry_25_525b10();
    register_entry_36_527070();
    return 1;
}
RE_HOOK(0x52ab50, register_entries_all_52ab50, "83 ec 34 56 57 83 ec 34 33 c0");

// Wie collect_matching_records_523ab0, aber mit record_with_flags_9, row_check_4b1050 und Zusatzprüfung über
// entry1c_field14 (Wert 1 ergibt -1) und den Eintrag 0x56d318 (kein Treffer ergibt 3). 1, wenn es mehr Treffer als
// count gab.
// FUNCTION: STTA 0x523ba0
int __cdecl collect_matching_records_9_523ba0(uint8_t* p1, void* p2, void* obj, int* arr, int count, int skip) {
    for (int i = 0; i < count; i++) {
        arr[i * 2] = 0;
        arr[i * 2 + 1] = -1;
    }
    int matched = 0;
    int hits = 0;
    int* cur = arr;
    for (uint8_t* rec = record_with_flags_9_4b0c70(0); rec; rec = record_with_flags_9_4b0c70(at<int>(rec, 0) + 1)) {
        int rule = row_check_4b1050(obj, rec);
        if (rule == 0) {
            const int key = at<int>(rec, 0);
            if (entry1c_field14_52b5b0(p1, key) == 1) {
                rule = -1;
            } else if (find_entry_56d318_4b17a0(key) && entry_56d318_matches_4b17e0(p2, key) == 0) {
                rule = 3;
            }
        }
        int idx = last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(obj));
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
    }
    return hits > count;
}
RE_HOOK(0x523ba0, collect_matching_records_9_523ba0, "51 53 8b 5c 24 1c 55 33 ed");

// Für die 0x24 Objekte ab p3+0x1c (Kette über chain_405570) wird der Zustand aus dem Eintrag in p2+0x164 (je Objekt)
// oder aus dem Datensatz des Objekts (+0x64) übernommen. Ohne Eintrag (0) wird aus dem Datensatz kopiert, sonst über
// entry_by_flags / entry52_unless_dead nach Modus (*p3)+0x1814 gewählt. src behält seinen Wert über die Durchläufe.
// FUNCTION: STTA 0x5208e0
void __cdecl copy_entry_states_5208e0(int, uint8_t* p2, int* p3) {
    void* src = p2;
    int* pb = reinterpret_cast<int*>(p2 + 0x164);
    for (int i = 0; i < 0x24; i++) {
        uint8_t* o = reinterpret_cast<uint8_t*>(p3[7 + i]);
        uint8_t* e = chain_405570(o);
        uint8_t* rec = at<uint8_t*>(o, 0x64);
        at<int>(rec, 0x9c) = i;
        uint8_t* ent = reinterpret_cast<uint8_t*>(pb[i]);
        if (!ent) {
            memcpy(e + 0x2c, rec, 0x34);
            memcpy(e + 0x60, rec + 0x34, 0x34);
            memcpy(e + 0x94, rec + 0x68, 0x34);
            at<uint32_t>(e, 8) &= ~0x100u;
        } else {
            uint8_t* ctx = reinterpret_cast<uint8_t*>(p3[0]);
            const int mode = at<int>(ctx, 0x1814);
            if (mode == 0) {
                src = entry_by_flags_4aeaf0(at<void*>(ctx, 0x1c), reinterpret_cast<int>(ent));
            } else if (mode >= 1 && mode <= 4) {
                const int v = at<int>(ent, 0x84 + mode * 4);
                src = (v != -1) ? entry52_unless_dead_4aead0(at<void*>(ctx, 0x1c), v) : nullptr;
            }
            if (src)
                memcpy(e + 0x2c, src, 0x34);
            else
                at<int>(e, 0x34) = 0;
            at<int>(e, 0x68) = 0;
            at<int>(e, 0x9c) = 0;
            at<uint32_t>(e, 8) |= 0x100;
        }
    }
}
RE_HOOK(0x5208e0, copy_entry_states_5208e0, "83 ec 08 8b 44 24 10 8b 4c 24 14");

// Für count Objekte (h = p4[k], Paar = p2[2k], p2[2k+1]) die Zustandskopie des Objekts in der Kette: ohne Eintrag
// (p2[2k] == 0) aus dem Datensatz (+0x64) und Wert -1 in +0x9c, sonst aus entry52_unless_dead. p6 und p7 setzen Bit
// 0x100 und 0x200.
// FUNCTION: STTA 0x524510
void __cdecl set_entry_states_524510(void* base, int* p2, int, int* p4, int count, int p6, int p7) {
    for (int k = 0; k < count; k++) {
        uint8_t* h = reinterpret_cast<uint8_t*>(p4[k]);
        uint8_t* e = chain_405570(h);
        uint8_t* rec = at<uint8_t*>(h, 0x64);
        obj_set_flag4_4056e0(h, 0);
        const uint32_t fl = at<uint32_t>(e, 8) & 0xfffffcffu;
        at<uint32_t>(e, 8) = fl;
        int* pair = p2 + k * 2;
        if (pair[0] == 0) {
            memcpy(e + 0x2c, rec, 0x34);
            memcpy(e + 0x60, rec + 0x34, 0x34);
            memcpy(e + 0x94, rec + 0x68, 0x34);
            if (p7 == 1) at<uint32_t>(e, 8) = fl | 0x200;
            at<int>(rec, 0x9c) = -1;
        } else {
            const int v = at<int>(reinterpret_cast<void*>(pair[0]), 0);
            void* src = entry52_unless_dead_4aead0(base, v);
            memcpy(e + 0x2c, src, 0x34);
            at<int>(e, 0x68) = 0;
            at<int>(e, 0x9c) = 0;
            if (p6 == 1) at<uint32_t>(e, 8) |= 0x100;
            if (p7 == 1) at<uint32_t>(e, 8) |= 0x200;
            if (pair[1] == 0) obj_set_flag4_4056e0(h, 1);
            at<int>(rec, 0x9c) = at<int>(reinterpret_cast<void*>(pair[0]), 0);
        }
    }
}
RE_HOOK(0x524510, set_entry_states_524510, "51 8b 44 24 18 85 c0");

// Übernimmt die Optionen aus p+0x2c (0x3c Byte) in die Spieloptionen, speichert sie in die Registry, wendet sie an und
// initialisiert bei gesetzten Anzeigeschaltern (+0x20, +0x24, +0x28 gleich 1) die Anzeige über die Renderertabelle
// (+0x1c) neu.
// FUNCTION: STTA 0x5286b0
void __cdecl options_apply_reinit_5286b0(uint8_t* p) {
    memcpy(options_get(), p + 0x2c, 0x3c);
    sub_402f70(p + 0x2c);
    sub_402fe0(options_get());
    if (!(at<int>(p, 0x20) == 1 || at<int>(p, 0x24) == 1 || at<int>(p, 0x28) == 1)) return;
    display_mode_has_32_528460(1);
    unsigned flags = 0;
    if (at<int>(p, 0x20) == 1) flags = 3;
    if (at<int>(p, 0x24) == 1) flags |= 4;
    if (at<int>(p, 0x28) == 1) flags |= 8;
    using InitFn = int(__cdecl*)(void*, void*, void*, int);
    uint8_t* rt = renderer_table();
    flags |= 0x20;
    HWND win = get_main_window();
    void* disp = display_get();
    int r = at<InitFn>(rt, 0x1c)(disp, p + 0x68, win, static_cast<int>(flags));
    if (r != 1) {
        bt_fatal(reinterpret_cast<const char*>(0x5605ac));
        return;
    }
    if (at<int>(p, 0x24) == 1 || at<int>(p, 0x28) == 1) {
        bt_log(reinterpret_cast<const char*>(0x5605d0), 0x280, 0x1e0);
        int dims[2] = {0x280, 0x1e0};
        rt = renderer_table();
        win = get_main_window();
        disp = display_get();
        r = at<InitFn>(rt, 0x1c)(disp, dims, win, 0x83);
        if (r != 1) bt_fatal(reinterpret_cast<const char*>(0x5605ac));
        bt_log(reinterpret_cast<const char*>(0x5607d0));
        message_deliver_recursive_nodata_538250(reinterpret_cast<void*>(global_5b1b24_get()), 0xe13, 0, 0);
        bt_log(reinterpret_cast<const char*>(0x5607c4));
        frame_stats_warmup();
    }
}
RE_HOOK(0x5286b0, options_apply_reinit_5286b0, "83 ec 14 53 8b 5c 24 1c 55 56 57");

// ---- Welle 11, Paket 5

namespace {
auto* const unk_5b18a8_set = re::orig<void __cdecl(int)>(0x402470);
auto* const receivers_unblock_538370 = re::orig<int __cdecl(void*)>(0x538370);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const global_5b7ff8_get = re::orig<int __cdecl()>(0x4f0ca0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const quad_submit_offset_53ad60 = re::orig<int __cdecl(void*, int, float, float, float, uint32_t)>(0x53ad60);
auto* const quad_submit_rect_53aeb0 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53aeb0);
auto* const table_entry_4aeb50 = re::orig<void* __cdecl(void*, int)>(0x4aeb50);
auto* const table_entry_4aeb70 = re::orig<void* __cdecl(void*, int)>(0x4aeb70);
auto* const owner_flag40000_set_4ae280 = re::orig<int __cdecl(int)>(0x4ae280);
auto* const obj_set_flag40_4812c0 = re::orig<int __cdecl(int)>(0x4812c0);
auto* const send_b2c_then_b21_4f9f30 = re::orig<int __cdecl(int)>(0x4f9f30);
auto* const dispatch_d14_0_496ed0 = re::orig<int __cdecl()>(0x496ed0);
auto* const dispatch_d14_1_496eb0 = re::orig<int __cdecl()>(0x496eb0);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
auto* const global_5b7ed0_get = re::orig<int __cdecl()>(0x4f0040);
auto* const send_15_479fc0 = re::orig<int __cdecl(int)>(0x479fc0);
auto* const send_126_49ac20 = re::orig<int __cdecl(int, int, int)>(0x49ac20);
auto* const send_126_computer_49ac80 = re::orig<int __cdecl(int, int, int)>(0x49ac80);
auto* const record_with_flags_21_4b0cb0 = re::orig<uint8_t* __cdecl(int)>(0x4b0cb0);
auto* const find_slot_table164_4b0010 = re::orig<int __cdecl(void*, int)>(0x4b0010);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c6a0 = re::global<const float>(0x55c6a0);

// Symbol des Eintrags edi an der Position von Objekt si, bei Treffer des Eingabeziels (Art 0x17) zusätzlich ein Rahmen
// (Tabelle 0x4aeb70, Eintrag 0). Rechnung in double (Original: x87).
void draw_slot_icon(void* p1, uint8_t* self, uint8_t* si, int edi) {
    void* tab = at<void*>(at<void*>(self, 0), 0x1c);
    void* e = table_entry_4aeb50(tab, at<int>(reinterpret_cast<void*>(edi), 0x54));
    double y = static_cast<double>(at<float>(si, 0x44)) + at<float>(si, 0x34) + g_float_55c358;
    double x = static_cast<double>(at<int>(si, 0x28)) + at<float>(si, 0x40) + at<float>(si, 0x30) - at<int>(e, 0x14) -
               g_float_55c358;
    quad_submit_rect_53aeb0(p1, e, static_cast<float>(x), static_cast<float>(y), 0x3fc00000, 0xffffffff);
    if (input_dispatch(at<int>(at<void*>(self, 0x10), 0x14), 0x17, 0, 0) == edi) {
        void* f = table_entry_4aeb70(at<void*>(at<void*>(self, 0), 0x1c), 0);
        float y2 = static_cast<float>(static_cast<double>(at<float>(si, 0x44)) + at<float>(si, 0x34));
        float x2 = static_cast<float>(static_cast<double>(at<float>(si, 0x40)) + at<float>(si, 0x30));
        quad_submit_rect_53aeb0(p1, f, x2, y2, 0x3f800000, 0x46ff0000);
    }
}
}  // namespace

// FUNCTION: STTA 0x52c360
int __cdecl enter_screen_52c360(uint8_t* a, int b) {
    unk_5b18a8_set(0);
    receivers_unblock_538370(at<void*>(at<void*>(a, 0x24), 0x14));
    swap_5b1cd0_47a520(1);
    return message_queue_add_norc_5381f0(at<int>(a, 0x24), 2, b, 0);
}
RE_HOOK(0x52c360, enter_screen_52c360, "56 6a 00 e8 08 61 ed ff");

// 1, wenn die Zahl aus 0x529280 für den Eintrag den Mindestwert (Feld +0x10 des Eintrags, Größe 0x1c) erreicht.
// FUNCTION: STTA 0x5292c0
int __cdecl entry_count_reached_5292c0(uint8_t* a, int b, int c) {
    int e = entry_first_or_self_521a40(b, c);
    int n = count_slots_or_matching_529280(reinterpret_cast<int>(a), reinterpret_cast<void*>(b), e);
    return n >= at<int>(a, e * 0x1c + 0x10);
}
RE_HOOK(0x5292c0, entry_count_reached_5292c0, "8b 44 24 0c 56 57 8b 7c 24 10");

// Zeichnet zwei Vierecke mit Eintrag 0x65 der Liste 58, Größe p->+0x10 * 0x55c6a0 (oben und unten).
// FUNCTION: STTA 0x52cec0
int __cdecl draw_bars_52cec0(uint8_t* p) {
    int g = global_5b7ff8_get();
    int list = list_58_find_next_by_key_539f20(at<int>(at<void*>(reinterpret_cast<void*>(g), 0xc), 4), 0, 0x65);
    float s = at<float>(p, 0x10) * g_float_55c6a0;
    uint32_t v1 = at<uint32_t>(display_get(), 0x10);
    quad_submit_offset_53ad60(at<void*>(p, 0), list, 0.0f, 0.0f, 1.0f, v1);
    display_get();
    uint32_t v2 = at<uint32_t>(display_get(), 0x10);
    float h = static_cast<float>(static_cast<double>(at<float>(display_get(), 0x14)) - s);
    return quad_submit_offset_53ad60(at<void*>(p, 0), list, 0.0f, h, 1.0f, v2);
}
RE_HOOK(0x52cec0, draw_bars_52cec0, "53 56 57 e8 d8 3d fc ff");

// a == 0: Eingabe sperren, sonst freigeben.
// FUNCTION: STTA 0x52cfe0
int __cdecl set_input_locked_52cfe0(int a) {
    if (a == 0) {
        swap_5b1cd4_47a540(0);
        owner_flag40000_set_4ae280(1);
        obj_set_flag40_4812c0(1);
        send_b2c_then_b21_4f9f30(1);
        dispatch_d14_0_496ed0();
        input_dispatch(global_5b7f08_get(), 0x72e, 0, 0);
        input_dispatch(global_5b7f08_get(), 0x72f, 0, 0);
        send_126_49ac20(0x260, 1, 0);
        return send_126_computer_49ac80(0x260, 1, 0);
    }
    swap_5b1cd4_47a540(1);
    owner_flag40000_set_4ae280(0);
    send_b2c_then_b21_4f9f30(0);
    obj_set_flag40_4812c0(0);
    dispatch_d14_1_496eb0();
    swap_5b1cd0_47a520(1);
    send_15_479fc0(global_5b7ed0_get());
    send_126_49ac20(0x260, 0, 0);
    return send_126_computer_49ac80(0x260, 0, 0);
}
RE_HOOK(0x52cfe0, set_input_locked_52cfe0, "8b 44 24 04 85 c0 75 6f");

// Zeichnet je belegtem Zeiger ab self+0x1f4 (Schritt 4, bis 0x248) das Symbol; Objekt si = *(self + local - 0x1d8).
// FUNCTION: STTA 0x521840
void __cdecl draw_slot_icons_521840(void* p1, uint8_t* self) {
    for (int local = 500; local < 0x248; local += 4) {
        uint8_t* si = at<uint8_t*>(self, local - 0x1d8);
        int edi = at<int>(at<void*>(at<void*>(self, 0), 0x18), local);
        if (edi) draw_slot_icon(p1, self, si, edi);
    }
}
RE_HOOK(0x521840, draw_slot_icons_521840, "51 53 8b 5c 24 10 55 8b 6c 24 10");

// Wie 0x521840, aber 0x24 Objekte aus den Zeigern ab self+0x1c; der Eintrag kommt aus Tabelle +0x164 des Besitzers.
// FUNCTION: STTA 0x520a00
void __cdecl draw_slot_icons_520a00(void* p1, uint8_t* self) {
    uint8_t** ptr = reinterpret_cast<uint8_t**>(self + 0x1c);
    for (int n = 0x24; n != 0; n--, ptr++) {
        uint8_t* si = *ptr;
        int edi = at<int>(at<void*>(at<void*>(self, 0), 0x18), at<int>(at<void*>(si, 0x64), 0x9c) * 4 + 0x164);
        if (edi) draw_slot_icon(p1, self, si, edi);
    }
}
RE_HOOK(0x520a00, draw_slot_icons_520a00, "51 53 8b 5c 24 10 55 8b 6c 24 10");

// Füllt p4 (p5 Paare {Flag, Zeiger}) mit den zulässigen Datensätzen ab Index 0; die ersten p6 passenden werden
// übersprungen. Flag -1 bei gesperrtem Eintrag. Ergebnis: mehr passende als p5.
// FUNCTION: STTA 0x523cc0
int __cdecl collect_entries_523cc0(uint8_t* p1, uint8_t* p2, uint8_t* p3, int* p4, int p5, int p6) {
    for (int i = 0; i < p5; i++) {
        p4[i * 2] = 0;
        p4[i * 2 + 1] = -1;
    }
    int local_4 = 0, local_8 = 0;
    int* ptr = p4 + 1;
    uint8_t* rec = record_with_flags_21_4b0cb0(0);
    while (rec) {
        int id = at<int>(rec, 0);
        int flag = -1;
        if (entry1c_if_state1_52b580(p1, id)) {
            flag = 0;
            if (find_entry_56d318_4b17a0(id) && !entry_56d318_matches_4b17e0(p2, id)) flag = -1;
        }
        int idx = last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(p3));
        uint8_t* g = global_5b7b3c_get();
        if (!(at<uint8_t>(g, idx * 0x9c + 0x94) & 0x10) && flag == 0) {
            if (local_4 >= p6) {
                if (local_8 < p5) {
                    bool b = false;
                    uint8_t* ent = static_cast<uint8_t*>(entry1c_if_state1_52b580(p1, id));
                    int cnt = count_matching_88_all_5220a0(p2, id);
                    if (cnt >= at<int>(ent, 8) && find_slot_table164_4b0010(p2, reinterpret_cast<int>(p3)) >= 0x24)
                        b = true;
                    if (id == 0xcb && (at<int>(p3, 0x4c) != -1 || count_matching_88_522050(p3, 0xcb) > 0)) b = true;
                    if ((id == 0xce || id == 0xcf) && count_matching_88_522050(p3, id) > 0) b = true;
                    if (((id == 0xcc || id == 0xcd) && count_matching_88_522050(p3, id) > 0) || b)
                        *ptr = -1;
                    else
                        *ptr = 0;
                    ptr[-1] = reinterpret_cast<int>(rec);
                }
                local_8++;
                ptr += 2;
            }
            local_4++;
        }
        rec = record_with_flags_21_4b0cb0(id + 1);
    }
    return local_8 > p5;
}
RE_HOOK(0x523cc0, collect_entries_523cc0, "83 ec 08 53 8b 5c 24 20 55 33 ed");

// ---- Paket w13_8
namespace {
auto* const count_used_table1f4_4b0590 = re::orig<int __cdecl(void*)>(0x4b0590);
auto* const count_used_table23c_4b05b0 = re::orig<int __cdecl(void*)>(0x4b05b0);
auto* const find_entry_side_down_accepted_4b0ec0 = re::orig<void* __cdecl(uint8_t*, void*)>(0x4b0ec0);
auto* const find_entry_side_up_accepted_4b0df0 = re::orig<void* __cdecl(uint8_t*, void*)>(0x4b0df0);
}  // namespace

// Prüft die Grenzen einer Aufstellung ctx = *p: jeder Eintrag (0xd6 ab +0xb4, Schritt 0x1c) mit Zustand 1 muss
// entry_count_reached bestehen, jeder Eintrag mit entry1c_if_state1 darf höchstens count_matching_88_all viele haben,
// und die Zähler count_used_table1f4 / 23c dürfen die Grenzen +0x90 / +0x94 von p+0x24 nicht überschreiten. Rückgabe
// 1/0.
// FUNCTION: STTA 0x529300
int __cdecl entry_limits_ok_529300(void* p) {
    uint8_t* const ctx = at<uint8_t*>(p, 0);
    uint8_t* const lst = at<uint8_t*>(ctx, 0x18);
    for (int i = 0; i < 0xd6; ++i) {
        if (at(ctx, 0xb4 + i * 0x1c) == 1 && entry_count_reached_5292c0(ctx + 0xa8, reinterpret_cast<int>(lst), i) == 0)
            return 0;
    }
    for (int i = 0; i < 0xd6; ++i) {
        uint8_t* const e = static_cast<uint8_t*>(entry1c_if_state1_52b580(ctx + 0xa8, i));
        if (e && count_matching_88_all_5220a0(lst, i) > at(e, 8)) return 0;
    }
    uint8_t* const lim = at<uint8_t*>(p, 0x24);
    if (count_used_table1f4_4b0590(lst) > at(lim, 0x90)) return 0;
    return count_used_table23c_4b05b0(lst) <= at(lim, 0x94) ? 1 : 0;
}
RE_HOOK(0x529300, entry_limits_ok_529300, "53 8b 5c 24 08 55 56 8b 03 57 33 f6");

// Setzt für die 21 Einträge idx = 0x24 bis 0x38 der Objektliste a3 (ab +0x1c, Werte aus a2 ab +0x1f4) die Daten des
// Knotens chain_405570(Objekt): Wert 0: die 3 mal 13 Wörter aus dem Datensatz (Objekt +0x64) nach +0x2c, +0x60, +0x94,
// Bit 8 in +8 löschen; sonst den Eintrag (entry52_unless_dead bzw. entry_by_flags) nach +0x2c, oder +0x34 = 0, dann
// +0x68 = 0, +0x9c = 0, Bit 8 in +8 setzen. Für idx 0x36 bis 0x39 die Nachbarobjekte (idx - 2, idx + 1) umschalten
// (find_entry_side_down / up), für idx 0x24 die Bits 8 und 9 in +8 löschen. Danach die Objekte 0x4c bis 0x4e der Liste
// in a3->0x10->0x10->0x44 einschalten und je nach freien Plätzen (3 - (a3+0xd90)->0x94) ab +0x23c von a2 wieder
// ausschalten. a1 wird nicht benutzt.
// FUNCTION: STTA 0x5215c0
void __cdecl entries_apply_5215c0(int /*a1*/, uint8_t* a2, uint8_t* a3) {
    int* c = reinterpret_cast<int*>(a3 + 0x1c);
    int* w = reinterpret_cast<int*>(a2 + 0x1f4);
    uint8_t* sel = nullptr;
    for (int idx = 0x24; idx - 0x24 < 0x15; ++idx, ++c, ++w) {
        uint8_t* const obj = reinterpret_cast<uint8_t*>(*c);
        uint8_t* const node = chain_405570(obj);
        uint8_t* const rec = at<uint8_t*>(obj, 0x64);
        at(rec, 0x9c) = idx;
        uint8_t* const v = reinterpret_cast<uint8_t*>(*w);
        if (!v) {
            memcpy(node + 0x2c, rec, 0x34);
            memcpy(node + 0x60, rec + 0x34, 0x34);
            memcpy(node + 0x94, rec + 0x68, 0x34);
            at<uint32_t>(node, 8) &= 0xfffffeff;
        } else {
            uint8_t* const ctx = at<uint8_t*>(a3, 0);
            bool by_flags = idx >= 0x36 && idx <= 0x38;
            if (!by_flags) {
                const int m = at(ctx, 0x1814);
                if (m == 0) {
                    by_flags = true;
                } else if (m >= 1 && m <= 4) {
                    const int e = at(v, 0x84 + m * 4);
                    sel =
                        e != -1 ? static_cast<uint8_t*>(entry52_unless_dead_4aead0(at<void*>(ctx, 0x1c), e)) : nullptr;
                }
            }
            if (by_flags)
                sel = static_cast<uint8_t*>(entry_by_flags_4aeaf0(at<void*>(ctx, 0x1c), reinterpret_cast<int>(v)));
            if (!sel)
                at(node, 0x34) = 0;
            else
                memcpy(node + 0x2c, sel, 0x34);
            at(node, 0x68) = 0;
            at(node, 0x9c) = 0;
            at<uint32_t>(node, 8) |= 0x100;
        }
        if (idx >= 0x36 && idx <= 0x39) {
            uint8_t* const ctx = at<uint8_t*>(a3, 0);
            void* const o_down = list_find_obj_by_10_405530(at<void*>(a3, 0x18), idx - 2);
            void* const o_up = list_find_obj_by_10_405530(at<void*>(a3, 0x18), idx + 1);
            obj_set_flag4_4056e0(o_down, 0);
            obj_set_flag4_4056e0(o_up, 0);
            if (v) {
                if (find_entry_side_down_accepted_4b0ec0(ctx + 0xa8, v)) obj_set_flag4_4056e0(o_down, 1);
                if (find_entry_side_up_accepted_4b0df0(ctx + 0xa8, v)) obj_set_flag4_4056e0(o_up, 1);
            }
        }
        if (idx == 0x24) at<uint32_t>(node, 8) &= 0xfffffcff;
    }
    void* const lst = at<void*>(at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(a3, 0), 0x10), 0x10), 0x44);
    int left = 3 - at(at<uint8_t*>(a3, 0xd90), 0x94);
    for (int i = 0; i < 3; ++i) obj_set_flag4_4056e0(list_find_obj_by_10_405530(lst, i + 0x4c), 1);
    int s = 3;
    if (left > 0) {
        do {
            if (--s != 0) {
                const int* q = reinterpret_cast<const int*>(a2 + 0x23c + s * 4);
                while (*q != 0) {
                    --s;
                    --q;
                    if (s == 0) break;
                }
            }
            if (s >= 0) obj_set_flag4_4056e0(list_find_obj_by_10_405530(lst, s + 0x4c), 0);
        } while (--left != 0);
    }
}
RE_HOOK(0x5215c0, entries_apply_5215c0, "83 ec 14 8b 44 24 20 8b 4c 24 1c 53");

// ---- Paket w14_8: Nachbauten aus 0x520000 bis 0x52ffff ----
namespace {
const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, int)>(0x4f4870);
auto* const unit_slot_assign_4aeec0 = re::orig<int __cdecl(void*, void*, int)>(0x4aeec0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, uint32_t)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<uint8_t* __cdecl(void*, int, int, int, const void*, int)>(0x5400b0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const unit_apply_type_rows_4b0420 = re::orig<int __cdecl(void*)>(0x4b0420);
auto* const unit_type_set_fields90_94_4b0490 = re::orig<int __cdecl(void*)>(0x4b0490);
auto* const slots88_revalidate_4b1560 = re::orig<int __cdecl(void*, void*)>(0x4b1560);
auto* const table_592488_field4_of_84_4aeab0 = re::orig<int __cdecl(void*)>(0x4aeab0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const ini_read_section = re::orig<void __cdecl(const char*, const char*, void*, void*, void*, int)>(0x403820);
auto* const table_58cd38_entry = re::orig<void* __cdecl(int)>(0x52b940);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const string_draw_with_shadow_538780 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x538780);
const float& g_volume_scale = re::global<const float>(0x55c314);
}  // namespace
int __cdecl unit_hires_view_setup_523f00(void* pv);  // nachgebaut weiter unten

// FUNCTION: STTA 0x52b500
int __cdecl call_4f4870_37_52b500() {
    return sound_play_slot_plain_4f4870(0x37, 0);
}
RE_HOOK(0x52b500, call_4f4870_37_52b500, "6a 00 6a 37 e8 67 93 fc ff");

// FUNCTION: STTA 0x52b510
int __cdecl call_4f4870_38_52b510() {
    return sound_play_slot_plain_4f4870(0x38, 0);
}
RE_HOOK(0x52b510, call_4f4870_38_52b510, "6a 00 6a 38 e8 57 93 fc ff");

// Kopiert die sieben Dwords ab +0x44 nach +0x28 und ruft unit_hires_view_setup_523f00. Rückgabe wie EAX.
// FUNCTION: STTA 0x524770
int __cdecl copy_fields_44_to_28_call_523f00_524770(void* p) {
    for (int i = 0; i < 7; ++i) at(p, 0x28 + i * 4) = at(p, 0x44 + i * 4);
    return unit_hires_view_setup_523f00(p);
}
RE_HOOK(0x524770, copy_fields_44_to_28_call_523f00_524770, "8b 54 24 04 56 b9 07 00 00 00");

// Eintrag mit +0x50 != -1: Zeile in der Tabelle ctx+0xa8 suchen (Seite "up"), ohne Treffer -1, sonst
// unit_slot_assign_4aeec0. Danach last_not_minus1_of3_at48_4aea90. Rückgabe wie EAX.
// FUNCTION: STTA 0x521920
int __cdecl entry_apply_side_up_521920(void* a, uint8_t* e) {
    if (at(e, 0x50) != -1) {
        uint8_t* const ctx = at<uint8_t*>(a, 0);
        const int* const r = static_cast<const int*>(find_entry_side_up_accepted_4b0df0(ctx + 0xa8, e));
        if (!r) return -1;
        unit_slot_assign_4aeec0(at<void*>(ctx, 0x18), e, *r);
    }
    return last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(e));
}
RE_HOOK(0x521920, entry_apply_side_up_521920, "56 8b 74 24 0c 57 83 7e 50 ff 74 31");

// FUNCTION: STTA 0x521970
int __cdecl entry_apply_side_down_521970(void* a, uint8_t* e) {
    if (at(e, 0x50) != -1) {
        uint8_t* const ctx = at<uint8_t*>(a, 0);
        const int* const r = static_cast<const int*>(find_entry_side_down_accepted_4b0ec0(ctx + 0xa8, e));
        if (!r) return -1;
        unit_slot_assign_4aeec0(at<void*>(ctx, 0x18), e, *r);
    }
    return last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(e));
}
RE_HOOK(0x521970, entry_apply_side_down_521970, "56 8b 74 24 0c 57 83 7e 50 ff 74 31");

// Hires-POW-Objekt anlegen: altes Objekt in *out freigeben, POW zu name laden, Objekt erzeugen und in *out ablegen.
// Das Original reicht seinen eigenen Parameterplatz out als Ausgabe an file_load_dispatch_wrapper_545d20 weiter
// (handle). Rückgabe immer 1.
// FUNCTION: STTA 0x524650
int __cdecl pow_create_hires_object_524650(const char* name, void* world, int* out) {
    if (*out) spw_object_free_53f970(reinterpret_cast<void*>(*out));
    *out = 0;
    int handle = reinterpret_cast<int>(out);
    if (!file_load_dispatch_wrapper_545d20(name, display_get(), &handle, re::global<uint32_t>(0x58b3e8))) {
        bt_fatal(str(0x58b474), name);
        return 1;
    }
    const uint32_t s[8] = {0, 0, 0xbf000000, 0, 0, 0, 0x3f800000, 0x3f800000};
    uint8_t* const o = dynamic_object_create_5400b0(world, handle, 0, 0, s, 0);
    *out = reinterpret_cast<int>(o);
    spw_entries_set_fields_flags_5405b0(o, 0, 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
    return 1;
}
RE_HOOK(0x524650, pow_create_hires_object_524650, "83 ec 20 56 8b 74 24 30 57 8b 06");

// Je 57 Einträge ab +0x164 und 21 Einträge ab +0x23c von p durchgehen und Typzeilen gegen die Tabelle in ctx+0xa8
// prüfen. Rückgabe wie EAX (Ergebnis der letzten Prüfung, bei Treffer unit_slot_assign_4aeec0).
// FUNCTION: STTA 0x529aa0
int __cdecl unit_slots_apply_types_529aa0(void* a, uint8_t* p) {
    uint8_t* const tbl = at<uint8_t*>(a, 0) + 0xa8;
    for (int i = 0; i < 0x39; ++i) {
        uint8_t* const e = at<uint8_t*>(p, 0x164 + i * 4);
        if (!e) continue;
        if (entry1c_field14_52b5b0(tbl, at(e, 0x88)) == 1 || entry1c_field14_52b5b0(tbl, at(e, 0x8c)) == 1)
            unit_apply_type_rows_4b0420(e);
        if (entry1c_field14_52b5b0(tbl, at(e, 0x90)) == 1 || entry1c_field14_52b5b0(tbl, at(e, 0x94)) == 1)
            unit_type_set_fields90_94_4b0490(e);
        slots88_revalidate_4b1560(p, e);
    }
    int eax = 0;
    for (int i = 0; i < 0x15; ++i) {
        uint8_t* const e = at<uint8_t*>(p, 0x23c + i * 4);
        if (!e) continue;
        eax = entry1c_field14_52b5b0(tbl, at(e, 0x50));
        if (eax != 1) continue;
        eax = unit_slot_assign_4aeec0(p, e, table_592488_field4_of_84_4aeab0(e) + 0x78);
    }
    return eax;
}
RE_HOOK(0x529aa0, unit_slots_apply_types_529aa0, "8b 44 24 04 53 8b 5c 24 0c 55 56 57");

// Liest missions/<name>/interface.txt: Tabelle in p (214 Einträge zu 0x1c Byte) leeren, dann fünf Abschnitte mit
// eigenen Zeilenfunktionen lesen (0x52b6d0, 0x52b720, 0x52b7a0 "mandatory", 0x52b850 "excluded", 0x52b8a0 "visitors").
// Rückgabe 1.
// FUNCTION: STTA 0x52b5d0
int __cdecl mission_interface_file_read_52b5d0(void* a, void* p) {
    for (int k = 0; k < 0xd6; ++k) {
        at(p, k * 0x1c) = 0;
        at(p, k * 0x1c + 4) = 0;
        at(p, k * 0x1c + 0xc) = 0;
        at(p, k * 0x1c + 0x14) = 0;
    }
    char path[260];
    crt_sprintf(path, str(0x58cb80), at<const char*>(a, 4));
    bt_log(str(0x58cb60), path);
    ini_read_section(path, str(0x58cb58), reinterpret_cast<void*>(0x52b6d0), p, nullptr, -1);
    ini_read_section(path, str(0x58cb50), reinterpret_cast<void*>(0x52b720), p, nullptr, -1);
    ini_read_section(path, str(0x58cb44), reinterpret_cast<void*>(0x52b7a0), p, nullptr, -1);
    ini_read_section(path, str(0x58cb38), reinterpret_cast<void*>(0x52b850), p, nullptr, -1);
    ini_read_section(path, str(0x58cb2c), reinterpret_cast<void*>(0x52b8a0), p, nullptr, -1);
    bt_log(str(0x58cb0c), path);
    return 1;
}
RE_HOOK(0x52b5d0, mission_interface_file_read_52b5d0, "81 ec 04 01 00 00 b9 d6 00 00 00 56");

// Levelliste der Debug-Auswahl ("Select level with UP/DOWN ..."): Titel, danach je eine Zeile "[Name]: [Text]" mit
// Zeilenabstand aus font_get_402d70(0)[0]; gewählte Zeile grün, freigeschaltete weiß, sonst rot mit Alpha aus p+0x10.
// Rückgabe: y hinter der letzten Zeile (ST0).
// FUNCTION: STTA 0x52a280
float __cdecl level_select_list_draw_52a280(void* p1, void* surface) {
    string_draw_with_shadow_538780(surface, font_get_402d70(0), str(0x58b918), 0.0f, 0.0f, 1.0f, 0xffffffffu);
    float y = static_cast<float>(*font_get_402d70(0));
    for (int i = 0, s = 0x59647c; s < 0x597804; ++i, s += 0xc8) {
        y = static_cast<float>(*font_get_402d70(0)) + y;
        char buf[512];
        crt_sprintf(buf, str(0x58b908), re::global<const char*>(s), re::global<const char*>(s + 4));
        uint32_t color;
        if (i == at(table_58cd38_entry(0), 0x14)) {
            color = 0xff64ff64;
        } else if (table_500_find_by_key_5382c0(re::global<int>(s - 4))) {
            color = 0xffffffff;
        } else {
            const int v =
                static_cast<int>(static_cast<double>(at<float>(p1, 0x10)) * static_cast<double>(g_volume_scale));
            color = (static_cast<uint32_t>(static_cast<uint8_t>(v)) << 16) | 0xff003232;
        }
        string_draw_with_shadow_538780(surface, font_get_402d70(0), buf, 0.0f, y, 1.0f, color);
    }
    return static_cast<float>(*font_get_402d70(0)) + y;
}
RE_HOOK(0x52a280, level_select_list_draw_52a280, "81 ec 08 02 00 00 53 55 56 57 6a ff");

// Die drei folgenden Funktionen bilden das x87-Verhalten des Originals Befehl für Befehl nach (Zwischenwerte in
// Erweiterung).

// Effekt (Typ 4) an der Kameraposition (global_5b7f18 + 0x18), um die Kameramatrix verschoben; Argument an fn_52ea80.
// FUNCTION: STTA 0x52f180
__declspec(naked) int __cdecl effect_at_camera_type4_52f180(void*) {
    __asm {
        sub esp, 0xa0
        mov eax, 0x4f0090
        call eax
        add eax, 0x24
        push eax
        lea eax, [esp + 0x64]
        push eax
        mov eax, 0x53cb90
        call eax
        fld dword ptr [esp + 0x88]
        fmul dword ptr ds:[0x55c980]
        fld dword ptr [esp + 0x8c]
        fmul dword ptr ds:[0x55c980]
        mov dword ptr [esp + 0x14], 0x4
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0xc1200000
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x90]
        fmul dword ptr ds:[0x55c980]
        mov dword ptr [esp + 0x4c], 0x44fa0000
        mov dword ptr [esp + 0x54], 0xc8
        mov dword ptr [esp + 0x50], 0x3d4ccccd
        mov dword ptr [esp + 0x3c], 0x42200000
        fstp dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x40], 0x42200000
        mov dword ptr [esp + 0x44], 0x41a00000
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x8]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x8]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0xc]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0xc]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x20]
        mov ecx, dword ptr [esp + 0x8]
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0xac]
        lea ecx, [esp + 0x14]
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        push ecx
        push edx
        mov dword ptr [esp + 0x28], eax
        mov eax, 0x52ea80
        call eax
        add esp, 0xb0
        ret
    }
}
RE_HOOK(0x52f180, effect_at_camera_type4_52f180, "81 ec a0 00 00 00 e8 05 0f fc ff");

// Wie 0x52f180 mit Typ 8 und anderen Werten (Konstante 0x55c4e4 statt 0x55c3ec).
// FUNCTION: STTA 0x52f2a0
__declspec(naked) int __cdecl effect_at_camera_type8_52f2a0(void*) {
    __asm {
        sub esp, 0xa0
        mov eax, 0x4f0090
        call eax
        add eax, 0x24
        push eax
        lea eax, [esp + 0x64]
        push eax
        mov eax, 0x53cb90
        call eax
        fld dword ptr [esp + 0x88]
        fmul dword ptr ds:[0x55c980]
        fld dword ptr [esp + 0x8c]
        fmul dword ptr ds:[0x55c980]
        mov dword ptr [esp + 0x14], 0x8
        mov dword ptr [esp + 0x30], 0x40a00000
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0xc0a00000
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x90]
        fmul dword ptr ds:[0x55c980]
        mov dword ptr [esp + 0x4c], 0x453b8000
        mov dword ptr [esp + 0x54], 0x32
        mov dword ptr [esp + 0x50], 0x3d4ccccd
        mov dword ptr [esp + 0x3c], 0x42200000
        fstp dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x40], 0x42200000
        mov dword ptr [esp + 0x44], 0x41f00000
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c4e4]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x8]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x8]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0xc]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0xc]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x20]
        mov ecx, dword ptr [esp + 0x8]
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0xac]
        lea ecx, [esp + 0x14]
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        push ecx
        push edx
        mov dword ptr [esp + 0x28], eax
        mov eax, 0x52ea80
        call eax
        add esp, 0xb0
        ret
    }
}
RE_HOOK(0x52f2a0, effect_at_camera_type8_52f2a0, "81 ec a0 00 00 00 e8 e5 0d fc ff");

// Position = Kameraposition + Kameramatrix * (p+0x2c, p+0x30, skaliert mit 0x55c984), in p+4..+0xc, dann fn_52ea80.
// FUNCTION: STTA 0x52f3c0
__declspec(naked) int __cdecl effect_at_camera_offset_52f3c0(void*, void*) {
    __asm {
        sub esp, 0x64
        push esi
        mov eax, 0x4f0090
        call eax
        add eax, 0x24
        push eax
        lea eax, [esp + 0x2c]
        push eax
        mov eax, 0x53cb90
        call eax
        fld dword ptr [esp + 0x40]
        fchs
        fld dword ptr [esp + 0x44]
        mov esi, dword ptr [esp + 0x78]
        fchs
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x48]
        fchs
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x2c]
        fmul dword ptr ds:[0x55c984]
        fld st(0)
        fmul dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0xc]
        fld st(0)
        fmul dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x30]
        fmul dword ptr ds:[0x55c984]
        fst dword ptr [esp + 0x78]
        fmulp st(1), st
        fld dword ptr [esp + 0x78]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x78]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0xc]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0xc]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0xc]
        lea ecx, [esi + 0x4]
        fadd dword ptr [eax + 0x20]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [ecx], edx
        push esi
        fstp dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x78]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov eax, 0x52ea80
        call eax
        add esp, 0x10
        pop esi
        add esp, 0x64
        ret
    }
}
RE_HOOK(0x52f3c0, effect_at_camera_offset_52f3c0, "83 ec 64 56 e8 c7 0c fc ff");

// ---- Welle 15, Paket 8

namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const string_draw_minus_width_538730 =
    re::orig<int __cdecl(uint8_t*, int, const char*, float, float, float, uint32_t)>(0x538730);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const file_exists = re::orig<int __cdecl(const char*)>(0x4037f0);
auto* const ini_uuid_check_4af3b0 = re::orig<int __cdecl(int)>(0x4af3b0);
auto* const fn_4af440 = re::orig<uint8_t* __cdecl(const char*)>(0x4af440);  // Zug aus der Datei laden, 0 bei Fehler
auto* const crt_snprintf_54dcfe =
    re::orig<int __cdecl(char*, int, const char*, ...)>(0x54dcfe);  // Ziel, Größe, Format, ...
auto* const table_596478_entry_by_name_4f03e0 = re::orig<void* __cdecl(const char*)>(0x4f03e0);
auto* const input_dispatch_843_4069c0 =
    re::orig<int __cdecl(void*, const char*, int, uint32_t, int, int, int)>(0x4069c0);
auto* const obj_free_with_slots_4aee70 = re::orig<int __cdecl(void*)>(0x4aee70);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const global_5b7e94_get = re::orig<uint8_t* __cdecl()>(0x4f0000);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
const float& g_float_55c3f0 = re::global<const float>(0x55c3f0);

// x87 wie im Original: Zwischenwerte in Erweiterung, abgeschnitten mit dem Original-__ftol (0x54dd50)
__declspec(naked) int __cdecl ftol_52(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
__declspec(naked) int __cdecl ftol_add_52(float, float) {  // a + b
    __asm {
        fld dword ptr [esp + 4]
        fadd dword ptr [esp + 8]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
__declspec(naked) int __cdecl ftol_iadd2_52(int, float, float) {  // v + a + b
    __asm {
        fild dword ptr [esp + 4]
        fadd dword ptr [esp + 8]
        fadd dword ptr [esp + 0xc]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
float x87_int_sub_52(int v, float c) {  // v - c
    float r;
    __asm {
        fild dword ptr [v]
        fsub c
        fstp r
    }
    return r;
}
float x87_int_add_52(int v, float c) {  // v + c
    float r;
    __asm {
        fild dword ptr [v]
        fadd c
        fstp r
    }
    return r;
}
float x87_sub_mul_52(float a, float t, float c) {  // a - t * c
    float r;
    __asm {
        fld t
        fmul c
        fsubr a
        fstp r
    }
    return r;
}
}  // namespace

// Für jeden Eintrag der Liste +0x7c mit Zuordnung (Objekt +8 +0x64, +0x9c nicht -1): Grenze (+8 des Eintrags aus
// 0x52b580 zu *p +0xa8) und die aktuelle Zahl (0x5220a0 auf *p +0x18) an der Position des Objekts (+0x28/+0x2c
// ganzzahlig, +0x40/+0x30 bzw. +0x44/+0x34, plus target +0x20/+0x24) mit Format 0x5610d4 zeichnen, die Zahl grün bis
// zur Grenze, sonst rot, eine Zeile tiefer. x87 wie im Original. Rückgabe wie EAX: 0.
// FUNCTION: STTA 0x523830
int __cdecl slot_counts_draw_523830(uint8_t* target, uint8_t* p) {
    int* const font = reinterpret_cast<int*>(global_5b1910_get());
    void* const list = at<void*>(p, 0x7c);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        uint8_t* const s = at<uint8_t*>(n, 8);
        uint8_t* const o = at<uint8_t*>(s, 0x64);
        const int id = at(o, 0x9c);
        if (id == -1) continue;
        uint8_t* const ent = static_cast<uint8_t*>(entry1c_if_state1_52b580(at<uint8_t*>(p, 0) + 0xa8, id));
        const int x1 =
            ftol_iadd2_52(at(s, 0x28), at<float>(s, 0x40), at<float>(s, 0x30)) + ftol_52(at<float>(target, 0x20));
        const int y1 = ftol_add_52(at<float>(s, 0x44), at<float>(s, 0x34)) + ftol_52(at<float>(target, 0x24));
        const char* t1 = va_format(reinterpret_cast<const char*>(0x5610d4), at(ent, 8));
        string_draw_minus_width_538730(target, reinterpret_cast<int>(font), t1, x87_int_sub_52(x1, g_float_one),
                                       x87_int_add_52(y1, g_float_one), 1.0f, 0xffffffff);
        const int x2 =
            ftol_iadd2_52(at(s, 0x28), at<float>(s, 0x40), at<float>(s, 0x30)) + ftol_52(at<float>(target, 0x20));
        int y2 = ftol_iadd2_52(at(s, 0x2c), at<float>(s, 0x44), at<float>(s, 0x34));
        y2 += ftol_52(at<float>(target, 0x24));
        y2 -= *font;
        const int cnt = count_matching_88_all_5220a0(at<uint8_t*>(at<uint8_t*>(p, 0), 0x18), at(o, 0x9c));
        const uint32_t color = cnt <= at(ent, 8) ? 0xff00ff00u : 0xffff0000u;
        const char* t2 = va_format(reinterpret_cast<const char*>(0x5610d4), cnt);
        string_draw_minus_width_538730(target, reinterpret_cast<int>(font), t2, x87_int_sub_52(x2, g_float_one),
                                       x87_int_sub_52(y2, g_float_one), 1.0f, color);
    }
    return 0;
}
RE_HOOK(0x523830, slot_counts_draw_523830, "83 ec 14 53 55 e8 66 f5 ed ff");

// Die elf Zugdateien der Tabelle 0x58b66c (Listeneinträge 0x99 bis 0xa3 in der Liste +0x18) eintragen: gültige Datei
// (file_exists, 0x4af3b0, 0x4af440) gibt Name (+0x10) nach +0x2c (je 0x40 Byte) und Text 0x42e mit +0x50, +0x90 und dem
// Wert +8 des Eintrags zu +0xd8 nach +0x2ec (je 0x200 Byte), Farbe 0xffcfe1ff; sonst leer (+0x24 == 0, Eintrag
// abgeschaltet) bzw. Texte 0x42c/0x42d, Farbe 0xffcf7d9b. +0x20 und +0x28 werden -1. Rückgabe wie EAX: 11.
// Die zusätzlichen Argumente der Formatierungen sind Stapelreste des Originals und werden mitgegeben.
// FUNCTION: STTA 0x5264f0
int __cdecl platoon_files_list_5264f0(uint8_t* p) {
    at(p, 0x20) = -1;
    at(p, 0x28) = -1;
    const char* const* names = reinterpret_cast<const char* const*>(0x58b66c);
    char* text = reinterpret_cast<char*>(p + 0x2c);
    char* desc = reinterpret_cast<char*>(p + 0x2ec);
    const char* const empty = reinterpret_cast<const char*>(0x5b188c);
    for (int id = 0x99; id < 0x99 + 0xb; ++id, ++names, text += 0x40, desc += 0x200) {
        const char* const name = *names;
        uint8_t* obj = nullptr;
        if (file_exists(name) == 1 && ini_uuid_check_4af3b0(reinterpret_cast<int>(name)) == 1) obj = fn_4af440(name);
        if (obj) {
            crt_snprintf_54dcfe(text, 0x40, reinterpret_cast<const char*>(obj + 0x10));
            const int v = at(table_596478_entry_by_name_4f03e0(reinterpret_cast<const char*>(obj + 0xd8)), 8);
            const char* fmt = locale_get_string(0x42e);
            crt_snprintf_54dcfe(desc, 0x200, fmt, obj + 0x50, obj + 0x90, v);
            const int font = global_5b1910_get();
            input_dispatch_843_4069c0(list_find_obj_by_10_405530(at<void*>(p, 0x18), id), text, font, 0xffcfe1ffu, 0, 0,
                                      0);
            obj_free_with_slots_4aee70(obj);
        } else {
            if (!at(p, 0x24)) {
                void* o = list_find_obj_by_10_405530(at<void*>(p, 0x18), id);
                obj_set_flag4_4056e0(o, 0);
                crt_snprintf_54dcfe(text, 0x40, empty, o, 0);
                crt_snprintf_54dcfe(desc, 0x200, empty, text, 0x40, empty, o, 0);
            } else {
                const char* s1 = locale_get_string(0x42c);
                crt_snprintf_54dcfe(text, 0x40, s1, 0x42c);
                const char* s2 = locale_get_string(0x42d);
                crt_snprintf_54dcfe(desc, 0x200, s2, 0x42d, text, 0x40, s1, 0x42c);
            }
            const int font = global_5b1910_get();
            input_dispatch_843_4069c0(list_find_obj_by_10_405530(at<void*>(p, 0x18), id), text, font, 0xffcf7d9bu, 0, 0,
                                      0);
        }
    }
    return 0xb;
}
RE_HOOK(0x5264f0, platoon_files_list_5264f0, "83 ec 08 53 55 56 8b 74 24 18");

// Effekt (Typ 2) an der Kameraposition (global_5b7f18 + 0x18), um die Kameramatrix (Zeile 3 mal 0x55c3ac, z + 0x55c344)
// verschoben; vorher einmalig Sound 0x322 in +0x4874 des Objekts p +0x2c +8. Argument an 0x52ea80, Lage des Stapels wie
// im Original (0x52ea80 bekommt einen Zeiger in den Rahmen). x87 Befehl für Befehl wie im Original. Rückgabe von
// 0x52ea80.
// FUNCTION: STTA 0x52eef0
__declspec(naked) int __cdecl effect_at_camera_type2_52eef0(void*) {
    __asm {
        sub esp, 0xa0
        push esi
        push edi
        mov edi, dword ptr [esp + 0xac]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        cmp dword ptr [esi + 0x4874], -1
        jnz type2_sound_ok
        push 0x322
        mov eax, 0x4f4c30
        call eax
        add esp, 0x4
        mov dword ptr [esi + 0x4874], eax
    type2_sound_ok:
        mov eax, 0x4f0090
        call eax
        add eax, 0x24
        lea ecx, [esp + 0x68]
        push eax
        push ecx
        mov eax, 0x53cb90
        call eax
        fld dword ptr [esp + 0x90]
        fmul dword ptr ds:[0x55c3ac]
        fld dword ptr [esp + 0x94]
        fmul dword ptr ds:[0x55c3ac]
        mov dword ptr [esp + 0x1c], 0x2
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0xc1c80000
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x98]
        fmul dword ptr ds:[0x55c3ac]
        mov dword ptr [esp + 0x54], 0x44fa0000
        mov dword ptr [esp + 0x5c], 0x1f4
        mov dword ptr [esp + 0x58], 0x3d4ccccd
        mov dword ptr [esp + 0x44], 0x41f00000
        fstp dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x48], 0x41f00000
        mov dword ptr [esp + 0x4c], 0x41200000
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c344]
        fstp dword ptr [esp + 0x18]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x14]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x4f0090
        call eax
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x20]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x20], edx
        lea edx, [esp + 0x1c]
        fstp dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x18]
        push edx
        push edi
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        mov eax, 0x52ea80
        call eax
        add esp, 0x10
        pop edi
        pop esi
        add esp, 0xa0
        ret
    }
}
RE_HOOK(0x52eef0, effect_at_camera_type2_52eef0, "81 ec a0 00 00 00 56 57");

// Ausblenden: +0x4860 zählt die Zeit hoch, +0x485c fällt um Zeit * 0x55c3ec. Mit Objekt +0x4858: Felder setzen (+0x1c =
// -Höhe aus global_5b7e94 +0x54 +8 +0x10, Größe 100, +0x2c = 10), vier Farben (200, 200, 200, Alpha = +0x485c) und bei
// Alpha <= 0 (oder NaN) das Objekt löschen. Solange +0x4860 unter 0x55c3f0 liegt (NaN eingeschlossen) neuer Effekt über
// 0x52eef0 (dessen Rückgabe); sonst Sound +0x4874 stoppen (-> -2) und +0x47f8 = 0x1619. Rückgabe sonst wie EAX:
// Ergebnis von sample_stop_4f4c70 bzw. -1.
// FUNCTION: STTA 0x52f030
int __cdecl effect_fade_update_52f030(void* p1, uint8_t* p2) {
    at<float>(p2, 0x4860) = frame_seconds_get() + at<float>(p2, 0x4860);
    const float t = frame_seconds_get();
    at<float>(p2, 0x485c) = x87_sub_mul_52(at<float>(p2, 0x485c), t, g_float_55c3ec);
    if (at<uint8_t*>(p2, 0x4858)) {
        at(at<uint8_t*>(p2, 0x4858), 0x14) = 0;
        at(at<uint8_t*>(p2, 0x4858), 0x18) = 0;
        uint8_t* const g = global_5b7e94_get();
        at<float>(at<uint8_t*>(p2, 0x4858), 0x1c) = -at<float>(at<uint8_t*>(at<uint8_t*>(g, 0x54), 8), 0x10);
        at<uint32_t>(at<uint8_t*>(p2, 0x4858), 0x40) = 0x42c80000;
        at<uint32_t>(at<uint8_t*>(p2, 0x4858), 0x44) = 0x42c80000;
        at(at<uint8_t*>(p2, 0x4858), 0x20) = 0;
        at<uint32_t>(at<uint8_t*>(p2, 0x4858), 0x2c) = 0x41200000;
        for (int i = 0; i < 0x10; i += 4) {
            at<uint8_t>(at<uint8_t*>(p2, 0x4858), 0x48 + i) = 200;
            at<uint8_t>(at<uint8_t*>(p2, 0x4858), 0x49 + i) = 200;
            at<uint8_t>(at<uint8_t*>(p2, 0x4858), 0x4a + i) = 200;
            const int a = ftol_52(at<float>(p2, 0x485c));
            at<uint8_t>(at<uint8_t*>(p2, 0x4858), 0x4b + i) = static_cast<uint8_t>(a);
        }
        if (!(at<float>(p2, 0x485c) > g_volume_min)) {
            list_delete_safe(at<void*>(p2, 0x4858));
            at(p2, 0x4858) = 0;
        }
    }
    if (!(at<float>(p2, 0x4860) >= g_float_55c3f0)) return effect_at_camera_type2_52eef0(p1);
    int r = at(p2, 0x4874);
    if (r != -1) {
        r = sample_stop_4f4c70(r);
        at(p2, 0x4874) = -2;
    }
    at(p2, 0x47f8) = 0x1619;
    return r;
}
RE_HOOK(0x52f030, effect_fade_update_52f030, "55 56 8b 74 24 10 e8 c5 4e 00 00");

// ---- Welle 16, Paket 7

namespace {
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, void*, float, float, uint32_t)>(0x53b030);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x5387f0);
}  // namespace

// Tonseite der Optionen: Tabelle 0x560990 senden (0x52c2a0), Hintergrund (0x53b030, Versatz a3+8 +0x1c/+0x20) und
// Eingabeelemente zeichnen, dann mit Schatten (Größe 1.5, Farbe 0xffcfe1ff) die Texte 0x1ed, 0x1ef, 0x1ee an den
// Rechtecken 1, 2, 3 der Liste und mittig an den Rechtecken 10 bis 15 "SFX Volume", "Music Volume", "Dialogue Volume"
// mit den Werten der Optionen +0x2c, +0x30, +0x34 (0x528680). Gibt 1 zurück.
// FUNCTION: STTA 0x52bf70
int __cdecl options_sound_draw_52bf70(uint8_t* view, uint8_t* a2, uint8_t* a3) {
    uint8_t* const s = at<uint8_t*>(a3, 8);
    uint8_t* const g = reinterpret_cast<uint8_t*>(global_5b7ff8_get());
    send_35fff_table560990_0_52c2a0(view, a2);
    const int list = at(at<uint8_t*>(g, 0xc), 0);
    list58_call_53a780_53b030(view, reinterpret_cast<void*>(list), at<float>(s, 0x1c), at<float>(s, 0x20), 0x40000000);
    input_dispatch_833_all_4054b0(view, at<void*>(at<uint8_t*>(g, 0x10), 0), reinterpret_cast<void*>(-1));
    static const int labels[3][2] = {{1, 0x1ed}, {2, 0x1ef}, {3, 0x1ee}};
    for (const auto& l : labels) {
        uint8_t* const e = reinterpret_cast<uint8_t*>(list_58_find_next_by_key_539f20(list, 0, l[0]));
        const float y = x87_int_add_52(at(e, 0x10), at<float>(s, 0x20));
        const float x = x87_int_add_52(at(e, 0xc), at<float>(s, 0x1c));
        string_draw_with_shadow_538780(view, reinterpret_cast<int*>(global_5b1910_get()), locale_get_string(l[1]), x, y,
                                       1.5f, 0xffcfe1ff);
    }
    static const uint32_t names[3] = {0x58ceb0, 0x58cea0, 0x58ce90};
    for (int i = 0; i < 3; ++i) {
        uint8_t* e = reinterpret_cast<uint8_t*>(list_58_find_next_by_key_539f20(list, 0, 10 + 2 * i));
        float y = x87_int_add_52(at(e, 0x10), at<float>(s, 0x20));
        float x = x87_int_add_52(at(e, 0x14) / 2 + at(e, 0xc), at<float>(s, 0x1c));
        string_draw_minus_scaled_width_shadow_5387f0(view, reinterpret_cast<int*>(global_5b1910_get()),
                                                     reinterpret_cast<const char*>(static_cast<uintptr_t>(names[i])), x,
                                                     y, 1.5f, 0xffcfe1ff);
        e = reinterpret_cast<uint8_t*>(list_58_find_next_by_key_539f20(list, 0, 11 + 2 * i));
        y = x87_int_add_52(at(e, 0x10), at<float>(s, 0x20));
        x = x87_int_add_52(at(e, 0x14) / 2 + at(e, 0xc), at<float>(s, 0x1c));
        const char* const value = format_scaled_int_528680(at<float>(options_get(), 0x2c + 4 * i));
        string_draw_minus_scaled_width_shadow_5387f0(view, reinterpret_cast<int*>(global_5b1910_get()), value, x, y,
                                                     1.5f, 0xffcfe1ff);
    }
    // ABWEICHUNG (#4022): Zeile "UI Scale" unter den Lautstärken. Ein Klick wechselt den Faktor (Fenster, 2x bis 4x),
    // der Wechsel läuft im nächsten input_poll (re::ui_scale_cycle), die Zeile hat kein eigenes Listenelement.
    {
        auto rect = [&](int key, float* r) {
            uint8_t* const e = reinterpret_cast<uint8_t*>(list_58_find_next_by_key_539f20(list, 0, key));
            r[0] = x87_int_add_52(at(e, 0xc), at<float>(s, 0x1c));
            r[1] = x87_int_add_52(at(e, 0x10), at<float>(s, 0x20));
            r[2] = static_cast<float>(at(e, 0x14));
            r[3] = static_cast<float>(at(e, 0x18));
        };
        float a[4], b[4], c[4];
        rect(12, a);
        rect(14, b);
        rect(15, c);
        const float y = b[1] + (b[1] - a[1]) + 18.0f;  // unter dem Rahmen des Menüs
        const float x0 = b[0], x1 = c[0] + c[2];
        char label[48];
        re::ui_scale_label(label, sizeof label);
        string_draw_minus_scaled_width_shadow_5387f0(view, reinterpret_cast<int*>(global_5b1910_get()), label,
                                                     (x0 + x1) * 0.5f, y, 1.5f, 0xffcfe1ff);
        int mx, my, aw, ah;
        bool pressed;
        if (re::input_mouse_state(&mx, &my, &pressed, &aw, &ah) && pressed && mx >= x0 && mx < x1 && my >= y - 8 &&
            my < y + 8)  // Text ist auf y zentriert
            re::ui_scale_cycle();
    }
    return 1;
}
RE_HOOK(0x52bf70, options_sound_draw_52bf70, "53 55 56 57 8b 7c 24 1c");

// ---- Paket w17_6
namespace {
auto* const clear_358_5219f0 = re::orig<int __cdecl(void*)>(0x5219f0);
auto* const best_slot_range_4b06f0 = re::orig<int __cdecl(void*, int, int)>(0x4b06f0);
auto* const find_free_slot_table164_4b0190 = re::orig<int __cdecl(void*)>(0x4b0190);
auto* const swap_slots_164_4b08a0 = re::orig<void* __cdecl(void*, int, int)>(0x4b08a0);
auto* const find_free_slot_36_4b0050 = re::orig<int __cdecl(void*, int)>(0x4b0050);
auto* const best_slot_range_to39_4b0760 = re::orig<int __cdecl(void*, int, int)>(0x4b0760);
auto* const array164_get_4b0650 = re::orig<uint8_t* __cdecl(void*, int)>(0x4b0650);
auto* const find_slot_table88_4b1330 = re::orig<int __cdecl(void*, const int*)>(0x4b1330);
auto* const first_free_slot_23c_4b01e0 = re::orig<int __cdecl(void*, int)>(0x4b01e0);
auto* const counter_inc_limited_5219c0 = re::orig<int __cdecl(int*, int, int)>(0x5219c0);
auto* const table_592488_entry = re::orig<uint8_t* __cdecl(int)>(0x4b0040);
auto* const array164_clear_flag2_521ab0 = re::orig<int __cdecl(void*)>(0x521ab0);
auto* const slot_index_with_unset_90_94_4b00a0 = re::orig<int __cdecl(void*)>(0x4b00a0);
auto* const slot_try_assign_row_4b00e0 = re::orig<int __cdecl(void*, int, int)>(0x4b00e0);
auto* const slot_with_4c_set_50_unset_4b19a0 = re::orig<uint8_t* __cdecl(void*)>(0x4b19a0);
auto* const unit_reset_fields50_4c_notify_4b13c0 = re::orig<int __cdecl(void*, void*)>(0x4b13c0);
auto* const slots_swap_best_count6_all_4b0850 = re::orig<int __cdecl(void*)>(0x4b0850);
auto* const renderer_call_104 = re::orig<int __cdecl()>(0x5284e0);

int to_int_w17(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
}  // namespace

// Automatische Trupp-Auswahl (Zustand p: p[0] = Basis, Trupp sq = Basis+0x18, Tabelle der Einheitentypen Basis+0xa8,
// Vorgaben p[0x364]): erst die Zahl belegter Plätze auf Vorgabe +0x90 bringen (tauschen über 0x4b08a0), dann je Typ
// (0xd6) überzählige Zuweisungen +0x88 lösen, Pflicht-Spezialisten (global_5b7b3c Flag 0x10, Fallback-Platz +0x94)
// setzen, Typen mit Flag 0x20 in +0x90/+0x94 und mit Flag 8 über 0x4b00e0 verteilen; Fehler über bt_fatal
// ([AUTOSELECT]). Rückgabe: Ergebnis von 0x4b0850.
// FUNCTION: STTA 0x521ae0
int __cdecl autoselect_squad_521ae0(int* p) {
    uint8_t* const cfg = reinterpret_cast<uint8_t*>(p[0x364]);
    uint8_t* const base = reinterpret_cast<uint8_t*>(p[0]);
    void* const sq = at<void*>(base, 0x18);
    uint8_t* const tbl = base + 0xa8;
    const int sqi = to_int_w17(sq);
    int counters[0xd6];
    clear_358_5219f0(counters);
    if (count_used_table1f4_4b0590(sq) > at(cfg, 0x90)) {
        do {
            const int a = best_slot_range_4b06f0(sq, 0x24, 0x12);
            const int b = find_free_slot_table164_4b0190(sq);
            swap_slots_164_4b08a0(sq, a, b);
        } while (count_used_table1f4_4b0590(sq) > at(cfg, 0x90));
    }
    int used = count_used_table1f4_4b0590(sq);
    if (at(cfg, 0x90) > used) {
        do {
            const int a = find_free_slot_36_4b0050(sq, 1);
            const int b = best_slot_range_to39_4b0760(sq, 0, 0x24);
            if (b == -1) break;
            swap_slots_164_4b08a0(sq, a, b);
            used = count_used_table1f4_4b0590(sq);
        } while (at(cfg, 0x90) > used);
    }
    for (int t = 0; t < 0xd6; ++t) {
        uint8_t* const e = static_cast<uint8_t*>(entry1c_if_state1_52b580(tbl, t));
        if (!e || count_matching_88_all_5220a0(static_cast<uint8_t*>(sq), t) <= at(e, 8)) continue;
        do {
            for (int k = 0; k < 0x12; ++k) {
                uint8_t* const u = array164_get_4b0650(sq, k + 0x24);
                if (!u) continue;
                const int s = find_slot_table88_4b1330(u, reinterpret_cast<const int*>(global_5b7b3c_get() + t * 0x9c));
                if (s != -1) {
                    if (t == 0xcb) unit_apply_type_rows_4b0420(u);
                    at(u, 0x88 + s * 4) = -1;
                    break;
                }
            }
        } while (count_matching_88_all_5220a0(static_cast<uint8_t*>(sq), t) > at(e, 8));
    }
    for (int i = 0; i < 0xd6; ++i) {
        if (entry1c_field_c_521a60(sqi, tbl, i) != 1) continue;
        if (!(global_5b7b3c_get()[i * 0x9c + 0x94] & 0x10)) continue;
        if (entry_count_reached_5292c0(tbl, sqi, i) != 0) continue;
        do {
            if (at(cfg, 0x94) == 0) bt_fatal(str(0x58b388));
            int s = first_free_slot_23c_4b01e0(sq, at(cfg, 0x94));
            bool assign = true;
            if (s != -1) {
                swap_slots_164_4b08a0(sq, s, best_slot_range_to39_4b0760(sq, 0, 0x24));
            } else {
                s = best_slot_range_to39_4b0760(sq, 0x36, 3);
                uint8_t* const u = array164_get_4b0650(sq, s);
                int row = last_not_minus1_of3_at48_4aea90(to_int_w17(u));
                if (table_592488_field4_of_84_4aeab0(u) == 1) --row;
                if (at(tbl, row * 0x1c + 0xc) == 1 &&
                    counter_inc_limited_5219c0(counters, row, at(tbl, row * 0x1c + 0x10)) == 0) {
                    at<uint32_t>(u, 0x44) |= 2;
                    assign = false;
                }
            }
            if (assign) {
                uint8_t* const u = array164_get_4b0650(sq, s);
                uint8_t* const te = table_592488_entry(at(u, 0x84));
                unit_slot_assign_4aeec0(sq, u, at(te, 4) == 1 ? i + 1 : i);
            }
        } while (entry_count_reached_5292c0(tbl, sqi, i) == 0);
    }
    array164_clear_flag2_521ab0(sq);
    for (int i = 0, off = 0; off < 0x8268; ++i, off += 0x9c) {
        if (entry1c_field_c_521a60(sqi, tbl, i) != 1) continue;
        if (!(global_5b7b3c_get()[off + 0x94] & 0x20)) continue;
        const int v = entry_pair_value_if_set_521a00(sq, i);
        if (entry_count_reached_5292c0(tbl, sqi, v) != 0) continue;
        do {
            const int s = slot_index_with_unset_90_94_4b00a0(sq);
            if (s != -1) {
                uint8_t* const u = array164_get_4b0650(sq, s);
                if (at(u, 0x90) == -1) {
                    at(u, 0x90) = v;
                } else {
                    at(u, 0x94) = v;
                }
            } else {
                uint8_t* const u = array164_get_4b0650(sq, best_slot_range_to39_4b0760(sq, 0x24, 0x12));
                if (at<uint8_t>(u, 0x44) & 2) {
                    bt_fatal(str(0x58b338));
                    break;
                }
                if (entry1c_field_c_521a60(sqi, tbl, at(u, 0x90)) == 0) {
                    if (at(u, 0x90) == 0xcb) unit_apply_type_rows_4b0420(u);
                    at(u, 0x90) = v;
                } else if (entry1c_field_c_521a60(sqi, tbl, at(u, 0x94)) == 0) {
                    if (at(u, 0x94) == 0xcb) unit_apply_type_rows_4b0420(u);
                    at(u, 0x94) = v;
                }
                if (at(u, 0x90) == v && at(u, 0x94) == v) at<uint32_t>(u, 0x44) |= 2;
            }
        } while (entry_count_reached_5292c0(tbl, sqi, v) == 0);
    }
    array164_clear_flag2_521ab0(sq);
    for (int i = 0, off = 0; off < 0x8268; ++i, off += 0x9c) {
        int pass = 0;
        if (entry1c_field_c_521a60(sqi, tbl, i) != 1) continue;
        if (!(global_5b7b3c_get()[off + 0x94] & 8)) continue;
        const int v = entry_pair_value_if_set_521a00(sq, i);
        if (entry_count_reached_5292c0(tbl, sqi, v) != 0) continue;
        do {
            const int s = slot_try_assign_row_4b00e0(sq, v, pass);
            if (s != -1) {
                at<uint32_t>(array164_get_4b0650(sq, s), 0x44) |= 2;
            } else if (pass == 0) {
                pass = 1;
            } else {
                uint8_t* const u = slot_with_4c_set_50_unset_4b19a0(sq);
                if (!u) {
                    bt_fatal(str(0x58b2e8), i, v);
                    break;
                }
                unit_reset_fields50_4c_notify_4b13c0(sq, u);
                at<uint32_t>(u, 0x44) &= ~2u;
                pass = 0;
            }
        } while (entry_count_reached_5292c0(tbl, sqi, v) == 0);
    }
    array164_clear_flag2_521ab0(sq);
    return slots_swap_best_count6_all_4b0850(sq);
}
RE_HOOK(0x521ae0, autoselect_squad_521ae0, "81 ec 68 03 00 00");

// Video-Optionen aufbauen (Menü p, Liste p+0x18): Einträge 0xa8..0xb2 leeren und ausblenden; die Anzeigemodi
// (renderer_table()+0x100) ab 640 x 480 mit der Farbtiefe p+0x70 ab Index p+0x1c als "%d x %d" in 0xa8.. eintragen
// (aktueller Modus p+0x68/+0x6c rot), Kennung je Zeile nach p+0x7c/+0x80 (Abstand 0x14); Pfeile 0xb3/0xb4, Farbtiefe
// 0xb9/0xba, Texturtiefe 0xb7/0xb8, Regler (0x528500 / 0x528570) und Schalter 0xc1/0xc2, dann options_apply(p+0x2c).
// FUNCTION: STTA 0x527f60
void __cdecl options_video_menu_init_527f60(uint8_t* p) {
    const int first = at(p, 0x1c);
    auto find = [p](int id) { return list_find_obj_by_10_405530(at<void*>(p, 0x18), id); };
    for (int id = 0xa8; id - 0xa8 < 0xb; ++id) {
        const int font = global_5b1910_get();
        input_dispatch_843_4069c0(find(id), str(0x5b188c), font, 0xffcfe1ffu, 0, 0, 0);
        obj_set_flag4_4056e0(find(id), 0);
    }
    int res[16] = {};
    auto mode_at = [&res](int idx) {
        uint8_t* const table = renderer_table();
        void* const dev = display_get();
        return at<uint32_t*(__cdecl*)(void*, int, int*, int)>(table, 0x100)(dev, idx, res, 0);
    };
    int n = 0;
    int m = 0;
    uint32_t* mode = mode_at(m);
    if (mode) {
        int off = 0;
        while (n < first + 0xb) {
            if (mode[0] >= 0x280 && mode[1] >= 0x1e0 && mode[2] == at<uint32_t>(p, 0x70)) {
                if (n >= first) {
                    const int row = off - first * 0x14;
                    at(p, row + 0x7c) = res[0];
                    at(p, row + 0x80) = res[1];
                    const uint32_t color = (mode[0] == at<uint32_t>(p, 0x68) && mode[1] == at<uint32_t>(p, 0x6c))
                                               ? 0xffff0000u
                                               : 0xffcfe1ffu;
                    const int id = n - first + 0xa8;
                    const int font = global_5b1910_get();
                    const char* const text = va_format(str(0x58b788), mode[0], mode[1]);
                    input_dispatch_843_4069c0(find(id), text, font, color, 0, 0, 0);
                    obj_set_flag4_4056e0(find(id), 1);
                }
                ++n;
                off += 0x14;
            }
            ++m;
            mode = mode_at(m);
            if (!mode) break;
        }
    }
    obj_set_flag4_4056e0(find(0xb3), 0);
    obj_set_flag4_4056e0(find(0xb4), 0);
    if (at(p, 0x1c) > 0) obj_set_flag4_4056e0(find(0xb3), 1);
    if (mode) obj_set_flag4_4056e0(find(0xb4), 1);
    obj_set_flag4_4056e0(find(0xb9), 0);
    obj_set_flag4_4056e0(find(0xba), 0);
    if (display_mode_has_32_528460(0) == 1) obj_set_flag4_4056e0(find(at(p, 0x70) == 0x10 ? 0xba : 0xb9), 1);
    obj_set_flag4_4056e0(find(0xb7), 0);
    obj_set_flag4_4056e0(find(0xb8), 0);
    if (renderer_call_104() == 1) obj_set_flag4_4056e0(find(at(p, 0x74) == 0x10 ? 0xb8 : 0xb7), 1);
    auto level = [&](int field, int lo, int hi) {
        void* const b = find(hi);
        void* const a = find(lo);
        set_flags4_by_level_528500(reinterpret_cast<int*>(p + field), a, b);
    };
    auto scaled = [&](int field, int lo, int hi) {
        void* const b = find(hi);
        void* const a = find(lo);
        set_flags4_by_scaled_value_528570(reinterpret_cast<float*>(p + field), a, b);
    };
    level(0x3c, 0xb5, 0xb6);
    level(0x40, 0xbb, 0xbc);
    level(0x44, 0xbd, 0xbe);
    level(0x48, 0xbf, 0xc0);
    obj_set_flag4_4056e0(find(0xc1), 0);
    obj_set_flag4_4056e0(find(0xc2), 0);
    obj_set_flag4_4056e0(find(at(p, 0x50) == 0 ? 0xc2 : 0xc1), 1);
    level(0x4c, 0xc3, 0xc4);
    scaled(0x58, 0xc5, 0xc6);
    scaled(0x5c, 0xc7, 0xc8);
    scaled(0x60, 0xc9, 0xca);
    sub_402fe0(p + 0x2c);
}
RE_HOOK(0x527f60, options_video_menu_init_527f60, "83 ec 24 53 55 56 8b 74 24 34");

// Wetter-Partikel (Zustand st = (p+0x2c) -> +8, Beschreibung d): Zahl d+0x40 (höchstens 500) nach st+0x38; je freiem
// Platz (Flag 0x400 in +0x40, Schritt 0x24 ab st) ein Sprite um d+4 mit Zufallsversatz (d+0x28..+0x30, rand * 0x55c4ac)
// und Größe (rand * 2 * 0x55c4ac + 1) * d+0x3c: Art 2 Regen (st+4, Farbe 50/50/50/0, Neigung aus der Kameramatrix,
// vorher Objekt st+0x4858 einstellen), 4 Schnee (st+8, 100/100/100/0), 8 Asche (st+0xc, 50/50/50/100) über 0x538f00;
// Zeit +0x54, Dauer +0x58, Richtung d+0x1c, Flags d[0] | 0x400. Schleife nur weiter, solange der gefundene Platz > 0
// ist. Bei fehlgeschlagenem Sprite Logzeile und Ende. x87 Befehl für Befehl wie im Original, Rückgabe wie EAX.
// FUNCTION: STTA 0x52ea80
__declspec(naked) int __cdecl weather_particles_spawn_52ea80(void* /*p*/, const void* /*d*/) {
    __asm {
        sub esp, 0x8c
        mov eax, dword ptr [esp + 0x90]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x2c]
        push edi
        mov edi, dword ptr [ecx + 0x8]
        mov eax, 0x533eb0  // frame_start_ms_get
        call eax
        mov ebp, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x28], 0x0
        fild qword ptr [esp + 0x24]
        mov eax, dword ptr [ebp + 0x40]
        cmp eax, 0x1f4
        fstp dword ptr [esp + 0x24]
        jge L52eac9
        mov ecx, eax
        mov dword ptr [esp + 0x1c], ecx
        jmp L52ead5
    L52eac9:
        mov dword ptr [esp + 0x1c], 0x1f4
        mov ecx, dword ptr [esp + 0x1c]
    L52ead5:
        mov dword ptr [edi + 0x38], ecx
    L52ead8:
        xor ebx, ebx
        test ecx, ecx
        jle L52eee4
        lea eax, [edi + 0x40]
    L52eae5:
        mov edx, dword ptr [eax]
        test dh, 0x4
        jz L52eafa
        inc ebx
        add eax, 0x24
        cmp ebx, ecx
        jge L52eee4
        jmp L52eae5
    L52eafa:
        test ebx, ebx
        jl L52eee4
        lea edx, [ebx + ebx*8]
        mov eax, dword ptr [edi + edx*4 + 0x40]
        lea esi, [edi + edx*4]
        test ah, 0x20
        jnz L52ee41
        lea eax, [ebp + 0x4]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x34], eax
        mov eax, 0x54e0bf  // crt_rand
        call eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr [ebp + 0x28]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr [ebp + 0x2c]
        fstp dword ptr [esp + 0x48]
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr [ebp + 0x30]
        fstp dword ptr [esp + 0x20]
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [ebp]
        fild dword ptr [esp + 0x10]
        sub eax, 0x2
        mov dword ptr [esp + 0x44], 0x3f800000
        fmul dword ptr ds:[0x55c4ac]
        fadd st(0), st(0)
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebp + 0x28]
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [ebp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [ebp + 0x3c]
        fst dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x10]
        jz L52ece9
        sub eax, 0x2
        jz L52ec7f
        sub eax, 0x4
        jnz L52ee41
             // Art 8: Asche
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x14]
        push 0xac8
        push 0x0
        push 0x3f800000
        push ecx
        mov ecx, dword ptr [edi + 0xc]
        lea eax, [esp + 0x3c]
        push edx
        push eax
        push ecx
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x538f00  // list_d0_add_entry_538f00
        call eax
        add esp, 0x20
        mov dword ptr [esi + 0x44], eax
        test eax, eax
        jz L52eea7
        xor eax, eax
    L52ec52:
        mov edx, dword ptr [esi + 0x44]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [eax + edx + 0x44], 0x32
        mov ecx, dword ptr [esi + 0x44]
        mov byte ptr [eax + ecx + 0x45], 0x32
        mov edx, dword ptr [esi + 0x44]
        mov byte ptr [eax + edx + 0x46], 0x32
        mov ecx, dword ptr [esi + 0x44]
        mov byte ptr [eax + ecx + 0x47], 0x64
        jl L52ec52
        jmp L52ee41
                   // Art 4: Schnee
    L52ec7f:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        lea edx, [esp + 0x4c]
        push 0x108a88
        push edx
        push 0x3f800000
        push eax
        mov eax, dword ptr [edi + 0x8]
        lea edx, [esp + 0x3c]
        push ecx
        push edx
        push eax
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x538f00
        call eax
        add esp, 0x20
        mov dword ptr [esi + 0x44], eax
        test eax, eax
        jz L52eebf
        xor eax, eax
    L52ecbc:
        mov ecx, dword ptr [esi + 0x44]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [eax + ecx + 0x44], 0x64
        mov edx, dword ptr [esi + 0x44]
        mov byte ptr [eax + edx + 0x45], 0x64
        mov ecx, dword ptr [esi + 0x44]
        mov byte ptr [eax + ecx + 0x46], 0x64
        mov edx, dword ptr [esi + 0x44]
        mov byte ptr [eax + edx + 0x47], 0x0
        jl L52ecbc
        jmp L52ee41
             // Art 2: Regen
    L52ece9:
        mov eax, dword ptr [edi + 0x4858]
        xor ecx, ecx
        cmp eax, ecx
        jz L52ed92
        mov dword ptr [eax + 0x14], ecx
        mov eax, dword ptr [edi + 0x4858]
        mov dword ptr [eax + 0x18], ecx
        mov eax, 0x4f0000  // global_5b7e94_get
        call eax
        mov ecx, dword ptr [eax + 0x54]
        mov eax, dword ptr [edi + 0x4858]
        xor ebp, ebp
        mov edx, dword ptr [ecx + 0x8]
        fld dword ptr [edx + 0x10]
        fchs
        fstp dword ptr [eax + 0x1c]
        mov ecx, dword ptr [edi + 0x4858]
        mov eax, 0x42c80000
        mov dword ptr [ecx + 0x40], eax
        mov edx, dword ptr [edi + 0x4858]
        mov dword ptr [edx + 0x44], eax
        mov eax, dword ptr [edi + 0x4858]
        mov dword ptr [eax + 0x20], ebp
        mov ecx, dword ptr [edi + 0x4858]
        mov dword ptr [ecx + 0x2c], 0x41200000
    L52ed4d:
        mov edx, dword ptr [edi + 0x4858]
        mov byte ptr [edx + ebp + 0x48], 0x46
        mov eax, dword ptr [edi + 0x4858]
        mov byte ptr [eax + ebp + 0x49], 0x46
        mov ecx, dword ptr [edi + 0x4858]
        mov byte ptr [ecx + ebp + 0x4a], 0x46
        fld dword ptr [edi + 0x485c]
        mov eax, 0x54dd50  // __ftol
        call eax
        mov edx, dword ptr [edi + 0x4858]
        add ebp, 0x4
        cmp ebp, 0x10
        mov byte ptr [edx + ebp + 0x47], al
        jl L52ed4d
        mov ebp, dword ptr [esp + 0xa4]
    L52ed92:
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c328]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x4f0090  // global_5b7f18_get
        call eax
        add eax, 0x24
        push eax
        lea eax, [esp + 0x60]
        push eax
        mov eax, 0x53cb90  // quat_to_matrix4_53cb90
        call eax
        fld dword ptr [esp + 0x8c]
        fcom dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L52edd0
        fmul dword ptr ds:[0x55c3a8]
    L52edd0:
        fmul qword ptr ds:[0x55c978]
        mov eax, dword ptr [edi + 0x4]
        push 0x108208
        push 0x0
        push 0x3f800000
        fsubr qword ptr ds:[0x55c970]
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        lea edx, [esp + 0x3c]
        fmul dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ecx
        push edx
        push eax
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x538f00
        call eax
        add esp, 0x20
        mov dword ptr [esi + 0x44], eax
        test eax, eax
        jz L52eed7
        xor eax, eax
    L52ee19:
        mov ecx, dword ptr [esi + 0x44]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [eax + ecx + 0x44], 0x32
        mov edx, dword ptr [esi + 0x44]
        mov byte ptr [eax + edx + 0x45], 0x32
        mov ecx, dword ptr [esi + 0x44]
        mov byte ptr [eax + ecx + 0x46], 0x32
        mov edx, dword ptr [esi + 0x44]
        mov byte ptr [eax + edx + 0x47], 0x0
        jl L52ee19
    L52ee41:
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x54], eax
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x20], eax
        lea edx, [ebx + ebx*8 + 0x12]
        fild dword ptr [esp + 0x20]
        lea ecx, [ebp + 0x1c]
        lea eax, [edi + edx*4]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr [ebp + 0x38]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [ebp + 0x38]
        fmul dword ptr ds:[0x55c308]
        faddp st(1), st(0)
        fstp dword ptr [esi + 0x58]
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [ebp]
        mov ecx, dword ptr [esi + 0x40]
        or dh, 0x4
        or ecx, edx
        test ebx, ebx
        mov dword ptr [esi + 0x40], ecx
        jle L52eee4
        mov ecx, dword ptr [esp + 0x1c]
        jmp L52ead8
    L52eea7:
        push 0x58d0d8
        mov eax, 0x531e00  // bt_log
        call eax
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L52eebf:
        push 0x58d0b8
        mov eax, 0x531e00
        call eax
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L52eed7:
        push 0x58d098
        mov eax, 0x531e00
        call eax
        add esp, 0x4
    L52eee4:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x52ea80, weather_particles_spawn_52ea80, "81 ec 8c 00 00 00");

// ---- Paket w18_4: große Funktionen aus 0x520000 bis 0x52ffff ----
namespace {
auto* const table_row_for_object_4b0ff0 = re::orig<int* __cdecl(void*)>(0x4b0ff0);
auto* const row_below_limit_4b1250 = re::orig<int __cdecl(void*)>(0x4b1250);
auto* const unit_type_entry = re::orig<int __cdecl(int)>(0x49b770);
auto* const pow_path_by_unit_type_49b850 = re::orig<char* __cdecl(int, const char*, const char*)>(0x49b850);
auto* const unit_type_flags_and_49b780 = re::orig<int __cdecl(int, int)>(0x49b780);
auto* const bit_table_entry_49b7d0 = re::orig<int __cdecl(uint32_t)>(0x49b7d0);
auto* const pow_path_numbered_49b7f0 = re::orig<char* __cdecl(int, uint32_t, const char*, const void*)>(0x49b7f0);
auto* const spw_attach_by_locator_541c60 =
    re::orig<int __cdecl(void*, void*, uint32_t, uint32_t, const char*, const char*)>(0x541c60);
auto* const spw_find_trace_by_name_or_minus1_540210 = re::orig<uint32_t __cdecl(void*, const char*)>(0x540210);
}  // namespace

// Ansicht des ausgewählten Objekts (input_dispatch 0x17) neu aufbauen: Einträge der Listen
// +0x8c/+0xa8/+0xb4/+0xc0/+0xc8 aus den passenden Datensätzen setzen, Schalter 0x7b..0x80/0x8e/0x8f über
// obj_set_flag4_4056e0, dann das Hires-Modell der Einheitenart ("hsetup") und ihre Waffe (Locator nach
// bit_table_entry_49b7d0) in +0xb84..+0xb8c laden. Fehler über bt_fatal. Rückgabe wie EAX.
// FUNCTION: STTA 0x523f00
int __cdecl unit_hires_view_setup_523f00(void* pv) {
    int* const p = static_cast<int*>(pv);
    auto basep = [p]() { return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(p[0])); };
    auto vp = [](int v) { return reinterpret_cast<void*>(static_cast<uintptr_t>(v)); };
    const int sel = input_dispatch(at<int>(vp(p[6]), 0x14), 0x17, 0, 0);
    if (sel == 0) return 0;
    uint8_t* const obj = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(sel));
    int arr[14];
    collect_matching_records_523ab0(at<int>(basep(), 0x18), sel, static_cast<uint8_t*>(vp(p[0x1a])), arr, 7, p[0xc]);
    if (at<int>(obj, 0x4c) != -1) {
        for (int i = 0; i < 7; ++i) {
            const int e = arr[i * 2];
            if (e != 0 && at<int>(vp(e), 0) == at<int>(obj, 0x4c))
                arr[i * 2] = reinterpret_cast<int>(global_5b7b3c_get()) + at<int>(obj, 0x48) * 0x9c;
        }
    }
    set_entry_states_524510(vp(at<int>(basep(), 0x1c)), arr, p[0x1d], p + 0x23, 7, 0, 0);
    int flag = p[0xd];
    int r = collect_matching_records_9_523ba0(basep() + 0xa8, vp(at<int>(basep(), 0x18)), obj, arr, 3, flag);
    set_entry_states_524510(vp(at<int>(basep(), 0x1c)), arr, p[0x1e], p + 0x2a, 3, 1, 0);
    {
        void* const o7c = list_find_obj_by_10_405530(vp(p[0x1c]), 0x7c);
        void* const o7b = list_find_obj_by_10_405530(vp(p[0x1c]), 0x7b);
        set_flags4_pair_523eb0(o7b, o7c, flag != 0, r);
    }
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x20]), 0x8e), 0);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x20]), 0x8f), 0);
    const int* const row = table_row_for_object_4b0ff0(obj);
    if (row[0] >= 1) obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x20]), 0x8e), 1);
    if (row[0] >= 2)
        obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x20]), 0x8f), 1);
    else
        at<int>(obj, 0x8c) = -1;
    flag = p[0xe];
    r = collect_entries_523cc0(basep() + 0xa8, static_cast<uint8_t*>(vp(at<int>(basep(), 0x18))), obj, arr, 3, flag);
    set_entry_states_524510(vp(at<int>(basep(), 0x1c)), arr, p[0x1f], p + 0x2d, 3, 1, 0);
    {
        void* const o7e = list_find_obj_by_10_405530(vp(p[0x1c]), 0x7e);
        void* const o7d = list_find_obj_by_10_405530(vp(p[0x1c]), 0x7d);
        set_flags4_pair_523eb0(o7d, o7e, flag != 0, r);
    }
    int* const slots = &at<int>(obj, 0x88);
    for (int k = 0; k < 4; ++k) {
        arr[k * 2 + 1] = 0;
        if (slots[k] == -1)
            arr[k * 2] = 0;
        else
            arr[k * 2] = reinterpret_cast<int>(global_5b7b3c_get()) + slots[k] * 0x9c;
    }
    set_entry_states_524510(vp(at<int>(basep(), 0x1c)), arr, p[0x20], p + 0x30, 2, 0, 1);
    obj_set_flag4_4056e0(vp(p[0x30]), 1);
    if (row_below_limit_4b1250(obj) == 1) obj_set_flag4_4056e0(vp(p[0x31]), 1);
    set_entry_states_524510(vp(at<int>(basep(), 0x1c)), arr + 4, p[0x21], p + 0x32, 2, 1, 1);
    for (int k = 0; k < 3; ++k) obj_set_flag4_4056e0(vp(p[0x32 + k]), 1);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x1c]), 0x7f), 1);
    obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x1c]), 0x80), 1);
    int u = last_not_minus1_of3_at48_4aea90(sel);
    if (at<uint8_t>(global_5b7b3c_get(), u * 0x9c + 0x94) & 0x10) {
        obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x1c]), 0x7f), 0);
        obj_set_flag4_4056e0(list_find_obj_by_10_405530(vp(p[0x1c]), 0x80), 0);
        obj_set_flag4_4056e0(vp(p[0x30]), 0);
        obj_set_flag4_4056e0(vp(p[0x30]), 0);
        obj_set_flag4_4056e0(vp(p[0x31]), 0);
        obj_set_flag4_4056e0(vp(p[0x32]), 0);
        obj_set_flag4_4056e0(vp(p[0x33]), 0);
    }
    u = last_not_minus1_of3_at48_4aea90(sel);
    const int entry = unit_type_entry(u);
    if (entry != 0 && at<const char*>(vp(entry), 8)[0] != '\0') {
        const char* const kind =
            (at<uint8_t>(global_5b7b3c_get(), u * 0x9c + 0x94) & 2) ? str(0x56111c) : str(0x561118);
        char* const path = pow_path_by_unit_type_49b850(u, kind, str(0x58b46c));  // "hsetup"
        pow_create_hires_object_524650(path, vp(p[0x2df]), p + 0x2e1);
    }
    if (p[0x2e1] == 0) return 0;
    int eax = 0;
    if (p[0x2e2] != 0) {
        spw_object_free_53f970(vp(p[0x2e2]));
        p[0x2e2] = 0;
    }
    if (p[0x2e3] != 0) {
        eax = spw_object_free_53f970(vp(p[0x2e3]));
        p[0x2e3] = 0;
    }
    const int w = slots[0];
    if (w == -1) return eax;
    const int fl = unit_type_flags_and_49b780(u, w);
    if (fl == 0) {
        const int name_w = at<int>(vp(unit_type_entry(w)), 0);
        const int name_u = at<int>(vp(unit_type_entry(u)), 0);
        return bt_fatal(str(0x58b434), name_u, name_w);  // "Unit [%s] is unable to hold weap..."
    }
    const char* const loc = reinterpret_cast<const char*>(static_cast<uintptr_t>(bit_table_entry_49b7d0(fl)));
    if (fl == 8) {
        pow_create_hires_object_524650(pow_path_numbered_49b7f0(w, 8, str(0x563c74), str(0x563448)), vp(p[0x2df]),
                                       p + 0x2e2);
        spw_attach_by_locator_541c60(vp(p[0x2e1]), vp(p[0x2e2]), 0, 0, str(0x565394), loc);
        pow_create_hires_object_524650(pow_path_numbered_49b7f0(w, 8, str(0x563c74), str(0x56344c)), vp(p[0x2df]),
                                       p + 0x2e3);
        spw_attach_by_locator_541c60(vp(p[0x2e1]), vp(p[0x2e3]), 0, 0, str(0x565398), loc);
    } else {
        pow_create_hires_object_524650(
            pow_path_numbered_49b7f0(w, static_cast<uint32_t>(fl), str(0x563c74), str(0x5b188c)), vp(p[0x2df]),
            p + 0x2e2);
        spw_attach_by_locator_541c60(vp(p[0x2e1]), vp(p[0x2e2]), 0, 0, str(0x561258), loc);
    }
    const int idx = static_cast<int>(spw_find_trace_by_name_or_minus1_540210(vp(p[0x2e1]), loc));
    if (idx < 0) {
        const int name_u = at<int>(vp(unit_type_entry(u)), 0);
        bt_fatal(str(0x58b3f4), name_u, loc);  // "[%s] Does not have a valid hold p..."
    }
    return spw_entries_set_fields_flags_5405b0(vp(p[0x2e1]), idx, 0xffffffff, 0x53f5d0, 0, 1, 0x3f800000);
}
RE_HOOK(0x523f00, unit_hires_view_setup_523f00, "83 ec 40 53 55 56 8b 74 24 50");

// ---- Paket w19_4: große Funktionen aus 0x520000 bis 0x52ffff ----
namespace {
auto* const add_slot_block_4b1470 = re::orig<int __cdecl(void*, float*)>(0x4b1470);
auto* const entry_kind_check_4aeca0 = re::orig<int __cdecl(void*)>(0x4aeca0);
auto* const renderer_view_reset_4aebb0 = re::orig<void* __cdecl(void*, void*, int)>(0x4aebb0);
auto* const table_entry_4aec80 = re::orig<void* __cdecl(void*, int)>(0x4aec80);
auto* const table_entry_4aeb90 = re::orig<void* __cdecl(void*, int)>(0x4aeb90);
auto* const quad_submit_53a900 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a900);
auto* const locale_text_1b1 = re::orig<const char* __cdecl(int)>(0x4aecf0);
auto* const string_draw_5386a0 =
    re::orig<int __cdecl(uint8_t*, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_sum_table_1c_5384b0 = re::orig<int __cdecl(int, const char*)>(0x5384b0);

// Zeiger aus der Layouttabelle (Rechteck x +0xc, y +0x10, Breite +0x14).
uint8_t* layout_w194(uint32_t addr) {
    return re::global<uint8_t*>(addr);
}

// FILD a, FIADD b, FSTP float wie im Original.
float x87_iadd_w194(int a, int b) {
    float r;
    __asm {
        fild dword ptr [a]
        fiadd dword ptr [b]
        fstp r
    }
    return r;
}

// d = a - b in x87 (ungerundet), Vergleich mit g_volume_min (0x55c324) wie im Original: 1 bei d > 0, -1 bei d < 0 oder
// NaN (dann *v = __ftol(d) über 0x54dd50), 0 bei Gleichheit (d wird verworfen, *v bleibt 0).
int x87_delta_w194(float a, float b, int* v) {
    int r = 0;
    int t = 0;
    __asm {
        fld a
        fsub b
        mov eax, 0x55c324
        fcom dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz not_greater
        mov r, 1
        jmp do_ftol
    not_greater:
        test ah, 1
        jz equal
        mov r, -1
    do_ftol:
        mov eax, 0x54dd50
        call eax
        jmp done
    equal:
        fstp st(0)
        xor eax, eax
    done:
        mov t, eax
    }
    *v = t;
    return r;
}
}  // namespace

// Vergleichsseite des ausgewählten Eintrags u (input_dispatch Art 0x17 auf (*p)+0x14): Bild, Bilder für +0x88, +0x4c
// und die drei Felder p+0x24.., Kopfzeilen 0x408..0x40c mit den Werten aus u, dann sieben Werte u+0x5c.. (Beschriftung
// 0x40d..0x413) mit der Abweichung zur Summe aus 0x4b1470 dahinter: grün bei größer, rot bei kleiner oder NaN, nichts
// bei gleich. x87 wie im Original. Rückgabe wie EAX (Ergebnis der letzten Zeichnung, bei Gleichheit nicht bitgleich).
// FUNCTION: STTA 0x524e90
int __cdecl unit_stats_compare_draw_524e90(uint8_t* view, uint8_t* p) {
    const int font = global_5b1910_get();
    uint8_t* const u = reinterpret_cast<uint8_t*>(
        static_cast<uintptr_t>(input_dispatch(at<int>(at<uint8_t*>(p, 0), 0x14), 0x17, 0, 0)));
    if (!u) return 0;
    float sum[7];
    add_slot_block_4b1470(u, sum);

    auto quad = [&](uint8_t* row, void* img) {
        const float y = static_cast<float>(at<int>(row, 0x10));
        const float x = static_cast<float>(at<int>(row, 0xc));
        quad_submit_53a900(view, img, x, y, 0x3f800000, 0xffffffff);
    };
    uint8_t* row = layout_w194(0x58b4d8);
    const int kind = entry_kind_check_4aeca0(u + 0x48);
    void* const ent = table_592488_entry(at<int>(u, 0x84));
    quad(row, renderer_view_reset_4aebb0(at<void*>(at<uint8_t*>(p, 4), 0x1c), ent, kind));

    row = layout_w194(0x58b4e4);
    {
        uint8_t* const o = at<uint8_t*>(p, 4);
        quad(row, table_entry_4aec80(at<void*>(o, 0x1c), at<int>(at<uint8_t*>(o, 0x18), 0xd0)));
    }
    row = layout_w194(0x58b4f0);
    if (at<int>(u, 0x88) != -1)
        quad(row, entry52_unless_dead_4aead0(at<void*>(at<uint8_t*>(p, 4), 0x1c), at<int>(u, 0x88)));
    row = layout_w194(0x58b4fc);
    if (at<int>(u, 0x4c) != -1)
        quad(row, entry52_unless_dead_4aead0(at<void*>(at<uint8_t*>(p, 4), 0x1c), at<int>(u, 0x4c)));
    for (int i = 0; i < 3; ++i) {
        row = layout_w194(0x58b628 + i * 0xc);
        const int v = at<int>(p, 0x24 + i * 4);
        if (v != -1) quad(row, table_entry_4aeb90(at<void*>(at<uint8_t*>(p, 4), 0x1c), v));
    }

    // Kopfzeilen über 0x538730, x = Rechteck x + Breite
    auto head = [&](uint32_t addr, const char* s, uint32_t color) {
        uint8_t* const g = layout_w194(addr);
        const float y = static_cast<float>(at<int>(g, 0x10));
        const float x = x87_iadd_w194(at<int>(g, 0x14), at<int>(g, 0xc));
        string_draw_minus_width_538730(view, font, s, x, y, 1.0f, color);
    };
    head(0x58b508, locale_get_string(0x408), 0xffff0000);
    head(0x58b514, locale_text_1b1(at<int>(u, 0x54)), 0xffcfe1ff);
    head(0x58b520, locale_get_string(0x409), 0xffff0000);
    {
        const int n = at<int>(at<uint8_t*>(u, 0x58), 0);
        head(0x58b52c, va_format(locale_get_string(0x1bb), n), 0xffcfe1ff);
    }
    head(0x58b538, locale_get_string(0x40a), 0xffff0000);
    head(0x58b544, va_format(str(0x5610d4), at<int>(u, 0x78)), 0xffcfe1ff);
    head(0x58b550, locale_get_string(0x40b), 0xffff0000);
    head(0x58b55c, va_format(str(0x5610d4), at<int>(u, 0x80)), 0xffcfe1ff);
    head(0x58b568, locale_get_string(0x40c), 0xffff0000);
    head(0x58b574, va_format(str(0x5610d4), at<int>(u, 0x7c)), 0xffcfe1ff);

    // Sieben Werte: Beschriftung, Wert (ganzzahlig), Abweichung zur Summe
    static const uint32_t fmt_val[7] = {0x5610d4, 0x58b660, 0x58b654, 0x5610d4, 0x5610d4, 0x5610d4, 0x5610d4};
    static const uint32_t fmt_up[7] = {0x58b668, 0x58b658, 0x58b64c, 0x58b668, 0x58b668, 0x58b668, 0x58b668};
    int ret = 0;
    for (int i = 0; i < 7; ++i) {
        uint8_t* const g = layout_w194(0x58b580 + i * 0xc);
        {
            const float y = static_cast<float>(at<int>(g, 0x10));
            const float x = static_cast<float>(at<int>(g, 0xc));
            string_draw_5386a0(view, font, locale_get_string(0x40d + i), x, y, 1.0f, 0xffff0000);
        }
        uint8_t* const vr = layout_w194(0x58b5d4 + i * 0xc);
        const char* const s = va_format(str(fmt_val[i]), ftol_52(at<float>(u, 0x5c + i * 4)));
        const int w = string_sum_table_1c_5384b0(font, s);
        {
            const float y = static_cast<float>(at<int>(vr, 0x10));
            const float x = static_cast<float>(at<int>(vr, 0xc));
            ret = string_draw_5386a0(view, font, s, x, y, 1.0f, 0xffcfe1ff);
        }
        int dv = 0;
        const int c = x87_delta_w194(sum[i], at<float>(u, 0x5c + i * 4), &dv);
        if (c != 0) {
            const float y = static_cast<float>(at<int>(vr, 0x10));
            const float x = x87_iadd_w194(at<int>(vr, 0xc), w);
            ret = string_draw_5386a0(view, font, va_format(str(c > 0 ? fmt_up[i] : fmt_val[i]), dv), x, y, 1.0f,
                                     c > 0 ? 0xff00ff00 : 0xffff0000);
        }
    }
    return ret;
}
RE_HOOK(0x524e90, unit_stats_compare_draw_524e90, "83 ec 20 53 55 56 57");

// ---- Welle 20, Paket 7: große Funktion als naked asm 1:1 ----
namespace {
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_start_ms_get = re::orig<int __cdecl()>(0x533eb0);
auto* const copy_global_block_5b82a4_4f12b0 = re::orig<int* __cdecl(int*, float*)>(0x4f12b0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const ray_vs_bounds_54a280 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x54a280);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument und Ergebnis über ST0 / EAX
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
}  // namespace

// Einträge des Objekts (obj+0x2c -> +0x8) je Bild fortschreiben (Funktion über Zeiger, kein direkter Aufrufer):
// Einträge ab +0x40 (Anzahl +0x38, je 0x24 Byte, Flag 0x400 aktiv, Laufzeit +0x14/+0x18, Bewegung nach Flags 2/4/8 mit
// fpu_sin/crt_rand, Ablauf über list_delete_safe); bei Flag 0x4000 in +0x3c zehn Elemente ab +0x4694 entlang der Linie
// Kamera -> Punkt +0x4810 platzieren, Sichtprüfung über 0x54a280/0x549420 (Flag 0x8000), Ausblenden über +0x47fc;
// danach Zustände +0x4864/+0x4868/+0x4880. Rückgabe: EAX wie im Original. x87/Ablauf als naked asm 1:1 (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x52f4c0
__declspec(naked) int __cdecl timed_entries_update_52f4c0(void* /*obj*/) {
    __asm {
        sub esp, 0x138
        mov eax, dword ptr [esp + 0x13c]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x2c]
        xor ebx, ebx
        push edi
        mov dword ptr [esp + 0x40], ebx
        mov esi, dword ptr [ecx + 0x8]
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [frame_start_ms_get]
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x4c], ebx
        fild qword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0xf8]
        lea eax, dword ptr [esp + 0xac]
        push edx
        push eax
        fstp dword ptr [esp + 0x4c]
        call dword ptr [copy_global_block_5b82a4_4f12b0]
        mov eax, dword ptr [esi + 0x38]
        add esp, 0x8
        xor ebp, ebp
        cmp eax, ebx
        jle L_52f760
        lea edi, dword ptr [esi + 0x40]
    L_52f523:
        mov ecx, dword ptr [edi]
        test ch, 0x4
        jz L_52f749
        fld dword ptr [esp + 0x44]
        fsub dword ptr [edi + 0x14]
        fcomp dword ptr [edi + 0x18]
        fnstsw ax
        test ah, 0x41
        jnz L_52f571
        mov eax, ecx
        and ah, 0xfb
        test ah, 0x20
        mov dword ptr [edi], eax
        jnz L_52f567
        mov eax, dword ptr [edi + 0x4]
        cmp eax, ebx
        jz L_52f751
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [edi + 0x4], ebx
        jmp L_52f751
    L_52f567:
        and ah, 0xdf
        mov dword ptr [edi], eax
        jmp L_52f751
    L_52f571:
        test ch, 0x20
        jnz L_52f751
        test cl, 0x2
        jz L_52f5bc
        fld dword ptr [esp + 0xac]
        fadd dword ptr [edi + 0x8]
        lea ecx, dword ptr [esp + 0x88]
        push ecx
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [edi + 0xc]
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esp + 0xb8]
        fadd dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x94]
        jmp L_52f600
    L_52f5bc:
        test cl, 0x4
        jz L_52f647
        fld dword ptr [esp + 0xac]
        fadd dword ptr [edi + 0x8]
        lea edx, dword ptr [esp + 0x88]
        push edx
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [edi + 0xc]
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esp + 0xb8]
        fadd dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x94]
    L_52f600:
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [edi + 0x4]
        add esp, 0x4
        cmp eax, ebx
        fstp st
        jz L_52f751
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edi + 0x8]
        fadd dword ptr [eax + 0x14]
        fstp dword ptr [eax + 0x14]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edi + 0xc]
        mov eax, dword ptr [edi + 0x4]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edi + 0x10]
        mov eax, dword ptr [edi + 0x4]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        jmp L_52f751
    L_52f647:
        test cl, 0x8
        jz L_52f751
        fld dword ptr [esp + 0x44]
        fsub dword ptr [edi + 0x1c]
        fcom dword ptr [edi + 0x20]
        fnstsw ax
        test ah, 0x41
        jnz L_52f6f2
        mov eax, dword ptr [esp + 0x44]
        fstp st
        mov dword ptr [edi + 0x1c], eax
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x60], eax
        fild dword ptr [esp + 0x60]
        fmul dword ptr ds:[0x55c4ac]
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c3e8]
        fstp dword ptr [edi + 0x20]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_52f6a1
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_52f6a1:
        jz L_52f6af
        fld dword ptr [edi + 0x8]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi + 0x8]
    L_52f6af:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_52f6c0
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_52f6c0:
        jz L_52f6ce
        fld dword ptr [edi + 0xc]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi + 0xc]
    L_52f6ce:
        mov eax, dword ptr [edi]
        test ah, 0x8
        jz L_52f6da
        and ah, 0xf7
        jmp L_52f6dd
    L_52f6da:
        or ah, 0x8
    L_52f6dd:
        test ah, 0x10
        mov dword ptr [edi], eax
        jz L_52f6eb
        and ah, 0xef
        mov dword ptr [edi], eax
        jmp L_52f751
    L_52f6eb:
        or ah, 0x10
        mov dword ptr [edi], eax
        jmp L_52f751
    L_52f6f2:
        fdiv dword ptr [edi + 0x20]
        push ecx
        fmul dword ptr ds:[0x55c338]
        fstp dword ptr [esp]
        call dword ptr [fpu_sin]
        mov eax, dword ptr [edi + 0x4]
        add esp, 0x4
        cmp eax, ebx
        jz L_52f74f
        fld st
        fmul dword ptr [edi + 0x10]
        fchs
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr [esp + 0x1c]
        fsubr dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [edi + 0x4]
        fld st
        fmul dword ptr [edi + 0x8]
        fmul dword ptr [esp + 0x1c]
        fadd dword ptr [eax + 0x14]
        fstp dword ptr [eax + 0x14]
        mov eax, dword ptr [edi + 0x4]
        fmul dword ptr [edi + 0xc]
        fmul dword ptr [esp + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
        jmp L_52f751
    L_52f749:
        inc dword ptr [esp + 0x40]
        jmp L_52f751
    L_52f74f:
        fstp st
    L_52f751:
        mov eax, dword ptr [esi + 0x38]
        inc ebp
        add edi, 0x24
        cmp ebp, eax
        jl L_52f523
    L_52f760:
        mov ecx, dword ptr [esp + 0x40]
        mov eax, dword ptr [esi + 0x38]
        cmp ecx, eax
        jnz L_52f76e
        mov dword ptr [esi + 0x38], ebx
    L_52f76e:
        mov eax, dword ptr [esi + 0x3c]
        test ah, 0x40
        jz L_530007
        lea edx, dword ptr [esi + 0x4810]
        mov eax, dword ptr [esi + 0x4810]
        mov dword ptr [esp + 0x94], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x98], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x9c], edx
        call dword ptr [global_5b7f18_get]
        add eax, 0x24
        push eax
        lea eax, dword ptr [esp + 0xbc]
        push eax
        call dword ptr [quat_to_matrix4_53cb90]
        fld dword ptr [esp + 0xe0]
        fchs
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0xe4]
        fchs
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0xe8]
        fchs
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0xd0]
        fchs
        fld dword ptr [esp + 0xd4]
        add eax, 0x18
        fchs
        mov ecx, dword ptr [eax]
        fld dword ptr [esp + 0xd8]
        fchs
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x4]
        fld st(2)
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0x108]
        fld st(1)
        mov dword ptr [esp + 0x34], eax
        mov ecx, dword ptr [esp + 0xc0]
        fstp dword ptr [esp + 0x118]
        mov edx, dword ptr [esp + 0xe0]
        mov eax, dword ptr [esp + 0xc4]
        fst dword ptr [esp + 0x128]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0xc8]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0xc4]
        mov dword ptr [esp + 0x104], ecx
        mov ecx, dword ptr [esp + 0xe4]
        mov dword ptr [esp + 0x10c], edx
        mov edx, dword ptr [esp + 0xc8]
        faddp st(1), st
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x114], eax
        mov eax, dword ptr [esp + 0xe8]
        mov dword ptr [esp + 0x11c], ecx
        mov dword ptr [esp + 0x124], edx
        faddp st(1), st
        mov dword ptr [esp + 0x12c], eax
        fchs
        fstp dword ptr [esp + 0x134]
        fld dword ptr [esp + 0x34]
        fmul st, st(1)
        fld dword ptr [esp + 0x30]
        fmul st, st(3)
        faddp st(1), st
        fld dword ptr [esp + 0x2c]
        fmul st, st(4)
        faddp st(1), st
        fchs
        fstp dword ptr [esp + 0x138]
        fstp st
        fstp st
        fstp st
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0xe8]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0xe4]
        lea ecx, dword ptr [esp + 0x78]
        lea edx, dword ptr [esp + 0x9c]
        push ecx
        push edx
        faddp st(1), st
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0xe8]
        mov dword ptr [esp + 0x80], 0x0
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x88], 0x0
        faddp st(1), st
        fchs
        fstp dword ptr [esp + 0x144]
        fld dword ptr [esp + 0x58]
        fmul dword ptr ds:[0x55c3ec]
        fld dword ptr [esp + 0x5c]
        fmul dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x60]
        fmul dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0xac]
        fstp dword ptr [esp + 0xb8]
        call dword ptr [vec3_distance_53c990]
        lea eax, dword ptr [esp + 0xb0]
        fstp st
        push eax
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        call dword ptr [global_5b7e94_get]
        mov ecx, dword ptr [eax + 0x54]
        mov eax, dword ptr [esp + 0x38]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esp + 0x3c]
        fld dword ptr [edx + 0xc]
        fld st
        fmul dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x84], eax
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x88], ecx
        mov dword ptr [esp + 0x8c], edx
        fstp dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x8c], 0x0
        fld st
        fmul dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0x7c]
        fmul dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x84]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x88]
        fstp dword ptr [esp + 0x7c]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x38]
        lea eax, dword ptr [esp + 0x90]
        push eax
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x9c]
        call dword ptr [vec3_normalize_53ca50]
        lea ecx, dword ptr [esp + 0x7c]
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        push edx
        fstp st
        call dword ptr [vec3_distance_53c990]
        fstp st
        fld dword ptr [esp + 0xa4]
        fmul dword ptr [esp + 0x70]
        fld dword ptr [esp + 0xa0]
        fmul dword ptr [esp + 0x6c]
        mov eax, dword ptr [esp + 0x9c]
        mov ecx, dword ptr [esp + 0xa0]
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x54], eax
        faddp st(1), st
        fld dword ptr [esp + 0x9c]
        fmul dword ptr [esp + 0x68]
        add esp, 0x20
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x3c], edx
        faddp st(1), st
        fst dword ptr [esp + 0x44]
        fcomp qword ptr ds:[0x55c9a0]
        fnstsw ax
        test ah, 0x41
        jnz L_52ffdf
        lea eax, dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0x13c]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0x3c]
        push 0x461c4000
        lea eax, dword ptr [esp + 0x30]
        push edx
        push eax
        mov dword ptr [esp + 0x54], 0x49742400
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_vs_bounds_54a280]
        add esp, 0x18
        mov ebx, 0xffff7fff
        test eax, eax
        mov eax, dword ptr [esi + 0x3c]
        mov edi, 0x8000
        jz L_52fb2f
        or eax, edi
        jmp L_52fb31
    L_52fb2f:
        and eax, ebx
    L_52fb31:
        _emit 0x85  // test edi, eax (Kodierung wie im Original)
        _emit 0xc7
        mov dword ptr [esi + 0x3c], eax
        jnz L_52fb7f
        lea ecx, dword ptr [esp + 0x40]
        lea edx, dword ptr [esp + 0x13c]
        push ecx
        push edx
        lea eax, dword ptr [esp + 0x3c]
        push 0x461c4000
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        add esp, 0x18
        test eax, eax
        jz L_52fb6d
        mov eax, dword ptr [esi + 0x3c]
        or eax, edi
        jmp L_52fb7c
    L_52fb6d:
        mov eax, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x47fc], 0x0
        and eax, ebx
    L_52fb7c:
        mov dword ptr [esi + 0x3c], eax
    L_52fb7f:
        fld dword ptr [esp + 0x44]
        fsub dword ptr ds:[0x55c3f4]
        mov dword ptr [esp + 0x1c], 0x0
        fst dword ptr [esp + 0x60]
        fmul dword ptr ds:[0x55c318]
        call dword ptr [__ftol]
        mov ebp, dword ptr [esp + 0x1c]
        mov bl, al
        mov byte ptr [esp + 0x33], bl
    L_52fbaa:
        lea edx, dword ptr [ebp + ebp*8]
        mov eax, 0x42c80000
        mov ecx, dword ptr [esi + edx*4 + 0x4694]
        lea edi, dword ptr [esi + edx*4 + 0x4694]
        mov dword ptr [ecx + 0x40], eax
        mov edx, dword ptr [edi]
        mov dword ptr [edx + 0x44], eax
        mov eax, dword ptr [edi]
        mov dword ptr [eax + 0x20], 0x0
        mov ecx, dword ptr [edi]
        xor eax, eax
        mov dword ptr [ecx + 0x2c], 0x3f800000
    L_52fbdd:
        mov edx, dword ptr [edi]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [edx + eax*1 + 0x44], bl
        mov ecx, dword ptr [edi]
        mov byte ptr [ecx + eax*1 + 0x45], bl
        mov edx, dword ptr [edi]
        mov byte ptr [edx + eax*1 + 0x46], bl
        mov ecx, dword ptr [edi]
        mov byte ptr [ecx + eax*1 + 0x47], bl
        jl L_52fbdd
        cmp ebp, 0x9
        jnz L_52fcb5
        fld dword ptr [esp + 0x44]
        fmul dword ptr ds:[0x55c3ec]
        mov eax, dword ptr [esi + 0x47d8]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov edx, dword ptr [esi + 0x47d8]
        mov dword ptr [edx + 0x2c], 0x40c00000
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c730]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c730]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c730]
        fstp dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x60]
        fmul dword ptr ds:[0x55c310]
        call dword ptr [__ftol]
        xor ecx, ecx
    L_52fc80:
        mov edx, dword ptr [esi + 0x47d8]
        add ecx, 0x4
        cmp ecx, 0x10
        mov byte ptr [ecx + edx*1 + 0x44], al
        mov edx, dword ptr [esi + 0x47d8]
        mov byte ptr [ecx + edx*1 + 0x45], al
        mov edx, dword ptr [esi + 0x47d8]
        mov byte ptr [ecx + edx*1 + 0x46], al
        mov edx, dword ptr [esi + 0x47d8]
        mov byte ptr [ecx + edx*1 + 0x47], al
        jl L_52fc80
        jmp L_52fe32
    L_52fcb5:
        cmp ebp, 0x8
        jnz L_52fd0e
        mov eax, dword ptr [esi + 0x47b4]
        mov dword ptr [eax + 0x2c], 0x3fc00000
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c730]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c730]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c730]
        fstp dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x2c]
        jmp L_52fe2e
    L_52fd0e:
        test ebp, ebp
        jnz L_52fd62
        mov ecx, dword ptr [esi + 0x4694]
        mov dword ptr [ecx + 0x2c], 0x3fc00000
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c998]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c998]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c998]
        fstp dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        jmp L_52fe2a
    L_52fd62:
        cmp ebp, 0x3
        jnz L_52fdb4
        mov edx, dword ptr [esi + 0x4700]
        mov dword ptr [edx + 0x2c], 0x3f000000
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c994]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c994]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c994]
        fstp dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        jmp L_52fe2a
    L_52fdb4:
        cmp ebp, 0x4
        jz L_52fde4
        cmp ebp, 0x5
        jz L_52fde4
        lea ecx, dword ptr [ebp*4]
        mov eax, dword ptr [edi]
        mov dword ptr [esp + 0x20], ecx
        fild dword ptr [esp + 0x20]
        mov dword ptr [eax + 0x2c], 0x3f333333
        fsub dword ptr ds:[0x55c3ec]
        fmul dword ptr ds:[0x55c990]
        jmp L_52fdfa
    L_52fde4:
        fild dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c98c]
        fsub dword ptr ds:[0x55c3ec]
        fmul dword ptr ds:[0x55c988]
    L_52fdfa:
        fld dword ptr [esp + 0x34]
        fmul st, st(1)
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x38]
        fmul st, st(1)
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
    L_52fe2a:
        fadd dword ptr [esp + 0x5c]
    L_52fe2e:
        fstp dword ptr [esp + 0x18]
    L_52fe32:
        lea edx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x10]
        push edx
        lea ecx, dword ptr [esp + 0x100]
        push eax
        push ecx
        call dword ptr [vec3_transform]
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x1c]
        add esp, 0xc
        mov dword ptr [edx + 0x14], eax
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [ecx + 0x18], edx
        call dword ptr [global_5b7e94_get]
        mov eax, dword ptr [eax + 0x54]
        mov edx, dword ptr [edi]
        mov ecx, dword ptr [eax + 0x8]
        fld dword ptr [ecx + 0x10]
        fchs
        fstp dword ptr [edx + 0x1c]
        mov eax, dword ptr [esi + 0x3c]
        test ah, 0x80
        jz L_52ffcf
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr [esi + 0x47fc]
        fst dword ptr [esi + 0x47fc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_52fead
        mov dword ptr [esi + 0x47fc], 0x0
    L_52fead:
        xor ebp, ebp
    L_52feaf:
        mov eax, dword ptr [edi]
        mov bl, byte ptr [eax + ebp*1 + 0x48]
        lea ecx, dword ptr [eax + ebp*1 + 0x48]
        mov edx, ebx
        mov dword ptr [esp + 0x48], ecx
        and edx, 0xff
        mov dword ptr [esp + 0x20], edx
        fild dword ptr [esp + 0x20]
        fcomp dword ptr [esi + 0x47fc]
        fnstsw ax
        test ah, 0x41
        jz L_52fedf
        mov byte ptr [ecx], 0x0
        jmp L_52fef2
    L_52fedf:
        fld dword ptr [esi + 0x47fc]
        call dword ptr [__ftol]
        sub bl, al
        mov eax, dword ptr [esp + 0x48]
        mov byte ptr [eax], bl
    L_52fef2:
        mov ecx, dword ptr [edi]
        mov bl, byte ptr [ecx + ebp*1 + 0x49]
        lea ecx, dword ptr [ecx + ebp*1 + 0x49]
        mov edx, ebx
        mov dword ptr [esp + 0x20], ecx
        and edx, 0xff
        mov dword ptr [esp + 0x48], edx
        fild dword ptr [esp + 0x48]
        fcomp dword ptr [esi + 0x47fc]
        fnstsw ax
        test ah, 0x41
        jz L_52ff22
        mov byte ptr [ecx], 0x0
        jmp L_52ff35
    L_52ff22:
        fld dword ptr [esi + 0x47fc]
        call dword ptr [__ftol]
        sub bl, al
        mov eax, dword ptr [esp + 0x20]
        mov byte ptr [eax], bl
    L_52ff35:
        mov ecx, dword ptr [edi]
        mov bl, byte ptr [ecx + ebp*1 + 0x4a]
        lea ecx, dword ptr [ecx + ebp*1 + 0x4a]
        mov edx, ebx
        mov dword ptr [esp + 0x20], ecx
        and edx, 0xff
        mov dword ptr [esp + 0x48], edx
        fild dword ptr [esp + 0x48]
        fcomp dword ptr [esi + 0x47fc]
        fnstsw ax
        test ah, 0x41
        jz L_52ff65
        mov byte ptr [ecx], 0x0
        jmp L_52ff78
    L_52ff65:
        fld dword ptr [esi + 0x47fc]
        call dword ptr [__ftol]
        sub bl, al
        mov eax, dword ptr [esp + 0x20]
        mov byte ptr [eax], bl
    L_52ff78:
        mov ecx, dword ptr [edi]
        mov bl, byte ptr [ecx + ebp*1 + 0x4b]
        lea ecx, dword ptr [ecx + ebp*1 + 0x4b]
        mov edx, ebx
        mov dword ptr [esp + 0x20], ecx
        and edx, 0xff
        mov dword ptr [esp + 0x48], edx
        fild dword ptr [esp + 0x48]
        fcomp dword ptr [esi + 0x47fc]
        fnstsw ax
        test ah, 0x41
        jz L_52ffa8
        mov byte ptr [ecx], 0x0
        jmp L_52ffbb
    L_52ffa8:
        fld dword ptr [esi + 0x47fc]
        call dword ptr [__ftol]
        sub bl, al
        mov eax, dword ptr [esp + 0x20]
        mov byte ptr [eax], bl
    L_52ffbb:
        add ebp, 0x4
        cmp ebp, 0x10
        jl L_52feaf
        mov bl, byte ptr [esp + 0x33]
        mov ebp, dword ptr [esp + 0x1c]
    L_52ffcf:
        inc ebp
        cmp ebp, 0xa
        mov dword ptr [esp + 0x1c], ebp
        jl L_52fbaa
        jmp L_530007
    L_52ffdf:
        lea eax, dword ptr [esi + 0x4694]
        mov ecx, 0xa
    L_52ffea:
        mov edi, dword ptr [eax]
        xor edx, edx
        add eax, 0x24
        dec ecx
        mov dword ptr [edi + 0x14], edx
        mov edi, dword ptr [eax - 0x24]
        mov dword ptr [edi + 0x18], edx
        mov edx, dword ptr [eax - 0x24]
        mov dword ptr [edx + 0x1c], 0x3f800000
        jnz L_52ffea
    L_530007:
        mov eax, dword ptr [esi + 0x4868]
        xor ebx, ebx
        cmp eax, ebx
        jz L_53020f
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4890]
        mov eax, dword ptr [esi + 0x4868]
        fstp dword ptr [esi + 0x4890]
        mov dword ptr [eax + 0x14], ebx
        mov ecx, dword ptr [esi + 0x4868]
        mov dword ptr [ecx + 0x18], ebx
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr [eax + 0x54]
        mov ecx, dword ptr [esi + 0x4868]
        mov eax, dword ptr [edx + 0x8]
        fld dword ptr [eax + 0x10]
        fchs
        fstp dword ptr [ecx + 0x1c]
        mov edx, dword ptr [esi + 0x4868]
        mov eax, 0x42c80000
        mov dword ptr [edx + 0x40], eax
        mov ecx, dword ptr [esi + 0x4868]
        mov dword ptr [ecx + 0x44], eax
        mov edx, dword ptr [esi + 0x4868]
        mov dword ptr [edx + 0x20], ebx
        mov eax, dword ptr [esi + 0x4868]
        mov dword ptr [eax + 0x2c], 0x41200000
        mov eax, dword ptr [esi + 0x4880]
        sub eax, ebx
        jz L_53015b
        dec eax
        jz L_530129
        dec eax
        jnz L_53044d
        xor edi, edi
    L_53009e:
        mov ecx, dword ptr [esi + 0x4868]
        mov byte ptr [edi + ecx*1 + 0x48], 0x0
        mov edx, dword ptr [esi + 0x4868]
        mov byte ptr [edi + edx*1 + 0x49], 0x0
        mov eax, dword ptr [esi + 0x4868]
        mov byte ptr [edi + eax*1 + 0x4a], 0x0
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x488c]
        fsubr dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x4868]
        add edi, 0x4
        cmp edi, 0x10
        mov byte ptr [edi + ecx*1 + 0x47], al
        jl L_53009e
        fld dword ptr [esi + 0x488c]
        fcomp dword ptr [esi + 0x4890]
        fnstsw ax
        test ah, 0x1
        jz L_53044d
        mov eax, dword ptr [esi + 0x4868]
        cmp eax, ebx
        jz L_530118
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
    L_530118:
        mov dword ptr [esi + 0x4868], ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x138
        ret
    L_530129:
        fld dword ptr [esi + 0x4888]
        fcomp dword ptr [esi + 0x4890]
        fnstsw ax
        test ah, 0x1
        jz L_53044d
        mov dword ptr [esi + 0x4890], ebx
        mov dword ptr [esi + 0x4880], 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x138
        ret
    L_53015b:
        xor edi, edi
    L_53015d:
        mov edx, dword ptr [esi + 0x4868]
        mov byte ptr [edi + edx*1 + 0x48], 0x0
        mov eax, dword ptr [esi + 0x4868]
        mov byte ptr [edi + eax*1 + 0x49], 0x0
        mov ecx, dword ptr [esi + 0x4868]
        mov byte ptr [edi + ecx*1 + 0x4a], 0x0
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x4884]
        call dword ptr [__ftol]
        mov edx, dword ptr [esi + 0x4868]
        add edi, 0x4
        cmp edi, 0x10
        mov byte ptr [edi + edx*1 + 0x47], al
        jl L_53015d
        fld dword ptr [esi + 0x4884]
        fcomp dword ptr [esi + 0x4890]
        fnstsw ax
        test ah, 0x1
        jz L_53044d
        mov dword ptr [esi + 0x4890], ebx
        mov dword ptr [esi + 0x4880], 0x1
        xor eax, eax
    L_5301d0:
        mov ecx, dword ptr [esi + 0x4868]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [eax + ecx*1 + 0x44], 0x0
        mov edx, dword ptr [esi + 0x4868]
        mov byte ptr [eax + edx*1 + 0x45], 0x0
        mov ecx, dword ptr [esi + 0x4868]
        mov byte ptr [eax + ecx*1 + 0x46], 0x0
        mov edx, dword ptr [esi + 0x4868]
        mov byte ptr [eax + edx*1 + 0x47], 0xff
        jl L_5301d0
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x138
        ret
    L_53020f:
        cmp dword ptr [esi + 0x4864], ebx
        jz L_53044d
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4890]
        mov eax, dword ptr [esi + 0x4864]
        fstp dword ptr [esi + 0x4890]
        mov dword ptr [eax + 0x14], ebx
        mov ecx, dword ptr [esi + 0x4864]
        mov dword ptr [ecx + 0x18], ebx
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr [eax + 0x54]
        mov ecx, dword ptr [esi + 0x4864]
        mov eax, dword ptr [edx + 0x8]
        fld dword ptr [eax + 0x10]
        fchs
        fstp dword ptr [ecx + 0x1c]
        mov edx, dword ptr [esi + 0x4864]
        mov eax, 0x42c80000
        mov dword ptr [edx + 0x40], eax
        mov ecx, dword ptr [esi + 0x4864]
        mov dword ptr [ecx + 0x44], eax
        mov edx, dword ptr [esi + 0x4864]
        mov dword ptr [edx + 0x20], ebx
        mov eax, dword ptr [esi + 0x4864]
        mov dword ptr [eax + 0x2c], 0x41200000
        mov eax, dword ptr [esi + 0x4880]
        sub eax, ebx
        jz L_530369
        dec eax
        jz L_530129
        dec eax
        jnz L_53044d
        xor edi, edi
    L_5302a2:
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x488c]
        fsubr dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x4864]
        mov byte ptr [edi + ecx*1 + 0x48], al
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x488c]
        fsubr dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        mov edx, dword ptr [esi + 0x4864]
        mov byte ptr [edi + edx*1 + 0x49], al
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x488c]
        fsubr dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x4864]
        add edi, 0x4
        cmp edi, 0x10
        mov byte ptr [edi + ecx*1 + 0x46], al
        mov edx, dword ptr [esi + 0x4864]
        mov byte ptr [edi + edx*1 + 0x47], 0x0
        jl L_5302a2
        fld dword ptr [esi + 0x488c]
        fcomp dword ptr [esi + 0x4890]
        fnstsw ax
        test ah, 0x1
        jz L_53044d
        mov eax, dword ptr [esi + 0x4864]
        cmp eax, ebx
        jz L_530358
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
    L_530358:
        mov dword ptr [esi + 0x4864], ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x138
        ret
    L_530369:
        fld dword ptr [esi + 0x4884]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_5303f4
        xor edi, edi
    L_53037e:
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x4884]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x4864]
        mov byte ptr [edi + ecx*1 + 0x48], al
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x4884]
        call dword ptr [__ftol]
        mov edx, dword ptr [esi + 0x4864]
        mov byte ptr [edi + edx*1 + 0x49], al
        fld dword ptr [esi + 0x4890]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [esi + 0x4884]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x4864]
        add edi, 0x4
        cmp edi, 0x10
        mov byte ptr [edi + ecx*1 + 0x46], al
        mov edx, dword ptr [esi + 0x4864]
        mov byte ptr [edi + edx*1 + 0x47], 0x0
        jl L_53037e
    L_5303f4:
        fld dword ptr [esi + 0x4884]
        fcomp dword ptr [esi + 0x4890]
        fnstsw ax
        test ah, 0x1
        jz L_53044d
        mov dword ptr [esi + 0x4890], ebx
        mov dword ptr [esi + 0x4880], 0x1
        xor eax, eax
    L_530419:
        mov ecx, dword ptr [esi + 0x4864]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [eax + ecx*1 + 0x44], 0xff
        mov edx, dword ptr [esi + 0x4864]
        mov byte ptr [eax + edx*1 + 0x45], 0xff
        mov ecx, dword ptr [esi + 0x4864]
        mov byte ptr [eax + ecx*1 + 0x46], 0xff
        mov edx, dword ptr [esi + 0x4864]
        mov byte ptr [eax + edx*1 + 0x47], 0x0
        jl L_530419
    L_53044d:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x138
        ret
    }
}
RE_HOOK(0x52f4c0, timed_entries_update_52f4c0, "81 ec 38 01 00 00");
