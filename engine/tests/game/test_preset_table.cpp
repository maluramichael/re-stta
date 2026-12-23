// Exe-Tabellen der Zugvorlagen und der Gesichter (game/units/preset_table.h): Aufbau ohne Spieldateien, jedes Feld
// jedes Eintrags gegen die Nvidia-Exe der Installation (test::ExeImage, architektur.md 15).
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/preset_table.h"
#include "game_data/locale.h"

#include <cstdint>
#include <set>
#include <span>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

constexpr bool kPlain = false;  // Porträt ohne Hervorhebung
constexpr bool kLit = true;     // Porträt hervorgehoben (_H)

int used_slots(const PresetUnits& u) {
    int n = 0;
    for (const PresetUnit& e : u) n += e.used() ? 1 : 0;
    return n;
}

// Alle Texte der Tabellen (Soldaten und Zugname).
std::vector<PresetText> all_texts() {
    std::vector<PresetText> out{kPresetPlatoonName};
    for (const PlatoonPreset& p : platoon_presets())
        for (const PresetUnit& e : p.units)
            if (e.used()) out.push_back(e.name);
    for (const PresetUnit& e : template_units())
        if (e.used()) out.push_back(e.name);
    return out;
}

constexpr uint32_t kRowSize = 0x9c;  // Zeilengröße der Attributtabelle global_5b7b3c (loadout.h)

}  // namespace

TEST("game: Vorlagentabellen, Aufbau") {
    REQUIRE(platoon_presets().size() == static_cast<size_t>(kPresetCount));
    const int expected_used[kPresetCount] = {1, 12, 12, 12};
    const char* levels[kPresetCount] = {"C1M1A", "C1M1B", "C1M1C", "C1M1D"};
    for (int i = 0; i < kPresetCount; ++i) {
        const PlatoonPreset& p = platoon_presets()[static_cast<size_t>(i)];
        CHECK_EQ(used_slots(p.units), expected_used[i]);
        CHECK_EQ(p.level, std::string_view(levels[i]));
        CHECK_EQ(p.extra_weapons, i == 1 || i == 3);
        CHECK_EQ(p.address, 0x593060u + static_cast<uint32_t>(i) * 0x2b0u);
        // Johnny führt jede Vorlage an (Platz 36, Rang 4, Gesicht 2).
        CHECK(p.units[36].used());
        CHECK_EQ(p.units[36].name.locale_line, 471);
        CHECK_EQ(p.units[36].rank, 4);
        CHECK_EQ(p.units[36].face, 2);
    }
    // Vorlagen 1 und 3 sind gleich (C1M1B und C1M1D).
    for (int s = 0; s < kPresetSlots; ++s) {
        const PresetUnit& a = platoon_presets()[1].units[static_cast<size_t>(s)];
        const PresetUnit& b = platoon_presets()[3].units[static_cast<size_t>(s)];
        CHECK(a.name == b.name && a.rank == b.rank && a.face == b.face);
    }
    CHECK_EQ(used_slots(template_units()), 19);
    CHECK(template_units()[kTemplateLeaderSlot].used());

    REQUIRE(preset_extra_weapons().size() == 12u);
    for (size_t i = 0; i < preset_extra_weapons().size(); ++i) {
        const PresetWeapon& w = preset_extra_weapons()[i];
        CHECK_EQ(w.slot, 36 + static_cast<int>(i));
        CHECK(platoon_presets()[1].units[static_cast<size_t>(w.slot)].used());
        CHECK(w.item == 190 || w.item == 167 || w.item == 170);
    }

    REQUIRE(face_table().size() == static_cast<size_t>(kFaceCount));
    int female = 0;
    for (int i = 0; i < kFaceCount; ++i) {
        const FaceEntry& f = face_table()[static_cast<size_t>(i)];
        CHECK_EQ(f.index, i);
        CHECK(f.female == 0 || f.female == 1);
        CHECK_EQ(face_is_female(i), f.female == 1);
        female += f.female;
    }
    CHECK_EQ(female, 5 + 22 + 2);  // PIFL_0..4, PIF_0..21, zwei Sonderporträts
    CHECK(!face_is_female(2));     // Johnny
    CHECK(face_is_female(84));
    CHECK(!face_is_female(-1));  // ABWEICHUNG: außerhalb der Tabelle männlich
    CHECK(!face_is_female(kFaceCount));
}

