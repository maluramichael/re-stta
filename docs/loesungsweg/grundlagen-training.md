# Lösungsweg durch die Kampagne: Grundlagen und Training

Teil von [docs/loesungsweg.md](../loesungsweg.md).

## 1. Grundlagen

### 1.1 Zug, Ränge und Erfahrung

- **Zug.** Das Strike Team hat 18 Rangplätze und 3 Truppführerplätze (`engine/game/campaign.h:56-58`: Plätze 36 bis 56). Die Obergrenze der Teamgröße steigt mit der Kampagne: 12 Einheiten bis C2M6, 17 in C2M7 und C3M1, 18 ab C3M2; das Training C1M1A erlaubt eine Einheit (`engine/ui/frontend/frontend_table.cpp:276-300`, Tabelle der Leveltabelle der Exe). Wie viele der drei Führerplätze mit Spezialisten besetzt werden dürfen (0 in C1M2 und C1M3, 1 in C1M4 und C1M5, 2 von C1M6 bis C3M5, 3 in C3M6 und C3M7), ist aus demselben Feld gelesen, die Bedeutung des Feldes aber nur vermutet (`engine/ui/frontend/frontend_table.h`, Kommentar zu +0x94).
- **Start.** Eine neue Kampagne beginnt mit dem Leutnant auf Platz 36 (Rang 4, "3rd Lieutenant") und 18 Soldaten auf den Plätzen 0 bis 17: ein Corporal, ein Lance Corporal, sonst Privates (`engine/game/units/preset_table.cpp:106-128`). Nach jedem Einsatz kommen sechs Rekruten dazu, bis die Reserve 24 Plätze überschreitet (`engine/game/campaign.h:60-61`).
- **Ränge.** Neun Ränge: Private, Lance Corporal, Corporal, Sergeant, 3rd, 2nd und 1st Lieutenant, Major, Colonel (`locale/localedata.eng`, `line424` bis `line432`). Höchstzahl je Rang im Zug: 57, 6, 3, 3, 1, 1, 1, 0, 0 (`engine/game/units/rank_table.cpp:72`; die Ränge Major und Colonel haben keinen Platz, ob "nie" gemeint ist, ist nicht belegt).
- **Stufen.** 50 Stufen mit Erfahrungsschwellen (`engine/game/units/rank_table.cpp:18-68`). Stufe 2 bei 100, Stufe 7 bei 800, Stufe 10 bei 1800, Stufe 15 bei 3500, Stufe 20 bei 6000, Stufe 27 bei 9500, Stufe 33 bei 12500, Stufe 39 bei 15500, Stufe 45 bei 47000. Rang nach Stufe: Private bis Stufe 6, Lance Corporal 7 bis 9, Corporal 10 bis 14, Sergeant 15 bis 19, 3rd Lieutenant 20 bis 26, 2nd Lieutenant 27 bis 32, 1st Lieutenant 33 bis 38, Major 39 bis 44, Colonel ab 45.
- **Beförderung** geschieht nach dem Einsatz: der Zielrang folgt der Stufe; ist der Rang im Zug voll, wird der nächstniedrigere versucht; ein Befördeter legt seinen Anzug ab (`engine/game/campaign.cpp:156-168`). Je Stufe kommen 2 Gesundheitspunkte dazu (`:156-157`).
- **Erfahrung.** Die Exe gibt jedem überlebenden Soldaten 100 je Einsatz als Grundlage (`engine/game/campaign.h:62`, Exe 0x51fb20). Dazu kommt je Abschuss, zerstörtem Loch und Fang die Spalte "Experience Value" (`units/st_db_attr.txt`, Spalte 5, Exe 0x42df10); die Engine übergibt Abschüsse, Löcher, Fänge und diese Erfahrung an die Nachbesprechung (`docs/engine.md`).
- **Mindeststufen der Waffen** (`units/st_db_attr.txt`, Spalte "Grade Needed"): Flammenwerfer, Schrotflinte, Leichte Kanone und Nuke Launcher Stufe 10, Kettenkanone Stufe 15, Plasma-Gewehr und Plasma-Kanone Stufe 20, alle übrigen Waffen Stufe 0. Die Prüfung steht in `engine/game/units/loadout.cpp:76`. Folge: Pflicht-Flammenwerfer (C2M1) und Pflicht-Nuke (C3M2, C3M3) brauchen einen Soldaten ab Stufe 10 (Leutnant, Corporal; der Lance Corporal erst später).
- **Punkte für Aufrüstungen** (UP) gibt es nach jedem Einsatz außer C1M2 und nach C3M7 nicht mehr (`engine/game/campaign.h:164`, `engine/game/campaign.cpp:195`). Gerechnet wird aus Überlebenden, Abschussbonus und 2 je zerstörtem Loch (`engine/game/campaign.cpp:121-141`); Verluste senken die Zahl. Die 14 Aufrüstungen mit ihren Kosten stehen in `engine/game/units/loadout_table.cpp:36-49`.

