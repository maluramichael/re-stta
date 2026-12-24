// sound/sounddef.txt lesen (Schnittstelle und Belege in audio/sound_def.h).
//
// Kennungen der Diagnosen (nach den Logzeilen des Originals, damit restta.log gegen btlog.log vergleichbar bleibt):
//   "sounddef-missing": Schlüssel fehlt oder Wert leer ("missing entry" 0x585ea8). Aufeinanderfolgende fehlende
//                       Schlüssel ergeben eine Diagnose mit dem Bereich.
//   "sounddef-broken":  sscanf liefert nicht 5 Werte ("Parameters ... are broken" 0x585ef8).
//   "sounddef-extra":   File812 und höher stehen in der Datei; das Original liest sie nie.
// Zeilennummern: data::Ini nennt keine, darum steht in jeder Diagnose line 0 und der Schlüssel im Text.
#include "audio/sound_def.h"

#include "core/text.h"
#include "data/ini.h"
#include "data/scan.h"

#include <string>
#include <utility>

namespace restta::audio {

namespace {

void note(Diagnostics* diag, const char* code, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, code, std::move(text)});
}

std::string key_of(int id) {
    return std::string(kSoundDefKeyPrefix) + std::to_string(id);
}  // sprintf "File%d"

void note_missing(Diagnostics* diag, int first, int last) {
    if (first < 0) return;
    if (first == last)
        note(diag, "sounddef-missing", key_of(first) + " fehlt, Vorgaben");
    else
        note(diag, "sounddef-missing", key_of(first) + " bis " + key_of(last) + " fehlen, Vorgaben");
}

// "File<ziffern>" mit Nummer >= kSoundDefCount (Groß-/Kleinschreibung egal wie bei der Abfrage).
bool is_extra_key(std::string_view key) {
    if (key.size() <= kSoundDefKeyPrefix.size() ||
        !files::iequals(key.substr(0, kSoundDefKeyPrefix.size()), kSoundDefKeyPrefix))
        return false;
    int32_t n = 0;
    return text::parse_int(key.substr(kSoundDefKeyPrefix.size()), n) && n >= kSoundDefCount;
}

// Einen Eintrag "Zahlen;Name" lesen. false, wenn nicht alle fünf Zahlen lesbar sind (Zahlen bleiben Vorgaben).
bool read_effect(const std::string& key, const std::string& value, EffectParams& e, Diagnostics* diag) {
    const size_t semi = value.find(';');
    if (semi != std::string::npos) e.name = std::string(text::trim(std::string_view(value).substr(semi + 1)));

    // "%d,%d,%f,%f,%d" (0x585fc0): %d und %f überspringen Leerraum davor, die Kommas im Format nicht.
    int32_t priority = 0, volume = 0, max_instances = 0;
    float min_distance = 0.0f, max_distance = 0.0f;
    data::Scanner s(value);
    s.i32(priority)
        .literal(',')
        .i32(volume)
        .literal(',')
        .f32(min_distance)
        .literal(',')
        .f32(max_distance)
        .literal(',')
        .i32(max_instances);
    if (s.result() != 5) {
        // ABWEICHUNG: Das Original bricht ab (bt_fatal, sound_init_4f3ab0 liefert 0, darauf liefert game_init
        // 0x401e70 ebenfalls 0, Nachbau src/re/game/init.cpp; das Spiel startet nicht).
        // Hier gilt der ganze Eintrag als fehlend: Vorgaben für alle fünf Zahlen, auch die schon gelesenen.
        note(diag, "sounddef-broken",
             key + "=" + value + ": " + std::to_string(s.result()) + " von 5 Zahlen, Vorgaben");
        return false;
    }
    e.priority = priority;
    e.volume = volume;
    e.min_distance = min_distance;
    e.max_distance = max_distance;
    e.max_instances = max_instances;
    e.from_file = true;
    return true;
}

}  // namespace

const EffectParams& SoundDefTable::at(int id) const {
    static const EffectParams defaults{};
    if (id < 0 || id >= size()) return defaults;
    return effects[static_cast<size_t>(id)];
}

Result<SoundDefTable> parse_sounddef(std::string_view text, Diagnostics* diag) {
    const data::Ini ini = data::Ini::parse(text);
    if (!ini.has_section(kSoundDefSection))
        return Error{"sounddef.txt: Abschnitt [" + std::string(kSoundDefSection) + "] fehlt"};

    SoundDefTable table;
    table.effects.resize(static_cast<size_t>(kSoundDefCount));
    int missing_first = -1;
    int missing_last = -1;
    for (int id = 0; id < kSoundDefCount; ++id) {
        const std::string key = key_of(id);
        // Puffer 0x400 wie im Original: der Wert wird auf 0x3ff Zeichen gekürzt.
        const std::string value = ini.get_string(kSoundDefSection, key, "", 0x400);
        if (value.empty()) {
            // ORIGINAL: GetPrivateProfileStringA liefert für einen leeren Wert wie für einen fehlenden Schlüssel 0,
            // 0x4f3ab0 meldet beides als "missing entry". Test "audio: sounddef leerer Wert fehlt".
            // ABWEICHUNG: Vorgaben statt Abbruch der Ton-Initialisierung.
            if (missing_first < 0) missing_first = id;
            missing_last = id;
            continue;
        }
        note_missing(diag, missing_first, missing_last);
        missing_first = missing_last = -1;

        if (read_effect(key, value, table.effects[static_cast<size_t>(id)], diag)) ++table.read_count;
    }
    note_missing(diag, missing_first, missing_last);

    for (const std::string_view key : ini.keys(kSoundDefSection)) {
        if (is_extra_key(key)) note(diag, "sounddef-extra", std::string(key) + " ignoriert (nur File0 bis File811)");
    }

    if (table.read_count == 0) return Error{"sounddef.txt: kein Eintrag mit fünf Zahlen"};
    return table;
}

Result<SoundDefTable> load_sounddef(const files::FileSystem& fs, Diagnostics* diag) {
    const auto text = fs.read_text(kSoundDefPath);
    if (!text) return Error{std::string(kSoundDefPath) + " fehlt"};
    return parse_sounddef(*text, diag);
}

}  // namespace restta::audio
