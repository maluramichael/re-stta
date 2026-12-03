# Architektur der Engine `restta` (Branch `engine`, #3251)

Stand 30.11.2026, nachgeführt für Welle 3 (Entscheidungen aus Abschnitt 13 eingearbeitet, Nahtstellen aus Welle 2 geschlossen, Korrekturen an den Spezifikationen in Abschnitt 16) und am 2.12.2026 für Welle 4 (Header der Oberfläche, der Leveltabelle, des Typkatalogs und des Tonsystems eingefroren, Nahtstellen aus Welle 3 geschlossen, Entscheidungen 13.6 bis 13.8 vom Orchestrator gesetzt, Befunde aus Welle 3 in Abschnitt 16) und am 2.12.2026 für Welle 5 (Header für Einsatz, Welt, Kamera, Terrain und Zeichenschnittstelle eingefroren, Terrain über einen eigenen GL-Teil, Nahtstellen aus Welle 4 geschlossen, Entscheidung 13.9 vom Orchestrator gesetzt, Befunde aus Welle 4 in Abschnitt 16) und am 3.12.2026 für Welle 6 (Header für Laufzeiteinheiten, Ereignisse, Befehle und Missionsskripte eingefroren, Ergänzungen an Einsatz, Leveltabelle, Kamera und Debug-Schnittstelle, Modulkarte für Einheiten und HUD erweitert, Entscheidungen 13.11 bis 13.14 vom Orchestrator gesetzt, Befunde aus Welle 5 in Abschnitt 16) und am 3.12.2026 für Welle 7 (Header für Filmspieler, Filmbildschirm,
Ergebnis des Einsatzes, Startplätze und Skriptfabriken eingefroren, Streaming-Texturen im Texturregister, Ereignisse der
Ladeschritte bleiben erhalten, Filme laufen über das Front End, Entscheidungen 13.17 bis 13.20 vom Orchestrator gesetzt,
Befunde aus Welle 6 in Abschnitt 16). Grundlage: der Plan in `docs/engine.md`, das Gerüst unter `engine/` und die neun Spezifikationen in diesem Ordner:

| Kürzel | Datei | Subsystem |
|---|---|---|
| S | `start-schleife.md` | Start, Hauptschleife, Spielzustände, Zeit |
| D | `dateien-formate.md` | Dateischicht, INI, Texte, Spielstand, Konfiguration |
| G | `grafik-assets.md` | Bilder, B2D, Schriften, Modelle, Schlüsselpools, POW |
| R | `renderer.md` | SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1 |
| U | `oberflaeche.md` | Rahmen, Menüs, Bildschirme, Knöpfe, HUD |
| E | `eingabe.md` | Maus, Tastatur, Belegung, Kamerasteuerung |
| T | `ton-video.md` | Ton, Musik, Sprache, Videos |
| W | `welt-terrain.md` | Terrain, Kartenobjekte, Kugelbäume, Kamera, Kollision |
| O | `objekte-einheiten.md` | Einheiten, Waffen, Beförderung, Schaden, Animation |
| K | `ki-missionen.md` | KI, Wegfindung, Missionsskripte, Kampagne |

Dieses Dokument legt fest, was die Spezifikationen offen lassen oder verschieden beantworten: wo jedes Modul liegt, wer welchen Zustand besitzt, wie ein Tick abläuft, welche Typen gemeinsam sind und in welchen Wellen gebaut wird. Aussagen über das Original stehen mit Adresse in den Spezifikationen; hier wird nur darauf verwiesen.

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
| `video` | Videotabelle der Exe (`video/video_table.h`), AVI, Indeo-5-Dekoder (`video/indeo5.h`, seit Welle 6, `w6-indeo`), Filmspieler (`video/movie_player.h`, seit Welle 7, `w7-film`; Entscheidung 13.17) | T 4 | `core`, `audio` |
| `input` | Takt-Abtastung, Cursor-Abbildung, Tastaturlage, Textfeld-Logik, Belegung, Kamerasteuerung, Einsatz-Eingabe | E 4 | `core`, `platform/platform.h` (nur Typen) |
| `world` | Kartendatei, Höhenfeld, Kartenobjekte, Kugelbaum, Sichtpyramide, Kamera, Terrainnetz, Welt-Fassade | W 4 | `core`, `data`, `assets`, `gfx`, `render` (Typen, `scene_state.h`, `projection.h`, `terrain_batch.h` und die Zeichenschnittstelle `scene_sink.h`, seit Welle 5), `input` (nur `CameraPose`, `CameraWorld` aus `input/camera_control.h`) |
| `game_data` | Spielformate mit Text: Locale, Missionstexte, `interface.txt`, Spielstand `.plt`, `UnitTypeLookup` | D 4 | `core`, `data` |
| `config` | `GameOptions`, Einstellungsdatei `restta.ini` im Spielordner (nicht beschreibbar: im Benutzerordner, 13.6), Altwerte aus der Registry nur lesend und nur, solange `restta.ini` fehlt (13.4) | D 4, S 2.4 | `core`, `data`, `platform` |
| `game` | Ablaufsteuerung (Wurzel, Blende, Übergang), `game/units` (Typen `unit_types.h`, Soldaten, Schaden, Beförderung, Exe-Tabellen der Einheiten, Typkatalog, Laufzeiteinheit `unit.h`, Zeichnen der Einheiten `unit_draw`), `game/anim`, Ereignisse des Einsatzes (`game/events.h`), Waffen und Geschosse (`game/weapons`, `game/projectiles`) | S 4, O 4 | `core`, `data`, `assets`, `game_data`, `video` (nur die Videotabelle, Wurzel), seit Welle 6: `world` (Abfragen: Bodenhöhe, Strahltest, `CameraView` als Daten), `gfx/model_library.h` und `render` nur über `render/mesh_draw.h` und `render/scene_sink.h` (nur `game/units/unit_draw` und das Zeichnen der Geschosse, wie `world/world.cpp`) |
| `nav` | Wegnetz-Datei, Navigationsnetz, Wegsuche | K 4 | `core`, `world` (nur Abfragen) |
| `ai` | Einheiten-KI (`ai/bug_ai`), Formationen | K 4 | `core`, `nav`, `game`, seit Welle 6 `world` (Abfragen, Sichtlinie) |
| `mission` | Leveltabelle, Einsatz-Task (Klasse 4, seit Welle 5), Ergebnis des Einsatzes (`mission/mission_result.h`, seit Welle 7), Startplätze des Strike-Teams (`mission/start_positions`, seit Welle 7), Missionsdateien, Einheiten des Einsatzes anlegen (`mission/units`), Befehle (`mission/commands.h`), Bewegung (`mission/move`), Wanzenlöcher (`mission/bugholes`, seit Welle 6 hier statt in `ai`, weil sie die Wanzenloch-Dateien aus `mission/bughole_file.h` lesen), Missionssteuerung und Skripte (`mission/controller`, `mission/script.h`, `mission/scripts/`), Kampagne | K 4 | `core`, `input` (nur `InputFrame`), `game_data`, `game`, `nav`, `ai`, `world` |
| `ui` | Widgets, Knöpfe, Eingabefeld, Schrift-Layout, Canvas, Bildschirme (`ui/frontend`, `ui/ingame`), Mauszeiger, HUD und Gesten der Maus im Einsatz (`ui/ingame`, seit Welle 6), Filmbildschirm 0x32 (`ui/movie_screen`, seit Welle 7; Bild und Ton über die Schnittstelle `ui::MovieOutput`, umgesetzt in `app`) | U 4 | `core`, `assets`, `input`, `render/types.h`, `game_data`, `game` (Blende `game/fade.h`, Klassen und Ergebnisse aus `game/flow.h`, Laufzeiteinheiten und Ereignisse), `mission` (Leveltabelle, Befehle, `MissionStatus`, seit Welle 7 `MissionResult`), `video` (nur die Videotabelle `video/video_table.h`, seit Welle 7) |
| `app` | Startschalter, Startablauf, Hauptschleife, Logmarken, Zusammenbau aller Dienste | S 4 | alles |

Abhängigkeiten laufen nur von unten nach oben in dieser Reihenfolge: `platform` < `core` < `data` < `assets` < `gfx` < `render`, `audio` < `video`, `input`, `game_data`, `config` < `world` < `game` < `nav` < `ai` < `mission` < `ui` < `app`. `ui` steht über `mission`, weil HUD und Taktikkarten Einsatzdaten zeigen; umgekehrt kennt `mission` die Oberfläche nur über Schnittstellen, die `ui` implementiert (`MissionSink` aus E 4.3, Dialoge). Ein Modul, das etwas von einem höheren braucht, definiert eine Schnittstelle bei sich; das höhere implementiert sie (Beispiel `UnitTypeLookup` in `game_data`, umgesetzt von `game/units`; `CameraWorld` in `input`, umgesetzt von `world`; `FrontEndHost` in `ui/frontend`, umgesetzt von `app`). Die Gesten der Maus im Einsatz (Auswahl, Rahmen, Befehl per Rechtsklick) liegen in `ui/ingame`, nicht in `input`, weil sie Einheiten und Befehle kennen müssen (`input` liegt unter `game` und `mission`); der Vorschlag `input/mission_gestures.h` aus `docs/engine.md` entfällt. Weltpunkte unter dem Mauszeiger liefert eine Schnittstelle in `ui/ingame`, die `app` mit Kamera und Welt umsetzt. Einzige Ausnahme (seit Welle 4): `render/canvas_renderer` bindet `ui/canvas.h` ein, die abstrakte Zeichenschnittstelle der Oberfläche, die selbst nur `render/types.h` braucht; so liegt der Adapter beim Renderer, wie Abschnitt 10 es vorsieht, und `ui` kennt den Renderer nicht.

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

Entscheidung (Michael 30.11., 13.2): Die Logik tickt fest mit 30 Hz (`FixedClock`, schon in der Grundlage). Gezeichnet wird so schnell wie der Bildschirm (vsync, `LoopConfig::vsync = true`; ohne vsync höchstens `max_fps`, Vorgabe 250), Kamera und Bewegungen werden zwischen den Logikschritten interpoliert (Abschnitt 3). Die Schleife hält zwei `FrameClock`: Die Spiel-Uhr bekommt die logische Zeit (n mal 1/30 s), ihre `FrameTime` nutzen Logik und Zeitgeber; die Mess-Uhr bekommt je gezeichnetem Bild die echte Zeit, nur ihre FPS-Statistik zählt (Log, Debug-Anzeige).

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
- Einstellungen (Entscheidung 13.4): `config::Settings` liest beim Start `restta.ini` im Spielordner (Name als eine Konstante in `config/settings.h`). Fehlt die Datei, liest `config::legacy_registry` einmal die Werte des Originals aus der Registry (nur lesen, nie schreiben), danach schreibt `Settings` sofort `restta.ini`; ab dann ist die Registry ohne Bedeutung. Startschalter (`app/command_line.h`) überschreiben Einstellungen nur für diesen Lauf. Ist der Spielordner nicht beschreibbar (Installation unter Program Files), liegt `restta.ini` im Benutzerordner `platform::user_config_dir()` (Entscheidung 13.6, von Michael am 2.12. bestätigt; Umsetzung `w4-zusammenbau`).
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

Ergänzungen der Vorbereitung von Welle 4 an vorhandenen Headern (additiv, Umsetzung gleich mit): `data::Ini::line_of(section, key)` (Zeile eines Schlüssels für Diagnosen, Test in `tests/data/test_ini.cpp`), `render::GlBackend::invalidate_texture()` und `draw_lines()` (Linien als `GL_LINES` wie `D3DPT_LINELIST`, genutzt von `render/gl_renderer.cpp`), `audio::adpcm_block_frames()` in `audio/wav.h` (eine Regel für `decode_wav` und den Musikstrom), `platform::user_config_dir()` (Entscheidung 13.6). Neu und fertig: `assets/png.h` (einziger PNG-Schreiber für Bildvergleiche und Bildschirmfotos, aus `restta_b2d_compose` herausgelöst, Test `tests/assets/test_png.cpp`).

Ergänzungen der Vorbereitung von Welle 5 an vorhandenen Headern (additiv, Umsetzung gleich mit): `render::Renderer::restore_gl_state()` (gemerkten GL-Zustand nach fremdem Zeichnen verwerfen, über `GlBackend::invalidate_state()`), `Renderer::read_logical_rgb()` (logische Fläche am Stück über `GlBackend::read_window_rgba()`; `--shot` braucht dafür 0,05 s statt 7 bis 10 s, Bild Pixel für Pixel gleich), `ui::frontend::FrontEndHost::load_effects`, `free_effects`, `set_tooltip` (mit leerer Vorgabe; Engine-Seite `w5-zusammenbau`, Aufrufe aus dem Front End in Welle 6), `app::key_from_name` mit Ziffernblock und Umschalt, Strg, Alt (Kamera im Einsatz per `--key`).

Debug-Schnittstelle (3.12., `docs/engine.md` Abschnitt Debug-Schnittstelle): neue gemeinsame Header `core/debug_commands.h` (Zerlegen, Register, Abarbeiter; liegt in `core`, damit jedes Modul Befehle anhängen darf; fertig, Test `tests/core/test_debug_commands.cpp`) und `ui/debug_ui.h` (Widget-Bäume auflisten, Name oder Kennung zum Klickpunkt; fertig, Test `tests/ui/test_debug_ui.cpp`). Additive Ergänzungen an eingefrorenen Headern: `ui::DrawnText`, `ui::TextObserver`, `FontSet::set_observer` in `ui/text.h`; `TaskKernel::for_each_task` in `core/tasks.h`; `platform::rename_file` in `platform/platform.h`. `debug::active()` ist ein zweiter prozessweiter Zeiger neben dem Log (Ausnahme zu Abschnitt 6, Begründung im Kopf von `core/debug_commands.h`), nur mit `--script` oder `--debug-dir` gesetzt.

