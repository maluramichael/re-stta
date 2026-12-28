#include "mods/mod_scripts.h"

#include "core/log.h"
#include "re/lua_host.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <stdexcept>

namespace restta::mods {
namespace {

using re::LuaValue;
using Args = std::vector<LuaValue>;
using game::units::Unit;
using game::units::UnitId;

constexpr double kTicksPerSecond = 30.0;  // logic ticks (core/clock.h)

struct ApiContext {
    ModMission& mission;
    std::vector<ModDraw>& draws;
    uint64_t tick = 0;
};

double number_arg(const Args& a, size_t i) {
    if (i < a.size() && a[i].type == LuaValue::Type::Integer) return static_cast<double>(a[i].integer);
    if (i < a.size() && a[i].type == LuaValue::Type::Number && std::isfinite(a[i].number)) return a[i].number;
    throw std::runtime_error("argument " + std::to_string(i + 1) + " must be a number");
}

int int_arg(const Args& a, size_t i) {
    return static_cast<int>(std::clamp(number_arg(a, i), -1e9, 1e9));
}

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
    if (!u || !u->alive() || u->side != game::units::Side::Human || u->has(game::units::UnitScripted))
        return of_bool(false);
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

// UTF-8 nach cp1252 (die Schrift des Spiels): bis U+00FF derselbe Code, alles andere '?'.
std::string font_text(const std::string& utf8) {
    std::string out;
    for (size_t i = 0; i < utf8.size() && out.size() < kMaxModTextBytes;) {
        const auto c = static_cast<unsigned char>(utf8[i++]);
        if (c < 0x80) {
            out += static_cast<char>(c);
            continue;
        }
        unsigned code = c & 0x1f;
        if ((c & 0xe0) == 0xc0 && i < utf8.size()) code = (code << 6) | (static_cast<unsigned char>(utf8[i]) & 0x3f);
        out += (c & 0xe0) == 0xc0 && code < 0x100 ? static_cast<char>(code) : '?';
        while (i < utf8.size() && (static_cast<unsigned char>(utf8[i]) & 0xc0) == 0x80) ++i;
    }
    return out;
}

struct ApiFunction {
    const char* table;
    const char* name;
    LuaValue (*call)(ApiContext& c, const Args& a);
};

constexpr ApiFunction kApi[] = {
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
     [](ApiContext& c, const Args& a) { return with_soldier(c, a, [](const auto& s) { return of(s.rank); }); }},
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
             if (n < 1 || n > game::units::kEquipmentSlots) return LuaValue();
             const auto item = s.equipment[static_cast<size_t>(n - 1)];
             return item == game::units::kNoType ? LuaValue() : of(item);
         });
     }},
    {"ui", "text",
     [](ApiContext& c, const Args& a) {
         if (a.size() < 3 || a[2].type != LuaValue::Type::String)
             throw std::runtime_error("argument 3 must be a string");
         if (c.draws.size() < kMaxModDraws)
             c.draws.push_back({false, int_arg(a, 0), int_arg(a, 1), 0, 0, 0.0f, font_text(a[2].text)});
         return LuaValue();
     }},
    {"ui", "bar",
     [](ApiContext& c, const Args& a) {
         const float fraction = static_cast<float>(std::clamp(number_arg(a, 4), 0.0, 1.0));
         if (c.draws.size() < kMaxModDraws)
             c.draws.push_back({true, int_arg(a, 0), int_arg(a, 1), int_arg(a, 2), int_arg(a, 3), fraction, {}});
         return LuaValue();
     }},
    {"ui", "width",
     [](ApiContext& c, const Args&) { return c.mission.screen_size ? of(c.mission.screen_size().first) : of(640); }},
    {"ui", "height",
     [](ApiContext& c, const Args&) { return c.mission.screen_size ? of(c.mission.screen_size().second) : of(480); }},
};

}  // namespace

std::vector<std::string> mod_api_names() {
    std::vector<std::string> out;
    for (const ApiFunction& f : kApi) out.push_back(std::string(f.table) + "." + f.name);
    return out;
}

struct ModScripts::Impl {
    struct Script {
        std::string name;
        uint32_t state = 1;  // xorshift32 für engine.random
        std::unique_ptr<re::LuaHost> host;
    };

    ModMission mission;
    std::vector<ModDraw> draws;
    ApiContext context;
    std::vector<std::unique_ptr<Script>> scripts;
    std::vector<std::string> messages, output;
    size_t failed = 0;
    uint64_t cursor = 0;

    explicit Impl(ModMission m) : mission(std::move(m)), context{mission, draws} {}

    void note(const std::string& text) {
        messages.push_back(text);
        log::warn("Mod-Skript: %s", text.c_str());
    }

    void add(const ModInfo& mod, uint32_t seed) {
        auto script = std::make_unique<Script>();
        Script* s = script.get();
        s->name = mod.name;
        s->state = seed != 0 ? seed : 0x9e3779b9u;
        re::LuaHostOptions o;
        o.name = mod.name;
        o.api_version = kLuaApiVersion;
        o.known_events.assign(std::begin(kModEvents), std::end(kModEvents));
        o.random = [s]() {
            s->state ^= s->state << 13;
            s->state ^= s->state >> 17;
            s->state ^= s->state << 5;
            return s->state;
        };
        o.log = [this, s](const std::string& line) {
            if (output.size() < 1000) output.push_back(s->name + ": " + line);
            log::info("Mod %s: %s", s->name.c_str(), line.c_str());
        };
        o.report = [this, s](const re::LuaReport& r) {
            const char* what = r.kind == re::LuaFault::InstructionLimit ? "instruction limit exceeded"
                               : r.kind == re::LuaFault::MemoryLimit    ? "memory limit exceeded"
                                                                        : "error";
            note(s->name + " stopped (" + what + ", " + r.where + "): " + r.message);
        };
        s->host = std::make_unique<re::LuaHost>(std::move(o));
        if (s->host->usable()) {
            for (const ApiFunction& f : kApi) {
                auto call = f.call;
                s->host->add_function(f.table, f.name, [this, call](const Args& a) { return call(context, a); });
            }
            s->host->load_script(mod.script, mod.source);
        }
        scripts.push_back(std::move(script));
    }

    void emit(const char* event, const Args& args) {
        for (const auto& s : scripts)
            if (s->host->usable() && s->host->handler_count(event) > 0) (void)s->host->emit(event, args);
    }

    void dispatch(const game::GameEvent& e) {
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
    : impl_(std::make_unique<Impl>(std::move(mission))) {
    // Der unterste Mod zuerst: der oberste (der bei Dateien gewinnt) kommt bei jedem Ereignis zuletzt an die Reihe.
    for (size_t k = set.mods.size(); k-- > 0;) {
        const ModInfo& mod = set.mods[k];
        if (mod.script.empty()) continue;
        if (!mod.script_ok) {
            ++impl_->failed;
            impl_->note(mod.name + ": " + mod.note);
            continue;
        }
        impl_->add(mod, seed * 2654435761u + static_cast<uint32_t>(k + 1) * 40503u);
    }
}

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
    impl_->draws.clear();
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
    return impl_->draws;
}

size_t ModScripts::running() const {
    return static_cast<size_t>(
        std::count_if(impl_->scripts.begin(), impl_->scripts.end(), [](const auto& s) { return s->host->usable(); }));
}

size_t ModScripts::stopped() const {
    return impl_->failed + (impl_->scripts.size() - running());
}

const std::vector<std::string>& ModScripts::messages() const {
    return impl_->messages;
}

const std::vector<std::string>& ModScripts::output() const {
    return impl_->output;
}

}  // namespace restta::mods
