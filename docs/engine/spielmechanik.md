# Eigene STTA-Engine (#3251): Abspann, C2M1, Ausrüstung, Gutschrift, Heilen, C3M4

Teil von [docs/engine.md](../engine.md).

Abspann, C2M1, Pflichtausrüstung, Gutschrift, C3M4 und C3M2: [einsaetze](spielmechanik/einsaetze.md).

## Angriffsbefehl ohne Sicht (RST-4084)

Nvidia-Stand, belegt: Steht das Ziel eines Angriffsbefehls in Reichweite, prüft `cmd_target_step_4241d0` (0x4241d0) die Waffe (Nachricht 0x23b). Meldet `attack_check_flags_42d650` (0x42d650) Bit 8 (die Sichtprobe `sight_test_4a6340` sieht als ersten Treffer nicht das Ziel), gibt der Schritt 3 zurück, und Fall 1 von `unit_command_update_424f70` (0x424f70) führt die Einheit weiter auf das Ziel zu.

Engine: `WeaponSystem::no_sight` (letzte Prüfung trug `FireNoSight`), `MissionSystems` gibt `MovementSystem` dann fast keine Angriffsreichweite, der Soldat geht weiter, bis er sieht. Vorher blieb er mit Angriffsauftrag stehen und wurde dort getötet. Folge für Skripte: ein Angriffsbefehl auf ein verdecktes Ziel führt die Einheit hin, auch den Leutnant.

Beim Anmarsch übernimmt der Beweger die Blickrichtung nicht, die die Waffen setzen (RST-5913): Das Original dreht erst in Reichweite zum Ziel (0x424f70 Fall 1, 0x4241d0). Sonst stand ein Soldat, dessen Weg vom Ziel weg begann, für immer.

## Claw on a slope (RST-6191)

A warrior does not strike a victim that stands more than 10 degrees above or below it. The claw (`0x45b800`, message `0x23f`) compares the 3D direction to the target with the facing of the bug, cosine 0.98481 (`0x55c690`), and that facing is always level (`object_set_heading_49c470`). Then `approach_target_435c10` does not stop: the bug walks on and pushes the lighter soldier to other ground. Engine: `game::claw_blocked_by_slope`, used by `BugAi::step` and `MovementSystem::hold_at_occupied_target`.

Until RST-6191 the bug stood still there. With a soldier out of ammunition both stood for good (C1M5, seed 1, node 721: 16080 ticks). ORIGINAL: an aggressive soldier with a move order halts for a target within 12 m without ammunition too: `cmd_target_step_4241d0` returns 2, `dispatch_by_mode64_429e90` sends `0x17`.

## Heilen und Reparatur (#3251)

Nvidia-Stand. Belegt:

- Angebot: `slot_flags_collect_4acf70` bildet je Typ die Maske +0xdc4 (Bit = Index des Sonderbefehls). Sanitäter (Typ 120/121) `0x81` (Heal, Medevac), Combat Engineer (116/117) `0x242` (Repair, LayMines, DetonateMines).
- Befehl: Klick im Zeigermodus 9 bzw. 10 schickt `0x270` bzw. `0x271` (`rect_click_apply_47f4d0`). `entry_c8_message_413930` (Klasse 200, nur Typ 120/121) legt den Auftrag `0xe` an, `entry_d5_message_40b930` (Klasse 213) den Auftrag `0xf`, beide mit Reichweite 5.0. Ziele ohne Bedarf nimmt `list_1f0_add_if_42c9c0` nicht an; weitere Ziele hängen sich während der Behandlung an die Liste +0x1f0.
- Wirkung (`unit_command_update_424f70`): bis auf unter 5 m in der Ebene (`0x4230e0`) herangehen, zum Ziel drehen, Gesundheit +0x84 um 10 je Sekunde (`0x55c3ec`, `0x4231c0`) bzw. Panzerung +0x80 um 5 je Sekunde (`0x55c344`, `0x423120`) bis zum Höchstwert, dann das nächste Ziel. Verbraucht wird nichts. Beide Zustände (`0x13`, `0x12`) zeigen Animation 37 `medicheal` (`unit_anim_state_update_4213a0`).

Engine: `game/specialists.h` (`SpecialistSystem`, Phase C nach den Waffen) liest `SpecialCommand` mit Heal oder Repair und gibt den Auftrag an die passenden Einheiten der Auswahl (dass `send_125_49ab80` an die ganze Auswahl geht, ist **vermutet**). Das Herangehen macht `MovementSystem`, während der Behandlung schießt die Einheit nicht. HUD-Angebot je Typ in `MissionSystems`, ohne Route `order heal ZIEL` und `order repair ZIEL`. Nur eigene Soldaten und Fahrzeuge sind Ziele (**vermutet**, Zeiger `healno`).

C2M2 und C2M4: Die Reparaturen der Bohrtürme und des Generators laufen im Skript, sobald der Engineer den Knoten betritt (`0x913`, dann `0x272`; `c2m2.cpp`, `c2m4.cpp`), nicht über den Befehl Repair.

Nicht gebaut (Minen und Medevac haben eigene Abschnitte): das Heilen aller Verwundeten per Rahmen (`screen_rect_select_47fe40`), Die Booster 208/209 wirken über die Technikknöpfe (`docs/engine/tech-items.md`).

