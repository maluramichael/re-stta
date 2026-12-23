// Übersetzt alle gemeinsamen Schnittstellen-Header (docs/engine/architektur.md, Abschnitt Gemeinsame Header), damit
// "kompilierbar" geprüft ist, auch solange es noch keine Umsetzung gibt. Nur Header-Inhalte nutzen, keine Funktionen
// ohne Umsetzung aufrufen.
#include "test.h"

#include "app/loop.h"
#include "assets/image.h"
#include "audio/pcm.h"
#include "audio/sound_system.h"
#include "config/options.h"
#include "core/fourcc.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/random.h"
#include "core/result.h"
#include "core/tasks.h"
#include "core/time_source.h"
#include "core/timers.h"
#include "data/ini.h"
#include "data/pow.h"
#include "data/scan.h"
#include "game/events.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/unit_types.h"
#include "game_data/unit_type_lookup.h"
#include "mission/commands.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "mission/mission_task.h"
#include "mission/retrieval.h"
#include "mission/script.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "mission/start_positions.h"
#include "mission/view_lock.h"
#include "mission/wake.h"
#include "platform/display_mode.h"
#include "platform/platform.h"
#include "render/blend_state.h"
#include "render/canvas_renderer.h"
#include "render/display.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"  // zusammen mit blend_state.h: kDefaultFogColour nur einmal definiert
#include "render/terrain_batch.h"
#include "render/terrain_renderer.h"
#include "render/types.h"
#include "ui/cursor.h"
#include "ui/frontend/front_end.h"
#include "ui/ingame/hud.h"
#include "ui/movie_screen.h"
#include "ui/screen.h"
#include "ui/text.h"
#include "video/movie_player.h"
#include "video/video_table.h"
#include "world/camera.h"
#include "world/sse_file.h"
#include "world/terrain_mesh.h"
#include "world/world.h"
// Vorbereitung Welle 9.
#include "app/background.h"
#include "app/command_line.h"
#include "app/display_control.h"
#include "app/mission_harness.h"
#include "app/replay.h"
#include "config/setting_keys.h"
#include "config/settings.h"
#include "input/input_frame.h"
#include "mission/autopilot.h"
#include "mission/script_registry.h"
#include "re/scale.h"

#include <cstdlib>

namespace {

constexpr bool kTraining = true;      // make_mission_result: Trainingseinsatz
constexpr bool kIntegerScale = true;  // re::fit: nur ganzzahlige Faktoren, wenn sie passen

restta::Result<int> half(int v) {
    if (v % 2) return restta::Error{"ungerade"};
    return v / 2;
}

}  // namespace

TEST("schnittstellen: Result trägt Wert oder Fehler") {
    auto a = half(4);
    REQUIRE(a.ok());
    CHECK_EQ(*a, 2);
    auto b = half(3);
    CHECK(!b.ok());
    CHECK_EQ(b.error(), std::string("ungerade"));
}

TEST("schnittstellen: MsvcRand folgt rand() der MSVC-CRT") {
    restta::MsvcRand r;  // Vorgabe-Saat 1 wie ohne srand
    CHECK_EQ(r.next(), 41);
    CHECK_EQ(r.next(), 18467);
    CHECK_EQ(r.next(), 6334);
#ifdef _MSC_VER
    // Gegenprobe mit der CRT selbst (nur MSVC hat dieselbe Formel).
    std::srand(12345);
    restta::MsvcRand m(12345);
    for (int i = 0; i < 1000; ++i) CHECK_EQ(m.next(), std::rand());
#endif
}

