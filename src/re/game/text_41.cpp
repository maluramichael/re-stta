// Nachbauten aus dem Adressbereich 0x410000 bis 0x41ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Die folgenden Prüfungen liefern 1 für eine feste Menge von Kennungen, sonst 0.
// FUNCTION: STTA 0x41f900
int __cdecl id_in_set_41f900(int id) {
    switch (id) {
        case 0x5d:
        case 0x5f:
        case 0x61:
        case 0x63:
        case 0x65:
        case 0x67:
        case 0x69:
        case 0x6b:
        case 0x6d:
        case 0x6f:
        case 0x71:
        case 0x73:
        case 0x75:
        case 0x79:
        case 0x7b:
        case 0x7d:
        case 0x7f:
        case 0x8d:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f900, id_in_set_41f900, "8b 44 24 04 83 c0 a3");

// FUNCTION: STTA 0x41f960
int __cdecl id_in_set_41f960(int id) {
    switch (id) {
        case 0x5c:
        case 0x5d:
        case 0x62:
        case 0x63:
        case 0x68:
        case 0x69:
        case 0x74:
        case 0x75:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f960, id_in_set_41f960, "8b 44 24 04 83 c0 a4");

// FUNCTION: STTA 0x41f9b0
int __cdecl id_in_set_41f9b0(int id) {
    switch (id) {
        case 0x5e:
        case 0x5f:
        case 0x64:
        case 0x65:
        case 0x6a:
        case 0x6b:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f9b0, id_in_set_41f9b0, "8b 44 24 04 83 c0 a2");

// FUNCTION: STTA 0x41f9f0
int __cdecl id_in_set_41f9f0(int id) {
    switch (id) {
        case 0x60:
        case 0x61:
        case 0x66:
        case 0x67:
        case 0x6c:
        case 0x6d:
        case 0x6e:
        case 0x6f:
        case 0x70:
        case 0x71:
        case 0x72:
        case 0x73:
        case 0x78:
        case 0x79:
        case 0x7a:
        case 0x7b:
        case 0x7c:
        case 0x7d:
        case 0x7e:
        case 0x7f:
        case 0x80:
        case 0x84:
        case 0x87:
        case 0x88:
        case 0x89:
        case 0x8a:
        case 0x8b:
        case 0x8c:
        case 0x8d:
        case 0x8e:
        case 0xd3:
        case 0xd4:
        case 0xd5:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f9f0, id_in_set_41f9f0, "8b 44 24 04 83 c0 a0");

// FUNCTION: STTA 0x41faa0
int __cdecl id_in_set_41faa0(int id) {
    switch (id) {
        case 0x60:
        case 0x61:
        case 0x66:
        case 0x67:
        case 0x6c:
        case 0x6d:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41faa0, id_in_set_41faa0, "8b 44 24 04 83 c0 a0");

// FUNCTION: STTA 0x41fb40
int __cdecl id_in_set_41fb40(int id) {
    switch (id) {
        case 0x6e:
        case 0x6f:
        case 0x70:
        case 0x71:
        case 0x72:
        case 0x73:
        case 0x8b:
        case 0x8c:
        case 0x8d:
        case 0x8e:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41fb40, id_in_set_41fb40, "8b 44 24 04 83 c0 92");

// FUNCTION: STTA 0x41fb90
int __cdecl id_in_set_41fb90(int id) {
    switch (id) {
        case 0x7a:
        case 0x7b:
        case 0x87:
        case 0x88:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41fb90, id_in_set_41fb90, "8b 44 24 04 83 c0 86");

// Klasse 1, 2 oder 3 einer Kennung (0x5c bis 0x75 gruppiert, sonst 3).
// FUNCTION: STTA 0x41fae0
int __cdecl id_class_41fae0(int id) {
    switch (id) {
        case 0x5c:
        case 0x5d:
        case 0x62:
        case 0x63:
        case 0x68:
        case 0x69:
        case 0x74:
        case 0x75:
            return 1;
        case 0x5e:
        case 0x5f:
        case 0x64:
        case 0x65:
        case 0x6a:
        case 0x6b:
            return 2;
        default:
            return 3;
    }
}
RE_HOOK(0x41fae0, id_class_41fae0, "8b 44 24 04 83 c0 a4 83 f8 19");

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
}  // namespace

// Nachricht 0x262 an das Ziel bei +0x26c/+0xcc; ist in +0x28 Bit 8 gesetzt, +0x314 = 1 und Nachricht 0x244.
// Ergebnis: Antwort der zweiten Nachricht, sonst der Wert aus +0x28.
// FUNCTION: STTA 0x416530
int __cdecl input_dispatch_262_416530(void* p) {
    input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x262, nullptr, nullptr);
    int r = at<int>(p, 0x28);
    if (r & 0x100) {
        at<int>(p, 0x314) = 1;
        r = input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x244, nullptr, nullptr);
    }
    return r;
}
RE_HOOK(0x416530, input_dispatch_262_416530, "56 8b 74 24 08 6a 00 6a 00");

namespace {
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
}  // namespace

// Nächstes Ziel suchen: Nachricht 0x12b mit Rückruf 0x4164a0 an das Ziel aus global_5b7ec4_get, Suchblock
// {x, y, z (aus Objekt +0x26c, +0x20..+0x28), bester Abstand im Quadrat (Start 0x5bb1a2bc), Treffer}. Dem Treffer
// wird Nachricht 0x1c15 mit Wert +0x10 des Objekts +0x26c geschickt. Rückgabe: Treffer oder 0.
// FUNCTION: STTA 0x416410
int __cdecl find_nearest_416410(void* obj) {
    void* src = at<void*>(obj, 0x26c);
    uint32_t search[5];
    search[0] = at<uint32_t>(src, 0x20);
    search[1] = at<uint32_t>(src, 0x24);
    search[2] = at<uint32_t>(src, 0x28);
    search[3] = 0x5bb1a2bc;
    search[4] = 0;
    input_dispatch(global_5b7ec4_get(), 0x12b, reinterpret_cast<void*>(0x4164a0), search);
    const int hit = static_cast<int>(search[4]);
    if (hit != 0) {
        input_dispatch(at<int>(reinterpret_cast<void*>(hit), 0xcc), 0x1c15, reinterpret_cast<void*>(1),
                       reinterpret_cast<void*>(static_cast<intptr_t>(at<int>(at<void*>(obj, 0x26c), 0x10))));
    }
    return hit;
}
RE_HOOK(0x416410, find_nearest_416410, "83 ec 14 56 8b 74 24 1c");

// Rückruf zu find_nearest_416410: Objekte vom Typ 0xc6/0xc7 mit Abstand im Quadrat unter der Konstante bei 0x55c3b8,
// für die Nachricht 0x1c14 0 liefert, merken sich als bisher nächster Treffer (Block +0xc Abstand, +0x10 Objekt).
// Das Quadrat steht kurz auf dem ersten Stapelargument (x87 bitgleich). Rückgabe 1.
// FUNCTION: STTA 0x4164a0
__declspec(naked) int __cdecl find_nearest_cb_4164a0(void* obj, void* search) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push edi
        mov eax, [esi + 0x1c]
        cmp eax, 0xc6
        jz Ltype
        cmp eax, 0xc7
        jnz Lend
    Ltype:
        mov edi, [esp + 0x10]
        fld dword ptr [esi + 0x20]
        fsub dword ptr [edi]
        fld dword ptr [esi + 0x24]
        fsub dword ptr [edi + 4]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [edi + 8]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fst dword ptr [esp + 0xc]
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fcomp dword ptr ds:[0x55c3b8]
        fnstsw ax
        test ah, 1
        jz Lend
        mov eax, [esi + 0xcc]
        push 0
        push 0
        push 0x1c14
        push eax
        mov eax, 0x5381c0
        call eax
        add esp, 0x10
        test eax, eax
        jnz Lend
        fld dword ptr [esp + 0xc]
        fcomp dword ptr [edi + 0xc]
        fnstsw ax
        test ah, 1
        jz Lend
        mov ecx, [esp + 0xc]
        mov [edi + 0x10], esi
        mov [edi + 0xc], ecx
    Lend:
        pop edi
        mov eax, 1
        pop esi
        ret
    }
}
RE_HOOK(0x4164a0, find_nearest_cb_4164a0, "56 8b 74 24 08 57 8b 46 1c");

// ---- Paket w8_0: kleine Funktionen bis 250 Byte im Bereich 0x41xxxx ----
namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
void* as_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
void* ptr_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}

// 1, wenn (e - c) im Quadrat (x, y, z ab +0x20) kleiner als der Wert bei 0x55c318 ist (NaN ebenfalls, wie C0 im
// Original).
__declspec(naked) int __cdecl dist2_below_55c318(void* e, void* c) {
    __asm {
        mov edx, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [edx + 0x20]
        fsub dword ptr [ecx + 0x20]
        fld dword ptr [edx + 0x24]
        fsub dword ptr [ecx + 0x24]
        fld dword ptr [edx + 0x28]
        fsub dword ptr [ecx + 0x28]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        mov eax, 0x55c318
        fcomp dword ptr [eax]
        fstp st(0)
        fnstsw ax
        fstp st(0)
        test ah, 1
        fstp st(0)
        jz Lno
        mov eax, 1
        ret
    Lno:
        xor eax, eax
        ret
    }
}
}  // namespace

