// Debug-Befehle der Einheiten des Einsatzes (mission/unit_debug.h).
#include "mission/unit_debug.h"

#include "render/projection.h"
#include "render/scene_state.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace restta::mission {

using game::units::kNoType;
using game::units::Side;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitList;

std::string_view unit_kind_name(UnitKind kind) {
    switch (kind) {
        case UnitKind::Soldier:
            return "soldat";
        case UnitKind::Bug:
            return "bug";
        case UnitKind::Vehicle:
            return "fahrzeug";
        case UnitKind::Structure:
            return "struktur";
        case UnitKind::Object:
            return "objekt";
    }
    return "?";
}

std::string_view side_name(Side side) {
    return side == Side::Human ? "mensch" : "computer";
}

std::string_view order_name(game::units::OrderKind kind) {
    switch (kind) {
        case game::units::OrderKind::None:
            return "keiner";
        case game::units::OrderKind::Move:
            return "bewegen";
        case game::units::OrderKind::Attack:
            return "angreifen";
        case game::units::OrderKind::Stop:
            return "halt";
        case game::units::OrderKind::Hold:
            return "halten";
        case game::units::OrderKind::Follow:
            return "folgen";
        case game::units::OrderKind::Heal:
            return "heilen";
        case game::units::OrderKind::Repair:
            return "reparieren";
        case game::units::OrderKind::LayMines:
            return "minen legen";
        case game::units::OrderKind::UseTech:
            return "technik";
        case game::units::OrderKind::Man:
            return "geschütz";
        case game::units::OrderKind::MicroRockets:
            return "mikroraketen";
        case game::units::OrderKind::Artillery:
            return "artillerie";
    }
    return "?";
}

std::string unit_flag_names(uint32_t flags) {
    static constexpr std::pair<uint32_t, std::string_view> kNames[] = {
        {game::units::UnitSelected, "gewählt"},      {game::units::UnitDead, "tot"},
        {game::units::UnitHidden, "verborgen"},      {game::units::UnitInvulnerable, "unverwundbar"},
        {game::units::UnitScripted, "skript"},       {game::units::UnitStrikeTeam, "striketeam"},
        {game::units::UnitNoSelect, "nichtwählbar"}, {game::units::UnitLeader, "leutnant"},
        {game::units::UnitAsleep, "schläft"},        {game::units::UnitCameraGroup, "kamera"},
        {game::units::UnitPassable, "durchlässig"},
    };
    std::string s;
    uint32_t rest = flags;
    for (const auto& [bit, name] : kNames) {
        if (!(flags & bit)) continue;
        if (!s.empty()) s += ',';
        s += name;
        rest &= ~bit;
    }
    if (rest) {
        char b[16];
        std::snprintf(b, sizeof b, "0x%x", rest);
        if (!s.empty()) s += ',';
        s += b;
    }
    return s.empty() ? std::string("-") : s;
}

namespace {

std::string_view state_name(game::units::UnitState s) {
    switch (s) {
        case game::units::UnitState::Idle:
            return "ruht";
        case game::units::UnitState::Moving:
            return "bewegt";
        case game::units::UnitState::Attacking:
            return "greift an";
        case game::units::UnitState::Dying:
            return "stirbt";
        case game::units::UnitState::Dead:
            return "tot";
    }
    return "?";
}

std::string_view behaviour_name(game::units::Behaviour b) {
    switch (b) {
        case game::units::Behaviour::Normal:
            return "normal";
        case game::units::Behaviour::Stealth:
            return "stealth";
        case game::units::Behaviour::Aggressive:
            return "aggressive";
        case game::units::Behaviour::Berserk:
            return "berserk";
    }
    return "?";
}

std::string_view anim_name(game::units::UnitAnim a) {
    switch (a) {
        case game::units::UnitAnim::Idle:
            return "idle";
        case game::units::UnitAnim::Walk:
            return "walk";
        case game::units::UnitAnim::Run:
            return "run";
        case game::units::UnitAnim::Fire:
            return "fire";
        case game::units::UnitAnim::Hit:
            return "hit";
        case game::units::UnitAnim::Die:
            return "die";
        case game::units::UnitAnim::Dead:
            return "dead";
        case game::units::UnitAnim::Special:
            return "special";
        case game::units::UnitAnim::Treat:
            return "treat";
        case game::units::UnitAnim::Psi:
            return "psi";
        case game::units::UnitAnim::GotoPossessed:
            return "gotopossessed";
        case game::units::UnitAnim::Possessed:
            return "possessed";
        case game::units::UnitAnim::OutOfPossessed:
            return "outofpossessed";
        case game::units::UnitAnim::Launch:
            return "launch";
        case game::units::UnitAnim::Flap:
            return "flap";
        case game::units::UnitAnim::Glide:
            return "glide";
        case game::units::UnitAnim::Dive:
            return "dive";
        case game::units::UnitAnim::Strike:
            return "strike";
        case game::units::UnitAnim::Fall:
            return "fall";
        case game::units::UnitAnim::TurretHold:
            return "turrethold";
        case game::units::UnitAnim::ShuffleLeft:
            return "shuffleleft";
        case game::units::UnitAnim::ShuffleRight:
            return "shuffleright";
        case game::units::UnitAnim::Leap:
            return "leap";
        case game::units::UnitAnim::LeapLoop:
            return "leaploop";
        case game::units::UnitAnim::LeapLand:
            return "leapland";
    }
    return "?";
}

std::string short_type(const game::units::TypeCatalog& types, TypeId type) {
    if (type == kNoType) return "-";
    std::string_view n = types.name_of(type);
    if (n.empty()) return std::to_string(type);
    constexpr std::string_view kPrefix = "ST_UNIT_TYPE_";
    if (n.substr(0, kPrefix.size()) == kPrefix) n.remove_prefix(kPrefix.size());
    return std::string(n);
}

std::string vec_text(vec3 v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.2f,%.2f,%.2f", v.x, v.y, v.z);
    return b;
}

}  // namespace

