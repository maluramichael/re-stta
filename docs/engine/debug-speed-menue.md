# Eigene STTA-Engine (#3251): Debug-Schnittstelle, Speed-Modus, internes Menü

Teil von [docs/engine.md](../engine.md).

## Debug-Schnittstelle (3.12.)

Wunsch (3.12.): Agenten sehen selbst, was die Engine tut, und bedienen sie ohne Maus und Tastatur des Desktops: Knöpfe per Befehl anklicken, Texte auf dem Bildschirm auslesen, prüfen, was gezeichnet wird. Ab Welle 6 ist das der Weg für Prüfläufe; `--click`, `--key` und `--shot` bleiben für einfache Läufe.

### Schalter

| Schalter | Wirkung |
|---|---|
| `--script DATEI` | Befehle Zeile für Zeile (`#` Kommentar), je gezeichnetem Bild so viele, bis einer wartet. Fehler, Zeitüberschreitung oder unbekannter Befehl: Fehlerzeile und Ende mit Exit-Code 3. Endet die Engine vorher (`--frames`, Fenster zu): Exit-Code 4. Skript nicht lesbar: Start scheitert (Exit-Code 1). |
| `--debug-dir ORDNER` | Live-Kanal über Dateien (ohne Sockets, auf allen Systemen gleich). Der Client schreibt `ORDNER/cmd.tmp` und benennt sie in `cmd.txt` um; die Engine prüft je Bild, ob `cmd.txt` da ist (nur wenn keine Anfrage läuft), liest und löscht sie, führt die Zeilen aus und schreibt die Antwort über `out.txt.tmp` nach `out.txt`. Ein Fehler beendet nur die Anfrage. Beim Start löscht die Engine alte `cmd.txt`, `cmd.tmp`, `out.txt` und `out.txt.tmp` im Ordner. |
| `--log FILE` | Write the log to FILE instead of `restta.log` beside the exe. Test runners give every run its own, so runs side by side share nothing. |

Ohne beide Schalter legt die Engine nichts davon an: kein Beobachter an der Schrift, keine Logsenke, kein aktives Register, die Zeichenebenen prüfen nur einen leeren Zeiger. Geprüft mit der Klickfolge aus Welle 5 ohne Schalter: Exit 0, Einsatz geladen, keine Zeile `dbg|` im Log.

Ausgabe: jede Zeile ins `restta.log` mit Vorsatz `dbg| ` und nach `debug_out.txt` neben der `--settings`-Datei (ohne `--settings` in den Ordner von `--debug-dir`, sonst keine Datei). Nie in den Spielordner. Befehlszeilen erscheinen als `> [Zeile] befehl` (Skript) bzw. `> befehl` (Live), Fehler als `FEHLER: Skript Zeile N: ...`.

Antwort des Live-Kanals:

```
@antwort <laufende Nummer> <Kennung aus der ersten Zeile "@req KENNUNG" der Anfrage, sonst ->
> befehl
Ausgabezeilen
@ende ok        (oder: @ende fehler)
```

### Befehle

Wartezeiten zählen gezeichnete Bilder, Eingaben zählen Logikticks: Drücken sofort, Loslassen erst, wenn ein Tick das Drücken gesehen hat; `click`, `drag` und `key` warten, bis auch das Loslassen verarbeitet ist, damit sich Eingaben nie überlappen (auch bei mehr als 30 Bildern je Sekunde).

