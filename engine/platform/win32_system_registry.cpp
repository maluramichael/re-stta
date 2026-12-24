// Win32-Teil von platform/registry.h: Registry nur lesen (ab Windows XP). Teil von restta_core.
#include "platform/registry.h"

#include <cstring>
#include <utility>

#include <windows.h>

#pragma comment(lib, "advapi32.lib")

namespace restta::platform::registry {

namespace {

std::wstring widen(std::string_view s) {
    std::wstring w;
    w.reserve(s.size());
    for (const char c : s) w.push_back(static_cast<wchar_t>(static_cast<unsigned char>(c)));  // Pfade sind ASCII
    return w;
}

HKEY hive(Root root) {
    return root == Root::LocalMachine ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
}

// Ein Wert ganz: Typ und Bytes.
struct Value {
    DWORD type = 0;
    std::vector<uint8_t> bytes;
};

// Liest den Wert name aus dem offenen Schlüssel k. false, wenn er fehlt.
bool read_value(HKEY k, const std::wstring& name, Value& v) {
    for (int attempt = 0; attempt < 3; ++attempt) {  // Wert kann sich zwischen den Aufrufen ändern
        DWORD size = 0;
        if (RegQueryValueExW(k, name.c_str(), nullptr, &v.type, nullptr, &size) != ERROR_SUCCESS) return false;
        v.bytes.assign(size, 0);
        const LONG r = RegQueryValueExW(k, name.c_str(), nullptr, &v.type, size ? v.bytes.data() : nullptr, &size);
        if (r == ERROR_SUCCESS) {
            v.bytes.resize(size);
            return true;
        }
        if (r != ERROR_MORE_DATA) return false;
    }
    return false;
}

// Liest einen Wert ganz. Leer, wenn Schlüssel oder Wert fehlen.
std::optional<Value> query(Root root, std::string_view key, std::string_view value) {
    // Nur lesen: KEY_READ, nie RegCreateKeyEx. KEY_WOW64_32KEY: Sicht des 32-Bit-Spiels (unter 32-Bit-Windows
    // ohne Wirkung, unter einem 32-Bit-Prozess ohnehin die Vorgabe).
    REGSAM access = KEY_READ;
    if (root == Root::LocalMachine) access |= KEY_WOW64_32KEY;
    HKEY k = nullptr;
    if (RegOpenKeyExW(hive(root), widen(key).c_str(), 0, access, &k) != ERROR_SUCCESS) return std::nullopt;
    Value v;
    const bool ok = read_value(k, widen(value), v);
    RegCloseKey(k);
    if (!ok) return std::nullopt;
    return v;
}

}  // namespace

std::optional<std::string> read_string(Root root, std::string_view key, std::string_view value) {
    const std::optional<Value> v = query(root, key, value);
    if (!v || (v->type != REG_SZ && v->type != REG_EXPAND_SZ)) return std::nullopt;
    // UTF-16; die abschließende Null kann fehlen (RegQueryValueEx garantiert sie nicht).
    std::wstring w(v->bytes.size() / 2, L'\0');
    if (!w.empty()) std::memcpy(w.data(), v->bytes.data(), w.size() * 2);
    while (!w.empty() && w.back() == L'\0') w.pop_back();
    if (const size_t nul = w.find(L'\0'); nul != std::wstring::npos) w.resize(nul);
    if (w.empty()) return std::string{};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return std::nullopt;
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::optional<uint32_t> read_dword(Root root, std::string_view key, std::string_view value) {
    const std::optional<Value> v = query(root, key, value);
    if (!v || v->type != REG_DWORD || v->bytes.size() != 4) return std::nullopt;
    const std::vector<uint8_t>& bytes = v->bytes;
    return static_cast<uint32_t>(bytes[0]) | static_cast<uint32_t>(bytes[1]) << 8 |
           static_cast<uint32_t>(bytes[2]) << 16 | static_cast<uint32_t>(bytes[3]) << 24;
}

std::optional<std::vector<uint8_t>> read_binary(Root root, std::string_view key, std::string_view value) {
    std::optional<Value> v = query(root, key, value);
    if (!v) return std::nullopt;
    return std::move(v->bytes);
}

bool is_64bit_windows() {
#ifdef _WIN64
    return true;
#else
    BOOL wow = FALSE;  // IsWow64Process gibt es ab XP SP2
    return IsWow64Process(GetCurrentProcess(), &wow) && wow;
#endif
}

}  // namespace restta::platform::registry
