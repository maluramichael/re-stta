// Tests des Missionsskripts C1M2 (mission/scripts/c1m2.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Landung, Ende der
// Skriptsequenzen, Knoten, Tod von Wanzenlöchern und Soldaten, Spezialbefehl "call retrieval", Zeit).
// Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knoten im Wegnetz
// von c1m2, Sequenzen der Installation, Kartenobjekte in der Karte von c1m2. Paket w7-skripte-c1m2.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/bughole_file.h"
#include "mission/scripts/c1m2.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"
#include "world/world.h"

#include <algorithm>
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

// Attrappe der Missionssteuerung.
class C1m2Host final : public ScriptHost {
public:
    game::units::UnitList& units() override { return units_; }
    game::EventQueue& events() override { return events_; }
    MsvcRand& rng() override { return rng_; }
    const LevelEntry& level() const override { return level_; }
    MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return nullptr; }
    world::World* world() override { return world_; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.label = req.label;
        u.flags = req.flags;
        u.kind = game::units::UnitKind::Soldier;
        u.health = 1.0f;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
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
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    void camera_move(vec3, vec3, vec3, vec3, float) override {}
    void camera_release() override {}
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
        finish_tick = events_.tick();
    }

    LevelEntry level_{9, "C1M2"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    world::World* world_ = nullptr;
    std::map<std::string, vec3> nodes;
    std::vector<SpawnRequest> spawns;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
    uint64_t finish_tick = 0;
};

// Einsatz wie im Spiel: Strike-Team (Leutnant und ein Soldat), fünf Wanzenlöcher (Typ 0x22, wie die fünf Typ-9-Knoten
// mit Bit 24 in c1m2), ein Bug, Knoten aus dem Wegnetz von c1m2.
struct Run {
    C1m2Host host;
    C1m2Script script;
    UnitId leader = kNoUnit;
    UnitId soldier = kNoUnit;
    UnitId bug = kNoUnit;
    std::vector<UnitId> holes;
    uint64_t cursor = 0;  // Leser des Tests (Marken des Skripts)
    std::vector<GameEvent> seen;

    Run() {
        host.nodes = {{"SS2B", {679.38147f, 769.428711f, 24.333332f}},
                      {"SS2C", {438.820953f, 108.253738f, 13.470377f}},
                      {"RZone", {607.846069f, 133.584076f, 11.69231f}}};
        Unit l;
        l.side = Side::Human;
        l.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
        l.place({600.0f, 140.0f, 11.0f}, 0);
        leader = host.units_.add(l);
        Unit s = l;
        s.flags = game::units::UnitStrikeTeam;
        soldier = host.units_.add(s);
        for (int i = 0; i < 5; ++i) {
            Unit h;
            h.side = Side::Computer;
            h.kind = game::units::UnitKind::Structure;
            h.type = 0x22;
            h.place({100.0f * static_cast<float>(i), 50.0f, 10.0f}, 0);
            holes.push_back(host.units_.add(h));
        }
        Unit b;
        b.side = Side::Computer;
        b.kind = game::units::UnitKind::Bug;
        b.type = 0x10;
        bug = host.units_.add(b);
        script.create(host);
        cursor = 0;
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
    void node(std::string_view note, UnitId unit) { signal(std::string(kSignalNodePrefix) + std::string(note), 0, unit); }
    void kill(UnitId id) {
        Unit* u = host.units_.find(id);
        u->flags |= game::units::UnitDead;
        u->health = 0.0f;
        host.events_.push(EventKind::UnitKilled, id, soldier, static_cast<int32_t>(u->type));
    }
    int count(std::string_view mark, int a = -1) const {
        int n = 0;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == mark && (a < 0 || e.a == a)) ++n;
        return n;
    }
    bool logged(std::string_view line) const {
        return std::find(host.lines.begin(), host.lines.end(), std::string(line)) != host.lines.end();
    }
};

}  // namespace

TEST("mission: C1M2 Fabrik liefert das Skript") {
    auto s = make_c1m2();
    REQUIRE(s != nullptr);
    CHECK_EQ(std::string(s->name()), std::string("C1M2"));
}

