# Architektur der Engine `restta` (Branch `engine`, #3251): Exe-Tabellen und Korrekturen (15, 16)

Teil von [docs/engine/architektur.md](../architektur.md).

## 15. Tabellen aus der Exe (Entscheidung 13.1)

Tabellen, die nur in `StarshipTroopers.exe` stehen (keine Datei der Installation enthält sie), bekommen eine eigene Fassung im Repo. Regeln:

- Ort: im Modul des Nutzers als `engine/<modul>/<thema>_table.h` (Struktur mit Namen, `std::span` oder `std::array` der Einträge) und `<thema>_table.cpp` (die Einträge als `constexpr`-Daten). Kein Laden zur Laufzeit, keine Datei neben der Exe; die Engine braucht die Original-Exe nie.
- Inhalt: nur Zahlen, Pfade, Dateinamen und Bezeichner, die das Spiel intern nutzt (Typnamen `ST_UNIT_TYPE_...`, Klassennamen der Kartenobjekte, Modellkürzel). Keine Texte, die der Spieler liest: Für sie steht die Zeilennummer der Locale-Tabelle in der Tabelle, der Text kommt zur Laufzeit aus `Locale/LocaleData.<sprache>`.
- Beleg: Kopf der `.cpp` nennt Stand (Nvidia, Basis `0x400000`), Startadresse, Zahl und Größe der Einträge, Feldaufbau mit Offsets und die Funktion, die die Tabelle liest. Jeder Eintrag trägt seinen Index als Kommentar, wo die Tabelle mehr als 16 Einträge hat. Felder ohne belegte Bedeutung heißen nach Offset (`unknown_08`).
- Prüfung: Ein Datentest vergleicht jeden Eintrag mit der Exe der Installation über `tests/exe_image.h` (`test::ExeImage`, virtuelle Adresse zu Dateiposition über die Abschnittstabelle). Der Test überspringt sich ohne `RESTTA_DATA` oder wenn die Exe nicht der Nvidia-Stand ist (PE-Zeitstempel `0x3bdd24e3`).
- Entstehung: von Hand aus Ghidra, `docs/` und dem Referenz-Build oder mit einem Skript, das die Werte ausgibt; Skripte nur über `uv run --no-project python -I` und nicht ins Repo, wenn sie Spieldaten in Dateien schreiben. Abgelegt wird nur die `.cpp`.
- Stände: Die Tabellen gelten für alle drei Stände, solange die Docs keinen Unterschied der Werte belegen; Unterschiede kommen als eigene Spalte oder eigener Kommentar dazu.

In Welle 3: Tragfähigkeit `0x56d288` bis `0x56d300`, Aufrüstungen `0x56d318`, Stufentabelle `0x56ccb8`, Höchstzahl je Rang `0x56cfd8` (`w3-soldat`), Klassentabelle der Kartenobjekte `0x5abd28` (`w3-terrain`). In der Vorbereitung von Welle 4: Videotabelle `0x58cf04` (`video/video_table.cpp`). In Welle 4: Typkatalog `0x58e9f0` und Modellnamen (`w4-typkatalog`), Effekt-, Musik- und Sprachtabellen `0x597c78`, `0x59e218`, `0x5a3398` (`w4-ton`), Leveltabelle `0x596478` und Levelnamen der Trainingsknöpfe (`w4-level`), Cursortabelle `0x565e98` (`w4-cursor`), Knopfnamen `0x58bb28` und Rahmenliste `0x58b948` des Front Ends (`w4-frontend`). In Welle 5: Schlüsseltabelle des PLParser `0x56aef8` (`w5-missionsdateien`), Vorlagen- und Einheitentabellen `0x593060` bis `0x593870` und Gesichtertabelle `0x592488` (`w5-zugvorlagen`).

## 16. Korrekturen an den Spezifikationen (Befunde aus Welle 2 bis 9)

