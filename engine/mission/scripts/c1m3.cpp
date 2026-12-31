// Missionsskript C1M3 (Paket w7-skripte-c1m2, seit w8-c1m2 auf den gemeinsamen Ereignissen, Entscheidung 13.27).
// Ablauf, Zielkette und Belege im Kopf von c1m3.h.
//
// Abbildung der Nachrichten des Originals (fn_4b2fe0) auf die Engine:
//   1 Create, 2 Destroy, 8 je Bild    -> create(), destroy(), tick()
//   0x913 Knoten                       -> ohne Wirkung (das Original antwortet nur mit 1)
//   0x915 Landung                      -> aus begin_mission direkt (das Original schickt sie sich selbst);
//                                         DropshipLanded von außen ist nie die erste Landung (Kopf von c1m3.h) und
//                                         bleibt ohne Wirkung
//   0x918 Wanzenloch zerstört          -> UnitKilled mit Typ 0x22 (nur Logzeile)
//   0x919 Leutnant tot                 -> UnitKilled einer Einheit mit UnitLeader: Logzeile und Halt
//   0x91a Terraner tot                 -> UnitKilled der Partei Human (Logzeilen)
//   0x91c Bug tot (a5 = Typ)           -> UnitKilled mit Typ 0x15 (Plasma-Bug)
//   0x927 Terraner wach                -> UnitAwake (mission::WakeSystem bzw. wake_wounded; Kopf von c1m3.h)
//   0x928 Rückholung gerufen           -> RetrievalCalled
//   0x929 Uhr der Taktikkarte abgelaufen -> eigene Uhr des Skripts (ABWEICHUNG, siehe on_frame)
//   0xc13 Sequenz zu Ende              -> SequenceEnded (a = Index in c1m3_sequences())
//   0x1717 Sprechkopf zu Ende          -> DialogueFinished
//   0x1c14 Überflug zu Ende            -> ScriptSignal kSignalFlybyEnd (nur Logzeile, keine eigene Art)
//   an Bord (Flags 0x1000000/0x4000)   -> UnitRetrieved der Rückholung (zählt in on_ground nicht mehr)
// Nicht nachgebildet: 0x935 "Fake retrieval." und 0x939 "Resurrect." (Test- bzw. Schummelnachrichten, Entscheidung
// 13.13), 0x1413 "Sound finished" (nur Logzeile; SoundFinished der Engine kommt für jeden Ton), das Flackern der
// Lagerfeuer (field70_set_reciprocal_timer4_4b4bc0, ein rand() je Licht alle 0.0625 s; die Engine hat keine Lichter
// des Skripts, darum fehlen diese Zufallszahlen in der Folge).
// ABWEICHUNG: Die Logzeilen "C1M3: End dialog C1M3_Dialogue_SSn (...)" (0x56e1cc ...) tragen im Original in der
// Klammer eine Beschreibung des Dialogs; im öffentlichen Repo steht "(...)" wie bei C1M1A (Entscheidung 13.15).
#include "mission/scripts/c1m3.h"

#include "core/files.h"
#include "core/log.h"
#include "game/airstrike.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m2.h"
#include "mission/scripts/script_support.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "world/world.h"

#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

// Lebenslauf

// Create (Nachricht 1, 0x56e5e8): Datenblock nullen, Rückholzone, Zeit der Explosionen (rand), Tongruppe 0x80 (Engine:
// mission_sound_group), Sequenzen laden, Modelle vorladen (Engine), Kampfmusik, Verwundete, Sonderfiguren,
// Ereignissymbole, Zeiger. Die Wanzenlöcher sammelt MISSCONT (bug_holes_collect_5b8374_4f1860), die HUD-Schalter
// 0x80/0x100 (Rückholung gesperrt) und 0x737 bis 0x739 setzt die Engine.
void C1m3Script::create(ScriptHost& host) {
    host.log("C1M3: Create");  // 0x56e5e8
    *this = C1m3Script{};      // rep stosd über 0x5c Dwords
    cursor_ = host.events().next_seq();
    created_ = true;
    const C1m3Values& v = c1m3_values();
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    // c1m3_set_retrieval_zone_4b4410: Knoten RZone, table_add_entry_4f2a80(Knoten, 1, 0), Lage nach +0x3c.
    // ABWEICHUNG: Das Original prüft nicht, ob es den Knoten gibt (Absturz ohne RZone); hier nur mit Knoten.
    host.log("C1M3: Set retrieval zone");  // 0x56e870
    rzone_ = host.node_position(kC1m3RZone);
    if (rzone_)
        (void)mission::retrieval_zone(host.events(), RetrievalAction::Create, kC1m3RZone, *rzone_, v.rzone_entry_flags);
    effect_timer_ = 0.0;
    effect_delay_ = rand_unit(host) * v.effect_period_min + v.effect_period_min;
    host.log("C1M3: Play battle music");  // 0x56e574
    host.play_music(v.battle_music);      // sound_stream_close_then_play_field_74_4f2330
    spawn_wounded(host);
    find_special_units(host);
    init_markers(host);
    host.status().objective = state_;
}

