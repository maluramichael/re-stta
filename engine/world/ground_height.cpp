// Bodenhöhe unter einer Einheit (world/ground_height.h; Paket w10-wegnetz).
#include "world/ground_height.h"

#include "world/model_tree.h"

#include <algorithm>

namespace restta::world {
namespace {

std::string key_of(std::string_view name) {
    return std::string(name.substr(0, kInstanceNameKey));
}

}  // namespace

InstanceNames::InstanceNames(const MapFile& map) {
    by_key_.reserve(map.instances.size());
    for (size_t i = 0; i < map.instances.size(); ++i)
        by_key_.try_emplace(key_of(map.instances[i].name), static_cast<uint32_t>(i));
}

std::optional<uint32_t> InstanceNames::find(std::string_view name) const {
    const auto it = by_key_.find(key_of(name));
    if (it == by_key_.end()) return std::nullopt;
    return it->second;
}

std::vector<uint32_t> InstanceNames::resolve(std::span<const std::string> names) const {
    std::vector<uint32_t> out;
    for (const std::string& n : names) {
        const std::optional<uint32_t> i = find(n);
        if (i && std::find(out.begin(), out.end(), *i) == out.end()) out.push_back(*i);
    }
    return out;
}

std::optional<float> ground_height_objects(const World& world, std::span<const uint32_t> instances, float x, float y) {
    if (!world.loaded()) return std::nullopt;
    const std::optional<float> grid = world.heightfield().height_at(x, y);
    if (!grid) return std::nullopt;
    if (instances.empty()) return grid;
    const MapFile& map = world.map();
    const Ray down{{x, y, kObjectGroundRayStartZ}, {0.0f, 0.0f, -1.0f}};
    float best = kObjectGroundRayLength * kObjectGroundRayLength;
    std::optional<float> top;
    for (const uint32_t i : instances) {
        // ABWEICHUNG: das Original prüft nur den Zeiger auf null, hier auch den Index.
        if (i >= map.instances.size() || (world.instance_flags(i) & kInstanceNoRayTest)) continue;
        const Instance& inst = map.instances[i];
        if (inst.model >= map.models.size()) continue;
        if (const std::optional<InstanceHit> h = raycast_instance(map.models[inst.model], inst, down, best))
            top = h->point.z;
    }
    return top && *top > *grid ? top : grid;
}

}  // namespace restta::world
