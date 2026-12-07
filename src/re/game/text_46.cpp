// Nachbauten aus dem Adressbereich 0x460000 bis 0x46ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>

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

// +0x36c += frame_seconds_avg() * +0x370; ab +0x368 wird auf diesen Wert begrenzt, dann 1 (x87 bitgleich).
// FUNCTION: STTA 0x46d090
__declspec(naked) int __cdecl timer_advance_46d090(void* p) {
    __asm {
        push esi
        mov esi, [esp + 8]
        mov eax, 0x533f10
        call eax
        fmul dword ptr [esi + 0x370]
        fadd dword ptr [esi + 0x36c]
        fst dword ptr [esi + 0x36c]
        fcomp dword ptr [esi + 0x368]
        fnstsw ax
        test ah, 1
        jnz Lzero
        mov eax, [esi + 0x368]
        mov [esi + 0x36c], eax
        mov eax, 1
        pop esi
        ret
    Lzero:
        xor eax, eax
        pop esi
        ret
    }
}
RE_HOOK(0x46d090, timer_advance_46d090, "56 8b 74 24 08 e8 76 6e 0c 00");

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

// Wie 0x4561e0: Geschwindigkeit vel und Dauer t für die Strecke von b nach a.
// FUNCTION: STTA 0x464180
__declspec(naked) void __cdecl launch_vel_464180(const float* a, const float* b, float* vel, float* t) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0xc]
        push edi
        mov edi, dword ptr [esp + 0xc]
        fld dword ptr [esi]
        fsub dword ptr [edi]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [edi + 0x4]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        push ecx
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fmul dword ptr ds:[0x55c6d4]
        fld dword ptr [esi]
        fsub dword ptr [edi]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x4
        fdiv st(0), st(1)
        fstp dword ptr [eax]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [edi + 0x4]
        fdiv st(0), st(1)
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [edi + 0x8]
        pop edi
        pop esi
        fdiv st(0), st(1)
        fld st(1)
        fmul dword ptr ds:[0x55c558]
        fsubp st(1), st(0)
        fstp dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x10]
        fstp dword ptr [eax]
        ret
    }
}
RE_HOOK(0x464180, launch_vel_464180, "56 8b 74 24 0c 57 8b 7c 24 0c d9 06");

// Sichtfeld aus p->+0x1a0 berechnen und in den Datenblock (global_5b7e94 +0x54 -> +8) schreiben: +0x9c/0xa0 Winkel,
// +0xa4/0xa8 Tangens.
// FUNCTION: STTA 0x46b860
__declspec(naked) void __cdecl view_fov_set_46b860(void* p) {
    __asm {
        push ecx
        mov eax, dword ptr [esp + 0x8]
        push esi
        fld dword ptr [eax + 0x1a0]
        fmul dword ptr ds:[0x55c3ec]
        fsubr dword ptr ds:[0x55c4c4]
        fmul dword ptr ds:[0x55c368]
        fstp dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 0xc]
        push ecx
        mov eax, 0x402450
        call eax
        push eax
        mov eax, 0x535640
        call eax
        fstp dword ptr [esp + 0xc]
        mov eax, 0x4f0000
        call eax
        fld dword ptr [esp + 0xc]
        mov edx, dword ptr [eax + 0x54]
        mov eax, dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c308]
        mov esi, dword ptr [edx + 0x8]
        mov ecx, dword ptr [esp + 0x14]
        add esp, 0x4
        mov dword ptr [esi + 0x9c], eax
        mov dword ptr [esi + 0xa0], ecx
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esi + 0xa4]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esi + 0xa8]
        add esp, 0x4
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x46b860, view_fov_set_46b860, "51 8b 44 24 08 56 d9 80 a0 01 00 00");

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

// Effekt in die Liste global_5b7f14 eintragen: Position = Objekt(+0)->+0x20/+0x24/+0x28 plus +0x30 mal Eintrag aus der
// Tabelle +0xc (Index aus Tabelle +0x10, +0x18, Art +0x48: 2 -> +0x58, 3 -> +0x58 - 1, sonst der Zeiger p selbst wie
// im Original), z dazu minus Konstante 0x55c34c; Farbe +0x60, Flags 0x180a88. x87 bitgleich.
// FUNCTION: STTA 0x46f180
__declspec(naked) void* __cdecl effect_add_46f180(void* p) {
    __asm {
        mov eax, dword ptr [esp + 4]
        sub esp, 0x1c
        mov ecx, dword ptr [eax + 0x48]
        sub ecx, 2
        jz mode2
        dec ecx
        jnz mode_other
        mov ecx, dword ptr [eax + 0x58]
        dec ecx
        jmp mode_done
    mode2:
        mov ecx, dword ptr [eax + 0x58]
        jmp mode_done
    mode_other:
        mov ecx, dword ptr [esp + 0x20]
    mode_done:
        mov edx, dword ptr [eax + 0x18]
        lea ecx, [ecx + ecx * 8]
        add ecx, edx
        mov edx, dword ptr [eax + 0x10]
        fld dword ptr [eax + 0x30]
        mov ecx, dword ptr [edx + ecx * 4 + 0x10]
        mov edx, dword ptr [eax + 0xc]
        lea ecx, [ecx + ecx * 8]
        push 0x180a88
        lea ecx, [edx + ecx * 4]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 4], edx
        fmul dword ptr [esp + 4]
        mov edx, dword ptr [ecx + 4]
        mov dword ptr [esp + 8], edx
        mov edx, dword ptr [eax + 0x60]
        mov ecx, dword ptr [ecx + 8]
        fstp dword ptr [esp + 4]
        fld dword ptr [eax + 0x30]
        fmul dword ptr [esp + 8]
        mov dword ptr [esp + 0xc], ecx
        mov ecx, dword ptr [eax]
        fstp dword ptr [esp + 8]
        fld dword ptr [eax + 0x30]
        fmul dword ptr [esp + 0xc]
        mov eax, dword ptr [eax + 0x74]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 4]
        fadd dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 4]
        fld dword ptr [esp + 8]
        fadd dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 8]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [ecx + 0x28]
        lea ecx, [esp + 0x24]
        mov dword ptr [esp + 0x24], edx
        push ecx
        push 0x3f800000
        fsub dword ptr ds:[0x55c34c]
        push 0x3f800000
        lea edx, [esp + 0x10]
        push 0x3f800000
        push edx
        push eax
        mov dword ptr [esp + 0x28], 0
        fstp dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x2c], 0
        mov dword ptr [esp + 0x30], 0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x538f00
        call eax
        add esp, 0x3c
        ret
    }
}
RE_HOOK(0x46f180, effect_add_46f180, "8b 44 24 04 83 ec 1c 8b 48 48");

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

