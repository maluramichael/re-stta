# Methodik: vom Reverse Engineering über den 1:1-Nachbau zur eigenen Engine

Erste Fassung vom 2.12.2026, geschrieben während Welle 4 der Engine (Meilenstein 9 in `docs/engine.md`). Das Dokument beschreibt, wie Starship Troopers: Terran Ascendancy in diesem Repo nachgebaut wurde, und leitet daraus eine Anleitung für andere Spiele ab. Es wird bei der Integration von Welle 4 und bis zum Merge des Branches `engine` fortgeschrieben.

Lesart: Jede Zahl steht mit Quelle da, als Pfad relativ zum Repo (mit Abschnitt, wo nötig) oder als Commit-Kennung. Was nicht belegt ist, heißt "vermutet". Die Arbeit selbst haben KI-Agenten unter Anleitung des Projektinhabers erledigt; die Arbeitsanweisung für die Agenten liegt im Wurzelordner des Repos.

## Inhalt

1. Ziel und Ausgangslage
2. Werkzeuge und Ablage
3. Phase 1: Reverse Engineering
4. Phase 2: 1:1-Nachbau in einer DLL mit Hooks
5. Phase 3: eigene Engine
6. Was sich bewährt hat und was nicht
7. Anleitung für ein anderes Spiel
8. Offene Punkte bis zum Merge
9. Quellen

## 1. Ziel und Ausgangslage

### Das Spiel und seine Stände

Starship Troopers: Terran Ascendancy ist ein PC-Spiel von Blue Tongue Software (Hasbro Interactive, 2000) für Windows (`README.md`). Es besteht aus einer Exe (`StarshipTroopers.exe`), einer eigenen Renderer-DLL (`D3D.dll`, Schnittstelle `SPPD_*`, Direct3D 7) und den Spieldateien. Es gibt drei Stände, die alle untersucht wurden:

| Stand | Datum | Rolle |
|---|---|---|
| `v1.0` | 13.10.2000 (CD) | Vergleich; enthält noch viele Menütexte als Literale |
| `v1.1` | 21.11.2000 (Patch) | Vergleich |
| `nvidia` | 29.10.2001 (Nvidia-Patch) | Hauptbasis: alle Namen und Doku zuerst hier |

Die Patches sind vollständige Neukompilate; Adressen unterscheiden sich zwischen den Ständen fast überall (Arbeitsanweisung im Wurzelordner, Abschnitt "Stände"). Die Exe liegt fest bei `0x400000`, die DLL bei `0x10000000`. Alle Adressen in diesem Dokument sind virtuelle Adressen des Nvidia-Stands.

### Ausgangslage

Vor diesem Projekt gab es einen inoffiziellen Patch (STTA Community Patch, eigenes Repo, in `README.md` verlinkt) mit sechs Ghidra-Projekten (drei Stände, je Exe und DLL) und Markdown-Notizen zu einzelnen Fehlern. Der erste Schritt war eine Bestandsaufnahme (`docs/start.md`, Commit `2f0581f`):

- In den sechs Ghidra-Projekten war kein einziges Symbol von Hand benannt. Erkenntnisse standen nur in der Doku des Patches.
- Die Exe hatte 19 belegte Namen (Einsprungpunkt und 18 Ressourcen) und 36 Funktionen, die Ghidras Function ID der MSVC-Laufzeit zuordnete; die DLL 89 belegte Namen (darunter 74 Exporte) und 30 Laufzeitfunktionen (`docs/start.md`, Tabelle "Was die Ghidra-Projekte hergeben").
- Laut der Recherche des Patches hatte vorher niemand das Spiel zurückentwickelt (`docs/start.md`, "Was fehlt").

### Was am Ende stehen soll

Ursprünglich zwei Ergebnisse (`docs/architektur.md`, "Ziel"):

1. Eine lauffähige Exe aus eigenem Code, die das Spiel mit den Dateien einer vorhandenen Installation startet. Ausgeliefert werden weder Spieldateien noch Original-Exe noch fremde DLLs; der Spieler bringt seine Installation mit.
2. Ein vollständig benanntes Ghidra-Projekt, das sich jederzeit per Skript aus dem Repo neu bauen lässt.

Am 30.11.2026 kam ein drittes Ziel dazu (`docs/engine.md`, Kopf): eine saubere Engine in modernem C++, eine einzige Exe ohne Code und Adressen aus dem Original, mit OpenGL statt Direct3D 7, lauffähig von Windows XP bis heute und später auch unter Linux und macOS.

### Zeitachse

| Abschnitt | erster Commit | letzter Commit |
|---|---|---|
| Bestandsaufnahme, Symbole, eigenes Ghidra-Projekt | `1485c34` (28.11.2026) | `2f0581f` (28.11.2026) |
| 1:1-Nachbau der Exe mit Hooks | `e476b6f` (28.11.2026, erste 11 Funktionen) | `4b10619` (30.11.2026, Welle 26) |
| Nachbau der D3D.dll | `9ce29ab` (28.11.2026, eigene DLL) | `4e019c8` (30.11.2026, 573 von 575) |
| eigenes Image, Spiel ohne Original-Exe | `1b8c8bd` (30.11.2026, Plan) | `851f9d8` (30.11.2026) |
| eigene Engine (Branch `engine`) | `36261dd` (30.11.2026, Meilenstein 0) | `7de73f7` (2.12.2026, Vorbereitung Welle 4) |

## 2. Werkzeuge und Ablage

### Ghidra im Headless-Betrieb

Ghidra läuft nur über `analyzeHeadless`, angesteuert von Python-Skripten in `ghidra/`, die Java-Skripte im selben Ordner aufrufen. Das Ghidra-Projekt selbst liegt unter `work/ghidra/` und wird nie eingecheckt; eingecheckt sind nur die Skripte und die Symbollisten, aus denen es entsteht (Commits `8ca1a98`, `d1d2be7`).

| Skript | Aufgabe |
|---|---|
| `ghidra/export_symbols.py` mit `ExportSymbols.java` | Namen aus fremden Projekten read-only exportieren und nach Herkunft trennen |
| `ghidra/import_binary.py` | SHA256 der Exe und DLL prüfen, mit voller Analyse importieren, Symbole einspielen; mit `--symbols-only` nur Namen ins vorhandene Projekt |
| `ghidra/ImportSymbols.java` | Symbolimport headless; das mitgelieferte Importskript gibt es in Ghidra 12.1.4 nur noch als Jython-Erweiterung mit Dateidialog |
| `ghidra/CreateFunctions.java`, `ghidra/Disassemble.java` | Funktionen an bekannten Eingängen anlegen, ausgelassenen Code disassemblieren und dem Rumpf zuschlagen |
| `ghidra/dump.py` | Disassembly, Decompilat, Aufrufer und Aufgerufene einer Adresse ausgeben (read-only) |
| `ghidra/inventory.py` | Funktionsliste beider Module als CSV nach `progress/`, Rumpfbereiche für das Image |

### Symbolformat

