// Ladeschritte des Einsatzes (app/mission_systems.h): Wegnetz, Verwaltung, Ton, Objekte, Strike-Team, Skript.
#include "app/mission_systems.h"

#include "core/log.h"
#include "game/campaign.h"
#include "game/units/platoon_presets.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_layout.h"
#include "mods/mod_limits.h"
#include "nav/nav_file.h"
#include "render/scene_state.h"
#include "ui/frontend/frontend_table.h"
#include "ui/ingame/hud_table.h"

#include <cmath>
#include <utility>

namespace restta::app {

namespace units = game::units;

namespace {

// Modell und Zustand eines Wanzenlochs für den Zeichner (w7-strukturen, Abbildung aus dem Bericht).
units::BugholeDraw bughole_draw(const mission::Bughole& h) {
    units::BugholeDraw d;
    if (h.flags & mission::kHoleCage)
        d.shape = units::BugholeShape::Cage;
    else if (h.flags & mission::kHoleHopperCage)
        d.shape = units::BugholeShape::HopperCage;
    else if (h.flags & mission::kHoleTrainingCage)
        d.shape = units::BugholeShape::TrainingCage;
    else if (h.flags & mission::kHoleQueen)
        d.shape = units::BugholeShape::Queen;
    else
        d.shape = units::BugholeShape::Dynamic;
    using P = units::BugholePhase;
    if (h.kind == mission::HoleKind::Feature || h.kind == mission::HoleKind::SpawningPoint)
        d.phase = P::None;
    else if (h.state == mission::HoleState::Destroyed)
        d.phase = P::None;
    else if (h.state == mission::HoleState::Closed)
        d.phase = (h.flags & (mission::kHoleCage | mission::kHoleHopperCage | mission::kHoleTrainingCage)) ? P::Closed
                                                                                                           : P::None;
    else if (h.state == mission::HoleState::Erupting)
        d.phase = P::Erupting;
    else
        d.phase = P::Open;
    return d;
}

// Soldat des Zugs auf dem Platz der Einheit (Soldat +0x84, +0x54), nullptr ohne.
const units::Soldier* soldier_in(const units::PlatoonSoldiers& soldiers, const units::Unit& u) {
    if (u.platoon_slot < 0 || static_cast<size_t>(u.platoon_slot) >= soldiers.size()) return nullptr;
    return soldiers[u.platoon_slot] ? &*soldiers[u.platoon_slot] : nullptr;
}

// The rank on the HUD, the ranks of mods included.
int shown_rank(const units::Soldier& s, const mods::ModSet* mods) {
    return units::career_rank(s.rank, s.mod_data, mods ? &mods->career : nullptr);
}

}  // namespace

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
    Status st = load_tables(diag);
    if (!st) return st;
    make_movement();
    make_combat();
    make_unit_drawer(diag);
    return Ok{};
}

// Tabellen des Einsatzes: st_db_attr und ST_WeaponMods (Pflicht), formations.txt, Missionsdateien.
Status MissionSystems::load_tables(Diagnostics* diag) {
    const files::FileSystem& fs = *services_.files;
    auto attr = units::load_db_attr(fs, diag);
    if (!attr) return Error{"st_db_attr: " + attr.error()};
    attr_.emplace(attr.take());
    apply_mod_research();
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
    return Ok{};
}

// Bewegung (Phase A, w6-bewegung): Werte aus st_db_attr (ohne Tabelle liefen alle Einheiten mit den Soldatenwerten).
void MissionSystems::make_movement() {
    const world::World& w = scene_.world();
    const nav::NavMesh* mesh = nav_ ? &*nav_ : nullptr;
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
    movement_->set_units(&rt_.units());
}

