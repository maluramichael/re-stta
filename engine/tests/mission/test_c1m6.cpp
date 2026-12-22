// Tests des Missionsskripts C1M6 (mission/scripts/c1m6.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Knoten betreten,
// Dialogende, Zeit, Tod von Einheiten, Fang und Abholen eines Bugs, Landung, Ende und Meldungen der Skriptsequenzen
// nach ihrem Start, Zustand der Rückholzone, Einsteigen). Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten
// gegen die Exe, Knoten im Wegnetz und Einheiten der Platzierung von c1m6, Pfade und Kamera der Sequenzen in der
// Installation. Pakete w7-skripte-c1m6, w8-c1m6.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m26_events.h"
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

// Marken je Level aus Welle 7, für die es seit 13.27 eine eigene Art gibt; kein Ereignis darf sie noch tragen.
const char* const kOldSignals[] = {"c1m6_msg",        "c1m6_sse",       "c1m6_rzone",    "sequence_end",
                                   "dropship_landed", "call_retrieval", "unit_retrieved"};

// Szene: Leutnant (Zugplatz 0, .plt-Platz 36) mit Fangwaffe 0xba, Soldat (Platz 1) mit Fangwaffe 0xbb, Soldat (Platz 7)
// ohne, Wagenbugs und Hüpfer des Computers.
struct Run {
    FakeHost host;
    C1m6Script script;
    UnitId lieutenant = kNoUnit, catcher = kNoUnit, rifle = kNoUnit, owen = kNoUnit;
    std::vector<UnitId> chariots, hoppers;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> seen;  // alle Ereignisse seit Create (die Warteschlange hält nur zwei Ticks)

