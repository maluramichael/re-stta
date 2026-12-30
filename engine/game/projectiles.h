// Geschosse, Schussbilder und Schaden im Einsatz (docs/engine/objekte-einheiten.md 3.7, 3.10; Paket w6-waffen).
//
// ProjectileSystem besitzt alles, was nach einem Schuss in der Welt ist:
// - Geschosse mit Lage, Geschwindigkeit, Lebensdauer und Zwischenbildern (Granaten und andere Werfer, im Original
//   eigene Laufzeitobjekte der Typen 72 bis 91, angelegt über Nachricht 0x113 aus dem Werfer 0x4601e0);
// - Schussbilder der Sofortschüsse (Strahl des Leichtgewehrs 0x462c80, Leuchtspur und Mündungsfeuer der Smart Rifle
//   0x468f70), die im Original nur für ein Bild am Waffenobjekt hängen;
// - die eine Stelle, die Schaden anwendet: apply_damage (fn_4a5280 über game/units/damage.h, Panzerung und Gesundheit
//   wie float_pair_step_4a5660, Ereignisse UnitDamaged, UnitKilled, Tod mit killer, Zustand Dying und Animation Die).
//   WeaponSystem (game/weapons.h) ruft sie für Sofortschüsse und Nahkampf, tick für Geschosse.
//
// Zustand, den Unit nicht trägt (Panzerung, Treffsicherheit, Sichtweite), hält diese Klasse je Kennung. Die Werte
// kommen aus CombatValuesFn (Soldaten: Werteblock aus dem Zug, Integration) oder sonst aus der Attributzeile des Typs.
//
// Phase: tick in Phase A (Bewegung und Geschosse, architektur.md 14 Verbindungen 2), draw in der Welt-Ebene nach den
// Einheiten.
//
// Seit Welle 8 (w8-waffen) fliegen Geschosse nach ihrer Klasse (ProjectileFlight): Granaten im Bogen zum Zielpunkt
// ohne Einheitentreffer (Klasse 0xb0, entry_b0_message_453ec0; vorher flogen sie gerade und explodierten am ersten
// Kameraden vor der Mündung, Befund C3M4), Fangnetze folgen ihrem Ziel und fangen es (Klasse 0xd9,
// entry_d9_message_4526a0, BugCaptured), Plasmakugeln der Plasma-Bugs steigen ohne Schaden (Klasse 0xad,
// entry_ad_message_456710). Gefangene Bugs führt diese Klasse (capture_of), bis das Fangschiff sie abholt (collect,
// CaptureCollected). UnitDamaged trägt seitdem a = Typ der Schadensquelle (Waffe oder Geschoss) und b = 1, wenn die
// Quelle ein Geschoss ist (Flag 0x80 ohne 0x8); die Klappziele (0x473b10) brauchen das.
//
// Seit Welle 9 (w9-gefecht) setzt apply_damage mit UnitDamaged auch Unit::last_attacker und last_hit_tick (Nachricht
// 0x219 an das Opfer, fn_4a5280); Waffen und Bug-KI lesen sie. Gerade Geschosse treffen wieder jede Einheit im Weg
// (13.40 a ist mit dem Trennen der Einheiten hinfällig).
//
// Seit Welle 10 (w10-gefecht-original): Jeder angerechnete Treffer wird zusätzlich als HitReaction vorgemerkt (der
// Inhalt der Nachricht 0x219); WeaponSystem macht daraus Niederschlag der Soldaten und Zucken der Bugs. Spucke fliegt
// als eigene Flugart (ProjectileFlight::Spit).
#pragma once

#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/attr_table.h"
#include "game/units/damage.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"
#include "render/types.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace restta::render {
class SceneSink;
}
namespace restta::world {
class World;
struct CameraView;
}  // namespace restta::world

