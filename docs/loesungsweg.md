# Lösungsweg durch die Kampagne

Eine Lösung je Einsatz in Spielreihenfolge: Training (optional), C1M2 bis C1M7, C2M1 bis C2M7, C3M1 bis C3M7, ENDGAME. Sie ist aus den Daten der Installation (`missions/<name>/interface.txt`, `placement.txt`, `bh_*.txt`, `missiontext.eng`, `units/st_db_attr.txt`) und den Skripten der Engine (`engine/mission/scripts/`) abgeleitet, nicht aus einer fremden Anleitung (zum Abgleich mit einer veröffentlichten Komplettlösung von 2001 siehe `docs/anleitung-abgleich.md`). Was im Original anders verlaufen könnte, weil die Engine es nicht nachbildet, steht je Einsatz unter "Stand in der Engine".

Stand: `master` bei `598b62e` (09.12.2026). Alle Zeilenangaben sind an diesem Stand gelesen. Pfade ohne Präfix liegen im Repo, Datenpfade (`missions/...`, `units/...`, `locale/...`) im Spielordner. Gewissheit: **belegt** heißt in Datei und Zeile gelesen; **vermutet** ist ein Schluss; **nicht belegt** steht in einem eigenen Absatz je Einsatz. Spieltexte kommen nur als kurzer Beleg.

Die Zeiten der Skripte sind in Sekunden angegeben (30 Ticks je Sekunde). "Knoten" sind benannte Punkte im Wegnetz des Einsatzes (`SS1`, `REP1`, `RZone` ...); ein Skript löst Ziele aus, wenn eine Einheit des Strike Teams (oder die genannte Figur) den Knoten betritt.

## Inhalt

1. Grundlagen
2. Training (optional)
3. Kapitel 1: C1M2 bis C1M7
4. Kapitel 2: C2M1 bis C2M7
5. Kapitel 3: C3M1 bis C3M7
6. ENDGAME
7. Verweise

## 1. Grundlagen

### 1.1 Zug, Ränge und Erfahrung