    Run() {
        host.nodes = {{"SS3", {300, 300, 5}}, {"RZone", {600, 1100, 3}}};
        lieutenant = add_unit(host, Side::Human, "", game::units::UnitLeader | game::units::UnitStrikeTeam, -1, 36);
        host.units_.find(lieutenant)->weapons[0].type = static_cast<game::units::TypeId>(0xba);
        catcher = add_unit(host, Side::Human, "", game::units::UnitStrikeTeam, -1, 37);
        host.units_.find(catcher)->weapons[1].type = static_cast<game::units::TypeId>(0xbb);
        rifle = add_unit(host, Side::Human, "", game::units::UnitStrikeTeam, -1, 43);
        for (int i = 0; i < 3; ++i) chariots.push_back(add_unit(host, Side::Computer, "", 0, 0x10));
        for (int i = 0; i < 2; ++i) hoppers.push_back(add_unit(host, Side::Computer, "", 0, 0x13));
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
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30))); }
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
        push(std::move(e));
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
    // Abspieler: Ende einer gestarteten Sequenz mit derselben Kennung und demselben Pfad (genau einmal).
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
    // Objekt einer Sequenz an die Mission (SequenceMessage, a = Nummer des Originals).
    void sequence_message(int32_t number, int32_t b = 0, UnitId unit = kNoUnit) {
        push(EventKind::SequenceMessage, unit, number, b);
    }
    // Fanggerät: erst gefangen (0x91d), dann abgeholt (0x91f).
    void capture(UnitId bug, int32_t type) {
        GameEvent c;
        c.kind = EventKind::BugCaptured;
        c.unit = bug;
        c.other = catcher;
        c.a = type;
        push(c);
        push(EventKind::CaptureCollected, bug, type);
    }
    // Rückholung: Zustand der Zone 0 mit Zähler +8 (Terraner in der Zone) in value.
    void zone_state(RetrievalZoneState s, float count = 0.0f) {
        GameEvent e;
        e.kind = EventKind::RetrievalState;
        e.a = 0;
        e.b = static_cast<int32_t>(s);
        e.value = count;
        e.text = "RZone";
        push(e);
    }
    // Rückholung: Einheit an Bord (UnitRetrieved), die Rückholung blendet sie aus (retrieval.h).
    void board(UnitId id) {
        if (Unit* u = host.units_.find(id)) u->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, id);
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
    static std::string state_line(int s) { return "C1M6 Changed State [" + std::to_string(s) + "]"; }
    std::vector<GameEvent> events(EventKind kind) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.kind == kind) out.push_back(e);
        return out;
    }
    // BugholeControl an die Datei-id mit der Nachricht (13.73).
    int hole_messages(int32_t id, int32_t what) const {
        int n = 0;
        for (const GameEvent& e : events(EventKind::BugholeControl)) n += e.a == id && e.b == what ? 1 : 0;
        return n;
    }
    std::vector<GameEvent> signals(std::string_view text) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == text) out.push_back(e);
        return out;
    }
    int old_signals() const {
        int n = 0;
        for (const GameEvent& e : seen)
            for (const char* s : kOldSignals)
                if (e.kind == EventKind::ScriptSignal && e.text == s) ++n;
        return n;
    }
    int last_dialogue() const { return host.dialogues.empty() ? 0 : host.dialogues.back(); }
    RetrievalAction last_zone_action() const {
        const auto z = events(EventKind::RetrievalZone);
        return z.empty() ? RetrievalAction{} : static_cast<RetrievalAction>(z.back().a);
    }

    // Landung (Landungsschiff der Sequenz sDROP), Ende von sDROP, SS1, 15 s: Zustand 5.
    void to_state_5() {
        GameEvent l;
        l.kind = EventKind::DropshipLanded;
        l.unit = kNoUnit;
        push(l);
        sequence_ended(kC1m6SeqDrop);
        node("SS1");
        finish_dialogue(1);
        seconds(15.1);
    }
    // Weiter bis Zustand 0xc mit Fang, SS3, Sequenz s3, 9 s, SS4.
    void to_state_c() {
        to_state_5();
        capture(chariots[0], 0x10);
        finish_dialogue(6);
        seconds(2.1);
        node("SS3");
        sequence_ended(kC1m6SeqS3);
        seconds(9.1);
        node("SS4", catcher);
    }
    // Sequenz s4 legt Owen an und meldet ihn (0x93d, Rolle 2), dann Ende von s4 und 23,3 s.
    void to_state_e() {
        to_state_c();
        owen = add_unit(host, Side::Human, "", 0, kC1m6OwenType);
        sequence_message(0x93d, 2, owen);
        sequence_ended(kC1m6SeqS4);
        seconds(23.4);
    }
    // Ganzer Weg zum Sieg (wie der Ablauf im Siegtest, ohne Prüfungen).
    void win() {
        to_state_e();
        node("SS3", owen);
        seconds(45.2);
        finish_dialogue(4);
        seconds(120.1);
        zone_state(RetrievalZoneState::Waiting);
        seconds(20.1);
        sequence_ended(kC1m6SeqRetIn);
        for (const UnitId id : {lieutenant, catcher, rifle}) board(id);
        step();
        sequence_ended(kC1m6SeqRetOut);
        seconds(22.2);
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
    const auto seq = r.events(EventKind::SequenceStart);
    REQUIRE(seq.size() == 2);
    CHECK_EQ(seq[0].a, static_cast<int32_t>(kC1m6SeqInit));
    CHECK_EQ(seq[0].text, std::string("Export/SSE/c1m6/c1m6initialize.SSE"));
    CHECK_EQ(seq[0].b, 0);
    CHECK_EQ(seq[1].a, static_cast<int32_t>(kC1m6SeqDrop));
    CHECK_EQ(seq[1].text, std::string(c1m6_sequence(kC1m6SeqDrop)->path));
    CHECK_EQ(seq[1].b, game::kSequenceCamera);
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.back(), 0x2b3);
    CHECK_EQ(r.signals(kSignalC1m6Marker).size(), 3u);
    const auto rz = r.events(EventKind::RetrievalZone);
    REQUIRE(rz.size() == 1);
    CHECK_EQ(rz[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(rz[0].b, kC1m6ZoneFlags);
    CHECK_EQ(rz[0].text, std::string("RZone"));
    CHECK_EQ(rz[0].pos.y, 1100.0f);
    CHECK_EQ(r.signals(kSignalC1m6Fortwalls).size(), 1u);
    CHECK_EQ(r.old_signals(), 0);
    CHECK(r.script.debug_state().find("c1m6_zustand: 2") != std::string::npos);
    CHECK(r.script.debug_state().find("c1m6_zone: RZone -1 0") != std::string::npos);
}

TEST("mission: C1M6 ohne Knoten RZone keine Rückholzone") {
    FakeHost h;
    C1m6Script s;
    s.create(h);
    uint64_t c = 0;
    int zones = 0;
    h.events_.read(c, [&](const GameEvent& e) { zones += e.kind == EventKind::RetrievalZone ? 1 : 0; });
    CHECK_EQ(zones, 0);
}

TEST("mission: C1M6 Ablauf mit Fang, Owen und Rückholung bis zum Sieg (Won)") {
    Run r;
    // Landung des Strike-Teams: Kampfmusik; das Schiff meldet sich fertig.
    GameEvent l;
    l.kind = EventKind::DropshipLanded;
    r.push(l);
    CHECK_EQ(r.host.music.back(), 15);
    CHECK(r.script.landed());
    r.push(EventKind::DropshipDone);
    CHECK(r.logged("Dropship complete!"));
    // Ende von sDROP: Zustand 3; SS1: Dialog 1, Zeitgeber 15 s.
    REQUIRE(r.sequence_ended(kC1m6SeqDrop));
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
    // Fang des Wagenbugs: gefangen allein wirkt nicht (0x91d ohne Fall), abgeholt (0x91f) setzt Zugwert 0xb0,
    // Dialog 6, Zustand 6. Ein Hüpfer zählt nicht.
    r.capture(r.hoppers[0], 0x13);
    CHECK_EQ(r.script.state(), 5);
    GameEvent caught;
    caught.kind = EventKind::BugCaptured;
    caught.unit = r.chariots[0];
    caught.other = r.catcher;
    caught.a = 0x10;
    r.push(caught);
    CHECK_EQ(r.script.state(), 5);
    r.push(EventKind::CaptureCollected, r.chariots[0], 0x10);
    CHECK(r.logged(r.state_line(6)));
    CHECK_EQ(r.signals(kSignalC1m6Platoon).back().a, 0xb0);
    CHECK_EQ(r.last_dialogue(), 6);
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 6);
    r.finish_dialogue(6);
    r.seconds(2.1);
    // SS3: Sequenz s3 mit der Einheit an SS3 und Kamera, Zustand 9; Ende von s3: Musik, Zustand 10, Ton nach 9 s.
    r.node("SS3");
    CHECK(r.logged(r.state_line(9)));
    auto seq = r.events(EventKind::SequenceStart);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m6SeqS3));
    CHECK_EQ(seq.back().unit, r.lieutenant);
    CHECK_EQ(seq.back().b, game::kSequenceCamera);
    REQUIRE(r.sequence_ended(kC1m6SeqS3));
    CHECK(r.logged(r.state_line(10)));
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 10);
    r.seconds(9.1);
    CHECK(r.logged(r.state_line(11)));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), 0x9e) != r.host.effects.end());
    // SS4: Ton aus, Sequenz s4 mit der Einheit an SS4.
    r.node("SS4", r.catcher);
    CHECK(r.logged(r.state_line(12)));
    seq = r.events(EventKind::SequenceStart);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m6SeqS4));
    CHECK_EQ(seq.back().unit, r.catcher);
    CHECK_EQ(r.signals(kSignalC1m6Sound).back().b, 0);
    // Sequenz s4 legt Owen an, meldet ihn (0x93d, Rolle 2) und endet; 23,3 s später Wanzenlöcher Modus 2.
    r.owen = add_unit(r.host, Side::Human, "", 0, kC1m6OwenType);
    r.sequence_message(0x93d, 2, r.owen);
    CHECK_EQ(r.script.role(2), r.owen);
    REQUIRE(r.sequence_ended(kC1m6SeqS4));
    CHECK(r.logged(r.state_line(13)));
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 13);
    r.seconds(23.0);
    CHECK_EQ(r.script.state(), 13);
    r.seconds(0.4);
    CHECK(r.logged(r.state_line(14)));
    CHECK_EQ(r.hole_messages(2, kC1HoleWake), 1);
    CHECK_EQ(r.hole_messages(2, kC1HoleActivate), 1);
    // Owen erreicht SS3: Dialog 3, Zustand 0xf; nach 45 s Dialog 4, Hüpfer und Wagenbugs weg, Zustand 0x10.
    r.node("SS3", r.owen);
    CHECK(r.logged(r.state_line(15)));
    CHECK_EQ(r.last_dialogue(), 3);
    r.seconds(45.2);
    CHECK(r.logged(r.state_line(16)));
    CHECK_EQ(r.last_dialogue(), 4);
    CHECK_EQ(r.host.removed.size(), 5u);
    const auto um = r.events(EventKind::UnitControl);  // 0x277 an Owen (13.73)
    REQUIRE(um.size() == 1u);
    CHECK_EQ(um.back().unit, r.owen);
    CHECK_EQ(um.back().a, kC1m6OwenMessage);
    CHECK_EQ(um.back().b, kC1m6OwenMessageValue);
    // 120 s: Dialog 5, Zone aktiv, Zustand 0x11 (Ziel 0x2c3); der Leutnant steht nicht an der Zone (Waiting).
    r.finish_dialogue(4);
    r.seconds(120.1);
    CHECK(r.logged(r.state_line(17)));
    CHECK_EQ(r.last_dialogue(), 5);
    CHECK(r.last_zone_action() == RetrievalAction::Activate);
    CHECK_EQ(r.host.objective_lines.back(), 0x2b1 + 1 + 17);
    r.zone_state(RetrievalZoneState::Waiting);
    // Nach 20 s und freier Zone: Zone gesperrt, Rückholboot (RET_IN ohne Kamera), Wanzenlöcher Modus 4.
    r.seconds(20.1);
    CHECK(r.logged(r.state_line(18)));
    CHECK(r.last_zone_action() == RetrievalAction::Lock);
    seq = r.events(EventKind::SequenceStart);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m6SeqRetIn));
    CHECK_EQ(seq.back().b, 0);
    CHECK_EQ(r.hole_messages(4, kC1HoleActivate), 1);
    // Ende von RET_IN: Zone offen; die Rückholung holt das Strike-Team an Bord.
    REQUIRE(r.sequence_ended(kC1m6SeqRetIn));
    CHECK(r.last_zone_action() == RetrievalAction::Unlock);
    CHECK_EQ(r.events(EventKind::RetrievalZone).back().text, std::string("RZone"));
    CHECK_EQ(r.script.state(), 18);
    r.board(r.lieutenant);
    r.board(r.catcher);
    CHECK_EQ(r.script.state(), 18);
    r.board(r.rifle);
    CHECK(r.logged(r.state_line(19)));
    CHECK_EQ(r.script.retrieved_count(), 3u);
    CHECK_EQ(r.signals(kSignalC1m6Platoon).back().a, 0xac);
    CHECK_EQ(r.events(EventKind::SequenceStart).back().a, static_cast<int32_t>(kC1m6SeqRetOut));
    CHECK_EQ(r.host.music.back(), 8);
    REQUIRE(r.sequence_ended(kC1m6SeqRetOut));
    r.seconds(21.7);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.4);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    r.seconds(30.0);
    CHECK((r.script.bits() & kC1m6BitFinished) != 0);
    CHECK_EQ(r.old_signals(), 0);
    // Jede gestartete Sequenz hat genau ein Ende bekommen (außer initialize, die ohne Ende bleiben darf).
    for (const GameEvent& s : r.events(EventKind::SequenceStart)) {
        int ends = 0;
        for (const GameEvent& e : r.events(EventKind::SequenceEnded)) ends += (e.a == s.a && e.text == s.text) ? 1 : 0;
        CHECK(ends <= 1);
    }
}

