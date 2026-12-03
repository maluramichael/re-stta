// Systeme des Einsatzes zusammengesteckt (app/mission_systems.h).
#include "app/mission_systems.h"

#include "app/debug_console.h"
#include "core/log.h"
#include "mission/scripts/c1m1a.h"
#include "nav/nav_file.h"
#include "render/projection.h"
#include "render/scene_state.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace restta::app {

namespace units = game::units;

namespace {

void log_diag(const char* what, const Diagnostics& diag) {
    for (const Diagnostic& d : diag) {
        if (d.line > 0) log::warn("%s, Zeile %d: %s (%s)", what, d.line, d.text.c_str(), d.code.c_str());
        else log::warn("%s: %s (%s)", what, d.text.c_str(), d.code.c_str());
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
    if (files::iequals(level, "C1M1A")) return 0x4000000u;
    if (files::iequals(level, "C1M1D")) return 0x20000000u;
    return 0;
}

// ---------------------------------------------------------------- Weltabfragen unter dem Zeiger (ui/ingame/gestures.h)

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

// ---------------------------------------------------------------- Aufbau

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
    scene_.add_input_hook([this](const input::InputFrame& in, const FrameTime&) {
        if (!hud_ || !gestures_) return;
        ui::ingame::HudContext ctx{rt_.units, rt_.commands, rt_.events};
        hud_->tick_input(in, ctx);
        gestures_->tick(in, rt_.units, rt_.commands, rt_.events);
    });
    scene_.set_action_sink([this](const input::ActionEvent& e) {
        if (!hud_) return;
        ui::ingame::HudContext ctx{rt_.units, rt_.commands, rt_.events};
        if (!hud_->on_action(e, ctx)) log::debug("Einsatz: Aktion %u ohne Empfänger", static_cast<unsigned>(e.action));
    });

    rt_.add(MissionStage::A, [this](const FrameTime& t) {
        if (movement_) movement_->tick(rt_.units, rt_.events, t, t.tick);
        if (projectiles_) projectiles_->tick(rt_.units, rt_.events, t, t.tick);
    });
    rt_.add(MissionStage::B, [this](const FrameTime& t) {
        if (bugholes_) bugholes_->tick(rt_.units, rt_.events, t, t.tick);
        if (bug_ai_) bug_ai_->tick(rt_.units, rt_.events, t, t.tick);
    });
    rt_.add(MissionStage::C, [this](const FrameTime& t) {
        if (weapons_) weapons_->tick(rt_.units, rt_.events, t, t.tick);
    });
    rt_.add(MissionStage::D, [this](const FrameTime& t) {
        if (controller_) {
            controller_->tick(t.seconds);
            rt_.status = controller_->status_view();
        }
        bridge_signals(t.tick);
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
    });

    scene_.add_draw_hook([this](render::SceneSink& sink, const world::CameraView& view, const DrawTime& t) {
        if (drawer_) drawer_->draw(rt_.units, sink, view, t);
        if (projectiles_) projectiles_->draw(sink, view, t);
    });

    register_nodes_command();
}

MissionSystems::~MissionSystems() {
    // Destroy des Skripts und Ton des Einsatzes (sample_free_by_mask_4f4590, sound_stream_close_all_4f5230), solange
    // Einheiten und Ereignisse leben; Spieler der Einheiten vor der Modellbibliothek frei.
    if (controller_) controller_->destroy();
    if (audio_) audio_->end();
    if (drawer_) drawer_->clear();
    if (movement_) movement_->set_units(nullptr);
}

mission::GroundFn MissionSystems::ground() const {
    const EngineMissionScene* s = &scene_;
    return [s](float x, float y) { return s->ground_height(x, y); };
}

// ---------------------------------------------------------------- Ladeschritte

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
    if (auto f = ai::load_formation_file(fs, diag)) formations_ = f.take();
    else log::warn("formations.txt: %s", f.error().c_str());

