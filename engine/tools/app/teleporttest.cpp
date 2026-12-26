// restta_teleporttest: the teleporter of the F10 menu with real window messages, unseen and silent (Windows only, needs
// the game files). F10 goes in as the system key Windows makes of it (WM_SYSKEYDOWN).
//
//   restta_teleporttest --data DIR --work DIR [--all]
//
// Without --all: from the main menu into one level, the menu again in that level (closing it with a held Esc must not
// reach the game), from there into two more levels with the other equipment choices. With --all: every level of the tab
// is loaded once and runs for a while, levels that do not come up are listed. --work is an empty folder: restta.ini,
// a saved game that must not change, restta_teleporttest.log. Exit code 0 passed, 1 failed, 2 wrong call.
#include "app/command_line.h"
#include "app/engine.h"
#include "app/teleport.h"
#include "core/files.h"
#include "core/log.h"
#include "platform/platform.h"

#include <cstdio>
#include <string>
#include <vector>

#ifndef _WIN32

int restta_main(int, char**) {
    std::printf("restta_teleporttest needs Windows messages, nothing to test here\n");
    return 0;
}

#else

#include <windows.h>

#include <algorithm>
#include <deque>
#include <fstream>
#include <functional>
#include <iterator>

namespace {

using restta::app::Engine;
namespace rlog = restta::log;

constexpr int kStepFrames = 6000;    // no single wait may take longer (about half a minute at 200 frames a second)
constexpr double kRunSeconds = 900;  // the whole run
constexpr const char* kSaved = "not a platoon, only a saved game that a jump must leave alone\n";

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

BOOL CALLBACK own_window(HWND hwnd, LPARAM out) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    char name[64] = {};
    GetClassNameA(hwnd, name, sizeof name);
    // The process has helper windows of Windows and of the graphics driver too: only the class of the game counts.
    if (pid != GetCurrentProcessId() || std::string_view(name) != "restta") return TRUE;
    *reinterpret_cast<HWND*>(out) = hwnd;
    return FALSE;
}

// Repeat: the key is already down.
enum class Press : uint8_t { Down, Repeat, Up };

// One message as the keyboard would send it.
void post(int vk, Press press) {
    HWND hwnd = nullptr;
    EnumWindows(own_window, reinterpret_cast<LPARAM>(&hwnd));
    LPARAM l = 1 | (static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(vk), MAPVK_VK_TO_VSC)) << 16);
    if (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT) l |= 1LL << 24;
    if (press == Press::Repeat) l |= 1LL << 30;
    if (press == Press::Up) l |= static_cast<LPARAM>(0xC0000000u);
    const bool system = vk == VK_F10;
    const bool down = press != Press::Up;
    const UINT message = down ? (system ? WM_SYSKEYDOWN : WM_KEYDOWN) : (system ? WM_SYSKEYUP : WM_KEYUP);
    PostMessageW(hwnd, message, static_cast<WPARAM>(vk), l);
}

// A script of steps, one call per drawn frame; a step returns true when it is done.
class Script {
public:
    explicit Script(Engine& engine) : engine_(engine) {}

    void add(std::string what, std::function<bool()> step) { steps_.push_back({std::move(what), std::move(step)}); }
    void frames(int n) {
        add("wait " + std::to_string(n) + " frames", [this, n] { return waited_ >= n; });
    }
    void then(std::function<void()> fn) {
        add("action", [fn = std::move(fn)] {
            fn();
            return true;
        });
    }
    void check(std::string what, std::function<bool()> ok) {
        add("check", [this, what = std::move(what), ok = std::move(ok)] {
            if (!ok()) fail(what);
            return true;
        });
    }
    // Press, a frame, release, a frame: both in one frame get lost.
    void press(int vk, int times = 1) {
        for (int i = 0; i < times; ++i) {
            then([vk] { post(vk, Press::Down); });
            frames(1);
            then([vk] { post(vk, Press::Up); });
            frames(1);
        }
    }

    void fail(const std::string& what) {
        rlog::error("teleporttest: FAILED: %s", what.c_str());
        failed_ = true;
    }

