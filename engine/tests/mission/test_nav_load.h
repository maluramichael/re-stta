// Wegnetz eines Levels der Installation für Tests, die die echten Netze brauchen.
#pragma once

#include "test.h"

#include "core/files.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <string>
#include <string_view>

namespace {

namespace navtest {

// Lädt und baut das Netz von level ("c3m1") aus dem Ordner dir.
inline restta::nav::NavMesh load_mesh(const std::string& dir, std::string_view level) {
    const restta::files::FileSystem fs(dir);
    auto file = restta::nav::load_nav_file(fs, level);
    REQUIRE(file.ok());
    auto built = restta::nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    return built.take();
}

}  // namespace navtest

}  // namespace
