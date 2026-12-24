// CRT-Funktionen der D3D.dll aus 0x1001ae4a bis 0x1001d1a0, nachgebaut aus der Disassembly, Beleg ghidra/dump.py
// <adresse> --modul D3D. Enthalten: scanf-Kern mit Hilfen, strlen, strchr, strcpy, memmove, Doppelbyte-Hilfen
// (mbsdec, strncpy), isctype, Fehlerabbildung, x87-Hilfen der Mathe-Intrinsics (Fehlerbehandlung, pow-Sonderfälle),
// read, close, ftell, Datenstrom öffnen und anlegen, Puffer freigeben.
// Nicht nachgebaut: 0x1001ba94, 0x1001bc2d, 0x1001bc77, 0x1001bcaa, 0x1001bcd3, 0x1001be58 (Doppelbyte-Tabellen,
// nur aus _CRT_INIT 0x1001850b beim Laden), 0x1001bf65, 0x1001bfa3, 0x1001bfb2 (Start- und Exit-Code),
// 0x1001c1ce (springt nach 0x1001c180 vor den eigenen Anfang, arbeitet im Rahmen des Aufrufers), 0x1001c378
// (0x1001c382 springt nach 0x1001c37a mitten in die 5 Bytes, die der Hook überschreibt).
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../hook.h"

namespace {

template <class T = uint32_t>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// Originalfunktionen der DLL-CRT außerhalb dieser Datei (Namen wie die Nachbauten in src/d3d).
auto crt_filbuf_10017f8d() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x10017f8d);
}  // Puffer nachfüllen (filbuf)
auto crt_isspace_1001808e() {
    return d3d::orig<int __cdecl(int)>(0x1001808e);
}  // isspace
auto fn_10018a43() {
    return d3d::orig<int __cdecl(void*)>(0x10018a43);
}  // free
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}
auto crt_strncpy_100179f0() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x100179f0);
}
auto crt_lseek_1001a912() {
    return d3d::orig<LONG __cdecl(int, LONG, int)>(0x1001a912);
}
auto crt_free_osfhnd_1001ea60() {
    return d3d::orig<int __cdecl(int)>(0x1001ea60);
}
auto crt_get_osfhandle_1001eada() {
    return d3d::orig<intptr_t __cdecl(unsigned)>(0x1001eada);
}
auto crt_ungetc_1001ec9f() {
    return d3d::orig<int __cdecl(int, void*)>(0x1001ec9f);
}
// Zeichenklassen über das Gebietsschema: (Art, Text, Länge, Ziel mit Länge Wörtern, Codepage, lcid, Fehlerflag)
auto crt_getstringtype_1001ef5c() {
    return d3d::orig<int __cdecl(int, const uint8_t*, int, uint16_t*, int, int, int)>(0x1001ef5c);
}
// Datei öffnen: (Name, Open-Flags, Freigabemodus, Rechte), Rückgabe Deskriptor oder < 0
auto fn_100200f3() {
    return d3d::orig<int __cdecl(const char*, int, int, int)>(0x100200f3);
}

// Zustand der DLL-CRT
int& g_errno_100cab64() {
    return d3d::global<int>(0x100cab64);
}
DWORD& g_doserrno_100cab68() {
    return d3d::global<DWORD>(0x100cab68);
}
int& g_buffers_allocated_100cab5c() {
    return d3d::global<int>(0x100cab5c);
}  // wird beim Öffnen eines Stroms erhöht
int& g_commode_100cad50() {
    return d3d::global<int>(0x100cad50);
}  // Vorgabe der Stromflags (commit-Modus)
int& g_mb_cur_max_1002b14c() {
    return d3d::global<int>(0x1002b14c);
}
uint8_t*& g_lead_table_1002af40() {
    return d3d::global<uint8_t*>(0x1002af40);
}  // 2 Byte je Zeichen, Index -1 gültig
int& g_mb_codepage_flag_100d242c() {
    return d3d::global<int>(0x100d242c);
}  // ungleich 0: Doppelbyte-Zeichensatz
// Doppelbyte-Klassen, Index Zeichen + 1, Bit 4 = Führungsbyte
uint8_t* g_mbctype_100d2540() {
    return &d3d::global<uint8_t>(0x100d2540);
}
bool is_lead_byte(uint8_t c) {
    return (g_mbctype_100d2540()[c + 1] & 4) != 0;
}

