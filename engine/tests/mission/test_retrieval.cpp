// Rückholzonen (mission/retrieval.h, Paket w8-rueckholung): Ablauf C1M2 (Leutnant fern, nah, Terraner in der Zone,
// Sperren, Öffnen, Einsteigen), toter Leutnant, Abstand im Raum (ORIGINAL), Abschalten (ABWEICHUNG), Türen ohne Ruf
// (b = 0 sperrt von selbst), drei Zonen wie C1M4, Einsteigen beim Betreten (C1M7, ORIGINAL), Grenze von 5 Zonen
// (ORIGINAL), Debug; mit RESTTA_DATA die Zonen im Wegnetz von C1M1C und C1M2 bis C1M7 und die Zahlen der Exe.
#include "test.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "exe_image.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace {

using restta::vec3;
using restta::game::EventKind;
using restta::game::EventQueue;
using restta::game::GameEvent;
using restta::game::units::kNoUnit;
using restta::game::units::Side;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
using restta::game::units::UnitList;
using restta::mission::Retrieval;
using restta::mission::RetrievalAction;
using restta::mission::RetrievalZoneState;
namespace units = restta::game::units;

constexpr vec3 kRZone{607.85f, 133.58f, 11.69f};  // C1M2, Knoten "RZone" (Probe der Vorbereitung)

vec3 offset(vec3 p, float dx, float dy = 0.0f, float dz = 0.0f) {
    return {p.x + dx, p.y + dy, p.z + dz};
}

UnitId add_soldier(UnitList& list, vec3 p, uint32_t flags, int slot = 36) {
    Unit u;
    u.kind = UnitKind::Soldier;
    u.side = Side::Human;
    u.type = 123;
    u.flags = units::UnitStrikeTeam | flags;
    u.platoon_slot = slot;
    u.place(p, 0.0f);
    return list.add(u);
}

UnitId add_bug(UnitList& list, vec3 p) {
    Unit u;
    u.kind = UnitKind::Bug;
    u.side = Side::Computer;
    u.type = 15;
    u.place(p, 0.0f);
    return list.add(u);
}

void move(UnitList& list, UnitId id, vec3 p) {
    list.find(id)->place(p, 0.0f);
}

// Ereignisse einer Art ab cursor (cursor rückt vor).
std::vector<GameEvent> take(const EventQueue& q, uint64_t& cursor, EventKind kind) {
    std::vector<GameEvent> out;
    q.read(cursor, [&](const GameEvent& e) {
        if (e.kind == kind) out.push_back(e);
    });
    return out;
}

// Ein Tick mit vorher geschickten Ereignissen.
void step(EventQueue& q, Retrieval& r, uint64_t& tick) {
    q.begin_tick(++tick);
    r.tick(1.0 / 30.0);
}

// Ablauf C1M2: Leutnant 60 m vor der RZone, drei Soldaten 50 m um sie herum.
struct C1m2Run {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    UnitId lt = add_soldier(list, offset(kRZone, 60.0f), units::UnitLeader, 36);
    UnitId s1 = add_soldier(list, offset(kRZone, 0.0f, 50.0f), 0, 37);
    UnitId s2 = add_soldier(list, offset(kRZone, 0.0f, -50.0f), 0, 38);
    UnitId s3 = add_soldier(list, offset(kRZone, -50.0f), 0, 39);
    Retrieval r{list, q};
    uint64_t cur = q.next_seq();
    UnitId bug = kNoUnit;  // Bug in der Zone, ab c1m2_blocked

    void next() { step(q, r, tick); }
};

// Angelegt: Off, Ruf und COM10 zu.
void c1m2_created(C1m2Run& f) {
    restta::mission::retrieval_zone(f.q, RetrievalAction::Create, "RZone", kRZone, restta::mission::kRetrievalZoneCall);
    f.next();
    REQUIRE(f.r.zones().size() == 1u);
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Off);
    CHECK(!f.r.zones()[0].active);
    CHECK(!f.r.call_enabled());
    CHECK(!f.r.zone_command_enabled());
    auto st = take(f.q, f.cur, EventKind::RetrievalState);
    REQUIRE(st.size() == 1u);
    CHECK_EQ(st[0].a, 0);
    CHECK_EQ(st[0].b, static_cast<int32_t>(RetrievalZoneState::Off));
}