TEST("mission: C1M2 Create zählt die Wanzenlöcher, legt die Soldaten an und startet DropShip") {
    Run r;
    CHECK_EQ(r.script.bugholes_left(), 5);
    CHECK_EQ(r.script.state(), 0);
    CHECK(r.script.sequence_busy());
    // Je drei Soldaten Typ 0x7a an SS2B und SS2C mit Versatz (0, 0), (2.5, 0), (2.5, 2.5), Blick (0, 1, 0).
    REQUIRE(r.host.spawns.size() == 6u);
    const vec3 b = r.host.nodes["SS2B"];
    const float dx[3] = {0.0f, 2.5f, 2.5f}, dy[3] = {0.0f, 0.0f, 2.5f};
    for (int i = 0; i < 3; ++i) {
        const SpawnRequest& q = r.host.spawns[static_cast<size_t>(i)];
        CHECK_EQ(q.type, static_cast<game::units::TypeId>(0x7a));
        CHECK_EQ(q.label, std::string("Trooper"));
        CHECK(q.side == Side::Human);
        CHECK_NEAR(q.position.x, b.x + dx[i], 1e-4f);
        CHECK_NEAR(q.position.y, b.y + dy[i], 1e-4f);
        CHECK_NEAR(q.yaw, 1.5707964f, 1e-6f);
        const Unit* u = r.host.units_.find(r.script.group_a()[static_cast<size_t>(i)]);
        REQUIRE(u != nullptr);
        CHECK_NEAR(u->health, 0.5f, 1e-6f);  // * 0x55c800
    }
    CHECK_NEAR(r.host.spawns[3].position.x, r.host.nodes["SS2C"].x, 1e-4f);
    // Marken: zwei Kartenobjekte verbergen (ohne Welt), Sequenz DropShip.
    CHECK_EQ(r.count(kSignalC1m2Instance, 0), 1);
    CHECK_EQ(r.count(kSignalC1m2Instance, 1), 1);
    CHECK_EQ(r.count(kSignalC1m2Sequence, kC1m2SequenceDropship), 1);
    // Zufall: eine Zahl für die Explosionen, je Soldat eine (rand() % 3): sieben Aufrufe.
    MsvcRand ref(1);
    for (int i = 0; i < 7; ++i) ref.next();
    CHECK_EQ(r.host.rng_.state(), ref.state());
    // C1M2 schreibt bei Create keine Logzeile.
    CHECK(r.host.lines.empty());
}