// Allen Objekten der Liste (+0xf0, Anzahl +0xf4) des Ziels +0x26c, deren Maske (+0x14) mit der Antwort auf 0x123
// übereinstimmt und die nah genug sind, Nachricht 0x41a (0x1e, Wert +0x10) schicken.
// FUNCTION: STTA 0x41b650
void __cdecl proximity_notify_41b650(void* p) {
    int d = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x26c), 0x14)), nullptr);
    void* o = at<void*>(p, 0x26c);
    if (at<uint32_t>(o, 0xf4) == 0) return;
    uint32_t i = 0;
    do {
        void* e = at<void**>(o, 0xf0)[i];
        if ((at<uint32_t>(as_ptr(d), 0x14) & at<uint32_t>(e, 0x14)) != 0 && dist2_below_55c318(e, o))
            input_dispatch(at<int>(e, 0xcc), 0x41a, as_ptr(0x1e), as_ptr(at<int>(o, 0x10)));
        o = at<void*>(p, 0x26c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
}
RE_HOOK(0x41b650, proximity_notify_41b650, "53 56 57 8b 7c 24 10 6a 00");

// Nachricht 0x113 mit Block {a2, Wert +0x14, Position +0x20..0x28, 0, 0, 0, Liste +0xd8, Objekt, 1, 0, 1.0f, 0} an
// global_5b7ec4_get, dann 0x216 an das Ziel; Antwort nach +0x270.
// FUNCTION: STTA 0x416750
int __cdecl send_113_416750(void* p, int a2) {
    void* o = at<void*>(p, 0x26c);
    int m[16] = {};
    m[0] = a2;
    m[1] = at<int>(o, 0x14);
    m[2] = at<int>(o, 0x20);
    m[3] = at<int>(o, 0x24);
    m[4] = at<int>(o, 0x28);
    m[8] = reinterpret_cast<int>(o) + 0xd8;
    m[9] = reinterpret_cast<int>(o);
    m[10] = 1;
    m[12] = 0x3f800000;
    fill_bytes_backward_5455a0(&m[5], 0, 0xc);
    input_dispatch(global_5b7ec4_get(), 0x113, m, nullptr);
    int r = input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x216, nullptr, nullptr);
    at<int>(p, 0x270) = r;
    return r;
}
RE_HOOK(0x416750, send_113_416750, "83 ec 40 56 8b 74 24 48 8b 54 24 4c");

// Hat das erste Element der Liste +0xd8 Bit 31, werden alle Einträge der Liste +0x30 des Ziels mit Bit 0x40 markiert
// und danach die Einträge der Liste +0x30 des ersten Elements zurückgesetzt; Rückgabe: dessen erster Eintrag (+8),
// sonst p. Ohne Bit 31: erster Eintrag (+8) der Liste +0x30.
// FUNCTION: STTA 0x41b830
int __cdecl list_pick_first_41b830(int p) {
    void* o = at<void*>(as_ptr(p), 0x26c);
    void* f = list_first(ptr_at(o, 0xd8));
    if (f && (at<uint32_t>(f, 0x18) & 0x80000000u) != 0) {
        for (void* n = list_first(ptr_at(o, 0x30)); n; n = list_next(ptr_at(o, 0x30), n))
            at<uint32_t>(at<void*>(n, 8), 0xc) |= 0x40;
        void* g = list_first(ptr_at(at<void*>(as_ptr(p), 0x26c), 0xd8));
        int result = p;
        if (!g) return result;
        void* list = ptr_at(g, 0x30);
        void* n = list_first(list);
        if (!n) return result;
        int idx = 0;
        do {
            void* it = at<void*>(n, 8);
            if (idx == 0) result = reinterpret_cast<int>(it);
            ++idx;
            at<uint32_t>(it, 0xc) &= 0xffffffbfu;
            n = list_next(list, n);
        } while (n);
        return result;
    }
    void* n = list_first(ptr_at(at<void*>(as_ptr(p), 0x26c), 0x30));
    return at<int>(n, 8);
}
RE_HOOK(0x41b830, list_pick_first_41b830, "56 8b 74 24 08 57 8b 86 6c 02 00 00");