// c1m3_create_in_game_units_4b4070: fn_4b4c50 für die sechs Verwundeten, dann je Verwundetem 0x225 (1), 0x226 (0),
// 0x41c (0xc0000: wach werden bei Berührung, 0x927), 0x41e (1), Flags & 0xef3fffff, Gesundheit mal Faktor.
void C1m3Script::spawn_wounded(ScriptHost& host) {
    host.log("C1M3: Create in game units");  // 0x56e784
    for (size_t i = 0; i < c1m3_troopers().size(); ++i) {
        const C1m3Trooper& t = c1m3_troopers()[i];
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(t.type);
        req.side = game::units::Side::Human;
        req.position = t.position;
        req.yaw = std::atan2(t.direction.y, t.direction.x);
        req.label = std::string(t.name);
        req.flags = game::units::UnitAsleep;
        const UnitId id = host.spawn(req);
        if (id == kNoUnit) continue;
        troopers_[static_cast<size_t>(trooper_count_++)] = id;
        if (Unit* u = host.units().find(id)) u->health = t.health * u->health;
    }
}

// c1m3_find_special_units_4b41a0: Rückruf c1m3_found_plasma_bug_4b4200 für alle Einheiten (UNIMAN 299).
void C1m3Script::find_special_units(ScriptHost& host) {
    const C1m3Values& v = c1m3_values();
    host.log("C1M3: Find Special Units");  // 0x56e7e0
    host.units().for_each([&](const Unit& u) {
        if (u.type != static_cast<game::units::TypeId>(v.plasma_type)) return;
        if (plasma_left_ > v.max_plasma - 1) {
            host.log("C1M3: ERROR - increment C1M3_MAX_PLASMA_BUGS");  // 0x56e820
            return;
        }
        logf(host, "C1M3: Found plasma bug UnitID=%3u", u.id);  // 0x56e7fc
        plasma_[static_cast<size_t>(plasma_left_++)] = u.id;
    });
    troopers_left_ = trooper_count_;
    logf(host, "C1M3: Found %d wounded troopers", troopers_left_);  // 0x56e7bc
    logf(host, "C1M3: Found %d plasma bugs", plasma_left_);         // 0x56e7a0
}

// c1m3_init_event_icons_4b4270: Symbol (Art 2) über jedem Verwundeten, Höhe + 5 * (+0x2c). Dann list_slots_init_4b4330:
// Zeiger auf das Lager (Feuer 3, sichtbar) und je Plasma-Bug (verborgen).
void C1m3Script::init_markers(ScriptHost& host) {
    host.log("C1M3: Initialise Event icons");  // 0x56e850
    for (int i = 0; i < trooper_count_; ++i) {
        const Unit* u = host.units().find(troopers_[static_cast<size_t>(i)]);
        if (!u) continue;
        icon_[static_cast<size_t>(i)] = true;
        signal(host, kSignalC1m3Icon,
               {.a = i, .b = 1, .unit = u->id, .pos = u->position + vec3{0.0f, 0.0f, u->height * 5.0f}});
    }
    signal(host, kSignalC1m3Pointer, {.a = 3, .b = 1, .pos = c1m3_fires()[2]});
    for (int i = 0; i < plasma_left_; ++i)
        if (const Unit* u = host.units().find(plasma_[static_cast<size_t>(i)]))
            signal(host, kSignalC1m3Pointer, {.a = i, .b = 0, .unit = u->id, .pos = u->position});
}

// Destroy (Nachricht 2): Töne, Tongruppe, Musik, Sequenzen, Symbole, Zeiger, Lichter und Zeitgeber frei; Verwundete,
// die nicht ins Strike-Team kamen (+0x04), frei. In der Engine endet mit dem Einsatz alles davon.
void C1m3Script::destroy(ScriptHost& host) {
    host.log("C1M3: Destroy");
}  // 0x56e5f8

void C1m3Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// Nachrichten

void C1m3Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text == kSignalFlybyEnd) host.log("C1M3: Flyby ended.");  // 0x56e250 (0x1c14)
            break;
        case EventKind::SequenceEnded:  // 0xc13, Kennung a wie beim Start (13.27 b); den Pfad prüft das Skript nicht
            if (e.a < 0 || e.a >= kC1m3SequenceCount) break;
            on_sequence_end(host, e.a);
            break;
        case EventKind::RetrievalCalled:
            on_call_retrieval(host);
            break;  // 0x928
        case EventKind::UnitRetrieved:
            for (const UnitId id : retrieved_)
                if (id == e.unit) return;
            retrieved_.push_back(e.unit);
            break;
        case EventKind::UnitAwake:
            if (e.other != kNoUnit) system_wakes_ = true;  // Wecker genannt: mission::WakeSystem läuft (13.75)
            on_awake(host, e.unit);
            break;
        case EventKind::UnitKilled:
            on_unit_killed(host, e);
            break;
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        default:
            break;  // DropshipLanded: siehe Kopf von c1m3.h (nur die eigene Landung in begin_mission zählt)
    }
}