Die neun Spezifikationen bleiben als Text unverändert; was die Pakete von Welle 2 und 3 am Original nachgemessen haben, gilt vor ihrem Text. Einzelheiten und Belege stehen in den Kommentaren am Code der genannten Dateien.

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| S `start-schleife.md` | 3.6.1, Klemme der Bildzeit | Klemme (5) ist richtig: unter 0,001 oder über 1,0 wird 0,001 | `core/frame_clock.cpp` |
| S | 3.6.4 | auch `t` gleich der unteren Grenze ergibt den festen Schritt | `core/frame_clock.cpp` (`SubStepper`) |
| S | `ticks_in_period` | zeigt im abschließenden Tick noch N | `core/frame_clock.cpp` |
| S | 4.3 Skizzen | maßgeblich sind `core/frame_clock.h`, `core/tasks.h`, `core/timers.h`, `app/loop.h` | |
| D `dateien-formate.md` | 5 | `3758161984` ist `0xE0010040` (Flagspalte als Bitmuster, kein Überlauf) | `game/units/attr_table.cpp` |
| D | 2.1, Zahl der Missionstexte | 49 Dateien `missiontext.*` in der Installation, nicht 50 (je 25 eng/ger) | Zählung in `<game folder>` |
| D | 2.9 POW | Felder `+0x0c`, `+0x14`, `+0x108` belegt; Kopf `+0x128` = `0x130` | `data/pow.h` |
| D | 2.6 | acht Verweise je Zeile ist richtig | `game/units/attr_table.h` |
| D, G | 4.2 Skizzen | Parser liefern `Result<T>` nach Abschnitt 9, keine eigenen Fehlertypen | |
| G `grafik-assets.md` | 5.1 | Positionsindex der Schlüssel hat 16 Bit (`0x7fff8 = 0xffff << 3`), nicht 12 | `assets/anim_keys.h` |
| R `renderer.md` | 4.2 | Shader rechnet den halben Pixel mit +0,5 | `render/gl_backend.cpp` |
| R | 3.5 | Flag `0x1000000` zeichnet volle Batches sofort | `render/draw_queue.cpp` |
| R | 3.8 | Entfernungsausblendung ist Wert `0x4` (Bit 2); Licht rechnet schon in 0..255; Gegenlicht macht heller | `render/lighting.cpp` |
| R | 5.1 | Nebelbeginn bei Eintrag 6 ist 177,99 | Bericht `w2-rmath`, `tests/render/` |
| R | 3.3 | Alpha-Bits `0x8000` und `0x20000` gehören in die Tabelle | `render/blend_state.h` |
| R | Kommentar im Referenz-Build | `src/d3d/game/d3d_08.cpp:1098` benennt `0xe`/`0x2f` falsch: `0xe` ist ZWRITEENABLE, `0x2f` ZBIAS | `render/blend_state.cpp` |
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
| S `start-schleife.md` | 3.9, `game/transition.h` | `text_arg` ist die Textfarbe des Ladebildschirms (`0x52c760`); dessen zweiter Text (MissionName) erscheint im Original nie (bleibt weg, 2.12.) | `ui/loading_screen.cpp` |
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
| T | T10, Indeo 5 (überholt durch 13.26, Dekoder entfernt) | alle 2575 Bilder der drei Filme bitgleich zu libavcodec; RGBA nach BT.601 mit begrenztem Bereich; Zahlentabellen in eigener Anordnung (13.16 f) | `video/indeo5.cpp` |
| U `oberflaeche.md` | Front End | die Kommas fehlten wegen der Schriftwahl, nicht wegen `ui/text.cpp`; Versionszeile "Ver: 1.1" wie das Original | `ui/frontend/*.cpp` |
| S `start-schleife.md` | 3.7, Training | `0x5bb1a4` (Training) entscheidet nach dem Sieg zwischen Trainingsauswahl und Kampagne; die Engine setzte es nicht (Entscheidung 13.18) | `app/flow_host.cpp` |
| alle | Ereignisse | Ereignisse aus den Ladeschritten tragen Tick 0 und gingen beim ersten `begin_tick` verloren; seit der Vorbereitung von Welle 7 behält `EventQueue` sie bis zum ersten Tick | `game/events.h`, Test in `tests/game/test_unit_list.cpp` |
| Modulkarte | `mission` | `mission/units.cpp` bindet `render/projection.h` ein (Klickziel `unit:`), außerhalb der Modulkarte; geduldet, weil nur Bildschirmpunkte gerechnet werden (Wunsch: in die Integration verschieben) | `mission/units.cpp` |

