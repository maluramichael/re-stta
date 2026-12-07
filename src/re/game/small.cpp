// Kleine Funktionen bis 16 Byte ohne nachgebaute Aufrufer (#3168): Konstanten, Tabellenzeiger, Felder setzen und
// lesen, Austausch von Globals, Weiterleitungen an Listen und Heap, x87-Mathematik. Beleg: ghidra/dump.py
// <adresse>, Übersicht in docs/frame.md (Abschnitt Kleine Funktionen). Namen mit Adresse, wo die Bedeutung noch
// offen ist; Feldnamen nach Offset.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const set_working_directory = re::orig<void __cdecl(const char*)>(0x533b60);
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT

int& g_quit_requested = re::global<int>(0x5bc834);
HWND& g_main_window = re::global<HWND>(0x5bc83c);
const float& g_float_one = re::global<const float>(0x55c30c);  // 1.0
const float& g_frame_seconds_avg = re::global<const float>(0x5bca4c);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
int exchange(uint32_t addr, int value) {
    int& g = re::global<int>(addr);
    const int old = g;
    g = value;
    return old;
}
int post_increment(uint32_t addr) {
    return re::global<int>(addr)++;
}
}  // namespace

// ---- Adressen von Globals und Tabellen (mov eax, imm32)

// FUNCTION: STTA 0x4b1790
void* __cdecl global_56d318_addr() {
    return &re::global<uint8_t>(0x56d318);
}
RE_HOOK(0x4b1790, global_56d318_addr, "b8 18 d3 56 00 c3");

// FUNCTION: STTA 0x4efff0
void* __cdecl global_5b7e90_addr() {
    return &re::global<uint8_t>(0x5b7e90);
}
RE_HOOK(0x4efff0, global_5b7e90_addr, "b8 90 7e 5b 00 c3");

// FUNCTION: STTA 0x4f00d0
void* __cdecl global_5b7f28_addr() {
    return &re::global<uint8_t>(0x5b7f28);
}
RE_HOOK(0x4f00d0, global_5b7f28_addr, "b8 28 7f 5b 00 c3");

// FUNCTION: STTA 0x4f15c0
void* __cdecl global_5b8000_addr() {
    return &re::global<uint8_t>(0x5b8000);
}
RE_HOOK(0x4f15c0, global_5b8000_addr, "b8 00 80 5b 00 c3");

// FUNCTION: STTA 0x4f18a0
void* __cdecl global_5b8374_addr() {
    return &re::global<uint8_t>(0x5b8374);
}
RE_HOOK(0x4f18a0, global_5b8374_addr, "b8 74 83 5b 00 c3");

// FUNCTION: STTA 0x4f1e20
void* __cdecl global_5b859c_addr() {
    return &re::global<uint8_t>(0x5b859c);
}
RE_HOOK(0x4f1e20, global_5b859c_addr, "b8 9c 85 5b 00 c3");

// FUNCTION: STTA 0x52b930
void* __cdecl global_5bb1a8_addr() {
    return &re::global<uint8_t>(0x5bb1a8);
}
RE_HOOK(0x52b930, global_5bb1a8_addr, "b8 a8 b1 5b 00 c3");

// Aufrufer 0x531b90 und 0x532860 (Heap-Umfeld).
// FUNCTION: STTA 0x532850
int __cdecl return_16_532850() {
    return 0x10;
}
RE_HOOK(0x532850, return_16_532850, "b8 10 00 00 00 c3");

// Eintrag i einer Tabelle: Basis + i * Größe.
// FUNCTION: STTA 0x403600
void* __cdecl table_560990_entry(int i) {
    return &re::global<uint8_t>(0x560990 + i * 20);
}
RE_HOOK(0x403600, table_560990_entry, "8b 44 24 04 8d 04 80 8d 04 85 90 09 56 00");

// FUNCTION: STTA 0x4b0040
void* __cdecl table_592488_entry(int i) {
    return &re::global<uint8_t>(0x592488 + i * 20);
}
RE_HOOK(0x4b0040, table_592488_entry, "8b 44 24 04 8d 04 80 8d 04 85 88 24 59 00");

// FUNCTION: STTA 0x52b940
void* __cdecl table_58cd38_entry(int i) {
    return &re::global<uint8_t>(0x58cd38 + i * 24);
}
RE_HOOK(0x52b940, table_58cd38_entry, "8b 44 24 04 8d 04 40 8d 04 c5 38 cd 58 00");

// Tabelle der Einheitentypen (erster Eintrag zeigt auf "ST_UNIT_TYPE_AMMO_ENERGY_CELL"), 32 Byte je Eintrag.
// FUNCTION: STTA 0x49b770
void* __cdecl unit_type_entry(int i) {
    return &re::global<uint8_t>(0x58e9f0 + i * 32);
}
RE_HOOK(0x49b770, unit_type_entry, "8b 44 24 04 c1 e0 05 05 f0 e9 58 00");

// ---- float-Globals lesen (fld; Rückgabe in ST0)

// FUNCTION: STTA 0x4edaf0
float __cdecl global_5b7ebc_getf() {
    return re::global<float>(0x5b7ebc);
}
RE_HOOK(0x4edaf0, global_5b7ebc_getf, "d9 05 bc 7e 5b 00 c3");

// FUNCTION: STTA 0x4f5600
float __cdecl volume_plain_get() {
    return re::global<float>(0x5b86d8);
}
RE_HOOK(0x4f5600, volume_plain_get, "d9 05 d8 86 5b 00 c3");

// FUNCTION: STTA 0x4f5610
float __cdecl volume_channels_get() {
    return re::global<float>(0x5b9f64);
}
RE_HOOK(0x4f5610, volume_channels_get, "d9 05 64 9f 5b 00 c3");

// FUNCTION: STTA 0x533ea0
float __cdecl fps_get() {
    return re::global<float>(0x5bc830);
}
RE_HOOK(0x533ea0, fps_get, "d9 05 30 c8 5b 00 c3");

// FUNCTION: STTA 0x533f00
float __cdecl frame_seconds_get() {
    return re::global<float>(0x5bca48);
}
RE_HOOK(0x533f00, frame_seconds_get, "d9 05 48 ca 5b 00 c3");

// 1 / gemittelte Bildzeit (FDIV unter 24-Bit-FPU, also float-Division).
// FUNCTION: STTA 0x533f20
float __cdecl frame_rate_avg() {
    return g_float_one / g_frame_seconds_avg;
}
RE_HOOK(0x533f20, frame_rate_avg, "d9 05 0c c3 55 00 d8 35 4c ca 5b 00");

// Neuen Wert setzen, alten als float zurück.
// FUNCTION: STTA 0x540cd0
float __cdecl global_5c6b98_exchangef(float v) {
    float& g = re::global<float>(0x5c6b98);
    const float old = g;
    g = v;
    return old;
}
RE_HOOK(0x540cd0, global_5c6b98_exchangef, "8b 44 24 04 d9 05 98 6b 5c 00");

// ---- Globals ändern

// FUNCTION: STTA 0x4f22e0
void __cdecl global_5b8370_inc() {
    ++re::global<int>(0x5b8370);
}
RE_HOOK(0x4f22e0, global_5b8370_inc, "ff 05 70 83 5b 00 c3");

// FUNCTION: STTA 0x54ba20
void __cdecl global_5c7dd0_dec() {
    --re::global<int>(0x5c7dd0);
}
RE_HOOK(0x54ba20, global_5c7dd0_dec, "ff 0d d0 7d 5c 00 c3");

// Hauptschleife beenden (game_frame prüft 0x5bc834).
// FUNCTION: STTA 0x533f60
void __cdecl quit_request() {
    g_quit_requested = 1;
}
RE_HOOK(0x533f60, quit_request, "c7 05 34 c8 5b 00 01 00 00 00 c3");

// Zähler: alten Wert zurück, dann erhöhen (Kennungen vergeben).
// FUNCTION: STTA 0x497380
int __cdecl global_56b618_next() {
    return post_increment(0x56b618);
}
RE_HOOK(0x497380, global_56b618_next, "8b 0d 18 b6 56 00 8b c1 41");

// FUNCTION: STTA 0x4f1570
int __cdecl global_5b851c_next() {
    return post_increment(0x5b851c);
}
RE_HOOK(0x4f1570, global_5b851c_next, "8b 0d 1c 85 5b 00 8b c1 41");

