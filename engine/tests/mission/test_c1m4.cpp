// Tests des Missionsskripts C1M4 (mission/scripts/c1m4.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden: Knoten betreten, Zeit,
// HUD-Knopf "move/stop the truck", Tod von Einheiten, Rückholung rufen, Befehle und Ende der Sequenzen (die die
// Integration aus dem Abspielen der SSE-Dateien meldet) und das Entfernen zurückgeholter Einheiten.
// Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knoten und Zonen im
// Wegnetz von c1m4. Paket w7-skripte-c1m4.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/script_registry.h"
#include "mission/scripts/c1m4.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cstdint>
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

class C1m4Host final : public ScriptHost {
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
        u.kind = game::units::UnitKind::Bug;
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
        last_def = def;
        status_.dialogue = std::string(name);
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
        outcome_tick = events_.tick();
    }

    LevelEntry level_{11, "C1M4"};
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
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
    uint64_t outcome_tick = 0;
};

// Ablauf wie im Spiel: Leutnant und ein Soldat des Strike-Teams, Ticks zu 1/30 s. Liest die Marken des Skripts mit.
struct Run {
    C1m4Host host;
    C1m4Script script;
    UnitId lt = kNoUnit;
    UnitId trooper = kNoUnit;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> signals;

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"SS1", {752.4f, 910.3f, 28.9f}}, {"FEN1", {1, 2, 3}},     {"FEN2", {4, 5, 6}},
                      {"truck1", {770, 907, 22}},       {"truck2", {780, 910, 22}}, {"truck3", {790, 915, 22}}};
        for (int i = 0; i < 2; ++i) {
            Unit u;
            u.side = Side::Human;
            u.flags = game::units::UnitStrikeTeam | (i == 0 ? game::units::UnitLeader : 0u);
            u.platoon_slot = i;
            u.place({700.0f + static_cast<float>(i), 900.0f, 20.0f}, 0);
            (i == 0 ? lt : trooper) = host.units_.add(u);
        }
        cursor = host.events_.next_seq();
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) {
            if (e.kind == EventKind::ScriptSignal) signals.push_back(e);
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(s * 30.0 + 0.5)); }
    void push(GameEvent e) {
        host.events_.push(std::move(e));
        step();
    }
    void signal(std::string_view text, int32_t a = 0, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        e.a = a;
        e.unit = unit;
        push(e);
    }
    void node(std::string_view note, UnitId unit) { signal(std::string(kSignalNodePrefix) + std::string(note), 0, unit); }
    void killed(UnitId unit) {
        const Unit* u = host.units_.find(unit);
        if (Unit* m = host.units_.find(unit)) m->flags |= game::units::UnitDead;
        GameEvent e;
        e.kind = EventKind::UnitKilled;
        e.unit = unit;
        e.a = u ? static_cast<int32_t>(u->type) : 0;
        push(e);
    }
    void truck_button() {
        GameEvent e;
        e.kind = EventKind::HudCommand;
        e.a = kC1m4TruckButton;
        e.b = 1;
        push(e);
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int count_signal(std::string_view text, int32_t a = -1000) const {
        int n = 0;
        for (const GameEvent& e : signals) n += e.text == text && (a == -1000 || e.a == a) ? 1 : 0;
        return n;
    }
    // Bis zur Abfahrt: Leutnant betritt SS1, 15 s.
    void to_trucks() {
        node("SS1", lt);
        seconds(15.2);
    }
};

}  // namespace

