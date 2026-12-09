// Tests des Missionsskripts C1M7 (mission/scripts/c1m7.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Knoten betreten,
// Dialogende, Zeit, Tod von Bugs und Einheiten, Ende einer gestarteten Skriptsequenz, Bewegung, Rückholboot,
// Einsteigen in der Rückholzone). Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Knoten im
// Wegnetz von c1m7, Labels in der Platzierung von c1m7, Pfade und Kamera der Sequenzen in der Installation. Pakete
// w7-skripte-c1m6, w8-c1m6.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m7.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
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
using game::units::OrderKind;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

namespace {

constexpr double kTick = 1.0 / 30;

// Attrappe der Missionssteuerung.
class FakeHost final : public ScriptHost {
public:
    game::units::UnitList& units() override { return units_; }
    game::EventQueue& events() override { return events_; }
    MsvcRand& rng() override { return rng_; }
    const LevelEntry& level() const override { return level_; }
    MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return mesh; }
    world::World* world() override { return nullptr; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.flags = req.flags;
        u.label = req.label;
        u.kind = !req.model.empty()        ? game::units::UnitKind::Object
                 : req.side == Side::Human ? game::units::UnitKind::Soldier
                                           : game::units::UnitKind::Structure;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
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
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    void camera_move(vec3, vec3 eye_from, vec3, vec3 eye_to, float seconds) override {
        cameras.push_back({eye_from, eye_to, seconds});
    }
    void camera_release() override { ++releases; }
    std::optional<CameraLook> camera_look() const override { return look; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }

    struct Camera {
        vec3 eye_from, eye_to;
        float seconds;
    };

    LevelEntry level_{14, "C1M7"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    nav::NavMesh* mesh = nullptr;
    std::map<std::string, vec3> nodes;
    std::vector<SpawnRequest> spawns;
    std::vector<UnitId> removed;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<Camera> cameras;
    int releases = 0;
    std::optional<CameraLook> look;  // Blick der Kamera (leer: wie ohne Kamera)
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

UnitId add_unit(FakeHost& h, Side side, std::string label, vec3 p, uint32_t flags = 0, int type = -1, int slot = -1) {
    Unit u;
    u.side = side;
    u.label = std::move(label);
    u.flags = flags;
    u.type = type < 0 ? game::units::kNoType : static_cast<game::units::TypeId>(type);
    u.kind = side == Side::Human ? game::units::UnitKind::Soldier : game::units::UnitKind::Bug;
    u.platoon_slot = slot;
    u.place(p, 0);
    return h.units_.add(u);
}

// Szene wie die Platzierung von c1m7: Strike-Team (Leutnant Platz 0, Soldat Platz 6), Zim, Sigma 5 ("Troop01" bis
// "Troop05"), vier Begleiter (schlafen, unsichtbar), Spucker an den Zonen, Wanzenlöcher zweier Wellen.
struct Run {
    FakeHost host;
    C1m7Script script;
    UnitId lieutenant = kNoUnit, trooper = kNoUnit, zim = kNoUnit;
    std::vector<UnitId> troops, escorts, spitters, holes;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> seen;  // alle Ereignisse seit Create (die Warteschlange hält nur zwei Ticks)

    Run() {
        host.nodes = {{"LZ", {517.0f, 60.0f, 21.0f}},
                      {"SS6", {730.0f, 380.0f, 3.0f}},
                      {"RZone", {1220.0f, 830.0f, 12.0f}},
                      {"Left", {870.0f, 1200.0f, 1.0f}},
                      {"Right", {910.0f, 1200.0f, 1.0f}}};
        lieutenant = add_unit(host, Side::Human, "", {520, 70, 22},
                              game::units::UnitLeader | game::units::UnitStrikeTeam, -1, 0);
        trooper = add_unit(host, Side::Human, "", {522, 70, 22}, game::units::UnitStrikeTeam, -1, 6);
        zim = add_unit(host, Side::Human, "ZIM", {879.8f, 1195.7f, 2.6f}, game::units::UnitAsleep);
        const vec3 tp[5] = {{874, 1187.5f, 0.2f},
                            {882, 1186.5f, 0},
                            {916.5f, 1196.5f, 0.1f},
                            {885.6f, 1206, 0},
                            {903.5f, 1207.7f, 0.8f}};
        for (int i = 0; i < 5; ++i) {
            char label[16];
            std::snprintf(label, sizeof label, "Troop%02d", i + 1);
            troops.push_back(add_unit(host, Side::Human, label, tp[i], game::units::UnitAsleep));
        }
        for (int i = 0; i < 4; ++i)
            escorts.push_back(add_unit(host, Side::Human, "Escort", {1263, 850.0f - 5 * i, 16},
                                       game::units::UnitAsleep | game::units::UnitHidden));
        // Spucker: zwei an Zone a, einer an Zone b (beide im Umkreis von 110 m um 0x574c98), einer weit weg.
        for (const vec3 p : {vec3{830, 1220, 11}, vec3{835, 1224, 11}, vec3{945, 1234, 11}, vec3{264, 544, 17}})
            spitters.push_back(add_unit(host, Side::Computer, "", p, 0, 0x18));
        for (const char* l : {"1_1", "1_2", "2_1"})
            holes.push_back(add_unit(host, Side::Computer, l, {100, 100, 0}, 0, 0x22));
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
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.b = 200 + number;
        const C1m7Dialogue* d = c1m7_dialogue(number);
        e.text = "C1M7_Dialogue_" + std::string(d ? d->tag : "");
        host.events_.push(e);
        step();
    }
    void node(std::string_view note, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit == kNoUnit ? lieutenant : unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        host.events_.push(e);
        step();
    }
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
        host.events_.push(e);
        step();
        return true;
    }
    void push(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0) {
        host.events_.push(kind, unit, kNoUnit, a, b);
        step();
    }
    // Rückholung: Einheit betritt die aktive Zone mit Schalter 0x3 und geht an Bord (UnitRetrieved), die Rückholung
    // blendet sie aus (retrieval.h).
    void board(UnitId id) {
        if (Unit* u = host.units_.find(id)) u->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, id);
    }
    std::vector<GameEvent> events(EventKind kind) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.kind == kind) out.push_back(e);
        return out;
    }
    RetrievalAction last_zone_action() const {
        const auto z = events(EventKind::RetrievalZone);
        return z.empty() ? RetrievalAction{} : static_cast<RetrievalAction>(z.back().a);
    }
    int old_signals() const {
        int n = 0;
        for (const GameEvent& e : seen)
            for (const char* s :
                 {"c1m7_msg", "c1m7_sse", "c1m7_rzone", "sequence_end", "unit_retrieved", "c1m7_unit_msg"})
                if (e.kind == EventKind::ScriptSignal && e.text == s) ++n;
        return n;
    }
    void kill(UnitId id) {
        Unit* u = host.units_.find(id);
        u->flags |= game::units::UnitDead;
        u->health = 0;
        host.events_.push(EventKind::UnitKilled, id, kNoUnit, static_cast<int32_t>(u->type));
        step();
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    bool logged(std::string_view line) const { return count(line) > 0; }
    size_t index_of(std::string_view line) const {
        return static_cast<size_t>(std::find(host.lines.begin(), host.lines.end(), std::string(line)) -
                                   host.lines.begin());
    }
    std::vector<GameEvent> signals(std::string_view text) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == text) out.push_back(e);
        return out;
    }
    // Nachrichten an Einheiten (EventKind::UnitControl, 13.73) mit Nummer msg.
    std::vector<GameEvent> controls(int32_t msg) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : events(EventKind::UnitControl))
            if (e.a == msg) out.push_back(e);
        return out;
    }
    // Kurzweg bis "Haul the brain away" (wie der Ablauf im Siegtest, ohne Prüfungen).
    void to_haul() {
        step();
        seconds(5.4);
        node("SS1");
        finish_dialogue(kC1m7Ss1);
        node("SS2");
        finish_dialogue(kC1m7Ss2);
        seconds(20.2);
        seconds(15.2);
        finish_dialogue(kC1m7Ss4);
        node("SS5");
        node("SS6");
        sequence_ended(kC1m7SeqSs5);
        sequence_ended(kC1m7SeqSs6);
        node("SS7");
        finish_dialogue(kC1m7Ss7);
        seconds(17.2);
        finish_dialogue(kC1m7Ss7b);
        node("SS8");
        for (size_t i = 0; i < 3; ++i) kill(spitters[i]);
        for (size_t i = 0; i < 5; ++i) host.units_.find(troops[i])->place(c1m7_sigma5_targets()[i].p, 0);
        step();
    }
    // Ganzer Weg zum Sieg (wie der Ablauf im Siegtest, ohne Prüfungen).
    void win() {
        to_haul();
        seconds(17.2);
        finish_dialogue(kC1m7Ss8);
        seconds(5.2);
        host.units_.find(lieutenant)->place(c1m7_escort_targets()[0].p, 0);
        step();
        for (const UnitId id : {lieutenant, trooper, script.desilva()}) board(id);
        step();
        for (size_t i = 0; i < 4; ++i) node("RZone", escorts[i]);
        step();
        seconds(4.2);
    }
    bool has_flag(UnitId id, uint32_t f) const {
        const Unit* u = host.units_.find(id);
        return u && u->has(f);
    }
};

