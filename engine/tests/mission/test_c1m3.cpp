// Tests des Missionsskripts C1M3 (mission/scripts/c1m3.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Zeit, Dialogende,
// Wecken der Verwundeten, Tod der Plasma-Bugs und von Terranern, Spezialbefehl "call retrieval", Ende der Sequenzen,
// Einsteigen ins Rückholboot). Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in
// der Locale, Rückholzone und Plasma-Bugs von c1m3, Einträge der Sequenz c1m3init. Paket w7-skripte-c1m2.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/scripts/c1m3.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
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

class C1m3Host final : public ScriptHost {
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
        u.label = req.label;
        u.flags = req.flags;
        u.health = 1.0f;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units_.add(u);
    }
    bool remove(UnitId id) override { return units_.remove(id); }
    std::optional<vec3> node_position(std::string_view note) const override {
        if (files::iequals(note, "RZone")) return vec3{138.62709f, 540.878174f, 41.431168f};
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        objective_lines.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names.emplace_back(name);
        (void)def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    void camera_move(vec3, vec3, vec3, vec3, float) override {}
    void camera_release() override {}
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }

    LevelEntry level_{10, "C1M3"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    std::vector<SpawnRequest> spawns;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

// Einsatz: Strike-Team (Leutnant und ein Soldat) und drei Plasma-Bugs (Typ 0x15) wie die Platzierung von c1m3.
struct Run {
    C1m3Host host;
    C1m3Script script;
    UnitId leader = kNoUnit;
    UnitId soldier = kNoUnit;
    std::vector<UnitId> plasma;
    uint64_t cursor = 0;
    std::vector<GameEvent> seen;

    Run() {
        Unit l;
        l.side = Side::Human;
        l.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
        l.place({546.0f, 1058.0f, 9.0f}, 0);
        leader = host.units_.add(l);
        Unit s = l;
        s.flags = game::units::UnitStrikeTeam;
        soldier = host.units_.add(s);
        const vec3 at[3] = {{257.59f, 835.42f, 43.47f}, {847.86f, 223.54f, 21.56f}, {369.08f, 127.71f, 40.35f}};
        for (const vec3 p : at) {
            Unit b;
            b.side = Side::Computer;
            b.kind = game::units::UnitKind::Bug;
            b.type = 0x15;
            b.place(p, 0);
            plasma.push_back(host.units_.add(b));
        }
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) { seen.push_back(e); });
    }
    void tick(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(host.events_.tick() + 1);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { tick(static_cast<int>(s * 30.0 + 0.5)); }
    void signal(std::string_view text, int32_t a = 0, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        e.a = a;
        e.unit = unit;
        host.events_.push(std::move(e));
    }
    void end_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.text = std::string(c1m3_dialogue(number)->name);
        host.events_.push(std::move(e));
        tick();
    }
    void awake(UnitId id) {
        host.events_.push(EventKind::UnitAwake, id);
        tick();
    }
    void kill(UnitId id) {
        Unit* u = host.units_.find(id);
        u->flags |= game::units::UnitDead;
        u->health = 0.0f;
        host.events_.push(EventKind::UnitKilled, id, soldier, static_cast<int32_t>(u->type));
        tick();
    }
    int count(std::string_view mark, int a = -1, int b = -1) const {
        int n = 0;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == mark && (a < 0 || e.a == a) && (b < 0 || e.b == b)) ++n;
        return n;
    }
    bool logged(std::string_view line) const {
        return std::find(host.lines.begin(), host.lines.end(), std::string(line)) != host.lines.end();
    }
    size_t log_index(std::string_view line) const {
        return static_cast<size_t>(std::find(host.lines.begin(), host.lines.end(), std::string(line)) -
                                   host.lines.begin());
    }
    // Von Create bis "Cleared for retrieval" (Zustand 4).
    void to_cleared() {
        tick();          // Zustand 0: Begin mission, Lagerfeuer
        seconds(4.2);    // SS1A nach 4 s
        end_dialogue(kC1m3DialogueSs1a);
        for (const UnitId id : script.troopers()) awake(id);
        end_dialogue(kC1m3DialogueSs1b);
        seconds(2.2);    // Dialogzeit abgelaufen: SS3 und SS4 dürfen spielen
        kill(plasma[0]);
        end_dialogue(kC1m3DialogueSs3);
        seconds(2.2);
        kill(plasma[1]);
        end_dialogue(kC1m3DialogueSs4);
        seconds(2.2);
        kill(plasma[2]);
        tick();          // SS2
        end_dialogue(kC1m3DialogueSs2);
        tick();          // Zustand 3 -> 4
    }
};

}  // namespace

