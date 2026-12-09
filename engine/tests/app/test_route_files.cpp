// Alle Routen unter tests/playthrough/ (Handbuch 30: "Keine Route kann schummeln"): der Leser nimmt jede an, ohne
// Spieldaten, also auch in der CI. Mit RESTTA_ROUTE_DUMP=<Datei> schreibt der Test die Übersetzung dorthin (Trockenlauf
// ohne Spielinstanz; RESTTA_PLAY_FROM, RESTTA_PLAY_TO und RESTTA_PLAY_PROBE_GAPS wirken wie im Spiel).
#include "test.h"

#include "app/route.h"
#include "app/route_host.h"
#include "platform/platform.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace route = restta::app::route;

namespace {

// Ordner tests/playthrough: RESTTA_PLAYTHROUGH, sonst vom Pfad dieser Datei aus (engine/tests/app/ liegt im Repo).
std::string playthrough_dir() {
    if (const char* env = std::getenv("RESTTA_PLAYTHROUGH"); env && *env) return env;
    std::string here = __FILE__;
    std::replace(here.begin(), here.end(), '\\', '/');
    const size_t at = here.rfind("/engine/tests/app/");
    if (at == std::string::npos) return {};
    return here.substr(0, at) + "/tests/playthrough";
}

std::vector<std::string> route_files(const std::string& dir) {
    std::vector<restta::platform::DirEntry> entries;
    std::vector<std::string> out;
    if (!restta::platform::list_dir(dir, entries)) return out;
    for (const restta::platform::DirEntry& e : entries)
        if (!e.is_dir && e.name.size() > 6 && e.name.compare(e.name.size() - 6, 6, ".route") == 0)
            out.push_back(e.name);
    std::sort(out.begin(), out.end());
    return out;
}

std::string read_all(const std::string& path) {
    std::string out;
    if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
        char buf[4096];
        size_t n = 0;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
        std::fclose(f);
    }
    return out;
}

void report(const route::Plan& plan, const std::string& what) {
    for (const route::Error& e : plan.errors) test::fail(__FILE__, __LINE__, what + ": " + e.text());
}

// Alle Routen eines Ordners lesen und prüfen (jede für sich, alle zusammen, jeder Abschnitt als Einstieg).
void check_directory(const std::string& dir) {
    REQUIRE(!dir.empty());
    const std::vector<std::string> files = route_files(dir);
    // Ein leerer oder fehlender Ordner wäre sonst still grün (die CI hat keine Spieldaten, aber diese Dateien).
    REQUIRE(!files.empty());

    std::vector<route::Source> sources;
    for (const std::string& f : files) {
        route::Source src;
        src.name = f.substr(0, f.size() - 6);
        src.text = read_all(dir + "/" + f);
        CHECK(!src.text.empty());
        CHECK(route::valid_section_name(src.name));
        // Jede Datei für sich: ein Fehler nennt die Datei.
        report(route::make_plan({src}, {}), f);
        sources.push_back(std::move(src));
    }
    // Alle zusammen, einmal wie im Lauf und einmal mit der Probe der Lücken.
    route::Options probe;
    probe.probe_gaps = true;
    for (const route::Options& o : {route::Options{}, probe}) {
        const route::Plan plan = route::make_plan(sources, o);
        report(plan, "alle Routen");
        CHECK(plan.ok());
        CHECK(!plan.script.empty());
        CHECK(!plan.sections.empty());
    }
    // Jeder Abschnitt ist als Einstieg und als Ende wählbar.
    for (const route::Source& src : sources) {
        route::Options o;
        o.from = src.name;
        o.to = src.name;
        report(route::make_plan(sources, o), "nur " + src.name);
    }
}

}  // namespace

TEST("app: Routen, alle Dateien unter tests/playthrough werden gelesen, keine abgewiesen") {
    check_directory(playthrough_dir());
}

TEST("app: Routen, die Trainingsroute unter tests/playthrough/training wird gelesen, keine abgewiesen") {
    check_directory(playthrough_dir() + "/training");
}

TEST("app: Routen, Trockenübersetzung der Routen als Text (RESTTA_ROUTE_DUMP)") {
    const char* dump = std::getenv("RESTTA_ROUTE_DUMP");
    if (!dump || !*dump) SKIP("RESTTA_ROUTE_DUMP nicht gesetzt");
    const route::Plan plan = restta::app::load_route(playthrough_dir(), restta::app::route_options_from_environment());
    report(plan, "Route");
    REQUIRE(plan.ok());
    std::FILE* f = std::fopen(dump, "wb");
    REQUIRE(f != nullptr);
    const std::string text = plan.text();
    std::fwrite(text.data(), 1, text.size(), f);
    std::fprintf(stderr, "  Route: %zu Abschnitte, %s%s%s\n", plan.sections.size(), plan.helps.summary().c_str(),
                 plan.gap.empty() ? "" : ", Lücke ", plan.gap.c_str());
    std::fclose(f);
}