// Aktiv, Leutnant 60 m weg: Waiting, Ruf zu, COM10 frei.
void c1m2_waiting(C1m2Run& f) {
    restta::mission::retrieval_zone(f.q, RetrievalAction::Activate, "RZone", kRZone);
    f.next();
    CHECK(f.r.zones()[0].active);
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Waiting);
    CHECK(!f.r.call_enabled());
    CHECK(f.r.zone_command_enabled());
    auto st = take(f.q, f.cur, EventKind::RetrievalState);
    REQUIRE(st.size() == 1u);
    CHECK_EQ(st[0].b, static_cast<int32_t>(RetrievalZoneState::Waiting));
}

// Leutnant 30 m (außerhalb der Zone): Ready, Ruf frei, gemeldet genau einmal.
void c1m2_ready(C1m2Run& f) {
    move(f.list, f.lt, offset(kRZone, 30.0f));
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Ready);
    CHECK(f.r.call_enabled());
    auto st = take(f.q, f.cur, EventKind::RetrievalState);
    REQUIRE(st.size() == 1u);
    CHECK_EQ(st[0].b, static_cast<int32_t>(RetrievalZoneState::Ready));
    f.next();
    CHECK(take(f.q, f.cur, EventKind::RetrievalState).empty());
}

// Ein Soldat auf der Landefläche (Zähler +8 zählt Terraner, 0x10000): Blocked, Ruf zu.
void c1m2_blocked(C1m2Run& f) {
    move(f.list, f.s1, offset(kRZone, 2.0f));
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Blocked);
    CHECK(!f.r.call_enabled());
    CHECK_EQ(f.r.zones()[0].inside, 1);
    auto st = take(f.q, f.cur, EventKind::RetrievalState);
    REQUIRE(st.size() == 1u);
    CHECK_EQ(st[0].b, static_cast<int32_t>(RetrievalZoneState::Blocked));
    CHECK_EQ(st[0].value, 1.0f);  // Zähler +8
    // Ein Bug in der Zone sperrt nicht (nur Terraner zählen); Soldat geht hinaus: wieder Ready.
    move(f.list, f.s1, offset(kRZone, 0.0f, 25.0f));
    f.bug = add_bug(f.list, offset(kRZone, -1.0f));
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Ready);
    CHECK(f.r.call_enabled());
    // Steht der Leutnant selbst in der Zone, ist sie belegt.
    move(f.list, f.lt, offset(kRZone, 1.0f));
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Blocked);
    move(f.list, f.lt, offset(kRZone, 30.0f));
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Ready);
}

// Ruf und Boot werden nur gemerkt, die Zone bleibt Ready (das Skript sperrt bzw. öffnet).
void c1m2_locked(C1m2Run& f) {
    f.q.push(EventKind::RetrievalCalled, f.lt);
    GameEvent boat;
    boat.kind = EventKind::RetrievalBoatLanded;
    boat.pos = kRZone;
    f.q.push(boat);
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Ready);
    CHECK(f.r.call_enabled());

    // Lock: Locked ("Awaiting Retrieval"), Ruf und COM10 zu.
    restta::mission::retrieval_zone(f.q, RetrievalAction::Lock, "RZone", kRZone);
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Locked);
    CHECK(f.r.zones()[0].locked);
    CHECK(!f.r.call_enabled());
    CHECK(!f.r.zone_command_enabled());
}

// Unlock: Mitglieder in der Zone gehen sofort an Bord, je Einheit UnitRetrieved, draußen zählt herunter.
void c1m2_unlocked(C1m2Run& f) {
    CHECK_EQ(f.r.strike_team_outside(), 4);
    move(f.list, f.s1, offset(kRZone, 1.0f));
    move(f.list, f.s2, offset(kRZone, -2.0f, 1.0f));
    f.list.select(f.s1);
    take(f.q, f.cur, EventKind::UnitRetrieved);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Unlock, "RZone", kRZone);
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Open);
    CHECK(!f.r.call_enabled());
    CHECK(f.r.zone_command_enabled());
    auto got = take(f.q, f.cur, EventKind::UnitRetrieved);
    REQUIRE(got.size() == 2u);
    CHECK_EQ(got[0].unit, f.s1);
    CHECK_EQ(got[1].unit, f.s2);
    CHECK_EQ(got[0].a, 0);
    CHECK_EQ(f.r.strike_team_outside(), 2);
    CHECK_EQ(f.r.zones()[0].retrieved, 2);
    const Unit* u1 = f.list.find(f.s1);
    CHECK(u1->has(units::UnitHidden));
    CHECK(u1->has(units::UnitNoSelect));
    CHECK(u1->has(units::UnitInvulnerable));
    CHECK(!u1->selected());
    CHECK(u1->alive());
    CHECK(u1->order.kind == units::OrderKind::None);
    // Der Bug in der Zone steigt nicht ein.
    CHECK(!f.list.find(f.bug)->has(units::UnitHidden));
}

