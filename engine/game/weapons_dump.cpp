// Munitionsdepot (seit der Integration von Welle 9; Kopf in game/weapons.h).
//
// unit_refill_in_range_46d0d0 je Depot: jede lebende, nicht verborgene Einheit derselben Partei im Abstand SIZE + 4,5 m
// (Raum) bekommt je Waffe mit Magazinen den Bedarf (Nachricht 0x261) nachgefüllt, höchstens so viele Magazine, wie der
// Vorrat des Depots durch den Preis der Munition (ContextSensitiveValue, +0x30) bezahlt; der Vorrat sinkt um den Preis.
// ORIGINAL: Der Bedarf zählt ganze Magazine (Nachricht 0x261, unit_message_427ad0: Höchstzahl nach
// mode_value_42e260 minus gehaltene); ein angebrochenes zählt hier nicht als fehlend (vermutet). Test in
// test_weapons_dump.cpp.
// ABWEICHUNGEN: Die Maske der Freunde (Nachricht 0x123) ist hier die Partei. Das Nachrüsten des Nervengases 0xc3 fehlt,
// weil die Engine keine Technik-Gegenstände führt; Anzeige des Depots und Ton 0x321 beim Betreten fehlen. Die Minen des
// Pioniers und die Mikroraketen der Marauder (zweiter Durchgang des Originals, Typen 0x62 bis 0x65) stehen nicht in
// einem Waffenplatz: die füllen MineSystem::refill und MicroRocketSystem::refill über set_extra_supply.
#include "game/weapons.h"

#include "core/log.h"

#include <algorithm>
#include <cmath>

namespace restta::game {

using namespace units;

namespace {

// Nachbau src/re/game/text_46.cpp unit_refill_in_range_46d0d0 und entry_be_message_46d730: Klasse 0xbe, Reichweite
// SIZE des Depots plus 4,5 m (0x55c718) im Raum.
constexpr int32_t kAmmoDumpClass = 0xbe;
constexpr float kDeliveryBlinkSeconds = 3.0f;  // list_entry_set_flag8_496fb0

}  // namespace

int WeaponSystem::tick_ammo_dumps(UnitList& units, float dt) {
    std::erase_if(delivered_, [dt](auto& d) { return (d.second -= dt) <= 0.0f; });
    int refilled = 0;
    units.for_each([&](Unit& dump) {
        if (!dump.alive() || !valid_type(dump.type)) return;
        const TypeEntry* e = catalog_.entry(dump.type);
        if (!e || e->class_id != kAmmoDumpClass) return;
        auto it = dumps_.find(dump.id);
        if (it == dumps_.end()) it = dumps_.emplace(dump.id, attr_[dump.type].context_value).first;
        float& stock = it->second;
        units.for_each([&](Unit& u) {
            const int got = refill_from_dump(dump, stock, u);
            if (got > 0) delivered_[u.id] = kDeliveryBlinkSeconds;
            refilled += got;
        });
    });
    return refilled;
}

int WeaponSystem::refill_from_dump(const Unit& dump, float& stock, Unit& u) {
    // unit_refill_in_range_46d0d0: Partei des Depots, Typflag Terraner (0x10000), nicht tot.
    if (u.id == dump.id || !u.alive() || u.side != dump.side || u.has(UnitHidden) || u.state == UnitState::Dying ||
        (attr_[u.type].flags & kFlagTerran) == 0)
        return 0;
    const float reach = dump.radius + rules_.refill_reach;
    const vec3 d = u.position - dump.position;
    if (!(reach * reach > dot(d, d))) return 0;
    int refilled = extra_supply_ ? extra_supply_(u.id, stock) : 0;
    const auto us = units_.find(u.id);
    if (us == units_.end()) return refilled;
    for (int i = 0; i < kWeaponSlots; ++i) {
        WeaponRuntime& rt = us->second.slots[static_cast<size_t>(i)];
        if (rt.ammo < 0.0f || rt.ammo_type == kNoType || !(rt.clip > 0.0f)) continue;
        const int need = static_cast<int>((rt.full - rt.ammo) / rt.clip);
        if (need <= 0) continue;
        const float price = attr_[rt.ammo_type].context_value;
        if (!(price > 0.0f)) continue;
        const int cnt = std::min(need, static_cast<int>(stock / price));
        if (cnt <= 0) continue;
        rt.ammo = std::min(rt.full, rt.ammo + static_cast<float>(cnt) * rt.clip);
        stock -= static_cast<float>(cnt) * price;
        refilled += cnt;
        u.weapons[static_cast<size_t>(i)].ammo = static_cast<int32_t>(std::ceil(rt.ammo - 1e-3f));
        log::info("Nachschub: Einheit %u Platz %d +%d Magazine (Munition Typ %d), Depot %u Rest %.0f", u.id, i, cnt,
                  rt.ammo_type, dump.id, static_cast<double>(stock));
    }
    return refilled;
}

float WeaponSystem::delivery_left(UnitId id) const {
    const auto it = delivered_.find(id);
    return it == delivered_.end() ? 0.0f : it->second;
}

std::optional<float> WeaponSystem::dump_stock(UnitId id) const {
    const auto it = dumps_.find(id);
    if (it == dumps_.end()) return std::nullopt;
    return it->second;
}

}  // namespace restta::game