// 0x915: Logzeilen, im Zustand 0 das Lagerfeuer und HUD-Schalter 0x20000 mit 0x733 (Engine), Zeit +0x4c = 0.
void C1m3Script::on_landed(ScriptHost& host) {
    host.log("C1M3: Dropship landed");  // 0x56e540
    const vec3 p = landing_point_, d = landing_direction_;
    logf(host, "C1M3: Landing point (%f,%f,%f) direction (%f %f %f) ", static_cast<double>(p.x),
         static_cast<double>(p.y), static_cast<double>(p.z), static_cast<double>(d.x), static_cast<double>(d.y),
         static_cast<double>(d.z));  // 0x56e508
    if (state_ != 0) return;
    camp_fire(host);
    timer_ = 0.0;
}

// 0x927 (unit_event_cb_4207c0: ein schlafender Verwundeter mit +0x28 Bit 0x80000 wird berührt): Platz suchen, Flags
// | 0x10e00000, 0x41e (0), Ton 0x183, ins Strike-Team (unit_slot_assign_4f1fa0), Symbol weg, Zähler +0xe8.
void C1m3Script::on_awake(ScriptHost& host, UnitId unit) {
    const C1m3Values& v = c1m3_values();
    const int slot = slot_of(unit);
    // Eine zweite Meldung zum selben Verwundeten (System und Skript im selben Tick) zählt nicht.
    if (slot >= 0 && (woken_ & (1u << slot))) return;
    logf(host, "C1M3: Terran awake UnitID=%u", unit);  // 0x56e3e0
    if (slot < 0) return;
    woken_ |= 1u << slot;
    if (Unit* u = host.units().find(unit)) {
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        host.play_effect(v.awake_sound, u->position);
        u->flags |= game::units::UnitStrikeTeam | game::units::UnitCameraGroup;
        joined_ |= 1u << slot;
        signal(host, kSignalC1m3Join, {.a = slot, .b = 0, .unit = unit});
    }
    // slot_clear_by_key_4b43c0
    for (int i = 0; i < 6; ++i)
        if (icon_[static_cast<size_t>(i)] && troopers_[static_cast<size_t>(i)] == unit) {
            icon_[static_cast<size_t>(i)] = false;
            signal(host, kSignalC1m3Icon, {.a = i, .b = 0, .unit = unit});
            break;
        }
    if (--troopers_left_ != 0) {
        state_ = 1;
        show_count(host, troopers_left_);
        return;
    }
    if (bits_ & kC1m3AllFound) return;
    trigger(host, kC1m3AllFound);
    if (plasma_left_ != 0) {
        state_ = 2;
        show_count(host, plasma_left_);
    } else {
        state_ = 1;
        host.show_objective(c1m3_text(0));  // locale_get_string_offset(0x295, 0)
    }
}

void C1m3Script::on_unit_killed(ScriptHost& host, const GameEvent& e) {
    const C1m3Values& v = c1m3_values();
    const Unit* u = host.units().find(e.unit);
    const int type = u ? static_cast<int>(u->type) : e.a;
    if (type == 0x22) {
        // ABWEICHUNG: Das Original schreibt die Datei-id des Lochs (+0x04); das Skript kennt nur die Einheit.
        logf(host, "C1M3: Bug hole destroyed wave=%u", e.unit);  // 0x56e41c (0x918)
        return;
    }
    if (u && u->side == game::units::Side::Human) {
        on_trooper_killed(host, *u);
        return;
    }
    // 0x91c mit Typ 0x15.
    if (type == v.plasma_type) on_plasma_bug_killed(host, e.unit);
}

void C1m3Script::on_trooper_killed(ScriptHost& host, const Unit& u) {
    logf(host, "C1M3: Terran unit killed UnitID=%u", u.id);  // 0x56e4e4 (0x91a)
    const int slot = slot_of(u.id);
    if (slot >= 0)
        logf(host, "C1M3: Wounded trooper <%.*s> killed",
             static_cast<int>(c1m3_troopers()[static_cast<size_t>(slot)].name.size()),
             c1m3_troopers()[static_cast<size_t>(slot)].name.data());  // 0x56e4c0
    if (u.has(game::units::UnitLeader)) {
        host.log("C1M3: Lieutenant killed.");  // 0x56e400 (0x919, vom HUD)
        halt(host);
    }
}