### 1.2 Spezialisten und wann sie frei sind

Ein Spezialist ist frei, sobald er in der `[excluded]`-Liste der `interface.txt` des Einsatzes nicht mehr steht:

| Spezialist | frei ab | feste Ausrüstung (Typkatalog) | Pflicht in |
|---|---|---|---|
| Medic | C1M4 (ausgeschlossen in C1M2 und C1M3) | Leichtes Gewehr, zwei Combat Booster | keinem |
| Combat Engineer | C1M6 (ausgeschlossen in C1M2 bis C1M5) | keine Waffe, ein Combat Booster | C2M2, C2M4 |
| MIST | C2M7 (ausgeschlossen bis C2M6) | Sniper-Gewehr | keinem |
| Psychic | C3M4 (ausgeschlossen bis C3M3) | Leichtes Gewehr, ein Combat Booster | keinem |

Beleg: `missions/<name>/interface.txt` `[excluded]`, `[mandatory]`; Typkatalog `engine/game/units/type_catalog_table.cpp:147-158`. Spezialisten können ihre Ausrüstung nicht wählen (`engine/game/campaign.cpp:665-686`, `weapon_choices` und `tech_choices` liefern für sie nichts). Von den Spezialistenfähigkeiten wirken Heilen, Medevac, Reparieren, Minen, Snipe, Tarnung, Schild und die Psi-Kräfte (RST-6013, Tasten in Abschnitt 1.6).

Weitere Waffen und Technik werden mit dem Fortschritt frei (Quelle ebenfalls `[excluded]`): Flammenwerfer ab C2M1 (ausgeschlossen in Training und C1M2 bis C1M7), Plasma-Gewehr und -Kanone ab C3M1 (ausgeschlossen bis C2M7), Nova-Bombe ab C3M1 (ausgeschlossen bis C2M7), Nervengas ab C1M5 (ausgeschlossen in C1M2 bis C1M4). Das Fanggewehr Typ 1 ist in C1M7, C3M1 und C3M7 ausgeschlossen, Typ 0 in C2M7. Die Nuke ist ausgeschlossen im Training C1M1C und in C1M7, C2M2, C3M1 und C3M7.

### 1.3 Verhalten: V, C, X, Z

Vier Verhaltensstufen, am Zug oder an der Auswahl gesetzt (Tasten `engine/input/bindings.cpp`, Zuordnung `engine/ui/ingame/hud.cpp:243-253`; Spieltexte `locale/localedata.eng`, `line562` bis `line565`):

| Taste | Spieltext | Wirkung in der Engine (belegt) |
|---|---|---|
| V | "Code Indigo [Stealth]" | feuert im Marsch nur bis 7,5 m; die Sicht der Gegner auf die Einheit ist halbiert (Faktor 0,5) |
| C | "Code Blue [Cautious]" | feuert auf jeden erfassten Gegner, greift Chariots und Arbeiter-Bugs nicht von selbst an |
| X | "Code Red [Aggressive]" | feuert im Marsch bis 12 m, greift alle Gegner an |
| Z | "Code Scarlet [Berserk]" | feuert auf jeden erfassten Gegner, bleibt an seinem Ziel; Träger von Sonderwaffen wechseln auf eine gewöhnliche Waffe |

Belege: `engine/game/weapon_table.h:67-77`, `engine/game/weapons.h:9-16`, `:37-44`. Raketenwerfer, Granatwerfer und Fanggewehr sind Sonderwaffen: sie feuern nur auf den Befehl "Angriff", einen Schuss je Befehl (`engine/game/weapons.h:39-43`). Ein Soldat im Marsch bleibt stehen, sobald er getroffen wurde (Normal und Tarnung) bzw. sobald ein Ziel unter 12 m ist (Aggressiv).

### 1.4 Formationen