std::string fmt3(const char* fmt, double a, double b, double c) {
    char buf[160];
    std::snprintf(buf, sizeof buf, fmt, a, b, c);
    return buf;
}

}  // namespace

TEST("mission: C1M7 Fabrik liefert das Skript") {
    const auto s = make_c1m7();
    REQUIRE(s != nullptr);
    CHECK_EQ(s->name(), std::string_view("C1M7"));
}

TEST("mission: C1M7 Create legt DeSilva, Felswand, Leuchtfeuer und Gehirn an und findet die Truppen") {
    Run r;
    const C1m7Values& v = c1m7_values();
    CHECK(r.logged("C1M7: Create"));
    CHECK(r.logged("C1M7: Set retrieval zone"));
    CHECK(r.logged("C1M7: Play battle music"));
    REQUIRE(r.host.music.size() == 1);
    CHECK_EQ(r.host.music[0], 16);
    CHECK(r.logged("C1M7: Create in game units"));
    // DeSilva, Felswand, zwei Leuchtfeuer, Gehirn.
    REQUIRE(r.host.spawns.size() == 5);
    CHECK_EQ(r.host.spawns[0].type, 0x86);
    CHECK_EQ(r.host.spawns[0].label, std::string("DeSilva"));
    CHECK(r.host.spawns[0].side == Side::Human);
    CHECK_EQ(r.host.spawns[0].position.x, 733.0f);
    CHECK_EQ(r.host.spawns[1].type, 0x45);
    CHECK(r.host.spawns[1].side == Side::Computer);
    CHECK_EQ(r.host.spawns[1].position.z, 50.0f);
    CHECK_EQ(r.host.spawns[2].model, std::string("Export/Pows/flare.pow"));
    CHECK_EQ(r.host.spawns[3].position.x, c1m7_flares()[1].p.x);
    CHECK_EQ(r.host.spawns[4].model, std::string("Export/Pows/capturedbrain.pow"));
    CHECK_EQ(r.host.spawns[4].position.y, v.brain_position.p.y);
    // Truppen: DeSilva schläft und ist unsichtbar, Zim und Sigma 5, vier Begleiter.
    CHECK(r.script.desilva() != kNoUnit);
    CHECK(r.has_flag(r.script.desilva(), game::units::UnitAsleep));
    CHECK(r.has_flag(r.script.desilva(), game::units::UnitHidden));
    CHECK_EQ(r.script.zim(), r.zim);
    for (int i = 0; i < 5; ++i) CHECK_EQ(r.script.troop(i), r.troops[static_cast<size_t>(i)]);
    CHECK(r.logged("C1M7: Found Sigma5 trooper <Troop01> UnitID=" + std::to_string(r.troops[0])));
    CHECK_EQ(r.script.escort_count(), 4);
    CHECK_EQ(r.count("C1M7: Found Escort trooper UnitID=" + std::to_string(r.escorts[0])), 1);
    CHECK(r.logged("C1M7: Initialise Event icons"));
    CHECK(r.logged("C1M7: Protect Sigma 5"));
    CHECK(r.logged("C1M7: Protect escorts"));
    CHECK(r.has_flag(r.zim, game::units::UnitInvulnerable));
    CHECK(r.has_flag(r.troops[4], game::units::UnitInvulnerable));
    CHECK(r.has_flag(r.escorts[3], game::units::UnitInvulnerable));
    CHECK(r.logged("C1M7: Disabling Wall links"));
    // Rückholzone angelegt (Schalter 0x3), zwei Symbole, zwei Kartenmarken, zwei Leuchtfeuer; keine Sequenz.
    const auto rz = r.events(EventKind::RetrievalZone);
    REQUIRE(rz.size() == 1);
    CHECK_EQ(rz[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(rz[0].b, kC1m7ZoneFlags);
    CHECK_EQ(rz[0].text, std::string("RZone"));
    CHECK_EQ(rz[0].pos.x, 1220.0f);
    CHECK_EQ(r.signals(kSignalC1m7Marker).size(), 4u);
    CHECK_EQ(r.signals(kSignalC1m7Flare).size(), 2u);
    CHECK(r.events(EventKind::SequenceStart).empty());
    CHECK_EQ(r.old_signals(), 0);
    CHECK_EQ(r.script.state(), 0);
    // Logzeilen in der Reihenfolge des Originals.
    CHECK(r.index_of("C1M7: Create") < r.index_of("C1M7: Set retrieval zone"));
    CHECK(r.index_of("C1M7: Set retrieval zone") < r.index_of("C1M7: Play battle music"));
    CHECK(r.index_of("C1M7: Create in game units") < r.index_of("C1M7: Initialise Event icons"));
    CHECK(r.index_of("C1M7: Protect escorts") < r.index_of("C1M7: Disabling Wall links"));
}

TEST("mission: C1M7 Ablauf von der Landung bis Mission completed (Won)") {
    Run r;
    const C1m7Values& v = c1m7_values();
    // Zustand 0: Landung am Knoten LZ, Blick (0, 1, 0), Kamera Halt 4 für 4 s, Ziel 1.
    r.step();
    CHECK(r.logged("C1M7: Begin mission"));
    CHECK(r.logged("C1M7: Dropship landed"));
    CHECK(r.logged(fmt3("C1M7: Landing point (%f,%f,%f)", 517.0, 60.0, 21.0)));
    const auto launch = r.signals(kSignalC1m7Launch);
    REQUIRE(launch.size() == 1);
    CHECK_EQ(launch[0].pos.x, 517.0f);
    CHECK_NEAR(launch[0].value, 1.5707963, 1e-6);
    CHECK_EQ(r.script.state(), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 1);
    REQUIRE(r.host.cameras.size() == 1);
    CHECK_EQ(r.host.cameras[0].eye_from.x, c1m7_camera_keys()[4].eye.x);
    CHECK_EQ(r.host.cameras[0].seconds, 4.0f);
    CHECK(r.logged("C1M7: Make Strike team non-passive"));
    CHECK(r.logged("C1M7: Squad1 Slot=0 UnitID=" + std::to_string(r.lieutenant) + " set to non-passive"));
    CHECK(r.logged("C1M7: Squad2 Slot=0 UnitID=" + std::to_string(r.trooper) + " set to non-passive"));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.landing_sound) != r.host.effects.end());
    // Zustand 1: nach 4 s Halt 5 für 1 s, nach 5,25 s Kamera frei.
    r.seconds(4.1);
    REQUIRE(r.host.cameras.size() == 2);
    CHECK_EQ(r.host.cameras[1].eye_from.y, c1m7_camera_keys()[5].eye.y);
    CHECK_EQ(r.host.releases, 0);
    r.seconds(1.2);
    CHECK_EQ(r.host.releases, 1);
    // SS1 über den Knoten, SS2 nach 20 s ohne Dialog.
    r.node("SS1");
    CHECK(r.logged("C1M7: Play SS1 dialogue"));
    CHECK_EQ(r.host.dialogue_names.back(), std::string("C1M7_Dialogue_SS1"));
    CHECK_EQ(r.host.last_def.speech, 0xa0);
    r.finish_dialogue(kC1m7Ss1);
    CHECK(r.logged("C1M7: TalkingHead dialogue finished (soundID=201) (STTH_DEF=005749c8)."));
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS1 (DeSilva report)"));
    r.seconds(2.1);
    CHECK(r.logged("C1M7: Dialog timer cleared"));
    r.seconds(18.5);
    CHECK(r.logged("C1M7: Play SS2 dialogue"));
    r.finish_dialogue(kC1m7Ss2);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS2 (Barrie report)"));
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 2);
    // Zustand 2: Absturz nach 20 s, SS4 nach weiteren 15 s, DeSilva sichtbar, Peilsender nach dem Ende von SS4.
    r.seconds(20.2);
    CHECK(r.logged("C1M7: Play SS3 crash sound"));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.crash_sound) != r.host.effects.end());
    CHECK(!r.logged("C1M7: Play SS4 dialogue"));
    r.seconds(15.2);
    CHECK(r.logged("C1M7: Play SS4 dialogue"));
    CHECK(!r.has_flag(r.script.desilva(), game::units::UnitHidden));
    r.finish_dialogue(kC1m7Ss4);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS4 (DeSilva distress call)"));
    CHECK(r.logged("C1M7: DeSilva activates beacon"));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.beacon_sound) != r.host.effects.end());
    // SS6 vor SS5 wirkt nicht; SS5 startet die Sequenz mit der Felswand und öffnet die Mauern.
    r.node("SS6");
    CHECK(!r.logged("C1M7: Rescue DeSilva triggered (SS6)"));
    r.node("SS5");
    CHECK(r.logged("C1M7: Tanker triggered (SS5)"));
    CHECK(r.logged("C1M7: Enabling Wall links"));
    auto seq = r.events(EventKind::SequenceStart);
    REQUIRE(seq.size() == 1);
    CHECK_EQ(seq[0].a, static_cast<int32_t>(kC1m7SeqSs5));
    CHECK_EQ(seq[0].text, std::string("Export/SSE/c1m7/c1m7_SS5.SSE"));
    CHECK_EQ(seq[0].b, game::kSequenceCamera);
    CHECK_EQ(seq[0].unit, r.script.rockwall());
    r.node("SS6");
    CHECK(r.logged("C1M7: Rescue DeSilva triggered (SS6)"));
    CHECK(r.logged("C1M7: DeSilva deactivates beacon"));
    seq = r.events(EventKind::SequenceStart);
    REQUIRE(seq.size() == 2);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m7SeqSs6));
    CHECK_EQ(seq.back().unit, r.script.desilva());
    REQUIRE(!r.signals(kSignalC1m7StopSound).empty());
    // Ende der Sequenz SS5 wirkt nicht, Ende von SS6: DeSilva frei und im Strike-Team, Ziel 1.
    REQUIRE(r.sequence_ended(kC1m7SeqSs5));
    CHECK(!r.script.desilva_joined());
    CHECK(r.logged("C1M7: Scripted Sequence Dying (pSSTask=00000001) (pSSDef=00575278)"));
    REQUIRE(r.sequence_ended(kC1m7SeqSs6));
    CHECK(r.script.desilva_joined());
    CHECK(r.has_flag(r.script.desilva(), game::units::UnitStrikeTeam));
    CHECK(!r.has_flag(r.script.desilva(), game::units::UnitAsleep));
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 1);
    // SS7 nach 40 s, SS7B nach weiteren 17 s; Ende von SS7B: Zustand 3, Ziel 3.
    r.seconds(36.0);
    CHECK(!r.logged("C1M7: Play SS7 dialogue (Zim distress call)"));
    r.seconds(4.1);
    CHECK(r.logged("C1M7: Play SS7 dialogue (Zim distress call)"));
    r.finish_dialogue(kC1m7Ss7);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS7 (Zim distress call)"));
    r.seconds(17.2);
    CHECK(r.logged("C1M7: Play SS7B dialogue (Barrie responds to Zim distress call)"));
    r.finish_dialogue(kC1m7Ss7b);
    CHECK(r.logged("C1M7: Barrie activates beacon"));
    CHECK_EQ(r.script.state(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 3);
    // SS8: Spucker greifen Sigma 5 an (drei nahe, x links von 891 zwei).
    r.node("SS8");
    CHECK(r.logged("C1M7: Spitters attacking Sigma5 triggered"));
    CHECK(r.logged("C1M7: Left  spitters attack Sigma5 = 2"));
    CHECK(r.logged("C1M7: Right spitters attack Sigma5 = 1"));
    CHECK(r.host.units_.find(r.spitters[0])->order.kind == OrderKind::Move);
    CHECK(r.host.units_.find(r.spitters[3])->order.kind == OrderKind::None);
    CHECK(!r.logged("C1M7: Prepare to haul brain"));
    CHECK_EQ(r.script.spitters_near(), 3);
    // Spucker an den Zonen tot (Waffen): Bergen vorbereiten, Zim und Sigma 5 laufen zu ihren Zielen.
    r.kill(r.spitters[0]);
    r.kill(r.spitters[1]);
    CHECK(!r.logged("C1M7: Prepare to haul brain"));
    r.kill(r.spitters[2]);
    CHECK_EQ(r.count("C1M7: Spit bug killed"), 3);
    CHECK(r.logged("C1M7: Prepare to haul brain"));
    CHECK(r.logged("C1M7: Enable Sigma5"));
    CHECK(r.logged("C1M7: Make Sigma5 non-passive"));
    // Steuerblock 0x20 mit 4 an Zim und die fünf Soldaten als eigene Art (13.73), für den Weg aus der Grube.
    const auto cost = r.controls(game::kUnitControlCostClass);
    REQUIRE(cost.size() == 6u);
    CHECK_EQ(cost[0].unit, r.zim);
    for (size_t i = 0; i < 5; ++i) CHECK_EQ(cost[i + 1].unit, r.troops[i]);
    for (const GameEvent& e : cost) CHECK_EQ(e.b, 4);
    r.step();
    CHECK(r.logged("C1M7: Found Zima and Sigma5 troopers"));
    CHECK(r.logged("C1M7: Zim deactivates beacon"));
    const Unit* z = r.host.units_.find(r.zim);
    CHECK(z->order.kind == OrderKind::Move);
    CHECK_EQ(z->order.point.x, v.zim_target.p.x);
    CHECK(!z->has(game::units::UnitAsleep));
    // Bewegung: die Soldaten kommen an und stehen.
    for (int i = 0; i < 4; ++i)
        r.host.units_.find(r.troops[static_cast<size_t>(i)])->place(c1m7_sigma5_targets()[static_cast<size_t>(i)].p, 0);
    r.step();
    CHECK(!r.logged("C1M7: Haul the brain away (SS8)"));
    r.host.units_.find(r.troops[4])->place(c1m7_sigma5_targets()[4].p, 0);
    r.step();
    CHECK(r.logged("C1M7: Haul the brain away (SS8)"));
    CHECK(r.logged("C1M7: Sigma5 begins hauling brain to exit"));
    // Halt 1 des Bergens hält die Kamera; die zweite Einstellung kommt nach 7 s, SS8 nach 17 s.
    CHECK(r.script.camera_held());
    const int releases = r.host.releases;
    r.seconds(7.2);
    CHECK(r.logged("C1M7: Set 2nd camera shot for hauling sequence"));
    r.seconds(10.0);
    CHECK(r.logged("C1M7: Play SS8 dialogue (Cleared for retrieval)"));
    CHECK(r.last_zone_action() == RetrievalAction::Activate);
    CHECK_EQ(r.events(EventKind::RetrievalZone).back().text, std::string("RZone"));
    CHECK_EQ(r.host.releases, releases);
    r.finish_dialogue(kC1m7Ss8);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS8 (Cleared for retrieval)"));
    CHECK(r.logged("C1M7: Camera shot for hauling sequence finished"));
    CHECK_EQ(r.host.releases, releases + 1);
    CHECK(!r.script.camera_held());
    CHECK(r.logged("C1M7: Retrieval boat landed"));
    CHECK(r.logged("C1M7: Enable escorts"));
    CHECK_EQ(r.script.state(), 5);
    for (const UnitId e : r.escorts) {
        CHECK(!r.has_flag(e, game::units::UnitHidden));
        CHECK(r.host.units_.find(e)->order.kind == OrderKind::Move);
    }
    // Zustand 5: Leuchtfeuer nach 5 s; das Strike-Team erreicht die Zone (Kamera folgt), SS9.
    r.seconds(5.2);
    CHECK(r.logged("C1M7: Create flares for retrieval"));
    CHECK_EQ(r.signals(kSignalC1m7Flare).size(), 4u);
    r.host.units_.find(r.lieutenant)->place(c1m7_escort_targets()[0].p, 0);
    r.step();
    CHECK(r.logged("C1M7: Play SS9 dialogue (Rouch necks dialogue)"));
    // Rückholung (MISSCONT, Zone mit Schalter 0x3): wer die Zone betritt, geht ohne Ruf an Bord. "call retrieval"
    // hat in C1M7 keinen Fall.
    CHECK(!r.logged("C1M7: Player troopers retrieved"));
    r.push(EventKind::RetrievalCalled, r.lieutenant);
    CHECK_EQ(r.script.state(), 5);
    r.board(r.lieutenant);
    r.board(r.trooper);
    CHECK(!r.logged("C1M7: Player troopers retrieved"));
    r.board(r.script.desilva());
    CHECK_EQ(r.script.retrieved_count(), 3u);
    CHECK(r.logged("C1M7: Player troopers retrieved"));
    CHECK(r.logged("C1M7: Retrieval escort leave"));
    CHECK(r.logged("C1M7: Play victory music"));
    CHECK_EQ(r.host.music.back(), 8);
    CHECK(r.last_zone_action() == RetrievalAction::Deactivate);
    CHECK_EQ(r.script.state(), 6);
    CHECK_EQ(r.host.units_.find(r.escorts[0])->order.point.x, 1220.0f);
    // Halt 3 (Abzug der Begleiter) hält die Kamera bis zum Sieg (das Original gibt ihn nie frei).
    CHECK(r.script.camera_held());
    // Ein spätes Rückholboot setzt Zustand 6 nicht zurück (ABWEICHUNG, c1m7.cpp).
    r.push(EventKind::RetrievalBoatLanded);
    CHECK_EQ(r.script.state(), 6);
    // Zustand 6: Begleiter in der Zone, je einer zurückgeholt; danach 4 s bis zum Sieg.
    for (size_t i = 0; i < 4; ++i) {
        r.node("RZone", r.escorts[i]);
        CHECK(r.logged("C1M7: Escort retrieved UnitID=" + std::to_string(r.escorts[i])));
    }
    CHECK_EQ(r.script.escorts_retrieved(), 4);
    CHECK_EQ(r.host.removed.size(), 4u);
    r.step();
    CHECK(r.logged("C1M7: Retrieval escort troopers retrieved"));
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(4.2);
    CHECK(r.logged("C1M7: Mission completed"));
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.state(), 7);
    CHECK(!r.script.camera_held());  // ABWEICHUNG: Halt 3 beim Sieg frei
    CHECK_EQ(r.old_signals(), 0);
    // Jede Kamerafahrt des Ablaufs ist freigegeben: Halte 4/5 (Landung), 1/2 (Bergen), 3 (Abzug).
    CHECK_EQ(r.host.cameras.size(), 5u);
    CHECK_EQ(r.host.releases, 3);
    // Reihenfolge der wichtigsten Logmarken.
    CHECK(r.index_of("C1M7: Dropship landed") < r.index_of("C1M7: Play SS1 dialogue"));
    CHECK(r.index_of("C1M7: Haul the brain away (SS8)") <
          r.index_of("C1M7: Play SS8 dialogue (Cleared for retrieval)"));
    CHECK(r.index_of("C1M7: Retrieval escort leave") < r.index_of("C1M7: Mission completed"));
    CHECK(r.script.debug_state().find("c1m7_zustand: 7") != std::string::npos);
}

