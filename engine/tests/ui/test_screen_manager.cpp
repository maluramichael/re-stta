// Tests für ui/screen_manager.h: Lebenslauf nach dem Vertrag in ui/screen.h (open, close mit Ergebnis an den Elter
// genau einmal nach der Ausblende, Schließen erst am Tick-Ende, Kinder schließen mit, set_root ohne Meldung), Eingabe
// nur an den obersten Bildschirm, Blende in Ticks wie game::fade_step, Zeichnen der Blende, Lautstärke.
#include "../test.h"

#include "core/files.h"
#include "game/fade.h"
#include "input/input_frame.h"
#include "ui/button.h"
#include "ui/screen_manager.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

using namespace restta;
using restta::platform::Event;
using restta::platform::EventType;

namespace {

constexpr float kTick = 1.0f / 30.0f;
constexpr ui::TextureId kFadeTex = 77;

// Ereignisprotokoll aller Bildschirme eines Tests (lebt länger als die Verwaltung).
struct Journal {
    std::vector<std::string> lines;
    bool has(const std::string& s) const {
        for (const std::string& l : lines)
            if (l == s) return true;
        return false;
    }
    int count(const std::string& s) const {
        int n = 0;
        for (const std::string& l : lines) n += l == s ? 1 : 0;
        return n;
    }
    int index(const std::string& s) const {
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i] == s) return static_cast<int>(i);
        return -1;
    }
};

class Probe : public ui::Screen {
public:
    Probe(int kind, Journal& j, std::string name) : Screen(kind), j_(j), name_(std::move(name)) {}
    ~Probe() override { j_.lines.push_back(name_ + ":tot"); }

    void on_open() override {
        j_.lines.push_back(name_ + ":open");
        if (with_button) ui().emplace<ui::Button>(ui::RectF::xywh(100, 100, 40, 40), 7);
    }
    void on_close() override { j_.lines.push_back(name_ + ":close"); }
    void on_child_closed(int child_kind, int64_t result) override {
        j_.lines.push_back(name_ + ":kind " + std::to_string(child_kind) + " ergebnis " + std::to_string(result));
    }
    void on_widget(const ui::WidgetEvent& e) override {
        if (e.type == ui::UiEvent::Click) clicks.push_back(e.widget->id);
    }
    void tick(const input::InputFrame& in, float tick_seconds) override {
        ++ticks;
        if (in.mouse().pressed != 0) ++presses_seen;
        CHECK_EQ(tick_seconds, kTick);
        if (on_tick) on_tick(*this);
    }

    bool with_button = false;
    int ticks = 0;
    int presses_seen = 0;
    std::vector<int> clicks;
    std::function<void(Probe&)> on_tick;

private:
    Journal& j_;
    std::string name_;
};

struct Feed {
    input::InputSampler sampler;
    int x = 0, y = 0;
    void move(int nx, int ny) {
        x = nx;
        y = ny;
        Event e;
        e.type = EventType::MouseMove;
        e.x = nx;
        e.y = ny;
        sampler.on_event(e);
    }
    void left(bool down) {
        Event e;
        e.type = down ? EventType::MouseDown : EventType::MouseUp;
        e.x = x;
        e.y = y;
        e.button = platform::MouseLeft;
        sampler.on_event(e);
    }
    input::InputFrame frame() { return sampler.end_tick(kTick); }
};

ui::TextureLookup fade_lookup() {
    return
        [](std::string_view path) -> ui::TextureId { return path == game::kFadeImagePath ? kFadeTex : ui::kNoTexture; };
}

void run(ui::ScreenManager& m, int n) {
    const input::InputFrame none;
    for (int i = 0; i < n; ++i) m.update(none, kTick);
}

// Ticks, bis eine Blende von start nach target mit fade_step ihr Ziel feststellt (Reached), gezählt mit dem Tick der
// Feststellung.
int reference_ticks(float start, float target, float seconds) {
    game::FadeState s;
    s.value = start;
    game::fade_begin(s, target, seconds);
    for (int n = 1; n < 1000; ++n)
        if (game::fade_step(s, kTick) == game::FadeStep::Reached) return n;
    return -1;
}

