// Tontabellen der Exe (audio/sound_tables.h).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000, PE-Zeitstempel 0x3bdd24e3), Abschnitt .data.
// Erzeugt mit einem Skript, das die Tabellen über die Abschnittstabelle ausliest (nicht im Repo); Prüfung jeder Zeile
// in tests/audio/test_sound_tables.cpp gegen die Exe der Installation.
//
// Effekttabelle 0x597c78 bis 0x59e1f8: 812 Einträge zu 0x20 Byte (in zwei Teilen, audio/sound_effect_parts.h).
//   +0x00 char* Pfad, +0x04 u32 Modus, +0x08 u32 Ladegruppen-Maske, +0x0c bis +0x1c in der Exe 0 (Spalten der
//   sounddef.txt, zur Laufzeit von sound_init_4f3ab0 0x4f3ab0 gefüllt; stehen in audio/sound_def.h).
//   Gelesen von sound_effect_path_4f4170 0x4f4170 (Pfad), sound_effect_load_4f42d0 0x4f42d0 (Modus),
//   sound_table_597c80_by_mask_4f4550 0x4f4550 und sample_free_by_mask_4f4590 0x4f4590 (Maske; Schleife von 0x597c80
//   bis unter 0x59e200 in Schritten von 0x20, also 812 Einträge).
//   Modi: 0x2000 (331x), 0x1000 (433x), 0x1002 (44x), 0x2002 (4x). Maske: Bits 2 bis 29, Briefings 0.
// Musiktabelle 0x59e218 bis 0x59e5f8: 31 Einträge zu 0x20 Byte, Eintrag 30 ganz 0.
//   +0x00 char* Pfad, +0x04 u32 Modus, +0x08 u32 Stromart (Bits 0..1), +0x0c Priorität und +0x10 Grundlautstärke
//   in der Exe 0 (0x4f3ab0 setzt beide für die Einträge 0 bis 29 auf 255). Gelesen von music_path_4f4260 0x4f4260 und
//   sound_stream_open_4f50f0 0x4f50f0.
// Sprachgruppen 0x5a3398: zehn Zeiger (u32) auf Tabellen zu 68 Einträgen à 0x20 Byte, Aufbau wie die Effekttabelle;
//   +0x08 bis +0x1c in der Exe 0. Gelesen von sound_path_from_table_4f41e0 0x4f41e0 und voice_samples_load_4f45d0
//   0x4f45d0. Die Tabellen liegen lückenlos hintereinander ab 0x59e5f8 (Gruppen 0, 1, 3 bis 9); Gruppe 2 zeigt auf
//   0x5bb818 im BSS (keine Daten in der Datei, zur Laufzeit gefüllt, offen). Hier nur die Einträge mit Pfad.
//
// Pfade in der Schreibweise der Exe; die Dateischicht sucht ohne Groß-/Kleinschreibung.
#include "audio/sound_tables.h"

#include "audio/sound_def.h"
#include "audio/sound_effect_parts.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>