// Offen: wer jetzt hineingeht, steigt im nächsten Tick ein (4f3470 je Bild im Zustand 5), auch der Leutnant.
void c1m2_walk_in(C1m2Run& f) {
    move(f.list, f.s3, offset(kRZone, 0.5f, 0.5f));
    f.next();
    auto got = take(f.q, f.cur, EventKind::UnitRetrieved);
    REQUIRE(got.size() == 1u);
    CHECK_EQ(got[0].unit, f.s3);
    CHECK_EQ(f.r.strike_team_outside(), 1);
    move(f.list, f.lt, kRZone);
    f.next();
    CHECK_EQ(take(f.q, f.cur, EventKind::UnitRetrieved).size(), 1u);
    CHECK_EQ(f.r.strike_team_outside(), 0);
    CHECK_EQ(f.r.zones()[0].retrieved, 4);
    // Ein zweites Mal gibt es kein UnitRetrieved.
    f.next();
    CHECK(take(f.q, f.cur, EventKind::UnitRetrieved).empty());
}

// Lagen der RZone-Nachbarn der Türen im Wegnetz von C1M4 (Knoten 3306, 3509, 3486).
constexpr vec3 kRDoor{383.28f, 126.16f, 18.60f};
constexpr vec3 kT1Door{605.54f, 158.34f, 23.83f};
constexpr vec3 kT2Door{608.22f, 134.71f, 23.83f};

// Drei Zonen wie C1M4: Leutnant 300 m vor RDOOR, zwei Soldaten an T1DOOR.
struct C1m4Doors {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    UnitId lt = add_soldier(list, offset(kRDoor, 300.0f), units::UnitLeader, 36);
    UnitId s1 = add_soldier(list, offset(kT1Door, 1.0f), 0, 37);
    UnitId s2 = add_soldier(list, offset(kT1Door, -1.0f), 0, 38);
    Retrieval r{list, q};
    uint64_t cur = q.next_seq();

    void next() { step(q, r, tick); }
};

void c1m4_doors_created(C1m4Doors& f) {
    using restta::mission::kRetrievalZoneCall;
    using restta::mission::kRetrievalZoneSilent;
    restta::mission::retrieval_zone(f.q, RetrievalAction::Create, "RDOOR", kRDoor, kRetrievalZoneCall);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Create, "T1DOOR", kT1Door, kRetrievalZoneSilent);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Create, "T2DOOR", kT2Door, kRetrievalZoneSilent);
    f.next();
    REQUIRE(f.r.zones().size() == 3u);
    CHECK_EQ(f.r.zones()[1].flags, static_cast<uint32_t>(kRetrievalZoneSilent));
}

// StopTrucks: T1 und T2 aktiv. T1 belegt, T2 leer: T2 sperrt sich, T1 erst, wenn die Soldaten gehen.
void c1m4_trucks(C1m4Doors& f) {
    restta::mission::retrieval_zone(f.q, RetrievalAction::Activate, "T1DOOR", kT1Door);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Activate, "T2DOOR", kT2Door);
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Off);
    CHECK(f.r.zones()[1].state == RetrievalZoneState::Blocked);
    CHECK(f.r.zones()[2].state == RetrievalZoneState::Locked);
    CHECK_EQ(f.r.zones()[1].inside, 2);
    move(f.list, f.s1, offset(kT1Door, 0.0f, 40.0f));
    move(f.list, f.s2, offset(kT1Door, 0.0f, 45.0f));
    f.next();
    CHECK(f.r.zones()[1].state == RetrievalZoneState::Locked);
    // CargoShipsLand: offen; betretende Soldaten an einer Tür mit 0x80 steigen nicht ein.
    restta::mission::retrieval_zone(f.q, RetrievalAction::Unlock, "T1DOOR", kT1Door);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Unlock, "T2DOOR", kT2Door);
    f.next();
    CHECK(f.r.zones()[1].state == RetrievalZoneState::Open);
    move(f.list, f.s1, kT1Door);
    f.next();
    CHECK(take(f.q, f.cur, EventKind::UnitRetrieved).empty());
}

