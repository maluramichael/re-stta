// Tests der Tastaturlage (docs/engine/eingabe.md 5: Zeichentabellen, Y/Z-Tausch) und der Abbildung auf cp1252.
#include "test.h"

#include "core/files.h"
#include "input/keyboard_layout.h"

#include <cstring>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace restta::input;
using restta::platform::Key;

namespace {

// Erwartete Zeichen je Taste: US, US mit Umschalt, DE, DE mit Umschalt (cp1252), nach Beschriftung der Tasten.
struct Row {
    Key key;
    uint8_t us, us_shift, de, de_shift;
};

// clang-format off
constexpr Row kRows[] = {
    {Key::D1, '1', '!', '1', '!'},
    {Key::D2, '2', '@', '2', '"'},
    {Key::D3, '3', '#', '3', 0xa7},  // §
    {Key::D4, '4', '$', '4', '$'},
    {Key::D5, '5', '%', '5', '%'},
    {Key::D6, '6', '^', '6', '&'},
    {Key::D7, '7', '&', '7', '/'},
    {Key::D8, '8', '*', '8', '('},
    {Key::D9, '9', '(', '9', ')'},
    {Key::D0, '0', ')', '0', '='},
    {Key::Minus, '-', '_', 0xdf, '?'},  // ß
    {Key::Equals, '=', '+', 0xb4, '`'},  // ´
    {Key::Q, 'q', 'Q', 'q', 'Q'},
    {Key::W, 'w', 'W', 'w', 'W'},
    {Key::E, 'e', 'E', 'e', 'E'},
    {Key::R, 'r', 'R', 'r', 'R'},
    {Key::T, 't', 'T', 't', 'T'},
    {Key::Y, 'y', 'Y', 'z', 'Z'},  // QWERTZ: an der Stelle von US-Y liegt Z
    {Key::U, 'u', 'U', 'u', 'U'},
    {Key::I, 'i', 'I', 'i', 'I'},
    {Key::O, 'o', 'O', 'o', 'O'},
    {Key::P, 'p', 'P', 'p', 'P'},
    {Key::LeftBracket, '[', '{', 0xfc, 0xdc},  // ü Ü
    {Key::RightBracket, ']', '}', '+', '*'},
    {Key::A, 'a', 'A', 'a', 'A'},
    {Key::S, 's', 'S', 's', 'S'},
    {Key::D, 'd', 'D', 'd', 'D'},
    {Key::F, 'f', 'F', 'f', 'F'},
    {Key::G, 'g', 'G', 'g', 'G'},
    {Key::H, 'h', 'H', 'h', 'H'},
    {Key::J, 'j', 'J', 'j', 'J'},
    {Key::K, 'k', 'K', 'k', 'K'},
    {Key::L, 'l', 'L', 'l', 'L'},
    {Key::Semicolon, ';', ':', 0xf6, 0xd6},   // ö Ö
    {Key::Apostrophe, '\'', '"', 0xe4, 0xc4}, // ä Ä
    {Key::Grave, '`', '~', '^', 0xb0},        // °
    {Key::Backslash, '\\', '|', '#', '\''},
    {Key::Z, 'z', 'Z', 'y', 'Y'},
    {Key::X, 'x', 'X', 'x', 'X'},
    {Key::C, 'c', 'C', 'c', 'C'},
    {Key::V, 'v', 'V', 'v', 'V'},
    {Key::B, 'b', 'B', 'b', 'B'},
    {Key::N, 'n', 'N', 'n', 'N'},
    {Key::M, 'm', 'M', 'm', 'M'},
    {Key::Comma, ',', '<', ',', ';'},
    {Key::Period, '.', '>', '.', ':'},
    {Key::Slash, '/', '?', '-', '_'},
    {Key::KpMultiply, '*', '*', '*', '*'},
    {Key::Space, ' ', ' ', ' ', ' '},
    {Key::NonUsBackslash, 0, 0, '<', '>'},
};
// clang-format on

constexpr bool kShift = true;  // Umschalt gehalten
constexpr bool kNoShift = false;

uint32_t le16(const std::vector<uint8_t>& d, size_t o) {
    return o + 2 <= d.size() ? uint32_t(d[o] | d[o + 1] << 8) : 0u;
}
uint32_t le32(const std::vector<uint8_t>& d, size_t o) {
    return o + 4 <= d.size() ? (le16(d, o) | le16(d, o + 2) << 16) : 0u;
}

// Dateiposition einer Adresse über die Abschnittstabelle hinter dem PE-Kopf bei pe; 0, wenn kein Abschnitt passt.
size_t file_offset(const std::vector<uint8_t>& d, uint32_t pe, uint32_t va) {
    const uint32_t sections = le16(d, pe + 6), opt_size = le16(d, pe + 20), image_base = le32(d, pe + 24 + 28);
    for (uint32_t i = 0; i < sections; ++i) {
        const size_t s = pe + 24 + opt_size + i * 40;
        const uint32_t vaddr = le32(d, s + 12), raw_size = le32(d, s + 16), raw_ptr = le32(d, s + 20);
        const uint32_t rva = va - image_base;
        if (rva >= vaddr && rva + 0x400 <= vaddr + raw_size) return raw_ptr + (rva - vaddr);
    }
    return 0;
}

// Abweichung einer Zeichentabelle der Exe: Tabelle (0 US, 1 US Umschalt, 2 DE, 3 DE Umschalt), Code, Wert der Exe.
struct Diff {
    int table, code, exe;
    bool operator<(const Diff& o) const {
        return table != o.table ? table < o.table : code != o.code ? code < o.code : exe < o.exe;
    }
};

// Abweichungen der vier Tabellen der Exe ab base von char_for.
std::set<Diff> table_diffs(const std::vector<uint8_t>& d, size_t base) {
    std::set<Diff> found;
    for (int t = 0; t < 4; ++t) {
        const Layout l = t < 2 ? Layout::English : Layout::German;
        const bool shift = (t & 1) != 0;
        for (int k = 0; k < 256; ++k) {
            const int exe_value = d[base + size_t(t) * 0x100 + size_t(k)];
            if (exe_value != char_for(l, static_cast<Key>(k), shift)) found.insert({t, k, exe_value});
        }
    }
    return found;
}

}  // namespace

