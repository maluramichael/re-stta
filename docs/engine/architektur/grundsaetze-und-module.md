# Architektur der Engine `restta` (Branch `engine`, #3251): Grundsätze, Module, Zeit, Header (1 bis 12)

Teil von [docs/engine/architektur.md](../architektur.md).

## 1. Grundsätze

1. Eine Exe `restta`, die im Ordner einer Installation liegt und deren Dateien liest. Kein Code und keine Adressen aus der Original-Exe oder -DLL, kein Image, keine Hooks.
2. Reine Logik und Formate liegen in `restta_core` und sind ohne Fenster, ohne OpenGL und ohne Spieldateien testbar. Nur `engine/platform/` kennt das Betriebssystem, nur `engine/render/gl_*.cpp` ruft OpenGL.
3. Jedes Format wird genau einmal gelesen, von genau einem Modul. Nutzer bekommen benannte Strukturen, keine Rohbytes.
4. Verhalten des Originals wird nachgebildet, wo es das Spiel ausmacht (Regeln, Zahlen, Reihenfolgen). Abstürze, fehlende Grenzprüfungen und Puffergrenzen des Originals werden behoben und als `// ABWEICHUNG:` markiert. Bewusst nachgebildete Eigenheiten tragen `// ORIGINAL:` und einen Test.
5. Plattformen: Windows XP SP3 bis 11 (Win32, Laufzeit statisch, `xp_thunks`), Linux und macOS über SDL2. OpenGL 2.1 und GLSL 1.20 sind die Obergrenze.

## 2. Modulkarte

Verzeichnis gleich Modul. Namensraum `restta::<modul>`, Unterordner bekommen einen geschachtelten Namensraum (`engine/game/units` wird `restta::game::units`). Ausnahme `core`: dessen Typen liegen direkt in `restta` bzw. in den schon vorhandenen Unternamensräumen `restta::files`, `restta::text`, `restta::log` (so hat es die Grundlage angelegt, `FixedClock`, `BinaryReader`, `vec3` liegen in `restta`).

| Modul | Inhalt | Spezifikation | darf abhängen von |
|---|---|---|---|
| `platform` | Zeit, Dateien, Fenster, Eingabe-Ereignisse, Ton-Gerät, Bildschirmmodi, Einstieg | Grundlage, E 4.2, R R9 | Betriebssystem, SDL2 |
| `core` | Log, Dateischicht, Leser, Mathematik, `FixedClock`, `FrameClock`, Task-Kern, Zeitgeber, Zufall, `Result`, `FourCC`, Zwischenbilder (`Interpolated`, `DrawTime`) | Grundlage, S 4 | `platform` (nur systemnaher Teil) |
| `data` | formatneutrale Leser: INI, CRT-Leseregeln (`data/scan.h`, einziger Leser für sscanf-Formate des Originals), POW, Längenwort-Dateien, Textdatei-Zwischenspeicher | D 4 | `core` |
| `assets` | Spielformate ohne Logik: PPM, B2D, Schrifttabelle, PDO, Schlüsselpools, Materialliste | G 4 | `core`, `data` |
| `gfx` | Texturregister (Name zu Kennung, Low-Res-Regeln), Modellbibliothek; ohne OpenGL | G 4, R 3.9 | `core`, `data`, `assets`, `render/types.h` |
| `render` | CPU-Pipeline (Ansicht, Projektion, Nebel, Clipping, Licht, Durchgänge), GL-Teil in `gl_*.cpp`, Renderer-Fassade, Anzeige, Canvas-Adapter der Oberfläche | R 4 | `core`, `assets`, `gfx`, `platform` (GL-Teil; der Nicht-GL-Teil nur den Datentyp `platform/display_mode.h`), `ui/canvas.h` (nur `render/canvas_renderer`, Abschnitt 10) |
| `audio` | WAV, MS ADPCM, sounddef, Räumlichkeit, Mischer, Musikstrom, `SoundSystem` | T 4 | `core`, `data` |
| `video` | Videotabelle der Exe (`video/video_table.h`), AVI, Filmspieler (`video/movie_player.h`, seit Welle 7, `w7-film`; seit 13.26 ohne Bild: der Indeo-5-Dekoder aus Welle 6 ist entfernt) | T 4 | `core`, `audio` |
| `input` | Takt-Abtastung, Cursor-Abbildung, Tastaturlage, Textfeld-Logik, Belegung, Kamerasteuerung, Einsatz-Eingabe | E 4 | `core`, `platform/platform.h` (nur Typen) |
| `world` | Kartendatei, Höhenfeld, Kartenobjekte, Kugelbaum, Sichtpyramide, Kamera, Terrainnetz, Welt-Fassade, Skriptsequenzen als Datei (`world/sse_file.h`, seit Welle 8) | W 4 | `core`, `data`, `assets`, `gfx`, `render` (Typen, `scene_state.h`, `projection.h`, `terrain_batch.h` und die Zeichenschnittstelle `scene_sink.h`, seit Welle 5), `input` (nur `CameraPose`, `CameraWorld` aus `input/camera_control.h`) |
| `game_data` | Spielformate mit Text: Locale, Missionstexte, `interface.txt`, Spielstand `.plt`, `UnitTypeLookup` | D 4 | `core`, `data` |
| `config` | `GameOptions`, Einstellungsdatei `restta.ini` im Spielordner (nicht beschreibbar: im Benutzerordner, 13.6), Altwerte aus der Registry nur lesend und nur, solange `restta.ini` fehlt (13.4) | D 4, S 2.4 | `core`, `data`, `platform` |
| `game` | Ablaufsteuerung (Wurzel, Blende, Übergang), `game/units` (Typen `unit_types.h`, Soldaten, Schaden, Beförderung, Exe-Tabellen der Einheiten, Typkatalog, Laufzeiteinheit `unit.h`, Zeichnen der Einheiten `unit_draw`), `game/anim`, Ereignisse des Einsatzes (`game/events.h`), Waffen und Geschosse (`game/weapons`, `game/projectiles`) | S 4, O 4 | `core`, `data`, `assets`, `game_data`, `video` (nur die Videotabelle, Wurzel), seit Welle 6: `world` (Abfragen: Bodenhöhe, Strahltest, `CameraView` als Daten), `gfx/model_library.h` und `render` nur über `render/mesh_draw.h` und `render/scene_sink.h` (nur `game/units/unit_draw` und das Zeichnen der Geschosse, wie `world/world.cpp`) |
| `nav` | Wegnetz-Datei, Navigationsnetz, Wegsuche | K 4 | `core`, `world` (nur Abfragen) |
| `ai` | Einheiten-KI (`ai/bug_ai`), Formationen | K 4 | `core`, `nav`, `game`, seit Welle 6 `world` (Abfragen, Sichtlinie) |
| `mission` | Leveltabelle, Einsatz-Task (Klasse 4, seit Welle 5), Ergebnis des Einsatzes (`mission/mission_result.h`, seit Welle 7), Abspieler der Skriptsequenzen (`mission/sequence_player.h`) und Rückholzonen (`mission/retrieval.h`, beide seit Welle 8), Startplätze des Strike-Teams (`mission/start_positions`, seit Welle 7), Missionsdateien, Einheiten des Einsatzes anlegen (`mission/units`), Befehle (`mission/commands.h`), Bewegung (`mission/move`), Wanzenlöcher (`mission/bugholes`, seit Welle 6 hier statt in `ai`, weil sie die Wanzenloch-Dateien aus `mission/bughole_file.h` lesen), Missionssteuerung und Skripte (`mission/controller`, `mission/script.h`, `mission/scripts/`), Kampagne | K 4 | `core`, `input` (nur `InputFrame`), `game_data`, `game`, `nav`, `ai`, `world` |
| `ui` | Widgets, Knöpfe, Eingabefeld, Schrift-Layout, Canvas, Bildschirme (`ui/frontend`, `ui/ingame`), Mauszeiger, HUD und Gesten der Maus im Einsatz (`ui/ingame`, seit Welle 6), Filmbildschirm 0x32 (`ui/movie_screen`, seit Welle 7; Bild und Ton über die Schnittstelle `ui::MovieOutput`, umgesetzt in `app`) | U 4 | `core`, `assets`, `input`, `render/types.h`, `game_data`, `game` (Blende `game/fade.h`, Klassen und Ergebnisse aus `game/flow.h`, Laufzeiteinheiten und Ereignisse), `mission` (Leveltabelle, Befehle, `MissionStatus`, seit Welle 7 `MissionResult`), `video` (nur die Videotabelle `video/video_table.h`, seit Welle 7) |
| `app` | Startschalter, Startablauf, Hauptschleife, Logmarken, Zusammenbau aller Dienste | S 4 | alles |

