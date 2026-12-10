# Eigene STTA-Engine (Branch `engine`, #3251): Architektur, Welle 2 und 3, Vorschlag Welle 4

Teil von [docs/engine.md](../engine.md).

## Architektur und Wellen (30.11.)

`docs/engine/architektur.md`: Modulkarte, Abhängigkeiten, Ablauf eines Ticks, Besitz von Zustand, Namens- und Fehlerregeln, Auflösung der Widersprüche zwischen den zehn Spezifikationen in `docs/engine/`, offene Entscheidungen für den Auftraggeber und der Wellenplan (Welle 2 mit 16, Welle 3 mit 14 Paketen).

Wichtigste Entscheidungen: Logik fest mit 30 Hz und Zeitfaktor 1,111 (gleiche Weltgeschwindigkeit wie das Original), Task-Kern nur für die großen Spielzustände und ihre Protokolle, innerhalb der Subsysteme typisierte Schnittstellen, OpenGL nur in `engine/render/gl_*.cpp`, jedes Format genau ein Leser (`data/ini.h`, `data/pow.h`, `assets/image.h` ...).

Bauen seit diesem Schritt: `engine/CMakeLists.txt` sammelt Quellen je Modulordner ein (`engine/<modul>/**/*.cpp`, Tests in `engine/tests/<modul>/`, Werkzeuge in `engine/tools/<modul>/`), kein Paket ändert CMake. `-DRESTTA_ONLY="<regex>;..."` baut nur Grundlage und passende Dateien, damit parallele Pakete sich nicht stören. Neue Bibliotheken `restta_platform` (Fenster, Ton, Einstieg) und `restta_gl` (OpenGL-Teil des Renderers). Gemeinsame Header (eingefroren, Liste in architektur.md Abschnitt 7) mit Übersetzungsprüfung `engine/tests/test_schnittstellen.cpp`; `platform.h` deklariert zusätzlich `EventType::MouseDelta`, `CursorMode` und `display_modes()` (Umsetzung Paket `w2-plattform`).

## Welle 2 (30.11.)

16 Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle 16 fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine.

| Paket | Ergebnis |
|---|---|
| `w2-kern` | `FrameClock`, `SubStepper`, `TaskKernel` (Slots mit Generation, Destroy in Vorordnung, Freigabe in Nachordnung), `FrameTimers`, `MsTimers`; Stresstest 10000 zufällige Operationen |
| `w2-ini` | `data::Ini` und `data/scan.h` (CRT-Regeln für `%d`, `%f`, `%s`, Textmodus); Differenztests gegen `GetPrivateProfileStringA` (95 Dateien, 62445 Vergleiche) und `sscanf` von msvcrt.dll/UCRT, 0 Abweichungen |
| `w2-pow` | `data::PowFile`, `data::TextCache`; alle 25 `terrain.ter` |
| `w2-ppm` | PPM P6/P7, Mip-Kette, Stufenzahl wie die D3D.dll; alle 5558 Bilder |
| `w2-modelle` | `data/blob.h`, PDO, Schlüsselpools, Materialliste; 322/322 PDO, 297995 Schlüssel |
| `w2-gl` | `render/blend_state.*`, `gl_api.*`, `gl_backend.*`, Werkzeug `restta_gltest` (14 Fälle, 274 Prüfungen per Pixel) |
| `w2-rmath` | Ansichtszustand, Projektion, Nebel, Clipping (feste Puffer), Licht |
| `w2-queue` | Durchgangstabelle, `DrawQueue` mit Sortierfächern |
| `w2-wav` | WAV, MS ADPCM; alle 1050 Dateien bitgleich zum ACM (msacm32) |
| `w2-mixer` | Räumlichkeit, Mischer für 56 Stimmen, Warteschlangen ohne Sperren zum Ton-Thread; 0,9 % Echtzeit auf dem Build-Rechner |
| `w2-avi` | AVI-Demuxer über `files::Stream`; die drei Videos der Installation |
| `w2-eingabe` | `InputFrame`/`InputSampler`, Cursor-Abbildung, `HoverTimer`, Tastaturlage, `TextEdit` |
| `w2-plattform` | Raw Input (`MouseDelta`), Cursormodi, `display_modes()`; Win32 und SDL2, Werkzeug `restta_platformtest` |
| `w2-welt` | `world/units.h`, Höhenfeld mit Viererbaum, Kugelbaum, Sichtpyramide |
| `w2-einheiten` | `st_db_attr.txt` (Format `0x56b428`, 37 Umwandlungen), `st_weaponmods.txt`, `st_promote.txt` |
| `w2-nav` | Wegnetz-Datei lesen und schreiben (alle 25 Dateien), `formations.txt` |

