// Bildschirme und ihre Verwaltung (docs/engine/oberflaeche.md 3.1, 3.2, 4.3 Skizze screen.h, Arbeitspaket U6;
// architektur.md 5: Bildschirme sind keine Tasks, sondern ui::Screen unter einer Verwaltung, die der Front-End-Task
// besitzt).
//
// Eingefroren seit der Vorbereitung von Welle 4. Nur Header: Screen ist vollständig hier, ScreenHost ist abstrakt.
// Umgesetzt wird ScreenHost von ui::ScreenManager (ui/screen_manager.h, Paket w4-bildschirme); wer Bildschirme baut
// (Front End, später Einsatz), kennt nur diese Datei und testet gegen eine eigene Attrappe von ScreenHost.
//
// Ablauf eines Bildschirms im Original (oberflaeche.md 3.2, belegt für 0x31, gleiche Muster in 0x23, 0x24, 0x25,
// 0x27, 0x36, 0x3b) und seine Abbildung:
//   Nachricht 1 (Erzeugen), Einblende input_dispatch_1014_4041a0(bildschirm, 0, 0, 1.0f, 0.4f)  -> on_open
//   Nachricht 8 (je Takt)                                                                    -> tick
//   0x821, 0x823 ... vom Knopf an den Bildschirm                                              -> on_widget
//   Ausblende input_dispatch_1014_p4_404210(bildschirm, 1, kennung, 0, 0.4f), dann 0x1016,
//   Nachricht 2 mit der Kennung als Ergebnis über die Warteschlange                           -> close(result)
//   Elter bekommt Nachricht 5 mit Klasse und Ergebnis des Kindes                              -> on_child_closed
// Die Blende ist game/fade.h (eine Logik, zwei Nutzer; architektur.md 5); gezeichnet wird höchstens eine Blende je
// Bild, als letzte Ebene.
#pragma once

#include "game/fade.h"
#include "input/input_frame.h"
#include "ui/button.h"
#include "ui/canvas.h"
#include "ui/widget.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::ui {

class Screen;

// Knopfname zu Kennung (Tabellen der Exe wie 0x58bb28 Front End, 0x56be60 HUD, 0x584c20 Missionssteuerung). Die
// Tabellen gehören als Exe-Tabellen (architektur.md 15) dem Modul, das die Bildschirme baut.
struct NameId {
    std::string_view name;
    int id = -1;
};

// Einen B2D-Rahmen als Widgets anlegen (names_lists_create_403610, child_nodes_create_405230, b2d_ini_load_404e50).
struct FrameSpec {
    std::string_view b2d_path;      // Spielpfad der .b2d, z.B. "Interface/Interface.b2d"
    std::string_view frame;         // Rahmenname, ohne Groß-/Kleinschreibung (list_4_find_by_name_539ed0)
    float x = 0, y = 0;             // linke obere Ecke des Rahmens im Elter-Widget (logische Pixel)
    std::span<const NameId> names;  // Steuernamen der PB-Zeilen zu Kennungen (name_table_lookup_4051e0); leer: -1
    int id_offset = 0;              // Kennung = Tabelle + id_offset (child_nodes_create_405230: +0x10 = id + a4)
    bool buttons = true;            // false: nur die Bilder, keine Knöpfe aus den PB-Zeilen
};

// Was build_frame angelegt hat. Die Widgets gehören dem Elter-Widget (Widget-Baum des Bildschirms).
struct FrameRefs {
    Widget* root = nullptr;        // Gruppe des Rahmens mit Bildern und Knöpfen; nullptr: Datei oder Rahmen fehlt
    std::vector<Button*> buttons;  // Knöpfe in PB-Reihenfolge; Button::id = Kennung, -1 bei unbekanntem Steuernamen
    float width = 0, height = 0;   // D= Breite Höhe des Rahmens

    explicit operator bool() const { return root != nullptr; }
    Button* button(int id) const {
        for (Button* b : buttons)
            if (b && b->id == id) return b;
        return nullptr;
    }
};

// Schnittstelle der Bildschirmverwaltung. Oberer Teil für Bildschirme, unterer für den Besitzer (Front-End-Task).
class ScreenHost {
public:
    virtual ~ScreenHost() = default;

