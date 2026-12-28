// Tests der Debug-Schnittstelle (app/debug_console.h): Skript je Bild wie bisher, im Speed-Modus je Tick mit
// Wartezeiten in Ticks, Bildbefehle erst nach einem frischen Bild desselben Ticks, Eingaben mit einem Bild je Tick,
// Ende vor dem Skript und die Suche im Log. Die Befehle sind Attrappen, die ihren Tick notieren.
#include "platform/platform.h"
#include "test.h"

#include "app/debug_console.h"
#include "core/log.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace debug = restta::debug;
using restta::app::DebugConsole;

namespace {

struct Fake {
    explicit Fake(const char* name, const std::string& script) {
        const std::string dir = test::temp_dir(name);
        const std::string path = dir + "skript.txt";
        if (std::ofstream out(path, std::ios::binary); out) {
            out.write(script.data(), static_cast<std::streamsize>(script.size()));
        }
        DebugConsole::Config c;
        c.script_path = path;
        DebugConsole::Hooks h;
        h.ticks = [this] { return tick; };
        h.inject = [this](const restta::platform::Event& e) {
            events.push_back(std::string(e.type == restta::platform::EventType::KeyUp ? "los" : "druck") + "@" +
                             std::to_string(tick));
        };
        h.request_quit = [this] { quit = true; };
        console = std::make_unique<DebugConsole>(std::move(c), std::move(h));
        opened = console->open();

        debug::Registry& r = console->registry();
        for (const char* cmd : {"echo", "shot", "simhash", "texts"}) {
            r.add(cmd, cmd, [this, cmd](const debug::Args& a, debug::Output&) {
                ran.push_back(std::string(cmd) + (a.empty() ? "" : " " + a[0]) + "@" + std::to_string(tick) +
                              (in_frame ? " im Bild" : ""));
                return debug::Outcome::done();
            });
        }
        r.add("wait", "wait",
              [](const debug::Args& a, debug::Output&) { return debug::Outcome::frames(a.integer(0).value_or(0)); });
        r.add("waitfor", "waitfor", [this](const debug::Args&, debug::Output&) {
            return debug::Outcome::pending([this] { return ready; }, 100, "waitfor");
        });
        r.add("key", "key", [this](const debug::Args&, debug::Output&) {
            const uint64_t t0 = tick;
            restta::platform::Event down;
            down.type = restta::platform::EventType::KeyDown;
            restta::platform::Event up = down;
            up.type = restta::platform::EventType::KeyUp;
            console->inject(down);
            console->schedule(up, t0 + 1);
            ran.push_back("key@" + std::to_string(t0) + (in_frame ? " im Bild" : ""));
            return debug::Outcome::pending([this, t0] { return tick >= t0 + 2; }, 100, "key");
        });
        r.add("quit", "quit",
              [](const debug::Args& a, debug::Output&) { return debug::Outcome::quit(a.integer(0).value_or(0)); });
    }

    // Ein Bild: in_frame merkt sich, dass die Befehle dort laufen.
    void picture() {
        in_frame = true;
        ++frame;
        pictures.push_back(tick);
        console->after_frame(frame);
        in_frame = false;
    }
    // Ein Tick im Speed-Modus wie app::TickRunner: after_tick, dann ein Bild, wenn verlangt.
    void speed_tick() {
        ++tick;
        console->after_tick(tick);
        if (console->wants_draw()) picture();
    }

    std::unique_ptr<DebugConsole> console;
    bool opened = false;
    bool ready = false;
    bool quit = false;
    bool in_frame = false;
    uint64_t tick = 0;
    uint64_t frame = 0;
    std::vector<std::string> ran;
    std::vector<std::string> events;
    std::vector<uint64_t> pictures;
};

std::string joined(const std::vector<std::string>& v) {
    std::string out;
    for (const std::string& s : v) out += s + "; ";
    return out;
}

}  // namespace