TEST("schnittstellen: Typen und Konstanten") {
    CHECK_EQ(restta::render::kNoTexture, 0u);
    CHECK_EQ(restta::render::argb(0x11, 0x22, 0x33, 0x44), 0x11223344u);
    CHECK_EQ(static_cast<int>(restta::render::Pass::AlphaSorted), 12);
    CHECK(restta::passes_block(restta::Msg::Destroy));
    CHECK(!restta::passes_block(restta::Msg::ChildEnded));
    CHECK(restta::passes_block(restta::Msg::GraphicsReload));
    CHECK(restta::fourcc_is(restta::fourcc("TERR"), "TERR"));
    CHECK_EQ(restta::fourcc_text(restta::FourCC{'0', '0', 'd', '\x01'}), std::string("00d."));
    CHECK_EQ(restta::config::kOptionsBlobSize, size_t{0x3c});
    restta::audio::PcmBuffer pcm;
    pcm.channels = 2;
    pcm.samples.resize(10);
    CHECK_EQ(pcm.frames(), size_t{5});
    CHECK(!restta::TaskId{});
    CHECK_EQ(restta::app::kPhaseCount, 6);
    CHECK_EQ(restta::app::LoopConfig{}.tick_hz, 30.0);
    CHECK_EQ(restta::game::units::kTypeCount, restta::game_data::kUnitTypeCount);
    CHECK(!restta::game::units::valid_type(restta::game::units::kNoType));
    const restta::Interpolated<float> x(1.0f);
    CHECK_EQ(x.at(restta::DrawTime{}), 1.0f);
}

TEST("schnittstellen: Header von Welle 4") {
    // Nur Header-Inhalte: die Umsetzungen kommen von den Paketen der Welle 4 (architektur.md 7, 14).
    CHECK_EQ(restta::ui::kFontCount, 4);
    CHECK_EQ(restta::ui::kCursorCount, 31);
    CHECK_EQ(restta::mission::kLevelCount, 25);
    CHECK_EQ(restta::mission::kTrainingLevelCount, 4);
    CHECK_EQ(restta::video::kIntroMovieCount, 3);
    CHECK_EQ(restta::audio::kNoChannel, restta::audio::kNoVoice);
    const restta::ui::TextStyle style;
    CHECK(style.font == restta::ui::FontId::FrontEnd);
    CHECK_EQ(style.scale, 1.0f);
    const restta::ui::FrameRefs none;
    CHECK(!none);
    CHECK(none.button(3) == nullptr);
    const restta::game::units::TypeEntry type;
    CHECK_EQ(type.default_weapon, restta::game::units::kNoType);
    const restta::platform::DisplayMode mode;
    CHECK_EQ(mode.hz, 0);
    // Suchfunktionen der Leveltabelle sind inline und arbeiten auf jeder Tabelle.
    restta::mission::LevelEntry levels[3];
    levels[0].name = "C1M1A";
    levels[1].name = "C1M1D";
    levels[2].name = "ENDGAME";
    CHECK_EQ(restta::mission::level_index(levels, "c1m1d"), 1);
    CHECK_EQ(restta::mission::level_index(levels, "C1M2"), -1);
    CHECK(restta::mission::level_by_name(levels, "Endgame") == &levels[2]);
    CHECK(restta::mission::next_level(levels, levels[0]) == &levels[1]);
    CHECK(restta::mission::next_level(levels, levels[2]) == nullptr);
}