// Neuen Wert setzen, alten zurück.
// FUNCTION: STTA 0x403030
int __cdecl global_56078c_exchange(int v) {
    return exchange(0x56078c, v);
}
RE_HOOK(0x403030, global_56078c_exchange, "8b 4c 24 04 a1 8c 07 56 00");

// FUNCTION: STTA 0x488510
int __cdecl global_56a858_exchange(int v) {
    return exchange(0x56a858, v);
}
RE_HOOK(0x488510, global_56a858_exchange, "8b 4c 24 04 a1 58 a8 56 00");

// FUNCTION: STTA 0x4972d0
int __cdecl global_5b4634_exchange(int v) {
    return exchange(0x5b4634, v);
}
RE_HOOK(0x4972d0, global_5b4634_exchange, "8b 4c 24 04 a1 34 46 5b 00");

// FUNCTION: STTA 0x4edad0
int __cdecl global_5b86bc_exchange(int v) {
    return exchange(0x5b86bc, v);
}
RE_HOOK(0x4edad0, global_5b86bc_exchange, "8b 4c 24 04 a1 bc 86 5b 00");

// FUNCTION: STTA 0x4f3a20
int __cdecl global_5b7e84_exchange(int v) {
    return exchange(0x5b7e84, v);
}
RE_HOOK(0x4f3a20, global_5b7e84_exchange, "8b 4c 24 04 a1 84 7e 5b 00");

// FUNCTION: STTA 0x52b900
int __cdecl global_5bb1a4_exchange(int v) {
    return exchange(0x5bb1a4, v);
}
RE_HOOK(0x52b900, global_5bb1a4_exchange, "8b 4c 24 04 a1 a4 b1 5b 00");

// FUNCTION: STTA 0x534490
int __cdecl global_5bca60_exchange(int v) {
    return exchange(0x5bca60, v);
}
RE_HOOK(0x534490, global_5bca60_exchange, "8b 4c 24 04 a1 60 ca 5b 00");

// FUNCTION: STTA 0x54a4a0
int __cdecl global_5ad720_exchange(int v) {
    return exchange(0x5ad720, v);
}
RE_HOOK(0x54a4a0, global_5ad720_exchange, "8b 4c 24 04 a1 20 d7 5a 00");

// FUNCTION: STTA 0x4effe0
int __cdecl global_5b7e88_nonzero() {
    return re::global<int>(0x5b7e88) != 0;
}
RE_HOOK(0x4effe0, global_5b7e88_nonzero, "8b 0d 88 7e 5b 00 33 c0 85 c9");

// ---- Felder einer Struktur (erstes Argument, Rückgabe wie im Original in EAX)

// FUNCTION: STTA 0x430d50
void* __cdecl flag0_clear_430d50(void* p) {
    at(p, 0) &= ~1;
    return p;
}
RE_HOOK(0x430d50, flag0_clear_430d50, "8b 44 24 04 83 20 fe c3");

// FUNCTION: STTA 0x43f180
void* __cdecl flags20_clear_43f180(void* p) {
    at(p, 0x20) &= ~3;
    return p;
}
RE_HOOK(0x43f180, flags20_clear_43f180, "8b 44 24 04 83 60 20 fc c3");

// FUNCTION: STTA 0x4a0720
void* __cdecl flags10_set20_4a0720(void* p) {
    at(p, 0x10) |= 0x20;
    return p;
}
RE_HOOK(0x4a0720, flags10_set20_4a0720, "8b 44 24 04 83 48 10 20 c3");

// Zeitgeber: +0x1c.
// FUNCTION: STTA 0x537550
int __cdecl field1c_get_537550(void* p) {
    return at(p, 0x1c);
}
RE_HOOK(0x537550, field1c_get_537550, "8b 44 24 04 8b 40 1c c3");

// Empfänger: Sperrzähler +0x28 erhöhen bzw. bis 0 herunterzählen (message_deliver prüft +0x28).
// FUNCTION: STTA 0x538300
void* __cdecl receiver_block(void* p) {
    ++at(p, 0x28);
    return p;
}
RE_HOOK(0x538300, receiver_block, "8b 44 24 04 ff 40 28 c3");

// FUNCTION: STTA 0x538310
uint32_t __cdecl receiver_unblock(void* p) {
    uint32_t& n = at<uint32_t>(p, 0x28);
    if (n > 0) --n;
    return n;
}
RE_HOOK(0x538310, receiver_unblock, "8b 4c 24 04 8b 41 28 85 c0 76 04");

// FUNCTION: STTA 0x434d20
int __cdecl field_dc_get_434d20(void* p) {
    return at(p, 0xdc);
}
RE_HOOK(0x434d20, field_dc_get_434d20, "8b 44 24 04 8b 80 dc 00 00 00 c3");

// FUNCTION: STTA 0x4e8330
void* __cdecl field58_reset_4e8330(void* p) {
    at(p, 0x58) = -1;
    return p;
}
RE_HOOK(0x4e8330, field58_reset_4e8330, "8b 44 24 04 c7 40 58 ff ff ff ff c3");

// FUNCTION: STTA 0x4ec450
void* __cdecl field50_reset_4ec450(void* p) {
    at(p, 0x50) = -1;
    return p;
}
RE_HOOK(0x4ec450, field50_reset_4ec450, "8b 44 24 04 c7 40 50 ff ff ff ff c3");

// FUNCTION: STTA 0x4ea8d0
void* __cdecl field130_reset_4ea8d0(void* p) {
    at(p, 0x130) = -1;
    return p;
}
RE_HOOK(0x4ea8d0, field130_reset_4ea8d0, "8b 44 24 04 c7 80 30 01 00 00 ff ff ff ff c3");

// FUNCTION: STTA 0x53f960
void* __cdecl field60_one_53f960(void* p) {
    at<float>(p, 0x60) = 1.0f;
    return p;
}
RE_HOOK(0x53f960, field60_one_53f960, "8b 44 24 04 c7 40 60 00 00 80 3f c3");

// FUNCTION: STTA 0x437a70
void* __cdecl fields60_64_set_437a70(void* p) {
    at(p, 0x60) = at(p, 0x64) = 1;
    return p;
}
RE_HOOK(0x437a70, fields60_64_set_437a70, "8b 44 24 04 b9 01 00 00 00 89 48 60");

// FUNCTION: STTA 0x408010
int __cdecl field0_zero_408010(void* p) {
    return at(p, 0) == 0;
}
RE_HOOK(0x408010, field0_zero_408010, "8b 4c 24 04 33 c0 83 39 00");

// FUNCTION: STTA 0x409970
int __cdecl field4_set_409970(void* p) {
    return at(p, 4) = 1;
}
RE_HOOK(0x409970, field4_set_409970, "8b 4c 24 04 b8 01 00 00 00 89 41 04");

// Neuen Wert in +0x58, alten zurück (aus 0x402d50).
// FUNCTION: STTA 0x5365d0
int __cdecl field58_exchange_5365d0(void* p, int v) {
    const int old = at(p, 0x58);
    at(p, 0x58) = v;
    return old;
}
RE_HOOK(0x5365d0, field58_exchange_5365d0, "8b 4c 24 04 8b 54 24 08 8b 41 58");

// float-Feld, dessen Index bei +0x190 steht.
// FUNCTION: STTA 0x53c900
float __cdecl indexed_float_53c900(void* p) {
    return at<float>(p, at(p, 0x190) * 4);
}
RE_HOOK(0x53c900, indexed_float_53c900, "8b 44 24 04 8b 88 90 01 00 00 d9 04 88");

// p + (p+0x1900) * 64: aktueller Eintrag eines Stapels zu 64 Byte.
// FUNCTION: STTA 0x53c8f0
void* __cdecl stack_top_53c8f0(void* p) {
    return static_cast<uint8_t*>(p) + at(p, 0x1900) * 64;
}
RE_HOOK(0x53c8f0, stack_top_53c8f0, "8b 4c 24 04 8b 81 00 19 00 00 c1 e0 06");

// FUNCTION: STTA 0x535c40
void* __cdecl fieldc_clear_535c40(void* p) {
    if (p) at(p, 0xc) = 0;
    return p;
}
RE_HOOK(0x535c40, fieldc_clear_535c40, "8b 44 24 04 85 c0 74 07 c7 40 0c 00 00 00 00");

// FUNCTION: STTA 0x535c50
void* __cdecl fieldc_set_535c50(void* p) {
    if (p) at(p, 0xc) = 1;
    return p;
}
RE_HOOK(0x535c50, fieldc_set_535c50, "8b 44 24 04 85 c0 74 07 c7 40 0c 01 00 00 00");

