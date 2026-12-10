// Gemeinsame Teile der Bildschirme des Front Ends: Zustand des Front-End-Tasks (FrontEndContext), Grundklasse mit
// Rahmen, Ton und Text (FrontEndScreen), Locale-Zeilen, Ton-Kennungen.
//
// Belege (Nvidia-Stand, Nachbau src/re/game/text_w24_11.cpp, text_w24_12.cpp, text_w23_6.cpp, text_w23_7.cpp):
// Jeder Bildschirm des Front Ends hat im Original dieselbe Form (entry_23_message_529c00, entry_31_message_52a450,
// entry_27_message_529420, entry_24_message_5266f0, entry_28_message_528870):
//   1      Ansicht, Zeichenrückruf, Zeitgeber; Rahmen aus der Liste des Front Ends übernehmen
//          (obj_set_flag4_list_4056a0, input_dispatch_82f_all_4055b0, node_reparent_list_405710, Lage über
//          rect_update_all_405600), Einblende input_dispatch_1014_p4_404210(self, 0, 0, 1.0, 0.4)
//   0x81f  Knopf gedrückt: Effekt 0x38 (call_4f4870_38_52b510)
//   0x821  Zeiger über Knopf: Effekt 0x37 (call_4f4870_37_52b500)
//   0x823  Klick: Ausblende mit der Kennung (input_dispatch_1014_p4_404210(self, 1, id, 0, 0.4)), bei 0x1016
//          Art 2 mit der Kennung über die Warteschlange; das ist hier ScreenHost::close(result).
//   0x82e  Zeigerereignis eines Knopfs, das er nicht selbst auswertet (in jedem Takt mit Art 4, solange der Zeiger
//          über ihm steht): Tooltip Locale-Zeile locale_get_string_offset(0xd8, Kennung) an call_47a170_47a510
//          (0x22 bei 0x52b3f3, 0x29 bei 0x51d27e); hier FrontEndHost::set_tooltip. Der Mauszeiger löscht den Text bei
//          jeder Bewegung (ui/cursor.cpp) und zeigt ihn nach 0,15 s Ruhe.
// Tasten wertet keiner dieser Handler aus (auch 0x52abf0 nicht); nur Eingabefelder kennen Enter und Esc. Esc schließt
// darum im Front End keinen Bildschirm.
#pragma once

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/random.h"
#include "game/campaign.h"
#include "game/units/platoon_presets.h"
#include "game_data/platoon_file.h"
#include "mission/level_table.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/frontend_table.h"
#include "ui/frontend/image_source.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <cstdint>
#include <ctime>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::ui::frontend {

// Locale-Zeilen (locale_get_string)
inline constexpr int kLineWelcome = 0x1d5;          // Hauptmenü ohne Zug (level_select_screen_draw_52a000)
inline constexpr int kLineWelcomeBack = 0x1d6;      // Hauptmenü mit Zug, "%s" = Name des Leutnants (+0x50)
inline constexpr int kLineTrainingLabel1 = 0x1d8;   // TR_1 bis TR_4: 0x1d8 bis 0x1db (fn_52a770)
inline constexpr int kLineTrainingTitle = 0x406;    // Kopf der Trainingsauswahl (fn_52a770)
inline constexpr int kLineTrainingHeading = 0x407;  // Überschrift im Rahmen TrainingSelect (fn_52a770)
inline constexpr int kLineLevelTitleBase = 0x436;   // Übersicht: locale_get_string_offset(0x436, Levelindex) (0x5298f0)
inline constexpr int kLineControlPanelTitle = 0x433;  // Kopf der Kampagnenleiste (slot_list_draw_529020)
inline constexpr int kLineTooltipBase = 0xd8;         // Tooltip: locale_get_string_offset(0xd8, Kennung)
// Seit Welle 7 (w7-kampagne):
inline constexpr int kLineRankBase = 0x1a7;          // Rangname: locale_get_string_offset(0x1a7, Rang) (0x4aed10)
inline constexpr int kLineResultKills = 0x1e1;       // Nachbesprechung 0x51f080: Beschriftung der Tötungen (+0x10)
inline constexpr int kLineResultBugholes = 0x1e2;    // Wanzenlöcher (+0x08)
inline constexpr int kLineResultCaptured = 0x1e3;    // Gefangene (+0x0c)
inline constexpr int kLineResultObjectives = 0x1e4;  // Wert = Faktor der Zählung (0 oder 1)
inline constexpr int kLineResultExperience = 0x1e5;  // Erfahrung (+0x14), rot
inline constexpr int kLineResultsTitle = 0x421;      // 0x51ecc0: mittig über Bild 1000 von MissionResults, Schrift 2
inline constexpr int kLineUpgradesTitle = 0x422;     // 0x51ecc0: mittig über Bild 1000 von Upgrades, Schrift 2
inline constexpr int kLineDebriefTitle = 0x424;      // 0x51ecc0: gedreht an Bild 1000 von MissionDebrief
inline constexpr int kLineSaveListEntry = 0x42e;     // platoon_files_list_5264f0: Leutnant, Zug, Level (Tooltip)
inline constexpr int kLineSaveEmpty = 0x42c;         // leerer Platz beim Speichern (Text)
inline constexpr int kLineSaveEmptyInfo = 0x42d;     // leerer Platz beim Speichern (Tooltip)

