# Doku-Index

Dokumentation von re-stta, einer inoffiziellen Fan-Engine für Starship Troopers: Terran Ascendancy.

Ein Thema je Datei, höchstens etwa 300 Zeilen. Größere Themen haben eine Index-Datei und Teile in einem Unterordner gleichen Namens. Abgeschlossene Protokolle liegen in `archiv/`.

## Einstieg und Stand

- [manual.md](manual.md): installation, systems, launcher, saves, trouble (english)
- [building.md](building.md): build, tests, folders (english)
- [testing.md](testing.md): what testers can play and what to look at (english)
- [architektur.md](architektur.md): Weg und Regeln des Referenz-Builds (DLL mit Hooks, eigenes Image)
- [architecture.md](architecture.md): Architektur der eigenen Engine, englisch (Schichten, Module, Datenfluss)
- [methodik.md](methodik.md): vom Reverse Engineering über den Referenz-Build zur Engine, Lehren, Anleitung
- [start.md](start.md): Startpunkt des Reverse: was benannt war und was fehlte
- [ghidra.md](ghidra.md): private Ghidra repository of the original (`re-stta-ghidra`), how to look up and write back (english)
- [fortschritt.md](fortschritt.md): Stand des Referenz-Builds in Zahlen (erzeugt von `tools/progress.py`)
- [engine-progress.md](engine-progress.md): Stand der Engine je Funktionsbereich (erzeugt)
- [release-gaps.md](release-gaps.md): jede offene Engine-Funktion in Worten eines Spielers mit Karte (Quelle der Release Notes, `engine_progress.py --check` prüft sie)

## Referenz-Build der Original-Exe (Subsysteme, Nvidia-Stand)

- [start-und-schleife.md](start-und-schleife.md): Start und Hauptschleife
- [frame.md](frame.md): die Phasen von `game_frame`
- [kamera-gruppentasten.md](kamera-gruppentasten.md): Kamera-Nachziehen und Gruppentasten 1/2/3, Referenz-Build gegen Original gemessen (#4023)
- [grundbibliothek.md](grundbibliothek.md): Logger, Pool-Allokator, INI-Leser
- [eingabe.md](eingabe.md): Eingabe BTINPUT
- [objekte.md](objekte.md): Objekte
- [renderer.md](renderer.md): Schnittstelle der Exe zu `D3D.dll`
- [locale.md](locale.md): Lokalisierung und fehlende Menütexte
- [formate.md](formate.md): Dateien und Formate
- [anzeige.md](anzeige.md): Fenster, randlos, Vollbild
- [installer.md](installer.md): Setup der Engine für Spieler
- [archiv/README.md](archiv/README.md): Wellenprotokolle der Engine (abgeschlossen)
- [archiv/installer-hook-nachbau.md](archiv/installer-hook-nachbau.md): Setup des Hook-Builds (Releases bis 0.3.4) und seine Testläufe
- [archiv/setup-inhalt.md](archiv/setup-inhalt.md): was im Setup steckt (Deltas, Texte), Umbau auf nur die Dateien des Spielers (#4031)
- [modding.md](modding.md): stabile Schnittstellen für Mods (englisch)
- [absturz-korrekturen.md](absturz-korrekturen.md): Abstürze bei großen Horden (#3989)

## Eigene Engine

- [engine.md](engine.md): Regeln, Meilensteine, Stand; Index zu Grundlage, Debug-Schnittstelle, Speed-Modus, Spielmechanik und den Wellenprotokollen
- [engine/grundlage.md](engine/grundlage.md): Module, Plattformschicht, Bauen und testen
- [platforms.md](platforms.md): proof per platform (Windows, Linux, macOS, XP), Linux build and run (english)
- [macos.md](macos.md): nativer Build auf macOS (Apple Silicon), Installation, gefundene Fehler
- [engine/debug-speed-menue.md](engine/debug-speed-menue.md): Debug-Schnittstelle, Speed-Modus, internes Menü
- [engine/spielmechanik.md](engine/spielmechanik.md): Abspann, Tore, Schneehügel, Ausrüstung, Heilen, Sonderbefehle, Consorts
- [engine/micro-rockets.md](engine/micro-rockets.md): micro rockets of the Marauder suits
- [engine/attack-ground.md](engine/attack-ground.md): attack order onto the ground in the original: Artillery and Micro Rocket only (RST-7997)
- [engine/chameleon.md](engine/chameleon.md): chameleon camouflage, targeting, tactical map and Sense Bug in the original (RST-7999)
- [engine/spy-cam.md](engine/spy-cam.md): spy cam of the scout suit
- [engine/lampen.md](engine/lampen.md): Suchscheinwerfer der Soldaten in den dunklen Einsätzen (RST-5835)
- [engine/tech-items.md](engine/tech-items.md): nova bomb, nerve gas, booster, targeting system, binoculars (RST-5860)
- [engine/effects.md](engine/effects.md): hit flashes, explosions, blood, smoke wave, camera shake (RST-5859)
- [engine/tactical-map.md](engine/tactical-map.md): small and big map in the mission, map marks, assumptions (RST-5854)
- [engine/scale.md](engine/scale.md): how many units the engine carries, benchmark, decision for the core, steps (RST-6520, English)
- [engine/mod-tables.md](engine/mod-tables.md): mod tables, limits and Lua outside missions, concept (RST-6520, English)
- [engine/waypoints.md](engine/waypoints.md): Wegpunkte setzen, abgehen, Patrouille (RST-6150)
- [engine/dropship.md](engine/dropship.md): Ausstieg aus dem Landungsschiff, Sequenz wartet (RST-6183)
- [engine/bug-flight.md](engine/bug-flight.md): hopper flight, tanker and brain bug as in the original (RST-5861)
- [engine/architektur.md](engine/architektur.md): Module, Header, Entscheidungen 13.x, Wellenpläne
- [engine/dateien-formate.md](engine/dateien-formate.md): Dateischicht und Datenformate
- [engine/eingabe.md](engine/eingabe.md): Maus, Tastatur, Tastenbelegung, Kamerasteuerung
- [engine/grafik-assets.md](engine/grafik-assets.md): Bilder, Texturen, B2D, Schriften, Materialien, Modelle
- [engine/ki-missionen.md](engine/ki-missionen.md): KI, Wegfindung, Missionen
- [engine/oberflaeche.md](engine/oberflaeche.md): Menüs, Bildschirme, Dialoge, HUD
- [engine/objekte-einheiten.md](engine/objekte-einheiten.md): Trooper, Bugs, Waffen, Beförderung, Schaden, Animation
- [engine/renderer.md](engine/renderer.md): SPPD-Schnittstelle auf OpenGL 2.1
- [engine/start-schleife.md](engine/start-schleife.md): Start, Hauptschleife, Spielzustände, Zeit
- [engine/ton-video.md](engine/ton-video.md): Ton, Musik, Sprache, Videos
- [engine/welt-terrain.md](engine/welt-terrain.md): Terrain, Kartenobjekte, Kamera, Sichtbarkeit, Kollision

## Durchspielen

- [loesungsweg.md](loesungsweg.md): Lösung der Kampagne je Einsatz mit Stand in der Engine
- [autopilot.md](autopilot.md): Autopilot vom Start bis zum Abspann, Routen, Saaten, Verben
- [anleitung-abgleich.md](anleitung-abgleich.md): Befunde aus dem Abgleich mit einer veröffentlichten Komplettlösung
