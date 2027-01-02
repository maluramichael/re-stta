# macOS (Apple Silicon): nativer Build der Engine (#3329)

Stand 15.12.2026. `restta` (die eigene Engine, `engine/`) läuft nativ auf macOS arm64, ohne Wine oder eine andere Kompatibilitätsschicht. Der Hook-Build (`src/`, `stta.exe`, `stta-re.dll`) ist 32-Bit-x86 mit Windows-Adresslayout und läuft dort nicht, er wird für den Mac nicht gebraucht.

## Bauen, installieren, starten

```sh
brew install cmake sdl2
sh tools/install_mac.sh --data <benutzer@rechner:/pfad/zum/Spielordner/> ~/Games/stta
cd ~/Games/stta && ./restta-launcher
```

- Außerhalb von Windows bindet die Wurzel-`CMakeLists.txt` nur `engine/` ein. `tools/install_mac.sh` baut `build-mac/` (ignoriert über `build-*/`), kopiert Daten ohne Exes, DLLs und Abbilder und legt `restta` und `restta-launcher` daneben. Die Spieldaten (Nvidia-Stand, rund 550 MB) bleiben außerhalb des Repos.
- Start über den Launcher: `./restta-launcher` findet die Spieldaten in seinem eigenen Ordner, zeigt die Einstellungen aus `restta.ini`, und Play startet das `restta` daneben. `./restta` startet das Spiel direkt.
- Ohne Signatur: Der Build läuft aus dem Terminal. App-Bundle in `/Applications` und Icons sind ein zweiter Schritt (eigene Karte).
- Nützliche Schalter (alle: `engine/app/switch_table.cpp`): `-skipintro`, `--mission C1M1A`, `--res 1280x720 --mode window`, `--background` (unsichtbar, ohne Ton, ohne Fokus), `--nosound`, `--script DATEI`, `--shot BILD`, `--speed 0`.
- Log: `restta.log` neben der Exe.
- Startfenster (15.12.2026): Ohne `--res` und mit der Vorgabe 640x480 in `restta.ini` startet das Fenster im größten ganzen Vielfachen von 640x480, das samt Rahmen auf die Arbeitsfläche passt (`platform::fitting_scale`, auf dem Mac `re::sdl::Window::fitting_scale` aus anvil; auf dem Test-Mac Faktor 2, 1280x960 Punkte). `--res` und jede andere Größe in `restta.ini` gewinnen; eine ausdrückliche Größe 640x480 geht nur über `--res 640x480`. Nur dieser Lauf, gespeichert wird nichts. Nicht im Hintergrund, kopflos, im Schaufenster, mit Skript, Aufzeichnung oder Wiederholung. Windows: `fitting_scale` liefert dort 1, das Fenster bleibt wie eingestellt (DPI-Rechnung offen). Logik und Test: `auto_start_size` in `engine/app/display_control.h`. Die Oberfläche im Einsatz skaliert bei größerem Fenster noch nicht mit (Funktion "Interface scales with the window" offen, `docs/engine-progress.md`).

## Working on the engine from a Mac session (RST-5734, 2026-12-22)

Needs `cmake`, `sdl2`, the Xcode command line tools and `uv`. `clang-format` and `clang-tidy` come through `uvx` in pinned versions.

```sh
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release
cmake --build build-mac -j 14 --target restta restta_tests

export SDL_AUDIODRIVER=dummy RESTTA_BACKGROUND=1          # no sound, no window
build-mac/restta_tests                                    # without game data, 2 s
RESTTA_DATA=~/Games/stta build-mac/restta_tests           # with game data, about 20 s; an argument filters by name
uv run --no-project python -I tools/autopilot.py --exe build-mac/restta --data ~/Games/stta --seeds 1-8 --to 02

sh tools/check.sh                                         # what the pre-push hook runs; --fix formats
uv run --no-project python -I tools/sauber.py --gate      # after check.sh, which writes compile_commands.json
```

- The autopilot plays `01_menue` and `02_c1m2` in 2 s per seed. Runs, logs and `debug_out.txt` are in `work/autopilot/saat-N/`. Two autopilots at once need two copies of the exe: `restta.log` lies next to it.
- **Tests known to fail on the Mac: none.** With game data 2203 pass and 86 are skipped (2026-12-29; they need the original exe or files that are not in the folder).
- The launcher builds as `build-mac/restta-launcher`. `build-mac/restta_tests launcher` opens it invisibly, takes a picture and starts the built `restta` through Play (RST-7159). Not tried: the visible window, mouse and keyboard by hand.
- `core.hooksPath` is an absolute path to the main checkout, so a worktree pushes with the hook of the main checkout. To try a changed hook: `git -c core.hooksPath="$PWD/.githooks" push`.

