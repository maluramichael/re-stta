// Tests des Missionsskripts C1M1D (mission/scripts/c1m1d.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Dialogende, Auswahl
// der Soldaten, Formations- und Truppknöpfe des HUD als GameEvent HudState, Landung, Ende einer Sequenz, Bewegung,
// Zeit). Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Reid in der
// Platzierung von c1m1d. Paket w7-skripte-training, umgestellt auf die gemeinsamen Ereignisse in w8-training.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/c1m1d.h"
#include "mission/scripts/scripts.h"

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
using game::units::OrderKind;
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
    UnitId spawn(const SpawnRequest&) override { return kNoUnit; }
    bool remove(UnitId id) override { return units_.remove(id); }
    std::optional<vec3> node_position(std::string_view) const override { return std::nullopt; }
    void show_objective(int line) override { objective_lines.push_back(line); }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names.emplace_back(name);
        last_def = def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int, std::optional<vec3>) override {}
    void camera_move(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, float seconds) override {
        cameras.push_back({target_from, eye_from, target_to, eye_to, seconds});
    }
    void camera_release() override { ++releases; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }

    struct Camera {
        vec3 target_from, eye_from, target_to, eye_to;
        float seconds;
    };
    LevelEntry level_{8, "C1M1D"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<Camera> cameras;
    int releases = 0;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

// Zwölf Soldaten auf den Plätzen 0 bis 11, Raketenwerfer auf den Plätzen 2 und 9, Major Reid.
struct Run {
    FakeHost host;
    C1m1dScript script;
    std::vector<UnitId> slots;
    UnitId reid = kNoUnit;
    uint64_t tick_no = 0;

    Run() {
        for (int s = 0; s < 12; ++s) {
            Unit u;
            u.side = Side::Human;
            u.type = 92;
            u.platoon_slot = s;
            u.flags = game::units::UnitStrikeTeam | (s == 0 ? game::units::UnitLeader : 0u);
            u.radius = 0.5f;
            u.weapons[0].type = s == 2 ? 0xaa : s == 9 ? 0xab : 190;
            u.place({100.0f + static_cast<float>(s), 100.0f, 10.0f}, 0);
            slots.push_back(host.units_.add(u));
        }
        Unit r;
        r.side = Side::Human;
        r.type = 122;
        r.label = "Reid";
        r.flags = game::units::UnitSelected;
        r.place({290.0f, 160.0f, 10.0f}, 0);
        reid = host.units_.add(r);
        script.create(host);
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kTick);
        }
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0))); }
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.b = 200 + number;
        e.text = "C1M1D_Dialogue_SS" + std::to_string(number);
        host.events_.push(e);
        step();
    }
    // Auswahl wie das HUD (Klick auf Soldaten bzw. Trupp): genau die genannten Plätze.
    void select_slots(const std::vector<int>& want) {
        host.units_.clear_selection();
        for (const int s : want) host.units_.select(slots[static_cast<size_t>(s)]);
        step();
    }
    void select_squad(int squad) {
        std::vector<int> want;
        for (int s = (squad - 1) * 6; s < squad * 6; ++s) want.push_back(s);
        select_slots(want);
    }
    // Knopf form_n bzw. Alt+n am HUD: GameEvent HudState mit der Maske wie HUD +0x3060 (ein Ereignis je Druck).
    void hud(uint32_t mask) {
        GameEvent e;
        e.kind = EventKind::HudState;
        e.a = static_cast<int32_t>(mask);
        host.events_.push(e);
        step();
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int last_dialogue() const { return host.dialogues.empty() ? 0 : host.dialogues.back(); }
    // Anweisung abwarten (2 s nach dem Ende des Lobs) und ihr Ende melden.
    void instruction(int number) {
        seconds(2.2);
        CHECK_EQ(last_dialogue(), number);
        finish_dialogue(number);
    }
};

}  // namespace