TEST("input: Zeichentabellen US und DE je Taste") {
    std::set<int> listed;
    for (const Row& r : kRows) {
        listed.insert(key_index(r.key));
        CHECK_EQ(int(char_for(Layout::English, r.key, kNoShift)), int(r.us));
        CHECK_EQ(int(char_for(Layout::English, r.key, kShift)), int(r.us_shift));
        CHECK_EQ(int(char_for(Layout::German, r.key, kNoShift)), int(r.de));
        CHECK_EQ(int(char_for(Layout::German, r.key, kShift)), int(r.de_shift));
        CHECK_EQ(types_char(Layout::English, r.key), r.us != 0 && r.us_shift != 0);
        CHECK_EQ(types_char(Layout::German, r.key), r.de != 0 && r.de_shift != 0);
    }
    // Alle übrigen Codes, darunter Ziffernblock außer *, Steuertasten und alles ab 0x80: kein Zeichen.
    for (int k = 0; k < 256; ++k) {
        if (listed.contains(k)) continue;
        for (const Layout l : {Layout::English, Layout::German}) {
            CHECK_EQ(int(char_for(l, static_cast<Key>(k), kNoShift)), 0);
            CHECK_EQ(int(char_for(l, static_cast<Key>(k), kShift)), 0);
        }
    }
    CHECK_EQ(int(char_for(Layout::German, Key::Kp7, kNoShift)), 0);
    CHECK_EQ(int(char_for(Layout::English, Key::KpDivide, kNoShift)), 0);
    CHECK_EQ(int(char_for(Layout::English, Key::KpEnter, kShift)), 0);
}

TEST("input: Sprache aus dem Locale-Index") {
    CHECK(layout_from_locale_index(0) == Layout::English);
    CHECK(layout_from_locale_index(1) == Layout::German);
    CHECK(layout_from_locale_index(2) == Layout::English);
}

TEST("input: swap_yz tauscht nur Y und Z") {
    std::array<bool, 256> keys{};
    keys[key_index(Key::Y)] = true;
    keys[key_index(Key::A)] = true;
    swap_yz(keys);
    CHECK(keys[key_index(Key::Z)]);
    CHECK(!keys[key_index(Key::Y)]);
    CHECK(keys[key_index(Key::A)]);
    swap_yz(keys);
    CHECK(keys[key_index(Key::Y)]);
    CHECK(!keys[key_index(Key::Z)]);
    CHECK(swap_yz(Key::Y) == Key::Z);
    CHECK(swap_yz(Key::Z) == Key::Y);
    CHECK(swap_yz(Key::X) == Key::X);
}