void C1m3Script::on_plasma_bug_killed(ScriptHost& host, UnitId unit) {
    logf(host, "C1M3: Plasma bug killed ID=%u (%d left)", unit, plasma_left_ - 1);  // 0x56e494
    for (int i = 0; i < 3; ++i)
        if (plasma_[static_cast<size_t>(i)] == unit) {
            logf(host, "C1M3: Hide pointer %d for unitID=%u", i, unit);  // 0x56e46c (Zeiger als Nummer)
            signal(host, kSignalC1m3Pointer, {.a = i, .b = 0, .unit = unit});
            break;
        }
    --plasma_left_;
    if (plasma_left_ == 0) {
        host.log("C1M3: All plasma bugs killed");  // 0x56e44c
        bits_ |= kC1m3PlasmaDead;
    } else if (plasma_left_ == 1) {
        if (!(bits_ & kC1m3DialogBusy) && state_ == 2 && !(bits_ & kC1m3Ss4)) trigger(host, kC1m3Ss4);
    } else if (plasma_left_ == 2) {
        if (!(bits_ & kC1m3DialogBusy) && state_ == 2 && !(bits_ & kC1m3Ss3)) trigger(host, kC1m3Ss3);
    }
    if (state_ != 2) return;
    if (plasma_left_ > 0)
        show_count(host, plasma_left_);
    else
        host.show_objective(c1m3_text(2));
}

// 0x1717 (nur bei laufendem Einsatz, global_5b7e84): Logzeile 0x56e20c, dann nach dem STTH_DEF.
void C1m3Script::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m3Dialogue* d = c1m3_dialogue(e.a);
    if (!d)
        for (const C1m3Dialogue& x : c1m3_dialogues())
            if (e.text == x.name) d = &x;
    logf(host, "C1M3: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", e.b, d ? d->address : 0u);
    const auto end = [&] {
        dialog_timer_ = 0.0;
        bits_ |= kC1m3DialogEnded;
    };
    if (!d) {
        end();
        return;
    }
    logf(host, "C1M3: End dialog %.*s (...)", static_cast<int>(d->name.size()), d->name.data());
    switch (d->number) {
        case kC1m3DialogueSs1a:
            state_ = 1;
            show_count(host, troopers_left_);
            break;
        case kC1m3DialogueSs1b:
            for (int i = 0; i < 3; ++i) {
                const Unit* u = host.units().find(plasma_[static_cast<size_t>(i)]);
                if (u && u->alive())
                    signal(host, kSignalC1m3Pointer, {.a = i, .b = 1, .unit = u->id, .pos = u->position});
            }
            state_ = 2;
            if (plasma_left_ > 0)
                show_count(host, plasma_left_);
            else
                host.show_objective(c1m3_text(2));
            break;
        case kC1m3DialogueSs2:
            if (!(bits_ & kC1m3Cleared)) trigger(host, kC1m3Cleared);
            for (int i = 0; i < 3; ++i)  // Zeiger der Plasma-Bugs (+0x68, ohne -1) verbergen
                if (plasma_[static_cast<size_t>(i)] != kNoUnit) signal(host, kSignalC1m3Pointer, {.a = i, .b = 0});
            state_ = 3;
            host.show_objective(c1m3_text(3));
            break;
        default:
            break;  // SS3, SS4: nur Logzeile
    }
    end();
}

// 0xc13 (0x56e28c): Ende der Sequenz ret_in bringt das Boot zum Landen, ret_out nur eine Logzeile.
void C1m3Script::on_sequence_end(ScriptHost& host, int index) {
    const C1m3Sequence* s =
        index >= 0 && index < kC1m3SequenceCount ? &c1m3_sequences()[static_cast<size_t>(index)] : nullptr;
    // pSSTask hat in der Engine keinen Wert (0), pSSDef steht für die Lage des Pfads in der Exe.
    logf(host, "C1M3: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)", 0u, s ? s->address : 0u);
    if (index == kC1m3SequenceRetIn) {
        if (!(bits_ & kC1m3BoatLanded)) trigger(host, kC1m3BoatLanded);
    } else if (index == kC1m3SequenceRetOut) {
        host.log("C1M3: Final Retrieval sequence ended.");  // 0x56e264
    }
}

// 0x928 (HUD, Spezialbefehl "call retrieval"). ORIGINAL: ohne Prüfung von Bit 0x100; die Sperre liegt im HUD
// (+0x28 Bit 0x100, MISSCONT table_entries_update_4f2ea0 gibt frei, wenn die Zone aktiv ist und der Leutnant
// höchstens 40 m vom Knoten RZone steht). Logzeilen und Bit 0x200 bei jedem Ruf, ret_in nur beim ersten (trigger).
void C1m3Script::on_call_retrieval(ScriptHost& host) {
    host.log("C1M3: SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL.");  // 0x56e3b0
    logf(host, "C1M3:   SGF_C1M3_RETRIEVAL_START %s.", (bits_ & kC1m3RetrievalStart) ? "set" : "cleared");
    logf(host, "C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL %s.", (bits_ & kC1m3Cleared) ? "set" : "cleared");
    trigger(host, kC1m3RetrievalStart);
    state_ = 4;
}