Ergänzungen der Vorbereitung von Welle 6 an vorhandenen Headern (additiv; jede neue virtuelle Funktion hat eine Vorgabe, damit vorhandene Umsetzungen und Attrappen weiter bauen): `mission::MissionOutcome::LieutenantDead` (Ergebnis 3, hinten angehängt; `outcome_result` und die Logzeile 0x584ee0 in `mission/mission_task.cpp` gleich mit), `MissionHost::add_tick`, `set_loading_text`, `begin_end_fade`, `end_fade_done` (Engine-Seite und Nutzung im Task: `w6-zusammenbau`); `mission::LevelEntry::level_colour` (+0x24) und `view_distance` (+0x58) mit Daten und Datentest gegen die Exe, `app::mission_view_settings` nimmt sie statt der fest eingetragenen Werte; `world::kInstanceHidden` ist `0x4` (Befund `w5-welt`: die Skripte verbergen mit Bit 2, `bsp_node_walk_54adc0` zeichnet bei `(+0x20 & 0xc) != 0` nicht; die frühere `0x10` passte zu keiner Stelle); `world::GameCamera::Member`, `MembersFn`, `set_members` (Kameragruppen aus Einheiten, Umsetzung `w6-einsatzeinheiten`); Kommentar zur fernen Ebene in `world/camera.h` korrigiert (Abschnitt 10); `debug::Registry::add_target`, `resolve_target`, `targets` (Klickziele "art:name" für `click`, `drag`, `waitfor ui`, Test in `tests/core/test_debug_commands.cpp`; Anbindung der Befehle in `app/debug_engine.cpp`: `w6-zusammenbau`); `ui::frontend::FrontEndHost::write_platoon` (Zug schreiben, Entscheidung 13.14).

Ergänzungen der Vorbereitung von Welle 7 an vorhandenen Headern (additiv; Umsetzung gleich mit, wo nicht anders gesagt): `game::EventQueue` behält Ereignisse, die vor dem ersten `begin_tick` entstanden sind (Ladeschritte, Create des Skripts), sie bekommen den Tick des ersten Aufrufs (Bruch der Integration Welle 6; Test in `tests/game/test_unit_list.cpp`); Kommentar zu `0x93a` ("Stop pressed") in `game/events.h`; `mission::MissionStatus::dialogue_number` und `dialogue_def` (Sprechkopf für das HUD, gesetzt in `MissionController::play_dialogue`); `gfx::TextureRegistry::create_streaming` und `update_streaming` mit `TextureInfo::streaming`, `u_max`, `v_max` (Streaming-Textur als gewöhnliche Kennung für Canvas und Renderer, Test in `tests/gfx/test_texture_registry.cpp`); `ui::frontend::FrontEndHost::movie_output` und `last_mission_result` (Vorgaben `nullptr`; Engine-Seite `EngineFrontEndHost::Links`); `world::GameCamera::begin_script`, `end_script`, `script_active`, `step_script` (nur Deklaration, Umsetzung `w7-hud-ton` in der neuen Datei `world/camera_script.cpp`, damit `world/camera.cpp` unverändert in anderen Paketen mitbaut); Klassen 6 bis 14 in `mission/script_registry.h` mit Handleradressen. Nahtstellen im Code: Die Wurzel legt das Front End ohne `nomovies` mit Modus 4 an (`game/flow.cpp`), das Front End öffnet dafür `ui::MovieScreen` und nach jedem Film den nächsten (Art 5 Fall 6, `ui/frontend/front_end.cpp`); die Logzeile "Video übersprungen: <Pfad>" kommt bis zum fertigen Filmspieler vom Filmbildschirm.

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
- Videos (Entscheidung 13.3, seit der Vorbereitung von Welle 7 durch 13.17 abgelöst; der Rest dieses Punkts gilt nur noch, solange `app/movie_output.cpp` der Platzhalter ist): Bis Meilenstein 7 spielt die Engine keine Videos. Wo das Original eines abspielt (Intro, Zwischenfilme, Abspann), schreibt sie eine Logzeile "Video übersprungen: <Pfad>" und fährt fort, als wäre es zu Ende (Ergebnis wie nach dem Ende bzw. dem Abbruch per Taste). Kein Fehler, kein Warten.

## 10. Grafikweg (Entscheidung)

- Nur `render` ruft OpenGL, und dort nur Dateien `gl_*.cpp` (CMake legt sie in `restta_gl`, die Tests binden sie nie). Die Welt-Spezifikation (W 4.2) sah ein eigenes `world/world_renderer.h` mit GL vor; das entfällt. Die Welt baut Netze auf der CPU (`world/terrain_mesh.h`) und übergibt sie dem Renderer.
- Zwei Wege im Renderer:
  1. CPU-Pipeline wie im Original (R 4.1): Clipping bis 32 Ebenen, Projektion, Nebel, Licht auf der CPU, GL rastert `ScreenVertex` mit `gl_Position = vec4(ndc, 1) / rhw`. Für Oberfläche, HUD, Effekte, Linien und zunächst auch Modelle.
  2. Feste Netze für das Terrain: Kacheln zu 8 mal 8 Zellen als VBO mit 16-Bit-Indizes (W 4.1), Umrechnung und Nebel im Shader. Grund: Im Original gehört das Terrain zum eigenen Code der D3D.dll (R 3.11), und die größte Karte hat 66049 Punkte; sie je Bild über die CPU zu schicken, wäre auf der 7800 GTX unnötig teuer. Ob Modelle später auch diesen Weg nehmen, entscheidet die Messung auf usagi.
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
- Build-Ordner (eine Regel ab Welle 4; Welle 2 baute neben `build/`, in Welle 3 löschten die Pakete ihre Ordner entgegen der damaligen Regel selbst): Architektur-Schritt und Integration bauen in `build/`. Jedes Paket baut nur in `build/<paket>` (z.B. `build/w4-canvas`), nie in `build/` selbst und nie in einem Ordner neben `build/` (`build-<paket>` ignoriert git nicht). Nach dem letzten Prüfschritt löscht das Paket genau seinen Ordner mit vollem Pfad (`rm -rf D:/development/projects/re/re-stta-engine/build/<paket>`), nie per Muster und nie einen anderen Ordner. Builds für andere Systeme sind ausgesetzt (Michael 30.11.: vorerst nur Windows auf Beast); der Code bleibt trotzdem plattformneutral (Windows-API nur in `engine/platform`, kein MSVC-eigenes C++).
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

## 13. Entscheidungen

Entscheidungen 1 bis 5: Michael, 30.11.2026, im Chat; sie gelten für alle Pakete ab Welle 3. Entscheidungen 6 bis 8: vom Orchestrator gesetzt (30.11.), von Michael am 2.12.2026 bestätigt. Entscheidung 9: vom Orchestrator gesetzt (2.12.), bei der Integration von Welle 5 geändert, Bestätigung Michael offen. Entscheidung 10: vom Orchestrator gesetzt (`w5-zugvorlagen`), Bestätigung Michael offen. Entscheidungen 11 bis 14: vom Orchestrator gesetzt (Vorbereitung Welle 6, 3.12.), Bestätigung Michael offen. Entscheidung 15: vom Orchestrator gesetzt (`w6-missionsskript`), Bestätigung Michael offen. Entscheidung 16: vom Orchestrator gesetzt (Integration Welle 6, 3.12.), Bestätigung Michael offen. Entscheidungen 17 bis 20: vom Orchestrator gesetzt (Vorbereitung Welle 7, 3.12.), Bestätigung Michael offen:

