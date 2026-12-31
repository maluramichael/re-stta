// Tests des Filmbildschirms 0x32 (ui/movie_screen.h, Rümpfe Paket w7-film) ohne Spieldateien: Attrappen von
// MovieOutput und ScreenHost. Belege für Abbruch und Ende: entry_32_message_52d1a0 0x52d1a0 (Kommentar im Header).
#include "test.h"

#include "core/log.h"
#include "input/input_frame.h"
#include "ui/movie_screen.h"

#include <memory>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::ui;

namespace {

class FakeOutput final : public MovieOutput {
public:
    bool start_result = true;
    int ticks_until_end = 3;  // so viele tick liefern true
    int starts = 0, ticks = 0, stops = 0;
    mutable int draws = 0;
    std::string path;
    bool running = false;

    bool start(std::string_view p) override {
        ++starts;
        path = std::string(p);
        running = start_result;
        return start_result;
    }
    bool tick(double) override {
        ++ticks;
        if (!running) return false;
        if (ticks_until_end-- > 0) return true;
        running = false;
        return false;
    }
    void draw(Canvas& canvas) const override {
        ++draws;
        canvas.quad(kNoTexture, RectF::xywh(0, 0, 640, 480), RectF::xywh(0, 0, 1, 1), 0xff000000u);
    }
    void stop() override {
        ++stops;
        running = false;
    }
    bool playing() const override { return running; }
};

// Attrappe der Bildschirmverwaltung: close schließt sofort (ohne Blende) und meldet das Ergebnis.
class FakeHost final : public ScreenHost {
public:
    std::unique_ptr<Screen> root;
    std::vector<int64_t> closed;
    game::FadeState fade_state{};

    Screen& open(Screen& parent, std::unique_ptr<Screen> child) override {
        (void)parent;
        return set_root(std::move(child));
    }
    void close(Screen& screen, int64_t result) override {
        if (!root || root.get() != &screen) return;
        closed.push_back(result);
        screen.on_close();
        screen.attach(nullptr, nullptr);
    }
    FrameRefs build_frame(Widget&, const FrameSpec&) override { return {}; }
    uint32_t ticks() const override { return 0; }
    Screen& set_root(std::unique_ptr<Screen> s) override {
        root = std::move(s);
        root->attach(this, nullptr);
        root->on_open();
        return *root;
    }
    void update(const input::InputFrame& in, double tick_seconds) override {
        if (root) root->tick(in, tick_seconds);
    }
    void draw(Canvas& canvas) const override {
        if (root) root->draw(canvas);
    }
    Screen* top() const override { return root.get(); }
    bool empty() const override { return !root; }
    const game::FadeState& fade() const override { return fade_state; }
};

input::InputFrame frame_with(const std::vector<platform::Event>& events) {
    input::InputSampler s;
    for (const platform::Event& e : events) s.on_event(e);
    return s.end_tick(1.0 / 30.0);
}

input::InputFrame key_press(input::Key k) {
    platform::Event down;
    down.type = platform::EventType::KeyDown;
    down.key = k;
    return frame_with({down});
}

// Mitgeschriebene Logzeilen; lebt bis zum Programmende, weil die Senke nach einem Abbruch eingehängt bleiben kann.
std::vector<std::string>& captured_log() {
    static std::vector<std::string> lines;
    return lines;
}

void capture(log::Level, const char* text, void*) {
    captured_log().emplace_back(text);
}

bool logged(const std::string& needle) {
    for (const std::string& l : captured_log())
        if (l.find(needle) != std::string::npos) return true;
    return false;
}

constexpr float kTick = 1.0f / 30.0f;

}  // namespace

TEST("ui: Filmbildschirm spielt bis zum Ende und schließt mit seiner Nummer") {
    FakeOutput out;
    out.ticks_until_end = 3;
    FakeHost host;
    Screen& s = host.set_root(std::make_unique<MovieScreen>(&out, 1));
    auto& m = static_cast<MovieScreen&>(s);
    CHECK_EQ(out.starts, 1);
    CHECK_EQ(out.path, std::string("FMV/Bluetongue Logo.avi"));
    CHECK(m.playing());
    const input::InputFrame none = frame_with({});
    for (int i = 0; i < 3; ++i) host.update(none, kTick);
    CHECK(host.closed.empty());
    RecordingCanvas canvas;
    host.draw(canvas);
    CHECK_EQ(out.draws, 1);
    host.update(none, kTick);  // tick liefert false: Ende
    REQUIRE(host.closed.size() == 1u);
    CHECK_EQ(host.closed[0], int64_t{1});  // Ergebnis = Nummer des Films (Art 5 Fall 6 legt 2 an)
    CHECK_EQ(out.stops, 1);                // on_close gibt den Film frei (letztes Bild)
    CHECK(!m.playing());
    host.update(none, kTick);
    CHECK_EQ(host.closed.size(), 1u);
}

