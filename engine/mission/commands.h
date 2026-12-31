// Befehle an Einheiten (Vorbereitung Welle 6, architektur.md 7; docs/engine/eingabe.md 3.8, oberflaeche.md 3.9,
// ki-missionen.md 3.4 Formationen).
//
// Eingefroren seit der Vorbereitung von Welle 6. Nur Header. Das HUD (ui/ingame: Knöpfe, Gesten, Tasten über
// input::Action) und Missionsskripte erzeugen einen Command und geben ihn an einen CommandSink. apply_command schreibt
// ihn als units::UnitOrder in die Einheiten und meldet je Einheit ein GameEvent OrderIssued; was der Befehl bewirkt,
// entscheiden die Systeme (Bewegung mission/move, Waffen game/weapons, KI ai/bug_ai), die die Aufträge lesen.
//
// Im Original laufen Befehle über das HUD (0x727 mit Befehlsbit, Objekt 0x5b7f08) und die Einheitenverwaltung
// (UNIMAN, Nachricht 0x24b für Formationen, formation_apply_492390); die Nummern stehen nur als Kommentar.
#pragma once

#include "game/events.h"
#include "game/ground_target.h"
#include "game/route.h"
#include "game/turrets.h"
#include "game/units/unit.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace restta::mission {

enum class CommandKind : uint8_t {
    Move,       // Einheiten zum Punkt point (Formation formation), Blick facing
    Attack,     // auf target; ohne target the enemy beside point, on bare ground nothing (docs/engine/attack-ground.md)
    Stop,       // anhalten ("Stop pressed", C1M1A 0x57ad98)
    Hold,       // Stellung halten
    Follow,     // target folgen
    Behaviour,  // Verhaltensmodus behaviour setzen (kein Auftrag)
    Weapon,     // Waffe in der Hand wechseln: Platz weapon (Nachricht 0x246, HUD weapon_1/2; kein Auftrag, seit der
                // Integration von Welle 9)
    Tech,       // tech item of slot weapon (0 or 1) at point or on target (game/tech.h); the first unit that has one
    Use,  // Geschütz: bemannen (game/turrets.h); sonst bedienbares Ziel (UnitUsable) benutzen: Klick auf ein Tor (seit
          // #3251, UnitUsed an das Skript)
    SetRoute,   // waypoints route for the soldiers, no order yet (0x21f)
    GotoRoute,  // walk the stored waypoints once (0x26a with 1)
    Patrol,     // walk them back and forth (0x26a with 0)
};

struct Command {
    CommandKind kind = CommandKind::Move;
    std::vector<game::units::UnitId> units;  // leer: alle gewählten Einheiten (UnitList::selected)
    vec3 point;
    game::units::UnitId target = game::units::kNoUnit;
    int formation = -1;  // 0..3, -1 = keine
    vec3 facing;         // Nullvektor = keine
    game::units::Behaviour behaviour = game::units::Behaviour::Normal;
    bool from_player = true;   // false: Skript; Spielerbefehle übergehen Einheiten mit UnitScripted
    int weapon = -1;           // CommandKind::Weapon: Waffenplatz 0 oder 1 (seit der Integration von Welle 9)
    std::vector<vec3> route;   // CommandKind::SetRoute
    bool attack_move = false;  // CommandKind::Move, see UnitOrder::attack_move
    bool from_mod = false;     // see UnitOrder::from_mod
};

class CommandSink {
public:
    CommandSink() = default;
    CommandSink(const CommandSink&) = default;
    CommandSink& operator=(const CommandSink&) = default;
    CommandSink(CommandSink&&) = default;
    CommandSink& operator=(CommandSink&&) = default;
    virtual ~CommandSink() = default;
    virtual void issue(const Command& cmd) = 0;
};

