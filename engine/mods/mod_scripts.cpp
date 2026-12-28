#include "mods/mod_scripts.h"

#include "mods/script_set.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace restta::mods {
namespace {

using re::LuaValue;
using Args = std::vector<LuaValue>;
using game::units::Unit;
using game::units::UnitId;

constexpr double kTicksPerSecond = 30.0;  // logic ticks (core/clock.h)

struct ApiContext {
    ModMission& mission;
    uint64_t tick = 0;
};

// Die Einheit aus Argument 1; nullptr, wenn es sie nicht gibt (die Funktion liefert dann nil bzw. tut nichts).
Unit* unit_arg(ApiContext& c, const Args& a) {
    const int id = int_arg(a, 0);
    return id > 0 ? c.mission.units.find(static_cast<UnitId>(id)) : nullptr;
}

LuaValue of(int64_t v) {
    return LuaValue::make_int(v);
}
LuaValue of_bool(bool v) {
    return LuaValue::make_bool(v);
}
LuaValue of_real(float v) {
    return LuaValue::make_number(static_cast<double>(v));
}

template <typename Fn>
LuaValue with_unit(ApiContext& c, const Args& a, Fn&& fn) {
    Unit* u = unit_arg(c, a);
    return u ? fn(*u) : LuaValue();
}

// The platoon record of the unit in argument 1; nil for units without one (bugs, rescued civilians ...).
template <typename Fn>
LuaValue with_soldier(ApiContext& c, const Args& a, Fn&& fn) {
    const Unit* u = unit_arg(c, a);
    if (!u || !c.mission.soldiers || u->platoon_slot < 0) return LuaValue();
    const auto slot = static_cast<size_t>(u->platoon_slot);
    if (slot >= c.mission.soldiers->size() || !(*c.mission.soldiers)[slot]) return LuaValue();
    return fn(*(*c.mission.soldiers)[slot]);
}

const char* kind_name(game::units::UnitKind k) {
    constexpr const char* kNames[] = {"soldier", "bug", "vehicle", "structure", "object"};
    return kNames[static_cast<size_t>(k)];
}

// Geheilte bzw. abgezogene Punkte. Schaden tötet nie (mindestens 1 bleibt): Sterben mit Abschuss, Animation und
// Missionsregeln läuft nur über die Waffen.
LuaValue change_health(ApiContext& c, const Args& a, float sign) {
    const float amount = static_cast<float>(std::max(0.0, number_arg(a, 1)));
    return with_unit(c, a, [&](Unit& u) {
        if (!u.alive() || (sign < 0 && u.has(game::units::UnitInvulnerable))) return of_real(0);
        const float before = u.health;
        const float limit = sign > 0 ? std::max(u.max_health, before) : std::min(1.0f, before);
        u.health = sign > 0 ? std::min(before + amount, limit) : std::max(before - amount, limit);
        return of_real(std::fabs(u.health - before));
    });
}

LuaValue order(ApiContext& c, const Args& a, mission::Command cmd) {
    Unit* u = unit_arg(c, a);
    if (!u || !u->alive() || u->has(game::units::UnitScripted)) return of_bool(false);
    // Bugs take move, attack and stop (not attack_move), whatever their side; everything else only the player's units.
    const bool bug = u->kind == game::units::UnitKind::Bug;
    // A flying or leaping bug takes none: its flight does not follow orders.
    if (bug ? cmd.attack_move || u->airborne : u->side != game::units::Side::Human) return of_bool(false);
    if (bug) cmd.from_player = false, cmd.from_mod = true;
    cmd.units = {u->id};
    c.mission.commands.issue(cmd);
    return of_bool(true);
}

// The stat named in argument 2 of unit.modify and unit.modifier.
size_t stat_arg(const Args& a) {
    if (a.size() > 1 && a[1].type == LuaValue::Type::String)
        for (size_t i = 0; i < game::units::kUnitStats; ++i)
            if (a[1].text == game::units::kUnitStatNames[i]) return i;
    throw std::runtime_error("argument 2 must be accuracy, sight, speed, damage_dealt or damage_taken");
}

using ScreenPoint = std::pair<int, int>;

LuaValue screen_of(ApiContext& c, const Args& a, int ScreenPoint::* axis) {
    return with_unit(c, a, [&](Unit& u) {
        if (!c.mission.screen) return LuaValue();
        const auto p = c.mission.screen({u.position.x, u.position.y, u.position.z + u.height});
        return p ? of((*p).*axis) : LuaValue();
    });
}

constexpr ApiFunction<ApiContext> kApi[] = {
    {"game", "level", [](ApiContext& c, const Args&) { return LuaValue::make_text(c.mission.level); }},
    {"game", "tick", [](ApiContext& c, const Args&) { return of(static_cast<int64_t>(c.tick)); }},
    {"unit", "count", [](ApiContext& c, const Args&) { return of(static_cast<int64_t>(c.mission.units.size())); }},
    {"unit", "id",
     [](ApiContext& c, const Args& a) {
         const int wanted = int_arg(a, 0);
         int n = 0;
         UnitId found = game::units::kNoUnit;
         c.mission.units.for_each([&](Unit& u) {
             if (++n == wanted) found = u.id;
         });
         return found ? of(found) : LuaValue();
     }},
    {"unit", "type", [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of(u.type); }); }},
    {"unit", "kind",
     [](ApiContext& c, const Args& a) {
         return with_unit(c, a, [](Unit& u) { return LuaValue::make_text(kind_name(u.kind)); });
     }},
    {"unit", "side",
     [](ApiContext& c, const Args& a) {
         return with_unit(c, a, [](Unit& u) {
             return LuaValue::make_text(u.side == game::units::Side::Human ? "human" : "computer");
         });
     }},
    {"unit", "alive",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_bool(u.alive()); }); }},
    {"unit", "strike_team",
     [](ApiContext& c, const Args& a) {
         return with_unit(c, a, [](Unit& u) { return of_bool(u.has(game::units::UnitStrikeTeam)); });
     }},
    {"unit", "selected",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_bool(u.selected()); }); }},
    {"unit", "health",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_real(u.health); }); }},
    {"unit", "max_health",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_real(u.max_health); }); }},
    {"unit", "x",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_real(u.position.x); }); }},
    {"unit", "y",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_real(u.position.y); }); }},
    {"unit", "z",
     [](ApiContext& c, const Args& a) { return with_unit(c, a, [](Unit& u) { return of_real(u.position.z); }); }},
    {"unit", "screen_x", [](ApiContext& c, const Args& a) { return screen_of(c, a, &ScreenPoint::first); }},
    {"unit", "screen_y", [](ApiContext& c, const Args& a) { return screen_of(c, a, &ScreenPoint::second); }},
    {"unit", "heal", [](ApiContext& c, const Args& a) { return change_health(c, a, 1.0f); }},
    {"unit", "hurt", [](ApiContext& c, const Args& a) { return change_health(c, a, -1.0f); }},
    {"unit", "move",
     [](ApiContext& c, const Args& a) {
         mission::Command cmd;
         cmd.kind = mission::CommandKind::Move;
         Unit* u = unit_arg(c, a);
         cmd.point = {static_cast<float>(number_arg(a, 1)), static_cast<float>(number_arg(a, 2)),
                      u ? u->position.z : 0.0f};
         return order(c, a, cmd);
     }},
    {"unit", "attack",
     [](ApiContext& c, const Args& a) {
         mission::Command cmd;
         cmd.kind = mission::CommandKind::Attack;
         const int target = int_arg(a, 1);
         const Unit* t = target > 0 ? c.mission.units.find(static_cast<UnitId>(target)) : nullptr;
         if (!t || !t->alive()) return of_bool(false);
         cmd.target = t->id;
         cmd.point = t->position;
         return order(c, a, cmd);
     }},
    {"unit", "stop",
     [](ApiContext& c, const Args& a) {
         mission::Command cmd;
         cmd.kind = mission::CommandKind::Stop;
         return order(c, a, cmd);
     }},
    {"unit", "attack_move",
     [](ApiContext& c, const Args& a) {
         mission::Command cmd;
         cmd.kind = mission::CommandKind::Move;
         cmd.attack_move = true;
         Unit* u = unit_arg(c, a);
         cmd.point = {static_cast<float>(number_arg(a, 1)), static_cast<float>(number_arg(a, 2)),
                      u ? u->position.z : 0.0f};
         return order(c, a, cmd);
     }},
    {"unit", "modify",
     [](ApiContext& c, const Args& a) {
         const size_t stat = stat_arg(a);
         const float factor = std::clamp(static_cast<float>(number_arg(a, 2)), 0.0f, kMaxModFactor);
         const double seconds = std::clamp(number_arg(a, 3), 0.0, kMaxModFactorSeconds);
         Unit* u = unit_arg(c, a);
         if (!u || !u->alive()) return of_bool(false);
         const auto ticks = static_cast<uint32_t>(std::lround(seconds * kTicksPerSecond));
         // One factor per stat: a new call replaces the running one, so an aura can repeat it without stacking.
         u->factors.by_stat[stat] = ticks > 0 ? game::units::StatFactor{factor, ticks} : game::units::StatFactor{};
         return of_bool(true);
     }},
    {"unit", "modifier",
     [](ApiContext& c, const Args& a) {
         const size_t stat = stat_arg(a);
         return with_unit(c, a, [stat](Unit& u) { return of_real(u.factors.by_stat[stat].factor); });
     }},
    {"support", "airstrikes",
     [](ApiContext& c, const Args&) {
         return of(c.mission.support.air_strikes_left ? c.mission.support.air_strikes_left() : 0);
     }},
    {"support", "medevacs",
     [](ApiContext& c, const Args&) {
         return of(c.mission.support.medevacs_left ? c.mission.support.medevacs_left() : 0);
     }},
    {"support", "airstrike",
     [](ApiContext& c, const Args& a) {
         const float x = static_cast<float>(number_arg(a, 0));
         const float y = static_cast<float>(number_arg(a, 1));
         const int caller = a.size() > 2 && a[2].type != LuaValue::Type::Nil ? int_arg(a, 2) : 0;
         if (!c.mission.support.air_strike || caller < 0) return of_bool(false);
         return of_bool(c.mission.support.air_strike(static_cast<UnitId>(caller), x, y));
     }},
    {"support", "medevac",
     [](ApiContext& c, const Args& a) {
         const int body = int_arg(a, 0);
         if (!c.mission.support.medevac || body <= 0) return of_bool(false);
         return of_bool(c.mission.support.medevac(static_cast<UnitId>(body)));
     }},
    {"soldier", "rank",
     [](ApiContext& c, const Args& a) {
         return with_soldier(
             c, a, [&c](const auto& s) { return of(game::units::career_rank(s.rank, s.mod_data, c.mission.career)); });
     }},
    {"soldier", "level",
     [](ApiContext& c, const Args& a) { return with_soldier(c, a, [](const auto& s) { return of(s.level); }); }},
    {"soldier", "experience",
     [](ApiContext& c, const Args& a) { return with_soldier(c, a, [](const auto& s) { return of(s.experience); }); }},
    {"soldier", "kills",
     [](ApiContext& c, const Args& a) { return with_soldier(c, a, [](const auto& s) { return of(s.kills); }); }},
    {"soldier", "missions",
     [](ApiContext& c, const Args& a) { return with_soldier(c, a, [](const auto& s) { return of(s.missions); }); }},
    {"soldier", "award",
     [](ApiContext& c, const Args& a) {
         const int n = int_arg(a, 1);
         return with_soldier(c, a, [n](const auto& s) {
             return n >= 1 && n <= game::units::kAwardCount ? of(s.awards[static_cast<size_t>(n - 1)]) : LuaValue();
         });
     }},
    {"soldier", "equipment",
     [](ApiContext& c, const Args& a) {
         const int n = int_arg(a, 1);
         return with_soldier(c, a, [n](const auto& s) {
             if (n < 1 || n > game::units::kPlaceCount) return LuaValue();
             const auto item = s.item(n - 1);
             if (game::units::is_mod_item(item))
                 return LuaValue::make_text(std::string(game::units::mod_item_key(item)));
             return item == game::units::kNoType ? LuaValue() : of(item);
         });
     }},
    {"soldier", "slot",
     [](ApiContext& c, const Args& a) {
         return with_unit(c, a, [](Unit& u) { return u.platoon_slot >= 0 ? of(u.platoon_slot + 1) : LuaValue(); });
     }},
};

}  // namespace