// Ton (Index der Effekttabelle 0x597c78 bzw. der
// Musiktabelle 0x59e218, wie FrontEndHost::play_effect und play_music)
inline constexpr int kEffectHover = 0x37;          // Sound/Effects/FrontEnd/Beep2.wav, call_4f4870_37_52b500
inline constexpr int kEffectPress = 0x38;          // Beep7.wav, call_4f4870_38_52b510
inline constexpr int kEffectCampaignPress = 0x34;  // Click 1.wav, zusätzlich beim Drücken in 0x28 (Code 0x528e89)
inline constexpr int kMusicMainMenu = 6;           // Genric theme.wav, sound_stream_play_4f5260(6) in 0x529c00
inline constexpr int kMusicCampaignFirst = 3;      // Übersicht 0x529420: Kampagne 0, 1, 2 spielt Stück 3, 4, 5

// Kampagnenzustand
// Was das Original in Globals und im Block des Front Ends hält: 0x5bb1a4 (Training), Block +0x18 (der Zug aus der
// Datei 0x5bb1a8), Block +0x20 (Vorlage des neuen Zugs aus 0x5266f0). Die Mission ist immer der Name +0xd8 des Zugs
// ("CurrentLevel"); keine Seite wählt sie, 0x28 bestätigt sie mit LaunchTeam.
struct CampaignState {
    bool training = false;                          // 0x5bb1a4 == 1
    std::optional<game_data::PlatoonFile> platoon;  // geladener Zug (Weiterspielen, Laden)
    std::string level;                              // Name +0xd8 des Zugs, z.B. "C1M1A" oder "c1m2"
    std::string lieutenant;                         // Vorlage +0x00 (aus dem Eingabefeld 0x19)
    std::string platoon_name;                       // Vorlage +0x40 (aus dem Eingabefeld 0x18)
    int insignia = 0;                               // Vorlage +0x80: Zugabzeichen (NP_PlatoonLeft/Right, 0..8)
    int profile = 0;                                // Vorlage +0x84: Gesicht des Leutnants (NP_NameLeft/Right, 2..0x13)
};

// Was die Kampagne zuletzt getan hat (Befehl campaign, seit Welle 7).
struct CampaignInfo {
    std::string last_level;  // Level des letzten Ergebnisses (FrontEndHost::last_mission_result)
    std::string outcome;     // Ausgang des letzten Einsatzes ("Sieg", "Niederlage" ...), leer ohne Ergebnis
    bool debriefed = false;  // Nachbesprechung hat den Zug fortgeschrieben
    int score = 0;           // Punkte der letzten Nachbesprechung (score_rating_4b18f0)
    bool points_awarded = false;
    int recruits = 0;
    int fallen = 0;
    std::string next_level;  // Level nach der Nachbesprechung
    // Seit Welle 8: offener Bildschirm des Kampagnenwegs ("Übersicht", "Besprechung", "Nachbesprechung", "Ausrüstung")
    // und der Knopf, der dort weiterführt (Steuername für click, oder "key Space"); leer außerhalb.
    std::string page;
    std::string next_click;
};

