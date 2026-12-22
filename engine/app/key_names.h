// Namen der Tasten: für --key und die Debug-Skripte (Name -> Taste) und für on_key der Lua-Mods (Taste -> Name).
#pragma once

#include "platform/platform.h"

#include <optional>
#include <string_view>

namespace restta::app {

// Tastenname für --key ohne Groß-/Kleinschreibung: Esc/Escape, Enter/Return, Space, Tab, Backspace, Up, Down, Left,
// Right, Home, End, PageUp, PageDown, Insert, Delete, F1 bis F12, A bis Z, 0 bis 9; seit Vorbereitung Welle 5 auch
// der Ziffernblock (Kp0 bis Kp9, KpPlus, KpMinus, KpMultiply, KpDivide, KpPeriod, KpEnter) und Shift, Ctrl, Alt (je
// die linke Taste). nullopt bei unbekanntem Namen.
std::optional<platform::Key> key_from_name(std::string_view name);
// Umkehrung: der erste Name aus key_from_name, leer für Tasten ohne Namen.
std::string_view key_name(platform::Key key);

}  // namespace restta::app
