// Platzhalter aus der Vorbereitung von Welle 8 (world/sse_file.h). Paket w8-sequenzen ersetzt diese Datei: Leser der
// .sse-Dateien wie scripted_sequence_load_51ad50 und Lage zwischen den Schlüsseln wie die Klasse 0x1f.
#include "world/sse_file.h"

#include "core/files.h"

namespace restta::world {

const SseComponent* SseFile::find(std::string_view component_name) const {
    for (const SseComponent& c : components)
        if (files::iequals(c.name, component_name)) return &c;
    return nullptr;
}

vec3 sse_position_at(const SseComponent& c, double t) {
    // Platzhalter: Lage des letzten Schlüssels bis t (ohne Zwischenwerte).
    vec3 p;
    for (const SsePositionKey& k : c.positions) {
        if (static_cast<double>(k.time) > t) break;
        p = k.position;
    }
    if (c.positions.empty()) return p;
    if (t < static_cast<double>(c.positions.front().time)) return c.positions.front().position;
    return p;
}

Result<SseFile> parse_sse(std::string_view text, Diagnostics* diag) {
    (void)text;
    (void)diag;
    return Error{"Leser der Skriptsequenzen noch nicht umgesetzt (w8-sequenzen)"};
}

Result<SseFile> load_sse(const files::FileSystem& fs, std::string_view path, Diagnostics* diag) {
    (void)fs;
    (void)diag;
    return Error{"Skriptsequenz " + std::string(path) + ": Leser noch nicht umgesetzt (w8-sequenzen)"};
}

}  // namespace restta::world