TEST("mission: C1M4 Fabrik und Create legen Transporter, Sequenzen, Zonen und Symbol an") {
    std::unique_ptr<MissionScript> s = make_c1m4();
    REQUIRE(s != nullptr);
    CHECK(s->name() == "C1M4");
    Run r;
    const C1m4Values& v = c1m4_values();
    REQUIRE(r.host.lines.size() >= 2u);
    CHECK_EQ(r.host.lines[0], std::string("C1M4: Mission Created - Objectives are Locate Munitions Facility,Escort "
                                          "Roscoe To The Airport,Goto Retrieval Zone,Finished Mission,Mission Failed,"));
    CHECK_EQ(r.host.lines[1], std::string("C1M4: Mission Created - SS are Dropship, Transport trucks, Ret-in, Ret-out"));
    // Drei Transporter vom Typ 0xc9 für den Spieler an truck1..3.
    REQUIRE(r.host.spawns.size() == 3u);
    for (size_t i = 0; i < 3; ++i) {
        CHECK_EQ(r.host.spawns[i].type, static_cast<game::units::TypeId>(0xc9));
        CHECK(r.host.spawns[i].side == Side::Human);
        CHECK_EQ(r.host.spawns[i].position.x, r.host.nodes[std::string(c1m4_transports()[i].node)].x);
        const Unit* u = r.host.units_.find(r.script.truck(static_cast<int>(i)));
        REQUIRE(u != nullptr);
        CHECK(u->kind == game::units::UnitKind::Vehicle);
        CHECK(u->has(game::units::UnitHidden));  // Bit 0x400000 aus bis zur Abfahrt
    }
    CHECK_EQ(r.script.trucks_left(), v.trucks);
    // Sequenzen init und DropShip, Zonen, Töne an den Zäunen, Zieltext 0 (0x29e + 1).
    CHECK_EQ(r.count_signal(kSignalC1m4SseStart, static_cast<int32_t>(C1m4Sequence::Init)), 1);
    CHECK_EQ(r.count_signal(kSignalC1m4SseStart, static_cast<int32_t>(C1m4Sequence::DropShip)), 1);
    CHECK_EQ(r.count_signal(kSignalC1m4Zone, static_cast<int32_t>(C1m4ZoneAction::Add)), 3);
    CHECK_EQ(r.count_signal(kSignalC1m4Icon), 2);
    CHECK(r.script.zone(0).flags == kZoneRetrieval);
    CHECK(r.script.zone(1).flags == kZoneFlag80);
    CHECK(r.script.zone(2).flags == kZoneFlag80);
    CHECK_EQ(std::count(r.host.effects.begin(), r.host.effects.end(), v.fence_effect), 2);
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.back(), 0x29f);
    CHECK_EQ(r.script.objective(), 0);
    CHECK_EQ(r.script.ramp(), 4);
    CHECK(r.script.debug_state().find("c1m4_transporter:") != std::string::npos);
    // Keine Landung im Skript (das Strike-Team setzt die Integration nach 13.20 ab).
    CHECK_EQ(r.count_signal("launch_v"), 0);
}

