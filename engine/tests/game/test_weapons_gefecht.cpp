// Gefecht aus der Nähe (w9-gefecht): echte Systeme WeaponSystem, ProjectileSystem und BugAi auf einer UnitList.
// Krieger gegen Soldaten, Schadensmeldung (0x219), Sonderwaffen (first_entry_type_in_set_42cfa0), Waffenwechsel,
// Anhalten zum Kämpfen (dispatch_by_mode64_429e90) und der Fall ENDGAME (Strike-Team auf einem Wanzenloch). Die
// Bewegung gehört mission/move; hier läuft nur ein Ersatz, der Aufträge Move abfährt und Hüllkreise trennt.
#include "test.h"

#include "ai/bug_ai.h"
#include "core/files.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "weapon_test_support.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kWarrior = 26;
constexpr TypeId kClaw = 148;
constexpr TypeId kRifle = 190;
constexpr TypeId kLauncher = 160;
constexpr TypeId kBughole = 34;
constexpr TypeId kRocketLauncher = 170;
constexpr float kWarriorSpeed = 13.9f;  // SPD 50 mal 0,2777778

// Soldat, Krieger mit Klaue, Smart Rifle mit Munition.
void add_soldier_and_warrior(AttrTable& t) {
    AttrRecord& mi = attr_row(t, kSoldier);
    mi.stats.acc = 20;
    mi.stats.range = 80;
    mi.stats.size = 1.1f;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran;
    AttrRecord& w = attr_row(t, kWarrior);
    w.stats.hp = 35;
    w.stats.arm = 30;
    w.stats.size = 1.4f;
    w.flags = kFlagArachnid;
    w.links = {kClaw};
    AttrRecord& c = attr_row(t, kClaw);
    c.flags = kFlagWeapon;
    c.stats.hp = -8;
    c.stats.arm = -8;
    c.stats.range = 2;
    c.stats.spd = 0.5f;
    c.stats.size = 1.2f;
    c.stats.ammo = -1;
    add_smart_rifle(t);
    AttrRecord& bullets = attr_row(t, kSmartRifleBullets);
    bullets.flags = kFlagAmmo;
    bullets.stats.ammo = 150;
}

// Granatwerfer und Raketenwerfer mit Munition und Geschoss.
void add_launchers(AttrTable& t) {
    AttrRecord& gl = attr_row(t, kLauncher);
    gl.flags = kFlagPlayerItem | kFlagWeapon;
    gl.stats.range = 80;
    gl.stats.spd = 0.5f;
    gl.stats.ammo = -1;
    gl.num_clips = 4;
    gl.links = {2};
    AttrRecord& ga = attr_row(t, 2);
    ga.flags = kFlagAmmo;
    ga.stats.ammo = 2;
    ga.links = {80};
    AttrRecord& gr = attr_row(t, 80);
    gr.flags = kFlagProjectile | kFlagInstantDamage;
    gr.stats.hp = -50;
    gr.stats.arm = -30;
    gr.stats.range = 15;
    gr.stats.spd = 40;
    AttrRecord& rl = attr_row(t, kRocketLauncher);
    rl.flags = kFlagPlayerItem | kFlagWeapon;
    rl.stats.range = 150;
    rl.stats.spd = 0.33f;
    rl.stats.ammo = -1;
    rl.num_clips = 5;
    rl.links = {4};
    AttrRecord& ra = attr_row(t, 4);
    ra.flags = kFlagAmmo;
    ra.stats.ammo = 2;
    ra.links = {83};
    AttrRecord& rocket = attr_row(t, 83);
    rocket.flags = kFlagProjectile | kFlagInstantDamage;
    rocket.stats.hp = -95;
    rocket.stats.arm = -80;
    rocket.stats.range = 7;
    rocket.stats.spd = 150;
}

// Zahlen wie st_db_attr.txt (der Datentest unten nimmt die Datei selbst).
AttrTable make_attr() {
    AttrTable t;
    add_soldier_and_warrior(t);
    add_launchers(t);
    attr_row(t, kBughole).stats.hp = 150;
    return t;
}