### Prüfung der Integration (Build-Rechner, 30.11.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release), Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, mit `--clean-first`: 0 Warnungen (`/W4`), 0 Fehler.
- `restta_tests` ohne `RESTTA_DATA`: 312 ok, 0 Fehler, 24 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 336 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py ../re-stta/work/xp` für alle vier Exes: XP ok; bei `restta_tests.exe` mit dem Zusatz "nicht geprüft: msacm32.dll" (siehe Offen).
- `restta.exe --frames 60 --background` in `D:/Games/stta/restta`: Exit 0, Log mit Spielordner, Raw-Input-Zeile, OpenGL 4.6 (RTX 3090), `waveOut` 22050 Hz, 60 Bilder.
- `restta_gltest --frames 60 --background`: Exit 0, 274 Prüfungen ok, 0 Fälle fehlen. `restta_platformtest --frames 30 --background`: Exit 0, Ergebnis ok.
- Linux (WSL Ubuntu-24.04, g++ 13, `build/linux`): `restta_core` und `restta_tests` ohne Warnung (`-Wall -Wextra`). `restta_tests` ohne Daten 305 ok, 22 übersprungen; mit `RESTTA_DATA=/mnt/d/Games/stta/restta` 327 ok, 0 Fehler. Die 9 Tests weniger als unter Windows sind die Differenztests gegen Windows-Bibliotheken (`GetPrivateProfileStringA`, msvcrt.dll/UCRT `sscanf`, ACM msacm32, `CreateThread`), die nur unter `_WIN32` übersetzt werden.

### Behobene Brüche

- `engine/world/heightfield.cpp` (`Heightfield::ray_node`): g++ 13 meldete mit `-O2` `-Warray-bounds` in `std::sort` über das feste Feld `Child kids[4]` (falscher Alarm aus dem Zweig für mehr als 16 Elemente; das Paket hatte unter WSL nur `-fsyntax-only` geprüft, die Warnung entsteht erst beim Optimieren). Ersetzt durch eine Einfügesortierung; das Ergebnis ist gleich, weil MSVC und libstdc++ so kleine Felder ebenfalls per Einfügen sortieren. Danach beide Plattformen ohne Warnung, alle Tests grün.
- Sonst keine Brüche: Kein Paket hat ein anderes eingebunden, die Typnamen, die in mehreren Paketen vorkommen (`Node`, `Plane`, `Slot`, `Scan`, `Entry`, `Expect` ...), sind verschachtelt, in verschiedenen Namensräumen oder in anonymen Namensräumen. Der halbe Pixel ist zwischen `w2-gl` (+0,5 im Vertex-Shader) und `w2-rmath` (`ScreenVertex` in Direct3D-7-Koordinaten) stimmig.

### Ergänzungen an eingefrorenen Headern (alle additiv, nach Abschnitt 7 erlaubt)

- `core/frame_clock.h`: `time_scale_for_ms(ms, previous)`, Konstanten `SubStepper::kLower30`, `kUpper30`, `kStep30`, `kLower15`, `kUpper15`, `kStep15`, `kMinRemaining`; private Felder.
- `core/tasks.h`: `TaskKernel::is_blocked(TaskId)` (für `MsTimers`, `0x5377d0` prüft die Sperre); private Helfer.
- Wünsche an Header-Kommentare (nicht geändert): `FrameTime::seconds` ("unter 0,001 oder über 1,0 wird 0,001" statt "geklemmt auf [0,001, 1,0]"), `TaskKernel::set_blocked` (die Sperre ist ein Zähler), `data/ini.h` (auch `'` wird entfernt, Leerraum ist jedes Byte bis `0x20`, Regeln von `for_each_line` nach `0x403820`). Wünsche an `platform.h`: `Window::raw_input_ready()`, `current_display_mode()`, Hinweis auf die Sortierung des Originals (Tiefe zuerst).

### Befunde für den nächsten Architektur-Schritt (Spezifikationen nicht geändert, Abschnitt 11)

Einzelheiten und Belege stehen in den Berichten der Pakete und in den Kommentaren am Code.

- `start-schleife.md`: Klemme (5, 3.6.1 ist richtig); 3.6.4 auch `t` gleich der unteren Grenze ergibt den festen Schritt; `ticks_in_period` zeigt im abschließenden Tick noch N; Skizze 4.3 an den eingefrorenen Header angleichen.
- `dateien-formate.md`: 5: `3758161984` ist `0xE0010040` (kein Überlauf); 49 `missiontext.*`, nicht 50; 2.9 POW-Felder `+0x0c`, `+0x14`, `+0x108` belegt; Kopf `+0x128` = `0x130`; 2.6 acht Verweise ist richtig; 4.2 Skizzen auf `Result<T>`.
- `grafik-assets.md`: 5.1 Positionsindex hat 16 Bit (`0x7fff8 = 0xffff << 3`), nicht 12; 4.2 auf `Result<T>`.
- `renderer.md`: 4.2 Shader mit +0,5; 3.5 Flag `0x1000000` zeichnet volle Batches sofort; 3.8 Entfernungsausblendung ist Wert `0x4` (Bit 2), Licht rechnet schon in 0..255, Gegenlicht macht heller; 5.1 Nebelbeginn bei Eintrag 6 ist 177,99; Alpha-Bits `0x8000`/`0x20000` in 3.3; Kommentar in `src/d3d/game/d3d_08.cpp:1098` benennt `0xe`/`0x2f` falsch (ZWRITEENABLE/ZBIAS); 4.3 Pass-Skizze gegen `render/types.h`.
- `ton-video.md`: 5.2/T1 bei 227 von 1050 WAV nennt `fact` einen Frame mehr als die Blöcke; 2.2 Vorhersage mit `>> 8` (abrunden); 2.1 Dateiname `fem tacfighter.wav` ohne Leerzeichen; 2.7 AVI-Befunde (`strh` 64 Byte, RECT als 4 x int32, `idx1` ab `movi`); 3.4 Ausschluss bei negativer Reichweite und NaN; 4.2 Skizzen auf `restta::vec3`.
- `eingabe.md`: 2.3 DE-Umschalttabelle `0x560f40` hat `!@#$%&/()=`, US-Umschalt 48 belegte Codes (`0x28` fehlt, Apostroph im Original nicht tippbar); Abweichungen von Skizze 4.3.
- `welt-terrain.md`: 3.2 `grid_min_max_543e20` liest Feld `+4`, nicht die Höhe; 3.4 doppelter Tangens in `0x535640`; 4.3/W4 der Kugelbaum fasst den Listenkopf mit seinem nächsten Partner zusammen, nicht das global nächste Paar; Konstanten `0x55c5bc`, `0x55c3e8` belegt; W1 nennt noch `formats/pow.h`.
- `objekte-einheiten.md`: 2.2 37 Umwandlungen, 8 Verweise; Aufrufer von `0x495990` und `0x495d00` ist `0x497f50` (O Frage 4); Leerzeile in CRLF-Dateien beendet das Lesen nicht.
- `ki-missionen.md`: 2.2 Maske `& 7` trifft Feld 3, Kantenbit 256 kommt nie im Laufzeitnetz an; Notizfeld 23 Zeichen; 2.10 Formationspuffer 40 Plätze, Plätze erben vom vorigen Abschnitt.

