// restta_simbench: how long a tick takes with many units (docs/engine/scale.md). One command: tools/simbench.ps1.
//
// A real mission runs without a window through app::run_fight (all systems, fixed seed). The probe places N units on
// the walkable mesh in the widest open area of the map, makes them unable to die so that the load stays, and times
// every tick after a warmup. Scenes: idle (bugs without an enemy near them), march (soldiers walking between two
// points), fight (one soldier to four bugs, mixed). --draw adds the time of one drawn frame in a hidden window.
//
//   restta_simbench --data DIR --out FILE [--scenes idle,march,fight] [--units 100,500,1000,2000,5000]
//                   [--level C1M2] [--ticks 300] [--warmup 60] [--budget 90] [--draw]
//                   [--threads N] [--dump DIR]
//
// --threads: threads that build the geometry (0: as the game). --dump: every drawn frame as a PNG, to compare two
// runs picture by picture.

#include "app/mission_harness.h"
#include "app/mission_scene.h"
#include "app/mission_systems.h"
#include "app/screenshot.h"
#include "core/files.h"
#include "core/zones.h"
#include "input/camera_control.h"
#include "nav/nav_mesh.h"
#include "platform/platform.h"
#include "render/terrain_renderer.h"
#include "tools/tool_args.h"
#include "tools/tool_window.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>

#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#endif

namespace {

using namespace restta;
using Clock = std::chrono::steady_clock;

constexpr float kSpacing = 2.0f;             // m between placed units
constexpr float kAreaRadius = 60.0f;         // m, the open area is judged by its walkable ground within this
constexpr float kAreaStep = 16.0f;           // m between the candidates for that area
constexpr float kImmortal = 1e9f;            // health of a placed unit
constexpr int kDrawEvery = 10;               // ticks between drawn frames
constexpr int kMarchTurnTicks = 450;         // march: back and forth
constexpr float kMarchDistance = 80.0f;      // m
constexpr uint32_t kBenchSerial = 1u << 30;  // order numbers no command source of the game reaches
constexpr uint32_t kSeed = 1;

struct Options {
    std::string data;
    std::string out;
    std::string level = "C1M2";
    std::vector<std::string> scenes{"idle", "march", "fight"};
    std::vector<int> units{100, 500, 1000, 2000, 5000};
    int ticks = 300;
    int warmup = 60;
    int budget = 90;  // seconds of measuring per run, fewer ticks when slower
    bool draw = false;
    int threads = 0;
    std::string dump;
};

double ms_between(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

double private_megabytes() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX c{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof c))
        return static_cast<double>(c.PrivateUsage) / (1024.0 * 1024.0);
#endif
    return 0.0;
}

double percentile(std::vector<double> v, double p) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, static_cast<size_t>(p * static_cast<double>(v.size())))];
}

double mean(const std::vector<double>& v) {
    double sum = 0.0;
    for (const double x : v) sum += x;
    return v.empty() ? 0.0 : sum / static_cast<double>(v.size());
}

// Walkable points of the map on a grid of kSpacing, nearest to the middle of its widest open area first.
std::vector<vec3> walkable_points(const app::EngineMissionScene& scene, const nav::NavMesh& nav) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (const nav::NavNode& n : nav.nodes()) {
        if (n.removed) continue;
        x0 = std::min(x0, n.pos.x), x1 = std::max(x1, n.pos.x);
        y0 = std::min(y0, n.pos.y), y1 = std::max(y1, n.pos.y);
    }
    // Grid coordinates counted in integers, so that no float runs as a loop counter.
    const auto steps = [](float from, float to, float step) { return static_cast<int>((to - from) / step) + 1; };
    std::vector<vec3> points;
    for (int row = 0; row < steps(y0, y1, kSpacing); ++row)
        for (int column = 0; column < steps(x0, x1, kSpacing); ++column) {
            const float x = x0 + static_cast<float>(column) * kSpacing;
            const float y = y0 + static_cast<float>(row) * kSpacing;
            const auto z = scene.ground_height(x, y);
            if (z && nav.region_at({x, y, *z})) points.push_back({x, y, *z});
        }
    vec3 best{};
    size_t best_count = 0;
    for (int row = 0; row < steps(y0, y1, kAreaStep); ++row)
        for (int column = 0; column < steps(x0, x1, kAreaStep); ++column) {
            const float x = x0 + static_cast<float>(column) * kAreaStep;
            const float y = y0 + static_cast<float>(row) * kAreaStep;
            const size_t count = static_cast<size_t>(std::count_if(points.begin(), points.end(), [&](vec3 p) {
                return (p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) < kAreaRadius * kAreaRadius;
            }));
            if (count > best_count) best_count = count, best = {x, y, 0.0f};
        }
    const auto from_best = [&](vec3 p) { return (p.x - best.x) * (p.x - best.x) + (p.y - best.y) * (p.y - best.y); };
    std::stable_sort(points.begin(), points.end(), [&](vec3 a, vec3 b) { return from_best(a) < from_best(b); });
    return points;
}

