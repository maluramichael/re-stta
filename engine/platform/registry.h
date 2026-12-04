// Registry nur lesen (Windows). Einziger Nutzer: config/legacy_registry (Altwerte des Originals beim ersten Start,
// Entscheidung 13.4 in docs/engine/architektur.md). Die Engine schreibt nie in die Registry.
//
// Umsetzung: win32_system_registry.cpp (RegOpenKeyExW mit KEY_READ, RegQueryValueExW; nie RegCreateKeyEx, das
// Original legt Schlüssel beim Lesen per RegCreateKeyExA mit Zugriff 0x2001f an, registry_read_struct 0x5317f0),
// posix_registry.cpp (keine Registry: immer "nicht vorhanden").
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::platform::registry {

enum class Root { LocalMachine, CurrentUser };

// key: Pfad unter der Wurzel mit '\' als Trenner (ASCII), value: Name des Werts. Ergebnis nullopt, wenn Schlüssel
// oder Wert fehlen oder der Typ nicht passt.
//
// LocalMachine liest die 32-Bit-Sicht (KEY_WOW64_32KEY), weil das Original ein 32-Bit-Programm ist; ein 32-Bit-
// Prozess auf 64-Bit-Windows landet damit wie das Spiel unter SOFTWARE\WOW6432Node.

// REG_SZ oder REG_EXPAND_SZ (ohne Auflösen), als UTF-8, abschließende Nullen entfernt.
std::optional<std::string> read_string(Root root, std::string_view key, std::string_view value);
// REG_DWORD (4 Byte).
std::optional<uint32_t> read_dword(Root root, std::string_view key, std::string_view value);
// Rohbytes eines Werts beliebigen Typs (REG_BINARY beim Original).
std::optional<std::vector<uint8_t>> read_binary(Root root, std::string_view key, std::string_view value);

// true, wenn Windows 64 Bit ist (32-Bit-Programme laufen unter WOW64). Dann liegen die Werte, die das Spiel ohne
// Adminrechte schreibt, im VirtualStore unter ...\SOFTWARE\WOW6432Node\... (src/setup/setup.c, bts_open).
// POSIX: false.
bool is_64bit_windows();

}  // namespace restta::platform::registry
