# Eigene STTA-Engine (Branch `engine`, #3251): Abspann, C2M1, Ausrüstung, Gutschrift, Heilen, C3M4

Teil von [docs/engine.md](../engine.md).

## ENDGAME und Abspann (#3251, #3547)

Aufgabe 10 aus `docs/autopilot.md` Abschnitt 8. Stand: Skript, Anzeige, Tests und Route sind da; der Lauf mit echtem Ton und echtem Bild ist offen (siehe unten).

**Befund (belegt, Nvidia-Stand, Basis `0x400000`)**

- Klasse `0x1d` (ENDGAME, Leveltabelle `+0x00` = 29) ist registriert: `tables_register_all_51aa30` (`0x51aa30`) ruft `table_entry_init_id1d_4ecbf0` (`0x4ecbf0`, Handler `0x4ecc50`, Daten 0x48 Byte). `fn_4edb00` sucht die Klasse des Levels in derselben 500er-Tabelle (`table_500_find_by_key_5382c0` `0x5382c0`) und findet sie. Die Annahme "nicht registriert, kein Skript" (`architektur.md` 16, Zeile Skriptklassen, und `mission/scripts/scripts.h`) war falsch und ist berichtigt.
- Der Abspann ist **kein Film**. Die Exe enthält genau drei Pfade mit ".avi" (`0x58cf10`, `0x58cf2c`, `0x58cf44`, die Intro-Filme der Videotabelle `0x58cf04`), `fmv/` der Installation hat nur diese drei. Kein Indeo-Dekoder nötig; die Annahme "Abspann ist ein Film" in `autopilot.md` ist berichtigt.
- Der Handler `0x4ecc50` (nachgebaut in `src/re/game/text_w24_8.cpp`) ist die ganze Endsequenz: Create lädt `Export/Pows/TacfighterEndSeq.pow`, `Tacfighter.pow`, `CaptureBoat.pow`, `DropshipEndSeq.pow`, `Dropship.pow`, `DS10.pow`, startet `Export/SSE/theend/endseq.SSE` (`0x584b54`, 398400 Einheiten bei 4800 je Sekunde = 83 s; Dropship01, SmallDropship01 bis 11, SmallTacFighter01 bis 04, ResearchVessel, Ds10, Tacfighter01 bis 05, Befehle `DropShipEndGameCreate`, `ETacFCreate*`, `ETacFFade`), fünf Effekte `0x2e2` an `0x57ca80` und gibt die Eingabe frei. Die Musik ist die Stufenmusik (Leveltabelle `+0x70` = 9, `Sound/Music/endgame.wav`).
- Nach der Sequenz (`0xc13`): Blende auf Schwarz in 3 s, dann Blende ein in 3 s und die Namensliste (`name_list_draw_4ed240` `0x4ed240`, Schrift 3) über einer Kreisfahrt der Kamera (`orbit_camera_update_4ed6e0` `0x4ed6e0`, Mitte `(698, 547, 1,7)`, Höhe 76, Halbmesser 76 bis 170, `0.05` rad/s). Die Liste hat 80 Gruppen zu je 97 Wörtern ab `0x57cc38` (Überschrift = Locale-Zeile 921 bis 1000, danach Nummern der 95 Namen in `g_names_57cabc` `0x57cabc`), 141 Namenszeilen. Sie scrollt mit 32 Pixeln je Sekunde, Zeilenabstand 32, Überschrift +16, Gruppenabstand +102,4; ab der Überschrift 954 wächst die Geschwindigkeit je Sekunde um 1 bis auf 3. Bei 480 Pixeln Höhe sind das rund 334 s. Danach Blende aus (1 s), Blende ein (1 s) mit dem Schlusstext (Locale-Zeile 1001, Deckkraft in 1 s auf 1), 5 s Halten, Blende aus (1 s) und `0x924` mit 1 (Sieg). Der ganze Lauf nach der Sequenz dauert rund 350 s.
- Esc (`0x934`, `input/bindings.cpp` Aktion `SkipSequence`) zählt nur in der Liste und im Schlusstext (Handler: Phase 4 und 5): Blende aus in 1 s, Liste und Text aus, `0x924` mit 1. Während der Sequenz hat Esc keine Wirkung.
- Davor und danach: Die Übersicht der Kampagne zeigt für ENDGAME die Abschnitte "Story" und "Time" von `missions/endgame/missiontext.eng` (der Text "THE END", `ui/frontend/campaign.cpp`) und startet den Einsatz ohne Besprechung (`entry_22_message_52abf0` bei `0x52b1c2` vergleicht den Namen mit `0x58caa8`, `ui/frontend/front_end.cpp`). Nach dem Sieg geht die Wurzel im Eintrag 0x18 (letzter der Leveltabelle) ins Hauptmenü (`game/flow.cpp`, `kLastCampaignLevel`). Der Weg C3M7, Nachbesprechung, Übersicht, ENDGAME, Hauptmenü war damit schon vollständig; es fehlte nur das Skript.