TEST("mission: C1M7 SS1 nach 90 s ohne Knoten, SS2 über den Knoten") {
    Run r;
    r.step();
    r.seconds(89.0);
    CHECK(!r.logged("C1M7: Play SS1 dialogue"));
    r.seconds(1.2);
    CHECK(r.logged("C1M7: Play SS1 dialogue"));
    // SS2 über den Knoten auch bei laufendem Dialog (nur Bit SS1 nötig).
    r.node("SS2");
    CHECK(r.logged("C1M7: Play SS2 dialogue"));
    CHECK_EQ(r.count("C1M7: Play SS2 dialogue"), 1);
    r.node("SS2");
    CHECK_EQ(r.count("C1M7: Play SS2 dialogue"), 1);
}

TEST("mission: C1M7 Tod von DeSilva beendet mit Ziele verfehlt") {
    Run r;
    r.step();
    r.kill(r.script.desilva());
    CHECK(r.logged("C1M7: Terran unit killed UnitID=" + std::to_string(r.script.desilva())));
    CHECK(r.logged("C1M7: Mission failed - special character killed."));
    CHECK(r.logged("C1M7: Halt mission"));
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission failed - special character killed"));
    CHECK_EQ(r.host.status_.result_line, 0x2d0);  // set_string_copy_4f25b0(locale_get_string(0x2d0))
    CHECK_EQ(r.script.state(), 7);
    // Der Landungshalt lief noch: beim Anhalten frei (ABWEICHUNG).
    CHECK(!r.script.camera_held());
    CHECK_EQ(r.host.releases, 1);
    // Angehalten: weder Zeit noch Knoten wirken.
    r.node("SS1");
    r.seconds(100.0);
    CHECK(!r.logged("C1M7: Play SS1 dialogue"));
}

