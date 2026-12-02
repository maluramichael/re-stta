// Der Weg vom Hauptmenü zur Missionsauswahl: neuer Zug 0x24, Laden/Speichern 0x25, Übersicht 0x27, Kampagne 0x28
// mit ihren Seiten 0x29 bis 0x2e, Optionen 0x36 (docs/engine/oberflaeche.md 3.1, 3.2, Arbeitspakete U7, U10, U11).
//
// Befund: Die Mission wählt keine Seite. Sie ist der Name +0xd8 des Zugs ("CurrentLevel"): beim Training der Level des
// Knopfs (platoon_new_preset_4af160), beim neuen Zug "c1m2" (0x56d458 in platoon_new_from_template_4af050), beim
// Weiterspielen und Laden der gespeicherte. Die Übersicht 0x27 zeigt diesen Level (Planet, Geschichte, Titel), die
// Kampagne 0x28 bestätigt ihn mit LaunchTeam (Kennung 9); erst dann endet das Front End mit Ergebnis 1
// (front_end.cpp). oberflaeche.md 3.1 nennt 0x27 "Einsatz laden"; belegt ist die Übersicht mit c4 (Speichern),
// c5 (weiter zur Kampagne) und c6 (zurück).
//
// Seiten, die mehr brauchen (Strike Team, Platoon Setup, Ausrüstung, Debriefing, Optionen, Speichern), erscheinen hier
// mit ihrem Rahmen und den Knöpfen, die zurückführen; ihr Inhalt folgt mit U8, U10, U11.
#pragma once

#include "game_data/mission_text.h"
#include "ui/editbox.h"
#include "ui/frontend/frontend_screen.h"

#include <array>
#include <optional>

namespace restta::ui::frontend {

// ---------------------------------------------------------------- 0x24 neuer Zug (entry_24_message_5266f0)
// Belegt (src/re/game/text_w24_11.cpp): Rahmen NewPlatoon (7) bei (320 - w/2, 240 - h/2). Zwei Eingabefelder
// (child_node_add_47a1d0, Schrift 0): Kennung 0x18 an Bild 3 mit Grenze 0xe für den Zugnamen (+0x58, Vorgabe
// 0x58b774), Kennung 0x19 an Bild 4 mit Grenze 0x10 für den Leutnant (+0x18, Vorgabe 0x58b780). Art 8 liest beide
// Felder (0x8a4) und schaltet NP_OK nur mit zwei nicht leeren Namen aktiv. Klicks: NP_PlatoonLeft/Right +0x98 -1/+1
// mit cycle_text_send_8a5_527010; NP_NameLeft/Right +0x9c -1/+1 im Kreis 2..0x13; NP_OK kopiert die 0x88 Byte ab +0x18
// als Vorlage nach Block +0x20 des Front Ends und schließt mit 1; NP_Cancel schließt mit 0.
// ABWEICHUNG: Die Vorgabenamen stehen nur als Spieltext in der Exe und kommen nicht ins Repo; die Felder beginnen leer.
// Offen: Liste hinter cycle_text_send_8a5_527010 und Startwerte von +0x98 und +0x9c.
class NewPlatoonScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x24;
    static constexpr int kPlatoonBoxId = 0x18;
    static constexpr int kLieutenantBoxId = 0x19;
    static constexpr int kPlatoonLimit = 0xe;
    static constexpr int kLieutenantLimit = 0x10;

    explicit NewPlatoonScreen(FrontEndContext& ctx);
    void on_open() override;
    void tick(const input::InputFrame& in, float tick_seconds) override;
    // Die Eingabefelder zeichnen noch nichts (ui/editbox.h): ihr Text links oben im Feld in 0xffcfe1ff (0x8aa beim
    // Anlegen in 0x5266f0), Schrift 0.
    void draw(Canvas& canvas) const override;

    const FrameRefs& frame() const { return frame_; }
    EditBox* platoon_box() const { return platoon_; }
    EditBox* lieutenant_box() const { return lieutenant_; }

private:
    void on_click(int id) override;
    void update_ok();

    FrameRefs frame_;
    EditBox* platoon_ = nullptr;
    EditBox* lieutenant_ = nullptr;
    int value_98_ = 0;
    int value_9c_ = 2;
};

