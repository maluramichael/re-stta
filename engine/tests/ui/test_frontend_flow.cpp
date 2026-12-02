// Tests für das Front End (ui/frontend): Klickfolgen per erfundenem InputFrame gegen Attrappen von FrontEndHost,
// ScreenHost und TextRenderer. Ohne RESTTA_DATA liegt eine kleine erfundene Interface.b2d im Temp-Ordner (eigene
// Lagen, nur die Steuernamen der Exe-Tabelle); mit RESTTA_DATA bauen die Attrappen die Rahmen aus der echten
// Interface.b2d, und die Klickpunkte aus docs/eingabe.md laufen gegen die echten Rahmen.
#include "../test.h"

#include "assets/b2d.h"
#include "core/files.h"
#include "core/tasks.h"
#include "game/flow.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "ui/button.h"
#include "ui/editbox.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/frontend_screen.h"
#include "ui/frontend/frontend_table.h"
#include "ui/frontend/main_menu.h"
#include "ui/frontend/training_select.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;
namespace fe = restta::ui::frontend;

namespace {

// ---------------------------------------------------------------- erfundene Interface.b2d (eigene Lagen)
constexpr std::string_view kFakeInterface =
    "[F0]\n"
    "D=\"FederalNetwork\" 400 90\n"
    "B0=\"title\" -1 1 10 10 300 20 0 0 0 0 0 0\n"
    "[F1]\n"
    "D=\"SelectOption\" 400 80\n"
    "PB0=\"ContinueGame\" \"continue\" 0 10 10 40 40\n"
    "PB1=\"NewGame\" \"new_game\" 0 60 10 40 40\n"
    "PB2=\"LoadGame\" \"load_game\" 0 110 10 40 40\n"
    "PB3=\"GameOptions\" \"options_icon\" 0 160 10 40 40\n"
    "PB4=\"ExitGame\" \"quit\" 0 210 10 40 40\n"
    "PB5=\"Training\" \"training_icon\" 0 260 10 40 40\n"
    "[F2]\n"
    "D=\"StarshipTroopersBackground\" 640 480\n"
    "[F3]\n"
    "D=\"TrainingSelect\" 640 480\n"
    "B0=\"i1\" -1 1 50 100 80 80 0 0 0 0 0 0\n"
    "B1=\"l1\" -1 2 50 200 80 20 0 0 0 0 0 0\n"
    "B2=\"i2\" -1 3 200 100 80 80 0 0 0 0 0 0\n"
    "B3=\"l2\" -1 4 200 200 80 20 0 0 0 0 0 0\n"
    "B4=\"i3\" -1 5 350 100 80 80 0 0 0 0 0 0\n"
    "B5=\"l3\" -1 6 350 200 80 20 0 0 0 0 0 0\n"
    "B6=\"i4\" -1 7 500 100 80 80 0 0 0 0 0 0\n"
    "B7=\"l4\" -1 8 500 200 80 20 0 0 0 0 0 0\n"
    "B8=\"head\" -1 9 200 50 240 20 0 0 0 0 0 0\n"
    "PB0=\"TR_1\" \"team select\" 0 60 240 30 20\n"
    "PB1=\"TR_2\" \"team select\" 0 210 240 30 20\n"
    "PB2=\"TR_3\" \"team select\" 0 360 240 30 20\n"
    "PB3=\"TR_4\" \"team select\" 0 510 240 30 20\n"
    "PB4=\"TR_CANCEL\" \"back\" 0 580 420 40 40\n"
    "[F4]\n"
    "D=\"TrainingSelectIcons\" 512 128\n"
    "B0=\"a\" -1 1 0 0 128 128 0 0 0 0 0 0\n"
    "B1=\"b\" -1 2 128 0 128 128 0 0 0 0 0 0\n"
    "B2=\"c\" -1 3 256 0 128 128 0 0 0 0 0 0\n"
    "B3=\"d\" -1 4 384 0 128 128 0 0 0 0 0 0\n"
    "[F5]\n"
    "D=\"TerranSpacePanel\" 400 80\n"
    "B0=\"title\" -1 1 10 5 200 20 0 0 0 0 0 0\n"
    "PB0=\"c4\" \"SaveIcon\" 0 200 30 40 40\n"
    "PB1=\"c5\" \"ok_icon\" 0 250 30 40 40\n"
    "PB2=\"c6\" \"back\" 0 300 30 40 40\n"
    "[F6]\n"
    "D=\"CampaignGame\" 640 480\n"
    "[F7]\n"
    "D=\"PlatoonManagerControlPanel\" 260 120\n"
    "B0=\"title\" -1 1 10 5 200 20 0 0 0 0 0 0\n"
    "PB0=\"MissionBriefing\" \"mission_brief_icon\" 0 10 70 40 40\n"
    "PB1=\"UnitDescription\" \"platoon_setup_icon\" 0 60 70 40 40\n"
    "PB2=\"UnitEquip\" \"unit_setup_icon\" 0 110 70 40 40\n"
    "PB3=\"LaunchTeam\" \"ok_icon\" 0 160 70 40 40\n"
    "PB4=\"ExitCampaign\" \"back\" 0 210 70 40 40\n"
    "[F8]\n"
    "D=\"PlatoonManagerControlPanelDebrief\" 260 120\n"
    "PB0=\"ExitDebrief\" \"ok_icon\" 0 160 70 40 40\n"
    "[F9]\n"
    "D=\"StrikeTeam\" 380 160\n"
    "PB0=\"AutoSelect\" \"team select\" 0 300 10 30 20\n"
    "[F10]\n"
    "D=\"MissionBrief\" 320 340\n"
    "B0=\"text\" -1 1 10 10 280 300 0 0 0 0 0 0\n"
    "PB0=\"BriefDown\" \"scrolldn\" 0 290 300 18 18\n"
    "PB1=\"BriefUp\" \"scrollup\" 0 290 280 18 18\n"
    "[F11]\n"
    "D=\"NewPlatoon\" 640 480\n"
    "B0=\"name1\" -1 3 100 100 200 20 0 0 0 0 0 0\n"
    "B1=\"name2\" -1 4 100 150 200 20 0 0 0 0 0 0\n"
    "PB0=\"NP_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB1=\"NP_Cancel\" \"back\" 0 560 400 40 40\n"
    "[F12]\n"
    "D=\"Options\" 640 480\n"
    "PB0=\"OP_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB1=\"OP_CANCEL\" \"back\" 0 560 400 40 40\n"
    "[F13]\n"
    "D=\"LoadSaveCapaign\" 640 480\n"
    "PB0=\"LS_0\" \" \" 0 100 100 200 16\n"
    "PB1=\"LS_1\" \" \" 0 100 120 200 16\n"
    "PB2=\"LS_LOAD_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB3=\"LS_LOAD_CANCEL\" \"back\" 0 560 400 40 40\n"
    "PB4=\"LS_SAVE_OK\" \"ok_icon\" 0 400 400 40 40\n"
    "PB5=\"LS_SAVE_CANCEL\" \"back\" 0 450 400 40 40\n";

// ---------------------------------------------------------------- Attrappe TextRenderer
struct DrawnText {
    std::string text;
    float x = 0, y = 0;
};

class FakeText final : public ui::TextRenderer {
public:
    mutable std::vector<DrawnText> drawn;
    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override {
        std::vector<std::string_view> lines;
        size_t start = 0;
        for (size_t i = 0; i <= text.size(); ++i)
            if (i == text.size() || text[i] == '\n') {
                lines.push_back(text.substr(start, i - start));
                start = i + 1;
            }
        return lines;
    }
    float draw(ui::Canvas&, std::string_view text, float x, float y, const ui::TextStyle&) const override {
        drawn.push_back({std::string(text), x, y});
        return static_cast<float>(text.size() * 6);
    }
    float draw_block(ui::Canvas&, std::string_view text, const ui::RectF& box, const ui::TextStyle&) const override {
        drawn.push_back({std::string(text), box.x0, box.y0});
        return 10;
    }
};

// ---------------------------------------------------------------- Attrappe ScreenHost (Stapel ohne Blende)
class StackScreens final : public ui::ScreenHost {
public:
    explicit StackScreens(const files::FileSystem& fs) : fs_(fs) {}