TEST("mission: C1M7 Tod des Leutnants: Logzeile und Halt, den Ausgang setzt die Steuerung") {
    Run r;
    r.step();
    r.kill(r.lieutenant);
    CHECK(r.logged("C1M7: Terran unit killed UnitID=" + std::to_string(r.lieutenant)));
    CHECK(r.logged("C1M7: Lieutenant killed."));
    CHECK(r.logged("C1M7: Halt mission"));
    CHECK(r.host.outcome == MissionOutcome::Running);  // LieutenantDead kommt von MissionController
    CHECK_EQ(r.script.state(), 7);
    // Ein anderer Soldat: nur die Logzeile.
    Run s;
    s.step();
    s.kill(s.trooper);
    CHECK(s.logged("C1M7: Terran unit killed UnitID=" + std::to_string(s.trooper)));
    CHECK(!s.logged("C1M7: Halt mission"));
    CHECK_EQ(s.script.state(), 1);
}

TEST("mission: C1M7 Wanzenlöcher je Welle und Terran awake") {
    Run r;
    r.step();
    r.kill(r.holes[0]);
    CHECK(r.logged("C1M7: Bug hole destroyed wave=1"));
    CHECK(!r.logged("C1M7: Bug hole wave 1 destroyed"));
    r.kill(r.holes[2]);
    CHECK(r.logged("C1M7: Bug hole destroyed wave=2"));
    CHECK(r.logged("C1M7: Bug hole wave 2 destroyed"));  // Welle 1 läuft noch: else-Zweig für Welle 2
    CHECK(!r.logged("C1M7: Bug hole wave 1 destroyed"));
    r.kill(r.holes[1]);
    CHECK(r.logged("C1M7: Bug hole wave 1 destroyed"));
    CHECK_EQ(r.count("C1M7: Bug hole wave 2 destroyed"), 1);
    CHECK((r.script.bits() & kC1m7BitWave1) != 0);
    r.host.events_.push(EventKind::UnitAwake, r.trooper);
    r.step();
    CHECK(r.logged("C1M7: Terran awake UnitID=" + std::to_string(r.trooper)));
}

