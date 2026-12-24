// Sprache des Sprechkopfs im Einsatz (docs/engine/ton-video.md 3.3, 3.4, 3.7; oberflaeche.md 3.8; Paket
// w6-ton-einsatz). Ablauf wie das Feld "TalkingHeadPanel" (Tabelleneintrag 0x20, Rückruf fn_530700 0x530700), Länge
// nach Entscheidung 13.11.
//
// Belegt am Original (0x530700, Nachbau src/re/game/text_w24_12.cpp):
// - Ein Ablauf (STTH_DEF) ist eine Folge von Einträgen zu 12 Byte {Kopf +0x00, Ton +0x04, Beschriftung +0x08}
//   (Nachricht 0x1716: lea edx,[eax+eax*2], Zugriff [ecx+edx*4]). Ein Eintrag mit Kopf -1 beendet den Ablauf und
//   meldet 0x1717(Ablauf, Ton des Abschlusseintrags) an den Besitzer. Die 24 Byte von mission::DialogueDef sind darum
//   eine Zeile und der Abschluss (C1M1A ab 0x57a728: 13 Abläufe {14, 65..78 ohne 70, 908, -1, -1, 0}).
// - Ton +0x04 ist eine Effekt-ID der Effekttabelle 0x597c78, abgespielt über sound_play_dialogue_4f4c30 (Lautstärke
//   Dialog, Bit 0x4 im Kanal), nicht ein Eintrag der Sprachgruppen 0x5a3398 (C1M1A: 65 =
//   Sound/Missions/c1m1/C1m1as1.wav).
// - Kopf +0x00 ist das Bild aus TalkingHeadIcons (table_entry_4aec60 mit +0x34), Beschriftung +0x08 eine Locale-Zeile,
//   die das Feld unter dem Kopf zeichnet (0x530ae0: locale_get_string(+0x44) in Box 2; C1M1A: line908, der Name des
//   Sprechers, kein Untertitel).
// - Start (0x1713): läuft schon ein Ablauf, endet er über 0x530cb0 -> 0x1715 (Lautstärken zurück, Ton stoppen) ohne
//   0x1717; dann SFX und Musik auf 10 % (sound_volumes_reapply_4f5810) und sofort die erste Zeile (0x1716). Es gibt
//   keine Warteschlange zwischen Abläufen, nur die Zeilen eines Ablaufs laufen nacheinander.
// - Zeile: Ton starten, Deckkraft-Ziel +0x3c = 1. Je Bild (Nachricht 8) läuft die Deckkraft +0x38 um
//   frame_seconds / 0,25 (+0x40 = 0x3e800000) auf das Ziel zu. Ende des Tons (0x1413) setzt das Ziel 0; erreicht die
//   Deckkraft dabei 0, folgt die nächste Zeile (0x1716). Nach jeder Zeile blendet der Kopf also 0,25 s aus.
// - Ende (Abschluss): 0x1717 an den Besitzer, dann 0x1715 (sound_apply_volumes_4f5860, sample_stop_4f4c70).
//
// Entscheidung 13.11 (vom Orchestrator gesetzt, Bestätigung offen): Das Ende des Tons kommt hier nicht vom
// Tonkanal, sondern nach der Länge des Samples (Frames durch Rate aus dem WAV-Kopf, aufgerundet auf Ticks der
// Spiel-Uhr), gleich ob ein Tongerät offen ist; ohne Datei nach 3 s. Darauf folgt wie im Original das Ausblenden.
// Ein Dialog mit einer Zeile von n Ticks (n ab 8) endet darum im Tick n + 8 nach dem Start, der Starttick zählt mit
// (bei 30 Hz: 0,25 s sind 7,5 Schritte zu 0,1333, aufgerundet 8). Je Tick läuft erst die Deckkraft, dann das Ende des
// Tons, wie im Original Takt (Nachricht 8) vor dem Zeichnen (sound_3d_update_4f4df0 meldet 0x1413).
//
// Ohne Abhängigkeit von mission und game (architektur.md 2): Die Umsetzung von mission::DialogueDef in SpeechLine und
// die Ereignisse des Einsatzes macht app/mission_audio.
#pragma once

#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "core/files.h"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::audio {

// Eine Zeile eines Sprechkopf-Ablaufs (Eintrag zu 12 Byte, 0x530700).
struct SpeechLine {
    int32_t head = -1;          // +0x00 Bild des Kopfs; -1 beendet den Ablauf
    int32_t effect = -1;        // +0x04 Effekt-ID (0x597c78); beim Abschluss der Wert, den 0x1717 meldet
    int32_t caption_line = -1;  // +0x08 Locale-Zeile der Beschriftung unter dem Kopf
};
inline constexpr int32_t kSpeechEndHead = -1;