// Ab hier zählt das zweite Argument (das erste ist unbenutzt, vermutlich this-artig).
// FUNCTION: STTA 0x48abf0
int __cdecl field24_nonzero_48abf0(void*, void* p) {
    return at<uint32_t>(p, 0x24) != 0;
}
RE_HOOK(0x48abf0, field24_nonzero_48abf0, "8b 4c 24 08 33 c0 3b 41 24 1b c0");

// FUNCTION: STTA 0x4a0be0
int __cdecl fieldc_bit25_4a0be0(void*, void* p) {
    return (at<uint32_t>(p, 0xc) >> 25) & 1;
}
RE_HOOK(0x4a0be0, fieldc_bit25_4a0be0, "8b 44 24 08 8b 40 0c c1 e8 19 83 e0 01");

// FUNCTION: STTA 0x54cc40
int __cdecl field1c_or_zero_54cc40(void*, void* p) {
    return p ? at(p, 0x1c) : 0;
}
RE_HOOK(0x54cc40, field1c_or_zero_54cc40, "8b 44 24 08 85 c0 75 01 c3 8b 40 1c c3");

// FUNCTION: STTA 0x54ccc0
int __cdecl field14_or_zero_54ccc0(void*, void* p) {
    return p ? at(p, 0x14) : 0;
}
RE_HOOK(0x54ccc0, field14_or_zero_54ccc0, "8b 44 24 08 85 c0 75 01 c3 8b 40 14 c3");

// FUNCTION: STTA 0x54ce10
int __cdecl field10_or_zero_54ce10(void* p) {
    return p ? at(p, 0x10) : 0;
}
RE_HOOK(0x54ce10, field10_or_zero_54ce10, "8b 44 24 04 85 c0 75 01 c3 8b 40 10 c3");

// FUNCTION: STTA 0x46cf20
int __cdecl array35c_get_46cf20(void*, void* p, int i) {
    return at(p, 0x35c + i * 4);
}
RE_HOOK(0x46cf20, array35c_get_46cf20, "8b 44 24 0c 8b 4c 24 08 8b 84 81 5c 03 00 00");

// FUNCTION: STTA 0x4b0650
int __cdecl array164_get_4b0650(void* p, int i) {
    return at(p, 0x164 + i * 4);
}
RE_HOOK(0x4b0650, array164_get_4b0650, "8b 44 24 08 8b 4c 24 04 8b 84 81 64 01 00 00");

// 0xd6 Wörter nullen; EAX bleibt 0 (rep stosd).
// FUNCTION: STTA 0x5219f0
int __cdecl clear_358_5219f0(void* p) {
    std::memset(p, 0, 0xd6 * 4);
    return 0;
}
RE_HOOK(0x5219f0, clear_358_5219f0, "57 8b 7c 24 08 b9 d6 00 00 00 33 c0 f3 ab");

// ---- Weiterleitungen

// FUNCTION: STTA 0x439190
int __cdecl list_init_439190(void* h) {
    return list_init(h);
}
RE_HOOK(0x439190, list_init_439190, "8b 44 24 04 50 e8 96 2d 10 00");

// FUNCTION: STTA 0x49ae20
int __cdecl list_init_at8_49ae20(void* p) {
    return list_init(static_cast<uint8_t*>(p) + 8);
}
RE_HOOK(0x49ae20, list_init_at8_49ae20, "8b 44 24 04 83 c0 08 50 e8 03 11 0a 00");

// FUNCTION: STTA 0x4392c0
int __cdecl list_free_all_4392c0(void* h) {
    return list_free_all(h);
}
RE_HOOK(0x4392c0, list_free_all_4392c0, "8b 44 24 04 50 e8 86 2c 10 00");

// FUNCTION: STTA 0x48b310
int __cdecl list_remove_48b310(void*, void* n) {
    return list_remove(n);
}
RE_HOOK(0x48b310, list_remove_48b310, "8b 44 24 08 50 e8 16 0d 0b 00");

// FUNCTION: STTA 0x535c30
int __cdecl list_remove_if_535c30(void* n) {
    return n ? list_remove(n) : 0;
}
RE_HOOK(0x535c30, list_remove_if_535c30, "8b 44 24 04 85 c0 74 07 50 e8 f2 63 00 00");

// FUNCTION: STTA 0x496e40
int __cdecl list_delete_if_496e40(void* n) {
    return n ? list_delete(n) : 0;
}
RE_HOOK(0x496e40, list_delete_if_496e40, "8b 44 24 04 85 c0 74 07 50 e8 c2 51 0a 00");

// FUNCTION: STTA 0x48ae80
void* __cdecl list_last_48ae80(void* h) {
    return list_last(h);
}
RE_HOOK(0x48ae80, list_last_48ae80, "8b 44 24 04 50 e8 d6 12 0b 00");

// FUNCTION: STTA 0x48ae90
void* __cdecl list_first_48ae90(void* h) {
    return list_first(h);
}
RE_HOOK(0x48ae90, list_first_48ae90, "8b 44 24 04 50 e8 a6 12 0b 00");

// FUNCTION: STTA 0x4aee60
int __cdecl heap_free_4aee60(void* p) {
    return heap_free(p);
}
RE_HOOK(0x4aee60, heap_free_4aee60, "8b 44 24 04 50 e8 b6 35 08 00");

// FUNCTION: STTA 0x4fa920
int __cdecl heap_free_field8_4fa920(void* p) {
    return heap_free(at<void*>(p, 8));
}
RE_HOOK(0x4fa920, heap_free_field8_4fa920, "8b 44 24 04 8b 48 08 51 e8 f3 7a 03 00");

// FUNCTION: STTA 0x500900
int __cdecl heap_free_field4_500900(void* p) {
    return heap_free(at<void*>(p, 4));
}
RE_HOOK(0x500900, heap_free_field4_500900, "8b 44 24 04 8b 48 04 51 e8 13 1b 03 00");

// malloc der Exe-CRT (Speicher, den die CRT der Exe wieder freigibt).
// FUNCTION: STTA 0x531de0
void* __cdecl bt_malloc(size_t n) {
    return crt_malloc(n);
}
RE_HOOK(0x531de0, bt_malloc, "8b 44 24 04 50 e8 8f ce 01 00");

// FUNCTION: STTA 0x533d00
void __cdecl workdir_restore() {
    set_working_directory(&re::global<char>(0x5bc944));
}
RE_HOOK(0x533d00, workdir_restore, "68 44 c9 5b 00 e8 56 fe ff ff");

// FUNCTION: STTA 0x533b30
HWND __cdecl main_window_capture() {
    return SetCapture(g_main_window);
}
RE_HOOK(0x533b30, main_window_capture, "a1 3c c8 5b 00 50 ff 15 20 c2 55 00");

// FUNCTION: STTA 0x4ec3a0
void __cdecl log_create_units() {
    bt_log("C1M1D: Create in game units\n");
}
RE_HOOK(0x4ec3a0, log_create_units, "68 6c c9 57 00 e8 56 5a 04 00");

// float * Konstante (FMUL unter 24-Bit-FPU).
// FUNCTION: STTA 0x42c0b0
float __cdecl scale_55c4a0(float v) {
    return v * re::global<const float>(0x55c4a0);
}
RE_HOOK(0x42c0b0, scale_55c4a0, "d9 44 24 04 d8 0d a0 c4 55 00 c3");

// FUNCTION: STTA 0x542200
float __cdecl scale_55c688(void*, float v) {
    return v * re::global<const float>(0x55c688);
}
RE_HOOK(0x542200, scale_55c688, "d9 44 24 08 d8 0d 88 c6 55 00 c3");

// float nach Ganzzahl über __ftol (abschneiden, EDX:EAX).
// FUNCTION: STTA 0x53e5e0
int64_t __cdecl float_to_int(float v) {
    return static_cast<int64_t>(v);
}
RE_HOOK(0x53e5e0, float_to_int, "d9 44 24 04 e9 67 f7 00 00");

// ---- x87-Mathematik: dieselben Befehle, damit die Ergebnisse bitgleich bleiben (SSE-sinf/cosf runden anders).

// FUNCTION: STTA 0x53c9d0
__declspec(naked) float __cdecl fpu_cos(float) {
    __asm { fld dword ptr [esp + 4]
        fcos
        ret }
}
RE_HOOK(0x53c9d0, fpu_cos, "d9 44 24 04 d9 ff c3");

