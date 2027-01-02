// Missionsskript C2M2 (Paket w9-skripte-c2). Zielkette und Marken im Kopf von c2m2.h.
//
// Nachrichten des Handlers entry_10_message_4c2db0: 1 Create, 2 Destroy (Töne, Sequenzen: Engine), 8 je Bild, 0x913
// Knoten (REPn, OILW1, OILW2, FEN, FIREn), 0x915 Landung, 0x916 nur Logzeile, 0x91a Terraner tot, 0x928 Ruf, 0x92c
// Ausstieg (Engine), 0xc13 Sequenz zu Ende. Ohne Gegenstück: 0x935 (Rückholung erzwingen, kein Absender gefunden),
// 0x936 (schickt das Skript sich selbst, ohne Fall), 0x939 (Wiederbelebung nach dem Tod des Leutnants).
#include "mission/scripts/c2m2.h"

#include "mission/scripts/c2m_helpers.h"
#include "mission/scripts/scripts.h"

#include <algorithm>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::TypeId;

constexpr uint32_t kWorkerWaiting = game::units::UnitNoSelect | game::units::UnitPassable;
constexpr uint32_t kBusy = kWorkerWaiting | game::units::UnitScripted;  // 0x4c4e20, 0x4c460f

}  // namespace

// Create: Sequenzen laden und DropShip starten, Töne an den Brandorten, Symbole an REPn, Rückholzone, vier Ölarbeiter
// bei OILW1 (c2m2_nuked_setup_4c4d50: x + 0, 3, 6, 9; nicht steuerbar), Pioniere zählen.
void C2m2Script::on_create(ScriptHost& host) {
    const C2m2Values& v = c2m2_values();
    start(host, kC2m2SeqInit);  // derrick_swing_arms_create_4c4b00
    start(host, kC2m2SeqDropShip);
    for (const vec3& p : v.fire_places) host.play_effect(v.fire_sound, p);
    for (int i = 0; i < 5; ++i) {
        vec3 p = node(host, kC2m2RepairNodes[static_cast<size_t>(i)]);
        p.z += 2.0f;
        signal(host, kSignalC2m2Icon, {.a = i, .b = 1, .pos = p});
    }
    zone(host, RetrievalAction::Create, "RZone", kRetrievalZoneCall);
    const vec3 camp = node(host, "OILW1");
    for (int i = 0; i < 4; ++i) {
        SpawnRequest req;
        req.type = static_cast<TypeId>(v.worker_type);
        req.side = Side::Human;
        req.position = {camp.x + static_cast<float>(3 * i), camp.y, camp.z};
        req.flags = kBusy;
        workers_[static_cast<size_t>(i)] = host.spawn(req);
        if (Unit* u = host.units().find(workers_[static_cast<size_t>(i)])) u->kind = UnitKind::Soldier;
    }
    engineers_ = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.side == Side::Human && c2m_engineer(u)) ++engineers_;
    });
}

void C2m2Script::show(ScriptHost& host, int objective_index) {
    objective(host, c2m2_values().objective_base + 1 + objective_index);  // locale_get_string_offset
}

// 0x915: nur das erste Mal Musik und Zieltext.
void C2m2Script::on_landed(ScriptHost& host) {
    end_ = 1;
    timer_ = 0.0;
    host.play_music(c2m2_values().battle_music);
    show(host, objective_);
}

int C2m2Script::workers_gone() const {
    return static_cast<int>(std::count(workers_.begin(), workers_.end(), kNoUnit));
}

void C2m2Script::worker_gone(UnitId id) {
    for (UnitId& w : workers_)
        if (w == id) w = kNoUnit;
}

// Knoten (0x913)

void C2m2Script::on_node(ScriptHost& host, Unit& unit, std::string_view note) {
    if (human_mobile(unit) && !is(note, "SS1") && !mobile_node(host, unit, note)) return;
    burn(host, unit, note);
}

bool C2m2Script::mobile_node(ScriptHost& host, Unit& unit, std::string_view note) {
    const C2m2Values& v = c2m2_values();
    const auto rep =
        std::find_if(kC2m2RepairNodes.begin(), kC2m2RepairNodes.end(), [&](std::string_view n) { return is(note, n); });
    if (rep != kC2m2RepairNodes.end()) {
        const int slot = static_cast<int>(rep - kC2m2RepairNodes.begin());
        const Derrick& d = derricks_[static_cast<size_t>(slot)];
        if (c2m_engineer(unit) && objective_ == 0 && !d.repaired && !d.repairing) start_repair(host, slot, unit);
    } else if (is(note, "OILW1")) {
        workers_found(host, unit);
    } else if (is(note, "OILW2")) {
        if (unit.type == static_cast<TypeId>(v.worker_type)) {
            worker_boards(host, unit.id);  // unit ist danach ungültig
            return false;
        }
    } else if (is(note, "FEN")) {
        if (!(bits_ & kC2m2LaserOff)) open_fence(host);
    }
    return true;
}