TEST("mission: C1M1D Create findet Reid, Begin stellt die Trupps auf und wählt sie") {
    Run r;
    CHECK_EQ(r.host.lines.at(0), std::string("C1M1D: Create"));
    CHECK_EQ(r.count("C1M1D: Play battle music"), 1);
    CHECK_EQ(r.count("C1M1D: Special unit Reid"), 1);
    CHECK_EQ(r.script.reid(), r.reid);
    CHECK(!r.host.units_.find(r.reid)->selected());
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], 10);
    r.step();
    CHECK_EQ(r.count("C1M1D: Begin mission"), 1);
    CHECK_EQ(r.count("C1M1D: Deploy squad"), 1);
    CHECK_EQ(r.count("C1M1D: Deploying squad 1 trooper (  1)"), 1);
    CHECK_EQ(r.count("C1M1D: Deploying squad 2 trooper ( 12)"), 1);
    CHECK_EQ(r.count("C1M1D: Enable Major Reid"), 1);
    // Befehle Move mit Blick (0, -1, 0): Trupp 1 ab (305, 220), nach dem ersten y + 2,25 r, je Soldat x - 1,75 r.
    const Unit* s0 = r.host.units_.find(r.slots[0]);
    const Unit* s1 = r.host.units_.find(r.slots[1]);
    const Unit* s6 = r.host.units_.find(r.slots[6]);
    CHECK(s0->order.kind == OrderKind::Move);
    CHECK_NEAR(s0->order.point.x, 305.0f, 1e-4f);
    CHECK_NEAR(s0->order.point.y, 220.0f, 1e-4f);
    CHECK_NEAR(s1->order.point.x, 305.0f - 0.875f, 1e-4f);
    CHECK_NEAR(s1->order.point.y, 221.125f, 1e-4f);
    CHECK_NEAR(s0->order.facing.y, -1.0f, 1e-6f);
    CHECK_NEAR(s6->order.point.x, 290.0f, 1e-4f);
    CHECK_EQ(r.host.units_.selected().size(), static_cast<size_t>(12));
    // Sonderfiguren: Platz 6, dann die Raketenwerfer der Plätze 2 und 9.
    CHECK_EQ(r.script.specials()[0], r.slots[6]);
    CHECK_EQ(r.script.specials()[1], r.slots[2]);
    CHECK_EQ(r.script.specials()[2], r.slots[9]);
    // Feste Kamera über 0x57c0f8, Zustand 1, Zieltext 0x283 + 1 + 1.
    REQUIRE(r.host.cameras.size() == 1u);
    CHECK_NEAR(r.host.cameras[0].eye_from.y, 260.0f, 1e-4f);
    CHECK_NEAR(r.host.cameras[0].seconds, 1.0f, 1e-6f);
    CHECK(r.host.cameras[0].target_from.z < 20.5f);  // blickt nach unten
    CHECK_EQ(r.script.state(), 1);
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.back(), 0x285);
    // Fabrik.
    const auto s = make_c1m1d();
    REQUIRE(s != nullptr);
    CHECK(s->name() == std::string_view("C1M1D"));
}