TEST("input: Unicode auf cp1252") {
    CHECK_EQ(int(cp1252_from_unicode('A')), 'A');
    CHECK_EQ(int(cp1252_from_unicode(' ')), ' ');
    CHECK_EQ(int(cp1252_from_unicode('~')), '~');
    CHECK_EQ(int(cp1252_from_unicode(0xe4)), 0xe4);    // ä
    CHECK_EQ(int(cp1252_from_unicode(0xdf)), 0xdf);    // ß
    CHECK_EQ(int(cp1252_from_unicode(0xa0)), 0xa0);    // geschütztes Leerzeichen
    CHECK_EQ(int(cp1252_from_unicode(0xff)), 0xff);    // ÿ
    CHECK_EQ(int(cp1252_from_unicode(0x20ac)), 0x80);  // Euro
    CHECK_EQ(int(cp1252_from_unicode(0x201e)), 0x84);  // tiefes Anführungszeichen
    CHECK_EQ(int(cp1252_from_unicode(0x0178)), 0x9f);  // Y mit Trema
    CHECK_EQ(int(cp1252_from_unicode(0x2122)), 0x99);  // Markenzeichen
    // Steuerzeichen, C1-Bereich und alles außerhalb von cp1252 entfällt.
    for (const uint32_t cp :
         {0x00u, 0x09u, 0x0du, 0x1fu, 0x7fu, 0x80u, 0x85u, 0x9fu, 0x100u, 0x3b1u, 0x1f600u, 0x110000u})
        CHECK_EQ(int(cp1252_from_unicode(cp)), 0);
    // Jedes Byte ab 0x20 außer 0x7f und den fünf Lücken von cp1252 hat genau einen Codepunkt.
    int mapped = 0;
    for (uint32_t cp = 0; cp < 0x10000; ++cp)
        if (cp1252_from_unicode(cp) != 0) ++mapped;
    CHECK_EQ(mapped, 0x7f - 0x20 + 32 - 5 + 0x60);
}

// Abgleich mit den Zeichentabellen der Exe (Nvidia-Stand, 0x560c40 US, 0x560d40 US mit Umschalt, 0x560e40 DE,
// 0x560f40 DE mit Umschalt, je 256 Byte). Die Abweichungen sind bewusst: eigene Tabellen nach den
// Standardbelegungen. Ergebnis im Bericht des Pakets w2-eingabe.
TEST("input: Zeichentabellen gegen die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    const std::optional<std::vector<uint8_t>> exe = fs.read_all("StarshipTroopers.exe");
    if (!exe) SKIP("StarshipTroopers.exe fehlt");
    const std::vector<uint8_t>& d = *exe;
    const uint32_t pe = le32(d, 0x3c);
    REQUIRE(pe != 0);
    REQUIRE(le32(d, pe) == 0x4550);  // "PE\0\0"
    const size_t base = file_offset(d, pe, 0x560c40);
    if (base == 0 || base + 0x400 > d.size() || d[base + 2] != '1' || d[base + 0x10] != 'q')
        SKIP("Exe ist nicht der Nvidia-Stand (Tabelle nicht bei 0x560c40)");

    // Bekannte Abweichungen (Diff: Tabelle, Code, Wert der Exe).
    // clang-format off
    const std::set<Diff> expected = {
        {1, 0x27, ';'},  {1, 0x28, 0},                                                    // US Umschalt
        {2, 0x0d, '='},  {2, 0x15, 'y'}, {2, 0x29, '`'}, {2, 0x2b, '\\'}, {2, 0x2c, 'z'},  // DE
        {2, 0x35, '/'},  {2, 0x56, 0},
        {3, 0x03, '@'},  {3, 0x04, '#'}, {3, 0x0d, '?'}, {3, 0x15, 'Y'},  {3, 0x29, '^'},  // DE Umschalt
        {3, 0x2b, '|'},  {3, 0x2c, 'Z'}, {3, 0x33, '<'}, {3, 0x34, '>'},  {3, 0x35, '?'},
        {3, 0x56, 0},
    };
    // clang-format on
    const std::set<Diff> found = table_diffs(d, base);
    for (const Diff& f : found)
        if (!expected.contains(f))
            CHECK_EQ(std::to_string(f.table) + ":" + std::to_string(f.code), std::string("erwartet"));
    for (const Diff& e : expected)
        if (!found.contains(e))
            CHECK_EQ(std::to_string(e.table) + ":" + std::to_string(e.code), std::string("gefunden"));
}