// One run: places the units, then times the ticks.
class Bench {
public:
    Bench(const Options& opt, std::string scene, int count, tools::ToolGl* gl)
        : opt_(opt), scene_name_(std::move(scene)), count_(count), gl_(gl) {}

    bool probe(app::EngineMissionScene& scene, uint64_t tick) {
        const auto now = Clock::now();
        if (tick == 0) {
            populate(scene);
        } else if (measuring_) {
            tick_ms_.push_back(ms_between(last_, now));
        }
        if (scene_name_ == "march" && tick % kMarchTurnTicks == 0) march(scene, (tick / kMarchTurnTicks) % 2 == 0);
        if (tick == static_cast<uint64_t>(opt_.warmup)) start_measuring();
        const bool done = measuring_ && (static_cast<int>(tick_ms_.size()) >= opt_.ticks ||
                                         ms_between(started_, now) > 1000.0 * opt_.budget);
        if (gl_ && measuring_ && tick % kDrawEvery == 0) draw(scene, tick);
        if (done) {
            memory_after_ = private_megabytes();
            prof::Scope::collect(nullptr);
            measuring_ = false;
            return false;
        }
        last_ = Clock::now();
        return true;
    }

    void write(std::FILE* f, const app::FightReport& report) const {
        const double n = static_cast<double>(std::max<size_t>(1, tick_ms_.size()));
        std::fprintf(f, "| %s | %d | %d | %zu | %.2f | %.2f | %.2f | %.0f |", scene_name_.c_str(), count_, placed_,
                     tick_ms_.size(), percentile(tick_ms_, 0.5), percentile(tick_ms_, 0.95), percentile(tick_ms_, 1.0),
                     memory_after_ - memory_before_);
        for (size_t z = 0; z < prof::kZones; ++z)
            std::fprintf(f, " %.2f |", static_cast<double>(totals_.ns[z]) / n / 1e6);
        std::fprintf(f, " %016llx |", static_cast<unsigned long long>(report.sim_hash));
        if (gl_)
            std::fprintf(f, " %.2f | %.0f | %.0f | %.0f |", mean(draw_ms_), mean(draw_batches_), mean(draw_polygons_),
                         mean(draw_vertices_));
        std::fprintf(f, "\n");
        std::fflush(f);
    }

    // Calls per tick, for the zones that are searches.
    void write_calls(std::FILE* f) const {
        const double n = static_cast<double>(std::max<size_t>(1, tick_ms_.size()));
        std::fprintf(f, "<!-- calls per tick %s %d:", scene_name_.c_str(), count_);
        for (size_t z = 0; z < prof::kZones; ++z)
            if (totals_.calls[z])
                std::fprintf(f, " %s=%.1f", prof::kZoneNames[z], static_cast<double>(totals_.calls[z]) / n);
        std::fprintf(f, " -->\n");
    }

private:
    void start_measuring() {
        totals_ = {};
        prof::Scope::collect(&totals_);
        measuring_ = true;
        started_ = Clock::now();
    }

