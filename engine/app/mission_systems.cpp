// Systeme des Einsatzes zusammengesteckt (app/mission_systems.h).
#include "app/mission_systems.h"

#include "app/command_line.h"
#include "app/debug_console.h"
#include "assets/b2d.h"
#include "core/log.h"
#include "game/campaign.h"
#include "game/units/platoon_presets.h"
#include "game_data/mission_interface.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/c1m4.h"
#include "mission/scripts/c1m6.h"
#include "mission/scripts/c1m7.h"
#include "nav/nav_file.h"
#include "render/projection.h"
#include "render/scene_state.h"
#include "ui/frontend/frontend_table.h"
#include "ui/ingame/hud_table.h"
#include "ui/ingame/ui_scale.h"
#include "world/sse_file.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace restta::app {

namespace units = game::units;

namespace {

void log_diag(const char* what, const Diagnostics& diag) {
    for (const Diagnostic& d : diag) {
        if (d.line > 0)
            log::warn("%s, Zeile %d: %s (%s)", what, d.line, d.text.c_str(), d.code.c_str());
        else
            log::warn("%s: %s (%s)", what, d.text.c_str(), d.code.c_str());
    }
}

// Bildschirmpunkt (logische Pixel) eines Weltpunkts, leer hinter der nahen Ebene (wie world_to_screen, ohne Grenzen).
std::optional<vec2> screen_of(const world::CameraView& cv, vec3 p, float* depth = nullptr) {
    const vec3 v = transform_point(cv.world_to_view, p);
    if (!(v.z < -cv.view.near_z)) return std::nullopt;
    const render::ScreenVertex s = render::project(render::derive_terms(cv.view), v);
    if (!std::isfinite(s.x) || !std::isfinite(s.y)) return std::nullopt;
    if (depth) *depth = -v.z;
    return vec2{s.x, s.y};
}

}  // namespace

uint32_t mission_sound_group(std::string_view level) {
    // Seit Welle 7 (Berichte der Skript-Pakete, Werte im Code von Create, Datentests): C1M1B 0x4e8df0, C1M1C 0x4e9b10,
    // C1M2 bis C1M5 aus den Handlern fn_4b1a30, c1m3, fn_4b5460, fn_4b6d20.
    struct Group {
        std::string_view level;
        uint32_t mask;
    };
    static constexpr Group kGroups[] = {
        {"C1M1A", 0x4000000u}, {"C1M1B", 0x8000000u}, {"C1M1C", 0x10000000u}, {"C1M1D", 0x20000000u},
        {"C1M2", 0x40u},       {"C1M3", 0x80u},       {"C1M4", 0x100u},       {"C1M5", 0x200u},
    };
    for (const Group& g : kGroups)
        if (files::iequals(level, g.level)) return g.mask;
    return 0;
}

// Weltabfragen unter dem Zeiger (ui/ingame/gestures.h)

// Umsetzung von WorldPicker über die zuletzt gezeichnete Ansicht der Szene: Einheiten über ihre Bildschirmlage (Mitte
// in halber Höhe wie das Klickziel unit:), Boden über einen Strahl aus dem Augpunkt gegen World::raycast.
// ABWEICHUNG: Das Original sucht über pick_under_cursor_47fc30 im Kugelbaum (Reichweite 1000); hier genügt der
// Abstand in Pixeln zur Bildschirmlage (Radius der Einheit projiziert, mindestens 12 Pixel).
class MissionSystems::Picker final : public ui::ingame::WorldPicker {
public:
    Picker(const EngineMissionScene& scene, const units::UnitList& units) : scene_(scene), units_(units) {}