// Zustand des Front-End-Tasks, den alle Bildschirme sehen. Gehört dem Task (front_end.cpp).
//
// Züge (seit Welle 6, Entscheidung 13.14 für den Ort): Das Original schreibt den Zug mit fn_4afa00 nach 0x5bb1a8
// ("platoons/training.plt" im Training, sonst "platoons/inplay.plt", entry_22_message_52abf0 Art 5):
//   - nach der Trainingsauswahl (0x31, TR_1 bis TR_4): platoon_new_preset_4af160(0x58bf4c[Kennung]), schreiben, 0x27;
//   - nach NP_OK (0x24 mit 1): platoon_new_from_template_4af050(Block +0x20), schreiben, 0x27;
//   - nach LaunchTeam (0x28 mit 9): den Zug noch einmal schreiben, dann Ende mit 1.
// Weitere Schreibstellen (Speichern 0x25, Ausrüstung, Platoon Setup) folgen mit diesen Seiten.
class FrontEndContext {
public:
    explicit FrontEndContext(FrontEndHost& host);
    ~FrontEndContext();
    FrontEndContext(const FrontEndContext&) = delete;
    FrontEndContext& operator=(const FrontEndContext&) = delete;

    FrontEndHost& host;
    CampaignState campaign;
    // Ende des Tasks mit Ergebnis an die Wurzel (TaskKernel::finish, über die Warteschlange). Setzt der Task.
    std::function<void(int64_t)> finish;

    // Zufall und Uhr neuer Züge. Das Original zieht aus dem CRT-rand des Spiels (srand(time(NULL)) in engine_init) und
    // schreibt ctime() in die Kopfzeile l2. Vorgabe: Saat aus der Uhrzeit, Ortszeit; Tests setzen beides fest.
    MsvcRand rng;
    std::function<std::tm()> clock;

    // Interface/Interface.b2d, einmal geladen wie names_lists_create_403610 in 0x52abf0 (für Bildlagen der Texte).
    const assets::B2dDocument* interface_doc() const { return interface_ ? &*interface_ : nullptr; }
    // Interface/planets.b2d, beim ersten Bedarf geladen (call_53a030_zero_53a010 in 0x529420).
    const assets::B2dDocument* planets_doc();
    // Interface/FrontEndTacMaps.b2d (tacmap_load_51d660) und common/common.b2d (icon_tables_load_4ae7e0), beim ersten
    // Bedarf geladen; nullptr, wenn die Datei fehlt.
    const assets::B2dDocument* tacmaps_doc();
    const assets::B2dDocument* common_doc();

    // Züge
    // Dateiname des laufenden Zugs ohne Ordner wie FrontEndHost::write_platoon ihn erwartet: "training.plt" im
    // Training, sonst "inplay.plt" (0x58cab0 bzw. 0x58b8ec ohne "platoons/").
    std::string_view platoon_file_name() const;
    // Neuer Trainingszug wie platoon_new_preset_4af160(preset) bzw. neuer Kampagnenzug wie
    // platoon_new_from_template_4af050 aus campaign (lieutenant, platoon_name, insignia, profile). Die Tabellen
    // units/st_db_attr.txt und units/st_promote.txt lädt der erste Aufruf; Namen der Vorlagensoldaten aus der
    // Namensdatei der Installation, sonst der Locale (game::units::installation_name_source, Entscheidung 13.10).
    // ABWEICHUNG: Fehlt eine der beiden Dateien, bricht das Original beim Start ab bzw. stürzt ab (st_promote.txt,
    // promote_table.h); hier entsteht der Zug mit leeren Werten und einer Fehlerzeile im Log.
    std::optional<game_data::PlatoonFile> new_training_platoon(int preset);
    game_data::PlatoonFile new_campaign_platoon();
    // Bytes wie fn_4afa00 mit der Uhrzeit von clock() in l2 an FrontEndHost::write_platoon(platoon_file_name()).
    bool write_platoon(const game_data::PlatoonFile& p);
    // Dasselbe unter einem anderen Namen (Speichern 0x25: "sg<n>.plt").
    bool write_platoon_as(std::string_view file_name, const game_data::PlatoonFile& p);

    // Kampagne (seit Welle 7)
    // Tabellen für game/campaign (dieselben wie für neue Züge, beim ersten Bedarf geladen); Namen der Rekruten aus
    // recruit_names. Vorgabe: die Namensdatei der Installation (Entscheidung 13.10: die Namenstabellen 0x592098 bis
    // 0x5923cc stehen nicht im Repo; ohne Datei "Name").
    game::CampaignTables campaign_tables();
    game::RecruitNameSource recruit_names;
    // restta-names.txt (game::units::NameFile), beim Anlegen gelesen; ohne Datei leer.
    const game::units::NameFile& names() const { return names_; }
    // Porträts (Gesichtertabelle 0x592488)
    // Textur zum Porträt (game::units::face_image); kNoTexture ohne Bild oder ohne ImageSource am Host.
    TextureId face_texture(int face, bool lit) const;
    // Für die Debug-Befehle: "<Gesicht> <Pfad> (Textur|ohne Textur)" bzw. "<Gesicht> ohne Bild".
    std::string face_info(int face, bool lit) const;
    CampaignInfo campaign_info;
    // Nächster Level nach dem Level des Zugs (copy_next_name_d8_4b1700, mission::next_level); leer hinter ENDGAME oder
    // ohne Eintrag.
    std::string next_level_name() const;

