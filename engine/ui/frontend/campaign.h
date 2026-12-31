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
// Die Optionen erscheinen nur mit ihrem Rahmen und den Knöpfen, die zurückführen (U8). Seit Welle 7 (w7-kampagne):
// Nachbesprechung mit Ergebnis und Fortschreiben des Zugs (game/campaign.h), Laden und Speichern 0x25. Seit Welle 9
// (w9-kampagne): Platoon Setup mit Reserve und Soldatenblatt, AutoSelect, Truppführer (campaign_team.cpp).
#pragma once

#include "game/campaign.h"
#include "game/units/equipment_rules.h"
#include "game_data/mission_text.h"
#include "game_data/platoon_layout.h"
#include "mission/mission_result.h"
#include "mods/menu_scripts.h"
#include "ui/editbox.h"
#include "ui/frontend/frontend_screen.h"
#include "ui/frontend/place_view.h"

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace restta::ui {
struct FrameBox;  // ui/frame_widget.h
}  // namespace restta::ui

namespace restta::ui::frontend {

// Name eines Ausgangs für Log und Debug-Befehle ("Sieg", "Niederlage" ...).
const char* outcome_name(mission::MissionOutcome o);

// 0x24 neuer Zug (entry_24_message_5266f0)
// Belegt (src/re/game/text_w24_11.cpp): Rahmen NewPlatoon (7) bei (320 - w/2, 240 - h/2). Zwei Eingabefelder
// (child_node_add_47a1d0, Schrift 0): Kennung 0x18 an Bild 3 mit Grenze 0xe für den Zugnamen (+0x58, Vorgabe
// 0x58b774), Kennung 0x19 an Bild 4 mit Grenze 0x10 für den Leutnant (+0x18, Vorgabe 0x58b780). Art 8 liest beide
// Felder (0x8a4) und schaltet NP_OK nur mit zwei nicht leeren Namen aktiv. Klicks: NP_PlatoonLeft/Right +0x98 -1/+1
// mit cycle_text_send_8a5_527010; NP_NameLeft/Right +0x9c -1/+1 im Kreis 2..0x13; NP_OK kopiert die 0x88 Byte ab +0x18
// als Vorlage nach Block +0x20 des Front Ends und schließt mit 1; NP_Cancel schließt mit 0.
// Seit Welle 9 belegt (0x5266f0, cycle_text_send_8a5_527010, panel_draw_strings_526d40): +0x98 ist das Zugabzeichen
// 0..8 (Start 0, InsigniaIcons Bild +0x98 + 1), jede Änderung setzt das Zugnamenfeld auf Locale 0x1bc + Abzeichen;
// +0x9c ist das Gesicht des Leutnants (Start Gesicht 2, Kreis 2..0x13). Gezeichnet: Zeile 0x3ef mit dem Leutnant,
// Abzeichen an Bild 1, die Überschriften 0x42f bis 0x432.
// Gesicht +0x9c an Bild 2 (Zeiger +0xac), normale Fassung (0x526d40 ruft 0x4aebb0 mit 0), seit Welle 10.
// ABWEICHUNG: Der Vorgabename des Leutnants steht nur als Spieltext in der Exe und kommt nicht ins Repo; sein Feld
// beginnt leer.
class NewPlatoonScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x24;
    static constexpr int kPlatoonBoxId = 0x18;
    static constexpr int kLieutenantBoxId = 0x19;
    static constexpr int kPlatoonLimit = 0xe;
    static constexpr int kLieutenantLimit = 0x10;
    static constexpr int kLinePlatoonNameBase = 0x1bc;     // locale_text_1bc (0x4aed30)
    static constexpr int kLineNewPlatoonGreeting = 0x3ef;  // "%s" = Leutnant
    static constexpr int kLineNewPlatoonHeadings = 0x42f;  // 0x42f..0x432

    explicit NewPlatoonScreen(FrontEndContext& ctx);
    ~NewPlatoonScreen() override;
    NewPlatoonScreen(const NewPlatoonScreen&) = delete;
    NewPlatoonScreen& operator=(const NewPlatoonScreen&) = delete;
    NewPlatoonScreen(NewPlatoonScreen&&) = delete;
    NewPlatoonScreen& operator=(NewPlatoonScreen&&) = delete;
    void on_open() override;
    void tick(const input::InputFrame& in, double tick_seconds) override;
    // Die Eingabefelder zeichnen noch nichts (ui/editbox.h): ihr Text links oben im Feld in 0xffcfe1ff (0x8aa beim
    // Anlegen in 0x5266f0), Schrift 0.
    void draw(Canvas& canvas) const override;

    const FrameRefs& frame() const { return frame_; }
    EditBox* platoon_box() const { return platoon_; }
    EditBox* lieutenant_box() const { return lieutenant_; }
    int insignia() const { return insignia_; }
    int face() const { return face_; }

private:
    void on_click(int id) override;
    void update_ok();
    void set_insignia(int value);

    FrameRefs frame_;
    FrameRefs insignia_icons_;
    EditBox* platoon_ = nullptr;
    EditBox* lieutenant_ = nullptr;
    int insignia_ = 0;  // +0x98
    int face_ = 2;      // +0x9c (face_table()[2].index, 0x5266f0)
};

