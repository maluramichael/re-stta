// B2D-Dokument ("; Blue Tongue 2D file"): Texturen [T<n>], Rahmen [F<n>] mit Kopf D=, Bildern B<n>= und Knöpfen
// PB<n>=. Nur Daten; Bedeutung der Knöpfe, Layout und Zeichnen gehören der Oberfläche (ui), Texturkennungen dem
// Texturregister (gfx). Entscheidung docs/engine/architektur.md 12: Daten in assets, nicht in ui.
//
// Belege: Lader fn_53a030 (0x53a030, Texturen und Bilder), named_node_load_ini_53a460 (0x53a460, ein Rahmen nach
// Namen), b2d_ini_load_404e50 (0x404e50, Knöpfe in einem zweiten Durchlauf); docs/engine/grafik-assets.md 2.5,
// docs/engine/oberflaeche.md 2.2. Gelesen wird über data::Ini (Semantik von GetPrivateProfileStringA), Felder über
// data::Scanner (sscanf der Original-CRT).
//
// Regeln des Originals, die parse_b2d nachbildet:
// - Folgen T0, T1, ... / F0, F1, ... / B0, B1, ... / PB0, PB1, ... enden am ersten fehlenden Index. Fehlend heißt wie
// bei
//   GetPrivateProfileStringA: Schlüssel fehlt oder Wert leer (Rückgabe 0). Die T-Folge hängt am Schlüssel F, nicht am
//   Abschnitt; ein [T<n>] ohne F= beendet sie.
// - Feldzahl wie sscanf: D "%[^"]" %d %d (0x560c28) braucht 3, B (0x5acffc) 13, PB (0x560c00) 7 Zuweisungen. Weitere
//   Felder dahinter stören nicht. Falsche Feldzahl bei D beendet alle Rahmen, bei B nur die Bilder dieses Rahmens, bei
//   PB nur dessen Knöpfe (eigener Durchlauf in 0x404e50).
// - Wertpuffer: F 0x104, D/B/PB 0x400 Byte (Wert auf 0x103 bzw. 0x3ff Zeichen gekürzt).
// - UId per GetPrivateProfileIntA mit Vorgabe -1; ein Texturverweis gilt nur bei UId >= 0 (owner_entry_add_539d80).
//
// Fehlerbedingung von parse_b2d: weder eine Textur ([T0] mit F) noch ein lesbarer Rahmen ([F0] mit D und 3 Feldern).
// Alles andere (abgebrochene Folgen, übergangene Indizes, unbekannte UId, gekürzte Werte) sind Diagnostics.
#pragma once

#include "core/result.h"

#include <string>
#include <string_view>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::assets {

// [T<n>]: F= Pfad (wie in der Datei, relativ zum Ordner der .b2d), UId= Kennung, auf die die Bilder verweisen. Die
// UId ist nicht der Abschnittsindex (common.b2d: [T0] hat UId=9).
struct B2dTexture {
    int index = 0;     // n aus [T<n>]
    int uid = -1;      // Vorgabe -1 wie GetPrivateProfileIntA in fn_53a030
    std::string path;  // Wert von F= ohne Anführungszeichen, z.B. ".\Textures\font.ppm"
};

// B<n>= "Name" tex id x y w h sx sy u v du dv (Knotenfelder in fn_53a030).
struct B2dBitmap {
    std::string name;          // frei; bei Schriften das Zeichen als Dezimalzahl
    int texture_uid = -1;      // Feld 0, +0x1c; -1 ohne Textur (Rechteck, z.B. Textfeld)
    int id = 0;                // Feld 1, +0x08: Zeichencode bei Schriften, 100/101/102 bei Knopfrahmen, sonst frei
    int x = 0, y = 0;          // Felder 2, 3, +0x0c/+0x10: linke obere Ecke im Rahmen
    int w = 0, h = 0;          // Felder 4, 5, +0x14/+0x18: Größe in Bildschirmpixeln, bei Schriften Vorschub = w
    int src_x = 0, src_y = 0;  // Felder 6, 7: Pixel in der Textur (Werkzeugangabe), vom Original verworfen
    float u = 0, v = 0;        // Felder 8, 9, +0x20/+0x24: linke obere Ecke in UV (v = 0 ist die erste Dateizeile)
    float du = 0, dv = 0;      // Felder 10, 11, +0x28/+0x2c: Ausdehnung in UV
};

