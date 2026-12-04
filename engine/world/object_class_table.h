// Klassentabelle der Kartenobjekte (Exe-Tabelle nach docs/engine/architektur.md 15, Entscheidung 13.1; Daten und
// Beleg im Kopf von object_class_table.cpp). Die Namen sind interne Modellklassen der Kartendatei (FOBJ+0x14), keine
// Texte für den Spieler.
//
// feature_class_lookup_4f2070 STTA 0x4f2070 trägt je Modell den Wert der Klasse nach Modell +0x40 ein;
// tree_mask_collect_54a430 STTA 0x54a430 verodert die Werte im Instanzbaum nach oben. Bit 0x40 wählt die Objekte für
// Strahltests (Maske 0x5ad720, direkt nach dem Laden auf 0x40 gesetzt); die übrigen Bits sind offen und stehen nur als
// Zahl hier.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace restta::world {

inline constexpr size_t kObjectClassCount = 71;
inline constexpr size_t kObjectClassNameSize = 20;   // char[20] je Eintrag (0x14), Wert bei +0x14
inline constexpr uint32_t kClassRayTest = 0x40;       // Strahltest-Objekte (0x5ad720)

struct ObjectClass {
    std::string_view name;  // höchstens 19 Zeichen, in der Exe mit Nullen auf 20 aufgefüllt
    uint32_t flags = 0;     // u32 bei +0x14; Bit 0x40 Strahltest, übrige Bits offen
};

// Alle 71 Einträge in Exe-Reihenfolge.
std::span<const ObjectClass> object_classes();

// Index des ersten Eintrags, dessen Name gleich class_name ist, wie feature_class_lookup_4f2070: strncmp über 20
// Zeichen, also mit Groß-/Kleinschreibung, verglichen bis zum ersten Nullbyte; class_name zählt nur bis zu seinem
// ersten Nullbyte und höchstens 20 Zeichen. Leer bei unbekanntem Namen.
std::optional<size_t> find_object_class(std::string_view class_name);

// Wert für ein Modell: der Wert der Klasse oder 0 bei unbekanntem Namen (das Original löscht +0x40 vor der Suche und
// meldet zweimal 0x585790 "Feature object class [%s] has no attributes set").
uint32_t object_class_flags(std::string_view class_name);

}  // namespace restta::world