### Offen nach Welle 2

- `msacm32.dll` fehlt in `work/xp` (`restta_tests.exe` importiert sie für den ACM-Vergleich, `restta.exe` nicht). `xpctl` war in der Integrations-Session nicht im PATH; nachholen mit `xpctl get C:/WINDOWS/system32/msacm32.dll`.
- Linux: SDL2 fehlt in WSL, darum sind `restta`, `restta_gl`, `sdl2.cpp` und die Werkzeuge unter Linux nicht gebaut; `gl_*.cpp` hat g++ noch nicht gesehen (`sdl2.cpp` nur per `-fsyntax-only`). macOS nicht gebaut.
- XP-Testrechner: `restta_gltest` (Rückpuffer ohne Fokus, Nebel-Attribut, ZBIAS bei 24 Bit Tiefe), `restta_platformtest`, Messung des Mischers (Ziel unter 5 % CPU).
- Von Hand: `restta_platformtest` ohne `--background` (Deltas am Bildrand), `--capture`, Vollbild mit `Captured`.
- Nahtstellen für Welle 3: erledigt in der Vorbereitung (Abschnitt unten) bis auf AVI `coefs[32][2]` gegen `audio::adpcm::Coef` und einen `fmt`-Leser für einzelne Blöcke in `audio/wav.h` (gehört zum Filmspieler, Meilenstein 7) und `MouseDelta` im Debug-Log (Auftrag `w3-loop`).
- Offene Fragen der Pakete: gesperrter Elter verpasst `ChildEnded` (originalgetreu, `w3-flow` prüfen), sofortiger Zeitabzug bei im Rückruf angelegten ms-Zeitgebern, `settle` je Uhr; `kZBiasUnits` ist eine Annahme; Faktor `k` der Sortierung (renderer.md 7 Frage 6); Zusatzwert `0x100bc2f8` als 0 angenommen; Bedeutung von `unknown_14` bis `unknown_19`; Annahmen für Dämpfung, Panorama, Doppler und Kanalraub bis zur Messung T12; Zeichenquelle Layout oder System (eingabe.md Frage 6); Wirkung des doppelten Tangens (Bildvergleich W6).
- Build-Ordner: Die Pakete bauten in `build-w2-<paket>` statt `build/<paket>` (Auftrag gegen `welle2.json`). Alle sind gelöscht; für Welle 3 festgelegt: `build/<paket>` (architektur.md 11).

## Vorbereitung Welle 3 (30.11.)

Architektur-Schritt vor 14 parallelen Paketen: Nahtstellen aus Welle 2 geschlossen, Entscheidungen (architektur.md 13) eingearbeitet, Aufträge geschrieben (`work/welle3.json` im Haupt-Checkout, nicht im Repo).

### Nahtstellen (Verhalten unverändert)

| Nahtstelle | Lösung |
|---|---|
| drei Nachbauten der CRT-Leseregeln | `data::Scanner` in `data/scan.h` (ein `sscanf`-Aufruf Schritt für Schritt: `space`, `literal`, `chr`, `i32`, `u32_wrap`, `f32`, `word`, `quoted`; `fields()`, `result()` mit -1 wie `sscanf`, `input_end()`), dazu `scan_char` und `at_end`. `game::units::detail::CrtScanner` und die Klassen `Scan` in `nav_file.cpp` und `formation_file.cpp` entfallen. `data/scan.cpp` gehört jetzt zur Grundlage jedes Builds (`_restta_base` in `engine/CMakeLists.txt`). |
| zwei `FourCC` | `core/fourcc.h` (`FourCC`, `fourcc`, `fourcc_at`, `fourcc_is`, `fourcc_text`); `data/pow.h` und `video/avi.h` nutzen ihn. Fehlertexte des POW-Lesers zeigen nicht druckbare Bytes jetzt als `.` statt `?`. |
| `nav`/`ai`-Parser ohne `Result<T>` | `Result<NavFile> parse_nav_file(text, Diagnostics*)` (Fehler ohne lesbare N-Zeile), `load_nav_file(fs, mission, Diagnostics*)`; `Result<FormationFile> parse_formation_file(text, Diagnostics*)` (Fehler ohne Abschnitt), `load_formation_file(fs, Diagnostics*)`. Signaturregel für alle Parser in architektur.md 9. |
| `TypeId`/`kTypeCount` in `attr_table.h` | `game/units/unit_types.h` (`TypeId`, `kNoType`, `kTypeCount` aus `game_data::kUnitTypeCount`, `valid_type`). |
| Build-Ordner | `build/<paket>`, Linux `build/<paket>-linux`, Integration `build/` und `build/linux` (architektur.md 11). |