| Nr | Entscheidung | eingearbeitet in |
|---|---|---|
| 1 | Tabellen, die nur in der Exe stehen: eigene Tabellen im Repo mit Quellenadresse (Weg a). Nur abgeleitete Namen, Pfade und Zahlen, keine Spieltexte. | Abschnitt 15; Sperren in 14 aufgehoben; `w3-soldat`, `w3-terrain` |
| 2 | Zwischenbilder: Logik fest 30 Hz, gezeichnet wird so schnell wie der Bildschirm, Kamera und Bewegungen werden zwischen den Logikschritten interpoliert. | Abschnitte 3, 4, 10; `core/interp.h`, `app/loop.h`; `w3-loop`, `w3-belegung`, `w3-renderer` |
| 3 | Videos: eigener Indeo-5-Dekoder, aber erst in Meilenstein 7; bis dahin werden Videos übersprungen. | Abschnitte 2, 9, 10, 14; `w3-loop`, `w3-flow`, `w3-config` |
| 4 | Einstellungen: `restta.ini` im Spielordner; vorhandene Registry-Werte des Originals werden beim ersten Start nur gelesen. | Abschnitte 2, 6; `w3-config`, `w3-loop` |
| 5 | Originalfehler: Abstürze und fehlende Prüfungen beheben, Spielregeln und Dateiformate unverändert (Vorgabe, von Michael nicht widersprochen). | Abschnitte 1, 9 |
| 6 | Michael, 2.12.: Ist der Spielordner nicht beschreibbar, liegt `restta.ini` im Benutzerprofil (Windows `%APPDATA%/restta`, sonst `$XDG_CONFIG_HOME/restta` bzw. `~/.config/restta`, macOS `~/Library/Application Support/restta`). | Abschnitte 2, 6; `platform::user_config_dir()` (Vorbereitung Welle 4); Wahl des Orts in `config/settings` (`w4-zusammenbau`) |
| 7 | Michael, 2.12.: Der Kopfkommentar von `restta.ini` ist englisch. | `config/settings.cpp` (`format_settings` schreibt ihn seit `w3-config` englisch und in ASCII) |
| 8 | Michael, 2.12.: Die `.plt`-Kopfzeile mit dem Copyright-Vermerk bleibt als kurze Formatkonstante im öffentlichen Repo, damit Spielstände byte-gleich geschrieben werden. | `game_data/platoon_file.cpp` (`kCopyrightLine`) |
| 9 | Vom Orchestrator gesetzt (Vorbereitung Welle 5, 2.12.), Bestätigung Michael offen: Startpose der Kamera ohne Einheiten (Meilenstein 5): Ziel über der Mitte der Kartenobjekte ohne Himmel (`World::objects_centre`) auf Bodenhöhe, Winkel und Abstand aus den Vorgaben von `input::CameraPose` (Abstand 32,5, Nicken 0,5, Gieren pi). Grund: `c1m1a` hat keine `placement.txt`, im Original führt das Strike-Team die Kamera (`camera_update_47bfa0` mit Auswahl); über der Mitte der Kartenobjekte liegt sicher etwas im Bild, die Kartenmitte zeigt je nach Karte vermutlich nur Boden. Ab Meilenstein 6 folgt die Kamera dem Strike-Team, diese Regel bleibt dann nur für Einsätze ohne Einheiten. **Geändert bei der Integration von Welle 5 (vom Orchestrator gesetzt, Bestätigung Michael offen):** Die Annahme "über der Mitte liegt sicher etwas im Bild" trifft für `c1m1a` nicht zu. Die Mitte (308,8, 199,4) ist freier Hallenboden, das Bild mit und ohne Kartenobjekte war Pixel für Pixel gleich (`welle5-zwischenstand-startpose-13-9-hallenmitte.png`). Neu: Ziel über der Instanz ohne Himmel, deren Hüllkugel höchstens den Startabstand 32,5 m als Radius hat und die der Mitte der Kartenobjekte in der Ebene am nächsten liegt (`World::nearest_object`), auf Bodenhöhe; ohne solche Instanz über der Mitte selbst. In `c1m1a` ist das `TargetBaseBlue11` bei (290,2, 153,7). Winkel und Abstand bleiben wie oben. | `world/camera.h` (`GameCamera::start_pose`), `world/world.h` (`objects_centre`, `nearest_object`), `app/mission_scene.cpp` (`EngineMissionScene::start`); `w5-kamera`, `w5-welt`, Integration |
| 10 | Vom Orchestrator gesetzt (`w5-zugvorlagen`, 2.12.), Bestätigung Michael offen: Die Namen der Vorlagensoldaten (20 Namen und ein Platzhalter in den Tabellen `0x592db0` bis `0x593870`) und der Zugname "OCS Team" (`0x56d4c0`) stehen nur in der Exe, nicht in `LocaleData` (einzige Ausnahme "Johnny" = `line471`). Sie kommen nicht ins Repo; die Tabellen tragen Quellenadresse und Locale-Zeile, den Text liefert eine Namensquelle des Aufrufers (`PresetNameSource`, Tests aus `test::ExeImage`). Ohne Text nimmt der Zug die Vorgaben des Originals ("Name" `0x56afd4`, "PlatName" `0x56d460`) und meldet `preset.no_text`. Offen für Michael: die 22 kurzen Texte wie die Copyright-Zeile (13.8) als Konstanten ins Repo, als Datei im Spielordner wie der Text-Fix `stta-re-locale.txt` (Setup erzeugt sie aus der Exe), oder bei den Vorgaben bleiben. | `game/units/preset_table.h`, `game/units/platoon_presets.h`; Einbau ins Front End in Welle 6 |
| 11 | Vom Orchestrator gesetzt (Vorbereitung Welle 6, 3.12.), Bestätigung Michael offen: Ein Sprechkopf-Dialog endet nach der Länge seines Sprachsamples (Frames durch Rate aus dem WAV-Kopf, in Ticks der Spiel-Uhr gezählt), gleich ob ein Tongerät offen ist. Fehlt die Datei, gilt eine feste Dauer von 3 s (Annahme). Grund: Das Training C1M1A schaltet seine Ziele an den Enden der Dialoge weiter (Logzeilen "C1M1A: End dialog ..." und "TalkingHead dialogue finished" 0x57ace0, im Original gemeldet vom Tonkanal, 0x57a9d0); ohne Gerät (`--nosound`, Prüfläufe) bliebe das Skript sonst stehen, und so läuft der Ablauf auf jedem Rechner gleich schnell. | `audio/voice` (`w6-ton-einsatz`), `mission/controller` (`w6-missionsskript`) |
| 12 | Vom Orchestrator gesetzt (Vorbereitung Welle 6, 3.12.), Bestätigung Michael offen: Jeder Einsatz hat einen `MsvcRand`; seine Saat setzt der Startschalter `--seed N`, ohne Schalter kommt sie aus der Uhrzeit wie `srand(time(NULL))` in `engine_init` (ki-missionen.md 3.7). Prüfläufe (Meilenstein 6 und 7) laufen mit `--seed`, damit KI und Treffer wiederholbar sind. | `app/command_line`, `app/mission_scene` (`w6-zusammenbau`) |
| 13 | Vom Orchestrator gesetzt (Vorbereitung Welle 6, 3.12.), Bestätigung Michael offen: Debug-Befehle der Pakete lesen nur (`units`, `orders`, `objectives`, `bugs`, `hud` ...). Zustand ändert ein Prüflauf nur über die Eingabewege (`click`, `drag`, `key`); Klickziele wie `unit:Reid` oder `world:X,Y` liefern nur den Bildschirmpunkt. Befehle, die Einheiten töten, Ziele setzen, Auswahl oder Ausgang erzwingen, gibt es nicht. Grund: Abnahme von Meilenstein 6 "ohne Cheats, die Siegbedingungen umgehen". | `core/debug_commands.h` (`add_target`), alle Pakete der Welle 6 |
| 14 | Vom Orchestrator gesetzt (Vorbereitung Welle 6, 3.12.), Bestätigung Michael offen: Spielstände (`platoons/*.plt`) schreibt die Engine nach `platoons/` im Spielordner, wenn er beschreibbar ist und kein `--settings` gesetzt ist; mit `--settings` nach `platoons/` neben der Einstellungsdatei, bei nicht beschreibbarem Spielordner nach `platoons/` im Benutzerordner von 13.6. Dieser Ort kommt als erste Wurzel in die Dateischicht, damit das Spiel seine eigenen Stände zuerst liest. Grund: Prüfläufe dürfen in den Testordner nicht schreiben, und unter Program Files ist der Spielordner gesperrt. | `ui/frontend/front_end.h` (`write_platoon`), `app/front_end_host`, `app/engine` (`w6-zusammenbau`) |
| 15 | Vom Orchestrator gesetzt (`w6-missionsskript`, 3.12.), Bestätigung Michael offen: Die Logzeilen "C1M1A: End dialog C1M1A_Dialogue_SSn (...)" (SS3 bis SS13, `0x57ac58` bis `0x57aa2c`) tragen im Original in der Klammer einen Auszug des gesprochenen Dialogs. Im öffentlichen Repo steht dafür "(...)"; der Datentest vergleicht diese Zeilen nur bis zur Klammer. Alle übrigen Logzeilen des Skripts sind wörtlich. Dazu: Knotenauslöser (Nachricht `0x913`, Kette `vehicle_set_node_4a0bf0` -> Zuhörer `0x2a` -> UNIMAN) erkennt `mission::MissionController` je Tick über `NavMesh::region_at`, weil kein Paket den Knoten unter einer Einheit führt. | `mission/scripts/c1m1a.cpp`, `mission/controller.cpp` (`w6-missionsskript`) |
| 16 | Vom Orchestrator gesetzt (Integration Welle 6, 3.12.), Bestätigung Michael offen. Was die Pakete der Welle 6 selbst festgelegt haben und die Integration so übernimmt: (a) Landung des Strike-Teams (`launch_v`, `dispatch_133_497b60`) mit Blick (0, 1, 0) wie im Bericht `w6-einsatzeinheiten`; der Kommentar in `c1m1a.cpp` nennt (1, 0, 0), am Nachbau zu klären. (b) Ziel oder Start außerhalb des Wegnetzes: die Einheit fährt geradeaus (`w6-bewegung`; im Original steht sie). (c) HUD: Bits 24 bis 27 von `hud_enabled` für Modi, Formationen, Auswahl, Ausrüstung; Links- und Rechtsklick geben beide Befehle; Sprechkopf rechtsbündig bei y = 20, Kompass vermutet (`w6-hud`). (d) Waffen: Nahkampf höchstens ein Treffer je Sekunde, Geschossgeschwindigkeit = SPD, Klappziele über Skriptmarken, Waffen schreiben Blick, Zustand und Auftrag stehender Schützen (`w6-waffen`). (e) Ton: 13.11 schließt das Ausblenden des Sprechkopfs (0,25 s, 8 Ticks) ein; ein zweiter Dialog ersetzt den laufenden ohne Ende-Meldung; Effekte zu Ereignissen nur über Regeln der Integration (noch keine gesetzt); der Sprechkopf zählt nur bei laufender Welt (`w6-ton-einsatz`). (f) Indeo 5: Zahlentabellen des Formats in eigener Anordnung im Repo (nur in libavcodec öffentlich), RGBA nach BT.601 mit begrenztem Bereich (`w6-indeo`). (g) Front End: Versionszeile wie das Original "Ver: 1.1"; Level +0x94 vermutet freie Führerplätze (`w6-oberflaeche`). (h) Eingabe im Einsatz über `InputTask::deliver` (`w6-zusammenbau`); die Sperre bei Skriptfahrten hängt noch nicht daran (Kamerafahrten der Skripte sind nicht verbunden, die Kamera folgt der Spielfigur). (i) Marken der Skripte, die kein Paket umsetzt, setzt die Integration um (`app/mission_systems.cpp`, `bridge_signals`): `launch_v`, `poptarget_23b`, `poptarget_241`, `cage_open`, `cage_close`; `poptarget_242`, `camera_yaw`, `mouse_look`, `event_icon` bleiben ohne Wirkung. | `app/mission_systems.*`, `app/engine.cpp`, Pakete der Welle 6 |
| 17 | Vom Orchestrator gesetzt (Vorbereitung Welle 7, 3.12.), Bestätigung Michael offen: Filme. Es gibt genau drei: die Videotabelle der Exe `0x58cf04` hat drei Einträge, die Exe nennt keine weitere AVI (Suche nach `.avi` über die ganze Datei), `fmv/` der Installation und der CD (`troopers.iso`, nur gelesen) enthalten nur `hasbro logo.avi`, `bluetongue logo.avi` und `starship troopers.avi`. Einen Missionsfilm gibt es im Spiel nicht. Die Abnahme "Videos" von Meilenstein 7 gilt darum mit allen drei Filmen (je ein Bild per `shot` während des Films, `starship troopers.avi` ist der Vorspann mit Spielszenen); das Kriterium "ein Missionsfilm" ist nicht erfüllbar und geht als Frage an Michael. Die Filme laufen wie im Original im Front End (Modus 4, Bildschirm 0x32 je Film, danach das Hauptmenü); 13.3 ist aufgehoben. Prüfläufe, die im Hauptmenü beginnen (Meilenstein 4 und 5), starten mit dem Originalschalter `nomovies` oder warten per `waitfor` auf das Hauptmenü. | `game/flow.cpp`, `ui/frontend/front_end.cpp`, `ui/movie_screen.h`, `app/movie_output.h`, `video/movie_player.h`; `w7-film` |
| 18 | Vom Orchestrator gesetzt (Vorbereitung Welle 7, 3.12.), Bestätigung Michael offen: "Sieg führt in den nächsten Einsatz" wie im Original (Tabelle 3.7, `0x402bc8`): Nach einem Training (Global `0x5bb1a4` = 1) führt der Sieg zurück in die Trainingsauswahl 0x31, dort wählt der Spieler das nächste Training (C1M1A, dann C1M1B); nach einem Kampagneneinsatz führt er in die Kampagne 0x28 mit der Nachbesprechung (Seite 2), die den Zug fortschreibt (nächster Level `copy_next_name_d8_4b1700`, Punkte `0x4b18f0`) und `inplay.plt` schreibt; weiter über die Übersicht 0x27 zur Besprechung des nächsten Levels. Belegt wird das im echten Lauf mit C1M1A, Trainingsauswahl, C1M1B; für die Kampagne mit C1M2, wenn das Skript C1M2 in Welle 7 bis zum Sieg spielbar wird, sonst nur mit einem Test über `MissionResult` (Abbruch und Niederlage führen nach Tabelle 3.7 ins Hauptmenü, nicht in die Nachbesprechung; ein echter Lauf der Kampagne braucht also einen Sieg in C1M2). Der echte Lauf für "nächster Einsatz" ist der Trainingsweg C1M1A, Trainingsauswahl, C1M1B. Befund dazu: Die Engine setzte `0x5bb1a4` nie (`EngineFlowHost::campaign_fresh_start` blieb false), darum zeigte die Nachbesprechung nach dem Training den Kampagnenzug (12/12). | `app/flow_host`, `app/front_end_host`, `app/mission_host` (`w7-ablauf`), `ui/frontend/*`, `game/campaign` (`w7-kampagne`) |
| 19 | Vom Orchestrator gesetzt (Vorbereitung Welle 7, 3.12.), Bestätigung Michael offen: Durchlauf aller Einsätze über den Startschalter `--sweep [N]` (eigener Schalter, kein Gegenstück im Original): in einem Prozess alle 25 Level der Leveltabelle in ihrer Reihenfolge, je N Ticks (Vorgabe 300) ab dem ersten Tick des Einsatzes (nicht ab Programmstart, Laden und Übergang zählen nicht), dann Ende des Einsatzes mit Neustart (Ergebnis 4, Tabelle 3.7) auf den nächsten Level, nach dem letzten Programmende mit Exit-Code 0. Vor dem Laden die Logzeile "Durchlauf: Start i/25 NAME", danach je Einsatz eine Zeile mit Ticks, Einheiten, Strike-Team im Wegnetz, Schaden und Toten aus den Ereignissen (`UnitDamaged`, `UnitKilled`) und Fehlern. Kein Absturzschutz im Prozess (keine Ausnahmen, strukturierte Ausnahmen gehörten in `platform`): Ein Absturz beendet den Lauf, die letzte Startzeile im Log nennt den Einsatz; ein Ladefehler beendet mit Exit-Code ungleich 0. Der Durchlauf erzwingt nur das Ende nach N Ticks und ist kein Prüfweg für Siege (13.13). | `app/sweep`, `app/command_line`, `app/engine`, `app/mission_scene` (`w7-ablauf`) |
| 20 | Vom Orchestrator gesetzt (Vorbereitung Welle 7, 3.12.), Bestätigung Michael offen: Einsätze, deren Skript nach Create keine Landung gemeldet hat (Marke `launch_v`) oder die kein Skript haben, setzen das Strike-Team nach `mission/start_positions` sofort ab (ohne Landungsschiff, Formation aus der Tabelle, Blick (0, 1, 0) bis belegt); die Logzeile nennt die Quelle ("Startplatz Tabelle"). Grund: Ohne Skript stand das Strike-Team bei (0, 0) außerhalb der Karte (Befund Integration Welle 6), und Meilenstein 7 verlangt, dass alle 25 Einsätze laufen; die Landungen der Skripte (Landungsschiff, Zeitpunkt) bilden die Skript-Pakete nach, wo sie sie belegen. | `mission/start_positions` (`w7-einsatzstart`), `app/mission_systems.cpp` (Integration) |

Ursprüngliche Fragestellung:

1. **Tabellen, die nur in der Exe stehen**: Typkatalog (214 Einträge, `0x58e9f0`), Ton- und Videotabellen (943 Pfade, `0x597c78`, `0x59e218`, `0x5a3398`, `0x58cf04`), Leveltabelle (25 Einträge, `0x596478`), Klassentabelle der Kartenobjekte (71 Namen, `0x5abd28`), Cursortabelle (`0x565e98`), Stufen- und Ranglisten (`0x56ccb8`, `0x56cfd8`). Wege: (a) eigene kleine Tabellen im Repo mit Quellenadresse (abgeleitete Namen, keine Spieltexte), (b) zur Laufzeit aus der installierten `StarshipTroopers.exe` lesen (Adressen je Stand verschieden, Ordner ohne Exe möglich).
2. **Zwischenbilder**: 30 Bilder pro Sekunde reichen, oder Interpolation für die Kamera?
3. **Videos**: eigener Indeo-5-Dekoder (groß, Risiko), Videos weglassen, oder unter Windows den System-Codec nutzen?
4. **Einstellungsdatei**: `restta.ini` im Spielordner (Vorschlag), Registry nur lesend zur Erstbefüllung.
5. **Originalfehler**: Vorschlag aller Spezifikationen: Abstürze und fehlende Prüfungen beheben, Spielregeln und Dateiformate unverändert.

## 14. Wellen

Welle 1 war die Grundlage (Stand in `docs/engine.md`). Jede Welle enthält nur Pakete, die gleichzeitig baubar sind und verschiedene Dateien ändern. Ein Paket hängt nur von der Grundlage, den Headern aus Abschnitt 7 und Paketen früherer Wellen ab.

### Welle 2 (16 Pakete, reine Logik und Formate, fertig)

| Paket | Inhalt | Dateien | Spez.-Pakete |
|---|---|---|---|
| `w2-kern` | Uhr, Zeitgeber, Task-Kern | `core/frame_clock.cpp`, `core/tasks.cpp`, `core/timers.cpp` | S Uhr, Zeitgeber, Task-Kern |
| `w2-ini` | INI, CRT-Leseregeln | `data/ini.cpp`, `data/scan.h/.cpp` | D P1, P2 |
| `w2-pow` | POW, Textdatei-Zwischenspeicher | `data/pow.cpp`, `data/text_cache.h/.cpp` | D P6 (POW), P9 (Cache), W W1 |
| `w2-ppm` | PPM P6/P7, Mip-Kette | `assets/image.cpp` | G PPM, R R2 |
| `w2-modelle` | PDO, Schlüsselpools, Materialliste, Längenwort | `assets/pdo.*`, `assets/anim_keys.*`, `assets/materials.*`, `data/blob.*` | G Schlüsselpools, PDO; D P6 (Längenwort) |
| `w2-gl` | GL-2.1-Grundlage, Mischarten, Shaderpaar, Testprogramm | `render/gl_api.*`, `render/gl_backend.*`, `tools/render/gltest.cpp` | R R1 |
| `w2-rmath` | Ansichtszustand, Projektion, Nebel, Clipping, Licht | `render/scene_state.*`, `projection.*`, `clip.*`, `lighting.*` | R R4, R5, Licht aus R8 |
| `w2-queue` | Durchgangstabelle, Warteschlange, Sortierfächer | `render/passes.*`, `render/draw_queue.*` | R R6 (ohne GL) |
| `w2-wav` | WAV, MS ADPCM | `audio/wav.*`, `audio/adpcm.*` | T T1 |
| `w2-mixer` | Räumlichkeit, Mischer | `audio/spatial.*`, `audio/mixer.*` | T T4, T5 |
| `w2-avi` | AVI-Demuxer | `video/avi.*` | T T9 |
| `w2-eingabe` | Takt-Abtastung, Cursor-Abbildung, Tastaturlage, Textfeld | `input/input_frame.*`, `input/cursor.*`, `input/keyboard_layout.*`, `input/text_edit.*` | E E2, E3 (ohne Bildtabelle), E4 |
| `w2-plattform` | Rohbewegung, Cursormodus, Bildschirmmodi | `platform/win32.cpp`, `platform/sdl2.cpp`, `tools/core/platformtest.cpp` | E E1, R R9 (Plattformteil) |
| `w2-welt` | Einheiten, Höhenfeld, Kugelbaum, Sichtpyramide | `world/units.h`, `world/heightfield.*`, `world/sphere_tree.*`, `world/frustum.*` | W W3, W4, Pyramide aus W6 (mit erfundenen Daten) |
| `w2-einheiten` | `st_db_attr.txt`, `st_weaponmods.txt`, `st_promote.txt` | `game/units/attr_table.*`, `weapon_mods.*`, `promote_table.*` | O E2, E3, Parser aus E4 |
| `w2-nav` | Wegnetz-Datei, Formationen-Datei | `nav/nav_file.*`, `ai/formation_file.*` | K P1, Parser aus P7 |

