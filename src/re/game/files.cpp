// Datei-Helfer der Exe: Länge, Prüfsumme anhängen und prüfen, Existenz, Beförderungstabelle.
// Beleg: ghidra/dump.py 0x403410 0x403450 0x403470 0x403550 0x4037f0 0x4aff40, Beschreibung in docs/formate.md.
// FILE* stammen aus der CRT der Exe, darum laufen alle Dateizugriffe über deren Funktionen.
#include "re.h"

#include <cstdint>

#include "checksum.h"

namespace {
void*& g_main_heap = re::global<void*>(0x869d3c);
float (&g_promote_table)[9][7] = re::global<float[9][7]>(0x5b7a00);  // Zeile 0 bleibt 0, Zeilen 1..8 aus der Datei

auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_ftell = re::orig<long __cdecl(void*)>(0x54d975);
auto* const crt_fseek = re::orig<int __cdecl(void*, long, int)>(0x54d8e9);
auto* const crt_fread = re::orig<size_t __cdecl(void*, size_t, size_t, void*)>(0x54dbd7);
auto* const crt_fwrite = re::orig<size_t __cdecl(const void*, size_t, size_t, void*)>(0x54dacd);
auto* const crt_fscanf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e84a);
auto* const crt_chmod = re::orig<int __cdecl(const char*, int)>(0x54dcbf);
}  // namespace

// FUNCTION: STTA 0x403410
long __cdecl file_length(void* f) {
    long pos = crt_ftell(f);
    crt_fseek(f, 0, SEEK_END);
    long len = crt_ftell(f);
    crt_fseek(f, pos, SEEK_SET);
    return len;
}
RE_HOOK(0x403410, file_length, "53 56 8b 74 24 0c 57 56");

// FUNCTION: STTA 0x403450
int32_t __cdecl checksum_bytes(const uint8_t* data, int len) {
    return re::byte_sum(data, len);
}
RE_HOOK(0x403450, checksum_bytes, "56 8b 74 24 0c 33 c0 85 f6");

// Prüfsumme über die ganze Datei rechnen und als 4 Byte anhängen. Gibt die Prüfsumme zurück (0 bei Fehler).
// FUNCTION: STTA 0x403470
int32_t __cdecl file_append_checksum(const char* path) {
    int32_t sum = 0;
    if (crt_chmod(path, 0x180) == -1) return 0;  // _S_IREAD | _S_IWRITE
    void* f = crt_fopen(path, "rb");
    if (!f) return 0;
    if (long len = file_length(f)) {
        if (auto* buf = static_cast<uint8_t*>(heap_alloc(g_main_heap, len))) {
            if (crt_fread(buf, len, 1, f) == 0) {
                bt_fatal("Unable to read [%s]\n", path);
            } else {
                sum = checksum_bytes(buf, len);
                crt_fclose(f);
                f = crt_fopen(path, "ab");
                if (f) crt_fwrite(&sum, 4, 1, f);
            }
            heap_free(buf);
        }
    }
    if (f) crt_fclose(f);
    return sum;
}
RE_HOOK(0x403470, file_append_checksum, "51 55 8b 6c 24 0c 56");

// Prüft, ob die letzten 4 Byte der Datei der Prüfsumme über den Rest entsprechen. Fehlt die Datei, 0.
// FUNCTION: STTA 0x403550
int __cdecl file_verify_checksum(const char* path) {
    int32_t stored = 0, sum = 1;
    if (void* f = crt_fopen(path, "rb")) {
        if (long len = file_length(f)) {
            if (auto* buf = static_cast<uint8_t*>(heap_alloc(g_main_heap, len))) {
                if (crt_fread(buf, len, 1, f) == 0) {
                    bt_fatal("Unable to read [%s]\n", path);
                } else {
                    stored = *reinterpret_cast<int32_t*>(buf + len - 4);
                    sum = checksum_bytes(buf, len - 4);
                }
                heap_free(buf);
            }
        }
        crt_fclose(f);
    }
    return stored == sum;
}
RE_HOOK(0x403550, file_verify_checksum, "51 8b 44 24 08 53 55");

// FUNCTION: STTA 0x4037f0
int __cdecl file_exists(const char* path) {
    void* f = crt_fopen(path, "r");
    if (!f) return 0;
    crt_fclose(f);
    return 1;
}
RE_HOOK(0x4037f0, file_exists, "8b 44 24 04 68 78 0a 56 00 50");

// units/st_promote.txt: 8 Zeilen mit je 7 Zahlen (Werte je Rang, Bedeutung der Spalten offen).
// ABWEICHUNG: fehlt die Datei, Fehlermeldung und 0 statt fscanf auf nullptr (Absturz im Original).
// FUNCTION: STTA 0x4aff40
int __cdecl promote_table_load() {
    void* f = crt_fopen("units/st_promote.txt", "rt");
    for (auto& row : g_promote_table) {
        for (float& v : row) v = 0.0f;
    }
    if (!f) {
        bt_fatal("Error reading promotion file!");
        return 0;
    }
    int ok = 1;
    for (int r = 1; r <= 8; ++r) {
        float* v = g_promote_table[r];
        if (crt_fscanf(f, "%f %f %f %f %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6]) != 7) {
            bt_fatal("Error reading promotion file!");
            ok = 0;
        }
    }
    crt_fclose(f);
    return ok;
}
RE_HOOK(0x4aff40, promote_table_load, "53 55 56 57 68 20 03 56 00 68 9c dc 56 00");
