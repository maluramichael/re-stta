# Renderer: SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1: Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/renderer.md](../renderer.md).

## 5. Testideen

### 5.1 Ohne Spiel (in `engine/tests/`, Spieldaten über `RESTTA_DATA`, sonst übersprungen)

- PPM: kleine Puffer im Test selbst (P6, P7, Kommentar im Kopf, Kommentar zwischen Zahlen, Maxwert 255, falsche Magie, zu kurze Daten, keine Zweierpotenz). Mit `RESTTA_DATA`: alle 5558 Dateien lesen; Zahlen aus 2.1 (4864 P6, 694 P7, 859 mit Kommentar, nur Zweierpotenzen) müssen herauskommen.
- Namensregeln: `sprites/effects/smoky.ppm` mit Effekte-niedrig → `sprites/effects/smoky_l.ppm`; `interface/x.ppm` bleibt; alle-niedrig hängt überall an; Ersatzendung wird im kleingeschriebenen Namen an der ersten Fundstelle eingesetzt; mit `RESTTA_DATA` prüfen, dass zu jeder `_l`-Anfrage aus `sprites/effects` eine Datei existiert.
- Projektion: `derive_terms` für alle 10 Tiefenebenen; `depth(near) = depth_min`, `depth(far) = depth_max`; Zahlenbeispiel Eintrag 6: Nebelbeginn bei Entfernung ≈ 178.3; `fog_factor(0.997) = 255`, `fog_factor(0.9999) = 8`; `additive_fade` stetig bei 0.997; Vorspannung nicht unter 0.
- Clipping: Quadrat gegen eine Ebene, gegen vier Ebenen eines Sichtvolumens, ganz außen (0 Ecken), Interpolation von Farbe und UV, Linie halb außen.
- Licht: Grundfarbe ohne Licht, ein Licht frontal und abgewandt, Klemmen auf 255, Rückseitentest mit und ohne beidseitig.
- Sortierung: Fachberechnung (`round(0x400·s)`, höchstens 0x3ff), Reihenfolge fern nach nah, gleiche Werte stabil.
- Pass-Tabelle: Schlüssel aufsteigend, Index 0..12 wie `SPPD_EnableLayer`, Mischart je Pass wie 3.5.
- Vergleich mit dem Original ohne Spiel: dieselben Formeln einmal mit x87-Inline-Assembler (nur Testcode unter Win32, wie `fog_terms_x87`) und einmal in C++ rechnen; Abweichung höchstens 1 ulp bzw. 1 im Byte.

### 5.2 Nur im Spiel bzw. mit GL

- Rauchtest GL: Fenster, ein Dreieck je Mischart, Tiefentest, Rückseiten (bekannte Windung), Briefkasten bei 16:9; auf dem Build-Rechner und XP-Testrechner (XP, GeForce 7800 GTX, GL 2.1.2).
- Hauptmenü: Hintergrund, Schrift, Tooltips in der richtigen Ebene (Tiefenebenen 0 bis 5).
- Einsatz: Nebelgrenze, additive Triebwerke ohne Aufhellung in der Ferne, durchsichtige Objekte nach Tiefe, HUD scharf (Punktfilter).

### 5.3 Gegen das Original vergleichen

- **Aufzeichnen und Abspielen** (stärkster Weg): Die vorhandene Weiterleitungs-`D3D.dll` (`src/d3d/forward.cpp`, Sprung-Thunks vor jeden Export) kann jeden `SPPD_*`-Aufruf mit Argumenten und den referenzierten Vertexdaten in eine Datei schreiben, während das Original-Spiel läuft. Ein Abspielwerkzeug füttert denselben Strom in den neuen Renderer (Fenster außerhalb des Bildschirms) und speichert Bilder; verglichen wird mit Screenshots desselben Frames aus `tools/run.ps1`. Damit lassen sich Mischarten, Nebel, Sortierung und Projektion Bild für Bild prüfen, ohne dass das restliche Spiel schon nachgebaut ist.
- Zahlenvergleich: `SPPD_GetSystemRenderState` (0x200 Dwords) im laufenden Original mitschreiben und mit `derive_terms` vergleichen.
- Gegenprobe wie bisher: Screenshots aus dem Original (`tools/run.ps1 -Off all`) und dem Neubau an denselben Stellen; Abweichungen erst bei Halbpixel, Filter und `ZBIAS` suchen.

