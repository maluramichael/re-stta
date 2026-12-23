// Systeme des Einsatzes zusammengesteckt (app/mission_systems.h).
#include "app/mission_systems.h"

#include "app/command_line.h"
#include "app/debug_console.h"
#include "assets/b2d.h"
#include "core/log.h"
#include "game/campaign.h"
#include "game/nova_bomb.h"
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
    scene_.add_input_hook([this](const input::InputFrame& in, const FrameTime& t) {
        if (mod_scripts_) {
            for (const platform::Key k : in.presses())
                if (const std::string_view name = key_name(k); !name.empty()) mod_scripts_->key(std::string(name));
        }
        if (!hud_ || !gestures_) return;
        if (scope_open()) return steer_scope(in, t.tick);
        ui::ingame::HudContext ctx{rt_.units, rt_.commands, rt_.events};
        hud_->tick_input(in, ctx);
        gestures_->tick(in, rt_.units, rt_.commands, rt_.events);
    });
    scene_.set_modal([this](const input::InputFrame& in) { return menu_tick(in); });
    scene_.set_action_sink([this](const input::ActionEvent& e) {
        if (!hud_ || scope_action(e)) return;
        if (e.action == input::Action::GameMenu) return open_pause_menu();
        ui::ingame::HudContext ctx{rt_.units, rt_.commands, rt_.events};
        if (!hud_->on_action(e, ctx)) log::debug("Einsatz: Aktion %u ohne Empfänger", static_cast<unsigned>(e.action));
    });

    rt_.add(MissionStage::A, [this](const FrameTime& t) {
        if (movement_) movement_->tick(rt_.units, rt_.events, t, t.tick);
        // Vorbereitung Welle 10 (13.75): Wecken schlafender Einheiten für alle Einsätze (Platzhalter bis w10-wecken).
        (void)wake_.update(rt_.units, rt_.events, t.tick);
        teleporters_.tick(rt_.units, rt_.events, t, ground());  // Transportsteine (C3M2, C3M7)
        if (projectiles_) projectiles_->tick(rt_.units, rt_.events, t, t.tick);
    });
    rt_.add(MissionStage::B, [this](const FrameTime& t) {
        if (bugholes_) bugholes_->tick(rt_.units, rt_.events, t, t.tick);
        if (bug_ai_) bug_ai_->tick(rt_.units, rt_.events, t, t.tick);
    });
    rt_.add(MissionStage::C, [this](const FrameTime& t) {
        if (weapons_) weapons_->tick(rt_.units, rt_.events, t, t.tick);
        if (specialists_) specialists_->tick(rt_.units, rt_.events, static_cast<float>(t.seconds), t.tick);
        if (airstrikes_) airstrikes_->tick(rt_.units, rt_.events, static_cast<float>(t.seconds), t.tick);
        if (mines_) mines_->tick({rt_.units, rt_.events, t.seconds, t.tick});
        if (cloaks_) cloaks_->tick(rt_.units, rt_.events, t.seconds);
        lamps_.tick(rt_.events);
        if (medevac_) medevac_->tick(rt_.units, rt_.events, t.seconds);
        if (sniper_) sniper_->tick({rt_.units, rt_.events, t.seconds, t.tick});
        scope_seconds_ += t.seconds;
        present_scope();
    });
    rt_.add(MissionStage::D, [this](const FrameTime& t) {
        if (controller_) {
            controller_->tick(t.seconds);
            rt_.status = controller_->status_view();
            if (holds_failure()) {
                if (menu_.kind() != ui::ingame::MenuKind::GameOver) show_result_screen();
                rt_.status.outcome = mission::MissionOutcome::Running;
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
            hud_->set_compass(scene_.camera_control().pose().yaw);
            hud_->update(rt_.units, rt_.status);
        }
    });
    rt_.add(MissionStage::E, [this](const FrameTime& t) {
        if (audio_) {
            if (const world::CameraView* v = scene_.last_view()) audio_->update_listener(v->eye, v->world_to_view);
            audio_->tick();
        }
        if (drawer_) {
            Diagnostics diag;
            drawer_->prepare(rt_.units, &diag);
            log_diag("Einheiten zeichnen", diag);
            drawer_->tick(rt_.units, t, t.tick);
        }
        if (effects_ && projectiles_)
            effects_->tick({&rt_.events, &rt_.units, projectiles_->visuals(), projectiles_->projectiles()},
                           static_cast<float>(t.seconds), t.tick);
        if (mod_scripts_) mod_scripts_->after_tick(rt_.events, t.tick);
    });

    scene_.add_draw_hook([this](render::SceneSink& sink, const world::CameraView& view, const DrawTime& t) {
        if (drawer_) drawer_->lamps().lamps.assign(lamp_list_.begin(), lamp_list_.end());
        if (drawer_) drawer_->draw(rt_.units, sink, view, t);
        if (projectiles_) projectiles_->draw(sink, view, t);
        if (airstrikes_ && airstrike_drawer_) airstrike_drawer_->draw(airstrikes_->strikes(), sink, view, t);
        if (mines_ && mine_drawer_) mine_drawer_->draw(*mines_, sink, view, t);
        if (effects_) effects_->draw(sink, view, t);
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

// Luftschlag (Phase C): Vorrat aus der Leveltabelle, Treffer über den Schadensweg der Geschosse.
void MissionSystems::make_airstrikes() {
    const mission::LevelEntry* level = mission::level_by_name(mission::level_table(), scene_.map_name());
    airstrikes_ = std::make_unique<game::AirstrikeSystem>(rt_.rng, level ? level->air_strikes : 0,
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
    mines_ = std::make_unique<game::MineSystem>(rt_.rng, specs);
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
        const units::Unit* u = rt_.units.find(id);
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
    sniper_ = std::make_unique<game::SniperSystem>(*weapons_, *projectiles_, rt_.rng, (*attr_)[kMist].stats.size);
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
    sniper_->steer(rt_.units, scope_input_, tick);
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
            rt_.status = controller_->status_view();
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
           (rt_.status.outcome == mission::MissionOutcome::Lost ||
            rt_.status.outcome == mission::MissionOutcome::LieutenantDead);
}

void MissionSystems::show_result_screen() {
    failed_ = rt_.status.outcome;
    if (scope_open()) {
        sniper_->close(rt_.units);
        present_scope();
    }
    ui::ingame::GameOverView v;
    v.lieutenant_dead = failed_ == mission::MissionOutcome::LieutenantDead;
    if (services_.locale && rt_.status.result_line >= 0)
        v.result_line = std::string(services_.locale->line(rt_.status.result_line));
    v.retries_left = std::max(0, kMissionRetries - rt_.status.retries);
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
    rt_.units.for_each([&](const units::Unit& u) {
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
    const std::optional<game::SniperSystem::Eye> eye = sniper_ ? sniper_->eye(rt_.units) : std::nullopt;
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
                               {*sniper_->scope(), sniper_->clip(rt_.units), scope_seconds_, width, height});
    });
}

mission::GroundFn MissionSystems::ground() const {
    const EngineMissionScene* s = &scene_;
    return [s](float x, float y) { return s->ground_height(x, y); };
}

// Ladeschritte

Status MissionSystems::load_nav(Diagnostics* diag) {
    // net_construct_48da00: Wegnetz der Karte (missions/<Level>/bstarnetwork.txt).
    const files::FileSystem& fs = *services_.files;
    const std::string& name = scene_.map_name();
    auto file = nav::load_nav_file(fs, name, diag);
    if (!file) {
        log::warn("Einsatz %s: kein Wegnetz (%s), Einheiten fahren geradeaus", name.c_str(), file.error().c_str());
        return Ok{};
    }
    auto mesh = nav::NavMesh::build(*file, diag);
    if (!mesh) {
        log::warn("Einsatz %s: Wegnetz nicht gebaut (%s)", name.c_str(), mesh.error().c_str());
        return Ok{};
    }
    nav_.emplace(mesh.take());
    log::info("Wegnetz %s: %zu Knoten, %zu Kanten, %zu Regionen", name.c_str(), nav_->nodes().size(),
              nav_->links().size(), nav_->regions().size());
    // Zählung "im Wegnetz" des Durchlaufs (w7-ablauf, 13.19): Punkt in einer Region (region_at ist 3D, die Einheiten
    // stehen auf dem Boden).
    scene_.set_nav_query([this](vec3 p) { return nav_ && nav_->region_at(p).has_value(); });
    return Ok{};
}

Status MissionSystems::load_managers(Diagnostics* diag) {
    const files::FileSystem& fs = *services_.files;
    auto attr = units::load_db_attr(fs, diag);
    if (!attr) return Error{"st_db_attr: " + attr.error()};
    attr_.emplace(attr.take());
    auto mods = units::load_weapon_mods(fs, diag);
    if (!mods) return Error{"ST_WeaponMods: " + mods.error()};
    mods_.emplace(mods.take());
    if (auto f = ai::load_formation_file(fs, diag))
        formations_ = f.take();
    else
        log::warn("formations.txt: %s", f.error().c_str());

    auto mf = mission::load_mission_files(fs, scene_.level(), catalog_, diag);
    if (mf) {
        files_.emplace(mf.take());
        log::info("Missionsdateien %s: Platzierung %s, %zu Datendateien, %zu Wanzenloch-Dateien",
                  scene_.map_name().c_str(), files_->placement ? "ja" : "nein", files_->data_files.size(),
                  files_->bugholes.size());
    } else {
        log::warn("Missionsdateien %s: %s", scene_.map_name().c_str(), mf.error().c_str());
    }

    const world::World& w = scene_.world();
    const nav::NavMesh* mesh = nav_ ? &*nav_ : nullptr;

    // Bewegung (Phase A, w6-bewegung): Werte aus st_db_attr (ohne Tabelle liefen alle Einheiten mit den
    // Soldatenwerten).
    movement_ = std::make_unique<mission::MovementSystem>(mesh, ground(), &formations_);
    movement_->set_attr_table(&*attr_);
    // Integration Welle 9 (Befund w9-c1m6): Boden unter der Einheit, Decken (Tunnel C1M7) zählen nicht.
    {
        const world::World* wp = &w;
        movement_->set_ground_below([wp](float x, float y, float z) { return wp->ground_below(x, y, z); });
    }
    // Integration Welle 8: Formationen der Befehle (UnitOrder::formation, Index der HUD-Knöpfe form_1..8 bzw. F1..F8)
    // über die Namen der Vorlagen; ohne sie galt jeder Index als "keine Formation" und Befehle übernahmen nur die
    // Abstände zum Schwerpunkt (standen alle auf einem Punkt, blieben sie dort).
    {
        std::vector<std::string> names;
        for (const std::string_view t : ui::ingame::formation_templates()) names.emplace_back(t);
        movement_->set_formation_names(std::move(names));
    }
    movement_->set_units(&rt_.units);

    // Geschosse und Waffen (Phase A bzw. C, w6-waffen).
    projectiles_ = std::make_unique<game::ProjectileSystem>(*attr_, *mods_, game::ray_test_for(w));
    projectiles_->set_combat_values([this](const units::Unit& u) { return combat_values(u); });
    projectiles_->set_texture_lookup([t = services_.textures](std::string_view p) { return t->get_id(p); });
    effects_ = std::make_unique<game::effects::EffectSystem>(
        *attr_, [w2 = &scene_.world()](float x, float y) { return w2->heightfield().height_at(x, y); });
    effects_->set_texture_lookup([t = services_.textures](std::string_view p) { return t->get_id(p); });
    effects_->set_detail(services_.particle_detail);
    weapons_ =
        std::make_unique<game::WeaponSystem>(catalog_, *attr_, *mods_, rt_.rng, *projectiles_, game::ray_test_for(w));
    weapons_->set_own_ray_test(game::own_ray_test_for(w));
    // Heilen und Reparatur (Phase C nach den Waffen).
    specialists_ = std::make_unique<game::SpecialistSystem>(game::SpecialistSystem::Armor{
        [this](const units::Unit& u) { return projectiles_->vitals(u); },
        [this](const units::Unit& u, float armor) { projectiles_->set_armor(u, armor); }});
    make_airstrikes();
    make_mines();
    make_cloaks();
    make_medevac();
    make_sniper();
    // Integration Welle 9 (w9-gefecht): ein Soldat mit Auftrag Move hält zum Kämpfen an, solange die Waffen es sagen.
    movement_->set_hold_source([this](const units::Unit& u) { return weapons_ && weapons_->halted(u.id); });
    // Without sight the reach is almost nothing: the soldier walks on until he sees (WeaponSystem::no_sight).
    const float mine_reach = game::mine_throw_reach((*attr_)[game::kMineLayerType].stats.range);
    movement_->set_attack_range_source([this, mine_reach](const units::Unit& u) {
        if (u.order.kind == units::OrderKind::LayMines) return mine_reach;
        if (!weapons_) return 0.0f;
        return weapons_->no_sight(u) ? 0.1f : weapons_->attack_range(u);
    });

    // Bug-KI (Phase B, w6-bugs), Zufall des Einsatzes.
    bug_ai_ = std::make_unique<ai::BugAi>(rt_.rng, mesh);

    // Modelle der Einheiten: eine Bibliothek je Einsatz (die Texturkennungen enden mit TextureRegistry::purge).
    gfx::TextureRegistry* reg = services_.textures;
    models_ = std::make_unique<gfx::ModelLibrary>(
        fs, [reg](std::string_view path) { return reg->get_id(path); },
        [reg](bool on) { return reg->set_low_res_all(on); });
    if (const Status st = models_->load_shared(diag); !st)
        log::warn("Modelle: gemeinsame Daten fehlen (%s), Einheiten ohne Modell", st.error().c_str());
    drawer_ = std::make_unique<units::UnitDrawer>(*models_, units::type_table());
    drawer_->set_attributes(&*attr_);
    // Sichtlinie und Längen des Niederschlags aus den Modellen (w10-gefecht-original, game/units/hit_volume.h).
    if (weapons_)
        weapons_->set_bodies(std::make_shared<units::ModelBodies>(
            *models_, [this](const units::Unit& u) { return drawer_->model_path(u); }));
    drawer_->set_texture_alpha([reg](render::TextureId id) { return reg->is_alpha(id); });
    load_smoke_wave();
    load_lamps();
    render::MeshLighting lighting;
    if (const units::LevelLight* ll = units::level_light(scene_.map_name())) {
        // Licht der Karte wie das Original (w7-strukturen, object_sample_rgb_4970c0, obj_fade_497250): Grundfarbe je
        // Einheit aus der Bodenfarbe plus Versatz des Levels, keine gerichteten Lichter (das Original hat keine
        // Sonne). Ohne Bodentreffer gilt die Grundfarbe 255 (Entscheidung 13.22, Bestätigung offen).
        lighting.ambient = {255.0f, 255.0f, 255.0f, 255.0f};
        drawer_->set_lighting(lighting);
        const world::World* w2 = &scene_.world();
        units::MapLight ml;
        ml.ground = [w2](vec3 p, float r) -> std::optional<uint32_t> {
            const auto h = w2->heightfield().height_at(p.x, p.y);
            if (!h || !(*h + r > p.z)) return std::nullopt;
            return w2->heightfield().colour_at(p.x, p.y);
        };
        ml.offset = ll->offset;
        drawer_->set_map_light(std::move(ml));
    } else {
        lighting.ambient = {60.0f, 60.0f, 60.0f, 255.0f};
        lighting.lights = std::span<const render::Light>(&light_, 1);
        drawer_->set_lighting(lighting);
    }
    airstrike_drawer_ = std::make_unique<game::AirstrikeDrawer>(
        *models_, lighting, [reg](render::TextureId id) { return reg->is_alpha(id); });
    mine_drawer_ = std::make_unique<game::MineDrawer>(
        *models_, game::MineDrawer::Look{lighting, (*attr_)[game::kMineType].stats.size,
                                         [reg](render::TextureId id) { return reg->is_alpha(id); },
                                         reg->get_id(game::kMineBlastTexture), reg->get_id(game::kMineBlinkTexture)});
    return Ok{};
}

void MissionSystems::load_smoke_wave() {
    const auto id = models_->load("Export/Pows/smokewave.pow", 1.0f);
    if (!id) {
        log::warn("effects: model smokewave: %s", id.error().c_str());
        return;
    }
    const gfx::LoadedModel* wave = models_->get(*id);
    if (!wave || wave->model.levels.empty()) return;
    const std::vector<mat4> pose = render::rest_pose(wave->model);
    std::vector<game::effects::RingCorner> corners;
    render::TextureId texture = render::kNoTexture;
    const auto& nodes = wave->model.levels[0].nodes;
    for (size_t j = 0; j < nodes.size(); ++j) {
        for (const assets::PdoTriangle& tri : nodes[j].triangles) {
            if (tri.material < wave->material_textures.size()) texture = wave->material_textures[tri.material];
            for (const uint32_t i : tri.v) {
                const assets::PdoVertex& v = nodes[j].vertices[i];
                corners.push_back({transform_point(pose[j], v.pos), v.u, v.v});
            }
        }
    }
    effects_->set_ring_mesh(std::move(corners), texture);
}

void MissionSystems::load_lamps() {
    gfx::TextureRegistry* reg = services_.textures;
    lamps_.start(scene_.level().lamps);
    drawer_->lamps().beam = reg->get_id("sprites/effects/light.ppm");
    drawer_->lamps().glow = reg->get_id("sprites/effects/fx_01.ppm");
    scene_.set_lamp_source(
        [this](const DrawTime& t) -> std::span<const render::Lamp> {
            lamp_list_.clear();
            rt_.units.for_each([&](const units::Unit& u) {
                if (!lamps_.lit(u)) return;
                const float yaw = u.draw_yaw.at(t).rad;
                lamp_list_.push_back(
                    {u.draw_position.at(t) + vec3{0.0f, 0.0f, 2.0f}, vec2{std::cos(yaw), std::sin(yaw)}});
            });
            return lamp_list_;
        },
        reg->get_id("sprites/effects/torchlight.ppm"));
}

Status MissionSystems::load_sound(Diagnostics*) {
    // voice_samples_load_4f45d0; Ereignisse zu Effekten und Sprechköpfe (w6-ton-einsatz). Regeln für Schuss, Treffer
    // und Tod setzt die Integration noch nicht (Effekt-IDs der Waffen nicht belegt), die Ereignisse bleiben stumm.
    if (!services_.sound) return Ok{};
    MissionAudioConfig c;
    c.language_ext = services_.language_ext;
    c.time = services_.time;
    audio_ = std::make_unique<MissionAudio>(*services_.sound, rt_.events, *services_.files, c);
    audio_->set_units(&rt_.units);
    return Ok{};
}

Status MissionSystems::load_objects(Diagnostics* diag) {
    // placement_file_import_487a90, mission_object_callbacks_register_4f0df0, misscont_spawn_uber_bugholes_4f1330
    // (Schritte 5 bis 7, mission/units.h).
    features_ = mission::map_features(scene_.world().map());
    spawn_ctx_.emplace(mission::SpawnContext{catalog_, *attr_});
    mission::SpawnContext& ctx = *spawn_ctx_;
    ctx.nav = nav_ ? &*nav_ : nullptr;
    ctx.files = files_ ? &*files_ : nullptr;
    ctx.features = features_;
    ctx.ground = ground();
    ctx.rng = &rt_.rng;
    ctx.diag = diag;
    const int placed = mission::spawn_placement(rt_.units, ctx, &report_);
    const int feat = mission::spawn_features(rt_.units, ctx, &report_);
    const int holes = mission::spawn_nav_objects(rt_.units, ctx, &report_);
    if (nav_) {
        const int stones = teleporters_.build(*nav_, features_, rt_.units);
        if (stones > 0) log::info("Transportsteine %s: %d", scene_.map_name().c_str(), stones);
    }
    log::info("Einheiten %s: %d aus der Platzierung, %d an Kartenobjekten, %d an Knoten", scene_.map_name().c_str(),
              placed, feat, holes);
    // Bug-Daten der Platzierung an die Bug-KI (w7-einsatzstart, ki-missionen.md 2.5; parse_state_lines_43e670).
    if (files_ && bug_ai_) {
        const int n = mission::apply_placement_bug_data(
            rt_.units, *files_, report_,
            [this](units::Unit& u, const mission::BugData& d) { mission::configure_bug(*bug_ai_, u, d); });
        if (n > 0) log::info("Bug-Daten der Platzierung %s: %d Einheiten", scene_.map_name().c_str(), n);
    }

    // Wanzenlöcher (w6-bugs): immer anlegen, auch ohne Löcher (Debug "bugs" mit der KI).
    mission::BugholeParams bp;
    bp.is_feature = mission::bughole_feature_check(scene_.world().map());
    const EngineMissionScene* s = &scene_;
    bp.camera_point = [s]() -> std::optional<vec3> {
        if (const world::CameraView* v = s->last_view()) return v->eye;
        return std::nullopt;
    };
    bugholes_ = std::make_unique<mission::Bugholes>(
        rt_.rng,
        [this](const mission::BugSpawnRequest& r) {
            mission::SpawnRequest q;
            q.type = r.type;
            q.side = r.side;
            q.position = r.position;
            q.yaw = r.yaw;
            return spawn(q);
        },
        bp);
    bugholes_->set_ai(bug_ai_.get());
    // Modell und Zustand der Wanzenlöcher für den Zeichner (w7-strukturen, Abbildung aus dem Bericht).
    if (drawer_) {
        drawer_->set_bughole_state([this](const units::Unit& u) -> std::optional<units::BugholeDraw> {
            const mission::Bughole* h = bugholes_ ? bugholes_->find(u.id) : nullptr;
            if (!h) return std::nullopt;
            units::BugholeDraw d;
            if (h->flags & mission::kHoleCage)
                d.shape = units::BugholeShape::Cage;
            else if (h->flags & mission::kHoleHopperCage)
                d.shape = units::BugholeShape::HopperCage;
            else if (h->flags & mission::kHoleTrainingCage)
                d.shape = units::BugholeShape::TrainingCage;
            else if (h->flags & mission::kHoleQueen)
                d.shape = units::BugholeShape::Queen;
            else
                d.shape = units::BugholeShape::Dynamic;
            using P = units::BugholePhase;
            if (h->kind == mission::HoleKind::Feature || h->kind == mission::HoleKind::SpawningPoint)
                d.phase = P::None;
            else if (h->state == mission::HoleState::Destroyed)
                d.phase = P::None;
            else if (h->state == mission::HoleState::Closed)
                d.phase = (h->flags & (mission::kHoleCage | mission::kHoleHopperCage | mission::kHoleTrainingCage))
                              ? P::Closed
                              : P::None;
            else if (h->state == mission::HoleState::Erupting)
                d.phase = P::Erupting;
            else
                d.phase = P::Open;
            return d;
        });
    }
    if (nav_) {
        static const std::vector<mission::MissionBughole> kNone;
        const std::vector<mission::MissionBughole>& bh = files_ ? files_->bugholes : kNone;
        const int n = bugholes_->create(*nav_, bh, scene_.level(), {rt_.units, &rt_.events, diag});
        log::info("Wanzenlöcher %s: %d, Grenze lebender Bugs %d", scene_.map_name().c_str(), n, bugholes_->bug_limit());
    }
    ctx.diag = nullptr;  // diag lebt nur im Ladeschritt
    return Ok{};
}

Status MissionSystems::load_strike_team(Diagnostics* diag) {
    // misscont_create_units_4f00e0 (Schritt 8): Strike-Team aus dem Zug, dann Waffen für alle Einheiten.
    mission::SpawnContext& ctx = *spawn_ctx_;
    if (const auto& p = scene_.platoon()) {
        soldiers_ = units::soldiers_from_platoon(p->file, catalog_, diag);
        equip_mandatory(p->file, diag);
        ctx.platoon = soldiers_;
    }
    ctx.diag = diag;
    const int team = mission::spawn_strike_team(rt_.units, ctx, &report_);
    ctx.diag = nullptr;
    rt_.units.for_each([&](units::Unit& u) { equip(u); });
    log::info("Strike-Team %s: %d Einheiten, Einheiten gesamt %zu", scene_.map_name().c_str(), team, rt_.units.size());
    // Debug "start" (w7-einsatzstart); das Absetzen folgt nach Create (load_script).
    start_dbg_ = std::make_unique<mission::StartDebug>(rt_.units, nav_ ? &*nav_ : nullptr, scene_.map_name());

    // Kameragruppen (Kamera folgt dem Strike-Team, architektur.md 14 Verbindungen 4).
    if (world::GameCamera* cam = scene_.camera()) cam->set_members(mission::camera_members(rt_.units));

    // Debug units, unit und Klickziel unit: (w6-einsatzeinheiten).
    unit_debug_ = std::make_unique<mission::UnitDebug>(rt_.units, catalog_);
    const EngineMissionScene* s = &scene_;
    unit_debug_->set_view_source([s]() -> std::optional<world::CameraView> {
        if (const world::CameraView* v = s->last_view()) return *v;
        return std::nullopt;
    });
    unit_debug_->set_names(report_.names);

    // HUD und Gesten (w6-hud), Game/hud.b2d über die Dateischicht.
    hud_ = std::make_unique<ui::ingame::Hud>();
    hud_->set_lamps(scene_.level().lamps);
    int w = 640, h = 480;
    if (services_.renderer) {
        w = services_.renderer->display().logical_width();
        h = services_.renderer->display().logical_height();
    }
    gfx::TextureRegistry* reg = services_.textures;
    if (const Status st = hud_->load(
            *services_.files, [reg](std::string_view p) { return reg->get_id(p); }, w, h);
        !st) {
        log::warn("HUD: %s", st.error().c_str());
    }
    if (const game_data::LocaleTable* loc = services_.locale)
        hud_->set_locale([loc](int line) { return std::string(loc->line(line)); });
    if (const Status st = menu_.load(*services_.files, [reg](std::string_view p) { return reg->get_id(p); }); !st)
        log::warn("Pause menu: %s", st.error().c_str());
    if (const game_data::LocaleTable* loc = services_.locale)
        menu_.set_locale([loc](int line) { return std::string(loc->line(line)); });
    menu_.layout(hud_->scale());
    picker_ = std::make_unique<Picker>(scene_, rt_.units);
    gestures_ = std::make_unique<ui::ingame::MissionGestures>(*picker_);
    gestures_->set_hud(hud_.get());
    connect_presentation();

    // Autopilot (Vorbereitung Welle 9, 13.46): Spielerbefehle aus Skripten über dieselbe Senke wie die Gesten;
    // Entwicklerbefehle nur mit --dev. Meldet seine Befehle nur mit Debug-Schnittstelle an.
    {
        const nav::NavMesh* mesh = nav_ ? &*nav_ : nullptr;
        autopilot_ =
            std::make_unique<mission::Autopilot>(rt_.units, rt_.commands, rt_.events, mesh, ground(), services_.dev);
        autopilot_->set_input_gate(services_.input_enabled);
        if (debug::Registry* r = debug::active()) autopilot_->register_debug(*r);
    }

    if (drawer_) {
        Diagnostics d;
        drawer_->prepare(rt_.units, &d);
        log_diag("Einheiten zeichnen", d);
        log::info("Einheiten zeichnen: %zu Spieler, %u Modelle geladen", drawer_->players(), drawer_->model_loads());
    }
    return Ok{};
}

Status MissionSystems::load_script(Diagnostics*) {
    // Abschnitt 10 von fn_4edb00: Missionsskript der Klasse aus Leveltabelle +0x00, Create am Ende der Ladeschritte.
    mission::MissionController::Links l;
    l.spawn = [this](const mission::SpawnRequest& req) { return spawn(req); };
    l.remove = [this](units::UnitId id) { return remove(id); };
    if (audio_) {
        // DialogueStarted legt MissionAudio ab; die Steuerung legt es ebenfalls ab (zwei Ereignisse je Dialog,
        // C1M1A wertet DialogueStarted nicht aus).
        l.play_dialogue = [this](int number, std::string_view name, const mission::DialogueDef& def) {
            audio_->play_dialogue(number, name, def);
        };
        l.play_music = [this](int track) { audio_->play_music(track); };
        l.play_effect = [this](int effect, std::optional<vec3> pos) { (void)audio_->play_effect(effect, pos); };
    }
    // Kamerafahrten der Skripte (Integration Welle 7, w7-hud-ton): GameCamera::begin_script, Eingabe gesperrt und
    // Kinobalken bis camera_release (camera_control_flag1_set_4f19e0, camera_control_end_4f1bc0). Das Ende der Fahrt
    // meldet die Szene je Tick mit ScriptSignal "camera" (EngineMissionScene::camera_tick).
    if (scene_.camera()) {
        l.camera_move = [this](vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, double seconds) {
            if (world::GameCamera* cam = scene_.camera())
                cam->begin_script(target_from, eye_from, target_to, eye_to, static_cast<float>(seconds));
            // Vorbereitung Welle 10 (Audit, 13.74): Sperre über den Besitzer der Ansicht.
            if (view_lock_.acquire(mission::ViewOwner::ScriptCamera)) set_view_locked(true);
            log::info("Kamerafahrt des Skripts: %.1f s, Eingabe gesperrt", seconds);
        };
        l.camera_release = [this]() {
            world::GameCamera* cam = scene_.camera();
            const bool was = cam && cam->script_active();
            const bool held = view_lock_.held_by(mission::ViewOwner::ScriptCamera);
            const bool freed = view_lock_.release(mission::ViewOwner::ScriptCamera);
            // Hält eine Sequenz die Kamera noch, bleibt deren Pose (die Sequenz setzt sie je Tick).
            if (cam && !view_lock_.held_by(mission::ViewOwner::Sequence)) cam->end_script();
            if (freed) set_view_locked(false);
            if (was || held)
                log::info("Kamerafahrt des Skripts beendet, %s",
                          freed ? "Eingabe frei" : "Eingabe bleibt gesperrt (Sequenz)");
        };
    }
    // ENDGAME (#3547): Kreisfahrt des Abspanns. orbit_camera_update_4ed6e0 setzt Lage und Drehung des Kameraknotens
    // je Bild direkt, ohne die Eingabe zu sperren (nur Esc zählt, set_flags_clear_unit_bits_4ed860) und ohne Balken.
    if (scene_.camera())
        l.camera_hold = [this](vec3 target, vec3 eye) {
            if (world::GameCamera* cam = scene_.camera()) cam->hold_script(target, eye);
        };
    if (const game_data::LocaleTable* loc = services_.locale)
        l.locale_text = [loc](int line) { return std::string(loc->line(line)); };
    // Vorbereitung Welle 8: Blick der Kamera für Skripte (C1M2 Explosionen neben der Kamera).
    l.camera_look = [this]() -> std::optional<mission::CameraLook> {
        const input::CameraPose& p = scene_.camera_control().pose();
        return mission::CameraLook{p.target, p.eye};
    };
    controller_ = std::make_unique<mission::MissionController>(
        mission::MissionController::Sim{scene_.level(), rt_.units, rt_.events, rt_.rng}, std::move(l));
    controller_->set_nav(nav_ ? &*nav_ : nullptr);
    controller_->set_world(&scene_.world());
    bridge_cursor_ = rt_.events.next_seq();
    // Vor Create: C1M2 startet die Sequenz DropShip schon in Create (Nachricht 1).
    make_sequences_and_retrieval();
    if (!controller_->load_script()) {
        log::info("Einsatz %s: kein Missionsskript für Klasse %d", scene_.map_name().c_str(),
                  scene_.level().script_class);
    }
    if (audio_) {
        // Create des Skripts (w6-ton-einsatz, Verbindung 2): Hörer zurück, Ladegruppe des Skripts.
        audio_->begin();
        sound_group_ = mission_sound_group(scene_.map_name());
        if (sound_group_) (void)audio_->load_group(sound_group_);  // Logzeile "Ton des Einsatzes: Ladegruppe ..."
    }
    controller_->create();
    rt_.status = controller_->status_view();
    // Marken aus Create (C1M1A find_special_units: Klappziele rot und blau gesperrt) sofort umsetzen, damit sie vor dem
    // ersten Tick wirken. (Bruch Integration Welle 6: Ereignisse der Ladeschritte tragen Tick 0 und gingen beim ersten
    // EventQueue::begin_tick verloren; seit der Vorbereitung von Welle 7 behält die Warteschlange sie, game/events.h.)
    bridge_signals(0);
    // Entscheidung 13.20: ohne Landung des Skripts nach der Tabelle absetzen, vor start() (Kamera über dem Team).
    if (!landed_) {
        const mission::StartPlacement* s = mission::find_start_placement(scene_.map_name());
        if (s && s->kind == mission::StartKind::ScriptLanding && controller_->script())
            landing_fallback_ = true;
        else
            land_from_table(controller_->script() ? "Skript landet nicht selbst" : "ohne Skript");
    }
    start_mod_scripts();
    return Ok{};
}

void MissionSystems::land_from_table(const char* why) {
    const mission::StartPlacement* s = mission::find_start_placement(scene_.map_name());
    if (!s) {
        log::warn("Startplatz %s: kein Eintrag in der Tabelle (%s)", scene_.map_name().c_str(), why);
        return;
    }
    const mission::StartLanding out =
        mission::land_at_start(rt_.units, *s, nav_ ? &*nav_ : nullptr, ground(), &formations_);
    if (!out.landed) {
        log::warn("Startplatz %s: nicht abgesetzt (%s)", scene_.map_name().c_str(), why);
        return;
    }
    log::info("%s (%s)", out.log_line.c_str(), why);
    after_landing(out, "tabelle");
    // Landung an das Skript melden wie 0x915 nach der Landung des Schiffs (seit der Vorbereitung von Welle 8 als
    // GameEvent DropshipLanded mit unit = kNoUnit, 13.27; die alten Marken je Level setzt bridge_legacy daraus).
    game::GameEvent e;
    e.kind = game::EventKind::DropshipLanded;
    e.pos = out.position;
    rt_.events.push(std::move(e));
}

void MissionSystems::after_landing(const mission::StartLanding& landing, const char* source) {
    landed_ = true;
    if (start_dbg_) start_dbg_->set_landing(landing, source);
    if (world::GameCamera* cam = scene_.camera()) cam->set_members(mission::camera_members(rt_.units));
}

// Pflicht aus missions/<level>/interface.txt [mandatory] (briefing_read_mandatory_52b7a0). In der Kampagne stellt das
// Platoon Setup sie sicher (LaunchTeam), dann ändert sich hier nichts; nur Direktstarts mit Vorlage ergänzen sie nach
// den Regeln von AutoSelect (game::complete_mandatory). C1M1C endete sonst im ersten Bild.
void MissionSystems::equip_mandatory(const game_data::PlatoonFile& platoon, Diagnostics* diag) {
    if (!attr_ || !services_.files) return;
    auto mi = game_data::load_mission_interface(*services_.files, scene_.map_name());
    if (!mi || mi->mandatory.empty()) return;
    const game_data::InterfaceTable it = game_data::resolve_mission_interface(*mi, catalog_);
    const units::LoadoutCatalog items = units::loadout_catalog(units::type_table());
    const units::LoadoutContext loadout{*attr_, items, {}};
    const units::PlatoonUpgrades upgrades = game::platoon_upgrades(platoon, catalog_);
    const ui::frontend::LevelTeamLimit* lim = ui::frontend::level_team_limit(scene_.map_name());
    const game::TeamContext team{loadout, it, upgrades, lim ? lim->max_units : game::kStrikeRankSlots,
                                 lim ? lim->leader_94 : game::kStrikeLeaderSlots};
    if (game::complete_mandatory(soldiers_, team, diag))
        log::info("Pflichtausrüstung %s: ohne Platoon Setup nach den Regeln von AutoSelect ergänzt",
                  scene_.map_name().c_str());
}

void MissionSystems::connect_presentation() {
    // Sprechkopf aus dem laufenden Sprachablauf (w7-hud-ton): Kopf, Beschriftung, Deckkraft.
    if (hud_ && audio_) {
        hud_->set_talking_head_source([this]() -> std::optional<ui::ingame::Hud::TalkingHeadView> {
            const audio::Voice& v = audio_->voice();
            const audio::SpeechLine* line = v.line();
            if (!line) return std::nullopt;
            return ui::ingame::Hud::TalkingHeadView{line->head, line->caption_line, v.alpha()};
        });
    }
    // Gesicht und Rang je Platz der Leiste und Gesicht für die Rufe aus dem Zug (Soldat +0x84, +0x54).
    const auto soldier_of = [this](const units::Unit& u) -> const units::Soldier* {
        if (u.platoon_slot < 0 || static_cast<size_t>(u.platoon_slot) >= soldiers_.size()) return nullptr;
        return soldiers_[u.platoon_slot] ? &*soldiers_[u.platoon_slot] : nullptr;
    };
    if (hud_) {
        hud_->set_slot_portraits([this, soldier_of](const units::Unit& u) {
            ui::ingame::Hud::SlotPortrait p;
            if (const units::Soldier* s = soldier_of(u)) {
                p.face = s->face;
                p.rank = s->rank;
                // Waffenplätze +0x88, +0x8c (panel_slots_refresh_4ab3c0) als Typnamen für das Symbol in weapon_1/2.
                for (size_t k = 0; k < p.weapons.size(); ++k)
                    if (units::valid_type(s->equipment[k]))
                        p.weapons[k] = std::string(catalog_.name_of(s->equipment[k]));
            }
            return p;
        });
    }
    if (audio_) {
        // Eigener Zufall der Töne mit der Saat des Einsatzes (w7-hud-ton, Ton an oder aus ändert den Ablauf nicht).
        audio_rng_ = MsvcRand(rt_.seed());
        audio_->set_rng(&audio_rng_);
        audio_->set_face_source([soldier_of](const units::Unit& u) {
            const units::Soldier* s = soldier_of(u);
            return s ? s->face : -1;
        });
    }
}

// Einheiten

void MissionSystems::equip(units::Unit& u) {
    if (!weapons_) return;
    if (u.platoon_slot >= 0 && static_cast<size_t>(u.platoon_slot) < soldiers_.size() && soldiers_[u.platoon_slot]) {
        // Waffen aus der Ausrüstung des Soldaten (Plätze 0 und 1, Soldat +0x88/+0x8c, Nachricht 0x23c); Kampfgeschirr
        // (Typ 203) in der Ausrüstung: NumHarnessClips (vermutet, w6-waffen).
        const units::Soldier& s = *soldiers_[u.platoon_slot];
        const bool harness = std::find(s.equipment.begin(), s.equipment.end(), units::TypeId{203}) != s.equipment.end();
        const std::array<units::TypeId, 2> carried = game::runtime_weapons(s);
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
    const units::SoldierStats s = units::effective_stats(*soldiers_[u.platoon_slot], *attr_);
    v.accuracy = s[static_cast<size_t>(units::SoldierStat::Acc)];
    v.sight_range = s[static_cast<size_t>(units::SoldierStat::Range)];
    v.armor = s[static_cast<size_t>(units::SoldierStat::Arm)];
    return v;
}

units::UnitId MissionSystems::spawn(const mission::SpawnRequest& req) {
    if (!spawn_ctx_) return units::kNoUnit;
    const units::UnitId id = mission::spawn_unit(rt_.units, req, *spawn_ctx_, &report_);
    if (id == units::kNoUnit) {
        log::warn("Einsatz: Einheit nicht angelegt (Typ %d %s, Modell %s)", req.type, req.type_name.c_str(),
                  req.model.c_str());
        return id;
    }
    if (units::Unit* u = rt_.units.find(id)) equip(*u);
    rt_.events.push(game::EventKind::UnitCreated, id);
    return id;
}

bool MissionSystems::remove(units::UnitId id) {
    if (!rt_.units.find(id)) return false;
    if (weapons_) weapons_->forget(id);
    if (projectiles_) projectiles_->forget(id);
    if (drawer_) drawer_->forget(id);
    rt_.units.remove(id);
    rt_.events.push(game::EventKind::UnitRemoved, id);
    return true;
}

// Brücke der Skriptmarken

// Marken der Skripte, die kein Paket selbst umsetzt (Bericht w6-missionsskript, "Jemand muss ... umsetzen"):
//   launch_v        Landung des Strike-Teams an pos (c1m1a_message_4e6b20 L_4e71ef -> dispatch_133_497b60 -> UNIMAN
//                   0x133 -> formation_apply_492390 mit Launch_V): mission::land_strike_team. Blick (0, 1, 0) wie im
//                   Bericht w6-einsatzeinheiten; der Kommentar in c1m1a.cpp nennt (1, 0, 0) (offen).
//   poptarget_23b   Klappziele des Typs a auf- (b = 1) bzw. abklappen: WeaponSystem::raise_targets (0x23b).
//   poptarget_241   Aufklappen bei Nähe erlauben bzw. sperren: WeaponSystem::enable_targets (0x241).
//   cage_open/close Käfig (Einheit unit): Animation Special bzw. Idle (Spur "open", unit_anim_table.h, vermutet).
// Nicht umgesetzt (nur Debug-Log): poptarget_242 (Kennwert), camera_yaw (0x629), mouse_look, event_icon.
void MissionSystems::bridge_signals(uint64_t tick) {
    namespace sc = mission::scripts;
    rt_.events.read(bridge_cursor_, [&](const game::GameEvent& e) {
        // Vorbereitung Welle 10 (13.73): eigene Arten statt der Marken c1m7_unit_msg, c1m4_truck_mode, c3m3_truck_mode.
        if (e.kind == game::EventKind::UnitControl) {
            apply_unit_control(e.unit, e.a, e.b);
            return;
        }
        if (e.kind == game::EventKind::HudSpecialMode) {
            set_special_mode(e.a, e.unit, e.b != 0);
            return;
        }
        if (e.kind != game::EventKind::ScriptSignal) return;
        if (e.text == sc::kSignalLaunch) {
            // Seit Welle 7: Plätze gegen das Wegnetz gekürzt (13.21 c), Blick aus der Startplatz-Tabelle (belegt je
            // Level: C1M1A (0, 1, 0), C1M1B (1, 0, 0), C1M7 (0, 1, 0)). Das float-Feld der Marke taugt dafür nicht:
            // C1M1A schickt 0 ohne Richtung, C1M1B atan2 von (1, 0, 0), ebenfalls 0.
            const mission::StartPlacement* sp = mission::find_start_placement(scene_.map_name());
            const vec3 facing = sp ? sp->facing : vec3{0.0f, 1.0f, 0.0f};
            const ai::Formation* f = mission::find_formation(formations_, mission::kLandingFormation);
            const int n = mission::land_strike_team(rt_.units, e.pos, facing, f, ground(), nav_ ? &*nav_ : nullptr);
            log::info("Strike-Team abgesetzt: %d Einheiten bei (%.1f, %.1f, %.1f), Formation %s", n, e.pos.x, e.pos.y,
                      e.pos.z, f ? "Launch_V" : "keine");
            mission::StartLanding sl;
            sl.landed = n > 0;
            sl.units = n;
            sl.position = e.pos;
            sl.facing = facing;
            sl.formation = f ? "Launch_V" : "";
            sl.how = "skript";
            after_landing(sl, "skript launch_v");
        } else if (e.text == sc::kSignalPopTarget23b) {
            if (weapons_) {
                const int n = weapons_->raise_targets(rt_.units, static_cast<units::TypeId>(e.a), e.b != 0, tick);
                log::info("Klappziele Typ %d %s: %d", e.a, e.b ? "auf" : "ab", n);
            }
        } else if (e.text == sc::kSignalPopTarget241) {
            if (weapons_) {
                const int n = weapons_->enable_targets(rt_.units, static_cast<units::TypeId>(e.a), e.b != 0);
                log::info("Klappziele Typ %d bei Nähe %s: %d", e.a, e.b ? "frei" : "gesperrt", n);
            }
        } else if (e.text == sc::kSignalCageOpen || e.text == sc::kSignalCageClose) {
            if (units::Unit* u = rt_.units.find(e.unit))
                u->set_anim(e.text == sc::kSignalCageOpen ? units::UnitAnim::Special : units::UnitAnim::Idle, tick);
        } else if (e.text == sc::kSignalC1m4TruckMode) {
            // Integration Welle 9 (w9-c1m4), alte Marke bis Ende Welle 10 (13.73): HUD-Sondermodus 0x1000
            // (owner_set_mode_f70_4ade10), jetzt über set_special_mode wie EventKind::HudSpecialMode.
            set_special_mode(static_cast<int32_t>(ui::ingame::SpecialCommand::Truck), units::kNoUnit, e.a != 0);
        } else if (e.text == sc::kSignalC1m7UnitMessage) {
            // Integration Welle 9 (Befund w9-c1m6), alte Marke bis Ende Welle 10 (13.73): wie EventKind::UnitControl.
            apply_unit_control(e.unit, e.a, e.b);
        } else {
            log::debug("Skriptmarke %s (a=%d b=%d) ohne Umsetzung", e.text.c_str(), e.a, e.b);
        }
    });
}

// Sequenzen und Rückholung (Vorbereitung Welle 8)

void MissionSystems::make_sequences_and_retrieval() {
    const files::FileSystem* fs = services_.files;
    mission::SequencePlayer::Hooks sh;
    sh.spawn = [this](const mission::SpawnRequest& req) { return spawn(req); };
    sh.remove = [this](units::UnitId id) { return remove(id); };
    sh.play_effect = [this](int effect, std::optional<vec3> pos) {
        if (controller_) controller_->play_effect(effect, pos);
    };
    sh.ground = [this](float x, float y) { return scene_.ground_height(x, y); };
    // Kamera der Sequenz (kSequenceCamera, 13.28): seit der Integration von Welle 9 verbunden (sequence_camera).
    sh.camera = [this](std::optional<mission::CameraLook> look) { sequence_camera(look); };
    // Einsturz einer Wand (C1M7 SS5, c1m7_ss5_message_509c80 Fall 0): das Kartenobjekt der Struktur (entry_eb_message_
    // 494d30) wird umgeschaltet. Ohne diese Verbindung blieb die Felswand stehen, Soldaten liefen auf ihr.
    sh.map_structure = [this](units::UnitId id, mission::MapStructureState state) -> std::optional<vec3> {
        const units::Unit* u = rt_.units.find(id);
        if (!u) return std::nullopt;
        return mission::set_map_structure(scene_.world(), *u, state);
    };
    sequences_ = std::make_unique<mission::SequencePlayer>(
        rt_.units, rt_.events,
        [fs](std::string_view path) -> Result<world::SseFile> {
            if (!fs) return Error{"keine Dateischicht"};
            return world::load_sse(*fs, path);
        },
        std::move(sh));
    mission::Retrieval::Hooks rh;
    rh.node_position = [this](std::string_view note) -> std::optional<vec3> {
        return controller_ ? controller_->node_position(note) : std::nullopt;
    };
    // Integration Welle 8 (Verbindung 3): Zone über die Region des Knotens im Wegnetz und angrenzende "RWall"
    // (rwall_check_4f3620, find_rzone_4f2c90). nav_ ist vor retrieval_ deklariert und lebt länger.
    if (nav_) rh.inside = mission::retrieval_nav_inside(*nav_);
    retrieval_ = std::make_unique<mission::Retrieval>(rt_.units, rt_.events, std::move(rh));
    if (hud_) offer_special_commands();
}

namespace {

// Mask +0xdc4 per type (slot_flags_collect_4acf70): medic Heal and Medevac, Combat Engineer Repair and the mines,
// MISt Snipe and Cloak.
uint32_t special_bits_of_type(const units::Unit& u) {
    using ui::ingame::special_bit;
    using ui::ingame::SpecialCommand;
    if (!u.alive() || u.side != units::Side::Human) return 0;
    uint32_t bits = 0;
    if (const auto kind = game::treatment_of(u.type))
        bits |= special_bit(*kind == units::OrderKind::Heal ? SpecialCommand::Heal : SpecialCommand::Repair);
    if (game::lays_mines(u.type))
        bits |= special_bit(SpecialCommand::LayMines) | special_bit(SpecialCommand::DetonateMines);
    if (game::snipes(u.type)) bits |= special_bit(SpecialCommand::Snipe);
    if (game::cloaks(u.type)) bits |= special_bit(SpecialCommand::Cloak);
    if (game::calls_medevac(u.type)) bits |= special_bit(SpecialCommand::Medevac);
    return bits;
}

}  // namespace

// "call retrieval" am Leutnant, solange die Rückholung ihn freigibt (owner_flag28_bit8_4aded0).
void MissionSystems::offer_special_commands() {
    // Integration Welle 9 (w9-c1m4): Truck am Strike-Team, solange C1M4 den Modus setzt.
    hud_->set_special_commands([this](const units::Unit& u) -> uint32_t {
        uint32_t bits = 0;
        // Vorbereitung Welle 10 (13.73): angebotene Sonderbefehle aus HudSpecialMode (Strike-Team bzw. Einheit).
        if (u.has(units::UnitStrikeTeam)) bits |= special_team_bits_;
        bits |= special_bits_of_type(u);
        for (const auto& [id, b] : special_unit_bits_)
            if (id == u.id) bits |= b;
        if (retrieval_ && u.has(units::UnitLeader) && retrieval_->call_enabled())
            bits |= ui::ingame::special_bit(ui::ingame::SpecialCommand::CallRetrieval);
        if (airstrikes_ && airstrikes_->ready(u))
            bits |= ui::ingame::special_bit(ui::ingame::SpecialCommand::Airstrike);
        return bits;
    });
    hud_->set_locked_special_commands([this](const units::Unit& u) -> uint32_t {
        if (!airstrikes_ || !airstrikes_->offered(u) || airstrikes_->ready(u)) return 0;
        return ui::ingame::special_bit(ui::ingame::SpecialCommand::Airstrike);
    });
    hud_->set_spent_special_commands([this](const units::Unit&) -> uint32_t {
        if (!medevac_ || medevac_->supply() > 0) return 0;
        return ui::ingame::special_bit(ui::ingame::SpecialCommand::Medevac);
    });
}

void MissionSystems::sequence_camera(const std::optional<mission::CameraLook>& look) {
    world::GameCamera* cam = scene_.camera();
    if (!cam) return;
    if (look) {
        if (!view_lock_.held_by(mission::ViewOwner::Sequence)) {
            if (view_lock_.acquire(mission::ViewOwner::Sequence)) set_view_locked(true);
            log::info("Sequenz führt die Kamera, Eingabe gesperrt");
        }
        cam->hold_script(look->target, look->eye);
    } else if (view_lock_.held_by(mission::ViewOwner::Sequence)) {
        // Vorbereitung Welle 10 (Audit, 13.74): Eine laufende Skriptfahrt behält Kamera, Sperre und Balken.
        const bool freed = view_lock_.release(mission::ViewOwner::Sequence);
        if (!view_lock_.held_by(mission::ViewOwner::ScriptCamera)) cam->end_script();
        if (freed) set_view_locked(false);
        log::info("Sequenz gibt die Kamera frei, %s", freed ? "Eingabe frei" : "Skriptfahrt behält die Sperre");
    }
}

static_assert(game::kSpecialHeal == static_cast<int32_t>(ui::ingame::SpecialCommand::Heal));
static_assert(game::kSpecialRepair == static_cast<int32_t>(ui::ingame::SpecialCommand::Repair));
static_assert(game::kSpecialLayMines == static_cast<int32_t>(ui::ingame::SpecialCommand::LayMines));
static_assert(game::kSpecialDetonateMines == static_cast<int32_t>(ui::ingame::SpecialCommand::DetonateMines));
static_assert(game::kSpecialCloak == static_cast<int32_t>(ui::ingame::SpecialCommand::Cloak));
static_assert(game::kSpecialMedevac == static_cast<int32_t>(ui::ingame::SpecialCommand::Medevac));
static_assert(game::kSpecialSnipe == static_cast<int32_t>(ui::ingame::SpecialCommand::Snipe));
static_assert(game::kSpecialAirstrike == static_cast<int32_t>(ui::ingame::SpecialCommand::Airstrike));

void MissionSystems::set_view_locked(bool locked) {
    if (locked && sniper_) {
        sniper_->close(rt_.units);  // the view belongs to the sequence
        present_scope();
    }
    if (services_.set_input_enabled) (void)services_.set_input_enabled(!locked);
    if (hud_) hud_->set_letterbox(locked);
}

void MissionSystems::apply_unit_control(units::UnitId unit, int32_t block, int32_t value) {
    if (block == game::kUnitControlCostClass) {
        // Steuerblock 0x20 mit Wert b an die Einheit; vermutet die höchste Kostenklasse der Wegsuche (13.67 j, Sigma 5
        // erreicht die Grube in C1M7 mit Kanten der Klasse 3 nur so).
        if (movement_ && value > 0) movement_->set_max_cost_class(unit, static_cast<uint32_t>(value));
        log::info("Steuerblock 0x20: Einheit %u Kostenklasse %d", unit, value);
        return;
    }
    if (block == mission::scripts::kC1m6OwenMessage) {
        // 0x277 (L_415574 in entry_c8_message_413930): In den KI-Zuständen 8 und 9 (tot) und bei Zustand 1 der Funktion
        // field3c_in_10_14 geschieht nichts; sonst beginnt der KI-Zustand 0xf mit der Dauer value in Sekunden (ein
        // laufender Zustand 0xf bekommt nur die neue Dauer in +0x70). Was dieser Zustand tut, ist nicht belegt; die
        // Engine kennt für Soldaten keine KI-Zustände, darum bleibt es bei der Meldung.
        const units::Unit* u = rt_.units.find(unit);
        if (u && u->alive())
            log::info("Steuerblock 0x277: Einheit %u KI-Zustand 0xf für %d s (Wirkung nicht belegt)", unit, value);
        return;
    }
    log::debug("Steuerblock 0x%x (Wert %d) an Einheit %u ohne Umsetzung", static_cast<unsigned>(block), value, unit);
}

void MissionSystems::set_special_mode(int32_t command, units::UnitId unit, bool on) {
    if (command < 0 || command >= ui::ingame::kSpecialCommandCount) {
        log::warn("Sonderbefehl %d unbekannt (HudSpecialMode)", command);
        return;
    }
    if (command == game::kSpecialAirstrike) {  // Nachricht 0x738: Luftunterstützung des Einsatzes
        if (airstrikes_) airstrikes_->set_enabled(on);
        return;
    }
    const uint32_t bit = ui::ingame::special_bit(static_cast<ui::ingame::SpecialCommand>(command));
    if (unit == units::kNoUnit) {
        special_team_bits_ = on ? (special_team_bits_ | bit) : (special_team_bits_ & ~bit);
    } else {
        auto it = std::find_if(special_unit_bits_.begin(), special_unit_bits_.end(),
                               [unit](const auto& p) { return p.first == unit; });
        if (it == special_unit_bits_.end()) it = special_unit_bits_.insert(special_unit_bits_.end(), {unit, 0u});
        it->second = on ? (it->second | bit) : (it->second & ~bit);
    }
    log::info("Sonderbefehl %d %s (%s)", command, on ? "an" : "aus",
              unit == units::kNoUnit ? "Strike-Team" : "Einheit");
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
    mods::ModMission m{rt_.units, rt_.commands, scene_.map_name(), {}, {}};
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
                       const uint64_t h = mission::sim_hash(rt_.units, rt_.rng.state(), rt_.events.next_seq() - 1);
                       out.print("simhash: %016llx", static_cast<unsigned long long>(h));
                       out.print("tick: %llu", static_cast<unsigned long long>(rt_.tick()));
                       return debug::Outcome::done();
                   }));
}

}  // namespace restta::app