// 0x25 Laden und Speichern (entry_25_message_525b70)
// Belegt (Maschinencode 0x525b70 bis 0x526380, Liste platoon_files_list_5264f0):
//   Anlegen: Rahmen LoadSaveCapaign (3) bei (0, 0); LS_LOAD_OK, LS_LOAD_CANCEL, LS_SAVE_OK, LS_SAVE_CANCEL versteckt
//     (0x830) und je nach Art (a in Create: 0 Laden, 1 Speichern, +0x24) zwei davon gezeigt (0x82f). Eingabefeld
//     (child_node_add_47a1d0, Schrift 1, Grenze 0x40) an Bild 2 des Rahmens nach +0x1c, Farbe 0xffcfe1ff (0x8aa); beim
//     Laden versteckt. Dann die Liste.
//   Liste (0x5264f0): je Platz sg0 bis sg10 (Tabelle 0x58b66c) Datei lesen (file_exists, ini_uuid_check_4af3b0,
//     fn_4af440); gültig: Text = Name +0x10, Tooltip = Locale 0x42e mit Leutnant, Zug und Leveltitel, Farbe
//     0xffcfe1ff; ungültig beim Laden: Zeile aus (0x4056e0 mit 0) und leer; beim Speichern Locale 0x42c bzw. 0x42d,
//     Farbe 0xffcf7d9b. Auswahl +0x20 = -1.
//   Klick (Sprungtabelle 0x526380 mit Index 0x526390): LS_0 bis LS_10 wählen (+0x20, Eingabefeld = Text des Platzes,
//     beim Speichern Fokus); LS_LOAD_OK liest sg<n>.plt (fn_4af440) und schreibt ihn als laufenden Zug (fn_4afa00 nach
//     0x5bb1a8 = inplay.plt), Ausblende mit der Kennung; LS_SAVE_OK liest den laufenden Zug (0x5bb1a8), setzt den Namen
//     (+0x10) aus dem Eingabefeld, schreibt ihn nach sg<n>.plt und gibt ihn wieder frei: Der laufende Zug und
//     inplay.plt behalten ihren Namen. +0x10 ist der Name des Spielstands, nicht des Zugs (+0x90 PlatoonName).
//     LS_LOAD_CANCEL, LS_SAVE_CANCEL: Ausblende.
//   Takt (Art 8): LS_LOAD_OK und LS_SAVE_OK aus, mit Auswahl und nicht leerem Eingabefeld an; Zeile der Auswahl in
//     0xffcf7d9b mit dem Text des Eingabefelds.
//   Tooltip (0x82e) über LS_n: Text 0x42e bzw. 0x42d des Platzes (call_47a170_47a510).
// Die Ergebnisse wertet 0x22 so aus, als hätte ein anderer Bildschirm geendet (front_end.cpp): LS_LOAD_OK, LS_SAVE_OK,
// LS_SAVE_CANCEL wie "Hauptmenü mit 0" (Weiterspielen), LS_LOAD_CANCEL wie "Übersicht mit 0x1c" (zurück).
// Laden über die Dateischicht (erste Wurzel sind die eigenen Stände, Entscheidung 13.14), Schreiben über
// FrontEndHost::write_platoon("sg<n>.plt" bzw. "inplay.plt").
// Vereinfacht: Der laufende Zug für LS_SAVE_OK ist der im Speicher (gleich inplay.plt, Kopf von front_end.cpp); die
// Markierung "gespeichert" (+0x28, Text 0x429 in Rot) ist nicht nachgebaut; die geschriebenen Dateien nennt der Befehl
// campaign (Zeile gespeichert).
class LoadSaveScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x25;
    static constexpr int kNameBoxId = 0x25;       // eigene Kennung des Eingabefelds (das Original hält es nur in +0x1c)
    static constexpr int kNameLimit = 0x40;       // Grenze des Eingabefelds (push 0x40 bei 0x525eac)
    static constexpr int kLineLoadTitle = 0x3eb;  // widget_draw_5263a0
    static constexpr int kLineSaveTitle = 0x3ec;
    static constexpr Argb kTextColour = kUiTextColour;
    static constexpr Argb kEmptyColour = 0xffcf7d9b;
    LoadSaveScreen(FrontEndContext& ctx, bool save);
    void on_open() override;
    void tick(const input::InputFrame& in, double tick_seconds) override;
    void draw(Canvas& canvas) const override;

    const FrameRefs& frame() const { return frame_; }
    int selection() const { return selection_; }
    EditBox* name_box() const { return name_; }
    // Text der Zeile slot wie +0x2c + slot * 0x40 (leer bei ungültigem Platz beim Laden).
    const std::string& slot_text(int slot) const { return texts_[static_cast<size_t>(slot)]; }
    const std::optional<game_data::PlatoonFile>& slot_platoon(int slot) const {
        return slots_[static_cast<size_t>(slot)];
    }
    // Dateiname ohne Ordner wie FrontEndHost::write_platoon ihn erwartet ("sg3.plt").
    static std::string slot_file_name(int slot);

private:
    void on_click(int id) override;
    void on_widget(const WidgetEvent& e) override;
    void read_list();

    bool save_;
    FrameRefs frame_;
    EditBox* name_ = nullptr;
    int selection_ = -1;  // +0x20
    std::array<std::optional<game_data::PlatoonFile>, game_data::kSaveSlotCount> slots_;
    std::array<std::string, game_data::kSaveSlotCount> texts_;
    std::array<std::string, game_data::kSaveSlotCount> infos_;
};

