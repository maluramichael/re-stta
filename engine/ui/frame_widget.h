// B2D-Rahmen als Widgets (docs/engine/oberflaeche.md 2.2, 2.6, 3.3, 3.4, Arbeitspaket U6; Skizze layout.h in 4.3).
//
// Paket w4-bildschirme, nicht eingefroren. Genutzt von ui::ScreenManager::build_frame (ui/screen_manager.h) und von
// Bildschirmen, die die Boxen eines gebauten Rahmens lesen (Ladebildschirm: Lage des Balkens). Wer nur gegen
// ui/screen.h baut, sieht FrameRefs::root als Widget; mit dynamic_cast<FrameWidget*> kommt er an die Boxen.
//
// Vorbild im Original (Nvidia-Stand, Basis 0x400000, Nachbau src/re/game/text_40.cpp und text_53.cpp):
//   names_lists_create_403610   lädt die B2D (call_53a030_zero_53a010), sucht die Rahmen der Liste
//                               (list_4_find_by_name_539ed0), lädt mit Namenstabelle die PB-Zeilen
//                               (b2d_ini_load_404e50) und legt je Rahmen mit Knöpfen die Knopfknoten an
//                               (child_nodes_create_405230)
//   list58_call_53a780_53b030   zeichnet einen Rahmen: alle Boxen der Liste +0x58 mit Textur (+0x30 != 0) in
//                               Listenreihenfolge über quad_submit_rect_53a780; die Liste steht umgekehrt zur Datei,
//                               weil list_58_new_node_539e90 vorn anhängt (architektur.md 16)
//   list_58_find_next_by_key_539f20   Box nach Kennung ab Listenanfang, also die letzte der Datei
//   name_table_lookup_4051e0    Steuername zu Kennung
#pragma once

#include "assets/b2d.h"
#include "ui/button.h"
#include "ui/canvas.h"
#include "ui/screen.h"
#include "ui/text.h"
#include "ui/widget.h"

#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::ui {

// Kennung eines Steuernamens wie name_table_lookup_4051e0 (0x4051e0): Tabelle von vorn, Vergleich mit _strcmpi
// (strcmpi_crt 0x54e130; das Spiel setzt keine Locale, also nur A bis Z ohne Groß-/Kleinschreibung, vermutet über
// den Zweig 0x5caa48 == 0), erster Treffer gewinnt, sonst -1. Ein Eintrag mit name.data() == nullptr beendet die
// Tabelle wie der Name 0 im Original; eine leere Tabelle ergibt -1 (Original: Tabelle 0).
int name_table_lookup(std::span<const NameId> names, std::string_view name);

// Eine Box (B<n>) eines gebauten Rahmens.
struct FrameBox {
    int id = 0;                      // Feld 1 der Box (+0x08): 100/101/102 bei Knopfrahmen, sonst frei
    RectF rect;                      // linke obere Ecke und Größe relativ zum Rahmen (Felder 2 bis 5)
    TextureId texture = kNoTexture;  // kNoTexture: ohne Bild (UId < 0, UId ohne [T]-Abschnitt, Textur nicht geladen)
    RectF uv;                        // u, v, u + du, v + dv (Felder 8 bis 11)

    bool drawn() const { return texture != kNoTexture; }
};

// Box b der Datei doc als FrameBox, Textur über textures (Spielpfad aus B2dDocument::texture_path; eine leere Funktion
// gilt als "keine Textur").
FrameBox make_frame_box(const assets::B2dDocument& doc, const assets::B2dBitmap& b, const TextureLookup& textures);
// Alle Boxen eines Rahmens als FrameBox in der Reihenfolge der Liste des Originals (list_58_new_node_539e90 hängt vorn
// an, also umgekehrt zur Datei).
std::vector<FrameBox> make_frame_boxes(const assets::B2dDocument& doc, const assets::B2dFrame& frame,
                                       const TextureLookup& textures);

// Box als Knopfbild (Nachricht 0x844 kopiert die Box, gezeichnet in ihrer Größe an der linken oberen Ecke).
ButtonImage button_image(const FrameBox& box);

// Ein B2D-Rahmen als Widget. Zeichnet die Boxen mit Textur; die Knöpfe aus den PB-Zeilen hängen als Kinder darunter
// und werden danach gezeichnet (UiRoot zeichnet den Elter vor den Kindern). Wird selbst nie getroffen (Group).
class FrameWidget final : public Group {
public:
    // boxes in der Reihenfolge der Liste des Originals, also umgekehrt zur Datei (build_frame_widget sorgt dafür).
    FrameWidget(const RectF& rect, std::vector<FrameBox> boxes, float frame_width, float frame_height);

    // Alle Boxen des Rahmens, auch die ohne Bild (Lage von Texten und Balken), umgekehrt zur Datei.
    const std::vector<FrameBox>& boxes() const { return boxes_; }
    // Erste Box der Liste mit dieser Kennung wie 0x539f20, bei doppelter Kennung also die letzte der Datei; nullptr,
    // wenn es keine gibt.
    const FrameBox* find_box(int box_id) const;
    // D= Breite und Höhe des Rahmens (rect kann größer sein, siehe build_frame_widget).
    float frame_width() const { return frame_width_; }
    float frame_height() const { return frame_height_; }

    // Rahmenname aus FrameSpec::frame (B2D), nur zur Anzeige (Debug-Schnittstelle, seit 3.12.).
    const std::string& frame_name() const { return frame_name_; }
    void set_frame_name(std::string name) { frame_name_ = std::move(name); }

    void draw(Canvas& canvas, const RectF& screen) const override;

    // Another picture and size of the frame (engine only: rows added to the HUD's strike team panel).
    void set_boxes(std::vector<FrameBox> boxes, float frame_width, float frame_height) {
        boxes_ = std::move(boxes);
        frame_width_ = frame_width;
        frame_height_ = frame_height;
    }

private:
    std::vector<FrameBox> boxes_;
    float frame_width_ = 0, frame_height_ = 0;
    std::string frame_name_;
    // Farbe der Bilder (Argument e von 0x53b030; das Front End zeichnet weiß, vermutet).
    Argb colour_ = 0xffffffff;
};

// Baut den Rahmen spec.frame aus doc unter parent: ein FrameWidget an (spec.x, spec.y), darunter mit spec.buttons
// je PB-Zeile ein Knopf (Button, ButtonMode::ClickOnRelease) in PB-Reihenfolge. Texturkennungen über textures
// (Spielpfad aus B2dDocument::texture_path); eine leere Funktion gilt als "keine Textur". Fehlt der Rahmen: leere
// FrameRefs, parent bleibt unverändert. Protokolliert nichts (das macht ScreenManager::build_frame).
//
// Knöpfe wie b2d_ini_load_404e50 und child_nodes_create_405230:
//   Kennung   name_table_lookup(spec.names, Steuername) + spec.id_offset, -1 bei unbekanntem Namen
//   Lage      PB x, y, w, h relativ zum Rahmen
//   Bilder    Rahmen mit dem zweiten Namen (find_frame, ohne Groß-/Kleinschreibung): Box 100 Normal, 101 Pressed,
//             102 Hover (ui/button.h); fehlt der Rahmen (auch " "), hat der Knopf keine Bilder (Trefferfläche)
//   PB-Wert   ungleich 0: kein Knopf (0x405230 überspringt Einträge mit +8 != 0; in der Installation alle 0)
FrameRefs build_frame_widget(Widget& parent, const assets::B2dDocument& doc, const FrameSpec& spec,
                             const TextureLookup& textures);

}  // namespace restta::ui