    ui::Screen& open(ui::Screen& parent, std::unique_ptr<ui::Screen> child) override {
        ui::Screen& ref = *child;
        child->attach(this, &parent);
        stack_.push_back(std::move(child));
        ref.on_open();
        return ref;
    }
    void close(ui::Screen& screen, int64_t result) override {
        for (const auto& p : pending_)
            if (p.first == &screen) return;
        pending_.push_back({&screen, result});
    }
    ui::FrameRefs build_frame(ui::Widget& parent, const ui::FrameSpec& spec) override {
        const assets::B2dDocument* doc = document(spec.b2d_path);
        if (!doc) return {};
        const assets::B2dFrame* f = doc->find_frame(spec.frame);
        if (!f) return {};
        ui::FrameRefs refs;
        auto& g = parent.emplace<ui::Group>(
            ui::RectF::xywh(spec.x, spec.y, static_cast<float>(f->width), static_cast<float>(f->height)));
        refs.root = &g;
        refs.width = static_cast<float>(f->width);
        refs.height = static_cast<float>(f->height);
        // Bilder als Gruppen (nie getroffen), dann die Knöpfe.
        for (const assets::B2dBitmap& b : f->bitmaps)
            g.emplace<ui::Group>(ui::RectF::xywh(static_cast<float>(b.x), static_cast<float>(b.y),
                                                 static_cast<float>(b.w), static_cast<float>(b.h)));
        if (spec.buttons) {
            for (const assets::B2dButton& pb : f->buttons) {
                int id = -1;
                for (const ui::NameId& n : spec.names)
                    if (files::iequals(n.name, pb.control)) {
                        id = n.id + spec.id_offset;
                        break;
                    }
                auto& btn = g.emplace<ui::Button>(ui::RectF::xywh(static_cast<float>(pb.x), static_cast<float>(pb.y),
                                                                  static_cast<float>(pb.w), static_cast<float>(pb.h)),
                                                  id);
                refs.buttons.push_back(&btn);
            }
        }
        ++frames_built;
        return refs;
    }
    uint32_t ticks() const override { return ticks_; }
    ui::Screen& set_root(std::unique_ptr<ui::Screen> root) override {
        stack_.clear();
        root->attach(this, nullptr);
        stack_.push_back(std::move(root));
        stack_.front()->on_open();
        return *stack_.front();
    }
    void update(const input::InputFrame& in, float tick_seconds) override {
        ++ticks_;
        if (ui::Screen* t = top()) t->ui().update(in);
        const input::InputFrame idle;
        const size_t n = stack_.size();
        for (size_t i = 0; i < n && i < stack_.size(); ++i) stack_[i]->tick(i + 1 == n ? in : idle, tick_seconds);
        while (!pending_.empty()) {
            const auto [screen, result] = pending_.front();
            pending_.erase(pending_.begin());
            close_now(screen, result);
        }
    }
    void draw(ui::Canvas& canvas) const override {
        for (const auto& s : stack_) s->draw(canvas);
    }
    ui::Screen* top() const override { return stack_.empty() ? nullptr : stack_.back().get(); }
    bool empty() const override { return stack_.empty(); }
    const game::FadeState& fade() const override { return fade_; }