TEST("schnittstellen: Header von Welle 5") {
    // Nur Header-Inhalte: die Umsetzungen kommen von den Paketen der Welle 5 (architektur.md 7, 14).
    namespace r = restta::render;
    CHECK_EQ(r::kTerrainTileCells, 8);
    CHECK_EQ(r::kTerrainVerticesPerCell, 25);
    CHECK_EQ(r::kTerrainTrianglesPerCell, 32);
    CHECK_EQ(r::kDefaultTerrainAmbient, 0xffffffffu);
    const r::TerrainBatch batch;
    CHECK(batch.empty());
    const r::TerrainVertex tv;
    CHECK_EQ(tv.edge_fade, uint8_t{0});

    // Der Aufzeichner der Zeichenschnittstelle ist ganz inline und merkt sich die Reihenfolge.
    r::RecordingSceneSink sink;
    r::SceneSink& s = sink;
    r::ViewParams v;
    v.far_z = 500.0f;
    s.set_view(v);
    const r::PolyVertex tri[3] = {};
    CHECK(s.submit_polygon(r::PolyKind::World, tri, 7));
    const uint32_t tiles[2] = {3, 4};
    s.draw_terrain(tiles);
    s.flush(false);
    s.flush_alpha();
    REQUIRE(sink.calls.size() == size_t{5});
    CHECK(sink.calls[0] == r::RecordingSceneSink::Call::SetView);
    CHECK(sink.calls[2] == r::RecordingSceneSink::Call::Terrain);
    CHECK_EQ(s.view().far_z, 500.0f);
    CHECK_EQ(sink.polygons[0].texture, 7u);
    CHECK_EQ(sink.polygons[0].vertices.size(), size_t{3});
    CHECK_EQ(sink.terrain[0].size(), size_t{2});
    CHECK_EQ(sink.flushes, 1);
    CHECK_EQ(sink.alpha_flushes, 1);

    CHECK_EQ(restta::world::kMissionDepthLayer, 6);
    CHECK_EQ(restta::world::kCameraGroundClearance, 2.0f);
    const restta::world::CameraView cv;
    CHECK_EQ(cv.width, 0);
    CHECK_EQ(cv.frustum.plane_count(), 0);
    const restta::world::WorldHit hit;
    CHECK_EQ(hit.instance, -1);
    CHECK_EQ(restta::world::kInstanceNoRayTest, 0x4u);
    CHECK(restta::mission::MissionOutcome::Running != restta::mission::MissionOutcome::Won);
}

// Header der Vorbereitung von Welle 6.
namespace {
// Attrappe nur zum Übersetzen: Vorgaben der neuen virtuellen Funktionen von MissionHost.
class HostDefaults final : public restta::mission::MissionHost {
public:
    const restta::mission::LevelEntry* selected_level() const override { return nullptr; }
    bool training() const override { return false; }
    std::unique_ptr<restta::mission::MissionScene> make_scene(const restta::mission::LevelEntry&) override {
        return nullptr;
    }
    bool loading_frame() override { return true; }
    void settle_clock() override {}
    void set_world_paused(bool) override {}
    uint32_t add_input(InputFn) override { return 0; }
    uint32_t add_world_phase(int, TickFn) override { return 0; }
    uint32_t add_draw(DrawFn) override { return 0; }
    void remove(uint32_t) override {}
    restta::TaskId transition() const override { return {}; }
    void log_line(std::string_view) override {}
};
}  // namespace

TEST("schnittstellen: Header der Welle 6 übersetzen, Vorgaben") {
    using namespace restta;
    CHECK_EQ(world::kInstanceHidden, 0x4u);
    CHECK(static_cast<int>(mission::MissionOutcome::LieutenantDead) == 5);
    HostDefaults host;
    CHECK_EQ(host.add_tick([](const FrameTime&) {}), 0u);
    host.set_loading_text(0x415);
    CHECK(!host.begin_end_fade(1.0f));
    CHECK(host.end_fade_done());

    const game::units::Unit u;
    CHECK_EQ(u.id, game::units::kNoUnit);
    CHECK(u.alive());
    CHECK_EQ(game::units::kWeaponSlots, 4);
    CHECK_EQ(game::units::side_mask(game::units::Side::Computer), 2u);
    const mission::DialogueDef dd;
    CHECK_EQ(dd.head, -1);
    CHECK_EQ(sizeof(mission::DialogueDef), size_t{24});
    const mission::MissionStatus st;
    CHECK(st.outcome == mission::MissionOutcome::Running);
    const mission::SpawnRequest req;
    CHECK(req.side == game::units::Side::Computer);
    const mission::LevelEntry le;
    CHECK_EQ(le.view_distance, 500.0f);
    const world::GameCamera::Member m;
    CHECK_EQ(m.unit, 0u);
}

namespace {
// Attrappe der Filmausgabe (ui/movie_screen.h): nur übersetzen.
class NoMovie final : public restta::ui::MovieOutput {
public:
    bool start(std::string_view) override { return false; }
    bool tick(double) override { return false; }
    void draw(restta::ui::Canvas&) const override {}
    void stop() override {}
    bool playing() const override { return false; }
};
}  // namespace