// Geschosse und Waffen (Phase A bzw. C, w6-waffen), Sondersysteme, Bug-KI.
void MissionSystems::make_combat() {
    const world::World& w = scene_.world();
    const nav::NavMesh* mesh = nav_ ? &*nav_ : nullptr;
    projectiles_ = std::make_unique<game::ProjectileSystem>(*attr_, *mods_, game::ray_test_for(w));
    projectiles_->set_combat_values([this](const units::Unit& u) { return combat_values(u); });
    projectiles_->set_texture_lookup([t = services_.textures](std::string_view p) { return t->get_id(p); });
    effects_ = std::make_unique<game::effects::EffectSystem>(
        *attr_, [w2 = &scene_.world()](float x, float y) { return w2->heightfield().height_at(x, y); });
    effects_->set_texture_lookup([t = services_.textures](std::string_view p) { return t->get_id(p); });
    effects_->set_detail(services_.particle_detail);
    weapons_ = std::make_unique<game::WeaponSystem>(
        game::WeaponSystemDeps{catalog_, *attr_, *mods_, rt_.rng(), *projectiles_}, game::ray_test_for(w));
    weapons_->set_own_ray_test(game::own_ray_test_for(w));
    // Heilen und Reparatur (Phase C nach den Waffen).
    specialists_ = std::make_unique<game::SpecialistSystem>(game::SpecialistSystem::Armor{
        [this](const units::Unit& u) { return projectiles_->vitals(u); },
        [this](const units::Unit& u, float armor) { projectiles_->set_armor(u, armor); }});
    make_airstrikes();
    make_mines();
    make_turrets();
    make_cloaks();
    make_medevac();
    make_sniper();
    make_spycam();
    make_tech();
    apply_mod_combat();
    // Integration Welle 9 (w9-gefecht): ein Soldat mit Auftrag Move hält zum Kämpfen an, solange die Waffen es sagen.
    movement_->set_hold_source([this](const units::Unit& u) { return weapons_ && weapons_->halted(u.id); });
    // Without sight the reach is almost nothing: the soldier walks on until he sees (WeaponSystem::no_sight).
    const float mine_reach = game::mine_throw_reach((*attr_)[game::kMineLayerType].stats.range);
    const float rocket_reach = (*attr_)[game::kMicroRocketReachType].stats.range;
    movement_->set_attack_range_source([this, mine_reach, rocket_reach](const units::Unit& u) {
        if (u.order.kind == units::OrderKind::LayMines) return mine_reach;
        if (u.order.kind == units::OrderKind::MicroRockets) return rocket_reach;
        if (u.order.kind == units::OrderKind::UseTech) return game::tech_reach(u);
        if (u.order.kind == units::OrderKind::Man) return game::kTurretArrive;
        if (!weapons_) return 0.0f;
        return weapons_->no_sight(u) ? 0.1f : weapons_->attack_range(u);
    });

    // Bug-KI (Phase B, w6-bugs), Zufall des Einsatzes.
    bug_ai_ = std::make_unique<ai::BugAi>(rt_.rng(), mesh);
    ai::BugWorld world{
        [g = ground()](float x, float y) { return g(x, y); },
        [this](const units::Unit& u) { return projectiles_ ? projectiles_->values_of(u).sight_range : 0.0f; },
        [this](const units::Unit& u, const char* clip) {
            return weapons_ ? weapons_->clip_length(u, clip, 0.0f) : 0.0f;
        }};
    wire_hives(world);
    if (services_.mods) world.rules = services_.mods->bugs;
    bug_ai_->set_world(std::move(world));
}

// Chariots of the brain bug, its swarm and its mind control (ai/bug_hive.cpp).
void MissionSystems::wire_hives(ai::BugWorld& world) {
    world.spawn_chariot = [this](units::UnitList&, game::EventQueue&, vec3 at) {
        mission::SpawnRequest q;
        q.type = ai::kChariotBugType;
        q.side = units::Side::Computer;
        q.position = at;
        return spawn(q);
    };
    world.open_holes = [this] {
        std::vector<vec3> out;
        if (bugholes_)
            for (const mission::Bughole& h : bugholes_->holes())
                if (h.state == mission::HoleState::Open) out.push_back(h.position);
        return out;
    };
    world.nearest_hole = [this](vec3 from) {
        units::UnitId best = units::kNoUnit;
        float best_sq = 0.0f;
        if (bugholes_)
            for (const mission::Bughole& h : bugholes_->holes()) {
                const vec3 d = h.position - from;
                const float sq = d.x * d.x + d.y * d.y + d.z * d.z;
                if (best == units::kNoUnit || sq < best_sq) best = h.unit, best_sq = sq;
            }
        return best;
    };
    world.sound = [this](int effect, vec3 at) {
        if (audio_) (void)audio_->play_effect(effect, at);
    };
    world.remove = [this](units::UnitId id) { (void)remove(id); };
}