// PickupTrucksGone: Rückholzone an, Türen aus.
void c1m4_retrieval(C1m4Doors& f) {
    restta::mission::retrieval_zone(f.q, RetrievalAction::Activate, "RDOOR", kRDoor);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Deactivate, "T1DOOR", kT1Door);
    restta::mission::retrieval_zone(f.q, RetrievalAction::Deactivate, "T2DOOR", kT2Door);
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Waiting);
    CHECK(f.r.zones()[1].state == RetrievalZoneState::Off);
    CHECK(f.r.zones()[2].state == RetrievalZoneState::Off);
    CHECK(!f.r.call_enabled());
    move(f.list, f.lt, offset(kRDoor, 25.0f));
    f.next();
    CHECK(f.r.zones()[0].state == RetrievalZoneState::Ready);
    CHECK(f.r.call_enabled());
    // Ende von RetIn: Unlock, wer in der Zone steht, steigt ein; wer hineingeht auch.
    move(f.list, f.s1, offset(kRDoor, 1.0f));
    restta::mission::retrieval_zone(f.q, RetrievalAction::Unlock, "RDOOR", kRDoor);
    f.next();
    auto got = take(f.q, f.cur, EventKind::UnitRetrieved);
    REQUIRE(got.size() == 1u);
    CHECK_EQ(got[0].unit, f.s1);
    CHECK_EQ(got[0].a, 0);
    move(f.list, f.s2, kRDoor);
    move(f.list, f.lt, kRDoor);
    f.next();
    CHECK_EQ(f.r.strike_team_outside(), 0);
}

// Eine Zone, die ein Skript von mission nennt: RZone-Region im Wegnetz, Ausdehnung, Nachbarn RWall.
void check_zone_node(const restta::nav::NavMesh& nav, const char* mission, const char* note) {
    using restta::nav::NodeIndex;
    const NodeIndex n = restta::mission::retrieval_zone_node(nav, note, vec3{});
    REQUIRE(n != restta::nav::kNoIndex);
    const auto& node = nav.node(n);
    CHECK(restta::files::iequals(node.note, "RZone"));
    CHECK_EQ(static_cast<int>(node.type()), static_cast<int>(restta::nav::kTypeRegion));
    REQUIRE(node.region != restta::nav::kNoIndex);
    const auto at = nav.region_at(node.pos);
    CHECK(at.has_value() && *at == node.region);
    CHECK(restta::mission::retrieval_zone_contains(nav, n, node.pos));
    // Ausdehnung der Region und der angrenzenden RWall in der Ebene (für den Ersatzradius ohne Wegnetz).
    float reach = 0.0f;
    int walls = 0;
    for (const NodeIndex k : nav.region(node.region).corners)
        reach = std::max(reach, restta::game::units::distance_xy(nav.node(k).pos, node.pos));
    float wall_reach = 0.0f;
    for (const auto l : node.links) {
        const NodeIndex o = nav.link(l).other(n);
        if (!restta::files::iequals(nav.node(o).note, "RWall")) continue;
        ++walls;
        CHECK(restta::mission::retrieval_zone_contains(nav, n, nav.node(o).pos));
        if (nav.node(o).region == restta::nav::kNoIndex) continue;
        for (const NodeIndex k : nav.region(nav.node(o).region).corners)
            wall_reach = std::max(wall_reach, restta::game::units::distance_xy(nav.node(k).pos, node.pos));
    }
    std::printf("    %s %s: Knoten %d (%.2f, %.2f, %.2f), Region bis %.1f m, %d RWall bis %.1f m\n", mission, note,
                node.id, static_cast<double>(node.pos.x), static_cast<double>(node.pos.y),
                static_cast<double>(node.pos.z), static_cast<double>(reach), walls, static_cast<double>(wall_reach));
    CHECK(reach > 0.0f);
    // Befund: Die RZone von C1M7 ist eine große Region (Ring bis 56 m, eine Kante, keine RWall); dort steigt
    // man beim Betreten ein (Schalter 3), der Leutnant ruft nicht. Alle anderen liegen unter 10 m.
    if (std::string(mission) == "c1m7")
        CHECK(reach > Retrieval::kLeaderRange);
    else
        CHECK(reach < 10.0f);
    // 40 m neben dem Knoten liegt man nicht mehr in der Zone.
    CHECK(!restta::mission::retrieval_zone_contains(nav, n, vec3{node.pos.x + 40.0f, node.pos.y, node.pos.z}));
}

}  // namespace