Beleg "Verhalten unverändert" für den Zahlenleser: Einmaliger Differenzlauf vor dem Umbau über alle Zahlen mit Dezimalpunkt in `st_db_attr.txt`, `st_promote.txt`, `ST_WeaponMods.txt`, `formations.txt` und den 25 `bstarnetwork.txt` (205122 Zahlen): `data::scan_float` (Rundung des Originals) gleich `strtof` (alter Weg in `CrtScanner`) und gleich `text::parse_float` (alter Weg in `nav`/`ai`), 0 Abweichungen, keine Zahl mit Exponent, kein Nullbyte. Gleitkommafelder ohne Punkt mit mehr als 7 Ziffern gibt es in diesen Dateien nicht; die 471 langen Ganzzahlen stehen in `%d`-Feldern, die alle drei Wege gleich modulo 2^32 lesen. Die Randfälle, in denen die Wege verschieden waren ("1e" ohne Exponentziffern, Nullbyte als Ende, Rundung bei mehr als 8 Stellen), folgen jetzt überall der CRT des Originals. Neuer Differenztest `data: Scanner gegen sscanf (msvcrt.dll)`: 100000 Zufallszeilen mit dem N-Format der Wegnetz-Datei und einem Format mit Wort und Literal, Rückgabewert (auch -1) und Werte gleich (Gleitkomma auf ein Bit, weil msvcrt.dll in wenigen Fällen anders rundet als das Original).

### Neue gemeinsame Header (architektur.md 7)

- `core/interp.h`: `DrawTime`, `Interpolated<T>` (`store(tick, wert)`, `at(draw_time)`, `reset`), `interpolate`, `interpolate_angle` für Zwischenbilder (Entscheidung 13.2); Test `tests/core/test_interp.cpp`.
- `app/loop.h` geändert (Umsetzung `w3-loop`): `Phase` nur noch mit Tick-Phasen, `add_draw(DrawFn)` mit `DrawTime`, `LoopConfig` mit `vsync = true`, `max_fps = 250`, `max_ticks`, `max_frames` (`restta --frames N` zählt Bilder).
- `tests/exe_image.h`: `test::ExeImage` für Datentests der Exe-Tabellen (Entscheidung 13.1, architektur.md 15); prüft den PE-Zeitstempel der Nvidia-Exe `0x3bdd24e3`. Test `tests/core/test_exe_image.cpp` liest den ersten Namen des Typkatalogs `0x58e9f0` und die Höchstzahl 57 für Rang 0 bei `0x56cfd8`.

### Architektur

`docs/engine/architektur.md` nachgeführt: Abschnitte 3 und 4 (Zwischenbilder, Bildrate, Zählung), 2 und 6 (`restta.ini`, Videos), 7 (Header), 9 (Parser-Signatur, Zahlenleser, Originalfehler, Videos überspringen), 10, 11 (Build-Ordner, Prüfung der Filter), 13 (wo jede Entscheidung eingearbeitet ist), 14 (Welle 3 mit Dateien, Sperren aufgehoben), neu 15 (Tabellen aus der Exe) und 16 (Korrekturen an den Spezifikationen aus den Befunden von Welle 2; gilt vor dem Text der Spezifikationen, die selbst unverändert bleiben).

### Aufträge Welle 3

14 Pakete (`w3-loop`, `w3-flow`, `w3-text`, `w3-plt`, `w3-config`, `w3-b2d`, `w3-tex`, `w3-sound`, `w3-terrain`, `w3-renderer`, `w3-ui`, `w3-belegung`, `w3-soldat`, `w3-navnetz`), Dateien überschneidungsfrei (Liste in architektur.md 14). Neu gegenüber dem Plan: `w3-soldat` legt die Exe-Tabellen Tragfähigkeit, Aufrüstungen, Stufen und Ränge an, `w3-terrain` die Klassentabelle der Kartenobjekte; jedes Paket prüft auch den Linux-Kern in WSL. Alle 14 `RESTTA_ONLY`-Ausdrücke wurden mit den vorhandenen Dateien trocken gebaut (`restta_tests`, bei `w3-loop` auch `restta`): 14 von 14 ohne Warnung, Tests grün.

### Prüfung (Build-Rechner, 30.11.)