// FUNCTION: STTA 0x53c9e0
__declspec(naked) float __cdecl fpu_sin(float) {
    __asm { fld dword ptr [esp + 4]
        fsin
        ret }
}
RE_HOOK(0x53c9e0, fpu_sin, "d9 44 24 04 d9 fe c3");

// FUNCTION: STTA 0x53c5b0
__declspec(naked) float __cdecl fpu_tan(float) {
    __asm { fld dword ptr [esp + 4]
        fptan
        fstp st(0)
        ret }
}
RE_HOOK(0x53c5b0, fpu_tan, "d9 44 24 04 d9 f2 dd d8 c3");

// atan(v) = fpatan mit ST1 = v, ST0 = 1.
// FUNCTION: STTA 0x53c5a0
__declspec(naked) float __cdecl fpu_atan(float) {
    __asm { fld dword ptr [esp + 4]
        fld1
        fpatan
        ret }
}
RE_HOOK(0x53c5a0, fpu_atan, "d9 44 24 04 d9 e8 d9 f3 c3");

// atan2(y, x) = fpatan mit ST1 = y, ST0 = x.
// FUNCTION: STTA 0x53c590
__declspec(naked) float __cdecl fpu_atan2(float, float) {
    __asm { fld dword ptr [esp + 4]
        fld dword ptr [esp + 8]
        fpatan
        ret }
}
RE_HOOK(0x53c590, fpu_atan2, "d9 44 24 04 d9 44 24 08 d9 f3 c3");

// ======== Zweite Runde: 17 bis 23 Byte

namespace {
auto* const list_create = re::orig<void* __cdecl()>(0x53bf10);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_count = re::orig<int __cdecl(void*)>(0x53c180);
auto* const list_append_all = re::orig<void* __cdecl(void*, void*)>(0x53c1b0);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const input_dispatch = re::orig<int __cdecl(void*, int, int, int)>(0x5381c0);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
int& g_sound_enabled = re::global<int>(0x5baf34);
int& g_sound_buffer = re::global<int>(0x5ba06c);
int& g_5b851c = re::global<int>(0x5b851c);  // Zähler, siehe global_5b851c_next

// FMOD 3 über die Importtabelle der Exe (Rückgabe signed char, EAX unverändert durchgereicht)
int fsound_memory_get_stats(int* a, int* b) {
    return (*re::orig<int(__stdcall*)(int*, int*)>(0x55c270))(a, b);
}
int fsound_set_hwnd(HWND w) {
    return (*re::orig<int(__stdcall*)(HWND)>(0x55c274))(w);
}
}  // namespace

// Eintrag i der Tabelle 0x58cd38: Feld +4 lesen bzw. setzen (setzen aus game_winmain).
// FUNCTION: STTA 0x52b950
int __cdecl table_58cd38_get4(int i) {
    return at(table_58cd38_entry(i), 4);
}
RE_HOOK(0x52b950, table_58cd38_get4, "8b 44 24 04 50 e8 e6 ff ff ff");

// FUNCTION: STTA 0x52b970
void* __cdecl table_58cd38_set4(int i, int v) {
    void* e = table_58cd38_entry(i);
    at(e, 4) = v;
    return e;
}
RE_HOOK(0x52b970, table_58cd38_set4, "8b 44 24 04 50 e8 c6 ff ff ff");

// Eintrag i der Tabelle 0x596478, 200 Byte je Eintrag.
// FUNCTION: STTA 0x4f03c0
void* __cdecl table_596478_entry(int i) {
    return &re::global<uint8_t>(0x596478 + i * 200);
}
RE_HOOK(0x4f03c0, table_596478_entry, "8b 44 24 04 8d 04 80 8d 04 80");

// FUNCTION: STTA 0x49b060
int __cdecl list_count_at8_49b060(void* p) {
    return list_count(static_cast<uint8_t*>(p) + 8);
}
RE_HOOK(0x49b060, list_count_at8_49b060, "8b 44 24 04 83 c0 08 50 e8 13 11 0a 00");

// FUNCTION: STTA 0x423c80
void* __cdecl list_first_atd0_423c80(void* p) {
    return list_first(static_cast<uint8_t*>(p) + 0xd0);
}
RE_HOOK(0x423c80, list_first_atd0_423c80, "8b 44 24 04 05 d0 00 00 00 50 e8 b1 84 11 00");

// FUNCTION: STTA 0x48aea0
void* __cdecl list_next_48aea0(void* h, void* n) {
    return list_next(h, n);
}
RE_HOOK(0x48aea0, list_next_48aea0, "8b 44 24 08 8b 4c 24 04 50 51 e8 e1 10 0b 00");

// Erstes Element der Liste in Slot i (+8 + i * 4).
// FUNCTION: STTA 0x439440
void* __cdecl list_first_slot_439440(void* p, int i) {
    return list_first(at<void*>(p, 8 + i * 4));
}
RE_HOOK(0x439440, list_first_slot_439440, "8b 44 24 08 8b 4c 24 04 8b 54 81 08");

// FUNCTION: STTA 0x48aef0
void* __cdecl list_append_all_at30_48aef0(void* p, void* src) {
    return list_append_all(static_cast<uint8_t*>(p) + 0x30, src);
}
RE_HOOK(0x48aef0, list_append_all_at30_48aef0, "8b 4c 24 04 8b 44 24 08 83 c1 30");

// FUNCTION: STTA 0x48b1c0
int __cdecl list_push_back_at20_48b1c0(void* p, void* n) {
    return list_push_back(static_cast<uint8_t*>(p) + 0x20, n);
}
RE_HOOK(0x48b1c0, list_push_back_at20_48b1c0, "8b 4c 24 04 8b 44 24 08 83 c1 20");

// FUNCTION: STTA 0x48b2f0
int __cdecl list_push_front_at28_48b2f0(void* p, void* n) {
    return list_push_front(static_cast<uint8_t*>(p) + 0x28, n);
}
RE_HOOK(0x48b2f0, list_push_front_at28_48b2f0, "8b 4c 24 04 8b 44 24 08 83 c1 28");

// Neue Liste nach 0x5d2228, 0x5d2224 und 0x5d222c auf 0.
// FUNCTION: STTA 0x4042d0
int __cdecl list_5d2228_init() {
    re::global<void*>(0x5d2228) = list_create();
    re::global<int>(0x5d2224) = re::global<int>(0x5d222c) = 0;
    return 0;
}
RE_HOOK(0x4042d0, list_5d2228_init, "e8 3b 7c 13 00 a3 28 22 5d 00");

// Texte aus der Sprachtabelle: Basis-ID + offset.
// FUNCTION: STTA 0x4aecf0
const char* __cdecl locale_text_1b1(int offset) {
    return locale_get_string_offset(0x1b1, offset);
}
RE_HOOK(0x4aecf0, locale_text_1b1, "8b 44 24 04 50 68 b1 01 00 00");

// FUNCTION: STTA 0x4aed10
const char* __cdecl locale_text_1a7(int offset) {
    return locale_get_string_offset(0x1a7, offset);
}
RE_HOOK(0x4aed10, locale_text_1a7, "8b 44 24 04 50 68 a7 01 00 00");

// FUNCTION: STTA 0x4aed30
const char* __cdecl locale_text_1bc(int offset) {
    return locale_get_string_offset(0x1bc, offset);
}
RE_HOOK(0x4aed30, locale_text_1bc, "8b 44 24 04 50 68 bc 01 00 00");

// FUNCTION: STTA 0x4aed50
const char* __cdecl locale_text_1c6(int offset) {
    return locale_get_string_offset(0x1c6, offset);
}
RE_HOOK(0x4aed50, locale_text_1c6, "8b 44 24 04 50 68 c6 01 00 00");

// FUNCTION: STTA 0x531b50
int __cdecl driver_unload(HMODULE m) {
    FreeLibrary(m);
    return 1;
}
RE_HOOK(0x531b50, driver_unload, "8b 44 24 04 50 ff 15 80 c0 55 00");

// FUNCTION: STTA 0x53bee0
int __cdecl field8_set_53bee0(void* p, int v) {
    at(p, 8) = v;
    return 1;
}
RE_HOOK(0x53bee0, field8_set_53bee0, "8b 4c 24 04 8b 44 24 08 89 41 08");

