// Leseregeln der MSVC-CRT, wo Dateiformate davon abhängen (sscanf, fopen "rt").
//
// Vorbild ist die statisch gelinkte CRT (Visual C++ 6) in StarshipTroopers.exe: Einlesekern crt_input_54fe69
// 0x54fe69 (hinter sscanf 0x54d6d9), Zahlentext zu 12-Byte-Wert 0x55768d, Ziffern 0x558271, Zehnerpotenzen 0x5588f1
// mit Multiplikation 0x5586d1, Umwandlung in float 0x556ca9/0x556e2b. Gegenprobe: msvcrt.dll (gleiche Herkunft) per
// Differenztest in engine/tests/data/test_scan.cpp.
//
// Gemeinsame Regeln aller scan_*-Funktionen:
// - in wird nur bei Erfolg weitergeschoben (bis hinter das letzte gelesene Zeichen), bei false bleibt es unverändert.
// - Ein Nullbyte beendet die Eingabe wie das Ende eines C-Strings bei sscanf.
// - Leerraum ist isspace der CRT im Gebietsschema "C": ' ', \t, \n, \v, \f, \r (nicht 0x1a, nicht 0xa0).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace restta::data {

bool crt_isspace(char c);
// Leerraum am Anfang überspringen (wie ein Leerzeichen im Format).
void skip_space(std::string_view& in);
// Genau dieses Zeichen (wie ein Literal im Format, ohne Leerraum davor).
bool scan_literal(std::string_view& in, char c);

// %d: Leerraum, ein Vorzeichen, mindestens eine Ziffer. Überlauf ohne Fehler: Bitmuster mod 2^32 bei jeder Länge
// (0x54fe69 rechnet in uint32). Beispiel: "3758161984" ergibt 0xE0010040, "99999999999" ergibt 0x4876E7FF.
bool scan_i32_wrap(std::string_view& in, uint32_t& out);
// Dasselbe als int32 (gleiches Bitmuster).
bool scan_i32(std::string_view& in, int32_t& out);

// %f: Leerraum, Vorzeichen, Ziffern, '.', Ziffern, 'e'/'E' nur nach mindestens einer Ziffer (auch ohne
// Exponentziffern verbraucht: "1e" liest 2 Zeichen), Vorzeichen, Ziffern. Kein inf, nan, Hex-Gleitkomma, immer '.'.
// Rundung wie die CRT des Originals, nicht IEEE-korrekt (siehe scan.cpp, ORIGINAL).
bool scan_float(std::string_view& in, float& out);

// "%[^"]" mit den umschließenden Anführungszeichen des Formats "\"%[^\"]\"": in muss mit '"' beginnen (kein
// Leerraum davor), dann mindestens ein Zeichen. Fehlt das schließende Anführungszeichen (Textende), zählt die
// Zuweisung wie bei sscanf trotzdem: true, in ist danach leer.
bool scan_quoted(std::string_view& in, std::string& out);

// %s: Leerraum, dann alles bis zum nächsten Leerraum (mindestens ein Zeichen).
bool scan_word(std::string_view& in, std::string& out);

// Textmodus der CRT beim Lesen ("rt", "r"): "\r\n" wird "\n", ein einzelnes '\r' bleibt, 0x1a beendet die Datei.
std::string text_mode(std::string_view raw);

namespace detail {

// Rundung bei der Umwandlung des 12-Byte-Werts in float.
// Original: wie 0x556b4e der Exe. Rundet auf, wenn das erste weggelassene Bit gesetzt ist und unterhalb des Bits
//   danach noch etwas gesetzt ist (0x556aaf prüft erst ab Rundungsbit + 2). "33554435" ergibt darum 0x4c000000.
// Msvcrt: wie msvcrt.dll (Windows 11): prüft ab Rundungsbit + 1. "33554435" ergibt 0x4c000001.
// Beide runden einen genauen Gleichstand ab (zur Null hin), nicht zur geraden Zahl.
enum class FloatRounding { Original, Msvcrt };

bool scan_float(std::string_view& in, float& out, FloatRounding rounding);
// Zahlentext, wie %f ihn sammelt ("-", Ziffern, ".", Ziffern, "e", "-", Ziffern), als float-Bitmuster.
uint32_t float_bits_from_text(std::string_view text, FloatRounding rounding);

}  // namespace detail

}  // namespace restta::data