// 0x929: Uhr abgelaufen. Vor "Play retrieval out" verloren (0x924 mit 2, Grund Locale 0x29d).
void C1m3Script::on_timer_expired(ScriptHost& host) {
    host.log("C1M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");  // 0x56e31c
    if (bits_ & kC1m3RetrievalOut) return;
    host.log("C1M3: Mission failed - time elapsed.");  // 0x56e2f4
    if (!finished_) {
        finished_ = true;
        host.finish(MissionOutcome::Lost, "Mission failed - time elapsed");
    }
    saved_state_ = state_;
    state_ = 5;
}

// Nachricht 8: Zeit +0x4c, Dialogzeit (+0xb4 über 2 s löscht Bits 0 und 1), Zustand, Explosionen solange Plasma-Bugs
// leben. ABWEICHUNG: Die Uhr der Taktikkarte (210 s ab "Cleared for retrieval") zählt im Original das HUD und meldet
// 0x929; hier zählt das Skript sie in Spielzeit und meldet sie über die Marke c1m3_timer an die Anzeige.
void C1m3Script::on_frame(ScriptHost& host, double seconds) {
    const C1m3Values& v = c1m3_values();
    if (retrieval_running_) {
        retrieval_left_ = static_cast<float>(static_cast<double>(retrieval_left_) - seconds);
        if (retrieval_left_ <= 0.0f) {
            retrieval_left_ = 0.0f;
            retrieval_running_ = false;
            on_timer_expired(host);
        }
    }
    timer_ = float32(timer_ + seconds);
    if (bits_ & kC1m3DialogEnded) {
        dialog_timer_ = float32(dialog_timer_ + seconds);
        if (dialog_timer_ > v.dialog_clear_seconds) {
            host.log("C1M3: Dialog timer cleared");  // 0x56e558
            dialog_timer_ = 0.0;
            bits_ &= ~static_cast<uint32_t>(kC1m3DialogBusy | kC1m3DialogEnded);
        }
    }
    if (!system_wakes_) wake_wounded(host);  // entfällt mit der Integration von Welle 10 (13.75)
    update(host);
    if (plasma_left_ != 0) ambient(host, seconds);
}

// unit_order_step_41fce0 für die schlafenden Verwundeten, solange kein System weckt (Kopf von c1m3.h). Das Ereignis
// liest das Skript im nächsten Tick vor diesem Aufruf (on_awake löscht UnitAsleep), darum kommt es je Verwundetem nur
// einmal.
void C1m3Script::wake_wounded(ScriptHost& host) {
    const float range_sq = c1m3_values().wake_distance_sq;
    for (int i = 0; i < trooper_count_; ++i) {
        const UnitId id = troopers_[static_cast<size_t>(i)];
        const Unit* sleeper = host.units().find(id);
        if (!sleeper || !sleeper->alive() || !sleeper->has(game::units::UnitAsleep)) continue;
        bool touched = false;
        host.units().for_each([&](const Unit& u) {
            if (touched || u.id == id || u.side != sleeper->side || !u.alive() ||
                u.has(game::units::UnitAsleep | game::units::UnitHidden))
                return;
            const vec3 d = u.position - sleeper->position;
            if (!(dot(d, d) > range_sq)) touched = true;
        });
        if (touched) host.events().push(EventKind::UnitAwake, id);
    }
}

// c1m3_state_update_4b3ba0
void C1m3Script::update(ScriptHost& host) {
    const C1m3Values& v = c1m3_values();
    switch (state_) {
        case 0:
            begin_mission(host);
            return;
        case 1:
        case 2:
            if (!(bits_ & kC1m3Ss1a) && v.ss1a_seconds < timer_) trigger(host, kC1m3Ss1a);
            if (!(bits_ & (kC1m3Ss2 | kC1m3DialogBusy)) && (bits_ & kC1m3AllFound) && (bits_ & kC1m3PlasmaDead))
                trigger(host, kC1m3Ss2);
            return;
        case 3:
            state_ = 4;
            return;
        case 4:
            if (!(bits_ & kC1m3RetrievalOut) && (bits_ & kC1m3BoatLanded) && on_ground(host) == 0)
                trigger(host, kC1m3RetrievalOut);
            if (!(bits_ & kC1m3Completed) && (bits_ & kC1m3RetrievalOut) && v.completed_seconds < timer_)
                trigger(host, kC1m3Completed);
            return;
        default:
            return;
    }
}

// fn_4b3d30: ein Ereignis je Aufruf. Afterwards time +0x4c = 0, except for bits 0x200 and 0x400.
void C1m3Script::trigger(ScriptHost& host, uint32_t ev) {
    const bool reset_timer = ev <= kC1m3Ss2 ? trigger_dialogue(host, ev) : trigger_retrieval(host, ev);
    if (reset_timer) timer_ = 0.0;
}

