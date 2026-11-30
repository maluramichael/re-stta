# Architektur der Engine `restta` (Branch `engine`, #3251)

Stand 30.11.2026. Grundlage: der Plan in `docs/engine.md`, das Gerüst unter `engine/` und die neun Spezifikationen in diesem Ordner:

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
| `core` | Log, Dateischicht, Leser, Mathematik, `FixedClock`, `FrameClock`, Task-Kern, Zeitgeber, Zufall, `Result` | Grundlage, S 4 | `platform` (nur systemnaher Teil) |
| `data` | formatneutrale Leser: INI, CRT-Leseregeln, POW, Längenwort-Dateien, Textdatei-Zwischenspeicher | D 4 | `core` |
| `assets` | Spielformate ohne Logik: PPM, B2D, Schrifttabelle, PDO, Schlüsselpools, Materialliste | G 4 | `core`, `data` |
| `gfx` | Texturregister (Name zu Kennung, Low-Res-Regeln), Modellbibliothek; ohne OpenGL | G 4, R 3.9 | `core`, `data`, `assets`, `render/types.h` |
| `render` | CPU-Pipeline (Ansicht, Projektion, Nebel, Clipping, Licht, Durchgänge), GL-Teil in `gl_*.cpp`, Renderer-Fassade, Anzeige | R 4 | `core`, `assets`, `gfx`, `platform` (nur GL-Teil) |
| `audio` | WAV, MS ADPCM, sounddef, Räumlichkeit, Mischer, Musikstrom, `SoundSystem` | T 4 | `core`, `data` |
| `video` | AVI, Indeo 5, Filmspieler | T 4 | `core`, `audio` |
| `input` | Takt-Abtastung, Cursor-Abbildung, Tastaturlage, Textfeld-Logik, Belegung, Kamerasteuerung, Einsatz-Eingabe | E 4 | `core`, `platform/platform.h` (nur Typen) |
| `world` | Kartendatei, Höhenfeld, Kartenobjekte, Kugelbaum, Sichtpyramide, Kamera, Terrainnetz, Welt-Fassade | W 4 | `core`, `data`, `assets`, `gfx`, `render` (nur Fassade) |
| `game_data` | Spielformate mit Text: Locale, Missionstexte, `interface.txt`, Spielstand `.plt`, `UnitTypeLookup` | D 4 | `core`, `data` |
| `config` | `GameOptions`, Einstellungsdatei, Altwerte aus der Registry | D 4, S 2.4 | `core`, `data`, `platform` |
| `game` | Ablaufsteuerung (Wurzel, Blende, Übergang), `game/units` (Einheiten, Schaden, Beförderung), `game/anim` | S 4, O 4 | `core`, `data`, `assets`, `game_data` |
| `nav` | Wegnetz-Datei, Navigationsnetz, Wegsuche | K 4 | `core`, `world` (nur Abfragen) |
| `ai` | Wanzenlöcher, Einheiten-KI, Formationen | K 4 | `core`, `nav`, `game` |
| `mission` | Leveltabelle, Missionsdateien, Missionssteuerung, Skripte, Kampagne | K 4 | `core`, `game_data`, `game`, `nav`, `ai`, `world` |
| `ui` | Widgets, Knöpfe, Eingabefeld, Schrift-Layout, Canvas, Bildschirme (`ui/frontend`, `ui/ingame`), Mauszeiger | U 4 | `core`, `assets`, `input`, `render/types.h`, `game_data` |
| `app` | Startschalter, Startablauf, Hauptschleife, Logmarken, Zusammenbau aller Dienste | S 4 | alles |