Abhängigkeiten laufen nur von unten nach oben in dieser Reihenfolge: `platform` < `core` < `data` < `assets` < `gfx` < `render`, `audio` < `video`, `input`, `game_data`, `config` < `world` < `game` < `nav` < `ai` < `mission` < `ui` < `app`. `ui` steht über `mission`, weil HUD und Taktikkarten Einsatzdaten zeigen; umgekehrt kennt `mission` die Oberfläche nur über Schnittstellen, die `ui` implementiert (`MissionSink` aus E 4.3, Dialoge). Ein Modul, das etwas von einem höheren braucht, definiert eine Schnittstelle bei sich; das höhere implementiert sie (Beispiel `UnitTypeLookup` in `game_data`, umgesetzt von `game/units`; `CameraWorld` in `input`, umgesetzt von `world`; `FrontEndHost` in `ui/frontend`, umgesetzt von `app`). Die Gesten der Maus im Einsatz (Auswahl, Rahmen, Befehl per Rechtsklick) liegen in `ui/ingame`, nicht in `input`, weil sie Einheiten und Befehle kennen müssen (`input` liegt unter `game` und `mission`); der Vorschlag `input/mission_gestures.h` aus `docs/engine.md` entfällt. Weltpunkte unter dem Mauszeiger liefert eine Schnittstelle in `ui/ingame`, die `app` mit Kamera und Welt umsetzt. Einzige Ausnahme (seit Welle 4): `render/canvas_renderer` bindet `ui/canvas.h` ein, die abstrakte Zeichenschnittstelle der Oberfläche, die selbst nur `render/types.h` braucht; so liegt der Adapter beim Renderer, wie Abschnitt 10 es vorsieht, und `ui` kennt den Renderer nicht.

Seit der Vorbereitung von Welle 9:

- `common/` (Wurzel des Repos) ist die eingebettete Kopie des gemeinsamen Codes aller Nachbauten aus dem Playbook (Handbuch 27), geholt mit `tools/sync-common.ps1`, nie im Projekt geändert (`-Check` prüft das). Die Engine bindet nur die plattformfreien Header `re/scale.h` (ganzzahlige Skalierung, `render/display`) und `re/background.h` (über `app/background.h`) ein; `re/mem_limit.h` nur Tests unter `_WIN32`. Eigener Log (`core/log.h`) und Testrahmen (`engine/tests/test.h`) bleiben, weil `re/log.h` keine Stufen und Senken hat und `RE_TEST(name)` Bezeichner statt Testnamen mit Text nimmt (alle 1400 Tests wären umzuschreiben, 13.48).
- `engine/launcher/` ist ein eigenes Windows-Programm `restta-launcher` (Dialog mit Reitern, Handbuch 11), kein Teil der Engine; darum steht sein Win32-Code dort und nicht in `engine/platform`. Seine Logik (welche Einstellung und welcher Schalter welches Bedienelement hat) liegt plattformfrei in `engine/app/launcher_model.*` und nutzt die eingefrorenen Listen `config::setting_keys()` und `app::switch_table()`.
- Speed-Modus (13.41 bis 13.43, 13.46): Zeitraffer und kopfloser Lauf in der Hauptschleife (`app/loop`, `app/tick_runner`), Aufzeichnung und Wiederholung in `app/replay`, Autopilot in `mission/autopilot`, Anzeige in `app/display_control` und `render/display`.

## 3. Ablauf eines Ticks und eines Bildes

Feste Logik-Taktung, gezeichnet wird so oft wie der Bildschirm (Begründung in Abschnitt 4). Die Hauptschleife (`app/loop.h`) holt je Durchlauf die Systemnachrichten, bestimmt mit `FixedClock` die fälligen Ticks (höchstens 5, Rest verworfen), führt jeden Tick in der Reihenfolge von `game_frame` `0x402240` aus (S 3.4) und zeichnet danach genau ein Bild, auch wenn kein Tick fällig war:

```
platform::Window::pump/poll_event --> MainLoop event sink --> input::InputSampler (sammelt bis zum nächsten Tick)
je fälligem Tick (0 bis 5):
  1 Spiel-Uhr FrameClock::begin_tick(logische Zeit)              (frame_stats_update 0x533d10)
  2 MsTimers::update  -> Msg::MsTimer an Tasks ; flush            (time_update 0x537790, timers_ms_update 0x5377d0)
  3 Phase::Input: InputSampler::end_tick -> InputFrame
       -> Eingabe-Empfänger (Bildschirm oder Einsatz) ; flush     (input_poll 0x533660)
  4 FrameTimers::update -> Msg::FrameTimer ; flush                (timers_update 0x5376d0)
  5 ohne Pause der Welt: Phase::WorldA..WorldE ; je flush         (Objektphasen 0x536ad0 .. 0x536b70)
       Einheiten, KI, Missionsskript, Effekte; nutzen FrameTime::scale;
       Sichtbares speichert seinen neuen Zustand mit Interpolated::store(tick, wert)
  6 ohne Pause: FrameClock::commit_scale                          (set_time_scale 0x536630)
einmal je Durchlauf:
  7 DrawTime { tick = zuletzt ausgeführter Tick, alpha = FixedClock::alpha(jetzt) }
    Zeichner in Ebenenreihenfolge (Welt, Effekte, HUD und Oberfläche, Blende), jeder liest
    Interpolated::at(draw_time) ; Renderer::end_frame ; flush     (views_render 0x5361e0)
  8 Window::swap (vsync), Mess-Uhr zählt das Bild; ohne vsync schläft die Schleife bis max_fps
Ton: eigener Thread der Plattform, zieht Samples aus audio::Mixer; der Spielthread schickt nur Befehle
     (Warteschlange) und liest Ende-Meldungen beim nächsten Tick ab.
```

Nach jedem Schritt prüft die Schleife `quit_requested()` und kehrt dann sofort zurück, wie das Original nach jedem Flush. Beim Laden ruft der Einsatz `MainLoop::loading_frame()` zwischen den Ladeschritten (`frame_step_402410`, Zeichner mit `alpha` 1), danach `settle_clock()` (`frame_stats_warmup` `0x533f50`), damit kein Zeitsprung und kein Nachholen entsteht.

Zwischenbilder (Entscheidung 13.2): Zustand vor und nach dem Schritt hält `restta::Interpolated<T>` (`core/interp.h`). Regeln:

- Der Besitzer ruft `store(tick, wert)` in dem Tick, in dem er den Wert bestimmt; beim ersten `store` eines Ticks wird der bisherige Wert zum Wert "vorher". Laufen in einem Durchlauf zwei Ticks, ist "vorher" der Zustand vor dem letzten Tick.
- Gezeichnet wird mit `at(draw_time)`: zwischen "vorher" und "nachher" mit `alpha`. Wurde im zuletzt ausgeführten Tick nicht gespeichert (Welt pausiert, Objekt ruht), zeichnet `at` den aktuellen Wert ohne Überblendung.
- Sprünge (Laden, Kameraschnitt, Teleport, Moduswechsel) gehen über `reset(wert)` und werden nie überblendet.
- Interpoliert werden nur Darstellungswerte: Kamera (`input::CameraPose` mit eigenem `interpolate`, Winkel über `interpolate_angle`), Positionen und Ausrichtungen von Einheiten, Effekten und Geschossen, Animationszeit. Logik, Treffertests, Eingabe und Zeitgeber sehen nur den Zustand nach dem Tick. Oberfläche und HUD bewegen sich in ganzen Ticks wie im Original.
- Wer zeichnet, bekommt `DrawTime` über `MainLoop::add_draw`; der Renderer selbst kennt `alpha` nicht, er bekommt fertige Werte.

Wo Subsysteme einhängen:

| Stelle | wer hängt ein | was passiert |
|---|---|---|
| Event-Sink | `input` | Plattform-Ereignisse sammeln (Kanten gehen zwischen zwei Ticks nicht verloren) |
| `Phase::Input` | `app` verbindet `input::InputSampler` mit dem aktiven Empfänger | Front End: `ui::UiRoot` des obersten Bildschirms; Einsatz: `input::MissionInput` und Kamera |
| `Phase::WorldA..E` | Einsatz-Task (`mission`) | A: Einheiten und Effekte bewegen, B: KI und Wegsuche, C: Kollision und Schaden, D: Missionsskript und Ziele, E: Aufräumen. Die genaue Zuordnung der Original-Phasen a bis e liefert das Objekt-Paket; bis dahin gilt diese Vorgabe |
| `add_draw` | `app` hängt der Reihe nach ein (seit Welle 5 `app::add_draw_layers`): `begin_frame`, Welt (feste Ebene `EngineMissionHost::draw_world` mit den Zeichnern des Einsatzes, `MissionHost::add_draw`), Oberfläche und HUD (`ui`), Ladebildschirm des Übergangs (`LoadingLayer`), Blende der Wurzel (`game/fade`), Mauszeiger, `end_frame`, Bildschirmfoto, Testschalter | alles über `render::Renderer` und `render::TerrainRenderer`, niemand sonst ruft GL |

Front End und Einsatz laufen nie gleichzeitig. Ihre Tasks (`0x22` und `4`) melden ihre Einhänger beim Anlegen an (`MainLoop::add_phase`, `add_draw` liefern einen Griff) und beim Beenden ab (`remove_phase`).

## 4. Zeit (Entscheidung)

Belegt (S 3.3): Das Original hat keine feste Rate. Die Schleife zeichnet so oft sie kann, getaktet nur vom Present der D3D.dll. Der Zeitfaktor der Welt ist `ms / 30` je Bild, höchstens 10 (`set_time_scale` `0x536630`), mit einem Bild Verzug.

Entscheidung (30.11., 13.2): Die Logik tickt fest mit 30 Hz (`FixedClock`, schon in der Grundlage). Gezeichnet wird so schnell wie der Bildschirm (vsync, `LoopConfig::vsync = true`; ohne vsync höchstens `max_fps`, Vorgabe 250), Kamera und Bewegungen werden zwischen den Logikschritten interpoliert (Abschnitt 3). Die Schleife hält zwei `FrameClock`: Die Spiel-Uhr bekommt die logische Zeit (n mal 1/30 s), ihre `FrameTime` nutzen Logik und Zeitgeber; die Mess-Uhr bekommt je gezeichnetem Bild die echte Zeit, nur ihre FPS-Statistik zählt (Log, Debug-Anzeige).