// ---- Paket w13_2
// Vier Eckpunkte um die Strecke (a nach b) aufbauen, durch die Matrix aus 0x53c8f0(0x5cee40) transformieren und über
// die Renderer-Tabelle (+0xf0) zeichnen; Zähler *c läuft 0 bis 5 im Kreis.
// FUNCTION: STTA 0x4628f0
__declspec(naked) void __cdecl draw_quad_line_4628f0(void* obj, const float* seg, uint32_t* counter, float w) {
    __asm {
        sub esp,0xb0
        mov eax,dword ptr [esp + 0xb4]
        push ebx
        push ebp
        push esi
        mov ecx,dword ptr [eax + 0x8]
        push edi
        push 0x5d0760
        mov edx,dword ptr [ecx + 0x10]
        mov ebp,dword ptr [edx + 0x50]
        mov eax,dword ptr [ebp + 0x74]
        mov ecx,dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xac],0x0
        mov dword ptr [esp + 0x2c],ecx
        mov dword ptr [esp + 0xb0],0x0
        mov dword ptr [esp + 0xb4],0xbf800000
        mov eax, 0x53c8f0
        call eax
        push 0x5cee40
        mov esi,eax
        mov eax, 0x53c8f0
        call eax
        mov dword ptr [esp + 0x34],eax
        lea edx,[esp + 0x24]
        lea eax,[esp + 0xb0]
        push edx
        push eax
        push esi
        mov eax, 0x53c7d0
        call eax
        mov esi,dword ptr [esp + 0xdc]
        lea ecx,[esp + 0x24]
        push ecx
        fld dword ptr [esi + 0xc]
        fsub dword ptr [esi]
        fld dword ptr [esi + 0x10]
        lea edi,[esi + 0xc]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [esi + 0x14]
        fsub dword ptr [esi + 0x8]
        fld dword ptr [esp + 0x3c]
        fmul st(0), st(2)
        fld dword ptr [esp + 0x38]
        fmul st(0), st(2)
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x34]
        fmul st(0), st(1)
        fld dword ptr [esp + 0x3c]
        fmul st(0), st(4)
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x2c]
        fstp st(0)
        fld dword ptr [esp + 0x38]
        fmul st(0), st(2)
        fld dword ptr [esp + 0x34]
        fmul st(0), st(2)
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x30]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]
        mov ebx,dword ptr [esp + 0xe4]
        add esp,0x18
        fnstsw ax
        test ah,0x40
        jnz L_462bc6
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c418]
        mov edx,esi
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c418]
        mov eax,dword ptr [edx]
        mov dword ptr [esp + 0x38],eax
        mov eax,dword ptr [esi]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c418]
        mov ecx,dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x54],eax
        mov dword ptr [esp + 0x3c],ecx
        mov ecx,dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x10]
        mov edx,dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x58],ecx
        mov dword ptr [esp + 0x40],edx
        mov edx,dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x5c],edx
        mov eax,edi
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esp + 0x18]
        mov ecx,dword ptr [eax]
        mov dword ptr [esp + 0x8c],ecx
        mov ecx,dword ptr [edi]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x10]
        mov edx,dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x70],ecx
        mov dword ptr [esp + 0x90],edx
        mov edx,dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fsub dword ptr [esp + 0x14]
        mov eax,dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x74],edx
        mov dword ptr [esp + 0x94],eax
        mov eax,dword ptr [edi + 0x8]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x5c]
        fsub dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x78],eax
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x8c]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esp + 0x94]
        fadd dword ptr [esp + 0x18]
        mov ecx,dword ptr [ebx]
        mov dword ptr [esp + 0xa4],0x0
        and ecx,0x1
        mov dword ptr [esp + 0x9c],0x3b800000
        fstp dword ptr [esp + 0x94]
        mov dword ptr [esp + 0xa0],ecx
        mov dword ptr [esp + 0x48],0x3b800000
        fild qword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x80],0x3e2c0000
        mov dword ptr [esp + 0x64],0x3e2c0000
        lea esi,[esp + 0x38]
        mov edi,0x4
        fmul dword ptr ds:[0x55c6cc]
        fmul dword ptr ds:[0x55c61c]
        fld st(0)
        fadd dword ptr ds:[0x55c61c]
        fst dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x44]
        fadd dword ptr ds:[0x55c6c8]
        fst dword ptr [esp + 0x98]
        fstp dword ptr [esp + 0x7c]
    L_462b81:
        mov eax,dword ptr [esp + 0x2c]
        lea edx,[esp + 0xb4]
        push edx
        push esi
        push eax
        mov eax, 0x53c760
        call eax
        mov edx,dword ptr [esp + 0xc0]
        mov eax,dword ptr [esp + 0xc4]
        mov ecx,esi
        add esp,0xc
        add esi,0x1c
        dec edi
        mov dword ptr [ecx],edx
        mov edx,dword ptr [esp + 0xbc]
        mov dword ptr [ecx + 0x4],eax
        mov eax,dword ptr [esp + 0xd0]
        mov dword ptr [ecx + 0x8],edx
        mov dword ptr [esi - 0x20],eax
        jnz L_462b81
    L_462bc6:
        mov ecx,dword ptr ds:[0x5b1c18]
        mov eax,dword ptr [esp + 0x28]
        push -0x1
        push 0x0
        push ecx
        push 0x1
        lea edx,[esp + 0x40]
        push 0x4
        push edx
        push ebp
        call dword ptr [eax + 0xf0]
        mov ecx,dword ptr [ebx]
        add esp,0x1c
        inc ecx
        mov eax,ecx
        mov dword ptr [ebx],ecx
        cmp eax,0x6
        jnz L_462bfa
        mov dword ptr [ebx],0x0
    L_462bfa:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0xb0
        ret
    }
}
RE_HOOK(0x4628f0, draw_quad_line_4628f0, "81 ec b0 00 00 00");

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

// ---- Welle 15 (Paket w15_3)
// Spur des Objekts nachführen: Name 0x561128 suchen (0x541a60), Ziel per 0x42d0a0, Zustandsbits +0x18 (1, 2, 4),
// Zeit +0x160 gegen 0x55c308, Farbe +0x14c, Position nach +0x150. x87 bitgleich.
// FUNCTION: STTA 0x46a700
__declspec(naked) int __cdecl obj_track_update_46a700(void*) {
    __asm {
        sub esp, 0x78
        push esi
        mov esi, dword ptr [esp + 0x80]
        lea eax, [esp + 0x14]
        push edi
        mov edx, dword ptr [esi + 0x4]
        lea ecx, [esp + 0x40]
        push eax
        push ecx
        xor edi, edi
        push 0x561128
        push edx
        mov dword ptr [esp + 0x18], edi
        mov dword ptr [esi + 0x14c], 0xffff0000
        mov eax, 0x541a60
        call eax
        add esp, 0x10
        test eax, eax
        jz L46a9ab
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esp + 0x74]
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x2c], ecx
        lea eax, [esp + 0x10]
        lea ecx, [esp + 0x8]
        push eax
        mov dword ptr [esp + 0x34], edx
        push ecx
        mov ecx, dword ptr [esi]
        lea edx, [esp + 0x1c]
        lea eax, [esp + 0x24]
        push edx
        mov edx, dword ptr [ecx + 0x88]
        push eax
        lea eax, [esp + 0x38]
        push edx
        lea ecx, [esp + 0x48]
        push eax
        push ecx
        mov eax, 0x42d0a0
        call eax
        add esp, 0x1c
        test eax, eax
        mov eax, dword ptr [esp + 0x10]
        jz L46a7aa
        cmp eax, edi
        jz L46a802
    L46a7aa:
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c310]  // g_float_55c310
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c310]  // g_float_55c310
        mov edx, dword ptr [esi]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c310]  // g_float_55c310
        fstp dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [edx + 0x88]
        fld st(0)
        fmul st(0), st(1)
        fstp dword ptr [esp + 0x14]
        fstp st(0)
    L46a802:
        mov ecx, dword ptr [esp + 0x8]
        cmp ecx, edi
        jz L46a953
        cmp eax, edi
        jnz L46a953
        mov eax, dword ptr [ecx + 0x10]
        mov edx, dword ptr [esi + 0x15c]
        cmp eax, edx
        jnz L46a92e
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x14c], 0xff00ff00
        test al, 0x2
        jnz L46a8f4
        test al, 0x1
        jz L46a85e
        add ecx, 0x20
        lea eax, [esi + 0x184]
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        jmp L46a97c
    L46a85e:
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        fadd dword ptr [esi + 0x160]
        fst dword ptr [esi + 0x160]
        fcomp dword ptr ds:[0x55c308]  // x7_const_55c308
        fnstsw ax
        test ah, 0x41
        jnz L46a97c
        mov eax, 0x402450  // display_get
        call eax
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0xc], edx
        mov eax, 0x402450  // display_get
        call eax
        fld dword ptr [eax + 0x14]
        mov eax, dword ptr [esi + 0x18]
        lea ecx, [esi + 0x184]
        or al, 0x1
        mov dword ptr [esi + 0x18], eax
        mov eax, dword ptr [esp + 0x8]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x164], edi
        fst dword ptr [esi + 0x178]
        fstp dword ptr [esi + 0x180]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xc]
        mov edx, ecx
        mov dword ptr [esi + 0x168], edi
        mov dword ptr [esi + 0x16c], ecx
        mov dword ptr [esi + 0x170], edi
        mov dword ptr [esi + 0x174], edx
        mov dword ptr [esi + 0x17c], edi
        jmp L46a97c
    L46a8f4:
        test al, 0x4
        jz L46a97c
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        fadd dword ptr [esi + 0x160]
        fst dword ptr [esi + 0x160]
        fcomp dword ptr ds:[0x55c308]  // x7_const_55c308
        fnstsw ax
        test ah, 0x41
        jnz L46a97c
        mov edx, dword ptr [esi + 0x18]
        push esi
        and edx, 0xfffffffb
        mov dword ptr [esi + 0x18], edx
        mov eax, 0x46b7e0  // copy_fields_46b7e0
        call eax
        add esp, 0x4
        jmp L46a97c
    L46a92e:
        mov edx, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x15c], eax
        and edx, 0xfffffffc
        mov eax, edx
        mov dword ptr [esi + 0x18], edx
        test al, 0x4
        jz L46a976
        and al, 0xfb
        push esi
        mov dword ptr [esi + 0x18], eax
        mov eax, 0x46b7e0  // copy_fields_46b7e0
        call eax
        add esp, 0x4
        jmp L46a976
    L46a953:
        mov edx, dword ptr [esi + 0x18]
        and edx, 0xfffffffc
        mov eax, edx
        mov dword ptr [esi + 0x18], edx
        test al, 0x4
        jz L46a970
        and al, 0xfb
        push esi
        mov dword ptr [esi + 0x18], eax
        mov eax, 0x46b7e0  // copy_fields_46b7e0
        call eax
        add esp, 0x4
    L46a970:
        mov dword ptr [esi + 0x15c], edi
    L46a976:
        mov dword ptr [esi + 0x160], edi
    L46a97c:
        cmp dword ptr [esi + 0x14], edi
        jz L46a991
        mov dword ptr [esi + 0x14c], 0xffffffff
        pop edi
        pop esi
        add esp, 0x78
        ret
    L46a991:
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x24]
        add esi, 0x150
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [esi + 0x8], edx
    L46a9ab:
        pop edi
        pop esi
        add esp, 0x78
        ret
    }
}
RE_HOOK(0x46a700, obj_track_update_46a700, "83 ec 78 56 8b b4 24 80 00 00 00");

