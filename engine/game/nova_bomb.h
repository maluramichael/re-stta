// Nova-Bombe als System (Paket w10-kapitel23, Entscheidung 13.73): erzeugt game::EventKind::NovaBomb für die Skripte
// von C3M1 und C3M7.
//
// Gelesen am Decompilat (Nvidia-Stand): Die Bombe ist ein Gegenstand der Klasse 0xe4 (table_entry_e4_novabomb_464270,
// Typ 0xc4 ST_UNIT_TYPE_TECH_NOVABOMB) in der Ausrüstung eines Soldaten, Nachrichtenfunktion fn_4642e0:
//   0x23b benutzen: nur einmal je Gegenstand; merkt die Lage des Trägers, stellt das Modell Export/Pows/novabomb.pow
//         auf den Boden und fragt die Mission mit 0x1c13. Antwortet sie 0, läuft ein Zeitgeber von 5000 ms; sonst geht
//         sofort 0x930 mit 0xc4 und der Lage an die Missionssteuerung, und die Bombe zündet nie. C3M7 antwortet 1
//         (entry_1c_message_4e5600), C3M1 hat dafür keinen Fall.
//   6     Zeitgeber: fn_4a5280 an jeder Einheit der Liste +0xf0 mit Abstand und Richtung zur Lage plus 2 m (0x55c358),
//         Ton 0x2b6, Wackeln der Kamera (0x637), danach 0x930 mit 0xc4.
// Mit den Werten der Installation (st_db_attr.txt Zeile 196: HP 0, ARM 0, RANGE 150) rechnet fn_4a5280 damit keinen
// Schaden; das System reicht die Treffer trotzdem an den Schadensweg weiter (set_damage), damit andere Werte wirken.
//
// Benutzen: 0x23b vom Soldaten, sobald er auf 2 m am angeklickten Punkt ist (game/tech.h); die Bombe liegt dann an
// seiner Lage.
//
// Abbildung auf die Engine: gelegt = NovaBomb mit b = 0, gezündet = b = 1 (a = Typ, unit = Träger, pos = Lage). Das
// System liest aus der Warteschlange die Marke
//   kSignalNovaBombHold        a = 1: die Bomben dieses Einsatzes zünden nicht (C3M7, "die Mission antwortet 1")
// ABWEICHUNG: das Hindernis im Wegnetz (net_object_add_489930, 4 m) ist nicht nachgebildet.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game {

inline constexpr units::TypeId kNovaBombType = 0xc4;  // ST_UNIT_TYPE_TECH_NOVABOMB (196)
inline constexpr int32_t kNovaBombLaid = 0;           // NovaBomb::b
inline constexpr int32_t kNovaBombDetonated = 1;
// timer_ms_add_e0_537530 mit 5000 ms in fn_4642e0; die Logik tickt fest mit 30 Hz (13.2).
inline constexpr uint64_t kNovaBombFuseTicks = 150;
// RANGE der Zeile 196; dass die Liste +0xf0 die Einheiten in diesem Umkreis sind, ist vermutet (wie bei der Granate).
inline constexpr float kNovaBombRadius = 150.0f;
inline constexpr float kNovaBombHeight = 2.0f;  // 0x55c358
inline constexpr int kNovaBombSound = 0x2b6;

inline constexpr std::string_view kSignalNovaBombHold = "nova_bomb_hold";

// Unbenutzte Bomben einer Einheit in ihren Technikplätzen (count_type_c4_to_2a8_4e6910 zählt Gegenstände).
inline int nova_bombs_carried(const units::Unit& u) {
    int n = 0;
    for (const units::TechSlot& t : u.tech)
        if (t.type == kNovaBombType && !t.used) ++n;
    return n;
}

// Ein Treffer im Umkreis (Explosion der Bombe, Wolke des Nervengases), Argumente für fn_4a5280.
struct AreaHit {
    units::UnitId target = units::kNoUnit;
    units::UnitId owner = units::kNoUnit;  // wer den Gegenstand benutzt hat
    units::TypeId source = kNovaBombType;
    vec3 center;            // Lage der Bombe bzw. Wolke
    float distance = 0.0f;  // Bombe: Lage des Ziels plus 2 m zur Bombe
    vec3 direction{0.0f, 0.0f, 1.0f};
};

class NovaBombSystem {
public:
    // Schaden eines Treffers (in der Engine ProjectileSystem::apply_damage mit der Quelle kNovaBombType).
    using Damage = std::function<void(units::UnitList& units, EventQueue& events, const AreaHit& hit, uint64_t tick)>;
    using Sound = std::function<void(int effect, vec3 position)>;

    struct Pending {
        units::UnitId owner = units::kNoUnit;
        vec3 position;
        uint64_t due = 0;  // Tick der Zündung
    };

    // Mit aktivem Debug-Register meldet der Konstruktor den Befehl "nova" an.
    NovaBombSystem();
    NovaBombSystem(const NovaBombSystem&) = delete;
    NovaBombSystem& operator=(const NovaBombSystem&) = delete;
    NovaBombSystem(NovaBombSystem&&) = delete;
    NovaBombSystem& operator=(NovaBombSystem&&) = delete;
    ~NovaBombSystem() = default;

    void set_damage(Damage damage) { damage_ = std::move(damage); }
    void set_sound(Sound sound) { sound_ = std::move(sound); }
    void set_radius(float metres) { radius_ = metres; }  // mods

    // Legt eine Bombe an der Lage der Einheit (Nachricht 0x23b des Gegenstands). false ohne lebende Einheit mit
    // unbenutzter Bombe.
    bool lay(units::UnitList& units, EventQueue& events, units::UnitId unit, uint64_t tick);

    // Je Tick (Phase C, nach TechSystem): Marken lesen, fällige Bomben zünden.
    void tick(units::UnitList& units, EventQueue& events, uint64_t tick);

    bool held() const { return held_; }
    int laid() const { return laid_; }
    int detonated() const { return detonated_; }
    const std::vector<Pending>& pending() const { return pending_; }
    const std::vector<vec3>& lying() const { return lying_; }  // held bombs (C3M7): stay where they were laid

    std::vector<std::string> debug_lines() const;
    void register_debug(debug::Registry& registry);

private:
    void detonate(units::UnitList& units, EventQueue& events, const Pending& bomb, uint64_t tick);

    Damage damage_;
    Sound sound_;
    std::vector<Pending> pending_;
    std::vector<vec3> lying_;
    uint64_t cursor_ = 0;
    float radius_ = kNovaBombRadius;
    bool held_ = false;
    int laid_ = 0;
    int detonated_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game
