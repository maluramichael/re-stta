// Missionsskript C1M2 (Paket w7-skripte-c1m2, seit w8-c1m2 auf den gemeinsamen Ereignissen, Entscheidung 13.27).
// Ablauf, Zielkette und Belege im Kopf von c1m2.h.
//
// Abbildung der Nachrichten des Originals (fn_4b1a30) auf die Engine:
//   1 Create                       -> create()
//   2 Destroy                      -> destroy()
//   8 je Bild                      -> tick(): erst alle neuen Ereignisse, dann on_frame()
//   0x913 Knoten betreten          -> ScriptSignal "node:<Notiz>" (MissionController); nur Einheiten des Strike-Teams
//   0x914 Knoten verlassen         -> ohne Gegenstück (die Steuerung meldet kein Verlassen); zählte nur +0x1e0
//   0x915 Landung                  -> DropshipLanded, nur die erste (13.27 c; L_4b2930 setzt Zustand 1 ohne Zählung)
//   0x916 Landungsschiff fertig    -> DropshipDone (nur Logzeile)
//   0x918 Wanzenloch zerstört      -> UnitKilled mit a = 0x22 (cleanup_spawn_effects_43b540), je Einheit einmal
//   0x919 Leutnant tot             -> UnitKilled einer Einheit mit UnitLeader: Zeit +0x0c nach +0x10
//   0x928 Rückholung gerufen       -> RetrievalCalled (HUD, Sonderbefehl "call retrieval")
//   0x92c Landungsschiff (L_4b2a7e, solange +0x1a4 die Instanz DropShip hält: Instanz 0xf4 SSDropShipLeave)
//                                  -> SequenceMessage a = 0x92c ohne Wirkung: das Strike-Team setzt in der Engine die
//                                     Tabellenlandung ab (13.20, 13.21 a)
//   0x939 Resurrect                -> ohne Gegenstück (Testnachricht; holt +0x10 nach +0x0c)
//   0x93a aus der Sequenz ss2B     -> SequenceMessage a = 0x93a (ssc1m2ss2_on_message_501120)
//   0xc13 Sequenz zu Ende          -> SequenceEnded (a = Index in c1m2_sequences())
//   0x1c14 Überflug zu Ende        -> ScriptSignal kSignalFlybyEnd (keine eigene Art)
// Den Zufall nimmt das Skript in derselben Reihenfolge wie das Original aus host.rng() (auch die rand() in
// sound_play_random_near_camera_4fe810); was andere Objekte des Originals dazwischen ziehen, fehlt.
#include "mission/scripts/c1m2.h"

#include "core/files.h"
#include "core/log.h"
#include "mission/bugholes.h"
#include "mission/commands.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m26_events.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "world/terrain_file.h"
#include "world/world.h"

#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

// sound_play_random_near_camera_4fe810: zehn Töne (Code der Funktion, je push imm32), die ersten fünf 35 bis 64 m,
// die übrigen 85 bis 114 m neben der Kamera.
constexpr std::array<int, 10> kRandomCameraSounds = {0x2c5, 0x2c3, 0x2c4, 0x2b7, 0x2c6,
                                                     0x315, 0x316, 0x317, 0x318, 0x319};

// Fortlaufende Nummer der Befehle des Skripts (UnitOrder::serial). Eigener Bereich, damit kein Befehl des HUD dieselbe
// Nummer trägt (die Systeme erkennen einen neuen Befehl an der Nummer).
constexpr uint32_t kScriptSerialBase = 0x40000000u;

// Zeitzähler wie das Original: float + Bilddauer, als float gespeichert.
float add_time(float t, double seconds) {
    return static_cast<float>(seconds + static_cast<double>(t));
}

}  // namespace

// ---------------------------------------------------------------- Lebenslauf