    units::UnitId unit_at(int x, int y) const override {
        const world::CameraView* cv = scene_.last_view();
        if (!cv) return units::kNoUnit;
        units::UnitId best = units::kNoUnit;
        float best_d = 1e30f;
        units_.for_each([&](const units::Unit& u) {
            if (!u.alive() || u.has(units::UnitHidden)) return;
            float depth = 0.0f;
            const auto s = screen_of(*cv, u.position + vec3{0.0f, 0.0f, u.height * 0.5f}, &depth);
            if (!s) return;
            const float scale = std::fabs(cv->view.scale_x) / std::max(depth, 0.1f);
            const float r = std::max(12.0f, std::max(u.radius, u.height * 0.5f) * scale);
            const float dx = s->x - static_cast<float>(x), dy = s->y - static_cast<float>(y);
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= r && d < best_d) {
                best = u.id;
                best_d = d;
            }
        });
        return best;
    }

    units::UnitId fallen_at(int x, int y) const override {
        constexpr float kReach = 16.0f;  // pixels, at least
        const world::CameraView* cv = scene_.last_view();
        if (!cv) return units::kNoUnit;
        units::UnitId best = units::kNoUnit;
        float best_d = 1e30f;
        units_.for_each([&](const units::Unit& u) {
            if (u.alive() || u.has(units::UnitHidden) || u.side != units::Side::Human || u.platoon_slot < 0) return;
            float depth = 0.0f;
            const auto s = screen_of(*cv, u.position, &depth);
            if (!s) return;
            // The body lies: as wide as the soldier was high.
            const float reach = std::max(kReach, u.height * 0.5f * std::fabs(cv->view.scale_x) / std::max(depth, 0.1f));
            const float d = std::hypot(s->x - static_cast<float>(x), s->y - static_cast<float>(y));
            if (d > reach || d >= best_d) return;
            best = u.id;
            best_d = d;
        });
        return best;
    }

    std::vector<units::UnitId> units_in_rect(const ui::RectF& r) const override {
        std::vector<units::UnitId> out;
        const world::CameraView* cv = scene_.last_view();
        if (!cv) return out;
        units_.for_each([&](const units::Unit& u) {
            if (!u.alive() || u.has(units::UnitHidden)) return;
            const auto s = screen_of(*cv, u.position + vec3{0.0f, 0.0f, u.height * 0.5f});
            if (s && r.contains(s->x, s->y)) out.push_back(u.id);
        });
        return out;
    }

    std::optional<vec3> ground_at(int x, int y) const override {
        const world::CameraView* cv = scene_.last_view();
        if (!cv) return std::nullopt;
        // Umkehrung von render::project bei z = -1 im Sichtraum (w = 1): x = (sx - mitte) / Maßstab.
        const render::ProjectionTerms t = render::derive_terms(cv->view);
        if (t.scale_x == 0.0f || t.scale_y == 0.0f) return std::nullopt;
        const vec3 dir_view{(static_cast<float>(x) - t.center_x) / t.scale_x,
                            (static_cast<float>(y) - t.center_y) / t.scale_y, -1.0f};
        const mat4 view_to_world = inverse(cv->world_to_view);
        const vec3 dir = transform_dir(view_to_world, dir_view);
        const auto hit = scene_.world().raycast(world::Ray{cv->eye, dir}, 4000.0f);
        if (hit) return hit->point;
        // Ohne Treffer: Schnitt mit der Ebene der Bodenhöhe unter dem Augpunkt (flacher Boden außerhalb der Objekte).
        if (dir.z >= -1e-6f) return std::nullopt;
        const float z0 = scene_.ground_height(cv->eye.x, cv->eye.y).value_or(0.0f);
        const float k = (z0 - cv->eye.z) / dir.z;
        if (!(k > 0.0f)) return std::nullopt;
        return cv->eye + dir * k;
    }

private:
    const EngineMissionScene& scene_;
    const units::UnitList& units_;
};

// Aufbau

namespace {

// Ausgang für on_mission_end (Lua, englisch; docs/modding.md).
const char* mission_outcome_text_en(mission::MissionOutcome outcome) {
    switch (outcome) {
        case mission::MissionOutcome::Won:
            return "won";
        case mission::MissionOutcome::Lost:
        case mission::MissionOutcome::LieutenantDead:
            return "lost";
        case mission::MissionOutcome::Restart:
            return "restart";
        default:
            return "aborted";
    }
}

}  // namespace

MissionSystems::MissionSystems(EngineMissionScene& scene, MissionSystemsServices services)
    : scene_(scene), services_(std::move(services)), rt_(scene.runtime()), catalog_(units::type_table()) {
    // Licht im Sichtraum wie restta_unitshot und restta_modelshot (Grundfarbe 60, ein Licht von vorn links oben).
    // ABWEICHUNG: Das Original rechnet die Weltlichter der Karte je Bild in den Sichtraum um (Bericht w6-einheit).
    light_ = render::Light{restta::normalize(vec3{0.5f, -0.35f, -0.8f}), 1.0f, {195.0f, 195.0f, 195.0f}};

    using S = MissionLoadStep;
    scene_.add_load_hook(S::Nav, [this](Diagnostics* d) { return load_nav(d); });
    scene_.add_load_hook(S::Managers, [this](Diagnostics* d) { return load_managers(d); });
    scene_.add_load_hook(S::Sound, [this](Diagnostics* d) { return load_sound(d); });
    scene_.add_load_hook(S::Objects, [this](Diagnostics* d) { return load_objects(d); });
    scene_.add_load_hook(S::StrikeTeam, [this](Diagnostics* d) { return load_strike_team(d); });
    scene_.add_load_hook(S::Script, [this](Diagnostics* d) { return load_script(d); });

    // Phase Input: HUD-Knöpfe, dann Gesten (architektur.md 14 Verbindungen 2); die Belegung (Tasten) über das HUD.
    scene_.add_input_hook([this](const input::InputFrame& in, const FrameTime& t) { tick_input(in, t); });
    scene_.set_modal([this](const input::InputFrame& in) { return menu_tick(in); });
    scene_.set_action_sink([this](const input::ActionEvent& e) {
        if (!hud_ || scope_action(e)) return;
        if (e.action == input::Action::GameMenu) return open_pause_menu();
        ui::ingame::HudContext ctx{rt_.units(), rt_.commands(), rt_.events()};
        if (!hud_->on_action(e, ctx)) log::debug("Einsatz: Aktion %u ohne Empfänger", static_cast<unsigned>(e.action));
    });

    rt_.add(MissionStage::A, [this](const FrameTime& t) {
        if (movement_) movement_->tick(rt_.units(), rt_.events(), t, t.tick);
        // Vorbereitung Welle 10 (13.75): Wecken schlafender Einheiten für alle Einsätze (Platzhalter bis w10-wecken).
        (void)wake_.update(rt_.units(), rt_.events(), t.tick);
        teleporters_.tick(rt_.units(), rt_.events(), t, ground());  // Transportsteine (C3M2, C3M7)
        if (projectiles_) projectiles_->tick(rt_.units(), rt_.events(), t, t.tick);
    });
    rt_.add(MissionStage::B, [this](const FrameTime& t) {
        if (bugholes_) bugholes_->tick(rt_.units(), rt_.events(), t, t.tick);
        if (bug_ai_) bug_ai_->tick(rt_.units(), rt_.events(), t, t.tick);
    });
    rt_.add(MissionStage::C, [this](const FrameTime& t) { stage_c(t); });
    rt_.add(MissionStage::D, [this](const FrameTime& t) { stage_d(t); });
    rt_.add(MissionStage::E, [this](const FrameTime& t) { stage_e(t); });

    scene_.add_draw_hook([this](render::SceneSink& sink, const world::CameraView& view, const DrawTime& t) {
        draw_world(sink, view, t);
    });

    scene_.set_picture_pose([this](input::CameraPose& pose) {
        if (!effects_) return;
        const game::effects::ShakeAngles a = effects_->shake_at(pose.eye);
        pose.look_pitch += a.pitch;
        pose.look_yaw += a.yaw;
    });

    register_nodes_command();
}