UnitDebug::UnitDebug(const UnitList& units, const game::units::TypeCatalog& types) : units_(units), types_(types) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

void UnitDebug::register_debug(debug::Registry& registry) {
    reg_units_ = debug::Registration(
        registry, registry.add("units",
                               "units: Einheiten des Einsatzes (Kennung, Label, Typ, Art, Partei, Lage, Gesundheit, "
                               "Auftrag, Flags) und Zahl je Partei",
                               [this](const debug::Args& a, debug::Output& out) { return cmd_units(a, out); }));
    reg_unit_ = debug::Registration(
        registry, registry.add("unit", "unit ID|LABEL: alle Felder einer Einheit",
                               [this](const debug::Args& a, debug::Output& out) { return cmd_unit(a, out); }));
    reg_target_ = debug::Registration(
        registry,
        registry.add_target("unit", "unit:LABEL|ID|NAME: Bildschirmpunkt einer Einheit",
                            [this](std::string_view name, std::string& error) { return resolve(name, error); }));
}

std::string_view UnitDebug::name_of(UnitId id) const {
    for (const auto& [uid, name] : names_)
        if (uid == id) return name;
    return {};
}

const Unit* UnitDebug::lookup(std::string_view name) const {
    if (name.empty()) return nullptr;
    if (const Unit* u = units_.find_label(name)) return u;
    int id = 0;
    if (debug::parse_int(name, id) && id > 0) {
        if (const Unit* u = units_.find(static_cast<UnitId>(id))) return u;
    }
    for (const auto& [uid, n] : names_) {
        if (n.size() != name.size()) continue;
        bool same = true;
        for (size_t i = 0; i < n.size() && same; ++i) {
            char x = n[i], y = name[i];
            if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
            same = x == y;
        }
        if (same) return units_.find(uid);
    }
    return nullptr;
}

debug::Outcome UnitDebug::cmd_units(const debug::Args& args, debug::Output& out) const {
    (void)args;
    int alive[2] = {0, 0}, dead[2] = {0, 0};
    units_.for_each([&](const Unit& u) {
        const std::string_view name = name_of(u.id);
        out.print(
            "%u label=%s name=%.*s typ=%s art=%.*s partei=%.*s lage=%s gesundheit=%.1f/%.1f auftrag=%.*s "
            "flags=%s",
            u.id, u.label.empty() ? "-" : u.label.c_str(), static_cast<int>(name.empty() ? 1 : name.size()),
            name.empty() ? "-" : name.data(), short_type(types_, u.type).c_str(),
            static_cast<int>(unit_kind_name(u.kind).size()), unit_kind_name(u.kind).data(),
            static_cast<int>(side_name(u.side).size()), side_name(u.side).data(), vec_text(u.position).c_str(),
            u.health, u.max_health, static_cast<int>(order_name(u.order.kind).size()), order_name(u.order.kind).data(),
            unit_flag_names(u.flags).c_str());
        const int s = u.side == Side::Human ? 0 : 1;
        if (u.alive())
            ++alive[s];
        else
            ++dead[s];
    });
    out.print("mensch: %d lebend, %d tot", alive[0], dead[0]);
    out.print("computer: %d lebend, %d tot", alive[1], dead[1]);
    out.print("gesamt: %zu", units_.size());
    return debug::Outcome::done();
}