// Fehlerabbildung: 8-Byte-Einträge (Windows-Code, C-Fehler) von 0x1002ad38 bis 0x1002aea0.
uint32_t* g_errtab_1002ad38() {
    return &d3d::global<uint32_t>(0x1002ad38);
}
uint32_t* g_errtab_end_1002aea0() {
    return &d3d::global<uint32_t>(0x1002aea0);
}

// Handle-Tabelle: 32 Einträge zu 8 Byte je Block (+0 Win32-Handle, +4 Flags, +5 vorausgelesenes Zeichen),
// Blockzeiger ab 0x100d3680, Anzahl der Deskriptoren in 0x100d3780.
uint8_t** g_osfile_blocks_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}
uint32_t& g_osfile_count_100d3780() {
    return d3d::global<uint32_t>(0x100d3780);
}
uint8_t* osfile_entry(unsigned fh) {
    return g_osfile_blocks_100d3680()[static_cast<int>(fh) >> 5] + (fh & 0x1f) * 8;
}

// Stromtabelle: Zeiger auf FILE-Blöcke zu 0x20 Byte, Anzahl in 0x100d3660.
uint8_t**& g_piob_100d2648() {
    return d3d::global<uint8_t**>(0x100d2648);
}
int& g_nstream_100d3660() {
    return d3d::global<int>(0x100d3660);
}

// Zellen für die naked-Rümpfe: jeder Zugriff des Originals auf eine absolute Adresse X der DLL geht über va_X =
// X + delta (fill_cells_dc2 vor dem Setzen der Hooks). Speicheroperanden als push r / mov r, va_X / Befehl mit
// [r] / pop r (r im Befehl unbenutzt; lädt mov ein 32-Bit-Register, direkt über dieses Register), push [X] über
// einen vorab reservierten Stapelplatz, Adressen als Direktwert als mov reg, [va_X], Aufrufe als call [va_X],
// Sprung in fremden Code als jmp [va_X]. mov/push/pop ändern weder Flags noch x87. Alle übrigen Befehle sind
// bytegleich mit dem Original (geprüft per dumpbin gegen die DLL).
uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

}  // namespace

int __cdecl crt_isctype_1001c9c7(int c, int mask);

// scanf-Hilfe: Hexziffer vorbereiten, Nicht-Dezimalziffern werden groß geschrieben und um 7 verschoben.
// FUNCTION: D3D 0x1001b86f
int __cdecl crt_hexdigit_1001b86f(int c) {
    int digit;
    if (g_mb_cur_max_1002b14c() > 1) {
        digit = crt_isctype_1001c9c7(c, 4);
    } else {
        digit = g_lead_table_1002af40()[c * 2] & 4;
    }
    if (digit == 0) c = (c & ~0x20) - 7;
    return c;
}
D3D_HOOK(0x1001b86f, crt_hexdigit_1001b86f, "83 3d 4c b1 02 10 01");

// getc: Zeichen aus dem Puffer (FILE: +0 Zeiger, +4 Restzahl), bei leerem Puffer über 0x10017f8d nachfüllen.
// FUNCTION: D3D 0x1001b8a6
int __cdecl crt_getc_1001b8a6(uint8_t* f) {
    if (--at<int>(f, 4) >= 0) {
        uint8_t* p = at<uint8_t*>(f, 0);
        const int c = *p;
        at<uint8_t*>(f, 0) = p + 1;
        return c;
    }
    return crt_filbuf_10017f8d()(f);
}
D3D_HOOK(0x1001b8a6, crt_getc_1001b8a6, "8b 54 24 04 ff 4a 04");

// scanf-Hilfe: ungetc außer bei -1. Bei -1 lässt das Original EAX unverändert, hier kommt -1 zurück.
// FUNCTION: D3D 0x1001b8c0
int __cdecl crt_ungetc_if_1001b8c0(int c, void* f) {
    if (c != -1) return crt_ungetc_1001ec9f()(c, f);
    return c;
}
D3D_HOOK(0x1001b8c0, crt_ungetc_if_1001b8c0, "83 7c 24 04 ff 74 0f");

// scanf-Hilfe: Zeichen lesen (Zähler je Zeichen erhöhen), solange 0x1001808e sie als Leerraum meldet.
// FUNCTION: D3D 0x1001b8d7
int __cdecl crt_skip_space_1001b8d7(int* count, uint8_t* f) {
    int c;
    do {
        ++*count;
        c = crt_getc_1001b8a6(f);
    } while (crt_isspace_1001808e()(c) != 0);
    return c;
}
D3D_HOOK(0x1001b8d7, crt_skip_space_1001b8d7, "56 8b 74 24 08 57");