MissionSystems::~MissionSystems() {
    // Destroy des Skripts und Ton des Einsatzes (sample_free_by_mask_4f4590, sound_stream_close_all_4f5230), solange
    // Einheiten und Ereignisse leben; Spieler der Einheiten vor der Modellbibliothek frei.
    if (menu_.is_open()) close_menu();
    if (scope_shown_ && services_.capture_mouse) services_.capture_mouse(false);
    if (mod_scripts_) mod_scripts_->mission_end(mission_outcome_text_en(rt_.outcome()));
    mod_scripts_.reset();
    if (controller_) controller_->destroy();
    // Vorbereitung Welle 10 (Audit nach Welle 9, Use-after-free): ~SequencePlayer gibt die Kamera frei
    // (hooks.camera(nullopt) -> sequence_camera -> hud_->set_letterbox). sequences_ ist vor hud_ deklariert und würde
    // erst nach dem HUD abgebaut; darum hier zuerst, solange HUD, Sperre und Einheiten leben.
    sequences_.reset();
    if (view_lock_.clear()) set_view_locked(false);
    if (audio_) audio_->end();
    if (drawer_) drawer_->clear();
    if (movement_) movement_->set_units(nullptr);
}

// Phase Input: HUD-Knöpfe, dann Gesten (architektur.md 14 Verbindungen 2); die Belegung (Tasten) über das HUD.
void MissionSystems::tick_input(const input::InputFrame& in, const FrameTime& t) {
    if (mod_scripts_) {
        for (const platform::Key k : in.presses())
            if (const std::string_view name = key_name(k); !name.empty()) mod_scripts_->key(std::string(name));
    }
    if (!hud_ || !gestures_) return;
    if (scope_open()) return steer_scope(in, t.tick);
    ui::ingame::HudContext ctx{rt_.units(), rt_.commands(), rt_.events()};
    hud_->tick_input(in, ctx);
    gestures_->tick(in, rt_.units(), rt_.commands(), rt_.events());
}

void MissionSystems::stage_c(const FrameTime& t) {
    tech_.tick(rt_.units(), rt_.events(), t);
    if (weapons_) weapons_->tick(rt_.units(), rt_.events(), t, t.tick);
    if (specialists_) specialists_->tick(rt_.units(), rt_.events(), static_cast<float>(t.seconds), t.tick);
    if (airstrikes_) airstrikes_->tick(rt_.units(), rt_.events(), static_cast<float>(t.seconds), t.tick);
    if (mines_) mines_->tick({rt_.units(), rt_.events(), t.seconds, t.tick});
    if (rockets_) rockets_->tick({rt_.units(), rt_.events(), t.seconds, t.tick});
    if (turrets_) turrets_->tick({rt_.units(), rt_.events(), t.seconds, t.tick});
    if (cloaks_) cloaks_->tick(rt_.units(), rt_.events(), t.seconds);
    lamps_.tick(rt_.events());
    if (medevac_) medevac_->tick(rt_.units(), rt_.events(), t.seconds);
    if (sniper_) sniper_->tick({rt_.units(), rt_.events(), t.seconds, t.tick});
    scope_seconds_ += t.seconds;
    present_scope();
}

void MissionSystems::stage_d(const FrameTime& t) {
    if (controller_) {
        controller_->tick(t.seconds);
        rt_.status() = controller_->status_view();
        if (holds_failure()) {
            if (menu_.kind() != ui::ingame::MenuKind::GameOver) show_result_screen();
            rt_.status().outcome = mission::MissionOutcome::Running;
        }
    }
    bridge_signals(t.tick);
    // Vorbereitung Welle 8 (13.27): Sequenzen nach dem Skript (SequenceStart aus demselben Tick), dann die
    // Rückholung (RetrievalBoatLanded aus dem Abspieler); ihre Ereignisse lesen Skript und HUD im nächsten Tick.
    if (sequences_) sequences_->tick(t.seconds);
    if (retrieval_) retrieval_->tick(t.seconds);
    // 13.20: Skripte, die selbst landen (C1M1B, C1M7: launch_v im ersten Tick), bekommen genau einen Tick; kam die
    // Marke nicht, setzt die Tabelle das Team ab (Vorschlag w7-einsatzstart, sonst stünde es bei (0, 0)).
    if (landing_fallback_) {
        landing_fallback_ = false;
        if (!landed_) land_from_table("ohne launch_v im ersten Tick");
    }
    if (hud_) {
        const input::CameraPose pose = scene_.camera_control().pose();
        hud_->set_compass(pose.yaw);
        hud_->tactical_map().set_camera(pose.eye, pose.target);
        hud_->update(rt_.units(), rt_.status());
    }
}