namespace restta::game {

// Werte einer Einheit, die nicht in units::Unit stehen. Original: Laufzeitobjekt ab +0x40 die Attributwerte
// (ACC +0x78, ARM +0x80, RANGE +0x88, SIZE +0xa4; objekte-einheiten.md 3.9), bei Soldaten aus dem Werteblock des Zugs.
struct CombatValues {
    float accuracy = 0.0f;     // ACC: Treffsicherheit (attack_check_flags_42d650 über Träger +0x78)
    float sight_range = 0.0f;  // RANGE der Einheit: Reichweite der Zielsuche (target_find_nearest_423260, +0x88)
    float armor = 0.0f;        // ARM: Panzerung beim Anlegen
    float size = 0.0f;         // SIZE: Radius für den Nahkampf (+0xa4, 0x45b800)
};
// Werte einer Einheit oder leer (dann gilt die Attributzeile ihres Typs).
using CombatValuesFn = std::function<std::optional<CombatValues>(const units::Unit&)>;
CombatValues combat_values_from_attr(const units::AttrRecord& r);

// Strahltest gegen die Welt: Abstand von from bis zum ersten Hindernis auf der Strecke from -> to, leer ohne.
using RayTest = std::function<std::optional<float>(vec3 from, vec3 to)>;
// Strahltest über World::raycast (Terrain und Kartenobjekte mit Strahlmaske 0x40).
RayTest ray_test_for(const world::World& world);
// Wie RayTest, übergeht aber die nächste Karteninstanz der Klasse own_class zur Lage own_at: das Kartenobjekt einer
// Struktur ohne eigenes Modell (Schneehügel, Klasse 0xeb), das zum Ziel gehört (fn_4a6340: Knoten +0xc8 = Ziel).
using OwnRayTest = std::function<std::optional<float>(vec3 from, vec3 to, std::string_view own_class, vec3 own_at)>;
OwnRayTest own_ray_test_for(const world::World& world);

// Wie ein Geschoss fliegt (seit Welle 8).
enum class ProjectileFlight : uint8_t {
    Straight,   // gerade mit velocity (und gravity), Treffer gegen Einheitenkreise und Welt (Welle 6)
    Ballistic,  // Granate: Bogen zum Zielpunkt aim, Explosion dort, nach der Flugzeit oder an der Welt (0x453ec0)
    Homing,     // Fangnetz: folgt der Lage von target, fängt den Bug bei Ankunft (0x4526a0)
    Plasma,     // Plasmakugel: gerade mit velocity, ohne Treffer und ohne Schaden, weg über kPlasmaCeiling (0x456710)
    Rocket,     // Rakete: folgt dem Ziel (zuletzt gesehene Lage), Explosion am Ziel oder an der Welt (0x456ad0)
    Spit,       // Spucke (seit Welle 10): Bogen mit kSpitGravity, Aufschlag an Einheit, Welt oder nach 10 s (0x451d10)
};

// Ein Geschoss im Flug.
struct Projectile {
    uint32_t id = 0;
    units::TypeId type = units::kNoType;    // Geschosstyp (Attributsatz mit Flag 0x80)
    units::TypeId weapon = units::kNoType;  // Waffe, die es abgefeuert hat
    units::UnitId owner = units::kNoUnit;   // Schütze
    units::UnitId target = units::kNoUnit;  // Ziel beim Abschuss (Homing: verfolgt)
    vec3 position;
    vec3 velocity;          // m/s (Ballistic: Startgeschwindigkeit samt vz)
    float gravity = 0.0f;   // m/s² nach unten
    float age = 0.0f;       // s
    double lifetime = 0.0;  // s; danach zerfällt es ohne Treffer (Werte auf float wie im Original)
    float radius = 0.1f;    // m, Treffer gegen Einheitenkreise
    Interpolated<vec3> draw_position;
    // Seit Welle 8.
    ProjectileFlight flight = ProjectileFlight::Straight;
    vec3 start;                            // Ballistic: Abschusspunkt (0x453ec0 +0x14)
    vec3 aim;                              // Ballistic: Zielpunkt (+0x44)
    double flight_time = 0.0;              // Ballistic: Abstand / SPD (+0x58), in float gerechnet
    float speed = 0.0f;                    // Homing: m/s (2 · SPD), Rocket: SPD mal 0,2777778
    units::UnitId holds = units::kNoUnit;  // Homing: gefangener Bug (Netz hängt an ihm)
    float net_health = 0.0f;               // Homing: Gesundheit des Netzes nach dem Fang
};

// Abschuss eines Geschosses.
struct LaunchParams {
    units::TypeId type = units::kNoType;
    units::TypeId weapon = units::kNoType;
    units::UnitId owner = units::kNoUnit;
    units::UnitId target = units::kNoUnit;
    vec3 from;
    vec3 velocity;
    float gravity = 0.0f;
    double lifetime = 5.0;
    float radius = 0.1f;
    // Seit Welle 8: Flugart; Ballistic braucht aim, Homing target. speed 0: SPD des Typs (Ballistic) bzw.
    // kNetSpeedFactor · SPD (Homing).
    ProjectileFlight flight = ProjectileFlight::Straight;
    vec3 aim;
    float speed = 0.0f;
};

// Ein gefangener Bug (seit Welle 8). Im Original hält der Bug die Kennung des Netzes (+0xe4, Antwort auf 0x24c).
struct CaptureState {
    units::UnitId bug = units::kNoUnit;
    units::TypeId bug_type = units::kNoType;
    units::UnitId shooter = units::kNoUnit;
    uint32_t net = 0;               // Kennung des Netzes (Projectile::id)
    bool net_alive = true;          // Netz noch da (Gesundheit > 0)
    bool collected = false;         // vom Fangschiff abgeholt (0x91f, CaptureCollected)
    bool pickup_requested = false;  // Sequenz des Fangschiffs angefordert (0xf13)
    int32_t sequence = 0;           // Kennung der angeforderten Sequenz (SequenceStart a)
    uint64_t captured_tick = 0;
    bool credited = false;  // Gutschrift an den Schützen steht (0x428, einmal je Netz)
};

// Schussbild ohne Geschoss (Strahl, Leuchtspur, Mündungsfeuer), lebt life_ticks Ticks ab created_tick.
// Blast: Explosion des Cherrybombers, to.x = Radius. ABWEICHUNG: Original Modell Export/Pows/cherry_exp.pow mit Spur
// KABOOM, Effekt CherryBomberExpl und rotem Lichtpunkt (entry_a8_message_45bb50).
// game/effects draws Impact onwards (RST-5859). Blast: a bomb or a script, to.x = radius. AirBomb: to.x = its size.
enum class ShotVisualKind : uint8_t {
    Beam,
    Tracer,
    MuzzleFlash,
    Impact,
    Blast,
    SniperHit,
    GrenadeLaunch,
    GrenadeBlast,
    RocketBlast,
    AirBomb,  // air strike
};
inline constexpr uint32_t kBlastTicks = 24;
struct ShotVisual {
    ShotVisualKind kind = ShotVisualKind::Tracer;
    vec3 from;
    vec3 to;
    uint64_t created_tick = 0;
    uint32_t life_ticks = 1;
    units::UnitId owner = units::kNoUnit;  // shooter
    int32_t weapon_class = -1;             // class of the weapon (weapon_table.h)
};

// Ergebnis eines Treffers.
struct DamageResult {
    bool applied = false;  // Schaden angerechnet (compute_hit lieferte true und apply)
    bool killed = false;   // in diesem Treffer getötet
    float d_health = 0.0f;
    float d_armor = 0.0f;
};

// Inhalt der Schadensmeldung 0x219 eines angerechneten Treffers (seit Welle 10).
struct HitReaction {
    units::UnitId unit = units::kNoUnit;  // getroffen
    float d_health = 0.0f;                // errechneter Gesundheitsschaden (negativ), auch wenn die Panzerung ihn trug
    uint32_t source_flags = 0;            // Typflags der Quelle (Waffe oder Geschoss)
    bool mark400 = false;                 // Quelle und Ziel mit Typflag 0x400
};

// Zählungen für Log und Debug-Schnittstelle.
struct CombatCounters {
    uint64_t hits = 0;             // Treffer mit Schaden (alle Wege)
    uint64_t kills = 0;            // Tote durch apply_damage
    uint64_t projectiles = 0;      // abgefeuerte Geschosse
    uint64_t projectile_hits = 0;  // Geschosse, die eine Einheit trafen
    uint64_t world_hits = 0;       // Geschosse, die die Welt trafen
    uint64_t expired = 0;          // Geschosse ohne Treffer zerfallen
};

struct ProjectileStep;  // Einheiten, Ereignisse, Bildzeit und Tick eines Schritts (projectiles.cpp)
struct StraightHit;     // Strecke eines geraden Geschosses mit ihrem ersten Treffer (projectiles.cpp)
class ProjectileSystem {
public:
    ProjectileSystem(const units::AttrTable& attr, const units::WeaponMods& mods, RayTest ray = {});

