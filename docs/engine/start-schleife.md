# Neubau: Start, Hauptschleife, Spielzustände, Zeit

Spezifikation für die eigene Engine (`docs/engine.md`, Branch `engine`). Grundlage: `docs/start-und-schleife.md`, `docs/frame.md`, `docs/grundbibliothek.md`, `docs/eingabe.md`, `docs/objekte.md` und der 1:1-Nachbau in `src/re/game/*.cpp` (Nvidia-Stand, Exe-Basis `0x400000`). Adressen sind virtuelle Adressen der Nvidia-Exe, Namen wie in `symbols/nvidia-StarshipTroopers-code.txt`.

Kennzeichnung: **belegt** heißt Adresse oder Datei als Beleg, aus dem Maschinencode bzw. dem nachgebauten Code gelesen. *Vermutet* heißt Deutung ohne Beleg im Code (Name, Zusammenhang, Laufzeitbild). Deutungen stehen immer als "vermutet" da, auch wenn sie naheliegen.

Stand 30.11.2026. Nichts in diesem Dokument hängt an Adressen im Neubau; die Adressen sind nur Belege.

## 1. Zweck und Grenzen

### Was das Subsystem im Original tut

1. Programmstart: Log anlegen, Optionen lesen, Startschalter auswerten, CD-Prüfung, Engine-Grundlage und Spiel aufbauen (`game_winmain` `0x401b10`, `engine_init` `0x533910`, `game_init` `0x401e70`).
2. Hauptschleife: Windows-Nachrichten abholen, sonst ein Frame (`game_frame` `0x402240`), bis das Beendigungs-Flag steht (`app_quit_requested` `0x533f70`, Global `g_quit_requested` `0x5bc834`).
3. Frame: feste Folge von Phasen (Uhr, Millisekunden-Zeitgeber, Nachrichten, Eingabe, Frame-Zeitgeber, fünf Objektphasen, Zeitfaktor, Zeichnen), nach jeder Phase Nachrichten zustellen und Ende prüfen.
4. Zeit: Frame-Dauer, Mittel über drei Frames, FPS, Zeitfaktor der Welt, aufsummierte Millisekunden, Zeitgeber in Frames und in Millisekunden.
5. Spielzustände: Es gibt keine Zustandsvariable. Die Zustände sind ein Baum von "Tasks" (Name aus den Logtexten, z. B. "ROOT: Input task" bei `0x56083c`), die über Nachrichten angelegt, benachrichtigt und zerstört werden. Der Wurzel-Task (Klasse 1, Handler `0x4025f0`) schaltet zwischen Front End, Übergangsbildschirm, Einsatz und Demo und beendet das Programm.
6. Blende (Task `0x3a`) und Übergangsbildschirm (Task `0x3b`) als Teil der Zustandswechsel.
7. Herunterfahren (`game_shutdown` `0x402100`, `engine_shutdown` `0x533aa0`).

### Abgrenzung für den Neubau

Zu diesem Subsystem gehören: Startablauf, Startschalter, Hauptschleife und Frame-Aufbau, Uhr und Zeitfaktor, beide Zeitgeberarten, Nachrichtenwarteschlange und Zustellung, Task-Baum (Klassenregister, Instanzen, Lebenszyklus), Wurzel-Task mit der Ablaufsteuerung, Logik der Blende, Protokoll des Übergangsbildschirms, Pause-Schalter der Welt, Herunterfahren, Profiler-Marken im Log.

Begründung für Nachrichten und Task-Baum hier: Warteschlange, Frame-Zeitgeber und Millisekunden-Zeitgeber sind Phasen von `game_frame`; die Zustandswechsel laufen nur über sie. Andere Subsysteme (UI, Einsatz) bauen darauf auf und bekommen eine fertige Schnittstelle (siehe offene Frage zur Zuständigkeit).

Nachbarn:

| Nachbar | Was er liefert oder bekommt | Beleg im Original |
|---|---|---|
| Plattform (`engine/platform`) | Fenster, Ereignisse, `now_seconds`, `sleep_ms`, `set_vsync`, Puffertausch | `main_wndproc` `0x4021b0`, `time_ticks` `0x531b70` |
| Log (`engine/core/log.h`) | Logzeilen, Startschalter `debuglog` schaltet die Spiel-Ausgabe | `bt_log` `0x531e00`, `g_log_enabled` `0x5bc1bc` |
| Dateien (`core/files.h`) | Spielordner, Pfade ohne Groß-/Kleinschreibung | `set_working_directory` `0x533b60` |
| Konfiguration | Optionen (0x3c Byte), Ersatz für die Registry | `options_read` `0x402f90` |
| Locale | Sprache vor dem Spielstart, Zeile 1044 im Übergang | `0x401700`, `0x401a70`, Root `0x402ad5` |
| Eingabe | `input_poll` als Phase, Eingabe-Task (Klasse 2) | `0x533660`, `table_entry_02_479520` |
| Objekte/Welt | Objektphasen a bis e, nutzen den Zeitfaktor | `0x536ad0` ... `0x536b70`, `docs/objekte.md` |
| Renderer | Zeichnen der Ansichten, Anzeige neu einrichten (640x480 bzw. Benutzerauflösung), Grafik-Neuladen | `views_render` `0x5361e0`, Renderertabelle `+0x1c` |
| UI / Front End | Task `0x22` ("Federal Network") und seine Bildschirme `0x23` bis `0x36`, Schriften, Inhalt des Übergangsbildschirms | `register_entries_all_52ab50`, `docs/eingabe.md` |
| Einsatz | Task 4 und die Missionsklassen | `tables_register_all_4ed8e0`, Handler `0x4edb00` |
| Ton | Ton-Init beim Start, Lautstärke folgt der Blende | `sound_init_4f3ab0`, `sound_set_sfx_master_volume_4f5720` |
| Video | Intro-Filme, wenn `nomovies` fehlt | Root `0x40284b` ("[ROOT]: Play movies!") |

## 2. Beteiligte Dateien und Formate

### 2.1 Dateien der Installation (`D:/Games/stta/restta`, nur gelesen)

| Pfad | Größe | Rolle für dieses Subsystem | Beleg |
|---|---:|---|---|
| `StarshipTroopers.exe` | 1,7 MB | nur Beleg (Strings, Konstanten), wird vom Neubau nicht gelesen | |
| `btlog.log` | 210 Byte (Kopf ohne `debuglog`) | Log des Originals, Vergleichsquelle | `log_create` `0x532000` |
| `fmv/bluetongue logo.avi`, `fmv/hasbro logo.avi`, `fmv/starship troopers.avi` | 3,9 MB, 2,4 MB, 24,0 MB (3 Dateien) | Intro-Filme, die das Front End beim Start zeigt, wenn `nomovies` fehlt | Dateien vorhanden; dass genau diese Filme laufen, ist *vermutet* (Abspielen im Video-Nachbarn) |
| `export/pows/tset.dat`, `qtset.dat`, `materials.dat` | 81,0 KB, 1,0 MB, 103,3 KB | Pfade `EXPORT/Pows/<name>` setzt WinMain vor `game_init` (`0x534020`, `0x534060`, `0x5340a0`); Format beim Welt/Renderer-Nachbarn | `game_winmain` `0x401b10` |
| `sprites/effects/fadeblank.ppm` | 16467 Byte | Bild der Blende | String `0x560af8`, `fadeblank_message_403b00` |
| `interface/interface.b2d` | 58135 Byte | Oberfläche des Übergangsbildschirms (UI-Nachbar) | Kommentar zu `entry_3b_message_52c400` |
| `fonts/Fonts_<sprache>.b2d` (`fonts/` 8 Dateien) | 24183 Byte (eng) | Schriften, lädt der Wurzel-Task beim Start und bei `0xe13` | `fonts_load_402dc0`, Root `0x402c8c` |
| `locale/localedata.<sprache>` (5 Dateien) | 26,6 KB (eng) | Zeile 1044 ("Returning To HQ....") für den Übergang; fehlt in `localedata.eng`, steht nur in den Exes 1.0/1.1 (`stta-re-locale.txt`, `docs/locale.md`) | Root `0x402ae5` (`locale_get_string(0x414)`) |
| `Demo/Demo.b2d` | fehlt | Demo-Task `0xfb` lädt sie; in der Installation gibt es keinen Ordner `Demo` (Suche nach `*demo*` ohne Treffer) | Kommentar zu `0x531420` |

Der Neubau schreibt sein eigenes Log `restta.log` (Gerüst Meilenstein 0). `btlog.log` dient nur dem Vergleich.

### 2.2 Kopf von `btlog.log` (belegt, `log_create` `0x532000`, Datei in der Installation)

Zeilen in dieser Reihenfolge, CRLF: `>Blue Tongue Software Log for Starship Troopers.`, Leerzeile, `>Windows installed in: <ordner>`, `>Computer Name: <name>`, `>User Name: <name>` (im Original immer leer, Puffergröße nicht initialisiert, `docs/grundbibliothek.md`), `>LOG [<pfad>] created <ctime>`. Danach nur mit `debuglog` weitere Zeilen. Für den Vergleich wichtig sind die Zeilen `STMAIN:`, `WinMain:` und die `[BTPROFILE]`-Marken (Abschnitt 3.2).

### 2.3 Startschalter (belegt, `game_winmain` `0x401b10`)

Jeder Schalter wird per `strstr` irgendwo in der Kommandozeile gesucht, Groß-/Kleinschreibung zählt, Reihenfolge wie in der Tabelle.