// Lautstärke-Rampe in +0x1a8: mit Bit 4 in +0x2c abwärts (bei Unterschreiten von g_volume_min Nachricht 0x242 und
// Wert 0), sonst aufwärts bis 1.0. Rate nach id_class_41fae0 des Typs +0x1c, x87 bitgleich.
// FUNCTION: STTA 0x410c00
__declspec(naked) void __cdecl volume_ramp_410c00(void* p) {
    __asm {
        push esi
        mov esi, [esp + 8]
        test byte ptr [esi + 0x2c], 4
        jz Lup
        mov eax, [esi]
        mov ecx, [eax + 0x1c]
        push ecx
        call id_class_41fae0
        add esp, 4
        dec eax
        jz Ldown1
        dec eax
        jnz Lend
        mov dword ptr [esp + 8], 0x3d4ccccd
        jmp Ldownc
    Ldown1:
        mov dword ptr [esp + 8], 0x3ccccccd
    Ldownc:
        mov eax, 0x533f10
        call eax
        fmul dword ptr [esp + 8]
        fsubr dword ptr [esi + 0x1a8]
        fst dword ptr [esi + 0x1a8]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jz Lend
        mov edx, [esi]
        push 0
        push 0
        push 0x242
        mov eax, [edx + 0xcc]
        push eax
        mov eax, 0x5381c0
        call eax
        add esp, 0x10
        mov dword ptr [esi + 0x1a8], 0
        pop esi
        ret
    Lup:
        mov ecx, [esi]
        mov edx, [ecx + 0x1c]
        push edx
        call id_class_41fae0
        add esp, 4
        dec eax
        jz Lup1
        dec eax
        jnz Lend
        mov dword ptr [esp + 8], 0x3dcccccd
        jmp Lupc
    Lup1:
        mov dword ptr [esp + 8], 0x3d4ccccd
    Lupc:
        fld dword ptr [esi + 0x1a8]
        mov eax, 0x55c30c
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jz Lend
        mov eax, 0x533f10
        call eax
        fmul dword ptr [esp + 8]
        fadd dword ptr [esi + 0x1a8]
        fst dword ptr [esi + 0x1a8]
        mov eax, 0x55c30c
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz Lend
        mov dword ptr [esi + 0x1a8], 0x3f800000
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x410c00, volume_ramp_410c00, "56 8b 74 24 08 f6 46 2c 04");

// ---- Funktionen bis 300 Byte (Paket w9_11)
namespace {
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c3d0 = re::global<const float>(0x55c3d0);
const float& g_float_55c3d4 = re::global<const float>(0x55c3d4);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, 4, Größe, 0, Byte) über 0x537960 eintragen.
int table_entry_call(int id, uint32_t callback, int size, uint8_t flag) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = 4;
    e.w[3] = size;
    e.w[4] = 0;
    e.w[5] = flag;
    return table_entry_set_537960(e);
}
}  // namespace

// Tabelleneintrag 0xf5 (Rückruf 0x41e420, 4, 0x4c), Byte hinter dem Eintrag aus Global 0x5b188c.
// FUNCTION: STTA 0x41e3c0
int __cdecl table_entry_set_f5_41e3c0() {
    return table_entry_call(0xf5, 0x41e420, 0x4c, re::global<uint8_t>(0x5b188c)) != 0;
}
RE_HOOK(0x41e3c0, table_entry_set_f5_41e3c0, "83 ec 34 a0 8c 18 5b 00 56 57");

// Wert +0x8c des Objekts (p[0]) abbauen (Bit 4 in +0x2c: bei < 0 Nachricht 0x25b und Wert 0; Bit 0x800 in +0x28: bei <
// 0 Bit löschen und Wert 0) oder sonst bis +0x264 aufbauen. Die Rückgabe im Original ist ein Rest von EAX (Flags, FPU-
// Status), hier: neue +0x28-Flags beim Löschen von Bit 0x800, sonst 0.
// FUNCTION: STTA 0x41b710
int __cdecl fade_field8c_41b710(void* p) {
    uint8_t* obj = at<uint8_t*>(p, 0);
    bool decayed = false;
    if (at<uint8_t>(p, 0x2c) & 4) {
        const double d = static_cast<double>(frame_seconds_avg());
        at<float>(obj, 0x8c) =
            static_cast<float>(static_cast<double>(at<float>(obj, 0x8c)) -
                               d * static_cast<double>(at<float>(p, 0x264)) * static_cast<double>(g_float_55c3d4));
        if (!(at<float>(obj, 0x8c) >= g_volume_min)) {
            input_dispatch(at<int>(obj, 0xcc), 0x25b, nullptr, nullptr);
            at<int>(at<void*>(p, 0), 0x8c) = 0;
        }
        decayed = true;
    }
    if (at<uint32_t>(p, 0x28) & 0x800) {
        const double d = static_cast<double>(frame_seconds_avg());
        obj = at<uint8_t*>(p, 0);
        at<float>(obj, 0x8c) =
            static_cast<float>(static_cast<double>(at<float>(obj, 0x8c)) -
                               d * static_cast<double>(at<float>(p, 0x264)) * static_cast<double>(g_float_55c3d4));
        if (!(at<float>(obj, 0x8c) >= g_volume_min)) {
            at<uint32_t>(p, 0x28) &= ~0x800u;
            at<int>(obj, 0x8c) = 0;
            return static_cast<int>(at<uint32_t>(p, 0x28));
        }
    } else if (!decayed) {
        if (!(at<float>(obj, 0x8c) >= at<float>(p, 0x264))) {
            const double d = static_cast<double>(frame_seconds_avg());
            at<float>(obj, 0x8c) =
                static_cast<float>(d * static_cast<double>(at<float>(p, 0x264)) * static_cast<double>(g_float_55c3d0) +
                                   static_cast<double>(at<float>(obj, 0x8c)));
            if (at<float>(obj, 0x8c) > at<float>(p, 0x264)) at<float>(obj, 0x8c) = at<float>(p, 0x264);
        }
    }
    return 0;
}
RE_HOOK(0x41b710, fade_field8c_41b710, "53 56 8b 74 24 0c 57 33 ff");

// ---- Paket w11_0
namespace {
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);  // Ergebnis in ST0
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
const float& g_float_55c3c0 = re::global<const float>(0x55c3c0);
const float& g_float_55c3c4 = re::global<const float>(0x55c3c4);
}  // namespace

// Schwenk-Eingabe: Delta (a4 waagerecht, a3 senkrecht, durch a5 * Konstante geteilt) auf die Felder +0x114/+0x11c von
// p2 addieren bzw. abziehen und je auf +-p1[0xb8]/p1[0xbc] begrenzen. Überschreitet die senkrechte Summe die Grenze,
// geht der Rest als Winkel in die Blickrichtung (*p1)->+0xc4 +0x54..0x5c und wird per input_dispatch gemeldet.
// FUNCTION: STTA 0x418d20
int __cdecl look_delta_clamp_418d20(void* p1, void* p2, int a3, int a4, float a5) {
    const double s = static_cast<double>(a5) * static_cast<double>(g_float_55c3c4);
    const float t = static_cast<float>(static_cast<double>(a4) / s + static_cast<double>(at<float>(p2, 0x114)));
    at<float>(p2, 0x114) = t;
    const double u = static_cast<double>(at<float>(p2, 0x11c)) - static_cast<double>(a3) / s;
    at<float>(p2, 0x11c) = static_cast<float>(u);
    const float lim1 = at<float>(p1, 0xb8);
    const float lim2 = at<float>(p1, 0xbc);
    const double at_ = !(t >= g_volume_min) ? -static_cast<double>(t) : static_cast<double>(t);
    if (at_ > static_cast<double>(lim1)) {
        if (!(t >= g_volume_min))
            at<float>(p2, 0x114) = -lim1;
        else
            at<float>(p2, 0x114) = lim1;
    }
    const bool uneg = !(u >= static_cast<double>(g_volume_min));
    const double au = uneg ? -u : u;
    if (!(au > static_cast<double>(lim2))) return 0;
    float d;
    if (uneg) {
        d = static_cast<float>(static_cast<double>(lim2) - au);
        at<float>(p2, 0x11c) = -lim2;
    } else {
        d = static_cast<float>(u - static_cast<double>(lim2));
        at<float>(p2, 0x11c) = lim2;
    }
    void* const o = at<void*>(p1, 0);
    uint8_t* q = at<uint8_t*>(o, 0xc4);
    const double ang0 = fpu_atan2(-at<float>(q, 0x54), at<float>(q, 0x58));
    const float ang = static_cast<float>(ang0 + static_cast<double>(d) + static_cast<double>(g_float_55c3c0));
    const float c = fpu_cos(ang);
    const float sn = fpu_sin(ang);
    q = at<uint8_t*>(at<void*>(p1, 0), 0xc4);
    at<float>(q, 0x54) = c;
    at<float>(q, 0x58) = sn;
    at<int>(q, 0x5c) = 0;
    input_dispatch(at<int>(at<void*>(p1, 0), 0xc8), 0x1f, q + 0x54, nullptr);
    return input_dispatch(at<int>(at<void*>(p1, 0), 0xc8), 0x1b, nullptr, nullptr);
}
RE_HOOK(0x418d20, look_delta_clamp_418d20, "83 ec 0c d9 44 24 20 d8 0d");

