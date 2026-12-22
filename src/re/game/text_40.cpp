// Nachbauten aus dem Adressbereich 0x400000 bis 0x40ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
int& global_5d2224 = re::global<int>(0x5d2224);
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
void* as_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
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

// Nachricht 0x814 an das Objekt in 0x5d2224; bei Antwort oder flag != 0 wird es vergessen. Ergebnis 1, wenn nichts
// offen ist.
// FUNCTION: STTA 0x404300
int __cdecl message_deliver_814_404300(int flag) {
    int& g = global_5d2224;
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

// Zweiergröße in Objektkoordinaten umrechnen: Versatz +0x20/+0x24 der Kette über +0x1c/+0x48, danach +0x40/+0x44 über
// +0x50.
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

// Rechteck setzen: Mitte aus +0x20/+0x24 plus Versatz des Elternobjekts (+0x10/+0x14), Halbgrößen aus +0x28/+0x2c mal
// Konstante.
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

namespace {
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
using TimeGetFn = DWORD(WINAPI*)();
TimeGetFn& time_get_55c230 = re::global<TimeGetFn>(0x55c230);  // IAT-Eintrag timeGetTime
const float& g_float_55c2f0 = re::global<const float>(0x55c2f0);
int& g_560788 = re::global<int>(0x560788);
int& g_560790 = re::global<int>(0x560790);
int& g_560794 = re::global<int>(0x560794);
int& g_560798 = re::global<int>(0x560798);
const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
uint8_t* bytes_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
}  // namespace

// Terrain vorladen: Meldungen ins Log, Texturen über Eintrag +0x90 der Renderer-Tabelle laden, Dauer in Sekunden.
// FUNCTION: STTA 0x4024e0
int __cdecl terrain_precache_4024e0(const char* name) {
    bt_log(str_at(0x560768));
    const DWORD t0 = time_get_55c230();
    const char* path = va_format(str_at(0x560754), name);
    bt_log(str_at(0x560738), path);
    uint8_t* table = renderer_table();
    const int display = display_get();
    const int cached = reinterpret_cast<int(__cdecl*)(int, const char*, int)>(at<void*>(table, 0x90))(display, path, 0);
    bt_log(str_at(0x560720), cached);
    const DWORD t1 = time_get_55c230();
    bt_log(str_at(0x5606ec), static_cast<double>(static_cast<int64_t>(static_cast<uint32_t>(t1 - t0))) *
                                 static_cast<double>(g_float_55c2f0));
    return 1;
}
RE_HOOK(0x4024e0, terrain_precache_4024e0, "83 ec 08 53 55 56 57 68 68 07 56 00");

// Terrain-LOD setzen (0, 2, sonst 1): Vorgabe aus Renderer-Eintrag +0x78 holen, Feld +0x54 je nach Stufe füllen,
// über Eintrag +0x74 zurückgeben. Rückgabe: alter Wert.
// FUNCTION: STTA 0x403070
int __cdecl terrain_lod_set_403070(int mode) {
    bt_log(str_at(0x560948), mode);
    const int old = g_560788;
    const int handle = global_5b7e94_get();
    const int display = display_get();
    uint8_t* table = renderer_table();
    if (display != 0 && table != nullptr && handle != 0) {
        g_560788 = mode;
        uint32_t desc[24] = {};
        reinterpret_cast<void(__cdecl*)(uint32_t*)>(at<void*>(table, 0x78))(desc);
        desc[0] = 0x402000;
        desc[21] = static_cast<uint32_t>(mode == 0 ? g_560790 : (mode == 2 ? g_560798 : g_560794));
        reinterpret_cast<void(__cdecl*)(int, uint32_t*)>(at<void*>(table, 0x74))(handle, desc);
    }
    return old;
}
RE_HOOK(0x403070, terrain_lod_set_403070, "83 ec 60 53 55 56 57 8b 7c 24 74");

int __cdecl path_append_4038fc(int, char* dest);

// Vorstufe von path_append_4038fc, nur als Direktwert erreichbar: EDX = erstes Stapelargument (Zeichenkette); leer
// gibt 0 zurück, sonst weiter in 0x4038fc mit EDX als Registerargument. naked asm 1:1 bis auf den Sprung.
// FUNCTION: STTA 0x4038f0
__declspec(naked) int __cdecl path_append_nonempty_4038f0(const char* /*s*/, char* /*dest*/) {
    __asm {
        mov edx, dword ptr [esp + 4]
        cmp byte ptr [edx], 0
        jne L_tail
        xor eax, eax
        ret
    L_tail:
        jmp path_append_4038fc
    }
}
RE_HOOK(0x4038f0, path_append_nonempty_4038f0, "8b 54 24 04 80 3a 00");

// Pfad anhängen: erst der String bei 0x5604e8 an das Ziel (zweites Stapelargument), dann der String in EDX,
// außer er ist genau ".". EDX ist ein Registerargument, das erste Stapelargument bleibt unbenutzt. Rückgabe 1.
// FUNCTION: STTA 0x4038fc
__declspec(naked) int __cdecl path_append_4038fc(int, char* dest) {
    __asm {
        push ebx
        push ebp
        push esi
        push edi
        mov edi, 0x5604e8
        or ecx, 0xffffffff
        xor eax, eax
        mov ebx, [esp + 0x18]
        repne scasb
        not ecx
        sub edi, ecx
        mov esi, edi
        mov ebp, ecx
        mov edi, ebx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, ebp
        dec edi
        shr ecx, 2
        rep movsd
        mov ecx, ebp
        and ecx, 3
        rep movsb
        cmp byte ptr [edx], 0x2e
        jnz Lcopy
        mov al, [edx + 1]
        test al, al
        jz Ldone
    Lcopy:
        mov edi, edx
        or ecx, 0xffffffff
        xor eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov esi, edi
        mov edx, ecx
        mov edi, ebx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, edx
        dec edi
        shr ecx, 2
        rep movsd
        mov ecx, edx
        and ecx, 3
        rep movsb
    Ldone:
        pop edi
        pop esi
        pop ebp
        mov eax, 1
        pop ebx
        ret
    }
}
RE_HOOK(0x4038fc, path_append_4038fc, "53 55 56 57 bf e8 04 56 00 83 c9 ff");

// Knoten (0x60 Byte) am Ende der Liste anlegen: +8 Liste, +0xc Name, +0x4c/+0x50 Werte, +0x54 Unterliste, Zähler +8 der
// Liste.
// FUNCTION: STTA 0x404cd0
void* __cdecl list_node_create_404cd0(void* list, const char* name, int a, int b) {
    void* n = heap_alloc_zero(g_main_heap, 0x60);
    if (!n) return nullptr;
    list_init(n);
    list_push_back(list, n);
    at<void*>(n, 8) = list;
    std::memcpy(bytes_at(n, 0xc), name, std::strlen(name) + 1);
    at<int>(n, 0x5c) = 0;
    at<int>(n, 0x4c) = a;
    at<int>(n, 0x50) = b;
    at<int>(list, 8) += 1;
    list_init(bytes_at(n, 0x54));
    return n;
}
RE_HOOK(0x404cd0, list_node_create_404cd0, "a1 3c 9d 86 00 53 6a 60 50");

// Unterknoten (0x6c Byte) an die Unterliste +0x54 des Elternknotens anhängen, Name (64 Zeichen) kopieren, Zähler +0x5c
// erhöhen.
// FUNCTION: STTA 0x404d60
void* __cdecl list_subnode_create_404d60(void* parent, const char* name, int a, int b, int c, int d) {
    void* n = heap_alloc_zero(g_main_heap, 0x6c);
    if (!n) return nullptr;
    list_push_back(bytes_at(parent, 0x54), n);
    at<int>(n, 0x10) = b;
    at<int>(n, 0x14) = c;
    at<int>(n, 0xc) = a;
    at<int>(n, 8) = 0;
    at<int>(n, 0x18) = d;
    at<int>(n, 0x1c) = 0;
    strncpy_crt(reinterpret_cast<char*>(bytes_at(n, 0x20)), name, 0x40);
    at<int>(parent, 0x5c) += 1;
    return n;
}
RE_HOOK(0x404d60, list_subnode_create_404d60, "a1 3c 9d 86 00 56 6a 6c 50");

// Alle Knoten der Liste: Rechteck aus Mitte (+0x20/+0x24 plus Versatz des Elternobjekts +0x1c) und Halbgrößen
// (+0x28/+0x2c mal Konstante) berechnen, dazu zwei Gleitkomma-Versätze als Argumente. x87 bitgleich.
// FUNCTION: STTA 0x405600
__declspec(naked) int __cdecl rect_update_all_405600(void* list, float dx, float dy) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push esi
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz Lend
    Lloop:
        mov ecx, [eax + 8]
        push eax
        push esi
        fild dword ptr [ecx + 0x28]
        mov edx, [ecx + 0x1c]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [ecx + 0x2c]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [ecx + 0x20]
        fadd dword ptr [edx + 0x10]
        fadd st(0), st(2)
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [ecx + 0x40]
        fild dword ptr [ecx + 0x24]
        fadd dword ptr [edx + 0x14]
        fadd st(0), st(1)
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [ecx + 0x44]
        fld st(0)
        fchs
        fstp dword ptr [ecx + 0x34]
        fld st(1)
        fchs
        fstp dword ptr [ecx + 0x30]
        fstp dword ptr [ecx + 0x3c]
        fstp dword ptr [ecx + 0x38]
        mov eax, 0x53bf90
        call eax
        add esp, 8
        test eax, eax
        jnz Lloop
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x405600, rect_update_all_405600, "56 8b 74 24 08 56 e8 35 6b 13 00");

// Objekt einmalig initialisieren (nicht, wenn +0 schon 1): Felder setzen, 0x200 Byte Tabelle (16 Einträge je 0x20 Byte)
// anlegen und die Listen in den Einträgen (+4) löschen. Rückgabe 1, 0 bei Fehlschlag oder wenn schon initialisiert.
// FUNCTION: STTA 0x407f40
int __cdecl obj_init_table_407f40(void* obj, int* src) {
    if (at<int>(obj, 0) == 1) return 0;
    at<int>(obj, 0x24) = 1;
    at<int>(obj, 0x20) = 0x3f800000;
    at<int>(obj, 4) = 0;
    at<int>(obj, 8) = src[0];
    at<int>(obj, 0x30) = src[1];
    at<int>(obj, 0x34) = 0;
    if (at<int>(obj, 0x2c) == 0) {
        void* t = heap_alloc_zero(g_main_heap, 0x200);
        at<void*>(obj, 0x2c) = t;
        if (!t) return 0;
    }
    uint32_t i = 0;
    do {
        void* table = at<void*>(obj, 0x2c);
        at<int>(table, i) = 0;
        const int list = at<int>(at<void*>(obj, 0x2c), i + 4);
        if (list) list_delete_safe(list);
        at<int>(at<void*>(obj, 0x2c), i + 4) = 0;
        i += 0x20;
    } while (i < 0x200);
    at<int>(obj, 0) = 1;
    return 1;
}
RE_HOOK(0x407f40, obj_init_table_407f40, "53 56 8b 74 24 0c 83 3e 01");

// Tabelle (+0x1c, +0x18 Einträge je 0x28 Byte): Listen in den Einträgen (+0x24) löschen, Tabelle freigeben.
// FUNCTION: STTA 0x409850
int __cdecl obj_free_table_409850(void* obj) {
    if (at<int>(obj, 0x1c) == 0) return 1;
    uint32_t i = 0;
    if (at<uint32_t>(obj, 0x18) != 0) {
        uint32_t off = 0;
        do {
            const int list = at<int>(at<void*>(obj, 0x1c), off + 0x24);
            if (list) {
                list_delete_safe(list);
                at<int>(at<void*>(obj, 0x1c), off + 0x24) = 0;
            }
            ++i;
            off += 0x28;
        } while (i < at<uint32_t>(obj, 0x18));
    }
    heap_free(at<void*>(obj, 0x1c));
    at<int>(obj, 0x1c) = 0;
    return 1;
}
RE_HOOK(0x409850, obj_free_table_409850, "56 8b 74 24 08 8b 46 1c 85 c0");

// ---- Paket w8_0: kleine Funktionen bis 250 Byte im Bereich 0x40xxxx ----
namespace {
auto* const driver_unload = re::orig<int __cdecl(int)>(0x531b50);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const input_device_find_by_mask_5337b0 = re::orig<int __cdecl(int)>(0x5337b0);
// (Gerät, Rückruf nach dem Lesen der Tastatur, Feld +0x488)
auto* const field488_set_533530 = re::orig<int __cdecl(int, int)>(0x533530);
auto* const node_reparent_537f10 = re::orig<int __cdecl(int, int)>(0x537f10);
auto* const list_last_or_dispatch_12a_49ae40 = re::orig<int __cdecl(int)>(0x49ae40);
auto* const entry_pop_last_49afd0 = re::orig<int __cdecl(int)>(0x49afd0);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
int& global_5d222c = re::global<int>(0x5d222c);
const float& g_float_55c35c = re::global<const float>(0x55c35c);
}  // namespace

int __cdecl locale_find_by_ext(const char* ext);  // locale.cpp

// FUNCTION: STTA 0x4014d0
int __cdecl driver_unload_4014d0(int a) {
    return driver_unload(a);
}
RE_HOOK(0x4014d0, driver_unload_4014d0, "8b 44 24 04 50");

// FUNCTION: STTA 0x4041f0
int __cdecl input_dispatch_1014_zero_4041f0() {
    return input_dispatch_1014_4041a0(0, 0, 0, 0, 0);
}
RE_HOOK(0x4041f0, input_dispatch_1014_zero_4041f0, "6a 00 6a 00 6a 00 6a 00 6a 00");

// FUNCTION: STTA 0x405590
int __cdecl find_next_by_key_405590(int a, int b) {
    return list_58_find_next_by_key_539f20(a, 0, b);
}
RE_HOOK(0x405590, find_next_by_key_405590, "8b 44 24 08 8b 4c 24 04 50 6a 00");

// Wie 0x4041a0 mit d = 1 und einem Block {?, d, e} als Gerät (das erste Feld bleibt im Original unbelegt).
// FUNCTION: STTA 0x404210
int __cdecl input_dispatch_1014_p4_404210(int a, int b, int c, int d, int e) {
    int dev[3] = {0, d, e};
    return input_dispatch_1014_4041a0(a, b, c, 1, reinterpret_cast<int>(dev));
}
RE_HOOK(0x404210, input_dispatch_1014_p4_404210, "83 ec 0c 8b 44 24 1c 8b 4c 24 20");

// Rückruf der Tastatur setzen (a == 1: input_swap_keys_2c_15_401a90, sonst keiner). Das Original legt den Rückruf
// zuerst auf den Stapel, ruft input_device_find_by_mask_5337b0(2), räumt nur dessen Argument ab und übergibt den
// Rückruf als zweites Argument an field488_set_533530 (Stapel doppelt genutzt).
// FUNCTION: STTA 0x401ad0
int __cdecl field488_set_from_flag_401ad0(int a) {
    return field488_set_533530(input_device_find_by_mask_5337b0(2), a == 1 ? 0x401a90 : 0);
}
RE_HOOK(0x401ad0, field488_set_from_flag_401ad0, "83 7c 24 04 01 75 19 68 90 1a 40 00");

// Für jeden Knoten der Liste obj_set_flag4_4056e0(Knoten +8, flag).
// FUNCTION: STTA 0x4056a0
int __cdecl obj_set_flag4_list_4056a0(void* list, int flag) {
    for (void* n = list_first(list); n; n = list_next(list, n)) obj_set_flag4_4056e0(at<void*>(n, 8), flag);
    return 0;
}
RE_HOOK(0x4056a0, obj_set_flag4_list_4056a0, "56 57 8b 7c 24 0c 57");

// Tabelle aus Einträgen zu 12 Byte {Ergebnis, Index, Schlüssel}: Ergebnis = list_58_find_next_by_key(src[+0xc][Index],
// 0, Schlüssel).
// FUNCTION: STTA 0x4037b0
int __cdecl table_resolve_4037b0(void* base, void* src, int count) {
    int r = 0;
    if (count > 0) {
        int* e = reinterpret_cast<int*>(static_cast<uint8_t*>(base) + 4);
        do {
            r = list_58_find_next_by_key_539f20(at<int*>(src, 0xc)[e[0]], 0, e[1]);
            e[-1] = r;
            e += 3;
        } while (--count);
    }
    return r;
}
RE_HOOK(0x4037b0, table_resolve_4037b0, "57 8b 7c 24 10 85 ff 7e 2f");

// Für jeden Knoten der Liste node_reparent_537f10(Knoten +8 -> +0xc, b).
// FUNCTION: STTA 0x405710
int __cdecl node_reparent_list_405710(void* list, int b) {
    for (void* n = list_first(list); n; n = list_next(list, n)) node_reparent_537f10(at<int>(at<void*>(n, 8), 0xc), b);
    return 0;
}
RE_HOOK(0x405710, node_reparent_list_405710, "56 57 8b 7c 24 0c 57");