inline constexpr int kTickRate = 30;                  // Logik-Takt (architektur.md 4)
inline constexpr double kMissingSpeechSeconds = 3.0;  // Entscheidung 13.11 (Annahme)
inline constexpr float kHeadFadeSeconds = 0.25f;      // 0x530700: +0x40 = 0x3e800000
inline constexpr float kDuckFactor = 0.1f;            // sound_volumes_reapply_4f5810: 0x55c33c

// Länge eines Sprachsamples laut WAV-Kopf (WavInfo::frames(), mit fact begrenzt, und Rate).
struct SpeechLength {
    uint64_t frames = 0;
    int rate = 0;
    double seconds() const { return rate > 0 ? static_cast<double>(frames) / rate : 0.0; }
};
std::optional<SpeechLength> wav_speech_length(std::span<const uint8_t> wav);

// Ticks, bis ein Ton der Länge frames bei rate zu Ende ist: aufgerundet, mindestens 1 (das Ende meldet frühestens der
// nächste Tick). rate <= 0: 0.
int64_t speech_ticks(uint64_t frames, int rate, int tick_rate = kTickRate);
// Dasselbe für eine fehlende Datei (13.11: 3 s).
int64_t missing_speech_ticks(int tick_rate = kTickRate);

// Ausgabe der Sprache. Voice selbst rechnet nur Ticks; diese Schnittstelle liefert Längen und spielt (Tests setzen eine
// Attrappe ein, die Engine SoundSystemSpeech).
class SpeechOutput {
public:
    virtual ~SpeechOutput() = default;
    // Länge des Tons effect aus dem WAV-Kopf; leer, wenn die Datei fehlt oder kaputt ist.
    virtual std::optional<SpeechLength> length(int effect) = 0;
    // Ton starten (sound_play_dialogue_4f4c30); kNoChannel ohne Gerät, ohne Datei oder ohne freien Kanal.
    virtual Channel start(int effect) = 0;
    virtual void stop(Channel channel) = 0;
    // true: SFX und Musik auf 10 % (0x4f5810), false: zurück (0x4f5860).
    virtual void duck(bool on) = 0;

protected:
    SpeechOutput() = default;
    SpeechOutput(const SpeechOutput&) = default;
    SpeechOutput& operator=(const SpeechOutput&) = default;
    SpeechOutput(SpeechOutput&&) = default;
    SpeechOutput& operator=(SpeechOutput&&) = default;
};

// Ende eines Ablaufs (0x1717).
struct VoiceEnd {
    int number = 0;          // Nummer des Aufrufers (Dialog-Nummer des Skripts)
    std::string name;        // Name des Aufrufers ("C1M1A_Dialogue_SS1")
    int32_t end_value = -1;  // +0x04 des Abschlusseintrags (0x1717 zweites Argument; C1M1A immer -1)
    int64_t ticks = 0;       // Ticks seit dem Start (für Log und Debug)
};

class Voice {
public:
    explicit Voice(SpeechOutput& output, int tick_rate = kTickRate);
    ~Voice();
    Voice(const Voice&) = delete;
    Voice& operator=(const Voice&) = delete;
    Voice(Voice&&) = delete;
    Voice& operator=(Voice&&) = delete;

    // Neuer Ablauf (0x1713). lines endet an der ersten Zeile mit Kopf -1 oder am Ende der Spanne (dann wie ein
    // Abschluss mit Wert -1). ORIGINAL: Ein laufender Ablauf endet ohne Meldung (Test "audio: Voice ersetzt ...").
    // Ein Ablauf ohne Zeile endet im nächsten tick().
    void play(int number, std::string name, std::span<const SpeechLine> lines);
    // Abbrechen ohne Ende-Meldung (0x1715): Ton stoppen, Lautstärken zurück.
    void stop();

    // Ein Logiktick (Nachricht 8 des Felds). Danach liefert finished() die in diesem Tick gemeldeten Enden (meist
    // keins oder eins; mehrere nur, wenn zwischen zwei Ticks Abläufe ohne Zeile gestartet wurden).
    void tick();
    const std::vector<VoiceEnd>& finished() const { return finished_; }