void MissionSystems::stage_e(const FrameTime& t) {
    if (audio_) {
        if (const world::CameraView* v = scene_.last_view()) audio_->update_listener(v->eye, v->world_to_view);
        audio_->tick();
    }
    if (drawer_) {
        prepare_drawer();
        drawer_->tick(rt_.units(), t, t.tick);
    }
    if (effects_ && projectiles_)
        effects_->tick(
            {&rt_.events(), &rt_.units(), projectiles_->visuals(), projectiles_->projectiles(), tech_.clouds()},
            static_cast<float>(t.seconds), t.tick);
    if (mod_scripts_) mod_scripts_->after_tick(rt_.events(), t.tick);
}

void MissionSystems::prepare_drawer() {
    Diagnostics diag;
    drawer_->prepare(rt_.units(), &diag);
    log_diag("Einheiten zeichnen", diag);
}

void MissionSystems::draw_world(render::SceneSink& sink, const world::CameraView& view, const DrawTime& t) {
    if (drawer_) drawer_->lamps().lamps.assign(lamp_list_.begin(), lamp_list_.end());
    if (drawer_) drawer_->draw(rt_.units(), sink, view, t);
    if (projectiles_) projectiles_->draw(sink, view, t);
    if (airstrikes_ && airstrike_drawer_) airstrike_drawer_->draw(airstrikes_->strikes(), sink, view, t);
    if (mines_ && mine_drawer_) mine_drawer_->draw(*mines_, sink, view, t);
    if (rockets_) game::draw_micro_rockets(rockets_->salvos(), sink, view, t);
    tech_.draw(sink, view);
    if (effects_) effects_->draw(sink, view, t);
}

ui::ingame::WorldPicker& MissionSystems::make_picker() {
    picker_ = std::make_unique<Picker>(scene_, rt_.units());
    return *picker_;
}

// Luftschlag (Phase C): Vorrat aus der Leveltabelle, Treffer über den Schadensweg der Geschosse.
void MissionSystems::make_airstrikes() {
    const mission::LevelEntry* level = mission::level_by_name(mission::level_table(), scene_.map_name());
    airstrikes_ = std::make_unique<game::AirstrikeSystem>(rt_.rng(), level ? level->air_strikes : 0,
                                                          (*attr_)[game::kAirstrikeType].stats.range);
    game::AirstrikeSystem::Hooks h;
    h.ground = ground();
    h.below = [w = &scene_.world()](vec3 p) { return w->ground_below(p.x, p.y, p.z); };
    h.targetable = [this](const units::Unit& u) { return ((*attr_)[u.type].flags & game::kAirstrikeTargetFlag) != 0; };
    h.damage = [this](units::UnitList& list, game::EventQueue& events, const game::AirstrikeHit& hit, uint64_t tick) {
        if (units::Unit* u = list.find(hit.target))
            (void)projectiles_->apply_damage(list, events, game::kAirstrikeType, hit.caller, hit.center, *u,
                                             hit.distance, u->position, hit.direction, 0.0f, tick);
    };
    h.sound = [this](int effect, std::optional<vec3> at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    };
    h.engine_sound = [this](int32_t channel, int effect, std::optional<vec3> at) -> int32_t {
        return audio_ ? audio_->follow_effect(channel, effect, at) : audio::kNoChannel;
    };
    h.explosion = [this](vec3 at, float size, uint64_t tick) {
        projectiles_->add_visual({game::ShotVisualKind::Blast, at, {size, 0.0f, 0.0f}, tick, game::kBlastTicks});
    };
    airstrikes_->set_hooks(std::move(h));
}

// Mines of the Combat Engineer (phase C): values from the attribute table, hits through the damage of the projectiles.
void MissionSystems::make_mines() {
    const units::AttrRecord& layer = (*attr_)[game::kMineLayerType];
    game::MineSpecs specs;
    specs.throw_range = layer.stats.range;
    if (layer.stats.spd > 0.0f) specs.interval = 1.0f / layer.stats.spd;
    if (layer.stats.ammo <= -1.0f) specs.per_throw = static_cast<int>(-layer.stats.ammo);
    specs.supply = layer.num_harness_clips * static_cast<int>((*attr_)[game::kMineAmmoType].stats.ammo);
    specs.range = (*attr_)[game::kMineType].stats.range;
    specs.clip = static_cast<int>((*attr_)[game::kMineAmmoType].stats.ammo);
    specs.clip_price = (*attr_)[game::kMineAmmoType].context_value;
    mines_ = std::make_unique<game::MineSystem>(rt_.rng(), specs);
    if (weapons_)
        weapons_->set_extra_supply([this](units::UnitId id, float& stock) {
            const int magazines = mines_->refill(id, stock);
            return magazines + (rockets_ ? rockets_->refill(id, stock) : 0);
        });
    game::MineSystem::Hooks h;
    h.below = [w = &scene_.world()](vec3 p) { return w->ground_below(p.x, p.y, p.z); };
    h.targetable = [this](const units::Unit& u) { return ((*attr_)[u.type].flags & game::kMineTargetFlags) != 0; };
    h.damage = [this](units::UnitList& list, game::EventQueue& events, const game::MineHit& hit, uint64_t tick) {
        if (units::Unit* u = list.find(hit.target))
            (void)projectiles_->apply_damage(list, events, game::kMineType, hit.owner, hit.center, *u, hit.distance,
                                             u->position, hit.direction, 0.0f, tick);
    };
    h.sound = [this](int effect, vec3 at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    };
    mines_->set_hooks(std::move(h));
}