// Create (Nachricht 1). Reihenfolge wie fn_4b1a30: Datenblock nullen, Ansicht und Zeitgeber (Engine), Sequenzen laden,
// Modelle vorladen (Engine), Kartenobjekte verbergen, Zahl der Wanzenlöcher, Zeit der Explosionen (rand), RZone
// (foreach_result_488110, nur gefunden: table_add_entry_4f2a80(Knoten, 1, 0) als RetrievalZone Create), Soldaten an
// SS2B und SS2C (je drei rand), Tongruppe 0x40 (Engine: mission_sound_group), Sequenz DropShip starten.
void C1m2Script::create(ScriptHost& host) {
    *this = C1m2Script{};  // rep stosd über 0xaa Dwords
    cursor_ = host.events().next_seq();
    created_ = true;
    move_serial_ = kScriptSerialBase;
    const C1m2Values& v = c1m2_values();

    // obj_nearest_by_name1c_54aa40 bzw. obj_nearest_by_name8_54ad00: Kartenobjekt mit Namen, nächstes zum Punkt,
    // Bit 4 an der Instanz (verbergen). ABWEICHUNG: Das Original setzt das Bit beim ersten Objekt ohne Prüfung, ob es
    // gefunden wurde (Absturz ohne Objekt); hier nur, wenn es eines gibt.
    set_instance_hidden(host, 0, true);
    set_instance_hidden(host, 1, true);

    // UNIMAN 0x134 (entry_89_message_497f50): alle Einheiten aller Parteien mit Typ 0x22.
    bugholes_left_ = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.type == static_cast<game::units::TypeId>(v.bughole_type)) ++bugholes_left_;
    });
    effect_timer_ = 0.0f;
    effect_delay_ = rand_unit(host) * v.effect_period_min + v.effect_period_min;
    rzone_ = host.node_position(kC1m2RZone);  // foreach_result_488110
    if (rzone_)
        (void)mission::retrieval_zone(host.events(), RetrievalAction::Create, kC1m2RZone, *rzone_, v.rzone_entry_flags);
    if (const auto at = host.node_position(kC1m2Ss2b)) spawn_troopers(host, *at, group_a_);
    if (const auto at = host.node_position(kC1m2Ss2c)) spawn_troopers(host, *at, group_b_);
    sequence_busy_ = true;
    start_sequence(host, kC1m2SequenceDropship);
    dropship_playing_ = true;
    timer_ = 0.0f;
    state_ = 0;
    flag_4c_ = true;
    host.status().objective = state_;
}

// Destroy (Nachricht 2): Ton der Landung anhalten, Soldaten entfernen (0x114 an UNIMAN), Tongruppe, Musik, Sequenzen
// und Zeitgeber frei, Überflug beenden. In der Engine endet mit dem Einsatz alles davon; das Skript schreibt nichts.
void C1m2Script::destroy(ScriptHost& host) {
    (void)host;
}

void C1m2Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// ---------------------------------------------------------------- Nachrichten

void C1m2Script::on_event(ScriptHost& host, const GameEvent& e) {
    const C1m2Values& v = c1m2_values();
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() &&
                e.text.compare(0, kSignalNodePrefix.size(), kSignalNodePrefix) == 0) {
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()));
            } else if (e.text == kSignalFlybyEnd) {  // 0x1c14
                flyby_active_ = false;
            }
            break;
        case EventKind::DropshipLanded:  // 0x915
            // Zwei Sender in der Engine (Tabellenlandung mit unit = kNoUnit, Objekt SSDropShip des Abspielers): nur die
            // erste Landung zählt (13.27 c). Das Original zählt keine Schiffe, es setzt nur Zustand 1 und die Zeit
            // (L_4b2930); eine zweite Landung setzte es mitten im Einsatz auf Zustand 1 zurück.
            if (landed_) break;
            landed_ = true;
            state_ = 1;
            timer_ = 0.0f;
            break;
        case EventKind::DropshipDone:        // 0x916
            host.log("Dropship complete!");  // 0x56dd54
            break;
        case EventKind::SequenceEnded:  // 0xc13
            // Kennung a wie beim Start (13.27 b; im Original der Zeiger der Definition, L_4b2b72). Den Pfad (text)
            // prüft das Skript nicht, der Abspieler darf ihn in eigener Schreibweise zurückgeben.
            if (e.a < 0 || e.a >= kC1m2SequenceCount) break;
            on_sequence_end(host, e.a);
            break;
        case EventKind::SequenceMessage:
            if (e.a == kC1m2MessageShowAsthetic) set_instance_hidden(host, 0, false);  // L_4b2c7c
            // kC1m2MessageDropshipLeave (0x92c): Absetzen über die Tabellenlandung, siehe Kopf.
            break;
        case EventKind::RetrievalCalled:  // 0x928
            on_call_retrieval(host);
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            const int type = u ? static_cast<int>(u->type) : e.a;
            if (type == v.bughole_type || e.a == v.bughole_type) {
                for (const UnitId id : holes_seen_)
                    if (id == e.unit) return;  // je Loch nur ein 0x918 (cleanup_spawn_effects_43b540 einmal)
                holes_seen_.push_back(e.unit);
                on_bughole_destroyed(host);
            } else if (u && u->has(game::units::UnitLeader)) {
                saved_timer_ = timer_;  // 0x919
            }
            break;
        }
        default:
            break;
    }
}