**Entscheidung (Abspann ohne Dekoder):** Der Abspann wird nachgebaut, nicht ersetzt: Endsequenz über den vorhandenen Sequenzabspieler (Kamera geführt), Liste und Schlusstext vom HUD gezeichnet (`ui/ingame/end_view.*`), Blenden im Skript (`game/fade.h`). "Abspann erreicht" heißt hier: die Endsequenz läuft, die Liste läuft durch, der Schlusstext steht, der Einsatz endet mit Sieg und das Hauptmenü erscheint.

**Umsetzung**

- `mission/scripts/endgame.h/.cpp`, `endgame_table.cpp`: Phasen 0, 4, 5, 6 und Schalter wie im Handler; `EndgameScroll` (Lage der Liste), `endgame_credit_rows` (sichtbare Zeilen wie `0x4ed240`), `endgame_credits_seconds` (Dauer für Läufe und Tests). Registriert als Klasse 29 (`mission/script_registry.*`).
- `mission::EndView` in `MissionStatus` (Blende, Liste, Schlusstext); das HUD zeichnet sie und hält sich sonst zurück (`ui/ingame/hud.cpp`, `end_view.cpp`). Neu am Schnittstellenrand: `ScriptHost::camera_hold` (Pose halten ohne Sperre der Eingabe und ohne Kinobalken, damit Esc frei bleibt), ScriptSignal `kSignalSkip` (Esc, vom HUD aus der Aktion `SkipSequence`), `sequence_class_table`: `DropShipEndGameCreate` legt `DropshipEndSeq.pow` an, `ETacFFade` meldet `0x1616`.
- **Abweichungen:** (1) Die Namen der Mitwirkenden stehen nur in der Exe und nicht im Repo (13.1, öffentliches Repo); die Liste zeigt die Überschriften, die Namenszeilen bleiben leer, Timing und Dauer wie im Original. (2) Nicht umgesetzt: die fünf Effekte `0x2e2` (Partikel), der Ton `0x87` an der Mitte (Eintrag 135 der Effekttabelle ist ein C1M3-Ton, die Tabelle dieses Rufs ist nicht geklärt), `ships_set_flag4` (`0x4ed6b0`) und das Verbergen der Einheiten (`0x4ed860`). Das Strike-Team steht (`UnitScripted`). (3) `ETacFFade` (Befehl 4 des Jägers, in `endseq.SSE` bei 23,5 s, 1,3 s vor dem Schnitt der Kamera bei 24,8 s) schickt `0x1616` an das HUD (`0x5b7ef0`, Zustand `0x47f8`); die Engine blendet kurz nach Schwarz und wieder auf (1,2 s und 1,0 s, vermutet, die Dauern des HUD sind nicht gelesen). (4) Zeiten mit der Tickdauer statt `frame_seconds_avg`.
- Offen: Namenszeilen (bräuchten eine Quelle außerhalb des Repos), Effekte und Ton des Abspanns, die Deutung von `0x1616`, Bild und Ton im echten Lauf prüfen.

**Prüfung:** `tests/mission/test_endgame.cpp` (Ablauf aller Phasen, Esc, Dauer, Tabelle gegen die Exe, `endseq.SSE` 83 s), `test_controller.cpp` (Registrierung), der Weg im Kampagnenablauf über `test_flow.cpp` und `test_frontend_flow.cpp`. Route: `tests/playthrough/22_ende.route` (als `gap`, bis C3M7 gespielt wird).

