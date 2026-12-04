// Tests des Missionsskripts C1M6 (mission/scripts/c1m6.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Knoten betreten,
// Dialogende, Zeit, Tod von Einheiten, Fang eines Bugs, Ende und Meldungen der Skriptsequenzen, Rückholung durch die
// Steuerung). Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Knoten im Wegnetz und Einheiten
// der Platzierung von c1m6. Paket w7-skripte-c1m6.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/scripts/c1m6.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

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
        u.model = req.model;
        u.label = req.label;
        u.place(req.position, req.yaw);
        return units_.add(u);
    }
    bool remove(UnitId id) override {
        removed.push_back(id);
        return units_.remove(id);
    }
    std::optional<vec3> node_position(std::string_view note) const override {
        for (const auto& [k, v] : nodes)
            if (files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override { objective_lines.push_back(line); }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names.emplace_back(name);
        last_def = def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    void camera_move(vec3, vec3, vec3, vec3, float) override {}
    void camera_release() override { ++releases; }
    void set_hud_enabled(uint32_t) override {}
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }

    LevelEntry level_{13, "C1M6"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    std::map<std::string, vec3> nodes;
    std::vector<UnitId> removed;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    int releases = 0;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

UnitId add_unit(FakeHost& h, Side side, std::string label, uint32_t flags, int type = -1, int slot = -1) {
    Unit u;
    u.side = side;
    u.label = std::move(label);
    u.flags = flags;
    u.type = type < 0 ? game::units::kNoType : static_cast<game::units::TypeId>(type);
    u.kind = side == Side::Human ? game::units::UnitKind::Soldier : game::units::UnitKind::Bug;
    u.platoon_slot = slot;
    u.place({100, 100, 0}, 0);
    return h.units_.add(u);
}

// Szene: Leutnant (Platz 0) mit Fangwaffe 0xba, Soldat (Platz 1) mit Fangwaffe 0xbb, Soldat (Platz 7) ohne,
// Wagenbugs und Hüpfer des Computers.
struct Run {
    FakeHost host;
    C1m6Script script;
    UnitId lieutenant = kNoUnit, catcher = kNoUnit, rifle = kNoUnit, owen = kNoUnit;
    std::vector<UnitId> chariots, hoppers;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> seen;

    Run() {
        host.nodes = {{"SS3", {300, 300, 5}}, {"RZone", {600, 1100, 3}}};
        lieutenant = add_unit(host, Side::Human, "", game::units::UnitLeader | game::units::UnitStrikeTeam, -1, 0);
        host.units_.find(lieutenant)->weapons[0].type = static_cast<game::units::TypeId>(0xba);
        catcher = add_unit(host, Side::Human, "", game::units::UnitStrikeTeam, -1, 1);
        host.units_.find(catcher)->weapons[1].type = static_cast<game::units::TypeId>(0xbb);
        rifle = add_unit(host, Side::Human, "", game::units::UnitStrikeTeam, -1, 7);
        for (int i = 0; i < 3; ++i) chariots.push_back(add_unit(host, Side::Computer, "", 0, 0x10));
        for (int i = 0; i < 2; ++i) hoppers.push_back(add_unit(host, Side::Computer, "", 0, 0x13));
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) {
            if (e.kind == EventKind::ScriptSignal) seen.push_back(e);
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(s * 30 + 0.5)); }
    void push(GameEvent e) {
        host.events_.push(std::move(e));
        step();
    }
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.text = "C1M6_Dialogue_" + std::to_string(number);
        push(e);
    }
    void node(std::string_view note, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit == kNoUnit ? lieutenant : unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        push(e);
    }
    void message(int32_t msg, int32_t b = 0, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(kSignalC1m6Message);
        e.a = msg;
        e.b = b;
        e.unit = unit;
        push(e);
    }
    void kill(UnitId id) {
        Unit* u = host.units_.find(id);
        u->flags |= game::units::UnitDead;
        host.events_.push(EventKind::UnitKilled, id, kNoUnit, static_cast<int32_t>(u->type));
        step();
    }
    bool logged(std::string_view line) const {
        return std::find(host.lines.begin(), host.lines.end(), std::string(line)) != host.lines.end();
    }
    std::string state_line(int s) const { return "C1M6 Changed State [" + std::to_string(s) + "]"; }
    std::vector<GameEvent> signals(std::string_view text) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.text == text) out.push_back(e);
        return out;
    }
    int last_dialogue() const { return host.dialogues.empty() ? 0 : host.dialogues.back(); }

    // Von Create bis Zustand 5 (Landung, SS1, 15 s).
    void to_state_5() {
        message(0xc13, kC1m6SeqDrop);
        node("SS1");
        finish_dialogue(1);
        seconds(15.1);
    }
    // Weiter bis Zustand 0xc mit Fang, SS3, Sequenz s3, 9 s, SS4.
    void to_state_c() {
        to_state_5();
        message(0x91f, 0x10);
        finish_dialogue(6);
        seconds(2.1);
        node("SS3");
        message(0xc13, kC1m6SeqS3);
        seconds(9.1);
        node("SS4", catcher);
    }
    // Sequenz s4 legt Owen an und meldet ihn (0x93d, Rolle 2), dann Ende von s4 und 23,3 s.
    void to_state_e() {
        to_state_c();
        owen = add_unit(host, Side::Human, "", 0, 213);
        message(0x93d, 2, owen);
        message(0xc13, kC1m6SeqS4);
        seconds(23.4);
    }
};

}  // namespace