Eine Zeile je Symbol: `Name 0xADRESSE f|l` (Funktion oder Stelle), nach Adresse sortiert, ohne Kommentare. Das ist genau das Format des Importskripts von Ghidra. Je Stand und Modul gibt es getrennte Dateien in `symbols/`:

- `<stand>-<modul>.txt`: belegt, also Namen aus der Datei selbst (Exporte, Einsprungpunkt, Ressourcen) und von Hand vergebene Namen.
- `<stand>-<modul>-fid.txt`: Laufzeitfunktionen, die Function ID per Hash erkannt hat. Ein starkes Indiz, aber kein Beleg aus der Datei, darum getrennt und als niedrigere Quelle importiert.
- `nvidia-StarshipTroopers-code.txt`: Namen aus dem Nachbau, geschrieben von `tools/progress.py` (4894 Zeilen am 2.12.2026, Zeilenzahl der Datei).
- `nvidia-StarshipTroopers-entries.txt`, `-disasm.txt`: Funktionsanfänge und Codestellen, die Ghidra selbst nicht gefunden hat (Abschnitt 4.6).

Grenzen des Formats: keine Leerzeichen in Namen, keine Namensräume. Ghidra-Standardnamen (`FUN_`, `DAT_`, `LAB_`) werden nie exportiert (`ghidra/export_symbols.py`, Test `ghidra/test_export_symbols.py`).

### Belegt und vermutet

Die wichtigste Regel des Projekts: Belegtes und Vermutetes stehen nie vermischt. Belegt heißt, die Aussage steht so im Maschinencode, in den Bytes einer Datei oder im Verhalten eines Laufs, mit Adresse oder Datei als Beleg. Vermutet heißt Deutung aus Namen, Zusammenhang oder Rechnung. Nur Belegtes kommt in `symbols/`. Die Spezifikationen der Engine übernehmen dieselbe Kennzeichnung (Kopf von `docs/engine/start-schleife.md` und `docs/engine/renderer.md`).

### Doku je Subsystem

Ergebnisse stehen als Markdown je Subsystem in `docs/` (zum Beispiel `docs/grundbibliothek.md`, `docs/start-und-schleife.md`, `docs/eingabe.md`, `docs/renderer.md`, `docs/formate.md`, `docs/locale.md`, `docs/objekte.md`, `docs/frame.md`), jede Aussage mit Adresse und Beleg, dazu ein Abschnitt "Offen". Die Doku ist deutsch, das README englisch.

### Fortschritt messen

`tools/progress.py` liest die Funktionsliste aus Ghidra (`progress/nvidia-StarshipTroopers-functions.csv`) und die Marker im Nachbau und schreibt daraus `docs/fortschritt.md`, den Verlauf `progress/verlauf.csv`, die Kurve `docs/fortschritt.svg` und den Statusblock des README. Ein `pre-push`-Hook in `.githooks/` lässt keinen Push mit veraltetem Stand durch (Commit `dbe4298`). So ist der Stand im öffentlichen Repo immer gemessen, nie von Hand eingetragen.

### Vorbilder und eine bewusste Nicht-Wahl

Gelesen, nicht kopiert (`docs/architektur.md`, "Vorbilder"):

| Projekt | übernommen |
|---|---|
| gta-reversed (GTA San Andreas) | DLL in der Original-Exe, Hooks je Modul, umschaltbar |
| isledecomp/reccmp (LEGO Island) | Annotationssyntax `// FUNCTION: STTA 0x...` |
| OpenRCT2 (Anfang 2014) | Zugriff auf Original-Globals über Adresse, bis das Subsystem portiert ist |
| OpenBarnyard, OpenJPOG (ebenfalls Blue Tongue) | Fortschritt aus einer Ghidra-Funktionsliste gegen Marker im Code |

Nicht gewählt wurde ein Matching-Decomp, also ein byte-gleiches Rekompilat mit dem Original-Compiler (MSVC 6). Das wäre genauer, aber um ein Vielfaches teurer und für das Ziel nicht nötig (`docs/architektur.md`, "Weg").

## 3. Phase 1: Reverse Engineering

In diesem Projekt sind Reverse Engineering und Nachbau keine getrennten Zeitabschnitte. Jede Funktion wird gelesen, verstanden und sofort nachgebaut; der Nachbau ist die Probe aufs Verständnis, und seine Namen gehen zurück nach Ghidra. Was hier als Phase 1 steht, ist der Teil, der vor dem ersten Nachbau liegt und bei jeder Funktion wiederkehrt.

### Einstieg

1. Bestandsaufnahme aus vorhandenem Material (`docs/start.md`): was schon benannt ist, welche Stellen fremde Doku mit Code oder Messung belegt (Kandidaten für die ersten eigenen Namen), welche Subsysteme völlig offen sind.
2. Die Schnittstelle zwischen Exe und Renderer-DLL war der einzige Teil mit Namen: Die Exe holt die `SPPD_*`-Funktionen der DLL über eine Tabelle, die statische Importtabelle nennt nur eine davon (`docs/renderer.md`, "Treiber-Architektur"). Daraus folgte früh, dass sich die DLL über ihre Exporte allein ersetzen lässt.
3. Einstiegspunkte mit sichtbarer Wirkung zuerst: Hauptprogramm und Startschalter, Fenster, Hauptschleife, Logger, Allokator, INI-Leser (`docs/grundbibliothek.md`, `docs/start-und-schleife.md`, Commits `293d684` bis `278e6f5`). Wer Logger und Allokator kennt, kann den Rest leichter benennen (`docs/start.md`, "Was fehlt").

### Lesen

Für jede Funktion: `ghidra/dump.py callees:0xADRESSE` gibt Disassembly, Decompilat, Aufrufer und Aufgerufene aus. Das Decompilat dient der Orientierung; maßgeblich ist die Disassembly. Beispiele, wo das Decompilat in die Irre führt, stehen in `docs/frame.md` ("Blätter in Wellen"): Rückgabe ist, was beim `RET` in EAX oder ST0 steht, auch wo Ghidra `void` zeigt.

### Messen statt raten

Wo der Code allein nicht reicht, wird zur Laufzeit gemessen. Beispiel: Direct3D 7 stellt die x87-FPU des Hauptthreads auf 24 Bit Mantisse; per Trace im Spiel gemessen (Steuerwort `0x007f`), danach rechnet jeder Nachbau in `float`, weil Werte in `double` abwichen (`docs/architektur.md`, "Regeln für Nachbauten"; `docs/frame.md`, "FPU-Steuerwort").

## 4. Phase 2: 1:1-Nachbau in einer DLL mit Hooks

### 4.1 Prinzip

Die Original-Exe hat keine Relocations und muss bei `0x400000` liegen. Darum läuft der eigene Code zunächst im Prozess der Original-Exe (`docs/architektur.md`, "Weg"):