Vorbereitung Welle 3 (Architektur-Schritt, nicht als Paket): CRT-Leseregeln zusammengeführt (`data::Scanner`; `CrtScanner` aus `attr_table.h` und die beiden `Scan`-Klassen in `nav_file.cpp`, `formation_file.cpp` entfallen), ein `FourCC` (`core/fourcc.h`), `nav`/`ai`-Parser auf `Result<T>` mit `load_*`, `TypeId`/`kTypeCount` nach `game/units/unit_types.h`, `core/interp.h`, `app/loop.h` mit `add_draw`, `tests/exe_image.h`, Build-Ordner `build/<paket>`.

### Welle 3 (14 Pakete, baut auf Welle 2)

Aufträge mit vollständigem Text: `work/welle3.json` des Haupt-Checkouts (nicht im Repo). Die Dateilisten sind überschneidungsfrei.

| Paket | Inhalt | Dateien (unter `engine/`) | hängt ab von |
|---|---|---|---|
| `w3-loop` | Hauptschleife mit Zwischenbildern, Startschalter, Startablauf, Logmarken, `app::Engine`, `main.cpp` | `app/loop.cpp`, `app/tick_runner.*`, `app/command_line.*`, `app/startup.*`, `app/engine.*`, `core/profile.*`, `main.cpp`, `tests/app/test_tick_runner.cpp`, `tests/app/test_command_line.cpp` | `w2-kern` |
| `w3-flow` | Blende, Übergang, Ablaufsteuerung (Wurzel) gegen `FlowHost`, Filmzustände übersprungen | `game/fade.*`, `game/transition.*`, `game/flow.*`, `tests/game/test_fade.cpp`, `test_transition.cpp`, `test_flow.cpp` | `w2-kern` |
| `w3-text` | Locale mit Text-Fix, Missionstexte, `interface.txt` | `game_data/locale.*`, `game_data/mission_text.*`, `game_data/mission_interface.*`, `tests/game_data/test_locale.cpp`, `test_mission_text.cpp`, `test_mission_interface.cpp` | `w2-ini` |
| `w3-plt` | Spielstand `.plt` lesen und schreiben | `game_data/platoon_file.*`, `tests/game_data/test_platoon_file.cpp` | `w2-ini` |
| `w3-config` | `GameOptions`, `restta.ini`, Altwerte aus der Registry | `config/options.cpp`, `config/settings.*`, `config/legacy_registry.*`, `platform/registry.h`, `platform/win32_system_registry.cpp`, `platform/posix_registry.cpp`, `tests/config/test_options.cpp`, `test_settings.cpp` | `w2-ini` |
| `w3-b2d` | B2D-Dokument, Schrifttabelle, Werkzeug `b2d_compose` | `assets/b2d.*`, `assets/font.*`, `tools/assets/b2d_compose.cpp`, `tests/assets/test_b2d.cpp`, `test_font.cpp` | `w2-ini`, `w2-ppm` |
| `w3-tex` | Texturregister, GL-Texturbackend, Werkzeug `texview` | `gfx/texture_registry.*`, `render/gl_texture_backend.*`, `tools/render/texview.cpp`, `tests/gfx/test_texture_registry.cpp` | `w2-ppm`, `w2-gl` |
| `w3-sound` | sounddef, Musikstrom | `audio/sound_def.*`, `audio/music_stream.*`, `tests/audio/test_sound_def.cpp`, `test_music_stream.cpp` | `w2-ini`, `w2-wav`, `w2-mixer` |
| `w3-terrain` | Kartendatei `terrain.ter`, `dobjsample.dat`, Klassentabelle (Exe), Modell-Strahltest, Prüfungen an echten Karten | `world/terrain_file.*`, `world/model_tree.*`, `world/object_class_table.*`, `tests/world/test_terrain_file.cpp`, `test_model_tree.cpp`, `test_world_maps.cpp`, `test_object_class_table.cpp` | `w2-pow`, `w2-welt` |
| `w3-renderer` | Renderer-Fassade: Polygone, Linien, HUD, Flush über GL, Anzeige | `render/renderer.h`, `render/gl_renderer.cpp`, `render/display.*`, `tools/render/scenetest.cpp`, `tests/render/test_display.cpp` | `w2-gl`, `w2-rmath`, `w2-queue` |
| `w3-ui` | Widget-Baum, Knopf, Eingabefeld, Canvas mit `RecordingCanvas` | `ui/canvas.*`, `ui/widget.*`, `ui/button.*`, `ui/editbox.*`, `tests/ui/test_widget.cpp`, `test_button.cpp`, `test_editbox.cpp` | `w2-eingabe` |
| `w3-belegung` | Tastenbelegung im Einsatz, Kamerasteuerung mit interpolierbarer `CameraPose` | `input/bindings.*`, `input/camera_control.*`, `tests/input/test_bindings.cpp`, `test_camera_control.cpp` | `w2-eingabe` |
| `w3-soldat` | Soldat und Unit-Zeile, Ausrüstung, Schaden, Exe-Tabellen der Einheiten (Tragfähigkeit, Aufrüstungen, Stufen, Ränge) | `game/units/soldier.*`, `game/units/loadout.*`, `game/units/damage.*`, `game/units/loadout_table.*`, `game/units/rank_table.*`, `tests/game/test_soldier.cpp`, `test_loadout.cpp`, `test_damage.cpp`, `test_unit_tables.cpp` | `w2-einheiten` |
| `w3-navnetz` | Navigationsnetz aus der Wegnetz-Datei | `nav/nav_mesh.*`, `tests/nav/test_nav_mesh.cpp` | `w2-nav` |

### Welle 4 (10 Pakete, baut auf Welle 3, Meilenstein 3 und erster Ton)

Ziel: `restta` zeigt das Hauptmenü und lässt sich mit Maus und Tastatur durch die Menüs bis zur Missionsauswahl bedienen (Training und Kampagne), mit Schrift, Bildern, Cursor, Blende und möglichst Menüton. Aufträge mit vollständigem Text: `work/welle4.json` des Haupt-Checkouts (nicht im Repo). Die Dateilisten sind überschneidungsfrei; jedes Paket baut allein (Abhängigkeiten auf Nachbarpakete nur über die eingefrorenen Header aus Abschnitt 7 und Attrappen). Das echte Zusammenspiel samt Klickfolge im Fenster prüft die Integration von Welle 4.

| Paket | Inhalt | Dateien (unter `engine/`) | hängt ab von |
|---|---|---|---|
| `w4-zusammenbau` | `app::Engine` setzt `FlowHost` um (Wurzel aus `game/flow`, Startablauf nutzt die Videotabelle), besitzt `Settings` (`restta.ini`, Benutzerordner nach 13.6), `LocaleTable`, Renderer mit `TextureRegistry` und `GlTextureBackend`, `InputSampler`; Eingabe-Phase an einen Empfänger, Zeichenebenen Oberfläche und Blende, `FrontEndHost` der Engine, Startschalter `--click`, `--key`, `--shot`, `--settings`; Wünsche an `loop.h` | `app/engine.*`, `app/startup.*`, `app/flow_host.*`, `app/front_end_host.*`, `app/command_line.*`, `app/screenshot.*`, `app/loop.h`, `app/loop.cpp`, `main.cpp`, `config/settings.*`, `tests/app/test_engine_flow.cpp`, `test_startup.cpp`, `test_command_line.cpp`, `tests/config/test_settings.cpp` | `w3-loop`, `w3-flow`, `w3-config`, `w3-text`, `w3-tex`, `w3-renderer` |
| `w4-canvas` | Canvas-Adapter auf den Renderer, Schrift-Layout und Zeichnen (`FontSet`), Werkzeug `restta_menushot` | `render/canvas_renderer.cpp`, `render/canvas_clip.*`, `ui/text.cpp`, `tests/ui/test_text.cpp`, `tests/render/test_canvas_clip.cpp`, `tools/render/menushot.cpp` | `w3-b2d`, `w3-tex`, `w3-renderer`, `w3-ui` |
| `w4-bildschirme` | `ui::ScreenManager` (setzt `ScreenHost` um: Stapel, Blende, Schließen mit Ergebnis, B2D-Rahmen als Widgets), Ladebildschirm | `ui/screen_manager.*`, `ui/frame_widget.*`, `ui/loading_screen.*`, `tests/ui/test_screen_manager.cpp`, `test_frame_widget.cpp`, `test_loading_screen.cpp` | `w3-ui`, `w3-b2d`, `w3-flow` |
| `w4-frontend` | Front-End-Task `0x22`, Hauptmenü `0x23`, Trainingsauswahl `0x31`, Kampagnenseiten bis zur Missionsauswahl, Knopfnamen `0x58bb28` und Rahmenliste `0x58b948` als Exe-Tabellen | `ui/frontend/*` (Präfix), `tests/ui/test_frontend_*.cpp` (Präfix) | `w3-ui`, `w3-text`, `w3-plt`, `w3-flow` |
| `w4-cursor` | Cursortabelle `0x565e98`, Animation, Zeichnen, Tooltip | `ui/cursor.cpp`, `ui/cursor_table.*`, `tests/ui/test_cursor.cpp` | `w3-ui`, `w3-b2d`, `w2-eingabe` |
| `w4-level` | Leveltabelle `0x596478`, Levelnamen der Trainingsknöpfe | `mission/level_table.cpp`, `tests/mission/test_level_table.cpp` | `w3-text` |
| `w4-typkatalog` | Typkatalog `0x58e9f0`, `TypeCatalog`, Modellnamen | `game/units/type_catalog.cpp`, `game/units/type_catalog_table.cpp`, `game/units/model_names.*`, `tests/game/test_type_catalog.cpp`, `test_model_names.cpp` | `w3-plt`, `w3-text` |
| `w4-zug` | ein Leser der Unit-Zeile: `Soldier` aus und nach `game_data::SavedUnit`, der Textcodec in `soldier` entfällt | `game/units/soldier.*`, `tests/game/test_soldier.cpp`, `test_platoon_soldier.cpp` | `w3-soldat`, `w3-plt` |
| `w4-ton` | Effekt-, Musik- und Sprachtabellen der Exe, `audio::SoundSystem`, Werkzeug `restta_soundtest` | `audio/sound_system.cpp`, `audio/sound_tables.*`, `tests/audio/test_sound_system.cpp`, `test_sound_tables.cpp`, `tools/audio/soundtest.cpp` | `w3-sound`, `w2-mixer`, `w2-wav` |
| `w4-methodik` | erste Fassung von `docs/methodik.md` (Meilenstein 9) | `docs/methodik.md` | keine |

Verbindungen, die erst die Integration von Welle 4 herstellt (jedes Paket baut allein): `register_front_end_class` und `ScreenManager` in `FrontEndHost::make_screens`, `FontSet` und `CanvasRenderer` als Text und Zeichenfläche, `MouseCursor` als oberste Ebene, `SoundSystem` am Ton-Gerät und hinter `FrontEndHost::play_effect`/`play_music`, `TypeCatalog` für `check_platoon_types`, `level_table()` und `training_levels()` hinter `FrontEndHost`.

### Welle 5 (11 Pakete, baut auf Welle 4, Meilenstein 5 und Vorarbeit für 6 und 7)

Ziel: Meilenstein 5 "Welt". `restta --click ...` führt vom Hauptmenü über Training bis C1M1A; nach dem Ladebildschirm zeigt ein `--shot` die Karte mit Terrain und Kartenobjekten (nicht schwarz, nicht einfarbig), ein zweiter `--shot` nach Kamerabewegung per `--key` (Ziffernblock) ist sichtbar anders. Sieben Pakete tragen den Meilenstein, vier bereiten Meilenstein 6 und 7 vor und hängen an nichts aus dieser Welle. Aufträge mit vollständigem Text: `work/welle5.json` des Haupt-Checkouts (nicht im Repo). Die Dateilisten sind überschneidungsfrei; jedes Paket baut allein (Abhängigkeiten auf Nachbarpakete nur über die eingefrorenen Header aus Abschnitt 7 und Attrappen). Das echte Zusammenspiel prüft die Integration von Welle 5.