## Sonderbefehle: Angebot und Auslöser (RST-3857)

Nvidia-Stand, gelesen im Referenz-Build (`src/re/game/text_4a.cpp`, `text_4a_w201.cpp`, `text_47_w181.cpp`), nicht im Spiel gefahren. Belegt:

**Angebot** (`slot_flags_collect_4acf70`, Maske +0xdc4, Typ aus `engine/game/units/type_catalog_table.cpp`):

| Typ | Einheit | Befehle |
|---|---|---|
| 92 bis 95 | Kommandoanzug Stufe 0 und 1 | PowerShield |
| 98 bis 101 | Marauder Stufe 0 und 1 | MicroRocket |
| 104 bis 107 | Scout Stufe 0 und 1 | SpyCam |
| 116, 117 | Combat Engineer | Repair, LayMines, DetonateMines |
| 120, 121 | Sanitäter | Heal, Medevac |
| 124, 125 | MISt | Snipe, Cloak |
| 126, 127, 132 | Psychic, Colonel Cheng | SenseBug, ControlMind, ForceShield, PsychicShadow |

Dazu Airstrike für eine einzelne Einheit des Teams (+0x40 gleich dem des Eintrags +0x1f4 im Objekt aus `global_5b7e90_field_94_4f0290`, und +0x28 ohne 0x800; das ist der Platz 0 des Strike-Teams, den `misscont_create_units_4f00e0` mit dem Leutnant füllt) und Artillery für Waffen, deren Wert +0x30 gleich 1.0 ist.

**Auslöser** (`command_buttons_update_4a98f0`, je Zweig mit eigenem Logtext; Modus = +0x68, Zustand = +0x50):

| Befehl | Zustand, Modus | Nachricht |
|---|---|---|
| heal, repair | 1, 9 bzw. 0xa | Klick aufs Ziel: `0x270` bzw. `0x271` |
| medevac | 1, 0x11 | Klick auf einen Gefallenen; Vorrat begrenzt, sonst Stimme 0x3d (Abschnitt "Medevac and the time limit of the fallen") |
| Lay mines | 4, 0x10 | Klick auf den Boden: `0x26f` mit dem Punkt an die Auswahl |
| detonate mines | 0, 0x13 | sofort: `0x427` und `0x52` je Combat Engineer mit Flag 0x800000 |
| snipe | 0xf, 0x12 | **no click on a target**: `0x11f` and `0x275(1, 0)` open the sniper scope (section "Sniper scope") |
| cloak | 0, 0x14 | `0x25d(1, 1)`, dann `0x25c(1, 1)` an die Auswahl (`send_125_49ab80`); der MISt kennt nur `0x25d` |
| psychic shadow | 0, 0xe | `0x25c`, dann `0x25d` |
| power shield | 0, 0x15 | `0x242`, dann `0x25b` |
| force shield | 0, 0xd | `0x25b`, dann `0x242` |
| sense bug | 0, 0xb | `0x25a` |
| control mind | 3, 0xc | Klick auf eine Einheit |
| airstrike | 4, 0x1c | Klick; nur solange `counter_below_field_9c_4f22a0` wahr ist und +0x28 ohne 0x800 |
| spy cam | 0x10, 0x1e | **no click on a target**: `0x11f` and `0x256` send the camera out ([spy-cam.md](spy-cam.md)) |
| Micro Rocket, Artillery | 2, 0x1f bzw. 0x20 | Klick aufs Ziel; bei bestimmtem Besitzerflag stattdessen `0x283` |

Nachrichtenpaare: Beim MISt ist `0x25d` die Tarnung, für `0x25c` (Schatten des Psychic) hat sein Handler keinen Fall (Abschnitt Cloak). Für den Schatten und die beiden Schilde bleibt **vermutet**: die erste Nachricht schaltet den Befehl um, die zweite den Gegenpart aus.

## Luftschlag (RST-5679)

Code: `engine/game/airstrike.{h,cpp}` (Regeln), `airstrike_draw.{h,cpp}` (Bild), Verdrahtung `MissionSystems::make_airstrikes`. Test: `engine/tests/game/test_airstrike.cpp`. Debug: `order airstrike ZIEL|X,Y` (wie Strg+A und Klick), `airstrikes` (Vorrat, laufende Schläge).

**Belegt** (Nvidia-Stand, in den Handlern gelesen):

