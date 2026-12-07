#include "game/units/damage.h"

#include <cmath>

namespace restta::game::units {

namespace {

// vec3_normalize_53ca50: Länge zum Quadrat gleich 0 oder ungeordnet (FCOMP setzt C3, test ah, 0x40) lässt den Vektor
// unverändert, sonst mal 1 / Länge.
vec3 normalize_like_original(vec3 v) {
    const float l2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (l2 == 0.0f || std::isnan(l2)) return v;
    const float inv = 1.0f / std::sqrt(l2);
    return {inv * v.x, inv * v.y, inv * v.z};
}

}  // namespace

DamageSource DamageSource::from_attr(const AttrRecord& r, vec3 position) {
    DamageSource s;
    s.type = r.id;
    s.flags = r.flags;
    s.health = r.stats.hp;
    s.armor = r.stats.arm;
    s.range = r.stats.range;
    s.speed = r.stats.spd;
    s.strength = r.stats.str;
    s.position = position;
    return s;
}

bool compute_hit(const DamageSource& src, const DamageTarget& dst, float distance, const vec3* at, const vec3* dir,
                 const vec3* normal, const WeaponMods& mods, float frame_seconds, const Invulnerability& invulnerable,
                 DamageHit& out) {
    out = DamageHit{};
    if (!(src.flags & kDamageSourceFlags)) return false;  // Logzeile 0x56bc90 mit dem Quelltyp
    if (dst.flags & kDamageSourceFlags) return false;

    // ORIGINAL: !(R > 0), NaN-Reichweite ergibt f = 1.
    float f = 1.0f;
    if (src.range > 0.0f) {
        if (distance > src.range) {
            out.range_clamped = true;  // Logzeile 0x56bc34
            distance = src.range;
        }
        f = kFalloffAtRange / src.range * distance + 1.0f;
    }
    out.falloff = f;

    const float m = mods.lookup(src.type, dst.type);
    out.d_health = m * src.health * f;
    out.d_armor = m * src.armor * f;
    if (!(src.flags & kFlagInstantDamage)) {
        if (src.speed > 0.0f) {
            out.d_health = out.d_health / src.speed;
            out.d_armor = out.d_armor / src.speed;
        } else {
            out.d_health = frame_seconds * out.d_health;
            out.d_armor = frame_seconds * out.d_armor;
        }
    }
    const bool safe =
        (invulnerable.terrans && (dst.flags & kFlagTerran)) || (invulnerable.arachnids && (dst.flags & kFlagArachnid));
    out.apply = !safe;

    out.at = at ? *at : dst.position;
    out.dir = dir ? *dir : normalize_like_original(out.at - src.position);
    out.normal = normal ? *normal : vec3{0, 0, 1};
    const float k = f * src.strength;
    out.push = {k * out.dir.x, k * out.dir.y, k * out.dir.z};
    out.mark400 = (src.flags & kFlagMark400) && (dst.flags & kFlagMark400);
    out.fx_bits = src.flags & dst.flags & kDamageFxFlags;
    out.source_type = src.type;
    out.source_flags = src.flags;
    return true;
}

void apply_hit(Vitals& v, float d_health, float d_armor, bool no_partial) {
    float& p = v.armor;
    float& g = v.health;
    if (!(p > 0.0f)) {
        g = d_health + g;
    } else {
        if (d_armor == 0.0f || std::isnan(d_armor)) return;
        const float t = -p / d_armor;
        p = p + d_armor;
        if (!(p > 0.0f))
            g = d_health + g;
        else if (!no_partial && !(t >= 1.0f))
            g = t * d_health + g;
    }
    if (!(g >= 0.0f)) g = 0.0f;
    if (!(p >= 0.0f)) p = 0.0f;
}

bool low_health_uses_health(TypeId t) {
    switch (t) {
        case 96:
        case 97:
        case 102:
        case 103:
        case 108:
        case 109:
        case 110:
        case 111:
        case 112:
        case 113:
        case 114:
        case 115:
        case 120:
        case 121:
        case 122:
        case 123:
        case 124:
        case 125:
        case 126:
        case 127:
        case 128:
        case 132:
        case 135:
        case 136:
        case 137:
        case 138:
        case 139:
        case 140:
        case 141:
        case 142:
        case 211:
        case 212:
        case 213:
            return true;
        default:
            return false;
    }
}

bool low_health(const Vitals& v, bool uses_health) {
    const float ratio = uses_health ? v.health / v.health_max : v.armor / v.armor_max;
    return !(ratio >= kLowHealthRatio);
}

uint32_t low_health_step(bool& reported, const Vitals& v, TypeId type, float d_health, MsvcRand& rng) {
    if (!reported && low_health(v, low_health_uses_health(type))) {
        reported = true;
        return kNotifyLowHealth;
    }
    if (!(d_health >= 0.0f)) {
        if (rng.next() % 100 < kPainChancePercent) return kNotifyPain;
    }
    return 0;
}

}  // namespace restta::game::units
