// Tastaturlage US/DE, Y/Z-Tausch, Unicode nach cp1252 (keyboard_layout.h).
#include "input/keyboard_layout.h"

#include <utility>

namespace restta::input {

namespace {

using Table = std::array<uint8_t, 256>;

struct Tables {
    Table us{}, us_shift{}, de{}, de_shift{};
};

// Schreibt die Bytes von s ab Code start in die Tabelle (eine Tastenreihe der Standardbelegung).
constexpr void put(Table& t, int start, const char* s) {
    for (int i = 0; s[i] != 0; ++i) t[static_cast<size_t>(start + i)] = static_cast<uint8_t>(s[i]);
}

// Eigene Tabellen nach den Standardbelegungen. Reihen: 0x02 Ziffernreihe, 0x10 obere, 0x1e mittlere (bis 0x29),
// 0x2b untere Buchstabenreihe; dazu * (0x37), Leertaste (0x39) und bei DE die Taste 0x56 (< > |) der ISO-Tastatur.
// Nicht belegt wie im Original: Ziffernblock außer *, alle Codes ab 0x80, AltGr-Zeichen (Strg+Alt sperrt Zeichen).
constexpr Tables make_tables() {
    Tables t;
    put(t.us, 0x02, "1234567890-=");
    put(t.us, 0x10, "qwertyuiop[]");
    put(t.us, 0x1e, "asdfghjkl;'`");
    put(t.us, 0x2b, "\\zxcvbnm,./");
    put(t.us_shift, 0x02, "!@#$%^&*()_+");
    put(t.us_shift, 0x10, "QWERTYUIOP{}");
    put(t.us_shift, 0x1e, "ASDFGHJKL:\"~");
    put(t.us_shift, 0x2b, "|ZXCVBNM<>?");
    // DE: ß 0xdf, ´ 0xb4, ü 0xfc, ö 0xf6, ä 0xe4, § 0xa7, Ü 0xdc, Ö 0xd6, Ä 0xc4, ° 0xb0 (cp1252).
    put(t.de, 0x02,
        "1234567890"
        "\xdf"
        "\xb4");
    put(t.de, 0x10,
        "qwertzuiop"
        "\xfc"
        "+");
    put(t.de, 0x1e,
        "asdfghjkl"
        "\xf6"
        "\xe4"
        "^");
    put(t.de, 0x2b, "#yxcvbnm,.-");
    put(t.de_shift, 0x02,
        "!\""
        "\xa7"
        "$%&/()=?`");
    put(t.de_shift, 0x10,
        "QWERTZUIOP"
        "\xdc"
        "*");
    put(t.de_shift, 0x1e,
        "ASDFGHJKL"
        "\xd6"
        "\xc4"
        "\xb0");
    put(t.de_shift, 0x2b, "'YXCVBNM;:_");
    for (Table* p : {&t.us, &t.us_shift, &t.de, &t.de_shift}) {
        (*p)[0x37] = '*';
        (*p)[0x39] = ' ';
    }
    t.de[0x56] = '<';
    t.de_shift[0x56] = '>';
    return t;
}

constexpr Tables kTables = make_tables();

// cp1252 0x80 bis 0x9f: Unicode-Codepunkt je Byte, 0 = in cp1252 nicht belegt.
constexpr uint16_t kCp1252High[32] = {
    0x20ac, 0,      0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021,  // 0x80
    0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0,      0x017d, 0,       // 0x88
    0,      0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,  // 0x90
    0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0,      0x017e, 0x0178,  // 0x98
};

}  // namespace

Layout layout_from_locale_index(int index) {
    return index == 1 ? Layout::German : Layout::English;
}

uint8_t char_for(Layout layout, Key key, bool shift) {
    const uint8_t k = key_index(key);
    if (layout == Layout::German) return shift ? kTables.de_shift[k] : kTables.de[k];
    return shift ? kTables.us_shift[k] : kTables.us[k];
}

bool types_char(Layout layout, Key key) {
    constexpr bool kPlain = false;
    constexpr bool kShifted = true;
    return char_for(layout, key, kPlain) != 0 && char_for(layout, key, kShifted) != 0;
}

void swap_yz(std::array<bool, 256>& keys) {
    std::swap(keys[key_index(Key::Y)], keys[key_index(Key::Z)]);
}

Key swap_yz(Key key) {
    if (key == Key::Y) return Key::Z;
    if (key == Key::Z) return Key::Y;
    return key;
}

uint8_t cp1252_from_unicode(uint32_t codepoint) {
    if (codepoint >= 0x20 && codepoint <= 0x7e) return static_cast<uint8_t>(codepoint);
    if (codepoint >= 0xa0 && codepoint <= 0xff) return static_cast<uint8_t>(codepoint);
    if (codepoint < 0x100) return 0;  // Steuerzeichen
    for (int i = 0; i < 32; ++i)
        if (kCp1252High[i] == codepoint) return static_cast<uint8_t>(0x80 + i);
    return 0;
}

}  // namespace restta::input
