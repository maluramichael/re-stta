// Picture of the micro rockets, see micro_rockets_draw.h.
#include "game/micro_rockets_draw.h"

#include "game/airstrike_draw.h"

namespace restta::game {

namespace {

constexpr float kTrailWidth = 0.18f;  // judged by eye
constexpr render::Argb kHead = 0xffffb060u;
constexpr render::Argb kTail = 0xff606468u;

}  // namespace

void draw_micro_rockets(const std::vector<MicroRocketSystem::Salvo>& salvos, render::SceneSink& sink,
                        const world::CameraView& view, const DrawTime& time) {
    for (const MicroRocketSystem::Salvo& s : salvos) {
        for (const MicroRocketSystem::Rocket& r : s.rockets) {
            if (!r.flying) continue;
            vec3 head = r.draw_position.at(time);
            // The newest entry of the trail is the position one tick ago.
            for (size_t i = 0; i < r.trail.size(); ++i) {
                draw_trail(sink, view, {head, r.trail[i], kTrailWidth, i == 0 ? kHead : kTail});
                head = r.trail[i];
            }
        }
    }
}

}  // namespace restta::game