TEST("mission: C1M6 Dialoge werden vorgemerkt, solange einer läuft (flag_40000_set_138)") {
    Run r;
    r.to_state_5();
    // Dialog 1 ist zu Ende und nach 2 s frei; Abholen spielt Dialog 6 sofort.
    r.capture(r.chariots[1], 0x10);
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
    // Dialog 2 kommt von der Sequenz s4 (0x93e).
    r.finish_dialogue(7);
    r.seconds(2.1);
    r.sequence_message(0x93e);
    CHECK_EQ(r.last_dialogue(), 2);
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
    CHECK(r.events(EventKind::UnitControl).empty());
    r.finish_dialogue(3);
    r.seconds(120.1);
    r.seconds(20.1);
    CHECK_EQ(r.script.state(), 18);
    REQUIRE(r.sequence_ended(kC1m6SeqRetIn));
    for (const UnitId id : {r.lieutenant, r.catcher, r.rifle}) r.board(id);
    CHECK_EQ(r.script.state(), 19);
    for (const GameEvent& e : r.signals(kSignalC1m6Platoon)) CHECK(e.a != 0xac);
    r.seconds(22.2);
    CHECK(r.host.outcome == MissionOutcome::Won);
}

TEST("mission: C1M6 call retrieval ohne Wirkung, besetzte Zone hält das Rückholboot") {
    Run r;
    r.to_state_e();
    // Owen kommt nicht: nach 45 s in Zustand 0xe passiert nichts (Zustand 0xf zählt erst ab Owen an SS3).
    r.seconds(46.0);
    CHECK_EQ(r.script.state(), 14);
    // ORIGINAL: 0x928 ("call retrieval") hat in C1M6 keinen Fall.
    r.push(EventKind::RetrievalCalled, r.lieutenant);
    CHECK_EQ(r.script.state(), 14);
    CHECK_EQ(r.events(EventKind::RetrievalZone).size(), 1u);
    // Owen stirbt: Zustand 0x10, 120 s, Zone aktiv. Terraner stehen in der Zone (Zähler +8 > 0): das Boot wartet,
    // auch wenn der Leutnant weit weg ist (Waiting); dann der Leutnant nah (Blocked).
    r.kill(r.owen);
    r.seconds(120.1);
    CHECK_EQ(r.script.state(), 17);
    r.zone_state(RetrievalZoneState::Waiting, 2.0f);
    r.seconds(25.0);
    CHECK_EQ(r.script.state(), 17);
    r.zone_state(RetrievalZoneState::Blocked, 3.0f);
    r.seconds(1.0);
    CHECK_EQ(r.script.state(), 17);
    CHECK(r.script.debug_state().find("c1m6_zone: RZone 2 3") != std::string::npos);
    // Ohne Zähler (value 0) gilt Blocked weiter als besetzt.
    r.zone_state(RetrievalZoneState::Blocked, 0.0f);
    CHECK_EQ(r.script.state(), 17);
    // Landefläche frei: Zone gesperrt, Rückholboot.
    r.zone_state(RetrievalZoneState::Ready, 0.0f);
    CHECK_EQ(r.script.state(), 18);
    CHECK(r.last_zone_action() == RetrievalAction::Lock);
}