TEST("mission: C1M3 Fabrik liefert das Skript") {
    auto s = make_c1m3();
    REQUIRE(s != nullptr);
    CHECK_EQ(std::string(s->name()), std::string("C1M3"));
}

TEST("mission: C1M3 Create legt die Verwundeten an und findet die Plasma-Bugs") {
    Run r;
    REQUIRE(r.host.spawns.size() == 6u);
    const auto t = c1m3_troopers();
    for (size_t i = 0; i < 6; ++i) {
        const SpawnRequest& q = r.host.spawns[i];
        CHECK_EQ(q.type, static_cast<game::units::TypeId>(t[i].type));
        CHECK_EQ(q.label, std::string(t[i].name));
        CHECK((q.flags & game::units::UnitAsleep) != 0);
        CHECK_NEAR(q.position.x, t[i].position.x, 1e-4f);
        CHECK_NEAR(q.yaw, std::atan2(t[i].direction.y, t[i].direction.x), 1e-6f);
        const Unit* u = r.host.units_.find(r.script.troopers()[i]);
        REQUIRE(u != nullptr);
        CHECK_NEAR(u->health, t[i].health, 1e-6f);
    }
    CHECK_EQ(r.script.troopers_left(), 6);
    CHECK_EQ(r.script.plasma_left(), 3);
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], 0xc);
    CHECK_EQ(r.count(kSignalC1m3Icon, -1, 1), 6);
    CHECK_EQ(r.count(kSignalC1m3Pointer, 3, 1), 1);
    char found[64];
    std::snprintf(found, sizeof found, "C1M3: Found plasma bug UnitID=%3u", r.plasma[0]);
    const std::vector<std::string> head = {"C1M3: Create", "C1M3: Set retrieval zone", "C1M3: Play battle music",
                                           "C1M3: Create in game units", "C1M3: Find Special Units", found};
    REQUIRE(r.host.lines.size() >= head.size());
    CHECK(std::equal(head.begin(), head.end(), r.host.lines.begin()));
    CHECK(r.logged("C1M3: Found 6 wounded troopers"));
    CHECK(r.logged("C1M3: Found 3 plasma bugs"));
    CHECK_EQ(r.host.lines.back(), std::string("C1M3: Initialise Event icons"));
    // Zufall: nur die Zeit der Explosionen.
    MsvcRand ref(1);
    ref.next();
    CHECK_EQ(r.host.rng_.state(), ref.state());
}