TEST("mission: C1M4 Ablauf von SS1 bis Mission completed (Won)") {
    Run r;
    const C1m4Values& v = c1m4_values();
    // Landungsschiff: Musik des Levels, Ende der Sequenz zeigt das Ziel noch einmal.
    r.signal(kSignalC1m4DropshipLanded);
    CHECK_EQ(r.host.music.back(), v.battle_music);
    r.signal(kSignalC1m4DropshipComplete);
    CHECK_EQ(r.count("Dropship complete!"), 1);
    r.signal(kSignalC1m4SseEnd, static_cast<int32_t>(C1m4Sequence::DropShip));
    CHECK(!r.script.sequence_running(C1m4Sequence::DropShip));
    // Ein Transporter löst SS1 nicht aus, der Leutnant schon.
    r.node("SS1", r.script.truck(0));
    CHECK_EQ(r.count("C1M4: SS1 Dialog activated"), 0);
    r.node("SS1", r.lt);
    CHECK_EQ(r.count("C1M4: SS1 Dialog activated"), 1);
    REQUIRE(!r.host.dialogues.empty());
    CHECK_EQ(r.host.dialogues.back(), 0);
    CHECK_EQ(r.host.last_def.speech, 0x88);
    r.node("SS1", r.trooper);  // nur einmal
    CHECK_EQ(r.count("C1M4: SS1 Dialog activated"), 1);
    // 15 s später fahren die Transporter an (Ziel 1), der Truck-Knopf ist frei, die Transporter halten noch.
    r.seconds(14.5);
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 0);
    r.seconds(0.6);
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 1);
    CHECK_EQ(r.script.objective(), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x2a0);
    CHECK(r.script.truck_mode());
    CHECK_EQ(r.count_signal(kSignalC1m4TruckMode, 1), 1);
    CHECK_EQ(r.count_signal(kSignalC1m4Bugholes, 0x358), 1);
    CHECK_EQ(r.count_signal(kSignalC1m4SseStart, static_cast<int32_t>(C1m4Sequence::Transports)), 1);
    CHECK_EQ(r.count_signal(kSignalC1m4SseAttach), 3);
    for (int i = 0; i < 3; ++i) CHECK(!r.host.units_.find(r.script.truck(i))->has(game::units::UnitHidden));
    r.step(2);
    CHECK_EQ(r.script.ramp(), 4);
    CHECK_EQ(r.script.rate(), 0.0f);
    // Knopf: fahren bis zur Reisegeschwindigkeit 0,8.
    r.truck_button();
    CHECK_EQ(r.count("C1M4: move/stop the truck"), 1);
    CHECK_EQ(r.script.ramp(), 1);
    r.seconds(10);
    CHECK_EQ(r.script.ramp(), 8);
    CHECK_EQ(r.script.rate(), v.cruise_rate);
    // StopTrucks: Ziel 2, Dialog, Knopf aus, Zonen T1/T2 aktiv; ohne Soldaten darin gleich gesperrt, Rate 0,8.
    r.signal(kSignalC1m4SseCmd, 0x93a);
    CHECK_EQ(r.script.objective(), 2);
    CHECK_EQ(r.host.dialogues.back(), 3);
    CHECK(!r.script.truck_mode());
    CHECK((r.script.bits() & kC1m4BitZonesLocked) != 0);
    CHECK((r.script.zone(1).flags & (kZoneActive | kZoneLocked)) == (kZoneActive | kZoneLocked));
    CHECK_EQ(r.count_signal(kSignalC1m4Zone, static_cast<int32_t>(C1m4ZoneAction::Lock)), 2);
    r.signal(kSignalC1m4SseCmd, 0x93b);
    CHECK((r.script.zone(2).flags & kZoneUnlocked) != 0);
    // PickupTrucks: Transporter weg.
    const UnitId t0 = r.script.truck(0);
    r.signal(kSignalC1m4SseCmd, 0x93c);
    CHECK(r.host.units_.find(t0) == nullptr);
    CHECK((r.script.bits() & kC1m4BitTrucksPicked) != 0);
    // PickupTrucksGone: Ziel 3, Rückholzone aktiv.
    r.signal(kSignalC1m4SseCmd, 0x93d);
    CHECK_EQ(r.script.objective(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x2a2);
    CHECK((r.script.zone(0).flags & kZoneActive) != 0);
    CHECK((r.script.zone(1).flags & kZoneActive) == 0);
    r.signal(kSignalC1m4SseEnd, static_cast<int32_t>(C1m4Sequence::Transports));
    // Rückholung rufen, RetIN landet: Ziel 4, Zone offen.
    r.signal(kSignalC1m4CallRetrieval);
    CHECK_EQ(r.count_signal(kSignalC1m4SseStart, static_cast<int32_t>(C1m4Sequence::RetIn)), 1);
    r.signal(kSignalC1m4SseEnd, static_cast<int32_t>(C1m4Sequence::RetIn));
    CHECK_EQ(r.script.objective(), 4);
    CHECK((r.script.zone(0).flags & kZoneUnlocked) != 0);
    // Solange jemand draußen ist, bleibt es bei Ziel 4; die Rückholzone holt einen nach dem anderen.
    r.host.remove(r.trooper);
    r.step(5);
    CHECK_EQ(r.script.objective(), 4);
    r.host.remove(r.lt);
    r.step();
    CHECK_EQ(r.script.objective(), 5);
    CHECK_EQ(r.host.music.back(), v.victory_music);
    CHECK_EQ(r.count_signal(kSignalC1m4SseStart, static_cast<int32_t>(C1m4Sequence::RetOut)), 1);
    CHECK_EQ(r.script.end_state(), 4);
    r.seconds(17.5);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(1.0);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.script.end_state(), 1);
}

TEST("mission: C1M4 Roscoe tot führt nach 5 s in die Niederlage, auch vor der Abfahrt (ORIGINAL)") {
    // +0x20 schützt den Weg nie: schon in Ziel 0 endet der Tod des dritten Transporters (MITransport15) verloren.
    Run r;
    r.step(3);
    r.killed(r.script.truck(2));
    CHECK_EQ(r.script.end_state(), 3);
    CHECK(r.script.debug_state().find("c1m4_grund: 677") != std::string::npos);  // 0x2a5
    CHECK_EQ(r.host.effects.back(), c1m4_values().truck_lost_effect);
    CHECK_EQ(r.count_signal(kSignalC1m4SseDetach, static_cast<int32_t>(C1m4Sequence::Transports)), 1);
    r.seconds(4.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.4);
    CHECK(r.host.outcome == MissionOutcome::Lost);
}

