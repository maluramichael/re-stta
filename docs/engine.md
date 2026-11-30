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
| 7 | Rest: alle Einsätze, Spielstände, Briefings, Videos | Kampagne spielbar |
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

Argumente von `restta`: `--frames N` (nach N Bildern beenden), `--data ORDNER` (sonst Ordner der Exe, dann `RESTTA_DATA`, dann Arbeitsverzeichnis), `--fullscreen`, `--background` (ohne Fokus), `--tone` (0,5 s Sinus 440 Hz), `--nosound`, `--debug` (jedes Ereignis ins Log).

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
- Je Subsystem eine Spezifikation liegt in `docs/engine/` (neun Dateien), die gemeinsamen Schnittstellen-Header und der Wellenplan in `docs/engine/architektur.md`.
- Spielcursor: Das Fenster zeigt den Windows-Pfeil; das Original versteckt ihn (`main_wndproc` `0x4021b0`, `SetCursor(nullptr)`) und zeichnet einen eigenen. Gehört zur Oberfläche (Meilenstein 3).

## Architektur und Wellen (30.11.)

`docs/engine/architektur.md`: Modulkarte, Abhängigkeiten, Ablauf eines Ticks, Besitz von Zustand, Namens- und Fehlerregeln, Auflösung der Widersprüche zwischen den neun Spezifikationen in `docs/engine/`, offene Entscheidungen für den Auftraggeber und der Wellenplan (Welle 2 mit 16, Welle 3 mit 14 Paketen).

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

## Stand

- 30.11.: Branch und Plan angelegt.
- 30.11.: Meilenstein 0 fertig: `restta.exe` (Fenster 640x480, WGL-Kontext, 30-Hz-Schleife, `restta.log`, Spielordner erkannt, `--frames N` beendet ohne Eingabe). Build-Rechner: OpenGL 4.6, 60 Bilder, Exit 0. XP-Testrechner: GeForce 7800 GTX, OpenGL 2.1.2, 90 Bilder. `check_xp.py`: XP ok.
- 30.11.: Grundlage (Abschnitt oben): Kern, Plattformschicht mit Eingabe, Ton und Vollbild, SDL2-Backend, Testrahmen `restta_tests`, Linux-Build von Kern und Tests in WSL.
- 30.11.: Spezifikationen der neun Subsysteme (`docs/engine/*.md`), Architektur und Wellenplan (`docs/engine/architektur.md`), gemeinsame Schnittstellen-Header, CMake je Modulordner. Geprüft: Build ohne Warnung, `restta_tests` 31 ok mit `RESTTA_DATA` (26 ok, 5 übersprungen ohne), `check_xp.py` XP ok für `restta.exe` und `restta_tests.exe`, `restta.exe --frames 20 --background` Exit 0. Nächster Schritt: Welle 2. Offen: Methodik-Dokument `docs/methodik.md` (Wunsch, Meilenstein 9, Paket `w4-methodik`).
- 30.11.: Welle 2 integriert: alle 16 Pakete fertig (Abschnitt Welle 2). Voller Build ohne Warnung, `restta_tests` 336 ok mit `RESTTA_DATA` (312 ok, 24 übersprungen ohne), Linux 327 ok, `check_xp.py` XP ok, `restta.exe --frames 60 --background` Exit 0. Nächster Schritt: Architektur-Schritt für Welle 3 (Befunde eintragen, Nahtstellen festlegen).
- 30.11.: Vorbereitung Welle 3 (Abschnitt oben): Nahtstellen geschlossen, Entscheidungen eingearbeitet, Aufträge `work/welle3.json`. Nächster Schritt: Welle 3.