TEST("mission: C1M1D Ablauf aller Übungen bis Mission completed (Won)") {
    Run r;
    r.step();
    r.seconds(1.1);
    CHECK_EQ(r.last_dialogue(), 1);
    CHECK_EQ(r.count("C1M1D: Play SS1 dialogue"), 1);
    r.finish_dialogue(1);
    CHECK_EQ(r.count("C1M1D: End dialog C1M1D_Dialogue_SS1 ()"), 1);
    CHECK_EQ(r.host.releases, 1);
    CHECK_EQ(r.script.state(), 2);
    // Übung 2: Trupp 1 wählen.
    r.instruction(2);
    CHECK_EQ(r.host.objective_lines.back(), 0x283 + 1 + 2);
    CHECK_EQ(r.count("C1M1D: End dialog C1M1D_Dialogue_SS2 (...)"), 1);
    r.select_squad(1);
    r.step();
    CHECK_EQ(r.last_dialogue(), 3);
    r.finish_dialogue(3);
    CHECK_EQ(r.script.state(), 3);
    // Übung 3: Trupp 1 in Spearhead (form_4, Bit 8).
    r.instruction(4);
    r.hud(0x8);
    r.step();
    CHECK_EQ(r.last_dialogue(), 5);
    r.finish_dialogue(5);
    CHECK_EQ(r.script.state(), 4);
    // Übung 4: Trupp 2 wählen.
    r.instruction(6);
    r.select_squad(2);
    r.step();
    CHECK_EQ(r.last_dialogue(), 3);
    r.finish_dialogue(3);
    CHECK_EQ(r.script.state(), 5);
    // Übung 5: Trupp 2 in ArrowHead (form_1, Bit 1).
    r.instruction(7);
    r.hud(0x1);
    r.step();
    CHECK_EQ(r.last_dialogue(), 8);
    r.finish_dialogue(8);
    CHECK_EQ(r.script.state(), 6);
    // Übung 6: Trupp 1 ArrowHead, Trupp 2 Spearhead.
    r.instruction(9);
    r.select_squad(1);
    r.hud(0x1);
    CHECK_EQ(r.count("C1M1D: Squad1 set"), 1);
    r.select_squad(2);
    r.hud(0x8);
    CHECK_EQ(r.count("C1M1D: Squad2 set"), 1);
    r.step();
    CHECK_EQ(r.last_dialogue(), 10);
    r.finish_dialogue(10);
    CHECK_EQ(r.script.state(), 8);
    // Übung 8: die drei Sonderfiguren ins Zielfeld (270..310, 180..200).
    r.instruction(11);
    for (const UnitId id : r.script.specials()) r.host.units_.find(id)->position = {290.0f, 190.0f, 10.0f};
    r.step(2);
    CHECK_EQ(r.last_dialogue(), 3);
    r.finish_dialogue(3);
    CHECK_EQ(r.script.state(), 9);
    // Übung 9: genau die drei wählen und als Trupp 7 speichern (Alt+7, Bit 0x4000).
    r.instruction(12);
    r.select_slots({6, 2, 9});
    r.hud(0x4000);
    r.step();
    CHECK_EQ(r.last_dialogue(), 5);
    r.finish_dialogue(5);
    CHECK_EQ(r.script.state(), 10);
    // Übung 10: Trupp 7 in ExtendedLine (form_3, Bit 4).
    r.instruction(13);
    r.hud(0x4);
    r.step();
    CHECK_EQ(r.last_dialogue(), 14);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.finish_dialogue(14);
    CHECK_EQ(r.count("C1M1D: Mission completed"), 1);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.state(), 11);
    CHECK_EQ(r.script.fail_count(), 0);
    CHECK(r.script.debug_state().find("c1m1d_zustand: 11") != std::string::npos);
}

TEST("mission: C1M1D drei Fehlversuche: SS15, SS16, SS17, dann Halt mission und Niederlage (Lost)") {
    Run r;
    r.step();
    r.seconds(1.1);
    r.finish_dialogue(1);
    r.instruction(2);
    // Alle zwölf bleiben gewählt: Trupp 1 ist nicht "genau gewählt", nach 12 s Fehlversuch.
    r.seconds(11.9);
    CHECK_EQ(r.script.fail_count(), 0);
    r.seconds(0.2);
    CHECK_EQ(r.script.fail_count(), 1);
    CHECK_EQ(r.last_dialogue(), 15);
    CHECK_EQ(r.count("C1M1D: Play SS15 dialogue"), 1);
    r.finish_dialogue(15);
    // Die Anweisung kommt nach 2 s erneut.
    r.instruction(2);
    r.seconds(12.1);
    CHECK_EQ(r.last_dialogue(), 16);
    r.finish_dialogue(16);
    r.instruction(2);
    r.seconds(12.1);
    CHECK_EQ(r.last_dialogue(), 17);
    CHECK_EQ(r.script.fail_count(), 3);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.finish_dialogue(17);
    CHECK_EQ(r.count("C1M1D: End dialog C1M1D_Dialogue_SS17 (...)"), 1);
    CHECK_EQ(r.count("C1M1D: Halt mission"), 1);
    CHECK_EQ(r.script.state(), 11);
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission failed"));
}

