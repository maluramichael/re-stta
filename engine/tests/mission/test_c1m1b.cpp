// Tests des Missionsskripts C1M1B (mission/scripts/c1m1b.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Dialogende, Knoten,
// Tod der Klappziele, falsche Waffe, Ende einer Sequenz, Zeit). Mit RESTTA_DATA: Tabellen, Logmarken und
// Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knotenauslöser im Wegnetz von c1m1b. Paket
// w7-skripte-training, umgestellt auf die gemeinsamen Ereignisse in w8-training (Ergebnistext über set_result_text).
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/weapons.h"
#include "game_data/locale.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/c1m1b.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

namespace {

constexpr double kTick = 1.0 / 30;

class FakeHost final : public ScriptHost {
public:
    game::units::UnitList& units() override { return units_; }
    game::EventQueue& events() override { return events_; }
    MsvcRand& rng() override { return rng_; }
    const LevelEntry& level() const override { return level_; }
    MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return nullptr; }
    world::World* world() override { return nullptr; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.place(req.position, req.yaw);
        return units_.add(u);
    }
    bool remove(UnitId id) override { return units_.remove(id); }
    std::optional<vec3> node_position(std::string_view note) const override {
        for (const auto& [k, v] : nodes)
            if (files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        objective_lines.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names.emplace_back(name);
        last_def = def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int, std::optional<vec3>) override {}
    void camera_move(vec3, vec3, vec3, vec3, float) override {}
    void camera_release() override {}
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }

    LevelEntry level_{6, "C1M1B"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    std::map<std::string, vec3> nodes;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

struct Run {
    FakeHost host;
    C1m1bScript script;
    UnitId cadet = kNoUnit;
    std::vector<UnitId> targets;
    uint64_t tick_no = 0;
    std::vector<GameEvent> seen;  // alle Ereignisse ab Create (Marken des Skripts)
    uint64_t cursor = 0;

    Run() {
        host.nodes = {{"LZ", {103.873077f, 288.335083f, 7.686274f}}, {"SS13", {402.0f, 170.0f, 7.7f}}};
        Unit c;
        c.side = Side::Human;
        c.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
        c.place({0.0f, 0.0f, 0.0f}, 0);
        cadet = host.units_.add(c);
        for (const int t : {0x2c, 0x2c, 0x2b, 0x2a, 0x2a, 0x2a}) {
            Unit p;
            p.side = Side::Computer;
            p.kind = game::units::UnitKind::Structure;
            p.type = static_cast<game::units::TypeId>(t);
            p.place({200.0f + static_cast<float>(targets.size()), 100.0f, 5.0f}, 0);
            targets.push_back(host.units_.add(p));
        }
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) { seen.push_back(e); });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0))); }
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.text = "C1M1B_Dialogue_SS" + std::to_string(number);
        host.events_.push(e);
        step();
    }
    void node(std::string_view note, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit == kNoUnit ? cadet : unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        host.events_.push(e);
        step();
    }
    // Klappziel zerstört (game/projectiles.cpp: UnitKilled mit a = Typ).
    void kill(UnitId id) {
        Unit* u = host.units_.find(id);
        u->flags |= game::units::UnitDead;
        host.events_.push(EventKind::UnitKilled, id, cadet, static_cast<int32_t>(u->type));
        step();
    }
    void wrong_weapon(int weapon) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(game::kSignalPopWrongWeapon);
        e.unit = targets[0];
        e.other = cadet;
        e.a = 0x932;
        e.b = weapon;
        host.events_.push(e);
        step();
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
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
};

}  // namespace

TEST("mission: C1M1B Create zählt Klappziele, legt Symbole an und spielt Musik") {
    Run r;
    CHECK_EQ(r.host.lines.at(0), std::string("C1M1B: Create"));
    CHECK_EQ(r.count("C1M1B: Play music"), 1);
    CHECK_EQ(r.count("Number of popup targets to destroy = 6"), 1);
    CHECK_EQ(r.script.targets_left(), 6);
    CHECK_EQ(r.script.target_icons().size(), static_cast<size_t>(6));
    CHECK_EQ(r.signals(kSignalC1m1bIcon), 6);
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], 10);
    CHECK_EQ(r.script.state(), static_cast<int>(kC1m1bStateLaunch));
    // Fabrik aus mission/scripts/scripts.h liefert das Skript.
    const auto s = make_c1m1b();
    REQUIRE(s != nullptr);
    CHECK(s->name() == std::string_view("C1M1B"));
}

