// Parameter der Toneffekte aus sound/sounddef.txt (docs/engine/ton-video.md 2.3, Paket T2).
//
// Datei: INI-Abschnitt [SoundEffectRunTimeBindingData] mit Zeilen File<n>=<prio>,<vol>,<min>,<max>,<anzahl>   ;<NAME>.
// Lesen im Original (sound_init_4f3ab0 0x4f3ab0): für n = 0, 1, ... GetPrivateProfileStringA(Abschnitt 0x585fd0,
// "File%d" 0x585ff0, "", Puffer 0x400, Pfad 0x586038) und sscanf(Puffer, "%d,%d,%f,%f,%d" 0x585fc0) in die Felder
// +0x0c bis +0x1c der Effekttabelle 0x597c78 (Einträge zu 0x20 Byte). Der Kommentar ";NAME" bleibt im Wert stehen und
// stört sscanf nicht. Die Schleife endet nach dem Eintrag, dessen Ende an 0x59e210 stößt: genau 812 Einträge.
//
// Fehlerbedingung von parse_sounddef: Error, wenn der Abschnitt fehlt oder kein einziger Eintrag alle fünf Zahlen
// liefert. Sonst immer kSoundDefCount Einträge; fehlende und kaputte Zeilen bekommen die Vorgaben von EffectParams
// und eine Diagnostic (Kennungen siehe sound_def.cpp).
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace restta::audio {

// Einträge der Effekttabelle 0x597c78: (0x59e210 - 0x18 - 0x597c78) / 0x20 = 0x32c = 812 (Abbruchbedingung der
// Leseschleife in 0x4f3ab0; ebenso groß sind die Zähler 0x5b92b0 und die Samples 0x5ba074). Index = Effekt-ID.
inline constexpr int kSoundDefCount = 812;

inline constexpr std::string_view kSoundDefPath = "sound/sounddef.txt";                  // 0x586038
inline constexpr std::string_view kSoundDefSection = "SoundEffectRunTimeBindingData";     // 0x585fd0
inline constexpr std::string_view kSoundDefKeyPrefix = "File";                            // "File%d" 0x585ff0

// Ein Eintrag; Felder in der Reihenfolge der Spalten. Die Zahlen bleiben roh wie im Original (keine Klemme), Regeln
// über Bereiche gehören dem Nutzer (SoundSystem).
// Vorgaben für fehlende oder kaputte Zeilen (ABWEICHUNG, das Original bricht dann die Ton-Initialisierung ab):
// Priorität 128 (Mitte von 0..255, vermutet die FMOD-Vorgabe), volle Grundlautstärke, 2D (Reichweite 0: kein
// Ausschluss, keine 3D-Pflege), praktisch unbegrenzte Instanzen wie bei 390 Einträgen der Installation.
struct EffectParams {
    int32_t priority = 128;         // Spalte 1, %d, Tabelle +0x0c
    int32_t volume = 255;           // Spalte 2, %d, +0x10, 0..255
    float min_distance = 1.0f;      // Spalte 3, %f, +0x14
    float max_distance = 0.0f;      // Spalte 4, %f, +0x18; 0: kein Ausschluss, keine 3D-Pflege
    int32_t max_instances = 10000;  // Spalte 5, %d, +0x1c; Höchstzahl gleichzeitiger Instanzen
    std::string name;               // Text nach dem ersten ';' im Wert, getrimmt (z.B. "BUTTON_CLICK1"); leer ohne ';'
    bool from_file = false;         // alle fünf Zahlen aus der Datei gelesen (false: Vorgaben)
};

struct SoundDefTable {
    std::vector<EffectParams> effects;  // immer kSoundDefCount Einträge, Index = Effekt-ID
    int read_count = 0;                 // Einträge mit from_file

    int size() const { return static_cast<int>(effects.size()); }
    // Eintrag id; außerhalb 0..size()-1 die Vorgaben (das Original prüft id < 812 in 0x4f42d0).
    const EffectParams& at(int id) const;
};

// text: Inhalt von sound/sounddef.txt (Bytes wie gelesen, CRLF oder LF).
Result<SoundDefTable> parse_sounddef(std::string_view text, Diagnostics* diag = nullptr);

// sound/sounddef.txt über die Dateischicht. Error zusätzlich, wenn die Datei fehlt.
Result<SoundDefTable> load_sounddef(const files::FileSystem& fs, Diagnostics* diag = nullptr);

}  // namespace restta::audio