// Welle 14, Paket w14_0.
namespace {
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, int)>(0x488dc0);
auto* const random_name_4b0280 = re::orig<char* __cdecl(int)>(0x4b0280);
auto* const unit_new_named_4aeff0 = re::orig<void* __cdecl(int, int, int, const char*)>(0x4aeff0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slots88_revalidate_4b1560 = re::orig<int __cdecl(void*, void*)>(0x4b1560);
auto* const unit_slot_assign_4f1fa0 = re::orig<int __cdecl(void*)>(0x4f1fa0);
}  // namespace

// Für die Kennungen 0x5c bis 0x5f, 0x62 bis 0x65 und 0x68 bis 0x6b: 1, wenn p2 fehlt, der Knoten 0x488dc0 nicht
// gefunden wird oder dessen Bit 31 in +0xc nicht gesetzt ist; sonst 0. Alle anderen Kennungen: 0.
// FUNCTION: STTA 0x41fbd0
int __cdecl id_node_not_flagged_41fbd0(int id, int p2) {
    switch (id) {
        case 0x5c:
        case 0x5d:
        case 0x5e:
        case 0x5f:
        case 0x62:
        case 0x63:
        case 0x64:
        case 0x65:
        case 0x68:
        case 0x69:
        case 0x6a:
        case 0x6b: {
            if (!p2) return 1;
            void* n = find_entry_containing_point_488dc0(g_node_5d20fc, p2);
            if (!n) return 1;
            return (at<uint32_t>(n, 0xc) & 0x80000000u) ? 0 : 1;
        }
        default:
            return 0;
    }
}
RE_HOOK(0x41fbd0, id_node_not_flagged_41fbd0, "8b 44 24 04 83 c0 a4 83 f8 0f");

// Eintrag der Art 0x7b anlegen (Zufallsname aus +0x204), in 0x4b1560 mit dem Eintrag aus 0x4f0290 abgleichen,
// Bit 4 in +0x44 setzen, +0x40 aus Objekt +0x10, dann 0x4f1fa0. Rückgabe wie EAX.
// FUNCTION: STTA 0x41fc80
int __cdecl entity_create_7b_41fc80(int, void* p2) {
    char* name = random_name_4b0280(at<int>(p2, 0x204));
    void* e = unit_new_named_4aeff0(0x7b, at<int>(at<void*>(p2, 0), 0x58), at<int>(p2, 0x204), name);
    slots88_revalidate_4b1560(reinterpret_cast<void*>(global_5b7e90_field_94_4f0290()), e);
    at<uint32_t>(e, 0x44) |= 4;
    at<int>(e, 0x40) = at<int>(at<void*>(p2, 0), 0x10);
    return unit_slot_assign_4f1fa0(e);
}
RE_HOOK(0x41fc80, entity_create_7b_41fc80, "56 57 8b 7c 24 10 8b 87 04 02 00 00");

namespace {
auto* const list_find_last_8_49af90 = re::orig<int __cdecl(int, int)>(0x49af90);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const set_flag40_423ca0 = re::orig<int __cdecl(void*, int, int)>(0x423ca0);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x549420);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c344 = re::global<const float>(0x55c344);
}  // namespace

// Gibt das Ziel (Kennung +0x1ec) frei: Nachricht 0x1c15 an das Ziel; ist es Art 0xc7, Nachricht 0x1c25 mit der Kennung
// von +0x26c, bei Antwort Prüfung über 0x488dc0 und Nachrichten 0x228/0x24b/0x262/0x244 an +0x26c (Flag 0x400000 in
// dessen +0x18). Danach Eintrag +0x310 über 0x423ca0 auswählen, 0x49eb90 und +0x1ec = -1, +0x310 = 0. Rückgabe wie EAX.
// FUNCTION: STTA 0x416590
int __cdecl target_release_1c15_416590(void* p) {
    const int found = list_find_last_8_49af90(at<int>(p, 0x26c), 0x13);
    const int id = at<int>(p, 0x1ec);
    if (id <= 0) return found;
    if (found == 0) return 0;
    void* t = send_11a_49ad60(id);
    if (!t) return 0;
    input_dispatch(at<int>(t, 0xcc), 0x1c15, nullptr, nullptr);
    if (at<int>(t, 0x1c) == 0xc7) {
        const int h = input_dispatch(at<int>(t, 0xcc), 0x1c25,
                                     reinterpret_cast<void*>(at<intptr_t>(at<void*>(p, 0x26c), 0x10)), nullptr);
        if (h != 0) {
            if (!find_entry_containing_point_488dc0(g_node_5d20fc, h)) return 0;
            input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x228, reinterpret_cast<void*>(1), nullptr);
            if (at<uint32_t>(p, 0x28) & 0x800000) {
                input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x24b,
                               reinterpret_cast<void*>(static_cast<intptr_t>(h)), nullptr);
                at<uint32_t>(p, 0x28) &= 0xff7fffff;
            }
            at<uint32_t>(at<void*>(p, 0x26c), 0x18) |= 0x400000;
            input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x262, reinterpret_cast<void*>(1), nullptr);
            if (at<int>(p, 0x314) != 0) {
                input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x244, reinterpret_cast<void*>(1), nullptr);
                at<int>(p, 0x314) = 0;
            }
        }
    }
    const int sel = at<int>(p, 0x310);
    if (sel != 0) set_flag40_423ca0(at<void*>(p, 0x26c), sel, 0);
    const int r = flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x26c), 0xc4), 1);
    at<int>(p, 0x1ec) = -1;
    at<int>(p, 0x310) = 0;
    return r;
}
RE_HOOK(0x416590, target_release_1c15_416590, "53 56 8b 74 24 0c 57 6a 13");

