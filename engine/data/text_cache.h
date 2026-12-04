// Zwischenspeicher für ganze Textdateien nach Spielpfad (docs/engine/dateien-formate.md 2.10, Skizze 4.2).
//
// Original: find_or_load_by_name_487470 sucht in der Liste 0x5b2450 einen Eintrag (0x118 Byte) mit gleichem Namen
// (strncmp über 0x104 Zeichen, Groß-/Kleinschreibung zählt), sonst liest es die Datei ganz (file_read_all_4872d0) und
// hängt sie vorn ein. Fehlt die Datei, gibt es nullptr zurück und merkt sich nichts. Nutzer: Bug-Löcher
// missions/<m>/bh_<name>.txt (send_300_mission_text_43cf10) und Einheitendateien aus F-Zeilen der placement.txt
// (z.B. ".\MISSIONS\C1M7\Zim_Data.txt"). Freigabe aller Einträge: free_lists_4873d0.
//
// ABWEICHUNG: Schlüssel ist der normalisierte Pfad (files::normalize) in Kleinbuchstaben statt des exakten Namens,
// weil Datendateien die Schreibweise mischen (".\MISSIONS\C1M7\Zim_Data.txt" gegen missions/c1m7/zim_data.txt). So
// liefern beide Schreibweisen denselben Eintrag; im Original wären es zwei Einträge mit gleichem Inhalt.
// ABWEICHUNG: Keine Grenze von 0x104 Zeichen für den Namen (Original: strncpy/strncmp mit 0x104).
//
// Nicht threadsicher, nur im Spielthread nutzen (wie files::FileSystem).
#pragma once

#include "core/files.h"

#include <map>
#include <string>
#include <string_view>

namespace restta::data {

class TextCache {
public:
    explicit TextCache(const files::FileSystem& fs) : fs_(&fs) {}

    // Inhalt der Datei (Bytes unverändert, wie file_read_all_4872d0 sie liest) oder nullptr, wenn sie fehlt.
    // base_dir: Spielpfad eines Ordners, gegen den ein relativer Pfad gilt (z.B. der Ordner einer .b2d bei
    // "..\INTERFACE\..."); leer heißt Spielordner. Der Zeiger bleibt gültig bis clear() oder zum Ende des Caches.
    const std::string* get(std::string_view game_path, std::string_view base_dir = {});

    // Alle Einträge verwerfen (Missionswechsel, wie free_lists_4873d0). Macht alle gelieferten Zeiger ungültig.
    void clear() { entries_.clear(); }

    size_t size() const { return entries_.size(); }

    // Schlüssel eines Pfads: Basis davor, normalisiert ('\' zu '/', "./" und ".." aufgelöst), ASCII klein.
    static std::string key(std::string_view game_path, std::string_view base_dir = {});

private:
    const files::FileSystem* fs_;
    std::map<std::string, std::string> entries_;  // Knoten bleiben beim Einfügen an ihrem Platz
};

}  // namespace restta::data
