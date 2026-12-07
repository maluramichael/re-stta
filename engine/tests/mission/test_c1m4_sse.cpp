// Kleine Leser der Sequenzdateien für die Datentests von C1M4 und C1M5 (test_c1m4.cpp, test_c1m5.cpp). Sie lesen nur,
// was die Tabellen der Skripte belegen; der Leser der Engine (world/sse_file.h) gehört zum Abspieler.
#include "test.h"

#include "core/math.h"
#include "core/text.h"

#include <optional>
#include <string_view>
#include <vector>

namespace restta::test_c1m45 {

namespace {

// Ruft fn(Komponente, Zeile) für jede Zeile hinter "Name=" der Komponente, bis fn false liefert.
template <class Fn>
void for_each_line(std::string_view data, Fn&& fn) {
    text::LineReader lines(data);
    std::string_view component;
    std::string_view line;
    while (lines.next(line)) {
        if (!line.empty() && line.front() == '[')
            component = {};
        else if (line.substr(0, 5) == "Name=")
            component = line.substr(5);
        else if (!fn(component, line))
            return;
    }
}

}  // namespace

// Die Datei führt die Kamera: Komponente "Camera" mit einem Befehl "1 1" (Befehl 1, Wert 1).
bool sse_camera_on(std::string_view data) {
    bool found = false;
    for_each_line(data, [&](std::string_view component, std::string_view line) {
        if (component == "Camera" && !line.empty() && line.front() == 'N') {
            const size_t eq = line.find('=');
            if (eq != std::string_view::npos && line.substr(eq + 1) == "1 1") found = true;
        }
        return !found;
    });
    return found;
}

// Lage des ersten Lageschlüssels "P<n>=Zeit ... x y z" der Komponente, in m (Datei: cm).
std::optional<vec3> sse_position(std::string_view data, std::string_view name) {
    std::optional<vec3> out;
    for_each_line(data, [&](std::string_view component, std::string_view line) {
        if (component != name || line.size() < 2 || line[0] != 'P' || line[1] < '0' || line[1] > '9') return true;
        const std::vector<std::string_view> words = text::split_ws(line);
        if (words.size() < 4) return true;
        vec3 v;
        if (!text::parse_float(words[words.size() - 3], v.x) || !text::parse_float(words[words.size() - 2], v.y) ||
            !text::parse_float(words[words.size() - 1], v.z))
            return true;
        out = v * 0.01f;
        return false;
    });
    return out;
}

}  // namespace restta::test_c1m45
