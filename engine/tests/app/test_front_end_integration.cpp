// Zusammenspiel der Pakete von Welle 4 ohne Fenster (Integration Welle 4): der FrontEndHost der Engine
// (app/front_end_host.h) mit den echten Umsetzungen ui::ScreenManager, ui::FontSet, mission::level_table() und dem
// Front-End-Task 0x22 (ui/frontend/front_end.h) auf den Dateien der Installation. Die Pakete haben dasselbe gegen
// Attrappen geprüft (StackScreens, FakeText, eine erfundene Leveltabelle); hier laufen ihre Umsetzungen zusammen, mit
// den Blenden der Bildschirmverwaltung in Ticks. Die Klickpunkte sind dieselben wie im Lauf von restta mit --click
// (docs/engine.md, Welle 4). Ohne RESTTA_DATA übersprungen.
#include "test.h"

#include "app/front_end_host.h"
#include "app/mission_host.h"
#include "core/files.h"
#include "core/tasks.h"
#include "game/flow.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "platform/platform.h"
#include "ui/canvas.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/image_source.h"
#include "ui/screen_manager.h"
#include "ui/text.h"

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;

namespace {

constexpr int kMainMenu = 0x23;
constexpr int kTrainingSelect = 0x31;
constexpr int kOverview = 0x27;
constexpr int kCampaign = 0x28;
constexpr int kEffectPress = 0x38;  // Beep7.wav beim Drücken (ui/frontend/frontend_screen.h)
constexpr TaskClass kEndProbeClass = 0x7d;

// Elter des Front Ends: merkt sich das Ergebnis aus ChildEnded.
class EndProbe final : public Task {
public:
    explicit EndProbe(std::vector<int64_t>& results) : results_(results) {}
    int64_t on_message(TaskKernel&, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::ChildEnded && args.a == game::kFrontEndClass) results_.push_back(args.b);
        return 0;
    }

private:
    std::vector<int64_t>& results_;
};

// Wie app::Engine::link_services, nur mit RecordingCanvas statt Renderer und erfundenen Texturkennungen.
struct Assembly {
    explicit Assembly(const std::string& dir) : fs(dir), host(fs, locale) {
        if (auto l = game_data::load_locale(fs, game_data::Language::English)) locale = l.take();
        const ui::TextureLookup lookup = [this](std::string_view path) { return texture_id(path); };
        fonts_ok = static_cast<bool>(fonts.load(fs, "eng", lookup));
        app::EngineFrontEndHost::Links& l = host.links();
        l.text = [this]() -> const ui::TextRenderer* { return &fonts; };
        l.levels = [] { return mission::level_table(); };
        l.training_levels = [] { return mission::training_levels(); };
        l.make_screens = [this, lookup]() -> std::unique_ptr<ui::ScreenHost> {
            auto m = std::make_unique<ui::ScreenManager>(fs, lookup);
            manager = m.get();
            return m;
        };
        l.play_effect = [this](int id) { effects.push_back(id); };
        l.play_music = [this](int track) { music.push_back(track); };
        l.canvas = [this]() -> ui::Canvas* {
            canvas.clear();
            return &canvas;
        };
        kernel.register_class(kEndProbeClass, [this]() { return std::make_unique<EndProbe>(ended); }, "Probe");
        ui::frontend::register_front_end_class(kernel, host);
        const TaskId probe = kernel.spawn(kEndProbeClass, TaskId{});
        MsgArgs a;
        a.a = game::kFrontEndMainMenu;
        front = kernel.spawn(game::kFrontEndClass, probe, a);
        kernel.flush();
    }

    ui::TextureId texture_id(std::string_view path) {
        const auto [it, added] = textures.emplace(std::string(path), static_cast<ui::TextureId>(textures.size() + 1));
        return it->second;
    }

