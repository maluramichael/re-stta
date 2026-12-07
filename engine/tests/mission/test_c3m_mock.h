// Gemeinsame Attrappe der Tests von Kapitel 3 (test_c3m1.cpp bis test_c3m7.cpp, Paket w9-skripte-c3): ScriptHost mit
// echter UnitList und EventQueue, ein Ablauf aus Ereignissen, die Spieler und Systeme im Spiel erzeugen würden (13.27),
// und die Datenprüfungen gegen Exe, Sequenzdateien und Wegnetz. Alles im anonymen Namensraum der Testdatei.
#pragma once

#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/script.h"
#include "mission/scripts/c3m_common.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr double kC3mTick = 1.0 / 30;

class C3mHost final : public restta::mission::ScriptHost {
public:
    using UnitId = restta::game::units::UnitId;

    restta::game::units::UnitList& units() override { return units_; }
    restta::game::EventQueue& events() override { return events_; }
    restta::MsvcRand& rng() override { return rng_; }
    const restta::mission::LevelEntry& level() const override { return level_; }
    restta::mission::MissionStatus& status() override { return status_; }
    restta::nav::NavMesh* nav() override { return mesh; }
    restta::world::World* world() override { return nullptr; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const restta::mission::SpawnRequest& req) override {
        restta::game::units::Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.flags = req.flags;
        u.label = req.label;
        u.kind = req.side == restta::game::units::Side::Human ? restta::game::units::UnitKind::Soldier
                                                              : restta::game::units::UnitKind::Bug;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units_.add(u);
    }
    bool remove(UnitId id) override {
        removed.push_back(id);
        return units_.remove(id);
    }
    std::optional<restta::vec3> node_position(std::string_view note) const override {
        if (mesh) {
            const restta::nav::NodeIndex n = mesh->find_by_note(note);
            if (n != restta::nav::kNoIndex) return mesh->node(n).pos;
            return std::nullopt;
        }
        for (const auto& [k, v] : nodes)
            if (restta::files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        status_.objective_text.clear();
        objective_lines.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const restta::mission::DialogueDef& def) override {
        dialogues.push_back(number);
        last_def = def;
        status_.dialogue = std::string(name);
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<restta::vec3>) override { effects.push_back(effect); }
    void camera_move(restta::vec3, restta::vec3, restta::vec3, restta::vec3, float) override {}
    void camera_release() override {}
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(restta::mission::MissionOutcome o, std::string_view reason) override {
        ++finish_calls;
        if (outcome != restta::mission::MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }
    std::string locale_text(int line) const override { return "L" + std::to_string(line); }

    restta::mission::LevelEntry level_{22, "C3M1"};
    restta::game::units::UnitList units_;
    restta::game::EventQueue events_;
    restta::MsvcRand rng_{1};
    restta::mission::MissionStatus status_;
    restta::nav::NavMesh* mesh = nullptr;
    std::map<std::string, restta::vec3> nodes;
    std::vector<restta::mission::SpawnRequest> spawns;
    std::vector<UnitId> removed;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    restta::mission::DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<std::string> lines;
    restta::mission::MissionOutcome outcome = restta::mission::MissionOutcome::Running;
    std::string outcome_reason;
    int finish_calls = 0;
};

// Ablauf eines Skripts: Leutnant und ein Soldat des Strike-Teams, Ticks zu 1/30 s. Liest alle Ereignisse mit und hält
// fest, was das Skript an Abspieler und Rückholung schickt.
template <typename Script>
struct C3mRun {
    using UnitId = restta::game::units::UnitId;
    using Unit = restta::game::units::Unit;
    using EventKind = restta::game::EventKind;
    using GameEvent = restta::game::GameEvent;

    C3mHost host;
    Script script;
    UnitId lt = restta::game::units::kNoUnit;
    UnitId trooper = restta::game::units::kNoUnit;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> signals;  // ScriptSignal
    std::vector<GameEvent> starts;   // SequenceStart
    std::vector<GameEvent> zones;    // RetrievalZone
    std::map<int32_t, int> ended;

    // Strike-Team anlegen; weitere Einheiten und Knoten vor create() setzen.
    void make_team(restta::vec3 at) {
        for (int i = 0; i < 2; ++i) {
            Unit u;
            u.side = restta::game::units::Side::Human;
            u.flags = restta::game::units::UnitStrikeTeam | (i == 0 ? restta::game::units::UnitLeader : 0u);
            u.platoon_slot = 36 + i;
            u.place({at.x + static_cast<float>(i), at.y, at.z}, 0);
            (i == 0 ? lt : trooper) = host.units_.add(u);
        }
    }
    UnitId add(int type, restta::game::units::Side side, restta::game::units::UnitKind kind, restta::vec3 pos,
               std::string label = {}) {
        Unit u;
        u.type = static_cast<restta::game::units::TypeId>(type);
        u.side = side;
        u.kind = kind;
        u.label = std::move(label);
        u.place(pos, 0);
        return host.units_.add(u);
    }
    Unit& unit(UnitId id) {
        Unit* u = host.units_.find(id);
        REQUIRE(u != nullptr);
        return *u;
    }
    void create() {
        cursor = host.events_.next_seq();
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) {
            switch (e.kind) {
                case EventKind::ScriptSignal:
                    signals.push_back(e);
                    break;
                case EventKind::SequenceStart:
                    starts.push_back(e);
                    break;
                case EventKind::RetrievalZone:
                    zones.push_back(e);
                    break;
                default:
                    break;
            }
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kC3mTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0))); }
    void push(GameEvent e) {
        host.events_.push(std::move(e));
        step();
    }
    void push(EventKind kind, UnitId u = restta::game::units::kNoUnit, int32_t a = 0, int32_t b = 0) {
        GameEvent e;
        e.kind = kind;
        e.unit = u;
        e.a = a;
        e.b = b;
        push(e);
    }
    void signal(std::string_view text, int32_t a = 0, UnitId u = restta::game::units::kNoUnit, restta::vec3 pos = {}) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        e.a = a;
        e.unit = u;
        e.pos = pos;
        push(e);
    }
    void node(std::string_view note, UnitId u) {
        signal(std::string(restta::mission::kSignalNodePrefix) + std::string(note), 0, u);
    }
    void killed(UnitId id) {
        int32_t type = 0;
        if (Unit* u = host.units_.find(id)) {
            type = static_cast<int32_t>(u->type);
            u->flags |= restta::game::units::UnitDead;
        }
        push(EventKind::UnitKilled, id, type);
    }
    // ---------------------------------------------------------------- Sequenzen (Abspieler)
    const GameEvent* started(int32_t id) const {
        for (auto it = starts.rbegin(); it != starts.rend(); ++it)
            if (it->a == id) return &*it;
        return nullptr;
    }
    int start_count(int32_t id) const {
        return static_cast<int>(
            std::count_if(starts.begin(), starts.end(), [&](const GameEvent& e) { return e.a == id; }));
    }
    bool running(int32_t id) const {
        const auto it = ended.find(id);
        return start_count(id) > (it == ended.end() ? 0 : it->second);
    }
    // Ende einer laufenden Sequenz wie der Abspieler: dieselbe Kennung, derselbe Pfad, genau einmal.
    void end_sequence(int32_t id) {
        REQUIRE(running(id));
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = id;
        e.text = started(id)->text;
        ++ended[id];
        push(e);
    }
    // Nachricht eines Objekts einer Sequenz an die Mission.
    void message(int32_t number, UnitId u = restta::game::units::kNoUnit) {
        push(EventKind::SequenceMessage, u, number);
    }
    // ---------------------------------------------------------------- Rückholung
    int zone_count(restta::mission::RetrievalAction a, std::string_view note) const {
        int n = 0;
        for (const GameEvent& e : zones)
            n += e.a == static_cast<int32_t>(a) && restta::files::iequals(e.text, note) ? 1 : 0;
        return n;
    }
    // Soldat an Bord wie die Rückholung: verbergen und UnitRetrieved.
    void board(UnitId id) {
        if (Unit* u = host.units_.find(id))
            u->flags |= restta::game::units::UnitHidden | restta::game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, id, 0);
    }
    void board_team() {
        std::vector<UnitId> ids;
        host.units_.for_each([&](const Unit& u) {
            if (restta::mission::scripts::c3m_team_member(u) && !u.has(restta::game::units::UnitHidden))
                ids.push_back(u.id);
        });
        for (const UnitId id : ids) board(id);
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int count_signal(std::string_view text, int32_t a = -1000, int32_t b = -1000) const {
        int n = 0;
        for (const GameEvent& e : signals)
            n += e.text == text && (a == -1000 || e.a == a) && (b == -1000 || e.b == b) ? 1 : 0;
        return n;
    }
};