std::vector<std::string> mod_api_names() {
    std::vector<std::string> out = ui_api_names();
    for (const ApiFunction<ApiContext>& f : kApi) out.push_back(std::string(f.table) + "." + f.name);
    for (std::string& name : store_function_names()) out.push_back(std::move(name));
    return out;
}

struct ModScripts::Impl {
    ModMission mission;
    ModUi ui;
    ApiContext context;
    std::vector<std::unique_ptr<UiContext>> ui_contexts;  // one per machine
    std::unique_ptr<ScriptSet> scripts;
    uint64_t cursor = 0;

    Impl(const ModSet& set, ModMission m, uint32_t seed) : mission(std::move(m)), context{mission} {
        scripts = std::make_unique<ScriptSet>(set, seed, [this](ScriptSet::Script& s) { add_api(s); });
    }

    // store.soldier takes a unit id; the values are kept by the slot the soldier has in the file.
    StoreAccess store_access() {
        return {[this] { return mission.save; },
                {},
                [this](int id) {
                    const Unit* u = id > 0 ? mission.units.find(static_cast<UnitId>(id)) : nullptr;
                    if (!u || !mission.soldiers || u->platoon_slot < 0) return -1;
                    const auto slot = static_cast<size_t>(u->platoon_slot);
                    if (slot >= mission.soldiers->size() || !(*mission.soldiers)[slot]) return -1;
                    return (*mission.soldiers)[slot]->slot;
                }};
    }

