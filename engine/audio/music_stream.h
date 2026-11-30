// Musikstrom: WAV-Datei komprimiert im Speicher, im Ton-Thread blockweise dekodiert, wahlweise endlos geschleift
// (docs/engine/ton-video.md 3.5, 4.3 Punkt 2, Paket T6).
//
// Original: Musik sind WAV-Ströme über FMOD 3.20 (FSOUND_Stream_OpenWav in sound_stream_open_4f50f0, gespielt von
// sound_stream_play_4f5260 mit Stream_PlayAttrib). Geschleift wird über das Modus-Bit 2 des Musiktabelleneintrags
// 0x59e218 (+0x04: 0x2002 schleift, 0x2000 einmal; nur DropshipSequence und endgame laufen einmal), immer das ganze
// Stück ohne Überblenden. Die Tabelle selbst kommt in Welle 4 (T3); hier entscheidet der Aufrufer über loop.
//
// Aufteilung nach Threads (architektur.md 6):
//   Spielthread: parse_music / load_music (Datei lesen, Kopf prüfen), MusicStream anlegen (Puffer anlegen),
//     music_voice, Mixer::start. Danach gehört der Strom dem Ton-Thread (Vertrag von StreamSource in audio/mixer.h).
//   Ton-Thread: nur MusicStream::read. Keine Allokation, kein Dateizugriff, keine Sperre.
// Die Musikdaten (MusicData) teilen sich beliebig viele Ströme; ein Neustart desselben Stücks braucht nur einen neuen
// MusicStream, nicht die Datei noch einmal.
//
// Dekodiert wird genau wie decode_wav (audio/wav.h): gleiche Blockgrenzen, gekürzter letzter Block, fact begrenzt die
// Frames, kaputter Block wird Stille gleicher Länge. Der Strom liefert darum dieselben Samples wie die vollständige
// Dekodierung (Tests "audio: Musikstrom ...").
#pragma once

#include "audio/mixer.h"
#include "audio/wav.h"
#include "core/files.h"
#include "core/result.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace restta::audio {

// Eine Musikdatei, unveränderlich nach dem Lesen.
struct MusicData {
    std::vector<uint8_t> file;  // ganze Datei, wie gelesen
    WavInfo info;               // Kopf aus parse_wav
    size_t frames = 0;          // Frames je Durchlauf, gleich info.frames() und gleich decode_wav(...).frames()
};

// Prüft den Kopf (parse_wav) und übernimmt die Bytes. Fehler: alles, was parse_wav ablehnt, und Dateien ohne einen
// einzigen Frame. Diagnosen wie decode_wav: "wav-fact-plus-1" bzw. "wav-short", wenn fact mehr Frames nennt, als die
// Blöcke tragen (vorab aus den Blockgrößen bestimmt); kaputte Blöcke erkennt erst das Dekodieren (bad_blocks()).
Result<std::shared_ptr<const MusicData>> parse_music(std::vector<uint8_t>&& file, Diagnostics* diag = nullptr);
Result<std::shared_ptr<const MusicData>> parse_music(std::span<const uint8_t> file, Diagnostics* diag = nullptr);

// Datei über die Dateischicht (ganzer Spielpfad, z.B. "sound/music/c1 pm.wav"; das Original setzt "Sound/Music/"
// vor den Tabellenpfad, music_path_4f4260). Error zusätzlich, wenn die Datei fehlt. Nur im Spielthread.
Result<std::shared_ptr<const MusicData>> load_music(const files::FileSystem& fs, std::string_view path,
                                                    Diagnostics* diag = nullptr);

class MusicStream final : public StreamSource {
public:
    // Spielthread. data darf nicht leer sein (sonst liefert read nie etwas). loop: nach dem letzten Frame folgt
    // nahtlos der erste (Modus-Bit 2 der Musiktabelle).
    MusicStream(std::shared_ptr<const MusicData> data, bool loop);

    int rate() const override;
    int channels() const override;
    // Ton-Thread. Mit Schleife immer genau max_frames (auch über mehrere Nahtstellen in einem Aufruf), ohne Schleife
    // weniger nur am Ende, danach 0.
    int read(int16_t* out, int max_frames) override;

    bool loop() const { return loop_; }
    size_t frames() const { return data_ ? data_->frames : 0; }

    // Stand für Log und Tests, aus jedem Thread lesbar (nur lesen, architektur.md 6).
    bool finished() const { return finished_.load(std::memory_order_acquire); }  // ohne Schleife: Ende geliefert
    uint32_t loops() const { return loops_.load(std::memory_order_relaxed); }    // überschrittene Nahtstellen
    uint32_t bad_blocks() const { return bad_blocks_.load(std::memory_order_relaxed); }  // als Stille dekodiert

private:
    bool fill();  // nächsten Block in buf_; false am Ende ohne Schleife

    std::shared_ptr<const MusicData> data_;
    bool loop_ = false;
    std::vector<int16_t> buf_;  // ein dekodierter Block, im Konstruktor angelegt
    size_t buf_frames_ = 0;     // gültige Frames in buf_
    size_t buf_pos_ = 0;        // nächster Frame in buf_
    size_t offset_ = 0;         // nächster Block, Byte ab data_offset
    size_t done_ = 0;           // im laufenden Durchlauf dekodierte Frames
    std::atomic<bool> finished_{false};
    std::atomic<uint32_t> loops_{0};
    std::atomic<uint32_t> bad_blocks_{0};
};

// Stimme für den Mischer: Bus Musik (dessen Lautstärke setzt SoundSystem, Vorgabe 0,3 aus Option +0x30), Priorität
// und Grundlautstärke wie die Musiktabelle nach der Initialisierung (+0x0c = 255, +0x10 = 255, sound_init_4f3ab0).
// Die Lautstärke regelt nur der Mischer (Bus, Master, set_voice_volume), nie der Strom.
VoiceStart music_voice(std::shared_ptr<MusicStream> stream, int volume = 255, int priority = 255);

}  // namespace restta::audio
