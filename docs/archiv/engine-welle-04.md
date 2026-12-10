# Eigene STTA-Engine (Branch `engine`, #3251): Welle 4

Teil von [docs/engine.md](../engine.md).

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
