// Performance display (app/performance.h): Ctrl+F11, the runs that never show it, and the F10 menu keeping the level.
#include "test.h"

#include "app/internal_menu.h"
#include "app/performance.h"

using re::perf::Level;
using restta::app::CommandLine;
using restta::app::performance_allowed;
using restta::app::PerformanceDisplay;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

constexpr bool kHidden = true, kShown = false;
constexpr bool kAllowed = true, kTestRun = false;

Event key(Key k, EventType type = EventType::KeyDown) {
    Event e;
    e.type = type;
    e.key = k;
    return e;
}

}  // namespace

TEST("app: the performance display is not allowed in runs that make pictures or run unattended") {
    CHECK(performance_allowed(CommandLine{}, kShown));
    CHECK(!performance_allowed(CommandLine{}, kHidden));
    const auto refused = [](void (*set)(CommandLine&)) {
        CommandLine cl;
        set(cl);
        return !performance_allowed(cl, kShown);
    };
    CHECK(refused([](CommandLine& c) { c.headless = true; }));
    CHECK(refused([](CommandLine& c) { c.showcase = true; }));
    CHECK(refused([](CommandLine& c) { c.script_path = "route.txt"; }));
    CHECK(refused([](CommandLine& c) { c.debug_dir = "dir"; }));
    CHECK(refused([](CommandLine& c) { c.sweep = 300; }));
    CHECK(refused([](CommandLine& c) { c.shots = {10}; }));
    CHECK(refused([](CommandLine& c) { c.shot_ticks = {10}; }));
    CHECK(refused([](CommandLine& c) { c.record_path = "in.rec"; }));
    CHECK(refused([](CommandLine& c) { c.replay_path = "in.rec"; }));
    CHECK(refused([](CommandLine& c) { c.record_video_path = "out.mp4"; }));
}

TEST("app: Ctrl+F11 goes through the levels and the game never sees that F11") {
    PerformanceDisplay p;
    p.apply({}, kAllowed);
    CHECK(!p.on_event(key(Key::F11)));  // F11 alone belongs to the game
    CHECK(!p.on_event(key(Key::F11, EventType::KeyUp)));
    CHECK(!p.on_event(key(Key::RightCtrl)));  // Ctrl itself goes on to the game
    CHECK(p.on_event(key(Key::F11)));
    CHECK(p.display().level() == Level::Small);
    Event repeat = key(Key::F11);
    repeat.repeat = true;
    CHECK(p.on_event(repeat));
    CHECK(!p.on_event(key(Key::RightCtrl, EventType::KeyUp)));
    CHECK(p.on_event(key(Key::F11, EventType::KeyUp)));  // Ctrl released first: still the used up key
    CHECK(!p.on_event(key(Key::LeftCtrl)));
    CHECK(p.on_event(key(Key::F11)));
    CHECK(p.display().level() == Level::Detailed);
    CHECK(p.on_event(key(Key::F11, EventType::KeyUp)));
    CHECK(p.on_event(key(Key::F11)));
    CHECK(p.display().level() == Level::Off);

    p.apply({}, kTestRun);  // the key does nothing and stays with the game
    CHECK(p.on_event(key(Key::F11, EventType::KeyUp)));
    CHECK(!p.on_event(key(Key::F11)));
    CHECK(p.display().level() == Level::Off);
}

TEST("app: a level set by Ctrl+F11 survives the next change in the internal menu") {
    restta::config::Settings s;
    restta::app::InternalMenu menu(s, {.developer = false, .allowed = true});
    s.display.performance = Level::Small;
    menu.reload(s);
    menu.on_key(Key::F10);
    menu.on_key(Key::Right);  // changes the first row
    const auto next = menu.take_changes(s);
    REQUIRE(next.has_value());
    CHECK(next->display.performance == Level::Small);
}
