// Eigenes Image der Exe bei 0x400000 (#3175, docs/architektur.md, "Plan: eigenständige stta.exe").
//
// re_make_image: liest die Nvidia-Exe (SHA256-Prüfung), füllt die Rümpfe aller per RE_HOOK ersetzten Funktionen mit
// 0xCC und schreibt das Ergebnis als stta-image.bin. Die Datei bleibt eine gültige PE-Datei (Ressourcen per
// LoadLibraryExA als Datendatei). Was übrig bleibt: Kopf, .rdata, .data, .rsrc und die Bytes in .text außerhalb
// der ersetzten Rümpfe (Lücken, Tabellen, Fragmente ohne Hook).
//
// re_image_start: im Wirt (stta.exe mit STTA_HOST=1, Bereich 0x400000..0x871000 vom Starter reserviert) das Image
// aus stta-image.bin anlegen, Importe selbst auflösen, Hooks setzen. Danach springt der Wirt in den Einsprungpunkt.
#include "image.h"

#include "re.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <unordered_set>
#include <vector>

#include "../setup/sha256.h"

namespace {

constexpr uint32_t kBase = 0x400000;
constexpr uint32_t kTimeDateStamp = 0x3bdd24e3;  // Nvidia-Stand
constexpr char kExeSha256[] = "e0a4c8ad40ab6b36024c711c39f16ddb7f3534f70324f4f25ecf74b35dc9c74e";

constexpr re::Body kBodies[] = {
#include "bodies.inc"
};

bool read_file(const char* path, std::vector<uint8_t>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) return false;
    std::fseek(f, 0, SEEK_END);
    out.resize(static_cast<size_t>(std::ftell(f)));
    std::fseek(f, 0, SEEK_SET);
    const bool ok = std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}

// NT-Kopf der Exe im Puffer, nullptr wenn es nicht der Nvidia-Stand ist.
IMAGE_NT_HEADERS32* nt_of(std::vector<uint8_t>& file) {
    if (file.size() < 0x400) return nullptr;
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(file.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || static_cast<size_t>(dos->e_lfanew) + 0x200 > file.size()) return nullptr;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.ImageBase != kBase ||
        nt->FileHeader.TimeDateStamp != kTimeDateStamp) {
        return nullptr;
    }
    return nt;
}

std::string image_path() {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s(path, n);
    return s.substr(0, s.find_last_of("\\/") + 1) + "stta-image.bin";
}

// Läuft im Image Originalcode, steht dort 0xCC: Adresse loggen und beenden. Andere Ausnahmen nur loggen (das Spiel
// fängt manche selbst), die Behandlung bleibt beim SEH des Spiels.
LONG CALLBACK image_veh(EXCEPTION_POINTERS* e) {
    static int logged = 0;
    const auto* r = e->ExceptionRecord;
    const auto at = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(r->ExceptionAddress));
    if (r->ExceptionCode == EXCEPTION_BREAKPOINT && at >= 0x401000 && at < 0x55c000) {
        re::log("IMAGE: Originalcode bei 0x%06x ausgeführt (Rücksprung [esp] 0x%08x), Ende\n", at,
                *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(e->ContextRecord->Esp)));
        TerminateProcess(GetCurrentProcess(), 0xDEAD0003);
    }
    if (logged < 50) {
        ++logged;
        // Modul der Stelle und Rücksprung [esp], damit Treffer außerhalb der Exe zuzuordnen sind.
        char mod[MAX_PATH] = "?";
        HMODULE h = nullptr;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               static_cast<LPCSTR>(r->ExceptionAddress), &h)) {
            GetModuleFileNameA(h, mod, sizeof mod);
        }
        re::log("IMAGE: Ausnahme 0x%08lx bei 0x%08x (Ziel 0x%08lx) in %s, Basis %p, [esp] 0x%08x\n", r->ExceptionCode, at,
                r->NumberParameters > 1 ? static_cast<unsigned long>(r->ExceptionInformation[1]) : 0ul, mod,
                static_cast<void*>(h), *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(e->ContextRecord->Esp)));
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// Importe des Images selbst auflösen (der Windows-Lader kennt das Image nicht).
bool resolve_imports(uint8_t* base) {
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int count = 0;
    for (auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); imp->Name; ++imp) {
        const char* dll = reinterpret_cast<const char*>(base + imp->Name);
        HMODULE m = LoadLibraryA(dll);
        if (!m) {
            re::log("IMAGE: FEHLER %s nicht ladbar (%lu)\n", dll, GetLastError());
            return false;
        }
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA32*>(base + (imp->OriginalFirstThunk ? imp->OriginalFirstThunk
                                                                                             : imp->FirstThunk));
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA32*>(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            const char* name = IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal)
                                   ? reinterpret_cast<const char*>(static_cast<uintptr_t>(IMAGE_ORDINAL32(names->u1.Ordinal)))
                                   : reinterpret_cast<const char*>(
                                         reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name);
            FARPROC fn = GetProcAddress(m, name);
            if (!fn) {
                re::log("IMAGE: FEHLER %s!%s fehlt\n", dll, IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal) ? "#" : name);
                return false;
            }
            slots->u1.Function = static_cast<DWORD>(reinterpret_cast<uintptr_t>(fn));
            ++count;
        }
    }
    re::log("IMAGE: %d Importe aufgelöst\n", count);
    return true;
}

}  // namespace

