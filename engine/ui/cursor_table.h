// Exe-Tabelle der 31 Mauszeiger (Entscheidung 13.1, docs/engine/architektur.md 15) und die festen Zahlen, mit denen
// das Original Zeiger und Tooltip zeichnet. Nutzer: ui::MouseCursor (ui/cursor.h).
//
// Bedeutung der Felder belegt an sorted_entry_draw_479b20 0x479b20 (Nvidia-Stand, Basis 0x400000), das jedes Wort
// ab +0x04 liest (Adressen in der Tabelle 0x565e98 + 0x24 * Index):
//   +0x04 fild 0x565e9c, fiadd Cursor x 0x5b1cd8     -> linke Kante des Bildes relativ zum Mauspunkt
//   +0x08 fild 0x565ea0, fiadd Cursor y 0x5b1cdc     -> obere Kante relativ zum Mauspunkt
//   +0x0c cmp 0x565ea4, 1; jle L_479cca             -> Bildzahl; bei 1 ganze Textur, keine Animation
//   +0x10 fadd 0x565ea8 (L_479c50)                  -> u des ersten Bildes (float; nicht "unbekannt int" wie in
//                                                      docs/engine/eingabe.md 2.2, Wert in allen Einträgen 0.0)
//   +0x14 fld 0x565eac                              -> v des ersten Bildes
//   +0x18 fmul/fadd 0x565eb0                        -> Breite eines Bildes in u (Schritt je Bild)
//   +0x1c fadd 0x565eb4 (L_479c7f)                  -> Höhe eines Bildes in v (Zeilenwechsel, wenn u >= 1)
//   +0x20 fcom/fsub 0x565eb8 gegen die Zeit 0x5b1eb4 -> Sekunden je Bild
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::ui {

// Ein Eintrag der Tabelle 0x565e98 (0x24 Byte).
struct CursorSprite {
    const char* path;     // +0x00 Spielpfad der .ppm (load_cursor_sprites_47a190 über SPPD_TextureGetID)
    int offset_x;         // +0x04 Versatz der linken Kante zum Mauspunkt (Hotspot = -offset_x)
    int offset_y;         // +0x08 Versatz der oberen Kante
    int frame_count;      // +0x0c Bilder der Animation (1, 4, 8 oder 16)
    float start_u;        // +0x10 u des ersten Bildes
    float start_v;        // +0x14 v des ersten Bildes
    float frame_du;       // +0x18 Breite eines Bildes in u
    float frame_dv;       // +0x1c Höhe eines Bildes in v
    float frame_seconds;  // +0x20 Sekunden je Bild (Zeit 0x5b1eb4 in Sekunden aus frame_seconds_get)
};

inline constexpr uint32_t kCursorTableAddress = 0x565e98;
inline constexpr uint32_t kCursorTableEntrySize = 0x24;
inline constexpr int kCursorTableCount = 31;  // Schleife in 0x47a190 bis 0x5662f4

// Alle 31 Einträge in der Reihenfolge der Exe (Index = Zeigerform, input_dispatch_14_479fe0 prüft < 0x1f).
std::span<const CursorSprite, kCursorTableCount> cursor_table();
// Eintrag shape; außerhalb 0..30 der Eintrag 0.
const CursorSprite& cursor_sprite(int shape);

// Zeichnen des Zeigers (sorted_entry_draw_479b20, L_479cea): immer 32 x 32 logische Pixel, unabhängig von der
// Bildgröße (x1 = x0 + 0x55c75c, y1 = y0 + 0x55c75c), Farbe 0xffffffff (push -1).
inline constexpr float kCursorQuadSize = 32.0f;  // 0x55c75c

// Ebene des Zeigerknotens: Nachricht 1 von fn_479580 ruft swap_5b1eb0_resort_47a560(2), Sortierschlüssel = Wort 4
// des Eintrags 2 der Ebenentabelle 0x560990 (0x5609c8). Bildschirme mit Inhalt auf Eintrag 1 (1000) heben den
// Zeiger mit swap_5b1eb0_resort_47a560(0) auf Eintrag 0 (0x5609a4) und setzen ihn danach zurück
// (entry_34_message_52b9f0, fn_530d80); dafür hat MouseCursor noch keine Schnittstelle.
inline constexpr int kCursorLayer = 900;
inline constexpr int kCursorLayerOverDialog = 1100;

// Tooltip (tooltip_boxes_load_47a2a0, text_box_draw_47a330, Aufruf in sorted_entry_draw_479b20).
inline constexpr std::string_view kTooltipB2dPath = "common/common.b2d";  // 0x56665c
inline constexpr std::string_view kTooltipFrame = "ToolTipBox";            // 0x566650
// Kennungen der drei Boxen (list_58_find_next_by_key_539f20 mit 0, 1, 2): links, Mitte (auf Textbreite gestreckt),
// rechts; in common.b2d heißen sie so ("Left", "Middle", "Right").
inline constexpr int kTooltipBoxLeft = 0;
inline constexpr int kTooltipBoxMiddle = 1;
inline constexpr int kTooltipBoxRight = 2;
// Linke obere Ecke des Tooltips relativ zum Mauspunkt: x + 0, y + 0x55c758 (ohne Hotspot des Zeigers).
inline constexpr float kTooltipOffsetY = 18.0f;  // 0x55c758
// Text senkrecht mittig in der mittleren Box: (Höhe - größte Glyphenhöhe) * 0x55c308.
inline constexpr float kTooltipTextCenter = 0.5f;  // 0x55c308
// Deckkraft 0..1 mal 0x55c314, mit __ftol abgeschnitten, ergibt das Alphabyte von Rahmen und Text.
inline constexpr float kTooltipAlphaScale = 255.0f;  // 0x55c314
// Schrift: global_5b1910_get 0x402da0 liefert Feld +0x20 von 0x5b18f0, die zweite Schrift aus fonts_load_402dc0
// (Rahmen "text blocks" 0x5608d8, ui::FontId::TextBlocks).

}  // namespace restta::ui
