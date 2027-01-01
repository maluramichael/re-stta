# Subsystem Start und Hauptschleife (Nvidia-Stand)

Umgesetzt in `src/re/game/winmain.cpp`, `workdir.cpp`, `init.cpp` (engine_init, game_init) und `mainloop.cpp` (game_frame, game_shutdown, engine_shutdown). Im Spiel geprüft am 28.11.2026: Start über `stta.exe` bis ins Hauptmenü. `btlog.log` mit `debuglog` gegen das Original (`-Off game_winmain`) verglichen: zeilengleich bis auf eine Fehlernummer, die auch im Original zufällig ist ("Unrecognized error").

## Ablauf

1. `entry` `0x54eb3a`: CRT-Start (MSVC), `GetVersion`, Heap, `GetCommandLineA`, Umgebung, `GetStartupInfoA`, `GetModuleHandleA`, dann `WinMain`.
2. `game_winmain` `0x401b10` (`__stdcall`, `ret 0x10`):
   1. `log_create`, Build-Zeile, `"WinMain: Starting..."`, Kommandozeile.
   2. Optionen: `options_read(options_get())` (`0x402f90`, liest "Options"), `0x402fe0(options_get())`.
   3. Startschalter per `strstr` auf der Kommandozeile (Reihenfolge wie im Code):

      | Schalter | Wirkung |
      |---|---|
      | `sound %d` | `0x5baf34` = Wert != 0 (Standard 1). Achtung: `strstr("sound")` trifft auch `sounddevice` usw. |
      | `sounddevice %d` | `0x5baf2c` |
      | `soundsoftwareonly` | `0x5baf30` = 1 |
      | `soundsetlatency %d` | `0x5baf38` |
      | `nonexclusive` | `input_set_exclusive(0)` (`0x532d80`, Global `0x5ac65c`) |
      | `nomovies` | `0x5b1b28` = 1 |
      | `debuglog` | `g_log_enabled` `0x5bc1bc` = 1; erst ab hier schreibt `bt_log`, die Zeilen davor gehen verloren |
      | `cbugeye` | nach `game_init`: `0x52b970(4, 1)` (setzt Feld `+4` eines Eintrags aus `0x52b940(4)`, Bedeutung offen) |

   4. CD-Prüfung `cd_check` `0x4012b0`; schlägt sie fehl und ist `0x5b1770` = 0: `cd_missing_message` `0x4013c0`, Ende. Im Referenz-Build seit #3247 ohne Abbruch: ohne CD setzt `game_winmain` `0x5b1770` = 1, die Install-Optionen bleiben dann aus.
   5. Install-Optionen aus der Registry: `CDSound` `0x4011d0`, `CDMusic` `0x401240`, `CDVideo` `0x401160`.
   6. `engine_init(hInstance)` `0x533910`: `CoInitialize`, Systeme `System`, `FSyncs`, `PDisplays`, `DORender`, `DObject system`, Speicherpools (`0x532870`), Arbeitsverzeichnis.
   7. Pfade `EXPORT/Pows/tset.dat`, `qtset.dat`, `materials.dat` an `0x534020`, `0x534060`, `0x5340a0`.
   8. `game_init` `0x401e70` ("STMAIN: Initialising game...", Sound, Auflösung 640x480 für das Front End, `ShowWindow`, "CREATEGAME").
   9. Hauptschleife: solange `app_quit_requested` `0x533f70` (`0x5bc834`) 0 ist: `PeekMessageA(PM_REMOVE)`; ohne Nachricht ein Frame `game_frame` `0x402240`, bei `WM_QUIT` Ende, sonst `TranslateMessage`/`DispatchMessageA`.
   10. `"WinMain: Finishing..."`, `game_shutdown` `0x402100`, `engine_shutdown` `0x533aa0` (gibt u.a. die Pools frei), Rückgabe `msg.wParam`.

## Kleine Funktionen

| Adresse | Name | Was |
|---|---|---|
| `0x4042a0` / `0x404290` / `0x4042b0` | `build_time` / `build_date` / `build_type` | `"20:44:01"`, `"Oct 29 2001"`, `"Final"` |
| `0x4042c0` | `build_version` | `"1.1"` (unten im Hauptmenü "Ver: 1.1", auch im Nvidia-Stand) |
| `0x533ff0` | `va_format` | `printf` in statischen Puffer `0x5bc420` (1024 Byte) |
| `0x402fd0` | `options_get` | `&0x5b18b0` (Optionsstruktur, Layout offen) |
| `0x533af0` | `get_main_window` | `0x5bc83c` (HWND), noch original |

## Arbeitsverzeichnis

`set_working_directory(pfad)` `0x533b60`: relativ zu absolut (`_fullpath`), `_splitpath`, letzter Teil nur übernommen, wenn er keine Endung hat, `_makepath` nach `0x5bc840`, abschließenden Schrägstrich entfernen, `_chdir`. Aufrufer u.a. `engine_init`.