- Ein Starter (`src/launcher`, `stta.exe`) startet die Original-Exe angehalten und biegt den Einsprungpunkt auf einen Stub um, der die Nachbau-DLL lädt, die Originalbytes zurückschreibt und weiterspringt. Zu diesem Zeitpunkt hat der Windows-Lader alle Importe aufgelöst, Spielcode lief noch nicht.
- Die Nachbau-DLL (`src/re`, `stta-re.dll`) ersetzt Originalfunktionen per 5-Byte-`JMP` auf den Nachbau (`RE_HOOK`), aber nur, wenn die erwarteten Bytes am Original stimmen.
- Nachbauten rufen noch nicht nachgebaute Originalfunktionen über `re::orig<Signatur>(adresse)` und lesen Globals über `re::global<Typ>(adresse)`. So lässt sich jede Funktion einzeln ersetzen, in beliebiger Reihenfolge.
- Gegenprobe: Ein Schalter (`STTA_RE_OFF=all` oder eine Liste von Namen) lässt das Original laufen. Jede Änderung wird im echten Spiel gegen das Original verglichen.

Die erste Fassung ersetzte 11 Funktionen (Commit `e476b6f`; erste Zeile in `progress/verlauf.csv`: 28.11.2026 20:01, 11 von 3438 Funktionen).

### 4.2 Rezept je Funktion

1. Auswahl: Blätter zuerst, also Funktionen ohne noch nicht nachgebaute Aufrufe. `tools/progress.py --blaetter N` listet sie (Commit `ab5ad57`).
2. Lesen mit `ghidra/dump.py`.
3. Schreiben in `src/re/game/<subsystem>.cpp`: Marker `// FUNCTION: STTA 0xADRESSE` über der Funktion (reccmp-Syntax), dieselbe Aufrufkonvention wie das Original, darunter `RE_HOOK(0xADRESSE, name, "erste Bytes")`.
4. Prüfen: Build, Unit-Tests (`tests/`), Spiellauf über ein Testskript (`tools/run.ps1`: Start im Hintergrund ohne Fokus, Screenshots, Logs), Log zeigt "ersetzt", Gegenprobe mit ausgeschaltetem Nachbau. Reine Rechenlogik liegt in Headern und wird einzeln getestet.
5. Abschließen: `tools/progress.py`, Namen zurück nach Ghidra (`ghidra/import_binary.py --symbols-only`), Subsystem-Doku ergänzen, Commit.

Regeln dafür (`docs/architektur.md`, "Regeln für Nachbauten"): Aufrufkonvention aus der Disassembly ablesen (`ret` gegen `ret N`, `ecx` als `this`); Speicher und Dateien, die das Original freigibt, über die Allokatoren und die Laufzeit der Exe holen, solange gemischt wird; Strukturen mit `static_assert` auf die Größe; bewusste Abweichungen als `ABWEICHUNG` markieren. `tools/progress.py --check` prüft Marker und Hook gegeneinander, `tools/check_hooks.py` die erwarteten Bytes jedes Hooks gegen die Exe, ohne das Spiel zu starten.

### 4.3 Skalierung in Wellen

Ab der vierten Runde wurden Funktionen in Wellen nach Größe nachgebaut, von 28 Byte aufwärts bis zu den größten (`docs/frame.md`, Tabelle "Blätter in Wellen", Wellen 4 bis 22). Damit mehrere Schreiber parallel arbeiten können, ohne sich in die Quere zu kommen, liegen die Nachbauten nach Adressblock: `text_XX.cpp` enthält die Funktionen von `0xXX0000` bis `0xXXffff`. Die Übersetzungseinheiten des Originals liegen im Codeabschnitt zusammenhängend, ein 64-KB-Block fasst also benachbarte Quelldateien zusammen. Fällt ein Block auf zwei Schreiber, bekommt der zweite eine eigene Datei. Geprüft wurde zentral nach jeder Welle: Build, Tests, `check_hooks.py`, Missionslauf und Gegenprobe mit der ganzen Welle ausgeschaltet.

Ab Welle 18 sind große Funktionen mit viel x87-Gleitkomma naked asm, Befehl für Befehl aus dem Listing übersetzt und nach dem Übersetzen per `dumpbin` gegen die Exe verglichen. Erlaubt sind nur Abweichungen in der Kodierung (Präfixe, Sprunglängen bei gleichem Ziel); wo der Compiler einen Befehl anders kodiert, stehen die Originalbytes per `_emit` (`docs/frame.md`, "Blätter in Wellen").

Verlauf laut `progress/verlauf.csv` (Funktionen nachgebaut von Funktionen gesamt):

| Zeitpunkt | Stand |
|---|---|
| 28.11.2026 20:01 | 11 von 3438 |
| 29.11.2026 00:14 | 421 von 3439 |
| 29.11.2026 21:49 | 2804 von 3439 |
| 30.11.2026 05:13 | 3439 von 3439 |
| 30.11.2026 06:07 | 3439 von 3908 (Nenner korrigiert, Abschnitt 4.6) |
| 30.11.2026 08:39 | 3940 von 3940, 1364327 von 1364327 Byte |

Die D3D.dll folgte demselben Muster in eigenen Wellen (Commits `53c7a02` bis `04c2247`, Wellen D1 bis D5, zuletzt 507 von 575 Funktionen), danach Startcode, Heap und SEH der DLL (Commit `4e019c8`, 573 von 575; `docs/fortschritt.md`).

### 4.4 Prüfwerkzeuge

- Gegenprobe mit ausgeschalteten Nachbauten, einzeln, je Welle oder alle.
- Halbierung der Abschaltliste, wenn ein Fehler erst im Spiel sichtbar wird. So wurde eine Zugriffsverletzung beim Missionsstart auf eine Funktion zurückgeführt, die einen überschriebenen Stapelplatz des Originals falsch nachbildete (`docs/frame.md`, `tess_link_create_53e5f0`).
- Lesen gegen Lesen: In späteren Wellen fielen beim erneuten Lesen der Disassembly Fehler früherer Nachbauten auf, etwa eine falsche Aufrufkonvention (`__cdecl` statt `__stdcall`), die bei jedem DirectInput-Fehler den Stapel um 12 Byte verschoben hätte (`docs/frame.md`, `dx_error_string_55a9e0`).
- Giftlauf: `STTA_RE_POISON` füllt nach dem Setzen der Hooks jeden Rumpf einer ersetzten Funktion mit `0xCC`. Läuft dann noch Originalcode, hält das Spiel an genau dieser Adresse. Missionslauf damit: 3946 Bereiche, 1341292 Byte vergiftet, Trainingseinsatz erreicht wie ohne (`docs/frame.md`, "Welle 26"; Commit `5c50aa8`).
- Statische Suchen nach Sprüngen, Zeigern und Direktwerten, die mitten in Rümpfe zeigen (`docs/frame.md`, "Welle 25" und "Welle 26").

Grenze aller Spieltests: Der Missionslauf deckt Hauptmenü, Training und die ersten Sekunden eines Einsatzes ab. Funktionen aus Kampagnenmissionen, Ausnahme- und Fehlerpfade belegen nur der Bytevergleich und die statischen Prüfungen (`docs/frame.md`, "Welle 23" und "Welle 24").

