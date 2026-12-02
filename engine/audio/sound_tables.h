// Tontabellen der Exe (Entscheidung 13.1, docs/engine/architektur.md 15; docs/engine/ton-video.md 2.4, 2.5):
// Effekttabelle 0x597c78, Musiktabelle 0x59e218, Sprachgruppen 0x5a3398. Keine Datei der Installation enthält diese
// Daten; die Engine liest die Original-Exe nie, die Einträge stehen als constexpr-Daten in audio/sound_tables.cpp.
// Prüfung: tests/audio/test_sound_tables.cpp gegen die Exe (test::ExeImage) und gegen die Dateien der Installation.
//
// Dazu die Pfadbildung des Originals (ton-video.md 2.5) und Kenngrößen aus sound_init_4f3ab0 0x4f3ab0, die
// SoundSystem und Engine brauchen.
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace restta::audio {

// Modus-Bits (Tabellen +0x04, unverändert an FSOUND_Sample_LoadWav bzw. FSOUND_Stream_OpenWav). Die Wirkung ist im
// Code belegt (sound_effect_load_4f42d0 0x4f42d0, sound_sample_play_4f4910 0x4f4910); die FMOD-Namen
// FSOUND_LOOP_NORMAL, FSOUND_HW3D, FSOUND_2D sind Annahme nach dem FMOD-3-Header.
inline constexpr uint32_t kModeLoop = 0x2;           // ganzes Sample bzw. Stück endlos
inline constexpr uint32_t kModePositional = 0x1000;  // positionierter Ton: Abstände und Priorität aus sounddef.txt
inline constexpr uint32_t kModeFlat = 0x2000;        // 2D

// Stromart der Musiktabelle (+0x08, Bits 0..1, sound_stream_open_4f50f0 0x4f50f0).
inline constexpr uint32_t kStreamWav = 1;   // FSOUND_Stream_OpenWav
inline constexpr uint32_t kStreamMpeg = 2;  // FSOUND_Stream_OpenMpeg, in der Tabelle nicht benutzt

// Effekttabelle 0x597c78: 812 Einträge zu 0x20 Byte, Index = Effekt-ID = File<n> der sounddef.txt.
// +0x00 Pfad, +0x04 Modus, +0x08 Ladegruppen-Maske; +0x0c bis +0x1c füllt 0x4f3ab0 aus sounddef.txt (in der Exe 0).
struct EffectDef {
    std::string_view path;   // relativ zum Spielordner, Schreibweise der Exe
    uint32_t mode = 0;       // kModeFlat, kModePositional, je mit oder ohne kModeLoop
    uint32_t load_mask = 0;  // sound_table_597c80_by_mask_4f4550 und sample_free_by_mask_4f4590 prüfen & maske
};
inline constexpr int kEffectCount = 812;

// Musiktabelle 0x59e218: 31 Einträge zu 0x20 Byte, Eintrag 30 leer. +0x00 Pfad (schon mit "Sound/Music/"; das
// Original setzt in music_path_4f4260 0x4f4260 nur den CD-Ordner 0x5bb040 davor), +0x04 Modus, +0x08 Stromart;
// +0x0c Priorität und +0x10 Grundlautstärke setzt 0x4f3ab0 auf 255 (in der Exe 0).
struct MusicDef {
    std::string_view path;     // leer: kein Stück
    uint32_t mode = 0;         // kModeFlat mit kModeLoop, außer 0 DropshipSequence und 9 endgame (einmal)
    uint32_t stream_kind = 0;  // kStreamWav bei allen belegten Einträgen
    bool empty() const { return path.empty(); }
};
inline constexpr int kMusicTableSize = 31;
// Stromplätze 0x5bae2c (Kanal) und 0x5baeb0 (Strom), je 30; die Schleifen in 0x4f3ab0 und
// sound_stream_close_all_4f5230 0x4f5230 laufen über 30. Spielbar sind darum die Stücke 0..29.
inline constexpr int kMusicSlots = 30;

// Sprachgruppen 0x5a3398: zehn Zeiger auf Tabellen zu 68 (0x44) Einträgen à 0x20 Byte, Aufbau wie die Effekttabelle
// (+0x00 Pfad, +0x04 Modus; +0x0c bis +0x1c setzt 0x4f3ab0 auf 240, 220, 0, 0, 3). Hier stehen nur die Einträge mit
// Pfad, mit ihrem Index in der Tabelle.
struct VoiceDef {
    int entry = 0;  // 0..67, Index in der Gruppentabelle
    std::string_view path;
    uint32_t mode = 0;  // überall kModeFlat
};
inline constexpr int kVoiceGroupCount = 10;
inline constexpr int kVoiceEntries = 68;
// Gruppe 2 zeigt auf 0x5bb818 im BSS und wird zur Laufzeit gefüllt; wer sie füllt, ist offen (ton-video.md 7.5).
inline constexpr int kRuntimeVoiceGroup = 2;

// Belegte Nutzer im Front End (Nachbau): Der Front-End-Task entry_22_message_52abf0 0x52abf0 lädt beim Anlegen die
// Effekte mit Maske 8 (sound_table_597c80_by_mask_4f4550) und gibt sie beim Beenden frei (sample_free_by_mask_4f4590);
// das Hauptmenü entry_23_message_529c00 0x529c00 schließt beim Anlegen alle Ströme und spielt Stück 6.
inline constexpr uint32_t kFrontEndLoadMask = 0x8;
inline constexpr int kMainMenuMusic = 6;

std::span<const EffectDef> effect_table();      // kEffectCount Einträge
const EffectDef* effect_def(int id);            // nullptr außerhalb 0..kEffectCount-1
std::span<const MusicDef> music_table();        // kMusicTableSize Einträge
const MusicDef* music_def(int track);           // nullptr außerhalb 0..kMusicTableSize-1
// Einträge mit Pfad der Gruppe, aufsteigend nach entry; Gruppe 2 und Gruppen außerhalb 0..9 leer.
std::span<const VoiceDef> voice_group(int group);
std::string_view voice_path(int group, int entry);  // leer, wenn der Eintrag keinen Pfad hat

// Sprachfassung (ton-video.md 2.5, localized_sound_path in 0x4f42d0, 0x4f45d0): _splitpath, an den Dateinamen
// "_" (0x561040) und die Endung der Sprache hängen, _makepath. "a/b.wav" mit "ger" wird "a/b_ger.wav".
std::string localized_sound_path(std::string_view path, std::string_view language_ext);
// Ob das Original zuerst die Sprachfassung versucht: locale_find_by_ext liefert den Index der Sprache, Englisch hat
// Index 0, also nie für "eng" (Groß-/Kleinschreibung egal) und nie ohne Endung.
bool wants_localized_sound(std::string_view language_ext);

// Mischrate aus der Option +0x20 (0x4f3ab0): 0 -> 22000 Hz, 2 -> 48000 Hz, sonst 44100 Hz.
// ABWEICHUNG: 22000 wird 22050, die übliche Geräterate (ton-video.md 3.9.3).
int sound_rate_for_quality(int quality);

}  // namespace restta::audio