// Modelle der Einheiten: eine Bibliothek je Einsatz (die Texturkennungen enden mit TextureRegistry::purge).
void MissionSystems::make_unit_drawer(Diagnostics* diag) {
    const files::FileSystem& fs = *services_.files;
    gfx::TextureRegistry* reg = services_.textures;
    models_ = std::make_unique<gfx::ModelLibrary>(
        fs, [reg](std::string_view path) { return reg->get_id(path); },
        [reg](bool on) { return reg->set_low_res_all(on); });
    if (const Status st = models_->load_shared(diag); !st)
        log::warn("Modelle: gemeinsame Daten fehlen (%s), Einheiten ohne Modell", st.error().c_str());
    drawer_ = std::make_unique<units::UnitDrawer>(*models_, units::type_table());
    drawer_->set_attributes(&*attr_);
    drawer_->set_turret_pitch([this](units::UnitId id) { return turrets_ ? turrets_->pitch(id) : 0.0f; });
    // Sichtlinie und Längen des Niederschlags aus den Modellen (w10-gefecht-original, game/units/hit_volume.h).
    if (weapons_)
        weapons_->set_bodies(std::make_shared<units::ModelBodies>(
            *models_, [this](const units::Unit& u) { return drawer_->model_path(u); },
            [this](const units::Unit& u) { return drawer_->model_key(u); }));
    drawer_->set_texture_alpha([reg](render::TextureId id) { return reg->is_alpha(id); });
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
    load_effect_models(lighting);
    airstrike_drawer_ = std::make_unique<game::AirstrikeDrawer>(
        *models_, lighting, [reg](render::TextureId id) { return reg->is_alpha(id); });
    mine_drawer_ = std::make_unique<game::MineDrawer>(
        *models_, game::MineDrawer::Look{lighting, (*attr_)[game::kMineType].stats.size,
                                         [reg](render::TextureId id) { return reg->is_alpha(id); },
                                         reg->get_id(game::kMineBlastTexture), reg->get_id(game::kMineBlinkTexture)});
    tech_.shield_drawer =
        std::make_unique<game::ShieldDrawer>(*models_, [reg](render::TextureId id) { return reg->is_alpha(id); });
    tech_.psychic_textures = {reg->get_id(game::kPsychicFlareTexture), reg->get_id(game::kSensedHoleTexture)};
    tech_.drawer = std::make_unique<game::TechDrawer>(
        *models_, game::TechDrawer::Look{lighting, [reg](render::TextureId id) { return reg->is_alpha(id); }});
}

