// Prüfungen der Datentests von Kapitel 1 gegen die Dateien der Installation: Kamera der Sequenzdateien und die Pfade
// und Zonen, die das Skript auf dem Siegweg schickt. Anonymer Namensraum wie test_c1_run.h.
#pragma once

#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "nav/nav_mesh.h"

#include <string>
#include <string_view>
#include <vector>

namespace {

namespace c1test {

// Hat eine Komponente den Befehl 1 (Zeile "N<k>C<j>=1 ...", Kamera der Sequenz)?
inline bool sequence_has_camera(const std::string& text) {
    bool camera = false;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        const std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        const size_t eq = line.find('=');
        if (line.size() < 4 || line[0] != 'N' || eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);  // "N<k>C<j>"
        const size_t c = key.find('C');
        if (c == std::string::npos || c < 2 || key[1] < '0' || key[1] > '9') continue;
        if (line.compare(eq + 1, 2, "1 ") == 0) camera = true;
    }
    return camera;
}

// Komponente "Camera" mit dem Befehl "N0C0=1 1".
inline bool camera_component_on(const std::string& text) {
    size_t c = text.find("Name=Camera\r\n");
    if (c == std::string::npos) c = text.find("Name=Camera\n");
    if (c == std::string::npos) return false;
    const size_t end = text.find("[C", c);
    const std::string comp = text.substr(c, end == std::string::npos ? std::string::npos : end - c);
    return comp.find("N0C0=1 1") != std::string::npos;
}

// Kamera jeder Sequenz der Tabelle wie in ihrer Datei; eine fehlende Datei ist ein Fehler.
template <class Table>
void check_sequence_cameras(const restta::files::FileSystem& fs, const Table& table) {
    for (const auto& q : table) {
        const auto text = fs.read_text(q.path);
        if (!text) {
            test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + std::string(q.path));
            continue;
        }
        CHECK_EQ(camera_component_on(*text) ? restta::game::kSequenceCamera : 0, q.flags);
    }
}

struct WinPaths {
    int starts = 0;  // SequenceStart
    int zones = 0;   // RetrievalZone
};

// Jeder Pfad aus SequenceStart liegt unter export/sse/, jede Notiz aus RetrievalZone im Wegnetz.
inline WinPaths check_win_paths(const restta::files::FileSystem& fs, const restta::nav::NavMesh& mesh,
                                const std::vector<restta::game::GameEvent>& seen) {
    WinPaths n;
    for (const restta::game::GameEvent& e : seen) {
        if (e.kind == restta::game::EventKind::SequenceStart) {
            ++n.starts;
            CHECK(restta::files::iequals(std::string_view(e.text).substr(0, 11), "Export/SSE/"));
            if (!fs.exists(e.text)) test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + e.text);
        } else if (e.kind == restta::game::EventKind::RetrievalZone) {
            ++n.zones;
            if (mesh.find_by_note(e.text) == restta::nav::kNoIndex)
                test::fail(__FILE__, __LINE__, "kein Knoten " + e.text);
        }
    }
    return n;
}

}  // namespace c1test

}  // namespace
