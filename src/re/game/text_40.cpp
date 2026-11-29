// Nachbauten aus dem Adressbereich 0x400000 bis 0x40ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const global_56078c_exchange = re::orig<int __cdecl(int)>(0x403030);
auto* const list_delete_safe = re::orig<int __cdecl(int)>(0x539000);
}  // namespace

// Schrift-Handle aus der Tabelle bei 0x5b190c, Index 0 bis 3, sonst bt_fatal.
// FUNCTION: STTA 0x402d70
int __cdecl font_get_402d70(int index) {
    if (index >= 4) bt_fatal(reinterpret_cast<const char*>(0x5608a0), index);
    return reinterpret_cast<int*>(0x5b190c)[index];
}
RE_HOOK(0x402d70, font_get_402d70, "56 8b 74 24 08 83 fe 04");

// Setzt global_56078c je nach Option +0x1c auf 1 oder 0 (alter Wert zurück, 0 ohne Optionen).
// FUNCTION: STTA 0x403040
int __cdecl options_apply_56078c_403040() {
    uint8_t* opt = options_get();
    if (!opt) return 0;
    return global_56078c_exchange(at(opt, 0x1c) != 0 ? 1 : 0);
}
RE_HOOK(0x403040, options_apply_56078c_403040, "e8 8b ff ff ff 85 c0");

// FUNCTION: STTA 0x405800
int __cdecl input_dispatch_825_405800(int, int, void* c) {
    int target = at<int>(at<void*>(c, 0xc), 0x14);
    return target ? input_dispatch(target, 0x825, c, nullptr) : 0;
}
RE_HOOK(0x405800, input_dispatch_825_405800, "8b 4c 24 0c 8b 41 0c");

// FUNCTION: STTA 0x405860
int __cdecl input_dispatch_824_405860(int, void* b, void* c) {
    int target = at<int>(at<void*>(c, 0xc), 0x14);
    return target ? input_dispatch(target, 0x824, c, at<void*>(b, 8)) : 0;
}
RE_HOOK(0x405860, input_dispatch_824_405860, "8b 4c 24 0c 8b 41 0c");

// Listenknoten +0x10 löschen (falls gesetzt), +4 auf 1.
// FUNCTION: STTA 0x407fe0
int __cdecl obj_clear_list_407fe0(void* p) {
    if (at<int>(p, 0x10)) {
        list_delete_safe(at<int>(p, 0x10));
        at<int>(p, 0x10) = 0;
    }
    at<int>(p, 4) = 1;
    return 1;
}
RE_HOOK(0x407fe0, obj_clear_list_407fe0, "56 8b 74 24 08 8b 46 10");

// FUNCTION: STTA 0x4084f0
int __cdecl input_dispatch_1c16_4084f0(void* p) {
    if (!p) return 0;
    return input_dispatch(at<int>(p, 0xcc), 0x1c16, nullptr, nullptr);
}
RE_HOOK(0x4084f0, input_dispatch_1c16_4084f0, "8b 44 24 04 85 c0");

namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_init = re::orig<void* __cdecl(void*)>(0x53bf30);
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);
auto* const heap_alloc_zero = re::orig<void* __cdecl(int heap, int size)>(0x5323e0);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const global_5b1bb0_get = re::orig<int __cdecl()>(0x404190);
auto* const frame_stats_update = re::orig<void __cdecl()>(0x533d10);
auto* const fpu_set_render_mode = re::orig<int __cdecl(int*)>(0x533f80);
auto* const fpu_restore = re::orig<void __cdecl(int)>(0x533fd0);
auto* const views_render = re::orig<void __cdecl()>(0x5361e0);
auto* const message_queue_flush = re::orig<void __cdecl()>(0x537f60);
auto* const app_quit_requested = re::orig<int __cdecl()>(0x533f70);
int& g_main_heap = re::global<int>(0x869d3c);
void* as_ptr(int v) { return reinterpret_cast<void*>(static_cast<intptr_t>(v)); }
}  // namespace