| Befehl | Wirkung |
|---|---|
| `help` | alle Befehle mit Aufruf |
| `ui` | Widget-Bäume aller Ebenen, oberste zuerst (`[oberste]`, `[eingabe]`, `[schließt]`): Typ (Button, EditBox, FrameWidget, Group), `id`, Steuername der PB-Zeile bzw. Rahmenname, Rechteck in logischen Pixeln (Wurzelkoordinaten), Mitte, sichtbar/aktiv samt Eltern, Zustand des Knopfs, Fokus, Zeiger; Text eines Eingabefelds und Texte des letzten Bildes, deren Mitte im Rechteck eines Knopfs liegt |
| `texts` | alle Texte, die im letzten Bild über `ui::FontSet` gezeichnet wurden (Beobachter an der Zeichenschicht, also auch Ladebildschirm, Tooltip und später HUD): `x`, `y` (linke obere Ecke nach der Ausrichtung), Breite, Höhe, Schrift, Ausrichtung, Farbe, `block` für Zeilen aus `draw_block`; Text als UTF-8 aus cp1252 |
| `click NAME\|ID\|X,Y [right]` | Klick über denselben Weg wie `--click` (Bewegen, Drücken, Loslassen über `Engine::on_event`). Name (ohne Groß-/Kleinschreibung) oder Kennung (`5`, `0x93`) wird zur Mitte des Rechtecks aufgelöst; geklickt wird nur, wenn das Widget sichtbar und aktiv ist, auf der Ebene mit Eingabe liegt, deren Bildschirm nicht schließt, und der Treffertest dort genau dieses Widget liefert (verdeckte Mitte: erster freier Punkt eines 7x7-Rasters). Sonst Fehlerzeile und kein Klick |
| `drag X1,Y1 X2,Y2 [left\|right] [SCHRITTE]` | Drücken bei X1,Y1, je Schritt ein Tick mit `MouseMove` und `MouseDelta` (die Kamera dreht über die Rohbewegung, `input/mission_input.cpp`), Loslassen bei X2,Y2; Vorgabe links, 10 Schritte |
| `key NAME [TICKS]` | Taste wie `--key` (Namen über `key_from_name`), TICKS Ticks gehalten (Vorgabe 1) |
| `shot PFAD` | Rückpuffer als PNG (`Renderer::read_logical_rgb`, nach `end_frame` und vor dem swap). `~/` am Anfang ist der Benutzerordner, relative Pfade gelten ab dem Ordner des Skripts bzw. von `--debug-dir`; fehlende Ordner werden angelegt |
| `state` | Zeilen `schlüssel: wert`: `bild`, `tick` (verworfen), `fps`, `eingabe` (frontend/einsatz), `welt_pausiert`, `bildschirme` (oberster zuerst, Kennung und Klasse), `oberster`, `ladebildschirm`, `bildschirmblende` und `wurzelblende` (Deckkraft 1 bis 255 oder `aus`), `tasks` (Baumreihenfolge, `>` je Tiefe), `einsatz` (`nein`, `<Karte> lädt`, `<Karte> läuft`), `kamera` (Ziel, Auge, Abstand, Gieren, Nicken); im Einsatz seit Welle 6 `einheiten`, `gewählt` (Auswahl der Einheiten), `ziel`, `dialog` (laufender Sprechkopf oder `-`), `ausgang`, `saat`, `eingabe_frei`, `schlussblende`; `einsatzwahl` (Wahl des Einsatzes, bis Welle 5 hieß sie `gewählt`) |
| `stats` | Zählungen des letzten Bildes: Renderer (Polygone, weggeschnitten, abgelehnt, Linien, Aufrufe, Ecken), Zahl der Texte, im Einsatz Terrain und Kartenobjekte (`WorldDrawStats`, `TerrainDrawStats`) und die Logzeile wie bei `--shot` |
| `wait N` | N Bilder warten |
| `waitticks N` | N Logikticks warten, auch ohne Speed-Modus; Skripte und Routen des Repositorys nehmen nur dieses (`tools/test_scripts.py`) |
| `waitfor text "X" [T]` | bis ein Text des letzten Bildes X enthält (ohne Groß-/Kleinschreibung bei A bis Z) |
| `waitfor ui NAME [T]` | bis `click NAME` gelingen würde (dieselben Bedingungen) |
| `waitfor log "X" [T]` | bis eine Logzeile seit dem Start X enthält (ohne die eigenen Zeilen `dbg\|`); in einer Route seit dem Beginn des Abschnitts (`route_section`) |
| `waitfor state "X" [T]` | bis die Ausgabe von `state` X enthält, z.B. `"bildschirmblende: aus"`, `"einsatz: C1M1A läuft"` |
| `echo TEXT`, `quit [CODE]` | Text ausgeben; Engine beenden mit Exit-Code (Vorgabe 0) |

Zeitüberschreitung T in Bildern, Vorgabe 900. Gilt die Bedingung schon beim Aufruf, schreibt `waitfor` "erfüllt" und läuft weiter.

### Client und Beispielskript