// Strahltest von p4 in Richtung p3 über die Länge p2 (0x549420), dann waagerecht (z = 0, normiert); Treffer: 1. Sonst
// Bodenhöhe am Endpunkt p4 + p2 * p3 (0x544540): 1, wenn sie nicht unter dem Endpunkt und über p1+0x40 liegt.
// FUNCTION: STTA 0x41ebe0
int __cdecl ray_or_ground_check_41ebe0(void* p1, float p2, const float* p3, const float* p4) {
    const float sq = p2 * p2;
    float d2 = sq;
    float dir[3] = {p3[0], p3[1], p3[2]};
    float org[3] = {p4[0], p4[1], p4[2]};
    float out[3];
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), org, dir, p2, out, &d2)) return 1;
    d2 = sq;
    dir[0] = p3[0];
    dir[1] = p3[1];
    dir[2] = 0.0f;
    vec3_normalize_53ca50(dir);
    org[0] = p4[0];
    org[1] = p4[1];
    org[2] = p4[2];
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), org, dir, p2, out, &d2)) return 1;
    const float end[3] = {p2 * p3[0] + p4[0], p2 * p3[1] + p4[1], p2 * p3[2] + p4[2]};
    float v[3] = {end[0], end[1], end[2]};
    grid_tri_height_544540(global_5b7f14_get(), v);
    if (!(v[2] >= end[2])) return 0;
    if (!(v[2] > at<float>(p1, 0x40))) return 0;
    return 1;
}
RE_HOOK(0x41ebe0, ray_or_ground_check_41ebe0, "83 ec 2c 53 56 8b 74 24 40");

// Begrenzt p2 auf das Rechteck p1+0x20..+0x2c und die Höhe p1+0x40, hebt z auf den Boden unter dem Punkt (Strahl nach
// unten ab z + g_float_55c3b0, Abstand g_float_55c344) und begrenzt danach wieder auf p1+0x40.
// FUNCTION: STTA 0x41ed80
void __cdecl clamp_to_bounds_ground_41ed80(void* p1, float* p2) {
    float base[3] = {p2[0], p2[1], p2[2]};
    if (!(p2[0] >= at<float>(p1, 0x20)))
        p2[0] = at<float>(p1, 0x20);
    else if (p2[0] > at<float>(p1, 0x28))
        p2[0] = at<float>(p1, 0x28);
    if (!(p2[1] >= at<float>(p1, 0x24)))
        p2[1] = at<float>(p1, 0x24);
    else if (p2[1] > at<float>(p1, 0x2c))
        p2[1] = at<float>(p1, 0x2c);
    if (p2[2] > at<float>(p1, 0x40)) p2[2] = at<float>(p1, 0x40);
    grid_tri_height_544540(global_5b7f14_get(), base);
    const float org[3] = {p2[0], p2[1], p2[2] + g_float_55c3b0};
    const float dir[3] = {0.0f, 0.0f, -1.0f};
    float out[3];
    float d2 = 100.0f;
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), org, dir, 10.0f, out, &d2) && out[2] > base[2])
        base[2] = out[2];
    const float t = base[2] + g_float_55c344;
    if (t > p2[2]) p2[2] = t;
    if (p2[2] > at<float>(p1, 0x40)) p2[2] = at<float>(p1, 0x40);
}
RE_HOOK(0x41ed80, clamp_to_bounds_ground_41ed80, "83 ec 30 56 8b 74 24 3c");

// ---- Paket w16_0
namespace {
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);  // ST0
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const list_last_or_dispatch_12a_49ae40 = re::orig<int __cdecl(int)>(0x49ae40);
auto* const entry_pop_last_49afd0 = re::orig<int __cdecl(int)>(0x49afd0);
auto* const list_node_add_33_4a0630 = re::orig<void* __cdecl(void*, int, int, uint32_t)>(0x4a0630);
auto* const move_value_42b260 = re::orig<void __cdecl(void*)>(0x42b260);
auto* const yaw_sincos_set_420980 = re::orig<void* __cdecl(void*, void*)>(0x420980);
auto* const dispatch_by_mode64_429e90 = re::orig<int __cdecl(int*, const float*)>(0x429e90);
const float& g_float_55c318 = re::global<const float>(0x55c318);
const float& g_float_55c404 = re::global<const float>(0x55c404);
}  // namespace