TEST("mission: C1M6 Nachrichten der Sequenzen 0x935, 0x939, 0x93a bis 0x93c, 0x940") {
    Run r;
    // 0x940 (sonst vom Skript nach sDROP) setzt Bit 1: Zustand 3.
    r.sequence_message(0x940);
    CHECK_EQ(r.script.state(), 3);
    // 0x93a bis 0x93c: Wanzenlöcher Modus 2, 3 (mit Löschen der Hüpfer und Wagenbugs), 4.
    r.sequence_message(0x93a);
    CHECK_EQ(r.hole_messages(2, kC1HoleWake), 1);
    CHECK_EQ(r.hole_messages(2, kC1HoleActivate), 1);
    r.sequence_message(0x93b);
    CHECK_EQ(r.host.removed.size(), 5u);
    CHECK_EQ(r.hole_messages(3, kC1HoleWake), 1);
    CHECK_EQ(r.hole_messages(0, kC1HoleRetreat), 1);
    CHECK_EQ(r.hole_messages(1, kC1HoleRetreat), 1);
    r.sequence_message(0x93c);
    CHECK_EQ(r.hole_messages(4, kC1HoleWake), 1);
    CHECK_EQ(r.hole_messages(4, kC1HoleUnitAtHole), 1);
    CHECK_EQ(r.events(EventKind::BugholeControl).back().value, static_cast<float>(kC1m6UnitAtHoleType));
    // 0x935 (ORIGINAL: kein Absender in der Exe): Zone aktiv, Zustand 0x11.
    r.sequence_message(0x935);
    CHECK(r.logged(r.state_line(17)));
    CHECK(r.last_zone_action() == RetrievalAction::Activate);
    // Ende einer Sequenz mit fremdem Pfad wirkt nicht.
    GameEvent e;
    e.kind = EventKind::SequenceEnded;
    e.a = kC1m6SeqS3;
    e.text = "Export/SSE/c1m7/c1m7_SS5.SSE";
    r.push(e);
    CHECK((r.script.bits() & kC1m6BitS3Done) == 0);
}