```sh
# Skript (Exit-Code 0, wenn alles durchläuft)
"<game folder>/restta.exe" --background --settings <Temp>/restta.ini --script <Repo>/tools/restta-scripts/c1m1a.txt
# Live: Engine im Hintergrund, dann Befehle schicken (mehrere Argumente = eine Anfrage)
"<game folder>/restta.exe" --background --frames 20000 --settings <Temp>/restta.ini --debug-dir <Temp>/dbg
uv run --no-project python -I tools/restta_dbg.py <Temp>/dbg "state"
uv run --no-project python -I tools/restta_dbg.py <Temp>/dbg "click Training" "waitfor ui TR_1" "texts" --timeout 60
```

`tools/restta_dbg.py` (nur Standardbibliothek): schreibt `@req KENNUNG` und die Befehle nach `cmd.tmp`, benennt erst um, wenn die vorige Anfrage abgeholt ist, wartet auf `out.txt` mit seiner Kennung, gibt die Antwort ohne Kopf und Schluss als UTF-8 aus und löscht `out.txt`. Exit-Code 0 bei `@ende ok`, 1 bei `@ende fehler`, 2 bei Zeitüberschreitung (Vorgabe 60 s) oder fehlendem Ordner. Erst senden, wenn die Engine läuft (sie räumt den Ordner beim Start).

`tools/restta-scripts/c1m1a.txt`: Hauptmenü über Training bis zur Karte C1M1A nur mit `click NAME` (`Training`, `TR_1`, `c5`, `LaunchTeam`), `waitfor` und `shot`, dazu `ui`, `texts`, `state`, `stats`, ein Ziehen mit rechter Taste und `key KpPlus` auf der Karte.

### Erweitern

`core/debug_commands.h` ist der Header für spätere Pakete (Einheiten, Auswahl, Befehle im Einsatz). Er liegt in `core`, damit jedes Modul ihn einbinden darf:

```cpp
debug::Registration reg_;  // Mitglied, meldet beim Zerstören ab
if (debug::Registry* r = debug::active())
    reg_ = debug::Registration(*r, r->add("units", "units: Einheiten des Einsatzes",
        [this](const debug::Args& a, debug::Output& out) { out.line("..."); return debug::Outcome::done(); }));
```

Handler laufen im Spielthread nach dem Zeichnen eines Bildes. `Args` liefert Wörter, `integer`, `point` ("X,Y"), `quoted`; `Outcome::done`, `failed(text)`, `quit(code)`, `pending(bedingung, timeout, was)`, `frames(n)`. Ein später angemeldeter Name verdeckt einen früheren, bis er abgemeldet wird. `debug::active()` ist nullptr ohne Schalter, Anmelden kostet dann nichts. ABWEICHUNG von architektur.md 6 (keine Globals außer dem Log): `debug::active()` ist ein zweiter prozessweiter Zeiger, gesetzt nur von `app::DebugConsole`; sonst bräuchte jede Host-Schnittstelle einen eigenen Debug-Einhänger. Neue Ebenen der Oberfläche (HUD) hängt die Integration über `DebugConsole::add_layer_source` an (`ui::DebugLayer`: Titel, `UiRoot`, Eingabe, schließt); dann wirken `ui`, `click` und `waitfor ui` dort ohne weitere Änderung.

### Umsetzung

| Datei | Inhalt |
|---|---|
| `core/debug_commands.h/.cpp` | Zerlegen einer Zeile (`parse_line`: Anführungszeichen mit `\"` und `\\`, sonst bleiben Rückstriche für Windows-Pfade; `#` am Wortanfang; BOM, `\r`), `parse_int` (dezimal, `0x`), `parse_point`, `Args`, `Output`, `Outcome`, `Registry`, `Registration`, `Runner` (ein Abarbeiter je Weg), `utf8_from_cp1252`, `contains_nocase`; Tests `tests/core/test_debug_commands.cpp` |
| `ui/debug_ui.h/.cpp` | `debug_nodes` (Baum mit Typ über `dynamic_cast`, Name, Wurzelrechteck, Sichtbarkeit und Aktivität samt Eltern), `resolve_click`; Tests `tests/ui/test_debug_ui.cpp` |
| `app/debug_console.h/.cpp` | Skript und Live-Kanal, Ausgabe, Texte je Bild, Logzeilen (Senke mit Spinsperre, der Ton-Thread loggt), nach Ticks geplante Eingaben, Exit-Codes |
| `app/debug_engine.cpp` | Befehle mit Zustand der Engine, `Engine::open_debug`, Ebenen (Ladebildschirm, Bildschirme des Front Ends) |