TEST("mission: C1M1B Ablauf von der Landung bis Mission completed (Won)") {
    Run r;
    r.step();
    // Erstes Bild: Landung am Knoten LZ mit Blick (1, 0, 0), Zieltext 0x273, SS1, Zeitgeber 600 s.
    const GameEvent* launch = r.last_signal(kSignalLaunch);
    REQUIRE(launch != nullptr);
    CHECK_NEAR(launch->pos.x, 103.873077f, 1e-4f);
    CHECK_NEAR(launch->value, 0.0f, 1e-6f);
    CHECK_EQ(r.script.state(), static_cast<int>(kC1m1bStateTargets));
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.front(), 0x273);
    REQUIRE(!r.host.dialogues.empty());
    CHECK_EQ(r.host.dialogues.back(), 1);
    CHECK_EQ(r.host.dialogue_names.back(), std::string("C1M1B_Dialogue_SS1"));
    CHECK_EQ(r.host.last_def.speech, 0x4f);
    const GameEvent* timer = r.last_signal(kSignalC1m1bTimer);
    REQUIRE(timer != nullptr);
    CHECK_NEAR(timer->value, 600.0f, 1e-3f);
    CHECK(r.script.timer_running());
    // Ende SS1, 6 s später Zieltext 0x270 und SS2.
    r.seconds(3.0);
    r.finish_dialogue(1);
    CHECK_EQ(r.count("C1M1B: End dialog C1M1B_Dialogue_SS1 ()"), 1);
    r.seconds(5.9);
    CHECK_EQ(r.host.dialogues.back(), 1);
    r.seconds(0.2);
    CHECK_EQ(r.host.dialogues.back(), 2);
    CHECK_EQ(r.host.objective_lines.back(), 0x270);
    r.finish_dialogue(2);
    // Alle sechs Klappziele zerstören: das letzte schaltet auf Zustand 2 mit SS12 und Symbol am Landepunkt.
    for (size_t i = 0; i + 1 < r.targets.size(); ++i) r.kill(r.targets[i]);
    CHECK_EQ(r.script.targets_left(), 1);
    CHECK_EQ(r.script.state(), static_cast<int>(kC1m1bStateTargets));
    r.kill(r.targets.back());
    CHECK_EQ(r.script.targets_left(), 0);
    CHECK_EQ(r.script.state(), static_cast<int>(kC1m1bStateReturn));
    CHECK_EQ(r.host.dialogues.back(), 12);
    const GameEvent* lz_icon = r.last_signal(kSignalC1m1bIcon);
    REQUIRE(lz_icon != nullptr);
    CHECK_EQ(lz_icon->a, 0xf);
    CHECK_EQ(lz_icon->b, 1);
    CHECK(r.script.target_icons().empty());
    r.finish_dialogue(12);
    // Zurück zum Landepunkt: SS6, dessen Ende meldet den Sieg im nächsten Bild.
    r.node("LZ");
    CHECK_EQ(r.host.dialogues.back(), 6);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.node("LZ");  // zweimal: nur ein SS6
    CHECK_EQ(std::count(r.host.dialogues.begin(), r.host.dialogues.end(), 6), 1);
    r.finish_dialogue(6);
    CHECK_EQ(r.count("C1M1B: End dialog C1M1B_Dialogue_SS6 ()"), 1);
    CHECK_EQ(r.count("C1M1B: Mission completed"), 1);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.state(), static_cast<int>(kC1m1bStateDone));
    CHECK(r.host.status_.objective == kC1m1bStateDone);
    const std::string dbg = r.script.debug_state();
    CHECK(dbg.find("c1m1b_zustand: 3") != std::string::npos);
    CHECK(dbg.find("c1m1b_klappziele: 0") != std::string::npos);
}