TEST("mission: C1M6 Fabrik liefert das Skript") {
    const auto s = make_c1m6();
    REQUIRE(s != nullptr);
    CHECK_EQ(s->name(), std::string_view("C1M6"));
}

TEST("mission: C1M6 Create startet die Sequenzen initialize und sDROP und legt Marken und Zone an") {
    Run r;
    CHECK(r.logged(r.state_line(1)));
    CHECK(r.logged(r.state_line(2)));
    CHECK_EQ(r.script.state(), 2);
    const auto seq = r.signals(kSignalC1m6Sequence);
    REQUIRE(seq.size() == 2);
    CHECK_EQ(seq[0].a, static_cast<int32_t>(kC1m6SeqInit));
    CHECK_EQ(seq[1].a, static_cast<int32_t>(kC1m6SeqDrop));
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.back(), 0x2b3);
    CHECK_EQ(r.signals(kSignalC1m6Marker).size(), 3u);
    const auto rz = r.signals(kSignalC1m6RetrievalZone);
    REQUIRE(rz.size() == 1);
    CHECK_EQ(rz[0].a, 1);
    CHECK_EQ(rz[0].pos.y, 1100.0f);
    CHECK_EQ(r.signals(kSignalC1m6Fortwalls).size(), 1u);
    CHECK(r.script.debug_state().find("c1m6_zustand: 2") != std::string::npos);
}