| Was | Wert | Stelle |
|---|---|---|
| Angebot | nur der Leutnant (Platz 0 des Teams), Bit 13 | `slot_flags_collect_4acf70` |
| Sperre durch die Mission | Nachricht 0x738 mit 0 nimmt den Knopf weg, mit 1 kommt er zurück | `dispatch_738_then_723_4ae120` |
| Vorrat | Leveltabelle +0x9c: C1M2 bis C1M6 1; C2M1 bis C2M3, C2M5 bis C2M7, C3M2 bis C3M4, C3M6, ENDGAME 2; sonst 0 | `counter_below_field_9c_4f22a0`, Zähler `0x5b8370` |
| Verbrauch | beim Klick, nicht beim Treffer; leerer Vorrat zeigt das Bild gesperrt | `0x4f22e0`, `panel_slot_buttons_update_4ab6f0` |
| Zahl im HUD | Stufenvorrat minus Verbrauch am Knopf "Air strike", gelb, Schrift 1, unten rechts wie bei den Minen; bei 0 ist der Knopf gesperrt und die Zahl weg | `0x4a90f0` (Knopf +0x2e1c, Bit 0x200, Wert `field_9c_minus_counter_clamped_4f22c0`), `panel_slot_buttons_update_4ab6f0` Fall 13 |
| Auslösen | Ton 0x17c, Nachricht 0x276 mit dem Punkt, Objekt Typ 143 | `command_buttons_update_4a98f0`, `0x428812` |
| Anflug | 5 Jäger (`tacfighter.pow`) im V, 160 m/s, Richtung vom Kartenursprung zum Ziel, nach 13,75 s am Ziel, nach 19,375 s weg | `slot_spawn_effects_45aa20`, `0x55c688`, `0x55c684` |
| Höhe | 40 m über Ziel und Boden, 30 m Vorausschau, Steigen mit dt² · 80 | `airstrike_message_459ea0`, `0x55c4c4`, `0x55c3bc`, `0x55c66c` |
| Bomben | 5 je Jäger, alle mehr als 0,05 s eine; fallen senkrecht, Startgeschwindigkeit 0 bis 9,95 m/s, 9,8 m/s² | `slot_effect_spawn_45a880`, `0x55c360` |
| Schaden | Satz 143 (HP und ARM je -100, RANGE 20 m, Abfall auf die Hälfte), alle Typen mit Flag 0x400000, auch eigene Leute; Gutschrift an den Leutnant | `grid_push_from_point_45b060`, `inflict_damage_4a5280` |
| Einschlag | Ton zufällig aus sieben (0x2bc bis 0x2bf, 0x2e4 bis 0x2e6), Explosion 7 m mal 1,00 bis 1,99 | `airstrike_message_459ea0` |

Sperren der Missionen: C1M1A bis C1M1D, C1M3, C1M7, C3M1 und C3M7 sperren beim Create und geben nie frei (in C1M3 bleibt der Vorrat von 1 also ungenutzt). C2M5 (Plasma-Zähler, der wegen eines Fehlers im Original nie 0 erreicht), C2M6 (Dialog SS3), C2M7 (Knoten SS3), C3M4 (Dialog SS2), C3M5 und C3M6 (letzter Plasma-Bug tot) geben frei. Das Lösungsbuch bestätigt C2M4 ohne Luftschlag und den Leutnant als einzigen Rufer.

**Vermutet oder abweichend:**

- Treffer gelten bis 20 m Abstand wie bei den Granaten. Das Original besucht alle Zellen des 10-m-Rasters im Umkreis und klemmt den Abstand, Einheiten knapp außerhalb nehmen dort noch halben Schaden.
- Der Strahl nach unten (`nearest_hit_42d320`) trifft hier nur den Boden (`World::ground_below`).
- Die Kondensstreifen sind zwei verblassende Streifen statt der Effekte 0x1313; die Explosion ist der vorhandene Feuerball.
- Das Steigen hängt im Original von der Bildrate ab; hier gilt der feste Takt von 30 Hz.
- Aussehen ohne Vergleichsbild: In zwei durchgesehenen Aufnahmen des Originals (C3M2, C2M3) kommt kein Luftschlag vor. Formation, Zeiten und Modelle stammen aus den Handlern.

## Minen (RST-5680)

Code: `engine/game/mines.{h,cpp}` (Regeln), `mines_draw.{h,cpp}` (Bild), Verdrahtung `MissionSystems::make_mines`. Tests: `engine/tests/game/test_mines.cpp`, das Herangehen in `test_move_attack.cpp`. Debug: `order mines X,Y` (wie Taste L und Klick), `order detonate` (wie Taste D), `minefield` (liegende Minen, Vorrat, Explosionen).

**Belegt** (Nvidia-Stand, in den Handlern gelesen):

