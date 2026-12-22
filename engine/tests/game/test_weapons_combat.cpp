// Tests für die Waffen der Welle 8 (w8-waffen) außer dem Fang: Geschosstyp an den Klappzielen (C1M1B, 0x473b10),
// Granate im Bogen ohne Treffer an den eigenen Leuten (Befund C3M4, 0x453ec0), Plasma-Bug ohne Schaden (0x45c490,
// 0x456710), Wanzenloch als Ziel ohne Befehl (target_find_nearest_423260, cmd_allowed_for_type_429d40). Erfundene
// Attributzeilen nach dem Muster von st_db_attr.txt, dazu Datentests mit den Werten der Installation (RESTTA_DATA).
#include "test.h"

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
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kRifle = 190;     // Smart Rifle, Klasse 0xa0
constexpr TypeId kLauncher = 160;  // Granatwerfer, Klasse 0x9b
constexpr TypeId kGrenadeAmmo = 2;
constexpr TypeId kGrenade = 80;        // Klasse 0xb0
constexpr TypeId kPlasmaBug = 21;      // Klasse 0x98
constexpr TypeId kPlasmaWeapon = 153;  // Klasse 0xac
constexpr TypeId kPlasmaBall = 76;     // Typ 0x4c, Klasse 0xad
constexpr TypeId kBughole = 34;
constexpr TypeId kVehicle = 55;  // ST_UNIT_TYPE_PE_CONSTRUCTION_VEHICLE (C3M4, Partei Computer)
constexpr TypeId kRed = 44, kGreen = 43;

AttrRecord& row(AttrTable& t, TypeId id) {
    t.present[static_cast<size_t>(id)] = true;
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    r.id = id;
    return r;
}

AttrTable make_attr() {
    AttrTable t;
    AttrRecord& mi = row(t, kSoldier);
    mi.stats.acc = 100;
    mi.stats.range = 80;
    mi.stats.size = 1.1f;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran;
    AttrRecord& sr = row(t, kRifle);
    sr.flags = kFlagPlayerItem | kFlagWeapon;
    sr.stats.hp = -6;
    sr.stats.arm = -6;
    sr.stats.range = 30;
    sr.stats.spd = 10;
    sr.stats.ammo = -1;
    sr.num_clips = 5;
    sr.links = {7};
    AttrRecord& bullet = row(t, 7);
    bullet.flags = kFlagAmmo;
    bullet.stats.ammo = 150;
    AttrRecord& gl = row(t, kLauncher);
    gl.flags = kFlagPlayerItem | kFlagWeapon;
    gl.stats.range = 80;
    gl.stats.spd = 0.5f;  // Takt 2 s
    gl.stats.ammo = -1;
    gl.num_clips = 4;
    gl.links = {kGrenadeAmmo};
    AttrRecord& ga = row(t, kGrenadeAmmo);
    ga.flags = kFlagAmmo;
    ga.stats.ammo = 2;
    ga.links = {kGrenade};
    AttrRecord& gr = row(t, kGrenade);
    gr.flags = kFlagProjectile | kFlagInstantDamage;
    gr.stats.hp = -50;
    gr.stats.arm = -30;
    gr.stats.range = 15;
    gr.stats.spd = 40;
    AttrRecord& pb = row(t, kPlasmaBug);
    pb.flags = kFlagArachnid;
    pb.stats.hp = 300;
    pb.stats.range = 90;
    pb.links = {kPlasmaWeapon};
    AttrRecord& pw = row(t, kPlasmaWeapon);
    pw.flags = kFlagWeapon;
    pw.stats.hp = -7.5f;
    pw.stats.arm = -7.5f;
    pw.stats.range = 15;
    pw.stats.spd = 5;
    pw.stats.ammo = -1;
    AttrRecord& ball = row(t, kPlasmaBall);
    ball.flags = kFlagProjectile;
    ball.stats.hp = -100;
    ball.stats.arm = -100;
    ball.stats.range = 30;
    ball.stats.spd = 25;
    row(t, kBughole).stats.hp = 150;
    row(t, kVehicle).stats.hp = 100;
    row(t, kRed).stats.hp = 40;
    row(t, kGreen).stats.hp = 40;
    return t;
}