TEST("mission: C1M6 Ablauf mit Fang, Owen und Rückholung bis zum Sieg (Won)") {
    Run r;
    // Landung zu Ende, SS1: Dialog 1, Zeitgeber 15 s.
    r.message(0x915);
    CHECK_EQ(r.host.music.back(), 15);
    r.message(0x916);
    CHECK(r.logged("Dropship complete!"));
    r.message(0xc13, kC1m6SeqDrop);
    CHECK(r.logged(r.state_line(3)));
    r.node("SS1");
    CHECK(r.logged(r.state_line(4)));
    CHECK_EQ(r.last_dialogue(), 1);
    CHECK_EQ(r.host.last_def.speech, 0x96);
    CHECK(r.script.timer_running());
    r.finish_dialogue(1);
    CHECK_EQ(r.host.releases, 1);
    r.seconds(14.5);
    CHECK_EQ(r.script.state(), 4);
    r.seconds(0.6);
    CHECK(r.logged(r.state_line(5)));
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 5);
    // Fang des Wagenbugs: Zugwert 0xb0, Dialog 6, Zustand 6.
    r.message(0x91f, 0x13);  // falscher Typ: ohne Wirkung
    CHECK_EQ(r.script.state(), 5);
    r.message(0x91f, 0x10);
    CHECK(r.logged(r.state_line(6)));
    CHECK_EQ(r.signals(kSignalC1m6Platoon).back().a, 0xb0);
    CHECK_EQ(r.last_dialogue(), 6);
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 6);
    r.finish_dialogue(6);
    r.seconds(2.1);
    // SS3: Sequenz s3 mit der Einheit an SS3, Zustand 9; Ende von s3: Musik, Zustand 10, Ton nach 9 s.
    r.node("SS3");
    CHECK(r.logged(r.state_line(9)));
    auto seq = r.signals(kSignalC1m6Sequence);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m6SeqS3));
    CHECK_EQ(seq.back().unit, r.lieutenant);
    r.message(0xc13, kC1m6SeqS3);
    CHECK(r.logged(r.state_line(10)));
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 10);
    r.seconds(9.1);
    CHECK(r.logged(r.state_line(11)));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), 0x9e) != r.host.effects.end());
    // SS4: Ton aus, Sequenz s4 mit der Einheit an SS4.
    r.node("SS4", r.catcher);
    CHECK(r.logged(r.state_line(12)));
    seq = r.signals(kSignalC1m6Sequence);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m6SeqS4));
    CHECK_EQ(seq.back().unit, r.catcher);
    CHECK_EQ(r.signals(kSignalC1m6Sound).back().b, 0);
    // Sequenz s4 meldet Owen (Rolle 2) und endet; 23,3 s später Wanzenlöcher Modus 2.
    r.owen = add_unit(r.host, Side::Human, "", 0, 213);
    r.message(0x93d, 2, r.owen);
    CHECK_EQ(r.script.role(2), r.owen);
    r.message(0xc13, kC1m6SeqS4);
    CHECK(r.logged(r.state_line(13)));
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 13);
    r.seconds(23.0);
    CHECK_EQ(r.script.state(), 13);
    r.seconds(0.4);
    CHECK(r.logged(r.state_line(14)));
    CHECK_EQ(r.signals(kSignalC1m6Bugholes).back().a, 2);
    // Owen erreicht SS3: Dialog 3, Zustand 0xf; nach 45 s Dialog 4, Hüpfer und Wagenbugs weg, Zustand 0x10.
    r.node("SS3", r.owen);
    CHECK(r.logged(r.state_line(15)));
    CHECK_EQ(r.last_dialogue(), 3);
    r.seconds(45.2);
    CHECK(r.logged(r.state_line(16)));
    CHECK_EQ(r.last_dialogue(), 4);
    CHECK_EQ(r.host.removed.size(), 5u);
    CHECK_EQ(r.signals(kSignalC1m6UnitMessage).back().unit, r.owen);
    // 120 s: Dialog 5 (vorgemerkt, Dialog 4 läuft noch nicht ab), Zone frei, Zustand 0x11, nach 20 s Rückholboot.
    r.finish_dialogue(4);
    r.seconds(120.1);
    CHECK(r.logged(r.state_line(17)));
    CHECK_EQ(r.last_dialogue(), 5);
    CHECK_EQ(r.signals(kSignalC1m6RetrievalZone).back().a, 4);
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 17);
    r.seconds(20.1);
    CHECK(r.logged(r.state_line(18)));
    CHECK_EQ(r.signals(kSignalC1m6RetrievalZone).back().a, 2);
    seq = r.signals(kSignalC1m6Sequence);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m6SeqRetIn));
    CHECK_EQ(r.signals(kSignalC1m6Bugholes).back().a, 4);
    // Ende von RET_IN: Zone öffnet, die Steuerung holt das Strike-Team zurück.
    r.message(0xc13, kC1m6SeqRetIn);
    CHECK_EQ(r.signals(kSignalC1m6RetrievalZone).back().a, 3);
    CHECK_EQ(r.script.state(), 18);
    for (const UnitId id : {r.lieutenant, r.catcher, r.rifle}) r.host.units_.find(id)->flags |= game::units::UnitHidden;
    r.step();
    CHECK(r.logged(r.state_line(19)));
    CHECK_EQ(r.signals(kSignalC1m6Platoon).back().a, 0xac);
    CHECK_EQ(r.signals(kSignalC1m6Sequence).back().a, static_cast<int32_t>(kC1m6SeqRetOut));
    CHECK_EQ(r.host.music.back(), 8);
    r.seconds(21.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.4);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    r.seconds(30.0);
    CHECK((r.script.bits() & kC1m6BitFinished) != 0);
}

TEST("mission: C1M6 Dialoge werden vorgemerkt, solange einer läuft (flag_40000_set_138)") {
    Run r;
    r.to_state_5();
    // Dialog 1 ist zu Ende und nach 2 s frei; Fang spielt Dialog 6 sofort.
    r.message(0x91f, 0x10);
    CHECK_EQ(r.last_dialogue(), 6);
    // SS2 während Dialog 6: kein neuer Dialog; SS9 in Zustand 7: Dialog 7 vorgemerkt.
    r.node("SS2");
    CHECK(r.logged(r.state_line(7)));
    r.node("SS9");
    CHECK(r.logged(r.state_line(8)));
    CHECK_EQ(r.last_dialogue(), 6);
    CHECK_EQ(r.script.queued_dialogue(), 7);
    CHECK_EQ(r.host.objective_lines.back(), 0x2b9);
    r.finish_dialogue(6);
    r.seconds(1.9);
    CHECK_EQ(r.last_dialogue(), 6);
    r.seconds(0.3);
    CHECK_EQ(r.last_dialogue(), 7);
}