// Ein Schritt der Hauptschleife: Frame-Statistik, Rechenmodus setzen, Ansichten zeichnen, Modus zurück, Nachrichten.
// FUNCTION: STTA 0x402410
int __cdecl frame_step_402410() {
    int saved = 0;
    frame_stats_update();
    int changed = fpu_set_render_mode(&saved);
    views_render();
    if (changed) fpu_restore(saved);
    message_queue_flush();
    return app_quit_requested();
}
RE_HOOK(0x402410, frame_step_402410, "51 56 e8 f9 18 13 00 8d 44 24 04");

// Vier Zeiger ab +0x1c freigeben und auf 0 setzen.
// FUNCTION: STTA 0x402e40
int __cdecl free_ptrs_1c_402e40(void* p) {
    int r = 0;
    int* q = &at<int>(p, 0x1c);
    for (int i = 0; i < 4; ++i, ++q) {
        r = *q;
        if (r) {
            r = heap_free_4aee60(r);
            *q = 0;
        }
    }
    return r;
}
RE_HOOK(0x402e40, free_ptrs_1c_402e40, "8b 44 24 04 56 57 bf 04 00 00 00");

// UUID aus Text lesen (UuidFromStringA, stdcall über die Importtabelle), bei Fehler bt_fatal und 0.
// FUNCTION: STTA 0x4039d0
int __cdecl uuid_from_string_4039d0(unsigned char* text, void* uuid) {
    using UuidFromStringFn = long(__stdcall*)(unsigned char*, void*);
    auto fn = reinterpret_cast<UuidFromStringFn>(re::global<uintptr_t>(0x55c180));
    if (fn(text, uuid) != 0) {
        bt_fatal(reinterpret_cast<const char*>(0x560aac), text);
        return 0;
    }
    return 1;
}
RE_HOOK(0x4039d0, uuid_from_string_4039d0, "8b 44 24 08 56 8b 74 24 08 50");

// FUNCTION: STTA 0x404250
int __cdecl input_dispatch_1018_1017_404250(int a) {
    int r = input_dispatch(global_5b1bb0_get(), 0x1018, nullptr, nullptr);
    input_dispatch(global_5b1bb0_get(), 0x1017, as_ptr(a), nullptr);
    return r;
}
RE_HOOK(0x404250, input_dispatch_1018_1017_404250, "56 6a 00 6a 00 68 18 10 00 00");

// Nachricht 0x817 bzw. 0x816 an den Empfänger p->+0xc zustellen (p und b als Daten).
// FUNCTION: STTA 0x4043b0
int __cdecl message_deliver_817_4043b0(void* p, int b, int, int d) {
    return message_deliver(at<int>(p, 0xc), d, 0x817, reinterpret_cast<int>(p), b);
}
RE_HOOK(0x4043b0, message_deliver_817_4043b0, "56 8b 4c 24 08 83 ec 0c");

// FUNCTION: STTA 0x4043e0
int __cdecl message_deliver_816_4043e0(void* p, int b, int, int d) {
    return message_deliver(at<int>(p, 0xc), d, 0x816, reinterpret_cast<int>(p), b);
}
RE_HOOK(0x4043e0, message_deliver_816_4043e0, "56 8b 4c 24 08 83 ec 0c");

// Neue Liste (12 Byte, genullt) im Hauptheap, +8 = 0.
// FUNCTION: STTA 0x404c30
void* __cdecl list_new_404c30() {
    void* p = heap_alloc_zero(g_main_heap, 0xc);
    if (p) {
        list_init(p);
        at<int>(p, 8) = 0;
    }
    return p;
}
RE_HOOK(0x404c30, list_new_404c30, "a1 3c 9d 86 00 56 6a 0c 50");