namespace {

void check_units(const test::ExeImage& exe, const PresetUnits& units, uint32_t address) {
    for (int i = 0; i < kPresetSlots; ++i) {
        const uint32_t va = address + static_cast<uint32_t>(i) * 12;
        const PresetUnit& e = units[static_cast<size_t>(i)];
        CHECK_EQ(exe.u32(va), e.name.source);
        CHECK_EQ(exe.i32(va + 4), e.rank);
        CHECK_EQ(exe.i32(va + 8), e.face);
    }
}

// Vorlagen: Sprungtabelle 0x4af398, je Fall "mov eax, [Levelzeiger]; mov ebx, Tabelle".
void check_preset_jumps(const test::ExeImage& exe) {
    for (int w = 0; w < kPresetCount; ++w) {
        const PlatoonPreset& p = platoon_presets()[static_cast<size_t>(w)];
        const uint32_t c = exe.u32(0x4af398 + static_cast<uint32_t>(w) * 4);
        const auto op = exe.bytes(c, 6);
        REQUIRE(op.size() == 6);
        CHECK_EQ(op[0], 0xa1);
        CHECK_EQ(exe.u32(c + 1), p.level_source);
        CHECK_EQ(op[5], 0xbb);
        CHECK_EQ(exe.u32(c + 6), p.address);
        CHECK_EQ(exe.cstring(exe.u32(p.level_source)), std::string(p.level));
        check_units(exe, p.units, p.address);
        // Doppelwort 0 zwischen zwei Tabellen; hinter der letzten folgt gleich die Zeichenkette 0x593b1c.
        if (w + 1 < kPresetCount) CHECK_EQ(exe.u32(p.address + kPresetSlots * 12), 0u);
    }
    // which über 3 springt nicht in die Tabelle: "cmp eax, 3; ja" bei 0x4af170.
    const auto b = exe.bytes(0x4af170, 5);
    REQUIRE(b.size() == 5);
    CHECK_EQ(b[0], 0x83);
    CHECK_EQ(b[1], 0xf8);
    CHECK_EQ(b[2], kPresetCount - 1);
    CHECK_EQ(b[3], 0x77);
}

// Vorlage des Kampagnenzugs: Tabelle 0x592db0, Ende 0x59305c, Sonderplatz 0x592f60 (Code 0x4af050); Zugname und
// Insignie in 0x4af160.
void check_template_and_name(const test::ExeImage& exe) {
    check_units(exe, template_units(), kTemplateUnitsAddress);
    CHECK_EQ(exe.u32(0x4af089), kTemplateUnitsAddress);
    CHECK_EQ(exe.u32(0x4af140), kTemplateUnitsAddress + kPresetSlots * 12);
    CHECK_EQ(exe.u32(0x4af0b2), kTemplateUnitsAddress + static_cast<uint32_t>(kTemplateLeaderSlot) * 12);

    CHECK_EQ(exe.u32(0x4af27a), kPresetPlatoonName.source);
    const auto b = exe.bytes(0x4af298, 10);
    REQUIRE(b.size() == 10);
    const uint8_t want[10] = {0xc7, 0x86, 0xd0, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00};
    for (size_t i = 0; i < 10; ++i) CHECK_EQ(b[i], want[i]);
    CHECK_EQ(exe.i32(0x4af298 + 6), kPresetInsignia);
}

// Zeile aus "add reg, Zeile * kRowSize" bei va (modrm wählt das Register), sonst -1.
int add_row_of(const test::ExeImage& exe, uint32_t va, uint8_t modrm) {
    const auto b = exe.bytes(va, 6);
    if (b.size() != 6 || b[0] != 0x81 || b[1] != modrm) return -1;
    const uint32_t off = exe.u32(va + 2);
    return off % kRowSize == 0 ? static_cast<int>(off / kRowSize) : -1;
}

// Zeilen der drei Register edi, ebx und ebp.
struct ExtraRows {
    int edi = -1, ebx = -1, ebp = -1;
    int of_push(uint8_t op) const { return op == 0x57 ? edi : op == 0x53 ? ebx : op == 0x55 ? ebp : -1; }
};

// Je Aufruf von 0x4b1180: "mov reg, [esi + 0x164 + Platz * 4]; push 0; [mov ebp, eax;] push Zeile".
std::vector<PresetWeapon> scan_extra_weapons(std::span<const uint8_t> code, const ExtraRows& rows) {
    std::vector<PresetWeapon> found;
    for (size_t i = 0; i + 6 < code.size(); ++i) {
        if (code[i] != 0x8b || (code[i + 1] != 0x86 && code[i + 1] != 0x8e && code[i + 1] != 0x96)) continue;
        const uint32_t disp = load_le32(code.data() + i + 2);
        if (disp < 0x1f4 || disp > 0x220) continue;
        size_t k = i + 6;
        while (k + 1 < code.size() && (code[k] != 0x6a || code[k + 1] != 0x00)) ++k;
        k += 2;
        if (k < code.size() && code[k] == 0x8b) k += 2;  // mov ebp, eax im ersten Aufruf
        REQUIRE(k < code.size());
        found.push_back({static_cast<int>((disp - 0x164) / 4), static_cast<TypeId>(rows.of_push(code[k]))});
        i += 5;
    }
    return found;
}

// Zusatzwaffen: add edi, 0x73c8 / add ebx, 0x65c4 / add ebp, 0x6798, dann die Aufrufe von 0x4b1180.
void check_extra_weapons(const test::ExeImage& exe) {
    ExtraRows rows;
    rows.edi = add_row_of(exe, 0x4af2b4, 0xc7);
    rows.ebx = add_row_of(exe, 0x4af2c1, 0xc3);
    rows.ebp = add_row_of(exe, 0x4af2d8, 0xc5);
    CHECK_EQ(rows.edi, 190);
    CHECK_EQ(rows.ebx, 167);
    CHECK_EQ(rows.ebp, 170);
    const auto code = exe.bytes(0x4af2a2, 0x4af38b - 0x4af2a2);
    REQUIRE(!code.empty());
    const std::vector<PresetWeapon> found = scan_extra_weapons(code, rows);
    REQUIRE(found.size() == preset_extra_weapons().size());
    for (size_t i = 0; i < found.size(); ++i) {
        CHECK_EQ(found[i].slot, preset_extra_weapons()[i].slot);
        CHECK_EQ(found[i].item, preset_extra_weapons()[i].item);
    }
}

// Gesichtertabelle 0x592488.
void check_face_table(const test::ExeImage& exe) {
    for (int i = 0; i < kFaceCount; ++i) {
        const uint32_t va = kFaceTableAddress + static_cast<uint32_t>(i) * 20;
        const FaceEntry& f = face_table()[static_cast<size_t>(i)];
        CHECK_EQ(exe.i32(va), f.index);
        CHECK_EQ(exe.i32(va + 4), f.female);
        CHECK_EQ(exe.cstring(exe.u32(va + 8)), std::string(f.icon));
        CHECK_EQ(exe.cstring(exe.u32(va + 12)), std::string(f.icon_lit));
        CHECK_EQ(exe.i32(va + 16), f.voice_group);
    }
    // Hinter dem letzten Eintrag beginnt nach einem Doppelwort 0 die Vorlage 0x592db0.
    CHECK_EQ(kFaceTableAddress + kFaceCount * 20 + 4, kTemplateUnitsAddress);
    CHECK_EQ(exe.u32(kFaceTableAddress + kFaceCount * 20), 0u);
}

}  // namespace