debug::Outcome UnitDebug::cmd_unit(const debug::Args& args, debug::Output& out) const {
    if (args.empty()) return debug::Outcome::failed("unit: ID oder LABEL fehlt");
    const Unit* u = lookup(args[0]);
    if (!u) return debug::Outcome::failed("unit: Einheit " + args[0] + " nicht gefunden");
    const std::string_view name = name_of(u->id);
    out.print("kennung: %u", u->id);
    out.print("label: %s", u->label.empty() ? "-" : u->label.c_str());
    out.print("name: %.*s", static_cast<int>(name.empty() ? 1 : name.size()), name.empty() ? "-" : name.data());
    out.print("typ: %s (%d)", short_type(types_, u->type).c_str(), u->type);
    out.print("art: %.*s", static_cast<int>(unit_kind_name(u->kind).size()), unit_kind_name(u->kind).data());
    out.print("partei: %.*s", static_cast<int>(side_name(u->side).size()), side_name(u->side).data());
    out.print("flags: %s", unit_flag_names(u->flags).c_str());
    out.print("zugplatz: %d", u->platoon_slot);
    out.print("trupps: 0x%x", u->squads);
    out.print("besitzer: %u", u->owner);
    out.print("lage: %s", vec_text(u->position).c_str());
    out.print("blick: %.3f", u->yaw);
    out.print("tempo: %s", vec_text(u->velocity).c_str());
    out.print("radius: %.2f", u->radius);
    out.print("höhe: %.2f", u->height);
    out.print("höchsttempo: %.2f", u->max_speed);
    out.print("zustand: %.*s", static_cast<int>(state_name(u->state).size()), state_name(u->state).data());
    out.print("verhalten: %.*s", static_cast<int>(behaviour_name(u->behaviour).size()),
              behaviour_name(u->behaviour).data());
    out.print("gesundheit: %.2f/%.2f", u->health, u->max_health);
    out.print("auftrag: %.*s punkt=%s ziel=%u formation=%d nummer=%u",
              static_cast<int>(order_name(u->order.kind).size()), order_name(u->order.kind).data(),
              vec_text(u->order.point).c_str(), u->order.target, u->order.formation, u->order.serial);
    out.print("ziel: %u", u->target);
    out.print("getötet von: %u", u->killer);
    for (size_t i = 0; i < u->weapons.size(); ++i) {
        const game::units::WeaponState& w = u->weapons[i];
        out.print("waffe %zu: %s reichweite=%.1f..%.1f munition=%d abklingen=%d schüsse=%u", i,
                  short_type(types_, w.type).c_str(), w.min_range, w.range, w.ammo, w.cooldown_ticks, w.shots);
    }
    out.print("animation: %.*s seit tick %llu", static_cast<int>(anim_name(u->anim).size()), anim_name(u->anim).data(),
              static_cast<unsigned long long>(u->anim_since_tick));
    out.print("modell: %s", u->model.empty() ? "-" : u->model.c_str());
    return debug::Outcome::done();
}

std::optional<debug::Point> UnitDebug::resolve(std::string_view name, std::string& error) const {
    const Unit* u = lookup(name);
    if (!u) {
        error = "Einheit " + std::string(name) + " nicht gefunden";
        return std::nullopt;
    }
    if (u->has(game::units::UnitHidden)) {
        error = "Einheit " + std::string(name) + " ist verborgen";
        return std::nullopt;
    }
    const std::optional<world::CameraView> cv = view_ ? view_() : std::nullopt;
    if (!cv) {
        error = "keine Ansicht (noch kein Bild des Einsatzes)";
        return std::nullopt;
    }
    // Mitte in halber Höhe (Lage nach dem letzten Tick; die Zwischenbilder weichen höchstens einen Tick ab).
    const vec3 p = u->position + vec3{0.0f, 0.0f, u->height * 0.5f};
    const vec3 v = transform_point(cv->world_to_view, p);
    if (!(v.z < -cv->view.near_z)) {
        error = "Einheit " + std::string(name) + " liegt hinter der Kamera";
        return std::nullopt;
    }
    const render::ScreenVertex s = render::project(render::derive_terms(cv->view), v);
    if (s.x < 0.0f || s.y < 0.0f || s.x >= static_cast<float>(cv->width) || s.y >= static_cast<float>(cv->height)) {
        error = "Einheit " + std::string(name) + " liegt außerhalb der Fläche";
        return std::nullopt;
    }
    return debug::Point{static_cast<int>(std::floor(s.x)), static_cast<int>(std::floor(s.y))};
}

}  // namespace restta::mission
