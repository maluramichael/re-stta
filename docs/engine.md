# Eigene STTA-Engine (Branch `engine`, #3251)

Entscheidungen (30.11.2026): Neubau von Grund auf in modernem C++, eigener Worktree-Branch `engine`, am Ende Merge auf `master`. Ergebnis: eine saubere Engine und eine einzige Exe, die man in den Ordner einer vorhandenen Installation legt und die das Spiel mit deren Dateien spielt. OpenGL, läuft auch unter Windows XP (XP-Testrechner), kein Image, keine Hooks, kein Code aus Original-Exe oder -DLL, kein Rückfallweg.

Der bisherige Nachbau (`src/re`, `src/d3d`) und die Docs in `docs/` sind die Referenz für Verhalten und Formate. In die Engine wird daraus nichts kopiert, was an Adressen hängt: keine `at<T>(p, offset)`, kein naked asm, kein `re::orig`/`re::global`. Jede Struktur bekommt Namen und `static_assert` auf Größe, wo ein Dateiformat sie vorgibt.

Weitere Wünsche (30.11.): Multiplattform, das Spiel soll am Ende auch unter Linux und macOS laufen. Gebaut wird mit vielen parallelen Agents (je Subsystem), am Ende integriert und schleift ein einzelner Agent alles zusammen.

## Plattformen und OpenGL

- Ziel ist OpenGL 2.1 mit GLSL 1.20 als gemeinsamer Nenner: XP-Testrechner (XP SP3, GeForce 7800 GTX) meldet `2.1.2` (Lauf 30.11., `restta.log`), macOS bietet im Legacy-Kontext 2.1, Build-Rechner (RTX 3090) 4.6. Keine Funktionen über 2.1, Erweiterungen nur mit Prüfung und Ersatzweg.
- Plattformschicht `engine/platform/platform.h` mit je einem Backend: `win32.cpp` (ab XP, WGL), später ein Backend für Linux und macOS. Spielcode sieht nur die Schnittstelle.
- Dateinamen: Die Spieldateien mischen Groß- und Kleinschreibung, das Original öffnet sie unter Windows ohne Rücksicht darauf. Unter Linux und macOS braucht die Dateischicht eine Suche ohne Groß-/Kleinschreibung, darum öffnet Spielcode Dateien nur über die Engine-Dateischicht, nie direkt.
- Bytereihenfolge: Alle Ziele sind little endian (x86, x64, ARM64). Formate werden trotzdem feldweise gelesen, nicht per `memcpy` in Strukturen mit Compiler-Auffüllung.

## Arbeit mit vielen Agents

1. Grundlage (ein Agent, vor allen anderen): Gerüst, Plattformschicht, Dateischicht, Log, Mathematik, Testrahmen, CMake für alle Plattformen, und je Subsystem eine Schnittstelle (Header) mit kurzer Spezifikation aus Docs und Nachbau.
2. Wellen paralleler Agents: je Subsystem ein Agent in eigenem Worktree, der gegen die Schnittstelle baut und Tests mitliefert. Er liest den Nachbau (`src/re`, `src/d3d`) und die Docs als Beleg, kopiert aber keine adressbasierten Muster.
3. Integration (ein Agent): führt die Zweige zusammen, behebt Brüche, schleift nach, prüft Läufe auf dem Build-Rechner und XP-Testrechner.

## Regeln

- Code in `engine/`, ein CMake-Ziel `restta`. Unter Windows: Win32, Laufzeit statisch, Subsystem 5.01 mit `xp_thunks` wie die übrigen Ziele; `tools/check_xp.py work/xp build/Release/restta.exe` muss passen (XP-DLLs in `work/xp` des Haupt-Checkouts, `opengl32.dll` vom XP-Testrechner geholt).
- Plattformcode (Fenster, Eingabe, Ton, Zeit, Dateien) nur in `engine/platform/`, damit Linux später nur dort etwas braucht.
- Spieldateien nie ins Repo. Tests mit Spieldateien lesen aus einem Ordner, den `RESTTA_DATA` angibt, und überspringen sich ohne ihn.
- Reine Logik (Parser, Mathematik, Regeln) bekommt Tests in `engine/tests/`.
- Jeder Meilenstein: Build, Tests, Lauf auf dem Build-Rechner im Testordner, bei Grafik oder Start auch auf dem XP-Testrechner (xpctl-Lock, keine Eingabe-Automatik), Commit und Push des Branches.

## Meilensteine

| Nr | Inhalt | fertig, wenn |
|---|---|---|
| 0 | Gerüst: Fenster 640x480, OpenGL-Kontext, Hauptschleife mit fester Taktung, Log `restta.log`, Spielordner erkennen | läuft auf dem Build-Rechner und XP-Testrechner, Log nennt OpenGL-Version und Renderer vom XP-Testrechner |
| 1 | Dateien: Pfade wie das Spiel (Arbeitsordner, CD-Ersatz), Locale-Texte, Text-Tabellen (`units/*.txt`), Spielstand `.plt` | Tests gegen die Dateien der Installation |
| 2 | Grafik-Grundlage: Texturen und Bilder der Oberfläche laden, 2D-Zeichnen, Schrift | Hauptmenü-Hintergrund und Schrift sichtbar |
| 3 | Oberfläche: Menüs, Knöpfe, Bildschirmwechsel, Maus und Tastatur | durch die Menüs bis zur Missionsauswahl klicken |
| 4 | Ton: Effekte und Musik | Menümusik spielt |
| 5 | Welt: Terrain, Objekte, Modelle, Kamera | Trainingskarte sichtbar und begehbar |
| 6 | Spiel: Einheiten, Befehle, Waffen, Bugs, KI, Missionsskripte | Trainingseinsatz spielbar |
| 7 | Rest: alle Einsätze, Spielstände, Briefings, Videos | Kampagne spielbar |
| 8 | Merge auf `master` | Exe ersetzt Starter und Nachbau, README aktualisiert |

Reihenfolge innerhalb eines Meilensteins: erst Format und Verhalten aus Docs und Nachbau belegen (Adresse, Funktion), dann die saubere Fassung schreiben, dann gegen das laufende Original vergleichen.

## Stand

- 30.11.: Branch und Plan angelegt.
- 30.11.: Meilenstein 0 fertig: `restta.exe` (Fenster 640x480, WGL-Kontext, 30-Hz-Schleife, `restta.log`, Spielordner erkannt, `--frames N` beendet ohne Eingabe). Build-Rechner: OpenGL 4.6, 60 Bilder, Exit 0. XP-Testrechner: GeForce 7800 GTX, OpenGL 2.1.2, 90 Bilder. `check_xp.py`: XP ok.