// Modus 1: Einträge mit 1.0 setzen, Bit 0 in +0x38, bei +0x14 = 1 Wert aus der Typtabelle skalieren (0x5402d0);
// sonst mit 0 setzen. Danach 0x46f570. x87 bitgleich (FILD qword).
// FUNCTION: STTA 0x46f280
__declspec(naked) int __cdecl spw_fade_set_46f280(void*, int) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x8
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov edi, 0x1
        cmp eax, edi
        jnz L46f37a
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x8]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        mov eax, 0x5405b0  // spw_entries_set_fields_flags_5405b0
        call eax
        mov ecx, dword ptr [esi + 0x38]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x1c
        or ecx, edi
        cmp eax, edi
        mov dword ptr [esi + 0x38], ecx
        jnz L46f364
        mov ecx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0x10]
        mov edi, dword ptr ds:[0x869d24]  // g_spw_types
        push ebp
        mov edx, dword ptr [ecx + 0x14]
        lea ebp, [eax + eax*4]
        lea eax, [eax + eax*8]
        mov dword ptr [esp + 0x10], 0x0
        lea edx, [edx + edx*2]
        mov dword ptr [esp + 0x18], ebp
        shl edx, 0x5
        mov ebp, dword ptr [ecx + 0xe0]
        mov edi, dword ptr [edx + edi*1 + 0x2c]
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [edi + eax*4 + 0x1c]
        mov dword ptr [esp + 0xc], eax
        mov eax, dword ptr [esp + 0x18]
        fild qword ptr [esp + 0xc]
        mov dword ptr [esp + 0x10], 0x0
        fdivr dword ptr [ebp + eax*4 + 0x8]
        lea eax, [edx + edx*8]
        pop ebp
        mov eax, dword ptr [edi + eax*4 + 0x1c]
        mov dword ptr [esp + 0x8], eax
        fsubr dword ptr ds:[0x55c30c]  // g_volume_max
        fild qword ptr [esp + 0x8]
        fmulp st(1), st(0)
        fmul dword ptr ds:[0x55c724]
        fst dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L46f355
        mov dword ptr [esp + 0x14], 0x0
    L46f355:
        mov eax, dword ptr [esp + 0x14]
        push eax
        push edx
        push ecx
        mov eax, 0x5402d0  // spw_field_set_float_scaled_5402d0
        call eax
        add esp, 0xc
    L46f364:
        push esi
        mov dword ptr [esi + 0x14], 0x0
        mov eax, 0x46f570
        call eax
        add esp, 0x4
        pop edi
        pop esi
        add esp, 0x8
        ret
    L46f37a:
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [esi + 0x8]
        push 0x0
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        mov eax, 0x5405b0  // spw_entries_set_fields_flags_5405b0
        call eax
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [esi + 0x8]
        push 0x0
        push eax
        push ecx
        mov eax, 0x5402d0  // spw_field_set_float_scaled_5402d0
        call eax
        mov eax, dword ptr [esi + 0x38]
        add esp, 0x28
        or eax, edi
        push esi
        mov dword ptr [esi + 0x38], eax
        mov eax, 0x46f570
        call eax
        add esp, 0x4
        pop edi
        pop esi
        add esp, 0x8
        ret
    }
}
RE_HOOK(0x46f280, spw_fade_set_46f280, "8b 44 24 08 83 ec 08");

// Gegenstück zu 0x46f280 mit vertauschten Feldern +0xc/+0x10 und gelöschtem Bit 0 in +0x38; danach 0x46f5e0 und bei
// +0x44 link_set_dir_488240. x87 bitgleich (FILD qword).
// FUNCTION: STTA 0x46f3c0
__declspec(naked) int __cdecl spw_fade_set_46f3c0(void*, int) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x8
        cmp eax, 0x1
        push esi
        mov esi, dword ptr [esp + 0x10]
        jnz L46f4a5
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [esi + 0x8]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        mov eax, 0x5405b0  // spw_entries_set_fields_flags_5405b0
        call eax
        mov ecx, dword ptr [esi + 0x38]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x1c
        and ecx, 0xfffffffe
        test eax, eax
        mov dword ptr [esi + 0x38], ecx
        jnz L46f49c
        mov ecx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0xc]
        push ebx
        push ebp
        mov edx, dword ptr [ecx + 0x14]
        push edi
        mov edi, dword ptr ds:[0x869d24]  // g_spw_types
        lea ebx, [eax + eax*4]
        lea edx, [edx + edx*2]
        lea eax, [eax + eax*8]
        shl edx, 0x5
        mov ebp, dword ptr [ecx + 0xe0]
        mov dword ptr [esp + 0x14], 0x0
        mov edi, dword ptr [edx + edi*1 + 0x2c]
        mov edx, dword ptr [esi + 0x10]
        mov eax, dword ptr [edi + eax*4 + 0x1c]
        mov dword ptr [esp + 0x10], eax
        lea eax, [edx + edx*8]
        fild qword ptr [esp + 0x10]
        mov eax, dword ptr [edi + eax*4 + 0x1c]
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x10], eax
        pop edi
        fdivr dword ptr [ebp + ebx*4 + 0x8]
        pop ebp
        pop ebx
        fsubr dword ptr ds:[0x55c30c]  // g_volume_max
        fild qword ptr [esp + 0x4]
        fmulp st(1), st(0)
        fmul dword ptr ds:[0x55c724]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L46f48d
        mov dword ptr [esp + 0x10], 0x0
    L46f48d:
        mov eax, dword ptr [esp + 0x10]
        push eax
        push edx
        push ecx
        mov eax, 0x5402d0  // spw_field_set_float_scaled_5402d0
        call eax
        add esp, 0xc
    L46f49c:
        mov dword ptr [esi + 0x14], 0x1
        jmp L46f4d9
    L46f4a5:
        mov ecx, dword ptr [esi + 0xc]
        mov edx, dword ptr [esi + 0x8]
        push 0x0
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        mov eax, 0x5405b0  // spw_entries_set_fields_flags_5405b0
        call eax
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x8]
        push 0x0
        push eax
        push ecx
        mov eax, 0x5402d0  // spw_field_set_float_scaled_5402d0
        call eax
        mov eax, dword ptr [esi + 0x38]
        add esp, 0x28
        and al, 0xfe
        mov dword ptr [esi + 0x38], eax
    L46f4d9:
        push esi
        mov eax, 0x46f5e0
        call eax
        mov esi, dword ptr [esi + 0x44]
        add esp, 0x4
        test esi, esi
        jz L46f4fb
        mov edx, dword ptr ds:[0x5d20fc]  // g_node_5d20fc
        push 0x0
        push esi
        push edx
        mov eax, 0x488240  // link_set_dir_488240
        call eax
        add esp, 0xc
    L46f4fb:
        pop esi
        add esp, 0x8
        ret
    }
}
RE_HOOK(0x46f3c0, spw_fade_set_46f3c0, "8b 44 24 08 83 ec 08");

// ---- Welle 16 (Paket w16_2): Strahl-Quads, naked asm nach der Disassembly

