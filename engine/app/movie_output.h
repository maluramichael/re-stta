// Engine-Seite des Filmbildschirms (Vorbereitung Welle 7, architektur.md 7): setzt ui::MovieOutput mit dem Filmspieler
// (video/movie_player.h), einer Streaming-Textur (gfx::TextureRegistry::create_streaming) und einem Tonstrom im
// Mischer (audio::SoundSystem::mixer, VoiceStart::stream) um.
//
// Eingefroren seit der Vorbereitung von Welle 7 (Konstruktor und öffentliche Funktionen); Umsetzung Paket w7-film
// (app/movie_output.cpp, in der Vorbereitung ein Platzhalter: start liefert false, der Bildschirm überspringt den
// Film). Die Engine besitzt eine Instanz (app/engine.cpp) und reicht sie über FrontEndHost::movie_output an das Front
// End. Debug-Befehl "movie" (w7-film): Datei, Bild, Bilder gesamt, Zeit, läuft/fertig, Tonframes, Fehler.
//
// Ergänzt in Welle 10 (w10-zeitquelle, Karte 3472, 13.76): set_time_source.
#pragma once

#include "audio/sound_system.h"
#include "core/files.h"
#include "core/time_source.h"
#include "gfx/texture_registry.h"
#include "ui/movie_screen.h"

#include <memory>
#include <string_view>

namespace restta::app {

class EngineMovieOutput final : public ui::MovieOutput {
public:
    // textures oder sound dürfen nullptr sein (Prüfläufe ohne Renderer bzw. ohne Ton): dann ohne Bild bzw. Ton.
    EngineMovieOutput(const files::FileSystem& fs, gfx::TextureRegistry* textures, audio::SoundSystem* sound);
    ~EngineMovieOutput() override;
    EngineMovieOutput(const EngineMovieOutput&) = delete;
    EngineMovieOutput& operator=(const EngineMovieOutput&) = delete;
    EngineMovieOutput(EngineMovieOutput&&) = delete;
    EngineMovieOutput& operator=(EngineMovieOutput&&) = delete;

    bool start(std::string_view path) override;
    bool tick(double seconds) override;
    void draw(ui::Canvas& canvas) const override;
    void stop() override;
    bool playing() const override;

    // Zeitquelle der Schleife; sie muss länger leben als die Ausgabe, nullptr löst die Bindung. Mit ihr ist die
    // Filmzeit der Abstand in Ticks seit start() (nicht mehr die Summe der Dauern aus tick), ein fremder Sprung
    // verschiebt den Film nicht, und der Abbruch eines laufenden Films (stop) ist selbst ein Sprung Überspringen.
    void set_time_source(TimeSource* time);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::app