// 0x928 (L_4b2b03): +0x4c = 1, Sequenz ret-in. ORIGINAL: Das Skript prüft nicht, ob die Löcher zerstört sind; die
// Sperre liegt im HUD (+0x28 Bit 0x100), frei erst bei aktiver Zone und Leutnant nahe RZone (MISSCONT,
// mission/retrieval.h). Test "0x928 wirkt ohne Prüfung".
// ABWEICHUNG: Das Original legt bei jedem 0x928 eine neue Instanz von ret-in an (+0x1cc überschrieben, ein zweites
// Boot stürzt ab). Hier startet ret-in höchstens einmal, weil die Kennung einer Sequenz je Einsatz eindeutig ist
// (13.27 b) und ein zweites SequenceEnded derselben Kennung den Ablauf nicht mehr ändert (+0x54 ist dann gesetzt).
void C1m2Script::on_call_retrieval(ScriptHost& host) {
    flag_4c_ = true;
    if (retrieval_started_) return;
    retrieval_started_ = true;
    start_sequence(host, kC1m2SequenceRetIn);
}

// 0x913: Einheit mit Flag 0x10000 (+0x18; vermutet: Strike-Team) betritt die Region eines Knotens; Vergleich der
// Notiz mit _strcmpi in der Reihenfolge SS2, SS2A, SS3, SS4.
void C1m2Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    if (!strike_team(host, unit)) return;
    const auto is = [&](std::string_view n) { return files::iequals(note, n); };
    if (is(kC1m2Ss2)) {
        if (ss2_) return;
        host.log("Unit entering SS2!");  // 0x56dda4
        ss2_ = true;
        trooper_timer_ = 0.0f;
        state_ = 2;
        alert_troopers(host, group_a_);
        // Nachricht 299 an UNIMAN mit unit_type22_dispatch_350_4b2d00: 0x350 mit (0x351, 0) an jedes Loch. Mit b = 0
        // löscht das Loch nur seinen festen Typ (Bit 0x200, entry_b5_message_439d20 Fall 0x350); in C1M2 hat kein Loch
        // einen festen Typ, darum ohne Marke. computer_state3_send_353_4b2d30: Löcher mit Datei-id 3 auf Modus 1.
        // 0x353 an die Löcher der Datei-id 3 (13.73); die alte Marke liest der Stand vor Welle 10 noch (idempotent,
        // entfällt mit der Integration von Welle 10).
        send_bughole_control(host.events(), c1m2_values().alert_bughole_id, {c1m2_values().alert_mode});
        signal(host, kSignalBugholeMode, c1m2_values().alert_bughole_id, c1m2_values().alert_mode);
    } else if (is(kC1m2Ss2a)) {
        if (ss2a_) return;
        host.log("Unit entering SS2A!");  // 0x56dd84
        ss2a_ = true;
        trooper_timer_ = 0.0f;
        state_ = 3;
        alert_troopers(host, group_b_);
    } else if (is(kC1m2Ss3)) {
        if (ss3_ || sequence_busy_) return;
        host.log("Unit entering SS3!");  // 0x56dd6c
        sequence_busy_ = true;
        ss3_ = true;
        start_sequence(host, kC1m2SequenceSs2b);
    } else if (is(kC1m2Ss4)) {
        if (ss4_) return;
        ss4_ = true;
        play(host, kC1m2DialogueSs4);
    }
}