TEST("mission: Rückholung C1M2, Leutnant fern, nah, Zone belegt, gesperrt, offen, Einsteigen") {
    C1m2Run f;
    c1m2_created(f);
    c1m2_waiting(f);
    c1m2_ready(f);
    c1m2_blocked(f);
    c1m2_locked(f);
    c1m2_unlocked(f);
    c1m2_walk_in(f);
}

TEST("mission: Rückholung, toter Leutnant gibt den Ruf nicht frei (ABWEICHUNG)") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    const UnitId lt = add_soldier(list, offset(kRZone, 30.0f), units::UnitLeader);
    add_soldier(list, offset(kRZone, 0.0f, 30.0f), 0, 37);
    Retrieval r(list, q);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", kRZone, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    list.find(lt)->flags |= units::UnitDead;
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Waiting);
    CHECK(!r.call_enabled());
    CHECK_EQ(r.strike_team_outside(), 1);  // nur der lebende Soldat
    // Ohne Leutnant ebenso.
    list.remove(lt);
    step(q, r, tick);
    CHECK(!r.call_enabled());
}

TEST("mission: Rückholung, Abstand des Leutnants im Raum bis 40 m, NaN gilt als nah (ORIGINAL)") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    // In der Ebene 30 m, 30 m höher: im Raum 42,4 m > 40 m (vec3_dist_sq_53c960 rechnet z mit).
    const UnitId lt = add_soldier(list, offset(kRZone, 30.0f, 0.0f, 30.0f), units::UnitLeader);
    Retrieval r(list, q);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", kRZone, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Waiting);
    // Genau 40 m (ganze Zahlen, exakt in float): noch nah (Abstand² nicht größer als 1600).
    const vec3 z2{100.0f, 200.0f, 10.0f};
    restta::mission::retrieval_zone(q, RetrievalAction::Deactivate, "RZone", kRZone);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "Z2", z2, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "Z2", z2);
    move(list, lt, vec3{124.0f, 200.0f, 42.0f});  // 24² + 32² (z) = 1600
    step(q, r, tick);
    CHECK(r.zones()[1].state == RetrievalZoneState::Ready);
    move(list, lt, vec3{124.0f, 232.0f, 10.0f});  // 24² + 32² = 1600
    step(q, r, tick);
    CHECK(r.zones()[1].state == RetrievalZoneState::Ready);
    restta::mission::retrieval_zone(q, RetrievalAction::Deactivate, "Z2", z2);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    move(list, lt, offset(kRZone, 40.5f));
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Waiting);
    // ORIGINAL: NaN im Abstand fällt durch den Vergleich "größer als" und setzt Bit 0x8.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    move(list, lt, vec3{nan, kRZone.y, kRZone.z});
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Ready);
}

TEST("mission: Rückholung, Abschalten sperrt den Ruf, erneutes Einschalten bestimmt neu (ABWEICHUNG)") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    add_soldier(list, offset(kRZone, 20.0f), units::UnitLeader);
    Retrieval r(list, q);
    uint64_t cur = q.next_seq();
    std::vector<GameEvent> st;
    const auto run = [&] {
        step(q, r, tick);
        for (const GameEvent& e : take(q, cur, EventKind::RetrievalState)) st.push_back(e);
    };
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", kRZone, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    run();
    CHECK(r.call_enabled());
    restta::mission::retrieval_zone(q, RetrievalAction::Deactivate, "RZone", kRZone);
    run();
    CHECK(r.zones()[0].state == RetrievalZoneState::Off);
    CHECK(!r.zones()[0].active);
    CHECK(!r.call_enabled());
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    run();
    CHECK(r.zones()[0].state == RetrievalZoneState::Ready);
    CHECK(r.call_enabled());
    // Zweimal Activate bei Ready: im Original bliebe der Ruf zu (4f3020 sieht keinen Wechsel), hier wieder frei.
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    run();
    CHECK(r.call_enabled());
    // Angelegt und aktiv im selben Tick: erste Meldung schon Ready; dann Off, Ready; das zweite Activate meldet nichts.
    REQUIRE(st.size() == 3u);
    CHECK_EQ(st[0].b, static_cast<int32_t>(RetrievalZoneState::Ready));
    CHECK_EQ(st[1].b, static_cast<int32_t>(RetrievalZoneState::Off));
    CHECK_EQ(st[2].b, static_cast<int32_t>(RetrievalZoneState::Ready));
}

