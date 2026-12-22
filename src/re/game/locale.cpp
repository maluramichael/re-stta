// Lokalisierung: Sprachtabelle und Texte aus Locale/LocaleData.<endung> (Nvidia-Stand).
// Beleg: Disassembly per ghidra/dump.py, Ablauf beschrieben in docs/locale.md.
#include "../../../engine/game_data/locale_own.h"
#include "re.h"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

struct LocaleEntry {
    const char* ext;   // "eng", "ger", "spa", "fre"
    const char* name;  // "English", ...
    int line_count;    // fest eingebaut: 1104 im Nvidia-Stand
    char** lines;      // Zeiger auf line_count Texte, vom Spiel-Heap
};
static_assert(sizeof(LocaleEntry) == 16);

constexpr int kLocaleCount = 4;
LocaleEntry (&g_locale_table)[kLocaleCount] = re::global<LocaleEntry[kLocaleCount]>(0x5ac3d0);
int& g_locale_index = re::global<int>(0x5b18a0);
void*& g_main_heap = re::global<void*>(0x869d3c);

// Originalfunktionen, die (noch) nicht nachgebaut sind.
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);    // btlog.log, nur wenn Log an
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);  // loggen, Meldung, Abbruch
auto* const heap_alloc = re::orig<void* __cdecl(void* heap, int size)>(0x532310);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void* heap, int size)>(0x5323e0);
auto* const heap_free = re::orig<int __cdecl(void* p)>(0x532420);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
using IniCallback = int __cdecl(const char* value, LocaleEntry* entry, int* counter);
auto* const ini_read_section = re::orig<int __cdecl(const char* path, const char* section, IniCallback* cb,
                                                    LocaleEntry* ctx, int* counter, int max)>(0x403820);

}  // namespace

// FUNCTION: STTA 0x4017b0
int __cdecl locale_current_index() {
    return g_locale_index;
}
RE_HOOK(0x4017b0, locale_current_index, "a1 a0 18 5b 00 c3");

// FUNCTION: STTA 0x4017c0
LocaleEntry* __cdecl locale_entry(int index) {
    return &g_locale_table[index];
}
RE_HOOK(0x4017c0, locale_entry, "8b 44 24 04 c1 e0 04 05 d0 c3 5a 00");

// FUNCTION: STTA 0x4017d0
LocaleEntry* __cdecl locale_current() {
    return locale_entry(locale_current_index());
}
RE_HOOK(0x4017d0, locale_current, "e8 db ff ff ff 50 e8 e5 ff ff ff");

namespace {
// Texte für die Zeilen, die in der englischen CD-Datei fehlen (ab 1002). Erzeugt von tools/gen_locale_extra.py
// aus den Literalen der Exes 1.0/1.1 als stta-re-locale.txt neben stta-re.dll. Fehlt die Datei, bleibt alles leer
// wie im Original.
constexpr int kExtraFirst = 1002;
std::vector<std::string> load_extra_lines() {
    std::vector<std::string> lines;
    char path[MAX_PATH];
    HMODULE self = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&load_extra_lines), &self);
    DWORD n = GetModuleFileNameA(self, path, MAX_PATH);
    char* slash = std::strrchr(path, '\\');
    if (!n || !slash) return lines;
    strcpy_s(slash + 1, path + MAX_PATH - (slash + 1), "stta-re-locale.txt");
    std::ifstream in(path, std::ios::binary);
    for (std::string l; std::getline(in, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        int line = 0, used = 0;
        if (sscanf_s(l.c_str(), "line%d=%n", &line, &used) != 1 || !used || line < kExtraFirst) continue;
        if (lines.size() <= static_cast<size_t>(line - kExtraFirst)) lines.resize(line - kExtraFirst + 1);
        lines[line - kExtraFirst] = l.substr(used);
    }
    re::log("Text-Fix: %d Zeilen aus %s\n", static_cast<int>(lines.size()), path);
    return lines;
}
}  // namespace

