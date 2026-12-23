# Lösungsweg durch die Kampagne: Kapitel 2

Teil von [docs/loesungsweg.md](../loesungsweg.md).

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

**Pflichtausrüstung und Zug.** Pflicht: ein Combat Engineer (`TERRAN_COMBATENG 1`). Ausgeschlossen: Nuke, Plasma, Nova, MIST, Psychic. Team bis 12. Gegner: Chariot, Rhino, Tanker, Krieger, Arbeiter. Kartenhinweis: Die Engine zählt als Pionier jede Einheit vom Typ Combat Engineer oder mit einem solchen Typ in einem Waffenplatz (`engine/mission/scripts/c2m_helpers.cpp:39-43`); den Pionier der Pflichtzeile stellt ein Soldat des Teams, nicht der Leutnant (`tools/restta-scripts/c2m2-sieg.txt`).

**Weg** (Teilbericht, `engine/mission/scripts/c2m2.cpp`).
1. Fünf Bohrtürme `REP1, REP2, REP4, REP3, REP5` reparieren: der Pionier am Knoten startet eine Reparatur von 10 s; eine Reihenfolge erzwingt das Skript nicht (`c2m2.cpp:92`, `:145-159`).
2. Die Brandzonen `FIREn` meiden, solange Turm n brennt: das Skript sendet die Marke `c2m2_burn` mit Schaden 1000 (`c2m2.cpp:125-131`).
3. 24 s nach Beginn der Reparatur an `REP4` läuft die Atomschlag-Sequenz (Eingabesperre), 7 s später der Blitz (`c2m2.cpp:155-158`, `:258-262`).
4. Nach fünf Türmen alle Wanzenlöcher (Typ 34, nicht verborgen) zerstören; Bugs und Brain Bug müssen nicht sterben (`c2m2.cpp:246-253`).
5. Vier eingeschlossene Arbeiter am Knoten `OILW1` retten: ein Soldat am Knoten öffnet den Zaun, die Arbeiter laufen selbst zu `OILW2`. Die Rückholzone wird erst aktiv, wenn keine Arbeiter mehr unterwegs sind; tote Arbeiter zählen als weg (`c2m2.cpp:93-107`, `:198-204`, `:239-245`).
6. Rückholung rufen, alle an Bord, 4 s später Sieg (`c2m2.cpp:227-231`, `:269-286`).

**Gefahren und Verluste.** Der letzte Pionier stirbt, während ein Turm brennt: verloren (Locale 0x2e5, `c2m2.cpp:188-195`).

**Spezialaktionen.** Reparatur: der Pionier am Knoten (keine Taste, die Engine setzt es selbst um); Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m2.cpp:91`); der Probelauf mit dem Leutnant als Pionier reparierte alle fünf Türme (Saaten 2, 3, 4) und verlor danach den Leutnant; mit eigenem Pionier ist nur der erste Turm nachgeprüft (Saat 2). Karten: #3859 (die Brandmarke hat keinen Leser). **Nicht belegt:** Schaden der Brandzone im Original.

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

**Spezialaktionen.** Rückholung Strg+R. Minen (L) und Luftschlag (Strg+A, nur der Leutnant, Vorrat je Einsatz) sind Taktik, keine Bedingung; beide wirken in der Engine.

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

**Spezialaktionen.** Snipe (N) des MIST-Soldaten öffnet das Zielfernrohr (RST-5681), Tarnung (J) macht ihn 30 s lang für die Bugs unsichtbar (RST-5682); das Skript verlangt beides nicht. Rückholung Strg+R.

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

**Spezialaktionen.** Snipe (N, Zielfernrohr, RST-5681) auf den Brain Bug ist Taktik, kein Skriptziel. Gefallene holt ein Sanitäter mit Strg+H binnen 30 s (Medevac, `docs/engine/spielmechanik.md`), sonst sind sie verloren. Rückholung Strg+R.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c2m7.cpp:72`), kein Lauf. #3859 (`c2m7_zombies` ohne Leser). **Nicht belegt:** wie die Rückholzone nach der zerstörten Brücke erreicht wird; ob ruhende Zombies angreifen.