    // Debug-Schnittstelle (docs/engine.md)
    // Befehl "frontend" (nur lesen, Entscheidung 13.13): Zeilen "schlüssel: wert" zu Level, Zug, geschriebenen Zügen
    // und, solange eine Seite page_info setzt, deren Zustand (Kampagnenseite: Seite, Rollen, Karte, Strike Team).
    // Der Konstruktor meldet ihn am aktiven Register an (debug::active()); Tests rufen register_debug selbst.
    // Seit Welle 7 zusätzlich "campaign" (Zeilen zug, level, naechster_level, training, punkte, plaetze,
    // letzter_einsatz, ausgang, gespeichert; nur lesen).
    void register_debug(debug::Registry& registry);
    void campaign_lines(debug::Output& out) const;
    std::function<void(debug::Output&)> page_info;
    // Klickziel "item:NAME" (Autopilot, docs/autopilot.md 15): der Knopf der Ausrüstungsseite, dessen Symbol den
    // Gegenstand NAME zeigt (Anzug, Waffe, Technik; Namen des Katalogs ohne ST_UNIT_TYPE_, ohne _FEM). Die Seite
    // blättert dafür wie ein Spieler die Listen. Leer, solange keine Ausrüstungsseite offen ist.
    using ItemTarget = std::function<std::optional<debug::Point>(std::string_view, std::string&)>;
    void set_item_target(ItemTarget target) { item_target_ = std::move(target); }
    const assets::B2dFrame* interface_frame(int frame_index) const;
    // Bild mit Kennung id im Rahmen wie list_58_find_next_by_key_539f20 (bei doppelter Kennung das letzte der Datei).
    const assets::B2dBitmap* bitmap(int frame_index, int id) const;

    std::string_view line(int n) const { return host.locale().line(n); }
    // Eintrag der Leveltabelle zum Missionsnamen des Zugs oder nullptr.
    const mission::LevelEntry* level_entry() const;
    int level_index() const;

    void play_music(int track);  // sound_stream_close_all_4f5230, dann sound_stream_play_4f5260
    void stop_music();           // sound_stream_close_all_4f5230

private:
    struct UnitData;
    UnitData& unit_data();

    std::optional<assets::B2dDocument> interface_;
    std::optional<assets::B2dDocument> planets_;
    std::optional<assets::B2dDocument> tacmaps_;
    std::optional<assets::B2dDocument> common_;
    bool planets_tried_ = false;
    bool tacmaps_tried_ = false;
    bool common_tried_ = false;
    std::unique_ptr<UnitData> units_;
    std::vector<std::string> written_;  // "datei (n Byte)" je write_platoon, für den Befehl frontend
    game::units::NameFile names_;
    ImageSource* images_ = nullptr;  // der Host selbst, wenn er Bilder laden kann
    debug::Registration debug_reg_;
    ItemTarget item_target_;
    // Klickziel item:NAME über item_target_; ohne Ausrüstungsseite ein Fehlertext.
    std::optional<debug::Point> item_point(std::string_view spec, std::string& error) const;
    debug::Registration item_reg_;
    debug::Registration campaign_reg_;
};

// "%s" im Locale-Text durch arg ersetzen wie va_format bei Zeile 0x1d6 (nur %s und %%; andere Folgen bleiben).
std::string format_line(std::string_view fmt, std::string_view arg);

// Eine Zeile gedreht wie glyphs_draw_538550 mit Drehwinkel 0x5bcb18 != 0: Glyphe am Stift (Stift ab 0, y ab 0),
// um (x, y) um angle gedreht (quad_rotated_draw_53aa40; Canvas::quad_rotated mit Drehpunkt (x, y)). Braucht die
// Glyphen, die nur FontSet hat (TextRenderer kennt keine Drehung); mit einer anderen Umsetzung zeichnet die Funktion
// nichts und liefert false. Kein Beobachter-Eintrag (FontSet meldet nur draw und draw_block).
bool draw_text_rotated(const TextRenderer& text, Canvas& canvas, std::string_view s, FontId font, float x, float y,
                       float angle, Argb colour);

