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
//   0x82e  Tooltip: Locale-Zeile locale_get_string_offset(0xd8, id) an call_47a170_47a510 (über FrontEndHost
//          nicht erreichbar, siehe Bericht).
// Tasten wertet keiner dieser Handler aus (auch 0x52abf0 nicht); nur Eingabefelder kennen Enter und Esc. Esc schließt
// darum im Front End keinen Bildschirm.
#pragma once

#include "assets/b2d.h"
#include "game_data/platoon_file.h"
#include "mission/level_table.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/frontend_table.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace restta::ui::frontend {

// ---------------------------------------------------------------- Locale-Zeilen (locale_get_string)
inline constexpr int kLineWelcome = 0x1d5;          // Hauptmenü ohne Zug (level_select_screen_draw_52a000)
inline constexpr int kLineWelcomeBack = 0x1d6;      // Hauptmenü mit Zug, "%s" = Name des Leutnants (+0x50)
inline constexpr int kLineTrainingLabel1 = 0x1d8;   // TR_1 bis TR_4: 0x1d8 bis 0x1db (fn_52a770)
inline constexpr int kLineTrainingTitle = 0x406;    // Kopf der Trainingsauswahl (fn_52a770)
inline constexpr int kLineTrainingHeading = 0x407;  // Überschrift im Rahmen TrainingSelect (fn_52a770)
inline constexpr int kLineLevelTitleBase = 0x436;   // Übersicht: locale_get_string_offset(0x436, Levelindex) (0x5298f0)
inline constexpr int kLineControlPanelTitle = 0x433; // Kopf der Kampagnenleiste (slot_list_draw_529020)
inline constexpr int kLineTooltipBase = 0xd8;       // Tooltip: locale_get_string_offset(0xd8, Kennung)

// ---------------------------------------------------------------- Ton (Index der Effekttabelle 0x597c78 bzw. der
// Musiktabelle 0x59e218, wie FrontEndHost::play_effect und play_music)
inline constexpr int kEffectHover = 0x37;          // Sound/Effects/FrontEnd/Beep2.wav, call_4f4870_37_52b500
inline constexpr int kEffectPress = 0x38;          // Beep7.wav, call_4f4870_38_52b510
inline constexpr int kEffectCampaignPress = 0x34;  // Click 1.wav, zusätzlich beim Drücken in 0x28 (Code 0x528e89)
inline constexpr int kMusicMainMenu = 6;           // Genric theme.wav, sound_stream_play_4f5260(6) in 0x529c00
inline constexpr int kMusicCampaignFirst = 3;      // Übersicht 0x529420: Kampagne 0, 1, 2 spielt Stück 3, 4, 5

// ---------------------------------------------------------------- Kampagnenzustand
// Was das Original in Globals und im Block des Front Ends hält: 0x5bb1a4 (Training), Block +0x18 (der Zug aus der
// Datei 0x5bb1a8), Block +0x20 (Vorlage des neuen Zugs aus 0x5266f0). Die Mission ist immer der Name +0xd8 des Zugs
// ("CurrentLevel"); keine Seite wählt sie, 0x28 bestätigt sie mit LaunchTeam.
struct CampaignState {
    bool training = false;                          // 0x5bb1a4 == 1
    std::optional<game_data::PlatoonFile> platoon;  // geladener Zug (Weiterspielen, Laden)
    std::string level;                              // Name +0xd8 des Zugs, z.B. "C1M1A" oder "c1m2"
    std::string lieutenant;                         // Vorlage +0x00 (aus dem Eingabefeld 0x19)
    std::string platoon_name;                       // Vorlage +0x40 (aus dem Eingabefeld 0x18)
    int template_80 = 0;                            // Vorlage +0x80 (NP_PlatoonLeft/Right, Bedeutung offen)
    int template_84 = 0;                            // Vorlage +0x84 (NP_NameLeft/Right, 2..0x13, Bedeutung offen)
};

// Zustand des Front-End-Tasks, den alle Bildschirme sehen. Gehört dem Task (front_end.cpp).
class FrontEndContext {
public:
    explicit FrontEndContext(FrontEndHost& host);

    FrontEndHost& host;
    CampaignState campaign;
    // Ende des Tasks mit Ergebnis an die Wurzel (TaskKernel::finish, über die Warteschlange). Setzt der Task.
    std::function<void(int64_t)> finish;

    // Interface/Interface.b2d, einmal geladen wie names_lists_create_403610 in 0x52abf0 (für Bildlagen der Texte).
    const assets::B2dDocument* interface_doc() const { return interface_ ? &*interface_ : nullptr; }
    // Interface/planets.b2d, beim ersten Bedarf geladen (call_53a030_zero_53a010 in 0x529420).
    const assets::B2dDocument* planets_doc();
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
    std::optional<assets::B2dDocument> interface_;
    std::optional<assets::B2dDocument> planets_;
    bool planets_tried_ = false;
};

// "%s" im Locale-Text durch arg ersetzen wie va_format bei Zeile 0x1d6 (nur %s und %%; andere Folgen bleiben).
std::string format_line(std::string_view fmt, std::string_view arg);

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

    virtual void on_click(int id) { (void)id; }
    virtual void on_hover(int id) { (void)id; }
    virtual void on_hover_end(int id) { (void)id; }
    virtual void on_press(int id) { (void)id; }

    // Rahmen frame_index der Liste 0x58b948 aus Interface.b2d unter parent (nullptr: oberste Ebene) anlegen und nach
    // anchor ausrichten (640x480, w und h aus D=): TopLeft (0, 0), BottomRight (640 - w, 480 - h; 0x55c960,
    // 0x55c964), BottomLeft (0, 480 - h), TopRight (640 - w, 0), Center (320 - w/2, 240 - h/2; 0x55c70c, 0x55c708).
    // Verschoben wird nur der Ursprung des Rahmen-Widgets, seine Größe bleibt, wie die Verwaltung sie angelegt hat.
    FrameRefs add_frame(int frame_index, Anchor anchor = Anchor::TopLeft, Widget* parent = nullptr,
                        bool buttons = true);
    FrameRefs add_frame_from(std::string_view b2d_path, std::string_view frame, Anchor anchor, Widget* parent,
                             bool buttons);
    static void set_enabled(const FrameRefs& refs, int id, bool enabled);
    static RectF frame_rect(const FrameRefs& refs);

    // Schließen mit Ergebnis (Ausblende und Art 2 mit der Kennung); weitere Klicks danach ohne Wirkung.
    void leave(int64_t result);

    // Text mittig über einem Bild (string_draw_minus_scaled_width_5386e0 bzw. mit Schatten 0x5387f0): x = Bild-x +
    // Breite / 2 (ganzzahlig wie cdq/sar), y = Bild-y, Farbe 0xffcfe1ff, Größe 1.0, Schrift aus global_5b1910_get
    // 0x402da0. Das ist Schrift 1 "text blocks" (0x5b1910 = Schriften 0x5b190c[1], belegt w4-canvas und w4-cursor),
    // nicht Schrift 0 (Korrektur bei der Integration von Welle 4).
    void draw_centered(Canvas& canvas, std::string_view text, const assets::B2dBitmap* b, float ox, float oy,
                       bool shadow, Argb colour = 0xffcfe1ff) const;

    FrontEndContext& ctx_;
    int extra_press_effect_ = -1;  // zweiter Effekt beim Drücken (0x28: 0x34)

private:
    int64_t result_ = -1;
};

}  // namespace restta::ui::frontend
