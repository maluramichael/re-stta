// Gemeinsame Läufe der Tests der Missionsskripte von Kapitel 1 (test_c1m*.cpp): Attrappe, Skript, Ticks zu 1/30 s und
// die Ereignisse, die das Skript schickt. Die Testdateien leiten ab und legen die Szene im eigenen Konstruktor an.
// Anonymer Namensraum, damit jede Testdatei ihre eigene Kopie bekommt (architektur.md 7).
#pragma once

#include "test.h"

#include "core/files.h"
#include "mission/retrieval.h"
#include "test_c1_host.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

namespace c1test {

inline GameEvent event_of(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0) {
    GameEvent e;
    e.kind = kind;
    e.unit = unit;
    e.a = a;
    e.b = b;
    return e;
}

// Dasselbe Ereignis mit einer zweiten Einheit (Schütze, Verursacher).
inline GameEvent with_other(GameEvent e, UnitId other) {
    e.other = other;
    return e;
}

// Einheit einer Szene: Soldat auf der Seite der Menschen, sonst Bug; type und slot -1 heißt keiner.
struct UnitSpec {
    Side side = Side::Human;
    std::string label;
    uint32_t flags = 0;
    int type = -1;
    int slot = -1;
    vec3 position{100, 100, 0};
};

inline Unit unit_of(const UnitSpec& s) {
    Unit u;
    u.side = s.side;
    u.label = s.label;
    u.flags = s.flags;
    u.type = s.type < 0 ? restta::game::units::kNoType : static_cast<restta::game::units::TypeId>(s.type);
    u.kind = s.side == Side::Human ? restta::game::units::UnitKind::Soldier : restta::game::units::UnitKind::Bug;
    u.platoon_slot = s.slot;
    u.place(s.position, 0);
    return u;
}

// Liegt i in [0, count)?
inline bool index_in(int32_t i, int32_t count) {
    return i >= 0 && i < count;
}

inline int count_lines(const std::vector<std::string>& lines, std::string_view line) {
    return static_cast<int>(std::count(lines.begin(), lines.end(), std::string(line)));
}

// Lauf, der alle Ereignisse ab Create mitliest (die Warteschlange hält nur zwei Ticks).
template <class Host, class Script>
struct SeenRun {
    Host host;
    Script script;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> seen;

    void collect() {
        host.events().read(cursor, [&](const GameEvent& e) { seen.push_back(e); });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events().begin_tick(++tick_no);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0))); }
    void push(GameEvent e) {
        host.events().push(std::move(e));
        step();
    }
    void push(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0) { push(event_of(kind, unit, a, b)); }
    // Abspieler: Ende einer gestarteten Sequenz mit derselben Kennung und demselben Pfad.
    bool sequence_ended(int32_t id) {
        const GameEvent* start = nullptr;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::SequenceStart && e.a == id) start = &e;
        if (!start) return false;
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = start->a;
        e.text = start->text;
        push(e);
        return true;
    }
    int count(std::string_view line) const { return count_lines(host.lines, line); }
    bool logged(std::string_view line) const { return count(line) > 0; }
    int signals(std::string_view text) const {
        int n = 0;
        for (const GameEvent& e : seen) n += (e.kind == EventKind::ScriptSignal && e.text == text) ? 1 : 0;
        return n;
    }
    const GameEvent* last_signal(std::string_view text) const {
        const GameEvent* r = nullptr;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == text) r = &e;
        return r;
    }
    std::vector<GameEvent> events(EventKind kind) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.kind == kind) out.push_back(e);
        return out;
    }
    int last_dialogue() const { return host.dialogues.empty() ? 0 : host.dialogues.back(); }
    restta::mission::RetrievalAction last_zone_action() const {
        const auto z = events(EventKind::RetrievalZone);
        return z.empty() ? restta::mission::RetrievalAction{}
                         : static_cast<restta::mission::RetrievalAction>(z.back().a);
    }
};

// Lauf mit Leiter und Soldat, der Sequenzstarts und Zonen des Skripts mitliest; Ereignisse des Tests wirken erst mit
// dem nächsten tick().
template <class Host, class Script>
struct TickRun {
    Host host;
    Script script;
    UnitId leader = kNoUnit;
    UnitId soldier = kNoUnit;
    uint64_t cursor = 0;  // Leser des Tests (Ereignisse des Skripts)
    std::vector<GameEvent> seen;
    std::vector<GameEvent> starts;  // SequenceStart des Skripts
    std::vector<GameEvent> zones;   // RetrievalZone des Skripts

    void collect() {
        host.events().read(cursor, [&](const GameEvent& e) {
            seen.push_back(e);
            if (e.kind == EventKind::SequenceStart) starts.push_back(e);
            if (e.kind == EventKind::RetrievalZone) zones.push_back(e);
        });
    }
    void tick(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events().begin_tick(host.events().tick() + 1);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { tick(static_cast<int>(std::lround(s * 30.0))); }
    // Abspieler: Ende der zuletzt gestarteten Sequenz mit dieser Kennung (Kennung und Pfad aus dem Start).
    bool end_sequence(int32_t id) {
        const auto it = std::find_if(starts.rbegin(), starts.rend(), [id](const GameEvent& s) { return s.a == id; });
        if (it == starts.rend()) return false;
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = it->a;
        e.text = it->text;
        host.events().push(std::move(e));
        return true;
    }
    int started(int32_t id) const {
        int n = 0;
        for (const GameEvent& e : starts) n += e.a == id ? 1 : 0;
        return n;
    }
    int zone_actions(restta::mission::RetrievalAction action) const {
        int n = 0;
        for (const GameEvent& e : zones) n += e.a == static_cast<int32_t>(action) ? 1 : 0;
        return n;
    }
    void call_retrieval() { host.events().push(EventKind::RetrievalCalled, leader); }
    void zone_state(restta::mission::RetrievalZoneState st) {
        host.events().push(EventKind::RetrievalState, kNoUnit, kNoUnit, 0, static_cast<int32_t>(st));
    }
    bool logged(std::string_view line) const {
        return std::find(host.lines.begin(), host.lines.end(), std::string(line)) != host.lines.end();
    }
};

}  // namespace c1test

}  // namespace