    void tick() {
        const input::InputFrame f = sampler.end_tick(1.0 / 30.0);
        host.deliver_input(f, 1.0f / 30.0f);
        kernel.flush();
    }
    void wait(int ticks) {
        for (int i = 0; i < ticks; ++i) tick();
    }
    void mouse(platform::EventType type, int x, int y) {
        platform::Event e;
        e.type = type;
        e.x = x;
        e.y = y;
        if (type != platform::EventType::MouseMove) e.button = platform::MouseLeft;
        sampler.on_event(e);
    }
    // Wie --click: Bewegen und Drücken, ein Tick, Loslassen, ein Tick; danach Ausblende, Wechsel und Einblende.
    void click(int x, int y) {
        mouse(platform::EventType::MouseMove, x, y);
        mouse(platform::EventType::MouseDown, x, y);
        tick();
        mouse(platform::EventType::MouseUp, x, y);
        tick();
        wait(40);
    }
    // Bildschirm ganz oben, solange das Front End lebt (danach gehört die Verwaltung niemandem mehr).
    int top_kind() const {
        if (!kernel.get(front) || !manager || !manager->top()) return -1;
        return manager->top()->kind();
    }

    // Reihenfolge: host und fonts vor kernel, damit die Tasks beim Abbau des Kerns noch abmelden können.
    files::FileSystem fs;
    game_data::LocaleTable locale;
    ui::FontSet fonts;
    bool fonts_ok = false;
    ui::RecordingCanvas canvas;
    std::map<std::string, ui::TextureId> textures;
    std::vector<int> effects;
    std::vector<int> music;
    std::vector<int64_t> ended;
    app::EngineFrontEndHost host;
    ui::ScreenManager* manager = nullptr;
    input::InputSampler sampler;
    TaskKernel kernel;
    TaskId front;
};

bool has_texture(const ui::RecordingCanvas& c, ui::TextureId id) {
    for (const ui::DrawCall& q : c.quads())
        if (q.texture == id) return true;
    return false;
}

}  // namespace

TEST("app: Welle 4 zusammen: Hauptmenü bis Trainingseinsatz mit echter Bildschirmverwaltung") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    Assembly s(dir);
    REQUIRE(s.fonts_ok);
    REQUIRE(s.manager != nullptr);
    s.wait(20);  // Einblende 0.4 s
    CHECK_EQ(s.top_kind(), kMainMenu);
    CHECK(!s.music.empty() && s.music.back() == 6);  // Genric theme.wav (0x529c00)

    // Gezeichnet über FontSet: die Willkommenszeile nutzt Glyphen der Schrift "text blocks".
    REQUIRE(s.host.draw_surface());
    CHECK(s.canvas.quads().size() > 10);
    CHECK(has_texture(s.canvas, s.fonts.glyph_texture(ui::FontId::TextBlocks, 'W')));

    s.click(380, 445);  // Training
    CHECK_EQ(s.top_kind(), kTrainingSelect);
    s.click(112, 318);  // TR_1
    CHECK_EQ(s.top_kind(), kOverview);
    s.click(563, 458);  // Haken der Übersicht (c5)
    CHECK_EQ(s.top_kind(), kCampaign);
    s.click(156, 474);  // LaunchTeam

    REQUIRE(s.host.selection().has_value());
    CHECK_EQ(s.host.selection()->level, std::string("C1M1A"));
    CHECK(s.host.selection()->training);
    REQUIRE(s.ended.size() == 1);
    CHECK_EQ(s.ended[0], game::kFrontEndStartMission);
    // Welle 5: der MissionHost der Engine wählt den Einsatz aus dieser Wahl (Klasse 4 liest selected_level).
    app::EngineMissionHost mission_host(s.host);
    mission_host.links().levels = [] { return mission::level_table(); };
    REQUIRE(mission_host.selected_level() != nullptr);
    CHECK(mission_host.selected_level() == &mission::level_table()[0]);
    CHECK(mission_host.training());
    CHECK(s.kernel.get(s.front) == nullptr);
    CHECK_EQ(s.host.input_count(), size_t{0});
    CHECK_EQ(s.host.draw_count(), size_t{0});
    bool pressed = false;
    for (const int e : s.effects) pressed = pressed || e == kEffectPress;
    CHECK(pressed);
}

