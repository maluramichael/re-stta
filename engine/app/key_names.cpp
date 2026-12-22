#include "app/key_names.h"

#include "core/files.h"

namespace restta::app {

namespace {

struct NamedKey {
    const char* name;
    platform::Key key;
};
// clang-format off
constexpr NamedKey kKeyNames[] = {
    {"Esc", platform::Key::Escape},   {"Escape", platform::Key::Escape}, {"Enter", platform::Key::Enter},   {"Return", platform::Key::Enter},
    {"Space", platform::Key::Space},  {"Tab", platform::Key::Tab},       {"Backspace", platform::Key::Backspace},
    {"Up", platform::Key::Up},        {"Down", platform::Key::Down},     {"Left", platform::Key::Left},     {"Right", platform::Key::Right},
    {"Home", platform::Key::Home},    {"End", platform::Key::End},       {"PageUp", platform::Key::PageUp}, {"PageDown", platform::Key::PageDown},
    {"Insert", platform::Key::Insert}, {"Delete", platform::Key::Delete},
    {"F1", platform::Key::F1},  {"F2", platform::Key::F2},  {"F3", platform::Key::F3},  {"F4", platform::Key::F4},  {"F5", platform::Key::F5},  {"F6", platform::Key::F6},
    {"F7", platform::Key::F7},  {"F8", platform::Key::F8},  {"F9", platform::Key::F9},  {"F10", platform::Key::F10}, {"F11", platform::Key::F11}, {"F12", platform::Key::F12},
    {"A", platform::Key::A}, {"B", platform::Key::B}, {"C", platform::Key::C}, {"D", platform::Key::D}, {"E", platform::Key::E}, {"F", platform::Key::F}, {"G", platform::Key::G},
    {"H", platform::Key::H}, {"I", platform::Key::I}, {"J", platform::Key::J}, {"K", platform::Key::K}, {"L", platform::Key::L}, {"M", platform::Key::M}, {"N", platform::Key::N},
    {"O", platform::Key::O}, {"P", platform::Key::P}, {"Q", platform::Key::Q}, {"R", platform::Key::R}, {"S", platform::Key::S}, {"T", platform::Key::T}, {"U", platform::Key::U},
    {"V", platform::Key::V}, {"W", platform::Key::W}, {"X", platform::Key::X}, {"Y", platform::Key::Y}, {"Z", platform::Key::Z},
    {"0", platform::Key::D0}, {"1", platform::Key::D1}, {"2", platform::Key::D2}, {"3", platform::Key::D3}, {"4", platform::Key::D4},
    {"5", platform::Key::D5}, {"6", platform::Key::D6}, {"7", platform::Key::D7}, {"8", platform::Key::D8}, {"9", platform::Key::D9},
    // Ziffernblock (seit Vorbereitung Welle 5): Kamera im Einsatz ohne Einheiten (Zoomstufen über Kp-/Kp+,
    // Voreinstellungen Kp1 bis Kp9, input/bindings.h).
    {"Kp0", platform::Key::Kp0}, {"Kp1", platform::Key::Kp1}, {"Kp2", platform::Key::Kp2}, {"Kp3", platform::Key::Kp3}, {"Kp4", platform::Key::Kp4},
    {"Kp5", platform::Key::Kp5}, {"Kp6", platform::Key::Kp6}, {"Kp7", platform::Key::Kp7}, {"Kp8", platform::Key::Kp8}, {"Kp9", platform::Key::Kp9},
    {"KpPlus", platform::Key::KpPlus}, {"KpMinus", platform::Key::KpMinus}, {"KpMultiply", platform::Key::KpMultiply},
    {"KpDivide", platform::Key::KpDivide}, {"KpPeriod", platform::Key::KpPeriod}, {"KpEnter", platform::Key::KpEnter},
    {"Shift", platform::Key::LeftShift}, {"Ctrl", platform::Key::LeftCtrl}, {"Alt", platform::Key::LeftAlt},
};
// clang-format on

}  // namespace

std::optional<platform::Key> key_from_name(std::string_view name) {
    for (const NamedKey& n : kKeyNames)
        if (files::iequals(name, n.name)) return n.key;
    return std::nullopt;
}

std::string_view key_name(platform::Key key) {
    for (const NamedKey& n : kKeyNames)
        if (n.key == key) return n.name;
    return {};
}

}  // namespace restta::app