Befunde aus Welle 7 (eingetragen in der Vorbereitung von Welle 8; Quellen: "Offen nach Welle 7" und "Behobene Brüche" in `docs/engine.md`, die Kommentare am Code und die Änderungen vom 4.12.; die Berichte der zehn Pakete liegen nicht als Datei vor, darum steht hier nur, was im Code oder in `docs/engine.md` belegt ist):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| O `objekte-einheiten.md`, K | Strukturen | `0x473b10` ist der Rückruf der Klappziele (Klasse 0xf7, `table_entry_f7_poptarget_473aa0`, Typen 42 bis 44), nicht die Käfig-Animation; Spuren "up"/"down" (`flag_toggle_4739f0`), zerstört "Down" | `game/weapon_table.h`, `game/units/unit_anim_table.h` |
| K `ki-missionen.md` | 3.5, Landung `launch_v` | das float-Feld der Marke trägt keinen Blick (C1M1A schickt 0 ohne Richtung, C1M1B atan2 von (1, 0, 0), ebenfalls 0); Blick aus der Startplatz-Tabelle: C1M1A (0, 1, 0), C1M1B (1, 0, 0), C1M7 (0, 1, 0) | `app/mission_systems.cpp` (`bridge_signals`), `mission/start_positions_table.cpp` |
| S `start-schleife.md` | 3.7, Training | `0x5bb1a4` ist der Schalter "Trainingszug": 1 nach einem Training, Sieg führt in die Trainingsauswahl (13.18) | `app/flow_host.cpp` |
| K | 3.6, Nachschub | Nachschub gibt es nach jedem Level außer c1m2 und c3m7 (Vergleiche bei `0x51fa36` bis `0x51fa94`), nicht "bei c1m2, c1m7, c2m7, c3m7"; die Zahl 3 statt 6 ist unerreichbar (ORIGINAL); Wunden wirken nach dem Einsatz nicht weiter (kein Feld im Spielstand) | `game/campaign.h` |
| K, U `oberflaeche.md` | Nachrichten an die Mission | Absender belegt: 0x917 Rückholboot gelandet (Rückholboot-Sequenz `0x5048a0` Fall 9), 0x918 Wanzenloch zerstört (`cleanup_spawn_effects_43b540`), 0x919 Leutnant tot (Ausgang meldet das HUD, 0x584ee0), 0x91f gefangener Bug abgeholt (Klasse 0xba, `entry_ba_message_50de30`), 0x928 "call retrieval" (`command_buttons_update_4a98f0`, Sonderbefehl 0xc des Leutnants, Text 0x56c96c) | `mission/scripts/c1m2.h`, `c1m5.h`, `c1m7.h`, Entscheidung 13.27 |
| K | MISSCONT, Rückholzone | `table_entries_update_4f2ea0` setzt Zustand 3 und `owner_flag28_bit8_4aded0(1)` (Ruf frei), wenn die Zone aktiv ist, der Leutnant höchstens 40 m vom Knoten steht (Abstand² <= `0x55c8b0` = 1600) und Wert +8 des Eintrags passt (vermutet: kein Gegner, sonst Zustand 2); `table_entry_flag4_set_4f2d00` setzt die Schalter 0x80/0x100 des HUD auf gesperrt | `mission/scripts/c1m2.h`, `mission/retrieval.h` |
| K, O | Zugplätze | `mission/units.cpp` setzt `Unit::platoon_slot` auf den Platz in der `.plt` (36 bis 56), die Skripte zählen 0 bis 20 über `mission::strike_team_place` (13.24, 13.29) | `mission/script.h`, `game/units/unit.h` |
| K | Pflichtausrüstung | `missions/<level>/interface.txt [mandatory]` (`briefing_read_mandatory_52b7a0`) wählt im Original der Spieler im Ausrüstungsbildschirm; ohne ihn endet C1M1C im ersten Bild (13.23) | `app/mission_systems.cpp` (`equip_mandatory`), `game/campaign.cpp` (`complete_mandatory`) |
| U | HUD, Kinobalken | die Box `White32` aus `hud.b2d` deckt nicht; Kinobalken sind volle Farbflächen der Höhe Zustand · 64 (`draw_bars_52cec0`) | `ui/ingame/hud.cpp` |
| U | HUD, Sprechkopf und Blende | Sprechkopf y = Höhe des oberen Kinobalkens (`0x52ca80`: Grad +0x10 mal 64.0 aus `0x55c6a0`), ohne Balken 0; die Blende der Wurzel liegt in der Tiefe der Wurzelansicht (Schlüssel 1000) über dem HUD | `ui/ingame/hud.h`, `app/engine.cpp` (4.12.) |
| U | HUD, UnitInfo | Lebensring um das Gesicht (`slot_fade_quad_4ac960`, `draw_rotated_quad_flat_4aca20`: Mitte (73, 90), Winkel (1 - r) · 2.4, Farbe aus r), Waffensymbol aus `UnitTypeIcons` (`panel_slots_refresh_4ab3c0`, `unit_type_icons_load_4b08e0`); offen: Munitionsbalken, aktive Waffe, Leer-Symbol (`slot_entry_draw_4ac7a0`) | `ui/ingame/hud.h` |
| K | Wegnetz ENDGAME | ENDGAME hat im Wegnetz keine Region (sieben Knoten der Typen 9 und 0xe); "im Wegnetz" heißt dort nur "auf der Karte" (13.21 b) | `mission/start_positions_table.cpp` |
| K, R | Skriptsequenzen | `.sse` ist Text mit `[C<i>]`, `[Definition]` (Kopf "Blue Tongue Scripted Sequence Compiler"); Befehle `N<k>C<j>` mit Nummer und Argumenten (7 Objekt anlegen, 8 Befehl an ein Objekt, 3 Name, 1 Kamera); Zeit vermutet 4800 je s (`0x5422a0` rechnet SPW-Spuren mit 4800, `c1m2_init.sse` Length=160) | `world/sse_file.h` (Vorbereitung Welle 8) |
| T `ton-video.md` | Filme | seit 13.26 ohne Bild; T10 (Indeo 5) und der Bildteil von 13.17 gelten nicht mehr | `video/movie_player.cpp` |

