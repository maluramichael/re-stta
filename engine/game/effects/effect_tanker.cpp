// The end of a tanker (tanker_explode_44ef90): five big chunks, blood in all directions and a model of flying pieces.
// The body is drawn by units::UnitDrawer, which swaps it for tankerexplode.pow. The original asks for a flash too, at a
// point "e" that this model does not have, so there is none.
#include "game/effects/effects.h"
#include "game/units/unit_draw.h"

#include <cmath>

namespace restta::game::effects {

namespace {

constexpr int kChunks = 5;
constexpr int kBloodBursts = kChunks * 10;  // ten with every chunk (explosion_effect_44f270)
constexpr float kBloodSpeed = 20.0f;
constexpr float kBloodHalf = 7.0f * 0.22f;  // size of the message times 0x55c4a4
constexpr uint8_t kTankerBlood = 2;

}  // namespace

void EffectSystem::tanker_destroyed(vec3 at, float yaw) {
    // A size of 20 to 79 percent of twice the model.
    for (int i = 0; i < kChunks; ++i)
        throw_chunks(
            at, 1,
            {Mesh::TankerChunk, 1, random(4666.0f, 6999.0f), static_cast<float>(rand_.next() % 60 + 20) * 0.02f});
    tanker_blood(at);
    if (!gibs_model_.model) return;
    Gibs g{at, yaw, anim::AnimationPlayer(*gibs_model_.model)};
    if (g.player.play("explode", 1.0f, anim::EndMode::Hold)) gibs_.push_back(g);
}

void EffectSystem::tanker_blood(vec3 at) {
    // gib_blood_spawn_42e760: 0 to 3 drops a burst with speeds 20, 20 and 19, the first one with a splat at one time in
    // three. The direction is any (vec_jitter_rotate_42e970 turns straight up by as much as half a circle about x and
    // y).
    for (int burst = 0; burst < kBloodBursts; ++burst) {
        const int count = rand_.next() % 4;
        const float a = random(-kPi, kPi), b = random(-kPi, kPi);
        const vec3 dir{std::sin(b), -std::sin(a) * std::cos(b), std::cos(a) * std::cos(b)};
        float speed = kBloodSpeed;
        for (int i = 0; i < count; ++i) {
            Particle* p = spawn({kTankerBlood, random(0.9f, 1.1f) * kBloodHalf, 0.0f, 9.0f, Blend::Alpha}, at);
            if (!p) return;
            p->motion = Motion::Drop;
            p->velocity = dir * speed;
            p->splat = i == 0 && rand_.next() % 3 == 0;
            speed -= static_cast<float>(i);
        }
    }
}

void EffectSystem::draw_gibs(render::SceneSink& sink, const world::CameraView& view, const Gibs& g,
                             const DrawTime& time) const {
    const assets::PdoModel& model = *gibs_model_.model;
    anim::Pose pose;
    g.player.pose_at(time, *gibs_model_.pools, 0, pose);
    // No test against the frustum: the pieces leave the sphere of the model.
    render::MeshDrawParams params;
    params.model_to_world = units::unit_model_to_world(g.position, g.yaw);
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = gibs_model_.lighting;
    params.texture_alpha = gibs_model_.texture_alpha;
    (void)render::draw_mesh(sink, model.levels[0], {pose.nodes, gibs_model_.textures}, params);
}

}  // namespace restta::game::effects