// Ohne Bereichsprüfung wie im Original. ABWEICHUNG: Ist eine Zeile ab 1002 leer (englische CD-Datei endet bei 1001,
// die Exe fragt bis 1103 ab, Optionsmenü ohne Beschriftung), kommt der Text aus stta-re-locale.txt. Steht in der
// localedata-Datei Text, hat er Vorrang.
// FUNCTION: STTA 0x401730
const char* __cdecl locale_get_string(int line) {
    const char* s = locale_current()->lines[line];
    if (line >= kExtraFirst && (!s || !*s)) {
        static const std::vector<std::string> extra = load_extra_lines();
        const size_t i = static_cast<size_t>(line - kExtraFirst);
        if (i < extra.size() && !extra[i].empty()) return extra[i].c_str();
        // #4031: eigene Texte, wenn keine Datei da ist
        if (const char* own = restta::game_data::own_locale(line)) return own;
    }
    return s;
}
RE_HOOK(0x401730, locale_get_string, "e8 9b 00 00 00 8b 40 0c");

// FUNCTION: STTA 0x401740
const char* __cdecl locale_get_string_offset(int base, int offset) {
    return locale_get_string(base + 1 + offset);
}
RE_HOOK(0x401740, locale_get_string_offset, "8b 44 24 08 8b 4c 24 04");

// Endung ("eng", ...) zu Index, ohne Treffer 0 (Englisch).
// FUNCTION: STTA 0x401960
int __cdecl locale_find_by_ext(const char* ext) {
    for (int i = 0; i < kLocaleCount; ++i) {
        if (_stricmp(ext, g_locale_table[i].ext) == 0) return i;
    }
    return 0;
}
RE_HOOK(0x401960, locale_find_by_ext, "53 8b 5c 24 08 56 57");

// FUNCTION: STTA 0x401910
void __cdecl locale_free() {
    LocaleEntry* e = locale_current();
    if (!e->lines) return;
    for (int i = 0; i < e->line_count; ++i) {
        heap_free(e->lines[i]);
        e->lines[i] = nullptr;
    }
    heap_free(e->lines);
    e->lines = nullptr;
}
RE_HOOK(0x401910, locale_free, "56 e8 ba fe ff ff 8b f0 8b 46 0c");

// Wird vom INI-Leser für jeden Wert in [LocaleStrings] aufgerufen, in Dateireihenfolge.
// FUNCTION: STTA 0x4018a0
int __cdecl locale_store_line(const char* value, LocaleEntry* e, int* counter) {
    if (*counter >= e->line_count) return 0;
    size_t size = std::strlen(value) + 1;
    char* copy = static_cast<char*>(heap_alloc(g_main_heap, static_cast<int>(size)));
    e->lines[*counter] = copy;
    std::memcpy(copy, value, size);
    ++*counter;
    return 1;
}
RE_HOOK(0x4018a0, locale_store_line, "53 8b 5c 24 10 55 8b 6c 24 10");

// FUNCTION: STTA 0x4017e0
int __cdecl locale_load() {
    locale_free();
    int ok = 0;
    LocaleEntry* e = locale_current();
    char path[260];
    crt_sprintf(path, "Locale/LocaleData.%s", e->ext);
    bt_log("[STLOCALE]:> Opening locale file for [%s]->[%s]\n", e->name, path);
    if (void* f = crt_fopen(path, "rt")) {
        e->lines = static_cast<char**>(heap_alloc_zero(g_main_heap, e->line_count * 4));
        if (e->lines) {
            int counter = 0;
            ini_read_section(path, "LocaleStrings", &locale_store_line, e, &counter, -1);
            ok = 1;
        }
        crt_fclose(f);
    }
    // Gibt die Soll-Zeilenzahl aus, nicht die gelesene (wie im Original).
    bt_log("[STLOCALE]:< Read [%d] lines from locale file\n", e->line_count);
    return ok;
}
RE_HOOK(0x4017e0, locale_load, "81 ec 08 01 00 00 53 56 57");

// Gibt den vorherigen Index zurück, -1 wenn die Datei nicht geladen werden konnte.
// FUNCTION: STTA 0x401760
int __cdecl locale_set_language(int index) {
    int previous = g_locale_index;
    g_locale_index = index;
    bt_log("LOCALE: Language changed to [%s]->[%s].  Keyboard mapping also changed.", locale_current()->name,
           locale_current()->ext);
    if (!locale_load()) {
        bt_fatal("[LOCALE]: Can't open locale file!!\n");
        return -1;
    }
    return previous;
}
RE_HOOK(0x401760, locale_set_language, "8b 44 24 04 56 8b 35 a0 18 5b 00");
