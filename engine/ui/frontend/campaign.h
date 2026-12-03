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
#include <string>
#include <vector>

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
// Spielstand aktiv. ABWEICHUNG (vorläufig): Speichern fehlt; FrontEndHost::write_platoon gibt es seit Welle 6, die
// Seite selbst (Liste, Eingabefeld, sg<n>.plt) ist noch nicht nachgebaut, LS_SAVE_OK bleibt aus.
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
// Zuordnung der Klassen zu ihren Zeichenrückrufen belegt (Direktwert an sorted_entry_add_38_535c60): 0x29 fn_51cc70
// mit panel_draw_title_423_51d370, 0x2a 0x51e550 mit unit_screen_draw_51ecc0, 0x2b 0x520b60 mit
// ui_draw_slot_panel_5213a0, 0x2c 0x5201d0 mit panel_draw_slots_5207d0, 0x2d 0x524800, 0x2e 0x522140.
//
// Seite 1, Besprechung 0x29 (fn_51cc70, Zeichner 0x51d370, 0x51d550, 0x51d900; Befund Welle 6):
//   Rahmen MissionBrief (19) ohne rect_update_all_405600, also bei (0, 0) links; MissionMap (8) und Xenograph (9)
//   bei (640 - w, 0) rechts. Modus +0xb30 (set_mode_b30_51e0c0): 0 Karte, 1 Xenograph; Knöpfe MissionMap (0xb) und
//   Xenograph (0xc) schalten. Texte alle mit Schrift 1 (global_5b1910_get) in 0xffcfe1ff:
//     Bild 400 (infobox): Leveltitel (Level +0x08, string_draw_5386a0 an der Bildecke)
//     Bild 1: Abschnitt Objectives (text_draw_until_width_538c40)
//     Bild 2: Abschnitt Briefing ab Zeile +0x18 (text_lines_draw_limited_538cd0 überspringt, 0x538c40 zeichnet den Rest)
//     Bild 1000: Locale 0x423 mit Schrift 2, Farbe 0xff3b3b3b, um pi/2 gedreht (0x5bcb18 = 0x3fc90fdb), Drehpunkt
//       x = Bild-x, y = Bild-y + h/2 - Breite/2 (ganzzahlig wie cdq/sar).
//   Karte (0x51d660, 0x51d900): Rahmen "tacmap_<Level des Zugs>" aus Interface/FrontEndTacMaps.b2d, Bild 0 mittig in
//   Bild 1 von MissionMap; Marken der Bilder 1, 2 (je das letzte der Datei, nur mit Mitte x >= 0) und aller Bilder 3
//   und 4 mit den Symbolen 1 bis 4 aus "tacmap_icons", Mitte = x + w/2, y + h/2 (ganzzahlig), Deckkraft
//   (sin(2t) + 1) * 0.5 * 255 mit t = Summe der Bildzeiten (+0x10); Überschrift Locale 0x434 mit Schrift 2 mittig über
//   Bild 1000 von MissionMap.
//   Rollen (+0x18, Knöpfe BriefUp 0x1d, BriefDown 0x1e): 0 bis +0x20. ORIGINAL: +0x20 rechnet fn_51cc70 mit Schrift 0
//   (font_get_402d70(0)), gezeichnet wird mit Schrift 1: Zeilen gesamt (repeat_538a30_until_done_538d30) minus Zeilen,
//   die in Bild 2 passen (text_lines_while_below_538d70, solange Summe der Zeilenhöhen < h); passen alle, ist +0x20 die
//   Zahl aller Zeilen (cmp/jle vor 0x51cef4). Test in tests/ui/test_frontend_flow.cpp.
//   Offen: Xenograph (crossfade_texts_draw_51dc70, Bug-Liste über entry1c_next_state1_52b520), die Ansage des Levels
//   (+0x1c, sound_play_dialogue_4f4c30 im ersten Takt; FrontEndHost hat dafür keinen Weg).
// Seite 2, Nachbesprechung 0x2a: Rahmen MissionDebrief (20) rechts oben, Abschnitt DeBriefing in Bild 1 mit Schrift 1
//   (vermutet; 0x51ef50 nimmt Rechtecke aus den Globals 0x58af28 und 0x58af34, nicht nachgebaut).
// Strike Team 0x2b (0x520b60, Zeichner 0x5213a0, Belegung entries_apply_5215c0), auf jeder Seite:
//   Rahmen StrikeTeam (17) bei (640 - w, 480 - h). Knöpfe s1 bis s21 (Kennung 0x3a + i) gehören zu den Zugplätzen
//   36 + i (Zug +0x164 + 4 * Platz); die Plätze 36 bis 41, 42 bis 47, 48 bis 53 sind die Reihen 1 bis 3, 54 bis 56 die
//   Truppführer s19 bis s21. Farben der Knöpfe +0x20 = 0xffc8c8ff, +0x24 = 0xffc8c8c8. Belegter Platz: Normalbild =
//   Symbol der Einheit, die beiden anderen Bilder leer (entries_apply_5215c0). Symbol (entry_by_flags_4aeaf0, Symbolart
//   0, immer bei s19 bis s21): ohne Bit 2 in den Flags das Typsymbol des letzten gültigen der drei Grundtypen
//   (last_not_minus1_of3_at48_4aea90) aus common/common.b2d [UnitTypeIcons] (Bild mit dem Typnamen und Textur,
//   unit_type_icons_load_4b08e0), sonst MiscIcons 1 (Bit 8), 2 (Bit 0x10) oder 3. Symbolart 1 bis 4 (Knopf
//   STToggleIconDisplay): Typsymbol des Feldes u+0x84 + 4 * Art (Typnamen 4 bis 7). Rangsymbol (RankIcons, Kennung =
//   Rang u+0x54) rechts oben im Platz: x = rechte Kante - Breite - 2, y = obere Kante + 2 (0x55c358 = 2.0,
//   draw_slot_icon). Texte: Locale 0x41f rechtsbündig mit Schatten an Bild 400, Locale 0x420 mit Schrift 2 mittig über
//   Bild 1000, Zähler "%d/%d" (belegte Plätze 36 bis 56 / Level +0x90) mittig über Bild 2 mit Schatten, rot
//   (0xffff0000 = 0xffcfe1ff + 0x2f1e01) über der Grenze.
//   Truppführer: s19 bis s21 an, dann 3 - Level +0x94 mal den höchsten freien Führerplatz aus; die Pfeile s19up bis
//   s21down aus, bei belegtem Führerplatz an (die Prüfungen find_entry_side_down/up_accepted 0x4b0ec0, 0x4b0df0 sind
//   nicht nachgebaut, vermutet).
// Offen: LaunchTeam ist immer an, bis entry_limits_ok_529300 (Strike Team gegen interface.txt) nachgebaut ist; Auswahl
// eines Platzes (rote Markierung über Nachricht 0x17) und Umsetzen der Soldaten.
class CampaignScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x28;
    enum Page : int { kPageNone = 0, kPageBriefing = 1, kPageDebriefing = 2, kPagePlatoon = 3, kPageEquip = 4 };
    static constexpr int kStrikeSlots = 21;      // 0x15
    static constexpr int kStrikeFirstSlot = 36;  // 0x24
    static constexpr int kLineBriefingTitle = 0x423;
    static constexpr int kLineMapTitle = 0x434;
    static constexpr int kLineAutoSelect = 0x41f;
    static constexpr int kLineStrikeTitle = 0x420;
    static constexpr Argb kTitleColour = 0xff3b3b3b;
    static constexpr Argb kTextColour = 0xffcfe1ff;
    static constexpr float kTitleAngle = 1.57079637f;  // 0x3fc90fdb

    // Ein Platz des Strike Teams nach entries_apply_5215c0.
    struct StrikeSlot {
        bool used = false;
        std::string icon;  // Typname bzw. MiscIcons-Kennung als Text ("MiscIcons:3"); leer ohne Symbol
        int rank = -1;     // u+0x54
    };

    // page: erste Seite (0x13 von 0x22), b: Ergebnisdaten des Einsatzes bei Seite 2 (Modus 1, weitergereicht).
    CampaignScreen(FrontEndContext& ctx, int page, int64_t b = 0);
    ~CampaignScreen() override;
    void on_open() override;
    void tick(const input::InputFrame& in, float tick_seconds) override;
    // Zeilen für den Befehl frontend (FrontEndContext::page_info): seite, rollen, kartenmodus, karte, marken,
    // strike, symbolart und je belegtem Platz "platz N: Symbol, Rang R".
    void debug_lines(debug::Output& out) const;
    void draw(Canvas& canvas) const override;

    int page() const { return page_; }
    const FrameRefs& panel() const { return panel_; }
    const FrameRefs& debrief_panel() const { return debrief_panel_; }
    const FrameRefs& page_frame() const { return page_frame_; }
    const FrameRefs& map_frame() const { return map_frame_; }
    const FrameRefs& xenograph_frame() const { return xeno_frame_; }
    const FrameRefs& strike_team() const { return strike_team_; }
    void set_page(int page);

    int scroll() const { return scroll_; }
    int scroll_max() const { return scroll_max_; }
    int map_mode() const { return map_mode_; }
    // Lage der Karte (Bild 0 von tacmap_<Level>) in logischen Pixeln; leer ohne Karte.
    RectF map_rect() const { return map_rect_; }
    const std::array<StrikeSlot, kStrikeSlots>& strike_slots() const { return slots_; }
    int strike_count() const;
    int strike_limit() const;
    int icon_mode() const { return icon_mode_; }

    // ORIGINAL: Level, für die 0x528870 Briefing, Platoon Setup und Ausrüstung ausschaltet (c1m1c fehlt in der Liste).
    static bool restricted_level(std::string_view level);
    // Rollgrenze +0x20 aus Zeilen gesamt und Zeilen, die passen (fn_51cc70, ORIGINAL oben).
    static int briefing_scroll_max(const TextRenderer& text, std::string_view briefing, float width, float height);
    // Rest des Texts ab Zeile first wie text_lines_draw_limited_538cd0 (leer, wenn es so viele Zeilen nicht gibt).
    static std::string_view skip_lines(const TextRenderer& text, FontId font, std::string_view s, float width,
                                       int first);