// 0x918: ein Wanzenloch weniger. Nur bei genau 0 die Rückholung; der Zähler darf unter 0 fallen (ORIGINAL: Löcher,
// die nach Create entstehen, zählt Create nicht mit; der Zieltext zeigt dann eine negative Zahl).
void C1m2Script::on_bughole_destroyed(ScriptHost& host) {
    --bugholes_left_;
    if (bugholes_left_ == 0) {
        objective_line_ = kC1m2TextCleared;  // strcpy nach +0x68
        if (!cleared_) {
            host.log("Unit entering SS6");  // 0x56dd3c
            cleared_ = true;
            play(host, kC1m2DialogueBugholes);
            host.show_objective(kC1m2TextRetrieval);  // send_72b_4add70(locale_get_string(0x294), 1)
            timer_ = 0.0f;
            flag_4c_ = false;
            // table_entry_flag4_set_4f2d00(+0x168): Zone aktiv; den Ruf gibt danach die Rückholung frei
            // (table_entries_update_4f2ea0: Leutnant höchstens 40 m vom Knoten, kein Terraner in der Region der Zone,
            // Befund w8-rueckholung in mission/retrieval.h).
            (void)mission::retrieval_zone(host.events(), RetrievalAction::Activate, kC1m2RZone,
                                          rzone_.value_or(vec3{}));
        }
        objective_text_.clear();
        host.show_objective(objective_line_);  // send_72b_4add70(+0x68, 1)
        return;
    }
    if (bugholes_left_ == 1) {
        objective_line_ = kC1m2TextOneLeft;  // strcpy(+0x68, locale_get_string(0x291))
        objective_text_.clear();
        host.show_objective(objective_line_);
        return;
    }
    show_count(host);  // L_4b2a40: "%s %d %s" mit +0x60 (auch unter 0, ORIGINAL, siehe oben)
}

// sprintf(+0x68, "%s %d %s" 0x56dd30, locale_get_string(0x292), +0x60, locale_get_string(0x293)),
// send_72b_4add70(+0x68, 1). In der Engine: Zeile 0x292 als Rückfall (MissionStatus::objective_line, ohne Locale) und
// der zusammengesetzte Text über ScriptHost::show_objective_text (MissionStatus::objective_text, das HUD zeigt ihn vor
// der Zeile). ABWEICHUNG: +0x68 fasst 0x100 Byte (bis +0x168) und sprintf prüft keine Grenze; hier snprintf mit Grenze.
void C1m2Script::show_count(ScriptHost& host) {
    objective_line_ = kC1m2TextCountHead;
    const std::string head = host.locale_text(kC1m2TextCountHead);
    const std::string tail = host.locale_text(kC1m2TextCountTail);
    char buf[0x100];
    std::snprintf(buf, sizeof buf, "%s %d %s", head.c_str(), bugholes_left_, tail.c_str());  // kC1m2CountFormat
    objective_text_ = buf;
    host.show_objective(objective_line_);
    // Ohne Locale (beide Teile leer) bleibt es bei der Zeile; sonst stünde nur die Zahl im HUD.
    if (!head.empty() || !tail.empty()) host.show_objective_text(objective_text_);
}

