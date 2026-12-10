# Eigene STTA-Engine (Branch `engine`, #3251): Welle 5

Teil von [docs/engine.md](../engine.md).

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
