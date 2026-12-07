// Ladebildschirm (Klasse 0x3b, entry_3b_message_52c400, Zeichenrückruf ui_draw_progress_panel_52c760;
// docs/engine/oberflaeche.md 2.6, 3.1, Arbeitspaket U6). Paket w4-bildschirme.
//
// Nur das Aussehen. Das Protokoll des Übergangs (Blende, TransitionShown/TransitionNext, Texte, Zähler) ist der Task
// game::TransitionTask (game/transition.h); die Integration zeigt dazu diesen Bildschirm und überträgt den Zustand mit
// apply(game::TransitionState).
//
// Belegt am Nachbau (Nvidia-Stand, Basis 0x400000, src/re/game/text_w24_12.cpp und text_w23_5.cpp):
//   0x52c400 Nachricht 1   names_lists_create_403610("Interface/Interface.b2d" 0x58caf4, ..., Rahmenliste 0x58cec0,
//                          keine Knopfnamen, 4), also nur Bilder, keine Knöpfe
//   0x52c760 Zeichnen      1. schwarzes Viereck über die ganze Ansicht (view_call_53a900_404100 mit 0xff000000, ohne
//                             Textur)
//                          2. Hintergrundrahmen frames[+0x224] (0 load_1, 1 LoadingDead, 2 LoadingMissionFailed) ganz
//                             über list58_call_53ad60_scaled_53b090, Maßstab Anzeige / 640 bzw. / 480 (0x55c6f0 =
//                             1/640, 0x55c968 = 1/480), im Front End also 1
//                          3. Balken: Box 0 von load_bar (frames[3]) an der Lage der Box 3 des Hintergrundrahmens,
//                             quad_submit_scaled_53abe0 mit Faktor Fortschritt für Breite und UV-Breite (abgeschnitten,
//                             nicht gestaucht), Höhe und UV-Höhe unverändert, weiß
//                          4. Text +0x20 an Box 1 des Hintergrundrahmens, mittig über (x + w * 0.5, y), Schrift
//                             0x5b1910 (Index 1 "text blocks", vermutet über fonts_load_402dc0), Farbe +0x220, mit
//                             Schatten (string_draw_minus_scaled_width_shadow_5387f0), Format "%s" (0x56477c)
//                          5. Text +0x120 an Box 2, gesucht im Rahmen load_bar statt im Hintergrund (siehe unten)
//   Fortschritt            +0x22c / +0x228 (fild/fidiv, TransitionFlagB / TransitionFlagA), 0 bei +0x228 == 0
#pragma once

#include "game/transition.h"
#include "ui/canvas.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace restta::ui {

class FrameWidget;

inline constexpr int kLoadingScreenKind = 0x3b;
// B2D des Ladebildschirms (String 0x58caf4, auch Front End 0x52abf0).
inline constexpr std::string_view kLoadingB2dPath = "Interface/Interface.b2d";

// Rahmenliste 0x58cec0 (Nvidia-Stand): 4 Einträge zu 12 Byte {Zeiger auf Name, a, b}, a und b überall 0; gelesen von
// names_lists_create_403610 aus 0x52c400, Index = Stil (+0x224) für 0 bis 2, Index 3 der Balken. Datentest gegen die
// Exe in tests/ui/test_loading_screen.cpp.
inline constexpr int kLoadingFrameCount = 4;
inline constexpr std::array<std::string_view, kLoadingFrameCount> kLoadingFrames = {
    "load_1",                // 0 (0x58cefc)
    "LoadingDead",           // 1 (0x58c980)
    "LoadingMissionFailed",  // 2 (0x58c98c)
    "load_bar",              // 3 (0x58cef0)
};
inline constexpr int kLoadingBarFrame = 3;

// Boxkennungen im Hintergrundrahmen bzw. im Balkenrahmen (0x52c760, list_58_find_next_by_key_539f20).
inline constexpr int kLoadingTextBox = 1;      // Text 1 (+0x20), in load_1 "LoadingText"
inline constexpr int kLoadingText2Box = 2;     // Text 2 (+0x120), in load_1 "MissionName"
inline constexpr int kLoadingBarSlotBox = 3;   // Lage des Balkens, in load_1 "LoadingBar"
inline constexpr int kLoadingBarImageBox = 0;  // Bild des Balkens in load_bar

enum class LoadingStyle : uint8_t { Normal = 0, Dead = 1, MissionFailed = 2 };

class LoadingScreen : public Screen {
public:
    // text: Schrift für die beiden Zeilen; nullptr zeichnet keinen Text (Tests, Werkzeuge).
    explicit LoadingScreen(const TextRenderer* text = nullptr, const RectF& bounds = RectF::xywh(0, 0, 640, 480));

    // Stil +0x224 (TransitionStyle 0x111a): wählt den Hintergrundrahmen.
    // ABWEICHUNG: Werte außer 0, 1, 2 gelten als 0; das Original liest frames[stil] ohne Grenzprüfung.
    void set_style(int64_t style);
    LoadingStyle style() const { return style_; }
    // Fortschritt 0 bis 1. ABWEICHUNG: geklemmt; das Original zeichnet über 1 hinaus und unter 0 verkehrt.
    void set_progress(float progress);
    // Wie 0x52c760: done / total, 0 bei total == 0, danach geklemmt.
    void set_progress(int64_t done, int64_t total);
    float progress() const { return progress_; }
    // Texte und ihre Farbe (+0x20, +0x120, +0x220; die Farbe ist b der letzten Textnachricht 0x1115/0x1116).
    void set_texts(std::string_view text1, std::string_view text2, Argb colour);
    const std::string& text1() const { return text1_; }
    const std::string& text2() const { return text2_; }
    // Alles aus dem Zustand des Übergangs-Tasks: style, text1, text2, text_arg als Farbe, flag_b / flag_a.
    void apply(const game::TransitionState& s);

    // Rahmen nach Index der Rahmenliste; nullptr, wenn er fehlt oder on_open noch nicht lief.
    const FrameWidget* frame(int index) const;

    void on_open() override;
    void draw(Canvas& canvas) const override;

private:
    const TextRenderer* text_;
    LoadingStyle style_ = LoadingStyle::Normal;
    float progress_ = 0.0f;
    std::string text1_, text2_;
    Argb text_colour_ = 0xffffffff;  // 0x52c400 setzt bei Nachricht 1 über 0x1115 "" mit b = -1
    std::array<FrameWidget*, kLoadingFrameCount> frames_{};
};

}  // namespace restta::ui
