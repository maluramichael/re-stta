// Debug-Ausgabe der Einheiten des Einsatzes: Namen für die Ausgabe und die Befehle "units", "unit ID|LABEL" mit dem
// Klickziel "unit:LABEL|ID" (docs/engine.md Debug-Schnittstelle, Entscheidung 13.13: nur lesen).
#pragma once

#include "core/debug_commands.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "world/camera.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::mission {

// Namen für die Debug-Ausgabe.
std::string_view unit_kind_name(game::units::UnitKind kind);
std::string_view side_name(game::units::Side side);
std::string_view order_name(game::units::OrderKind kind);
std::string unit_flag_names(uint32_t flags);

// Debug-Befehle "units", "unit ID|LABEL" und Klickziel "unit:LABEL|ID". Meldet sich beim Anlegen am aktiven Register
// an (debug::active()), beim Zerstören ab.
class UnitDebug {
public:
    // Quelle der zuletzt gezeichneten Ansicht (setzt die Integration); leer ohne Bild.
    using ViewSource = std::function<std::optional<world::CameraView>()>;

    UnitDebug(const game::units::UnitList& units, const game::units::TypeCatalog& types);
    ~UnitDebug() = default;
    UnitDebug(const UnitDebug&) = delete;
    UnitDebug& operator=(const UnitDebug&) = delete;
    UnitDebug(UnitDebug&&) = delete;
    UnitDebug& operator=(UnitDebug&&) = delete;

    void set_view_source(ViewSource source) { view_ = std::move(source); }
    // Soldatennamen der Strike-Team-Einheiten (SpawnReport::names), nur für die Ausgabe und das Klickziel.
    void set_names(std::vector<std::pair<game::units::UnitId, std::string>> names) { names_ = std::move(names); }
    // Befehle und Klickziel an registry anmelden (ersetzt eine frühere Anmeldung). Tests rufen das mit eigenem
    // Register.
    void register_debug(debug::Registry& registry);

    // Die Handler (auch direkt für Tests).
    debug::Outcome cmd_units(const debug::Args& args, debug::Output& out) const;
    debug::Outcome cmd_unit(const debug::Args& args, debug::Output& out) const;
    // Bildschirmpunkt der Einheit "LABEL" bzw. "ID" (Mitte in halber Höhe) oder leer mit Grund.
    std::optional<debug::Point> resolve(std::string_view name, std::string& error) const;

private:
    const game::units::Unit* lookup(std::string_view name) const;
    std::string_view name_of(game::units::UnitId id) const;

    const game::units::UnitList& units_;
    const game::units::TypeCatalog& types_;
    ViewSource view_;
    std::vector<std::pair<game::units::UnitId, std::string>> names_;
    debug::Registration reg_units_, reg_unit_, reg_target_;
};

}  // namespace restta::mission