    // für Bildschirme
    // Legt child über parent an (parent muss offen sein): Screen::attach, dann on_open, dann Einblende. child bekommt
    // ab dem nächsten Tick die Eingabe. Rückgabe: der eingehängte Bildschirm.
    virtual Screen& open(Screen& parent, std::unique_ptr<Screen> child) = 0;
    // Schließt screen mit Ergebnis: Ausblende, danach (frühestens am Ende des Ticks, Warteschlange wie
    // message_queue_add_norc_5381f0) on_close, Zerstören, dann on_child_closed(kind, result) beim Elter. Offene
    // Kinder von screen schließen vorher mit. Ein zweiter Aufruf für denselben Bildschirm hat keine Wirkung.
    virtual void close(Screen& screen, int64_t result) = 0;
    // B2D-Rahmen unter parent anlegen: Bilder in der Zeichenreihenfolge des Originals (0x53b030), Knöpfe aus den
    // PB-Zeilen mit den Zustandsbildern 100/101/102 des Knopfrahmens (ui/button.h). Datei und Texturen lädt die
    // Verwaltung (einmal je Datei). Fehlt Datei oder Rahmen: leere FrameRefs und Fehler im Log.
    virtual FrameRefs build_frame(Widget& parent, const FrameSpec& spec) = 0;
    // Ausgeführte Ticks der Verwaltung (Zeitbasis für Bildschirme).
    virtual uint32_t ticks() const = 0;

    // für den Besitzer
    // Wurzel setzen (on_open, Einblende); eine vorhandene Wurzel samt Kindern wird vorher ohne Meldung zerstört.
    virtual Screen& set_root(std::unique_ptr<Screen> root) = 0;
    // Ein Tick: nur der oberste Bildschirm bekommt die Eingabe (ui().update(in)), dann tick aller offenen Bildschirme
    // von unten nach oben (die übrigen mit leerem InputFrame), dann Blende (game::fade_step), dann fällige
    // Schließungen.
    virtual void update(const input::InputFrame& in, double tick_seconds) = 0;
    // Alle offenen Bildschirme von unten nach oben, danach die eigene Blende (falls game::fade_draws).
    virtual void draw(Canvas& canvas) const = 0;
    virtual Screen* top() const = 0;
    virtual bool empty() const = 0;
    virtual const game::FadeState& fade() const = 0;

protected:
    ScreenHost() = default;
    ScreenHost(const ScreenHost&) = default;
    ScreenHost& operator=(const ScreenHost&) = default;
    ScreenHost(ScreenHost&&) = default;
    ScreenHost& operator=(ScreenHost&&) = default;
};

// Ein Bildschirm: Widget-Baum (UiRoot) plus Lebenslauf. Abgeleitete Klassen legen ihre Widgets in on_open an.
class Screen {
public:
    // kind: Klasse des Originals (0x23 Hauptmenü, 0x31 Trainingsauswahl, 0x28 Kampagne ...), für Log und
    // on_child_closed. bounds: Fläche des Widget-Baums (Front End 640x480).
    explicit Screen(int kind, const RectF& bounds = RectF::xywh(0, 0, 640, 480)) : kind_(kind), ui_(bounds) {
        ui_.set_on_event([this](const WidgetEvent& e) { on_widget(e); });
    }
    virtual ~Screen() = default;
    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;
    Screen(Screen&&) = delete;
    Screen& operator=(Screen&&) = delete;

    int kind() const { return kind_; }
    UiRoot& ui() { return ui_; }
    const UiRoot& ui() const { return ui_; }
    ScreenHost* host() const { return host_; }
    Screen* parent() const { return parent_; }

    // Nur für Umsetzungen von ScreenHost (und deren Attrappen): beim Einhängen setzen, beim Aushängen nullptr.
    void attach(ScreenHost* host, Screen* parent) {
        host_ = host;
        parent_ = parent;
    }

    // Lebenslauf (Nachrichten des Originals in Klammern).
    virtual void on_open() {}                                       // (1) host() ist gesetzt
    virtual void on_close() {}                                      // (2) vor dem Zerstören
    virtual void on_child_closed(int child_kind, int64_t result) {  // (5)
        (void)child_kind;
        (void)result;
    }
    virtual void on_widget(const WidgetEvent& e) { (void)e; }  // Meldungen des Widget-Baums (0x81f bis 0x8ac)
    virtual void tick(const input::InputFrame& in, double tick_seconds) {  // (8) nach ui().update
        (void)in;
        (void)tick_seconds;
    }
    virtual void draw(Canvas& canvas) const { ui_.draw(canvas); }  // konstant, darf je Bild mehrmals laufen

    // Bequem für abgeleitete Klassen.
    void close(int64_t result) {
        if (host_) host_->close(*this, result);
    }
    Screen* open(std::unique_ptr<Screen> child) { return host_ ? &host_->open(*this, std::move(child)) : nullptr; }

private:
    int kind_;
    UiRoot ui_;
    ScreenHost* host_ = nullptr;
    Screen* parent_ = nullptr;
};

}  // namespace restta::ui