struct Fixture {
    AttrTable attr;
    WeaponMods mods;
    TypeCatalog catalog{type_table()};
    MsvcRand rng{1};
    ProjectileSystem proj;
    WeaponSystem weapons;
    UnitList units;
    EventQueue events;
    FrameTime time;
    uint64_t tick = 0;
    std::vector<GameEvent> log;
    uint64_t cursor = 0;

    explicit Fixture(AttrTable a = make_attr(), WeaponMods m = {})
        : attr(std::move(a)), mods(m), proj(attr, mods), weapons(catalog, attr, mods, rng, proj) {}

    UnitId add(TypeId type, UnitKind kind, Side side, vec3 pos, float health = 100.0f) {
        return units.add(make_unit({type, kind, side, pos, health}));
    }
    UnitId soldier(vec3 pos, TypeId weapon, TypeId type = kSoldier) {
        const UnitId id = add(type, UnitKind::Soldier, Side::Human, pos, 50.0f);
        if (weapon != kNoType) {
            const TypeId w[] = {weapon};
            weapons.equip(*units.find(id), w);
        }
        return id;
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            proj.tick(units, events, time, tick);
            weapons.tick(units, events, time, tick);
            events.read(cursor, [this](const GameEvent& e) { log.push_back(e); });
        }
    }
    int count(EventKind k) const {
        int n = 0;
        for (const GameEvent& e : log) n += e.kind == k;
        return n;
    }
    // Schaden an Einheiten der Partei Mensch (Summe GameEvent::value), wie der Durchlauf zählt.
    float human_damage(int* events_out = nullptr) {
        float sum = 0;
        int n = 0;
        for (const GameEvent& e : log) {
            if (e.kind != EventKind::UnitDamaged) continue;
            const Unit* u = units.find(e.unit);
            if (u && u->side == Side::Human) {
                sum += e.value;
                ++n;
            }
        }
        if (events_out) *events_out = n;
        return sum;
    }
    std::vector<int32_t> wrong_weapons(UnitId target) const {
        std::vector<int32_t> out;
        for (const GameEvent& e : log)
            if (e.kind == EventKind::ScriptSignal && e.text == kSignalPopWrongWeapon && e.unit == target)
                out.push_back(e.b);
        return out;
    }
};

// Strike-Team in Keilform um den Führer bei origin (Abstand 2 m wie Launch_V im Lauf C3M4), Blick +x.
std::vector<UnitId> squad(Fixture& f, vec3 origin, TypeId weapon) {
    std::vector<UnitId> ids;
    const vec3 offsets[] = {{-2, 2, 0},  {-2, -2, 0}, {-4, 4, 0},  {-4, -4, 0}, {-4, 0, 0}, {-6, 2, 0},
                            {-6, -2, 0}, {-6, 6, 0},  {-6, -6, 0}, {-8, 0, 0},  {-8, 4, 0}};
    for (const vec3& o : offsets) ids.push_back(f.soldier(origin + o, weapon));
    return ids;
}

// Waffen der Bugs (Werte wie st_db_attr.txt) und die Explosion des Cherrybombers.
AttrTable bug_attr() {
    AttrTable t = make_attr();
    row(t, 26).flags = kFlagArachnid;
    // Träger: Cherrybomber 17, Consort 18, Larve 20, Brain Bug 13.
    struct BugWeapon {
        TypeId bug, weapon;
        float hp, range, spd;
    };
    const BugWeapon weapons[] = {
        {17, 152, -5, 10, 0}, {18, 154, -10, 20, 0}, {20, 163, -2.5f, 15, 5}, {13, 182, -10, 50, 0.1f}};
    for (const BugWeapon& w : weapons) {
        AttrRecord& bug = row(t, w.bug);
        bug.flags = kFlagArachnid;
        bug.stats.range = 80;
        bug.links = {w.weapon};
        AttrRecord& r = row(t, w.weapon);
        r.flags = kFlagWeapon;
        r.stats.hp = w.hp;
        r.stats.range = w.range;
        r.stats.spd = w.spd;
    }
    AttrRecord& burst = row(t, 151);  // Explosion des Cherrybombers
    burst.flags = kFlagWeapon;
    burst.stats.hp = -40;
    burst.stats.range = 12;
    burst.stats.spd = 1;
    return t;
}