### 4.5 Was im Prozess blieb

Bis Welle 22 blieben 57 Funktionen bewusst Original: Startcode, SEH, `_chkstk`, Heap und ein 3-Byte-Fragment. Sie ließen sich erst ersetzen, als der Starter alle Hooks setzte, bevor irgendein Startcode der Exe lief; dann wurden 56 davon naked asm 1:1, das Fragment ruft sein einziger, nachgebauter Aufrufer direkt im Nachbau auf (`docs/frame.md`, "Welle X"; Commits `7307c0d`, `cec6197`). Einzelne Stücke unter 5 Byte, die kein `JMP` ersetzen kann, laufen über umgebogene Zeiger in Datentabellen (`RE_REDIRECT`, `docs/frame.md`, "Welle 25"; Commit `393d2c7`).

### 4.6 Die Lücke in der Funktionsliste

Am 30.11.2026 um 05:13 meldete der Verlauf 3439 von 3439 Funktionen (`progress/verlauf.csv`). Das war falsch: Die 3439 Funktionen deckten nur 818886 von 1420460 Byte des Codeabschnitts ab. Eine Bestandsaufnahme fand 469 weitere Funktionen mit rund 546 KB, die Ghidra nie angelegt hatte, weil sie nur als Direktwert im Code vorkommen: Rückrufe für Tabellen und Listen, Dialogprozeduren, Teile der Laufzeitbibliothek. Sie liefen die ganze Zeit im Original, aufgerufen aus nachgebautem Code (`docs/frame.md`, Nachtrag zu "Welle X"; Commit `fbabb17`). Ihre Anfänge stehen jetzt in `symbols/nvidia-StarshipTroopers-entries.txt`, und `ghidra/CreateFunctions.java` legt sie beim Import an. Danach suchten Welle 25 und 26 gezielt nach Code außerhalb jedes Rumpfs, nach Zeigern mitten in Rümpfe und nach SEH-Tabellen, bis keine Lücke mehr blieb (`docs/frame.md`, "Welle 26").

### 4.7 Eigenes Image: das Spiel ohne Original-Exe

Auch mit allen Funktionen ersetzt lief das Spiel im Prozess der Original-Exe. Der Nachbau setzt das Adresslayout des Originals voraus: 13132 verschiedene absolute Adressen im naked asm, 1136 `re::global`, 1401 `re::orig`, Aufrufe über die Importtabelle, Vtables und Funktionszeiger in den Daten (`docs/architektur.md`, "Feste Bedingung"). Darum baut der Starter selbst ein Image an der Originaladresse (`docs/architektur.md`, Schritte 1 bis 6):

- Bereich `0x400000` bis `0x871000` reservieren, bevor etwas anderes ihn belegt. Vorher gemessen mit einer Probe: 20 von 20 Durchgängen auf dem Entwicklungsrechner (Windows 11), später ebenso unter Windows XP SP3 (`docs/architektur.md`, Schritt 3 und 4; Commits `c334f7d`, `264a788`).
- Daten und Ressourcen kommen aus der Installation des Spielers, nicht aus dem Repo: Ein Einrichtungsschritt (`stta.exe --make-image`) liest die Nvidia-Exe (SHA256-Prüfung), füllt die Rümpfe aller 3940 ersetzten Funktionen mit `0xCC` (1364327 Byte) und legt das Ergebnis als `stta-image.bin` in den Spielordner. Grund: Das Repo ist öffentlich, und die gebaute Exe soll weitergebbar sein (`docs/architektur.md`, "Woher die Startwerte kommen").
- Die 175 Importe aus 11 DLLs löst der Starter selbst auf (`docs/architektur.md`, "Feste Bedingung").
- Ergebnis: Trainingseinsatz in einem Spielordner ohne Original-Exe (Commits `b8a3146`, `ae0b956`); Image-Betrieb ist seit Commit `023b948` Standard, mit Rückfall auf den Hook-Betrieb, wenn das Image vor dem ersten Spielcode scheitert.
- Strengster Beweis: Ein Testschalter füllt den ganzen Codeabschnitt im Image mit `0xCC`, auch Lücken und Tabellen. Das Spiel läuft damit bis in den Trainingseinsatz (Commit `7a2c78b`). Dafür mussten Sprungtabellen und zwei DirectInput-Datenformate, die im Original im Codeabschnitt liegen, als eigene Daten nachgebaut werden (`docs/architektur.md`, Schritt 5).

Eine Falle aus diesem Schritt: Ein Manifest im Starter schaltete die Registry-Virtualisierung von Windows ab; das Spiel öffnet einen Registry-Schlüssel unter HKLM mit Schreibrechten, scheiterte und brach ab (`docs/architektur.md`, Schritt 4).

### 4.8 Die Renderer-DLL

Eine eigene `D3D.dll` mit allen 74 Exporten des Originals, gleiche Namen und Ordinalzahlen; drei Exporte nachgebaut, die übrigen als Sprung-Thunks in die umbenannte Original-DLL (Commit `9ce29ab`, `docs/renderer.md`, "Eigene D3D.dll"). Innerhalb der Original-DLL werden Funktionen per `D3D_HOOK` ersetzt, relativ zur Ladeadresse, weil die DLL unter einem DirectDraw-Wrapper verschoben geladen wird (`docs/renderer.md`, "Nachbauten in der Original-DLL"). Wie bei der Exe gibt es ein eigenes Image (`stta-d3d-image.bin`, Commit `6cc106d`); seitdem lädt das Spiel die Original-DLL nicht mehr.

### 4.9 Auslieferung

Ein Setup (`src/setup`, `docs/installer.md`) bringt eine CD-Installation auf den Nvidia-Stand, sichert jede ersetzte Datei, legt die Images an und stellt bei der Deinstallation alle Originaldateien wieder her. Alle Dateien laden unter Windows XP SP3: Zehn Funktionen der statischen C-Laufzeit gibt es erst ab Vista, eigene Thunks ersetzen sie dort; `tools/check_xp.py` vergleicht jeden Import mit den Exporten echter XP-DLLs (`docs/installer.md`, "Windows XP"). Laut `docs/renderer.md` (Abschnitte "Nachbauten in der Original-DLL" und "Menü ohne Strecken") erreichte das Spiel auf dem XP-Testrechner im Image-Betrieb den Einsatz und endete sauber; `docs/installer.md` und `docs/architektur.md` Schritt 4 führen den vollen XP-Lauf noch als offen.

### 4.10 Warum der Nachbau nicht das Ende ist

Der Nachbau läuft ohne Originalcode, bleibt aber an das Original gebunden: an dessen Adresslayout (Abschnitt 4.7), an die Daten aus dem Image der Installation, an Direct3D 7 und DirectDraw (unter Windows 10 und 11 braucht das Spiel einen DirectDraw-Wrapper, `README.md`) und an x86 unter Windows. Lesbar ist er nur teilweise: große Teile sind naked asm. Er ist darum die Referenz für Verhalten und Formate, nicht die Grundlage des Neubaus (`docs/engine.md`, Kopf).