| Was | Wert | Stelle |
|---|---|---|
| Angebot | nur Typ 116 und 117 (Combat Engineer), Bits 6 und 9 | `slot_flags_collect_4acf70` |
| Legen | Klick auf den Boden, `0x26f` an die Auswahl, Auftrag 0xd; ein Klick ist ein Wurf | `rect_click_apply_47f4d0` (Fall 4), `terran_combateng_message_40b930`, `unit_command_update_424f70` |
| Reichweite | bis Abstand² < 30² - 1 herangehen, dann werfen | `range_flag_update_4235f0`, Satz 169 |
| Wurf | 5 Minen quer zur Wurfrichtung bei -7,5, -4,5, -1,5, 1,5 und 4,5 m, jede 0 bis 2,97 m weiter; 0,25 m über dem Boden | `weapon_mine_message_463580` (0x23c), `0x55c4e4`, `0x55c418` |
| Takt | 5 s zwischen zwei Würfen (SPD 0,2), der erste sofort | ebenda |
| Vorrat | 10 Magazine zu 10 Minen, also 20 Würfe; ohne Vorrat verfällt der Auftrag | Satz 169 (NumHarnessClips) und 3, `mode_value_42e260`, `move_to_point_step_424940` |
| Flug | 30 m/s über dem Boden, Bogen mit 2,4 t² | `launch_init_4561e0`, `0x55c3d4`, `0x55c60c` |
| Kontakt | eine gelandete Mine zündet, sobald ein Objekt näher als 2,5 m ist (RANGE 5 mal 0,5), und trifft alles in diesen 2,5 m | `projectile_mine_message_455b60` (0x213), `nearby_objects_notify_456290` |
| Wer auslöst | alles mit Typflag 0x400000 oder 0x20000, **auch eigene Leute**; andere Minen nicht | want `(Flags & 0x200000) << 1` (`0x4975b1`) und 0x20000 (`0x455e47`), Liste +0xf0 aus `grid_visit_cells_497a60`; die Seite zählt nur, wenn `0x5b4634` gesetzt ist (eine Phase in C3M1) |
| Zünden | alle Minen der gewählten Pioniere, je Mine einmal nach 100 bis 1099 ms; ohne Kontakt trifft sie alles bis RANGE 5 m plus Radius des Ziels | `command_buttons_update_4a98f0` (Modus 0x13), Nachrichten 0x427 und 6 |
| Schaden | Satz 82 (HP und ARM je -50, Abfall auf die Hälfte bei 5 m), Gutschrift an den Pionier; ist er entfernt, explodiert die Mine ohne Schaden | `inflict_damage_4a5280`, `send_11a_49ad60` |
| Nachschub | Das Munitionsdepot füllt den Minenleger wie jede Waffe: Bedarf = NumHarnessClips (Satz 169, 10) minus die Magazine in der Liste der Einheit, das geladene zählt dort nicht; Preis je Magazin ContextSensitiveValue von Satz 3 (200) aus dem Vorrat des Depots | `unit_refill_in_range_46d0d0`, Nachricht `0x261`, `entry_count_by_id_42be30`, `entry_consume_dispatch_113_42e050` |
| Zahl im HUD | Antwort auf `0x247`, +0x1c: Minen im geladenen Magazin plus Magazine mal 10; angezeigt wird das Maximum über alle gewählten Pioniere | `entry_state_collect_42dc10`, `entry_sum_42e440`, `command_buttons_update_4a98f0` (+0x2e30) |
| Ort der Zahl | am Knopf "Lay mines", gelb (`0xffffff00`), Schrift 1, rechtsbündig bei rechter Kante - 1 und unterer Kante - 8; ohne Minen ist der Knopf gesperrt und die Zahl weg | `0x4a90f0` (Knopf +0x2e28, Bit 0x1000), `panel_slot_buttons_update_4ab6f0` Fall 6 |
| Bild und Ton | `grenade.pow`, alle 2 s ein Bild `AirExplosionRed`, Explosion `airexplode` (16 Bilder, 4 m); Töne 0x2c1 (Wurf), 0x2c2 (Landung), 0x2b6 bis 0x2b8 | `projectile_mine_message_455b60` |

**Der Pionier hat wirklich keine Waffe.** Der Katalog gibt ihm keine (-1), sein Handler legt beim Anlegen nur den Minenleger (Typ 169) und das Reparaturgerät (200) an. Beide stehen in `id_in_set_42e3b0` und werden nie von selbst gewählt (`dispatch_248_entries_42b3f0`). Der Befund aus der Prüfung stimmt also und ist kein Fehler der Engine. Der Gegenstand 208 in seinem Katalogsatz ist der Combat Booster und hat mit den Minen nichts zu tun.

**Vermutet oder abweichend:**

- Der Pionier dreht sich sofort zum Punkt; das Original dreht schrittweise und wirft innerhalb von 10 Grad. Unter 1 m Abstand geht er dort erst zurück, hier wirft er in Blickrichtung.
- Eine Leiche des Pioniers gilt noch als vorhanden, der Schaden bleibt also (**vermutet**).
- Explosion und Blinken laufen im Original ein Bild je Frame, hier eines je Tick (30 Hz). Die 4 m sind als Kantenlänge gelesen (**vermutet**).
- Andere Geschosse, die durch den Kontaktkreis fliegen, lösen hier nicht aus.
- Aussehen ohne Vergleichsbild: In fünf in Stichproben (alle 3 bis 21 s) durchgesehenen Aufnahmen des Originals (C1M4 bis C2M2) ist keine gelegte Mine zu erkennen. Das Lösungsbuch bestätigt nur den Ablauf (C1M6: vor dem Außenposten legen, zünden, wenn die Krieger nah sind).
- Nachgefüllt wird höchstens bis 100. Weil das geladene Magazin im Original nicht als gehalten zählt, kann es dort mit bis zu 110 Minen vom Depot gehen (**vermutet**, nicht im Spiel geprüft).
- Die Zahl ist ohne Vergleichsbild aus dem Code gebaut.

## Sniper scope (RST-5681)

**Proven** (Nvidia build, read in Ghidra):

