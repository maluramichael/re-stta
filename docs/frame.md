# Subsystem Frame: die Phasen von game_frame (Nvidia-Stand)

`game_frame` `0x402240` (eigener Code, `src/re/game/mainloop.cpp`) ruft pro Frame eine feste Folge von Phasen auf, siehe `docs/start-und-schleife.md`. Nachgebaut in `src/re/game/frame.cpp`. Im Spiel geprüft am 28.11.2026: Start, Hauptmenü, sauberes Ende, 92 von 92 Nachbauten aktiv. Beleg: `ghidra/dump.py <adresse>`.

## Objektphasen

Fünf Phasen laufen über die Liste aller Spielobjekte `g_objects` `0x869d58` (angelegt in `heap_pools_init` `0x532870` über `0x53bf10`, Iteration mit `list_first` `0x53c140` / `list_next` `0x53bf90`) und rufen je Objekt eine Funktion. Reihenfolge im Frame:

| Phase | Adresse | je Objekt | Rückgabe |
|---|---|---|---|
| a | `0x536ad0` | `0x536a90` | - |
| b | `0x537040` | `0x537010` | - |
| c | `0x536d20` | `0x536c70` | 1 |
| d | `0x536a50` | `0x536a00` | - |
| (leer) | `0x53f5c0` | | `engine_noop`: ein Byte `ret`, bleibt original (für einen 5-Byte-Sprung zu kurz) |
| e | `0x536b70` | `0x536b10` | - |

Die Phasen laufen nur, wenn `0x5b18a8` = 0 ist. Die Bedeutung der Objektfunktionen ist offen (vermutlich Eingabe, Bewegung, Kollision, KI, Animation; nicht verifiziert).

## Zeit

- `time_update` `0x537790` (am Anfang jedes Frames): `0x869f70` = alter Tickstand, `0x869f54` = `0x531b70()`, Differenz auf eine 64-Bit-Summe (`0x869f4c` lo, `0x869f40` hi, alter lo-Wert in `0x869f58`).
- `frame_time_ms` `0x533f30`: `(int)(0x5bca48 * 1000.0f)`, `0x5bca48` = Dauer des letzten Frames in Sekunden (Startwert 1/30 in `engine_init`).
- `frame_stats_update` `0x533d10` (erste Phase jedes Frames): Profiler-Frame umschalten (`0x534af0` Ende, `0x534ae0` Anfang, beide für System 0), Frame-Zähler `0x5bca58` erhöhen (Kopie in `0x5bc82c`), `timeGetTime` nach `0x5bc310`, Zeit in Sekunden (`* 0.001f`) minus Vorwert `0x5bca54` = `0x5bca48`. Unter 0.001 oder über 1.0 s gilt 0.001. Die letzten drei Dauern liegen reihum in `0x5bc304[3]` (Position `0x5bc820`), ihr Mittel in `0x5bca4c`. Ist seit `0x5bca50` mehr als 1 s vergangen (Dauer in `0x5bc828`): FPS `0x5bc830` = Frames / Dauer, Minimum `0x5bc824` (erst wenn der Periodenzähler `0x5bca5c` vorher über 2 lag), Maximum `0x5bc300`, Frame-Zähler auf 0. Alles in float wie die FPU unter D3D7 (siehe `docs/architektur.md`): Bei Sekundenwerten um 30000 ist ein float-Schritt knapp 2 ms, sehr kurze Frames ergeben 0 und werden auf 0.001 geklemmt. Mit double gerechnet waren die Frame-Zeiten feiner als im Original (Trace am 28.11.2026). Abweichung vom Original seit #4020 (Fehler des Originals, Meldung eines Spielers, Beleg im Test `tests/tests.cpp`): Frame-Dauer und FPS-Periode kommen aus der Differenz der `timeGetTime`-Werte in ms (`src/re/game/frame_time.h`), erst danach wird die kleine Differenz in float-Sekunden gewandelt. Das Original zieht zwei float-Sekundenwerte seit Systemstart ab: Der Schritt eines float beträgt bei 36 h Laufzeit 15,6 ms, bei 9 Tagen 62,5 ms, bei 28,6 Tagen (2,475,292 s) 0,25 s; die Dauer ist dann fast immer 0 (also 0.001, Zeitfaktor 0.033) und alle 250 ms 0.25 (Zeitfaktor 8.3), Welt und Kamera ruckeln. `0x5bca54` und `0x5bca50` werden weiter geschrieben (float seit Systemstart) für Leser im Original; `frame_start_seconds` (`0x533ec0`, Zeitstempel für Eingabe und Zeitzustände) rundete gleich (Mausgeschwindigkeit `1 / (t - vorher)` in `input.cpp`, Ablauf in `list_expire_47a670`, `slots_expire_434a80`) und liefert seit #4021 Sekunden seit dem ersten Frame des Laufs plus 3600 s (`stamp_seconds` in `frame_time.h`): Der Versatz hält die Eigenschaft des Originals, dass ein nie gesetzter Zeitstempel 0 lange zurückliegt; ein float-Schritt ist bei 3600 s 0,24 ms. Beleg, dass nur `frame_stats_update` und `frame_start_seconds` die Zellen `0x5bca54`, `0x5bca50` und `0x5bc310` im Original lesen: Suche nach den Adressbytes in der Exe (nur Treffer bei `0x133a4c` bis `0x133ec4`, das sind diese beiden Funktionen). Ein schwarzes Optionsmenü, das zuerst nach einer Folge davon aussah, lag am fehlenden Fensterfokus im Testaufbau (siehe `docs/eingabe.md`, Testhilfen).
- `set_time_scale(ms)` `0x536630`: `0x869d50 = ms * 0.03333` (also ms / 30), höchstens 10.0; bei 0 unverändert. float-Produkt, gespeichert und mit 10 verglichen. Startwert 1.0 (`heap_pools_init`). Damit hängt die Spielgeschwindigkeit an der Frame-Dauer, bei sehr kurzen Frames wird der Faktor klein (PCGamingWiki: "Spiel läuft bei hoher Bildrate schneller"; Zusammenhang noch nicht geprüft).

## FPU-Steuerwort

Rund um die Render-Phase `0x5361e0`:

- `fpu_set_render_mode(&gesichert)` `0x533f80`: sichert das Steuerwort. Steht es nicht auf "einfache Genauigkeit, alle Ausnahmen maskiert, Runden zum Nächsten", wird es so gesetzt und 1 zurückgegeben.
- `fpu_restore(gesichert)` `0x533fd0`: `fldcw`, nur wenn vorher 1 kam.

## Profiler

- `system_get(i)` `0x533fe0`: `0x5bc314[i]` (`[0]` System "System", `[1]` "DObject system", angelegt in `engine_init`).
- `profile_begin(system, slot)` `0x534a80` / `profile_end` `0x534ab0`: Zeitmesser `system + 0x108 + slot * 0xe0` starten (`0x534930`) bzw. stoppen (`0x534960`). `game_frame` misst Slot 1 (Logik) und Slot 2 (Rendern).
- `profile_checkpoint(format, ...)` `0x534c10` (nachgebaut, `profile.cpp`): Text per `_vsnprintf` (`0x54e45b`, 1 KB Puffer), dann `[BTPROFILE]`-Zeile mit Gesamtzeit seit `0x5bca64` und Zeit seit der letzten Marke `0x5bca6c` (beide in Sekunden) sowie deren Anteil in Prozent; float wie die FPU unter D3D7, ausgegeben als double. Geprüft: Start bis Hauptmenü mit 140 von 140 (die Ausgabe selbst ist im Spiel aus).
- Zeitmesser (nachgebaut in `src/re/game/profile.cpp`, je 0xe0 Byte, Frame-Messer bei `system+0x28`, Slots ab `system+0x108`, Anzahl `system+0x24`): `+0x24` läuft, `+0x28` Ringposition 0..9, `+0x30` zehn TSC-Startwerte, `+0x80` zehn Stoppwerte, `+0xd0` letzte Dauer, `+0xd4` „Mittel“, `+0xd8` Dauer * 100 / TSC-Rate (`0x5bca68`), `+0xdc` Dauer * 100 / Frame-Dauer.
- `profile_start` `0x534930` / `profile_stop` `0x534960`: `rdtsc` in den Ring, Stopp ruft `profile_measure` `0x5349d0` (Differenz, niedriges Wort) und `profile_average` `0x534a20`. Letztere addiert zehnmal dieselbe letzte Dauer und teilt durch 10, der „Mittelwert“ ist also immer die letzte Messung (Originalfehler, nachgebildet).
- `profile_frame_begin` `0x534ae0` startet den Frame-Messer, `profile_frame_end` `0x534af0` stoppt laufende Slots und den Frame-Messer und berechnet für alle `+0xd8`/`+0xdc` (float wie die FPU unter D3D7). Geprüft: Hauptmenü im Hintergrund, 132 von 132; die `[BTPROFILE]`-Ausgabe ist im Spiel aus, die Werte selbst sind darum nicht im Log verglichen.