TEST("mission: C1M7 Bergen: Ausblende am Ausgang, Gehirn folgt Sigma 5 und schickt Zim zum Ausgang") {
    Run r;
    r.to_haul();
    REQUIRE((r.script.bits() & kC1m7BitHaul) != 0);
    CHECK_EQ(r.script.state(), 3);
    // Zim 10 m vor dem Ausgang: Deckkraft 10/15 über 0x421.
    r.host.units_.find(r.zim)->place({894, 1250, 0}, 0);
    r.step();
    bool fade = false;
    for (const GameEvent& e : r.controls(0x421))
        if (e.unit == r.zim) fade = std::abs(e.value - 10.0f / 15.0f) < 1e-4f;
    CHECK(fade);
    CHECK(r.signals(kSignalC1m7UnitMessage).empty());  // alte Marke nicht mehr gesendet
    CHECK(!r.has_flag(r.zim, game::units::UnitHidden));
    CHECK(!r.logged("C1M7: Camera shot for hauling sequence finished"));
    // Sigma-5-Soldat 2 trägt das Gehirn 65 m nach Norden: Gehirn 12,5 m vor y 1258, Zim läuft zum Ausgang.
    CHECK(!r.logged("C1M7: Send Zim to exit"));
    Unit* t2 = r.host.units_.find(r.troops[1]);
    t2->place({t2->position.x, t2->position.y + 65.0f, 0}, 0);
    r.step();
    CHECK(r.logged("C1M7: Send Zim to exit"));
    CHECK_EQ(r.host.units_.find(r.script.brain())->position.y, 1180.5f + 65.0f);
    CHECK_EQ(r.host.units_.find(r.zim)->order.point.y, c1m7_values().zim_exit.p.y);
    // Zim hinter y 1260: Deckkraft 0 beendet die Kamerafahrt des Bergens; über y 1230 einmal Ton 0x183.
    r.host.units_.find(r.zim)->place({894, 1262, 0}, 0);
    r.step();
    CHECK(r.logged("C1M7: Camera shot for hauling sequence finished"));
    CHECK((r.script.bits() & kC1m7BitExitSound) != 0);
    // Deckkraft 0: verborgen, solange die Engine keine Deckkraft zeichnet (ABWEICHUNG); das Gehirn hinter y 1258 auch.
    CHECK(r.has_flag(r.zim, game::units::UnitHidden));
    CHECK(!r.has_flag(r.script.brain(), game::units::UnitHidden));
    t2 = r.host.units_.find(r.troops[1]);
    t2->place({t2->position.x, t2->position.y + 15.0f, 0}, 0);
    r.step();
    CHECK(r.has_flag(r.troops[1], game::units::UnitHidden));
    CHECK(r.has_flag(r.script.brain(), game::units::UnitHidden));
}

TEST("mission: C1M7 Bergen: Sigma 5 trägt das Gehirn Richtung Ausgang, so lange wie die Kamerafahrt") {
    Run r;
    r.to_haul();
    REQUIRE((r.script.bits() & kC1m7BitHaul) != 0);
    const C1m7Values& v = c1m7_values();
    for (size_t i = 0; i < 5; ++i) {
        const Unit* u = r.host.units_.find(r.troops[i]);
        REQUIRE(u != nullptr);
        CHECK(u->order.kind == OrderKind::Move);
        CHECK_EQ(u->order.point.x, c1m7_sigma5_targets()[i].p.x);
        CHECK_EQ(u->order.point.y, v.zim_exit.p.y);
        CHECK_NEAR(u->max_speed * v.shot_end_seconds, v.zim_exit.p.y - c1m7_sigma5_targets()[i].p.y, 1e-2);
    }
    CHECK_EQ(r.controls(0x232).size(), 5u);
}

TEST("mission: C1M7 abgeholte (verborgene) Spucker halten die Zonen nicht besetzt") {
    Run r;
    r.step();
    r.seconds(5.4);
    r.node("SS1");
    r.finish_dialogue(kC1m7Ss1);
    r.node("SS2");
    r.finish_dialogue(kC1m7Ss2);
    r.seconds(20.2);
    r.seconds(15.2);
    r.finish_dialogue(kC1m7Ss4);
    r.node("SS5");
    r.node("SS6");
    r.sequence_ended(kC1m7SeqSs6);
    r.node("SS7");
    r.finish_dialogue(kC1m7Ss7);
    r.seconds(17.2);
    r.finish_dialogue(kC1m7Ss7b);
    r.node("SS8");
    CHECK_EQ(r.script.spitters_near(), 3);
    // Fanggewehr: das Fangschiff holt zwei Spucker ab (ProjectileSystem::collect verbirgt sie, sie leben weiter).
    for (size_t i = 0; i < 2; ++i)
        r.host.units_.find(r.spitters[i])->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
    r.step();
    CHECK_EQ(r.script.spitters_near(), 1);
    CHECK(!r.logged("C1M7: Prepare to haul brain"));
    r.kill(r.spitters[2]);
    CHECK(r.logged("C1M7: Prepare to haul brain"));
}

TEST("mission: C1M7 Kamerahalte blicken nach vorn") {
    // Halt 4 (Landung) blickt von (511, 116, 33) nach unten auf die Landezone.
    const vec3 t = c1m7_camera_target(c1m7_camera_keys()[4], kC1m7CameraTargetDistance);
    CHECK(t.z < c1m7_camera_keys()[4].eye.z);
    const vec3 d = t - c1m7_camera_keys()[4].eye;
    CHECK_NEAR(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z), 32.5, 1e-3);
}