// Grundklasse der Bildschirme des Front Ends.
class FrontEndScreen : public Screen {
public:
    FrontEndScreen(int kind, FrontEndContext& ctx);

    void on_widget(const WidgetEvent& e) override;
    // Ergebnis, mit dem der Bildschirm sich geschlossen hat (-1 solange offen).
    int64_t result() const { return result_; }
    bool leaving() const { return result_ >= 0; }

protected:
    enum class Anchor { TopLeft, BottomRight, BottomLeft, TopRight, Center };
    // Mit den Knöpfen des Rahmens (PB der Datei) oder nur als Bild.
    enum class Buttons : uint8_t { With, Without };
    // Rahmen frame der Datei b2d_path.
    struct FrameSource {
        std::string_view b2d_path;
        std::string_view frame;
    };

    virtual void on_click(int id) { (void)id; }
    virtual void on_hover(int id) { (void)id; }
    virtual void on_hover_end(int id) { (void)id; }
    virtual void on_press(int id) { (void)id; }

    // Rahmen frame_index der Liste 0x58b948 aus Interface.b2d unter parent (nullptr: oberste Ebene) anlegen und nach
    // anchor ausrichten (640x480, w und h aus D=): TopLeft (0, 0), BottomRight (640 - w, 480 - h; 0x55c960,
    // 0x55c964), BottomLeft (0, 480 - h), TopRight (640 - w, 0), Center (320 - w/2, 240 - h/2; 0x55c70c, 0x55c708).
    // Verschoben wird nur der Ursprung des Rahmen-Widgets, seine Größe bleibt, wie die Verwaltung sie angelegt hat.
    FrameRefs add_frame(int frame_index, Anchor anchor = Anchor::TopLeft, Widget* parent = nullptr,
                        Buttons buttons = Buttons::With);
    // Wie add_frame für einen Rahmen frame aus einer beliebigen Datei.
    FrameRefs add_frame_from(const FrameSource& source, Anchor anchor, Widget* parent, Buttons buttons);
    static void set_enabled(const FrameRefs& refs, int id, bool enabled);
    static void enable(const FrameRefs& refs, int id);
    static void disable(const FrameRefs& refs, int id);
    static RectF frame_rect(const FrameRefs& refs);

    // Schließen mit Ergebnis (Ausblende und Art 2 mit der Kennung); weitere Klicks danach ohne Wirkung.
    void leave(int64_t result);

    // Text mittig über einem Bild (string_draw_minus_scaled_width_5386e0 bzw. mit Schatten 0x5387f0): x = Bild-x +
    // Breite / 2 (ganzzahlig wie cdq/sar), y = Bild-y, Farbe 0xffcfe1ff, Größe 1.0, Schrift aus global_5b1910_get
    // 0x402da0. Das ist Schrift 1 "text blocks" (0x5b1910 = Schriften 0x5b190c[1], belegt w4-canvas und w4-cursor),
    // nicht Schrift 0 (Korrektur bei der Integration von Welle 4).
    // font: Überschriften der Kampagnenseiten nehmen font_get_402d70(2) (BigItalicFont, 0x51d900, 0x5213a0).
    void draw_centered(Canvas& canvas, std::string_view text, const assets::B2dBitmap* b, float ox, float oy,
                       bool shadow, Argb colour = 0xffcfe1ff, FontId font = FontId::TextBlocks) const;
    // Eine Zeile mit Schrift, Ausrichtung, Farbe und Schatten (string_draw_5386a0 und Verwandte).
    void draw_text(Canvas& canvas, std::string_view text, float x, float y, FontId font, TextAlign align, Argb colour,
                   bool shadow = false) const;
    // Porträt mit der linken oberen Ecke (x, y), 64x64 mit der ganzen Textur in Weiß (0x4aebb0, quad_submit_53a900).
    // Ohne Textur nichts.
    void draw_face(Canvas& canvas, int face, bool lit, float x, float y) const;

    FrontEndContext& ctx_;
    int extra_press_effect_ = -1;  // zweiter Effekt beim Drücken (0x28: 0x34)

private:
    int64_t result_ = -1;
};

}  // namespace restta::ui::frontend