TEST("mission: C1M6 nur die erste Landung zählt") {
    Run r;
    GameEvent table;
    table.kind = EventKind::DropshipLanded;
    r.push(table);
    GameEvent ship;
    ship.kind = EventKind::DropshipLanded;
    ship.unit = 99;
    r.push(ship);
    CHECK_EQ(r.host.music.size(), 1u);
    CHECK(r.script.debug_state().find("c1m6_gelandet: 1") != std::string::npos);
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
    for (size_t i = 0; i < c1m6_sequences().size(); ++i) {
        const C1m6Sequence& s = c1m6_sequences()[i];
        CHECK_EQ(s.index, static_cast<int32_t>(i));
        CHECK_EQ(exe.cstring(s.path_address), std::string(s.path));
    }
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
    for (const int ms :
         {v.timers.state4_ms, v.timers.state10_ms, v.timers.state13_ms, v.timers.state16_ms, v.timers.state17_ms})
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
    // Sprungtabelle re_sw_4e33ec (0x916 + i): 0x916 Fall 0, 0x91a Fall 1, 0x91f Fall 2, 0x92c Fall 4; 0x91d (gefangen)
    // und 0x928 (call retrieval) Fall 5 ohne Wirkung.
    const auto sw = exe.bytes(0x4e33ec, 23);
    REQUIRE(sw.size() == 23);
    CHECK_EQ(sw[0x916 - 0x916], 0);
    CHECK_EQ(sw[0x91a - 0x916], 1);
    CHECK_EQ(sw[0x91f - 0x916], 2);
    CHECK_EQ(sw[0x91d - 0x916], 5);
    CHECK_EQ(sw[0x928 - 0x916], 5);
    CHECK_EQ(sw[0x92c - 0x916], 4);
    // Create: table_add_entry_4f2a80(Knoten, 1, 0) als push ebp (0), push 1, push eax (Schalter 0x1).
    CHECK(in_code(0x4e27f0, 3042, {0x55, 0x6a, 0x01, 0x50, 0xff, 0x15}) ||
          in_code(0x4e27f0, 3042, {0x55, 0x6a, 0x01, 0x50, 0xe8}));
    // Logmarken und Namen.
    CHECK_EQ(exe.cstring(0x57a040), std::string("C1M6 Changed State [%d]\n"));
    CHECK_EQ(exe.cstring(0x56dd54), std::string("Dropship complete!\n"));
    for (const auto& [addr, note] : std::vector<std::pair<uint32_t, std::string>>{{0x5690b8, "SS1"},
                                                                                  {0x56ddb8, "SS2"},
                                                                                  {0x579f80, "SS9"},
                                                                                  {0x56dd80, "SS3"},
                                                                                  {0x56dd68, "SS4"},
                                                                                  {0x56ddcc, "RZone"}})
        CHECK_EQ(exe.cstring(addr), note);
    const game::units::TypeCatalog types(game::units::type_table());
    CHECK_EQ(types.name_of(v.capture_weapon_a), std::string_view("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0"));
    CHECK_EQ(types.name_of(v.capture_weapon_b), std::string_view("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_1"));
    CHECK_EQ(types.name_of(v.capture_type), std::string_view("ST_UNIT_TYPE_BUG_CHARIOT"));
    CHECK_EQ(types.name_of(v.hopper_type), std::string_view("ST_UNIT_TYPE_BUG_HOPPER"));
    CHECK_EQ(types.name_of(v.bughole_type), std::string_view("ST_UNIT_TYPE_PE_BUGHOLE"));
    CHECK_EQ(types.name_of(v.fortwall_type), std::string_view("ST_UNIT_TYPE_PE_FORTWALL"));
    CHECK_EQ(types.name_of(kC1m6OwenType), std::string_view("ST_UNIT_TYPE_TERRAN_MI_OWEN"));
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
    int chariots = 0, fortwalls = 0, owen = 0;
    for (const PlacementUnit& u : files->placement->units) {
        chariots += u.type == c1m6_values().capture_type ? 1 : 0;
        fortwalls += u.type == c1m6_values().fortwall_type ? 1 : 0;
        owen += u.type == kC1m6OwenType ? 1 : 0;
    }
    CHECK(chariots > 0);
    CHECK(fortwalls > 0);
    // Owen steht nicht in der Platzierung: die Sequenz s4 (Klasse ssc1m6ss4) legt ihn an und meldet ihn mit 0x93d.
    CHECK_EQ(owen, 0);
}