## 5. Phase 3: eigene Engine

### 5.1 Entscheidungen zum Neubau

Entscheidungen des Projektinhabers vom 30.11.2026 (`docs/engine.md`, Kopf): Neubau von Grund auf in modernem C++, eigener Branch `engine`, am Ende Merge auf `master`. Eine Exe, die man in den Ordner einer Installation legt. OpenGL, lauffähig auch unter Windows XP, kein Image, keine Hooks, kein Code aus Original-Exe oder -DLL, kein Rückfallweg. Dazu Multiplattform (Linux, macOS) und Bau mit vielen parallelen Agenten.

Aus dem Nachbau wird nichts kopiert, was an Adressen hängt: keine Zugriffe über Offsets, kein naked asm, kein `re::orig` oder `re::global`. Jede Struktur bekommt Namen und, wo ein Dateiformat sie vorgibt, ein `static_assert` auf die Größe (`docs/engine.md`, Kopf).

OpenGL 2.1 mit GLSL 1.20 ist der gemeinsame Nenner: Der XP-Testrechner (GeForce 7800 GTX) meldet 2.1.2, macOS bietet im Legacy-Kontext 2.1 (`docs/engine.md`, "Plattformen und OpenGL").

### 5.2 Meilensteine

| Nr | Inhalt | fertig, wenn |
|---|---|---|
| 0 | Gerüst: Fenster, OpenGL-Kontext, Hauptschleife, Log | läuft unter Windows 11 und XP |
| 1 | Dateien, Locale-Texte, Text-Tabellen, Spielstand | Tests gegen die Installation |
| 2 | Grafik-Grundlage, 2D, Schrift | Hauptmenü-Hintergrund und Schrift sichtbar |
| 3 | Oberfläche, Menüs, Maus und Tastatur | durch die Menüs bis zur Missionsauswahl |
| 4 | Ton | Menümusik spielt |
| 5 | Welt: Terrain, Objekte, Modelle, Kamera | Trainingskarte sichtbar und begehbar |
| 6 | Spiel: Einheiten, Befehle, KI, Missionsskripte | Trainingseinsatz spielbar |
| 7 | Rest: alle Einsätze, Spielstände, Videos | Kampagne spielbar |
| 8 | Merge auf `master` | Exe ersetzt Starter und Nachbau |
| 9 | dieses Dokument | `docs/methodik.md` |

Quelle: `docs/engine.md`, "Meilensteine" (gekürzt). Reihenfolge innerhalb eines Meilensteins: erst Format und Verhalten aus Docs und Nachbau belegen, dann die saubere Fassung schreiben, dann gegen das laufende Original vergleichen.

### 5.3 Ablauf in Schritten

Der Bau folgt einem festen Wechsel aus seriellen und parallelen Schritten (`docs/engine.md`, "Arbeit mit vielen Agents"; `docs/engine/architektur.md`, Abschnitt 14):

1. Grundlage (Welle 1, ein Agent): Gerüst, Plattformschicht, Dateischicht, Leser, Log, Mathematik, Testrahmen, CMake für alle Plattformen (Commits `36261dd`, `cd82c78`; `docs/engine.md`, "Grundlage").
2. Spezifikationen je Subsystem (Abschnitt 5.4).
3. Architektur-Schritt (ein Agent): Modulkarte, Regeln, gemeinsame Header einfrieren, Widersprüche der Spezifikationen auflösen, Aufträge schreiben (Abschnitt 5.5).
4. Welle paralleler Agenten, je Paket ein Agent mit eigenen Dateien (Abschnitt 5.6).
5. Integration durch einen Agenten (Abschnitt 5.7).
6. Nächster Architektur-Schritt: Befunde der Welle eintragen, Nahtstellen schließen, nächste Welle planen. Dann weiter mit 4.

Bisher: Welle 2 mit 16 Paketen (Commit `d292aed`), Welle 3 mit 14 Paketen (Commit `20c5cac`), Welle 4 mit 10 Paketen in Arbeit (Vorbereitung Commits `9ef4b12`, `7de73f7`; `docs/engine.md`).

### 5.4 Spezifikationen aus Docs und Nachbau

Vor der ersten Welle entstand je Subsystem eine Spezifikation in `docs/engine/`: zehn Dateien (Start und Schleife, Dateien und Formate, Grafik-Assets, Renderer, Oberfläche, Eingabe, Ton und Video, Welt und Terrain, Objekte und Einheiten, KI und Missionen; Tabelle am Kopf von `docs/engine/architektur.md`, Commit `cd82c78`). Jede hat dieselbe Gliederung (zum Beispiel `docs/engine/start-schleife.md`): Zweck und Grenzen, beteiligte Dateien und Formate, Verhalten des Originals mit Adressen, Vorschlag für die saubere Umsetzung, Testideen, Arbeitspakete, offene Fragen. Grundlage sind die Subsystem-Docs aus Phase 1 und 2 und der Nachbau selbst, dessen Code jedes Verhalten genau zeigt.

Spezifikationen werden während einer Welle nicht geändert, weil mehrere Pakete sich eine Datei teilen. Was ein Paket am Original nachmisst und was der Spezifikation widerspricht, steht in seinem Bericht; der nächste Architektur-Schritt trägt es in `docs/engine/architektur.md` Abschnitt 16 ein, der vor dem Text der Spezifikationen gilt (`docs/engine/architektur.md`, Abschnitt 11). Abschnitt 16 hat nach zwei Wellen 71 Tabellenzeilen solcher Korrekturen (gezählt am 2.12.2026); Beispiele: ein Feld ist 0x104 statt 0x108 Byte groß, eine Bitmaske hat 16 statt 12 Bit, ein vermuteter Überlauf ist ein Bitmuster.

### 5.5 Architektur-Schritt mit eingefrorenen Headern

`docs/engine/architektur.md` legt fest, was die Spezifikationen offen lassen oder verschieden beantworten:

- Modulkarte (Abschnitt 2): Verzeichnis gleich Modul, Abhängigkeiten nur von unten nach oben (`platform` < `core` < `data` < ... < `ui` < `app`). Braucht ein Modul etwas von einem höheren, definiert es eine Schnittstelle bei sich, das höhere setzt sie um.
- Ablauf eines Ticks und eines Bildes (Abschnitt 3), Besitz von Zustand (Abschnitt 6: keine globalen Variablen außer dem Log), Namensregeln (Abschnitt 8), Fehlerbehandlung (Abschnitt 9: keine Ausnahmen, Parser liefern `Result<T>` und sammeln `Diagnostics`).
- Auflösung der Widersprüche (Abschnitt 12): Drei Spezifikationen schlugen je einen eigenen INI-Leser vor, drei einen eigenen POW-Leser; entschieden wurde je einer. Grundsatz "jedes Format genau ein Leser" (Abschnitt 1).
- Gemeinsame Header (Abschnitt 7): Ihre öffentliche Schnittstelle ist eingefroren. Das umsetzende Paket schreibt die `.cpp`, darf Privates ändern und Funktionen ergänzen, aber keine Signatur ändern. `engine/tests/test_schnittstellen.cpp` übersetzt alle diese Header in jedem Build.
- Markierungen im Code: `// ABWEICHUNG:` für bewusst Anderes (Abstürze und fehlende Prüfungen des Originals werden behoben), `// ORIGINAL:` für absichtlich nachgebildete Eigenheiten, mit Test (Abschnitt 1 und 8).

