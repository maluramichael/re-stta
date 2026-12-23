# Lösungsweg durch die Kampagne: Kapitel 3, ENDGAME, Verweise

Teil von [docs/loesungsweg.md](../loesungsweg.md).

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

**Stand in der Engine.** *Blockiert* (keine Karte in der Liste dieses Dokuments): Der Sieg ist nur im Unit-Test belegt (`engine/tests/mission/test_c3m1.cpp:94-148`). Das System, das das Ereignis `NovaBomb` erzeugt (`engine/game/nova_bomb.cpp`), wird nur in Tests angelegt, nicht in `engine/app`; im echten Lauf bleibt Zustand 3 darum stehen (`docs/autopilot.md` Abschnitt 14). Dazu #3854 (fehlende Bomben ergänzt die Engine beim Einsatzstart, im Original wählt der Spieler sie), #3855 (Erfahrung). Ein Abnahmeskript `tools/restta-scripts/c3m1-sieg.txt` gibt es nicht, ein echter Lauf wurde nicht gefahren.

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

**Spezialaktionen.** Rückholung: Strg+R. Luftschlag oder Nuke auf das Gelege sind Taktik, nicht Bedingung (Strg+A ruft der Leutnant, zwei Schläge je Einsatz).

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

**Spezialaktionen.** MIST-Snipe (N, Zielfernrohr, RST-5681) und Psychic stehen frei, Psychic ist noch ohne Wirkung (#3857); die Brain Bugs sind keine Bedingung.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c3m4.cpp:95-135`), Die Consorts kämpfen gegeneinander (#3856, `docs/engine.md` "C3M4: Kampf der Consorts"), im echten Lauf noch nicht geprüft. Dazu #3858 (Sprung der Royal Warriors), #3859 (`c3m4_escort` ohne Leser). **Nicht belegt:** wie Cheng im echten Lauf geweckt wird und zur Rampe gelangt; ob die Consorts erreichbar sind.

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
- Ohne Reserve verliert jede Bombe, die weiter als 7,07 m vom Punkt gelegt wird, den Einsatz; mehr als sechs mitzunehmen ist möglich (Höchstzahl 18; ob die Ausrüstung das zulässt, ist nicht geprüft). Fehlende Pflichtstücke ergänzt die Engine beim Einsatzstart.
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