    void populate(app::EngineMissionScene& scene) {
        auto* systems = dynamic_cast<app::MissionSystems*>(scene.extension());
        if (!systems || !systems->nav_mesh()) return;
        const std::vector<vec3> points = walkable_points(scene, *systems->nav_mesh());
        memory_before_ = private_megabytes();
        for (int i = 0; i < count_ && i < static_cast<int>(points.size()); ++i) {
            // A fixed scatter of the soldiers among the bugs: every fifth unit in a shuffled order.
            const bool soldier = scene_name_ == "march" || (scene_name_ == "fight" && (i * 2654435761u >> 7) % 5 == 0);
            mission::SpawnRequest q;
            if (soldier) {
                q.type = game::units::kDefaultSoldierType;
                q.side = game::units::Side::Human;
            } else {
                q.type_name = "ST_UNIT_TYPE_BUG_WARRIOR";
                q.side = game::units::Side::Computer;
            }
            q.position = points[static_cast<size_t>(i)];
            q.yaw = static_cast<float>(i % 7);
            const game::units::UnitId id = systems->spawn(q);
            game::units::Unit* u = scene.runtime().units().find(id);
            if (!u) continue;
            u->health = u->max_health = kImmortal;
            ids_.push_back(id);
            ++placed_;
        }
        if (!points.empty()) centre_ = points.front();
    }

    void march(app::EngineMissionScene& scene, bool out) {
        ++serial_;
        for (const game::units::UnitId id : ids_) {
            game::units::Unit* u = scene.runtime().units().find(id);
            if (!u) continue;
            game::units::UnitOrder o;
            o.kind = game::units::OrderKind::Move;
            o.point = {centre_.x + (out ? kMarchDistance : 0.0f), centre_.y, centre_.z};
            o.serial = kBenchSerial + serial_;
            u->order = o;
        }
    }

    void draw(app::EngineMissionScene& scene, uint64_t tick) {
        if (!aimed_) {
            // The view of the game from furthest out, over the middle of the placed units. A pose of its own: the
            // pose of the mission still flies through its intro, partly below the ground.
            aimed_ = true;
            const vec3 centre = centre_;
            scene.set_picture_pose([centre](input::CameraPose& pose) {
                pose = input::CameraPose{};  // yaw pi, pitch 0.5: looking north and down
                pose.distance = input::CameraControl::kMaxDistance;
                pose.target = centre;
                pose.eye = centre + vec3{0.0f, -std::cos(pose.pitch), std::sin(pose.pitch)} * pose.distance;
                pose.look_pitch = kPi * 0.5f - pose.pitch;
                pose.look_yaw = pose.yaw + kPi;
            });
        }
        gl_->window.pump();
        render::Renderer& r = gl_->renderer;
        const auto t0 = Clock::now();
        r.begin_frame();
        DrawTime t;
        t.tick = tick;
        t.frame = tick;
        scene.draw(t);
        r.end_frame();
        (void)r.read_logical_pixel(0, 0);  // waits until the card has drawn
        draw_ms_.push_back(ms_between(t0, Clock::now()));
        if (!opt_.dump.empty()) {
            const std::string path =
                opt_.dump + "/" + scene_name_ + "_" + std::to_string(count_) + "_" + std::to_string(tick) + ".png";
            const std::vector<uint8_t> rgb = r.read_logical_rgb();
            if (!app::write_png_file(path, r.display().logical_width(), r.display().logical_height(), rgb))
                std::fprintf(stderr, "cannot write %s\n", path.c_str());
        }
        draw_batches_.push_back(r.stats().batches);
        draw_polygons_.push_back(r.stats().polygons);
        draw_vertices_.push_back(r.stats().vertices);
    }