TEST("mission: Rückholung, b = 0 ist eine Tür ohne Ruf und sperrt sich leer von selbst") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    add_soldier(list, offset(kRZone, 20.0f), units::UnitLeader);
    const UnitId s = add_soldier(list, offset(kRZone, 1.0f), 0, 37);
    Retrieval r(list, q);
    // table_add_entry_4f2a80(Knoten, 0, 0): kein Bit 0x1. Mit Soldat in der Zone belegt, ohne ihn gesperrt (0x937).
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", kRZone, 0);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Blocked);
    CHECK(!r.call_enabled());
    CHECK(!r.zone_command_enabled());
    move(list, s, offset(kRZone, 0.0f, 30.0f));
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Locked);
    CHECK(r.zones()[0].locked);
    CHECK(!r.call_enabled());
    // Einmal gesperrt (Bit 0x40) bleibt es so, auch wenn wieder jemand hineingeht.
    move(list, s, kRZone);
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Locked);
}

TEST("mission: Rückholung, offene Tür ohne 0x80 lässt betretende Einheiten gehen (vermutet, C3M3)") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    const UnitId s = add_soldier(list, offset(kRZone, 30.0f), 0, 37);
    Unit civ;
    civ.kind = UnitKind::Soldier;
    civ.side = Side::Human;
    civ.place(offset(kRZone, 0.0f, 30.0f), 0.0f);
    const UnitId c = list.add(civ);
    Retrieval r(list, q);
    uint64_t cur = q.next_seq();
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "MDoor", kRZone, 0);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "MDoor", kRZone);
    restta::mission::retrieval_zone(q, RetrievalAction::Unlock, "MDoor", kRZone);
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Open);
    move(list, c, kRZone);
    step(q, r, tick);
    auto got = take(q, cur, EventKind::UnitRetrieved);
    REQUIRE(got.size() == 1u);
    CHECK_EQ(got[0].unit, c);
    CHECK(list.find(c)->has(units::UnitHidden));
    CHECK_EQ(r.strike_team_outside(), 1);
    (void)s;
}

TEST("mission: Rückholung, drei Zonen wie C1M4 (RDOOR, T1DOOR, T2DOOR)") {
    C1m4Doors f;
    c1m4_doors_created(f);

    c1m4_trucks(f);
    c1m4_retrieval(f);
}

TEST("mission: Rückholung, gleiche Notiz an zwei Lagen: Aktion trifft die nächste Zone") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    const vec3 a{100.0f, 100.0f, 0.0f};
    const vec3 b{300.0f, 100.0f, 0.0f};
    add_soldier(list, offset(b, 20.0f), units::UnitLeader);
    Retrieval r(list, q);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", a, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "rzone", b, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZONE", offset(b, 3.0f));
    step(q, r, tick);
    CHECK(!r.zones()[0].active);
    CHECK(r.zones()[1].active);
    CHECK(r.zones()[1].state == RetrievalZoneState::Ready);
    // Ohne Lage gilt die erste Zone der Notiz; unbekannte Notiz wird übergangen.
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone");
    restta::mission::retrieval_zone(q, RetrievalAction::Lock, "Nirgends");
    step(q, r, tick);
    CHECK(r.zones()[0].active);
    CHECK(r.zones()[0].state == RetrievalZoneState::Waiting);
}

TEST("mission: Rückholung, Einsteigen beim Betreten ohne Ruf (C1M7 Schalter 3, ORIGINAL)") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    const vec3 z{1271.49f, 849.05f, 21.83f};  // C1M7 "RZone"
    add_soldier(list, offset(z, 20.0f), units::UnitLeader, 36);
    const UnitId in = add_soldier(list, offset(z, 1.0f), 0, 37);
    const UnitId out = add_soldier(list, offset(z, 0.0f, 30.0f), 0, 38);
    Retrieval r(list, q);
    uint64_t cur = q.next_seq();
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", z,
                                    restta::mission::kRetrievalZoneCall | restta::mission::kRetrievalZoneWalkIn);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", z);
    step(q, r, tick);
    // Bit 0x2: immer Zustand 1, Leutnant nah gibt keinen Ruf frei.
    CHECK(r.zones()[0].state == RetrievalZoneState::Waiting);
    CHECK(!r.call_enabled());
    step(q, r, tick);
    // ORIGINAL: Wer schon in der Zone stand, betritt sie nicht (4f2b10 wirkt nur beim Wechsel der Region).
    CHECK(take(q, cur, EventKind::UnitRetrieved).empty());
    move(list, out, z);
    step(q, r, tick);
    auto got = take(q, cur, EventKind::UnitRetrieved);
    REQUIRE(got.size() == 1u);
    CHECK_EQ(got[0].unit, out);
    // Hinaus und wieder hinein: jetzt steigt auch der erste ein.
    move(list, in, offset(z, 0.0f, -30.0f));
    step(q, r, tick);
    move(list, in, z);
    step(q, r, tick);
    got = take(q, cur, EventKind::UnitRetrieved);
    REQUIRE(got.size() == 1u);
    CHECK_EQ(got[0].unit, in);
}