// ---------------------------------------------------------------- Datenprüfungen (RESTTA_DATA)

// Dialogtabelle gegen die Exe: erste 24 Byte, Ende {-1, -1, 0} nach lines Zeilen.
[[maybe_unused]] void c3m_check_dialogues(const test::ExeImage& exe,
                                          std::span<const restta::mission::scripts::C3mDialogue> table) {
    for (const auto& d : table) {
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
        const uint32_t end = d.address + static_cast<uint32_t>(d.lines) * 12;
        CHECK_EQ(exe.i32(end), -1);
        CHECK_EQ(exe.i32(end + 4), -1);
        CHECK_EQ(exe.i32(end + 8), 0);
    }
}

// Führt eine Komponente der .sse die Kamera (Befehl 1 mit Wert 1)?
[[maybe_unused]] bool c3m_camera_on(std::string_view text) {
    for (size_t at = text.find("=1 1"); at != std::string_view::npos; at = text.find("=1 1", at + 1)) {
        const size_t line = text.rfind('\n', at);
        const std::string_view key = text.substr(line == std::string_view::npos ? 0 : line + 1);
        const char next = at + 4 < text.size() ? text[at + 4] : '\n';
        if (!key.empty() && key[0] == 'N' && key.substr(0, key.find('=')).find('C') != std::string_view::npos &&
            (next == '\r' || next == '\n'))
            return true;
    }
    return false;
}