// FUNCTION: STTA 0x405820
int __cdecl input_dispatch_826_405820(int a, int b, int c, int d) {
    input_dispatch_825_405800(a, b, as_ptr(c));
    int target = at<int>(at<void*>(as_ptr(d), 0xc), 0x14);
    return target ? input_dispatch(target, 0x826, as_ptr(c), as_ptr(d)) : 0;
}
RE_HOOK(0x405820, input_dispatch_826_405820, "8b 44 24 08 8b 4c 24 04 56");

// FUNCTION: STTA 0x40dec0
int __cdecl obj_reset_if_state_40dec0(void* p) {
    int n = list_last_or_dispatch_12a_49ae40(at<int>(p, 0x26c));
    if (n && at<int>(as_ptr(n), 8) == 0xf && at<int>(as_ptr(n), 0x14) == 1) {
        at<int>(p, 0x7c) = 0;
        at<int>(p, 0x1bc) = 0;
        return entry_pop_last_49afd0(at<int>(p, 0x26c));
    }
    return n;
}
RE_HOOK(0x40dec0, obj_reset_if_state_40dec0, "56 8b 74 24 08 8b 86 6c 02 00 00");

// Merkt p in 0x5d2224 und schickt 0x813, wenn das vorige Objekt dort losgelassen werden konnte (404300). Das letzte
// Argument der Nachricht ist im Original ein Stapelrest, hier 0.
// FUNCTION: STTA 0x404360
int __cdecl message_813_if_changed_404360(int p) {
    if (global_5d2224 == p) return p;
    if (message_deliver_814_404300(0) == 0) return 0;
    global_5d2224 = p;
    return message_deliver(at<int>(as_ptr(p), 0xc), at<int>(as_ptr(p), 0x68), 0x813, p, 0);
}
RE_HOOK(0x404360, message_813_if_changed_404360, "a1 24 22 5d 00 83 ec 0c 56");

// Nachricht 0x124 mit "Computer" an das Ziel aus global_5b7ec4_get, mit der Antwort (+8) Block {0x23, Wert, ..., 1} per
// 0x49ade0.
// FUNCTION: STTA 0x4080a0
int __cdecl dispatch_computer_23_4080a0() {
    int d = input_dispatch(global_5b7ec4_get(), 0x124, as_ptr(0x56107c), nullptr);
    int msg[16] = {};
    msg[0] = 0x23;
    msg[1] = at<int>(as_ptr(d), 8);
    msg[10] = 1;
    return dispatch_113_49ade0(reinterpret_cast<int>(msg), 0);
}
RE_HOOK(0x4080a0, dispatch_computer_23_4080a0, "83 ec 40 57 6a 00 68 7c 10 56 00");

// Knoten samt Unterknoten (Liste +0x54) freigeben, Referenzzähler an +0x68 herunterzählen.
// FUNCTION: STTA 0x404b50
int __cdecl node_destroy_404b50(int p) {
    if (!p) return 0;
    if (p == global_5d2224) message_deliver_814_404300(1);
    if (p == global_5d222c) global_5d222c = 0;
    void* list = static_cast<uint8_t*>(as_ptr(p)) + 0x54;
    while (void* n = list_first(list)) node_destroy_404b50(reinterpret_cast<int>(n));
    list_remove(as_ptr(p));
    int* rc = at<int*>(as_ptr(p), 0x68);
    heap_free(as_ptr(p));
    if (rc && --*rc == 0) {
        heap_free(as_ptr(rc[2]));
        heap_free(rc);
    }
    return 1;
}
RE_HOOK(0x404b50, node_destroy_404b50, "56 8b 74 24 08 33 c0 85 f6");

// FUNCTION: STTA 0x4098c0
int __cdecl obj_init_from_desc_4098c0(int* a, int* b) {
    if (b[0] != 0) {
        if (a[0] == 1) return 0;
        a[6] = b[0];
        a[5] = b[3];
        a[2] = b[4];
        a[3] = b[5];
        a[1] = 0;
        a[4] = b[6];
        float f;
        std::memcpy(&f, &a[4], 4);
        f = f + g_float_55c35c;
        std::memcpy(&a[4], &f, 4);
        a[8] = b[2];
        uint8_t* t = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, a[6] * 0x28));
        a[7] = reinterpret_cast<int>(t);
        if (!t) return 0;
        for (uint32_t i = 0; i < static_cast<uint32_t>(a[6]); ++i) {
            *reinterpret_cast<int*>(t + i * 0x28) = 0;
            *reinterpret_cast<int*>(t + i * 0x28 + 0x24) = 0;
        }
        a[0] = 1;
    }
    return 1;
}
RE_HOOK(0x4098c0, obj_init_from_desc_4098c0, "8b 44 24 08 56 8b 08 85 c9");

// Nachricht 0x35fff an den Handler (Tabelle über +0x50 -> +0x74 -> +8, Slot +0x74) mit Block aus table_560990_entry(1).
// FUNCTION: STTA 0x404040
int __cdecl msg_35fff_404040(int a, int b) {
    uint32_t blk[24] = {};
    typedef int(__cdecl * HandlerFn)(int, void*);
    int vt = at<int>(at<void*>(at<void*>(as_ptr(a), 0x50), 0x74), 8);
    blk[5] = 0x3f800000;
    blk[6] = 0x3f800000;
    blk[7] = at<uint32_t>(as_ptr(b), 0x14);
    blk[8] = at<uint32_t>(as_ptr(b), 0x18);
    blk[1] = at<uint32_t>(table_560990_entry(1), 0);
    blk[2] = at<uint32_t>(table_560990_entry(1), 4);
    blk[3] = at<uint32_t>(table_560990_entry(1), 8);
    blk[4] = at<uint32_t>(table_560990_entry(1), 0xc);
    blk[0] = 0x35fff;
    reinterpret_cast<HandlerFn>(at<void*>(as_ptr(vt), 0x74))(a, blk);
    return 1;
}
RE_HOOK(0x404040, msg_35fff_404040, "83 ec 60 53 56 57 8b 7c 24 70");

// Liest HKLM\software\BTS\Locale\CurrentLocale und gibt das passende Locale zurück (0 bei Fehler).
// FUNCTION: STTA 0x4019a0
int __cdecl locale_registry_read_4019a0() {
    int result = 0;
    HKEY created = nullptr, opened = nullptr;
    DWORD disp = 0, type = 0, size = 0;
    BYTE buf[256];
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, reinterpret_cast<LPCSTR>(0x560054), 0, 0x2001f, &opened) == 0 &&
        RegCreateKeyExA(opened, reinterpret_cast<LPCSTR>(0x560380), 0, nullptr, 0, 0x2001f, nullptr, &created, &disp) ==
            0) {
        size = 0x100;
        if (RegQueryValueExA(created, reinterpret_cast<LPCSTR>(0x560370), nullptr, &type, buf, &size) == 0)
            result = locale_find_by_ext(reinterpret_cast<const char*>(buf));
    }
    if (created) RegCloseKey(created);
    created = nullptr;
    if (opened) RegCloseKey(opened);
    return result;
}
RE_HOOK(0x4019a0, locale_registry_read_4019a0, "81 ec 14 01 00 00 56 8d 44 24 08 57");

// ---- Funktionen bis 300 Byte (Paket w9_11)
namespace {
auto* const registry_set_binary_bts_531740 = re::orig<int __cdecl(const char*, const void*, uint32_t)>(0x531740);
auto* const view_point_to_root_5359a0 = re::orig<int __cdecl(void*, const float*, float*)>(0x5359a0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
float& g_const_55c32c = re::global<float>(0x55c32c);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, w2, Größe, 0, tail ab Wort 5) über 0x537960 eintragen.
int table_entry_call(int id, uint32_t callback, int w2, int size, const void* tail, size_t tail_len) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = w2;
    e.w[3] = size;
    e.w[4] = 0;
    if (tail) std::memcpy(&e.w[5], tail, tail_len);
    return table_entry_set_537960(e);
}
const char* game_str(uint32_t addr) {
    return &re::global<const char>(addr);
}
}  // namespace

// Schreibt 0x3c Byte unter dem Namen "Options" (0x560940) in die Registry.
// FUNCTION: STTA 0x402f70
int __cdecl options_registry_save_402f70(const void* data) {
    return registry_set_binary_bts_531740(game_str(0x560940), data, 0x3c);
}
RE_HOOK(0x402f70, options_registry_save_402f70, "8b 44 24 04 6a 3c 50 68 40 09 56 00");

// Punkt b ins Wurzelsystem von a+0x1c bringen (Ursprung a+0x40), danach den Versatz (+0x30, +0x34) addieren.
// Rückgabe: Ergebnis von view_point_to_root_5359a0.
// FUNCTION: STTA 0x405500
int __cdecl view_point_offset_405500(void* a, float* b) {
    const int r = view_point_to_root_5359a0(at<void*>(a, 0x1c), &at<float>(a, 0x40), b);
    b[0] = at<float>(a, 0x30) + b[0];
    b[1] = at<float>(a, 0x34) + b[1];
    return r;
}
RE_HOOK(0x405500, view_point_offset_405500, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Tabelleneintrag 0x3a (Rückruf 0x403b00, 8, 0x34).
// FUNCTION: STTA 0x403aa0
int __cdecl table_entry_set_3a_403aa0() {
    return table_entry_call(0x3a, 0x403b00, 8, 0x34, nullptr, 0) != 0;
}
RE_HOOK(0x403aa0, table_entry_set_3a_403aa0, "83 ec 34 56 57 83 ec 34 33 c0");

// Tabelleneintrag 0xf6 (Rückruf 0x40e190, 4, 4), Byte hinter dem Eintrag aus Global 0x5b188c.
// FUNCTION: STTA 0x40e130
int __cdecl table_entry_set_f6_40e130() {
    return table_entry_call(0xf6, 0x40e190, 4, 4, &re::global<uint8_t>(0x5b188c), 1) != 0;
}
RE_HOOK(0x40e130, table_entry_set_f6_40e130, "83 ec 34 56 57 b8 04 00 00 00");

// Meldung 0x1c14 mit +0x2e8 in die Warteschlange, +0x2e8 löschen und die drei Wörter ab +0x2ec nach +0x128 des Objekts
// +0x270 kopieren. Rückgabe: 0 oder 0x134 (der letzte Stand von EAX im Original).
// FUNCTION: STTA 0x40e0d0
int __cdecl message_1c14_flush_40e0d0(void* p) {
    if (!at<int>(p, 0x2e8)) return 0;
    message_queue_add_norc_5381f0(global_5b7ee4_get(), 0x1c14, at<int>(p, 0x2e8), 1);
    at<int>(p, 0x2e8) = 0;
    void* dst = at<void*>(p, 0x270);
    if (!dst) return 0;
    for (uint32_t off = 0x128; off < 0x134; off += 4) at<int>(dst, off) = at<int>(p, 0x2ec + (off - 0x128));
    return 0x134;
}
RE_HOOK(0x40e0d0, message_1c14_flush_40e0d0, "56 8b 74 24 08 8b 86 e8 02 00 00");

// Erzeugt die Sprites light/torchlight/fx_01 (Anzeigeobjekt +0x74 -> +8, Funktion +0x7c) und einen auf 0 gesetzten
// Eintragsblock (0x20 Byte je Eintrag, Zahl a[1]). 1 bei Erfolg, 0 bei Heap-Fehler.
// FUNCTION: STTA 0x408520
int __cdecl sprite_effects_init_408520(void* a, void* b) {
    at<int>(a, 0) = 0;
    at<int>(a, 4) = at<int>(b, 8);
    at<int>(a, 8) = at<int>(b, 0x14);
    at<int>(a, 0x1c) = 0;
    struct Sprite {
        uint32_t name;
        int slot;
    };
    static const Sprite sprites[] = {{0x5610b4, 0x20}, {0x561094, 0x24}, {0x561044, 0x28}};
    for (const Sprite& s : sprites) {
        uint8_t* vt = at<uint8_t*>(at<void*>(as_ptr(display_get()), 0x74), 8);
        reinterpret_cast<void(__cdecl*)(int, const char*, void*, int)>(at<void*>(vt, 0x7c))(
            display_get(), game_str(s.name), &at<int>(a, s.slot), 1);
    }
    at<int>(a, 0x30) = at<int>(b, 4);
    at<int>(a, 0x34) = 0;
    at<int>(a, 0x2c) = at<int>(b, 0);
    void* arr = heap_alloc_zero(g_main_heap, at<int>(a, 4) << 5);
    at<void*>(a, 0x18) = arr;
    if (!arr) return 0;
    for (uint32_t i = 0; i < at<uint32_t>(a, 4); ++i) {
        uint8_t* e = at<uint8_t*>(a, 0x18) + i * 0x20;
        at<int>(e, 4) = at<int>(b, 0xc);
        at<int>(e, 0) = at<int>(b, 0x10);
        at<int>(e, 0x14) = 0;
        at<int>(e, 0x18) = 0;
        at<int>(e, 0x1c) = 0;
    }
    return 1;
}
RE_HOOK(0x408520, sprite_effects_init_408520, "53 55 56 8b 74 24 10 57 8b 7c 24 18");

// Je nach +0xd4 die Werte +0x6c/+0x70 des Objekts +0xc4 (negiert, wenn +0xd4 == 0) nach +0x1d0/+0x1d4 und +-0x3e99999a
// nach +0x1d8, dann einen Eintrag (Typ 0xe, Position des Objekts, z + 0x55c32c) in die Liste über 0x538f00 und den
// Rückruf 0x40a150 setzen. Rückgabe: Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x40a050
void* __cdecl effect_spawn_40a050(void* p) {
    uint8_t* obj = at<uint8_t*>(p, 0);
    if (at<int>(p, 0xd4) != 0) {
        at<int>(p, 0x1d0) = at<int>(at<void*>(obj, 0xc4), 0x6c);
        at<int>(p, 0x1d4) = at<int>(at<void*>(obj, 0xc4), 0x70);
        at<uint32_t>(p, 0x1d8) = 0x3e99999a;
    } else {
        at<float>(p, 0x1d0) = -at<float>(at<void*>(obj, 0xc4), 0x6c);
        at<float>(p, 0x1d4) = -at<float>(at<void*>(obj, 0xc4), 0x70);
        at<uint32_t>(p, 0x1d8) = 0xbe99999a;
    }
    float loc[7];
    loc[0] = at<float>(obj, 0x20);
    loc[1] = at<float>(obj, 0x24);
    loc[2] = at<float>(obj, 0x28) + g_const_55c32c;
    loc[3] = 0;
    loc[4] = 0;
    loc[5] = 0;
    loc[6] = 1.0f;
    const int id = table_5bb148_int(0xe);
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), id, reinterpret_cast<const int*>(loc), 0x3d4ccccd,
                                       0x3d4ccccd, 0x3f800000, nullptr, 0x80a88);
    if (!e) return nullptr;
    return fields58_5c_set_538ee0(e, 0x40a150, at<int>(at<void*>(p, 0), 0x10));
}
RE_HOOK(0x40a050, effect_spawn_40a050, "83 ec 1c 56 8b 74 24 24");

// ---- Paket w10_0 (Funktionen bis 400 Byte)
namespace {
auto* const locale_set_language = re::orig<int __cdecl(int)>(0x401760);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
}  // namespace

// Sprachindex aus der Registry lesen, setzen und zurückgeben.
// FUNCTION: STTA 0x401a70
int __cdecl sub_401a70() {
    const int lang = locale_registry_read_4019a0();
    locale_set_language(lang);
    return lang;
}
RE_HOOK(0x401a70, sub_401a70, "56 e8 2a ff ff ff 8b f0 56");

// Sprache 0 setzen, Eingabegerät-Feld mit Flag 0 setzen, Rückgabe 1.
// FUNCTION: STTA 0x401700
int __cdecl sub_401700() {
    locale_set_language(0);
    field488_set_from_flag_401ad0(0);
    return 1;
}
RE_HOOK(0x401700, sub_401700, "6a 00 e8 59 00 00 00 6a 00");

// Nachricht 2 an das Ziel +0xc des Knotens (Daten +0x68), danach den Knoten zerstören. Die beiden letzten Argumente der
// Nachricht sind im Original nicht initialisierte Stapelreste (hier 0).
// FUNCTION: STTA 0x404be0
int __cdecl message_2_node_destroy_404be0(int p) {
    if (!p) return 0;
    message_deliver(at<int>(as_ptr(p), 0xc), at<int>(as_ptr(p), 0x68), 2, 0, 0);
    return node_destroy_404b50(p);
}
RE_HOOK(0x404be0, message_2_node_destroy_404be0, "83 ec 0c 33 c0 56 8b 74 24 14");

// Nachricht 0x82b an a4 und a3 (je an deren Ziel +0xc), dann, wenn a4 nicht der aktuelle Knoten (0x5d2224) ist, 0x813
// (wenn geändert) und 0x815 an a4. Rückgabe 1, wenn 0x815 gesendet wurde. Das letzte Argument der 0x82b-Nachrichten ist
// im Original ein nicht initialisierter Stapelrest (hier 0).
// FUNCTION: STTA 0x406a10
int __cdecl message_82b_815_406a10(int, int a2, int a3, int a4) {
    if (a4 == 0 && a3 == 0) return 0;
    if (a4) message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x82b, a4, 0);
    if (a3) message_deliver(at<int>(as_ptr(a3), 0xc), 0, 0x82b, a3, 0);
    if (a4 == global_5d2224 || a4 == 0) return 0;
    message_813_if_changed_404360(a4);
    message_deliver(at<int>(as_ptr(a4), 0xc), a2, 0x815, a3, a4);
    return 1;
}
RE_HOOK(0x406a10, message_82b_815_406a10, "83 ec 0c 53 8b 5c 24 1c 55 56");

