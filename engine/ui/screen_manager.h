// Bildschirmverwaltung: setzt ui::ScreenHost aus ui/screen.h um (docs/engine/oberflaeche.md 3.1, 3.2, 3.6, 5.1,
// Arbeitspaket U6; architektur.md 5 und 6). Paket w4-bildschirme, nicht eingefroren; nur Integration und Tests nutzen
// diesen Header, Bildschirme kennen nur ScreenHost.
//
// Belegt am Nachbau (Nvidia-Stand, Basis 0x400000; Hauptmenü und Trainingsauswahl entry_31_message_52a450, Laden
// entry_3b_message_52c400, gleiche Muster in 0x23, 0x24, 0x25, 0x27, 0x36):
//   Einblende   input_dispatch_1014_p4_404210(bildschirm, 0, 0, 1.0f, 0.4f) am Ende von Nachricht 1. 0x404210(a, b,
//               c, d, e) ruft input_dispatch_1014_4041a0(a, b, c, 1, {_, d, e}), das schickt 0x1014 mit {Modus 1,
//               Rückmeldung a, x b, y c} und dem Block {_, Zielwert d, Dauer e} an die Blende 0x5b1bb0
//               (fadeblank_message_403b00). Also: Ziel 1.0, Dauer 0.4 s, FadeDone (0x1016) an den Bildschirm selbst
//               mit x = 0. Einen Startwert gibt es nicht: der Wert der einen, globalen Blende bleibt stehen (0x403dbb).
//               Der Kommentar in ui/screen.h nennt dafür 0x4041a0; richtig ist 0x404210 (Push-Folge 0x3ecccccd,
//               0x3f800000, 0, 0, self am Ende von Nachricht 1 in 0x52a450 und 0x52c400).
//   Ausblende   0x404210(bildschirm, 1, kennung, 0.0f, 0.4f): Ziel 0.0, x = 1, y = Kennung (0x52a450 bei 0x823 mit
//               Kennung 0x92 bis 0x96; 0x52c400 bei 0x1114 ab L_52c600 mit y = 0).
//   Ende        Nachricht 0x1016 mit x == 1 (Datenblock +8): message_queue_add_norc_5381f0(bildschirm, 2, y, 0), also
//               Zerstören mit der Kennung als Ergebnis über die Warteschlange (0x52a71f); der Elter bekommt dann
//               Nachricht 5 mit Klasse und Ergebnis.
//   Modus 2     entry_34_message_52b9f0 (vermutet Ingame-Optionen) setzt bei 0x1016 die Blende mit
//               input_dispatch_1014_4041a0(0, 0, 0, 2, 0) auf Modus 2 (gezeichnet ohne Bewegung, ohne Rückmeldung,
//               0x52befa); offene Frage 14 in start-schleife.md 7.
// Die Blende ist game/fade.h (eine Logik, zwei Nutzer). Sie zählt in Ticks: 0.4 s bei 30 Hz sind 13 Schritte, das Ziel
// wird im 14. Tick festgestellt (Test "ui: ScreenManager Blende in Ticks wie fade_step").
#pragma once

#include "assets/b2d.h"
#include "core/files.h"
#include "game/fade.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::ui {

class ScreenManager final : public ScreenHost {
public:
    // Dauer von Ein- und Ausblende (0x3ecccccd = 0.4f in 0x52a450, 0x52c400).
    static constexpr float kDefaultFadeSeconds = 0.4f;
    static constexpr float kFadeInTarget = 1.0f;  // 0x3f800000
    static constexpr float kFadeOutTarget = 0.0f;
    // x der Blende: 0 Einblende, 1 Ausblende (0x1016 prüft x == 1).
    static constexpr int64_t kFadeInMark = 0;
    static constexpr int64_t kFadeOutMark = 1;

    // fs: Spieldateien für die B2D-Dateien; textures: Texturkennung je Spielpfad (Rahmenbilder, fadeblank.ppm).
    ScreenManager(const files::FileSystem& fs, TextureLookup textures, double fade_seconds = kDefaultFadeSeconds);
    ~ScreenManager() override;
    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;
    ScreenManager(ScreenManager&&) = delete;
    ScreenManager& operator=(ScreenManager&&) = delete;