Fehler im Original: Ein Ordner mit Punkt im letzten Namen (`STTA v1.1`, `v1.1-dgv`) gilt als Datei mit Endung, das Spiel landet im übergeordneten Ordner und bricht ab. **Behoben im Referenz-Build** (vorhandener Ordner bleibt vollständig). Beleg 28.11.2026 über eine Verzeichnisverknüpfung `<games folder>\re.stta` auf den Testordner: mit `-Off set_working_directory` beendet sich das Spiel sofort, mit Referenz-Build Hauptmenü (Screenshots `punkt-original`, `punkt-nachbau` in `~/.claude/screenshots/re-stta/`).

Ein Fehler in der Build-Zeile: Das Original übergibt die Adresse von `0x4042c0` statt ihres Ergebnisses an `%s` (fehlende Klammern im Quelltext, vermutlich). Ohne Folgen, weil das Log dort noch aus ist.

## Engine- und Spielstart, Frame, Herunterfahren (umgesetzt)

- `engine_init(hInstance)` `0x533910`: `CoInitialize`; `srand(time())` **über die CRT der Exe** (`0x54d80d`, `0x54e0b5`), damit `rand()` im Originalcode denselben Zustand sieht; `g_quit_requested = 0`; `0x533b00(1)`, `0x531b90(0)`, Pools `heap_pools_init` `0x532870`, Instanz `0x533ac0`, `0x533ae0(0)`; `set_working_directory(getcwd())`; `0x534800`; System `"System"` mit 4 Untersystemen (`FSyncs`, `Anim`, `PDisplays`, `DORender`) über `0x5348c0(4, name)` und `0x534bc0(system, index, name)`, System `"DObject system"`; `0x533590`, `0x5383d0`; Zeitbasis: `0x5bc310` = `timeGetTime()`, `0x5bc824` = FLT_MAX, `0x5bc304`/`0x5bc308`/`0x5bc30c`/`0x5bca4c` = `0x3d088889` (1/30, vermutlich Frame-Schritt); `0x533f50`.
- `game_init` `0x401e70`: Sprache (`0x401700`, `0x401a70`, beide rufen `locale_set_language`), `0x5383d0`, `0x401fe0`, `0x4f3ab0`, `0x4f4010`, `profile_checkpoint("ROOT: Sound Init")` (`0x534c10`, erscheint als `[BTPROFILE]`-Zeile), `p = 0x4013e0()`, `0x5b18a4 = 0x5351e0(fenster, p)` (**zwei Argumente**, der Decompiler zeigt nur eins), `0x4010f0(0x402450())`, Front End 640x480 über die **Funktionstabelle des Renderers** (`0x402460()`, Eintrag `+0x1c`: `reinit(0x402450(), &{640, 480}, fenster, 0x83)`, bei Fehlschlag `bt_fatal("Unable to reinitialise the driver!")`), `0x403a20`, `0x534bf0`, Checkpoints `START`, `PRECACHE`, `ShowWindow(SW_SHOWDEFAULT)`, `0x402580`, Checkpoint `CREATEGAME`. Fehlerpfade räumen mit `0x401e50` bzw. `0x401e30` auf.
- `game_frame` `0x402240`: `0x533d10`; `0x537790`, `0x5377d0`; Eingabe `input_poll` `0x533660`; Profiler-Klammer 1 um `0x5376d0`; ist `0x5b18a8` = 0, die Phasen `0x536ad0`, `0x537040`, `0x536d20`, `0x536a50`, `0x53f5c0`, `0x536b70`, dann `0x536630(0x533f30())`; `0x533f80(&h)`; Profiler-Klammer 2 um `0x5361e0` (vermutlich Rendern); `0x533fd0(h)`. Nach jeder Phase `0x537f60` und Abbruch, wenn `app_quit_requested`. Profiler-Klammer: `0x534a80(0x533fe0(0), n)` ... `0x534ab0(0x533fe0(0), n)`.
- `game_shutdown` `0x402100`: Log, `0x402d10`, Fenster verstecken, Objekt `0x5b18a4` über `0x534d20` freigeben (Feld `+0x70` danach an `0x4014d0`), `0x402190`, `0x53f5c0`, `locale_free`, `0x534020/60/a0(nullptr)`, Log.
- `engine_shutdown` `0x533aa0`: `0x53f5c0`, `0x5335e0`, `0x53f5c0`, `heap_pools_free` `0x532b70`, `0x531da0`, `CoUninitialize`.

Prüfung 28.11.2026: Start mit `debuglog`, Hauptmenü, `WM_CLOSE` (`tools/run.py --close`), sauberes Ende mit "Game Deinitialisation successfull", Log gleich zum Original. Die Logmenge schwankt auch im Original (94 bis 1358 Zeilen), je nachdem, ob das Fenster den Eingabefokus hat ("failed to acquire" in jedem Frame).

## Fenster (umgesetzt, `src/re/game/window.cpp`)