// Strahl-Quad für Eintrag arg3 (0x18 Byte) aus arg2 über Gerät+0xf0 zeichnen (x87 bitgleich).
// FUNCTION: STTA 0x461b70
__declspec(naked) int __cdecl draw_beam_quad_461b70(void* p, void* list, int i) {
    __asm {
        sub esp, 0xc0
        mov eax, dword ptr [esp + 0xc4]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5d0760  // DAT_005d0760
        mov edx, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x48], ebp
        mov eax, dword ptr [ebp + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xc4], 0xbf800000
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        push 0x5cee40  // DAT_005cee40
        mov esi, eax
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        mov ebx, eax
        lea edx, [esp + 0x3c]
        lea eax, [esp + 0xc0]
        push edx
        push eax
        push esi
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov ecx, dword ptr [esp + 0xf0]
        mov edi, dword ptr [esp + 0xec]
        lea edx, [ecx + ecx*2]
        lea ecx, [ecx + ecx*2 + 0xc]
        fld dword ptr [edi + edx*8 + 0x64]
        lea eax, [edi + edx*8]
        lea edx, [esp + 0x24]
        push edx
        fsub dword ptr [eax + 0x58]
        lea esi, [eax + 0x58]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x68]
        fsub dword ptr [eax + 0x5c]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x6c]
        fsub dword ptr [edi + ecx*8]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_461ebc
        mov eax, esi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x50], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x6c], ecx
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [eax + 0x8]
        lea ecx, [esp + 0x1c]
        mov dword ptr [esp + 0x58], eax
        mov eax, dword ptr [esi + 0x8]
        push ecx
        mov dword ptr [esp + 0x74], edx
        mov dword ptr [esp + 0x78], eax
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        add esp, 0x4
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd st, st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x74]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xac]
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        cdq
        mov ecx, 0x3
        mov dword ptr [esp + 0x2c], 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x3f460000
        mov dword ptr [esp + 0x60], 0x3f460000
        mov dword ptr [esp + 0x98], 0x3f800000
        mov dword ptr [esp + 0x7c], 0x3f800000
        lea esi, [esp + 0x50]
        mov ebp, 0x4
        mov eax, edx
        xor edx, edx
        div ecx
        mov dword ptr [esp + 0x28], edx
        fild qword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c6c4]  // DAT_0055c6c4
        fmul dword ptr ds:[0x55c454]  // DAT_0055c454
        fst dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c418]  // DAT_0055c418
        fst dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x94]
    L_461e7b:
        lea edx, [esp + 0xc4]
        push edx
        push esi
        push ebx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, esi
        add esp, 0xc
        add esi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xcc]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [edi + 0x14]
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [esi - 0x20], edx
        jnz L_461e7b
        mov ebp, dword ptr [esp + 0x44]
    L_461ebc:
        mov ecx, dword ptr [edi + 0x8]
        lea eax, [esp + 0x34]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0x48]
        push ecx
        push 0x1
        lea edx, [esp + 0x58]
        push 0x4
        push edx
        push ebp
        call dword ptr [eax + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x461b70, draw_beam_quad_461b70, "81 ec c0 00 00 00");

// Strahl-Quad für Eintrag arg3 (0x18 Byte) aus arg2 über Gerät+0xf0 zeichnen (x87 bitgleich).
// FUNCTION: STTA 0x464e30
__declspec(naked) int __cdecl draw_beam_quad_464e30(void* p, void* list, int i) {
    __asm {
        sub esp, 0xc0
        mov eax, dword ptr [esp + 0xc4]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5d0760  // DAT_005d0760
        mov edx, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x48], ebp
        mov eax, dword ptr [ebp + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xc4], 0xbf800000
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        push 0x5cee40  // DAT_005cee40
        mov esi, eax
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        mov ebx, eax
        lea edx, [esp + 0x3c]
        lea eax, [esp + 0xc0]
        push edx
        push eax
        push esi
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov ecx, dword ptr [esp + 0xf0]
        mov edi, dword ptr [esp + 0xec]
        lea edx, [ecx + ecx*2]
        lea ecx, [ecx + ecx*2 + 0xf]
        fld dword ptr [edi + edx*8 + 0x80]
        lea eax, [edi + edx*8]
        lea edx, [esp + 0x24]
        push edx
        fsub dword ptr [eax + 0x74]
        lea esi, [eax + 0x74]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x84]
        fsub dword ptr [edi + ecx*8]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x88]
        fsub dword ptr [eax + 0x7c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_465185
        mov eax, esi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x50], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x6c], ecx
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [eax + 0x8]
        lea ecx, [esp + 0x1c]
        mov dword ptr [esp + 0x58], eax
        mov eax, dword ptr [esi + 0x8]
        push ecx
        mov dword ptr [esp + 0x74], edx
        mov dword ptr [esp + 0x78], eax
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        add esp, 0x4
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd st, st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x74]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xac]
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        cdq
        mov ecx, 0x3
        mov dword ptr [esp + 0x2c], 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x3f460000
        mov dword ptr [esp + 0x60], 0x3f460000
        mov dword ptr [esp + 0x98], 0x3f800000
        mov dword ptr [esp + 0x7c], 0x3f800000
        lea esi, [esp + 0x50]
        mov ebp, 0x4
        mov eax, edx
        xor edx, edx
        div ecx
        mov dword ptr [esp + 0x28], edx
        fild qword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c6c4]  // DAT_0055c6c4
        fmul dword ptr ds:[0x55c454]  // DAT_0055c454
        fst dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c418]  // DAT_0055c418
        fst dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x94]
    L_465144:
        lea edx, [esp + 0xc4]
        push edx
        push esi
        push ebx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, esi
        add esp, 0xc
        add esi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xcc]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [edi + 0x2c]
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [esi - 0x20], edx
        jnz L_465144
        mov ebp, dword ptr [esp + 0x44]
    L_465185:
        mov ecx, dword ptr [edi + 0xc]
        lea eax, [esp + 0x34]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0x48]
        push ecx
        push 0x1
        lea edx, [esp + 0x58]
        push 0x4
        push edx
        push ebp
        call dword ptr [eax + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x464e30, draw_beam_quad_464e30, "81 ec c0 00 00 00");

// Strahl-Quad aus q über Gerät+0xf0 zeichnen (x87 bitgleich).
// FUNCTION: STTA 0x467100
__declspec(naked) int __cdecl draw_beam_quad_467100(void* p, void* q) {
    __asm {
        sub esp, 0xc0
        mov eax, dword ptr [esp + 0xc4]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5d0760  // DAT_005d0760
        mov edx, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x48], ebp
        mov eax, dword ptr [ebp + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xc4], 0xbf800000
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        push 0x5cee40  // DAT_005cee40
        mov esi, eax
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        mov ebx, eax
        lea edx, [esp + 0x3c]
        lea eax, [esp + 0xc0]
        push edx
        push eax
        push esi
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov esi, dword ptr [esp + 0xec]
        lea ecx, [esp + 0x24]
        push ecx
        fld dword ptr [esi + 0x28]
        fsub dword ptr [esi + 0x1c]
        lea edi, [esi + 0x1c]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x2c]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x30]
        fsub dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_46743b
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x50], eax
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x54], ecx
        mov ecx, dword ptr [edi + 0x4]
        mov edx, dword ptr [edx + 0x8]
        lea eax, [esp + 0x1c]
        mov dword ptr [esp + 0x58], edx
        mov edx, dword ptr [edi + 0x8]
        push eax
        mov dword ptr [esp + 0x74], ecx
        mov dword ptr [esp + 0x78], edx
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        add esp, 0x4
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd st, st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x74]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xac]
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        cdq
        mov ecx, 0x3
        mov dword ptr [esp + 0x2c], 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x3f060000
        mov dword ptr [esp + 0x60], 0x3f060000
        mov dword ptr [esp + 0x98], 0x3f440000
        mov dword ptr [esp + 0x7c], 0x3f440000
        lea edi, [esp + 0x50]
        mov ebp, 0x4
        mov eax, edx
        xor edx, edx
        div ecx
        mov dword ptr [esp + 0x28], edx
        fild qword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c6c4]  // DAT_0055c6c4
        fmul dword ptr ds:[0x55c454]  // DAT_0055c454
        fst dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c418]  // DAT_0055c418
        fst dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x94]
    L_4673f9:
        lea edx, [esp + 0xc4]
        push edx
        push edi
        push ebx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xcc]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_4673f9
        mov ebp, dword ptr [esp + 0x44]
    L_46743b:
        mov eax, dword ptr [esi + 0xc]
        lea edx, [esp + 0x34]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0x48]
        push eax
        push 0x1
        lea ecx, [esp + 0x58]
        push 0x4
        push ecx
        push ebp
        call dword ptr [edx + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x467100, draw_beam_quad_467100, "81 ec c0 00 00 00");

// Strahl-Quad aus q über Gerät+0xf0 zeichnen (x87 bitgleich).
// FUNCTION: STTA 0x467c50
__declspec(naked) int __cdecl draw_beam_quad_467c50(void* p, void* q) {
    __asm {
        sub esp, 0xc0
        mov eax, dword ptr [esp + 0xc4]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5d0760  // DAT_005d0760
        mov edx, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x48], ebp
        mov eax, dword ptr [ebp + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xc4], 0xbf800000
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        push 0x5cee40  // DAT_005cee40
        mov esi, eax
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        mov ebx, eax
        lea edx, [esp + 0x3c]
        lea eax, [esp + 0xc0]
        push edx
        push eax
        push esi
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov esi, dword ptr [esp + 0xec]
        lea ecx, [esp + 0x24]
        push ecx
        fld dword ptr [esi + 0x30]
        fsub dword ptr [esi + 0x24]
        lea edi, [esi + 0x30]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x34]
        fsub dword ptr [esi + 0x28]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x38]
        fsub dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_467f8b
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x50], eax
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x54], ecx
        mov ecx, dword ptr [edi + 0x4]
        mov edx, dword ptr [edx + 0x8]
        lea eax, [esp + 0x1c]
        mov dword ptr [esp + 0x58], edx
        mov edx, dword ptr [edi + 0x8]
        push eax
        mov dword ptr [esp + 0x74], ecx
        mov dword ptr [esp + 0x78], edx
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        add esp, 0x4
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]  // DAT_0055c398
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd st, st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x74]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c34c]  // const_55c34c
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xac]
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        cdq
        mov ecx, 0x3
        mov dword ptr [esp + 0x2c], 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x3f060000
        mov dword ptr [esp + 0x60], 0x3f060000
        mov dword ptr [esp + 0x98], 0x3f440000
        mov dword ptr [esp + 0x7c], 0x3f440000
        lea edi, [esp + 0x50]
        mov ebp, 0x4
        mov eax, edx
        xor edx, edx
        div ecx
        mov dword ptr [esp + 0x28], edx
        fild qword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c6c4]  // DAT_0055c6c4
        fmul dword ptr ds:[0x55c454]  // DAT_0055c454
        fst dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c418]  // DAT_0055c418
        fst dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x94]
    L_467f49:
        lea edx, [esp + 0xc4]
        push edx
        push edi
        push ebx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xcc]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_467f49
        mov ebp, dword ptr [esp + 0x44]
    L_467f8b:
        mov eax, dword ptr [esi + 0xc]
        lea edx, [esp + 0x34]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0x48]
        push eax
        push 0x1
        lea ecx, [esp + 0x58]
        push 0x4
        push ecx
        push ebp
        call dword ptr [edx + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x467c50, draw_beam_quad_467c50, "81 ec c0 00 00 00");