    void add_api(ScriptSet::Script& s) {
        for (const ApiFunction<ApiContext>& f : kApi) {
            auto call = f.call;
            s.host->add_function(f.table, f.name, [this, call](const Args& a) { return call(context, a); });
        }
        ui_contexts.push_back(std::make_unique<UiContext>(UiContext{ui, s.folder, {}, {}, mission.hud_scale}));
        if (mission.screen_size) {
            ui_contexts.back()->width = [this] { return mission.screen_size().first; };
            ui_contexts.back()->height = [this] { return mission.screen_size().second; };
        }
        add_ui_functions(*s.host, *ui_contexts.back());
        add_store_functions(*s.host, s.folder, store_access());
    }

    void emit(const char* event, const Args& args) const { scripts->emit(event, args); }

    void dispatch(const game::GameEvent& e) const {
        using K = game::EventKind;
        switch (e.kind) {
            case K::UnitCreated:
                return emit("on_unit_created", {of(e.unit)});
            case K::UnitDamaged:
                return emit("on_unit_damaged", {of(e.unit), of(e.other), of_real(e.value)});
            case K::UnitKilled:
                return emit("on_unit_killed", {of(e.unit), of(e.other), of(e.a)});
            case K::WeaponFired:
                return emit("on_weapon_fired", {of(e.unit), of(e.b)});
            case K::UnitHealed:
                return emit("on_unit_healed", {of(e.unit), of(e.other), of_real(e.value)});
            case K::UnitRepaired:
                return emit("on_unit_repaired", {of(e.unit), of(e.other), of_real(e.value)});
            case K::TechUsed:
                return emit("on_equipment_used", {of(e.unit), of(e.a)});
            default:
                return;
        }
    }
};