    int frames_built = 0;
    std::vector<int> closed_kinds;

private:
    const assets::B2dDocument* document(std::string_view path) {
        const std::string key = files::normalize(path);
        auto it = docs_.find(key);
        if (it == docs_.end()) {
            auto r = assets::load_b2d(fs_, path);
            it = docs_.emplace(key, r ? std::optional<assets::B2dDocument>(r.take()) : std::nullopt).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    void close_now(ui::Screen* screen, int64_t result) {
        size_t i = 0;
        while (i < stack_.size() && stack_[i].get() != screen) ++i;
        if (i == stack_.size()) return;
        while (stack_.size() > i + 1) {  // offene Kinder schließen mit
            stack_.back()->on_close();
            stack_.pop_back();
        }
        screen->on_close();
        ui::Screen* parent = screen->parent();
        const int kind = screen->kind();
        std::unique_ptr<ui::Screen> dead = std::move(stack_[i]);
        stack_.erase(stack_.begin() + static_cast<std::ptrdiff_t>(i));
        dead.reset();
        closed_kinds.push_back(kind);
        if (parent) parent->on_child_closed(kind, result);
    }

    const files::FileSystem& fs_;
    std::vector<std::unique_ptr<ui::Screen>> stack_;
    std::vector<std::pair<ui::Screen*, int64_t>> pending_;
    std::map<std::string, std::optional<assets::B2dDocument>> docs_;
    game::FadeState fade_;
    uint32_t ticks_ = 0;
};

// ---------------------------------------------------------------- Attrappe FrontEndHost
constexpr std::array<mission::LevelEntry, 7> kFakeLevels = {{
    {5, "C1M1A", -1, 0, "", "training"},
    {6, "C1M1D", -1, 0, "", "training"},
    {7, "C1M1B", -1, 0, "", "training"},
    {8, "C1M1C", -1, 0, "", "training"},
    {9, "C1M2", -1, 0, "", "klendathu"},
    {10, "C1M3", -1, 0, "", "klendathu"},
    {29, "ENDGAME", -1, 2, "", "klendathu"},
}};
constexpr std::array<std::string_view, 4> kFakeTraining = {"C1M1A", "C1M1D", "C1M1B", "C1M1C"};

class FakeHost final : public fe::FrontEndHost {
public:
    explicit FakeHost(std::string root) : fs(std::move(root)) {}

    const files::FileSystem& files() const override { return fs; }
    const game_data::LocaleTable& locale() const override { return locale_table; }
    game_data::Language language() const override { return game_data::Language::English; }
    const ui::TextRenderer& text() const override { return text_renderer; }
    std::span<const mission::LevelEntry> levels() const override { return kFakeLevels; }
    std::span<const std::string_view> training_levels() const override { return kFakeTraining; }
    std::unique_ptr<ui::ScreenHost> make_screens() override {
        auto s = std::make_unique<StackScreens>(fs);
        screens = s.get();
        ++made;
        return s;
    }
    uint32_t add_input(InputFn fn) override {
        inputs[next] = std::move(fn);
        return next++;
    }
    uint32_t add_draw(DrawFn fn) override {
        draws[next] = std::move(fn);
        return next++;
    }
    void remove(uint32_t handle) override {
        removed += static_cast<int>(inputs.erase(handle) + draws.erase(handle));
    }
    void settle_clock() override { ++settles; }
    void play_effect(int id) override { effects.push_back(id); }
    void play_music(int track) override { music.push_back(track); }
    void stop_music() override { ++stops; }
    void mission_selected(std::string_view level, bool training) override {
        selected.push_back({std::string(level), training});
    }

    files::FileSystem fs;
    game_data::LocaleTable locale_table;
    FakeText text_renderer;
    StackScreens* screens = nullptr;
    int made = 0;
    std::map<uint32_t, InputFn> inputs;
    std::map<uint32_t, DrawFn> draws;
    uint32_t next = 1;
    int removed = 0;
    int settles = 0;
    std::vector<int> effects;
    std::vector<int> music;
    int stops = 0;
    std::vector<std::pair<std::string, bool>> selected;
};

// Elter des Front Ends, zeichnet ChildEnded auf.
struct Ended {
    int64_t cls = -1;
    int64_t result = -1;
};
class ProbeTask final : public Task {
public:
    explicit ProbeTask(std::vector<Ended>& log) : log_(log) {}
    int64_t on_message(TaskKernel&, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::ChildEnded) log_.push_back({args.a, args.b});
        return 0;
    }

private:
    std::vector<Ended>& log_;
};
constexpr TaskClass kProbeClass = 0x7e;

// Zusammenbau: Kern, Wurzel-Attrappe, Front End, Eingabe je Takt.
struct Rig {
    explicit Rig(std::string root, bool with_data) : host(std::move(root)), data(with_data) {
        if (data) {
            // Wie die Engine: LocaleData der Sprache, dann die Ergänzung stta-re-locale.txt (Zeilen ab 1002, darunter
            // 0x406, 0x407, 0x433 des Front Ends).
            auto loc = game_data::load_locale(host.fs, game_data::Language::English);
            if (loc) host.locale_table = loc.take();
            if (auto overlay = host.fs.read_text(game_data::kLocaleOverlayFile))
                host.locale_table.apply_overlay(*overlay);
        } else {
            host.locale_table.set_line(fe::kLineWelcome, "Willkommen");
            host.locale_table.set_line(fe::kLineWelcomeBack, "Hallo %s");
            host.locale_table.set_line(fe::kLineTrainingTitle, "Kopf");
        }
        kernel.register_class(kProbeClass, [this]() { return std::make_unique<ProbeTask>(ended); }, "Probe");
        fe::register_front_end_class(kernel, host);
        probe = kernel.spawn(kProbeClass, TaskId{});
    }