void C2m2Script::workers_found(ScriptHost& host, const Unit& unit) {
    if (unit.type == static_cast<TypeId>(c2m2_values().worker_type) || (bits_ & kC2m2WorkersMoving)) return;
    bits_ |= kC2m2WorkersMoving;
    if (!(bits_ & kC2m2LaserOff))
        open_fence(host);
    else
        for (const UnitId w : workers_)
            if (Unit* u = host.units().find(w)) u->flags &= ~kWorkerWaiting;
    if (!(bits_ & kC2m2WorkersFound)) {
        bits_ |= kC2m2WorkersFound;
        show(host, 1);
        start(host, kC2m2SeqFarmerIn);  // oilworkers_boat_create_114_4c4c30
    }
}

void C2m2Script::worker_boards(ScriptHost& host, UnitId id) {
    worker_gone(id);
    host.remove(id);  // 0x114: der Arbeiter ist an Bord
    if (workers_gone() >= 4 && !(bits_ & kC2m2WorkersDone)) {
        host.status().platoon_medals |= kAwardPlatoonHero;  // 0x4b1650
        bits_ &= ~static_cast<uint32_t>(kC2m2WorkersMoving);
        play(host, 7);
        bits_ = (bits_ & ~static_cast<uint32_t>(kC2m2RetrievalOpen)) | kC2m2WorkersDone;
        start(host, kC2m2SeqFarmerOut);
        show(host, objective_);
    }
}

// Brandzonen: Jede Einheit, die FIREn betritt, solange Turm n brennt, stirbt (0x219).
void C2m2Script::burn(ScriptHost& host, const Unit& unit, std::string_view note) const {
    const auto fire =
        std::find_if(kC2m2FireNodes.begin(), kC2m2FireNodes.end(), [&](std::string_view n) { return is(note, n); });
    if (fire != kC2m2FireNodes.end() && !derricks_[static_cast<size_t>(fire - kC2m2FireNodes.begin())].repaired)
        signal(host, kSignalC2m2Burn,
               {.b = 0x219, .unit = unit.id, .pos = unit.position, .value = c2m2_values().burn_damage});
}

// Die Arbeiter werden bedienbar (Flags |= 0x600000), Dialog 6, Laser aus (Kanten um InFEN offen).
void C2m2Script::open_fence(ScriptHost& host) {
    for (const UnitId w : workers_)
        if (Unit* u = host.units().find(w)) u->flags &= ~kWorkerWaiting;
    play(host, 6);
    bits_ |= kC2m2LaserOff;
    set_node_links(host, "InFEN", Links::Open);
    signal(host, kSignalC2m2Laser, {.a = 0});
}

// Bohrtürme

void C2m2Script::start_repair(ScriptHost& host, int slot, Unit& engineer) {
    Derrick& d = derricks_[static_cast<size_t>(slot)];
    d.repairing = true;
    d.left = static_cast<float>(c2m2_values().repair_seconds);
    d.engineer = engineer.id;
    halt(host, engineer.id);
    engineer.flags |= kBusy;
    engineer.flags &= ~static_cast<uint32_t>(game::units::UnitSelected);
    signal(host, kSignalC2m2Repair, {.a = slot, .b = 1, .unit = engineer.id});
    signal(host, kSignalC2m2Icon, {.a = slot, .b = 0});
    if (slot == 2) {  // REP4
        timer_ = 0.0;
        bits_ |= kC2m2NukeArmed;
    }
}

void C2m2Script::repaired(ScriptHost& host, int slot) {
    const C2m2Values& v = c2m2_values();
    Derrick& d = derricks_[static_cast<size_t>(slot)];
    d.repaired = true;
    d.repairing = false;
    if (Unit* u = host.units().find(d.engineer)) {
        u->flags &= ~kBusy;
        host.play_effect(v.repaired_sound, u->position);
    }
    signal(host, kSignalC2m2Repair, {.a = slot, .b = 0, .unit = d.engineer});
    if (derricks_left_ >= 1 && derricks_left_ <= 5) play(host, 6 - derricks_left_);
    signal(host, kSignalC2m2Fire, {.a = slot, .b = 0});
    --derricks_left_;
    const std::string suffix = host.locale_text(v.derricks_line);
    if (!suffix.empty()) host.show_objective_text(std::to_string(derricks_left_) + " " + suffix);
    if (derricks_left_ == 0) {
        objective_ = 2;
        show(host, 2);
        bits_ |= kC2m2DerricksDone;
    }
}

// Tote (0x91a)

void C2m2Script::on_killed(ScriptHost& host, const GameEvent& e, const Unit* unit) {
    const C2m2Values& v = c2m2_values();
    if (!unit || unit->side != Side::Human) return;
    if (derricks_left_ != 0 && c2m_engineer(*unit)) {
        --engineers_;
        host.set_result_text(v.failure_engineers);
        if (engineers_ < 1 && !(bits_ & 0x80u)) {
            end_ = 5;
            bits_ |= 0x80u;
            timer_ = 10.0;  // ORIGINAL: 10 s liegen schon über den 5 s des Endzustands, die Niederlage folgt sofort
        }
    }
    worker_gone(e.unit);
    if (workers_gone() >= 4 && (bits_ & kC2m2WorkersFound) && !(bits_ & kC2m2WorkersDone)) {
        bits_ &= ~static_cast<uint32_t>(kC2m2RetrievalOpen | kC2m2WorkersMoving);
        play(host, 8);
        bits_ = (bits_ & ~static_cast<uint32_t>(kC2m2WorkersFound)) | kC2m2WorkersDone;
        start(host, kC2m2SeqFarmerOut);
        show(host, objective_);
    }
}