## Nachrichten und Zeitgeber (nachgebaut, `src/re/game/messages.cpp`)

- `message_queue_flush` `0x537f60` (nach jeder Phase von `game_frame`): Solange die Warteschlange `0x869f20` nicht leer ist (`0x53c1a0`), wird die vorderste Nachricht kopiert, entfernt (`0x53c120`) und mit `message_deliver(ziel, daten, art, a, b)` `0x537db0` zugestellt. Im Original geht `(art, a, b)` als 12-Byte-Struktur per Wert, das ist auf dem Stapel dasselbe wie drei ints. Danach wird der Zähler der Daten (`daten[0]`) verringert, bei 0 werden Puffer (`daten[2]`) und Daten freigegeben. Nachricht: 7 Wörter (2 Listenzeiger, Ziel, Daten, Art, a, b).
- `timers_update` `0x5376d0` (in Profiler-Slot 1): Jeder Zeitgeber der Liste `0x869f2c` wird in eine lokale Liste umgehängt. Pausiert (Flag `+0x18` Bit 3): nichts. Zähler `+0x14` > 1: herunterzählen. Sonst Zähler = Periode `+0x10`, Ereignis 8 an Ziel `+0x8` mit Daten `+0xc` und `(zeitgeber, 0x533ef0())`, ohne Flag Bit 0 (wiederholen) wird der Zeitgeber gelöscht (`0x537560`). Zum Schluss alle zurück in `0x869f2c` (`0x53c1b0`).
- `message_deliver(empfänger, daten, art, a, b)` `0x537db0`: ruft den Handler `empfänger + 0x8` mit `(empfänger, daten, art, a, b)` und gibt dessen Ergebnis zurück. Ist `empfänger + 0x28` gesetzt (gesperrt), kommen nur Art 2 und Arten ab `0x13` durch, sonst 0. Danach werden Daten mit Zähler 0 freigegeben (Puffer `daten[2]`, dann die Daten).
- `timers_ms_update` `0x5377d0` (Phase nach `timers_update`): Zeitgeber in Millisekunden, Liste `0x869f48`, gleicher Aufbau wie oben, `+0x14` ist hier die Restzeit. Vergangene Zeit = niedriges Wort der Gesamtzeit `0x869f4c` minus Stand beim letzten Durchlauf (`0x869f64`, hohes Wort in `0x869f60`). `0x5374a0` liefert die Gesamtzeit mit vertauschten Registern (EAX hoch, EDX niedrig), `0x5374b0` zieht 64 Bit ab; genutzt wird nur das niedrige Wort. Gesperrter Empfänger oder Flag Bit 3: nichts. Restzeit größer als die vergangene Zeit: abziehen. Sonst Ereignis 6 mit `(zeitgeber, gesamtzeit)`; ohne Bit 0 wird der Zeitgeber danach gelöscht, mit Bit 1 wird der Überhang in die nächste Periode mitgenommen (`rest + periode - vergangen`, mindestens 0), sonst Restzeit = Periode.
- Geprüft: automatischer Klick ins Optionsmenü (Übergang über Nachrichten, Tooltip über Zeitgeber), sauberes Ende, 116 von 116 Nachbauten.

## Listen (nachgebaut, `src/re/game/list.h`, `list.cpp`)

Die Engine benutzt für Objekte, Nachrichten und Zeitgeber eine ringförmige, doppelt verkettete Liste. Kopf und Knoten beginnen mit `{next, prev}`, eine leere Liste zeigt auf sich selbst. Die Funktionen vergleichen nur Zeiger und rufen außer `heap_alloc` `0x532310` und `heap_free` `0x532420` nichts auf. Beleg: Disassembly per `ghidra/dump.py`.

| Adresse | Name | Verhalten |
|---|---|---|
| `0x53bf00` | `list_node_data` | Wort bei `+8` |
| `0x53bf10` | `list_create` | 8 Byte aus dem Pool `0x869f34`, leer initialisiert |
| `0x53bf30` / `0x53bf80` | `list_init` / `list_init_unchecked` | Kopf leeren, 1 zurück (erste mit Nullprüfung) |
| `0x53bf50` | `list_free_all` | jeden Knoten freigeben, Abbruch wenn `heap_free` nicht 1 liefert, Kopf leeren |
| `0x53bf90` / `0x53bfb0` | `list_next` / `list_prev` | Nachbar oder 0 am Kopf, 0 bei Nullzeiger |
| `0x53bfe0` | `list_next_wrap` | wie `list_next`, am Ende wieder das erste |
| `0x53c010` | `list_delete` | aushängen und freigeben |
| `0x53c030` | `list_remove` | aushängen, Knoten auf sich selbst, 1 |
| `0x53c050` | `list_insert_sorted` | aufsteigend nach `uint32` bei `+8`, hinter gleiche Schlüssel |
| `0x53c0c0` / `0x53c0e0` | `list_push_front` / `list_push_back` | nach bzw. vor `pos` einhängen (mit dem Kopf: vorn bzw. hinten) |
| `0x53c100` / `0x53c120` | `list_take_first` / `list_pop_front` | ersten aushängen; ohne bzw. mit Freigabe |
| `0x53c140` / `0x53c160` | `list_first` / `list_last` | erster bzw. letzter Knoten oder 0 |
| `0x53c180` / `0x53c1a0` | `list_count` / `list_is_empty` | |
| `0x53c1b0` | `list_append_all(dst, src)` | alle Knoten von `src` hinten an `dst`, `src` leer, gibt `dst` zurück |

`0x53c1f0` direkt dahinter ist eine Rundungsfunktion für float und gehört nicht dazu. Geprüft am 28.11.2026: Hauptmenü und automatischer Klick ins Optionsmenü, 114 von 114 Nachbauten aktiv, sauberes Ende.

## Rendern der Ansichten (nachgebaut, `views_render` `0x5361e0`)

Zwischen `fpu_set_render_mode` und `fpu_restore` läuft `views_render` über die Ansichtenliste `0x869f50`. Je Ansicht:

- `+0x10`, `+0x14` werden am Anfang gelesen und an `view_draw(ansicht + 0x48, 0, 0, a, b, 0, 0)` `0x5363c0` gegeben (im Original steht `(0, 0, a, b)` als 16-Byte-Struktur per Wert auf dem Stapel).
- Flags `+0x3c`: Bit 2 aus, Bit 9 zeichnen, Bit 8 Zeiger weiterschalten.
- Callback-Liste `+0x40`, sortiert nach `+0x8` (`list_insert_sorted`). Knoten: `+0xc` aktiv, `+0x10` Funktion `(ansicht, daten)`, `+0x14` referenzgezählte Daten wie bei den Nachrichten. Callbacks ohne Bit 31 im Schlüssel laufen vor `view_draw`, die übrigen danach. Liefert einer nicht 1, endet die ganze Phase sofort (auch für die folgenden Ansichten).
- Mit Bit 8 rücken die Zeiger `+0x5c` und `+0x60` in der Liste `+0x68` je einen Knoten weiter, nach dem letzten wieder auf den ersten (`list_next_wrap`).