## C2M1: Tore bedienen, Schneehügel zählen (#3251)

Belegt (Disassembly, Aufrufer geprüft) und vermutet getrennt.

### Tore

- Belegt: Die Torklasse 0xc1 (`fn_46f6c0`) antwortet auf 0x24f mit 9 für die Tortypen 3, 5 und 6 (BaseDoor und die Tore von C2M3, nicht bedienbar), sonst mit 4 (bedienbar) oder 1. 0x241 setzt "bedienbar". 0x22f kehrt um: geschlossen öffnet es (0x23b), offen sendet es 0x922 und schließt (0x23c). Der Klick läuft über `rect_click_apply_47f4d0` (Modus 5 sendet 0x22d, Modus 3 oder 4 sendet 0x22f an das Ziel, ohne Auswahl); `hover_target_update_47dce0` fragt das Ziel mit 0x24f.
- Neu in der Engine: Flag `UnitUsable` (0x400), `CommandKind::Use` (geht ans Ziel, nicht an die Auswahl, nur bei lebendem bedienbarem Ziel), Ereignis `UnitUsed` (unit = Ziel, other = erste gewählte Einheit), Linksklick in `MissionGestures::left_click` und `order use ZIEL` im Autopiloten (gleicher Weg wie der Klick).
- C2M1 (`c2m1.cpp`): `UnitUsed` auf DoorPoint1 bis 3 und das Signal `c2m1_door_use` rufen `use_door`. Tore sind erst nach dem Schmelzen des zugehörigen Hügels bedienbar (`mound_destroyed` setzt `UnitUsable`, wie 0x241). Öffnen und Schließen setzen die Torfigur (Animation Special oder Idle) und über `block_node` die Kanten der Wegknoten Door1 bis Door3 (Öffnen gibt sie nach der Laufzeit des Tores frei, Schließen sperrt sofort, 0x921 und 0x922). Ein zerstörtes Tor verliert `UnitUsable` und wird versteckt (0x23e).
- Vermutet: die Torlaufzeit von 3 s (`kC2DoorSeconds`). C2M3 hat denselben Torweg im Skript, aber keinen Spielerklick: seine Tore sind Typ 3, 5 und 6 und melden 9 (nicht bedienbar). Belegt (17.12., #3851): `c2m3_init_on_message_5040a0` gibt PowerStationDoor_1 und GenericDoor_2 per 0x23d die Kante zwischen "SS4" bzw. "SS7" und dem Nachbarknoten "D" (`door_d_dispatch_20_504610`, `_18_504680`, Namensvergleich mit "D" bei 0x560c38); beide Tore starten zu (0x23c). Die Engine sperrt diese Kanten beim Anlegen und beim Schließen sofort und gibt sie am Ende des Öffnens frei (`C2m3Script::block_door_link`, Test in `test_c2m3.cpp`). GenericDoor_1 und _3 haben keine Kante.
- Prüfung: Tests in `test_c2m1.cpp` (Klick vor und nach dem Hügel, Zerstörung, Kanten im echten Wegnetz von c2m1), `test_ingame_gestures.cpp`, `test_autopilot.cpp`.

### Schneehügel

- Befund: Die Marken des Skripts (`0x573bb8`, `0x573bc4`, `0x573bd0`) stimmen mit den Platzierungszeilen überein (z 26,7, 25,0, 27,0); der Skriptabstand ist räumlich (`vec3_distance_53c990`, Grenze 5 m). Die Engine setzte jede platzierte Einheit auf `world.ground_height`; das ist das Maximum aus Höhenfeld und Strahl gegen alle Kartenobjekte und enthält das Netz des Hügels selbst: die Einheit landete 7 bis 10 m über der Marke und wurde nie gezählt.
- Behoben in `spawn_placement` (`units.cpp`): Bauwerke mit z ungleich 0 in der Platzierungszeile behalten diese Höhe (der Editor setzt sie auf den Boden an ihrer Stelle). Test: `test_units.cpp` (Zeile mit und ohne Höhe, Bug bleibt beim Boden) und der Datentest über alle 25 Einsätze (Höhe der Zeile für Bauwerke).
- Belegt im Lauf (Saat 1): Die Hügel stehen jetzt auf z 26,74, 25,40 und 27,29.

### Abnahmelauf und nächste Ursache

- `tools/restta-scripts/c2m1-sieg.txt` gewinnt C2M1 noch nicht (Saat 1, 16960 Ticks, ohne Absturz, 12 von 13 am Leben, `c2m1_hügel: 0`). Der Befehl `order use label:DoorPoint2` erreicht das Tor (Ziel 107) und meldet "nicht bedienbar", solange kein Hügel geschmolzen ist. Gewonnen wird C2M1 von der Route `tests/playthrough/08_c2m1.route` (RST-5644).
- Überholt: Die damals hier stehende Ursache (Flamme nimmt 4 Munition je Tick) ist behoben, siehe den Abschnitt "Flammenwerfer und Sichtlinie auf Schneehügel" darunter.

### Flammenwerfer und Sichtlinie auf Schneehügel

- Belegt (Exe nvidia): Die Flamme des Leutnants (Waffen 158 und 159) hat die Waffenklasse 0xa2 (`entry_a2_message_45f7a0`), die `kClasses` nicht kannte; es galt der Ersatz FireKind::Bullet (4 Munition je Schuss, Schuss jeden Tick). Die Klasse 0xa2 hat nie eine Abklingzeit (Zeit 1,0 und Takt 0 fest, Pushes bei `0x45fbb8` und `0x45fbb6`), Mindestabstand 1,5 (`0x45fbb1`), Kegel cos 0,5 (`0x45f8b1`), und nur Ergebnis 0 der Prüfung (`attack_check_flags_42d650`) verbraucht Munition: `frame_seconds_avg * AMMO` je Sekunde und ruft `generic_flame_emit_48f550`. Ein Fehlwurf bucht nichts. Gelesen mit `ghidra/dump.py callees:0x45f7a0`.
- Belegt (Daten): Waffe 158 hat AMMO -4, HP -15, RANGE 20, SPD 0, 5 Magazine zu 100 (500 Munition); der Schneehügel (Typ 30) HP 150, ARM 0. Das Munitionsdepot (`unit_refill_in_range_46d0d0`, Klasse 0xbe) füllt wie `tick_ammo_dumps`; es war nicht die Ursache.
- Behoben: `weapon_table.cpp` Klasse 0xa2 (`FireKind::Flame`, `CooldownRule::Never`, `kFlameConeCos`), `weapons.cpp` (Verbrauch je Sekunde, Feuern nur ohne Sperrbit). Tests: `test_weapons.cpp` (Flammenwerfer ohne Takt, Munition 500 auf 496 nach 30 Ticks, 1,5 m Mindestabstand; Klassenbytes gegen die Exe) und `test_weapons_original.cpp` (echte Daten: 4 Munition und 15 Gesundheit je Sekunde, Rüstung zuerst).
- Schaden (#3858): jeder Gegner näher als 1,3 m am Strahl (Klasse `+0x68`, Tanker 3 m) nimmt je Bild Schaden, die eigene Partei nie (`grid_cell_segment_hit_4900f0` je Nachricht 0x213, `fn_4a5280`; mit Bildzeit und Faktor aus `ST_WeaponMods`). ABWEICHUNG: eine gerade Strecke von der Mündung bis zum Ziel und ein gezeichneter Strahl statt fliegender Teilchen.
- Belegt (Lauf Saat 1, `--headless --ticks 17000 --speed 0`): Nach dem ersten Fix schmilzt Hügel 17 (318 Schüsse, Munition 458, also 4 je Sekunde), Hügel 14 und 63 blieben auf 150/150, der Leutnant stand bei (298,2, 854,4) mit `ziel 14`, aber `last_check` meldete `FireNoSight` (0x8) bei 15,58 m. Ursache: Der Strahl der Welt trifft das Kartenobjekt des Hügels selbst (Instanz "IceBlock3-01", Klasse "Snow Mound") bei 9,89 m, also 5,7 m vor dem Zielpunkt, und der Rest `slack` war nur der Einheitenradius (4 m).
- Belegt (Original): `fn_4a6340` meldet "sichtbar", wenn der erste Treffer im Kugelbaum ein Objekt ist, dessen Eigner (Knoten +0xc8) das Ziel ist; `entry_eb_message_494d30` (Nachricht 1) setzt `+0xc8` der Karteninstanz des Hügels (Name aus `0x58d190`) auf die Einheit. Das eigene Kartenobjekt versperrt dem Ziel also nie.
- Behoben: `World::raycast(..., skip_instance)` übergeht eine Instanz; `own_ray_test_for` (`projectiles.cpp`) übergeht die nächste Instanz der Klasse `StructureWithoutModel::map_object` zur Lage des Ziels; `WeaponSystem::sight_blocked` nimmt sie für Ziele mit Grund `MapObject` (Hügel, Fass, Ei). Test: `test_weapons.cpp` "Sichtlinie auf den Schneehügel". Aufrufer: `sight_blocked` aus `fire()` und der Zielwahl, `World::raycast` aus `ray_test_for` und dem Kameraklick (Standardwert -1, unverändert).
- Ergebnis Lauf Saat 1: `c2m1_hügel: 3` (alle drei geschmolzen), `c2m1_zustand: 2`, `c2m1_welle: 3`, `c2m1_tore: 0 0 2 0 (bedienbar 1 1 1)`, 12 von 13 am Leben.
- Überholt: Die damals hier vermutete Ursache (Wegnetz oder Formation) ist geklärt, siehe den nächsten Abschnitt.

### Haupttor, Wandtest mit Kostenklasse, Marsch und Rückweg

- Belegt (Skriptfehler): `order move` ohne Formation behält den Abstand jedes Soldaten zum Leutnant (wie `Prog_0` im Original). Das Skript wiederholte den Befehl, solange der Schwerpunkt noch nicht stimmte; Nachzügler bekamen so ihren eigenen Platz als Ziel. Jetzt Formation 0 und Warten auf `team` mit `in_bewegung: 0`.
- Belegt (Haupttor): Die Kante SS3 (Knoten 1048) nach "D" (1564) ist in der Datei gesperrt. `SSC2M1INIT` (`0x509190`) gibt sie dem Tor per Nachricht `0x23d` mit (`0x5031b0`), `0x46f500` gibt sie am Ende des Öffnens frei, `0x46f3c0` sperrt sie beim Schließen. Behoben in `c2m1.cpp` (`block_main_link`).
- Belegt (Haupttor): Die Verbindungen durch das Tor haben Kostenklasse 4. Das Original setzt Bishop in Zustand 2 auf Klasse 4 (`0x4cc63a`) und bei der Rückkehr auf 1 (`0x4cc88d`). Behoben in `c2m1.cpp` (`cost_class`).
- Belegt (Engine): Bishop und fünf Soldaten blieben auf dem Marsch zum Tor bei (471, 1067) stehen. Ein Nachbar schob sie über eine Kante der Klasse 2 in die Region von Knoten 1435, deren Verbindungen alle Klasse 2 haben; die Neusuche mit Klasse 1 findet von dort keinen Weg und löscht den Auftrag. Im Original geht jeder Schritt durch den Wandtest `fn_49fc60` (`0x49fc60`) mit der Kostenklasse der Route (+0x38); `fn_49ed70` (`0x49ed70`) behandelt eine Kante als Wand, wenn Bits 22..25 ihres Flagworts darüber liegen. Diese Bits sind die Klasse der Verbindung: beim Laden schreibt `0x48a240` den Wert `Kante+8 << 22` ins Flagwort, zur Laufzeit `link_set_bits22_488330` (`0x488330`). Der Schub der Nachbarn wird im Original vor dem Wandtest addiert (Kopf von `move.cpp`), er läuft also mit hindurch.
- Behoben: `MovementSystem::keep_cost_class` (`move.cpp`) hält die Einheit nach Fahrt und Schub an solchen Kanten zurück (Gleiten entlang der Kante). Test: `test_move.cpp`, "eine Kante über der Kostenklasse ist Wand".
- ABWEICHUNG: Die Engine prüft nur die Kante zur direkten Nachbarregion, nicht den ganzen Wandtest mit Radius; die Wahl der Formationsplätze (`fit_slots`) kennt die Kostenklasse weiter nicht.
- Belegt (Lauf `c2m1-sieg.txt`, Saat 1, `--speed 0 --ticks 120000`): Das Team erreicht das Tor, Bishop geht in die Basis (`c2m1_zustand: 3`), beide Wellen und Countdowns laufen, Bishop kehrt zurück, `c2m1_zustand: 5`, die Rückholzone RZone ist aktiv und mit `order move 282.4,131.3` im Wegnetz erreichbar.
- Belegt (Rückweg im Gefecht, Saat 1): Das Skript kämpft jetzt (Raketen auf den Tanker, Typ 25, ab 110 m, alle ab 65 m; Gegner unter 30 m greift der Zug an; der Leutnant folgt hinten mit dem Flammenwerfer). Am Ende lebt der Leutnant (26 von 139), tot sind 91 und 92, der Zug steht bei (370, 347) an der Brücke B2 und greift den Tanker 172 an, der Leutnant ist Soldat 90 nach (507, 250) gefolgt, `ruf_frei: nein`. Mit eigener Granate auf nahe Tanker tötet sich der Leutnant selbst (Schaden Typ 80, 13,4 m).
- Belegt (Zeitgrenze): Ab Zustand 5 zählt je Brücke eine Uhr, solange ihr Tanker lebt; B1 sperrt bei 193 s (Tanker `tankers_[1]`, Start (716, 573)), B2 bei 253 s (`tankers_[0]`, Start (394, 329)), `c2m1.cpp` und `c2m1_table.cpp`. Ein Lauf mit Tankerfokus erst ab 45 m und ohne Folgen von Soldat 90 endet mit lebendem Leutnant (91 von 139) und "kein Weg von Knoten 832 (B2) nach 1735". Der kürzere Weg über das zerstörte Tor 1 und B1 kostet am Tor sieben Soldaten (Typ 26 und 17) und kommt nicht weiter.
- Vermutet (nächste Ursache): Skriptführung (ein Engine-Fehler ist nicht belegt). Einheit 172 ist der Tanker an B2, und B2 war gesperrt, weil er über 253 s lebte. Er muss also früh sterben, und der Leutnant darf keinem folgen, der vom Weg abbiegt. Die Tankerwerte (Waffe 193, Reichweite 50) sind nicht gegen das Original geprüft; Ruf und Einschiffen bleiben ungeprüft.
- Belegt (Probe 10.12., Saat 1, nicht im Skript übernommen): Schickt man ab Zustand 5 nur die Soldaten 90 und 92 bis 100 mit `order attack unit:172` los und lässt den Leutnant (89) hinten, stirbt der Tanker durch eine Rakete (Verluste 92 und 97). Auf dem anschließenden Rückweg stirbt der Leutnant an Plasma-Bugs (Typ 17, Einheit 144). Nächster Schritt: vor dem Marsch die Plasma-Bugs am Weg gezielt ausschalten.

## Pflichtausrüstung beim Einsatzstart (#3251)

Das Original ergänzt beim Einsatzstart nichts: `entry_limits_ok_529300` hat nur den Aufrufer `entry_28_message_528870` (sperrt LaunchTeam im Platoon Setup), `autoselect_squad_521ae0` nur `entry_2b_message_520b60` (Knopf AutoSelect). `game::complete_mandatory` läuft darum nur, wenn etwas fehlt (Läufe ohne Menü), und benutzt die Pflichtschritte von AutoSelect: Stückzahl wird erfüllt, Spezialisten kommen aus dem Zug, Träger werden bei Bedarf vorher aufgefüllt. Technik steht in eigenen Plätzen der Einheit (`docs/engine/tech-items.md`).

## Gutschrift für die Nachbesprechung (#3251)

Das Original führt je Einheit einen Block aus 8 Zählern (+0x158), den die Nachricht 0x235 füllt und `unit_copy_block_158_4f2640` am Einsatzende nach 0x5b7bdc kopiert. Die Engine führt Wanzenlöcher, Fänge und Erfahrung in `Unit::credit` und reicht sie mit den Abschüssen über `MissionResult` weiter.

- Abschuss (`send_235_42df10`): Erfahrung ist die Spalte "Experience Value" des Opfers, abgeschnitten. Ein Wanzenloch (Typ 0x22) zählt als Loch, nicht als Abschuss. Scharfschützengewehr gegen Brain Bug fest 250, Zwillingsgeschütze 0xc6 und 0xc7 ein Zehntel.
- Fang (`entry_d9_message_4526a0`, Nachricht 0x428, gesendet bei der Anforderung der Rückholung): ein Gefangener und 40 oder 20 Erfahrung nach `id_value_453770`, einmal je Netz.
- ABWEICHUNG: Gutschrift nur für Opfer der Partei Computer, wie die Zählung der Abschüsse.
- Nicht nachgebaut: die festen Erfahrungsbeträge über `send_235_field_cc_4f0c50` (Aufrufer 0x4c45f0: 100, 0x45ee40: 25, 0x418ed0), weitere Sender (0x450da0, 0x4a98f0) und die Übergabe des Blocks beim Ersetzen einer Einheit (0x4201d0). Auch die Umleitung eines Schützen vom Typ 0xc2 auf dessen Besitzer (0x42df10) fehlt.

## Angriffsbefehl ohne Sicht (RST-4084)

Nvidia-Stand, belegt: Steht das Ziel eines Angriffsbefehls in Reichweite, prüft `cmd_target_step_4241d0` (0x4241d0) die Waffe (Nachricht 0x23b). Meldet `attack_check_flags_42d650` (0x42d650) Bit 8 (die Sichtprobe `sight_test_4a6340` sieht als ersten Treffer nicht das Ziel), gibt der Schritt 3 zurück, und Fall 1 von `unit_command_update_424f70` (0x424f70) führt die Einheit weiter auf das Ziel zu.

Engine: `WeaponSystem::no_sight` (letzte Prüfung trug `FireNoSight`), `MissionSystems` gibt `MovementSystem` dann fast keine Angriffsreichweite, der Soldat geht weiter, bis er sieht. Vorher blieb er mit Angriffsauftrag stehen und wurde dort getötet. Folge für Skripte: ein Angriffsbefehl auf ein verdecktes Ziel führt die Einheit hin, auch den Leutnant.

Beim Anmarsch übernimmt der Beweger die Blickrichtung nicht, die die Waffen setzen (RST-5913): Das Original dreht erst in Reichweite zum Ziel (0x424f70 Fall 1, 0x4241d0). Sonst stand ein Soldat, dessen Weg vom Ziel weg begann, für immer.

## Heilen und Reparatur (#3251)

Nvidia-Stand. Belegt:

- Angebot: `slot_flags_collect_4acf70` bildet je Typ die Maske +0xdc4 (Bit = Index des Sonderbefehls). Sanitäter (Typ 120/121) `0x81` (Heal, Medevac), Combat Engineer (116/117) `0x242` (Repair, LayMines, DetonateMines).
- Befehl: Klick im Zeigermodus 9 bzw. 10 schickt `0x270` bzw. `0x271` (`rect_click_apply_47f4d0`). `entry_c8_message_413930` (Klasse 200, nur Typ 120/121) legt den Auftrag `0xe` an, `entry_d5_message_40b930` (Klasse 213) den Auftrag `0xf`, beide mit Reichweite 5.0. Ziele ohne Bedarf nimmt `list_1f0_add_if_42c9c0` nicht an; weitere Ziele hängen sich während der Behandlung an die Liste +0x1f0.
- Wirkung (`unit_command_update_424f70`): bis auf unter 5 m in der Ebene (`0x4230e0`) herangehen, zum Ziel drehen, Gesundheit +0x84 um 10 je Sekunde (`0x55c3ec`, `0x4231c0`) bzw. Panzerung +0x80 um 5 je Sekunde (`0x55c344`, `0x423120`) bis zum Höchstwert, dann das nächste Ziel. Verbraucht wird nichts. Beide Zustände (`0x13`, `0x12`) zeigen Animation 37 `medicheal` (`unit_anim_state_update_4213a0`).

Engine: `game/specialists.h` (`SpecialistSystem`, Phase C nach den Waffen) liest `SpecialCommand` mit Heal oder Repair und gibt den Auftrag an die passenden Einheiten der Auswahl (dass `send_125_49ab80` an die ganze Auswahl geht, ist **vermutet**). Das Herangehen macht `MovementSystem`, während der Behandlung schießt die Einheit nicht. HUD-Angebot je Typ in `MissionSystems`, ohne Route `order heal ZIEL` und `order repair ZIEL`. Nur eigene Soldaten und Fahrzeuge sind Ziele (**vermutet**, Zeiger `healno`).

C2M2 und C2M4: Die Reparaturen der Bohrtürme und des Generators laufen im Skript, sobald der Engineer den Knoten betritt (`0x913`, dann `0x272`; `c2m2.cpp`, `c2m4.cpp`), nicht über den Befehl Repair.

Nicht gebaut (Minen und Medevac haben eigene Abschnitte): das Heilen aller Verwundeten per Rahmen (`screen_rect_select_47fe40`), Die Booster 208/209 wirken über die Technikknöpfe (`docs/engine/tech-items.md`).

## Sonderbefehle: Angebot und Auslöser (RST-3857)

Nvidia-Stand, gelesen im Nachbau (`src/re/game/text_4a.cpp`, `text_4a_w201.cpp`, `text_47_w181.cpp`), nicht im Spiel gefahren. Belegt:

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
- The other marks of `uniticon.b2d` (rank, health, fuel over the living) are not built.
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

## C3M4: Kampf der Consorts (#3251)

Nvidia-Stand. Belegt: Die Consorts kämpfen gegeneinander, der Trupp sieht zu. Das Ziel des Kampfs heißt "Watch the Consort battle (Avoid killing Consorts)" (Zeile 861 = `0x35d`); sterben alle, ist der Einsatz verloren (`0x35f`).

- Nachricht `0x332` setzt am Bug Bit 4 in `+0x5c`; damit nimmt `candidate_valid_43e5d0` (`0x43e5d0`) jeden anderen Consort als Ziel, auch den der eigenen Partei. Engine: `Unit::targets_consorts` und `units::hostile`, gelesen von Bug-KI und Waffen.
- Wellen (`0x4df120`, `0x4dea70`, Größen `0x57820c` = 3, 3, 4, höchstens vier Kämpfer): Sie laufen zu den vier Knoten `Battle` (`0x578bac`), alle 10 s zu einem zufälligen (`0x4ded30`). Ab 2 s danach gilt das Bit nur bis 50 m um (620, 628.6, 0) (`0x4dedd0`). Stirbt ein Kämpfer, rückt die nächste Welle nach.
- Auto-Feuer: Die Zielwahl des Trupps (`target_find_nearest_423260`) hat keine Ausnahme für Consorts, daran ist nichts geändert. Die Knoten `SS3`, an denen der Kampf beginnt, liegen am Rand, rund 190 bis 390 m von der Arena. Zuschauer-Consorts in Reichweite des Trupps trifft sein Feuer (**vermutet** auch im Original).
- Offen: im Spiel nicht gelaufen. Die Werte des Siegers (dreifaches Leben, halbe Sicht, `0x4dee50`) fehlen. Die Engine gibt Bugs 15 m Sicht, Kämpfer an verschiedenen Knoten finden sich darum oft erst beim Wechsel.

## Transportsteine in C3M2 (#3853)

Das Wegnetz von C3M2 hat 49 Komponenten: Landezone, Insel 1 (TP1 bis TP3), Insel 2 (TP4 bis TP6), Insel 3 (TP7 bis TP9) und die Mitte hängen nicht zusammen (Test "C3M2 Wegnetz trennt die drei Inseln"). Den Trupp trägt die Teleporter-Klasse 0xc2: Der Klick auf einen Stein sendet 0x22d an die Plattform (einziger Sender `rect_click_apply_47f4d0` 0x47f50f, Modus 5 aus 0x24f), 0,9 s später (0x55c4a8) setzt `list_8c_process_474e70` jede Einheit auf der Plattform zum Ziel plus Verschiebung gegen die Plattformmitte, nach weiteren 0,9 s ruht die Plattform. Die Steine stehen im Wegnetz als Knoten Typ 6 (Notiz 1 bis 11) mit einer Kante zum Zielknoten und dem Kartenobjekt `ic3m5IsleStat..` in der F-Liste; die Plattform (Typ 0, Schalter 0x2000000) nennt dasselbe Objekt. Nachbau und Auslassungen: Kopf von `engine/mission/teleporter.h`.
