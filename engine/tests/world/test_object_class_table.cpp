// Klassentabelle der Kartenobjekte (world/object_class_table.h): Suchregel wie feature_class_lookup_4f2070 und
// Datentest gegen die Exe (docs/engine/architektur.md 15).
#include "exe_image.h"
#include "test.h"

#include "world/object_class_table.h"

#include <cstdint>
#include <set>
#include <string>
#include <string_view>

using namespace restta;
using namespace restta::world;

TEST("world: Klassentabelle Suchregel wie 0x4f2070") {
    REQUIRE(object_classes().size() == kObjectClassCount);
    CHECK_EQ(object_class_flags("Building"), 0xf7u);
    CHECK_EQ(object_class_flags("Tree"), 0x6au);
    CHECK_EQ(object_class_flags("Bridge"), 0xfbu);
    CHECK_EQ(object_class_flags("Sky"), 0x40u);
    CHECK_EQ(object_class_flags("Water"), 0x00u);
    CHECK_EQ(object_class_flags("Skirt"), 0xc0u);
    CHECK_EQ(object_class_flags("Light Shaft"), 0x20u);
    // strncmp: mit Groß-/Kleinschreibung; unbekannt ergibt 0.
    CHECK(!find_object_class("building").has_value());
    CHECK(!find_object_class("BUILDING").has_value());
    CHECK_EQ(object_class_flags("building"), 0u);
    CHECK(!find_object_class("").has_value());
    CHECK(!find_object_class("Buildin").has_value());
    CHECK(!find_object_class("Building ").has_value());
    // Vergleich endet am ersten Nullbyte (Feld char[20] der Datei).
    CHECK_EQ(find_object_class(std::string_view("Tree\0xyz", 8)).value_or(99), 1u);
    // Nur die ersten 20 Zeichen zählen: 19 Zeichen plus Nullbyte findet den gekürzten Namen.
    CHECK_EQ(find_object_class("Strange Asthetic Th").value_or(99), 4u);
    CHECK_EQ(find_object_class(std::string_view("Strange Asthetic Th\0", 20)).value_or(99), 4u);
    // 20 Zeichen ohne Nullbyte: strncmp vergleicht auch das 20. Zeichen mit dem Nullbyte der Tabelle.
    CHECK(!find_object_class("Strange Asthetic Thi").has_value());
    CHECK(!find_object_class("Strange Asthetic Thing").has_value());
    // Erster Treffer in Tabellenreihenfolge, keine doppelten Namen.
    std::set<std::string_view> names;
    for (const ObjectClass& c : object_classes()) names.insert(c.name);
    CHECK_EQ(names.size(), kObjectClassCount);
    // Strahltest-Bit.
    CHECK((object_class_flags("Building") & kClassRayTest) != 0);
    CHECK((object_class_flags("Water Fall") & kClassRayTest) == 0);
}

TEST("world: Klassentabelle gleich der Exe (71 Einträge ab 0x5abd28)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    constexpr uint32_t kStart = 0x5abd28, kEnd = 0x5ac3d0, kEntry = 0x18;
    CHECK_EQ(kStart + kObjectClassCount * kEntry, kEnd);
    int same = 0;
    for (size_t i = 0; i < kObjectClassCount; ++i) {
        const uint32_t va = kStart + static_cast<uint32_t>(i) * kEntry;
        const auto bytes = exe.bytes(va, kObjectClassNameSize);
        REQUIRE(bytes.size() == kObjectClassNameSize);
        const ObjectClass& c = object_classes()[i];
        // Alle 20 Namensbytes: Name, dann nur Nullen.
        bool ok = true;
        for (size_t k = 0; k < kObjectClassNameSize; ++k) {
            const char want = k < c.name.size() ? c.name[k] : '\0';
            if (static_cast<char>(bytes[k]) != want) ok = false;
        }
        if (!ok) test::fail(__FILE__, __LINE__, "Name " + std::to_string(i) + ": " + exe.cstring(va, 20));
        if (exe.u32(va + 0x14) != c.flags) {
            ok = false;
            test::fail(__FILE__, __LINE__, "Wert " + std::to_string(i) + " (" + std::string(c.name) + ")");
        }
        if (ok) ++same;
    }
    CHECK_EQ(same, 71);
    // Hinter dem letzten Eintrag steht kein Klassenname mehr (0x5ac3d0 beginnt mit Zeigern).
    CHECK(exe.cstring(kEnd, 20) != "Rock");
}
