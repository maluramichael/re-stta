# Subsystem Start und Hauptschleife (Nvidia-Stand)

Nachgebaut in `src/re/game/winmain.cpp` und `workdir.cpp`. Im Spiel geprüft am 28.11.2026: Start über `stta.exe` bis ins Hauptmenü. `btlog.log` mit `debuglog` gegen das Original (`-Off game_winmain`) verglichen: zeilengleich bis auf eine Fehlernummer, die auch im Original zufällig ist ("Unrecognized error").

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

   4. CD-Prüfung `cd_check` `0x4012b0`; schlägt sie fehl und ist `0x5b1770` = 0: `cd_missing_message` `0x4013c0`, Ende.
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

Fehler im Original: Ein Ordner mit Punkt im letzten Namen (`STTA v1.1`, `v1.1-dgv`) gilt als Datei mit Endung, das Spiel landet im übergeordneten Ordner und bricht ab. **Behoben im Nachbau** (vorhandener Ordner bleibt vollständig). Beleg 28.11.2026 über eine Verzeichnisverknüpfung `D:\Games\stta\re.stta` auf den Testordner: mit `-Off set_working_directory` beendet sich das Spiel sofort, mit Nachbau Hauptmenü (Screenshots `punkt-original`, `punkt-nachbau` in `~/.claude/screenshots/re-stta/`).

Ein Fehler in der Build-Zeile: Das Original übergibt die Adresse von `0x4042c0` statt ihres Ergebnisses an `%s` (fehlende Klammern im Quelltext, vermutlich). Ohne Folgen, weil das Log dort noch aus ist.

## Offen

- `engine_init` `0x533910`, `game_init` `0x401e70`, `game_frame` `0x402240` (452 Byte, Kern jedes Frames), `game_shutdown` `0x402100`, `engine_shutdown` `0x533aa0` nachbauen.
- `cd_check` `0x4012b0`, `cd_missing_message` `0x4013c0`, Install-Optionen `0x401160`/`0x4011d0`/`0x401240`, `options_read` `0x402f90`, `0x402fe0` (Optionen anwenden?) und Layout der Optionsstruktur `0x5b18b0`.
- Fensterklasse "Starship Troopers" und WndProc (vermutlich in `engine_init`).
- Wer setzt `0x5b1770` (Start ohne CD)?
