// Tests des Startablaufs mit Logmarken (app/startup.h) und des Profilers (core/profile.h), start-schleife.md
// Arbeitspaket 5 "Startschalter und Startablauf". Bis Welle 3 lagen sie in tests/app/test_command_line.cpp.
#include "test.h"

#include "app/startup.h"
#include "core/log.h"
#include "core/profile.h"
#include "video/video_table.h"

#include <string>
#include <string_view>
#include <vector>

using restta::app::StartStep;
using restta::app::Startup;
using restta::app::StartupOptions;
using restta::app::StopStep;

namespace {

// Fängt Logzeilen ab Stufe Info, solange das Objekt lebt.
struct LogCapture {
    LogCapture() : before(restta::log::level()) {
        restta::log::set_sink(
            [](restta::log::Level, const char* t, void* u) { static_cast<std::vector<std::string>*>(u)->push_back(t); },
            &lines);
        restta::log::set_level(restta::log::Level::Info);
        restta::log::set_echo(false);
    }
    ~LogCapture() {
        restta::log::set_echo(true);
        restta::log::set_level(before);
        restta::log::set_sink(nullptr, nullptr);
    }
    // Texte in [BTPROFILE]-Zeilen, in Reihenfolge.
    std::vector<std::string> markers() const {
        std::vector<std::string> out;
        const std::string head = "[BTPROFILE]: [";
        for (const std::string& l : lines) {
            if (l.rfind(head, 0) != 0) continue;
            const size_t end = l.find("]->");
            if (end != std::string::npos) out.push_back(l.substr(head.size(), end - head.size()));
        }
        return out;
    }
    bool has(std::string_view text) const {
        for (const std::string& l : lines)
            if (l == text) return true;
        return false;
    }
    size_t index(std::string_view text) const {
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i] == text) return i;
        return lines.size();
    }

    std::vector<std::string> lines;
    restta::log::Level before;
};

double g_fake_now = 0.0;
double fake_now() {
    return g_fake_now;
}

}  // namespace

TEST("app: Profiler-Marke im Format von profile_checkpoint 0x534c10") {
    CHECK_EQ(restta::format_checkpoint("START", 2.0, 0.5),
             std::string("[BTPROFILE]: [START]-> ET=[2.000000], DT=[0.500000], %25.000000"));
    // ABWEICHUNG: Gesamtzeit 0 ergibt Anteil 0 statt 0/0.
    CHECK_EQ(restta::format_checkpoint("X", 0.0, 0.0),
             std::string("[BTPROFILE]: [X]-> ET=[0.000000], DT=[0.000000], %0.000000"));

    g_fake_now = 10.0;
    restta::Profiler p(&fake_now);
    g_fake_now = 11.0;
    LogCapture cap;
    const std::string line = p.checkpoint("ROOT: %s", "Done");
    CHECK_EQ(line, std::string("[BTPROFILE]: [ROOT: Done]-> ET=[1.000000], DT=[1.000000], %100.000000"));
    g_fake_now = 11.5;
    p.checkpoint("B");
    REQUIRE(cap.lines.size() == 2);
    CHECK_EQ(cap.lines[1], std::string("[BTPROFILE]: [B]-> ET=[1.500000], DT=[0.500000], %33.333333"));
    p.reset();
    CHECK_NEAR(p.total(), 0.0, 1e-12);
}

TEST("app: Startablauf mit Logmarken in der Reihenfolge von start-schleife.md 3.2") {
    const LogCapture cap;
    restta::Profiler prof;
    Startup s(prof);
    std::vector<StartStep> order;
    for (const auto& info : restta::app::start_steps()) {
        const StartStep step = info.step;
        if (step == StartStep::IntroMovies || step == StartStep::Precache) continue;  // Vorgaben unten geprüft
        s.set(step, [&order, step] {
            order.push_back(step);
            return true;
        });
    }
    StartupOptions o;
    o.no_movies = true;
    REQUIRE(s.start(o));
    CHECK(s.started());
    const std::vector<std::string> want = {"ROOT: Sound Init",
                                           "START",
                                           "PRECACHE",
                                           "ROOT: START",
                                           "ROOT: Load Fonts",
                                           "ROOT: Platman Init",
                                           "ROOT: Transition controller",
                                           "ROOT: Input task",
                                           "ROOT: First task created",
                                           "ROOT: Done",
                                           "CREATEGAME"};
    const std::vector<std::string> got = cap.markers();
    CHECK_EQ(got.size(), want.size());
    for (size_t i = 0; i < want.size() && i < got.size(); ++i) CHECK_EQ(got[i], want[i]);
    // Einhänger in Reihenfolge der Schritte.
    CHECK_EQ(order.size(), size_t{restta::app::kStartStepCount - 2});
    for (size_t i = 1; i < order.size(); ++i) CHECK(static_cast<int>(order[i - 1]) < static_cast<int>(order[i]));
    // STMAIN-Zeilen an ihrer Stelle, Vorladen mit seinen beiden Zeilen.
    CHECK(cap.index("WinMain: Starting...") < cap.index("STMAIN: Initialising game..."));
    CHECK(cap.has(">> Begin non-terrain precaching..."));
    CHECK(cap.index("STMAIN: Game initialisation successfull.") < cap.lines.size());
    CHECK(!cap.has("[ROOT]: Play movies!"));  // nomovies
    for (const std::string& l : cap.lines) CHECK(l.rfind("Video übersprungen", 0) != 0);

    s.stop();
    CHECK(cap.index("WinMain: Finishing...") < cap.index("STMAIN: Game Deinitialisation successfull."));
}