// Listenknoten (20 Byte) mit zwei Werten ab +8, +0x10 = 0.
// FUNCTION: STTA 0x4053b0
void* __cdecl list_node_new_4053b0(int a, int b) {
    void* p = heap_alloc(g_main_heap, 0x14);
    if (!p) return nullptr;
    list_init(p);
    at<int>(p, 8) = a;
    at<int>(p, 0xc) = b;
    at<int>(p, 0x10) = 0;
    return p;
}
RE_HOOK(0x4053b0, list_node_new_4053b0, "a1 3c 9d 86 00 56 6a 14 50");

// Knoten mit Wert +8 == v suchen.
// FUNCTION: STTA 0x405440
void* __cdecl list_find_by_8_405440(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(n, 8) == v) return n;
    return nullptr;
}
RE_HOOK(0x405440, list_find_by_8_405440, "56 8b 74 24 08 57 56");

// Objekt (Wert +8 des Knotens) mit Feld +0x10 == v suchen.
// FUNCTION: STTA 0x405530
void* __cdecl list_find_obj_by_10_405530(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(at<void*>(n, 8), 0x10) == v) return at<void*>(n, 8);
    return nullptr;
}
RE_HOOK(0x405530, list_find_obj_by_10_405530, "56 8b 74 24 08 57 56");

// FUNCTION: STTA 0x405670
int __cdecl list_set_obj_48_405670(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n)) at<int>(at<void*>(n, 8), 0x48) = v;
    return 0;
}
RE_HOOK(0x405670, list_set_obj_48_405670, "56 8b 74 24 08 56");

// Bit 2 (Wert 4) von +0x4c setzen (flag == 1) oder löschen, alter Wert des Bits als Ergebnis.
// FUNCTION: STTA 0x4056e0
uint32_t __cdecl obj_set_flag4_4056e0(void* p, int flag) {
    uint32_t old = at<uint32_t>(p, 0x4c);
    at<uint32_t>(p, 0x4c) = (old & ~4u) | (flag == 1 ? 4u : 0u);
    return (old >> 2) & 1;
}
RE_HOOK(0x4056e0, obj_set_flag4_4056e0, "8b 54 24 04 56 8b 74 24 0c");

// FUNCTION: STTA 0x4057a0
int __cdecl list_set_obj_14_4057a0(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n)) at<int>(at<void*>(n, 8), 0x14) = v;
    return 0;
}
RE_HOOK(0x4057a0, list_set_obj_14_4057a0, "56 8b 74 24 08 56");

// FUNCTION: STTA 0x4057d0
int __cdecl list_set_obj_18_4057d0(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n)) at<int>(at<void*>(n, 8), 0x18) = v;
    return 0;
}
RE_HOOK(0x4057d0, list_set_obj_18_4057d0, "56 8b 74 24 08 56");

namespace {
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const node_delete_404de0 = re::orig<int __cdecl(void*)>(0x404de0);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const locale_current_index = re::orig<int __cdecl()>(0x4017b0);
}  // namespace

// GUID als Text in den festen Puffer 0x5b1b30 (höchstens 100 Zeichen), bei Fehler bt_fatal und 0.
// FUNCTION: STTA 0x403970
char* __cdecl guid_to_string_403970(void* uuid) {
    using ToStringFn = long(__stdcall*)(void*, unsigned char**);
    using FreeFn = long(__stdcall*)(unsigned char**);
    char* buf = &re::global<char>(0x5b1b30);
    *buf = 0;
    unsigned char* text = nullptr;
    if (re::global<ToStringFn>(0x55c184)(uuid, &text) == 0 && text) {
        strncpy_crt(buf, reinterpret_cast<const char*>(text), 100);
        re::global<FreeFn>(0x55c188)(&text);
        return buf;
    }
    bt_fatal(reinterpret_cast<const char*>(0x560a84));
    return nullptr;
}
RE_HOOK(0x403970, guid_to_string_403970, "8b 4c 24 04 8d 44 24 04 50 51");