TEST("mission: C1M2 Ablauf von der Landung bis zum Sieg (Won)") {
    Run r;
    const C1m2Values& v = c1m2_values();
    // Landung (0x915): Zustand 1, im nächsten Bild Musik 0xb und Zustand 4.
    r.signal(kSignalDropshipLanded);
    r.tick();
    CHECK_EQ(r.script.state(), 4);
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], v.battle_music);
    // Sequenz DropShip zu Ende (0xc13): Dialog 0, Zieltext 0x292 (mit Zahl 5), Ton 0x323.
    r.signal(kSignalSequenceEnd, kC1m2SequenceDropship);
    r.tick();
    CHECK(!r.script.sequence_busy());
    REQUIRE(r.host.dialogues.size() == 1u);
    CHECK_EQ(r.host.dialogues[0], kC1m2DialogueDropship);
    CHECK_EQ(r.host.dialogue_names[0], std::string("C1M2_Dialogue_DropShip"));
    CHECK_EQ(r.host.last_def.speech, 0x78);
    CHECK_EQ(r.host.status_.objective_line, kC1m2TextCountHead);
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.dropship_sound) != r.host.effects.end());
    // Ein Bug am Knoten SS2 löst nichts aus (Flag 0x10000 nur beim Strike-Team).
    r.node("SS2", r.bug);
    r.tick();
    CHECK(!r.logged("Unit entering SS2!"));
    // Strike-Team an SS2: Zustand 2, Löcher mit id 3 alarmiert; nach 10 s geht der erste Soldat der Gruppe A los.
    r.node("SS2", r.soldier);
    r.tick();
    CHECK(r.logged("Unit entering SS2!"));
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.count(kSignalC1m2BugholeMode, 3), 1);
    r.seconds(10.2);
    CHECK_EQ(r.script.state(), 4);
    const Unit* t = r.host.units_.find(r.script.group_a()[0]);
    REQUIRE(t != nullptr);
    CHECK(t->order.kind == game::units::OrderKind::Move);
    CHECK_NEAR(t->order.point.x, t->position.x - 0.5f, 1e-4f);
    CHECK(r.host.units_.find(r.script.group_a()[1])->order.kind == game::units::OrderKind::None);
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.trooper_sound) != r.host.effects.end());
    // SS4: Dialog 1; SS3 startet die Sequenz ss2B.
    r.node("SS4", r.leader);
    r.node("SS3", r.leader);
    r.tick();
    CHECK_EQ(r.host.dialogues.back(), kC1m2DialogueSs4);
    CHECK(r.logged("Unit entering SS3!"));
    CHECK_EQ(r.count(kSignalC1m2Sequence, kC1m2SequenceSs2b), 1);
    r.signal(kSignalSequenceEnd, kC1m2SequenceSs2b);
    r.tick();
    // Fünf Löcher zerstören; ein doppelt gemeldeter Tod zählt nur einmal.
    std::vector<int> texts;
    for (size_t i = 0; i < r.holes.size(); ++i) {
        r.kill(r.holes[i]);
        if (i == 0) r.host.events_.push(EventKind::UnitKilled, r.holes[0], kNoUnit, 0x22);
        r.tick();
        texts.push_back(r.host.status_.objective_line);
    }
    const std::vector<int> want = {kC1m2TextCountHead, kC1m2TextCountHead, kC1m2TextCountHead, kC1m2TextOneLeft,
                                   kC1m2TextCleared};
    CHECK(texts == want);
    CHECK_EQ(r.script.bugholes_left(), 0);
    CHECK(r.script.bugholes_cleared());
    CHECK(r.logged("Unit entering SS6"));
    CHECK_EQ(r.host.dialogues.back(), kC1m2DialogueBugholes);
    CHECK_EQ(r.count(kSignalC1m2RZone), 1);
    // Vor dem Zieltext 0x290 kam 0x294 (Rückholung).
    REQUIRE(r.host.objective_lines.size() >= 2u);
    CHECK_EQ(r.host.objective_lines[r.host.objective_lines.size() - 2], kC1m2TextRetrieval);
    CHECK(r.host.outcome == MissionOutcome::Running);
    // Leutnant ruft die Rückholung (0x928): Sequenz ret-in; ihr Ende: Dialog 3, Zustand 5, nach 12 s Sieg.
    r.signal(kSignalCallRetrieval);
    r.tick();
    CHECK_EQ(r.count(kSignalC1m2Sequence, kC1m2SequenceRetIn), 1);
    r.signal(kSignalSequenceEnd, kC1m2SequenceRetIn);
    r.tick();
    CHECK_EQ(r.script.state(), 5);
    CHECK_EQ(r.host.dialogues.back(), kC1m2DialogueRetrieval);
    CHECK_EQ(r.count(kSignalC1m2Instance, 1), 2);  // c1m2DamRet2 wieder gezeigt (b = 0)
    const uint64_t start = r.host.events_.tick();
    r.seconds(11.9);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.5);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    // 12 s = 360 Ticks zu 1/30 s nach dem Ende der Sequenz (Zeit läuft im Bild des Endes schon mit).
    CHECK(r.host.finish_tick - start >= 359u && r.host.finish_tick - start <= 362u);
    // Wörtliche Logzeilen des Originals in dieser Reihenfolge, sonst keine.
    const std::vector<std::string> logs = {"Unit entering SS2!", "Unit entering SS3!", "Unit entering SS6"};
    CHECK(r.host.lines == logs);
    CHECK(r.script.debug_state().find("c1m2_zustand: 5") != std::string::npos);
}

