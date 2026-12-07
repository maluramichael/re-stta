// Gemeinsame Attrappe und Helfer der Tests der Missionsskripte von Kapitel 2 (test_c2m1.cpp bis test_c2m7.cpp).
// Alles liegt im anonymen Namensraum: Jede Testdatei bekommt ihre eigene Kopie (architektur.md 7, keine doppelten
// Symbole). Die Läufe erzeugen nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (13.27): Knoten
// betreten, Zeit, Ende von Dialogen und gestarteten Sequenzen, Tod von Einheiten, Landung, Ruf und Einsteigen erst
// nach den passenden RetrievalZone des Skripts.
#pragma once

#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "exe_image.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/script.h"
#include "mission/scripts/c2m_common.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace {

namespace c2test {

using restta::vec3;
using restta::game::EventKind;
using restta::game::GameEvent;
using restta::game::units::kNoUnit;
using restta::game::units::Side;
using restta::game::units::TypeId;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
namespace mission = restta::mission;
namespace files = restta::files;
namespace nav = restta::nav;

constexpr double kTick = 1.0 / 30;

class FakeHost final : public mission::ScriptHost {
public:
    restta::game::units::UnitList& units() override { return units_; }
    restta::game::EventQueue& events() override { return events_; }
    restta::MsvcRand& rng() override { return rng_; }
    const mission::LevelEntry& level() const override { return level_; }
    mission::MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return mesh; }
    restta::world::World* world() override { return nullptr; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const mission::SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.label = req.label;
        u.flags = req.flags;
        u.kind = req.side == Side::Human ? UnitKind::Soldier : UnitKind::Bug;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        const UnitId id = units_.add(u);
        spawned.push_back(id);
        return id;
    }
    bool remove(UnitId id) override {
        removed.push_back(id);
        return units_.remove(id);
    }
    std::optional<vec3> node_position(std::string_view note) const override {
        if (mesh) {
            const nav::NodeIndex n = mesh->find_by_note(note);
            if (n != nav::kNoIndex) return mesh->node(n).pos;
            return std::nullopt;
        }
        for (const auto& [k, v] : nodes)
            if (files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        status_.objective_text.clear();
        objectives.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const mission::DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names[number] = std::string(name);
        last_def = def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    void camera_move(vec3, vec3, vec3, vec3, float seconds) override { camera_moves.push_back(seconds); }
    void camera_release() override { ++camera_releases; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(mission::MissionOutcome o, std::string_view reason) override {
        if (outcome != mission::MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }
    std::string locale_text(int line) const override {
        return with_locale ? "L" + std::to_string(line) : std::string();
    }

    mission::LevelEntry level_{};
    restta::game::units::UnitList units_;
    restta::game::EventQueue events_;
    restta::MsvcRand rng_{1};
    mission::MissionStatus status_;
    nav::NavMesh* mesh = nullptr;
    bool with_locale = false;
    std::map<std::string, vec3> nodes;
    std::vector<mission::SpawnRequest> spawns;
    std::vector<UnitId> spawned;
    std::vector<UnitId> removed;
    std::vector<int> objectives;
    std::vector<int> dialogues;
    std::map<int, std::string> dialogue_names;
    mission::DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<float> camera_moves;
    int camera_releases = 0;
    std::vector<std::string> lines;
    mission::MissionOutcome outcome = mission::MissionOutcome::Running;
    std::string outcome_reason;
};

// Ein Lauf: Strike-Team mit Leutnant und weiteren Soldaten, Ticks zu 1/30 s. Hält fest, was das Skript an Abspieler,
// Rückholung und Integration schickt.
template <class Script>
struct Run {
    FakeHost host;
    Script script;
    std::vector<UnitId> team;
    UnitId lt = kNoUnit;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> signals;  // ScriptSignal
    std::vector<GameEvent> starts;   // SequenceStart
    std::vector<GameEvent> zones;    // RetrievalZone
    std::vector<int32_t> ended;      // Kennungen, deren SequenceEnded geschickt wurde

    // Vor create() einstellen (Knoten, Wegnetz, Locale), dann begin().
    void begin(int soldiers = 3) {
        for (int i = 0; i < soldiers; ++i) {
            Unit u;
            u.side = Side::Human;
            u.flags = restta::game::units::UnitStrikeTeam | (i == 0 ? restta::game::units::UnitLeader : 0u);
            u.platoon_slot = 36 + i;
            u.place({500.0f + static_cast<float>(i), 500.0f, 20.0f}, 0);
            team.push_back(host.units_.add(u));
        }
        lt = team.front();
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
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0)) + 1); }
    void push(GameEvent e) {
        host.events_.push(std::move(e));
        step();
    }
    void push(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0) {
        GameEvent e;
        e.kind = kind;
        e.unit = unit;
        e.a = a;
        e.b = b;
        push(e);
    }
    void signal(std::string_view text, int32_t a = 0, UnitId unit = kNoUnit, int32_t b = 0) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        e.a = a;
        e.b = b;
        e.unit = unit;
        push(e);
    }
    void node(std::string_view note, UnitId unit) {
        signal(std::string(mission::kSignalNodePrefix) + std::string(note), 0, unit);
    }
    void landed() { push(EventKind::DropshipLanded); }
    // Tod wie die Waffen: Flag UnitDead und UnitKilled mit dem Typ in a.
    void killed(UnitId unit) {
        const Unit* u = host.units_.find(unit);
        REQUIRE(u != nullptr);
        const int32_t type = static_cast<int32_t>(u->type);
        host.units_.find(unit)->flags |= restta::game::units::UnitDead;
        push(EventKind::UnitKilled, unit, type);
    }
    // Neue Einheit der Gegenseite bzw. eines Neutralen (Platzierung, Wanzenloch).
    UnitId add(TypeId type, vec3 pos, UnitKind kind = UnitKind::Structure, Side side = Side::Computer) {
        Unit u;
        u.type = type;
        u.kind = kind;
        u.side = side;
        u.place(pos, 0);
        return host.units_.add(u);
    }
    // Ende des zuletzt gespielten Dialogs mit dieser Nummer (Sprechkopf bzw. 13.11).
    void dialogue_done(int number) {
        REQUIRE(std::count(host.dialogues.begin(), host.dialogues.end(), number) > 0);
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.text = host.dialogue_names[number];
        push(e);
    }
    const GameEvent* started(int id) const {
        for (auto it = starts.rbegin(); it != starts.rend(); ++it)
            if (it->a == id) return &*it;
        return nullptr;
    }
    int start_count(int id) const {
        return static_cast<int>(
            std::count_if(starts.begin(), starts.end(), [&](const GameEvent& e) { return e.a == id; }));
    }
    bool running(int id) const {
        return start_count(id) > static_cast<int>(std::count(ended.begin(), ended.end(), id));
    }
    // Ende einer laufenden Sequenz wie der Abspieler: dieselbe Kennung, derselbe Pfad, genau einmal.
    void end_sequence(int id) {
        REQUIRE(running(id));
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = id;
        e.text = started(id)->text;
        ended.push_back(id);
        push(e);
    }
    int zone_count(mission::RetrievalAction a, std::string_view note) const {
        return static_cast<int>(std::count_if(zones.begin(), zones.end(), [&](const GameEvent& e) {
            return e.a == static_cast<int32_t>(a) && files::iequals(e.text, note);
        }));
    }
    // Der Leutnant kann erst rufen, wenn das Skript die Zone aktiviert hat.
    void call_retrieval(std::string_view note = "RZone") {
        REQUIRE(zone_count(mission::RetrievalAction::Activate, note) > 0);
        push(EventKind::RetrievalCalled, lt);
    }
    // Einsteigen erst nach dem Öffnen der Zone; die Rückholung verbirgt die Einheit.
    void board(UnitId unit, std::string_view note = "RZone") {
        REQUIRE(zone_count(mission::RetrievalAction::Unlock, note) > 0);
        Unit* u = host.units_.find(unit);
        REQUIRE(u != nullptr);
        u->flags |= restta::game::units::UnitHidden | restta::game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, unit, 0);
    }
    void board_team(std::string_view note = "RZone") {
        std::vector<UnitId> ids;
        host.units_.for_each([&](const Unit& u) {
            if (u.alive() && u.has(restta::game::units::UnitStrikeTeam) && !u.has(restta::game::units::UnitHidden))
                ids.push_back(u.id);
        });
        for (const UnitId id : ids) board(id, note);
    }
    int count_line(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int count_signal(std::string_view text, int32_t a = -1000, int32_t b = -1000) const {
        return static_cast<int>(std::count_if(signals.begin(), signals.end(), [&](const GameEvent& e) {
            return e.text == text && (a == -1000 || e.a == a) && (b == -1000 || e.b == b);
        }));
    }
    bool objective_shown(int line) const {
        return std::count(host.objectives.begin(), host.objectives.end(), line) > 0;
    }
};