- **Offer:** only types 124 and 125 have bit 8 (`slot_flags_collect_4acf70`), key N.
- **Open:** `command_buttons_update_4a98f0` (L_4aa507) selects only this unit (`0x11f`), sends it `0x275(1, 0)` and hides HUD (`0x714`), tactical maps and cursor, input state 0xf. It is no click on a target. `terran_mist_message_416810` takes weapon 192 into the hand (without it nothing opens), drops the orders, keeps the soldier standing (order 0x12) and blocks other weapons (flag 0x8000). Closing gives the old weapon back, death closes too.
- **Input** (`state_input_messages_47dfe0`): raw motion `0x252`, wheel `0x254` with 0x14, keypad + and - held `0x254` with 0, left click shoots (`0x275(0, 1)`), right click (`reset_state_9_47df50`) and "cancel" leave.
- **Aim** (`0x418d20`): counts / (500 * zoom) in radians (`0x55c3c4`), pitch within 60 degrees, yaw within 60 degrees of the body, the rest turns the body.
- **Zoom** (`sniper_message_469b30`): 1.0 at the opening, runs up by 2.5 per second to 2.25 (`0x55c6e8`), then 1.0 to 3.8, a wheel notch 0.2, the keypad 0.1 per frame. Vertical field of view 40 - 10 * zoom degrees (`view_fov_set_46b860`).
- **Shot** (`trace_hit_effect_46a3d0`): at most every 1 / SPD (2 s) while the clip has rounds (12, ammo type 210), straight line of 500 m from the point "g" of the rifle, no chance to miss. An own unit in the line: nothing happens, no sound and no round spent. Row 192 takes 40 HP and ARM, times the factor of `st_weaponmods.txt` (20 against the brain bug, so one hit kills), times 3 (`0x55c340`) if the name of the part that was hit contains "head" (`0x563124`). Sounds 0x2db and 0x2dc by chance, 0x2dd and 0x2de if the shooter is cloaked.
- **Tracking** (`obj_track_update_46a700`): the crosshair is red (0xffff0000), over an enemy green (0xff00ff00). After 0.5 s on the same one a box closes in from the edge of the screen (0.64 s), then he glows (200, 255, 200) for 0.5 s.
- **Picture** (`panel_draw_46a9c0`): `sight.ppm`, `sniper_frame.ppm` in four mirrored quarters, two pulsing bars with nine ticks each, five lines of numbers, one cartridge per round. The compass stays. Ticks and box lie behind the black frame (seen in a video of C2M7).
- The rifle has no case for `0x23b` and `0x23f`: it never fires by itself. The stand-in shot of the engine is gone.

**Engine:** `game/sniper.h` (scope, phase C after the weapons), `game/sniper_rifle.h` (line of the shot, rounds), `ui/ingame/scope_view.h` (picture), `EngineMissionScene::set_eye_view` (camera), `MissionSystems::make_sniper`. Debug commands: `order snipe`, `look DX,DY|unit:ID|X,Y,Z [TICKS]` (motion of the mouse), `scope` (read only). Route: `snipe`, then `look ...`, `click` shoots, `click ... right` leaves.

**Assumed or different:**

- Eye and muzzle are fixed to the firing pose (`H1_fire1` of `tmistmamanims.pdo`, point "p", with the points "H1" and "g" of `h1_wsniper1m.pdo`). The original takes them from the running animation.
- The own soldier is not drawn in the view (assumption: the camera sits in his head).
- Tracer and impact are those of the other weapons, effect 0x1b of the original is not read.
- The gradient of a bar is two halves, the keypad zooms per logic tick.

## Cloak (RST-5682)

**Proven** (Nvidia build, read in Ghidra):

- **Offer:** only types 124 and 125 have bit 10 (`slot_flags_collect_4acf70`), key J. It is no click on a target, every selected MISt switches on his own.
- **Switch:** `terran_mist_message_416810`, case `0x25d(a, b)`: b set toggles, else a is on or off.
- **Energy** (+0x27c): 30 s (`0x55c3bc`), runs down while cloaked, at 0 the cloak ends by itself. It comes back three times as fast (`0x55c340`). There is no minimum for switching on.
- **Effect on the bugs:** the sight factor (+0x68, the answer to `0x250`) becomes 0. `within_range_43d730` compares the distance with RANGE times this factor, in the search (`candidate_valid_43e5d0`) and in the check of a running target (`dc_target_validate_43d6b0`). So no bug takes the cloaked soldier as a target, at no distance, and one that attacks him lets go. Damage over an area still hits him.
- **What does not end it:** shooting, damage and walking. The senders of `0x25d` are only his own timer, the key and the transport stones: `tele_reset_list_474fe0` cloaks the MISt soldiers on the platform at the click, `tele_reset_gate_475130` ends it for all after the ride.
- **Behaviour** (`0x21e`): a change writes the factor again (0.5 for stealth, else 1) without a look at the cloak. The bugs then see a soldier who still looks cloaked. The engine keeps this.
- **Look:** opacity runs with 1 per second to 0.17 and back to 1 (`ramp_timer_update_42a420`), the weapon follows (`flag_2000000_copy_128_42a520`). Death sets it to 1 at once (`field1b8_one_42a400`).
- **Sounds:** 0x194 on, 0x195 off. The sniper shot of a cloaked soldier has 0x2dd or 0x2de (`trace_hit_effect_46a3d0`).