Begründung:

- Gleiche Weltgeschwindigkeit wie das Original: Dort summiert sich der Zeitfaktor je Sekunde zu `1000 / 30 = 33,3`, unabhängig von der Bildrate (Bildrate mal `ms/30`). Mit 30 Ticks und `scale = 33,33 / 30 = 1,111` ergibt sich genau dieselbe Summe. `scale = 1,0` ließe die Welt rund 10 % langsamer laufen. Das Abschneiden der ms auf ganze Zahlen im Original (bei 60 Bildern 16 statt 16,67 ms) wird nicht nachgebildet (`ABWEICHUNG`, in `core/frame_clock.h` vermerkt).
- Tick-Zeitgeber (Art 8) und Sprite-Animation zählen im Original Bilder, laufen dort also je nach Rechner verschieden schnell (S 3.6.5). Mit festen Ticks laufen sie immer gleich; dass das Spiel auf etwa 30 Bilder abgestimmt war, ist vermutet (Startwerte `0x3d088889` = 1/30 in `engine_init` `0x533910`).
- Tests und Vergleichsläufe werden wiederholbar: Logik hängt nur an Ticks, nie an der Bildrate.
- Flüssige Kamera auf Bildschirmen über 30 Hz ohne schnellere Logik: Zwischenbilder statt höherer Tickrate.

Zählung für Testläufe: `restta --frames N` beendet nach N gezeichneten Bildern (`LoopConfig::max_frames`), `max_ticks` nach N Ticks (Tests der Schleife). Der Kommentar "Das Spiel tickt mit 30 Hz" in `engine/main.cpp` wird mit `w3-loop` durch diese Begründung ersetzt.

## 5. Tasks und Ereignisse (Entscheidung)

Die Spezifikationen widersprechen sich: S baut alles auf dem Task-Baum mit Nachrichtennummern auf, U, O und K wollen ausdrücklich typisierte Aufrufe ohne Nummern.

Entscheidung: zwei Ebenen.

- Der Task-Kern (`core/tasks.h`) trägt nur, was das Original wirklich als Protokoll zwischen Zuständen nutzt: Anlegen, Beenden mit Ergebnis an den Elter (`ChildEnded`), Zeitgeber, Sperre, Rundruf `GraphicsReload` und die Protokolle von Blende (`0x1013` bis `0x1018`) und Übergang (`0x1113` bis `0x111a`). Tasks sind die großen Spielzustände: Wurzel `1`, Front End `0x22`, Einsatz `4`, Blende `0x3a`, Übergang `0x3b`, Demo `0xfb` (S 3.5.1). Die Nummern bleiben, weil sie im Log den Vergleich mit dem Original erlauben.
- Innerhalb eines Zustands gelten typisierte C++-Schnittstellen. Bildschirme sind keine Tasks, sondern `ui::Screen` unter einem `ui::ScreenManager`, den der Front-End-Task besitzt (`on_child_closed` statt Art 5, `UiEvent` statt Nachricht `0x823`). Einheiten, KI, Wanzenlöcher und Skripte sind Klassen mit Methoden; die alten Nummern (`0x219`, `0x283`, `0x1413` ...) stehen nur noch als Kommentar am typisierten Aufruf.

Begründung: Das Protokoll zwischen Wurzel, Front End, Einsatz, Blende und Übergang ist in S als Folge von Nachrichten belegt und testbar (Tabelle 3.7), eine Übersetzung in Methoden brächte nichts. Innerhalb der Subsysteme dagegen sind Nummern nur Ballast; dort hätten die drei Spezifikationen sonst je einen eigenen Nachrichtenbus erfunden.

Blende: eine Logik (`game/fade.h`, `FadeState`, `fade_step`, `fade_overlay_alpha`), zwei Nutzer. Der Blende-Task `0x3a` nutzt sie für Übergänge zwischen Zuständen, der `ScreenManager` für Wechsel zwischen Bildschirmen. Gezeichnet wird höchstens eine Blende je Bild, als letzte Ebene.

## 6. Besitz von Zustand

- Keine globalen Variablen außer dem Log. Alles andere gehört einem Objekt mit klarer Lebensdauer. Ausnahme seit 3.12.: das aktive Register der Debug-Schnittstelle (`debug::active()` in `core/debug_commands.h`), nur mit `--script` oder `--debug-dir` gesetzt, gehört `app::DebugConsole`.
- `app::Engine` (Welle 3, `w3-loop`) besitzt die Dienste für die ganze Laufzeit und baut sie in der Startreihenfolge von S 3.1 auf, beim Beenden umgekehrt ab: `files::FileSystem`, `config::Settings`, `game_data::LocaleTable`, `platform::Window`, `render::Renderer` (mit `gfx::TextureRegistry`), `audio::SoundSystem` (mit `platform::AudioDevice`), `input::InputSampler`, `TaskKernel`, `FrameTimers`, `MsTimers`, `FrameClock` (Spiel-Uhr und Mess-Uhr), `MainLoop`. Subsysteme bekommen Referenzen auf genau die Dienste, die sie brauchen, nie die ganze `Engine`.
- Einstellungen (Entscheidung 13.4): `config::Settings` liest beim Start `restta.ini` im Spielordner (Name als eine Konstante in `config/settings.h`). Fehlt die Datei, liest `config::legacy_registry` einmal die Werte des Originals aus der Registry (nur lesen, nie schreiben), danach schreibt `Settings` sofort `restta.ini`; ab dann ist die Registry ohne Bedeutung. Startschalter (`app/command_line.h`) überschreiben Einstellungen nur für diesen Lauf. Ist der Spielordner nicht beschreibbar (Installation unter Program Files), liegt `restta.ini` im Benutzerordner `platform::user_config_dir()` (Entscheidung 13.6, vom Auftraggeber am 2.12. bestätigt; Umsetzung `w4-zusammenbau`).
- Der Front-End-Task besitzt `ui::ScreenManager` und die Bildschirme. Er bekommt die Verwaltung als `ui::ScreenHost` über `FrontEndHost::make_screens()` (Welle 4), damit Front End und Verwaltung getrennt bauen.
- Der Einsatz-Task besitzt für einen Einsatz: `world::World`, `nav::NavMesh`, die Einheiten, `ai`-Objekte, `mission::Controller` und Skript, den Zufall (`MsvcRand`, eine Instanz je Einsatz, Saat setzbar für Vergleichsläufe) und `gfx::ModelLibrary`-Einträge. Mit dem Task endet alles davon.
- Spielstand und Zug (`game_data::PlatoonFile` und daraus `game::units::Platoon`) gehören der Wurzel, weil sie Front End und Einsatz überdauern.
- Exe-Tabellen (Abschnitt 15) sind `constexpr`-Daten ohne Zustand; wer sie braucht, bekommt sie als Parameter oder liest sie direkt.
- Threads: Spielthread und Ton-Thread. Der Ton-Thread berührt nur `audio::Mixer` (Befehle über eine Warteschlange ohne Sperren im Spielthread, Rückmeldungen über eine zweite). `files::FileSystem` ist nicht threadsicher und wird nur im Spielthread benutzt; der Ton-Thread bekommt fertig geladene Puffer.

## 7. Gemeinsame Typen und Header

Diese Header gibt es seit dem Architektur-Schritt vor Welle 2 bzw. seit der Vorbereitung von Welle 3. Sie sind übersetzbar (geprüft durch `engine/tests/test_schnittstellen.cpp`) und ihre öffentliche Schnittstelle ist eingefroren: Das umsetzende Paket schreibt die `.cpp`, darf private Teile ändern und Funktionen ergänzen, aber keine Signatur ändern. Änderungswünsche gehen in den Bericht des Pakets.