// Zwei Effekt-Sprites über den Renderer laden (sprites/effects/Effects.ppm und fx_01.ppm) und je einen Eintrag in der
// Liste 0x539020 anlegen: Handle nach p+0xc und p+0x28. Danach Felder +0x10, +0x24, +0x20, +0x2c, +0 und +4 setzen.
// Rückgabe 0, wenn ein Eintrag fehlt, sonst 1.
// FUNCTION: STTA 0x407910
int __cdecl effects_sprites_init_407910(void* p) {
    using LoadFn = int(__cdecl*)(int display, const char* name, void* dst, int flag);
    auto load = [](uint32_t path) {
        int handle = 0;
        void* iface = at<void*>(at<void*>(as_ptr(display_get()), 0x74), 8);
        reinterpret_cast<LoadFn>(at<uintptr_t>(iface, 0x7c))(display_get(), reinterpret_cast<const char*>(path),
                                                             &handle, 1);
        return handle;
    };
    {
        const int handle = load(0x561060);
        const float uv[2] = {0.75f, 0.25f};
        const float sc[2] = {1.0f, 0.5f};
        const float off[2] = {0.25f, 0.25f};
        const float x[2] = {0.25f, 0.25f};
        void* e = list_869d20_add_entry_539020(handle, 0x666, reinterpret_cast<const int*>(uv),
                                               reinterpret_cast<const int*>(sc), reinterpret_cast<const int*>(off),
                                               reinterpret_cast<const int*>(x), 0x40000000);
        at<void*>(p, 0xc) = e;
        if (!e) return 0;
    }
    {
        const int handle = load(0x561044);
        const float uv[2] = {0.0f, 0.0f};
        const float sc[2] = {0.5f, 0.5f};
        const float off[2] = {0.5f, 0.5f};
        const float x[2] = {0.5f, 0.5f};
        void* e = list_869d20_add_entry_539020(handle, 0x666, reinterpret_cast<const int*>(uv),
                                               reinterpret_cast<const int*>(sc), reinterpret_cast<const int*>(off),
                                               reinterpret_cast<const int*>(x), 0x40000000);
        at<void*>(p, 0x28) = e;
        if (!e) return 0;
    }
    at<int>(p, 0x10) = 0;
    at<int>(p, 0x24) = 1;
    at<float>(p, 0x20) = 1.0f;
    at<int>(p, 0x2c) = 0;
    at<int>(p, 0) = 0;
    at<int>(p, 4) = 0;
    return 1;
}
RE_HOOK(0x407910, effects_sprites_init_407910, "83 ec 24 56 e8 37 ab ff ff 8b 40 74");

// ---- Paket w11_8
namespace {
void*& to = re::global<void*>(0x5b1b24);
void*& global_5d2228 = re::global<void*>(0x5d2228);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const main_window_center = re::orig<void __cdecl()>(0x403a20);
auto* const global_5b1b24_get = re::orig<int __cdecl()>(0x402db0);
auto* const message_deliver_recursive_nodata_538250 = re::orig<int __cdecl(void*, int, int, int)>(0x538250);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const tess_node_recycle_53e5b0 = re::orig<int __cdecl(void*)>(0x53e5b0);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const field8_set_53bee0 = re::orig<int __cdecl(void*, int)>(0x53bee0);
auto* const list_insert_sorted = re::orig<int __cdecl(void*, void*)>(0x53c050);
}  // namespace

// Tabelleneintrag 1 (Rückruf 0x4025f0, 4, 1) eintragen, Instanz 1 anlegen und in to (0x5b1b24) merken. Rückgabe:
// Instanz da.
// FUNCTION: STTA 0x402580
int __cdecl table_entry_1_register_402580() {
    table_entry_call(1, 0x4025f0, 4, 1, nullptr, 0);
    to = table_instance_new_5379f0(1, nullptr, 0, 0, 0);
    return to != nullptr;
}
RE_HOOK(0x402580, table_entry_1_register_402580, "83 ec 34 56 57 83 ec 34");

// Auflösung 640x480 ("Changing to user defined resolution"): Treiber über renderer_table +0x1c neu starten (sonst
// bt_fatal), Fenster zentrieren, Nachricht 0xe13 an to, Instanz 0x3b anlegen und nach p+0x2c schreiben. Rückgabe: die
// neue Instanz.
// FUNCTION: STTA 0x402e80
void* __cdecl change_resolution_640x480_402e80(void* p) {
    using ReinitFn = int(__cdecl*)(int display, int zero, HWND window, int flags);
    bt_log(reinterpret_cast<const char*>(0x560904), 0x280, 0x1e0);
    uint8_t* rt = renderer_table();
    const HWND window = get_main_window();
    const int display = display_get();
    if (reinterpret_cast<ReinitFn>(at<void*>(rt, 0x1c))(display, 0, window, 0x40) != 1) {
        bt_fatal(reinterpret_cast<const char*>(0x5605ac));
    }
    main_window_center();
    message_deliver_recursive_nodata_538250(as_ptr(global_5b1b24_get()), 0xe13, 0, 0);
    frame_stats_warmup();
    void* r = table_instance_new_5379f0(0x3b, at<void*>(p, 0), 0, 0x22, 0);
    at<void*>(p, 0x2c) = r;
    return r;
}
RE_HOOK(0x402e80, change_resolution_640x480_402e80, "56 68 e0 01 00 00 68 80 02 00 00");

// Rechteck-Block (Struktur +0x50 des Objekts a1: Position +0x10/+0x14 abgeschnitten, Maßstab 1.0, a3) bauen und
// an 0x53a900 geben. Die nicht gesetzten Wörter 0, 1, 7 sind im Original Stapelreste (hier 0).
// FUNCTION: STTA 0x404100
int __cdecl view_call_53a900_404100(int a1, int a2, int a3, int a4) {
    int s[13] = {};
    void* o = at<void*>(as_ptr(a1), 0x50);
    s[5] = static_cast<int>(static_cast<int64_t>(at<float>(o, 0x10)));
    s[6] = static_cast<int>(static_cast<int64_t>(at<float>(o, 0x14)));
    s[10] = 0x3f800000;
    s[11] = 0x3f800000;
    s[12] = a3;
    return quad_submit_53a900(a1, s, 0, 0, a4, a2);
}
RE_HOOK(0x404100, view_call_53a900_404100, "83 ec 34 8b 44 24 40 56 57");

// Knoten +0x34 freigeben, je Eintrag (0x20 Byte, Anzahl +4) des Feldes +0x18 die Zeiger +0x14 und +0x1c abbauen, dann
// das Feld freigeben. Rückgabe 1.
// FUNCTION: STTA 0x408730
int __cdecl obj_release_nodes_408730(void* p) {
    if (at<int>(p, 0x34)) {
        node_release_492030(at<void*>(p, 0x34));
        at<int>(p, 0x34) = 0;
    }
    if (at<uint32_t>(p, 4) != 0) {
        uint32_t off = 0;
        for (uint32_t i = 0; i < at<uint32_t>(p, 4); ++i, off += 0x20) {
            uint8_t* arr = at<uint8_t*>(p, 0x18);
            if (void* a = at<void*>(arr, off + 0x14)) {
                node_move_children_and_requeue_53f1f0(a);
                at<int>(at<uint8_t*>(p, 0x18), off + 0x14) = 0;
            }
            if (void* b = at<void*>(at<uint8_t*>(p, 0x18), off + 0x1c)) {
                tess_node_recycle_53e5b0(b);
                at<int>(at<uint8_t*>(p, 0x18), off + 0x1c) = 0;
            }
        }
    }
    if (at<int>(p, 0x18)) heap_free(at<void*>(p, 0x18));
    at<int>(p, 0x18) = 0;
    return 1;
}
RE_HOOK(0x408730, obj_release_nodes_408730, "53 56 8b 74 24 0c 33 db 8b 46 34");

// Kindknoten (0x6c Byte) anlegen: Besitzer p1 (oder +0x1c des Elternknotens), Elternknoten, Liste (Eltern +0x54, sonst
// 0x5d2228), Rechtecke p7 (+0x30, 4 Wörter) und p6 (+0x40, 2 Wörter), Flags aus p9, Instanz über 0x5379f0, nach p8
// sortiert einhängen. Zähler *p10 wird erhöht. Rückgabe: der Knoten, 0 ohne Besitzer oder bei Speichermangel.
// FUNCTION: STTA 0x404a30
void* __cdecl child_node_create_404a30(int p1, void* parent, int p3, int p4, int p5, const uint32_t* p6,
                                       const uint32_t* p7, int p8, int p9, int* p10) {
    void* list;
    if (!parent) {
        list = global_5d2228;
        if (!p1) return nullptr;
    } else {
        p1 = at<int>(parent, 0x1c);
        list = &at<uint8_t>(parent, 0x54);
    }
    if (p10) ++*p10;
    void* n = heap_alloc_zero(g_main_heap, 0x6c);
    if (!n) return nullptr;
    at<void*>(n, 0x50) = parent;
    at<int>(n, 0x10) = 0;
    at<int>(n, 0x14) = 0;
    at<int>(n, 0x18) = 0;
    at<int>(n, 0x4c) = 0;
    at<int*>(n, 0x68) = p10;
    at<int>(n, 0xc) = 0;
    at<int>(n, 0x64) = 0;
    at<int>(n, 0x5c) = p9;
    if (p9) at<int>(n, 0x4c) = 2;
    at<uint32_t>(n, 0x4c) |= 4;
    if (p7) {
        at<uint32_t>(n, 0x30) = p7[0];
        at<uint32_t>(n, 0x34) = p7[1];
        at<uint32_t>(n, 0x38) = p7[2];
        at<uint32_t>(n, 0x3c) = p7[3];
    }
    if (p6) {
        at<uint32_t>(n, 0x40) = p6[0];
        at<uint32_t>(n, 0x44) = p6[1];
    }
    at<int>(n, 0x1c) = p1;
    list_init(&at<uint8_t>(n, 0x54));
    at<void*>(n, 0xc) =
        table_instance_new_5379f0(p4, as_ptr(p3), reinterpret_cast<int>(p10), reinterpret_cast<int>(n), p5);
    field8_set_53bee0(n, p8);
    list_insert_sorted(list, n);
    return n;
}
RE_HOOK(0x404a30, child_node_create_404a30, "53 8b 5c 24 0c 57 33 ff 3b df");

// Wie message_82b_815_406a10: Nachricht 0x82b an a4 und a3 (Antwort von a4 = Flags), danach je nach Flags 0x819, 0x81a,
// 0x845 oder 0x824 (über 405860). Rückgabe: 1, wenn gehandelt, bei a4 == aktuellem Knoten Bit 6 der Flags, sonst 0. Das
// letzte Argument der Nachrichten ist im Original ein Stapelrest (hier 0).
// FUNCTION: STTA 0x405890
int __cdecl message_82b_819_dispatch_405890(int a1, int a2, int a3, int a4) {
    if (a4 == 0 && a3 == 0) return 0;
    uint32_t flags = 0;
    int ref = 0;
    if (a4) {
        flags = static_cast<uint32_t>(message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x82b, a4, 0));
        ref = a4;
    }
    if (a3) {
        message_deliver(at<int>(as_ptr(a3), 0xc), 0, 0x82b, a3, 0);
        ref = a3;
    }
    if (!a1 || !a2) return 0;
    if (a4 && a4 == global_5d2224) {
        if (flags & 0x10) return 1;
        return (flags & 0xff) >> 6 & 1;
    }
    if (flags & 0x10) {
        message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x819, a4, 0);
        message_813_if_changed_404360(a4);
        if (flags & 0x100) input_dispatch_824_405860(a1, as_ptr(a2), as_ptr(a3));
        return 1;
    }
    if (flags & 8) {
        if (!(flags & 4)) {
            message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x819, a4, 0);
            ref = a4;
        }
        message_deliver(at<int>(as_ptr(a4), 0xc), a2, 0x845, ref, 0);
        return 1;
    }
    if (flags & 0x20) {
        message_deliver(at<int>(as_ptr(a4), 0xc), 0, (flags & 4) ? 0x81a : 0x819, a4, 0);
        return 1;
    }
    if (flags & 0x40) {
        if (flags & 4) return 1;
        message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x819, a4, 0);
        message_813_if_changed_404360(a4);
        return 1;
    }
    return 0;
}
RE_HOOK(0x405890, message_82b_819_dispatch_405890, "83 ec 0c 8b 4c 24 18 53 55 56");

// Gegenstück zu 405890 für das Loslassen: 0x82b an a4 (Antwort r4) und a3 (r3), dann 0x81a/0x818, 0x814 (über 404300),
// 0x823 und 0x825/0x826 (über 405800/405820). Rückgabe 1, wenn gehandelt, bei a4 == aktuellem Knoten ohne Bit 4 der
// Antwort Bit 6 von r4, sonst 0. Letztes Nachrichtenargument ist im Original ein Stapelrest (hier 0).
// FUNCTION: STTA 0x405a80
int __cdecl message_82b_81a_dispatch_405a80(int a1, int a2, int a3, int a4) {
    if (a4 == 0 && a3 == 0) return 0;
    const uint32_t r4 = a4 ? static_cast<uint32_t>(message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x82b, a4, 0)) : 0;
    const uint32_t r3 = a3 ? static_cast<uint32_t>(message_deliver(at<int>(as_ptr(a3), 0xc), 0, 0x82b, a3, 0)) : 0;
    if (!a1 || !a2) return 0;
    if (a4 && a4 == global_5d2224) {
        if (!(r4 & 0x10)) return (r4 & 0xff) >> 6 & 1;
        message_deliver(at<int>(as_ptr(a4), 0xc), 0, 0x81a, a4, 0);
        message_deliver_814_404300(1);
        if (r4 & 0x100) input_dispatch_825_405800(a1, a2, as_ptr(a3));
        const int t = at<int>(at<void*>(as_ptr(a4), 0xc), 0x14);
        if (t) message_deliver(t, 0, 0x823, a4, 0);
        return 1;
    }
    if (!global_5d2224) return 0;
    if (!(r3 & 0x10)) return 0;
    if (r3 & 0x100) {
        if (a4 != 0 && (r4 & 0x200) &&
            (at<uint32_t>(as_ptr(a4), 0x18) & (1u << (at<uint32_t>(as_ptr(a3), 0x14) & 31)))) {
            input_dispatch_826_405820(a1, a2, a3, a4);
        } else {
            input_dispatch_825_405800(a1, a2, as_ptr(a3));
        }
    }
    if (!(r3 & 0x400) && a4 == a3) {
        const int t = at<int>(at<void*>(as_ptr(a3), 0xc), 0x14);
        if (t) message_deliver(t, 0, 0x823, a3, 0);
    }
    message_deliver(at<int>(as_ptr(a3), 0xc), 0, a3 == a4 ? 0x81a : 0x818, a3, 0);
    message_deliver_814_404300(1);
    return 1;
}
RE_HOOK(0x405a80, message_82b_81a_dispatch_405a80, "83 ec 0c 53 55 56 8b 74 24 24");

// ---- Paket w13_0 (Funktionen bis 800 Byte)
namespace {
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c37c = re::global<const float>(0x55c37c);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_float_55c378 = re::global<const float>(0x55c378);
}  // namespace

// Knoten mit Wert +8 == v in der Liste suchen, dessen Wert (Nachricht 2 an das Ziel) zerstören und den Knoten löschen.
// Rückgabe: 1 gefunden, 0 sonst.
// FUNCTION: STTA 0x405470
int __cdecl list_remove_by_8_405470(void* list, int v) {
    void* n = list_find_by_8_405440(list, v);
    if (!n) return 0;
    message_2_node_destroy_404be0(at<int>(n, 8));
    list_delete(n);
    return 1;
}
RE_HOOK(0x405470, list_remove_by_8_405470, "8b 44 24 08 8b 4c 24 04 56 50 51");

// Alle Knoten der Liste: Wert +8 zerstören (Nachricht 2), Knoten freigeben, zuletzt die Liste selbst.
// FUNCTION: STTA 0x4053f0
int __cdecl list_destroy_all_4053f0(void* list) {
    void* n = list_first(list);
    while (n) {
        void* next = list_next(list, n);
        message_2_node_destroy_404be0(at<int>(n, 8));
        heap_free(n);
        n = next;
    }
    return heap_free(list);
}
RE_HOOK(0x4053f0, list_destroy_all_4053f0, "53 8b 5c 24 08 56 53 e8 44 6d 13 00");