struct Fight {
    AttrTable attr;
    WeaponMods mods;
    TypeCatalog catalog{type_table()};
    MsvcRand rng{1};
    ProjectileSystem proj;
    WeaponSystem weapons;
    ai::BugAi bugs;
    UnitList units;
    EventQueue events;
    FrameClock clock;
    uint64_t tick = 0;
    std::vector<GameEvent> log;
    uint64_t cursor = 0;
    std::vector<float> claw_distances;  // Abstand der Lagen bei jedem Klauentreffer

    explicit Fight(AttrTable a = make_attr(), WeaponMods m = {})
        : attr(std::move(a)),
          mods(std::move(m)),
          proj(attr, mods),
          weapons({catalog, attr, mods, rng, proj}),
          bugs(rng) {}

    UnitId add(const UnitSpec& spec) { return units.add(make_unit(spec)); }
    UnitId soldier(vec3 pos, std::vector<TypeId> list = {kRifle}, float health = 50.0f) {
        const UnitId id = add({kSoldier, UnitKind::Soldier, Side::Human, pos, health, 1.1f});
        weapons.equip(*units.find(id), list);
        return id;
    }
    UnitId warrior(vec3 pos) {
        const UnitId id = add({kWarrior, UnitKind::Bug, Side::Computer, pos, 35.0f, 1.4f});
        weapons.equip(*units.find(id));
        return id;
    }
    // Bug mit den Werten seiner Attributzeile (Gesundheit, Größe, Tempo in km/h).
    UnitId bug(TypeId type, vec3 pos) {
        const AttrRecord& r = attr[type];
        const UnitId id = add({type, UnitKind::Bug, Side::Computer, pos, r.stats.hp, r.stats.size});
        at(id).max_speed = r.stats.spd * 0.2777778f;
        at(id).yaw = 3.14159265f;
        weapons.equip(*units.find(id));
        return id;
    }
    Unit& at(UnitId id) { return *units.find(id); }

    // Ersatz der Bewegung: Move-Aufträge der Bugs und nicht angehaltener Soldaten abfahren, nie näher als die Summe der
    // Radien an eine andere lebende Einheit (so trennt mission/move).
    void move(float dt) {
        units.for_each([&](Unit& u) {
            if (!u.alive() || u.order.kind != OrderKind::Move || weapons.halted(u.id)) return;
            const float speed = u.max_speed > 0.0f ? u.max_speed : u.kind == UnitKind::Bug ? kWarriorSpeed : 8.0f;
            vec3 d = u.order.point - u.position;
            d.z = 0.0f;
            const float len = length(d);
            if (len < 0.05f) {
                u.order.kind = OrderKind::None;
                return;
            }
            const vec3 next = u.position + d / len * std::min(speed * dt, len);
            bool taken = false;
            units.for_each([&](const Unit& o) {
                if (o.id != u.id && o.alive() && distance_xy(next, o.position) < u.radius + o.radius &&
                    distance_xy(next, o.position) < distance_xy(u.position, o.position))
                    taken = true;
            });
            if (taken) return;
            u.position = next;
            u.yaw = std::atan2(d.y, d.x);
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            const FrameTime& t = clock.time();
            move(static_cast<float>(t.seconds_avg));  // Phase A
            proj.tick(units, events, t, tick);
            bugs.tick(units, events, t, tick);     // Phase B
            weapons.tick(units, events, t, tick);  // Phase C
            events.read(cursor, [this](const GameEvent& e) {
                log.push_back(e);
                if (e.kind == EventKind::UnitDamaged && e.a == kClaw)
                    claw_distances.push_back(distance(units.find(e.unit)->position, units.find(e.other)->position));
            });
        }
    }
    int alive(Side side) const {
        int n = 0;
        units.for_each([&](const Unit& u) { n += u.side == side && u.alive(); });
        return n;
    }
    int fired(UnitId who, TypeId weapon) const {
        int n = 0;
        for (const GameEvent& e : log) n += e.kind == EventKind::WeaponFired && e.unit == who && e.b == weapon;
        return n;
    }
    // Läuft, bis keine Einheit der Partei Computer mehr lebt; höchstens n Ticks.
    bool until_no_enemy(int n) {
        for (int i = 0; i < n && alive(Side::Computer) > 0; ++i) step();
        return alive(Side::Computer) == 0;
    }
};

// Drei Krieger stürmen aus 14 m auf einen Trupp von sechs Soldaten (zwei versetzte Reihen).
void charge(Fight& f) {
    for (int i = 0; i < 6; ++i) {
        const int row = i / 3, column = i % 3;
        f.soldier(
            {static_cast<float>(-row) * 3.0f, static_cast<float>(column) * 3.0f - 3.0f + (row ? 1.5f : 0.0f), 0.0f});
    }
    f.warrior({14, -4, 0});
    f.warrior({14, 0, 0});
    f.warrior({14, 4, 0});
}

}  // namespace