// Use: Kein Auftrag an Einheiten. Das Ziel bekommt die Nachricht 0x22f (UnitUsed), einmal, nur wenn es bedienbar ist;
// Benutzer ist die erste der Einheiten ids. Rückgabe 1 mit Nachricht, sonst 0.
inline int use_target(game::units::UnitList& units, game::units::UnitId target,
                      const std::vector<game::units::UnitId>& ids, game::EventQueue* events) {
    using namespace game::units;
    const Unit* t = units.find(target);
    if (!t || !t->alive() || !t->has(UnitUsable)) return 0;
    if (restta::game::is_turret(t->type)) {
        for (const UnitId id : ids) {
            Unit* u = units.find(id);
            if (!u || !u->alive() || u->has(UnitScripted) || u->held() || !restta::game::mans_turrets(u->type))
                continue;
            u->order = {};
            u->order.kind = OrderKind::Man;
            u->order.target = target;
            u->order.point = t->position;
            if (events) events->push(game::EventKind::OrderIssued, id, target, static_cast<int32_t>(u->order.kind), 0);
            return 1;
        }
        return 0;
    }
    if (events) events->push(game::EventKind::UnitUsed, t->id, ids.empty() ? kNoUnit : ids.front());
    return 1;
}

// Behaviour: no order, the mode of the unit changes.
inline void set_behaviour(game::units::Unit& u, game::units::Behaviour behaviour, game::EventQueue* events) {
    u.behaviour = behaviour;
    if (events) events->push(game::EventKind::ModeChanged, u.id, game::units::kNoUnit, static_cast<int32_t>(behaviour));
}

// Weapon: only an occupied slot; order and target stay (game::WeaponSystem reads Unit::active_weapon).
inline bool take_in_hand(game::units::Unit& u, int slot) {
    if (slot < 0 || slot >= game::units::kWeaponSlots ||
        u.weapons[static_cast<size_t>(slot)].type == game::units::kNoType)
        return false;
    u.active_weapon = slot;
    return true;
}

// Tech: the item decides whether an order follows (game::TechSystem); a booster leaves the running one.
inline bool send_tech(const game::units::Unit& u, const Command& cmd, uint32_t serial, game::EventQueue* events) {
    if (cmd.weapon < 0 || cmd.weapon >= game::units::kTechSlots) return false;
    const game::units::TechSlot& t = u.tech[static_cast<size_t>(cmd.weapon)];
    if (t.type == game::units::kNoType || t.used) return false;
    if (events) {
        game::GameEvent e;
        e.kind = game::EventKind::TechCommand;
        e.unit = u.id;
        e.other = cmd.target;
        e.a = cmd.weapon;
        e.b = static_cast<int32_t>(serial);
        e.pos = cmd.point;
        events->push(std::move(e));
    }
    return true;
}

// The order a command leaves in the unit; None for the commands that are no order.
inline game::units::OrderKind order_kind_of(CommandKind kind) {
    using game::units::OrderKind;
    switch (kind) {
        case CommandKind::Move:
            return OrderKind::Move;
        case CommandKind::Attack:
            return OrderKind::Attack;
        case CommandKind::Stop:
            return OrderKind::Stop;
        case CommandKind::Hold:
            return OrderKind::Hold;
        case CommandKind::Follow:
            return OrderKind::Follow;
        case CommandKind::Behaviour:
        case CommandKind::Weapon:
        case CommandKind::Use:
        case CommandKind::Tech:
        case CommandKind::SetRoute:
            break;
        case CommandKind::GotoRoute:
        case CommandKind::Patrol:
            return OrderKind::Move;
    }
    return OrderKind::None;
}

// Whether the unit takes the command. Under a shield dome (game/shield.h) there are no move and attack orders and no
// change of behaviour.
inline bool takes_command(const game::units::Unit& u, const Command& cmd) {
    if (!u.alive()) return false;
    if (cmd.from_player && (u.side != game::units::Side::Human || u.has(game::units::UnitScripted))) return false;
    return !u.held() || cmd.kind == CommandKind::Weapon;
}

// SetRoute, GotoRoute, Patrol: only soldiers carry waypoints. Returns whether the unit took it.
inline bool take_route(game::units::Unit& u, const Command& cmd, game::EventQueue* events) {
    if (u.kind != game::units::UnitKind::Soldier) return false;
    if (cmd.kind == CommandKind::SetRoute) {
        restta::game::set_route(u, cmd.route);
        return true;
    }
    if (!restta::game::start_route(u, cmd.kind == CommandKind::GotoRoute)) return false;
    if (events)
        events->push(game::EventKind::OrderIssued, u.id, game::units::kNoUnit, static_cast<int32_t>(u.order.kind), 0);
    return true;
}

