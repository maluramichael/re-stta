#include "app/startup_log.h"

#include "core/binary.h"
#include "core/files.h"
#include "core/log.h"

#include <array>
#include <cstdint>
#include <cstring>

namespace restta::app {
namespace {

const char* original_edition(files::Stream exe) {
    std::array<uint8_t, 64> dos{};
    if (!exe.read_exact(dos.data(), dos.size()) || std::memcmp(dos.data(), "MZ", 2) != 0) return nullptr;

    const uint32_t offset = load_le32(dos.data() + 0x3c);
    std::array<uint8_t, 24> pe{};
    if (offset < dos.size() || !exe.seek(offset) || !exe.read_exact(pe.data(), pe.size()) ||
        std::memcmp(pe.data(), "PE\0\0", 4) != 0 || load_le16(pe.data() + 4) != 0x014c)
        return nullptr;

    // Original PE timestamps documented in stta-community-patch/docs/dateien.md.
    switch (load_le32(pe.data() + 8)) {
        case 0x39e72469:
            return "CD 1.0";
        case 0x3a1a0662:
            return "Patch 1.1";
        case 0x3bdd24e3:
            return "Nvidia patch";
        default:
            return nullptr;
    }
}

}  // namespace

void log_startup_header(const std::string& game_dir) {
    log::info("Version: %s", RESTTA_VERSION);
    log::info("System: %s", RESTTA_SYSTEM);
    const files::FileSystem fs(game_dir);
    // The Windows installer replaces the original EXE and leaves a backup.
    for (const char* name :
         {"StarshipTroopers.exe", "StarshipTroopers.orig.exe", "sttafix-backup/StarshipTroopers.exe"}) {
        if (const char* edition = original_edition(fs.open(name))) {
            log::info("Edition: %s", edition);
            return;
        }
    }
    log::info("Edition: Unknown");
}

}  // namespace restta::app