void MissionSystems::load_lamps() {
    gfx::TextureRegistry* reg = services_.textures;
    lamps_.start(scene_.level().lamps, services_.mods ? services_.mods->platoon.layout.squads : 3);
    drawer_->lamps().beam = reg->get_id("sprites/effects/light.ppm");
    drawer_->lamps().glow = reg->get_id("sprites/effects/fx_01.ppm");
    scene_.set_lamp_source(
        [this](const DrawTime& t) -> std::span<const render::Lamp> {
            lamp_list_.clear();
            rt_.units().for_each([&](const units::Unit& u) {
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
    audio_ = std::make_unique<MissionAudio>(*services_.sound, rt_.events(), *services_.files, c);
    audio_->set_units(&rt_.units());
    return Ok{};
}

Status MissionSystems::load_objects(Diagnostics* diag) {
    // placement_file_import_487a90, mission_object_callbacks_register_4f0df0, misscont_spawn_uber_bugholes_4f1330
    // (Schritte 5 bis 7, mission/units.h).
    features_ = mission::map_features(scene_.world().map());
    spawn_ctx_.emplace(mission::SpawnContext{catalog_, *attr_});
    if (services_.mods) spawn_ctx_->career = &services_.mods->career;
    mission::SpawnContext& ctx = *spawn_ctx_;
    ctx.equipment = services_.mods ? &services_.mods->equipment : nullptr;
    ctx.nav = nav_ ? &*nav_ : nullptr;
    ctx.files = files_ ? &*files_ : nullptr;
    ctx.features = features_;
    ctx.ground = ground();
    ctx.rng = &rt_.rng();
    ctx.diag = diag;
    const int placed = mission::spawn_placement(rt_.units(), ctx, &report_);
    const int feat = mission::spawn_features(rt_.units(), ctx, &report_);
    const int holes = mission::spawn_nav_objects(rt_.units(), ctx, &report_);
    if (nav_) {
        const int stones = teleporters_.build(*nav_, features_, rt_.units());
        if (stones > 0) log::info("Transportsteine %s: %d", scene_.map_name().c_str(), stones);
    }
    log::info("Einheiten %s: %d aus der Platzierung, %d an Kartenobjekten, %d an Knoten", scene_.map_name().c_str(),
              placed, feat, holes);
    // Bug-Daten der Platzierung an die Bug-KI (w7-einsatzstart, ki-missionen.md 2.5; parse_state_lines_43e670).
    if (files_ && bug_ai_) {
        const int n = mission::apply_placement_bug_data(
            rt_.units(), *files_, report_,
            [this](units::Unit& u, const mission::BugData& d) { mission::configure_bug(*bug_ai_, u, d); });
        if (n > 0) log::info("Bug-Daten der Platzierung %s: %d Einheiten", scene_.map_name().c_str(), n);
    }

    make_bugholes(diag);
    ctx.diag = nullptr;  // diag lebt nur im Ladeschritt
    return Ok{};
}

// Wanzenlöcher (w6-bugs): immer anlegen, auch ohne Löcher (Debug "bugs" mit der KI).
void MissionSystems::make_bugholes(Diagnostics* diag) {
    mission::BugholeParams bp;
    bp.is_feature = mission::bughole_feature_check(scene_.world().map());
    const EngineMissionScene* s = &scene_;
    bp.camera_point = [s]() -> std::optional<vec3> {
        if (const world::CameraView* v = s->last_view()) return v->eye;
        return std::nullopt;
    };
    if (services_.mods) bp.swarm = mods::swarm_for(*services_.mods, scene_.map_name());
    bugholes_ = std::make_unique<mission::Bugholes>(
        rt_.rng(),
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
            return bughole_draw(*h);
        });
    }
    if (nav_) {
        static const std::vector<mission::MissionBughole> none;
        const std::vector<mission::MissionBughole>& bh = files_ ? files_->bugholes : none;
        const int n = bugholes_->create(*nav_, bh, scene_.level(), {rt_.units(), &rt_.events(), diag});
        log::info("Wanzenlöcher %s: %d, Grenze lebender Bugs %d", scene_.map_name().c_str(), n, bugholes_->bug_limit());
    }
}

Status MissionSystems::load_strike_team(Diagnostics* diag) {
    // misscont_create_units_4f00e0 (Schritt 8): Strike-Team aus dem Zug, dann Waffen für alle Einheiten.
    mission::SpawnContext& ctx = *spawn_ctx_;
    if (const auto& p = scene_.platoon()) {
        const units::PlatoonRead read{spawn_ctx_ ? spawn_ctx_->career : nullptr,
                                      services_.mods ? services_.mods->platoon.layout : game_data::PlatoonLayout{}};
        soldiers_ = units::soldiers_from_platoon(p->file, catalog_, diag, read);
        equip_mandatory(p->file, diag);
        ctx.platoon = soldiers_;
    }
    ctx.diag = diag;
    const int team = mission::spawn_strike_team(rt_.units(), ctx, &report_);
    ctx.diag = nullptr;
    rt_.units().for_each([&](units::Unit& u) { equip(u); });
    log::info("Strike-Team %s: %d Einheiten, Einheiten gesamt %zu", scene_.map_name().c_str(), team,
              rt_.units().size());
    // Debug "start" (w7-einsatzstart); das Absetzen folgt nach Create (load_script).
    start_dbg_ = std::make_unique<mission::StartDebug>(rt_.units(), nav_ ? &*nav_ : nullptr, scene_.map_name());

    // Kameragruppen (Kamera folgt dem Strike-Team, architektur.md 14 Verbindungen 4).
    if (world::GameCamera* cam = scene_.camera()) cam->set_members(mission::camera_members(rt_.units()));

    // Debug units, unit und Klickziel unit: (w6-einsatzeinheiten).
    unit_debug_ = std::make_unique<mission::UnitDebug>(rt_.units(), catalog_);
    const EngineMissionScene* s = &scene_;
    unit_debug_->set_view_source([s]() -> std::optional<world::CameraView> {
        if (const world::CameraView* v = s->last_view()) return *v;
        return std::nullopt;
    });
    unit_debug_->set_names(report_.names);

    // HUD und Gesten (w6-hud), Game/hud.b2d über die Dateischicht.
    make_hud();
    gestures_ = std::make_unique<ui::ingame::MissionGestures>(make_picker());
    gestures_->set_hud(hud_.get());
    gestures_->set_attack_move(services_.attack_move);
    connect_presentation();

    // Autopilot (Vorbereitung Welle 9, 13.46): Spielerbefehle aus Skripten über dieselbe Senke wie die Gesten;
    // Entwicklerbefehle nur mit --dev. Meldet seine Befehle nur mit Debug-Schnittstelle an.
    {
        const nav::NavMesh* mesh = nav_ ? &*nav_ : nullptr;
        autopilot_ = std::make_unique<mission::Autopilot>(rt_.units(), rt_.commands(), rt_.events(), mesh, ground(),
                                                          services_.dev);
        autopilot_->set_input_gate(services_.input_enabled);
        if (debug::Registry* r = debug::active()) autopilot_->register_debug(*r);
    }

    if (drawer_) {
        prepare_drawer();
        log::info("Einheiten zeichnen: %zu Spieler, %u Modelle geladen", drawer_->players(), drawer_->model_loads());
    }
    return Ok{};
}

// HUD und Pausenmenü (w6-hud), Game/hud.b2d über die Dateischicht.
void MissionSystems::make_hud() {
    hud_ = std::make_unique<ui::ingame::Hud>();
    hud_->set_lamps(scene_.level().lamps);
    int w = 640, h = 480;
    if (services_.renderer) {
        w = services_.renderer->display().logical_width();
        h = services_.renderer->display().logical_height();
    }
    gfx::TextureRegistry* reg = services_.textures;
    if (services_.mods) hud_->set_career({&services_.mods->career, services_.mod_image});
    if (services_.mods) hud_->set_equipment(&services_.mods->equipment);
    if (services_.mods) hud_->set_layout(services_.mods->platoon.layout);
    if (const Status st = hud_->load(
            *services_.files, [reg](std::string_view p) { return reg->get_id(p); }, w, h);
        !st) {
        log::warn("HUD: %s", st.error().c_str());
    }
    if (const game_data::LocaleTable* loc = services_.locale)
        hud_->set_locale([loc](int line) { return std::string(loc->line(line)); });
    if (const Status st = hud_->load_map(
            *services_.files, [reg](std::string_view p) { return reg->get_id(p); }, scene_.map_name());
        !st) {
        log::warn("Tactical map: %s", st.error().c_str());
    }
    hud_->tactical_map().set_field({scene_.world().heightfield().points_x(), scene_.world().heightfield().points_y()});
    hud_->set_ground([s = &scene_](float x, float y) { return s->ground_height(x, y); });
    if (const Status st = menu_.load(*services_.files, [reg](std::string_view p) { return reg->get_id(p); }); !st)
        log::warn("Pause menu: %s", st.error().c_str());
    if (const game_data::LocaleTable* loc = services_.locale)
        menu_.set_locale([loc](int line) { return std::string(loc->line(line)); });
    menu_.layout(hud_->scale());
}

Status MissionSystems::load_script(Diagnostics*) {
    // Abschnitt 10 von fn_4edb00: Missionsskript der Klasse aus Leveltabelle +0x00, Create am Ende der Ladeschritte.
    controller_ = std::make_unique<mission::MissionController>(
        mission::MissionController::Sim{scene_.level(), rt_.units(), rt_.events(), rt_.rng()}, script_links());
    controller_->set_nav(nav_ ? &*nav_ : nullptr);
    controller_->set_world(&scene_.world());
    bridge_cursor_ = rt_.events().next_seq();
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
    rt_.status() = controller_->status_view();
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

// Verbindungen der Missionssteuerung zu Einheiten, Ton, Kamera und Texten.
mission::MissionController::Links MissionSystems::script_links() {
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
    add_camera_links(l);
    l.show = [this](const mission::ScriptVisual& v) { show(v); };
    if (const game_data::LocaleTable* loc = services_.locale)
        l.locale_text = [loc](int line) { return std::string(loc->line(line)); };
    // Vorbereitung Welle 8: Blick der Kamera für Skripte (C1M2 Explosionen neben der Kamera).
    l.camera_look = [this]() -> std::optional<mission::CameraLook> {
        const input::CameraPose& p = scene_.camera_control().pose();
        return mission::CameraLook{p.target, p.eye};
    };
    return l;
}

void MissionSystems::add_camera_links(mission::MissionController::Links& l) {
    // Kamerafahrten der Skripte (Integration Welle 7, w7-hud-ton): GameCamera::begin_script, Eingabe gesperrt und
    // Kinobalken bis camera_release (camera_control_flag1_set_4f19e0, camera_control_end_4f1bc0). Das Ende der Fahrt
    // meldet die Szene je Tick mit ScriptSignal "camera" (EngineMissionScene::camera_tick).
    if (!scene_.camera()) return;
    l.camera_move = [this](vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, double seconds) {
        if (world::GameCamera* cam = scene_.camera())
            cam->begin_script({target_from, eye_from}, {target_to, eye_to}, static_cast<float>(seconds));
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
    // ENDGAME (#3547): Kreisfahrt des Abspanns. orbit_camera_update_4ed6e0 setzt Lage und Drehung des Kameraknotens
    // je Bild direkt, ohne die Eingabe zu sperren (nur Esc zählt, set_flags_clear_unit_bits_4ed860) und ohne Balken.
    l.camera_hold = [this](vec3 target, vec3 eye) {
        if (world::GameCamera* cam = scene_.camera()) cam->hold_script(target, eye);
    };
}

void MissionSystems::land_from_table(const char* why) {
    const mission::StartPlacement* s = mission::find_start_placement(scene_.map_name());
    if (!s) {
        log::warn("Startplatz %s: kein Eintrag in der Tabelle (%s)", scene_.map_name().c_str(), why);
        return;
    }
    const mission::StartLanding out =
        mission::land_at_start(rt_.units(), *s, nav_ ? &*nav_ : nullptr, ground(), &formations_);
    if (!out.landed) {
        log::warn("Startplatz %s: nicht abgesetzt (%s)", scene_.map_name().c_str(), why);
        return;
    }
    log::info("%s (%s)", out.log_line.c_str(), why);
    after_landing(out, "tabelle");
    // Set down by the table at the spot of the ship: there the team waits inside until the door opens.
    if (s->kind == mission::StartKind::Dropship && sequences_) sequences_->board_strike_team();
    // Landung an das Skript melden wie 0x915 nach der Landung des Schiffs (seit der Vorbereitung von Welle 8 als
    // GameEvent DropshipLanded mit unit = kNoUnit, 13.27; die alten Marken je Level setzt bridge_legacy daraus).
    game::GameEvent e;
    e.kind = game::EventKind::DropshipLanded;
    e.pos = out.position;
    rt_.events().push(std::move(e));
}

void MissionSystems::after_landing(const mission::StartLanding& landing, const char* source) {
    landed_ = true;
    if (start_dbg_) start_dbg_->set_landing(landing, source);
    if (world::GameCamera* cam = scene_.camera()) cam->set_members(mission::camera_members(rt_.units()));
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
    const game::SquadSize squad =
        ui::frontend::squad_size(scene_.map_name(), services_.mods ? &services_.mods->platoon : nullptr,
                                 {game_data::kTrooperSlotCount, game_data::kSpecialistSlotCount});
    const game::TeamContext team{loadout, it, upgrades, squad.troopers, squad.specialists};
    if (game::complete_mandatory(soldiers_, team, diag))
        log::info("Pflichtausrüstung %s: ohne Platoon Setup nach den Regeln von AutoSelect ergänzt",
                  scene_.map_name().c_str());
}

namespace {

// Waffenplätze +0x88, +0x8c (panel_slots_refresh_4ab3c0) als Typnamen für das Symbol in weapon_1/2.
void set_weapon_names(ui::ingame::Hud::SlotPortrait& p, const units::Soldier& s, const units::EquipmentRules* equipment,
                      const units::TypeCatalog& catalog) {
    const auto carried = units::carried_weapons(s, equipment);
    for (size_t k = 0; k < p.weapons.size(); ++k)
        if (units::valid_type(carried[k])) p.weapons[k] = std::string(catalog.name_of(carried[k]));
}

}  // namespace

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
    const auto soldier_of = [this](const units::Unit& u) { return soldier_in(soldiers_, u); };
    if (hud_) {
        hud_->set_slot_portraits([this, soldier_of](const units::Unit& u) {
            ui::ingame::Hud::SlotPortrait p;
            if (const units::Soldier* s = soldier_of(u)) {
                p.face = s->face;
                p.rank = shown_rank(*s, services_.mods);
                set_weapon_names(p, *s, spawn_ctx_ ? spawn_ctx_->equipment : nullptr, catalog_);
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

}  // namespace restta::app