TEST("mission: C1M3 Ablauf vom Lagerfeuer bis zum Sieg (Won)") {
    Run r;
    r.tick();
    CHECK(r.logged("C1M3: Begin mission"));
    CHECK(r.logged("C1M3: Dropship landed"));
    CHECK(r.logged("C1M3: Landing point (580.599976,1100.500000,5.500000) direction (1.000000 0.000000 0.000000) "));
    CHECK(r.logged("C1M3: Begin camp fire scene"));
    CHECK(r.logged("C1M3: Setting unit position for <Trooper01>"));
    CHECK(r.logged("C1M3: Setting unit position for <Trooper02>"));
    CHECK_EQ(r.count(kSignalC1m3Place), 2);
    CHECK_EQ(r.count(kSignalC1m3Sequence, kC1m3SequenceInit), 1);
    CHECK_EQ(r.count(kSignalC1m3Fire), 4);
    CHECK_EQ(r.script.state(), 1);
    CHECK_EQ(r.host.status_.objective_line, c1m3_text(1));
    // SS1A nach 4 s.
    r.seconds(3.8);
    CHECK(r.host.dialogues.empty());
    r.seconds(0.4);
    REQUIRE(r.host.dialogues.size() == 1u);
    CHECK_EQ(r.host.dialogues[0], kC1m3DialogueSs1a);
    r.end_dialogue(kC1m3DialogueSs1a);
    CHECK(r.logged("C1M3: End dialog C1M3_Dialogue_SS1A (...)"));
    // Sechs Verwundete wecken: jeder kommt ins Strike-Team.
    for (const UnitId id : r.script.troopers()) r.awake(id);
    CHECK_EQ(r.script.troopers_left(), 0);
    for (const UnitId id : r.script.troopers()) {
        const Unit* u = r.host.units_.find(id);
        CHECK(u->has(game::units::UnitStrikeTeam));
        CHECK(!u->has(game::units::UnitAsleep));
    }
    CHECK_EQ(r.count(kSignalC1m3Join), 6);
    CHECK(r.logged("C1M3: Found all wounded troopers"));
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs1b);
    CHECK_EQ(r.script.state(), 2);
    r.end_dialogue(kC1m3DialogueSs1b);
    CHECK_EQ(r.count(kSignalC1m3Pointer, 0, 1), 1);
    CHECK_EQ(r.host.status_.objective_line, c1m3_text(2));
    // Plasma-Bugs: SS3 bei zwei übrig, SS4 bei einem, dann SS2.
    r.seconds(2.2);
    r.kill(r.plasma[0]);
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs3);
    r.end_dialogue(kC1m3DialogueSs3);
    r.seconds(2.2);
    r.kill(r.plasma[1]);
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs4);
    r.end_dialogue(kC1m3DialogueSs4);
    r.seconds(2.2);
    r.kill(r.plasma[2]);
    CHECK(r.logged("C1M3: All plasma bugs killed"));
    r.tick();
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs2);
    r.end_dialogue(kC1m3DialogueSs2);
    CHECK(r.logged("C1M3: Cleared for retrieval"));
    CHECK_EQ(r.count(kSignalC1m3Timer, -1, 1), 1);
    CHECK_EQ(r.count(kSignalC1m3RZone, 1), 1);
    CHECK_EQ(r.host.music.back(), 7);
    r.tick();
    CHECK_EQ(r.script.state(), 4);
    // Rückholung: Boot kommt, landet; alle steigen ein; Boot fliegt ab; nach 24 s gewonnen.
    r.signal("call_retrieval");
    r.tick();
    CHECK(r.logged("C1M3:   SGF_C1M3_RETRIEVAL_START cleared."));
    CHECK(r.logged("C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL set."));
    CHECK_EQ(r.count(kSignalC1m3Sequence, kC1m3SequenceRetIn), 1);
    r.signal("sequence_end", kC1m3SequenceRetIn);
    r.tick();
    CHECK(r.logged("C1M3: Retrieval boat landed"));
    CHECK_EQ(r.count(kSignalC1m3RZone, 2), 1);
    // Solange einer am Boden ist, fliegt das Boot nicht ab.
    r.signal("unit_retrieved", 0, r.leader);
    r.seconds(1.0);
    CHECK(!r.logged("C1M3: Play retrieval out"));
    r.signal("unit_retrieved", 0, r.soldier);
    for (const UnitId id : r.script.troopers()) r.signal("unit_retrieved", 0, id);
    r.tick();
    CHECK(r.logged("C1M3: Play retrieval out"));
    CHECK_EQ(r.host.music.back(), 8);
    CHECK_EQ(r.count(kSignalC1m3Sequence, kC1m3SequenceRetOut), 1);
    r.seconds(23.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.5);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK(r.logged("C1M3: Mission completed"));
    CHECK_EQ(r.script.state(), 5);
    r.signal("sequence_end", kC1m3SequenceRetOut);
    r.tick();
    CHECK(r.logged("C1M3: Final Retrieval sequence ended."));
    // Reihenfolge der Logmarken.
    CHECK(r.log_index("C1M3: Play SS1A dialogue") < r.log_index("C1M3: Found all wounded troopers"));
    CHECK(r.log_index("C1M3: Found all wounded troopers") < r.log_index("C1M3: Play SS1B dialogue"));
    CHECK(r.log_index("C1M3: Play SS3 dialogue") < r.log_index("C1M3: Play SS4 dialogue"));
    CHECK(r.log_index("C1M3: Play SS4 dialogue") < r.log_index("C1M3: Play SS2 dialogue"));
    CHECK(r.log_index("C1M3: Start retrieval sequence") < r.log_index("C1M3: Retrieval boat landed"));
    CHECK(r.log_index("C1M3: Play victory music") < r.log_index("C1M3: Mission completed"));
}