Abhängigkeiten laufen nur von unten nach oben in dieser Reihenfolge: `platform` < `core` < `data` < `assets` < `gfx` < `render`, `audio` < `video`, `input`, `game_data`, `config` < `world` < `game` < `nav` < `ai` < `mission` < `ui` < `app`. `ui` steht über `mission`, weil HUD und Taktikkarten Einsatzdaten zeigen; umgekehrt kennt `mission` die Oberfläche nur über Schnittstellen, die `ui` implementiert (`MissionSink` aus E 4.3, Dialoge). Ein Modul, das etwas von einem höheren braucht, definiert eine Schnittstelle bei sich; das höhere implementiert sie (Beispiel `UnitTypeLookup` in `game_data`, umgesetzt von `game/units`; `CameraWorld` in `input`, umgesetzt von `world`).

## 3. Ablauf eines Ticks und eines Bildes

Feste Logik-Taktung, Begründung in Abschnitt 4. Die Hauptschleife (`app/loop.h`) holt je Durchlauf die Systemnachrichten, bestimmt mit `FixedClock` die fälligen Ticks (höchstens 5, Rest verworfen) und führt jeden Tick in der Reihenfolge von `game_frame` `0x402240` aus (S 3.4):

```
platform::Window::pump/poll_event --> MainLoop event sink --> input::InputSampler (sammelt bis zum nächsten Tick)
je fälligem Tick:
  1 FrameClock::begin_tick(logische Zeit)                         (frame_stats_update 0x533d10)
  2 MsTimers::update  -> Msg::MsTimer an Tasks ; flush            (time_update 0x537790, timers_ms_update 0x5377d0)
  3 Phase::Input: InputSampler::end_tick -> InputFrame
       -> Eingabe-Empfänger (Bildschirm oder Einsatz) ; flush     (input_poll 0x533660)
  4 FrameTimers::update -> Msg::FrameTimer ; flush                (timers_update 0x5376d0)
  5 ohne Pause der Welt: Phase::WorldA..WorldE ; je flush         (Objektphasen 0x536ad0 .. 0x536b70)
       Einheiten, KI, Missionsskript, Effekte; nutzen FrameTime::scale
  6 ohne Pause: FrameClock::commit_scale                          (set_time_scale 0x536630)
nach den Ticks, einmal:
  7 Phase::Render: Renderer::begin_frame, Ansichten in Ebenenreihenfolge (Welt, Effekte, HUD, Oberfläche, Blende),
    Renderer::end_frame ; flush                                    (views_render 0x5361e0)
  8 Window::swap
Ton: eigener Thread der Plattform, zieht Samples aus audio::Mixer; der Spielthread schickt nur Befehle
     (Warteschlange) und liest Ende-Meldungen beim nächsten Tick ab.
```

Nach jedem Schritt prüft die Schleife `quit_requested()` und kehrt dann sofort zurück, wie das Original nach jedem Flush. Beim Laden ruft der Einsatz `MainLoop::loading_frame()` zwischen den Ladeschritten (`frame_step_402410`), danach `settle_clock()` (`frame_stats_warmup` `0x533f50`), damit kein Zeitsprung und kein Nachholen entsteht.

Wo Subsysteme einhängen:

| Phase | wer hängt ein | was passiert |
|---|---|---|
| Event-Sink | `input` | Plattform-Ereignisse sammeln (Kanten gehen zwischen zwei Ticks nicht verloren) |
| `Input` | `app` verbindet `input::InputSampler` mit dem aktiven Empfänger | Front End: `ui::UiRoot` des obersten Bildschirms; Einsatz: `input::MissionInput` und Kamera |
| `WorldA..E` | Einsatz-Task (`mission`) | A: Einheiten und Effekte bewegen, B: KI und Wegsuche, C: Kollision und Schaden, D: Missionsskript und Ziele, E: Aufräumen. Die genaue Zuordnung der Original-Phasen a bis e liefert das Objekt-Paket; bis dahin gilt diese Vorgabe |
| `Render` | `app` ruft der Reihe nach: Welt (`world`), Effekte, HUD und Bildschirme (`ui`), Blende (`game/fade`) | alles über `render::Renderer`, niemand sonst ruft GL |