TEST("app: DebugConsole ohne Speed-Modus: Skript je Bild wie bisher") {
    Fake f("dbg_bild", "echo a\nshot x\nwait 2\necho b\nquit 5\n");
    REQUIRE(f.opened);
    f.tick = 1;
    f.picture();
    f.picture();
    f.picture();  // wait 2: zwei Bilder, auch ohne neue Ticks
    CHECK_EQ(joined(f.ran), std::string("echo a@1 im Bild; shot x@1 im Bild; echo b@1 im Bild; "));
    CHECK(!f.console->wants_draw());
    CHECK(f.quit);
    CHECK_EQ(f.console->finish(0), 5);
}

TEST("app: DebugConsole without speed mode: waitticks counts ticks, not frames") {
    Fake f("dbg_waitticks", "waitticks 2\necho a\n");
    REQUIRE(f.opened);
    f.tick = 1;
    f.picture();
    f.picture();
    f.picture();  // frames without a tick do not count
    CHECK(f.ran.empty());
    f.tick = 3;
    f.picture();
    CHECK_EQ(joined(f.ran), std::string("echo a@3 im Bild; "));
}

TEST("app: DebugConsole im Speed-Modus: je Tick, Wartezeiten in Ticks, Bildbefehle nach einem Bild desselben Ticks") {
    Fake f("dbg_tick", "# Kopf\necho a\n\nwait 3\nsimhash\nshot x\ntexts\necho b\nquit\n");
    REQUIRE(f.opened);
    f.console->after_tick(0);  // schaltet um, führt nichts aus
    CHECK(f.ran.empty());
    f.picture();  // Bild aus der Anzeige (Laden): führt nichts aus
    CHECK(f.ran.empty());
    f.pictures.clear();

    for (int i = 0; i < 10 && !f.quit; ++i) f.speed_tick();
    CHECK_EQ(joined(f.ran), std::string("echo a@1; simhash@4; shot x@4 im Bild; texts@4 im Bild; echo b@4 im Bild; "));
    REQUIRE(f.pictures.size() == 1);  // nur für shot
    CHECK_EQ(f.pictures[0], static_cast<uint64_t>(4));
    CHECK(f.quit);
    CHECK_EQ(f.console->finish(0), 0);
}

TEST("app: DebugConsole im Speed-Modus: Eingaben mit Bild je Tick, Loslassen einen Tick später") {
    Fake f("dbg_eingabe", "wait 1\nkey F3\necho a\n");
    REQUIRE(f.opened);
    f.console->after_tick(0);
    for (int i = 0; i < 8; ++i) f.speed_tick();
    CHECK_EQ(joined(f.ran), std::string("key@2 im Bild; echo a@4; "));
    CHECK_EQ(joined(f.events), std::string("druck@2; los@3; "));
    REQUIRE(f.pictures.size() == 2);  // Tick 2 vor der Taste, Tick 3 solange sie läuft (in Tick 4 ist sie fertig)
    CHECK_EQ(f.pictures[0], static_cast<uint64_t>(2));
    CHECK_EQ(f.pictures[1], static_cast<uint64_t>(3));
}

TEST("app: DebugConsole im Speed-Modus: waitfor zeichnet nur alle paar Ticks, danach ein frisches Bild für shot") {
    Fake f("dbg_warten", "waitfor text x\nshot y\nquit\n");
    REQUIRE(f.opened);
    f.console->after_tick(0);
    for (int i = 0; i < 12; ++i) f.speed_tick();
    REQUIRE(f.pictures.size() == 3);  // Tick 1 (Befehl), dann 6 und 11
    CHECK_EQ(f.pictures[1], static_cast<uint64_t>(6));
    f.ready = true;
    f.speed_tick();
    CHECK_EQ(joined(f.ran), std::string("shot y@13 im Bild; "));
    CHECK(f.quit);
}