// +0x78 nach +0x7c schieben, +0x78 = 0.
// FUNCTION: STTA 0x43dd20
void* __cdecl field78_shift_43dd20(void* p) {
    at(p, 0x7c) = at(p, 0x78);
    at(p, 0x78) = 0;
    return p;
}
RE_HOOK(0x43dd20, field78_shift_43dd20, "8b 44 24 04 8b 48 78 c7 40 78 00 00 00 00");

// Gemittelte Bildzeit nach 0x5b4644 und 0x5b463c.
// FUNCTION: STTA 0x49bdd0
void __cdecl frame_seconds_snapshot_49bdd0() {
    const float f = frame_seconds_avg();
    re::global<float>(0x5b4644) = f;
    re::global<float>(0x5b463c) = f;
}
RE_HOOK(0x49bdd0, frame_seconds_snapshot_49bdd0, "e8 3b 81 09 00 d9 15 44 46 5b 00");

// FUNCTION: STTA 0x4a7050
void* __cdecl field4c_copy_4a7050(void* from, void* to) {
    at(to, 0x150) = at(from, 0x4c);
    return from;
}
RE_HOOK(0x4a7050, field4c_copy_4a7050, "8b 44 24 04 8b 54 24 08 8b 48 4c");

// Puffer 0x5ba06c, wenn der Ton an ist, sonst 0.
// FUNCTION: STTA 0x4f4f20
int __cdecl sound_buffer_get() {
    return g_sound_enabled ? g_sound_buffer : 0;
}
RE_HOOK(0x4f4f20, sound_buffer_get, "a1 34 af 5b 00 8b 0d 6c a0 5b 00");

// FUNCTION: STTA 0x487540
int __cdecl field8_inc_487540(void* p) {
    return p ? ++at(p, 8) : 0;
}
RE_HOOK(0x487540, field8_inc_487540, "8b 44 24 04 85 c0 75 01 c3 8b 48 08");

// 7 Wörter ab +0x28 nullen; EAX bleibt 0.
// FUNCTION: STTA 0x524730
int __cdecl clear_28_524730(void* p) {
    std::memset(static_cast<uint8_t*>(p) + 0x28, 0, 7 * 4);
    return 0;
}
RE_HOOK(0x524730, clear_28_524730, "8b 44 24 04 57 b9 07 00 00 00");

// FUNCTION: STTA 0x533530
void* __cdecl field488_set_533530(void* p, int v) {
    if (p) at(p, 0x488) = v;
    return p;
}
RE_HOOK(0x533530, field488_set_533530, "8b 44 24 04 85 c0 74 0a 8b 4c 24 08");

// Empfänger sperren bzw. entsperren, immer 1.
// FUNCTION: STTA 0x538350
int __cdecl receiver_block_1(void* p) {
    receiver_block(p);
    return 1;
}
RE_HOOK(0x538350, receiver_block_1, "8b 44 24 04 50 e8 a6 ff ff ff");

// FUNCTION: STTA 0x5383a0
int __cdecl receiver_unblock_1(void* p) {
    receiver_unblock(p);
    return 1;
}
RE_HOOK(0x5383a0, receiver_unblock_1, "8b 44 24 04 50 e8 66 ff ff ff");

// FUNCTION: STTA 0x538ee0
void* __cdecl fields58_5c_set_538ee0(void* p, int a, int b) {
    at(p, 0x5c) = b;
    at(p, 0x58) = a;
    return p;
}
RE_HOOK(0x538ee0, fields58_5c_set_538ee0, "8b 44 24 04 8b 4c 24 0c 8b 54 24 08");

// Eintrag i (< 30, vorzeichenbehaftet) eines Arrays, sonst 0.
// FUNCTION: STTA 0x43fb10
int __cdecl array30_get_43fb10(int* a, int i) {
    return i < 30 ? a[i] : 0;
}
RE_HOOK(0x43fb10, array30_get_43fb10, "8b 44 24 08 83 f8 1e 7c 03");

// FUNCTION: STTA 0x464160
void* __cdecl fields_c_14_init_464160(void* p) {
    at(p, 0xc) = 0;
    at<float>(p, 0x10) = 600.0f;
    at(p, 0x14) = 0;
    return p;
}
RE_HOOK(0x464160, fields_c_14_init_464160, "8b 44 24 04 33 c9 89 48 0c");

// p->+8->+0x10->+0x50->+0x74->+8.
// FUNCTION: STTA 0x491e60
int __cdecl chain_491e60(void* p) {
    return at(at<void*>(at<void*>(at<void*>(at<void*>(p, 8), 0x10), 0x50), 0x74), 8);
}
RE_HOOK(0x491e60, chain_491e60, "8b 44 24 04 8b 48 08 8b 51 10");

// FUNCTION: STTA 0x4b1160
void* __cdecl fields88_8c_reset_4b1160(void* p) {
    at(p, 0x88) = at(p, 0x8c) = -1;
    return p;
}
RE_HOOK(0x4b1160, fields88_8c_reset_4b1160, "8b 44 24 04 83 c9 ff 89 88 88 00 00 00");

// Gegenstück zu global_5b851c_next: alten Wert zurück, nur über 0 herunterzählen.
// FUNCTION: STTA 0x4f1580
int __cdecl global_5b851c_prev() {
    const int old = g_5b851c;
    if (old > 0) g_5b851c = old - 1;
    return old;
}
RE_HOOK(0x4f1580, global_5b851c_prev, "8b 0d 1c 85 5b 00 85 c9 8b c1");

// FUNCTION: STTA 0x4f15a0
int __cdecl global_5b851c_below_limit() {
    return g_5b851c < re::global<int>(0x5b8520);
}
RE_HOOK(0x4f15a0, global_5b851c_below_limit, "8b 0d 1c 85 5b 00 8b 15 20 85 5b 00");

// Nachricht 2 an p (wie global_5b1b24_release).
// FUNCTION: STTA 0x530c50
int __cdecl send_msg2_530c50(void* p) {
    return input_dispatch(p, 2, 0, 0);
}
RE_HOOK(0x530c50, send_msg2_530c50, "8b 44 24 04 6a 00 6a 00 6a 02 50");

// p ? p->+0xc->+0x2c->+8 : 0.
// FUNCTION: STTA 0x405570
int __cdecl chain_405570(void* p) {
    return p ? at(at<void*>(at<void*>(p, 0xc), 0x2c), 8) : 0;
}
RE_HOOK(0x405570, chain_405570, "8b 44 24 04 85 c0 74 0a 8b 40 0c");

// Index des höchsten gesetzten Bits, -1 für 0.
// FUNCTION: STTA 0x49b7b0
int __cdecl highest_bit(uint32_t v) {
    int n = 0;
    for (; v; v >>= 1) ++n;
    return n - 1;
}
RE_HOOK(0x49b7b0, highest_bit, "8b 44 24 04 33 c9 85 c0 74 07");

// float-Feld +0x30 von p->+0x2c->+8 austauschen, alten Wert zurück.
// FUNCTION: STTA 0x51cbf0
float __cdecl field30_exchangef_51cbf0(void* p, int bits) {
    void* o = at<void*>(at<void*>(p, 0x2c), 8);
    const float old = at<float>(o, 0x30);
    at(o, 0x30) = bits;
    return old;
}
RE_HOOK(0x51cbf0, field30_exchangef_51cbf0, "8b 44 24 04 8b 54 24 08 8b 48 2c");

// *out = p->+8 (falls out), Rückgabe p->+4.
// FUNCTION: STTA 0x5322f0
int __cdecl fields4_8_get_5322f0(void* p, int* out) {
    if (out) *out = at(p, 8);
    return at(p, 4);
}
RE_HOOK(0x5322f0, fields4_8_get_5322f0, "8b 4c 24 08 8b 44 24 04 85 c9 74 05");

// FUNCTION: STTA 0x53c940
void* __cdecl field190_reset_53c940(void* p) {
    at(p, 0x190) = 0;
    at<float>(p, 0) = 1.0f;
    return p;
}
RE_HOOK(0x53c940, field190_reset_53c940, "8b 44 24 04 c7 80 90 01 00 00 00 00 00 00");

// FUNCTION: STTA 0x4f5880
int __cdecl sound_memory_stats(int* current, int* max) {
    return fsound_memory_get_stats(current, max);
}
RE_HOOK(0x4f5880, sound_memory_stats, "8b 44 24 08 8b 4c 24 04 50 51 ff 15 70 c2 55 00");

// FMOD an das Hauptfenster binden, falls es eines gibt.
// FUNCTION: STTA 0x4f57f0
int __cdecl sound_set_window() {
    if (!get_main_window()) return 0;
    return fsound_set_hwnd(get_main_window());
}
RE_HOOK(0x4f57f0, sound_set_window, "e8 fb e2 03 00 85 c0 74 0c");