Acht Formationen auf F1 bis F8 (`engine/ui/ingame/hud_table.cpp:58-67`, Daten `formations.txt`): Arrow Head, Single File, Extended Line, Spear Head, Twin File, Circle, Semi-Circle, Scatter (Spieltexte `locale/localedata.eng`, `line566` bis `line573`). Der Marsch eines Teams folgt der gewählten Vorlage; der Autopilot zählt von null (`order formation 5` ist F6, der Kreis).

### 1.5 Rüstung und Technik

**Anzüge.** Es gibt drei Familien zu je drei Klassen (`units/st_db_attr.txt`, Typen 92 bis 109; Namen `locale/localedata.eng`, `line93` bis `line110`). Panzerung (ARM), Treffsicherheit (ACC), Sicht-Zuschlag (RANGE), Tempo (SPD), Stärke (STR):

| Familie | 1. Klasse | 2. Klasse | 3. Klasse |
|---|---|---|---|
| Command | ARM 300, ACC 10, RANGE 15, SPD -8, STR 10 | ARM 175, ACC 10, RANGE 10, SPD -5, STR 15 | ARM 75, ACC 5, RANGE 10, SPD 0, STR 20 |
| Marauder | ARM 250, ACC 15, RANGE 0, SPD -8, STR 10 | ARM 150, ACC 10, RANGE 0, SPD -5, STR 20 | ARM 50, ACC 5, RANGE 0, SPD -3, STR 30 |
| Scout | ARM 145, ACC 5, RANGE 40, SPD 0, STR 10 | ARM 120, ACC 0, RANGE 30, SPD 5, STR 15 | ARM 25, ACC 0, RANGE 20, SPD 10, STR 20 |

Dass RANGE beim Soldaten die Sichtweite meint, ist vermutet. **Nicht belegt:** ab wann welche Klasse frei ist und wer sie tragen darf; die Daten der Installation enthalten dazu keine Quelle (Mindeststufe der Anzüge 0), und die Engine hat die Anzugwahl nicht umgesetzt (`engine/ui/frontend/campaign.h:298-300`). Ein Soldat trägt ohne Anzug eine Waffe, mit Combat Harness oder Anzug zwei (`engine/game/units/loadout_table.cpp:21-28`; der Anzug der 1. Klasse trägt die erste Waffe doppelt); der Harness geht nicht mit einem Anzug (`engine/game/campaign.cpp:698`).

**Technik.** Je Soldat höchstens zwei Technikplätze, je Art höchstens ein Stück (`engine/game/campaign.cpp:698-699`). Zielsystem: ACC +5 bzw. +10 (Typen 204 und 205), Fernglas: RANGE +5 bzw. +10 (206, 207), Combat Booster: HP +25 bzw. +50 (208, 209) (`units/st_db_attr.txt`). Wie viele Stück ein Einsatz freigibt, steht unter `[tech]` der `interface.txt` (Zielsystem und Fernglas je 3, in C3M7 je 6; Booster 12, in C2M6 14, in C2M7 17, ab C3M1 17 bis 18; Nervengas ab C1M5, 12 bis 18; Harness 3). Wirkung im Einsatz: `docs/engine/tech-items.md` (Booster, Nervengas und Nova-Bombe über die Technikknöpfe neben dem Gesicht).

### 1.6 Die Sondertasten des Einsatzes