TEST("mission: C1M7 Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto dialogues = c1m7_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m7DialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m7Dialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i) + 1);
        CHECK_EQ(d.address, 0x5749c8u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
    }
    const auto point = [&](const C1m7Point& p) {
        CHECK_EQ(exe.f32(p.address + 0), p.p.x);
        CHECK_EQ(exe.f32(p.address + 4), p.p.y);
        CHECK_EQ(exe.f32(p.address + 8), p.p.z);
    };
    for (size_t i = 0; i < c1m7_flares().size(); ++i) {
        CHECK_EQ(c1m7_flares()[i].address, 0x574a88u + static_cast<uint32_t>(i) * 12);
        point(c1m7_flares()[i]);
    }
    for (size_t i = 0; i < c1m7_escort_targets().size(); ++i) {
        CHECK_EQ(c1m7_escort_targets()[i].address, 0x574ab8u + static_cast<uint32_t>(i) * 12);
        point(c1m7_escort_targets()[i]);
    }
    for (size_t i = 0; i < c1m7_sigma5_targets().size(); ++i) {
        CHECK_EQ(c1m7_sigma5_targets()[i].address, 0x574b28u + static_cast<uint32_t>(i) * 12);
        point(c1m7_sigma5_targets()[i]);
    }
    const auto keys = c1m7_camera_keys();
    for (size_t i = 0; i < keys.size(); ++i) {
        const C1m7CameraKey& k = keys[i];
        CHECK_EQ(k.eye_address, 0x574cc8u + static_cast<uint32_t>(i) * 12);
        CHECK_EQ(k.rotation_address, 0x574d10u + static_cast<uint32_t>(i) * 16);
        CHECK_EQ(exe.f32(k.eye_address + 0), k.eye.x);
        CHECK_EQ(exe.f32(k.eye_address + 4), k.eye.y);
        CHECK_EQ(exe.f32(k.eye_address + 8), k.eye.z);
        CHECK_EQ(exe.f32(k.rotation_address + 0), k.rotation.x);
        CHECK_EQ(exe.f32(k.rotation_address + 4), k.rotation.y);
        CHECK_EQ(exe.f32(k.rotation_address + 8), k.rotation.z);
        CHECK_EQ(exe.f32(k.rotation_address + 12), k.rotation.w);
    }
    const C1m7Values& v = c1m7_values();
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c3b0), v.camera2_seconds);
    CHECK_EQ(exe.f32(0x55c890), v.camera_end_seconds);
    CHECK_EQ(exe.f32(0x55c4e0), v.ss1_seconds);
    CHECK_EQ(exe.f32(0x55c310), v.ss2_seconds);
    CHECK_EQ(exe.f32(0x55c4e4), v.ss4_seconds);
    CHECK_EQ(exe.f32(0x55c4c4), v.ss7_seconds);
    CHECK_EQ(exe.f32(0x55c6b8), v.ss7b_seconds);
    CHECK_EQ(exe.f32(0x55c30c), v.zone_timer_seconds);
    CHECK_EQ(exe.f32(0x55c570), v.second_shot_seconds);
    CHECK_EQ(exe.f32(0x55c3bc), v.shot_end_seconds);
    CHECK_EQ(exe.f32(0x55c344), v.flares_seconds);
    CHECK_EQ(exe.f32(0x55c3b0), v.complete_seconds);
    CHECK_EQ(exe.f32(0x55c55c), v.stop_speed_sq);
    CHECK_EQ(exe.f32(0x55c568), v.target_dist_sq);
    CHECK_EQ(exe.f32(0x55c8b0), v.escort_near_dist_sq);
    CHECK_EQ(exe.f32(0x55c8b4), v.spitter_dist_sq);
    CHECK_EQ(exe.f32(0x55c89c), v.exit_y);
    CHECK_EQ(exe.f32(0x55c6d4), v.fade_scale);
    CHECK_EQ(exe.f32(0x55c898), v.exit_sound_y);
    CHECK_EQ(exe.f32(0x55c8a4), v.brain_exit_y);
    CHECK_EQ(exe.f32(0x55c354), v.drip_z);
    CHECK_EQ(exe.i32(0x596478 + 9 * 200 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + 9 * 200 + 4)), std::string("C1M7"));
    for (const C1m7Point* p : {&v.desilva_position, &v.desilva_facing, &v.haul_direction, &v.zim_target, &v.zim_exit,
                               &v.brain_position, &v.rockwall_position, &v.rockwall_facing, &v.flare_direction,
                               &v.zone_a, &v.zone_b, &v.spitter_centre, &v.zim_beacon})
        point(*p);
    // Zahlen im Code: Bytefolge innerhalb der Funktion.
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
        uint32_t u = 0;
        std::memcpy(&u, &f, 4);
        return le(prefix, u);
    };
    CHECK(in_code(0x4d1380, 227, lef(0x68, v.landing_camera_seconds)));
    CHECK(in_code(0x4d1380, 227, le(0x68, static_cast<uint32_t>(v.landing_sound))));
    CHECK(in_code(0x4d0f80, 995, lef(0x68, v.second_camera_seconds)));
    CHECK(in_code(0x4d3390, 73, lef(0x68, v.haul_camera_seconds)));
    CHECK(in_code(0x4d3460, 56, lef(0x68, v.haul_camera_seconds)));
    CHECK(in_code(0x4d1f90, 173, lef(0x68, v.zone_radius)));
    CHECK(in_code(0x4d1470, 1576, lef(0x68, v.flare_net_radius)));
    CHECK(in_code(0x4d1470, 1576, le(0x68, static_cast<uint32_t>(v.crash_sound))));
    CHECK(in_code(0x4d3620, 95, le(0x68, static_cast<uint32_t>(v.desilva_type))));
    CHECK(in_code(0x4d0bc0, 265, le(0, static_cast<uint32_t>(v.rockwall_type))));
    CHECK(in_code(0x4cffb0, 3047, {0x83, 0xfb, static_cast<uint8_t>(v.spitbug_type)}));
    CHECK(in_code(0x4cffb0, 3047, le(0x68, static_cast<uint32_t>(v.beacon_sound))));
    CHECK(in_code(0x4cffb0, 3047, le(0x68, static_cast<uint32_t>(v.objective_base))));
    CHECK(in_code(0x4cffb0, 3047, le(0x68, static_cast<uint32_t>(v.fail_line))));
    CHECK(in_code(0x4d22b0, 127, le(0, static_cast<uint32_t>(v.haul_sound_a))));
    CHECK(in_code(0x4d22b0, 127, le(0, static_cast<uint32_t>(v.haul_sound_b))));
    CHECK(in_code(0x4d3200, 104, le(0x68, static_cast<uint32_t>(v.drip_sound))));
    // Namen und Pfade.
    REQUIRE(c1m7_sequences().size() == static_cast<size_t>(kC1m7SequenceCount));
    for (size_t i = 0; i < c1m7_sequences().size(); ++i) {
        const C1m7Sequence& s = c1m7_sequences()[i];
        CHECK_EQ(s.index, static_cast<int32_t>(i));
        CHECK_EQ(exe.cstring(s.path_address), std::string(s.path));
    }
    CHECK_EQ(c1m7_sequence(kC1m7SeqInit)->path_address, 0x575298u);
    CHECK_EQ(c1m7_sequence(kC1m7SeqSs5)->path_address, 0x575278u);
    CHECK_EQ(c1m7_sequence(kC1m7SeqSs6)->path_address, 0x575258u);
    // c1m7_set_retrieval_zone_4d0f30: push 1, push 1, push esi vor table_add_entry_4f2a80 (Schalter 0x3).
    CHECK(in_code(0x4d0f30, 74, {0x6a, 0x01, 0x6a, 0x01, 0x56}));
    CHECK_EQ(exe.cstring(0x564a20), std::string(kC1m7BrainPath));
    CHECK_EQ(exe.cstring(0x575914), std::string(kC1m7FlarePath));
    CHECK_EQ(exe.cstring(0x575350), std::string(kC1m7Zim));
    CHECK_EQ(exe.cstring(0x575348), std::string(kC1m7Troop));
    CHECK_EQ(exe.cstring(0x57530c), std::string(kC1m7Escort));
    CHECK_EQ(exe.cstring(0x575b54), std::string(kC1m7DeSilva));
    CHECK_EQ(exe.cstring(0x5753e0), std::string(kC1m7LandingZone));
    CHECK_EQ(exe.cstring(0x575a3c), std::string(kC1m7Drip));
    CHECK_EQ(exe.cstring(0x575a74), std::string(kC1m7Wall));
    CHECK_EQ(exe.cstring(0x575b4c), std::string(kC1m7Left));
    CHECK_EQ(exe.cstring(0x575b44), std::string(kC1m7Right));
    CHECK_EQ(exe.cstring(0x56ddcc), std::string(kC1m7RZone));
    CHECK_EQ(exe.cstring(0x57513c), std::string(kC1m7Launch));
    for (const auto& [addr, note] : std::vector<std::pair<uint32_t, std::string>>{{0x5690b8, "SS1"},
                                                                                  {0x56ddb8, "SS2"},
                                                                                  {0x56dd80, "SS3"},
                                                                                  {0x56dd68, "SS4"},
                                                                                  {0x56fc4c, "SS5"},
                                                                                  {0x570d4c, "SS6"},
                                                                                  {0x56dd50, "SS7"},
                                                                                  {0x56fc48, "SS8"}})
        CHECK_EQ(exe.cstring(addr), note);
    // Logmarken, die das Skript wörtlich schreibt (Formate mit Platzhaltern wie in der Exe).
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x5752b8, "C1M7: Create"},
        {0x57522c, "C1M7: Destroy"},
        {0x575374, "C1M7: Set retrieval zone"},
        {0x57523c, "C1M7: Play battle music"},
        {0x5752c8, "C1M7: Create in game units"},
        {0x5752e4, "C1M7: Found Escort trooper UnitID=%d"},
        {0x575314, "C1M7: Found Sigma5 trooper <%s> UnitID=%d"},
        {0x575354, "C1M7: Initialise Event icons"},
        {0x575780, "C1M7: Protect Sigma 5"},
        {0x575798, "C1M7: Protect escorts"},
        {0x575a7c, "C1M7: %s Wall links"},
        {0x5753e4, "C1M7: Begin mission"},
        {0x575168, "C1M7: Dropship landed"},
        {0x575148, "C1M7: Landing point (%f,%f,%f)"},
        {0x575a44, "C1M7: Find Drip Nodes"},
        {0x575a5c, "C1M7: Drip Node found"},
        {0x575884, "C1M7: Make Strike team non-passive"},
        {0x575850, "C1M7: Squad1 Slot=%d UnitID=%d set to non-passive"},
        {0x57581c, "C1M7: Squad2 Slot=%d UnitID=%d set to non-passive"},
        {0x5757e8, "C1M7: Squad3 Slot=%d UnitID=%d set to non-passive"},
        {0x5757b0, "C1M7: Specialist Slot=%d UnitID=%d set to non-passive"},
        {0x575210, "C1M7: Dialog timer cleared"},
        {0x57574c, "C1M7: Play SS1 dialogue"},
        {0x575730, "C1M7: Play SS2 dialogue"},
        {0x575714, "C1M7: Play SS3 crash sound"},
        {0x5756f8, "C1M7: Play SS4 dialogue"},
        {0x5756d8, "C1M7: Tanker triggered (SS5)"},
        {0x5756b0, "C1M7: Rescue DeSilva triggered (SS6)"},
        {0x57568c, "C1M7: DeSilva deactivates beacon"},
        {0x575618, "C1M7: Play SS7 dialogue (Zim distress call)"},
        {0x575648, "C1M7: Play SS7B dialogue (Barrie responds to Zim distress call)"},
        {0x5755ec, "C1M7: Spitters attacking Sigma5 triggered"},
        {0x575b18, "C1M7: Left  spitters attack Sigma5 = %d"},
        {0x575aec, "C1M7: Right spitters attack Sigma5 = %d"},
        {0x5755c4, "C1M7: Found Zima and Sigma5 troopers"},
        {0x5755a4, "C1M7: Zim deactivates beacon"},
        {0x575584, "C1M7: Prepare to haul brain"},
        {0x575768, "C1M7: Enable Sigma5"},
        {0x575aac, "C1M7: Make Sigma5 non-passive"},
        {0x575acc, "C1M7: Make Escorts non-passive"},
        {0x575530, "C1M7: Haul the brain away (SS8)"},
        {0x5758e8, "C1M7: Sigma5 begins hauling brain to exit"},
        {0x575554, "C1M7: Set 2nd camera shot for hauling sequence"},
        {0x5754fc, "C1M7: Camera shot for hauling sequence finished"},
        {0x575964, "C1M7: Send Zim to exit"},
        {0x5754a4, "C1M7: Play SS8 dialogue (Cleared for retrieval)"},
        {0x575484, "C1M7: Retrieval boat landed"},
        {0x5758a8, "C1M7: Enable escorts"},
        {0x5754d8, "C1M7: Create flares for retrieval"},
        {0x575454, "C1M7: Play SS9 dialogue (Rouch necks dialogue)"},
        {0x5753bc, "C1M7: Player troopers retrieved"},
        {0x575434, "C1M7: Retrieval escort leave"},
        {0x5758c0, "C1M7: Send escorts to retrieval zone"},
        {0x575418, "C1M7: Play victory music"},
        {0x5751ec, "C1M7: Escort retrieved UnitID=%d"},
        {0x575390, "C1M7: Retrieval escort troopers retrieved"},
        {0x5753fc, "C1M7: Mission completed"},
        {0x5750c4, "C1M7: Terran unit killed UnitID=%d"},
        {0x575090, "C1M7: Mission failed - special character killed."},
        {0x575120, "C1M7: Lieutenant killed."},
        {0x5750e8, "C1M7: Spit bug killed"},
        {0x575100, "C1M7: Terran awake UnitID=%d"},
        {0x5751c8, "C1M7: Bug hole destroyed wave=%d"},
        {0x5751a4, "C1M7: Bug hole wave 1 destroyed"},
        {0x575180, "C1M7: Bug hole wave 2 destroyed"},
        {0x575b9c, "C1M7: Halt mission"},
        {0x575038, "C1M7: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x575000, "C1M7: End dialog C1M7_Dialogue_SS1 (DeSilva report)"},
        {0x574fcc, "C1M7: End dialog C1M7_Dialogue_SS2 (Barrie report)"},
        {0x574f90, "C1M7: End dialog C1M7_Dialogue_SS4 (DeSilva distress call)"},
        {0x574f70, "C1M7: DeSilva activates beacon"},
        {0x574f38, "C1M7: End dialog C1M7_Dialogue_SS6 (DeSilva rescued)"},
        {0x574f00, "C1M7: End dialog C1M7_Dialogue_SS7 (Zim distress call)"},
        {0x574eb4, "C1M7: End dialog C1M7_Dialogue_SS7B (Barrie responds to Zim distress call)"},
        {0x574e94, "C1M7: Barrie activates beacon"},
        {0x574e58, "C1M7: End dialog C1M7_Dialogue_SS8 (Cleared for retrieval)"},
        {0x574dec, "C1M7: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
    CHECK_EQ(exe.cstring(0x575aa0), std::string("Enabling"));
    CHECK_EQ(exe.cstring(0x575a94), std::string("Disabling"));
}

TEST("mission: C1M7 Knoten im Wegnetz und Labels in der Platzierung von c1m7") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m7");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    // Knoten, auf die das Skript hört bzw. die es sucht. Bit 25 (0x2000000, MissionController::kTriggerNodeFlag)
    // tragen die Auslöser SS1 bis SS8 und RZone.
    for (const char* note : {"SS1", "SS2", "SS5", "SS6", "SS7", "SS8", "RZone"}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        if (n == nav::kNoIndex) {
            test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + note);
            continue;
        }
        CHECK((mesh.node(n).flags & 0x2000000u) != 0);
    }
    for (const char* note : {"LZ", "Left", "Right", "Drip", "Wall"}) {
        if (mesh.find_by_note(note) == nav::kNoIndex)
            test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + note);
    }
    int drips = 0;
    mesh.for_each_by_note("Drip", [&](nav::NodeIndex) {
        ++drips;
        return true;
    });
    CHECK(drips > 0);
    // Platzierung: Zim, "Troop01" bis "Troop05", vier Begleiter; DeSilva legt das Skript an.
    const LevelEntry* level = level_by_name(level_table(), "C1M7");
    REQUIRE(level != nullptr);
    CHECK_EQ(level->script_class, 14);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    std::map<std::string, int> labels;
    for (const PlacementUnit& u : files->placement->units) {
        if (u.data_file < 0) continue;
        const auto& label = files->data_files[static_cast<size_t>(u.data_file)].unit.label;
        if (!label) continue;
        ++labels[*label];
        // c1m7_check_velocity_distance_4d2470 misst räumlich (z zählt) gegen Ziele mit z = 0 (0x574b28): die
        // Sigma-5-Soldaten stehen in der Platzierung höchstens 4 m darüber, das Bergen ist also erreichbar.
        if (label->size() == 7 && files::iequals(std::string_view(*label).substr(0, 5), kC1m7Troop)) {
            const int i = (*label)[6] - '1';
            if (i >= 0 && i < 5)
                CHECK(std::abs(u.position.z - c1m7_sigma5_targets()[static_cast<size_t>(i)].p.z) < 4.0f);
        }
    }
    int zim = 0, escorts = 0;
    for (const auto& [l, n] : labels) {
        if (files::iequals(l, kC1m7Zim)) zim += n;
        if (files::iequals(l, kC1m7Escort)) escorts += n;
    }
    CHECK_EQ(zim, 1);
    CHECK_EQ(escorts, 4);
    for (int i = 1; i <= 5; ++i) {
        char l[16];
        std::snprintf(l, sizeof l, "Troop%02d", i);
        CHECK_EQ(labels[l], 1);
    }
    // Spucker der Platzierung um 0x574c98: Typ 0x18 ist ST_UNIT_TYPE_BUG_SPITBUG.
    CHECK_EQ(types.name_of(c1m7_values().spitbug_type), std::string_view("ST_UNIT_TYPE_BUG_SPITBUG"));
    CHECK_EQ(types.name_of(c1m7_values().desilva_type), std::string_view("ST_UNIT_TYPE_TERRAN_MI_ENSIGN_DESILVA"));
    CHECK_EQ(types.name_of(c1m7_values().rockwall_type), std::string_view("ST_UNIT_TYPE_PE_ROCKWALL_C1M7"));
    CHECK_EQ(types.name_of(c1m7_values().bughole_type), std::string_view("ST_UNIT_TYPE_PE_BUGHOLE"));
}