private:
    void on_click(int id) override;
    void set_map_mode(int mode);
    void apply_strike_team();
    void draw_briefing(Canvas& canvas) const;
    void draw_map(Canvas& canvas) const;
    void draw_strike_team(Canvas& canvas) const;
    // Hilfsrahmen aus b2d (versteckt, nur für Texturen und Lagen ihrer Bilder).
    FrameRefs hidden_frame(std::string_view b2d, std::string_view frame, Widget* parent);

    int page_ = kPageNone;
    int first_page_;
    int64_t b_;
    FrameRefs panel_;
    FrameRefs debrief_panel_;
    FrameRefs strike_team_;
    Group* pages_layer_ = nullptr;  // Elter der Seiten, hinter dem Strike Team
    Group* page_root_ = nullptr;
    FrameRefs page_frame_;
    FrameRefs map_frame_;
    FrameRefs xeno_frame_;
    FrameRefs tacmap_;
    FrameRefs tacmap_icons_;
    FrameRefs unit_icons_;
    FrameRefs rank_icons_;
    FrameRefs misc_icons_;
    std::optional<game_data::MissionText> text_;
    int scroll_ = 0;      // +0x18: erste sichtbare Zeile der Besprechung (BriefUp/BriefDown)
    int scroll_max_ = 0;  // +0x20
    int map_mode_ = 0;    // +0xb30
    float map_time_ = 0;  // +0x10, Summe der Takte (Puls der Marken)
    RectF map_rect_;
    struct Marker {
        int icon = 0;  // 1 bis 4
        float cx = 0, cy = 0;
    };
    std::vector<Marker> markers_;
    int icon_mode_ = 0;  // Block +0x1814 des Front Ends
    std::array<StrikeSlot, kStrikeSlots> slots_{};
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