Alle Tasten sind in `engine/input/bindings.cpp:50-150` (Umsetzung der Tabelle der Exe) belegt; zu den Spezialistenbefehlen siehe `docs/autopilot.md` Abschnitt 14. Wirkung in der Engine, soweit nicht anders vermerkt, **keine** (Karte #3857), außer dem Ruf des Rückholboots und den Verhaltens-, Formations-, Marsch- und Angriffsbefehlen.

| Taste | Befehl |
|---|---|
| M, S, A, Strg+G, G | Marsch, Halt, Angriff, Stellung halten, Wache |
| I, P, U, Strg+P | Licht, Wegpunkte setzen, zu den Wegpunkten, Patrouille |
| Strg+R | Rückholboot rufen (wirkt) |
| R | Rückholzone anzeigen; B Bounce; Alt+R Bug aufnehmen (nur Ereignis) |
| W | Waffenwechsel: Nachricht 0x73e an das HUD (Wirkung in der Engine nicht gelesen); der Knopf `weapon_1` oder `weapon_2` wirkt (`engine/mission/commands.h`, `CommandKind::Weapon`) |
| H | Heilen oder Reparieren (je nach Einheit) |
| Strg+H | Medevac: Klick auf einen Gefallenen, höchstens 30 s nach seinem Tod |
| L, D | Minen legen, zünden |
| N | Snipe (MIST): Zielfernrohr auf, Linksklick schießt, Rechtsklick verlässt es |
| J | Tarnung (MIST) |
| Q | Schild (Power Shield, Force Shield) |
| K, Strg+E, E | Psi: Gedanken lenken, Wanzen spüren, Spionagekamera |
| Strg+A | Luftschlag |
| F, Y | Artillerie, Mikroraketen |
| V, C, X, Z | Verhalten (Abschnitt 1.3) |
| F1 bis F8 | Formationen (Abschnitt 1.4) |
| 1 bis 9; Alt+Ziffer; Strg+Ziffer | Trupp wählen; Auswahl als Trupp speichern; Auswahl ergänzen |

Der Lastwagen-Knopf (Truck an und aus) hat keine Taste, er ist ein Knopf der Befehlsleiste. Welche Einheit welchen Sonderbefehl überhaupt anbietet, ist nicht gelesen (`docs/autopilot.md` Abschnitt 14, "Achtung").

### 1.7 Stufen des Standes in der Engine

Jeder Einsatz trägt eine von drei Stufen, damit ein Unit-Test-Sieg nicht als spielbar gelesen wird:

- **Gewonnen im Lauf:** im echten Lauf (Debug-Skript im Direktstart oder in der Kampagne) gewonnen, mit Beleg.
- **Nur Unit-Test:** der Sieg ist im Unit-Test mit eingespielten Ereignissen belegt, ein echter Lauf ist nicht gefahren oder nicht gewonnen.
- **Blockiert:** ein bekannter Mangel verhindert den Sieg; die Karte steht als `#Nr` dabei.

Die Karten: #3851 Tore C2M1 und C2M3, #3852 Schneehügel C2M1, #3853 Transportsteine C3M2, #3854 Pflichtausrüstung, #3855 Erfahrungsübergabe, #3856 Consorts C3M4, #3857 Spezialistenbefehle, #3858 Waffenklassen, #3859 Konventionstest Skriptmarken. Zu ihnen `docs/anleitung-abgleich.md` Abschnitt 2.

Zur Pflichtausrüstung (#3854): Im Original wählt der Spieler die Gegenstände aus der Liste `[mandatory]` im Ausrüstungsbildschirm. Die Engine ergänzt beim Einsatzstart nur, was dem Zug fehlt, mit den Regeln von AutoSelect (Stückzahl, Spezialisten, bei zu wenigen Trägern vorher auffüllen; `game::complete_mandatory`, `docs/engine.md`). Wo das einen Einsatz ändert, steht es beim Einsatz.

## 2. Training (optional)

Das Training gehört nicht zur Kampagne: das Hauptmenü hat getrennte Knöpfe für die Kampagne und das Training, die Trainingsauswahl startet vier Einsätze mit eigenem Zug (`docs/autopilot.md` Abschnitt 13). Die Reihenfolge der Knöpfe ist C1M1A, C1M1D, C1M1B, C1M1C (`engine/mission/level_table.cpp:89-92`). Die Prüfung "Examination" trägt jeweils den Namen in `missions/<name>/missiontext.eng`. Keiner der Einsätze ist Voraussetzung eines späteren. Nicht belegt: ob die Kampagne im Original zum Training auffordert; die Engine zeigt keine Aufforderung.

### C1M1A "Physical Fitness"

**Ziel.** Unter den Anweisungen von Major Reid Bewegung, Kamera und die Verhaltensstufen üben. **Ausrüstung:** keine Pflicht, ein Soldat (`missions/c1m1a/interface.txt`, `engine/ui/frontend/frontend_table.cpp:276`).

**Weg.**
1. Landung und Anweisung SS1 abwarten, dann Reid folgen: Knoten `SS2` und `SS4` betreten (`engine/mission/scripts/c1m1a.cpp:215-222`).
2. Dreimal auf Anweisung stehen bleiben (Halt, Taste S): nach dem Ende der Anweisung bleiben 6 s Zeit, der Soldat muss stehen (`c1m1a_table.cpp:108`, `c1m1a.cpp:416-431`).
3. Nach jedem Halt eine Verhaltensstufe einnehmen: Stealth (V), Aggressive (X), Berserk (Z), jeweils binnen 10 s, und bis zum nächsten Knoten halten (`c1m1a.cpp:432-461`).
4. Im Berserk-Modus den Arbeiter-Bug im Käfig erschießen, dann Knoten `SS8` betreten; Sieg mit dem Ende des Dialogs SS8 (`c1m1a.cpp:162-175`, `:235-236`, `:315-319`).

**Verluste.** Jeder Fehlversuch (zu spät, Modus verlassen) setzt den Abschnitt zurück; der dritte Fehlversuch insgesamt verliert (`c1m1a.cpp:668-693`, `:394-397`).

**Stand in der Engine.** *Gewonnen im Lauf*: `tools/restta-scripts/c1m1a-sieg.txt`, Direktstart, "Mission completed" nach 185,9 s (`docs/engine.md` Abschnitt "Prüfung der Integration"), und mit den Eingaben eines Spielers vom Hauptmenü aus: `tests/playthrough/training/00_training.route`, Saaten 1 bis 8 (RST-7988).

### C1M1B "Weapons Proficiency"

**Ziel.** 20 Klappziele (rot, grün, blau) innerhalb von 600 s zerstören und zum Landepunkt LZ zurückkehren (`engine/mission/scripts/c1m1b.cpp:154-158`, `c1m1b_table.cpp:41`). **Ausrüstung:** Pflicht zwei Raketenwerfer; Technik begrenzt (`missions/c1m1b/interface.txt`).

**Weg.** Auf Rot und Blau mit Gewehren, auf Grün mit Raketen schießen: die falsche Waffe lässt das Ziel fallen, löst aber einen Hinweis aus (`engine/game/weapons.cpp:550-560`, `c1m1b.cpp:216-234`). Bei 450, 300 und 150 s Restzeit kommt je ein Hinweis (`:291-300`). Ist das letzte Ziel tot, wird das Symbol am LZ gesetzt; eine Einheit am Knoten `LZ` löst die Siegsequenz aus (`:193-212`, `:302-304`).

**Verluste.** Die Uhr läuft ab (auch auf dem Rückweg): Niederlage nach der Sequenz SS7 (`c1m1b.cpp:237-245`, `:305-310`). Der Leutnant ist wie überall der Verlustträger (`engine/mission/controller.cpp:143-150`).

**Stand in der Engine.** *Gewonnen im Lauf* mit den Eingaben eines Spielers, nach C1M1A vom Hauptmenü aus: `tests/playthrough/training/00_training.route`, Saaten 1 bis 8, alle 20 Ziele, kein Verlust, rund 510 s (RST-7989). Der Zug bringt zehn Gewehre und zwei Raketenwerfer mit (Plätze 6 und 12).

**Standplätze.** Rote und blaue Ziele klappen hoch, wenn ein Soldat näher als 30 m ist, und fallen ohne Befehl, sobald der Zug mit freier Sicht steht. Grüne klappen bei 60 m hoch und brauchen den Befehl "Angriff" an die Raketenwerfer: weiter als 30 m entfernt stehen, sonst schießen die Gewehre zuerst und der Hinweis kommt. Reihenfolge und Punkte stehen in der Route. Der Knoten `SS13` liegt am Munitionslager bei (402,1, 170,0) (`missions/c1m1b/bstarnetwork.txt`, Knoten 351).

### C1M1C "Simulated Combat Exercise"

**Ziel.** Zwölf Soldaten ausrüsten, einen Arbeiter-Bug fangen, die Arbeiter und das Wanzenloch zerstören, zurückholen lassen (`missions/c1m1c/missiontext.eng`). **Ausrüstung:** Pflicht zwei Raketenwerfer und ein Fanggewehr; Nuke, Plasma, Flamme, Nervengas und Spezialisten ausgeschlossen (`missions/c1m1c/interface.txt`). Gegner: 18 Arbeiter in fünf Gruppen, ein Wanzenloch (`placement.txt`, `bh_1_1.txt`).

**Weg.**
1. Der erste getötete Bug löst einen Hinweis aus; ein gefangener Bug zählt wie ein toter, muss aber vom Fangschiff abgeholt werden (`engine/mission/scripts/c1m1c.cpp:205-227`). Das Fangen geschieht mit dem Fanggewehr (Waffenknopf, Angriff), das Abholen im Original mit Alt+R und Klick auf den gefangenen Bug (Spieltext in `locale/localedata.eng`, `line634`).
2. Alle Arbeiter tot oder gefangen, dann das Wanzenloch zerstören (`c1m1c.cpp:156-157`, `:239-248`).
3. Ist der Bug abgeholt, öffnet sich die Rückholzone `RZone`; sind alle nicht ausgeschiedenen Soldaten an Bord, folgt nach 10 s die Boot-Sequenz und nach weiteren 10 s der Sieg (`c1m1c.cpp:330-338`, `:489-522`).

**Verluste.** Berührt ein Bug (näher als 3 m) die Spielfigur: verloren; ebenso, wenn kein Soldat der Zugplätze 0 bis 5 mehr ein Fanggewehr trägt, solange noch nichts abgeholt ist (`c1m1c.cpp:316-326`, `:435-443`). Andere berührte Soldaten scheiden nur aus (`:455-480`).

**Stand in der Engine.** *Gewonnen im Lauf* mit den Eingaben eines Spielers, nach C1M1B vom Hauptmenü aus: `tests/playthrough/training/00_training.route`, Saaten 1 bis 8 (RST-7990). "Auto pick" füllt den Zug und die Pflichtausrüstung: Raketenwerfer auf den Plätzen 1 und 2, Fanggewehr auf Platz 3, neun Gewehre.

**Vorgehen.** Den Leutnant am Start lassen, bis alle Bugs tot sind. Die Arbeiter laufen auf jeden zu, der ihnen auf rund 30 m nahe kommt; wer marschiert, schießt zu spät, darum in kurzen Strecken vorrücken. Das Fanggewehr fängt aus 60 m, der Befehl "Angriff" auf den gefangenen Bug ruft das Fangschiff (Netz hält 100 s). Das Wanzenloch bei (498, 171) brütet nach, sobald jemand näher kommt, und fällt durch ein bis zwei Raketen von der Brücke bei (408, 190). Danach schaden Berührungen nicht mehr (`c1m1c.cpp`, `on_frame`). In die kleine `RZone` bei (522, 91) jeden Soldaten einzeln schicken.

**Nicht belegt:** wer die Rückholung von außen (0x935) auslöst; für den Sieg wird sie nicht gebraucht, die Zone öffnet sich nach Abholen, Loch und Arbeitern von selbst.

### C1M1D "Formations Drill"

**Ziel.** Zwei Trupps und einen selbst gebildeten dritten mit Tasten und Formationen führen (`missions/c1m1d/missiontext.eng`). **Ausrüstung:** Pflicht zwei Raketenwerfer, Ausrüstung gesperrt; kein Gegner.

**Weg.** Acht Übungen, je 12 s Prüfzeit (Übung 8: 30 s): Trupp 1 wählen (Taste 1); Trupp 1 in Speerspitze (F4); Trupp 2 wählen (Taste 2); Trupp 2 in Pfeilspitze (F1); Trupp 1 Pfeilspitze und Trupp 2 Speerspitze; die drei Sonderfiguren in ein Zielfeld führen; genau diese drei wählen und mit Alt+7 als Trupp 7 speichern; Trupp 7 in Extended Line (F3) (`engine/mission/scripts/c1m1d.cpp:252-345`, `c1m1d_table.cpp:45-67`). Sieg nach dem Lob zur letzten Übung (`c1m1d.cpp:203-206`).

**Verluste.** Eine abgelaufene Prüfzeit wiederholt die Übung; der dritte Fehlversuch insgesamt verliert (`c1m1d.cpp:491-534`).

**Stand in der Engine.** *Gewonnen im Lauf* mit den Eingaben eines Spielers, nach C1M1C vom Hauptmenü aus: `tests/playthrough/training/00_training.route`, Saaten 1 bis 8, kein Fehlversuch (RST-7991). Die Sonderfiguren sind der Sergeant auf Platz 7 und die Raketenwerfer auf den Plätzen 6 und 12; mit Strg kommt ein Soldat in der Leiste zur Auswahl dazu. Das Zielfeld reicht von (270, 180) bis (310, 200).

**Trupps der Tasten.** Die Tasten 1 bis 6 wählen schon zu Beginn: das Original füllt die Trupps beim Einsatzstart (`progs_assign_units_48f270` `0x48f270`, aufgerufen vom HUD bei Nachricht `0x733`): 1 bis 3 je sechs Soldaten und ein Spezialist, 4 bis 6 je ein Spezialist (`game_data::starting_squads`). Alt+Ziffer legt im Original nur diesen einen Trupp neu an, ein Soldat kann in mehreren sein (`store_prog_direction_48e910` `0x48e910`). Abweichung: in der Engine verlässt er dabei die anderen (`Hud::store_squad`).