// strlen: Anzahl der Zeichen bis zur ersten 0.
// FUNCTION: D3D 0x1001b900
size_t __cdecl crt_strlen_1001b900(const char* s) {
    const char* p = s;
    while (*p != 0) ++p;
    return static_cast<size_t>(p - s);
}
D3D_HOOK(0x1001b900, crt_strlen_1001b900, "8b 4c 24 04 f7 c1 03 00 00 00");

// strchr: Zeichen als Byte verglichen, die abschließende 0 zählt als Zeichen.
// FUNCTION: D3D 0x1001b990
char* __cdecl crt_strchr_1001b990(const char* s, int c) {
    const char ch = static_cast<char>(c);
    for (;; ++s) {
        if (*s == ch) return const_cast<char*>(s);
        if (*s == '\0') return nullptr;
    }
}
D3D_HOOK(0x1001b990, crt_strchr_1001b990, "33 c0 8a 44 24 08");

// Zeiger auf das Zeichen vor cur (Doppelbyte-Zeichen zählen als eins): 0, wenn cur nicht hinter start liegt. Ohne
// Doppelbyte-Zeichensatz cur - 1. Sonst zählt die Länge der Folge von Führungsbytes vor cur, ob cur - 1 oder cur - 2.
// FUNCTION: D3D 0x1001ba4c
const uint8_t* __cdecl crt_mbsdec_1001ba4c(const uint8_t* start, const uint8_t* cur) {
    if (u32(start) >= u32(cur)) return nullptr;
    if (g_mb_codepage_flag_100d242c() == 0) return cur - 1;
    const uint8_t* p = cur - 1;
    if (is_lead_byte(*p)) return cur - 2;
    do {
        --p;
    } while (u32(start) <= u32(p) && is_lead_byte(*p));
    return cur - (static_cast<uint32_t>(cur - p) & 1) - 1;
}
D3D_HOOK(0x1001ba4c, crt_mbsdec_1001ba4c, "8b 44 24 08 39 44 24 04");

// strncpy mit Doppelbyte-Zeichen: Führungs- und Folgebyte werden zusammen kopiert, ein abgeschnittenes Zeichen wird
// durch 0 ersetzt, der Rest mit 0 aufgefüllt. Ohne Doppelbyte-Zeichensatz strncpy 0x100179f0. Gibt dest zurück.
// FUNCTION: D3D 0x1001be74
char* __cdecl crt_mbs_strncpy_1001be74(char* dest, const char* src, unsigned count) {
    if (g_mb_codepage_flag_100d242c() == 0) return crt_strncpy_100179f0()(dest, src, count);

    char* d = dest;
    unsigned left = count;
    if (left != 0) {
        for (;;) {
            const uint8_t c = static_cast<uint8_t>(*src);
            --left;
            *d = static_cast<char>(c);
            if (is_lead_byte(c)) {
                ++d;
                ++src;
                if (left == 0) {
                    d[-1] = 0;
                    break;
                }
                const char trail = *src;
                --left;
                *d = trail;
                ++d;
                ++src;
                if (trail == 0) {
                    d[-2] = 0;
                    break;
                }
            } else {
                ++d;
                ++src;
                if (c == 0) break;
            }
            if (left == 0) break;
        }
    }
    for (; left != 0; --left) *d++ = 0;
    return dest;
}
D3D_HOOK(0x1001be74, crt_mbs_strncpy_1001be74, "55 8b ec 83 3d 2c 24 0d 10 00");

// Windows-Fehlercode nach doserrno und auf den C-Fehler (errno) abbilden: Tabelle bei 0x1002ad38, sonst Bereiche
// 0x13..0x24 -> 0xd, 0xbc..0xca -> 8, Rest 0x16. Die Rückgabe des Originals ist undefiniert.
// FUNCTION: D3D 0x1001befe
void __cdecl crt_map_oserr_1001befe(DWORD code) {
    g_doserrno_100cab68() = code;
    const uint32_t* tab = g_errtab_1002ad38();
    int index = 0;
    for (const uint32_t* e = tab; e < g_errtab_end_1002aea0(); e += 2, ++index) {
        if (code == *e) {
            g_errno_100cab64() = static_cast<int>(tab[index * 2 + 1]);
            return;
        }
    }
    if (code >= 0x13 && code <= 0x24) {
        g_errno_100cab64() = 0xd;
        return;
    }
    if (code < 0xbc) {
        g_errno_100cab64() = 0x16;
        return;
    }
    g_errno_100cab64() = code <= 0xca ? 8 : 0x16;
}
D3D_HOOK(0x1001befe, crt_map_oserr_1001befe, "8b 4c 24 04 33 d2");