// 0x27 Übersicht (entry_27_message_529420)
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

// 0x28 Kampagne (entry_28_message_528870)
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
//   Zeichnen: Leiste mit Kopfzeile 0x433 (Farbe 0xffe3f5ff, Schatten) mittig über ihrem Bild 1; ab Bild 2 je Typ mit
//     [mandatory] eine Zeile "%d/%d %s%s" (0x58b808: Zahl im Strike Team, verlangte Zahl, Typname = Locale 0 + 1 + Typ,
//     "s" bei einer verlangten Zahl ungleich 1), offen rot, erfüllt grau; ohne Pflicht Zeile 0x403.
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
//     Bild 2: Abschnitt Briefing ab Zeile +0x18 (text_lines_draw_limited_538cd0 überspringt, 0x538c40 zeichnet den
//     Rest) Bild 1000: Locale 0x423 mit Schrift 2, Farbe 0xff3b3b3b, um pi/2 gedreht (0x5bcb18 = 0x3fc90fdb), Drehpunkt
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
//   Xenograph (campaign_xenograph.cpp, crossfade_texts_draw_51dc70): the bugs of interface.txt [bugs] in type order, at
//   start the first; XenographBugUp/Down (0x0d/0x0e) step, no wrap-around, the old one fades out over 1/3 s. Picture:
//   the bitmap of the type in the frame BugIcon at picture 1; name (locale line of the type up to ':', red) at picture
//   2, description wrapped into picture 3; title locale 0x435 over picture 1000. The b2d has no buttons for
//   XenographTextUp/Down. The original has no other unit database.
//   Offen: die Ansage des Levels
//   (+0x1c, sound_play_dialogue_4f4c30 im ersten Takt; FrontEndHost hat dafür keinen Weg).
// Seite 2, Nachbesprechung 0x2a (entry_2a_message_51e550, Zeichner unit_screen_draw_51ecc0; seit Welle 7):
//   Anlegen: Ergebnisblock b (0x2a4 Byte ab 0x5b7bd8) nach +0x30; Rahmen MissionDebrief (20) ohne rect_update_all,
//     also bei (0, 0) links (Korrektur zu Welle 6, dort rechts oben vermutet), Upgrades (31) bei (640 - w, 0)
//     versteckt, Strike Team (17) versteckt, ExitDebrief versteckt; Lagen der Texte über die Tabelle 0x58af28
//     (table_resolve_4037b0: Paare Rahmen und Bildkennung, Rahmen 20 Bild 1 und 2, Rahmen 29 MissionResults Bilder 1,
//     20, 30 bis 41). Missionstext, Rollgrenze +0x1c wie die Besprechung (Schrift 0, ORIGINAL dort), Musik 6,
//     debriefing_score_platoon_51f9b0 (game/campaign.h).
//   Zeichnen: MissionDebrief, dann 0x51ef50: Leveltitel an Bild 400 (Schrift 1, 0xffcfe1ff), Ziele in Bild 1
//     (0xffffae00), Nachbesprechungstext in Bild 2 ab Zeile +0x18 (DebriefUp 0x1f, DebriefDown 0x20). Zustand +0x2d8:
//     außer 2 MissionResults (29) bei (640 - w, 0) mit Locale 0x421 (Schrift 2, 0xff3b3b3b) mittig über Bild 1000;
//     in 1 der Soldat +0x2f4 (0x51f080): "Rang Name" (0x56c64c, Rang = Locale 0x1a7 + 1 + Rang) an Bild 1, die
//     Beschriftungen 0x1e1 bis 0x1e5 an den Bildern 30, 32, 34, 36, 40 und die Werte "%d" rechtsbündig an 31
//     (+0x10 Tötungen), 33 (+0x08 Wanzenlöcher), 35 (+0x0c Gefangene), 37 (Faktor), 41 (+0x14 Erfahrung, rot); ein
//     Gefallener zeigt den alten Stand mit Faktor 0. In 2 Upgrades mit Locale 0x422 über Bild 1000 und ExitDebrief.
//     Zuletzt Locale 0x424 gedreht an Bild 1000 von MissionDebrief (Schrift 2, wie 0x423 der Besprechung).
//   Ende (Art 2): replace_field18_by_field304_51fce0, dann schreibt 0x22 nichts mehr; ExitDebrief (0x11) lädt den Zug
//     neu und öffnet die Übersicht mit dem nächsten Level.
//   Seit Welle 8 (w8-nachbesprechung): Zählung wie das Original über game::DebriefTally (Ablauf und Zeiten im Kopf
//     dort): 2 s Warten, je Soldat 1,5 s Zählen (Werte mal +0x2ec * 2/3), neue Medaillen mit Ton 0x3d, Gefallene mit
//     Bild aus DBOverlays (Rahmen 30, Bild 1 bis 3 an Bild 60 von MissionResults) und Ton 0x3e bis 0x40, Beförderung
//     als Locale 0x3ed mit dem neuen Rang in Rot über Bild 50; Escape und Leertaste überspringen (ORIGINAL, 0x51ea72).
//     Medaillen: Bilder 0 bis 7 von MedalIcons (common.b2d, icon_tables_load_4ae7e0 über table_entry_4aeb90) an den
//     Bildern 10 bis 17 von MissionResults, Name der neuen Medaille Locale 0x1c6 + i mittig über Bild 18 in Rot.
//     Zustand 2: Upgrades (31) mit Locale 0x422, 0x1e7 (Zugname), 0x1e8, 0x1e9, den 14 Zeilen der Tabelle 0x56d318
//     (Name Locale-Zeile = Grundtyp an den Bildern 10, 12, ... 30, 50, 52, 54, Kosten "%d" rechtsbündig an den Bildern
//     daneben), 0x1ea (bzw. 0x3ee mit 0x425/0x426 nach Neustarts) an Bild 102 und den UP (+0x2fc) rechtsbündig an Bild
//     103; Knöpfe UG0 bis UG13 kaufen und geben zurück (game::toggle_upgrade). Nach c1m2 und c3m7 sind sie aus
//     (+0x300 = 0, game::upgrades_allowed).
//   Seit Welle 10: das Gesicht des Soldaten an Bild 20 (0x4aebb0 mit der Gesichtertabelle 0x592488, Fassung nach
//     game::units::face_lit), bei Gefallenen aus dem alten Stand, unter dem Bild aus DBOverlays.
//   Offen: die Ansage des Levels im ersten Takt (+0x30c, sound_play_dialogue_4f4c30 mit Level +0x20; FrontEndHost hat
//     keinen Weg für Sprache). Ohne Ergebnis (FrontEndHost liefert nullptr, kein Sieg oder Training) bleibt die Seite
//     wie in Welle 6: nur Text, ExitDebrief sofort, kein Schreiben.
//   Befund (Welle 8): Den Ergebnistext eines Skripts (set_string_copy_4f25b0 nach 0x5b7e90 + 0x780,
//     mission::MissionStatus::result_line) liest nur der Endbildschirm des Einsatzes 0x530d80 (Niederlage: Titel
//     0x1d1, Text = Ergebnistext oder 0x1d4; Sieg: 0x1d0 und 0x1d3), nicht die Nachbesprechung.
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
//   s21down nur an, wenn es in der Richtung einen Typ gibt (find_entry_side_down/up_accepted 0x4b0ec0, 0x4b0df0).
//   Knöpfe (0x520b60): 0x33 AutoSelect (autoselect_squad_521ae0), s19up..s21down wechseln den Spezialisten, Ziehen und
//   Ablegen zwischen den Plätzen (0x824 bis 0x826); alles in game/campaign.h.
// LaunchTeam (seit Welle 8): außer auf Seite 2 nur an, wenn game::check_launch (entry_limits_ok_529300) den Zug gegen
//   missions/<Level>/interface.txt besteht; neu geprüft beim Seitenwechsel und nach jeder Änderung der Ausrüstung
//   (Nachricht 0x14). Ohne Zug im Speicher bleibt LaunchTeam an (ABWEICHUNG: das Original liest dann hinter einem
//   Nullzeiger).
// Auswahl (seit Welle 9): gewählt ist beim Anlegen der Leutnant (best_slot_le6_4affd0 in 0x528870); Drücken auf einen
//   belegten Platz wählt den Soldaten (Nachricht 0x15), markiert ihn rot und beginnt das Ziehen. Die Auswahl hängt am
//   Soldaten: nach jeder Änderung sortiert 0x14 die Gruppen (swap_best) und die Markierung wandert mit.
//   ExitCampaign verwirft alle Änderungen (das Original lädt den Zug neu).
// Seite 3, Platoon Setup (0x2c und 0x2d): Reserve (Rahmen PlatoonSetup 18, p1 bis p36 = Plätze 0..35) bei (640 - w, 0)
//   mit dem Zugnamen über Bild 1000; Soldatenblatt (Rahmen UnitDescription 11) bei (0, 0): Rang und Name, Gesicht
//   (Bild 401, seit Welle 10), Abzeichen, Waffe, Anzug, Medaillen (MedalLeft, MedalRight rollen), Rang, Stufe,
//   Abschüsse, Einsätze, Erfahrung und die sieben Werte mit dem Anteil des Anzugs (unit_stats_compare_draw_524e90,
//   Lagen aus der Tabelle 0x58b4c0). Nicht nachgebaut: Umbenennen (Eingabefeld an Bild 400, Nachricht 0x8ab), das
//   Symbol am Zeiger beim Ziehen.
// Seite 4, Ausrüstung 0x2e (entry_2e_message_522140, Listen über unit_hires_view_setup_523f00; seit Welle 8):
//   Rahmen UnitEquip (22) bei (0, 0) (seit Welle 9 berichtigt, rect_update_all mit (0, 0)), rechts oben die Reserve,
//   UnitEquipFront (23), UnitEquipWeapon (25, eqw1 bis eqw3), UnitEquipTech (26, eqt1 bis eqt3),
//   UnitEquipWeaponInventory (27, eqi1 und eqi2 = Waffenplätze +0x88, +0x8c) und UnitEquipTechInventory (28, eqi3 und
//   eqi4 = Technik +0x90, +0x94) am selben Ursprung. Listen nach game::weapon_choices und game::tech_choices, je drei
//   sichtbar ab +0x34 bzw. +0x38 (UEWeaponUp/Down 0x7b/0x7c, UETechUp/Down 0x7d/0x7e); eqi2 nur bei zwei Waffenplätzen
//   (sonst +0x8c = -1). SetDefaultWeapons 0x7f, SetDefaultTech 0x80. Symbole der Typen aus UnitTypeIcons wie im Strike
//   Team. ABWEICHUNG: Das Original legt per Ziehen ab (Nachrichten ab 0x824, +0x1810 = 2 bzw. 3, Ablegen auf eqi1 bis
//   eqi4); hier wählt ein Klick auf eqw/eqt den Gegenstand, ein Klick auf eqi legt ihn ab (auch per Debug-Befehl
//   click). Anzüge eqs1 bis eqs7 (seit der Ausrüstungsarbeit #3251: game::suit_choices, Klick =
//   unit_slot_assign_4aeec0, Klickziel item:NAME). The tooltips name the item (locale line of its type) and, in the
//   slots of strike team and reserve, the soldier and the main weapon (campaign_tooltips.cpp). Nicht nachgebaut: das
//   3D-Modell des Soldaten (hsetup).
class CampaignScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x28;
    enum Page : int { kPageNone = 0, kPageBriefing = 1, kPageDebriefing = 2, kPagePlatoon = 3, kPageEquip = 4 };
    static constexpr int kLineBriefingTitle = 0x423;
    static constexpr int kLineMapTitle = 0x434;
    static constexpr int kLineAutoSelect = 0x41f;
    static constexpr int kLineStrikeTitle = 0x420;
    static constexpr Argb kTitleColour = 0xff3b3b3b;
    static constexpr LineStyle kTitleStyle{.font = FontId::BigItalic, .colour = kTitleColour};  // Schrift 2
    static constexpr Argb kTextColour = kUiTextColour;
    static constexpr float kTitleAngle = 1.57079637f;  // 0x3fc90fdb

    static constexpr int kLineShortRankBase = 0x1b1;  // locale_text_1b1 (0x4aecf0)
    static constexpr int kLineLevelFormat = 0x1bb;    // "%d" = Stufe (0x524e90)
    static constexpr int kLineStatBase = 0x40d;       // 0x40d..0x413: die sieben Werte
    static constexpr int kLineEquipTitle = 0x427;
    static constexpr int kLineDescriptionTitle = 0x428;  // panel_draw_title_428_524da0
    static constexpr Argb kLabelColour = 0xffff0000;
    static constexpr Argb kSelectionColour = 0x46ff0000;  // draw_slot_icons_520a00

    // Ein Platz des Strike Teams oder der Reserve nach entries_apply_5215c0 bzw. copy_entry_states_5208e0.
    struct StrikeSlot {
        bool used = false;
        std::string icon;  // Typname bzw. MiscIcons-Kennung als Text ("MiscIcons:3"); leer ohne Symbol
        int rank = -1;     // u+0x54
    };

    // page: erste Seite (0x13 von 0x22), b: Ergebnisdaten des Einsatzes bei Seite 2 (Modus 1, weitergereicht).
    CampaignScreen(FrontEndContext& ctx, int page, int64_t b = 0);
    ~CampaignScreen() override;
    CampaignScreen(const CampaignScreen&) = delete;
    CampaignScreen& operator=(const CampaignScreen&) = delete;
    CampaignScreen(CampaignScreen&&) = delete;
    CampaignScreen& operator=(CampaignScreen&&) = delete;
    void on_open() override;
    void tick(const input::InputFrame& in, double tick_seconds) override;
    // Zeilen für den Befehl frontend (FrontEndContext::page_info): seite, rollen, kartenmodus, karte, marken,
    // strike, symbolart und je belegtem Platz "platz N: Symbol, Rang R"; seit Welle 7 auf Seite 1 grenze, texte und
    // auf Seite 2 nachbesprechung, zustand, soldat und je Soldat eine Zeile.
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

    // Lua mods (campaign.*, mod_campaign.cpp): the rules of the mouse. false: not allowed now.
    bool mod_move(int from, int to);
    bool mod_equip(int slot, int place, int type);
    bool mod_research(int row);
    bool mod_researched(int row) const;
    int mod_research_row(std::string_view id) const;  // -1: no such research
    int mod_points() const;
    // The platoon the open debriefing will save, nullptr before and after it.
    game_data::PlatoonFile* mod_debrief_platoon() {
        return debrief_ && !debrief_finished_ ? &debrief_->after : nullptr;
    }

    int scroll() const { return scroll_; }
    int scroll_max() const { return scroll_max_; }
    int map_mode() const { return map_mode_; }
    int xeno_type() const { return xeno_type_; }  // +0xb3c: bug on the Xenograph, -1 none
    // Lage der Karte (Bild 0 von tacmap_<Level>) in logischen Pixeln; leer ohne Karte.
    RectF map_rect() const { return map_rect_; }
    const std::array<StrikeSlot, game_data::kStrikeTeamSlots>& strike_slots() const { return slots_; }
    int strike_count() const;
    int strike_limit() const;
    const std::array<StrikeSlot, game_data::kReserveSlotCount>& roster_slots() const { return roster_slots_; }
    int roster_count() const;
    const FrameRefs& roster() const { return roster_; }
    int icon_mode() const { return icon_mode_; }

    // Nachbesprechung (seit Welle 7)
    static constexpr Argb kObjectivesColour = 0xffffae00;
    static constexpr int kLineMedalBase = 0x1c6;     // Name der Medaille i: locale_text_1c6 (0x4aed50)
    static constexpr int kLinePromoted = 0x3ed;      // "%s" = neuer Rang (0x51f080)
    static constexpr int kLineUpgradesHead = 0x1e7;  // "%s" = Zugname (+0x90), rows_14_draw_51fdd0
    static constexpr int kLineUpgradesWeapons = 0x1e8;
    static constexpr int kLineUpgradesTech = 0x1e9;
    static constexpr int kLineUpgradesPoints = 0x1ea;
    static constexpr int kLineUpgradesRetries = 0x3ee;  // "%d" Neustarts, "%s" 0x425 (einer) bzw. 0x426
    // Stand des Einsatzes für game/campaign aus dem Ergebnis der Engine (Platz = SoldierResult::platoon_slot; Plätze
    // 0..20 werden wie 36..56 gelesen, siehe campaign.cpp). Dazu Wiederholungen und die Orden der
    // Skripte.
    static game::CampaignResult campaign_result(const mission::MissionResult& r);
    const std::optional<game::Debriefing>& debriefing() const { return debrief_; }
    const game::units::CareerRules* career() const { return ctx().career(); }
    const game::DebriefTally& tally() const { return tally_; }
    // +0x2d8: Zustand der Zählung (game::DebriefTally); ohne Ergebnis 2 (ExitDebrief sofort, wie Welle 6).
    int debrief_state() const { return debrief_ ? tally_.state() : 2; }
    int result_slot() const { return debrief_ ? tally_.slot() : -1; }  // +0x2f4: Platz 0..20, -1 keiner
    int debrief_scroll() const { return debrief_scroll_; }
    int debrief_scroll_max() const { return debrief_scroll_max_; }
    const FrameRefs& results_frame() const { return results_frame_; }
    const FrameRefs& upgrades_frame() const { return upgrades_frame_; }

    // Start und Ausrüstung (seit Welle 8)
    const game::LaunchCheck& launch_check() const { return launch_; }
    // Zeile des Kastens in der Leiste (slot_list_draw_529020): ein Typ mit [mandatory].
    struct Required {
        int type = 0;
        int have = 0;  // count_slots_or_matching_529280
        int need = 0;  // Eintrag +0x10
        bool reached = false;
    };
    const std::vector<Required>& required() const { return required_; }
    static constexpr int kLineNoRequired = 0x403;  // keine Pflichtausrüstung
    static constexpr Argb kRequiredOpen = 0xffff0000;
    static constexpr Argb kRequiredDone = 0xff67707f;     // 0xff68707f - 0x10000
    int selected_slot() const { return selected_slot_; }  // Zugplatz 0..56 des gewählten Soldaten, -1 keiner
    // Sichtbare Einträge der Listen (Typ, -1 leer) und der gewählte Gegenstand (Klick auf eqw/eqt), -1 keiner.
    const std::array<int, 3>& weapon_list() const { return weapon_shown_; }
    const std::array<int, 3>& tech_list() const { return tech_shown_; }
    const std::array<int, 7>& suit_list() const { return suit_shown_; }  // eqs1 bis eqs7, Typ oder -1
    int picked_item() const { return picked_; }
    int weapon_scroll() const { return weapon_scroll_; }
    int tech_scroll() const { return tech_scroll_; }

    // ORIGINAL: Level, für die 0x528870 Briefing, Platoon Setup und Ausrüstung ausschaltet (c1m1c fehlt in der Liste).
    static bool restricted_level(std::string_view level);
    // Rollgrenze +0x20 aus Zeilen gesamt und Zeilen, die passen (fn_51cc70, ORIGINAL oben).
    static int briefing_scroll_max(const TextRenderer& text, std::string_view briefing, float width, float height);
    // Umbruch eines Texts: Schrift und Breite der Zeilen.
    struct Wrap {
        FontId font = FontId::TextBlocks;
        float width = 0;
    };
    // Rest des Texts ab Zeile first wie text_lines_draw_limited_538cd0 (leer, wenn es so viele Zeilen nicht gibt).
    static std::string_view skip_lines(const TextRenderer& text, const Wrap& wrap, std::string_view s, int first);

