// Trainingsauswahl, Bildschirm 0x31 (entry_31_message_52a450, Zeichenrückruf fn_52a770; docs/eingabe.md,
// docs/engine/oberflaeche.md 3.2, Arbeitspaket U7).
//
// Belegt am Nachbau (src/re/game/text_w23_7.cpp, text_w24_12.cpp):
//   Anlegen (Art 1): Rahmen TrainingSelect (Rahmen 32, +0x80 der Liste) aktiv, sichtbar, an den Bildschirm, ohne
//     rect_update_all_405600 (der Rahmen ist 640x480); Auswahl +0x18 = -1; Einblende 1.0 in 0.4 s.
//   0x821 (Zeiger über Knopf 0x93 bis 0x96): Effekt 0x37, Auswahl = Kennung - 0x93. 0x822: Auswahl = -1.
//   0x823 auf 0x92 bis 0x96 (TR_CANCEL, TR_1 bis TR_4): Ausblende, Art 2 mit der Kennung.
//   Zeichnen (0x52a770): FederalNetwork bei (0, 0), Kopf Zeile 0x406 mittig über dessen Bild 1 mit Schatten;
//     TrainingSelect bei (320 - w/2, 240 - h/2) (0x55c70c = 320.0, 0x55c708 = 240.0), Zeile 0x407 mittig über dessen
//     Bild 9; die Knöpfe; je Eintrag k = 0..3 das Bild k + 1 aus TrainingSelectIcons (Rahmen 33) an der Lage von Bild
//     2k + 1 des Rahmens TrainingSelect, Farbe weiß bei Auswahl k, sonst 0xff808080 (neg/sbb/and 0xff808081/dec),
//     und die Zeile 0x1d8 + k mittig über Bild 2k + 2.
// Umsetzung der Symbole: Die Tafel TrainingSelectIcons wird als versteckter Rahmen angelegt und in draw() je Symbol
// verschoben und auf dessen Platz beschnitten gezeichnet (Canvas::push_clip).
// ABWEICHUNG (vorläufig): Die Symbole werden nicht abgedunkelt; ScreenHost gibt keine Farbe einzelner Rahmenbilder
// heraus (Wunsch im Bericht).
#pragma once

#include "ui/frontend/frontend_screen.h"

namespace restta::ui::frontend {

class TrainingSelectScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x31;
    explicit TrainingSelectScreen(FrontEndContext& ctx);

    void on_open() override;
    void draw(Canvas& canvas) const override;

    const FrameRefs& frame() const { return select_; }
    int selection() const { return selection_; }  // +0x18
    // Platz von Symbol k (0..3) in logischen Pixeln; leer, wenn ein Bild fehlt.
    RectF icon_slot(int k) const;

private:
    void on_click(int id) override;
    void on_hover(int id) override;
    void on_hover_end(int id) override;

    FrameRefs select_;
    FrameRefs icons_;  // TrainingSelectIcons, versteckt; draw() zeichnet die Symbole einzeln
    int selection_ = -1;
};

}  // namespace restta::ui::frontend