| Header | Inhalt | umgesetzt von |
|---|---|---|
| `core/result.h` | `Result<T>`, `Error`, `Status`, `Diagnostic(s)` | fertig (nur Header) |
| `core/random.h` | `MsvcRand`, rand() der MSVC-CRT, Saat setzbar | fertig (nur Header, Test vorhanden) |
| `core/fourcc.h` | `FourCC`, `fourcc`, `fourcc_at`, `fourcc_is`, `fourcc_text` (ein Typ für POW, RIFF/AVI, WAV) | fertig (nur Header, seit Welle 3) |
| `core/interp.h` | `DrawTime`, `Interpolated<T>`, `interpolate`, `interpolate_angle` (Zwischenbilder, Abschnitt 3) | fertig (nur Header, Test `tests/core/test_interp.cpp`) |
| `core/frame_clock.h` | `FrameTime`, `FpsStats`, `FrameClock`, `SubStepper` | `w2-kern` (fertig) |
| `core/tasks.h` | `Msg`, `TaskId`, `TaskClass`, `MsgArgs`, `Task`, `TaskKernel` | `w2-kern` (fertig) |
| `core/timers.h` | `FrameTimers`, `MsTimers`, `TimerFlags` | `w2-kern` (fertig) |
| `data/scan.h` | Leseregeln der Original-CRT: `scan_*`, `at_end`, `text_mode`, `Scanner` (ein sscanf-Aufruf Schritt für Schritt) | `w2-ini`, `Scanner` seit Welle 3 (fertig); `data/scan.cpp` gehört zur Grundlage jedes Builds |
| `data/ini.h` | `data::Ini` | `w2-ini` (fertig) |
| `data/pow.h` | `data::PowFile`, `PowBlock`, `PowEntry` | `w2-pow` (fertig) |
| `assets/image.h` | `assets::Image`, PPM-Kopf, Dekoder, Mip-Kette | `w2-ppm` (fertig) |
| `render/types.h` | `TextureId` (0 = keine), `Argb`, `PolyVertex`, `ScreenVertex`, `BlendMode`, `Pass` | fertig (nur Typen) |
| `audio/pcm.h` | `audio::PcmBuffer` | fertig (nur Typ) |
| `config/options.h` | `config::GameOptions` (0x3c-Byte-Optionen mit Namen) | `w3-config` |
| `game_data/unit_type_lookup.h` | `game_data::UnitTypeLookup`, `kUnitTypeCount` | `game::units::TypeCatalog` (`w4-typkatalog`) |
| `game/units/unit_types.h` | `TypeId`, `kNoType`, `kTypeCount`, `valid_type` (aus `attr_table.h` herausgelöst) | fertig (nur Header); der Typkatalog kommt in Welle 4 dazu |
| `app/loop.h` | `app::MainLoop` (`add_phase`, `add_draw`, `remove_phase`), `Phase` (nur Tick-Phasen), `LoopConfig` (`vsync`, `max_fps`, `max_ticks`, `max_frames`), `DrawFn` | `w3-loop` |
| `platform/platform.h` (Ergänzung) | `EventType::MouseDelta` mit `dx`, `dy`; `CursorMode`, `Window::set_cursor_mode`; `DisplayMode`, `display_modes()` | `w2-plattform` (fertig) |
| `tests/exe_image.h` | nur Tests: `test::ExeImage` liest Bytes der Original-Exe an virtuellen Adressen, `is_nvidia()` | fertig (nur Header, Test `tests/core/test_exe_image.cpp`) |
| `platform/display_mode.h` | `platform::DisplayMode` als reiner Datentyp (aus `platform.h` herausgelöst, damit `render/display.h` ohne die Plattform auskommt) | fertig (Vorbereitung Welle 4) |
| `video/video_table.h` | Videotabelle `0x58cf04` (`intro_movies()`), einzige Liste der Intro-Filme | fertig (Vorbereitung Welle 4, Test `tests/video/test_video_table.cpp`) |
| `ui/text.h` | `FontId`, `TextAlign`, `TextStyle`, `TextureLookup`, `TextRenderer` (abstrakt), `FontSet` (die vier Schriften) | `w4-canvas` |
| `render/canvas_renderer.h` | `render::CanvasRenderer`: `ui::Canvas` über `Renderer::submit_screen_polygon` | `w4-canvas` |
| `ui/screen.h` | `Screen` (vollständig im Header), `ScreenHost` (abstrakt: öffnen, schließen, B2D-Rahmen bauen, Tick, Zeichnen, Blende), `NameId`, `FrameSpec`, `FrameRefs` | `ScreenHost`: `ui::ScreenManager` in `ui/screen_manager.h` (`w4-bildschirme`) |
| `ui/cursor.h` | `ui::MouseCursor` (31 Zeigerbilder, Animation, Tooltip), `kCursorCount` | `w4-cursor` |
| `ui/frontend/front_end.h` | `FrontEndHost` (abstrakt: Dienste, Einhänger, Ton, Ergebnis), `register_front_end_class` | `w4-frontend`; `FrontEndHost` setzt die Engine um (`w4-zusammenbau`, verbunden bei der Integration) |
| `mission/level_table.h` | `LevelEntry`, `level_table()`, `training_levels()`, inline `level_index`, `level_by_name`, `next_level` | `w4-level` |
| `game/units/type_catalog.h` | `TypeEntry`, `type_table()`, `TypeCatalog` (setzt `game_data::UnitTypeLookup` um) | `w4-typkatalog` |
| `audio/sound_system.h` | `audio::SoundSystem` (Effekte, Musik, Lautstärken), `SoundConfig`, `Channel` | `w4-ton` |
| `render/terrain_batch.h` | `TerrainVertex`, `TerrainDraw`, `TerrainTile`, `TerrainBatch` (Terrain-Stapel als reiner Datentyp, zwei Stapel je Kachel, 16-Bit-Indizes je Kachel) | fertig (nur Typen, Vorbereitung Welle 5); gefüllt von `w5-terrainnetz`, gezeichnet von `w5-terrain-gl` |
| `render/terrain_renderer.h` | `TerrainRenderer` (feste Puffer je Karte, Zeichnen der sichtbaren Kacheln mitten im Bild, Umgebungsfarbe), Vertrag mit der CPU-Pipeline (Tiefe und Nebel wie `render/projection.h`) | `w5-terrain-gl` (`render/gl_terrain.cpp`) |
| `render/scene_sink.h` | `SceneSink` (abstrakte Zeichenschnittstelle der Welt), `RendererSceneSink` (Renderer und TerrainRenderer), `RecordingSceneSink` (Tests) | fertig (nur Header, alles inline) |
| `world/terrain_mesh.h` | `TextureLookup`, `big_texture_path`, `surface_texture_path`, `build_terrain_batch`, `visible_tiles` | `w5-terrainnetz` |
| `world/camera.h` | Konvention für Sichtraum, Bildschirm, Sichtfeld und Tiefe des Einsatzes; `CameraView`, `make_camera_view`, `GameCamera` (setzt `input::CameraWorld` um) | `w5-kamera` |
| `world/world.h` | `World` (Karte laden, Bodenhöhe, Strahltest, Instanzflags, `objects_centre`, Kartenobjekte und Himmel über `SceneSink` zeichnen), `WorldHit`, `WorldDrawStats` | `w5-welt` |
| `mission/mission_task.h` | `MissionScene` (Ladeschritte, Eingabe, Welt-Phasen, Zeichnen, Ausgang), `MissionHost` (Dienste der Engine), `MissionOutcome`, `outcome_result`, `register_mission_class` | `w5-einsatz`; `MissionHost` setzt die Engine um (`w5-zusammenbau`), `MissionScene` die Integration |
| `game/units/unit.h` | Laufzeiteinheit `Unit` (Kennung, Typ, Art, Partei, Flags, Label, Lage mit Zwischenbildern, Auftrag, Ziel, Waffenplätze, Animationswunsch), `UnitList` (Behälter, Kennungen nie wieder vergeben, Nähe in der Ebene, Auswahl) | fertig (nur Header, Vorbereitung Welle 6, Test `tests/game/test_unit_list.cpp`) |
| `game/events.h` | `GameEvent`, `EventKind`, `EventQueue` (Leser mit eigenem Zeiger, Ereignisse leben zwei Ticks) | fertig (nur Header, Vorbereitung Welle 6) |
| `mission/commands.h` | `Command`, `CommandKind`, `CommandSink` (abstrakt), `apply_command`, `DirectCommandSink` | fertig (nur Header, Vorbereitung Welle 6) |
| `mission/script.h` | `MissionScript` (je Level, abstrakt), `ScriptHost` (Dienste der Missionssteuerung, abstrakt), `MissionStatus`, `SpawnRequest`, `DialogueDef` (STTH_DEF, 24 Byte) | Skripte und `ScriptHost` in `w6-missionsskript` (`mission/controller`, `mission/scripts/`) |
| `video/movie_player.h` | `MoviePlayer` (AVI mit Indeo 5 und Ton, Zeit von außen, RGBA und Tonstrom), `MovieInfo` | `w7-film` (`video/movie_player.cpp`) |
| `ui/movie_screen.h` | `MovieOutput` (abstrakt: Film starten, Tick, Zeichnen, Abbruch), `MovieScreen` (Bildschirm 0x32, ein Film je Bildschirm; nur Header, damit das Front End ihn ohne Quelle des Filmspielers anlegt) | Rümpfe von `MovieScreen`: `w7-film` (Platzhalter aus der Vorbereitung überspringt); `MovieOutput`: `app::EngineMovieOutput` |
| `app/movie_output.h` | `EngineMovieOutput` (Filmspieler, Streaming-Textur, Tonstrom im Mischer) | `w7-film` (`app/movie_output.cpp`, Platzhalter aus der Vorbereitung) |
| `mission/mission_result.h` | `MissionResult`, `SoldierResult`, inline `make_mission_result` (Stand am Ende des Einsatzes für die Nachbesprechung) | fertig (nur Header, Test in `tests/test_schnittstellen.cpp`); erzeugt von `w7-ablauf`, ausgewertet von `w7-kampagne` |
| `mission/start_positions.h` | `StartPlacement`, `StartKind`, `start_placements()` (25 Einträge), `find_start_placement`, `resolve_start` | `w7-einsatzstart` (`mission/start_positions.cpp`, `mission/start_positions_table.cpp`) |
| `mission/scripts/scripts.h` | Fabriken `make_c1m1b` bis `make_c1m7` (Klassen 6 bis 14 in `mission/script_registry.h`, eingetragen in `script_registry.cpp`) | je Skript-Paket die `.cpp` des Skripts (Platzhalter liefern `nullptr`) |
| `world/sse_file.h` | `SseFile`, `SseComponent`, Schlüssel und Befehle der Skriptsequenzen, `parse_sse`, `load_sse`, `sse_position_at`, `kSseTicksPerSecond` (vermutet 4800) | `w8-sequenzen` (`world/sse_file.cpp`, Platzhalter aus der Vorbereitung liefert Error) |
| `mission/sequence_player.h` | `SequencePlayer` (Ereignisse `SequenceStart`/`Stop`/`Rate` ein, `SequenceEnded`, `SequenceMessage`, `DropshipLanded`, `DropshipDone`, `RetrievalBoatLanded` aus; Objekte als Einheiten über Hooks, Kamera nur mit `kSequenceCamera`), inline `start_sequence` | `w8-sequenzen` (`mission/sequence_player.cpp`; Platzhalter beendet jede Sequenz sofort mit "Sequenz übersprungen") |
| `mission/retrieval.h` | `Retrieval`, `RetrievalZone`, `RetrievalAction`, `RetrievalZoneState`, inline `retrieval_zone` | `w8-rueckholung` (`mission/retrieval.cpp`; Platzhalter merkt nur Zonen, gibt den Ruf nie frei) |
| `app/display_control.h` | `DisplayControl` (Fenstermodus beim Start, Alt+Enter, Mausfang, Debug `display`), reine Entscheidungen `start_window_mode`, `mouse_capture_wanted` | `w9-anzeige` (`app/display_control.cpp`; Platzhalter der Vorbereitung ohne Wirkung) |
| `app/replay.h` | `InputLog`, `InputLogHeader`, `parse_input_log`, `format_input_log`, `ReplayControl` (Aufzeichnung `--record`, Wiederholung `--replay`, Debug `replay`, `snapshot save`) | `w9-schnappschuss` (`app/replay.cpp`; Platzhalter gibt jeden Takt unverändert weiter, `--replay` scheitert) |
| `app/background.h` | `kBackgroundEnv`, `background_mode()` über `re::background_mode` | fertig (nur Header); Wirkung `w9-anzeige` |
| `mission/autopilot.h` | `Autopilot` (Spielerbefehle `select`, `order`, Lesebefehle `team`, `nearest`, `waitcmd`, Entwicklerbefehle `teleport`, `god` nur mit `--dev`) | `w9-autopilot` (`mission/autopilot.cpp`; Platzhalter meldet nichts an) |
| `config/setting_keys.h` | `SettingKey`, `SettingKind`, `LauncherTab`, `setting_keys()`, `find_setting_key` (alle Schlüssel von `restta.ini`) | fertig (`config/setting_keys.cpp`, Test `tests/config/test_setting_keys.cpp`) |
| `common/include/re/*.h` | gemeinsamer Code des Playbooks (`re::fit`, `re::background_mode`, `re::limit_memory`, `re::test`, `re::log_line`) | Playbook (eingebettete Kopie, nie im Projekt ändern) |
| `mission/view_lock.h` | `ViewLock`, `ViewOwner` (Besitz von Kamera, Eingabesperre und Kinobalken je Halter, 13.74) | fertig (nur Header, verbunden in `app/mission_systems.cpp`, Test `tests/mission/test_view_lock.cpp`) |
| `mission/wake.h` | `WakeSystem`, `WakeRules` (Wecken schlafender Einheiten für alle Einsätze, 13.75) | `w10-wecken` (`mission/wake.cpp`; Platzhalter weckt niemand, in Phase A verbunden) |
| `core/time_source.h` | `TimeSource`, `JumpReason` (die eine Zeitquelle auf `re::Timeline`, Sprünge nur über `jump`, abmeldbare Zuhörer, 13.76, Karte 3472) | fertig (nur Header, Test `tests/core/test_time_source.cpp`); Einbinden `w10-zeitquelle` |
| `app/mission_harness.h` | `FightSetup`, `FightReport`, `run_fight` (Einsatz ohne Fenster mit allen Systemen in `restta_tests`, 13.77) | `w10-gefecht-test` (`app/mission_harness.cpp`; Platzhalter liefert einen Fehler) |