// Sequenzen: Pfad in der Exe, Datei unter export/sse, Kamera wie in der Datei.
[[maybe_unused]] void c3m_check_sequences(const std::string& dir,
                                          std::span<const restta::mission::scripts::C3mSequence> table) {
    const restta::files::FileSystem fs(dir);
    const test::ExeImage exe(dir);
    for (const auto& s : table) {
        if (exe.is_nvidia()) CHECK_EQ(exe.cstring(s.address), std::string(s.path));
        CHECK(restta::files::iequals(s.path.substr(0, 11), "Export/SSE/"));
        const auto text = fs.read_text(s.path);
        CHECK(text.has_value());
        if (text) CHECK_EQ(c3m_camera_on(*text), s.camera);
    }
}

// Wegnetz eines Levels ("c3m1").
[[maybe_unused]] restta::nav::NavMesh c3m_mesh(const std::string& dir, std::string_view level) {
    const restta::files::FileSystem fs(dir);
    auto file = restta::nav::load_nav_file(fs, level);
    REQUIRE(file.ok());
    auto built = restta::nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    return built.take();
}

// Zeichenketten der Exe an ihren Adressen.
[[maybe_unused]] void c3m_check_strings(const test::ExeImage& exe,
                                        std::initializer_list<std::pair<uint32_t, std::string_view>> strings) {
    for (const auto& [address, text] : strings) CHECK_EQ(exe.cstring(address), std::string(text));
}

}  // namespace
