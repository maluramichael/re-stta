# Neubau: Start, Hauptschleife, Spielzustände, Zeit: Zweck und Formate (1, 2)

Teil von [docs/engine/start-schleife.md](../start-schleife.md).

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

### 2.1 Dateien der Installation (`<game folder>`, nur gelesen)

| Pfad | Größe | Rolle für dieses Subsystem | Beleg |
|---|---:|---|---|
| `StarshipTroopers.exe` | 1,7 MB | Beleg (Strings, Konstanten), optionaler PE-Zeitstempel für die Edition im Startprotokoll | `app/startup_log.cpp` |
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

`docs/start.md` nennt zusätzlich `ConfigTest` (aus `stta-community-patch/docs/testaufbau.md`); in `game_winmain` des Nvidia-Stands gibt es keinen solchen Vergleich (Referenz-Build `src/re/game/winmain.cpp`), er sitzt also woanders oder gehört zu einem anderen Stand (offen).

Neubau: eigene Schalter mit `--` (Gerüst: `--frames N`), die Originalschalter ohne `--` zusätzlich annehmen, aber als ganze Wörter vergleichen (der `sound`-Fehler wird nicht nachgebildet, ABWEICHUNG).

### 2.4 Registry des Originals (belegt) und Ersatz

| Schlüssel (`HKLM`) | Wert | Typ | Wer | Beleg |
|---|---|---|---|---|
| `software\BTS\Stuff` | `Options` | REG_BINARY, 0x3c Byte | lesen beim Start, schreiben im Optionsmenü | `registry_read_struct` `0x5317f0`, `options_registry_save_402f70` -> `registry_set_binary_bts_531740` |
| `software\BTS\InstallOptions` | `CDSound`, `CDMusic`, `CDVideo`, `CDTexture` | DWORD, != 0 = Daten von CD | Start | `install_option_read` `0x401030` |
| `Software\BTS\Locale` | `CurrentLocale` | Text | Sprache (Locale-Nachbar) | `0x4019a0` |
| `Software\BTS\SPPD\v1.00.000\Display\...` | Anzeige | | Renderer-Nachbar | `docs/start.md` |

Der Schlüssel wird beim Lesen per `RegCreateKeyExA` angelegt (Zugriff `0x2001f`). Linux und macOS haben keine Registry. Vorschlag: eine Datei `restta.ini` im Spielordner (oder im Benutzerordner, falls der Spielordner schreibgeschützt ist), verwaltet vom Konfigurations-Nachbarn; unter Windows liest der Neubau beim ersten Start die vorhandenen Registry-Werte als Vorgabe (nur lesen). Die CD-Optionen entfallen: Der Neubau liest alles aus dem Spielordner (wie der Referenz-Build seit #3247 ohne CD).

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