// Strahl-Viereck um die Linie line (6 Floats) über die Zeichenfunktion +0xf0 ausgeben, timer um frame_seconds_avg
// weiterzählen; ab a5 - 1.0 Treffer (0x4a5280), Knoten q[0x16] freigeben, Effekt über 0x538f00 und Ton 0x265 bis 0x269.
// Rückgabe: EAX beim RET (wie das Original). x87 bitgleich, darum naked asm nach der Disassembly.
// FUNCTION: STTA 0x460cb0
__declspec(naked) int __cdecl beam_quad_draw_expire_460cb0(void* p, float* line, float* timer, int a4, unsigned a5,
                                                           int* q) {
    __asm {
        sub esp, 0xd8
        mov eax, dword ptr [esp + 0xe4]
        push ebx
        push ebp
        push esi
        fld dword ptr [eax]
        push edi
        mov eax, 0x54dd50  // __ftol
        call eax
        mov ecx, dword ptr [esp + 0xec]
        mov ebx, eax
        push 0x5d0760  // DAT_005d0760
        mov edx, dword ptr [ecx + 0x8]
        mov eax, dword ptr [edx + 0x10]
        mov ebp, dword ptr [eax + 0x50]
        mov ecx, dword ptr [ebp + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0xb8], 0x0
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0xc0], 0xbf800000
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        push 0x5cee40  // DAT_005cee40
        mov esi, eax
        mov eax, 0x53c8f0  // stack_top_53c8f0
        call eax
        mov dword ptr [esp + 0x48], eax
        lea eax, [esp + 0x38]
        lea ecx, [esp + 0xbc]
        push eax
        push ecx
        push esi
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov esi, dword ptr [esp + 0x104]
        lea edx, [esp + 0x24]
        push edx
        fld dword ptr [esi + 0xc]
        fsub dword ptr [esi]
        lea edi, [esi + 0xc]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x14]
        fsub dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_460fab
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c418]  // DAT_0055c418
        mov eax, esi
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c418]  // DAT_0055c418
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x4c], ecx
        mov ecx, dword ptr [esi]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c418]  // DAT_0055c418
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x68], ecx
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x6c], edx
        mov dword ptr [esp + 0x54], eax
        mov eax, dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x14]
        mov ecx, edi
        mov dword ptr [esp + 0x70], eax
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x18]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0xa0], edx
        mov edx, edi
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x68]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0xa4], eax
        mov eax, dword ptr [edx]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x14]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x84], eax
        mov dword ptr [esp + 0xa8], ecx
        mov ecx, dword ptr [edx + 0x4]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x18]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x88], ecx
        mov dword ptr [esp + 0x8c], edx
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0xa0]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0xa4]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x18]
        shr ebx, 0x2
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x2c], 0x0
        fstp dword ptr [esp + 0xa8]
        fild qword ptr [esp + 0x28]
        mov dword ptr [esp + 0x74], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0xac], 0x3efc0000
        mov dword ptr [esp + 0x90], 0x3efc0000
        fmul dword ptr ds:[0x55c6b8]  // DAT_0055c6b8
        lea esi, [esp + 0x4c]
        mov ebx, 0x4
        fmul dword ptr ds:[0x55c61c]  // DAT_0055c61c
        fst dword ptr [esp + 0xb0]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c6b4]  // DAT_0055c6b4
        fst dword ptr [esp + 0x94]
        fstp dword ptr [esp + 0x78]
    L_460f69:
        mov ecx, dword ptr [esp + 0x40]
        lea eax, [esp + 0xc0]
        push eax
        push esi
        push ecx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov eax, dword ptr [esp + 0xcc]
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, esi
        add esp, 0xc
        add esi, 0x1c
        dec ebx
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xc8]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov dword ptr [esi - 0x20], 0xffffffff
        jnz L_460f69
    L_460fab:
        mov ecx, dword ptr [esp + 0xf8]
        mov eax, dword ptr [esp + 0x3c]
        xor ebx, ebx
        push -0x1
        push ebx
        push ecx
        push 0x1
        lea edx, [esp + 0x54]
        push 0x4
        push edx
        push ebp
        call dword ptr [eax + 0xf0]
        add esp, 0x1c
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        fmul dword ptr ds:[0x55c6b0]  // DAT_0055c6b0
        mov eax, dword ptr [esp + 0xf4]
        mov ecx, dword ptr [esp + 0xfc]
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x2c], ebx
        fadd dword ptr [eax]
        fst dword ptr [eax]
        fild qword ptr [esp + 0x28]
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 0x1
        jnz L_4610fc
        mov esi, dword ptr [esp + 0x100]
        lea edx, [esp + 0x1c]
        push ebx
        push edx
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi]
        push edi
        push ebx
        push eax
        push ecx
        mov eax, 0x4a5280  // FUN_004a5280
        call eax
        mov edx, dword ptr [esi + 0x58]
        push edx
        mov eax, 0x492030  // node_release_492030
        call eax
        add esp, 0x1c
        mov dword ptr [esi + 0x58], ebx
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [edi + 0x4]
        mov edx, dword ptr [edi + 0x8]
        push 0x180888
        push ebx
        mov dword ptr [esp + 0xd4], eax
        push 0x3f800000
        push 0x40400000
        lea eax, [esp + 0xdc]
        push 0x40400000
        push eax
        push 0x1a
        mov dword ptr [esp + 0xf4], ebx
        mov dword ptr [esp + 0xf8], ebx
        mov dword ptr [esp + 0xfc], ebx
        mov dword ptr [esp + 0xec], ecx
        mov dword ptr [esp + 0xf0], edx
        mov eax, 0x4febf0  // table_5bb148_int
        call eax
        add esp, 0x4
        push eax
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x538f00  // list_d0_add_entry_538f00
        call eax
        mov ecx, dword ptr [esi + 0x4]
        add esp, 0x20
        test byte ptr [ecx + 0x18], 0x4
        jz L_4610d6
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        cdq
        mov ecx, 0x3
        idiv ecx
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x20
        push eax
        add edx, 0x267
        push edx
        mov eax, 0x4f4870  // FUN_004f4870
        call eax
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xd8
        ret
    L_4610d6:
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        and eax, 0x80000001
        jns L_4610e7
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4610e7:
        mov ecx, dword ptr [esi + 0x4]
        add eax, 0x265
        add ecx, 0x20
        push ecx
        push eax
        mov eax, 0x4f4870  // FUN_004f4870
        call eax
        add esp, 0x8
    L_4610fc:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xd8
        ret
    }
}
RE_HOOK(0x460cb0, beam_quad_draw_expire_460cb0, "81 ec d8 00 00 00");