Ergänzungen der Vorbereitung von Welle 4 an vorhandenen Headern (additiv, Umsetzung gleich mit): `data::Ini::line_of(section, key)` (Zeile eines Schlüssels für Diagnosen, Test in `tests/data/test_ini.cpp`), `render::GlBackend::invalidate_texture()` und `draw_lines()` (Linien als `GL_LINES` wie `D3DPT_LINELIST`, genutzt von `render/gl_renderer.cpp`), `audio::adpcm_block_frames()` in `audio/wav.h` (eine Regel für `decode_wav` und den Musikstrom), `platform::user_config_dir()` (Entscheidung 13.6). Neu und fertig: `assets/png.h` (einziger PNG-Schreiber für Bildvergleiche und Bildschirmfotos, aus `restta_b2d_compose` herausgelöst, Test `tests/assets/test_png.cpp`).

Ergänzungen der Vorbereitung von Welle 5 an vorhandenen Headern (additiv, Umsetzung gleich mit): `render::Renderer::restore_gl_state()` (gemerkten GL-Zustand nach fremdem Zeichnen verwerfen, über `GlBackend::invalidate_state()`), `Renderer::read_logical_rgb()` (logische Fläche am Stück über `GlBackend::read_window_rgba()`; `--shot` braucht dafür 0,05 s statt 7 bis 10 s, Bild Pixel für Pixel gleich), `ui::frontend::FrontEndHost::load_effects`, `free_effects`, `set_tooltip` (mit leerer Vorgabe; Engine-Seite `w5-zusammenbau`, Aufrufe aus dem Front End in Welle 6), `app::key_from_name` mit Ziffernblock und Umschalt, Strg, Alt (Kamera im Einsatz per `--key`).

Debug-Schnittstelle (3.12., `docs/engine.md` Abschnitt Debug-Schnittstelle): neue gemeinsame Header `core/debug_commands.h` (Zerlegen, Register, Abarbeiter; liegt in `core`, damit jedes Modul Befehle anhängen darf; fertig, Test `tests/core/test_debug_commands.cpp`) und `ui/debug_ui.h` (Widget-Bäume auflisten, Name oder Kennung zum Klickpunkt; fertig, Test `tests/ui/test_debug_ui.cpp`). Additive Ergänzungen an eingefrorenen Headern: `ui::DrawnText`, `ui::TextObserver`, `FontSet::set_observer` in `ui/text.h`; `TaskKernel::for_each_task` in `core/tasks.h`; `platform::rename_file` in `platform/platform.h`. `debug::active()` ist ein zweiter prozessweiter Zeiger neben dem Log (Ausnahme zu Abschnitt 6, Begründung im Kopf von `core/debug_commands.h`), nur mit `--script` oder `--debug-dir` gesetzt.

Ergänzungen der Vorbereitung von Welle 6 an vorhandenen Headern (additiv; jede neue virtuelle Funktion hat eine Vorgabe, damit vorhandene Umsetzungen und Attrappen weiter bauen): `mission::MissionOutcome::LieutenantDead` (Ergebnis 3, hinten angehängt; `outcome_result` und die Logzeile 0x584ee0 in `mission/mission_task.cpp` gleich mit), `MissionHost::add_tick`, `set_loading_text`, `begin_end_fade`, `end_fade_done` (Engine-Seite und Nutzung im Task: `w6-zusammenbau`); `mission::LevelEntry::level_colour` (+0x24) und `view_distance` (+0x58) mit Daten und Datentest gegen die Exe, `app::mission_view_settings` nimmt sie statt der fest eingetragenen Werte; `world::kInstanceHidden` ist `0x4` (Befund `w5-welt`: die Skripte verbergen mit Bit 2, `bsp_node_walk_54adc0` zeichnet bei `(+0x20 & 0xc) != 0` nicht; die frühere `0x10` passte zu keiner Stelle); `world::GameCamera::Member`, `MembersFn`, `set_members` (Kameragruppen aus Einheiten, Umsetzung `w6-einsatzeinheiten`); Kommentar zur fernen Ebene in `world/camera.h` korrigiert (Abschnitt 10); `debug::Registry::add_target`, `resolve_target`, `targets` (Klickziele "art:name" für `click`, `drag`, `waitfor ui`, Test in `tests/core/test_debug_commands.cpp`; Anbindung der Befehle in `app/debug_engine.cpp`: `w6-zusammenbau`); `ui::frontend::FrontEndHost::write_platoon` (Zug schreiben, Entscheidung 13.14).

Ergänzungen der Vorbereitung von Welle 7 an vorhandenen Headern (additiv; Umsetzung gleich mit, wo nicht anders gesagt): `game::EventQueue` behält Ereignisse, die vor dem ersten `begin_tick` entstanden sind (Ladeschritte, Create des Skripts), sie bekommen den Tick des ersten Aufrufs (Bruch der Integration Welle 6; Test in `tests/game/test_unit_list.cpp`); Kommentar zu `0x93a` ("Stop pressed") in `game/events.h`; `mission::MissionStatus::dialogue_number` und `dialogue_def` (Sprechkopf für das HUD, gesetzt in `MissionController::play_dialogue`); `gfx::TextureRegistry::create_streaming` und `update_streaming` mit `TextureInfo::streaming`, `u_max`, `v_max` (Streaming-Textur als gewöhnliche Kennung für Canvas und Renderer, Test in `tests/gfx/test_texture_registry.cpp`); `ui::frontend::FrontEndHost::movie_output` und `last_mission_result` (Vorgaben `nullptr`; Engine-Seite `EngineFrontEndHost::Links`); `world::GameCamera::begin_script`, `end_script`, `script_active`, `step_script` (nur Deklaration, Umsetzung `w7-hud-ton` in der neuen Datei `world/camera_script.cpp`, damit `world/camera.cpp` unverändert in anderen Paketen mitbaut); Klassen 6 bis 14 in `mission/script_registry.h` mit Handleradressen. Nahtstellen im Code: Die Wurzel legt das Front End ohne `nomovies` mit Modus 4 an (`game/flow.cpp`), das Front End öffnet dafür `ui::MovieScreen` und nach jedem Film den nächsten (Art 5 Fall 6, `ui/frontend/front_end.cpp`); die Logzeile "Video übersprungen: <Pfad>" kommt bis zum fertigen Filmspieler vom Filmbildschirm.