TEST("mission: C1M1D Formation ohne gewählten Trupp zählt nicht, HUD-Bits gelten bis zur nächsten Anweisung") {
    Run r;
    r.step();
    r.seconds(1.1);
    r.finish_dialogue(1);
    r.instruction(2);
    r.select_squad(1);
    r.step();
    r.finish_dialogue(3);
    r.instruction(4);
    // Spearhead gedrückt, aber Trupp 2 gewählt: Bedingung bleibt aus, Bits werden gelöscht.
    r.select_squad(2);
    r.hud(0x8);
    r.step(2);
    CHECK_EQ(r.last_dialogue(), 4);
    CHECK_EQ(r.script.hud_bits(), 0u);
    // Erst Trupp 1, dann Spearhead: Lob.
    r.select_squad(1);
    r.hud(0x8);
    r.step();
    CHECK_EQ(r.last_dialogue(), 5);
}

TEST(
    "mission: C1M1D Landung (DropshipLanded) und Ende einer Sequenz schreiben nur Logzeilen, alte Marke c1m1d_hud "
    "wirkt nicht mehr") {
    Run r;
    // Tabellenlandung (13.20) und ein zweites Schiff: nur die erste Landung zählt (13.27 c).
    GameEvent land;
    land.kind = EventKind::DropshipLanded;
    land.pos = {300.0f, 220.0f, 10.0f};
    r.host.events_.push(land);
    r.host.events_.push(land);
    r.step();
    CHECK_EQ(r.count("C1M1D: Dropship landed"), 1);
    GameEvent end;
    end.kind = EventKind::SequenceEnded;
    end.a = 2;
    r.host.events_.push(end);
    r.step();
    CHECK_EQ(r.count("C1M1D: Scripted Sequence Dying (pSSTask=00000002) (pSSDef=00000000)"), 1);
    CHECK(r.script.debug_state().find("c1m1d_gelandet: ja") != std::string::npos);
    // Die Marke aus Welle 7 setzt keine HUD-Bits mehr.
    GameEvent old;
    old.kind = EventKind::ScriptSignal;
    old.text = "c1m1d_hud";
    old.a = 0x8;
    r.host.events_.push(old);
    r.step();
    CHECK_EQ(r.script.hud_bits() & 0x8u, 0u);
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M1D HudState mit derselben Maske nach einer neuen Anweisung zählt erneut (Übung 6 nach Übung 5)") {
    // Übung 5 verlangt ArrowHead für Trupp 2, Übung 6 ArrowHead für Trupp 1: zweimal dieselbe Maske 0x1 hintereinander.
    Run r;
    r.step();
    r.seconds(1.1);
    r.finish_dialogue(1);
    r.instruction(2);
    r.select_squad(1);
    r.step();
    r.finish_dialogue(3);
    r.instruction(4);
    r.hud(0x8);
    r.step();
    r.finish_dialogue(5);
    r.instruction(6);
    r.select_squad(2);
    r.step();
    r.finish_dialogue(3);
    r.instruction(7);
    r.hud(0x1);
    r.step();
    r.finish_dialogue(8);
    CHECK_EQ(r.script.state(), 6);
    r.instruction(9);
    CHECK_EQ(r.script.hud_bits(), 0u);  // Anweisung SS9 hat die Bits genommen (owner_flags3060_take_4ae310)
    r.select_squad(1);
    r.hud(0x1);
    CHECK_EQ(r.count("C1M1D: Squad1 set"), 1);
}

TEST("mission: C1M1D Resurrect (0x939) wiederholt die angehaltene Übung") {
    Run r;
    r.step();
    r.seconds(1.1);
    r.finish_dialogue(1);
    r.instruction(2);
    for (int i = 0; i < 3; ++i) {
        r.seconds(12.1);
        r.finish_dialogue(r.last_dialogue());
        if (i < 2) r.instruction(2);
    }
    CHECK_EQ(r.script.state(), 11);
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(kSignalC1m1dMessage);
    e.a = 0x939;
    r.host.events_.push(e);
    r.step();
    CHECK_EQ(r.count("C1M1D: Resurrect."), 1);
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.script.fail_count(), 0);
}