// Zeit +0x1c0 um die mittlere Frame-Zeit verringern; unter 0 neu würfeln (idx % 100 * 0x55c37c + 0x55c358, bei Typ
// +0x3c == 5 mal 0x55c308), Werte +0x1c4..+0x1cc aus +0x54/+0x58/+0x5c des Objekts +0xc4 und einen Listeneintrag (Typ
// 0xb, Position des Objekts, z + 0x55c378) über 0x538f00 mit Rückruf 0x409f10 anlegen.
// FUNCTION: STTA 0x409dd0
void __cdecl effect_timer_spawn_409dd0(void* p) {
    float t = at<float>(p, 0x1c0) - frame_seconds_avg();
    at<float>(p, 0x1c0) = t;
    if (t >= g_volume_min) return;
    const int idx = crt_rand_54e0bf() % 100;
    const bool type5 = at<int>(p, 0x3c) == 5;
    float v = static_cast<float>(idx) * g_float_55c37c + g_float_55c358;
    at<float>(p, 0x1c0) = v;
    if (type5) at<float>(p, 0x1c0) = v * x7_const_55c308;
    uint8_t* obj = at<uint8_t*>(p, 0);
    at<float>(p, 0x1c4) = at<float>(at<void*>(obj, 0xc4), 0x54) * g_float_55c360;
    at<float>(p, 0x1c8) = at<float>(at<void*>(obj, 0xc4), 0x58) * g_float_55c360;
    at<float>(p, 0x1cc) = at<float>(at<void*>(obj, 0xc4), 0x5c) * g_float_55c360;
    float loc[7];
    loc[0] = at<float>(obj, 0x20);
    loc[1] = at<float>(obj, 0x24);
    loc[2] = at<float>(obj, 0x28) + g_float_55c378;
    loc[3] = 0;
    loc[4] = 0;
    loc[5] = 0;
    loc[6] = 1.0f;
    const int id = table_5bb148_int(0xb);
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), id, reinterpret_cast<const int*>(loc), 0x3dcccccd,
                                       0x3dcccccd, 0x3f800000, nullptr, 0x180a88);
    if (e) fields58_5c_set_538ee0(e, 0x409f10, at<int>(at<void*>(p, 0), 0x10));
}
RE_HOOK(0x409dd0, effect_timer_spawn_409dd0, "83 ec 1c 56 8b 74 24 24 e8 33 a1 12 00");

// Für jeden Eintrag der Liste p+0x54 ohne Kindknoten (+8 == 0) einen Kindknoten (Typ 0xc3, Größe 0x10) anlegen, dessen
// Rechtecke aus den Feldern +0xc bis +0x18 des Eintrags und a3+0x10/+0x14 berechnet sind, in die neue Liste (Knoten aus
// 0x4053b0) einhängen und Felder samt drei Nachrichten 0x844 setzen. Rückgabe: die neue Liste, 0 bei Speichermangel.
// FUNCTION: STTA 0x405230
void* __cdecl child_nodes_create_405230(void* p, int a2, void* a3, int a4) {
    void* result = list_node_new_4053b0(at<int>(p, 0x4c), at<int>(p, 0x50));
    if (!result) return nullptr;
    void* head = &at<uint8_t>(p, 0x54);
    for (void* e = list_first(head); e; e = list_next(head, e)) {
        const float a = static_cast<float>(static_cast<double>(at<int>(e, 0x14)) * x7_const_55c308);
        const float b = static_cast<float>(static_cast<double>(at<int>(e, 0x18)) * x7_const_55c308);
        float r[6];
        r[0] = static_cast<float>(static_cast<double>(at<int>(e, 0xc)) + at<float>(a3, 0x10)) + a;
        r[1] = static_cast<float>(static_cast<double>(at<int>(e, 0x10)) + b) + at<float>(a3, 0x14);
        r[2] = -a;
        r[3] = -b;
        r[4] = a;
        r[5] = b;
        if (at<int>(e, 8) != 0) continue;
        uint8_t* c = static_cast<uint8_t*>(child_node_create_404a30(
            reinterpret_cast<intptr_t>(a3), nullptr, a2, 0xc3, 0x10, reinterpret_cast<const uint32_t*>(&r[0]),
            reinterpret_cast<const uint32_t*>(&r[2]), 0, 0, nullptr));
        if (!c) continue;
        void* node = heap_alloc(g_main_heap, 0xc);
        if (!node) continue;
        list_init(node);
        list_push_back(result, node);
        at<void*>(node, 8) = c;
        at<int>(result, 0x10) = at<int>(result, 0x10) + 1;
        at<float>(c, 0x48) = 1.0f;
        at<int>(c, 0x10) = at<int>(e, 0x1c) + a4;
        at<int>(c, 0x20) = at<int>(e, 0xc);
        at<int>(c, 0x24) = at<int>(e, 0x10);
        at<int>(c, 0x28) = at<int>(e, 0x14);
        at<int>(c, 0x2c) = at<int>(e, 0x18);
        input_dispatch(at<int>(c, 0xc), 0x844, as_ptr(at<int>(e, 0x60)), as_ptr(4));
        input_dispatch(at<int>(c, 0xc), 0x844, as_ptr(at<int>(e, 0x64)), as_ptr(2));
        input_dispatch(at<int>(c, 0xc), 0x844, as_ptr(at<int>(e, 0x68)), as_ptr(1));
    }
    return result;
}
RE_HOOK(0x405230, child_nodes_create_405230, "83 ec 18 55 56 8b 74 24 24 8b 46 50");

namespace {
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const list_prev = re::orig<void* __cdecl(void*, void*)>(0x53bfb0);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const rect_intersect = re::orig<int __cdecl(const float*, const float*, float*)>(0x536130);
auto* const view_point_from_root_535a60 = re::orig<int __cdecl(void*, const float*, float*)>(0x535a60);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const field8c_set_53f0b0 = re::orig<void* __cdecl(void*, float, int)>(0x53f0b0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
const float& g_float_one = re::global<const float>(0x55c30c);
}  // namespace

// Sucht von hinten in der Knotenliste (Rechteck +0x30, Versatz +0x40, Kinder +0x54, Flaggen +0x4c: 1 gesperrt, 4 aktiv,
// 2 mit Prüfrückruf +0x5c) den obersten Knoten, der den Punkt (a8, a9) enthält; a2 bis a5 ist das Suchrechteck, a6/a7
// der bisherige Versatz. Rekursiv über die Kinder. Rückgabe: der Knoten, sonst 0.
// FUNCTION: STTA 0x4047b0
void* __cdecl child_hit_test_4047b0(void* list, float a2, float a3, float a4, float a5, float a6, float a7, float a8,
                                    float a9) {
    for (void* node = list_last(list); node; node = list_prev(list, node)) {
        const uint32_t flags = at<uint32_t>(node, 0x4c);
        if ((flags & 1) || !(flags & 4)) continue;
        float R[4] = {a2, a3, a4, a5};
        float fx = a6;
        float fv7 = a7;
        if (at<int>(node, 0x50) == 0) {
            const float P[2] = {a8, a9};
            float out[2];
            if (!view_point_from_root_535a60(at<void*>(node, 0x1c), P, out)) continue;
            void* obj = at<void*>(node, 0x1c);
            R[0] = R[0] - at<float>(obj, 0x20);
            R[1] = R[1] - at<float>(obj, 0x24);
            R[2] = R[2] - at<float>(obj, 0x20);
            R[3] = R[3] - at<float>(obj, 0x24);
            fx = a6 + at<float>(obj, 0x20);
            fv7 = a7 + at<float>(obj, 0x24);
        }
        R[0] = R[0] - at<float>(node, 0x40);
        R[1] = R[1] - at<float>(node, 0x44);
        R[2] = R[2] - at<float>(node, 0x40);
        R[3] = R[3] - at<float>(node, 0x44);
        fx = fx + at<float>(node, 0x40);
        const float fy = fv7 + at<float>(node, 0x44);
        float R2[4];
        if (!rect_intersect(R, &at<float>(node, 0x30), R2)) continue;
        void* children = &at<uint8_t>(node, 0x54);
        if (!list_is_empty(children)) {
            void* r = child_hit_test_4047b0(children, R2[0], R2[1], R2[2], R2[3], fx, fy, a8, a9);
            if (r) return r;
        }
        const float t0 = R2[0] + fx;
        const float t1 = R2[1] + fy;
        const float t2 = R2[2] + fx;
        const float t3 = R2[3] + fy;
        if (!(a8 >= t0)) continue;
        if (a8 >= t2) continue;
        if (!(a9 >= t1)) continue;
        if (a9 >= t3) continue;
        if (!(at<uint8_t>(node, 0x4c) & 2)) return node;
        const float pt[2] = {a8, a9};
        float local[2];
        vec2_sub_chain_404410(node, pt, local);
        using CheckFn = int(__cdecl*)(float*);
        if (reinterpret_cast<CheckFn>(at<void*>(node, 0x5c))(local) != 0) return node;
    }
    return nullptr;
}
RE_HOOK(0x4047b0, child_hit_test_4047b0, "83 ec 50 53 55 56 57 8b 7c 24 64");

// Beleuchtung für p aufbauen: Position pos (z + 0x55c358) nach +0xc, Richtung dir; für jeden der p[4] Einträge (je 0x20
// Byte, Feld +0x18 des Objekts) mit Zeiger +0x14 == 0 wird über 0x53ed30 ein Lichteintrag angelegt (Eintrag 0 mit
// Kegel: Typ 2, +0x98 = 3, +0x60 = cos(0x3f1c61aa) und davon abgeleitete +0x64/+0x68/+0x6c, Richtung normiert nach
// +0x1c; weitere Einträge Typ 0, abwechselnd links und rechts der Mitte versetzt um +8 des Objekts). Rückgabe 1.
// FUNCTION: STTA 0x408ea0
int __cdecl lights_setup_408ea0(void* p, const float* pos, const float* dir) {
    float V[3];
    V[0] = pos[0];
    V[1] = pos[1];
    V[2] = pos[2] + g_float_55c358;
    const float l10 = 0.0f;
    at<float>(p, 0xc) = V[0];
    at<float>(p, 0x10) = V[1];
    at<float>(p, 0x14) = V[2];
    const float L18 = g_volume_min - dir[1];
    const float L14 = dir[0] - g_volume_min;
    uint32_t idx = 0;
    if (at<uint8_t>(p, 4) & 1) {
        void* e = at<void*>(p, 0x18);
        float vec[3];
        vec[0] = at<float>(e, 0) * dir[0];
        vec[1] = at<float>(e, 0) * dir[1];
        vec[2] = at<float>(e, 0) * dir[2];
        if (at<int>(e, 0x14) == 0) {
            float V2[3] = {V[0], V[1], V[2]};
            at<float>(e, 8) = V2[0];
            at<float>(e, 0xc) = V2[1];
            at<float>(e, 0x10) = V2[2];
            e = at<void*>(p, 0x18);
            void* r = light_entry_add_53ed30(global_5b7f14_get(), reinterpret_cast<const uint32_t*>(V2),
                                             at<float>(e, 0), at<uint32_t>(e, 4), 3, 2);
            at<void*>(at<void*>(p, 0x18), 0x14) = r;
            void* ent = at<void*>(at<void*>(p, 0x18), 0x14);
            if (ent) {
                field8c_set_53f0b0(ent, 1.0f, 0x497050);
                at<int>(ent, 0x98) = 3;
                float ang;
                const uint32_t ang_bits = 0x3f1c61aa;
                std::memcpy(&ang, &ang_bits, sizeof ang);
                at<float>(ent, 0x60) = fpu_cos(ang);
                const float c = at<float>(ent, 0x60);
                at<float>(ent, 0x64) = c * c;
                at<float>(ent, 0x68) = g_float_one / (g_float_one - at<float>(ent, 0x60));
                at<float>(ent, 0x6c) = g_float_one / (g_float_one - at<float>(ent, 0x64));
                at<int>(ent, 0x18) = 8;
                vec3_normalize_to_53cac0(vec, &at<float>(ent, 0x1c));
            }
        }
        idx = 1;
    }
    for (; idx < at<uint32_t>(p, 4); ++idx) {
        const uint32_t off = idx << 5;
        const float w = at<float>(p, 8);
        const float ww = (idx & 1) ? w : -w;
        const float xs = ww * L18;
        const float t2 = ww * L14;
        const float t3 = ww * l10;
        uint8_t* e = at<uint8_t*>(p, 0x18) + off;
        float vec[3];
        const float X1 = xs + V[0];
        const float Y = V[1] + t2;
        const float Z = t3 + V[2];
        vec[0] = at<float>(e, 0) * dir[0];
        vec[1] = at<float>(e, 0) * dir[1];
        vec[2] = at<float>(e, 0) * dir[2];
        if (at<int>(e, 0x14) == 0) {
            float V2[3];
            V2[0] = X1 + vec[0];
            V2[1] = Y + vec[1];
            V2[2] = Z + vec[2];
            at<float>(e, 8) = V2[0];
            at<float>(e, 0xc) = V2[1];
            at<float>(e, 0x10) = V2[2];
            e = at<uint8_t*>(p, 0x18) + off;
            void* r = light_entry_add_53ed30(global_5b7f14_get(), reinterpret_cast<const uint32_t*>(V2),
                                             at<float>(e, 0), at<uint32_t>(e, 4), 3, 0);
            at<void*>(at<uint8_t*>(p, 0x18) + off, 0x14) = r;
        }
    }
    return 1;
}
RE_HOOK(0x408ea0, lights_setup_408ea0, "83 ec 3c 8b 54 24 44 53 55 56");

// Welle 14, Paket w14_0: Sprungstück, Setup-Prüfung, Schriften, Namenslisten, Treffertest, Licht-Zustand.
namespace {
auto* const reinstall_message = re::orig<void __cdecl()>(0x401e30);
auto* const fn_54d790 = re::orig<int __cdecl(const char*, const char*, int)>(0x54d790);
auto* const locale_free = re::orig<void __cdecl()>(0x401910);
auto* const locale_current = re::orig<void* __cdecl()>(0x4017d0);
auto* const font_frames_copy_5383e0 = re::orig<int __cdecl(const char* file, const char* name, int display)>(0x5383e0);
auto* const display_call_rom_ppm_4815e0 = re::orig<int __cdecl()>(0x4815e0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const sub_404e50 = re::orig<void* __cdecl(int, int, void*)>(0x404e50);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const sub_409500 = re::orig<int __cdecl(void*, int, int, int)>(0x409500);
auto* const global_5d2224_get = re::orig<int __cdecl()>(0x4042f0);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
}  // namespace

// Sprungstück auf locale_free (0x401910).
// FUNCTION: STTA 0x401720
void __cdecl locale_free_thunk_401720() {
    locale_free();
}
RE_HOOK(0x401720, locale_free_thunk_401720, "e9 eb 01 00 00");

// Setup.exe-Prüfung: schlägt der Aufruf fehl (< 0), meldet reinstall_message.
// FUNCTION: STTA 0x401e50
int __cdecl setup_exe_check_401e50() {
    const int r = fn_54d790(str_at(0x560554), str_at(0x560554), 0);
    if (r < 0) reinstall_message();
    return r;
}
RE_HOOK(0x401e50, setup_exe_check_401e50, "6a 00 68 54 05 56 00 68 54 05 56 00");

// Vier Schriften aus der Datei Fonts/Fonts_<Sprache>.b2d laden (Felder +0x1c, +0x20, +0x24, +0x28), danach 0x4815e0.
// FUNCTION: STTA 0x402dc0
int __cdecl fonts_load_402dc0(void* p) {
    free_ptrs_1c_402e40(p);
    const char* path = va_format(str_at(0x5608f0), at<int>(locale_current(), 0));
    // The Nvidia patch readme names only the exe and D3D.dll, so a 1.0 install patched that way has no
    // Fonts/Fonts_<lang>.b2d and the start crashed (GitHub #5). The CD's fonts/font.b2d holds the same four frames.
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) path = "fonts/font.b2d";
    at<int>(p, 0x1c) = font_frames_copy_5383e0(path, str_at(0x5608e4), display_get());
    at<int>(p, 0x20) = font_frames_copy_5383e0(path, str_at(0x5608d8), display_get());
    at<int>(p, 0x24) = font_frames_copy_5383e0(path, str_at(0x5608c8), display_get());
    at<int>(p, 0x28) = font_frames_copy_5383e0(path, str_at(0x5608bc), display_get());
    return display_call_rom_ppm_4815e0();
}
RE_HOOK(0x402dc0, fonts_load_402dc0, "56 8b 74 24 08 57 56");

// Struktur mit zwei Zeigerfeldern (+0xc: Listen je Name aus p4, +0x10: Kindknoten) für count Einträge anlegen;
// p4 ist ein Feld aus 12-Byte-Einträgen (Name, Wert +4, Wert +8).
// FUNCTION: STTA 0x403610
void* __cdecl names_lists_create_403610(int p1, int p2, void* p3, uint8_t* p4, int p5, int count) {
    uint8_t* s = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x14));
    at<void*>(s, 0xc) = heap_alloc_zero(g_main_heap, count * 4);
    at<void*>(s, 0x10) = heap_alloc_zero(g_main_heap, count * 4);
    at<int>(s, 0) = count;
    void* list = call_53a030_zero_53a010(p1, at<int>(p3, 0x50));
    at<void*>(s, 4) = list;
    if (p5) at<void*>(s, 8) = sub_404e50(p1, p5, list);
    uint8_t* e = p4;
    for (int i = 0; i < count; ++i, e += 0xc) {
        reinterpret_cast<void**>(at<void*>(s, 0xc))[i] =
            list_4_find_by_name_539ed0(at<void*>(s, 4), at<const char*>(e, 0));
    }
    if (p5) {
        uint8_t* q = p4 + 8;
        for (int i = 0; i < count; ++i, q += 0xc) {
            void* found = list_find_name_404e00(at<void*>(s, 8), at<const char*>(q, -8));
            if (found) {
                void* w = child_nodes_create_405230(found, p2, p3, 0);
                reinterpret_cast<void**>(at<void*>(s, 0x10))[i] = w;
                input_dispatch_82f_all_4055b0(w, 0);
                list_set_obj_14_4057a0(w, at<int>(q, -4));
                list_set_obj_18_4057d0(w, at<int>(q, 0));
            }
        }
    }
    return s;
}
RE_HOOK(0x403610, names_lists_create_403610, "a1 3c 9d 86 00 53 55 56 57 6a 14");