ModScripts::ModScripts(const ModSet& set, ModMission mission, uint32_t seed)
    : impl_(std::make_unique<Impl>(set, std::move(mission), seed)) {}

ModScripts::~ModScripts() = default;

void ModScripts::mission_start() {
    impl_->emit("on_mission_start", {LuaValue::make_text(impl_->mission.level)});
}

void ModScripts::after_tick(const game::EventQueue& events, uint64_t tick) {
    impl_->context.tick = tick;
    // Before the handlers: a factor set in this tick holds for its full time.
    impl_->mission.units.for_each([](Unit& u) {
        for (game::units::StatFactor& f : u.factors.by_stat) {
            if (f.ticks == 0) continue;
            --f.ticks;
            if (f.ticks == 0) f.factor = 1.0f;
        }
    });
    impl_->ui.begin_tick();
    events.read(impl_->cursor, [this](const game::GameEvent& e) { impl_->dispatch(e); });
    impl_->emit("on_tick", {of(static_cast<int64_t>(tick))});
}

void ModScripts::mission_end(const std::string& outcome, int soldiers_lost, int enemies_killed) {
    impl_->emit("on_mission_end", {LuaValue::make_text(outcome), of(soldiers_lost), of(enemies_killed)});
}

void ModScripts::key(const std::string& name) {
    impl_->emit("on_key", {LuaValue::make_text(name)});
}

const std::vector<ModDraw>& ModScripts::draws() const {
    return impl_->ui.draws();
}

ModUi& ModScripts::ui() {
    return impl_->ui;
}

size_t ModScripts::running() const {
    return impl_->scripts->running();
}

size_t ModScripts::stopped() const {
    return impl_->scripts->stopped();
}

const std::vector<std::string>& ModScripts::messages() const {
    return impl_->scripts->messages();
}

const std::vector<std::string>& ModScripts::output() const {
    return impl_->scripts->output();
}

}  // namespace restta::mods
