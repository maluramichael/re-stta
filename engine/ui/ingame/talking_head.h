// Sprechkopf des Einsatzes (Teil des HUD, ui/ingame/hud.h; docs/engine/oberflaeche.md 3.9).
//
// Original (Nvidia-Stand): eigenes Objekt (fn_530700 0x530700 lädt Common/TalkingHead.b2d, Rahmen TalkingHeadPanel
// 264x78; Zeichner widget_draw_530ae0 rechtsbündig, Gesicht in Box 1 und Text in Box 2 eingeblendet über 0.25 s). Der
// Rahmen "talkhead" in hud.b2d steht in keiner Tabelle der Exe und hat in seinem Texturausschnitt Alpha 0 (nicht
// benutzt). Seit w7-hud-ton (fn_530700 Nachricht 0x1716, widget_draw_530ae0): Gesicht = Box mit Kennung Kopf aus dem
// Rahmen TalkingHeadIcons von common/common.b2d an Box 1 (Deckkraft als Alpha), Beschriftung = Locale-Zeile +0x08 des
// STTH_DEF rechtsbündig an der rechten Kante von Box 2 in Schrift 1 mit Schatten, Farbe 0xcfe1ff (C1M1A: line908, der
// Name des Sprechers; einen Untertitel des gesprochenen Texts zeichnet das Original nicht).
#pragma once

#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/frame_widget.h"
#include "ui/text.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta::ui::ingame {

// Locale-Text einer Zeile (Engine: game_data::LocaleTable::line), leer ohne.
using LocaleText = std::function<std::string(int line)>;

// Sprechkopf, wie ihn der Ton gerade zeigt (audio::Voice: Zeile und Deckkraft, fn_530700 +0x30, +0x44, +0x38).
// head = Bild in TalkingHeadIcons, caption_line = Locale-Zeile unter dem Kopf, alpha 0..1.
struct TalkingHeadView {
    int head = -1;
    int caption_line = -1;
    float alpha = 0.0f;
};
// Leer: kein Sprechkopf.
using TalkingHeadSource = std::function<std::optional<TalkingHeadView>()>;

// Lage beim Zeichnen: rechte Kante der Anzeige, Oberkante (Höhe des oberen Kinobalkens) und die Ebenen des Canvas für
// Rahmen mit Gesicht und für die Beschriftung.
struct TalkingHeadPlace {
    float right = 0.0f;
    float top = 0.0f;
    int frame_layer = 0;
    int text_layer = 0;
};

class TalkingHead {
public:
    // Rahmen TalkingHeadIcons aus common/common.b2d (Box-Kennung = Kopf); leer: ohne Gesicht.
    void set_icons(std::vector<FrameBox> icons) { icons_ = std::move(icons); }
    bool has_icons() const { return !icons_.empty(); }
    // Rahmen TalkingHeadPanel (Listenreihenfolge) und seine Breite; leer: kein Sprechkopf.
    void set_panel(std::vector<FrameBox> boxes, float width) {
        boxes_ = std::move(boxes);
        width_ = width;
    }
    // Ohne Quelle nimmt update() MissionStatus::dialogue_def und blendet selbst in 0,25 s ein und aus (13.11).
    void set_source(TalkingHeadSource source) { source_ = std::move(source); }

    // Je Tick: Dialog, Deckkraft und Beschriftung aus dem Stand des Einsatzes.
    void update(const mission::MissionStatus& status, const LocaleText& locale);
    void draw(Canvas& canvas, const TextRenderer& text, const TalkingHeadPlace& place) const;

    // Stand nach dem letzten update.
    const TalkingHeadView& view() const { return view_; }
    // Debug-Zeilen "sprechkopf_*".
    void debug_lines(std::vector<std::string>& out) const;

private:
    const FrameBox* icon(int head) const;

    std::vector<FrameBox> boxes_;  // TalkingHeadPanel (Listenreihenfolge)
    float width_ = 0;
    std::vector<FrameBox> icons_;  // TalkingHeadIcons, Box-Kennung = Kopf
    TalkingHeadSource source_;
    TalkingHeadView view_;  // Stand nach dem letzten update
    std::string text_;      // Locale-Text von caption_line
    int number_ = -1;       // Dialog-Nummer (MissionStatus::dialogue_number)
    uint64_t ticks_ = 0;    // Ticks seit Beginn des laufenden Dialogs
};

}  // namespace restta::ui::ingame