// Micro rockets of the Marauder suits (phase C): values from the attribute table, hits through the damage of the
// projectiles, the explosion picture through their visuals.
void MissionSystems::make_micro_rockets() {
    const units::AttrRecord& launcher = (*attr_)[game::kMicroRocketType];
    game::MicroRocketSpecs specs;
    specs.reach = (*attr_)[game::kMicroRocketReachType].stats.range;
    specs.salvos = launcher.num_harness_clips;
    specs.pack_price = (*attr_)[game::kMicroRocketAmmoType].context_value;
    specs.blast = launcher.stats.range;
    rockets_ = std::make_unique<game::MicroRocketSystem>(rt_.rng(), specs);
    game::MicroRocketSystem::Hooks h;
    h.blocked = [ray = game::ray_test_for(scene_.world())](vec3 a, vec3 b) { return ray(a, b).has_value(); };
    h.targetable = [this](const units::Unit& u) {
        return ((*attr_)[u.type].flags & game::kMicroRocketTargetFlags) != 0;
    };
    h.damage = [this](units::UnitList& list, game::EventQueue& events, const game::RocketHit& hit, uint64_t tick) {
        if (units::Unit* u = list.find(hit.target))
            (void)projectiles_->apply_damage(list, events, game::kMicroRocketType, hit.owner, hit.center, *u,
                                             hit.distance, u->position, hit.direction, 0.0f, tick);
    };
    h.sound = [this](int effect, vec3 at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    };
    h.explosion = [this](vec3 at, float size, uint64_t tick) {
        projectiles_->add_visual({game::ShotVisualKind::Blast, at, {size, 0.0f, 0.0f}, tick, game::kBlastTicks});
    };
    rockets_->set_hooks(std::move(h));
}

// Twin50 and Twin80 (phase C): reload and range from their attribute rows, sight line of the weapons.
void MissionSystems::make_turrets() {
    const units::AttrRecord& small = (*attr_)[game::kTwin50Type];
    const units::AttrRecord& big = (*attr_)[game::kTwin80Type];
    game::TurretSpecs specs;
    if (small.stats.spd > 0.0f) specs.interval50 = 1.0f / small.stats.spd;
    if (big.stats.spd > 0.0f) specs.interval80 = 1.0f / big.stats.spd;
    specs.range80 = big.stats.range;
    game::TurretSystem::Hooks h;
    h.blocked = [this](const units::UnitList& list, const vec3& from, const vec3& to, units::UnitId turret,
                       units::UnitId target) {
        return weapons_ && weapons_->sight_blocked(list, {from, to, turret, target});
    };
    h.sound = [this](int effect, const vec3& at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    };
    turrets_ = std::make_unique<game::TurretSystem>(*projectiles_, specs, std::move(h));
}

// The cloak of the MISt (phase C after the weapons); the teleporters use it as well.
void MissionSystems::make_cloaks() {
    cloaks_ = std::make_unique<game::CloakSystem>();
    cloaks_->set_sound([this](int effect, vec3 at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    });
    teleporters_.set_cloak_hook([this](units::Unit& u, units::Cloak to) { cloaks_->set(u, to); });
}

// The medevac of the medic (phase C) and the marks over the fallen.
void MissionSystems::make_medevac() {
    const mission::LevelEntry* level = mission::level_by_name(mission::level_table(), scene_.map_name());
    medevac_ = std::make_unique<game::MedevacSystem>(level ? level->medevacs : 0);
    medevac_->set_voice([this](int entry) {
        if (audio_) audio_->play_voice(game::kMedevacVoiceGroup, entry);
    });
    const auto doc = assets::load_b2d(*services_.files, ui::ingame::kUnitIconB2d);
    if (!doc) return log::warn("medevac: %s", doc.error().c_str());
    fallen_icons_ =
        ui::ingame::load_fallen_icons(*doc, [t = services_.textures](std::string_view p) { return t->get_id(p); });
}

void MissionSystems::draw_fallen_marks(ui::Canvas& canvas, const ui::TextRenderer& text) const {
    const world::CameraView* view = scene_.last_view();
    if (!medevac_ || !view || scope_open() || view_lock_.held()) return;
    const ui::ingame::HudScale& scale = hud_->scale();
    std::vector<ui::ingame::FallenMark> marks;
    for (const auto& [id, f] : medevac_->fallen()) {
        const units::Unit* u = rt_.units().find(id);
        if (!u || u->has(units::UnitHidden)) continue;
        if (const auto s = screen_of(*view, u->position + vec3{0.0f, 0.0f, ui::ingame::kFallenMarkHeight}))
            marks.push_back({{s->x / scale.factor, s->y / scale.factor}, f.fate, f.left});
    }
    ui::ingame::ScaledCanvas hud(canvas, scale);
    ui::ingame::draw_fallen(hud, text, fallen_icons_, marks);
}