// FUNCTION: STTA 0x4041a0
int __cdecl input_dispatch_1014_4041a0(int a, int b, int c, int d, int e) {
    int msg[4] = {d, a, b, c};
    return input_dispatch(global_5b1bb0_get(), 0x1014, msg, as_ptr(e));
}
RE_HOOK(0x4041a0, input_dispatch_1014_4041a0, "83 ec 10 8b 4c 24 14 8b 54 24 18");

// Nachricht 0x814 an das Objekt in 0x5d2224; bei Antwort oder flag != 0 wird es vergessen. Ergebnis 1, wenn nichts offen ist.
// FUNCTION: STTA 0x404300
int __cdecl message_deliver_814_404300(int flag) {
    int& g = re::global<int>(0x5d2224);
    int p = g;
    if (!p) return 1;
    int r = message_deliver(at<int>(as_ptr(p), 0xc), at<int>(as_ptr(p), 0x68), 0x814, p, flag);
    if (r != 0 || flag != 0) {
        g = 0;
        return 1;
    }
    return 0;
}
RE_HOOK(0x404300, message_deliver_814_404300, "8b 0d 24 22 5d 00 83 ec 0c");

// Zweiergröße in Objektkoordinaten umrechnen: Versatz +0x20/+0x24 der Kette über +0x1c/+0x48, danach +0x40/+0x44 über +0x50.
// FUNCTION: STTA 0x404410
float* __cdecl vec2_sub_chain_404410(void* obj, const float* in, float* out) {
    out[0] = in[0];
    out[1] = in[1];
    for (void* p = at<void*>(obj, 0x1c); p; p = at<void*>(p, 0x48)) {
        out[0] -= at<float>(p, 0x20);
        out[1] -= at<float>(p, 0x24);
    }
    for (void* p = obj; p; p = at<void*>(p, 0x50)) {
        out[0] -= at<float>(p, 0x40);
        out[1] -= at<float>(p, 0x44);
    }
    return out;
}
RE_HOOK(0x404410, vec2_sub_chain_404410, "8b 54 24 08 8b 44 24 0c 56");

// Liste samt Knoten freigeben, jeder Knoten leert zuvor seine Unterliste bei +0x54.
// FUNCTION: STTA 0x404c60
int __cdecl list_destroy_nodes_404c60(void* list) {
    if (!list) return 0;
    for (void* n = list_first(list); n;) {
        void* next = list_next(list, n);
        while (void* c = list_first(&at<int>(n, 0x54))) node_delete_404de0(c);
        heap_free(n);
        n = next;
    }
    return heap_free(list);
}
RE_HOOK(0x404c60, list_destroy_nodes_404c60, "55 8b 6c 24 08 85 ed");

// Knoten mit gleichem Namen (ab +0xc, ohne Groß/Kleinschreibung) suchen.
// FUNCTION: STTA 0x404e00
void* __cdecl list_find_name_404e00(void* list, const char* name) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (strcmpi_crt(&at<char>(n, 0xc), name) == 0) return n;
    }
    return nullptr;
}
RE_HOOK(0x404e00, list_find_name_404e00, "53 56 57 8b 7c 24 10 57");

// Tabelle aus (Name, Wert)-Paaren, Ende bei Name 0: Wert zum Namen, sonst -1.
// FUNCTION: STTA 0x4051e0
int __cdecl name_table_lookup_4051e0(const char* name, int* table) {
    if (name && table) {
        for (int i = 0; table[i * 2]; ++i) {
            if (strcmpi_crt(reinterpret_cast<const char*>(table[i * 2]), name) == 0) return table[i * 2 + 1];
        }
    }
    return -1;
}
RE_HOOK(0x4051e0, name_table_lookup_4051e0, "53 55 8b 6c 24 0c 56 85 ed 57");

// FUNCTION: STTA 0x4054b0
int __cdecl input_dispatch_833_all_4054b0(void* a, void* list, void* c) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        input_dispatch(at<int>(at<void*>(n, 8), 0xc), 0x833, a, c);
    }
    return 0;
}
RE_HOOK(0x4054b0, input_dispatch_833_all_4054b0, "56 57 8b 7c 24 10 57");

