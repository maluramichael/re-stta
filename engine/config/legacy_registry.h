// Altwerte des Originals aus der Registry, nur lesend und nur für den ersten Start ohne restta.ini (Entscheidung 13.4,
// docs/engine/architektur.md 6). Die Engine schreibt nie in die Registry.
//
// Belegte Werte des Originals (docs/engine/dateien-formate.md 2.11, start-schleife.md 2.4), alle unter
// HKLM\SOFTWARE\BTS:
//   Stuff\Options                                        REG_BINARY 0x3c Byte (registry_read_struct 0x5317f0)
//   Locale\CurrentLocale                                 REG_SZ eng/ger/fre/spa (locale_registry_read_4019a0)
//   SPPD\v1.00.000\Display\General\Driver                REG_SZ GUID des Anzeigetreibers (0x5318b0, D3D.dll)
//   SPPD\v1.00.000\Display\<Driver>\Preferences\Width, Height, BPP, Full Screen   REG_DWORD (D3D.dll)
// Gelesen wird wie bts_read in src/setup/setup.c: je Wert zuerst der VirtualStore des Spiels
// (HKCU\Software\Classes\VirtualStore\MACHINE\SOFTWARE\[WOW6432Node\]BTS\..., dort landen die Werte ab Vista, wenn
// das Spiel ohne Adminrechte lief), dann HKLM\SOFTWARE\BTS\... Die Install-Optionen (CDSound usw.) werden nicht
// gelesen: Die Engine liest alles aus dem Spielordner bzw. dem CD-Ersatz-Ordner der Einstellungen.
#pragma once

#include "config/options.h"
#include "core/result.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace restta::config {

struct Settings;

// Rohwerte, wie sie in der Registry stehen; nullopt = nicht vorhanden. Gedeutet und geprüft werden sie erst in
// apply_legacy.
struct LegacyValues {
    std::optional<std::vector<uint8_t>> options;              // Stuff\Options, Länge ungeprüft
    std::optional<std::string> current_locale;                // Locale\CurrentLocale
    std::optional<std::string> display_driver;                // General\Driver
    std::optional<uint32_t> width, height, bpp, full_screen;  // <Driver>\Preferences

    bool empty() const {
        return !options && !current_locale && !display_driver && !width && !height && !bpp && !full_screen;
    }
};

// Quelle der Altwerte. Die Engine nutzt RegistrySource, Tests eine Attrappe. read() wird je Start höchstens einmal
// gerufen (load_or_create_settings in config/settings.h).
class LegacySource {
public:
    virtual ~LegacySource() = default;
    virtual LegacyValues read() = 0;

protected:
    LegacySource() = default;
    LegacySource(const LegacySource&) = default;
    LegacySource& operator=(const LegacySource&) = default;
    LegacySource(LegacySource&&) = default;
    LegacySource& operator=(LegacySource&&) = default;
};

// Registry über platform/registry.h. Der Konstruktor greift nicht zu; unter POSIX liefert read() nichts.
class RegistrySource final : public LegacySource {
public:
    LegacyValues read() override;
};

// Treiber-GUID, unter der die Anzeige-Werte stehen, wenn General\Driver fehlt. Wert wie BTS_PREFS in
// src/setup/setup.c (der Starter des Nachbaus legt genau diesen Treiber an).
inline constexpr const char* kDefaultDisplayDriver = "{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}";

// Optionsblob deuten: passende Länge und Kennung ergeben die gelesenen Optionen, sonst die Standardwerte
// (options_defaults 0x402f10) und eine Diagnose (Kennung "options.size" bzw. "options.guid").
GameOptions options_or_defaults(std::span<const uint8_t> blob, Diagnostics* diag = nullptr);

// Übernimmt die vorhandenen Altwerte in s (fehlende lassen s unverändert); kaputte Werte bleiben weg, mit Diagnose.
void apply_legacy(Settings& s, const LegacyValues& v, Diagnostics* diag = nullptr);

}  // namespace restta::config