// The sniper scope of the MISt (phase C after the weapons).
void MissionSystems::make_sniper() {
    constexpr units::TypeId kMist = 124;
    sniper_ = std::make_unique<game::SniperSystem>(*weapons_, *projectiles_, rt_.rng(), (*attr_)[kMist].stats.size);
    sniper_->set_sound([this](int effect, vec3 at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    });
    scope_textures_ =
        ui::ingame::load_scope_textures([t = services_.textures](std::string_view p) { return t->get_id(p); });
    scene_.set_eye_view([this] { return scope_view(); });
}

void MissionSystems::steer_scope(const input::InputFrame& in, uint64_t tick) {
    const input::MouseFrame& m = in.mouse();
    scope_input_.dx = m.dx;
    scope_input_.dy = m.dy;
    scope_input_.wheel = m.wheel;
    scope_input_.shoot = (m.pressed & platform::MouseLeft) != 0;
    scope_input_.leave = scope_input_.leave || (m.pressed & platform::MouseRight) != 0;
    sniper_->steer(rt_.units(), scope_input_, tick);
    if (in.focus_lost()) scope_input_ = {};
    present_scope();
}

// Keypad and Esc arrive as actions (state_input_messages_47dfe0, state_reset_47ca20); every other command is silent
// while the scope is open. Without a command of the HUD the bindings report Esc as the menu key.
bool MissionSystems::scope_action(const input::ActionEvent& e) {
    if (!scope_open()) return false;
    if (e.action == input::Action::KeypadPlusHeld) scope_input_.zoom_in = e.a != 0;
    if (e.action == input::Action::KeypadMinusHeld) scope_input_.zoom_out = e.a != 0;
    if (e.action == input::Action::CancelCommand || e.action == input::Action::GameMenu) scope_input_.leave = true;
    return true;
}

// Pause menu and result screen

namespace {

constexpr int kMissionRetries = 2;    // global_5b7e90_set77c(2) when the mission is created
constexpr int kResultMusicTrack = 2;  // sound_stream_play_4f5260(2) in 0x530d80

}  // namespace

void MissionSystems::open_pause_menu() {
    if (!menu_.loaded() || menu_.is_open() || rt_.outcome() != mission::MissionOutcome::Running) return;
    menu_.open_pause(services_.volumes ? services_.volumes() : ui::ingame::MenuVolumes{});
    set_world_paused(true);
    log::info("Pause menu: open");
}

bool MissionSystems::menu_tick(const input::InputFrame& in) {
    if (!menu_.is_open()) return false;
    const std::optional<ui::ingame::MenuButton> choice = menu_.tick(in);
    if (services_.set_tooltip) services_.set_tooltip(menu_.tooltip());
    if (choice) menu_choice(*choice);
    return true;
}

void MissionSystems::menu_choice(ui::ingame::MenuButton choice) {
    using B = ui::ingame::MenuButton;
    if (choice >= B::SfxLess && choice <= B::SpeechMore) return change_volume(choice);
    log::info("Mission menu: button %d", static_cast<int>(choice));
    close_menu();
    switch (choice) {
        case B::Exit:
            rt_.request_end(mission::MissionOutcome::Aborted);
            break;
        case B::Restart:
        case B::OverRestart:
            rt_.request_end(mission::MissionOutcome::Restart);
            break;
        case B::OverExit:
            rt_.request_end(failed_);
            break;
        case B::OverRetry:
            if (!controller_) break;
            controller_->resume_mission();
            rt_.status() = controller_->status_view();
            if (audio_) (void)audio_->play_music(music_before_result_);
            break;
        default:
            break;  // Resume
    }
}

void MissionSystems::change_volume(ui::ingame::MenuButton arrow) {
    ui::ingame::MenuVolumes v = services_.volumes ? services_.volumes() : ui::ingame::MenuVolumes{};
    const int i = static_cast<int>(arrow) - static_cast<int>(ui::ingame::MenuButton::SfxLess);
    float& target = i / 2 == 0 ? v.effects : i / 2 == 1 ? v.music : v.speech;
    target = ui::ingame::volume_step(target, i % 2 == 0 ? -1 : 1);
    if (services_.set_volumes) services_.set_volumes(v);
    menu_.set_volumes(v);
}

void MissionSystems::close_menu() {
    menu_.close();
    if (services_.set_tooltip) services_.set_tooltip({});
    set_world_paused(false);
}

bool MissionSystems::holds_failure() const {
    return services_.result_screen && menu_.loaded() && !rt_.end_requested() &&
           (rt_.status().outcome == mission::MissionOutcome::Lost ||
            rt_.status().outcome == mission::MissionOutcome::LieutenantDead);
}

void MissionSystems::show_result_screen() {
    failed_ = rt_.status().outcome;
    if (scope_open()) {
        sniper_->close(rt_.units());
        present_scope();
    }
    ui::ingame::GameOverView v;
    v.lieutenant_dead = failed_ == mission::MissionOutcome::LieutenantDead;
    if (services_.locale && rt_.status().result_line >= 0)
        v.result_line = std::string(services_.locale->line(rt_.status().result_line));
    v.retries_left = std::max(0, kMissionRetries - rt_.status().retries);
    v.portrait = leader_portrait();
    menu_.open_game_over(std::move(v));
    set_world_paused(true);
    if (audio_) {
        music_before_result_ = audio_->music_track();
        (void)audio_->play_music(kResultMusicTrack);
    }
}