// Wurzel öffnen und ihre Einblende abwarten.
Probe& open_root(ui::ScreenManager& m, Journal& j, const char* name = "R", int kind = 0x22) {
    auto& r = static_cast<Probe&>(m.set_root(std::make_unique<Probe>(kind, j, name)));
    run(m, reference_ticks(0.0f, 1.0f, ui::ScreenManager::kDefaultFadeSeconds));
    CHECK_EQ(m.fade().request.mode, 0);
    return r;
}

}  // namespace

TEST("ui: ScreenManager Blende in Ticks wie fade_step") {
    // 0.4 s bei 30 Hz: 13 Schritte zu 1/12, das Ziel wird im 14. Tick festgestellt (float wie im Original).
    CHECK_EQ(reference_ticks(0.0f, 1.0f, 0.4f), 14);
    CHECK_EQ(reference_ticks(1.0f, 0.0f, 0.4f), 14);

    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    CHECK_EQ(m.fade_seconds(), 0.4f);
    m.set_root(std::make_unique<Probe>(0x22, j, "R"));
    // Einblende aus dem Schwarzen: Modus 1, Ziel 1.0, x = 0 (0x404210(self, 0, 0, 1.0f, 0.4f)).
    CHECK_EQ(m.fade().request.mode, 1);
    CHECK_EQ(m.fade().target, 1.0f);
    CHECK_EQ(m.fade().duration, 0.4f);
    CHECK_EQ(m.fade().request.x, 0);
    CHECK_EQ(m.fade().value, 0.0f);

    game::FadeState ref;
    game::fade_begin(ref, 1.0f, 0.4f);
    for (int t = 1; t <= 14; ++t) {
        const game::FadeStep step = game::fade_step(ref, kTick);
        run(m, 1);
        CHECK_EQ(m.fade().value, ref.value);
        CHECK_EQ(m.fade().request.mode, ref.request.mode);
        CHECK_EQ(step == game::FadeStep::Reached, t == 14);
    }
    CHECK_EQ(m.fade().request.mode, 0);
    CHECK_EQ(m.ticks(), 14u);
}

TEST("ui: ScreenManager open und close mit Ergebnis an den Elter genau einmal nach der Ausblende") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    CHECK(j.has("R:open"));
    CHECK(r.host() == &m);
    CHECK(r.parent() == nullptr);

    Probe& c = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x31, j, "C")));
    CHECK(j.has("C:open"));
    CHECK(c.parent() == &r);
    CHECK(c.host() == &m);
    CHECK(m.top() == &c);
    CHECK_EQ(m.size(), 2u);
    run(m, 1);  // Einblende ab 1.0: Ziel sofort festgestellt
    CHECK_EQ(m.fade().request.mode, 0);

    c.close(42);
    // Ausblende 0x404210(self, 1, kennung, 0.0f, 0.4f).
    CHECK_EQ(m.fade().request.mode, 1);
    CHECK_EQ(m.fade().target, 0.0f);
    CHECK_EQ(m.fade().request.x, 1);
    CHECK_EQ(m.fade().request.y, 42);
    CHECK(m.closing(c));
    CHECK(!m.closing(r));

    const int n = reference_ticks(1.0f, 0.0f, 0.4f);
    CHECK_EQ(n, 14);
    run(m, n - 1);
    CHECK(!j.has("C:close"));
    CHECK_EQ(m.size(), 2u);
    CHECK_EQ(m.fade().value, 0.0f);
    run(m, 1);
    CHECK(j.has("C:close"));
    CHECK(j.has("C:tot"));
    CHECK_EQ(j.count("R:kind 49 ergebnis 42"), 1);
    CHECK(j.index("C:close") < j.index("C:tot"));
    CHECK(j.index("C:tot") < j.index("R:kind 49 ergebnis 42"));
    CHECK_EQ(m.size(), 1u);
    CHECK(m.top() == &r);
    run(m, 30);
    CHECK_EQ(j.count("R:kind 49 ergebnis 42"), 1);
}

TEST("ui: ScreenManager zweites close ohne Wirkung") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    Probe& c = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x31, j, "C")));
    c.close(1);
    run(m, 3);
    c.close(2);
    m.close(c, 3);
    run(m, 30);
    CHECK_EQ(j.count("R:kind 49 ergebnis 1"), 1);
    CHECK(!j.has("R:kind 49 ergebnis 2"));
    CHECK(!j.has("R:kind 49 ergebnis 3"));
    CHECK_EQ(j.count("C:close"), 1);
}

