// Special commands of the autopilot that a player gives with a key and a click: micro rockets, mines, the shields and
// the psychic powers.
#include "mission/autopilot.h"

#include "core/files.h"
#include "game/micro_rockets.h"
#include "game/mines.h"
#include "game/psychic.h"
#include "game/shield.h"
#include "game/spycam.h"

#include <string>

namespace restta::mission {

namespace units = game::units;
using units::Unit;
using units::UnitId;

namespace {

constexpr const char* kSpecialUsage =
    "order microrockets ZIEL|X,Y, order mines X,Y, order detonate, order shield, order sense, order control ZIEL, "
    "order shadow, order spycam";

// How many of the selection can take the command; unit is the last of them, the sender of the event.
template <class Fits>
int fitting(const units::UnitList& list, UnitId& unit, Fits fits) {
    int n = 0;
    for (const UnitId s : list.selected()) {
        const Unit* u = list.find(s);
        if (!u || !u->alive() || u->has(units::UnitScripted) || !fits(u->type)) continue;
        unit = s;
        ++n;
    }
    return n;
}

}  // namespace

// Micro rockets like key Y and a click on a figure or on the ground: the event of the HUD for the selected Marauders,
// game::MicroRocketSystem does the rest.
debug::Outcome Autopilot::microrockets(const debug::Args& args, debug::Output& out) {
    if (args.size() != 2) return debug::Outcome::failed(kSpecialUsage);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialMicroRockets;
    e.b = 1;
    if (args[1].find(':') == std::string::npos) {
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("order microrockets: " + p.error());
        e.pos = *p;
    } else {
        std::string why;
        const Result<UnitId> id = target(args[1], why);
        if (!id) return debug::Outcome::failed("order microrockets: " + id.error());
        if (*id == units::kNoUnit) {
            out.line("ziel: - (" + why + ")");
            return debug::Outcome::done();
        }
        e.other = *id;
    }
    if (locked(out)) return debug::Outcome::done();
    const int n = fitting(units_, e.unit, game::fires_rockets);
    out.line("befehl: mikroraketen");
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// Mines like key L and a click on the ground, or key D: the event of the HUD for the selected Combat Engineers,
// game::MineSystem does the rest.
debug::Outcome Autopilot::mines(const debug::Args& args, debug::Output& out) {
    const bool lay = files::iequals(args[0], "mines");
    if (args.size() != (lay ? 2u : 1u)) return debug::Outcome::failed(kSpecialUsage);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = lay ? game::kSpecialLayMines : game::kSpecialDetonateMines;
    e.b = 1;
    if (lay) {
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("order mines: " + p.error());
        e.pos = *p;
    }
    if (locked(out)) return debug::Outcome::done();
    const int n = fitting(units_, e.unit, game::lays_mines);
    out.line(lay ? "befehl: minen legen" : "befehl: minen zünden");
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// The shield domes like key Q: the event of the HUD for the selected command suits and psychics, game::ShieldSystem
// does the rest.
debug::Outcome Autopilot::shield(const debug::Args& args, debug::Output& out) {
    if (args.size() != 1) return debug::Outcome::failed(kSpecialUsage);
    if (locked(out)) return debug::Outcome::done();
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialPowerShield;
    e.b = 1;
    const int n = fitting(units_, e.unit,
                          [](units::TypeId t) { return game::raises_power_shield(t) || game::raises_force_shield(t); });
    out.line("befehl: schild");
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// Sense bug, control mind and psychic shadow like the keys Ctrl+E, K (and a click on a figure) and J: the event of
// the HUD for the selected psychics, game::PsychicSystem does the rest.
debug::Outcome Autopilot::psychic(const debug::Args& args, debug::Output& out) {
    const bool control = files::iequals(args[0], "control");
    if (args.size() != (control ? 2u : 1u)) return debug::Outcome::failed(kSpecialUsage);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = files::iequals(args[0], "sense") ? game::kSpecialSenseBug : game::kSpecialPsychicShadow;
    e.b = 1;
    if (control) {
        e.a = game::kSpecialControlMind;
        std::string why;
        const Result<UnitId> id = target(args[1], why);
        if (!id) return debug::Outcome::failed("order control: " + id.error());
        if (*id == units::kNoUnit) {
            out.line("ziel: - (" + why + ")");
            return debug::Outcome::done();
        }
        e.other = *id;
    }
    if (locked(out)) return debug::Outcome::done();
    const int n = fitting(units_, e.unit, game::is_psychic);
    out.line("befehl: " + args[0]);
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// The spy cam like key E: the event of the HUD for a selected scout, a second one takes it back.
debug::Outcome Autopilot::spycam(const debug::Args& args, debug::Output& out) {
    if (args.size() != 1) return debug::Outcome::failed(kSpecialUsage);
    if (locked(out)) return debug::Outcome::done();
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialSpyCam;
    e.b = 1;
    const int n = fitting(units_, e.unit, game::carries_spy_cam);
    out.line("befehl: spionagekamera");
    out.print("einheiten: %d", n ? 1 : 0);
    if (n) events_.push(std::move(e));
    return debug::Outcome::done();
}

}  // namespace restta::mission