TEST("mission: C1M6 Sequenzen und Rückholzone des Siegwegs gibt es in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Kamera der Tabelle wie in der Datei: Komponente "Camera" mit Befehl "N0C0=1 1".
    for (const C1m6Sequence& q : c1m6_sequences()) {
        const auto text = fs.read_text(q.path);
        if (!text) {
            test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + std::string(q.path));
            continue;
        }
        bool camera_on = false;
        const size_t c = text->find("Name=Camera\r\n") != std::string::npos ? text->find("Name=Camera\r\n")
                                                                            : text->find("Name=Camera\n");
        if (c != std::string::npos) {
            const size_t end = text->find("[C", c);
            const std::string comp = text->substr(c, end == std::string::npos ? std::string::npos : end - c);
            camera_on = comp.find("N0C0=1 1") != std::string::npos;
        }
        CHECK_EQ(camera_on ? game::kSequenceCamera : 0, q.flags);
    }
    // Ganzer Siegweg: jeder Pfad aus SequenceStart liegt unter export/sse/, jede Notiz aus RetrievalZone im Wegnetz.
    Run r;
    r.win();
    CHECK(r.host.outcome == MissionOutcome::Won);
    auto file = nav::load_nav_file(fs, "c1m6");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    int starts = 0, zones = 0;
    for (const GameEvent& e : r.seen) {
        if (e.kind == EventKind::SequenceStart) {
            ++starts;
            CHECK(files::iequals(std::string_view(e.text).substr(0, 11), "Export/SSE/"));
            if (!fs.exists(e.text)) test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + e.text);
        } else if (e.kind == EventKind::RetrievalZone) {
            ++zones;
            if (mesh.find_by_note(e.text) == nav::kNoIndex) test::fail(__FILE__, __LINE__, "kein Knoten " + e.text);
        }
    }
    CHECK_EQ(starts, 6);
    CHECK_EQ(zones, 4);  // Create, Activate, Lock, Unlock
}