TEST("mission: C1M4 Verlust der übrigen Transporter: Dialoge, und Index 0 startet die Abfahrt (ORIGINAL)") {
    Run r;
    // Erster Transporter vor SS1: Dialog "zwei übrig", nach 5 s fahren die übrigen an, obwohl niemand an SS1 war.
    r.killed(r.script.truck(0));
    CHECK_EQ(r.script.trucks_left(), 2);
    CHECK_EQ(r.host.dialogues.back(), 1);
    CHECK_EQ(r.script.pending(), 0);
    r.seconds(5.2);
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 1);
    CHECK_EQ(r.script.objective(), 1);
    CHECK_EQ(r.script.pending(), -1);
    // Zweiter: "einer übrig", keine Niederlage.
    r.killed(r.script.truck(1));
    CHECK_EQ(r.script.trucks_left(), 1);
    CHECK_EQ(r.host.dialogues.back(), 2);
    r.seconds(6);
    CHECK(r.host.outcome == MissionOutcome::Running);
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 1);
}

TEST("mission: C1M4 Rampe wächst mit der Zeit seit Create, Tod des Leutnants hält sofort (ORIGINAL)") {
    Run r;
    r.to_trucks();
    r.truck_button();
    // Rate += Zeit +0x04 * 0,0002 je Tick; +0x04 läuft seit Create (rund 15,3 s), also rund 0,003 je Tick.
    const float before = r.script.rate();
    r.step();
    const float after = r.script.rate();
    CHECK(after - before > 0.0025f);
    CHECK(after - before < 0.0040f);
    // Zweiter Druck: bremsen.
    r.truck_button();
    CHECK_EQ(r.script.ramp(), 2);
    r.truck_button();
    CHECK_EQ(r.script.ramp(), 1);
    // 0x919: Leutnant tot -> sofort stehen (Rate 0, dann Rampe 4).
    r.killed(r.lt);
    r.step();
    CHECK_EQ(r.script.ramp(), 4);
    CHECK_EQ(r.script.rate(), 0.0f);
    // Ohne Sondermodus wirkt der Knopf nicht (nach StopTrucks).
    r.signal(kSignalC1m4SseCmd, 0x93a);
    const int presses = r.count("C1M4: move/stop the truck");
    r.truck_button();
    CHECK_EQ(r.count("C1M4: move/stop the truck"), presses);
}