    TaskId start(int64_t mode) {
        MsgArgs a;
        a.a = mode;
        front = kernel.spawn(game::kFrontEndClass, probe, a);
        kernel.flush();
        return front;
    }

    void tick() {
        const input::InputFrame f = sampler.end_tick(1.0 / 30.0);
        auto inputs = host.inputs;  // Kopie: Einhänger können sich beim Flush abmelden
        for (auto& [h, fn] : inputs) fn(f, 1.0f / 30.0f);
        kernel.flush();
    }
    void move(int x, int y) {
        mx = x;
        my = y;
        Event e;
        e.type = EventType::MouseMove;
        e.x = x;
        e.y = y;
        sampler.on_event(e);
    }
    void button(bool down) {
        Event e;
        e.type = down ? EventType::MouseDown : EventType::MouseUp;
        e.x = mx;
        e.y = my;
        e.button = platform::MouseLeft;
        sampler.on_event(e);
    }
    // Linksklick an (x, y): ein Takt Drücken, ein Takt Loslassen, ein Takt Ruhe (Schließen am Ende des Takts).
    void click_at(int x, int y) {
        move(x, y);
        button(true);
        tick();
        button(false);
        tick();
        tick();
    }
    void key(Key k) {
        Event e;
        e.type = EventType::KeyDown;
        e.key = k;
        sampler.on_event(e);
        tick();
        e.type = EventType::KeyUp;
        sampler.on_event(e);
        tick();
    }