| Paket | Inhalt | Dateien (unter `engine/`) | hängt ab von |
|---|---|---|---|
| `w5-einsatz` | Einsatz-Task Klasse 4: Anlegen nach LaunchTeam, Ladeschritte mit Fortschritt über den Übergang, Einhänger, Ende mit Ergebnis an die Wurzel | `mission/mission_task.cpp`, `tests/mission/test_mission_task.cpp` | `w2-kern`, `w3-flow`, `w4-level` |
| `w5-einsatz-eingabe` | `input::MissionInput` (InputFrame zu Kamerasteuerung und Aktionen, Bildrand, Ziehen, Rad, Ziffernblock), Eingabe-Task Klasse 2 | `input/mission_input.*`, `input/input_task.*`, `tests/input/test_mission_input.cpp`, `test_input_task.cpp` | `w2-eingabe`, `w3-belegung`, `w2-kern` |
| `w5-kamera` | `make_camera_view`, `GameCamera` (Augpunkt, Grenzen, Boden, Startpose), Konvention per Test | `world/camera.cpp`, `tests/world/test_camera.cpp` | `w2-welt`, `w2-rmath`, `w3-belegung`, `w3-terrain` |
| `w5-terrainnetz` | `build_terrain_batch` (Kacheln 8 x 8 Zellen, zwei Stapel, UV-Tabellen, Texturpfade), `visible_tiles` | `world/terrain_mesh.cpp`, `tests/world/test_terrain_mesh.cpp` | `w2-welt`, `w3-terrain` |
| `w5-terrain-gl` | `TerrainRenderer`: feste Puffer, Shader mit Tiefe und Nebel wie die CPU-Pipeline, Mischung der Stapel; Werkzeug `restta_terrainshot` | `render/gl_terrain.cpp`, `tools/render/terrainshot.cpp` | `w2-gl`, `w2-rmath`, `w3-renderer`, `w3-tex` |
| `w5-welt` | `World`: Karte laden, Kartenobjekte und Himmel über `SceneSink`, Bodenhöhe, Strahltest; Werkzeug `restta_mapshot` | `world/world.cpp`, `world/map_objects.*`, `tests/world/test_world.cpp`, `test_map_objects.cpp`, `tools/world/mapshot.cpp` | `w2-welt`, `w3-terrain`, `w2-rmath`, `w3-tex`, `w3-renderer` |
| `w5-zusammenbau` | `app::EngineMissionHost`, Zeichenebene Welt, Ladebildschirm im Übergang, Tooltip und Ladegruppen im `FrontEndHost` der Engine, `Window::center`, Stellen für Klasse 4, Klasse 2, Szene und `TerrainRenderer` | `app/engine.*`, `app/mission_host.*`, `app/front_end_host.*`, `app/command_line.*`, `platform/platform.h`, `platform/win32.cpp`, `platform/sdl2.cpp`, `tests/app/test_mission_host.cpp`, `test_command_line.cpp`, `test_front_end_integration.cpp` | `w4-zusammenbau`, `w4-bildschirme`, `w4-frontend`, `w4-cursor`, `w4-ton` |
| `w5-modellbib` (M6) | `gfx::ModelLibrary` (PDO, Pools, Materialtexturen, Zwischenspeicher), `render/mesh_draw` (Licht, Rückseiten, Knotennebel über `SceneSink`); Werkzeug `restta_modelshot` | `gfx/model_library.*`, `render/mesh_draw.*`, `tests/gfx/test_model_library.cpp`, `tests/render/test_mesh_draw.cpp`, `tools/render/modelshot.cpp` | `w2-modelle`, `w2-rmath`, `w3-tex`, `w3-renderer` |
| `w5-anim` (M6) | Schlüsselspuren abtasten, Pose je Knoten, `AnimationPlayer` mit Zeit in Ticks und Zwischenbildern | `game/anim/animation.*`, `tests/game/test_anim.cpp` | `w2-modelle` |
| `w5-missionsdateien` (M6) | `placement.txt`, Einheiten- und Bug-Datendateien (PLParser, Schlüsseltabelle `0x56aef8`), `bh_*.txt` | `mission/mission_files.*`, `mission/bughole_file.*`, `tests/mission/test_mission_files.cpp`, `test_bughole_file.cpp` | `w2-ini`, `w4-typkatalog`, `w4-level` |
| `w5-zugvorlagen` (M7) | Vorlagen- und Gesichtertabellen `0x593060` bis `0x593870`, `0x592488`, neuer Zug wie `platoon_new_preset_4af160`, byte-gleich geschrieben | `game/units/preset_table.*`, `game/units/platoon_presets.*`, `tests/game/test_preset_table.cpp`, `test_platoon_presets.cpp` | `w3-plt`, `w4-zug`, `w3-soldat`, `w4-typkatalog` |

Verbindungen, die erst die Integration von Welle 5 herstellt (jedes Paket baut allein):

1. Klassen eintragen über `Engine::add_class_registrar`: Klasse 4 mit `mission::register_mission_class(kernel, engine_mission_host)`, Klasse 2 mit `input::register_input_task_class(kernel)`.
2. Szene des Einsatzes in `app/mission_scene.h/.cpp` (neu bei der Integration), erzeugt über den Einhänger `make_scene` von `EngineMissionHost`, setzt `mission::MissionScene` um. Ladeschritte: Welt (`World::load` mit `TextureRegistry::get_id`), Terrainnetz (`build_terrain_batch` aus `world.map()` und `world.heightfield()`, dann `TerrainRenderer::upload` mit dem Texturrückruf der Engine), Kamera (`GameCamera` auf `world.heightfield()` mit `set_ground_height` an `World::ground_height`, `CameraControl::cut(start_pose(objects_centre))`). `input`: `MissionInput::tick` mit `CameraControl` und `GameCamera`, danach `CameraControl::publish` in ein `Interpolated<CameraPose>`. `draw`: `make_camera_view(pose.at(t), logische Größe der Anzeige)`, `RendererSceneSink(renderer, &terrain)`: `set_view`, `draw_terrain(visible_tiles(batch, frustum))`, `World::draw`, `flush(false)`, `flush_alpha()`. `outcome`: bis Meilenstein 6 immer `Running`.
3. `TerrainRenderer` als Mitglied der Engine (Freigabe vor `Renderer::shutdown`), Texturrückruf wie beim Renderer.
4. Logzeilen für die Abnahme: Einsatz geladen (Bild und Tick), je `--shot` im Einsatz die Zählungen (`WorldDrawStats`, `TerrainDrawStats`).
5. Lauf für Meilenstein 5: Klickfolge Training aus Welle 4, dann `--shot` nach dem Laden, `--key KpMinus` (Zoomstufe 3, Abstand 50) und ein zweites `--shot`; Prüfskript (Standardbibliothek): beide Bilder nicht schwarz und nicht einfarbig, mittlere Abweichung zwischen ihnen deutlich über 0. Bildvergleich gegen das Original (`3175-d3d-off-95s.png`) für das Vorzeichen der Großtextur-v und das senkrechte Sichtfeld.

### Welle 6 (11 Pakete, baut auf Welle 5, Meilenstein 6 und Vorarbeit für 7)

Ziel: Meilenstein 6 "Spiel": ein geskripteter Lauf (`--script` mit `click`, `drag`, `key`, ohne Cheats, Entscheidung 13.13) durch das Training C1M1A bis zum Sieg, belegt durch die Logmarke des Missionsskripts "C1M1A: Mission completed" (`0x57af88`, danach `>[MISSIONCONTROLLER] ... SUCCESS!!` `0x584fbc`) und ein Bild des Endbildschirms; Einheiten bewegen sich auf Befehl, Waffen schießen, Bugs handeln per KI. Aufträge mit vollständigem Text: `work/welle6.json` des Haupt-Checkouts (nicht im Repo). Die Dateilisten sind überschneidungsfrei; jedes Paket baut allein und testet gegen die eingefrorenen Header aus Abschnitt 7 und Attrappen. Zusammengesteckt wird bei der Integration (Verbindungen unten).

Kritischer Pfad (Zielkette von C1M1A, `docs/engine.md` Vorbereitung Welle 6): Einheiten anlegen und zeichnen, Bewegung mit Halt, Verhaltensmodi, Waffen auf Zielscheiben und den Arbeiter-Bug im Käfig, Sprechkopf-Dialoge mit Ende, HUD-Knöpfe und Gesten, Skript C1M1A. Nicht auf dem Pfad und darum nachrangig: Wanzenlöcher und Bug-KI über den Arbeiter-Bug hinaus, Einheiten aller 25 Einsätze, Front-End-Nacharbeit außer den Kommas, Indeo 5 (Meilenstein 7).

| Paket | Inhalt | Dateien (unter `engine/`) | hängt ab von |
|---|---|---|---|
| `w6-einheit` | Einheiten zeichnen: Modell je Typ über `gfx::ModelLibrary`, Animation je `UnitAnim` über `game::anim`, Zeichnen über `render/mesh_draw` und `SceneSink` mit Zwischenbildern; Werkzeug `restta_unitshot` | `game/units/unit_draw.*`, `game/units/unit_anim_table.*`, `tests/game/test_unit_draw.cpp`, `tools/game/unitshot.cpp` | `w5-modellbib`, `w5-anim`, `w4-typkatalog` |
| `w6-einsatzeinheiten` | Einheiten des Einsatzes anlegen (Strike-Team aus dem Zug, `placement.txt`, Knoten des Wegnetzes, Sonderfiguren per Label, Werte aus Typkatalog und `st_db_attr`), Kameragruppen (`GameCamera::set_members`, Kamera folgt dem Strike-Team), Debug `units`, Klickziel `unit:` | `mission/units.*`, `world/camera.cpp`, `tests/mission/test_units.cpp`, `tests/world/test_camera_groups.cpp` | `w5-missionsdateien`, `w5-zugvorlagen`, `w5-kamera`, `w3-navnetz` |
| `w6-bewegung` | Wegsuche wie `fn_48b3c0` (Manhattan-h), Route abfahren (`0x49d030`, `0x49d180`), Formationen, Bewegung je Tick mit Bodenhöhe, Halt und Ankunft (Ereignisse `UnitArrived`, `UnitStopped`), Debug `orders`, `path` | `nav/path.*`, `mission/move.*`, `tests/nav/test_path.cpp`, `tests/mission/test_move.cpp` | `w3-navnetz`, `w2-nav`, `w5-welt` |
| `w6-waffen` | Ausrüsten, Feuern je Tick (Auftrag Attack, Verhaltensmodus), Treffer über `World::raycast` und Einheitenkreise, Schaden nach `game/units/damage.h` und `st_weaponmods`, Geschosse mit Zwischenbildern, Debug `weapons` | `game/weapons.*`, `game/projectiles.*`, `game/weapon_table.*` (falls Exe-Werte nötig), `tests/game/test_weapons.cpp`, `tests/game/test_projectiles.cpp` | `w3-soldat`, `w2-einheiten`, `w5-welt` |
| `w6-bugs` | Bug-KI (Zielwahl `target_find_nearest_423260`, Zustände `target_state_step_4361e0`, Nahkampf), Wanzenlöcher nach `bh_*.txt` (Modi, Zeitgeber in ms, Typverteilung), Debug `bugs` | `ai/bug_ai.*`, `mission/bugholes.*`, `tests/ai/test_bug_ai.cpp`, `tests/mission/test_bugholes.cpp` | `w5-missionsdateien`, `w3-navnetz`, `w5-welt` |
| `w6-missionsskript` | Missionssteuerung (`MissionController` setzt `ScriptHost` um: Status, Logzeilen MISSCONT, Ausgang, Dialoge, Einhänger zur Engine), Registrierung je `script_class`, Skript C1M1A nach `0x4e6b20`, `0x4e7680`, `0x4e7bd0` mit Dialogtabelle, Debug `objectives` | `mission/controller.*`, `mission/script_registry.*`, `mission/scripts/*` (Präfix), `tests/mission/test_controller.cpp`, `tests/mission/test_c1m1a.cpp` | `w4-level`, `w3-navnetz` |
| `w6-hud` | HUD des Einsatzes aus den B2D-Rahmen (Einheitenleiste, Befehls- und Modusknöpfe, Zielzeile, Sprechkopf), Gesten (Klick wählt, Rahmen, Rechtsklick befiehlt), Belegung (`input::Action` Befehle, Trupps, Formationen) an `CommandSink`, Ebene für die Debug-Schnittstelle, Debug `hud`; Werkzeug `restta_hudshot` | `ui/ingame/*` (Präfix), `tests/ui/test_ingame_*.cpp` (Präfix), `tools/ui/hudshot.cpp` | `w4-bildschirme`, `w4-cursor`, `w3-ui`, `w3-b2d` |
| `w6-ton-einsatz` | Sprache und Sprechköpfe (`DialogueDef` zu Sprachdatei, Länge nach 13.11), 3D-Hörer an der Kamera, Ladegruppen des Einsatzes, Brücke Ereignisse zu Effekten und Musik (`app/mission_audio`), Debug `sounds` | `audio/voice.*`, `audio/listener.*`, `app/mission_audio.*`, `tests/audio/test_voice.cpp`, `tests/audio/test_listener.cpp`, `tests/app/test_mission_audio.cpp` | `w4-ton`, `w2-mixer`, `w3-sound` |
| `w6-oberflaeche` | Front-End-Nacharbeit: Komma-Glyphe (Fehler beim Zeichnen, `ui/text.cpp`), Seiten und Inhalt der Besprechung `0x28` (Karte, Text, Zugplätze), Tooltips, Versionszeile, Ladegruppen, Züge schreiben über `FrontEndHost::write_platoon` | `ui/frontend/*` (Präfix), `ui/text.cpp`, `tests/ui/test_frontend_*.cpp` (Präfix), `tests/ui/test_text.cpp` | `w4-frontend`, `w4-canvas`, `w5-zugvorlagen` |
| `w6-zusammenbau` | Einsatzrahmen: `--mission NAME`, `--seed N`, Engine-Seite der Ergänzungen an `MissionHost` (Tick ohne Pause, Ladetexte, Schlussblende) und `FrontEndHost::write_platoon` (13.14), Klickziele in `click`/`drag`/`waitfor ui`, Eingabe über `InputTask::deliver` entscheiden, Texturen beim Ende des Einsatzes freigeben, Szene mit `UnitList`, `EventQueue`, `MsvcRand` und Phasengerüst vorbereiten | `app/engine.*`, `app/mission_host.*`, `app/mission_scene.*`, `app/front_end_host.*`, `app/command_line.*`, `app/debug_engine.cpp`, `app/debug_console.*`, `app/flow_host.*`, `mission/mission_task.cpp`, `game/flow.*`, `tests/app/test_command_line.cpp`, `test_mission_host.cpp`, `test_engine_flow.cpp`, `tests/mission/test_mission_task.cpp`, `tests/game/test_flow.cpp` | `w5-zusammenbau`, `w5-einsatz`, Debug-Schnittstelle |
| `w6-indeo` (M7) | Indeo-5-Dekoder (T T10) für die Videos der Installation, eigene Fassung (ffmpeg nur lesen); Werkzeug `restta_movieshot` schreibt Einzelbilder als PNG | `video/indeo5.*`, `video/indeo5_tables.cpp`, `tests/video/test_indeo5.cpp`, `tools/video/movieshot.cpp` | `w2-avi` |

Verbindungen, die erst die Integration von Welle 6 herstellt (jedes Paket baut allein):