ui::TextureId MissionSystems::leader_portrait() {
    ui::TextureId id = ui::kNoTexture;
    rt_.units().for_each([&](const units::Unit& u) {
        if (!u.has(units::UnitLeader) || u.platoon_slot < 0 || static_cast<size_t>(u.platoon_slot) >= soldiers_.size())
            return;
        const auto& s = soldiers_[static_cast<size_t>(u.platoon_slot)];
        const auto faces = units::face_table();
        if (s && s->face >= 0 && s->face < static_cast<int>(faces.size()) && services_.textures)
            id = services_.textures->get_id(faces[static_cast<size_t>(s->face)].icon);
    });
    return id;
}

std::optional<EngineMissionScene::EyeView> MissionSystems::scope_view() const {
    const std::optional<game::SniperSystem::Eye> eye = sniper_ ? sniper_->eye(rt_.units()) : std::nullopt;
    if (!eye) return std::nullopt;
    constexpr float kQuarterTurn = restta::kPi * 0.5f;
    const float heading = std::atan2(eye->direction.y, eye->direction.x);
    EngineMissionScene::EyeView view;
    view.pose.eye = eye->position;
    view.pose.target = eye->position + eye->direction;
    view.pose.distance = 0.0f;
    view.pose.look_yaw = heading - kQuarterTurn;
    view.pose.look_pitch = kQuarterTurn + std::asin(std::clamp(eye->direction.z, -1.0f, 1.0f));
    view.pose.yaw = view.pose.look_yaw - restta::kPi;  // the compass reads the angle of the orbit camera
    view.pose.pitch = kQuarterTurn - view.pose.look_pitch;
    view.fov = game::scope_fov(sniper_->opened().zoom);
    return view;
}

void MissionSystems::present_scope() {
    const bool open = scope_open();
    if (drawer_)
        drawer_->set_scope_units(open ? sniper_->opened().unit : units::kNoUnit,
                                 open ? sniper_->glowing() : units::kNoUnit);
    if (open == scope_shown_) return;
    scope_shown_ = open;
    scope_input_ = {};
    if (services_.capture_mouse) services_.capture_mouse(open);
    if (!hud_) return;
    if (!open) return hud_->set_scope({});
    hud_->set_scope([this](ui::Canvas& canvas, const ui::TextRenderer& text, float width, float height) {
        if (!scope_open()) return;
        ui::ingame::draw_scope(canvas, text, scope_textures_,
                               {*sniper_->scope(), sniper_->clip(rt_.units()), scope_seconds_, width, height});
    });
}

mission::GroundFn MissionSystems::ground() const {
    const EngineMissionScene* s = &scene_;
    return [s](float x, float y) { return s->ground_height(x, y); };
}

// Einheiten

void MissionSystems::equip(units::Unit& u) {
    if (!weapons_) return;
    if (u.platoon_slot >= 0 && static_cast<size_t>(u.platoon_slot) < soldiers_.size() && soldiers_[u.platoon_slot]) {
        // Waffen aus der Ausrüstung des Soldaten (Plätze 0 und 1, Soldat +0x88/+0x8c, Nachricht 0x23c); Kampfgeschirr
        // (Typ 203) in der Ausrüstung: NumHarnessClips (vermutet, w6-waffen).
        const units::Soldier& s = *soldiers_[u.platoon_slot];
        const bool harness = std::find(s.equipment.begin(), s.equipment.end(), units::TypeId{203}) != s.equipment.end();
        const std::array<units::TypeId, 2> carried{s.equipment[units::kWeapon0], s.equipment[units::kWeapon1]};
        if (weapons_->equip(u, std::span<const units::TypeId>(carried), harness) > 0) return;
    }
    (void)weapons_->equip(u);
}

std::optional<game::CombatValues> MissionSystems::combat_values(const units::Unit& u) const {
    // Soldaten des Strike-Teams: Werteblock aus dem Zug (Nachricht 0x233, add_slot_block_4b1470); sonst die
    // Attributzeile des Typs (Vorgabe von ProjectileSystem).
    if (u.platoon_slot < 0 || static_cast<size_t>(u.platoon_slot) >= soldiers_.size() || !soldiers_[u.platoon_slot] ||
        !attr_)
        return std::nullopt;
    const units::AttrRecord* rec = attr_->find(u.type);
    game::CombatValues v = rec ? game::combat_values_from_attr(*rec) : game::CombatValues{};
    const units::Soldier& soldier = *soldiers_[u.platoon_slot];
    const units::SoldierStats s = units::effective_stats(soldier, *attr_);
    // Targeting systems and binoculars of the tech slots (ABWEICHUNG, game/tech.h).
    const auto [acc, range] =
        game::tech_bonus(soldier.equipment[units::kTech0], soldier.equipment[units::kTech1], *attr_);
    v.accuracy = s[static_cast<size_t>(units::SoldierStat::Acc)] + acc;
    v.sight_range = s[static_cast<size_t>(units::SoldierStat::Range)] + range;
    v.armor = s[static_cast<size_t>(units::SoldierStat::Arm)];
    return v;
}

units::UnitId MissionSystems::spawn(const mission::SpawnRequest& req) {
    if (!spawn_ctx_) return units::kNoUnit;
    const units::UnitId id = mission::spawn_unit(rt_.units(), req, *spawn_ctx_, &report_);
    if (id == units::kNoUnit) {
        log::warn("Einsatz: Einheit nicht angelegt (Typ %d %s, Modell %s)", req.type, req.type_name.c_str(),
                  req.model.c_str());
        return id;
    }
    if (units::Unit* u = rt_.units().find(id)) equip(*u);
    rt_.events().push(game::EventKind::UnitCreated, id);
    return id;
}