// Strahl-Slot i von obj fortschreiben (wenn obj[i+0xe] aktiv): alten Strahl über 0x464e30 löschen, Länge wachsen
// lassen, Effekte über 0x538f00, am Ziel (0x42d5d0) oder bei Reichweite abschalten, Nachricht 0x23e, Bildzähler
// obj[0x5a] modulo 5. Rückgabe: EAX beim RET (wie das Original). x87 bitgleich, darum naked asm nach der Disassembly.
// FUNCTION: STTA 0x464a20
__declspec(naked) int __cdecl beam_slot_update_464a20(void* a, int* obj, int i) {
    __asm {
        sub esp, 0xb8
        push ebx
        push esi
        mov esi, dword ptr [esp + 0xc8]
        push edi
        mov edi, dword ptr [esp + 0xd0]
        mov eax, dword ptr [esi + edi*4 + 0x38]
        test eax, eax
        jz L_464e19
        mov eax, dword ptr [esi + edi*4 + 0x150]
        test eax, eax
        jz L_464a6b
        mov eax, dword ptr [esp + 0xc8]
        push edi
        push esi
        push eax
        mov eax, 0x464e30  // FUN_00464e30
        call eax
        add esp, 0xc
        mov dword ptr [esi + edi*4 + 0x150], 0x0
    L_464a6b:
        mov ecx, dword ptr [esi + edi*4 + 0xec]
        push ebp
        push ecx
        mov eax, 0x49ad60  // send_11a_49ad60
        call eax
        mov dword ptr [esp + 0x20], eax
        mov eax, 0x533f00  // frame_seconds_get
        call eax
        fstp dword ptr [esp + 0x50]
        lea edx, [edi + edi*2]
        lea ebx, [esi + edx*8]
        fld dword ptr [ebx + 0x80]
        fsub dword ptr [ebx + 0x74]
        lea eax, [ebx + 0x80]
        lea ebp, [ebx + 0x74]
        mov dword ptr [esp + 0x4c], eax
        lea eax, [edi + edi*2 + 0xf]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [ebx + 0x84]
        fsub dword ptr [esi + eax*8]
        lea eax, [esi + eax*8]
        mov ecx, ebp
        mov dword ptr [esp + 0x54], eax
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x64], edx
        mov edx, ebp
        mov eax, dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebx + 0x88]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x6c], ecx
        fsub dword ptr [ebx + 0x7c]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x80], eax
        lea eax, [esp + 0x14]
        mov dword ptr [esp + 0x84], ecx
        mov edx, dword ptr [edx + 0x8]
        push eax
        fstp dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x8c], edx
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esi + edi*4 + 0x60]
        fmul dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x58]
        add esp, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + edi*4 + 0x60]
        fmul dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x34], 0x0
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + edi*4 + 0x60]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ebp]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx]
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x20], edx
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x24], eax
        fstp dword ptr [esp + 0x68]
        mov edx, dword ptr [esi + 0x30]
        mov ecx, dword ptr [esp + 0x68]
        lea eax, [esp + 0x54]
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x168]
        push 0x180a88
        push eax
        mov dword ptr [esp + 0x30], ecx
        push 0x3f800000
        mov dword ptr [esp + 0x44], 0x3f800000
        mov eax, dword ptr [esi + edx*4 + 0x18]
        push 0x3e99999a
        lea ecx, [esp + 0x30]
        push 0x3e99999a
        push ecx
        push eax
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x538f00  // list_d0_add_entry_538f00
        call eax
        mov eax, dword ptr [esi + edi*4 + 0x174]
        xor ebx, ebx
        add esp, 0x20
        cmp eax, ebx
        jz L_464be8
        lea ecx, [esp + 0x60]
        push ecx
        push eax
        mov eax, 0x53f260  // copy3_to_28_53f260
        call eax
        add esp, 0x8
    L_464be8:
        mov ebp, dword ptr [esp + 0x1c]
        cmp ebp, ebx
        jz L_464c53
        lea edx, [esp + 0x3c]
        push ebx
        lea eax, [esi + edi*4 + 0x100]
        push edx
        push eax
        push ebp
        mov eax, 0x42d5d0  // FUN_0042d5d0
        call eax
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x70]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x74]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        faddp st(1), st
        fstp dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x2c]
        push ecx
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        add esp, 0x14
        jmp L_464c6f
    L_464c53:
        fld dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
    L_464c6f:
        fcomp dword ptr ds:[0x55c6c0]  // DAT_0055c6c0
        fnstsw ax
        test ah, 0x1
        jz L_464d15
        mov dword ptr [esi + edi*4 + 0x60], ebx
        mov dword ptr [esi + edi*4 + 0x38], ebx
        mov eax, dword ptr [esi + edi*4 + 0x174]
        cmp eax, ebx
        jz L_464ca3
        push eax
        mov eax, 0x53f1f0  // node_move_children_and_requeue_53f1f0
        call eax
        add esp, 0x4
        mov dword ptr [esi + edi*4 + 0x174], ebx
    L_464ca3:
        cmp ebp, ebx
        jz L_464db7
        mov edx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x38], 0x3f800000
        mov eax, dword ptr [edx + 0xcc]
        push ebp
        push edi
        push 0x23e
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
        push 0x180888
        push ebx
        push 0x40400000
        push 0x3fcccccd
        push 0x3fcccccd
        jmp L_464da0
    L_464d15:
        fld dword ptr [esi + edi*4 + 0x60]
        fld dword ptr [esi + edi*4 + 0x4c]
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fcompp
        fnstsw ax
        test ah, 0x1
        jz L_464db7
        mov dword ptr [esi + edi*4 + 0x60], ebx
        mov dword ptr [esi + edi*4 + 0x38], ebx
        mov eax, dword ptr [esi + edi*4 + 0x174]
        cmp eax, ebx
        jz L_464d53
        push eax
        mov eax, 0x53f1f0  // node_move_children_and_requeue_53f1f0
        call eax
        add esp, 0x4
        mov dword ptr [esi + edi*4 + 0x174], ebx
    L_464d53:
        mov eax, dword ptr [esp + 0x48]
        push 0x180888
        push ebx
        push 0x40400000
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 0x4]
        mov eax, dword ptr [eax + 0x8]
        push 0x3f800000
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x48], 0x3f800000
        push 0x3f800000
    L_464da0:
        mov edx, dword ptr [esi + 0x14]
        lea ecx, [esp + 0x34]
        push ecx
        push edx
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x538f00  // list_d0_add_entry_538f00
        call eax
        add esp, 0x20
    L_464db7:
        fld dword ptr [esp + 0x4c]
        fmul dword ptr ds:[0x55c4c4]  // DAT_0055c4c4
        pop ebp
        fadd dword ptr [esi + edi*4 + 0x60]
        fstp dword ptr [esi + edi*4 + 0x60]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x170]
        fcom dword ptr ds:[0x55c33c]  // g_float_55c33c
        fst dword ptr [esi + 0x170]
        fnstsw ax
        test ah, 0x41
        jnz L_464e17
        mov ecx, dword ptr [esi + 0x168]
        fsub dword ptr ds:[0x55c33c]  // g_float_55c33c
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x168], ecx
        cmp eax, 0x5
        fstp dword ptr [esi + 0x170]
        jnz L_464e19
        mov dword ptr [esi + 0x168], ebx
        pop edi
        pop esi
        pop ebx
        add esp, 0xb8
        ret
    L_464e17:
        fstp st(0)
    L_464e19:
        pop edi
        pop esi
        pop ebx
        add esp, 0xb8
        ret
    }
}
RE_HOOK(0x464a20, beam_slot_update_464a20, "81 ec b8 00 00 00");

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

// ---- Welle 20, Paket w20_2 (0x46a9c0): große Funktion als naked asm 1:1
namespace {
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const screen_ray_dir_481330 = re::orig<float* __cdecl(float px, float py, float* out)>(0x481330);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const chain_491e60 = re::orig<int __cdecl(void* p)>(0x491e60);
}  // namespace