    // ScreenHost
    Screen& open(Screen& parent, std::unique_ptr<Screen> child) override;
    void close(Screen& screen, int64_t result) override;
    FrameRefs build_frame(Widget& parent, const FrameSpec& spec) override;
    uint32_t ticks() const override { return ticks_; }
    Screen& set_root(std::unique_ptr<Screen> root) override;
    void update(const input::InputFrame& in, double tick_seconds) override;
    void draw(Canvas& canvas) const override;
    Screen* top() const override;
    bool empty() const override { return screens_.empty(); }
    const game::FadeState& fade() const override { return fade_; }

    // Ergänzungen (Integration, Tests)
    // Offene Bildschirme von unten nach oben (Reihenfolge des Öffnens).
    size_t size() const { return screens_.size(); }
    Screen* screen(size_t index) const;
    // true, wenn screen geschlossen wird (eigenes close oder das eines Vorfahren) und nur noch auf das Ende der
    // Ausblende wartet. false auch für Bildschirme, die nicht (mehr) zur Verwaltung gehören.
    bool closing(const Screen& screen) const;
    double fade_seconds() const { return fade_seconds_; }
    // Effekt-Lautstärke wie fadeblank_message_403b00: nach jedem Schritt mit FadeStep::Moved fade_volume (die Blende
    // folgt dem Ton, sound_follows = 1 wie 0x404250 beim Anlegen); im Tick, in dem das Ziel erreicht ist, nichts
    // (architektur.md 16). Die Integration hängt hier audio::SoundSystem an.
    void set_volume_sink(std::function<void(float)> sink) { volume_sink_ = std::move(sink); }
    // Fläche der Blende (debug_overlay_draw_403e30 zeichnet über die ganze Ansicht), Vorgabe 640x480.
    void set_fade_rect(const RectF& r) { fade_rect_ = r; }
    // B2D-Dokument aus dem Zwischenspeicher (einmal je Pfad geladen, Diagnosen ins Log); nullptr, wenn die Datei fehlt
    // oder unbrauchbar ist (auch das wird gemerkt).
    const assets::B2dDocument* document(std::string_view b2d_path);
    // Nach GraphicsReload (gfx::TextureRegistry::purge): gemerkte Texturkennungen vergessen. Schon gebaute Rahmen
    // behalten ihre alten Kennungen; die Bildschirme müssen sie neu bauen (Sache der Integration).
    void forget_textures();
    // Alle Bildschirme ohne Meldung zerstören (Herunterfahren).
    void clear();
    // Ergänzung (Debug-Schnittstelle, 3.12.): Rückruf im Destruktor, bevor die Bildschirme zerstört werden. Die Engine
    // vergisst damit ihren Zeiger auf die Verwaltung des Front-End-Tasks, der sie beim Wechsel in den Einsatz abbaut.
    void set_on_destroy(std::function<void()> fn) { on_destroy_ = std::move(fn); }

private:
    struct Entry {
        std::unique_ptr<Screen> screen;
        bool closing = false;  // close() aufgerufen
        bool due = false;      // Ausblende zu Ende: wird am Ende dieses Ticks geschlossen
        int64_t result = 0;    // Ergebnis des ersten close()
        uint64_t order = 0;    // Reihenfolge der close()-Aufrufe
    };
    // Ob finish den Elter mit on_child_closed benachrichtigt.
    enum class Notify : bool { No, Yes };

    int index_of(const Screen* s) const;
    bool alive(const Screen* s) const { return index_of(s) >= 0; }
    void fade_in();
    void bury(std::unique_ptr<Screen> s);
    void kill_all();
    void finish(Screen* s, Notify notify);
    void process_due();
    void tick_all(const input::InputFrame& in, double tick_seconds);
    void collect_garbage();
    TextureId texture(const std::string& game_path);

    const files::FileSystem& fs_;
    TextureLookup textures_;
    double fade_seconds_;
    game::FadeState fade_;
    std::vector<Entry> screens_;
    std::vector<std::unique_ptr<Screen>> graveyard_;  // während Rückrufen zerstörte Bildschirme
    int busy_ = 0;                                    // Tiefe der laufenden Aufrufe (update, open, close, set_root)
    uint32_t ticks_ = 0;
    uint64_t close_order_ = 0;
    std::function<void(float)> volume_sink_;
    std::function<void()> on_destroy_;
    RectF fade_rect_ = RectF::xywh(0, 0, 640, 480);
    std::map<std::string, std::unique_ptr<assets::B2dDocument>> documents_;  // Schlüssel: Pfad klein, vereinheitlicht
    std::map<std::string, TextureId> texture_ids_;
    mutable std::optional<TextureId> fade_texture_;
};

}  // namespace restta::ui