TEST("mission: C1M6 stehende Mauern und Geschützstände lösen keinen Knoten aus (nur Soldaten)") {
    Run r;
    r.to_state_5();
    // Probelauf Welle 9: die Festungsmauer bei (549, 1151) steht in der Region eines Knotens SS4.
    for (const game::units::UnitKind kind : {game::units::UnitKind::Structure, game::units::UnitKind::Vehicle}) {
        const UnitId id = add_unit(r.host, Side::Human, "", 0);
        r.host.units_.find(id)->kind = kind;
        r.node("SS4", id);
        r.node("SS3", id);
        CHECK_EQ(r.script.state(), 5);
        CHECK((r.script.bits() & (kC1m6BitSs3 | kC1m6BitSs4)) == 0);
    }
    r.node("SS4", r.catcher);
    CHECK_EQ(r.script.state(), 12);
}

TEST("mission: C1M6 Türen und Owen der Sequenzen (0x93d), Owen im Zug muss an Bord") {
    Run r;
    // initialize meldet die Türen als Rolle 0 und 1 (ssc1m6init, fn_502e40).
    const UnitId pod = add_unit(r.host, Side::Human, "PodDoor_A", game::units::UnitNoSelect);
    const UnitId fort = add_unit(r.host, Side::Human, "FortDoor_A", game::units::UnitNoSelect);
    r.sequence_message(0x93d, 0, pod);
    r.sequence_message(0x93d, 1, fort);
    CHECK_EQ(r.script.role(0), pod);
    CHECK_EQ(r.script.role(1), fort);
    r.to_state_c();
    // Wie der Abspieler ihn anlegt: Soldat des Zugs (fn_4f2740 mit Zugplatz) ohne Platz in der .plt.
    r.owen = add_unit(r.host, Side::Human, "Col Owen", game::units::UnitStrikeTeam, kC1m6OwenType);
    r.sequence_message(0x93d, 2, r.owen);
    REQUIRE(r.sequence_ended(kC1m6SeqS4));
    r.seconds(23.4);
    REQUIRE(r.script.state() == 14);
    r.node("SS3", r.owen);
    CHECK_EQ(r.script.state(), 15);
    r.seconds(45.2);
    r.seconds(120.1);
    r.seconds(20.1);
    REQUIRE(r.script.state() == 18);
    REQUIRE(r.sequence_ended(kC1m6SeqRetIn));
    for (const UnitId id : {r.lieutenant, r.catcher, r.rifle}) r.board(id);
    CHECK_EQ(r.script.state(), 18);  // Owen steht noch im Feld
    r.board(r.owen);
    CHECK_EQ(r.script.state(), 19);
    r.seconds(22.2);
    CHECK(r.host.outcome == MissionOutcome::Won);
}