| Schalter | Wirkung | Global | Hinweis |
|---|---|---|---|
| `sound %d` | Ton an (Wert != 0), Standard 1 | `0x5baf34` | `strstr("sound")` trifft auch `sounddevice ...`; dann scheitert `sscanf("sound %d")` und der Standard 1 bleibt |
| `sounddevice %d` | Tongerät | `0x5baf2c` | |
| `soundsoftwareonly` | nur Software-Ton | `0x5baf30` = 1 | überschreibt `options_apply` |
| `soundsetlatency %d` | Ton-Latenz | `0x5baf38` | |
| `nonexclusive` | Eingabe nicht exklusiv | `input_set_exclusive(0)` `0x532d80` | |
| `nomovies` | keine Intro-Filme | `g_no_movies` `0x5b1b28` = 1 | Root `0x402839` |
| `debuglog` | Log der Engine an | `g_log_enabled` `0x5bc1bc` | erst ab hier, Zeilen davor gehen verloren |
| `cbugeye` | nach `game_init` `0x52b970(4, 1)` | | Bedeutung offen |

`docs/start.md` nennt zusätzlich `ConfigTest` (aus `stta-community-patch/docs/testaufbau.md`); in `game_winmain` des Nvidia-Stands gibt es keinen solchen Vergleich (Nachbau `src/re/game/winmain.cpp`), er sitzt also woanders oder gehört zu einem anderen Stand (offen).

Neubau: eigene Schalter mit `--` (Gerüst: `--frames N`), die Originalschalter ohne `--` zusätzlich annehmen, aber als ganze Wörter vergleichen (der `sound`-Fehler wird nicht nachgebildet, ABWEICHUNG).

### 2.4 Registry des Originals (belegt) und Ersatz

| Schlüssel (`HKLM`) | Wert | Typ | Wer | Beleg |
|---|---|---|---|---|
| `software\BTS\Stuff` | `Options` | REG_BINARY, 0x3c Byte | lesen beim Start, schreiben im Optionsmenü | `registry_read_struct` `0x5317f0`, `options_registry_save_402f70` -> `registry_set_binary_bts_531740` |
| `software\BTS\InstallOptions` | `CDSound`, `CDMusic`, `CDVideo`, `CDTexture` | DWORD, != 0 = Daten von CD | Start | `install_option_read` `0x401030` |
| `Software\BTS\Locale` | `CurrentLocale` | Text | Sprache (Locale-Nachbar) | `0x4019a0` |
| `Software\BTS\SPPD\v1.00.000\Display\...` | Anzeige | | Renderer-Nachbar | `docs/start.md` |

