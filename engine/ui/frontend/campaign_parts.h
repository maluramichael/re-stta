// Kleine Helfer, die sich die Quellen des Kampagnenwegs teilen (campaign.cpp, campaign_debrief.cpp,
// campaign_screens.cpp, campaign_team.cpp). Nicht für andere Module gedacht.
#pragma once

#include "assets/b2d.h"
#include "core/files.h"
#include "game_data/mission_text.h"
#include "ui/frame_widget.h"
#include "ui/frontend/frontend_screen.h"

#include <cstddef>
#include <optional>
#include <string_view>

namespace restta::ui::frontend::parts {

inline RectF bitmap_rect(const assets::B2dBitmap* b) {
    if (!b) return {};
    return RectF::xywh(static_cast<float>(b->x), static_cast<float>(b->y), static_cast<float>(b->w),
                       static_cast<float>(b->h));
}

// Rahmen-Widget eines gebauten Rahmens (ScreenManager liefert FrameWidget; Attrappen können Gruppen liefern).
inline const FrameWidget* frame_widget(const FrameRefs& refs) {
    return dynamic_cast<const FrameWidget*>(refs.root);
}

// Box zu einem Bild des B2D-Rahmens: FrameWidget hält die Boxen umgekehrt zur Datei (wie die Liste des Originals).
inline const FrameBox* box_of(const FrameWidget* w, const assets::B2dFrame& f, size_t file_index) {
    if (!w || w->boxes().size() != f.bitmaps.size() || file_index >= f.bitmaps.size()) return nullptr;
    return &w->boxes()[f.bitmaps.size() - 1 - file_index];
}

// Symbol eines Einheitentyps: Box des Bildes mit dem Typnamen im gebauten Rahmen UnitTypeIcons (icons) aus
// common/common.b2d, nullptr ohne Symbol (frame: another sheet keyed by type name, e.g. BugIcon of interface.b2d). Wie
// unit_type_icons_load_4b08e0 (0x4b08e0) mit child_find_by_name_539f70 (0x539f70): Vergleich mit _strcmpi, also ohne
// Groß-/Kleinschreibung, in der Reihenfolge der Liste (umgekehrt zur Datei, bei doppeltem Namen das letzte Bild); hat
// der Treffer keine Textur (+0x30), hat der Typ kein Symbol.
inline const FrameBox* type_icon_box(const FrameRefs& icons, const assets::B2dDocument* common, std::string_view type,
                                     std::string_view frame = kUnitTypeIcons) {
    const assets::B2dFrame* f = common ? common->find_frame(frame) : nullptr;
    if (!f || type.empty()) return nullptr;
    for (size_t k = f->bitmaps.size(); k-- > 0;) {
        if (!files::iequals(f->bitmaps[k].name, type)) continue;
        return common->find_texture(f->bitmaps[k].texture_uid) ? box_of(frame_widget(icons), *f, k) : nullptr;
    }
    return nullptr;
}

// Missionstexte zum Level des Zugs (mission_text_load_51e130); leer ohne Level oder Datei (dann eine Warnung im Log).
std::optional<game_data::MissionText> load_text(FrontEndContext& ctx);

}  // namespace restta::ui::frontend::parts
