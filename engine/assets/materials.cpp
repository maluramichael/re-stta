#include "assets/materials.h"

#include "core/binary.h"
#include "data/blob.h"

namespace restta::assets {

Result<MaterialNames> parse_materials(std::span<const uint8_t> file) {
    auto payload = data::sized_payload(file);
    if (!payload) return Error{"materials: " + payload.error()};
    if (payload->size() % kMaterialPathBytes != 0)
        return Error{"materials: " + std::to_string(payload->size()) +
                     " Byte Nutzdaten sind kein Vielfaches von 0x104"};
    BinaryReader r(*payload);
    MaterialNames out;
    out.paths.resize(payload->size() / kMaterialPathBytes);
    // ABWEICHUNG: Ein Feld ohne Nullbyte endet hier nach 0x104 Zeichen; das Original gäbe den Zeiger weiter und
    // läse in den nächsten Eintrag hinein (in den Daten kommt das nicht vor).
    for (std::string& p : out.paths) p = r.fixed_string(kMaterialPathBytes);
    if (!r.ok()) return Error{"materials: Lesefehler"};
    return out;
}

Result<MaterialNames> load_materials(const files::FileSystem& fs) {
    const auto file = fs.read_all(kMaterialsPath);
    if (!file) return Error{std::string("Datei fehlt: ") + kMaterialsPath};
    return parse_materials(*file);
}

}  // namespace restta::assets
