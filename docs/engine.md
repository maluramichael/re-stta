# Eigene STTA-Engine (Branch `engine`, #3251)

Entscheidungen (30.11.2026): Neubau von Grund auf in modernem C++, eigener Worktree-Branch `engine`, am Ende Merge auf `master`. Ergebnis: eine saubere Engine und eine einzige Exe, die man in den Ordner einer vorhandenen Installation legt und die das Spiel mit deren Dateien spielt. OpenGL, läuft auch unter Windows XP (XP-Testrechner), kein Image, keine Hooks, kein Code aus Original-Exe oder -DLL, kein Rückfallweg.

Der bisherige Nachbau (`src/re`, `src/d3d`) und die Docs in `docs/` sind die Referenz für Verhalten und Formate. In die Engine wird daraus nichts kopiert, was an Adressen hängt: keine `at<T>(p, offset)`, kein naked asm, kein `re::orig`/`re::global`. Jede Struktur bekommt Namen und `static_assert` auf Größe, wo ein Dateiformat sie vorgibt.

Weitere Wünsche (30.11.): Multiplattform, das Spiel soll am Ende auch unter Linux und macOS laufen. Gebaut wird mit vielen parallelen Agents (je Subsystem), am Ende integriert und schleift ein einzelner Agent alles zusammen.

## Plattformen und OpenGL

- Ziel ist OpenGL 2.1 mit GLSL 1.20 als gemeinsamer Nenner: XP-Testrechner (XP SP3, GeForce 7800 GTX) meldet `2.1.2` (Lauf 30.11., `restta.log`), macOS bietet im Legacy-Kontext 2.1, Build-Rechner (RTX 3090) 4.6. Keine Funktionen über 2.1, Erweiterungen nur mit Prüfung und Ersatzweg.
- Plattformschicht `engine/platform/platform.h` mit je einem Backend: Win32 (`win32.cpp`, `win32_audio.cpp`, `win32_system.cpp`; ab XP, WGL, waveOut) und SDL2 für Linux und macOS (`sdl2.cpp`, `posix.cpp`), siehe Abschnitt Grundlage. Spielcode sieht nur die Schnittstelle.
- Dateinamen: Die Spieldateien mischen Groß- und Kleinschreibung, das Original öffnet sie unter Windows ohne Rücksicht darauf. Unter Linux und macOS braucht die Dateischicht eine Suche ohne Groß-/Kleinschreibung, darum öffnet Spielcode Dateien nur über die Engine-Dateischicht, nie direkt.
- Bytereihenfolge: Alle Ziele sind little endian (x86, x64, ARM64). Formate werden trotzdem feldweise gelesen, nicht per `memcpy` in Strukturen mit Compiler-Auffüllung.

## Arbeit mit vielen Agents

1. Grundlage (ein Agent, vor allen anderen): Gerüst, Plattformschicht, Dateischicht, Log, Mathematik, Testrahmen, CMake für alle Plattformen, und je Subsystem eine Schnittstelle (Header) mit kurzer Spezifikation aus Docs und Nachbau.
2. Wellen paralleler Agents: je Subsystem ein Agent in eigenem Worktree, der gegen die Schnittstelle baut und Tests mitliefert. Er liest den Nachbau (`src/re`, `src/d3d`) und die Docs als Beleg, kopiert aber keine adressbasierten Muster.
3. Integration (ein Agent): führt die Zweige zusammen, behebt Brüche, schleift nach, prüft Läufe auf dem Build-Rechner und XP-Testrechner.

## Regeln

- Code in `engine/`, CMake-Ziele `restta` (Spiel), `restta_core` (Kern und systemnaher Plattformteil) und `restta_tests` (`engine/CMakeLists.txt`). Unter Windows: Win32, Laufzeit statisch, Subsystem 5.01 mit `xp_thunks` wie die übrigen Ziele; `tools/check_xp.py work/xp build/Release/restta.exe` muss passen (XP-DLLs in `work/xp` des Haupt-Checkouts, `opengl32.dll` vom XP-Testrechner geholt).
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
| 7 | Rest: alle Einsätze, Spielstände, Briefings (Videos seit Entscheidung 13.26 nicht mehr) | Kampagne spielbar |
| 8 | Merge auf `master` | Exe ersetzt Starter und Nachbau, README aktualisiert |
| 9 | Methodik-Dokument (Wunsch 30.11.): wie das Spiel nachgebaut wurde, vom Reverse Engineering bis zur eigenen Engine, als Vorlage für andere Spiele | `docs/methodik.md`, deutsch (Regel für `docs/`) und für Außenstehende lesbar |

Reihenfolge innerhalb eines Meilensteins: erst Format und Verhalten aus Docs und Nachbau belegen (Adresse, Funktion), dann die saubere Fassung schreiben, dann gegen das laufende Original vergleichen.

## Grundlage (30.11.)

Gemeinsame Basis, auf der die Subsystem-Agents bauen. Alles unter `engine/`, Namensraum `restta`.

### Module

| Datei | Inhalt |
|---|---|
| `core/log.h` | `restta::log::info/warn/error/debug` (printf-Form), Datei `restta.log` neben der Exe, Zeitstempel ab Start, Stufen, wahlweise stderr, Senke für Tests. Jede Zeile geht in einem `fwrite` raus, damit auch der Ton-Thread loggen darf. |
| `core/files.h` | `files::FileSystem`: Wurzeln in Suchreihenfolge (Spielordner, später CD-Ersatz), Spielpfade mit `/` oder `\`, Suche ohne Groß-/Kleinschreibung, `read_all`, `read_text`, `open` (`files::Stream` zum stückweisen Lesen), `list`, `write_all` (legt fehlende Ordner an, findet vorhandene ohne Groß-/Kleinschreibung). Dazu `files::normalize` und `files::iequals`. Nicht threadsicher (Zwischenspeicher der Ordnerinhalte). |
| `core/binary.h` | `BinaryReader`: little endian feldweise (`u8` bis `u64`, `i8` bis `i64`, `f32`, `f64`, `bytes`, `fixed_string`, `cstring`, `sub`, `seek`, `skip`). Fehlermodell: Lesen über das Ende liefert 0, setzt ans Ende, `ok()` bleibt false; Parser prüfen `ok()` am Schluss. Dazu `load_le16/32`, `store_le32`. |
| `core/text.h` | `text::LineReader` (`\r\n`, `\n`, `\r`; `next_data` überspringt leere Zeilen und Zeilen mit `//`), `text::TokenReader` (Wörter über Zeilen hinweg wie `fscanf`), `parse_int/i64/u32/float/double` (ganzes Feld, `+` erlaubt, Dezimalpunkt unabhängig vom Gebietsschema), `split_ws`, `split`, `trim`, `unquote`, `parse_section`, `parse_key_value`. Bytes bleiben Latin-1. |
| `core/math.h` | `vec2/3/4`, `mat4` spaltenweise wie OpenGL (`translate`, `scale`, `rotate_x/y/z`, `rotate`, `ortho`, `frustum`, `perspective`, `look_at`, `inverse`, `transpose`, `transform_point/dir`), `deg_to_rad`, `clamp`, `lerp`, `near_equal`. |
| `core/clock.h` | `FixedClock`: feste Schritte (Standard 1/30 s), höchstens `max_steps` je Aufruf, Rückstand nach langen Pausen wird verworfen (`dropped()`), `alpha` für Zwischenbilder, `wait_seconds` zum Schlafen. Bekommt die Zeit von außen, darum ohne Uhr testbar. |
| `core/tone.h` | `SineTone` für Ton-Tests (`restta --tone`). |
| `platform/platform.h` | Schnittstelle zum System, siehe unten. |
| `platform/gl.h` | OpenGL-Kopf für alle Systeme (Windows: `windows.h` zuerst, macOS: `OpenGL/gl.h`). |
| `main.cpp` | `restta_main`: Argumente, Spielordner, Log, Fenster, Ton, Hauptschleife mit `FixedClock`. Esc beendet, bis es Menüs gibt. |

Belege für die Formate, auf die die Leser zugeschnitten sind: `docs/formate.md` (Lader `0x4aff40`, `0x4b0980`, `0x495d00`, Spielstand `0x4afa00`/`0x403550`) und `docs/locale.md` (`locale_load` `0x4017e0`). Die 30-Hz-Schrittlänge stammt aus `engine_init` `0x533910` (`0x3d088889` = 1/30, laut `docs/start-und-schleife.md` vermutlich Frame-Schritt); ob das Original fest tickt, ist nicht belegt.

### Plattformschicht `platform/platform.h`

- Zeit: `now_seconds` (monoton), `sleep_ms`. Win32 stellt den Zeitgeber auf 1 ms (`timeBeginPeriod`), solange ein Fenster offen ist.
- Dateisystem (native Pfade, nur für `core/files`): `path_kind`, `file_exists`, `list_dir`, `make_dir`, `remove_file`, `remove_dir`, `exe_dir`, `current_dir`. Kein `std::filesystem`: dessen Teil in der statischen MSVC-Laufzeit braucht vermutlich Vista-Funktionen (nicht geprüft, darum gemieden).
- Eingabe: `Window::pump` holt die Systemnachrichten, `Window::poll_event` liefert `Event` (`Quit`, `KeyDown`/`KeyUp` mit `repeat`, `Text` mit Unicode-Codepoint, `MouseMove`, `MouseDown`/`MouseUp`, `MouseWheel` in Rasten, `FocusGained`/`FocusLost`, `Resized`). `Window::input()` hält den Zustand (`InputState`: 256 Tasten, Maustasten, Position, Fokus; bei Fokusverlust ist alles losgelassen).
- Tastencodes `Key`: Werte der PC-Scancodes Satz 1 mit `0x80` für erweiterte Tasten, also wie DirectInput `DIK_*`. Grund: Das Original liest die Tastatur als 256-Byte-Zustand per `GetDeviceState(256, ...)` (`input_read_devices` `0x532e30`, `docs/eingabe.md`), Belegungen aus dem Original passen damit ohne Umrechnung. Maustasten als Bits wie im Gerätefeld des Originals (1 links, 2 rechts, 4 Mitte, `docs/eingabe.md`).
- Fenster: `WindowConfig` (640x480 wie das Front End, `game_init` `0x401e70`; `fullscreen`; `activate = false` öffnet ohne Fokus für Testläufe), `set_fullscreen` (Win32: Moduswechsel per `ChangeDisplaySettingsA`, sonst randloses Fenster über den ganzen Bildschirm; beim Wegschalten Desktop-Modus zurück), `set_vsync`, `size`, `gl_info`, `gl_proc` (Funktionen über OpenGL 1.1).
- Ton: `AudioDevice::open(AudioSpec, AudioCallback)`: int16 verschränkt, Rückruf im Ton-Thread. Win32 über `waveOut` (winmm, vier Puffer, eigener Thread mit `CALLBACK_EVENT`), SDL2 über `SDL_OpenAudioDevice` (Rate und Kanäle erzwungen, nur die Puffergröße darf abweichen). Kein Gerät ist kein Fehler: Warnung im Log, das Spiel läuft ohne Ton.
- Einstieg: Das Backend definiert `WinMain` bzw. `main` und ruft `restta_main(argc, argv)`.

Backends: `win32_system.cpp` (Zeit, Dateien) bzw. `posix.cpp` gehören zu `restta_core`; `win32.cpp` und `win32_audio.cpp` bzw. `sdl2.cpp` (nur außerhalb von Windows) gehören nur zu `restta`. `input_state.cpp` ist für alle gleich. Win32 nutzt nur Funktionen, die es unter XP SP3 gibt, Ton über winmm statt DirectSound, weil `tools/check_xp.py` winmm gegen die DLL vom XP-Testrechner prüfen kann.

### Bauen und testen

```sh
# Windows (Build-Rechner)
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta_tests
RESTTA_DATA=D:/Games/stta/restta build/Release/restta_tests.exe     # ohne RESTTA_DATA werden die Datentests übersprungen
uv run --no-project python -I tools/check_xp.py ../re-stta/work/xp build/Release/restta.exe build/Release/restta_tests.exe
cp build/Release/restta.exe D:/Games/stta/restta/ && D:/Games/stta/restta/restta.exe --frames 60 --background

# Linux (WSL Ubuntu-24.04): außerhalb von Windows bindet die Wurzel-CMakeLists nur engine/ ein
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release && cmake --build build/linux -j8
RESTTA_DATA=/mnt/d/Games/stta/restta build/linux/restta_tests
```

Argumente von `restta`: `--frames N` (nach N Bildern beenden), `--data ORDNER` (sonst Ordner der Exe, dann `RESTTA_DATA`, dann Arbeitsverzeichnis), `--fullscreen`, `--background` (ohne Fokus), `--tone` (0,5 s Sinus 440 Hz), `--nosound`, `--debug` (jedes Ereignis ins Log). Später dazugekommen (vollständige Liste im Kopf von `engine/app/command_line.h`): `--settings`, `--click`, `--key`, `--shot` (Welle 4 und 5), `--script DATEI` und `--debug-dir ORDNER` (Abschnitt Debug-Schnittstelle, 3.12.), `--mission NAME` (direkt in den Einsatz NAME der Leveltabelle, Front End und Filme entfallen; unbekannter Name: Exit-Code 1) und `--seed N` (Saat jedes Einsatzes, ohne Schalter die Uhrzeit; Logzeile "Zufall: Saat N"), beide seit Welle 6.

Testrahmen `engine/tests/test.h`: `TEST("name") { CHECK(...); CHECK_EQ(a, b); CHECK_NEAR(a, b, eps); REQUIRE(...); }`, `SKIP("grund")`, `test::data_dir()` (aus `RESTTA_DATA`, leer ohne), `test::temp_dir("name")` (frischer Ordner unter `restta_tests_<zeit>` im Temp-Verzeichnis, je Lauf eigener Ordner, am Ende gelöscht). Jede `.cpp` in `engine/tests/` wird automatisch Teil von `restta_tests`; ein Argument filtert nach Teil des Testnamens. Die Datentests prüfen gegen die Installation: `units/st_promote.txt` (56 Zahlen, `0x4aff40`), `units/st_db_attr.txt` (Kopfzeile mit `//`, Typen ab 0 fortlaufend, alle Felder Zahlen), `Locale/LocaleData.eng` (`[LocaleStrings]`, Schlüssel ab `line0` fortlaufend), Prüfsumme aller `platoons/*.plt` (`0x403550`, Bytes ohne Vorzeichen addiert wie im Nachbau `src/re/game/checksum.h`).

Befund beim Testen: `units/st_db_attr.txt` enthält Werte wie `2684420160`, die nicht in int32 passen (vermutlich Bitmasken der Beziehungsspalten, nicht verifiziert). Der Lader `0x4b0980` liest per `sscanf` mit dem Format bei `0x56b428`; welches Format diese Spalten haben und was dabei herauskommt, muss der Agent für die Einheitenwerte am Format-String belegen. `text::parse_u32` und `text::parse_i64` liegen bereit.

### Stand der Prüfung (30.11.)

- Windows: `restta` und `restta_tests` bauen ohne Warnung (`/W4`). `restta_tests`: 28 ok mit `RESTTA_DATA`, ohne 23 ok und 5 übersprungen. `check_xp.py`: beide "XP ok". Lauf in `D:/Games/stta/restta` mit `--frames 60 --background`: Exit 0, Log mit Spielordner, OpenGL 4.6 (RTX 3090), `glCreateShader` vorhanden, `waveOut` 22050 Hz offen, 60 Bilder.
- Linux (WSL Ubuntu-24.04, g++ 13.3, CMake 3.28): `restta_core` und `restta_tests` bauen ohne Warnung (`-Wall -Wextra`), 28 ok mit `RESTTA_DATA=/mnt/d/Games/stta/restta`. Die Suche ohne Groß-/Kleinschreibung prüft der Test im Temp-Ordner (`/tmp`, ext4); `/mnt/d` ist DrvFs und taugt dafür nicht.
- `restta` unter Linux: SDL2 fehlt in WSL, CMake baut dann nur Kern und Tests und warnt mit den Paketnamen. Einmalig nötig: `sudo apt install libsdl2-dev libgl-dev` (OpenGL-Kopf und `libGL.so` sind schon da). Geprüft ohne Installation: `sdl2.cpp` und `main.cpp` mit den Köpfen aus dem heruntergeladenen und nur entpackten Paket `libsdl2-dev` 2.30.0 übersetzt (ohne Warnung) und gegen `restta_core` gelinkt; offen bleiben dabei nur SDL- und GL-Symbole. Gelaufen ist `restta` unter Linux noch nicht.
- macOS: nicht gebaut. `posix.cpp` hat den macOS-Zweig (`_NSGetExecutablePath`), Gleitkomma liest `text` per `strtod`, weil ältere libc++ kein `from_chars` für `float` kennen. Paket: `brew install sdl2`.

### Offen

- Vollbild auf dem Build-Rechner und XP-Testrechner nicht ausprobiert (Moduswechsel am Arbeitsplatz vermieden).
- `--tone` nicht angehört; belegt ist der Ton-Weg bis zum geöffneten Gerät, die Erzeugung durch den Test `tone: Sinus mit richtiger Frequenz`.
- Lauf auf dem XP-Testrechner mit der neuen Grundlage steht aus (Win32-Teile nur mit XP-API, `check_xp.py` passt).
- Je Subsystem eine Spezifikation liegt in `docs/engine/` (zehn Dateien), die gemeinsamen Schnittstellen-Header und der Wellenplan in `docs/engine/architektur.md`.
- Spielcursor: Das Fenster zeigt den Windows-Pfeil; das Original versteckt ihn (`main_wndproc` `0x4021b0`, `SetCursor(nullptr)`) und zeichnet einen eigenen. Gehört zur Oberfläche (Meilenstein 3).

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

## Vorbereitung Welle 4 (2.12.)

Architektur-Schritt vor zehn parallelen Paketen (Meilenstein 3, erster Ton, Methodik). Aufträge mit vollständigem Text: `work/welle4.json` im Haupt-Checkout (nicht im Repo); Übersicht in `docs/engine/architektur.md` 14.

### Eingefrorene Header (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `ui/text.h` | `FontId`, `TextStyle`, `TextureLookup`, `TextRenderer` (abstrakt), `FontSet` | `w4-canvas` |
| `render/canvas_renderer.h` | `CanvasRenderer`: `ui::Canvas` über `submit_screen_polygon` | `w4-canvas` |
| `ui/screen.h` | `Screen` (vollständig im Header), `ScreenHost` (abstrakt), `NameId`, `FrameSpec`, `FrameRefs` | `ScreenManager` (`w4-bildschirme`) |
| `ui/cursor.h` | `MouseCursor` | `w4-cursor` |
| `ui/frontend/front_end.h` | `FrontEndHost` (abstrakt), `register_front_end_class` | `w4-frontend`, `FrontEndHost` von der Engine (`w4-zusammenbau`) |
| `mission/level_table.h` | `LevelEntry`, `level_table()`, `training_levels()`, Suche inline | `w4-level` |
| `game/units/type_catalog.h` | `TypeEntry`, `type_table()`, `TypeCatalog` | `w4-typkatalog` |
| `audio/sound_system.h` | `SoundSystem`, `SoundConfig`, `Channel` | `w4-ton` |
| `video/video_table.h` | Videotabelle `0x58cf04` | fertig |
| `platform/display_mode.h` | `DisplayMode` als reiner Datentyp | fertig |

`tests/test_schnittstellen.cpp` übersetzt alle neuen Header in jedem Build und prüft ihre Konstanten und die inline-Suche der Leveltabelle.

### Nahtstellen aus Welle 3 (Verhalten unverändert, wo nicht anders gesagt)

| Nahtstelle | Lösung |
|---|---|
| Diagnosen ohne Zeilennummer (vier Pakete) | `data::Ini::line_of(section, key)`: Zeile des Schlüssels, den `get` findet, CR LF zählt einmal; Test in `tests/data/test_ini.cpp` |
| `GlBackend` hält gelöschte Texturnamen für gebunden | `GlBackend::invalidate_texture()`; `Renderer::destroy_texture` ruft es nach `glDeleteTextures` |
| Linien als Band aus zwei Dreiecken | `GlBackend::draw_lines` (`GL_LINES` wie `D3DPT_LINELIST`); `render/gl_renderer.cpp` zeichnet Linien damit. `restta_scenetest` (Lage, Breite, Schnitt der Linien) und `restta_gltest` unverändert grün |
| `adpcm_block_frames` doppelt | einmal öffentlich in `audio/wav.h`, mit der Klemme auf 0 aus dem Musikstrom (`parse_wav` lehnt `wSamplesPerBlock` unter 2 ohnehin ab); alle Ton-Tests mit Daten bitgleich grün |
| `render/display.h` band `platform/platform.h` ein | `platform::DisplayMode` in `platform/display_mode.h`, `platform.h` bindet ihn ein |
| zwei Videolisten (`game/flow.h`, `app/startup.cpp`) | Videotabelle `video/video_table.h/.cpp` mit Datentest gegen die Exe; `game::kIntroMovies` entfällt, die Wurzel nutzt `video::intro_movies()`. `app::intro_movies()` stellt `w4-zusammenbau` um |
| PNG-Schreiber nur im Werkzeug `restta_b2d_compose` | `assets/png.h/.cpp` (RGB und RGBA, Test `tests/assets/test_png.cpp`), `restta_b2d_compose` nutzt ihn; gebraucht von `restta_menushot` und `restta --shot` |
| Einstellungen bei nicht beschreibbarem Spielordner | `platform::user_config_dir()` (Entscheidung 13.6), Wahl des Orts in `w4-zusammenbau` |
| `RESTTA_ONLY` von `w3-navnetz` ohne `frustum.cpp` | Korrektur in architektur.md 11 |
| Build-Ordner uneinheitlich | eine Regel in architektur.md 11: `build/<paket>`, am Ende genau dieser Ordner mit vollem Pfad gelöscht |

### Abweichungen vom Vorschlag oben (mit Grund)

- Alle Tests landen bei der Integration in einem `restta_tests`. Darum hängen parallele Pakete nur an abstrakten Schnittstellen, Daten, inline-Funktionen und übergebenen `std::span`/`std::function`; Attrappen dürfen kein Symbol eines eingefrorenen Headers definieren (Regel in architektur.md 7). Folgen: `ui/screen.h` ist nur Header (`Screen` vollständig, `ScreenHost` abstrakt mit `build_frame`), `ScreenManager` steht in `ui/screen_manager.h` von `w4-bildschirme`; `ui/text.h` trennt `TextRenderer` (abstrakt) von `FontSet`; die Suche in der Leveltabelle ist inline und arbeitet auf einer übergebenen Tabelle.
- Neuer gemeinsamer Header `ui/frontend/front_end.h` mit `FrontEndHost`: Das Front End braucht Dienste der Engine, `ui` darf `app` aber nicht kennen (Modulkarte). `w4-zusammenbau` setzt ihn mit Einhängern um, die die Integration füllt.
- Der Canvas-Adapter bleibt in `render` (architektur.md 10); dafür steht in der Modulkarte die einzige Ausnahme: `render/canvas_renderer` bindet `ui/canvas.h` ein.
- `w4-level` ohne `mission/campaign.*`: Die Debriefing-Punkte brauchen Einsätze und kommen später; Suche und `next_level` stehen inline in `level_table.h`.
- `w4-zug` ohne `data/print.*`: `game` darf `game_data` nutzen (Modulkarte), `format_crt_f6` bleibt in `game_data/platoon_file`. `platoon_file.*` ändert in Welle 4 niemand, damit Front End und Typkatalog parallel dagegen bauen.
- Videotabelle schon im Architektur-Schritt statt in `w4-ton`: Ihr einziger Nutzer ist die Wurzel, und so muss kein Welle-4-Paket `game/flow.*` ändern (das Front End liest dort nur Konstanten).
- Den Systemzeiger versteckt `w4-zusammenbau` (Plattform), nicht `w4-cursor`.
- `w4-zusammenbau` bekommt die Startschalter `--click`, `--key`, `--shot` und `--settings`, damit die Integration die Klickfolge bis zur Missionsauswahl ohne Fokus fahren, Bilder ansehen und `restta.ini` vom Testordner fernhalten kann.
- Abnahmen ohne Handgriffe: Logzeilen statt Anhören (`restta_soundtest`), Klickfolgen-Tests gegen Attrappen und `--click` statt Klicks von Hand, Prüfskript für `docs/methodik.md`.
- Keine Builds für andere Systeme in dieser Welle (30.11.: vorerst nur Windows auf dem Build-Rechner); der Code bleibt plattformneutral.

### Entscheidungen 13.6 bis 13.8 (vom Orchestrator gesetzt, vom Auftraggeber am 2.12. bestätigt)

- 13.6: Ist der Spielordner nicht beschreibbar, liegt `restta.ini` im Benutzerprofil (Windows `%APPDATA%/restta`, sonst `$XDG_CONFIG_HOME/restta` bzw. `~/.config/restta`, macOS `~/Library/Application Support/restta`).
- 13.7: Der Kopfkommentar von `restta.ini` ist englisch (so schreibt ihn `config/settings.cpp` seit Welle 3).
- 13.8: Die `.plt`-Kopfzeile mit dem Copyright-Vermerk bleibt als kurze Formatkonstante (byte-gleiche Spielstände), auch im öffentlichen Repo.

### Prüfung (Build-Rechner, 2.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`: 0 Warnungen (`/W4`), 0 Fehler.
- `restta_tests` ohne `RESTTA_DATA`: 601 ok, 0 Fehler, 62 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta`: 663 ok, 0 Fehler, 0 übersprungen (neu: `line_of`, Benutzerordner, PNG, Videotabelle, Header von Welle 4).
- Werkzeuge mit `--background`: `restta_gltest --frames 60` 274 Prüfungen ok, `restta_scenetest --frames 30` 1234 Prüfungen ok (Linien jetzt als `GL_LINES`), `restta_platformtest --frames 30` ok, `restta_texview --frames 30 --data D:/Games/stta/restta` 2244 Prüfungen ok, `restta_b2d_compose` schreibt sein PNG über `assets/png.h`; alle Exit 0.
- `restta.exe --frames 120 --background --data D:/Games/stta/restta`: Exit 0, Marken und drei Zeilen "Video übersprungen" wie nach Welle 3; im Spielordner entsteht keine `restta.ini` (Settings sind noch nicht eingebunden).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle sieben Exes: XP ok.
- Trockenbau aller neun `RESTTA_ONLY`-Ausdrücke der Aufträge mit den vorhandenen Dateien (je eigener Ordner, danach gelöscht): 9 von 9 ohne Warnung, `restta_tests` ohne und mit Daten grün, bei `w4-zusammenbau` auch `restta`. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Datei oder ein Präfix eines anderen Welle-4-Pakets, jeder Ausdruck trifft die eigenen Quellen und Tests.
- Andere Systeme nicht gebaut (ausgesetzt, 30.11.); `platform/posix.cpp` (`user_config_dir`) ist darum ungeprüft übersetzt.

## Welle 4 (2.12.)

Zehn Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle zehn fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Anders als nach Welle 3 ist jetzt alles zusammengebaut: `restta` zeigt das Hauptmenü, spielt die Menümusik und lässt sich mit dem eigenen Mauszeiger über Training oder Kampagne bis zur Einsatzbesprechung bedienen; LaunchTeam wählt den Einsatz und beendet das Front End mit dem Ergebnis "Einsatz starten". Meilenstein 3 ist damit erreicht (geprüft mit `--click` ohne Fokus, nicht mit der Hand), Meilenstein 4 bis auf das Anhören.

| Paket | Ergebnis |
|---|---|
| `w4-zusammenbau` | `app::Engine` mit Einstellungen (`restta.ini`, Ort nach 13.6, `--settings`), Locale, Renderer mit Texturregister und GL-Texturbackend, `InputSampler`; Wurzel aus `game/flow` über `EngineFlowHost` (`root_from_flow`, eine Videoliste); `EngineFrontEndHost`; Startschalter `--click`, `--key`, `--shot`, `--settings`; `MainLoop::dropped_ticks()`, `fps()` |
| `w4-canvas` | `render::CanvasRenderer` (Ebenen über die Tabelle `0x560990`, Beschneiden mit UV, Drehung), `ui::FontSet` (Umbruch, Blocksatz, Farbcodes `0x5acee4`, Schatten), Werkzeug `restta_menushot`; Willkommenszeile pixelgenau gegen das Original |
| `w4-bildschirme` | `ui::ScreenManager` (Stapel, Blende in Ticks, Schließen mit Ergebnis), `ui::FrameWidget` (B2D-Rahmen mit Knöpfen), Ladebildschirm `0x3b` mit Rahmenliste `0x58cec0` |
| `w4-frontend` | Front-End-Task `0x22` mit Modi 0, 1, 3, 4; Hauptmenü `0x23`, Trainingsauswahl `0x31`, neuer Zug `0x24`, Laden `0x25`, Übersicht `0x27`, Kampagnenseiten `0x28`, Optionen `0x36`; Exe-Tabellen Knopfnamen `0x58bb28` und Rahmenliste `0x58b948` |
| `w4-cursor` | Cursortabelle `0x565e98` (31 Einträge), Animation in Ticks wie auf dem x87, Zeichnen, Tooltip mit `ToolTipBox` |
| `w4-level` | Leveltabelle `0x596478` (25 Einträge, jedes Feld gegen die Exe), `training_levels()` = C1M1A, C1M1D, C1M1B, C1M1C |
| `w4-typkatalog` | Typkatalog `0x58e9f0` (214 Einträge), `TypeCatalog`, Modellnamen der Soldaten und Waffen |
| `w4-zug` | ein Leser der Unit-Zeile: `soldier_from_saved`, `to_saved`, `save_slot`, `soldiers_from_platoon`/`soldiers_to_platoon` über `game_data::SavedUnit`; Rundlauf aller `.plt` byte-gleich |
| `w4-ton` | Tontabellen `0x597c78` (812), `0x59e218` (31), `0x5a3398` (Sprachgruppen), `audio::SoundSystem` (Effekte, Musik, Lautstärken), Werkzeug `restta_soundtest` |
| `w4-methodik` | erste Fassung von `docs/methodik.md` (Meilenstein 9) |

### Prüfung der Integration (Build-Rechner, 2.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release). Mit `--clean-first` neu gebaut die neun Engine-Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`, `restta_menushot`, `restta_soundtest`: 0 Warnungen (`/W4`), 0 Fehler. (Die Warnungen des alten Nachbaus unter `src/re` gehören nicht zur Engine.)
- `restta_tests` ohne `RESTTA_DATA`: 726 ok, 0 Fehler, 88 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 814 ok, 0 Fehler, 0 übersprungen. Neu von der Integration: `tests/app/test_front_end_integration.cpp` (zwei Tests, siehe unten).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle neun Exes: XP ok.
- `restta.exe --frames 300 --background --settings <Temp>/restta.ini` im Testordner `D:/Games/stta/restta`: Exit 0, Marken wie nach Welle 3, "Tonsystem: 44100 Hz, 2 Kanäle, 12 Effekte der Ladegruppe 0x8", "Musik 6 gestartet", Schlusszeile 300 Bilder, 281 Ticks, 0 verworfen, 31,9 Bilder/s (vsync des Remote-Display-Adapters), 29,9 Ticks/s, beim Beenden "Musik 6: 410001 Frames geliefert" (9,3 s bei 44100 Hz, also die ganze Laufzeit).
- Klickfolge Training mit `--click 380,445,40 --click 112,318,90 --click 563,458,140 --click 156,474,190` (Punkte aus `docs/eingabe.md`): Exit 0, "Musik 3 gestartet" in der Übersicht, "Front End: Einsatz gewählt: C1M1A (Training)", danach Wechsel auf die Benutzerauflösung; 0 Ticks verworfen.
- Klickfolge Kampagne: ContinueGame bei 431,447 (SelectOption `PB5` bei 187 + 224, 389 + 38), dann c5 bei 563,458: Übersicht und Einsatzbesprechung der laufenden Kampagne.
- Läufe mit `--shot`: Das Foto liest 307200 Pixel einzeln und hält die Schleife je Foto 7 bis 10 s an; die Zahl der verworfenen Ticks in diesen Läufen sagt darum nichts über die Schleife.
- `restta.ini` entstand nur im Temp-Ordner (`--settings`); im Spielordner liegen nach den Läufen weder `restta.ini` noch PNG-Dateien.
- Bildvergleich Hauptmenü gegen `restta_menushot` von `w4-canvas` (das gegen den Screenshot des Originals geprüft ist): Fläche ohne Kopfzeile (30..640, 30..480) 0,000 je Kanal, also gleich. Feld der Willkommenszeile (70..240, 4..22): vor der Korrektur der Schrift (unten) 35,6 je Kanal, danach 2,3; der Rest ist der Schatten (siehe Offen).
- Nicht gelaufen: XP-Testrechner (XP), Linux, macOS (ausgesetzt, 30.11.).

### Screenshots

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `restta --shot` (Rückpuffer, 640x480, ohne Fensterrahmen):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle4-hauptmenue.png` | Hauptmenü komplett: Hintergrund, Federal Network, Leiste SelectOption mit sechs Knöpfen, Willkommenszeile mit dem Namen aus `inplay.plt` in der Schrift "text blocks", eigener Mauszeiger oben links | Versionszeile; Schatten der Willkommenszeile anders als im Original |
| `welle4-hauptmenue-blende.png` | sieben Bilder nach dem Klick auf Training: Ausblende der Bildschirmverwaltung halb dunkel, Trainingsknopf im Zustand gedrückt bzw. Zeiger darüber, Mauszeiger hell über der Blende | |
| `welle4-trainingsauswahl.png` | Trainingsauswahl `0x31`: vier Bilder mit Titeln und Haken, Überschrift, Abbrechen unten rechts | Abdunkeln der Trainingsbilder (Abweichung `w4-frontend`) |
| `welle4-training-uebersicht.png` | Übersicht `0x27` des Trainings: Hangar-Bild aus `planets.b2d`, Datum, Story-Text, Knöpfe | |
| `welle4-training-einsatzbesprechung.png` | Kampagnenseite `0x28` (Missionsauswahl mit LaunchTeam unten links): Rahmen der Besprechung, Karte, Zugplätze 1 bis 3, Required Items | Karte leer, Zugplätze leer, großer Textkasten leer, nur die ersten Zeilen der Besprechung im kleinen Kasten; Seiten gegenüber dem Original links und rechts vertauscht (im Original Text links, Karte rechts, `3175-brief-long-30s.png`); Kommas erscheinen als Apostroph |
| `welle4-kampagne-uebersicht.png` | Übersicht der laufenden Kampagne: Planet, Datum, Update-Text in Rot und Weiß, Knöpfe | Kommas als Apostroph |
| `welle4-kampagne-einsatzbesprechung.png` | Kampagnenseite `0x28` der Kampagne, wie beim Training | wie beim Training |
| `welle4-zwischenstand-*.png` | dieselben Bildschirme vor der Korrektur der Schrift (Willkommenszeile und Überschriften in Schrift 0) | |

Das erste Bild des Hauptmenüs vor der Korrektur (Bild 80) ist beim Aufräumen des Spielordners verloren gegangen; es zeigte dasselbe wie `welle4-zwischenstand-hauptmenue-schrift0.png`.

### Behobene Brüche

- Front End nicht eingesteckt: Die Pakete hatten `FrontEndHost`, `FlowHost`-Einhänger und Bildschirmverwaltung gegen Attrappen gebaut, `app::Engine` füllte keinen Einhänger. Folge: "Klasse 0x22 unbekannt", schwarzes Fenster. Behoben in `Engine::link_services` (`app/engine.cpp`): `register_front_end_class`, `FontSet` als Text, `level_table()`/`training_levels()`, `ScreenManager` aus `make_screens` (Texturen über das Register, Lautstärke der Blende an das Tonsystem, Blendenfläche aus der Anzeige), `CanvasRenderer` als Zeichenfläche (`begin_frame` je Bild), `level_index` für die Wurzel, Ton hinter `play_effect`/`play_music`/`stop_music`, `set_sfx_volume`, `close_sound_streams`. Schriften, Zeigerbilder und `ToolTipBox` lädt `Engine::load_surface` an der Marke "ROOT: Load Fonts" (`fonts_load_402dc0`); danach ist der Systemzeiger versteckt.
- Ton: Das Gerät öffnete mit 22050 Hz und lieferte nur den Sinus von `--tone`, `audio::SoundSystem` wurde nie angelegt. Jetzt öffnet `Engine::open_audio` mit der Rate aus Option `+0x20` (`sound_rate_for_quality`), initialisiert das Tonsystem mit den Lautstärken aus den Optionen und schaltet den Rückruf erst danach über ein `atomic<bool>` auf `Mixer::render` (vorher Stille, wie im Werkzeug `restta_soundtest`). `close_audio` schließt erst das Gerät, dann das Tonsystem. `SoundSystem::update` läuft je Tick in der Eingabe-Phase. Die Effekte der Ladegruppe 8 werden beim Öffnen geladen.
- Mauszeiger: Es gab keine Ebene für den Zeiger, und die Blende der Wurzel ging ohne Flush in den HUD-Durchgang, der nach Textur bündelt. Jetzt: `draw_fade` schickt die Blende sofort ab, danach zeichnet `draw_cursor` den Zeiger und den Tooltip als eigene Ebene vor `end_frame`; `MouseCursor::tick` läuft je Tick mit dem `InputFrame`.
- Schrift der Überschriften: `w4-frontend` zeichnete die Texte über `FrontEndScreen::draw_centered` mit Schrift 0, im Kommentar als `global_5b1910_get` belegt. `0x5b1910` ist aber Schrift 1 "text blocks" (`0x402da0` liest `0x5b190c[1]`; belegt von `w4-canvas`, `w4-cursor` und `w4-bildschirme`). Korrigiert in `ui/frontend/frontend_screen.cpp/.h`; Abweichung im Feld der Willkommenszeile von 35,6 auf 2,3 je Kanal.
- Neue Testdatei `tests/app/test_front_end_integration.cpp`: das Zusammenspiel, das die Pakete gegen Attrappen getestet haben, mit den echten Umsetzungen (`EngineFrontEndHost`, `ScreenManager` mit Blenden, `FontSet`, Leveltabelle, Task `0x22`) und den Klickpunkten der Läufe: Hauptmenü bis `mission_selected("C1M1A", true)` und Ergebnis `kFrontEndStartMission`, Weiterspielen bis zur Seite `0x28`. Ohne Fenster, mit `RecordingCanvas`.
- Sonst keine Brüche: keine doppelten Symbole, `tests/input/test_cursor.cpp` und `tests/ui/test_cursor.cpp` bauen nebeneinander. Hinweis zum Bauen: Eine neue Testdatei sieht der Visual-Studio-Build erst nach erneutem `cmake -S . -B build`.

### Ergänzungen an Headern in dieser Welle (additiv)

- `audio/sound_system.h`: `music_frames(track)` (`w4-ton`; von der Integration für die Logzeile beim Beenden genutzt).
- `app/loop.h`: `MainLoop::dropped_ticks()`, `fps()` (`w4-zusammenbau`).
- `app/engine.h` (nicht eingefroren): `fonts()`, `cursor()`, `sound()`, `sound_ready()`, Mitglieder `CanvasRenderer`, `FontSet`, `MouseCursor`, `SoundSystem`.

### Befunde für den nächsten Architektur-Schritt (Spezifikationen nicht geändert)

Einzelheiten in den Kommentaren am Code der genannten Dateien; in der Vorbereitung von Welle 5 in architektur.md 16 einzutragen.

- `oberflaeche.md`, `ui/screen.h`: Die Einblende ruft `0x404210(self, 0, 0, 1.0f, 0.4f)`, nicht `0x4041a0`; Ausblende `0x404210(self, 1, kennung, 0.0f, 0.4f)`; 0,4 s sind 13 Schritte, das Ziel steht im 14. Tick; Modus 2 setzt `0x52b9f0` (S 7 Frage 14); `name_table_lookup_4051e0` vergleicht mit `_strcmpi`; `0x405230` legt PB-Zeilen mit Wert ungleich 0 nicht an; `0x403610` versteckt alle Knöpfe sofort (`ui/screen_manager.h`, `ui/frame_widget.h`).
- `oberflaeche.md` 3.6, Frage 10, `ui/canvas.h`: Größerer Ebenenschlüssel liegt weiter vorn (1100 bei 0.001, 100 bei 0.2); positiver Drehwinkel dreht im Uhrzeigersinn; `0x5386e0` zentriert und skaliert nicht; "Schatten Größe 1.5" ist das z; Schatten bei (x-1, y+1), hinter dem Text und von den Glyphenvierecken verdeckt; Umbruch- und Blocksatzregeln, Farbcodes `0x5acee4` (`render/canvas_clip.h`, `ui/text.cpp`).
- `oberflaeche.md` 3.2, Front End: `0x27` ist die Übersicht; die Mission ist der Level des Zugs (`+0xd8`), keine Seite wählt sie; `0x58bf4c + id*4` sind Vorlagennummern 0, 3, 1, 2 für `platoon_new_preset_4af160`; der Trainingsweg läuft über `0x31`, `0x27`, `0x28`; kein Handler liest Esc; `0x5d2230` hält NewGame aktiv; Lage der Rahmen je Bildschirm (`ui/frontend/*.cpp`).
- `ton-video.md` 7.7: Die Hauptmenümusik startet `0x529c00` mit Stück 6; Effekte `0x37`, `0x38`, `0x34`; Musikpfade enthalten schon `Sound/Music/`; Priorität 230 und Spalte 1 nur bei Modus `0x1000`; `0x4f3ab0` setzt die Master-Lautstärke nicht; `0x4f4910` spielt außerhalb des Spiels 2D (`audio/sound_tables.h`, `audio/sound_system.cpp`).
- `eingabe.md` 2.2, `oberflaeche.md` 2.5: `select2` hat 16 Bilder, `+0x10` ist ein float-Start-u, der Zeiger ist immer 32x32; `timed_state_init_47a000` startet keine Animation; Tooltip nach 0,15 s, Nachrichten `0x14` bis `0x17` belegt (`ui/cursor_table.h`, `ui/cursor.cpp`).
- `ki-missionen.md` 2.9, `mission/level_table.h`: `+0xc4` ist nicht überall 100 (Trainings 0, 0, 0, 20; C1M6 80; C2M1 60); Trainings 0 bis 2 haben `+0xb8/+0xbc` = 1/1; nach ENDGAME liest `copy_next_name_d8_4b1700` Text als Zeiger (`0x597800`); Vergleich über `__strcmpi` `0x54e130` (`mission/level_table.cpp`).
- `objekte-einheiten.md` 2.6, 2.7: 214 Einträge belegt; `+0x08` nie null (leerer Text `0x5b188c`); `+0x14` überall -1; `+0x18/+0x1c` Vorgabetechnik; Tragepunkttabelle `0x56b61c`; wounded-Modelle mit festen Pfaden; Regeln der Animationsmodelle je Klasse (`game/units/type_catalog_table.cpp`, `game/units/model_names.cpp`).
- `game/transition.h`: `text_arg` ist die Textfarbe des Ladebildschirms (`0x52c760`); dessen zweiter Text (MissionName) erscheint im Original nie (`ui/loading_screen.cpp`, als `ORIGINAL` nachgebildet).
- Erledigt: "Zwei Leser der Unit-Zeile" (Offen nach Welle 3) durch `w4-zug`.

### Offen nach Welle 4

- Einsatz: Nach LaunchTeam wechselt die Wurzel auf die Benutzerauflösung, Klasse 4 (Einsatz) und Klasse 2 (Eingabe-Task, im Original auch Zeigerverwalter) gibt es nicht ("Klasse 0x2 unbekannt"). Was nach der Wahl kommt, ist Welle 5.
- Kommas erscheinen in mehrzeiligen Texten als Apostroph (Übersicht und Besprechung); im Original stehen sie richtig (`3175-brief-long-30s.png`). Die Glyphe `,` der Schrift FrontEnd ist 3x7 wie `a`; Ursache nicht gefunden (Lage im Rahmen, Zuordnung der Kennung oder Textur).
- Kampagnenseite `0x28`: Seiten der Besprechung und der Karte gegenüber dem Original links und rechts vertauscht (Zuordnung der Rahmen war vermutet), Karte und Zugplätze leer, langer Text nur im kleinen Kasten, Schrift der Besprechung größer als im Original.
- Schatten: `ui/text.h` hat einen Versatz von 1,5 nach rechts unten, voll sichtbar; das Original zeichnet (x-1, y+1) verdeckt. Wunsch von `w4-canvas` (getrennte `dx`/`dy`, Verdecken), Header eingefroren. Rest der Abweichung im Feld der Willkommenszeile 2,3 je Kanal.
- Tooltips: `MouseCursor::set_tooltip` ruft niemand, `FrontEndHost` hat keinen Weg dafür (Wunsch `w4-frontend`, Locale-Zeile `0xd8 + 1 + id`).
- Versionszeile und Debugzeilen des Hauptmenüs fehlen.
- Züge werden nicht geschrieben (`training.plt`, `inplay.plt`); Vorlagen- und Preset-Züge (`0x4af050`, `0x4af160`, Einheitentabellen `0x593060` bis `0x593870`) fehlen; `FaceIsFemale` wartet auf die Gesichtertabelle `0x592488`.
- Musik nur über das Log belegt (gestartet, Frames geliefert), nicht angehört. Effekte beim Klick prüft nur der Integrationstest mit Aufzeichnung.
- Effekte der Ladegruppe 8 werden einmal beim Öffnen des Tons geladen, nicht beim Anlegen und Beenden von `0x22` (`FrontEndHost` hat dafür keinen Einhänger).
- Ob das Original den Mauszeiger über der Blende der Wurzel zeichnet, ist offen; hier liegt er darüber, soweit die Tiefe es zulässt (nicht im Bild geprüft, die Blende der Wurzel läuft im Front End nicht).
- `--shot` liest Pixel einzeln (7 bis 10 s je Foto); Wunsch an den Renderer: Fläche am Stück lesen. Fenster zentrieren ohne Plattformfunktion.
- Schriften und Zeigerbilder werden beim Wechsel auf die Benutzerauflösung noch einmal geladen (die Wurzel ruft `load_fonts` erneut); harmlos, die Kennungen bleiben.
- `restta.exe` ohne `--settings` legt beim Prüfen der Schreibrechte kurz eine Probedatei im Spielordner an; Testläufe darum immer mit `--settings`.
- Fremde Docs nachführen (Befund `w4-methodik`): `docs/installer.md` und `docs/architektur.md` führen den XP-Lauf noch als offen; `docs/methodik.md` Abschnitte 5.7, 6 und 8 um Welle 4 ergänzen.
- Antworten (2.12.): Entscheidungen 13.6 bis 13.8 bestätigt; der zweite Text des Ladebildschirms bleibt wie im Original weg (`ui/loading_screen.cpp`, `ORIGINAL`); `docs/methodik.md` nennt die Arbeitsanweisung für Agenten beim Dateinamen (`CLAUDE.md`).
- Nicht gelaufen: XP-Testrechner, Linux, macOS.

## Vorschlag Welle 5: Meilenstein 4 und 5 bis "Trainingskarte sichtbar"

Ziel: Nach LaunchTeam im Training zeigt `restta` den Ladebildschirm und danach die Karte von C1M1A mit Terrain, Kartenobjekten und Modellen, die Kamera lässt sich per `--key` bewegen, `--shot` belegt es. Ton im Menü ist eingebaut; offen bleibt dort nur das Anhören (der Auftraggeber) und die Ladegruppe je Task.

Architektur-Schritt vor Welle 5 (kein Paket): Header einfrieren für den Einsatz-Task (`mission/mission_task.h`: Klasse 4, Protokoll mit Wurzel und Übergang, Ladeschritte mit `loading_frame`), die Welt-Fassade (`world/world.h`: Laden einer Karte, Abfragen, Zeichnen über den Renderer), die Kamera (`world/camera.h`, setzt `input::CameraWorld` um), die Modellbibliothek (`gfx/model_library.h`), das Terrain im Renderer (`Renderer::submit_terrain_batch`, `set_terrain_ambient`) und Modelle (`Renderer::draw_mesh`), dazu `render/terrain_batch.h` als reiner Datentyp (Kachel, Ecken, Indizes), damit `w5-terrainnetz` ihn füllt und `w5-terrain-gl` ihn zeichnet, ohne dass eines am anderen hängt. Dazu die Wünsche aus Welle 4: `Renderer` liest eine Fläche am Stück, `platform::Window` zentriert, `FrontEndHost` bekommt Tooltip, Ladegruppe und Zug speichern, `TextStyle` getrennten Schattenversatz; Befunde oben in architektur.md 16.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w5-einsatz` | Einsatz-Task Klasse 4 als Gerüst: Anlegen nach LaunchTeam, Ladebildschirm `0x3b` mit Fortschritt, Missionsdateien laden (K P4, P5), Ende zurück ins Front End | `mission/mission_task.cpp`, `mission/mission_files.*`, `tests/mission/test_mission_task.cpp` | Test mit erfundener Welt; Lauf bis zum Ladebildschirm |
| `w5-terrainnetz` | Terrainnetz auf der CPU: Kacheln zu 8x8 Zellen, 16-Bit-Indizes, Texturkoordinaten, Nebelwerte (W W7) | `world/terrain_mesh.*`, `tests/world/test_terrain_mesh.cpp` | alle 25 Karten ohne Lücke, Vergleich der Höhen mit `Heightfield` |
| `w5-terrain-gl` | Terrain-Stapel im Renderer: VBO je Kachel, Shader mit Umrechnung und Nebel (R R10) | `render/gl_terrain.cpp`, `tools/render/terrainshot.cpp` | `restta_terrainshot` zeichnet C1M1A von oben, Prüfung per Pixel wie `restta_scenetest` |
| `w5-kamera` | Kamera, Projektion, Grenzen, Skriptfahrten; setzt `input::CameraWorld` um (W W6) | `world/camera.*`, `tests/world/test_camera.cpp` | Tests gegen die Grenzen der Karten, Zwischenbilder über `Interpolated` |
| `w5-modellbib` | Modellbibliothek: PDO laden, Texturen anmelden, Materialien, Zwischenspeicher je Einsatz (G) | `gfx/model_library.*`, `tests/gfx/test_model_library.cpp` | alle 322 PDO laden, Texturnamen im Register |
| `w5-modelle-gl` | Modelle zeichnen über die CPU-Pipeline (R R8), Licht und Nebel aus `w2-rmath` | `render/mesh_draw.*`, `render/gl_mesh.cpp`, `tools/render/modelshot.cpp` | `restta_modelshot` zeichnet je Klasse ein Modell, Prüfung per Pixel |
| `w5-kartenobjekte` | Instanzen der Kartenobjekte aus `terrain.ter` mit der Klassentabelle `0x5abd28`, Lage, Drehung, Sichtbarkeit über Kugelbaum und Sichtpyramide | `world/map_objects.*`, `tests/world/test_map_objects.cpp` | alle 25 Karten, Zahl der Objekte je Klasse |
| `w5-anim` | Wiedergabe der Schlüsselpools (O E8) für Soldaten und Bugs, Zeit in Ticks mit `Interpolated` | `game/anim/*`, `tests/game/test_anim.cpp` | Posen gegen bekannte Schlüssel |
| `w5-oberflaeche` | Nacharbeit Front End: Komma-Glyphe, Lage der Seiten in `0x28`, Schrift der Besprechung, Tooltips, Versionszeile, Züge schreiben mit den Preset-Tabellen `0x593060` bis `0x593870` | `ui/frontend/*`, `game/units/preset_table.*`, Tests dazu | Screenshot `0x28` gegen `3175-brief-long-30s.png`; geschriebene `.plt` lädt der Leser |
| `w5-welt` | Welt-Fassade: Karte laden (Terrain, Objekte, Netz), Abfragen, Zeichnen in Ebenenreihenfolge (W W8 bis W10); bindet die Nachbarpakete nur über die eingefrorenen Header | `world/world.cpp`, `tests/world/test_world.cpp` | Test mit Attrappen der Nachbarn; echtes Zusammenspiel in der Integration |

Unabhängig baubar: Jedes Paket hängt nur an den eingefrorenen Headern und an Welle 2 bis 4. `w5-welt` und `w5-einsatz` testen gegen Attrappen von Terrain, Kamera und Modellbibliothek; die Integration von Welle 5 steckt sie zusammen und fährt `restta --click ...` bis zur Karte. Optional: `w5-ton-einsatz` (Sprachgruppen, 3D-Hörer, Ende-Empfänger; T) für Meilenstein 6.

## Vorbereitung Welle 5 (2.12.)

Architektur-Schritt vor elf parallelen Paketen. Ziel der Welle ist Meilenstein 5 nach dem Kriterium der Schleife: `restta --click ...` vom Hauptmenü über Training bis C1M1A, nach dem Ladebildschirm zeigt ein `--shot` die Karte mit Terrain und Kartenobjekten (nicht schwarz, nicht einfarbig), ein zweiter `--shot` nach Kamerabewegung per `--key` ist sichtbar anders. Sieben Pakete tragen den Meilenstein, vier bereiten Meilenstein 6 und 7 vor (Modelle, Animation, Missionsdateien, Zugvorlagen). Aufträge mit vollständigem Text: `work/welle5.json` im Haupt-Checkout (nicht im Repo); Übersicht und Verbindungen der Integration in `docs/engine/architektur.md` 14. Meilenstein 4 (Ton) ist unabhängig bestätigt; offen bleibt dort nur das Anhören durch den Auftraggeber.

### Eingefrorene Header (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `render/terrain_batch.h` | Terrain-Stapel als Datentyp: je Zelle 25 Ecken, zwei Stapel (Großtextur, Oberfläche), Kacheln bis 8 x 8 Zellen, 16-Bit-Indizes je Kachel | fertig (nur Typen) |
| `render/terrain_renderer.h` | `TerrainRenderer`: feste Puffer je Karte, sichtbare Kacheln mitten im Bild in die Tiefe des Renderers, Umgebungsfarbe; Vertrag: Tiefe und Nebel wie `render/projection.h`, danach `restore_gl_state` | `w5-terrain-gl` |
| `render/scene_sink.h` | `SceneSink` mit `RendererSceneSink` und `RecordingSceneSink` | fertig (inline) |
| `world/terrain_mesh.h` | `build_terrain_batch`, `visible_tiles`, Texturpfade | `w5-terrainnetz` |
| `world/camera.h` | Konvention (Sichtraum, Bildschirm, 40 Grad, Tiefenebene 6), `CameraView`, `make_camera_view`, `GameCamera` als `input::CameraWorld` | `w5-kamera` |
| `world/world.h` | `World`: Laden, Bodenhöhe, Strahltest, Instanzflags, `objects_centre`, Kartenobjekte und Himmel über `SceneSink` | `w5-welt` |
| `mission/mission_task.h` | `MissionScene`, `MissionHost`, `MissionOutcome`, `outcome_result`, `register_mission_class` | `w5-einsatz`, `MissionHost` von `w5-zusammenbau`, `MissionScene` bei der Integration |

`tests/test_schnittstellen.cpp` übersetzt alle neuen Header in jedem Build und prüft ihre Konstanten und den Aufzeichner der Zeichenschnittstelle.

### Nahtstellen und Wünsche aus Welle 4

| Nahtstelle | Lösung |
|---|---|
| `--shot` las 307200 Pixel einzeln (7 bis 10 s je Foto) | `Renderer::read_logical_rgb()` über `GlBackend::read_window_rgba()` (ein `glReadPixels`), `Engine::take_shot` nutzt es. Gemessen: 0,05 s je Foto; Hauptmenü bei Bild 60 Pixel für Pixel gleich `welle4-hauptmenue.png` (mittlere Abweichung 0,000, 0 verschiedene Pixel) |
| Terrain bräuchte `Renderer::Impl` aus `gl_renderer.cpp`, und `GlBackend` hält Programm, Zustand und Textur für gebunden | eigener GL-Teil `TerrainRenderer` (architektur.md 10) und `Renderer::restore_gl_state()` mit `GlBackend::invalidate_state()` (Grundzustand von `begin_frame` ohne Löschen, Shaderpaar, Briefkasten, Weißtextur, Puffer gelöst) |
| Welt und Modelle sollen ohne GL testbar sein | Zeichenschnittstelle `render::SceneSink` |
| `--key` kannte keinen Ziffernblock (Kamera im Einsatz ohne Einheiten nur über Zoomstufen und Voreinstellungen) | `key_from_name` mit Kp0 bis Kp9, KpPlus, KpMinus, KpMultiply, KpDivide, KpPeriod, KpEnter, Shift, Ctrl, Alt (Test in `tests/app/test_command_line.cpp`) |
| `FrontEndHost` ohne Tooltip und Ladegruppen | `set_tooltip`, `load_effects`, `free_effects` mit leerer Vorgabe; Engine-Seite `w5-zusammenbau`, Aufrufe im Front End mit der Front-End-Nacharbeit in Welle 6 |
| Fenster zentrieren ohne Plattformfunktion | `platform::Window::center()` in `w5-zusammenbau` |
| Ferne Ebene des Einsatzes offen (W 7 Frage 4) | belegt: `fn_4edb00` nimmt Eintrag 6 der Tabelle `0x560990` (nah 1 m, fern 500 m, Tiefe 0,2 bis 0,9999), festgeschrieben in `world/camera.h` |

### Abweichungen vom Vorschlag oben (mit Grund)

- Terrain nicht als `Renderer::submit_terrain_batch`, sondern als eigener `TerrainRenderer`: Sonst hätten `w5-terrain-gl` und alle Pakete, die `restta` bauen, gleichzeitig an `gl_renderer.cpp` gehangen.
- Kartenobjekte zeichnet `w5-welt` selbst (FOBJ/FOBI aus `terrain.ter` sind keine PDO); `render/mesh_draw` ist der Weg für PDO-Modelle und gehört zu `w5-modellbib` (Meilenstein 6). Dafür kein eigenes Paket `w5-kartenobjekte` und kein `w5-modelle-gl`.
- Kein Paket `w5-oberflaeche` in dieser Welle: Es hätte `ui/frontend/*` und `ui/text.cpp` geändert, während `w5-zusammenbau` `restta` mit genau diesen Dateien baut. Die Nacharbeit (Kommas, Seiten der Besprechung, Tooltips, Versionszeile, Züge schreiben) kommt in Welle 6; `w5-zugvorlagen` bereitet das Schreiben der Züge vor.
- Neu: `w5-einsatz-eingabe` (Einsatz-Eingabe und Eingabe-Task Klasse 2), `w5-missionsdateien`, `w5-zugvorlagen`.
- Die Szene des Einsatzes (Welt, Terrain, Kamera und Eingabe zusammen) schreibt die Integration (architektur.md 14, Verbindungen): Kein Paket kann sie allein bauen, weil sie die Umsetzungen von vier Paketen derselben Welle braucht.
- Entscheidung 13.9 (Startpose der Kamera ohne Einheiten) vom Orchestrator gesetzt, Bestätigung offen.

### Prüfung (Build-Rechner, 2.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`, `restta_menushot`, `restta_soundtest`: 0 Warnungen (`/W4`), 0 Fehler.
- `restta_tests` ohne `RESTTA_DATA`: 727 ok, 0 Fehler, 88 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta`: 815 ok, 0 Fehler, 0 übersprungen (neu: Header von Welle 5, Ziffernblock-Namen).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle neun Exes: XP ok.
- `restta_gltest --frames 60 --background` 274 Prüfungen ok, `restta_scenetest --frames 30 --background` 1234 Prüfungen ok (Backend nach dem Umbau von `begin_frame` unverändert).
- `restta.exe --frames 260 --background --data D:/Games/stta/restta --settings <Temp>` mit der Klickfolge Training aus Welle 4 und `--shot 60,200`: Exit 0, "Front End: Einsatz gewählt: C1M1A (Training)", danach "Klasse 0x4 unbekannt" (die Stelle, an der die Integration den Einsatz einsteckt); Fotos je 0,05 s, 0 Ticks verworfen (in Welle 4 hielten die Fotos die Schleife 7 bis 10 s an). Im Spielordner keine `restta.ini` und keine PNG.
- Trockenbau aller elf `RESTTA_ONLY`-Ausdrücke (je eigener Ordner, danach gelöscht): 11 von 11 ohne Warnung, `restta_tests` ohne und mit Daten grün, bei `w5-zusammenbau` auch `restta`, bei `w5-terrain-gl` auch `restta_scenetest` und `restta_gltest`. Zusätzlich für neun Pakete ein Probe-Test, der die Abhängigkeiten des Pakets wirklich linkt (Aufrufe in einem nie genommenen Zweig, danach gelöscht): 9 von 9 gebaut und gelaufen; dabei fehlte `w5-einsatz` zuerst `input/cursor.cpp` und `input/keyboard_layout.cpp` (gebraucht von `InputSampler`), der Ausdruck ist erweitert. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Welle-5-Pakets, jeder trifft die eigenen.
- Andere Systeme und XP-Testrechner nicht gebaut bzw. nicht gelaufen (ausgesetzt, 30.11. und 2.12.).

## Welle 5 (2.12.)

Elf Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle elf fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Zusammengebaut ist der Weg bis zur Karte: Nach LaunchTeam im Training legt die Wurzel den Einsatz (Klasse 4) an, der Ladebildschirm zeigt den Fortschritt der drei Ladeschritte, danach steht die Karte von C1M1A mit Terrain und Kartenobjekten im Bild, und die Kamera zoomt per `--key KpPlus` bzw. `KpMinus`. Meilenstein 5 ist damit nach dem Kriterium der Welle erreicht (geprüft mit `--click` und `--key` ohne Fokus). Die vier Pakete für Meilenstein 6 und 7 (`w5-modellbib`, `w5-anim`, `w5-missionsdateien`, `w5-zugvorlagen`) sind Bibliotheken mit Tests und Werkzeugen, eingebaut werden sie in Welle 6.

| Paket | Ergebnis |
|---|---|
| `w5-einsatz` | Einsatz-Task Klasse 4 (`mission/mission_task.cpp`): Ladeschritte mit Fortschritt über TransitionFlagA/B, Sperre und Pause bis zum Entsperren durch die Wurzel, Einhänger für Eingabe, Welt-Phasen und Zeichnen, Ende mit Ergebnis 0 bis 4 (belegt am Nachbau, `0x924`) |
| `w5-einsatz-eingabe` | `input::MissionInput` (Maus vor Tastatur wie `input_poll` `0x533660`, Ziehen, Rad, Bildrand, Ziffernblock), Eingabe-Task Klasse 2 als Verteiler und Zeigerverwalter |
| `w5-kamera` | `make_camera_view` (Ebenen, Tiefe, senkrechtes Sichtfeld 40 Grad, ferne Ebene aus Level `+0x58`), `GameCamera` (Augpunkt, Grenzen, Boden, Startpose), `MissionViewSettings`, `mission_fog_colour` |
| `w5-terrainnetz` | `build_terrain_batch` (Kacheln 8 x 8 Zellen, zwei Stapel, Großtextur `tsource/mar%02d%02d128.ppm`, v-Vorzeichen belegt), `visible_tiles`; alle 25 Karten, 1200 Kacheln |
| `w5-terrain-gl` | `render::TerrainRenderer` (VBO und 16-Bit-IBO je Karte, Shader mit Tiefe und Nebel wie die CPU-Pipeline, Großtextur mal Umgebung mal Oberfläche), Werkzeug `restta_terrainshot` (304 Prüfungen) |
| `w5-welt` | `world::World` (Karte laden, Kartenobjekte mit Detailstufen und Himmel über `SceneSink`, Bodenhöhe mit Brücken, Strahltest), Werkzeug `restta_mapshot`; alle 25 Karten |
| `w5-zusammenbau` | `app::EngineMissionHost`, Zeichenebene Welt, Ladebildschirm des Übergangs (`LoadingLayer`), `platform::Window::center`, Tooltip und Ladegruppen im `FrontEndHost`, `--key NAME,BILD[,BILDER]` mit Haltedauer |
| `w5-modellbib` (M6) | `gfx::ModelLibrary` (alle 322 PDO, Materialtexturen, Zwischenspeicher), `render/mesh_draw` (Licht, Rückseiten, Nahausblendung), Werkzeug `restta_modelshot` |
| `w5-anim` (M6) | `game::anim`: Abtastung der Schlüsselspuren (nlerp), Pose je Knoten, `AnimationPlayer` mit 4800 Animationsticks je Sekunde und Zwischenbildern |
| `w5-missionsdateien` (M6) | `placement.txt`, PLParser mit Schlüsseltabelle `0x56aef8`, Bug-Datendateien, `bh_*.txt`; alle 25 Einsätze ohne Fehler |
| `w5-zugvorlagen` (M7) | Vorlagen- und Gesichtertabellen `0x592db0` bis `0x593870`, `0x592488`; neuer Zug wie `platoon_new_preset_4af160`, byte-gleich geschrieben; Entscheidung 13.10 |

### Prüfung der Integration (Build-Rechner, 2.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, die zwölf Engine-Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`, `restta_menushot`, `restta_soundtest`, `restta_terrainshot`, `restta_mapshot`, `restta_modelshot`: 0 Warnungen (`/W4`), 0 Fehler.
- `restta_tests` ohne `RESTTA_DATA`: 865 ok, 0 Fehler, 108 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 973 ok, 0 Fehler, 0 übersprungen (neu von der Integration: `world: World nearest_object ...`).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle zwölf Exes: XP ok.
- Werkzeuge mit `--background`: `restta_terrainshot`, `restta_mapshot`, `restta_modelshot` (je `--frames 30 --data D:/Games/stta/restta`), `restta_gltest --frames 60`, `restta_scenetest --frames 30`: alle Exit 0.
- `restta.exe` im Testordner `D:/Games/stta/restta` mit `--frames 380 --background --settings <Temp>/restta.ini`, Klickfolge Training aus Welle 4 (`--click 380,445,40 --click 112,318,90 --click 563,458,140 --click 156,474,190`), `--shot 222,280,320,370`, `--key KpPlus,290 --key KpMinus,330 --key KpMinus,340`: Exit 0. Log (`welle5-restta.log`) in dieser Reihenfolge: "Tonsystem: 44100 Hz, 2 Kanäle, 12 Effekte der Ladegruppe 0x8 geladen", "Musik 6 gestartet", "Musik 3 gestartet", "Front End: Einsatz gewählt: C1M1A (Training)", "Ladebildschirm an (Bild 206)", "Ladeschritt 1/3: Karte", "Ladeschritt 2/3: Terrainnetz", "TerrainRenderer: 12 Kacheln, 15000 Ecken, 57600 Indizes geladen", "Ladeschritt 3/3: Kamera", "Einsatz geladen: C1M1A, 3 Schritte, 0.15 s", "Eingabe-Phase: Einsatz", "Ladebildschirm aus (Bild 239)", je Foto eine Zeile mit den Zählungen, "Kamera: Abstand 32.5 -> 15.0 (Tick 269)", "15.0 -> 32.5", "32.5 -> 50.0", zum Schluss 380 Bilder, 352 Ticks, 0 verworfen, ">Exiting mission controller<", "Eingabe-Phase: Front End", ">!Exiting mission controller<", "Ende, Exit-Code 0". Keine Zeile "Klasse ... unbekannt" mehr.
- Zählungen je Foto: Bild 280 (Start, 32,5 m) Terrain 3 Kacheln, 12288 Dreiecke, Kartenobjekte 17 gezeichnet, 59 verworfen, 84 Polygone, im Renderer nach dem Schneiden 19 Polygone; Bild 320 (15 m) 3 Kacheln, 71 Polygone, 11 im Bild; Bild 370 (50 m) 4 Kacheln, 16384 Dreiecke, 89 Polygone, 19 im Bild.
- Bildprüfung (Skript mit Standardbibliothek): alle drei Einsatzbilder 100 % nicht schwarz, 28000 bis 31000 Farben. Start gegen 15 m: mittlere Abweichung 14,2 je Kanal, 306964 Pixel verschieden; Start gegen 50 m: 12,1 je Kanal. Gegenprobe mit einem Lauf ohne Kartenobjekte (vorübergehender Schalter, danach entfernt): Start 267 Pixel verschieden, 15 m 1236 Pixel. Sichtbar wird von den Kartenobjekten also nur der Zielsockel `TargetBaseBlue11`; von den 19 Polygonen, die der Renderer nach dem Schneiden annimmt, ist eines der Mauszeiger (Lauf ohne Objekte: 1), die übrigen tragen kein sichtbares Pixel bei (vermutet vom Terrain verdeckt, nicht geprüft).
- Im Spielordner keine `restta.ini` und keine PNG nach den Läufen. Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `restta --shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle5-ladebildschirm-balken.png` | Ladebildschirm `0x3b` beim Laden (Bild 222, in `loading_frame`): schwarzer Grund, Adler, Balken unten rechts zu zwei Dritteln gefüllt (2 von 3 Schritten) | Text 1 je Abschnitt (Locale `0x415` bis `0x41e`), Abweichung `w5-einsatz` |
| `welle5-c1m1a-start.png` | Karte C1M1A nach dem Laden (Bild 280, Startpose 32,5 m schräg von oben nach Norden): Gras vorn, Erdboden mit Zellnähten und grauen Eckstücken, oben rechts Wasser mit Böschung; in der Mitte klein der Zielsockel `TargetBaseBlue11` als dunkler Riegel | Einheiten, HUD, Zielscheiben auf den Sockeln (Kartenobjekt hat sie nicht, kommen vermutlich aus dem Skript); Mauszeiger unten links nur angeschnitten |
| `welle5-c1m1a-kpplus-15m.png` | nach `KpPlus` (Zoomstufe 1, 15 m): Erdboden groß, Zielsockel als texturierter Metallkasten mit Schlitz und Schattierung, oben Zellnähte und Wasserkante | wie oben |
| `welle5-c1m1a-kpminus-50m.png` | nach zweimal `KpMinus` (Zoomstufe 3, 50 m): mehr Karte, Grasfläche vorn, Erdboden, Wasserbecken oben rechts, Zellnähte, Sockel klein in der Mitte | wie oben; Hallenwände und Dach liegen über dem oberen Bildrand |
| `welle5-gegenprobe-start-ohne-kartenobjekte.png` | Gegenprobe zu `welle5-c1m1a-start.png` ohne Kartenobjekte (Lauf mit vorübergehendem Schalter): gleich bis auf den Sockel | |
| `welle5-zwischenstand-startpose-13-9-hallenmitte.png` | erste Startpose nach 13.9 über der Mitte der Kartenobjekte (308,8, 199,4): Erdplatten, Sandböschung, Wasser | kein Kartenobjekt im Bild (mit und ohne Objekte Pixel für Pixel gleich), darum 13.9 geändert |
| `welle5-restta.log` | Log des Laufs mit den vier Fotos | |

Vergleich mit dem Original (`3175-d3d-off-95s.png`, anderer Ort der Karte beim Strike-Team): Gras mit Erdrändern, Zellnähte als dunkle Linien und graue Dreiecke an den Zellecken sehen gleich aufgebaut aus; die Farbe der Großtextur folgt der Geländeform (Sand auf der Böschung, Wasser in der Senke), das spricht für das belegte v-Vorzeichen. Ein Bildvergleich am selben Ort steht aus (Kamera folgt dem Strike-Team erst ab Meilenstein 6).

### Behobene Brüche

- Klasse 4 und Klasse 2 nicht eingesteckt: `w5-zusammenbau` hatte die Stellen nur als Kommentar, darum "Klasse 0x4 unbekannt" nach LaunchTeam. Jetzt in `Engine::link_services`: `mission::register_mission_class(k, mission_host_)` und `input::register_input_task_class` mit Zeigerbild und Tooltip am `ui::MouseCursor` (Bilder lädt weiter `load_surface`, darum kein `reload_graphics`).
- Szene des Einsatzes fehlte (architektur.md 14 Verbindungen 2): neu `app/mission_scene.h/.cpp`, `app::EngineMissionScene` setzt `mission::MissionScene` um. Ladeschritte Karte (`World::load` mit `TextureRegistry::get_id`), Terrainnetz (`build_terrain_batch`, `TerrainRenderer::upload`), Kamera (`GameCamera` mit `set_ground_height` an `World::ground_height`). Eingabe: `MissionInput::tick` mit `CameraControl` und `GameCamera`, danach `CameraControl::publish` in `Interpolated<CameraPose>`. Zeichnen: `make_camera_view` mit `MissionViewSettings` des Levels, `RendererSceneSink`: `set_view`, `draw_terrain(visible_tiles)`, `World::draw`, `flush(false)`, `flush_alpha()`. Ausgang immer `Running`. Logzeile je `--shot` mit `WorldDrawStats`, `TerrainDrawStats` und den Zählungen des Renderers (architektur.md 14 Verbindungen 4).
- `TerrainRenderer` fehlte in der Engine: Mitglied als `unique_ptr`, angelegt in `open_window` nach `Renderer::init` mit demselben Texturrückruf (`Engine::texture_resolver`), Puffer frei in `close_graphics` vor `Renderer::shutdown`; die Szene gibt sie beim Ende des Einsatzes selbst frei.
- Startpose 13.9 zeigte keine Kartenobjekte (Befund `w5-welt`, im Lauf bestätigt: 67 Polygone abgeschickt, Bild mit und ohne Objekte Pixel für Pixel gleich). Behoben mit `World::nearest_object` (Ergänzung an `world/world.h`, Test `world: World nearest_object ...`) und geänderter Entscheidung 13.9 (architektur.md 13, Bestätigung offen).
- Sonst keine Brüche: keine doppelten Symbole, alle Header der Pakete passen zusammen, kein Paket hat ein anderes Welle-5-Paket eingebunden. Abbau mitten im Einsatz geprüft: Die Wurzel baut beim Herunterfahren den Einsatz ab (">Exiting mission controller<" vor dem Schließen der Grafik), Exit 0.

### Befunde für den nächsten Architektur-Schritt (Spezifikationen nicht geändert)

Einzelheiten in den Berichten der Pakete und den Kommentaren am Code; in der Vorbereitung von Welle 6 in architektur.md 16 einzutragen.

- Ferne Ebene: `fn_4edb00` nimmt Level `+0x58` (`0x5b7f80`) als fern, nicht Eintrag 6 der Tabelle `0x560990` (C1M1A bis C1M1D 1200, 12 von 25 Leveln 500); je Bild fern = sqrt(Augpunkt z² + Sichtweite²); Nebelfarbe aus Level `+0x24`. "fern 500 m" in `world/camera.h`, architektur.md 10 und der Vorbereitung von Welle 5 ist damit falsch (`w5-kamera`, `w5-welt`).
- Sichtfeld: `0x3f32b8c2` (40 Grad) ist das senkrechte Sichtfeld, das waagerechte rechnet `0x535640` mit doppeltem Tangens; `kMissionHfov` und `vertical_fov_like_original` in `world/frustum.h` sind vertauscht benannt (`w5-kamera`).
- `clamp_xy_camera_points_47c310` klemmt nur den Augpunkt und ohne Rand; der Rand 15 gehört zu `clamp_to_camera_42fd80` (bewegte Objekte); `orbit_pitch_47bda0` ruft `asin` (`w5-kamera`).
- Terrain: v-Vorzeichen der Großtextur belegt (D3D `0x1000dc80`: v = 1 - Zellversatz - i/32, welt-terrain.md 7 Frage 1); Stapel 1 in Durchgang 0 mit Umgebungsfarbe, Stapel 2 in Durchgang 2; Durchgang 5 ist im Einsatz an, also Bild = Großtextur · Umgebung · Oberfläche (renderer.md 7 Frage 3); die Punktfarbe aus `dobjsample.dat` zeichnet das Original nicht (`w5-terrainnetz`, `w5-terrain-gl`).
- Kartenobjekte: Teile eines Modells sind Detailstufen (`level_by_threshold_535860`); keine durchscheinenden Klassen (W 4.4 falsch); Instanzflag "Bit 4" ist der Wert `0x4`, `kInstanceHidden = 0x10` in `world/world.h` passt zu keiner Stelle; Himmel folgt der Kamera in x und y; Renderer-Tabelle `+0xd4` ist `SPPD_RenderFVFPolygon` (renderer.md nennt `+0x90`) (`w5-welt`).
- Modelle: Knoten `+0x44..+0x60` ist die Ruhelage aus dem letzten Abschnitt und ohne Maßstab; renderer.md 3.8 "Entfernungsausblendung" ist eine Nahausblendung (`w5-modellbib`, `w5-anim`).
- Einsatz: Ergebnisse 0 bis 4 belegt (0 Abbruch, 1 Ziele erreicht, 2 Ziele verfehlt, 3 Leutnant tot, 4 Neustart), "Bedeutung vermutet" in `game/flow.h` und `mission/mission_task.h` überholt; Pause und Sperre am Ende von Create belegt (S 3.4.1, 3.10). Jeder Zustand, der in seinem eigenen Create endet, stört in `game/flow.cpp` den laufenden Übergang (`w5-einsatz`).
- Eingabe: Kein Setzer von st[0] Bit 0 (Bildrandschwenk) gefunden, vermutlich im Nvidia-Stand nie aktiv; Klasse 2 ist Verteiler und Zeigerverwalter, Nachrichten `0x14` bis `0x17` belegt (`w5-einsatz-eingabe`).
- Missionsdateien: mehrere Korrekturen an ki-missionen.md 2.3 bis 2.6 (Leerzeilen, F-Zeilen, HPScale wird angewandt, bh-Zeilen ab 2 Zeichen) (`w5-missionsdateien`). Zugvorlagen: Vorgabe "Lt Name" mit Leerzeichen, Tabelle `0x592488` 117 x 20 Byte (`w5-zugvorlagen`).
- `main_window_center 0x403a20` zentriert über den Desktop ohne Taskleiste; die Engine nimmt den Arbeitsbereich (Abweichung, `w5-zusammenbau`).

### Offen nach Welle 5

- Nur ein Kartenobjekt (Zielsockel) im Bild der Startpose; Hallenwände, Träger und Dach liegen außerhalb, weil die Kamera steil auf den Boden blickt und es ohne Einheiten keine Drehung per Taste gibt (Drehen geht nur mit rechter Maustaste, `--click` zieht nicht). Die neue Regel 13.9 wartet auf Bestätigung.
- Sichtweite und Nebelfarbe je Level: `LevelEntry` hat `+0x58` und `+0x24` nicht; `app::mission_view_settings` trägt nur C1M1A bis C1M1D (1200) und die Nebelfarbe von C1M1A fest ein, sonst gelten die Vorgaben (500, oranger Grundnebel). Wunsch an `mission/level_table.h`.
- Eingabe-Task Klasse 2 läuft, verteilt aber nicht: Die Eingabe-Phase geht weiter über `Engine::set_input_receiver` (`EngineMissionHost`), nicht über `InputTask::deliver`; Sperre und Cursorbereich der Klasse 2 wirken darum nicht. Im Einsatz kein `CursorMode::Captured` (Ziehen am Bildrand).
- Einsatz ohne Schlussblende, ohne Locale-Zeilen je Ladeschritt, ohne Ausgang "Leutnant tot", ohne Zeitgeber unabhängig von Pause und Sperre (Wünsche `w5-einsatz` an eingefrorene Header, nötig für Pausenmenü und Ende in Meilenstein 6).
- Texturen des Einsatzes werden beim Ende nicht freigegeben (">Purging all texture data..." fehlt); bei mehreren Einsätzen wächst das Register.
- Modelle, Animation, Missionsdateien und Zugvorlagen sind nicht eingebaut (Welle 6). `restta_mapshot` und `restta_modelshot` nutzen noch eigene Sinks statt `RendererSceneSink` (jetzt möglich, eine Zeile je Werkzeug).
- Änderungswünsche an Headern aus den Berichten: `render/scene_sink.h` mit NearBlend und Nebel je Polygon, `render/terrain_batch.h` (Umlaufsinn, `colour` nicht gezeichnet), `world/world.h` (`kInstanceHidden`), `assets/pdo.h` (Ruhelage, `track_index`), `data/scan.h` (`%i` mit Basis 0), `ui/cursor.h` (Bedeutung `0x14` bis `0x17`), `app/flow_host.*` (Kommentare zu `center` überholt), `docs/engine.md` Startschalter `--key NAME,BILD[,BILDER]`.
- Offene Fragen: Bildrandschwenk als Option (im Original vermutlich nie aktiv), Namensquelle der Vorlagensoldaten (13.10), Bestätigung von 13.9 in der neuen Fassung.
- Nicht gelaufen: XP-Testrechner (Terrain auf der 7800 GTX nicht gemessen), Linux, macOS.

## Vorschlag Welle 6: Meilenstein 6 "Trainingseinsatz spielbar"

Ziel: ein geskripteter Lauf (`--click`, `--key`, ohne Cheats) durch den ersten Trainingseinsatz C1M1A bis zum Sieg, belegt durch eine Logmarke des Missionsskripts und ein `--shot` des Endbildschirms; Einheiten bewegen sich auf Befehl, Waffen schießen, Bugs handeln per KI.

Architektur-Schritt vor Welle 6 (kein Paket):

- Header einfrieren: Laufzeiteinheit (`game/units/unit.h`: Lage, Ausrichtung, Zustand, Animation, Befehl, Treffer; `Interpolated` für Lage und Richtung), Einheitenverwaltung des Einsatzes (`mission/units.h`: Anlegen aus Zug und `placement.txt`, Auswahl, Gruppen, Abfragen nach Ort), Befehle (`mission/commands.h`: gehe zu, greife an, halte, Formation), Waffen und Geschosse (`game/weapons.h`), Bug-KI (`ai/bug_ai.h`), Wanzenlöcher (`ai/bughole.h`), Missionssteuerung und Skript (`mission/controller.h`, `mission/script.h` mit Zielen, Ausgang, Logmarken), HUD (`ui/ingame/hud.h`), Gesten der Maus im Einsatz (`input/mission_gestures.h`: Auswahl, Rahmen, Befehl per Rechtsklick; `input::Action` ist eingefroren, darum eigene Schnittstelle).
- Ergänzungen an eingefrorenen Headern aus Welle 5: `MissionHost` mit Schlussblende, Locale-Text je Ladeschritt und einem Tick-Einhänger unabhängig von Pause und Sperre (Pausenmenü `0x34`); `MissionOutcome` mit "Leutnant tot" (3) und der Entscheidung zu 5; `LevelEntry` mit `+0x24`, `+0x58` und den übrigen Weltfeldern; `SceneSink` mit NearBlend und Nebel je Polygon; `kInstanceHidden = 0x4`; `GameCamera` mit Gruppen (Kamera folgt dem Strike-Team); Eingabe über `InputTask::deliver` entscheiden.
- Befunde aus Welle 5 in architektur.md 16; Startschalter für Testläufe ohne Menü (`--mission C1M1A`, gleiche Klasse 4, spart die Klickfolge) und `--drag` (rechte Maustaste ziehen) für Kameradrehung und Rahmenauswahl.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w6-einheit` | Laufzeiteinheit (O E10): Soldat und Bug mit Modell aus `gfx::ModelLibrary`, Pose aus `game::anim`, Zeichnen über `render/mesh_draw`, Waffen an Anhängepunkten | `game/units/unit.cpp`, `game/units/unit_draw.*`, Tests | Einheit läuft eine Animation, Zeichnen über `RecordingSceneSink`; Werkzeug `restta_unitshot` |
| `w6-einsatzeinheiten` | Strike-Team aus dem Zug (`training.plt` bzw. Vorlage 0 über `w5-zugvorlagen`) und Einheiten aus `placement.txt` (`w5-missionsdateien`) anlegen, Auswahl, Gruppen, Kamera folgt (`GameCamera` Gruppen) | `mission/units.cpp`, `world/camera.cpp` (Gruppen), Tests | alle 25 Einsätze legen ihre Einheiten ohne Fehler an; Zahl je Typ gegen die Dateien |
| `w6-bewegung` | Wegsuche im Navigationsnetz (K P3), Route, Formationen, Befehl "gehe zu", Bewegung je Tick mit Bodenhöhe | `nav/path.*`, `mission/move.*`, Tests | Wege auf allen 25 Netzen gegen rohe Gewalt; Einheit erreicht ein Ziel in Ticks |
| `w6-waffen` | Waffen, Geschosse, Schaden (O, `st_weaponmods`), Treffer über `World::raycast` und Einheitenkugeln | `game/weapons.*`, `game/projectiles.*`, Tests | Schuss trifft, Schaden nach Tabelle; Geschossflug in Ticks |
| `w6-bugs` | Bug-KI-Grundgerüst (K P9) und Wanzenlöcher (K P5) mit `bh_*.txt` | `ai/bug_ai.*`, `ai/bughole.*`, Tests | Bug greift nächste Einheit an; Loch erzeugt Bugs nach Datei |
| `w6-missionsskript` | Missionssteuerung (K P8: Ziele, Ausgang `0x924`, Logzeilen des Originals) und Skript C1M1A (K P10) | `mission/controller.*`, `mission/scripts/c1m1a.*`, Tests | Skript läuft mit erfundenen Einheiten bis zum Sieg (Test); Logmarke "Ziele erreicht" |
| `w6-hud` | HUD (U U13): Einheitenleiste, Befehlsknöpfe, Kompass, Zielzeile; Gesten der Maus (Auswahl, Rahmen, Befehl) | `ui/ingame/*`, `input/mission_gestures.*`, Tests | Klickfolge gegen Attrappen wählt Einheit und gibt Befehl; Bild per `restta_hudshot` |
| `w6-ton-einsatz` | Sprachgruppen, 3D-Hörer an der Kamera, Effekte des Einsatzes (Ladegruppen), Ende-Empfänger (T) | `audio/voice.*`, `audio/listener.*`, Tests | Logzeilen: Effekt beim Schuss, Sprache bei Befehl |
| `w6-oberflaeche` | Front-End-Nacharbeit: Kommas, Seiten und Inhalt der Besprechung `0x28`, Tooltips, Versionszeile, Ladegruppen über `FrontEndHost`, Züge schreiben mit `w5-zugvorlagen` | `ui/frontend/*`, `ui/text.cpp`, Tests | Screenshot `0x28` gegen `3175-brief-long-30s.png`; geschriebene `.plt` liest der Leser byte-gleich |

Unabhängig baubar: Jedes Paket hängt nur an den eingefrorenen Headern und an Welle 2 bis 5; Einheiten, Bewegung, Waffen, Bugs und Skript testen gegeneinander über Attrappen der Header. Die Integration von Welle 6 steckt sie in `app/mission_scene` zusammen (Ladeschritte Wegnetz, Einheiten, Wanzenlöcher, Skript; Welt-Phasen A bis E) und fährt C1M1A per `--click`/`--key` bis zum Sieg.

## Debug-Schnittstelle (3.12.)

Wunsch (3.12.): Agenten sehen selbst, was die Engine tut, und bedienen sie ohne Maus und Tastatur des Desktops: Knöpfe per Befehl anklicken, Texte auf dem Bildschirm auslesen, prüfen, was gezeichnet wird. Ab Welle 6 ist das der Weg für Prüfläufe; `--click`, `--key` und `--shot` bleiben für einfache Läufe.

### Schalter

| Schalter | Wirkung |
|---|---|
| `--script DATEI` | Befehle Zeile für Zeile (`#` Kommentar), je gezeichnetem Bild so viele, bis einer wartet. Fehler, Zeitüberschreitung oder unbekannter Befehl: Fehlerzeile und Ende mit Exit-Code 3. Endet die Engine vorher (`--frames`, Fenster zu): Exit-Code 4. Skript nicht lesbar: Start scheitert (Exit-Code 1). |
| `--debug-dir ORDNER` | Live-Kanal über Dateien (ohne Sockets, auf allen Systemen gleich). Der Client schreibt `ORDNER/cmd.tmp` und benennt sie in `cmd.txt` um; die Engine prüft je Bild, ob `cmd.txt` da ist (nur wenn keine Anfrage läuft), liest und löscht sie, führt die Zeilen aus und schreibt die Antwort über `out.txt.tmp` nach `out.txt`. Ein Fehler beendet nur die Anfrage. Beim Start löscht die Engine alte `cmd.txt`, `cmd.tmp`, `out.txt` und `out.txt.tmp` im Ordner. |

Ohne beide Schalter legt die Engine nichts davon an: kein Beobachter an der Schrift, keine Logsenke, kein aktives Register, die Zeichenebenen prüfen nur einen leeren Zeiger. Geprüft mit der Klickfolge aus Welle 5 ohne Schalter: Exit 0, Einsatz geladen, keine Zeile `dbg|` im Log.

Ausgabe: jede Zeile ins `restta.log` mit Vorsatz `dbg| ` und nach `debug_out.txt` neben der `--settings`-Datei (ohne `--settings` in den Ordner von `--debug-dir`, sonst keine Datei). Nie in den Spielordner. Befehlszeilen erscheinen als `> [Zeile] befehl` (Skript) bzw. `> befehl` (Live), Fehler als `FEHLER: Skript Zeile N: ...`.

Antwort des Live-Kanals:

```
@antwort <laufende Nummer> <Kennung aus der ersten Zeile "@req KENNUNG" der Anfrage, sonst ->
> befehl
Ausgabezeilen
@ende ok        (oder: @ende fehler)
```

### Befehle

Wartezeiten zählen gezeichnete Bilder, Eingaben zählen Logikticks: Drücken sofort, Loslassen erst, wenn ein Tick das Drücken gesehen hat; `click`, `drag` und `key` warten, bis auch das Loslassen verarbeitet ist, damit sich Eingaben nie überlappen (auch bei mehr als 30 Bildern je Sekunde).

| Befehl | Wirkung |
|---|---|
| `help` | alle Befehle mit Aufruf |
| `ui` | Widget-Bäume aller Ebenen, oberste zuerst (`[oberste]`, `[eingabe]`, `[schließt]`): Typ (Button, EditBox, FrameWidget, Group), `id`, Steuername der PB-Zeile bzw. Rahmenname, Rechteck in logischen Pixeln (Wurzelkoordinaten), Mitte, sichtbar/aktiv samt Eltern, Zustand des Knopfs, Fokus, Zeiger; Text eines Eingabefelds und Texte des letzten Bildes, deren Mitte im Rechteck eines Knopfs liegt |
| `texts` | alle Texte, die im letzten Bild über `ui::FontSet` gezeichnet wurden (Beobachter an der Zeichenschicht, also auch Ladebildschirm, Tooltip und später HUD): `x`, `y` (linke obere Ecke nach der Ausrichtung), Breite, Höhe, Schrift, Ausrichtung, Farbe, `block` für Zeilen aus `draw_block`; Text als UTF-8 aus cp1252 |
| `click NAME\|ID\|X,Y [right]` | Klick über denselben Weg wie `--click` (Bewegen, Drücken, Loslassen über `Engine::on_event`). Name (ohne Groß-/Kleinschreibung) oder Kennung (`5`, `0x93`) wird zur Mitte des Rechtecks aufgelöst; geklickt wird nur, wenn das Widget sichtbar und aktiv ist, auf der Ebene mit Eingabe liegt, deren Bildschirm nicht schließt, und der Treffertest dort genau dieses Widget liefert (verdeckte Mitte: erster freier Punkt eines 7x7-Rasters). Sonst Fehlerzeile und kein Klick |
| `drag X1,Y1 X2,Y2 [left\|right] [SCHRITTE]` | Drücken bei X1,Y1, je Schritt ein Tick mit `MouseMove` und `MouseDelta` (die Kamera dreht über die Rohbewegung, `input/mission_input.cpp`), Loslassen bei X2,Y2; Vorgabe links, 10 Schritte |
| `key NAME [TICKS]` | Taste wie `--key` (Namen über `key_from_name`), TICKS Ticks gehalten (Vorgabe 1) |
| `shot PFAD` | Rückpuffer als PNG (`Renderer::read_logical_rgb`, nach `end_frame` und vor dem swap). `~/` am Anfang ist der Benutzerordner, relative Pfade gelten ab dem Ordner des Skripts bzw. von `--debug-dir`; fehlende Ordner werden angelegt |
| `state` | Zeilen `schlüssel: wert`: `bild`, `tick` (verworfen), `fps`, `eingabe` (frontend/einsatz), `welt_pausiert`, `bildschirme` (oberster zuerst, Kennung und Klasse), `oberster`, `ladebildschirm`, `bildschirmblende` und `wurzelblende` (Deckkraft 1 bis 255 oder `aus`), `tasks` (Baumreihenfolge, `>` je Tiefe), `einsatz` (`nein`, `<Karte> lädt`, `<Karte> läuft`), `kamera` (Ziel, Auge, Abstand, Gieren, Nicken); im Einsatz seit Welle 6 `einheiten`, `gewählt` (Auswahl der Einheiten), `ziel`, `dialog` (laufender Sprechkopf oder `-`), `ausgang`, `saat`, `eingabe_frei`, `schlussblende`; `einsatzwahl` (Wahl des Einsatzes, bis Welle 5 hieß sie `gewählt`) |
| `stats` | Zählungen des letzten Bildes: Renderer (Polygone, weggeschnitten, abgelehnt, Linien, Aufrufe, Ecken), Zahl der Texte, im Einsatz Terrain und Kartenobjekte (`WorldDrawStats`, `TerrainDrawStats`) und die Logzeile wie bei `--shot` |
| `wait N` | N Bilder warten |
| `waitfor text "X" [T]` | bis ein Text des letzten Bildes X enthält (ohne Groß-/Kleinschreibung bei A bis Z) |
| `waitfor ui NAME [T]` | bis `click NAME` gelingen würde (dieselben Bedingungen) |
| `waitfor log "X" [T]` | bis eine Logzeile seit dem Start X enthält (ohne die eigenen Zeilen `dbg\|`) |
| `waitfor state "X" [T]` | bis die Ausgabe von `state` X enthält, z.B. `"bildschirmblende: aus"`, `"einsatz: C1M1A läuft"` |
| `echo TEXT`, `quit [CODE]` | Text ausgeben; Engine beenden mit Exit-Code (Vorgabe 0) |

Zeitüberschreitung T in Bildern, Vorgabe 900. Gilt die Bedingung schon beim Aufruf, schreibt `waitfor` "erfüllt" und läuft weiter.

### Client und Beispielskript

```sh
# Skript (Exit-Code 0, wenn alles durchläuft)
D:/Games/stta/restta/restta.exe --background --settings <Temp>/restta.ini --script <Repo>/tools/restta-scripts/c1m1a.txt
# Live: Engine im Hintergrund, dann Befehle schicken (mehrere Argumente = eine Anfrage)
D:/Games/stta/restta/restta.exe --background --frames 20000 --settings <Temp>/restta.ini --debug-dir <Temp>/dbg
uv run --no-project python -I tools/restta_dbg.py <Temp>/dbg "state"
uv run --no-project python -I tools/restta_dbg.py <Temp>/dbg "click Training" "waitfor ui TR_1" "texts" --timeout 60
```

`tools/restta_dbg.py` (nur Standardbibliothek): schreibt `@req KENNUNG` und die Befehle nach `cmd.tmp`, benennt erst um, wenn die vorige Anfrage abgeholt ist, wartet auf `out.txt` mit seiner Kennung, gibt die Antwort ohne Kopf und Schluss als UTF-8 aus und löscht `out.txt`. Exit-Code 0 bei `@ende ok`, 1 bei `@ende fehler`, 2 bei Zeitüberschreitung (Vorgabe 60 s) oder fehlendem Ordner. Erst senden, wenn die Engine läuft (sie räumt den Ordner beim Start).

`tools/restta-scripts/c1m1a.txt`: Hauptmenü über Training bis zur Karte C1M1A nur mit `click NAME` (`Training`, `TR_1`, `c5`, `LaunchTeam`), `waitfor` und `shot`, dazu `ui`, `texts`, `state`, `stats`, ein Ziehen mit rechter Taste und `key KpPlus` auf der Karte.

### Erweitern

`core/debug_commands.h` ist der Header für spätere Pakete (Einheiten, Auswahl, Befehle im Einsatz). Er liegt in `core`, damit jedes Modul ihn einbinden darf:

```cpp
debug::Registration reg_;  // Mitglied, meldet beim Zerstören ab
if (debug::Registry* r = debug::active())
    reg_ = debug::Registration(*r, r->add("units", "units: Einheiten des Einsatzes",
        [this](const debug::Args& a, debug::Output& out) { out.line("..."); return debug::Outcome::done(); }));
```

Handler laufen im Spielthread nach dem Zeichnen eines Bildes. `Args` liefert Wörter, `integer`, `point` ("X,Y"), `quoted`; `Outcome::done`, `failed(text)`, `quit(code)`, `pending(bedingung, timeout, was)`, `frames(n)`. Ein später angemeldeter Name verdeckt einen früheren, bis er abgemeldet wird. `debug::active()` ist nullptr ohne Schalter, Anmelden kostet dann nichts. ABWEICHUNG von architektur.md 6 (keine Globals außer dem Log): `debug::active()` ist ein zweiter prozessweiter Zeiger, gesetzt nur von `app::DebugConsole`; sonst bräuchte jede Host-Schnittstelle einen eigenen Debug-Einhänger. Neue Ebenen der Oberfläche (HUD) hängt die Integration über `DebugConsole::add_layer_source` an (`ui::DebugLayer`: Titel, `UiRoot`, Eingabe, schließt); dann wirken `ui`, `click` und `waitfor ui` dort ohne weitere Änderung.

### Umsetzung

| Datei | Inhalt |
|---|---|
| `core/debug_commands.h/.cpp` | Zerlegen einer Zeile (`parse_line`: Anführungszeichen mit `\"` und `\\`, sonst bleiben Rückstriche für Windows-Pfade; `#` am Wortanfang; BOM, `\r`), `parse_int` (dezimal, `0x`), `parse_point`, `Args`, `Output`, `Outcome`, `Registry`, `Registration`, `Runner` (ein Abarbeiter je Weg), `utf8_from_cp1252`, `contains_nocase`; Tests `tests/core/test_debug_commands.cpp` |
| `ui/debug_ui.h/.cpp` | `debug_nodes` (Baum mit Typ über `dynamic_cast`, Name, Wurzelrechteck, Sichtbarkeit und Aktivität samt Eltern), `resolve_click`; Tests `tests/ui/test_debug_ui.cpp` |
| `app/debug_console.h/.cpp` | Skript und Live-Kanal, Ausgabe, Texte je Bild, Logzeilen (Senke mit Spinsperre, der Ton-Thread loggt), nach Ticks geplante Eingaben, Exit-Codes |
| `app/debug_engine.cpp` | Befehle mit Zustand der Engine, `Engine::open_debug`, Ebenen (Ladebildschirm, Bildschirme des Front Ends) |

Ergänzungen an Headern (additiv): `ui/text.h` (eingefroren) `DrawnText`, `TextObserver`, `FontSet::set_observer` (bleibt über `load` gesetzt, die Wurzel lädt die Schriften beim Wechsel der Anzeige neu; der Schatten wird nicht gemeldet, Test "ui: Text Beobachter ..."); `core/tasks.h` (eingefroren) `TaskKernel::for_each_task`; `platform/platform.h` `rename_file` (Win32 `MoveFileExA` mit `MOVEFILE_REPLACE_EXISTING`, sonst `rename`); `ui/button.h` `Button::control_name` und `ui/frame_widget.h` `FrameWidget::frame_name` (gesetzt von `build_frame_widget`; eine Zeichenkette je Knopf beim Bauen, keine Kosten je Bild); `ui/screen_manager.h` `set_on_destroy` (die Engine vergisst die Verwaltung, wenn der Front-End-Task sie beim Wechsel in den Einsatz abbaut); `app/command_line.h` `--script`, `--debug-dir`, `debug_interface()`, `logical_to_window` (aus `scripted_events` herausgelöst, Test gegen `--click`); `app/screenshot.h` `write_native_file`, `write_png_file`; `app/engine.h` `debug_console()`, `mission_stats_line` (Logzeile je `--shot` und `stats` aus einer Quelle).

### Prüfung (Build-Rechner, 3.12.)

- Voller Build `cmake --build build --config Release`: 0 Warnungen und 0 Fehler in `engine/` (die Warnungen des alten Nachbaus unter `src/re` gehören nicht zur Engine). `restta_tests` ohne `RESTTA_DATA` 882 ok, 0 Fehler, 108 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 990 ok, 0 Fehler, 0 übersprungen (neu: 9 Tests Befehle, 5 Tests Widget-Bäume, 2 Tests Startschalter, 1 Test Beobachter der Schrift). `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle zwölf Exes: XP ok.
- Skript `tools/restta-scripts/c1m1a.txt` im Testordner mit `--background --frames 6000 --settings <Temp>/restta.ini`: Exit 0, ohne einen Koordinatenklick vom Hauptmenü bis zur Karte. `texts` im Hauptmenü: nur die Willkommenszeile ("Welcome Back Lieutenant Johnny!", TextBlocks, mittig), weil die sechs Knöpfe der Leiste Bilder ohne Text sind; in der Trainingsauswahl sechs Texte (Kopfzeile, "Training Selection", die vier Titel). `ui` listet die geklickten Knöpfe mit Namen und Mitte: `Training` 389,445 (Hauptmenü), `TR_1` 109,319 (Trainingsauswahl), `c5` 557,448 (Übersicht, daneben `c4` inaktiv), `LaunchTeam` 159,458 (Kampagnenseite, daneben `MissionBriefing`, `UnitDescription`, `UnitEquip` inaktiv). `texts` in der Übersicht zeigt drei Zeilen aus `draw_block` (`block`, Farbe nach Farbcode 0xfffae550 bzw. 0xfffae59e) und das Datum; auf der Kampagnenseite die ersten drei Zeilen der Besprechung mit Kommas im Text ("Good morning, Cadet."), obwohl das Bild Apostrophe zeigt: Der Fehler "Kommas als Apostroph" (Offen nach Welle 4) liegt also beim Zeichnen der Glyphe, nicht im Text. `state` nach dem Laden: `einsatz: C1M1A läuft`, Kamera Abstand 32,5, Gieren 3,142; nach `drag 320,240 440,240 right 10` Gieren 1,942; `stats` nach `key KpPlus` Abstand 15,0. Bilder unter `~/.claude/screenshots/re-stta/3251/` (`debug-hauptmenue.png`, `debug-trainingsauswahl.png`, `debug-uebersicht.png`, `debug-einsatzbesprechung.png`, `debug-c1m1a-start.png`, `debug-c1m1a-gedreht.png`, `debug-c1m1a-kpplus.png`; `zwischenstand-debug-*.png` sind der erste Lauf, aufgenommen während der Einblende der Bildschirmverwaltung, daher dunkel; danach kamen `bildschirmblende` und `wurzelblende` in `state`). Die ganze Ausgabe des Laufs: `debug-c1m1a-debug_out.txt`, die des Live-Kanals: `debug-live-debug_out.txt` (beide im selben Ordner).
- Live-Kanal: Engine im Hintergrund mit `--debug-dir`, mit `tools/restta_dbg.py` nacheinander `state`, `ui` + `texts`, `click Training` + `waitfor ui TR_2` + `waitfor state "bildschirmblende: aus"` + `texts` + `shot`, `click NewGame` (Fehler "nicht gefunden", Client-Exit 1), `help`, `waitfor text "gibt es nicht" 20` (Zeitüberschreitung, Client-Exit 1, Engine läuft weiter), `click 0x92` (TR_CANCEL über die Kennung), `click 389,445`, `quit 7`: Engine-Exit 7. Nach den letzten Änderungen noch einmal mit dem fertigen Build: `state`, `waitfor ui Training` + `ui`, `click Training` + `waitfor ui TR_1` + `texts`, `click Gibtsnicht` (Client-Exit 1), `quit` (Engine-Exit 0).
- Fehlerwege: Skript mit `click Gibtsnicht` Exit 3, Skript mit `wait 1000` und `--frames 40` Exit 4, fehlendes Skript Exit 1.
- Spielordner nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich bis auf `restta.exe` und `restta.log`).

### Grenzen

- Beschriftungen der Hauptmenü-Knöpfe sind Bilder; `texts` und `ui` zeigen dort keinen Text. Eine Knopfbeschriftung in `ui` ist nur ein Text, dessen Mitte im Knopf liegt.
- Wartezeiten zählen Bilder, deren Dauer an vsync hängt (Build-Rechner über den Remote-Display-Adapter rund 32 Bilder je Sekunde).
- `drag` erzeugt `MouseDelta` selbst (Fensterpixel als Zählimpulse); echte Mäuse liefern Zählimpulse mit eigener Beschleunigung.
- `texts` gibt Steuerzeichen im Text als `\n`, `\r`, `\t` aus (das Datum der Übersicht beginnt und endet mit einem Zeilenumbruch); `farbe` ist bei `draw_block` die Farbe des ersten Worts nach Farbcodes.
- Klassennamen in `state` und `ui` aus `typeid` (MSVC und Itanium-Namen werden gekürzt); auf anderen Compilern ungeprüft.
- Skript und Live-Kanal laufen nebeneinander; wer beide nutzt, sorgt selbst dafür, dass Eingaben sich nicht überschneiden.
- Beim Laden eines Einsatzes zeichnet `MainLoop::loading_frame` aus dem Ladeschritt heraus; Befehle laufen dann mitten im ladenden Tick (Zustand halb aufgebaut), Ticks stehen still, `click`, `drag` und `key` warten bis danach.
- `waitfor log` sucht in allen Logzeilen seit dem Start. In einem Skript über mehrere Einsätze ist ein zweites `waitfor log "Ladebildschirm aus"` darum sofort erfüllt; dort besser `waitfor state`.

## Vorbereitung Welle 6 (3.12.)

Architektur-Schritt vor elf parallelen Paketen. Ziel der Welle ist Meilenstein 6 nach dem Kriterium der Schleife: ein geskripteter Lauf (`--script` mit `click`, `drag`, `key`, keine Cheats) durch das Training C1M1A bis zum Sieg, belegt durch die Logmarke "C1M1A: Mission completed" und ein Bild des Endbildschirms; Einheiten bewegen sich auf Befehl, Waffen schießen, Bugs handeln per KI. Zehn Pakete tragen den Meilenstein, `w6-indeo` beginnt Meilenstein 7. Aufträge mit vollständigem Text: `work/welle6.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14. Eingearbeitet ist die Rückmeldung der Abnahme vom 3.12.: Startschalter `--mission` (Paket `w6-zusammenbau`), `drag` statt `--drag` (erledigt), Kommas als Fehler beim Zeichnen der Glyphe in `ui/text.cpp` (Paket `w6-oberflaeche`), HUD-Ebenen melden sich bei der Debug-Schnittstelle an (Paket `w6-hud` liefert die Ebene, die Integration hängt sie über `DebugConsole::add_layer_source` an). Meilenstein 5 prüft die Abnahme mit; der Lauf `tools/restta-scripts/c1m1a.txt` ist nach diesem Schritt unverändert grün.

### Zielkette von C1M1A (Grundlage für den Umfang)

Gelesen am Nachbau (`src/re/game/text_4e.cpp`: `c1m1a_message_4e6b20`, `c1m1a_update_4e7680`, `fn_4e7bd0`, `c1m1a_begin_mission_4e7ab0`, `c1m1a_next_objective_4e8710`, `c1m1a_player_failed_objective_4e8680`, `c1m1a_player_stopped_4e83f0`, `c1m1a_get_rmb_event_4e8480`) und an den Logzeilen der Exe. Das Training ist eine Kette von Zielen im Feld `+0x48`; fast jeder Schritt wartet auf das Ende eines Sprechkopf-Dialogs (Sequenzen SS1 bis SS14, Logzeilen "C1M1A: Play SSn dialogue" und "C1M1A: End dialog C1M1A_Dialogue_SSn", Definitionen STTH_DEF ab `0x57a728`, je 24 Byte).

| Ziel `+0x48` | wartet auf | Auslöser | Paket |
|---|---|---|---|
| 0 | Anlegen: "C1M1A: Begin mission", Knoten "SS1", Sonderfigur (HUD `0x71d`), Major Reid, Skriptfahrt der Kamera (`camera_control_setup_4f18b0`, 10 s), Zieltext Locale `0x261 + 1` | Skript, Einheiten, Kamera | `w6-missionsskript`, `w6-einsatzeinheiten` |
| 1 | Zeitzähler `+0x40` über 1 s, dann Dialog SS1; dessen Ende schaltet weiter | Zeit, Dialogende (13.11) | `w6-missionsskript`, `w6-ton-einsatz` |
| 2 | Umsehen mit der rechten Maustaste (Bit `0x8000`, `c1m1a_get_rmb_event_4e8480`), dann Dialog (Ereignis `0x200`) | Geste, `GameEvent::CameraRotated` | `w6-hud`, `w6-missionsskript` |
| 3, 5, 7 | Bewegen (Bit `0x10000`), dann Anhalten: Geschwindigkeit unter der Grenze (`speed_sq_below_limit_4e83a0`) bzw. "Stop pressed"; zu spät: Fehlversuch | Befehle, Bewegung, Stop-Knopf | `w6-bewegung`, `w6-hud` |
| 4, 6, 8 | Schießstand: Klappziele (Typen `0x2a`, `0x2c`, Nachrichten `0x23b`, `0x241`), Verhaltensmodi Stealth, Aggressive, Berserk (Ereignisse `0x200000`, `0x400000`, `0x800000`), Treffer zählen (`send_255_equals_4e88e0`) | Waffen, Modusknöpfe | `w6-waffen`, `w6-hud` |
| 9 | Arbeiter-Bug im Käfig (`c1m1_bugcage.pow`, `c1m1a_respawn_worker_bug_4e8c30`) getötet ("Worker bug killed"), Dialog SS8 (Ereignis `0x100`), dessen Ende löst Ereignis `0x80000000` aus: "C1M1A: Mission completed", 0x924 mit 1 | Waffen, Bug | `w6-waffen`, `w6-bugs` |
| 10, 11 | Fehlversuch: unter zwei Fehlversuchen Ziel 11 (Wiederholen, altes Ziel nach `+0x50`), sonst 10 | | `w6-missionsskript` |

Folgen für den Umfang: Kritisch sind Einheiten (anlegen, zeichnen, wählen), Bewegen und Anhalten, Verhaltensmodi, Waffen gegen Zielscheiben und den Arbeiter-Bug, Dialogende und HUD-Knöpfe. Wanzenlöcher und die übrige Bug-KI braucht C1M1A nur für den Arbeiter-Bug; sie kommen in dieser Welle mit, sind aber nachrangig, ebenso die Einheiten aller 25 Einsätze und die Front-End-Nacharbeit außer den Kommas. Ob eine Welle für den Sieg reicht, ist offen: Bleibt die Kette hängen, schließt Welle 7 zuerst diese Lücken (architektur.md 14, Danach).

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `game/units/unit.h` | `Unit`, `UnitList`, Flags, Aufträge, Waffenplätze, `Heading` für Zwischenbilder | fertig (nur Header, Test `tests/game/test_unit_list.cpp`) |
| `game/events.h` | `GameEvent`, `EventQueue` (Leser mit eigenem Zeiger, zwei Ticks) | fertig (nur Header) |
| `mission/commands.h` | `Command`, `CommandSink`, `apply_command`, `DirectCommandSink` | fertig (nur Header) |
| `mission/script.h` | `MissionScript`, `ScriptHost`, `MissionStatus`, `SpawnRequest`, `DialogueDef` | `w6-missionsskript` |
| `mission/mission_task.h` (Ergänzung) | `MissionOutcome::LieutenantDead` (Ergebnis 3, Logzeile `0x584ee0`), `MissionHost::add_tick`, `set_loading_text`, `begin_end_fade`, `end_fade_done` mit Vorgaben | Task: fertig; Engine-Seite `w6-zusammenbau` |
| `mission/level_table.h` (Ergänzung) | `level_colour` (+0x24), `view_distance` (+0x58), alle 25 Zeilen mit Datentest gegen die Exe; `app::mission_view_settings` nimmt sie | fertig |
| `world/world.h` (Ergänzung) | `kInstanceHidden = 0x4` (vorher `0x10`, passte zu keiner Stelle) | fertig |
| `world/camera.h` (Ergänzung) | `GameCamera::Member`, `set_members` (Kameragruppen), Kommentar zur fernen Ebene korrigiert | `w6-einsatzeinheiten` |
| `core/debug_commands.h` (Ergänzung) | `Registry::add_target`, `resolve_target`, `targets` (Klickziele "art:name") | fertig (Test); Befehle `w6-zusammenbau` |
| `ui/frontend/front_end.h` (Ergänzung) | `FrontEndHost::write_platoon` | Engine-Seite `w6-zusammenbau`, Aufruf `w6-oberflaeche` |

### Entscheidungen 13.11 bis 13.14 (vom Orchestrator gesetzt, Bestätigung offen)

- 13.11: Ein Sprechkopf-Dialog endet nach der Länge seines Sprachsamples (WAV-Kopf), gleich ob ein Tongerät offen ist; ohne Datei 3 s.
- 13.12: Saat des Zufalls je Einsatz über `--seed N`, sonst aus der Uhrzeit wie das Original; Prüfläufe mit `--seed`.
- 13.13: Debug-Befehle der Pakete lesen nur; Prüfläufe ändern Zustand nur über `click`, `drag`, `key`; Klickziele liefern nur Bildschirmpunkte.
- 13.14: Spielstände nach `platoons/` im Spielordner, mit `--settings` daneben, bei gesperrtem Spielordner im Benutzerordner; dieser Ort wird zuerst gelesen.

### Weitere Festlegungen

- Modulkarte (architektur.md 2): `game` darf seit Welle 6 die Welt abfragen und Einheiten über `render/mesh_draw` und `SceneSink` zeichnen, `ai` darf die Welt abfragen; Wanzenlöcher liegen in `mission/bugholes` (sie lesen `mission/bughole_file.h`); Gesten der Maus liegen in `ui/ingame` statt `input/mission_gestures.h`.
- Debug-Befehle je Paket mit festen Namen (ein später angemeldeter Name verdeckt einen früheren): `units`, `unit` und Klickziel `unit:` (`w6-einsatzeinheiten`), `orders`, `path` (`w6-bewegung`), `weapons` (`w6-waffen`), `bugs` (`w6-bugs`), `objectives` (`w6-missionsskript`), `hud` (`w6-hud`), `sounds` (`w6-ton-einsatz`), Klickziel `world:` und Erweiterung von `state` (`w6-zusammenbau`).
- Gerüst des Abnahmelaufs: `tools/restta-scripts/c1m1a-sieg.txt` (`--mission C1M1A --seed 1`, wartet auf "C1M1A: Mission completed"); die Integration trägt Klickpunkte und Knöpfe ein.
- `app/mission_scene` bereitet `w6-zusammenbau` vor (Besitz von `UnitList`, `EventQueue`, `MsvcRand`, Phasengerüst); die Systeme der übrigen Pakete steckt die Integration ein (architektur.md 14, Verbindungen).
- Bauen: `w6-zusammenbau` und `w6-oberflaeche` bauen nur `restta_tests`, weil `restta` die Dateien beider braucht (`app/engine.cpp` bindet Front End und Schrift ein); den Lauf mit `--mission` prüft die Integration.

### Prüfung (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release), die zwölf Engine-Ziele: 0 Warnungen und 0 Fehler in `engine/`. `restta_tests` ohne `RESTTA_DATA` 890 ok, 0 Fehler, 108 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 998 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 6, `UnitList`, `EventQueue`, `apply_command`, Klickziele, Sichtweite und Levelfarbe gegen die Exe). `tools/check_xp.py` für alle zwölf Exes: XP ok.
- Meilenstein 5 unverändert: `tools/restta-scripts/c1m1a.txt` (Kopie mit eigenen Bildnamen `welle6-vorbereitung-*.png`) mit `--background --data D:/Games/stta/restta --settings <Temp>`: Exit 0, Einsatz C1M1A läuft, Zählungen wie nach Welle 5 (Start 3 Kacheln, 17 Kartenobjekte, Abstand 32,5; nach `KpPlus` 15,0), Bild gleich dem Stand von Welle 5. Spielordner danach ohne neue Datei.
- Trockenbau aller elf `RESTTA_ONLY`-Ausdrücke (je eigener Ordner, danach gelöscht): 11 von 11 ohne Warnung, `restta_tests` ohne und mit Daten grün. Linkproben (vorübergehende Testdateien, danach gelöscht) für die Pakete, die Welt, Wegnetz und Missionsdateien brauchen (`w6-bewegung`, `w6-waffen`, `w6-bugs`, `w6-missionsskript`, `w6-einsatzeinheiten`): 5 von 5 gelinkt und gelaufen. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Welle-6-Pakets (auch nicht künftige Dateien unter den Präfixen `ui/ingame/`, `ui/frontend/`, `mission/scripts/`), jeder trifft die eigenen.
- Andere Systeme und XP-Testrechner nicht gebaut bzw. nicht gelaufen (ausgesetzt, 30.11. und 2.12.).

## Welle 6 (3.12.)

Elf Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle elf fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Zusammengesteckt sind alle zehn Pakete für Meilenstein 6 in `app/mission_systems.h/.cpp`; `w6-indeo` (Meilenstein 7) ist eine Bibliothek mit Werkzeug, einen Filmspieler gibt es noch nicht. **Meilenstein 6 ist erreicht:** Das Skript `tools/restta-scripts/c1m1a-sieg.txt` spielt das Training C1M1A mit `--mission C1M1A --seed 1` nur über `click`, `drag` und `key` von der Landung bis "C1M1A: Mission completed" und `>[MISSIONCONTROLLER] ... SUCCESS!!`, danach steht die Nachbesprechung im Bild. Der Soldat läuft auf Befehl über das Wegnetz, die Smart Rifle feuert auf Klappziele und tötet den Arbeiter-Bug, Bugs handeln per KI. Einschränkung: Zielwahl und Angriff der Bugs sind nur in Tests belegt, im Lauf nicht beobachtet. In C1M1A gibt es nur den Arbeiter-Bug, der nach der Regel der KI nicht kämpft; in C1M3 wandern 17 Bugs per KI mit eigenen Aufträgen.

| Paket | Ergebnis |
|---|---|
| `w6-einheit` | `UnitDrawer`: Modell je Typ (Soldaten über `anims_rule`, Bugs feste Modelle), Animation je `UnitAnim` aus den Namenslisten der Exe (`unit_anim_table`, Soldaten `0x561884`, 14 Bug-Klassen), Lage über `yaw + pi/2` (`0x420980`), Detailstufe wie `fn_540eb0`, Waffe am Punkt "p", Auswahlring, Debug `unitdraw`, Werkzeug `restta_unitshot` |
| `w6-einsatzeinheiten` | Einheiten anlegen wie `fn_4edb00` Schritte 5 bis 8 (Platzierung, Kartenobjekte mit Klappzielen, Wanzenlöcher an Typ-9-Knoten, Strike-Team aus Zugplätzen 36 bis 56), `land_strike_team` (Formation Launch_V), Kameragruppen, Debug `units`, `unit`, Klickziel `unit:`; alle 25 Einsätze ohne Fehler |
| `w6-bewegung` | Wegsuche wie `fn_48b3c0` (12858 Suchen auf allen 25 Netzen gegen Breitensuche und Dijkstra), Route, Steuern wie `0x49c720`/`0x49c880`, Formationen, `UnitArrived`, `UnitStopped`, Debug `orders`, `path` |
| `w6-waffen` | Ausrüsten, Feuern mit `attack_check_flags_42d650`, Zielwahl nach Modus, Smart Rifle, Leichtgewehr, Werfer, Klaue, Klappziele (Klasse `0xf7`), Geschosse und Schaden, Debug `weapons` |
| `w6-bugs` | Bug-KI (Zielwahl `0x423260`, Zustände `0x4361e0`, Wandern), Wanzenlöcher nach `bh_*.txt` (318 Löcher aller Einsätze), Debug `bugs` |
| `w6-missionsskript` | `MissionController` (ScriptHost), Registrierung je Klasse, Skript C1M1A nach `0x4e6b20`/`0x4e7680`/`0x4e7bd0` mit 13 STTH_DEF und 58 wörtlichen Logmarken, Debug `objectives` |
| `w6-hud` | HUD aus `hud/hud.b2d` (22 Rahmen, 59 Knöpfe), Befehls- und Modusknöpfe, Zielzeile, Kompass, Sprechkopf-Rahmen, Gesten (Klick wählt, Rahmen, Rechtsklick befiehlt, Umsehen), Debug `hud`, Werkzeug `restta_hudshot` |
| `w6-ton-einsatz` | Sprechkopf-Abläufe (`audio/voice`, Ende nach Sprachlänge plus 0,25 s Ausblenden), Hörer an der Kamera, Ladegruppen, Musik des Levels, Brücke Ereignisse zu Effekten (`app/mission_audio`), Debug `sounds` |
| `w6-oberflaeche` | Kommas (Ursache Schriftwahl, nicht `text.cpp`), Besprechung `0x29` und Strike Team `0x2b`, Tooltips, Versionszeile, Ladegruppe 8 im Front End, Züge schreiben (`training.plt`, `inplay.plt`), Schatten wie das Original |
| `w6-zusammenbau` | `--mission NAME`, `--seed N`, Ladetexte der zehn Abschnitte, Schlussblende, Tick ohne Pause, Eingabe über `InputTask::deliver`, Spielstände nach 13.14, Klickziel `world:`, `state` im Einsatz, Texturen nach dem Einsatz frei |
| `w6-indeo` (M7) | Indeo-5-Dekoder: alle 2575 Bilder der drei Videos, bitgleich zu libavcodec auf allen Bildern mit Inhalt, 1,3 bis 1,6 ms je Bild; Werkzeug `restta_movieshot` |

### Prüfung der Integration (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, die 15 Engine-Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`, `restta_menushot`, `restta_soundtest`, `restta_terrainshot`, `restta_mapshot`, `restta_modelshot`, `restta_unitshot`, `restta_hudshot`, `restta_movieshot`: 0 Warnungen (`/W4`), 0 Fehler; ebenso der letzte inkrementelle Build nach den beiden letzten Korrekturen (Tooltip, Marken aus Create).
- `restta_tests` ohne `RESTTA_DATA`: 1079 ok, 0 Fehler, 135 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1214 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 15 Exes: XP ok.
- Meilenstein 6: `restta.exe --background --settings <Temp>/restta.ini --mission C1M1A --seed 1 --script tools/restta-scripts/c1m1a-sieg.txt` im Testordner: Exit 0. Logmarken in dieser Reihenfolge: "Einsatz geladen: C1M1A, 10 Schritte, 0.36 s", "Klappziele Typ 44 bei Nähe gesperrt: 6", "Typ 42 ... gesperrt: 6", "C1M1A: Dropship landed", "Strike-Team abgesetzt: 1 Einheiten bei (201.8, 280.0, 9.6), Formation Launch_V", Dialoge SS1, SS2, SS9, SS3, SS4, SS9, SS3, SS5, SS10, SS3, SS7, SS9, SS14, SS8 (dieselbe Folge wie der Test `mission: C1M1A Ablauf ...`), "Player stopped" dreimal, "Stealth mode", "Aggressive mode", "Berserk mode", "C1M1A: Worker bug killed ID=15" (163,1 s), "C1M1A: Mission completed" (186,2 s), `>[MISSIONCONTROLLER] ... SUCCESS!!`, ">Exiting mission controller<", ">Purging all texture data...", "Ende, Exit-Code 0". Kein Fehlversuch, keine Zeile "außerhalb des Wegnetzes". `weapons` zwischen den blauen Klappzielen (Aggressive, im Stand): 41 Schüsse, 39 Treffer; nach dem Tod des Arbeiter-Bugs: 154 Schüsse, 141 Treffer, 13 Fehlschüsse, 1 Toter. `sounds` während SS1: Ton 65, 2 Stimmen (Musik 10 und Sprache), Ladegruppe `0x04000000`, Hörer an der Kamera.
- Meilenstein 5 (Kopie von `tools/restta-scripts/c1m1a.txt` mit Bildnamen `welle6-m5-*`): Exit 0, Hauptmenü über Training bis C1M1A nur mit `click NAME`; Start (Bild 185, 32,5 m): 3 Kacheln, 8192 Dreiecke, 9 Kartenobjekte, 173 Polygone im Renderer; nach `drag` (Gieren 3,142 auf 1,942) und `key KpPlus` (Bild 214, 15 m): 10240 Dreiecke, 13 Kartenobjekte, 284 Polygone; die Bilder sind sichtbar verschieden (Soldat groß, anderer Ausschnitt).
- Meilenstein 4: `restta.exe --frames 400 --click 389,445,150 --settings <Temp>/restta.ini`: "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Tonsystem: 12 Effekte der Ladegruppe 0x8 geladen" (Front End), "Musik 6 gestartet", beim Klick auf Training "Effekt 55 abgespielt", "Effekt 56 abgespielt", "Musik 6: 224476 Frames geliefert" (5,1 s), Exit 0. Im Einsatz: "Ton des Einsatzes: Ladegruppe 0x04000000, 14 Effekte geladen". Angehört hat niemand.
- Bug-KI im Lauf: `--mission C1M3 --seed 1`, nach 300 Bildern `bugs`: 18 Bugs unter der KI, 17 im Zustand "wandert" (4 davon mit laufendem Move-Auftrag der KI), der Arbeiter-Bug "ruht"; `orders`: 4 Einheiten mit Auftrag; 9 Wanzenlöcher angelegt.
- Spielordner nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich). Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle6-c1m1a-start.png` | nach der Landung (Bild 84): Soldat Johnny mit Smart Rifle auf dem Gras bei SS1, Kamera folgt ihm (32,5 m), Hallenwand oben; HUD: Strike-Team-Leiste rechts unten, Kompass rechts, Zielzeile (Locale-Zeile 611), leerer Sprechkopf-Rahmen rechts oben | Kamerafahrt des Skripts (nicht verbunden), Gesicht im Platz der Leiste |
| `welle6-c1m1a-ss1-sprechkopf.png` | während SS1 (Bild 104), gleich wie das Startbild | Sprechkopf ohne Gesicht und Beschriftung (die Sprache läuft laut `sounds`) |
| `welle6-c1m1a-ss2-bewegung.png` | Soldat gewählt (grüner Ring) auf dem Weg nach SS2, Kamera gedreht und auf 50 m; links die Befehlsknöpfe (rot) und Modusknöpfe | |
| `welle6-c1m1a-aggressive-feuer.png` | Soldat steht zwischen den blauen Klappzielen, gelbe Leuchtspur der Smart Rifle zum Ziel; Zielzeile des Ziels 6 (Locale-Zeile 616) | Klappziele selbst unsichtbar (`unitdraw`: `ohne_modell: 12`), nur die Sockel der Karte |
| `welle6-c1m1a-berserk-kaefig.png` | Berserk, Soldat auf der Rampe vor dem Käfig (`c1m1_bugcage.pow`), Zielzeile des Ziels 8 (Locale-Zeile 618) | Arbeiter-Bug im Käfig verdeckt |
| `welle6-c1m1a-ss8-ziellinie.png` | Soldat an der Ziellinie SS8 hinter dem Käfig, der tote Arbeiter-Bug liegt im Käfig; Zielzeile des Ziels 9 (Locale-Zeile 619) | |
| `welle6-c1m1a-endbildschirm.png` | Endbildschirm nach Sieg und Schlussblende: Nachbesprechung mit dem Erfolgstext (zwei Zeilen, `texts`), Strike-Team-Leiste | linke Hälfte schwarz; Leiste zeigt "12/12" und zwölf Gesichter statt des einen Trainingssoldaten (vermutlich der Kampagnenzug) |
| `welle6-m5-hauptmenue.png` bis `welle6-m5-einsatzbesprechung.png` | Menüweg bis zur Besprechung: Besprechung jetzt mit Karte `tacmap_C1M1A`, Text in Schrift 1, Strike Team 1/1 mit Typsymbol | |
| `welle6-m5-c1m1a-start.png`, `-gedreht.png`, `-kpplus.png` | Karte über den Menüweg: Start, gedreht, 15 m (Soldat groß mit Waffe) | |
| `welle6-c1m1a-sieg-restta.log`, `welle6-c1m1a-sieg-debug_out.txt` | Log und Ausgabe aller Debug-Befehle des Laufs für Meilenstein 6 | |
| `welle6-m5-restta.log`, `welle6-m5-debug_out.txt`, `welle6-m4-restta.log`, `welle6-bugs-c1m3-restta.log`, `welle6-bugs-c1m3-debug_out.txt` | Läufe für Meilenstein 5, 4 und die Bug-KI | |

### Behobene Brüche

- Die Systeme der Pakete waren nirgends zusammengesteckt (die Szene hatte nur Einhängestellen). Neu `app/mission_systems.h/.cpp` (`MissionSystems`): Ladeschritte Wegnetz, Verwaltung (Attribute, Waffenwerte, Formationen, Missionsdateien, Bewegung, Geschosse, Waffen, Bug-KI, Modellbibliothek je Einsatz, Zeichner), Ton, Objekte (Platzierung, Kartenobjekte, Knoten, Wanzenlöcher), Strike-Team (Zug, Waffen aus der Ausrüstung, Kampfwerte aus dem Werteblock, Kameragruppen, HUD, Gesten, Debug `units`), Skript (Steuerung, Ladegruppe, Create); Phasen A bis E; Zeichnen der Einheiten und Geschosse; HUD in der Ebene Oberfläche; Weltabfragen unter dem Zeiger (`WorldPicker` über die zuletzt gezeichnete Ansicht und `World::raycast`).
- `EngineMissionScene` (`app/mission_scene.h`): Einhänger für die Eingabe (`add_input_hook`), Empfänger der Belegung statt nur Debug-Log (`set_action_sink`, sonst wirkten V, C, X, Z nie), `attach` für die Systeme (Abbau vor Welt und Laufzeitzustand), `level()`, `world() const`.
- Skriptmarken ohne Empfänger: C1M1A sendet `launch_v`, `poptarget_23b`, `poptarget_241`, `cage_open`, `cage_close`, `WeaponSystem` hört auf `poptarget.raise`/`poptarget.enable`, die Landung setzt niemand um. Brücke `bridge_signals` in Phase D (Entscheidung 16 i). Ohne sie stand das Team bei (0, 0).
- Marken aus Create gingen verloren: Ereignisse der Ladeschritte tragen Tick 0, der erste `EventQueue::begin_tick` des Einsatzes verwirft sie. Folge: Die roten Klappziele blieben freigegeben und wurden auf dem Weg nach SS5 abgeschossen. Behoben, indem die Brücke direkt nach Create einmal läuft; danach "gesperrt: 6" für beide Farben im Log.
- `MissionRuntime::status` blieb leer (Steuerung hat einen eigenen Stand): Phase D kopiert `MissionController::status_view()`, damit `outcome()` den Sieg meldet und `state` Ziel und Dialog zeigt.
- Ladegruppe 8 doppelt: Engine lud sie beim Öffnen des Tons vor, das Front End lädt und gibt sie seit `w6-oberflaeche` selbst frei. Vorladen entfernt; Logzeile "Tonsystem: 44100 Hz, 2 Kanäle, gestartet".
- "Musik N: ... Frames geliefert" fehlte im Menüweg, weil das Front End die Ströme beim Ende von `0x22` schließt, bevor `close_audio` sie sieht: Zeile jetzt auch in `FrontEndHost::stop_music`. Neu je Effekt des Front Ends "Effekt N abgespielt".
- Tooltip "Launch Team!" blieb im Einsatz am Zeiger stehen: wird beim Anlegen der Szene geleert.
- Doppelte Logzeile zur Ladegruppe des Einsatzes entfernt (`MissionAudio` schreibt sie selbst).

### Ergänzungen der Integration (additiv)

- Debug-Schnittstelle: `state` hat im Einsatz die Zeile `dialog` (laufender Sprechkopf aus `MissionStatus::dialogue`, sonst `-`), damit ein Skript auf das Ende von SS3 und SS9 warten kann, die mehrmals vorkommen (`waitfor log` findet alle Zeilen seit dem Start). Neuer Befehl `nodes [NOTIZ|alle]` (Knoten des Wegnetzes mit Lage, Schaltern, Region; nur lesen). Das HUD ist eine Ebene der Debug-Schnittstelle (`click agg_1`, `ui`).
- Klickfolge des Abnahmelaufs: Kamera mit `key KpMinus` auf 50 m und per `drag ... right` in Laufrichtung gedreht, damit `world:X,Y` im Bild liegt; Zwischenpunkte, wo das Ziel zu weit weg ist.

### Offen nach Welle 6

- Sprechkopf ohne Gesicht und Beschriftung (`MissionStatus` trägt `DialogueDef` nicht, Wunsch `w6-hud`); Plätze der Strike-Team-Leiste ohne Gesicht und Rang.
- Klappziele, Wanzenlöcher und andere Strukturen ohne Modell (`unitdraw`: `ohne_modell: 12` in C1M1A); Käfig nur mit Animation Special/Idle (vermutet).
- Kamerafahrten der Skripte (`camera_move`, `camera_release`) sind nicht verbunden (die Steuerung beendet sie nach der Dauer, die Kamera folgt der Spielfigur); die Sperre der Eingabe während der Fahrt (`set_input_enabled`) wirkt darum nie; `camera_yaw`, `mouse_look`, `event_icon`, `poptarget_242` ohne Wirkung.
- Effekte zu Ereignissen (Schuss, Treffer, Tod) ohne Regeln, die Waffen sind stumm.
- Allgemein: Ereignisse aus Ladeschritten (Tick 0) verwirft der erste `begin_tick`; die Brücke umgeht das nur für die Skriptmarken. Gehört in die Vorbereitung von Welle 7 (z.B. `MissionRuntime::begin_tick` beim Start auf den Tick der Szene setzen).
- Nachbesprechung nach dem Training zeigt "12/12" und zwölf Gesichter statt des Trainingszugs.
- In Einsätzen ohne Landung im Skript (C1M2, C1M3 und weitere) steht das Strike-Team bei (0, 0, Bodenhöhe) außerhalb der Karte; Start der übrigen Einsätze fehlt (Risiko für Meilenstein 7).
- Bug-Daten der Platzierung (`configure_bug`) nicht verbunden (Zuordnung Index zu Einheit fehlt in `mission/units`); Lichter der Karte nicht an den Einheiten (festes Licht im Sichtraum wie `restta_unitshot`).
- Bewegung außerhalb des Wegnetzes fährt geradeaus (Entscheidung 16 b), im Abnahmelauf nicht mehr nötig.
- Angriff der Bugs im Lauf nicht beobachtet (nur Tests), C1M1A hat keinen kämpfenden Bug.
- Änderungswünsche der Pakete an eingefrorenen Headern und Spezifikationen (in den Berichten, nicht umgesetzt): `ai/formation_file.h` Suche ohne Groß-/Kleinschreibung, `world/camera.h` Zustand für die kopierte Gruppenliste, `game/events.h` eigene Arten statt `ScriptSignal` und Kommentar zu `0x93a` ("Stop pressed"), `mission/script.h` `DialogueDef` als Zeilenfolge und Konstanten für `hud_enabled`, `mission/level_table.h` (`+0x70`, `+0x74`, `+0x90`, `+0x94`, `alert_bugs`, `bug_limit`), `assets/pdo.h` (`extent` ist die Mitte der Hüllkugel), `Unit` (Trefferrichtung, Todesvariante, Panzerung), `ui/text.h` (`shadow_offset`, gedrehte Zeile), `SoundSystem` (Dialog-Bus, Ende-Empfänger, Spalten 2 und 4), `MissionHost::purge_textures`, Modulkarte (`mission/units.cpp` bindet `render/projection.h` ein). Befunde für architektur.md 16 aus allen elf Berichten (u. a. `send_255_equals_4e88e0` ist der Verhaltensmodus, kein Trefferzähler; `0x93a` ist "Stop pressed"; Formationsknöpfe sind Verhaltensmodi).
- Offene Fragen: Entscheidungen 13.11 bis 13.16.

## Vorschlag Welle 7: Meilenstein 7 "Kampagne spielbar"

Ziel: alle 25 Einsätze laden und laufen je mindestens 300 Ticks ohne Absturz (Testschalter, Log je Einsatz); Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite; `.plt`-Spielstände werden im echten Ablauf geschrieben und byte-gleich wieder gelesen; Besprechungen mit Karte, Text und Zugplätzen; Videos über den eigenen Indeo-5-Dekoder (Intro-Filme und ein Missionsfilm als Bild belegt).

Architektur-Schritt vor Welle 7 (kein Paket):

- Ereignisse der Ladeschritte: `MissionRuntime` beginnt mit dem Tick der Szene, oder `EventQueue` behält Ereignisse mit Tick 0 bis zum ersten Leser; Test.
- Header einfrieren: Filmspieler (`video/movie_player.h`: AVI über `AviFile`, `Indeo5Decoder`, Ton über `audio/wav.h` mit `fmt` für einzelne Blöcke, Streaming-Textur), Einsatzstart je Level (`mission/start_positions.h`: Landung bzw. Startplatz des Strike-Teams), Durchlauf aller Einsätze (`--sweep`), Kampagnenablauf nach dem Ausgang (`game/flow.h`, Tabelle 3.7), `MissionStatus` mit Sprechkopf (`DialogueDef`) und offener Formationsleiste.
- Eingefrorene Header nachführen (Wünsche aus Welle 6, Liste "Offen nach Welle 6"), Befunde der elf Berichte in architektur.md 16, Entscheidungen 13.11 bis 13.16 klären.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w7-film` | Filmspieler (T T11): AVI-Ton (MS ADPCM, `coefs[32][2]` gegen `audio::adpcm::Coef`), Bild über `Indeo5Decoder` in eine Streaming-Textur, Takt nach `strh`, Abbruch per Taste; Filmzustände der Wurzel statt Überspringen (13.3 aufheben) | `video/movie_player.*`, `game/flow.cpp` (Filmzustände), Tests | Intro-Filme laufen beim Start, `--shot` während Hasbro-, Bluetongue- und Intro-Film; ein Missionsfilm |
| `w7-einsatzstart` | Startplätze und Landungen aller 25 Einsätze (Skripte und Platzierung lesen, Strike-Team nicht mehr bei 0, 0), Kamera-Startpose | `mission/start_positions.*`, `mission/units.cpp`, Tests | alle 25 Einsätze: Strike-Team im Wegnetz, Datentest |
| `w7-durchlauf` | Testschalter `--sweep` (alle 25 Einsätze nacheinander je 300 Ticks, Log je Einsatz mit Einheiten, Fehlern, Bildzählung), Absturzschutz je Einsatz | `app/command_line.*`, `app/sweep.*`, Tests | Lauf über alle 25 Einsätze Exit 0, je Einsatz eine Logzeile |
| `w7-kampagne` | Ablauf nach dem Ausgang (Sieg: nächster Einsatz bzw. Kampagnenseite, Niederlage, Neustart), Nachbesprechung mit dem richtigen Zug, Beförderung und Debriefing-Punkte (K P6, `0x4b18f0`), `.plt` im echten Ablauf schreiben und lesen | `game/flow.*`, `ui/frontend/*`, `game/units/promote*`, Tests | Sieg in C1M1A führt nach C1M1B; geschriebener Spielstand byte-gleich wieder gelesen |
| `w7-skripte-training` | Skripte C1M1B, C1M1C, C1M1D (K P11 bis P13) nach dem Muster von C1M1A | `mission/scripts/*`, Tests | jedes Skript läuft mit Attrappen bis zum Sieg (Test) |
| `w7-skripte-kampagne` | Missionsskripte der Kampagne, zuerst die Ziele und Ausgänge (K P14 bis P34), soweit für Laden und Laufen nötig | `mission/scripts/*`, Tests | alle Skripte registriert, Create ohne Fehler |
| `w7-strukturen` | Modelle der Strukturen (Klappziele, Wanzenlöcher, Geschütze), Käfig-Animation am Klassencode `0x473b10`, Lichter der Karte an den Einheiten | `game/units/unit_draw.*`, `game/units/unit_anim_table.*`, Tests | Klappziele sichtbar, `ohne_modell: 0` in C1M1A |
| `w7-hud-ton` | Sprechkopf mit Gesicht und Beschriftung, Gesichter und Ränge in der Leiste, Effekte zu Schuss, Treffer und Tod (Regeln aus den Waffendaten), Kamerafahrten der Skripte mit Eingabesperre | `ui/ingame/*`, `app/mission_audio.*`, `app/mission_systems.*`, Tests | Bild des Sprechkopfs mit Gesicht; `sounds` zählt Effekte beim Schuss |
| `w7-besprechung` | Besprechungen aller Einsätze mit Karte, Text, Zugplätzen und Xenograph, Kampagnenseite | `ui/frontend/*`, Tests | Bild je Kapitel gegen das Original |

Unabhängig baubar: jedes Paket hängt nur an den eingefrorenen Headern und an Welle 2 bis 6; `w7-durchlauf` testet gegen eine Attrappe des Einsatzstarts. Die Integration von Welle 7 fährt `--sweep` über alle 25 Einsätze, C1M1A bis zur Kampagnenseite, und zeigt die Filme per `--shot`.

## Vorbereitung Welle 7 (3.12.)

Architektur-Schritt vor zehn parallelen Paketen. Ziel der Welle ist Meilenstein 7 nach dem Kriterium der Schleife: alle 25 Einsätze laden und laufen je mindestens 300 Ticks ohne Absturz (Testschalter, Log je Einsatz); Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite; `.plt`-Spielstände werden geschrieben und vom eigenen Leser byte-gleich gelesen; Besprechungen mit Karte, Text und Zugplätzen; Videos über den eigenen Indeo-5-Dekoder. Eingearbeitet sind das Gate und die Abnahme von Welle 6 (Commit `1163e7f`): Den Angriff der Bugs belegt der Durchlauf über seine Zählung je Einsatz (C1M3), Strukturen bekommen Modelle (`w7-strukturen`), Sprechkopf, Effekte und Kamerafahrten kommen mit `w7-hud-ton`, die Nachbesprechung nach dem Training zeigt den richtigen Zug (`w7-ablauf`, `w7-kampagne`), das Strike-Team landet in allen Einsätzen (`w7-einsatzstart`), der Filmspieler kommt mit `w7-film`. Aufträge mit vollständigem Text: `work/welle7.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14.

### Umfang

| Kriterium Meilenstein 7 | Pakete | Beleg bei der Integration |
|---|---|---|
| 25 Einsätze je 300 Ticks | `w7-ablauf` (`--sweep`), `w7-einsatzstart` (Strike-Team landet überall), `w7-strukturen` | `--sweep` Exit 0, je Einsatz eine Logzeile mit Strike-Team im Wegnetz, Schaden und Toten |
| Sieg führt weiter | `w7-ablauf` (Ergebnis, Trainingsweg), `w7-kampagne` (Nachbesprechung, nächster Level), Skripte | C1M1A gewinnen, Trainingsauswahl, C1M1B startet; C1M2 gewinnen (wenn das Skript es trägt), Nachbesprechung, Besprechung C1M3 (13.18) |
| Spielstände | `w7-kampagne` | `inplay.plt` nach der Nachbesprechung geschrieben, byte-gleich gelesen und wieder geschrieben |
| Besprechungen | `w7-kampagne` | je Kapitel ein Bild der Besprechung mit Karte, Text und Plätzen |
| Videos | `w7-film` | je Film ein Bild während des Films (Debug `movie`) |

Missionsskripte: In dieser Welle kommen die Trainings C1M1B bis C1M1D und das erste Kapitel C1M2 bis C1M7 (vier Skript-Pakete). Die Skripte der Kapitel 2 und 3 und ENDGAME (Klassen 15 bis 29) kommen später; diese Einsätze laufen bis dahin ohne Ziele, was das Kriterium "laden und laufen" nicht berührt.

Einen Missionsfilm gibt es nicht (Entscheidung 13.17): Die Videotabelle `0x58cf04` hat drei Einträge, die Exe nennt keine weitere AVI, `fmv/` der Installation und der CD (`troopers.iso`, nur gelesen) enthalten nur die drei Intro-Filme. Das Kriterium "ein Missionsfilm als Bild" ist darum nicht erfüllbar; belegt werden alle drei Filme. offene Frage.

### Nahtstellen (in diesem Schritt umgesetzt)

- `game::EventQueue`: Ereignisse vor dem ersten `begin_tick` (Ladeschritte, Create des Skripts) bekommen den Tick des ersten Aufrufs und bleiben zwei Ticks (Test). Die Brücke der Skriptmarken läuft weiter direkt nach Create, damit die Klappziele vor dem ersten Tick gesperrt sind.
- `mission::MissionStatus::dialogue_number`, `dialogue_def` (Sprechkopf für das HUD), gesetzt und gelöscht in `MissionController`.
- `gfx::TextureRegistry::create_streaming`, `update_streaming`: Streaming-Textur als gewöhnliche Kennung für Canvas und Renderer (Test mit Attrappe des Backends).
- Filme: Die Wurzel legt ohne `nomovies` das Front End mit Modus 4 an (`game/flow.cpp`, wie das Original); das Front End öffnet `ui::MovieScreen` je Film und danach das Hauptmenü (Art 5 Fall 6, `ui/frontend/front_end.cpp`). `ui::MovieOutput` liefert die Engine über `FrontEndHost::movie_output` (`app::EngineMovieOutput`, Platzhalter: liefert false, der Bildschirm schreibt "Video übersprungen: <Pfad>" und schließt). Tests der Wurzel und des Front Ends nachgeführt.
- `FrontEndHost::last_mission_result` (Vorgabe `nullptr`) und `EngineFrontEndHost::Links::last_mission_result`, `movie_output`.
- Skriptklassen 6 bis 14 in `mission/script_registry` eingetragen (Handler und Datengröße aus `tables_register_all_4ed8e0`), Fabriken in `mission/scripts/scripts.h` mit Platzhaltern (liefern `nullptr`, Logzeile "noch ohne Skript"); der Test der Registrierung prüft ENDGAME statt C1M1D.
- `world::GameCamera::begin_script`, `end_script`, `script_active`, `step_script` deklariert (Umsetzung `w7-hud-ton` in der neuen Datei `world/camera_script.cpp`).
- Kommentar zu `0x93a` in `game/events.h` ("Stop pressed", Befund `w6-missionsskript`).

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `video/movie_player.h` | `MoviePlayer`, `MovieInfo` | `w7-film` |
| `ui/movie_screen.h` | `MovieOutput`, `MovieScreen` (nur Header) | Rümpfe `w7-film` |
| `app/movie_output.h` | `EngineMovieOutput` | `w7-film` |
| `mission/mission_result.h` | `MissionResult`, `SoldierResult`, `make_mission_result` | fertig (inline, Test); erzeugt `w7-ablauf`, ausgewertet `w7-kampagne` |
| `mission/start_positions.h` | `StartPlacement`, `StartKind`, `start_placements`, `find_start_placement`, `resolve_start` | `w7-einsatzstart` |
| `mission/scripts/scripts.h` | Fabriken `make_c1m1b` bis `make_c1m7` | die vier Skript-Pakete |
| `game/events.h`, `mission/script.h`, `gfx/texture_registry.h`, `ui/frontend/front_end.h`, `world/camera.h` (Ergänzungen) | siehe Nahtstellen | fertig bzw. `w7-hud-ton` (Kamera) |

### Entscheidungen 13.17 bis 13.20 (vom Orchestrator gesetzt, Bestätigung offen)

- 13.17: Es gibt genau drei Filme, keinen Missionsfilm; belegt werden alle drei. Die Filme laufen im Front End (Modus 4, Bildschirm 0x32), 13.3 ist aufgehoben. Abnahmeläufe ab dem Hauptmenü bekommen den Originalschalter `nomovies`.
- 13.18: Sieg im Training führt wie das Original in die Trainingsauswahl (`0x5bb1a4` = 1), Sieg in der Kampagne in die Nachbesprechung mit Fortschreiben des Zugs und dann zum nächsten Level. Beleg im Lauf: C1M1A, Trainingsauswahl, C1M1B; für die Kampagne C1M2, wenn das Skript den Sieg trägt, sonst nur ein Test über `MissionResult` (Abbruch und Niederlage führen ins Hauptmenü, nicht in die Nachbesprechung). Befund: Die Engine setzte `0x5bb1a4` nie; daher die Nachbesprechung mit 12/12 nach dem Training.
- 13.19: `--sweep [N]`: alle 25 Einsätze in einem Prozess, je N Ticks ab dem ersten Tick des Einsatzes (Vorgabe 300), Ende per Neustart auf den nächsten Level, Logzeilen "Durchlauf: Start i/25 NAME" und je Einsatz das Ergebnis mit Zählung von Schaden und Toten; kein Absturzschutz im Prozess.
- 13.20: Ohne Landung des Skripts setzt die Integration das Strike-Team nach `mission/start_positions` sofort ab.

### Weitere Festlegungen

- Kein Paket ändert `mission/controller.*`, `mission/script_registry.*`, `mission/script.h` und `app/mission_systems.*`; Wünsche der Skript-Pakete an die Steuerung gehen über eigene `ScriptSignal`-Marken mit Präfix des Levels, die die Integration in `bridge_signals` umsetzt.
- Debug-Befehle je Paket mit festen Namen: `movie` (`w7-film`), `start` (`w7-einsatzstart`), `sweep`, `result` (`w7-ablauf`), `campaign` und Erweiterung von `frontend` (`w7-kampagne`), `unitdraw` erweitert (`w7-strukturen`), `hud`, `sounds` erweitert und neu `camera` (`w7-hud-ton`); die Skripte melden ihren Zustand über `MissionScript::debug_state` im vorhandenen `objectives`.
- Bauen: Jedes Paket baut nur `restta_tests` und seine Werkzeuge (`restta_unitshot`, `restta_hudshot`); `restta` braucht die Dateien aller Pakete und läuft erst bei der Integration.

### Prüfung (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, die 15 Engine-Ziele: 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA` 1082 ok, 0 Fehler, 135 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 1217 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 7, Ereignisse vor dem ersten Tick, Streaming-Textur; nachgeführt: Wurzel mit Modus 4, Front End mit Filmbildschirm, Registrierung der Skripte). `tools/check_xp.py` für alle 15 Exes: XP ok.
- Meilenstein 6 unverändert (Kopie von `tools/restta-scripts/c1m1a-sieg.txt` mit Bildnamen `welle7-vorbereitung-*.png`, `--mission C1M1A --seed 1`, `--data D:/Games/stta/restta`, `--settings <Temp>`): Exit 0, "Klappziele Typ 44/42 bei Nähe gesperrt: 6", "Worker bug killed ID=15" bei 163,1 s, "C1M1A: Mission completed" bei 186,2 s wie nach Welle 6; die Ereignisse aus Create, die jetzt auch die übrigen Leser sehen, ändern den Ablauf nicht.
- Meilenstein 5 (Kopie von `tools/restta-scripts/c1m1a.txt`, Bilder `welle7-vorbereitung-m5-*.png`): Exit 0; die drei Filme laufen jetzt über den Filmbildschirm des Front Ends und werden dort übersprungen (drei Zeilen "Video übersprungen" in 0,15 s), danach Hauptmenü, Training bis C1M1A; Zählungen wie nach Welle 6 (Start 3 Kacheln, 8192 Dreiecke, 9 Kartenobjekte; nach `KpPlus` 10240 Dreiecke, 13 Kartenobjekte).
- Meilenstein 4: `--frames 400 --click 389,445,150`: "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Musik 6 gestartet", "Effekt 55 abgespielt", "Musik 6: 219351 Frames geliefert", Exit 0.
- Spielordner nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich).
- Trockenbau aller zehn `RESTTA_ONLY`-Ausdrücke aus `work/welle7.json` (je eigener Ordner `build/probe-<paket>`, danach gelöscht) mit vorübergehenden Linkproben für die neuen Testdateien (Film: AVI, Indeo 5, Streaming-Textur, Mischer, Filmbildschirm; Startplätze und Skripte: Missionsdateien, Wegnetz, Karte; Ablauf: `MissionRuntime`, `MissionResult`; Kampagne: Spielstand, `next_level`; Kamera: `World`), Proben danach gelöscht: 10 von 10 ohne Warnung, `restta_tests` ohne und mit Daten grün, XP ok. Zwei Ausdrücke dabei korrigiert: `w7-einsatzstart` braucht `world/camera.cpp` (die Tests von `mission/units` legen `GameCamera` an), darum setzt `w7-hud-ton` die Skriptfahrten in der neuen Datei `world/camera_script.cpp` um; `w7-strukturen` braucht `render/gl_terrain.cpp` für `restta_unitshot`. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Pakets (auch künftige Dateien unter `ui/frontend/` und `ui/ingame/`), jeder trifft die eigenen.
- Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt, 30.11. und 2.12.).

## Welle 7 (3.12.)

Zehn Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle zehn fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Verbunden sind sie in `app/mission_systems.cpp` (Startplätze, Bug-Daten, Kamerafahrten, Sprechkopf, Leiste, Ton, Licht der Karte, Wanzenlöcher, Pflichtausrüstung), `app/mission_scene.cpp` (Skriptfahrt statt Folgen) und den schon von `w7-ablauf` verdrahteten Stellen in `app/engine.cpp` (`--sweep`, Ergebnis, Trainingsweg). Im echten Lauf belegt: alle 25 Einsätze je 300 Ticks (`--sweep`), Sieg in C1M1A führt über die Trainingsauswahl nach C1M1B, Speichern und Laden über 0x25 mit `.plt`, Besprechungen mit Karte, Text und Zugplätzen, alle drei Filme über den eigenen Indeo-5-Dekoder. Nicht belegt: ein Missionsfilm (gibt es im Spiel nicht, Entscheidung 13.17) und ein Sieg in einem Kampagneneinsatz (C1M2 bis C1M7 brauchen Sequenzen, Rückholzone und Spezialbefehle, siehe Offen); den Weg Sieg, Nachbesprechung, nächster Level belegt nur der Test über `MissionResult` (13.18). **Meilenstein 7 ist damit nicht erreicht, bestätigt bleibt Meilenstein 6:** Das Kriterium verlangt einen Missionsfilm als Bild; nach Kriterium fehlt nur er, sobald der Auftraggeber 13.17 bestätigt, dazu fehlt im Lauf ein Kampagnensieg ("Kampagne spielbar").

| Paket | Ergebnis |
|---|---|
| `w7-film` | `video::MoviePlayer` (AVI, Indeo 5, PCM und MS ADPCM, Takt nach `strh`), `EngineMovieOutput` (Streaming-Textur, Tonstrom auf `Bus::Video`), Filmbildschirm 0x32 mit Abbruch nur über Escape und Leertaste (0x52d1a0), Debug `movie`; alle drei Filme bitgleich zum direkten Dekoderlauf |
| `w7-einsatzstart` | Startplatz-Tabelle aller 25 Level mit Beleg (`launch_v`, SSDropShipLeave 0xf4, Punkte aus `.sse`), `land_at_start`, Kürzen der Formation auf das Wegnetz, Bug-Daten der Platzierung, Debug `start` |
| `w7-ablauf` | `--sweep [N]` (13.19), `MissionResult` an das Front End, Trainingsweg über 0x5bb1a4 (13.18), Ende von außen, Debug `sweep`, `result` |
| `w7-kampagne` | `game/campaign` (Punkte 0x4b18f0, Nachschub, Beförderung, nächster Level), Nachbesprechung mit Ergebnis, `inplay.plt` schreiben, Besprechungen aller 25 Level, Laden und Speichern 0x25, Debug `campaign`, `frontend` erweitert |
| `w7-skripte-training` | Skripte C1M1B, C1M1C, C1M1D (Klassen 6 bis 8) mit Tests bis Sieg und Niederlage |
| `w7-skripte-c1m2` | Skripte C1M2, C1M3 (Klassen 9, 10) |
| `w7-skripte-c1m4` | Skripte C1M4, C1M5 (Klassen 11, 12) |
| `w7-skripte-c1m6` | Skripte C1M6, C1M7 (Klassen 13, 14) |
| `w7-strukturen` | Modelle aller Einheitentypen der 25 Einsätze (Klappziele 0xf7, Käfig, Wanzenlöcher, Twin-Geschütze), Licht der Karte an den Einheiten, Debug `unitdraw` erweitert |
| `w7-hud-ton` | Skriptfahrten der Kamera (`world/camera_script.cpp`, nlerp wie 0x4f1c20), Sprechkopf mit Gesicht und Beschriftung, Gesicht und Rang je Platz der Leiste, Kinobalken, Effekte zu Schuss und Tod (Smart Rifle, Leichtgewehr, zwölf Bug-Klassen, Rufe der Soldaten), Debug `camera`, `hud` und `sounds` erweitert |

### Prüfung der Integration (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release), alle 15 Engine-Ziele: 0 Warnungen (`/W4`), 0 Fehler in `engine/`.
- `restta_tests` ohne `RESTTA_DATA`: 1208 ok, 0 Fehler, 176 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1384 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 15 Exes: XP ok.
- Durchlauf (`tools/restta-scripts/durchlauf.txt`, `--sweep --seed 1`): Exit 0, 25 Zeilen "Durchlauf: NAME fertig, 300 Ticks, ...", "Durchlauf: 25 von 25 Einsätzen gelaufen", kein Einsatz vor 300 Ticks vom Skript beendet, 0 Fehlerzeilen. Strike-Team im Wegnetz (lebende Einheiten am Ende): Training 1 von 1 (Zug aus `training.plt` mit Johnny), Kampagne 12 von 12 (C3M4 1 von 1, die übrigen elf gefallen), ENDGAME 0 von 12 (Wegnetz ohne Regionen, 13.21 b). Schaden und Tote aus den Ereignissen: C1M2 27 Schaden, 3 Tote; C3M1 5 und 1; C3M4 27 und 12 (elf Soldaten des Strike-Teams fallen in 10 s, Debug `sweep` bei Tick 211: Schadenssumme 733,2 aus 26 Ereignissen); C3M5 4 und 0. Damit ist der Angriff der Bugs im Lauf belegt. Vor der Integration lief derselbe Durchlauf ebenfalls durch, aber mit "im Wegnetz ?" (Abfrage nicht verbunden), dem Strike-Team bei (0, 0) in allen Einsätzen ohne Landung im Skript und C1M1C nach 1 Tick verloren (Pflichtausrüstung).
- Trainingsweg (`tools/restta-scripts/training-weg.txt`, `nomovies --seed 1`): Exit 0. Hauptmenü, Training, TR_1, Besprechung C1M1A, Sieg nach der Klickfolge von Welle 6 ("C1M1A: Mission completed" bei 189,7 s), "Ergebnis des Einsatzes: C1M1A gewonnen, 1 Soldaten (0 tot), 1 Feinde tot", zurück in die Trainingsauswahl, TR_3 ("Weapons Proficiency"), Besprechung C1M1B mit 12/12, "Einsatz C1M1B: Zug NoName aus platoons/training.plt (12 Soldaten)", "Strike-Team abgesetzt: 12 Einheiten bei (103.9, 288.3, 7.7)" über `launch_v` des Skripts im ersten Tick (Debug `start`: "abgesetzt: skript launch_v").
- Meilenstein 6 (Kopie von `c1m1a-sieg.txt` mit Bildnamen `welle7-m6-*`, `--mission C1M1A --seed 1`): Exit 0, "C1M1A: Mission completed" bei 185,9 s, SUCCESS. Neu im Ablauf: zwei Kamerafahrten des Skripts (10 s und 4 s, "Camera Control End (2)" und "(3)"), Eingabe gesperrt bis zum Ende von SS1 ("Kamerafahrt des Skripts beendet, Eingabe frei" bei 19,1 s); die Klickfolge brauchte keine Änderung.
- Spielstände (`tools/restta-scripts/kampagne.txt`, `nomovies --seed 1`): Exit 0. Weiterspielen mit `inplay.plt` der Installation (C1M2, 19 Soldaten), Besprechung C1M2, Speichern auf Platz 1 unter "welle 7" ("Spielstand platoons/sg1.plt geschrieben ... 4728 Byte" neben `--settings`), Hauptmenü, Laden von Platz 1 (`LS_LOAD_OK` schreibt `inplay.plt`, 4728 Byte), C1M2 startet mit "Zug welle 7 aus platoons/inplay.plt" und 12 von 12 im Wegnetz. `sg1.plt` und das daraus geladene und neu geschriebene `inplay.plt` sind bis auf die Zeile "Auto-Generated on <Zeit>" (Zeitpunkt des Schreibens) und die Prüfsumme am Ende gleich (`cmp`: 2 Bytes verschieden, beide in diesen Feldern). Byte-gleiches Lesen und Schreiben aller `platoons/*.plt` der Installation belegt der Datentest von `w7-kampagne`.
- Filme (`tools/restta-scripts/filme.txt`, ohne `nomovies`): Exit 0. "Film gestartet: FMV/Hasbro Logo.avi (640x480, 223 Bilder, 30.00 B/s, Ton 22050 Hz)", "Film zu Ende ... 223 Bilder, 7.43 s"; Bluetongue 379 Bilder, 12,67 s; "Starship Troopers.avi (640x256, 1973 Bilder, 25.00 B/s, Ton 44100 Hz)", per Escape "Film abgebrochen ... bei Bild 703"; danach das Hauptmenü. Debug `movie` je Film mit `fehler: 0` und laufenden Tonframes.
- Meilenstein 5 (Kopie von `c1m1a.txt`, Bilder `welle7-m5-*`, `nomovies`): Exit 0. Das Skript wartet seit dieser Welle auf das Ende der Kamerafahrt; danach Gieren 3,142 auf 1,942 per `drag` und Abstand 32,5 auf 15,0 per `key KpPlus`, 24576 bzw. 10240 Dreiecke.
- Meilenstein 4 (`nomovies --frames 400 --click 389,445,150`): "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Musik 6 gestartet", "Effekt 55 abgespielt", "Musik 6: 223451 Frames geliefert", Exit 0. Im Einsatz: "Ton des Einsatzes: Ladegruppe 0x04000000, 14 Effekte geladen". Angehört hat niemand.
- Spielordner `D:/Games/stta/restta` nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich; `restta.exe` ersetzt, `restta.log` je Lauf neu), `platoons/inplay.plt` und `training.plt` unverändert (sha256). Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle7-film-hasbro.png` | Hasbro-Film bei Bild 91: dunkle, golden und violett beleuchtete Metallformen, Vollbild 640x480 | |
| `welle7-film-bluetongue.png` | Bluetongue bei Bild 168: Schriftzug "bluetongue" mit fliegendem Bug vor hellem Himmel, 640x344 mittig mit schwarzen Rändern oben und unten | |
| `welle7-film-intro-a.png` | Vorspann bei Bild 234: Landekapsel an Seilen über einer roten Wüste, 640x256 mittig | |
| `welle7-film-intro-b.png` | Vorspann bei Bild 703: grünes Streifenrauschen über die ganze Bildfläche | ist Inhalt des Films: libavcodec zeigt bei 28,12 s dasselbe Bild (Abgleich mit ffmpeg 7.1.1, nur als Vergleich gelesen) |
| `welle7-film-hauptmenue.png` | Hauptmenü nach dem Abbruch des Vorspanns | |
| `welle7-weg-*.png` | Menüweg, C1M1A mit Kamerafahrt (Kinobalken), Sprechkopf mit Gesicht von Major Reid und Beschriftung, Sieg, Trainingsauswahl, Übersicht und Besprechung C1M1B (Text "Weapons Proficiency", Karte der Halle, Strike Team 12/12 mit Gesichtern), C1M1B nach der Landung: zwölf Soldaten in Launch_V auf dem Hallenboden, Leiste mit zwölf Gesichtern und Rangsymbolen, Sprechkopf | Klappziele in C1M1B sind im Startbild nicht im Ausschnitt |
| `welle7-m6-*.png` | Meilenstein 6 wie in Welle 6; Klappziele jetzt als Pfosten auf dem Boden sichtbar, Einheiten mit dem Licht der Karte (flacher als vorher) | |
| `welle7-m5-*.png` | Karte C1M1A nach dem Menüweg: Start während der Kamerafahrt (Halle von oben, Kinobalken), nach der Fahrt (Soldat auf dem Gras), gedreht, 15 m | |
| `welle7-kampagne-uebersicht.png`, `-c1m2-besprechung.png` | Übersicht mit dem Text des Lagebilds und Besprechung C1M2: Text links, Karte "Mission Sector" mit sechs Symbolen rechts oben, Strike Team 12/12 mit Gesichtern | |
| `welle7-kampagne-speichern.png`, `-laden.png` | 0x25 mit dem Eintrag "welle 7" auf Platz 1 | |
| `welle7-kampagne-c1m2-start.png` | C1M2 bei Dämmerung: zwölf Soldaten auf dunklem Boden vor einem Hang, Leiste mit zwölf Gesichtern | keine Zielzeile im Bild |
| `welle7-durchlauf-c1m1c.png`, `-c1m3.png`, `-c2m1.png`, `-c3m4.png`, `-endgame.png` | Bilder während des Durchlaufs; C1M1C: Johnny vor der Hallenwand (Waffen laut Log Fanggewehr und Rakete), Zielzeile, Kinobalken der Kamerafahrt; C3M4: elf gefallene Soldaten in der Formation, einer steht | Ursache der Toten in C3M4 nicht untersucht (kein Bug im Ausschnitt) |

Logs im Scratchpad der Integration, Kopien unter `~/.claude/screenshots/re-stta/3251/welle7-*-restta.log` (Durchlauf, Trainingsweg, Meilenstein 6, Spielstände, Filme, Meilenstein 5 und 4).

### Behobene Brüche

- Kein Paket hat die Systeme der Welle 7 im Einsatz verbunden (Absicht, 14 Verbindungen 1 bis 3). In `MissionSystems` neu: Abfrage "im Wegnetz" für den Durchlauf (`set_nav_query`), Absetzen nach der Tabelle nach Create bzw. nach dem ersten Tick, wenn ein landendes Skript (C1M1B, C1M7) kein `launch_v` geschickt hat, Debug `start`, Landung des Skripts mit Kürzen auf das Wegnetz und Blick aus der Tabelle, Marke der Landung an die Skripte (`dropship_landed`, `c1m4_`/`c1m5_dropship_landed`, `c1m6_msg` 0x915), Bug-Daten der Platzierung an die Bug-KI, Zustand der Wanzenlöcher und Licht der Karte an den Zeichner, Sprechkopf und Leiste an das HUD, Zufall und Gesichter an `MissionAudio`, Ladegruppen C1M1B, C1M1C, C1M2 bis C1M5.
- Blick der Landung: Das float-Feld von `launch_v` taugt nicht (C1M1A schickt 0 ohne Richtung, C1M1B atan2 von (1, 0, 0), ebenfalls 0). Die Brücke nimmt den Blick aus der Startplatz-Tabelle (C1M1A (0, 1, 0), C1M1B (1, 0, 0)).
- Zugplätze: `mission/units.cpp` setzt `Unit::platoon_slot` auf 36 bis 56 (Platz in der `.plt`), `game/units/unit.h` und die Skripte C1M1C, C1M1D, C1M6, C1M7 zählen 0 bis 20. C1M1C fand darum nie ein Fanggewehr, C1M1D nie seine Trupps. Neu `mission::strike_team_place` in `mission/script.h`, die vier Skripte rechnen damit.
- C1M1C endete im ersten Tick (Pflichtausrüstung fehlt, Bericht `w7-skripte-training`): Pflichtausrüstung aus `interface.txt` beim Einsatzstart (Entscheidung 13.23). Danach läuft C1M1C im Durchlauf 300 Ticks.
- Kamerafahrten: Die Szene ruft während einer Fahrt `GameCamera::step_script` statt `follow` und meldet das Ende als `ScriptSignal "camera"`; `CameraControl::set_pose` (additiv) setzt die Pose ohne Sprung, damit die Fahrt Zwischenbilder hat.
- Kinobalken: Die Box `White32` aus `hud.b2d` deckt nicht, im Lauf blieben von den Balken nur die Ränder (in `restta_hudshot` auf schwarzem Grund unsichtbar). Jetzt volle Farbflächen; Test nachgeführt.
- Test der Steuerung erwartete C1M1D ohne Skript; jetzt ENDGAME.

### Ergänzungen der Integration (additiv)

- `mission/script.h`: `strike_team_place`. `input/camera_control.h`: `set_pose`. `app/mission_scene.h`: Merker der Skriptfahrt.
- Abnahmeskripte `tools/restta-scripts/durchlauf.txt`, `training-weg.txt`, `kampagne.txt`, `filme.txt`; `c1m1a.txt` wartet auf das Ende der Kamerafahrt.

### Offen nach Welle 7

- Kampagne im Lauf nicht gewinnbar: C1M2 bis C1M7 brauchen einen Abspieler der Skriptsequenzen (`.sse`, Ende als `sequence_end`/`sse_end`/`c1m6_msg` 0xc13), die Rückholzone von MISSCONT (Zone, Boot, Zurückholen), den HUD-Spezialbefehl "call retrieval" (0x928) und den Truck-Knopf, das Fanggerät (0x91f) und die Sonderbefehle an Einheiten (`*_unit_msg`). Die Marken der Skripte stehen in den Berichten (`work/welle7.json` und unten im Vorschlag); die Brücke kennt sie noch nicht und schreibt sie nur ins Debug-Log.
- Kein Missionsfilm (13.17, offene Frage). Ohne Bestätigung ist das Kriterium "ein Missionsfilm als `--shot`" nicht erfüllbar.
- Besprechungen der Kapitel 2 und 3 nur im Datentest (`w7-kampagne`, 24 Karten und 24 Texte), im Lauf nur Training und C1M2, weil kein Spielstand der Installation dort steht und kein Sieg dorthin führt.
- Nachbesprechung, Beförderung und Fortschreiben des Zugs nur im Test (kein Kampagnensieg im Lauf); Zählanimation, Medaillen, Aufrüstungsseite, Xenograph fehlen.
- HUD-Marke `c1m1d_hud` (Formation, gespeicherte Gruppe) sendet niemand: C1M1D ist ab Übung 3 nicht zu gewinnen. C1M1B: falsche Waffe vergleicht Waffentyp statt Geschosstyp (`w6-waffen`), Schaden gilt auch bei falscher Waffe.
- Eingabesperre: Ein Skript mit `camera_move` ohne `camera_release` sperrt die Eingabe bis zum Ende des Einsatzes (C1M7 hält die Kamera bis zur Freigabe; geprüft nur C1M1A im Lauf).
- Tote in C3M4 (elf Soldaten in 10 s ab der Landung, 26 Schadensereignisse mit zusammen 733,2): Ursache nicht untersucht; im Bild steht kein Bug neben dem Team, sechs Plasma-Bugs (300 Gesundheit) liegen auf der Karte verteilt. Zu prüfen: Reichweite und Schaden der Plasma-Geschosse oder ein Fehler der Schadensrechnung.
- `app/engine.h`: `debug_` steht nach `movies_` (Wunsch `w7-film`), nicht umgestellt, weil die Reihenfolge den Abbau der Logsenke trägt; die Abmeldung von `movie` ist abgesichert.
- Wünsche der Pakete an gemeinsame Header (nicht umgesetzt): Mischer ohne Master auf `Bus::Video`, Name einer Streaming-Textur bei `unload` frei, `ScriptHost` mit Kameralage, Effekt stoppen, Zieltext mit Zahl und Ergebnistext, `SpawnRequest` mit Gesicht, Rang und Waffe, eigene `EventKind` für Rückholung und Sequenzende, `LevelEntry` mit Lichtversatz, Unit-Zustand "verwundet", Blick der Merkmal-Einheiten aus der Kartenmatrix, `FrontEndHost::recruit_name`, `SoldierResult` mit Wanzenlöchern, Gefangenen und Erfahrung.
- Befunde der Pakete für architektur.md 16 (u. a. 0x473b10 ist das Klappziel, Blick C1M1A (0, 1, 0), 0x5bb1a4 ist der Trainingszug, Nachschub widerspricht K 3.6, Absender von 0x917, 0x918, 0x919, 0x91f, 0x928) stehen in den Berichten und sind noch nicht eingetragen.
- Offene Fragen: Entscheidungen 13.17 bis 13.25 (13.22 bis 13.25 neu aus dieser Welle).

## Vorschlag Welle 8: Meilenstein 7 "Kampagne spielbar" schließen

Ziel: ein Kampagneneinsatz im echten Lauf gewonnen (zuerst C1M2), danach Nachbesprechung, Fortschreiben des Zugs in `inplay.plt` und Besprechung C1M3 im Lauf; C1M3 bis C1M7 gewinnbar; Besprechungen der Kapitel 2 und 3 im Lauf erreichbar; dazu die Entscheidung zu 13.17 (Missionsfilm).

Architektur-Schritt vor Welle 8 (kein Paket):

- Eine gemeinsame Marken-Schnittstelle für Sequenzen und Rückholung statt Präfixen je Level: `EventKind` `SequenceStarted`/`SequenceEnded`, `RetrievalCalled`, `UnitRetrieved`, `DropshipLanded`, `Captured` in `game/events.h`; die Skripte von Welle 7 auf diese Arten umstellen (eine Brücke in `app/mission_systems.cpp` bis dahin).
- Header einfrieren: `world/sse_file.h` (Leser der `export/sse/*.SSE`: Schlüssel, Befehle `N<i>C0`, Länge, Einträge TrooperNN, Kamera), `mission/sequence_player.h` (Abspielen je Tick, Befehle als Ereignisse, gebundene Einheiten), `mission/retrieval.h` (Zonentabelle 0x5b8620, Zustandsmaschine `table_entries_update_4f2ea0`, Boot), HUD-Spezialbefehle in `ui/ingame/hud.h`.
- `Unit::platoon_slot` auf eine Regel festlegen (0 bis 20 wie `unit.h` oder 36 bis 56) und alle Nutzer nachziehen; `ScriptHost` um Kameralage und Ergebnistext ergänzen; Befunde der Welle 7 in architektur.md 16; Entscheidungen 13.17 bis 13.25 klären.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w8-sequenzen` | Leser und Abspieler der Skriptsequenzen (Takt vermutet 4800 je s, am Original prüfen), Befehle und Ende als Ereignisse, Kamera der Sequenz über `GameCamera::begin_script` | `world/sse_file.*`, `mission/sequence_player.*`, Tests | alle `.sse` der 25 Einsätze gelesen; C1M2 "DropShip" endet nach seiner Länge |
| `w8-rueckholung` | Rückholzone und Boot (MISSCONT 0x4f2ea0, 0x4f2b10, 0x4f3470), Zurückholen des Strike-Teams, Zähler je Zone | `mission/retrieval.*`, Tests | C1M2 im Test mit echter Zone bis Won |
| `w8-hud-spezial` | Spezialbefehle des HUD (call retrieval 0x928, Truck-Knopf C1M4, Ext COM3 0x92b), Formations- und Gruppenmarke für C1M1D | `ui/ingame/*`, Tests | Knopf "call retrieval" per `click` im Lauf |
| `w8-fang` | Fanggerät (Klasse 0xba, `entry_ba_message_50de30`), Bergen des Bugs, Treffer nur mit passendem Geschosstyp (C1M1B) | `game/weapons*`, Tests | C1M1C und C1M6 Fang im Test |
| `w8-skripte-c2` | Missionsskripte C2M1 bis C2M7 (Klassen 15 bis 21) | `mission/scripts/c2m*`, Tests | jedes Skript bis Sieg im Test |
| `w8-skripte-c3` | Missionsskripte C3M1 bis C3M7 und ENDGAME (Klassen 22 bis 29) | `mission/scripts/c3m*`, `endgame*`, Tests | wie oben |
| `w8-nachbesprechung` | Zählanimation, Medaillen, Aufrüstungsseite 0x51fdd0, Xenograph, Ausrüstungsbildschirm mit Pflichtausrüstung (ersetzt 13.23) | `ui/frontend/*`, Tests | Bild der Nachbesprechung nach dem Sieg in C1M2 |

Unabhängig baubar: jedes Paket hängt nur an den neuen Headern und an Welle 2 bis 7. Die Integration von Welle 8 spielt C1M2 per Skript bis zum Sieg, zeigt Nachbesprechung, `inplay.plt` mit C1M3 und die Besprechung C1M3, wiederholt den Durchlauf und die Läufe für Meilenstein 4 bis 6 und prüft auf dem XP-Testrechner, sobald es wieder läuft.

## Vorbereitung Welle 8 (4.12.)

Architektur-Schritt vor neun parallelen Paketen. Ziel der Welle ist der Teil von Meilenstein 7, der nach der Abnahme von Welle 7 fehlt: ein Kampagneneinsatz im echten Lauf per `--script` ohne Cheats gewonnen (zuerst C1M2), danach Nachbesprechung, `inplay.plt` mit C1M3 und Besprechung C1M3 (Entscheidung 13.30). Alle übrigen Teile des Kriteriums sind seit Welle 7 belegt (`--sweep` über 25 Einsätze, Spielstände, Besprechungen); Videos gehören seit 13.26 nicht mehr dazu, die Frage nach einem Missionsfilm entfällt (13.31). Eingearbeitet sind die Rückmeldung der Abnahme und des Gates von Welle 7 (bestätigt bleibt Meilenstein 6), die HUD-Änderungen vom 4.12. (`67cfd52`, `d4c3391`; offen Munitionsbalken, aktive Waffe, Leer-Symbol, jetzt in `w8-hud`) und Entscheidung 13.26 (`509e14d`). Aufträge mit vollständigem Text: `work/welle8.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14.

### Probe im echten Lauf (vor dem Einfrieren)

Mit dem Stand nach Welle 7 (`--mission C1M2 --seed 1`, Live-Kanal `--debug-dir`, nur `click`, `drag`, `key`):

- Wanzenlöcher fallen unter Gewehrfeuer: Strike-Team in Schritten von etwa 40 m nach Osten (Kamera per `drag 220,240 425,240 right 10` und `drag 320,300 280,300 right 10` auf Gieren 1,49, zweimal `KpMinus`), neben Loch 1 bei (686,9, 716,95) war es nach etwa 10 s zerstört (`gesundheit=0.0/150.0`, `zustand=zerstört`), das Skript zählte "c1m2_löcher: 4" und setzte Zieltext 0x292 (Zeile 658). `click unit:9 right` traf das Loch nicht (der Picker lieferte einen Bewegungsbefehl), das Team schoss trotzdem: Verbindung 4 der Integration.
- Geografie C1M2 für das Abnahmeskript (an `w8-c1m2` übergeben): Strike-Team nach der Landung um (466,5, 718,8), Leutnant Einheit 14; Löcher 9 bis 13 bei (686,90, 716,95), (598,48, 453,67), (301,76, 355,11), (152,57, 325,42), (246,04, 648,79); Knoten RZone (607,85, 133,58), MDoor (594,31, 145,27), SS7 (630,83, 116,18). Klicks auf die Karte, die auf einer HUD-Tafel landen (UnitInfo links oben), gehen ans HUD, nicht an die Karte.
- Ohne Brücke blieb C1M2 in Zustand 4 mit "c1m2_sequenz_läuft: 1" und "c1m2_landung_fertig: 0" stehen (keine Sequenz endete, keine Landung erreichte das Skript).

### Gemeinsame Ereignisse und Header (architektur.md 7, Entscheidung 13.27)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `game/events.h` (Ergänzung) | Arten `SequenceStart` bis `HudState` hinten angehängt, Schalter `kSequenceCamera`, `kSequenceLoop` | fertig (nur Header) |
| `world/sse_file.h` | Datentypen der `.sse`, `parse_sse`, `load_sse`, `sse_position_at` | `w8-sequenzen` (Platzhalter liefert Error) |
| `mission/sequence_player.h` | `SequencePlayer`, Kurzform `start_sequence` | `w8-sequenzen` (Platzhalter beendet jede Sequenz sofort mit "Sequenz übersprungen") |
| `mission/retrieval.h` | `Retrieval`, `RetrievalAction`, `RetrievalZoneState`, Kurzform `retrieval_zone` | `w8-rueckholung` (Platzhalter merkt nur Zonen) |
| `mission/script.h` (Ergänzung) | `MissionStatus::objective_text`, `result_line`, `CameraLook`, `ScriptHost::show_objective_text`, `set_result_text`, `camera_look` (mit Vorgaben) | fertig; Engine-Seite `MissionController::Links::camera_look` |
| `ui/ingame/hud.h` (Ergänzung) | `SpecialCommand`, `special_bit`, `SpecialCommandSource`, `Hud::set_special_commands` | `w8-hud` |
| `game/units/unit.h` (Kommentar) | `platoon_slot` ist der Platz in der `.plt` (13.24, 13.29) | fertig |

### Nahtstellen (in diesem Schritt umgesetzt, `app/mission_systems.cpp`)

- `SequencePlayer` und `Retrieval` werden vor Create des Skripts angelegt (C1M2 startet die Sequenz DropShip in Create) und in Phase D nach Skript und Brücke getickt; Quelle der Sonderbefehle: "call retrieval" am Leutnant, solange `Retrieval::call_enabled()`; Blick der Kamera an die Steuerung (`camera_look`). Der Kamera-Einhänger der Sequenzen bleibt unverbunden (13.28).
- Die Tabellenlandung meldet `DropshipLanded` (unit = `kNoUnit`) statt der Marken je Level.
- Übergangsbrücke `bridge_legacy`: ausgehend `c1m2_sequence`, `c1m3_sequence` (Pfad aus der Sequenztabelle des Skripts) und `c1m2_rzone`, `c1m3_rzone` (Create und Activate bzw. Unlock); eingehend `SequenceEnded`, die erste `DropshipLanded`, `RetrievalCalled`, `RetrievalBoatLanded` (C1M7), `UnitRetrieved` (C1M3) als die alten Marken von C1M2 bis C1M7. Teile entfallen, sobald ein Skript umgestellt ist (Skript-Pakete nennen sie im Bericht).
- Lauf danach (`--mission C1M2 --seed 1`, 200 Bilder): Landung erreicht das Skript ("c1m2_landung_fertig: 1"), Sequenz DropShip endet über den Platzhalter, Sprechkopf C1M2_Dialogue_DropShip mit Gesicht, Zieltext Zeile 658; `sequences` und `retrieval` antworten.

### Umfang

| Teil des Kriteriums | Pakete | Beleg bei der Integration |
|---|---|---|
| Kampagneneinsatz gewonnen | `w8-sequenzen`, `w8-rueckholung`, `w8-hud` ("call retrieval"), `w8-c1m2` (Skript und Entwurf `tools/restta-scripts/c1m2-sieg.txt`), `w8-waffen` (Strukturen als Ziel) | C1M2 per Skript gewonnen: Logzeile, `objectives` mit Ausgang gewonnen, `shot` des Endbildschirms |
| Sieg führt weiter | `w8-nachbesprechung` | Nachbesprechung, `inplay.plt` mit C1M3 byte-gleich gelesen, Besprechung C1M3 im Bild |
| Kampagne darüber hinaus | `w8-c1m4`, `w8-c1m6`, `w8-training`, `w8-waffen` (Fang, Geschosstyp, C3M4) | Skripte C1M1B bis C1M7 im Test bis Sieg mit echten Ereignissen |

Später (Welle 9): Skripte C2M1 bis C3M7 und ENDGAME, Taktikkarten, Läufe auf dem XP-Testrechner, Linux und macOS.

### Entscheidungen 13.27 bis 13.31 (vom Orchestrator gesetzt, Bestätigung offen)

- 13.27: gemeinsame Ereignisse statt Marken je Level; Kennung der Sequenz wählt das Skript; `DropshipLanded` von Tabellenlandung und Landungsschiff, Skripte zählen nur die erste Landung; Nachrichten ohne eigene Art bleiben Marken mit Präfix.
- 13.28: Kamera der Sequenzen nur mit `kSequenceCamera`, Freigabe immer am Ende; in der Vorbereitung nicht verbunden.
- 13.29: `Unit::platoon_slot` bleibt der `.plt`-Platz (13.24).
- 13.30: Umfang der Welle (oben).
- 13.31: kein Video in Meilenstein 7, keine Frage nach dem Missionsfilm.

### Prüfung (Build-Rechner, 4.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release): 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA` 1203 ok, 0 Fehler, 173 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 1376 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 8). `tools/check_xp.py`: XP ok für alle Exes in `build/Release` (14 Engine-Ziele, dazu die alte `restta_movieshot.exe` aus der Zeit vor 13.26).
- Meilenstein 6 unverändert (Kopie von `tools/restta-scripts/c1m1a-sieg.txt` mit Bildnamen `welle8-vorbereitung-*.png`, `--mission C1M1A --seed 1`): Exit 0, "C1M1A: Worker bug killed ID=15" bei 163,0 s, "C1M1A: Mission completed" bei 186,1 s wie nach Welle 7.
- Trockenbau aller neun `RESTTA_ONLY`-Ausdrücke aus `work/welle8.json` (je eigener Ordner `build/probe-<paket>`, danach gelöscht), für `w8-sequenzen` und `w8-rueckholung` mit vorübergehenden Linkproben (Leser, Abspieler, Rückholung, Wegnetz, Welt, INI), danach gelöscht: 9 von 9 ohne Warnung, `restta_tests` ohne und mit Daten grün, XP ok. Zwei Ausdrücke dabei ergänzt: `w8-hud` braucht `mission/scripts/c1m1a_table.cpp` (Test der Leiste nutzt die Dialoge von C1M1A), `w8-waffen` die Welt (`World::raycast` für die Sichtlinie). Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Pakets (auch typische künftige Dateien unter `ui/ingame/`, `ui/frontend/`, `mission/sequence_*`, `world/sse_file_*`, `tests/game/test_weapons_*`), jeder trifft die eigenen.
- Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

## Welle 8 (4.12.)

Neun Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle neun fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Verbunden sind sie in `app/mission_systems.cpp`: Die Übergangsbrücke der Marken je Level (`bridge_legacy`) ist entfernt, weil C1M1B bis C1M7 nur noch die gemeinsamen Ereignisse sprechen (13.27); die Rückholzone liegt über `retrieval_nav_inside` im Wegnetz; die Formationen der Befehle sind erstmals verbunden. Im echten Lauf belegt: `--sweep` über alle 25 Einsätze, Meilenstein 4, 5 und 6 im selben Stand, Speichern und Laden, Sequenzen mit Landungsschiffen und Rückholboot in echter Zeit (C1M2 DropShip 33,3 s), Wanzenlöcher fallen unter dem Feuer des Strike-Teams. Nicht belegt: ein Kampagnensieg per `--script`. Der Abnahmelauf `tools/restta-scripts/c1m2-sieg.txt` zerstört vier der fünf Löcher und verliert am letzten den Leutnant an Krieger im Nahkampf; Rückholzone, Ruf, Nachbesprechung nach einem Sieg, `inplay.plt` mit C1M3 und Besprechung C1M3 liefen darum im echten Lauf nicht (nur in den Tests der Pakete). **Meilenstein 7 ist damit nicht erreicht, bestätigt bleibt Meilenstein 6.**

| Paket | Ergebnis |
|---|---|
| `w8-sequenzen` | Leser der `.sse` (`scripted_sequence_load_51ad50`, Zeitbasis 4800 je s, Lagen mal 0.01f, kubische Bézier), Abspieler der Klasse 0x1f mit Klassentabelle (SSDropShip, SSDropShipM, SSRetrievalBoat, SSDS10Ship, SSCargoShip, Explosionen, Klassen der Skripte C1M2 bis C1M7), `SequenceEnded`, `SequenceMessage` 0x93a bis 0x93f, `DropshipLanded`, `DropshipDone`, `RetrievalBoatLanded`, Debug `sequences`; alle 135 `.sse` ohne Fehler gelesen |
| `w8-rueckholung` | Zonentabelle 0x5b8620 mit Zuständen 0 bis 5 wie `table_entry_set_state_4f3020`, Leutnant in 40 m (Raum), Zähler +8 der Terraner in der Region der Zone, Ruf frei bei Ready, Einsteigen beim Betreten, Wegnetz-Helfer `retrieval_zone_node`, `retrieval_nav_inside`, Debug `retrieval` |
| `w8-hud` | Sonderbefehle auf command_14 bis 17 ("call retrieval" schickt `RetrievalCalled`, Truck und Ext COM als `SpecialCommand`), `HudState` je Druck, Munitionsbalken, Markierung der aktiven Waffe, Leer-Symbol (`slot_entry_draw_4ac7a0`), Debug `hud` erweitert |
| `w8-waffen` | Fanggewehr (Klassen 0xd8, 0xd9) und Fangschiff (0xba), `BugCaptured`, `CaptureCollected`; Geschosstyp an den Klappzielen; Granate im Bogen (0x453ec0, Ursache der Toten in C3M4); Plasma-Bug ohne Schaden; Zielwahl nach Waffe (`cmd_allowed_for_type_429d40`) |
| `w8-c1m2` | C1M2 und C1M3 auf die Ereignisse umgestellt, Sieg im Test; Entwurf `c1m2-sieg.txt` |
| `w8-c1m4` | C1M4 und C1M5 umgestellt, Sieg im Test (Transporter, Truck, Hopper fangen) |
| `w8-c1m6` | C1M6 und C1M7 umgestellt, Sonderbefehle an Einheiten über Flags und Befehle, Sieg im Test |
| `w8-training` | C1M1B, C1M1C, C1M1D umgestellt (Rückholung und Fang C1M1C, `HudState` C1M1D), Sieg im Test |
| `w8-nachbesprechung` | Zählung der Nachbesprechung mit Zeiten und Tönen, Medaillen, Beförderung, Aufrüstungsseite 0x51fdd0, `inplay.plt` mit dem nächsten Level, Ausrüstungsbildschirm, LaunchTeam nach `entry_limits_ok_529300` |

### Prüfung der Integration (Build-Rechner, 4.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release): 0 Warnungen, 0 Fehler. Erster Build nach dem Zusammenführen brach mit 17 Fehlern in `app/mission_systems.cpp` (Marken, die die Skript-Pakete entfernt hatten, siehe Behobene Brüche).
- `restta_tests` ohne `RESTTA_DATA`: 1270 ok, 0 Fehler, 199 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1469 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 15 Exes in `build/Release` (14 Engine-Ziele und die alte `restta_movieshot.exe` aus der Zeit vor 13.26): XP ok.
- Durchlauf (Kopie von `durchlauf.txt` mit Bildnamen `welle8-durchlauf-*`, `--sweep --seed 1`): Exit 0, 25 Zeilen "Durchlauf: NAME fertig, 300 Ticks", "Durchlauf: 25 von 25 Einsätzen gelaufen", 0 Fehlerzeilen. Strike-Team im Wegnetz wie in Welle 7 (Training 1 von 1, Kampagne 12 von 12, ENDGAME 0 von 12). C3M4 jetzt 5 Schaden und 1 Toter statt 27 und 12 (Granate im Bogen, `w8-waffen`); C1M2 41 Schaden, 3 Tote (die drei Soldaten der Sequenz am Rand der Karte, nicht das Strike-Team).
- Meilenstein 6 (Kopie von `c1m1a-sieg.txt` mit Bildnamen `welle8-m6-*`, `--mission C1M1A --seed 1`): Exit 0, "Tod: Einheit 15 (Typ 27) durch Typ 190 von Einheit 13" (Arbeiter-Bug durch die Smart Rifle) bei 162,8 s, "C1M1A: Mission completed" und SUCCESS bei 185,9 s, Endbildschirm Trainingsauswahl.
- Meilenstein 5 (Kopie von `c1m1a.txt`, Bilder `welle8-m5-*`, `--frames 6000`): Exit 0, Menüweg Training, TR_1, Besprechung, LaunchTeam bis zur Karte C1M1A; nach der Kamerafahrt Gieren 3,142 auf 1,942 per `drag`, 26624 bzw. 10240 Dreiecke in `stats`.
- Spielstände (Kopie von `kampagne.txt`, Bilder `welle8-kampagne-*`, `nomovies --seed 1`): Exit 0. Weiterspielen mit `inplay.plt` der Installation, Besprechung C1M2 mit Karte, Text und Strike Team 12/12, Speichern auf Platz 1 (`sg1.plt`, 4728 Byte neben `--settings`), Laden (`inplay.plt`, 4728 Byte), Start von C1M2 mit "Zug welle 7 aus platoons/inplay.plt (19 Soldaten)". Neu: LaunchTeam schreibt `inplay.plt` noch einmal (`w8-nachbesprechung`, Ausrüstung). `sg1.plt` und `inplay.plt` unterscheiden sich in 2 Bytes (Zeitstempel und Prüfsumme wie in Welle 7).
- Meilenstein 4 (`nomovies --frames 400 --click 389,445,150`): Exit 0, "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Musik 6 gestartet", "Effekt 55 abgespielt", "Musik 6: 223451 Frames geliefert". Im Einsatz (Lauf Meilenstein 6): "Ton des Einsatzes: Ladegruppe 0x04000000, 14 Effekte geladen". Angehört hat niemand.
- Kampagnensieg C1M2 (`tools/restta-scripts/c1m2-sieg.txt`, `nomovies --seed 1`, Weiterspielen mit `inplay.plt` der Installation): Exit 3. Ablauf im Lauf: Besprechung C1M2, Start, Sequenz DropShip mit vier Landungsschiffen über 33,4 s (`sequences`), Dialog, Zieltext "There are 6 Bugholes left to destroy!" (fünf Löcher in der Karte, Zählung des Skripts 5, siehe Offen), Löcher 1, 5 und 4 ohne Verluste zerstört, am Loch 3 fallen vier Soldaten an Krieger (Zieltext bis "There is 1 Bughole left to destroy!"), am Loch 2 tötet ein Krieger nacheinander drei Soldaten und den Leutnant ("Tod: Einheit 14 (Typ 122) durch Typ 148 von Einheit 78 (Typ 26)" bei 758,5 s), "Ausgang leutnant_tot", `waitfor log "Unit entering SS6"` läuft ab. Vorher rund zehn Läufe über den Live-Kanal (`--debug-dir`) zur Suche der Brüche, Todesursachen jeweils aus der neuen Logzeile "Tod: ...".
- Spielordner `D:/Games/stta/restta` nach allen Läufen ohne neue Dateien (`restta.exe` ersetzt, `restta.log` je Lauf neu), `platoons/inplay.plt` und `training.plt` unverändert (sha256 vorher und nachher gleich). Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle8-c1m2-start.png` | C1M2 bei Dämmerung kurz nach dem Start: zwölf Soldaten in Keilform auf dunklem Boden vor einem Hang, Leiste mit zwölf Gesichtern | Landungsschiffe der Sequenz nicht im Ausschnitt (sie fliegen über und hinter der Kamera ein; der Kamera-Einhänger der Sequenz ist nicht verbunden) |
| `welle8-c1m2-dropship-dialog.png` | Ende der Sequenz DropShip: Zieltext "There are 6 Bugholes left to destroy!" oben links, Rahmen des Sprechkopfs oben rechts, Team unverändert | Gesicht im Sprechkopf nicht zu sehen; Zahl 6 bei fünf Löchern |
| `welle8-c1m2-loch1.png`, `-loch5.png`, `-loch4.png`, `-loch3.png` | nach jedem zerstörten Loch: Strike-Team in Extended Line mit grünen Auswahlringen, Leuchtspuren der Smart Rifles, Krater mit Arbeiter-Bugs am Rand, Zieltext zählt herunter ("There are 2 Bugholes left", "There is 1 Bughole left"), links das Feld der gewählten Einheit mit Lebensring | `-loch3.png`: zwei Krieger mitten in der Linie, Leiste nur noch mit acht Gesichtern |
| `welle8-durchlauf-c1m1c.png`, `-c1m3.png`, `-c2m1.png`, `-c3m4.png`, `-endgame.png` | Bilder während des Durchlaufs; C3M4: zwölf Soldaten stehend in der Formation (Welle 7: elf gefallen) | |
| `welle8-m6-*.png` | Meilenstein 6 wie in Welle 7, Endbildschirm Trainingsauswahl mit vier Übungen | |
| `welle8-m5-*.png` | Menüweg bis C1M1A; nach der Drehung: Johnny auf dem Grasstreifen zwischen Straße und rotem Boden, Zieltext "Follow Major Reid's orders", Leiste mit einem Gesicht | |
| `welle8-kampagne-*.png` | Übersicht, Besprechung C1M2 (Text links, Karte "Mission Sector" mit Symbolen, Strike Team 12/12, Required Items), Speichern und Laden auf Platz 1, C1M2 nach dem Start | |

Logs der Läufe: `welle8-c1m2-restta.log`, `welle8-durchlauf-restta.log`, `welle8-m6-restta.log`, `welle8-m5-restta.log`, `welle8-kampagne-restta.log`, `welle8-m4-restta.log` im selben Ordner.

### Behobene Brüche

- Build: Die Skript-Pakete entfernten die Marken je Level (`kSignalC1m2Sequence`, `kSignalSequenceEnd`, `kSignalCallRetrieval` ...), `bridge_legacy` in `app/mission_systems.cpp` nutzte sie noch (17 Fehler). Die Brücke ist ganz entfallen: Alle Skripte von C1M1B bis C1M7 lesen und schreiben die gemeinsamen Ereignisse; eine zweite Wirkung der alten Marken gibt es nicht mehr (Tests der Pakete mit `old_signals() == 0`). Dabei entfiel auch die geratene Abbildung `RetrievalCalled` auf 0x935 für C1M6 (Befund `w8-c1m6`: 0x935 hat keinen Absender).
- Rückholzone ohne Wegnetz: `Retrieval::Hooks::inside` war leer, die Zone galt als Kreis von 10 m. Jetzt `retrieval_nav_inside(*nav_)` (Region des Knotens und angrenzende "RWall"); `nav_` lebt länger als `retrieval_`.
- Formationen nie verbunden (seit Welle 6): `MovementSystem::set_formation_names` rief niemand auf, jeder Formationsindex aus HUD und Tasten F1 bis F8 galt als "keine Formation". Befehle übernahmen nur die Abstände zum Schwerpunkt; fiel ein Platz auf den Befehlspunkt (Bewegungstest), standen danach alle Soldaten auf einem Punkt und blieben dort, versperrten sich gegenseitig die Sicht und schossen nicht (Lauf C1M2: Strike-Team am Loch 1 gestapelt und getötet). Jetzt die Namen der Vorlagen aus `ui::ingame::formation_templates()`; im Lauf wählt `key F3` Extended Line, die Befehle tragen "Formation 2".
- Kampfregeln im Lauf C1M2 (Entscheidung 13.40, Bestätigung offen; Tests in `tests/game/test_weapons_combat.cpp` nur für Einheiten auf dem Ziel und für Strukturen als Ziel, ohne Test bleiben Rand des Ziels, unerreichbares Ziel und Halbieren der Formationsplätze): Arbeiter auf dem Wanzenloch und Krieger auf dem angegriffenen Soldaten versperrten jede Sichtlinie; ein verdecktes oder unerreichbares Ziel haftete, während ein Krieger im Team angriff; der Rand eines Lochs (Radius 5 m) verdeckte das Loch von jedem Platz aus; Plätze der Formation fielen bei engem Wegnetz ganz auf den Befehlspunkt. Nach den Änderungen fielen die Löcher 1, 5 und 4 im Abnahmelauf ohne Verluste und Loch 3 mit vier; alle Todesursachen dort sind Krallen der Krieger im Nahkampf (siehe Offen).
- Logzeile "Tod: Einheit N (Typ T) durch Typ Q von Einheit S (Typ U), Abstand D" je Tod (`ProjectileSystem::apply_damage`), damit Läufe die Ursache zeigen (Granate des Leutnants traf in einem Live-Lauf zwei eigene Soldaten, sonst Krallen der Krieger, Typ 148).
- Kommentare nach den Wünschen der Pakete: `game/events.h` (`UnitDamaged` a/b, `RetrievalState` value, `CaptureCollected` b, `HudState` je Druck, Rückholboot 0x518d70 statt 0x5048a0), `world/sse_file.h` (mal 0.01f), `mission/sequence_player.h` (Dauer des Ticks ohne Zeitfaktor).

### Ergänzungen der Integration (additiv)

- `tools/restta-scripts/c1m2-sieg.txt` aus dem Entwurf von `w8-c1m2` neu erzeugt (Weg über Knoten des Wegnetzes, Kameradrehung je Schritt, Formation, Zieltext je Loch, Rückholzone am Nachbarknoten MDoor mit Formation Circle, Ruf über command_14, Nachbesprechung, Übersicht und Besprechung C1M3), Stand im Kopf.
- Entscheidungen 13.32 bis 13.40 in architektur.md (Festlegungen der Pakete und der Integration).

### Offen nach Welle 8

- Kampagnensieg im Lauf: Am letzten Loch von C1M2 töten Krieger (35 Gesundheit) im Nahkampf Soldat um Soldat, je etwa 4 s, ohne dass das Team sie rechtzeitig tötet. Ursachen im Lauf nicht bis zum Ende getrennt: kein Trennen der Einheiten (Bugs stehen auf ihrem Opfer), keine Vergeltung auf Schaden (`fn_4a5280`/0x219 nicht gelesen), Granaten des Leutnants mit Radius 15 m auch gegen Bugs im eigenen Team, Mindestabstand der Gewehre (1,25 bzw. 1,5 m) für das Opfer selbst. Ohne Sieg liefen Rückholzone am Knoten (Ready, `command_14`), ret-in, Nachbesprechung nach einem Sieg, `inplay.plt` mit C1M3 und Besprechung C1M3 im echten Lauf nie; belegt nur in den Tests von `w8-rueckholung`, `w8-hud`, `w8-c1m2` und `w8-nachbesprechung`.
- ENDGAME im Durchlauf: "Schaden 592" bei 0 Toten (Welle 7: 0). Im Bild schießt das Strike-Team auf ein großes Objekt am Bildrand oben rechts; vermutet ist die Randtoleranz aus 13.40 (b), die Ziele mit großem Radius jetzt sichtbar macht. Nicht untersucht.
- Zieltext C1M2: "There are 6 Bugholes left" nach dem DropShip, obwohl die Karte fünf Löcher hat und das Skript 5 zählt (`missions/c1m2` hat sechs Wanzenloch-Dateien); nach dem ersten Loch stimmt die Zahl (4). Ursache nicht untersucht.
- Kamera-Einhänger der Sequenzen (13.28) nicht verbunden: kein Lauf belegt die Freigabe; Landungsschiffe und Rückholboot fliegen außerhalb des Bildes.
- Sequenzklassen ohne Umsetzung (C2M3Terran, FlareEffect2, ssc1m4TRUCKDROPIN), Anlegen von Türen und Owen in C1M6 (ohne 0x93d bleibt C1M6 in Zustand 0xe), `c1m4_sse_attach`/`detach` (Transporter fahren nicht sichtbar), Truck-Knopf als Quelle der Sonderbefehle in C1M4, Stimme 0x3a/0x3b beim Ruf, Sperren der Kanten im Wegnetz bei Lock/Unlock, UnitAwake für C1M3, Marken ohne eigene Art (`c1m6_*`, `c1m7_*`, `c1m1c_zone_icon`).
- Picker trifft Strukturen nicht als Befehlsziel (Verbindung 4 der Vorbereitung); die Löcher fallen ohne Befehl.
- Wünsche der Pakete an gemeinsame Header: `WeaponState` mit Höchstvorrat und aktivem Platz, `MissionResult::result_line` und Werte je Soldat (Neustarts, Löcher, Fänge, Erfahrung), `FrontEnd::launch_unchecked`, eigene Art für das Binden an eine Komponente einer laufenden Sequenz, Quelle "gezeigt, aber gesperrt" der Sonderbefehle.
- Befunde der Pakete für architektur.md 16 (Zeitbasis der Sequenzen, Tabelle 0x5b8620, +8 zählt Terraner, Klassen 0xd8/0xd9/0xac/0xad/0xb0/0xba, Rückholboot 0x518d70, 0x935 ohne Absender, Ergebnistext nur im Endbildschirm 0x530d80) stehen in den Berichten (`work/welle8.json` des Haupt-Checkouts) und sind noch nicht eingetragen.
- Offene Fragen: Entscheidungen 13.27 bis 13.40.

## Vorschlag Welle 9: Meilenstein 7 "Kampagne spielbar" schließen

Ziel: der Kampagnensieg im echten Lauf per `--script` ohne Cheats (zuerst C1M2), danach Nachbesprechung, `inplay.plt` mit C1M3 und Besprechung C1M3 im Bild; alle übrigen Teile des Kriteriums sind belegt. Der Engpass ist der Kampf aus der Nähe, nicht Sequenzen, Rückholung oder HUD.

Architektur-Schritt vor Welle 9 (kein Paket):

- Header einfrieren: Trennen der Einheiten (Abstoßung in `mission/move`, wie das Original Einheiten auseinanderschiebt; am Original belegen), Schadensmeldung an das Opfer (Nachricht 0x219, Vergeltung) als Ereignis oder Feld in `game/units/unit.h`, `WeaponState` mit Höchstvorrat und aktivem Platz.
- Testrahmen "Gefecht mit echten Systemen": Bewegung, Bug-KI, Waffen und Geschosse eines Einsatzes ohne Fenster über eine feste Zahl Ticks (wie `--sweep`), mit Saat, damit ein Gefecht am Loch C1M2 als Test läuft und nicht nur im Lauf.
- Entscheidungen 13.27 bis 13.40 klären; Befunde der Welle 8 in architektur.md 16.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w9-trennen` | Einheiten schieben sich auseinander (Original lesen: Lauf- und Kollisionsteil von UNIMAN), Bugs halten im Nahkampf Abstand, Formation ohne Stapel | `mission/move.*`, Tests | zwölf Soldaten und drei Krieger auf engem Raum: kein Paar näher als die Summe der Radien nach 1 s |
| `w9-gefecht` | Vergeltung auf Schaden (0x219), Zielwahl der Soldaten gegen Bugs im Nahkampf, Explosive nicht auf Ziele neben eigenen Leuten (am Original belegen), Rücknahme der Notlösungen aus 13.40, wo das Original es anders macht | `game/weapons*`, `game/projectiles*`, Tests | Gefechtstest am Loch 2 von C1M2 mit echten Systemen: Leutnant lebt, Loch fällt |
| `w9-gefecht-test` | Test-Einhänger aus dem Architektur-Schritt: Einsatz ohne Fenster mit allen Systemen von `MissionSystems` über N Ticks, Befehle aus einer Liste | `app/mission_systems*` (nur Test-Einhänger), `tests/app/test_mission_fight.cpp` | C1M2 vom Start bis "Unit entering SS6" im Test |
| `w9-skripte-c2` | Missionsskripte C2M1 bis C2M7 (Klassen 15 bis 21) mit den gemeinsamen Ereignissen | `mission/scripts/c2m*`, Tests | jedes Skript bis Sieg im Test |
| `w9-skripte-c3` | Missionsskripte C3M1 bis C3M7 und ENDGAME (Klassen 22 bis 29) | `mission/scripts/c3m*`, `endgame*`, Tests | wie oben |
| `w9-sequenzen-rest` | Kamera der Sequenzen mit belegter Freigabe (13.28), C2M3Terran, Türen und Owen in C1M6, Binden an Komponenten (`c1m4_sse_attach`) | `mission/sequence_*`, Tests | C1M6 im Test über Zustand 0xe hinaus, Kamerafahrt der Sequenz mit Freigabe im Lauf |

Unabhängig baubar: jedes Paket hängt nur an den Headern des Architektur-Schritts und an Welle 2 bis 8. Die Integration von Welle 9 spielt `c1m2-sieg.txt` bis zum Sieg (Logmarke SUCCESS, `objectives` mit Ausgang gewonnen, `shot` des Endbildschirms), dann Nachbesprechung, `inplay.plt` mit C1M3 (byte-gleich gelesen) und Besprechung C1M3, wiederholt Durchlauf und Meilenstein 4 bis 6 und prüft auf dem XP-Testrechner, sobald es wieder läuft.

## Vorbereitung Welle 9 (6.12.)

Architektur-Schritt vor 17 parallelen Paketen. Ziel der Schleife (06.12.): Kampagne C1 von vorn durchspielbar. Abnahme in zwei Stufen:

- Meilenstein 7 (unverändert): alle 25 Einsätze laden und laufen je mindestens 300 Ticks (`--sweep`), Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite, `.plt` byte-gleich, Besprechungen mit Karte, Text und Zugplätzen, und im echten Lauf ist mindestens ein Kampagneneinsatz (nicht Training) per `--script` ohne Cheats gewonnen (Logmarke und `shot`). Offen ist nur dieser Sieg.
- Stufe 8 "C1 durchspielbar" (nicht Meilenstein 8 der Tabelle oben): vom Hauptmenü eine neue Kampagne, C1M2 bis C1M7 in Spielreihenfolge per `--script` ohne Cheats gewonnen, je Einsatz Logmarke, Bild und Übergang in die nächste Besprechung, zwischendurch ein Spielstand gespeichert und geladen, nichts sichtbar Kaputtes (fehlende Einheiten, Schiffe, Texte, HUD); jede Auffälligkeit wird genannt.

Dazu kommen der Speed-Modus (06.12., Abschnitt unten) und die Angleichung ans Playbook (Karte 3335: Anzeige, Hintergrundmodus, gemeinsamer Code und Prüfwerkzeuge, Fortschritt und Galerie, `docs/architecture.md`, Launcher, Prüfung der Entscheidungen 13.9 bis 13.40). Aufträge mit vollständigem Text: `work/welle9.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14, Entscheidungen 13.41 bis 13.50 (entschieden, Delegation 06.12.2026), Befunde aus Welle 8 in 16.

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `app/command_line.h` | Schalter `--mode`, `--res`, `--integer`, `--borders`, `--mousecapture`, `--speed`, `--headless`, `--shot-tick`, `--dev`, `--record`, `--replay`, `--platoon`; `switch_table()` (alle Schalter für den Launcher) | fertig (gelesen, Test `tests/app/test_switches.cpp`) |
| `config/setting_keys.h` | alle Schlüssel von `restta.ini` mit Art, Vorgabe, Reiter, Beschriftung | fertig (Test `tests/config/test_setting_keys.cpp`) |
| `config/settings.h` | `ScreenMode`, `BorderStyle`, neue Felder von `DisplaySettings` | Felder fertig, Lesen und Schreiben `w9-anzeige` |
| `app/loop.h` | `LoopConfig::speed`, `headless`, `draw_wanted`, `after_tick`, `MainLoop::set_speed` | `w9-zeitraffer` (Platzhalter: Echtzeit) |
| `app/debug_console.h` | `after_tick`, `wants_draw` | `w9-zeitraffer` (Platzhalter) |
| `app/display_control.h` | Fenstermodus, Alt+Enter, Mausfang, reine Entscheidungen | `w9-anzeige` (Platzhalter ohne Wirkung) |
| `app/replay.h` | Aufzeichnung und Wiederholung der Eingabe | `w9-schnappschuss` (Platzhalter) |
| `app/background.h` | `RESTTA_BACKGROUND` über `re::background_mode` | fertig; Wirkung `w9-anzeige` |
| `mission/autopilot.h` | Spielerbefehle aus Skripten, Entwicklerbefehle mit `--dev` | `w9-autopilot` (Platzhalter) |
| `mission/sim_hash.h` | Prüfsumme des Zustands, Debug `simhash` | `w9-zeitraffer` (Platzhalter liefert 0; Befehl in `app/mission_systems.cpp` fertig) |
| `mission/script_registry.h`, `mission/scripts/scripts.h` | Klassen 15 bis 28 mit Handleradressen, Fabriken `make_c2m1` bis `make_c3m7` | `w9-skripte-c2`, `w9-skripte-c3` (Platzhalter liefern nullptr) |
| `game/units/unit.h` | `last_attacker`, `last_hit_tick`, `active_weapon`, `WeaponState::max_ammo` | `w9-gefecht` (setzen), HUD liest |
| `input/input_frame.h` | `InputFrameData`, `data()`, `from_data()` | fertig |
| `platform/platform.h` | `WindowConfig::visible` (fertig), `WindowMode`, `set_window_mode`, `window_mode`, `set_mouse_clip`, `EventType::DisplayToggle`, `set_env` (fertig) | `w9-anzeige` |

Schon verbunden in `app/engine.cpp`: `RESTTA_BACKGROUND` beim Start, kopflos ohne sichtbares Fenster und ohne Ton, nie Vollbild im Hintergrundmodus, `LoopConfig` aus den Speed-Schaltern (im Speed-Modus ohne vsync), Bild nach Tick (`--shot-tick` schreibt `restta_shot_t<TICK>.png` neben die Exe), `DisplayControl` je Ereignis und Bild, `ReplayControl` im Startschritt CommandLine und in Phase Input, fester Trupp `--platoon` beim Laden des Zugs, Autopilot in `MissionSystems` (Entwicklerbefehle nur mit `--dev`, Logzeile "Entwicklerbefehle an (--dev): kein Abnahmelauf"). `common/` (Playbook-Stand `3202c70`) liegt im Repo, `tools/sync-common.ps1 -Check` passt, `restta_core` hat `common/include` im Suchpfad. Der Launcher bekommt ein CMake-Ziel `restta-launcher` aus `engine/launcher/*.cpp` und `*.rc` (nur Windows), sobald Dateien da sind.

### Probelauf (vor dem Einfrieren)

`restta --data D:/Games/stta/restta --headless --nosound --mission C1M2 --seed 1 --ticks 200 --shot-tick 150 --settings <Temp>/restta.ini`: Exit 0, kein sichtbares Fenster, `restta_shot_t150.png` (2560x1440, logische Fläche aus den Registry-Werten der ersten `restta.ini`) mit dem Strike-Team in Keilform und der Leiste mit zwölf Gesichtern (`~/.claude/screenshots/re-stta/3251/welle9-vorbereitung-c1m2-kopflos-tick150.png`, Log daneben). Auffällig: Die Leiste des HUD ist bei 2560x1440 in Originalgröße winzig unten rechts (die Oberfläche skaliert im Einsatz nicht mit, Handbuch 4: Oberfläche virtuell, an den Rand verankert; offen für eine spätere Welle). Der Leser der Wanzenlöcher meldet für C1M2 die Vorlage `bh_sample.txt` mit unbekannten Schlüsseln (Befund in architektur.md 16, `w9-c1m2`).

### Prüfung (Build-Rechner, 6.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release, alle Ziele): 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA` 1276 ok, 0 Fehler, 199 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 1475 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 9, Startschalter, Schlüsseltabelle). `tools/check_xp.py`: XP ok für alle 17 Engine-Exes und `stta.exe` (nicht XP-tauglich wie bisher nur die Prüfprogramme des Nachbaus `re_tests.exe` und `d3d_configure_probe.exe`). `tools/check-names.ps1`: 692 Typen eindeutig. `tools/sync-common.ps1 -Check`: passt.
- `restta --frames 60 --background --nosound`: Exit 0, keine Fehlerzeile. Kopfloser Lauf siehe Probelauf.
- Trockenbau aller 16 `RESTTA_ONLY`-Ausdrücke aus `work/welle9.json` (je `build/probe-<paket>`, danach gelöscht): 16 von 16 ohne Warnung, `restta_tests` ohne und mit Daten grün. Dabei ergänzt: `w9-c1m2` baut `ai/bug_ai.cpp` mit (`mission/bugholes` linkt die Bug-KI; Datei gehört `w9-gefecht`, ausdrückliche Ausnahme wie `config/settings.cpp` für `w9-launcher`). Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft außer diesen beiden Ausnahmen eine Datei eines anderen Pakets (auch typische künftige Dateien), jeder trifft eigene Dateien.

## Speed-Modus (Vorbereitung Welle 9, Entscheidungen 13.41 bis 13.43 und 13.46)

Wunsch (06.12.): "Baut einen Speed-Modus zum Iterieren: entweder rennt das Game um ein Vielfaches schneller, oder man kann teleportieren oder Automatismen laufen lassen. Irgendwas, um krank schnell Code zu bauen und zu validieren, Rendering, Logik, Missionen." Alles nur über Entwicklerschalter; ohne sie bleibt jeder Start wie bisher (Handbuch 29).

| Teil | Schalter bzw. Befehl | Stand nach der Vorbereitung |
|---|---|---|
| Zeitraffer | `--speed N` (N Ticks je 1/30 s, 0 so schnell wie möglich), Skript je Tick, Logzeile "x s Spielzeit in y s" | Schalter gelesen, Schleife `w9-zeitraffer` |
| kopflos | `--headless` (unsichtbares Fenster, kein Ton, Hintergrundmodus, Vorgabe `--speed 0`) | Fenster unsichtbar und ohne Ton fertig, Zeichnen nur auf Wunsch `w9-zeitraffer` |
| Bild an Tick | `--shot-tick T[,T...]` | fertig (`restta_shot_t<T>.png`) |
| Direktstart | `--mission NAME` (seit Welle 6), `--seed N`, neu `--platoon DATEI` (fester Trupp statt `inplay.plt`) | fertig |
| Schnappschuss | `--record DATEI`, Debug `snapshot save PFAD`, Laden mit `--replay DATEI` (Wiederholung im Zeitraffer bis zum letzten Tick) | `w9-schnappschuss` |
| Determinismus | Debug `simhash` (Prüfsumme, Tick); Test: Echtzeit mit `--record` gegen kopflose Wiederholung | Befehl fertig, Prüfsumme `w9-zeitraffer` |
| Autopilot | `select`, `order move\|attack\|follow\|stop\|behaviour\|formation`, `team`, `nearest`, `waitcmd`; Ablaufsteuerung `repeat`, `while`, `if` (`core/debug_script.h`, eingehängt von der Integration) | `w9-autopilot` |
| Debug-Befehle mit Wirkung | `teleport`, `god` nur mit `--dev`, nie in Abnahmeläufen, Ergebnis trägt "(dev)" | `w9-autopilot` |

Abnahmeläufe dürfen im Zeitraffer und mit dem Autopiloten laufen (Befehle eines Spielers, 13.46), nie mit `--dev`.

## Welle 9 (7.12.)

17 Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), integriert von einem Agenten. Die Integration hat die Verbindungen 1 bis 4 aus architektur.md 14 hergestellt, die Abnahme 5 gefahren und vor allem das Gefecht so weit gebracht, dass die Kampagne C1 bis C1M6 im echten Lauf gewonnen wird. **Meilenstein 7 ist erreicht** (C1M2 per `--script` ohne Cheats gewonnen, Logmarke und `shot`, Nachbesprechung, `inplay.plt` mit C1M3, Besprechung C1M3; Durchlauf aller 25 Einsätze; Spielstände; Besprechungen). **Stufe 8 "C1 durchspielbar" ist bis C1M6 belegt, C1M7 ist offen**: vom Hauptmenü eine neue Kampagne, C1M2, C1M3, C1M4, C1M5 und C1M6 nacheinander gewonnen, Speichern auf Platz 1 nach C1M3 und Laden, Besprechung C1M7 und Start von C1M7; in C1M7 bleibt das Team bei den Spuckern vor Sigma 5 hängen (Abschnitt Offen).

| Paket | Ergebnis |
|---|---|
| `w9-trennen` | Trennen der Einheiten wie `repel_accumulate_49cb30` mit Veto 0x2f, Anlehnen an besetzte Ziele, Rückweg nach Verdrängung, Formationsplätze auf Ringen (13.59) |
| `w9-gefecht` | Schadensmeldung 0x219 an Soldaten (keine Vergeltung, wie das Original), Zielhaltezeit 0,4 s, Sonderwaffen nur auf Befehl, Waffenwechsel bei leerer Waffe, Anhalten zum Kämpfen (`halted`), Raketenwerfer mit Mindestabstand, Bug-KI mit Alarm und Gruppenereignis 0x12, Klauentakt des Kriegers (13.55) |
| `w9-c1m2` | C1M2 mit Autopilot gewinnbar, Wecken der Verwundeten in C1M3, Marke `kSignalBugholeMode` (0x353), Zonenalarm 40 s (13.57) |
| `w9-c1m4` | Transporter von C1M4 aus `c1m4_init.sse`, sichtbar abgestellt; Darsteller von C1M5 verborgen und per Marke gebunden (13.60) |
| `w9-c1m6` | Knotenauslöser in C1M6/C1M7 nur von Soldaten, Türen und Owen bis zum Sieg, Kostenklasse der Grube (13.61) |
| `w9-sequenzen` | Klassentabelle mit 61 Einträgen (alle 135 `.sse`), Binden über Marken, Türen und Owen in C1M6, Kamerafolge im Test (13.51) |
| `w9-skripte-c2`, `w9-skripte-c3` | Skripte C2M1 bis C3M7 (Klassen 15 bis 28), Sieg und Niederlage im Test; ENDGAME ist Klasse 0x1d über `tables_register_all_51aa30` (13.62, 13.63) |
| `w9-kampagne` | Platoon Setup, AutoSelect 0x33, Ziehen zwischen Reserve und Strike Team, Speichern und Laden mit Platznummern, Sperre 13.36 aufgehoben (13.52) |
| `w9-zeitraffer` | Zeitraffer und kopfloser Lauf in der Schleife, Skript je Tick, `simhash`, Determinismus über `tools/simtests.ps1` (13.56) |
| `w9-schnappschuss` | Aufzeichnung und Wiederholung der Eingabe, `snapshot save` (13.64) |
| `w9-autopilot` | `select`, `order`, `team`, `nearest`, `waitcmd`, Ablaufsteuerung `repeat`/`while`/`if` (`core/debug_script.h`) (13.65) |
| `w9-anzeige` | Fenster, randlos, Vollbild, Alt+Enter, Mausfang, ganzzahlige Skalierung mit unscharfen Rändern, Pflichttests unsichtbar (13.53) |
| `w9-werkzeuge` | `tools/check.ps1` (Format, Lint, ASan, Lecks), `/WX` für die Engine, Speichergrenze der Tests (13.58) |
| `w9-fortschritt` | `tools/engine_progress.py`, Kurve, Galerie `tools/shots.ps1`, Hook und CI (13.66) |
| `w9-launcher` | `restta-launcher.exe` mit Reitern aus `setting_keys()` und `switch_table()` (13.54) |
| `w9-doku` | `docs/architecture.md` (englisch), Entscheidungen 13.9 bis 13.40 geprüft |

### Prüfung der Integration (Build-Rechner, 7.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release, alle Ziele, `/WX`): 0 Warnungen, 0 Fehler, schon vor den Änderungen der Integration (die Pakete passten ohne Bruch zusammen) und nach jeder Änderung.
- `restta_tests` ohne `RESTTA_DATA`: 1473 ok, 0 Fehler, 238 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1711 ok, 0 Fehler, 0 übersprungen (neu von der Integration: `tests/mission/test_move_attack.cpp`, `tests/game/test_weapons_dump.cpp`).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 16 Engine-Exes in `build/Release` (darunter `restta.exe`, `restta_tests.exe`, `restta-launcher.exe`): XP ok. `tools/check-names.ps1`: 780 Typen eindeutig.
- Meilenstein 7 (`restta.exe` im Spielordner, `tools/restta-scripts/c1m2-sieg.txt`, `--headless --background --nosound --mission C1M2 --seed 1`, Bilder `welle9-int2-m7-*` bzw. `welle9-int-m7-*`): Exit 0 in 4 s echter Zeit. Log: "objectives have been met! SUCCESS!! Hooray!!! :)", "Missionssteuerung: Ausgang gewonnen (Mission completed)", "Ergebnis des Einsatzes: C1M2 gewonnen, 12 Soldaten (3 tot), 35 Feinde tot, 597.3 s", "Spielstand platoons/inplay.plt geschrieben ... 4149 Byte", Nachbesprechung, Übersicht, Besprechung C1M3.
- Stufe 8 (`tools/restta-scripts/kampagne-c1-sieg.txt`, erzeugt von `tools/compose_kampagne.py`, `--headless --background --nosound --seed 5`, Bilder `welle9-int3-s8-*`, Log `welle9-int3-s8-restta.log`): neue Kampagne (Leutnant "rico", Zug "Apache"), Platoon Setup, Ziehen eines Reservisten, AutoSelect, Ausrüstung; "Einsatz beendet: C1M2, gewonnen", C1M3 gewonnen, Speichern auf Platz 1 ("Spielstand platoons/sg1.plt geschrieben ... 3829 Byte"), zurück ins Hauptmenü, Laden von Platz 1, C1M4 gewonnen ("Zug c1m4 aus platoons/inplay.plt"), C1M5 gewonnen, C1M6 gewonnen, Besprechung und Start von C1M7; Ende mit Exit 3 in C1M7 ('waitfor log "Haul the brain away"'). Mit den Saaten 1 bis 13 gewinnen 5 und 6 bis C1M6, 1, 4, 9, 11 und 13 kommen bis C1M4 bzw. C1M5 (Zufall des Gefechts).
- Direktstart je Einsatz mit Saat 1 (`cXmY-sieg.txt`): C1M2, C1M3, C1M4, C1M6 gewonnen (Exit 0); C1M5 verliert mit dem Zug der Installation den Leutnant an die Hopper (mit dem Kampagnenzug gewonnen); C1M7 wie oben.
- Durchlauf (Kopie von `durchlauf.txt`, `--sweep --seed 1 --headless`, Log `welle9-int-sweep-restta.log`): Exit 0, "Durchlauf: 25 von 25 Einsätzen gelaufen", je Einsatz "Fehler 0", Strike-Team im Wegnetz (ENDGAME 0 von 12 wie bisher, "Schaden 649" an der Startlage).
- Meilenstein 6 (Kopie von `c1m1a-sieg.txt`, `--background --speed 8 --mission C1M1A --seed 1`, Log `welle9-int-m6c-restta.log`): Exit 0, "ausgang: gewonnen (Mission completed)". Meilenstein 5 (Kopie von `c1m1a.txt`, `nomovies --background --speed 4 --frames 6000`): Exit 0, "Einsatz geladen: C1M1A".
- Galerie neu aufgenommen (`pwsh -File tools/shots.ps1`, 6 Bilder), `tools/engine_progress.py --record`: 142 von 183 Funktionen.
- Alle Läufe im Hintergrund (`--background` bzw. `--headless`, `--nosound`), Original-Spiel nicht gestartet.

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle9-int-m7-c1m2-ap-sieg.png` | C1M2 nach dem letzten Loch: Zieltext "All bugholes have been destroyed!", Sprechkopf DeSilva oben rechts, neun Soldaten auf dunklem Boden, Leiste mit neun Gesichtern | Rückholboot nicht im Ausschnitt |
| `welle9-int-m7-c1m2-ap-nachbesprechung-ende.png` | Nachbesprechung C1M2 mit Text und Seite "Upgrades for Apache" (Punkte 11) | |
| `welle9-int-m7-c1m2-ap-besprechung-c1m3.png` | Besprechung C1M3: Text, Karte "Mission Sector" mit Symbolen, Strike Team 9/12, "No required items" | |
| `welle9-int3-s8-kampagne-02-neuer-zug.png` | Neuer Zug: Leutnant "rico", Abzeichen, Zugname "Apache" | Gesicht des Leutnants fehlt (leerer Rahmen) |
| `welle9-int3-s8-kampagne-10-c1m2-start.png` | Start C1M2: vier Landungsschiffe der Sequenz im Bild (Kamera der Sequenz), Leiste mit zwölf Gesichtern | HUD links während der Sequenz ausgeblendet (gewollt) |
| `welle9-int3-s8-c1m3-plasma6.png` | C1M3: Strike-Team in Extended Line, Zieltext "Eliminate all Plasma Bugs (1 Left)" | Leiste zeigt zwölf Plätze, die geweckten Verwundeten fehlen dort |
| `welle9-int3-s8-c1m3-boot.png` | C1M3 "Call for Retrieval", acht Soldaten | Rückholboot nicht im Ausschnitt; Leiste mit vier Gesichtern bei acht Soldaten |
| `welle9-int3-s8-kampagne-19-laden.png` | Laden: Platz 1 "c1m4" | |
| `welle9-int3-s8-c1m4-sieg.png` | C1M4 Sieg: Rückholboot texturiert über der Steppe, Kinobalken, Zieltext "Go to Retrieval Zone" | |
| `welle9-int3-s8-kampagne-23-besprechung-c1m5.png` | Besprechung C1M5: Karte, Text, 12/12, Pflicht "1/1 Specimen Capture Weapon" | |
| `welle9-int-s8-c1m5-fangschiff.png` | C1M5 Fang: Leutnant mit Fanggewehr (Symbol im Waffenplatz), Zieltext "Capture Hopper Bug specimen" | Fangschiff nicht im Ausschnitt |
| `welle9-int-s8-c1m6-sieg.png` | C1M6 Sieg: Station mit Bunkern, Rückholboot, Kinobalken, Zieltext "Await Retrieval Boat" | **Rückholboot schwarz ohne Textur** (Licht der Sequenzobjekte in C1M6), Leiste leer (alle an Bord) |
| `welle9-int3-s8-kampagne-28-c1m6-nachbesprechung.png` | Nachbesprechung C1M6, Aufrüstungen mit 46 Punkten | |
| `welle9-int3-s8-kampagne-29-besprechung-c1m7.png` | Besprechung C1M7: Text, Karte, 12/12 | |
| `welle9-int-s8-c1m7-spucker.png` | C1M7 in der Höhle vor Sigma 5, Zieltext "Kill all bugs around Strike Team Sigma Five", sechs Gesichter | |
| `welle9-int-sweep-*.png`, `welle9-int-m6c-*.png`, `welle9-int-m5-*.png` | Durchlauf, Meilenstein 6 und 5 wie in Welle 8 | |

Logs der Läufe: `welle9-int2-m7-restta.log`, `welle9-int3-s8-restta.log`, `welle9-int-sweep-restta.log`, `welle9-int-m6c-restta.log`, `welle9-int-m5-restta.log` im selben Ordner.

### Behobene Brüche und Verbindungen

- Gefecht (Ursachen der Verluste im Lauf): (1) Ein Soldat, den `w9-gefecht` zum Kämpfen anhielt, fuhr in der Bewegung weiter (keine Verbindung) und drehte sich als "unterwegs" nicht zum Ziel, darum Ergebnis 0x20 (nicht gezielt) und Tod ohne Gegenwehr: jetzt `MovementSystem::set_hold_source` und Drehen bei `halted`. (2) Strukturen hielten einen Soldaten für immer an (Klappziel fällt und steht wieder auf; C1M1A): Strukturen halten nicht an (13.67 c). (3) Angriffsbefehle führten nicht in Reichweite: `set_attack_range_source` (13.67 d). (4) Die Gewehre waren nach dem ersten Plasma-Bug leer (Fehlschüsse verbrauchen wie im Original je Tick Munition): Munitionsdepot nach `unit_refill_in_range_46d0d0` (13.67 e). Ein einzelner Krieger tötete vorher fünf Soldaten nacheinander.
- C1M5: Fanggewehr im zweiten Waffenplatz ohne Wahl: `CommandKind::Weapon` (HUD weapon_1/2, `order weapon`) (13.67 f).
- C1M3: Sanitäter mit Tempo 0 und Gesundheit 1 (Spezialistenzeile): Grundtyp addiert (13.67 g). Einsteigen scheiterte an Soldaten, die an Kameraden lehnen und ihren Auftrag beenden: Skript wiederholt den Befehl.
- C1M7: Soldaten standen im Tunnel auf der Decke (Bodenhöhe aus allen Objekten): `World::ground_below` (13.67 h); Sigma 5 ohne Weg in die Grube: Steuerblock 0x20 setzt die Kostenklasse (13.67 j).
- Determinismus: Zug einer neuen Kampagne zog aus der Uhrzeit, Läufe über eine neue Kampagne waren nicht wiederholbar: `--seed` gilt auch dort (13.67 k). Treffertests rechneten auf dem gezeichneten Zwischenbild (kopflos ohne Bild): Pose des Ticks (13.67 a).
- Verbunden nach den Diffs der Pakete: Ablaufsteuerung im `debug::Runner` (w9-autopilot), Eingabesperre des Autopiloten, `waitcmd` im Front End, Kamera der Sequenzen (w9-sequenzen, `GameCamera::hold_script`), Truck-Knopf C1M4 (w9-c1m4), Anzeige in `app/engine.cpp` (w9-anzeige: Hintergrund ohne `restta.ini`, `--res`, Fensterbild, stummer Hintergrundton), `speed_state_text` in `state` (w9-zeitraffer), Fläche der Aufnahme bei `--replay` (w9-schnappschuss), Knotenauslöser nur für bewegliche Einheiten (w9-c1m6).
- Abnahmeskripte: `c1m2-sieg.txt` bis `c1m7-sieg.txt` auf Autopilot umgestellt (Klickteile von C1M6/C1M7 in gleichwertige `order move` umgesetzt), vor jedem Befehl `waitfor state "eingabe_frei: ja"`, "angekommen" als Schleife ohne Fehler bei Zeitüberschreitung; `tools/compose_kampagne.py` setzt sie in `kampagne-c1.txt` ein. `c1m1a-sieg.txt` wartet nach einem Befehl auf die Ankunft statt einer festen Zeit.

### Offen nach Welle 9

- Stufe 8: C1M7. Nach dem Tunnel (jetzt passierbar) und DeSilva müssen 20 Spucker um Sigma 5 fallen ("c1m7_spucker_nahe"); die Gewehre sind leer, der Weg zum Depot (1187, 746) gelang nicht. Danach ungeprüft: Bergen des Gehirns ("Haul the brain away") mit Kostenklasse 0x20, Rückholung, Sieg, Ende von Kapitel 1 und Besprechung C2M1 (verlangt einen Flammenwerfer).
- Gefecht hängt am Zufall: mit dem Kampagnenzug gewinnen nur einige Saaten bis C1M6; Hopper töten Soldaten mit zwei Hieben, Krieger halten lange durch. Gegen das Original vergleichen (Schaden mit Panzerung, Takt der Klauen außer Krieger, Niederwerfen).
- Sichtbar: Rückholboot in C1M6 schwarz; Gesicht des Leutnants im neuen Zug und alle Gesichter im Soldatenblatt fehlen; Reservisten heißen "Name" (13.10); geweckte Verwundete (C1M3), Owen (C1M6) und Peatree ohne Platz in der Leiste; Rückholboot und Fangschiff selten im Ausschnitt; Zug heißt nach dem Laden wie der Spielstand ("c1m4").
- Nicht umgesetzt: Hinderniskugeln des Wegnetzes (0x49ca20), Marken `c1m4_bugholes`, `c1m5_bugholes`, `c1m6_*`, `c1m7_*` außer 0x20, Wanzenlöcher nach Datei-id für C2/C3, Nova-Bombe (C3M1, C3M7), Tanker und Wandeinsturz in C1M7 SS5, CameraTrack, Partikel, ENDGAME (Klasse 0x1d), Nachrüsten der Gegenstände 0xc3 am Depot.
- Prüfwerkzeuge: erledigt an der Wellengrenze (Abschnitt "Wellengrenze nach Welle 9").
- `--speed 1` als Vergleichslauf mit Skript je Tick (w9-zeitraffer, Punkt 2), Zeitraffer bis zum Ende der Wiederholung (w9-schnappschuss, Punkt 2), Spielordnerprüfung im Launcher (w9-launcher, Punkt 1), Kommentare in `mission/scripts/scripts.h` und architektur.md 16 (ENDGAME), `README` "Where it stands".
- Nachgetragen in der Vorbereitung von Welle 10 (Code-Audit): C3M3 ist nicht gewinnbar (`c3m3_truck_mode` und `c3m3_truck_attach` ohne Leser, `truck_go_` bleibt false), C3M7 verliert die Niederlage "weniger Bomben als offene Punkte", `c3m_novabomb` hat keinen Erzeuger; Use-after-free beim Abbau während einer Sequenz (behoben in der Vorbereitung).
- Offene Fragen: Entscheidungen 13.51 bis 13.67, besonders 13.67 c (Strukturen halten nicht an), 13.67 e (Bedarf in ganzen Magazinen), 13.67 j (0x20 als Kostenklasse); `w9-gefecht`: Granaten und Raketen nur auf Befehl; `w9-anzeige`: 10-%-Regel schneidet bei 1600x900 Bedienelemente an.

## Wellengrenze nach Welle 9 (7.12.)

Prüfsystem und Aufräumen, keine neuen Spielfunktionen (Entscheidungen 13.68 bis 13.72).

- `/W4 /WX` für jedes Ziel, auch Nachbau und Setup.
- `tools/check.ps1` grün ohne `RE_CHECK_SKIP`: Testfehler (Registry-Lebenszeit in 18 Fällen, Zugriff hinter ein Feld, Zeiger in eine freigegebene Kopie) und Lint-Funde der geänderten Dateien behoben; ASan und Leckprüfung ohne und mit Spieldaten ohne Fund.
- Playbook nachgezogen (`common/` auf `62db3ef`, Vorlagen auf `8d632d1`; Prüf-Builds jetzt in `.local/build-check`, Exes in `.local/bin-asan` und `.local/bin-leak`; Lint nur über das, was sich seit dem letzten Push geändert hat), allen eigenen Code formatiert (eigener Commit, in `.git-blame-ignore-revs`).
- Mutationsprobe von `check.ps1` (`-Only asan,leak`): sauber Exit 0 (`leaks: 0 bytes in 1712 measurements`); ein absichtlicher Testfehler bricht `asan` ab (Exit 1), ein absichtliches Leck bricht `leak` ab (Exit 1, `leaks: 64 bytes in 1713 measurements`), ein Runner ohne `re::leaked_bytes` ebenso (Exit 1, "hat nichts gemessen"); danach wieder Exit 0. Ein Lauf ohne Testfall endet mit Fehler (bisher grün).
- `re_tests` läuft nicht in `check.ps1` (die Vorlage kennt ein Testprogramm); es misst selbst über `re::leaked_bytes`, von Hand im Debug-Heap geprüft (0 Byte, mit absichtlichem Leck 64 Byte und Exit 1).
- Skalierung schneidet nichts mehr ab: 640x480 in 1600x900 ergibt 1,875.
- Galerie ohne Textseite (Feuergefecht statt Besprechung), README mit dem Fortschritt der Engine oben. Das entfernte Bild `docs/images/briefing.jpg` steht noch in der Geschichte von `origin/engine`; entfernen ginge nur mit neu geschriebener Geschichte und erzwungenem Push (der Auftraggeber entscheidet).
- Lint über die unveränderten Dateien einmal angesehen (`-All`, ohne die Nachbauten): 62 Funde in 36 Dateien, meist Tests und Werkzeuge. Die drei nach Fehler aussehenden (`parse_uuid`, `screen_manager.cpp` Zeiger, `test_files.cpp` nach `std::move`) sind Fehlalarm bzw. Absicht, die übrigen nicht einzeln geprüft; sie werden Pflicht, sobald die Datei geändert wird.

Abnahme (Build-Rechner, 7.12.): Neubau mit `--clean-first` (VS 2022, Win32, Release, alle Ziele, `/WX`) ohne Warnung; `re_tests` ok; `restta_tests` 1474 ok, 238 übersprungen ohne `RESTTA_DATA`, 1712 ok mit; `check_xp.py` XP ok für 16 Engine-Exes, `stta.exe`, `stta-re.dll`, `D3D.dll`; `check-names` ok; Pre-Push-Hook samt `check.ps1` grün ohne `RE_CHECK_SKIP`; `check.ps1 -Only asan,leak -Full` mit Spieldaten ohne Fund (1712 ok, `leaks: 0 bytes in 1712 measurements`); `c1m2-sieg.txt` kopflos mit Saat 1 gewonnen (Exit 0, 12 Soldaten, 3 tot, 35 Feinde, 597,3 s Spielzeit wie in Welle 9). Logs `wellengrenze9-*` unter `~/.claude/screenshots/re-stta/3251/`.

## Vorschlag Welle 10: Stufe 8 schließen, Kapitel 2

Ziel: C1M7 im echten Lauf gewonnen (damit Stufe 8 vollständig), Gefecht nahe am Original statt vom Zufall abhängig, erste Siege in Kapitel 2.

Architektur-Schritt vor Welle 10 (kein Paket):

- Header einfrieren: Ereignisse `SequenceAttach`/`SequenceDetach` statt Marken, Steuerblock 0x20 als eigene Art (statt `c1m7_unit_msg`), Wanzenlöcher nach Datei-id als Schnittstelle (C2, C3), Nova-Bombe als Ereignis (`c3m_novabomb`).
- Testrahmen "Gefecht mit echten Systemen" aus `app/mission_systems` herauslösen (Einsatz ohne Fenster über N Ticks mit Befehlsliste), damit Gefechte der Abnahmeskripte als Test laufen.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w10-gefecht-original` | Schaden mit Panzerung, Klauentakt aller Bugs, Niederwerfen, Fehlschuss und Munition gegen das Original (`fn_4a5280`, `0x45b800`, `0x468f70`) | `game/weapons*`, `game/projectiles*`, Tests | Gefechtstest Hopper und Krieger gegen sechs Soldaten mit Zahlen des Originals |
| `w10-c1m7` | Spucker um Sigma 5, Bergen des Gehirns, Rückholung, Ende von Kapitel 1, Abnahmeskript | `mission/scripts/c1m7*`, `tools/restta-scripts/c1m7-sieg.txt` | C1M7 per Skript gewonnen, Besprechung C2M1 |
| `w10-wegnetz` | Hinderniskugeln (0x49ca20), Bodenhöhe nach `ground_height_objects_488fd0` (Objekte am Knoten) statt Näherung 13.67 h | `mission/move.*`, `nav/*`, `world/world.*` | Tunnel C1M7 und C1M2 ohne Kletterer, Test |
| `w10-hud-zug` | Leiste für geweckte und angeschlossene Einheiten (`unit_slot_assign_4f1fa0`), Gesichter im Front End (Texturlader am `FrontEndHost`), Namen der Reservisten aus der Installation (13.10) | `ui/ingame/*`, `ui/frontend/*`, `game/units/preset_table*` | Bilder ohne leere Rahmen |
| `w10-sequenzen-rest` | Tanker und Wandeinsturz C1M7, CameraTrack, Licht der Sequenzobjekte (Boot C1M6 schwarz), Partikel | `mission/sequence_*`, `game/units/unit_draw*` | Bilder |
| `w10-c2` | Wanzenlöcher nach Datei-id, Torbedienung C2M1, Abnahmeskripte C2M1 bis C2M3 | `mission/bugholes*`, `mission/scripts/c2m*`, `tools/restta-scripts/c2m*-sieg.txt` | C2M1 per Skript gewonnen |
| `w10-endgame` | Klasse 0x1d: Endsequenz und Abspann | `mission/scripts/endgame*` | Test und Bild |

Unabhängig baubar: jedes Paket hängt nur an den Headern des Architektur-Schritts und an Welle 2 bis 9. Die Integration von Welle 10 spielt `kampagne-c1-sieg.txt` bis zur Besprechung C2M1 und `c2m1-sieg.txt` bis zum Sieg.

## Vorbereitung Welle 10 (7.12.)

Architektur-Schritt vor 12 parallelen Paketen. Ziel der Schleife (06.12.): Kampagne C1 von vorn durchspielbar. Bestätigt ist Meilenstein 7; Stufe 8 "C1 durchspielbar" ist bis C1M6 belegt, aber nur mit Saat 5 (und 6), C1M7 fehlt. Abnahme dieser Welle (verbindlich, 13.78):

- Meilenstein 7 bleibt belegt: alle 25 Einsätze laden und laufen je mindestens 300 Ticks ohne Absturz (`--sweep`, Log je Einsatz), Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite, `.plt` byte-gleich, Besprechungen mit Karte, Text und Zugplätzen, ein Kampagneneinsatz per `--script` ohne Cheats gewonnen (Logmarke und `shot`); Videos gehören nicht dazu (13.26).
- Stufe 8 "C1 durchspielbar" (nicht Meilenstein 8 der Tabelle oben): vom Hauptmenü eine neue Kampagne, C1M2 bis C1M7 in Spielreihenfolge per `--script` ohne Cheats gewonnen, je Einsatz Logmarke, Bild und Übergang in die nächste Besprechung (nach C1M7 Besprechung C2M1), zwischendurch ein Spielstand gespeichert und geladen, nichts sichtbar Kaputtes (fehlende Einheiten, Schiffe, Texte, HUD); jede Auffälligkeit wird genannt.

Dazu kommen die Rückmeldung der Abnahme und des Code-Audits von Welle 9 (alle Funde in Paketen, der Use-after-free gleich in diesem Schritt), die sichtbaren Fehler aus "Offen nach Welle 9", Karte 3472 (Zeitquelle nach Handbuch 28) und ein Gefecht nahe am Original. Aufträge mit vollständigem Text: `work/welle10.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14, Entscheidungen 13.73 bis 13.80 (entschieden, Delegation 06.12.2026), Befunde aus Welle 9 in 16.

### Behoben in diesem Schritt

| Fund (Audit nach Welle 9) | Lösung |
|---|---|
| Use-after-free beim Abbau: `sequences_` vor `hud_` deklariert, `~SequencePlayer` ruft über `hooks.camera(nullopt)` `MissionSystems::sequence_camera` und damit `hud_->set_letterbox` auf das freigegebene HUD | `~MissionSystems` baut die Sequenzen nach `controller_->destroy()` ausdrücklich zuerst ab, danach wird die Sperre der Ansicht geräumt (`app/mission_systems.cpp`); Test des Abbaus mitten in einer Sequenz unter ASan bringt `w10-gefecht-test` |
| Sequenz- und Skriptkamera teilen Eingabesperre und Kinobalken ohne Besitzer (Rückgabewert "war frei" verworfen, `camera_release` gibt mitten in einer Sequenz frei, Sequenzende bricht eine Skriptfahrt ab) | `mission::ViewLock` (13.74, Header fertig, Test `tests/mission/test_view_lock.cpp`), in `camera_move`, `camera_release` und `sequence_camera` verbunden; Eingabe und Balken schalten nur bei Beginn und Ende der Sperre |
| C3M3 nicht gewinnbar (`c3m3_truck_mode`, `c3m3_truck_attach` ohne Leser), Steuerblock 0x20 und Truck als Marken je Level | eigene Arten `HudSpecialMode` und `UnitControl` (13.73), in `app/mission_systems.cpp` umgesetzt (Sonderbefehle je Strike-Team bzw. Einheit statt `truck_mode_`); die alten Marken `c1m4_truck_mode` und `c1m7_unit_msg` laufen bis zum Ende der Welle über dieselben Funktionen; C3M3 stellt `w10-kapitel23` um |
| Wecken in zwei Skripten mit abweichenden Regeln, sonst nirgends | `mission::WakeSystem` (13.75) in Phase A nach der Bewegung verbunden; Platzhalter weckt niemand, bis `w10-wecken` die Regel belegt |

Die übrigen Funde liegen in Paketen: Anhalten ohne Sichtprüfung und `kSightBodyFactor` (`w10-gefecht-original`), Kopiercode `c2m_common`/`c3m_common` samt zwei Attrappen, C3M7-Niederlage und Nova-Bombe (`w10-kapitel23`), dreifache Symbolsuche in `campaign_team.cpp` (`w10-frontend`). Das Bild `docs/images/briefing.jpg` ist seit der Wellengrenze aus dem Baum entfernt; in der Geschichte von `origin/engine` bleibt es, bis der Auftraggeber über ein Neuschreiben entscheidet (13.80). Die 383 Warnungen der Abnahme von Welle 9 im Nachbau (`stta_re`, vor allem C4100) sind seit der Wellengrenze geregelt (13.68: `/W4 /WX` für jedes Ziel, C4100 als einzige Ausnahme im Nachbau).

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `game/events.h` | `SequenceAttach`, `SequenceDetach`, `UnitControl` (`kUnitControlCostClass` = 0x20), `HudSpecialMode`, `BugholeControl`, `NovaBomb` (13.73) | Arten fertig; Leser und Sender in den Paketen, `UnitControl` und `HudSpecialMode` schon in `app/mission_systems.cpp` |
| `mission/view_lock.h` | Besitz von Kamera, Eingabesperre und Kinobalken (13.74) | fertig und verbunden |
| `mission/wake.h` | `WakeSystem`, `WakeRules` (13.75) | `w10-wecken` (Platzhalter verbunden) |
| `core/time_source.h` | `TimeSource` auf `re::Timeline`, `JumpReason` Load, Skip, SceneChange, abmeldbare Zuhörer (13.76, Karte 3472) | fertig; Einbinden in Schleife, Ton und Film `w10-zeitquelle` |
| `app/mission_harness.h` | `run_fight`: Einsatz ohne Fenster mit allen Systemen in `restta_tests` (13.77) | `w10-gefecht-test` (Platzhalter) |

### Probelauf (vor dem Einfrieren und danach)

- `c1m2-sieg.txt` kopflos mit Saat 1 nach den Änderungen: Exit 0, "Ergebnis des Einsatzes: C1M2 gewonnen, 12 Soldaten (3 tot), 35 Feinde tot, 597.3 s" wie in Welle 9 und an der Wellengrenze (Log `welle10-vorbereitung-c1m2-restta.log`).
- `c1m4-sieg.txt` kopflos mit Saat 1: C1M4 gewonnen ("9 Soldaten (0 tot)", Truck über die alte Marke an und aus als "Sonderbefehl 1"), Ende aber mit Exit 3 in Skriptzeile 66 (`waitfor state "eingabe_frei: ja" 9000` nach `retrieval`, das Rückholboot führt die Kamera bis zum Ende des Einsatzes). Derselbe Lauf mit einem Build des Stands vor der Vorbereitung (HEAD 19653cb, Abzug per `git archive`) endet genauso: kein Bruch dieses Schritts, sondern ein Fehler des Abnahmeskripts im Direktstart (im Kampagnenlauf fällt er nicht auf); Auftrag an `w10-c1-skripte` (Logs `welle10-vorbereitung-c1m4-restta.log`, `welle10-vorbereitung-c1m4-head-vergleich-restta.log`).

### Prüfung (Build-Rechner, 7.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release, alle Ziele, `/W4 /WX`): 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA`: 1481 ok, 0 Fehler, 238 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta`: 1719 ok, 0 Fehler, 0 übersprungen (neu: `test_time_source`, `test_view_lock`, Header der Welle 10 in `test_schnittstellen`).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 16 Engine-Exes in `build/Release`: XP ok. `tools/check-names.ps1`: 788 Typen eindeutig. `tools/sync-common.ps1 -Check`: passt (`62db3ef`). `tools/check.ps1` (Format aller Dateien, Lint der geänderten, `restta_tests` mit ASan ohne Spieldaten): "alles in Ordnung", 1481 ok, 238 übersprungen.
- `restta --frames 60 --background --nosound`: Exit 0, keine Fehlerzeile. Abnahmeskripte siehe Probelauf.
- Trockenbau aller 11 `RESTTA_ONLY`-Ausdrücke aus `work/welle10.json` (je `build/probe-<paket>`, danach gelöscht; `w10-gefecht-test` baut aus dem Abzug wie der volle Build): 11 von 11 ohne Warnung, `restta_tests` ohne und mit Daten grün. Dabei ergänzt: `w10-c1-skripte` baut `mission/bugholes.cpp` und `ai/bug_ai.cpp` mit (`test_c1m2` nutzt die Wanzenlöcher), `w10-hud` und `w10-zeitquelle` bauen `game/units/preset_table.cpp` mit (Gesichtertabelle; gehört `w10-frontend`), `w10-hud` dazu `ui/debug_ui.cpp` und `mission/scripts/c1m1a_table.cpp`, `w10-sequenzen` die Soldatenteile von `game/units`. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft außer diesen Ausnahmen eine Datei eines anderen Pakets, jeder trifft eigene Dateien.

## Welle 10 Integration (9.12.)

Der abgebrochene Stand `engine-welle10-wip` (Spitzen-Diff, 186 Dateien, ohne gemeinsamen Vorfahren mit `master`) ist paketweise auf `master` übernommen, je Paket gebaut, getestet und als eigener Commit. Branch `w10-integration`. Der Zweig selbst wird nie gemergt. Dabei Karte #3472 (Zeitquelle, Handbuch 28) abgeschlossen.

| Paket (WIP) | Inhalt | Stand |
|---|---|---|
| `w10-zeitquelle` | `TickRunner` besitzt die `TimeSource`, `MissionAudio` und `EngineMovieOutput` richten sich bei Sprüngen neu aus, Debug `time`, Sprung am Ende des Zeitraffers | übernommen und in der Engine verbunden (Film, Ton des Einsatzes, Szenenwechsel beim Anlegen der Einsatzszene) |
| `w10-gefecht-original` | Angriffstakt der Bugs, Spucke, Niederschlag und Zucken, Sichtlinie gegen Modelldreiecke (`hit_volume`), Anhalten mit freier Sicht | übernommen; `WeaponSystem::set_bodies` im WIP-Stand nirgends gerufen, jetzt in `MissionSystems` verbunden |
| `w10-kapitel23` (Nova-Bombe) | `game/nova_bomb`, Ereignis `NovaBomb` | übernommen, Leser in den Skripten (C3M1, C3M7) wie im WIP |
| Wegnetz, Wecken, Wanzenlöcher | Hinderniskugeln, Bodenhöhe nach Objekten, `WakeSystem`, Wanzenlöcher nach Datei-id | übernommen |
| `w10-hud-zug`, `w10-frontend` | Leiste für geweckte und angeschlossene Einheiten, Gesichter, Namen der Reservisten, Skalierung | übernommen (Konflikt in `preset_table.h` war nur der von clang-format umbrochene Kommentar) |
| `w10-sequenzen-rest` | Wandeinsturz, Klassentabelle, Spieler | übernommen |
| Kapitelskripte | `chapter_script` statt `c2m_common` und `c3m_common`, Ereignisse statt Marken, C3M3 und C3M7 | übernommen |
| `w10-gefecht-test` | `app::run_fight`: Einsatz mit allen Systemen ohne Fenster in `restta_tests` | übernommen |
| Abnahmeskripte | Gefechte (Hopper, Krieger, Spucker), C2M1 bis C2M3, Anpassungen C1M2 bis C1M5, Kampagne C1 | übernommen, `c1m6-sieg.txt` bleibt auf dem Stand von `master` (siehe unten) |

Nicht im WIP-Stand und darum offen: `w10-c1m7` (Spucker um Sigma 5, Gehirn bergen), Leser der Ereignisse `SequenceAttach`, `SequenceDetach`, `UnitControl` 0x277 für Owen (C1M6) und der Ersatz der alten Marken (Abspieler und Wanzenlöcher lesen noch beide Wege), echtes Wecken (`w10-wecken`, `WakeSystem` mit Regeln).

### Zeitquelle und Handbuch 28 (Karte #3472)

- Eine Zeitquelle: `restta::TimeSource` (`core/time_source.h`) auf `re::Timeline` aus `common/`. Doppelter Code ist vermieden: Zählung, Sekunden und Sprung samt Grund laufen in `re::Timeline` (`TimeSource::jump` reicht den Grund als `re::Jump` weiter). Eine eigene Zuhörerliste und `app::JumpSubscription` bleiben, weil die Liste der Timeline kein Abmelden im Rückruf verträgt (Test "erlaubt Abmelden im eigenen Rückruf") und die Rückrufe `TimeSource` und `JumpReason` brauchen; die Zuhörer der Timeline bleiben ungenutzt.
- Eine Stelle für Sprünge: Szenenwechsel (Anlegen der Einsatzszene in `Engine`), Abbruch eines Films und Ende des Zeitraffers rufen `TimeSource::jump`. Wer eine Position führt (Musik und Sprechkopf in `MissionAudio`, Film in `EngineMovieOutput`), meldet sich an. Ein Laden von Spielständen gibt es in der Engine noch nicht; der Test (b) ruft den Sprung `Load` direkt.
- Pflichttests in `engine/tests/app/test_time_sync.cpp` (ohne Spieldaten, ohne Fenster, mit Ton-Doppel, das in echter Zeit spielt; der Sample-Wert ist die Nummer des Frames, die Tests zählen ihre echten Vergleiche): (a) nach dem Überspringen, (b) nach dem Laden, (c) nach dem Szenenwechsel, (d) im Spieltakt über 10 Minuten Spielzeit ohne Drift, (e) im Zeitraffer (`--speed 8` und 0). Dazu: Überspringen mitten im Tick ändert die Logik nicht, bei stehender Welt läuft die Sprache nicht davon, Filmzeit folgt den Ticks. Der Takt des Spiels ist fest 30 Hz; 50 und 60 Hz sind im Playbook für `re::Timeline` getestet.

### Prüfung

- Bau (Ninja, Release, Win32, `/W4 /WX`, alle Ziele): 0 Warnungen, 0 Fehler. `restta_tests` ohne Spieldaten 1614 ok, 266 übersprungen; mit `RESTTA_DATA` 1879 ok, 1 übersprungen, 0 Fehler (Stand nach dem Rebase auf `master` a0ba00e) (vor der Integration auf `master` 1481 ohne Daten). Die fünf Pflichttests der Zeitquelle stehen im Lauf und sind grün (dazu weitere Fälle in `test_time_sync.cpp`, `test_tick_runner.cpp` und `test_speed.cpp` für Mitten-im-Tick, Stillstand, Film, Schleife und Zeitraffer).
- `tools/check.ps1`: Format ok, `restta_tests` unter ASan ohne Spieldaten ok (1593 ok). clang-tidy: die Funde der Welle-10-Dateien sind behoben; es bleiben zwei Funde in Dateien, die nicht zu dieser Integration gehören und beim Anfassen von `engine.cpp` mitgeprüft werden: Padding von `Engine` (`app/engine.h`) und `unchecked optional` in `app/internal_menu.h:36`.
- `tools/sauber.py --gate`: **rot**, 137 Regeln schlechter als `.sauber-basis.json` (Sauber-Basis nicht angefasst). Der WIP-Stand hält die Regeln nicht ein: 18 Trennlinien (`sauber-banner`), 14 Dateien mit bool-Literalen am Aufruf (überwiegend Tests, `test_obstacles`, `test_preset_table`), 28 zu lange Funktionen, 13 `const`, 10 Methoden zu `static`, 9 Sonderfunktionen, 9 Zeiten als `float` (`weapon_table.h`, `chapter_script.h`, `c2m_helpers.*`), 8 zu lange Dateien, 7 Doppelungen und Kleinkram. Der Pre-Push-Hook lässt `w10-integration` erst nach dem Abbau durch (Liste je Datei und Regel mit `uv run --no-project python -I tools/sauber.py --gate`). Auch drei Dateien des Internen Menüs (`internal_menu.*`, `test_internal_menu.cpp`) liegen über der Basis, sie gehören nicht zu dieser Integration.
- Abnahmeskripte kopflos (`--headless --nosound`, Saat 1): `c1m2-sieg`, `c1m3-sieg`, `c1m4-sieg`, `c1m5-sieg`, `c1m6-sieg` (Stand von `master`), `gefecht-hopper`, `gefecht-krieger` Exit 0; `kampagne-c1-sieg` (Saat 5) bis C1M6.

### Befunde der Integration

- `c1m6-sieg.txt` aus dem WIP-Stand (`order behaviour aggressive` von Anfang an) scheitert in dieser Integration beim Warten auf `C1M6 Changed State [17]` (Halten bei SS3, 9000 Bilder), das Skript von `master` gewinnt C1M6 (Saat 1). Ursache nicht geklärt (ohne die Körper aus den Modellen ebenso); das alte Skript bleibt.
- C1M7: `c1m7-sieg.txt` gewinnt weder auf `master` (Zeile 499, `Haul the brain away`) noch hier. Mit dem Gefecht nach dem Original (`895d7c9`) bricht es früher ab (Zeile 404, `Spitters attacking Sigma5 triggered`), mit Wegnetz und Wecken noch früher (Zeile 388, `eingabe_frei` kommt nicht). Das Skript ist auf das schwächere Gefecht von Welle 9 geschrieben, `w10-c1m7` fehlt im WIP. Kampagne C1 mit Saat 5: C1M2 bis C1M6 gewonnen, Speichern und Laden nach C1M3, C1M7 offen.
- `c2m1-sieg.txt` bis `c2m3-sieg.txt` laufen nicht durch (C2M3: Befehl `team` unbekannt, C2M1: `lebend: 13` nie erreicht, C2M2: Ziel 3). Sie sind im WIP ungeprüft.
- Gefechtsskripte `gefecht-hopper.txt` (C1M5) und `gefecht-krieger.txt` (C1M2) laufen durch; `gefecht-spucker.txt` scheitert in C1M7 wie `c1m7-sieg.txt`.

### C1M6 und C1M7 nach der Integration (9.12., Zweig `c1m7`, Karte #3251)

Messungen mit dem Build des Zweigs (`--headless --background --nosound`, Spielordner der Installation, Zug der Installation, Saaten 1 bis 13; Kampagne vom Hauptmenü mit `kampagne-c1-sieg.txt`).

**C1M6**

- Das Skript von `master` (`c1m6-sieg.txt`, ohne `order behaviour aggressive`) gewinnt im Direktstart 12 von 13 Saaten (Saat 12 verliert den Leutnant auf dem Weg zu SS3, Zustand 8, "12 Soldaten (1 tot), 0 Feinde tot", 342,8 s). In der Kampagne gewinnt es C1M2 bis C1M6 mit den Saaten 1 bis 9 (neun von neun, Kampagnenzug).
- Die Fassung aus dem WIP-Stand (mit `order behaviour aggressive`) gewinnt auf diesem Stand ebenfalls 12 von 13 (Saat 3 verliert den Leutnant auf dem Weg zu SS3, Zustand 8 bis 9). Das Scheitern beim Warten auf `C1M6 Changed State [17]` aus der Integration von Welle 10 ist damit keine Eigenschaft des Skripts und nicht reproduzierbar: es tritt nur in Läufen auf, in denen der Leutnant vor SS3 fällt (Zufall des Gefechts je Saat). Das Skript von `master` bleibt.
- Leser: `SequenceAttach`/`SequenceDetach` hat der Abspieler (`SequencePlayer::attach_event`, Tests `test_sequence_actors`, `test_c1m4`, `test_c1m5`, `test_c3m3`); C1M6 sendet sie nicht (Owen kommt aus der Sequenz s4, Rolle 2). `UnitControl` 0x277 an Owen (L_415574 in `entry_c8_message_413930`, `0x415574`): in den KI-Zuständen 8 und 9 geschieht nichts, sonst beginnt der KI-Zustand 0xf mit der Dauer (0x28 = 40 s) in `+0x70`; ein laufender Zustand 0xf bekommt nur die neue Dauer. Die Engine kennt für Soldaten keine KI-Zustände und was 0xf tut, ist **nicht belegt**; `apply_unit_control` meldet die Nachricht (Logzeile "Steuerblock 0x277") und tut sonst nichts. Offen: Handler des Zustands 0xf lesen (Aufrufer von `+0x70` der KI-Zustandsobjekte außerhalb von `entry_c8_message_413930`).

**C1M7: nicht gewonnen, 0 von 13 Saaten. Befunde (alle am Code oder an Läufen belegt)**

1. **Der Tanker an SS5 war nie ein Skriptfehler des Weges, sondern ein Spielerbefehl, den die Route nicht kannte.** Der Tanker (Typ 25 = 0x19, Panzerung 200, HP 100, Waffe 193 Flamme) steht beim Anlegen als Einheit 135 (im Testrahmen 137) auf der Karte und tötete in jedem Lauf sechs bis acht Soldaten in drei Sekunden. Die Raketenwerfer (Typ 170, 150 m) und der Granatwerfer (Typ 160) sind Sonderwaffen: sie feuern bei Soldaten nur auf Befehl und **einen Schuss je Befehl** (`unit_command_update_424f70` Fall 1 mit Bit 0x1000, `game/weapons.cpp` Zeile 1176). Ohne ständig neu gegebenen Befehl (`select special`, `order attack ...`) verbrauchten sie nie eine Rakete, und die Gewehre (Panzerung 200) richteten nichts aus (Gesundheit blieb 100,0). Mit dem Befehl alle 40 Ticks fällt der Tanker in rund 6 Sekunden Spielzeit. Der Walkthrough (Quelle A in `docs/autopilot.md`) verlangt für diesen Einsatz drei Raketenwerfer und Scout-Rüstung.
2. **Die Felswand von SS5 blieb stehen (Engine, behoben).** `SequencePlayer::Hooks::map_structure` war in `MissionSystems` nie gesetzt: Log "Sequenz: Einsturz ohne Kartenobjekt (Einheit 98)", die Struktur `FORT WALL` (Typ 69) wurde weder umgeschaltet noch fiel das Einsturzmodell. Jetzt verbunden (`set_map_structure`, "Wand stürzt ein: Export/Pows/collapsing_wall.pow an (529.7, 411.3, 0.0)"). Test: `app: Gefecht C1M7 SS5: Felswand stürzt ein, Tanker fällt nur durch die Sonderwaffen` (spielt `c1m7-sieg.txt` bis zum Ende von SS5 über `run_fight`). Offen: "Trümmer ohne Zufall des Einsatzes ausgelassen" (die Trümmer der Wand brauchen den Zufall des Einsatzes, der Haken fehlt), und Soldaten stehen weiter auf der Tunneldecke (z 22 bei x 611, y 474, Auftrag Bewegen, kein Weg; Bodenhöhe aus Objekten), ein Soldat je Lauf bleibt dort hängen.
3. **Spucker (Typ 78, Splash).** Ein Spuckschuss trifft jede Einheit im Umkreis RANGE 4 m mit 16 Schaden (Zeile 78 in `st_db_attr.txt`, `ProjectileSystem::explode`); 20 Spucker feuern alle 0,667 s, ein Rudel Soldaten stirbt in zwei bis drei Sekunden (Logzeilen "Tod: ... durch Typ 78 ... Abstand 1.3"). Das ist der Wert der Installation, keine Abweichung, die belegt wäre. Die Soldaten des Zugs der Installation tragen keine Rüstung (`panzerung 0`); der Walkthrough nennt Scout-Rüstung. Die Wahl der Ausrüstung im Platoon Setup ist ein Spielerbefehl, den die Routen noch nicht haben (`docs/autopilot.md` 4 Punkt 11).
4. **Das Nachladen am Depot ist nicht das Hindernis:** die Gewehre waren in diesen Läufen nie leer (Munition 500 bis 750), die Raketen reichen für den Tanker (10 je Werfer, ein Schuss je Befehl). Das Depot (Klasse 0xbe) füllt in SIZE + 4,5 m nach (`unit_refill_in_range_46d0d0`, Test `test_weapons_dump`).
5. **Route.** `tools/gen_c1m7_sieg.py` erzeugt `c1m7-sieg.txt`: der aufgezeichnete Weg aus Welle 9 (128 Strecken), je Strecke der Kampfteil eines Spielers. Gegner (`nearest fighter`) bis 60 m (nach SS5 90 m): die Sonderwaffen greifen im Gehen an; bis 28 m: das Team greift an; Wanzenloch bis 45 m: Angriff auf das Loch; die ersten zwei Runden jeder Strecke marschiert das Team immer (sonst hält ein Gegner, der nie angreift, das Team für immer fest, so geschehen mit einem Arbeiter und einem Krieger auf einer Kante). `nearest` bekam dafür einen Radius (`innerhalb: ja|nein`) und die Arten `fighter` (ohne Arbeiter 0x1b und Fangbug 0x10) und `type:N` (Bugs eines Typs, z.B. 25 der Tanker), alles nur Lesen. Vor dem Umbau erreichte keine Saat Sigma 5 (Leutnant tot nach 417 s Spielzeit am Tanker); jetzt kommen im Testrahmen (`RESTTA_FIGHT_SERIES=C1M7`) sechs der 13 Saaten (4, 6, 8, 10, 12, 13) mit zwei bis neun Überlebenden bis zur letzten Strecke, ohne dass einer den Knoten SS8 erreicht (Zeitüberschreitung beim Warten auf "Spitters attacking Sigma5 triggered"); in den übrigen sieben fällt der Leutnant vorher. Die Überlebenden sind meist die Träger der Sonderwaffen (Einheiten 85 bis 87): sie bleiben hinter dem Team stehen und schießen, ihr Befehl auf ein Ziel ohne Sicht bleibt stehen, sie kommen nicht mehr voran. Die Sonderwaffen greifen bis SS5 Gegner bis 60 m an (Raketen sparen für den Tanker, den die Route über `nearest type:25` und ständig neue Befehle bekämpft), danach bis 90 m; mit 90 m schon vor SS5 waren die Raketen am Tanker leer (zehn von 13 Saaten bis zur letzten Strecke, aber nur dort, wo der Tanker nicht dazukam). Mit 38 m statt 60 m kam keine Saat so weit, und fünf Runden reiner Marsch ohne Sonderwaffen am Anfang jeder Strecke brachten in allen 13 Saaten den Tod des Leutnants. In der Kampagne (`--seed 5`, Kampagnenzug) kommt das Team bis zur Wartestelle "Spitters attacking Sigma5 triggered".
6. **Hilfen im Lauf:** Saat (`--seed`), Direktstart (`--mission`), Weltpunkte aus dem Wegnetz in `order move`, `nearest ... RADIUS` liest die Lage der Gegner (ein Spieler sieht sie), `select special` und die Kennung des Zugs `unit:85..96`; kein `--dev`, kein Eingriff in den Zustand.

Offen für C1M7 (nach Rang): (a) Ausrüstung im Platoon Setup als Spielerbefehl (Rüstung, drei Raketenwerfer), (b) Sicht und Zielwahl der Sonderwaffen (ein Befehl auf ein Ziel ohne Sicht bleibt stehen, ein Team aus Sonderwaffenträgern wird so festgehalten), (c) der Leutnant gehört nicht in die erste Reihe (sein Tod beendet den Einsatz), (d) Spuckerrudel aus der Ferne mit Raketen (Reichweite 150 m, ein Schuss tötet ein bis drei Spucker durch den Splash), (e) Tunneldecke bei (611, 474).

**C1M7 mit gewählter Ausrüstung (9.12., Zweig `equip`, Karten #3251 und #3547): weiter 0 von 13 Saaten, aber alle 13 bis zur letzten Strecke.** Messung im Testrahmen (`RESTTA_FIGHT_SERIES=C1M7 RESTTA_FIGHT_PLATOON=<Zug>`, Zug der Installation, im Platoon Setup per Klick ausgerüstet: Leutnant Command 2 und Granatwerfer, die Soldaten mit Rang 2 und 1 Scout 2 und je ein Raketenwerfer, ein Soldat mit Rang 0 der dritte Raketenwerfer; Aufbau und Belege in `docs/autopilot.md` 15).

| Stand der Route | Ergebnis (13 Saaten) |
|---|---|
| Zug ohne Ausrüstung (Stand vor dieser Arbeit, `docs/engine.md` oben) | 0 Siege; sechs Saaten bis zur letzten Strecke, in den übrigen sieben fällt der Leutnant |
| mit Ausrüstung, sonst unverändert | 0 Siege; 10 Saaten bis zur letzten Strecke (2 davon bis "Haul the brain away"), 3 Leutnant tot |
| dazu Depotstrecken (Depot (488.7, 676.8) nach dem Tanker, (1060.5, 276.4) vor den Spuckern) | 0 Siege, 7 Leutnant tot: der Weg zum ersten Depot (rund 170 m abseits des Wegs) kostet mehr als das Nachladen bringt; verworfen |
| Leutnant hinter dem Team (`order follow` auf den hintersten lebenden Soldaten 91 bis 96, nicht in der Gruppe `SQUAD`) | **0 Siege, kein toter Leutnant mehr, alle 13 Saaten bis zur letzten Strecke** (11 warten dort auf "Spitters attacking Sigma5 triggered", 2 auf "Haul the brain away"); Überlebende 1 bis 4 |
| dazu erst schießen, dann marschieren (Marschbefehl nach jedem Feuerbefehl) | 0 Siege, nur noch 1 Überlebender je Saat: die Träger der Sonderwaffen laufen ohne Feuerschutz voraus und fallen; verworfen |

**Messung im Kampagnenlauf (Saaten 1 bis 13, `kampagne-c1-sieg.txt` mit der Ausrüstungswahl vor C1M7, `restta.exe --headless`, Kampagnenzug):** C1M2 bis C1M6 gewonnen in 12 von 13 Saaten (Saat 11 scheitert wie vorher in C1M6 beim Warten auf "c1m6RET_IN.SSE"); C1M7 **0 Siege**: 9 Saaten warten bei der letzten Strecke auf "Spitters attacking Sigma5 triggered", 1 auf "Haul the brain away", 2 (Saaten 2 und 5) schon auf "Rescue DeSilva triggered" (Tanker oder Wegstrecke davor; nicht untersucht). Das Roster hängt von der Saat ab (Saat 5: Ränge 4, 2, 1; Saat 1: nur der Leutnant hat Rang), darum wählt das Skript den Anzug nach der Anzugliste der Seite.

**Nächste Ursache (belegt am Lauf Saat 1, Teamausgabe vor der Wartestelle):** die Überlebenden sind die Träger der Sonderwaffen (85, 87, 88) und stehen bei (1000, 585) bis (998, 664), im Auftrag "angreifen" auf ein Plasma-Bug (Typ 26, Einheit 53), das sie nicht erreichen: der Befehl `order attack nearest:fighter` hält sie fest, und jede Runde (15 Ticks) setzt ihn neu. Die Gewehre sind vorher gefallen: Spucker (Typ 24, Splash 16 Schaden, Radius 4 m) und Plasma-Bugs töten in den Engstellen um (725, 390) und (1000, 600) jeweils vier bis fünf Soldaten in Sekunden. Die Rüstung hilft nur wenig: 25 Panzerung fängt einen Spuckschuss, den zweiten nicht; sie trägt aber nichts zur Lage in den Engstellen bei, weil ein Rudel viele Schüsse je Sekunde abgibt. Offen: (a) die Sonderwaffen nicht dauerhaft auf ein unerreichbares Ziel setzen, ohne die Rifles ungedeckt zu lassen (der Versuch "erst schießen, dann marschieren" war schlechter), (b) die Engstellen von Weitem mit den Raketen räumen und erst dann nachrücken (Sicht fehlt dem Befehl, ein Spieler klickt nur, was er sieht), (c) die Spuckerlöcher am Weg zerstören (das Loch bei (1102, 1116) wird nicht berührt), (d) mehr Panzerung: Rang 3 und höher bräuchten Beförderungen (die Engine gibt pauschal 100 Erfahrung je Überlebendem, `engine/game/campaign.h`).

## Stand

- 30.11.: Branch und Plan angelegt.
- 30.11.: Meilenstein 0 fertig: `restta.exe` (Fenster 640x480, WGL-Kontext, 30-Hz-Schleife, `restta.log`, Spielordner erkannt, `--frames N` beendet ohne Eingabe). Build-Rechner: OpenGL 4.6, 60 Bilder, Exit 0. XP-Testrechner: GeForce 7800 GTX, OpenGL 2.1.2, 90 Bilder. `check_xp.py`: XP ok.
- 30.11.: Grundlage (Abschnitt oben): Kern, Plattformschicht mit Eingabe, Ton und Vollbild, SDL2-Backend, Testrahmen `restta_tests`, Linux-Build von Kern und Tests in WSL.
- 30.11.: Spezifikationen der zehn Subsysteme (`docs/engine/*.md`), Architektur und Wellenplan (`docs/engine/architektur.md`), gemeinsame Schnittstellen-Header, CMake je Modulordner. Geprüft: Build ohne Warnung, `restta_tests` 31 ok mit `RESTTA_DATA` (26 ok, 5 übersprungen ohne), `check_xp.py` XP ok für `restta.exe` und `restta_tests.exe`, `restta.exe --frames 20 --background` Exit 0. Nächster Schritt: Welle 2. Offen: Methodik-Dokument `docs/methodik.md` (Wunsch, Meilenstein 9, Paket `w4-methodik`).
- 30.11.: Welle 2 integriert: alle 16 Pakete fertig (Abschnitt Welle 2). Voller Build ohne Warnung, `restta_tests` 336 ok mit `RESTTA_DATA` (312 ok, 24 übersprungen ohne), Linux 327 ok, `check_xp.py` XP ok, `restta.exe --frames 60 --background` Exit 0. Nächster Schritt: Architektur-Schritt für Welle 3 (Befunde eintragen, Nahtstellen festlegen).
- 30.11.: Vorbereitung Welle 3 (Abschnitt oben): Nahtstellen geschlossen, Entscheidungen eingearbeitet, Aufträge `work/welle3.json`. Nächster Schritt: Welle 3.
- 30.11.: Welle 3 integriert: alle 14 Pakete fertig (Abschnitt Welle 3). Voller Build ohne Warnung, `restta_tests` 655 ok mit `RESTTA_DATA` (595 ok, 60 übersprungen ohne), Linux 642 ok, `check_xp.py` XP ok für sieben Exes, `restta.exe --frames 120 --background` Exit 0 mit Startmarken (Fenster noch schwarz). Ein Bruch behoben (`kDefaultFogColour`). Nächster Schritt: Architektur-Schritt und Welle 4 (Vorschlag oben).
- 2.12.: Vorbereitung Welle 4 (Abschnitt oben): acht Header eingefroren (dazu Videotabelle und `display_mode.h` fertig), Nahtstellen aus Welle 3 geschlossen, Entscheidungen 13.6 bis 13.8 vom Orchestrator gesetzt, Aufträge `work/welle4.json` (zehn Pakete). Nächster Schritt: Welle 4.
- 2.12.: Welle 4 integriert: alle zehn Pakete fertig und zusammengebaut (Abschnitt Welle 4). Meilenstein 3 erreicht: Hauptmenü mit Schrift, Mauszeiger, Blenden und Menümusik, Training und Kampagne per `--click` bis zur Einsatzbesprechung, LaunchTeam wählt C1M1A. Vier Brüche behoben (Front End nicht eingesteckt, Ton ohne Tonsystem, keine Zeiger-Ebene, Schrift der Überschriften). Voller Build ohne Warnung, `restta_tests` 814 ok mit `RESTTA_DATA` (726 ok, 88 übersprungen ohne), `check_xp.py` XP ok für neun Exes. Nächster Schritt: Architektur-Schritt und Welle 5 (Vorschlag oben).
- 2.12.: Vorbereitung Welle 5 (Abschnitt oben): sieben Header für Einsatz, Welt, Kamera, Terrain und Zeichenschnittstelle eingefroren, Terrain über einen eigenen GL-Teil, Bildschirmfoto am Stück, Ziffernblock für `--key`, Entscheidung 13.9 vom Orchestrator gesetzt, Befunde aus Welle 4 in architektur.md 16, Aufträge `work/welle5.json` (elf Pakete, Ziel Meilenstein 5). Nächster Schritt: Welle 5.
- 2.12.: Welle 5 integriert: alle elf Pakete fertig (Abschnitt Welle 5). Meilenstein 5 erreicht: Training per `--click` bis C1M1A, Ladebildschirm mit Fortschritt, Karte mit Terrain und Kartenobjekt (Zielsockel) im Bild, Kamera zoomt per `--key`. Vier Brüche behoben (Klassen 4 und 2 nicht eingesteckt, Szene fehlte, `TerrainRenderer` fehlte, Startpose 13.9 ohne Kartenobjekte im Bild; 13.9 geändert, Bestätigung offen). Voller Build ohne Warnung, `restta_tests` 973 ok mit `RESTTA_DATA` (865 ok, 108 übersprungen ohne), `check_xp.py` XP ok für zwölf Exes. Nächster Schritt: Architektur-Schritt und Welle 6 (Vorschlag oben, Meilenstein 6).
- 3.12.: Debug-Schnittstelle (Abschnitt oben, Wunsch): `--script DATEI` und `--debug-dir ORDNER` mit einem Parser, Befehle `ui`, `texts`, `click`, `drag`, `key`, `shot`, `state`, `stats`, `wait`, `waitfor`, `echo`, `quit`, `help`, erweiterbar über `core/debug_commands.h`; Client `tools/restta_dbg.py`, Beispielskript `tools/restta-scripts/c1m1a.txt` bis zur Karte C1M1A ohne Koordinaten. `restta_tests` 990 ok mit `RESTTA_DATA` (882 ok, 108 übersprungen ohne), XP ok.
- 3.12.: Vorbereitung Welle 6 (Abschnitt oben): Zielkette von C1M1A gelesen, vier Header eingefroren (`game/units/unit.h`, `game/events.h`, `mission/commands.h`, `mission/script.h`), Ergänzungen an Einsatz, Leveltabelle (Sichtweite und Levelfarbe aus der Exe), Kamera, Debug-Schnittstelle (Klickziele) und Front End, Modulkarte erweitert, Entscheidungen 13.11 bis 13.14 vom Orchestrator gesetzt, Befunde aus Welle 5 in architektur.md 16, Aufträge `work/welle6.json` (elf Pakete, Ziel Meilenstein 6). Nächster Schritt: Welle 6.
- 3.12.: Welle 6 integriert: alle elf Pakete fertig, zehn davon in `app/mission_systems` zusammengesteckt (Abschnitt Welle 6). Meilenstein 6 erreicht: `tools/restta-scripts/c1m1a-sieg.txt` spielt C1M1A mit `--mission C1M1A --seed 1` nur über `click`, `drag` und `key` bis "C1M1A: Mission completed" und SUCCESS, Endbildschirm Nachbesprechung; Bewegung über das Wegnetz, Smart Rifle auf Klappziele und Arbeiter-Bug, Bug-KI wandert in C1M3 (Angriff der Bugs nur in Tests belegt). Meilenstein 4 und 5 im selben Stand erneut belegt. Neun Brüche behoben (Systeme nicht zusammengesteckt, Belegung ohne Empfänger, Skriptmarken ohne Empfänger, Marken aus Create verworfen, Stand der Steuerung nicht in der Szene, Ladegruppe 8 doppelt, Tooltip im Einsatz, zwei Logzeilen). Voller Build ohne Warnung, `restta_tests` 1214 ok mit `RESTTA_DATA` (1079 ok, 135 übersprungen ohne), `check_xp.py` XP ok für 15 Exes. Entscheidung 13.16 vom Orchestrator gesetzt. Nächster Schritt: Architektur-Schritt und Welle 7 (Vorschlag oben, Meilenstein 7).
- 3.12.: Vorbereitung Welle 7 (Abschnitt oben): Header für Filmspieler, Filmbildschirm, Ergebnis des Einsatzes, Startplätze und Skriptfabriken eingefroren, Streaming-Texturen im Texturregister, Ereignisse der Ladeschritte bleiben erhalten, Filme laufen über das Front End (Platzhalter überspringt), Skriptklassen 6 bis 14 eingetragen, Entscheidungen 13.17 bis 13.20 vom Orchestrator gesetzt, Befunde aus Welle 6 in architektur.md 16, Aufträge `work/welle7.json` (zehn Pakete, Ziel Meilenstein 7; Skripte der Kapitel 2 und 3 und ENDGAME kommen später, einen Missionsfilm gibt es nicht). Nächster Schritt: Welle 7.
- 3.12.: Welle 7 integriert: alle zehn Pakete fertig und in `app/mission_systems` verbunden (Abschnitt Welle 7). Im Lauf belegt: `--sweep` über alle 25 Einsätze je 300 Ticks (Exit 0, Strike-Team im Wegnetz, Angriff der Bugs mit Schaden und Toten), Sieg in C1M1A führt über die Trainingsauswahl nach C1M1B, Speichern und Laden über 0x25 (`sg1.plt` und das geladene `inplay.plt` bis auf Zeitstempel und Prüfsumme gleich), Besprechungen von Training und C1M2 mit Karte, Text und Zugplätzen, alle drei Filme über den eigenen Indeo-5-Dekoder; Meilenstein 4, 5 und 6 erneut. Nicht erreicht: ein Missionsfilm (gibt es nicht, 13.17) und ein Kampagnensieg im Lauf; Meilenstein 7 darum nicht erreicht, bestätigt bleibt 6. Sieben Brüche behoben (Systeme nicht verbunden, Blick der Landung, Zugplätze 36 bis 56 gegen 0 bis 20, Pflichtausrüstung C1M1C, Skriptfahrt der Kamera, Kinobalken, Test der Steuerung). Voller Build ohne Warnung, `restta_tests` 1384 ok mit `RESTTA_DATA` (1208 ok, 176 übersprungen ohne), `check_xp.py` XP ok für 15 Exes. Entscheidungen 13.22 bis 13.25 vom Orchestrator gesetzt. Nächster Schritt: Architektur-Schritt und Welle 8 (Vorschlag oben).
- 4.12.: HUD nach der Sichtung: Blende der Wurzel in der Tiefe der Wurzelansicht (Schlüssel 1000), deckt jetzt das HUD ab; Sprechkopf ohne Kinobalken oben bündig (0x52ca80); im Feld der gewählten Einheit Lebensring (0x4ac960) und Waffensymbol aus `UnitTypeIcons` (0x4ab3c0). Offen: Munitionsbalken, Markierung der aktiven Waffe, Leer-Symbol (0x4ac7a0).
- 4.12.: Indeo-5-Dekoder entfernt (Entscheidung 13.26, Tabellen aus libavcodec unter LGPL), die Intro-Filme fallen vorerst weg. Danach `engine` auf master gemergt. Voller Build ohne Warnung, `restta_tests` 1375 ok mit `RESTTA_DATA`, `re_tests` ok, `check_xp.py` ok, Start ohne Filme direkt ins Hauptmenü.
- 4.12.: Vorbereitung Welle 8 (Abschnitt oben): gemeinsame Ereignisse für Sequenzen, Landung, Rückholung, Fang und Sonderbefehle (13.27), Header für Sequenzdateien, Abspieler und Rückholung eingefroren und mit Platzhaltern in `app/mission_systems.cpp` verbunden, Übergangsbrücke der Marken je Level, Sonderbefehle im HUD, Entscheidungen 13.27 bis 13.31 vom Orchestrator gesetzt, Befunde aus Welle 7 in architektur.md 16, Probe C1M2 im echten Lauf (Wanzenlöcher fallen unter Gewehrfeuer), Aufträge `work/welle8.json` (neun Pakete, Ziel Meilenstein 7). Nächster Schritt: Welle 8.
- 4.12.: Welle 8 integriert: alle neun Pakete fertig und verbunden (Abschnitt Welle 8), Übergangsbrücke der Marken je Level entfernt, Rückholzone im Wegnetz, Formationen der Befehle erstmals verbunden (Bruch seit Welle 6), Kampfregeln 13.40. Im Lauf belegt: `--sweep` über alle 25 Einsätze (C3M4 ohne die Toten durch eigene Granaten), Meilenstein 4, 5 und 6, Speichern und Laden, Sequenzen in echter Zeit, C1M2 per `--script` bis vier von fünf zerstörten Wanzenlöchern. Nicht erreicht: der Kampagnensieg (Leutnant fällt am letzten Loch an Kriegern im Nahkampf); Meilenstein 7 darum nicht erreicht, bestätigt bleibt 6. Voller Build ohne Warnung, `restta_tests` 1469 ok mit `RESTTA_DATA` (1270 ok, 199 übersprungen ohne), `check_xp.py` XP ok für 15 Exes. Entscheidungen 13.32 bis 13.40 eingetragen. Nächster Schritt: Architektur-Schritt und Welle 9 (Vorschlag oben, Gefecht aus der Nähe).
- 6.12.: Vorbereitung Welle 9 (Abschnitt oben): Ziel Meilenstein 7 und Stufe 8 "C1 durchspielbar", Speed-Modus (Zeitraffer, kopflos, Bild an Tick, fester Trupp, Schnappschuss als Wiederholung, Autopilot, `simhash`), Anzeige und Hintergrundmodus nach dem Playbook, Launcher, `common/` aus dem Playbook, Skriptklassen 15 bis 28, Schadensmeldung und aktive Waffe an der Einheit; Header eingefroren und mit Platzhaltern in der Engine verbunden, Entscheidungen 13.41 bis 13.50 entschieden (Delegation 06.12.2026), Befunde aus Welle 8 in architektur.md 16, Aufträge `work/welle9.json` (17 Pakete). Nächster Schritt: Welle 9.
- 7.12.: Welle 9 integriert: alle 17 Pakete verbunden (Abschnitt Welle 9), Gefecht im Lauf repariert (Anhalten mit Drehen, Anmarsch beim Angriff, Munitionsdepot, Strukturen halten nicht an), Waffenwahl, Bodenhöhe unter der Decke, Kostenklasse 0x20, Saat auch für die neue Kampagne. **Meilenstein 7 erreicht**: C1M2 per `--script` ohne Cheats gewonnen (Logmarke, `shot`, `inplay.plt`, Besprechung C1M3), Durchlauf 25 von 25, Meilenstein 5 und 6 erneut. Stufe 8 bis C1M6: vom Hauptmenü neue Kampagne, C1M2 bis C1M6 nacheinander gewonnen, Speichern und Laden nach C1M3; C1M7 offen (Spucker um Sigma 5, Munition). Voller Build ohne Warnung, `restta_tests` 1711 ok mit `RESTTA_DATA` (1473 ok, 238 übersprungen ohne), `check_xp.py` XP ok für 16 Exes, `check-names` ok. Entscheidungen 13.59 bis 13.67 entschieden (Delegation 06.12.2026). Nächster Schritt: Architektur-Schritt und Welle 10 (Vorschlag oben).
- 7.12.: Vorbereitung Welle 10 (Abschnitt oben): Ziel Stufe 8 vollständig (C1M7) mit einem Gefecht nahe am Original, alle Funde des Code-Audits nach Welle 9, sichtbare Fehler, Zeitquelle (Karte 3472). Use-after-free beim Abbau behoben, Besitz der Ansicht (`mission/view_lock.h`) für Sequenz- und Skriptkamera, eigene Ereignisarten statt Marken je Level (`UnitControl` und `HudSpecialMode` schon verbunden), `WakeSystem` und `run_fight` als Platzhalter verbunden, `TimeSource` eingefroren; Entscheidungen 13.73 bis 13.80 entschieden (Delegation 06.12.2026), Befunde aus Welle 9 in architektur.md 16, Aufträge `work/welle10.json` (12 Pakete). Nächster Schritt: Welle 10.
- 9.12.: Welle 10 integriert (Abschnitt Welle 10 Integration, Branch `w10-integration`): Zeitquelle in Schleife, Ton und Film (Karte #3472, fünf Pflichttests), Gefecht nach dem Original, Nova-Bombe, Wegnetz und Wecken, Zugleiste, Sequenzen, Kapitelskripte, `run_fight`; C1M7 und C2 offen, Sauber-Gate rot.

## ENDGAME und Abspann (#3251, #3547)

Aufgabe 10 aus `docs/autopilot.md` Abschnitt 8. Stand: Skript, Anzeige, Tests und Route sind da; der Lauf mit echtem Ton und echtem Bild ist offen (siehe unten).

**Befund (belegt, Nvidia-Stand, Basis `0x400000`)**

- Klasse `0x1d` (ENDGAME, Leveltabelle `+0x00` = 29) ist registriert: `tables_register_all_51aa30` (`0x51aa30`) ruft `table_entry_init_id1d_4ecbf0` (`0x4ecbf0`, Handler `0x4ecc50`, Daten 0x48 Byte). `fn_4edb00` sucht die Klasse des Levels in derselben 500er-Tabelle (`table_500_find_by_key_5382c0` `0x5382c0`) und findet sie. Die Annahme "nicht registriert, kein Skript" (`architektur.md` 16, Zeile Skriptklassen, und `mission/scripts/scripts.h`) war falsch und ist berichtigt.
- Der Abspann ist **kein Film**. Die Exe enthält genau drei Pfade mit ".avi" (`0x58cf10`, `0x58cf2c`, `0x58cf44`, die Intro-Filme der Videotabelle `0x58cf04`), `fmv/` der Installation hat nur diese drei. Kein Indeo-Dekoder nötig; die Annahme "Abspann ist ein Film" in `autopilot.md` ist berichtigt.
- Der Handler `0x4ecc50` (nachgebaut in `src/re/game/text_w24_8.cpp`) ist die ganze Endsequenz: Create lädt `Export/Pows/TacfighterEndSeq.pow`, `Tacfighter.pow`, `CaptureBoat.pow`, `DropshipEndSeq.pow`, `Dropship.pow`, `DS10.pow`, startet `Export/SSE/theend/endseq.SSE` (`0x584b54`, 398400 Einheiten bei 4800 je Sekunde = 83 s; Dropship01, SmallDropship01 bis 11, SmallTacFighter01 bis 04, ResearchVessel, Ds10, Tacfighter01 bis 05, Befehle `DropShipEndGameCreate`, `ETacFCreate*`, `ETacFFade`), fünf Effekte `0x2e2` an `0x57ca80` und gibt die Eingabe frei. Die Musik ist die Stufenmusik (Leveltabelle `+0x70` = 9, `Sound/Music/endgame.wav`).
- Nach der Sequenz (`0xc13`): Blende auf Schwarz in 3 s, dann Blende ein in 3 s und die Namensliste (`name_list_draw_4ed240` `0x4ed240`, Schrift 3) über einer Kreisfahrt der Kamera (`orbit_camera_update_4ed6e0` `0x4ed6e0`, Mitte `(698, 547, 1,7)`, Höhe 76, Halbmesser 76 bis 170, `0.05` rad/s). Die Liste hat 80 Gruppen zu je 97 Wörtern ab `0x57cc38` (Überschrift = Locale-Zeile 921 bis 1000, danach Nummern der 95 Namen in `g_names_57cabc` `0x57cabc`), 141 Namenszeilen. Sie scrollt mit 32 Pixeln je Sekunde, Zeilenabstand 32, Überschrift +16, Gruppenabstand +102,4; ab der Überschrift 954 wächst die Geschwindigkeit je Sekunde um 1 bis auf 3. Bei 480 Pixeln Höhe sind das rund 334 s. Danach Blende aus (1 s), Blende ein (1 s) mit dem Schlusstext (Locale-Zeile 1001, Deckkraft in 1 s auf 1), 5 s Halten, Blende aus (1 s) und `0x924` mit 1 (Sieg). Der ganze Lauf nach der Sequenz dauert rund 350 s.
- Esc (`0x934`, `input/bindings.cpp` Aktion `SkipSequence`) zählt nur in der Liste und im Schlusstext (Handler: Phase 4 und 5): Blende aus in 1 s, Liste und Text aus, `0x924` mit 1. Während der Sequenz hat Esc keine Wirkung.
- Davor und danach: Die Übersicht der Kampagne zeigt für ENDGAME die Abschnitte "Story" und "Time" von `missions/endgame/missiontext.eng` (der Text "THE END", `ui/frontend/campaign.cpp`) und startet den Einsatz ohne Besprechung (`entry_22_message_52abf0` bei `0x52b1c2` vergleicht den Namen mit `0x58caa8`, `ui/frontend/front_end.cpp`). Nach dem Sieg geht die Wurzel im Eintrag 0x18 (letzter der Leveltabelle) ins Hauptmenü (`game/flow.cpp`, `kLastCampaignLevel`). Der Weg C3M7, Nachbesprechung, Übersicht, ENDGAME, Hauptmenü war damit schon vollständig; es fehlte nur das Skript.

**Entscheidung (Abspann ohne Dekoder):** Der Abspann wird nachgebaut, nicht ersetzt: Endsequenz über den vorhandenen Sequenzabspieler (Kamera geführt), Liste und Schlusstext vom HUD gezeichnet (`ui/ingame/end_view.*`), Blenden im Skript (`game/fade.h`). "Abspann erreicht" heißt hier: die Endsequenz läuft, die Liste läuft durch, der Schlusstext steht, der Einsatz endet mit Sieg und das Hauptmenü erscheint.

**Umsetzung**

- `mission/scripts/endgame.h/.cpp`, `endgame_table.cpp`: Phasen 0, 4, 5, 6 und Schalter wie im Handler; `EndgameScroll` (Lage der Liste), `endgame_credit_rows` (sichtbare Zeilen wie `0x4ed240`), `endgame_credits_seconds` (Dauer für Läufe und Tests). Registriert als Klasse 29 (`mission/script_registry.*`).
- `mission::EndView` in `MissionStatus` (Blende, Liste, Schlusstext); das HUD zeichnet sie und hält sich sonst zurück (`ui/ingame/hud.cpp`, `end_view.cpp`). Neu am Schnittstellenrand: `ScriptHost::camera_hold` (Pose halten ohne Sperre der Eingabe und ohne Kinobalken, damit Esc frei bleibt), ScriptSignal `kSignalSkip` (Esc, vom HUD aus der Aktion `SkipSequence`), `sequence_class_table`: `DropShipEndGameCreate` legt `DropshipEndSeq.pow` an, `ETacFFade` meldet `0x1616`.
- **Abweichungen:** (1) Die Namen der Mitwirkenden stehen nur in der Exe und nicht im Repo (13.1, öffentliches Repo); die Liste zeigt die Überschriften, die Namenszeilen bleiben leer, Timing und Dauer wie im Original. (2) Nicht umgesetzt: die fünf Effekte `0x2e2` (Partikel), der Ton `0x87` an der Mitte (Eintrag 135 der Effekttabelle ist ein C1M3-Ton, die Tabelle dieses Rufs ist nicht geklärt), `ships_set_flag4` (`0x4ed6b0`) und das Verbergen der Einheiten (`0x4ed860`). Das Strike-Team steht (`UnitScripted`). (3) `ETacFFade` (Befehl 4 des Jägers, in `endseq.SSE` bei 23,5 s, 1,3 s vor dem Schnitt der Kamera bei 24,8 s) schickt `0x1616` an das HUD (`0x5b7ef0`, Zustand `0x47f8`); die Engine blendet kurz nach Schwarz und wieder auf (1,2 s und 1,0 s, vermutet, die Dauern des HUD sind nicht gelesen). (4) Zeiten mit der Tickdauer statt `frame_seconds_avg`.
- Offen: Namenszeilen (bräuchten eine Quelle außerhalb des Repos), Effekte und Ton des Abspanns, die Deutung von `0x1616`, Bild und Ton im echten Lauf prüfen.

**Prüfung:** `tests/mission/test_endgame.cpp` (Ablauf aller Phasen, Esc, Dauer, Tabelle gegen die Exe, `endseq.SSE` 83 s), `test_controller.cpp` (Registrierung), der Weg im Kampagnenablauf über `test_flow.cpp` und `test_frontend_flow.cpp`. Route: `tests/playthrough/22_ende.route` (als `gap`, bis C3M7 gespielt wird).

## Internes Menü (#3799, Handbuch 37)

- Gerüst: `re/menu.h` aus `common/`; hier `engine/app/internal_menu.*` (Einträge aus `config::setting_keys()`, dieselben Werte und Prüfungen wie der Launcher über `LauncherModel`) und der Zeichner auf `ui::Canvas` (Ebene 950 über dem Zeiger).
- Taste: `MenuKey` in `[Game]` (Auswahl F10, F9, F11, F12, F8, F7, F6, Insert, Home, Pause; Vorgabe F10), im Launcher (Reiter Controls) und im Menü selbst einstellbar, die neue Taste gilt sofort. Keine Spieltaste der Engine liegt auf diesen Tasten (`engine/input/bindings.cpp`: nur Strg+Einfg).
- Reiter wie im Launcher; Sprache hat einen eigenen Reiter. Der Reiter Saves führt `platoons/*.plt` außer `inplay.plt` und `training.plt` auf, Löschen mit zweimal Enter. Laden und Speichern gibt es nicht: die Engine hat keine Zwischenstände, Stände entstehen nur über die Spielmenüs des Front Ends.
- Öffnet nie im Hintergrundmodus, mit Skript, Aufzeichnung oder Wiederholung (`MenuMode.allowed`); solange es offen ist, steht der Einsatz und es verbraucht Tasten und Klicks.
- Original-Modus: die Engine hat keinen, das Menü hat dort nur Einstellungen (die Reiter Cheats und Developer gibt es noch nicht, Developer erscheint nur mit `--dev`).
- Bild ohne Fenster im Vordergrund: `restta_menushot --data ORDNER --background --internal-menu Controls --out NAME.png` zeichnet das Menü über das Hauptmenü.

## C2M1: Tore bedienen, Schneehügel zählen (#3251)

Belegt (Disassembly, Aufrufer geprüft) und vermutet getrennt.

### Tore

- Belegt: Die Torklasse 0xc1 (`fn_46f6c0`) antwortet auf 0x24f mit 9 für die Tortypen 3, 5 und 6 (BaseDoor und die Tore von C2M3, nicht bedienbar), sonst mit 4 (bedienbar) oder 1. 0x241 setzt "bedienbar". 0x22f kehrt um: geschlossen öffnet es (0x23b), offen sendet es 0x922 und schließt (0x23c). Der Klick läuft über `rect_click_apply_47f4d0` (Modus 5 sendet 0x22d, Modus 3 oder 4 sendet 0x22f an das Ziel, ohne Auswahl); `hover_target_update_47dce0` fragt das Ziel mit 0x24f.
- Neu in der Engine: Flag `UnitUsable` (0x400), `CommandKind::Use` (geht ans Ziel, nicht an die Auswahl, nur bei lebendem bedienbarem Ziel), Ereignis `UnitUsed` (unit = Ziel, other = erste gewählte Einheit), Linksklick in `MissionGestures::left_click` und `order use ZIEL` im Autopiloten (gleicher Weg wie der Klick).
- C2M1 (`c2m1.cpp`): `UnitUsed` auf DoorPoint1 bis 3 und das Signal `c2m1_door_use` rufen `use_door`. Tore sind erst nach dem Schmelzen des zugehörigen Hügels bedienbar (`mound_destroyed` setzt `UnitUsable`, wie 0x241). Öffnen und Schließen setzen die Torfigur (Animation Special oder Idle) und über `block_node` die Kanten der Wegknoten Door1 bis Door3 (Öffnen gibt sie nach der Laufzeit des Tores frei, Schließen sperrt sofort, 0x921 und 0x922). Ein zerstörtes Tor verliert `UnitUsable` und wird versteckt (0x23e).
- Vermutet: die Torlaufzeit von 3 s (`kC2DoorSeconds`). C2M3 hat denselben Torweg im Skript, aber keinen Spielerklick: seine Tore sind Typ 3, 5 und 6 und melden 9 (nicht bedienbar), dort ändert sich nichts.
- Prüfung: Tests in `test_c2m1.cpp` (Klick vor und nach dem Hügel, Zerstörung, Kanten im echten Wegnetz von c2m1), `test_ingame_gestures.cpp`, `test_autopilot.cpp`.

### Schneehügel

- Befund: Die Marken des Skripts (`0x573bb8`, `0x573bc4`, `0x573bd0`) stimmen mit den Platzierungszeilen überein (z 26,7, 25,0, 27,0); der Skriptabstand ist räumlich (`vec3_distance_53c990`, Grenze 5 m). Die Engine setzte jede platzierte Einheit auf `world.ground_height`; das ist das Maximum aus Höhenfeld und Strahl gegen alle Kartenobjekte und enthält das Netz des Hügels selbst: die Einheit landete 7 bis 10 m über der Marke und wurde nie gezählt.
- Behoben in `spawn_placement` (`units.cpp`): Bauwerke mit z ungleich 0 in der Platzierungszeile behalten diese Höhe (der Editor setzt sie auf den Boden an ihrer Stelle). Test: `test_units.cpp` (Zeile mit und ohne Höhe, Bug bleibt beim Boden) und der Datentest über alle 25 Einsätze (Höhe der Zeile für Bauwerke).
- Belegt im Lauf (Saat 1): Die Hügel stehen jetzt auf z 26,74, 25,40 und 27,29.

### Abnahmelauf und nächste Ursache

- `tools/restta-scripts/c2m1-sieg.txt` gewinnt C2M1 noch nicht (Saat 1, 16960 Ticks, ohne Absturz, 12 von 13 am Leben, `c2m1_hügel: 0`). Der Befehl `order use label:DoorPoint2` erreicht das Tor (Ziel 107) und meldet "nicht bedienbar", solange kein Hügel geschmolzen ist.
- Überholt: Die damals hier stehende Ursache (Flamme nimmt 4 Munition je Tick) ist behoben, siehe den Abschnitt "Flammenwerfer und Sichtlinie auf Schneehügel" darunter.

### Flammenwerfer und Sichtlinie auf Schneehügel

- Belegt (Exe nvidia): Die Flamme des Leutnants (Waffen 158 und 159) hat die Waffenklasse 0xa2 (`entry_a2_message_45f7a0`), die `kClasses` nicht kannte; es galt der Ersatz FireKind::Bullet (4 Munition je Schuss, Schuss jeden Tick). Die Klasse 0xa2 hat nie eine Abklingzeit (Zeit 1,0 und Takt 0 fest, Pushes bei `0x45fbb8` und `0x45fbb6`), Mindestabstand 1,5 (`0x45fbb1`), Kegel cos 0,5 (`0x45f8b1`), und nur Ergebnis 0 der Prüfung (`attack_check_flags_42d650`) verbraucht Munition: `frame_seconds_avg * AMMO` je Sekunde und ruft `generic_flame_emit_48f550`. Ein Fehlwurf bucht nichts. Gelesen mit `ghidra/dump.py callees:0x45f7a0`.
- Belegt (Daten): Waffe 158 hat AMMO -4, HP -15, RANGE 20, SPD 0, 5 Magazine zu 100 (500 Munition); der Schneehügel (Typ 30) HP 150, ARM 0. Das Munitionsdepot (`unit_refill_in_range_46d0d0`, Klasse 0xbe) füllt wie `tick_ammo_dumps`; es war nicht die Ursache.
- Behoben: `weapon_table.cpp` Klasse 0xa2 (`FireKind::Flame`, `CooldownRule::Never`, `kFlameConeCos`), `weapons.cpp` (Verbrauch je Sekunde, Feuern nur ohne Sperrbit). Tests: `test_weapons.cpp` (Flammenwerfer ohne Takt, Munition 500 auf 496 nach 30 Ticks, 1,5 m Mindestabstand; Klassenbytes gegen die Exe) und `test_weapons_original.cpp` (echte Daten: 4 Munition und 15 Gesundheit je Sekunde, Rüstung zuerst).
- ABWEICHUNG: Im Original schlagen die Flammenteilchen ab (`grid_cell_segment_hit_4900f0` je Nachricht 0x213, `fn_4a5280`); die Engine trifft das Ziel selbst (`apply_damage`, mit Bildzeit, daher 15 HP/s mal Faktor aus `ST_WeaponMods`) und zeichnet einen Strahl.
- Belegt (Lauf Saat 1, `--headless --ticks 17000 --speed 0`): Nach dem ersten Fix schmilzt Hügel 17 (318 Schüsse, Munition 458, also 4 je Sekunde), Hügel 14 und 63 blieben auf 150/150, der Leutnant stand bei (298,2, 854,4) mit `ziel 14`, aber `last_check` meldete `FireNoSight` (0x8) bei 15,58 m. Ursache: Der Strahl der Welt trifft das Kartenobjekt des Hügels selbst (Instanz "IceBlock3-01", Klasse "Snow Mound") bei 9,89 m, also 5,7 m vor dem Zielpunkt, und der Rest `slack` war nur der Einheitenradius (4 m).
- Belegt (Original): `fn_4a6340` meldet "sichtbar", wenn der erste Treffer im Kugelbaum ein Objekt ist, dessen Eigner (Knoten +0xc8) das Ziel ist; `entry_eb_message_494d30` (Nachricht 1) setzt `+0xc8` der Karteninstanz des Hügels (Name aus `0x58d190`) auf die Einheit. Das eigene Kartenobjekt versperrt dem Ziel also nie.
- Behoben: `World::raycast(..., skip_instance)` übergeht eine Instanz; `own_ray_test_for` (`projectiles.cpp`) übergeht die nächste Instanz der Klasse `StructureWithoutModel::map_object` zur Lage des Ziels; `WeaponSystem::sight_blocked` nimmt sie für Ziele mit Grund `MapObject` (Hügel, Fass, Ei). Test: `test_weapons.cpp` "Sichtlinie auf den Schneehügel". Aufrufer: `sight_blocked` aus `fire()` und der Zielwahl, `World::raycast` aus `ray_test_for` und dem Kameraklick (Standardwert -1, unverändert).
- Ergebnis Lauf Saat 1: `c2m1_hügel: 3` (alle drei geschmolzen), `c2m1_zustand: 2`, `c2m1_welle: 3`, `c2m1_tore: 0 0 2 0 (bedienbar 1 1 1)`, 12 von 13 am Leben.
- Überholt: Die damals hier vermutete Ursache (Wegnetz oder Formation) ist geklärt, siehe den nächsten Abschnitt.

### Haupttor, Wandtest mit Kostenklasse, Marsch und Rückweg

- Belegt (Skriptfehler): `order move` ohne Formation behält den Abstand jedes Soldaten zum Leutnant (wie `Prog_0` im Original). Das Skript wiederholte den Befehl, solange der Schwerpunkt noch nicht stimmte; Nachzügler bekamen so ihren eigenen Platz als Ziel. Jetzt Formation 0 und Warten auf `team` mit `in_bewegung: 0`.
- Belegt (Haupttor): Die Kante SS3 (Knoten 1048) nach "D" (1564) ist in der Datei gesperrt. `SSC2M1INIT` (`0x509190`) gibt sie dem Tor per Nachricht `0x23d` mit (`0x5031b0`), `0x46f500` gibt sie am Ende des Öffnens frei, `0x46f3c0` sperrt sie beim Schließen. Behoben in `c2m1.cpp` (`block_main_link`).
- Belegt (Haupttor): Die Verbindungen durch das Tor haben Kostenklasse 4. Das Original setzt Bishop in Zustand 2 auf Klasse 4 (`0x4cc63a`) und bei der Rückkehr auf 1 (`0x4cc88d`). Behoben in `c2m1.cpp` (`cost_class`).
- Belegt (Engine): Bishop und fünf Soldaten blieben auf dem Marsch zum Tor bei (471, 1067) stehen. Ein Nachbar schob sie über eine Kante der Klasse 2 in die Region von Knoten 1435, deren Verbindungen alle Klasse 2 haben; die Neusuche mit Klasse 1 findet von dort keinen Weg und löscht den Auftrag. Im Original geht jeder Schritt durch den Wandtest `fn_49fc60` (`0x49fc60`) mit der Kostenklasse der Route (+0x38); `fn_49ed70` (`0x49ed70`) behandelt eine Kante als Wand, wenn Bits 22..25 ihres Flagworts darüber liegen. Diese Bits sind die Klasse der Verbindung: beim Laden schreibt `0x48a240` den Wert `Kante+8 << 22` ins Flagwort, zur Laufzeit `link_set_bits22_488330` (`0x488330`). Der Schub der Nachbarn wird im Original vor dem Wandtest addiert (Kopf von `move.cpp`), er läuft also mit hindurch.
- Behoben: `MovementSystem::keep_cost_class` (`move.cpp`) hält die Einheit nach Fahrt und Schub an solchen Kanten zurück (Gleiten entlang der Kante). Test: `test_move.cpp`, "eine Kante über der Kostenklasse ist Wand".
- ABWEICHUNG: Die Engine prüft nur die Kante zur direkten Nachbarregion, nicht den ganzen Wandtest mit Radius; die Wahl der Formationsplätze (`fit_slots`) kennt die Kostenklasse weiter nicht.
- Belegt (Lauf `c2m1-sieg.txt`, Saat 1, `--speed 0 --ticks 120000`): Das Team erreicht das Tor, Bishop geht in die Basis (`c2m1_zustand: 3`), beide Wellen und Countdowns laufen, Bishop kehrt zurück, `c2m1_zustand: 5`, die Rückholzone RZone ist aktiv und mit `order move 282.4,131.3` im Wegnetz erreichbar.
- Belegt (Rückweg im Gefecht, Saat 1): Das Skript kämpft jetzt (Raketen auf den Tanker, Typ 25, ab 110 m, alle ab 65 m; Gegner unter 30 m greift der Zug an; der Leutnant folgt hinten mit dem Flammenwerfer). Am Ende lebt der Leutnant (26 von 139), tot sind 91 und 92, der Zug steht bei (370, 347) an der Brücke B2 und greift den Tanker 172 an, der Leutnant ist Soldat 90 nach (507, 250) gefolgt, `ruf_frei: nein`. Mit eigener Granate auf nahe Tanker tötet sich der Leutnant selbst (Schaden Typ 80, 13,4 m).
- Belegt (Zeitgrenze): Ab Zustand 5 zählt je Brücke eine Uhr, solange ihr Tanker lebt; B1 sperrt bei 193 s (Tanker `tankers_[1]`, Start (716, 573)), B2 bei 253 s (`tankers_[0]`, Start (394, 329)), `c2m1.cpp` und `c2m1_table.cpp`. Ein Lauf mit Tankerfokus erst ab 45 m und ohne Folgen von Soldat 90 endet mit lebendem Leutnant (91 von 139) und "kein Weg von Knoten 832 (B2) nach 1735". Der kürzere Weg über das zerstörte Tor 1 und B1 kostet am Tor sieben Soldaten (Typ 26 und 17) und kommt nicht weiter.
- Vermutet (nächste Ursache): Skriptführung (ein Engine-Fehler ist nicht belegt). Einheit 172 ist der Tanker an B2, und B2 war gesperrt, weil er über 253 s lebte. Er muss also früh sterben, und der Leutnant darf keinem folgen, der vom Weg abbiegt. Die Tankerwerte (Waffe 193, Reichweite 50) sind nicht gegen das Original geprüft; Ruf und Einschiffen bleiben ungeprüft.
- Belegt (Probe 10.12., Saat 1, nicht im Skript übernommen): Schickt man ab Zustand 5 nur die Soldaten 90 und 92 bis 100 mit `order attack unit:172` los und lässt den Leutnant (89) hinten, stirbt der Tanker durch eine Rakete (Verluste 92 und 97). Auf dem anschließenden Rückweg stirbt der Leutnant an Plasma-Bugs (Typ 17, Einheit 144). Nächster Schritt: vor dem Marsch die Plasma-Bugs am Weg gezielt ausschalten.

## Pflichtausrüstung beim Einsatzstart (#3251)

Das Original ergänzt beim Einsatzstart nichts: `entry_limits_ok_529300` hat nur den Aufrufer `entry_28_message_528870` (sperrt LaunchTeam im Platoon Setup), `autoselect_squad_521ae0` nur `entry_2b_message_520b60` (Knopf AutoSelect). `game::complete_mandatory` läuft darum nur, wenn etwas fehlt (Läufe ohne Menü), und benutzt die Pflichtschritte von AutoSelect: Stückzahl wird erfüllt, Spezialisten kommen aus dem Zug, Träger werden bei Bedarf vorher aufgefüllt. ABWEICHUNG: Eine Nova-Bombe aus dem Technikplatz steht in der Einheit in einem Waffenplatz (`game::runtime_weapons`), weil Laufzeiteinheiten keine Technikplätze haben.

## Gutschrift für die Nachbesprechung (#3251)

Das Original führt je Einheit einen Block aus 8 Zählern (+0x158), den die Nachricht 0x235 füllt und `unit_copy_block_158_4f2640` am Einsatzende nach 0x5b7bdc kopiert. Die Engine führt Wanzenlöcher, Fänge und Erfahrung in `Unit::credit` und reicht sie mit den Abschüssen über `MissionResult` weiter.

- Abschuss (`send_235_42df10`): Erfahrung ist die Spalte "Experience Value" des Opfers, abgeschnitten. Ein Wanzenloch (Typ 0x22) zählt als Loch, nicht als Abschuss. Scharfschützengewehr gegen Brain Bug fest 250, Zwillingsgeschütze 0xc6 und 0xc7 ein Zehntel.
- Fang (`entry_d9_message_4526a0`, Nachricht 0x428, gesendet bei der Anforderung der Rückholung): ein Gefangener und 40 oder 20 Erfahrung nach `id_value_453770`, einmal je Netz.
- ABWEICHUNG: Gutschrift nur für Opfer der Partei Computer, wie die Zählung der Abschüsse.
- Nicht nachgebaut: die festen Erfahrungsbeträge über `send_235_field_cc_4f0c50` (Aufrufer 0x4c45f0: 100, 0x45ee40: 25, 0x418ed0), weitere Sender (0x450da0, 0x4a98f0) und die Übergabe des Blocks beim Ersetzen einer Einheit (0x4201d0). Auch die Umleitung eines Schützen vom Typ 0xc2 auf dessen Besitzer (0x42df10) fehlt.

## Heilen und Reparatur (#3251)

Nvidia-Stand. Belegt:

- Angebot: `slot_flags_collect_4acf70` bildet je Typ die Maske +0xdc4 (Bit = Index des Sonderbefehls). Sanitäter (Typ 120/121) `0x81` (Heal, Medevac), Combat Engineer (116/117) `0x242` (Repair, LayMines, DetonateMines).
- Befehl: Klick im Zeigermodus 9 bzw. 10 schickt `0x270` bzw. `0x271` (`rect_click_apply_47f4d0`). `entry_c8_message_413930` (Klasse 200, nur Typ 120/121) legt den Auftrag `0xe` an, `entry_d5_message_40b930` (Klasse 213) den Auftrag `0xf`, beide mit Reichweite 5.0. Ziele ohne Bedarf nimmt `list_1f0_add_if_42c9c0` nicht an; weitere Ziele hängen sich während der Behandlung an die Liste +0x1f0.
- Wirkung (`unit_command_update_424f70`): bis auf unter 5 m in der Ebene (`0x4230e0`) herangehen, zum Ziel drehen, Gesundheit +0x84 um 10 je Sekunde (`0x55c3ec`, `0x4231c0`) bzw. Panzerung +0x80 um 5 je Sekunde (`0x55c344`, `0x423120`) bis zum Höchstwert, dann das nächste Ziel. Verbraucht wird nichts. Beide Zustände (`0x13`, `0x12`) zeigen Animation 37 `medicheal` (`unit_anim_state_update_4213a0`).

Engine: `game/specialists.h` (`SpecialistSystem`, Phase C nach den Waffen) liest `SpecialCommand` mit Heal oder Repair und gibt den Auftrag an die passenden Einheiten der Auswahl (dass `send_125_49ab80` an die ganze Auswahl geht, ist **vermutet**). Das Herangehen macht `MovementSystem`, während der Behandlung schießt die Einheit nicht. HUD-Angebot je Typ in `MissionSystems`, ohne Route `order heal ZIEL` und `order repair ZIEL`. Nur eigene Soldaten und Fahrzeuge sind Ziele (**vermutet**, Zeiger `healno`).

C2M2 und C2M4: Die Reparaturen der Bohrtürme und des Generators laufen im Skript, sobald der Engineer den Knoten betritt (`0x913`, dann `0x272`; `c2m2.cpp`, `c2m4.cpp`), nicht über den Befehl Repair.

Nicht gebaut: Medevac und Minen (nicht angeboten), das Heilen aller Verwundeten per Rahmen (`screen_rect_select_47fe40`), der Medkit-Gegenstand (Nachricht `0x27a`, Technik 208/209).

## C3M4: Kampf der Consorts (#3251)

Nvidia-Stand. Belegt: Die Consorts kämpfen gegeneinander, der Trupp sieht zu. Das Ziel des Kampfs heißt "Watch the Consort battle (Avoid killing Consorts)" (Zeile 861 = `0x35d`); sterben alle, ist der Einsatz verloren (`0x35f`).

- Nachricht `0x332` setzt am Bug Bit 4 in `+0x5c`; damit nimmt `candidate_valid_43e5d0` (`0x43e5d0`) jeden anderen Consort als Ziel, auch den der eigenen Partei. Engine: `Unit::targets_consorts` und `units::hostile`, gelesen von Bug-KI und Waffen.
- Wellen (`0x4df120`, `0x4dea70`, Größen `0x57820c` = 3, 3, 4, höchstens vier Kämpfer): Sie laufen zu den vier Knoten `Battle` (`0x578bac`), alle 10 s zu einem zufälligen (`0x4ded30`). Ab 2 s danach gilt das Bit nur bis 50 m um (620, 628.6, 0) (`0x4dedd0`). Stirbt ein Kämpfer, rückt die nächste Welle nach.
- Auto-Feuer: Die Zielwahl des Trupps (`target_find_nearest_423260`) hat keine Ausnahme für Consorts, daran ist nichts geändert. Die Knoten `SS3`, an denen der Kampf beginnt, liegen am Rand, rund 190 bis 390 m von der Arena. Zuschauer-Consorts in Reichweite des Trupps trifft sein Feuer (**vermutet** auch im Original).
- Offen: im Spiel nicht gelaufen. Die Werte des Siegers (dreifaches Leben, halbe Sicht, `0x4dee50`) fehlen. Die Engine gibt Bugs 15 m Sicht, Kämpfer an verschiedenen Knoten finden sich darum oft erst beim Wechsel.