Front End und Einsatz laufen nie gleichzeitig. Ihre Tasks (`0x22` und `4`) melden ihre Einhänger beim Anlegen an (`MainLoop::add_phase` liefert einen Griff) und beim Beenden ab (`remove_phase`).

## 4. Zeit (Entscheidung)

Belegt (S 3.3): Das Original hat keine feste Rate. Die Schleife zeichnet so oft sie kann, getaktet nur vom Present der D3D.dll. Der Zeitfaktor der Welt ist `ms / 30` je Bild, höchstens 10 (`set_time_scale` `0x536630`), mit einem Bild Verzug.

Entscheidung: Die Logik tickt fest mit 30 Hz (`FixedClock`, schon in der Grundlage), gezeichnet wird einmal nach den fälligen Ticks. Die Schleife hält zwei `FrameClock`: Die Spiel-Uhr bekommt die logische Zeit (n mal 1/30 s), ihre `FrameTime` nutzen Logik und Zeitgeber; die Mess-Uhr bekommt je gezeichnetem Bild die echte Zeit, nur ihre FPS-Statistik zählt (Log, Debug-Anzeige).

Begründung:

- Gleiche Weltgeschwindigkeit wie das Original: Dort summiert sich der Zeitfaktor je Sekunde zu `1000 / 30 = 33,3`, unabhängig von der Bildrate (Bildrate mal `ms/30`). Mit 30 Ticks und `scale = 33,33 / 30 = 1,111` ergibt sich genau dieselbe Summe. `scale = 1,0` ließe die Welt rund 10 % langsamer laufen. Das Abschneiden der ms auf ganze Zahlen im Original (bei 60 Bildern 16 statt 16,67 ms) wird nicht nachgebildet (`ABWEICHUNG`, in `core/frame_clock.h` vermerkt).
- Tick-Zeitgeber (Art 8) und Sprite-Animation zählen im Original Bilder, laufen dort also je nach Rechner verschieden schnell (S 3.6.5). Mit festen Ticks laufen sie immer gleich; dass das Spiel auf etwa 30 Bilder abgestimmt war, ist vermutet (Startwerte `0x3d088889` = 1/30 in `engine_init` `0x533910`).
- Tests und Vergleichsläufe werden wiederholbar.

Folge: Es wird mit 30 Bildern pro Sekunde gezeichnet. Ob Zwischenbilder (Interpolation über `FixedClock::alpha`) für flüssige Kamerabewegung nötig sind, entscheidet der Vergleich auf dem XP-Testrechner (offene offene Frage, Abschnitt 13). Der Kommentar "Das Spiel tickt mit 30 Hz" in `engine/main.cpp` wird mit `w3-loop` durch diese Begründung ersetzt.

## 5. Tasks und Ereignisse (Entscheidung)

Die Spezifikationen widersprechen sich: S baut alles auf dem Task-Baum mit Nachrichtennummern auf, U, O und K wollen ausdrücklich typisierte Aufrufe ohne Nummern.

Entscheidung: zwei Ebenen.

- Der Task-Kern (`core/tasks.h`) trägt nur, was das Original wirklich als Protokoll zwischen Zuständen nutzt: Anlegen, Beenden mit Ergebnis an den Elter (`ChildEnded`), Zeitgeber, Sperre, Rundruf `GraphicsReload` und die Protokolle von Blende (`0x1013` bis `0x1018`) und Übergang (`0x1113` bis `0x111a`). Tasks sind die großen Spielzustände: Wurzel `1`, Front End `0x22`, Einsatz `4`, Blende `0x3a`, Übergang `0x3b`, Demo `0xfb` (S 3.5.1). Die Nummern bleiben, weil sie im Log den Vergleich mit dem Original erlauben.
- Innerhalb eines Zustands gelten typisierte C++-Schnittstellen. Bildschirme sind keine Tasks, sondern `ui::Screen` unter einem `ui::ScreenManager`, den der Front-End-Task besitzt (`on_child_closed` statt Art 5, `UiEvent` statt Nachricht `0x823`). Einheiten, KI, Wanzenlöcher und Skripte sind Klassen mit Methoden; die alten Nummern (`0x219`, `0x283`, `0x1413` ...) stehen nur noch als Kommentar am typisierten Aufruf.