**Engine:** `game/cloak.h` (energy, switch, opacity), `Unit::cloaked` (state), `Unit::unseen` (factor 0; `WeaponSystem::sight_factor` gives 0, 0.5 in stealth or 1 to the bug AI and the weapons), `Unit::opacity` (picture), `Teleporter::set_cloak_hook`. Debug commands: `order cloak`, `cloaks` (read only). Route: `cloak`.

**Assumed or different:**

- A cloaked soldier who hits a bug is not chased for it (assumption, the answer to `0x335` is not followed to the end).
- At the start of the cloak the original also removes the effect node +0x2f8, probably the ground shadow (assumption). The engine draws no ground shadows.
- Look without a picture to compare: in one playthrough on video, sampled every 4 s from C2M6 to the start of C3M4, no sample shows a selected MISt. Opacity and timing are the values read above.

## Shield dome (RST-6012)

**Proven** (Nvidia build, read in Ghidra):

- **Offer:** types 92 to 95 (command suit) have bit 11, types 126, 127 and 132 (psychic, Colonel Cheng) bit 4 (`slot_flags_collect_4acf70`), key Q. One press sends `0x242(1, 1)` and `0x25b(1, 1)` to the selection: the suit turns over on `0x242`, the psychic on `0x25b`.
- **On** (`hit_message_1c14_408110`): dome object `PE_DOME` (class 0xe2, `dome_message_46e050`) at the bearer, sound 0x196 (suit) or 0x19d (psychic), loop 0x198, a net object with radius 6.5 in the path net (it pushes movers away).
- **Protection:** everybody of the own side within 5.5 m (3D, `0x55c348`) at that moment gets `0x242(3)`: flag 0x10 and a counter, his order ends. Message `0x21a` answers with the flag, `fn_4a5280` then does no damage. Move orders, attack orders and changes of behaviour are ignored (the berserk walk towards a target too, `cmd_target_step_4241d0`). He keeps shooting.
- **Off** (`hit_message_1c15_408350`): sound 0x197, `0x242(4)`, the net object goes. Also at the death of the bearer.
- **Energy:** both pay, the shield ends at 0 and there is no minimum for switching on. Command suit (`+0x1a8`, `suit_shield_energy_410c00`, full at the start): types 92 and 93 hold 40 s and are full again after 20 s, types 94 and 95 hold 20 s and are full after 10 s. Psychic (`fade_field8c_41b710`): 30 s, full after 5 s. A written walkthrough agrees that the suit shield has a time limit and that the suit keeps firing under it.
- **Look:** sphere of `Export/Pows/commandsheild.pdo` or `psykersheild.pdo` (radius 0.01) times 600, so 6 m, both sides, at the bearer's feet. 40 of the 120 triangles stand at once, the other 80 follow two per frame and go in reverse order. The suit's texture scrolls (u 1 per second, v -0.1), the psychic's opacity pulses between 255 and 48 of 255 at 120 per second.
- **C3M3:** at SS1 the script sends Cheng `0x25b` off. At creation it sends him `0x1c14`, which no handler of the unit takes, so his shield is not up at that point.

**Engine:** `game/shield.h` (domes, members, energy), `game/shield_draw.h` (picture), `Unit::shields` (counter; read by `ProjectileSystem::apply_damage`, `apply_command` and `move_detail::movable`). Debug commands: `order shield`, `shields` (read only). Route: `shield`.

**Assumed or different:**

- The dome releases exactly the units it protected; the original takes whoever stands within 5.5 m when it goes.
- A protected unit that dies, boards or is taken over by a script is released at once, so no mission can get stuck on it.
- The dome builds up per logic tick (30 Hz), the original per frame.
- The sparks of `laserhits02.ppm` at each new triangle are not drawn.
- The HUD shows no bar for the store (the original has one value per suit for it).
- Not compared with footage (no video of a raised dome found).

## Psychic powers (RST-6013)

Read in the Nvidia build, handler `terran_psychic_message_418ed0` (class 0xcd, types 126, 127, 132). Keys: Ctrl+E sense bug, K control mind, J psychic shadow, Q shield dome (above). Engine: `engine/game/psychic.{h,cpp}`, picture `psychic_draw.cpp`, tests `engine/tests/game/test_psychic.cpp`.

**Energy** (`0x41b710`): one store per psychic, at most the PSI value (+0x264, attribute column PSI, 50 for a psychic). The dome and the shadow drain max/30 per second each (`0x55c3d4`), recharge is 0.2 * max per second (`0x55c3d0`) only while both are off.

| Power | Message | Original |
|---|---|---|
| Sense bug | `0x25a` | sound 0x199; every chameleon bug (15) and bug hole (34) of the other side within 200 m (`0x55c3cc`) gets `0x22c` for (energy - PSI of its type) seconds; nothing is paid (`0x41b4e0`). A bug hole shows world icon 7 (`sprites/effects/world_bugs.ppm`, table `0x56b198`, `0x439d20`); a chameleon loses its camouflage (`0x431da0`, `0x43d7e0`) |
| Control mind | `0x259` | click on a unit within 150 m (`0x55c3c8`), not types 13, 14, 25, 135 to 138, energy above the PSI value of the target type. A bug gets `0x231`: it fights for the psychic's side for (energy - PSI) seconds, a further control adds its seconds; the psychic pays the PSI value and gets 25 experience, sound 0x19c. A soldier gets `0x277(-1)`, which only ends the control of a brain bug |
| Psychic shadow | `0x25c` | turns flag 0x800 over, sound 0x19a; every tick the own side within 10 m (`0x55c318`) gets `0x41a`: sight factor 0.01, opacity 0.4, both back when the last source is gone (`0x41b650`, `0x42a200`, `0x42a290`) |