TEST("mission: C1M4 Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const C1m4Dialogue& d : c1m4_dialogues()) {
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
        // Ende {-1, -1, 0} nach lines Zeilen.
        const uint32_t end = d.address + static_cast<uint32_t>(d.lines) * 12;
        CHECK_EQ(exe.i32(end), -1);
        CHECK_EQ(exe.i32(end + 4), -1);
        CHECK_EQ(exe.i32(end + 8), 0);
    }
    for (const C1m4SequenceFile& s : c1m4_sequences()) CHECK_EQ(exe.cstring(s.address), std::string(s.path));
    for (size_t i = 0; i < c1m4_transports().size(); ++i) {
        const C1m4Transport& t = c1m4_transports()[i];
        CHECK_EQ(t.pointer_address, 0x56e9d4u + static_cast<uint32_t>(i) * 4);
        CHECK_EQ(exe.u32(t.pointer_address), t.name_address);
        CHECK_EQ(exe.cstring(t.name_address), std::string(t.entry));
        CHECK_EQ(exe.cstring(t.node_address), std::string(t.node));
    }
    const C1m4Values& v = c1m4_values();
    CHECK_EQ(exe.f32(0x55c330), v.cruise_rate);
    CHECK_EQ(exe.f32(0x55c84c), v.ramp_factor);
    CHECK_EQ(exe.f32(0x55c344), v.fail_seconds);
    CHECK_EQ(exe.f32(0x55c758), v.win_seconds);
    // Leveltabelle 0x596478, 200 Byte je Eintrag: C1M4 ist Eintrag 6 (Klasse 11).
    const uint32_t level = 0x596478 + 6 * 200;
    CHECK_EQ(exe.i32(level), kScriptClassC1M4);
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C1M4"));
    CHECK_EQ(exe.i32(level + 0x74), v.battle_music);
    // Sofortwerte im Code von fn_4b5460 (4255 Byte).
    const auto code = exe.bytes(0x4b5460, 4255);
    REQUIRE(code.size() == 4255u);
    const auto has = [&](std::vector<uint8_t> pattern) {
        return std::search(code.begin(), code.end(), pattern.begin(), pattern.end()) != code.end();
    };
    const auto le = [](uint32_t x) {
        return std::vector<uint8_t>{static_cast<uint8_t>(x), static_cast<uint8_t>(x >> 8), static_cast<uint8_t>(x >> 16),
                                    static_cast<uint8_t>(x >> 24)};
    };
    const auto push = [&](uint32_t x) {
        std::vector<uint8_t> p{0x68};
        const auto b = le(x);
        p.insert(p.end(), b.begin(), b.end());
        return p;
    };
    const auto f2u = [](float f) {
        uint32_t u = 0;
        std::memcpy(&u, &f, 4);
        return u;
    };
    // mov dword ptr [esi + 0x70], imm32
    std::vector<uint8_t> delay{0xc7, 0x46, 0x70};
    for (uint8_t b : le(f2u(v.trucks_delay_seconds))) delay.push_back(b);
    CHECK(has(delay));
    std::vector<uint8_t> lost{0xc7, 0x46, 0x70};
    for (uint8_t b : le(f2u(v.lost_truck_seconds))) lost.push_back(b);
    CHECK(has(lost));
    CHECK(has(push(static_cast<uint32_t>(v.objective_base))));
    CHECK(has(push(static_cast<uint32_t>(v.failure_line))));
    CHECK(has(push(static_cast<uint32_t>(v.fence_effect))));
    CHECK(has(push(static_cast<uint32_t>(v.truck_effect))));
    CHECK(has(push(static_cast<uint32_t>(v.truck_lost_effect))));
    CHECK(has(push(static_cast<uint32_t>(v.sound_group))));
    CHECK(has(push(f2u(v.cruise_rate))));
    // mov dword ptr [esp + 0x28], 0xc9 (Typ der Transporter), mov ebp, 0x22 (Wanzenloch)
    std::vector<uint8_t> type{0xc7, 0x44, 0x24, 0x28};
    for (uint8_t b : le(static_cast<uint32_t>(v.transport_type))) type.push_back(b);
    CHECK(has(type));
    std::vector<uint8_t> hole{0xbd};
    for (uint8_t b : le(static_cast<uint32_t>(v.bughole_type))) hole.push_back(b);
    CHECK(has(hole));
    // mov dword ptr [esi + 0x8c], 3
    std::vector<uint8_t> trucks{0xc7, 0x86, 0x8c, 0x00, 0x00, 0x00};
    for (uint8_t b : le(static_cast<uint32_t>(v.trucks))) trucks.push_back(b);
    CHECK(has(trucks));
    // Notizen der Knoten.
    const std::pair<uint32_t, std::string_view> notes[] = {
        {0x5690b8, kC1m4NodeSs1},    {0x56eb08, kC1m4NodeFen1},   {0x56eb00, kC1m4NodeFen2},
        {0x56eae0, kC1m4NodeRDoor},  {0x56ead8, kC1m4NodeT1Door}, {0x56ead0, kC1m4NodeT2Door},
        {0x56ddcc, kC1m4NodeRZone},  {0x56ed5c, kC1m4NodeRWall},
    };
    for (const auto& [addr, text] : notes) CHECK_EQ(exe.cstring(addr), std::string(text));
    // Logmarken (ohne Zeilenumbruch).
    const std::pair<uint32_t, const char*> logs[] = {
        {0x56ec1c, "C1M4: Mission Created - Objectives are Locate Munitions Facility,Escort Roscoe To The Airport,"
                   "Goto Retrieval Zone,Finished Mission,Mission Failed,\n"},
        {0x56ebd0, "C1M4: Mission Created - SS are Dropship, Transport trucks, Ret-in, Ret-out\n"},
        {0x56ecb0, "C1M4: Mission destroyed\n"},
        {0x56ea98, "C1M4: SS1 Dialog activated\n"},
        {0x56eab4, "C1M4: SS1 trucks activated\n"},
        {0x56dd54, "Dropship complete!\n"},
        {0x56ca30, "C1M4: move/stop the truck\n"},
    };
    for (const auto& [addr, text] : logs) CHECK_EQ(exe.cstring(addr), std::string(text));
}