// Bug an der Stelle 0 mit seiner Waffe und dem Auftrag, target anzugreifen.
UnitId add_attacker(Fixture& f, TypeId type, UnitId target) {
    const UnitId id = f.add(type, UnitKind::Bug, Side::Computer, {0, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(id)), 1);
    f.at(id).order.kind = OrderKind::Attack;
    f.at(id).order.target = target;
    return id;
}

}  // namespace

// ---------------------------------------------------------------- C1M1B: Geschosstyp an den Klappzielen

TEST("game: Klappziel zählt den Geschosstyp, nicht die erste Waffe des Schützen") {
    Fixture f;
    // Schütze trägt den Granatwerfer im ersten Platz, trifft aber mit der Smart Rifle (Quelle 190).
    const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0});
    const TypeId w[] = {kLauncher, kRifle};
    f.weapons.equip(f.at(s), w);
    const UnitId red = f.add(kRed, UnitKind::Structure, Side::Computer, {50, 0, 0}, 40.0f);
    const UnitId green = f.add(kGreen, UnitKind::Structure, Side::Computer, {50, 10, 0}, 40.0f);
    f.weapons.enable_targets(f.units, kRed, false);
    f.weapons.enable_targets(f.units, kGreen, false);
    auto hit = [&](TypeId source, UnitId target) {
        f.proj.apply_damage(f.units, f.events, source, s, {0, 0, 1}, f.at(target), 0.0f, f.at(target).position,
                            {1, 0, 0}, 1.0f / 30.0f, f.tick);
        f.step(1);
    };
    hit(kRifle, red);
    CHECK(f.wrong_weapons(red).empty());  // Smart Rifle passt zum roten Ziel (vorher: 160 aus Platz 0, falsch)
    const GameEvent* d = nullptr;
    for (const GameEvent& e : f.log)
        if (e.kind == EventKind::UnitDamaged && e.unit == red) d = &e;
    REQUIRE(d != nullptr);
    CHECK_EQ(d->a, kRifle);  // UnitDamaged trägt den Typ der Quelle
    CHECK_EQ(d->b, 0);
    // Geschoss (Granate, Flag 0x80): gilt als 0x53 (0x473b10, MOV EAX,0x53 bei 0x4740a6).
    hit(kGrenade, red);
    const std::vector<int32_t> wr = f.wrong_weapons(red);
    REQUIRE(wr.size() == 1u);
    CHECK_EQ(wr[0], kPopTargetProjectileType);
    // ORIGINAL: Der Schaden gilt auch mit falscher Waffe (fn_4a5280 wendet ihn vor 0x219 an): die Granate (HP -50,
    // sofort) wirft das rote Ziel um.
    CHECK(!f.at(red).alive());
    // Am grünen Ziel passt die Smart Rifle nicht, 0x53 schon.
    hit(kRifle, green);
    const std::vector<int32_t> wg = f.wrong_weapons(green);
    REQUIRE(wg.size() == 1u);
    CHECK_EQ(wg[0], kRifle);
    CHECK(f.at(green).health < 40.0f);
    hit(kGrenade, green);
    CHECK_EQ(f.wrong_weapons(green).size(), 1u);
    CHECK(!f.at(green).alive());
}

// ---------------------------------------------------------------- C3M4: Granate im Bogen

