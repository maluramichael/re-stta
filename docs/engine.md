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

## Stand

- 30.11.: Branch und Plan angelegt.
- 30.11.: Meilenstein 0 fertig: `restta.exe` (Fenster 640x480, WGL-Kontext, 30-Hz-Schleife, `restta.log`, Spielordner erkannt, `--frames N` beendet ohne Eingabe). Build-Rechner: OpenGL 4.6, 60 Bilder, Exit 0. XP-Testrechner: GeForce 7800 GTX, OpenGL 2.1.2, 90 Bilder. `check_xp.py`: XP ok.
- 30.11.: Grundlage (Abschnitt oben): Kern, Plattformschicht mit Eingabe, Ton und Vollbild, SDL2-Backend, Testrahmen `restta_tests`, Linux-Build von Kern und Tests in WSL.
- 30.11.: Spezifikationen der neun Subsysteme (`docs/engine/*.md`), Architektur und Wellenplan (`docs/engine/architektur.md`), gemeinsame Schnittstellen-Header, CMake je Modulordner. Geprüft: Build ohne Warnung, `restta_tests` 31 ok mit `RESTTA_DATA` (26 ok, 5 übersprungen ohne), `check_xp.py` XP ok für `restta.exe` und `restta_tests.exe`, `restta.exe --frames 20 --background` Exit 0. Nächster Schritt: Welle 2. Offen: Methodik-Dokument `docs/methodik.md` (Wunsch, Meilenstein 9, Paket `w4-methodik`).