// Schritt einer Einheit p (*p = Einheit): Ist sie markiert (+0x18 Bit 0x1000000), p+0x228 frei und 0x4f3a30 == 1, wird
// die erste andere Einheit der Liste (+0xf0, Zahl +0xf4) gesucht, deren Maske +0x14 sich mit a1+8 überschneidet, deren
// Id +0x10 nicht in der Liste p+0x22c (Zahl p+0x24c) steht und deren Position im Quadrat höchstens 0x55c318 entfernt
// ist; für sie Meldung 0x41e (p+0x2c Bit 0x20) bzw. 0x7b-Objekt, 0x927, 0x225 und 0x11f an target. Danach den letzten
// Befehl der Einheit (0x49ae40) ausführen: Typ 3 (Ziel erreicht unter 0x55c404 im Quadrat: anhalten, sonst 0x15 und
// 0x429e90) oder Typ 0x16 (Blickrichtung setzen, Code wie 0x420980). Rückgabe 1 nur bei Typ 0x16 mit Bit 8, sonst 0.
// FUNCTION: STTA 0x41fce0
int __cdecl unit_order_step_41fce0(int, void* a1, int target, int* p) {
    uint8_t* u = static_cast<uint8_t*>(as_ptr(p[0]));
    if ((at<uint32_t>(u, 0x18) & 0x1000000) && p[0x8a] == 0 && global_5b7e84_get() == 1) {
        u = static_cast<uint8_t*>(as_ptr(p[0]));
        uint32_t i = 0;
        bool found = false;
        if (at<uint32_t>(u, 0xf4) != 0) {
            do {
                uint8_t* const o = at<uint8_t**>(u, 0xf0)[i];
                if (at<uint32_t>(a1, 8) & at<uint32_t>(o, 0x14)) {
                    bool listed = false;
                    const uint32_t n = static_cast<uint32_t>(p[0x93]);
                    const int id = at<int>(o, 0x10);
                    for (uint32_t k = 0; k < n; ++k) {
                        if (id == p[0x8b + k]) {
                            listed = true;
                            break;
                        }
                    }
                    // FCOMP, TEST AH,0x41: kleiner, gleich oder NaN.
                    if (!listed && o != u &&
                        !(vec3_dist_sq_53c960(&at<float>(o, 0x20), &at<float>(u, 0x20)) >
                          static_cast<double>(g_float_55c318))) {
                        found = true;
                        break;
                    }
                }
                u = static_cast<uint8_t*>(as_ptr(p[0]));
                ++i;
            } while (i < at<uint32_t>(u, 0xf4));
        }
        if (found) {
            if (at<uint8_t>(p, 0x2c) & 0x20) {
                input_dispatch(target, 0x41e, nullptr, nullptr);
            } else {
                if (!(p[10] & 0x40000)) entity_create_7b_41fc80(target, p);
                if (p[10] & 0x80000)
                    input_dispatch(global_5b7e88_get(), 0x927, as_ptr(at<int>(as_ptr(p[0]), 0x10)), nullptr);
                input_dispatch(target, 0x225, nullptr, nullptr);
                if (!(p[10] & 0x40000)) {
                    input_dispatch(global_5b7ec4_get(), 0x11f, as_ptr(p[0]), as_ptr(at<int>(as_ptr(p[0]), 0x14)));
                    prog0_setup_48ec20(global_5b7ec4_get());
                    dispatch_723_if_marked_4a7270();
                }
            }
        }
    }
    p[0xb] &= ~3;
    uint8_t* const cmd = static_cast<uint8_t*>(as_ptr(list_last_or_dispatch_12a_49ae40(p[0])));
    const int type = at<int>(cmd, 8);
    if (type == 3) {
        p[0x31] = 0;
        p[0x30] = 0;
        p[0x14] = 0;
        if (at<uint8_t>(cmd, 0x34) & 8) {
            entry_pop_last_49afd0(p[0]);
            return 0;
        }
        uint8_t* const unit = static_cast<uint8_t*>(as_ptr(p[0]));
        float* const goal = &at<float>(cmd, 0x18);
        uint8_t* const body = at<uint8_t*>(unit, 0xc4);
        const float dx = at<float>(body, 0x1c) - goal[0];
        const float dy = at<float>(body, 0x20) - goal[1];
        const float dz = at<float>(body, 0x24) - goal[2];
        // FCOMP, TEST AH,1: kleiner oder NaN.
        if (!(dz * dz + dy * dy + dx * dx >= g_float_55c404)) {
            p[0xf] = 1;
            if (p[0xe] != 0x1c) p[0xe] = 1;
            entry_pop_last_49afd0(reinterpret_cast<int>(unit));
            input_dispatch(at<int>(as_ptr(p[0]), 0xc8), 0x17, nullptr, nullptr);
            move_value_42b260(p);
            return 0;
        }
        input_dispatch(at<int>(unit, 0xc8), 0x15, goal, nullptr);
        dispatch_by_mode64_429e90(p, goal);
        return 0;
    }
    if (type == 0x16) {
        if (at<uint8_t>(cmd, 0x34) & 8) {
            entry_pop_last_49afd0(p[0]);
            return 1;
        }
        if (at<int>(cmd, 0x10) != 0) return 0;
        p[0x24] = at<int>(cmd, 0x24);
        p[0x25] = at<int>(cmd, 0x28);
        p[0x26] = at<int>(cmd, 0x2c);
        input_dispatch(at<int>(as_ptr(p[0]), 0xc8), 0x17, nullptr, nullptr);
        input_dispatch(at<int>(as_ptr(p[0]), 0xc8), 0x1f, &at<int>(cmd, 0x24), nullptr);
        input_dispatch(at<int>(as_ptr(p[0]), 0xc8), 0x1b, nullptr, nullptr);
        if (p[0x22] == 0)
            p[0x22] = reinterpret_cast<int>(list_node_add_33_4a0630(at<void*>(as_ptr(p[0]), 0xc4), 1, 0, 0));
        p[0xf] = 0x19;
        p[0xe] = 0x19;
        // Im Original eingebettet, Befehl für Befehl gleich 0x420980 (atan2, sin, cos auf dem x87-Stapel).
        yaw_sincos_set_420980(p, at<void*>(cmd, 0x14));
        return 0;
    }
    return 0;
}
RE_HOOK(0x41fce0, unit_order_step_41fce0, "53 55 56 8b 74 24 1c 57");