TEST("app: DebugConsole in speed mode: a mission restarts the picture grid of a running waitfor") {
    // Same pictures after the start of the mission, however long the waiting before it took (RST-3984).
    for (const int before : {2, 3, 7}) {
        Fake f("dbg_watch", "waitfor text x\n");
        REQUIRE(f.opened);
        f.console->after_tick(0);
        for (int i = 0; i < before; ++i) f.speed_tick();
        f.console->restart_watch();
        const uint64_t start = f.tick;
        f.pictures.clear();
        for (int i = 0; i < 11; ++i) f.speed_tick();
        REQUIRE(f.pictures.size() == 2);
        CHECK_EQ(f.pictures[0], start + 5);
        CHECK_EQ(f.pictures[1], start + 10);
    }
}

TEST("app: DebugConsole in speed mode: a frame nobody asked for leaves the texts alone (RST-6388)") {
    Fake f("dbg_extra", "waitfor text x\n");
    REQUIRE(f.opened);
    f.console->after_tick(0);
    f.speed_tick();  // the command itself draws one picture, without any text
    REQUIRE(!f.console->wants_draw());
    f.console->record_text({"recorded frame", 0, 0});
    f.picture();
    CHECK(f.console->last_texts().empty());
}

TEST("app: DebugConsole im Speed-Modus: Zeitüberschreitung zählt Ticks") {
    Fake f("dbg_zeit", "waitfor text x\n");
    REQUIRE(f.opened);
    f.console->after_tick(0);
    for (int i = 0; i < 100; ++i) f.speed_tick();
    CHECK(!f.quit);
    f.speed_tick();  // Befehl in Tick 1, 100 Abfragen in den Ticks 2 bis 101
    CHECK(f.quit);
    CHECK_EQ(f.console->finish(0), restta::app::kExitScriptFailed);
}

TEST("app: DebugConsole unfertiges Skript ergibt Exit-Code 4, Kommentare am Ende nicht") {
    for (const bool speed : {false, true}) {
        Fake unfinished("dbg_offen", "echo a\nwait 50\nquit 0\n");
        const Fake never("dbg_nie", "\n# nur Kopf\nshot x\n");
        Fake done("dbg_fertig", "echo a\n\n# Schluss\n");
        for (Fake* f : {&unfinished, &done}) {
            if (speed) {
                f->console->after_tick(0);
                f->speed_tick();
            } else {
                f->tick = 1;
                f->picture();
            }
        }
        CHECK_EQ(unfinished.console->finish(0), restta::app::kExitScriptUnfinished);
        CHECK_EQ(never.console->finish(0), restta::app::kExitScriptUnfinished);
        CHECK_EQ(done.console->finish(7), 7);
    }
}

TEST("app: DebugConsole Suche im Log merkt sich Treffer und sucht neue Zeilen nach") {
    const Fake f("dbg_log", "");
    CHECK(!f.console->log_contains("zeitraffer-marke"));
    restta::log::warn("andere Zeile");
    CHECK(!f.console->log_contains("zeitraffer-marke"));
    restta::log::warn("Zeitraffer-Marke 1");
    CHECK(f.console->log_contains("zeitraffer-marke"));
    CHECK(f.console->log_contains("zeitraffer-marke"));
    CHECK(f.console->log_contains("andere"));
    CHECK(!f.console->log_contains("fehlt ganz"));
}

TEST("app: DebugConsole route: waitfor log sees only the lines of the current section") {
    const Fake f("dbg_abschnitt", "");
    restta::log::warn("Ausgang gewonnen (first mission)");
    CHECK(f.console->section_log_contains("ausgang gewonnen"));  // no section yet: the whole run
    f.console->mark_log_section();
    CHECK(!f.console->section_log_contains("ausgang gewonnen"));
    CHECK(f.console->log_contains("ausgang gewonnen"));  // the whole run stays (cheat lines)
    restta::log::warn("Ausgang gewonnen (second mission)");
    CHECK(f.console->section_log_contains("ausgang gewonnen"));
}

