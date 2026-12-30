// Spielcursor: Tabelle der 31 Zeigerbilder, Animation, Zeichnen und Tooltip (docs/engine/oberflaeche.md 2.5, 3.8,
// Arbeitspaket U9; architektur.md 12: die Abbildung Fensterpunkt zu Spielpunkt und die Tooltip-Verzögerung stehen in
// input/cursor.h, Bilder und Zeichnen hier).
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-cursor (ui/cursor.cpp, Exe-Tabelle
// ui/cursor_table.h/.cpp nach architektur.md 15). Den Systemzeiger versteckt die Engine
// (platform::Window::set_cursor_mode, Original main_wndproc 0x4021b0 mit SetCursor(nullptr)), nicht dieses Modul.
//
// Belege (Nvidia-Stand, Basis 0x400000): Tabelle 0x565e98, 31 Einträge zu 0x24 Byte, geladen von
// load_cursor_sprites_47a190; gezeichnet in sorted_entry_draw_479b20 mit animierter Kachel (Zeit 0x5b1eb4); Tooltip-
// Rahmen ToolTipBox aus common/common.b2d (tooltip_boxes_load_47a2a0), gezeichnet von text_box_draw_47a330 mit der
// Deckkraft aus input::HoverTimer; Zeigerverwalter fn_479580 (Klasse 2), Nachrichten 0x14 bis 0x17 (Bedeutung offen).
#pragma once

#include "assets/b2d.h"
#include "input/input_frame.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <memory>
#include <string>
#include <string_view>

namespace restta::ui {

inline constexpr int kCursorCount = 31;  // Einträge der Tabelle 0x565e98
// Index 0 ist der normale Zeiger (select2.ppm, oberflaeche.md 2.5).
inline constexpr int kCursorDefault = 0;
// The normal mode (ui/ingame/hover_cursor.h).
inline constexpr int kCursorHand = 1;           // hand.ppm
inline constexpr int kCursorMove = 2;           // move2.ppm
inline constexpr int kCursorMoveBlocked = 3;    // move2.ppm, lower half: crossed out
inline constexpr int kCursorAttack = 4;         // attack2.ppm
inline constexpr int kCursorSelect = 6;         // select_active.ppm
inline constexpr int kCursorSelectBlocked = 7;  // select_active.ppm, lower half: crossed out
// The modes with a command (mode_select_47e220, tables 0x566810 allowed and 0x566898 not allowed).
inline constexpr int kCursorAttackBlocked = 5;  // attack_cant.ppm
inline constexpr int kCursorHeal = 8;           // heal.ppm
inline constexpr int kCursorHealBlocked = 9;
inline constexpr int kCursorRepair = 10;  // repair.ppm
inline constexpr int kCursorRepairBlocked = 11;
inline constexpr int kCursorPickUpBug = 12;  // retrieve.ppm
inline constexpr int kCursorPickUpBugBlocked = 13;
inline constexpr int kCursorAirstrike = 14;  // airstrike.ppm
inline constexpr int kCursorAirstrikeBlocked = 15;
inline constexpr int kCursorArtillery = 16;  // attack2.ppm
inline constexpr int kCursorArtilleryBlocked = 17;
inline constexpr int kCursorMicroRocket = 18;  // attack2.ppm
inline constexpr int kCursorMicroRocketBlocked = 19;
inline constexpr int kCursorGuard = 20;  // guard.ppm
inline constexpr int kCursorGuardBlocked = 21;
inline constexpr int kCursorMedevac = 22;  // medivac.ppm
inline constexpr int kCursorMedevacBlocked = 23;
inline constexpr int kCursorControlMind = 24;  // mind_control.ppm
inline constexpr int kCursorControlMindBlocked = 25;
inline constexpr int kCursorLayMines = 26;  // lay_mine.ppm
inline constexpr int kCursorLayMinesBlocked = 27;
inline constexpr int kCursorWaypoint = 28;         // assignwaypoint.ppm (mode_select_47e220 case 0x18)
inline constexpr int kCursorWaypointBlocked = 29;  // assignwaypoint_cant.ppm
inline constexpr int kCursorAttackGround = 30;     // attackground.ppm

class MouseCursor {
public:
    MouseCursor();
    ~MouseCursor();
    MouseCursor(const MouseCursor&) = delete;
    MouseCursor& operator=(const MouseCursor&) = delete;
    MouseCursor(MouseCursor&&) = delete;
    MouseCursor& operator=(MouseCursor&&) = delete;

    // Texturen der 31 Zeigerbilder anmelden (load_cursor_sprites_47a190 über SPPD_TextureGetID).
    void load(const TextureLookup& textures);
    // Tooltip-Rahmen ToolTipBox aus common (tooltip_boxes_load_47a2a0). Ohne Aufruf: Tooltip ohne Rahmen.
    void load_tooltip_frame(const assets::B2dDocument& common, const TextureLookup& textures);

    // Zeigerbild 0..kCursorCount-1; andere Werte setzen kCursorDefault. Wechsel beginnt die Animation von vorn.
    void set_shape(int shape);
    int shape() const;
    // Tooltip-Text (cp1252); leer: keiner. Sichtbar wird er nach der Verweilzeit von input::HoverTimer.
    void set_tooltip(std::string_view text);

    // Je Logiktakt: Lage aus in.mouse() (Spielcursor in logischen Pixeln), Animation um tick_seconds weiter, Tooltip-
    // Verzögerung (input::HoverTimer::on_mouse, dann tick). Bewegt sich in ganzen Ticks (architektur.md 3).
    void tick(const input::InputFrame& in, double tick_seconds);

    float x() const;
    float y() const;
    int frame() const;  // laufendes Bild der Animation (0 bei Zeigern mit einem Bild)

    // Zeiger an der Lage samt Versatz (Hotspot) der Tabelle; konstant, darf je Bild mehrmals laufen.
    void draw(Canvas& canvas) const;
    // Tooltip neben dem Zeiger mit Rahmen und Deckkraft; nichts, solange er nicht sichtbar ist.
    void draw_tooltip(Canvas& canvas, const TextRenderer& text) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::ui