// read: bis cnt Byte vom Deskriptor. Vorausgelesenes Zeichen (+5) zuerst; Textmodus (Flag 0x80): CR LF -> LF,
// 0x1a beendet (Flag 2 = Dateiende, außer bei Geräten 0x40), CR am Pufferende per Nachlesen eines Bytes klären.
// Fehler: errno 9 (ungültig, Zugriff verweigert), 0 bei gebrochener Pipe (0x6d), sonst Abbildung über 0x1001befe.
// FUNCTION: D3D 0x1001c7d1
int __cdecl crt_read_1001c7d1(unsigned fh, char* buf, unsigned cnt) {
    if (fh >= g_osfile_count_100d3780() || (osfile_entry(fh)[4] & 1) == 0) {
        g_doserrno_100cab68() = 0;
        g_errno_100cab64() = 9;
        return -1;
    }
    const uint8_t flags = osfile_entry(fh)[4];
    int bytesread = 0;
    char* p = buf;
    if (cnt == 0 || (flags & 2) != 0) return 0;
    if ((flags & 0x48) != 0 && static_cast<char>(osfile_entry(fh)[5]) != '\n') {
        --cnt;
        *buf = static_cast<char>(osfile_entry(fh)[5]);
        p = buf + 1;
        bytesread = 1;
        osfile_entry(fh)[5] = '\n';
    }
    DWORD os_read;
    HANDLE h = reinterpret_cast<HANDLE>(at<intptr_t>(osfile_entry(fh), 0));
    if (!ReadFile(h, p, cnt, &os_read, nullptr)) {
        const DWORD err = GetLastError();
        if (err == 5) {
            g_errno_100cab64() = 9;
            g_doserrno_100cab68() = 5;
            return -1;
        }
        if (err == 0x6d) return 0;
        crt_map_oserr_1001befe(err);
        return -1;
    }
    bytesread += static_cast<int>(os_read);
    uint8_t& fl = osfile_entry(fh)[4];
    if ((fl & 0x80) == 0) return bytesread;
    if (os_read != 0 && *buf == '\n') {
        fl = static_cast<uint8_t>(fl | 4);
    } else {
        fl = static_cast<uint8_t>(fl & ~4);
    }

    char* q = buf;
    char* const end = buf + bytesread;
    char* d = buf;
    while (u32(q) < u32(end)) {
        const char c = *q;
        if (c == 0x1a) {
            uint8_t& f2 = osfile_entry(fh)[4];
            if ((f2 & 0x40) == 0) f2 = static_cast<uint8_t>(f2 | 2);
            break;
        }
        if (c != '\r') {
            *d++ = c;
            ++q;
            continue;
        }
        if (u32(q) < u32(end - 1)) {
            if (q[1] == '\n') {
                q += 2;
                *d++ = '\n';
            } else {
                *d++ = '\r';
                ++q;
            }
            continue;
        }
        ++q;
        char peek;
        const HANDLE h2 = reinterpret_cast<HANDLE>(at<intptr_t>(osfile_entry(fh), 0));
        if ((!ReadFile(h2, &peek, 1, &os_read, nullptr) && GetLastError() != 0) || os_read == 0) {
            *d++ = '\r';
            continue;
        }
        if ((osfile_entry(fh)[4] & 0x48) != 0) {
            if (peek == '\n') {
                *d++ = '\n';
            } else {
                *d++ = '\r';
                osfile_entry(fh)[5] = static_cast<uint8_t>(peek);
            }
            continue;
        }
        if (d == buf && peek == '\n') {
            *d++ = '\n';
            continue;
        }
        crt_lseek_1001a912()(static_cast<int>(fh), -1, 1);
        if (peek != '\n') *d++ = '\r';
    }
    return static_cast<int>(d - buf);
}
D3D_HOOK(0x1001c7d1, crt_read_1001c7d1, "55 8b ec 83 ec 0c");