// 0xc13 (Nachricht der Sequenz an die Mission, b = Sequenz): +0x1dc = 0 bei jeder Sequenz, dann ret-in oder DropShip.
void C1m2Script::on_sequence_end(ScriptHost& host, int index) {
    sequence_busy_ = false;
    const C1m2Values& v = c1m2_values();
    if (index == kC1m2SequenceRetIn) {
        if (retrieval_done_) return;
        play(host, kC1m2DialogueRetrieval);
        retrieval_done_ = true;
        set_instance_hidden(host, 1, false);  // c1m2DamRet2 wieder zeigen
        state_ = 5;
        timer_ = 0.0f;
    } else if (index == kC1m2SequenceDropship && !dropship_done_) {
        play(host, kC1m2DialogueDropship);
        dropship_done_ = true;
        host.play_effect(v.dropship_sound, camera_point(host));  // Kanal +0x2a4
        const float r = rand_unit(host);
        dropship_playing_ = false;
        flyby_timer_ = v.first_flyby_seconds;
        flyby_delay_ = r * v.flyby_period_min + v.flyby_period_min;
        show_count(host);  // "%s %d %s" mit +0x60
    }
}

// Nachricht 8 (je Bild): Zeiten +0x0c, +0x224, +0x14, Zufallston, dann der Zustand +0x18 (Sprungtabelle 0x4b2cc0).
void C1m2Script::on_frame(ScriptHost& host, double seconds) {
    const C1m2Values& v = c1m2_values();
    timer_ = add_time(timer_, seconds);
    flyby_timer_ = add_time(flyby_timer_, seconds);
    run_time_ = add_time(run_time_, seconds);
    if (rand(host) % 23 == 1) {
        // sound_play_random_near_camera_4fe810 (+0x26c): je Achse rand() % 30 + 35 bzw. + 85, dann einer von zehn.
        const vec3 c = camera_point(host);
        vec3 near_pos, far_pos;
        near_pos.x = static_cast<float>(rand(host) % 30 + 0x23) + c.x;
        near_pos.y = static_cast<float>(rand(host) % 30 + 0x23) + c.y;
        near_pos.z = static_cast<float>(rand(host) % 30 + 0x23) + c.z;
        far_pos.x = static_cast<float>(rand(host) % 30 + 0x55) + c.x;
        far_pos.y = static_cast<float>(rand(host) % 30 + 0x55) + c.y;
        far_pos.z = static_cast<float>(rand(host) % 30 + 0x55) + c.z;
        const int m = rand(host) % 10;
        host.play_effect(kRandomCameraSounds[static_cast<size_t>(m)], m < 5 ? near_pos : far_pos);
    }
    switch (state_) {
        case 0:
            if (timer_ > v.first_sound_seconds && !first_sound_) {
                first_sound_ = true;
                host.play_effect(v.first_sound, camera_point(host));
            }
            break;
        case 1:
            state_ = 4;
            host.play_music(v.battle_music);  // sound_stream_close_all_4f5230, sound_stream_play_4f5260(0xb)
            break;
        case 2: {
            trooper_timer_ = add_time(trooper_timer_, seconds);
            if (trooper_timer_ > v.trooper_sound_seconds && !trooper_sound_) {
                for (const UnitId id : group_a_) {
                    const Unit* u = host.units().find(id);
                    if (!u || !u->alive()) continue;
                    host.play_effect(v.trooper_sound, u->position);
                    trooper_sound_ = true;
                    break;
                }
            }
            if (trooper_timer_ > v.trooper_move_seconds && ss2_ && !group_a_moved_) {
                move_group(host, group_a_, -v.group_a_dx);
                group_a_moved_ = true;
                state_ = 4;
            }
            break;
        }
        case 3:
            trooper_timer_ = add_time(trooper_timer_, seconds);
            if (trooper_timer_ > v.trooper_move_seconds && ss2a_ && !group_b_moved_) {
                move_group(host, group_b_, v.group_b_dx);
                group_b_moved_ = true;
                state_ = 4;
            }
            break;
        case 4:
            ambient(host, seconds);
            break;
        case 5:
            // 0x924 mit 1 an den Einsatz; das Original schickt sie in jedem Bild nach 12 s, bis der Einsatz endet.
            if (timer_ > v.win_seconds && !finished_) {
                finished_ = true;
                host.finish(MissionOutcome::Won, "Mission completed");
            }
            break;
        default:
            break;
    }
}

