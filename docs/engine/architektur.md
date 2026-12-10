# Architektur der Engine `restta` (Branch `engine`, #3251)

Stand 30.11.2026, nachgeführt für Welle 3 (Entscheidungen aus Abschnitt 13 eingearbeitet, Nahtstellen aus Welle 2 geschlossen, Korrekturen an den Spezifikationen in Abschnitt 16) und am 2.12.2026 für Welle 4 (Header der Oberfläche, der Leveltabelle, des Typkatalogs und des Tonsystems eingefroren, Nahtstellen aus Welle 3 geschlossen, Entscheidungen 13.6 bis 13.8 vom Orchestrator gesetzt, Befunde aus Welle 3 in Abschnitt 16) und am 2.12.2026 für Welle 5 (Header für Einsatz, Welt, Kamera, Terrain und Zeichenschnittstelle eingefroren, Terrain über einen eigenen GL-Teil, Nahtstellen aus Welle 4 geschlossen, Entscheidung 13.9 vom Orchestrator gesetzt, Befunde aus Welle 4 in Abschnitt 16) und am 3.12.2026 für Welle 6 (Header für Laufzeiteinheiten, Ereignisse, Befehle und Missionsskripte eingefroren, Ergänzungen an Einsatz, Leveltabelle, Kamera und Debug-Schnittstelle, Modulkarte für Einheiten und HUD erweitert, Entscheidungen 13.11 bis 13.14 vom Orchestrator gesetzt, Befunde aus Welle 5 in Abschnitt 16) und am 3.12.2026 für Welle 7 (Header für Filmspieler, Filmbildschirm,
Ergebnis des Einsatzes, Startplätze und Skriptfabriken eingefroren, Streaming-Texturen im Texturregister, Ereignisse der
Ladeschritte bleiben erhalten, Filme laufen über das Front End, Entscheidungen 13.17 bis 13.20 vom Orchestrator gesetzt,
Befunde aus Welle 6 in Abschnitt 16) und am 4.12.2026 für Welle 8 (gemeinsame Ereignisse für Skriptsequenzen,
Landungsschiffe, Rückholung, Fang und Sonderbefehle; Header für Sequenzdateien, Abspieler und Rückholung eingefroren,
Sonderbefehle im HUD, Übergangsbrücke der Marken je Level, Entscheidungen 13.27 bis 13.31 vom Orchestrator gesetzt,
Befunde aus Welle 7 in Abschnitt 16) und am 6.12.2026 für Welle 9 (Speed-Modus mit Zeitraffer, kopflosem Lauf,
Wiederholung und Autopilot, Anzeige und Hintergrundmodus nach dem Playbook, Launcher, Skriptklassen 15 bis 28,
Schadensmeldung und aktive Waffe an der Einheit, gemeinsamer Code `common/`, Entscheidungen 13.41 bis 13.50 entschieden
mit Delegation 06.12.2026, Befunde aus Welle 8 in Abschnitt 16) und am 7.12.2026 für Welle 10 (eigene Ereignisarten statt Marken je Level, Besitz der
Ansicht, Wecken als Regel der Einheiten, die eine Zeitquelle, Testrahmen der Gefechte, Use-after-free beim Abbau
behoben, Entscheidungen 13.73 bis 13.80 entschieden mit Delegation 06.12.2026, Befunde aus Welle 9 in
Abschnitt 16). Grundlage: der Plan in `docs/engine.md`, das Gerüst unter `engine/` und die neun Spezifikationen in diesem Ordner:

| Kürzel | Datei | Subsystem |
|---|---|---|
| S | `start-schleife.md` | Start, Hauptschleife, Spielzustände, Zeit |
| D | `dateien-formate.md` | Dateischicht, INI, Texte, Spielstand, Konfiguration |
| G | `grafik-assets.md` | Bilder, B2D, Schriften, Modelle, Schlüsselpools, POW |
| R | `renderer.md` | SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1 |
| U | `oberflaeche.md` | Rahmen, Menüs, Bildschirme, Knöpfe, HUD |
| E | `eingabe.md` | Maus, Tastatur, Belegung, Kamerasteuerung |
| T | `ton-video.md` | Ton, Musik, Sprache, Videos |
| W | `welt-terrain.md` | Terrain, Kartenobjekte, Kugelbäume, Kamera, Kollision |
| O | `objekte-einheiten.md` | Einheiten, Waffen, Beförderung, Schaden, Animation |
| K | `ki-missionen.md` | KI, Wegfindung, Missionsskripte, Kampagne |

Dieses Dokument legt fest, was die Spezifikationen offen lassen oder verschieden beantworten: wo jedes Modul liegt, wer welchen Zustand besitzt, wie ein Tick abläuft, welche Typen gemeinsam sind und in welchen Wellen gebaut wird. Aussagen über das Original stehen mit Adresse in den Spezifikationen; hier wird nur darauf verwiesen.

## Teile

- [Grundsätze, Module, Zeit, Header (1 bis 12)](architektur/grundsaetze-und-module.md): 1. Grundsätze; 2. Modulkarte; 3. Ablauf eines Ticks und eines Bildes; 4. Zeit (Entscheidung); 5. Tasks und Ereignisse (Entscheidung); 6. Besitz von Zustand; 7. Gemeinsame Typen und Header; 8. Namensregeln; 9. Fehlerbehandlung; 10. Grafikweg (Entscheidung); 11. Bauen und paralleles Arbeiten; 12. Widersprüche zwischen den Spezifikationen und ihre Auflösung
- [Entscheidungen (13)](architektur/entscheidungen.md): 13. Entscheidungen
- [Wellenpläne (14)](architektur/wellen.md): 14. Wellen
- [Exe-Tabellen und Korrekturen (15, 16)](architektur/exe-tabellen-korrekturen.md): 15. Tabellen aus der Exe (Entscheidung 13.1); 16. Korrekturen an den Spezifikationen (Befunde aus Welle 2 bis 9)
