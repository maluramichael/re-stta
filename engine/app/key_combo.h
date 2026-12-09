// Tastenkombination für den Debug-Befehl "key" und die Verben der Route (docs/autopilot.md 8 Nr. 6): "Ctrl+A",
// "Alt+3", "Shift+Ctrl+F1". Ein Spieler hält die Modifikatortaste, drückt die Taste und lässt beide los; die
// Tastenbelegung des Einsatzes (input/bindings.h) wertet die meisten Befehle beim Loslassen der Taste aus und liest
// dabei Strg und Alt aus dem gehaltenen Zustand. Darum lässt die Folge die Modifikatoren erst einen Tick nach der Taste
// los: sonst fiele Strg+A auf A (Angriff) durch, ohne einen Fehler zu melden.
//
// Nur Rechnung (kein Fenster, keine Spieldaten); Tests in tests/app/test_key_combo.cpp.
#pragma once

#include "platform/platform.h"

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace restta::app {

struct KeyCombo {
    std::vector<platform::Key> modifiers;  // linke Shift-, Strg-, Alt-Taste in der Reihenfolge des Namens
    platform::Key key = platform::Key::Unknown;
};

// "A", "Ctrl+A", "Alt+3", "Shift+Ctrl+F1" (Namen der Tasten wie key_from_name, ohne Groß-/Kleinschreibung). Vor dem
// letzten Teil stehen nur Shift, Ctrl und Alt, keiner doppelt. nullopt bei allem anderen.
std::optional<KeyCombo> key_combo_from_name(std::string_view name);

struct TimedKeyEvent {
    uint64_t after_ticks = 0;  // Abstand zum Tick des Befehls, 0: sofort
    platform::Event event;
};

// Ereignisse für "key NAME hold": im ersten Tick Modifikatoren und Taste unten, die Taste los nach hold Ticks, die
// Modifikatoren einen Tick später. Ohne Modifikator genau die Folge des einfachen key: Taste unten, nach hold Ticks
// los.
std::vector<TimedKeyEvent> key_combo_events(const KeyCombo& combo, int hold);

// Ticks, bis die Folge verarbeitet ist (der Befehl wartet darauf).
uint64_t key_combo_ticks(const KeyCombo& combo, int hold);

}  // namespace restta::app
