// Debug-Befehl "weapons" des Waffensystems (nur lesen, Entscheidung 13.13; Kopf in game/weapons.h).
#include "game/weapons.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace restta::game {

using namespace units;

namespace {

const char* mode_name(Behaviour b) {
    switch (b) {
        case Behaviour::Normal:
            return "Normal";
        case Behaviour::Stealth:
            return "Stealth";
        case Behaviour::Aggressive:
            return "Aggressive";
        case Behaviour::Berserk:
            return "Berserk";
    }
    return "?";
}

// Wort der Flugbahn in der Ausgabe des Debug-Befehls "weapons".
const char* flight_name(ProjectileFlight flight) {
    switch (flight) {
        case ProjectileFlight::Straight:
            return "gerade";
        case ProjectileFlight::Ballistic:
            return "bogen";
        case ProjectileFlight::Homing:
            return "netz";
        case ProjectileFlight::Plasma:
            return "plasma";
        case ProjectileFlight::Rocket:
            return "rakete";
        case ProjectileFlight::Spit:
            return "spucke";
    }
    return "";
}

}  // namespace

std::string WeaponSystem::debug_weapon_line(const Unit& u, int slot) const {
    char buf[512];
    const WeaponState& w = u.weapons[static_cast<size_t>(slot)];
    const WeaponRuntime* rt = runtime(u.id, slot);
    const TypeEntry* e = catalog_.entry(w.type);
    // angreifer: Unit::last_attacker (0x219); vergeltung: ja, wenn das Ziel der Angreifer ist.
    std::snprintf(buf, sizeof buf,
                  "einheit %u %s platz %d: waffe %d %s klasse 0x%x reichweite %.1f min %.2f takt %.3f "
                  "abklingzeit %d schüsse %u munition %d ziel %u modus %s %s prüfung 0x%x aktiv %s "
                  "angreifer %u vergeltung %s gesundheit %.1f panzerung %.1f%s%s",
                  u.id, u.label.empty() ? "-" : u.label.c_str(), slot, w.type, e ? std::string(e->name).c_str() : "?",
                  rt ? static_cast<unsigned>(rt->class_id) : 0u, static_cast<double>(w.range),
                  static_cast<double>(w.min_range), rt ? static_cast<double>(rt->interval) : 0.0, w.cooldown_ticks,
                  w.shots, w.ammo, u.target, mode_name(u.behaviour), u.alive() ? "lebt" : "tot",
                  rt ? rt->last_check : 0u, active_slot(u) == slot ? "ja" : "nein", u.last_attacker,
                  u.last_attacker != kNoUnit && u.target == u.last_attacker ? "ja" : "nein",
                  static_cast<double>(u.health), static_cast<double>(projectiles_.vitals(u).armor),
                  halted(u.id) ? " hält" : "", down(u.id) ? " liegt" : "");
    return buf;
}

void WeaponSystem::debug_weapons(std::vector<std::string>& out, int& armed) const {
    last_units_->for_each([&](const Unit& u) {
        bool any = false;
        for (int i = 0; i < kWeaponSlots; ++i) {
            if (u.weapons[static_cast<size_t>(i)].type == kNoType) continue;
            any = true;
            out.emplace_back(debug_weapon_line(u, i));
        }
        if (any) ++armed;
    });
}

void WeaponSystem::debug_pop_targets(std::vector<std::string>& out) const {
    char buf[512];
    last_units_->for_each([&](const Unit& u) {
        if (!is_pop_target(u)) return;
        auto it = pops_.find(u.id);
        const bool raised = it != pops_.end() && it->second.raised;
        const bool enabled = it == pops_.end() || it->second.enabled;
        const double timer = it != pops_.end() && it->second.timer_running ? it->second.timer : 0.0;
        const Vitals v = projectiles_.vitals(u);
        std::snprintf(buf, sizeof buf, "klappziel %u typ %d: %s %s gesundheit %.2f panzerung %.2f zeit %.1f", u.id,
                      u.type, !u.alive() ? "getroffen" : (raised ? "oben" : "unten"), enabled ? "aktiv" : "gesperrt",
                      static_cast<double>(u.health), static_cast<double>(v.armor), timer);
        out.emplace_back(buf);
    });
}