// ABWEICHUNG vom Auftrag der Welle 9 ("zwei Soldaten"): Mit den Zahlen der Installation gewinnen zwei Soldaten gegen
// drei Krieger nie (Krieger 30 Panzerung und 35 Gesundheit, Smart Rifle 0,6 je Treffer bei 60 % Trefferchance, also
// rund 15 s je Krieger und Soldat; die Klaue macht 16 alle 2,8 s, ein Soldat mit 50 Gesundheit fällt nach rund 9 s).
// Das Spiel entscheidet das über die Zahl der Gewehre; geprüft wird darum ein Trupp von sechs.
TEST("game: Gefecht drei Krieger gegen sechs Soldaten aus der Nähe") {
    Fight f;
    charge(f);
    REQUIRE(f.until_no_enemy(600));
    CHECK(f.alive(Side::Human) >= 4);
    // Kein Krieger steht auf seinem Opfer: Er hält an, sobald die Klaue reicht (1,2 + 2 + 1,1 = 4,3 m).
    CHECK(f.weapons.counters().melee > 0);
    REQUIRE(!f.claw_distances.empty());
    for (const float d : f.claw_distances) {
        CHECK(d > 2.4f);
        CHECK(d < 4.35f);
    }
}

TEST("game: Gefecht mit den Werten der Installation") {
    auto [attr, mods] = load_installed_weapon_data();
    CHECK_NEAR(attr.value()[kClaw].stats.hp, -8.0f, 0.0f);
    CHECK_NEAR(attr.value()[kWarrior].stats.hp, 35.0f, 0.0f);
    CHECK_NEAR(attr.value()[kWarrior].stats.arm, 30.0f, 0.0f);
    Fight f(attr.value(), mods.value());
    charge(f);
    REQUIRE(f.until_no_enemy(600));
    CHECK(f.alive(Side::Human) >= 4);
    // Klaue des Kriegers aus der Datei: 1,2 + 2 m ab dem Träger.
    CHECK_NEAR(f.weapons.make_weapon(kClaw).range, 3.2f, 1e-5f);
}

TEST("game: Gefecht Treffer setzen last_attacker, Ausrüsten setzt max_ammo") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    CHECK_EQ(f.at(s).weapons[0].max_ammo, 750);
    CHECK_EQ(f.at(s).last_attacker, kNoUnit);
    const UnitId w = f.warrior({4, 0, 0});
    f.step(25);  // Treffer der Klaue 0,65 s nach Beginn des Angriffs
    CHECK_EQ(f.at(s).last_attacker, w);
    CHECK_EQ(f.at(w).last_attacker, s);
    CHECK(f.at(s).last_hit_tick > 0u);
    CHECK(f.at(w).last_hit_tick > 0u);
    CHECK(f.at(s).weapons[0].ammo < f.at(s).weapons[0].max_ammo);
    CHECK_EQ(f.at(s).weapons[0].max_ammo, 750);
    CHECK_EQ(f.at(w).weapons[0].max_ammo, -1);
}