// Gegenstück zu names_lists_create_403610: Kindlisten, Knoten, Felder und die Struktur selbst freigeben.
// FUNCTION: STTA 0x403730
int __cdecl names_lists_free_403730(void* s) {
    for (int i = 0; i < at<int>(s, 0); ++i) {
        void* e = reinterpret_cast<void**>(at<void*>(s, 0x10))[i];
        if (e) {
            list_destroy_all_4053f0(e);
            reinterpret_cast<void**>(at<void*>(s, 0x10))[i] = nullptr;
        }
    }
    if (at<void*>(s, 8)) {
        list_destroy_nodes_404c60(at<void*>(s, 8));
        at<void*>(s, 8) = nullptr;
    }
    if (at<void*>(s, 4)) {
        object_with_children_free_539ca0(at<void*>(s, 4));
        at<void*>(s, 4) = nullptr;
    }
    heap_free(at<void*>(s, 0xc));
    heap_free(at<void*>(s, 0x10));
    return heap_free(s);
}
RE_HOOK(0x403730, names_lists_free_403730, "56 8b 74 24 08 57 33 ff 83 3e 00");

// Trefferknoten unter (p1+0x10, p1+0x14) suchen, dann 0x815 an den Empfänger aus global_5d2224 liefern (Rückgabe wie
// EAX).
// FUNCTION: STTA 0x404470
int __cdecl hit_test_deliver_815_404470(void* p1, void* p2) {
    void* o = at<void*>(p2, 8);
    void* hit = child_hit_test_4047b0(global_5d2228, 0.0f, 0.0f, at<float>(p1, 0x10), at<float>(p1, 0x14), 0.0f, 0.0f,
                                      at<float>(o, 0x1c), at<float>(o, 0x20));
    const int target = global_5d2224_get();
    if (!target) return 0;
    return message_deliver(at<int>(reinterpret_cast<void*>(target), 0xc), reinterpret_cast<int>(p2), 0x815, target,
                           reinterpret_cast<int>(hit));
}
RE_HOOK(0x404470, hit_test_deliver_815_404470, "83 ec 24 56 57 8b 7c 24 34");

// Nur die Trefferprüfung wie in hit_test_deliver_815_404470, Rückgabe der Knoten.
// FUNCTION: STTA 0x404540
void* __cdecl hit_test_node_404540(void* p1, void* p2) {
    void* o = at<void*>(p2, 8);
    return child_hit_test_4047b0(global_5d2228, 0.0f, 0.0f, at<float>(p1, 0x10), at<float>(p1, 0x14), 0.0f, 0.0f,
                                 at<float>(o, 0x1c), at<float>(o, 0x20));
}
RE_HOOK(0x404540, hit_test_node_404540, "83 ec 20 8b 44 24 28");

// Treffertest mit Hover-Verfolgung (global_5d222c): bei Art 4 und Wechsel Nachrichten 0x817 an den alten, 0x816 an den
// neuen Knoten; dann 0x404470; liefert das nicht 1, 0x815 an den Treffer, ohne Treffer bei Art 6 Nachricht 0x814.
// FUNCTION: STTA 0x4045d0
int __cdecl hit_test_hover_4045d0(void* p1, void* p2) {
    void* o = at<void*>(p2, 8);
    void* hit = child_hit_test_4047b0(global_5d2228, 0.0f, 0.0f, at<float>(p1, 0x10), at<float>(p1, 0x14), 0.0f, 0.0f,
                                      at<float>(o, 0x1c), at<float>(o, 0x20));
    const int node = reinterpret_cast<int>(hit);
    if (at<int>(o, 0) == 4 && node != global_5d222c) {
        const int old = global_5d222c;
        int cur = old;
        if (old) {
            message_deliver_817_4043b0(reinterpret_cast<void*>(old), node, reinterpret_cast<int>(p1),
                                       reinterpret_cast<int>(p2));
            cur = global_5d222c;
        }
        if (node) {
            message_deliver_816_4043e0(hit, cur, reinterpret_cast<int>(p1), reinterpret_cast<int>(p2));
        }
        global_5d222c = node;
    }
    if (hit_test_deliver_815_404470(p1, p2) == 1) return 1;
    if (node) return message_deliver(at<int>(hit, 0xc), reinterpret_cast<int>(p2), 0x815, node, node);
    if (at<int>(o, 0) == 6) message_deliver_814_404300(1);
    return 0;
}
RE_HOOK(0x4045d0, hit_test_hover_4045d0, "83 ec 20 53 8b 5c 24 2c 55 56");

// Verteilt nach Art (Wert an *(p2+8)): 1 bis 3 an 0x404470, 4 bis 8 an 0x4045d0, sonst 0.
// FUNCTION: STTA 0x404700
int __cdecl hit_test_dispatch_404700(void* p1, void* p2) {
    const int kind = at<int>(at<void*>(p2, 8), 0);
    if (kind >= 1 && kind <= 3) return hit_test_deliver_815_404470(p1, p2);
    if (kind >= 4 && kind <= 8) return hit_test_hover_4045d0(p1, p2);
    return 0;
}
RE_HOOK(0x404700, hit_test_dispatch_404700, "8b 44 24 08 8b 48 08 8b 09 49");

// Gibt immer 1 zurück; ruft 0x409500, wenn der Zustand (*p1) 1 ist.
// FUNCTION: STTA 0x408620
int __cdecl state1_forward_409500_408620(int* p1, int p2, int p3, int p4) {
    if (*p1 == 1) sub_409500(p1, p2, p3, p4);
    return 1;
}
RE_HOOK(0x408620, state1_forward_409500_408620, "8b 44 24 04 83 38 01 75 18");

// Zustand der Lichter: mode 0 bei aktivem Zustand: Knoten und Kindlisten freigeben, Zustand 0; mode 1 bei inaktivem:
// Lichter aufbauen (lights_setup_408ea0), Knoten holen, Zustand 1. Rückgabe immer 1.
// FUNCTION: STTA 0x408650
int __cdecl lights_state_set_408650(void* p, int mode, const float* pos, const float* dir) {
    if (at<int>(p, 0) == 1) {
        if (mode != 0) return 1;
        if (at<uint32_t>(p, 4) != 0) {
            uint32_t i = 0;
            int off = 0;
            do {
                void* x = at<void*>(at<void*>(p, 0x18), off + 0x14);
                if (x) {
                    node_move_children_and_requeue_53f1f0(x);
                    at<void*>(at<void*>(p, 0x18), off + 0x14) = nullptr;
                }
                void* y = at<void*>(at<void*>(p, 0x18), off + 0x1c);
                if (y) {
                    tess_node_recycle_53e5b0(y);
                    at<void*>(at<void*>(p, 0x18), off + 0x1c) = nullptr;
                }
                ++i;
                off += 0x20;
            } while (i < at<uint32_t>(p, 4));
        }
        if (at<void*>(p, 0x34)) {
            node_release_492030(at<void*>(p, 0x34));
            at<void*>(p, 0x34) = nullptr;
        }
        at<int>(p, 0) = 0;
        return 1;
    }
    if (mode == 1) {
        lights_setup_408ea0(p, pos, dir);
        if (!at<void*>(p, 0x34)) {
            const int g = global_5b7f1c_get();
            at<void*>(p, 0x34) = node_acquire_491fa0(g, at<int>(p, 0x2c), nullptr, at<int>(p, 0x30), 1);
        }
        at<int>(p, 0) = 1;
    }
    return 1;
}
RE_HOOK(0x408650, lights_state_set_408650, "53 56 8b 74 24 0c 83 3e 01 75 7b");

#include <bit>

namespace {
template <class F>
F* iat_fn(uint32_t slot) {
    return *reinterpret_cast<F**>(static_cast<uintptr_t>(slot));
}
auto* const bt_malloc = re::orig<void* __cdecl(int)>(0x531de0);
auto* const bt_free_531df0 = re::orig<int __cdecl(void*)>(0x531df0);
void*& g_driver_list_5b1898 = re::global<void*>(0x5b1898);
void*& g_driver_current_5b189c = re::global<void*>(0x5b189c);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);
const float& g_float_55c348 = re::global<const float>(0x55c348);
const float& g_float_55c354 = re::global<const float>(0x55c354);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const list_remove_item_clear_20_489900 = re::orig<int __cdecl(void*, void*)>(0x489900);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);

// Abstand im Quadrat zwischen e+0x20 und p+0x20 kleiner als g_float_55c348 (NaN zählt als kleiner, wie FCOMP/TEST
// AH,1).
bool dist2_below_55c348(void* e, void* p) {
    const float dx = at<float>(e, 0x20) - at<float>(p, 0x20);
    const float dy = at<float>(e, 0x24) - at<float>(p, 0x24);
    const float dz = at<float>(e, 0x28) - at<float>(p, 0x28);
    const float s = dz * dz + dy * dy + dx * dx;
    return !(s >= g_float_55c348);
}

// Nachricht 0x242 (Wert v) an alle Einträge der Liste +0xf0/+0xf4 von p, deren Maske +0x14 sich mit der von m
// überschneidet und die näher als die Grenze bei 0x55c348 liegen; ohne Einträge direkt an p selbst.
void notify_242_nearby(void* p, void* m, int v) {
    void* const val = reinterpret_cast<void*>(static_cast<intptr_t>(v));
    if (at<uint32_t>(p, 0xf4) == 0) {
        input_dispatch(at<int>(p, 0xcc), 0x242, val, nullptr);
        return;
    }
    for (uint32_t i = 0; i < at<uint32_t>(p, 0xf4); ++i) {
        void* e = at<void**>(p, 0xf0)[i];
        if ((at<uint32_t>(m, 0x14) & at<uint32_t>(e, 0x14)) == 0) continue;
        if (dist2_below_55c348(e, p)) input_dispatch(at<int>(e, 0xcc), 0x242, val, nullptr);
    }
}
}  // namespace

// Sucht im Spielordner nach d3d.dll mit den Exporten SPPD_DriverInfo, SPPD_GUID und SPPD_Configure und legt je Treiber
// einen 0x214-Byte-Knoten (Dateiname, Beschreibung, GUID) in die Liste 0x5b1898. Bei p1 == 1 oder p2 == 0 kommt die
// GUID des ersten Treibers nach *guid_out (Rückgabe 1, sonst -1); danach wird die Liste wieder freigegeben.
// FUNCTION: STTA 0x401500
int __cdecl driver_enumerate(int p1, int p2, uint32_t* guid_out) {
    if (!guid_out) return -1;
    int result = -1;
    g_driver_list_5b1898 = nullptr;
    WIN32_FIND_DATAA fd;
    HANDLE find = iat_fn<decltype(FindFirstFileA)>(0x55c088)(reinterpret_cast<const char*>(0x56026c), &fd);
    if (find != INVALID_HANDLE_VALUE) {
        auto* const get_proc = iat_fn<decltype(GetProcAddress)>(0x55c074);
        do {
            if (strcmpi_crt(fd.cFileName, reinterpret_cast<const char*>(0x560264)) != 0) continue;
            HMODULE mod = iat_fn<decltype(LoadLibraryExA)>(0x55c084)(fd.cFileName, nullptr, 0);
            if (!mod) continue;
            auto* const info =
                reinterpret_cast<int(__cdecl*)(char*, int)>(get_proc(mod, reinterpret_cast<const char*>(0x560254)));
            auto* const guid =
                reinterpret_cast<const uint32_t*>(get_proc(mod, reinterpret_cast<const char*>(0x560248)));
            FARPROC conf = get_proc(mod, reinterpret_cast<const char*>(0x560238));
            if (info && guid && conf) {
                char desc[0x100];
                result = info(desc, 0x100);
                if (result == 1) {
                    auto* node = static_cast<uint8_t*>(bt_malloc(0x214));
                    if (node) {
                        strncpy_crt(reinterpret_cast<char*>(node + 4), fd.cFileName, 0x100);
                        strncpy_crt(reinterpret_cast<char*>(node + 0x104), desc, 0x100);
                        for (int i = 0; i < 4; ++i) at<uint32_t>(node, 0x204 + i * 4) = guid[i];
                        at<void*>(node, 0) = g_driver_list_5b1898;
                        g_driver_list_5b1898 = node;
                    }
                }
            }
            iat_fn<decltype(FreeLibrary)>(0x55c080)(mod);
        } while (iat_fn<decltype(FindNextFileA)>(0x55c07c)(find, &fd));
        if (p1 == 1 || p2 == 0) {
            result = -1;
            if (g_driver_list_5b1898) {
                g_driver_current_5b189c = g_driver_list_5b1898;
                result = 1;
                for (int i = 0; i < 4; ++i) guid_out[i] = at<uint32_t>(g_driver_list_5b1898, 0x204 + i * 4);
            }
        }
        while (void* node = g_driver_list_5b1898) {
            g_driver_list_5b1898 = at<void*>(node, 0);
            bt_free_531df0(node);
        }
        g_driver_current_5b189c = nullptr;
    }
    // Wie im Original auch mit INVALID_HANDLE_VALUE (nur 0 wird ausgelassen).
    if (find) iat_fn<decltype(FindClose)>(0x55c078)(find);
    return result;
}
RE_HOOK(0x401500, driver_enumerate, "81 ec 48 02 00 00 57");

// Nachricht 0x1c16 an p1 (1: Rückgabe 1); bei Art 0x5c-0x5f bzw. 0x7e/0x7f/0x84 von p2 Nachricht 0x1c14 mit Wirkdaten
// (Position, Stufe 3/4, Flags 0x22/0x42) an p1. Gelingt sie: Ton 0x196/0x19d, Maske über Nachricht 0x123, Nachricht
// 0x242(3) an Nahe, Netzobjekt über 0x489930 nach *p3, 0x4897a0. Rückgabe das Ergebnis von 0x1c14 (0 bei Abbruch).
// FUNCTION: STTA 0x408110
int __cdecl hit_message_1c14_408110(void* p1, void* p2, void** p3) {
    if (!p1 || !p2) return 0;
    if (input_dispatch_1c16_4084f0(p1) == 1) return 1;
    uint32_t level;
    uint32_t flags;
    bool big = false;
    switch (at<int>(p2, 0x1c)) {
        case 0x5c:
        case 0x5d:
        case 0x5e:
        case 0x5f:
            level = 3;
            flags = 0x20;
            break;
        case 0x7e:
        case 0x7f:
        case 0x84:
            level = 4;
            flags = 0x40;
            big = true;
            break;
        default:
            return 0;
    }
    uint32_t s[9];
    s[0] = 0x44160000;
    s[1] = level;
    s[2] = 2;
    s[3] = at<uint32_t>(p2, 0x20);
    s[4] = at<uint32_t>(p2, 0x24);
    s[5] = at<uint32_t>(p2, 0x28);
    s[6] = 0;
    s[7] = flags | 2;
    s[8] = at<uint32_t>(p2, 0x10);
    const int r = input_dispatch(at<int>(p1, 0xcc), 0x1c14, s, nullptr);
    if (r != 1) return r;
    sound_play_slot_plain_4f4870(big ? 0x19d : 0x196, static_cast<uint8_t*>(p1) + 0x20);
    void* m = reinterpret_cast<void*>(
        input_dispatch(global_5b7ec4_get(), 0x123, reinterpret_cast<void*>(at<intptr_t>(p2, 0x14)), nullptr));
    notify_242_nearby(p2, m, 3);
    *p3 = net_object_add_489930(g_node_5d20fc, static_cast<uint8_t*>(p2) + 0x20, std::bit_cast<float>(0x40d00000u),
                                &g_5b188c);
    tree_rebuild_4897a0(g_node_5d20fc);
    return r;
}
RE_HOOK(0x408110, hit_message_1c14_408110, "83 ec 2c 55 56 57 8b 7c 24 3c");

// Gegenstück zu 0x408110: antwortet 0x1c16 mit 0, Rückgabe 1; sonst bei denselben Arten Nachricht 0x1c15 {2}, Ton
// 0x197, Nachricht 0x242(4) an Nahe und das Netzobjekt *p3 über 0x489900 entfernen. Rückgabe 1, bei anderen Arten 0.
// FUNCTION: STTA 0x408350
int __cdecl hit_message_1c15_408350(void* p1, void* p2, void** p3) {
    if (!p1) return 0;
    if (input_dispatch_1c16_4084f0(p1) == 0) return 1;
    switch (at<int>(p2, 0x1c)) {
        case 0x5c:
        case 0x5d:
        case 0x5e:
        case 0x5f:
        case 0x7e:
        case 0x7f:
        case 0x84:
            break;
        default:
            return 0;
    }
    uint32_t s[2] = {2, 0};
    input_dispatch(at<int>(p1, 0xcc), 0x1c15, s, nullptr);
    sound_play_slot_plain_4f4870(0x197, static_cast<uint8_t*>(p1) + 0x20);
    void* m = reinterpret_cast<void*>(
        input_dispatch(global_5b7ec4_get(), 0x123, reinterpret_cast<void*>(at<intptr_t>(p2, 0x14)), nullptr));
    notify_242_nearby(p2, m, 4);
    if (p3) list_remove_item_clear_20_489900(g_node_5d20fc, *p3);
    return 1;
}
RE_HOOK(0x408350, hit_message_1c15_408350, "83 ec 08 56 57 8b 7c 24 14");

