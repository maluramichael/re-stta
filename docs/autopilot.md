# Autopilot "vom Start bis zum Ende": Lückenanalyse (#3547)

Ziel nach Handbuch 30: ein Lauf vom Programmstart (Launcher, Hauptmenü, Zug anlegen, Besprechung, Einsatzwahl) durch alle Einsätze der Kampagne (C1M1 bis C1M7, Kapitel 2 und 3) bis zum Abspann, **nur mit Befehlen, die ein Spieler hat**. Jede verbliebene Hilfe wird gezählt (`engine/app/help_counter.h`), Ziel null.

Stand der Analyse: `master` bei `7975c38` (Engine, Wellen 1 bis 9 und Vorbereitung Welle 10). Welle 10 liegt noch nicht auf `master` (ihre Integration läuft getrennt); was sie ändert, ist hier **nicht** belegt und steht nur als Abhängigkeit in der Aufgabenliste. Belegt heißt: gelesen in der genannten Datei und Zeile oder in `docs/engine.md`, ein Lauf ist nicht neu gefahren worden (kein Spielstart in dieser Arbeit).

## Teile

- [Lückenanalyse (Abschnitte 1 bis 8)](autopilot/analyse.md): 1. Was heute vorhanden ist; 2. Die Kette vom Programmstart bis zum Abspann; 3. Einsatz für Einsatz; 4. Was an den heutigen Routen gegen Handbuch 30 verstößt oder fehlt; 5. Hilfenzähler; 6. Schaufenster (Handbuch 31); 7. Quellen für den Weg; 8. Aufgabenliste für die nächste Welle (priorisiert)
- [Umsetzung: Routen, Saaten, Verben (Abschnitte 9 bis 15)](autopilot/umsetzung.md): 9. Routenformat und Leser (Aufgabe 1); 10. Saat-Messung (Aufgabe 4); 11. C1M2 ohne Informationshilfen (Aufgabe 2); 12. Kette vom Programmstart (Aufgabe 5); 13. Training (Aufgabe 11); 14. Verben für Spezialaktionen (Aufgabe 6); 15. Ausrüstung als Spielerbefehl (#3251, #3547)