// PB<n>= "Steuername" "Rahmen" wert x y w h (0x404e50, Unterknoten list_subnode_create_404d60).
struct B2dButton {
    std::string control;  // Steuername, über die Namenstabelle des Bildschirms zur Knopfkennung (0x4051e0)
    std::string frame;    // Rahmen mit den Zustandsbildern 100/101/102; " " = unsichtbarer Knopf
    int value = 0;        // +0x08, in allen 285 Knöpfen der Installation 0
    int x = 0, y = 0;     // linke obere Ecke relativ zum Rahmenursprung
    int w = 0, h = 0;
    bool invisible() const { return frame == " "; }
};

struct B2dFrame {
    int index = 0;     // n aus [F<n>]
    std::string name;  // D= "Name" Breite Höhe; Namen mit Leerzeichen kommen vor ("text blocks")
    int width = 0, height = 0;
    std::vector<B2dBitmap> bitmaps;  // Dateireihenfolge
    std::vector<B2dButton> buttons;  // Dateireihenfolge

    // Bild mit dieser Kennung wie list_58_find_next_by_key_539f20 (0x539f20, Suche ab Listenanfang).
    // ORIGINAL: list_58_new_node_539e90 (0x539e90) hängt neue Bilder vorn an die Liste; die Liste steht also
    // umgekehrt zur Datei, und bei doppelter Kennung gewinnt das letzte Bild der Datei (Test in test_b2d.cpp).
    const B2dBitmap* find_id(int id) const;
};

struct B2dDocument {
    std::string path;                  // Spielpfad der .b2d (load_b2d), leer nach parse_b2d
    std::vector<B2dTexture> textures;  // Dateireihenfolge (owner_entry_add_539d80 hängt hinten an)
    std::vector<B2dFrame> frames;      // Dateireihenfolge (named_node_add_539e00 hängt hinten an)

    // Ohne Groß-/Kleinschreibung (list_4_find_by_name_539ed0, _stricmp), erster Treffer der Datei.
    const B2dFrame* find_frame(std::string_view name) const;
    // Erste Textur mit dieser UId (list_c_find_c_539d40); nullptr bei uid < 0, weil das Original dafür keine
    // Texturkennung anlegt (0x539d80) und das Bild dann nicht zeichnet.
    const B2dTexture* find_texture(int uid) const;
    // Texturpfad als Spielpfad (b2d_resolve_path mit path); leer, wenn path leer ist.
    std::string texture_path(const B2dTexture& t) const;
};

Result<B2dDocument> parse_b2d(std::string_view text, Diagnostics* diag = nullptr);
// Liest b2d_path über die Dateischicht und setzt B2dDocument::path. Fehler: Datei fehlt oder parse_b2d scheitert.
Result<B2dDocument> load_b2d(const files::FileSystem& fs, std::string_view b2d_path, Diagnostics* diag = nullptr);

// Texturpfad relativ zum Ordner der .b2d als vereinheitlichten Spielpfad (files::normalize):
// ("fonts/Fonts_eng.b2d", ".\Textures\font.ppm") -> "fonts/Textures/font.ppm",
// ("game/game.b2d", "..\INTERFACE\textures\x.ppm") -> "INTERFACE/textures/x.ppm".
// Beleg: fn_53a030 setzt das Arbeitsverzeichnis auf den Ordner der Datei und macht den Pfad mit
// working_dir_copy_533c60 (0x533c60) absolut (genaue Regel vermutet _fullpath, grafik-assets.md 7 Frage 9). Ein
// Pfad mit Laufwerksbuchstaben oder führendem Trenner bleibt unabhängig vom Ordner (nur vereinheitlicht).
std::string b2d_resolve_path(std::string_view b2d_path, std::string_view texture_path);

}  // namespace restta::assets