// The commands that write no order: behaviour, weapon in hand, waypoints. nullopt: cmd is an order. Returns whether
// the unit took it.
inline std::optional<bool> apply_setting(game::units::Unit& u, const Command& cmd, game::EventQueue* events) {
    switch (cmd.kind) {
        case CommandKind::Behaviour:
            set_behaviour(u, cmd.behaviour, events);
            return true;
        case CommandKind::Weapon:
            return take_in_hand(u, cmd.weapon);
        case CommandKind::SetRoute:
        case CommandKind::GotoRoute:
        case CommandKind::Patrol:
            return take_route(u, cmd, events);
        default:
            return std::nullopt;
    }
}

// ORIGINAL: the attack command onto the ground means the enemy within 5 m; without one the click ends the command and
// nobody gets an order (command_buttons_update_4a98f0, 0x4aaab1). The command onto this enemy, or nullopt.
inline std::optional<Command> attack_beside(const game::units::UnitList& units, const Command& cmd) {
    const game::units::Unit* enemy = units.find(restta::game::enemy_near(units, cmd.point));
    if (!enemy) return std::nullopt;
    Command onto = cmd;
    onto.target = enemy->id;
    onto.point = enemy->position;
    return onto;
}

// The units a command is meant for: those it names, else the selection.
inline std::vector<game::units::UnitId> addressees(const game::units::UnitList& units, const Command& cmd) {
    return cmd.units.empty() ? units.selected() : cmd.units;
}

// apply_command for a command that is settled.
inline int give_command(game::units::UnitList& units, const Command& cmd, uint32_t serial, game::EventQueue* events) {
    using namespace game::units;
    int n = 0;
    for (const UnitId id : addressees(units, cmd)) {
        Unit* u = units.find(id);
        if (!u || !takes_command(*u, cmd)) continue;
        if (const std::optional<bool> took = apply_setting(*u, cmd, events)) {
            n += *took ? 1 : 0;
            continue;
        }
        if (cmd.kind == CommandKind::Tech) {
            if (send_tech(*u, cmd, serial, events)) return 1;  // one item for one click
            continue;
        }
        if (cmd.kind == CommandKind::Follow) u->route = {};  // guard forgets the waypoints (0x26c, 0x424f10)
        UnitOrder o;
        o.kind = order_kind_of(cmd.kind);
        o.point = cmd.point;
        o.target = cmd.target;
        o.formation = cmd.formation;
        o.facing = cmd.facing;
        o.serial = serial;
        o.attack_move = cmd.attack_move && o.kind == OrderKind::Move;
        o.from_mod = cmd.from_mod;
        u->order = o;
        if (events)
            events->push(game::EventKind::OrderIssued, id, cmd.target, static_cast<int32_t>(o.kind),
                         static_cast<int32_t>(serial));
        ++n;
    }
    return n;
}

// Schreibt den Befehl in die Aufträge der Einheiten. Übergangen werden tote, fehlende und (bei from_player) fremde
// oder vom Skript gelenkte Einheiten. serial zählt je Aufruf eins weiter (Wert im Auftrag). events: je Einheit
// OrderIssued bzw. bei Behaviour ModeChanged (nullptr: keine). Rückgabe: Zahl der Einheiten, die den Befehl bekamen.
inline int apply_command(game::units::UnitList& units, const Command& cmd, uint32_t& serial,
                         game::EventQueue* events = nullptr) {
    using namespace game::units;
    ++serial;
    if (cmd.kind == CommandKind::Use) return use_target(units, cmd.target, addressees(units, cmd), events);
    if (cmd.kind != CommandKind::Attack || cmd.target != kNoUnit) return give_command(units, cmd, serial, events);
    const std::optional<Command> onto = attack_beside(units, cmd);
    return onto ? give_command(units, *onto, serial, events) : 0;
}

// CommandSink, der direkt in eine UnitList schreibt (Engine und Tests).
class DirectCommandSink final : public CommandSink {
public:
    DirectCommandSink(game::units::UnitList& units, game::EventQueue* events) : units_(units), events_(events) {}
    void issue(const Command& cmd) override { last_count_ = apply_command(units_, cmd, serial_, events_); }
    uint32_t serial() const { return serial_; }
    int last_count() const { return last_count_; }

private:
    game::units::UnitList& units_;
    game::EventQueue* events_ = nullptr;
    uint32_t serial_ = 0;
    int last_count_ = 0;
};

}  // namespace restta::mission