Ergänzungen der Vorbereitung von Welle 8 an vorhandenen Headern (additiv; jede neue virtuelle Funktion hat eine Vorgabe): `game::EventKind` hinten angehängt `SequenceStart`, `SequenceStop`, `SequenceRate`, `SequenceEnded`, `SequenceMessage`, `DropshipLanded`, `DropshipDone`, `RetrievalZone`, `RetrievalState`, `RetrievalCalled`, `RetrievalBoatLanded`, `UnitRetrieved`, `BugCaptured`, `CaptureCollected`, `SpecialCommand`, `HudState` mit den Schaltern `kSequenceCamera`, `kSequenceLoop` (Entscheidung 13.27, Felder je Art im Kommentar von `game/events.h`); `mission::MissionStatus::objective_text` (zusammengesetzter Zieltext) und `result_line` (Ergebnistext), `mission::CameraLook`, `ScriptHost::show_objective_text`, `set_result_text`, `camera_look` (Wünsche der Skript-Pakete von Welle 7), `MissionController::Links::camera_look` (Engine-Seite in `app/mission_systems.cpp`), `show_objective` löscht `objective_text`; `ui::ingame::SpecialCommand`, `special_bit`, `SpecialCommandSource`, `Hud::set_special_commands` (Umsetzung `w8-hud`); Kommentar zu `Unit::platoon_slot` (Platz in der `.plt`, 13.24 und 13.29). In `app/mission_systems.cpp` (keinem Paket zugeordnet): `SequencePlayer` und `Retrieval` angelegt (vor Create des Skripts) und in Phase D nach Skript und Brücke getickt, Quelle der Sonderbefehle (Leutnant und `Retrieval::call_enabled`), Blick der Kamera an die Steuerung, Tabellenlandung meldet `DropshipLanded` statt der Marken je Level, Übergangsbrücke `bridge_legacy` (alte Marken von C1M2 und C1M3 ausgehend; Ende der Sequenzen, erste Landung, Ruf der Rückholung, Boot gelandet, Einheit an Bord eingehend für C1M2 bis C1M7). Test der neuen Header in `tests/test_schnittstellen.cpp`.

Ergänzungen der Vorbereitung von Welle 9 an vorhandenen Headern (additiv; jede neue Funktion hat einen Platzhalter, die Engine ist damit schon verbunden): `game/units/unit.h` `Unit::last_attacker`, `last_hit_tick` (Schadensmeldung an das Opfer, im Original 0x219), `Unit::active_weapon`, `WeaponState::max_ammo` (Wünsche `w8-hud`, `w8-waffen`); `input/input_frame.h` `InputFrameData`, `InputFrame::data()`, `from_data()` (Aufzeichnung); `platform/platform.h` `WindowConfig::visible` (kopflos, umgesetzt: Fenster wird nie gezeigt), `WindowMode`, `Window::set_window_mode`, `window_mode`, `set_mouse_clip` (Platzhalter über `set_fullscreen` bzw. ohne Wirkung), `EventType::DisplayToggle` (Alt+Enter), `platform::set_env` (umgesetzt, Win32 `_putenv_s`, sonst `setenv`); `app/loop.h` `LoopConfig::speed`, `headless`, `draw_wanted`, `after_tick`, `MainLoop::set_speed` (Platzhalter: Echtzeit); `app/debug_console.h` `after_tick`, `wants_draw` (Platzhalter); `app/command_line.h` Schalter `--mode`, `--res`, `--integer`, `--borders`, `--mousecapture`, `--speed`, `--headless`, `--shot-tick`, `--dev`, `--record`, `--replay`, `--platoon` (gelesen und mit Test), `speed_factor()`, `speed_mode()`, `background_requested()`, `wants_shot_tick`, `switch_table()`; `config/settings.h` `ScreenMode`, `BorderStyle`, `DisplaySettings::mode`, `fullscreen_mode`, `integer_scale`, `borders`, `mouse_capture`, `max_scale` (Felder da, Lesen und Schreiben `w9-anzeige`); `mission/script_registry.h` Klassen 15 bis 28 mit Handleradressen, `mission/scripts/scripts.h` `make_c2m1` bis `make_c3m7` (Platzhalter liefern nullptr); `app/mission_host.h` `mission_platoon_from_bytes` (fester Trupp, umgesetzt); `app/mission_scene.h` `MissionSceneServices::platoon_path`; `app/mission_systems.h` `MissionSystemsServices::dev`, Mitglied `autopilot_`. Verbunden in `app/engine.cpp`: `RESTTA_BACKGROUND` beim Start, Fenster unsichtbar und ohne Ton bei `--headless`, nie Vollbild im Hintergrundmodus, `LoopConfig` aus den Speed-Schaltern, Bild nach `--shot-tick` (`restta_shot_t<TICK>.png`, umgesetzt), `DisplayControl` (Ereignisse, je Bild), `ReplayControl` (Startschritt CommandLine, Phase Input, Kopf beim Anlegen der Szene, Ende beim Abbau), `--platoon` beim Laden des Zugs (umgesetzt).

Ergänzungen der Vorbereitung von Welle 10 an vorhandenen Headern (additiv; die Engine ist damit schon verbunden): `game::EventKind` hinten angehängt `SequenceAttach`, `SequenceDetach`, `UnitControl`, `HudSpecialMode`, `BugholeControl`, `NovaBomb` und die Konstante `game::kUnitControlCostClass` (13.73; die alten Marken je Level gelten bis zum Ende der Welle weiter). `app/mission_systems.*` (Integration): Abbau der Sequenzen vor dem HUD (Use-after-free aus dem Audit), `ViewLock` statt der Schalter `sequence_camera_`, `UnitControl` und `HudSpecialMode` (alte Marken `c1m7_unit_msg` und `c1m4_truck_mode` über dieselben Funktionen), Sonderbefehle je Strike-Team und Einheit statt `truck_mode_`, `WakeSystem` in Phase A.

Regel für Abhängigkeiten innerhalb einer Welle (seit Welle 4): Bei der Integration landen alle Tests in einem `restta_tests`. Ein Paket, das einen Header nutzt, dessen Umsetzung ein paralleles Paket schreibt, hängt darum nur an abstrakten Schnittstellen, reinen Daten, inline-Funktionen oder übergebenen `std::span`/`std::function`. Attrappen stehen in der Testdatei im anonymen Namensraum und setzen eine Schnittstelle um; eine Funktion oder Klasse aus einem eingefrorenen Header in einer Testdatei zu definieren, ist verboten (doppelte Symbole bei der Integration).

Gemeinsame Typen aus Welle 2, die Welle 3 nutzt: `input/input_frame.h` (`InputFrame`), `input/text_edit.h`, `input/cursor.h`, `render/scene_state.h` (`ViewParams`), `render/passes.h`, `render/draw_queue.h`, `render/gl_api.h`, `render/gl_backend.h`, `world/units.h`, `world/heightfield.h`, `world/sphere_tree.h`, `audio/wav.h`, `audio/adpcm.h`, `audio/mixer.h`, `game/units/attr_table.h`, `weapon_mods.h`, `promote_table.h`, `nav/nav_file.h`, `ai/formation_file.h`. Sie gehören ihrem Welle-2-Paket und werden in Welle 3 nicht geändert; Änderungswünsche in den Bericht.

Mathematik: überall `restta::vec2/vec3/vec4/mat4` aus `core/math.h` (spaltenweise wie OpenGL). Kein eigener `Vec3` in `audio` (T 4.2 schlug einen vor). Matrizen aus Dateien (Zeilenvektor-Form, W 2.5) werden beim Lesen genau einmal umgestellt.

Text: Bytes bleiben cp1252 von der Datei bis zur Schrift (eine Glyphe je Byte, G 2.6). Texteingabe aus `platform::EventType::Text` (Unicode) wird in `input` auf cp1252 abgebildet; was es dort nicht gibt, entfällt.

## 8. Namensregeln

- Dateien klein mit Unterstrich, Typen `PascalCase`, Funktionen und Variablen `snake_case`, Konstanten `kName`, Aufzählungswerte `PascalCase`.
- Namen beschreiben die Bedeutung, nicht die Adresse. Unbekannte Felder heißen nach Offset (`unknown_14`, `flag_1c`), bis ein Beleg da ist.
- Kommentare deutsch und knapp. Jede Aussage über das Original mit Adresse (`fn_4b0980`, `0x56b428`) oder Datei; Vermutetes heißt "vermutet". Markierungen: `// ABWEICHUNG:` (bewusst anders als das Original, mit Grund), `// ORIGINAL:` (Eigenheit absichtlich nachgebildet, mit Test).
- Tests: `engine/tests/<modul>/test_<thema>.cpp`, Testnamen beginnen mit `<modul>:` (Filter per Argument). Datentests lesen aus `RESTTA_DATA` und rufen sonst `SKIP`.
- Werkzeuge: `engine/tools/<modul>/<name>.cpp` wird zur Exe `restta_<name>` mit eigenem `restta_main`.
- Exe-Tabellen: `engine/<modul>/<thema>_table.h/.cpp` (Abschnitt 15).
- Paketkennungen: `w<welle>-<kurzname>` (z.B. `w2-ini`). Die Arbeitspaket-Nummern der Spezifikationen (E1, P1, ...) sind zwischen den Spezifikationen doppelt vergeben und gelten nur als Verweis innerhalb ihrer Datei.