Begründung: Das Protokoll zwischen Wurzel, Front End, Einsatz, Blende und Übergang ist in S als Folge von Nachrichten belegt und testbar (Tabelle 3.7), eine Übersetzung in Methoden brächte nichts. Innerhalb der Subsysteme dagegen sind Nummern nur Ballast; dort hätten die drei Spezifikationen sonst je einen eigenen Nachrichtenbus erfunden.

Blende: eine Logik (`game/fade.h`, `FadeState`, `fade_step`, `fade_overlay_alpha`), zwei Nutzer. Der Blende-Task `0x3a` nutzt sie für Übergänge zwischen Zuständen, der `ScreenManager` für Wechsel zwischen Bildschirmen. Gezeichnet wird höchstens eine Blende je Bild, als letzte Ebene.

## 6. Besitz von Zustand

- Keine globalen Variablen außer dem Log. Alles andere gehört einem Objekt mit klarer Lebensdauer.
- `app::Engine` (Welle 3, `w3-loop`) besitzt die Dienste für die ganze Laufzeit und baut sie in der Startreihenfolge von S 3.1 auf, beim Beenden umgekehrt ab: `files::FileSystem`, `config::Settings`, `game_data::LocaleTable`, `platform::Window`, `render::Renderer` (mit `gfx::TextureRegistry`), `audio::SoundSystem` (mit `platform::AudioDevice`), `input::InputSampler`, `TaskKernel`, `FrameTimers`, `MsTimers`, `FrameClock`, `MainLoop`. Subsysteme bekommen Referenzen auf genau die Dienste, die sie brauchen, nie die ganze `Engine`.
- Der Front-End-Task besitzt `ui::ScreenManager` und die Bildschirme.
- Der Einsatz-Task besitzt für einen Einsatz: `world::World`, `nav::NavMesh`, die Einheiten, `ai`-Objekte, `mission::Controller` und Skript, den Zufall (`MsvcRand`, eine Instanz je Einsatz, Saat setzbar für Vergleichsläufe) und `gfx::ModelLibrary`-Einträge. Mit dem Task endet alles davon.
- Spielstand und Zug (`game_data::PlatoonFile` und daraus `game::units::Platoon`) gehören der Wurzel, weil sie Front End und Einsatz überdauern.
- Threads: Spielthread und Ton-Thread. Der Ton-Thread berührt nur `audio::Mixer` (Befehle über eine Warteschlange ohne Sperren im Spielthread, Rückmeldungen über eine zweite). `files::FileSystem` ist nicht threadsicher und wird nur im Spielthread benutzt; der Ton-Thread bekommt fertig geladene Puffer.

## 7. Gemeinsame Typen und Header

Diese Header gibt es seit diesem Schritt. Sie sind übersetzbar (geprüft durch `engine/tests/test_schnittstellen.cpp`) und ihre öffentliche Schnittstelle ist eingefroren: Das umsetzende Paket schreibt die `.cpp`, darf private Teile ändern und Funktionen ergänzen, aber keine Signatur ändern. Änderungswünsche gehen in den Bericht des Pakets.