TEST("mission: C1M2 0x928 wirkt ohne Prüfung der Löcher (ORIGINAL, Sperre im HUD)") {
    // Das Skript startet ret-in auf jedes 0x928 hin; die Sperre ist der HUD-Schalter 0x100 (+0x28), den MISSCONT erst
    // bei aktiver Zone (Marke c1m2_rzone) und Leutnant nahe RZone löscht. Ohne Sperre ein Sieg ohne zerstörte Löcher.
    Run r;
    r.signal(kSignalCallRetrieval);
    r.tick();
    r.signal(kSignalSequenceEnd, kC1m2SequenceRetIn);
    r.seconds(12.5);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.count(kSignalC1m2RZone), 0);
    CHECK_EQ(r.script.bugholes_left(), 5);
}

TEST("mission: C1M2 hat keinen eigenen Zweig für die Niederlage") {
    // Tod des Strike-Teams und des Leutnants beendet den Einsatz in der Steuerung (UnitLeader -> LieutenantDead),
    // nicht im Skript; das Skript merkt sich nur die Zeit (0x919).
    Run r;
    r.signal(kSignalDropshipLanded);
    r.seconds(3.0);
    r.kill(r.soldier);
    r.kill(r.leader);
    r.seconds(20.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
    CHECK_EQ(r.script.bugholes_left(), 5);
    for (const UnitId id : r.script.group_a()) r.kill(id);
    r.seconds(1.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M2 Zähler der Löcher fällt unter 0 (ORIGINAL), SS3 wartet auf das Ende der Sequenz") {
    Run r;
    // SS3, solange DropShip läuft (+0x1dc): nichts.
    r.node("SS3", r.leader);
    r.tick();
    CHECK(!r.logged("Unit entering SS3!"));
    r.signal(kSignalSequenceEnd, kC1m2SequenceDropship);
    r.tick();
    r.node("SS3", r.leader);
    r.tick();
    CHECK(r.logged("Unit entering SS3!"));
    // Ein Loch, das nach Create entstand (Uber-Loch, Typ 0x22), zählt beim Tod mit: -1, Text 0x292, keine zweite
    // Rückholzone.
    for (const UnitId id : r.holes) r.kill(id);
    r.tick();
    CHECK_EQ(r.script.bugholes_left(), 0);
    Unit late;
    late.side = Side::Computer;
    late.type = 0x22;
    const UnitId extra = r.host.units_.add(late);
    r.kill(extra);
    r.tick();
    CHECK_EQ(r.script.bugholes_left(), -1);
    CHECK_EQ(r.host.status_.objective_line, kC1m2TextCountHead);
    CHECK_EQ(r.count(kSignalC1m2RZone), 1);
}

TEST("mission: C1M2 Zufall in Zustand 4: Überflug, Explosion oder Leuchtkörper, wiederholbar") {
    const auto run = [] {
        Run r;
        r.signal(kSignalDropshipLanded);
        r.tick();
        r.signal(kSignalSequenceEnd, kC1m2SequenceDropship);
        r.seconds(120.0);
        std::vector<std::pair<int, int>> out;
        for (const GameEvent& e : r.seen)
            if (e.kind == EventKind::ScriptSignal && e.text == kSignalC1m2Ambient) out.emplace_back(e.a, e.b);
        return std::make_pair(out, r.host.rng_.state());
    };
    const auto a = run();
    const auto b = run();
    CHECK(a == b);
    // In 120 s mit Abständen von 10 bis 20 s bzw. 20 bis 40 s kommen Überflüge und Explosionen bzw. Leuchtkörper vor.
    int flyby = 0, other = 0;
    for (const auto& [kind, flag] : a.first) (kind == 0xef ? flyby : other)++;
    CHECK(flyby >= 2);
    CHECK(other >= 4);
}

// ---------------------------------------------------------------- Daten

TEST("mission: C1M2 Tabellen und Logmarken gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Dialoge: vier Einträge am Stück ab 0x56dcd0, jeder im Code von fn_4b1a30 als push.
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
    constexpr uint32_t kHandler = 0x4b1a30, kHandlerSize = 4752;
    const auto dialogues = c1m2_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m2DialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m2Dialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i));
        CHECK_EQ(d.address, 0x56dcd0u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, d.address)));
    }
    for (const C1m2Sequence& s : c1m2_sequences()) {
        CHECK_EQ(exe.cstring(s.address), std::string(s.path));
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, s.address)));
    }
    const C1m2Values& v = c1m2_values();
    CHECK_EQ(exe.f32(0x55c344), v.first_sound_seconds);
    CHECK_EQ(exe.f32(0x55c4b0), v.trooper_sound_seconds);
    CHECK_EQ(exe.f32(0x55c3ec), v.trooper_move_seconds);
    CHECK_EQ(exe.f32(0x55c3f0), v.win_seconds);
    CHECK_EQ(exe.f32(0x55c308), v.group_a_dx);
    CHECK_EQ(exe.f32(0x55c30c), v.group_b_dx);
    CHECK_EQ(exe.f32(0x55c4ac), v.rand_scale);
    CHECK_EQ(exe.f32(0x55c3ec), v.effect_period_min);
    CHECK_EQ(exe.f32(0x55c310), v.flyby_period_min);
    CHECK_EQ(exe.f32(0x55c640), v.far_offset);
    CHECK_EQ(exe.f32(0x55c47c), v.full_turn);
    CHECK_EQ(exe.f32(0x55c52c), v.near_offset);
    CHECK_EQ(exe.f32(0x55c4c4), v.near_spread);
    CHECK_EQ(exe.f32(0x55c310), v.explosion_height);
    double half = 0.0;
    const auto hb = exe.bytes(0x55c800, 8);
    REQUIRE(hb.size() == 8u);
    std::memcpy(&half, hb.data(), 8);
    CHECK_EQ(half, v.trooper_health);
    // Zahlen im Code von fn_4b1a30.
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.first_flyby_seconds)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.flare_height)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.asthetic_point.x)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.asthetic_point.y)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.asthetic_point.z)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.damret_point.x)));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, 0x134)));                           // UNIMAN: Löcher zählen
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.sound_group)}));  // push 0x40
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.battle_music)}));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.first_sound)}));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.trooper_sound)}));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.dropship_sound))));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.explosion_sound_a))));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.explosion_sound_b))));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.explosion_effect_a)}));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.explosion_effect_b)}));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.flyby_instance))));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.flare_instance)}));
    CHECK(in_code(kHandler, kHandlerSize, {0xb9, 0x17, 0, 0, 0}));  // mov ecx, 0x17: rand() % 23
    // Soldaten: spawn_three_troopers_4b2db0 (push 0x17, push 0x7a), Typ der Löcher in computer_state3_send_353_4b2d30.
    CHECK(in_code(0x4b2db0, 429, {0x6a, static_cast<uint8_t>(v.trooper_face)}));
    CHECK(in_code(0x4b2db0, 429, {0x6a, static_cast<uint8_t>(v.trooper_type)}));
    CHECK(in_code(0x4b2db0, 429, le32(0x68, 0x56deb8)));
    // computer_state3_send_353_4b2d30: Typ 0x22, Antwort auf 0x34e gleich 3, dann 0x353 mit 1.
    CHECK(in_code(0x4b2d30, 121, {0x83, 0x7e, 0x1c, static_cast<uint8_t>(v.bughole_type)}));
    CHECK(in_code(0x4b2d30, 121, {0x83, 0xf8, static_cast<uint8_t>(v.alert_bughole_id)}));
    CHECK(in_code(0x4b2d30, 121, {0x6a, 0x00, 0x6a, static_cast<uint8_t>(v.alert_mode), 0x68, 0x53, 0x03, 0, 0}));
    // unit_type22_dispatch_350_4b2d00: 0x350 mit (0x351, 0) an Typ 0x22.
    CHECK(in_code(0x4b2d00, 43, {0x83, 0x78, 0x1c, static_cast<uint8_t>(v.bughole_type)}));
    CHECK(in_code(0x4b2d00, 43, {0x6a, 0x00, 0x68, 0x51, 0x03, 0, 0, 0x68, 0x50, 0x03, 0, 0}));
    // Zufallston an der Kamera: zehn push imm32 in sound_play_random_near_camera_4fe810.
    for (const int id : {0x2c5, 0x2c3, 0x2c4, 0x2b7, 0x2c6, 0x315, 0x316, 0x317, 0x318, 0x319})
        CHECK(in_code(0x4fe810, 0x240, le32(0x68, static_cast<uint32_t>(id))));
    // Namen und Pfade.
    CHECK_EQ(exe.cstring(0x56ddcc), std::string(kC1m2RZone));
    CHECK_EQ(exe.cstring(0x56ddb8), std::string(kC1m2Ss2));
    CHECK_EQ(exe.cstring(0x56dd9c), std::string(kC1m2Ss2a));
    CHECK_EQ(exe.cstring(0x56ddc4), std::string(kC1m2Ss2b));
    CHECK_EQ(exe.cstring(0x56ddbc), std::string(kC1m2Ss2c));
    CHECK_EQ(exe.cstring(0x56dd80), std::string(kC1m2Ss3));
    CHECK_EQ(exe.cstring(0x56dd68), std::string(kC1m2Ss4));
    CHECK_EQ(exe.cstring(0x56dd50), std::string(kC1m2Ss7));
    CHECK_EQ(exe.cstring(0x56deb8), std::string(kC1m2TrooperLabel));
    CHECK_EQ(exe.cstring(0x56dde0), std::string(kC1m2AstheticName));
    CHECK_EQ(exe.cstring(0x56ddd4), std::string(kC1m2DamRetName));
    CHECK_EQ(exe.cstring(0x56de48), std::string(kC1m2Models[0]));
    CHECK_EQ(exe.cstring(0x56de2c), std::string(kC1m2Models[1]));
    CHECK_EQ(exe.cstring(0x56de10), std::string(kC1m2Models[2]));
    CHECK_EQ(exe.cstring(0x56ddf4), std::string(kC1m2Models[3]));
    CHECK_EQ(exe.cstring(0x56dd30), std::string("%s %d %s"));
    for (const int line : {kC1m2TextCleared, kC1m2TextOneLeft, kC1m2TextCountHead, kC1m2TextCountTail,
                           kC1m2TextRetrieval})
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(line))));
    // Logmarken, die das Skript wörtlich schreibt (ohne Zeilenumbruch).
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x56dda4, "Unit entering SS2!"},
        {0x56dd84, "Unit entering SS2A!"},
        {0x56dd6c, "Unit entering SS3!"},
        {0x56dd3c, "Unit entering SS6"},
        {0x56dd54, "Dropship complete!"},
    };
    for (const auto& [addr, text] : marks) {
        CHECK_EQ(exe.cstring(addr), text + "\n");
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, addr)));
    }
    // Klasse 9 mit diesem Handler und 0x2a8 Byte Daten (table_register_9_4b19d0, mov [esp+n], imm32).
    CHECK(in_code(0x4b19d0, 0x53, le32(0, kHandler)));
    CHECK(in_code(0x4b19d0, 0x53, le32(0, 0x2a8)));
    CHECK(in_code(0x4b19d0, 0x53, le32(0, 9)));
}