- **Zug.** Das Strike Team hat 18 Rangplätze und 3 Truppführerplätze (`engine/game/campaign.h:56-58`: Plätze 36 bis 56). Die Obergrenze der Teamgröße steigt mit der Kampagne: 12 Einheiten bis C2M6, 17 in C2M7 und C3M1, 18 ab C3M2; das Training C1M1A erlaubt eine Einheit (`engine/ui/frontend/frontend_table.cpp:276-300`, Tabelle der Leveltabelle der Exe). Wie viele der drei Führerplätze mit Spezialisten besetzt werden dürfen (0 in C1M2 und C1M3, 1 in C1M4 und C1M5, 2 von C1M6 bis C3M5, 3 in C3M6 und C3M7), ist aus demselben Feld gelesen, die Bedeutung des Feldes aber nur vermutet (`engine/ui/frontend/frontend_table.h`, Kommentar zu +0x94).
- **Start.** Eine neue Kampagne beginnt mit dem Leutnant auf Platz 36 (Rang 4, "3rd Lieutenant") und 18 Soldaten auf den Plätzen 0 bis 17: ein Corporal, ein Lance Corporal, sonst Privates (`engine/game/units/preset_table.cpp:106-128`). Nach jedem Einsatz kommen sechs Rekruten dazu, bis die Reserve 24 Plätze überschreitet (`engine/game/campaign.h:60-61`).
- **Ränge.** Neun Ränge: Private, Lance Corporal, Corporal, Sergeant, 3rd, 2nd und 1st Lieutenant, Major, Colonel (`locale/localedata.eng`, `line424` bis `line432`). Höchstzahl je Rang im Zug: 57, 6, 3, 3, 1, 1, 1, 0, 0 (`engine/game/units/rank_table.cpp:72`; die Ränge Major und Colonel haben keinen Platz, ob "nie" gemeint ist, ist nicht belegt).
- **Stufen.** 50 Stufen mit Erfahrungsschwellen (`engine/game/units/rank_table.cpp:18-68`). Stufe 2 bei 100, Stufe 7 bei 800, Stufe 10 bei 1800, Stufe 15 bei 3500, Stufe 20 bei 6000, Stufe 27 bei 9500, Stufe 33 bei 12500, Stufe 39 bei 15500, Stufe 45 bei 47000. Rang nach Stufe: Private bis Stufe 6, Lance Corporal 7 bis 9, Corporal 10 bis 14, Sergeant 15 bis 19, 3rd Lieutenant 20 bis 26, 2nd Lieutenant 27 bis 32, 1st Lieutenant 33 bis 38, Major 39 bis 44, Colonel ab 45.
- **Beförderung** geschieht nach dem Einsatz: der Zielrang folgt der Stufe; ist der Rang im Zug voll, wird der nächstniedrigere versucht; ein Befördeter legt seinen Anzug ab (`engine/game/campaign.cpp:156-168`). Je Stufe kommen 2 Gesundheitspunkte dazu (`:156-157`).
- **Erfahrung.** Die Exe gibt jedem überlebenden Soldaten 100 je Einsatz als Grundlage (`engine/game/campaign.h:62`, Exe 0x51fb20). Ob und wie das Original Abschüsse, zerstörte Löcher und erfüllte Ziele zusätzlich anrechnet, ist nicht gelesen; die Typzeilen tragen eine Spalte "Experience Value" (`units/st_db_attr.txt`, Spalte 5), deren Verwendung offen ist. Die Engine übergibt aus dem Einsatz nur Abschüsse, Erfahrung, Löcher und Fang bleiben null (`engine/ui/frontend/campaign.cpp:945`, Karte #3855).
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

Beleg: `missions/<name>/interface.txt` `[excluded]`, `[mandatory]`; Typkatalog `engine/game/units/type_catalog_table.cpp:147-158`. Spezialisten können ihre Ausrüstung nicht wählen (`engine/game/campaign.cpp:665-686`, `weapon_choices` und `tech_choices` liefern für sie nichts). Die Spezialistenfähigkeiten (Heilen, Reparieren, Minen, Snipe, Tarnung, Schild, Psi) sind in der Engine nicht umgesetzt (Karte #3857, Tasten in Abschnitt 1.6).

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

Dass RANGE beim Soldaten die Sichtweite meint, ist vermutet. **Nicht belegt:** ab wann welche Klasse frei ist und wer sie tragen darf; die Daten der Installation enthalten dazu keine Quelle (Mindeststufe der Anzüge 0), und die Engine hat die Anzugwahl nicht nachgebaut (`engine/ui/frontend/campaign.h:298-300`). Ein Soldat trägt ohne Anzug eine Waffe, mit Combat Harness oder Anzug zwei (`engine/game/units/loadout_table.cpp:21-28`; der Anzug der 1. Klasse trägt die erste Waffe doppelt); der Harness geht nicht mit einem Anzug (`engine/game/campaign.cpp:698`).

**Technik.** Je Soldat höchstens zwei Technikplätze, je Art höchstens ein Stück (`engine/game/campaign.cpp:698-699`). Zielsystem: ACC +5 bzw. +10 (Typen 204 und 205), Fernglas: RANGE +5 bzw. +10 (206, 207), Combat Booster: HP +25 bzw. +50 (208, 209) (`units/st_db_attr.txt`). Wie viele Stück ein Einsatz freigibt, steht unter `[tech]` der `interface.txt` (Zielsystem und Fernglas je 3, in C3M7 je 6; Booster 12, in C2M6 14, in C2M7 17, ab C3M1 17 bis 18; Nervengas ab C1M5, 12 bis 18; Harness 3). In der Engine wirkt Technik im Einsatz nicht (`engine/mission/units.cpp:353-355`).

### 1.6 Die Sondertasten des Einsatzes

Alle Tasten sind in `engine/input/bindings.cpp:50-150` (Nachbau der Tabelle der Exe) belegt; zu den Spezialistenbefehlen siehe `docs/autopilot.md` Abschnitt 14. Wirkung in der Engine, soweit nicht anders vermerkt, **keine** (Karte #3857), außer dem Ruf des Rückholboots und den Verhaltens-, Formations-, Marsch- und Angriffsbefehlen.

| Taste | Befehl |
|---|---|
| M, S, A, Strg+G, G | Marsch, Halt, Angriff, Stellung halten, Wache |
| I, P, U, Strg+P | Licht, Wegpunkte setzen, zu den Wegpunkten, Patrouille |
| Strg+R | Rückholboot rufen (wirkt) |
| R | Rückholzone anzeigen; B Bounce; Alt+R Bug aufnehmen (nur Ereignis) |
| W | Waffenwechsel: Nachricht 0x73e an das HUD (Wirkung in der Engine nicht gelesen); der Knopf `weapon_1` oder `weapon_2` wirkt (`engine/mission/commands.h`, `CommandKind::Weapon`) |
| H | Heilen oder Reparieren (je nach Einheit) |
| Strg+H | Medevac |
| L, D | Minen legen, zünden |
| N | Snipe (MIST) |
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

Zur Pflichtausrüstung (#3854): Im Original wählt der Spieler die Gegenstände aus der Liste `[mandatory]` im Ausrüstungsbildschirm. Die Engine legt sie beim Einsatzstart selbst an: je Zeile der Reihe nach auf den zweiten Waffenplatz der Plätze 36, 37, ... (bei nur einer Zeile immer auf den Leutnant), die Stückzahl wird ignoriert (`engine/app/mission_systems.cpp:632-668`). Wo das einen Einsatz ändert, steht es beim Einsatz.

## 2. Training (optional)

Das Training gehört nicht zur Kampagne: das Hauptmenü hat getrennte Knöpfe für die Kampagne und das Training, die Trainingsauswahl startet vier Einsätze mit eigenem Zug (`docs/autopilot.md` Abschnitt 13). Die Reihenfolge der Knöpfe ist C1M1A, C1M1D, C1M1B, C1M1C (`engine/mission/level_table.cpp:89-92`). Die Prüfung "Examination" trägt jeweils den Namen in `missions/<name>/missiontext.eng`. Keiner der Einsätze ist Voraussetzung eines späteren. Nicht belegt: ob die Kampagne im Original zum Training auffordert; der Nachbau zeigt keine Aufforderung.

### C1M1A "Physical Fitness"

**Ziel.** Unter den Anweisungen von Major Reid Bewegung, Kamera und die Verhaltensstufen üben. **Ausrüstung:** keine Pflicht, ein Soldat (`missions/c1m1a/interface.txt`, `engine/ui/frontend/frontend_table.cpp:276`).

**Weg.**
1. Landung und Anweisung SS1 abwarten, dann Reid folgen: Knoten `SS2` und `SS4` betreten (`engine/mission/scripts/c1m1a.cpp:215-222`).
2. Dreimal auf Anweisung stehen bleiben (Halt, Taste S): nach dem Ende der Anweisung bleiben 6 s Zeit, der Soldat muss stehen (`c1m1a_table.cpp:108`, `c1m1a.cpp:416-431`).
3. Nach jedem Halt eine Verhaltensstufe einnehmen: Stealth (V), Aggressive (X), Berserk (Z), jeweils binnen 10 s, und bis zum nächsten Knoten halten (`c1m1a.cpp:432-461`).
4. Im Berserk-Modus den Arbeiter-Bug im Käfig erschießen, dann Knoten `SS8` betreten; Sieg mit dem Ende des Dialogs SS8 (`c1m1a.cpp:162-175`, `:235-236`, `:315-319`).

**Verluste.** Jeder Fehlversuch (zu spät, Modus verlassen) setzt den Abschnitt zurück; der dritte Fehlversuch insgesamt verliert (`c1m1a.cpp:668-693`, `:394-397`).

**Stand in der Engine.** *Gewonnen im Lauf*: `tools/restta-scripts/c1m1a-sieg.txt`, Direktstart, "Mission completed" nach 185,9 s (`docs/engine.md` Abschnitt "Prüfung der Integration"). Keine Karte.

### C1M1B "Weapons Proficiency"

**Ziel.** 20 Klappziele (rot, grün, blau) innerhalb von 600 s zerstören und zum Landepunkt LZ zurückkehren (`engine/mission/scripts/c1m1b.cpp:154-158`, `c1m1b_table.cpp:41`). **Ausrüstung:** Pflicht zwei Raketenwerfer; Technik begrenzt (`missions/c1m1b/interface.txt`).

**Weg.** Auf Rot und Blau mit Gewehren, auf Grün mit Raketen schießen: die falsche Waffe lässt das Ziel fallen, löst aber einen Hinweis aus (`engine/game/weapons.cpp:550-560`, `c1m1b.cpp:216-234`). Bei 450, 300 und 150 s Restzeit kommt je ein Hinweis (`:291-300`). Ist das letzte Ziel tot, wird das Symbol am LZ gesetzt; eine Einheit am Knoten `LZ` löst die Siegsequenz aus (`:193-212`, `:302-304`).

**Verluste.** Die Uhr läuft ab (auch auf dem Rückweg): Niederlage nach der Sequenz SS7 (`c1m1b.cpp:237-245`, `:305-310`). Der Leutnant ist wie überall der Verlustträger (`engine/mission/controller.cpp:143-150`).

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c1m1b.cpp:209`, `:288`), kein Lauf gefahren; der Trainingsweg erreicht nur die Besprechung. #3854 betrifft die Pflicht-Raketen. **Nicht belegt:** wo der Knoten SS13 liegt.

### C1M1C "Simulated Combat Exercise"

**Ziel.** Zwölf Soldaten ausrüsten, einen Arbeiter-Bug fangen, die Arbeiter und das Wanzenloch zerstören, zurückholen lassen (`missions/c1m1c/missiontext.eng`). **Ausrüstung:** Pflicht zwei Raketenwerfer und ein Fanggewehr; Nuke, Plasma, Flamme, Nervengas und Spezialisten ausgeschlossen (`missions/c1m1c/interface.txt`). Gegner: 18 Arbeiter in fünf Gruppen, ein Wanzenloch (`placement.txt`, `bh_1_1.txt`).

**Weg.**
1. Der erste getötete Bug löst einen Hinweis aus; ein gefangener Bug zählt wie ein toter, muss aber vom Fangschiff abgeholt werden (`engine/mission/scripts/c1m1c.cpp:205-227`). Das Fangen geschieht mit dem Fanggewehr (Waffenknopf, Angriff), das Abholen im Original mit Alt+R und Klick auf den gefangenen Bug (Spieltext in `locale/localedata.eng`, `line634`).
2. Alle Arbeiter tot oder gefangen, dann das Wanzenloch zerstören (`c1m1c.cpp:156-157`, `:239-248`).
3. Ist der Bug abgeholt, öffnet sich die Rückholzone `RZone`; sind alle nicht ausgeschiedenen Soldaten an Bord, folgt nach 10 s die Boot-Sequenz und nach weiteren 10 s der Sieg (`c1m1c.cpp:330-338`, `:489-522`).

**Verluste.** Berührt ein Bug (näher als 3 m) die Spielfigur: verloren; ebenso, wenn kein Soldat der Zugplätze 0 bis 5 mehr ein Fanggewehr trägt, solange noch nichts abgeholt ist (`c1m1c.cpp:316-326`, `:435-443`). Andere berührte Soldaten scheiden nur aus (`:455-480`).

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c1m1c.cpp:303`, `:477`, `:495`), kein Lauf. #3854 trifft zu (das Fanggewehr verteilt `equip_mandatory`). **Nicht belegt:** wer die Rückholung von außen (0x935) auslöst.

### C1M1D "Formations Drill"

**Ziel.** Zwei Trupps und einen selbst gebildeten dritten mit Tasten und Formationen führen (`missions/c1m1d/missiontext.eng`). **Ausrüstung:** Pflicht zwei Raketenwerfer, Ausrüstung gesperrt; kein Gegner.

**Weg.** Acht Übungen, je 12 s Prüfzeit (Übung 8: 30 s): Trupp 1 wählen (Taste 1); Trupp 1 in Speerspitze (F4); Trupp 2 wählen (Taste 2); Trupp 2 in Pfeilspitze (F1); Trupp 1 Pfeilspitze und Trupp 2 Speerspitze; die drei Sonderfiguren in ein Zielfeld führen; genau diese drei wählen und mit Alt+7 als Trupp 7 speichern; Trupp 7 in Extended Line (F3) (`engine/mission/scripts/c1m1d.cpp:252-345`, `c1m1d_table.cpp:45-67`). Sieg nach dem Lob zur letzten Übung (`c1m1d.cpp:203-206`).

**Verluste.** Eine abgelaufene Prüfzeit wiederholt die Übung; der dritte Fehlversuch insgesamt verliert (`c1m1d.cpp:491-534`).

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c1m1d.cpp:217`, `:299`), kein Lauf; keine Karte.

## 3. Kapitel 1

Alle Einsätze dieses Kapitels haben leere `[visitors]`. Der Tod des Leutnants beendet jeden Einsatz, unabhängig vom Skript (`engine/mission/controller.cpp:143-150`).

### C1M2 "Bughouse"

Welt `klendathu`, Sektor 470, Skriptklasse 9 (`missions/c1m2/missiontext.eng`, `engine/mission/level_table.cpp:63`).

**Ziel.** Alle fünf Wanzenlöcher zerstören, dann die Rückholung rufen. Die Besprechung nennt auch Bugs und geringe Verluste; das Skript zählt nur die Löcher (`engine/mission/scripts/c1m2.cpp:230-250`).

**Pflichtausrüstung und Zug.**
- Pflicht: zwei Raketenwerfer, ein Granatwerfer (`missions/c1m2/interface.txt`). Ausgeschlossen unter anderem Flammenwerfer, Plasma, Nova, alle Spezialisten; die Nuke ist erlaubt (Stufe 10).
- Team bis 12 (`engine/ui/frontend/frontend_table.cpp:280`). In C1M2 und C1M3 lässt sich die Ausrüstung in der Besprechung nicht ändern (`engine/ui/frontend/campaign.cpp:529-582`).
- Gegner: sechs Krieger, ein Plasma-Bug, ein Depot (`placement.txt`); fünf Wanzenlöcher `bh_1` bis `bh_5`, alle Krieger.

**Weg.**
1. Landung (Sequenz, rund 33 s, vermutet), dann ist die Zielzeile mit der Zahl der Löcher sichtbar (`c1m2.cpp:73-105`, `:287-296`).
2. Die fünf Löcher in beliebiger Reihenfolge zerstören; Zeitgrenze gibt es nicht. Die geprüfte Route des Autopiloten nimmt die Löcher bei (598, 453), (246, 649), (302, 355), (153, 325), (687, 717) in dieser Reihenfolge (`docs/autopilot.md` Abschnitt 11).
3. Bei null Löchern: Dialog, Zielzeile "Go to Retrieval Zone", Zone `RZone` `(608, 134)` aktiv (`c1m2.cpp:232-249`).
4. Der Leutnant geht bis höchstens 40 m an die Zone, kein Soldat steht in der Zone, dann ruft er das Boot (`engine/mission/retrieval.h:7-14`). Das Boot wird abgeschossen; der Sieg kommt 12 s nach dem Ende der Sequenz (`c1m2.cpp:277-286`, `:358-364`).

**Gefahren und Verluste.** Keine Skript-Niederlage; nur der Tod des Leutnants. Krieger im Nahkampf sind die Gefahr (`docs/engine.md` Abschnitt "Offen nach Welle 9").

**Spezialaktionen.** Rückholung: Strg+R oder der Knopf `command_14` des Leutnants.

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m2-sieg.txt`, Saat 1, 12 Soldaten (3 tot), 597,3 s; Zug der Installation 13 von 13 Saaten; als Route nur mit Spielerverben `tests/playthrough/02_c1m2.route` 80 von 80 Saaten (`docs/engine.md` Abschnitt "Prüfung der Integration", `docs/autopilot.md` Abschnitt 11). Keine Karte.

### C1M3 "Bughouse II"

Welt `klendathu`, Sektor 471, Skriptklasse 10.

**Ziel.** Die Verwundeten der Kompanie J finden, alle Plasma-Bugs töten, dann binnen 210 s zur Rückholung. Andere Bugs und Löcher müssen nicht sterben (`engine/mission/scripts/c1m3.cpp:243-247`, `:426-436`).

**Pflichtausrüstung und Zug.** Keine Pflicht. Medic und Combat Engineer noch ausgeschlossen; Team bis 12. Ausrüstung gesperrt (wie C1M2). Gegner: drei Plasma-Bugs, 14 Krieger, ein Arbeiter, drei Depots; Löcher `bh_1` bis `bh_6`, `bh_2_1` bis `bh_2_3` nur mit Kriegern (`placement.txt`, `bh_*.txt`). Sechs Verwundete (schlafend) liegen in der Kartenmitte um (500 bis 560, 430 bis 470) (`c1m3_table.cpp:40-95`).

**Weg.**
1. Landung und Lagerfeuer-Sequenz; nach 4 s Dialog, dann die Zielzeile mit der Zahl der Verwundeten (`c1m3.cpp:187-197`, `:423-425`).
2. Verwundete wecken: eine wache Einheit des Zugs kommt höchstens 10 m an einen heran; er schließt sich dem Team an (`c1m3.cpp:201-237`). Nach dem letzten kommt das Ziel "alle Plasma-Bugs" mit Zähler (`:452-460`).
3. Die drei Plasma-Bugs bei (258, 835), (848, 224), (369, 128) töten. Die Reihenfolge von Verwundeten und Plasma-Bugs ist frei (`c1m3.cpp:261-283`). Gegen die Plasma-Bugs helfen Raketen aus der Ferne (Faktor 5 gegen 0,33 für Gewehre, `units/st_weaponmods.txt`).
4. Sind beide Bedingungen erfüllt: Dialog SS2, dann "Cleared for retrieval": die Uhr von **210 s** beginnt, Zone `RZone` `(139, 541)` aktiv (`c1m3.cpp:426-431`, `:476-486`, `c1m3_table.cpp:109`).
5. Der Leutnant ruft (höchstens 40 m von der Zone, Zone frei), nach der Landung alle lebenden Teammitglieder einschließlich der Geweckten in die Zone; 24 s nach dem Start des Abflugs Sieg (`c1m3.cpp:347-353`, `:433-436`, `:502-518`).

**Gefahren und Verluste.** Läuft die 210-s-Uhr ab, bevor alle an Bord sind: verloren (`c1m3.cpp:355-366`, `:371-380`). Ein toter Verwundeter verliert nicht, macht den Einsatz aber unlösbar (der Zähler sinkt nur beim Wecken, `c1m3.cpp:223-231`, `:248-259`). Vor dem Ende von SS2 gibt es keine Zeitgrenze.

**Spezialaktionen.** Rückholung Strg+R. Heilen (H) wird nicht verlangt (kein Heilzweig im Skript; Karte #3857 betrifft es nicht).

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m3-sieg.txt`, Zug der Installation 13 von 13 Saaten, in der Kampagne 12 von 13 (`docs/engine.md` Abschnitte zu Welle 9 und 10). Keine Karte. **Nicht belegt:** welche der sechs Datendateien zu welchem Verwundeten gehört.

### C1M4 "Paradise Lost"

Welt `earthish`, Sektor 156, Skriptklasse 11.

**Ziel.** Jon Roscoe am Depot treffen, die drei Transporter zum Zivilflughafen eskortieren, dann die Rückholung rufen. Die Besprechung verlangt "mindestens einen" Lastwagen am Ziel; das Skript verliert allein, wenn der dritte Transporter, der von Roscoe, fällt (`engine/mission/scripts/c1m4.cpp:282-296`).

**Pflichtausrüstung und Zug.** Keine Pflicht. Medic ab hier erlaubt, Combat Engineer ausgeschlossen. Team bis 12. Gegner: Tanker, Krieger, Arbeiter; Löcher `bh_1` bis `bh_7`, `bh_2_1`, `bh_t_1` (`bh_t_1` ist ein Tankerloch, schlafend); zwei Depots (`placement.txt`).

**Weg.**
1. Landung; eine Einheit des Zugs betritt den Knoten `SS1` `(752, 910)`: Dialog, nach 15 s "trucks activated"; die Löcher der Datei-id 2 (darunter das Tankerloch) werden geweckt (`c1m4.cpp:261-273`, `:478-503`).
2. Die Lastwagen fahren nur, solange der Truck-Knopf der Befehlsleiste auf Fahren steht; ein Klick hält sie an (`c1m4.cpp:317-321`, `:414-437`). Ein Tanker aus dem Tankerloch bricht an einer Kurve aus: Lastwagen anhalten, Tanker erst bekämpfen, wenn er ganz draußen ist (`engine/mission/bugholes.cpp:512-531`).
3. Nach 148 s Fahrt (vermutet) halten die Lastwagen am Flughafen; Zonen `T1DOOR` `(620, 158)` und `T2DOOR` `(629, 141)` werden aktiv. Das Team muss die Landezonen der Frachter räumen, sonst fahren die Lastwagen nicht weiter (`c1m4.cpp:345-353`, `:404-412`). Danach laden die Frachter die Lastwagen auf und starten (`:354-382`).
4. Zone `RDOOR` `(362, 135)` wird aktiv; der Leutnant geht an `RZone` `(383, 126)` (höchstens 40 m), ruft das Boot, alle steigen ein; 18 s nach dem Start des Abflugs Sieg (`c1m4.cpp:324-340`, `:464-469`, `:524-537`).

**Gefahren und Verluste.** Roscoes Transporter (der dritte, Start bei (770, 908)) zerstört: 5 s später verloren, auch vor der Abfahrt. Der Tod der anderen beiden verliert nicht (nur ein Dialog, `c1m4.cpp:298-312`, `:457-462`).

**Spezialaktionen.** Lastwagen an und aus: Knopf `command_13` (keine Taste). Rückholung Strg+R.

**Stand in der Engine.** *Gewonnen im Lauf*: Direktstart Saat 1 mit `c1m4-sieg.txt` (9 Soldaten, 0 tot), in der Kampagne (`docs/engine.md`). Keine Karte. **Nicht belegt:** wie viele Löcher die Wegnetz-Knoten `2_1` und `T_1` tatsächlich sind.

### C1M5 "Restore Hope"

Welt `desert2`, Sektor 29, Skriptklasse 12.

**Ziel.** Fort Joe Smith untersuchen, die Pioniere und die Familie retten, ein Hopper-Exemplar fangen und abholen lassen, dann zur Rückholung. Fort und Zivilschiff sind im Skript nicht erzwungen: SS2 holt SS1 nach, das Zivilschiff muss nicht landen. Der Fang ist Pflicht (`engine/mission/scripts/c1m5.cpp:210-213`, `:249-252`).

**Pflichtausrüstung und Zug.**
- Pflicht: ein Fanggewehr (`missions/c1m5/interface.txt`). **Zwei Fanggeräte** in den Plätzen 0 bis 5 des Teams mitnehmen (Grund unter Verluste). Nervengas ab hier erlaubt; Combat Engineer, Nova, MIST, Psychic ausgeschlossen. Team bis 12.
- Gegner: Hopper, Tanker, Krieger, Arbeiter, alle aus Wanzenlöchern (16 Lochknoten, darunter das Hopperloch `H_1` und das Tankerloch `T_1`); `placement.txt` enthält keine Bugs.

**Weg.**
1. Landung. Knoten `SS1` (Fort) `(200, 309)`: Dialog, die vier Löcher `3_1` werden geweckt (`c1m5.cpp:235-246`).
2. Knoten `SS2` `(214, 810)` (Container der Pioniere): drei Combat Engineers erscheinen (`c1m5.cpp:247-262`). Der Knoten `SS3` ist ein Nebenweg (Fackel, `:263-273`).
3. Knoten `SS4` `(492, 741)` durch einen Nicht-Pionier. Danach muss **kein Bug im Umkreis von 10 m um SS4** leben: erst dann wird die Familie gefunden (`c1m5.cpp:274-279`, `:541-550`, `c1m5_table.cpp:69`). Mit dem Fund wird das Hopperloch aktiv und drei Hopper entstehen (`:518-536`).
4. Hopper fangen: Fanggewehr in die Hand (`order weapon 2` im Autopiloten), einen Hopper angreifen, je Befehl ein Netz; danach den gefangenen Bug anwählen (im Original Alt+R und Klick), das Fangschiff holt ihn ab (`c1m5.cpp:210-213`, `engine/game/weapons.cpp:1100-1128`). Jeder getötete Hopper bringt einen neuen: "alle Hopper töten" ist kein Weg (`c1m5.cpp:218-219`, `:507-515`).
5. 10 s nach dem Abholen: Zone `RDoor` `(779, 484)` aktiv. Der Leutnant geht an `RZone` `(789, 488)`, ruft das Boot, alle steigen ein; 10 s nach dem Start des Abflugs Sieg (`c1m5.cpp:404-428`, `:453-458`).
Nebenlauf: 60 s nach dem Fund der Familie wird die Zone `CDoor` `(491, 785)` aktiv, das Zivilschiff landet nur, wenn dort kein Soldat steht (`c1m5.cpp:437-446`); für den Sieg ist es nicht nötig.

**Gefahren und Verluste.** Stirbt vor dem abgeholten Hopper irgendein Terraner (auch Pionier, Zivilist) und trägt danach kein lebender Soldat der Plätze 0 bis 5 ein Fanggerät (Typ 186 oder 187): verloren (`c1m5.cpp:283-316`, `:447-452`, Test `engine/tests/mission/test_c1m5.cpp:633-676`). Ein Fanggerät auf Platz 6 oder höher hilft nicht.

**Spezialaktionen.** Fangen: Waffenknopf und Angriff (A). Abholen: Alt+R (`bug_retrieval`); in der Engine nur Ereignis, der Autopilot nimmt den Angriffsbefehl auf den gefangenen Bug (Karte #3857). Rückholung Strg+R.

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m5-sieg.txt`, Saaten 1 bis 13: Zug der Installation 13 Siege, Kampagnenzug 13 (Kopf der Datei). #3854: das Fanggewehr verteilt die Engine. **Nicht belegt:** wie lange das Netz hält, ob das Hopperloch im Spiel wirklich unzerstörbar ist.

### C1M6 "Royalty I"

Welt `desert`, Sektor 13, Skriptklasse 13.

**Ziel.** Einen Chariot-Bug fangen und beim Colonel Owen im Whiskey Outpost melden. Der Fang ist **keine** Siegbedingung: die Zustände führen über SS3 oder SS4 weiter, ein Fehlschlag spielt nur einen Dialog (`engine/mission/scripts/c1m6.cpp:383-423`, `:591-598`). Das Skript hat keine eigene Niederlage (`:355-362`).

**Pflichtausrüstung und Zug.** Pflicht: ein Fanggewehr (`missions/c1m6/interface.txt`); keine Pflicht für Nuke oder Engineer (die Daten nennen nur das Fanggewehr). Combat Engineer ist ab hier erlaubt. Team bis 12. Gegner: 20 Chariots (8 bei (981, 878), 8 bei (110, 490), 4 bei (780, 280)), Hopper und Krieger aus 28 Lochknoten; vier Depots.

**Weg.**
1. Landung; Knoten `SS1` `(232, 1117)`: Dialog; nach 15 s ist das Fangfenster offen (`c1m6.cpp:370-382`).
2. Fangfenster: ein Chariot lässt sich fangen (Kartenpunkt (166, 461)); der Knoten `SS2` lässt den Fang verfallen. Ohne Fang geht es über `SS3` `(645, 1090)` (Sequenz) oder `SS4` `(540, 1133)` (Sequenz, Owen erscheint als Soldat des Zugs) (`c1m6.cpp:383-423`, `:424-446`).
3. 23,3 s nach dem Ende der SS4-Sequenz: Welle 1 (Löcher der Datei-id 2). Danach muss **Owen an den Knoten SS3 geführt werden** (er gehört zum Team, `select team` nimmt ihn mit), sonst bleibt der Einsatz stehen (keine Zeitgrenze, `c1m6.cpp:456-470`).
4. Owen an SS3: Dialog, 45 s später Welle 2 (12 Löcher der Datei-id 3; alle Hopper und Chariots werden entfernt); danach 120 s bis zur Rückholzone (`c1m6.cpp:471-498`, `c1m6_table.cpp:52-54`).
5. Zone `RZone` `(633, 1140)` aktiv; nach weiteren 20 s und sobald kein Terraner in der Zone steht, landet das Boot (Sequenz RET_IN); **zu diesem Zeitpunkt** kommt die letzte Welle (Löcher der Datei-id 4, ein Tanker) (`c1m6.cpp:499-511`). Alle Soldaten einschließlich Owen an Bord; 22 s nach dem Start des Abflugs Sieg, auch bei totem Owen (`:512-529`).

**Gefahren und Verluste.** Nur der Tod des Leutnants. Owens Tod verliert nicht, spart nur Dialog und die 45 s (`c1m6.cpp:464-469`, `:483-487`).

**Spezialaktionen.** Fangen und Abholen wie C1M5 (Karte #3857). Die Besprechung nennt auch Tür schließen, Minen und Geschütze als Mittel; das Skript verlangt keines davon (`c1m6.cpp:549-550`). Rückholung: kein Ruf nötig, das Boot landet selbst (der Ruf hat in C1M6 keine Wirkung, `:499-511`).

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m6-sieg.txt` im Direktstart 12 von 13 Saaten, in der Kampagne C1M2 bis C1M6 mit den Saaten 1 bis 9 neun von neun (`docs/engine.md` Abschnitt "C1M6 und C1M7 nach der Integration"). Die Route fängt keinen Chariot und besucht weder SS2 noch SS9, der Fang ist im echten Lauf nicht belegt. Offen ohne Karte: Owen steuern (Nachricht 0x277 ohne Wirkung), Rückholboot schwarz. **Nicht belegt:** was 0x277 im Original tut, die Zahl der Bugs je Loch.

### C1M7 "Royalty II"

Welt `desert` (Tunnel, Sichtweite 200), Sektor B17, Skriptklasse 14.

**Ziel.** DeSilva retten, den Tanker an SS5 bezwingen, die Spucker um Sigma 5 räumen, die Soldaten von Sigma 5 mit dem Gehirn abziehen lassen und mit allen in die Rückholzone gehen. Die Besprechung nennt alle Wanzenlöcher; das Skript liest sie nicht (`engine/mission/scripts/c1m7.cpp:409-415`).

**Pflichtausrüstung und Zug.**
- Keine Pflicht. Ausgeschlossen: Nuke (beide), Fanggewehr Typ 1, Flammenwerfer, Plasma, Nova, MIST, Psychic (`missions/c1m7/interface.txt`). Empfehlung aus den Daten: Raketenwerfer (Reichweite 150 m) für den Tanker und die Spucker; Rüstung (Soldaten des Zugs tragen sonst Panzerung 0, `docs/engine.md`).
- Gegner: 55 Spucker, 6 Krieger (`placement.txt`); der Tanker (Typ 25, Panzerung 200, HP 100) entsteht erst mit der Sequenz SS5. Vier Depots bei (489, 677), (1180, 191), (1187, 746), (1061, 276). Sigma 5: Zim und fünf Soldaten, schlafend, bei (880, 1196).

**Weg.**
1. Landung bei `LZ` (533, 36). SS1 bis SS4 laufen auf Zeit: SS1 nach 90 s oder am Knoten `SS1` `(123, 163)`; SS2 20 s danach (oder Knoten `SS2`); Absturz 20 s später; SS4 15 s später (`c1m7.cpp:469-483`).
2. **Tanker:** ein Soldat betritt einen Knoten `SS5` (z. B. (565, 542)) nach SS4: die Felswand stürzt, der Tanker entsteht bei (611, 466) und läuft los (`engine/mission/sequence_class_table.cpp:370-391`). Er fällt in rund 6 s, wenn die Raketenwerfer mit ständig neuen Angriffsbefehlen feuern: eine Sonderwaffe schießt nur einen Schuss je Befehl, die Gewehre richten gegen Panzerung 200 nichts aus (`docs/engine.md` C1M7 Punkt 1).
3. **DeSilva:** Knoten `SS6` `(727, 392)` nach dem Tanker: Sequenz, DeSilva wird Mitglied des Teams (`c1m7.cpp:564-576`, `:1002-1008`). SS7 und SS7B folgen 40 s und 17 s danach von selbst (`:480-483`).
4. Knoten `SS8` (einer von dreien, z. B. (875, 1053)) nach SS7B: alle Spucker im Umkreis von 110 m um (891, 1196) laufen nach "left" `(829, 1227)` bzw. "right" `(931, 1242)` (`c1m7.cpp:588-592`, `:979-998`).
5. **Spuckerzonen räumen:** das Skript verlangt nur, dass keine Spucker (Typ 24) im Umkreis von 40 m um (829, 1225) und (949, 1236) leben (`c1m7.cpp:486-489`, `:1112-1124`). Ein Spucker trifft jede Einheit im Umkreis von 4 m mit 16 Schaden (`docs/engine.md` Punkt 3): aus über 60 m mit Raketen räumen (ein Schuss trifft ein bis drei). Das Spuckerloch `bh_1_8` bei (1102, 1116) ist in den Daten vorhanden; ob es Spucker nachliefert, ist nicht belegt.
6. Sigma 5 trägt das Gehirn Richtung Ausgang (30 s), 17 s später Dialog "Cleared for retrieval", Zone `RZone` `(1272, 849)` aktiv (`c1m7.cpp:493-496`, `:625-630`). Die vier Begleiter werden sichtbar und laufen zur Zone; sind alle Soldaten (DeSilva eingeschlossen) an Bord, ziehen sie ab. Das Team geht einfach in die Zone, ein Ruf ist nicht nötig (`:501-519`, `c1m7.h:190-194`).
7. Sieg, wenn vier Begleiter die Zone erreicht haben und 4 s seit Beginn des Abzugs vergangen sind (`c1m7.cpp:521-522`, `:660-668`).

**Gefahren und Verluste.**
- **DeSilvas Tod** (auch vor ihrer Rettung) verliert sofort: "special character killed" (`c1m7.cpp:370-382`).
- Der Leutnant gehört nicht in die erste Reihe (sein Tod beendet den Einsatz).
- Das Gehirn und die Begleiter werden vom Skript geführt; ob die Spucker sie töten könnten, ist nicht belegt.
- Depots füllen innerhalb Radius plus 4,5 m nach, solange der Vorrat reicht (`engine/game/weapons.cpp:1255-1297`); Gewehre waren in den Läufen nie leer, Raketen 10 je Werfer.

**Spezialaktionen.** Heilen (H) und Rüstung reparieren (H) wären eine Hilfe, sind in der Engine ohne Wirkung (#3857). Der Scheinwerfer (I) ist nur ein Knopf; sein Einfluss auf die Sicht der Bugs ist nicht belegt.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c1m7.cpp:398-613`), **im echten Lauf nicht gewonnen**: 0 von 13 Saaten bis zum Umbau der Route, danach erreichen im Testrahmen sechs von 13 Saaten (4, 6, 8, 10, 12, 13) die letzte Strecke, keine den Knoten SS8 (`docs/engine.md` C1M7 Punkt 5). Mängel: Soldaten hängen auf der Tunneldecke bei (611, 474), Sonderwaffenträger stehen ohne Sicht hinter dem Team, keine Rüstungswahl. Keine Karte in dieser Liste. **Nicht belegt:** ob DeSilva im Original Teammitglied wird, ob `bh_1_8` Nachschub liefert, wie viele Spucker nach den 40-m-Kreisen noch stehen.

## 4. Kapitel 2

**Quellenlage dieses Kapitels.** Pflichtausrüstung, Ausschlüsse, Namen und Ziele der Besprechung sind für dieses Dokument an den Daten der Installation gelesen. Die Zustandsketten, Zeiten und Niederlagen der Skripte stammen aus einem Teilbericht zu `engine/mission/scripts/c2m1.cpp` bis `c2m7.cpp`, dessen Aussagen das Gutachten stichprobenartig am Code bestätigt hat (sieben von acht geprüften Aussagen ganz); die Zeilenangaben sind dort übernommen und für dieses Dokument nicht noch einmal gelesen. Die Kapitel-2-Skripte nutzen die gemeinsamen Regeln aus `engine/mission/scripts/chapter_script.cpp` (Rückholung erst, wenn alle Teammitglieder an Bord sind: `team_in_field`, `:220-226`). Keiner der Einsätze von C2M1 bis C2M7 ist im echten Lauf gewonnen; Abnahmeskripte gibt es nur für C2M1 bis C2M3 (`tools/restta-scripts/c2m1-sieg.txt` bis `c2m3-sieg.txt`), die Köpfe nennen C2M1 und C2M3 "NICHT gewinnbar", C2M2 "noch nicht gewonnen".

Ein Teil der Zustandsketten hängt an Marken, die in der Engine keinen Leser haben (Karte #3859): Der Befund gilt je Einsatz unter "Stand in der Engine".

### C2M1 "Black Ice"

Welt `ice`, Sektor 67, Skriptklasse 15 (`engine/mission/level_table.cpp:69`, `missions/c2m1/missiontext.eng`).

**Ziel.** Major Bishop zur Eisstation Nova eskortieren, ihm bei der Datenabfrage helfen und dafür sorgen, dass er bis zur Rückholung überlebt ("Summary of Objectives" 1 und 2).

**Pflichtausrüstung und Zug.** Pflicht: ein Flammenwerfer (`missions/c2m1/interface.txt`); er braucht Stufe 10 (Abschnitt 1.1, Karte #3855). Ausgeschlossen: Plasma, Nova, MIST, Psychic; Nuke, Medic, Combat Engineer erlaubt. Team bis 12. Gegner (`[bugs]`): Cherrybomber, Tanker, Krieger, Arbeiter. Löcher `bh_1_*` bis `bh_5_1`, `bh_t_1`, `bh_t_2`.

**Weg** (laut Teilbericht, `engine/mission/scripts/c2m1.h:1-45`, `c2m1.cpp`).
1. Drei Solargeneratoren (Schneehügel) mit dem Flammenwerfer schmelzen; danach lassen sich die Außentore bedienen (Zustand 1, `c2m1.h:9-14`). Zählung: Abstand der Einheit zur Marke höchstens 5 m.
2. Bishop zum Knoten `SS3` und durch das Haupttor in die Basis geleiten; dort läuft eine Uhr von 180 s (`c2m1.h:5-24`).
3. Aus der Basis hinaus; die Basis sprengt sich nach der zweiten Uhr ohne Niederlage ("Effekte und Stoß").
4. Hinter den Toren kommen Wellen, darunter zwei Tanker; **Tanker schmelzen nach 200 und 260 s die Brücken B1 und B2** (`c2m1.h:25-27`, `:41-42`): Tanker früh töten.
5. Rückholung rufen, alle an Bord.

**Gefahren und Verluste.** Bishops Tod verliert (Locale 0x319 laut Teilbericht). Brücken schmelzen nach 200 und 260 s.

**Spezialaktionen.** Rückholung Strg+R. Tore und Geschütze bedienen: Linksklick auf das Ziel, in der Engine ohne Wirkung. Flammenwerfer: Waffenknopf, Angriff (A).

**Stand in der Engine.** *Blockiert*: #3851 (Tore: `c2m1_door` ohne Leser, `c2m1_door_use` ohne Sender) und #3852 (die Hügelmarken liegen 7 bis 10 m unter den Einheiten, die Zählung greift nie); Probelauf bis ans erste Tor, 11 von 13 am Leben (`tools/restta-scripts/c2m1-sieg.txt:1-7`). Dazu #3855 (Flammenwerfer-Träger), #3858 (Flammenwerfer als Fallback-Waffe), #3859. Unit-Test: `engine/tests/mission/test_c2m1.cpp:114`. **Nicht belegt:** Schaden der Sprengung, Zahl der Kanonen an den Toren.

### C2M2 "Desert Swarm"

Welt `mars`, Sektor 438, Skriptklasse 16.

**Ziel.** Alle Ölbrände mit einem Combat Engineer löschen, Zivilisten retten, keine Nukes ("Summary of Objectives" 1 bis 3).

**Pflichtausrüstung und Zug.** Pflicht: ein Combat Engineer (`TERRAN_COMBATENG 1`). Ausgeschlossen: Nuke, Plasma, Nova, MIST, Psychic. Team bis 12. Gegner: Chariot, Rhino, Tanker, Krieger, Arbeiter. Kartenhinweis: Die Engine zählt als Pionier jede Einheit vom Typ Combat Engineer oder mit einem solchen Typ in einem Waffenplatz (`engine/mission/scripts/c2m_helpers.cpp:39-43`); die Pflichtzeile landet in der Engine beim Leutnant (#3854), der dadurch der einzige Pionier ist (`tools/restta-scripts/c2m2-sieg.txt:5-6`).

**Weg** (Teilbericht, `engine/mission/scripts/c2m2.cpp`).
1. Fünf Bohrtürme `REP1, REP2, REP4, REP3, REP5` reparieren: der Pionier am Knoten startet eine Reparatur von 10 s; eine Reihenfolge erzwingt das Skript nicht (`c2m2.cpp:92`, `:145-159`).
2. Die Brandzonen `FIREn` meiden, solange Turm n brennt: das Skript sendet die Marke `c2m2_burn` mit Schaden 1000 (`c2m2.cpp:125-131`).
3. 24 s nach Beginn der Reparatur an `REP4` läuft die Atomschlag-Sequenz (Eingabesperre), 7 s später der Blitz (`c2m2.cpp:155-158`, `:258-262`).
4. Nach fünf Türmen alle Wanzenlöcher (Typ 34, nicht verborgen) zerstören; Bugs und Brain Bug müssen nicht sterben (`c2m2.cpp:246-253`).
5. Vier eingeschlossene Arbeiter am Knoten `OILW1` retten: ein Soldat am Knoten öffnet den Zaun, die Arbeiter laufen selbst zu `OILW2`. Die Rückholzone wird erst aktiv, wenn keine Arbeiter mehr unterwegs sind; tote Arbeiter zählen als weg (`c2m2.cpp:93-107`, `:198-204`, `:239-245`).
6. Rückholung rufen, alle an Bord, 4 s später Sieg (`c2m2.cpp:227-231`, `:269-286`).

**Gefahren und Verluste.** Der letzte Pionier stirbt, während ein Turm brennt: verloren (Locale 0x2e5, `c2m2.cpp:188-195`).

**Spezialaktionen.** Reparatur: der Pionier am Knoten (keine Taste, die Engine setzt es selbst um); Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m2.cpp:91`); der Probelauf repariert alle fünf Türme (Saaten 2, 3, 4), danach stirbt der Leutnant auf dem Weg durch die Löcher (`c2m2-sieg.txt:1-3`). Karten: #3854, #3859 (die Brandmarke hat keinen Leser). **Nicht belegt:** Schaden der Brandzone im Original.

### C2M3 "Hydra"

Welt `jungle`, Sektor 01, Skriptklasse 17.

**Ziel.** Major Bishop zur Zentralbasis eskortieren und bis zur Rückholung am Leben halten. Besucher: Bishop (`[visitors]`).

**Pflichtausrüstung und Zug.** Keine Pflicht. Ausgeschlossen: Plasma, Nova, MIST, Psychic. Team bis 12. Gegner: Chamäleon, Chariot, Rhino, Spucker, Tanker, Krieger, Arbeiter.

**Weg** (Teilbericht, `engine/mission/scripts/c2m3.cpp`, `c2m3.h:6-27`).
1. `SS1b`, `SS1c` (Dialoge), `SS2` (Stützpunkt), `SS3` (Sammellager) betreten.
2. Ein beliebiger Soldat an `SS4` (Strom): das Tor A öffnet sich, er wird bis `D`, `SS4B` geführt (`c2m3.cpp:98-116`, `:172-191`).
3. Genau ein Soldat (nicht Bishop) an `SS5`, dann derselbe an `SS6` (Schildschalter); stirbt er, zurück zu `SS6` (`c2m3.cpp:118-138`, `:197-203`).
4. Bishop allein an `SS7`: Tor B öffnet sich, Uhr von 120 s, die Löcher der Datei-id 2 werden geweckt (`c2m3.cpp:139-154`). Durchhalten, Löcher mit Raketen bekämpfen.
5. Nach der Uhr: Rückholzone aktiv, Bishop läuft hinaus (`SS7A`, `SS7C`); eine zweite Uhr von 120 s, dann die Sprengung der Basis in Stufen bei 0, 3, 6, 9 und 15 s (der Kopfkommentar `c2m3.h:24` nennt 20 s), ohne Niederlage (`c2m3.cpp:237-254`, `:300-309`). Rückholung rufen.

**Gefahren und Verluste.** Bishop tot: verloren (`c2m3.cpp:204-208`).

**Spezialaktionen.** Rückholung Strg+R. Minen (L) und Luftschlag (Strg+A) sind Taktik, keine Bedingung, und in der Engine ohne Wirkung (#3857).

**Stand in der Engine.** *Blockiert*: #3851 (das Tor `c2m3_door` hat keinen Leser, das Wegnetz kennt es nicht; der Stromtrupp "findet nach SS4 keinen Weg", `tools/restta-scripts/c2m3-sieg.txt:1-3`). Probeläufe kommen bis Zustand 5 bzw. 6. Unit-Test `engine/tests/mission/test_c2m3.cpp:74`. **Nicht belegt:** Schaden der Sprengung.

### C2M4 "Young Pioneers"

Welt `earthish`, Sektor 53, Skriptklasse 18.

**Ziel.** Den Sektor von Bugs räumen, Major Munroe und sein Medienteam eskortieren, Siedlern nach Hause helfen, Munroe bis zum Ende am Leben halten ("Summary of Objectives" 1 bis 4).

**Pflichtausrüstung und Zug.** Pflicht: ein Combat Engineer. Ausgeschlossen: Plasma, Nova, MIST, Psychic; Nuke erlaubt. Team bis 12. Gegner: Chariot, Hopper, Tanker, Krieger, Arbeiter. (Zur Pflichtzeile gilt dasselbe wie in C2M2, #3854.)

**Weg** (Teilbericht, `engine/mission/scripts/c2m4.cpp`).
1. 30 s nach dem Sperren der Zone `MDoor` kommt Munroes Schiff; das Team muss höchstens 10 m neben Munroe stehen: Dialog, Munroe und drei Kameraleute gehören dann zum Team (`c2m4.cpp:408-421`, `:371-383`).
2. Ein Pionier an `SS3` repariert den Generator (10 s) (`c2m4.cpp:424-433`, `:539-552`). Das Loch im Flugfeld (`4_2`) muss vor SS1 fallen (`:566-575`).
3. Munroe ≤ 10 m an der Funkstation, dann Sequenz `SS5`, 60 s, Dialog (`c2m4.cpp:451-465`). Solange Munroe in der Funkstation ist, ist er nicht wählbar (`:466-472`).
4. Sechs Höfe mit Baken: ein Soldat des Teams am Knoten `HPadNe` (`HPad1e` bis `HPad6e`) aktiviert die Bake, fünf davon löst der Spieler aus, die Bake von Hof 3 setzt das Skript im Zustand 5 selbst (`c2m4.cpp:481`). Nach 10 s beginnt die Anflugsequenz, mit ihrem Ende gilt das Schiff als gelandet, 2 s später öffnet die Tür; die Siedler laufen selbst ins Haus. Hof 3 zuerst: Munroe höchstens 20 m an der Bake (Dialog SS8) (`c2m4.cpp:215-283`, `:326-349`, `:226-247`). Die Fotostellen der Kameraleute sind nur Kommentare, kein Ziel (`:554-564`).
5. Wellen: 1 (20 s nach Zustand 4), 2 (60 s nach der Funkstation), 3 (nach den Baken); keine Pflicht, Löcher zu zerstören.
6. Zone `RDoor` aktiv nach Dialog SS9; Rückholung rufen; 7 s nach dem Abflug Sieg (`c2m4.cpp:688-696`, `:520-530`).

**Gefahren und Verluste.** Munroe tot, oder der letzte Pionier tot vor der Generatorreparatur: verloren (`c2m4.cpp:579-584`, `:613-622`). **Der Tod von Siedlern und Kameraleuten verliert nicht**; die Locale-Zeile 0x308 ("failed to protect the settlers") liegt vor, das Skript nutzt sie nicht (Kommentar "ORIGINAL", `:585-611`, `c2m4_table.cpp:63-65`).

**Spezialaktionen.** Baken: nur hinlaufen (Marsch, M); Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m4.cpp:198`), kein Lauf. Karten: #3854, #3859 (`c2m4_dome`, `c2m4_ship` ohne Leser: nur Darstellung). **Nicht belegt:** ob die Baken im echten Lauf erreichbar sind.

### C2M5 "Hell's Razor"

Welt `ice2`, Sektor 95, Skriptklasse 19.

**Ziel.** Das eingeschlossene Strike Team finden, zur Berg-Basis Nine Cloud vordringen und Major Bishop bis zur Rückholung am Leben halten ("Summary of Objectives" 1 bis 3).

**Pflichtausrüstung und Zug.** Keine Pflicht. Ausgeschlossen: Plasma, Nova, MIST, Psychic. Team bis 12. Gegner: Chariot, Chamäleon, Hopper, Plasma, Rhino, Tanker, Krieger, Arbeiter.

**Weg** (Teilbericht, `engine/mission/scripts/c2m5.cpp`).
1. Die Gruppe aus Bishop, Sergeant Nixon und vier Soldaten tritt dem Team bei, sobald im Umkreis von 20 m um Bishop kein Bug lebt (`c2m5.cpp:34-40`, `:290-300`).
2. Kette: Soldat an `SS3`, Bishop an `SS4`, danach kein Bug im Umkreis von 10 m um Oberst Schmidt, Bishop an `SS5` (`c2m5.cpp:93-132`, `:282-289`).
3. Vier Krieger greifen an `SWB3`/`SWB4` an, 15 s nach SS5; ein 60-s-Countdown, nach 10 s "Auto Destruction Fail" (`c2m5.cpp:217-233`, `:307-312`, `:342-349`).
4. **Zwei-Schritt-Auswahl:** erst genau zwei Einheiten wählen, darunter Bishop, dann genau einen Soldaten, nicht den Leutnant; dieser Freiwillige geht an `SS5`, wird von der Sequenz erfasst und stirbt (`c2m5.cpp:165-204`, `:120-130`, `:240-246`). Wählen: Linksklick auf die erste Figur, jede weitere mit Umschalttaste.
5. Rückholzone aktiv mit der Ankunft des Freiwilligen; Ruf, alle an Bord, Gegner entfernt, 22 s später Sieg (`c2m5.cpp:122`, `:265-269`, `:316-329`, `:374-379`).

**Gefahren und Verluste.** Weniger als drei Soldaten im Feld vor der Ankunft des Freiwilligen: verloren (Locale 0x318); Bishop tot: verloren (`c2m5.cpp:159-160`).

**Spezialaktionen.** Wahl der Figuren: Klick und Umschalttaste (Route `pick`); Rückholung Strg+R. Die Besprechung deutet Medic und Plasmabomben an; das Skript verlangt sie nicht.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m5.cpp:86`), kein Lauf. #3859 (`c2m5_hud` ohne Leser). **Nicht belegt:** ob der Plasma-Zähler im Original wirkt (er beginnt bei 0, `c2m5.cpp:146-147`).

### C2M6 "Invisible Fist"

Welt `desert`, Sektor 15, Skriptklasse 20.

**Ziel.** Alle Plasma-Bugs des Sektors töten, den Basiskommandanten bei der Räumung des Vorpostens unterstützen, Bishop am Leben halten ("Summary of Objectives" 1 bis 3). Besucher: Bishop.

**Pflichtausrüstung und Zug.** Keine Pflicht. Ausgeschlossen: Plasma, Nova, MIST, Psychic. Combat-Booster-Grenze 14. Team bis 12. Gegner: Chamäleon, Chariot, Plasma, Rhino, Spucker, Tanker, Krieger, Arbeiter. Plasma-Bugs treffen nur mit schwerer Artillerie sinnvoll (Raketen Faktor 5, Gewehre 0,33, `units/st_weaponmods.txt`).

**Weg** (Teilbericht, `engine/mission/scripts/c2m6.cpp`).
1. Alle Plasma-Bugs (Typ 21) töten; der Zähler steht im Zieltext (`c2m6.cpp:41-54`, `:189-199`). Danach Dialog SS3 (`:235-241`).
2. Ein Soldat (nicht Kursov) an `SS4`: der MIST-Soldat Kursov wird sichtbar und tritt nach der Sequenz dem Team bei (`c2m6.cpp:175-179`, `:91-95`, `:274-275`). Er funktioniert nur nach den Plasma-Bugs.
3. 5 s nach dem Kursov-Dialog bricht der Vulkan aus (nur Kamera, kein Schaden); danach lösen Bishop und Kursov, beide höchstens 15 m von `SS5`, Chaplin aus (`c2m6.cpp:345-359`, `:372-382`).
4. Nach SS5: Rückholzone aktiv, Ruf, alle an Bord, 7 s später Sieg (`c2m6.cpp:129-131`, `:285-292`, `:364-367`). Das Ziel "Call for Retrieval" wird nie angezeigt, nach Dialog 5 steht sofort "Go to Retrieval Zone" (`c2m6.cpp:361-363`).

**Gefahren und Verluste.** **Bishop, Chaplin oder Kursov** tot: verloren (Locale 0x324 bis 0x326, `c2m6.cpp:206-219`).

**Spezialaktionen.** Snipe (N) und Tarnung (J) des MIST-Soldaten sind in der Engine ohne Wirkung (#3857); das Skript verlangt sie nicht. Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m6.cpp:88`), kein Lauf. #3859 (`c2m6_hud` ohne Leser; `c2m6_transports` wird gelesen, `engine/mission/sequence_class_table.h:160-162`), #3857.

### C2M7 "CLASSIFIED"

Welt `jungle`, Sektor 01, Skriptklasse 21.

**Ziel.** Colonel Holland verhaften und den Brain Bug beseitigen ("Summary of Objectives" 1 und 2). Besucher: Bishop.

**Pflichtausrüstung und Zug.** Keine Pflicht. MIST ist ab hier frei. Ausgeschlossen: Plasma, Nova, Psychic, Fanggewehr Typ 0. Combat-Booster-Grenze 17. Team bis 17. `[bugs]`: nur Brain Bug; die "Garnison" sind Zombies (Typen 0x87 bis 0x8a).

**Weg** (Teilbericht, `engine/mission/scripts/c2m7.cpp`).
1. Alle Zombies töten (`c2m7.cpp:28-30`, `:50-56`, `:340-353`); danach Dialog SS2.
2. Ein Soldat an `SS3` (nur nach allen Zombies): Karte wird aufgedeckt, nach 25 s öffnen sich die Gehege (`c2m7.cpp:292-301`, `:219-236`). Danach Soldat an `SS4` (nur nach SS3): Holland und das Gehirn fliehen (`:302-311`).
3. Zwei Wege: **(A)** Bishop kommt auf höchstens 60 m an den Punkt `Fight`: Dialog SS8, nach 25 s übernimmt das Gehirn Bishop, beide sterben, nach 10 s ist der Weg frei (`c2m7.cpp:112-125`, `:276-279`, `:369-373`). **(B)** 420 s nach SS4 ohne Kampf: Holland am Flugfeld, Xenophon tötet ihn, die Zone wird aktiv (`:198-206`, `:379-387`). Weg B verlangt, dass Bishop mehr als 60 m von `Fight` bleibt. Das gemeinsame `timer_` wird auch bei den Gehegen und bei SCI zurückgesetzt: die 420 s laufen nicht strikt ab SS4, bei früher SS4 sind es etwa 445 s (`c2m7.cpp:222`, `:288`, `:309`).
4. Rückholzone `RZone` aktiv nach SS7 bzw. `Ds10Out`; die Brücke zerstört ein menschlicher, beweglicher Soldat an `SS5` oder der Tod eines Cherry-Bombers (Knoten `bNode` gesperrt; der Kopfkommentar nennt nur den Bomber, `c2m7.cpp:312`, `:374`) (`c2m7.cpp:103-110`, `:385-393`). Die Wissenschaftler in `Pen2` (Knoten `SCI`, Ziel `DROP`) zu retten ist nicht nötig (`:283-291`).

**Gefahren und Verluste.** Bishop stirbt: nach 5 s verloren (`c2m7.cpp:330-338`, `:247-249`). Der Kopfkommentar `c2m7.h:21` begrenzt das auf die Zeit vor Hollands Tod; der Code prüft aber das Bit `Cleared`, und das setzt nur das Ende der Sequenz SS7 (Weg B, `c2m7.cpp:332`, `:381`). Auf Weg A verliert Bishops Tod daher bis zum Sieg immer. **Nicht belegt:** ob das Original `Cleared` auch auf Weg A setzt. Der Kopf `c2m7.h:1-2` nennt als Welt "ice", `level_table.cpp:75` "jungle".

**Spezialaktionen.** Snipe (N) auf den Brain Bug ist Taktik, kein Skriptziel (#3857). Dog Tags: nichts setzt das Flag 8 am Gefallenen (`docs/anleitung-abgleich.md` Abschnitt 2.1, Nr 13). Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m7.cpp:72`), kein Lauf. #3859 (`c2m7_zombies` ohne Leser). **Nicht belegt:** wie die Rückholzone nach der zerstörten Brücke erreicht wird; ob ruhende Zombies angreifen.

## 5. Kapitel 3

Alle Einsätze von C3M1 bis C3M7 haben leere `[visitors]`, außer C3M5 (Colonel Cheng). Der Tod des Leutnants beendet jeden Einsatz (`engine/mission/controller.cpp:143-150`). Fast alle Skriptmarken der `c3m*`-Skripte haben in der Engine keinen Leser (#3859); sie sind für die Siegketten Darstellung, mit den je Einsatz genannten Ausnahmen. Für C3M1 bis C3M7 gibt es keine Abnahmeskripte, keiner der Einsätze ist im echten Lauf gewonnen.

### C3M1 "Recovery"

Welt `desert`, Sektor 12 (`missions/c3m1/missiontext.eng`, "Operation: Recovery"), Skriptklasse 22 (`engine/mission/level_table.cpp:76`).

**Ziel.** Mit einer Nova-Bombe die Tunnelwand sprengen, Sergeant Peatree finden, alle 20 Zombie-Trooper töten, von jedem die Erkennungsmarke einsammeln und mit dem ganzen Team samt Peatree in die Rückholzone gehen. Die Besprechung nennt davon nur Sprengung, Untersuchung und "Minimise casualties" (`missions/c3m1/missiontext.eng`, "Summary of Objectives"); Peatree und die Zombies verlangt erst das Skript (`engine/mission/scripts/c3m1.h:23-39`, `c3m1.cpp:188-261`).

**Pflichtausrüstung und Zug.**
- Pflicht: eine Nova-Bombe (`missions/c3m1/interface.txt` `[mandatory]`); mehr als eine gibt es nicht (Höchstzahl in `[tech]` ebenfalls 1). Ausgeschlossen: Nuke Launcher, Fanggewehr Typ 1, Psychic. Plasma-Waffen und Nova sind ab diesem Einsatz frei.
- Team bis 17 Einheiten (`engine/ui/frontend/frontend_table.cpp:293`). Empfehlung (vermutet, nicht aus den Daten): Scout-Anzüge für die Sicht im Tunnel, Raketenwerfer für die Wanzenlöcher.
- Gegner: 20 Zombie-Trooper (5 + 8 + 4 + 3 Einheiten der Typen 135 bis 138 in `placement.txt`), ein Brain Bug; sonst kommen Larven und Krieger aus 15 Wanzenlöchern der Dateien `bh_1_*` sowie `bh_2_*` und `bh_b_1` (Spucker und Cherrybomber stehen nicht in `[bugs]`, kommen aber aus `bh_b_1`).

**Weg.**
1. Landung und Intro-Sequenz abwarten (Eingabe erst danach); das Skript wechselt nach dem Ende der Sequenz selbst weiter (`c3m1.cpp:69-72`, `:196-205`).
2. Die Nova-Bombe legen: Waffe in die Hand nehmen (Waffenknopf) und den Angriffsbefehl geben; der Ort der Bombe ist die Lage des Trägers beim Legen, der Zünder läuft 5 s (`engine/game/nova_bomb.h:15-16`, `:50`, `nova_bomb.cpp:60`). Der Träger muss weniger als 30 m von der Marke SS1 stehen (Lage `(932, 52)`), der Blast-Punkt liegt 25 m davon entfernt, ein Wurf dort passt (`c3m1.cpp:106-119`). Vor dem Ende des Intros gilt die Bombe nicht.
3. Das erste Wanzenloch zerstören (nach der Sprengung wird das Loch der Datei-id 2 geweckt; Auslöser ist die Zerstörung irgendeines Lochs, `c3m1.cpp:88-90`, `:211-214`). 4 s danach kommt der Hinweis auf Peatree, 22 s später das nächste Ziel (`c3m1_table.cpp:30`).
4. Eine Einheit des Zugs an den Knoten `SgtPea` schicken `(892, 757)`: die Peatree-Sequenz läuft, danach 20 s Pause; am Ende der Sequenz werden alle 20 Zombies geweckt, Peatree schließt sich dem Strike Team an (`c3m1.cpp:75-80`, `:129-154`, `:222-227`).
5. Alle 20 Zombies töten. Jeder hinterlässt an seiner Todesstelle eine Erkennungsmarke; jede lebende menschliche Einheit näher als 3 m sammelt sie ein, einen Befehl zum Aufnehmen gibt es nicht (`c3m1.cpp:91-97`, `:285-299`, `c3m1_table.cpp:33`). Beim 20. Einsammeln wird die Rückholzone `RZone` `(196, 883)` aktiv (`c3m1.cpp:235-247`); sie liegt rund 700 m von Peatrees Knoten entfernt.
6. Mit dem ganzen Team einschließlich Peatree in die Zone gehen: sie hat den Schalter "Einsteigen beim Betreten", ein Ruf ist nicht nötig (`c3m1.cpp:44`). Sieg, sobald niemand mehr im Feld ist (`:248-257`).

**Gefahren und Verluste.**
- Peatree stirbt: sofort verloren (`c3m1.cpp:98-102`).
- Eine Bombe, die 30 m oder weiter von SS1 gezündet wird: sofort verloren (`:106-114`). Eine Bombe vor dem Ende des Intros näher als 30 m ist verbraucht, löst aber nichts aus, und es gibt keine zweite (`:115`, Test `engine/tests/mission/test_c3m1.cpp:163-166`).
- Niemand mehr im Feld vor Zustand 12: nach 10 s verloren (`c3m1.cpp:173-185`, `c3m1_table.cpp:34`).
- Tod des Leutnants beendet jeden Einsatz (`engine/mission/controller.cpp:143-150`).
- Die Zombies sind bis zum Ende der Peatree-Sequenz schlafend und unverwundbar; vorher auf sie zu schießen bringt nichts (`c3m1.cpp:39-43`).

**Spezialaktionen.** Nova-Bombe: Waffenknopf, dann Angriff (Taste A). Marken einsammeln: nur Hinlaufen (Marsch, Taste M). Beide Eingaben laufen in der Engine; die Bombe aber nicht (siehe Stand).

**Stand in der Engine.** *Blockiert* (keine Karte in der Liste dieses Dokuments): Der Sieg ist nur im Unit-Test belegt (`engine/tests/mission/test_c3m1.cpp:94-148`). Das System, das das Ereignis `NovaBomb` erzeugt (`engine/game/nova_bomb.cpp`), wird nur in Tests angelegt, nicht in `engine/app`; im echten Lauf bleibt Zustand 3 darum stehen (`docs/autopilot.md` Abschnitt 14). Dazu #3854 (die Bombe verteilt `equip_mandatory` dem Leutnant, im Original wählt der Spieler sie), #3855 (Erfahrung). Ein Abnahmeskript `tools/restta-scripts/c3m1-sieg.txt` gibt es nicht, ein echter Lauf wurde nicht gefahren.

**Nicht belegt.** Ob Peatrees Knoten und die Zombies im echten Lauf über das Wegnetz erreichbar sind (die Kanten um den Hügel `Hill` sind bis zur Sprengung gesperrt); ob die Intro-Sequenz im echten Lauf endet; wie viele Löcher die Engine aus den Dateien tatsächlich anlegt (`bh_1_6` fehlt).

### C3M2 "Heaven's Gate"

Welt `ice2`, Sektor 01 (`missions/c3m2/missiontext.eng`), Skriptklasse 23 (`engine/mission/level_table.cpp:77`).

**Ziel.** Die Inselkette von Bugs räumen und mit der Rückholung abfliegen. Die Besprechung nennt: alle Spinnentiere der Inselkette beseitigen und das Eiergelege mit einer Nuke zerstören, dazu "Do not destroy any of the temples!". Das Skript verlangt weniger: alle Eier des Typs 33 und alle Bugs der Computerseite sind tot, ausgenommen Hopper und Chamäleons; ein Waffenbezug (Nuke) und ein Schutz der Tempel kommen im Skript nicht vor (`engine/mission/scripts/c3m2.cpp:227-234`, `:264-276`).

**Pflichtausrüstung und Zug.**
- Pflicht: ein Nuke Launcher; ausgeschlossen: Nova-Bombe, Psychic. Plasma-Waffen sind frei. Die Nuke braucht Stufe 10 (Abschnitt 1.1), Karte #3855.
- Team bis 18 Einheiten (`frontend_table.cpp:294`).
- Gegner: 44 Bugs in `placement.txt` (17 Krieger, 8 Arbeiter, 6 Chariots, 6 Rhinos, 4 Spucker, 3 Brain Bugs), dazu das Eiergelege bei (430, 569); sie stehen auf allen vier Inseln. Alle drei Brain Bugs und das Gelege liegen auf der Mittelinsel (Brain Bugs bei (588, 554), (491, 474), (563, 590)). Ein einziges Wanzenloch (`bh_1_1`, mit Hoppern und Cherrybombern) liegt dort auf (437, 574).

**Weg.**
1. Landung (Sequenz `c3m2_dropship`), dann Zielzeile (`c3m2.cpp:36-47`, `:217-226`).
2. Alle Bugs der Computerseite und alle Eier töten, auch die nachgelieferten. Das Skript füllt jeden Tod nahe `TEMP1`, `ISLE2` oder `TEMP3` in eine Liste und lässt die Insel des letzten Todes alle 1 bis 11 s einen Bug nachliefern, solange der Brain Bug dieser Insel lebt (`c3m2.cpp:123-140`, `:163-204`). Die Brain Bugs zuerst zu töten beendet den Nachschub.
3. Wird ein Ei zerstört, bekommt das Wanzenloch der Mittelinsel die Nachricht "deaktivieren" (`c3m2.cpp:74`).
4. Tempel (`TEMP1` bei (198, 843), `TEMP2` (833, 843), `TEMP3` (202, 183)) betreten: Gong, Flammen und Leuchten der Transportsteine; für den Sieg ist das nicht verlangt (`c3m2.cpp:95-111`).
5. Sind alle Eier und Bugs tot: Rückholzone `RZone` `(595, 570)` auf der Mittelinsel aktiv (`c3m2.cpp:227-234`); Rückholung rufen (Leutnant höchstens 40 m von der Zone, Zone leer), das ganze Team einsteigen lassen; Sieg nach der Abflug-Sequenz (`c3m2.cpp:235-255`).

**Gefahren und Verluste.** Keine eigene Niederlage im Skript (`c3m2.h:33`); es gibt keine Zeitgrenze und keinen Verlust bei zerstörtem Tempel. Es bleibt der Tod des Leutnants.

**Spezialaktionen.** Rückholung: Strg+R. Luftschlag oder Nuke auf das Gelege sind Taktik, nicht Bedingung (Strg+A hat in der Engine keine Wirkung, Karte #3857).

**Stand in der Engine.** *Blockiert, Blocker vermutet* (#3853): Das Versetzen über Transportsteine fehlt (`c3m2.cpp:102`, `:113-119`; "TelePort Gate" ist nur ein Kartenobjekt, `engine/mission/units.cpp:119`). Weil Bugs auf allen vier Inseln stehen, wäre der Sieg ohne Versetzen unmöglich, falls die Inseln im Wegnetz nicht verbunden sind (nicht geprüft). Sieg nur im Unit-Test (`engine/tests/mission/test_c3m2.cpp:68-98`). Dazu #3854 (Nuke-Pflicht), #3855, #3859. Kein Abnahmeskript.

**Nicht belegt.** Ob die Inseln im Wegnetz verbunden sind; wie das Original die Steine auswertet; welcher Brain Bug zu welcher Insel gehört (das Skript nimmt die Reihenfolge der Einheitenliste).

### C3M3 "Mindsnare"

Welt `jungle`, Sektor 08 (`missions/c3m3/missiontext.eng`), Skriptklasse 24 (`engine/mission/level_table.cpp:78`).

**Ziel.** Colonel Cheng bis zum Ende am Leben halten, die Akademie-Schüler mit einem Lastwagen zur Abholzone bringen und das Team vor Ablauf einer Zeitgrenze über die Rückholung ausfliegen. Die Besprechung nennt: alle Spinnentiere töten, das Eiergelege mit einer Nuke zerstören, Cheng bis zur Rückholung schützen. Das Skript verlangt kein Töten aller Bugs, nur ein zerstörtes Eiergelege, und fügt Schüler und Lastwagen hinzu (`engine/mission/scripts/c3m3.h:15-23`, `c3m3.cpp:473-575`).

**Pflichtausrüstung und Zug.**
- Pflicht: ein Nuke Launcher; ausgeschlossen: Nova-Bombe, Psychic. Raketenwerfer sind Empfehlung (vermutet).
- Team bis 18 Einheiten (`frontend_table.cpp:295`).
- Gegner: 30 Krieger, 11 Larven, 8 Cherrybomber, 6 Rhinos (bei (255-286, 300-334)), 4 Chamäleons, 2 Brain Bugs ((996, 514) und (79, 320)), 2 Eiergelege ((79, 331) und (956, 821)); Wanzenlöcher teils schlafend (Datei-id 2, 3, 4). Das Skript legt außerdem Cheng (bei (987, 281)), fünf Techniker, sieben Schüler (bei (319-337, 702-705)) und einen Lastwagen (bei (274, 651)) selbst an (`c3m3.cpp:130-168`).

**Weg** (Phasen des Skripts, Zeiten in Sekunden).
1. Landung (Sequenz), dann Cheng finden: eine Einheit des Zugs betritt `SS1` `(981, 278)`; Dialog, Cheng senkt seinen Schild (`c3m3.cpp:241-243`, `:596-604`).
2. Zu den Eiern: Sobald irgendein Eiergelege zerstört wird (eines der beiden genügt; die Nuke trifft das Gelege bei (79, 331) neben einem Brain Bug), kommt 6 s später der Dialog SS4 (`c3m3.cpp:254-259`, `:481-483`). Dazwischen löst Chengs Weg über Knoten Dialoge aus (SS2 Chamäleons, SS3 Nashörner).
3. Eisturz: Cheng betritt `SS5` `(322, 523)` oder 330 s nach SS4 kommt der Dialog SS5; Cheng an `SS6` `(743, 675)` oder 30 s nach SS5 der Dialog SS6; danach stürzt ein Gelege ein (Einschlag rund 1,8 s nach dem Dialogende), 5 s später Dialog SS7 und eine zweite Lochwelle; danach werden die Schüler geweckt (`c3m3.cpp:232-235`, `:484-489`, `:375-391`, `:634-647`, `:910-923`).
4. Zur Akademie: Cheng betritt `SS8` `(329, 797)`, Dialog SS8, danach ein neues Ziel (`c3m3.cpp:236-237`, `:648-655`).
5. Schüler und Lastwagen: Der Lastwagen fährt 1 s nach dem Akademie-Ereignis los; am Abholpunkt steigen die Schüler im Sekundentakt ein (wer höchstens 3 m vom Heck steht). Sind alle sieben eingestiegen und die Schülerzone `SDoor` `(82, 862)` gesperrt, steuert der Spieler den Lastwagen mit dem Sonderbefehl Truck (an und aus); an den Schülerlöchern kommen Wellen 5 s, 4 s und 5 s später (`c3m3.cpp:208-212`, `:490-524`, `:752-785`, `:809-823`). Der Lastwagen muss in die Zone fahren, dann kommt das Schülerboot (`:340-348`, `:523-524`).
6. Rückholung: Nach dem Abflug des Schülerboots (Dialog SS10A) wird die Zone `RDoor` `(112, 940)` aktiv; der Leutnant ruft (höchstens 40 m von der Zone, Zone leer). 9 s später beginnt ein Nova-Countdown von 126 s. Währenddessen öffnen sich Löcher an den Rückholpunkten (bei 110 s, 105 s, 45 s Restzeit), bei 40 s Restzeit startet die Landesequenz des Boots, alle Teammitglieder müssen vor Ablauf in der Zone sein; 8 s nach dem Abflug des Boots Sieg (`c3m3.cpp:537-550`, `:844-908`, `c3m3_table.cpp:65`).
7. Nebenziel Techniker: eine Einheit (nicht Cheng) betritt `SS11` `(282, 369)` nach SS3; die Techniker erwachen, 80 s später ist die Techniker-Zone aktiv. Nicht für den Sieg nötig (`c3m3.cpp:243-246`, `:442-453`, `:556-573`).

**Gefahren und Verluste.**
- Cheng stirbt: sofort verloren (`c3m3.cpp:271-273`, `:295-300`).
- Der Lastwagen wird zerstört (bis zur Fahrt zur Zone ist er unverwundbar) oder alle sieben Schüler sterben: sofort verloren (`c3m3.cpp:274-288`, `:167`, `:793`).
- Der Nova-Countdown läuft ab, bevor das Rückholboot abgeflogen ist: verloren (`c3m3.cpp:889-908`).
- Tod des Leutnants beendet jeden Einsatz.
- Stirbt der letzte wartende Schüler, nachdem alle anderen eingestiegen sind, wird "alle eingestiegen" nie gesetzt; der Lastwagen fährt dann nie los (Stillstand ohne Zeitlimit, `c3m3.h:23`, `c3m3.cpp:283-288`).
- Cheng ist ein Terraner in der Zone: er zählt dort als belegt (vermutet, `engine/mission/retrieval.h:8-14`).

**Spezialaktionen.** Lastwagen anhalten und fahren lassen: der Truck-Knopf der Befehlsleiste (Sonderbefehl 0x92b, keine Taste); Rückholung: Strg+R. Nuke: Waffenknopf, dann Angriff (Taste A) auf das Gelege.

**Stand in der Engine.** *Nur Unit-Test*: Sieg und Niederlagen im Unit-Test belegt (`engine/tests/mission/test_c3m3.cpp:164-217`), Techniker-Rettung ebenfalls (`:219-246`); ein echter Lauf ist nicht gefahren. Überholt ist "nicht gewinnbar": das Skript liest den Truck-Sonderbefehl (`c3m3.cpp:208-212`) und setzt den HUD-Modus über `HudSpecialMode` um (`engine/app/mission_systems.cpp:781-784`). Karten: #3854 (Nuke-Pflicht), #3855, #3859 (die Marken `c3m3_eggfall`, `c3m3_nova`, `c3m3_icon`, `c3m3_psi` haben keinen Leser, sie sind nur Darstellung; `c3m3_hole` wird gelesen, `engine/mission/bugholes.cpp:881-882`). Es fehlen Schaden und Umwerfen durch den Eisturz und die Nova-Explosion (nur Marke, `c3m3.h:33-34`).

**Nicht belegt.** Wie Cheng zu den Knoten SS2, SS3, SS5, SS6, SS8 gelangt (im Skript steht kein Befehl an ihn; er ist nicht im Strike Team, `test_c3m3.cpp:152`); ob der Lastwagen im echten Lauf bis zur Zone fahren kann; ob das Team vor Ablauf der 126 s in die Zone passt.

### C3M4 "Xenocide I"

Welt `klendathu`, Sektor 116, Skriptklasse 25 (`missions/c3m4/missiontext.eng`).

**Ziel.** Alle Plasma-Bugs töten, Colonel Cheng zur Kartenmitte begleiten, den Consort-Bug führen lassen und Cheng bis zum Ende am Leben halten. Das Skript endet mit einer Kamerafahrt, nicht mit einer Rückholung (`engine/mission/scripts/c3m4.h:12-22`, `c3m4.cpp:226-260`).

**Pflichtausrüstung und Zug.** Keine Pflicht; ausgeschlossen nur die Nova-Bombe, Psychic ist ab hier frei. Team bis 18. Gegner: **6 Plasma-Bugs** bei (566, 977), (920, 1049), (1075, 190), (564, 305), (229, 249), (973, 872), 8 Consorts (x 423 bis 756, y 538 bis 760), 20 Rhinos, 2 Brain Bugs bei (955, 985) und (1136, 287); 14 Löcher mit Royal Warriors (`placement.txt`, `bh_*.txt`).

**Weg.**
1. Landung, nach 5 s Dialog SS1 mit dem Zähler der Plasma-Bugs (`c3m4.cpp:229-277`).
2. Alle sechs Plasma-Bugs töten (die Zahl wird beim Anlegen gelesen). 3 s später Dialog SS2; danach landet Chengs Schiff am Knoten `RZone` `(210, 1187)`, die Begleiter wachen auf (`c3m4.cpp:126-135`, `:237-241`, `:286-292`).
3. Cheng wird geweckt (`mission::WakeSystem`), Dialog SS5. Cheng muss einen Knoten `SS3` betreten (sieben liegen über die Karte verteilt): Dialog SS3, Beginn des Consort-Kampfs (`c3m4.cpp:81-84`, `:177-181`, `:297-301`).
4. Der Kampf: Das Skript sorgt für mindestens 6 Consorts (Nachschub bis 9, alle 20 s aus den Löchern der Datei-id 5) und schickt drei als kämpfend. Bleibt genau **ein** Consort übrig, ist er der Sieger, geht zur Rampe `(1071, 195)` und löst bei höchstens 8 m "am Ziel" aus (`c3m4.cpp:143-151`, `:201-222`).
5. Steht Cheng dann höchstens 20 m von der Rampe: Dialog SS4, Kamerafahrt, 8 s später Sieg (`c3m4.cpp:245-256`, `:309-319`).

**Gefahren und Verluste.** Cheng stirbt: sofort verloren. Nach Kampfbeginn leben keine Consorts mehr (auch kurz vor dem Sieg): verloren (`c3m4.cpp:121-125`, `:141-146`). Keine Zeitgrenze. Plasma-Bugs sind nur mit Artillerie sinnvoll zu töten (Raketen Faktor 5, `units/st_weaponmods.txt`).

**Spezialaktionen.** MIST-Snipe (N) und Psychic stehen frei, sind aber ohne Wirkung (#3857); die Brain Bugs sind keine Bedingung.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c3m4.cpp:95-135`), gewinnbar im echten Lauf nur durch gezieltes Abschießen: **die Consorts kämpfen nicht gegeneinander** (#3856, `c3m4.h:26-30`), das Auto-Feuer der Soldaten trifft Consorts (`engine/game/weapons.h:11-15`). Dazu #3858 (Sprung der Royal Warriors), #3859 (`c3m4_consort`, `c3m4_escort` ohne Leser). **Nicht belegt:** wie Cheng im echten Lauf geweckt wird und zur Rampe gelangt; ob die Consorts erreichbar sind.

### C3M5 "Xenocide II"

Welt `klendathu`, Sektor 117, Skriptklasse 26.

**Ziel.** Dem Consort-Bug zu seinem Bau folgen, Cheng schützen, den Consort dort töten und zurückholen lassen (`engine/mission/scripts/c3m5.h:14-24`). Besucher: Colonel Cheng.

**Pflichtausrüstung und Zug.** Keine Pflicht; nur die Nova-Bombe ausgeschlossen. Team bis 18. Gegner: ein Consort bei (160, 1118), vier Plasma-Bugs bei (728, 336), (927, 741), (560, 1020), (382, 818); Löcher `bh_1_1` bis `bh_1_3`, `bh_4`, Königinbau `bh_c_1`, `bh_c_2`.

**Weg.**
1. Intro, Dialog SS1; danach geht der Consort zum Bau `c_1` bei (1036, 201) (in der Engine geradlinig, rund 1270 m, ABWEICHUNG `c3m5.h:26-28`) (`c3m5.cpp:72-76`, `:119-124`).
2. Zeitgeber: SS2 nach 75 s (oder wenn Cheng einen Bug wahrnimmt), SS3 120 s später, SS4 60 s später, 20 s danach der Nova-Schlag (nur Ton und Marke, ohne Wirkung auf Einheiten) (`c3m5.cpp:180-188`, `c3m5_table.cpp:33-36`).
3. Ist der Consort höchstens 10 m am Bau, erscheinen die Königswachen (Marke `c3m5_lair`, in der Engine nicht umgesetzt). Steht Cheng höchstens 160 m vom Consort: Dialog SS6; 3,25 s später greift der Consort Cheng an (`c3m5.cpp:192-201`, `:246-257`).
4. Den Consort töten (jetzt erlaubt): 5 s später Dialog SS7, danach Rückholzone `RZone` `(1177, 162)` aktiv (`c3m5.cpp:202`, `:258-262`).
5. Rückholung rufen (Leutnant höchstens 40 m), alle an Bord, 8 s nach Beginn des Abflugs Sieg (`c3m5.cpp:209-212`, `:281-285`).

**Gefahren und Verluste.** Cheng tot: sofort verloren. **Der Consort stirbt vor SS6:** verloren (`c3m5.cpp:91-104`). Soldaten ohne Auftrag zielen auf den nächsten Gegner, der Consort ist also Ziel des Autofeuers (`engine/game/weapons.h:11-14`): Abstand halten oder Verhalten Stealth (V) und Folgen-Befehl nutzen. Keine Zeitgrenze.

**Spezialaktionen.** Folgen: der Befehl `order follow` des Autopiloten; Verhalten V; Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c3m5.cpp:75-133`), kein Lauf. #3859 (`c3m5_lair`, `c3m5_stampede`, `c3m5_nova`, `c3m5_air`, `c3m5_stealth` ohne Leser). **Nicht belegt:** wie Cheng mitläuft, ob das Team den Consort einholen kann, Länge der Rückholsequenzen.

### C3M6 "Xenocide III"

Welt `klendathu`, Sektor 105, Skriptklasse 27.

**Ziel.** Alle Plasma- und Brain-Bugs innerhalb von 600 s töten und sich bei Major Reid in der Strike Base melden (`engine/mission/scripts/c3m6.h:12-18`, `c3m6.cpp:131-153`).

**Pflichtausrüstung und Zug.** Keine Pflicht; nur die Nova-Bombe ausgeschlossen; bis 3 Spezialistenplätze (vermutet). Team bis 18. Gegner: **7 Plasma-Bugs** bei (458, 200), (1052, 659), (1001, 1058), (704, 1009), (453, 893), (188, 798), (192, 370) und **4 Brain Bugs** bei (197, 967), (1036, 1128), (1150, 251), (117, 201), dazu 41 Larven, 5 Krieger; 15 Löcher (Royal Warriors). Zwei Tanker legt das Skript selbst an, sie zählen nicht (`c3m6.cpp:33-43`).

**Weg.**
1. Landung, nach dem Ende der Sequenz `ss1` beginnt die Uhr von **600 s**; Abschüsse davor zählen (`c3m6.cpp:72-80`, `c3m6_table.cpp:91`). Das Team teilen (zwei Trupps mit `Alt+Ziffer`, Auswahl mit der Ziffer) und die elf Bugs jagen.
2. Sind Plasma- und Brain-Bugs bei null: Uhr aus, Tor `MAJOR` offen, Kuppel fällt (`c3m6.cpp:115-142`).
3. Eine Einheit des Zugs an `B1` `(1087, 120)`, `B2` `(1086, 108)` oder `B3` `(1087, 97)` (Basis im Südosten, rund (1058, 110)): die Basissoldaten treten an, Sequenz `ss5` mit dem Major (`c3m6.cpp:67-70`, `:145-153`).
4. Ende des Dialogs des Majors: Sieg (`c3m6.cpp:90-95`). Keine Rückholung.

**Gefahren und Verluste.** Die Uhr läuft ab, solange noch ein Plasma- oder Brain-Bug lebt: verloren (`c3m6.cpp:107-112`). Sonst nur der Tod des Leutnants.

**Spezialaktionen.** Trupps: Alt+Ziffer speichert, Ziffer wählt. Snipe und Nuke sind Taktik; die Nuke ist hier erlaubt, ihr Einsatz gegen Plasma-Bugs (Faktor 10) passt zu den Werten.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c3m6.cpp:59-90`), kein Lauf. #3859 (`c3m6_dome`, `c3m6_timer`, `c3m6_count`, `c3m6_icon`, `c3m6_plasma` ohne Leser). **Nicht belegt:** ob alle 11 Bugs im echten Lauf in 600 s erreichbar sind.

### C3M7 "Xenocide IV"

Welt `klendathu`, Sektor 231, Skriptklasse 28.

**Ziel.** Sechs Nova-Bomben an der Königin legen und das ganze Team durch den Teleporter hinausbringen, binnen 3600 s. Im Skript sind es sechs **feste Punkte** mit 7,07 m Toleranz; die Bomben zünden im Einsatz nicht, sie zählen beim Legen (`engine/mission/scripts/c3m7.h:12-20`, `c3m7.cpp:39`, `:150-178`).

**Pflichtausrüstung und Zug.**
- Pflicht: **sechs Nova-Bomben** (bis 18 in `[tech]`); **keine Nuke** (beide Typen ausgeschlossen), kein Fanggewehr Typ 1. Zielsystem und Fernglas bis 6. Team bis 18 (bis 3 Spezialistenplätze, vermutet).
- Ohne Reserve verliert jede Bombe, die weiter als 7,07 m vom Punkt gelegt wird, den Einsatz; mehr als sechs mitzunehmen ist möglich (Höchstzahl 18; ob die Ausrüstung das zulässt, ist nicht geprüft). Die Pflichtzeile verteilt die Engine dem Leutnant (#3854).
- Gegner: 6 Brain Bugs, 25 Chamäleons, 6 Consorts, 27 Larven, 17 Royal Warriors, 5 Rhinos, 11 Zombies, 26 Löcher (`placement.txt`, `bh_*.txt`); sechs Depots.

**Weg.**
1. Intro; danach Zieltext und der Countdown von **3600 s** (`c3m7.cpp:68-77`). Jeder Brain Bug weckt die Löcher seiner Datei-id, wenn ein Mensch im Umkreis von 100 m ist, höchstens einer je 45 s: Brain Bugs bei (1168, 166), (846, 169), (389, 254), (45, 1016), (805, 1236), (769, 440) (`c3m7.cpp:209-232`, `c3m7_table.cpp:32-37`). Sie sind keine Siegbedingung.
2. Knoten `SS2` `(615, 587)`: Dialog; `SS3` (z. B. (790, 814), (826, 866), (808, 1009)): die Königin erwacht, die Markierungen der Bombenpunkte erscheinen (`c3m7.cpp:123-139`).
3. Die Bomben legen: Waffe (Nova-Bombe) in die Hand, Angriffsbefehl; der Träger steht dabei höchstens 7,07 m (im Raum) von einem der Punkte P0 (495, 1019), P1 (593, 983), P2 (518, 968), P3 (469, 977), P4 (448, 928), P5 (672, 972) (`engine/game/nova_bomb.h:15-16`, `c3m7_table.cpp:26-38`). Die Punkte liegen mindestens 50 m auseinander, eine Bombe belegt höchstens einen.
4. Sind alle sechs Punkte belegt: Rückholzone `RZone` `(287, 1012)` aktiv; das Team läuft hinein, ein Ruf ist nicht nötig; ist niemand mehr im Feld, folgt im nächsten Bild der Sieg (`c3m7.cpp:41`, `:163-168`, `:201`, `:234-236`).

**Gefahren und Verluste.** Der Countdown von 3600 s läuft ab: verloren (`c3m7.cpp:243-248`). **Weniger unbenutzte Bomben im Trupp als offene Punkte:** sofort verloren, geprüft nach jeder gelegten Bombe und nach dem Tod jedes Terraners; stirbt ein Träger, gehen seine ungenutzten Bomben ab (`c3m7.cpp:111-116`, `:175-187`, `test_c3m7.cpp:132-169`). Im Original prüft der Tod "übrige Bomben < 6" (`c3m7.h:22-25`).

**Spezialaktionen.** Nova-Bombe: Waffenknopf, dann Angriff (Taste A). Scout-Anzug mit Licht (I) und Snooper sind in der Engine ohne Wirkung. Medic, Combat Engineer und MIST sind frei; Heilen (H) hat keine Wirkung (#3857).

**Stand in der Engine.** *Blockiert* (keine Karte in dieser Liste): Der Sieg ist nur im Unit-Test belegt (`engine/tests/mission/test_c3m7.cpp:86-169`). `NovaBombSystem` wird nur in Tests angelegt, nicht in `engine/app`; im echten Lauf entsteht kein Ereignis `NovaBomb`, keine Bombe wird gezählt (`docs/autopilot.md` Abschnitt 14). Dazu #3854, #3859 (`c3m7_queen`, `c3m7_swarm`, `c3m7_marker`, `c3m7_timer` ohne Leser). Fehlen: Königin (Modell, Animation), Teleportereffekt, Zünden um Mitternacht (das gehört zu ENDGAME). **Nicht belegt:** wo die Königin im Einsatz steht (kein Objekt in `placement.txt`, der Knoten `QUEEN` liegt bei (515, 859)); ob Träger im echten Lauf die 7,07 m (mit Höhe) erreichen; ob die Bomben im Original gleichzeitig zünden.

## 6. ENDGAME

Eintrag 24 der Leveltabelle, Welt `queen_dead` (`engine/mission/level_table.cpp:83`). `missions/endgame` enthält nur `bh_h_1.txt`, `bstarnetwork.txt` (7 Knoten) und `missiontext.eng`; `[objectives]`, `[briefing]` und `[debriefing]` sind leer, `[story]` ist der Schlusstext mit `[time]` "05:30 January 1st 2372", also nach C3M7 ("22:50 December 31st 2371"). Ein Spielerweg ist das nicht: die Übersicht zeigt Story und Zeit und startet den Einsatz ohne Besprechung.

**Ablauf** (`engine/mission/scripts/endgame.h`, am Handler 0x4ecc50 der Exe gelesen): die Endsequenz `export/sse/theend/endseq.sse` (Landungsschiffe und Jäger über der Karte `queen_dead`, 398400 Einheiten, rund 83 s bei 4800 je Sekunde), dann eine Namensliste über einer Kreisfahrt der Kamera, der Schlusstext und der Sieg; danach geht die Wurzel ins Hauptmenü, weil ENDGAME der letzte Eintrag der Leveltabelle ist. Esc beendet den Abspann früher. Der Spieler gibt keine Befehle.

**Stand in der Engine.** Als Skript umgesetzt (`engine/mission/scripts/endgame.h`, Commits zu #3547). Die Namen der Mitwirkenden stehen nur in der Exe und nicht im Repo; die Engine zeichnet Überschriften und Schlusstext, die Namenszeilen bleiben leer (ABWEICHUNG im Kopf von `endgame.h`). Der Abspann ist **kein Film**: die Videotabelle der Exe kennt drei AVIs (Hasbro-Logo, Bluetongue-Logo, Intro; `engine/video/video_table.cpp:16-20`), im Ordner `fmv/` liegen genau diese. Die Route `22_ende` (Lücke bis C3M7 gespielt wird) und der Abschnitt ENDGAME in `docs/engine.md` gehören zu dieser Arbeit; für dieses Dokument sind sie nicht nachgelesen. Keine Karte in der Liste dieses Dokuments.

## 7. Verweise

- `docs/autopilot.md`: die Routen des Autopiloten (Abschnitt 11 ff.) sind die maschinengeprüfte Fassung des Wegs, soweit die Engine ihn spielen kann; die Spezialaktionen mit Tasten stehen dort in Abschnitt 14.
- `docs/anleitung-abgleich.md`: der Abgleich einer veröffentlichten Komplettlösung von 2001 mit der Engine, die priorisierte Liste "Was die Engine vom Spiel unterscheidet" und die Karten.
- `docs/engine.md`: Messreihen und Befunde je Einsatz (Abschnitte "Offen nach Welle 9", "Welle 10 Integration", "C1M6 und C1M7 nach der Integration").