    auto mf = mission::load_mission_files(fs, scene_.level(), catalog_, diag);
    if (mf) {
        files_.emplace(mf.take());
        log::info("Missionsdateien %s: Platzierung %s, %zu Datendateien, %zu Wanzenloch-Dateien",
                  scene_.map_name().c_str(), files_->placement ? "ja" : "nein", files_->data_files.size(),
                  files_->bugholes.size());
    } else {
        log::warn("Missionsdateien %s: %s", scene_.map_name().c_str(), mf.error().c_str());
    }

    world::World& w = scene_.world();
    const nav::NavMesh* mesh = nav_ ? &*nav_ : nullptr;

    // Bewegung (Phase A, w6-bewegung): Werte aus st_db_attr (ohne Tabelle liefen alle Einheiten mit den Soldatenwerten).
    movement_ = std::make_unique<mission::MovementSystem>(mesh, ground(), &formations_);
    movement_->set_attr_table(&*attr_);
    movement_->set_units(&rt_.units);

    // Geschosse und Waffen (Phase A bzw. C, w6-waffen).
    projectiles_ = std::make_unique<game::ProjectileSystem>(*attr_, *mods_, game::ray_test_for(w));
    projectiles_->set_combat_values([this](const units::Unit& u) { return combat_values(u); });
    projectiles_->set_texture_lookup([t = services_.textures](std::string_view p) { return t->get_id(p); });
    weapons_ = std::make_unique<game::WeaponSystem>(catalog_, *attr_, *mods_, rt_.rng, *projectiles_,
                                                     game::ray_test_for(w));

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
    drawer_->set_texture_alpha([reg](render::TextureId id) { return reg->is_alpha(id); });
    render::MeshLighting lighting;
    lighting.ambient = {60.0f, 60.0f, 60.0f, 255.0f};
    lighting.lights = std::span<const render::Light>(&light_, 1);
    drawer_->set_lighting(lighting);
    return Ok{};
}

Status MissionSystems::load_sound(Diagnostics*) {
    // voice_samples_load_4f45d0; Ereignisse zu Effekten und Sprechköpfe (w6-ton-einsatz). Regeln für Schuss, Treffer
    // und Tod setzt die Integration noch nicht (Effekt-IDs der Waffen nicht belegt), die Ereignisse bleiben stumm.
    if (!services_.sound) return Ok{};
    MissionAudioConfig c;
    c.language_ext = services_.language_ext;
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
    log::info("Einheiten %s: %d aus der Platzierung, %d an Kartenobjekten, %d an Knoten", scene_.map_name().c_str(),
              placed, feat, holes);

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
    if (nav_) {
        static const std::vector<mission::MissionBughole> kNone;
        const std::vector<mission::MissionBughole>& bh = files_ ? files_->bugholes : kNone;
        const int n = bugholes_->create(*nav_, bh, scene_.level(), rt_.units, &rt_.events, diag);
        log::info("Wanzenlöcher %s: %d, Grenze lebender Bugs %d", scene_.map_name().c_str(), n,
                  bugholes_->bug_limit());
    }
    ctx.diag = nullptr;  // diag lebt nur im Ladeschritt
    return Ok{};
}

