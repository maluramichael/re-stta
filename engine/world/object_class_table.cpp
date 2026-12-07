// Klassentabelle der Kartenobjekte, Exe-Tabelle (docs/engine/architektur.md 15).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000, PE-Zeitstempel 0x3bdd24e3), .data ab 0x5abd28 bis
// 0x5ac3d0 (ausschließlich): 71 Einträge zu 0x18 Byte.
//   +0x00 char[20]  Klassenname, mit Nullen aufgefüllt (z.B. "Building")
//   +0x14 u32       Wert, den feature_class_lookup_4f2070 STTA 0x4f2070 nach Modell +0x40 kopiert
// Leser: feature_class_lookup_4f2070 (Schleife bis 0x5ac3d0, Vergleich strncmp_54e4b0 STTA 0x54e4b0 mit Länge 0x14,
// Wert aus 0x5abd3c + Index·0x18). Alle Werte passen in ein Byte, gelesen und gespeichert wird aber ein u32.
// Prüfung: tests/world/test_object_class_table.cpp vergleicht alle 71 Einträge (20 Namensbytes und Wert) mit der Exe.
// Stände v1.0 und v1.1: nicht verglichen, die Tabelle gilt bis zu einem Gegenbeleg für alle drei (architektur.md 15).
#include "world/object_class_table.h"

#include <array>

namespace restta::world {
namespace {

constexpr std::array<ObjectClass, kObjectClassCount> kClasses = {{
    {"Building", 0xf7},             // 0
    {"Tree", 0x6a},                 // 1
    {"Bridge", 0xfb},               // 2
    {"Bug Hole", 0xfa},             // 3
    {"Strange Asthetic Th", 0xea},  // 4 (19 Zeichen; vermutlich ein gekürzter längerer Name, so in Exe und Karten)
    {"Swing Arm", 0x6a},            // 5
    {"WindMill Blade", 0x2a},       // 6
    {"WindMillShaft", 0x6a},        // 7
    {"OilPipeUnit", 0x76},          // 8
    {"Laser Fencing Post", 0x6a},   // 9
    {"Statue", 0x7a},               // 10
    {"Radar", 0x6a},                // 11
    {"Water", 0x00},                // 12
    {"Solar Panel", 0x62},          // 13
    {"Sentry Gun Cannon", 0x6a},    // 14
    {"Sentry Gun Cabin", 0x6a},     // 15
    {"Vertical Gate", 0xf6},        // 16
    {"Conveyor Tube", 0x66},        // 17
    {"Light Tower", 0x6a},          // 18
    {"Horizontal Gate", 0x66},      // 19
    {"Fog", 0x00},                  // 20
    {"Force Dome", 0x60},           // 21
    {"Snow Mound", 0xfb},           // 22
    {"Sky", 0x40},                  // 23
    {"Dam Drum", 0x6a},             // 24
    {"Ice Floe", 0xe6},             // 25
    {"Parapet", 0xea},              // 26
    {"Laser Fence", 0x60},          // 27
    {"Guard Boom", 0x6a},           // 28
    {"Twin80 Base", 0x6a},          // 29
    {"Shield Tower", 0x66},         // 30
    {"Dead Guy", 0x6a},             // 31
    {"Light Pole", 0x6a},           // 32
    {"Skirt", 0xc0},                // 33
    {"TelePort Gate", 0xf7},        // 34
    {"Ammo Dump", 0xf7},            // 35
    {"Ammo Door", 0xe6},            // 36
    {"Target", 0xea},               // 37
    {"BugHoleClosed", 0xfb},        // 38
    {"Fort Wall", 0xf3},            // 39
    {"Fort Wall Broken", 0xf3},     // 40
    {"Fort Corner", 0xf3},          // 41
    {"Fort Gate", 0xf2},            // 42
    {"Fort Ramp", 0xf3},            // 43
    {"Bridge Damaged", 0xfb},       // 44
    {"Building Damaged", 0xf7},     // 45
    {"Gate Damaged", 0xfa},         // 46
    {"Tree Damaged", 0x6a},         // 47
    {"Barrel Damaged", 0x6a},       // 48
    {"Twin50 Base", 0x6a},          // 49
    {"Bug Egg", 0x6a},              // 50
    {"Bug Egg White", 0x6a},        // 51
    {"Heli Pad", 0xf5},             // 52
    {"Barrel", 0x6a},               // 53
    {"Hand", 0x62},                 // 54
    {"Hand Damaged", 0x62},         // 55
    {"Discard Shell", 0x60},        // 56
    {"Water Fall", 0x20},           // 57
    {"Water Drum", 0x6a},           // 58
    {"Fire Bowl", 0x6a},            // 59
    {"GeoThermalGenerator", 0x6a},  // 60 (19 Zeichen)
    {"Light Shaft", 0x20},          // 61
    {"Lava Skirt", 0x00},           // 62
    {"Egg Fall", 0xea},             // 63
    {"Egg Fall Destroyed", 0xea},   // 64
    {"Maze Wall", 0x6a},            // 65
    {"Lava", 0x00},                 // 66
    {"Target Green", 0xea},         // 67
    {"Target Blue", 0xea},          // 68
    {"Target Red", 0xea},           // 69
    {"Rock", 0x6a},                 // 70
}};

// Jeder Name passt mit seinem Nullbyte in das Feld zu 20 Zeichen.
constexpr bool names_fit() {
    for (const ObjectClass& c : kClasses)
        if (c.name.empty() || c.name.size() >= kObjectClassNameSize) return false;
    return true;
}
static_assert(names_fit());

}  // namespace

std::span<const ObjectClass> object_classes() {
    return kClasses;
}

std::optional<size_t> find_object_class(std::string_view class_name) {
    // strncmp(tabelle, name, 20): gleich, wenn beide bis zum ersten Nullbyte (höchstens 20 Zeichen) übereinstimmen.
    // Tabellennamen haben höchstens 19 Zeichen, also muss der gekürzte Name genau gleich sein.
    std::string_view n = class_name.substr(0, kObjectClassNameSize);
    const size_t nul = n.find('\0');
    if (nul != std::string_view::npos) n = n.substr(0, nul);
    for (size_t i = 0; i < kClasses.size(); ++i)
        if (kClasses[i].name == n) return i;
    return std::nullopt;
}

uint32_t object_class_flags(std::string_view class_name) {
    const auto i = find_object_class(class_name);
    return i ? kClasses[*i].flags : 0u;
}

}  // namespace restta::world
