// Tests for the medevac of the medic and the time limit of the fallen (game/medevac.h).
#include "test.h"

#include "game/medevac.h"

#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using units::Unit;
using units::UnitId;

namespace {

constexpr units::TypeId kMedic = 120, kSoldier = 122;
constexpr double kTick = 0.5;
constexpr int kBoatTicks = 30;   // 15 s
constexpr int kLimitTicks = 60;  // 30 s

struct World {
    units::UnitList units;
    EventQueue events;
    MedevacSystem sys;
    std::vector<int> voices;
    std::vector<GameEvent> sequences;
    uint64_t tick = 0, cursor = 0;
    UnitId medic = add(kMedic, 54);
    UnitId body = add(kSoldier, 40);

    explicit World(int supply = 3) : sys(supply) {
        sys.set_voice([this](int entry) { voices.push_back(entry); });
        at(body).position = {10.0f, 20.0f, 0.0f};
        kill(body);
    }
    UnitId add(units::TypeId type, int32_t place) {
        Unit u;
        u.type = type;
        u.side = units::Side::Human;
        u.platoon_slot = place;
        return units.add(u);
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void kill(UnitId id) { at(id).flags |= units::UnitDead; }
    void run() {
        sys.tick(units, events, kTick);
        events.read(cursor, [this](const GameEvent& e) {
            if (e.kind == EventKind::SequenceStart) sequences.push_back(e);
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            run();
        }
    }
    // Ctrl+H and a click on the body.
    void call(UnitId target) {
        events.begin_tick(++tick);
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = medic;
        e.other = target;
        e.a = kSpecialMedevac;
        e.b = 1;
        events.push(e);
        run();
    }
    void doors_close(vec3 where) {
        events.begin_tick(++tick);
        GameEvent e;
        e.kind = EventKind::SequenceMessage;
        e.a = kMedevacPickupMessage;
        e.pos = where;
        events.push(e);
        run();
    }
    Fate fate(UnitId id) const { return sys.fallen().at(id).fate; }
};

}  // namespace

TEST("medevac: only the medic calls, the soldier is saved with the click") {
    CHECK(calls_medevac(120));
    CHECK(calls_medevac(121));
    CHECK(!calls_medevac(122));
    World w;
    w.call(w.body);
    CHECK(w.fate(w.body) == Fate::Evacuated);
    CHECK(w.at(w.body).credit.evacuated);
    CHECK_EQ(w.sys.supply(), 2);
    CHECK_EQ(w.at(w.medic).credit.experience, kMedevacExperience);
    CHECK(w.voices == std::vector<int>{kMedevacVoiceComing});
}

TEST("medevac: the boat starts 15 s later at the body and takes him in when its door closes") {
    World w;
    w.call(w.body);
    w.step(kBoatTicks - 1);
    CHECK(w.sequences.empty());
    w.step(2);
    REQUIRE(w.sequences.size() == 1);
    CHECK_EQ(w.sequences.front().text, std::string(kMedevacSequencePath));
    CHECK_NEAR(w.sequences.front().pos.y, 20.0f, 1e-5f);
    CHECK(!w.at(w.body).has(units::UnitHidden));
    w.doors_close({10.0f, 21.0f, 0.0f});
    CHECK(w.at(w.body).has(units::UnitHidden));
    w.step(kLimitTicks);
    CHECK_EQ(w.sequences.size(), size_t{1});
    CHECK(w.fate(w.body) == Fate::Evacuated);
}

TEST("medevac: with two boats in the air each takes in its own body") {
    World w;
    const UnitId second = w.add(kSoldier, 41);
    w.at(second).position = {90.0f, 20.0f, 0.0f};
    w.kill(second);
    w.call(w.body);
    w.call(second);
    w.step(kBoatTicks + 1);
    CHECK_EQ(w.sequences.size(), size_t{2});
    w.doors_close({90.0f, 20.0f, 0.0f});
    CHECK(w.at(second).has(units::UnitHidden));
    CHECK(!w.at(w.body).has(units::UnitHidden));
}

TEST("medevac: the living, the evacuated and the lost cost no boat") {
    World w;
    const UnitId alive = w.add(kSoldier, 42);
    w.call(alive);
    CHECK_EQ(w.sys.supply(), 3);
    w.call(w.body);
    w.call(w.body);
    CHECK_EQ(w.sys.supply(), 2);
    const UnitId late = w.add(kSoldier, 43);
    w.kill(late);
    w.step(kLimitTicks + 1);
    CHECK(w.fate(late) == Fate::Lost);
    w.call(late);
    CHECK(!w.at(late).credit.evacuated);
    CHECK_EQ(w.sys.supply(), 2);
}

TEST("medevac: the limit ends at once without a boat or without a living medic") {
    World none(0);
    none.step();
    CHECK(none.fate(none.body) == Fate::Lost);
    none.call(units::kNoUnit);
    CHECK(none.voices == std::vector<int>{kMedevacVoiceNone});

    World w;
    w.step(kLimitTicks / 2);
    CHECK(w.fate(w.body) == Fate::Waiting);
    CHECK_NEAR(w.sys.fallen().at(w.body).left, kFallenSeconds / 2.0, 1e-6);
    w.kill(w.medic);
    w.step();
    CHECK(w.fate(w.body) == Fate::Lost);
}

TEST("medevac: a mod calls the boat through the first living medic") {
    World w(1);
    w.step();
    CHECK(!w.sys.call(w.units, w.medic));  // alive, not waiting
    CHECK(w.sys.call(w.units, w.body));
    CHECK_EQ(w.sys.supply(), 0);
    CHECK(w.fate(w.body) == Fate::Evacuated);
    CHECK(!w.sys.call(w.units, w.body));  // none left
}