TEST("mission: C1M2 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    // locale_get_string(n) (0x401730) ist Zeile n.
    for (const int line : {kC1m2TextCleared, kC1m2TextOneLeft, kC1m2TextCountHead, kC1m2TextCountTail,
                           kC1m2TextRetrieval})
        CHECK(!loc->line(line).empty());
}

TEST("mission: C1M2 Knoten im Wegnetz von c1m2, fünf Wanzenlöcher") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m2");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    // Knoten, auf die das Skript hört, tragen Bit 25 (kTriggerNodeFlag der Steuerung, 0x2000000); auch SS7 (0x914).
    for (const std::string_view note : {kC1m2Ss2, kC1m2Ss2a, kC1m2Ss3, kC1m2Ss4, kC1m2Ss7}) {
        int n = 0;
        mesh.for_each_by_note(note, [&](nav::NodeIndex i) {
            CHECK((mesh.node(i).flags & 0x2000000u) != 0);
            ++n;
            return true;
        });
        if (n == 0) test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + std::string(note));
    }
    // Soldaten und Rückholzone: der erste Knoten mit der Notiz (foreach_result_488110).
    for (const std::string_view note : {kC1m2Ss2b, kC1m2Ss2c, kC1m2RZone})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    // Wanzenlöcher: Typ-9-Knoten mit Bit 24 (misscont_spawn_uber_bugholes_4f1330), kein Uber-Loch (Bit 26).
    int holes = 0, uber = 0;
    mesh.for_each_of_type(9, [&](nav::NodeIndex i) {
        if (mesh.node(i).flags & 0x1000000u) ++holes;
        if (mesh.node(i).flags & 0x4000000u) ++uber;
        return true;
    });
    CHECK_EQ(holes, 5);
    CHECK_EQ(uber, 0);
    // Wanzenloch-Dateien: genau eines hat id 3 (computer_state3_send_353_4b2d30 alarmiert es an SS2).
    int id3 = 0;
    for (const char* note : {"1", "2", "3", "4", "5"}) {
        auto b = load_bughole(fs, "c1m2", note);
        REQUIRE(b.ok());
        if (b->id && *b->id == c1m2_values().alert_bughole_id) ++id3;
    }
    CHECK_EQ(id3, 1);
}