// ---- Paket w19_0
// Snooper-Anzeige (Befehl für Befehl wie das Original, x87 bitgleich): halbtransparenter Hintergrund (0x30e0e0e0) und
// farbige Vierecke über die Zeichenfunktion +0xec der Schnittstelle (Breiten über fpu_sin), Rahmenlinien über +0xe8 und
// screen_ray_dir_481330, dann zwei Koordinatenzeilen "%04.06f %04.06f %04.06f", "Snooper" und die Versionszeile per
// string_draw_5386a0. Rückgabe: Ergebnis des letzten string_draw_5386a0.
// FUNCTION: STTA 0x41eed0
__declspec(naked) int __cdecl snooper_hud_draw_41eed0(void* /*ctx*/, int* /*obj*/) {
    __asm {
        sub esp, 0xf8
        mov eax, dword ptr [esp + 0xfc]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        mov esi, dword ptr [ecx + 0x10]
        mov edx, dword ptr [esi + 0x50]
        mov eax, dword ptr [edx + 0x74]
        mov edi, dword ptr [eax + 0x8]
        mov eax, 0x402450  // display_get
        call eax
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x48], ecx
        mov eax, 0x402450  // display_get
        call eax
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x14], edx
        mov eax, 0x49ab00  // send_122_49ab00
        call eax
        mov ebp, dword ptr [esp + 0x110]
        mov eax, dword ptr [eax + 0xa0]
        mov dword ptr [esp + 0x28], 0xff00ff00
        mov dword ptr [esp + 0x2c], 0xffff0000
        mov edx, dword ptr [ebp]
        mov dword ptr [esp + 0x20], 0x3f800000
        mov ecx, dword ptr [edx + 0x1c]
        fld dword ptr [edx + 0x84]
        lea ebx, [ecx + ecx*4]
        shl ebx, 0x3
        sub ebx, ecx
        mov ecx, 0x4
        fdiv dword ptr [eax + ebx*4 + 0x44]
        lea eax, [esp + 0x64]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c308]
        fst dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c400]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c3fc]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3f8]
    L_41ef8f:
        mov ebx, dword ptr [esp + 0x18]
        lea edx, [eax - 0xc]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x4], ebx
        mov ebx, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x8], ebx
        mov dword ptr [eax - 0x1c], 0x0
        mov dword ptr [eax - 0x18], 0x0
        mov dword ptr [eax - 0x2c], 0x30e0e0e0
        jnz L_41ef8f
        fld dword ptr [esp + 0x58]
        fsub dword ptr [esp + 0x30]
        push 0x0
        push 0x1
        lea eax, [esp + 0x58]
        push 0x4
        push eax
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x88]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0xa0]
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0xa4]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xbc]
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0xc0]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xc0]
        mov ecx, dword ptr [esi + 0x50]
        push ecx
        fstp st(0)
        call dword ptr [edi + 0xec]
        add esp, 0x14
        xor ebx, ebx
    L_41f059:
        mov al, byte ptr [esp + ebx*1 + 0x2c]
        xor edx, edx
        mov dl, byte ptr [esp + ebx*1 + 0x28]
        mov byte ptr [esp + ebx*1 + 0x54], al
        mov byte ptr [esp + ebx*1 + 0x70], al
        and eax, 0xff
        sub edx, eax
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x38]
        fild dword ptr [esp + 0x24]
        faddp st(1), st(0)
        mov eax, 0x54dd50  // __ftol
        call eax
        mov byte ptr [esp + ebx*1 + 0x8c], al
        mov byte ptr [esp + ebx*1 + 0xc0], al
        mov byte ptr [esp + ebx*1 + 0xa8], al
        inc ebx
        cmp ebx, 0x4
        jc L_41f059
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x30]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x38]
        push 0x0
        push 0x1
        fmulp st(1), st(0)
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x20]
        lea eax, [esp + 0x58]
        push 0x4
        push eax
        fmul dword ptr [esp + 0x48]
        faddp st(1), st(0)
        fst dword ptr [esp + 0xa0]
        fstp dword ptr [esp + 0xbc]
        mov ecx, dword ptr [esi + 0x50]
        push ecx
        call dword ptr [edi + 0xec]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c32c]
        mov edx, dword ptr [ebp + 0x18]
        push edx
        fst dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x4c]
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fmul dword ptr [esp + 0x4c]
        add esp, 0x18
        lea eax, [esp + 0x54]
        mov ecx, 0x4
    L_41f132:
        mov ebx, dword ptr [esp + 0x18]
        lea edx, [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x4], ebx
        mov ebx, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x8], ebx
        mov dword ptr [eax - 0x1c], 0xff00ff00
        jnz L_41f132
        fld dword ptr [esp + 0x58]
        fsub st(0), st(1)
        mov eax, dword ptr [ebp + 0x30]
        mov dword ptr [esp + 0x64], 0x0
        push eax
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x88], 0x3f800000
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x38]
        mov dword ptr [esp + 0xa0], 0x3f800000
        mov dword ptr [esp + 0xa4], 0x3f800000
        mov dword ptr [esp + 0xbc], 0x3f800000
        mov dword ptr [esp + 0xc0], 0x0
        push 0x1
        lea ecx, [esp + 0x58]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x7c]
        fsub st(0), st(1)
        push 0x4
        push ecx
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0xa0]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0xa4]
        fsub dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xbc]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xbc]
        fstp st(0)
        fld dword ptr [esp + 0xc0]
        fadd dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0xc0]
        mov edx, dword ptr [esi + 0x50]
        push edx
        call dword ptr [edi + 0xec]
        add esp, 0x14
        lea eax, [esp + 0x54]
        mov ecx, 0x4
    L_41f246:
        mov dword ptr [eax], 0xff00ff50
        add eax, 0x1c
        dec ecx
        jnz L_41f246
        fld dword ptr [ebp + 0x18]
        fadd dword ptr ds:[0x55c3c0]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x1c]
        mov eax, dword ptr [ebp + 0x30]
        lea ecx, [esp + 0x54]
        fsub st(0), st(1)
        push eax
        push 0x1
        push 0x4
        push ecx
        fst dword ptr [esp + 0x6c]
        fstp dword ptr [esp + 0x88]
        fadd dword ptr [esp + 0x2c]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0xc0]
        mov edx, dword ptr [esi + 0x50]
        push edx
        call dword ptr [edi + 0xec]
        mov eax, dword ptr [esp + 0x50]
        mov ecx, dword ptr [ebp + 0x10]
        fld dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], eax
        push ecx
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x4c]
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fmul dword ptr [esp + 0x4c]
        add esp, 0x1c
        lea eax, [esp + 0x54]
        mov ecx, 0x4
    L_41f2dd:
        mov ebx, dword ptr [esp + 0x18]
        lea edx, [eax + 0x4]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x4], ebx
        mov ebx, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x8], ebx
        mov dword ptr [eax - 0x1c], 0xffff0000
        jnz L_41f2dd
        fld dword ptr [esp + 0x58]
        fsub dword ptr [esp + 0x30]
        mov eax, dword ptr [ebp + 0x30]
        mov dword ptr [esp + 0x64], 0x0
        push eax
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x88], 0x3f800000
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd st(0), st(1)
        mov dword ptr [esp + 0xa0], 0x3f800000
        mov dword ptr [esp + 0xa4], 0x3f800000
        mov dword ptr [esp + 0xbc], 0x3f800000
        mov dword ptr [esp + 0xc0], 0x0
        push 0x1
        lea ecx, [esp + 0x58]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x38]
        push 0x4
        push ecx
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x88]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0xa0]
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0xa4]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xbc]
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0xc0]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xc0]
        mov edx, dword ptr [esi + 0x50]
        push edx
        fstp st(0)
        call dword ptr [edi + 0xec]
        add esp, 0x14
        lea eax, [esp + 0x54]
        mov ecx, 0x4
    L_41f3f1:
        mov dword ptr [eax], 0xffff0050
        add eax, 0x1c
        dec ecx
        jnz L_41f3f1
        fld dword ptr [ebp + 0x10]
        fadd dword ptr ds:[0x55c3c0]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fmul dword ptr [esp + 0x34]
        mov eax, dword ptr [ebp + 0x30]
        lea ecx, [esp + 0x54]
        push eax
        push 0x1
        push 0x4
        push ecx
        fst dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x30]
        fst dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x48]
        fst dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0xc4]
        mov edx, dword ptr [esi + 0x50]
        push edx
        call dword ptr [edi + 0xec]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c360]
        lea eax, [esp + 0x54]
        mov dword ptr [esp + 0x44], 0xff00ff00
        push eax
        fst dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c33c]
        mov ebx, dword ptr [esp + 0x2c]
        push ebx
        push ebx
        fst dword ptr [esp + 0xe4]
        fstp dword ptr [esp + 0x4c]
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x34]
        lea ecx, [esp + 0x3c]
        push ecx
        push ebx
        fstp dword ptr [esp + 0x64]
        mov edx, dword ptr [esp + 0x64]
        push edx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea eax, [esp + 0x5c]
        push 0x0
        lea ecx, [esp + 0x4c]
        push eax
        mov eax, dword ptr [esi + 0x50]
        lea edx, [esp + 0x74]
        push ecx
        push edx
        push eax
        call dword ptr [edi + 0xe8]
        mov edx, dword ptr [esp + 0x7c]
        add esp, 0x44
        lea ecx, [esp + 0x18]
        push ecx
        push edx
        push ebx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea eax, [esp + 0x38]
        push 0x0
        lea ecx, [esp + 0x28]
        push eax
        mov eax, dword ptr [esi + 0x50]
        lea edx, [esp + 0x50]
        push ecx
        push edx
        push eax
        call dword ptr [edi + 0xe8]
        fld dword ptr [esp + 0x68]
        fsub dword ptr [esp + 0x30]
        lea ecx, [esp + 0x5c]
        push ecx
        push ebx
        fst dword ptr [esp + 0xec]
        fstp dword ptr [esp + 0x4c]
        mov edx, dword ptr [esp + 0x4c]
        push edx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x54]
        add esp, 0x2c
        lea eax, [esp + 0x18]
        push eax
        push ebx
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea ecx, [esp + 0x38]
        push 0x0
        lea edx, [esp + 0x28]
        push ecx
        mov ecx, dword ptr [esi + 0x50]
        lea eax, [esp + 0x50]
        push edx
        push eax
        push ecx
        call dword ptr [edi + 0xe8]
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x44]
        lea edx, [esp + 0x38]
        push edx
        push eax
        push ecx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea edx, [esp + 0x58]
        push 0x0
        lea eax, [esp + 0x48]
        push edx
        mov edx, dword ptr [esi + 0x50]
        lea ecx, [esp + 0x70]
        push eax
        push ecx
        push edx
        call dword ptr [edi + 0xe8]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x50]
        add esp, 0x40
        lea eax, [esp + 0x3c]
        push eax
        fst dword ptr [esp + 0xcc]
        fstp dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x14]
        push ecx
        push ebx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x44]
        lea edx, [esp + 0x24]
        push edx
        push eax
        push ecx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea edx, [esp + 0x44]
        push 0x0
        lea eax, [esp + 0x34]
        push edx
        mov edx, dword ptr [esi + 0x50]
        lea ecx, [esp + 0x5c]
        push eax
        push ecx
        push edx
        call dword ptr [edi + 0xe8]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x54]
        add esp, 0x2c
        lea eax, [esp + 0x18]
        push eax
        push ecx
        fstp dword ptr [esp]
        push ebx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea ecx, [esp + 0x38]
        push 0x0
        lea edx, [esp + 0x28]
        push ecx
        push edx
        mov ecx, dword ptr [esi + 0x50]
        lea eax, [esp + 0x54]
        push eax
        push ecx
        call dword ptr [edi + 0xe8]
        mov eax, dword ptr [esp + 0xe8]
        mov edx, dword ptr [esp + 0xe4]
        lea ecx, [esp + 0x5c]
        mov ebx, eax
        push ecx
        push ebx
        push edx
        mov dword ptr [esp + 0x50], edx
        mov dword ptr [esp + 0x3c], eax
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x54]
        add esp, 0x2c
        lea eax, [esp + 0x18]
        push eax
        push ebx
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea ecx, [esp + 0x38]
        push 0x0
        lea edx, [esp + 0x28]
        push ecx
        mov ecx, dword ptr [esi + 0x50]
        lea eax, [esp + 0x50]
        push edx
        push eax
        push ecx
        call dword ptr [edi + 0xe8]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x48]
        mov eax, dword ptr [esp + 0x44]
        add esp, 0x20
        lea edx, [esp + 0x18]
        push edx
        push ecx
        fstp dword ptr [esp]
        push eax
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea ecx, [esp + 0x38]
        push 0x0
        lea edx, [esp + 0x28]
        push ecx
        mov ecx, dword ptr [esi + 0x50]
        lea eax, [esp + 0x50]
        push edx
        push eax
        push ecx
        call dword ptr [edi + 0xe8]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c308]
        mov eax, dword ptr [esp + 0x6c]
        mov edx, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x44], eax
        add esp, 0x20
        lea ecx, [esp + 0x3c]
        mov dword ptr [esp + 0x28], edx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x24]
        mov ebx, dword ptr [esp + 0x10]
        push ecx
        fsub dword ptr [esp + 0x2c]
        push ebx
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x34]
        add esp, 0xc
        lea edx, [esp + 0x18]
        push edx
        push ebx
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        push 0x0
        lea eax, [esp + 0x3c]
        lea ecx, [esp + 0x28]
        push eax
        mov eax, dword ptr [esi + 0x50]
        lea edx, [esp + 0x50]
        push ecx
        push edx
        push eax
        call dword ptr [edi + 0xe8]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x48]
        mov ebx, dword ptr [esp + 0x44]
        add esp, 0x20
        lea ecx, [esp + 0x3c]
        push ecx
        push ecx
        fstp dword ptr [esp]
        push ebx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x34]
        add esp, 0xc
        lea edx, [esp + 0x18]
        push edx
        push ecx
        fstp dword ptr [esp]
        push ebx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        lea eax, [esp + 0x38]
        push 0x0
        lea ecx, [esp + 0x28]
        push eax
        mov eax, dword ptr [esi + 0x50]
        lea edx, [esp + 0x50]
        push ecx
        push edx
        push eax
        call dword ptr [edi + 0xe8]
        fld dword ptr [ebp + 0x18]
        add esp, 0x18
        lea ecx, [esp + 0xd4]
        fstp qword ptr [esp]
        fld dword ptr [ebp + 0x14]
        fadd dword ptr [ebp + 0x10]
        sub esp, 0x8
        sub esp, 0x8
        fstp qword ptr [esp + 0x8]
        fld dword ptr [ebp + 0x10]
        fstp qword ptr [esp]
        push 0x561390
        push ecx
        mov eax, 0x54d687  // crt_sprintf
        call eax
        fld dword ptr [esp + 0x68]
        fmul dword ptr ds:[0x55c3f4]
        add esp, 0x20
        lea eax, [esp + 0xcc]
        fadd dword ptr ds:[0x55c30c]
        push 0xff00ff00
        push 0x3f800000
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        mov esi, dword ptr [esp + 0x54]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x1c]
        push edx
        push esi
        push eax
        mov eax, 0x402da0  // global_5b1910_get
        call eax
        mov edi, dword ptr [esp + 0x120]
        push eax
        mov ecx, dword ptr [edi + 0x8]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        mov eax, 0x5386a0  // string_draw_5386a0
        call eax
        mov ebp, dword ptr [ebp + 0x4]
        add esp, 0x14
        fld dword ptr [ebp + 0x20]
        fstp qword ptr [esp]
        fld dword ptr [ebp + 0x1c]
        sub esp, 0x8
        lea eax, [esp + 0xdc]
        fstp qword ptr [esp]
        fld dword ptr [ebp + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x561390
        push eax
        mov eax, 0x54d687  // crt_sprintf
        call eax
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c3f0]
        add esp, 0x20
        push 0xff00ff00
        push 0x3f800000
        push ecx
        lea ecx, [esp + 0xd8]
        fstp dword ptr [esp]
        push esi
        push ecx
        mov eax, 0x402da0  // global_5b1910_get
        call eax
        mov edx, dword ptr [edi + 0x8]
        push eax
        mov eax, dword ptr [edx + 0x10]
        push eax
        mov eax, 0x5386a0  // string_draw_5386a0
        call eax
        fld dword ptr [esp + 0xdc]
        fadd dword ptr ds:[0x55c30c]
        lea ecx, [esp + 0xe8]
        push 0x561388
        push ecx
        fstp dword ptr [esp + 0x38]
        mov eax, 0x54d687  // crt_sprintf
        call eax
        mov edx, dword ptr [esp + 0x38]
        add esp, 0x24
        lea eax, [esp + 0xcc]
        push 0xff00ff00
        push 0x3f800000
        push edx
        push esi
        push eax
        mov eax, 0x402da0  // global_5b1910_get
        call eax
        mov ecx, dword ptr [edi + 0x8]
        push eax
        mov edx, dword ptr [ecx + 0x10]
        push edx
        mov eax, 0x5386a0  // string_draw_5386a0
        call eax
        lea eax, [esp + 0xe8]
        push 0x561368
        push eax
        mov eax, 0x54d687  // crt_sprintf
        call eax
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c3f0]
        add esp, 0x24
        push 0xff00ff00
        push 0x3f800000
        push ecx
        lea ecx, [esp + 0xd8]
        fstp dword ptr [esp]
        push esi
        push ecx
        mov eax, 0x402da0  // global_5b1910_get
        call eax
        mov edx, dword ptr [edi + 0x8]
        push eax
        mov eax, dword ptr [edx + 0x10]
        push eax
        mov eax, 0x5386a0  // string_draw_5386a0
        call eax
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xf8
        ret
    }
}
RE_HOOK(0x41eed0, snooper_hud_draw_41eed0, "81 ec f8 00 00 00");
