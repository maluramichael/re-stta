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
// Zustand, den Unit nicht trägt (Panzerung, Treffsicherheit, Sichtweite), hält diese Klasse je Kennung. Die Werte kommen
// aus CombatValuesFn (Soldaten: Werteblock aus dem Zug, Integration) oder sonst aus der Attributzeile des Typs.
//
// Phase: tick in Phase A (Bewegung und Geschosse, architektur.md 14 Verbindungen 2), draw in der Welt-Ebene nach den
// Einheiten.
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

// Ein Geschoss im Flug.
struct Projectile {
    uint32_t id = 0;
    units::TypeId type = units::kNoType;    // Geschosstyp (Attributsatz mit Flag 0x80)
    units::TypeId weapon = units::kNoType;  // Waffe, die es abgefeuert hat
    units::UnitId owner = units::kNoUnit;   // Schütze
    units::UnitId target = units::kNoUnit;  // Ziel beim Abschuss (nur Auskunft)
    vec3 position;
    vec3 velocity;           // m/s
    float gravity = 0.0f;    // m/s² nach unten
    float age = 0.0f;        // s
    float lifetime = 0.0f;   // s; danach zerfällt es ohne Treffer
    float radius = 0.1f;     // m, Treffer gegen Einheitenkreise
    Interpolated<vec3> draw_position;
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
    float lifetime = 5.0f;
    float radius = 0.1f;
};

// Schussbild ohne Geschoss (Strahl, Leuchtspur, Mündungsfeuer), lebt life_ticks Ticks ab created_tick.
enum class ShotVisualKind : uint8_t { Beam, Tracer, MuzzleFlash, Impact };
struct ShotVisual {
    ShotVisualKind kind = ShotVisualKind::Tracer;
    vec3 from;
    vec3 to;
    uint64_t created_tick = 0;
    uint32_t life_ticks = 1;
};

// Ergebnis eines Treffers.
struct DamageResult {
    bool applied = false;   // Schaden angerechnet (compute_hit lieferte true und apply)
    bool killed = false;    // in diesem Treffer getötet
    float d_health = 0.0f;
    float d_armor = 0.0f;
};

// Zählungen für Log und Debug-Schnittstelle.
struct CombatCounters {
    uint64_t hits = 0;              // Treffer mit Schaden (alle Wege)
    uint64_t kills = 0;             // Tote durch apply_damage
    uint64_t projectiles = 0;       // abgefeuerte Geschosse
    uint64_t projectile_hits = 0;   // Geschosse, die eine Einheit trafen
    uint64_t world_hits = 0;        // Geschosse, die die Welt trafen
    uint64_t expired = 0;           // Geschosse ohne Treffer zerfallen
};

class ProjectileSystem {
public:
    ProjectileSystem(const units::AttrTable& attr, const units::WeaponMods& mods, RayTest ray = {});

    void set_ray_test(RayTest ray) { ray_ = std::move(ray); }
    void set_combat_values(CombatValuesFn fn) { values_ = std::move(fn); }
    // Texturen der Schussbilder ("sprites/effects/fx_02.ppm", "sprites/effects/muzzlf03.ppm"); ohne: flache Farbe.
    void set_texture_lookup(std::function<render::TextureId(std::string_view path)> fn) { textures_ = std::move(fn); }
    void set_invulnerability(const units::Invulnerability& inv) { invulnerable_ = inv; }

    // Werte der Einheit (CombatValuesFn oder Attributzeile des Typs).
    CombatValues values_of(const units::Unit& u) const;
    // Panzerung und Gesundheit (Panzerung aus der eigenen Tabelle, beim ersten Zugriff aus values_of).
    units::Vitals vitals(const units::Unit& u) const;

    // Schaden eines Treffers von Quelle src (Waffe oder Geschoss, Attributsatz) mit Abstand distance zum
    // Explosionszentrum (Sofortschüsse 0) auf target. shooter ist der Träger (Ereignisse, killer). frame_seconds wie
    // frame_seconds_avg (Dauerschaden bei SPD 0). Einzige Stelle, die Gesundheit, Tod und killer schreibt.
    DamageResult apply_damage(units::UnitList& units, EventQueue& events, units::TypeId source_type,
                              units::UnitId shooter, vec3 source_position, units::Unit& target, float distance,
                              vec3 at, vec3 dir, float frame_seconds, uint64_t tick);

    uint32_t launch(const LaunchParams& p, uint64_t tick);
    void add_visual(const ShotVisual& v) { visuals_.push_back(v); }

    // Phase A: Geschosse fliegen time.seconds_avg weiter, Treffer gegen Einheitenkreise (ohne Schütze, tote und
    // verborgene) und den Strahltest; Treffer machen Schaden (bei RANGE > 0 im Umkreis mit Abfall). Sterbende
    // Einheiten werden nach kDyingTicks zu Dead. Schussbilder älter als ihr Leben fallen weg.
    void tick(units::UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick);

    // Geschosse als Lichtpunkte, Schussbilder als Streifen und Mündungsfeuer (ABWEICHUNG: Formen schlicht, siehe
    // projectiles.cpp), alles im Durchgang Additive.
    void draw(render::SceneSink& sink, const world::CameraView& view, const DrawTime& time) const;

    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const std::vector<ShotVisual>& visuals() const { return visuals_; }
    const CombatCounters& counters() const { return counters_; }
    // Sterbende werden nach so vielen Ticks Dead (ABWEICHUNG: im Original über das Ende der Todesanimation).
    static constexpr uint32_t kDyingTicks = 60;

    // Vergessen, was zur Einheit gehört (Aufräumen).
    void forget(units::UnitId id);
    void clear();

private:
    const units::AttrTable& attr_;
    const units::WeaponMods& mods_;
    RayTest ray_;
    CombatValuesFn values_;
    std::function<render::TextureId(std::string_view)> textures_;
    units::Invulnerability invulnerable_{};

    mutable std::unordered_map<units::UnitId, float> armor_;  // Panzerung je Einheit
    mutable std::unordered_map<units::UnitId, float> armor_max_;
    std::unordered_map<units::UnitId, uint64_t> dying_since_;
    std::vector<Projectile> projectiles_;
    std::vector<ShotVisual> visuals_;
    CombatCounters counters_;
    uint32_t next_id_ = 1;
};

}  // namespace restta::game
