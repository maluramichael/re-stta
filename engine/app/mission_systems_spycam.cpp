// Spy cam of the scout suit in the mission (game/spycam.h): input, picture and view while it flies.
#include "app/mission_systems.h"

#include <algorithm>
#include <cmath>

namespace restta::app {

namespace {

constexpr int kSpyCamMode = 0x10;     // user input +0x50
constexpr int kSpyCamCommand = 0x1e;  // user input +0x68: Space and Esc cancel

// Level record +0xa0: the camera keeps this far from the edges of the map.
float spy_cam_border(const std::string& level) {
    if (level == "C3M1") return 1.0f;
    return level == "C3M7" ? 0.0f : 100.0f;
}

}  // namespace

EngineMissionScene::EyeView look_from(vec3 eye, vec3 direction) {
    constexpr float kQuarterTurn = restta::kPi * 0.5f;
    EngineMissionScene::EyeView view;
    view.pose.eye = eye;
    view.pose.target = eye + direction;
    view.pose.distance = 0.0f;
    view.pose.look_yaw = std::atan2(direction.y, direction.x) - kQuarterTurn;
    view.pose.look_pitch = kQuarterTurn + std::asin(std::clamp(direction.z, -1.0f, 1.0f));
    view.pose.yaw = view.pose.look_yaw - restta::kPi;  // the compass reads the angle of the orbit camera
    view.pose.pitch = kQuarterTurn - view.pose.look_pitch;
    return view;
}

void MissionSystems::make_spycam() {
    const world::World& world = scene_.world();
    const std::string level{scene_.level().name};
    const float border = spy_cam_border(level);
    const world::Box box = world.heightfield().bounds();
    game::SpyCamSystem::Map map;
    map.blocked = [ray = game::ray_test_for(world)](vec3 a, vec3 b) { return ray(a, b).has_value(); };
    map.ground = [&world](float x, float y, float z) { return world.ground_below(x, y, z); };
    map.min = {box.min.x + border, box.min.y + border};
    map.max = {box.max.x - border, box.max.y - border};
    map.ceiling = border > 0.5f && border < 5.0f ? 40.0f : 100.0f;  // message 1 of scout_cam_message_41e420
    const game::units::AttrStats& stats = (*attr_)[game::kSpyCamType].stats;
    spycam_ = std::make_unique<game::SpyCamSystem>(game::SpyCamSystem::Specs{stats.spd, stats.hp}, std::move(map));
    spycam_->set_down([this](game::units::UnitId id) { return weapons_->down(id); });
    spycam_->set_sound([this](std::optional<vec3> at) {
        if (audio_) spycam_channel_ = audio_->follow_effect(spycam_channel_, game::kSpyCamSound, at);
    });
    if (services_.textures) spycam_ring_ = services_.textures->get_id("sprites/effects/circle.ppm");
}

void MissionSystems::steer_spycam(const input::InputFrame& in) {
    const input::MouseFrame& m = in.mouse();
    game::SpyCamInput input;
    input.dx = m.dx;
    input.dy = m.dy;
    input.forward = (m.buttons & platform::MouseLeft) != 0;
    input.back = (m.buttons & platform::MouseRight) != 0;
    spycam_->steer(in.focus_lost() ? game::SpyCamInput{} : input);
}

// Every command of the keyboard is silent while the camera flies, Space and Esc take it back.
bool MissionSystems::spycam_action(const input::ActionEvent& e) {
    if (!spycam_open()) return false;
    if (e.action == input::Action::CancelCommand || e.action == input::Action::GameMenu) close_spycam();
    return true;
}

void MissionSystems::close_spycam() {
    if (!spycam_) return;
    spycam_->close();
    present_spycam();
}

std::optional<EngineMissionScene::EyeView> MissionSystems::spycam_view() const {
    if (!spycam_open()) return std::nullopt;
    EngineMissionScene::EyeView view = look_from(spycam_->flying().position, spycam_->direction());
    view.fov = game::kSpyCamFov;
    view.mode = kSpyCamMode;
    view.command = kSpyCamCommand;
    return view;
}

void MissionSystems::present_spycam() {
    const bool open = spycam_open();
    if (open == spycam_shown_) return;
    spycam_shown_ = open;
    if (services_.capture_mouse) services_.capture_mouse(open);
    if (!hud_) return;
    if (!open) return hud_->set_scope({});
    hud_->set_scope([this](ui::Canvas& canvas, const ui::TextRenderer& text, float width, float height) {
        if (!spycam_open()) return;
        ui::ingame::draw_spycam(canvas, text, spycam_ring_, {spycam_->flying(), spycam_->capacity(), width, height});
    });
}

}  // namespace restta::app
