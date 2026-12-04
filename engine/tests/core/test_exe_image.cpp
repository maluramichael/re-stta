// Test des Testhelfers tests/exe_image.h (Gegenprüfung der Exe-Tabellen, architektur.md 15).
#include "test.h"

#include "exe_image.h"

#include <string>

TEST("core: ExeImage liest Adressen der Nvidia-Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.ok()) SKIP("StarshipTroopers.exe fehlt");
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe ist nicht der Nvidia-Stand");
    // Typkatalog 0x58e9f0 (objekte-einheiten.md 2.7): +0x00 zeigt auf den Typnamen, Präfix ST_UNIT_TYPE_.
    const std::string name = exe.cstring(exe.u32(0x58e9f0));
    CHECK_EQ(name.rfind("ST_UNIT_TYPE_", 0), size_t{0});
    // Höchstzahl je Rang 0x56cfd8: Rang 0 hat 57 Plätze.
    CHECK_EQ(exe.i32(0x56cfd8), 57);
    CHECK(exe.bytes(0x10, 4).empty());  // vor der Basis
}