| Header | Inhalt | umgesetzt von |
|---|---|---|
| `core/result.h` | `Result<T>`, `Error`, `Status`, `Diagnostic(s)` | fertig (nur Header) |
| `core/random.h` | `MsvcRand`, rand() der MSVC-CRT, Saat setzbar | fertig (nur Header, Test vorhanden) |
| `core/frame_clock.h` | `FrameTime`, `FpsStats`, `FrameClock`, `SubStepper` | `w2-kern` |
| `core/tasks.h` | `Msg`, `TaskId`, `TaskClass`, `MsgArgs`, `Task`, `TaskKernel` | `w2-kern` |
| `core/timers.h` | `FrameTimers`, `MsTimers`, `TimerFlags` | `w2-kern` |
| `data/ini.h` | `data::Ini` | `w2-ini` |
| `data/pow.h` | `data::PowFile`, `PowBlock`, `PowEntry`, `FourCC` | `w2-pow` |
| `assets/image.h` | `assets::Image`, PPM-Kopf, Dekoder, Mip-Kette | `w2-ppm` |
| `render/types.h` | `TextureId` (0 = keine), `Argb`, `PolyVertex`, `ScreenVertex`, `BlendMode`, `Pass` | fertig (nur Typen) |
| `audio/pcm.h` | `audio::PcmBuffer` | fertig (nur Typ) |
| `config/options.h` | `config::GameOptions` (0x3c-Byte-Optionen mit Namen) | `w3-config` |
| `game_data/unit_type_lookup.h` | `game_data::UnitTypeLookup` | Einheiten-Typkatalog (gesperrt, Abschnitt 13) |
| `app/loop.h` | `app::MainLoop`, `Phase`, `LoopConfig` | `w3-loop` |
| `platform/platform.h` (Ergänzung) | `EventType::MouseDelta` mit `dx`, `dy`; `CursorMode`, `Window::set_cursor_mode`; `DisplayMode`, `display_modes()` | `w2-plattform` |

Weitere gemeinsame Typen entstehen in Welle 2 in den Modulen selbst und werden ab Welle 3 genutzt, ohne dass Welle-2-Pakete sich gegenseitig brauchen: `input/input_frame.h` (`InputFrame`), `assets/b2d.h`, `render/scene_state.h` (`ViewParams`), `world/units.h`.

Mathematik: überall `restta::vec2/vec3/vec4/mat4` aus `core/math.h` (spaltenweise wie OpenGL). Kein eigener `Vec3` in `audio` (T 4.2 schlug einen vor). Matrizen aus Dateien (Zeilenvektor-Form, W 2.5) werden beim Lesen genau einmal umgestellt.

Text: Bytes bleiben cp1252 von der Datei bis zur Schrift (eine Glyphe je Byte, G 2.6). Texteingabe aus `platform::EventType::Text` (Unicode) wird in `input` auf cp1252 abgebildet; was es dort nicht gibt, entfällt.

## 8. Namensregeln

- Dateien klein mit Unterstrich, Typen `PascalCase`, Funktionen und Variablen `snake_case`, Konstanten `kName`, Aufzählungswerte `PascalCase`.
- Namen beschreiben die Bedeutung, nicht die Adresse. Unbekannte Felder heißen nach Offset (`unknown_14`, `flag_1c`), bis ein Beleg da ist.
- Kommentare deutsch und knapp. Jede Aussage über das Original mit Adresse (`fn_4b0980`, `0x56b428`) oder Datei; Vermutetes heißt "vermutet". Markierungen: `// ABWEICHUNG:` (bewusst anders als das Original, mit Grund), `// ORIGINAL:` (Eigenheit absichtlich nachgebildet, mit Test).
- Tests: `engine/tests/<modul>/test_<thema>.cpp`, Testnamen beginnen mit `<modul>:` (Filter per Argument). Datentests lesen aus `RESTTA_DATA` und rufen sonst `SKIP`.
- Werkzeuge: `engine/tools/<modul>/<name>.cpp` wird zur Exe `restta_<name>` mit eigenem `restta_main`.
- Paketkennungen: `w<welle>-<kurzname>` (z.B. `w2-ini`). Die Arbeitspaket-Nummern der Spezifikationen (E1, P1, ...) sind zwischen den Spezifikationen doppelt vergeben und gelten nur als Verweis innerhalb ihrer Datei.

## 9. Fehlerbehandlung