- `create_main_window` `0x401fe0` (aus `game_init`): Klassenname aus String-Ressource 1, Titel aus 2 ("Starship Troopers: Terran Ascendancy.  Blue Tongue Software. (c) 2000."), `WNDCLASSEX` mit `CS_HREDRAW | CS_VREDRAW`, Icon `0x90`, schwarzer Hintergrund, kein Cursor; `CreateWindowExA(WS_POPUP, CW_USEDEFAULT, 640x480)`; danach `set_main_window`, `input_shutdown` `0x5335e0` ("BTINPUT: Deinitialising....") und `input_init` `0x533590` ("BTINPUT: Initialising...").
- `main_wndproc` `0x4021b0` (Ghidra hatte dort keine Funktion, per `ImportSymbols` angelegt): `WM_DESTROY` → `PostQuitMessage(0)`; `WM_ACTIVATE` → aktiv: `SetCursor(nullptr)`, `app_set_active(1)`, sonst `app_set_active(0)`, dann `DefWindowProcA`; `WM_PAINT` → nur `BeginPaint`/`EndPaint`. `WM_CLOSE` geht an `DefWindowProcA`, das zerstört das Fenster, `WM_QUIT` beendet die Hauptschleife.
- Getter/Setter: `set_instance`/`get_instance` `0x533ac0`/`0x533ad0` (`0x5bc838`), `set_main_window`/`get_main_window` `0x533ae0`/`0x533af0` (`0x5bc83c`), `app_set_active` `0x533b00` (`0x5ac968`, gibt den alten Wert zurück).

## CD und Install-Optionen (umgesetzt, `src/re/game/cd.cpp`)

- `cd_check` `0x4012b0`: alle Laufwerke aus `GetLogicalDriveStringsA` (Iterator `drive_list_next` `0x401000`), Treffer bei `DRIVE_CDROM` mit Volume-Label `"Troopers"` (ohne Groß-/Kleinschreibung); Wurzel nach `g_cd_root` `0x5b1788` (260 Byte), Ergebnis nach `0x5b1784`. Bei mehreren passenden Laufwerken gewinnt das letzte.
- `cd_missing_message` `0x4013c0`: MessageBox "Please insert Starship Troopers CD and retry" / "Failed to find Starship Troopers CD".
- `install_option_read(name)` `0x401030`: DWORD aus `HKLM\software\BTS\InstallOptions` (Schlüssel wird mit `RegCreateKeyExA` angelegt, Zugriff `0x2001f`), Ergebnis `!= 0`.
- `install_option_cdvideo` `0x401160`, `..._cdsound` `0x4011d0`, `..._cdmusic` `0x401240`: Ist die Option gesetzt und `g_cd_check_skip` 0, Merker setzen (`0x5b177c`, `0x5b1774`, `0x5b1778`); ist der Merker gesetzt, `_makepath(pfad, g_cd_root, "\\")` an `0x52d0b0` (Video), `0x4f4130` (Ton), `0x4f4150` (Musik).
- Referenz-Build ohne CD-Zwang (#3247, `src/re/game/winmain.cpp`, `ABWEICHUNG`): Findet `cd_check` keine CD, setzt `game_winmain` `g_cd_check_skip` `0x5b1770` = 1 statt `cd_missing_message` zu zeigen. Damit bleiben `CDSound`, `CDMusic`, `CDVideo` und `CDTexture` (`0x4010f0`) aus, alle Daten kommen aus dem Spielordner. Mit CD verhält sich das Spiel wie das Original. Geprüft am 30.11. auf dem Build-Rechner mit ausgehängter ISO: Hauptmenü nach 12 s im Hook- und im Image-Betrieb (`w27-nocd-12s.png`, `w27-nocd-image-12s.png`); mit ISO Gegenprobe `-Off all` wie bisher. Grenze: Eine Minimalinstallation, deren Daten nur auf der CD liegen, startet ohne CD jetzt bis zum ersten fehlenden Dateizugriff statt mit der CD-Meldung.
- `cd_missing_message` `0x4013c0` ruft der Referenz-Build nicht mehr, sie bleibt umgesetzt für die Gegenprobe.

## Optionen (umgesetzt, `src/re/game/options.cpp`)

- `options_read(opts)` `0x402f90`: Registry-Struktur `"Options"` mit `0x3c` Byte über `0x5317f0`; scheitert das oder die Prüfung `0x403a00(0x55c2f8, opts)`, dann `0x402f10(opts)` (vermutlich Standardwerte) und `0x402f70(opts)`.
- `options_apply(opts)` `0x402fe0`: `+0x24 == 0` → nur Software-Ton (`0x5baf30`; der Startschalter `soundsoftwareonly` setzt danach zusätzlich 1); `+0x2c`, `+0x30`, `+0x34` an die Lautstärke-Setter `0x4f5620`, `0x4f56a0`, `0x4f5770` (siehe docs/frame.md, zweite Welle Blattfunktionen).

## Offen

- Die Phasen von `game_frame` benennen und umsetzen (`0x533d10`, `0x537790`, `0x5377d0`, `0x5376d0`, `0x536ad0` ... `0x5361e0`), System-Verwaltung `0x5348c0`/`0x534bc0`, Profiler `0x533fe0`/`0x534a80`/`0x534ab0`/`0x534c10`.
- Layout der Optionsstruktur `0x5b18b0` (0x3c Byte), `0x5317f0` (Registry-Struktur lesen), `0x402f10`/`0x402f70`.
- Wer setzt `0x5b1770` (Start ohne CD)?
