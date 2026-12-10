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
// Benutzen: 0x23b kommt aus dem Angriffsbefehl des Spielers mit der Bombe in der Hand (Waffe wählen, "attack", Ziel
// oder Boden); die Lage des Ziels spielt keine Rolle, die Bombe bleibt beim Träger.
//
// Abbildung auf die Engine: gelegt = NovaBomb mit b = 0, gezündet = b = 1 (a = Typ, unit = Träger, pos = Lage). Das
// System liest den Auftrag der Einheiten (OrderKind::Attack mit der Bombe in der Hand: eine Bombe, dann ist der Auftrag
// erledigt) und aus der Warteschlange die Marken
//   kSignalNovaBombHold        a = 1: die Bomben dieses Einsatzes zünden nicht (C3M7, "die Mission antwortet 1")
//   kSignalNovaBombStock       unit hat a Bomben (C3M7, solange die Engine die Pflichtzahl nicht ausrüstet)
// Es liest bewusst kein WeaponFired: Die Waffen kennen den Typ 0xc4 nicht und schießen mit ihm wie mit einem Gewehr von
// selbst auf jeden Gegner in 150 m (HP 0, ohne Schaden), und auf den Boden schießen sie gar nicht. Darum in Phase C vor
// den Waffen aufrufen.
//
// ABWEICHUNG: Vorrat. Im Original ist jede Bombe ein eigener Gegenstand. Die Engine kennt nur Waffenplätze (13.23): Ein
// Platz mit Vorrat (WeaponState::ammo >= 0) zählt die Bomben selbst, ein Platz ohne Vorrat (-1) ist ein Gegenstand,
// also eine Bombe. Das Modell und das Hindernis im Wegnetz (net_object_add_489930, 4 m) sind nicht nachgebildet.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/soldier.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <map>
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
inline constexpr std::string_view kSignalNovaBombStock = "nova_bomb_stock";

// Unbenutzte Bomben einer Einheit nach ihren Waffenplätzen (count_type_c4_to_2a8_4e6910 zählt Gegenstände): Vorrat des
// Platzes, ohne Vorrat eine.
inline int nova_bombs_carried(const units::Unit& u) {
    int n = 0;
    for (const units::WeaponState& w : u.weapons)
        if (w.type == kNovaBombType) n += w.ammo < 0 ? 1 : w.ammo;
    return n;
}

// Hält die Einheit die Bombe in der Hand (Unit::active_weapon, Waffenwahl des Spielers)?
inline bool nova_bomb_in_hand(const units::Unit& u) {
    return u.active_weapon >= 0 && u.active_weapon < units::kWeaponSlots &&
           u.weapons[static_cast<size_t>(u.active_weapon)].type == kNovaBombType;
}

// Waffenplätze der Laufzeiteinheit eines Soldaten: Plätze 0 und 1 seiner Ausrüstung. Die Einheit hat keine
// Technikplätze, darum kommt eine Nova-Bombe aus Platz 2 oder 3 in einen Waffenplatz, den leeren ersten, sonst den
// zweiten (ABWEICHUNG: im Original bleiben beide Waffen). Zwei Bomben eines Soldaten werden ein Platz; die fehlenden
// ergänzt C3M7 beim Create.
inline std::array<units::TypeId, 2> runtime_weapons(const units::Soldier& s) {
    std::array<units::TypeId, 2> w{s.equipment[0], s.equipment[1]};
    if (s.equipment[2] == kNovaBombType || s.equipment[3] == kNovaBombType)
        w[w[0] == units::kNoType ? 0 : 1] = kNovaBombType;
    return w;
}

// Ein Treffer der Explosion, Argumente für fn_4a5280.
struct NovaBombHit {
    units::UnitId target = units::kNoUnit;
    units::UnitId owner = units::kNoUnit;  // Träger beim Legen
    vec3 center;                           // Lage der Bombe
    float distance = 0.0f;                 // Lage des Ziels plus 2 m zur Bombe
    vec3 direction{0.0f, 0.0f, 1.0f};
};

class NovaBombSystem {
public:
    // Schaden eines Treffers (in der Engine ProjectileSystem::apply_damage mit der Quelle kNovaBombType).
    using Damage =
        std::function<void(units::UnitList& units, EventQueue& events, const NovaBombHit& hit, uint64_t tick)>;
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

    // Legt eine Bombe an der Lage der Einheit (Nachricht 0x23b des Gegenstands). false ohne lebende Einheit mit
    // unbenutzter Bombe.
    bool lay(units::UnitList& units, EventQueue& events, units::UnitId unit, uint64_t tick);

    // Je Tick (Phase C, vor den Waffen): Marken lesen, Angriffsbefehle mit der Bombe in der Hand ausführen, fällige
    // Bomben zünden.
    void tick(units::UnitList& units, EventQueue& events, uint64_t tick);

    bool held() const { return held_; }
    int laid() const { return laid_; }
    int detonated() const { return detonated_; }
    const std::vector<Pending>& pending() const { return pending_; }

    std::vector<std::string> debug_lines() const;
    void register_debug(debug::Registry& registry);

private:
    // Eine Bombe aus dem Vorrat des Trägers nehmen: false, wenn keine mehr da ist.
    bool take(units::Unit& u);
    void use_ordered(units::UnitList& units, EventQueue& events, uint64_t tick);
    void detonate(units::UnitList& units, EventQueue& events, const Pending& bomb, uint64_t tick);

    Damage damage_;
    Sound sound_;
    std::vector<Pending> pending_;
    std::map<units::UnitId, int> left_;  // Vorrat der Träger, deren Plätze ihn nicht zählen
    uint64_t cursor_ = 0;
    bool held_ = false;
    int laid_ = 0;
    int detonated_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game