TEST("ui: ScreenManager open während einer Ausblende verliert die Schließung nicht") {
    // ABWEICHUNG (Kopf von update): Im Original ginge FadeDone an den neuen Bildschirm, C bliebe offen.
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    Probe& c = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x31, j, "C")));
    run(m, 1);
    c.close(7);
    run(m, 3);
    const float v = m.fade().value;
    CHECK(v > 0.0f);
    CHECK(v < 1.0f);
    Probe& d = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x36, j, "D")));
    CHECK_EQ(m.fade().target, 1.0f);  // die Einblende hat die Ausblende ersetzt
    const int n = reference_ticks(v, 1.0f, 0.4f);
    REQUIRE(n > 1);
    run(m, n - 1);
    CHECK(!j.has("C:close"));
    CHECK(m.closing(c));
    run(m, 1);  // Ziel der Einblende erreicht: C ist fällig
    CHECK(j.has("C:close"));
    CHECK_EQ(j.count("R:kind 49 ergebnis 7"), 1);
    CHECK(!j.has("D:close"));
    CHECK_EQ(m.size(), 2u);
    CHECK(m.top() == &d);
    run(m, 30);
    CHECK_EQ(j.count("R:kind 49 ergebnis 7"), 1);
    CHECK(!j.has("D:close"));
}

TEST("ui: ScreenManager close während update wirkt erst am Tick-Ende") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup(), 0.0f);  // Dauer 0: Ausblende in einem Tick, Ziel im nächsten
    auto& r = static_cast<Probe&>(m.set_root(std::make_unique<Probe>(0x22, j, "R")));
    run(m, 2);
    Probe& c = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x31, j, "C")));
    run(m, 1);

    std::vector<size_t> sizes_in_root_tick;
    r.on_tick = [&](Probe&) { sizes_in_root_tick.push_back(m.size()); };
    bool closed_in_tick = false;
    c.on_tick = [&](Probe& self) {
        if (closed_in_tick) return;
        closed_in_tick = true;
        self.close(5);
        // Noch nichts geschehen: kein on_close, Bildschirm noch offen und oben.
        CHECK(!j.has("C:close"));
        CHECK(m.top() == &self);
        CHECK(m.closing(self));
    };
    run(m, 1);  // close im Tick, Blende auf 0 (Moved)
    CHECK(closed_in_tick);
    CHECK(!j.has("C:close"));
    CHECK_EQ(m.size(), 2u);
    run(m, 1);  // Ziel festgestellt: am Ende dieses Ticks geschlossen
    CHECK(j.has("C:close"));
    CHECK_EQ(j.count("R:kind 49 ergebnis 5"), 1);
    // Im Tick der Schließung sah die Wurzel (unten, tickt vor der Blende) den Bildschirm noch.
    REQUIRE(sizes_in_root_tick.size() == 2u);
    CHECK_EQ(sizes_in_root_tick[0], 2u);
    CHECK_EQ(sizes_in_root_tick[1], 2u);
    CHECK_EQ(m.size(), 1u);
}

TEST("ui: ScreenManager offene Kinder schließen mit") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    Probe& a = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x28, j, "A")));
    Probe& b = static_cast<Probe&>(*a.open(std::make_unique<Probe>(0x29, j, "B")));
    a.open(std::make_unique<Probe>(0x2a, j, "B2"));
    b.open(std::make_unique<Probe>(0x2b, j, "D"));
    run(m, 1);
    CHECK_EQ(m.size(), 5u);

    m.close(a, 9);
    CHECK(m.closing(b));  // Vorfahr schließt
    CHECK(!m.closing(r));
    run(m, 20);
    CHECK_EQ(m.size(), 1u);
    CHECK(m.top() == &r);
    // Kinder zuerst, das oberste zuerst, jedes mit seinem Teilbaum.
    const int ib2 = j.index("B2:close"), id = j.index("D:close"), ib = j.index("B:close"), ia = j.index("A:close");
    REQUIRE(ib2 >= 0);
    REQUIRE(id >= 0);
    REQUIRE(ib >= 0);
    REQUIRE(ia >= 0);
    CHECK(ib2 < id);
    CHECK(id < ib);
    CHECK(ib < ia);
    // Nur der Elter von a erfährt es, genau einmal; die mitgeschlossenen Kinder melden sich nicht.
    CHECK_EQ(j.count("R:kind 40 ergebnis 9"), 1);
    int child_lines = 0;
    for (const std::string& l : j.lines) child_lines += l.find(":kind ") != std::string::npos ? 1 : 0;
    CHECK_EQ(child_lines, 1);
    for (const char* n : {"A:tot", "B:tot", "B2:tot", "D:tot"}) CHECK(j.has(n));
}