// Nachricht 0x82f (flag == 1) oder 0x830 an alle Einträge der Liste.
// FUNCTION: STTA 0x4055b0
int __cdecl input_dispatch_82f_all_4055b0(void* list, int flag) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        input_dispatch(at<int>(at<void*>(n, 8), 0xc), (flag != 1) + 0x82f, nullptr, nullptr);
    }
    return 0;
}
RE_HOOK(0x4055b0, input_dispatch_82f_all_4055b0, "56 57 8b 7c 24 0c 57");

// Rechteck setzen: Mitte aus +0x20/+0x24 plus Versatz des Elternobjekts (+0x10/+0x14), Halbgrößen aus +0x28/+0x2c mal Konstante.
// FUNCTION: STTA 0x405750
__declspec(naked) int __cdecl rect_set_from_parent_405750(void*, void*) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fild dword ptr [eax + 0x28]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0x2c]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0x20]
        fadd dword ptr [ecx + 0x10]
        fadd st(0), st(2)
        fstp dword ptr [eax + 0x40]
        fild dword ptr [eax + 0x24]
        fadd dword ptr [ecx + 0x14]
        mov [eax + 0x1c], ecx
        fadd st(0), st(1)
        fstp dword ptr [eax + 0x44]
        fld st(0)
        fchs
        fstp dword ptr [eax + 0x34]
        fld st(1)
        fchs
        fstp dword ptr [eax + 0x30]
        fstp dword ptr [eax + 0x3c]
        fstp dword ptr [eax + 0x38]
        ret
    }
}
RE_HOOK(0x405750, rect_set_from_parent_405750, "8b 44 24 04 8b 4c 24 08 db 40 28");

// FUNCTION: STTA 0x4069c0
int __cdecl input_dispatch_843_4069c0(void* obj, int p2, int p3, int p4, int p5, int p6, int p7) {
    int msg[6];
    msg[0] = p3;
    msg[1] = p2;
    at<float>(msg, 8) = static_cast<float>(p5);
    at<float>(msg, 12) = static_cast<float>(p6);
    msg[4] = p4;
    msg[5] = p7;
    return input_dispatch(at<int>(obj, 0xc), 0x843, msg, nullptr);
}
RE_HOOK(0x4069c0, input_dispatch_843_4069c0, "83 ec 18 db 44 24 2c 8b 44 24 24");

// Zeichen in der Tabelle der aktuellen Sprache (Index 1 oder sonst) und des Modus (1 oder sonst) nachschlagen.
// Wie im Original steht in den oberen Bits von EAX die Tabellenadresse (Byte 0 durch das Zeichen ersetzt).
// FUNCTION: STTA 0x407010
int __cdecl char_table_lookup_407010(char c, int mode) {
    uint32_t table;
    if (locale_current_index() == 1)
        table = mode == 1 ? 0x560f40 : 0x560e40;
    else
        table = mode == 1 ? 0x560d40 : 0x560c40;
    uint8_t v = *reinterpret_cast<const uint8_t*>(table + static_cast<int>(c));
    return static_cast<int>((table & ~0xffu) | v);
}
RE_HOOK(0x407010, char_table_lookup_407010, "e8 9b a7 ff ff 48 8b 44 24 08");

// FUNCTION: STTA 0x407a80
int __cdecl obj_reset_407a80(void* p) {
    if (at<int>(p, 0x10)) {
        list_delete_safe(at<int>(p, 0x10));
        at<int>(p, 0x10) = 0;
    }
    if (at<int>(p, 0x2c)) {
        heap_free(at<void*>(p, 0x2c));
        at<int>(p, 0x2c) = 0;
    }
    at<int>(p, 0x20) = 0x3f800000;
    at<int>(p, 0x24) = 1;
    return 1;
}
RE_HOOK(0x407a80, obj_reset_407a80, "56 8b 74 24 08 8b 46 10 85 c0");