TEST("game: Gefecht Granatwerfer feuert nie von selbst, getroffen greift der Träger zum Gewehr") {
    Fight f;
    const UnitId lead = f.soldier({0, 0, 0}, {kLauncher, kRifle}, 139.0f);
    // Ein Krieger neben einem Kameraden, 20 m entfernt: Das Original prüft keine Kameraden neben dem Ziel, es feuert
    // Granaten nur auf Befehl (cmd_target_step_4241d0).
    const UnitId friendly = f.soldier({22, 3, 0}, {}, 139.0f);
    const UnitId w = f.warrior({23, 0, 0});
    f.at(w).flags |= UnitScripted;  // steht still
    f.step(90);
    CHECK_EQ(f.fired(lead, kLauncher), 0);
    CHECK_EQ(f.proj.projectiles().size(), 0u);
    CHECK_NEAR(f.at(friendly).health, 139.0f, 0.0f);
    CHECK_EQ(WeaponSystem::active_slot(f.at(lead)), 0);
    // Treffer (Nachricht 0x219): Wechsel auf das Gewehr in Platz 1, solange das Ziel bleibt.
    f.proj.apply_damage(f.units, f.events, kClaw, w, f.at(w).position, f.at(lead), 0.0f, f.at(lead).position, {1, 0, 0},
                        1.0f / 30.0f, f.tick);
    f.step(30);
    CHECK_EQ(f.at(lead).active_weapon, 1);
    CHECK(f.fired(lead, kRifle) > 0);
    CHECK_EQ(f.fired(lead, kLauncher), 0);
    // Ziel weg: die alte Waffe kommt zurück.
    f.at(w).flags |= UnitDead;
    f.step(2);
    CHECK_EQ(f.at(lead).active_weapon, 0);
    CHECK(f.weapons.counters().switches >= 2u);
}

TEST("game: Gefecht Befehl mit Granatwerfer ist ein Schuss, Berserker nimmt das Gewehr") {
    Fight f;
    const UnitId lead = f.soldier({0, 0, 0}, {kLauncher, kRifle});
    const UnitId hole = f.add({kBughole, UnitKind::Structure, Side::Computer, {20, 0, 0}, 150.0f, 5.0f});
    f.at(lead).order.kind = OrderKind::Attack;
    f.at(lead).order.target = hole;
    f.step(150);
    CHECK_EQ(f.fired(lead, kLauncher), 1);
    CHECK(f.at(lead).order.kind == OrderKind::None);
    f.at(lead).behaviour = Behaviour::Berserk;
    f.step(30);
    CHECK_EQ(f.at(lead).active_weapon, 1);
    CHECK(f.fired(lead, kRifle) > 0);
}

TEST("game: Gefecht leere Waffe wechselt auf die nächste mit Munition") {
    AttrTable a = make_attr();
    a.rows[7].stats.ammo = 1;  // 5 Magazine zu einem Schuss
    Fight f(std::move(a));
    const UnitId s = f.soldier({0, 0, 0}, {kRifle, kRifle});
    f.add({kBughole, UnitKind::Structure, Side::Computer, {20, 0, 0}, 150.0f, 5.0f});
    f.step(90);
    CHECK_EQ(f.at(s).active_weapon, 1);
    CHECK_EQ(f.at(s).weapons[0].ammo, 0);
    CHECK_EQ(f.at(s).weapons[0].max_ammo, 5);
}