TEST("mission: C1M7 SS9 über den Blick der Kamera") {
    Run r;
    r.to_haul();
    r.seconds(17.2);
    r.finish_dialogue(kC1m7Ss8);
    REQUIRE(r.script.state() == 5);
    r.seconds(5.2);
    // Der Leutnant steht weit weg; die Kamera blickt aus 30 m Abstand von Begleiterziel 0 (near_574ab8_4d3360).
    r.host.look = CameraLook{c1m7_escort_targets()[0].p, c1m7_escort_targets()[0].p + vec3{0.0f, -50.0f, 0.0f}};
    r.step();
    CHECK(!r.logged("C1M7: Play SS9 dialogue (Rouch necks dialogue)"));
    r.host.look = CameraLook{c1m7_escort_targets()[0].p, c1m7_escort_targets()[0].p + vec3{0.0f, -30.0f, 10.0f}};
    r.step();
    CHECK(r.logged("C1M7: Play SS9 dialogue (Rouch necks dialogue)"));
}

TEST("mission: C1M7 Rückholboot vor dem Dialog SS8 und Flags von Sigma 5 bei SS7") {
    Run r;
    r.step();
    r.seconds(5.4);
    r.node("SS1");
    r.finish_dialogue(kC1m7Ss1);
    r.node("SS2");
    r.finish_dialogue(kC1m7Ss2);
    r.seconds(20.2);
    r.seconds(15.2);
    r.finish_dialogue(kC1m7Ss4);
    r.node("SS5");
    r.node("SS6");
    REQUIRE(r.sequence_ended(kC1m7SeqSs6));
    r.node("SS7");
    // clear_unit_flags_ee7fffff_4d1bb0: Zim und Sigma 5 wach, die übrigen Bits als Marke.
    CHECK(!r.has_flag(r.zim, game::units::UnitAsleep));
    CHECK(!r.has_flag(r.troops[2], game::units::UnitAsleep));
    const auto flags = r.signals(kSignalC1m7UnitFlags);
    REQUIRE(flags.size() == 6u);
    CHECK_EQ(static_cast<uint32_t>(flags[0].a), 0xee7fffffu);
    CHECK_EQ(flags[0].unit, r.zim);
    // 0x917 von außen (RetrievalBoatLanded) wirkt wie im Original, solange das Boot noch nicht gelandet ist.
    r.push(EventKind::RetrievalBoatLanded);
    CHECK(r.logged("C1M7: Retrieval boat landed"));
    CHECK(r.logged("C1M7: Enable escorts"));
    CHECK_EQ(r.script.state(), 5);
}