TEST("mission: C1M6 ohne Fangwaffe: Dialog 7, Ziel 0x2b9, Zustand 8") {
    Run r;
    r.to_state_5();
    r.kill(r.lieutenant);
    CHECK_EQ(r.script.state(), 5);  // Soldat auf Platz 1 trägt noch 0xbb
    r.kill(r.rifle);
    CHECK_EQ(r.script.state(), 5);
    r.kill(r.catcher);
    CHECK(r.logged(r.state_line(8)));
    CHECK_EQ(r.last_dialogue(), 7);
    CHECK_EQ(r.host.objective_lines.back(), 0x2b9);
    CHECK((r.script.bits() & kC1m6BitNoCapture) != 0);
    // Der Einsatz läuft weiter (verloren wird über die Steuerung, Leutnant tot).
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M6 Owen tot: ohne Dialog 4 und ohne Zugwert 0xac zum Sieg") {
    Run r;
    r.to_state_e();
    CHECK_EQ(r.script.state(), 14);
    r.kill(r.owen);
    CHECK(r.logged(r.state_line(16)));
    CHECK_EQ(r.last_dialogue(), 3);
    CHECK_EQ(r.signals(kSignalC1m6Fortwalls).back().a, 1);
    r.finish_dialogue(3);
    r.seconds(120.1);
    r.seconds(20.1);
    CHECK_EQ(r.script.state(), 18);
    for (const UnitId id : {r.lieutenant, r.catcher, r.rifle}) r.host.units_.remove(id);
    r.step();
    CHECK_EQ(r.script.state(), 19);
    for (const GameEvent& e : r.signals(kSignalC1m6Platoon)) CHECK(e.a != 0xac);
    r.seconds(22.2);
    CHECK(r.host.outcome == MissionOutcome::Won);
}

TEST("mission: C1M6 Rückholung über 0x935 und Owen wartet 45 s") {
    Run r;
    r.to_state_e();
    // Owen kommt nicht: nach 45 s in Zustand 0xe passiert nichts (Zustand 0xf zählt erst ab Owen an SS3).
    r.seconds(46.0);
    CHECK_EQ(r.script.state(), 14);
    // Rückholung angefordert: Zone frei, Zustand 0x11.
    r.message(0x935);
    CHECK(r.logged(r.state_line(17)));
    CHECK_EQ(r.signals(kSignalC1m6RetrievalZone).back().a, 4);
    r.seconds(20.1);
    CHECK_EQ(r.script.state(), 18);
}