// Zustand 4: Überflüge (+0x224 über +0x228) und Explosionen bzw. Leuchtkörper (+0x29c über +0x298) um die Kamera.
// Nur Darstellung; Lage der Kamera vermutet als Mitte des Strike-Teams (die Kamera folgt ihm, Entscheidung 13.9).
void C1m2Script::ambient(ScriptHost& host, double seconds) {
    const C1m2Values& v = c1m2_values();
    const auto offset = [&](float base, int range, float extra) {
        if (rand_even(host)) return base - (static_cast<float>(rand(host) % range) + extra);
        return static_cast<float>(rand(host) % range) + base + extra;
    };
    const auto ground = [&](vec3 p) {
        if (world::World* w = host.world(); w && w->loaded())
            if (const auto h = w->ground_height(p.x, p.y)) return *h;
        return p.z;
    };
    if (flyby_delay_ < flyby_timer_) {
        vec3 p = camera_point(host);
        p.x = offset(p.x, 50, 0.0f);
        p.y = offset(p.y, 50, 0.0f);
        const bool flag = rand(host) % 3 != 0;  // fünfter Wert an table_instance_new_5379f0 (Bedeutung offen)
        signal(host, kSignalC1m2Ambient, v.flyby_instance, flag ? 1 : 0, 0.0f, kNoUnit, p);
        flyby_active_ = true;
        flyby_timer_ = 0.0f;
        flyby_delay_ = rand_unit(host) * v.effect_period_min + v.effect_period_min;
    }
    effect_timer_ = add_time(effect_timer_, seconds);
    if (!(effect_delay_ < effect_timer_)) return;
    if (rand_even(host)) {
        // Explosion 70 bis 219 m neben der Kamera, 20 bis 40 m über dem Boden (grid_tri_height_544540).
        vec3 p = camera_point(host);
        p.x = offset(p.x, 150, v.far_offset);
        p.y = offset(p.y, 150, v.far_offset);
        p.z = 0.0f;
        p.z = ground(p);
        p.z = rand_unit(host) * v.explosion_height + p.z + v.explosion_height;
        const float size = rand_unit(host) * v.effect_period_min + v.effect_period_min;
        const int effect = rand_even(host) ? v.explosion_effect_a : v.explosion_effect_b;
        signal(host, kSignalC1m2Ambient, effect, 0, size, kNoUnit, p);
        host.play_effect(rand_even(host) ? v.explosion_sound_a : v.explosion_sound_b, p);
    } else {
        // Leuchtkörper (Instanz 0x7b) in 50 bis 149 m Abstand, Höhe 120 m, Ziel 30 bis 49 m weiter am Boden.
        const vec3 c = camera_point(host);
        const float angle = rand_unit(host) * v.full_turn;
        vec3 p{std::cos(angle), std::sin(angle), 0.0f};
        p.x = (static_cast<float>(rand(host) % 100) + v.near_offset) * p.x;
        p.y = (static_cast<float>(rand(host) % 100) + v.near_offset) * p.y;
        (void)rand(host);  // rand() ohne Verwendung (0x4b1f6e)
        p.x = c.x + p.x;
        p.z = v.flare_height;
        p.y = c.y + p.y;
        // Ziel des Leuchtkörpers (zweiter Punkt an table_instance_new_5379f0, Boden über height_raise_z_4fc030): die
        // Marke trägt nur den Start, das Ziel zieht nur den Zufall.
        (void)(rand_even(host) ? p.x - static_cast<float>(rand(host) % 10) : static_cast<float>(rand(host) % 10) + p.x);
        (void)(rand_even(host) ? p.y - static_cast<float>(rand(host) % 10) : static_cast<float>(rand(host) % 10) + p.y);
        signal(host, kSignalC1m2Ambient, v.flare_instance, 0, 0.0f, kNoUnit, p);
    }
    effect_timer_ = 0.0f;
    effect_delay_ = rand_unit(host) * v.effect_period_min + v.effect_period_min;
}

// ---------------------------------------------------------------- Hilfen