// Dialogues (bits 0x4 to 0x80); true: reset time +0x4c.
bool C1m3Script::trigger_dialogue(ScriptHost& host, uint32_t ev) {
    switch (ev) {
        case kC1m3Ss1a:
            host.log("C1M3: Play SS1A dialogue");  // 0x56e768
            bits_ |= ev;
            play(host, kC1m3DialogueSs1a);
            return true;
        case kC1m3AllFound:
            host.log("C1M3: Found all wounded troopers");  // 0x56e744
            bits_ |= ev;
            signal(host, kSignalC1m3Pointer, {.a = 3, .b = 0});  // Zeiger auf das Lager (+0x80) verbergen
            if (!(bits_ & kC1m3PlasmaDead)) {
                host.log("C1M3: Play SS1B dialogue");  // 0x56e728
                play(host, kC1m3DialogueSs1b);
            }
            return true;
        case kC1m3Ss3:
            host.log("C1M3: Play SS3 dialogue");  // 0x56e70c
            bits_ |= ev;
            play(host, kC1m3DialogueSs3);
            return true;
        case kC1m3Ss4:
            host.log("C1M3: Play SS4 dialogue");  // 0x56e6f0
            bits_ |= ev;
            play(host, kC1m3DialogueSs4);
            return true;
        case kC1m3Ss2:
            host.log("C1M3: Play SS2 dialogue");  // 0x56e6d4
            bits_ |= ev;
            play(host, kC1m3DialogueSs2);
            return true;
        default:
            return false;
    }
}

// Retrieval and end (bits 0x100 to 0x1000); true: reset time +0x4c.
bool C1m3Script::trigger_retrieval(ScriptHost& host, uint32_t ev) {
    const C1m3Values& v = c1m3_values();
    switch (ev) {
        case kC1m3Cleared:
            // set_view_params_4f9ce0 (210 s), send_b1d_via_5b7efc_4f9d90 (Uhr läuft), Musik 0xc aus und 7 an,
            // table_entry_flag4_set_4f2d00 (Zone aktiv).
            host.log("C1M3: Cleared for retrieval");  // 0x56e6b4
            bits_ |= ev;
            retrieval_running_ = true;
            retrieval_left_ = static_cast<float>(v.retrieval_seconds);
            signal(host, kSignalC1m3Timer, {.a = 0, .b = 1, .value = static_cast<float>(v.retrieval_seconds)});
            host.play_music(v.retrieval_music);
            zone(host, static_cast<int>(RetrievalAction::Activate));  // table_entry_flag4_set_4f2d00(+0x16c)
            return true;
        case kC1m3RetrievalStart:
            host.log("C1M3: Start retrieval sequence");  // 0x56e674
            bits_ |= ev;
            // ABWEICHUNG: Das Original legt bei jedem 0x928 eine neue Instanz von ret_in an; hier höchstens eine, weil
            // die Kennung einer Sequenz je Einsatz eindeutig ist (13.27 b) und Bit 0x400 ein zweites Ende übergeht.
            if (!retrieval_started_) {
                retrieval_started_ = true;
                start_sequence(host, kC1m3SequenceRetIn);
            }
            return false;  // ohne Zeit +0x4c = 0
        case kC1m3BoatLanded:
            host.log("C1M3: Retrieval boat landed");  // 0x56e694
            bits_ |= ev;
            zone(host, static_cast<int>(RetrievalAction::Unlock));  // missioncont_unlock_rzone_4f3180(+0x16c)
            return false;
        case kC1m3RetrievalOut:
            host.log("C1M3: Play retrieval out");  // 0x56e658
            bits_ |= ev;
            start_sequence(host, kC1m3SequenceRetOut);
            host.log("C1M3: Play victory music");  // 0x56e63c
            host.play_music(v.victory_music);      // Strom 7 aus, sound_stream_close_then_play_8_4f2350
            return true;
        case kC1m3Completed:
            host.log("C1M3: Mission completed");  // 0x56e620
            bits_ |= ev;
            if (!finished_) {
                finished_ = true;
                host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit (1, 5)
            }
            saved_state_ = state_;
            state_ = 5;
            return true;
        default:
            return false;
    }
}

// c1m3_begin_mission_4b3cb0: Landepunkt und -richtung aus 0x56df38 und 0x56df88, 0x915 an sich selbst, Zustand 1,
// Zieltext locale_get_string_offset(0x295, 1).
void C1m3Script::begin_mission(ScriptHost& host) {
    host.log("C1M3: Begin mission");  // 0x56e608
    landing_point_ = c1m3_values().landing_point;
    landing_direction_ = c1m3_values().landing_direction;
    on_landed(host);
    state_ = 1;
    host.show_objective(c1m3_text(1));
}