TEST("mission: C1M2 Skriptsequenzen liegen in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Alle drei liegen vor (Dateinamen klein, die Dateischicht sucht ohne Groß-/Kleinschreibung).
    for (const C1m2Sequence& q : c1m2_sequences()) CHECK(fs.read_all(q.path).has_value());
}

TEST("mission: C1M2 Kartenobjekte in der Karte von c1m2, Create verbirgt sie") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    world::World w;
    REQUIRE(w.load(fs, "c1m2", [](std::string_view) { return render::TextureId{0}; }).ok());
    const world::MapFile& map = w.map();
    // "Strange Asthetic Th" ist ein Klassenname (FOBI+0x14, zwei Instanzen: c1m2RockArch und c1m2 nahe dem
    // Suchpunkt), "c1m2DamRet2" der Name einer Instanz der Klasse Building.
    const auto named = [&](std::string_view name, bool by_class) {
        std::vector<uint32_t> out;
        for (size_t i = 0; i < map.instances.size(); ++i)
            if (files::iequals(by_class ? map.instances[i].class_name : map.instances[i].name, name))
                out.push_back(static_cast<uint32_t>(i));
        return out;
    };
    const auto asthetic = named(kC1m2AstheticName, true);
    const auto damret = named(kC1m2DamRetName, false);
    REQUIRE(asthetic.size() == 2u);
    REQUIRE(damret.size() == 1u);
    Run r;  // ohne Welt: Marken
    C1m2Host host;
    host.world_ = &w;
    host.nodes = r.host.nodes;
    C1m2Script s;
    s.create(host);
    int hidden_a = 0, hidden_d = 0;
    for (const uint32_t i : asthetic) hidden_a += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    for (const uint32_t i : damret) hidden_d += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    CHECK_EQ(hidden_a, 1);  // das nächste zum Suchpunkt (303.885, 667.504, 14.616): Instanz c1m2
    for (const uint32_t i : asthetic)
        if (w.instance_flags(i) & world::kInstanceHidden) CHECK_EQ(map.instances[i].name, std::string("c1m2"));
    CHECK_EQ(hidden_d, 1);
    // Ende von ret-in zeigt c1m2DamRet2 wieder.
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(kSignalSequenceEnd);
    e.a = kC1m2SequenceRetIn;
    host.events_.push(e);
    host.events_.begin_tick(1);
    s.tick(host, kTick);
    hidden_d = 0;
    for (const uint32_t i : damret) hidden_d += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    CHECK_EQ(hidden_d, 0);
}
