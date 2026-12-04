// Hauptmenü, Bildschirm 0x23 (entry_23_message_529c00, Zeichenrückruf level_select_screen_draw_52a000;
// docs/engine/oberflaeche.md 3.1, 3.6, Arbeitspaket U7).
//
// Belegt am Nachbau (src/re/game/text_w24_11.cpp, text_w23_6.cpp):
//   Anlegen (Art 1): Knopfleiste SelectOption (Rahmen 1 der Liste 0x58b948) aktiv, sichtbar, an den Bildschirm, Lage
//     (640 - Breite, 480 - Höhe) über rect_update_all_405600 mit 0x55c960 = 640.0 und 0x55c964 = 480.0.
//     NewGame (1) wird ausgeschaltet, wenn 0x5d2230 == 0; die Wurzel 0x4025f0 setzt 0x5d2230 beim Anlegen auf 1
//     (Code bei 0x4025f0 + Fall Art 1, "Version expired" im Debug-Zeichner 0x403e30 ohne den Wert), NewGame ist also
//     immer aktiv. 0x5bb1a4 = 0 (kein Training), 0x5bb1a8 = "platoons/inplay.plt" (0x58b8ec). ContinueGame (0) ist
//     nur aktiv, wenn die Datei existiert und ini_uuid_check_4af3b0 passt (Prüfsumme und GUID); dann lädt fn_4af440
//     den Zug nach +0x14 (Name des Leutnants für die Begrüßung). Musik: sound_stream_close_all_4f5230, dann
//     sound_stream_play_4f5260(6). Einblende 1.0 in 0.4 s.
//   Klick (0x823) auf Kennung 0 bis 5: Ausblende, danach Art 2 mit der Kennung (an 0x22, Auswertung front_end.cpp).
//   Ende (Art 2): Musik aus (sound_stream_close_all_4f5230), außer das Ergebnis ist 1 (NewGame) oder 3 (Optionen).
//   Zeichnen (0x52a000): FederalNetwork (Rahmen 0) und StarshipTroopersBackground (Rahmen 6) bei (0, 0) mit Tiefe 2.0,
//     SelectOption bei (640 - w, 480 - h) mit Tiefe 1.5, dann die Knöpfe; Begrüßung mittig über Bild 1 von
//     FederalNetwork mit Schatten: Zeile 0x1d6 mit dem Namen des Leutnants, ohne Zug Zeile 0x1d5. Danach Debugzeilen
//     (Tabelle 0x58cd38) und "Ver: %s" (0x58b900, build_version) rechtsbündig bei x = 320.
// Versionszeile (seit Welle 6): Format 0x58b900 mit build_version 0x4042c0, das die Zeichenkette 0x560bb0 liefert
// ("1.1", in allen drei Ständen gleich, docs/start-und-schleife.md); Schrift 1, Farbe 0xffffffff, oben an
// 480 - größte Glyphenhöhe von Schrift 1. Vom Orchestrator gesetzt, Bestätigung Michael offen: restta zeigt den
// Text des Originals, nicht eine eigene Versionsnummer.
// Die Debugzeilen (Tabelle 0x58cd38, Einträge 0 bis 3, grün mit Schatten über level_select_list_draw_52a280) zeichnet
// das Original nur mit gesetzten Debugschaltern; die gibt es in restta nicht, darum fehlen sie (wie im Original ohne
// Schalter).
// Reihenfolge der beiden Rahmen mit Tiefe 2.0 vermutet: erst der Hintergrund, dann FederalNetwork.
#pragma once

#include "ui/frontend/frontend_screen.h"

namespace restta::ui::frontend {

class MainMenuScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x23;
    explicit MainMenuScreen(FrontEndContext& ctx);

    void on_open() override;
    void on_close() override;
    void draw(Canvas& canvas) const override;

    // Für Tests: die Knopfleiste und ob ein Zug zum Weiterspielen geladen wurde.
    const FrameRefs& buttons() const { return select_; }
    bool can_continue() const { return inplay_.has_value(); }
    // "Ver: 1.1" (kVersionFormat mit kBuildVersion).
    static std::string version_line();

private:
    void on_click(int id) override;

    FrameRefs select_;
    std::optional<game_data::PlatoonFile> inplay_;  // +0x14
};

}  // namespace restta::ui::frontend
