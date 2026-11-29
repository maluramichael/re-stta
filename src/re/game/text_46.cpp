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

// Wert +0x98 des ersten Knotens der Liste ab +0xe0 (sonst g_volume_min); out bekommt dann den Eintrag +0x58 + Index*0x9c
// der Tabelle aus global_5b7b3c.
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
void* ptr_at(void* p, int offset) { return static_cast<uint8_t*>(p) + offset; }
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

// Sichtfeld aus p->+0x1a0 berechnen und in den Datenblock (global_5b7e94 +0x54 -> +8) schreiben: +0x9c/0xa0 Winkel, +0xa4/0xa8 Tangens.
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
int __cdecl table_entry_ed_468b30() { return table_entry_set_537960(table_entry_base(0xed, 0x468020, 0x16c)); }
RE_HOOK(0x468b30, table_entry_ed_468b30, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xec (Rückruf 0x469b30, 4, 0x1b4) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x46a370
int __cdecl table_entry_ec_46a370() { return table_entry_set_537960(table_entry_base(0xec, 0x469b30, 0x1b4)); }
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
// Vier Eckpunkte um die Strecke (a nach b) aufbauen, durch die Matrix aus 0x53c8f0(0x5cee40) transformieren und über die Renderer-Tabelle (+0xf0) zeichnen; Zähler *c läuft 0 bis 5 im Kreis.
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
        case 2: return sound_play_slot_plain_4f4870(0x31b, pos);
        case 4: return sound_play_slot_plain_4f4870(0xb1, pos);
        default: return sound_play_slot_plain_4f4870(0x2fd, pos);
    }
}
RE_HOOK(0x46f570, sound_by_mode_46f570, "8b 44 24 04 8b 48 3c 83 f9 04");

// FUNCTION: STTA 0x46f5e0
int __cdecl sound_by_mode_46f5e0(void* p) {
    const void* pos = at<uint8_t*>(p, 8) + 0x18;
    switch (at<uint32_t>(p, 0x3c)) {
        case 2: return sound_play_slot_plain_4f4870(0x31c, pos);
        case 4: return sound_play_slot_plain_4f4870(0xb2, pos);
        default: return sound_play_slot_plain_4f4870(0x2fe, pos);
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
int __cdecl pow_fields_load_46e820(const char* name, void* dst, int* idx) { return pow_fields_load(name, dst, idx, 4); }
RE_HOOK(0x46e820, pow_fields_load_46e820, "56 8b 74 24 10 68 00 00 80 3f 56");
