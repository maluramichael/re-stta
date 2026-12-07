// Cursortabelle (ui/cursor_table.h).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000), Tabelle 0x565e98 bis 0x5662f4: 31 Einträge zu 0x24
// Byte. Aufbau: +0x00 Zeiger auf den Pfad, +0x04/+0x08 int Versatz x/y, +0x0c int Bildzahl, +0x10/+0x14 float u/v
// des ersten Bildes, +0x18/+0x1c float Bildgröße in UV, +0x20 float Sekunden je Bild. Gelesen von
// load_cursor_sprites_47a190 (Pfade) und sorted_entry_draw_479b20 (Zahlen). Die Pfade stehen ab 0x5662f4 direkt
// hinter der Tabelle. Prüfung: tests/ui/test_cursor.cpp gegen die Exe der Installation.
#include "ui/cursor_table.h"

#include <array>

namespace restta::ui {

namespace {

constexpr std::array<CursorSprite, kCursorTableCount> kCursors = {{
    {"sprites/cursor/select2.ppm", 0, 0, 16, 0.0f, 0.0f, 0.25f, 0.25f, 0.1f},               // 0
    {"sprites/cursor/hand.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},                 // 1
    {"sprites/cursor/move2.ppm", -16, -12, 8, 0.0f, 0.0f, 0.25f, 0.25f, 0.1f},              // 2
    {"sprites/cursor/move2.ppm", -16, -12, 8, 0.0f, 0.5f, 0.25f, 0.25f, 0.1f},              // 3
    {"sprites/cursor/attack2.ppm", -16, -12, 8, 0.0f, 0.5f, 0.25f, 0.25f, 0.05f},           // 4
    {"sprites/cursor/attack_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},          // 5
    {"sprites/cursor/select_active.ppm", -16, -12, 8, 0.0f, 0.0f, 0.25f, 0.25f, 0.1f},      // 6
    {"sprites/cursor/select_active.ppm", -16, -12, 8, 0.0f, 0.5f, 0.25f, 0.25f, 0.1f},      // 7
    {"sprites/cursor/heal.ppm", 0, 0, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},                     // 8
    {"sprites/cursor/healno.ppm", 0, 0, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},                   // 9
    {"sprites/cursor/repair.ppm", 0, 0, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},                   // 10
    {"sprites/cursor/repair_cant.ppm", 0, 0, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},              // 11
    {"sprites/cursor/retrieve.ppm", -16, -16, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},             // 12
    {"sprites/cursor/retrieve_cant.ppm", -16, -16, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},        // 13
    {"sprites/cursor/airstrike.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.05f},           // 14
    {"sprites/cursor/airstrike_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},       // 15
    {"sprites/cursor/attack2.ppm", -16, -12, 8, 0.0f, 0.0f, 0.25f, 0.25f, 0.05f},           // 16
    {"sprites/cursor/artillery_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},       // 17
    {"sprites/cursor/attack2.ppm", -16, -12, 8, 0.0f, 0.0f, 0.25f, 0.25f, 0.05f},           // 18
    {"sprites/cursor/microrockets_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},    // 19
    {"sprites/cursor/guard.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},                // 20
    {"sprites/cursor/guard_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},           // 21
    {"sprites/cursor/medivac.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},              // 22
    {"sprites/cursor/medivac_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},         // 23
    {"sprites/cursor/mind_control.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.05f},        // 24
    {"sprites/cursor/mind_control_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},    // 25
    {"sprites/cursor/lay_mine.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},             // 26
    {"sprites/cursor/lay_mine_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},        // 27
    {"sprites/cursor/assignwaypoint.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},       // 28
    {"sprites/cursor/assignwaypoint_cant.ppm", -16, -12, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f},  // 29
    {"sprites/cursor/attackground.ppm", -16, -12, 4, 0.0f, 0.0f, 0.5f, 0.5f, 0.1f},         // 30
}};

}  // namespace

std::span<const CursorSprite, kCursorTableCount> cursor_table() {
    return kCursors;
}

const CursorSprite& cursor_sprite(int shape) {
    if (shape < 0 || shape >= kCursorTableCount) shape = 0;
    return kCursors[static_cast<size_t>(shape)];
}

}  // namespace restta::ui