- Keine Ausnahmen im Engine-Code (der Testrahmen nutzt sie intern für `REQUIRE`/`SKIP`). Kein `abort` außer in Zusicherungen für Programmierfehler.
- Parser und Lader liefern `Result<T>`; was sie überstehen, sammeln sie als `Diagnostics`. Der Aufrufer schreibt sie ins Log, mit der Kennung der Original-Logzeile, wo es eine gibt (Vergleich `restta.log` gegen `btlog.log`).
- `BinaryReader`: Felder am Stück lesen, `ok()` am Ende prüfen (Grundlage).
- Fehlende Datei, die das Original braucht: Fehler im Log, das Subsystem läuft mit Vorgabewerten weiter, wo das sinnvoll ist (Original stürzt z.B. ohne `st_promote.txt` ab: `ABWEICHUNG`). Fehlende Datei, ohne die nichts geht (kein Spielordner, kein OpenGL 2.1): Meldung im Log, Exit-Code ungleich 0.
- Kein Ton-Gerät: Warnung, Spiel ohne Ton (Grundlage).

## 10. Grafikweg (Entscheidung)

- Nur `render` ruft OpenGL, und dort nur Dateien `gl_*.cpp` (CMake legt sie in `restta_gl`, die Tests binden sie nie). Die Welt-Spezifikation (W 4.2) sah ein eigenes `world/world_renderer.h` mit GL vor; das entfällt. Die Welt baut Netze auf der CPU (`world/terrain_mesh.h`) und übergibt sie dem Renderer.
- Zwei Wege im Renderer:
  1. CPU-Pipeline wie im Original (R 4.1): Clipping bis 32 Ebenen, Projektion, Nebel, Licht auf der CPU, GL rastert `ScreenVertex` mit `gl_Position = vec4(ndc, 1) / rhw`. Für Oberfläche, HUD, Effekte, Linien und zunächst auch Modelle.
  2. Feste Netze für das Terrain: Kacheln zu 8 mal 8 Zellen als VBO mit 16-Bit-Indizes (W 4.1), Umrechnung und Nebel im Shader. Grund: Im Original gehört das Terrain zum eigenen Code der D3D.dll (R 3.11), und die größte Karte hat 66049 Punkte; sie je Bild über die CPU zu schicken, wäre auf der 7800 GTX unnötig teuer. Ob Modelle später auch diesen Weg nehmen, entscheidet die Messung auf dem XP-Testrechner.
- Texturen: Bilder dekodiert `assets/image.h`, Namen und Kennungen verwaltet `gfx::TextureRegistry` (ohne GL, Schnittstelle `TextureBackend`), hochgeladen wird in `render/gl_texture_backend.cpp`. Die Renderer-Spezifikation sah dafür `render/ppm.h`, `render/mipmap.h`, `render/texture_names.h` und `render/textures.h` vor; die Aufgaben wandern nach `assets` und `gfx`, weil auch Werkzeuge und Tests ohne GL sie brauchen.
- Bildschirm-2D der Oberfläche: `ui::Canvas` (abstrakt, mit `RecordingCanvas` für Tests), ein Adapter in `render` setzt ihn auf `submit_screen_polygon` um.

## 11. Bauen und paralleles Arbeiten

- `engine/CMakeLists.txt` sammelt Quellen je Modulordner ein (Kopf der Datei). Kein Paket ändert CMake.
- `-DRESTTA_ONLY="<regex>;<regex>"` baut nur die Grundlage (Welle 1 und `tests/test_schnittstellen.cpp`) und die Quellen, Tests und Werkzeuge, deren Pfad relativ zu `engine/` auf einen der Ausdrücke passt, z.B. `"^data/ini;^data/scan;^tests/data/"`. Jedes Paket baut so, mit seinen eigenen Dateien und denen der Pakete, von denen es abhängt, in einem eigenen Build-Ordner `build/<paket>`. Damit stören halbfertige Dateien paralleler Pakete und gleichzeitige Builds nicht (geprüft: eine absichtlich kaputte Datei unter `engine/data/` bricht den Build nur, wenn der Ausdruck sie einschließt). Ohne `RESTTA_ONLY` wird alles gebaut (Integration, Hauptordner `build/`).
- Systemnahe Plattformdateien kommen über die Muster `platform/win32_system*.cpp` bzw. `platform/posix*.cpp` in `restta_core`, Fenster und Ton (`platform/win32.cpp`, `win32_audio.cpp`, `sdl2.cpp`) in `restta_platform`.
- Prüfung je Paket: Build ohne Warnung (`/W4`), `restta_tests` mit und ohne `RESTTA_DATA`, bei Exe-Änderungen `tools/check_xp.py`.
- Spezifikationen werden während einer Welle nicht geändert (mehrere Pakete teilen eine Datei). Befunde, die eine Spezifikation korrigieren, stehen im Bericht des Pakets; der Architektur-Schritt der nächsten Welle trägt sie ein.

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