// FUNCTION: STTA 0x533b40
int __cdecl main_window_has_capture() {
    return GetCapture() == g_main_window;
}
RE_HOOK(0x533b40, main_window_has_capture, "ff 15 28 c2 55 00 8b 15 3c c8 5b 00");

// Vier floats negieren (FCHS: nur das Vorzeichen), Rückgabe p + 16 wie das Original in EAX.
// FUNCTION: STTA 0x53cf90
float* __cdecl vec4_negate(float* v) {
    for (int i = 0; i < 4; ++i) v[i] = -v[i];
    return v + 4;
}
RE_HOOK(0x53cf90, vec4_negate, "8b 44 24 04 b9 04 00 00 00 d9 00 d9 e0");

// FUNCTION: STTA 0x409830
int __cdecl fields_clear_409830(int* p) {
    p[0] = p[5] = p[6] = p[7] = 0;
    return 1;
}
RE_HOOK(0x409830, fields_clear_409830, "8b 44 24 04 33 c9 89 08 89 48 14");

// Bit 0 von +0x58 löschen, außer Bit 1 ist gesetzt; Bit 6 von +0x5c immer löschen.
// FUNCTION: STTA 0x43ea80
void* __cdecl flags58_clear_43ea80(void* p) {
    if (!(at(p, 0x58) & 2)) at(p, 0x58) &= ~1;
    at(p, 0x5c) &= ~0x40;
    return p;
}
RE_HOOK(0x43ea80, flags58_clear_43ea80, "8b 44 24 04 8b 48 58 f6 c1 02");

// ======== Dritte Runde: 24 bis 27 Byte

namespace {
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f08_get = re::orig<void* __cdecl()>(0x4f0050);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
void*& g_5b1c28 = re::global<void*>(0x5b1c28);
uint8_t*& g_5bb148 = re::global<uint8_t*>(0x5bb148);  // 43 floats ab +0, 43 ints ab +0xac
void*& g_5b18f4 = re::global<void*>(0x5b18f4);
const float& g_volume_min = re::global<const float>(0x55c324);  // 0.0
const float& g_55c77c = re::global<const float>(0x55c77c);      // Obergrenze für frame_seconds_avg
const float& g_5b82b0 = re::global<const float>(0x5b82b0);
const float& g_5b82b4 = re::global<const float>(0x5b82b4);
const char* text_at(uint32_t addr) {
    return &re::global<const char>(addr);
}
// Eintrag der Tabellen 0x4aeb50 ff.: p + 4 * (i + 4 * (3 * i + a) + b), gerechnet wie im Original.
void* table_entry_4aeb(void* p, int i, int a, int b) {
    return static_cast<uint8_t*>(p) + 4 * (i + 4 * (i * 3 + a) + b);
}
// (g->2c)->8 des Objekts g in 0x5b7f08, nullptr ohne Objekt.
uint8_t* obj_5b7f08_inner() {
    void* g = global_5b7f08_get();
    return g ? at<uint8_t*>(at<void*>(g, 0x2c), 8) : nullptr;
}
}  // namespace

// ---- Nachrichten an input_dispatch mit festem Ziel und Code

// FUNCTION: STTA 0x42c720
int __cdecl send_71f_42c720() {
    return input_dispatch(global_5b7f08_get(), 0x71f, 0, 0);
}
RE_HOOK(0x42c720, send_71f_42c720, "6a 00 6a 00 68 1f 07 00 00");

// FUNCTION: STTA 0x42c740
int __cdecl send_71e_42c740() {
    return input_dispatch(global_5b7f08_get(), 0x71e, 0, 0);
}
RE_HOOK(0x42c740, send_71e_42c740, "6a 00 6a 00 68 1e 07 00 00");

// FUNCTION: STTA 0x49ab00
int __cdecl send_122_49ab00() {
    return input_dispatch(global_5b7ec4_get(), 0x122, 0, 0);
}
RE_HOOK(0x49ab00, send_122_49ab00, "6a 00 6a 00 68 22 01 00 00");

// FUNCTION: STTA 0x49adc0
int __cdecl send_11b_49adc0() {
    return input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
}
RE_HOOK(0x49adc0, send_11b_49adc0, "6a 00 6a 00 68 1b 01 00 00");

// FUNCTION: STTA 0x4a71d0
int __cdecl send_714_4a71d0() {
    return input_dispatch(global_5b7f08_get(), 0x714, 0, 0);
}
RE_HOOK(0x4a71d0, send_714_4a71d0, "6a 00 6a 00 68 14 07 00 00");

// FUNCTION: STTA 0x4a71f0
int __cdecl send_713_4a71f0() {
    return input_dispatch(global_5b7f08_get(), 0x713, 0, 0);
}
RE_HOOK(0x4a71f0, send_713_4a71f0, "6a 00 6a 00 68 13 07 00 00");

// FUNCTION: STTA 0x4a7210
int __cdecl send_715_4a7210() {
    return input_dispatch(global_5b7f08_get(), 0x715, 0, 0);
}
RE_HOOK(0x4a7210, send_715_4a7210, "6a 00 6a 00 68 15 07 00 00");

// FUNCTION: STTA 0x4a7230
int __cdecl send_72a_4a7230() {
    return input_dispatch(global_5b7f08_get(), 0x72a, 0, 0);
}
RE_HOOK(0x4a7230, send_72a_4a7230, "6a 00 6a 00 68 2a 07 00 00");

// FUNCTION: STTA 0x49ad60
int __cdecl send_11a_49ad60(int arg) {
    return input_dispatch(global_5b7ec4_get(), 0x11a, arg, 0);
}
RE_HOOK(0x49ad60, send_11a_49ad60, "8b 44 24 04 6a 00 50 68 1a 01 00 00");

// FUNCTION: STTA 0x49ae00
int __cdecl send_114_49ae00(int arg) {
    return input_dispatch(global_5b7ec4_get(), 0x114, arg, 0);
}
RE_HOOK(0x49ae00, send_114_49ae00, "8b 44 24 04 6a 00 50 68 14 01 00 00");

// FUNCTION: STTA 0x49b2f0
int __cdecl send_137_49b2f0(int arg) {
    return input_dispatch(global_5b7ec4_get(), 0x137, arg, 0);
}
RE_HOOK(0x49b2f0, send_137_49b2f0, "8b 44 24 04 6a 00 50 68 37 01 00 00");

// FUNCTION: STTA 0x4adda0
int __cdecl send_72c_4adda0(int arg) {
    return input_dispatch(global_5b7f08_get(), 0x72c, arg, 0);
}
RE_HOOK(0x4adda0, send_72c_4adda0, "8b 44 24 04 6a 00 50 68 2c 07 00 00");

// FUNCTION: STTA 0x4f0cd0
int __cdecl send_926_4f0cd0(int arg) {
    return input_dispatch(global_5b7e88_get(), 0x926, arg, 0);
}
RE_HOOK(0x4f0cd0, send_926_4f0cd0, "8b 44 24 04 6a 00 50 68 26 09 00 00");

// FUNCTION: STTA 0x479fc0
int __cdecl send_15_479fc0(int arg) {
    return input_dispatch(g_5b1c28, 0x15, arg, 0);
}
RE_HOOK(0x479fc0, send_15_479fc0, "8b 44 24 04 8b 0d 28 1c 5b 00");

// Ziel steht in p->+0x28, Absender ist p selbst.
// FUNCTION: STTA 0x4a4300
int __cdecl send_1314_4a4300(void* p) {
    return input_dispatch(at<void*>(p, 0x28), 0x1314, reinterpret_cast<int>(p), 0);
}
RE_HOOK(0x4a4300, send_1314_4a4300, "8b 44 24 04 6a 00 50 68 14 13 00 00");

// FUNCTION: STTA 0x48dc90
int __cdecl send_12f_48dc90(void* to, int arg) {
    return input_dispatch(to, 0x12f, arg, 0);
}
RE_HOOK(0x48dc90, send_12f_48dc90, "8b 44 24 08 8b 4c 24 04 6a 00 50 68 2f 01 00 00");

// FUNCTION: STTA 0x530c70
int __cdecl send_1713_530c70(void* to, int arg) {
    return input_dispatch(to, 0x1713, arg, 0);
}
RE_HOOK(0x530c70, send_1713_530c70, "8b 44 24 08 8b 4c 24 04 6a 00 50 68 13 17 00 00");