TEST("app: DebugConsole route: orders without a mission are ignored, a mission's own commands hide this") {
    DebugConsole::Config c;
    c.script_path = test::temp_dir("dbg_order") + "x.route";
    c.script_text = "select team\norder move 1,2\nwait 1\nselect team\nwait 1\norder stop\n";
    uint64_t tick = 0;
    DebugConsole::Hooks h;
    h.ticks = [&tick] { return tick; };
    h.request_quit = [] {};
    DebugConsole console(std::move(c), std::move(h));
    REQUIRE(console.open());
    console.registry().add("wait", "wait", [](const debug::Args& a, debug::Output&) {
        return debug::Outcome::frames(a.integer(0).value_or(0));
    });
    console.after_frame(1);  // no mission yet: both lines run through, wait 1

    int taken = 0;
    {
        debug::Registry& r = console.registry();
        const debug::Registration mission(r, r.add("select", "select", [&taken](const debug::Args&, debug::Output&) {
            ++taken;
            return debug::Outcome::done();
        }));
        console.after_frame(2);
    }
    CHECK_EQ(taken, 1);
    console.after_frame(3);  // the mission is gone again
    console.after_frame(4);
    CHECK_EQ(console.finish(6), 6);  // 3: a line failed, 4: not finished
}

TEST("app: DebugConsole follow: the script goes on with whole lines of RESTTA_FOLLOW, a failed one does not end it") {
    const std::string follow = test::temp_dir("dbg_follow") + "follow.txt";
    std::ofstream(follow, std::ios::binary) << "nosuchcommand\necho c\nquit 6\necho hal";
    const auto set_follow = [](const char* v) {
#ifdef _WIN32
        _putenv_s("RESTTA_FOLLOW", v);
#else
        if (*v)
            setenv("RESTTA_FOLLOW", v, 1);
        else
            unsetenv("RESTTA_FOLLOW");
#endif
    };
    set_follow(follow.c_str());
    Fake f("dbg_follow_script", "echo a\necho \"route: ende x\"\necho b\n");
    set_follow("");
    REQUIRE(f.opened);
    f.console->after_tick(0);  // switches to speed mode, the only one that reads the file
    for (int i = 0; i < 6 && !f.quit; ++i) f.speed_tick();
    CHECK_EQ(joined(f.ran), std::string("echo a@1; echo c@2; "));
    CHECK_EQ(f.console->finish(0), 6);
}

TEST("app: Bilder unter ~/.claude/screenshots landen je Lauf in einem eigenen Ordner und überschreiben nichts") {
    const Fake f("app_debug_beleg", "");
    const std::string home = test::temp_dir("app_debug_home");
    const char* old = std::getenv("USERPROFILE");
    const std::string saved = old ? old : "";
    const auto set_home = [](const std::string& v) {
#ifdef _WIN32
        _putenv_s("USERPROFILE", v.c_str());
#else
        setenv("USERPROFILE", v.c_str(), 1);
#endif
    };
    set_home(home);
    const char* shot = "~/.claude/screenshots/p/1/bild.png";
    const std::string first = f.console->resolve_path(shot);
    // Ordner Stufe für Stufe: std::filesystem gibt es unter XP nicht (tools/xp_check.py).
    for (size_t at = first.find('/', home.size()); at != std::string::npos; at = first.find('/', at + 1)) {
        restta::platform::make_dir(first.substr(0, at));
    }
    std::ofstream{first}.close();
    const std::string second = f.console->resolve_path(shot);
    const std::string other = f.console->resolve_path("~/anderes/bild.png");
    set_home(saved);

    const size_t run = first.find(".claude/screenshots/p/1/lauf-");
    CHECK(run != std::string::npos);
    CHECK(first.ends_with("/bild.png"));
    CHECK_EQ(second, first.substr(0, first.size() - 4) + "-2.png");
    CHECK(other.ends_with("anderes/bild.png"));
    CHECK(other.find("lauf-") == std::string::npos);
}