TEST("mission: C1M1B Restzeit 450, 300, 150 s spielt SS3, SS4, SS5 je einmal") {
    Run r;
    r.step();
    r.finish_dialogue(1);
    const auto has = [&](int n) { return std::count(r.host.dialogues.begin(), r.host.dialogues.end(), n); };
    r.seconds(149.0);
    CHECK_EQ(has(3), 0);
    r.seconds(2.0);
    CHECK_EQ(has(3), 1);
    r.seconds(149.0);
    CHECK_EQ(has(4), 1);
    r.seconds(150.0);
    CHECK_EQ(has(5), 1);
    CHECK_EQ(has(3), 1);
    CHECK_EQ(has(4), 1);
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M1B Zeit abgelaufen: SS7, dann Niederlage mit Ergebnistext 0x276 (Lost)") {
    Run r;
    r.step();
    r.finish_dialogue(1);
    r.kill(r.targets[0]);
    r.seconds(599.0);
    CHECK_EQ(r.count("C1M1B: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."), 0);
    r.seconds(1.5);
    CHECK_EQ(r.count("C1M1B: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."), 1);
    CHECK_EQ(r.host.dialogues.back(), 7);
    CHECK(!r.script.timer_running());
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.finish_dialogue(7);
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission failed"));
    // Ergebnistext über ScriptHost::set_result_text (Vorgabe setzt MissionStatus::result_line), keine Marke mehr.
    CHECK_EQ(r.host.status_.result_line, 0x276);
    CHECK_EQ(r.signals("c1m1b_result_text"), 0);
    CHECK_EQ(r.script.state(), static_cast<int>(kC1m1bStateDone));
    // Nach Ablauf zählt die Zeit nicht weiter, ein zweites Ablaufen gibt es nicht.
    r.seconds(700.0);
    CHECK_EQ(r.count("C1M1B: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."), 1);
}

TEST("mission: C1M1B falsche Waffe: Gewehre SS10 mit 0x271, Raketen SS11 mit 0x272, je Waffenart einmal") {
    Run r;
    r.step();
    const auto has = [&](int n) { return std::count(r.host.dialogues.begin(), r.host.dialogues.end(), n); };
    r.wrong_weapon(0xbe);  // Smart Rifle
    CHECK_EQ(has(10), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x271);
    r.wrong_weapon(0xbf);  // dieselbe Waffenart: nichts
    CHECK_EQ(has(10), 1);
    r.wrong_weapon(0xa7);  // Leichtgewehr: eigener Merker, dieselbe Folge
    CHECK_EQ(has(10), 2);
    r.wrong_weapon(0x54);  // Rakete
    CHECK_EQ(has(11), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x272);
    r.wrong_weapon(0x53);
    r.wrong_weapon(0xaa);  // andere Waffe: nichts
    CHECK_EQ(has(11), 1);
    CHECK_EQ(has(10), 2);
}

TEST("mission: C1M1B Knoten: SS13 einmal, SS2 ohne Wirkung, LZ vor dem Ende der Klappziele ohne Dialog") {
    Run r;
    r.step();
    const size_t n = r.host.dialogues.size();
    r.node("SS2");
    r.node("LZ");
    CHECK_EQ(r.host.dialogues.size(), n);
    r.node("SS13");
    r.node("ss13");
    CHECK_EQ(r.host.dialogues.size(), n + 1);
    CHECK_EQ(r.host.dialogues.back(), 13);
    // Einheit der Partei Computer löst nichts aus.
    r.node("SS13", r.targets[0]);
    CHECK_EQ(r.host.dialogues.size(), n + 1);
    // Tod und Wecken eines Terraners: nur Logzeilen.
    r.host.events_.push(EventKind::UnitAwake, r.cadet);
    r.step();
    CHECK_EQ(r.count("C1M1B: Terran awake UnitID=1"), 1);
}

TEST("mission: C1M1B Resurrect (0x939) zählt die Neustarts, landet neu, SS8 bei Ablauf") {
    Run r;
    r.step();
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(kSignalC1m1bMessage);
    e.a = 0x939;
    r.host.events_.push(e);
    r.step();
    CHECK_EQ(r.script.restarts(), 1);
    CHECK_EQ(r.signals(kSignalLaunch), 2);
    CHECK_EQ(r.signals(kSignalC1m1bTimer), 2);
    r.seconds(601.0);
    CHECK_EQ(r.host.dialogues.back(), 8);
}

TEST("mission: C1M1B Ende einer Sequenz (SequenceEnded, 0xc13) schreibt nur die Logzeile, keine alten Marken") {
    Run r;
    r.step();
    const size_t dialogues = r.host.dialogues.size();
    GameEvent e;
    e.kind = EventKind::SequenceEnded;
    e.a = 3;
    e.text = "Export/SSE/irgendwas.SSE";
    r.host.events_.push(e);
    r.step();
    CHECK_EQ(r.count("C1M1B: Scripted Sequence Dying (pSSTask=00000003) (pSSDef=00000000)"), 1);
    CHECK_EQ(r.host.dialogues.size(), dialogues);
    CHECK(r.host.outcome == MissionOutcome::Running);
    // Das Skript schickt nur noch gemeinsame Arten und Marken ohne eigene Art (13.27 d).
    for (const GameEvent& s : r.seen) {
        if (s.kind != EventKind::ScriptSignal) continue;
        CHECK(s.text == kSignalLaunch || s.text == kSignalC1m1bIcon || s.text == kSignalC1m1bTimer);
    }
}