// ---------------------------------------------------------------- 0x25 Laden und Speichern (entry_25_message_525b70)
// Belegt: Rahmen LoadSaveCapaign (3); beim Anlegen werden LS_LOAD_OK, LS_LOAD_CANCEL, LS_SAVE_OK, LS_SAVE_CANCEL
// versteckt (0x830) und je nach Art (a in Create: 0 Laden, 1 Speichern) zwei davon gezeigt (0x82f); Liste der
// Spielstände über platoon_files_list_5264f0, Auswahl +0x20, Eingabefeld für den Namen. Die Ergebnisse wertet 0x22 so
// aus, als hätte ein anderer Bildschirm geendet (front_end.cpp): LS_LOAD_OK, LS_SAVE_OK, LS_SAVE_CANCEL wie
// "Hauptmenü mit 0" (Weiterspielen), LS_LOAD_CANCEL wie "Übersicht mit 0x1c" (zurück).
// Vereinfacht (U10): Zeilen LS_0 bis LS_10 wählen den Spielstand sg0 bis sg10; LS_LOAD_OK ist nur mit lesbarem
// Spielstand aktiv. ABWEICHUNG (vorläufig): Speichern fehlt (FrontEndHost kann keinen Spielstand schreiben),
// LS_SAVE_OK bleibt aus.
class LoadSaveScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x25;
    LoadSaveScreen(FrontEndContext& ctx, bool save);
    void on_open() override;
    void draw(Canvas& canvas) const override;

    const FrameRefs& frame() const { return frame_; }
    int selection() const { return selection_; }

private:
    void on_click(int id) override;

    bool save_;
    FrameRefs frame_;
    int selection_ = -1;  // +0x20
    std::array<std::optional<game_data::PlatoonFile>, game_data::kSaveSlotCount> slots_;
};

// ---------------------------------------------------------------- 0x27 Übersicht (entry_27_message_529420)
// Belegt (src/re/game/text_w24_11.cpp, Zeichenrückruf fn_5298f0 in text_w23_4.cpp): Rahmen TerranSpacePanel (5) bei
// (640 - w, 480 - h) mit c4 (0x1a), c5 (0x1b), c6 (0x1c); im Training (0x5bb1a4 == 1) ist c4 aus. Liest
// interface.txt des Levels (mission_interface_file_read_52b5d0), lädt Interface/planets.b2d und dort den Rahmen mit
// dem Weltnamen des Levels (+0x14), die Missionstexte (mission_text_load_51e130) und spielt die Musik der Kampagne
// (+0x0c: 0, 1, 2 -> Stück 3, 4, 5; sound_stream_close_all_4f5230, dann sound_stream_play_4f5260).
// Zeichnen: FederalNetwork und CampaignGame (4) bei (0, 0), der Planetenrahmen bei (0, 0), TerranSpacePanel; Abschnitt
// "Time" mittig über Bild 1 von FederalNetwork, "Story" in Bild 1 des Planetenrahmens (text_draw_until_width_538c40),
// Zeile locale_get_string_offset(0x436, Levelindex) mittig über Bild 1 von TerranSpacePanel.
// Klick auf 0x1a bis 0x1c: Ausblende, Art 2 mit der Kennung.
// Offen: Rollen des Geschichtstexts (+0x20), Ladegruppe der Einheitenmodelle (spw_types_*).
class OverviewScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x27;
    explicit OverviewScreen(FrontEndContext& ctx);
    void on_open() override;
    void draw(Canvas& canvas) const override;

    const FrameRefs& panel() const { return panel_; }

private:
    void on_click(int id) override;

    FrameRefs panel_;
    FrameRefs planet_;
    std::optional<game_data::MissionText> text_;
    const assets::B2dBitmap* story_box_ = nullptr;  // +0x24
};