TEST("app: Welle 4 zusammen: Weiterspielen bis zur Einsatzbesprechung der Kampagne") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    Assembly s(dir);
    if (!s.fs.exists(game_data::platoon_path(game_data::kSlotInPlay))) SKIP("platoons/inplay.plt fehlt");
    s.wait(20);
    CHECK_EQ(s.top_kind(), kMainMenu);
    s.click(431, 447);  // ContinueGame (SelectOption PB5 bei 187 + 224, 389 + 38)
    CHECK_EQ(s.top_kind(), kOverview);
    s.click(563, 458);  // c5
    CHECK_EQ(s.top_kind(), kCampaign);
    CHECK(!s.host.selection().has_value());
    CHECK(s.ended.empty());
}

TEST("app: FrontEndHost der Engine: Tooltip und Ladegruppen an die Einhänger (Welle 5)") {
    // Ohne Spieldateien: die Einhänger der Engine (ui::MouseCursor::set_tooltip, audio::SoundSystem::load_effects,
    // free_effects) als Aufzeichnung; ohne Einhänger keine Wirkung.
    const files::FileSystem fs(test::temp_dir("app_front_end_links"));
    const game_data::LocaleTable locale;
    app::EngineFrontEndHost host(fs, locale);
    ui::frontend::FrontEndHost& base = host;
    base.set_tooltip("ohne Einhänger");
    base.load_effects(8);
    base.free_effects(8);

    std::vector<std::string> tips;
    std::vector<uint32_t> loaded, freed;
    host.links().set_tooltip = [&](std::string_view t) { tips.emplace_back(t); };
    host.links().load_effects = [&](uint32_t m) { loaded.push_back(m); };
    host.links().free_effects = [&](uint32_t m) { freed.push_back(m); };
    base.set_tooltip("Launch");
    base.set_tooltip("");
    base.load_effects(0x8);
    base.free_effects(0x8);
    REQUIRE(tips.size() == 2);
    CHECK_EQ(tips[0], std::string("Launch"));
    CHECK(tips[1].empty());
    REQUIRE(loaded.size() == 1);
    CHECK_EQ(loaded[0], uint32_t{0x8});
    REQUIRE(freed.size() == 1);
    CHECK_EQ(freed[0], uint32_t{0x8});
}

TEST("app: the front end host of the engine loads the soldier portraits (RST-5804)") {
    // The front end looks for ImageSource with dynamic_cast and draws empty frames without it, so the real host has to
    // be checked: the flow tests bring a host of their own.
    const std::string dir = test::temp_dir("app_front_end_portraits");
    files::FileSystem fs(dir);
    const std::string face = "Common/ProfileIcons/Male/PIML_0.ppm";
    const std::vector<uint8_t> bytes = {'P', '6'};
    REQUIRE(fs.write_all(face, bytes));
    fs.clear_cache();
    const game_data::LocaleTable locale;
    app::EngineFrontEndHost host(fs, locale);
    ui::frontend::FrontEndHost& base = host;
    auto* images = dynamic_cast<ui::frontend::ImageSource*>(&base);
    REQUIRE(images != nullptr);
    CHECK_EQ(images->image(face), ui::kNoTexture);  // not linked

    std::vector<std::string> asked;
    host.links().image = [&](std::string_view path) {
        asked.emplace_back(path);
        return ui::TextureId{7};
    };
    CHECK_EQ(images->image(face), ui::TextureId{7});
    CHECK_EQ(images->image("Common/ProfileIcons/Male/missing.ppm"), ui::kNoTexture);
    REQUIRE(asked.size() == 1);
    CHECK_EQ(asked[0], face);
}