TEST("ui: ScreenManager nur der oberste Bildschirm bekommt Eingabe") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    auto parent = std::make_unique<Probe>(0x23, j, "P");
    parent->with_button = true;
    Probe& p = static_cast<Probe&>(m.set_root(std::move(parent)));
    run(m, 14);

    // Gegenprobe: ohne Kind löst der Klick den Knopf aus (Drücken und Loslassen in getrennten Ticks).
    Feed f;
    f.move(110, 110);
    m.update(f.frame(), kTick);
    f.left(true);
    m.update(f.frame(), kTick);
    CHECK_EQ(p.presses_seen, 1);
    f.left(false);
    m.update(f.frame(), kTick);
    REQUIRE(p.clicks.size() == 1u);
    CHECK_EQ(p.clicks[0], 7);

    // Mit Kind darüber: derselbe Klick erreicht nur das Kind.
    Probe& c = static_cast<Probe&>(*p.open(std::make_unique<Probe>(0x36, j, "C")));
    m.update(f.frame(), kTick);
    f.left(true);
    m.update(f.frame(), kTick);
    f.left(false);
    m.update(f.frame(), kTick);
    CHECK_EQ(p.clicks.size(), 1u);
    CHECK_EQ(p.presses_seen, 1);
    CHECK_EQ(c.presses_seen, 1);
    CHECK_EQ(c.ticks, 3);

    // Ein Kind, das schließt, bekommt keine Eingabe mehr (ABWEICHUNG im Kopf von update).
    c.close(0);
    f.left(true);
    m.update(f.frame(), kTick);
    f.left(false);
    m.update(f.frame(), kTick);
    CHECK_EQ(c.presses_seen, 1);
    CHECK_EQ(p.clicks.size(), 1u);
    run(m, 20);
    CHECK(m.top() == &p);
    // Wieder oben: der Knopf des Elters wirkt wieder.
    f.left(true);
    m.update(f.frame(), kTick);
    f.left(false);
    m.update(f.frame(), kTick);
    CHECK_EQ(p.clicks.size(), 2u);
}

TEST("ui: ScreenManager neuer Bildschirm tickt ab dem nächsten Tick") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    Probe* child = nullptr;
    r.on_tick = [&](Probe& self) {
        if (!child) child = static_cast<Probe*>(self.open(std::make_unique<Probe>(0x31, j, "C")));
    };
    run(m, 1);
    REQUIRE(child);
    CHECK_EQ(child->ticks, 0);
    r.on_tick = nullptr;
    run(m, 1);
    CHECK_EQ(child->ticks, 1);
}

TEST("ui: ScreenManager set_root ersetzt ohne Meldung") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    Probe& c = static_cast<Probe&>(*r.open(std::make_unique<Probe>(0x31, j, "C")));
    c.close(3);  // eine offene Schließung verfällt mit
    run(m, 2);
    const size_t before = j.lines.size();
    Probe& n = static_cast<Probe&>(m.set_root(std::make_unique<Probe>(0x22, j, "N")));
    CHECK(j.has("R:tot"));
    CHECK(j.has("C:tot"));
    CHECK(!j.has("R:close"));
    CHECK(!j.has("C:close"));
    for (size_t i = before; i < j.lines.size(); ++i) CHECK(j.lines[i].find(":kind ") == std::string::npos);
    CHECK(j.index("C:tot") < j.index("N:open"));
    CHECK(j.index("R:tot") < j.index("N:open"));
    CHECK_EQ(m.size(), 1u);
    CHECK(m.top() == &n);
    CHECK_EQ(m.fade().target, 1.0f);  // Einblende
    run(m, 30);
    CHECK(!j.has("N:close"));
    CHECK_EQ(m.size(), 1u);
}