- Windows: voller Build ohne `RESTTA_ONLY` in `build/` mit `--clean-first` (`restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`): 0 Warnungen (`/W4`), 0 Fehler. `restta_tests` ohne `RESTTA_DATA`: 318 ok, 0 Fehler, 27 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta`: 345 ok, 0 Fehler, 0 übersprungen.
- `restta.exe --frames 60 --background --data D:/Games/stta/restta` aus `build/Release`: Exit 0. `restta_gltest --frames 60 --background` und `restta_platformtest --frames 30 --background`: Exit 0. `tools/check_xp.py` für alle vier Exes: XP ok.
- Linux (WSL Ubuntu-24.04, g++ 13, `build/linux`, Release): `restta_core` und `restta_tests` ohne Warnung (`-Wall -Wextra`); `restta_tests` ohne Daten 310 ok, 25 übersprungen; mit `RESTTA_DATA=/mnt/d/Games/stta/restta` 335 ok, 0 Fehler (die 10 Tests weniger als unter Windows sind die Differenztests gegen Windows-Bibliotheken).

## Welle 3 (30.11.)

14 Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle 14 fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Zusammengebaut ist davon nur `w3-loop`: `restta` läuft mit Startablauf, Logmarken und fester Taktung, zeichnet aber noch nichts außer einem schwarzen Bild. Die übrigen Pakete sind Bibliotheken mit Tests und Werkzeugen, ihr Einbau in `app::Engine` ist Welle 4.

| Paket | Ergebnis |
|---|---|
| `w3-loop` | `app::TickRunner` (Tick wie `game_frame` `0x402240`, ohne Fenster testbar), `MainLoop` mit Zwischenbildern, vsync und `max_fps`, Startschalter des Originals als ganze Wörter plus `--frames`, `--ticks`, `--novsync`, 20 Startschritte mit Logmarken (`[BTPROFILE]` wie `0x534c10`), `app::Engine`, `core/profile` |
| `w3-flow` | Blende (`0x3a`), Übergang (`0x3b`), Wurzel gegen `FlowHost`; jede Zeile von Tabelle 3.7 (S) als Test; Intro-Filme übersprungen |
| `w3-text` | Locale (1104 Zeilen, Text-Fix `stta-re-locale.txt`), Missionstexte (49 Dateien), `interface.txt` (24 Dateien) mit Auflösung gegen `UnitTypeLookup` |
| `w3-plt` | `.plt` lesen und byte-gleich schreiben (`inplay.plt`, `training.plt`), `%f` und `asctime` der CRT, Differenztests gegen msvcrt.dll und rpcrt4.dll |
| `w3-config` | `GameOptions` aus dem 0x3c-Byte-Block, `restta.ini` (`config::load_or_create_settings`), Altwerte nur lesend aus der Registry (VirtualStore, dann HKLM) |
| `w3-b2d` | B2D-Dokument, Schrifttabelle, Werkzeug `restta_b2d_compose`; Hauptmenü pixelgenau gegen einen Screenshot des Originals (mittlere Abweichung 0,28 je Kanal) |
| `w3-tex` | `gfx::TextureRegistry` (Low-Res-Regel, Ersetzen, Kennungen ab 1, `purge`), `GlTextureBackend` mit Mip-Stufen und Streaming-Textur, Werkzeug `restta_texview` (2244 Prüfungen) |
| `w3-sound` | `sounddef.txt` (812 Einträge wie `0x4f3ab0`), Musikstrom über `StreamSource`, alle 18 Stücke bitgleich zu `decode_wav`, mit und ohne Schleife |
| `w3-terrain` | `terrain.ter` und `dobjsample.dat` aller 25 Karten, Modell-Strahltest (55420 Strahlen gegen rohe Gewalt, 0 Abweichungen), Klassentabelle `0x5abd28` (71 Einträge) |
| `w3-renderer` | Renderer-Fassade (Polygone, Linien, NearBlend, Ebenen, Flush über GL), `render::Display` (Letterbox, Modusliste), Werkzeug `restta_scenetest` (1234 Prüfungen) |
| `w3-ui` | Widget-Baum mit Treffertest wie `0x4045d0`, Knopf (Zustände 100/101/102), Eingabefeld, `Canvas` mit `RecordingCanvas` |
| `w3-belegung` | Tastenbelegung im Einsatz in der Reihenfolge von `st_user_input_47ca70`, Esc-Tabelle `0x47da84`, Kamerasteuerung mit interpolierbarer `CameraPose` |
| `w3-soldat` | Soldat und Unit-Zeile, Ausrüstung, Schaden, Exe-Tabellen Tragfähigkeit `0x56d288`, Aufrüstungen `0x56d318`, Stufen `0x56ccb8`, Ränge `0x56cfd8` |
| `w3-navnetz` | Navigationsnetz aus allen 25 Wegnetz-Dateien (7222 Regionen), `region_at` in 3D, Portale (8906 von 8907 gegen Kantenbit 256) |

### Prüfung der Integration (Build-Rechner, 30.11.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`: 0 Warnungen (`/W4`), 0 Fehler.
- `restta_tests` ohne `RESTTA_DATA`: 595 ok, 0 Fehler, 60 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 655 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle sieben Exes: XP ok.
- Werkzeuge mit `--background`: `restta_gltest --frames 60` 274 Prüfungen ok, `restta_platformtest --frames 30` ok, `restta_scenetest --frames 30` 1234 Prüfungen ok, `restta_texview --frames 30 --data D:/Games/stta/restta` 2244 Prüfungen ok; alle Exit 0.
- `restta.exe --frames 120 --background` in `D:/Games/stta/restta`: Exit 0. `restta.log` hat die Marken in der Reihenfolge aus S 3.2 (`ROOT: Sound Init`, `START`, `PRECACHE`, `ROOT: START`, `ROOT: Load Fonts`, `ROOT: Platman Init`, `ROOT: Transition controller`, `ROOT: Input task`, `ROOT: First task created`, `ROOT: Done`, `CREATEGAME`), dazu `[ROOT]: Play movies!` und dreimal `Video übersprungen: FMV/...`. Schlusszeile: 120 Bilder, 112 Ticks (0 verworfen) in 3,75 s, 32 Bilder/s (vsync des Remote-Display-Adapters, 32 Hz), 29,8 Ticks/s. Das Fenster ist schwarz (einziger Zeichner ist `glClear` in `main.cpp`), darum kein Screenshot. Eine `restta.ini` entsteht noch nicht, weil `app::Engine` `config` nicht einbindet.
- Linux (WSL Ubuntu-24.04, g++ 13, `build/linux`, Release, `--clean-first`): `restta_core` und `restta_tests` ohne Compiler-Warnung (`-Wall -Wextra`, nur die erwartete CMake-Warnung zu SDL2). `restta_tests` ohne Daten 584 ok, 58 übersprungen; mit `RESTTA_DATA=/mnt/d/Games/stta/restta` 642 ok, 0 Fehler. Die 13 Tests weniger als unter Windows sind die Differenztests gegen Windows-Bibliotheken (10 aus Welle 2, dazu `%f` gegen msvcrt.dll, `asctime` und `UuidFromStringA` aus `w3-plt`).

### Behobene Brüche