TEST("game: Granate fliegt im Bogen zum Zielpunkt und trifft die eigenen Leute nicht (C3M4)") {
    // Lage wie im Durchlauf C3M4 (Welle 7): Führer mit Granatwerfer vorn, elf Soldaten in Keilform dahinter, Ziel ein
    // Bauwagen der Partei Computer 73 m entfernt; ein Kamerad 0.55 m neben der Schusslinie 1.5 m vor der Mündung
    // (versperrt die Sicht nicht: 0.55 > Radius 0.5, lag aber im Trefferkreis 0.5 + 0.1 des geraden Geschosses).
    Fixture f;
    const UnitId lead = f.soldier({0, 0, 0}, kLauncher);
    const std::vector<UnitId> team = squad(f, {0, 0, 0}, kNoType);
    const UnitId side = f.soldier({1.5f, 0.55f, 0}, kNoType);
    const UnitId car = f.add(kVehicle, UnitKind::Structure, Side::Computer, {73, 0, 0}, 100.0f);
    f.step(90);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);  // von selbst feuert der Granatwerfer nie
    f.at(lead).order.kind = OrderKind::Attack;
    f.at(lead).order.target = car;
    f.step(1);
    // Ein Schuss, eine Granate im Bogen: Flugzeit = Abstand / SPD 40.
    CHECK_EQ(f.count(EventKind::WeaponFired), 1);
    REQUIRE(f.proj.projectiles().size() == 1u);
    const Projectile& g = f.proj.projectiles()[0];
    CHECK(g.flight == ProjectileFlight::Ballistic);
    const float dist = length(g.aim - g.start);
    CHECK_NEAR(g.flight_time, dist / 40.0f, 1e-4f);
    // vz = dz / T + 4.9 T (0x55c5f4 = -4.9): Scheitel über dem Start.
    CHECK_NEAR(g.velocity.z, (g.aim.z - g.start.z) / g.flight_time + 4.9f * g.flight_time, 1e-4f);
    float apex = 0.0f;
    while (!f.proj.projectiles().empty() && f.tick < 300) {
        apex = std::max(apex, f.proj.projectiles()[0].position.z);
        f.step(1);
    }
    CHECK(apex > 3.0f);
    // Explosion am Zielpunkt: Bauwagen getroffen, kein Soldat.
    int hurt = 0;
    CHECK_NEAR(f.human_damage(&hurt), 0.0f, 0.0f);
    CHECK_EQ(hurt, 0);
    CHECK(f.at(car).health < 100.0f);
    const GameEvent* boom = nullptr;
    for (const GameEvent& e : f.log)
        if (e.kind == EventKind::ProjectileHit) boom = &e;
    REQUIRE(boom != nullptr);
    CHECK_EQ(boom->other, kNoUnit);
    CHECK(distance(boom->pos, f.at(car).position) < 4.0f);
    // Schaden am Bauwagen: HP -50 · (1 - 0.5 · d / 15), d = Abstand zur Lage + 2 m in z (0x55c358).
    for (const GameEvent& e : f.log)
        if (e.kind == EventKind::UnitDamaged && e.unit == car) {
            const float dd = distance(f.at(car).position + vec3{0, 0, 2.0f}, boom->pos);
            CHECK_NEAR(e.value, 50.0f * (1.0f - 0.5f * dd / 15.0f), 1e-3f);
        }
    (void)side;
    (void)team;

    // Gegenprobe mit dem geraden Flug der Welle 7: das Geschoss trifft den Kameraden vor der Mündung und explodiert
    // mitten im Team (so starben im Durchlauf C3M4 elf Soldaten durch drei Granaten).
    Fixture o;
    const UnitId olead = o.soldier({0, 0, 0}, kNoType);
    squad(o, {0, 0, 0}, kNoType);
    o.soldier({1.5f, 0.55f, 0}, kNoType);
    o.add(kVehicle, UnitKind::Structure, Side::Computer, {73, 0, 0}, 100.0f);
    LaunchParams lp;
    lp.type = kGrenade;
    lp.weapon = kLauncher;
    lp.owner = olead;
    lp.from = {0, 0, 1.2f};
    lp.velocity = vec3{1, 0, -0.003f} * 40.0f;
    o.proj.launch(lp, o.tick);
    o.step(5);
    int ohurt = 0;
    CHECK(o.human_damage(&ohurt) > 100.0f);
    CHECK(ohurt >= 5);
}