TEST("game: Vorlagentabellen gegen die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    check_preset_jumps(exe);
    check_template_and_name(exe);
    check_extra_weapons(exe);
    check_face_table(exe);
}

TEST("game: Texte der Vorlagen nur über Locale-Zeile oder Quellenadresse (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const files::FileSystem fs(dir);
    auto locale = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(locale.ok());

    std::set<std::string> texts;
    for (const PresetText& t : all_texts()) {
        REQUIRE(!t.empty());
        const std::string s = exe.cstring(t.source, 64);
        CHECK(!s.empty());
        CHECK(s.size() <= 63u);  // passt in die Puffer zu 0x40 Byte
        texts.insert(s);
        if (t.locale_line >= 0) {
            CHECK_EQ(std::string(locale->line(t.locale_line)), s);
        } else {
            // keine Locale-Zeile mit genau diesem Text (sonst gehörte sie in die Tabelle)
            for (int n = 0; n < game_data::LocaleTable::kLineCount; ++n)
                if (locale->line(n) == s) test::fail(__FILE__, __LINE__, "Locale-Zeile " + std::to_string(n));
        }
    }
    CHECK_EQ(texts.size(), 22u);  // 20 Soldatennamen, Platzhalter von 0x592f60, Zugname
}

// Seit Welle 10 (w10-frontend): Gesichterwahl