// Fangzustand je Bug (seit Welle 8): Netz und Rest in Sekunden (Gesundheit / (HP des Netztyps · 0.01)).
void WeaponSystem::debug_captures(std::vector<std::string>& out, int& held, int& collected) const {
    char buf[512];
    for (const CaptureState& c : projectiles_.captures()) {
        float rest = 0.0f;
        for (const Projectile& p : projectiles_.projectiles())
            if (p.id == c.net && p.holds == c.bug) {
                const float rate = attr_[p.type].stats.hp * kNetDecayFactor;
                rest = rate > 0.0f ? p.net_health / rate : 0.0f;
            }
        const char* state = c.collected ? "abgeholt" : (c.pickup_requested ? "angefordert" : "gefangen");
        std::snprintf(buf, sizeof buf, "fang %u typ %d schütze %u netz %u %s rest %.1f zustand %s sequenz 0x%x", c.bug,
                      c.bug_type, c.shooter, c.net, c.net_alive ? "hält" : "weg", static_cast<double>(rest), state,
                      static_cast<unsigned>(c.sequence));
        out.emplace_back(buf);
        if (c.collected)
            ++collected;
        else
            ++held;
    }
}

std::vector<std::string> WeaponSystem::debug_lines() const {
    std::vector<std::string> out;
    char buf[512];
    int armed = 0;
    if (last_units_) {
        debug_weapons(out, armed);
        debug_pop_targets(out);
    }
    int held = 0, collected = 0;
    debug_captures(out, held, collected);
    for (const Projectile& p : projectiles_.projectiles()) {
        if (p.holds != kNoUnit) continue;  // Netz am Bug: Zeile "fang"
        const char* const flight = flight_name(p.flight);
        std::snprintf(buf, sizeof buf, "geschoss %u typ %d von %u: %.1f,%.1f,%.1f alter %.2f flug %s ziel %u", p.id,
                      p.type, p.owner, static_cast<double>(p.position.x), static_cast<double>(p.position.y),
                      static_cast<double>(p.position.z), static_cast<double>(p.age), flight, p.target);
        out.emplace_back(buf);
    }
    const CombatCounters& cc = projectiles_.counters();
    const auto count = [&](const char* name, unsigned long long value) {
        std::snprintf(buf, sizeof buf, "%s: %llu", name, value);
        out.emplace_back(buf);
    };
    const auto number = [](uint64_t v) { return static_cast<unsigned long long>(v); };
    count("bewaffnet", static_cast<unsigned long long>(armed));
    count("geschosse", projectiles_.projectiles().size());
    count("versuche", number(counters_.attempts));
    count("schüsse", number(counters_.shots));
    count("fehlschüsse", number(counters_.misses));
    count("nahkampf", number(counters_.melee));
    count("treffer", number(cc.hits));
    count("tote", number(cc.kills));
    count("netze", number(counters_.nets));
    count("gefangen", static_cast<unsigned long long>(held));
    count("abgeholt", static_cast<unsigned long long>(collected));
    count("waffenwechsel", number(counters_.switches));
    count("angehalten", number(counters_.halts));
    count("niederschläge", number(counters_.knockdowns));
    count("zucken", number(counters_.flinches));
    // Munitionsdepots (seit der Integration von Welle 9), nach Kennung sortiert.
    std::vector<std::pair<UnitId, float>> dumps(dumps_.begin(), dumps_.end());
    std::sort(dumps.begin(), dumps.end());
    for (const auto& [id, stock] : dumps) {
        std::snprintf(buf, sizeof buf, "depot %u: vorrat %.0f", id, static_cast<double>(stock));
        out.emplace_back(buf);
    }
    return out;
}

void WeaponSystem::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry,
        registry.add("weapons",
                     "weapons: Waffen je Einheit (Typ, Reichweite, Takt, Abklingzeit, Schüsse, Munition, "
                     "Ziel, Waffe in der Hand, Angreifer, Vergeltung), Klappziele, Fangzustand je Bug (fang), "
                     "fliegende Geschosse, Summen der Treffer, Toten, Fänge, Wechsel, Halte, Niederschläge und Zucken",
                     [this](const debug::Args&, debug::Output& out) {
                         for (const std::string& l : debug_lines()) out.line(l);
                         return debug::Outcome::done();
                     }));
}

}  // namespace restta::game
