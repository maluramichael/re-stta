# Neubau: Start, Hauptschleife, Spielzustände, Zeit: Verhalten des Originals (3)

Teil von [docs/engine/start-schleife.md](../start-schleife.md).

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

Weiter in [Ablaufsteuerung, Pause, Herunterfahren (3.7 bis 3.12)](ablaufsteuerung.md).