TEST("app: Startablauf überspringt die Intro-Filme der Videotabelle (Entscheidung 13.3)") {
    LogCapture cap;
    restta::Profiler prof;
    Startup s(prof);
    REQUIRE(s.start(StartupOptions{}));
    CHECK(cap.has("[ROOT]: Play movies!"));
    // Seit Welle 4 eine Liste: video::intro_movies() (Datentest gegen die Exe in tests/video/test_video_table.cpp).
    size_t skipped = 0;
    for (const std::string_view path : restta::video::intro_movies()) {
        CHECK(cap.has("Video übersprungen: " + std::string(path)));
        ++skipped;
    }
    CHECK_EQ(skipped, size_t{restta::video::kIntroMovieCount});
    // Filme zwischen "ROOT: Input task" und "ROOT: First task created" (Wurzel 0x4025f0, 3.1.3 Nr. 9).
    const size_t movies = cap.index("[ROOT]: Play movies!");
    size_t input = cap.lines.size(), first = cap.lines.size();
    for (size_t i = 0; i < cap.lines.size(); ++i) {
        if (cap.lines[i].find("[ROOT: Input task]") != std::string::npos) input = i;
        if (cap.lines[i].find("[ROOT: First task created]") != std::string::npos) first = i;
    }
    CHECK(input < movies);
    CHECK(movies < first);
}

TEST("app: Startablauf mit Wurzel aus der Ablaufsteuerung: ROOT-Marken kommen von dort") {
    const LogCapture cap;
    restta::Profiler prof;
    Startup s(prof);
    bool root_spawned = false;
    s.set(StartStep::RootStart, [&] {
        root_spawned = true;  // hier legt die Engine die Wurzel an (connect_root); sie schreibt "ROOT: ..." selbst
        prof.checkpoint("ROOT: START");
        return true;
    });
    StartupOptions o;
    o.root_from_flow = true;
    REQUIRE(s.start(o));
    CHECK(root_spawned);
    const std::vector<std::string> want = {"ROOT: Sound Init", "START", "PRECACHE", "ROOT: START", "CREATEGAME"};
    const std::vector<std::string> got = cap.markers();
    CHECK_EQ(got.size(), want.size());
    for (size_t i = 0; i < want.size() && i < got.size(); ++i) CHECK_EQ(got[i], want[i]);
    CHECK(!cap.has("[ROOT]: Play movies!"));  // schreibt dann die Wurzel
}

TEST("app: Startablauf bricht beim gescheiterten Schritt ab, Herunterfahren in Reihenfolge") {
    const LogCapture cap;
    restta::Profiler prof;
    Startup s(prof);
    std::vector<std::string> trace;
    s.set(StartStep::Window, [] { return false; });
    s.set(StartStep::Fonts, [&] {
        trace.push_back("Fonts");
        return true;
    });
    s.set(StopStep::Engine, [&] { trace.push_back("Engine"); });
    s.set(StopStep::Root, [&] { trace.push_back("Root"); });
    s.set(StopStep::Display, [&] { trace.push_back("Display"); });
    s.set(StopStep::Locale, [&] { trace.push_back("Locale"); });
    CHECK(!s.start(StartupOptions{}));
    CHECK(!s.started());
    CHECK(cap.markers().empty());  // Abbruch vor "ROOT: Sound Init"
    s.stop();
    s.stop();  // einmalig
    const std::vector<std::string> want = {"Root", "Display", "Locale", "Engine"};
    CHECK_EQ(trace.size(), want.size());
    for (size_t i = 0; i < want.size() && i < trace.size(); ++i) CHECK_EQ(trace[i], want[i]);
}