// isctype: Zeichen -1..255 über die Worttabelle (Zeiger 0x1002af40), sonst ein- oder zweibytig über
// 0x1001ef5c. Das Original lässt dessen Ergebnis über die obere Hälfte des Zeichenarguments schreiben; bei zwei
// Byte landet das zweite Wort über der unteren Hälfte von mask, die danach zum Ausmaskieren dient. Nachgebildet.
// FUNCTION: D3D 0x1001c9c7
int __cdecl crt_isctype_1001c9c7(int c, int mask) {
    if (static_cast<unsigned>(c + 1) <= 0x100) {
        return *reinterpret_cast<const uint16_t*>(g_lead_table_1002af40() + c * 2) & mask;
    }
    const uint8_t hi = static_cast<uint8_t>(c >> 8);
    uint8_t buf[4] = {};
    int n;
    if (g_lead_table_1002af40()[hi * 2 + 1] & 0x80) {
        buf[0] = hi;
        buf[1] = static_cast<uint8_t>(c);
        buf[2] = 0;
        n = 2;
    } else {
        buf[0] = static_cast<uint8_t>(c);
        buf[1] = 0;
        n = 1;
    }
    uint16_t slot[3] = {static_cast<uint16_t>(static_cast<uint32_t>(c) >> 16), static_cast<uint16_t>(mask),
                        static_cast<uint16_t>(static_cast<uint32_t>(mask) >> 16)};
    if (crt_getstringtype_1001ef5c()(1, buf, n, slot, 0, 0, 1) == 0) return 0;
    return slot[0] & static_cast<int>(slot[1] | static_cast<uint32_t>(slot[2]) << 16);
}
D3D_HOOK(0x1001c9c7, crt_isctype_1001c9c7, "55 8b ec 51 8b 45 08");

// memmove: bei überlappendem Ziel hinter der Quelle rückwärts, sonst vorwärts. Gibt dest zurück.
// FUNCTION: D3D 0x1001ca40
void* __cdecl crt_memmove_1001ca40(void* dest, const void* src, size_t count) {
    uint8_t* d = static_cast<uint8_t*>(dest);
    const uint8_t* s = static_cast<const uint8_t*>(src);
    if (u32(d) <= u32(s) || u32(d) >= u32(s) + count) {
        for (size_t i = 0; i < count; ++i) d[i] = s[i];
    } else {
        for (size_t i = count; i != 0; --i) d[i - 1] = s[i - 1];
    }
    return dest;
}
D3D_HOOK(0x1001ca40, crt_memmove_1001ca40, "55 8b ec 57 56 8b 75 0c");

// ftell: Dateiposition über lseek 0x1001a912 minus der gepufferten Restzahl. Im Textmodus zählt jedes LF im Puffer
// doppelt (CR LF auf der Platte); beim Lesen wird die Länge des zuletzt gelesenen Blocks abgezogen.
// FILE: +0 Zeiger, +4 Restzahl, +8 Puffer, +0xc Flags, +0x10 Deskriptor, +0x18 Puffergröße.
// FUNCTION: D3D 0x1001cd75
int __cdecl crt_ftell_1001cd75(uint8_t* f) {
    const int fh = at<int>(f, 0x10);
    if (at<int>(f, 4) < 0) at<int>(f, 4) = 0;
    LONG pos = crt_lseek_1001a912()(fh, 0, 1);
    if (pos < 0) return -1;
    const uint32_t flag = at<uint32_t>(f, 0xc);
    if ((flag & 0x108) == 0) return pos - at<int>(f, 4);
    char* const ptr = at<char*>(f, 0);
    char* const base = at<char*>(f, 8);
    int offset = static_cast<int>(ptr - base);
    if ((flag & 3) != 0) {
        if (osfile_entry(static_cast<unsigned>(fh))[4] & 0x80) {
            for (char* p = base; u32(p) < u32(ptr); ++p) {
                if (*p == '\n') ++offset;
            }
        }
    } else if ((flag & 0x80) == 0) {
        g_errno_100cab64() = 0x16;
        return -1;
    }
    if (pos == 0) return offset;
    if ((at<uint8_t>(f, 0xc) & 1) == 0) return offset + pos;
    const int cnt = at<int>(f, 4);
    if (cnt == 0) return 0 + pos;
    uint32_t rdcnt = static_cast<uint32_t>(ptr - base) + static_cast<uint32_t>(cnt);
    if (osfile_entry(static_cast<unsigned>(fh))[4] & 0x80) {
        if (crt_lseek_1001a912()(fh, 0, 2) == pos) {
            char* p = at<char*>(f, 8);
            char* const stop = p + rdcnt;
            for (; u32(p) < u32(stop); ++p) {
                if (*p == '\n') ++rdcnt;
            }
            if (at<uint8_t>(f, 0xd) & 0x20) ++rdcnt;
        } else {
            crt_lseek_1001a912()(fh, pos, 0);
            const uint32_t fl = at<uint32_t>(f, 0xc);
            uint32_t n = 0x200;
            if (rdcnt > 0x200 || (fl & 8) == 0 || (fl & 0x400) != 0) n = at<uint32_t>(f, 0x18);
            rdcnt = n;
            if (osfile_entry(static_cast<unsigned>(fh))[4] & 4) ++rdcnt;
        }
    }
    pos -= static_cast<LONG>(rdcnt);
    return offset + pos;
}
D3D_HOOK(0x1001cd75, crt_ftell_1001cd75, "55 8b ec 83 ec 0c");