TEST("mission: C1M7 Landung nur über begin_mission, DropshipLanded ohne Wirkung") {
    Run r;
    r.step();
    REQUIRE(r.signals(kSignalC1m7Launch).size() == 1);
    GameEvent l;
    l.kind = EventKind::DropshipLanded;
    r.host.events_.push(l);
    r.step();
    CHECK_EQ(r.signals(kSignalC1m7Launch).size(), 1u);
    CHECK_EQ(r.count("C1M7: Dropship landed"), 1);
}

TEST("mission: C1M7 Sequenzen und Rückholzone des Siegwegs gibt es in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Kamera der Tabelle wie in der Datei: Komponente "Camera" mit Befehl "N0C0=1 1".
    for (const C1m7Sequence& q : c1m7_sequences()) {
        const auto text = fs.read_text(q.path);
        if (!text) {
            test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + std::string(q.path));
            continue;
        }
        size_t c = text->find("Name=Camera\r\n");
        if (c == std::string::npos) c = text->find("Name=Camera\n");
        bool camera_on = false;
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
    auto file = nav::load_nav_file(fs, "c1m7");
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
    CHECK_EQ(starts, 2);
    CHECK_EQ(zones, 3);  // Create, Activate, Deactivate
}

TEST("mission: C1M7 stehende Strukturen lösen keinen Knoten aus (nur Soldaten, vehicle_set_node_4a0bf0)") {
    Run r;
    r.step();
    r.seconds(5.4);
    // Munitionslager des Menschen auf SS1: die Steuerung meldet auch stehende Einheiten.
    const UnitId dump = add_unit(r.host, Side::Human, "", {123, 163, 14});
    r.host.units_.find(dump)->kind = game::units::UnitKind::Structure;
    r.node("SS1", dump);
    CHECK(!r.logged("C1M7: Play SS1 dialogue"));
    r.node("SS1");
    CHECK(r.logged("C1M7: Play SS1 dialogue"));
}

TEST("mission: C1M7 Grube von Sigma 5 nur über Kanten der Kostenklasse 3 (0x20 mit 4)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m7");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    // Ziel von Sigma-5-Soldat 4 und Startplatz von "Troop05" liegen in verschiedenen Regionen; die Kanten dazwischen
    // haben Kostenklasse 3, die Vorgabe der Wegsuche ist 1: ohne die Wirkung der Marke findet die Bewegung keinen Weg.
    const auto to = mesh.region_at(c1m7_sigma5_targets()[4].p);
    const auto from = mesh.region_at(vec3{903.5f, 1207.7f, 0.8f});
    REQUIRE(to.has_value());
    REQUIRE(from.has_value());
    REQUIRE(*to != *from);
    const nav::NodeIndex a = mesh.region(*from).node, b = mesh.region(*to).node;
    int links = 0;
    for (const nav::LinkIndex l : mesh.node(a).links) {
        const nav::NavLink& link = mesh.links()[l];
        if (link.other(a) != b) continue;
        ++links;
        CHECK_EQ(link.cost_class, 3);
    }
    CHECK_EQ(links, 1);
}