// Legt einmalig (+0x2e8 leer) über Nachricht 0x1c13 (Art 0x2e2) einen Effekt über dem Objekt +0x26c an, ersetzt drei
// Werte ab +0x128 des Objekts +0x270 durch 48.0 (alte nach +0x2ec), setzt dort +0x134 = 255.0 und trägt über 0x4587e0
// einen Eintrag (Art 0xc, Position etwas höher) in +0x1b0 ein. Rückgabe wie EAX: +0x2e8 bzw. das Ergebnis von 0x4587e0.
// FUNCTION: STTA 0x40df00
int __cdecl effect_spawn_once_40df00(void* p) {
    if (at<int>(p, 0x2e8) != 0) return at<int>(p, 0x2e8);
    void* o = at<void*>(p, 0x26c);
    uint32_t a[29] = {};
    a[1] = at<uint32_t>(o, 0x20);
    a[2] = at<uint32_t>(o, 0x24);
    at<float>(a, 0xc) = at<float>(o, 0x28) + g_float_one;
    crt_rand_54e0bf();
    a[13] = 0x3f000000;
    a[11] = 0x40000000;
    a[10] = 0x3dcccccd;
    a[14] = 0x3e99999a;
    a[12] = 0x3ecccccd;
    a[7] = 0;
    a[8] = 0;
    a[9] = 0x3f800000;
    a[16] = static_cast<uint32_t>(table_5bb148_int(6));
    a[17] = 0x10;
    a[18] = 0x40800000;
    a[19] = 0x40266666;
    a[25] = 0xc0800000;
    a[26] = 0x40800000;
    a[23] = 0x3ecccccd;
    a[27] = 0x3f8ccccd;
    a[0] = 0x2e2;
    at<int>(p, 0x2e8) = input_dispatch(global_5b7ee4_get(), 0x1c13, a, nullptr);
    if (at<void*>(p, 0x270)) {
        for (int off = 0x128; off < 0x134; off += 4) {
            at<uint32_t>(p, 0x2ec + (off - 0x128)) = at<uint32_t>(at<void*>(p, 0x270), off);
            at<uint32_t>(at<void*>(p, 0x270), off) = 0x42400000;
        }
        at<uint32_t>(at<void*>(p, 0x270), 0x134) = 0x437f0000;
    }
    o = at<void*>(p, 0x26c);
    uint32_t b[19] = {};
    b[7] = 0xc;
    b[11] = 0x19;
    b[9] = 0x40a00000;
    b[10] = 0;
    b[8] = 0x3f19999a;
    b[16] = at<uint32_t>(o, 0x20);
    b[17] = at<uint32_t>(o, 0x24);
    at<float>(b, 0x48) = at<float>(o, 0x28) + g_float_55c354;
    return pow_slot_set_first_free_4587e0(at<int>(p, 0x1b0), b, 3);
}
RE_HOOK(0x40df00, effect_spawn_once_40df00, "81 ec c0 00 00 00 56");

// ---- Paket w16_0
namespace {
auto* const table_entry_set_d6_495e40 = re::orig<int __cdecl()>(0x495e40);
auto* const table_entry_set_e9_4944d0 = re::orig<int __cdecl()>(0x4944d0);
auto* const table_entry_set_e1_4936a0 = re::orig<int __cdecl()>(0x4936a0);
auto* const table_entry_cf_47ab40 = re::orig<int __cdecl()>(0x47ab40);
auto* const table_entry_d0_47b390 = re::orig<int __cdecl()>(0x47b390);
auto* const table_entry_02_479520 = re::orig<int __cdecl()>(0x479520);
auto* const fn_499db0 = re::orig<int __cdecl()>(0x499db0);
auto* const table_entry_set_c5_4a7160 = re::orig<int __cdecl()>(0x4a7160);
auto* const table_entry_set_c6_4f7730 = re::orig<int __cdecl()>(0x4f7730);
auto* const table_entry_set_c7_4f58a0 = re::orig<int __cdecl()>(0x4f58a0);
auto* const tables_register_all_4ed8e0 = re::orig<int __cdecl()>(0x4ed8e0);
auto* const tables_register_all_51aa30 = re::orig<int __cdecl()>(0x51aa30);
auto* const table_entries_init_5005e0 = re::orig<int __cdecl()>(0x5005e0);
auto* const register_entries_all_52ab50 = re::orig<int __cdecl()>(0x52ab50);
auto* const register_entry_3b_52c3a0 = re::orig<int __cdecl()>(0x52c3a0);
auto* const register_entry_32_52d140 = re::orig<int __cdecl()>(0x52d140);
auto* const table_entry_set_7f_42e4d0 = re::orig<int __cdecl()>(0x42e4d0);
auto* const table_entry_set_80_430f20 = re::orig<int __cdecl()>(0x430f20);
auto* const register_entry_21_52d670 = re::orig<int __cdecl()>(0x52d670);
auto* const register_entry_f3_52de40 = re::orig<int __cdecl()>(0x52de40);
auto* const table_entry_register_20_5306a0 = re::orig<int __cdecl()>(0x5306a0);
auto* const table_entry_init_id83_500990 = re::orig<int __cdecl()>(0x500990);
auto* const table_entry_set_84_4feb80 = re::orig<int __cdecl()>(0x4feb80);
auto* const table_entry_register_fb_5313c0 = re::orig<int __cdecl()>(0x5313c0);
auto* const working_dir_copy_533c60 = re::orig<char* __cdecl(char*, const char*, const char*)>(0x533c60);
auto* const copy_working_dir_533cd0 = re::orig<int __cdecl()>(0x533cd0);
auto* const set_working_directory = re::orig<void __cdecl(const char*)>(0x533b60);
auto* const workdir_restore = re::orig<void __cdecl()>(0x533d00);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
using GetPrivateProfileStringFn = DWORD(WINAPI*)(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR);
GetPrivateProfileStringFn& get_private_profile_string_a = re::global<GetPrivateProfileStringFn>(0x55c08c);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const tess_object_create_53e340 = re::orig<int __cdecl(int, const void*, int, int, float, int, int, uint32_t,
                                                             const float*, float, int, int, float, float)>(0x53e340);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
const float& g_float_55c318 = re::global<const float>(0x55c318);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_volume_scale = re::global<const float>(0x55c314);
const float& g_float_561088 = re::global<const float>(0x561088);
const float& g_float_56108c = re::global<const float>(0x56108c);
const float& g_float_561090 = re::global<const float>(0x561090);

// Eckpunkt der Vierecke für 0x53e340 (28 Byte): Wort 0, Farbe, Position, Texturkoordinaten.
struct QuadVertex {
    uint32_t w0;
    uint32_t color;
    float pos[3];
    float s;
    float t;
};
}  // namespace

// Zehn Tabelleneinträge (0x88, 0x87, 0x89, 0xc3 mit dem Namen bei 0x56097c, 0xc4 mit den 12 Byte bei 0x560970, 0xd1 bis
// 0xd3, 0xf1, 0xf2; Wort 2 jeweils 4) über 0x537960 eintragen, danach 25 weitere Registrierfunktionen. Der
// Eintragspuffer wird wie im Original zwischen den Einträgen nicht geleert: gesetzt werden nur die Wörter 0 bis 4 und
// das erste Byte ab Wort 5 (bzw. die kopierten Namensbytes). Rückgabe: Ergebnis der letzten Registrierung (0x5313c0).
// FUNCTION: STTA 0x403110
int __cdecl tables_register_all_403110() {
    TableEntry e = {};
    auto put = [&e](int id, uint32_t callback, int size) {
        e.w[0] = id;
        e.w[1] = static_cast<int>(callback);
        e.w[2] = 4;
        e.w[3] = size;
        e.w[4] = 0;
        table_entry_set_537960(e);
    };
    auto put0 = [&](int id, uint32_t callback, int size) {
        reinterpret_cast<uint8_t*>(&e.w[5])[0] = 0;
        put(id, callback, size);
    };
    put0(0x88, 0x49b920, 0x6c);
    put0(0x87, 0x49d710, 0x6c);
    put0(0x89, 0x497f50, 0x270);
    std::memcpy(&e.w[5], game_str(0x56097c), 15);
    put(0xc3, 0x405c90, 0xe0);
    std::memcpy(&e.w[5], game_str(0x560970), 12);
    put(0xc4, 0x407060, 0x344);
    put0(0xd1, 0x480d40, 0x140);
    put0(0xd2, 0x481da0, 4);
    put0(0xd3, 0x491a20, 0x5c);
    put0(0xf1, 0x4fa300, 0xa4);
    put0(0xf2, 0x4a4b10, 0x24);
    table_entry_set_d6_495e40();
    table_entry_set_e9_4944d0();
    table_entry_set_e1_4936a0();
    table_entry_cf_47ab40();
    table_entry_d0_47b390();
    table_entry_02_479520();
    fn_499db0();
    table_entry_set_c5_4a7160();
    table_entry_set_c6_4f7730();
    table_entry_set_c7_4f58a0();
    tables_register_all_4ed8e0();
    tables_register_all_51aa30();
    table_entries_init_5005e0();
    register_entries_all_52ab50();
    table_entry_set_3a_403aa0();
    register_entry_3b_52c3a0();
    register_entry_32_52d140();
    table_entry_set_7f_42e4d0();
    table_entry_set_80_430f20();
    register_entry_21_52d670();
    register_entry_f3_52de40();
    table_entry_register_20_5306a0();
    table_entry_init_id83_500990();
    table_entry_set_84_4feb80();
    return table_entry_register_fb_5313c0();
}
RE_HOOK(0x403110, tables_register_all_403110, "83 ec 34 53 55 56 57 83 ec 34");

// Liest die Ini-Datei path (Arbeitsverzeichnis vorübergehend auf path): Abschnitte nach Format 0x560c3c mit Nummer ab
// 0, Schlüssel 0x560c38 ("Name" Zahl Zahl) ergibt je einen Listenknoten (0x404cd0); darin Schlüssel nach 0x560c20 ab 0
// ("Name" "Name" und fünf Zahlen) je einen Unterknoten (0x404d60) mit Wert +8, Namensindex +0x1c (0x4051e0 in table)
// und den Schlüsseln 0x64 bis 0x66 des zweiten Namens aus lists (+0x60 bis +0x68). Die Zeit der Ini-Zugriffe wird
// gemessen und mit der Gesamtzeit ins Log geschrieben (0x560bb4, "[B2D]"). Rückgabe: die Liste (0, wenn sie nicht
// angelegt wurde).
// FUNCTION: STTA 0x404e50
void* __cdecl b2d_ini_load_404e50(const char* path, int* table, void* lists) {
    char file[0x108] = {};
    char section[0x104];
    char key[0x64];
    char value[0x400];
    working_dir_copy_533c60(file, nullptr, path);
    copy_working_dir_533cd0();
    set_working_directory(path);
    const DWORD start = time_get_55c230();
    void* const list = list_new_404c30();
    DWORD ini_ms = 0;
    const char* const empty = reinterpret_cast<const char*>(&g_5b188c);
    auto read = [&](const char* sec, const char* k) {
        const DWORD t = time_get_55c230();
        const DWORD n = get_private_profile_string_a(sec, k, empty, value, 0x400, file);
        ini_ms += time_get_55c230() - t;
        return n;
    };
    if (list) {
        int sec_index = 0;
        crt_sprintf(section, game_str(0x560c3c), sec_index);
        DWORD n = read(section, game_str(0x560c38));
        while (n) {
            char name[0x40];
            int a = 0;
            int b = 0;
            if (crt_sscanf_54d6d9(value, game_str(0x560c28), name, &a, &b) != 3) break;
            void* const node = list_node_create_404cd0(list, name, a, b);
            if (!node) break;
            int key_index = 0;
            crt_sprintf(key, game_str(0x560c20), key_index);
            n = read(section, key);
            while (n) {
                char name1[0x40];
                char name2[0x40];
                int v8 = 0;
                int c1 = 0;
                int c2 = 0;
                int c3 = 0;
                int c4 = 0;
                if (crt_sscanf_54d6d9(value, game_str(0x560c00), name1, name2, &v8, &c1, &c2, &c3, &c4) != 7) break;
                void* const sub = list_subnode_create_404d60(node, name1, c1, c2, c3, c4);
                if (sub) {
                    at<int>(sub, 8) = v8;
                    at<int>(sub, 0x1c) = name_table_lookup_4051e0(name1, table);
                    void* const found = list_4_find_by_name_539ed0(lists, name2);
                    if (found) {
                        const int f = reinterpret_cast<int>(found);
                        at<int>(sub, 0x60) = list_58_find_next_by_key_539f20(f, 0, 0x64);
                        at<int>(sub, 0x64) = list_58_find_next_by_key_539f20(f, 0, 0x65);
                        at<int>(sub, 0x68) = list_58_find_next_by_key_539f20(f, 0, 0x66);
                    } else {
                        at<int>(sub, 0x60) = 0;
                        at<int>(sub, 0x64) = 0;
                        at<int>(sub, 0x68) = 0;
                    }
                }
                ++key_index;
                crt_sprintf(key, game_str(0x560c20), key_index);
                n = read(section, key);
            }
            ++sec_index;
            crt_sprintf(section, game_str(0x560c3c), sec_index);
            n = read(section, game_str(0x560c38));
        }
    }
    const DWORD total = time_get_55c230() - start;
    // x87 mit 24 Bit Mantisse: Produkt und Quotient runden auf float, erst dann double für das Log.
    const float seconds = static_cast<float>(total) * g_float_55c2f0;
    const float share = static_cast<float>(ini_ms) / static_cast<float>(total) * g_float_55c318;
    bt_log(game_str(0x560bb4), path, static_cast<double>(seconds), static_cast<double>(share));
    workdir_restore();
    return list;
}
RE_HOOK(0x404e50, b2d_ini_load_404e50, "81 ec 64 07 00 00 53 55 56");

// Lichtkegel als Viereck: Breite w quer zu dir (Kreuzprodukt des Vektors bei 0x561088 mit dir), Länge len entlang dir
// ab pos. Ein altes Objekt in *slot wird über 0x53e5b0 zurückgegeben. Trifft die Kegelspitze den Boden (0x544540),
// richtet sich die Deckkraft nach der Höhe pos.z - Spitze.z, sonst ist sie die z-Komponente des Querversatzes (wie im
// Original). Neues Objekt über 0x53e340 nach *slot, Rückgabe dasselbe. Vergleiche mit NaN-Verhalten des Originals.
// FUNCTION: STTA 0x409140
int __cdecl light_cone_quad_create_409140(int* slot, int a1, const float* pos, const float* dir, float, float w,
                                          float len, int, uint32_t color) {
    const float cx = g_float_561090 * dir[1] - g_float_56108c * dir[2];
    const float cy = g_float_561088 * dir[2] - g_float_561090 * dir[0];
    const float cz = g_float_56108c * dir[0] - g_float_561088 * dir[1];
    const float side[3] = {cx * w, cy * w, cz * w};
    const float fwd[3] = {len * dir[0], len * dir[1], len * dir[2]};
    if (*slot) {
        tess_node_recycle_53e5b0(as_ptr(*slot));
        *slot = 0;
    }
    float tip[3] = {len * dir[0] + pos[0], len * dir[1] + pos[1], len * dir[2] + pos[2]};
    auto argb_of = [](float a) {
        const uint32_t v = static_cast<uint32_t>(static_cast<int64_t>(a * g_volume_scale));  // __ftol
        uint32_t t = (v | 0xffffff00u) << 8;
        t = (t | v) << 8;
        return v | t;
    };
    // FCOM mit 1.0, TEST AH,0x40: gleich oder NaN.
    auto is_one = [](float a) { return !(a < g_float_one || a > g_float_one); };
    float alpha;
    uint32_t argb;
    if (grid_tri_height_544540(global_5b7f14_get(), tip)) {
        const float h = pos[2] - tip[2];
        if (!(h >= g_volume_min) || w + w >= h) {
            alpha = g_float_one;
            argb = 0xffffffff;
        } else if (!(w * g_float_55c340 > h) || !(w < g_volume_min || w > g_volume_min)) {
            alpha = g_volume_min;
            argb = argb_of(alpha);
        } else {
            alpha = g_float_55c340 - h / w;
            argb = is_one(alpha) ? 0xffffffff : argb_of(alpha);
        }
    } else {
        alpha = side[2];
        argb = is_one(alpha) ? 0xffffffff : argb_of(alpha);
    }
    QuadVertex v[4] = {};
    for (int i = 0; i < 3; ++i) {
        v[0].pos[i] = side[i] + pos[i];
        v[1].pos[i] = fwd[i] + (side[i] + pos[i]);
        v[2].pos[i] = fwd[i] + (pos[i] - side[i]);
        v[3].pos[i] = pos[i] - side[i];
    }
    v[0].color = 0xff000000;
    v[0].s = 1.0f;
    v[0].t = 1.0f;
    v[1].color = color;
    v[1].s = 1.0f;
    v[1].t = 0.0f;
    v[2].color = color;
    v[2].s = 0.0f;
    v[2].t = 0.0f;
    v[3].color = 0xff000000;
    v[3].s = 0.0f;
    v[3].t = 1.0f;
    const int flags = !(alpha < g_volume_min || alpha > g_volume_min) ? 0x20 : 0;
    const int r =
        tess_object_create_53e340(global_5b7f14_get(), v, 4, a1, 2.0f, flags, 3, argb, dir, 10.0f, 0x28, 4, 0.5f, 1.0f);
    *slot = r;
    return r;
}
RE_HOOK(0x409140, light_cone_quad_create_409140, "81 ec a8 00 00 00 d9 05 90 10 56 00");