TEST("game: Gefecht Soldat unterwegs bleibt zum Kämpfen stehen") {
    struct Case {
        Behaviour mode;
        float dist;
        bool hit;
        bool halts;
    };
    // dispatch_by_mode64_429e90: Tarnung und Normal nur nach einem Treffer, Angriffslust unter 12 m, Berserker nie.
    const Case cases[] = {
        {Behaviour::Normal, 10.0f, false, false},    {Behaviour::Normal, 10.0f, true, true},
        {Behaviour::Aggressive, 10.0f, false, true}, {Behaviour::Aggressive, 20.0f, true, false},
        {Behaviour::Berserk, 10.0f, true, false},    {Behaviour::Stealth, 6.0f, true, true},
    };
    for (const Case& c : cases) {
        Fight f;
        const UnitId s = f.soldier({0, 0, 0});
        f.at(s).behaviour = c.mode;
        const UnitId w = f.warrior({c.dist, 0, 0});
        f.at(w).flags |= UnitScripted;
        f.at(s).order.kind = OrderKind::Move;
        f.at(s).order.point = {-100, 0, 0};
        f.step(1);
        if (c.hit)
            f.proj.apply_damage(f.units, f.events, kClaw, w, f.at(w).position, f.at(s), 0.0f, f.at(s).position,
                                {1, 0, 0}, 1.0f / 30.0f, f.tick);
        f.step(1);
        CHECK_EQ(f.weapons.halted(s), c.halts);
        CHECK_EQ(f.at(s).state == UnitState::Attacking, c.halts);
        CHECK(f.at(s).order.kind == OrderKind::Move);  // der Auftrag bleibt
    }
    // Ist das Ziel tot, läuft er weiter.
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    f.at(s).behaviour = Behaviour::Aggressive;
    const UnitId w = f.warrior({10, 0, 0});
    f.at(w).flags |= UnitScripted;
    f.at(s).order.kind = OrderKind::Move;
    f.at(s).order.point = {-100, 0, 0};
    f.step(3);
    CHECK(f.weapons.halted(s));
    f.at(w).flags |= UnitDead;
    f.step(3);
    CHECK(!f.weapons.halted(s));
    CHECK(f.at(s).state != UnitState::Attacking);
    CHECK(f.at(s).position.x < 0.0f);
}

TEST("game: Gefecht ENDGAME, Strike-Team auf einem Wanzenloch") {
    // Durchlauf Welle 8: "Schaden 592" bei 0 Toten sind 592 Schadensereignisse (app/sweep zählt Ereignisse). ENDGAME
    // stellt das Strike-Team an den Knoten H_1 (13.25 e), dort liegt das Wanzenloch H_1: Die Gewehre beschießen es
    // (Ziel ohne Befehl, cmd_allowed_for_type_429d40). Niemand im Team nimmt Schaden, Sonderwaffen schweigen.
    Fight f;
    const UnitId hole = f.add({kBughole, UnitKind::Structure, Side::Computer, {0, 0, 0}, 150.0f, 5.0f});
    std::vector<UnitId> team;
    team.push_back(f.soldier({0, 0, 0}, {kLauncher}, 139.0f));
    for (int i = 1; i < 8; ++i) {
        const int row = i / 4 + 1;
        team.push_back(f.soldier({static_cast<float>(i % 4) * 2.5f - 4.0f, -static_cast<float>(row) * 2.5f, 0}));
    }
    f.step(300);
    CHECK(f.at(hole).health < 150.0f);
    CHECK_EQ(f.proj.projectiles().size(), 0u);
    for (const GameEvent& e : f.log)
        if (e.kind == EventKind::UnitDamaged) CHECK_EQ(e.unit, hole);
    CHECK_EQ(f.fired(team[0], kLauncher), 0);
}

TEST("game: Gefecht Rakete nur auf Befehl, ab 30 m, zwei Raketen zerstören ein Wanzenloch") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, {kRocketLauncher});
    const UnitId hole = f.add({kBughole, UnitKind::Structure, Side::Computer, {45, 0, 0}, 150.0f, 5.0f});
    CHECK_NEAR(f.at(s).weapons[0].min_range, 30.0f, 0.0f);
    CHECK_NEAR(f.weapons.make_weapon(172).min_range, 50.0f, 0.0f);
    f.step(120);
    CHECK_EQ(f.fired(s, kRocketLauncher), 0);
    for (int shot = 1; shot <= 2; ++shot) {
        f.at(s).order.kind = OrderKind::Attack;
        f.at(s).order.target = hole;
        f.step(120);  // Takt 1 / 0,33 = 3 s, Flug 45 m mit 41,7 m/s
        CHECK_EQ(f.fired(s, kRocketLauncher), shot);
    }
    CHECK(!f.at(hole).alive());
    CHECK_NEAR(f.at(s).health, 50.0f, 0.0f);
    // Unter 30 m kein Schuss (zu nah).
    const UnitId near_hole = f.add({kBughole, UnitKind::Structure, Side::Computer, {20, 0, 0}, 150.0f, 5.0f});
    f.at(s).order.kind = OrderKind::Attack;
    f.at(s).order.target = near_hole;
    f.step(120);
    CHECK_EQ(f.fired(s, kRocketLauncher), 2);
}

