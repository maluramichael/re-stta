// CRT-Funktionen der Exe aus 0x550000 bis 0x553fff (Welle 15, Paket w15_12), nachgebaut aus der Disassembly, Beleg
// ghidra/dump.py <adresse>. Enthalten: Puffer eines Datenstroms füllen, Lesen aus einem Deskriptor mit Textumwandlung,
// Zahl aus Text lesen (Ergebnisblock), temporärer Puffer für Standardausgabe und Fehlerausgabe.
// Nicht nachgebaut: 0x552315 (Fragment auf dem EBP und ST0 des Aufrufers), 0x552ebc (x87-Register-Konvention, ruft
// 0x552cb6), 0x553718/0x553957/0x553adc (Code-Seite und Locale-Init), 0x553b82 (Ausnahmefilter, SEH), 0x553d06/
// 0x553d5e/0x553e17 (Startcode: Kommandozeile, Umgebung, argv).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace {
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
auto* const crt_stream_alloc_buffer_5536d4 = re::orig<void* __cdecl(uint8_t*)>(0x5536d4);
auto* const crt_map_oserr_551da4 = re::orig<void __cdecl(unsigned)>(0x551da4);
auto* const crt_fn_556167 = re::orig<int __cdecl(unsigned)>(0x556167);
auto* const fn_5513ac = re::orig<int __cdecl(unsigned, int, int)>(0x5513ac);
auto* const fn_54ede6 = re::orig<int __cdecl(void*)>(0x54ede6);
auto* const fn_55768d = re::orig<unsigned __cdecl(void*, const char**, const char*, int, int, int, int)>(0x55768d);
auto* const fn_556e15 = re::orig<int __cdecl(void*, double*)>(0x556e15);

int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);
int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);
int& g_buffers_allocated_5cabb0 = re::global<int>(0x5cabb0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);
uint8_t*& g_fltin_result_5adbc8 = re::global<uint8_t*>(0x5adbc8);  // Zeiger auf den Ergebnisblock von 0x551e0b

// Tabelle der Dateideskriptoren: 64 Zeiger auf je 32 Einträge zu 8 Byte (Handle, Flags, Byte 5).
uintptr_t* const g_osfile_table = reinterpret_cast<uintptr_t*>(0x86b1e0);
uint8_t* const g_osfile_dummy_5ada58 = &re::global<uint8_t>(0x5ada58);  // Ersatzeintrag für Deskriptor -1
void** const g_temp_buffers_5caa70 = &re::global<void*>(0x5caa70);   // je ein 4-KB-Puffer für 0x5affd0 und 0x5afff0

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

uint8_t* osfile_entry(unsigned fh) {
    return reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fh) >> 5]) + (fh & 0x1f) * 8;
}
HANDLE entry_handle(uint8_t* e) { return *reinterpret_cast<HANDLE*>(e); }
}  // namespace

