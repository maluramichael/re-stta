// Fang (seit Welle 8): gefangene Bugs festhalten, das Fangschiff anfordern, Abholen über die Sequenz (Kopf in
// game/weapons.h, Belege im Kopf von weapons.cpp).
#include "game/weapons.h"

#include <iterator>
#include <string>
#include <utility>

namespace restta::game {

using namespace units;

void WeaponSystem::hold_captured(Unit& u, uint64_t tick) {
    // Vermutet (siehe ProjectileSystem::capture): Ein gefangener Bug bleibt stehen und greift nicht an.
    (void)tick;
    u.flags |= UnitScripted;
    u.order = UnitOrder{};
    u.velocity = {};
    u.target = kNoUnit;
    if (u.state == UnitState::Attacking || u.state == UnitState::Moving) u.state = UnitState::Idle;
}

int32_t WeaponSystem::request_pickup(UnitList& units, EventQueue& events, UnitId bug) {
    const CaptureState* c = projectiles_.capture_of(bug);
    if (!c || c->collected || c->pickup_requested || !c->net_alive) return 0;
    const Unit* u = units.find(bug);
    if (!u) return 0;
    // entry_e1_message_493700 Nachricht 0xf13: Bug der Arachniden (0x20000) mit Netz (0x24c ungleich 0): Sequenz
    // "Export/SSE/Specimen_Capture.SSE" (scripted_sequence_load_51ad50, table_instance_new_1f_51ba50 mit dem Bug als
    // Darsteller) an der Lage des Bugs, z plus Antwort des Netzes auf 0x428 (vermutet 0, base_value_4536a0 nicht
    // gelesen). Das Fangschiff (Klasse 0xba, Name "CaptureShip" 0x589ee4) legt die Sequenz selbst an.
    const int32_t seq = kCaptureSequenceBase + static_cast<int32_t>(bug);
    GameEvent e;
    e.kind = EventKind::SequenceStart;
    e.text = std::string(kCaptureSequencePath);
    e.a = seq;
    e.b = 0;
    e.unit = bug;
    e.pos = u->position;
    events.push(std::move(e));
    projectiles_.mark_pickup(units, bug, seq);
    pending_[seq] = bug;
    ++counters_.pickups;
    return seq;
}

void WeaponSystem::on_sequence_message(UnitList& units, EventQueue& events, const GameEvent& e, uint64_t tick) {
    // Befehl 3 "CapShipPickUpBug" des Fangschiffs (0x50de30 Nachricht 0xc14, specimen_capture.sse bei Schlüssel
    // 53120) meldet 0x91f. Schnittstelle zum Abspieler (mission/sequence_player): SequenceMessage mit text =
    // "CapShipPickUpBug" (ohne Groß-/Kleinschreibung) oder a = 0x91f; der Bug ist unit, sonst der Darsteller der
    // Sequenz mit Kennung b, sonst der älteste angeforderte Fang.
    auto lower = [](std::string_view s) {
        std::string o(s);
        for (char& ch : o)
            if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
        return o;
    };
    const bool pickup = e.a == kCapturePickupMessage || lower(e.text) == lower(kCapturePickupCommand);
    if (!pickup) return;
    UnitId bug = kNoUnit;
    if (e.unit != kNoUnit && projectiles_.captured(e.unit)) bug = e.unit;
    if (bug == kNoUnit) {
        auto it = pending_.find(e.b);
        if (it != pending_.end()) bug = it->second;
    }
    if (bug == kNoUnit) {
        uint64_t oldest = ~0ull;
        for (const CaptureState& c : projectiles_.captures())
            if (!c.collected && c.pickup_requested && c.captured_tick < oldest) {
                oldest = c.captured_tick;
                bug = c.bug;
            }
    }
    if (bug == kNoUnit) return;
    if (projectiles_.collect(units, events, bug, tick)) ++counters_.collected;
    for (auto it = pending_.begin(); it != pending_.end();) it = it->second == bug ? pending_.erase(it) : std::next(it);
}

}  // namespace restta::game
