# Neubau: Start, Hauptschleife, Spielzustände, Zeit: Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/start-schleife.md](../start-schleife.md).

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

- Original mit `debuglog` starten (über den vorhandenen Testaufbau `tools/run.py --name <n> --off all` im Haupt-Checkout, nicht in diesem Arbeitsschritt) und die Reihenfolge der Logmarken (3.2) und der `STMAIN:`/`WinMain:`-Zeilen mit `restta.log` vergleichen.
- Dauer der Blenden und Übergänge per Bildschirmfotos zu festen Zeiten (`-Shots`), Original und Neubau nebeneinander.
- Optional später: im Referenz-Build eine Trace-Ausgabe der Nachrichten an die Wurzel (`0x4025f0`: Art, a, b) als "goldene" Folge, gegen die der Neubau seine Folge vergleicht. Das ändert `src/re` und gehört nicht in den Branch `engine`.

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