// close: Win32-Handle schließen (nicht, wenn Deskriptor 1 und 2 dasselbe Handle haben), Tabelleneintrag über
// 0x1001ea60 freigeben, Flags löschen. Fehler: errno 9 bei ungültigem Deskriptor, sonst Abbildung über 0x1001befe.
// FUNCTION: D3D 0x1001cecd
int __cdecl crt_close_1001cecd(unsigned fh) {
    if (fh >= g_osfile_count_100d3780() || (osfile_entry(fh)[4] & 1) == 0) {
        g_doserrno_100cab68() = 0;
        g_errno_100cab64() = 9;
        return -1;
    }
    DWORD err = 0;
    if (crt_get_osfhandle_1001eada()(fh) != -1) {
        bool skip = false;
        if (fh == 1 || fh == 2) {
            const intptr_t h2 = crt_get_osfhandle_1001eada()(2);
            skip = crt_get_osfhandle_1001eada()(1) == h2;
        }
        if (!skip) {
            const HANDLE h = reinterpret_cast<HANDLE>(crt_get_osfhandle_1001eada()(fh));
            if (!CloseHandle(h)) err = GetLastError();
        }
    }
    crt_free_osfhnd_1001ea60()(static_cast<int>(fh));
    osfile_entry(fh)[4] = 0;
    if (err != 0) {
        crt_map_oserr_1001befe(err);
        return -1;
    }
    return 0;
}
D3D_HOOK(0x1001cecd, crt_close_1001cecd, "53 55 56 57 8b 7c 24 14");

// Puffer eines Stroms freigeben, wenn er offen ist (Flags 0x83) und einen eigenen Puffer hat (0x8); Flags 0x8 und
// 0x400 löschen, Zeiger und Zähler auf 0. EAX bleibt sonst das Flagwort.
// FUNCTION: D3D 0x1001cf80
int __cdecl crt_freebuf_1001cf80(uint8_t* f) {
    const int flag = at<int>(f, 0xc);
    if ((flag & 0x83) == 0 || (flag & 8) == 0) return flag;
    fn_10018a43()(at<void*>(f, 8));
    at<uint16_t>(f, 0xc) &= 0xfbf7;
    at<void*>(f, 0) = nullptr;
    at<void*>(f, 8) = nullptr;
    at<int>(f, 4) = 0;
    return 0;
}
D3D_HOOK(0x1001cf80, crt_freebuf_1001cf80, "56 8b 74 24 08 8b 46 0c");

