// Bildschirmfoto für den Startschalter --shot (app/command_line.h): die logische Spielfläche Pixel für Pixel über
// einen Leser (in der Engine Renderer::read_logical_pixel, Rückpuffer nach Renderer::end_frame und vor dem swap),
// gespeichert als PNG über assets/png.h (einziger PNG-Schreiber, architektur.md 7).
//
// Ohne Renderer und ohne Fenster testbar: der Leser ist eine Funktion, geschrieben wird über die Dateischicht.
// Gespeichert wird RGB ohne Alpha: Der Alphakanal des Rückpuffers sagt nichts über das Bild (er hängt an den
// Mischarten der letzten Zeichenaufrufe) und machte das PNG in Bildbetrachtern stellenweise durchsichtig.
#pragma once

#include "render/types.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace restta::app {

// Farbe des logischen Pixels (x, y), y von oben, als 0xAARRGGBB.
using PixelReader = std::function<render::Argb(int x, int y)>;

// RGB-Bytes der Fläche w x h, Zeilen von oben. Leer bei w oder h unter 1 oder ohne Leser.
std::vector<uint8_t> capture_rgb(int w, int h, const PixelReader& read);

// Dateiname des Fotos von Bild frame: "restta_shot_<frame>.png".
std::string shot_file_name(uint64_t frame);

// Bild als RGB-Bytes (width * height * 3, Zeile für Zeile von oben).
struct RgbView {
    int width = 0, height = 0;
    std::span<const uint8_t> rgb;
};

// Schreibt image als PNG unter shot_file_name(frame) in den nativen Ordner dir. Rückgabe: nativer Pfad der Datei, leer
// bei Fehler (falsche Größe, Ordner nicht beschreibbar).
std::string write_shot(const std::string& dir, uint64_t frame, const RgbView& image);

// Seit der Debug-Schnittstelle (3.12.): bytes an einen nativen Pfad schreiben, fehlende Ordner davor werden angelegt
// (alle Ebenen). Geschrieben wird erst nach path.tmp und dann umbenannt, damit Leser nie eine halbe Datei sehen.
bool write_native_file(const std::string& native_path, std::span<const uint8_t> bytes);
// Ganze Datei an einem nativen Pfad (Skript der Debug-Schnittstelle, Aufzeichnung, --platoon); leer, wenn sie sich
// nicht öffnen lässt.
std::optional<std::string> read_native_file(const std::string& native_path);
// PNG (RGB, w x h) an einen nativen Pfad (Befehl shot); false bei falscher Größe oder Schreibfehler.
bool write_png_file(const std::string& native_path, int w, int h, std::span<const uint8_t> rgb);

}  // namespace restta::app
