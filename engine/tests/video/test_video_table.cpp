// Videotabelle (video/video_table.h): Datentest gegen die Exe (docs/engine/architektur.md 15) und gegen die Dateien
// der Installation.
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "video/video_table.h"

#include <cstdint>
#include <string>

using namespace restta;

TEST("video: Videotabelle hat drei Filme") {
    REQUIRE(video::intro_movies().size() == static_cast<size_t>(video::kIntroMovieCount));
    for (const std::string_view p : video::intro_movies()) {
        CHECK(p.starts_with("FMV/"));
        CHECK(p.ends_with(".avi"));
    }
}

TEST("video: Videotabelle gleich der Exe (0x58cf04)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    constexpr uint32_t kTable = 0x58cf04;
    for (int i = 0; i < video::kIntroMovieCount; ++i) {
        const uint32_t ptr = exe.u32(kTable + 4u * static_cast<uint32_t>(i));
        CHECK_EQ(exe.cstring(ptr), std::string(video::intro_movies()[static_cast<size_t>(i)]));
    }
}

TEST("video: Filme der Videotabelle liegen in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const std::string_view p : video::intro_movies()) CHECK(fs.exists(p));
}