Differences of the engine: the controlled bug keeps its side and carries `Unit::controlled` (scripts must not count it as a soldier); control mind on a soldier only frees him from a brain bug ([`bug-flight.md`](bug-flight.md)); chameleon camouflage is not built, so sense bug shows only bug holes; flare size and time, the glow of a controlled bug and the size of the icon are estimated; a change of behaviour does not end the shadow's sight factor.

Autopilot: `order sense`, `order control ZIEL`, `order shadow`. Route: `sense`, `control <target>`, `shadow`. Debug: `psychic`.

## Medevac and the time limit of the fallen (RST-3857)

**Proven** (Nvidia build, read in Ghidra):

- **Limit:** `status_code_by_key_496be0` gives a fallen soldier of the platoon 30 s (`0x41f00000`) when it first sees him, `unit_icons_message_4966e0` (class 0xd6) counts down. It ends at once when nobody can come: `slot_has_type_78_79_496f30` wants a living medic (type 120 or 121) on the places 54 to 56 and a boat in store. Afterwards the soldier is lost (slot flag 0x20).
- **Marks over the body** (`object_overlay_draw_495ea0`, boxes of `unit_icons` in `hud/uniticon.b2d`): `Death` with the number of seconds divided by 3 while the limit runs, `Dogtag` when he is lost, `Medevac` when the boat is called. Point 4 m above the body, icon 11 to the left and 25 up, number centred 35 up, blue.
- **Call:** Ctrl+H and a click on a fallen soldier (`command_buttons_update_4a98f0`, case 7). The click decides: slot flag 8, the award "wounded" (+0xb4) from 0 to 2, 100 experience for the medic, voice 0x3c of group 6. Without a boat in store the press only answers with voice 0x3d.
- **Store:** level table +0x98: 3 boats, 0 in C1M1A to D, C1M7, C3M1, C3M7 and ENDGAME.
- **Boat** (`retrieval_boat_manager_message_493700`): 15 s after the call `Export/SSE/Med_Evac.SSE` starts at the body. The class MedevacBoat (`0x517430`) takes the body in with "PickUp" and hides it with "DoorClose" (message 0x920).
- **After the mission:** `slots88_revalidate_4b1560` drops a dead soldier without flag 8, one with it stays in the platoon.
- **Place of a sequence:** `obj_inner_set_1c_51cb70` stores a point that `ss_sequence_update_51be70` adds to every key position. The engine now reads it from `SequenceStart::pos`. Before that the boat, and also the capture ship of `Specimen_Capture.SSE`, flew at the origin of the map.

**Engine:** `game/medevac.h` (limit, store, boat), `ui/ingame/fallen_view.h` (marks), `MissionCredit::evacuated` up to `CampaignResult::evacuated`. Debug commands: `medevac` (read only), `order medevac unit:ID`. Route: `medevac`.

**Assumed or different:**

- The voice group (level table +0x18) is 6 in all entries; assumption: nothing changes it at runtime.
- The body disappears when the door closes, it does not hang on the boat before that.
- The other marks of `uniticon.b2d` (rank, armour or health, ammunition, energy over the living) are not built. The rule of the original: [oberflaeche/verhalten.md](oberflaeche/verhalten.md), section 3.9, "Marken über lebenden Einheiten".
- No footage of a medevac was found to compare with; places, times and colours are the values read above.

The HUD shows the boats left in yellow on the medevac button, placed like the mine count (`0x4a90f0`: button +0x2e20, panel bit 0x400, value `dispatch_f15_493a60`, message 0xf15). Without a boat `panel_slot_buttons_update_4ab6f0` case 7 sets no bit, so no number is drawn.

## Rhino charge (RST-3858)

**Proven** (Nvidia build, read in Ghidra and `units/st_db_attr.txt`):

