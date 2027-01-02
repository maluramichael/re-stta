# Eigene STTA-Engine (#3251): Grundlage: Module, Plattformschicht, Bauen und testen

Teil von [docs/engine.md](../engine.md).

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
- Dateisystem (native Pfade, nur für `core/files`): `path_kind`, `file_exists`, `list_dir`, `make_dir`, `remove_file`, `remove_dir`, `exe_dir`, `current_dir`. Bis auf `current_dir` sind das Weiterleitungen auf anvils `re/file.h` (RST-7953). Kein `std::filesystem`: dessen Teil in der statischen MSVC-Laufzeit braucht vermutlich Vista-Funktionen (nicht geprüft, darum gemieden).
- Eingabe: `Window::pump` holt die Systemnachrichten, `Window::poll_event` liefert `Event` (`Quit`, `KeyDown`/`KeyUp` mit `repeat`, `Text` mit Unicode-Codepoint, `MouseMove`, `MouseDown`/`MouseUp`, `MouseWheel` in Rasten, `FocusGained`/`FocusLost`, `Resized`). `Window::input()` hält den Zustand (`InputState`: 256 Tasten, Maustasten, Position, Fokus; bei Fokusverlust ist alles losgelassen).
- Tastencodes `Key`: Werte der PC-Scancodes Satz 1 mit `0x80` für erweiterte Tasten, also wie DirectInput `DIK_*`. Grund: Das Original liest die Tastatur als 256-Byte-Zustand per `GetDeviceState(256, ...)` (`input_read_devices` `0x532e30`, `docs/eingabe.md`), Belegungen aus dem Original passen damit ohne Umrechnung. Maustasten als Bits wie im Gerätefeld des Originals (1 links, 2 rechts, 4 Mitte, `docs/eingabe.md`).
- Fenster: `WindowConfig` (640x480 wie das Front End, `game_init` `0x401e70`; `fullscreen`; `activate = false` öffnet ohne Fokus für Testläufe), `set_fullscreen` (Win32: Moduswechsel per `ChangeDisplaySettingsA`, sonst randloses Fenster über den ganzen Bildschirm; beim Wegschalten Desktop-Modus zurück; SDL2: immer randlos), `set_vsync`, `size`, `gl_info`, `gl_proc` (Funktionen über OpenGL 1.1).
- Ton: `AudioDevice::open(AudioSpec, AudioCallback)`: int16 verschränkt, Rückruf im Ton-Thread. `audio.cpp` nutzt anvil: Windows über DirectSound (`re/win32/audio_output.h`, vier Puffer zu 1024 Frames voraus), sonst SDL2 (`re/sdl/audio_output.h`). Nur Stereo. Kein Gerät ist kein Fehler: ohne Gerät und im Hintergrundmodus läuft der Rückruf im Takt der Uhr weiter, das Spiel bleibt stumm.
- Einstieg: Das Backend definiert `WinMain` bzw. `main` und ruft `restta_main(argc, argv)`.

Backends: `win32_system.cpp` (Zeit, Dateien) bzw. `posix.cpp` gehören zu `restta_core`; `win32.cpp` bzw. `sdl2.cpp` (nur außerhalb von Windows) und `audio.cpp` gehören nur zu `restta`. `sdl2.cpp` ist eine dünne Klasse über `re::sdl::Window` aus anvil. `input_state.cpp` ist für alle gleich. Win32 nutzt nur Funktionen, die es unter XP SP3 gibt.

### Bauen und testen

```sh
# Windows (Build-Rechner)
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta_tests
RESTTA_DATA="<game folder>" build/Release/restta_tests.exe     # ohne RESTTA_DATA werden die Datentests übersprungen
uv run --no-project python -I tools/xp_check.py build/Release/restta.exe
uv run --no-project python -I tools/xp_check.py build/Release/restta_tests.exe
cp build/Release/restta.exe "<game folder>/" && "<game folder>/restta.exe" --frames 60 --background

# Linux (WSL Ubuntu-24.04): außerhalb von Windows bindet die Wurzel-CMakeLists nur engine/ ein
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release && cmake --build build/linux -j8
RESTTA_DATA="<game folder>" build/linux/restta_tests
```

Argumente von `restta`: `--frames N` (nach N Bildern beenden), `--data ORDNER` (sonst Ordner der Exe, dann `RESTTA_DATA`, dann Arbeitsverzeichnis), `--fullscreen`, `--background` (ohne Fokus), `--tone` (0,5 s Sinus 440 Hz), `--nosound`, `--debug` (jedes Ereignis ins Log). Später dazugekommen (vollständige Liste im Kopf von `engine/app/command_line.h`): `--settings`, `--click`, `--key`, `--shot` (Welle 4 und 5), `--script DATEI` und `--debug-dir ORDNER` (Abschnitt Debug-Schnittstelle, 3.12.), `--mission NAME` (direkt in den Einsatz NAME der Leveltabelle, Front End und Filme entfallen; unbekannter Name: Exit-Code 1) und `--seed N` (Saat jedes Einsatzes, ohne Schalter die Uhrzeit; Logzeile "Zufall: Saat N"), beide seit Welle 6.