TEST("mission: Rückholung, höchstens 5 Zonen (ORIGINAL), Ereignisse erst ab der Erzeugung, Hooks") {
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    // Vor der Erzeugung geschickt: nicht gelesen.
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "Alt", kRZone, 1);
    int inside_calls = 0;
    Retrieval::Hooks h;
    h.node_position = [](std::string_view note) -> std::optional<vec3> {
        if (note == "Z3") return vec3{5.0f, 6.0f, 7.0f};
        return std::nullopt;
    };
    h.inside = [&](const restta::mission::RetrievalZone&, vec3) {
        ++inside_calls;
        return false;
    };
    Retrieval r(list, q, h);
    add_soldier(list, offset(kRZone, 1.0f), units::UnitLeader);
    for (int i = 0; i < 6; ++i) {
        const std::string n = "Z" + std::to_string(i);
        restta::mission::retrieval_zone(q, RetrievalAction::Create, n,
                                        i == 3 ? vec3{} : offset(kRZone, 100.0f * static_cast<float>(i)), 1);
    }
    step(q, r, tick);
    REQUIRE(r.zones().size() == 5u);
    CHECK_EQ(r.zones()[0].note, std::string("Z0"));
    CHECK_EQ(r.zones()[3].position.x, 5.0f);  // Lage über node_position
    CHECK(inside_calls > 0);
    // Mit Einhänger zählt nur er: der Leutnant am Knoten Z0 steht nicht "in" der Zone, also Ready.
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "Z0");
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Ready);
}

TEST("mission: Rückholung, Zustände und Meldungen des Originals") {
    using restta::mission::retrieval_original_state;
    using restta::mission::retrieval_state_text;
    CHECK_EQ(retrieval_original_state(RetrievalZoneState::Off), 0);
    CHECK_EQ(retrieval_original_state(RetrievalZoneState::Ready), 3);
    CHECK_EQ(retrieval_original_state(RetrievalZoneState::Locked), 4);
    CHECK_EQ(retrieval_original_state(RetrievalZoneState::Open), 5);
    CHECK_EQ(retrieval_state_text(RetrievalZoneState::Off), -1);
    CHECK_EQ(retrieval_state_text(RetrievalZoneState::Waiting), 0x1dc);
    CHECK_EQ(retrieval_state_text(RetrievalZoneState::Blocked), 0x1dd);
    CHECK_EQ(retrieval_state_text(RetrievalZoneState::Ready), 0x1de);
    CHECK_EQ(retrieval_state_text(RetrievalZoneState::Locked), 0x1df);
    CHECK_EQ(retrieval_state_text(RetrievalZoneState::Open), 0x1e0);
}

TEST("mission: Rückholung, Debug retrieval") {
    restta::debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    const UnitId lt = add_soldier(list, offset(kRZone, 30.0f), units::UnitLeader);
    add_soldier(list, offset(kRZone, 0.0f, 30.0f), 0, 37);
    Retrieval r(list, q);
    r.register_debug(reg);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", kRZone, 1);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", kRZone);
    q.push(EventKind::RetrievalCalled, lt);
    step(q, r, tick);
    const restta::debug::Handler* h = reg.find("retrieval");
    REQUIRE(h != nullptr);
    restta::debug::Output out;
    const restta::debug::Outcome o = (*h)(restta::debug::Args{}, out);
    CHECK(o.kind() == restta::debug::Outcome::Kind::Done);
    const std::vector<std::string>& l = out.lines();
    for (const std::string& s : l) std::printf("    %s\n", s.c_str());
    REQUIRE(l.size() == 8u);
    CHECK_EQ(l[0], std::string("zonen: 1"));
    CHECK(l[1].find("zone 0: notiz=RZone lage=607.85,133.58,11.69 zustand=Ready original=3 schalter=0x1") == 0);
    CHECK_EQ(l[2], std::string("ruf_frei: ja"));
    CHECK_EQ(l[3], std::string("zone_befehl_frei: ja"));
    CHECK_EQ(l[4], std::string("draußen: 2"));
    CHECK_EQ(l[5], std::string("an_bord: 0"));
    CHECK_EQ(l[6], "gerufen: 1 (Einheit " + std::to_string(lt) + ")");
    CHECK_EQ(l[7], std::string("boot_gelandet: nein"));
}