// spawn_three_troopers_4b2db0: drei Soldaten Typ 0x7a, Label "Trooper", Blick (0, 1, 0), Partei des Spielers
// (send_11b_49adc0), Versatz (0, 0), (2.5, 0), (2.5, 2.5) zum Knoten, Gesundheit mal 0.5, je ein rand() % 3 für die
// Ausrüstung (0x23c mit 0xac bzw. 0xb9; in der Engine ohne Wirkung), Flags & 0xef1fffff.
// ABWEICHUNG: Das Original schreibt die Lage jedes Soldaten in den Knoten zurück (der Knoten SS2B bzw. SS2C steht
// danach beim dritten Soldaten); das Wegnetz bleibt hier unverändert, weil nichts den Knoten danach liest.
void C1m2Script::spawn_troopers(ScriptHost& host, vec3 at, std::array<UnitId, 3>& out) {
    const C1m2Values& v = c1m2_values();
    static constexpr float kOffsets[3][2] = {{0.0f, 0.0f}, {2.5f, 0.0f}, {2.5f, 2.5f}};  // 0x40200000
    for (int i = 0; i < 3; ++i) {
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.trooper_type);
        req.side = Side::Human;
        req.position = vec3{at.x + kOffsets[i][0], at.y + kOffsets[i][1], at.z};
        req.yaw = 1.57079637f;  // Blick (0, 1, 0)
        req.label = std::string(kC1m2TrooperLabel);
        out[static_cast<size_t>(i)] = host.spawn(req);
        if (Unit* u = host.units().find(out[static_cast<size_t>(i)]))
            u->health = static_cast<float>(static_cast<double>(u->health) * v.trooper_health);
        (void)rand(host);  // rand() % 3: Ausrüstung
    }
}

// Knoten SS2 bzw. SS2A: Flags | 0x600000 und 0x246 (0xac, 1) an jeden Soldaten der Gruppe (Bedeutung vermutet:
// Waffe 0xac in die Hand, wach). In der Engine ohne Gegenstück; die Soldaten bleiben, wie sie sind.
void C1m2Script::alert_troopers(ScriptHost& host, const std::array<UnitId, 3>& group) {
    (void)host;
    (void)group;
}

// Zustand 2/3 nach 10 s: nur der erste vorhandene Soldat der Gruppe bekommt 0x246 und 0x265 (Ziel = Lage + (dx, 0, 0)).
// ORIGINAL: Die Schleife bricht nach dem ersten Soldaten ab; Ziel 0.5 m bzw. 1 m neben ihm.
bool C1m2Script::move_group(ScriptHost& host, const std::array<UnitId, 3>& group, float dx) {
    for (const UnitId id : group) {
        const Unit* u = host.units().find(id);
        if (!u || !u->alive()) continue;
        Command cmd;
        cmd.kind = CommandKind::Move;
        cmd.units = {id};
        cmd.point = vec3{u->position.x + dx, u->position.y, u->position.z};
        cmd.from_player = false;
        apply_command(host.units(), cmd, move_serial_, &host.events());
        return true;
    }
    return false;
}

// table_instance_new_1f_51ba50(def, 0, 0): SequenceStart mit a = Index, text = Pfad, b = Schalter aus der Tabelle
// (Kamera nach der Datei, ohne Darsteller wie die beiden Nullen des Originals).
void C1m2Script::start_sequence(ScriptHost& host, int index) {
    if (index < 0 || index >= kC1m2SequenceCount) return;
    const C1m2Sequence& q = c1m2_sequences()[static_cast<size_t>(index)];
    (void)mission::start_sequence(host.events(), q.index, q.path, q.flags);
}

void C1m2Script::play(ScriptHost& host, int number) {
    if (const C1m2Dialogue* d = c1m2_dialogue(number)) host.play_dialogue(number, d->name, d->def);
}