1. Szene (`app/mission_scene`, vorbereitet von `w6-zusammenbau`): Ladeschritte nach Karte, Terrainnetz und Kamera zusätzlich Wegnetz (`nav::load_nav_file`, `NavMesh::build`), Missionsdateien (`mission::load_*`), Einheiten (`mission/units`), Waffen ausrüsten (`game::WeaponSystem`), Wanzenlöcher (`mission/bugholes`), Missionssteuerung mit Skript (`mission/controller`, `script_registry`), HUD (`ui/ingame`), Ton des Einsatzes (`app/mission_audio`). Reihenfolge wie `fn_4edb00` (ki-missionen.md 3.1).
2. Je Tick: Phase Input `EventQueue::begin_tick`, HUD und Gesten, dann `MissionInput` mit Kamera; Phase A Bewegung und Geschosse, B Bug-KI und Wanzenlöcher, C Waffen und Schaden, D Missionssteuerung und Skript, E Aufräumen (tote Einheiten, Ton-Brücke). `MissionScene::outcome` aus `MissionStatus::outcome`.
3. Je Bild: Terrain, Kartenobjekte, Einheiten (`unit_draw`), Geschosse, dann HUD in der Ebene Oberfläche; die HUD-Ebene meldet sich über `DebugConsole::add_layer_source` an (Wunsch Abnahme 3.12.), die Debug-Befehle der Pakete über `debug::active()`.
4. Kamera: `GameCamera::set_members` aus der `UnitList` (Strike-Team), Startpose über dem Strike-Team statt 13.9, sobald Einheiten da sind.
5. Abnahme: `tools/restta-scripts/c1m1a-sieg.txt` (Gerüst aus der Vorbereitung) mit `--mission C1M1A --seed 1` bis "C1M1A: Mission completed" und Bild des Endbildschirms; dazu der Lauf über das Menü (`tools/restta-scripts/c1m1a.txt`) für Meilenstein 5.

Umgesetzt bei der Integration von Welle 6 in `app/mission_systems.h/.cpp` (`MissionSystems`, an die Szene gehängt über `EngineMissionScene::attach`, Abbau vor Welt und Laufzeitzustand); Einzelheiten und Brüche in `docs/engine.md` Abschnitt "Welle 6".

### Welle 7 (10 Pakete, baut auf Welle 6, Meilenstein 7)

Ziel: Meilenstein 7 "Kampagne spielbar": alle 25 Einsätze laden und laufen je mindestens 300 Ticks ohne Absturz (`--sweep`, Log je Einsatz, 13.19); Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite (13.18); `.plt`-Spielstände werden geschrieben und vom eigenen Leser byte-gleich gelesen; Besprechungen mit Karte, Text und Zugplätzen; die Filme laufen über den eigenen Indeo-5-Dekoder (13.17: es gibt nur die drei Intro-Filme). Aufträge mit vollständigem Text: `work/welle7.json` des Haupt-Checkouts (nicht im Repo). Die Dateilisten sind überschneidungsfrei; kein `RESTTA_ONLY`-Ausdruck trifft eine Quelle eines anderen Pakets (maschinell geprüft, auch für künftige Dateien unter `ui/frontend/` und `ui/ingame/`). `mission/controller.*`, `mission/script_registry.*`, `mission/script.h` und `app/mission_systems.*` gehören keinem Paket, sie ändert die Integration. Später (Welle 8): Missionsskripte C2M1 bis C3M7 und ENDGAME (Klassen 15 bis 29, die Einsätze laufen bis dahin ohne Ziele), Läufe auf usagi, Linux und macOS.

| Paket | Inhalt | Dateien (unter `engine/`) | hängt ab von |
|---|---|---|---|
| `w7-film` | Filmspieler (`video::MoviePlayer`: AVI, Indeo 5, PCM und MS ADPCM, Zeit von außen), `app::EngineMovieOutput` (Streaming-Textur, Tonstrom im Mischer), Abbruch im Filmbildschirm 0x32 wie das Original, Debug `movie` | `video/movie_player.cpp`, Rümpfe in `ui/movie_screen.h`, `app/movie_output.*` (Header nur privat), `tests/video/test_movie_player.cpp`, `tests/ui/test_movie_screen.cpp`, `tests/app/test_movie_output.cpp` | `w6-indeo`, `w2-avi`, `w2-wav`, `w2-mixer`, `w4-ton`, `w3-tex`, `w4-canvas` |
| `w7-einsatzstart` | Startplätze aller 25 Einsätze (Tabelle mit Beleg, `resolve_start`), Bug-Daten der Platzierung, Debug `start` | `mission/start_positions.cpp`, `mission/start_positions_table.cpp`, `mission/units.*`, `tests/mission/test_start_positions.cpp`, `tests/mission/test_units.cpp` | `w6-einsatzeinheiten`, `w5-missionsdateien`, `w3-navnetz`, `w5-welt`, `w4-level` |
| `w7-ablauf` | `--sweep [N]` (13.19), Ergebnis des Einsatzes an das Front End (`MissionResult`), Trainingsweg nach dem Sieg (0x5bb1a4, 13.18), Ende des Einsatzes von außen, Debug `sweep`, `result` | `app/sweep.*`, `app/command_line.*`, `app/engine.*`, `app/mission_host.*`, `app/mission_scene.*`, `app/flow_host.*`, `app/front_end_host.*`, `app/debug_engine.cpp`, `app/debug_console.*`, `app/startup.*`, `game/flow.*`, `mission/mission_task.cpp`, `tests/app/test_sweep.cpp`, `test_command_line.cpp`, `test_mission_host.cpp`, `test_engine_flow.cpp`, `test_startup.cpp`, `tests/game/test_flow.cpp`, `tests/mission/test_mission_task.cpp` | `w6-zusammenbau`, `w5-zusammenbau`, `w5-einsatz`, `w3-flow`, `w3-loop` |
| `w7-kampagne` | Nachbesprechung mit Ergebnis und richtigem Zug, Fortschreiben des Zugs (`game/campaign`: nächster Level, Punkte, Nachschub, Beförderung), `inplay.plt` schreiben, Besprechungen aller 25 Level, Laden und Speichern 0x25, Debug `campaign` | `ui/frontend/*` (Präfix, ohne `front_end.h`), `game/campaign.*`, `tests/ui/test_frontend_*` (Präfix), `tests/game/test_campaign.cpp` | `w6-oberflaeche`, `w4-frontend`, `w5-zugvorlagen`, `w3-plt`, `w3-soldat`, `w4-level` |
| `w7-skripte-training` | Skripte C1M1B, C1M1C, C1M1D (Klassen 6 bis 8) | `mission/scripts/c1m1b*`, `c1m1c*`, `c1m1d*`, `tests/mission/test_c1m1b.cpp`, `test_c1m1c.cpp`, `test_c1m1d.cpp` | `w6-missionsskript`, `w4-level`, `w3-navnetz`, `w5-missionsdateien` |
| `w7-skripte-c1m2` | Skripte C1M2, C1M3 (Klassen 9, 10); C1M2 im echten Lauf gewinnbar (13.18), Weg zum Sieg im Bericht | `mission/scripts/c1m2*`, `c1m3*`, `tests/mission/test_c1m2.cpp`, `test_c1m3.cpp` | `w6-missionsskript`, `w6-bugs`, `w6-waffen`, `w4-level`, `w3-navnetz`, `w5-missionsdateien` |
| `w7-skripte-c1m4` | Skripte C1M4, C1M5 (Klassen 11, 12) | `mission/scripts/c1m4*`, `c1m5*`, `tests/mission/test_c1m4.cpp`, `test_c1m5.cpp` | wie oben |
| `w7-skripte-c1m6` | Skripte C1M6, C1M7 (Klassen 13, 14) | `mission/scripts/c1m6*`, `c1m7*`, `tests/mission/test_c1m6.cpp`, `test_c1m7.cpp` | wie oben |
| `w7-strukturen` | Modelle aller Einheitentypen der 25 Einsätze (Klappziele, Wanzenlöcher, Geschütze), Klappziele und Käfig animiert, Licht der Karte an den Einheiten, Debug `unitdraw` | `game/units/unit_draw.*`, `game/units/unit_anim_table.*`, `tests/game/test_unit_draw.cpp`, `tools/game/unitshot.cpp` | `w6-einheit`, `w5-modellbib`, `w5-anim`, `w4-typkatalog`, `w5-welt`, `w5-missionsdateien` |
| `w7-hud-ton` | Sprechkopf mit Gesicht und Untertitel, Gesichter und Ränge in der Leiste, Effekte zu Schuss, Treffer und Tod, Skriptfahrten der Kamera (`GameCamera::begin_script` ...), Debug `hud`, `sounds`, `camera` | `ui/ingame/*` (Präfix), `tests/ui/test_ingame_*` (Präfix), `tools/ui/hudshot.cpp`, `app/mission_audio.*`, `world/camera_script.cpp`, `world/camera.h` (nur private Mitglieder), `tests/world/test_camera_script.cpp` | `w6-hud`, `w6-ton-einsatz`, `w5-kamera`, `w6-einsatzeinheiten`, `w5-zugvorlagen` |

Verbindungen, die erst die Integration von Welle 7 herstellt (jedes Paket baut nur `restta_tests` und seine Werkzeuge; `restta` selbst braucht die Dateien aller Pakete):

1. Start der Einsätze (`app/mission_systems.cpp`): nach Create des Skripts ohne Marke `launch_v` bzw. ohne Skript `mission::resolve_start` und `land_strike_team` (13.20); neue Marken der Skript-Pakete in `bridge_signals`; Bug-Daten der Platzierung aus `mission/units`.
2. Kamera und HUD: `MissionController::Links::camera_move`/`camera_release` an `GameCamera::begin_script`/`end_script`, die Szene ruft `step_script` statt `follow` und sperrt die Eingabe (`set_input_enabled`) für die Dauer, am Ende `ScriptSignal` "camera"; HUD liest `MissionStatus::dialogue_def`; Regeln der Effekte aus `app/mission_audio`; Licht der Karte an `UnitDrawer`.
3. Ablauf: `MissionResult` beim Ende des Einsatzes an `FrontEndHost::last_mission_result`; Nachbesprechung schreibt `inplay.plt`; Training führt zurück in die Trainingsauswahl; `--sweep` über alle 25 Einsätze.
4. Filme: `restta` ohne `nomovies` spielt die drei Filme im Front End; die Abnahmeläufe für Meilenstein 4 bis 6, die im Hauptmenü beginnen, bekommen `nomovies` (13.17).
5. Abnahme Meilenstein 7 (in einem Stand, mit Belegen aus `ui`, `texts`, `state`, den Debug-Befehlen der Pakete und Bildern): `--sweep` Exit 0 mit 25 Zeilen je Einsatz (Strike-Team im Wegnetz, Schaden und Tote aus den Ereignissen; in C1M3 zeigt das zugleich den Angriff der Bugs im Lauf); C1M1A gewinnen, Trainingsauswahl, C1M1B startet; C1M2 gewinnen, Nachbesprechung, Übersicht und Besprechung C1M3 (sonst nur der Test über `MissionResult`, 13.18); geschriebener Spielstand byte-gleich gelesen; je Kapitel ein Bild der Besprechung; je Film ein Bild während des Films (`movie`); Meilenstein 4, 5 und 6 erneut.

### Danach (Planung, Pakete werden im Architektur-Schritt der jeweiligen Welle ausgearbeitet)

- Welle 7 ist oben ausgearbeitet. Was sie für Meilenstein 7 nicht schafft, schließt Welle 8 zuerst.
- Welle 8 und folgende: Missionsskripte der Kapitel 2 und 3 und ENDGAME (K P20 bis P34, Klassen 15 bis 29), Taktikkarten im Einsatz (U U10, U11, U14), Vergleichswerkzeuge (R R11, T T12), Läufe auf usagi, Linux und macOS, Merge auf `master` (Meilenstein 8).
- Filmspieler und Indeo 5: seit Welle 7 Paket `w7-film` bzw. Welle 6 `w6-indeo`; die Fragen aus Welle 2 (AVI `coefs[32][2]` gegen `audio::adpcm::Coef`, `fmt` einzelner Blöcke) klärt `w7-film`.
- Keine Sperren mehr: 13.1 und 13.3 sind entschieden.
- Integration: ein Agent führt zusammen, prüft auf Beast und usagi (Meilenstein 6 bis 8).
- Abschluss: Methodik-Dokument `docs/methodik.md` (Wunsch Michael 30.11., Meilenstein 9): wie das Spiel nachgebaut wurde, vom Reverse Engineering über den Nachbau mit Hooks bis zur eigenen Engine, als Vorlage für andere Spiele. Ein erster Stand entsteht nach Welle 3 (Paket `w4-methodik`) und wird bei der Integration fortgeschrieben.

## 15. Tabellen aus der Exe (Entscheidung 13.1)

Tabellen, die nur in `StarshipTroopers.exe` stehen (keine Datei der Installation enthält sie), bekommen eine eigene Fassung im Repo. Regeln:

- Ort: im Modul des Nutzers als `engine/<modul>/<thema>_table.h` (Struktur mit Namen, `std::span` oder `std::array` der Einträge) und `<thema>_table.cpp` (die Einträge als `constexpr`-Daten). Kein Laden zur Laufzeit, keine Datei neben der Exe; die Engine braucht die Original-Exe nie.
- Inhalt: nur Zahlen, Pfade, Dateinamen und Bezeichner, die das Spiel intern nutzt (Typnamen `ST_UNIT_TYPE_...`, Klassennamen der Kartenobjekte, Modellkürzel). Keine Texte, die der Spieler liest: Für sie steht die Zeilennummer der Locale-Tabelle in der Tabelle, der Text kommt zur Laufzeit aus `Locale/LocaleData.<sprache>`.
- Beleg: Kopf der `.cpp` nennt Stand (Nvidia, Basis `0x400000`), Startadresse, Zahl und Größe der Einträge, Feldaufbau mit Offsets und die Funktion, die die Tabelle liest. Jeder Eintrag trägt seinen Index als Kommentar, wo die Tabelle mehr als 16 Einträge hat. Felder ohne belegte Bedeutung heißen nach Offset (`unknown_08`).
- Prüfung: Ein Datentest vergleicht jeden Eintrag mit der Exe der Installation über `tests/exe_image.h` (`test::ExeImage`, virtuelle Adresse zu Dateiposition über die Abschnittstabelle). Der Test überspringt sich ohne `RESTTA_DATA` oder wenn die Exe nicht der Nvidia-Stand ist (PE-Zeitstempel `0x3bdd24e3`).
- Entstehung: von Hand aus Ghidra, `docs/` und dem Nachbau oder mit einem Skript, das die Werte ausgibt; Skripte nur über `uv run --no-project python -I` und nicht ins Repo, wenn sie Spieldaten in Dateien schreiben. Abgelegt wird nur die `.cpp`.
- Stände: Die Tabellen gelten für alle drei Stände, solange die Docs keinen Unterschied der Werte belegen; Unterschiede kommen als eigene Spalte oder eigener Kommentar dazu.