TEST("game: Granate explodiert an der Welt und trifft Einheiten im Umkreis samt Schützen") {
    Fixture f;
    // Wand bei x = 20.
    f.proj.set_ray_test([](vec3 a, vec3 b) -> std::optional<float> {
        if ((a.x - 20.0f) * (b.x - 20.0f) > 0.0f) return std::nullopt;
        return length(b - a) * (20.0f - a.x) / (b.x - a.x);
    });
    const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0}, 50.0f);
    const UnitId e = f.add(kSoldier, UnitKind::Soldier, Side::Human, {18, 0, 0}, 50.0f);
    LaunchParams lp;
    lp.type = kGrenade;
    lp.owner = s;
    lp.from = {0, 0, 1.2f};
    lp.aim = {40, 0, 1.0f};
    lp.flight = ProjectileFlight::Ballistic;
    f.proj.launch(lp, f.tick);
    f.step(60);
    CHECK_EQ(f.proj.counters().world_hits, 1u);
    CHECK(f.at(e).health < 50.0f);            // im Umkreis 15 m der Explosion an der Wand
    CHECK_NEAR(f.at(s).health, 50.0f, 0.0f);  // 20 m entfernt
    // Der Schütze selbst steht im Umkreis, wenn er zu nah zielt (fn_4a5280 kennt keine Partei, die Liste +0xf0 nur
    // die Granate selbst nicht).
    Fixture g;
    const UnitId s2 = g.add(kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0}, 50.0f);
    LaunchParams l2 = lp;
    l2.owner = s2;
    l2.aim = {6, 0, 0};
    g.proj.launch(l2, g.tick);
    g.step(30);
    CHECK(g.at(s2).health < 50.0f);
}

// ---------------------------------------------------------------- Plasma-Bug

TEST("game: Plasma-Bug schießt ohne Schaden, nur zwischen 10 und 15 m") {
    struct Case {
        float dist;
        bool fires;
    };
    const Case cases[] = {{8.0f, false}, {10.0f, false}, {12.0f, true}, {15.0f, true}, {20.0f, false}};
    for (const Case& c : cases) {
        Fixture f;
        const UnitId bug = f.add(kPlasmaBug, UnitKind::Bug, Side::Computer, {0, 0, 0}, 300.0f);
        CHECK_EQ(f.weapons.equip(f.at(bug)), 1);
        CHECK_EQ(f.at(bug).weapons[0].type, kPlasmaWeapon);
        CHECK_NEAR(f.at(bug).weapons[0].range, 15.0f, 0.0f);  // RANGE der Waffe 153
        const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {c.dist, 0, 0}, 50.0f);
        f.at(bug).target = s;  // Ziel der KI
        f.step(350);
        CHECK_EQ(f.count(EventKind::WeaponFired) > 0, c.fires);
        // 0x45c490 hat keinen Fall für 0x23b: kein Schaden, auch nicht durch die Kugel (0x456710).
        CHECK_NEAR(f.at(s).health, 50.0f, 0.0f);
        CHECK_EQ(f.count(EventKind::UnitDamaged), 0);
        if (c.fires) {
            // Eine Kugel je Angriffsanimation: "attack" 49280 / 4800 = 10,3 s, Ereignis bei Bild 181 von 308 (6,0 s).
            CHECK_EQ(f.count(EventKind::WeaponFired), 1);
            bool rising = false;
            for (const Projectile& p : f.proj.projectiles())
                if (p.type == kPlasmaBall && p.flight == ProjectileFlight::Plasma && p.position.z > 100.0f)
                    rising = true;
            CHECK(rising);
        }
    }
    // Die Kugel verschwindet über 250 m (0x55c484).
    Fixture f;
    LaunchParams lp;
    lp.type = kPlasmaBall;
    lp.from = {0, 0, 0};
    lp.velocity = {0, 0, 25};
    lp.flight = ProjectileFlight::Plasma;
    f.proj.launch(lp, f.tick);
    f.step(299);
    CHECK_EQ(f.proj.projectiles().size(), 1u);
    f.step(2);
    CHECK_EQ(f.proj.projectiles().size(), 0u);
}