    ui::Screen* top() const { return host.screens ? host.screens->top() : nullptr; }
    int top_kind() const { return top() ? top()->kind() : -1; }

    static ui::Widget* find(const ui::Widget& w, int id) {
        for (const auto& c : w.children()) {
            if (c->id == id && c->visible()) return c.get();
            if (ui::Widget* r = find(*c, id)) return r;
        }
        return nullptr;
    }
    ui::Widget* widget(int id) const {
        ui::Screen* t = top();
        return t ? find(t->ui().widgets(), id) : nullptr;
    }
    // Klick in die Mitte des Widgets mit der Kennung im obersten Bildschirm.
    bool click(int id) {
        ui::Widget* w = widget(id);
        if (!w) return false;
        const ui::RectF r = w->screen_rect();
        click_at(static_cast<int>((r.x0 + r.x1) / 2), static_cast<int>((r.y0 + r.y1) / 2));
        return true;
    }
    bool enabled(int id) const {
        ui::Widget* w = widget(id);
        return w && w->enabled;
    }

    FakeHost host;
    bool data;
    std::vector<Ended> ended;
    TaskKernel kernel;
    input::InputSampler sampler;
    TaskId probe;
    TaskId front;
    int mx = 0, my = 0;
};

// Spielordner: RESTTA_DATA oder ein Temp-Ordner mit der erfundenen Interface.b2d.
std::string game_root(const char* name, bool* with_data) {
    const std::string dir = test::data_dir();
    if (!dir.empty()) {
        files::FileSystem probe(dir);
        if (probe.exists(fe::kInterfaceB2d)) {
            *with_data = true;
            return dir;
        }
    }
    *with_data = false;
    const std::string tmp = test::temp_dir(name);
    files::FileSystem fs(tmp);
    fs.write_text(fe::kInterfaceB2d, kFakeInterface);
    return tmp;
}

// Nach dem Ende: Task weg, beide Einhänger abgemeldet, genau ein ChildEnded an den Elter.
void check_ended(const Rig& r, int64_t result) {
    CHECK(r.kernel.get(r.front) == nullptr);
    CHECK(r.host.inputs.empty());
    CHECK(r.host.draws.empty());
    CHECK_EQ(r.host.removed, 2);
    REQUIRE(r.ended.size() == 1);
    CHECK_EQ(r.ended[0].cls, static_cast<int64_t>(game::kFrontEndClass));
    CHECK_EQ(r.ended[0].result, result);
}

// Eingabefeld füllen: mit Lage anklicken und tippen (Taste je Takt), der Text muss dann genau typed sein; ohne Lage
// (Bild fehlt in der Datei) direkt setzen.
void fill(Rig& r, ui::EditBox* box, std::initializer_list<Key> keys, std::string_view typed) {
    REQUIRE(box != nullptr);
    if (box->rect.empty()) {
        box->set_text(typed);
        return;
    }
    const ui::RectF s = box->screen_rect();
    r.click_at(static_cast<int>((s.x0 + s.x1) / 2), static_cast<int>((s.y0 + s.y1) / 2));
    for (Key k : keys) r.key(k);
    CHECK_EQ(box->text(), std::string(typed));
}

std::string expected_level(std::string_view level) {
    const mission::LevelEntry* e = mission::level_by_name(kFakeLevels, level);
    return e ? std::string(e->name) : std::string(level);
}

// Zug als inplay.plt in einen Temp-Spielordner schreiben (nur ohne RESTTA_DATA; der Spielordner bleibt unberührt).
bool write_inplay(const std::string& root, std::string_view level) {
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = std::string(level);
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001");
    files::FileSystem fs(root);
    return fs.write_all(game_data::platoon_path(game_data::kSlotInPlay), bytes);
}

}  // namespace

TEST("ui: frontend Hauptmenü rechts unten, Musik 6, Weiterspielen nur mit inplay.plt") {
    bool data = false;
    Rig r(game_root("frontend_menu", &data), data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.top_kind() == fe::MainMenuScreen::kKind);
    CHECK_EQ(r.host.inputs.size(), size_t{1});
    CHECK_EQ(r.host.draws.size(), size_t{1});
    CHECK_EQ(r.host.settles, 1);
    REQUIRE(!r.host.music.empty());
    CHECK_EQ(r.host.music.back(), fe::kMusicMainMenu);
    auto* menu = static_cast<fe::MainMenuScreen*>(r.top());
    const ui::FrameRefs& b = menu->buttons();
    REQUIRE(static_cast<bool>(b));
    CHECK_EQ(b.root->rect.x0, 640.0f - b.width);
    CHECK_EQ(b.root->rect.y0, 480.0f - b.height);
    CHECK(r.enabled(fe::kNewGame));
    files::FileSystem fs(r.host.fs);
    CHECK_EQ(r.enabled(fe::kContinueGame), game_data::load_platoon(fs, game_data::kSlotInPlay).ok());
    if (data) {
        // docs/eingabe.md: Optionen 554,445 trifft GameOptions, Training 380,445 trifft Training.
        CHECK_EQ(menu->ui().hit_test(554, 445), static_cast<ui::Widget*>(b.button(fe::kGameOptions)));
        CHECK_EQ(menu->ui().hit_test(380, 445), static_cast<ui::Widget*>(b.button(fe::kTraining)));
    }
    // Begrüßung über Bild 1 von FederalNetwork.
    ui::RecordingCanvas canvas;
    for (auto& [h, fn] : r.host.draws) fn(canvas);
    const bool welcome_back = menu->can_continue();
    const std::string want = welcome_back ? fe::format_line(r.host.locale_table.line(fe::kLineWelcomeBack),
                                                            game_data::load_platoon(fs, game_data::kSlotInPlay)->lieutenant)
                                          : std::string(r.host.locale_table.line(fe::kLineWelcome));
    bool found = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) found = found || t.text == want;
    CHECK(found);
}