Status MissionSystems::load_strike_team(Diagnostics* diag) {
    // misscont_create_units_4f00e0 (Schritt 8): Strike-Team aus dem Zug, dann Waffen für alle Einheiten.
    mission::SpawnContext& ctx = *spawn_ctx_;
    if (const auto& p = scene_.platoon()) {
        soldiers_ = units::soldiers_from_platoon(p->file, catalog_, diag);
        ctx.platoon = soldiers_;
    }
    ctx.diag = diag;
    const int team = mission::spawn_strike_team(rt_.units, ctx, &report_);
    ctx.diag = nullptr;
    rt_.units.for_each([&](units::Unit& u) { equip(u); });
    log::info("Strike-Team %s: %d Einheiten, Einheiten gesamt %zu", scene_.map_name().c_str(), team, rt_.units.size());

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
    int w = 640, h = 480;
    if (services_.renderer) {
        w = services_.renderer->display().logical_width();
        h = services_.renderer->display().logical_height();
    }
    gfx::TextureRegistry* reg = services_.textures;
    if (const Status st = hud_->load(*services_.files, [reg](std::string_view p) { return reg->get_id(p); }, w, h);
        !st) {
        log::warn("HUD: %s", st.error().c_str());
    }
    if (const game_data::LocaleTable* loc = services_.locale)
        hud_->set_locale([loc](int line) { return std::string(loc->line(line)); });
    picker_ = std::make_unique<Picker>(scene_, rt_.units);
    gestures_ = std::make_unique<ui::ingame::MissionGestures>(*picker_);
    gestures_->set_hud(hud_.get());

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
    // Kamerafahrten der Skripte: ohne Einhänger endet die Fahrt nach ihrer Dauer mit "camera" (Vorgabe der Steuerung);
    // die Kamera folgt derweil dem Strike-Team (offen, Welle 7).
    if (const game_data::LocaleTable* loc = services_.locale)
        l.locale_text = [loc](int line) { return std::string(loc->line(line)); };
    controller_ = std::make_unique<mission::MissionController>(scene_.level(), rt_.units, rt_.events, rt_.rng,
                                                                std::move(l));
    controller_->set_nav(nav_ ? &*nav_ : nullptr);
    controller_->set_world(&scene_.world());
    bridge_cursor_ = rt_.events.next_seq();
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
    return Ok{};
}

// ---------------------------------------------------------------- Einheiten

void MissionSystems::equip(units::Unit& u) {
    if (!weapons_) return;
    if (u.platoon_slot >= 0 && static_cast<size_t>(u.platoon_slot) < soldiers_.size() && soldiers_[u.platoon_slot]) {
        // Waffen aus der Ausrüstung des Soldaten (Plätze 0 und 1, Soldat +0x88/+0x8c, Nachricht 0x23c); Kampfgeschirr
        // (Typ 203) in der Ausrüstung: NumHarnessClips (vermutet, w6-waffen).
        const units::Soldier& s = *soldiers_[u.platoon_slot];
        const bool harness = std::find(s.equipment.begin(), s.equipment.end(), units::TypeId{203}) != s.equipment.end();
        if (weapons_->equip(u, std::span<const units::TypeId>(s.equipment.data(), 2), harness) > 0) return;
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

// ---------------------------------------------------------------- Brücke der Skriptmarken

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
        if (e.kind != game::EventKind::ScriptSignal) return;
        if (e.text == sc::kSignalLaunch) {
            const ai::Formation* f = mission::find_formation(formations_, mission::kLandingFormation);
            const int n = mission::land_strike_team(rt_.units, e.pos, vec3{0.0f, 1.0f, 0.0f}, f, ground());
            log::info("Strike-Team abgesetzt: %d Einheiten bei (%.1f, %.1f, %.1f), Formation %s", n, e.pos.x, e.pos.y,
                      e.pos.z, f ? "Launch_V" : "keine");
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
        } else {
            log::debug("Skriptmarke %s (a=%d b=%d) ohne Umsetzung", e.text.c_str(), e.a, e.b);
        }
    });
}

// ---------------------------------------------------------------- Oberfläche und Debug

void MissionSystems::draw_surface(ui::Canvas& canvas, const ui::TextRenderer& text) {
    if (hud_ && hud_->built()) hud_->draw(canvas, text);
    if (gestures_) gestures_->draw(canvas);
}

void MissionSystems::debug_layers(std::vector<ui::DebugLayer>& out) const {
    if (hud_) hud_->debug_layers(out);
}

void MissionSystems::register_nodes_command() {
    debug::Registry* r = debug::active();
    if (!r) return;
    reg_nodes_ = debug::Registration(
        *r, r->add("nodes", "nodes [NOTIZ|alle]: Knoten des Wegnetzes mit Notiz bzw. alle (Lage, Schalter, Region)",
                   [this](const debug::Args& a, debug::Output& out) {
                       if (!nav_) return debug::Outcome::failed("kein Wegnetz");
                       const std::string want = a.size() > 0 ? a[0] : std::string();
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
}

}  // namespace restta::app
