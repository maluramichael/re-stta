# Lösungsweg durch die Kampagne

Eine Lösung je Einsatz in Spielreihenfolge: Training (optional), C1M2 bis C1M7, C2M1 bis C2M7, C3M1 bis C3M7, ENDGAME. Sie ist aus den Daten der Installation (`missions/<name>/interface.txt`, `placement.txt`, `bh_*.txt`, `missiontext.eng`, `units/st_db_attr.txt`) und den Skripten der Engine (`engine/mission/scripts/`) abgeleitet, nicht aus einer fremden Anleitung (zum Abgleich mit einer veröffentlichten Komplettlösung von 2001 siehe `docs/anleitung-abgleich.md`). Was im Original anders verlaufen könnte, weil die Engine es nicht nachbildet, steht je Einsatz unter "Stand in der Engine".

Stand: `master` bei `598b62e` (09.12.2026). Alle Zeilenangaben sind an diesem Stand gelesen. Pfade ohne Präfix liegen im Repo, Datenpfade (`missions/...`, `units/...`, `locale/...`) im Spielordner. Gewissheit: **belegt** heißt in Datei und Zeile gelesen; **vermutet** ist ein Schluss; **nicht belegt** steht in einem eigenen Absatz je Einsatz. Spieltexte kommen nur als kurzer Beleg.

Die Zeiten der Skripte sind in Sekunden angegeben (30 Ticks je Sekunde). "Knoten" sind benannte Punkte im Wegnetz des Einsatzes (`SS1`, `REP1`, `RZone` ...); ein Skript löst Ziele aus, wenn eine Einheit des Strike Teams (oder die genannte Figur) den Knoten betritt.

## Teile

- [Grundlagen und Training](loesungsweg/grundlagen-training.md): 1. Grundlagen; 2. Training (optional)
- [Kapitel 1](loesungsweg/kapitel-1.md): 3. Kapitel 1
- [Kapitel 2](loesungsweg/kapitel-2.md): 4. Kapitel 2
- [Kapitel 3, ENDGAME, Verweise](loesungsweg/kapitel-3.md): 5. Kapitel 3; 6. ENDGAME; 7. Verweise