TEST("mission: C1M6 Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto dialogues = c1m6_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m6DialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m6Dialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i) + 1);
        CHECK_EQ(d.address, 0x579ed8u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
    }
    for (const C1m6Sequence& s : c1m6_sequences()) CHECK_EQ(exe.cstring(s.path_address), std::string(s.path));
    const auto table = c1m6_state_table();
    REQUIRE(table.size() == 21);
    for (size_t i = 0; i < table.size(); ++i) CHECK_EQ(exe.i32(0x579e84 + static_cast<uint32_t>(i) * 4), table[i]);
    const C1m6Values& v = c1m6_values();
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c564), v.owen_wait_seconds);
    CHECK_EQ(exe.f32(0x55c864), v.victory_seconds);
    CHECK_EQ(exe.f32(0x579e78), v.beacon_position.x);
    CHECK_EQ(exe.f32(0x579e7c), v.beacon_position.y);
    CHECK_EQ(exe.f32(0x579e80), v.beacon_position.z);
    CHECK_EQ(exe.i32(0x596478 + 8 * 200 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + 8 * 200 + 4)), std::string("C1M6"));
    const auto in_code = [&](uint32_t start, size_t len, std::vector<uint8_t> pattern) {
        const auto b = exe.bytes(start, len);
        if (b.size() < pattern.size()) return false;
        return std::search(b.begin(), b.end(), pattern.begin(), pattern.end()) != b.end();
    };
    const auto le = [](uint8_t prefix, uint32_t u) {
        std::vector<uint8_t> p;
        if (prefix) p.push_back(prefix);
        for (int i = 0; i < 4; ++i) p.push_back(static_cast<uint8_t>(u >> (8 * i)));
        return p;
    };
    const auto lef = [&](uint8_t prefix, float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        return le(prefix, u);
    };
    for (const int ms : {v.timers.state4_ms, v.timers.state10_ms, v.timers.state13_ms, v.timers.state16_ms,
                         v.timers.state17_ms})
        CHECK(in_code(0x4e35f0, 1825, le(0x68, static_cast<uint32_t>(ms))));
    CHECK(in_code(0x4e35f0, 1825, le(0x68, static_cast<uint32_t>(v.beacon_sound))));
    CHECK(in_code(0x4e35f0, 1825, le(0x68, static_cast<uint32_t>(v.speech))));
    CHECK(in_code(0x4e35f0, 1825, le(0x68, static_cast<uint32_t>(v.capture_failed_line))));
    CHECK(in_code(0x4e3580, 111, le(0x68, static_cast<uint32_t>(v.objective_base))));
    CHECK(in_code(0x4e27f0, 3042, le(0x68, static_cast<uint32_t>(v.objective_line))));
    CHECK(in_code(0x4e27f0, 3042, le(0x68, static_cast<uint32_t>(v.capture_failed_line))));
    CHECK(in_code(0x4e27f0, 3042, lef(0, v.marker_point.x)));
    CHECK(in_code(0x4e27f0, 3042, lef(0, v.marker_point.y)));
    // Typen 0x22 und 0x41 in collect_type_22_by_34e_4e3430, Fangwaffen als Bereich 0xb9 < t < 0xbc in 0x4e27f0.
    CHECK(in_code(0x4e3430, 298, {0x83, 0x7f, 0x1c, static_cast<uint8_t>(v.bughole_type)}));
    CHECK(in_code(0x4e3430, 298, {0xbb, static_cast<uint8_t>(v.fortwall_type), 0x00, 0x00, 0x00}));
    // Logmarken und Namen.
    CHECK_EQ(exe.cstring(0x57a040), std::string("C1M6 Changed State [%d]\n"));
    CHECK_EQ(exe.cstring(0x56dd54), std::string("Dropship complete!\n"));
    for (const auto& [addr, note] : std::vector<std::pair<uint32_t, std::string>>{
             {0x5690b8, "SS1"}, {0x56ddb8, "SS2"}, {0x579f80, "SS9"}, {0x56dd80, "SS3"}, {0x56dd68, "SS4"},
             {0x56ddcc, "RZone"}})
        CHECK_EQ(exe.cstring(addr), note);
    const game::units::TypeCatalog types(game::units::type_table());
    CHECK_EQ(types.name_of(v.capture_weapon_a), std::string_view("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0"));
    CHECK_EQ(types.name_of(v.capture_weapon_b), std::string_view("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_1"));
    CHECK_EQ(types.name_of(v.capture_type), std::string_view("ST_UNIT_TYPE_BUG_CHARIOT"));
    CHECK_EQ(types.name_of(v.hopper_type), std::string_view("ST_UNIT_TYPE_BUG_HOPPER"));
    CHECK_EQ(types.name_of(v.bughole_type), std::string_view("ST_UNIT_TYPE_PE_BUGHOLE"));
    CHECK_EQ(types.name_of(v.fortwall_type), std::string_view("ST_UNIT_TYPE_PE_FORTWALL"));
    CHECK_EQ(types.name_of(213), std::string_view("ST_UNIT_TYPE_TERRAN_MI_OWEN"));
}

TEST("mission: C1M6 Knoten im Wegnetz und Einheiten der Platzierung von c1m6") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m6");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    for (const char* note : {"SS1", "SS2", "SS3", "SS4", "SS9", "RZone"}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        if (n == nav::kNoIndex) {
            test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + note);
            continue;
        }
        CHECK((mesh.node(n).flags & 0x2000000u) != 0);  // Auslöser (MissionController::kTriggerNodeFlag)
    }
    const LevelEntry* level = level_by_name(level_table(), "C1M6");
    REQUIRE(level != nullptr);
    CHECK_EQ(level->script_class, 13);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    int chariots = 0, fortwalls = 0;
    for (const PlacementUnit& u : files->placement->units) {
        chariots += u.type == c1m6_values().capture_type ? 1 : 0;
        fortwalls += u.type == c1m6_values().fortwall_type ? 1 : 0;
    }
    CHECK(chariots > 0);
    CHECK(fortwalls > 0);
}
