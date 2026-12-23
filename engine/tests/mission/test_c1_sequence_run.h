// Lauf der Tests von C1M4 und C1M5: Leutnant und ein Soldat des Strike-Teams, Ereignisse des Skripts nach Art
// gesammelt, Sequenzen wie der Abspieler beendet. Anonymer Namensraum wie test_c1_run.h.
#pragma once

#include "test.h"

#include "core/files.h"
#include "mission/retrieval.h"
#include "test_c1_run.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

namespace c1test {

// Lauf mit Leutnant und einem Soldaten des Strike-Teams, der die Ereignisse des Skripts nach Art sammelt und
// Sequenzen wie der Abspieler beendet (C1M4, C1M5). Seq ist die Aufzählung der Sequenzen der Mission.
template <class Host, class Script, class Seq>
struct SequenceRun {
    Host host;
    Script script;
    UnitId lt = kNoUnit;
    UnitId trooper = kNoUnit;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> signals;   // ScriptSignal
    std::vector<GameEvent> bindings;  // SequenceAttach und SequenceDetach (13.73)
    std::vector<GameEvent> modes;     // HudSpecialMode (13.73)
    std::vector<GameEvent> holes;     // BugholeControl (13.73)
    std::vector<GameEvent> starts;    // SequenceStart
    std::vector<GameEvent> rates;     // SequenceRate
    std::vector<GameEvent> zones;     // RetrievalZone
    std::vector<int32_t> ended;       // Kennungen, deren SequenceEnded der Test geschickt hat

    // Der Sammler zu einer Art von Ereignis; leer für Arten, die die Tests nicht auswerten.
    std::vector<GameEvent>* bucket_of(EventKind kind) {
        switch (kind) {
            case EventKind::ScriptSignal:
                return &signals;
            case EventKind::SequenceStart:
                return &starts;
            case EventKind::SequenceRate:
                return &rates;
            case EventKind::SequenceAttach:
            case EventKind::SequenceDetach:
                return &bindings;
            case EventKind::HudSpecialMode:
                return &modes;
            case EventKind::BugholeControl:
                return &holes;
            case EventKind::RetrievalZone:
                return &zones;
            default:
                return nullptr;
        }
    }
    void collect() {
        host.events().read(cursor, [&](const GameEvent& e) {
            if (std::vector<GameEvent>* bucket = bucket_of(e.kind)) bucket->push_back(e);
        });
    }
    // Strike-Team anlegen (Plätze im Zug wie mission/units.cpp, 36 bis 56), dann create().
    void begin(vec3 at, uint32_t weapon0 = 0) {
        for (int i = 0; i < 2; ++i) {
            Unit u;
            u.side = Side::Human;
            u.flags = restta::game::units::UnitStrikeTeam | (i == 0 ? restta::game::units::UnitLeader : 0u);
            u.platoon_slot = 36 + i;
            u.place({at.x + static_cast<float>(i), at.y, at.z}, 0);
            if (i == 0 && weapon0 != 0) u.weapons[0].type = static_cast<restta::game::units::TypeId>(weapon0);
            (i == 0 ? lt : trooper) = host.units().add(u);
        }
        cursor = host.events().next_seq();
        script.create(host);
        collect();
    }
    void tick_once() {
        host.events().begin_tick(++tick_no);
        script.tick(host, kTick);
        collect();
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) tick_once();
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0))); }
    void push(GameEvent e) {
        host.events().push(std::move(e));
        step();
    }
    void push(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0) { push(event_of(kind, unit, a, b)); }
    void signal(std::string_view text, int32_t a = 0, UnitId unit = kNoUnit) {
        GameEvent e = event_of(EventKind::ScriptSignal, unit, a);
        e.text = std::string(text);
        push(e);
    }
    void killed(UnitId unit) {
        const Unit* u = host.units().find(unit);
        const int32_t type = u ? static_cast<int32_t>(u->type) : 0;
        if (Unit* m = host.units().find(unit)) m->flags |= restta::game::units::UnitDead;
        push(EventKind::UnitKilled, unit, type);
    }
    // Sequenzen (Abspieler)
    const GameEvent* started(Seq s) const {
        const auto it = std::find_if(starts.rbegin(), starts.rend(),
                                     [&](const GameEvent& e) { return e.a == static_cast<int32_t>(s); });
        return it == starts.rend() ? nullptr : &*it;
    }
    int start_count(Seq s) const {
        int n = 0;
        for (const GameEvent& e : starts) n += e.a == static_cast<int32_t>(s) ? 1 : 0;
        return n;
    }
    bool running(Seq s) const {
        return started(s) && std::count(ended.begin(), ended.end(), static_cast<int32_t>(s)) < start_count(s);
    }
    // Ende einer laufenden Sequenz wie der Abspieler: dieselbe Kennung, derselbe Pfad, genau einmal.
    void end_sequence(Seq s) {
        REQUIRE(running(s));
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = static_cast<int32_t>(s);
        e.text = started(s)->text;
        ended.push_back(e.a);
        push(e);
    }
    // Nachricht eines Objekts der laufenden Sequenz s.
    void message(Seq s, int32_t number, std::string_view command) {
        REQUIRE(running(s));
        GameEvent e;
        e.kind = EventKind::SequenceMessage;
        e.a = number;
        e.text = std::string(command);
        push(e);
    }
    // Rückholung
    int zone_count(restta::mission::RetrievalAction a, std::string_view note) const {
        int n = 0;
        for (const GameEvent& e : zones)
            n += e.a == static_cast<int32_t>(a) && restta::files::iequals(e.text, note) ? 1 : 0;
        return n;
    }
    // Die Rückholung gibt den Ruf erst frei, wenn das Skript die Zone door aktiviert hat.
    void call_retrieval(std::string_view door) {
        REQUIRE(zone_count(restta::mission::RetrievalAction::Activate, door) > 0);
        push(EventKind::RetrievalState, kNoUnit, 0, static_cast<int32_t>(restta::mission::RetrievalZoneState::Ready));
        push(EventKind::RetrievalCalled, lt);
    }
    // Soldat an Bord, erst nach dem Öffnen der Zone door (Unlock); die Rückholung verbirgt ihn.
    void board(UnitId unit, std::string_view door) {
        REQUIRE(zone_count(restta::mission::RetrievalAction::Unlock, door) > 0);
        if (Unit* u = host.units().find(unit))
            u->flags |= restta::game::units::UnitHidden | restta::game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, unit, 0);
    }
    int count(std::string_view line) const { return count_lines(host.lines, line); }
    int count_signal(std::string_view text, int32_t a = -1000) const {
        int n = 0;
        for (const GameEvent& e : signals) n += e.text == text && (a == -1000 || e.a == a) ? 1 : 0;
        return n;
    }
};

}  // namespace c1test

}  // namespace
