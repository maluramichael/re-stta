// Saves of the last green autopilot run (app/route_states.h) and the switches on top of the environment.
#include "test.h"

#include "app/route_host.h"
#include "app/route_states.h"
#include "core/files.h"

#include <string>

using restta::app::RouteStates;

namespace {

void write_slot(const std::string& dir, int slot, const std::string& text) {
    restta::files::FileSystem fs(dir);
    CHECK(fs.write_text("platoons/sg" + std::to_string(slot) + ".plt", text));
}

std::string read_slot(const std::string& dir, int slot) {
    const restta::files::FileSystem fs(dir);
    return fs.read_text("platoons/sg" + std::to_string(slot) + ".plt").value_or("");
}

}  // namespace

TEST("app: RouteStates, a kept state survives the reuse of its slot") {
    const std::string dir = test::temp_dir("route_states");
    RouteStates run(dir, 1);
    write_slot(dir, 2, "after 02");
    CHECK_EQ(run.store("02_b", 2), std::string());
    write_slot(dir, 2, "after 12");
    CHECK_EQ(run.store("12_c", 2), std::string());
    // Not green yet: another run finds nothing.
    CHECK(RouteStates(dir, 1).load("02_b", 2).find("kein Stand") != std::string::npos);
    CHECK_EQ(run.keep(), std::string());

    RouteStates later(dir, 1);
    CHECK_EQ(later.load("02_b", 2), std::string());
    CHECK_EQ(read_slot(dir, 2), std::string("after 02"));
    CHECK_EQ(later.load("12_c", 2), std::string());
    CHECK_EQ(read_slot(dir, 2), std::string("after 12"));
    // Other seeds have their own states.
    CHECK(!RouteStates(dir, 2).load("02_b", 2).empty());
    CHECK(!RouteStates(dir, std::nullopt).load("02_b", 2).empty());
}

TEST("app: RouteStates, a run that never got green leaves the old states alone") {
    const std::string dir = test::temp_dir("route_states_red");
    RouteStates green(dir, 1);
    write_slot(dir, 1, "green");
    CHECK_EQ(green.store("01_a", 1), std::string());
    CHECK_EQ(green.keep(), std::string());
    RouteStates red(dir, 1);
    write_slot(dir, 1, "red");
    CHECK_EQ(red.store("01_a", 1), std::string());
    CHECK_EQ(RouteStates(dir, 1).load("01_a", 1), std::string());
    CHECK_EQ(read_slot(dir, 1), std::string("green"));
}

TEST("app: RouteStates, bad sections and slots, missing save") {
    const std::string dir = test::temp_dir("route_states_bad");
    RouteStates s(dir, 1);
    CHECK(!s.store("../x", 1).empty());
    CHECK(!s.load("../x", 1).empty());
    CHECK(!s.store("01_a", 0).empty());
    CHECK(!s.store("01_a", 11).empty());
    CHECK(!s.store("01_a", 1).empty());  // no save there
}

TEST("app: route_options, the switches choose the sections") {
    restta::app::CommandLine cl;
    cl.autopilot_from = "03";
    cl.autopilot_to = "04";
    const auto o = restta::app::route_options(cl);
    CHECK_EQ(o.from, std::string("03"));
    CHECK_EQ(o.to, std::string("04"));
}