// ---------------------------------------------------------------- Strukturen

TEST("game: Wanzenloch ist Ziel ohne Befehl (target_find_nearest_423260)") {
    Fixture f;
    const UnitId s = f.soldier({0, 0, 0}, kRifle);
    const UnitId hole = f.add(kBughole, UnitKind::Structure, Side::Computer, {20, 0, 0}, 150.0f);
    f.at(hole).flags |= UnitNoSelect;  // wie mission/units.cpp: nicht wählbar, aber Ziel
    f.step(30);
    CHECK_EQ(f.at(s).target, hole);
    CHECK(f.count(EventKind::WeaponFired) > 0);
    CHECK(f.at(hole).health < 150.0f);
    // In allen Verhaltensmodi (nur 0x10 und 0x1b fallen in Tarnung und Normal weg).
    for (Behaviour m : {Behaviour::Stealth, Behaviour::Normal, Behaviour::Aggressive, Behaviour::Berserk}) {
        Fixture g;
        const UnitId gs = g.soldier({0, 0, 0}, kRifle);
        g.at(gs).behaviour = m;
        const UnitId gh = g.add(kBughole, UnitKind::Structure, Side::Computer, {20, 0, 0}, 150.0f);
        g.step(3);
        CHECK_EQ(g.at(gs).target, gh);
    }
    // Bauwagen der Partei Computer (C3M4) ebenso: Typ 0x37 ist weder ausgeschlossen (0x1d, 0x1e, 0x2d) noch Kulisse
    // (0x33 bis 0x36, 0x39 bis 0x3b), und Klasse 0xbc antwortet auf 0x21c immer 0 (entry_bc_message_472440).
    Fixture c;
    const UnitId cs = c.soldier({0, 0, 0}, kRifle);
    const UnitId car = c.add(kVehicle, UnitKind::Structure, Side::Computer, {20, 0, 0}, 100.0f);
    c.step(3);
    CHECK_EQ(c.at(cs).target, car);
}

// ---------------------------------------------------------------- Datentests