// Liest aus einem Deskriptor. Bei Textdeskriptoren (Flag 0x80) wird CR LF zu LF, 0x1a beendet das Lesen; ein CR am
// Pufferende holt ein Byte nach (Geräte: Byte in Eintrag+5 merken, Dateien: zurücksetzen per 0x5513ac).
// FUNCTION: STTA 0x551bae
int __cdecl crt_read_551bae(unsigned fh, char* buf, unsigned cnt) {
    if (fh >= g_osfile_count || (osfile_entry(fh)[4] & 1) == 0) {
        g_dos_error_5ca9b0 = 0;
        g_dos_error_5ca9ac = 9;
        return -1;
    }
    uint8_t flags = osfile_entry(fh)[4];
    int bytes = 0;
    char* p = buf;
    if (cnt == 0 || (flags & 2) != 0) return 0;
    if ((flags & 0x48) != 0 && static_cast<uint8_t>(osfile_entry(fh)[5]) != 0x0a) {
        --cnt;
        *buf = static_cast<char>(osfile_entry(fh)[5]);
        p = buf + 1;
        bytes = 1;
        osfile_entry(fh)[5] = 0x0a;
    }
    DWORD got = 0;
    if (!ReadFile(entry_handle(osfile_entry(fh)), p, cnt, &got, nullptr)) {
        const DWORD err = GetLastError();
        if (err == 5) {
            g_dos_error_5ca9ac = 9;
            g_dos_error_5ca9b0 = 5;
            return -1;
        }
        if (err == 0x6d) return 0;
        crt_map_oserr_551da4(err);
        return -1;
    }
    bytes += static_cast<int>(got);
    uint8_t* fl = osfile_entry(fh) + 4;
    uint8_t f = *fl;
    if ((f & 0x80) == 0) return bytes;
    if (got != 0 && *buf == '\n') {
        f |= 4;
    } else {
        f &= 0xfb;
    }
    *fl = f;

    char* src = buf;
    char* const end = buf + bytes;
    char* dst = buf;
    while (src < end) {
        const char c = *src;
        if (c == 0x1a) {
            uint8_t* fl2 = osfile_entry(fh) + 4;
            if ((*fl2 & 0x40) == 0) *fl2 |= 2;
            break;
        }
        if (c != '\r') {
            *dst++ = c;
            ++src;
            continue;
        }
        if (src < end - 1) {
            if (src[1] == '\n') {
                src += 2;
                *dst++ = '\n';
            } else {
                *dst++ = '\r';
                ++src;
            }
            continue;
        }
        // CR als letztes Byte: ein Byte nachlesen
        ++src;
        char peek;
        const BOOL ok = ReadFile(entry_handle(osfile_entry(fh)), &peek, 1, &got, nullptr);
        if ((!ok && GetLastError() != 0) || got == 0) {
            *dst++ = '\r';
        } else if ((osfile_entry(fh)[4] & 0x48) != 0) {
            if (peek == '\n') {
                *dst++ = '\n';
            } else {
                *dst++ = '\r';
                osfile_entry(fh)[5] = static_cast<uint8_t>(peek);
            }
        } else if (dst == buf && peek == '\n') {
            *dst++ = '\n';
        } else {
            fn_5513ac(fh, -1, 1);
            if (peek != '\n') *dst++ = '\r';
        }
    }
    return static_cast<int>(dst - buf);
}
RE_HOOK(0x551bae, crt_read_551bae, "55 8b ec 83 ec 0c 53 56");

// Füllt den Puffer eines Datenstroms (FILE-artig: +0 Zeiger, +4 Anzahl, +8 Basis, +0xc Flags, +0x10 Deskriptor,
// +0x18 Puffergröße) und liefert das erste Byte, -1 bei Ende oder Fehler (Flag 0x10 bzw. 0x20).
// FUNCTION: STTA 0x551ad5
int __cdecl crt_fill_buffer_551ad5(uint8_t* f) {
    int flags = at(f, 0xc);
    if ((flags & 0x83) == 0 || (flags & 0x40) != 0) return -1;
    if (flags & 2) {
        at(f, 0xc) = flags | 0x20;
        return -1;
    }
    flags |= 1;
    at(f, 0xc) = flags;
    if ((flags & 0x10c) == 0) {
        crt_stream_alloc_buffer_5536d4(f);
    } else {
        at(f, 0) = at(f, 8);
    }
    const int n = crt_read_551bae(static_cast<unsigned>(at(f, 0x10)), at<char*>(f, 8), static_cast<unsigned>(at(f, 0x18)));
    at(f, 4) = n;
    if (n == 0 || n == -1) {
        at(f, 0xc) |= (n != 0) ? 0x20 : 0x10;
        at(f, 4) = 0;
        return -1;
    }
    const int flags2 = at(f, 0xc);
    if ((flags2 & 0x82) == 0) {
        const int fh = at(f, 0x10);
        const uint8_t* e = (fh == -1) ? g_osfile_dummy_5ada58 : osfile_entry(static_cast<unsigned>(fh));
        if ((e[4] & 0x82) == 0x82) at(f, 0xc) = flags2 | 0x2000;
    }
    if (at(f, 0x18) == 0x200 && (at(f, 0xc) & 8) != 0 && (at(f, 0xc) & 0x400) == 0) at(f, 0x18) = 0x1000;
    at(f, 4) = n - 1;
    uint8_t* p = at<uint8_t*>(f, 0);
    const int c = *p;
    at<uint8_t*>(f, 0) = p + 1;
    return c;
}
RE_HOOK(0x551ad5, crt_fill_buffer_551ad5, "56 8b 74 24 08 8b 46 0c");

