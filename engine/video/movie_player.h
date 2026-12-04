// Filmspieler (docs/engine/ton-video.md T11, Meilenstein 7; Vorbereitung Welle 7, architektur.md 7).
//
// Eingefroren seit der Vorbereitung von Welle 7, Umsetzung Paket w7-film (video/movie_player.cpp). Spielt eine AVI der
// Installation (video/avi.h) ohne Bild (der Indeo-5-Dekoder ist seit 04.12.2026 entfernt, rgba() bleibt leer) und Ton (PCM 16 Bit oder
// MS ADPCM, audio/adpcm.h; Koeffizienten aus strf wie audio/wav.h) ab. Ohne Fenster, ohne OpenGL, ohne Tongerät
// testbar: Bilder kommen als RGBA im Speicher, der Ton als audio::StreamSource für den Mischer.
//
// Original: Die D3D.dll spielt die Filme über DirectShow (video_stream_open 0x10015250, video_frame_update 0x100155..,
// ton-video.md 3.8), angestoßen vom Filmbildschirm 0x32 (entry_32_message_52d1a0). Takt, Abbruch und Ende belegt das
// Paket am Nachbau; hier gilt: Bildtakt nach strh des Videostroms (rate / scale), Zeit kommt von außen (advance), damit
// Tests und Prüfläufe ohne Uhr laufen.
//
// Threads: open, advance, rgba laufen im Spielthread. Der Tonstrom (audio()) wird im Ton-Thread gelesen; der Spieler
// füllt ihn in advance vor (sperrfreier Ringpuffer, audio/mixer.h SpscQueue oder gleichwertig). Ist der Ton dem Bild
// voraus oder hinterher, gilt die Zeit von advance (Bild führt), Ton wird nicht gedehnt.
//
// Fehlermodell (architektur.md 9): open liefert einen Fehler, wenn die Datei fehlt, kein Videostrom mit "IV50" da ist
// oder der Kopf kaputt ist. Kaputte Bilder während des Spielens zählen in decode_errors(), das letzte gute Bild bleibt.
#pragma once

#include "audio/mixer.h"
#include "core/files.h"
#include "core/result.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace restta::video {

struct MovieInfo {
    std::string path;           // Spielpfad wie übergeben ("FMV/Hasbro Logo.avi")
    int width = 0;              // Bildgröße aus dem Videostrom (640 x 480, 344 bzw. 256)
    int height = 0;
    double frames_per_second = 0.0;  // strh rate / scale des Videostroms
    int frame_count = 0;        // strh length des Videostroms
    double seconds = 0.0;       // frame_count / frames_per_second
    int audio_rate = 0;         // Hz, 0 ohne Tonstrom
    int audio_channels = 0;     // 1 oder 2, 0 ohne Tonstrom
};

class MoviePlayer {
public:
    static Result<MoviePlayer> open(const files::FileSystem& fs, std::string_view path);
    ~MoviePlayer();
    MoviePlayer(MoviePlayer&&) noexcept;
    MoviePlayer& operator=(MoviePlayer&&) noexcept;
    MoviePlayer(const MoviePlayer&) = delete;
    MoviePlayer& operator=(const MoviePlayer&) = delete;

    const MovieInfo& info() const;

    // Spielzeit um seconds (>= 0) vorrücken: dekodiert alle bis dahin fälligen Bilder (ausgelassene Bilder werden
    // trotzdem dekodiert, weil Zwischenbilder auf ihren Vorgängern aufbauen) und füllt den Tonstrom vor. true, wenn
    // seit dem letzten Aufruf ein neues Bild in rgba() liegt.
    bool advance(double seconds);
    double time() const;        // Spielzeit seit open in s
    int frame_index() const;    // Nummer des Bildes in rgba(), -1 vor dem ersten
    bool finished() const;      // Zeit hinter dem letzten Bild

    // Letztes dekodiertes Bild, info().width * info().height * 4 Byte RGBA, Zeilen oben zuerst; leer vor dem ersten.
    std::span<const uint8_t> rgba() const;

    // Tonstrom für audio::Mixer (VoiceStart::stream); nullptr ohne Tonstrom. Liefert nach dem Ende des Films 0 Frames.
    std::shared_ptr<audio::StreamSource> audio() const;

    // Zählung für Debug-Befehl und Log.
    int decode_errors() const;
    uint64_t audio_frames_queued() const;  // in den Tonstrom gelegte Frames je Kanal

private:
    MoviePlayer();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::video