What the pre-push hook checks:

| Check | Windows | Mac | CI (Windows) |
|---|---|---|---|
| History, progress, mod interface, script marks | yes | yes | progress |
| Format, engine tests with AddressSanitizer | format only, the AddressSanitizer tests run in CI | `check.sh` (64 bit) | `check.py` |
| `sauber.py --gate` with clang-tidy | yes | yes, engine only | no |
| Lint of `.clang-tidy`, changed files | yes | yes, engine only, without the checks that give false alarms on a Mac (`TIDY_OFF` in `check.sh`) | yes |
| Duplicate type names, gallery | yes | no | yes |
| Unit tests, sim scripts and routes the changed files can break (`tools/affected.py`, needs game data) | yes | no | no |
| Tests of `src/`, setup, leak check | only for changes of `src/` (`re_tests`) | no | yes |

`.tidy-basis-posix.txt` lists the 85 old findings of that lint per file and rule, one more stops the push. Nearly all are `*optional` behind a check that clang-tidy does not follow; the CI passes the same files. Do not raise a number for new code: check the optional, or keep it in a variable. After removing old ones `sh tools/check.sh --basis` writes the list again (about 13 minutes).

After a push to `master` from a Mac look at the CI run (`gh run list -L 3`): `src/` and the setup are only compiled there.

Still needs Windows: setup and installer, the reference build in `src/` (`stta.exe`, `stta-re.dll`, `D3D.dll`), comparison with the original exe, new gallery images (`tools/shots.py` needs the Windows paths), anything about XP or the reference build's runs with dgVoodoo.

## Plattformschicht

- Fenster, GL-Kontext, Eingabe: `re::sdl::Window` aus anvil, darüber die dünne Klasse `platform::Window` in `engine/platform/sdl2.cpp` (SDL2 über Homebrew `sdl2`, das ist `sdl2-compat` auf SDL3). OpenGL 2.1 / GLSL 1.20 über Apples Metal-GL (`2.1 Metal - 90.5`, Apple M5 Max).
- Background runs (RST-5912, 2026-12-23): with `--background`, `--headless` or `RESTTA_BACKGROUND` anvil (and `display_modes` in `sdl2.cpp`) sets `SDL_HINT_MAC_BACKGROUND_APP` before SDL video starts, so the process gets no Dock icon (`lsappinfo list` shows `BackgroundOnly` instead of `Foreground`), and the window is created hidden. Before that `--background` alone showed the window. The test `platform: macOS window reaches mission C1M1A` checks the type while the run is active.
- No vsync in a background or speed run (RST-6673, `start_vsync` in `engine/app/display_control.h`, all systems; `max_fps` still limits the frame rate): with the display of the Mac switched off `restta --background` stopped in its first frames at 0 % CPU, stack `Cocoa_GL_SwapWindow` > `SDL_WaitConditionTimeoutNS` (2026-12-27). That SDL waits there for the display link of vsync is an assumption; the run with the display off was not tried again (`pmset displaysleepnow`, then `RESTTA_DATA=<game folder> build-mac/restta_tests "pause menu in a mission"`). A test that starts the game gives it 120 s and then ends it (`engine/tests/app/game_child.h`, `ChildPipe::finish(limit_ms)`).
- Ton: `re::sdl::AudioOutput` aus `anvil::sdl` (`ANVIL_SDL` in `cmake/anvil.cmake` außerhalb von Windows). Stereo ohne SDL-Umwandlung; ohne Gerät oder mit `RESTTA_BACKGROUND` rendert ein Thread stumm im Takt der Uhr weiter. Für stumme Testläufe zusätzlich `SDL_AUDIODRIVER=dummy`.
- What `platform::Window` adds to `re::sdl::Window` (RST-7955, 2027-01-02): one queue of engine events in the order of the system, and the keys. They come through `set_event_hook`, because the engine needs the position of a key (scan code, like DirectInput), and the events of anvil on SDL carry only the key of the keyboard layout. `restta_platformtest` feeds SDL events into a hidden window and checks what arrives; typed text is missing there, `SDL_PushEvent` of `sdl2-compat` crashes on it.
- Different since then: the window draws in real pixels (on a Retina screen twice as many per side, same size on the screen), a hidden window has exactly the configured pixels, exclusive full screen is borderless, the mouse is held in the whole window and not in the picture, and the showcase gets its tile.