Ergänzungen an Headern (additiv): `ui/text.h` (eingefroren) `DrawnText`, `TextObserver`, `FontSet::set_observer` (bleibt über `load` gesetzt, die Wurzel lädt die Schriften beim Wechsel der Anzeige neu; der Schatten wird nicht gemeldet, Test "ui: Text Beobachter ..."); `core/tasks.h` (eingefroren) `TaskKernel::for_each_task`; `platform/platform.h` `rename_file` (Win32 `MoveFileExA` mit `MOVEFILE_REPLACE_EXISTING`, sonst `rename`); `ui/button.h` `Button::control_name` und `ui/frame_widget.h` `FrameWidget::frame_name` (gesetzt von `build_frame_widget`; eine Zeichenkette je Knopf beim Bauen, keine Kosten je Bild); `ui/screen_manager.h` `set_on_destroy` (die Engine vergisst die Verwaltung, wenn der Front-End-Task sie beim Wechsel in den Einsatz abbaut); `app/command_line.h` `--script`, `--debug-dir`, `debug_interface()`, `logical_to_window` (aus `scripted_events` herausgelöst, Test gegen `--click`); `app/screenshot.h` `write_native_file`, `write_png_file`; `app/engine.h` `debug_console()`, `mission_stats_line` (Logzeile je `--shot` und `stats` aus einer Quelle).

### Prüfung (Build-Rechner, 3.12.)

- Voller Build `cmake --build build --config Release`: 0 Warnungen und 0 Fehler in `engine/` (die Warnungen des alten Referenz-Builds unter `src/re` gehören nicht zur Engine). `restta_tests` ohne `RESTTA_DATA` 882 ok, 0 Fehler, 108 übersprungen; mit `RESTTA_DATA=<game folder>` 990 ok, 0 Fehler, 0 übersprungen (neu: 9 Tests Befehle, 5 Tests Widget-Bäume, 2 Tests Startschalter, 1 Test Beobachter der Schrift). `tools/xp_check.py work/xp` für alle zwölf Exes: XP ok.
- Skript `tools/restta-scripts/c1m1a.txt` im Testordner mit `--background --frames 6000 --settings <Temp>/restta.ini`: Exit 0, ohne einen Koordinatenklick vom Hauptmenü bis zur Karte. `texts` im Hauptmenü: nur die Willkommenszeile ("Welcome Back Lieutenant Johnny!", TextBlocks, mittig), weil die sechs Knöpfe der Leiste Bilder ohne Text sind; in der Trainingsauswahl sechs Texte (Kopfzeile, "Training Selection", die vier Titel). `ui` listet die geklickten Knöpfe mit Namen und Mitte: `Training` 389,445 (Hauptmenü), `TR_1` 109,319 (Trainingsauswahl), `c5` 557,448 (Übersicht, daneben `c4` inaktiv), `LaunchTeam` 159,458 (Kampagnenseite, daneben `MissionBriefing`, `UnitDescription`, `UnitEquip` inaktiv). `texts` in der Übersicht zeigt drei Zeilen aus `draw_block` (`block`, Farbe nach Farbcode 0xfffae550 bzw. 0xfffae59e) und das Datum; auf der Kampagnenseite die ersten drei Zeilen der Besprechung mit Kommas im Text ("Good morning, Cadet."), obwohl das Bild Apostrophe zeigt: Der Fehler "Kommas als Apostroph" (Offen nach Welle 4) liegt also beim Zeichnen der Glyphe, nicht im Text. `state` nach dem Laden: `einsatz: C1M1A läuft`, Kamera Abstand 32,5, Gieren 3,142; nach `drag 320,240 440,240 right 10` Gieren 1,942; `stats` nach `key KpPlus` Abstand 15,0. Bilder unter `~/.claude/screenshots/re-stta/3251/` (`debug-hauptmenue.png`, `debug-trainingsauswahl.png`, `debug-uebersicht.png`, `debug-einsatzbesprechung.png`, `debug-c1m1a-start.png`, `debug-c1m1a-gedreht.png`, `debug-c1m1a-kpplus.png`; `zwischenstand-debug-*.png` sind der erste Lauf, aufgenommen während der Einblende der Bildschirmverwaltung, daher dunkel; danach kamen `bildschirmblende` und `wurzelblende` in `state`). Die ganze Ausgabe des Laufs: `debug-c1m1a-debug_out.txt`, die des Live-Kanals: `debug-live-debug_out.txt` (beide im selben Ordner).
- Live-Kanal: Engine im Hintergrund mit `--debug-dir`, mit `tools/restta_dbg.py` nacheinander `state`, `ui` + `texts`, `click Training` + `waitfor ui TR_2` + `waitfor state "bildschirmblende: aus"` + `texts` + `shot`, `click NewGame` (Fehler "nicht gefunden", Client-Exit 1), `help`, `waitfor text "gibt es nicht" 20` (Zeitüberschreitung, Client-Exit 1, Engine läuft weiter), `click 0x92` (TR_CANCEL über die Kennung), `click 389,445`, `quit 7`: Engine-Exit 7. Nach den letzten Änderungen noch einmal mit dem fertigen Build: `state`, `waitfor ui Training` + `ui`, `click Training` + `waitfor ui TR_1` + `texts`, `click Gibtsnicht` (Client-Exit 1), `quit` (Engine-Exit 0).
- Fehlerwege: Skript mit `click Gibtsnicht` Exit 3, Skript mit `wait 1000` und `--frames 40` Exit 4, fehlendes Skript Exit 1.
- Spielordner nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich bis auf `restta.exe` und `restta.log`).