- `render::kDefaultFogColour` stand als `inline constexpr` in `render/blend_state.h` und in `render/scene_state.h` (beide Welle 2, gleicher Wert `0x00ca6138`). Jede Übersetzungseinheit mit beiden Headern brach mit "redefinition" ab; `w3-renderer` hatte das in `gl_renderer.cpp` per `#define` umgangen. Behoben: `scene_state.h` bindet `blend_state.h` ein und definiert die Konstante nicht mehr, der Umweg in `gl_renderer.cpp` ist entfernt. `tests/test_schnittstellen.cpp` bindet jetzt beide Header ein und prüft das bei jedem Build. Die öffentliche Schnittstelle von `scene_state.h` ist unverändert.
- Sonst keine Brüche: Kein Paket bindet ein anderes Welle-3-Paket ein, alle gleichnamigen Hilfstypen der Tests (`World`, `Rig`, `Feed`, `FakeTypes` ...) liegen in anonymen Namensräumen, die Werkzeuge sind eigene Exes. Alle 116 geänderten oder neuen Dateien unter `engine/` gehören zu einem Paket (abgeglichen gegen die 14 Dateilisten) oder zu diesem Bruch.
- Öffentliches Repo: Kein Text aus `LocaleData.eng` oder den `missiontext.eng` steht in den neuen Dateien (Abgleich über Stücke von 24 Zeichen); Zeichenketten über 12 Zeichen, die in den Spieldateien vorkommen, sind nur Abschnitts- und Typnamen (`[LocaleStrings]`, `[Objectives]`, `ST_UNIT_TYPE_`).

### Befunde für den nächsten Architektur-Schritt (Spezifikationen nicht geändert, Abschnitt 11)

Einzelheiten und Belege stehen in den Berichten der Pakete und in den Kommentaren am Code.

- `start-schleife.md`: 4.3 `loading_frame` holt jetzt Systemnachrichten (`pump`, ohne Auslieferung); 3.7 Spalte "Film" gilt nur für die Wurzel Art 1 über das Front End (Modus 4 zeigt Bildschirm `0x32`, dann `0x23`); 3.8 im Tick, in dem die Blende ihr Ziel erreicht, wird keine Lautstärke gesetzt; 3.5.4 und 3.7 Art 2: die Wurzel ruft `0x538140` nicht auf; 4.3 `FlowHost` an `game/flow.h` angleichen. Die Marke `START` folgt direkt auf `profile_clock_reset` (Anteil 0/0 im Original).
- `ton-video.md`: Videotabelle `0x58cf04` hat drei Zeiger ohne abschließende 0; 3.3 eine kaputte `sounddef.txt` lässt `game_init` scheitern (Spiel startet nicht), "Spiel läuft weiter" gilt nur für einzelne Töne; 4.2 Skizzen durch `SoundDefTable`, `MusicData`, `MusicStream` ersetzt.
- `dateien-formate.md`: 3.5 die GUID-Meldungen `0x56d830` und `0x56d7cc` werden nie erreicht (immer `0x56d890`); Pflichtfelder und Vorgaben in `fn_4af440` (Name fehlt: "UnNamed", `-1` als Wert wird abgelehnt); `%f` der CRT rundet erst auf 17 Stellen, dann auf 6 Nachkommastellen; 2.5 `missiontext.ger` enthält Bytes über `0x7f`; in allen 24 `.ger`-Missionstexten enden Abschnitte an leeren Werten (297 Schlüssel nie gelesen); 4.2 `Settings` als freie Funktionen, Registry in `platform/registry.h`.
- `grafik-assets.md` und `oberflaeche.md`: Bildliste eines Rahmens steht umgekehrt zur Datei (`0x539e90` hängt vorn an), `find_id` und `box_by_id` liefern bei doppelter Kennung das letzte Bild der Datei; Rahmen werden in umgekehrter Dateireihenfolge gezeichnet (`0x53b030`); 8 Bilder in `interface.b2d [F70]` verweisen auf die fehlende UId 261; Knopfboxen 100 normal, 101 gedrückt, 102 Zeiger darüber; Bit 0 heißt unsichtbar, Bit 2 aktiv (3.3 und 4.3 falsch); B2D-Knöpfe lösen ohne Verzögerung beim Loslassen aus; Ereignisarten des Treffertests 3 bis 8 (Frage 5); Texturkennungen ab 1, `purge` macht alle Kennungen ungültig; Detailwerte außer 0, 1, 2 ändern nichts.
- `renderer.md`: 3.6 NearBlend nimmt den Bezugswert aus Punkt 0 der Clip-Ebenen (`0x100badf4` geschnitten, `0x100baf74` ungeschnitten); `render_line_view_1000a050` setzt keine Mischzustände; 3.9 Kennungen ab 1; 3.12 Streaming-Textur als `create_streaming`/`update_rgba`.
- `welt-terrain.md`: 2.4 MATS-Texturverweis ist 0x104 Byte, nicht 0x108; 2.5 FOBI+0x00 ist der Instanzname, FOBJ+0x38 fehlt in der Tabelle, Klassenwert ist u32; 3.7 `ray_triangle_hit_549880` ist einseitig und liefert die quadrierte Entfernung, `fn_548fb0` prüft nur Teil 0; Bodenhöhe sollte Brücken über Kartenobjekte mit Maske `0x40` einbeziehen.
- `eingabe.md`: E 3.10 Grundwinkel der Voreinstellung ist `acos(y/Länge)`, negiert bei `x > 0`; Winkel in (-2pi, 2pi]; `+0x28..+0x30` ist der Augpunkt; E 3.8 mit Bit `0x200` kehrt `st_user_input_47ca70` in jedem Bild zurück; E 4.3 das Rad zählt nur das Vorzeichen (±10 je Takt).
- `objekte-einheiten.md`: Leser der Unit-Zeile ist `fn_4af440` (Frage 6); Tragfähigkeitszeilen 0 und 1 korrigiert, `TooMany` mit den Daten unerreichbar; Rangnamen vermutlich `line424` bis `line432`.
- `ki-missionen.md`: Kantenbit 256 ist die Portalmarke aus dem Editor (8906 von 8907 Paaren); ein Ring hat höchstens 39 Ecken; `region_at` ist 3D; 2.7 Absatzregel der Missionstexte: eine Zeile `.` ergibt nur einen Zeilenumbruch; 2.8 `visitors` ist in 4 Dateien belegt; `0x52b5d0` nullt nicht alle Felder.
- `architektur.md` 11: `RESTTA_ONLY` von `w3-navnetz` braucht zusätzlich `^world/frustum[.]cpp` (`SphereTree::frustum_walk` ruft `world::classify`).