Zeit als Beispiel für eine Architektur-Entscheidung (Abschnitt 4): Das Original hat keine feste Rate, die Welt läuft mit `ms / 30` je Bild. Die Engine tickt fest mit 30 Hz und einem Zeitfaktor von 1,111, damit die Welt gleich schnell läuft, und interpoliert beim Zeichnen zwischen den Ticks. Begründet ist das mit Wiederholbarkeit der Tests und gleicher Weltgeschwindigkeit; dass das Original auf etwa 30 Bilder abgestimmt war, ist vermutet.

### 5.6 Wellen paralleler Agenten

Regeln, die sich bis Welle 4 herausgebildet haben (`docs/engine/architektur.md`, Abschnitte 7, 11, 14):

- Ein Paket hat eine Dateiliste, die sich mit keinem anderen Paket derselben Welle überschneidet. Es hängt nur von der Grundlage, den eingefrorenen Headern und Paketen früherer Wellen ab.
- Jeder Agent bekommt einen vollständigen Auftrag als Text (Dateien, Inhalt, Abnahme, Regeln), gesammelt in einer Auftragsdatei je Welle, die nicht im Repo liegt.
- `engine/CMakeLists.txt` sammelt Quellen je Modulordner selbst ein; kein Paket ändert CMake. Mit `-DRESTTA_ONLY="<regex>;..."` baut ein Paket nur die Grundlage und die passenden Dateien. So stören halbfertige Dateien paralleler Pakete nicht (geprüft mit einer absichtlich kaputten Datei, Abschnitt 11).
- Jedes Paket baut in einem eigenen Build-Ordner und löscht genau diesen am Ende.
- Vor der Welle baut der Architektur-Schritt jeden Filterausdruck einmal trocken mit den vorhandenen Dateien und prüft maschinell, dass kein Ausdruck eine Datei eines anderen Pakets trifft (vor Welle 4: 9 von 9 ohne Warnung, `docs/engine.md`, Abschnitt "Vorbereitung Welle 4", Prüfung vom 2.12.).
- Attrappen statt Nachbarpakete: Braucht ein Paket etwas, das ein paralleles Paket gerade schreibt, hängt es nur an abstrakten Schnittstellen, reinen Daten, inline-Funktionen oder übergebenen `std::span`/`std::function` und testet gegen eine Attrappe in seiner Testdatei. Weil bei der Integration alle Tests in einer Exe landen, darf eine Attrappe kein Symbol eines eingefrorenen Headers definieren (Abschnitt 7, seit Welle 4; Commits `3365cdd`, `9ef4b12`).
- Änderungswünsche an eingefrorene Header, an Spezifikationen und an fremde Dateien stehen im Bericht des Pakets, nicht im Code.

### 5.7 Integration durch einen Agenten

Ein einzelner Agent führt die Pakete zusammen: voller Build ohne Filter, alle Tests mit und ohne Spieldaten, alle Testwerkzeuge, XP-Prüfung der Exes, Lauf der Exe. Er behebt Brüche, gleicht die geänderten Dateien mit den Dateilisten der Pakete ab und trägt Befunde und offene Punkte in `docs/engine.md` ein (Abschnitte "Prüfung der Integration", "Behobene Brüche", "Offen nach Welle 2" und "Offen nach Welle 3").

| Welle | Pakete | Brüche bei der Integration | `restta_tests` mit Spieldaten |
|---|---|---|---|
| 2 | 16 | 1: Warnung `-Warray-bounds` unter g++ mit `-O2`, die das Paket mit reiner Syntaxprüfung nicht sah | 336 ok, 0 Fehler |
| 3 | 14 | 1: eine Konstante in zwei Headern definiert | 655 ok, 0 Fehler |
| Vorbereitung 4 | (Architektur-Schritt) | | 663 ok, 0 Fehler |

Quelle: `docs/engine.md`, Abschnitte "Welle 2", "Welle 3" und "Vorbereitung Welle 4".

### 5.8 Exe-Tabellen statt Lesen der Original-Exe

Manche Daten stehen nur in der Exe, nicht in den Spieldateien: Typkatalog, Ton-, Video- und Leveltabellen, Cursortabelle, Stufen und Ränge. Entscheidung des Projektinhabers (`docs/engine/architektur.md`, Entscheidung 13.1 und Abschnitt 15): eigene kleine Tabellen im Repo mit Quellenadresse, statt zur Laufzeit die Original-Exe zu lesen. Regeln:

- Nur Zahlen, Pfade, Dateinamen und interne Bezeichner. Texte, die der Spieler liest, stehen nie in der Tabelle; dort steht die Zeilennummer der Locale-Datei, der Text kommt zur Laufzeit aus der Installation.
- Der Kopf jeder Tabelle nennt Stand, Startadresse, Zahl und Größe der Einträge, Feldaufbau und die lesende Funktion. Unbelegte Felder heißen nach Offset.
- Ein Datentest vergleicht jeden Eintrag mit der Exe der Installation (`engine/tests/exe_image.h`) und überspringt sich, wenn die Exe nicht der Nvidia-Stand ist (PE-Zeitstempel).
- Die Engine selbst braucht die Original-Exe nie.

### 5.9 Tests gegen die Installation und gegen die Exe

Spieldateien liegen nie im Repo. Datentests lesen aus dem Ordner, den die Umgebungsvariable `RESTTA_DATA` nennt, und überspringen sich ohne ihn (`docs/engine.md`, "Regeln"). Damit wird jeder Leser gegen alle Dateien einer echten Installation geprüft, Beispiele aus `docs/engine.md` ("Welle 2", "Welle 3"):

- alle 5558 Bilder (PPM), alle 1050 WAV-Dateien bitgleich zum Windows-Dekoder (ACM), 322 von 322 Modelldateien, alle 25 Kartendateien;
- Differenztests gegen Bibliotheken, die das Original nutzt: der INI-Leser gegen `GetPrivateProfileStringA` (95 Dateien, 62445 Vergleiche, 0 Abweichungen), der Zahlenleser gegen `sscanf` der alten C-Laufzeit;
- ein Hauptmenü, aus den Spieldateien zusammengesetzt, gegen einen Screenshot des Originals (mittlere Abweichung 0,28 je Kanal);
- Testwerkzeuge mit Pixelprüfungen für den GL-Teil (`restta_gltest` 274 Prüfungen, `restta_scenetest` 1234, `restta_texview` 2244).

