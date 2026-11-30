#include "assets/anim_keys.h"

#include "core/binary.h"
#include "data/blob.h"

#include <string>

namespace restta::assets {

namespace {

// Nutzdaten hinter dem Längenwort, nur wenn sie aus ganzen Sätzen bestehen.
Result<std::span<const uint8_t>> records(std::span<const uint8_t> file, size_t record_bytes, const char* what) {
    auto payload = data::sized_payload(file);
    if (!payload) return Error{std::string(what) + ": " + payload.error()};
    if (payload->size() % record_bytes != 0)
        return Error{std::string(what) + ": " + std::to_string(payload->size()) + " Byte Nutzdaten sind kein Vielfaches von " +
                     std::to_string(record_bytes)};
    return *payload;
}

}  // namespace

Result<std::vector<PosKey>> parse_pos_keys(std::span<const uint8_t> file) {
    auto payload = records(file, kPosKeyBytes, "tset");
    if (!payload) return Error{payload.error()};
    BinaryReader r(*payload);
    std::vector<PosKey> keys(payload->size() / kPosKeyBytes);
    for (PosKey& k : keys) {
        k.p.x = r.f32();
        k.p.y = r.f32();
        k.p.z = r.f32();
    }
    if (!r.ok()) return Error{"tset: Lesefehler"};
    return keys;
}

Result<std::vector<RotKey>> parse_rot_keys(std::span<const uint8_t> file) {
    auto payload = records(file, kRotKeyBytes, "qtset");
    if (!payload) return Error{payload.error()};
    BinaryReader r(*payload);
    std::vector<RotKey> keys(payload->size() / kRotKeyBytes);
    for (RotKey& k : keys) {
        k.q.x = r.f32();
        k.q.y = r.f32();
        k.q.z = r.f32();
        k.q.w = r.f32();
        k.time = r.f32();
        k.inv_duration = r.f32();
    }
    if (!r.ok()) return Error{"qtset: Lesefehler"};
    return keys;
}

Result<KeyPools> load_key_pools(const files::FileSystem& fs) {
    const auto pos_file = fs.read_all(kPosKeysPath);
    if (!pos_file) return Error{std::string("Datei fehlt: ") + kPosKeysPath};
    const auto rot_file = fs.read_all(kRotKeysPath);
    if (!rot_file) return Error{std::string("Datei fehlt: ") + kRotKeysPath};
    auto pos = parse_pos_keys(*pos_file);
    if (!pos) return Error{pos.error()};
    auto rot = parse_rot_keys(*rot_file);
    if (!rot) return Error{rot.error()};
    KeyPools pools;
    pools.pos = pos.take();
    pools.rot = rot.take();
    return pools;
}

}  // namespace restta::assets
