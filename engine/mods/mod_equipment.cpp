#include "mods/mod_equipment.h"

#include "mods/mod_table.h"

#include "core/text.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace restta::mods {
namespace {

using game::units::ModDevice;

constexpr int kMaxLimit = 99, kMaxRank = 8;
constexpr size_t kMaxDevices = 32, kMaxIdBytes = 32, kMaxNameBytes = 64;
constexpr double kMinPercent = -90, kMaxPercent = 500;
constexpr float kMaxRadius = 100;
// SoldierStat order.
constexpr std::array<std::string_view, 7> kStatKeys{"str", "acc", "range", "hp", "spd", "psi", "arm"};

bool valid_id(std::string_view id) {
    return !id.empty() && id.size() <= kMaxIdBytes && std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    });
}

// "4" or "4-8".
bool parse_ranks(std::string_view value, ModDevice& d) {
    const size_t dash = value.find('-');
    int32_t first = 0, last = 0;
    if (!text::parse_int(value.substr(0, dash), first)) return false;
    last = first;
    if (dash != std::string_view::npos && !text::parse_int(value.substr(dash + 1), last)) return false;
    if (first < 0 || last > kMaxRank || first > last) return false;
    d.rank_min = first;
    d.rank_max = last;
    return true;
}

struct Device {
    std::string id;
    ModDevice device;
    int line = 0;
};

struct Table {
    ModTable ini;
    ModSet& set;
    const std::string& folder;    // names the devices in the save
    std::vector<Device> devices;  // of this mod, in file order

    void note(const TableEntry& e, const std::string& why) const { ini.reject(e, why); }

    void slots(const TableEntry& e) {
        int* target = nullptr;
        if (e.key == "weapons") target = &set.equipment.weapon_places;
        if (e.key == "devices") target = &set.equipment.device_places;
        if (!target) return note(e, "unknown key");
        static_assert(game::units::kMaxWeaponPlaces == game::units::kMaxDevicePlaces);
        double v = 0;
        if (ini.take(e, 2, game::units::kMaxDevicePlaces, v)) *target = static_cast<int>(v);
    }
    void limit(const TableEntry& e) {
        int32_t type = -1;
        if (!text::parse_int(e.key, type) || !game::units::valid_type(type)) return note(e, "not a unit type number");
        double v = 0;
        if (ini.take(e, 0, kMaxLimit, v))
            set.equipment.limits[static_cast<game::units::TypeId>(type)] = static_cast<int>(v);
    }

    Device& of(std::string_view id) {
        for (Device& d : devices)
            if (d.id == id) return d;
        devices.push_back({std::string(id), {}, ini.line});
        return devices.back();
    }
    void percent(const TableEntry& e, ModDevice& d) const {
        const auto it = std::find(kStatKeys.begin(), kStatKeys.end(), e.key);
        if (it == kStatKeys.end()) return note(e, "unknown key");
        float v = 0;
        if (!text::parse_float(e.value, v) || std::isnan(v) || v < kMinPercent || v > kMaxPercent)
            return note(e, "not a percentage from -90 to 500: " + std::string(e.value));
        d.percent[static_cast<size_t>(it - kStatKeys.begin())] = v;
    }
    void device(const TableEntry& e, std::string_view id) {
        if (!valid_id(id)) return note(e, "a device id is a-z, 0-9 and _, at most 32");
        ModDevice& d = of(id).device;
        if (e.key == "name") {
            d.name = std::string(e.value.substr(0, kMaxNameBytes));
        } else if (e.key == "icon") {
            d.icon = std::string(e.value);
        } else if (e.key == "ranks") {
            if (!parse_ranks(e.value, d)) note(e, "not a rank or range from 0 to 8: " + std::string(e.value));
        } else if (e.key == "limit") {
            if (!text::parse_int(e.value, d.limit) || d.limit < 0 || d.limit > kMaxLimit) {
                d.limit = -1;
                note(e, "not a number from 0 to 99: " + std::string(e.value));
            }
        } else if (e.key == "leader_only") {
            if (e.value != "0" && e.value != "1") return note(e, "not 0 or 1: " + std::string(e.value));
            d.leader_only = e.value == "1";
        } else if (e.key == "squad_radius") {
            float metres = 0;
            if (!text::parse_float(e.value, metres) || std::isnan(metres) || metres < 0 || metres > kMaxRadius)
                return note(e, "not a distance from 0 to 100 metres: " + std::string(e.value));
            d.squad_radius = metres;
        } else if (e.key == "slot") {
            if (e.value != "tech") note(e, "only tech devices so far");
        } else {
            percent(e, d);
        }
    }

    void entry(const TableEntry& e) {
        constexpr std::string_view kDevice = "device.";
        if (e.section == "slots") return slots(e);
        if (e.section == "limits") return limit(e);
        if (e.section.starts_with(kDevice)) return device(e, e.section.substr(kDevice.size()));
        note(e, "unknown section");
    }

    void add_devices() {
        for (Device& d : devices) {
            const TableEntry at{"device", d.id, {}};
            ini.line = d.line;
            if (d.device.icon.empty()) {
                note(at, "a device needs an icon");
                continue;
            }
            if (set.equipment.devices.size() >= kMaxDevices) {
                note(at, "more than 32 devices");
                continue;
            }
            d.device.id = game::units::mod_item_id(folder + ":" + d.id);
            if (d.device.name.empty()) d.device.name = d.id;
            set.equipment.devices.push_back(std::move(d.device));
        }
    }
};

}  // namespace

void merge_equipment(ModSet& set, const ModInfo& mod, std::string_view content,
                     const std::function<bool(const std::string& what)>& claim) {
    Table table{{set, mod.name, kEquipmentTablePath, claim}, set, mod.folder, {}};
    table.ini.read(content, [&](const TableEntry& e) { table.entry(e); });
    table.add_devices();
}

}  // namespace restta::mods
