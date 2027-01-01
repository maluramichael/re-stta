// Platform proof (#5471): the built restta opens its window (invisible, silent) and reaches mission C1M1A. One case per
// operating system, so progress/features.txt counts each on its own (results from the other systems come in through
// tools/engine_progress.py --record --platform). Linux needs a display, without one the case skips (xvfb-run works).
#include "game_child.h"
#include "platform/platform.h"
#include "platform/process.h"
#include "test.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

namespace {

#ifdef __APPLE__
// Entry of a process in the list of the window server: `pid = 123 type="Foreground" flavor=3 ...`, a flag such as
// !signalled may stand before the type. Empty while the process is not registered.
std::string window_server_entry(const std::string& pid) {
    FILE* list = popen("/usr/bin/lsappinfo list", "r");
    if (!list) return {};
    std::string text;
    std::array<char, 4096> part{};
    while (const size_t n = fread(part.data(), 1, part.size(), list)) text.append(part.data(), n);
    pclose(list);
    const size_t at = text.find("pid = " + pid + " ");
    return at == std::string::npos ? std::string() : text.substr(at, text.find('\n', at) - at);
}

// RST-5912: automated runs put one icon each into the Dock. Looks at the process until its picture is there, because
// SDL makes it a foreground app only some time after the start.
void check_no_dock_icon(const std::string& pid_file, const std::string& shot) {
    int seen = 0, foreground = 0;
    for (int i = 0; i < 200 && !restta::platform::file_exists(shot); ++i) {
        std::string pid;
        std::ifstream(pid_file) >> pid;
        const std::string entry = pid.empty() ? pid : window_server_entry(pid);
        if (!entry.empty()) ++seen;
        if (entry.find("type=\"Foreground\"") != std::string::npos) ++foreground;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    CHECK(seen > 0);
    CHECK_EQ(foreground, 0);
}
#endif

constexpr const char* kSettings = "[Display]\nwidth=640\nheight=480\nmax_fps=60\n";  // waitfor counts frames

TEST("platform: monotonic clock and sleep") {
    double previous = restta::platform::now_seconds();
    for (int i = 0; i < 1000; ++i) {
        const double current = restta::platform::now_seconds();
        CHECK(current >= previous);
        previous = current;
    }

    const double start = restta::platform::now_seconds();
    restta::platform::sleep_ms(20);
    CHECK(restta::platform::now_seconds() - start >= 0.020);
}

// The file helpers (RST-7953: forwards to anvil), in a folder whose name leaves ASCII.
TEST("platform: files and folders with a name outside ASCII") {
    namespace pf = restta::platform;
    const std::string root = test::temp_dir("files") + "J\u00fcrgen \u00e9/";
    REQUIRE(pf::make_dir(root));
    CHECK(pf::make_dir(root));
    CHECK(pf::path_kind(root) == pf::PathKind::Dir);
    CHECK(pf::file_exists(root));
    const std::string from = root + "\u00e4.tmp";
    const std::string to = root + "\u00f6.txt";
    std::ofstream(from, std::ios::binary) << "new";
    std::ofstream(to, std::ios::binary) << "old";
    CHECK(pf::path_kind(from) == pf::PathKind::File);
    CHECK(pf::rename_file(from, to));
    CHECK(!pf::file_exists(from));
    std::string text;
    std::ifstream(to, std::ios::binary) >> text;
    CHECK_EQ(text, std::string("new"));
    std::vector<pf::DirEntry> entries;
    REQUIRE(pf::list_dir(root, entries));
    REQUIRE(entries.size() == 1);
    CHECK_EQ(entries[0].name, std::string("\u00f6.txt"));
    CHECK(!entries[0].is_dir);
    CHECK(!pf::list_dir(root + "missing", entries));
    CHECK(!pf::remove_dir(root));  // only an empty folder
    CHECK(pf::remove_file(to));
    CHECK(pf::path_kind(to) == pf::PathKind::None);
    CHECK(pf::remove_dir(root));
    CHECK(!pf::file_exists(root));
    CHECK(pf::exe_dir().back() == '/' || pf::exe_dir().back() == pf::kPathSep);
}

std::string built_restta() {
#ifdef _WIN32
    return restta::platform::exe_dir() + "restta.exe";
#else
    return restta::platform::exe_dir() + "restta";
#endif
}

void put(const std::string& path, std::string_view text) {
    std::ofstream f(path, std::ios::binary);
    f << text;
    REQUIRE(f.good());
}

void reach_mission() {
    const std::string data = test::data_dir();
    if (data.empty()) SKIP("RESTTA_DATA fehlt");
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) SKIP("no display (run under xvfb-run)");
#endif
    const std::string exe = built_restta();
    if (!restta::platform::file_exists(exe)) SKIP("restta is not built");
    const std::string dir = restta::platform::exe_dir() + "platform-run/";
    REQUIRE(restta::platform::make_dir(dir));
    const std::string shot = dir + "mission.png";
    restta::platform::remove_file(shot);
    put(dir + "restta.ini", kSettings);
    put(dir + "run.txt",
        "waitfor state \"ladebildschirm: aus\" 1800\n"
        "waitfor state \"wurzelblende: aus\" 600\n"
        "waitfor log \"C1M1A: Dropship landed\" 300\n"
        "wait 30\n"
        "shot mission.png\n"
        "quit 0\n");
    restta::platform::ChildPipe child;
    // NOLINTNEXTLINE(misc-const-correctness): the macOS branch below prepends the shell
    std::vector<std::string> args = {exe,         "--background", "--data", data, "--settings", dir + "restta.ini",
                                     "--mission", "C1M1A",        "--seed", "1",  "--script",   dir + "run.txt"};
#ifdef __APPLE__
    const std::string pid_file = dir + "pid.txt";
    restta::platform::remove_file(pid_file);
    // The shell leaves its process id and becomes restta.
    args.insert(args.begin(), {"/bin/sh", "-c", "echo $$ > \"$0\"; exec \"$@\"", pid_file});
#endif
    REQUIRE(child.start(args, dir + "out.txt"));
#ifdef __APPLE__
    check_no_dock_icon(pid_file, shot);
#endif
    CHECK_EQ(finish_game(child), 0);
    CHECK(restta::platform::file_exists(shot));
}

// RST-5804: the front end of the built restta has its portraits. Only the real program shows whether app::Engine links
// the texture cache to its front end host.
void show_portraits() {
    const std::string data = test::data_dir();
    if (data.empty()) SKIP("RESTTA_DATA fehlt");
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) SKIP("no display (run under xvfb-run)");
#endif
    const std::string exe = built_restta();
    if (!restta::platform::file_exists(exe)) SKIP("restta is not built");
    const std::string dir = restta::platform::exe_dir() + "portrait-run/";
    REQUIRE(restta::platform::make_dir(dir));
    put(dir + "restta.ini", kSettings);
    put(dir + "run.txt",
        "waitfor ui NewGame 900\n"
        "wait 30\n"
        "click NewGame\n"
        "waitfor ui NP_Cancel 300\n"
        "wait 30\n"
        "frontend\n"
        "click NP_NameRight\n"
        "wait 5\n"
        "frontend\n"
        "click NP_NameLeft\n"
        "wait 5\n"
        "click NP_NameLeft\n"
        "wait 5\n"
        "frontend\n"
        "quit 0\n");
    restta::platform::ChildPipe child;
    REQUIRE(child.start({exe, "--background", "-skipintro", "--data", data, "--settings", dir + "restta.ini", "--seed",
                         "1", "--script", dir + "run.txt"},
                        dir + "out.txt"));
    CHECK_EQ(finish_game(child), 0);
    std::ifstream file(restta::platform::exe_dir() + "restta.log", std::ios::binary);
    const std::string log((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    for (const char* face : {"Male/PIML_0.ppm (Textur)", "Male/PIML_1.ppm (Textur)", "Female/PIFL_4.ppm (Textur)"})
        CHECK(log.find(face) != std::string::npos);
}

// The built game: change options with clicks, OK, start again and read them back (file and page).
void keep_options() {
    const std::string data = test::data_dir();
    if (data.empty()) SKIP("RESTTA_DATA fehlt");
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) SKIP("no display (run under xvfb-run)");
#endif
    const std::string exe = built_restta();
    if (!restta::platform::file_exists(exe)) SKIP("restta is not built");
    const std::string dir = restta::platform::exe_dir() + "options-run/";
    REQUIRE(restta::platform::make_dir(dir));
    put(dir + "restta.ini", kSettings);
    const std::string open =
        "waitfor ui NewGame 900\n"
        "wait 30\n"
        "click GameOptions\n"
        "waitfor ui OP_OK 300\n"
        "wait 30\n";
    const std::vector<std::string> args{exe,  "--background", "-skipintro",       "--data",
                                        data, "--settings",   dir + "restta.ini", "--seed",
                                        "1",  "--script",     dir + "run.txt"};
    put(dir + "run.txt", open +
                             "click OP_TEXTQUALUP\nwait 5\n"
                             "click OP_SOUNDSFXUP\nwait 5\n"
                             "click OP_OK\nwait 30\nquit 0\n");
    restta::platform::ChildPipe first;
    REQUIRE(first.start(args, dir + "out.txt"));
    CHECK_EQ(finish_game(first), 0);
    std::ifstream ini(dir + "restta.ini", std::ios::binary);
    const std::string stored((std::istreambuf_iterator<char>(ini)), std::istreambuf_iterator<char>());
    CHECK(stored.find("detail=1") != std::string::npos);
    CHECK(stored.find("sfx_volume=90") != std::string::npos);

    put(dir + "run.txt", open + "frontend\nquit 0\n");
    restta::platform::ChildPipe second;
    REQUIRE(second.start(args, dir + "out.txt"));
    CHECK_EQ(finish_game(second), 0);
    std::ifstream file(restta::platform::exe_dir() + "restta.log", std::ios::binary);
    const std::string log((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    CHECK(log.find("textur 1 terrain") != std::string::npos);
    CHECK(log.find("effekte 9 musik") != std::string::npos);
}

// RST-5969: without the files of the game it ends and names them, instead of running on a black screen.
void refuse_empty_folder() {
    const std::string exe = built_restta();
    if (!restta::platform::file_exists(exe)) SKIP("restta is not built");
    const std::string dir = restta::platform::exe_dir() + "no-game-run/";
    REQUIRE(restta::platform::make_dir(dir));
    REQUIRE(restta::platform::make_dir(dir + "units"));
    restta::platform::ChildPipe child;
    REQUIRE(child.start({exe, "--background", "--data", dir, "--frames", "60"}, dir + "out.txt"));
    CHECK_EQ(finish_game(child), 1);
    std::ifstream file(restta::platform::exe_dir() + "restta.log", std::ios::binary);
    const std::string log((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    CHECK(log.find("Missing: Locale, missions") != std::string::npos);
}

void end_at_the_time_limit() {
    const std::string dir = test::temp_dir("child-limit");
#ifdef _WIN32
    const std::vector<std::string> endless{"ping", "-n", "30", "127.0.0.1"};
    const std::vector<std::string> failing{"where", "restta-no-such-program"};  // exit code 1
#else
    const std::vector<std::string> endless{"sleep", "30"};
    const std::vector<std::string> failing{"sh", "-c", "exit 1"};
#endif
    restta::platform::ChildPipe child;
    REQUIRE(child.start(endless, dir + "out.txt"));
    const auto from = std::chrono::steady_clock::now();
    CHECK_EQ(child.finish(500), -2);
    CHECK(std::chrono::steady_clock::now() - from < std::chrono::seconds(5));
    CHECK_EQ(child.finish(), -1);  // nothing runs any more
    REQUIRE(child.start(failing, dir + "out.txt"));
    CHECK_EQ(child.finish(5000), 1);
}

}  // namespace

TEST("platform: a child that does not end is ended at the time limit") {
    end_at_the_time_limit();
}

TEST("platform: the built restta refuses a folder without the game") {
    refuse_empty_folder();
}

TEST("platform: the built restta keeps a changed option over a restart") {
    keep_options();
}

TEST("platform: the built restta draws the portraits of the platoon setup") {
    show_portraits();
}

#if defined(_WIN32)
TEST("platform: Windows window reaches mission C1M1A") {
    reach_mission();
}
#elif defined(__APPLE__)
TEST("platform: macOS window reaches mission C1M1A") {
    reach_mission();
}
#else
TEST("platform: Linux window reaches mission C1M1A") {
    reach_mission();
}
#endif