Die Pakete starten das Original-Spiel nicht (`docs/engine.md`, "Offen nach Welle 3": Start des Originals verboten). Verglichen wird mit dem, was Docs und Nachbau belegen, mit den Bibliotheken, die das Original aufruft, und mit Screenshots aus Läufen des Originalcodes: Die Gegenprobe des Nachbaus mit allen Nachbauten aus lässt das Original laufen, und ein solcher Screenshot des Hauptmenüs ist die Vorlage für den Pixelvergleich (`docs/engine.md`, Ergebnis von `w3-b2d` und Abnahme von `w4-canvas`). Das ist mit "gegen das laufende Original vergleichen" in Abschnitt 5.2 gemeint.

### 5.10 Entscheidungen des Projektinhabers

Offene Fragen sammelt der Architektur-Schritt und legt sie dem Projektinhaber vor (`docs/engine/architektur.md`, Abschnitt 13). Entscheidungen 1 bis 5 stammen vom Projektinhaber (Exe-Tabellen, Zwischenbilder, Videos erst mit eigenem Indeo-5-Dekoder in Meilenstein 7, Einstellungsdatei, Umgang mit Fehlern des Originals). Entscheidungen 6 bis 8 hat der Orchestrator gesetzt, damit Welle 4 bauen kann; sie sind als unbestätigt gekennzeichnet und gelten, bis der Projektinhaber anders entscheidet. Diese Trennung ist dieselbe wie zwischen belegt und vermutet.

## 6. Was sich bewährt hat und was nicht

### Bewährt

- Belegt und vermutet strikt trennen, in Symbolen, Docs, Spezifikationen und Code-Kommentaren. Die Korrekturen in `docs/engine/architektur.md` Abschnitt 16 zeigen, wie viele Annahmen erst beim Nachmessen fielen.
- Funktion für Funktion im laufenden Spiel ersetzen, mit Gegenprobe. Nach jeder Welle, die einen Spieltest zuließ, erreichte das Spiel den Trainingseinsatz, und Fehler, die erst im Spiel auftraten, ließen sich per Halbierung der Abschaltliste finden (`docs/frame.md`, "Blätter in Wellen" bis "Welle 26").
- Fortschritt messen statt schätzen: aus Funktionsliste und Markern, mit Hook gegen veraltete Zahlen (`tools/progress.py`, Commit `dbe4298`).
- Naked asm mit Befehlsvergleich für Code, den kein Compiler gleich erzeugt (x87, Startcode, SEH), statt ihn per Hand in C++ zu übersetzen (`docs/frame.md`, "Welle X").
- Giftlauf und vollständiges Löschen des Codeabschnitts als harte Prüfung, dass kein Originalcode mehr läuft (Commits `5c50aa8`, `7a2c78b`).
- Daten aus der Installation des Spielers statt aus dem Repo (Image, Exe-Tabellen nur mit Zahlen und Namen).
- Eingefrorene Header, getrennte Dateilisten und Filter-Build: Brüche bei der Integration gab es in Welle 2 und 3 je einen (`docs/engine.md`, "Behobene Brüche").
- Differenztests gegen die Bibliotheken des Originals und Datentests gegen eine vollständige Installation.
- Befunde der Pakete sammeln und erst im nächsten Architektur-Schritt in die Spezifikation übernehmen; so arbeiten parallele Pakete nie gegen eine sich ändernde Vorgabe.

### Nicht bewährt oder erst nach einem Fehler geregelt

- Die Funktionsliste der Analyse für vollständig halten. 100 % der bekannten Funktionen waren 818886 von 1420460 Byte des Codeabschnitts (`docs/frame.md`, Nachtrag zu "Welle X"). Erst eine Suche nach Rückrufen, Zeigern und Lücken ergab den echten Nenner.
- Spieltests bei gesperrtem Bildschirm: Das Spiel legt sein Fenster an, kann es aber nie zeigen; mehrere Wellen hatten darum nur Build und statische Prüfungen (`docs/frame.md`, Tabelle "Blätter in Wellen", Wellen 10 bis 22).
- Ein Manifest im Starter, das die Registry-Virtualisierung abschaltete (Abschnitt 4.7).
- Build-Ordner ohne feste Regel: Welle 2 baute neben `build/`, in Welle 3 löschten die Pakete ihre Ordner entgegen der damaligen Regel selbst; seit Welle 4 gilt eine Regel (`docs/engine/architektur.md`, Abschnitt 11).
- Aufräumen per Muster: Ein Paket löschte alle Python-Dateien im Wurzelordner seines Temp-Ordners, womöglich auch fremde (`docs/engine.md`, "Offen nach Welle 3"). Seitdem: nur eigene Dateien, mit vollem Pfad.
- Prüfungen, die nicht wie der echte Build laufen: Eine Warnung entsteht unter g++ erst beim Optimieren, das Paket hatte nur die Syntax geprüft (`docs/engine.md`, Welle 2).
- Unvollständige Filterausdrücke: Ein Paket brauchte eine Datei mehr, als sein Ausdruck enthielt (`docs/engine/architektur.md`, Abschnitt 11, Korrektur zu Welle 3). Seitdem baut der Architektur-Schritt jeden Ausdruck vorher trocken.
- Tests in Unterordnern: CMake sammelt Tests nicht rekursiv, ein Unterordner würde still nicht gebaut (`docs/engine/architektur.md`, Abschnitt 11).
- Doppelte Leser und Listen trotz Regel: zwei Leser derselben Zeile im Spielstand, zwei Videolisten. Beides fiel erst bei der Integration auf und wurde im nächsten Architektur-Schritt geschlossen (`docs/engine.md`, "Offen nach Welle 3" und "Nahtstellen aus Welle 3").
- Welle 3 lieferte 14 getestete Bibliotheken, aber zusammengebaut war nur die Hauptschleife; das Fenster blieb schwarz (`docs/engine.md`, "Welle 3"). Seit Welle 4 gibt es ein eigenes Paket für den Zusammenbau, und die Abnahmen fragen sichtbare Ergebnisse ab.

## 7. Anleitung für ein anderes Spiel

Die Schritte setzen ein Windows-Spiel aus einer Exe und wenigen DLLs voraus. Beispiele in Klammern beziehen sich auf dieses Projekt.

### Vorbereitung

1. Stände festlegen: alle Fassungen der Exe sammeln, Hashes festhalten, eine Hauptbasis wählen (hier der letzte Patch). Alle Namen und die Doku zuerst für diese Basis.
2. Ladeweise prüfen: Hat die Exe Relocations? Liegt die Grafik in einer eigenen DLL mit Exporten? Daraus folgt, ob ein Starter mit Hooks reicht und ob sich der Renderer über seine Exporte allein ersetzen lässt.
3. Rechtliches: nur eigenen Code veröffentlichen, keine Spieldateien, keine Originaldateien, Spieltexte höchstens als kurze Belege. Daten, die das Spiel braucht, zur Laufzeit aus der Installation des Spielers holen.
4. Ghidra headless und reproduzierbar: Import, Analyse und Symbolimport per Skript, Projektordner nie einchecken. Ein einfaches Symbolformat je Stand und Modul, getrennt nach belegt, Bibliothekserkennung und Namen aus dem Code.
5. Ein Startdokument: was benannt ist, was fremde Quellen belegen, was offen ist. Jede Aussage mit Adresse.

