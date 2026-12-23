// Filmbildschirm 0x32 des Front Ends (entry_32_message_52d1a0 0x52d1a0; ton-video.md 3.8, start-schleife.md 3.7;
// Vorbereitung Welle 7, architektur.md 7).
//
// Eingefroren seit der Vorbereitung von Welle 7 (Schnittstelle MovieOutput und die öffentlichen Funktionen von
// MovieScreen). Nur Header: MovieScreen steht vollständig hier (inline), damit das Front End
// (ui/frontend/front_end.cpp, Modus 4) ihn anlegen kann, ohne eine Quelldatei des Filmspielers zu linken. Die Rümpfe
// gehören dem Paket w7-film (Abbruch per Escape oder Leertaste wie 0x52d1a0, dazu per Klick, ABWEICHUNG an tick); jeder
// Film, für den MovieOutput::start scheitert, wird übersprungen. Liegt in ui statt ui/frontend, damit Front End und
// Filmspieler getrennt bauen.
//
// Original (front_end.cpp Kopf, Art 5 Fall 6): Das Front End mit Modus 4 legt 0x32 mit b = 0 an; jeder Bildschirm 0x32
// spielt genau einen Film der Videotabelle 0x58cf04 (video/video_table.h) und endet mit seiner Nummer; das Front End
// legt danach 0x32 mit der nächsten Nummer an, nach dem letzten (Ergebnis 2) das Hauptmenü 0x23.
//
// Der Bildschirm kennt weder Dekoder noch Renderer: Abspielen, Bild und Ton liefert MovieOutput (umgesetzt in app,
// Paket w7-film: app/movie_output.h; im Test eine Attrappe).
#pragma once

#include "core/log.h"
#include "ui/canvas.h"
#include "ui/screen.h"
#include "video/video_table.h"

#include <string>
#include <string_view>

namespace restta::ui {

class MovieOutput {
public:
    virtual ~MovieOutput() = default;
    // Film öffnen und Ton starten. false: nicht abspielbar (Datei fehlt, Dekoder scheitert); Logzeile beim Umsetzer.
    virtual bool start(std::string_view path) = 0;
    // Je Tick des Front Ends: Spielzeit vorrücken, neues Bild hochladen. false, sobald der Film zu Ende ist (Bild und
    // Ton sind dann gestoppt) oder keiner läuft.
    virtual bool tick(double seconds) = 0;
    // Bild auf der Fläche der Oberfläche (logische Pixel 640 x 480): schwarzer Grund, Film wie das Original platziert.
    virtual void draw(Canvas& canvas) const = 0;
    // Abbruch (Taste oder Klick, Regel am Nachbau belegt vom Paket w7-film): Bild und Ton sofort aus.
    virtual void stop() = 0;
    virtual bool playing() const = 0;

protected:
    MovieOutput() = default;
    MovieOutput(const MovieOutput&) = default;
    MovieOutput& operator=(const MovieOutput&) = default;
    MovieOutput(MovieOutput&&) = default;
    MovieOutput& operator=(MovieOutput&&) = default;
};

class MovieScreen final : public Screen {
public:
    static constexpr int kKind = 0x32;

    // index: Nummer des Films in video::intro_movies() (b aus Create von 0x32). output darf nullptr sein (kein
    // Filmspieler): dann wie übersprungen (Logzeile "Video übersprungen: <Pfad>", Ende im ersten Tick).
    MovieScreen(MovieOutput* output, int index) : Screen(kKind), output_(output), index_(index) {
        const auto list = video::intro_movies();
        if (index_ >= 0 && static_cast<size_t>(index_) < list.size())
            path_ = std::string(list[static_cast<size_t>(index_)]);
    }

    void on_open() override {
        if (path_.empty()) {
            log::warn("Filmbildschirm: kein Film mit Nummer %d", index_);
            return;
        }
        // 0x52d1a0 Nachricht 1: Film anlegen (SPPD_CreateVideoFrame) und starten; ohne Film (kein Pfad, kein Video)
        // endet der Bildschirm sofort mit seiner Nummer (Nachricht 2 an sich selbst, L_52d50d bzw. Takt L_52d5e4).
        started_ = output_ != nullptr && output_->start(path_);
        playing_ = started_;
        if (!started_) log::info("Video übersprungen: %s", path_.c_str());
    }
    void on_close() override {
        // Nachricht 2: Film freigeben (Renderer +0xac auf +0x24), auch nach dem natürlichen Ende (Textur des letzten
        // Bildes).
        if (started_ && output_) output_->stop();
        started_ = false;
        playing_ = false;
    }
    // Takt (0x52d1a0 Nachricht 8) und Eingabe (Nachricht 7). Ende des Films oder Abbruch: Ausblende, danach schließt
    // der Bildschirm mit seiner Nummer b (0x1016 -> Nachricht 2 mit +0x20), das Front End legt den nächsten Film an
    // (Art 5 Fall 6). Ein Abbruch beendet also nur den laufenden Film, nicht alle. ORIGINAL: Abbruch nur über die
    // Tastatur (Gerät Typ 2), Escape (Code 1) oder Leertaste (0x39) als neu gedrückte Taste (table_280_not_284_5334d0),
    // Maustasten brechen nicht ab (Nachricht 7 prüft nur die Tastatur, L_52d528). ABWEICHUNG: Hier bricht auch ein
    // Klick ab (06.12.2026, Handbuch 25). Beide Wege rufen dieselbe Ausblende 0x404210(self, 1, 0, 0, 0.4).
    // ABWEICHUNG: Im Original läuft der Film nach Escape während der Ausblende (0,4 s) weiter und wird erst mit
    // Nachricht 2 freigegeben; hier hält MovieOutput::stop Bild und Ton sofort an (Schnittstelle: "sofort aus"), die
    // Ausblende läuft über Schwarz.
    void tick(const input::InputFrame& in, double tick_seconds) override {
        if (closed_) return;
        if (playing_ && output_ &&
            (in.pressed(input::Key::Escape) || in.pressed(input::Key::Space) || in.mouse().pressed != 0)) {
            output_->stop();
            started_ = false;
            playing_ = false;
            closed_ = true;
            close(index_);
            return;
        }
        if (playing_ && output_ && output_->tick(tick_seconds)) return;
        // Ende: das letzte Bild bleibt stehen (started_), bis on_close die Ausgabe stoppt.
        playing_ = false;
        closed_ = true;
        close(index_);
    }
    void draw(Canvas& canvas) const override {
        if (output_ && started_) {
            output_->draw(canvas);
            return;
        }
        canvas.quad(kNoTexture, RectF::xywh(0, 0, 640, 480), RectF::xywh(0, 0, 1, 1), 0xff000000u);
    }

    int index() const { return index_; }
    const std::string& path() const { return path_; }
    bool playing() const { return playing_; }

private:
    MovieOutput* output_ = nullptr;
    int index_ = 0;
    std::string path_;
    bool started_ = false;  // MovieOutput::start gelang, stop steht noch aus (auch nach dem Ende des Films)
    bool playing_ = false;  // Film läuft (tick liefert true)
    bool closed_ = false;
};

}  // namespace restta::ui