// Testschalter STTA_WIPE_TEXT=exe|d3d|all (#3175): ganzen Codeabschnitt dieses Moduls im Image löschen.
static bool wipe_text(const char* module) {
    char v[16] = {};
    GetEnvironmentVariableA("STTA_WIPE_TEXT", v, sizeof v);
    return std::strcmp(v, "all") == 0 || std::strcmp(v, module) == 0;
}

// Rückgabe: Zahl der gelöschten Byte, 0 bei Fehler (Grund im stta-re.log).
extern "C" __declspec(dllexport) int __cdecl re_make_image(const char* exe, const char* out) {
    std::vector<uint8_t> file;
    if (!read_file(exe, file)) {
        re::log("re_make_image: %s nicht lesbar\n", exe);
        return 0;
    }
    char hex[65];
    sha256_hex(file.data(), static_cast<unsigned>(file.size()), hex);
    IMAGE_NT_HEADERS32* nt = nt_of(file);
    if (std::strcmp(hex, kExeSha256) != 0 || !nt) {
        re::log("re_make_image: %s ist nicht die Nvidia-Exe (SHA256 %s)\n", exe, hex);
        return 0;
    }
    std::unordered_set<uint32_t> hooked;
    for (const re::Hook& h : re::hooks()) hooked.insert(h.addr);
    size_t wiped = 0;
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        wiped += re::wipe_bodies(file.data(), file.size(), kBase + sec->VirtualAddress, sec->PointerToRawData,
                                 sec->SizeOfRawData, kBodies, [&](uint32_t e) { return hooked.count(e) != 0; });
        // Testschalter (#3175): ganzen Codeabschnitt löschen, auch Lücken und Sprungtabellen. Läuft das Spiel damit, liest
        // und führt kein Nachbau mehr Originalbytes aus .text aus.
        if (wipe_text("exe") && sec->PointerToRawData < file.size()) {
            const size_t len = (std::min)(static_cast<size_t>(sec->SizeOfRawData), static_cast<size_t>(file.size() - sec->PointerToRawData));
            std::memset(file.data() + sec->PointerToRawData, 0xCC, len);
            wiped = len;
        }
    }
    FILE* f = nullptr;
    if (fopen_s(&f, out, "wb") != 0 || !f || std::fwrite(file.data(), 1, file.size(), f) != file.size()) {
        if (f) std::fclose(f);
        re::log("re_make_image: %s nicht schreibbar\n", out);
        return 0;
    }
    std::fclose(f);
    re::log("re_make_image: %s geschrieben, %zu Byte Originalcode gelöscht (%zu Hooks)\n", out, wiped, hooked.size());
    return static_cast<int>(wiped);
}

// Rückgabe: 1 = Image steht, Hooks gesetzt; 0 = Fehler (Grund im stta-re.log).
extern "C" __declspec(dllexport) int __cdecl re_image_start() {
    const std::string path = image_path();
    std::vector<uint8_t> file;
    IMAGE_NT_HEADERS32* nt = read_file(path.c_str(), file) ? nt_of(file) : nullptr;
    if (!nt) {
        re::log("IMAGE: FEHLER %s fehlt oder ist kein Image des Nvidia-Stands\n", path.c_str());
        return 0;
    }
    const uint32_t size = nt->OptionalHeader.SizeOfImage;
    auto* base = static_cast<uint8_t*>(
        VirtualAlloc(reinterpret_cast<void*>(static_cast<uintptr_t>(kBase)), size, MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    if (base != reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(kBase))) {
        re::log("IMAGE: FEHLER Bereich 0x%06x..0x%06x nicht belegbar (%lu), Starter hat nicht reserviert?\n", kBase,
                kBase + size, GetLastError());
        return 0;
    }
    std::memcpy(base, file.data(), nt->OptionalHeader.SizeOfHeaders);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        const uint32_t n = sec->SizeOfRawData < sec->Misc.VirtualSize ? sec->SizeOfRawData : sec->Misc.VirtualSize;
        std::memcpy(base + sec->VirtualAddress, file.data() + sec->PointerToRawData, n);  // Rest bleibt 0 (BSS)
    }
    if (!resolve_imports(base)) return 0;
    HMODULE res = LoadLibraryExA(path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!res) res = LoadLibraryExA(path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE);  // XP kennt das zweite Flag nicht
    char class_name[64] = {};
    const int n = res ? LoadStringA(res, 1, class_name, sizeof class_name) : 0;
    re::log("IMAGE: Ressourcen-Modul %p (%lu), String 1 hat %d Zeichen\n", static_cast<void*>(res),
            res ? 0ul : GetLastError(), n);
    if (!res || n == 0) return 0;
    re::set_resource_module(res);
    AddVectoredExceptionHandler(1, image_veh);
    int ok = re::install_all("", true);
    re::background_imports(base);
    re::log("IMAGE: %s bei 0x%06x angelegt, %d von %zu Funktionen ersetzt\n", path.c_str(), kBase, ok,
            re::hooks().size());
    return 1;
}