// Strom öffnen: Modus "r"/"w"/"a" mit den Zusätzen + t b c n S R T D in Open-Flags und Stromflags übersetzen
// (ungültiger oder doppelter Zusatz beendet die Auswertung), Datei über 0x100200f3 öffnen, FILE-Block füllen.
// Gibt stream oder 0 zurück.
// FUNCTION: D3D 0x1001cfab
uint8_t* __cdecl crt_openfile_1001cfab(const char* name, const char* mode, int shflag, uint8_t* stream) {
    uint32_t sflag = static_cast<uint32_t>(g_commode_100cad50());
    uint32_t oflag;
    bool seen_cn = false;
    bool seen_rs = false;
    switch (*mode) {
        case 'a':
            oflag = 0x109;
            sflag |= 2;
            break;
        case 'r':
            oflag = 0;
            sflag |= 1;
            break;
        case 'w':
            oflag = 0x301;
            sflag |= 2;
            break;
        default:
            return nullptr;
    }
    bool valid = true;
    for (;;) {
        const signed char c = static_cast<signed char>(*++mode);
        if (c == 0 || !valid) break;
        switch (c) {
            case 'T':
                if (oflag & 0x1000)
                    valid = false;
                else
                    oflag |= 0x1000;
                break;
            case '+':
                if (oflag & 2) {
                    valid = false;
                } else {
                    oflag = (oflag & ~1u) | 2;
                    sflag = (sflag & ~3u) | 0x80;
                }
                break;
            case 'D':
                if (oflag & 0x40)
                    valid = false;
                else
                    oflag |= 0x40;
                break;
            case 'R':
                if (seen_rs) {
                    valid = false;
                } else {
                    seen_rs = true;
                    oflag |= 0x10;
                }
                break;
            case 'S':
                if (seen_rs) {
                    valid = false;
                } else {
                    seen_rs = true;
                    oflag |= 0x20;
                }
                break;
            case 'b':
                if (oflag & 0xc000)
                    valid = false;
                else
                    oflag |= 0x8000;
                break;
            case 'c':
                if (seen_cn) {
                    valid = false;
                } else {
                    seen_cn = true;
                    sflag |= 0x4000;
                }
                break;
            case 'n':
                if (seen_cn) {
                    valid = false;
                } else {
                    seen_cn = true;
                    sflag &= ~0x4000u;
                }
                break;
            case 't':
                if (oflag & 0xc000)
                    valid = false;
                else
                    oflag |= 0x4000;
                break;
            default:
                valid = false;
                break;
        }
    }
    const int fh = fn_100200f3()(name, static_cast<int>(oflag), shflag, 0x1a4);
    if (fh < 0) return nullptr;
    ++g_buffers_allocated_100cab5c();
    at<uint32_t>(stream, 0xc) = sflag;
    at<uint32_t>(stream, 4) = 0;
    at<uint32_t>(stream, 0) = 0;
    at<uint32_t>(stream, 8) = 0;
    at<uint32_t>(stream, 0x1c) = 0;
    at<int>(stream, 0x10) = fh;
    return stream;
}
D3D_HOOK(0x1001cfab, crt_openfile_1001cfab, "55 8b ec 51 51 53");

// Freien FILE-Block suchen: erster leerer Tabellenplatz (dann 0x20 Byte per malloc) oder erster Block ohne die
// Flags 0x83; Felder zurücksetzen (Deskriptor -1). 0, wenn keiner frei ist oder malloc scheitert.
// FUNCTION: D3D 0x1001d11b
uint8_t* __cdecl crt_getstream_1001d11b() {
    const int n = g_nstream_100d3660();
    if (n <= 0) return nullptr;
    uint8_t** const tab = g_piob_100d2648();
    uint8_t* s = nullptr;
    int i = 0;
    for (;; ++i) {
        if (i >= n) return nullptr;
        if (tab[i] == nullptr) {
            g_piob_100d2648()[i] = static_cast<uint8_t*>(crt_malloc_10018991()(0x20));
            s = g_piob_100d2648()[i];
            if (s == nullptr) return nullptr;
            break;
        }
        if ((at<uint8_t>(tab[i], 0xc) & 0x83) == 0) {
            s = tab[i];
            break;
        }
    }
    if (s == nullptr) return nullptr;
    at<int>(s, 0x10) = -1;
    at<uint32_t>(s, 4) = 0;
    at<uint32_t>(s, 0xc) = 0;
    at<uint32_t>(s, 8) = 0;
    at<uint32_t>(s, 0) = 0;
    at<uint32_t>(s, 0x1c) = 0;
    return s;
}
D3D_HOOK(0x1001d11b, crt_getstream_1001d11b, "8b 15 60 36 0d 10");

// strcpy (das Original springt nach 2 Befehlen in den Kopierteil von strcat 0x1001d1b0). Gibt dst zurück.
// FUNCTION: D3D 0x1001d1a0
char* __cdecl crt_strcpy_1001d1a0(char* dst, const char* src) {
    char* d = dst;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}
D3D_HOOK(0x1001d1a0, crt_strcpy_1001d1a0, "57 8b 7c 24 08 eb 6a");