TEST("ui: frontend Training bis mission_selected(TR_1, true)") {
    bool data = false;
    Rig r(game_root("frontend_training", &data), data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.top_kind() == fe::TrainingSelectScreen::kKind);
    {
        // Vier Symbole, je auf ihren Platz beschnitten; Kopf, Überschrift und vier Beschriftungen als Text.
        auto* ts = static_cast<fe::TrainingSelectScreen*>(r.top());
        ui::RecordingCanvas canvas;
        r.host.text_renderer.drawn.clear();
        for (auto& [h, fn] : r.host.draws) fn(canvas);
        std::vector<ui::RectF> clips;
        for (const ui::DrawCall& c : canvas.calls())
            if (c.kind == ui::DrawCall::Kind::PushClip) clips.push_back(c.dst);
        REQUIRE(clips.size() == 4);
        for (int k = 0; k < 4; ++k) CHECK(clips[static_cast<size_t>(k)] == ts->icon_slot(k));
        CHECK_EQ(canvas.clip_depth(), 0);
        CHECK_EQ(canvas.unbalanced_pops(), 0);
        CHECK_EQ(ts->selection(), -1);
        const std::string_view head = r.host.locale_table.line(fe::kLineTrainingTitle);
        bool head_drawn = head.empty();
        for (const DrawnText& t : r.host.text_renderer.drawn) head_drawn = head_drawn || t.text == head;
        CHECK(head_drawn);
    }
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(!r.enabled(fe::kOverviewSave));  // Training: c4 aus
    CHECK(r.enabled(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    CHECK(!r.enabled(fe::kMissionBriefing));  // C1M1A: 6, 7, 8 aus
    CHECK(!r.enabled(fe::kUnitEquip));
    CHECK(r.host.selected.empty());
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string(kFakeTraining[0]));
    CHECK(r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Klickpunkte aus docs/eingabe.md bis mission_selected") {
    bool data = false;
    Rig r(game_root("frontend_points", &data), data);
    if (!data) SKIP("RESTTA_DATA fehlt");
    r.start(game::kFrontEndMainMenu);
    r.click_at(380, 445);  // Training
    REQUIRE(r.top_kind() == fe::TrainingSelectScreen::kKind);
    r.click_at(112, 318);  // Haken unter dem ersten Training (TR_1)
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    r.click_at(563, 458);  // Haken der Übersicht (c5)
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    r.click_at(156, 474);  // Haken der Einsatzbesprechung (LaunchTeam)
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M1A"));
    CHECK(r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend neuer Zug über die Kampagne bis mission_selected(c1m2, false)") {
    bool data = false;
    Rig r(game_root("frontend_newgame", &data), data);
    r.start(game::kFrontEndMainMenu);
    const int stops_before = r.host.stops;
    REQUIRE(r.click(fe::kNewGame));
    REQUIRE(r.top_kind() == fe::NewPlatoonScreen::kKind);
    CHECK_EQ(r.host.stops, stops_before);  // Ergebnis 1: Musik läuft weiter
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    CHECK(!r.enabled(fe::kNpOk));  // leere Namen
    fill(r, np->platoon_box(), {Key::A, Key::B}, "ab");
    fill(r, np->lieutenant_box(), {Key::C, Key::D}, "cd");
    r.tick();
    CHECK(r.enabled(fe::kNpOk));
    {
        ui::RecordingCanvas canvas;
        r.host.text_renderer.drawn.clear();
        for (auto& [h, fn] : r.host.draws) fn(canvas);
        bool a = false, c = false;
        for (const DrawnText& t : r.host.text_renderer.drawn) {
            a = a || t.text == "ab";
            c = c || t.text == "cd";
        }
        CHECK(a);
        CHECK(c);
    }
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(r.enabled(fe::kOverviewSave));  // kein Training
    CHECK_EQ(r.host.music.back(), fe::kMusicCampaignFirst);  // Kampagne 0
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(r.enabled(fe::kMissionBriefing));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageEquip));
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    // Drücken in 0x28: 0x38 und 0x34.
    const size_t n = r.host.effects.size();
    REQUIRE(r.click(fe::kLaunchTeam));
    bool press = false, click34 = false;
    for (size_t i = n; i < r.host.effects.size(); ++i) {
        press = press || r.host.effects[i] == fe::kEffectPress;
        click34 = click34 || r.host.effects[i] == fe::kEffectCampaignPress;
    }
    CHECK(press);
    CHECK(click34);
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M2"));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Weiterspielen mit inplay.plt bis mission_selected") {
    bool data = false;
    std::string root = game_root("frontend_continue", &data);
    if (!data) REQUIRE(write_inplay(root, "C1M3"));
    Rig r(root, data);
    files::FileSystem fs(root);
    auto inplay = game_data::load_platoon(fs, game_data::kSlotInPlay);
    if (!inplay) SKIP("platoons/inplay.plt fehlt im Spielordner");
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.enabled(fe::kContinueGame));
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, expected_level(inplay->current_level));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend ExitGame endet mit kFrontEndQuit") {
    bool data = false;
    Rig r(game_root("frontend_exit", &data), data);
    r.start(game::kFrontEndMainMenu);
    const int stops_before = r.host.stops;
    REQUIRE(r.click(fe::kExitGame));
    CHECK(r.host.selected.empty());
    CHECK(r.host.stops > stops_before);  // Ergebnis 4: Musik aus
    check_ended(r, game::kFrontEndQuit);
}