In Welle 3: Tragfähigkeit `0x56d288` bis `0x56d300`, Aufrüstungen `0x56d318`, Stufentabelle `0x56ccb8`, Höchstzahl je Rang `0x56cfd8` (`w3-soldat`), Klassentabelle der Kartenobjekte `0x5abd28` (`w3-terrain`). In der Vorbereitung von Welle 4: Videotabelle `0x58cf04` (`video/video_table.cpp`). In Welle 4: Typkatalog `0x58e9f0` und Modellnamen (`w4-typkatalog`), Effekt-, Musik- und Sprachtabellen `0x597c78`, `0x59e218`, `0x5a3398` (`w4-ton`), Leveltabelle `0x596478` und Levelnamen der Trainingsknöpfe (`w4-level`), Cursortabelle `0x565e98` (`w4-cursor`), Knopfnamen `0x58bb28` und Rahmenliste `0x58b948` des Front Ends (`w4-frontend`). In Welle 5: Schlüsseltabelle des PLParser `0x56aef8` (`w5-missionsdateien`), Vorlagen- und Einheitentabellen `0x593060` bis `0x593870` und Gesichtertabelle `0x592488` (`w5-zugvorlagen`).

## 16. Korrekturen an den Spezifikationen (Befunde aus Welle 2 bis 6)

Die neun Spezifikationen bleiben als Text unverändert; was die Pakete von Welle 2 und 3 am Original nachgemessen haben, gilt vor ihrem Text. Einzelheiten und Belege stehen in den Kommentaren am Code der genannten Dateien.

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| S `start-schleife.md` | 3.6.1, Klemme der Bildzeit | Klemme (5) ist richtig: unter 0,001 oder über 1,0 wird 0,001 | `core/frame_clock.cpp` |
| S | 3.6.4 | auch `t` gleich der unteren Grenze ergibt den festen Schritt | `core/frame_clock.cpp` (`SubStepper`) |
| S | `ticks_in_period` | zeigt im abschließenden Tick noch N | `core/frame_clock.cpp` |
| S | 4.3 Skizzen | maßgeblich sind `core/frame_clock.h`, `core/tasks.h`, `core/timers.h`, `app/loop.h` | |
| D `dateien-formate.md` | 5 | `3758161984` ist `0xE0010040` (Flagspalte als Bitmuster, kein Überlauf) | `game/units/attr_table.cpp` |
| D | 2.1, Zahl der Missionstexte | 49 Dateien `missiontext.*` in der Installation, nicht 50 (je 25 eng/ger) | Zählung in `D:/Games/stta/restta` |
| D | 2.9 POW | Felder `+0x0c`, `+0x14`, `+0x108` belegt; Kopf `+0x128` = `0x130` | `data/pow.h` |
| D | 2.6 | acht Verweise je Zeile ist richtig | `game/units/attr_table.h` |
| D, G | 4.2 Skizzen | Parser liefern `Result<T>` nach Abschnitt 9, keine eigenen Fehlertypen | |
| G `grafik-assets.md` | 5.1 | Positionsindex der Schlüssel hat 16 Bit (`0x7fff8 = 0xffff << 3`), nicht 12 | `assets/anim_keys.h` |
| R `renderer.md` | 4.2 | Shader rechnet den halben Pixel mit +0,5 | `render/gl_backend.cpp` |
| R | 3.5 | Flag `0x1000000` zeichnet volle Batches sofort | `render/draw_queue.cpp` |
| R | 3.8 | Entfernungsausblendung ist Wert `0x4` (Bit 2); Licht rechnet schon in 0..255; Gegenlicht macht heller | `render/lighting.cpp` |
| R | 5.1 | Nebelbeginn bei Eintrag 6 ist 177,99 | Bericht `w2-rmath`, `tests/render/` |
| R | 3.3 | Alpha-Bits `0x8000` und `0x20000` gehören in die Tabelle | `render/blend_state.h` |
| R | Kommentar im Nachbau | `src/d3d/game/d3d_08.cpp:1098` benennt `0xe`/`0x2f` falsch: `0xe` ist ZWRITEENABLE, `0x2f` ZBIAS | `render/blend_state.cpp` |
| R | 4.3 | Pass-Skizze gegen `render/types.h` und `render/passes.h` lesen | |
| T `ton-video.md` | 5.2, T1 | bei 227 von 1050 WAV nennt `fact` einen Frame mehr, als die Blöcke ergeben | `audio/wav.cpp`, `tests/audio/test_wav.cpp` |
| T | 2.2 | Vorhersage mit `>> 8` (abrunden) | `audio/adpcm.cpp` |
| T | 2.1 | die Datei heißt `fem tacfighter.wav`, ohne führendes Leerzeichen | Installation |
| T | 2.7 AVI | `strh` 64 Byte, RECT als 4 x int32, `idx1`-Positionen ab `movi` | `video/avi.cpp` |
| T | 3.4 | Stimme ist ausgeschlossen bei negativer Reichweite und bei NaN | `audio/spatial.cpp` |
| T | 4.2 Skizzen | `restta::vec3` statt eigenem `Vec3` | |
| E `eingabe.md` | 2.3 | DE-Umschalttabelle `0x560f40` hat `!@#$%&/()=`; US-Umschalttabelle hat 48 belegte Codes, `0x28` fehlt (Apostroph im Original nicht tippbar) | `tests/input/test_keyboard_layout.cpp` |
| E | 4.3 | Abweichungen von der Skizze: maßgeblich sind die Header von `w2-eingabe` | `input/*.h` |
| W `welt-terrain.md` | 3.2 | `grid_min_max_543e20` liest Feld `+4`, nicht die Höhe | `world/heightfield.cpp` |
| W | 3.4 | doppelter Tangens in `0x535640` (Wirkung offen, Bildvergleich W6) | `world/frustum.cpp` |
| W | 4.3, W4 | Kugelbaum fasst den Listenkopf mit seinem nächsten Partner zusammen, nicht das global nächste Paar | `world/sphere_tree.cpp` |
| W | Konstanten | `0x55c5bc`, `0x55c3e8` belegt | `world/heightfield.cpp` |
| W | W1 | Container ist `data/pow.h`, nicht `formats/pow.h` | |
| O `objekte-einheiten.md` | 2.2 | 37 Umwandlungen im Format `0x56b428`, 8 Verweise | `game/units/attr_table.cpp` |
| O | Frage 4 | Aufrufer von `0x495990` und `0x495d00` ist `0x497f50` | `game/units/attr_table.h` |
| O | 2.2 | Leerzeile in CRLF-Dateien beendet das Lesen nicht (sscanf liefert -1, Vergleich vorzeichenlos) | `game/units/attr_table.cpp` |
| K `ki-missionen.md` | 2.2 | Maske `& 7` trifft Feld 3; Kantenbit 256 kommt nie im Laufzeitnetz an; Notizfeld 23 Zeichen | `nav/nav_file.h` |
| K | 2.10 | Formationspuffer 40 Plätze, Plätze erben vom vorigen Abschnitt | `ai/formation_file.h` |
| alle | Zahlenleser | `sscanf`-Formate nur über `data/scan.h` (Abschnitt 9) | `data/scan.h` |

Befunde aus Welle 3 (eingetragen in der Vorbereitung von Welle 4):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| S `start-schleife.md` | 4.3 | `loading_frame` holt Systemnachrichten (`pump`, ohne Auslieferung); maßgeblich für `FlowHost` ist `game/flow.h` | `app/loop.cpp`, `game/flow.h` |
| S | 3.7 | Spalte "Film" gilt nur für die Wurzel Art 1 über das Front End (Modus 4 zeigt Bildschirm `0x32`, dann `0x23`) | `game/flow.h` |
| S | 3.8 | im Tick, in dem die Blende ihr Ziel erreicht, wird keine Lautstärke gesetzt | `game/fade.h` |
| S | 3.5.4, 3.7 Art 2 | die Wurzel ruft `0x538140` nicht auf | `game/flow.cpp` |
| S | 3.2 | die Marke `START` folgt direkt auf `profile_clock_reset` (Anteil 0/0 im Original) | `app/startup.cpp` |
| T `ton-video.md` | 2.4 | Videotabelle `0x58cf04`: drei Zeiger ohne abschließende 0 | `video/video_table.cpp` |
| T | 3.3 | eine kaputte `sounddef.txt` lässt `game_init` scheitern (Spiel startet nicht); "Spiel läuft weiter" gilt nur für einzelne Töne | `audio/sound_def.h` |
| T | 4.2 Skizzen | maßgeblich sind `SoundDefTable`, `MusicData`, `MusicStream` und `audio/sound_system.h` | `audio/*.h` |
| D `dateien-formate.md` | 3.5 | die GUID-Meldungen `0x56d830` und `0x56d7cc` werden nie erreicht (immer `0x56d890`) | `game_data/platoon_file.h` |
| D | 3.5 | Pflichtfelder und Vorgaben in `fn_4af440`: fehlender Name ergibt "UnNamed", `-1` als Wert wird abgelehnt | `game_data/platoon_file.cpp` |
| D | 2.7 | `%f` der CRT rundet erst auf 17 gültige Stellen, dann auf 6 Nachkommastellen | `game_data/platoon_file.h` (`format_crt_f6`) |
| D | 2.5 | `missiontext.ger` enthält Bytes über `0x7f`; in allen 24 `.ger`-Missionstexten enden Abschnitte an leeren Werten (297 Schlüssel nie gelesen) | `game_data/mission_text.h` |
| D | 4.2 Skizzen | `Settings` als freie Funktionen, Registry in `platform/registry.h` | `config/settings.h` |
| G `grafik-assets.md`, U `oberflaeche.md` | G 2.5, U 3.3 | die Bildliste eines Rahmens steht umgekehrt zur Datei (`0x539e90` hängt vorn an); `find_id` und `box_by_id` liefern bei doppelter Kennung das letzte Bild der Datei; Rahmen werden in umgekehrter Dateireihenfolge gezeichnet (`0x53b030`) | `assets/b2d.h`, `tools/assets/b2d_compose.cpp` |
| G | 2.5 | 8 Bilder in `interface.b2d [F70]` verweisen auf die fehlende UId 261 | `tests/assets/test_b2d.cpp` |
| U | 3.4, 7 Frage 4 | Knopfboxen: 100 normal, 101 gedrückt, 102 Zeiger darüber | `ui/button.h` |
| U | 3.3, 4.3 | Knotenbit 0 heißt unsichtbar, Bit 2 aktiv | `ui/widget.h` |
| U | 3.4, 7 Frage 6 | B2D-Knöpfe lösen ohne Verzögerung beim Loslassen aus; die Verzögerung 2 gilt nur für Anlegeflag 8 (im Nvidia-Stand ungenutzt) | `ui/button.h` |
| U | 7 Frage 5 | Ereignisarten des Treffertests 3 bis 8 belegt | `ui/widget.h` |
| G, R `renderer.md` | G 3.1, R 3.9 | Texturkennungen ab 1, `purge` macht alle Kennungen ungültig; Detailwerte außer 0, 1, 2 ändern nichts | `gfx/texture_registry.h` |
| R | 3.6 | NearBlend nimmt den Bezugswert aus Punkt 0 der Clip-Ebenen (`0x100badf4` geschnitten, `0x100baf74` ungeschnitten) | `render/gl_renderer.cpp` |
| R | 3.6 | `render_line_view_1000a050` (`SPPD_RenderLineV`) setzt keine Mischzustände | `render/gl_renderer.cpp` |
| R | 3.12 | Streaming-Textur als `create_streaming`/`update_rgba` | `gfx/texture_registry.h` |
| W `welt-terrain.md` | 2.4 | MATS-Texturverweis ist 0x104 Byte, nicht 0x108 | `world/terrain_file.cpp` |
| W | 2.5 | FOBI+0x00 ist der Instanzname, FOBJ+0x38 fehlt in der Tabelle, der Klassenwert ist u32 | `world/terrain_file.cpp` |
| W | 3.7 | `ray_triangle_hit_549880` ist einseitig und liefert die quadrierte Entfernung, `fn_548fb0` prüft nur Teil 0 | `world/model_tree.h` |
| W | Bodenhöhe | Brücken über Kartenobjekte mit Maske `0x40` sollten einbezogen werden (offen, Welt-Fassade) | Bericht `w3-terrain` |
| E `eingabe.md` | 3.10 | Grundwinkel der Voreinstellung ist `acos(y/Länge)`, negiert bei `x > 0`; Winkel in (-2pi, 2pi]; `+0x28..+0x30` ist der Augpunkt | `input/camera_control.cpp` |
| E | 3.8 | mit Bit `0x200` kehrt `st_user_input_47ca70` in jedem Bild zurück | `input/bindings.cpp` |
| E | 4.3 | das Rad zählt nur das Vorzeichen (±10 je Takt) | `input/camera_control.cpp` |
| O `objekte-einheiten.md` | Frage 6 | Leser der Unit-Zeile ist `fn_4af440` | `game_data/platoon_file.h` |
| O | 2.7 | Tragfähigkeitszeilen 0 und 1 korrigiert, `TooMany` mit den Daten unerreichbar; Rangnamen vermutlich `line424` bis `line432` | `game/units/loadout.h`, `game/units/rank_table.h` |
| K `ki-missionen.md` | 2.2 | Kantenbit 256 ist die Portalmarke aus dem Editor (8906 von 8907 Paaren); ein Ring hat höchstens 39 Ecken; `region_at` ist 3D | `nav/nav_file.cpp`, `nav/nav_mesh.h` |
| K | 2.7 | Absatzregel der Missionstexte: eine Zeile `.` ergibt nur einen Zeilenumbruch | `game_data/mission_text.h` |
| K | 2.8 | `visitors` ist in 4 Dateien belegt; `0x52b5d0` nullt nicht alle Felder | `game_data/mission_interface.h` |