Befunde aus Welle 8 (eingetragen in der Vorbereitung von Welle 9; Quellen: "Offen nach Welle 8" und "Behobene Brüche" in `docs/engine.md`, die Kommentare am Code und der Probelauf der Vorbereitung; die Berichte der neun Pakete liegen nicht als Datei vor):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| K `ki-missionen.md`, R | Skriptsequenzen | Zeitbasis 4800 je s belegt (`scripted_sequence_load_51ad50` speichert Length mal `0x55c95c` = 1/4800 in +0x2c, `ss_sequence_message_51bbc0` zählt Bildzeit mal Rate); Lagen in cm mal 0.01f, kubische Bézier, Ende nach ceil(Length/160) Ticks; Befehle 7, 8, 3, 1, 9 belegt in `ss_sequence_update_51be70` | `world/sse_file.h`, `mission/sequence_player.h` |
| K | MISSCONT, Rückholzone | Zonentabelle `0x5b8620` mit Zuständen 0 bis 5 wie `table_entry_set_state_4f3020`; Wert +8 des Eintrags zählt die Terraner in der Region der Zone; Ruf frei mit Leutnant in 40 m und Zustand Ready | `mission/retrieval.h`, `game/events.h` (`RetrievalState`) |
| K | Rückholboot | Rückholboot von Kapitel 1 ist `0x518d70` (Fall 9 "Land" meldet 0x917); `0x5048a0` ist SSC2M4_FarmOUT | `game/events.h` |
| O `objekte-einheiten.md` | Waffen | Fanggewehr Klasse 0xd8 (Netz als Geschoss), Fangschiff 0xba (`entry_ba_message_50de30`, "CapShipPickUpBug"); Plasma-Bug Klasse 0xac hat keinen Fall für 0x23b, seine Kugel 0xad ruft `fn_4a5280` nie (kein Schaden); Granate fliegt im Bogen (`0x453ec0`) und prüft im Flug nur Karte und Kartenobjekte; Wanzenlöcher (Typ 0x22) beschießen alle Waffen außer dem Fanggewehr auch ohne Befehl (`cmd_allowed_for_type_429d40`) | `game/weapons.h` |
| K | C1M6 | `0x935` hat keinen Absender; die geratene Abbildung von `RetrievalCalled` auf 0x935 entfällt | `mission/scripts/c1m6.h` |
| U `oberflaeche.md` | Ergebnistext | der Ergebnistext eines Einsatzes erscheint nur im Endbildschirm `0x530d80` | `mission/script.h` (`MissionStatus::result_line`) |
| K | Skriptklassen | `tables_register_all_4ed8e0` registriert die Skriptklassen 5 bis 0x1c (C1M1A bis C3M7, Handler und Größen in `mission/script_registry.h`). **Berichtigt (#3547):** Klasse 0x1d (ENDGAME, Leveltabelle +0x00 = 29) steht nicht dort, aber in `tables_register_all_51aa30` (`table_entry_init_id1d_4ecbf0`, Handler `0x4ecc50`, 0x48 Byte); `fn_4edb00` sucht die Klasse in derselben 500er-Tabelle (`table_500_find_by_key_5382c0`) und findet sie, die Annahme "0x926 mit 1, kein Missionsskript" war falsch. ENDGAME hat ein Skript: die Endsequenz und der Abspann (`mission/scripts/endgame.h`, `docs/engine.md` Abschnitt ENDGAME) | `mission/scripts/endgame.*`, `mission/script_registry.h` |
| K | C1M2, Wanzenlöcher | `missions/c1m2` enthält neben den fünf Lochdateien `bh_sample.txt` (Vorlage mit Schlüsseln wie `bug_limit`, `reserve_timer`, die der Leser als unbekannt meldet); die Zahl 6 im ersten Zieltext ist vermutlich diese Datei (nicht geprüft, `w9-c1m2`) | Probelauf der Vorbereitung Welle 9 (`welle9-vorbereitung-c1m2-kopflos-restta.log`) |
| alle | Formationen | `MovementSystem::set_formation_names` war seit Welle 6 unverbunden (jeder Formationsindex galt als keine Formation); verbunden seit der Integration von Welle 8 | `app/mission_systems.cpp` |
| O, K | Kampf aus der Nähe | Krieger töten im Nahkampf Soldat um Soldat, Ursachen nicht getrennt (kein Trennen, keine Vergeltung auf Schaden, Granaten gegen Bugs im eigenen Team, Mindestabstand der Gewehre); Notlösungen 13.40 bis zum Beleg am Original | `game/weapons.cpp`, `mission/move.cpp` |

Befunde aus Welle 9 (eingetragen in der Vorbereitung von Welle 10; Quellen: "Offen nach Welle 9", "Behobene Brüche und Verbindungen" in `docs/engine.md`, die Entscheidungen 13.51 bis 13.67, der Code-Audit nach Welle 9 und der Probelauf der Vorbereitung):

| Spezifikation | Stelle | gilt jetzt | Beleg im Code |
|---|---|---|---|
| O `objekte-einheiten.md`, K | Schaden, Vergeltung | Die Schadensmeldung 0x219 an Soldaten (`0x413930`) merkt nur den Treffer, Soldaten nehmen den Angreifer nicht als Ziel (13.55 a); Zielhaltezeit 0,4 s, Sonderwaffen nur auf Befehl, Klauentakt des Kriegers belegt, der übrigen Bugs nicht | `game/weapons.cpp` |
| O, K | Anhalten zum Kämpfen | Ein Soldat mit Auftrag Move hält an, solange seine Waffen "angehalten" melden (`dispatch_by_mode64_429e90`, 13.67 b); Audit: die Sichtprüfung fehlt, `Unit::hit` fällt erst ohne Ziel, ein neuer Befehl löscht es nicht (Soldat steht dauerhaft hinter einer Wand). Strukturen halten nicht an (13.67 c, vermutet) | `game/weapons.cpp`, Prüfung `w10-gefecht-original` |
| O | Sicht | Der sichtversperrende Körper ist mit `kSightBodyFactor` 0,4 geschätzt (ABWEICHUNG); das Original prüft Dreiecke der Modelle (vermutet, Beleg `w10-gefecht-original`) | `game/weapons.cpp` |
| K `ki-missionen.md` | Munitionsdepot | Klasse 0xbe nach `unit_refill_in_range_46d0d0`: Vorrat ContextSensitiveValue, Reichweite SIZE + 4,5 m, ganze Magazine zum Preis der Munition (Bedarf in Magazinen vermutet, 13.67 e); Gegenstände 0xc3 und Typen 0x62 bis 0x65 fehlen | `game/weapons.cpp` |
| W `welt-terrain.md` | Bodenhöhe | Boden unter der Einheit ab Lage plus 1 m, Decken zählen nicht (`World::ground_below`, 13.67 h), Näherung für `ground_height_objects_488fd0` (Objekte am Knoten) | `world/world.cpp`, Ersatz `w10-wegnetz` |
| K | Steuerblock 0x20 | Steuerblock 0x20 der Skripte setzt vermutlich die höchste Kostenklasse der Wegsuche (C1M7 Sigma 5, 13.67 j); seit 13.73 eigene Art `UnitControl` | `game/events.h`, `app/mission_systems.cpp` |
| K | Knotenauslöser | nur für bewegliche Einheiten (nicht Object, nicht Structure, 13.67 i), in C1M6/C1M7 nur Soldaten (13.61) | `mission/controller.cpp` |
| K | Wecken | `unit_order_step_41fce0` ist eine Regel der Einheiten für alle Einsätze (13.75); die Skriptkopien in C1M3 (3D) und C3M4 (2D) widersprechen sich | `mission/wake.h` |
| K | Marken ohne Leser | `c3m3_truck_mode`, `c3m3_truck_attach` hatte niemand umgesetzt (C3M3 nicht gewinnbar), `c3m_novabomb` hat keinen Erzeuger (C3M1, C3M7 nicht gewinnbar); C3M7 zählt Bomben als unbegrenzt, weil die Engine den Leutnant mit unbegrenzter Munition ausrüstet (13.63 b), die Niederlage "weniger Bomben als offene Punkte" tritt nie ein | `mission/scripts/c3m3.cpp`, `c3m7.cpp`, 13.73 |
| K | Skriptklassen | ENDGAME ist Klasse 0x1d über `tables_register_all_51aa30` (13.62, 13.63), nicht über `tables_register_all_4ed8e0` | `mission/script_registry.h` |
| K, R | Skriptsequenzen | Klassentabelle mit 61 Einträgen deckt alle 135 `.sse` (13.51); Binden über Marken (seit 13.73 `SequenceAttach`) | `mission/sequence_class_table.cpp` |
| O | Spezialisten | Spezialistenzeilen (Sanitäter 120) addieren HP und SPD des Grundtyps 122 (13.67 g) | `mission/units.cpp` |
| U `oberflaeche.md` | HUD, Auflösung | Bei 2560x1440 ist die Leiste des HUD in Originalgröße winzig unten rechts; das Original kennt nur 640x480 bis 1024x768, die Engine braucht eine virtuelle, an den Rand verankerte Oberfläche (Handbuch 4, 13.71) | `ui/ingame/hud.cpp`, `w10-hud` |
| U | HUD, Plätze | Geweckte Verwundete (C1M3), Owen (C1M6) und Peatree bekommen keinen Platz in der Leiste; im Original vergibt `unit_slot_assign_4f1fa0` Plätze auch nach dem Laden | `ui/ingame/hud.cpp` |
| alle | Abbau | `MissionSystems` baute die Sequenzen nach dem HUD ab, `~SequencePlayer` rief über die Kamera das freigegebene HUD (Use-after-free beim Ende während einer Sequenz); seit der Vorbereitung von Welle 10 werden die Sequenzen zuerst abgebaut | `app/mission_systems.cpp` |