## 9. Fehlerbehandlung

- Keine Ausnahmen im Engine-Code (der Testrahmen nutzt sie intern für `REQUIRE`/`SKIP`). Kein `abort` außer in Zusicherungen für Programmierfehler.
- Parser und Lader liefern `Result<T>`; was sie überstehen, sammeln sie als `Diagnostics`. Der Aufrufer schreibt sie ins Log, mit der Kennung der Original-Logzeile, wo es eine gibt (Vergleich `restta.log` gegen `btlog.log`).
- Einheitliche Signatur seit Welle 3 (die Parser von Welle 2 liefern alle `Result<T>`, `nav` und `ai` sind angeglichen; die Skizzen der Spezifikationen mit eigenen Fehlertypen oder `std::variant` gelten nicht):
  - `Result<T> parse_<format>(std::string_view text oder std::span<const uint8_t> bytes, Diagnostics* diag = nullptr);` (ohne `diag`, wenn der Parser nichts übersteht, sondern bei jedem Fehler abbricht)
  - `Result<T> load_<format>(const files::FileSystem& fs, [Pfadteile,] Diagnostics* diag = nullptr);` liest über die Dateischicht und ruft `parse_<format>`.
  - Ein `Error` nur, wenn das Ergebnis unbrauchbar ist (Datei fehlt, kein einziger Datensatz, Kopf kaputt); jede Zeile, die das Original übergeht oder mit Vorgabe füllt, ist eine `Diagnostic` mit Zeile und Kennung. Der Kopf jedes Parsers nennt seine Fehlerbedingung.
  - Klassen, die eine Datei offen halten (`PowFile::parse`, `AviFile::open`), dürfen `static Result<Klasse>` sein.
- Formate, die das Original per `sscanf`/`fscanf` liest, liest die Engine nur über `data/scan.h` (`Scanner` für ein Format, `scan_*` für Folgen von Zahlen); kein Paket baut einen eigenen Zahlenleser. Grund: Rundung, Überlauf und Rückgabewert (-1 bei Ende vor der ersten Zuweisung) sind dort gegen die CRT des Originals und `msvcrt.dll` geprüft.
- `BinaryReader`: Felder am Stück lesen, `ok()` am Ende prüfen (Grundlage).
- Fehlende Datei, die das Original braucht: Fehler im Log, das Subsystem läuft mit Vorgabewerten weiter, wo das sinnvoll ist (Original stürzt z.B. ohne `st_promote.txt` ab: `ABWEICHUNG`). Fehlende Datei, ohne die nichts geht (kein Spielordner, kein OpenGL 2.1): Meldung im Log, Exit-Code ungleich 0.
- Originalfehler (Entscheidung 13.5): Abstürze, fehlende Grenzprüfungen und Pufferüberläufe werden behoben und als `// ABWEICHUNG:` markiert; Spielregeln, Zahlen, Reihenfolgen und Dateiformate bleiben wie im Original. Was die Engine schreibt (Spielstand, Wegnetz), muss das Original lesen können.
- Kein Ton-Gerät: Warnung, Spiel ohne Ton (Grundlage).
- Videos (Entscheidung 13.3, seit der Vorbereitung von Welle 7 durch 13.17 abgelöst, seit 4.12. durch 13.26: ohne Dekoder gibt es kein Bild, `Engine::no_movies` gilt immer, die Intro-Filme entfallen vorerst; der Rest dieses Punkts ist damit nur Geschichte): Bis Meilenstein 7 spielt die Engine keine Videos. Wo das Original eines abspielt (Intro, Zwischenfilme, Abspann), schreibt sie eine Logzeile "Video übersprungen: <Pfad>" und fährt fort, als wäre es zu Ende (Ergebnis wie nach dem Ende bzw. dem Abbruch per Taste). Kein Fehler, kein Warten.

## 10. Grafikweg (Entscheidung)

- Nur `render` ruft OpenGL, und dort nur Dateien `gl_*.cpp` (CMake legt sie in `restta_gl`, die Tests binden sie nie). Die Welt-Spezifikation (W 4.2) sah ein eigenes `world/world_renderer.h` mit GL vor; das entfällt. Die Welt baut Netze auf der CPU (`world/terrain_mesh.h`) und übergibt sie dem Renderer.
- Zwei Wege im Renderer:
  1. CPU-Pipeline wie im Original (R 4.1): Clipping bis 32 Ebenen, Projektion, Nebel, Licht auf der CPU, GL rastert `ScreenVertex` mit `gl_Position = vec4(ndc, 1) / rhw`. Für Oberfläche, HUD, Effekte, Linien und zunächst auch Modelle.
  2. Feste Netze für das Terrain: Kacheln zu 8 mal 8 Zellen als VBO mit 16-Bit-Indizes (W 4.1), Umrechnung und Nebel im Shader. Grund: Im Original gehört das Terrain zum eigenen Code der D3D.dll (R 3.11), und die größte Karte hat 66049 Punkte; sie je Bild über die CPU zu schicken, wäre auf der 7800 GTX unnötig teuer. Ob Modelle später auch diesen Weg nehmen, entscheidet die Messung auf dem XP-Testrechner.
- Bildrate: Der Renderer zeichnet je Durchlauf der Schleife ein Bild (Abschnitt 3); die Ansicht (`set_view`) bekommt die interpolierte Kamera, Positionen kommen interpoliert vom Aufrufer. Der Renderer selbst hat keinen Zustand zwischen zwei Bildern außer GL-Objekten und Texturen.
- Texturen: Bilder dekodiert `assets/image.h`, Namen und Kennungen verwaltet `gfx::TextureRegistry` (ohne GL, Schnittstelle `TextureBackend`), hochgeladen wird in `render/gl_texture_backend.cpp`. Die Renderer-Spezifikation sah dafür `render/ppm.h`, `render/mipmap.h`, `render/texture_names.h` und `render/textures.h` vor; die Aufgaben wandern nach `assets` und `gfx`, weil auch Werkzeuge und Tests ohne GL sie brauchen. Die Streaming-Textur fürs Video (`TextureBackend`) wird in Welle 3 nur als Schnittstelle angelegt, genutzt erst vom Filmspieler (Meilenstein 7).
- Bildschirm-2D der Oberfläche: `ui::Canvas` (abstrakt, mit `RecordingCanvas` für Tests), ein Adapter in `render` setzt ihn auf `submit_screen_polygon` um (`render/canvas_renderer.h`, Welle 4; einzige Stelle, an der `render` einen ui-Header einbindet, Abschnitt 2).
- Linien (`SPPD_RenderLine`, `SPPD_RenderLineV`) zeichnet `GlBackend::draw_lines` als `GL_LINES` wie `D3DPT_LINELIST` (seit Vorbereitung Welle 4; vorher ein Band aus zwei Dreiecken). `restta_scenetest` prüft Lage und Breite.
- Terrain (seit Vorbereitung Welle 5): Der Weg der festen Netze ist ein eigener GL-Teil `render::TerrainRenderer` (`render/terrain_renderer.h`, Umsetzung `render/gl_terrain.cpp`) neben dem Renderer, nicht eine Methode von `Renderer`. Grund: `Renderer::Impl` liegt in `gl_renderer.cpp`; ein zweites Paket in derselben Datei hätte den Bau aller anderen gestört. `TerrainRenderer` zeichnet sofort in die Tiefe des laufenden Bildes (im Original gehen die Terrain-Durchgänge 0 und 2 beim Flush als erste ab, das ergibt dieselbe Reihenfolge) und ruft danach `Renderer::restore_gl_state()`, weil `GlBackend` Programm, Zustand und Textur zwischenspeichert. Bildschirmlage, Tiefe und Nebel rechnet sein Shader genau wie `render/projection.h`, damit Kartenobjekte über den CPU-Weg und Terrain in derselben Tiefe gleich testen. Die Daten kommen als `render::TerrainBatch` (`render/terrain_batch.h`) aus `world/terrain_mesh`, ohne dass Welt und GL-Teil einander kennen.
- Kartenobjekte, Himmel und Modelle gehen über die Zeichenschnittstelle `render::SceneSink` (`render/scene_sink.h`) als Polygone in den CPU-Weg. In der Engine reicht `RendererSceneSink` sie an `Renderer` und `TerrainRenderer` weiter, in Tests zeichnet `RecordingSceneSink` auf. So sind `world` und `render/mesh_draw` ohne GL testbar; eine Datei außerhalb `gl_*.cpp`, die `Renderer`-Methoden ruft, darf kein Test brauchen (der Test-Build linkt den GL-Teil nicht).
- Konvention für alle, die Weltpunkte zeichnen (eingefroren in `world/camera.h`): Welt in m, z oben; Sichtraum mit Blick entlang -z, x rechts, y oben; `ViewParams::view` bildet Welt in den Sichtraum ab, `ViewParams::model` ist die Einheitsmatrix; Bildschirm x rechts, y unten, ein Punkt geradeaus in der Mitte. Nahe Ebene und Tiefe aus Eintrag 6 der Tabelle `0x560990` (nah 1 m, Tiefe 0,2 bis 0,9999; `fn_4edb00` ruft `table_560990_entry(6)`). Korrektur seit der Vorbereitung von Welle 6 (Befund `w5-kamera`): Die ferne Ebene kommt aus der Sichtweite des Levels (Leveltabelle `+0x58`, `mission::LevelEntry::view_distance`; C1M1A bis C1M1D 1200 m, 12 von 25 Leveln 500 m), je Bild fern = sqrt(Augpunkt z² + Sichtweite²); die frühere Angabe "fern 500 m" galt nur für die Vorgabe. Das senkrechte Sichtfeld ist 40 Grad (`0x3f32b8c2`), das waagerechte rechnet `0x535640` mit doppeltem Tangens.