### Offen nach Welle 3

- Zusammenbau: `app::Engine` setzt `FlowHost` noch nicht um, `StartupOptions::root_from_flow` ist aus. Darum schreibt heute nur `app/startup.cpp` die ROOT-Marken und Video-Zeilen. Beim Einbau doppelte Videoliste beachten (`app/startup.cpp` und `game/flow.h` `kIntroMovies`; beide durch die Videotabelle `0x58cf04` ersetzen). Ebenfalls nicht eingebaut: `config::Settings`, `game_data::LocaleTable`, Renderer mit `TextureRegistry`, `input::InputSampler` mit `ui::UiRoot`.
- Zwei Leser der Unit-Zeile: `game_data/platoon_file` liest die 29 Felder roh in `SavedUnit`, `game/units/soldier` (`parse_unit_value`, `format_unit_value`) dasselbe Format noch einmal; Regel "ein Format, ein Leser" verletzt. Dabei schreibt `soldier.cpp` `%f` über `snprintf` statt über das gegen msvcrt.dll geprüfte `game_data::format_crt_f6` (verschieden bei Gleichständen wie 2^-7).
- `GlBackend` merkt sich die gebundene Textur; nach `glDeleteTextures` kann GL denselben Namen neu vergeben, dann überspringt `bind_texture` das Binden. Heute umgangen per Absprache (`bind_texture(0, false)` vor dem Freigeben); Vorschlag `GlBackend::invalidate_texture()` oder Ungültigmachen in `begin_frame`.
- Vier Pakete wünschen sich `data::Ini::line_of(section, key)` für Diagnosen mit Zeile (`w3-text`, `w3-config`, `w3-b2d`, `w3-sound`); bis dahin haben die Diagnosen Zeile 0 oder lesen den Text ein zweites Mal.
- Kleine Nahtstellen: `adpcm_block_frames` doppelt in `audio/music_stream.cpp` und `audio/wav.cpp`; Startablauf- und Profiler-Tests liegen in `tests/app/test_command_line.cpp` (kein `test_startup.cpp` in der Liste); `render/display.h` bindet `platform/platform.h` aus einem Nicht-GL-Teil ein (Modulkarte sagt "platform nur GL-Teil"); `GlBackend::draw_lines` fehlt (Linien als Band aus zwei Dreiecken); Wunsch an `loop.h`: Zugriff auf `FpsStats` der Mess-Uhr und `dropped_ticks`.
- Für den Auftraggeber: `restta.ini` in einem nicht schreibbaren Spielordner (Program Files) wird nie angelegt, jeder Start liest dann die Registry; Ausweg Benutzerordner nicht entschieden. Kommentarkopf von `restta.ini` englisch und ASCII, bitte bestätigen. `game_data/platoon_file.cpp` enthält die Kopfzeilen der `.plt` als Formatkonstanten, darunter `// Blue Tongue Software (c) 2000` (Dateiformat, ohne sie keine byte-gleiche Datei), bitte entscheiden, ob das im öffentlichen Repo bleiben darf.
- Nicht geprüft: Ein im Neubau gespeicherter Zug lädt im Original und umgekehrt (Regel 9, Start des Originals verboten); XP-Testrechner: `restta_texview`, `restta_scenetest` und die Schleife auf der GeForce 7800 GTX (OpenGL 2.1.2).
- Build-Ordner: Alle 14 Pakete haben ihre Ordner am Ende selbst gelöscht (Zusatz der Orchestrierung), entgegen architektur.md 11 ("liegen lassen, bis die Integration löscht"). Für Welle 4 eine Regel festlegen. Liegengeblieben ist nichts.
- `w3-b2d` hat beim Aufräumen alle `*.py` im Wurzelordner seines Scratchpads gelöscht (Temp, außerhalb des Repos); Dateien anderer Sessions könnten betroffen sein.

## Vorschlag Welle 4: bis Meilenstein 3 "durch die Menüs klicken"

Ziel: `restta` zeigt Hauptmenü, Trainingsauswahl und Kampagnenseiten bis zur Missionsauswahl, mit Maus und Tastatur bedienbar, Blende zwischen den Bildschirmen. Vorher ein Architektur-Schritt, der die gemeinsamen Header schreibt, damit die Pakete unabhängig bauen.

Architektur-Schritt vor Welle 4 (kein Paket):

- Header einfrieren: `ui/text.h` (Schrift-Layout und Zeichnen über `Canvas`), `ui/screen.h` (`Screen`, `ScreenManager`, `on_child_closed`, Blende über `game/fade.h`), `ui/cursor.h`, `mission/level_table.h`, `game/units/type_catalog.h` (setzt `UnitTypeLookup` um), `audio/sound_system.h`.
- `data/ini.h` um `line_of(section, key)` ergänzen (vier Pakete warten darauf), `GlBackend::invalidate_texture()`, Befunde oben in architektur.md 16 eintragen, Regel für Build-Ordner und `RESTTA_ONLY` mit `frustum.cpp`.

