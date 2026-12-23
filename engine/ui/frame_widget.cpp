// B2D-Rahmen als Widgets (ui/frame_widget.h). Belege im Kopf des Headers.
#include "ui/frame_widget.h"

#include "core/files.h"

#include <algorithm>
#include <memory>
#include <ranges>
#include <string>
#include <utility>

namespace restta::ui {

int name_table_lookup(std::span<const NameId> names, std::string_view name) {
    // 0x4051e0: for (i = 0; table[i].name; ++i) if (_strcmpi(table[i].name, name) == 0) return table[i].id;
    for (const NameId& n : names) {
        if (n.name.data() == nullptr) break;
        if (files::iequals(n.name, name)) return n.id;
    }
    return -1;
}

ButtonImage button_image(const FrameBox& box) {
    ButtonImage img;
    img.texture = box.texture;
    img.uv = box.uv;
    img.width = box.rect.width();
    img.height = box.rect.height();
    return img;
}

FrameWidget::FrameWidget(const RectF& rect, std::vector<FrameBox> boxes, float frame_width, float frame_height)
    : Group(rect), boxes_(std::move(boxes)), frame_width_(frame_width), frame_height_(frame_height) {}

const FrameBox* FrameWidget::find_box(int box_id) const {
    for (const FrameBox& b : boxes_)
        if (b.id == box_id) return &b;
    return nullptr;
}

void FrameWidget::draw(Canvas& canvas, const RectF& screen) const {
    // 0x53b030: Listenreihenfolge (umgekehrt zur Datei), nur Boxen mit Textur; 0x53a780 setzt die Box an
    // Ursprung + (x, y) in ihrer Größe.
    for (const FrameBox& b : boxes_) {
        if (!b.drawn()) continue;
        canvas.quad(b.texture, b.rect.offset(screen.x0, screen.y0), b.uv, colour_);
    }
}

// Textur nur bei UId >= 0 mit [T]-Abschnitt (list_c_find_c_539d40 in fn_53a030 füllt +0x30 sonst nicht) und einer
// Kennung ungleich 0 vom Texturregister.
FrameBox make_frame_box(const assets::B2dDocument& doc, const assets::B2dBitmap& b, const TextureLookup& textures) {
    FrameBox box;
    box.id = b.id;
    box.rect =
        RectF::xywh(static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w), static_cast<float>(b.h));
    box.uv = RectF{b.u, b.v, b.u + b.du, b.v + b.dv};
    if (const assets::B2dTexture* t = doc.find_texture(b.texture_uid)) {
        const std::string path = doc.texture_path(*t);
        if (!path.empty() && textures) box.texture = textures(path);
    }
    return box;
}

std::vector<FrameBox> make_frame_boxes(const assets::B2dDocument& doc, const assets::B2dFrame& frame,
                                       const TextureLookup& textures) {
    std::vector<FrameBox> boxes;
    boxes.reserve(frame.bitmaps.size());
    for (const assets::B2dBitmap& b : std::views::reverse(frame.bitmaps))
        boxes.push_back(make_frame_box(doc, b, textures));
    return boxes;
}

namespace {

// Zustandsbilder: 0x404e50 sucht den zweiten Namen in den Rahmen der Datei (list_4_find_by_name_539ed0) und legt die
// Boxen 0x64, 0x65, 0x66 nach +0x60, +0x64, +0x68; 0x405230 schickt sie mit 0x844 als Zustand 4, 2, 1, also Normal,
// Pressed, Hover (ui/button.h). Ohne Rahmen (auch " ") bleiben alle drei 0.
void set_state_images(Button& button, const assets::B2dDocument& doc, const assets::B2dFrame& states,
                      const TextureLookup& textures) {
    constexpr struct {
        int box;
        ButtonState state;
    } kStates[] = {{100, ButtonState::Normal}, {101, ButtonState::Pressed}, {102, ButtonState::Hover}};
    for (const auto& s : kStates) {
        // Untextured boxes are not drawn: map_button and pan_button have only those.
        if (const assets::B2dBitmap* b = states.find_id(s.box))
            if (const FrameBox box = make_frame_box(doc, *b, textures); box.drawn())
                button.set_image(s.state, button_image(box));
    }
}

}  // namespace

FrameRefs build_frame_widget(Widget& parent, const assets::B2dDocument& doc, const FrameSpec& spec,
                             const TextureLookup& textures) {
    FrameRefs refs;
    const assets::B2dFrame* frame = doc.find_frame(spec.frame);
    if (!frame) return refs;

    const float fw = static_cast<float>(frame->width);
    const float fh = static_cast<float>(frame->height);
    // ABWEICHUNG: Im Original hängen die Knopfknoten an der Ansicht, nicht an einem Rahmenknoten, und werden nicht auf
    // die Rahmengröße beschnitten. Hier sind sie Kinder des Rahmens, und UiRoot beschneidet Kinder auf den Elter. Das
    // Rechteck reicht darum nach rechts und unten bis über alle Knöpfe (alle 285 PB-Zeilen der Installation liegen
    // ohnehin im Rahmen, geprüft per Skript); Knöpfe links oder oberhalb des Ursprungs blieben unerreichbar.
    float w = fw, h = fh;
    if (spec.buttons) {
        for (const assets::B2dButton& pb : frame->buttons) {
            w = std::max(w, static_cast<float>(pb.x + pb.w));
            h = std::max(h, static_cast<float>(pb.y + pb.h));
        }
    }
    auto widget = std::make_unique<FrameWidget>(RectF::xywh(spec.x, spec.y, w, h),
                                                make_frame_boxes(doc, *frame, textures), fw, fh);
    widget->set_frame_name(std::string(spec.frame));
    FrameWidget& fwidget = parent.add(std::move(widget));
    refs.root = &fwidget;
    refs.width = fw;
    refs.height = fh;
    if (!spec.buttons) return refs;

    // Knöpfe in PB-Reihenfolge (0x404e50 hängt mit list_push_back hinten an, 0x405230 läuft von vorn).
    for (const assets::B2dButton& pb : frame->buttons) {
        // ORIGINAL: 0x405230 legt für Einträge mit PB-Wert (+8, gesetzt in 0x404e50) ungleich 0 keinen Knopf an.
        if (pb.value != 0) continue;
        // +0x10 = Kennung + a4 (0x405230). ABWEICHUNG: Ein unbekannter Name bleibt -1; das Original rechnet -1 + a4,
        // sein einziger Aufrufer names_lists_create_403610 übergibt aber a4 = 0, also ohne sichtbaren Unterschied.
        int id = name_table_lookup(spec.names, pb.control);
        if (id != -1) id += spec.id_offset;
        auto button = std::make_unique<Button>(RectF::xywh(static_cast<float>(pb.x), static_cast<float>(pb.y),
                                                           static_cast<float>(pb.w), static_cast<float>(pb.h)),
                                               id, ButtonMode::ClickOnRelease);
        button->set_control_name(pb.control);
        if (const assets::B2dFrame* states = doc.find_frame(pb.frame))
            set_state_images(*button, doc, *states, textures);
        // Sichtbar angelegt. Das Original versteckt die Knöpfe nach dem Anlegen (0x403610 ruft
        // input_dispatch_82f_all_4055b0(liste, 0), also Nachricht 0x830), weil das Front End alle 40 Rahmen auf
        // einmal baut und die Bildschirme ihre Knöpfe erst zeigen; build_frame baut je Bildschirm bei Bedarf.
        Button& ref = fwidget.add(std::move(button));
        refs.buttons.push_back(&ref);
    }
    return refs;
}

}  // namespace restta::ui