TEST("mission: C1M1B Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto dialogues = c1m1b_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m1bDialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m1bDialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i) + 1);
        CHECK_EQ(d.address, 0x57b4a0u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
    }
    // Logmarken (wörtlich, mit dem Zeilenumbruch von bt_log); "End dialog" in Tabellenreihenfolge, leere Klammer.
    const struct {
        uint32_t address;
        const char* text;
    } marks[] = {
        {0x57b954, "C1M1B: Create"},
        {0x57b940, "C1M1B: Play music"},
        {0x57b914, "Number of popup targets to destroy = %d"},
        {0x57b904, "C1M1B: Destroy"},
        {0x57b8bc, "C1M1B: Terran awake UnitID=%d"},
        {0x57b8dc, "C1M1B: Terran unit killed UnitID=%d"},
        {0x57b884, "C1M1B: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."},
        {0x57b964, "C1M1B: Mission completed"},
        {0x57b844, "C1M1B: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
        {0x57b818, "C1M1B: End dialog C1M1B_Dialogue_SS1 ()"},
        {0x57b7ec, "C1M1B: End dialog C1M1B_Dialogue_SS2 ()"},
        {0x57b7c0, "C1M1B: End dialog C1M1B_Dialogue_SS3 ()"},
        {0x57b794, "C1M1B: End dialog C1M1B_Dialogue_SS4 ()"},
        {0x57b768, "C1M1B: End dialog C1M1B_Dialogue_SS5 ()"},
        {0x57b73c, "C1M1B: End dialog C1M1B_Dialogue_SS6 ()"},
        {0x57b710, "C1M1B: End dialog C1M1B_Dialogue_SS7 ()"},
        {0x57b6e4, "C1M1B: End dialog C1M1B_Dialogue_SS8 ()"},
        {0x57b6b8, "C1M1B: End dialog C1M1B_Dialogue_SS9 ()"},
        {0x57b68c, "C1M1B: End dialog C1M1B_Dialogue_SS10 ()"},
        {0x57b660, "C1M1B: End dialog C1M1B_Dialogue_SS11 ()"},
        {0x57b634, "C1M1B: End dialog C1M1B_Dialogue_SS12 ()"},
        {0x57b608, "C1M1B: End dialog C1M1B_Dialogue_SS13 ()"},
    };
    for (const auto& m : marks) CHECK_EQ(exe.cstring(m.address), std::string(m.text) + "\n");
    // Notizen und Typname-freie Bezeichner.
    CHECK_EQ(exe.cstring(0x5753e0), std::string(kC1m1bNodeLz));
    CHECK_EQ(exe.cstring(0x574718), std::string(kC1m1bNodeSs13));
    CHECK_EQ(exe.cstring(0x56ddb8), std::string(kC1m1bNodeSs2));
    CHECK_EQ(exe.cstring(0x57513c), std::string(kSignalLaunch));
    // Zahlen.
    const C1m1bValues& v = c1m1b_values();
    const auto f64 = [&](uint32_t va) {
        const auto b = exe.bytes(va, 8);
        double d = 0;
        if (b.size() == 8) std::memcpy(&d, b.data(), 8);
        return d;
    };
    CHECK_EQ(f64(0x55c8f8), v.warn_seconds[0]);
    CHECK_EQ(f64(0x55c8f0), v.warn_seconds[1]);
    CHECK_EQ(f64(0x55c8e8), v.warn_seconds[2]);
    const auto in_code = [&](uint32_t start, size_t len, std::vector<uint8_t> pattern) {
        const auto b = exe.bytes(start, len);
        if (b.size() < pattern.size()) return false;
        return std::search(b.begin(), b.end(), pattern.begin(), pattern.end()) != b.end();
    };
    const auto le32 = [](uint8_t prefix, uint32_t u) {
        std::vector<uint8_t> p;
        if (prefix) p.push_back(prefix);
        for (int i = 0; i < 4; ++i) p.push_back(static_cast<uint8_t>(u >> (8 * i)));
        return p;
    };
    const auto f32bits = [](float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        return u;
    };
    // 0x4e8df0: push 0x44160000 (600.0), push 0x1770 (6000), push 0x8000000 (Ladegruppe), Zieltexte, Waffentypen.
    CHECK(in_code(0x4e8df0, 2334, le32(0x68, f32bits(v.timer_seconds))));
    CHECK(in_code(0x4e8df0, 2334, le32(0x68, static_cast<uint32_t>(v.ss2_delay_ms))));
    CHECK(in_code(0x4e8df0, 2334, le32(0x68, v.sound_group)));
    CHECK(in_code(0x4e8df0, 2334, le32(0x68, static_cast<uint32_t>(v.line_ss2))));
    CHECK(in_code(0x4e8df0, 2334, le32(0x68, static_cast<uint32_t>(v.line_rifle))));
    CHECK(in_code(0x4e8df0, 2334, le32(0x68, static_cast<uint32_t>(v.line_missile))));
    // Nachricht 0x932 (0x4e9468 bis 0x4e9495): cmp ecx, 0xa7 / 0xa8 / 0xbe / 0xbf (81 f9 imm32), 0x53 / 0x54 (83 f9).
    for (const int w : {v.wrong_light_rifle[0], v.wrong_light_rifle[1], v.wrong_smart_rifle[0],
                        v.wrong_smart_rifle[1]})
        CHECK(in_code(0x4e9468, 0x30, {0x81, 0xf9, static_cast<uint8_t>(w), 0x00, 0x00, 0x00}));
    for (const int w : {v.wrong_missile[0], v.wrong_missile[1]})
        CHECK(in_code(0x4e9468, 0x30, {0x83, 0xf9, static_cast<uint8_t>(w)}));
    // 0x4e9760: Zieltext 0x273, Blick (1, 0, 0); 0x4e9810: Ergebnistext 0x276.
    CHECK(in_code(0x4e9760, 167, le32(0x68, static_cast<uint32_t>(v.line_launch))));
    CHECK(in_code(0x4e9760, 167, le32(0, f32bits(v.launch_facing.x))));
    CHECK(in_code(0x4e9810, 265, le32(0x68, static_cast<uint32_t>(v.line_failed))));
    // 0x4e99a0: Klappzieltypen.
    for (const int t : {v.popup_blue, v.popup_green, v.popup_red})
        CHECK(in_code(0x4e99a0, 265, {0x83, 0xf8, static_cast<uint8_t>(t)}));
    // Leveltabelle: Klasse 6, Musik +0x74 = 10 (Create spielt sie).
    const uint32_t entry = 0x596478 + 2 * 200;
    CHECK_EQ(exe.cstring(exe.u32(entry + 4)), std::string("C1M1B"));
    CHECK_EQ(exe.i32(entry), 6);
    CHECK_EQ(exe.i32(entry + 0x74), 10);
}

TEST("mission: C1M1B Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C1m1bValues& v = c1m1b_values();
    for (const int line : {v.line_launch, v.line_ss2, v.line_rifle, v.line_missile, v.line_failed})
        CHECK(!loc->line(line).empty());
}

TEST("mission: C1M1B Knotenauslöser im Wegnetz von c1m1b") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m1b");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    for (const std::string_view note : {kC1m1bNodeLz, kC1m1bNodeSs13, kC1m1bNodeSs2}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        REQUIRE(n != nav::kNoIndex);
        CHECK((mesh.node(n).flags & MissionController::kTriggerNodeFlag) != 0);
        const auto r = mesh.region_at(mesh.node(n).pos);
        if (!r) {
            test::fail(__FILE__, __LINE__, "keine Region unter " + std::string(note));
            continue;
        }
        CHECK_EQ(mesh.region(*r).node, n);
    }
}

TEST("mission: C1M1B Klappziele der Karte c1m1b: 8 rot, 4 grün, 8 blau (20, so viele Symbole hat das Original)") {
    // Die Klappziele entstehen aus den Kartenobjekten der Klassen "Target Red/Green/Blue" (mission/units.h,
    // mission_object_callbacks_register_4f0df0); Create zählt sie über die Typen 0x2c, 0x2b, 0x2a.
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto map = world::load_map_file(fs, "c1m1b");
    REQUIRE(map.ok());
    int red = 0, green = 0, blue = 0;
    for (const world::Instance& in : map->instances) {
        std::string cls = in.model < map->models.size() ? map->models[in.model].class_name : std::string();
        if (cls.empty()) cls = in.class_name;
        red += cls == "Target Red" ? 1 : 0;
        green += cls == "Target Green" ? 1 : 0;
        blue += cls == "Target Blue" ? 1 : 0;
    }
    CHECK_EQ(red, 8);
    CHECK_EQ(green, 4);
    CHECK_EQ(blue, 8);
}
