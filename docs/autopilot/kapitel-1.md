# Autopilot "vom Start bis zum Ende": Routen für Kapitel 1 (Abschnitt 16)

Teil von [docs/autopilot.md](../autopilot.md). Format und Verben: Abschnitt 9 in [umsetzung.md](umsetzung.md).

## 16. C1M3 und C1M4 ohne Informationshilfen (RST-5640)

`tests/playthrough/03_c1m3.route` und `04_c1m4.route` führen die Strecke bis zur Übersicht vor C1M5. Sie zählen keine Hilfe, der Lauf zählt nur die feste Saat.

Gemessen am 22.12.2026 mit `pwsh -File tools/autopilot.ps1 -Seeds 1-13 -To 04` (Release, kopflos): **13 von 13 Saaten** bis zur Übersicht vor C1M5, je Lauf 35 bis 62 s Wanduhr. Darunter 9 und 12, mit denen das Debug-Skript `kampagne-c1-sieg.txt` C1M4 verlor.

### C1M3 "Bughouse II"

Die Plasma-Bugs stehen still (ihre Lage ändert sich im ganzen Einsatz nicht), darum trifft ein Rechtsklick auf ihren Weltpunkt. Sie schießen nur bis 15 m. Aus 60 m und mehr gewinnt der Zug nichts: Raketen- und Granatwerfer haben dort keine freie Sicht (`weapons`: `prüfung 0x8`), ein Angriff auf den Boden (`attack X,Y`) trifft den Bug nicht. Aus 12 bis 20 m erledigen ihn die Gewehre mit drei Angriffsklicks.

| Plasma-Bug | Weltpunkt (X,Y,Z) | Halteplatz (`move`) | Drehung der Kamera (Zähler, Summe) |
|---|---|---|---|
| Nordwest | 257.59,835.42,45 | 268,826 | -75 (-75) |
| Nordost | 847.86,223.54,23 | 800,262, dann 836,236 | +313 (238) |
| Nord | 369.08,127.71,42 | 430,140, dann 378,140 | +139 (377, gleich -251) |

Die Zähler folgen wie in Abschnitt 11 aus der Peilung vom Halteplatz zum Ziel (`atan2(dx, dy) * 100`). Dazwischen: die sechs Verwundeten an ihren Plätzen um (500 bis 560, 430 bis 470), zweimal Nachschub am Depot (691,378), weil die Gewehre sonst leer werden.

Rückweg: ab dem letzten Plasma-Bug laufen 210 s. Die Route setzt `behaviour berserk` (der Zug bleibt unterwegs nicht zum Schießen stehen), marschiert auf (170,555) und ruft, sobald der Knopf `command_14` erscheint. Danach zehnmal der Befehl auf die Zonenmitte, weil ein Soldat, der an einem Kameraden lehnt, seinen Auftrag beendet. Der Umweg über das Depot 2 (235,483) aus `c1m3-sieg.txt` ließ die Uhr ablaufen.

### C1M4 "Paradise Lost"

- Die Zielzeile "Locate Munitions Depot" steht schon während der Landung, Befehle nimmt der Einsatz erst rund 900 Ticks später an ("eingabe: gesperrt"). Kein sichtbares Zeichen zeigt den Wechsel, darum `wait 1500`.
- Am Depot (752.4,910.3) erscheint der Knopf `command_13` und startet die Transporter. Der Zug läuft voraus zum Flughafen (383,126) und wartet auf "Go to Retrieval Zone".
- Ruf von (357,138) in Formation 5, Einsteigen in Formation 0 mit fünf Befehlen auf (383.3,126.2). Mehr dürfen es nicht sein: nach dem Ende des Einsatzes kennt die Engine `select` nicht mehr, und das Skript bricht ab.

### Falle: `expect log`

`expect log` wartet auf eine Logzeile und findet auch eine aus einem früheren Einsatz desselben Laufs. "Missionssteuerung: Ausgang gewonnen" steht nach C1M2 schon im Log, ein verlorenes C1M3 wäre damit grün. Die Routen prüfen deshalb "Einsatz beendet: C1M3, gewonnen" bzw. C1M4.

### Pre-Push

`.githooks/pre-push` baut `restta` und fährt `tools/autopilot.ps1 -Seeds 1` über alle Routen, wenn ein Spielordner da ist (`RESTTA_DATA`, sonst die Vorgabe von `tools/check.ps1`). Ein grüner Lauf wird in `.local/autopilot-passed.txt` gemerkt, spätere reine Doku-Änderungen laufen nicht neu.
