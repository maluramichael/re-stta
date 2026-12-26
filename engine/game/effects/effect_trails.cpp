// Smoke trails of rockets and air strike fighters (message 0x1313 to the trail manager, class 0xf2,
// smoketrail_manager_message_4a4b10): a ribbon that grows wider and fades as it ages.
#include "game/effects/effects.h"

#include <algorithm>
#include <cmath>

namespace restta::game::effects {

namespace {

struct TrailDef {
    float life;             // s
    float fade_from;        // share of the life
    float half, last_half;  // half width, m. Assumption: the two widths of the message are half widths.
    float alpha;
};
constexpr TrailDef kRocketTrail{1.0f, 0.5f, 0.1f, 0.75f, 220.0f};  // 0x456ad0
constexpr TrailDef kJetTrail{4.0f, 0.67f, 0.075f, 0.4f, 220.0f};   // 0x470c10
constexpr float kBreak = 30.0f;  // a source that moved further than this in one tick starts a new trail

const TrailDef& def_of(bool jet) {
    return jet ? kJetTrail : kRocketTrail;
}

}  // namespace

void EffectSystem::feed(const TrailSource& s) {
    for (Trail& t : trails_) {
        if (t.key != s.key || t.jet != s.jet || t.fed) continue;
        if (distance(t.nodes.back().position, s.position) > kBreak) continue;
        t.nodes.push_back({s.position});
        t.fed = true;
        return;
    }
    trails_.push_back({.key = s.key, .jet = s.jet, .fed = true, .nodes = {{s.position}}});
}

void EffectSystem::trails(const EffectInput& in, float dt) {
    for (Trail& t : trails_) {
        t.fed = false;
        for (TrailNode& n : t.nodes) n.age += dt;
        std::erase_if(t.nodes, [&](const TrailNode& n) { return n.age > def_of(t.jet).life; });
    }
    std::erase_if(trails_, [](const Trail& t) { return t.nodes.empty(); });
    for (const Projectile& p : in.projectiles)
        if (p.flight == ProjectileFlight::Rocket) feed({p.id, p.position, false});
    for (const TrailSource& s : in.jets) feed(s);
}

void EffectSystem::draw_trail(render::SceneSink& sink, const mat4& view, const Trail& t) const {
    const TrailDef& d = def_of(t.jet);
    const auto half = [&](float age) { return d.half + (d.last_half - d.half) * age / d.life; };
    const auto colour = [&](float age) {
        const float fade = std::max(0.0f, age / d.life - d.fade_from) / (1.0f - d.fade_from);
        const auto a = static_cast<uint32_t>(std::clamp(1.0f - fade, 0.0f, 1.0f) * d.alpha);
        return (a << 24) | 0x00ffffffu;
    };
    for (size_t i = 0; i + 1 < t.nodes.size(); ++i) {
        const TrailNode& from = t.nodes[i];
        const TrailNode& to = t.nodes[i + 1];
        const vec3 a = transform_point(view, from.position), b = transform_point(view, to.position);
        // Sideways on the screen: across the segment and the line of sight.
        const vec3 across = cross(b - a, a);
        const float len = length(across);
        if (len < 1e-5f) continue;
        const vec3 side = across / len;
        const vec3 wa = side * half(from.age), wb = side * half(to.age);
        const std::array<render::PolyVertex, 4> v = {{
            {a - wa, colour(from.age), 0.0f, 0.0f},
            {a + wa, colour(from.age), 1.0f, 0.0f},
            {b + wb, colour(to.age), 1.0f, 1.0f},
            {b - wb, colour(to.age), 0.0f, 1.0f},
        }};
        sink.submit_polygon(render::PolyKind::Alpha, v, trail_texture_);
    }
}

}  // namespace restta::game::effects