### Grenzen

- Beschriftungen der Hauptmenü-Knöpfe sind Bilder; `texts` und `ui` zeigen dort keinen Text. Eine Knopfbeschriftung in `ui` ist nur ein Text, dessen Mitte im Knopf liegt.
- Wartezeiten zählen Bilder, deren Dauer an vsync hängt (Build-Rechner über den Remote-Display-Adapter rund 32 Bilder je Sekunde).
- `drag` erzeugt `MouseDelta` selbst (Fensterpixel als Zählimpulse); echte Mäuse liefern Zählimpulse mit eigener Beschleunigung.
- `texts` gibt Steuerzeichen im Text als `\n`, `\r`, `\t` aus (das Datum der Übersicht beginnt und endet mit einem Zeilenumbruch); `farbe` ist bei `draw_block` die Farbe des ersten Worts nach Farbcodes.
- Klassennamen in `state` und `ui` aus `typeid` (MSVC und Itanium-Namen werden gekürzt); auf anderen Compilern ungeprüft.
- Skript und Live-Kanal laufen nebeneinander; wer beide nutzt, sorgt selbst dafür, dass Eingaben sich nicht überschneiden.
- Beim Laden eines Einsatzes zeichnet `MainLoop::loading_frame` aus dem Ladeschritt heraus; Befehle laufen dann mitten im ladenden Tick (Zustand halb aufgebaut), Ticks stehen still, `click`, `drag` und `key` warten bis danach.
- `waitfor log` sucht in allen Logzeilen seit dem Start (in einer Route seit dem Beginn des Abschnitts). In einem Debug-Skript über mehrere Einsätze ist ein zweites `waitfor log "Ladebildschirm aus"` darum sofort erfüllt; dort besser `waitfor state`.

## Speed-Modus (Vorbereitung Welle 9, Entscheidungen 13.41 bis 13.43 und 13.46)

Wunsch (06.12.): "Baut einen Speed-Modus zum Iterieren: entweder rennt das Game um ein Vielfaches schneller, oder man kann teleportieren oder Automatismen laufen lassen. Irgendwas, um krank schnell Code zu bauen und zu validieren, Rendering, Logik, Missionen." Alles nur über Entwicklerschalter; ohne sie bleibt jeder Start wie bisher (Handbuch 29).