TEST("ui: frontend Abbrechen führt zurück") {
    bool data = false;
    Rig r(game_root("frontend_cancel", &data), data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTrainingCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kNewGame));
    REQUIRE(r.click(fe::kNpCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kGameOptions));
    REQUIRE(r.top_kind() == fe::OptionsScreen::kKind);
    REQUIRE(r.click(fe::kOptionsCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
    CHECK(r.widget(fe::kSaveOk) == nullptr);  // Laden: Speicherknöpfe versteckt
    REQUIRE(r.click(fe::kLoadCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    // Übersicht zurück: im Training zur Trainingsauswahl, Kampagne verlassen zur Übersicht.
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining1 + 1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    REQUIRE(r.click(fe::kExitCampaign));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewBack));
    CHECK_EQ(r.top_kind(), fe::TrainingSelectScreen::kKind);
    REQUIRE(r.click(fe::kTrainingCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    CHECK(r.ended.empty());
    CHECK(r.host.selected.empty());
    // Esc schließt im Front End nichts (keiner der Handler liest Tasten).
    r.key(Key::Escape);
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
}

TEST("ui: frontend Modi 3, 4, 1 und unbekannt") {
    bool data = false;
    std::string root = game_root("frontend_modes", &data);
    {
        Rig r(root, data);
        r.start(game::kFrontEndTraining);
        CHECK_EQ(r.top_kind(), fe::TrainingSelectScreen::kKind);
    }
    {
        Rig r(root, data);
        r.start(game::kFrontEndMovies);
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    }
    {
        Rig r(root, data);
        r.start(2);
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    }
    if (!data) {
        Rig r(root, data);
        r.start(game::kFrontEndCampaign);  // ohne inplay.plt: Hauptmenü
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
        REQUIRE(write_inplay(root, "C1M2"));
    }
    files::FileSystem fs(root);
    if (!game_data::load_platoon(fs, game_data::kSlotInPlay)) return;
    Rig r(root, data);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageDebriefing));
    CHECK(!camp->panel().root->visible());
    CHECK(camp->debrief_panel().root->visible());
    REQUIRE(r.click(fe::kExitDebrief));
    CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);
}