## 11. Bauen und paralleles Arbeiten

- `engine/CMakeLists.txt` sammelt Quellen je Modulordner ein (Kopf der Datei). Kein Paket ändert CMake.
- `-DRESTTA_ONLY="<regex>;<regex>"` baut nur die Grundlage (Welle 1, `data/scan.cpp` und `tests/test_schnittstellen.cpp`) und die Quellen, Tests und Werkzeuge, deren Pfad relativ zu `engine/` auf einen der Ausdrücke passt, z.B. `"^data/ini;^tests/data/"`. Jedes Paket baut so, mit seinen eigenen Dateien und denen der Pakete, von denen es abhängt. Damit stören halbfertige Dateien paralleler Pakete und gleichzeitige Builds nicht (geprüft: eine absichtlich kaputte Datei unter `engine/data/` bricht den Build nur, wenn der Ausdruck sie einschließt). Ohne `RESTTA_ONLY` wird alles gebaut (Integration).
- Build-Ordner (eine Regel ab Welle 4; Welle 2 baute neben `build/`, in Welle 3 löschten die Pakete ihre Ordner entgegen der damaligen Regel selbst): Architektur-Schritt und Integration bauen in `build/`. Jedes Paket baut nur in `build/<paket>` (z.B. `build/w4-canvas`), nie in `build/` selbst und nie in einem Ordner neben `build/` (`build-<paket>` ignoriert git nicht). Nach dem letzten Prüfschritt löscht das Paket genau seinen Ordner mit vollem Pfad (`rm -rf D:/development/projects/re/re-stta-engine/build/<paket>`), nie per Muster und nie einen anderen Ordner. Builds für andere Systeme sind ausgesetzt (30.11.: vorerst nur Windows auf dem Build-Rechner); der Code bleibt trotzdem plattformneutral (Windows-API nur in `engine/platform`, kein MSVC-eigenes C++).
- `RESTTA_ONLY` ab Welle 4: Jeder Ausdruck trifft keine Datei eines anderen Pakets derselben Welle (genaue Dateinamen oder ein eigenes Präfix wie `^ui/frontend/`, `^tests/ui/test_frontend_`); der Architektur-Schritt prüft das maschinell gegen die Dateilisten. Tests liegen flach in `tests/<modul>/` (CMake sammelt dort nicht rekursiv; ein Unterordner würde still nicht gebaut).
- Korrektur zu Welle 3: Der Ausdruck von `w3-navnetz` brauchte zusätzlich `^world/frustum[.]cpp` (`SphereTree::frustum_walk` ruft `world::classify`). Wer `nav/nav_mesh.cpp` mitbaut, nimmt `world/(sphere_tree|frustum)[.]cpp` mit.
- Systemnahe Plattformdateien kommen über die Muster `platform/win32_system*.cpp` bzw. `platform/posix*.cpp` in `restta_core`, Fenster und Ton (`platform/win32.cpp`, `win32_audio.cpp`, `sdl2.cpp`) in `restta_platform`.
- Prüfung je Paket: Build ohne Warnung (`/W4`), `restta_tests` mit und ohne `RESTTA_DATA`, bei Exe-Änderungen `tools/check_xp.py`. Vor der Welle prüft der Architektur-Schritt jeden `RESTTA_ONLY`-Ausdruck der Aufträge einmal mit den vorhandenen Dateien (Abhängigkeiten vollständig).
- Spezifikationen werden während einer Welle nicht geändert (mehrere Pakete teilen eine Datei). Befunde, die eine Spezifikation korrigieren, stehen im Bericht des Pakets; der Architektur-Schritt der nächsten Welle trägt sie in Abschnitt 16 ein, der vor dem Text der Spezifikationen gilt.

## 12. Widersprüche zwischen den Spezifikationen und ihre Auflösung

| Thema | Vorschläge | Entscheidung | Grund |
|---|---|---|---|
| INI-Leser | D `data/ini.h`, G `assets/profile_ini.h`, U `ui/profile_ini.h` | `data/ini.h` | fünf Nutzer in vier Modulen, formatneutral |
| POW | D `data/pow.h`, G `assets/pow.h`, W `formats/pow.h` | `data/pow.h`; MATS und alle Blockinhalte in `world/terrain_file.h` | Container ist formatneutral, Inhalt gehört der Welt (einziger Nutzer `terrain.ter`) |
| PPM, Mipmaps | G `assets/image.h`, R `render/ppm.h`, `render/mipmap.h` | `assets/image.h` | ohne GL testbar, auch für Werkzeuge (`b2d_compose`) |
| Texturregister | G `gfx/texture_registry.h`, R `render/textures.h`, `render/texture_names.h` | `gfx/texture_registry.h` mit Namensregeln, GL-Teil `render/gl_texture_backend.cpp` | Regeln ohne GL testbar; Streaming-Textur fürs Video kommt als Funktion von `TextureBackend` dazu |
| `kNoTexture` | G 0, R `0xffffffff` | 0 | Kennungen beginnen im Original bei 1 (G 3.1) |
| B2D, Schrift | G `assets/b2d.h`, `assets/font.h`; U `ui/b2d.h`, `ui/font.h` | Daten in `assets` (Dokument, Glyphentabelle, Breite), Umbruch, Ausrichtung, Zeichnen in `ui/text.h` | Schrifttabelle braucht auch das Werkzeug `b2d_compose`; Layout ist Oberfläche |
| Startschalter | S `app/command_line.h`, D `config/command_line.h` | `app/command_line.h` | Startablauf gehört zu `app`; `config` hält nur gespeicherte Einstellungen |
| Einheitentabellen | D `game_data/unit_tables.h`, O `game/units/attr_table.h` usw. | `game/units` (O), D-Paket P4 entfällt | O fragt selbst danach (O Frage 3) und kennt die Spaltenbedeutung aus dem Datenfluss |
| Missionstexte, `interface.txt` | D `game_data`, K `mission/mission_files.h` | `game_data/mission_text.h`, `game_data/mission_interface.h`; `mission/mission_files.h` nur Platzierung, Einheiten- und Bugdateien, `bh_*.txt` | auch das Front End (Briefing, Ausrüstung) braucht sie, ohne `mission` zu kennen |
| Spielstand | D `platoon_file.h` mit Rohfeldern, O `soldier.h` mit Unit-Zeile | Container, Prüfsumme, Felder in `game_data/platoon_file.h`; Bedeutung der Unit-Zeile in `game/units/soldier.h` | Format und Spielregeln getrennt, beide testbar |
| Zufall | O `core/random.h`, K `core/rng.h` | `core/random.h`, `MsvcRand` | ein Generator für alle, gleiche Folge wie CRT-rand |
| Mauszeiger | E `input/cursor.h`, U `ui/cursor.h` | `input/cursor.h`: Abbildung Fenster zu Spielcursor, `HoverTimer`; `ui/cursor.h`: Tabelle der 31 Zeiger, Animation, Zeichnen, Tooltips | Abbildung ist Eingabe, Bilder sind Oberfläche |
| Textfeld | E `input/text_edit.h`, U `ui/editbox.h` | Logik in `input/text_edit.h`, Widget `ui/editbox.h` nutzt sie | eine Regel für Wiederholung (0.33 s, dann 0.03 s; E 3.5) |
| Blende | S Task `0x3a`, U Blende im `ScreenManager` | eine Logik `game/fade.h`, zwei Nutzer | Abschnitt 5 |
| Nachrichten | S Nummern, U/O/K typisiert | zwei Ebenen | Abschnitt 5 |
| Uhr | Grundlage `core/clock.h` (`FixedClock`), S `core/clock.h` (`FrameClock`) | `FixedClock` bleibt, `FrameClock` in `core/frame_clock.h` | keine zwei Pakete in einer Datei; verschiedene Aufgaben (wann gegen wie lang) |
| Namensraum | S `restta::core`, Grundlage `restta` | `core` direkt in `restta`, sonst `restta::<modul>` | vorhandener Code bleibt unverändert |
| Welt-Zeichnen | W `world/world_renderer.h` mit GL | Welt ohne GL, Terrain über feste Netze des Renderers | Abschnitt 10 |
| Kamera | E `input/camera_control.h` (`CameraPose`), W `world/camera.h` | Steuerung (Eingabe zu Sollwerten) in `input`, Kamera, Projektion, Grenzen und Skriptfahrten in `world`; `input` definiert `CameraPose` und `CameraWorld`, `world` setzt sie um | Abhängigkeit nur von unten nach oben |
| Optionsfeld `+0x18` | S Partikel-Detail, D Ton-Entfernungsstufe | Name neutral `level_18` | beide nur über Nutzer belegt, Klärung im Optionsmenü |
| Ton-Ausgabe | T schlägt `win32_audio.cpp` vor | vorhanden (Grundlage, `waveOut`), Paket T7 entfällt | |