TEST("game: Plasma-Bug und Granate mit den Werten der Installation") {
    auto [attr, mods] = load_installed_weapon_data();
    // st_db_attr: Waffe 153 RANGE 15, SPD 5, Flags ohne 0x80; Kugel 76 SPD 25, RANGE 30; Granate 80 RANGE 15, SPD 40.
    const AttrTable& a = attr.value();
    CHECK_NEAR(a[kPlasmaWeapon].stats.range, 15.0f, 0.0f);
    CHECK_NEAR(a[kPlasmaBall].stats.spd, 25.0f, 0.0f);
    CHECK_NEAR(a[kGrenade].stats.range, 15.0f, 0.0f);
    CHECK_NEAR(a[kGrenade].stats.spd, 40.0f, 0.0f);
    CHECK(a[kPlasmaBug].links.size() >= 1u);
    CHECK_EQ(a[kPlasmaBug].links.front(), kPlasmaWeapon);

    // Plasma-Bug gegen einen Soldaten in 12 m: Schuss, kein Schaden.
    {
        Fixture f(a, mods.value());
        const UnitId bug = f.add(kPlasmaBug, UnitKind::Bug, Side::Computer, {0, 0, 0}, 300.0f);
        CHECK_EQ(f.weapons.equip(f.at(bug)), 1);
        CHECK_NEAR(f.at(bug).weapons[0].range, 15.0f, 0.0f);
        const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {12, 0, 0}, 50.0f);
        f.at(bug).target = s;
        f.step(300);
        CHECK(f.count(EventKind::WeaponFired) > 0);
        CHECK_NEAR(f.at(s).health, 50.0f, 0.0f);
        CHECK_EQ(f.count(EventKind::UnitDamaged), 0);
    }
    // C3M4: Führer Typ 123 mit Granatwerfer 160, elf Kameraden, Bauwagen in 73 m: kein Schaden am Team in 10 s.
    {
        Fixture f(a, mods.value());
        const UnitId lead = f.soldier({0, 0, 0}, kLauncher, 123);
        squad(f, {0, 0, 0}, kNoType);
        f.soldier({1.5f, 0.55f, 0}, kNoType);
        const UnitId car = f.add(kVehicle, UnitKind::Structure, Side::Computer, {73, 0, 0}, 100.0f);
        f.step(150);
        CHECK_EQ(f.count(EventKind::WeaponFired), 0);  // ohne Befehl kein Schuss
        f.at(lead).order.kind = OrderKind::Attack;
        f.at(lead).order.target = car;
        f.step(300);
        int hurt = 0;
        CHECK_NEAR(f.human_damage(&hurt), 0.0f, 0.0f);
        CHECK_EQ(hurt, 0);
        CHECK_EQ(f.count(EventKind::WeaponFired), 1);  // ein Schuss je Befehl
        int car_hits = 0;
        for (const GameEvent& e : f.log) car_hits += e.kind == EventKind::UnitDamaged && e.unit == car;
        CHECK(car_hits > 0);  // die Explosion liegt am Bauwagen (Schaden an Panzerung oder Gesundheit)
    }
}

// ---------------------------------------------------------------- Zielwahl und Sicht im Gefecht

TEST("game: Arbeiter auf dem Wanzenloch versperren die Sicht auf das Loch nicht") {
    // 13.40 a, seit Welle 9 nur noch an Strukturen: Das Loch hat keinen Beweger, Arbeiter stehen darauf.
    AttrTable a = make_attr();
    row(a, 27).stats.hp = 10;
    Fixture f(std::move(a));
    const UnitId shooter = f.soldier({0, 0, 0}, kRifle);
    const UnitId hole = f.add(kBughole, UnitKind::Structure, Side::Computer, {20, 0, 0}, 150.0f);
    f.at(hole).radius = 5.0f;
    const UnitId worker = f.add(27, UnitKind::Bug, Side::Computer, {16, 0, 0}, 10.0f);
    f.step(30);
    CHECK_EQ(f.at(shooter).target, hole);
    CHECK(f.at(hole).health < 150.0f);
    CHECK_NEAR(f.at(worker).health, 10.0f, 0.0f);
}

TEST("game: Wanzenloch bleibt nicht Ziel, wenn ein Bug näher kommt") {
    // target_find_nearest_423260: Das Ziel hält nur 0,4 s (0x3ecccccd), dann gewinnt wieder der nächste Gegner.
    AttrTable a = make_attr();
    row(a, 26).stats.hp = 35;
    Fixture f(std::move(a));
    const UnitId s = f.soldier({0, 0, 0}, kRifle);
    const UnitId hole = f.add(kBughole, UnitKind::Structure, Side::Computer, {25, 0, 0}, 150.0f);
    f.step(5);
    CHECK_EQ(f.at(s).target, hole);
    const UnitId bug = f.add(26, UnitKind::Bug, Side::Computer, {4, 3, 0}, 35.0f);
    f.step(1);
    CHECK_EQ(f.at(s).target, hole);  // noch in der Haltezeit
    f.step(13);                      // 0,4 s sind 12 Ticks
    CHECK_EQ(f.at(s).target, bug);
}