TEST("ui: frontend endgame startet den Einsatz direkt aus der Übersicht") {
    bool data = false;
    std::string root = test::temp_dir("frontend_endgame");
    {
        files::FileSystem fs(root);
        fs.write_text(fe::kInterfaceB2d, kFakeInterface);
    }
    REQUIRE(write_inplay(root, "endgame"));
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK_EQ(r.host.music.back(), fe::kMusicCampaignFirst + 2);  // ENDGAME: Kampagne 2
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("ENDGAME"));
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Töne bei Zeiger und Drücken") {
    bool data = false;
    Rig r(game_root("frontend_sound", &data), data);
    r.start(game::kFrontEndMainMenu);
    ui::Widget* w = r.widget(fe::kTraining);
    REQUIRE(w != nullptr);
    const ui::RectF s = w->screen_rect();
    r.move(static_cast<int>(s.x0) + 2, static_cast<int>(s.y0) + 2);
    r.tick();
    REQUIRE(!r.host.effects.empty());
    CHECK_EQ(r.host.effects.back(), fe::kEffectHover);
    r.button(true);
    r.tick();
    CHECK_EQ(r.host.effects.back(), fe::kEffectPress);
}

// ORIGINAL: 0x528870 schaltet Briefing, Platoon Setup und Ausrüstung nur für c1m3, c1m1a, c1m1b, c1m1d aus; c1m1c
// fehlt in der Liste (0x58b2d8, 0x58b800, 0x58b7f8, 0x58b7f0).
TEST("ui: frontend gesperrte Level der Kampagnenleiste") {
    CHECK(fe::CampaignScreen::restricted_level("c1m1a"));
    CHECK(fe::CampaignScreen::restricted_level("C1M1B"));
    CHECK(fe::CampaignScreen::restricted_level("c1m1d"));
    CHECK(fe::CampaignScreen::restricted_level("C1M3"));
    CHECK(!fe::CampaignScreen::restricted_level("C1M1C"));
    CHECK(!fe::CampaignScreen::restricted_level("C1M2"));
    CHECK(!fe::CampaignScreen::restricted_level(""));
}

TEST("ui: frontend format_line ersetzt das erste %s") {
    CHECK_EQ(fe::format_line("Hallo Leutnant %s!", "Rico"), std::string("Hallo Leutnant Rico!"));
    CHECK_EQ(fe::format_line("100%% %s %s", "a"), std::string("100% a %s"));
    CHECK_EQ(fe::format_line("ohne", "x"), std::string("ohne"));
}

TEST("ui: frontend ohne Bildschirmverwaltung endet sofort") {
    // make_screens liefert nullptr: Fehler im Log, Ende mit kFrontEndQuit statt eines toten Front Ends.
    class NoScreens final : public fe::FrontEndHost {
    public:
        files::FileSystem fs;
        game_data::LocaleTable loc;
        FakeText text_renderer;
        std::vector<std::pair<std::string, bool>> selected;
        int added = 0;
        const files::FileSystem& files() const override { return fs; }
        const game_data::LocaleTable& locale() const override { return loc; }
        game_data::Language language() const override { return game_data::Language::English; }
        const ui::TextRenderer& text() const override { return text_renderer; }
        std::span<const mission::LevelEntry> levels() const override { return kFakeLevels; }
        std::span<const std::string_view> training_levels() const override { return kFakeTraining; }
        std::unique_ptr<ui::ScreenHost> make_screens() override { return nullptr; }
        uint32_t add_input(InputFn) override { return static_cast<uint32_t>(++added); }
        uint32_t add_draw(DrawFn) override { return static_cast<uint32_t>(++added); }
        void remove(uint32_t) override {}
        void mission_selected(std::string_view l, bool t) override { selected.push_back({std::string(l), t}); }
    };
    NoScreens host;
    std::vector<Ended> ended;
    TaskKernel kernel;
    kernel.register_class(kProbeClass, [&ended]() { return std::make_unique<ProbeTask>(ended); }, "Probe");
    fe::register_front_end_class(kernel, host);
    const TaskId probe = kernel.spawn(kProbeClass, TaskId{});
    kernel.spawn(game::kFrontEndClass, probe);
    kernel.flush();
    REQUIRE(ended.size() == 1);
    CHECK_EQ(ended[0].result, game::kFrontEndQuit);
    CHECK_EQ(host.added, 0);
}
