// See config/menu_key.h.
#include "config/menu_key.h"

#include "core/key_names.h"

#include <re/key_names.h>

#include <array>

namespace restta::config {

namespace {

using platform::Key;

// The keys re/key_names.h spells in another way than core/key_names.h, or that the latter does not name.
constexpr std::array<std::pair<std::string_view, Key>, 28> kMoreNames = {
    {{"Pause", Key::Pause},     {"CapsLock", Key::CapsLock}, {"Num0", Key::Kp0},       {"Num1", Key::Kp1},
     {"Num2", Key::Kp2},        {"Num3", Key::Kp3},          {"Num4", Key::Kp4},       {"Num5", Key::Kp5},
     {"Num6", Key::Kp6},        {"Num7", Key::Kp7},          {"Num8", Key::Kp8},       {"Num9", Key::Kp9},
     {"Num*", Key::KpMultiply}, {"Num+", Key::KpPlus},       {"Num-", Key::KpMinus},   {"Num.", Key::KpPeriod},
     {"Num/", Key::KpDivide},   {";", Key::Semicolon},       {"=", Key::Equals},       {",", Key::Comma},
     {"-", Key::Minus},         {".", Key::Period},          {"/", Key::Slash},        {"`", Key::Grave},
     {"[", Key::LeftBracket},   {"\\", Key::Backslash},      {"]", Key::RightBracket}, {"'", Key::Apostrophe}}};

// The key of a name as re::key_name writes it.
std::optional<Key> key_of(std::string_view name) {
    for (const auto& [text, key] : kMoreNames)
        if (text == name) return key;
    return key_from_name(name);
}

}  // namespace

std::optional<Key> menu_key_from_name(std::string_view name) {
    const auto full = normalize_menu_key(name);
    return full ? key_of(*full) : std::nullopt;
}

std::optional<std::string> normalize_menu_key(std::string_view name) {
    std::string full = re::key_name(re::key_from_name(name));
    if (full.empty() || !key_of(full)) return std::nullopt;
    return full;
}

std::string menu_key_name(Key key) {
    for (const std::string& name : menu_key_names())
        if (key_of(name) == key) return name;
    return {};
}

std::vector<std::string> menu_key_names() {
    std::vector<std::string> out;
    for (int vk = 1; vk <= 0xFF; ++vk)
        if (const std::string name = re::key_name(vk); !name.empty() && key_of(name)) out.push_back(name);
    return out;
}

}  // namespace restta::config