// ---- Missionsereignisse mit Logzeile (Text aus der Exe)

// FUNCTION: STTA 0x4ba180
int* __cdecl c2m6_end_volcano(int, int* flags) {
    bt_log(text_at(0x5702dc));
    *flags &= ~0x8000;
    return flags;
}
RE_HOOK(0x4ba180, c2m6_end_volcano, "68 dc 02 57 00 e8 76 7c 07 00");

// FUNCTION: STTA 0x4df2d0
int* __cdecl c3m4_end_consort_battle(int* flags) {
    bt_log(text_at(0x578e80));
    *flags &= ~0x1000;
    return flags;
}
RE_HOOK(0x4df2d0, c3m4_end_consort_battle, "68 80 8e 57 00 e8 26 2b 05 00");

// FUNCTION: STTA 0x4e17f0
void* __cdecl c3m5_init_event_icons(void* p) {
    bt_log(text_at(0x579b00));
    at(p, 0x5c) = -1;
    return p;
}
RE_HOOK(0x4e17f0, c3m5_init_event_icons, "68 00 9b 57 00 e8 06 06 05 00");

// FUNCTION: STTA 0x4ec430
void* __cdecl c1m1d_init_event_icons(void* p) {
    bt_log(text_at(0x57c9c4));
    at(p, 0x4c) = -1;
    return p;
}
RE_HOOK(0x4ec430, c1m1d_init_event_icons, "68 c4 c9 57 00 e8 c6 59 04 00");

// ---- Felder, Tabellen, Prüfungen

// FUNCTION: STTA 0x42a400
void* __cdecl field1b8_one_42a400(void* p) {
    at<float>(p, 0x1b8) = 1.0f;
    at(p, 0x28) |= 0x1000;
    return p;
}
RE_HOOK(0x42a400, field1b8_one_42a400, "8b 44 24 04 8b 48 28 c7 80 b8 01 00 00");

// Das Original ruft vorher global_5b7f28_addr und verwirft das Ergebnis.
// FUNCTION: STTA 0x4addf0
void* __cdecl fieldf70_clear_4addf0(void* p) {
    at(p, 0xf70) = 0;
    at(p, 0xf74) = 0;
    return p;
}
RE_HOOK(0x4addf0, fieldf70_clear_4addf0, "e8 db 22 04 00 8b 44 24 04");

// Sieben dwords von +0x28 nach +0x44 kopieren, Rückgabe wie EAX im Original (p + 0x60).
// FUNCTION: STTA 0x524750
void* __cdecl copy7_28_to_44_524750(void* p) {
    std::memcpy(static_cast<uint8_t*>(p) + 0x44, static_cast<uint8_t*>(p) + 0x28, 7 * 4);
    return static_cast<uint8_t*>(p) + 0x60;
}
RE_HOOK(0x524750, copy7_28_to_44_524750, "8b 44 24 04 b9 07 00 00 00");

#pragma warning(disable : 4996)  // strncpy_s füllt nicht mit Nullen auf, das Original schon
// FUNCTION: STTA 0x52b910
char* __cdecl global_5bb1a8_set(const char* s) {
    return std::strncpy(&re::global<char>(0x5bb1a8), s, 0x104);
}
RE_HOOK(0x52b910, global_5bb1a8_set, "8b 44 24 04 68 04 01 00 00");

// FUNCTION: STTA 0x4aef50
char* __cdecl strncpy64_4aef50(char* dst, const char* src) {
    return std::strncpy(dst, src, 0x40);
}
RE_HOOK(0x4aef50, strncpy64_4aef50, "8b 44 24 08 56 8b 74 24 08");

// 1 << n für 0 <= n < 32, sonst 0.
// FUNCTION: STTA 0x53c5c0
uint32_t __cdecl bit_mask_53c5c0(int n) {
    return n >= 0 && n < 32 ? 1u << n : 0;
}
RE_HOOK(0x53c5c0, bit_mask_53c5c0, "8b 4c 24 04 85 c9 7c 0d 83 f9 20");

// FUNCTION: STTA 0x486030
BOOL __cdecl dlg_set_text_433(HWND dlg, void* p) {
    return SetDlgItemTextA(dlg, 0x433, static_cast<char*>(p) + 0x44);
}
RE_HOOK(0x486030, dlg_set_text_433, "8b 44 24 08 8b 4c 24 04 83 c0 44 50 68 33 04 00 00");

// FUNCTION: STTA 0x486050
UINT __cdecl dlg_get_text_433(HWND dlg, void* p) {
    return GetDlgItemTextA(dlg, 0x433, static_cast<char*>(p) + 0x44, 7);
}
RE_HOOK(0x486050, dlg_get_text_433, "8b 44 24 08 8b 4c 24 04 83 c0 44 6a 07");

// FUNCTION: STTA 0x49b8d0
int __cdecl field16c_add_49b8d0(void* p, int v) {
    return at(p, 0x16c) += v;
}
RE_HOOK(0x49b8d0, field16c_add_49b8d0, "8b 44 24 04 8b 4c 24 08 8b 90 6c 01 00 00");

// Fünftes Argument auf (0, 0, 1) setzen, die ersten vier bleiben ungenutzt.
// FUNCTION: STTA 0x49eb70
float* __cdecl vec3_unit_z_49eb70(int, int, int, int, float* v) {
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 1.0f;
    return v;
}
RE_HOOK(0x49eb70, vec3_unit_z_49eb70, "8b 44 24 14 c7 00 00 00 00 00");

// FUNCTION: STTA 0x4b16b0
void* __cdecl fieldb4_default2_4b16b0(void* p) {
    if (at(p, 0xb4) == 0) at(p, 0xb4) = 2;
    return p;
}
RE_HOOK(0x4b16b0, fieldb4_default2_4b16b0, "8b 44 24 04 8b 88 b4 00 00 00");

// FUNCTION: STTA 0x4b9f30
void* __cdecl field110_clear_4b9f30(void* p) {
    if (at(p, 0x110) != 0) at(p, 0x110) = 0;
    return p;
}
RE_HOOK(0x4b9f30, field110_clear_4b9f30, "8b 44 24 04 8b 88 10 01 00 00");

// FUNCTION: STTA 0x4f12e0
float* __cdecl globals_5b82b4_get(float* a, float* b) {
    *a = g_5b82b4;
    *b = g_5b82b0;
    return a;
}
RE_HOOK(0x4f12e0, globals_5b82b4_get, "d9 05 b4 82 5b 00 8b 44 24 04");

// Eintrag i der Sampletabelle (76 Byte je Eintrag), nullptr für i < 0.
// FUNCTION: STTA 0x4f4850
void* __cdecl sample_entry(int i) {
    return i < 0 ? nullptr : &re::global<uint8_t>(0x5cdd60 + i * 76);
}
RE_HOOK(0x4f4850, sample_entry, "8b 44 24 04 85 c0 7d 03");

// Renderer-Eintrag +0x104 mit dem aktuellen Display aufrufen.
// FUNCTION: STTA 0x5284e0
int __cdecl renderer_call_104() {
    uint8_t* t = renderer_table();
    return reinterpret_cast<int(__cdecl*)(void*)>(at<void*>(t, 0x104))(display_get());
}
RE_HOOK(0x5284e0, renderer_call_104, "56 e8 7a 9f ed ff 8b f0");

// Stapel mit 64-Byte-Einträgen, Zähler in +0x1900: Eintrag am Zähler liefern, Zähler senken.
// FUNCTION: STTA 0x53c8d0
void* __cdecl stack64_pop_53c8d0(void* p) {
    const int n = at(p, 0x1900)--;
    return static_cast<uint8_t*>(p) + n * 64;
}
RE_HOOK(0x53c8d0, stack64_pop_53c8d0, "8b 4c 24 04 8b 91 00 19 00 00");

// FUNCTION: STTA 0x53f0b0
void* __cdecl field8c_set_53f0b0(void* p, float f, int v) {
    at<float>(p, 0x8c) = f;
    at(p, 0x90) = v;
    return p;
}
RE_HOOK(0x53f0b0, field8c_set_53f0b0, "d9 44 24 08 8b 44 24 04 8b 4c 24 0c");

// +0x70 = f, +0x78 = 1 / f.
// FUNCTION: STTA 0x53f2c0
void* __cdecl field70_set_reciprocal_53f2c0(void* p, float f) {
    at<float>(p, 0x70) = f;
    at<float>(p, 0x78) = g_float_one / f;
    return p;
}
RE_HOOK(0x53f2c0, field70_set_reciprocal_53f2c0, "d9 44 24 08 8b 44 24 04 d9 58 70");

