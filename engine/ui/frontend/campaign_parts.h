// Kleine Helfer, die sich die Quellen des Kampagnenbildschirms teilen (campaign.cpp, campaign_team.cpp). Nicht für
// andere Module gedacht.
#pragma once

#include "assets/b2d.h"
#include "ui/frame_widget.h"
#include "ui/frontend/frontend_screen.h"

#include <cstddef>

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

}  // namespace restta::ui::frontend::parts