- **Weapons:** the rhino (type 22) carries its claw (146) and `WEAPON_BUG_RHINOCHARGE` (150, class 0xa7).
- **Start:** `rhino_rule_lists_init_44a1b0` gives the rule "has a target" (condition 8) command 9, `target_state_step_4361e0`, priority 8.
- **Charge** (state 2): only toward a target farther than 30 m (900, `0x55c438`). The rhino runs at 4 times its speed (`0x55c3b0`) and twice its force, sets `+0x48` and `+0x50` of the mover to 0 (meaning not read) and sends `0x21b` with 2 every tick, which `0x44a700` passes to the second weapon as `0x23b`. It ends within both sizes + 10 m (`0x55c3ec`), or when the distance grows again while it is still closer than that plus 8 m (`0x55c380`).
- **Strike** (`weapon_rhinocharge_message_45b580`): every target in the corridor ahead (`point_visible_45b250`: not behind, less than the rhino's SIZE of 4 m to either side, at most RANGE 8 m) takes row 150 once (ARM 10, HP 50) and not again for 3 s (`0x55c340`).

**Engine:** `game/rhino_charge.{h,cpp}`, `Unit::charging` set by `ai/bug_ai` in its state Approach, speed and force in `mission/move`.

**Different:** every hostile unit in the corridor counts, not only the rhino's own target list; `+0x48` and `+0x50` are left as they are.

**Weapons of the type catalog that no unit carries** (no row of `st_db_attr.txt` links them): 194 `CLASS1DOUBLE`, 197 `MICROROCKETS` (special command, built: [`micro-rockets.md`](micro-rockets.md)), 198 and 199 Twin50 and Twin80 (map objects, built: see above). 200 `ENGSHOCK` is the repair tool. 149, the royal warrior's pounce (see below), and 181, brain control, have class 0 (no handler).

## Royal warrior pounce (RST-6003)

**Proven** (Nvidia build, read in Ghidra and `units/st_db_attr.txt`):

- **Who:** only the royal warrior (type 23, anim class 0x95; in C3M4 to C3M7). `royalwarrior_rule_lists_init_44b1d0` gives the rule "has a target" (condition 8) command 12, `pursue_4369f0`. The other warriors use command 6 (approach), the rhino command 9. `leap_forward_436080` is the rhino's short lunge at the end of a charge, not this leap.
- **When:** the target stays up to RANGE (60 m). Farther than 20 m (400 = `0x55c3b8`, 3D) and no other bug after it, it pounces; else it walks up and claws. The target counts the bugs that have it (+0x20c: messages `0x22a` up, `0x22b` down, `0x229` asks, `unit_message_427ad0`).
- **Wind-up:** stands, faces the target, plays `pounceleap`; the event of its frame 57 (1.9 s) starts the flight (`royalwarrior_message_44b840`).
- **Flight** (`ballistic_launch_434680`): facing direction, 0.15 rad up, speed `sqrt(d² g / (2 cos a (tan a d - dz)))` with g = 9.8, 0 if the target lies too high; then `pounceloop` until the ground (`velocity_step_43d890`).
- **Landing:** `pounceland`, and `neighbor_contacts_44c5c0` hits every enemy within twice the bug's SIZE (3.5 m) with row 149 (ARM 30, HP 30), its second weapon.

**Engine:** `ai/bug_pounce.cpp` (wind-up, flight, landing; the unit is `airborne` meanwhile, so it neither claws nor flinches), `game/pounce.{h,cpp}` (speed, damage), `UnitAnim::Leap`, `LeapLoop`, `LeapLand`.

**Assumed or different:**

- Horizontal speed in flight is `v cos a`: the original leaves it to a physics node that was not read.
- A target too high for the angle makes the bug hop on the spot, again and again. That follows from the formula above.
- The counter is replaced by a look at the targets of the other bugs.
- Not compared with footage: no leap was found in two longplays sampled every 5 s.

**Seen in the engine** (C3M7, staged with `teleport`): 1.9 s wind-up, landing 0.4 m beside a lieutenant 40 m away, health 139 to 109.

## Twin50 and Twin80 gun turrets (RST-6001)

The guns are units of types 198 and 199 (class 0xf0, `twin50_message_4759f0`) placed by the maps; the engine part is `engine/game/turrets.cpp`.

**Proven** (Nvidia build, read in Ghidra, `units/st_db_attr.txt` and the models):

- **Who:** the Twin50 stands in C1M5, C1M6, C2M5, C2M6, C2M7, C3M3, C3M4 and C3M6, the Twin80 only in C2M1 (six, locked until the script frees each with `c2m1_turret`). Only Mobile Infantry (122, 123, 135, 136) mans them, one soldier per gun.
- **Manning:** a click on a free gun sends `0x27d`; the soldier takes order 0x13, the gun is taken at once (`0x1c15`), his weapon is put away (`0x423ca0`, flag 8 of the weapon answer) and his HUD slot shows `MISC_TURRET` (`MiscIcons` 6, `panel_draw_slot_icons_4abe30`). Any other order releases the gun (`0x416590`). In C2M7 the zombies man the nearest free guns closer than 20 m (`find_nearest_416410`).
- **Gunner:** at the gun the soldier is in state `TURRETFIRE`: `turrethold`, `shuffleL`/`shuffleR` while he steps round (`0x421a47`, `0x421d54`).
- **Twin50:** the soldier aims for it (`unit_aim_nearest_42ad40`): the nearest enemy he sees, within 40° of the gun's rest heading, turning 1 rad/s, pitch 0.5 rad/s, fires inside 1° once per 1/SPD, sound 0x2df to 0x2e2 on every other shot.
- **Twin80:** aims on its own (`aim_track_target_477f50`): range 80, 120° to each side, 60° up and down, 0.5 rad/s, window 2°, two muzzles, sound 0x2c3 or 0x2c4. The operator is hidden inside; an empty gun turns back to rest.
- **Credit:** a kill gives the operator a tenth of the experience (`0x55c33c`).

**Checked against video** (original, mission "Restore Hope", C1M5): the soldier stands behind the gun with both hands on it, without his rifle, and his slot shows the turret symbol.

**Assumptions / deviations:** the turret takes no damage and is not selectable; the engine has no hand cursor over usable units, so a free gun looks like any other object under the mouse.