// Liest eine Zahl aus Text (0x55768d, 0x556e15) und füllt den Ergebnisblock (Zeiger in 0x5adbc8): +0 Flags (0x80,
// 0x100, 0x200), +4 Anzahl gelesener Zeichen, +0x10 double. Gibt den Blockzeiger zurück.
// FUNCTION: STTA 0x551e0b
uint8_t* __cdecl crt_fn_551e0b(const char* s) {
    uint8_t ld12[12];
    double value;
    const char* end;
    int result_flags = 0;
    const unsigned flags = fn_55768d(ld12, &end, s, 0, 0, 0, 0);
    if (flags & 4) {
        result_flags = 0x200;
        reinterpret_cast<uint32_t*>(&value)[0] = 0;
        reinterpret_cast<uint32_t*>(&value)[1] = 0;
    } else {
        const int r = fn_556e15(ld12, &value);
        if ((flags & 2) != 0 || r == 1) result_flags = 0x80;
        if ((flags & 1) != 0 || r == 2) result_flags |= 0x100;
    }
    uint8_t* block = g_fltin_result_5adbc8;
    at(block, 0) = result_flags;
    at(block, 4) = static_cast<int>(end - s);
    double* src = &value;
    uint8_t* dst = g_fltin_result_5adbc8 + 0x10;
    __asm {
        mov eax, src
        fld qword ptr [eax]
        mov eax, dst
        fstp qword ptr [eax]
    }
    return g_fltin_result_5adbc8;
}
RE_HOOK(0x551e0b, crt_fn_551e0b, "55 8b ec 83 ec 18 53 56");

// Gibt den Datenströmen 0x5affd0 und 0x5afff0 einen temporären 4-KB-Puffer (0x5caa70), wenn ihr Deskriptor laut
// 0x556167 zutrifft und sie noch keinen Puffer haben (Flags 0x10c). Ohne Speicher: 2-Byte-Puffer im Strom selbst.
// FUNCTION: STTA 0x55348a
int __cdecl crt_set_temp_buffer_55348a(uint8_t* f) {
    if (crt_fn_556167(static_cast<unsigned>(at(f, 0x10))) == 0) return 0;
    int index;
    if (f == &re::global<uint8_t>(0x5affd0)) {
        index = 0;
    } else if (f == &re::global<uint8_t>(0x5afff0)) {
        index = 1;
    } else {
        return 0;
    }
    ++g_buffers_allocated_5cabb0;
    if (at<uint16_t>(f, 0xc) & 0x10c) return 0;
    void** slot = &g_temp_buffers_5caa70[index];
    if (*slot == nullptr) {
        *slot = crt_malloc(0x1000);
        if (*slot == nullptr) {
            at<uint8_t*>(f, 8) = f + 0x14;
            at<uint8_t*>(f, 0) = f + 0x14;
            at(f, 0x18) = 2;
            at(f, 4) = 2;
            at<uint16_t>(f, 0xc) |= 0x1102;
            return 1;
        }
    }
    uint8_t* buf = static_cast<uint8_t*>(*slot);
    at(f, 0x18) = 0x1000;
    at<uint8_t*>(f, 8) = buf;
    at<uint8_t*>(f, 0) = buf;
    at(f, 4) = 0x1000;
    at<uint16_t>(f, 0xc) |= 0x1102;
    return 1;
}
RE_HOOK(0x55348a, crt_set_temp_buffer_55348a, "56 8b 74 24 08 ff 76 10");

// Gegenstück zu 0x55348a: leert den Strom (0x54ede6), wenn er einen temporären Puffer hat (Bit 0x10 in Byte +0xd), und
// entfernt den Puffer, wenn flag ungleich 0 ist.
// FUNCTION: STTA 0x553517
int __cdecl crt_release_temp_buffer_553517(int flag, uint8_t* f) {
    if (flag != 0) {
        if ((at<uint8_t>(f, 0xd) & 0x10) == 0) return 0;  // Original: EAX unverändert
        const int r = fn_54ede6(f);
        at<uint8_t>(f, 0xd) &= 0xee;
        at(f, 0x18) = 0;
        at(f, 0) = 0;
        at(f, 8) = 0;
        return r;
    }
    if (at<uint8_t>(f, 0xd) & 0x10) return fn_54ede6(f);
    return reinterpret_cast<int>(f);
}
RE_HOOK(0x553517, crt_release_temp_buffer_553517, "83 7c 24 04 00 56 74 22");