TEST("mission: C1M1D Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto dialogues = c1m1d_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m1dDialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m1dDialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i) + 1);
        CHECK_EQ(d.address, 0x57bf10u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
    }
    const struct {
        uint32_t address;
        const char* text;
    } marks[] = {
        {0x57c6f4, "C1M1D: Create"},
        {0x57c704, "C1M1D: Destroy"},
        {0x57c6d8, "C1M1D: Play battle music"},
        {0x57c96c, "C1M1D: Create in game units"},
        {0x57c98c, "C1M1D: Find Special Units"},
        {0x57c9a8, "C1M1D: Special unit Reid"},
        {0x57c9c4, "C1M1D: Initialise Event icons"},
        {0x57c75c, "C1M1D: Begin mission"},
        {0x57ca34, "C1M1D: Deploy squad"},
        {0x57ca0c, "C1M1D: Deploying squad 1 trooper (%3d)"},
        {0x57c9e4, "C1M1D: Deploying squad 2 trooper (%3d)"},
        {0x57ca4c, "C1M1D: Enable Major Reid"},
        {0x57ca68, "C1M1D: Halt mission"},
        {0x57c714, "C1M1D: Dialog timer cleared"},
        {0x57c748, "C1M1D: Squad1 set"},
        {0x57c734, "C1M1D: Squad2 set"},
        {0x57c7ac, "C1M1D: Mission completed"},
        {0x57c684, "C1M1D: Resurrect."},
        {0x57c698, "C1M1D: Terran unit killed UnitID=%d"},
        {0x57c644, "C1M1D: Terran awake UnitID=%d"},
        {0x57c664, "C1M1D: Camera Control End (%d)"},
        {0x57c6c0, "C1M1D: Dropship landed"},
        {0x57c604, "C1M1D: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
        {0x57c5c0, "C1M1D: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x57c594, "C1M1D: End dialog C1M1D_Dialogue_SS1 ()"},
    };
    for (const auto& m : marks) CHECK_EQ(exe.cstring(m.address), std::string(m.text) + "\n");
    // "Play SSn dialogue" je Dialog (0x57c950 SS1 ... 0x57c790 SS17, nicht in Reihenfolge).
    const uint32_t play[17] = {0x57c950, 0x57c934, 0x57c918, 0x57c8fc, 0x57c8e0, 0x57c8a8, 0x57c8c4, 0x57c88c, 0x57c870,
                               0x57c854, 0x57c81c, 0x57c838, 0x57c800, 0x57c7e4, 0x57c7c8, 0x57c774, 0x57c790};
    for (int n = 1; n <= 17; ++n) {
        char want[48];
        std::snprintf(want, sizeof want, "C1M1D: Play SS%d dialogue\n", n);
        CHECK_EQ(exe.cstring(play[n - 1]), std::string(want));
    }
    // "End dialog" SS2 bis SS17: bis zur Klammer gleich (Auszug nicht im Repo, Entscheidung 13.15).
    const uint32_t end[16] = {0x57c554, 0x57c524, 0x57c4cc, 0x57c49c, 0x57c454, 0x57c3f4, 0x57c3c0, 0x57c350,
                              0x57c31c, 0x57c2d4, 0x57c284, 0x57c228, 0x57c1e4, 0x57c1b4, 0x57c180, 0x57c148};
    for (int n = 2; n <= 17; ++n) {
        char want[64];
        std::snprintf(want, sizeof want, "C1M1D: End dialog C1M1D_Dialogue_SS%d (", n);
        const std::string got = exe.cstring(end[n - 2]);
        CHECK_EQ(got.substr(0, std::strlen(want)), std::string(want));
    }
    const C1m1dValues& v = c1m1d_values();
    CHECK_EQ(exe.f32(0x55c30c), v.first_dialog_seconds);
    CHECK_EQ(exe.f32(0x55c358), v.instruction_seconds);
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c3f0), v.exam_seconds);
    CHECK_EQ(exe.f32(0x55c3bc), v.rect_exam_seconds);
    CHECK_EQ(exe.f32(0x55c410), v.spacing_x);
    CHECK_EQ(exe.f32(0x55c6e8), v.spacing_y);
    const auto vec_at = [&](uint32_t a, vec3 p) {
        CHECK_EQ(exe.f32(a), p.x);
        CHECK_EQ(exe.f32(a + 4), p.y);
        CHECK_EQ(exe.f32(a + 8), p.z);
    };
    vec_at(0x57c0a8, v.squad1_start);
    vec_at(0x57c0b8, v.squad2_start);
    vec_at(0x57c0c8, v.rect_min);
    vec_at(0x57c0e0, v.rect_max);
    vec_at(0x57c0f8, v.camera_eye);
    CHECK_EQ(exe.f32(0x57c108), v.camera_rotation.x);
    CHECK_EQ(exe.f32(0x57c10c), v.camera_rotation.y);
    CHECK_EQ(exe.f32(0x57c110), v.camera_rotation.z);
    CHECK_EQ(exe.f32(0x57c114), v.camera_rotation.w);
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
    uint32_t one;
    std::memcpy(&one, &v.camera_seconds, 4);
    CHECK(in_code(0x4ebe00, 113, le32(0x68, one)));                                      // push 0x3f800000
    CHECK(in_code(0x4ebe00, 113, le32(0x68, static_cast<uint32_t>(v.objective_base))));  // push 0x283
    CHECK(in_code(0x4ec690, 435, le32(0, 0xbf800000u)));                                 // Blick y = -1
    CHECK(in_code(0x4ec690, 435, {0x83, 0xff, static_cast<uint8_t>(v.squad_size)}));     // cmp edi, 6
    CHECK(in_code(0x4ec460, 229, le32(0x3d, static_cast<uint32_t>(v.missile_first))));   // cmp eax, 0xaa
    CHECK(in_code(0x4ec460, 229, le32(0x3d, static_cast<uint32_t>(v.missile_last))));    // cmp eax, 0xad
    CHECK(in_code(0x4eb210, 1676, le32(0x68, v.sound_group)));                           // push 0x20000000
    // HUD-Bits an owner_flags3060_test_4ae2e0 (push imm8 bzw. imm32) in c1m1d_update_4eb8a0.
    for (const uint32_t m : {v.hud_arrowhead, v.hud_spearhead, v.hud_extended_line})
        CHECK(in_code(0x4eb8a0, 1325, {0x6a, static_cast<uint8_t>(m)}) ||
              in_code(0x4eb8a0, 1325, {0xb8, static_cast<uint8_t>(m), 0, 0, 0}));
    CHECK(in_code(0x4eb8a0, 1325, le32(0xb8, v.hud_group7)) || in_code(0x4eb8a0, 1325, le32(0x68, v.hud_group7)));
    // Leveltabelle: Klasse 8, Musik +0x74 = 10.
    const uint32_t entry = 0x596478 + 1 * 200;
    CHECK_EQ(exe.cstring(exe.u32(entry + 4)), std::string("C1M1D"));
    CHECK_EQ(exe.i32(entry), 8);
    CHECK_EQ(exe.i32(entry + 0x74), 10);
    // Formationsvorlagen 0x56bd38: Bit 1 ArrowHead, 4 ExtendedLine, 8 Spearhead.
    CHECK_EQ(exe.cstring(exe.u32(0x56bd38 + 0)), std::string("TPL_ArrowHead"));
    CHECK_EQ(exe.cstring(exe.u32(0x56bd38 + 8)), std::string("TPL_ExtendedLine"));
    CHECK_EQ(exe.cstring(exe.u32(0x56bd38 + 12)), std::string("TPL_Spearhead"));
    CHECK_EQ(exe.cstring(0x56c8b0), std::string("Group %d stored\n"));
}

TEST("mission: C1M1D Zieltexte in der Locale, Reid in der Platzierung von c1m1d") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    for (int n = 1; n <= 10; ++n) CHECK(!loc->line(c1m1d_values().objective_base, n).empty());
    const LevelEntry* level = level_by_name(level_table(), "C1M1D");
    REQUIRE(level != nullptr);
    CHECK_EQ(level->script_class, 8);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    int reid = 0;
    for (const PlacementUnit& u : files->placement->units) {
        if (u.data_file < 0) continue;
        const auto& label = files->data_files[static_cast<size_t>(u.data_file)].unit.label;
        if (label && files::iequals(*label, kC1m1aReidLabel)) ++reid;
    }
    CHECK_EQ(reid, 1);
}