    void set_ray_test(RayTest ray) { ray_ = std::move(ray); }
    void set_combat_values(CombatValuesFn fn) { values_ = std::move(fn); }
    // Texturen der Schussbilder ("sprites/effects/fx_02.ppm", "sprites/effects/muzzlf03.ppm"); ohne: flache Farbe.
    void set_texture_lookup(std::function<render::TextureId(std::string_view path)> fn) { textures_ = std::move(fn); }
    void set_invulnerability(const units::Invulnerability& inv) { invulnerable_ = inv; }

    CombatValues values_of(const units::Unit& u) const;  // CombatValuesFn oder Attributzeile des Typs
    // Panzerung und Gesundheit (Panzerung aus der eigenen Tabelle, beim ersten Zugriff aus values_of).
    units::Vitals vitals(const units::Unit& u) const;
    units::Vitals peek_vitals(const units::Unit& u) const;  // for drawing: keeps no armour, the simulation decides
    // Panzerung setzen (Reparatur, game/specialists.h), höchstens der Wert beim Anlegen.
    void set_armor(const units::Unit& u, float armor);

    // Schaden eines Treffers von Quelle src (Waffe oder Geschoss, Attributsatz) mit Abstand distance zum
    // Explosionszentrum (Sofortschüsse 0) auf target. shooter ist der Träger (Ereignisse, killer). frame_seconds wie
    // frame_seconds_avg (Dauerschaden bei SPD 0). Einzige Stelle, die Gesundheit, Tod und killer schreibt.
    // factor scales HP and ARM of the source (head shot of the sniper).
    DamageResult apply_damage(units::UnitList& units, EventQueue& events, units::TypeId source_type,
                              units::UnitId shooter, vec3 source_position, units::Unit& target, float distance, vec3 at,
                              vec3 dir, double frame_seconds, uint64_t tick, float factor = 1.0f);