// Zeichnet die Anzeige des Objekts obj (zweites Argument) über das Gerät aus ctx+0x50 (ctx = erstes Argument): Quads
// mit den Farben obj+0x134/+0x138/+0x14c, blinkender Rahmen (obj+0x140/+0x144, Bit 0x10 in obj+0x18, Schritt aus
// frame_seconds_avg), zweimal 9 Linien über screen_ray_dir_481330, die Werte obj+0x158/+0x150/+0x15c/+0x1a0/+0x154 als
// Text ("%04.04f", string_draw_5386a0), Balken nach first_value_46b8f0(*obj), bei (obj+0x18 & 3) == 1 Rahmen obj+0x164
// bis +0x180 aufziehen bzw. am Ende Bits 6 setzen und Nachricht 0x216 an send_11a_49ad60(obj+0x15c). Rückgabe: EAX wie
// im Original. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger und Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x46a9c0
__declspec(naked) int __cdecl panel_draw_46a9c0(void* /*ctx*/, void* /*obj*/) {
    __asm {
        sub esp, 0x10c
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [display_get]
        mov eax, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x38], eax
        call dword ptr [display_get]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c308]
        mov ecx, dword ptr [eax + 0x14]
        mov edx, dword ptr [esp + 0x120]
        mov dword ptr [esp + 0x3c], ecx
        mov esi, dword ptr [esp + 0x124]
        mov eax, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x34], 0x3f800000
        fst dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c308]
        mov ecx, dword ptr [eax + 0x10]
        mov ebx, dword ptr [esp + 0x2c]
        mov ebp, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c714]
        mov edi, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x3f800000
        mov dword ptr [esp + 0x94], 0x3f800000
        mov dword ptr [esp + 0x98], 0x3f800000
        mov dword ptr [esp + 0xb0], 0x3f800000
        fst dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c550]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c710]
        mov dword ptr [esp + 0xb4], 0x0
        lea eax, dword ptr [esp + 0x4c]
        mov ecx, 0x4
        fst dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c52c]
        fstp dword ptr [esp + 0x14]
    L_46aab2:
        lea edx, dword ptr [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebp
        mov edx, dword ptr [esi + 0x14c]
        mov dword ptr [eax - 0x1c], edx
        jnz L_46aab2
        fld dword ptr [esp + 0x50]
        fsub st, st(1)
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x6c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x88]
        fadd st, st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0xa4]
        fadd st, st(1)
        fstp dword ptr [esp + 0xa4]
        fstp st
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x134]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c70c]
        add esp, 0x14
        lea eax, dword ptr [esp + 0x4c]
        mov ecx, 0x4
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c708]
        fstp dword ptr [esp + 0x14]
    L_46ab8a:
        lea edx, dword ptr [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebp
        mov dword ptr [eax - 0x1c], 0xff000000
        jnz L_46ab8a
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x138]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        lea eax, dword ptr [esp + 0x4c]
        mov ecx, 0x4
    L_46ac08:
        lea edx, dword ptr [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebp
        mov dword ptr [eax - 0x1c], 0xff000000
        jnz L_46ac08
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x138]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        lea eax, dword ptr [esp + 0x4c]
        mov ecx, 0x4
    L_46ac86:
        lea edx, dword ptr [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebp
        mov dword ptr [eax - 0x1c], 0xff000000
        jnz L_46ac86
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0xa8]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x138]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        lea eax, dword ptr [esp + 0x4c]
        mov ecx, 0x4
    L_46ad04:
        lea edx, dword ptr [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebp
        mov dword ptr [eax - 0x1c], 0xff000000
        jnz L_46ad04
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0xa8]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x138]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        fld dword ptr [esp + 0x50]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esp + 0xcc]
        add esp, 0x14
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x34], 0x3f800000
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c360]
        fstp dword ptr [esp + 0x14]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c688]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x18]
        mov edx, dword ptr [esi + 0x140]
        test cl, 0x10
        mov edi, edx
        jz L_46ae22
        and edi, 0xff
        sub edi, eax
        cmp edi, 0x20
        jnc L_46ae03
        and ecx, 0xffffffef
        mov dword ptr [esi + 0x144], 0xffe0ffe0
        mov dword ptr [esi + 0x140], 0xff20e020
        mov dword ptr [esi + 0x18], ecx
        jmp L_46ae6b
    L_46ae03:
        mov edi, dword ptr [esi + 0x144]
        mov ecx, eax
        shl ecx, 0x10
        add ecx, eax
        add edi, ecx
        sub edx, ecx
        mov dword ptr [esi + 0x144], edi
        mov dword ptr [esi + 0x140], edx
        jmp L_46ae6b
    L_46ae22:
        and edi, 0xff
        add edi, eax
        cmp edi, 0xe0
        jbe L_46ae4e
        or ecx, 0x10
        mov dword ptr [esi + 0x144], 0xff20e020
        mov dword ptr [esi + 0x140], 0xffe0ffe0
        mov dword ptr [esi + 0x18], ecx
        jmp L_46ae6b
    L_46ae4e:
        mov ecx, eax
        shl ecx, 0x10
        add ecx, eax
        mov eax, dword ptr [esi + 0x144]
        sub eax, ecx
        add ecx, edx
        mov dword ptr [esi + 0x144], eax
        mov dword ptr [esi + 0x140], ecx
    L_46ae6b:
        mov ebp, dword ptr [esp + 0x30]
        mov edi, dword ptr [esp + 0x2c]
        mov ebx, dword ptr [esp + 0x34]
        xor ecx, ecx
        lea eax, dword ptr [esp + 0x4c]
    L_46ae7d:
        lea edx, dword ptr [eax + 0x4]
        cmp ecx, 0x2
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ebx
        jnc L_46ae95
        mov edx, dword ptr [esi + 0x140]
        jmp L_46ae9b
    L_46ae95:
        mov edx, dword ptr [esi + 0x144]
    L_46ae9b:
        mov dword ptr [eax], edx
        inc ecx
        add eax, 0x1c
        cmp ecx, 0x4
        jc L_46ae7d
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        push 0x0
        push 0x1
        push 0x4
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0xb4]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        lea ecx, dword ptr [esp + 0x54]
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        xor ecx, ecx
        lea eax, dword ptr [esp + 0x4c]
    L_46af04:
        lea edx, dword ptr [eax + 0x4]
        cmp ecx, 0x2
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ebx
        jnc L_46af1c
        mov edx, dword ptr [esi + 0x140]
        jmp L_46af22
    L_46af1c:
        mov edx, dword ptr [esi + 0x144]
    L_46af22:
        mov dword ptr [eax], edx
        inc ecx
        add eax, 0x1c
        cmp ecx, 0x4
        jc L_46af04
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        push 0x0
        push 0x1
        push 0x4
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0xb4]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        lea ecx, dword ptr [esp + 0x54]
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        fld dword ptr [esp + 0x50]
        fmul dword ptr ds:[0x55c4a8]
        add esp, 0x14
        xor ecx, ecx
        lea eax, dword ptr [esp + 0x4c]
        fst dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x30]
        mov ebp, dword ptr [esp + 0x30]
    L_46afa1:
        lea edx, dword ptr [eax + 0x4]
        cmp ecx, 0x2
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ebx
        jnc L_46afb9
        mov edx, dword ptr [esi + 0x140]
        jmp L_46afbf
    L_46afb9:
        mov edx, dword ptr [esi + 0x144]
    L_46afbf:
        mov dword ptr [eax], edx
        inc ecx
        add eax, 0x1c
        cmp ecx, 0x4
        jc L_46afa1
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        push 0x0
        push 0x1
        push 0x4
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0xb4]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0xb4]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        lea ecx, dword ptr [esp + 0x54]
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        xor ecx, ecx
        lea eax, dword ptr [esp + 0x4c]
    L_46b028:
        lea edx, dword ptr [eax + 0x4]
        cmp ecx, 0x2
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ebx
        jnc L_46b040
        mov edx, dword ptr [esi + 0x140]
        jmp L_46b046
    L_46b040:
        mov edx, dword ptr [esi + 0x144]
    L_46b046:
        mov dword ptr [eax], edx
        inc ecx
        add eax, 0x1c
        cmp ecx, 0x4
        jc L_46b028
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        push 0x0
        push 0x1
        push 0x4
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0xb4]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0xb4]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        lea ecx, dword ptr [esp + 0x54]
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr ds:[0x55c704]
        add esp, 0x14
        mov dword ptr [esp + 0xc0], 0xff60ff60
        mov ebx, 0x9
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c700]
        fst dword ptr [esp + 0xc4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c360]
        fst dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0xbc]
        fst dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x40]
        mov ebp, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x28]
    L_46b112:
        mov edi, dword ptr [esp + 0x18]
        lea edx, dword ptr [esp + 0xd4]
        push edx
        push ebp
        push edi
        call dword ptr [screen_ray_dir_481330]
        mov ecx, dword ptr [esp + 0x34]
        lea eax, dword ptr [esp + 0xd4]
        push eax
        push ecx
        push edi
        call dword ptr [screen_ray_dir_481330]
        mov edx, dword ptr [esp + 0x38]
        push 0x0
        mov eax, dword ptr [edx + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        lea ecx, dword ptr [esp + 0xdc]
        push ecx
        lea ecx, dword ptr [esp + 0xe8]
        push ecx
        lea ecx, dword ptr [esp + 0xf8]
        push ecx
        push eax
        call dword ptr [edx + 0xe8]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esp + 0x50]
        add esp, 0x2c
        dec ebx
        fstp dword ptr [esp + 0x18]
        jnz L_46b112
        fld dword ptr [esp + 0x44]
        fsub dword ptr [esp + 0xbc]
        mov edx, dword ptr [esp + 0xc4]
        mov ebx, 0x9
        mov dword ptr [esp + 0x18], edx
        fst dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x40]
        mov ebp, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x28]
    L_46b1a3:
        mov edi, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0xd4]
        push eax
        push ebp
        push edi
        call dword ptr [screen_ray_dir_481330]
        mov edx, dword ptr [esp + 0x34]
        lea ecx, dword ptr [esp + 0xd4]
        push ecx
        push edx
        push edi
        call dword ptr [screen_ray_dir_481330]
        mov eax, dword ptr [esp + 0x38]
        push 0x0
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        lea ecx, dword ptr [esp + 0xdc]
        push ecx
        lea ecx, dword ptr [esp + 0xe8]
        push ecx
        lea ecx, dword ptr [esp + 0xf8]
        push ecx
        push eax
        call dword ptr [edx + 0xe8]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esp + 0x50]
        add esp, 0x2c
        dec ebx
        fstp dword ptr [esp + 0x18]
        jnz L_46b1a3
        fld dword ptr [esi + 0x158]
        sub esp, 0x8
        lea edx, dword ptr [esp + 0xe8]
        fstp qword ptr [esp]
        push 0x565584
        push edx
        call dword ptr [crt_sprintf]
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c5c0]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0xe0]
        fadd dword ptr ds:[0x55c30c]
        push 0xff60ff60
        push 0x3f800000
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr ds:[0x55c5c0]
        mov edi, dword ptr [esp + 0x4c]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x20]
        push eax
        push edi
        push ecx
        call dword ptr [global_5b1910_get]
        mov ebx, dword ptr [esp + 0x134]
        push eax
        mov edx, dword ptr [ebx + 0x8]
        mov eax, dword ptr [edx + 0x10]
        push eax
        call dword ptr [string_draw_5386a0]
        fld dword ptr [esi + 0x150]
        add esp, 0x14
        lea ecx, dword ptr [esp + 0xe8]
        fstp qword ptr [esp]
        push 0x565584
        push ecx
        call dword ptr [crt_sprintf]
        fld dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c3f0]
        add esp, 0x10
        lea eax, dword ptr [esp + 0xe0]
        push 0xff60ff60
        push 0x3f800000
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        push edx
        push edi
        push eax
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [ebx + 0x8]
        push eax
        mov edx, dword ptr [ecx + 0x10]
        push edx
        call dword ptr [string_draw_5386a0]
        mov eax, dword ptr [esi + 0x15c]
        lea ecx, dword ptr [esp + 0xfc]
        push eax
        push 0x56557c
        push ecx
        call dword ptr [crt_sprintf]
        fld dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c3f0]
        add esp, 0x28
        lea eax, dword ptr [esp + 0xe0]
        push 0xff60ff60
        push 0x3f800000
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        push edx
        push edi
        push eax
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [ebx + 0x8]
        push eax
        mov edx, dword ptr [ecx + 0x10]
        push edx
        call dword ptr [string_draw_5386a0]
        fld dword ptr [esi + 0x1a0]
        fmul dword ptr ds:[0x55c6fc]
        add esp, 0x14
        lea eax, dword ptr [esp + 0xe8]
        fstp qword ptr [esp]
        push 0x565584
        push eax
        call dword ptr [crt_sprintf]
        fld dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c3f0]
        add esp, 0x10
        lea edx, dword ptr [esp + 0xe0]
        push 0xff60ff60
        push 0x3f800000
        fstp dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        push edi
        push edx
        call dword ptr [global_5b1910_get]
        push eax
        mov eax, dword ptr [ebx + 0x8]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        call dword ptr [string_draw_5386a0]
        fld dword ptr [esi + 0x154]
        add esp, 0x14
        lea edx, dword ptr [esp + 0xe8]
        fstp qword ptr [esp]
        push 0x565584
        push edx
        call dword ptr [crt_sprintf]
        fld dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c3f0]
        add esp, 0x10
        lea eax, dword ptr [esp + 0xe0]
        push 0xff60ff60
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        push edi
        push eax
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [ebx + 0x8]
        push eax
        mov edx, dword ptr [ecx + 0x10]
        push edx
        call dword ptr [string_draw_5386a0]
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x38]
        push eax
        push ecx
        call first_value_46b8f0
        fcom dword ptr ds:[0x55c324]
        add esp, 0x24
        fnstsw ax
        test ah, 0x41
        jnz L_46b6a8
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr ds:[0x55c340]
        mov dword ptr [esp + 0x44], eax
        fst dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46b434
        mov dword ptr [esp + 0x1c], 0x3f800000
    L_46b434:
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c418]
        mov dword ptr [esp + 0x34], 0x3f800000
        mov ebx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x5c], 0x3f400000
        mov dword ptr [esp + 0x60], 0x3e800000
        fld st
        fdiv dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x78], 0x3f400000
        mov dword ptr [esp + 0x7c], 0x0
        mov dword ptr [esp + 0x94], 0x3f800000
        mov dword ptr [esp + 0x98], 0x0
        mov dword ptr [esp + 0xb0], 0x3f800000
        mov dword ptr [esp + 0xb4], 0x3e800000
        lea eax, dword ptr [esp + 0x4c]
        mov ecx, 0x4
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x38]
        fsub st, st(1)
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        fstp st
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c660]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c6f8]
        mov edx, dword ptr [esp + 0x30]
    L_46b4d9:
        lea ebp, dword ptr [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [ebp], edi
        mov dword ptr [ebp + 0x4], edx
        mov dword ptr [ebp + 0x8], ebx
        mov dword ptr [eax - 0x1c], 0xffffffff
        jnz L_46b4d9
        fld dword ptr [esp + 0x54]
        fadd st, st(1)
        mov edi, dword ptr [esp + 0x44]
        test edi, edi
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x70]
        fsub st, st(1)
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x8c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0xa8]
        fadd st, st(1)
        fstp dword ptr [esp + 0xa8]
        fstp st
        jbe L_46b5cd
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c6f4]
        fstp dword ptr [esp + 0x10]
    L_46b542:
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x50]
        mov ecx, 0x4
        fstp dword ptr [esp + 0x2c]
    L_46b557:
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [eax], edx
        add eax, 0x1c
        dec ecx
        jnz L_46b557
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x88]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0xa4]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x13c]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        dec edi
        jnz L_46b542
    L_46b5cd:
        mov ebx, dword ptr [esp + 0x120]
    L_46b5d4:
        mov edx, dword ptr [esi + 0x18]
        and edx, 0x3
        cmp dl, 0x1
        jnz L_46b7cd
        push ebx
        call dword ptr [chain_491e60]
        add esp, 0x4
        mov ebp, eax
        call dword ptr [frame_seconds_avg]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c6f0]
        lea ebx, dword ptr [esi + 0x164]
        mov dword ptr [esp + 0x24], 0xff00ff00
        fmulp st(1), st
        fld dword ptr [ebx]
        fcomp dword ptr [esp + 0xb8]
        fnstsw ax
        test ah, 0x1
        jz L_46b6af
        fld st
        fmul dword ptr ds:[0x55c3c4]
        fxch st(1)
        fmul dword ptr ds:[0x55c6ec]
        fstp dword ptr [esp + 0x1c]
        fld st
        fadd dword ptr [ebx]
        fstp dword ptr [ebx]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esi + 0x168]
        fstp dword ptr [esi + 0x168]
        fld dword ptr [esi + 0x16c]
        fsub st, st(1)
        fstp dword ptr [esi + 0x16c]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esi + 0x170]
        fstp dword ptr [esi + 0x170]
        fld dword ptr [esi + 0x174]
        fsub st, st(1)
        fstp dword ptr [esi + 0x174]
        fld dword ptr [esi + 0x178]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esi + 0x178]
        fadd dword ptr [esi + 0x17c]
        fstp dword ptr [esi + 0x17c]
        fld dword ptr [esi + 0x180]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esi + 0x180]
        jmp L_46b750
    L_46b6a8:
        fstp st
        jmp L_46b5d4
    L_46b6af:
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x160], 0x0
        or al, 0x6
        mov dword ptr [esi + 0x18], eax
        mov eax, dword ptr [esi + 0x15c]
        push eax
        fstp st
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_46b750
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_46b750
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [eax + 0x128]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr [esi + 0x190], edx
        mov ecx, dword ptr [eax + 0x12c]
        mov dword ptr [esi + 0x194], ecx
        mov edx, dword ptr [eax + 0x130]
        mov dword ptr [esi + 0x198], edx
        mov ecx, dword ptr [eax + 0x134]
        mov dword ptr [esi + 0x19c], ecx
        mov edx, 0x43480000
        mov ecx, 0x437f0000
        mov dword ptr [eax + 0x128], edx
        mov dword ptr [eax + 0x12c], ecx
        mov dword ptr [eax + 0x130], edx
        mov dword ptr [eax + 0x134], ecx
    L_46b750:
        mov esi, ebx
        lea edi, dword ptr [esp + 0xe0]
        mov ebx, 0x4
    L_46b75e:
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [esi]
        push edi
        push edx
        push eax
        call dword ptr [screen_ray_dir_481330]
        add esp, 0xc
        add edi, 0xc
        add esi, 0x8
        dec ebx
        jnz L_46b75e
        lea eax, dword ptr [esp + 0xe0]
        mov edi, 0x3
    L_46b783:
        mov edx, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x24]
        lea esi, dword ptr [eax + 0xc]
        push 0x0
        push ecx
        push esi
        push eax
        mov eax, dword ptr [edx + 0x50]
        push eax
        call dword ptr [ebp + 0xe8]
        add esp, 0x14
        dec edi
        mov eax, esi
        jnz L_46b783
        lea ecx, dword ptr [esp + 0x24]
        push 0x0
        push ecx
        mov ecx, dword ptr [esp + 0x28]
        lea edx, dword ptr [esp + 0xe8]
        lea eax, dword ptr [esp + 0x10c]
        push edx
        mov edx, dword ptr [ecx + 0x50]
        push eax
        push edx
        call dword ptr [ebp + 0xe8]
        add esp, 0x14
    L_46b7cd:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    }
}
RE_HOOK(0x46a9c0, panel_draw_46a9c0, "81 ec 0c 01 00 00 53");