// mit Spieldateien

TEST("mission: Rückholung, Zonen der Skripte im Wegnetz von C1M1C und C1M2 bis C1M7") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    struct Case {
        const char* mission;
        std::vector<const char*> notes;  // Notizen, die die Skripte für Zonen nennen
    };
    const std::vector<Case> cases = {
        {"c1m1c", {"RZone"}},         {"c1m2", {"RZone"}}, {"c1m3", {"RZone"}}, {"c1m4", {"RDOOR", "T1DOOR", "T2DOOR"}},
        {"c1m5", {"RDoor", "CDoor"}}, {"c1m6", {"RZone"}}, {"c1m7", {"RZone"}},
    };
    using restta::nav::NavMesh;
    for (const Case& c : cases) {
        auto nf = restta::nav::load_nav_file(fs, c.mission);
        REQUIRE(nf.ok());
        auto mesh = NavMesh::build(*nf);
        REQUIRE(mesh.ok());
        for (const char* note : c.notes) check_zone_node(*mesh, c.mission, note);
    }
}

TEST("mission: Rückholung C1M2 mit dem Wegnetz als Einhänger") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    auto nf = restta::nav::load_nav_file(fs, "c1m2");
    REQUIRE(nf.ok());
    auto mesh = restta::nav::NavMesh::build(*nf);
    REQUIRE(mesh.ok());
    const restta::nav::NodeIndex rz = restta::mission::retrieval_zone_node(*mesh, "RZone", vec3{});
    REQUIRE(rz != restta::nav::kNoIndex);
    const vec3 p = mesh->node(rz).pos;
    CHECK_NEAR(p.x, kRZone.x, 0.01f);
    CHECK_NEAR(p.y, kRZone.y, 0.01f);

    UnitList list;
    EventQueue q;
    uint64_t tick = 0;
    // Leutnant am Nachbarknoten "MDoor" (17,9 m, eigene Region), Soldat am Knoten selbst.
    const restta::nav::NodeIndex mdoor = mesh->find_by_note("MDoor");
    REQUIRE(mdoor != restta::nav::kNoIndex);
    add_soldier(list, mesh->node(mdoor).pos, units::UnitLeader, 36);
    const UnitId s = add_soldier(list, p, 0, 37);
    Retrieval::Hooks h;
    h.inside = restta::mission::retrieval_nav_inside(*mesh);
    Retrieval r(list, q, h);
    restta::mission::retrieval_zone(q, RetrievalAction::Create, "RZone", p, restta::mission::kRetrievalZoneCall);
    restta::mission::retrieval_zone(q, RetrievalAction::Activate, "RZone", p);
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Blocked);
    move(list, s, mesh->node(mdoor).pos);
    step(q, r, tick);
    CHECK(r.zones()[0].state == RetrievalZoneState::Ready);
    CHECK(r.call_enabled());
}

TEST("mission: Rückholung, Zahlen und Namen der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.f32(0x55c8b0), 1600.0f);
    CHECK_EQ(Retrieval::kLeaderRange * Retrieval::kLeaderRange, exe.f32(0x55c8b0));
    CHECK_EQ(exe.cstring(0x56ddcc), std::string("RZone"));
    CHECK_EQ(exe.cstring(0x56ed5c), std::string("RWall"));
    // table_add_entry_4f2a80: mov eax, [0x5b8684]; cmp eax, 5 (höchstens 5 Einträge, Zähler hinter der Tabelle).
    const auto code = exe.bytes(0x4f2a80, 8);
    REQUIRE(code.size() == 8u);
    const uint8_t want[8] = {0xa1, 0x84, 0x86, 0x5b, 0x00, 0x83, 0xf8, 0x05};
    for (size_t i = 0; i < 8; ++i) CHECK_EQ(static_cast<int>(code[i]), static_cast<int>(want[i]));
    CHECK_EQ(0x5b8620u + 5u * 0x14u, 0x5b8684u);
    // table_entries_update_4f2ea0 liest den Zähler ebenso (a1 84 86 5b 00).
    CHECK_EQ(exe.u32(0x4f2ea1), 0x5b8684u);
}