    uint32_t launch(const LaunchParams& p, uint64_t tick);
    void add_visual(const ShotVisual& v) { visuals_.push_back(v); }

    // Phase A: Geschosse fliegen time.seconds_avg weiter, Treffer gegen Einheitenkreise (ohne Schütze, tote und
    // verborgene) und den Strahltest; Treffer machen Schaden (bei RANGE > 0 im Umkreis mit Abfall). Sterbende
    // Einheiten werden nach kDyingTicks zu Dead. Schussbilder älter als ihr Leben fallen weg.
    void tick(units::UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick);

    // Geschosse als Lichtpunkte, Schussbilder als Streifen und Mündungsfeuer (ABWEICHUNG: Formen schlicht, siehe
    // projectiles.cpp), alles im Durchgang Additive.
    void draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const;

    // Seit dem letzten Aufruf angerechnete Treffer in ihrer Reihenfolge (WeaponSystem).
    std::vector<HitReaction> take_reactions() { return std::exchange(reactions_, {}); }

    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const std::vector<ShotVisual>& visuals() const { return visuals_; }
    const CombatCounters& counters() const { return counters_; }

    // Fang (seit Welle 8)
    // Fangzustand eines Bugs oder nullptr (auch abgeholte bleiben verzeichnet).
    const CaptureState* capture_of(units::UnitId bug) const;
    // Gefangen und nicht abgeholt (Antwort auf 0x24c ungleich 0; Zielwahl, Waffen und KI lassen ihn aus).
    bool captured(units::UnitId bug) const;
    const std::vector<CaptureState>& captures() const { return captures_; }
    // Fangschiff hebt den Bug auf (0x50de30 Befehl 3): mit lebendem Netz CaptureCollected (unit = Bug, a = Typ, b = 1),
    // Netz weg, der Bug verschwindet (UnitHidden, im Original trägt das Schiff ihn davon und löscht ihn mit 0x114 an
    // seinem Ende). false ohne Fang, schon abgeholt oder ohne Netz (Original: 0x91e an den Bug, 0x91f mit 0).
    bool collect(units::UnitList& units, EventQueue& events, units::UnitId bug, uint64_t tick);
    // Merker der angeforderten Sequenz (WeaponSystem::request_pickup).
    void mark_pickup(units::UnitList& units, units::UnitId bug, int32_t sequence);
    void clear_pickup(units::UnitId bug);
    // Sterbende werden nach so vielen Ticks Dead (ABWEICHUNG: im Original über das Ende der Todesanimation).
    static constexpr uint32_t kDyingTicks = 60;

    // Vergessen, was zur Einheit gehört (Aufräumen).
    void forget(units::UnitId id);
    void clear();

private:
    // Nachrichten 0x213/0x214 je Flugart; false: Geschoss fällt weg.
    bool step_straight(const ProjectileStep& s, Projectile& p);
    bool step_ballistic(const ProjectileStep& s, Projectile& p);
    bool step_homing(const ProjectileStep& s, Projectile& p);
    bool step_plasma(Projectile& p, float dt);
    bool step_spit(const ProjectileStep& s, Projectile& p);
    bool step_rocket(const ProjectileStep& s, Projectile& p);
    void straight_impact(const ProjectileStep& s, const Projectile& p, const StraightHit& hit);
    void explode(const ProjectileStep& s, const Projectile& p, vec3 at);
    void capture(EventQueue& events, Projectile& p, units::Unit& bug, uint64_t tick);
    CaptureState* capture_mut(units::UnitId bug);

    const units::AttrTable& attr_;
    const units::WeaponMods& mods_;
    RayTest ray_;
    std::vector<CaptureState> captures_;
    CombatValuesFn values_;
    std::function<render::TextureId(std::string_view)> textures_;
    units::Invulnerability invulnerable_{};

    mutable std::unordered_map<units::UnitId, float> armor_;  // Panzerung je Einheit
    mutable std::unordered_map<units::UnitId, float> armor_max_;
    std::unordered_map<units::UnitId, uint64_t> dying_since_;
    std::vector<Projectile> projectiles_;
    std::vector<ShotVisual> visuals_;
    std::vector<HitReaction> reactions_;
    CombatCounters counters_;
    uint32_t next_id_ = 1;
};

}  // namespace restta::game