// c1m3_begin_camp_fire_scene_4b4490: Sequenz c1m3init, Feuer 1 und 2 aus deren Einträgen Fire01/Fire02 (in der Engine
// die Vorgaben), Licht und Rauch an allen vier Feuern, Hindernisse an Feuer 3 und 4, Feuerton an 1, 3, 4, dann jede
// Einheit des Strike-Teams auf den Eintrag "Trooper%02d" der Sequenz (höchstens 18), Flags | 0x800000; Eingabe
// gesperrt (set_input_locked_52cfe0(1); die Engine sperrt über die Skriptfahrt der Kamera, Integration).
void C1m3Script::camp_fire(ScriptHost& host) {
    const C1m3Values& v = c1m3_values();
    host.log("C1M3: Begin camp fire scene");  // 0x56e91c
    start_sequence(host, kC1m3SequenceInit);
    // ABWEICHUNG: Feuer 1 und 2 stehen im Original an den Einträgen Fire01/Fire02 der Sequenz c1m3init
    // (table_entry_by_name_51bb70); ohne Leser der Sequenzen bleiben die Vorgaben der Exe.
    const auto fires = c1m3_fires();
    for (int i = 0; i < kC1m3FireCount; ++i) {
        const vec3 f = fires[static_cast<size_t>(i)];
        // Licht 1 m über dem Feuer (+ 0x55c30c), Rauch 2 m darüber (spawn_smoke_c1m3_4b4910, Logzeile 0x56e93c).
        signal(host, kSignalC1m3Fire,
               {.a = i, .b = 0, .pos = f + vec3{0, 0, 1.0f}, .value = v.fire_light_radius * v.fire_light_range});
        host.show({.kind = ScriptVisual::Kind::CampSmoke, .at = f + vec3{0, 0, 2.0f}});
        logf(host, "C1M3: Smoke created (%12.6f %12.6f %12.6f)", static_cast<double>(f.x), static_cast<double>(f.y),
             static_cast<double>(f.z + 2.0f));
    }
    signal(host, kSignalC1m3Obstacle, {.a = 2, .b = 0, .pos = fires[2], .value = v.fire_light_radius});
    signal(host, kSignalC1m3Obstacle, {.a = 3, .b = 0, .pos = fires[3], .value = v.fire_light_radius});
    host.play_effect(v.fire_sound, fires[0]);
    host.play_effect(v.fire_sound, fires[2]);
    host.play_effect(v.fire_sound, fires[3]);
    int n = 0;
    host.units().for_each([&](Unit& u) {
        // Flag 0x10000 (vermutet: Strike-Team), nicht 0x1004000 (an Bord bzw. tot) und nicht 0xc8.
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        char entry[24];
        std::snprintf(entry, sizeof entry, "Trooper%02d", n + 1);
        logf(host, "C1M3: Setting unit position for <%s>", entry);  // 0x56e8d8
        if (n < 18) {
            // Die Sequenz c1m3init der Installation hat die Einträge Trooper01 bis Trooper18 (Test).
            signal(host, kSignalC1m3Place, {.a = n + 1, .b = 0, .unit = u.id});
            ++n;
        }
    });
}

// c1m3_halt_mission_4b4f10 (0x919): Uhr anhalten, Zustand 5.
void C1m3Script::halt(ScriptHost& host) {
    host.log("C1M3: Halt mission");  // 0x56e9b4
    if (bits_ & kC1m3Cleared) {
        stopped_at_ = retrieval_left_;
        retrieval_running_ = false;
        signal(host, kSignalC1m3Timer, {.a = 0, .b = 0, .value = stopped_at_});
        logf(host, "C1M3: Timer stopped at %8.4f", static_cast<double>(stopped_at_));  // 0x56e994
    }
    saved_state_ = state_;
    state_ = 5;
}

// timer_random_effect_near_5b7f18_4b4f60: wie C1M2 Zustand 4 ohne Überflug (Zufall in derselben Reihenfolge).
void C1m3Script::ambient(ScriptHost& host, double seconds) {
    const C1m3Values& v = c1m3_values();
    effect_timer_ = float32(effect_timer_ + seconds);
    if (!(effect_delay_ < effect_timer_)) return;
    vec3 c;
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        c = c + u.position;
        ++n;
    });
    if (n > 0) c = c * (1.0f / static_cast<float>(n));
    const auto offset = [&](float base, int range, float extra) {
        if (rand_even(host)) return base - (static_cast<float>(rand(host) % range) + extra);
        return static_cast<float>(rand(host) % range) + base + extra;
    };
    if (rand_even(host)) {
        vec3 p = c;
        p.x = offset(p.x, 150, v.far_offset);
        p.y = offset(p.y, 150, v.far_offset);
        p.z = 0.0f;
        if (world::World* w = host.world(); w && w->loaded())
            if (const auto h = w->ground_height(p.x, p.y)) p.z = *h;
        p.z = rand_unit(host) * v.explosion_height + p.z + v.explosion_height;
        const float size = rand_unit(host) * v.effect_period_min + v.effect_period_min;
        const int effect = rand_even(host) ? v.explosion_effect_a : v.explosion_effect_b;
        signal(host, kSignalC1m3Ambient, {.a = effect, .b = 0, .pos = p, .value = size});
        host.play_effect(rand_even(host) ? v.explosion_sound_a : v.explosion_sound_b, p);
    } else {
        const float angle = rand_unit(host) * v.full_turn;
        vec3 p{std::cos(angle), std::sin(angle), 0.0f};
        p.x = (static_cast<float>(rand(host) % 100) + v.near_offset) * p.x;
        p.y = (static_cast<float>(rand(host) % 100) + v.near_offset) * p.y;
        (void)rand(host);
        p = vec3{c.x + p.x, c.y + p.y, v.flare_height};
        (void)(rand_even(host) ? rand(host) % 10 : rand(host) % 10);  // Ziel des Leuchtkörpers (nur Zufall)
        (void)(rand_even(host) ? rand(host) % 10 : rand(host) % 10);
        signal(host, kSignalC1m3Ambient, {.a = v.flare_instance, .b = 0, .pos = p});
    }
    effect_timer_ = 0.0;
    effect_delay_ = rand_unit(host) * v.effect_period_min + v.effect_period_min;
}