// Dialoge, Sequenzen, Ruf

void C2m2Script::on_dialogue_end(ScriptHost& host, int number) {
    log_dialogue_end(host, number);
}

void C2m2Script::on_sequence_end(ScriptHost& host, int id) {
    if (id == kC2m2SeqRetOut) end_ = 6;
    if (id == kC2m2SeqNuke) {
        play(host, 0);  // units_flag_800000_dispatch_4f3840: Kamera zurück auf den Trupp
        host.camera_release();
    }
    if (id == kC2m2SeqRetIn) zone(host, RetrievalAction::Unlock, "RZone");
    if (id == kC2m2SeqFarmerIn) {
        signal(host, kSignalC2m2Boat, {.pos = node(host, "OILW2")});
        host.play_effect(c2m2_values().boat_sound, node(host, "OILW2"));
        for (const UnitId w : workers_) move(host, w, node(host, "OILW2"));  // 0x266 mit Laufen
    }
}

void C2m2Script::on_retrieval_called(ScriptHost& host, bool first) {
    if (!first) return;
    start(host, kC2m2SeqRetIn);
    objective_ = 4;
}

// Je Bild (Nachricht 8)

void C2m2Script::on_frame(ScriptHost& host, double seconds) {
    const C2m2Values& v = c2m2_values();
    const float dt = static_cast<float>(seconds);
    timer_ = float32(timer_ + dt);
    check_retrieval(host);
    if (nuke_ && !flash_ && timer_ > v.flash_after) {
        flash_ = true;
        signal(host, kSignalC2m2Flash);
    }
    if ((bits_ & kC2m2NukeArmed) && !nuke_ && timer_ > v.nuke_after) {
        nuke_ = true;
        timer_ = 0.0;
        start(host, kC2m2SeqNuke);
    }
    for (int i = 0; i < 5; ++i) {
        Derrick& d = derricks_[static_cast<size_t>(i)];
        if (!d.repairing) continue;
        d.left -= dt;
        if (d.left < 0.0f) repaired(host, i);
    }
    if (objective_ == 4 && team_in_field(host) == 0) {
        end_ = 6;
        timer_ = 0.0;
        start(host, kC2m2SeqRetOut);
        objective_ = 5;
        host.play_music(v.victory_music);
    }
    frame_end(host);
}

// Alle Türme repariert und alle Löcher zerstört: Rückholzone aktiv.
void C2m2Script::check_retrieval(ScriptHost& host) {
    if ((bits_ & kC2m2DerricksDone) && (bits_ & kC2m2HolesDone) && !(bits_ & kC2m2RetrievalOpen) &&
        !(bits_ & kC2m2WorkersMoving)) {
        bits_ = (bits_ & ~static_cast<uint32_t>(kC2m2HolesDone)) | kC2m2RetrievalOpen;
        objective_ = 3;
        show(host, 3);
        zone(host, RetrievalAction::Activate, "RZone");
    }
    if ((bits_ & kC2m2DerricksDone) && !(bits_ & kC2m2HolesDone)) {
        // Wanzenlöcher, die nicht zerstört und nicht noch verborgen sind (0x354, 0x355).
        int holes = 0;
        host.units().for_each([&](const Unit& u) {
            if (u.type == 0x22 && u.side == Side::Computer && u.alive() && !u.has(game::units::UnitHidden)) ++holes;
        });
        if (holes == 0) bits_ |= kC2m2HolesDone;
    }
}

// Endzustand +0x14c
void C2m2Script::frame_end(ScriptHost& host) {
    const C2m2Values& v = c2m2_values();
    if (end_ == 1 && timer_ > v.landed_seconds) {
        end_ = 2;
    } else if (end_ == 5 && timer_ > v.lose_seconds) {
        end_ = 2;
        timer_ = 0.0;
        lose(host, v.failure_engineers, "Mission failed - engineers killed");
    } else if (end_ == 6 && timer_ > v.win_seconds) {
        end_ = 2;
        timer_ = 0.0;
        win(host);
    }
}

std::string C2m2Script::state_lines() const {
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "c2m2_ziel: %d\nc2m2_ende: %d\nc2m2_bits: 0x%03x\nc2m2_türme: %d\nc2m2_pioniere: %d\n"
                  "c2m2_arbeiter_weg: %d\n",
                  objective_, end_, bits_, derricks_left_, engineers_, workers_gone());
    return buf;
}

std::unique_ptr<MissionScript> make_c2m2() {
    return std::make_unique<C2m2Script>();
}

}  // namespace restta::mission::scripts