## 6. Arbeitspakete

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| R1 | GL-2.1-Grundlage | `gl_api.h`: Funktionszeiger, Version, Shaderpaar laden, 1x1-Weißtextur, Streaming-VBO, Zustandswechsel je Mischart (Tabelle 4.2), Briefkasten über Viewport/Scissor | M | Testprogramm zeichnet je Mischart ein Dreieck, das Rückseiten-Testdreieck aus 4.2 verschwindet mit Cull und erscheint ohne; läuft auf dem Build-Rechner und XP-Testrechner (Log nennt 2.1.2), `check_xp.py` passt, keine GL-Funktion über 2.1 ohne Prüfung |
| R2 | PPM-Leser und Mipmaps | `ppm.h`, `mipmap.h`, Tests 5.1 | S | Tests grün; mit `RESTTA_DATA` alle 5558 Dateien gelesen, Statistik wie 2.1 |
| R3 | Texturnamen und Registry | `texture_names.h` (rein, getestet), `textures.h` mit Zuständen, Vorladen, Purge, Neuladen, Alpha-Flag, Streaming-Textur | M | Namenstests grün; Registry lädt ein Menübild über `core/files` und zeigt es im Testfenster |
| R4 | Ansichtszustand, Projektion, Nebel | `scene_state.h`, `projection.h`, Tiefenebenen-Tabelle | S | Tests 5.1 (Zahlen aus 3.3 und 3.4) grün, x87-Vergleich unter Win32 |
| R5 | Clipping | `clip.h`: Polygon (Farbe, UV), Linie, bis 32 Ebenen | M | Tests 5.1 grün, keine Allokation je Aufruf |
| R6 | Pässe und Warteschlange | `passes.h`, `draw_queue.h`, sortierter Pass mit 0x400 Fächern, Flush-Arten wie 3.5 | L | Tests für Pass-Tabelle und Sortierung grün; Testszene mit überlappenden Alpha-Quads zeigt Maler-Reihenfolge |
| R7 | Polygone, Linien, HUD | `submit_polygon*`, `submit_screen_polygon`, `draw_line_*` auf R4 bis R6 | M | Testszene: Weltquad mit Nebel, additives Quad mit Fernausblendung, HUD-Quad scharf; Bild gegen Erwartung |
| R8 | Modelle | `lighting.h`, `draw_mesh` (Rückseitentest, Licht, Nebel je Knoten, Ausblendung, Alpha-Weg) gegen `MeshView` | L | Lichttests grün; ein Modell aus dem Modell-Subsystem (oder Testwürfel) erscheint beleuchtet; Schnittstelle mit dem Modell-Agenten abgestimmt |
| R9 | Anzeige und Modi | `display.h`: logische Größe, 640x480 Front End, Benutzerauflösung, Vollbild, Modusliste (Plattform-Erweiterung beantragen) | M | Wechsel Fenster/Vollbild und 640x480/Benutzermodus ohne Neustart; Mausrechteck stimmt (an Eingabe-Agent) |
| R10 | Terrain-Stapel | `submit_terrain_batch`, Umgebungsfarbe, Multiplikation über Pass 5 | S | zwei Texturen auf einem Testgitter, Umgebungsfarbe wirkt; Unterteilung kommt vom Terrain-Agenten |
| R11 | Aufzeichnung und Abspielen | Aufzeichner in der Weiterleitungs-DLL (Haupt-Checkout, eigener Auftrag), Dateiformat, Abspieler `tools/` gegen `Renderer`, Bildvergleich | L | Ein aufgezeichnetes Menübild und ein Einsatzbild werden abgespielt; Pixelabweichung gemessen und im Log |
| R12 | Statistik und Debug | `stats.h`, Drahtgittermodus, Zähler je Pass | S | Overlay-Werte plausibel (Dreiecke, Batches, Texturwechsel) |

Reihenfolge: R2, R4, R5 sofort parallel (rein); R1 parallel dazu; R3 nach R1+R2; R6 nach R1; R7 nach R4 bis R6; R8 und R10 nach R7; R9 nach R1; R11 jederzeit, nützt ab R7.

## 7. Offene Fragen

1. Welcher Aufruf setzt den Ansichtszustand der 3D-Kamera im Einsatz (Maßstab, Mitte, Ebenen, Matrizen)? Die belegten `SetRenderState`-Aufrufer setzen nur Tiefenebenen der 2D-Ansichten und die Terrain-Detailstufe. Kandidat: Kamera-/Ansichtsfunktionen um `fn_4edb00` und `view_create` `0x535ab0`.
2. Vorzeichen von Maßstab y in der 3D-Kamera: zeigt y im Sichtraum nach oben oder unten? Für das Cull-Mapping in 4.2 ist es egal (dort zählt die Windung auf dem Bildschirm), für die Kamera-Matrix des Neubaus nicht.
3. Wird `SPPD_EnableLayer(5, ...)` im Einsatz an- oder ausgeschaltet (Kandidat `entry_d2_message_481da0`), und welcher Terrainstapel trägt Großtextur bzw. Oberflächentextur? Davon hängt ab, ob das Terrain multipliziert oder überschrieben wird.
4. Welche Werte setzt `fn_4edb00` für "Effekte niedrig" (`+0x98`) bei normalen Optionen? Ohne Aufruf lädt das Original Effekte mit `_l`.
5. Wer ruft `SPPD_ClearScreen`, und wird überhaupt je Bild gelöscht? Falls nicht, deckt der Himmel/das Terrain alles ab, und Menüs malen über das alte Bild.
6. Feld `+0x18` des Kameraobjekts (Sortierfaktor des Alpha-Passes) und `+0xa8` (Terrain-Detail): Wert und Herkunft.
7. Indizes 14 bis 19 des Ansichtszustands: Bedeutung offen.
8. Vollständiges Layout `tag_spw_dobjnode` und Vertexsatz (0x24 Byte): mit dem Modell-Agenten klären (Normale und UV-Lage).
9. Lichtstruktur: Felder `+0x34`, `+0x40`, `+0x5c`, `+0xa0..+0xa8` belegt im Gebrauch, Herkunft (Exe-Seite) offen; `0x10039fa8` (Gegenrichtung) und `0x100ba008` (dessen Stärke, aus Kamera `+0x148`) offen.
10. Werden je Einsatz mehr als 0x400 Textur-IDs angemeldet (Fachüberlauf im Original)? Zählen mit der Aufzeichnung (R11).
11. Mipmaps: War "AutoMipMap" bei den Spielern üblicherweise an (Vorgabe im Dialog 0x65: `+0x1a4 = 1`)? Davon hängt ab, ob der Neubau standardmäßig mit Mipmaps filtert.
12. `ZBIAS`-Werte 1, 2, 15, 16 auf `glPolygonOffset` abbilden: Faktor nur per Bildvergleich bestimmbar.
13. Plattform: Liste der Bildschirmmodi fehlt in `platform.h`; Antrag an den Plattform-Agenten (Breite, Höhe, Farbtiefe; unter XP `EnumDisplaySettings`).