## 13. Entscheidungen (30.11.2026)

Entschieden im Chat, gelten für alle Pakete ab Welle 3:

1. Tabellen, die nur in der Exe stehen: eigene Tabellen im Repo mit Quellenadresse (Weg a). Nur abgeleitete Namen, Pfade und Zahlen, keine Spieltexte.
2. Zwischenbilder: Logik fest 30 Hz, gezeichnet wird so schnell wie der Bildschirm, Kamera und Bewegungen werden zwischen den Logikschritten interpoliert.
3. Videos: eigener Indeo-5-Dekoder, aber erst in Meilenstein 7; bis dahin werden Videos übersprungen.
4. Einstellungen: `restta.ini` im Spielordner; vorhandene Registry-Werte des Originals werden beim ersten Start nur gelesen.
5. Originalfehler: Abstürze und fehlende Prüfungen beheben, Spielregeln und Dateiformate unverändert (Vorgabe, vom Auftraggeber nicht widersprochen).

Ursprüngliche Fragestellung:

1. **Tabellen, die nur in der Exe stehen**: Typkatalog (214 Einträge, `0x58e9f0`), Ton- und Videotabellen (943 Pfade, `0x597c78`, `0x59e218`, `0x5a3398`, `0x58cf04`), Leveltabelle (25 Einträge, `0x596478`), Klassentabelle der Kartenobjekte (71 Namen, `0x5abd28`), Cursortabelle (`0x565e98`), Stufen- und Ranglisten (`0x56ccb8`, `0x56cfd8`). Wege: (a) eigene kleine Tabellen im Repo mit Quellenadresse (abgeleitete Namen, keine Spieltexte), (b) zur Laufzeit aus der installierten `StarshipTroopers.exe` lesen (Adressen je Stand verschieden, Ordner ohne Exe möglich). Bis zur Entscheidung sind die betroffenen Pakete gesperrt (Abschnitt 14); Parser und Logik bauen gegen Schnittstellen mit Attrappen.
2. **Zwischenbilder**: 30 Bilder pro Sekunde reichen, oder Interpolation für die Kamera?
3. **Videos**: eigener Indeo-5-Dekoder (groß, Risiko), Videos weglassen, oder unter Windows den System-Codec nutzen?
4. **Einstellungsdatei**: `restta.ini` im Spielordner (Vorschlag), Registry nur lesend zur Erstbefüllung.
5. **Originalfehler**: Vorschlag aller Spezifikationen: Abstürze und fehlende Prüfungen beheben, Spielregeln und Dateiformate unverändert.

## 14. Wellen

Welle 1 war die Grundlage (Stand in `docs/engine.md`). Jede Welle enthält nur Pakete, die gleichzeitig baubar sind und verschiedene Dateien ändern. Ein Paket hängt nur von der Grundlage, den Headern aus Abschnitt 7 und Paketen früherer Wellen ab.

### Welle 2 (16 Pakete, reine Logik und Formate)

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

### Welle 3 (14 Pakete, baut auf Welle 2)