    void frame() {
        if (done_) return;
        if (restta::platform::now_seconds() - start_ > kRunSeconds) {
            fail("the run took too long");
            return finish();
        }
        if (steps_.empty()) return finish();
        ++waited_;
        if (steps_.front().run()) {
            steps_.pop_front();
            waited_ = 0;
        } else if (waited_ > kStepFrames) {
            fail("no end of: " + steps_.front().what);
            finish();
        }
    }

    bool failed() const { return failed_ || !done_; }

private:
    void finish() {
        done_ = true;
        engine_.loop().request_quit();
    }
    struct Step {
        std::string what;
        std::function<bool()> run;
    };
    Engine& engine_;
    std::deque<Step> steps_;
    double start_ = restta::platform::now_seconds();
    int waited_ = 0;
    bool failed_ = false;
    bool done_ = false;
};

bool menu_open(Engine& e) {
    return e.internal_menu() && e.internal_menu()->is_open();
}

bool between_screens(Engine& e) {
    return !e.flow() || e.kernel().get(e.flow()->transition()) != nullptr;
}

bool in_front_end(Engine& e) {
    return !between_screens(e) && !e.mission_scene() && e.front_end().input_count() > 0;
}

bool in_level(Engine& e, std::string_view level) {
    const auto* scene = e.mission_scene();
    return !between_screens(e) && scene && scene->started() && restta::files::iequals(scene->map_name(), level);
}

// Taps a key (press, a frame, release, a frame) until done() holds.
void tap_until(Script& s, const std::string& what, std::function<int()> key, std::function<bool()> done) {
    s.add(what, [key = std::move(key), done = std::move(done), phase = 0, vk = 0]() mutable {
        if (phase == 0) {
            if (done()) return true;
            vk = key();
            post(vk, Press::Down);
        }
        if (phase == 2) post(vk, Press::Up);
        phase = (phase + 1) % 4;
        return false;
    });
}

// F10, to the tab Teleporter, choose level and equipment with the arrows, Enter on Jump.
void jump(Script& s, Engine& e, int level, int kit) {
    s.press(VK_F10);
    s.check("F10 opens the menu", [&e] { return menu_open(e); });
    s.check("the menu stops the game", [&e] { return e.loop().world_paused(); });
    tap_until(
        s, "the tab Teleporter", [] { return VK_TAB; },
        [&e] {
            const auto& m = e.internal_menu()->menu();
            const auto tabs = m.tabs();
            return !tabs.empty() && tabs[static_cast<size_t>(m.tab())] == "Teleporter";
        });
    // The menu keeps its row from the last time.
    const auto row = [&s, &e](int want) {
        tap_until(
            s, "row " + std::to_string(want), [] { return VK_DOWN; },
            [&e, want] { return e.internal_menu()->menu().row() == want; });
    };
    const auto choose = [&s, &e](const char* id, int want) {
        tap_until(
            s, std::string("choose ") + id,
            [&e, id, want] { return e.internal_menu()->menu().value(id) < want ? VK_RIGHT : VK_LEFT; },
            [&e, id, want] { return e.internal_menu()->menu().value(id) == want; });
    };
    row(0);
    choose("teleport.level", level);
    row(1);
    choose("teleport.kit", kit);
    row(2);
    // Enter on Jump, held for a few repeats: none of it may reach the game.
    s.then([] { post(VK_RETURN, Press::Down); });
    s.frames(2);
    s.then([] { post(VK_RETURN, Press::Repeat); });
    s.frames(2);
    s.then([] { post(VK_RETURN, Press::Up); });
}

// In a level: open, close with a held Esc; the game must not open its own menu.
void close_with_held_escape(Script& s, Engine& e) {
    s.press(VK_F10);
    s.check("F10 opens the menu in a level", [&e] { return menu_open(e) && e.loop().world_paused(); });
    s.then([] { post(VK_ESCAPE, Press::Down); });
    s.frames(2);
    for (int i = 0; i < 3; ++i) {
        s.then([] { post(VK_ESCAPE, Press::Repeat); });
        s.frames(2);
    }
    s.then([] { post(VK_ESCAPE, Press::Up); });
    s.frames(30);
    s.check("the held Esc that closed the menu does nothing in the game",
            [&e] { return !menu_open(e) && !e.loop().world_paused(); });
}