## Gefundene und behobene Fehler (Mac, libc++, Apple-GL)

- `MissionRuntime::compact` (`engine/app/mission_scene.h`) verschob jeden Eintrag auf sich selbst. Ein selbstzugewiesenes `std::function` ist in libc++ danach leer, in der MSVC-Bibliothek nicht. Folge auf dem Mac: Nach der ersten Phase waren alle Einhänger der Einsatzphasen weg, im Einsatz bewegte sich nichts und es gab keine Einheiten im Bild. Der Test `app: Laufzeitzustand des Einsatzes` fand es.
- Unscharfe Ränder (`GlBorderBlur`): Apples GL stürzt in `glCopyTexSubImage2D` ab, wenn die Zieltextur `GL_GENERATE_MIPMAP` trägt (Absturz bei jedem Fenster mit Rändern, also bei der Vorgabe `--borders blur`). Auf Apple entstehen die Mip-Stufen nach dem Kopieren mit `glGenerateMipmap`. Probe: `restta_platformtest --background`.
- `test_files`: macOS-Dateisysteme trennen die Schreibung nicht, der direkte Treffer behält die Schreibung der Anfrage.

- Empty greeting and headings in the platoon setup, unlabelled options menu (RST-5734): not a Mac bug. The CD file lacks lines 1004 to 1077 and the engine only took them from `stta-re-locale.txt`, which neither the Mac folder nor the setup has. The engine now has its own wording (`engine/game_data/locale_own.h`, `docs/locale.md`). The autopilot stopped in `01_menue` because it waited for that greeting (typing itself always worked), and the test `frontend Kampagne von vorn` failed for the same reason.

## Checked for the platform record (RST-5471, 2026-12-22, Apple M5 Max, macOS 26.6)

- `restta_tests` with game data: 1910 ok, 0 failed, 86 skipped (original exe or files missing in the folder). `platform: macOS window reaches mission C1M1A` starts the built `restta` with an invisible window and takes a picture after the landing; recorded in `progress/engine-results-macos.json`.
- Training C1M1A to victory with `tools/restta-scripts/c1m1a-sieg.txt`, `--background --speed 8`: exit 0 in 24 s. Copy the exe to a folder of its own and point the `shot` lines there, else the script overwrites existing pictures.
- `restta_platformtest --background`: exit 0; results are in `restta_platformtest.log` next to the exe, not on the console.
- `tools/autopilot.py --seeds 1-3 --to 02`: all three seeds through.

## Geprüft (15.12.2026, Apple M5 Max, macOS 26)

- `restta_tests` ohne Daten: alle bestanden. Mit `RESTTA_DATA` (Nvidia-Stand): 1875 ok, 85 übersprungen (brauchen die Original-Exe), 3 Fehler. Zwei davon (`Gefecht C1M2 am Loch 2`, `Gefecht C1M7 SS5`) schlagen auch mit dem Windows-Build vom 13.12. fehl. Der dritte (`frontend Kampagne von vorn ... Speichern und Laden nach C1M3`, fixed with RST-5734): Er klickt `kSaveOk`, geschrieben wird danach noch `inplay.plt` statt `sg1.plt`. Auf dem Windows-Rechner lief derselbe Test mit dem älteren Build durch.
- Hauptmenü nach 0,2 s, Training C1M1A bis zum Sieg über `tools/restta-scripts/c1m1a-sieg.txt` (Exit 0, ohne Cheats, Endbildschirm der Auswertung).
- Plattformtest unsichtbar (`restta_platformtest --background`): Anzeigemodi, Rohbewegung, Ränder (unscharf und schwarz), Neuberechnung alle vier Bilder ok.
- Ton: Gerät, Mischer und Missionsklänge laufen mit dem Dummy-Treiber (Log `Ton:`); Hörprobe mit echtem Gerät steht aus.

## Offen

- Hörprobe, Maus und Tastatur im sichtbaren Fenster (Fokus, Mausfang, Alt+Enter), Retina-Skalierung beurteilen.
- App-Bundle, Icon, Installation nach `/Applications`.
