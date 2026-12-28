// Tests der Nova-Bombe (game/nova_bomb.h): Legen aus dem Technikplatz, Zünder, Treffer, Mission ohne Zünder,
// Debug-Befehl; mit RESTTA_DATA Werte der Installation und der Exe. Paket w10-kapitel23. Der Weg dorthin (Technikknopf,
// Befehl, Anmarsch) steht in test_tech.cpp.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/nova_bomb.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"

#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using game::units::kNoUnit;
using game::units::Unit;
using game::units::UnitId;

namespace {

constexpr bool kWithBomb = true;

struct Bombs {
    units::UnitList list;
    EventQueue events;
    NovaBombSystem system;
    UnitId carrier = kNoUnit;
    uint64_t tick = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> bombs;  // NovaBomb
    std::vector<AreaHit> hits;
    std::vector<int> sounds;

    Bombs() : carrier(add({10, 20, 0}, kWithBomb)) {
        system.set_damage([this](units::UnitList&, EventQueue&, const AreaHit& h, uint64_t) { hits.push_back(h); });
        system.set_sound([this](int effect, vec3) { sounds.push_back(effect); });
    }
    UnitId add(vec3 pos, bool bomb = false) {
        Unit u;
        u.place(pos, 0);
        if (bomb) u.tech[1].type = kNovaBombType;
        return list.add(u);
    }
    void collect() {
        events.read(cursor, [&](const GameEvent& e) {
            if (e.kind == EventKind::NovaBomb) bombs.push_back(e);
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            system.tick(list, events, tick);
            collect();
        }
    }
    bool lay(UnitId who) {
        events.begin_tick(tick);
        const bool ok = system.lay(list, events, who, tick);
        collect();
        return ok;
    }
    void signal(std::string_view text, int32_t a, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        e.a = a;
        e.unit = unit;
        events.push(std::move(e));
    }
    int count(int32_t what) const {
        int n = 0;
        for (const GameEvent& e : bombs) n += e.b == what ? 1 : 0;
        return n;
    }
};

}  // namespace

TEST("game: Nova-Bombe wird am Ort des Trägers gelegt und zündet nach 5 s mit Treffern im Umkreis") {
    Bombs g;
    const UnitId near_id = g.add({13, 24, 0});
    const UnitId far_id = g.add({10, 20 + kNovaBombRadius + 1, 0});
    const UnitId dead = g.add({11, 20, 0});
    g.list.find(dead)->flags |= units::UnitDead;
    CHECK(g.lay(g.carrier));
    CHECK(g.list.find(g.carrier)->tech[1].used);
    CHECK_EQ(nova_bombs_carried(*g.list.find(g.carrier)), 0);
    CHECK(!g.lay(g.carrier));  // one item, one bomb
    REQUIRE(g.bombs.size() == 1);
    CHECK_EQ(g.bombs[0].unit, g.carrier);
    CHECK_EQ(g.bombs[0].a, static_cast<int32_t>(kNovaBombType));
    CHECK_EQ(g.bombs[0].b, kNovaBombLaid);
    CHECK(g.bombs[0].pos == vec3(10, 20, 0));
    // Der Träger läuft weg; die Bombe bleibt, wo sie liegt.
    g.list.find(g.carrier)->position = {200, 20, 0};
    g.step(static_cast<int>(kNovaBombFuseTicks) - 1);
    CHECK_EQ(g.system.detonated(), 0);
    CHECK_EQ(g.system.pending().size(), 1u);
    g.step();
    CHECK_EQ(g.system.detonated(), 1);
    REQUIRE(g.bombs.size() == 2);
    CHECK_EQ(g.bombs[1].b, kNovaBombDetonated);
    CHECK(g.bombs[1].pos == vec3(10, 20, 0));
    REQUIRE(g.sounds.size() == 1);
    CHECK_EQ(g.sounds[0], kNovaBombSound);
    // Treffer: der Nahe (3-4-0 m, dazu 2 m Höhe), nicht der Ferne und nicht der Tote; der Träger ist 190 m weg.
    REQUIRE(g.hits.size() == 1);
    CHECK_EQ(g.hits[0].target, near_id);
    CHECK(g.hits[0].target != far_id);
    CHECK_EQ(g.hits[0].owner, g.carrier);
    CHECK_NEAR(g.hits[0].distance, std::sqrt(9.0 + 16.0 + 4.0), 1e-4);
    CHECK_NEAR(length(g.hits[0].direction), 1.0, 1e-4);
    g.step(300);
    CHECK_EQ(g.system.detonated(), 1);
}

TEST("game: Nova-Bombe nur aus einem unbenutzten Technikplatz eines lebenden Soldaten") {
    Bombs g;
    Unit& u = *g.list.find(g.carrier);
    u.tech[0].type = kNovaBombType;
    CHECK_EQ(nova_bombs_carried(u), 2);
    CHECK(g.lay(g.carrier));
    CHECK(g.lay(g.carrier));
    CHECK(!g.lay(g.carrier));
    CHECK_EQ(g.system.laid(), 2);
    CHECK(!g.lay(g.add({0, 0, 0})));
    CHECK(!g.lay(kNoUnit));
}

TEST("game: Nova-Bombe in einer Mission ohne Zünder (C3M7) bleibt liegen") {
    Bombs g;
    g.signal(kSignalNovaBombHold, 1);  // vom Skript in Create
    g.step();
    CHECK(g.system.held());
    CHECK(g.lay(g.carrier));
    g.step(static_cast<int>(kNovaBombFuseTicks) * 2);
    CHECK_EQ(g.count(kNovaBombLaid), 1);
    CHECK_EQ(g.count(kNovaBombDetonated), 0);
    CHECK(g.hits.empty());
}

TEST("game: Nova-Bombe, Debug-Befehl nova") {
    debug::Registry registry;  // vor dem angemeldeten Objekt
    Bombs g;
    g.system.register_debug(registry);
    CHECK(g.lay(g.carrier));
    const debug::Handler* h = registry.find("nova");
    REQUIRE(h != nullptr);
    debug::Output out;
    CHECK((*h)(debug::Args{}, out).kind() == debug::Outcome::Kind::Done);
    REQUIRE(out.lines().size() >= 5);
    CHECK_EQ(out.lines()[0], std::string("nova_gelegt: 1"));
    CHECK_EQ(out.lines()[1], std::string("nova_gezündet: 0"));
    CHECK_EQ(out.lines()[2], std::string("nova_zünder: an"));
    CHECK_EQ(out.lines()[3], std::string("nova_offen: 1"));
    CHECK(out.lines()[4].rfind("nova_bombe: träger=", 0) == 0);
}

TEST("game: Nova-Bombe, Werte der Installation und der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto attr = units::load_db_attr(fs);
    REQUIRE(attr.ok());
    const units::AttrRecord& r = (*attr)[kNovaBombType];
    CHECK_EQ(r.stats.hp, 0.0f);  // fn_4a5280 rechnet damit keinen Schaden
    CHECK_EQ(r.stats.arm, 0.0f);
    CHECK_EQ(r.stats.range, kNovaBombRadius);
    CHECK((r.flags & units::kFlagWeapon) != 0);
    CHECK(std::string_view(units::type_table()[static_cast<size_t>(kNovaBombType)].name) ==
          "ST_UNIT_TYPE_TECH_NOVABOMB");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // In fn_4642e0: push 5000 (Zeitgeber), push 0x2b6 (Ton), push 0x930 mit push 0xc4 (an die Missionssteuerung).
    const auto pushes = [&](uint32_t value) {
        for (uint32_t a = 0x4642e0; a < 0x4642e0 + 1764 - 5; ++a)
            if ((exe.u32(a) & 0xff) == 0x68 && exe.u32(a + 1) == value) return true;
        return false;
    };
    CHECK(pushes(5000));
    CHECK(pushes(kNovaBombSound));
    CHECK(pushes(0x930));
    CHECK(pushes(kNovaBombType));
    CHECK_EQ(exe.f32(0x55c358), kNovaBombHeight);
}