namespace restta::audio {

static_assert(kEffectCount == kSoundDefCount, "Effekttabelle und sounddef.txt haben gleich viele Einträge");

namespace {

constexpr std::array<MusicDef, kMusicTableSize> kMusic = {{
    {"Sound/Music/DropshipSequence.wav", 0x2000, 1},  // 0
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 1
    {"Sound/Music/GameOver.wav", 0x2002, 1},          // 2
    {"Sound/Music/C1 PM.wav", 0x2002, 1},             // 3
    {"Sound/Music/C2 PM.wav", 0x2002, 1},             // 4
    {"Sound/Music/C3 PM.wav", 0x2002, 1},             // 5
    {"Sound/Music/Genric theme.wav", 0x2002, 1},      // 6
    {"Sound/Music/TroopersChase.wav", 0x2002, 1},     // 7
    {"Sound/Music/Victory.wav", 0x2002, 1},           // 8
    {"Sound/Music/endgame.wav", 0x2000, 1},           // 9
    {"Sound/Music/Battle Track1.wav", 0x2002, 1},     // 10
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 11
    {"Sound/Music/Ambient track2.wav", 0x2002, 1},    // 12
    {"Sound/Music/Battle Track2.wav", 0x2002, 1},     // 13
    {"Sound/Music/Battle Track1.wav", 0x2002, 1},     // 14
    {"Sound/Music/Battle Track4.wav", 0x2002, 1},     // 15
    {"Sound/Music/Battle Track3.wav", 0x2002, 1},     // 16
    {"Sound/Music/Ambient track3.wav", 0x2002, 1},    // 17
    {"Sound/Music/Bug ambient.wav", 0x2002, 1},       // 18
    {"Sound/Music/Ambient track3.wav", 0x2002, 1},    // 19
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 20
    {"Sound/Music/Battle Track3.wav", 0x2002, 1},     // 21
    {"Sound/Music/Ambient track2.wav", 0x2002, 1},    // 22
    {"Sound/Music/Battle Track4.wav", 0x2002, 1},     // 23
    {"Sound/Music/Bug ambient.wav", 0x2002, 1},       // 24
    {"Sound/Music/Ambient track1.wav", 0x2002, 1},    // 25
    {"Sound/Music/Battle Track3.wav", 0x2002, 1},     // 26
    {"Sound/Music/Battle Track2.wav", 0x2002, 1},     // 27
    {"Sound/Music/Bug ambient.wav", 0x2002, 1},       // 28
    {"Sound/Music/c3m7_battle.wav", 0x2002, 1},       // 29
    {{}, 0x0, 0},                                     // 30
}};

// Gruppe 0: Tabelle 0x59e5f8 (Zeiger 0x5a3398), 58 Einträge mit Pfad.
constexpr std::array<VoiceDef, 58> kVoice0 = {{
    {0, "sound/profiles/generic toughguy/event01.wav", 0x2000},
    {1, "sound/profiles/generic toughguy/event01b.wav", 0x2000},
    {2, "sound/profiles/generic toughguy/event02.wav", 0x2000},
    {3, "sound/profiles/generic toughguy/event02b.wav", 0x2000},
    {4, "sound/profiles/generic toughguy/event03.wav", 0x2000},
    {5, "sound/profiles/generic toughguy/event03b.wav", 0x2000},
    {6, "sound/profiles/generic toughguy/event04.wav", 0x2000},
    {7, "sound/profiles/generic toughguy/event04b.wav", 0x2000},
    {8, "sound/profiles/generic toughguy/event05.wav", 0x2000},
    {9, "sound/profiles/generic toughguy/event05b.wav", 0x2000},
    {10, "sound/profiles/generic toughguy/event06.wav", 0x2000},
    {11, "sound/profiles/generic toughguy/event06b.wav", 0x2000},
    {12, "sound/profiles/generic toughguy/event07.wav", 0x2000},
    {13, "sound/profiles/generic toughguy/event07b.wav", 0x2000},
    {14, "sound/profiles/generic toughguy/event08.wav", 0x2000},
    {15, "sound/profiles/generic toughguy/event08b.wav", 0x2000},
    {16, "sound/profiles/generic toughguy/event09.wav", 0x2000},
    {17, "sound/profiles/generic toughguy/event09b.wav", 0x2000},
    {18, "sound/profiles/generic toughguy/event10.wav", 0x2000},
    {19, "sound/profiles/generic toughguy/event10b.wav", 0x2000},
    {20, "sound/profiles/generic toughguy/event11.wav", 0x2000},
    {21, "sound/profiles/generic toughguy/event11b.wav", 0x2000},
    {22, "sound/profiles/generic toughguy/event12.wav", 0x2000},
    {23, "sound/profiles/generic toughguy/event12b.wav", 0x2000},
    {24, "sound/profiles/generic toughguy/event13.wav", 0x2000},
    {25, "sound/profiles/generic toughguy/event13b.wav", 0x2000},
    {26, "sound/profiles/generic toughguy/event14.wav", 0x2000},
    {27, "sound/profiles/generic toughguy/event17.wav", 0x2000},
    {28, "sound/profiles/generic toughguy/event17b.wav", 0x2000},
    {29, "sound/profiles/generic toughguy/event19.wav", 0x2000},
    {30, "sound/profiles/generic toughguy/event20.wav", 0x2000},
    {31, "sound/profiles/generic toughguy/event21.wav", 0x2000},
    {32, "sound/profiles/generic toughguy/event21b.wav", 0x2000},
    {33, "sound/profiles/generic toughguy/event23.wav", 0x2000},
    {34, "sound/profiles/generic toughguy/event25.wav", 0x2000},
    {35, "sound/profiles/generic toughguy/event27.wav", 0x2000},
    {36, "sound/profiles/generic toughguy/event28.wav", 0x2000},
    {37, "sound/profiles/generic toughguy/event29.wav", 0x2000},
    {38, "sound/profiles/generic toughguy/event30.wav", 0x2000},
    {39, "sound/profiles/generic toughguy/event31.wav", 0x2000},
    {40, "sound/profiles/generic toughguy/event32.wav", 0x2000},
    {41, "sound/profiles/generic toughguy/event33.wav", 0x2000},
    {42, "sound/profiles/generic toughguy/event35.wav", 0x2000},
    {43, "sound/profiles/generic toughguy/event36.wav", 0x2000},
    {44, "sound/profiles/generic toughguy/event38.wav", 0x2000},
    {45, "sound/profiles/generic toughguy/event40a.wav", 0x2000},
    {46, "sound/profiles/generic toughguy/event40b.wav", 0x2000},
    {47, "sound/profiles/generic toughguy/event40c.wav", 0x2000},
    {48, "sound/profiles/generic/Mscream1.wav", 0x2000},
    {49, "sound/profiles/generic/Mscream2.wav", 0x2000},
    {50, "sound/profiles/generic/Mscream3.wav", 0x2000},
    {51, "sound/profiles/generic/Mscream4.wav", 0x2000},
    {52, "sound/profiles/generic/Mscream5.wav", 0x2000},
    {53, "sound/profiles/generic/Mscream6.wav", 0x2000},
    {54, "sound/profiles/generic/Mscream7.wav", 0x2000},
    {55, "sound/profiles/generic/Mscream8.wav", 0x2000},
    {56, "sound/profiles/generic/Mscream9.wav", 0x2000},
    {57, "sound/profiles/generic/Mscream10.wav", 0x2000},
}};

// Gruppe 1: Tabelle 0x59ee98 (Zeiger 0x5a339c), 58 Einträge mit Pfad.
constexpr std::array<VoiceDef, 58> kVoice1 = {{
    {0, "sound/profiles/generic hardgal/event01.wav", 0x2000},
    {1, "sound/profiles/generic hardgal/event01b.wav", 0x2000},
    {2, "sound/profiles/generic hardgal/event02.wav", 0x2000},
    {3, "sound/profiles/generic hardgal/event02b.wav", 0x2000},
    {4, "sound/profiles/generic hardgal/event03.wav", 0x2000},
    {5, "sound/profiles/generic hardgal/event03b.wav", 0x2000},
    {6, "sound/profiles/generic hardgal/event04.wav", 0x2000},
    {7, "sound/profiles/generic hardgal/event04b.wav", 0x2000},
    {8, "sound/profiles/generic hardgal/event05.wav", 0x2000},
    {9, "sound/profiles/generic hardgal/event05b.wav", 0x2000},
    {10, "sound/profiles/generic hardgal/event06.wav", 0x2000},
    {11, "sound/profiles/generic hardgal/event06b.wav", 0x2000},
    {12, "sound/profiles/generic hardgal/event07.wav", 0x2000},
    {13, "sound/profiles/generic hardgal/event07b.wav", 0x2000},
    {14, "sound/profiles/generic hardgal/event08.wav", 0x2000},
    {15, "sound/profiles/generic hardgal/event08b.wav", 0x2000},
    {16, "sound/profiles/generic hardgal/event09.wav", 0x2000},
    {17, "sound/profiles/generic hardgal/event09b.wav", 0x2000},
    {18, "sound/profiles/generic hardgal/event10.wav", 0x2000},
    {19, "sound/profiles/generic hardgal/event10b.wav", 0x2000},
    {20, "sound/profiles/generic hardgal/event11.wav", 0x2000},
    {21, "sound/profiles/generic hardgal/event11b.wav", 0x2000},
    {22, "sound/profiles/generic hardgal/event12.wav", 0x2000},
    {23, "sound/profiles/generic hardgal/event12b.wav", 0x2000},
    {24, "sound/profiles/generic hardgal/event13.wav", 0x2000},
    {25, "sound/profiles/generic hardgal/event13b.wav", 0x2000},
    {26, "sound/profiles/generic hardgal/event14.wav", 0x2000},
    {27, "sound/profiles/generic hardgal/event17.wav", 0x2000},
    {28, "sound/profiles/generic hardgal/event17b.wav", 0x2000},
    {29, "sound/profiles/generic hardgal/event19.wav", 0x2000},
    {30, "sound/profiles/generic hardgal/event20.wav", 0x2000},
    {31, "sound/profiles/generic hardgal/event21.wav", 0x2000},
    {32, "sound/profiles/generic hardgal/event21b.wav", 0x2000},
    {33, "sound/profiles/generic hardgal/event23.wav", 0x2000},
    {34, "sound/profiles/generic hardgal/event25.wav", 0x2000},
    {35, "sound/profiles/generic hardgal/event27.wav", 0x2000},
    {36, "sound/profiles/generic hardgal/event28.wav", 0x2000},
    {37, "sound/profiles/generic hardgal/event29.wav", 0x2000},
    {38, "sound/profiles/generic hardgal/event30.wav", 0x2000},
    {39, "sound/profiles/generic hardgal/event31.wav", 0x2000},
    {40, "sound/profiles/generic hardgal/event32.wav", 0x2000},
    {41, "sound/profiles/generic hardgal/event33.wav", 0x2000},
    {42, "sound/profiles/generic hardgal/event35.wav", 0x2000},
    {43, "sound/profiles/generic hardgal/event36.wav", 0x2000},
    {44, "sound/profiles/generic hardgal/event38.wav", 0x2000},
    {45, "sound/profiles/generic hardgal/event40a.wav", 0x2000},
    {46, "sound/profiles/generic hardgal/event40b.wav", 0x2000},
    {47, "sound/profiles/generic hardgal/event40c.wav", 0x2000},
    {48, "sound/profiles/generic/Fscream1.wav", 0x2000},
    {49, "sound/profiles/generic/Fscream2.wav", 0x2000},
    {50, "sound/profiles/generic/Fscream3.wav", 0x2000},
    {51, "sound/profiles/generic/Fscream4.wav", 0x2000},
    {52, "sound/profiles/generic/Fscream5.wav", 0x2000},
    {53, "sound/profiles/generic/Fscream6.wav", 0x2000},
    {54, "sound/profiles/generic/Fscream1.wav", 0x2000},
    {55, "sound/profiles/generic/Fscream2.wav", 0x2000},
    {56, "sound/profiles/generic/Fscream3.wav", 0x2000},
    {57, "sound/profiles/generic/Fscream4.wav", 0x2000},
}};

// Gruppe 3: Tabelle 0x59f738 (Zeiger 0x5a33a4), 6 Einträge mit Pfad.
constexpr std::array<VoiceDef, 6> kVoice3 = {{
    {0, "sound/profiles/generic characters/MB event01.wav", 0x2000},
    {2, "sound/profiles/generic characters/MB event01.wav", 0x2000},
    {6, "sound/profiles/generic characters/MB event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/MB event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/MB event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/MB event04.wav", 0x2000},
}};

// Gruppe 4: Tabelle 0x59ffd8 (Zeiger 0x5a33a8), 6 Einträge mit Pfad.
constexpr std::array<VoiceDef, 6> kVoice4 = {{
    {0, "sound/profiles/generic characters/CC event01.wav", 0x2000},
    {2, "sound/profiles/generic characters/CC event01.wav", 0x2000},
    {6, "sound/profiles/generic characters/CC event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/CC event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/CC event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/CC event04.wav", 0x2000},
}};

// Gruppe 5: Tabelle 0x5a0878 (Zeiger 0x5a33ac), 6 Einträge mit Pfad.
constexpr std::array<VoiceDef, 6> kVoice5 = {{
    {0, "sound/profiles/generic characters/MM event01.wav", 0x2000},
    {2, "sound/profiles/generic characters/MM event01.wav", 0x2000},
    {6, "sound/profiles/generic characters/MM event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/MM event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/MM event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/MM event04.wav", 0x2000},
}};

// Gruppe 6: Tabelle 0x5a1118 (Zeiger 0x5a33b0), 15 Einträge mit Pfad.
constexpr std::array<VoiceDef, 15> kVoice6 = {{
    {0, "sound/profiles/generic characters/ED event01a.wav", 0x2000},
    {2, "sound/profiles/generic characters/ED event01b.wav", 0x2000},
    {6, "sound/profiles/generic characters/ED event02.wav", 0x2000},
    {8, "sound/profiles/generic characters/ED event02.wav", 0x2000},
    {14, "sound/profiles/generic characters/ED event03.wav", 0x2000},
    {16, "sound/profiles/generic characters/ED event04.wav", 0x2000},
    {58, "Sound/Profiles/ensigns/D retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/D retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/D medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/D retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/D Lt dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/D Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/D time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/D miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/D retclear.wav", 0x2000},
}};

// Gruppe 7: Tabelle 0x5a19b8 (Zeiger 0x5a33b4), 9 Einträge mit Pfad.
constexpr std::array<VoiceDef, 9> kVoice7 = {{
    {58, "Sound/Profiles/ensigns/K retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/K retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/K medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/K retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/K Lt dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/K Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/K time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/K miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/K retclear.wav", 0x2000},
}};

// Gruppe 8: Tabelle 0x5a2258 (Zeiger 0x5a33b8), 10 Einträge mit Pfad.
constexpr std::array<VoiceDef, 10> kVoice8 = {{
    {58, "Sound/Profiles/ensigns/B retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/B retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/B medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/B retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/B Lt dead.wav", 0x2000},
    {63, "Sound/Profiles/ensigns/B Maj dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/B Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/B time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/B miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/B retclear.wav", 0x2000},
}};

// Gruppe 9: Tabelle 0x5a2af8 (Zeiger 0x5a33bc), 10 Einträge mit Pfad.
constexpr std::array<VoiceDef, 10> kVoice9 = {{
    {58, "Sound/Profiles/ensigns/I retapp.wav", 0x2000},
    {59, "Sound/Profiles/ensigns/I retdis.wav", 0x2000},
    {60, "Sound/Profiles/ensigns/I medapp.wav", 0x2000},
    {61, "Sound/Profiles/ensigns/I retdis.wav", 0x2000},
    {62, "Sound/Profiles/ensigns/I Lt dead.wav", 0x2000},
    {63, "Sound/Profiles/ensigns/I Maj dead.wav", 0x2000},
    {64, "Sound/Profiles/ensigns/I Col dead.wav", 0x2000},
    {65, "Sound/Profiles/ensigns/I time out.wav", 0x2000},
    {66, "Sound/Profiles/ensigns/I miss fail.wav", 0x2000},
    {67, "Sound/Profiles/ensigns/I retclear.wav", 0x2000},
}};

// Gruppe 2: 0x5bb818 im BSS, zur Laufzeit gefüllt (ton-video.md 7.5), hier leer.
constexpr std::array<std::span<const VoiceDef>, kVoiceGroupCount> kVoiceGroups = {
    kVoice0, kVoice1, std::span<const VoiceDef>{}, kVoice3, kVoice4, kVoice5, kVoice6, kVoice7, kVoice8, kVoice9,
};

// Effekttabelle am Stück aus ihren zwei Teilen (sound_effects_missions.cpp, sound_effects_units.cpp).
const std::array<EffectDef, kEffectCount>& effects() {
    static const std::array<EffectDef, kEffectCount> all = [] {
        std::array<EffectDef, kEffectCount> joined{};
        std::copy(mission_effects.begin(), mission_effects.end(), joined.begin());
        std::copy(unit_effects.begin(), unit_effects.end(), joined.begin() + kMissionEffectCount);
        return joined;
    }();
    return all;
}

char lower(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

}  // namespace

std::span<const EffectDef> effect_table() {
    return effects();
}

const EffectDef* effect_def(int id) {
    if (id < 0 || id >= kEffectCount) return nullptr;
    return &effects()[static_cast<size_t>(id)];
}

std::span<const MusicDef> music_table() {
    return kMusic;
}

const MusicDef* music_def(int track) {
    if (track < 0 || track >= kMusicTableSize) return nullptr;
    return &kMusic[static_cast<size_t>(track)];
}

std::span<const VoiceDef> voice_group(int group) {
    if (group < 0 || group >= kVoiceGroupCount) return {};
    return kVoiceGroups[static_cast<size_t>(group)];
}

std::string_view voice_path(int group, int entry) {
    for (const VoiceDef& v : voice_group(group))
        if (v.entry == entry) return v.path;
    return {};
}

std::string localized_sound_path(std::string_view path, std::string_view language_ext) {
    // _splitpath: Ordner bis einschließlich des letzten '/' oder '\', Endung ab dem letzten '.' im Dateinamen.
    const size_t slash = path.find_last_of("/\\");
    const size_t name_at = slash == std::string_view::npos ? 0 : slash + 1;
    size_t dot = path.rfind('.');
    if (dot == std::string_view::npos || dot < name_at) dot = path.size();
    std::string out(path.substr(0, dot));
    out += '_';  // 0x561040
    out += language_ext;
    out += path.substr(dot);
    return out;
}

bool wants_localized_sound(std::string_view language_ext) {
    if (language_ext.empty()) return false;
    constexpr std::string_view kEnglish = "eng";
    if (language_ext.size() != kEnglish.size()) return true;
    for (size_t i = 0; i < kEnglish.size(); ++i)
        if (lower(language_ext[i]) != kEnglish[i]) return true;
    return false;
}

int sound_rate_for_quality(int quality) {
    if (quality == 0) return 22050;  // ABWEICHUNG: Original 22000 (0x4f3ab0), übliche Geräterate stattdessen
    if (quality == 2) return 48000;
    return 44100;
}

}  // namespace restta::audio
