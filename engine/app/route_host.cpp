// Routen laden (app/route_host.h).
#include "app/route_host.h"

#include "core/files.h"
#include "platform/platform.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string_view>

namespace restta::app {

namespace {

constexpr std::string_view kExtension = ".route";

// Ganze Datei auf einmal (Routen sind klein).
bool read_file(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !in.bad();
}

bool has_extension(std::string_view name) {
    return name.size() > kExtension.size() && files::iequals(name.substr(name.size() - kExtension.size()), kExtension);
}

std::string file_name_of(const std::string& path) {
    const size_t sep = path.find_last_of("/\\");
    return sep == std::string::npos ? path : path.substr(sep + 1);
}

std::string stem_of(const std::string& name) {
    return name.substr(0, name.size() - kExtension.size());
}

std::string with_sep(std::string dir) {
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') dir += '/';
    return dir;
}

std::string env_text(const char* name) {
    const char* v = std::getenv(name);
    return v ? v : "";
}

void read_source(const std::string& path, std::vector<route::Source>& sources, std::vector<route::Error>& errors) {
    const std::string name = file_name_of(path);
    route::Source src;
    src.name = stem_of(name);
    if (!read_file(path, src.text))
        errors.push_back({name, "Datei nicht lesbar: " + path});
    else
        sources.push_back(std::move(src));
}

}  // namespace

bool is_route_path(const std::string& path) {
    return has_extension(file_name_of(path)) || platform::path_kind(path) == platform::PathKind::Dir;
}

route::Options route_options_from_environment() {
    route::Options o;
    o.from = env_text(kPlayFromEnv);
    o.to = env_text(kPlayToEnv);
    const std::string probe = env_text(kPlayProbeGapsEnv);
    o.probe_gaps = !probe.empty() && probe != "0";
    return o;
}

route::Options route_options(const CommandLine& command_line) {
    route::Options o = route_options_from_environment();
    if (!command_line.autopilot_from.empty()) o.from = command_line.autopilot_from;
    if (!command_line.autopilot_to.empty()) o.to = command_line.autopilot_to;
    return o;
}

route::Plan load_route(const std::string& path, const route::Options& options) {
    std::vector<route::Source> sources;
    std::vector<route::Error> errors;
    if (platform::path_kind(path) == platform::PathKind::Dir) {
        std::vector<platform::DirEntry> entries;
        if (!platform::list_dir(path, entries)) errors.push_back({"route", "Ordner nicht lesbar: " + path});
        for (const platform::DirEntry& e : entries)
            if (!e.is_dir && has_extension(e.name)) read_source(with_sep(path) + e.name, sources, errors);
    } else {
        read_source(path, sources, errors);
    }
    route::Plan plan = route::make_plan(sources, options);
    plan.errors.insert(plan.errors.begin(), errors.begin(), errors.end());
    if (!plan.errors.empty()) {
        plan.script.clear();
        plan.sections.clear();
    }
    return plan;
}

}  // namespace restta::app
