// Eintrag einer Sprechkopf-Dialogtabelle gegen die Exe (Datentests der Missionsskripte).
#pragma once

#include "test.h"

#include "exe_image.h"
#include "mission/script.h"

#include <cstdint>

namespace restta::test_mission {

// Die ersten 24 Byte des Eintrags.
inline void check_dialogue_head(const test::ExeImage& exe, uint32_t address, const mission::DialogueDef& def) {
    CHECK_EQ(exe.i32(address + 0x00), def.head);
    CHECK_EQ(exe.i32(address + 0x04), def.speech);
    CHECK_EQ(exe.i32(address + 0x08), def.text_line);
    CHECK_EQ(exe.i32(address + 0x0c), def.unknown_0c);
    CHECK_EQ(exe.i32(address + 0x10), def.unknown_10);
    CHECK_EQ(exe.i32(address + 0x14), def.unknown_14);
}

// Die ersten 24 Byte des Eintrags und das Ende {-1, -1, 0} nach lines Zeilen.
inline void check_dialogue_entry(const test::ExeImage& exe, uint32_t address, const mission::DialogueDef& def,
                                 int lines) {
    check_dialogue_head(exe, address, def);
    const uint32_t end = address + static_cast<uint32_t>(lines) * 12;
    CHECK_EQ(exe.i32(end), -1);
    CHECK_EQ(exe.i32(end + 4), -1);
    CHECK_EQ(exe.i32(end + 8), 0);
}

}  // namespace restta::test_mission