// ---------------------------------------------------------------- 0x28 Kampagne (entry_28_message_528870)
// Belegt (src/re/game/text_w24_11.cpp, Zeichenrückruf slot_list_draw_529020):
//   Anlegen: Leiste PlatoonManagerControlPanel (12) bei (0, 480 - h) aktiv und sichtbar, die Debriefing-Leiste (13)
//     an derselben Stelle versteckt. Für die Level c1m3, c1m1a, c1m1b, c1m1d (0x58b2d8, 0x58b800, 0x58b7f8, 0x58b7f0,
//     _strcmpi) sind MissionBriefing, UnitDescription und UnitEquip (6, 7, 8) aus, für c1m1c nicht. Dann Kind 0x2b
//     und Nachricht 0x13 mit Seite 0; 0x22 schickt danach 0x13 mit Seite 1 (Briefing) bzw. 2 (Debriefing, Modus 1).
//   0x13 (Seite): alte Kinder beenden, neue anlegen: 1 -> 0x29, 2 -> 0x2a (Leisten tauschen), 3 -> 0x2c und 0x2d,
//     4 -> 0x2c und 0x2e; danach 0x14: LaunchTeam (9) aus, an bei entry_limits_ok_529300 oder Debugschalter
//     (Tabelle 0x58cd38 Eintrag 2), auf Seite 2 unverändert.
//   0x823: 6 -> Seite 1, 7 -> Seite 3, 8 -> Seite 4; 9 LaunchTeam, 0xa ExitCampaign, 0x11 ExitDebrief: Ausblende und
//     Art 2 mit der Kennung. Drücken spielt 0x38 und 0x34, Zeiger darüber 0x37.
//   Zeichnen: Leiste mit Kopfzeile 0x433 (Farbe 0xffe3f5ff, Schatten) mittig über ihrem Bild 1.
// Die Seiten 0x29 bis 0x2e sind im Original eigene Klassen; hier sind sie Gruppen im Widget-Baum dieses Bildschirms,
// weil ScreenHost nur dem obersten Bildschirm Eingabe gibt und die Leiste neben den Seiten bedienbar bleiben muss.
// Lage der Seiten: 0x29 und 0x2c legen ihre Rahmen bei (640 - w, 0) an (rect_update_all_405600 mit 0x55c960 und 0);
// 0x2b bei (640 - w, 480 - h). Zuordnung der Rahmen zu den Klassen vermutet: 0x29 MissionBrief (19) und MissionMap (8),
// 0x2a MissionDebrief (20), 0x2b StrikeTeam (17), 0x2c PlatoonSetup (18), 0x2d UnitDescription (11), 0x2e UnitEquip (22).
// Offen: LaunchTeam ist immer an, bis entry_limits_ok_529300 (Strike Team gegen interface.txt) nachgebaut ist.
class CampaignScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x28;
    enum Page : int { kPageNone = 0, kPageBriefing = 1, kPageDebriefing = 2, kPagePlatoon = 3, kPageEquip = 4 };

    // page: erste Seite (0x13 von 0x22), b: Ergebnisdaten des Einsatzes bei Seite 2 (Modus 1, weitergereicht).
    CampaignScreen(FrontEndContext& ctx, int page, int64_t b = 0);
    void on_open() override;
    void draw(Canvas& canvas) const override;

    int page() const { return page_; }
    const FrameRefs& panel() const { return panel_; }
    const FrameRefs& debrief_panel() const { return debrief_panel_; }
    const FrameRefs& page_frame() const { return page_frame_; }
    void set_page(int page);

    // ORIGINAL: Level, für die 0x528870 Briefing, Platoon Setup und Ausrüstung ausschaltet (c1m1c fehlt in der Liste).
    static bool restricted_level(std::string_view level);

private:
    void on_click(int id) override;

    int page_ = kPageNone;
    int first_page_;
    int64_t b_;
    FrameRefs panel_;
    FrameRefs debrief_panel_;
    FrameRefs strike_team_;
    Group* page_root_ = nullptr;
    FrameRefs page_frame_;
    FrameRefs page_frame_2_;
    std::optional<game_data::MissionText> text_;
    int scroll_ = 0;  // Briefing: erste sichtbare Zeile (BriefUp/BriefDown)
};

// ---------------------------------------------------------------- 0x36 Optionen (entry_36_message_5270d0)
// Nur Rahmen Options (2) mit OP_OK und OP_CANCEL; 0x22 öffnet danach wieder das Hauptmenü (Fall 7 der Tabelle 0x52b498,
// jedes Ergebnis). Inhalt folgt mit U8.
class OptionsScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x36;
    explicit OptionsScreen(FrontEndContext& ctx);
    void on_open() override;
    const FrameRefs& frame() const { return frame_; }

private:
    void on_click(int id) override;
    FrameRefs frame_;
};

}  // namespace restta::ui::frontend
