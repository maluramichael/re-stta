// Kleine Leser der Sequenzdateien für die Datentests von C1M4 und C1M5, umgesetzt in test_c1m4_sse.cpp.
#pragma once

#include "core/math.h"

#include <optional>
#include <string_view>

namespace restta::test_c1m45 {

// Die Datei führt die Kamera: Komponente "Camera" mit einem Befehl "1 1" (Befehl 1, Wert 1).
bool sse_camera_on(std::string_view data);
// Lage des ersten Lageschlüssels "P<n>=Zeit ... x y z" der Komponente, in m (Datei: cm).
std::optional<vec3> sse_position(std::string_view data, std::string_view name);

}  // namespace restta::test_c1m45