TEST("game: Porträt je Gesicht und Fassung (renderer_view_reset_4aebb0)") {
    CHECK_EQ(face_image(2, kPlain), std::string_view("Common/ProfileIcons/Male/PIML_0.ppm"));
    CHECK_EQ(face_image(2, kLit), std::string_view("Common/ProfileIcons/Male/PIML_0_H.ppm"));
    CHECK_EQ(face_image(15, kPlain), std::string_view("Common/ProfileIcons/Female/PIFL_0.ppm"));
    CHECK_EQ(face_image(86, kPlain), std::string_view("Common/ProfileIcons/Female/PIF_2.ppm"));
    // Einträge ohne Bild und außerhalb der Tabelle.
    CHECK(face_image(0, kPlain).empty());
    CHECK(face_image(-1, kPlain).empty());
    CHECK(face_image(kFaceCount, kLit).empty());
    // Alle Gesichter, die der Bildschirm des neuen Zugs durchläuft (2..0x13), haben ein Bild.
    for (int f = 2; f <= 0x13; ++f) CHECK(!face_image(f, kPlain).empty());
    // Ebenso die Gesichter der Rekruten (roll_recruit: 22..81 und 84..105).
    for (int f = 22; f <= 105; ++f)
        if (f <= 81 || f >= 84) CHECK(!face_image(f, kPlain).empty() && !face_image(f, kLit).empty());
}

TEST("game: hervorgehobenes Porträt wie entry_kind_check_4aeca0") {
    // Ohne Spezialist: genau mit Anzug.
    CHECK(!face_lit(kNoType, kNoType));
    CHECK(face_lit(126, kNoType));
    // Mit Spezialist zählt der Anzug nicht: nur 116, 117, 124, 125.
    for (TypeId t = 100; t < 140; ++t) {
        const bool lit = t == 116 || t == 117 || t == 124 || t == 125;
        CHECK_EQ(face_lit(kNoType, t), lit);
        CHECK_EQ(face_lit(126, t), lit);
    }
}

TEST("game: jedes Porträt der Tabelle liegt in der Installation (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    int images = 0;
    for (int f = 0; f < kFaceCount; ++f)
        for (const bool lit : {kPlain, kLit}) {
            const std::string_view path = face_image(f, lit);
            if (path.empty()) continue;
            ++images;
            if (!fs.exists(path)) test::fail(__FILE__, __LINE__, "fehlt: " + std::string(path));
        }
    CHECK_EQ(images, 2 * (kFaceCount - 7));  // sieben Einträge ohne Bild (0, 1, 20, 21, 82, 83, 106)
}