Befunde aus Welle 4 (eingetragen in der Vorbereitung von Welle 5):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| U `oberflaeche.md` | Blende der Bildschirme | Einblende ruft `0x404210(self, 0, 0, 1.0, 0.4)`, nicht `0x4041a0`; Ausblende `0x404210(self, 1, kennung, 0.0, 0.4)`; 0,4 s sind 13 Schritte, das Ziel steht im 14. Tick | `ui/screen_manager.h` |
| U | Bildschirme | Modus 2 setzt `0x52b9f0` (S 7 Frage 14); `name_table_lookup_4051e0` vergleicht mit `_strcmpi`; `0x405230` legt PB-Zeilen mit Wert ungleich 0 nicht an; `0x403610` versteckt alle Knöpfe sofort | `ui/screen_manager.h`, `ui/frame_widget.h` |
| U | 3.6, 7 Frage 10 | größerer Ebenenschlüssel liegt weiter vorn (1100 bei Tiefe 0,001, 100 bei 0,2); positiver Drehwinkel dreht im Uhrzeigersinn; `0x5386e0` zentriert und skaliert nicht | `render/canvas_clip.h` |
| U | 3.7 Schrift | "Schatten Größe 1.5" ist das z; der Schatten liegt bei (x - 1, y + 1) hinter dem Text und wird von den Glyphenvierecken verdeckt; Umbruch- und Blocksatzregeln, Farbcodes `0x5acee4`; `0x5b1910` ist Schrift 1 "text blocks" | `ui/text.cpp`, `ui/frontend/frontend_screen.cpp` |
| U | 3.2 Front End | `0x27` ist die Übersicht; der Einsatz ist der Level des Zugs (`+0xd8`), keine Seite wählt ihn; `0x58bf4c + id · 4` sind Vorlagennummern 0, 3, 1, 2 für `platoon_new_preset_4af160`; der Trainingsweg läuft über `0x31`, `0x27`, `0x28`; kein Handler liest Esc; `0x5d2230` hält NewGame aktiv | `ui/frontend/*.cpp` |
| T `ton-video.md` | 7.7 | Die Hauptmenümusik startet `0x529c00` mit Stück 6; Effekte `0x37`, `0x38`, `0x34`; Musikpfade enthalten schon `Sound/Music/`; Priorität 230 und Spalte 1 nur bei Modus `0x1000`; `0x4f3ab0` setzt die Master-Lautstärke nicht; `0x4f4910` spielt außerhalb des Spiels 2D | `audio/sound_tables.h`, `audio/sound_system.cpp` |
| E `eingabe.md`, U | E 2.2, U 2.5 | `select2` hat 16 Bilder, `+0x10` ist ein float-Start-u, der Zeiger ist immer 32 x 32; `timed_state_init_47a000` startet keine Animation; Tooltip nach 0,15 s, Nachrichten `0x14` bis `0x17` belegt | `ui/cursor_table.h`, `ui/cursor.cpp` |
| K `ki-missionen.md` | 2.9 | Leveltabelle `+0xc4` ist nicht überall 100 (Trainings 0, 0, 0, 20; C1M6 80; C2M1 60; der Kommentar in `mission/level_table.h` ist damit überholt); Trainings 0 bis 2 haben `+0xb8/+0xbc` = 1/1; nach ENDGAME liest `copy_next_name_d8_4b1700` Text als Zeiger (`0x597800`); Namensvergleich über `__strcmpi` `0x54e130` | `mission/level_table.cpp` |
| O `objekte-einheiten.md` | 2.6, 2.7 | Typkatalog: 214 Einträge belegt; `+0x08` nie null (leerer Text `0x5b188c`); `+0x14` überall -1; `+0x18/+0x1c` Vorgabetechnik; Tragepunkttabelle `0x56b61c`; wounded-Modelle mit festen Pfaden; Regeln der Animationsmodelle je Klasse | `game/units/type_catalog_table.cpp`, `game/units/model_names.cpp` |
| S `start-schleife.md` | 3.9, `game/transition.h` | `text_arg` ist die Textfarbe des Ladebildschirms (`0x52c760`); dessen zweiter Text (MissionName) erscheint im Original nie (bleibt weg, Michael 2.12.) | `ui/loading_screen.cpp` |
| W `welt-terrain.md`, R | 3.4 und Ansicht des Einsatzes | `fn_4edb00` legt die Ansicht mit Eintrag 6 der Tabelle `0x560990` an (`table_560990_entry(6)`, `src/re/game/text_w24_9.cpp`): nah 1 m, fern 500 m, Tiefe 0,2 bis 0,9999; die ferne Ebene ist damit kein offener Wert mehr (W 7 Frage 4) | `world/camera.h` |

Befunde aus Welle 5 (eingetragen in der Vorbereitung von Welle 6):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| W `welt-terrain.md`, R | 3.4, Ansicht des Einsatzes | Die ferne Ebene ist Level `+0x58` (`0x5b7f80`, Kopie in `fn_4edb00`), nicht Eintrag 6 der Tabelle `0x560990`; je Bild fern = sqrt(Augpunkt z² + Sichtweite²) (`view_driver_call_74_534d80`); Nebelfarbe aus Level `+0x24` (je Kanal trunc(sqrt(c / 255) · 255)). Die Zeile "fern 500 m" der Befunde aus Welle 4 oben ist damit überholt | `world/camera.h`, `mission/level_table.h` (`level_colour`, `view_distance`) |
| W | 3.4 Sichtfeld | `0x3f32b8c2` (40 Grad) ist das senkrechte Sichtfeld, das waagerechte rechnet `0x535640` mit doppeltem Tangens; `kMissionHfov` und `vertical_fov_like_original` in `world/frustum.h` sind vertauscht benannt (Umbenennung offen) | `world/camera.cpp` |
| W | Kamera | `clamp_xy_camera_points_47c310` klemmt nur den Augpunkt und ohne Rand; der Rand 15 gehört zu `clamp_to_camera_42fd80` (bewegte Objekte); `orbit_pitch_47bda0` ruft `asin` | `world/camera.cpp` |
| W, R `renderer.md` | Terrain, 7 Frage 1 und 3 | v-Vorzeichen der Großtextur belegt (D3D `0x1000dc80`: v = 1 - Zellversatz - i/32); Stapel 1 in Durchgang 0 mit Umgebungsfarbe, Stapel 2 in Durchgang 2; Durchgang 5 ist im Einsatz an, also Bild = Großtextur · Umgebung · Oberfläche; die Punktfarbe aus `dobjsample.dat` zeichnet das Original nicht | `world/terrain_mesh.cpp`, `render/gl_terrain.cpp` |
| W | 4.4, Kartenobjekte | Teile eines Modells sind Detailstufen (`level_by_threshold_535860`); keine durchscheinenden Klassen (W 4.4 falsch); Instanzflag "Bit 4" ist der Wert `0x4` (seit Welle 6 `kInstanceHidden = 0x4`); der Himmel folgt der Kamera in x und y; Renderer-Tabelle `+0xd4` ist `SPPD_RenderFVFPolygon` (renderer.md nennt `+0x90`) | `world/world.cpp`, `world/world.h` |
| G, R | Modelle, R 3.8 | Knoten `+0x44..+0x60` ist die Ruhelage aus dem letzten Abschnitt und ohne Maßstab; die "Entfernungsausblendung" aus R 3.8 ist eine Nahausblendung | `render/mesh_draw.h`, `game/anim/animation.h` |
| S `start-schleife.md`, K | 7 Frage 6, Einsatz | Ergebnisse 0 bis 4 belegt: 0 Abbruch, 1 Ziele erreicht, 2 Ziele verfehlt, 3 Leutnant tot, 4 Neustart ("Bedeutung vermutet" in `game/flow.h` überholt); Pause und Sperre am Ende von Create belegt (S 3.4.1, 3.10); jeder Zustand, der in seinem eigenen Create endet, stört in `game/flow.cpp` den laufenden Übergang | `mission/mission_task.cpp` |
| E `eingabe.md` | 3.9, Klasse 2 | Kein Setzer von st[0] Bit 0 (Bildrandschwenk) gefunden, vermutlich im Nvidia-Stand nie aktiv; Klasse 2 ist Verteiler und Zeigerverwalter, Nachrichten `0x14` bis `0x17` belegt | `input/mission_input.h`, `input/input_task.h` |
| K `ki-missionen.md` | 2.3 bis 2.6 | Leerzeilen, F-Zeilen, HPScale wird angewandt, `bh`-Zeilen ab 2 Zeichen (Einzelheiten im Kopf von `mission/mission_files.h`); `c1m1a` und `endgame` haben keine `placement.txt` | `mission/mission_files.h`, `mission/bughole_file.h` |
| O `objekte-einheiten.md`, D | Zugvorlagen | Vorgabe "Lt Name" mit Leerzeichen; Gesichtertabelle `0x592488` 117 x 20 Byte | `game/units/preset_table.h` |
| S | Fenster | `main_window_center 0x403a20` zentriert über den Desktop ohne Taskleiste; die Engine nimmt den Arbeitsbereich (ABWEICHUNG) | `platform/win32.cpp` |
| K | 3.5, C1M1A (Vorbereitung Welle 6) | Zielkette von C1M1A: Zustand `+0x48` 0 Beginn (`c1m1a_begin_mission_4e7ab0`), 1 Dialog SS1 nach 1 s, 2 Umsehen mit der rechten Maustaste (`c1m1a_get_rmb_event_4e8480`), 3/5/7 Bewegen und Anhalten ("Stop pressed"), 4/6/8 Schießstand mit Klappzielen und Verhaltensmodi (Stealth, Aggressive, Berserk), 9 Arbeiter-Bug töten, dann Dialog SS8 und "C1M1A: Mission completed" (`fn_4e7bd0` Ereignis `0x80000000`, 0x924 mit 1); Fehlversuche über `c1m1a_player_failed_objective_4e8680` (Ziel 11 wiederholen, nach zwei Fehlversuchen 10) | `docs/engine.md` (Vorbereitung Welle 6), Umsetzung `w6-missionsskript` |

Befunde aus Welle 6 (eingetragen in der Vorbereitung von Welle 7; Quellen: Berichte der elf Pakete, zusammengefasst in `docs/engine.md` "Offen nach Welle 6", und die Integration):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| K `ki-missionen.md` | 3.5, C1M1A | `send_255_equals_4e88e0` prüft den Verhaltensmodus der Spielfigur, es zählt keine Treffer; die Formationsknöpfe des Trainings sind die Verhaltensmodi (Stealth, Aggressive, Berserk); `0x93a` an die Mission ist der Stop-Knopf ("Stop pressed"), nicht "Move pressed" | `mission/scripts/c1m1a.cpp`, `game/events.h` (Kommentar seit der Vorbereitung von Welle 7) |
| K | 3.5, Knotenauslöser | Nachricht `0x913` entsteht über `vehicle_set_node_4a0bf0` -> Zuhörer `0x2a` -> UNIMAN; die Engine erkennt sie je Tick über `NavMesh::region_at` (Entscheidung 13.15) | `mission/controller.cpp` |
| K | 2.10, Formationen | `c1m1a_message_4e6b20` übergibt "launch_v" klein, `formations.txt` heißt den Abschnitt "Launch_V": die Suche vergleicht ohne Groß-/Kleinschreibung (vermutet, `mission::find_formation`; `ai::FormationFile::find` vergleicht genau, Wunsch offen) | `mission/units.h` |
| K | 2.9, Leveltabelle | weitere Felder werden gebraucht, aber sind nicht benannt: `+0x70`, `+0x74`, `+0x90` (Grenze der Strike-Team-Plätze), `+0x94` (vermutet freie Führerplätze), Alarm und Höchstzahl der Bugs; Wunsch an `mission/level_table.h` | Berichte `w6-oberflaeche`, `w6-bugs` |
| K | Bug-KI | Zielwahl `target_find_nearest_423260`, Zustände `target_state_step_4361e0`; Arbeiter-Bugs (Typ `0x1b`) kämpfen nicht (darum zeigt C1M1A keinen Angriff); Kandidaten aus der `UnitList` statt der Sichtliste `+0xf0` (ABWEICHUNG) | `ai/bug_ai.h` |
| G `grafik-assets.md`, O | PDO | `extent` (`+0x38`) ist die Mitte der Hüllkugel, keine Halbachsen (Kommentar in `assets/pdo.h` überholt) | `game/units/unit_draw.cpp` |
| O `objekte-einheiten.md` | Laufzeiteinheit | `Unit` braucht für das Original noch Trefferrichtung, Todesvariante und Panzerung (Wunsch, nicht umgesetzt) | Bericht `w6-waffen` |
| O | Waffen | Nahkampf höchstens ein Treffer je Sekunde, Geschossgeschwindigkeit = SPD, Waffen schreiben Blick, Zustand und Auftrag stehender Schützen (Entscheidung 16 d) | `game/weapons.cpp` |
| T `ton-video.md` | Sprechkopf | Ende nach Sprachlänge plus 0,25 s Ausblenden (8 Ticks); ein zweiter Dialog ersetzt den laufenden ohne Ende-Meldung; Ladegruppen je Skript: C1M1A `0x4000000`, C1M1D `0x20000000` | `audio/voice.cpp`, `app/mission_systems.cpp` (`mission_sound_group`) |
| T | T10, Indeo 5 | alle 2575 Bilder der drei Filme bitgleich zu libavcodec; RGBA nach BT.601 mit begrenztem Bereich; Zahlentabellen in eigener Anordnung (13.16 f) | `video/indeo5.cpp` |
| U `oberflaeche.md` | Front End | die Kommas fehlten wegen der Schriftwahl, nicht wegen `ui/text.cpp`; Versionszeile "Ver: 1.1" wie das Original | `ui/frontend/*.cpp` |
| S `start-schleife.md` | 3.7, Training | `0x5bb1a4` (Training) entscheidet nach dem Sieg zwischen Trainingsauswahl und Kampagne; die Engine setzte es nicht (Entscheidung 13.18) | `app/flow_host.cpp` |
| alle | Ereignisse | Ereignisse aus den Ladeschritten tragen Tick 0 und gingen beim ersten `begin_tick` verloren; seit der Vorbereitung von Welle 7 behält `EventQueue` sie bis zum ersten Tick | `game/events.h`, Test in `tests/game/test_unit_list.cpp` |
| Modulkarte | `mission` | `mission/units.cpp` bindet `render/projection.h` ein (Klickziel `unit:`), außerhalb der Modulkarte; geduldet, weil nur Bildschirmpunkte gerechnet werden (Wunsch: in die Integration verschieben) | `mission/units.cpp` |
