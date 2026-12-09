// Tastenkombination, siehe app/key_combo.h.
#include "app/key_combo.h"

#include "app/command_line.h"
#include "core/files.h"
#include "core/text.h"

namespace restta::app {

namespace {

using platform::Key;

bool is_modifier(Key k) {
    return k == Key::LeftShift || k == Key::LeftCtrl || k == Key::LeftAlt;
}

}  // namespace

std::optional<KeyCombo> key_combo_from_name(std::string_view name) {
    const std::vector<std::string_view> parts = text::split(name, '+');
    if (parts.empty() || name.empty()) return std::nullopt;
    KeyCombo combo;
    for (size_t i = 0; i + 1 < parts.size(); ++i) {
        const std::optional<Key> m = key_from_name(parts[i]);
        if (!m || !is_modifier(*m)) return std::nullopt;
        for (const Key seen : combo.modifiers)
            if (seen == *m) return std::nullopt;
        combo.modifiers.push_back(*m);
    }
    const std::optional<Key> k = key_from_name(parts.back());
    if (!k) return std::nullopt;
    // "Ctrl+Alt" ohne Taste ist keine Kombination.
    if (parts.size() > 1 && is_modifier(*k)) return std::nullopt;
    combo.key = *k;
    return combo;
}

std::vector<TimedKeyEvent> key_combo_events(const KeyCombo& combo, int hold) {
    std::vector<TimedKeyEvent> out;
    const auto event = [](platform::EventType type, Key key) {
        platform::Event e;
        e.type = type;
        e.key = key;
        return e;
    };
    const uint64_t release = static_cast<uint64_t>(hold < 1 ? 1 : hold);
    out.reserve((combo.modifiers.size() * 2) + 2);
    for (const Key m : combo.modifiers) out.push_back({0, event(platform::EventType::KeyDown, m)});
    out.push_back({0, event(platform::EventType::KeyDown, combo.key)});
    out.push_back({release, event(platform::EventType::KeyUp, combo.key)});
    for (const Key m : combo.modifiers) out.push_back({release + 1, event(platform::EventType::KeyUp, m)});
    return out;
}

uint64_t key_combo_ticks(const KeyCombo& combo, int hold) {
    const uint64_t release = static_cast<uint64_t>(hold < 1 ? 1 : hold);
    return release + (combo.modifiers.empty() ? 1 : 2);
}

}  // namespace restta::app