## Offen

- Objektfunktionen `0x536a90`, `0x537010`, `0x536c70`, `0x536a00`, `0x536b10`; Zeitquelle `0x531b70`; Profiler `0x534930`/`0x534960`/`0x534c10`.

## Blattfunktionen zu Zeit, Zeitgebern und Start (nachgebaut, `src/re/game/clock.cpp`, #3167)

Gefunden mit `tools/progress.py --blaetter` (alle Callees schon nachgebaut).

| Adresse | Name | Verhalten |
|---|---|---|
| `0x53f5c0` | `engine_noop` | nur `ret`; Hook überschreibt das Byte und 4 der 15 Füll-NOPs |
| `0x5383d0` | `always_true` | gibt 1 zurück, `engine_init` und `game_init` werten das als Erfolg |
| `0x531b70` | `time_ticks` | `timeGetTime` |
| `0x533ef0` | `time_now` | liefert `0x5bc82c` (für `timers_update`) |
| `0x5374a0` | `time_total_swapped` | aufsummierte Zeit mit vertauschten Hälften: EAX = hohes Wort `0x869f40`, EDX = niedriges `0x869f4c` (`time_update` zählt `0x869f40` beim Überlauf von `0x869f4c` hoch) |
| `0x5374b0` | `time_diff_hi(a.eax, a.edx, b.eax, b.edx)` | b.eax − a.eax, minus 1, wenn b.edx − a.edx ohne Vorzeichen überläuft |
| `0x533f50` | `frame_stats_warmup` | 100-mal `frame_stats_update` |
| `0x534bf0` | `profile_clock_reset` | `0x5bca64` und `0x5bca6c` = `timeGetTime()` |
| `0x534bc0` | `system_set_phase_name(system, i, name)` | `strncpy(system + 0x108 + i * 0xe0, name, 0x20)`; `engine_init` setzt so FSyncs, Anim, PDisplays, DORender |
| `0x537560` | `timer_delete` | 0 ohne Zeitgeber; sonst gehaltene Daten `+0xc` loslassen (Zähler `+0`, Puffer `+8`), dann `list_delete` |

Geprüft am 28.11.2026: `tools/run.py --mission` mit 160 von 160 und mit `--off` der zehn, gleiche Szene bei 95 s.


## Zweite Welle Blattfunktionen (nachgebaut, #3167)

Wieder aus `tools/progress.py --blaetter`, Beleg je Adresse: `ghidra/dump.py <adresse>`. Aufrufer-Zeiger in `init.cpp`, `mainloop.cpp` und `options.cpp` tragen jetzt die neuen Namen.

| Adresse | Name | Datei | Verhalten |
|---|---|---|---|
| `0x4f4130`, `0x4f4150`, `0x52d0b0` | `sound_set_cd_path`, `music_set_cd_path`, `video_set_cd_path` | `cd.cpp` | `strncpy(ziel, pfad, 0x104)` nach `0x5baf3c`, `0x5bb040`, `0x5bb3b0` |
| `0x401e30` | `reinstall_message` | `window.cpp` | MessageBox "Reinstall Required" am Hauptfenster (aus `game_init` und `0x401e50`) |
| `0x402190` | `main_window_destroy` | `window.cpp` | `DestroyWindow`, wenn `IsWindow` (aus `game_shutdown`) |
| `0x403a20` | `main_window_center` | `window.cpp` | Fenster auf Desktopmitte, Flags `0x305` (NOSIZE, darum wirken die halbierten Maße nicht); im Testmodus zusätzlich `SWP_NOACTIVATE` |
| `0x5317f0` | `registry_read_struct(name, data, size)` | `options.cpp` | Binärwert aus `HKLM\software\BTS\Stuff`, 1 bei Erfolg, sonst -1 |
| `0x403a00` | `uuid_equal(a, b)` | `options.cpp` | `UuidCompare(a, b) == 0`; `options_read` prüft so die Kennung `0x55c2f8` am Anfang der Optionen |
| `0x402f10` | `options_defaults` | `options.cpp` | Kennung, `+0x10/+0x18/+0x1c` = 2, `+0x14/+0x20/+0x24` = 1, `+0x28/+0x2c` = 1.0, `+0x30` = 0.3, `+0x34` = 0.8 |
| `0x4f4010` | `sound_close` | `sound.cpp` | bei Ton an (`0x5baf34`): `0x5ba06c` freigeben, `FSOUND_Close` (Sprung über `0x55c290`) |
| `0x4f5620`, `0x4f5770` | `sound_set_volume_plain`, `sound_set_volume_flag4` | `sound.cpp` | Lautstärke auf 0..1 begrenzen (`0x55c324`, `0x55c30c`, NaN ergibt 0) nach `0x5b86d8` bzw. `0x5b86dc`, dann für jeden belegten der 56 Einträge zu `0x4c` Byte ab `0x5cdd60` mit Bit 2 aus bzw. an: `FSOUND_SetVolume(kanal +0, +0x38 * lautstärke)`; alter Wert zurück (float in ST0) |
| `0x4f56a0` | `sound_set_volume_channels` | `sound.cpp` | ebenso nach `0x5b9f64`, für jeden der 30 Kanäle `0x5bae2c` ≥ 0: `FSOUND_SetVolume(kanal, lautstärke * 255)` |
| `0x534800` | `profile_init` | `profile.cpp` | `profile_clock_reset`, `0x5bca68` = `cpu_measure_tsc_rate()`, Log "CPU Speed=%dMHZ", 1 |
| `0x5348c0` | `system_create(count, name)` | `profile.cpp` | `0x108 + count * 0xe0` Byte genullt aus `g_main_heap`, Name (32 Zeichen), `+0x24` = count, `running` von Frame-Messer und Slots auf 0 |
| `0x532b70` | `heap_pools_free` | `heap.cpp` | sechs Pools (`0x869f10`, `0x869d34`, `0x869d3c`, `0x869d30`, `0x869d64`, `0x869d48`) per `heap_reset` leeren, Zeiger nullen |
| `0x5381c0` | `input_dispatch(to, kind, a, b)` | `messages.cpp` | `message_deliver(to, nullptr, kind, a, b)`, rund 650 Aufrufer |
| `0x402480` | `precache_non_terrain` | `init.cpp` | nur zwei Log-Zeilen um eine leere Zeitmessung, 1 |

Welche Lautstärkegruppe Effekte, Musik oder Sprache ist, ist nicht verifiziert (Vermutung nach den Standardwerten: `+0x2c` Effekte, `+0x30` Musik, `+0x34` Sprache). Nicht genommen: `crt_srand`, `0x54e29a` und `0x54d710` (`strstr`) gehören zur CRT der Exe.

Geprüft am 28.11.2026: `tools/run.py --mission` mit 179 Ersetzungen und mit `--off` der 18 (161), gleiche Szene bei 95 s; `tools/check_hooks.py` passt.

## Triviale Zugriffsfunktionen (nachgebaut, `src/re/game/accessors.cpp`, #3167)

Die Blattliste besteht ohne nachgebaute Aufrufer zu einem großen Teil aus Einzeilern. 51 davon sind per Bytemuster aus der Funktionsliste erzeugt: 47 Getter (`mov eax, [global]; ret`, 6 Byte), 2 Setter (`mov eax, [esp+4]; mov [global], eax; ret`), eine leere Funktion `0x4c9850` und `return 0` in `0x53f4f0`. Jeder Hook prüft alle Bytes der Funktion. Namen nach dem Global (`<global>_get`, Name aus `symbols/` oder dem Code, sonst `global_<adresse>`). Ausgelassen: `0x558e5d` (`xor eax, eax; ret` ohne Füll-NOPs, der 5-Byte-Sprung würde die Folgefunktion überschreiben) und CRT-Funktionen.