    // Zustand für HUD und Debug
    bool active() const { return active_; }
    int number() const { return number_; }
    const std::string& name() const { return name_; }
    // Laufende Zeile (Kopf, Ton, Beschriftung), nullptr ohne Ablauf.
    const SpeechLine* line() const;
    int line_index() const { return index_ - 1; }  // 0-basiert, -1 ohne
    int line_count() const { return static_cast<int>(lines_.size()); }
    float alpha() const { return alpha_; }  // Deckkraft des Kopfs 0..1 (+0x38)
    int64_t speech_ticks_left() const { return speech_left_; }
    int64_t elapsed_ticks() const { return elapsed_; }
    // Ticks bis zur Ende-Meldung, wenn nichts dazwischenkommt (gerechnet wie tick()); 0 ohne Ablauf.
    int64_t remaining_ticks() const;
    Channel channel() const { return channel_; }
    uint64_t finished_count() const { return finished_count_; }
    uint64_t interrupted_count() const { return interrupted_count_; }

private:
    void next_line();  // 0x1716
    void release();    // 0x1715 ohne Meldung
    int64_t line_ticks(const SpeechLine& line);
    float fade_step() const;

    SpeechOutput& out_;
    int tick_rate_;
    bool active_ = false;
    int number_ = 0;
    std::string name_;
    std::vector<SpeechLine> lines_;  // ohne Abschluss
    std::vector<int64_t> ticks_;     // Länge je Zeile in Ticks
    int32_t end_value_ = -1;
    int index_ = 0;                 // nächste Zeile (+0x18)
    Channel channel_ = kNoChannel;  // +0x20
    int64_t speech_left_ = 0;
    float alpha_ = 0.0f;   // +0x38
    float target_ = 0.0f;  // +0x3c
    int64_t elapsed_ = 0;
    bool ducked_ = false;
    std::vector<VoiceEnd> pending_;  // 0x1717 fällig, gemeldet im nächsten bzw. laufenden tick()
    std::vector<VoiceEnd> finished_;
    uint64_t finished_count_ = 0;
    uint64_t interrupted_count_ = 0;
};

// Sprache über das Tonsystem: Datei über die Dateischicht (Sprachfassung zuerst wie sound_effect_load_4f42d0),
// dekodiert und auf dem Bus Dialog gestartet (Grundlautstärke Spalte 2 der sounddef.txt, Faktor Dialog im Bus).
// ABWEICHUNG: SoundSystem kennt keinen Dialogkanal (SoundSystem::play spielt auf dem Bus SFX und würde sich beim
// Absenken selbst leiser machen). Darum startet diese Klasse die Stimme direkt am Mischer; das Ende kommt nach 13.11
// über die Ticks, nicht über Mixer::take_ended (das liest SoundSystem::update). Die Höchstzahl (Spalte 5) prüft hier
// niemand; die 14 Sprachtöne von C1M1A laufen ohnehin nie doppelt.
class SoundSystemSpeech final : public SpeechOutput {
public:
    // defs: sounddef.txt (Spalte 2); nullptr lädt sie bei Bedarf selbst über fs.
    SoundSystemSpeech(SoundSystem& sound, const files::FileSystem& fs, std::string language_ext,
                      const SoundDefTable* defs = nullptr);
    ~SoundSystemSpeech() override;
    SoundSystemSpeech(const SoundSystemSpeech&) = delete;
    SoundSystemSpeech& operator=(const SoundSystemSpeech&) = delete;
    SoundSystemSpeech(SoundSystemSpeech&&) = delete;
    SoundSystemSpeech& operator=(SoundSystemSpeech&&) = delete;

    std::optional<SpeechLength> length(int effect) override;
    Channel start(int effect) override;
    void stop(Channel channel) override;
    void duck(bool on) override;

    void stop_all();    // alle hier gestarteten Stimmen
    void forget_all();  // stop_all und Puffer frei (Ende des Einsatzes)
    bool ducked() const { return ducked_; }

private:
    struct Entry {
        bool tried = false;
        std::optional<SpeechLength> length;
        std::shared_ptr<const PcmBuffer> pcm;
    };
    enum class Load : uint8_t { Length, Pcm };  // nur die Länge aus dem Kopf, oder auch dekodiert
    Entry& entry(int effect, Load load);
    const SoundDefTable* defs();

    SoundSystem& sound_;
    const files::FileSystem& fs_;
    std::string language_;
    const SoundDefTable* defs_ = nullptr;
    std::unique_ptr<SoundDefTable> own_defs_;
    bool defs_tried_ = false;
    std::map<int, Entry> cache_;
    std::vector<Channel> started_;
    bool ducked_ = false;
    float saved_sfx_ = 1.0f;
    float saved_music_ = 0.3f;
};

}  // namespace restta::audio