// strlen mit nullptr-Prüfung.
// FUNCTION: STTA 0x5454d0
int __cdecl strlen_or_0(const char* s) {
    return s ? static_cast<int>(std::strlen(s)) : 0;
}
RE_HOOK(0x5454d0, strlen_or_0, "8b 4c 24 04 33 c0 85 c9");

// Knoten aus seiner Liste lösen und freigeben.
// FUNCTION: STTA 0x404de0
int __cdecl node_delete_404de0(void* n) {
    if (!n) return 0;
    list_remove(n);
    return heap_free(n);
}
RE_HOOK(0x404de0, node_delete_404de0, "56 8b 74 24 08 85 f6 74 0f");

// FUNCTION: STTA 0x535cc0
int __cdecl node_delete_535cc0(void* n) {
    if (!n) return 0;
    list_remove_if_535c30(n);
    return heap_free(n);
}
RE_HOOK(0x535cc0, node_delete_535cc0, "56 8b 74 24 08 85 f6 74 0f");

// FUNCTION: STTA 0x413910
int __cdecl list_first_field8_413910(void* p) {
    return at(list_first(at<uint8_t*>(p, 0x26c) + 0x30), 8);
}
RE_HOOK(0x413910, list_first_field8_413910, "8b 44 24 04 8b 88 6c 02 00 00");

// FUNCTION: STTA 0x41fc40
int __cdecl field3c_in_10_14(void* p) {
    const uint32_t v = at<uint32_t>(p, 0x3c);
    return v >= 10 && v <= 14;
}
RE_HOOK(0x41fc40, field3c_in_10_14, "8b 44 24 04 8b 40 3c 83 f8 0a");

// FUNCTION: STTA 0x41fc60
int __cdecl field3c_in_10_12(void* p) {
    const uint32_t v = at<uint32_t>(p, 0x3c);
    return v >= 10 && v <= 12;
}
RE_HOOK(0x41fc60, field3c_in_10_12, "8b 44 24 04 8b 40 3c 83 f8 0a");

// FUNCTION: STTA 0x423720
int __cdecl field1c_not_10_1b(void* p) {
    const int v = at(p, 0x1c);
    return v != 0x10 && v != 0x1b;
}
RE_HOOK(0x423720, field1c_not_10_1b, "8b 44 24 04 8b 40 1c 83 f8 10");

// FUNCTION: STTA 0x4a7250
int __cdecl obj_5b7f08_field30() {
    uint8_t* x = obj_5b7f08_inner();
    return x ? at(x, 0x30) : 0;
}
RE_HOOK(0x4a7250, obj_5b7f08_field30, "e8 fb 8d 04 00 85 c0");

// FUNCTION: STTA 0x4ae180
void __cdecl obj_5b7f08_set3058(int v) {
    if (global_5b7f08_get()) at(obj_5b7f08_inner(), 0x3058) = v;
}
RE_HOOK(0x4ae180, obj_5b7f08_set3058, "e8 cb 1e 04 00 85 c0");

// FUNCTION: STTA 0x4ae1a0
void __cdecl obj_5b7f08_set305c(int v) {
    if (global_5b7f08_get()) at(obj_5b7f08_inner(), 0x305c) = v;
}
RE_HOOK(0x4ae1a0, obj_5b7f08_set305c, "e8 ab 1e 04 00 85 c0");

// FUNCTION: STTA 0x4ae430
void __cdecl obj_5b7f08_clear1d14() {
    if (global_5b7f08_get()) at(obj_5b7f08_inner(), 0x1d14) = 0;
}
RE_HOOK(0x4ae430, obj_5b7f08_clear1d14, "e8 1b 1c 04 00 85 c0");

// FUNCTION: STTA 0x4aeb50
void* __cdecl table_entry_4aeb50(void* p, int i) {
    return table_entry_4aeb(p, i, 0x282, 0xd6);
}
RE_HOOK(0x4aeb50, table_entry_4aeb50, "8b 44 24 08 8d 8c 40 82 02 00 00");

// FUNCTION: STTA 0x4aeb70
void* __cdecl table_entry_4aeb70(void* p, int i) {
    return table_entry_4aeb(p, i, 0x29d, 0xdf);
}
RE_HOOK(0x4aeb70, table_entry_4aeb70, "8b 44 24 08 8d 8c 40 9d 02 00 00");

// FUNCTION: STTA 0x4aeb90
void* __cdecl table_entry_4aeb90(void* p, int i) {
    return table_entry_4aeb(p, i, 0x324, 0x10c);
}
RE_HOOK(0x4aeb90, table_entry_4aeb90, "8b 44 24 08 8d 8c 40 24 03 00 00");

// FUNCTION: STTA 0x4aec60
void* __cdecl table_entry_4aec60(void* p, int i) {
    return table_entry_4aeb(p, i, 0x2d3, 0xf1);
}
RE_HOOK(0x4aec60, table_entry_4aec60, "8b 44 24 08 8d 8c 40 d3 02 00 00");

// FUNCTION: STTA 0x4aec80
void* __cdecl table_entry_4aec80(void* p, int i) {
    return table_entry_4aeb(p, i, 0x2b5, 0xe7);
}
RE_HOOK(0x4aec80, table_entry_4aec80, "8b 44 24 08 8d 8c 40 b5 02 00 00");

// FUNCTION: STTA 0x4febf0
int __cdecl table_5bb148_int(int i) {
    return i < 0x2b ? at(g_5bb148, 0xac + i * 4) : 0;
}
RE_HOOK(0x4febf0, table_5bb148_int, "8b 44 24 04 83 f8 2b 7d 0e");

// FUNCTION: STTA 0x4fec10
float __cdecl table_5bb148_float(int i) {
    return i < 0x2b ? at<float>(g_5bb148, i * 4) : g_volume_min;
}
RE_HOOK(0x4fec10, table_5bb148_float, "8b 44 24 04 83 f8 2b 7d 0a");

// Alten Wert von +0x58 des Objekts in 0x5b18f4 liefern und neu setzen.
// FUNCTION: STTA 0x402d50
int __cdecl obj_5b18f4_field58_exchange(int v) {
    void* g = g_5b18f4;
    const int old = at(g, 0x58);
    field58_exchange_5365d0(g, v);
    return old;
}
RE_HOOK(0x402d50, obj_5b18f4_field58_exchange, "8b 4c 24 04 a1 f4 18 5b 00");

// FUNCTION: STTA 0x439460
void* __cdecl list_next_slot_439460(void* p, void* n, int i) {
    return list_next(at<void*>(p, 8 + i * 4), n);
}
RE_HOOK(0x439460, list_next_slot_439460, "8b 44 24 08 8b 4c 24 0c 8b 54 24 04");

// frame_seconds_avg, nach oben begrenzt auf den Wert in 0x55c77c (NaN bleibt).
// FUNCTION: STTA 0x47bd30
float __cdecl frame_seconds_capped() {
    const float f = frame_seconds_avg();
    return f > g_55c77c ? g_55c77c : f;
}
RE_HOOK(0x47bd30, frame_seconds_capped, "e8 db 81 0b 00 d8 15 7c c7 55 00");

// FUNCTION: STTA 0x4a7070
int __cdecl field150_eq_4c_4a7070(void* a, void* b) {
    return at(b, 0x150) == at(a, 0x4c);
}
RE_HOOK(0x4a7070, field150_eq_4c_4a7070, "8b 44 24 08 8b 54 24 04 56");

// FUNCTION: STTA 0x4f2590
int __cdecl global_5b7e90_set77c(int v) {
    at(static_cast<uint8_t*>(global_5b7e90_addr()), 0x77c) = v;
    return at(static_cast<uint8_t*>(global_5b7e90_addr()), 0x77c);
}
RE_HOOK(0x4f2590, global_5b7e90_set77c, "e8 5b da ff ff 8b 4c 24 04");

// Byte i (0..255) der Tabelle in +0x280 setzen.
// FUNCTION: STTA 0x533570
void __cdecl byte_table280_set(void* p, int i, int b) {
    at<uint8_t*>(p, 0x280)[i & 0xff] = static_cast<uint8_t>(b);
}
RE_HOOK(0x533570, byte_table280_set, "8b 4c 24 04 8b 44 24 08 25 ff 00 00 00");