// Kartenobjekt verbergen (Bit 4 an der Instanz, world::kInstanceHidden) oder zeigen. Mit Welt direkt, sonst Marke.
void C1m2Script::set_instance_hidden(ScriptHost& host, int which, bool hidden) {
    const C1m2Values& v = c1m2_values();
    world::World* w = host.world();
    if (!w || !w->loaded()) {
        signal(host, kSignalC1m2Instance, which, hidden ? 1 : 0);
        return;
    }
    const std::string_view name = which == 0 ? kC1m2AstheticName : kC1m2DamRetName;
    const vec3 point = which == 0 ? v.asthetic_point : v.damret_point;
    const world::MapFile& map = w->map();
    int best = -1;
    float best_d2 = 0.0f;
    for (size_t i = 0; i < map.instances.size(); ++i) {
        const world::Instance& inst = map.instances[i];
        // obj_nearest_by_name1c_54aa40 vergleicht den Klassennamen (Objekt +0x1c, FOBI+0x14),
        // obj_nearest_by_name8_54ad00 den Namen der Instanz (+0x08, FOBI+0x00); belegt an der Karte c1m2 (Test).
        if (!files::iequals(which == 0 ? inst.class_name : inst.name, name)) continue;
        const vec3 c = inst.model < map.models.size()
                           ? world::instance_sphere(map.models[inst.model], inst).center
                           : vec3{inst.to_world.m[12], inst.to_world.m[13], inst.to_world.m[14]};
        const vec3 d = c - point;
        const float d2 = dot(d, d);
        if (best < 0 || d2 < best_d2) {
            best = static_cast<int>(i);
            best_d2 = d2;
        }
    }
    if (best < 0) return;
    if (hidden)
        w->set_instance_flags(static_cast<uint32_t>(best), world::kInstanceHidden, 0);
    else
        w->set_instance_flags(static_cast<uint32_t>(best), 0, world::kInstanceHidden);
}

void C1m2Script::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, float value, UnitId unit,
                        vec3 pos) {
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(text);
    e.a = a;
    e.b = b;
    e.value = value;
    e.unit = unit;
    e.pos = pos;
    host.events().push(std::move(e));
}

// Flag 0x10000 der Einheit (+0x18) im Original; Zuordnung zu UnitStrikeTeam vermutet (C1M1A prüft dasselbe Flag).
bool C1m2Script::strike_team(ScriptHost& host, UnitId unit) const {
    const Unit* u = host.units().find(unit);
    return u && u->alive() && u->has(game::units::UnitStrikeTeam);
}

// global_5b7f18 + 0x18 (Kamera). ScriptHost kennt die Kamera nicht: Mitte des lebenden Strike-Teams (vermutet), ohne
// Strike-Team die Rückholzone, sonst (0, 0, 0).
vec3 C1m2Script::camera_point(ScriptHost& host) const {
    vec3 sum;
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        sum = sum + u.position;
        ++n;
    });
    if (n > 0) return sum * (1.0f / static_cast<float>(n));
    return rzone_.value_or(vec3{});
}

// rand() & 0x80000001 == 0: gerade (rand ist nie negativ).
bool C1m2Script::rand_even(ScriptHost& host) {
    return (rand(host) & 1) == 0;
}

std::string C1m2Script::debug_state() const {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "c1m2_zustand: %d\nc1m2_löcher: %d\nc1m2_löcher_zerstört: %d\nc1m2_zeit: %.2f\n"
                  "c1m2_sequenz_läuft: %d\nc1m2_landung_fertig: %d\nc1m2_rückholung_fertig: %d\n"
                  "c1m2_knoten: SS2 %d SS2A %d SS3 %d SS4 %d\nc1m2_soldaten_a: %u %u %u\nc1m2_soldaten_b: %u %u %u\n"
                  "c1m2_zielzeile: %d\nc1m2_rückholung_gerufen: %d",
                  state_, bugholes_left_, cleared_ ? 1 : 0, static_cast<double>(timer_), sequence_busy_ ? 1 : 0,
                  dropship_done_ ? 1 : 0, retrieval_done_ ? 1 : 0, ss2_ ? 1 : 0, ss2a_ ? 1 : 0, ss3_ ? 1 : 0,
                  ss4_ ? 1 : 0, group_a_[0], group_a_[1], group_a_[2], group_b_[0], group_b_[1], group_b_[2],
                  objective_line_, retrieval_started_ ? 1 : 0);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m2() {
    return std::make_unique<C1m2Script>();
}

}  // namespace restta::mission::scripts
