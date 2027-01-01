# Subsystem Grundbibliothek: Logger, Pool-Allokator, INI-Leser (Nvidia-Stand)

Umgesetzt in `src/re/game/btlog.cpp`, `heap.h`/`heap.cpp`, `ini.cpp`. Im Spiel geprüft am 28.11.2026: 26 von 26 C++-Fassungen aktiv, Start bis ins Hauptmenü, mit `debuglog` 1358 Logzeilen über unseren Logger. Allokator zusätzlich per Test auf lokalem Puffer (`tests/tests.cpp`). Beleg je Funktion: `uv run --no-project python -I ghidra/dump.py <adresse>`.

## Logger

| Adresse | Name | Was |
|---|---|---|
| `0x5bc1bc` | `g_log_enabled` | 1 = loggen; geschrieben nur in `0x401b10` (Startschalter, vermutlich `debuglog`) |
| `0x5bc1c0` | `g_log_file` | `FILE*` der Original-CRT, nur während eines Schreibvorgangs offen |
| `0x5bc0b8` | `g_log_path` | Pfad `<Exe-Ordner>/btlog.log` |
| `0x531f90` | `log_path` | `GetModuleFileNameA`, `_splitpath`, `_makepath(..., "btlog", "log")` |
| `0x532000` | `log_create` | Datei mit `"w"` anlegen, Kopf schreiben (Windows-Ordner, Rechner, Benutzer, Zeit); einziger Aufrufer `0x401b10` |
| `0x532110` | `log_open_append` | `fopen(pfad, "a")`, bei Fehler MessageBox "Log file error!" |
| `0x532170` | `log_close` | `fflush`, `fclose` |
| `0x5321a0` | `log_write` | öffnen, schreiben, schließen (jede Zeile einzeln, darum langsam, aber absturzsicher) |
| `0x5321d0` | `log_printf` | formatieren (1024 Byte), `log_write` |
| `0x531e00` | `bt_log` | nur bei `g_log_enabled == 1`: formatieren, `OutputDebugStringA`, `log_write`; über 100 Aufrufer |
| `0x531e60` | `bt_message` | nur bei aktivem Log: MessageBox "Debug Message" am Hauptfenster (`0x533af0` liefert `0x5bc83c`), ins Log |
| `0x531f30` | `bt_fatal` | nur bei aktivem Log: loggen, Meldung, CRT-`abort` (`0x54ed94`); ohne Log kehrt sie zurück und das Spiel läuft weiter |

Abweichungen im Referenz-Build:
- Texte gehen als `"%s"` an `fprintf` und an die inneren Aufrufe, das Original reicht den fertigen Text erneut als Format weiter.
- `GetUserNameA` bekommt die richtige Puffergröße. Im Original ist die Größe nicht initialisiert, darum blieb "User Name:" in `btlog.log` immer leer.
- Formatierung über die heutige CRT: NaN erscheint als `-nan(ind)` statt `-1.#IND00` (sichtbar in `[BTPROFILE]`-Zeilen).

## Pool-Allokator

Die Engine verwaltet ihren Speicher in benannten Pools, die beim Start (`0x532870`) aus einem übergeordneten Pool (`0x869f44`) geschnitten werden. Größen laut Code (Standardwert, vermutlich über `0x532850`/`0x532860` aus der Konfiguration anpassbar, nicht verifiziert):

| Global | Poolname | Standardgröße |
|---|---|---:|
| `0x869d3c` `g_main_heap` | `SPW_ObjsMem` | 0xf7f490 (16,2 MB) |
| `0x869d34` | `SPW_SpritesMem` | 500000 |
| `0x869f10` | `SPW_FObjsMem` | 2000000 |
| `0x869d30` | `SPW_BrkPtsMem` | 500000 |
| `0x869d64` | `SPW_FractMem` | 200000 |
| `0x869d48` | `SPW_DObjectMem` | 11000000 |

Freigabe aller Pools beim Ende: `0x532b70`.

Layout (mit `static_assert` in `heap.h`):
- Pool-Kopf, `0x48` Byte: `total`, `self`, `total`, `free` (Kopf der Freiliste), Magie `"#MB_uID"` (nach `heap_reset` `"xxxxxxx"`), Name (`0x30` Byte).
- Blockkopf, `0x10` Byte vor den Nutzdaten: `next` (frei: nächster freier Block; belegt: besitzender Pool), `size` (Vielfaches von 4, Bit 0 belegt, Bit 1 Kennung aus `0x5bc1c8`), `prev` (Freiliste), `prev_block` (physisch vorheriger Block).
- Erster Block bei `+0x48` mit `total - 0x68` Byte, am Poolende ein belegter Abschlussblock der Größe 0.

| Adresse | Name | Was |
|---|---|---|
| `0x532210` | `heap_init(mem, size, name)` | Pool auf 4 Byte ausrichten und anlegen |
| `0x5322c0` | `heap_reset(pool)` | neu anlegen als `"_unused"`, Magie `"xxxxxxx"` |
| `0x532310` | `heap_alloc(pool, size)` | First Fit über die Freiliste; teilt, wenn mehr als ein Kopf übrig bleibt; `nullptr` bei Platzmangel, kein Ausweichen auf andere Pools |
| `0x5323e0` | `heap_alloc_zero` | wie `heap_alloc`, Nutzdaten genullt |
| `0x532420` | `heap_free(p)` | verschmilzt mit freiem Vorgänger und Nachfolger; neuer Freiblock vorn in die Liste; 0 bei `nullptr` oder nicht ausgerichtetem Zeiger |

## INI-Leser

`0x403820` `ini_read_section(pfad, abschnitt, rückruf, ctx, user, max)`: liest `line0`, `line1`, ... per `GetPrivateProfileStringA` (Standardwert `""`) und ruft `rückruf(wert, ctx, user)`, bis dieser 0 liefert. Ist `max != -1`, endet das Lesen außerdem nach mehr als 10 leeren Werten. Zustand in Globals `0x5b1b2c` (max), `0x5b1bac` (leere Werte), `0x5b1ba8` (Zeile). Das Locale-Modul ruft mit `max = -1`, liest also immer genau `line_count` Zeilen. Weitere Aufrufer: `0x51e130`, `0x52b5d0` (noch nicht untersucht).

## Offen

- Pool-Einrichtung `0x532870` (764 Byte, legt außerdem Kamera- und Licht-Objekte an), Konfiguration der Größen `0x532850`/`0x532860`, übergeordneter Pool `0x869f44` und wer ihn anlegt (`0x531b90`?).
- Weitere Aufrufer von `heap_init`: `0x48b720`, `0x48da00`, `0x4efc80`, `0x531b90`.
