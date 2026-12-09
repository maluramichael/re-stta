// Datentests der Missionsskripte von Kapitel 2 und 3: Tabellen gegen die Exe und die Dateien der Installation, Wegnetz
// eines Levels (zu test_chapter_host.h; anonymer Namensraum aus demselben Grund).
#pragma once

#include "test.h"

#include "core/files.h"
#include "dialogue_check.h"
#include "exe_image.h"
#include "mission/scripts/chapter_script.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace {

namespace chaptertest {

namespace mission = restta::mission;
namespace files = restta::files;
namespace nav = restta::nav;

// Die Datei führt die Kamera: Komponente "Camera" bzw. "CAM" mit Befehl 1 und Wert 1, wie die Tests von C1M4 und C1M1C
// (13.34 b).
inline bool sse_camera_on(std::string_view text) {
    bool camera = false;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (!line.empty() && line.front() == '[') {
            camera = false;
        } else if (line.substr(0, 5) == "Name=") {
            camera = line.substr(5) == "Camera" || line.substr(5) == "CAM";
        } else if (camera && !line.empty() && line.front() == 'N') {
            const size_t eq = line.find('=');
            if (eq != std::string_view::npos && line.substr(eq + 1) == "1 1") return true;
        }
        pos = end + 1;
    }
    return false;
}

// Dialogtabelle gegen die Exe: erste 24 Byte, Ende {-1, -1, 0} nach lines Zeilen.
inline void check_dialogues(const test::ExeImage& exe, std::span<const mission::scripts::ChapterDialogue> table) {
    for (const mission::scripts::ChapterDialogue& d : table)
        restta::test_mission::check_dialogue_entry(exe, d.address, d.def, d.lines);
}

// Sequenzen: Pfad in der Exe (nur Nvidia-Stand), Datei unter export/sse, Kamera wie in der Datei.
inline void check_sequences(const std::string& dir, std::span<const mission::scripts::ChapterSequence> table) {
    const files::FileSystem fs(dir);
    const test::ExeImage exe(dir);
    for (const mission::scripts::ChapterSequence& s : table) {
        if (exe.is_nvidia()) CHECK_EQ(exe.cstring(s.address), std::string(s.path));
        CHECK(files::iequals(s.path.substr(0, 11), "export/sse/"));
        const auto text = fs.read_text(s.path);
        REQUIRE(text.has_value());
        CHECK_EQ(sse_camera_on(*text), s.camera);
    }
}

// Beides; die Dialoge nur mit der Exe des Nvidia-Stands.
inline void check_tables(const std::string& dir, std::span<const mission::scripts::ChapterDialogue> dialogues,
                         std::span<const mission::scripts::ChapterSequence> sequences) {
    check_sequences(dir, sequences);
    const test::ExeImage exe(dir);
    if (exe.is_nvidia()) check_dialogues(exe, dialogues);
}

// Zeichenketten der Exe an ihren Adressen.
inline void check_strings(const test::ExeImage& exe,
                          std::initializer_list<std::pair<uint32_t, std::string_view>> strings) {
    for (const auto& [address, text] : strings) CHECK_EQ(exe.cstring(address), std::string(text));
}

// Wegnetz eines Levels der Installation ("c3m1").
inline nav::NavMesh load_mesh(const std::string& dir, std::string_view level) {
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, level);
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    return built.take();
}

}  // namespace chaptertest

}  // namespace
