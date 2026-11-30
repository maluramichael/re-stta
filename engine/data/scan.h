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

// %c: genau ein Zeichen, ohne Leerraum zu überspringen.
bool scan_char(std::string_view& in, char& out);

// Nur noch Leerraum (oder ein Nullbyte) übrig.
bool at_end(std::string_view in);

// Textmodus der CRT beim Lesen ("rt", "r"): "\r\n" wird "\n", ein einzelnes '\r' bleibt, 0x1a beendet die Datei.
std::string text_mode(std::string_view raw);

// Ein sscanf-Aufruf Schritt für Schritt: jede Methode ist ein Teil des Formats, in Reihenfolge des Formats gerufen.
// Einziger Weg der Engine, Formate der Original-CRT nachzulesen (Entscheidung docs/engine/architektur.md 9); Parser
// bauen keinen eigenen Zahlenleser.
//
//   " %c %d %d ( %f , %f ) "  ->  Scanner s(zeile); s.space().chr(c).i32(a).i32(b).space().literal('(').f32(x)
//                                     .space().literal(',').f32(y).space().literal(')');  if (s.fields() == 5) ...
//
// - Nach dem ersten Fehlschlag tun alle weiteren Schritte nichts (sscanf hört dort auf).
// - fields() zählt die gelungenen Zuweisungen; result() ist der Rückgabewert von sscanf: -1, wenn die Eingabe vor
//   der ersten Zuweisung zu Ende war (crt_input_54fe69, error_return mit EOF), sonst fields().
// - input_end(): der Fehlschlag geschah am Ende der Eingabe (nach Leerraum bzw. nach einem Vorzeichen oder Punkt
//   ohne Ziffer kam nichts mehr), nicht an einem unpassenden Zeichen.
class Scanner {
public:
    explicit Scanner(std::string_view in) : in_(in) {}

    Scanner& space();                       // Leerraum im Format: beliebig viel Leerraum, auch keiner
    Scanner& literal(char c);               // Zeichen im Format (ohne Leerraum davor)
    Scanner& literal(std::string_view s);   // mehrere Zeichen im Format
    Scanner& chr(char& out);                // %c
    Scanner& i32(int32_t& out);             // %d (Überlauf modulo 2^32 wie scan_i32_wrap)
    Scanner& u32_wrap(uint32_t& out);       // %d als Bitmuster (Flagspalten über int32)
    Scanner& f32(float& out);               // %f (Rundung des Originals)
    Scanner& word(std::string& out);        // %s
    Scanner& quoted(std::string& out);      // "\"%[^\"]\""

    int fields() const { return fields_; }
    bool failed() const { return failed_; }
    bool input_end() const { return input_end_; }
    int result() const { return input_end_ && fields_ == 0 ? -1 : fields_; }
    std::string_view rest() const { return in_; }   // noch nicht gelesener Text
    bool at_end() const { return data::at_end(in_); }

private:
    // Fehlschlag merken. skip_chars: was die Umwandlung vor der ersten Ziffer verbraucht ("+" ein Vorzeichen,
    // "." ein Punkt), danach entscheidet das Textende über input_end().
    void fail(std::string_view skip_chars);
    bool done(bool ok, std::string_view skip_chars);

    std::string_view in_;
    int fields_ = 0;
    bool failed_ = false;
    bool input_end_ = false;
};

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