TEST("schnittstellen: Header der Welle 7 übersetzen, Vorgaben") {
    using namespace restta;
    // Ergebnis eines Einsatzes aus dem Laufzeitzustand (inline).
    game::units::UnitList units;
    game::units::Unit lt;
    lt.platoon_slot = 36;
    lt.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
    lt.weapons[0].shots = 7;
    const game::units::UnitId lt_id = units.add(lt);
    game::units::Unit bug;
    bug.side = game::units::Side::Computer;
    bug.kind = game::units::UnitKind::Bug;
    bug.flags = game::units::UnitDead;
    bug.killer = lt_id;
    units.add(bug);
    mission::MissionStatus st;
    st.level = "C1M1A";
    st.outcome = mission::MissionOutcome::Won;
    CHECK_EQ(st.dialogue_number, -1);
    const mission::MissionResult r = mission::make_mission_result(units, st, kTraining);
    CHECK_EQ(r.level, std::string("C1M1A"));
    CHECK(r.outcome == mission::MissionOutcome::Won);
    CHECK(r.training);
    REQUIRE(r.soldiers.size() == size_t{1});
    CHECK(r.soldiers[0].leader);
    CHECK_EQ(r.soldiers[0].kills, 1);
    CHECK_EQ(r.soldiers[0].shots, 7u);
    CHECK_EQ(r.enemies_killed, 1);
    CHECK_EQ(r.soldiers_killed, 0);

    const mission::StartPlacement sp;
    CHECK(sp.kind == mission::StartKind::Unknown);
    const video::MovieInfo mi;
    CHECK_EQ(mi.audio_rate, 0);
    NoMovie m;
    CHECK(!m.start("FMV/Hasbro Logo.avi"));
    CHECK(!m.playing());
}

TEST("schnittstellen: Header der Welle 8 übersetzen, Kurzformen der Ereignisse") {
    using namespace restta;
    game::EventQueue q;
    q.begin_tick(5);
    (void)mission::start_sequence(q, 2, "Export/SSE/c1m2/ret-in.SSE", game::kSequenceCamera, 14);
    (void)mission::retrieval_zone(q, mission::RetrievalAction::Activate, "RZone", vec3{1.0f, 2.0f, 3.0f}, 1);
    uint64_t cursor = 0;
    int n = 0;
    q.read(cursor, [&](const game::GameEvent& e) {
        if (n == 0) {
            CHECK(e.kind == game::EventKind::SequenceStart);
            CHECK_EQ(e.a, 2);
            CHECK_EQ(e.b, game::kSequenceCamera);
            CHECK_EQ(e.unit, game::units::UnitId{14});
            CHECK_EQ(e.text, std::string("Export/SSE/c1m2/ret-in.SSE"));
        } else {
            CHECK(e.kind == game::EventKind::RetrievalZone);
            CHECK_EQ(e.a, static_cast<int32_t>(mission::RetrievalAction::Activate));
            CHECK_EQ(e.b, 1);
            CHECK_EQ(e.text, std::string("RZone"));
            CHECK_NEAR(e.pos.y, 2.0f, 1e-6f);
        }
        ++n;
    });
    CHECK_EQ(n, 2);
    const mission::MissionStatus st;
    CHECK(st.objective_text.empty());
    CHECK_EQ(st.result_line, -1);
    CHECK_EQ(ui::ingame::special_bit(ui::ingame::SpecialCommand::CallRetrieval), 1u);
    CHECK_EQ(ui::ingame::special_bit(ui::ingame::SpecialCommand::Truck), 2u);
    CHECK(mission::Retrieval::kLeaderRange == 40.0f);
    const world::SseFile f;
    CHECK_EQ(f.length, 0u);
    CHECK(world::kSseTicksPerSecond == 4800.0);
}