| Paket | Inhalt | Dateien (unter `engine/`) | Abnahme |
|---|---|---|---|
| `w4-zusammenbau` | `app::Engine` setzt `FlowHost` um (`root_from_flow`, eine Videoliste), besitzt `Settings` (`restta.ini`), `LocaleTable`, Renderer mit `TextureRegistry` und `GlTextureBackend`, `InputSampler`; Eingabe-Phase an den obersten Bildschirm; Zeichenebenen Oberfläche, Blende | `app/engine.*`, `app/startup.*`, `app/flow_host.*`, `main.cpp`, `tests/app/test_engine_flow.cpp` | `restta --frames 120 --background` Exit 0, Log mit genau einer Folge ROOT-Marken aus `Flow` und `Changing to ... resolution`; `restta.ini` entsteht in einem Temp-Spielordner; Test mit erfundenem `FlowHost`-Ablauf |
| `w4-canvas` | Renderer-Adapter für `ui::Canvas` (Bildschirm-Polygone, Texturen über das Register), Schrift-Layout und Zeichnen (`ui/text.h`), Knopfbeschriftung und Text im Eingabefeld | `render/canvas_renderer.*`, `ui/text.cpp`, `tests/ui/test_text.cpp`, `tools/render/menushot.cpp` | `restta_menushot` zeichnet das Hauptmenü mit Willkommenszeile über GL; Pixelvergleich gegen `gegenprobe-off-all-12s.png` wie bei `w3-b2d` (Abweichung unter 1 je Kanal); Text-Tests mit `RecordingCanvas` |
| `w4-bildschirme` | `ScreenManager` mit Blende zwischen Bildschirmen, Bildschirm aus einem B2D-Rahmen mit Knöpfen, Ladebildschirm | `ui/screen.cpp`, `ui/screen_manager.*`, `ui/b2d_screen.*`, `tests/ui/test_screen.cpp` | Tests: Wechsel, Schließen mit Ergebnis an den Elter, Blende in Ticks wie `fade_step`, Knöpfe aus `interface.b2d` mit Daten |
| `w4-frontend` | Front-End-Task `0x22` mit Modi 0, 1, 3, 4; Hauptmenü `0x23`, Trainingsauswahl `0x31`, Kampagnenseiten `0x28` bis zur Missionsauswahl; Spieltexte aus der Locale | `ui/frontend/*`, `tests/ui/frontend/*` | Klickfolge per erfundenem `InputFrame` bis zur Missionsauswahl (Test); Lauf mit `--debug` und Klicks von Hand auf dem Build-Rechner, Screenshots je Bildschirm |
| `w4-cursor` | Cursortabelle `0x565e98` als Exe-Tabelle, Animation, Zeichnen, Tooltips (U U9); Windows-Pfeil verstecken | `ui/cursor.*`, `ui/cursor_table.*`, `tests/ui/test_cursor.cpp` | Datentest jeder Tabellenzeile gegen die Exe; Animation in Ticks |
| `w4-level` | Leveltabelle `0x596478` (25 Einträge) und Kampagnenablauf als Exe-Tabelle, Missionsdateien für die Auswahl (Namen, Texte über `mission_text`) | `mission/level_table.*`, `mission/campaign.*`, `tests/mission/test_level_table.cpp` | Datentest gegen die Exe; jede Mission findet ihre Dateien in der Installation |
| `w4-typkatalog` | Typkatalog `0x58e9f0` (214 Einträge) und Modellnamen als Exe-Tabelle, setzt `UnitTypeLookup` um | `game/units/type_catalog*.{h,cpp}`, `tests/game/test_type_catalog.cpp` | Datentest gegen die Exe; `check_platoon_types` und `resolve_mission_interface` über alle Dateien ohne Diagnose |
| `w4-zug` | ein Leser der Unit-Zeile: `soldier_from_saved`/`to_saved` über `SavedUnit`, `format_crt_f6` nach `data/print.*`, Textcodec in `soldier` entfällt | `data/print.*`, `game/units/soldier.*`, `game_data/platoon_file.*`, Tests dazu | Rundlauf aller `platoons/*.plt` byte-gleich über `Soldier`; Differenztest `%f` bleibt grün |
| `w4-ton` (optional, Meilenstein 4) | Tontabellen `0x597c78`, `0x59e218`, `0x5a3398` als Exe-Tabellen, `audio::SoundSystem` mit Musik und Knopfklick | `audio/sound_system.*`, `audio/sound_tables.*`, `tests/audio/test_sound_system.cpp` | Datentest gegen die Exe; Menümusik spielt in `restta` (von Hand angehört) |
| `w4-methodik` | erster Stand von `docs/methodik.md` (Meilenstein 9) | `docs/methodik.md` | vom Auftraggeber gelesen |

`w4-frontend` hängt von `ui/screen.h`, `ui/text.h`, `ui/cursor.h` und `mission/level_table.h` nur über die eingefrorenen Header ab und kann darum parallel zu `w4-bildschirme`, `w4-canvas`, `w4-cursor` und `w4-level` laufen. Das gilt fürs Übersetzen, nicht fürs Linken: Unter dem eigenen `RESTTA_ONLY` fehlen die Umsetzungen der Nachbarpakete. Darum testen `w4-frontend` und `w4-zusammenbau` gegen eigene Attrappen in ihren Testdateien (`ScreenManager`, `Canvas`, Leveltabelle), und das echte Zusammenspiel samt Klickfolge im Fenster prüft erst die Integration von Welle 4.