| Teil | Schalter bzw. Befehl | Stand nach der Vorbereitung |
|---|---|---|
| Zeitraffer | `--speed N` (N Ticks je 1/30 s, 0 so schnell wie möglich), Skript je Tick, Logzeile "x s Spielzeit in y s" | Schalter gelesen, Schleife `w9-zeitraffer` |
| kopflos | `--headless` (unsichtbares Fenster, kein Ton, Hintergrundmodus, Vorgabe `--speed 0`) | Fenster unsichtbar und ohne Ton fertig, Zeichnen nur auf Wunsch `w9-zeitraffer` |
| Bild an Tick | `--shot-tick T[,T...]` | fertig (`restta_shot_t<T>.png`) |
| Direktstart | `--mission NAME` (seit Welle 6), `--seed N`, neu `--platoon DATEI` (fester Trupp statt `inplay.plt`) | fertig |
| Schnappschuss | `--record DATEI`, Debug `snapshot save PFAD`, Laden mit `--replay DATEI` (Wiederholung im Zeitraffer bis zum letzten Tick) | `w9-schnappschuss` |
| Determinismus | Debug `simhash` (Prüfsumme, Tick); Test: Echtzeit mit `--record` gegen kopflose Wiederholung | Befehl fertig, Prüfsumme `w9-zeitraffer` |
| Autopilot | `select`, `order move\|attack\|follow\|stop\|behaviour\|formation`, `team`, `nearest`, `waitcmd`; Ablaufsteuerung `repeat`, `while`, `if` (`core/debug_script.h`, eingehängt von der Integration) | `w9-autopilot` |
| Debug-Befehle mit Wirkung | `teleport`, `god` nur mit `--dev`, nie in Abnahmeläufen, Ergebnis trägt "(dev)" | `w9-autopilot` |

Abnahmeläufe dürfen im Zeitraffer und mit dem Autopiloten laufen (Befehle eines Spielers, 13.46), nie mit `--dev`.

**Gesperrter Bildschirm (#3744, gemessen am 22.12.2026):** Kopflose Läufe sind nicht betroffen, einen Software-Weg braucht die Engine nicht. Sie zeichnet mit OpenGL, nicht mit Direct3D 9. Probe auf einem zweiten Desktop (`CreateDesktopW`, `STARTUPINFO.lpDesktop`), der nie der Eingabe-Desktop ist: Dort meldet Direct3D 9 `CreateDevice` wie bei gesperrtem Bildschirm `0x8876086A` (`D3DERR_NOTAVAILABLE`), OpenGL liefert dagegen dieselbe RTX 3090. `determinismus-c1m2.txt` (10 `simhash`-Werte, `--shot-tick 1340,3440`) und `galerie-gefecht.txt` ergeben auf beiden Desktops gleiche Prüfsummen, bytegleiche Bilder und gleiche Laufzeit (138 s Spielzeit in 1,45 s). Nicht geprüft: ein wirklich gesperrter oder abgeschalteter Bildschirm und andere Grafiktreiber.

## Internes Menü (#3799, Handbuch 37)

- Gerüst: `re/menu.h` aus anvil; hier `engine/app/internal_menu.*` (Einträge aus `config::setting_keys()`, dieselben Werte wie der Launcher, Prüfungen über `SettingsModel` in `app/settings_model`) und der Zeichner auf `ui::Canvas` (Ebene 950 über dem Zeiger).
- Taste: `menu_key` in `[Game]` (jeder Tastenname aus `config/menu_key.h`, Vorgabe F10), im Launcher (Reiter Controls) und im Menü selbst einstellbar (Enter auf der Zeile, dann die Taste; Esc bricht ab, Pfeile, Tab und Enter sind keine Menütaste), die neue Taste gilt sofort. F10 is also the map key of the original (`TacMapCycle`); the menu takes it first, so the engine cycles the map with T as well (tactical-map.md).
- Reiter nach dem Standard der Spielefamilie (`re/menu_standard.h`): Game (Intro, Sprache), Picture, Sound (Lautstärken 0 bis 100 in Fünferschritten, sofort hörbar), Controls, Saves, Cheats. Der Reiter Saves führt `platoons/*.plt` außer `inplay.plt` und `training.plt` auf, Löschen mit zweimal Enter. Laden und Speichern gibt es nicht: die Engine hat keine Zwischenstände, Stände entstehen nur über die Spielmenüs des Front Ends. Cheats (Teleporter) gibt es nur mit der Einstellung `cheats` aus dem Launcher.
- Öffnet nie im Hintergrundmodus, mit Skript, Aufzeichnung oder Wiederholung (`MenuMode.allowed`); solange es offen ist, steht der Einsatz und es verbraucht Tasten und Klicks.
- Bild ohne Fenster im Vordergrund: `restta_menushot --data ORDNER --background --internal-menu Controls --out NAME.png` zeichnet das Menü über das Hauptmenü.