| Paket | Inhalt | hängt ab von |
|---|---|---|
| `w3-loop` | Hauptschleife, Startschalter, Startablauf, Logmarken, `app::Engine`, `main.cpp` | `w2-kern` |
| `w3-flow` | Blende, Übergang, Ablaufsteuerung (Wurzel) gegen `FlowHost` | `w2-kern` |
| `w3-text` | Locale mit Text-Fix, Missionstexte, `interface.txt` | `w2-ini` |
| `w3-plt` | Spielstand `.plt` lesen und schreiben | `w2-ini` |
| `w3-config` | `GameOptions`, Einstellungsdatei, Altwerte aus der Registry | `w2-ini` |
| `w3-b2d` | B2D-Dokument, Schrifttabelle, Werkzeug `b2d_compose` | `w2-ini`, `w2-ppm` |
| `w3-tex` | Texturregister, GL-Texturbackend | `w2-ppm`, `w2-gl` |
| `w3-sound` | sounddef, Musikstrom | `w2-ini`, `w2-wav` |
| `w3-terrain` | Kartendatei `terrain.ter`, `dobjsample.dat`, Modell-Strahltest, Prüfungen an echten Karten | `w2-pow`, `w2-welt` |
| `w3-renderer` | Renderer-Fassade: Polygone, Linien, HUD, Flush über GL | `w2-gl`, `w2-rmath`, `w2-queue` |
| `w3-ui` | Widget-Baum, Knopf, Eingabefeld, Canvas mit `RecordingCanvas` | `w2-eingabe` |
| `w3-belegung` | Tastenbelegung im Einsatz, Kamerasteuerung | `w2-eingabe` |
| `w3-soldat` | Soldat und Unit-Zeile, Ausrüstung, Schaden | `w2-einheiten` |
| `w3-navnetz` | Navigationsnetz aus der Wegnetz-Datei | `w2-nav` |

### Danach (Planung, Pakete werden im Architektur-Schritt der jeweiligen Welle ausgearbeitet)

- Welle 4: Bildschirmverwaltung, Ladebildschirm und Front End bis zur Trainingsauswahl (U U4, U6, U7, Meilenstein 3), Mauszeiger und Tooltips (U U9), Renderer-Anzeige und Modi (R R9), Modelle zeichnen (R R8), Terrain-Stapel (R R10), Kamera und Terrainnetz (W W6, W7), Modellbibliothek (G), `SoundSystem` (T T8, Meilenstein 4), Wegsuche (K P3), Animationswiedergabe (O E8), Missionsdateien (K P4, P5).
- Welle 5: Terrain und Kartenobjekte zeichnen, Welt-Fassade (W W8 bis W10, Meilenstein 5), Laufzeiteinheit (O E10), Einsatz-Eingabe (E E7), Missionssteuerung und Trainingsskripte (K P8 bis P13), HUD (U U13), Optionen (U U8).
- Welle 6 und folgende: übrige Missionsskripte (K P14 bis P34), Kampagnenseiten, Laden/Speichern, Taktikkarten (U U10, U11, U14), Filmspieler (T T11), Vergleichswerkzeuge (R R11, T T12).
- Gesperrt bis zur Entscheidung 13.1: Typkatalog (O E1), Modellnamen (O E9), Tontabellen (T T3), Leveltabelle und Kampagne (K P6), Klassentabelle der Kartenobjekte (W), Cursortabelle (U U9 teilweise). Gesperrt bis 13.3: Indeo 5 (T T10).
- Integration: ein Agent führt zusammen, prüft auf dem Build-Rechner und XP-Testrechner (Meilenstein 6 bis 8).
- Abschluss: Methodik-Dokument `docs/methodik.md` (Wunsch 30.11., Meilenstein 9): wie das Spiel nachgebaut wurde, vom Reverse Engineering über den Nachbau mit Hooks bis zur eigenen Engine, als Vorlage für andere Spiele. Ein erster Stand entsteht am Ende dieses Laufs (Paket `w4-methodik`) und wird bei der Integration fortgeschrieben.