Der Schlüssel wird beim Lesen per `RegCreateKeyExA` angelegt (Zugriff `0x2001f`). Linux und macOS haben keine Registry. Vorschlag: eine Datei `restta.ini` im Spielordner (oder im Benutzerordner, falls der Spielordner schreibgeschützt ist), verwaltet vom Konfigurations-Nachbarn; unter Windows liest der Neubau beim ersten Start die vorhandenen Registry-Werte als Vorgabe (nur lesen). Die CD-Optionen entfallen: Der Neubau liest alles aus dem Spielordner (wie der Nachbau seit #3247 ohne CD).

### 2.5 Optionen, 0x3c Byte (belegt, Standardwerte aus `options_defaults` `0x402f10`)

| Offset | Typ | Standard | Bedeutung | Beleg |
|---|---|---|---|---|
| `+0x00` | GUID (16 Byte) | `eaa64f58-035e-4efa-824b-908da8b8d911` | Kennung; passt sie nicht (`uuid_equal` `0x403a00` gegen `0x55c2f8`), gelten die Standardwerte und werden gespeichert | `options_read` `0x402f90` |
| `+0x10` | int32 | 2 | offen | |
| `+0x14` | int32 | 1 | offen | |
| `+0x18` | int32 | 2 | Detailstufe der Partikel: 0, 1, 2 ergeben Faktor 0.3, 0.6, 1.0 | `emitter_mgr_on_message_4fc750` |
| `+0x1c` | int32 | 2 | != 0 setzt Global `0x56078c` auf 1 | `options_apply_56078c_403040` |
| `+0x20` | int32 | 1 | Tonqualität (0: 22000 Hz, weitere Stufen in `sound_init_4f3ab0`) | `sound_init_4f3ab0` |
| `+0x24` | int32 | 1 | 0 = nur Software-Ton | `options_apply` `0x402fe0` |
| `+0x28` | float | 1.0 | wird als Wort nach `0x5b92ac` kopiert (Ton) | `sound_init_4f3ab0` |
| `+0x2c` | float | 1.0 | Lautstärke 1 (*vermutet* Effekte) | `sound_set_volume_plain` `0x4f5620` |
| `+0x30` | float | 0.3 | Lautstärke 2 (*vermutet* Musik) | `sound_set_volume_channels` `0x4f56a0` |
| `+0x34` | float | 0.8 | Lautstärke 3 (*vermutet* Sprache) | `sound_set_volume_flag4` `0x4f5770` |
| `+0x38` | int32 | nicht gesetzt | offen | `options_defaults` lässt das Feld stehen |

Achtung: `options_apply_reinit_5286b0` kopiert die Optionen aus `p + 0x2c` eines Dialogobjekts; dessen Felder `p + 0x20`, `+0x24`, `+0x28` sind Schalter des Dialogs, keine Optionsfelder.

Für dieses Subsystem zählt nur die Reihenfolge: Optionen lesen und auf den Ton anwenden passiert vor den Startschaltern, die Startschalter überschreiben (`soundsoftwareonly`).

## 3. Verhalten des Originals

### 3.1 Startablauf (belegt, `game_winmain` `0x401b10`)

1. `log_create` `0x532000`, Build-Zeile, `"WinMain: Starting..."`, Kommandozeile, `"STMAIN: Initialising engine..."`, `"STMAIN: Retrieving game options..."` (alles verloren, weil das Log noch aus ist).
2. Optionen lesen und anwenden (`options_read` `0x402f90`, `options_apply` `0x402fe0`).
3. Startschalter (2.3).
4. CD-Prüfung `cd_check` `0x4012b0`; ohne CD im Original Meldung und Ende (`cd_missing_message` `0x4013c0`). Danach Install-Optionen `CDSound`, `CDMusic`, `CDVideo`.
5. `engine_init(hInstance)` `0x533910` (3.1.1). Rückgabe != 1: Ende mit 0.
6. Pfade `EXPORT/Pows/tset.dat`, `qtset.dat`, `materials.dat` setzen.
7. `game_init` `0x401e70` (3.1.2). Rückgabe != 1: Ende mit 0.
8. Schalter `cbugeye`.
9. Hauptschleife (3.3).
10. `"WinMain: Finishing..."`, `game_shutdown` `0x402100`, `engine_shutdown` `0x533aa0`, Rückgabe `msg.wParam`.

#### 3.1.1 `engine_init` `0x533910` (belegt)

`CoInitialize`; Zufall mit `srand(time())`; `g_quit_requested` = 0; `app_set_active(1)` `0x533b00`; Speicher (`sge_memory_init_531b90(0)`: Hauptblock "SGE_SysGlobalBlock", Teilheaps, Listen für Nachrichten `0x869f20`, Frame-Zeitgeber `0x869f2c`, ms-Zeitgeber `0x869f48`, Ansichten `0x869f50`, Klassentabelle `0x869f3c` mit 2000 Byte = 500 Zeiger); Pools `heap_pools_init` `0x532870`; Instanz und Fenster merken; Arbeitsverzeichnis = aktuelles Verzeichnis (`set_working_directory`); `profile_init` `0x534800` (misst den TSC, siehe 3.6.7); Systeme "System" mit den Phasen `FSyncs`, `Anim`, `PDisplays`, `DORender` und "DObject system" für den Profiler; Eingabe `0x533590`; Zeitwerte (3.6.1); `frame_stats_warmup` `0x533f50`.

#### 3.1.2 `game_init` `0x401e70` (belegt)

Sprache (`0x401700`, `0x401a70`), Hauptfenster `create_main_window` `0x401fe0` (640x480, `WS_POPUP`), Ton-Init und sofort wieder `sound_close` (Probe, *vermutet*), Marke `ROOT: Sound Init`, Treiber `driver_open` `0x4013e0` und Anzeige `display_create_5351e0`, `CDTexture`, Front End auf 640x480 über die Renderertabelle (`+0x1c`, Flags `0x83`; Fehlschlag: `"Unable to reinitialise the driver!"`), Fenster zentrieren, Marken `START`, `PRECACHE` (`precache_non_terrain` `0x402480` misst nur noch eine leere Zeitspanne), `ShowWindow`, Wurzel-Task anlegen (`table_entry_1_register_402580`: Klasse 1 mit Handler `0x4025f0`, Datengröße 4, Instanz nach `0x5b1b24`), Marke `CREATEGAME`. Scheitert die Wurzel, kommt "Reinstall Required" (`reinstall_message` `0x401e30`).

#### 3.1.3 Anlegen des Wurzel-Tasks (Nachricht 1 an `0x4025f0`, belegt)

Reihenfolge mit den Logmarken (`profile_checkpoint` `0x534c10`, Ausgabe als `[BTPROFILE]`):

1. `0x5b1b24` = Wurzel; Zustandsblock der Wurzel `0x5b18f0` (0x8d Wörter) nullen; `0x5d2230` = 1 (ohne das zeigt die Blende "Version expired..." an, `0x403e94`).
2. Startzeit als `ctime`-Text nach `0x5b1920`.
3. Alle Task-Klassen eintragen: `tables_register_all_403110` (über 60 Klassen, darunter 2, 4, `0x22`, `0x3a`, `0x3b`, `0xfb`).
4. Vollbild-Ansicht der Wurzel (Größe aus der Anzeige `+0x10`/`+0x14`, je halbiert und gespiegelt), Hintergrund `0xff000000`, zwei Zeicheneinträge; Frame-Zeitgeber der Wurzel (Periode 1, wiederholend).
5. `ROOT: START`; Schriften laden; `ROOT: Load Fonts`.
6. Ton-Init, Gitterobjekt `0x481610`, Knotenpool (500), `global_5b7b3c_reload_4aed70`; `ROOT: Platman Init`.
7. Task `0x3a` (Blende); `ROOT: Transition controller`.
8. Task 2 (Eingabe); `ROOT: Input task`. (Beide Instanzen landen nacheinander in `0x5b1900`, die erste wird überschrieben.)
9. Ohne `nomovies`: Log `"[ROOT]: Play movies!"` und Task `0x22` mit `a = 4`; mit `nomovies`: Task `0x22` mit `a = 0`. `ROOT: First task created`.
10. Ton ans Fenster binden, `frame_stats_warmup`, `ROOT: Done`.

### 3.2 Logmarken beim Start (belegt, für den Vergleich)

Reihenfolge der `profile_checkpoint`-Texte: `ROOT: Sound Init`, `START`, `PRECACHE`, `ROOT: START`, `ROOT: Load Fonts`, `ROOT: Platman Init`, `ROOT: Transition controller`, `ROOT: Input task`, `ROOT: First task created`, `ROOT: Done`, `CREATEGAME`. Die Wurzel wird innerhalb von `game_init` angelegt, darum stehen die `ROOT:`-Marken vor `CREATEGAME`.

Ausgabe: `profile_checkpoint` schreibt über `bt_log` (`src/re/game/profile.cpp`, Format `[BTPROFILE]: [<text>]-> ET=[<gesamt s>], DT=[<seit letzter Marke s>], %<anteil>`), erscheint also nur mit `debuglog`, dann aber in `btlog.log`. "Im Spiel aus" in `docs/frame.md` meint den Lauf ohne `debuglog`. Weitere Vergleichszeilen aus `bt_log` mit `debuglog`: `STMAIN: Initialising game...`, `STMAIN: Game initialisation successfull.`, `[ROOT]: Play movies!`, `>> Begin non-terrain precaching...`, beide "Changing to ... resolution"-Zeilen, `>Informing all tasks of a VRAM flush...`, `>Purged.`, `Alt-F4 has been pressed!...Exiting...`, `WinMain: Finishing...`, `STMAIN: Deinitialising game...`, `STMAIN: Game Deinitialisation successfull.`.

### 3.3 Hauptschleife (belegt, `game_winmain` `0x401b10`)

```
solange nicht app_quit_requested():
    wenn PeekMessageA(PM_REMOVE) nichts liefert: game_frame(); weiter
    bei WM_QUIT: Schleife verlassen
    TranslateMessage, DispatchMessageA
```

- Es gibt **keine Begrenzung der Bildrate** in der Schleife, kein `Sleep`. Die Taktung kommt nur vom Zeigen des Bildes im Renderer: Vollbild `Flip` mit `DDFLIP_WAIT` (wartet auf den Bildwechsel, *vermutet* also Bildwiederholrate), im Fenster `Blt` mit `DDBLT_WAIT` und Warten auf `GetBltStatus` (`present_10004110`, `src/d3d/game/d3d_04.cpp`). Im Fenster läuft das Spiel also so schnell wie möglich.
- Die Werte `0x3d088889` (1/30) in `engine_init` sind nur Startwerte der Frame-Zeit-Historie, keine Taktung. Der Kommentar "Das Spiel tickt mit 30 Hz" in `engine/main.cpp` ist damit nicht belegt (siehe offene Fragen).
- Fenster (`main_wndproc` `0x4021b0`): `WM_DESTROY` -> `PostQuitMessage(0)`; `WM_ACTIVATE` -> `app_set_active(aktiv)` und Cursor aus; `WM_CLOSE` geht an `DefWindowProcA` (zerstört das Fenster). Inaktiv liest die Eingabe nichts (`input_read_devices` `0x532e30`), Frames laufen weiter.
- Beenden geht auf zwei Wegen: Wurzel-Task zerstört -> `quit_request` `0x533f60` (einziger Aufrufer ist `0x4025f0`), oder Fenster zu -> `WM_QUIT`. Danach zerstört `game_shutdown` die Wurzel über `global_5b1b24_release` `0x402d10` (Art 2), falls sie noch lebt.

### 3.4 Aufbau eines Frames (belegt, `game_frame` `0x402240`)

"Flush" ist `message_queue_flush` `0x537f60`, "Ende?" prüft `g_quit_requested` und kehrt sofort zurück.

| Nr | Schritt | Adresse | Profiler | danach |
|---|---|---|---|---|
| 1 | Frame-Statistik (Uhr, 3.6.1) | `frame_stats_update` `0x533d10` | Frame-Messer | Ende? |
| 2 | Millisekunden-Summe | `time_update` `0x537790` | | |
| 3 | Millisekunden-Zeitgeber | `timers_ms_update` `0x5377d0` | | Flush, Ende? (doppelt geprüft) |
| 4 | Eingabe lesen | `input_poll` `0x533660` | | Flush, Ende? |
| 5 | Frame-Zeitgeber | `timers_update` `0x5376d0` | Slot 1 | Flush, Ende? |
| 6 | nur wenn `0x5b18a8` = 0: Objektphasen a, b, c, d, (leer), e | `0x536ad0`, `0x537040`, `0x536d20`, `0x536a50`, `0x53f5c0`, `0x536b70` | Slot 1 | je Phase Flush, Ende? |
| 7 | nur wenn `0x5b18a8` = 0: Zeitfaktor aus der Frame-Dauer | `set_time_scale(frame_time_ms())` `0x536630` | Slot 1 | |
| 8 | FPU auf einfache Genauigkeit | `fpu_set_render_mode` `0x533f80` | | |
| 9 | Ansichten zeichnen | `views_render` `0x5361e0` | Slot 2 | FPU zurück |
| 10 | | | | Flush, Ende abfragen (Ergebnis verworfen) |

Folgen (belegt aus der Reihenfolge): Der Zeitfaktor, den die Objektphasen in Frame N sehen, stammt aus der Frame-Dauer, die Frame N-1 gemessen hat (er wird erst nach den Phasen gesetzt). Ist die Welt angehalten (`0x5b18a8` != 0), bleibt der Zeitfaktor stehen; Zeitgeber, Eingabe, Nachrichten und Zeichnen laufen weiter.

#### 3.4.1 Kleiner Frame beim Laden (belegt, `frame_step_402410`)

`frame_stats_update`, FPU-Modus, `views_render`, FPU zurück, Flush, Rückgabe `app_quit_requested()`. Keine Eingabe, keine Zeitgeber, keine Objektphasen. Einziger Aufrufer ist der Handler des Einsatz-Tasks `fn_4edb00` (11 Aufrufe), *vermutet* zwischen den Ladeschritten, damit der Übergangsbildschirm weiter gezeichnet wird.

#### 3.4.2 Uhr nach langen Arbeiten zurücksetzen (belegt, `frame_stats_warmup` `0x533f50`)

100-mal `frame_stats_update` hintereinander. Aufrufer: über 45 Stellen, darunter `engine_init`, Wurzel (Nachricht 1), `change_resolution_640x480_402e80`, die Handler fast aller Front-End-Bildschirme und Missionsklassen. Wirkung (belegt aus 3.6.1): Die Historie der letzten drei Frame-Dauern enthält danach nur winzige Werte (unter 1 ms, also auf 0.001 s geklemmt), der nächste echte Frame sieht keinen großen Zeitsprung. Zweck *vermutet*: kein Sprung der Welt nach Laden oder Moduswechsel.

### 3.5 Task-Baum und Nachrichten (belegt)

#### 3.5.1 Klassen

`table_entry_set_537960` trägt eine Klasse in die Tabelle `0x869f3c` ein (Index = Klassennummer, höchstens 500). Eintrag: Nummer, Handler, Flags (`4` oder `8`), Datengröße, optional gemeinsame Daten. Registriert werden alle Klassen in `tables_register_all_403110` beim Anlegen der Wurzel.

Für dieses Subsystem wichtige Klassen:

| Klasse | Handler | Daten | Rolle | Beleg |
|---|---|---|---|---|
| 1 | `0x4025f0` | 4 | Wurzel, Ablaufsteuerung | `table_entry_1_register_402580` |
| 2 | `0x479580` | `0x28c` | Eingabe-Task (Nachbar) | Logtext `ROOT: Input task` |
| 4 | `0x4edb00` | `0x814` | Einsatz (*vermutet*; eingetragen zusammen mit den Missionsklassen `c1m1a` ... in `tables_register_all_4ed8e0`, Logtexte "ObjectCull", "ObjectRadius") | `0x4ed8e0` |
| `0x22` | `0x52abf0` | `0x1818` | Front End "Federal Network" (Nachbar UI) | `docs/eingabe.md`, `0x52ab50` |
| `0x3a` | `0x403b00` | `0x34` | Blende ("Transition controller") | Logtext `0x560850`, `fadeblank.ppm` |
| `0x3b` | `0x52c400` | `0x234` | Übergangsbildschirm (`Interface.b2d`, Text "Returning To HQ....") | `register_entry_3b_52c3a0` |
| `0xfb` | `0x531420` | `0x1c` | Demo (`Demo/Demo.b2d`) | `table_entry_register_fb_5313c0` |

#### 3.5.2 Instanzen

`table_instance_new_5379f0(klasse, elter, daten, a, b)` legt eine Instanz (0x50 Byte) an:

| Offset | Inhalt |
|---|---|
| `+0x00` | Listenknoten (Geschwister) |
| `+0x08` | Handler `(self, daten, art, a, b)` |
| `+0x0c` | Klassennummer |
| `+0x10` | Flags aus der Klasse |
| `+0x14` | Elter (oder 0) |
| `+0x18` | Liste der Kinder |
| `+0x20`, `+0x24` | Prüfwerte `0xababcdcd`, `0xefefdead` |
| `+0x28` | gesperrt (nimmt dann nur Art 2 und Arten ab `0x13` an) |
| `+0x2c` | referenzgezählter Datenblock `{zähler, größe, puffer}` mit dem Zustand der Instanz |

Ablauf: Instanz an die Kinderliste des Elters hängen (ohne Elter an `0x869f24`), dann sofort Nachricht 1 mit `(daten, a, b)` zustellen.

#### 3.5.3 Zustellung

- `message_deliver` `0x537db0`: ruft den Handler sofort, außer der Empfänger ist gesperrt und die Art ist kleiner als `0x13` und nicht 2. Datenblöcke mit Zähler 0 werden danach freigegeben.
- `input_dispatch` `0x5381c0`: sofort, ohne Daten (rund 650 Aufrufer).
- `message_queue_add_norc_5381f0`: hinten in die Warteschlange (Eintrag 7 Wörter: Listenzeiger, Ziel, Daten, Art, a, b); zugestellt beim nächsten Flush.
- `message_deliver_recursive_nodata_538250`: an eine Instanz und ihren ganzen Teilbaum (genutzt für `0xe13`).
- `receivers_block_538320` / `receivers_unblock_538370`: Sperre für einen Teilbaum setzen bzw. lösen.
- `message_queue_clear_538080`: Warteschlange verwerfen (beim Zerstören der Wurzel).

#### 3.5.4 Lebenszyklus und Arten

Standardverhalten `message_on_2_release_notify_538140` (jeder Handler ruft es am Ende): Bei Art 2 geht Art 2 zuerst an alle Kinder, dann wird die Instanz freigegeben und der Elter bekommt **Art 5 mit `a = Kind` und `b = a der Art-2-Nachricht`**. Ein Task beendet sich, indem er sich selbst Art 2 in die Warteschlange legt (`message_queue_add_norc_5381f0(self, 2, ergebnis, 0)`); das Ergebnis kommt so beim Elter an.

| Art | Bedeutung | Beleg |
|---|---|---|
| 1 | angelegt, `(daten, a, b)` aus `table_instance_new` | `0x5379f0` |
| 2 | zerstören | `0x538140` |
| 5 | an den Elter: Kind `a` ist beendet, Ergebnis `b` | `0x538140` |
| 6 | Millisekunden-Zeitgeber fällig, `(zeitgeber, gesamtzeit)` | `timers_ms_update` `0x5377d0` |
| 8 | Frame-Zeitgeber fällig, `(zeitgeber, time_now())`; `time_now` ist der Frame-Zähler seit Beginn der laufenden FPS-Periode und fällt etwa jede Sekunde auf 0 zurück (3.6.1) | `timers_update` `0x5376d0`, `time_now` `0x533ef0` |
| `0x11` | Wurzel: "Alt-F4 has been pressed!...Exiting..." -> Art 2 an sich selbst | `0x402b1d`, Absender offen |
| `0xe13` | Grafik neu laden ("Informing all tasks of a VRAM flush"), an den ganzen Baum | `0x402a07`, `0x402e80` |
| `0x1013` ... `0x1018` | Blende (3.8) | `0x403b00` |
| `0x1113` ... `0x111a` | Übergang (3.9) | `0x4025f0`, `0x52c400` |

#### 3.5.5 Zeitgeber (belegt, `docs/frame.md`)

- Frame-Zeitgeber (`timer_add_537610(ziel, periode, daten, flags)`, Liste `0x869f2c`): zählen **Frames**, nicht Zeit. Zähler > 1: herunterzählen; sonst Zähler = Periode, Art 8 an das Ziel. Flag Bit 0 = wiederholen (sonst danach löschen), Bit 3 = pausiert. Periode 1 und Bit 0 heißt "jeden Frame" (Wurzel, Blende, Übergang).
- Millisekunden-Zeitgeber (`timer_ms_add_5374d0`, Liste `0x869f48`): Restzeit in ms gegen die vergangene Zeit seit dem letzten Durchlauf (nur das niedrige Wort der 64-Bit-Summe). Fällig: Art 6; Bit 0 wiederholen, Bit 1 den Überhang in die nächste Periode mitnehmen (`rest + periode - vergangen`, mindestens 0), sonst Restzeit = Periode; Bit 3 oder gesperrter Empfänger: nichts.

### 3.6 Zeit (belegt)

#### 3.6.1 Frame-Statistik `frame_stats_update` `0x533d10`

```
frames += 1; frames_last = frames                      (0x5bca58, 0x5bc82c)
start_ms = timeGetTime()                               (0x5bc310)
jetzt = (float)(start_ms * 0.001)                      Sekunden seit Systemstart, float
dauer = jetzt - vorher                                 (0x5bca48)
wenn dauer < 0.001 oder dauer > 1.0: dauer = 0.001
vorher = jetzt                                         (0x5bca54)
historie[pos] = dauer; pos = (pos + 1) % 3             (0x5bc304[3], 0x5bc820)
mittel = summe(historie) / 3                           (0x5bca4c)
periode = jetzt - periodenstart                        (0x5bc828, Start 0x5bca50)
wenn periode > 1.0:
    fps = frames / periode                             (0x5bc830)
    wenn zuvor mehr als 2 Perioden: fps_min = min(fps_min, fps)   (0x5bc824, Start FLT_MAX)
    fps_max = max(fps_max, fps)                        (0x5bc300)
    periodenstart = jetzt; perioden += 1; frames = 0
```

Startwerte (`engine_init`): Historie und Mittel 1/30, `dauer` 0, `fps_min` FLT_MAX, `fps_max` 0, danach 100-mal warmlaufen.

Getter: `frame_seconds_get` `0x533f00` (letzte Dauer), `frame_seconds_avg` `0x533f10` (Mittel über drei), `frame_rate_avg` `0x533f20` (1 / Mittel), `frame_time_ms` `0x533f30` (`(int)(dauer * 1000)`, abgeschnitten), `frame_start_seconds` `0x533ec0` (Zeitstempel der Eingabe), `fps_get` `0x533ea0`, `time_now` `0x533ef0` (liefert `frames_last`, also die Frames seit Beginn der laufenden FPS-Periode; kein fortlaufender Zähler und keine Zeit, fällt nach jeder Periode von gut 1 s auf 0 zurück). Über 250 Funktionen lesen `frame_seconds_get` oder `frame_seconds_avg` (Spalte "ruft" in `progress/nvidia-StarshipTroopers-functions.csv`).

Rechengenauigkeit: Alles float, weil D3D7 die FPU auf 24 Bit Mantisse stellt (`docs/frame.md`, Trace 28.11.2026). Da `jetzt` die Zeit seit Systemstart als float ist, wird die Auflösung mit der Laufzeit des Rechners grober: bei rund 30000 s (gut 8 Stunden) ist ein float-Schritt etwa 2 ms; kürzere Frames ergeben 0 und werden auf 0.001 geklemmt.

#### 3.6.2 Zeitfaktor der Welt `set_time_scale` `0x536630`

`g_time_scale` (`0x869d50`) = `frame_time_ms * 0.03333`, höchstens 10.0; bei `frame_time_ms` = 0 unverändert. Startwert 1.0 (`heap_pools_init`). Die Objektphasen rechnen mit `dt = g_time_scale * objekt+0x64` (`docs/objekte.md`). Einheit damit: ein Schritt von 30 ms entspricht Faktor 1.0. Bei genau 30 Bildern pro Sekunde (33,3 ms) ist der Faktor im Mittel 1.11; die Summe über eine Sekunde ist bei jeder Bildrate etwa 33,3 (bis auf das Abschneiden auf ganze ms und die Klemmen).

#### 3.6.3 Millisekunden-Summe `time_update` `0x537790`

`vorher` = `jetzt`; `jetzt` = `timeGetTime()`; Differenz auf eine 64-Bit-Summe (`0x869f4c` niedrig, `0x869f40` hoch). Zurücksetzen: `time_reset_537460`. Genutzt von den ms-Zeitgebern.

#### 3.6.4 Teilschritte `time_step` (belegt, `time_step_5b463c_49bdf0`, `time_step_5cee0c_49ea90`)

Zerlegt eine Restzeit `t` in Teilschritte: liegt `t` zwischen unterer und oberer Grenze, ist der Schritt `t / 2`; ab der oberen Grenze fest; unter der unteren Grenze der Rest `t` (ab 0.0001 s, sonst Ende). Danach `t -= schritt`, Rückgabe 0 am Ende.

| Funktion | untere Grenze | obere Grenze | fester Schritt | Nutzer |
|---|---|---|---|---|
| `0x49bdf0` | 1/30 (`0x55c6f8`) | 0.0433 (`0x55c7b4`) | 1/30 (Kehrwert 30) | Klasse `0x88` (`0x49b920`) |
| `0x49ea90` | 1/15 (`0x55c7bc`) | 0.0767 (`0x55c7b8`) | 1/15 (Kehrwert 15) | Klasse `0x87` (`0x49d710`) |

Startwert der Restzeit ist das Frame-Mittel (`frame_seconds_snapshot_49bdd0`, `store_frame_time_49ea60`, dort mit einem Schalter `0x5b7488` fest 1/15). Was die Klassen `0x87`/`0x88` sind, klärt ihr Nachbar. `frame_seconds_capped` `0x47bd30` begrenzt das Mittel für einen anderen Nutzer auf 0.07 s.

#### 3.6.5 Was an der Bildrate hängt (belegt aus dem Code)

- Frame-Zeitgeber zählen Frames (Tooltips, Wurzel, Blende, Übergang, Partikel-Verwalter mit Periode 1). Alles mit Periode > 1 läuft bei höherer Bildrate schneller ab.
- Sprite-Animation ohne Flag Bit 22 schaltet je Frame weiter (`sprite_anim_step` `0x536900`).
- Objektphasen sind über den Zeitfaktor an die Zeit gebunden, aber mit einem Frame Verzug (3.4) und den Klemmen aus 3.6.1.
- Blende und Übergangsbildschirm rechnen mit `frame_seconds_get`, also in echter Zeit.

Der Hinweis aus PCGamingWiki ("bei hoher Bildrate zu schnell", `docs/start.md`) passt zu den ersten beiden Punkten, ist aber nicht gemessen.

#### 3.6.6 Profiler (belegt, `docs/frame.md`)

`[BTPROFILE]`-Marken mit Gesamtzeit und Zeit seit der letzten Marke (`profile_checkpoint` `0x534c10`), Zeitmesser je System und Slot über `rdtsc` (`profile_begin` `0x534a80`, `profile_end` `0x534ab0`). Der "Mittelwert" ist immer die letzte Messung (Fehler in `profile_average` `0x534a20`).

#### 3.6.7 TSC-Messung (belegt, `docs/start.md`)

`profile_init` `0x534800` misst die CPU-Frequenz (`0x534830`: QPC, `rdtsc`, `Sleep(10)`); die Division bei `0x5348a3` läuft auf schnellen CPUs über. Der Wert dient nur dem Profiler.

### 3.7 Ablaufsteuerung der Wurzel (belegt, `0x4025f0`)

Parameter: Art 5 kommt mit `a = Kind` (Klasse in `Kind+0x0c`) und `b = Ergebnis`. Beim Front End ist `b` ein Wert, beim Einsatz ein Zeiger auf einen Wert (`[ebp]`). `0x5b191c` hält den laufenden Übergangsbildschirm.

| Ereignis | Bedingung | Aktion |
|---|---|---|
| Art 1 | | Start wie 3.1.3, erstes Kind `0x22` (mit `a = 4`, wenn Filme laufen sollen) |
| Art 5, Kind `0x22` (Front End) | `b = 0` | Art 2 an sich selbst (Programmende) |
| | `b = 1` | `change_resolution_640x480_402e80`: Anzeige auf Benutzerauflösung (Renderertabelle `+0x1c` mit Größe 0, Flags `0x40`, Log "Changing to user defined resolution of 640x480 for the game." mit festen Zahlen), zentrieren, `0xe13` an den Baum, warmlaufen, Übergang `0x3b(a = 0x22, b = 0)` |
| | sonst | nichts |
| Art 5, Kind 4 (Einsatz) | immer zuerst | Anzeige auf 640x480 (Flags `0x83`), zentrieren, `0xe13` an den Baum ("VRAM flush", "Purged") |
| | `*b = 4` | wie Front End mit `b = 1`: Benutzerauflösung und Übergang `0x3b(0x22, 0)` |
| | `*b = 3` | Übergang `0x3b(a = 4, b = b)`, `0x111a(1)` an ihn, Blende auf 1.0 in 4.0 s mit Rückmeldung an den Übergang |
| | `*b = 2` | ebenso mit `0x111a(2)` |
| | sonst | Übergang `0x3b(4, b)`, `0x1117(1)`, `0x1118(1)`, `0x1115("Returning To HQ....")`, Blende auf 1.0 in 0.4 s mit Rückmeldung |
| Art 5, Kind `0xfb` (Demo) | | neues Front End `0x22(0, 0)` |
| Art 8 (eigener Frame-Zeitgeber) | jeden Frame | aktuelle Zeit als `ctime`-Text nach `0x5b1a21` |
| Art `0x11` | | Log "Alt-F4 ...", Art 2 an sich selbst |
| Art `0xe13` | | Schriften neu laden |
| `0x1113` (Übergang ist eingeblendet), `a = 0x22` | | Einsatz-Task 4 anlegen, dann `0x1114` an den Übergang |
| `0x1113`, `a = 4` | `*b` = 0, 2, 3 | Front End `0x22(0, 0)`, dann `0x1114` an den Übergang |
| | `*b = 1` | `0x5bb1a4 = 1`: Front End `0x22(3, 0)`; sonst Index aus `index_by_name_59647c_4f0380(objekt+0xd8)` des Objekts aus `0x4af440(0x5bb1a8)`: Index `0x18` -> `0x22(0, 0)`, sonst `0x22(1, b)`; dann `0x1114` an den Übergang |
| | sonst | nur `0x1114` an den Übergang |
| `0x1114` (Übergang ist fertig), `a` = 4 oder `0xfb` | | `0x5b191c = 0`, Blende auf 1.0 in 0.4 s |
| `0x1114`, `a = 0x22` | | `0x5b191c = 0`, Welt fortsetzen (`unk_5b18a8_set(0)`), Sperre des Teilbaums `0x5b7e88` lösen, Blende auf 1.0 in 0.4 s, Tonstrom starten (`sound_stream_close_then_play_field_70_4f2300`) |
| Art 2 | | Ton schließen, Spielerdaten und Listen frei, vier Schriften frei, Zeitgeber und Ansicht weg, `quit_request`, Warteschlange leeren, `0x5b1b24 = 0` (kein Art 5, die Wurzel hat keinen Elter) |

Damit ergibt sich dieser Ablauf (Zustände als Klassen der Kinder der Wurzel; die Namen "Einsatz", "Demo" und die Bedeutung der Ergebniswerte sind *vermutet*):

```
Start -> FrontEnd(0x22, Filme ja/nein)
FrontEnd --Ergebnis 0--> Ende
FrontEnd --Ergebnis 1--> Übergang(von 0x22) --eingeblendet--> Einsatz(4) anlegen --> Übergang ausblenden --> Welt läuft
Einsatz --Ergebnis 4--> Übergang(von 0x22) --> neuer Einsatz
Einsatz --Ergebnis 0..3--> 640x480 --> Übergang(von 4, Text bzw. 0x111a) --eingeblendet--> FrontEnd(Modus aus Ergebnis) --> Übergang ausblenden
Demo(0xfb) --Ende--> FrontEnd
Alt-F4 (Art 0x11) oder Fenster zu --> Ende
```

Wer den Demo-Task `0xfb` anlegt und wer `0x1114` mit `a = 0xfb` schickt, ist offen; die Daten dafür fehlen in der Installation (2.1).

### 3.8 Blende, Task `0x3a` (belegt, `fadeblank_message_403b00`, Zeichnen `debug_overlay_draw_403e30`)

Zustand (im Datenblock): `+0x04` Ansicht, `+0x08` Zeicheneintrag, `+0x0c` Frame-Zeitgeber, `+0x10` Textur, `+0x14` Modus, `+0x18` Ziel der Rückmeldung, `+0x1c`, `+0x20` freie Werte des Auftraggebers, `+0x24` Ton folgt der Blende, `+0x28` aktueller Wert, `+0x2c` Zielwert, `+0x30` Dauer in Sekunden.

- Art 1: `0x5b1bb0` = Instanz (für alle erreichbar über `0x1013` bzw. `global_5b1bb0_get`), Vollbild-Ansicht auf Ebene 10.0, Zeitgeber jeden Frame, Blende aus, Ton folgt (`0x1017(1)`), `0xe13` an sich selbst.
- `0x1014(a = {modus, ziel, x, y}, b = {_, zielwert, dauer})`: übernimmt die vier Wörter; bei Modus 1 auch Zielwert und Dauer. Helfer: `input_dispatch_1014_p4_404210(ziel, x, y, zielwert, dauer)` startet (Modus 1), `input_dispatch_1014_zero_4041f0` stoppt (Modus 0).
- Art 8 (jeden Frame) bei Modus 1: Schritt = `frame_seconds_get / dauer`. Ist der Wert gleich dem Ziel: stoppen und, wenn ein Ziel angegeben war, `0x1016` mit einer Kopie von `{modus, ziel, x, y}` an das Ziel. Sonst Wert in Richtung Ziel um den Schritt bewegen und am Ziel festhalten. Danach Effekt-Gesamtlautstärke = Wert, wenn `+0x24` = 1, sonst 1.0.
- Zeichnen bei Modus 1 oder 2: `fadeblank.ppm` vollflächig mit Farbe `((1.0 - wert) * 255) << 24 | 0xffffff`. Wert 1.0 heißt also durchsichtig (Bild voll sichtbar), 0.0 schwarz.
- `0x1015`: liefert den Modus; `0x1017(a)`: setzt `+0x24`; `0x1018`: liefert `+0x24`; `0xe13`: Textur über die Renderertabelle `+0x7c` neu laden.
- Derselbe Zeichenrückruf zeichnet Testanzeigen: ohne `0x5d2230` den Text "Version expired...", mit `0x5b1bb8` = 1 Ton-Debug, mit `0x5b1bb4` = 1 FPS, Treiberzeilen, `SOUND_MEM`, `SCHED`.

### 3.9 Übergangsbildschirm, Task `0x3b` (belegt, `entry_3b_message_52c400`)

Nur das Protokoll gehört hierher; Aufbau und Aussehen (`Interface.b2d`) gehören dem UI-Nachbarn.

- Art 1 `(daten, a = herkunft, b = ergebnis)`: Herkunft nach `+0x18`, Ergebnis nach `+0x1c`, Zeitgeber jeden Frame, Laufzeit `+0x14` = 0, alle Tonströme schließen, Text leeren (`0x1115`), Blende auf 1.0 in 0.4 s mit Rückmeldung an sich selbst und `x = 0`.
- Art 8: Laufzeit += `frame_seconds_get`.
- `0x1016` (Blende fertig): bei `x = 1` -> `0x1114(herkunft, ergebnis)` an den Elter und Art 2 an sich selbst; sonst `0x1113(herkunft, ergebnis)` an den Elter.
- `0x1114` (vom Elter, neuer Zustand steht): Blende auf 0.0 in 0.4 s mit Rückmeldung, `x = 1`.
- `0x1115`/`0x1116`: Textzeile 1 bzw. 2 (je 256 Zeichen) setzen; `0x1117`/`0x1118`: Schalter `+0x228`/`+0x22c` tauschen (alter Wert zurück); `0x1119`: `+0x22c` lesen; `0x111a`: `+0x224` setzen.

Zusammen mit 3.7 (belegt): Übergang blendet ein (0.4 s), meldet `0x1113`, die Wurzel legt den neuen Zustand an (der Einsatz lädt dabei synchron und zeichnet mit dem kleinen Frame), meldet `0x1114`, der Übergang blendet aus (0.4 s), meldet `0x1114` und beendet sich, die Wurzel blendet die neue Szene ein (0.4 s).

### 3.10 Pause der Welt (belegt, `unk_5b18a8_set` `0x402470`)

`0x5b18a8` != 0 überspringt die Objektphasen und das Setzen des Zeitfaktors (3.4). Setzer: Wurzel (setzt 0 bei `0x1114` von `0x22`), Einsatz `0x4edb00`, Task `0x34` (`entry_34_message_52b9f0`), `enter_screen_52c360`, Task `0x21` (`entry_21_message_52d700`), `fn_530d80`, `obj24_unblock_and_queue_531390`. Wann welcher 1 setzt, ist offen (*vermutet*: Pausenmenü und Laden).

### 3.11 Herunterfahren (belegt)

`game_shutdown` `0x402100`: Log, Wurzel zerstören (falls noch da), Fenster verstecken, Anzeige freigeben, Treiber entladen, Fenster zerstören, Locale frei, die drei `EXPORT/Pows`-Pfade auf 0, Log "Game Deinitialisation successfull.". `engine_shutdown` `0x533aa0`: Eingabe beenden, Pools frei, Speicher frei, `CoUninitialize`.

### 3.12 Fehler des Originals, die der Neubau nicht übernimmt

| Fehler | Beleg | Neubau |
|---|---|---|
| Ordner mit Punkt im letzten Namen gilt als Datei, Spiel startet im falschen Ordner | `set_working_directory` `0x533b60` | Spielordner = Ordner der Exe, unverändert |
| `strstr("sound")` trifft andere Schalter | `0x401b10` | Schalter als ganze Wörter |
| Zeilen vor `debuglog` gehen verloren | `0x401b10` | Log von Anfang an |
| float-Zeit seit Systemstart, Auflösung sinkt mit der Laufzeit | `0x533d10` | double, Zeit ab Programmstart (ABWEICHUNG) |
| TSC-Division läuft über | `0x5348a3` | kein TSC, Profiler über `now_seconds` |
| Profiler-"Mittel" ist die letzte Messung | `0x534a20` | echtes Mittel oder nur letzte Messung, aber so benannt |
| `bt_fatal` kehrt ohne `debuglog` zurück und das Spiel läuft weiter | `0x531f30` | Fehler immer loggen, schwere Fehler beenden geordnet |
| Zwei Root-Kinder landen in `0x5b1900` | Root Art 1 | getrennte Felder |

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundentscheidungen

1. **Feste Logik-Taktung als Entwurf, nicht als Beleg.** Das Original hat keine feste Taktung (3.3). Der Neubau soll trotzdem mit einem festen Logik-Tick laufen (Vorschlag 30 Hz, einstellbar), weil sonst Frame-Zeitgeber und Sprite-Animation je nach Bildrate verschieden schnell laufen (3.6.5) und Tests nicht reproduzierbar wären. Gezeichnet wird nach jedem Tick (das Original hat keine Interpolation); bei Rückstand höchstens 5 Ticks nachholen, danach Zeit verwerfen. Ob 30 Hz dem Spielgefühl von 2000 entspricht, ist offen (Frage an Michael).
2. **Zeitfaktor wie im Original aus der Tick-Dauer**: `scale = tick_ms / 30`, ohne Abschneiden auf ganze ms, höchstens 10. Bei 30 Hz also 1.111, nicht 1.0. Wer 1.0 setzt, lässt die Welt etwa 10 % langsamer laufen als das Original bei 30 Bildern pro Sekunde. Das Abschneiden und die float-Klemmen des Originals werden nicht nachgebildet (ABWEICHUNG, dokumentiert).
3. **Zeitgrößen bleiben als Schnittstelle erhalten**: letzte Dauer, Mittel über drei Ticks, ms-Dauer, FPS, Zeitfaktor, Tick-Zähler, Millisekunden-Summe. Viele Nachbarn brauchen genau diese Werte (über 250 Leser).
4. **Tasks als Klassen mit Handles statt roher Zeiger.** `TaskId` = Index plus Generation; Zugriff auf einen beendeten Task liefert nichts statt eines hängenden Zeigers. Klassennummern des Originals bleiben als `TaskClass`-Werte erhalten (Beleg und Vergleich), Nachrichtenarten als `enum class Msg : uint32_t` mit den Originalwerten.
5. **Ein Thread.** Ton läuft im eigenen Thread der Plattform; dieses Subsystem fasst ihn nicht an.
6. **Plattform nur über `engine/platform/platform.h`**: `now_seconds`, `sleep_ms`, `Window::poll_event`, `Window::swap`, `set_vsync`. Kein `timeGetTime`, kein `PeekMessage` außerhalb der Plattform. Die Plattform muss eine monotone Zeit liefern; die Uhr klemmt negative Differenzen trotzdem auf 0 (ältere Mehrkern-Rechner mit XP).
7. **OpenGL 2.1 / XP**: Das Subsystem ruft kein GL. Moduswechsel (640x480 im Front End, Benutzerauflösung im Einsatz) und das Neuladen von Grafik (`0xe13`) gehen über eine Schnittstelle des Renderers; unter OpenGL bleibt der Kontext beim Moduswechsel erhalten, das Ereignis bleibt trotzdem (Fenstergröße, Vollbild-Umschaltung, Texturen nach Moduswechsel).

### 4.2 Module und Header

| Header | Inhalt | Abhängig von |
|---|---|---|
| `engine/core/clock.h` | `FrameClock` (Statistik, Zeitfaktor), `SubStepper` (3.6.4) | nichts (reine Logik, Zeit wird hineingereicht) |
| `engine/core/timers.h` | `FrameTimers`, `MsTimers` | `tasks.h` (Ziel ist ein `TaskId`) |
| `engine/core/tasks.h` | `TaskKernel`: Klassenregister, Instanzen, Baum, Zustellung, Warteschlange, Sperre | nichts |
| `engine/app/command_line.h` | Startschalter | nichts |
| `engine/app/loop.h` | `MainLoop`: Tick-Takt, Phasen, kleiner Frame, Ende | `clock.h`, `timers.h`, `tasks.h`, `platform.h` |
| `engine/app/startup.h` | Startablauf und Herunterfahren, Reihenfolge wie 3.1 | alle Nachbarn über deren Header |
| `engine/game/flow.h` | Wurzel-Task, Ablaufsteuerung 3.7 | `tasks.h`, Schnittstellen `FlowHost` (Renderer, Ton, Front End, Einsatz) |
| `engine/game/fade.h` | Blende 3.8 (Logik), Zeichnen über einen Rückruf des Renderers | `tasks.h`, `clock.h` |
| `engine/game/transition.h` | Protokoll des Übergangs 3.9, Aussehen beim UI-Nachbarn | `tasks.h`, `fade.h` |
| `engine/core/profile.h` | Marken im Log (`[BTPROFILE]`-Ersatz), Phasenzeiten | `core/log.h`, `platform.h` |

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/core/clock.h: Zeit eines Ticks; Regeln wie frame_stats_update 0x533d10 und set_time_scale 0x536630.
namespace restta::core {

struct FrameTime {
    double seconds = 1.0 / 30.0;      // Dauer des letzten Ticks, auf [0.001, 1.0] geklemmt
    double seconds_avg = 1.0 / 30.0;  // Mittel der letzten drei Ticks
    double ms = 0.0;                  // seconds * 1000, nicht abgeschnitten (ABWEICHUNG)
    double scale = 1.0;               // Zeitfaktor der Welt: ms / 30, höchstens 10; gilt ab dem nächsten Tick
    uint32_t tick = 0;                // fortlaufender Tick-Zähler (ABWEICHUNG: im Original gibt es keinen)
    uint32_t ticks_in_period = 0;     // wie time_now 0x533ef0: Ticks seit Beginn der FPS-Periode (Art 8, Wert b)
    uint64_t total_ms = 0;            // aufsummierte Zeit (time_update 0x537790)
};

struct FpsStats {
    double fps = 0.0, fps_min = 0.0, fps_max = 0.0;  // fps_min erst ab der vierten Periode (wie 0x533d10)
};

class FrameClock {
public:
    explicit FrameClock(double start_seconds);
    // Neuer Tick zum Zeitpunkt now (Sekunden, monoton). Rückwärts laufende Zeit zählt als 0.
    void begin_tick(double now);
    // Zeitfaktor aus der zuletzt gemessenen Dauer übernehmen (Original: nach den Objektphasen, nur ohne Pause).
    void commit_scale();
    // Historie mit kleinen Werten füllen, damit nach Laden kein Zeitsprung kommt (frame_stats_warmup 0x533f50).
    void settle(double now);
    const FrameTime& time() const;
    const FpsStats& fps() const;
};

// Zerlegt eine Restzeit in Teilschritte (time_step 0x49bdf0 / 0x49ea90).
class SubStepper {
public:
    SubStepper(double lower, double upper, double fixed_step);
    void start(double remaining);
    // false, wenn nichts mehr übrig ist; sonst Schrittweite und Kehrwert.
    bool next(double& dt, double& inv_dt);
};

}  // namespace restta::core
```

```cpp
// engine/core/tasks.h: Task-Baum und Nachrichten (table_entry_set 0x537960, table_instance_new 0x5379f0,
// message_deliver 0x537db0, message_on_2_release_notify 0x538140, message_queue_flush 0x537f60).
namespace restta::core {

enum class Msg : uint32_t {
    Create = 1, Destroy = 2, ChildEnded = 5, MsTimer = 6, FrameTimer = 8, QuitKey = 0x11,
    GraphicsReload = 0xe13,
    FadeGet = 0x1013, FadeSet = 0x1014, FadeActive = 0x1015, FadeDone = 0x1016, FadeSoundSet = 0x1017, FadeSoundGet = 0x1018,
    TransitionShown = 0x1113, TransitionNext = 0x1114, TransitionText1 = 0x1115, TransitionText2 = 0x1116,
    TransitionFlagA = 0x1117, TransitionFlagB = 0x1118, TransitionFlagBGet = 0x1119, TransitionStyle = 0x111a,
    // weitere Arten definieren die Nachbarn in ihren Headern (Werte aus dem Original)
};
// Arten, die ein gesperrter Task noch annimmt (message_deliver 0x537db0): Destroy und alles ab 0x13.
constexpr bool passes_block(Msg m) { return m == Msg::Destroy || static_cast<uint32_t>(m) >= 0x13; }

struct TaskId {
    uint32_t index = 0, generation = 0;
    explicit operator bool() const { return generation != 0; }
};

using TaskClass = uint16_t;  // Klassennummer des Originals (1 Wurzel, 4 Einsatz, 0x22 Front End, ...)

// Nutzdaten einer Nachricht: zwei Ganzzahlen wie im Original, dazu optional ein geteilter Block.
struct MsgArgs {
    int64_t a = 0, b = 0;
    std::shared_ptr<const void> data;
};

class TaskKernel;

class Task {
public:
    virtual ~Task() = default;
    // Rückgabe wie im Original als int (manche Arten liefern Werte, z. B. FadeGet).
    virtual int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) = 0;
    TaskId id() const;
    TaskId parent() const;
    TaskClass task_class() const;
};

using TaskFactory = std::unique_ptr<Task> (*)();

class TaskKernel {
public:
    void register_class(TaskClass cls, TaskFactory factory, const char* name);
    // Anlegen, an den Elter hängen, sofort Msg::Create mit args zustellen. Ungültige Id bei unbekannter Klasse.
    TaskId spawn(TaskClass cls, TaskId parent, const MsgArgs& args);
    int64_t send(TaskId to, Msg msg, const MsgArgs& args = {});   // sofort (input_dispatch 0x5381c0)
    void post(TaskId to, Msg msg, const MsgArgs& args = {});      // Warteschlange (0x5381f0)
    void broadcast(TaskId root, Msg msg, const MsgArgs& args = {});  // Teilbaum (0x538250)
    void flush();                                                 // Warteschlange zustellen (0x537f60)
    void clear_queue();                                           // (0x538080)
    // Beenden über die Warteschlange (Original: message_queue_add_norc_5381f0(self, 2, ergebnis, 0)): beim nächsten
    // flush Destroy an die Kinder, freigeben, Elter bekommt synchron ChildEnded{a = Klasse des Kindes, b = ergebnis}.
    void finish(TaskId self, int64_t result);
    // Sofort zerstören (nur Herunterfahren, Original: global_5b1b24_release 0x402d10 über input_dispatch).
    void destroy_now(TaskId self, int64_t result);
    void set_blocked(TaskId subtree, bool blocked);              // (0x538320 / 0x538370)
    Task* get(TaskId id);
};

}  // namespace restta::core
```

Abweichung im Protokoll: `ChildEnded` trägt im Neubau die Klasse und die Id des Kindes (`a` = Klasse, `data` = Id), weil das Kind nach dem Beenden nicht mehr gelesen werden darf; das Original liest `Kind+0x0c` aus dem schon freigegebenen Block. Das Ergebnis des Einsatzes ist ein Wert, kein Zeiger.

```cpp
// engine/core/timers.h (timers_update 0x5376d0, timers_ms_update 0x5377d0)
namespace restta::core {

enum TimerFlags : uint32_t { TimerRepeat = 1, TimerCarry = 2, TimerPaused = 8 };

class FrameTimers {
public:
    // Alle period Ticks Msg::FrameTimer an target. Rückgabe: Handle zum Löschen.
    uint32_t add(TaskId target, uint32_t period, uint32_t flags);
    void remove(uint32_t handle);
    void remove_all(TaskId target);
    void update(TaskKernel& k, uint32_t tick);   // einmal je Tick
};

class MsTimers {
public:
    uint32_t add(TaskId target, uint32_t period_ms, uint32_t flags);
    void remove(uint32_t handle);
    void remove_all(TaskId target);
    void update(TaskKernel& k, uint64_t total_ms);  // vergangene Zeit seit dem letzten Aufruf
};

}  // namespace restta::core
```

```cpp
// engine/app/loop.h: ein Tick in der Reihenfolge von game_frame 0x402240.
namespace restta::app {

enum class Phase { Input, WorldA, WorldB, WorldC, WorldD, WorldE, Render };

struct LoopConfig {
    double tick_hz = 30.0;     // Entwurf, siehe 4.1
    int max_catch_up = 5;
    bool vsync = false;
    int max_ticks = 0;         // > 0: nach so vielen Ticks beenden (Tests, --frames)
};

class MainLoop {
public:
    MainLoop(platform::Window& window, core::TaskKernel& kernel, core::FrameTimers& ft, core::MsTimers& mt,
             core::FrameClock& clock);
    // Nachbarn hängen ihre Phase ein (Eingabe, Objektphasen der Welt, Zeichnen).
    void set_phase(Phase phase, std::function<void(const core::FrameTime&)> fn);
    void set_world_paused(bool paused);    // 0x5b18a8: Objektphasen und Zeitfaktor aus
    bool world_paused() const;
    void request_quit();                   // quit_request 0x533f60
    bool quit_requested() const;
    int run(const LoopConfig& config);     // bis quit_requested oder Fenster zu; Rückgabe Exit-Code
    // Kleiner Frame beim Laden (frame_step_402410): Uhr (Tick-Zähler zählt weiter), Zeichnen, swap, Flush.
    // Keine Eingabe, keine Zeitgeber, keine Welt, keine Plattform-Ereignisse (Quit wird erst danach gelesen,
    // das Fenster bleibt so lange stehen). false, wenn beendet werden soll.
    bool loading_frame();
    // frame_stats_warmup 0x533f50: Historie der Uhr auffüllen UND den Tick-Plan auf jetzt setzen, sonst holt die
    // feste Taktung nach jedem Laden bis zu max_catch_up Ticks nach.
    void settle_clock();
};

}  // namespace restta::app
```

```cpp
// engine/game/flow.h: Wurzel-Task (Handler 0x4025f0). Nachbarn kommen über FlowHost, damit die Ablaufsteuerung
// ohne Renderer, Ton und Spieldaten testbar ist.
namespace restta::game {

enum : core::TaskClass { kRoot = 1, kInputTask = 2, kMission = 4, kFrontEnd = 0x22, kFade = 0x3a,
                         kTransition = 0x3b, kDemo = 0xfb };

// Ergebnisse des Einsatzes, Werte aus dem Original; Bedeutung vermutet, Namen vorläufig.
enum class MissionResult : int { R0 = 0, R1 = 1, R2 = 2, R3 = 3, Restart = 4 };

struct FlowHost {
    virtual ~FlowHost() = default;
    virtual bool set_display_front_end() = 0;     // 640x480 (Renderertabelle +0x1c, Flags 0x83)
    virtual bool set_display_game() = 0;          // Benutzerauflösung (Flags 0x40)
    virtual void center_window() = 0;
    virtual void play_stream_after_load() = 0;    // 0x4f2300
    virtual std::string text(int locale_line) = 0;  // z. B. 1044
    virtual bool campaign_started_fresh() = 0;    // 0x5bb1a4 == 1, Bedeutung offen
    virtual bool campaign_at_last_mission() = 0;  // Index 0x18, Bedeutung offen
};

void register_flow_classes(core::TaskKernel& k, FlowHost& host, app::MainLoop& loop, bool play_movies);
core::TaskId start_root(core::TaskKernel& k);

}  // namespace restta::game
```

```cpp
// engine/game/fade.h: Blende (Handler 0x403b00), Logik ohne Grafik.
namespace restta::game {

struct FadeState {
    double value = 1.0;     // 1.0 = Bild sichtbar, 0.0 = schwarz
    double target = 1.0;
    double duration = 0.4;  // Sekunden
    int mode = 0;           // 0 aus (zeichnet nichts), 1 läuft, 2 gezeichnet ohne Bewegung (Setzer offen)
    bool sound_follows = true;
};

// Ein Schritt mit der Tick-Dauer (nur Modus 1). Wert gleich Ziel beim Eintritt: Modus 0, Rückgabe true
// (Rückmeldung fällig). Sonst Wert um tick_seconds / duration Richtung Ziel, beim Überschießen auf das Ziel klemmen;
// festgestellt wird das Ziel erst im folgenden Schritt (wie 0x403c90).
bool fade_step(FadeState& s, double tick_seconds);
// Deckkraft des schwarzen Bildes: (1 - value) * 255 in Modus 1 und 2, sonst 0 (nichts zeichnen).
uint8_t fade_overlay_alpha(const FadeState& s);

}  // namespace restta::game
```

### 4.4 Datenfluss je Tick

```
platform::Window::poll_event --> Eingabe-Nachbar (InputState)
FrameClock.begin_tick(now)
MsTimers.update(total_ms) --> Msg 6 --> Tasks ; kernel.flush
Phase Input (Eingabe-Nachbar) --> Nachrichten an Tasks ; flush
FrameTimers.update(tick) --> Msg 8 (Wurzel, Blende, Übergang, Bildschirme) ; flush
wenn nicht pausiert: Phasen WorldA..E (Objekt-Nachbar, nutzt FrameTime.scale) ; je flush ; clock.commit_scale()
Phase Render (Renderer zeichnet Ansichten, Blende zeichnet als oberste Ebene) ; flush
Window::swap
```

Startreihenfolge im Neubau (aus 3.1, ohne CD und Registry): Log öffnen, Startschalter, Spielordner prüfen, Konfiguration lesen, Locale, Fenster 640x480 und GL, Renderer, Ton, Dateien der Welt (`EXPORT/Pows/*.dat` an den Nachbarn), Task-Klassen registrieren, Wurzel anlegen (Reihenfolge 3.1.3 mit Logmarken gleichen Namens), Schleife, Wurzel zerstören, Nachbarn in umgekehrter Reihenfolge beenden.

## 5. Testideen

### Ohne Spiel (Unit-Tests in `engine/tests/`)

- `FrameClock`: Klemme auf [0.001, 1.0]; negative Zeit ergibt 0.001; Mittel über drei; FPS-Periode erst nach mehr als 1 s; `fps_min` erst ab der vierten Periode; `settle` füllt die Historie (Mittel danach 0.001); `scale` = ms / 30, gedeckelt auf 10, bei ms = 0 unverändert; `commit_scale` wirkt erst im nächsten Tick.
- `SubStepper`: Zerlegung für Werte unter, zwischen und über den Grenzen mit den Originalkonstanten (1/30, 0.0433, 1/30 und 1/15, 0.0767, 1/15), Ende unter 0.0001.
- `FrameTimers`: Periode 1 feuert jeden Tick, Periode 3 jeden dritten; ohne `TimerRepeat` einmal; `TimerPaused` nie; Löschen im eigenen Rückruf.
- `MsTimers`: Überhang mit und ohne `TimerCarry`, Rest nie negativ, gesperrter Empfänger bekommt nichts.
- `TaskKernel`: `spawn` stellt `Create` mit den Argumenten zu; `finish` schickt `Destroy` an alle Kinder (tiefste zuerst oder in Original-Reihenfolge, festlegen und testen) und `ChildEnded` an den Elter; gesperrter Task bekommt nur `Destroy` und Arten ab `0x13`; `post` stellt erst bei `flush` zu, in Einfüge-Reihenfolge, auch Nachrichten, die während `flush` dazukommen; veraltete `TaskId` liefert `nullptr`.
- Ablaufsteuerung mit Attrappen für Front End, Einsatz, Übergang und `FlowHost`: alle Zeilen der Tabelle 3.7 als Testfälle (Ergebnis 0 beendet, 1 startet Übergang und danach Einsatz, Einsatz-Ergebnisse 0 bis 4, Demo-Ende, `QuitKey`, `GraphicsReload` an den Baum, Moduswechsel in der richtigen Reihenfolge).
- Blende: Tickzahl von 0 auf 1 in 0.4 s aus der Regel ableiten (Schritt = Tick-Dauer / Dauer, beim Überschießen klemmen, Ziel erst im folgenden Tick festgestellt; bei 30 Hz also 12 oder 13 Bewegungs-Ticks je nach Rundung plus ein Tick), nicht fest eintragen; Rückmeldung genau einmal; Ton folgt dem Wert; Deckkraft `(1 - wert) * 255`; gestoppte Blende (Modus 0) bei Wert 0.0 zeichnet nichts.
- Übergang: Folge `Create` -> Blende fertig -> `TransitionShown` an den Elter -> `TransitionNext` -> Blende auf 0 -> `TransitionNext` an den Elter und Ende.
- Startschalter: `sounddevice 2` setzt nicht `sound`; `nomovies`, `debuglog`, `--frames 60`.
- Hauptschleife mit Fake-Uhr: Nachholen höchstens `max_catch_up` Ticks; Ende nach `request_quit` mitten in einer Phase bricht den Tick dort ab (wie "Ende?" in 3.4).

### Mit Spieldateien (`RESTTA_DATA`, sonst übersprungen)

- `fmv/*.avi`, `sprites/effects/fadeblank.ppm`, `interface/interface.b2d`, `export/pows/*.dat` werden über die Dateischicht ohne Groß-/Kleinschreibung gefunden.
- Fehlender Ordner `Demo`: der Demo-Task startet nicht und das Spiel läuft weiter.

### Nur im Spiel

- Start bis Hauptmenü mit und ohne `nomovies`; Front End -> Training -> Einsatz -> zurück (Übergang mit "Returning To HQ....", drei Blenden je 0.4 s).
- Alt+F4 und Fensterschließen beenden sauber (Log endet mit der Abschlusszeile).
- Pause im Einsatz hält die Welt an, Blende und Menüs laufen weiter.

### Vergleich mit dem Original

- Original mit `debuglog` starten (über den vorhandenen Testaufbau `tools/run.ps1 -Name <n> -Off all` im Haupt-Checkout, nicht in diesem Arbeitsschritt) und die Reihenfolge der Logmarken (3.2) und der `STMAIN:`/`WinMain:`-Zeilen mit `restta.log` vergleichen.
- Dauer der Blenden und Übergänge per Bildschirmfotos zu festen Zeiten (`-Shots`), Original und Neubau nebeneinander.
- Optional später: im Nachbau eine Trace-Ausgabe der Nachrichten an die Wurzel (`0x4025f0`: Art, a, b) als "goldene" Folge, gegen die der Neubau seine Folge vergleicht. Das ändert `src/re` und gehört nicht in den Branch `engine`.

## 6. Arbeitspakete

Alle Pakete bauen gegen die Header aus 4.3 und sind ohne laufendes Spiel abnehmbar, außer AP 9.

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| 1 | Uhr | `core/clock.h/.cpp`: `FrameClock`, `FpsStats`, `SubStepper` | S | Tests aus Abschnitt 5 (Uhr, Teilschritte) grün, keine Plattformabhängigkeit |
| 2 | Zeitgeber | `core/timers.h/.cpp`: `FrameTimers`, `MsTimers` gegen eine Kernel-Attrappe | S | Tests Zeitgeber grün, Löschen während `update` sicher |
| 3 | Task-Kern | `core/tasks.h/.cpp`: Register, Handles, Baum, `send`/`post`/`broadcast`/`flush`, Sperre, `finish` (über die Warteschlange) und `destroy_now` | M | Tests Task-Kern grün; Stresstest mit 10000 zufälligen Spawn/Finish im Debug-Build mit eingeschalteten Prüfungen (ASan nur im POSIX-Build) ohne Fehler |
| 4 | Hauptschleife | `app/loop.h/.cpp`: Tick-Takt, Phasen-Einhängepunkte, Pause, Ende, kleiner Frame, `settle_clock`; `engine/main.cpp` auf `MainLoop` umstellen | M | Test mit Fake-Uhr und Fake-Fenster grün; `restta.exe --frames 60` endet mit Exit 0 und loggt Tick-Zahl und FPS |
| 5 | Startschalter und Startablauf | `app/command_line.h/.cpp`, `app/startup.h/.cpp` mit Stubs für fehlende Nachbarn, Logmarken wie 3.2 | S | Tests Startschalter grün; Log enthält die Marken in der Reihenfolge aus 3.2 |
| 6 | Blende | `game/fade.h/.cpp`: Task `0x3a` mit `fade_step`, Nachrichten `0x1013` bis `0x1018`, Zeichnen über Rückruf | S | Tests Blende grün (Tickzahl, eine Rückmeldung, Deckkraft) |
| 7 | Übergang (Protokoll) | `game/transition.h/.cpp`: Task `0x3b` ohne Grafik, Texte und Schalter `0x1115` bis `0x111a` als Zustand für den UI-Nachbarn | S | Test der Folge aus 3.9 grün |
| 8 | Ablaufsteuerung | `game/flow.h/.cpp`: Wurzel nach Tabelle 3.7, `FlowHost`, Attrappen für Front End und Einsatz | M | jede Zeile der Tabelle 3.7 als Testfall grün, Ende über `QuitKey` und Front-End-Ergebnis 0 |
| 9 | Integration | Wurzel mit echtem Front End (M3) und Einsatz (M6) verbinden, Moduswechsel, Ton, Video | L | im Spiel: Start, Training, Einsatz, Rückkehr, Ende wie Abschnitt 5 "Nur im Spiel"; Logmarken gleich dem Original |

Abhängigkeiten: 1, 2, 3, 5 sind unabhängig. 4 braucht die Header von 1 bis 3. 6 und 7 brauchen den Header von 3. 8 braucht 3, 6, 7 (Header reichen). 9 braucht alles und die Nachbarn.

## 7. Offene Fragen

1. Taktung: Das Original hat keine feste Rate (3.3). Fester Logik-Tick 30 Hz (Vorschlag) oder variable Schritte wie im Original? Der Kommentar "Das Spiel tickt mit 30 Hz" in `engine/main.cpp` ist nicht belegt und sollte angepasst werden (nicht Teil dieses Auftrags).
2. Zeitfaktor: `scale = ms / 30` ohne Abschneiden (1.111 bei 30 Hz) oder bewusst 1.0? Spielgeschwindigkeit des Originals bei typischer Bildrate von 2000 ist nicht gemessen.
3. Zuständigkeit: Gehören Task-Kern und Nachrichten zu diesem Subsystem oder zu einem eigenen "Kern"-Paket? Parallele Spezifikationen (UI, Objekte) beschreiben womöglich dasselbe.
4. Wer schickt Art `0x11` (Alt+F4) an die Wurzel? Im Code kein direkter Aufruf gefunden.
5. Wann setzen die sieben Setzer `0x5b18a8` auf 1 (Pausenmenü, Laden, Videos)?
6. Bedeutung der Einsatz-Ergebnisse 0 bis 4 und von `0x111a(1)`/`0x111a(2)` (4 s Blende), *vermutet* Sieg, Niederlage, Abbruch, Neustart.
7. `0x1113` mit Ergebnis 1: Bedeutung von `0x5bb1a4`, `0x5bb1a8` und Index `0x18` (*vermutet* Kampagnenfortschritt, letzter Einsatz).
8. Demo-Task `0xfb`: Wer legt ihn an? Ohne `Demo/Demo.b2d` in der Installation vermutlich toter Code; im Neubau weglassen?
9. Startschalter `ConfigTest` (`docs/start.md`) im Nvidia-Stand nicht in `game_winmain`: anderer Ort oder anderer Stand?
10. Optionsfelder `+0x10`, `+0x14`, `+0x38`; Zuordnung der drei Lautstärken.
11. Ersatz der Registry: `restta.ini` im Spielordner oder im Benutzerordner, Format mit dem Konfigurations-Nachbarn abstimmen.
12. Wofür nutzt das Spiel die `ctime`-Texte der Wurzel (`0x5b1920` Startzeit, `0x5b1a21` jetzt)? *Vermutet* Spielstände.
13. Reihenfolge von `Destroy` an Kinder: Das Original verteilt über `message_send_to_list_537e70`; Reihenfolge (vorn nach hinten, rekursiv) für den Neubau festlegen.
14. Blende Modus 2 (wird gezeichnet, bewegt sich nicht): Wer setzt ihn? Im Handler `0x403b00` übernimmt `0x1014` den Modus nur aus den Daten des Auftraggebers.