TEST("mission: C1M4 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C1m4Values& v = c1m4_values();
    // Gezeigt werden die Ziele 0, 1 und 3 (Create, Abfahrt, PickupTrucksGone) und 5 nie; Ziel 2 (StopTrucks) zeigt das
    // Skript nicht, seine Zeile ist leer (zeigte nur das Ende der Sequenz DropShip in Ziel 2).
    for (const int n : {0, 1, 3, 5}) CHECK(!loc->line(v.objective_base, n).empty());
    CHECK(loc->line(v.objective_base, 2).empty());
    CHECK(!loc->line(v.failure_line).empty());
}

TEST("mission: C1M4 Knoten und Zonen im Wegnetz von c1m4") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m4");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    // SS1 löst aus (Bit 25) und ist Saatknoten seiner Region.
    const nav::NodeIndex ss1 = mesh.find_by_note(kC1m4NodeSs1);
    REQUIRE(ss1 != nav::kNoIndex);
    CHECK((mesh.node(ss1).flags & MissionController::kTriggerNodeFlag) != 0);
    const auto r = mesh.region_at(mesh.node(ss1).pos);
    REQUIRE(r.has_value());
    CHECK_EQ(mesh.region(*r).node, ss1);
    for (const std::string_view n : {kC1m4NodeFen1, kC1m4NodeFen2}) CHECK(mesh.find_by_note(n) != nav::kNoIndex);
    for (const C1m4Transport& t : c1m4_transports()) {
        const nav::NodeIndex n = mesh.find_by_note(t.node);
        REQUIRE(n != nav::kNoIndex);
        CHECK(!mesh.node(n).links.empty());
    }
    // Skript mit dem echten Netz: Zonen finden ihre RZone (drei verschiedene), Kanten um truck1 gesperrt.
    Run run(&mesh);
    for (const UnitId id : {run.lt, run.trooper}) run.host.units_.find(id)->position = mesh.node(ss1).pos;
    for (int z = 0; z < 3; ++z) CHECK(run.script.zone(z).node != nav::kNoIndex);
    CHECK(run.script.zone(0).node != run.script.zone(1).node);
    CHECK(run.script.zone(1).node != run.script.zone(2).node);
    const nav::NodeIndex t1 = mesh.find_by_note("truck1");
    for (const nav::LinkIndex l : mesh.node(t1).links) CHECK(mesh.link(l).blocked());
    // Ein Soldat in der Zone T1 hält Ziel 2 auf, bis er sie verlässt.
    run.to_trucks();
    for (const nav::LinkIndex l : mesh.node(t1).links) CHECK(!mesh.link(l).blocked());
    const vec3 in_t1 = mesh.node(run.script.zone(1).node).pos;
    run.host.units_.find(run.trooper)->position = in_t1;
    run.step();
    CHECK_EQ(run.script.zone(1).count, 1);
    run.signal(kSignalC1m4SseCmd, 0x93a);
    run.step(3);
    CHECK((run.script.bits() & kC1m4BitZonesLocked) == 0);
    run.host.units_.find(run.trooper)->position = mesh.node(ss1).pos;
    run.step();
    CHECK_EQ(run.script.zone(1).count, 0);
    CHECK((run.script.bits() & kC1m4BitZonesLocked) != 0);
    // CargoShipsLand setzt die Kostenklasse der Kanten der Zone (ohne RWall) auf 5.
    run.signal(kSignalC1m4SseCmd, 0x93b);
    const nav::NodeIndex z1 = run.script.zone(1).node;
    int changed = 0;
    for (const nav::LinkIndex l : mesh.node(z1).links) {
        const nav::NodeIndex o = mesh.link(l).other(z1);
        if (files::iequals(mesh.node(o).note, kC1m4NodeRWall)) continue;
        CHECK_EQ(mesh.link(l).cost_class, 5);
        ++changed;
    }
    CHECK(changed > 0);
}
