// Sonderbefehle Heilen (Sanitäter) und Reparatur (Combat Engineer), Nvidia-Stand, docs/engine.md "Heilen und
// Reparatur".
//
// Angebot: slot_flags_collect_4acf70 bildet je Typ die Maske +0xdc4 (Bit = Index des Sonderbefehls): Typ 120/121 hat
// 0x81 (Heal, Medevac), Typ 116/117 hat 0x242 (Repair, LayMines, DetonateMines). Hier
// stehen Heal und Repair, die Minen in game/mines.h, der Medevac in game/medevac.h.
// Wirkung: Nachricht 0x270 (Klasse 200, 0x413930, nur Typ 120/121) bzw. 0x271 (Klasse 213, 0x40b930) legt den Befehl
// 0xe bzw. 0xf mit der Reichweite 5 an; unit_command_update_424f70 geht bis auf 5 m (Ebene, 0x4230e0) heran und
// füllt Gesundheit (+0x84, 0x4231c0) um 10 je Sekunde bzw. Panzerung (+0x80, 0x423120) um 5 je Sekunde bis zum
// Höchstwert. Verbraucht wird nichts. Ziele ohne Bedarf nimmt die Liste nicht an (list_1f0_add_if_42c9c0); ein
// weiterer Befehl während der Behandlung hängt sein Ziel an die Liste an.
#pragma once

#include "game/events.h"
#include "game/units/damage.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace restta::game {

// Werte des Ereignisses SpecialCommand (a) wie ui::ingame::SpecialCommand::Heal und Repair; app prüft die Gleichheit.
inline constexpr int32_t kSpecialHeal = 4;
inline constexpr int32_t kSpecialRepair = 5;

inline constexpr float kTreatRange = 5.0f;       // Befehl +0x30 = 0x40a00000
inline constexpr double kHealPerSecond = 10.0;   // 0x55c3ec
inline constexpr double kRepairPerSecond = 5.0;  // 0x55c344

// Was dieser Typ behandeln kann: OrderKind::Heal (120, 121), OrderKind::Repair (116, 117), sonst nichts.
std::optional<units::OrderKind> treatment_of(units::TypeId type);

class SpecialistSystem {
public:
    struct Step {
        double seconds = 0.0;
        uint64_t tick = 0;
    };

    // Die Panzerung führt game::ProjectileSystem; die Engine reicht Lesen und Setzen herein.
    struct Armor {
        std::function<units::Vitals(const units::Unit&)> vitals;
        std::function<void(const units::Unit&, float)> set;
    };
    explicit SpecialistSystem(Armor armor) : armor_(std::move(armor)) {}

    // Points per second and the distance to treat from (mods); MovementSystem walks up to the same distance.
    void set_rates(float heal, float repair, float range) { heal_ = heal, repair_ = repair, range_ = range; }

    // Befehl des Spielers: Von actors nehmen die lebenden eigenen Einheiten der passenden Art ohne UnitScripted das
    // Ziel an, wenn es Bedarf hat. Rückgabe: Zahl dieser Einheiten.
    int command(units::UnitList& units, units::OrderKind kind, const std::vector<units::UnitId>& actors,
                units::UnitId target);

    // Je Tick: neue Ereignisse SpecialCommand (Heal, Repair; HUD und Autopilot) an die Auswahl bzw. e.unit geben,
    // danach die laufenden Behandlungen fortsetzen. Das Herangehen macht mission::MovementSystem. Endet die Behandlung
    // eines Ziels (voll, Abbruch, Tod), geht ein UnitHealed bzw. UnitRepaired mit der Summe der Punkte hinaus.
    void tick(units::UnitList& units, EventQueue& events, double seconds, uint64_t tick);

private:
    struct Treatment {
        units::UnitId patient = units::kNoUnit;
        units::OrderKind kind = units::OrderKind::Heal;
        float points = 0.0f;  // restored so far
    };
    void take_commands(units::UnitList& units, const EventQueue& events);
    void advance(units::UnitList& units, units::Unit& u, const Step& step, EventQueue& events);
    void report(units::UnitId healer, EventQueue& events);
    bool needs(const units::Unit& healer, const units::Unit& target, units::OrderKind kind) const;
    void treat(units::Unit& u, units::Unit& t, units::OrderKind kind, const Step& step);

    Armor armor_;
    float heal_ = static_cast<float>(kHealPerSecond), repair_ = static_cast<float>(kRepairPerSecond);
    float range_ = kTreatRange;
    // Zielliste je Behandler (+0x1f0 des Originals), vorn das laufende Ziel.
    std::unordered_map<units::UnitId, std::vector<units::UnitId>> queues_;
    std::unordered_map<units::UnitId, Treatment> treating_;  // per healer, until reported
    uint64_t cursor_ = 0;
    uint32_t serial_ = 0;
};

}  // namespace restta::game