// Messreihe des Pakets w10-gefecht-original (Tabelle im Bericht): sechs Infanteristen (Typ 122, Smart Rifle,
// Angriffslust) gegen sechs Bugs einer Art, je Saat 1 bis 13. Ausgabe je Saat: tote Soldaten, tote Bugs, Dauer.
TEST("game: Gefecht Saatreihe sechs gegen sechs mit den Werten der Installation") {
    auto [attr, mods] = load_installed_weapon_data();
    struct Kind {
        const char* name;
        TypeId type;
        float distance;
    };
    const Kind kinds[] = {{"Krieger", 26, 25.0f}, {"Hopper", 19, 25.0f}, {"Spucker", 24, 28.0f}};
    for (const Kind& k : kinds) {
        int dead_total = 0, bugs_total = 0, won = 0;
        std::printf("    %s: Saat tote_Soldaten tote_Bugs Dauer_s\n", k.name);
        for (uint32_t seed = 1; seed <= 13; ++seed) {
            Fight f(attr.value(), mods.value());
            f.rng.seed(seed);
            for (int i = 0; i < 6; ++i) {
                const UnitId s = f.soldier({0.0f, static_cast<float>(i) * 3.0f - 7.5f, 0.0f});
                f.at(s).behaviour = Behaviour::Aggressive;
                f.bug(k.type, {k.distance, static_cast<float>(i) * 4.0f - 10.0f, 0.0f});
            }
            int ticks = 0;
            while (ticks < 3600 && f.alive(Side::Human) > 0 && f.alive(Side::Computer) > 0) {
                f.step();
                ++ticks;
            }
            const int dead = 6 - f.alive(Side::Human), killed = 6 - f.alive(Side::Computer);
            dead_total += dead;
            bugs_total += killed;
            won += f.alive(Side::Computer) == 0;
            std::printf("    %s %2u %d %d %.1f\n", k.name, seed, dead, killed, static_cast<double>(ticks) / 30.0);
        }
        std::printf("    %s Summe: %d tote Soldaten, %d tote Bugs, %d von 13 Saaten alle Bugs tot\n", k.name,
                    dead_total, bugs_total, won);
        CHECK(dead_total + bugs_total > 0);
    }
}

TEST("weapons: a possessed soldier does not fire") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    f.at(s).possessed = true;
    f.warrior({12, 0, 0});
    f.step(60);
    CHECK_EQ(f.fired(s, kRifle), 0);
    f.at(s).possessed = false;
    f.step(60);
    CHECK(f.fired(s, kRifle) > 0);
}

TEST("game: attack-move fights the bugs on the way and reaches the target") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    f.at(s).behaviour = Behaviour::Normal;  // a plain move stops only after being hit
    const UnitId w = f.warrior({10, 0, 0});
    f.at(w).flags |= UnitScripted;
    f.at(s).order.kind = OrderKind::Move;
    f.at(s).order.point = {20, 0, 0};
    f.at(s).order.attack_move = true;
    f.step(2);
    CHECK(f.weapons.halted(s));
    CHECK_NEAR(f.at(s).position.x, 0.0, 0.5);
    f.step(600);
    CHECK(!f.at(w).alive());
    CHECK(f.at(s).alive());
    CHECK_NEAR(f.at(s).position.x, 20.0, 0.1);
}