// ---------------------------------------------------------------- Datentests

// Die Datei führt die Kamera: Komponente "Camera" bzw. (Kapitel 2) "CAM" mit Befehl 1 und Wert 1, wie die Tests von
// C1M4 und C1M1C (13.34 b).
inline bool sse_camera_on(std::string_view text) {
    bool camera = false;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (!line.empty() && line.front() == '[') {
            camera = false;
        } else if (line.substr(0, 5) == "Name=") {
            camera = line.substr(5) == "Camera" || line.substr(5) == "CAM";
        } else if (camera && !line.empty() && line.front() == 'N') {
            const size_t eq = line.find('=');
            if (eq != std::string_view::npos && line.substr(eq + 1) == "1 1") return true;
        }
        pos = end + 1;
    }
    return false;
}

// Dialoge und Sequenzpfade gegen die Exe, Dateien unter export/sse.
inline void check_tables(const std::string& dir, std::span<const mission::scripts::C2Dialogue> dialogues,
                         std::span<const mission::scripts::C2Sequence> sequences) {
    const test::ExeImage exe(dir);
    const files::FileSystem fs(dir);
    for (const mission::scripts::C2Sequence& s : sequences) {
        CHECK(files::iequals(s.path.substr(0, 11), "export/sse/"));
        CHECK(fs.exists(s.path));
        const auto text = fs.read_text(s.path);
        REQUIRE(text.has_value());
        CHECK_EQ(sse_camera_on(*text), s.camera);
    }
    if (!exe.is_nvidia()) return;
    for (const mission::scripts::C2Dialogue& d : dialogues) {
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
    for (const mission::scripts::C2Sequence& s : sequences) CHECK_EQ(exe.cstring(s.address), std::string(s.path));
}

// Wegnetz eines Levels aus der Installation.
inline nav::NavMesh load_mesh(const std::string& dir, const char* level) {
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, level);
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    return built.take();
}

}  // namespace c2test

}  // namespace