struct Options {
    std::string data;
    std::string work;
    bool all = false;
};

Options parse_options(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--data" && i + 1 < argc)
            o.data = argv[++i];
        else if (a == "--work" && i + 1 < argc)
            o.work = argv[++i];
        else if (a == "--all")
            o.all = true;
    }
    return o;
}

// Settings with cheats on and two saved games that must stay as they are.
void prepare(const std::string& work) {
    restta::platform::make_dir(work + "/platoons");
    std::ofstream(work + "/platoons/sg1.plt", std::ios::binary) << kSaved;
    std::ofstream(work + "/platoons/inplay.plt", std::ios::binary) << kSaved;
    std::ofstream(work + "/restta.ini", std::ios::binary) << "[Game]\r\nCheats=1\r\n[Display]\r\nVSync=0\r\n";
}

bool saves_kept(const std::string& work) {
    return read_file(work + "/platoons/sg1.plt") == kSaved && read_file(work + "/platoons/inplay.plt") == kSaved;
}

using Levels = std::vector<const restta::mission::LevelEntry*>;

// What every jump of the run needs.
struct Run {
    Script& s;
    Engine& engine;
    const Levels& levels;
};

// Jumps into level number i of the tab and waits until it runs.
void go(const Run& r, size_t i, int kit) {
    const auto& [s, engine, levels] = r;
    jump(s, engine, static_cast<int>(i), kit);
    const std::string_view name = levels[i]->name;
    s.add("level " + std::string(name), [&engine, name] { return in_level(engine, name); });
    s.frames(120);
    s.check("still in " + std::string(name), [&engine, name] { return in_level(engine, name); });
    s.then([name, kit] {
        rlog::info("teleporttest: %.*s reached, equipment %d", static_cast<int>(name.size()), name.data(), kit);
    });
}

size_t index_of(Script& s, const Levels& levels, std::string_view name) {
    for (size_t i = 0; i < levels.size(); ++i)
        if (restta::files::iequals(levels[i]->name, name)) return i;
    s.fail("the tab has no level " + std::string(name));
    return 0;
}

void plan(const Run& r, bool all) {
    const auto& [s, engine, levels] = r;
    s.add("the main menu", [&engine] { return in_front_end(engine); });
    s.frames(30);
    if (all) {
        for (size_t i = 0; i < levels.size(); ++i) go(r, i, static_cast<int>(i % 3));
        return;
    }
    go(r, index_of(s, levels, "c1m3"), 1);
    close_with_held_escape(s, engine);
    go(r, index_of(s, levels, "c2m1"), 2);
    go(r, index_of(s, levels, "c1m1a"), 0);
}

int run(const Options& o) {
    std::vector<std::string> args = {"restta",     "--background",         "--nosound", "--data", o.data,
                                     "--settings", o.work + "/restta.ini", "--seed",    "1"};
    std::vector<char*> argv(args.size());
    std::transform(args.begin(), args.end(), argv.begin(), [](std::string& a) { return a.data(); });
    Engine engine(restta::app::parse_command_line(static_cast<int>(argv.size()), argv.data()));
    int code = 1;
    if (engine.start()) {
        const Levels levels = restta::app::teleport_levels(engine.files());
        Script s(engine);
        engine.loop().add_draw([&s](const auto&) { s.frame(); });
        plan({s, engine, levels}, o.all);
        engine.run();
        if (!saves_kept(o.work)) s.fail("a jump changed a saved game");
        code = s.failed() ? 1 : 0;
    }
    engine.stop();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    const Options o = parse_options(argc, argv);
    if (o.data.empty() || o.work.empty()) return 2;
    restta::platform::make_dir(o.work);
    rlog::open(o.work + "/restta_teleporttest.log");
    prepare(o.work);
    _putenv_s("RESTTA_MENU_TEST", "1");
    const int code = run(o);
    rlog::info("teleporttest: %s", code == 0 ? "PASSED" : "FAILED");
    std::printf("teleporttest: %s\n", code == 0 ? "PASSED" : "FAILED");
    rlog::close();
    return code;
}

#endif