TEST("report_movies: every listed film starts, and an unreadable film is skipped") {
    const auto films = video::intro_movies();
    REQUIRE(!films.empty());
    for (size_t i = 0; i < films.size(); ++i) {
        FakeOutput out;
        FakeHost host;
        Screen& screen = host.set_root(std::make_unique<MovieScreen>(&out, static_cast<int>(i)));
        CHECK(static_cast<MovieScreen&>(screen).playing());
        CHECK_EQ(out.path, std::string(films[i]));
        host.update(frame_with({}), kTick);
        CHECK_EQ(out.ticks, 1);
    }
    FakeOutput failed;
    failed.start_result = false;
    FakeHost host;
    host.set_root(std::make_unique<MovieScreen>(&failed, 0));
    host.update(frame_with({}), kTick);
    REQUIRE(host.closed.size() == 1u);
    CHECK_EQ(host.closed[0], int64_t{0});
    CHECK_EQ(failed.ticks, 0);
}

TEST("ui: Filmbildschirm bricht mit Escape und Leertaste ab") {
    for (const input::Key k : {input::Key::Escape, input::Key::Space}) {
        FakeOutput out;
        out.ticks_until_end = 100;
        FakeHost host;
        Screen& s = host.set_root(std::make_unique<MovieScreen>(&out, 0));
        host.update(frame_with({}), kTick);
        CHECK(host.closed.empty());
        host.update(key_press(k), kTick);
        REQUIRE(host.closed.size() == 1u);
        CHECK_EQ(host.closed[0], int64_t{0});  // wie das Ende: nur dieser Film, das Front End legt den nächsten an
        CHECK_EQ(out.stops, 1);                // sofort aus, on_close ruft nicht noch einmal
        CHECK(!out.running);
        CHECK(!static_cast<MovieScreen&>(s).playing());
    }
}

TEST("ui: Filmbildschirm: andere Tasten brechen nicht ab, ein Klick schon (ABWEICHUNG)") {
    FakeOutput out;
    out.ticks_until_end = 100;
    FakeHost host;
    host.set_root(std::make_unique<MovieScreen>(&out, 2));
    platform::Event down;
    down.type = platform::EventType::MouseDown;
    down.button = platform::MouseLeft;
    down.x = 320;
    down.y = 240;
    platform::Event up = down;
    up.type = platform::EventType::MouseUp;
    host.update(key_press(input::Key::Enter), kTick);
    host.update(key_press(input::Key::A), kTick);
    CHECK(host.closed.empty());
    CHECK_EQ(out.stops, 0);
    CHECK_EQ(out.ticks, 2);
    host.update(frame_with({down, up}), kTick);
    CHECK_EQ(host.closed.size(), 1u);
    CHECK_EQ(out.stops, 1);
}

TEST("ui: Filmbildschirm überspringt ohne Ausgabe oder bei Fehlstart") {
    captured_log().clear();
    const log::Level level = log::level();
    log::set_level(log::Level::Info);  // "Video übersprungen" ist eine Info-Zeile, die Tests laufen mit Warn
    log::set_sink(&capture, nullptr);
    {
        FakeHost host;
        Screen& s = host.set_root(std::make_unique<MovieScreen>(nullptr, 0));
        CHECK(!static_cast<MovieScreen&>(s).playing());
        RecordingCanvas canvas;
        host.draw(canvas);
        REQUIRE(canvas.quads().size() == 1u);
        CHECK_EQ(canvas.quads()[0].colour, 0xff000000u);
        host.update(frame_with({}), kTick);
        REQUIRE(host.closed.size() == 1u);
        CHECK_EQ(host.closed[0], int64_t{0});
    }
    CHECK(logged("Video übersprungen: FMV/Hasbro Logo.avi"));
    {
        FakeOutput out;
        out.start_result = false;
        FakeHost host;
        host.set_root(std::make_unique<MovieScreen>(&out, 2));
        host.update(frame_with({}), kTick);
        REQUIRE(host.closed.size() == 1u);
        CHECK_EQ(host.closed[0], int64_t{2});
        CHECK_EQ(out.stops, 0);  // nie gestartet, nichts zu stoppen
        CHECK_EQ(out.ticks, 0);
    }
    CHECK(logged("Video übersprungen: FMV/Starship Troopers.avi"));
    {
        FakeHost host;
        host.set_root(std::make_unique<MovieScreen>(nullptr, 3));  // hinter der Tabelle
        host.update(frame_with({}), kTick);
        REQUIRE(host.closed.size() == 1u);
        CHECK_EQ(host.closed[0], int64_t{3});
    }
    CHECK(logged("kein Film mit Nummer 3"));
    log::set_sink(nullptr, nullptr);
    log::set_level(level);
}