bool MissionSystems::remove(units::UnitId id) {
    if (!rt_.units().find(id)) return false;
    if (weapons_) weapons_->forget(id);
    if (projectiles_) projectiles_->forget(id);
    if (drawer_) drawer_->forget(id);
    rt_.units().remove(id);
    rt_.events().push(game::EventKind::UnitRemoved, id);
    return true;
}

// Oberfläche und Debug

void MissionSystems::draw_surface(ui::Canvas& canvas, const ui::TextRenderer& text) {
    if (hud_ && hud_->built()) {
        draw_fallen_marks(canvas, text);
        hud_->draw(canvas, text);
    }
    if (gestures_ && !scope_open() && !menu_.is_open()) gestures_->draw(canvas);
    draw_mods(canvas, text);
    menu_.draw(canvas, text);
}

void MissionSystems::draw_mods(ui::Canvas& canvas, const ui::TextRenderer& text) {
    if (!mod_scripts_) return;
    for (const mods::ModDraw& d : mod_scripts_->draws()) {
        const float x = static_cast<float>(d.x), y = static_cast<float>(d.y);
        if (d.bar) {
            const float w = static_cast<float>(d.w), h = static_cast<float>(d.h);
            canvas.quad(ui::kNoTexture, {x, y, x + w, y + h}, {}, 0xc0000000u);
            const auto red = static_cast<uint32_t>((1.0f - d.fraction) * 255.0f);
            const auto green = static_cast<uint32_t>(d.fraction * 255.0f);
            canvas.quad(ui::kNoTexture, {x, y, x + w * d.fraction, y + h}, {},
                        0xff000000u | (red << 16) | (green << 8));
        } else {
            ui::TextStyle style;
            style.font = ui::FontId::TextBlocks;
            style.shadow = true;
            (void)text.draw(canvas, d.text, x, y, style);
        }
    }
}

void MissionSystems::start_mod_scripts() {
    if (!services_.mods || services_.mods->mods.empty()) return;
    mods::ModMission m{rt_.units(), rt_.commands(), scene_.map_name(), {}, {}};
    m.screen = [this](vec3 p) -> std::optional<std::pair<int, int>> {
        const world::CameraView* view = scene_.last_view();
        if (!view) return std::nullopt;
        std::string ignored;
        const auto point = world_to_screen(*view, p, ignored);
        if (!point) return std::nullopt;
        return std::pair<int, int>{point->x, point->y};
    };
    if (const render::Renderer* r = services_.renderer)
        m.screen_size = [r]() {
            return std::pair<int, int>{r->display().logical_width(), r->display().logical_height()};
        };
    mod_scripts_ = std::make_unique<mods::ModScripts>(*services_.mods, std::move(m), rt_.seed());
    log::info("Mod-Skripte: %zu laufen, %zu gestoppt", mod_scripts_->running(), mod_scripts_->stopped());
    mod_scripts_->mission_start();
}

void MissionSystems::debug_layers(std::vector<ui::DebugLayer>& out) const {
    if (hud_) hud_->debug_layers(out);
    if (!menu_.is_open()) return;
    for (ui::DebugLayer& l : out) l.input = false;
    menu_.debug_layers(out);
}

void MissionSystems::register_nodes_command() {
    debug::Registry* r = debug::active();
    if (!r) return;
    reg_nodes_ = debug::Registration(
        *r, r->add("nodes", "nodes [NOTIZ|alle]: Knoten des Wegnetzes mit Notiz bzw. alle (Lage, Schalter, Region)",
                   [this](const debug::Args& a, debug::Output& out) {
                       if (!nav_) return debug::Outcome::failed("kein Wegnetz");
                       const std::string want = !a.empty() ? a[0] : std::string();
                       const bool all = files::iequals(want, "alle");
                       int n = 0;
                       for (size_t i = 0; i < nav_->nodes().size(); ++i) {
                           const nav::NavNode& k = nav_->node(static_cast<nav::NodeIndex>(i));
                           if (k.removed || (k.note.empty() && !all)) continue;
                           if (!want.empty() && !all && !files::iequals(k.note, want)) continue;
                           const auto region = nav_->region_at(k.pos);
                           out.print("knoten %zu notiz=%s lage=%.2f,%.2f,%.2f schalter=0x%08x region=%d", i,
                                     k.note.empty() ? "-" : k.note.c_str(), k.pos.x, k.pos.y, k.pos.z, k.flags,
                                     region ? static_cast<int>(*region) : -1);
                           ++n;
                       }
                       out.print("knoten: %d", n);
                       return debug::Outcome::done();
                   }));
    // Vorbereitung Welle 9 (13.43): Prüfsumme des Zustands für den Test auf Determinismus (mission/sim_hash.h).
    reg_simhash_ = debug::Registration(
        *r, r->add("simhash", "simhash: Prüfsumme des Spielzustands (Einheiten, Zufall, Ereignisse) und Tick",
                   [this](const debug::Args&, debug::Output& out) {
                       const uint64_t h =
                           mission::sim_hash(rt_.units(), rt_.rng().state(), rt_.events().next_seq() - 1);
                       out.print("simhash: %016llx", static_cast<unsigned long long>(h));
                       out.print("tick: %llu", static_cast<unsigned long long>(rt_.tick()));
                       return debug::Outcome::done();
                   }));
}

}  // namespace restta::app