Dazu von Hand `global_5b1b24_release` `0x402d10` (aus `game_shutdown`): ist `0x5b1b24` gesetzt, `input_dispatch(0x5b1b24, 2, 0, 0)` und Zeiger nullen. Art 2 stellt `message_deliver` als einzige auch gesperrten Empfängern zu (vermutlich Zerstören, nicht verifiziert).

Geprüft am 28.11.2026: `tools/check_hooks.py` passt, `tools/run.py --mission` mit 231 Ersetzungen, gleiche Szene bei 95 s.

## Kleine Funktionen ohne nachgebaute Aufrufer (nachgebaut, `src/re/game/small.cpp`, #3168)

83 Funktionen bis 16 Byte aus `tools/progress.py --blaetter`, je Hook mit den ersten Bytes geprüft. Gruppen:

| Gruppe | Beispiele | Verhalten |
|---|---|---|
| Adressen und Tabellen | `global_5b7e90_addr` `0x4efff0`, `unit_type_entry` `0x49b770` | `mov eax, imm32`; Basis + i * 20, 24 oder 32 Byte (`0x58e9f0`: Einheitentypen, erster Eintrag "ST_UNIT_TYPE_AMMO_ENERGY_CELL") |
| float-Globals | `fps_get` `0x533ea0`, `frame_seconds_get` `0x533f00`, `volume_plain_get` `0x4f5600`, `frame_rate_avg` `0x533f20` | `fld [g]`; `frame_rate_avg` = 1.0 / `0x5bca4c` |
| Globals ändern | `quit_request` `0x533f60`, `global_56b618_next` `0x497380`, acht `*_exchange` | `0x5bc834` = 1; Zähler nachher erhöhen; neuen Wert setzen, alten zurück |
| Felder | `receiver_block` `0x538300`, `receiver_unblock` `0x538310`, `*_reset`, `*_or_zero` | Sperrzähler `+0x28` der Empfänger (siehe `message_deliver`) hoch bzw. bis 0 herunter; Felder auf -1, 1, 1.0 setzen oder lesen |
| Weiterleitungen | `list_*_xxxxxx`, `heap_free_*`, `bt_malloc` `0x531de0`, `workdir_restore` `0x533d00`, `main_window_capture` `0x533b30` | rufen `list_init`, `list_remove`, `heap_free`, `malloc` der Exe-CRT, `set_working_directory(0x5bc944)`, `SetCapture` |
| x87-Mathematik | `fpu_cos` `0x53c9d0`, `fpu_sin` `0x53c9e0`, `fpu_tan` `0x53c5b0`, `fpu_atan` `0x53c5a0`, `fpu_atan2` `0x53c590`, `float_to_int` `0x53e5e0` | als naked-Funktionen mit denselben FPU-Befehlen, weil `sinf`/`cosf` unter SSE auf das letzte Bit anders runden |

Ausgelassen: CRT (`0x54d000` aufwärts), `0x54cc50` (springt aus der Funktion heraus nach `0x54cc59`).

Geprüft am 28.11.2026: `tools/check_hooks.py` passt, `tools/run.py --mission` mit 314 Ersetzungen und mit `--off` der 83 (231). Bei 95 s gleiche Lage und Kamera; im ersten Lauf mit allen stand der Trooper in einer Leerlauf-Pose, im zweiten Lauf wie in der Gegenprobe (Leerlauf-Animationen laufen nicht in jedem Lauf gleich).