TEST("mission: C1M3 Uhr der Rückholung läuft ab: Mission failed - time elapsed (Lost)") {
    Run r;
    r.to_cleared();
    CHECK_NEAR(r.script.retrieval_left(), 210.0f - static_cast<float>(kTick), 0.05f);
    r.seconds(209.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(1.5);
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission failed - time elapsed"));
    CHECK(r.logged("C1M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."));
    CHECK(r.logged("C1M3: Mission failed - time elapsed."));
    CHECK_EQ(r.script.state(), 5);
}

TEST("mission: C1M3 Leutnant tot hält den Einsatz an, Ausgang über die Steuerung") {
    Run r;
    r.to_cleared();
    r.seconds(10.0);
    r.kill(r.leader);
    CHECK(r.logged("C1M3: Lieutenant killed."));
    CHECK(r.logged("C1M3: Halt mission"));
    CHECK_EQ(r.script.state(), 5);
    CHECK_EQ(r.count(kSignalC1m3Timer, -1, 0), 1);
    bool stopped = false;
    for (const std::string& l : r.host.lines) stopped |= l.rfind("C1M3: Timer stopped at ", 0) == 0;
    CHECK(stopped);
    // Die Uhr steht: auch nach 210 s keine Niederlage über das Skript (LieutenantDead meldet die Steuerung).
    r.seconds(220.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M3 toter Verwundeter blockiert die Suche (ORIGINAL)") {
    Run r;
    r.tick();
    r.seconds(4.2);
    r.end_dialogue(kC1m3DialogueSs1a);
    r.kill(r.script.troopers()[1]);
    CHECK(r.logged("C1M3: Wounded trooper <Medic> killed"));
    for (size_t i = 0; i < 6; ++i)
        if (i != 1) r.awake(r.script.troopers()[i]);
    CHECK_EQ(r.script.troopers_left(), 1);
    CHECK(!r.logged("C1M3: Found all wounded troopers"));
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M3 0x928 ohne Prüfung (ORIGINAL, Sperre im HUD) und Plasma-Bugs vor den Verwundeten") {
    Run r;
    r.tick();
    // Plasma-Bugs vor dem Fund: kein SS3/SS4 (Zustand 1), aber gezählt.
    for (const UnitId id : r.plasma) r.kill(id);
    CHECK_EQ(r.script.plasma_left(), 0);
    CHECK(r.logged("C1M3: All plasma bugs killed"));
    CHECK(std::find(r.host.dialogues.begin(), r.host.dialogues.end(), kC1m3DialogueSs3) == r.host.dialogues.end());
    // Alle wach: kein SS1B, Zieltext Zeile 0x296, im nächsten Bild SS2.
    for (const UnitId id : r.script.troopers()) r.awake(id);
    CHECK(!r.logged("C1M3: Play SS1B dialogue"));
    CHECK_EQ(r.host.status_.objective_line, c1m3_text(0));
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs2);
    // Rückholung ohne "Cleared": das Skript startet ret_in trotzdem.
    r.signal("call_retrieval");
    r.tick();
    CHECK(r.logged("C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL cleared."));
    CHECK_EQ(r.count(kSignalC1m3Sequence, kC1m3SequenceRetIn), 1);
}

// ---------------------------------------------------------------- Daten

TEST("mission: C1M3 Tabellen und Logmarken gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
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
    const auto lef = [&](uint8_t prefix, float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        return le32(prefix, u);
    };
    constexpr uint32_t kHandler = 0x4b2fe0, kHandlerSize = 2944, kEvents = 0x4b3d30, kEventsSize = 671;
    // Dialoge ab 0x56dec0, je push in fn_4b3d30 bzw. cmp in fn_4b2fe0.
    for (size_t i = 0; i < c1m3_dialogues().size(); ++i) {
        const C1m3Dialogue& d = c1m3_dialogues()[i];
        CHECK_EQ(d.address, 0x56dec0u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
        CHECK(in_code(kEvents, kEventsSize, le32(0x68, d.address)));
        CHECK(in_code(kHandler, kHandlerSize, le32(0, d.address)));
        // Ende: "C1M3: End dialog <Name> (" (Beschreibung in der Klammer nicht im Repo, Entscheidung 13.15).
        const std::string end = exe.cstring(d.end_log);
        const std::string want = "C1M3: End dialog " + std::string(d.name) + " (";
        CHECK_EQ(end.substr(0, want.size()), want);
        CHECK(end.size() > want.size() + 2 && end.substr(end.size() - 2) == ")\n");
    }
    for (const C1m3Sequence& s : c1m3_sequences()) {
        CHECK_EQ(exe.cstring(s.address), std::string(s.path));
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, s.address)));
    }
    // Verwundete.
    for (size_t i = 0; i < c1m3_troopers().size(); ++i) {
        const C1m3Trooper& t = c1m3_troopers()[i];
        const uint32_t p = 0x56dfb0 + static_cast<uint32_t>(i) * 12, d = 0x56dff8 + static_cast<uint32_t>(i) * 12;
        CHECK_EQ(exe.f32(p), t.position.x);
        CHECK_EQ(exe.f32(p + 4), t.position.y);
        CHECK_EQ(exe.f32(p + 8), t.position.z);
        CHECK_EQ(exe.f32(d), t.direction.x);
        CHECK_EQ(exe.f32(d + 4), t.direction.y);
        CHECK_EQ(exe.f32(d + 8), t.direction.z);
        CHECK_EQ(exe.f32(0x56e040 + static_cast<uint32_t>(i) * 4), t.health);
        CHECK_EQ(exe.u32(0x56df94 + static_cast<uint32_t>(i) * 4), t.name_address);
        CHECK_EQ(exe.cstring(t.name_address), std::string(t.name));
        // fn_4b4c50: push face und push type je Fall; Lage und Richtung als push.
        CHECK(in_code(0x4b4c50, 539, {0x6a, static_cast<uint8_t>(t.face)}));
        CHECK(in_code(0x4b4c50, 539, {0x6a, static_cast<uint8_t>(t.type)}));
        CHECK(in_code(0x4b4c50, 539, le32(0x68, p)));
        CHECK(in_code(0x4b4c50, 539, le32(0x68, d)));
    }
    CHECK(in_code(0x4b4c50, 539, le32(0x68, 0x9c)));
    CHECK(in_code(0x4b4c50, 539, le32(0x68, 0xac)));
    // Lagerfeuer und Landung.
    for (size_t i = 0; i < c1m3_fires().size(); ++i) {
        const uint32_t a = 0x56df38 + static_cast<uint32_t>(i) * 16;
        CHECK_EQ(exe.f32(a), c1m3_fires()[i].x);
        CHECK_EQ(exe.f32(a + 4), c1m3_fires()[i].y);
        CHECK_EQ(exe.f32(a + 8), c1m3_fires()[i].z);
    }
    const C1m3Values& v = c1m3_values();
    CHECK_EQ(exe.f32(0x56df38), v.landing_point.x);
    CHECK_EQ(exe.f32(0x56df88), v.landing_direction.x);
    CHECK_EQ(exe.f32(0x56df8c), v.landing_direction.y);
    CHECK_EQ(exe.f32(0x56df90), v.landing_direction.z);
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c3b0), v.ss1a_seconds);
    CHECK_EQ(exe.f32(0x55c844), v.completed_seconds);
    CHECK_EQ(exe.f32(0x55c848), v.timer_min_seconds);
    CHECK_EQ(exe.f32(0x55c4ac), v.rand_scale);
    CHECK_EQ(exe.f32(0x55c3ec), v.effect_period_min);
    CHECK_EQ(exe.f32(0x55c310), v.explosion_height);
    CHECK_EQ(exe.f32(0x55c640), v.far_offset);
    CHECK_EQ(exe.f32(0x55c47c), v.full_turn);
    CHECK_EQ(exe.f32(0x55c52c), v.near_offset);
    CHECK(in_code(kEvents, kEventsSize, lef(0x68, v.retrieval_seconds)));
    CHECK(in_code(kEvents, kEventsSize, {0x6a, static_cast<uint8_t>(v.retrieval_music)}));
    CHECK(in_code(0x4b4f60, 1020, lef(0, v.flare_height)));
    CHECK(in_code(0x4b4490, 1054, lef(0x68, v.fire_light_radius)));
    CHECK(in_code(0x4b4490, 1054, lef(0x68, v.fire_light_range)));
    CHECK(in_code(0x4b4490, 1054, le32(0x68, static_cast<uint32_t>(v.fire_sound))));
    CHECK(in_code(0x4b4200, 100, {0x83, 0x78, 0x1c, static_cast<uint8_t>(v.plasma_type)}) ||
          in_code(0x4b4200, 100, {0x83, 0x79, 0x1c, static_cast<uint8_t>(v.plasma_type)}) ||
          in_code(0x4b4200, 100, {0x83, 0x7e, 0x1c, static_cast<uint8_t>(v.plasma_type)}) ||
          in_code(0x4b4200, 100, {0x83, 0x7f, 0x1c, static_cast<uint8_t>(v.plasma_type)}));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.awake_sound))));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.sound_group))));
    const int level = level_index(level_table(), "C1M3");
    REQUIRE(level >= 0);
    CHECK_EQ(exe.i32(0x596478 + static_cast<uint32_t>(level) * 200 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + static_cast<uint32_t>(level) * 200 + 4)), std::string("C1M3"));
    CHECK_EQ(exe.cstring(0x56e900), std::string(kC1m3TrooperEntry));
    CHECK_EQ(exe.cstring(0x56e440), std::string("%s (%d %s)"));
    // Klasse 10 mit diesem Handler und 0x170 Byte Daten.
    CHECK(in_code(0x4b2f80, 0x53, le32(0, kHandler)));
    CHECK(in_code(0x4b2f80, 0x53, le32(0, 0x170)));
    // Logmarken, die das Skript wörtlich schreibt.
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x56e5e8, "C1M3: Create"},
        {0x56e5f8, "C1M3: Destroy"},
        {0x56e870, "C1M3: Set retrieval zone"},
        {0x56e574, "C1M3: Play battle music"},
        {0x56e784, "C1M3: Create in game units"},
        {0x56e7e0, "C1M3: Find Special Units"},
        {0x56e7fc, "C1M3: Found plasma bug UnitID=%3d"},
        {0x56e820, "C1M3: ERROR - increment C1M3_MAX_PLASMA_BUGS"},
        {0x56e7bc, "C1M3: Found %d wounded troopers"},
        {0x56e7a0, "C1M3: Found %d plasma bugs"},
        {0x56e850, "C1M3: Initialise Event icons"},
        {0x56e608, "C1M3: Begin mission"},
        {0x56e540, "C1M3: Dropship landed"},
        {0x56e508, "C1M3: Landing point (%f,%f,%f) direction (%f %f %f) "},
        {0x56e91c, "C1M3: Begin camp fire scene"},
        {0x56e93c, "C1M3: Smoke created (%12.6f %12.6f %12.6f)"},
        {0x56e8d8, "C1M3: Setting unit position for <%s>"},
        {0x56e558, "C1M3: Dialog timer cleared"},
        {0x56e768, "C1M3: Play SS1A dialogue"},
        {0x56e744, "C1M3: Found all wounded troopers"},
        {0x56e728, "C1M3: Play SS1B dialogue"},
        {0x56e70c, "C1M3: Play SS3 dialogue"},
        {0x56e6f0, "C1M3: Play SS4 dialogue"},
        {0x56e6d4, "C1M3: Play SS2 dialogue"},
        {0x56e6b4, "C1M3: Cleared for retrieval"},
        {0x56e674, "C1M3: Start retrieval sequence"},
        {0x56e694, "C1M3: Retrieval boat landed"},
        {0x56e658, "C1M3: Play retrieval out"},
        {0x56e63c, "C1M3: Play victory music"},
        {0x56e620, "C1M3: Mission completed"},
        {0x56e3e0, "C1M3: Terran awake UnitID=%d"},
        {0x56e4e4, "C1M3: Terran unit killed UnitID=%d"},
        {0x56e4c0, "C1M3: Wounded trooper <%s> killed"},
        {0x56e400, "C1M3: Lieutenant killed."},
        {0x56e41c, "C1M3: Bug hole destroyed wave=%d"},
        {0x56e494, "C1M3: Plasma bug killed ID=%d (%d left)"},
        {0x56e46c, "C1M3: Hide pointer %d for unitID=%d"},
        {0x56e44c, "C1M3: All plasma bugs killed"},
        {0x56e20c, "C1M3: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x56e28c, "C1M3: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
        {0x56e264, "C1M3: Final Retrieval sequence ended."},
        {0x56e250, "C1M3: Flyby ended."},
        {0x56e3b0, "C1M3: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL."},
        {0x56e37c, "C1M3:   SGF_C1M3_RETRIEVAL_START %s."},
        {0x56e350, "C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL %s."},
        {0x56e31c, "C1M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."},
        {0x56e2f4, "C1M3: Mission failed - time elapsed."},
        {0x56e9b4, "C1M3: Halt mission"},
        {0x56e994, "C1M3: Timer stopped at %8.4f"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
    CHECK_EQ(exe.cstring(0x56e3ac), std::string("set"));
    CHECK_EQ(exe.cstring(0x56e3a4), std::string("cleared"));
}

TEST("mission: C1M3 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    for (int n = 0; n <= 3; ++n) CHECK(!loc->line(kC1m3TextBase, n).empty());
    CHECK(!loc->line(kC1m3TextCountSuffix).empty());
    CHECK(!loc->line(kC1m3TextFailed).empty());
}

TEST("mission: C1M3 Rückholzone, drei Plasma-Bugs und Plätze der Sequenz c1m3init") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m3");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    CHECK(mesh.find_by_note(kC1m3RZone) != nav::kNoIndex);
    // Platzierung: genau drei Plasma-Bugs (Typ 0x15, C1M3_MAX_PLASMA_BUGS).
    const LevelEntry* level = level_by_name(level_table(), "C1M3");
    REQUIRE(level != nullptr);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    int plasma = 0;
    for (const PlacementUnit& u : files->placement->units) plasma += u.type == c1m3_values().plasma_type ? 1 : 0;
    CHECK_EQ(plasma, c1m3_values().max_plasma);
    // Sequenzen liegen vor; c1m3init hat Trooper01 bis Trooper18, Fire01 und Fire02.
    for (const C1m3Sequence& s : c1m3_sequences()) CHECK(fs.read_all(s.path).has_value());
    const auto init = fs.read_all(c1m3_sequences()[kC1m3SequenceInit].path);
    REQUIRE(init.has_value());
    const std::string text(init->begin(), init->end());
    for (int i = 1; i <= 18; ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "Name=Trooper%02d", i);
        CHECK(text.find(name) != std::string::npos);
    }
    CHECK(text.find("Name=Trooper19") == std::string::npos);
    CHECK(text.find("Name=Fire01") != std::string::npos);
    CHECK(text.find("Name=Fire02") != std::string::npos);
}
