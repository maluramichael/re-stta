// Tastaturlage: Zeichen je Positionscode für US und DE, Vertauschung Y/Z, Abbildung Unicode auf cp1252
// (docs/engine/eingabe.md 2.3, 3.5, 3.6; architektur.md 7 Text).
//
// Tasten sind Positionscodes (platform::Key = DIK-Code). Die Zeichentabellen hier sind eigene Tabellen nach den
// Standardbelegungen US und DE (T1), keine Kopie der Tabellen der Exe (0x560c40 bis 0x561040, Abweichungen im
// Test input: Zeichentabellen gegen die Exe). Die DE-Tabelle ist echt positionsgerecht: 0x15 ist z, 0x2c ist y.
// Das Original legt y und z in der DE-Tabelle wie in der US-Tabelle ab und verlässt sich auf den Y/Z-Tausch im
// Tastaturpuffer (input_swap_keys_2c_15_401a90 0x401a90). Wer Zeichen aus einem getauschten InputFrame liest, macht
// den Tausch vorher rückgängig (TextEdit tut das über InputFrame::yz_swapped).
#pragma once

#include <array>
#include <cstdint>

#include "platform/platform.h"

namespace restta::input {

using platform::Key;

// Sprache der Tastaturlage. Aus der Locale: Index 1 = Deutsch (locale_current_index 0x4017b0, docs/locale.md).
enum class Layout { English, German };

Layout layout_from_locale_index(int index);

inline uint8_t key_index(Key k) {
    return static_cast<uint8_t>(k);
}

// Zeichen (cp1252) für Positionscode und Umschalt; 0 = kein Zeichen. Codes ab 0x80 (erweiterte Tasten) und der
// Ziffernblock außer * (0x37) ergeben 0, wie in den Tabellen des Originals (0x560c40, belegte Codes bis 0x39).
// Totasten (DE ^ und ´) liefern ihr Zeichen direkt, ohne Zusammensetzen.
uint8_t char_for(Layout layout, Key key, bool shift);

// Regel von text_field_keys_406ac0: ein Code tippt nur, wenn beide Tabellen (mit und ohne Umschalt) ein Zeichen
// haben (Prüfung beider Tabellen über char_table_lookup_407010 0x407010).
bool types_char(Layout layout, Key key);

// Vertauscht Y (0x15) und Z (0x2c), wie input_swap_keys_2c_15_401a90 0x401a90 die Bytes im aktuellen Puffer.
void swap_yz(std::array<bool, 256>& keys);
Key swap_yz(Key key);

// Unicode-Codepunkt auf cp1252; 0, wenn es das Zeichen dort nicht gibt oder es ein Steuerzeichen ist
// (U+0000 bis U+001F, U+007F bis U+009F).
uint8_t cp1252_from_unicode(uint32_t codepoint);

}  // namespace restta::input