Zweite Runde (17 bis 23 Byte, ebenfalls `small.cpp`, #3168): 45 Funktionen derselben Art, dazu `locale_text_1b1/1a7/1bc/1c6` (`locale_get_string_offset` mit fester Basis), `driver_unload` `0x531b50` (`FreeLibrary`, 1), `sound_buffer_get` `0x4f4f20` (`0x5ba06c` nur bei Ton an), `sound_set_window` `0x4f57f0` (`FSOUND_SetHWND` mit dem Hauptfenster), `sound_memory_stats` `0x4f5880` (`FSOUND_Memory_GetStats`), `main_window_has_capture` `0x533b40`, `highest_bit` `0x49b7b0` (Index des höchsten Bits, -1 für 0), `vec4_negate` `0x53cf90`, `receiver_block_1`/`receiver_unblock_1` (`0x538350`, `0x5383a0`, immer 1), `global_5b851c_prev` `0x4f1580` und `global_5b851c_below_limit` `0x4f15a0` (Gegenstück zu `global_5b851c_next`, Grenze `0x5b8520`).

Geprüft am 29.11.2026: `tools/check_hooks.py` passt, `tools/run.py --mission` mit 359 Ersetzungen und mit `--off` der 45 (314), gleiche Szene bei 95 s.

Dritte Runde (24 bis 27 Byte, `small.cpp`, #3168): 63 Funktionen.

| Gruppe | Beispiele | Verhalten |
|---|---|---|
| Nachrichten | `send_11a_49ad60` (237 Aufrufer), `send_122_49ab00`, `send_1314_4a4300`, 17 insgesamt | `input_dispatch(ziel, code, arg, 0)`; Ziel aus `global_5b7ec4_get`, `global_5b7f08_get`, `global_5b7e88_get`, `0x5b1c28`, `p->+0x28` oder erstem Argument |
| Missionsereignisse | `c2m6_end_volcano` `0x4ba180`, `c3m4_end_consort_battle` `0x4df2d0`, `c3m5_init_event_icons` `0x4e17f0`, `c1m1d_init_event_icons` `0x4ec430` | `bt_log` mit dem Text aus der Exe, dann Flag-Bit löschen bzw. Feld auf -1 |
| Tabellen | `table_entry_4aeb50` ff. (fünf), `sample_entry` `0x4f4850`, `table_5bb148_int`/`_float` `0x4febf0`/`0x4fec10`, `stack64_pop_53c8d0` | p + 4 * (13 i + k); `0x5cdd60` + 76 i; 43 Einträge ab `0x5bb148`, außerhalb 0 bzw. `g_volume_min` |
| Objekt in `0x5b7f08` | `obj_5b7f08_field30` `0x4a7250`, `obj_5b7f08_set3058`, `_set305c`, `_clear1d14` | `(g->2c)->8`, nur wenn das Objekt existiert |
| Sonstiges | `frame_seconds_capped` `0x47bd30`, `renderer_call_104` `0x5284e0`, `dlg_set_text_433`/`dlg_get_text_433`, `strlen_or_0` `0x5454d0`, `bit_mask_53c5c0` | `frame_seconds_avg` nach oben begrenzt auf `0x55c77c`; Renderer-Eintrag `+0x104` mit `display_get`; Dialogfeld `0x433` mit `p+0x44` |

Geprüft am 29.11.2026: `tools/check_hooks.py` passt, `tools/run.py --mission` mit 421 Ersetzungen und mit `--off` der 63 (358), gleiche Szene bei 95 s.

## Blätter in Wellen (nachgebaut, `src/re/game/text_XX.cpp`, #3168, #3170)

Ab der vierten Runde liegen die Nachbauten nach Adressbereich: `text_XX.cpp` enthält die Funktionen aus `0xXX0000` bis `0xXXffff`. Die Übersetzungseinheiten des Originals liegen im `.text` zusammenhängend, ein 64-KB-Block fasst also benachbarte Quelldateien zusammen; Subsystemdateien (`renderer.cpp`, `objects.cpp` ...) bleiben für Funktionen, deren Zweck belegt ist. Namen tragen die Adresse als Suffix, solange die Bedeutung nur aus Aufrufern und Konstanten erschlossen ist (`send_b14_via_5b7f00_4f5980`, `c1m1d_halt_mission_4ecbd0`).

Vorgehen je Welle: Kandidaten aus `tools/progress.py --blaetter 1000` nach Größe, ein `ghidra/dump.py`-Lauf, Aufteilung nach Block auf mehrere Schreiber (`work/split_dump.py`, nicht eingecheckt), dann zentral Build, `re_tests`, `tools/check_hooks.py`, `tools/run.py --mission` und Gegenprobe mit `--off` der ganzen Welle.

Regeln, die beim Nachbau aus der Disassembly gelten: Rückgabe ist, was beim `RET` in EAX bzw. ST0 steht, auch wo Ghidra `void` zeigt (Ergebnis des letzten Calls, durchgereichter Parameter). Rechnungen auf dem x87-Stapel mit Zwischenergebnis in erweiterter Genauigkeit (Skalarprodukte, `FSQRT`, `__ftol`) als naked-Funktionen mit denselben Befehlen. NaN-Verhalten folgt dem `TEST AH,...`-Muster des Originals. Weiterreichungen, bei denen ein Parameter als zusätzliches Stapelargument liegen bleibt (`set_flag1000_4ea8e0` gibt `param_3` an `send_1713_530c70` weiter), sind so übernommen.

| Welle | Größe | Funktionen | Geprüft (29.11.2026) |
|---|---|---|---|
| 4 | 28 bis 40 Byte | 160 | `-Mission` 581 ersetzt, `-Off` der Welle 421, gleiche Szene bei 95 s |
| 5 | 41 bis 64 Byte | 182 | `-Mission` 763 ersetzt, `-Off` der Welle 581, gleiche Szene bei 95 s |
| 6 | 65 bis 100 Byte | 177 | `-Mission` 940 ersetzt, `-Off` der Welle 763, gleiche Szene bei 95 s |
| 7 bis 9 | 101 bis 300 Byte | 844 | `-Mission` 1784 ersetzt, `-Off` der Wellen 940, siehe unten |
| 10 und 11 | 301 bis 600 Byte und neue Blätter | 342 | nur Build, `re_tests`, `check_hooks.py`; Spieltest offen (Bildschirm gesperrt, siehe unten) |
| 12 (CRT) | CRT-Blätter ab 0x54d000 | 61 von 87 | wie 10 und 11; ausgelassen: Startcode, SEH, `_chkstk`, Heap-Interna, Fragmente |
| 13 | bis 800 Byte | 180 | wie 10 und 11 |
| 14 | die 440 kleinsten offenen, auch Nicht-Blätter (Aufgerufene über `re::orig`) | 437 | wie 10 und 11 |
| 15 | bis 738 Byte, davon 127 CRT | 295 | wie 10 und 11 (30.11.2026, Bildschirm weiter gesperrt) |
| 16 | bis 990 Byte | 92 | wie 10 und 11 |
| 17 | bis 1382 Byte | 58 | wie 10 und 11 |
| 18 | bis 1880 Byte, dazu `crt_output_54f65f` (printf-Kern) | 28 | wie 10 und 11 |
| 19 | bis 2946 Byte, dazu `crt_input_54fe69` (scanf-Kern) | 17 | wie 10 und 11 |
| 20 | die 21 größten (bis 7753 Byte), naked asm 1:1 | 21 | wie 10 und 11, je Funktion Befehlsvergleich gegen die Exe |
| 21 | die bisher ausgelassenen (Sprungtabellen, Epiloge, x87-Ketten) | 26 von 67 | wie 20 |
| 22 | CRT mit Function-ID-Namen | 42 von 49 | wie 20 |

Ab Welle 15 liegt der zweite Teil eines 64-KB-Blocks, der auf zwei Schreiber fällt, in `text_XX_w15N.cpp` bzw. `crt_XX_w15N.cpp` (Welle 16: `_w161` ...), damit nie zwei Schreiber dieselbe Datei bearbeiten.

Ab Welle 18 sind große, x87-lastige Funktionen naked asm 1:1 aus dem Listing: per Skript übersetzt (Calls als `mov eax, imm; call eax` bzw. über den `re::orig`-Zeiger, Sprungtabellen als `cmp/je`-Kette mit den Zielen aus den Exe-Bytes, Bytetabellen weiter aus der Exe gelesen), dann mit `cl /c` übersetzt und per `dumpbin` Befehl für Befehl gegen die Exe verglichen. Erlaubte Abweichungen: DS-Präfix 0x3E vor absoluten Adressen, Kodierung der Calls, Sprunglängen bei gleichem Ziel. Wo `cl` einen Befehl anders kodiert (`test ebp, eax` als `85 e8` statt `85 c5`), steht `_emit` mit den Originalbytes. Eine Ablaufprüfung je Call stellt sicher, dass danach weder ECX/EDX noch Flags vor dem Schreiben gelesen werden und die x87-Stapeltiefe stimmt. `__ftol` (0x54dd50) wird von solchen Funktionen mit bis zu sechs belegten x87-Registern gerufen und ist darum selbst naked asm mit den Originalbefehlen. Werkzeuge: `work/asm/`, Anleitung `work/brief_asm.md` (nicht eingecheckt).

Die CRT-Nachbauten liegen in `crt_54.cpp` (ab 0x54d000), `crt_55a.cpp`, `crt_55b.cpp` und `crt_55c.cpp`, geschrieben nur aus der Disassembly (kein CRT-Quelltext übernommen).

Spieltest bei gesperrtem Bildschirm: Ist die Arbeitsstation gesperrt (`LogonUI` läuft, `OpenInputDesktop` scheitert), legt das Spiel sein Fenster an, kann es aber nie sichtbar machen; `run.py` meldet "kein Spielfenster", auch mit `--original`. Das ist kein Fehler im Nachbau.

Ab Welle 7 tauchen neue Blätter auf, deren Aufgerufene erst in den Wellen davor nachgebaut wurden (Aufrufer wie `0x51aa30`, die 28 bis 40 gleichartige Registrierfunktionen rufen). Größter Block: 0x50 (64 Kandidaten), darum zweigeteilt in `text_50.cpp` (0x500000 bis 0x507fff) und `text_50b.cpp` (0x508000 bis 0x50ffff).

Fehler, die erst im Spiel sichtbar wurden, gefunden per Halbierung der `-Off`-Liste (`work/bisect_*.sh`, nicht eingecheckt):

- `tess_link_create_53e5f0` (0x53e5f0): Zugriffsverletzung beim Missionsstart. Das Original überschreibt den Stapelplatz des ersten Arguments mit `p+0x120` (`MOV [ESP+0x1c],EAX` nach zwei Pushes) und liest danach `[ESP+0x1c]` nach dem Abbau als drittes Argument `b` für `node+0xc`. Der erste Nachbau schrieb `p+0x120` nach `node+0xc`.

Fehler in früheren Nachbauten, beim Lesen der Disassembly in den Wellen 15 bis 21 gefunden (noch ohne Spieltest):

- `crt_fn_552158` (0x552158): Die acos/asin-Hüllen 0x54e1c0 und 0x54e390 springen danach in die Kerne 0x54e1dd/0x54e3ad, deren erster Sprung (`JZ` nach `PUSH EDX`, `FSTCW`) das ZF aus dem `CMP EAX,0x7ff00000` in 0x552158 auswertet (gesetzt bei NaN oder Unendlich). Der C++-Nachbau garantierte dieses Flag nicht; jetzt naked asm.
- `dx_error_string_55a9e0` (0x55a9e0): endet mit `RET 0xC`, der Original-Aufrufer `dierr_string` (0x54ce2f) räumt den Stapel nicht ab. Der nachgebaute `dierr_string` rief die Funktion als `__cdecl` und hätte bei jedem DirectInput-Fehler den Stapel um 12 Byte verschoben; jetzt `__stdcall`.

## Welle X: der Rest, der per Hook original blieb (30.11.2026, #3174)

Bis Welle 22 blieben 57 Funktionen bewusst Originalcode: Startcode und Programmende, SEH und Unwinding, `_chkstk`, Small-Block-Heap samt Kern von malloc/free und `realloc`, ein 3-Byte-Fragment. Seit Welle X sind auch sie eigener Code. Damit war jede Funktion ersetzt, die Ghidra kannte (3439). Die Liste war aber unvollständig, siehe unten. Dateien `src/re/game/crt_rest_0.cpp` bis `crt_rest_4.cpp`.

Warum die alten Gründe nicht mehr gelten:

- **Zeitpunkt:** `stta.exe` schreibt am Einsprungpunkt zuerst die Originalbytes zurück und lädt dann `stta-re.dll` (`src/launcher/launcher.cpp`). Alle Hooks stehen, bevor irgendein Startcode der Exe läuft: kein Heap-Block im Umlauf, keine Datei offen, kein SEH-Rahmen gesetzt. Auch `entry` (0x54eb3a) ist damit per Hook ersetzbar; vorher hat der Stub den Hook beim Zurückschreiben überschrieben.
- **1:1 naked asm:** Jede der 56 Funktionen ist Befehl für Befehl aus dem Listing übernommen und per `verify2.py`, `flow.py` und `calls.py` gegen die Exe geprüft. Kein Compiler-Prolog, kein zusätzlicher Stapelrahmen: `_chkstk` verändert ESP wie das Original, Unwinder und Handler stehen in derselben SEH-Kette, der Heap arbeitet auf denselben Datenstrukturen und Globals. Nicht auf unsere eigene Laufzeit umgeleitet, weil Heap, Dateitabelle, errno und Locale der Exe-CRT von den übrigen Nachbauten weiter benutzt werden.
- **SEH-Rahmen:** Handler (`_except_handler3` 0x554460) und Scope-Tabellen (z.B. 0x55ca30 in `entry`, 0x55cba8 in 0x55323b) bleiben Exe-Adressen. Filter- und `__except`-Blöcke laufen im Original und setzen hinter den Hook-Bytes im Originalcode fort; das geht, weil der Nachbau denselben Rahmen aufbaut. `RtlUnwind` bekommt als Ziel weiter die Exe-Adresse 0x554380 (`__global_unwind2`), der Epilog dort ist bytegleich.
- **Sprünge in die Hook-Bytes:** Für jede Funktion ist die ganze Exe nach Sprüngen, Calls und absoluten Werten auf +1 bis +4 durchsucht. Kein echter Treffer, alle Funde lagen mitten in anderen Befehlen.
- **Fragment 0x558e5d** (`XOR EAX,EAX` / `RET`, direkt dahinter beginnt 0x558e60): Der einzige Aufrufer 0x557b5e ist nachgebaut und ruft den Nachbau direkt. `RE_HOOK` mit weniger als 5 Byte prüft nur die Bytes und patcht nicht (`src/re/hook.cpp`); `check_hooks.py` erlaubt das nur, wenn die Bytes die ganze Funktion abdecken.

**Nachtrag 30.11.2026: 469 Funktionen fehlten in der Ghidra-Liste.** Die 3439 Funktionen deckten nur 818.886 von 1.420.460 Byte `.text` ab. Die Bestandsaufnahme zu #3175 (`work/x_inventory.txt`, Hülle aller Rückrufe per Ghidra-Skript) fand 469 weitere Funktionen mit rund 546 KB, die Ghidra nie angelegt hat, weil sie nur als Direktwert im Code vorkommen: Rückrufe für `table_entry_call`, `list_foreach_*`, `event_insert_*`, DLGPROCs, `ini_read_section`, dazu CRT-Teile wie `_except_handler3` (0x554460) und `__initstdio` (0x555abc). Sie liefen die ganze Zeit im Original, aufgerufen aus nachgebautem Code. Ihre Anfänge stehen in `symbols/nvidia-StarshipTroopers-entries.txt`, `ghidra/CreateFunctions.java` legt sie beim Import an. Neuer Stand laut `tools/progress.py`: 3439 von 3908 Funktionen, 60 % der Byte. Außerdem laufen weiter Originalbytes, wo Scope-Tabellen, Rücksprungziele oder Datentabellen im Codeabschnitt hinzeigen (Schritt 1 des Plans in `docs/architektur.md`).

Offen: Spieltest (Build-Rechner war gesperrt) und Gegenprobe mit `-Off` der neuen Namen. Die Exe läuft weiter im Prozess der Original-Exe; Globals, Tabellen und Ressourcen übernimmt erst #3175.

## Welle 23: die ersten 294 der fehlenden Funktionen (30.11.2026, #3170, #3174)

294 der 467 Funktionen, die in der Ghidra-Liste fehlten, sind nachgebaut: 141 kleine Rückrufe bis 100 Byte (`text_w23_1.cpp`), 132 größere Rückrufe, Nachrichtenempfänger der Missionsskripte und Zeichenrückrufe (`text_w23_2.cpp` bis `text_w23_7.cpp`, meist naked asm 1:1, Sprungtabellen als cmp/je-Ketten), 21 CRT-Funktionen (`crt_w23.cpp`: `_except_handler3` 0x554460, `__initstdio` 0x555abc, `__except`-Blöcke mit eigener Kopie des Rests ihrer Elternfunktion, x87-Hilfen mit Registerkonvention). Stand laut `tools/progress.py`: 3733 von 3906 Funktionen, 65 % der Byte.

Weggelassen, mit Grund:
- 0x4038f0: springt mit EDX als Registerargument in 0x4038fc (schon nachgebaut).
- 0x54d7bb (1 Byte, `RET`), sechs `__except`-Filter mit 4 Byte (`push 1 / pop eax / ret`: 0x55334b, 0x5533ff, 0x55364d, 0x559386, 0x5593f5, 0x55bc79): kürzer als ein JMP, direkt dahinter beginnt der nächste Block. Nur über Scope-Tabellen erreichbar; ein Fragment-Hook wie bei 0x558e5d hilft hier nicht, weil kein nachgebauter Aufrufer den Nachbau direkt ruft.
- 0x551fdd: die x87-Tabelle 0x5ad790 zeigt auf +2. 0x55bc7d: `jmp 0x55bc80` aus 0x55bc3c trifft +3.
- 0x559970 und 0x5599e0 sind Daten (DirectInput-Formate), keine Funktionen; aus `symbols/nvidia-StarshipTroopers-entries.txt` entfernt.

Geprüft: Build, `re_tests`, `check_hooks.py`, `work/check_retn.py`, Missionslauf (Wegmarke bei 95 s) und Gegenprobe mit den 294 Namen aus.

Grenze der Prüfung: Der Missionslauf deckt Hauptmenü, Training und die ersten Sekunden des Einsatzes ab. Funktionen aus Kampagnenmissionen (`c1m1d_*`, `c3m5_*`), Sound-Lautstärke oder Mehrspieler laufen dabei nicht; für sie belegt nur `check_hooks.py` die Adresse und der Nachbau die Bytes.

## Welle 24: die übrigen 163 großen Rückrufe (30.11.2026, #3170)

Die restlichen 163 Funktionen aus der Liste der fehlenden (806 bis 13130 Byte, zusammen rund 474 KB, meist Nachrichtenfunktionen von Tabelleneinträgen) sind als naked asm 1:1 nachgebaut, in `text_w24_1.cpp` bis `text_w24_12.cpp`. Diesmal im Stapel statt je Funktion: `work/asm24/batch.py` (Listing je Funktion, Callee-Namen aus `src/re/game`) und `work/asm24/emit.py` (Dateien schreiben, prüfen). Namen: `entry_<id>_message_<adresse>`, wenn die Fundstelle im Code die Funktion als Tabelleneintrag `<id>` registriert, sonst ein schon vorhandener Name oder `fn_<adresse>`. Der Kommentar je Funktion nennt Fundstelle, Aufgerufene, Texte und die Zahl der Sprungtabellen.

Ghidra hatte in drei Funktionen Code ausgelassen (Ziele von Sprungtabellen in 0x465cd0 und 0x454b10, Code hinter einem Call in 0x454b10, dort zusätzlich ein falsch ausgerichteter Befehl der Analyse bei 0x454c5b). `ghidra/Disassemble.java` disassembliert solche Stellen und nimmt sie in den Funktionsrumpf auf, Aufruf mit Adressen oder Bereichen (`0x454c52-0x454c6e` leert vorher).

Je Funktion geprüft: `verify3.py` (Befehl für Befehl gegen die Exe, alle Sprungtabelleneinträge), `flow2.py` (ECX/EDX/Flags nach Calls, FPU-Tiefe), `calls.py` (jeder Call auf das Symbol der richtigen Adresse), Sprünge von außen auf +1 bis +4 (keine). 163 von 163 ohne Befund. Dafür nachgezogen: `test r,r` mit vertauschten Operanden (MSVC kodiert das ModRM umgekehrt), Stringbefehle (`repne scasb`, `movsw`), Grenze einer Sprungtabelle in EBX (0x40e1c0, 0x410cf0: `MOV EBX,0x5`), float-Rückgaben aller Aufgerufenen aus den Signaturen im Repo, ST-Argumente von `__ftol`, `_CIpow`, `asin` und `acos` (alle selbst naked 1:1), `MUL` schreibt EDX, `PUSH ECX` als Platz für `FSTP double`.

Geprüft im Spiel: Missionslauf mit 3895 von 3896 ersetzten Hooks (Wegmarke bei 95 s, sauberes Ende, keine FEHLER) und Gegenprobe mit den 163 neuen Namen aus (dieselbe Szene). Stand laut `tools/progress.py`: 3896 von 3906 Funktionen, 99,99 % der Byte. Grenze wie bei Welle 23: Die meisten dieser Rückrufe gehören zu Kampagnenmissionen und laufen im Missionslauf nicht; für sie belegen nur Bytevergleich und `check_hooks.py` den Nachbau.

Die zehn Stücke aus Welle 23 folgen in Welle 25.

## Welle 25: die letzten zehn Stücke, Zeiger statt JMP (30.11.2026, #3170, #3174)

Damit ist jede Funktion der Exe eigener Code: 3906 von 3906 laut `tools/progress.py`. Die zehn Stücke, die Welle 23 mit Grund ausgelassen hatte, stehen in `crt_w25.cpp`, 0x4038f0 in `text_40.cpp`. Alle Rümpfe sind per dumpbin Byte für Byte gegen die Exe verglichen. Abweichend sind nur die zwei Weitersprünge (0x4038f0 nach `path_append_4038fc`, 0x551fdd nach dem Eingang +2) und der Aufruf von `crt_abort` über den Zeiger.

Neu ist `RE_REDIRECT(zeiger, funktion, alter_wert, owner)` (`src/re/re.h`, `src/re/hook.cpp`): Ein Zeiger in einer Datentabelle wird beim Laden auf den Nachbau umgebogen, aber nur, wenn er noch den Originalwert hat. Er geht per `STTA_RE_OFF` mit dem `RE_HOOK` namens owner aus. Im Log steht dann "umgeleitet Zeiger ...". Das ist für Stücke gedacht, die kein JMP ersetzen kann. Die Fundstellen hat eine Suche über die ganze Exe ergeben (alle 4-Byte-Werte und rel8/rel32-Sprünge auf +0 bis +4, `work/asm24/refs10.py`):

| Stück | Art | Verweise | Lösung |
|---|---|---|---|
| 0x4038f0 | 12 Byte, springt mit EDX in 0x4038fc | nur Direktwert | JMP-Hook, naked mit `jmp path_append_4038fc` (naked, liest EDX) |
| 0x54d7bb | `ret` (1 Byte) | `.data` 0x5ad74c, 0x5ad750 | Fragment-Hook, beide Zeiger umgebogen |
| 0x55334b, 0x5533ff, 0x55364d, 0x559386, 0x5593f5, 0x55bc79 | `__except`-Filter `push 1 / pop eax / ret` | je ein Filterfeld einer Scope-Tabelle in `.rdata` (0x55cbac, 0x55cbb8, 0x55cbc4, 0x55d03c, 0x55d048, 0x55e950) | Fragment-Hook, Filterfeld umgebogen |
| 0x551fdd | x87-Hilfe mit zwei Eingängen | `.data` +0: 0x5ad7b0, 0x5ad7b4, 0x5ad7bc; +2: 0x5ad798, 0x5ad7a8, 0x5ad7c8 | JMP-Hook auf +0, alle sechs Zeiger umgebogen (+2 auf `crt_fp_round_add_noswap_551fdf`) |
| 0x55bc7d | `__except`-Handler von `crt_terminate_55bc3c` | Scope-Tabelle 0x55e954, `jmp short` aus 0x55bc77 auf +3 | JMP-Hook. Der Sprung auf +3 kommt nur aus dem Original von `crt_terminate_55bc3c`, dessen Nachbau eine eigene Kopie ab 0x55bc80 hat |

Der Scan-Treffer auf 0x559386+1 (0x5593a9) liegt mitten in einem PUSH, er ist kein Sprung. Wer `crt_terminate_55bc3c` per `STTA_RE_OFF` ausschaltet, muss `crt_terminate_handler_55bc7d` mit ausschalten.

Geprüft: Build, `re_tests`, `check_hooks.py`, `work/check_retn.py`, Missionslauf mit 3898 JMP-Hooks, acht geprüften Fragmenten und 18 umgeleiteten Zeigern (Wegmarke 95 s, keine FEHLER), Gegenprobe mit den zehn Namen aus (dieselbe Szene). Grenze: Filter und Handler laufen nur bei einer Ausnahme, die x87-Hilfe nur bei einer Gleitkomma-Ausnahme. Für sie belegen Bytevergleich und die Prüfung der Zeiger beim Laden den Nachbau, nicht der Spieltest.

## Welle 26: Wo läuft noch Originalcode? (30.11.2026, #3170, #3174)

Nach Welle 25 hatte jede Funktion aus Ghidras Liste einen Nachbau. Offen war, ob trotzdem noch Bytes der Exe ausgeführt werden: über Code, den Ghidra keiner Funktion zugeordnet hat, über Tabellen in `.data`/`.rdata`, die mitten in Rümpfe zeigen, oder über Direktwerte im Nachbau. Vier Prüfungen:

- `work/gaps.py`, `work/gaps2.py`: Code in `.text` außerhalb jedes Ghidra-Rumpfs (rund 3,6 KB, siehe unten).
- `work/srcrefs.py`: jeder Direktwert im Nachbau (`src/re`, `.cpp` und `.h`), der auf `.text` zeigt und kein RE_HOOK-Eingang ist. Übrig bleiben nur Bytetabellen der Sprungtabellen-Ersatzketten (Lesen, kein Code), zwei Zahlen (`0x402000` in einem Deskriptor, `0x420000` als Größe) und `push 0x554380` (siehe unten).
- `work/seh.py`: alle Scope-Tabellen der Exe (`push tabelle` vor `push 0x554460` = `_except_handler3`, genau fünf: 0x55ca30, 0x55cba8, 0x55cbc0, 0x55d038, 0x55e940), jeder Filter und Handler muss RE_HOOK-Eingang oder umgebogen sein. Ergebnis: 0 offen.
- Die beiden Verteiler mit `jmp dword ptr [ebx]` (`__trandisp1`, `__trandisp2`, `crt_55a.cpp`) springen über die Tabellen 0x5ad770, 0x5ad780, 0x5ad7d0: alle Einträge 0x5ad790 bis 0x5ad7cc sind Hook-Eingänge oder seit Welle 25 umgebogen. `work/reach.py` (alle 4-Byte-Werte außerhalb `.text`) taugt nur als Grobsuche: auch auf Befehlsanfänge beschränkt bleiben 373 Zufallstreffer (ASCII, runde Zahlen wie 0x430000).

Gefunden und behoben:

| Stelle | Problem | Lösung |
|---|---|---|
| `crt_54.cpp`, Kerne von acos/asin (0x54e1dd, 0x54e3ad) | `push 0x55216e; ret` in den gemeinsamen Epilog, ein Stück von 0x54e3ad ohne Hook | Epilog (5 Befehle) in beiden Kernen als Kopie |
| `crt_55a.cpp`, `crt_two_arg_error_handling_552070` | `push 0x552090; ret` mitten in den Rumpf von 0x552087 | gemeinsamer Körper 0x552090 bis 0x5520c2 als Kopie |
| Scope-Tabelle 0x55ca30, Filter 0x55ca34 | zeigte auf 0x54ec11 im Rumpf von `crt_entry_54eb3a` | `crt_entry_filter_54ec11` (`crt_w25.cpp`), Zeiger umgebogen |
| Scope-Tabelle 0x55e940, Handler 0x55e948 | zeigte auf 0x55bc8d (`jmp abort`) im Rumpf von 0x55bc7d | `crt_terminate_finally_55bc8d`, Zeiger umgebogen |

`push 0x554380` in `crt_rest_2.cpp` (globales Abwickeln) ist der TargetIp-Parameter von `RtlUnwind`. Auf x86 wird er nicht benutzt: In Wine (`dlls/ntdll/signal_i386.c`, `__regs_RtlUnwind`) kommt `targetIp` im Rumpf nicht vor, die Funktion endet mit `NtContinue` auf dem beim Aufruf eingefangenen Kontext, also hinter dem `call` im Nachbau.

Die Code-Lücken außerhalb der Ghidra-Rümpfe:

- Spielcode 0x420c6e bis 0x420ce5: Ziele der Sprungtabelle 0x4212bc in `unit_anim_event_cb_420a00`. Der Nachbau hat sie schon (Label `L_420c6e`, `text_42.cpp`).
- Spielcode 0x444971 bis 0x444a50: die letzten vier Einträge der dritten Liste in `fn_444590`. Ghidras Rumpf endet bei 0x444970, der Nachbau (`text_44.cpp`) enthält sie.
- 0x54ec52 (`pop ecx; pop ecx; ret`) und 0x54ec78 (`ret`): Reste hinter dem nicht zurückkehrenden `_exit` in 0x54ec30 und 0x54ec55.
- 0x554458 (`VC20XC00`) und ab 0x55996c: Daten.
- Toter CRT-Code ohne jeden Verweis (rel32 aus ganz `.text` per `work/relrefs.py`, Datenzeiger per `work/reach.py`, Nachbau per `work/srcrefs.py`): 0x54e1d4, 0x54e290, 0x54e3a4, 0x551f93, 0x551fab bis 0x551fdc, 0x552063, 0x5520d0, 0x552115, 0x5521a5, 0x5524b0 bis 0x552cb5 (FDIV-/FPREM-Hilfen mit Tabelle 0x5adc5e), 0x552f6e bis 0x55323a, 0x554412, 0x55bb6c. Sie sind seit Welle 26b eigene Funktionen mit Nachbau (unten).

Neu ist der Prüfmodus `STTA_RE_POISON=<datei>` (`tools/run.py --poison work/bodies.txt`): Nach dem Setzen der Hooks füllt `re::poison_bodies` (`src/re/hook.cpp`) jeden Rumpf einer ersetzten Funktion mit 0xCC, außer dem JMP am Eingang. Führt das Spiel danach noch Originalcode aus, hält es an genau dieser Adresse an. Die Bytetabellen, die der Nachbau liest, liegen alle außerhalb der Rümpfe (geprüft). Missionslauf damit: 3946 Bereiche, 1 341 292 Byte vergiftet, Trainingseinsatz bei 95 s erreicht wie ohne. Grenze: Das belegt nur die Wege, die der Lauf nimmt; Ausnahme- und Fehlerpfade belegen die statischen Prüfungen oben.

### Welle 26b: der tote CRT-Code als eigene Funktionen

34 neue Funktionen in `symbols/nvidia-StarshipTroopers-entries.txt` (Eingänge per `work/w26/entries.py`: Stückanfang, Aufrufziel oder Befehl nach `ret`/`jmp`/`int`, der kein Sprung- und kein Tabellenziel ist). Neu ist `symbols/nvidia-StarshipTroopers-disasm.txt`: `ghidra/import_binary.py` gibt die Adressen nach `CreateFunctions` an `ghidra/Disassemble.java`, das den Code disassembliert und dem Rumpf der Funktion davor zuschlägt. Darin stehen die 64 Ziele der Tabelle 0x5adc5e (Rumpf von 0x5525c7), die fünf Ziele der Tabelle 0x4212bc (0x420a00), 0x444971 bis 0x444a50 (0x444590, dort lag ein falsch ausgerichteter Befehl der Analyse, darum als Bereich) und die Reste 0x54ec52, 0x54ec78. Danach meldet `work/gaps.py` keine Code-Lücke mehr, nur Zeigertabellen, `VC20XC00` und den Datenblock ab 0x55996c.

Nenner neu: 3940 Funktionen, 1 364 327 Byte (vorher 3906 und 1 360 769). Die 34 stehen in `src/re/game/crt_w26.cpp`, erzeugt von `work/w26/emit.py` aus dem dumpbin-Listing der Exe: naked asm 1:1, Aufrufe auf andere Nachbauten über `re::orig`-Zeiger mit deren Namen, Aufrufe untereinander direkt, Ziele mitten in fremden Rümpfen als lokale Kopie alles von dort Erreichbaren (`X0_…`), Durchfall ans Rumpfende als Sprung (0x54e1d4 und 0x54e3a4 fallen in die Kerne 0x54e1dd und 0x54e3ad), die Tabelle 0x5adc5e als `cmp/je`-Kette. `fdiv st, st(0)` und `fdivr st, st(0)` übersetzt cl als `DC F8`/`DC F0` statt `D8 F0`/`D8 F8`; gleiche Wirkung, trotzdem per `_emit` mit den Originalbytes. `emit.py verify` vergleicht Befehl für Befehl mit dem Objekt: 34 von 34 ohne Befund. Die Namen beschreiben das Verhalten (z.B. `crt_fdiv_chk_5524b0`, `crt_in_local_unwind_554412`, `crt_eh_prolog_55bb6c`); Function ID hat diese Stellen nicht erkannt, CRT-Originalnamen sind darum nicht belegt. 0x553235 (`fpatan`) und 0x553238 (`fptan`) sind mit 3 Byte Fragmente.

Geprüft: Build, `re_tests`, `check_hooks.py`, `work/check_retn.py`, `work/srcrefs.py` und `work/seh.py` wie oben, Giftlauf mit den neuen Rümpfen (3979 Bereiche, 1 344 690 Byte, 3930 JMP-Hooks und 10 Fragmente, Einsatz bei 95 s), Gegenprobe mit den 34 Namen aus (dieselbe Szene). Der Spieltest kann diese Funktionen nicht belegen, weil nichts sie aufruft; das belegen Bytevergleich und die Verweissuchen.

Grenzen: `emit.py verify` vergleicht Befehle und Operanden, bei Sprüngen nur, dass beide Seiten springen. Welches Label auf welches Ziel zeigt, die Kopien `X0_…` und die Zuordnung Index zu Ziel der Kette für 0x5adc5e stimmen durch die Erzeugung aus dem Listing, nicht durch einen eigenen Vergleich. `symbols/nvidia-StarshipTroopers-disasm.txt` enthält nur die Stellen aus Welle 26; die Argumente der Welle-24-Läufe (Tabellenziele in 0x465cd0 und 0x454b10, Code hinter einem Call in 0x454b10, Bereich 0x454c52-0x454c6e) sind nicht mehr vollständig herzuleiten. Ein frischer Import ohne `--symbols-only` muss sie neu ermitteln (`work/gaps.py` zeigt sie dann als Lücken). Giftlauf mit `-Close`: alle fünf Testklicks, nach WM_CLOSE sauber beendet, kein Absturzeintrag im Anwendungsprotokoll; damit ist auch der Ausstieg (Streams leeren, atexit, `_exit`) ohne Originalcode gelaufen.
