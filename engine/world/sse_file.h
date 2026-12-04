// Skriptsequenzen export/sse/<level>/*.sse (Vorbereitung Welle 8, architektur.md 7; Umsetzung Paket w8-sequenzen).
//
// Eingefroren seit der Vorbereitung von Welle 8. Format (Textdatei, Kopf "; Blue Tongue Scripted Sequence Compiler
// Version 1.0", 135 Dateien in der Installation, docs/engine/dateien-formate.md 2; im Original gelesen von
// scripted_sequence_load_51ad50 0x51ad50, gespielt von der Klasse 0x1f, angelegt über table_instance_new_1f_51ba50):
//
//   [C<i>]            je Komponente (i ab 0, C0 "Scene Root"), Schlüssel:
//     Name=           Name der Komponente ("Camera", "Dropship04", "Trooper01", "RetBoat02")
//     Target=         nur Kamera: Name der Zielkomponente ("Camera Target")
//     NPK= NRK= NCK=  Zahl der Lageschlüssel, Drehschlüssel und Befehlsschlüssel
//     P<k>=           Lageschlüssel: Zeit und 9 Zahlen, alle in cm (0x51ad50 multipliziert alle neun mit 0.01f,
//                     0x55c31c): Tangente rein, Tangente raus, Lage (belegt in curve_eval_51c5a0: kubische Bézier-Kurve
//                     mit C1 = Lage + Tangente raus · d, C2 = nächste Lage + deren Tangente rein · d, d = Spanne / 3;
//                     c1m2_init.sse: 28915.46 66881.49 1090.59 ist (289.2, 668.8, 10.9) m)
//     R<k>=           Drehschlüssel: Zeit und 8 Zahlen, zwei Quaternionen x y z w; 0x51ad50 negiert x, y, z beider,
//                     die Drehung des Schlüssels ist das zweite (0x51be70 kopiert +0x18 bei lo == hi), das erste
//                     vermutlich die Tangente für squad (quat_squad_obj_51c6b0)
//     N<k>=           Zeit des Befehlsschlüssels k
//     N<k>C<j>=       Befehl j des Schlüssels k: Nummer und Argumente in Anführungszeichen
//                     (7 "Klasse" "Objekt" " ": Objekt anlegen, 8 "Objekt" "Befehl" "Wert": Befehl an ein Objekt,
//                     3 "Name": Komponente an das Objekt der Welt mit dem Namen binden, 1 1 bzw. 1 0: Kamera an bzw.
//                     aus, 9 1: Schleife; belegt in ss_sequence_update_51be70)
//   [Definition]      Name=, Length= (Länge in Zeiteinheiten), NumComponents=
//
// Zeit: 4800 Einheiten je Sekunde, belegt (w8-sequenzen): 0x51ad50 speichert die Länge in s als Length mal 0x55c95c
// (= 1/4800 als float) in +0x2c der Sequenz; ss_sequence_message_51bbc0 zählt je Bild frame_seconds_get mal Rate
// weiter und endet, wenn die Zeit diese Länge erreicht. c1m2_init.sse hat Length=160, also ein Bild zu 30 Hz.
//
// Fehler (architektur.md 9): Error nur, wenn die Datei fehlt oder kein Abschnitt [Definition] mit Length da ist; jede
// übergangene Zeile ist eine Diagnostic. Zahlen über data/scan.h wie das Original (sscanf), wenn das Original sie so
// liest.
#pragma once

#include "core/math.h"
#include "core/result.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::world {

inline constexpr double kSseTicksPerSecond = 4800.0;  // belegt: 0x55c95c = 1/4800 in 0x51ad50, siehe Kopf

struct SsePositionKey {
    uint32_t time = 0;
    vec3 tangent_in;   // in m je Einheit, belegt (curve_eval_51c5a0)
    vec3 tangent_out;  // in m je Einheit, belegt (curve_eval_51c5a0)
    vec3 position;     // in m (Datei in cm, beim Lesen mal 0.01f 0x55c31c, Tangenten ebenso)
};

struct SseRotationKey {
    uint32_t time = 0;
    std::array<float, 8> values{};  // roh, Bedeutung vermutet (zwei Quaternionen)
};

struct SseCommand {
    int op = 0;                      // erste Zahl (1, 3, 7, 8 ...)
    std::vector<std::string> args;   // Argumente ohne Anführungszeichen, cp1252, in Dateireihenfolge
};

struct SseCommandKey {
    uint32_t time = 0;
    std::vector<SseCommand> commands;  // N<k>C0, N<k>C1 ... in Reihenfolge
};

struct SseComponent {
    int index = 0;                     // i aus [C<i>]
    std::string name;
    std::string target;                // Target= (Kamera), leer ohne
    std::vector<SsePositionKey> positions;
    std::vector<SseRotationKey> rotations;
    std::vector<SseCommandKey> commands;
};

struct SseFile {
    std::string name;                  // [Definition] Name= ohne Anführungszeichen
    uint32_t length = 0;               // [Definition] Length=
    std::vector<SseComponent> components;  // nach index

    const SseComponent* find(std::string_view component_name) const;  // ohne Groß-/Kleinschreibung
    double seconds() const { return static_cast<double>(length) / kSseTicksPerSecond; }
};

// Lage einer Komponente zur Zeit t (Zeiteinheiten): zwischen den Schlüsseln wie das Original (linear oder über die
// Tangenten, belegt das Paket), vor dem ersten bzw. nach dem letzten Schlüssel dieser. Ohne Schlüssel: Nullvektor.
vec3 sse_position_at(const SseComponent& c, double t);

Result<SseFile> parse_sse(std::string_view text, Diagnostics* diag = nullptr);
// path: Spielpfad wie im Skript ("Export/SSE/c1m2/DropShip.SSE"), über die Dateischicht ohne Groß-/Kleinschreibung.
Result<SseFile> load_sse(const files::FileSystem& fs, std::string_view path, Diagnostics* diag = nullptr);

}  // namespace restta::world
