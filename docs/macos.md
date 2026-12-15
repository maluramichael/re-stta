# macOS (Apple Silicon): nativer Build der Engine (#3329)

Stand 15.12.2026. `restta` (die eigene Engine, `engine/`) läuft nativ auf macOS arm64, ohne Wine oder eine andere Kompatibilitätsschicht. Der Hook-Nachbau (`src/`, `stta.exe`, `stta-re.dll`) ist 32-Bit-x86 mit Windows-Adresslayout und läuft dort nicht, er wird für den Mac nicht gebraucht.

## Bauen, installieren, starten

```sh
brew install cmake sdl2
sh tools/install_mac.sh --data <benutzer@rechner:/pfad/zum/Spielordner/> ~/Games/stta
cd ~/Games/stta && ./restta
```

- Außerhalb von Windows bindet die Wurzel-`CMakeLists.txt` nur `engine/` ein. `tools/install_mac.sh` baut `build-mac/` (ignoriert über `build-*/`), kopiert Daten ohne Exes, DLLs und Abbilder und legt `restta` daneben. Die Spieldaten (Nvidia-Stand, rund 550 MB) bleiben außerhalb des Repos.
- Ohne Signatur: Der Build läuft aus dem Terminal. App-Bundle in `/Applications` und Icons sind ein zweiter Schritt (eigene Karte).
- Nützliche Schalter (alle: `engine/app/switch_table.cpp`): `-skipintro`, `--mission C1M1A`, `--res 1280x720 --mode window`, `--background` (unsichtbar, ohne Ton, ohne Fokus), `--nosound`, `--script DATEI`, `--shot BILD`, `--speed 0`.
- Log: `restta.log` neben der Exe.
- Startfenster (15.12.2026): Ohne `--res` und mit der Vorgabe 640x480 in `restta.ini` startet das Fenster im größten ganzen Vielfachen von 640x480, das samt Rahmen auf die Arbeitsfläche passt (`platform::fitting_scale`, auf dem Mac `re::sdl::Window::fitting_scale` aus anvil; auf dem Test-Mac Faktor 2, 1280x960 Punkte). `--res` und jede andere Größe in `restta.ini` gewinnen; eine ausdrückliche Größe 640x480 geht nur über `--res 640x480`. Nur dieser Lauf, gespeichert wird nichts. Nicht im Hintergrund, kopflos, im Schaufenster, mit Skript, Aufzeichnung oder Wiederholung. Windows: `fitting_scale` liefert dort 1, das Fenster bleibt wie eingestellt (DPI-Rechnung offen). Logik und Test: `auto_start_size` in `engine/app/display_control.h`. Die Oberfläche im Einsatz skaliert bei größerem Fenster noch nicht mit (Funktion "Interface scales with the window" offen, `docs/engine-progress.md`).

## Plattformschicht

- Fenster, GL-Kontext, Eingabe: `engine/platform/sdl2.cpp` (SDL2 über Homebrew `sdl2`, das ist `sdl2-compat` auf SDL3). OpenGL 2.1 / GLSL 1.20 über Apples Metal-GL (`2.1 Metal - 90.5`, Apple M5 Max).
- Ton: `re::sdl::AudioOutput` aus `anvil::sdl` (anvil v0.1.0, `ANVIL_SDL` in `cmake/anvil.cmake` außerhalb von Windows). Stereo ohne SDL-Umwandlung; ohne Gerät oder mit `RESTTA_BACKGROUND` rendert ein Thread stumm im Takt der Uhr weiter. Für stumme Testläufe zusätzlich `SDL_AUDIODRIVER=dummy`.
- `anvil::sdl::Window` passt nicht zur Engine: Es zeigt ein fertiges ARGB-Bild über `SDL_Renderer`, die Engine zeichnet selbst mit OpenGL und braucht Rohbewegung, Anzeigemodi und Mausfang. Fenster und Eingabe bleiben darum in `sdl2.cpp`.

## Gefundene und behobene Fehler (Mac, libc++, Apple-GL)

- `MissionRuntime::compact` (`engine/app/mission_scene.h`) verschob jeden Eintrag auf sich selbst. Ein selbstzugewiesenes `std::function` ist in libc++ danach leer, in der MSVC-Bibliothek nicht. Folge auf dem Mac: Nach der ersten Phase waren alle Einhänger der Einsatzphasen weg, im Einsatz bewegte sich nichts und es gab keine Einheiten im Bild. Der Test `app: Laufzeitzustand des Einsatzes` fand es.
- Unscharfe Ränder (`GlBorderBlur`): Apples GL stürzt in `glCopyTexSubImage2D` ab, wenn die Zieltextur `GL_GENERATE_MIPMAP` trägt (Absturz bei jedem Fenster mit Rändern, also bei der Vorgabe `--borders blur`). Auf Apple entstehen die Mip-Stufen nach dem Kopieren mit `glGenerateMipmap`. Probe: `restta_platformtest --background`.
- `test_files`: macOS-Dateisysteme trennen die Schreibung nicht, der direkte Treffer behält die Schreibung der Anfrage.

## Geprüft (15.12.2026, Apple M5 Max, macOS 26)

- `restta_tests` ohne Daten: alle bestanden. Mit `RESTTA_DATA` (Nvidia-Stand): 1875 ok, 85 übersprungen (brauchen die Original-Exe), 3 Fehler. Zwei davon (`Gefecht C1M2 am Loch 2`, `Gefecht C1M7 SS5`) schlagen auch mit dem Windows-Build vom 13.12. fehl. Der dritte (`frontend Kampagne von vorn ... Speichern und Laden nach C1M3`) ist offen: Er klickt `kSaveOk`, geschrieben wird danach noch `inplay.plt` statt `sg1.plt`. Auf dem Windows-Rechner lief derselbe Test mit dem älteren Build durch.
- Hauptmenü nach 0,2 s, Training C1M1A bis zum Sieg über `tools/restta-scripts/c1m1a-sieg.txt` (Exit 0, ohne Cheats, Endbildschirm der Auswertung).
- Plattformtest unsichtbar (`restta_platformtest --background`): Anzeigemodi, Rohbewegung, Ränder (unscharf und schwarz), Neuberechnung alle vier Bilder ok.
- Ton: Gerät, Mischer und Missionsklänge laufen mit dem Dummy-Treiber (Log `Ton:`); Hörprobe mit echtem Gerät steht aus.

## Offen

- Hörprobe, Maus und Tastatur im sichtbaren Fenster (Fokus, Mausfang, Alt+Enter), Retina-Skalierung beurteilen.
- Test `frontend Kampagne von vorn` unter macOS.
- App-Bundle, Icon, Installation nach `/Applications`.