Testrahmen `engine/tests/test.h`: `TEST("name") { CHECK(...); CHECK_EQ(a, b); CHECK_NEAR(a, b, eps); REQUIRE(...); }`, `SKIP("grund")`, `test::data_dir()` (aus `RESTTA_DATA`, leer ohne), `test::temp_dir("name")` (frischer Ordner unter `restta_tests_<zeit>` im Temp-Verzeichnis, je Lauf eigener Ordner, am Ende gelöscht). Jede `.cpp` in `engine/tests/` wird automatisch Teil von `restta_tests`; ein Argument filtert nach Teil des Testnamens. Die Datentests prüfen gegen die Installation: `units/st_promote.txt` (56 Zahlen, `0x4aff40`), `units/st_db_attr.txt` (Kopfzeile mit `//`, Typen ab 0 fortlaufend, alle Felder Zahlen), `Locale/LocaleData.eng` (`[LocaleStrings]`, Schlüssel ab `line0` fortlaufend), Prüfsumme aller `platoons/*.plt` (`0x403550`, Bytes ohne Vorzeichen addiert wie im Referenz-Build `src/re/game/checksum.h`).

Befund beim Testen: `units/st_db_attr.txt` enthält Werte wie `2684420160`, die nicht in int32 passen (vermutlich Bitmasken der Beziehungsspalten, nicht verifiziert). Der Lader `0x4b0980` liest per `sscanf` mit dem Format bei `0x56b428`; welches Format diese Spalten haben und was dabei herauskommt, muss der Agent für die Einheitenwerte am Format-String belegen. `text::parse_u32` und `text::parse_i64` liegen bereit.

### Stand der Prüfung (30.11.)

- Windows: `restta` und `restta_tests` bauen ohne Warnung (`/W4`). `restta_tests`: 28 ok mit `RESTTA_DATA`, ohne 23 ok und 5 übersprungen. `xp_check.py`: beide "XP ok". Lauf in `<game folder>` mit `--frames 60 --background`: Exit 0, Log mit Spielordner, OpenGL 4.6 (RTX 3090), `glCreateShader` vorhanden, `waveOut` 22050 Hz offen, 60 Bilder.
- Linux (WSL Ubuntu-24.04, g++ 13.3, CMake 3.28): `restta_core` und `restta_tests` bauen ohne Warnung (`-Wall -Wextra`), 28 ok mit `RESTTA_DATA=<game folder>`. Die Suche ohne Groß-/Kleinschreibung prüft der Test im Temp-Ordner (`/tmp`, ext4); `/mnt/d` ist DrvFs und taugt dafür nicht.
- `restta` unter Linux: SDL2 fehlt in WSL, CMake baut dann nur Kern und Tests und warnt mit den Paketnamen. Einmalig nötig: `sudo apt install libsdl2-dev libgl-dev` (OpenGL-Kopf und `libGL.so` sind schon da). Geprüft ohne Installation: `sdl2.cpp` und `main.cpp` mit den Köpfen aus dem heruntergeladenen und nur entpackten Paket `libsdl2-dev` 2.30.0 übersetzt (ohne Warnung) und gegen `restta_core` gelinkt; offen bleiben dabei nur SDL- und GL-Symbole. Gelaufen ist `restta` unter Linux noch nicht.
- macOS: gebaut und gelaufen seit 15.12.2026, siehe [../macos.md](../macos.md). `posix.cpp` hat den macOS-Zweig (`_NSGetExecutablePath`), Gleitkomma liest `text` per `strtod`, weil ältere libc++ kein `from_chars` für `float` kennen. Paket: `brew install sdl2`.

### Offen

- Vollbild auf dem Build-Rechner und XP-Testrechner nicht ausprobiert (Moduswechsel am Arbeitsplatz vermieden).
- `--tone` nicht angehört; belegt ist der Ton-Weg bis zum geöffneten Gerät, die Erzeugung durch den Test `tone: Sinus mit richtiger Frequenz`.
- Lauf auf dem XP-Testrechner mit der neuen Grundlage steht aus (Win32-Teile nur mit XP-API, `xp_check.py` passt).
- Je Subsystem eine Spezifikation liegt in `docs/engine/` (zehn Dateien), die gemeinsamen Schnittstellen-Header und der Wellenplan in `docs/engine/architektur.md`.
- Spielcursor: Das Fenster zeigt den Windows-Pfeil; das Original versteckt ihn (`main_wndproc` `0x4021b0`, `SetCursor(nullptr)`) und zeichnet einen eigenen. Gehört zur Oberfläche (Meilenstein 3).