// Lichtobjekt p neu ausrichten: Basis und Richtung aus der Matrix des Kindknotens 0x5610d0 von spw (falls vorhanden),
// sonst pos (z + 0x55c358) und dir; Basis nach p+0xc. Quer dazu (-dir.y, dir.x, 0). Bei ungerader Anzahl p+4 liegt
// Eintrag 0 in der Mitte (Ausrichtung über 0x53cac0), die übrigen abwechselnd im Abstand -/+ p+8 quer versetzt. Die
// Kegel (0x409140) nutzen wie im Original immer die Basis, den Platz und die Länge von Eintrag 0. Rückgabe 1.
// FUNCTION: STTA 0x409500
int __cdecl lights_place_409500(void* p, const float* pos, const float* dir, int spw) {
    float base[3];
    float d[3];
    float mat[16];
    int scratch = 0;
    if (spw && spw_find_named_child_then_541430_541a60(spw, game_str(0x5610d0), mat, &scratch)) {
        base[0] = mat[12];
        base[1] = mat[13];
        base[2] = mat[14];
        at<float>(p, 0xc) = base[0];
        at<float>(p, 0x10) = base[1];
        at<float>(p, 0x14) = base[2];
        d[0] = mat[0];
        d[1] = mat[1];
        d[2] = mat[2];
    } else {
        base[0] = pos[0];
        base[1] = pos[1];
        base[2] = pos[2];
        at<float>(p, 0xc) = base[0];
        at<float>(p, 0x10) = base[1];
        base[2] = base[2] + g_float_55c358;
        at<float>(p, 0x14) = base[2];
        d[0] = dir[0];
        d[1] = dir[1];
        d[2] = dir[2];
    }
    const float side[3] = {g_volume_min - dir[1], dir[0] - g_volume_min, 0.0f};
    uint32_t i = 0;
    if (at<uint8_t>(p, 4) & 1) {
        uint8_t* e = at<uint8_t*>(p, 0x18);
        light_cone_quad_create_409140(&at<int>(e, 0x1c), at<int>(p, 0x24), base, d, 2.0f, 5.0f, at<float>(e, 0),
                                      at<int>(e, 4), at<uint32_t>(e, 4));
        e = at<uint8_t*>(p, 0x18);
        const float s[3] = {at<float>(e, 0) * d[0], at<float>(e, 0) * d[1], at<float>(e, 0) * d[2]};
        if (at<void*>(e, 0x14)) {
            const float c[3] = {base[0], base[1], base[2]};
            vec3_normalize_to_53cac0(s, &at<float>(at<void*>(e, 0x14), 0x1c));
            e = at<uint8_t*>(p, 0x18);
            at<float>(e, 8) = c[0];
            at<float>(e, 0xc) = c[1];
            at<float>(e, 0x10) = c[2];
            copy3_to_28_53f260(at<void*>(at<uint8_t*>(p, 0x18), 0x14), reinterpret_cast<const int*>(c));
        }
        i = 1;
    }
    for (uint32_t off = i << 5; i < at<uint32_t>(p, 4); ++i, off += 0x20) {
        const float k = (i & 1) ? at<float>(p, 8) : -at<float>(p, 8);
        const float q[3] = {k * side[0] + base[0], k * side[1] + base[1], k * side[2] + base[2]};
        uint8_t* e = at<uint8_t*>(p, 0x18);
        light_cone_quad_create_409140(&at<int>(e, 0x1c), at<int>(p, 0x24), base, d, 2.0f, 5.0f, at<float>(e, 0), 0,
                                      at<uint32_t>(e + off, 4));
        e = at<uint8_t*>(p, 0x18) + off;
        const float s[3] = {at<float>(e, 0) * d[0], at<float>(e, 0) * d[1], at<float>(e, 0) * d[2]};
        if (at<void*>(e, 0x14)) {
            const float c[3] = {q[0] + s[0], q[1] + s[1], q[2] + s[2]};
            at<float>(e, 8) = c[0];
            at<float>(e, 0xc) = c[1];
            at<float>(e, 0x10) = c[2];
            copy3_to_28_53f260(at<void*>(at<uint8_t*>(p, 0x18) + off, 0x14), reinterpret_cast<const int*>(c));
        }
    }
    return 1;
}
RE_HOOK(0x409500, lights_place_409500, "8b 44 24 10 81 ec 8c 00 00 00");

// ---- Welle 17, Paket 0
namespace {
auto* const table280_bit7_533480 = re::orig<int __cdecl(void*, uint32_t)>(0x533480);
auto* const table_280_not_284_5334d0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334d0);
auto* const table_284_not_280_5334a0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334a0);
auto* const shift_down_533860 = re::orig<int __cdecl(void*)>(0x533860);
auto* const ctrl_down_533890 = re::orig<int __cdecl(void*)>(0x533890);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const crt_memmove_54dd80 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x54dd80);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
const float& g_float_55c328 = re::global<const float>(0x55c328);
const float& g_float_55c330 = re::global<const float>(0x55c330);
const float& g_float_55c334 = re::global<const float>(0x55c334);
const float& g_float_55c338 = re::global<const float>(0x55c338);
const float& g_float_55c33c = re::global<const float>(0x55c33c);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& const_55c34c = re::global<const float>(0x55c34c);
const float& g_float_55c364 = re::global<const float>(0x55c364);
const float& g_float_55c368 = re::global<const float>(0x55c368);
const float& g_float_55c36c = re::global<const float>(0x55c36c);
const float& g_float_55c370 = re::global<const float>(0x55c370);
const float& g_float_55c374 = re::global<const float>(0x55c374);
int text_len(const char* s) {
    return static_cast<int>(strlen(s));
}
int float_bits(float f) {
    int v;
    memcpy(&v, &f, 4);
    return v;
}
}  // namespace

// Texteingabefeld, Zustand q = *(p+0x2c)+8: Scancodes 0 bis 0xff des Eingabegeräts mit Maske 2 auswerten. Eine
// gehaltene Taste (+0x320) wiederholt sich nach g_float_55c328 Sekunden (Zeit +0x10). Enter (0x1c/0x9c) und Esc (1)
// senden 0x8ab bzw. 0x8a5/0x8ac; Pfeile, Pos1, Ende, Rücktaste (0xe) und Entf bewegen Cursor +0x324 und Anker +0x328 im
// Text +0x14 (Grenze +0x32c, Shift hält den Anker); sonst Zeichen aus der Tabelle 0x407010 einfügen (nicht mit Strg).
// Rückgabe 1.
// FUNCTION: STTA 0x406ac0
int __cdecl text_field_keys_406ac0(uint8_t* p, int, int a3) {
    void* const dev = as_ptr(input_device_find_by_mask_5337b0(2));
    uint8_t* const q = at<uint8_t*>(at<void*>(p, 0x2c), 8);
    int repeat = 0;
    if (table280_bit7_533480(dev, at<uint8_t>(q, 0x320)) == 0) {
        at<int>(q, 0x320) = 0;
    } else {
        const float t = frame_seconds_get() + at<float>(q, 0x10);
        at<float>(q, 0x10) = t;
        if (t > g_float_55c328) {
            repeat = 1;
            at<int>(q, 0x10) = 0;
        }
    }
    char* const text = reinterpret_cast<char*>(q + 0x14);
    int& cur = at<int>(q, 0x324);
    int& sel = at<int>(q, 0x328);
    for (int i = 0; i < 0x100; ++i) {
        at<int>(q, 0x31c) = 0;
        at<int>(q, 0x318) = 0;
        if (repeat == 1) {
            repeat = 0;
            at<int>(q, 0x31c) = at<int>(q, 0x320);
        }
        if (table_280_not_284_5334d0(dev, i) && i != at<int>(q, 0x320)) {
            at<int>(q, 0x31c) = i;
            at<uint32_t>(q, 0x10) = 0xbe99999a;  // -0.3f
            at<int>(q, 0x320) = i;
            repeat = 0;
        }
        if (table_284_not_280_5334a0(dev, i) && i != at<int>(q, 0x320)) {
            at<int>(q, 0x318) = i;
            at<int>(q, 0x10) = 0;
            at<int>(q, 0x320) = 0;
            repeat = 0;
        }
        const int key = at<int>(q, 0x31c);
        if (key == 0) continue;
        if (key == 0x1c || key == 0x9c) {
            at<int>(q, 0x330) = 1;
            input_dispatch(at<int>(p, 0x14), 0x8ab, as_ptr(a3), nullptr);
            message_deliver_814_404300(1);
        }
        if (key == 1) {
            input_dispatch(reinterpret_cast<int>(p), 0x8a5, q + 0x214, nullptr);
            at<int>(q, 0x334) = key;
            input_dispatch(at<int>(p, 0x14), 0x8ac, as_ptr(a3), nullptr);
            message_deliver_814_404300(key);
        } else {
            if ((key == 0xcb || key == 0x4b) && cur != 0) {
                --cur;
                if (!shift_down_533860(dev)) sel = cur;
            }
            if (key == 0xcd || key == 0x4d) {
                const int c = cur;
                if (c < text_len(text) && c < at<int>(q, 0x32c)) {
                    cur = c + 1;
                    if (!shift_down_533860(dev)) sel = cur;
                }
            }
            if (key == 0xc7 || key == 0x47) {
                cur = 0;
                if (!shift_down_533860(dev)) sel = 0;
            }
            if (key == 0xcf || key == 0x4f) {
                const int len = text_len(text);
                const int max = at<int>(q, 0x32c);
                cur = len;
                if (len > max) cur = max;
                if (!shift_down_533860(dev)) sel = cur;
            }
            if (key == 0xe) {
                const int c = cur;
                const int s = sel;
                if (c != s) {
                    if (c <= text_len(text)) {
                        const int lo = c < s ? c : s;
                        const int hi = c > s ? c : s;
                        crt_memmove_54dd80(text + lo, text + hi, static_cast<size_t>(text_len(text) + 1 - hi));
                        const int m = cur < sel ? cur : sel;
                        cur = m;
                        sel = m;
                    }
                } else if (c != 0) {
                    if (c < text_len(text))
                        crt_memmove_54dd80(text + c - 1, text + c, static_cast<size_t>(text_len(text) + 1 - c));
                    else
                        text[c - 1] = 0;
                    const int v = cur - 1;
                    cur = v;
                    sel = v;
                }
            } else if (key == 0xd3 || key == 0x53) {
                const int c = cur;
                if (c <= text_len(text)) {
                    const int s = sel;
                    const int lo = c < s ? c : s;
                    int hi = c > s ? c : s;
                    if (c == s) ++hi;
                    crt_memmove_54dd80(text + lo, text + hi, static_cast<size_t>(text_len(text) + 1 - hi));
                    const int m = cur < sel ? cur : sel;
                    cur = m;
                    sel = m;
                }
            }
        }
        if (static_cast<uint8_t>(char_table_lookup_407010(static_cast<char>(key), 1)) == 0) continue;
        if (static_cast<uint8_t>(char_table_lookup_407010(static_cast<char>(key), 0)) == 0) continue;
        if (cur >= at<int>(q, 0x32c)) continue;
        if (ctrl_down_533890(dev)) continue;
        {
            const int c = cur;
            if (c != sel && c <= text_len(text)) {
                const int lo = c < sel ? c : sel;
                const int hi = c > sel ? c : sel;
                crt_memmove_54dd80(text + lo, text + hi, static_cast<size_t>(text_len(text) + 1 - hi));
                cur = lo;
                sel = lo;
            }
        }
        if (text_len(text) + 1 >= at<int>(q, 0x32c)) continue;
        const int c = cur;
        crt_memmove_54dd80(text + c + 1, text + c, static_cast<size_t>(text_len(text) + 1 - c));
        const int up = shift_down_533860(dev) == 1 ? 1 : 0;
        text[cur] = static_cast<char>(char_table_lookup_407010(static_cast<char>(key), up));
        const int v = cur + 1;
        cur = v;
        sel = v;
    }
    return 1;
}
RE_HOOK(0x406ac0, text_field_keys_406ac0, "83 ec 14 53 55 56 57 6a 02");

// 16 Einträge zu 0x20 Byte ab p[0xb] um das Objekt (Antwort auf 0x11a für p[2]) bewegen und ausblenden; solange p[1] ==
// 0, legt Zeit +0x34 über g_float_55c33c je Aufruf höchstens einen neuen an (Listeneintrag 0x538f00, Rückruf 0x408050).
// Haupteintrag p[4] (Rückruf 0x408020) mit Größe p[8], die zwischen g_const_55c32c und g_float_55c330 pendelt (p[9]).
// Ohne Objekt alles löschen, Rückgabe 0; p[1] == 1 und alle 16 frei: aufräumen.
// FUNCTION: STTA 0x407ad0
int __cdecl effect_slots20_update_407ad0(int* p) {
    if (p[0] == 0) return 0;
    sound_play_slot_plain_4f4870(0x193, p + 5);
    const float dt = frame_seconds_avg();
    const int owner = global_5b7ec4_get();
    uint8_t* const obj = static_cast<uint8_t*>(as_ptr(input_dispatch(owner, 0x11a, as_ptr(p[2]), nullptr)));
    auto slot = [p](uint32_t off) { return static_cast<uint8_t*>(as_ptr(p[0xb])) + off; };
    if (!obj) {
        if (p[4]) {
            list_delete_safe(p[4]);
            p[4] = 0;
        }
        for (uint32_t off = 0; off < 0x200; off += 0x20) {
            if (at<int>(slot(off), 4)) {
                list_delete_safe(at<int>(slot(off), 4));
                at<int>(slot(off), 4) = 0;
            }
        }
        p[0] = 0;
        p[1] = 0;
        return 0;
    }
    at<float>(p, 0x34) = dt + at<float>(p, 0x34);
    int dead = 0;
    uint32_t spawned = 0;
    for (uint32_t off = 0; off < 0x200; off += 0x20) {
        if (at<int>(slot(off), 0) == 1) {
            at<float>(slot(off), 0x18) = (dt + dt) + at<float>(slot(off), 0x18);
            at<float>(slot(off), 0x1c) = dt * g_float_55c344 + at<float>(slot(off), 0x1c);
            const float cs = fpu_cos(at<float>(slot(off), 0x18)) * at<float>(obj, 0xa4);
            const float sn = fpu_sin(at<float>(slot(off), 0x18)) * at<float>(obj, 0xa4);
            const float h = at<float>(slot(off), 0x1c);
            at<float>(slot(off), 0xc) = cs + at<float>(obj, 0x20);
            at<float>(slot(off), 0x10) = sn + at<float>(obj, 0x24);
            at<float>(slot(off), 0x14) = h + at<float>(obj, 0x28);
            if (at<float>(slot(off), 0x1c) > g_float_55c340) at<int>(slot(off), 0) = 0;
            // __ftol: Abschneiden über 64 Bit, die unteren 32 Bit ohne Vorzeichen verglichen
            const uint32_t fade = static_cast<uint32_t>(static_cast<int64_t>(dt * g_volume_scale));
            for (int k = 0; k < 4; ++k) {
                uint8_t& b = at<uint8_t>(slot(off), 8 + k);
                if (static_cast<uint32_t>(b) > fade) b = static_cast<uint8_t>(b - static_cast<uint8_t>(fade));
            }
        } else if (p[1] == 0 && spawned < 1 && at<float>(p, 0x34) > g_float_55c33c) {
            at<int>(p, 0x34) = 0;
            const int r = crt_rand_54e0bf() % 360;
            at<float>(slot(off), 0x18) = static_cast<float>(r) * g_float_55c338 * g_float_55c334;
            at<int>(slot(off), 0x1c) = 0;
            const float cs = fpu_cos(at<float>(slot(off), 0x18)) * at<float>(obj, 0xa4);
            const float sn = fpu_sin(at<float>(slot(off), 0x18)) * at<float>(obj, 0xa4);
            at<float>(slot(off), 0xc) = cs + at<float>(obj, 0x20);
            at<float>(slot(off), 0x10) = sn + at<float>(obj, 0x24);
            at<float>(slot(off), 0x14) = at<float>(obj, 0x28);
            at<uint8_t>(slot(off), 8) = 0x60;
            at<uint8_t>(slot(off), 9) = 0x60;
            at<uint8_t>(slot(off), 0xa) = 0xff;
            at<uint8_t>(slot(off), 0xb) = 0xff;
            const int loc[7] = {
                at<int>(slot(off), 0xc), at<int>(slot(off), 0x10), at<int>(slot(off), 0x14), 0, 0, 0, 0x3f800000};
            const int kind = p[0xa];
            const int g = global_5b7f14_get();
            at<void*>(slot(off), 4) =
                list_d0_add_entry_538f00(g, kind, loc, 0x3e4ccccd, 0x3e4ccccd, 0x3f800000, nullptr, 0x100ac8);
            if (at<void*>(slot(off), 4))
                fields58_5c_set_538ee0(at<void*>(slot(off), 4), 0x408050, reinterpret_cast<int>(slot(off)));
            at<int>(slot(off), 0) = 1;
            ++spawned;
        }
        if (at<int>(slot(off), 0) == 0) {
            if (at<int>(slot(off), 4)) {
                list_delete_safe(at<int>(slot(off), 4));
                at<int>(slot(off), 4) = 0;
            }
            ++dead;
        }
    }
    if (p[1] == 1) {
        if (dead == 0x10) {
            if (p[4]) {
                list_delete_safe(p[4]);
                p[4] = 0;
            }
            p[0] = 0;
            p[1] = 0;
        }
        return 1;
    }
    if (p[4] == 0) {
        const int loc[7] = {p[5], p[6], p[7], 0, 0, 0, 0x3f800000};
        const int kind = p[3];
        const int g = global_5b7f14_get();
        void* const n = list_d0_add_entry_538f00(g, kind, loc, p[8], p[8], 0x3f800000, nullptr, 0x100ac8);
        p[4] = reinterpret_cast<int>(n);
        if (n) {
            at<uint32_t>(n, 0x48) = 0xffff00ff;
            at<uint32_t>(as_ptr(p[4]), 0x4c) = 0xff00ffff;
            at<uint32_t>(as_ptr(p[4]), 0x50) = 0xffffffff;
            at<uint32_t>(as_ptr(p[4]), 0x54) = 0xffffff00;
            fields58_5c_set_538ee0(as_ptr(p[4]), 0x408020, reinterpret_cast<int>(p));
        }
    }
    if (p[9] != 0) {
        const float v = (dt + dt) + at<float>(p, 0x20);
        at<float>(p, 0x20) = v;
        if (v > g_float_55c330) p[9] = 0;
    } else {
        const float v = at<float>(p, 0x20) - (dt + dt);
        at<float>(p, 0x20) = v;
        if (!(v >= g_const_55c32c)) p[9] = 1;
    }
    return 1;
}
RE_HOOK(0x407ad0, effect_slots20_update_407ad0, "83 ec 40 53 55 56 8b 74 24 50");