// Hilfen

// unit_count_flag_filter_497ba0(…, 0x1004000, 0x10000000): Plätze des Strike-Teams, lebend, mit Bit 0x10000000 und
// ohne 0x1004000. Engine: lebende Einheiten mit UnitStrikeTeam, die nicht an Bord gemeldet sind (UnitRetrieved) und
// nicht verborgen sind (die Rückholung verbirgt Einheiten an Bord, mission/retrieval.h).
int C1m3Script::on_ground(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return;
        for (const UnitId id : retrieved_)
            if (id == u.id) return;
        ++n;
    });
    return n;
}

int C1m3Script::slot_of(UnitId unit) const {
    if (unit == kNoUnit) return -1;
    for (int i = 0; i < 6; ++i)
        if (troopers_[static_cast<size_t>(i)] == unit) return i;
    return -1;
}

// sprintf "%s (%d %s)" (0x56e440) aus der Zeile des Zustands (locale_get_string_offset(0x295, Zustand)), der Zahl und
// Zeile 0x29c, send_72b_4add70. Wie bei C1M2 bleibt die Zeile als Rückfall ohne Locale (MissionStatus::objective_line),
// der zusammengesetzte Text geht über show_objective_text.
void C1m3Script::show_count(ScriptHost& host, int count) const {
    const int line = c1m3_text(state_);
    host.show_objective(line);
    const std::string head = host.locale_text(line);
    const std::string tail = host.locale_text(kC1m3TextCountSuffix);
    if (head.empty() && tail.empty()) return;
    char buf[0x100];
    std::snprintf(buf, sizeof buf, "%s (%d %s)", head.c_str(), count, tail.c_str());
    host.show_objective_text(buf);
}

// table_instance_new_1f_51ba50(def, 0, 0): SequenceStart mit a = Index, text = Pfad, b = Schalter der Tabelle, ohne
// Darsteller (die Plätze "Trooper%02d" setzt das Skript selbst über kSignalC1m3Place, Nachricht 0x24b je Einheit).
void C1m3Script::start_sequence(ScriptHost& host, int index) {
    if (index < 0 || index >= kC1m3SequenceCount) return;
    const C1m3Sequence& q = c1m3_sequences()[static_cast<size_t>(index)];
    (void)mission::start_sequence(host.events(), q.index, q.path, q.flags);
}

// Rückholzone RZone (+0x16c): Activate (table_entry_flag4_set_4f2d00) bzw. Unlock (missioncont_unlock_rzone_4f3180).
// Lage aus +0x3c (ohne Knoten der Nullvektor: Lage aus dem Wegnetz, mission/retrieval.h).
void C1m3Script::zone(ScriptHost& host, int action) {
    (void)mission::retrieval_zone(host.events(), static_cast<RetrievalAction>(action), kC1m3RZone,
                                  rzone_.value_or(vec3{}));
}

void C1m3Script::play(ScriptHost& host, int number) {
    if (const C1m3Dialogue* d = c1m3_dialogue(number)) host.play_dialogue(number, d->name, d->def);
    bits_ |= kC1m3DialogBusy;  // set_flag1_send_1713_4e8340
}

float C1m3Script::rand_unit(ScriptHost& host) {
    return static_cast<float>(rand(host)) * c1m3_values().rand_scale;
}

std::string C1m3Script::debug_state() const {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "c1m3_zustand: %d\nc1m3_bits: 0x%04x\nc1m3_verwundete: %d von %d\nc1m3_strike_team_neu: 0x%02x\n"
                  "c1m3_plasma_bugs: %d\nc1m3_zeit: %.2f\nc1m3_dialogzeit: %.2f\nc1m3_rückholuhr: %s %.1f\n"
                  "c1m3_an_bord: %zu",
                  state_, bits_, troopers_left_, trooper_count_, joined_, plasma_left_, timer_, dialog_timer_,
                  retrieval_running_ ? "läuft" : "steht", static_cast<double>(retrieval_left_), retrieved_.size());
    return buf;
}

std::unique_ptr<MissionScript> make_c1m3() {
    return std::make_unique<C1m3Script>();
}

}  // namespace restta::mission::scripts