### Nachbau

6. Starter und Hook-DLL bauen: Exe angehalten starten, Nachbau-DLL vor dem ersten Spielcode laden, Funktionen per Sprung ersetzen, aber nur, wenn die Originalbytes stimmen. Zugriff auf noch originale Funktionen und Globals über Adresse.
7. Von Anfang an: Gegenprobe-Schalter für jeden Nachbau, Testlauf-Skript ohne Fokus mit Screenshots und Log, Prüfung der Hook-Bytes ohne Spielstart, Fortschrittsmessung aus der Funktionsliste gegen Marker im Code.
8. Blätter zuerst, dann in Wellen nach Größe. Dateien nach Adressblock, damit mehrere Schreiber parallel arbeiten. Nach jeder Welle zentral prüfen: Build, Tests, Spiellauf, Gegenprobe mit der ganzen Welle.
9. Code mit x87-Gleitkomma, Startcode, SEH und Heap als naked asm 1:1, mit Befehlsvergleich gegen die Exe. Gleitkomma in der Genauigkeit rechnen, die das Original zur Laufzeit hat (messen).
10. Vollständigkeit unabhängig von der Funktionsliste prüfen: Lücken im Codeabschnitt, Zeiger in Datentabellen, Rückrufe als Direktwerte, SEH-Tabellen. Dann ein Giftlauf, der alle ersetzten Rümpfe unbrauchbar macht.
11. Optional ein eigenes Image an der Originaladresse, wenn das Spiel ohne Original-Exe laufen soll, solange der Nachbau noch am Adresslayout hängt. Daten dafür aus der Installation erzeugen.

### Eigene Engine

12. Je Subsystem eine Spezifikation aus Docs und Nachbau: Dateien und Formate, Verhalten des Originals mit Adressen, Vorschlag, Testideen, Arbeitspakete, offene Fragen; belegt und vermutet gekennzeichnet.
13. Grundlage durch einen Agenten: Plattformschicht, Dateischicht, Leser, Log, Mathematik, Testrahmen, Build für alle Zielsysteme.
14. Architektur-Schritt: Modulkarte mit Abhängigkeitsrichtung, Besitz von Zustand, Fehler- und Namensregeln, Widersprüche der Spezifikationen auflösen, gemeinsame Header schreiben und einfrieren, offene Fragen dem Projektinhaber vorlegen.
15. Wellen paralleler Agenten: überschneidungsfreie Dateilisten, Filter-Build je Paket, eigener Build-Ordner, vollständiger schriftlicher Auftrag mit Abnahme, Attrappen statt Nachbarpakete, Befunde und Wünsche in den Bericht. Filterausdrücke vor der Welle trocken bauen.
16. Integration durch einen Agenten: alles bauen, alle Tests, Brüche beheben, Befunde in die Architektur übernehmen, nächste Welle planen. Früh ein Paket für den Zusammenbau einplanen, damit aus Bibliotheken ein sichtbares Programm wird.
17. Tabellen, die nur in der Exe stehen, als eigene Daten mit Quellenadresse und Datentest gegen die Exe; Spieltexte nur als Verweis auf die Textdatei der Installation.
18. Tests gegen eine vollständige Installation (über eine Umgebungsvariable, ohne sie überspringen) und Differenztests gegen die Bibliotheken, die das Original nutzt.
19. Entscheidungen beim Projektinhaber lassen; was ein Orchestrator vorläufig setzt, als unbestätigt kennzeichnen.

## 8. Offene Punkte bis zum Merge

Stand 2.12.2026, aus `docs/engine.md` und `docs/engine/architektur.md`:

- Welle 4: Integration der zehn Pakete; erst sie verbindet Front End, Bildschirme, Schrift, Cursor, Leveltabelle und Ton zu einem Menü, durch das man bis zur Missionsauswahl klicken kann (Meilenstein 3). Ihre Zahlen und Brüche gehören in Abschnitt 5.7 und 6 dieses Dokuments.
- Meilensteine 4 bis 8: Ton im Spiel, Welt, Einsätze, Kampagne, Videos mit eigenem Indeo-5-Dekoder, Merge auf `master`.
- Linux und macOS: Kern und Tests liefen unter Linux bis Welle 3, das Spiel selbst ist dort nie gelaufen, macOS nie gebaut; Builds für andere Systeme sind ausgesetzt.
- Windows XP: Läufe der Testwerkzeuge und der Schleife auf dem XP-Testrechner stehen aus.
- Entscheidungen 6 bis 8 (Ort der Einstellungsdatei bei schreibgeschütztem Spielordner, Sprache ihres Kopfkommentars, eine Kopfzeile im Spielstandformat) sind vom Projektinhaber noch nicht bestätigt.
- Nicht geprüft: ob ein in der Engine gespeicherter Zug im Original lädt und umgekehrt.
- Dieses Dokument: Abschnitte 5 bis 8 mit jeder Welle fortschreiben, zum Merge die Anleitung in Abschnitt 7 an den Erfahrungen der späteren Wellen prüfen.

## 9. Quellen

Dateien im Repo: `README.md`, die Arbeitsanweisung für die Agenten im Wurzelordner, `docs/start.md`, `docs/architektur.md`, `docs/fortschritt.md`, `docs/frame.md`, `docs/renderer.md`, `docs/installer.md`, `docs/locale.md`, `docs/grundbibliothek.md`, `docs/start-und-schleife.md`, `docs/engine.md`, `docs/engine/architektur.md`, `docs/engine/start-schleife.md`, `docs/engine/renderer.md`, `ghidra/*.py`, `tools/progress.py`, `tools/check_hooks.py`, `tools/check_xp.py`, `progress/verlauf.csv`, `symbols/`.

Commits (Branch `engine`, Kennung und Datum): `1485c34` und `2f0581f` (28.11.2026), `8ca1a98`, `d1d2be7`, `e476b6f`, `293d684`, `278e6f5`, `9ce29ab`, `ab5ad57` (28.11.2026), `dbe4298` (29.11.2026), `53c7a02`, `04c2247`, `cec6197`, `7307c0d`, `fbabb17`, `393d2c7`, `5c50aa8`, `4b10619`, `1b8c8bd`, `c334f7d`, `b8a3146`, `ae0b956`, `023b948`, `264a788`, `6cc106d`, `7a2c78b`, `4e019c8`, `851f9d8`, `36261dd`, `cd82c78`, `d292aed`, `20c5cac`, `3365cdd` (30.11.2026), `9ef4b12`, `7de73f7` (2.12.2026).