// p[6] Einträge zu 0x28 Byte ab p[7]: aktive (Zustand 1) fliegen ballistisch von der Quelle p[2..4] weg (Zeit +8,
// Geschwindigkeit +0xc..+0x14, Fall g_float_55c374) und folgen mit ihrem Listeneintrag +0x24; unter g_volume_min frei.
// Solange p[1] == 0, je Aufruf höchstens zwei neue (Zufallsrichtung, Einträge 0x13 bei Bit 2 in +0x14 und 0x29).
// Optional neue Quelle pos (z + g_float_55c35c). p[1] == 1 und alle frei: Feld p[7] freigeben. Rückgabe 1.
// FUNCTION: STTA 0x409980
int __cdecl effect_slots28_update_409980(int* p, const int* pos) {
    const float dt = frame_seconds_avg();
    if (p[0] == 0) return 1;
    int dead = 0;
    uint32_t spawned = 0;
    if (pos) {
        p[2] = pos[0];
        p[3] = pos[1];
        p[4] = pos[2];
        at<float>(p, 0x10) = at<float>(p, 0x10) + g_float_55c35c;
    }
    auto slot = [p](uint32_t off) { return static_cast<uint8_t*>(as_ptr(p[7])) + off; };
    uint32_t off = 0;
    for (uint32_t i = 0; i < static_cast<uint32_t>(p[6]); ++i, off += 0x28) {
        if (at<int>(slot(off), 0) == 1) {
            at<float>(slot(off), 8) = dt + at<float>(slot(off), 8);
            uint8_t* e = slot(off);
            at<float>(e, 0x18) = at<float>(e, 0xc) * at<float>(e, 8) + at<float>(p, 8);
            e = slot(off);
            at<float>(e, 0x1c) = at<float>(e, 0x10) * at<float>(e, 8) + at<float>(p, 0xc);
            e = slot(off);
            at<float>(e, 0x20) =
                (at<float>(e, 0x14) - at<float>(e, 8) * g_float_55c374) * at<float>(e, 8) + at<float>(p, 0x10);
            e = slot(off);
            if (!(at<float>(e, 0x20) >= g_volume_min)) {
                if (at<int>(e, 0x24)) {
                    list_delete_safe(at<int>(e, 0x24));
                    at<int>(slot(off), 0x24) = 0;
                }
                at<int>(slot(off), 0) = 0;
            } else if (at<int>(e, 0x24)) {
                uint8_t* const n = at<uint8_t*>(e, 0x24);
                at<int>(n, 0x14) = at<int>(e, 0x18);
                at<int>(n, 0x18) = at<int>(e, 0x1c);
                at<int>(n, 0x1c) = at<int>(e, 0x20);
            }
        } else if (p[1] == 0 && spawned < 2) {
            at<int>(slot(off), 8) = 0;
            at<int>(slot(off), 0x18) = p[2];
            at<int>(slot(off), 0x1c) = p[3];
            at<int>(slot(off), 0x20) = p[4];
            at<uint8_t>(slot(off), 4) = 0xff;
            at<uint8_t>(slot(off), 5) = 0xa0;
            at<uint8_t>(slot(off), 6) = 0x80;
            at<uint8_t>(slot(off), 7) = 0xff;
            const float ang = static_cast<float>(crt_rand_54e0bf() % 360) * g_float_55c338 * g_float_55c334;
            const float spd = static_cast<float>(crt_rand_54e0bf() % 60) * g_float_55c370 + const_55c34c;
            at<float>(slot(off), 0xc) = fpu_cos(ang);
            at<float>(slot(off), 0x10) = fpu_sin(ang);
            at<uint32_t>(slot(off), 0x14) = 0x40000000;  // 2.0f
            at<float>(slot(off), 0xc) = spd * at<float>(p, 0x20) * at<float>(slot(off), 0xc);
            at<float>(slot(off), 0x10) = spd * at<float>(p, 0x20) * at<float>(slot(off), 0x10);
            at<float>(slot(off), 0x14) = spd * at<float>(p, 0x20) * at<float>(slot(off), 0x14);
            {
                float& f = at<float>(slot(off), 0xc);
                const int r = crt_rand_54e0bf() % 100;
                f = static_cast<float>(r) * g_float_55c36c + f;
            }
            {
                float& f = at<float>(slot(off), 0x10);
                const int r = crt_rand_54e0bf() % 100;
                f = static_cast<float>(r) * g_float_55c36c + f;
            }
            if (at<uint8_t>(p, 0x14) & 2) {
                const int loc[7] = {p[2], p[3], p[4], 0, 0, 0, 0x3f800000};
                const int kind = table_5bb148_int(0x13);
                const int g = global_5b7f14_get();
                list_d0_add_entry_538f00(g, kind, loc, 0x3f800000, 0x3f800000, 0x3f800000, nullptr, 0x180888);
            }
            if (at<int>(slot(off), 0x24) == 0) {
                int loc[7];
                const int r = crt_rand_54e0bf() % 360;
                loc[4] = 0;
                loc[5] = 0;
                loc[6] = 0x3f800000;
                loc[3] = float_bits(static_cast<float>(r) * g_float_55c368);
                loc[0] = at<int>(slot(off), 0x18);
                loc[1] = at<int>(slot(off), 0x1c);
                loc[2] = at<int>(slot(off), 0x20);
                const int r2 = crt_rand_54e0bf() % 1000;
                const int size =
                    float_bits((static_cast<float>(r2) * g_float_55c364 + x7_const_55c308) * g_float_55c360);
                const int kind = table_5bb148_int(0x29);
                const int g = global_5b7f14_get();
                at<void*>(slot(off), 0x24) =
                    list_d0_add_entry_538f00(g, kind, loc, size, size, 0x3f800000, &at<int>(slot(off), 4), 0x108208);
            }
            at<int>(slot(off), 0) = 1;
            ++spawned;
        }
        if (at<int>(slot(off), 0) == 0) ++dead;
    }
    if (p[1] == 1 && dead == p[6] && p[7] != 0) {
        off = 0;
        for (uint32_t i = 0; i < static_cast<uint32_t>(p[6]); ++i, off += 0x28) {
            if (at<int>(slot(off), 0x24)) {
                list_delete_safe(at<int>(slot(off), 0x24));
                at<int>(slot(off), 0x24) = 0;
            }
        }
        heap_free(as_ptr(p[7]));
        p[7] = 0;
        p[0] = 0;
        p[5] = 0;
        p[6] = 0;
        p[1] = 0;
    }
    return 1;
}
RE_HOOK(0x409980, effect_slots28_update_409980, "83 ec 48 53 55 56 57");

// ---- Welle 18, Paket w18_0 (Adressen 0x40xxxx): zwei Quads je Eintrag am Ankerpunkt "e"

namespace {
// __ftol der Exe: abschneiden über einen 64-Bit-Wert, EAX = unteres Wort.
int w18_ftol(float f) {
    return static_cast<int>(static_cast<int64_t>(f));
}
using QuadDrawFn = int(__cdecl*)(void* dev, const void* verts, int count, int one, int tex, const float* normal,
                                 int m1);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
const float& g_float_55c320 = re::global<const float>(0x55c320);  // 0.3
const float& g_float_55c350 = re::global<const float>(0x55c350);  // -255.0
}  // namespace

// Position obj+0xc und Richtung f: mit Handle der Ankerpunkt "e" über 0x541a60 (Position Puffer +0x30, Richtung erste
// Zeile), sonst pos (z plus 2) und fwd. Für jeden der obj+4 Einträge zwei Quads an die Methode +0xf0 des Geräts aus
// ctx: quer zu Blickrichtung (Matrix 0x5d0760 auf (0, 0, -1)) und f (Breite 0.3/0.45, um 0.2 angehoben, Grau aus 1 -
// (d*f)^2, Textur obj+0x20), danach senkrecht (Höhe 0.4, Textur obj+0x28, weiß); ab dem zweiten Durchlauf ist f = (0,
// 0, 0.4) wie im Original. Ist das Kreuzprodukt 0 oder NaN, gehen die alten Eckpunkte erneut an die Methode (im ersten
// Durchlauf im Original Stapelinhalt, hier Nullen). Rückgabe: 1.
// FUNCTION: STTA 0x4087c0
int __cdecl draw_anchor_quads_4087c0(void* obj, const float* pos, const float* fwd, int handle, void* ctx) {
    void* const dev = at<void*>(at<void*>(at<void*>(ctx, 8), 0x10), 0x50);
    void* const tbl = at<void*>(at<void*>(dev, 0x74), 8);
    const float down[3] = {0.0f, 0.0f, -1.0f};
    const float* const view = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760)));
    const float* const world = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    float d[3];
    matrix_transform_vec3_53c7d0(view, down, d);
    float* const p = &at<float>(obj, 0xc);
    float f[3];
    float mat[16];
    int scratch = 0;
    if (handle != 0 &&
        spw_find_named_child_then_541430_541a60(handle, reinterpret_cast<const char*>(0x5610d0), mat, &scratch) != 0) {
        p[1] = mat[13];
        p[2] = mat[14];
        p[0] = mat[12];
        f[0] = mat[0];
        f[1] = mat[1];
        f[2] = mat[2];
    } else {
        p[0] = pos[0];
        p[1] = pos[1];
        p[2] = pos[2];
        p[2] = p[2] + g_float_55c358;
        f[0] = fwd[0];
        f[1] = fwd[1];
        f[2] = fwd[2];
    }
    if (at<uint32_t>(obj, 4) == 0) return 1;
    QuadVertex v[4] = {};
    float c[3];
    for (uint32_t i = 0; i < at<uint32_t>(obj, 4); ++i) {
        c[0] = d[2] * f[1] - d[1] * f[2];
        c[1] = d[0] * f[2] - d[2] * f[0];
        c[2] = d[1] * f[0] - d[0] * f[1];
        const double len = vec3_normalize_53ca50(c);
        // FCOMP, TEST AH,0x40: bei Länge 0 oder NaN keine neuen Eckpunkte.
        if (len < static_cast<double>(g_volume_min) || len > static_cast<double>(g_volume_min)) {
            float b[3] = {p[0], p[1], p[2]};
            v[0].pos[0] = p[0];
            v[1].pos[0] = p[0];
            v[0].pos[1] = p[1];
            v[1].pos[1] = p[1];
            b[2] = b[2] + g_const_55c32c;
            v[0].pos[2] = b[2];
            v[1].pos[2] = b[2];
            v[2].pos[0] = b[0] + f[0];
            v[3].pos[0] = v[2].pos[0];
            v[2].pos[1] = b[1] + f[1];
            v[3].pos[1] = v[2].pos[1];
            v[2].pos[2] = b[2] + f[2];
            v[3].pos[2] = v[2].pos[2];
            const float cx = c[0] * g_float_55c320;
            c[1] = c[1] * g_float_55c320;
            c[2] = c[2] * g_float_55c320;
            v[0].pos[0] = b[0] + cx;
            v[0].pos[1] = v[0].pos[1] + c[1];
            v[0].pos[2] = v[0].pos[2] + c[2];
            v[1].pos[0] = b[0] - cx;
            v[1].pos[1] = v[1].pos[1] - c[1];
            v[1].pos[2] = v[1].pos[2] - c[2];
            c[0] = cx * g_float_55c354;
            c[1] = c[1] * g_float_55c354;
            c[2] = c[2] * g_float_55c354;
            for (int k = 0; k < 3; ++k) {
                v[2].pos[k] = v[2].pos[k] - c[k];
                v[3].pos[k] = v[3].pos[k] + c[k];
            }
            v[1].s = 0.0f;
            v[0].s = 0.0f;
            v[3].s = 1.0f;
            v[2].s = 1.0f;
            v[3].t = 0.0f;
            v[0].t = 0.0f;
            v[2].t = 1.0f;
            v[1].t = 1.0f;
            const float dot = d[2] * f[2] + d[1] * f[1] + d[0] * f[0];
            const int a = w18_ftol((g_float_one - dot * dot) * g_float_55c350);
            const uint32_t color = 0xff000000u - static_cast<uint32_t>(a) * 0x10101u;
            for (QuadVertex& qv : v) {
                vec3_transform(world, qv.pos, b);
                qv.pos[0] = b[0];
                qv.pos[1] = b[1];
                qv.pos[2] = b[2];
                qv.color = color;
            }
        }
        at<QuadDrawFn>(tbl, 0xf0)(dev, v, 4, 1, at<int>(obj, 0x20), d, -1);
        const float cx = g_volume_min - d[1] * const_55c34c;
        const float cy = d[0] * const_55c34c - g_volume_min;
        c[2] = 0.0f;
        f[0] = 0.0f;
        f[1] = 0.0f;
        f[2] = std::bit_cast<float>(0x3ecccccdu);  // 0.4
        v[0].pos[0] = p[0];
        v[0].pos[1] = p[1];
        v[1].pos[0] = p[0];
        v[0].pos[2] = p[2];
        v[1].pos[1] = p[1];
        v[1].pos[2] = p[2];
        v[2].pos[0] = v[0].pos[0];
        v[2].pos[1] = v[0].pos[1];
        v[2].pos[2] = v[0].pos[2] + const_55c34c;
        v[3].pos[0] = v[1].pos[0];
        v[3].pos[1] = v[1].pos[1];
        v[3].pos[2] = v[1].pos[2] + const_55c34c;
        c[0] = cx * const_55c34c;
        c[1] = cy * const_55c34c;
        c[2] = c[2] * const_55c34c;
        for (int k = 0; k < 3; ++k) {
            v[0].pos[k] = v[0].pos[k] + c[k];
            v[1].pos[k] = v[1].pos[k] - c[k];
            v[2].pos[k] = v[2].pos[k] - c[k];
            v[3].pos[k] = v[3].pos[k] + c[k];
        }
        v[1].s = 0.0f;
        v[0].s = 0.0f;
        v[3].s = 0.5f;
        v[2].s = 0.5f;
        v[3].t = 0.0f;
        v[0].t = 0.0f;
        v[2].t = 0.5f;
        v[1].t = 0.5f;
        for (QuadVertex& qv : v) {
            float w[3];
            vec3_transform(world, qv.pos, w);
            qv.pos[0] = w[0];
            qv.pos[1] = w[1];
            qv.pos[2] = w[2];
            qv.color = 0xffffffffu;
        }
        at<QuadDrawFn>(tbl, 0xf0)(dev, v, 4, 1, at<int>(obj, 0x28), d, -1);
    }
    return 1;
}
RE_HOOK(0x4087c0, draw_anchor_quads_4087c0, "81 ec fc 00 00 00");