TEST("ui: ScreenManager set_root aus einem Rückruf") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    Probe& r = open_root(m, j);
    r.on_tick = [&](Probe&) { m.set_root(std::make_unique<Probe>(0x22, j, "N")); };
    run(m, 1);
    CHECK(j.has("R:tot"));
    CHECK(j.has("N:open"));
    CHECK_EQ(m.size(), 1u);
}

TEST("ui: ScreenManager Wurzel schließen, leer zeichnen und ticken") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    CHECK(m.empty());
    CHECK(m.top() == nullptr);
    run(m, 3);
    ui::RecordingCanvas c0;
    m.draw(c0);
    CHECK(c0.calls().empty());

    Probe& r = open_root(m, j);
    r.close(4);
    run(m, 14);
    CHECK(j.has("R:close"));
    CHECK(m.empty());
    CHECK(m.top() == nullptr);
    run(m, 2);
    ui::RecordingCanvas c1;
    m.draw(c1);
    CHECK(c1.quads().empty());  // Blende angehalten (Modus 0)
}

TEST("ui: ScreenManager zeichnet Bildschirme, dann die Blende") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    auto root = std::make_unique<Probe>(0x23, j, "R");
    root->with_button = true;
    m.set_root(std::move(root));
    // Ein Knopf ohne Bild zeichnet nichts; nur die Blende, voll schwarz (Wert 0).
    ui::RecordingCanvas c;
    m.draw(c);
    auto q = c.quads();
    REQUIRE(q.size() == 1u);
    CHECK_EQ(q[0].texture, kFadeTex);
    CHECK(q[0].dst == ui::RectF::xywh(0, 0, 640, 480));
    CHECK(q[0].uv == (ui::RectF{0, 0, 1, 1}));
    CHECK_EQ(q[0].colour, 0xffffffffu);
    run(m, 6);
    ui::RecordingCanvas c2;
    m.draw(c2);
    q = c2.quads();
    REQUIRE(q.size() == 1u);
    CHECK_EQ(q[0].colour, (static_cast<uint32_t>(game::fade_overlay_alpha(m.fade())) << 24) | 0xffffffu);
    CHECK(game::fade_overlay_alpha(m.fade()) > 0);
    CHECK(game::fade_overlay_alpha(m.fade()) < 255);
    run(m, 8);
    ui::RecordingCanvas c3;
    m.draw(c3);
    CHECK(c3.quads().empty());

    // Ohne fadeblank.ppm schwarz statt weiß.
    Journal j2;
    ui::ScreenManager m2(fs, ui::TextureLookup{});
    m2.set_fade_rect(ui::RectF::xywh(0, 0, 800, 600));
    m2.set_root(std::make_unique<Probe>(0x22, j2, "X"));
    ui::RecordingCanvas c4;
    m2.draw(c4);
    REQUIRE(c4.quads().size() == 1u);
    CHECK_EQ(c4.quads()[0].texture, ui::kNoTexture);
    CHECK_EQ(c4.quads()[0].colour, 0xff000000u);
    CHECK(c4.quads()[0].dst == ui::RectF::xywh(0, 0, 800, 600));
}

TEST("ui: ScreenManager Lautstärke folgt der Blende, nicht im Tick des Ziels") {
    Journal j;
    const files::FileSystem fs;
    ui::ScreenManager m(fs, fade_lookup());
    std::vector<float> volumes;
    m.set_volume_sink([&](float v) { volumes.push_back(v); });
    Probe& r = open_root(m, j);
    CHECK_EQ(volumes.size(), 13u);  // 13 Schritte, im 14. Tick (Ziel) nichts
    CHECK_EQ(volumes.back(), 1.0f);
    volumes.clear();
    r.close(0);
    run(m, 14);
    REQUIRE(volumes.size() == 13u);
    CHECK_EQ(volumes.back(), 0.0f);
    for (size_t i = 1; i < volumes.size(); ++i) CHECK(volumes[i] < volumes[i - 1]);
}
