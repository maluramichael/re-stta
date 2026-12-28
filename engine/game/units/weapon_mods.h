// Schadensfaktoren aus units/st_weaponmods.txt (docs/engine/objekte-einheiten.md 2.3, 3.7;
// docs/engine/dateien-formate.md 2.6).
//
// Lader im Original: weapon_mods_load_495d00, aufgerufen aus der Nachrichtenfunktion 0x497f50 des Einheitenverwalters
// direkt nach unit_db_attr_load_495990 (src/re/game/text_w24_6.cpp); schlägt er fehl, Logzeile 0x56b898
// "Unable to load Weapon Damage Modifiers data file". Nutzer: fn_4a5280 (Schaden).
#pragma once

#include "core/files.h"
#include "core/result.h"
#include "game/units/unit_types.h"

#include <array>
#include <cstdint>
#include <map>
#include <string_view>
#include <utility>

namespace restta::game::units {

inline constexpr int kWeaponModRows = 48;  // Schadensarten der Quelle, Tabelle 0x5cb020
inline constexpr int kWeaponModCols = 51;  // Rüstungsarten des Ziels, Zeilenlänge 0xcc = 51 float
inline constexpr int kWeaponModValueCount = kWeaponModRows * kWeaponModCols + 2 * kTypeCount;  // 2876

// Factors for single pairs of (source type, target type), before the table.
using DamageFactors = std::map<std::pair<TypeId, TypeId>, float>;

struct WeaponMods {
    static constexpr std::array<int32_t, kTypeCount> none() {
        std::array<int32_t, kTypeCount> a{};
        for (auto& v : a) v = -1;
        return a;
    }

    std::array<std::array<float, kWeaponModCols>, kWeaponModRows> factor{};
    std::array<int32_t, kTypeCount> source_row = none();  // Zeile je Quelltyp, -1 = keine (0x5cd9c0)
    std::array<int32_t, kTypeCount> target_col = none();  // Spalte je Zieltyp, -1 = keine (0x5cd660)
    DamageFactors pairs;                                  // of mods (tables/combat.ini)

    // Faktor für Quelle und Ziel wie fn_4a5280: 1.0, wenn Zeile oder Spalte negativ ist.
    // ABWEICHUNG: Typ außerhalb 0..213 oder Zeile/Spalte über der Tabelle ergibt ebenfalls 1.0 (das Original liest
    // dann ohne Prüfung außerhalb der Tabellen).
    float lookup(TypeId source, TypeId target) const;
};

// Leerraum-getrennte Zahlen wie weapon_mods_load_495d00: 48 x 51 float (%f, 0x569208), dann 214 int (%d, 0x5610d4)
// Zeilen, dann 214 int Spalten. Fehlt eine Zahl, Fehler (das Original liefert dann 0). Rest nach der letzten Zahl
// liest das Original nicht; er geht als Diagnose nach diag. Indizes über der Tabelle gehen ebenfalls nach diag.
Result<WeaponMods> parse_weapon_mods(std::string_view text, Diagnostics* diag = nullptr);

// units/ST_WeaponMods.txt (0x56b4c8) über die Dateischicht. Ohne Datei Fehler; der Aufrufer schreibt ihn ins Log
// und nimmt WeaponMods{} (alle Faktoren 1.0, weil keine Zeilen und Spalten belegt sind).
Result<WeaponMods> load_weapon_mods(const files::FileSystem& fs, Diagnostics* diag = nullptr);

}  // namespace restta::game::units
