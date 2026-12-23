# Lösungsweg durch die Kampagne: Kapitel 1

Teil von [docs/loesungsweg.md](../loesungsweg.md).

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

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m3-sieg.txt`, Zug der Installation 13 von 13 Saaten, in der Kampagne 12 von 13 (`docs/engine.md` Abschnitte zu Welle 9 und 10); als Route nur mit Spielerverben `tests/playthrough/03_c1m3.route` 13 von 13 Saaten (`docs/autopilot.md` Abschnitt 16). Keine Karte. **Nicht belegt:** welche der sechs Datendateien zu welchem Verwundeten gehört.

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

**Stand in der Engine.** *Gewonnen im Lauf*: Direktstart Saat 1 mit `c1m4-sieg.txt` (9 Soldaten, 0 tot), in der Kampagne (`docs/engine.md`); als Route `tests/playthrough/04_c1m4.route` 13 von 13 Saaten (`docs/autopilot.md` Abschnitt 16). Keine Karte. **Nicht belegt:** wie viele Löcher die Wegnetz-Knoten `2_1` und `T_1` tatsächlich sind.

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

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m5-sieg.txt`, Saaten 1 bis 13: Zug der Installation 13 Siege, Kampagnenzug 13 (Kopf der Datei). Als Route `tests/playthrough/05_c1m5.route` 26 von 26 Saaten (`docs/autopilot.md` Abschnitt 17). #3854: das Fanggewehr verteilt die Engine. **Nicht belegt:** wie lange das Netz hält, ob das Hopperloch im Spiel wirklich unzerstörbar ist.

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

**Stand in der Engine.** *Gewonnen im Lauf*: `c1m6-sieg.txt` im Direktstart 12 von 13 Saaten, in der Kampagne C1M2 bis C1M6 mit den Saaten 1 bis 9 neun von neun (`docs/engine.md` Abschnitt "C1M6 und C1M7 nach der Integration"). Als Route `tests/playthrough/06_c1m6.route` 26 von 26 Saaten (`docs/autopilot.md` Abschnitt 18). Die Route fängt keinen Chariot und besucht weder SS2 noch SS9, der Fang ist im echten Lauf nicht belegt. Offen ohne Karte: Owen steuern (Nachricht 0x277 ohne Wirkung), Rückholboot schwarz. **Nicht belegt:** was 0x277 im Original tut, die Zahl der Bugs je Loch.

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

**Spezialaktionen.** Heilen (H) und Rüstung reparieren (H) wirken in der Engine (#3251: Sanitäter bzw. Combat Engineer auf `s19`/`s20`, Wahl mit `s19down`); die Abnahmeroute nutzt sie noch nicht (RST-4084). Den Luftschlag sperrt die Mission. Der Scheinwerfer (I) schaltet die Lampen der dunklen Einsätze (RST-5835, `docs/engine/lampen.md`); ein Einfluss auf die Sicht der Bugs ist nicht belegt.

**Stand in der Engine.** *Nur Unit-Test* (`engine/tests/mission/test_c1m7.cpp:398-613`), **im echten Lauf nicht gewonnen**: 0 von 13 Saaten bis zum Umbau der Route, danach erreichen im Testrahmen sechs von 13 Saaten (4, 6, 8, 10, 12, 13) die letzte Strecke, keine den Knoten SS8 (`docs/engine.md` C1M7 Punkt 5). Mängel: Soldaten hängen auf der Tunneldecke bei (611, 474), Sonderwaffenträger stehen ohne Sicht hinter dem Team, keine Rüstungswahl. Keine Karte in dieser Liste. **Nicht belegt:** ob DeSilva im Original Teammitglied wird, ob `bh_1_8` Nachschub liefert, wie viele Spucker nach den 40-m-Kreisen noch stehen.