private:
    struct Team;      // Soldaten und Regeln für eine Änderung (campaign_team.cpp)
    class TypeNames;  // Typnamen für die Debug-Zeilen (campaign.cpp)
    // Symbol eines Platzes: nach der Symbolart des Strike Teams oder immer das Typsymbol (Führerplätze).
    enum class SlotSymbol : uint8_t { ByMode, Base };
    void on_click(int id) override;
    void on_press(int id) override;
    // Tooltips naming items and soldiers (campaign_tooltips.cpp).
    void on_widget(const WidgetEvent& e) override;
    std::optional<std::string> slot_tooltip(int button) const;
    std::string item_name(int type) const;
    int shown_item(int button) const;  // type on an equipment button, -1 none
    bool slot_click(int id);           // s1..s21, p1..p36, s19up..s21down; false bei anderen Kennungen
    bool scroll_click(int id);         // BriefUp/Down, DebriefUp/Down; false bei anderen Kennungen
    void button_click(int id);         // pages, map modes, launch and exit
    // Upgrades and the research of mods (campaign_research.cpp).
    void upgrade_click(int id);
    void toggle_research(int row);
    void turn_research_page(int step);
    void tick_research(const input::InputFrame& in);
    const game::Research& research() const;
    int research_pages() const;
    std::string research_name(int row) const;
    void set_map_mode(int mode);
    // Xenograph (campaign_xenograph.cpp)
    static constexpr std::string_view kBugIconFrame = "BugIcon";
    int next_bug(int from, int step) const;  // next type under [bugs] in direction step, -1 none
    void step_bug(int step);
    void tick_xenograph(double tick_seconds);
    void draw_xenograph(Canvas& canvas) const;
    void draw_bug(Canvas& canvas, int type, float share) const;
    void debug_xeno_lines(debug::Output& out) const;
    // Seiten
    void clear_page();
    void open_briefing();
    void load_map();
    void add_map_markers(const assets::B2dFrame& tf);
    void open_debriefing();
    // Debug-Zeilen (debug_lines)
    void debug_page_lines(debug::Output& out) const;
    void debug_team_lines(debug::Output& out, TypeNames& type_name) const;
    void debug_soldier_lines(debug::Output& out) const;
    void debug_equip_lines(debug::Output& out, TypeNames& type_name) const;
    void debug_debrief_lines(debug::Output& out) const;
    void debug_result_line(debug::Output& out, const game::Debriefing& d, int i) const;
    // Plätze, Platoon Setup
    StrikeSlot apply_slot(Button* b, const game_data::SavedUnit* unit, SlotSymbol symbol);
    // Symbolbox eines Soldaten (nullptr ohne), name bekommt die Kennung für StrikeSlot::icon.
    const FrameBox* slot_icon(const game_data::SavedUnit& unit, SlotSymbol symbol, std::string& name) const;
    void apply_strike_team();
    void update_leader_arrows();
    void limit_leader_slots();
    void apply_roster();
    std::unique_ptr<Team> make_team() const;  // nullptr ohne Zug oder interface.txt
    void commit_team(Team& team);             // 0x14 mit 0: sortieren, Zug übernehmen, Anzeige und Start neu
    void select_lieutenant();
    void finish_drag();
    void run_auto_select();
    void specialist_click(int id);
    void draw_slot_marks(Canvas& canvas, const FrameRefs& frame, int first_button,
                         std::span<const StrikeSlot> slots) const;
    int slot_of_button(int id) const;  // platoon slot behind s1..s21 and p1..p36, -1 for every other button
    // Scrolling of a mod platoon (campaign_places.cpp).
    enum class Places { Strike, Reserve };
    void add_scroll_arrows(FrameRefs& refs, Places places);
    void update_scroll_arrows();
    void scroll_places(int strike_by, int reserve_by);
    void wheel_places(int notches);
    void draw_squad_numbers(Canvas& canvas) const;
    static void draw_scroll_arrows(Canvas& canvas, const FrameRefs& refs, int up_id);
    void draw_roster(Canvas& canvas) const;
    void draw_description(Canvas& canvas) const;
    // Soldatenblatt: Text bzw. Symbol an Bild id von UnitDescription (rechtsbündig an x + w).
    void sheet_text(Canvas& canvas, int id, std::string_view value, const LineStyle& style) const;
    void sheet_icon(Canvas& canvas, int id, const FrameBox* box) const;
    void draw_sheet_icons(Canvas& canvas, const game::units::Soldier& s, const game_data::UnitTypeLookup& types) const;
    void draw_sheet_rows(Canvas& canvas, const game::units::Soldier& s) const;
    void draw_sheet_stats(Canvas& canvas, const game::units::Soldier& s, const game::units::AttrTable& attr) const;
    void draw_page_title(Canvas& canvas, int frame, int line, const RectF& origin) const;
    void draw_required(Canvas& canvas) const;
    void update_medal_buttons();
    void draw_briefing(Canvas& canvas) const;
    // Besprechung und Nachbesprechung: Leveltitel an Bild 400, Ziele an 1, Text ab Zeile scroll an 2, Seitentitel.
    struct MissionPage {
        int frame = 0;
        int title_line = 0;
        Argb objectives_colour = kTextColour;
        std::string game_data::MissionText::* body = nullptr;
        int scroll = 0;
    };
    void draw_mission_page(Canvas& canvas, const MissionPage& page) const;
    void draw_map(Canvas& canvas) const;
    void draw_strike_team(Canvas& canvas) const;
    void start_debriefing();
    void finish_debriefing();
    void tick_debriefing(const input::InputFrame& in, double tick_seconds);
    void show_upgrades();
    void update_upgrade_buttons();
    void draw_debriefing(Canvas& canvas) const;
    const game_data::SavedUnit* result_unit() const;  // Soldat der Zählung (result_slot), nullptr ohne
    Portrait portrait(const game_data::SavedUnit& unit) const;
    // Text an einem Bild: links an x, rechtsbündig an x + w, mittig an x + w/2 (nach style.align).
    void text_at(Canvas& canvas, std::string_view s, const BitmapPlace& place, const LineStyle& style) const;
    void draw_results(Canvas& canvas) const;
    void draw_result_marks(Canvas& canvas) const;  // Medaillen, Gefallene, Beförderung
    void draw_mod_medal(Canvas& canvas) const;
    void draw_upgrades(Canvas& canvas) const;
    // Start und Ausrüstung
    void load_interface();
    void update_launch();
    void select_slot(int platoon_slot);
    void open_equipment();
    void refresh_equipment();
    void equip_click(int id);
    bool equip_change(int id);  // Vorgaben oder Ablegen; true, wenn sich der Zug geändert hat
    std::optional<debug::Point> item_point(std::string_view name, std::string& error);  // Klickziel item:NAME
    // Turns a list of three rows like a player until entry i shows; its row then.
    int scroll_into_view(int i, int& scroll);
    bool equip_suit(int id);  // eqs1 bis eqs7: Anzug anlegen (unit_slot_assign_4aeec0); true, wenn der Zug sich änderte
    int chapter() const;      // Kapitel der Kampagne des Levels (Leveltabelle +0xc), 0 ohne Level
    void draw_equipment(Canvas& canvas) const;
    void set_item_button(const FrameRefs& refs, int id, int type);
    // Places and devices of mods (campaign_equip_mods.cpp).
    const game::units::EquipmentRules* equipment_rules() const;
    void add_extra_places();  // the buttons eqi5 to eqi8 of the places the mods open
    static bool is_equip_button(int id);
    void refresh_places(const game::units::Soldier* s, bool spec, int weapon_slots);
    static int place_of_button(int id);     // equipment place of eqi1 to eqi8, -1 for another button
    TextureId device_icon(int type) const;  // of a device of a mod, kNoTexture for every other type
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
    FrameRefs bug_icons_;    // BugIcon, hidden
    int xeno_type_ = -1;     // +0xb3c
    int xeno_next_ = -1;     // +0xb40 while fading, else -1
    float xeno_old_ = 1.0f;  // +0xb34: opacity of +0xb3c during the fade
    FrameRefs tacmap_;
    FrameRefs tacmap_icons_;
    FrameRefs unit_icons_;
    FrameRefs rank_icons_;
    FrameRefs misc_icons_;
    std::optional<game_data::MissionText> text_;
    int scroll_ = 0;       // +0x18: erste sichtbare Zeile der Besprechung (BriefUp/BriefDown)
    int scroll_max_ = 0;   // +0x20
    int map_mode_ = 0;     // +0xb30
    double map_time_ = 0;  // +0x10, Summe der Takte (Puls der Marken)
    RectF map_rect_;
    struct Marker {
        int icon = 0;  // 1 bis 4
        float cx = 0, cy = 0;
    };
    std::vector<Marker> markers_;
    int icon_mode_ = 0;  // Block +0x1814 des Front Ends
    PlaceView places_;
    std::array<StrikeSlot, game_data::kStrikeTeamSlots> slots_{};  // as the buttons s1..s21 show them
    // Nachbesprechung
    std::optional<game::Debriefing> debrief_;
    game::DebriefTally tally_;
    bool debrief_tried_ = false;
    bool debrief_finished_ = false;
    bool upgrades_shown_ = false;
    int upgrade_page_ = 0;
    std::string research_hint_;  // tooltip shown for the hovered row
    FrameRefs results_frame_;
    FrameRefs upgrades_frame_;
    FrameRefs overlays_;          // DBOverlays (Rahmen 30), versteckt
    FrameRefs medal_icons_;       // MedalIcons aus common.b2d, versteckt
    int debrief_scroll_ = 0;      // +0x18 auf Seite 2
    int debrief_scroll_max_ = 0;  // +0x1c
    // Start und Ausrüstung
    std::optional<game_data::InterfaceTable> interface_;
    game::LaunchCheck launch_;
    std::vector<Required> required_;
    int selected_slot_ = -1;
    FrameRefs equip_front_;
    FrameRefs equip_suits_;
    FrameRefs equip_weapons_;
    FrameRefs equip_tech_;
    FrameRefs equip_weapon_inv_;
    FrameRefs equip_tech_inv_;
    std::array<int, 7> suit_shown_{-1, -1, -1, -1, -1, -1, -1};
    std::array<int, 3> weapon_shown_{-1, -1, -1};
    std::array<int, 3> tech_shown_{-1, -1, -1};
    std::array<int, 8> equip_shown_{-1, -1, -1, -1, -1, -1, -1, -1};  // items in eqi1..eqi8, by place
    int weapon_scroll_ = 0;                                           // +0x34 (p[0xd])
    int tech_scroll_ = 0;                                             // +0x38 (p[0xe])
    int picked_ = -1;
    bool picked_tech_ = false;
    // Platoon Setup (seit Welle 9)
    FrameRefs roster_;
    FrameRefs insignia_icons_;
    std::array<StrikeSlot, game_data::kReserveSlotCount> roster_slots_{};
    int drag_from_ = -1;                                   // Zugplatz, von dem gerade gezogen wird
    int medal_scroll_ = 0;                                 // +0x20 des Soldatenblatts
    std::optional<game_data::PlatoonFile> entry_platoon_;  // Zug beim Anlegen (ExitCampaign)
};

}  // namespace restta::ui::frontend