    const Options& opt_;
    std::string scene_name_;
    int count_;
    tools::ToolGl* gl_;
    std::vector<game::units::UnitId> ids_;
    int placed_ = 0;
    vec3 centre_{};
    uint32_t serial_ = 0;
    bool measuring_ = false;
    bool aimed_ = false;
    Clock::time_point last_, started_;
    prof::Totals totals_;
    std::vector<double> tick_ms_, draw_ms_, draw_batches_, draw_polygons_, draw_vertices_;
    double memory_before_ = 0.0, memory_after_ = 0.0;
};

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out;
    size_t from = 0;
    for (size_t comma = 0; (comma = s.find(',', from)) != std::string::npos; from = comma + 1)
        out.push_back(s.substr(from, comma - from));
    out.push_back(s.substr(from));
    return out;
}

bool parse(int argc, char** argv, Options& o) {
    tools::ArgReader args(argc, argv);
    while (args.next()) {
        std::string list;
        if (args.value("--data", o.data) || args.value("--out", o.out) || args.value("--level", o.level) ||
            args.value("--ticks", o.ticks) || args.value("--warmup", o.warmup) || args.value("--budget", o.budget) ||
            args.value("--threads", o.threads) || args.value("--dump", o.dump) || args.flag("--draw", o.draw))
            continue;
        if (args.value("--scenes", list)) {
            o.scenes = split(list);
        } else if (args.value("--units", list)) {
            o.units.clear();
            for (const std::string& n : split(list)) o.units.push_back(std::atoi(n.c_str()));
        } else {
            args.unknown();
            return false;
        }
    }
    return !o.data.empty() && !o.out.empty();
}

void write_header(std::FILE* f, const Options& o) {
    std::fprintf(f, "restta_simbench: level %s, seed %u, warmup %d ticks, up to %d ticks, sizeof(Unit) %zu\n\n",
                 o.level.c_str(), kSeed, o.warmup, o.ticks, sizeof(game::units::Unit));
    std::fprintf(f, "| scene | units | placed | ticks | median ms | p95 ms | max ms | MB |");
    for (const char* z : prof::kZoneNames) std::fprintf(f, " %s |", z);
    std::fprintf(f, " sim hash |%s\n|", o.draw ? " frame ms | draw calls | polygons | vertices |" : "");
    for (size_t i = 0; i < 9 + prof::kZones + (o.draw ? 4 : 0); ++i) std::fprintf(f, "---|");
    std::fprintf(f, "\n");
}

}  // namespace

int restta_main(int argc, char** argv) {
    Options opt;
    if (!parse(argc, argv, opt)) return 2;
    const files::FileSystem fs(opt.data);
    const std::unique_ptr<std::FILE, int (*)(std::FILE*)> out(std::fopen(opt.out.c_str(), "w"), &std::fclose);
    if (!out) return 2;

    std::unique_ptr<tools::ToolGl> gl;
    std::unique_ptr<render::TerrainRenderer> terrain;
    if (opt.draw) {
        gl = std::make_unique<tools::ToolGl>();
        if (!gl->open(fs, {"restta_simbench", 640, 480, true})) return 1;
        gl->renderer.set_threads(static_cast<unsigned>(std::max(0, opt.threads)));
        terrain = std::make_unique<render::TerrainRenderer>(gl->renderer);
        terrain->set_texture_resolver(tools::registry_resolver(*gl->registry));
    }

    write_header(out.get(), opt);
    for (const std::string& scene : opt.scenes)
        for (const int count : opt.units) {
            Bench bench(opt, scene, count, gl.get());
            app::FightSetup setup;
            setup.level = opt.level;
            setup.seed = kSeed;
            setup.ticks = 1u << 30;
            setup.stop_on_end = false;
            setup.probe = [&bench](app::EngineMissionScene& s, uint64_t tick) { return bench.probe(s, tick); };
            if (gl) setup.graphics = {&gl->renderer, &*gl->registry, terrain.get()};
            const Result<app::FightReport> report = app::run_fight(fs, setup);
            prof::Scope::collect(nullptr);
            if (!report) {
                std::fprintf(out.get(), "run failed (%s %d): %s\n", scene.c_str(), count, report.error().c_str());
                return 1;
            }
            bench.write(out.get(), *report);
            bench.write_calls(stderr);
        }
    if (terrain) terrain->release();
    if (gl) gl->close();
    return 0;
}