TEST("game: Waffen Gaswolke des Cherrybombers bis RANGE mal 0,7 (#3858)") {
    Fixture f(bug_attr());
    const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {8, 0, 0}, 1000.0f);
    const UnitId b = add_attacker(f, 17, s);
    CHECK_NEAR(f.at(b).weapons[0].range, 7.0f, 1e-5f);
    f.step(10);
    CHECK_EQ(f.at(s).health, 1000.0f);
    f.at(s).place({6, 0, 0}, 0.0f);
    f.step(30);
    CHECK_NEAR(f.at(s).health, 995.0f, 1e-2f);  // HP -5 je Sekunde
}

TEST("game: Waffen Blitz des Consorts springt auf Einheiten beider Parteien (#3858)") {
    Fixture f(bug_attr());
    const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {15, 0, 0}, 1000.0f);
    const UnitId near = f.add(kSoldier, UnitKind::Soldier, Side::Human, {5, 4, 0}, 1000.0f);
    const UnitId bug = f.add(26, UnitKind::Bug, Side::Computer, {6, -4, 0}, 1000.0f);
    const UnitId far = f.add(kSoldier, UnitKind::Soldier, Side::Human, {10, 30, 0}, 1000.0f);
    add_attacker(f, 18, s);
    f.step(30);
    for (const UnitId id : {s, near, bug}) CHECK_NEAR(f.at(id).health, 990.0f, 1e-2f);  // HP -10 je Sekunde
    CHECK_EQ(f.at(far).health, 1000.0f);
}

TEST("game: Waffen Schleim der Larve trifft erst nach dem Flug (#3858)") {
    Fixture f(bug_attr());
    const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {10, 0, 0}, 1000.0f);
    const UnitId b = add_attacker(f, 20, s);
    f.step(28);  // Spucken bei 0,53 s, Flug 27 / 56 s: Treffer nach 1,02 s
    CHECK_EQ(f.at(s).health, 1000.0f);
    CHECK(f.weapons.halted(b));
    f.step(6);
    CHECK_NEAR(f.at(s).health, 999.5f, 1e-3f);  // HP -2.5 durch SPD 5
}

TEST("game: Waffen Psychokinese des Brain Bugs alle 10 s, auch durch Wände (#3858)") {
    Fixture f(bug_attr());
    f.weapons.set_ray_test([](const vec3&, const vec3&) { return std::optional<float>(1.0f); });
    const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {30, 0, 0}, 1000.0f);
    add_attacker(f, 13, s);
    f.step(150);
    CHECK_NEAR(f.at(s).health, 900.0f, 1e-3f);  // HP -10 durch SPD 0.1
    f.step(160);
    CHECK_NEAR(f.at(s).health, 800.0f, 1e-3f);
}

TEST("game: Waffen toter Cherrybomber explodiert drei von fünf Mal (#3858)") {
    int bursts = 0;
    constexpr int kRuns = 20;
    for (int seed = 1; seed <= kRuns; ++seed) {
        Fixture f(bug_attr());
        f.rng.seed(static_cast<uint32_t>(seed));
        const UnitId s = f.add(kSoldier, UnitKind::Soldier, Side::Human, {6, 0, 0}, 1000.0f);
        const UnitId far = f.add(kSoldier, UnitKind::Soldier, Side::Human, {13, 0, 0}, 1000.0f);
        const UnitId b = f.add(17, UnitKind::Bug, Side::Computer, {0, 0, 0});
        f.at(b).state = UnitState::Dead;
        GameEvent e;
        e.kind = EventKind::UnitKilled;
        e.unit = b;
        e.a = 17;
        f.events.begin_tick(1);
        f.events.push(e);
        f.step(30);
        CHECK_EQ(f.at(s).health, 1000.0f);  // erst nach "attack2"
        f.step(40);
        CHECK_EQ(f.at(far).health, 1000.0f);
        if (!f.at(b).has(UnitHidden)) {
            CHECK_EQ(f.at(s).health, 1000.0f);
            continue;
        }
        ++bursts;
        CHECK_NEAR(f.at(s).health, 970.0f, 1e-2f);  // 40 * (1 - 0.5 / 12 * 6)
    }
    CHECK(bursts > 0);
    CHECK(bursts < kRuns);
}