TEST("schnittstellen: Header der Welle 9 übersetzen, Vorgaben") {
    using namespace restta;
    // Speed-Modus und neue Startschalter (app/command_line.h, inline).
    app::CommandLine cl;
    CHECK_EQ(cl.speed_factor(), 1);
    CHECK(!cl.speed_mode());
    cl.headless = true;
    CHECK_EQ(cl.speed_factor(), 0);
    CHECK(cl.speed_mode());
    CHECK(cl.background_requested());
    cl.speed = 4;
    CHECK_EQ(cl.speed_factor(), 4);
    const app::LoopConfig lc;
    CHECK_EQ(lc.speed, 1);
    CHECK(!lc.headless);
    CHECK(!lc.draw_wanted);
    CHECK(!lc.after_tick);
    CHECK_EQ(std::string(app::kBackgroundEnv), std::string("RESTTA_BACKGROUND"));
    // Fenster, Anzeige-Einstellungen.
    const platform::WindowConfig wc;
    CHECK(wc.visible);
    const config::DisplaySettings d;
    CHECK(d.mode == config::ScreenMode::Window);
    CHECK(d.fullscreen_mode == config::ScreenMode::Borderless);
    CHECK(d.integer_scale);
    CHECK(d.borders == config::BorderStyle::Blur);
    CHECK(d.mouse_capture);
    // Ganzzahlige Skalierung aus common/ (Handbuch 5): 1920x1080 mit 640x480 ergibt 2, 1280x720 bleibt gebrochen.
    CHECK_NEAR(re::fit(1920, 1080, 640, 480, kIntegerScale).scale, 2.0f, 1e-6f);
    CHECK_NEAR(re::fit(1280, 720, 640, 480, kIntegerScale).scale, 1.5f, 1e-6f);
    // Einheit: Schadensmeldung, aktive Waffe, Höchstvorrat.
    const game::units::Unit u;
    CHECK_EQ(u.last_attacker, game::units::kNoUnit);
    CHECK_EQ(u.last_hit_tick, 0u);
    CHECK_EQ(u.active_weapon, 0);
    CHECK_EQ(u.weapons[0].max_ammo, -1);
    // Takt als Daten hin und zurück (app/replay.h).
    input::InputFrameData fd;
    fd.down[0x1e] = true;
    fd.mouse.x = 17;
    fd.text = "a";
    fd.focused = false;
    const input::InputFrameData back = input::InputFrame::from_data(fd).data();
    CHECK(back.down[0x1e]);
    CHECK_EQ(back.mouse.x, 17);
    CHECK_EQ(back.text, std::string("a"));
    CHECK(!back.focused);
    const app::InputLog log;
    CHECK_EQ(log.end_tick, 0u);
    CHECK_EQ(log.header.version, 1);
    // Skriptklassen der Kapitel 2 und 3.
    CHECK_EQ(mission::kScriptClassC2M1, 15);
    CHECK_EQ(mission::kScriptClassC3M7, 28);
    CHECK(platform::EventType::DisplayToggle != platform::EventType::Quit);
}

// Vorbereitung Welle 10: neue Arten der Ereignisse (13.73), Besitz der Ansicht (13.74), Wecken (13.75), Zeitquelle
// (13.76) und Testrahmen der Gefechte (13.77). Nur übersetzen und Daten prüfen, nichts aufrufen, was ein Paket umsetzt.
TEST("schnittstellen: Header der Vorbereitung von Welle 10") {
    using namespace restta;
    CHECK(game::EventKind::NovaBomb != game::EventKind::HudState);
    CHECK(game::EventKind::SequenceAttach != game::EventKind::SequenceStart);
    CHECK_EQ(game::kUnitControlCostClass, 0x20);
    mission::ViewLock lock;
    CHECK(lock.acquire(mission::ViewOwner::Sequence));
    CHECK(lock.release(mission::ViewOwner::Sequence));
    const mission::WakeSystem wake;
    CHECK(!wake.rules().strike_team_only);
    TimeSource time;
    time.step();
    CHECK_EQ(time.tick(), 1u);
    const app::FightSetup setup;
    CHECK_EQ(setup.seed, 1u);
    const app::FightReport report;
    CHECK(!report.won);
}
